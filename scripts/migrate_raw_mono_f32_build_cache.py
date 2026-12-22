#!/usr/bin/env python3
"""Move generated mono-float replay files to InstrumentSamples with rollback."""

from __future__ import annotations

import argparse
import errno
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import stat
import sys
import time
import uuid


DESTINATION_RELATIVE = Path("build-cache/music_analyzer_raw_mono_f32")
BACKUP_DIRECTORY_NAME = ".raw-mono-f32-migration-backup"
CHUNK_BYTES = 1024 * 1024
CHECKPOINT_ITEMS = 50
SSHFS_MOUNT = Path("/media/kyz/sshflashtor")
SSHFS_INSTRUMENT_STORE = SSHFS_MOUNT / "InstrumentSamples"


def lexical_exists(path: Path) -> bool:
    return os.path.lexists(path)


def json_bytes(value: object) -> bytes:
    return (json.dumps(value, sort_keys=True, indent=2) + "\n").encode("utf-8")


def atomic_write_json(path: Path, value: object) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(f".{path.name}.{os.getpid()}.{uuid.uuid4().hex}.tmp")
    descriptor = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    try:
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(json_bytes(value))
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    except Exception:
        temporary.unlink(missing_ok=True)
        raise


def hash_file(path: Path) -> tuple[int, str]:
    if path.is_symlink() or not path.is_file():
        raise RuntimeError(f"expected a regular file: {path}")
    before = path.stat(follow_symlinks=False)
    digest = hashlib.sha256()
    size = 0
    with path.open("rb") as stream:
        while chunk := stream.read(CHUNK_BYTES):
            size += len(chunk)
            digest.update(chunk)
    after = path.stat(follow_symlinks=False)
    identity_before = (before.st_dev, before.st_ino, before.st_size, before.st_mtime_ns)
    identity_after = (after.st_dev, after.st_ino, after.st_size, after.st_mtime_ns)
    if identity_before != identity_after or size != after.st_size:
        raise RuntimeError(f"file changed while being hashed: {path}")
    return size, digest.hexdigest()


def raw_mono_files(build: Path) -> list[Path]:
    result: list[Path] = []
    backup_root = build / BACKUP_DIRECTORY_NAME
    build_device = build.stat().st_dev
    for root, directories, files in os.walk(build, followlinks=False):
        current = Path(root)
        kept_directories = []
        for name in directories:
            directory = current / name
            if directory == backup_root or directory.is_symlink():
                continue
            if directory.stat(follow_symlinks=False).st_dev != build_device:
                continue
            kept_directories.append(name)
        directories[:] = sorted(kept_directories)
        for name in files:
            if not name.endswith(".f32"):
                continue
            path = current / name
            if path.is_symlink():
                continue
            try:
                mode = path.lstat().st_mode
            except FileNotFoundError as error:
                raise RuntimeError(f"file disappeared during scan: {path}") from error
            if stat.S_ISREG(mode):
                if path.stat(follow_symlinks=False).st_dev == build_device:
                    result.append(path)
    return sorted(result, key=lambda item: item.relative_to(build).as_posix())


def item_identity(item: dict[str, object]) -> dict[str, object]:
    return {
        "relative": item["relative"],
        "bytes": item["bytes"],
        "sha256": item["sha256"],
        "mode": item["mode"],
        "mtime_ns": item["mtime_ns"],
    }


def plan_id_for(build: str, store: str, items: list[dict[str, object]]) -> str:
    payload = {
        "version": 1,
        "build": build,
        "store": store,
        "destination_relative": DESTINATION_RELATIVE.as_posix(),
        "items": [item_identity(item) for item in items],
    }
    return hashlib.sha256(json_bytes(payload)).hexdigest()


def ensure_store_layout(store: Path, *, create_destination_root: bool) -> Path:
    if not store.is_dir() or store.is_symlink():
        raise RuntimeError(f"InstrumentSamples must be an existing real directory: {store}")
    cache = store / "build-cache"
    if lexical_exists(cache) and (cache.is_symlink() or not cache.is_dir()):
        raise RuntimeError(f"build-cache must be a real directory: {cache}")
    if create_destination_root and not cache.exists():
        cache.mkdir()
    destination_root = store / DESTINATION_RELATIVE
    if lexical_exists(destination_root) and (destination_root.is_symlink() or not destination_root.is_dir()):
        raise RuntimeError(f"raw mono destination root must be a real directory: {destination_root}")
    if create_destination_root and not destination_root.exists():
        destination_root.mkdir(parents=True)
    return destination_root


