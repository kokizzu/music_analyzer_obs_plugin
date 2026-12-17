#!/usr/bin/env python3
"""Move build sample/corpus directories into an external store and symlink them back."""

from __future__ import annotations

import argparse
import fnmatch
import hashlib
import json
import os
from pathlib import Path
import shutil
import sys
import uuid


SAMPLE_DIRECTORY_NAMES = {
    "guitarset",
    "real_note_samples",
    "real_sample_sources",
}
SAMPLE_DIRECTORY_PATTERNS = (
    "*_samples",
    "*_samples_*",
    "*-fixture",
    "*-fixture-*",
    "*-musicnet-fixture",
)


def is_sample_directory(path: Path) -> bool:
    return path.name in SAMPLE_DIRECTORY_NAMES or any(
        fnmatch.fnmatch(path.name, pattern) for pattern in SAMPLE_DIRECTORY_PATTERNS
    )


def resolve_link(path: Path) -> Path:
    target = Path(os.readlink(path))
    return target if target.is_absolute() else (path.parent / target).resolve()


def file_size(path: Path) -> int:
    return sum(entry.stat().st_size for entry in path.rglob("*") if entry.is_file())


def candidates(build: Path) -> list[Path]:
    return sorted(
        (
            path
            for path in build.iterdir()
            if path.is_dir() and not path.is_symlink() and is_sample_directory(path)
        ),
        key=lambda path: path.name,
    )


