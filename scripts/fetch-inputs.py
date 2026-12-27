#!/usr/bin/env python3
"""Fetch the two game files a build needs, from a draft release in this repository.

The APK and the OBB are not in the repository and never will be. A draft release holds
them, and a run reads them with its own token, so they stay invisible to everyone else
and are thrown away with the runner.

Everything is checked against the hashes in the game description: an asset that was
replaced or truncated fails here, by name and by digest, instead of producing an app
that misbehaves for reasons nobody can see later.

Usage: fetch-inputs.py <out-dir>          prints `apk=<path>` and `obb=<path>`

Environment: GITHUB_TOKEN (or GH_TOKEN), GITHUB_REPOSITORY, GAME_JSON.
"""

import hashlib
import json
import os
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

CHUNK = 8 << 20
TIMEOUT = 60  # seconds of silence before a connection counts as dead
ATTEMPTS = 6


def api(path: str, accept: str = "application/vnd.github+json") -> bytes:
    body = try_api(path, accept)
    if body is None:
        sys.exit(f"{path}: HTTP 404")
    return body


def try_api(path: str, accept: str = "application/vnd.github+json") -> bytes | None:
    """GET an API path; None when it is a 404, exit on anything else."""
    token = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN") or ""
    if not token:
        sys.exit("no GITHUB_TOKEN / GH_TOKEN: a draft release cannot be read without one")
    req = urllib.request.Request(
        "https://api.github.com" + path,
        headers={
            "Authorization": "Bearer " + token,
            "Accept": accept,
            "X-GitHub-Api-Version": "2022-11-28",
            "User-Agent": "thyme-darwin-build",
        },
    )
    try:
        with urllib.request.urlopen(req) as r:
            return r.read()
    except urllib.error.HTTPError as e:
        if e.code == 404:
            return None
        detail = e.read().decode("utf-8", "replace")[:300]
        sys.exit(f"{path}: HTTP {e.code} {detail}")


def find_release(tag: str) -> dict:
    """The release named `tag`, draft or not.

    A draft's tag does not exist yet -- it is created when the release is published --
    so the by-tag endpoint answers 404 for exactly the case this script exists for.
    """
    found = try_api(f"/repos/{repo()}/releases/tags/{tag}")
    if found is not None:
        return json.loads(found)
    for release in json.loads(api(f"/repos/{repo()}/releases?per_page=100")):
        if release.get("tag_name") == tag:
            return release
    sys.exit(f"no release tagged {tag!r} in {repo()} (is the draft still there?)")


def download(asset: dict, dest: Path, want_size: int, want_sha: str) -> None:
    if dest.exists() and dest.stat().st_size == want_size and sha256(dest) == want_sha:
        print(f"    {dest.name}: already here, sha256 matches")
        return

    part = dest.with_suffix(dest.suffix + ".part")
    if part.exists() and part.stat().st_size > want_size:
        part.unlink()
    print(f"    {dest.name}: {want_size / (1 << 20):.0f} MB")

    attempt = 0
    while True:
        have = part.stat().st_size if part.exists() else 0
        if have >= want_size:
            break
        attempt += 1
        try:
            _fetch_into(asset, part, have, want_size)
        except urllib.error.HTTPError as e:
            if e.code in (401, 403, 404):
                sys.exit(f"{asset['name']}: HTTP {e.code} "
                         f"{e.read().decode('utf-8', 'replace')[:300]}")
            problem = f"HTTP {e.code}"
        except (urllib.error.URLError, OSError) as e:
            problem = str(e)
        else:
            if part.stat().st_size >= want_size:
                break
            problem = f"the transfer stopped at {part.stat().st_size >> 20} MB"
        if attempt >= ATTEMPTS:
            sys.exit(f"{asset['name']}: gave up after {attempt} attempts ({problem})")
        print(f"      {problem} -- resuming at {have >> 20} MB", flush=True)
        time.sleep(2 * attempt)

    got_size, got_sha = part.stat().st_size, sha256(part)
    if got_size != want_size:
        part.unlink(missing_ok=True)
        sys.exit(f"{asset['name']}: {got_size} bytes, the game description says {want_size}")
    if got_sha != want_sha:
        part.unlink(missing_ok=True)
        sys.exit(f"{asset['name']}: sha256 {got_sha}\n    the game description says {want_sha}")
    part.rename(dest)
    print(f"    {dest.name}: sha256 {got_sha[:16]}… ✓")


def _fetch_into(asset: dict, part: Path, have: int, want_size: int) -> None:
    """Copy the rest of an asset onto the end of `part`.

    An OBB is close to a gigabyte: it is copied through, never held in memory, and a
    connection that dies half way is resumed instead of starting again.
    """
    token = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN") or ""
    if not token:
        sys.exit("no GITHUB_TOKEN / GH_TOKEN: a draft release cannot be read without one")
    headers = {
        "Authorization": "Bearer " + token,
        "Accept": "application/octet-stream",
        "X-GitHub-Api-Version": "2022-11-28",
        "User-Agent": "thyme-darwin-build",
    }
    if have:
        headers["Range"] = f"bytes={have}-"
    req = urllib.request.Request(
        f"https://api.github.com/repos/{repo()}/releases/assets/{asset['id']}", headers=headers
    )
    with urllib.request.urlopen(req, timeout=TIMEOUT) as r:
        if have and r.status == 200:
            have = 0  # the server ignored the range; the body starts at zero
        mode = "ab" if have else "wb"
        done, mark = have, have
        with part.open(mode) as f:
            for block in iter(lambda: r.read(CHUNK), b""):
                f.write(block)
                done += len(block)
                if done - mark >= 64 << 20 or done == want_size:
                    print(f"      {100 * done // want_size}%  ({done >> 20} MB)", flush=True)
                    mark = done


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(CHUNK), b""):
            h.update(block)
    return h.hexdigest()


def repo() -> str:
    r = os.environ.get("GITHUB_REPOSITORY") or ""
    if "/" not in r:
        sys.exit("GITHUB_REPOSITORY is not set (owner/name)")
    return r


def main() -> int:
    if len(sys.argv) not in (2, 3) or (len(sys.argv) == 3 and sys.argv[2] != "--apk-only"):
        sys.exit("usage: fetch-inputs.py OUTPUT [--apk-only]")
    apk_only = len(sys.argv) == 3
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)

    game_path = Path(os.environ.get("GAME_JSON") or "data/game-1.0.thy.json")
    game = json.loads(game_path.read_text(encoding="utf-8"))
    spec = game.get("inputs") or {}
    tag = spec.get("release")
    if not tag:
        sys.exit(f"{game_path} has no inputs.release: this version's files come from links")

    release = find_release(tag)
    assets = {a["name"]: a for a in release.get("assets", [])}
    print(f"    draft release {tag}: {len(assets)} asset(s)")

    wanted = [
        ("apk", spec.get("apk_asset"), game["apk_size"], game["apk_sha256"]),
        ("obb", spec.get("obb_asset"), game["obb_size"], game["obb_sha256"]),
    ]
    if apk_only:
        wanted = wanted[:1]
    paths = {}
    for kind, name, size, sha in wanted:
        asset = assets.get(name)
        if asset is None:
            sys.exit(f"release {tag} has no asset {name!r}; it has {sorted(assets)}")
        dest = out / name
        download(asset, dest, size, sha)
        paths[kind] = dest

    for kind, path in paths.items():
        print(f"{kind}={path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
