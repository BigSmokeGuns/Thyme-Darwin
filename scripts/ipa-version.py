#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Print the version an .ipa says it is, or nothing if it cannot tell.

    scripts/ipa-version.py PvZ2-Thyme.ipa

The release is the version's -- one page per version, every platform's file in it --
so the build that publishes an .ipa has to know which version it is about to file.
CFBundleShortVersionString comes from the app's own Info.plist, so this answers with
what the phone would show rather than what the build hoped for.
"""
import plistlib
import sys
import zipfile


def main() -> int:
    if len(sys.argv) != 2:
        sys.exit("usage: ipa-version.py FILE.ipa")
    try:
        with zipfile.ZipFile(sys.argv[1]) as z:
            info = [
                name
                for name in z.namelist()
                # Payload/<name>.app/Info.plist and nothing deeper: frameworks and
                # plug-ins have their own, and theirs is not the app's version.
                if name.count("/") == 2 and name.startswith("Payload/") and name.endswith("/Info.plist")
            ]
            if not info:
                sys.exit("ipa-version: no Payload/<name>.app/Info.plist in %s" % sys.argv[1])
            plist = plistlib.loads(z.read(sorted(info)[0]))
    except zipfile.BadZipFile:
        sys.exit("ipa-version: %s is not a zip (an .ipa is)" % sys.argv[1])
    print(plist.get("CFBundleShortVersionString", ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
