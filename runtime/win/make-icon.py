#!/usr/bin/env python3
"""Generate the Windows icon from the supplied Thyme APK."""
import sys
import zipfile
from io import BytesIO
from pathlib import Path

from PIL import Image


def main():
    apk, output = map(Path, sys.argv[1:])
    with zipfile.ZipFile(apk) as archive:
        with Image.open(BytesIO(archive.read("res/PVZ_Thyme.png"))) as image:
            image.convert("RGBA").save(
                output, format="ICO",
                sizes=[(size, size) for size in (16, 24, 32, 48, 64, 128, 256)],
            )


if __name__ == "__main__":
    main()
