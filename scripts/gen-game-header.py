#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Write runtime/tools/pvz2-game.h from the game description.

    scripts/gen-game-header.py [--check]

The header is the one place the C code learns the package, the OBB's name,
size and sha256 and the program's title. --check exits 1 when the header on
disk is not what the JSON says, which is what check-repo.sh runs.
"""
import argparse
import json
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

TEMPLATE = """\
/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * The one place the game this port hosts is named: the package, the OBB, the
 * program's title. Generated from data/game-{version}.json by
 * scripts/gen-game-header.py; scripts/check-repo.sh fails when the two differ.
 *
 * Every file that used to spell "com.ea.game.pvz2_rfl" or
 * "main.675.com.ea.game.pvz2_rfl.obb" now reads these, so a new game version
 * changes the JSON, this header, and nothing else.
 */
#ifndef PVZ2_GAME_H
#define PVZ2_GAME_H

/* data/game-{version}.json */
#define PVZ2_GAME_VERSION "{version}"
#define PVZ2_GAME_NAME "{name}"

#define PVZ2_PKG "{pkg}"
#define PVZ2_APP_NAME "{app}"
#define PVZ2_APP_NAME_W L"{app}"
#define PVZ2_APP_EXE "{app}"

/* What the game is told it runs inside: the APK's manifest. */
#define PVZ2_GAME_VERSION_CODE {code}
#define PVZ2_GAME_VERSION_NAME "{version_name}"

/* The game's data, as the Android build names it: versionCode {code}. */
#define PVZ2_OBB_NAME "{obb}"
#define PVZ2_OBB_SIZE {size}LL
#define PVZ2_OBB_SHA256 "{sha}"

/* The APK the player imports: its size and sha256, checked before it runs, so a
 * wrong or truncated APK is refused instead of starting and failing later. */
#define PVZ2_APK_SIZE {apk_size}LL
#define PVZ2_APK_SHA256 "{apk_sha}"

/* Runtime CDN used by the guest, independent of any bundled archive. */
#define PVZ2_HAS_CDN {cdn}
#define PVZ2_CDN_BASE "{cdn_base}"

#endif
"""


def game_json():
    found = sorted(REPO.glob("data/game-*.json"))
    if len(found) != 1:
        sys.exit("gen-game-header: expected one data/game-*.json, found %d" % len(found))
    return found[0], json.loads(found[0].read_text())


def render():
    path, g = game_json()
    version = g["version"]
    name = g.get("name", "Thyme")
    obb = g["obb_name"]
    pkg = g.get("package") or ".".join(obb.split(".")[2:-1])   # main.<code>.<package>.obb
    if not pkg:
        sys.exit("gen-game-header: cannot read the package out of %r" % obb)
    code = g.get("version_code") or obb.split(".")[1]
    app = g.get("app_name") or ("PvZ2 " + name)
    return path, TEMPLATE.format(version=version, name=name, pkg=pkg,
                                 app=app, code=code, obb=obb,
                                 version_name=g.get("version_name") or version,
                                 size=g["obb_size"], sha=g["obb_sha256"],
                                 apk_size=g["apk_size"], apk_sha=g["apk_sha256"],
                                 cdn=1 if g.get("cdn_url") or g.get("cdn_runtime_base") else 0,
                                 cdn_base=g.get("cdn_runtime_base") or "")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    src, text = render()
    out = REPO / "runtime/tools/pvz2-game.h"
    if args.check:
        have = out.read_text() if out.exists() else ""
        if have != text:
            sys.exit("gen-game-header: runtime/tools/pvz2-game.h is not from %s "
                     "(run scripts/gen-game-header.py)" % src.name)
        print("pvz2-game.h matches %s" % src.name)
        return
    out.write_text(text, encoding="utf-8", newline="\n")
    print("wrote %s from %s" % (out.relative_to(REPO), src.name))


if __name__ == "__main__":
    main()
