#!/usr/bin/env python3
"""Plan, remove, and verify stale process-suffixed temporaries in build/."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import time
import uuid


TEMP_NAME = re.compile(r".+\.(\d+)\.tmp$")


def process_is_running(pid: int) -> bool:
    proc_root = Path("/proc")
    if not proc_root.is_dir():
        raise RuntimeError("cannot safely check temporary-file owners without /proc")
    return (proc_root / str(pid)).exists()


def file_identity(path: Path) -> tuple[int, int, str]:
    before = path.stat(follow_symlinks=False)
    if not path.is_file() or path.is_symlink():
        raise RuntimeError(f"not a regular non-symlink file: {path}")
    digest = hashlib.sha256()
    size = 0
    with path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            size += len(chunk)
            digest.update(chunk)
    after = path.stat(follow_symlinks=False)
    if (before.st_size, before.st_mtime_ns, before.st_ino) != (
        after.st_size,
        after.st_mtime_ns,
        after.st_ino,
    ) or size != after.st_size:
        raise RuntimeError(f"temporary changed while being inspected: {path}")
    return size, after.st_mtime_ns, digest.hexdigest()


def build_plan(build: Path, minimum_age_days: float, now_ns: int | None = None) -> dict[str, object]:
    if minimum_age_days <= 0:
        raise RuntimeError("minimum age must be greater than zero")
    build = build.resolve()
    if not build.is_dir():
        raise RuntimeError(f"build directory is unavailable: {build}")
    created_at_ns = time.time_ns() if now_ns is None else now_ns
    cutoff_ns = created_at_ns - int(minimum_age_days * 24 * 60 * 60 * 1_000_000_000)
    items: list[dict[str, object]] = []
    for path in sorted(build.iterdir(), key=lambda item: item.name):
        match = TEMP_NAME.fullmatch(path.name)
        if not match or path.is_symlink() or not path.is_file():
            continue
        pid = int(match.group(1))
        size, modified_ns, digest = file_identity(path)
        if modified_ns > cutoff_ns or process_is_running(pid):
            continue
        items.append({
            "name": path.name,
            "pid": pid,
            "size": size,
            "mtime_ns": modified_ns,
            "sha256": digest,
        })
    return {
        "version": 1,
        "build": str(build),
        "created_at_ns": created_at_ns,
        "cutoff_ns": cutoff_ns,
        "minimum_age_days": minimum_age_days,
        "items": items,
    }


def write_plan(plan: dict[str, object], manifest: Path) -> int:
    manifest = manifest.absolute()
    if manifest.is_symlink() or (manifest.exists() and not manifest.is_file()):
        raise RuntimeError(f"refusing to replace non-file plan path: {manifest}")
    if manifest.exists():
        previous = json.loads(manifest.read_text(encoding="utf-8"))
        if previous.get("build") != plan.get("build"):
            raise RuntimeError(f"refusing to replace a plan for another build root: {manifest}")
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
    items = plan["items"]
    total_bytes = sum(int(item["size"]) for item in items)
    print(
        f"build_temp_prune: plan={manifest} candidates={len(items)} "
        f"bytes={total_bytes} minimum_age_days={plan['minimum_age_days']}"
    )
    for item in items:
        modified = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(int(item["mtime_ns"]) / 1_000_000_000))
        print(f"build_temp_prune: delete {plan['build']}/{item['name']} bytes={item['size']} mtime={modified}")
    return 0


def apply_plan(manifest: Path, expected_build: Path) -> int:
    plan = json.loads(manifest.read_text(encoding="utf-8"))
    build = expected_build.resolve()
    if plan.get("version") != 1 or plan.get("build") != str(build):
        raise RuntimeError("cleanup plan version or build root does not match")
    cutoff_ns = plan.get("cutoff_ns")
    items = plan.get("items")
    if not isinstance(cutoff_ns, int) or not isinstance(items, list):
        raise RuntimeError("cleanup plan is malformed")

    selected: list[Path] = []
    for item in items:
        if not isinstance(item, dict):
            raise RuntimeError("cleanup plan contains a malformed item")
        name = item.get("name")
        match = TEMP_NAME.fullmatch(name) if isinstance(name, str) else None
        if not match or Path(name).name != name or int(match.group(1)) != item.get("pid"):
            raise RuntimeError(f"invalid temporary path in plan: {name!r}")
        path = build / name
        size, modified_ns, digest = file_identity(path)
        if (
            size != item.get("size")
            or modified_ns != item.get("mtime_ns")
            or digest != item.get("sha256")
            or modified_ns > cutoff_ns
        ):
            raise RuntimeError(f"planned temporary changed since review: {path}")
        if process_is_running(int(item["pid"])):
            raise RuntimeError(f"planned temporary owner is active: pid={item['pid']} path={path}")
        selected.append(path)

    # Validate every planned path before removing any one of them.
    for path in selected:
        path.unlink()
        print(f"build_temp_prune: removed {path}")
    print(f"build_temp_prune: removed_files={len(selected)}")
    return 0


def verify_plan(manifest: Path, expected_build: Path) -> int:
    plan = json.loads(manifest.read_text(encoding="utf-8"))
    build = expected_build.resolve()
    items = plan.get("items")
    if plan.get("version") != 1 or plan.get("build") != str(build) or not isinstance(items, list):
        raise RuntimeError("cleanup plan version, build root, or item list does not match")
    for item in items:
        if not isinstance(item, dict):
            raise RuntimeError("cleanup plan contains a malformed item")
        name = item.get("name")
        match = TEMP_NAME.fullmatch(name) if isinstance(name, str) else None
        if not match or Path(name).name != name or int(match.group(1)) != item.get("pid"):
            raise RuntimeError(f"invalid temporary path in plan: {name!r}")
        path = build / name
        if os.path.lexists(path):
            raise RuntimeError(f"planned temporary still exists: {path}")
    print(f"build_temp_prune: verified_absent_files={len(items)}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("plan", "apply", "verify"))
    parser.add_argument("--build", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--minimum-age-days", type=float, default=30.0)
    args = parser.parse_args()
    try:
        if args.action == "plan":
            return write_plan(build_plan(args.build, args.minimum_age_days), args.manifest)
        if args.action == "apply":
            return apply_plan(args.manifest, args.build)
        return verify_plan(args.manifest, args.build)
    except (OSError, RuntimeError, ValueError, json.JSONDecodeError) as error:
        print(f"build_temp_prune: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
