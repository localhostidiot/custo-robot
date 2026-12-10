#!/usr/bin/env python3
"""Fetch the pinned Apache-licensed replacement IPL fonts to a local folder."""

import argparse
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen


BASE = ("https://raw.githubusercontent.com/dolphin-emu/dolphin/"
        "44f6a703cbf2c49cbb31264126afc28a0debd827/Data/Sys/GC/")
FILES = {
    "font_western.bin": "4ad991be2b0aa305f09b90a79fc50f57833b30b008890b5ef1336cc3d9d0bae0",
    "font_japanese.bin": "38f9f59d505bc4e2d86b0196706195f33ad72b7fe9d029cf263072cde19d044f",
    "font-licenses.txt": "5cf813ce581cbd1e8dc7d024f7190754842900d66300488bca6f1531fc1be86e",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="the local port's sys directory")
    destination = parser.parse_args().destination
    destination.mkdir(parents=True, exist_ok=True)
    for name, expected in FILES.items():
        target = destination / name
        if target.exists():
            if sha256(target.read_bytes()).hexdigest() != expected:
                raise SystemExit(f"{target} already exists with different contents")
            continue
        with urlopen(BASE + name, timeout=30) as response:
            data = response.read(512 * 1024)
        if sha256(data).hexdigest() != expected:
            raise SystemExit(f"Checksum mismatch for {name}")
        with target.open("xb") as output:
            output.write(data)
        print(target)


if __name__ == "__main__":
    main()
