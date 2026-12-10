#!/usr/bin/env python3
"""Fetch pinned host sources and apply the port's source patches."""

import argparse
from pathlib import Path
import subprocess


ROOT = Path(__file__).resolve().parents[1]
PINS = (
    ("gc-recomp", "https://github.com/Producdevity/gc-recomp.git", "f0478559373feaa08deac2a4a5f117d978b6cf21"),
    ("starlet", "https://github.com/Producdevity/starlet.git", "6061a292ed447f3600f484cc077e8d9f5d88e0ee"),
    ("starlet/third_party/zstd", "https://github.com/facebook/zstd.git", "794ea1b0afca0f020f4e57b6732332231fb23c70"),
)
PATCHES = {
    "gc-recomp": ("gc-recomp-core.patch", "gc-recomp-station.patch", "gc-recomp-present.patch"),
    "starlet": ("starlet-core.patch", "starlet-station.patch"),
}


def git(repository, *args, quiet=False, check=True):
    return subprocess.run(["git", "-C", str(repository), *map(str, args)], check=check,
                          text=True, capture_output=quiet)


def checkout(path, url, commit):
    path.mkdir(parents=True, exist_ok=True)
    if not (path / ".git").exists():
        if any(path.iterdir()):
            raise SystemExit(f"Expected an empty directory or pinned checkout at {path}")
        git(path, "init", "-q")
    found = git(path, "rev-parse", "--verify", "HEAD", quiet=True, check=False)
    if found.returncode:
        git(path, "fetch", "--no-tags", "--depth=1", url, commit)
        git(path, "checkout", "--detach", "-q", commit)
        return
    if found.stdout.strip() != commit:
        raise SystemExit(f"{path} is at {found.stdout.strip()} and this build requires {commit}")


def apply_patch(path, patch):
    if git(path, "apply", "--reverse", "--check", patch, quiet=True, check=False).returncode == 0:
        return
    git(path, "apply", "--check", patch)
    git(path, "apply", patch)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--deps", type=Path, default=ROOT / ".deps",
                        help="location of the pinned source checkouts")
    deps = parser.parse_args().deps.resolve()
    for relative, url, commit in PINS:
        checkout(deps / relative, url, commit)
    for relative, patches in PATCHES.items():
        for patch in patches:
            apply_patch(deps / relative, ROOT / "patches" / patch)
    print(f"Prepared open-source dependencies in {deps}")


if __name__ == "__main__":
    main()
