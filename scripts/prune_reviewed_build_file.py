#!/usr/bin/env python3
"""Plan, remove, and verify one explicitly reviewed build file."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import sys
import time
import uuid


def relative_path(value: str) -> Path:
    path = Path(value)
    if path.is_absolute() or not path.parts or ".." in path.parts:
        raise RuntimeError(f"build file path must be relative and stay under build/: {value!r}")
    return path


def resolve_file(build: Path, value: str, *, must_exist: bool = True) -> tuple[Path, Path]:
    build = build.resolve(strict=True)
    relative = relative_path(value)
    path = build / relative
    cursor = build
    for component in relative.parts:
        cursor = cursor / component
        if cursor.is_symlink():
            raise RuntimeError(f"refusing a path through a symlink: {relative.as_posix()}")
    if must_exist:
        resolved = path.resolve(strict=True)
        if not resolved.is_relative_to(build):
            raise RuntimeError(f"build file resolves outside build/: {relative.as_posix()}")
        metadata = path.lstat()
        if not stat.S_ISREG(metadata.st_mode):
            raise RuntimeError(f"not a regular build file: {relative.as_posix()}")
    return path, relative


def file_identity(path: Path) -> tuple[int, int, str]:
    before = path.lstat()
    if not stat.S_ISREG(before.st_mode):
        raise RuntimeError(f"not a regular non-symlink file: {path}")
    digest = hashlib.sha256()
    size = 0
    with path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            size += len(chunk)
            digest.update(chunk)
    after = path.lstat()
    if (before.st_size, before.st_mtime_ns, before.st_ino) != (
        after.st_size,
        after.st_mtime_ns,
        after.st_ino,
    ) or size != after.st_size:
        raise RuntimeError(f"build file changed while being inspected: {path}")
    return size, after.st_mtime_ns, digest.hexdigest()


def build_plan(build: Path, value: str) -> dict[str, object]:
    build = build.resolve(strict=True)
    path, relative = resolve_file(build, value)
    size, modified_ns, digest = file_identity(path)
    return {
        "version": 1,
        "build": str(build),
        "created_at_ns": time.time_ns(),
        "items": [{
            "path": relative.as_posix(),
            "size": size,
            "mtime_ns": modified_ns,
            "sha256": digest,
        }],
    }


def load_plan(manifest: Path, expected_build: Path) -> tuple[Path, list[dict[str, object]]]:
    plan = json.loads(manifest.read_text(encoding="utf-8"))
    build = expected_build.resolve(strict=True)
    items = plan.get("items")
    if plan.get("version") != 1 or plan.get("build") != str(build):
        raise RuntimeError("cleanup plan version or build root does not match")
    if not isinstance(items, list) or len(items) != 1 or not isinstance(items[0], dict):
        raise RuntimeError("cleanup plan must contain exactly one reviewed file")
    return build, items


def write_plan(plan: dict[str, object], manifest: Path) -> int:
    manifest = manifest.absolute()
    if manifest.is_symlink() or (manifest.exists() and not manifest.is_file()):
        raise RuntimeError(f"refusing to replace non-file plan path: {manifest}")
    if manifest.exists():
        verify_plan(manifest, Path(str(plan["build"])))
    manifest.parent.mkdir(parents=True, exist_ok=True)
    temporary = manifest.with_name(f".{manifest.name}.{os.getpid()}.{uuid.uuid4().hex}.tmp")
    try:
        descriptor = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8") as stream:
            json.dump(plan, stream, indent=2)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, manifest)
    except Exception:
        temporary.unlink(missing_ok=True)
        raise
    for item in plan["items"]:
        print(f"reviewed_build_prune: delete {plan['build']}/{item['path']} "
              f"bytes={item['size']} sha256={item['sha256']}")
    print(f"reviewed_build_prune: plan={manifest} files=1 bytes={plan['items'][0]['size']}")
    return 0


def apply_plan(manifest: Path, expected_build: Path) -> int:
    build, items = load_plan(manifest, expected_build)
    selected: list[Path] = []
    for item in items:
        value = item.get("path")
        if not isinstance(value, str):
            raise RuntimeError("cleanup plan contains a malformed path")
        path, relative = resolve_file(build, value)
        size, modified_ns, digest = file_identity(path)
        if (
            size != item.get("size")
            or modified_ns != item.get("mtime_ns")
            or digest != item.get("sha256")
        ):
            raise RuntimeError(f"planned build file changed since review: {relative.as_posix()}")
        selected.append(path)

    for path in selected:
        path.unlink()
        print(f"reviewed_build_prune: removed {path}")
    print(f"reviewed_build_prune: removed_files={len(selected)}")
    return 0


def verify_plan(manifest: Path, expected_build: Path) -> int:
    build, items = load_plan(manifest, expected_build)
    for item in items:
        value = item.get("path")
        if not isinstance(value, str):
            raise RuntimeError("cleanup plan contains a malformed path")
        path, relative = resolve_file(build, value, must_exist=False)
        if os.path.lexists(path):
            raise RuntimeError(f"planned build file still exists: {relative.as_posix()}")
    print(f"reviewed_build_prune: verified_absent_files={len(items)}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("plan", "apply", "verify"))
    parser.add_argument("--build", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--path", help="one exact path relative to the build directory")
    args = parser.parse_args()
    try:
        if args.action == "plan":
            if not args.path:
                raise RuntimeError("plan requires --path")
            return write_plan(build_plan(args.build, args.path), args.manifest)
        if args.action == "apply":
            return apply_plan(args.manifest, args.build)
        return verify_plan(args.manifest, args.build)
    except (OSError, RuntimeError, ValueError, json.JSONDecodeError) as error:
        print(f"reviewed_build_prune: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