def ensure_safe_parents(root: Path, relative: str, *, create: bool) -> None:
    parsed = PurePosixPath(relative)
    current = root
    if current.is_symlink() or not current.is_dir():
        raise RuntimeError(f"path root is missing or unsafe: {current}")
    for part in parsed.parts[:-1]:
        current = current / part
        if lexical_exists(current):
            if current.is_symlink() or not current.is_dir():
                raise RuntimeError(f"path parent is not a real directory: {current}")
        elif create:
            current.mkdir()
        else:
            raise RuntimeError(f"path parent is missing: {current}")


def build_plan(build: Path, store: Path) -> dict[str, object]:
    build = build.resolve(strict=True)
    store = store.resolve(strict=True)
    if not build.is_dir() or not store.is_dir():
        raise RuntimeError("build and InstrumentSamples must both be directories")
    destination_root = ensure_store_layout(store, create_destination_root=False)
    if lexical_exists(destination_root):
        raise RuntimeError(f"refusing to reuse an existing raw mono cache: {destination_root}")

    items: list[dict[str, object]] = []
    total_bytes = 0
    for source in raw_mono_files(build):
        relative = source.relative_to(build).as_posix()
        size, digest = hash_file(source)
        info = source.stat(follow_symlinks=False)
        items.append({
            "relative": relative,
            "bytes": size,
            "sha256": digest,
            "mode": stat.S_IMODE(info.st_mode),
            "mtime_ns": info.st_mtime_ns,
            "state": "planned",
            "backup_state": "not-created",
        })
        total_bytes += size
    if not items:
        raise RuntimeError(f"no regular .f32 files found under {build}")
    filesystem = os.statvfs(store)
    available = filesystem.f_bavail * filesystem.f_frsize
    if total_bytes > available:
        raise RuntimeError(f"not enough free space: need {total_bytes} bytes, have {available}")
    build_string, store_string = str(build), str(store)
    return {
        "version": 1,
        "build": build_string,
        "store": store_string,
        "destination_relative": DESTINATION_RELATIVE.as_posix(),
        "backup_directory_name": BACKUP_DIRECTORY_NAME,
        "plan_id": plan_id_for(build_string, store_string, items),
        "items": items,
    }


def write_new_json(path: Path, value: object) -> None:
    if lexical_exists(path):
        raise RuntimeError(f"refusing to overwrite an existing manifest: {path}")
    atomic_write_json(path, value)


def load_manifest(path: Path, expected_build: Path, expected_store: Path) -> dict[str, object]:
    manifest = json.loads(path.read_text(encoding="utf-8"))
    build = expected_build.resolve(strict=True)
    store = expected_store.resolve(strict=False)
    if manifest.get("version") != 1 or manifest.get("build") != str(build) or manifest.get("store") != str(store):
        raise RuntimeError("manifest version or roots do not match this checkout and sample store")
    if manifest.get("destination_relative") != DESTINATION_RELATIVE.as_posix():
        raise RuntimeError("manifest destination is not the expected raw mono cache")
    items = manifest.get("items")
    if not isinstance(items, list) or not items:
        raise RuntimeError("manifest has no file list")
    seen: set[str] = set()
    for item in items:
        if not isinstance(item, dict):
            raise RuntimeError("manifest contains an invalid file entry")
        relative = item.get("relative")
        if not isinstance(relative, str):
            raise RuntimeError("manifest contains an invalid relative path")
        parsed = PurePosixPath(relative)
        if parsed.is_absolute() or not parsed.parts or any(part in {"", ".", ".."} for part in parsed.parts) or not relative.endswith(".f32"):
            raise RuntimeError(f"unsafe path in manifest: {relative!r}")
        if relative in seen:
            raise RuntimeError(f"duplicate path in manifest: {relative}")
        seen.add(relative)
        if not isinstance(item.get("bytes"), int) or item["bytes"] < 0:
            raise RuntimeError(f"invalid size in manifest: {relative}")
        if not isinstance(item.get("sha256"), str) or len(item["sha256"]) != 64:
            raise RuntimeError(f"invalid digest in manifest: {relative}")
        if item.get("state") not in {"planned", "migrated", "rolled-back"}:
            raise RuntimeError(f"invalid migration state for {relative}: {item.get('state')!r}")
        if item.get("backup_state") not in {"not-created", "present", "restored"}:
            raise RuntimeError(f"invalid backup state for {relative}: {item.get('backup_state')!r}")
    if manifest.get("plan_id") != plan_id_for(str(build), str(store), items):
        raise RuntimeError("manifest content does not match its recorded plan id")
    return manifest


