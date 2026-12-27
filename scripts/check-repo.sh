#!/bin/bash
# Quick consistency checks that need no build, run on every push and as the release's first step:
#
#   scripts/check-repo.sh
#
# - the release notes for VERSION exist;
# - the game description is one data/game-<version>.json, its hooks file sits beside it, and
#   build.sh, the version script, the driver and the README all name that version (and a warning
#   when the Windows smoke test has no picture for it);
# - every DLL the x64 Windows build ships has its licence in runtime/win/licenses;
# - sparkle/public-key is a 32-byte Ed25519 key, and both Windows builds and the Mac build read it;
# - no U+2014 in prose: the house style says hyphen, and a stray dash is invisible in review.
#
# The release-text check this fork inherited described the other mod's seven files by name, so it
# is gone; scripts/release-notes.py is still here for when this port has something to publish.
#
# Prints each problem and exits 1 if there is any.
set -uo pipefail
cd "$(dirname "$0")/.."
bad=0
problem() { echo "check-repo: $*" >&2; bad=1; }

python3 scripts/gen-game-header.py --check || bad=1

# The release notes
VERSION="$(cat VERSION)"
[ -f "release-notes/$VERSION.md" ] || problem "VERSION is $VERSION but release-notes/$VERSION.md is missing"

# The game version
games=(data/game-*.json)
if [ "${#games[@]}" -ne 1 ]; then
    problem "expected one data/game-*.json, found ${#games[@]}: ${games[*]}"
else
    G="$(python3 -c 'import json, sys; print(json.load(open(sys.argv[1]))["version"])' "${games[0]}")"
    NAME="$(python3 -c 'import json, sys; print(json.load(open(sys.argv[1])).get("name") or "")' "${games[0]}")"
    [ -n "$NAME" ] || problem "${games[0]} has no name to print in messages"
    [ "${games[0]}" = "data/game-$G.json" ] || problem "${games[0]} says version $G"
    [ -f "data/hooks-$G.json" ] || problem "data/hooks-$G.json is missing (the game is $G)"
    for f in build.sh scripts/app-version.sh runtime/src/translation-layer-next/husk-tl-pvz2.c; do
        grep -q "$G" "$f" || problem "$f does not mention the game version $G"
    done
    grep -q "badge/PvZ2%20$NAME-$G-" README.md || problem "the README badge does not say $NAME $G"
    grep -q "PvZ2 $NAME $G\|$NAME $G APK" README.md ||
        problem "the README's build steps do not name the $NAME $G APK"
    # A warning only: the Windows CI run that makes the new picture starts with this check
    [ -f "runtime/win/smoke/first-$G.png" ] ||
        echo "check-repo: warning: runtime/win/smoke/first-$G.png, the Windows smoke test's picture, is missing (docs/TESTING.md)" >&2
fi

# The x64 DLLs' licences (collect-dlls.sh stops the build when the set changes; this says so sooner)
license_of() {
    case "$1" in
        libc++.dll) echo x64/libc++.txt ;;   libwinpthread-1.dll) echo x64/winpthreads.txt ;;
    esac
}
expected="$(sed -n 's/^EXPECTED="\(.*\)"$/\1/p' runtime/win/x64/collect-dlls.sh)"
[ -n "$expected" ] || problem "no EXPECTED list in runtime/win/x64/collect-dlls.sh"
for dll in $expected; do
    lic="$(license_of "$dll")"
    if [ -z "$lic" ]; then
        problem "$dll ships with the x64 build but has no licence here: add it to runtime/win/licenses and to this list"
    elif [ ! -f "runtime/win/licenses/$lic" ]; then
        problem "runtime/win/licenses/$lic ($dll's licence) is missing"
    fi
done

# The update key
python3 - sparkle/public-key <<'PY' || bad=1
import base64, sys
try:
    raw = base64.b64decode(open(sys.argv[1]).read().strip(), validate=True)
except Exception as e:
    sys.exit(f"check-repo: {sys.argv[1]} is not base64: {e}")
if len(raw) != 32:
    sys.exit(f"check-repo: {sys.argv[1]} is {len(raw)} bytes, not a 32-byte Ed25519 key")
PY
for f in runtime/win/build-win.sh runtime/win/x64/build-x64.sh runtime/tools/regress/build-macos-app.sh; do
    grep -q "sparkle/public-key" "$f" || problem "$f does not take its update key from sparkle/public-key"
done

files="$(git ls-files '*.md' 'release-notes/*' | grep -v -e '^runtime/tools/vendor/' -e '^converter/third_party/')"
hits="$(printf '%s\n' "$files" | xargs grep -n $'\xe2\x80\x94' 2>/dev/null)"
[ -z "$hits" ] || { printf '%s\n' "$hits" | sed 's/^/check-repo: U+2014 at /' >&2; bad=1; }

# No game files and no download links: the APK and OBB are EA's, they live in the
# draft release "build-inputs" and are never committed. The repository may describe
# them (names, sizes, hashes) but must not carry them or link straight to a copy.
# The tracked files are scanned, so an untracked local copy does not trip this.
forbidden_ext='apk|obb|pak|ptx|rton|pam|so|dylib|ipa|dmg|zip|jar|aab|xapk'
stray="$(git ls-files | grep -iE "\.($forbidden_ext)$" | grep -v -e '^runtime/tools/vendor/' -e '^converter/third_party/' -e '^docs/screenshots/' -e '\.ico$' -e '^prebuilt/.*/libANGLE-shared\.dylib$' || true)"
[ -z "$stray" ] || { printf '%s\n' "$stray" | sed 's/^/check-repo: game/binary file committed: /' >&2; bad=1; }

# No direct links to the game's files or to a cracking/hosting copy. The build reads the
# draft release through its own token (scripts/fetch-inputs.py), so no URL belongs in prose.
leaky="$(git ls-files '*.md' 'release-notes/*' '*.yml' '*.yaml' | grep -v -e '^runtime/tools/vendor/' -e '^converter/third_party/' | xargs grep -niE 'https?://[^ )]*\.(apk|obb|ipa|pak|ptx|rton)([ ?)]|$)|mega\.nz|mediafire|drive\.google\.com.*\.(apk|obb)' 2>/dev/null)"
[ -z "$leaky" ] || { printf '%s\n' "$leaky" | sed 's/^/check-repo: game-file link in prose: /' >&2; bad=1; }

[ "$bad" = 0 ] && echo "check-repo: all good"
exit "$bad"
