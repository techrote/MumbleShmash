#!/usr/bin/env python3
"""Explicit opt-in acquisition; no dependency is downloaded by CMake or tests."""
import argparse
import pathlib
import subprocess

PINS = {
    "xxhash": ("https://github.com/Cyan4973/xxHash.git", "e626a72bc2321cd320e953a0ccf1584cad60f363"),
    "rapid": ("https://github.com/Nicoshev/rapidhash.git", "1ae7842f59f25929a338e5a76e3fa350673e48e1"),
    "blake3": ("https://github.com/BLAKE3-team/BLAKE3.git", "df610ddc3b93841ffc59a87e3da659a15910eb46"),
    "picosha2": ("https://github.com/okdshin/PicoSHA2.git", "161cb3fc4170fa7a3eca9e582cebd27cc4d1fe29"),
    "sha-intrinsics": ("https://github.com/noloader/SHA-Intrinsics.git", "d03795497f3e4576083fc2cd8fe0b924f24d0bb2"),
}

def git(path, *args):
    return subprocess.check_output(["git", "-C", str(path), "-c", "core.autocrlf=false", *args], text=True).strip()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--dir", required=True, type=pathlib.Path)
    p.add_argument("--only", nargs="+", choices=PINS, default=list(PINS))
    p.add_argument("--verify-only", action="store_true")
    a = p.parse_args()
    a.dir.mkdir(parents=True, exist_ok=True)
    for name in a.only:
        url, revision = PINS[name]
        path = a.dir / name
        if not path.exists() and not a.verify_only:
            path.mkdir()
            git(path, "init")
            git(path, "fetch", "--depth=1", url, revision)
            git(path, "checkout", "--detach", "FETCH_HEAD")
        if git(path, "rev-parse", "HEAD") != revision:
            raise SystemExit(f"{name}: wrong commit (do not overwrite local changes)")
        if git(path, "status", "--porcelain", "--untracked-files=all"):
            raise SystemExit(f"{name}: dirty checkout")
        # Git verifies object identity; fsck checks the acquired objects.
        git(path, "fsck", "--full", "--no-dangling")
        print(f"{name}: {revision} clean")
if __name__ == "__main__":
    main()