def source_path(manifest: dict[str, object], item: dict[str, object]) -> Path:
    return Path(str(manifest["build"])) / str(item["relative"])


def destination_path(manifest: dict[str, object], item: dict[str, object]) -> Path:
    return Path(str(manifest["store"])) / DESTINATION_RELATIVE / str(item["relative"])


def backup_path(manifest: dict[str, object], item: dict[str, object]) -> Path:
    return Path(str(manifest["build"])) / BACKUP_DIRECTORY_NAME / str(item["relative"])


def assert_identity(path: Path, item: dict[str, object]) -> None:
    size, digest = hash_file(path)
    if size != item["bytes"] or digest != item["sha256"]:
        raise RuntimeError(f"content differs from the reviewed manifest: {path}")


def assert_link(path: Path, destination: Path) -> None:
    if not path.is_symlink() or os.readlink(path) != str(destination):
        raise RuntimeError(f"expected original path to link to {destination}: {path}")


def copy_verified(source: Path, target: Path, item: dict[str, object]) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    temporary = target.with_name(f".{target.name}.copying-{uuid.uuid4().hex}")
    source_fd = os.open(source, os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0))
    try:
        target_fd = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL, int(item["mode"]))
        digest = hashlib.sha256()
        size = 0
        with os.fdopen(source_fd, "rb") as input_stream, os.fdopen(target_fd, "wb") as output_stream:
            before = os.fstat(input_stream.fileno())
            while chunk := input_stream.read(CHUNK_BYTES):
                output_stream.write(chunk)
                digest.update(chunk)
                size += len(chunk)
            after = os.fstat(input_stream.fileno())
            output_stream.flush()
            os.fchmod(output_stream.fileno(), int(item["mode"]))
            os.fsync(output_stream.fileno())
        if (before.st_dev, before.st_ino, before.st_size, before.st_mtime_ns) != (
            after.st_dev, after.st_ino, after.st_size, after.st_mtime_ns
        ):
            raise RuntimeError(f"source changed during copy: {source}")
        if size != item["bytes"] or digest.hexdigest() != item["sha256"]:
            raise RuntimeError(f"source changed since plan: {source}")
        os.utime(temporary, ns=(after.st_atime_ns, int(item["mtime_ns"])))
        assert_identity(temporary, item)
        os.replace(temporary, target)
    except Exception:
        temporary.unlink(missing_ok=True)
        raise


def ensure_backup_parent(path: Path, build: Path) -> None:
    root = build / BACKUP_DIRECTORY_NAME
    if lexical_exists(root) and (root.is_symlink() or not root.is_dir()):
        raise RuntimeError(f"backup root must be a real directory: {root}")
    root.mkdir(exist_ok=True)
    relative_parent = path.parent.relative_to(root)
    current = root
    for part in relative_parent.parts:
        current = current / part
        if lexical_exists(current):
            if current.is_symlink() or not current.is_dir():
                raise RuntimeError(f"backup path is blocked by a non-directory: {current}")
        else:
            current.mkdir()


