#!/usr/bin/env python3
"""Move reusable Android/Windows build assets into a shared Go workspace."""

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


ASSETS = (
    ("android-sdk", "build/android-sdk", "android-sdk", "directory"),
    (
        "wine-test-prefix",
        "build/windows-x64/wine-test-prefix",
        "wine-prefixes/music_analyzer_obs_plugin/wine-test-prefix",
        "directory",
    ),
    (
        "signed-wine-test-prefix",
        "build/windows-x64/signed-wine-test-prefix",
        "wine-prefixes/music_analyzer_obs_plugin/signed-wine-test-prefix",
        "directory",
    ),
    (
        "share-wine-test-prefix",
        "build/windows-x64/share-wine-test-prefix",
        "wine-prefixes/music_analyzer_obs_plugin/share-wine-test-prefix",
        "directory",
    ),
    (
        "sdl2-2.32.10",
        "build/windows-x64/SDL2-2.32.10",
        "windows-dependencies/SDL2-2.32.10",
        "directory",
    ),
    (
        "sdl2-2.32.10-archive",
        "build/windows-x64/SDL2-devel-2.32.10-mingw.zip",
        "windows-dependencies/archives/SDL2-devel-2.32.10-mingw.zip",
        "file",
    ),
    (
        "onnxruntime-win-x64-1.29.0",
        "build/windows-x64/onnxruntime-win-x64-1.29.0",
        "windows-dependencies/onnxruntime-win-x64-1.29.0",
        "directory",
    ),
    (
        "onnxruntime-win-x64-1.29.0-archive",
        "build/windows-x64/onnxruntime-win-x64-1.29.0.zip",
        "windows-dependencies/archives/onnxruntime-win-x64-1.29.0.zip",
        "file",
    ),
)

SENTINELS = {
    "android-sdk": (
        "cmdline-tools/latest/bin/sdkmanager",
        "platform-tools/adb",
        "platforms/android-35/android.jar",
        "ndk/27.2.12479018/source.properties",
    ),
    "wine-test-prefix": ("system.reg", "user.reg", "dosdevices/c:"),
    "signed-wine-test-prefix": ("system.reg", "user.reg", "dosdevices/c:"),
    "share-wine-test-prefix": ("system.reg", "user.reg", "dosdevices/c:"),
    "sdl2-2.32.10": ("x86_64-w64-mingw32/include/SDL2/SDL.h",),
    "onnxruntime-win-x64-1.29.0": (
        "include/onnxruntime_c_api.h",
        "lib/onnxruntime.dll",
        "LICENSE",
        "ThirdPartyNotices.txt",
    ),
}


def lexical_exists(path: Path) -> bool:
    return os.path.lexists(path)


def entry_kind(path: Path) -> str:
    info = path.lstat()
    if stat.S_ISDIR(info.st_mode):
        return "directory"
    if stat.S_ISREG(info.st_mode):
        return "file"
    raise RuntimeError(f"unsupported source type (must be a regular file or directory): {path}")


def tree_identity(path: Path) -> dict[str, int | str]:
    """Fingerprint names and filesystem identities without reading multi-GB contents."""
    rows: list[dict[str, int | str]] = []
    total_bytes = 0

    def visit(current: Path, relative: str) -> None:
        nonlocal total_bytes
        info = current.lstat()
        if stat.S_ISLNK(info.st_mode):
            kind = "symlink"
            target = os.readlink(current)
        elif stat.S_ISDIR(info.st_mode):
            kind = "directory"
            target = ""
        elif stat.S_ISREG(info.st_mode):
            kind = "file"
            target = ""
            total_bytes += info.st_size
        else:
            raise RuntimeError(f"unsupported entry in build asset: {current}")
        rows.append({
            "path": relative,
            "kind": kind,
            "device": info.st_dev,
            "inode": info.st_ino,
            "mode": stat.S_IMODE(info.st_mode),
            "size": info.st_size,
            "mtime_ns": info.st_mtime_ns,
            "target": target,
        })
        if kind == "directory":
            for child in sorted(current.iterdir(), key=lambda item: item.name):
                child_relative = child.name if relative == "." else f"{relative}/{child.name}"
                visit(child, child_relative)

    visit(path, ".")
    encoded = json.dumps(rows, sort_keys=True, separators=(",", ":")).encode()
    return {
        "entries": len(rows),
        "bytes": total_bytes,
        "device": int(rows[0]["device"]),
        "fingerprint": hashlib.sha256(encoded).hexdigest(),
    }


def validate_relocatable_symlinks(source: Path, destination: Path) -> None:
    if not source.is_dir():
        return
    for current, _relative in walk_entries(source):
        if not current.is_symlink():
            continue
        target = os.readlink(current)
        if os.path.isabs(target):
            continue
        source_relative = current.relative_to(source)
        old_target = Path(os.path.abspath(current.parent / target))
        destination_target = Path(os.path.abspath((destination / source_relative).parent / target))
        try:
            old_suffix = old_target.relative_to(Path(os.path.abspath(source)))
            new_suffix = destination_target.relative_to(Path(os.path.abspath(destination)))
        except ValueError as error:
            raise RuntimeError(f"relative symlink escapes its asset tree: {current} -> {target}") from error
        if old_suffix != new_suffix:
            raise RuntimeError(f"relative symlink changes meaning after move: {current} -> {target}")


