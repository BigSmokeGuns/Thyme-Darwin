#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Make the portable Windows zip for Thyme: the x86-64 program, ANGLE, the DLLs the
# program imports, the licence texts and a README. The game itself is not in the zip:
# the player puts their own APK and OBB in Game/ (the program copies the OBB where the
# game looks for it on its first start).
#
#   runtime/win/package-thyme.sh --exe "out/win-x64-portable/PvZ2 Thyme x64.exe" \
#       --x64-runtime out/win-x64-runtime --out out/win-release
#
# Options:
#   --exe FILE          the game-portable x64 program (required)
#   --angle DIR         libEGL.dll, libGLESv2.dll and d3dcompiler_47.dll
#                       (default prebuilt/win-x64; runtime/win/fetch-angle.sh x64)
#   --x64-runtime DIR   the other DLLs the program imports (libwinpthread-1.dll)
#   --out DIR           where the zip lands (default out/win-release)
set -e
H="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$H/../.." && pwd)"
VERSION="$(cat "$REPO/VERSION" 2>/dev/null || echo dev)"
GAME_JSON="$(ls "$REPO"/data/game-*.json | head -1)"
GAME_VERSION="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["version"])' "$GAME_JSON")"
EXE=""; ANGLE="$REPO/prebuilt/win-x64"; X64_RUNTIME=""; OUT="$REPO/out/win-release"

while [ $# -gt 0 ]; do
    case "$1" in
    --exe) EXE="$2"; shift 2 ;;
    --angle) ANGLE="$2"; shift 2 ;;
    --x64-runtime) X64_RUNTIME="$2"; shift 2 ;;
    --out) OUT="$2"; shift 2 ;;
    -h|--help) sed -n '2,20p' "$0"; exit 0 ;;
    *) echo "unknown option $1" >&2; exit 2 ;;
    esac
done

[ -n "$EXE" ] || { echo "package-thyme: --exe is required" >&2; exit 2; }
[ -f "$EXE" ] || { echo "package-thyme: no program at $EXE" >&2; exit 2; }
[ -f "$ANGLE/libEGL.dll" ] && [ -f "$ANGLE/libGLESv2.dll" ] || {
    echo "package-thyme: no libEGL.dll and libGLESv2.dll in $ANGLE (runtime/win/fetch-angle.sh x64)" >&2; exit 2; }

# The version before the platform, and the platform last: that is the shape
# scripts/release-notes.py reads a release's files by ("-Windows-x64.zip").
NAME="PvZ2-Thyme-$GAME_VERSION-$VERSION-Windows-x64"
WORK="$REPO/out/zip-work-thyme"
DIR="$WORK/x64"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"

rm -rf "$DIR"
mkdir -p "$DIR/Game"

cp "$EXE" "$DIR/PvZ2 Thyme.exe"
cp "$ANGLE"/*.dll "$DIR/" 2>/dev/null || true
[ -f "$ANGLE/LICENSE" ] && cp "$ANGLE/LICENSE" "$DIR/LICENSE-ANGLE.txt" || true
[ -n "$X64_RUNTIME" ] && cp "$X64_RUNTIME"/*.dll "$DIR/" 2>/dev/null || true
: > "$DIR/portable"

LIC="$DIR/licenses"
mkdir -p "$LIC"
cp "$REPO/LICENSE" "$LIC/PvZ2-Thyme.txt"
[ -f "$REPO/runtime/win/licenses/README.txt" ] && cp "$REPO/runtime/win/licenses/"*.txt "$LIC/" 2>/dev/null || true
[ -d "$REPO/runtime/win/licenses/x64" ] && cp "$REPO/runtime/win/licenses/x64/"*.txt "$LIC/" 2>/dev/null || true

cat > "$DIR/README.txt" <<EOF
PvZ2: Thyme for Windows (portable, 64-bit)
==========================================

This is the game's own Android code, recompiled for your PC: no emulator, no
phone, no Android. Run "PvZ2 Thyme.exe".

Before the first start, put the game into the folder "Game" beside the program:

  Game\\pvz2.apk                          the Thyme APK (43 MB)
  Game\\main.713.com.ea.game.pvz2_thy.obb its OBB (870 MB)

Any *.obb in Game works as long as it is Thyme's OBB: the program copies it
where the game looks for it. It is copied once, into the folder "data" that
this build makes beside the program (the file named "portable" is why: nothing
is written to %APPDATA%).

The first start translates the game's code for this PC, which takes a few
minutes with a window showing how far it is. Every start after that uses the
translation kept in data\\, so it opens like any other program. Another PC
translates once for itself.

What to expect: the game opens in a window, full screen with F11, and the
Settings window (Ctrl+, or the window menu) changes the keys and the window.
The game saves as the Android version does, in data\\.

Nothing here is from EA: the program ships no game files, and the game's assets
are yours. ANGLE, which draws through Direct3D 11, is licensed as
LICENSE-ANGLE.txt says. This program is GPL-2.0; the licences folder has the
texts and says where each source is.

Logs: data\\pvz2.log, written by every start. If the game does not come up, that
file says how far it got.
EOF

rm -f "$OUT/$NAME.zip"
(cd "$DIR" && zip -q -r -9 "$OUT/$NAME.zip" .)
echo "made $OUT/$NAME.zip"
ls -lh "$OUT/$NAME.zip"