def apply_item(manifest: dict[str, object], item: dict[str, object]) -> None:
    source = source_path(manifest, item)
    destination = destination_path(manifest, item)
    backup = backup_path(manifest, item)
    build = Path(str(manifest["build"]))
    relative = str(item["relative"])
    ensure_safe_parents(build, relative, create=False)
    destination_root = Path(str(manifest["store"])) / DESTINATION_RELATIVE
    ensure_safe_parents(destination_root, relative, create=True)

    if source.is_symlink():
        assert_link(source, destination)
        assert_identity(destination, item)
        if not backup.is_file() or backup.is_symlink():
            raise RuntimeError(f"rollback copy is missing or unsafe: {backup}")
        assert_identity(backup, item)
        item["state"] = "migrated"
        item["backup_state"] = "present"
        return

    if not lexical_exists(source) and lexical_exists(backup):
        assert_identity(backup, item)
        assert_identity(destination, item)
        source.parent.mkdir(parents=True, exist_ok=True)
        source.symlink_to(destination)
        item["state"] = "migrated"
        item["backup_state"] = "present"
        return

    if source.is_symlink() or not source.is_file():
        raise RuntimeError(f"planned source is missing or not a regular file: {source}")
    if lexical_exists(backup):
        raise RuntimeError(f"unexpected rollback path already exists: {backup}")
    if lexical_exists(destination):
        if destination.is_symlink() or not destination.is_file():
            raise RuntimeError(f"external destination is not a regular file: {destination}")
        assert_identity(source, item)
        assert_identity(destination, item)
    else:
        copy_verified(source, destination, item)

    ensure_backup_parent(backup, build)
    os.replace(source, backup)
    try:
        source.symlink_to(destination)
    except Exception:
        os.replace(backup, source)
        raise
    item["state"] = "migrated"
    item["backup_state"] = "present"


def apply_manifest(path: Path, build: Path, store: Path) -> int:
    manifest = load_manifest(path, build, store)
    ensure_store_layout(store.resolve(strict=True), create_destination_root=True)
    items = manifest["items"]
    changed = 0
    started = time.monotonic()
    for index, item in enumerate(items, 1):
        if item["state"] != "migrated":
            apply_item(manifest, item)
            changed += 1
        elif not source_path(manifest, item).is_symlink():
            raise RuntimeError(f"migrated path is no longer a symlink: {source_path(manifest, item)}")
        if changed and changed % CHECKPOINT_ITEMS == 0:
            atomic_write_json(path, manifest)
        if index % 100 == 0 or index == len(items):
            print(f"raw_mono_f32: applied={index}/{len(items)} elapsed_seconds={time.monotonic() - started:.1f}", flush=True)
    atomic_write_json(path, manifest)
    return 0


def verify_manifest(path: Path, build: Path, store: Path, cleanup_path: Path | None = None) -> int:
    manifest = load_manifest(path, build, store)
    cleanup_states = cleanup_state_by_relative(cleanup_path, manifest) if cleanup_path and lexical_exists(cleanup_path) else {}
    for item in manifest["items"]:
        if item["state"] != "migrated":
            raise RuntimeError(f"file has not migrated: {item['relative']}")
        source = source_path(manifest, item)
        destination = destination_path(manifest, item)
        backup = backup_path(manifest, item)
        ensure_safe_parents(Path(str(manifest["build"])), str(item["relative"]), create=False)
        ensure_safe_parents(Path(str(manifest["store"])) / DESTINATION_RELATIVE, str(item["relative"]), create=False)
        assert_link(source, destination)
        assert_identity(destination, item)
        if cleanup_states.get(str(item["relative"])) == "complete":
            if lexical_exists(backup):
                raise RuntimeError(f"cleaned rollback path still exists: {backup}")
        else:
            assert_identity(backup, item)
    print(f"raw_mono_f32: verified={len(manifest['items'])} bytes={sum(int(item['bytes']) for item in manifest['items'])}")
    return 0


def rollback_manifest(path: Path, build: Path, store: Path) -> int:
    manifest = load_manifest(path, build, store)
    for index, item in enumerate(manifest["items"], 1):
        source = source_path(manifest, item)
        destination = destination_path(manifest, item)
        backup = backup_path(manifest, item)
        ensure_safe_parents(Path(str(manifest["build"])), str(item["relative"]), create=False)
        if source.is_symlink():
            assert_link(source, destination)
            if lexical_exists(backup):
                assert_identity(backup, item)
                source.unlink()
                os.replace(backup, source)
            else:
                assert_identity(destination, item)
                temporary = source.with_name(f".{source.name}.rollback-{uuid.uuid4().hex}")
                copy_verified(destination, temporary, item)
                source.unlink()
                os.replace(temporary, source)
            item["state"] = "rolled-back"
            item["backup_state"] = "restored"
        elif source.is_file() and not source.is_symlink():
            assert_identity(source, item)
            item["state"] = "rolled-back"
            item["backup_state"] = "restored"
        elif lexical_exists(backup):
            assert_identity(backup, item)
            source.parent.mkdir(parents=True, exist_ok=True)
            os.replace(backup, source)
            item["state"] = "rolled-back"
            item["backup_state"] = "restored"
        else:
            raise RuntimeError(f"cannot safely restore original path: {source}")
        if index % CHECKPOINT_ITEMS == 0 or index == len(manifest["items"]):
            atomic_write_json(path, manifest)
    print(f"raw_mono_f32: rolled_back={len(manifest['items'])}")
    return 0


