#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Watch an iOS build and publish it the moment it turns green.

    python3 scripts/publish-when-ready.py                 # watch the newest iOS build
    python3 scripts/publish-when-ready.py --run 49271887232
    python3 scripts/publish-when-ready.py --once         # check once, then leave

The build workflow (thyme.yml) only uploads an artifact; publish-ios.yml is a manual
dispatch that turns that artifact into a release asset. This script bridges the two:
it waits for the build, dispatches the publish workflow with that run's id, then waits
for the release to become public. Nothing is uploaded from this machine.

The token comes from GH_TOKEN/GITHUB_TOKEN, or from `git credential fill` (the same
credential git itself uses for github.com), so no secret has to be written anywhere.
"""
import argparse
import json
import os
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

IOS_BUILD = "thyme.yml"
IOS_PUBLISH = "publish-ios.yml"
DEFAULT_REPO = "BigSmokeGuns/Thyme-Darwin"
DEFAULT_BRANCH = "win-ubuntu"
API = "https://api.github.com"


def token():
    t = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if t:
        return t.strip()
    try:
        out = subprocess.run(
            ["git", "credential", "fill"],
            input="protocol=https\nhost=github.com\n\n",
            text=True, capture_output=True, timeout=20,
        ).stdout
    except (OSError, subprocess.SubprocessError):
        out = ""
    for line in out.splitlines():
        if line.startswith("password="):
            return line[len("password="):]
    sys.exit("no token: set GH_TOKEN, or let git credential fill answer for github.com")


class GitHub:
    def __init__(self, repo, tok):
        self.repo, self.tok = repo, tok

    def call(self, method, path, body=None):
        data = json.dumps(body).encode() if body is not None else None
        req = urllib.request.Request(API + path, data=data, method=method)
        req.add_header("Authorization", "Bearer " + self.tok)
        req.add_header("Accept", "application/vnd.github+json")
        req.add_header("X-GitHub-Api-Version", "2022-11-28")
        req.add_header("User-Agent", "publish-when-ready")
        if data is not None:
            req.add_header("Content-Type", "application/json")
        try:
            with urllib.request.urlopen(req, timeout=60) as r:
                raw = r.read()
        except urllib.error.HTTPError as e:
            detail = e.read().decode("utf-8", "replace")[:400]
            sys.exit("GitHub said %s for %s %s\n%s" % (e.code, method, path, detail))
        except urllib.error.URLError as e:
            sys.exit("network error for %s %s: %s" % (method, path, e.reason))
        return json.loads(raw) if raw else {}

    def run(self, rid):
        return self.call("GET", "/repos/%s/actions/runs/%s" % (self.repo, rid))

    def newest_build(self):
        d = self.call("GET", "/repos/%s/actions/workflows/%s/runs?per_page=5"
                      % (self.repo, IOS_BUILD))
        runs = d.get("workflow_runs", [])
        return runs[0]["id"] if runs else None

    def dispatch(self, branch, rid):
        return self.call("POST", "/repos/%s/actions/workflows/%s/dispatches"
                         % (self.repo, IOS_PUBLISH),
                         {"ref": branch, "inputs": {"run_id": str(rid)}})

    def newest_publish(self, after):
        d = self.call("GET", "/repos/%s/actions/workflows/%s/runs?per_page=3"
                      % (self.repo, IOS_PUBLISH))
        for r in d.get("workflow_runs", []):
            if r["created_at"] >= after:
                return r
        return None

    def release(self, version):
        try:
            return self.call("GET", "/repos/%s/releases/tags/v%s"
                             % (self.repo, urllib.parse.quote(version)))
        except SystemExit:
            return None


def line(msg):
    print("[%s] %s" % (time.strftime("%H:%M:%S"), msg), flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--repo", default=DEFAULT_REPO)
    p.add_argument("--branch", default=DEFAULT_BRANCH,
                   help="branch the publish workflow is dispatched from")
    p.add_argument("--run", type=int, help="build run id to watch (default: newest)")
    p.add_argument("--version", default="", help="release tag to check at the end")
    p.add_argument("--interval", type=int, default=30, help="seconds between checks")
    p.add_argument("--timeout", type=int, default=7200, help="give up after N seconds")
    p.add_argument("--once", action="store_true", help="one check, no waiting")
    a = p.parse_args()
    gh = GitHub(a.repo, token())

    rid = a.run or gh.newest_build()
    if not rid:
        sys.exit("no iOS build run found")
    line("watching build %s (branch %s)" % (rid, a.branch))

    deadline = time.time() + a.timeout
    build = None
    while True:
        build = gh.run(rid)
        status, conclusion = build["status"], build["conclusion"]
        line("build %s: status=%s conclusion=%s" % (rid, status, conclusion))
        if status == "completed":
            if conclusion != "success":
                sys.exit("build %s ended as %s: nothing to publish" % (rid, conclusion))
            break
        if a.once or time.time() > deadline:
            line("still running, leaving it alone")
            return
        time.sleep(a.interval)

    version = a.version
    if not version:
        try:
            v = subprocess.run(["bash", "scripts/app-version.sh"],
                               text=True, capture_output=True, timeout=20)
            for kv in v.stdout.splitlines():
                if kv.startswith("APP_VERSION="):
                    version = kv.split("=", 1)[1].strip().strip('"')
        except (OSError, subprocess.SubprocessError):
            pass

    already = gh.release(version) if version else None
    if already and not already.get("draft"):
        assets = [x["name"] for x in already.get("assets", [])]
        if any(n.endswith(".ipa") for n in assets) and any(n.endswith(".zip") for n in assets):
            line("v%s is already published with every platform" % version)
            return

    stamp = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(time.time() - 90))
    gh.dispatch(a.branch, rid)
    line("dispatched %s with run_id=%s (ref %s)" % (IOS_PUBLISH, rid, a.branch))

    while True:
        r = gh.newest_publish(stamp)
        if r:
            line("publish run %s: %s / %s" % (r["id"], r["status"], r["conclusion"]))
            if r["status"] == "completed":
                if r["conclusion"] != "success":
                    sys.exit("publish run %s ended as %s" % (r["id"], r["conclusion"]))
                break
        if a.once or time.time() > deadline:
            line("publish workflow still running")
            return
        time.sleep(a.interval)

    rel = gh.release(version) if version else None
    if rel:
        line("v%s: %s" % (version, "DRAFT" if rel.get("draft") else "PUBLISHED"))
        for x in rel.get("assets", []):
            line("  %s (%.1f MB)" % (x["name"], x["size"] / 1048576))
    line("done")


if __name__ == "__main__":
    main()
