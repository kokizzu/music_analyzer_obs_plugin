#!/usr/bin/env python3
"""Copy Android/Gradle support data to shared storage and link the old paths."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import stat
import sys
import time
import uuid


SENTINELS = {
    "android-gradle": ("gradle-8.10.2/bin/gradle",),
    "android-downloads": (
        "commandlinetools-linux-11076708.zip",
        "gradle-8.10.2-bin.zip",
    ),
    "gradle-cache": ("caches",),
}


def lexical_exists(path: Path) -> bool:
    return os.path.lexists(path)


def entry_kind(path: Path) -> str:
    info = path.lstat()
    if stat.S_ISDIR(info.st_mode):
        return "directory"
    if stat.S_ISREG(info.st_mode):
        return "file"
    raise RuntimeError(f"unsupported path type: {path}")


def tree_identity(path: Path) -> dict[str, int | str]:
    """Hash file contents and names so cross-filesystem copies can be verified."""
    rows: list[dict[str, int | str]] = []
    total_bytes = 0

    def visit(current: Path, relative: str) -> None:
        nonlocal total_bytes
        info = current.lstat()
        mode = stat.S_IMODE(info.st_mode)
        if stat.S_ISLNK(info.st_mode):
            row: dict[str, int | str] = {
                "path": relative,
                "kind": "symlink",
                "mode": mode,
                "target": os.readlink(current),
            }
        elif stat.S_ISDIR(info.st_mode):
            row = {"path": relative, "kind": "directory", "mode": mode}
            rows.append(row)
            for child in sorted(current.iterdir(), key=lambda item: item.name):
                child_relative = child.name if relative == "." else f"{relative}/{child.name}"
                visit(child, child_relative)
            return
        elif stat.S_ISREG(info.st_mode):
            digest = hashlib.sha256()
            with current.open("rb") as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                    digest.update(chunk)
            total_bytes += info.st_size
            row = {
                "path": relative,
                "kind": "file",
                "mode": mode,
                "size": info.st_size,
                "sha256": digest.hexdigest(),
            }
        else:
            raise RuntimeError(f"unsupported entry in shared asset: {current}")
        rows.append(row)

    visit(path, ".")
    encoded = json.dumps(rows, sort_keys=True, separators=(",", ":")).encode()
    return {
        "entries": len(rows),
        "bytes": total_bytes,
        "fingerprint": hashlib.sha256(encoded).hexdigest(),
    }


def asset_paths(repo_root: Path, shared_root: Path, home_root: Path) -> list[dict[str, str]]:
    return [
        {
            "name": "android-gradle",
            "source": str((repo_root / "build/gradle").absolute()),
            "destination": str((shared_root / "gradle").absolute()),
            "kind": "directory",
        },
        {
            "name": "android-downloads",
            "source": str((repo_root / "build/android-downloads").absolute()),
            "destination": str((shared_root / "android-downloads").absolute()),
            "kind": "directory",
        },
        {
            "name": "gradle-cache",
            "source": str((home_root / ".gradle").absolute()),
            "destination": str((shared_root / "gradle-cache").absolute()),
            "kind": "directory",
        },
    ]


def build_plan(repo_root: Path, shared_root: Path, home_root: Path | None = None) -> dict[str, object]:
    repo_root = repo_root.resolve(strict=True)
    shared_root = shared_root.absolute()
    home_root = (home_root or Path.home()).resolve(strict=True)
    if not shared_root.is_dir():
        raise RuntimeError(f"shared toolchain root is missing or not a directory: {shared_root}")
    plan_id = uuid.uuid4().hex
    items: list[dict[str, object]] = []
    for expected in asset_paths(repo_root, shared_root, home_root):
        source = Path(expected["source"])
        destination = Path(expected["destination"])
        backup = source.with_name(f".{source.name.lstrip('.')}.pre-shared-{plan_id}")
        if source.is_symlink() or not lexical_exists(source):
            raise RuntimeError(f"expected local source is missing or already linked: {source}")
        if entry_kind(source) != expected["kind"]:
            raise RuntimeError(f"unexpected source type for {expected['name']}: {source}")
        if lexical_exists(destination):
            raise RuntimeError(f"shared destination already exists: {destination}")
        if lexical_exists(backup):
            raise RuntimeError(f"backup path already exists: {backup}")
        identity = tree_identity(source)
        items.append({**expected, **identity, "backup": str(backup)})
    return {
        "version": 1,
        "repo_root": str(repo_root),
        "shared_root": str(shared_root),
        "home_root": str(home_root),
        "created_at_ns": time.time_ns(),
        "items": items,
    }


def validate_plan(
    plan: object, repo_root: Path, shared_root: Path, home_root: Path | None = None
) -> list[dict[str, object]]:
    repo_root = repo_root.resolve(strict=True)
    shared_root = shared_root.absolute()
    home_root = (home_root or Path.home()).resolve(strict=True)
    if not isinstance(plan, dict):
        raise RuntimeError("Android build-support plan must be a JSON object")
    if (
        plan.get("version") != 1
        or plan.get("repo_root") != str(repo_root)
        or plan.get("shared_root") != str(shared_root)
        or plan.get("home_root") != str(home_root)
        or not isinstance(plan.get("items"), list)
    ):
        raise RuntimeError("Android build-support plan version or roots do not match")
    items = plan["items"]
    expected = asset_paths(repo_root, shared_root, home_root)
    if len(items) != len(expected):
        raise RuntimeError("Android build-support plan has the wrong number of assets")
    for item, expectation in zip(items, expected):
        if not isinstance(item, dict) or any(item.get(key) != value for key, value in expectation.items()):
            raise RuntimeError("Android build-support plan paths do not match the fixed migration list")
        source = Path(str(expectation["source"]))
        backup = Path(str(item.get("backup", "")))
        if backup.parent != source.parent or not backup.name.startswith(
            f".{source.name.lstrip('.')}.pre-shared-"
        ):
            raise RuntimeError(f"Android build-support plan backup is invalid: {expectation['name']}")
        if not isinstance(item.get("fingerprint"), str) or not isinstance(item.get("bytes"), int):
            raise RuntimeError(f"Android build-support plan identity is malformed: {expectation['name']}")
    return items


def write_plan(plan: dict[str, object], manifest: Path) -> int:
    manifest = manifest.absolute()
    if lexical_exists(manifest):
        raise RuntimeError(f"refusing to overwrite existing Android build-support plan: {manifest}")
    manifest.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
    temporary = manifest.with_name(f".{manifest.name}.{os.getpid()}.{uuid.uuid4().hex}.tmp")
    try:
        descriptor = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8") as stream:
            json.dump(plan, stream, indent=2)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.link(temporary, manifest)
    finally:
        temporary.unlink(missing_ok=True)
    items = plan["items"]
    total_bytes = sum(int(item["bytes"]) for item in items)
    print(f"shared_android_support: plan={manifest} assets={len(items)} bytes={total_bytes}")
    for item in items:
        print(
            "shared_android_support: copy "
            f"{item['source']} -> {item['destination']} bytes={item['bytes']} entries={item['entries']}"
        )
    return 0


def read_plan(
    manifest: Path, repo_root: Path, shared_root: Path, home_root: Path | None = None
) -> tuple[dict[str, object], list[dict[str, object]]]:
    plan = json.loads(manifest.read_text(encoding="utf-8"))
    return plan, validate_plan(plan, repo_root, shared_root, home_root)


def copy_asset(source: Path, destination: Path) -> None:
    if source.is_dir():
        shutil.copytree(source, destination, symlinks=True, copy_function=shutil.copy2)
    else:
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, destination, follow_symlinks=False)


def remove_owned_path(path: Path) -> None:
    if path.is_symlink() or path.is_file():
        path.unlink()
    elif path.is_dir():
        shutil.rmtree(path)


def rollback_swaps(items: list[dict[str, object]]) -> None:
    for item in reversed(items):
        source = Path(str(item["source"]))
        backup = Path(str(item["backup"]))
        if lexical_exists(source):
            if not source.is_symlink() or os.readlink(source) != str(item["destination"]):
                raise RuntimeError(f"cannot restore over an unexpected source path: {source}")
            source.unlink()
        if not lexical_exists(backup):
            raise RuntimeError(f"original backup disappeared during rollback: {backup}")
        os.rename(backup, source)


def apply_plan(
    manifest: Path, repo_root: Path, shared_root: Path, home_root: Path | None = None
) -> int:
    _, items = read_plan(manifest, repo_root, shared_root, home_root)
    for item in items:
        source = Path(str(item["source"]))
        destination = Path(str(item["destination"]))
        backup = Path(str(item["backup"]))
        if source.is_symlink() or not lexical_exists(source):
            raise RuntimeError(f"planned source changed since review: {source}")
        if tree_identity(source) != {key: item[key] for key in ("entries", "bytes", "fingerprint")}:
            raise RuntimeError(f"planned source content changed since review: {source}")
        if lexical_exists(backup):
            raise RuntimeError(f"planned backup appeared since review: {backup}")
        if lexical_exists(destination) and tree_identity(destination) != {
            key: item[key] for key in ("entries", "bytes", "fingerprint")
        }:
            raise RuntimeError(f"planned destination exists with different content: {destination}")

    try:
        for item in items:
            source = Path(str(item["source"]))
            destination = Path(str(item["destination"]))
            if lexical_exists(destination):
                print(f"shared_android_support: reused verified copy {destination}")
                continue
            destination.parent.mkdir(parents=True, exist_ok=True)
            temporary = destination.with_name(f".{destination.name}.copying-{uuid.uuid4().hex}")
            try:
                copy_asset(source, temporary)
                if tree_identity(temporary) != {
                    key: item[key] for key in ("entries", "bytes", "fingerprint")
                }:
                    raise RuntimeError(f"copied asset did not match its plan: {source}")
                os.rename(temporary, destination)
            finally:
                if lexical_exists(temporary):
                    remove_owned_path(temporary)
            print(f"shared_android_support: copied and verified {destination}")
    except Exception as error:
        raise RuntimeError(
            f"copy stage failed; source paths remain intact and verified destination copies can be reused: {error}"
        ) from error

    swapped: list[dict[str, object]] = []
    try:
        for item in items:
            source = Path(str(item["source"]))
            destination = Path(str(item["destination"]))
            backup = Path(str(item["backup"]))
            os.rename(source, backup)
            try:
                os.symlink(str(destination), source)
            except Exception:
                os.rename(backup, source)
                raise
            swapped.append(item)
            print(f"shared_android_support: linked {source} -> {destination}")
    except Exception as error:
        try:
            rollback_swaps(swapped)
        except Exception as rollback_error:
            raise RuntimeError(f"link stage failed ({error}); rollback also failed ({rollback_error})") from error
        raise RuntimeError(f"link stage failed and completed links were rolled back: {error}") from error
    return verify_plan(manifest, repo_root, shared_root, home_root)


def verify_plan(
    manifest: Path, repo_root: Path, shared_root: Path, home_root: Path | None = None
) -> int:
    _, items = read_plan(manifest, repo_root, shared_root, home_root)
    rollback_copies = 0
    for item in items:
        source = Path(str(item["source"]))
        destination = Path(str(item["destination"]))
        backup = Path(str(item["backup"]))
        if not source.is_symlink() or os.readlink(source) != str(destination):
            raise RuntimeError(f"build-support link is missing or incorrect: {source}")
        if not destination.is_dir():
            raise RuntimeError(f"shared build-support directory is missing: {destination}")
        if lexical_exists(backup) and (not backup.is_dir() or backup.is_symlink()):
            raise RuntimeError(f"rollback copy is missing or unexpected: {backup}")
        if backup.is_dir() and not backup.is_symlink():
            rollback_copies += 1
        for relative in SENTINELS.get(str(item["name"]), ()):
            if not lexical_exists(destination / relative):
                raise RuntimeError(f"required shared build-support file is missing: {destination / relative}")
    print(f"shared_android_support: verified_links={len(items)} rollback_copies={rollback_copies}/{len(items)}")
    return 0


def rollback_plan(
    manifest: Path, repo_root: Path, shared_root: Path, home_root: Path | None = None
) -> int:
    _, items = read_plan(manifest, repo_root, shared_root, home_root)
    for item in items:
        source = Path(str(item["source"]))
        destination = Path(str(item["destination"]))
        backup = Path(str(item["backup"]))
        if not source.is_symlink() or os.readlink(source) != str(destination):
            raise RuntimeError(f"cannot roll back; expected shared link is missing or changed: {source}")
        if not backup.is_dir() or backup.is_symlink():
            raise RuntimeError(f"cannot roll back; original backup is missing or changed: {backup}")
        if tree_identity(backup) != {key: item[key] for key in ("entries", "bytes", "fingerprint")}:
            raise RuntimeError(f"cannot roll back; original backup changed: {backup}")
    rollback_swaps(items)
    print(f"shared_android_support: restored_local_paths={len(items)} shared_copies_retained={len(items)}")
    return 0


def plan_cleanup(
    manifest: Path, repo_root: Path, shared_root: Path, home_root: Path | None = None
) -> int:
    _, items = read_plan(manifest, repo_root, shared_root, home_root)
    verify_plan(manifest, repo_root, shared_root, home_root)
    for item in items:
        backup = Path(str(item["backup"]))
        if not backup.is_dir() or backup.is_symlink():
            raise RuntimeError(f"cleanup blocked; original backup is missing or changed: {backup}")
        print(f"shared_android_support: cleanup-preview {backup} bytes={item['bytes']}")
    return 0


def cleanup_plan(
    manifest: Path, repo_root: Path, shared_root: Path, home_root: Path | None = None
) -> int:
    _, items = read_plan(manifest, repo_root, shared_root, home_root)
    verify_plan(manifest, repo_root, shared_root, home_root)
    for item in items:
        backup = Path(str(item["backup"]))
        if not backup.is_dir() or backup.is_symlink():
            raise RuntimeError(f"cleanup blocked; original backup is missing or changed: {backup}")
        if tree_identity(backup) != {key: item[key] for key in ("entries", "bytes", "fingerprint")}:
            raise RuntimeError(f"cleanup blocked; original backup changed: {backup}")
    for item in items:
        backup = Path(str(item["backup"]))
        print(f"shared_android_support: cleanup-apply {backup} bytes={item['bytes']}")
        remove_owned_path(backup)
        print(f"shared_android_support: removed verified rollback copy {backup}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("plan", "apply", "verify", "rollback", "plan-cleanup", "cleanup"))
    parser.add_argument("--repo-root", required=True, type=Path)
    parser.add_argument("--shared-root", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--home-root", type=Path, default=Path.home())
    args = parser.parse_args()
    try:
        if args.action == "plan":
            return write_plan(build_plan(args.repo_root, args.shared_root, args.home_root), args.manifest)
        if args.action == "apply":
            return apply_plan(args.manifest, args.repo_root, args.shared_root, args.home_root)
        if args.action == "verify":
            return verify_plan(args.manifest, args.repo_root, args.shared_root, args.home_root)
        if args.action == "rollback":
            return rollback_plan(args.manifest, args.repo_root, args.shared_root, args.home_root)
        if args.action == "plan-cleanup":
            return plan_cleanup(args.manifest, args.repo_root, args.shared_root, args.home_root)
        return cleanup_plan(args.manifest, args.repo_root, args.shared_root, args.home_root)
    except (OSError, RuntimeError, ValueError, json.JSONDecodeError) as error:
        print(f"shared_android_support: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