def cleanup_state_by_relative(path: Path, manifest: dict[str, object]) -> dict[str, str]:
    cleanup = json.loads(path.read_text(encoding="utf-8"))
    if cleanup.get("version") != 1 or cleanup.get("plan_id") != manifest.get("plan_id"):
        raise RuntimeError("cleanup manifest does not match the migration plan")
    entries = cleanup.get("items")
    if not isinstance(entries, list):
        raise RuntimeError("cleanup manifest has no reviewed paths")
    result: dict[str, str] = {}
    for entry in entries:
        if not isinstance(entry, dict) or not isinstance(entry.get("relative"), str):
            raise RuntimeError("cleanup manifest contains an invalid entry")
        relative = entry["relative"]
        if relative in result or entry.get("state") not in {"planned", "deleting", "complete"}:
            raise RuntimeError(f"invalid or duplicate cleanup entry: {relative}")
        result[relative] = entry["state"]
    return result


def plan_cleanup(manifest_path: Path, cleanup_path: Path, build: Path, store: Path) -> int:
    manifest = load_manifest(manifest_path, build, store)
    entries = []
    for item in manifest["items"]:
        if item["state"] != "migrated" or item["backup_state"] != "present":
            raise RuntimeError(f"file is not migrated with a rollback copy: {item['relative']}")
        entries.append({
            "relative": item["relative"],
            "backup_path": str(backup_path(manifest, item)),
            "bytes": item["bytes"],
            "sha256": item["sha256"],
            "state": "planned",
        })
    cleanup = {"version": 1, "plan_id": manifest["plan_id"], "items": entries}
    write_new_json(cleanup_path, cleanup)
    total_bytes = sum(int(item["bytes"]) for item in entries)
    print(f"raw_mono_f32: cleanup_plan={cleanup_path} exact_files={len(entries)} bytes={total_bytes}")
    return 0


def cleanup_backups(manifest_path: Path, cleanup_path: Path, build: Path, store: Path) -> int:
    manifest = load_manifest(manifest_path, build, store)
    cleanup = json.loads(cleanup_path.read_text(encoding="utf-8"))
    if cleanup.get("version") != 1 or cleanup.get("plan_id") != manifest.get("plan_id"):
        raise RuntimeError("cleanup manifest does not match the migration plan")
    entries = cleanup.get("items")
    if not isinstance(entries, list) or len(entries) != len(manifest["items"]):
        raise RuntimeError("cleanup manifest does not list every reviewed backup")
    by_relative = {str(item["relative"]): item for item in manifest["items"]}
    for entry in entries:
        relative = entry.get("relative") if isinstance(entry, dict) else None
        if not isinstance(relative, str) or relative not in by_relative:
            raise RuntimeError(f"cleanup manifest has an unreviewed path: {relative!r}")
        item = by_relative[relative]
        expected_backup = backup_path(manifest, item)
        if entry.get("backup_path") != str(expected_backup) or entry.get("bytes") != item["bytes"] or entry.get("sha256") != item["sha256"]:
            raise RuntimeError(f"cleanup selection changed for {relative}")

    # Verify every destination and every remaining rollback copy before deleting
    # any local backup. A lost mount or changed file therefore leaves all copies.
    state_by_relative = cleanup_state_by_relative(cleanup_path, manifest)
    for item in manifest["items"]:
        if item["state"] != "migrated":
            raise RuntimeError(f"file has not migrated: {item['relative']}")
        assert_link(source_path(manifest, item), destination_path(manifest, item))
        ensure_safe_parents(Path(str(manifest["store"])) / DESTINATION_RELATIVE, str(item["relative"]), create=False)
        assert_identity(destination_path(manifest, item), item)
        state = state_by_relative[str(item["relative"])]
        backup = backup_path(manifest, item)
        if state == "complete":
            if lexical_exists(backup):
                raise RuntimeError(f"completed rollback path still exists: {backup}")
        elif lexical_exists(backup):
            assert_identity(backup, item)
        elif state != "deleting":
            raise RuntimeError(f"planned rollback path is missing: {backup}")

    started = time.monotonic()
    for offset in range(0, len(entries), CHECKPOINT_ITEMS):
        batch = entries[offset:offset + CHECKPOINT_ITEMS]
        for entry in batch:
            if entry["state"] == "planned":
                entry["state"] = "deleting"
        atomic_write_json(cleanup_path, cleanup)
        for entry in batch:
            backup = Path(entry["backup_path"])
            if lexical_exists(backup):
                if backup.is_symlink() or not backup.is_file():
                    raise RuntimeError(f"cleanup target is not a regular file: {backup}")
                backup.unlink()
            entry["state"] = "complete"
        atomic_write_json(cleanup_path, cleanup)
        print(f"raw_mono_f32: cleaned={min(offset + len(batch), len(entries))}/{len(entries)}", flush=True)
    print(f"raw_mono_f32: rollback_copies_removed={len(entries)} elapsed_seconds={time.monotonic() - started:.1f}")
    return 0


