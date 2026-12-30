#!/usr/bin/env python3
"""Check the approved source files in the Git index or a GitHub source ZIP."""

import argparse
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[1]
APPROVED = set("""
.gitattributes .gitignore CMakeLists.txt LICENSE NOTICES.md README.md PERFORMANCE.md dependencies.json station.cmake
cmake/arm64-linux-gnu.cmake cmake/gcc-compat.hpp licenses/Dolphin-fonts.txt licenses/zstd.txt
patches/gc-recomp-upstream-20261229.patch patches/starlet-upstream-20261229.patch
patches/starlet-cache-scheduling.patch patches/starlet-zyperos-saves.patch patches/gc-recomp-zyperos-saves.patch
src/field_budget.hpp src/fps_overlay.cpp src/fps_overlay.hpp src/frame_marker.cpp src/frame_policy.hpp src/gx_matrix.hpp src/main.cpp
src/matrix_hook.cpp src/matrix_upload.cpp src/room_geometry.hpp src/startup_menu.cpp src/startup_menu.hpp src/try_concat.hpp
src/upstream_wrappers.cpp src/vi_credit.hpp src/vi_hook.cpp src/world_skip.cpp tests/pacing.cpp tests/retrace.cpp tests/rumble.cpp tests/gx_pending_finish_run.cpp tests/cache_scheduling.cpp
tools/audit_source.py tools/fetch_fonts.py tools/prepare.py tools/setup_port.py
ports/zyperos-existing-tree/README.md ports/zyperos-existing-tree/run-upstream-v2.sh
ports/zyperos-existing-tree/install.sh ports/zyperos-existing-tree/rollback.sh
""".split()) | {"ports/Custom Robo.sh", "ports/Custom Robo ZyperOS.sh"}

PRIVATE_CONTENT = re.compile(
    r"(?mi)^(?:GIT binary patch|version https://git-lfs\.github\.com/spec/v1)|"
    r"(?:[A-Z]:[/\\]Users[/\\]|/mnt/[a-z]/Users/|/mnt/" r"SDCARD/|"
    r"(?<![\d.])(?:10(?:\.\d{1,3}){3}|172\.(?:1[6-9]|2\d|3[01])(?:\.\d{1,3}){2}|"
    r"192\.168(?:\.\d{1,3}){2})(?![\d.])|github_pat_[A-Za-z0-9_]{20,}|"
    r"gh[pousr]_[A-Za-z0-9_]{20,}|-----BEGIN [A-Z ]*PRIVATE KEY-----)|"
    r"^[+ ]*[A-Za-z0-9+/]{300,}={0,2}\s*$"
)


def check_file(name, data):
    if name not in APPROVED:
        raise ValueError(f"Unexpected release file {name}")
    if len(data) > 128 * 1024 or b"\0" in data:
        raise ValueError(f"Unexpected binary or large file {name}")
    try:
        source = data.decode("utf-8")
    except UnicodeDecodeError as error:
        raise ValueError(f"Expected UTF-8 source or text in {name}") from error
    if PRIVATE_CONTENT.search(source):
        raise ValueError(f"Review {name} for embedded binaries or private information")


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args])


def index_entries():
    for entry in git("ls-files", "--stage", "-z").split(b"\0"):
        if not entry:
            continue
        description, name = entry.decode("utf-8").split("\t", 1)
        mode, oid, stage = description.split()
        if mode not in {"100644", "100755"} or stage != "0":
            raise ValueError(f"Expected an ordinary tracked file at {name}")
        yield name, git("cat-file", "blob", oid)


def zip_entries(path):
    with zipfile.ZipFile(path) as archive:
        prefix = None
        for member in archive.infolist():
            name = PurePosixPath(member.filename)
            if (name.is_absolute() or ".." in name.parts or "\\" in member.filename or
                    ":" in member.filename or stat.S_ISLNK(member.external_attr >> 16)):
                raise ValueError(f"Unsafe archive member {member.filename}")
            if member.is_dir():
                continue
            if member.file_size > 128 * 1024:
                raise ValueError(f"Unexpected large file {member.filename}")
            if prefix is None:
                prefix = () if member.filename in APPROVED else name.parts[:1]
            if name.parts[:len(prefix)] != prefix:
                raise ValueError(f"Unexpected archive root at {member.filename}")
            yield "/".join(name.parts[len(prefix):]), archive.read(member)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path, help="check the source ZIP instead of the local index")
    archive = parser.parse_args().archive
    if archive:
        entries = zip_entries(archive)
    elif (ROOT / ".git").exists():
        entries = index_entries()
    else:
        entries = ((name, (ROOT / name).read_bytes()) for name in sorted(APPROVED))
    seen = set()
    for name, data in entries:
        if name in seen:
            raise SystemExit(f"Duplicate release file {name}")
        check_file(name, data)
        seen.add(name)
    if seen != APPROVED:
        raise SystemExit(f"Missing source files {', '.join(sorted(APPROVED - seen))}")
    print(f"Checked {len(seen)} approved source and notice files")


if __name__ == "__main__":
    main()
