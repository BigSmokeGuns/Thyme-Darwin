#!/bin/bash
# The game's own icon out of the APK, as a square picture that fills its canvas.
#
#   scripts/app-icon.sh <apk> <out.png>
#
# Reflourished names it: up to 1.4.2 pvz2_icon.png was the whole picture (1200 pixels);
# since 1.5.0 that one is small and round-cornered, and the full picture is the middle of
# pvz2_icon_background.png, because an Android launcher shows the middle two thirds.
#
# Thyme's resources were renamed on the way out of the mod's own build, so there is no name
# to look for. There the icon is the largest square PNG the APK holds that is heavy enough
# to be one, which today is res/PVZ_Thyme.png at 1024 pixels.
set -euo pipefail
apk="$1" out="$2"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

width() { sips -g pixelWidth "$1" | awk '/pixelWidth/ { print $2 }'; }
pick() { unzip -Z1 "$apk" 2>/dev/null | grep -E "(^|/)$1\$" | tail -1 || true; }

name="$(pick pvz2_icon.png)"
if [ -n "$name" ]; then
    unzip -o -q "$apk" "$name" -d "$tmp"
    icon="$tmp/$name"
    if [ "$(width "$icon")" -ge 512 ]; then
        cp "$icon" "$out"
        exit 0
    fi
    back="$(pick pvz2_icon_background.png)"
    [ -n "$back" ] || { cp "$icon" "$out"; exit 0; }
    unzip -o -q "$apk" "$back" -d "$tmp"
    side=$(( $(width "$tmp/$back") * 2 / 3 ))
    sips -c "$side" "$side" "$tmp/$back" --out "$out" >/dev/null
    exit 0
fi

# No name to go by: the biggest square picture that is heavy enough to be a real one.
big="$(python3 - "$apk" <<'PY'
import struct, sys, zipfile
z = zipfile.ZipFile(sys.argv[1])
best = (0, None)
for i in z.infolist():
    if not i.filename.lower().endswith(".png") or i.file_size < 40000:
        continue
    with z.open(i) as f:
        head = f.read(33)
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        continue
    w, h = struct.unpack(">II", head[16:24])
    if w == h and w >= 512 and i.file_size > best[0]:
        best = (i.file_size, i.filename)
if best[1] is None:
    sys.exit("app-icon: no square PNG of 512 pixels or more in " + sys.argv[1])
print(best[1])
PY
)"
echo "    the icon is $big"
unzip -o -q "$apk" "$big" -d "$tmp"
cp "$tmp/$big" "$out"