def planned_backup_directories(manifest: dict[str, object]) -> list[Path]:
    root = Path(str(manifest["build"])) / BACKUP_DIRECTORY_NAME
    directories: set[Path] = set()
    for item in manifest["items"]:
        current = backup_path(manifest, item).parent
        while current == root or root in current.parents:
            directories.add(current)
            if current == root:
                break
            current = current.parent
    return sorted(directories, key=lambda item: (len(item.parts), str(item)), reverse=True)


def empty_directory_plan_id(plan_id: str, paths: list[str]) -> str:
    payload = {"version": 1, "plan_id": plan_id, "directories": paths}
    return hashlib.sha256(json_bytes(payload)).hexdigest()


def plan_empty_backup_directories(
    manifest_path: Path,
    cleanup_path: Path,
    directory_plan_path: Path,
    build: Path,
    store: Path,
) -> int:
    manifest = load_manifest(manifest_path, build, store)
    states = cleanup_state_by_relative(cleanup_path, manifest)
    expected_relatives = {str(item["relative"]) for item in manifest["items"]}
    if set(states) != expected_relatives or any(state != "complete" for state in states.values()):
        raise RuntimeError("rollback files must be fully cleaned before pruning their directories")
    for item in manifest["items"]:
        if lexical_exists(backup_path(manifest, item)):
            raise RuntimeError(f"rollback file still exists: {backup_path(manifest, item)}")

    paths = []
    for directory in planned_backup_directories(manifest):
        if not lexical_exists(directory):
            continue
        if directory.is_symlink() or not directory.is_dir():
            raise RuntimeError(f"backup directory path is unsafe: {directory}")
        paths.append(str(directory))
    plan = {
        "version": 1,
        "plan_id": manifest["plan_id"],
        "directory_plan_id": empty_directory_plan_id(str(manifest["plan_id"]), paths),
        "items": [{"path": path, "state": "planned"} for path in paths],
    }
    write_new_json(directory_plan_path, plan)
    print(f"raw_mono_f32: empty_directory_plan={directory_plan_path} exact_directories={len(paths)}")
    if paths:
        print(f"raw_mono_f32: first_directory={paths[0]} last_directory={paths[-1]}")
    return 0


