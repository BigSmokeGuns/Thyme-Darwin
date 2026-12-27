#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# One release per version, holding every platform's file.
#
#   scripts/publish-release.sh FILE...
#
# A release belongs to a version, not to a platform: 0.1.1's Windows zip and its iOS
# .ipa sit under one tag, v0.1.1, so a player picks a version and finds both in it.
# Each platform's build calls this when it has its file. The first call makes the
# release -- as a draft, so nobody meets a version that has only half of it -- and the
# last call collects both files for manual device acceptance.
#
# The page itself is scripts/release-notes.py's: release-notes/<version>.md as What's
# new, the changes since the last tag, and release-notes/footer.md with the downloads
# table, filled from the files actually attached.
#
# Environment:
#   GH_TOKEN, GITHUB_REPOSITORY, and gh on PATH
set -euo pipefail
H="$(cd "$(dirname "$0")" && pwd)"
. "$H/app-version.sh"
PLATFORMS="windows ios"

[ $# -gt 0 ] || { echo "publish-release: name at least one file" >&2; exit 2; }
for f in "$@"; do
    [ -f "$f" ] || { echo "publish-release: no $f" >&2; exit 2; }
done

TAG="v$APP_VERSION"
TITLE="PvZ2: Thyme $APP_VERSION ($GAME_VERSION)"
REPO="${GITHUB_REPOSITORY:-BigSmokeGuns/Thyme-Darwin}"

# A draft before its files, so a version that is half-built is not on the releases page.
gh release view "$TAG" >/dev/null 2>&1 || \
    gh release create "$TAG" --draft --prerelease --target "$(git rev-parse HEAD)" --title "$TITLE" \
        --notes "PvZ2: Thyme $APP_VERSION, being published." || \
    gh release view "$TAG" >/dev/null   # both platforms published at once: the other one made it

release_commit="$(gh release view "$TAG" --json targetCommitish --jq .targetCommitish)"
[ "$release_commit" = "$(git rev-parse HEAD)" ] || { echo "publish-release: draft belongs to another source commit" >&2; exit 1; }
[ "$(gh release view "$TAG" --json isDraft --jq .isDraft)" = true ] || { echo "publish-release: release is already public" >&2; exit 1; }

for f in "$@"; do
    case "$(basename "$f")" in
        "PvZ2-Thyme-$GAME_VERSION-$APP_VERSION-Windows-x64.zip"|"PvZ2-Thyme-$GAME_VERSION-$APP_VERSION-iOS.ipa") ;;
        *) echo "publish-release: unexpected asset name $f" >&2; exit 1 ;;
    esac
    echo "publish-release: $TAG <- $(basename "$f")"
    gh release upload "$TAG" "$f" --clobber
done

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
gh release view "$TAG" --json assets > "$TMP/assets.json"

# What is attached, not what was asked for: a platform whose build has not passed is
# simply not in the table yet, and the release stays a draft until it is.
python3 - "$TMP/assets.json" > "$TMP/have" <<'PY'
import json, sys
names = [a["name"].lower() for a in json.load(open(sys.argv[1]))["assets"]]
print("windows" if any(n.endswith(".zip") and "windows" in n for n in names) else "-")
print("ios" if any(n.endswith(".ipa") for n in names) else "-")
PY
# -d '\r': python3 writes \r\n on Windows, and a \r inside the match makes every platform "missing".
HAVE=" $(tr -d '\r' < "$TMP/have" | tr '\n' ' ') "

# The previous release of this port, from the releases API: the repository also carries
# the upstream project's v1.x tags, and "the nearest tag" would be one of those -- a
# page comparing this port against a year of someone else's work.
SINCE=""
for t in $(gh release list --exclude-drafts --limit 50 --json tagName --jq '.[].tagName'); do
    [ "$t" = "$TAG" ] && continue
    case "$t" in v[0-9]*.[0-9]*.[0-9]*) SINCE="$t"; break ;; esac
done
echo "publish-release: changes since '${SINCE}' (empty: this port's first release)"

python3 scripts/release-notes.py --assets "$TMP/assets.json" --version "$APP_VERSION" \
    --tag "$TAG" --repo "$REPO" --since "$SINCE" > "$TMP/notes.md"
sed -n '1,10p' "$TMP/notes.md"
gh release edit "$TAG" --title "$TITLE" --notes-file "$TMP/notes.md"

missing=""
for p in $PLATFORMS; do
    case "$HAVE" in *" $p "*) ;; *) missing="$missing $p" ;; esac
done

if [ -z "$missing" ]; then
    echo "Both platform builds are attached. Release remains draft pending device acceptance."
    echo "publish-release: $TAG has both platform files"
else
    echo "publish-release: $TAG stays a draft until:$missing"
fi
gh release view "$TAG" --json name,isDraft,assets --jq '"\(.name) draft=\(.isDraft)", (.assets[] | "  \(.name) \(.size)")'
