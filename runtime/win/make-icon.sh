#!/bin/bash
# The game's own icon as a Windows .ico, taken from the APK:
#
#   runtime/win/make-icon.sh <apk> <out.ico>
#
# Windows draws the program's icon at more than one size (16 in the title bar and Explorer's
# list, 32 in the taskbar, 48 in Alt-Tab, 256 in large icons), so each size is scaled from the
# game's own icon and all of them go into one ICO. The entries are PNGs, which Windows reads
# from Vista on.
#
# Nothing of the game is kept in the repository: this runs in CI, against the APK the build
# already reads, and the .ico it writes is a build artifact.
set -euo pipefail
H="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$H/../.." && pwd)"
APK="${1:?the APK}"; OUT="${2:?where the .ico goes}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# The same picture the iOS app gets: the game's own, by name where the APK still has one.
bash "$REPO/scripts/app-icon.sh" "$APK" "$TMP/icon.png"

python3 - "$TMP/icon.png" "$OUT" <<'PY'
import os, struct, subprocess, sys
src, out = sys.argv[1], sys.argv[2]
sizes = [16, 24, 32, 48, 64, 128, 256]
pngs = []
for s in sizes:
    p = os.path.join(os.path.dirname(os.path.abspath(out)), ".icon-%d.png" % s)
    subprocess.run(["sips", "-z", str(s), str(s), src, "--out", p],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    with open(p, "rb") as f:
        pngs.append((s, f.read()))
    os.unlink(p)
head = struct.pack("<HHH", 0, 1, len(pngs))
off = 6 + 16 * len(pngs)
entries, data = b"", b""
for s, blob in pngs:
    entries += struct.pack("<BBBBHHII", s & 0xFF, s & 0xFF, 0, 0, 1, 32, len(blob), off)
    data += blob
    off += len(blob)
with open(out, "wb") as f:
    f.write(head + entries + data)
print("    the icon: %d sizes, %d bytes" % (len(pngs), off))
PY