def prune_empty_backup_directories(
    manifest_path: Path,
    cleanup_path: Path,
    directory_plan_path: Path,
    build: Path,
    store: Path,
) -> int:
    manifest = load_manifest(manifest_path, build, store)
    states = cleanup_state_by_relative(cleanup_path, manifest)
    expected_relatives = {str(item["relative"]) for item in manifest["items"]}
    if set(states) != expected_relatives or any(state != "complete" for state in states.values()):
        raise RuntimeError("rollback files must be fully cleaned before pruning their directories")
    plan = json.loads(directory_plan_path.read_text(encoding="utf-8"))
    if plan.get("version") != 1 or plan.get("plan_id") != manifest.get("plan_id"):
        raise RuntimeError("directory plan does not match the migration plan")
    entries = plan.get("items")
    if not isinstance(entries, list):
        raise RuntimeError("directory plan has no reviewed paths")
    allowed = {str(path) for path in planned_backup_directories(manifest)}
    paths = []
    seen: set[str] = set()
    for entry in entries:
        if not isinstance(entry, dict) or not isinstance(entry.get("path"), str):
            raise RuntimeError("directory plan contains an invalid entry")
        path = entry["path"]
        if path not in allowed or path in seen or entry.get("state") not in {"planned", "deleting", "complete", "retained"}:
            raise RuntimeError(f"invalid or duplicate directory cleanup path: {path}")
        seen.add(path)
        paths.append(path)
    if plan.get("directory_plan_id") != empty_directory_plan_id(str(manifest["plan_id"]), paths):
        raise RuntimeError("directory selection differs from its recorded plan id")

    for entry in entries:
        path = Path(entry["path"])
        exists = lexical_exists(path)
        if entry["state"] == "complete":
            if exists:
                raise RuntimeError(f"completed directory cleanup path still exists: {path}")
        elif entry["state"] == "retained":
            if not exists or path.is_symlink() or not path.is_dir():
                raise RuntimeError(f"retained directory changed since cleanup: {path}")
        elif exists and (path.is_symlink() or not path.is_dir()):
            raise RuntimeError(f"planned path is no longer a real directory: {path}")
        elif not exists and entry["state"] == "planned":
            raise RuntimeError(f"planned directory disappeared before cleanup: {path}")

    for entry in entries:
        if entry["state"] == "planned":
            entry["state"] = "deleting"
    atomic_write_json(directory_plan_path, plan)
    for entry in entries:
        if entry["state"] in {"complete", "retained"}:
            continue
        path = Path(entry["path"])
        if lexical_exists(path):
            try:
                path.rmdir()
            except OSError as error:
                if error.errno not in {errno.ENOTEMPTY, errno.EEXIST}:
                    raise
                entry["state"] = "retained"
            else:
                entry["state"] = "complete"
        else:
            entry["state"] = "complete"
        atomic_write_json(directory_plan_path, plan)
    removed = sum(entry["state"] == "complete" for entry in entries)
    retained = sum(entry["state"] == "retained" for entry in entries)
    print(f"raw_mono_f32: backup_directories_removed={removed} retained_nonempty={retained}")
    return 0


def require_sshfs_store(store: Path) -> None:
    if not SSHFS_MOUNT.is_mount():
        raise RuntimeError(f"expected SSHFS mount is not mounted: {SSHFS_MOUNT}")
    if store.resolve(strict=True) != SSHFS_INSTRUMENT_STORE.resolve(strict=True):
        raise RuntimeError(f"refusing to use a store outside {SSHFS_INSTRUMENT_STORE}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("plan", "apply", "verify", "rollback", "plan-cleanup", "cleanup", "plan-empty-directories", "prune-empty-directories"))
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--store", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--cleanup-manifest", type=Path, required=True)
    parser.add_argument("--directory-manifest", type=Path)
    parser.add_argument("--require-sshfs-mount", action="store_true")
    args = parser.parse_args()

    try:
        if args.require_sshfs_mount:
            require_sshfs_store(args.store)
        if args.command == "plan":
            manifest = build_plan(args.build, args.store)
            write_new_json(args.manifest, manifest)
            total_bytes = sum(int(item["bytes"]) for item in manifest["items"])
            print(f"raw_mono_f32: plan={args.manifest} plan_id={manifest['plan_id']} exact_files={len(manifest['items'])} bytes={total_bytes}")
            return 0
        if args.command == "apply":
            return apply_manifest(args.manifest, args.build, args.store)
        if args.command == "verify":
            return verify_manifest(args.manifest, args.build, args.store, args.cleanup_manifest)
        if args.command == "rollback":
            return rollback_manifest(args.manifest, args.build, args.store)
        if args.command == "plan-cleanup":
            return plan_cleanup(args.manifest, args.cleanup_manifest, args.build, args.store)
        if args.command == "plan-empty-directories":
            if args.directory_manifest is None:
                raise RuntimeError("--directory-manifest is required for directory planning")
            return plan_empty_backup_directories(args.manifest, args.cleanup_manifest, args.directory_manifest, args.build, args.store)
        if args.command == "prune-empty-directories":
            if args.directory_manifest is None:
                raise RuntimeError("--directory-manifest is required for directory cleanup")
            return prune_empty_backup_directories(args.manifest, args.cleanup_manifest, args.directory_manifest, args.build, args.store)
        return cleanup_backups(args.manifest, args.cleanup_manifest, args.build, args.store)
    except (OSError, RuntimeError, ValueError, KeyError, json.JSONDecodeError) as error:
        print(f"raw_mono_f32: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
