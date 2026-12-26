#!/usr/bin/env python3
"""Fetch pinned host sources and apply the port's source patches."""

import argparse
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
PINS = (
    ("gc-recomp", "https://github.com/Producdevity/gc-recomp.git", "bfaa0a5f0ccdb1a47e81d4fc0efe3118f9ef0df8"),
    ("starlet", "https://github.com/Producdevity/starlet.git", "07e4e28f070c8594f8e8daa8a10a383ba9a8b889"),
    ("starlet/third_party/zstd", "https://github.com/facebook/zstd.git", "794ea1b0afca0f020f4e57b6732332231fb23c70"),
)
PATCHES = {
    "gc-recomp": ("gc-recomp-upstream-20261224.patch",),
    "starlet": ("starlet-upstream-20261224.patch",),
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
    data = patch.read_bytes()
    temp = None
    if b"\r" in data:
        # A Windows checkout can carry CRLF line endings; git apply needs LF.
        with tempfile.NamedTemporaryFile("wb", suffix=".patch", delete=False) as tmp:
            tmp.write(data.replace(b"\r\n", b"\n"))
            temp = Path(tmp.name)
    source = temp or patch
    try:
        if git(path, "apply", "--reverse", "--check", source, quiet=True, check=False).returncode == 0:
            return
        git(path, "apply", "--check", source)
        git(path, "apply", source)
    finally:
        if temp is not None:
            temp.unlink()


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