def tree_identity(root: Path) -> tuple[int, str]:
    """Return total file bytes and a content/path digest without following symlinks."""
    entries: list[tuple[str, str, int, str]] = []
    total_bytes = 0
    for path in sorted(root.rglob("*"), key=lambda item: item.relative_to(root).as_posix()):
        relative = path.relative_to(root).as_posix()
        if path.is_symlink():
            raise RuntimeError(f"refusing to migrate a tree containing a symlink: {path}")
        if path.is_dir():
            entries.append(("dir", relative, 0, ""))
            continue
        if not path.is_file():
            raise RuntimeError(f"unsupported file type in sample tree: {path}")
        digest = hashlib.sha256()
        size = 0
        with path.open("rb") as stream:
            while chunk := stream.read(1024 * 1024):
                size += len(chunk)
                digest.update(chunk)
        total_bytes += size
        entries.append(("file", relative, size, digest.hexdigest()))
    payload = json.dumps(entries, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    return total_bytes, hashlib.sha256(payload).hexdigest()


def build_plan(build: Path, store: Path) -> dict[str, object]:
    if not build.is_dir() or not store.is_dir():
        raise RuntimeError("build directory and external store must both exist")
    cache = store / "build-cache"
    if cache.is_symlink() or (cache.exists() and not cache.is_dir()):
        raise RuntimeError(f"external build-cache must be a real directory: {cache}")
    items: list[dict[str, object]] = []
    for source in candidates(build):
        destination = store / "build-cache" / source.name
        source_bytes, source_digest = tree_identity(source)
        if destination.exists() or destination.is_symlink():
            if destination.is_symlink() or not destination.is_dir():
                raise RuntimeError(f"external destination is not a directory: {destination}")
            destination_bytes, destination_digest = tree_identity(destination)
            if (source_bytes, source_digest) != (destination_bytes, destination_digest):
                raise RuntimeError(f"source and external destination differ: {source} <> {destination}")
            action = "deduplicate"
        else:
            action = "move"
        items.append({
            "name": source.name,
            "action": action,
            "bytes": source_bytes,
            "source_sha256": source_digest,
        })
    return {
        "version": 1,
        "build": str(build.resolve()),
        "store": str(store.resolve()),
        "items": items,
    }


def write_plan(plan: dict[str, object], path: Path) -> int:
    path = path.absolute()
    if path.exists() or path.is_symlink():
        raise RuntimeError(f"refusing to overwrite existing plan: {path}")
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(f".{path.name}.{os.getpid()}.{uuid.uuid4().hex}.tmp")
    try:
        descriptor = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8") as stream:
            json.dump(plan, stream, indent=2)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    except Exception:
        temporary.unlink(missing_ok=True)
        raise
    items = plan["items"]
    total_bytes = sum(int(item["bytes"]) for item in items)
    print(f"sample_build_migration: plan={path} items={len(items)} bytes={total_bytes}")
    for item in items:
        print(
            f"sample_build_migration: {item['action']} "
            f"{plan['build']}/{item['name']} -> "
            f"{plan['store']}/build-cache/{item['name']} bytes={item['bytes']}"
        )
    return 0


def apply_plan(path: Path, expected_build: Path, expected_store: Path) -> int:
    plan = json.loads(path.read_text(encoding="utf-8"))
    build = expected_build.resolve()
    store = expected_store.resolve()
    if plan.get("version") != 1 or plan.get("build") != str(build) or plan.get("store") != str(store):
        raise RuntimeError("migration plan version or roots do not match this checkout")
    cache = store / "build-cache"
    if cache.is_symlink() or (cache.exists() and not cache.is_dir()):
        raise RuntimeError(f"external build-cache must be a real directory: {cache}")
    items = plan.get("items")
    if not isinstance(items, list):
        raise RuntimeError("migration plan has no item list")

    # Check every source and destination before changing any path.
    for item in items:
        name = item.get("name")
        action = item.get("action")
        if not isinstance(name, str) or Path(name).name != name or name in {".", ".."} or not is_sample_directory(Path(name)):
            raise RuntimeError(f"invalid sample directory name in plan: {name!r}")
        if action not in {"move", "deduplicate"}:
            raise RuntimeError(f"invalid action in plan for {name}: {action!r}")
        source = build / name
        destination = store / "build-cache" / name
        if source.is_symlink() or not source.is_dir():
            raise RuntimeError(f"planned source changed or is not a directory: {source}")
        source_bytes, source_digest = tree_identity(source)
        if source_bytes != item.get("bytes") or source_digest != item.get("source_sha256"):
            raise RuntimeError(f"planned source changed since review: {source}")
        if action == "deduplicate":
            if destination.is_symlink() or not destination.is_dir():
                raise RuntimeError(f"planned external duplicate changed: {destination}")
            destination_identity = tree_identity(destination)
            if destination_identity != (source_bytes, source_digest):
                raise RuntimeError(f"external duplicate changed since review: {destination}")
        elif destination.exists() or destination.is_symlink():
            raise RuntimeError(f"external destination appeared since review: {destination}")

    for item in items:
        name = str(item["name"])
        source = build / name
        destination = store / "build-cache" / name
        created_destination = False
        if item["action"] == "move":
            destination.parent.mkdir(parents=True, exist_ok=True)
            temporary_destination = destination.with_name(
                f".{destination.name}.migrating-{uuid.uuid4().hex}"
            )
            try:
                shutil.copytree(source, temporary_destination, copy_function=shutil.copy2)
                if tree_identity(temporary_destination) != (item["bytes"], item["source_sha256"]):
                    raise RuntimeError(f"copied sample tree verification failed: {temporary_destination}")
                temporary_destination.rename(destination)
                created_destination = True
            except Exception:
                if temporary_destination.exists():
                    shutil.rmtree(temporary_destination)
                raise

        backup = source.with_name(f".{source.name}.source-backup-{uuid.uuid4().hex}")
        source.rename(backup)
        try:
            source.symlink_to(destination, target_is_directory=True)
        except Exception:
            backup.rename(source)
            if created_destination:
                shutil.rmtree(destination)
            raise
        shutil.rmtree(backup)
        print(f"sample_build_migration: {item['action']}d={source} target={destination}")
    return 0


def describe(build: Path, store: Path) -> int:
    sample_paths = candidates(build)
    print(f"sample_build_migration: build={build} store={store}")
    for path in sample_paths:
        destination = store / "build-cache" / path.name
        print(
            "sample_build_migration: candidate="
            f"{path} bytes={file_size(path)} destination={destination}"
        )
    return 0


def migrate_one(source: Path, destination: Path) -> None:
    if destination.exists() or destination.is_symlink():
        raise RuntimeError(f"refusing to overwrite external destination {destination}")
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_name(f".{destination.name}.migrating-{uuid.uuid4().hex}")
    source_bytes = file_size(source)
    try:
        shutil.copytree(source, temporary, copy_function=shutil.copy2)
        copied_bytes = file_size(temporary)
        if copied_bytes != source_bytes:
            raise RuntimeError(
                f"copied size mismatch for {source}: source={source_bytes} copied={copied_bytes}"
            )
        temporary.rename(destination)
        shutil.rmtree(source)
        source.symlink_to(destination, target_is_directory=True)
    except Exception:
        if temporary.exists():
            shutil.rmtree(temporary)
        raise
    print(f"sample_build_migration: migrated={source} bytes={source_bytes} target={destination}")


def migrate(build: Path, store: Path) -> int:
    if not store.is_dir():
        print(f"sample_build_migration: external store is unavailable: {store}", file=sys.stderr)
        return 1
    for source in candidates(build):
        migrate_one(source, store / "build-cache" / source.name)
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", required=True, type=Path)
    parser.add_argument("--store", required=True, type=Path)
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument("--status", action="store_true")
    actions.add_argument("--write-plan", type=Path)
    actions.add_argument("--apply-plan", type=Path)
    args = parser.parse_args()
    build = args.build.resolve()
    store = args.store.resolve()
    if not build.is_dir():
        print(f"sample_build_migration: build directory is unavailable: {build}", file=sys.stderr)
        return 1
    try:
        if args.write_plan:
            return write_plan(build_plan(build, store), args.write_plan)
        if args.apply_plan:
            return apply_plan(args.apply_plan, build, store)
        return describe(build, store) if args.status else migrate(build, store)
    except (OSError, RuntimeError, ValueError, json.JSONDecodeError) as error:
        print(f"sample_build_migration: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
