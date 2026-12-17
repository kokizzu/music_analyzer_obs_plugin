#!/usr/bin/env python3
"""Safely configure the external store used for large instrument corpora."""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import sys


def describe(link: Path, target: Path, label: str = "instrument_sample_store") -> int:
    if link.is_symlink():
        actual = Path(os.readlink(link))
        if not actual.is_absolute():
            actual = (link.parent / actual).resolve()
        print(f"{label}: link={link} target={actual}")
        print(f"{label}: target_exists={actual.is_dir()}")
        return 0 if actual == target and actual.is_dir() else 1
    if link.exists():
        print(f"{label}: {link} is an existing directory or file; refusing to replace it", file=sys.stderr)
        return 1
    print(f"{label}: link_missing={link} expected_target={target}")
    return 1


def configure(link: Path, target: Path, label: str = "instrument_sample_store") -> int:
    if not target.is_dir():
        print(f"{label}: target directory is unavailable: {target}", file=sys.stderr)
        return 1
    if link.is_symlink() or link.exists():
        return describe(link, target, label)
    link.parent.mkdir(parents=True, exist_ok=True)
    link.symlink_to(target, target_is_directory=True)
    print(f"{label}: created {link} -> {target}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--link", required=True, type=Path)
    parser.add_argument("--target", required=True, type=Path)
    parser.add_argument("--status", action="store_true")
    parser.add_argument("--label", default="instrument_sample_store")
    args = parser.parse_args()
    link = args.link.absolute()
    target = args.target.absolute()
    return describe(link, target, args.label) if args.status else configure(link, target, args.label)


if __name__ == "__main__":
    raise SystemExit(main())