def walk_entries(root: Path):
    """Yield tree entries without following symlinks."""
    yield root, "."
    if not root.is_dir() or root.is_symlink():
        return
    for child in sorted(root.iterdir(), key=lambda item: item.name):
        yield from walk_entries(child)


def existing_parent(path: Path) -> Path:
    current = path
    while not lexical_exists(current):
        parent = current.parent
        if parent == current:
            raise RuntimeError(f"no existing parent for destination: {path}")
        current = parent
    return current


def asset_paths(repo_root: Path, shared_root: Path) -> list[dict[str, str]]:
    return [
        {
            "name": name,
            "source": str((repo_root / source_relative).absolute()),
            "destination": str((shared_root / destination_relative).absolute()),
            "kind": kind,
        }
        for name, source_relative, destination_relative, kind in ASSETS
    ]


def build_plan(repo_root: Path, shared_root: Path) -> dict[str, object]:
    repo_root = repo_root.resolve(strict=True)
    shared_root = shared_root.absolute()
    if repo_root == shared_root or repo_root in shared_root.parents or shared_root in repo_root.parents:
        raise RuntimeError("repository and shared asset roots must not contain one another")
    if lexical_exists(shared_root):
        raise RuntimeError(f"shared toolchain root already exists: {shared_root}")

    items: list[dict[str, object]] = []
    for item in asset_paths(repo_root, shared_root):
        source = Path(item["source"])
        destination = Path(item["destination"])
        if source.is_symlink() or not lexical_exists(source):
            raise RuntimeError(f"expected local source is missing or already linked: {source}")
        if entry_kind(source) != item["kind"]:
            raise RuntimeError(f"unexpected source type for {item['name']}: {source}")
        if lexical_exists(destination):
            raise RuntimeError(f"shared destination already exists: {destination}")
        identity = tree_identity(source)
        validate_relocatable_symlinks(source, destination)
        destination_device = existing_parent(destination.parent).stat().st_dev
        if identity["device"] != destination_device:
            raise RuntimeError(f"source and shared destination are on different filesystems: {source}")
        items.append({**item, **identity})

    return {
        "version": 1,
        "repo_root": str(repo_root),
        "shared_root": str(shared_root),
        "created_at_ns": time.time_ns(),
        "items": items,
    }


def validate_plan(plan: object, repo_root: Path, shared_root: Path) -> list[dict[str, object]]:
    repo_root = repo_root.resolve(strict=True)
    shared_root = shared_root.absolute()
    if not isinstance(plan, dict):
        raise RuntimeError("shared-toolchain plan must be a JSON object")
    if (
        plan.get("version") != 1
        or plan.get("repo_root") != str(repo_root)
        or plan.get("shared_root") != str(shared_root)
        or not isinstance(plan.get("items"), list)
    ):
        raise RuntimeError("shared-toolchain plan version or roots do not match")
    items = plan["items"]
    expected = asset_paths(repo_root, shared_root)
    if len(items) != len(expected):
        raise RuntimeError("shared-toolchain plan has the wrong number of assets")
    for item, expectation in zip(items, expected):
        if not isinstance(item, dict) or any(item.get(key) != value for key, value in expectation.items()):
            raise RuntimeError("shared-toolchain plan asset paths do not match the fixed migration list")
        if not isinstance(item.get("fingerprint"), str) or not isinstance(item.get("device"), int):
            raise RuntimeError(f"shared-toolchain plan identity is malformed: {expectation['name']}")
    return items


def write_plan(plan: dict[str, object], manifest: Path) -> int:
    manifest = manifest.absolute()
    if lexical_exists(manifest):
        raise RuntimeError(f"refusing to overwrite existing shared-toolchain plan: {manifest}")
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
    print(f"shared_toolchains: plan={manifest} assets={len(items)} bytes={total_bytes}")
    for item in items:
        print(f"shared_toolchains: move {item['source']} -> {item['destination']} bytes={item['bytes']} entries={item['entries']}")
    return 0


def read_plan(manifest: Path, repo_root: Path, shared_root: Path) -> tuple[dict[str, object], list[dict[str, object]]]:
    plan = json.loads(manifest.read_text(encoding="utf-8"))
    items = validate_plan(plan, repo_root, shared_root)
    return plan, items


def rollback_items(items: list[dict[str, object]]) -> None:
    for item in reversed(items):
        source = Path(str(item["source"]))
        destination = Path(str(item["destination"]))
        if lexical_exists(source):
            if not source.is_symlink() or os.readlink(source) != str(destination):
                raise RuntimeError(f"cannot roll back over an unexpected source path: {source}")
            source.unlink()
        if not lexical_exists(destination):
            raise RuntimeError(f"shared asset disappeared during rollback: {destination}")
        source.parent.mkdir(parents=True, exist_ok=True)
        os.rename(destination, source)
        print(f"shared_toolchains: restored {source}")


