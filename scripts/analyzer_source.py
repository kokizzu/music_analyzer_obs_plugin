#!/usr/bin/env python3
"""Read and expand the analyzer translation unit from its versioned manifest."""

from __future__ import annotations

from dataclasses import dataclass
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
from typing import Mapping


MANIFEST_PATH = "src/analyzer_source_manifest.json"
TRANSLATION_UNIT = "src/analyzer.cpp"
_INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]\s*(?://.*)?$')


@dataclass(frozen=True)
class AnalyzerSource:
    text: str
    manifest_sha256: str
    source_sha256: str
    expanded_sha256: str
    file_sha256: dict[str, str]


class AnalyzerSourceReader:
    """Read-only facade for inspectors that formerly used Path methods."""

    def __init__(self, root: Path | str | None = None) -> None:
        self.root = Path(root) if root is not None else Path(__file__).resolve().parents[1]
        self.path = self.root / TRANSLATION_UNIT

    def read_text(self, encoding: str = "utf-8", errors: str = "strict") -> str:
        if encoding.lower().replace("_", "-") not in ("utf-8", "utf8"):
            raise ValueError("analyzer source manifest supports UTF-8 readers only")
        return read_analyzer_source(self.root).text

    def read_bytes(self) -> bytes:
        return read_analyzer_source(self.root).text.encode("utf-8")

    def open(self, mode: str = "r", encoding: str | None = None, errors: str | None = None):
        if mode not in ("r", "rt", "rb"):
            raise ValueError("analyzer source adapter is read-only")
        if mode == "rb":
            return io.BytesIO(self.read_bytes())
        return io.StringIO(self.read_text(encoding or "utf-8", errors or "strict"))

    def exists(self) -> bool:
        return self.path.exists()

    def is_file(self) -> bool:
        return self.path.is_file()

    def relative_to(self, other: Path | str) -> Path:
        return self.path.relative_to(other)

    def stat(self):
        return self.path.stat()

    @property
    def name(self) -> str:
        return self.path.name

    @property
    def parent(self) -> Path:
        return self.path.parent

    @property
    def suffix(self) -> str:
        return self.path.suffix

    @property
    def stem(self) -> str:
        return self.path.stem

    def __str__(self) -> str:
        return TRANSLATION_UNIT


def analyzer_source_reader(root: Path | str | None = None) -> AnalyzerSourceReader:
    return AnalyzerSourceReader(root)


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _safe_manifest_path(value: object) -> str:
    if not isinstance(value, str):
        raise ValueError("manifest paths must be strings")
    path = PurePosixPath(value)
    if path.is_absolute() or ".." in path.parts or path.as_posix() != value:
        raise ValueError(f"unsafe analyzer source path: {value!r}")
    if len(path.parts) != 2 or path.parts[0] != "src" or path.suffix != ".inc" or not path.name.startswith("analyzer_"):
        raise ValueError(f"analyzer modules must be src/analyzer_*.inc paths: {value!r}")
    return value


def _safe_translation_unit_path(value: object) -> str:
    if not isinstance(value, str):
        raise ValueError("translation-unit paths must be strings")
    path = PurePosixPath(value)
    if path.is_absolute() or ".." in path.parts or path.as_posix() != value:
        raise ValueError(f"unsafe analyzer source path: {value!r}")
    if len(path.parts) != 2 or path.parts[0] != "src" or path.suffix != ".cpp" or not path.name.startswith("analyzer_"):
        raise ValueError(f"additional translation units must be src/analyzer_*.cpp paths: {value!r}")
    return value


def _read_file(root: Path, path: str, revision: str | None) -> bytes:
    if revision is None:
        return (root / path).read_bytes()
    result = subprocess.run(
        ["git", "show", f"{revision}:{path}"],
        cwd=root,
        check=True,
        capture_output=True,
    )
    return result.stdout


def _load_manifest(root: Path, revision: str | None) -> tuple[dict[str, object], bytes]:
    try:
        raw = _read_file(root, MANIFEST_PATH, revision)
    except (FileNotFoundError, subprocess.CalledProcessError):
        if revision is not None:
            raise
        # Older, isolated trial exports predate the manifest. They remain
        # readable only as a monolithic TU; any .inc include is rejected below.
        if (root / MANIFEST_PATH).exists():
            raise
        raw = json.dumps({
            "schema_version": 1,
            "translation_unit": TRANSLATION_UNIT,
            "include_fragments": [],
        }, sort_keys=True, separators=(",", ":")).encode()
    try:
        manifest = json.loads(raw)
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise ValueError(f"invalid analyzer source manifest: {error}") from error
    if not isinstance(manifest, dict) or manifest.get("schema_version") != 1:
        raise ValueError("unsupported analyzer source manifest schema")
    if manifest.get("translation_unit") != TRANSLATION_UNIT:
        raise ValueError(f"translation_unit must be {TRANSLATION_UNIT!r}")
    fragments = manifest.get("include_fragments")
    if not isinstance(fragments, list):
        raise ValueError("include_fragments must be an array")
    safe_fragments = [_safe_manifest_path(value) for value in fragments]
    if len(safe_fragments) != len(set(safe_fragments)):
        raise ValueError("include_fragments must not contain duplicates")
    manifest["include_fragments"] = safe_fragments
    translation_units = manifest.get("additional_translation_units", [])
    if not isinstance(translation_units, list):
        raise ValueError("additional_translation_units must be an array")
    safe_units = [_safe_translation_unit_path(value) for value in translation_units]
    if TRANSLATION_UNIT in safe_units or len(safe_units) != len(set(safe_units)):
        raise ValueError("additional translation units must not contain duplicates")
    manifest["additional_translation_units"] = safe_units
    return manifest, raw


def _expand_text(source: str, fragment_paths: list[str], fragments: Mapping[str, str]) -> str:
    expected = iter(fragment_paths)
    expanded: list[str] = []
    lines = source.splitlines(keepends=True)
    for line_number, line in enumerate(lines, 1):
        match = _INCLUDE.match(line.rstrip("\r\n"))
        if not match or not match.group(1).endswith(".inc"):
            expanded.append(line)
            continue
        include_path = match.group(1)
        include = PurePosixPath(include_path)
        if include.is_absolute() or ".." in include.parts:
            raise ValueError(f"unsafe analyzer include path: {include_path!r}")
        source_path = (PurePosixPath("src") / include).as_posix()
        try:
            listed = next(expected)
        except StopIteration as error:
            raise ValueError(f"unlisted analyzer include fragment: {source_path}") from error
        if source_path != listed:
            raise ValueError(f"manifest order mismatch: expected {listed}, found {source_path}")
        body = fragments[source_path]
        if re.search(r'^\s*#\s*include\s*[<"][^>"]+\.inc[>"]', body, re.MULTILINE):
            raise ValueError(f"nested .inc includes are not supported: {source_path}")
        expanded.append(f'#line 1 "{source_path}"\n')
        expanded.append(body)
        if body and not body.endswith("\n"):
            expanded.append("\n")
        expanded.append(f'#line {line_number + 1} "{TRANSLATION_UNIT}"\n')
    try:
        next(expected)
    except StopIteration:
        pass
    else:
        raise ValueError("manifest lists a fragment that is not included by analyzer.cpp")
    return "".join(expanded)


def read_analyzer_source(root: Path | str | None = None, revision: str | None = None) -> AnalyzerSource:
    """Return validated expanded source and hashes for the current tree or a Git revision."""
    repo_root = Path(root) if root is not None else Path(__file__).resolve().parents[1]
    manifest, manifest_bytes = _load_manifest(repo_root, revision)
    fragment_paths = list(manifest["include_fragments"])
    additional_units = list(manifest["additional_translation_units"])
    source_bytes = _read_file(repo_root, TRANSLATION_UNIT, revision)
    try:
        source = source_bytes.decode("utf-8")
    except UnicodeDecodeError as error:
        raise ValueError("analyzer translation unit is not UTF-8") from error
    fragments: dict[str, str] = {}
    file_sha256 = {TRANSLATION_UNIT: _sha256(source_bytes)}
    for path in fragment_paths:
        raw = _read_file(repo_root, path, revision)
        try:
            fragments[path] = raw.decode("utf-8")
        except UnicodeDecodeError as error:
            raise ValueError(f"analyzer fragment is not UTF-8: {path}") from error
        file_sha256[path] = _sha256(raw)
    expanded_parts = [_expand_text(source, fragment_paths, fragments)]
    for path in additional_units:
        raw = _read_file(repo_root, path, revision)
        try:
            unit_source = raw.decode("utf-8")
        except UnicodeDecodeError as error:
            raise ValueError(f"analyzer translation unit is not UTF-8: {path}") from error
        file_sha256[path] = _sha256(raw)
        expanded_parts.append(f'#line 1 "{path}"\n')
        expanded_parts.append(unit_source)
        if unit_source and not unit_source.endswith("\n"):
            expanded_parts.append("\n")
    expanded = "".join(expanded_parts)
    return AnalyzerSource(
        text=expanded,
        manifest_sha256=_sha256(manifest_bytes),
        source_sha256=_sha256(json.dumps(
            {"manifest_sha256": _sha256(manifest_bytes), "files": file_sha256},
            sort_keys=True,
            separators=(",", ":"),
        ).encode()),
        expanded_sha256=_sha256(expanded.encode("utf-8")),
        file_sha256=file_sha256,
    )


def expand_analyzer_files(manifest_text: str, files: Mapping[str, str]) -> str:
    """Testable expansion entry point; all files are keyed by repository-relative path."""
    try:
        manifest = json.loads(manifest_text)
    except json.JSONDecodeError as error:
        raise ValueError(f"invalid analyzer source manifest: {error}") from error
    if not isinstance(manifest, dict) or manifest.get("schema_version") != 1:
        raise ValueError("unsupported analyzer source manifest schema")
    if manifest.get("translation_unit") != TRANSLATION_UNIT:
        raise ValueError(f"translation_unit must be {TRANSLATION_UNIT!r}")
    modules = manifest.get("include_fragments")
    if not isinstance(modules, list):
        raise ValueError("include_fragments must be an array")
    paths = [_safe_manifest_path(path) for path in modules]
    if len(paths) != len(set(paths)):
        raise ValueError("include_fragments must not contain duplicates")
    units = manifest.get("additional_translation_units", [])
    if not isinstance(units, list):
        raise ValueError("additional_translation_units must be an array")
    safe_units = [_safe_translation_unit_path(path) for path in units]
    if len(safe_units) != len(set(safe_units)):
        raise ValueError("additional translation units must not contain duplicates")
    if TRANSLATION_UNIT not in files:
        raise ValueError(f"missing {TRANSLATION_UNIT}")
    missing = [path for path in paths if path not in files]
    if missing:
        raise ValueError(f"missing analyzer fragments: {', '.join(missing)}")
    missing_units = [path for path in safe_units if path not in files]
    if missing_units:
        raise ValueError(f"missing analyzer translation units: {', '.join(missing_units)}")
    expanded = [_expand_text(str(files[TRANSLATION_UNIT]), paths, {path: str(files[path]) for path in paths})]
    for path in safe_units:
        expanded.append(f'#line 1 "{path}"\n')
        unit_source = str(files[path])
        expanded.append(unit_source)
        if unit_source and not unit_source.endswith("\n"):
            expanded.append("\n")
    return "".join(expanded)


def materialize_expanded_analyzer(root: Path | str, source: AnalyzerSource) -> Path:
    """Write a standalone expanded analyzer.cpp into an isolated source tree."""
    repo_root = Path(root)
    target = repo_root / TRANSLATION_UNIT
    target.write_text(source.text, encoding="utf-8")
    manifest_path = repo_root / MANIFEST_PATH
    manifest_path.write_text(json.dumps({
        "schema_version": 1,
        "translation_unit": TRANSLATION_UNIT,
        "include_fragments": [],
        "additional_translation_units": [],
        "materialized_from_source_sha256": source.source_sha256,
    }, indent=2) + "\n", encoding="utf-8")
    return target


def main() -> int:
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("inspect", "expand"))
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    source = read_analyzer_source(args.root)
    if args.command == "expand":
        print(source.text, end="")
        return 0
    print(json.dumps({
        "manifest": MANIFEST_PATH,
        "translation_unit": TRANSLATION_UNIT,
        "manifest_sha256": source.manifest_sha256,
        "source_sha256": source.source_sha256,
        "expanded_sha256": source.expanded_sha256,
        "files": source.file_sha256,
    }, sort_keys=True, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