def apply_plan(manifest: Path, repo_root: Path, shared_root: Path) -> int:
    _, items = read_plan(manifest, repo_root, shared_root)
    shared_root = shared_root.absolute()
    if lexical_exists(shared_root):
        raise RuntimeError(f"shared toolchain root appeared since review: {shared_root}")
    for item in items:
        source = Path(str(item["source"]))
        destination = Path(str(item["destination"]))
        if source.is_symlink() or not lexical_exists(source):
            raise RuntimeError(f"planned source changed since review: {source}")
        if entry_kind(source) != item["kind"] or tree_identity(source) != {
            key: item[key] for key in ("entries", "bytes", "device", "fingerprint")
        }:
            raise RuntimeError(f"planned source identity changed since review: {source}")
        if lexical_exists(destination):
            raise RuntimeError(f"planned destination appeared since review: {destination}")
        if source.stat().st_dev != existing_parent(destination.parent).stat().st_dev:
            raise RuntimeError(f"planned source and destination are no longer on one filesystem: {source}")

    moved: list[dict[str, object]] = []
    try:
        shared_root.mkdir(parents=True, exist_ok=False, mode=0o700)
        for item in items:
            source = Path(str(item["source"]))
            destination = Path(str(item["destination"]))
            destination.parent.mkdir(parents=True, exist_ok=True)
            if lexical_exists(destination):
                raise RuntimeError(f"shared destination appeared during migration: {destination}")
            os.rename(source, destination)
            moved.append(item)
            os.symlink(str(destination), source)
            if tree_identity(destination) != {
                key: item[key] for key in ("entries", "bytes", "device", "fingerprint")
            }:
                raise RuntimeError(f"moved asset identity did not match its reviewed plan: {destination}")
            print(f"shared_toolchains: linked {source} -> {destination}")
    except Exception as error:
        try:
            rollback_items(moved)
        except Exception as rollback_error:
            raise RuntimeError(f"migration failed ({error}); rollback also failed ({rollback_error})") from error
        raise RuntimeError(f"migration failed and all completed moves were rolled back: {error}") from error
    return verify_plan(manifest, repo_root, shared_root)


def verify_plan(manifest: Path, repo_root: Path, shared_root: Path) -> int:
    _, items = read_plan(manifest, repo_root, shared_root)
    for item in items:
        source = Path(str(item["source"]))
        destination = Path(str(item["destination"]))
        if not source.is_symlink() or os.readlink(source) != str(destination):
            raise RuntimeError(f"build asset link is missing or incorrect: {source}")
        if not lexical_exists(destination) or entry_kind(destination) != item["kind"]:
            raise RuntimeError(f"shared target is missing or changed type: {destination}")
        for relative in SENTINELS.get(str(item["name"]), ()):
            path = destination / relative if item["kind"] == "directory" else destination
            if not lexical_exists(path):
                raise RuntimeError(f"required shared-toolchain file is missing: {path}")
    print(f"shared_toolchains: verified_links={len(items)}")
    return 0


def rollback_plan(manifest: Path, repo_root: Path, shared_root: Path) -> int:
    _, items = read_plan(manifest, repo_root, shared_root)
    for item in items:
        source = Path(str(item["source"]))
        destination = Path(str(item["destination"]))
        if not source.is_symlink() or os.readlink(source) != str(destination):
            raise RuntimeError(f"cannot roll back; expected build link is missing or changed: {source}")
        if not lexical_exists(destination) or entry_kind(destination) != item["kind"]:
            raise RuntimeError(f"cannot roll back; shared asset is missing or changed type: {destination}")

    restored: list[dict[str, object]] = []
    try:
        for item in reversed(items):
            source = Path(str(item["source"]))
            destination = Path(str(item["destination"]))
            source.unlink()
            try:
                os.rename(destination, source)
            except Exception:
                os.symlink(str(destination), source)
                raise
            restored.append(item)
            print(f"shared_toolchains: restored {source}")
    except Exception as error:
        try:
            for item in reversed(restored):
                source = Path(str(item["source"]))
                destination = Path(str(item["destination"]))
                os.rename(source, destination)
                os.symlink(str(destination), source)
        except Exception as recovery_error:
            raise RuntimeError(f"rollback failed ({error}); link recovery also failed ({recovery_error})") from error
        raise RuntimeError(f"rollback failed; completed restores were returned to shared links: {error}") from error
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("plan", "apply", "verify", "rollback"))
    parser.add_argument("--repo-root", required=True, type=Path)
    parser.add_argument("--shared-root", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    args = parser.parse_args()
    try:
        if args.action == "plan":
            return write_plan(build_plan(args.repo_root, args.shared_root), args.manifest)
        if args.action == "apply":
            return apply_plan(args.manifest, args.repo_root, args.shared_root)
        if args.action == "verify":
            return verify_plan(args.manifest, args.repo_root, args.shared_root)
        return rollback_plan(args.manifest, args.repo_root, args.shared_root)
    except (OSError, RuntimeError, ValueError, json.JSONDecodeError) as error:
        print(f"shared_toolchains: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
