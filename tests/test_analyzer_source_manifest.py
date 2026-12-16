#!/usr/bin/env python3
"""Regression coverage for the analyzer source manifest and expander."""

from __future__ import annotations

import ast
import hashlib
import json
from pathlib import Path
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from analyzer_source import (  # noqa: E402
    expand_analyzer_files,
    analyzer_source_reader,
    materialize_expanded_analyzer,
    read_analyzer_source,
)


def manifest(fragments: list[str], additional_translation_units: list[str] | None = None) -> str:
    value = {
        "schema_version": 1,
        "translation_unit": "src/analyzer.cpp",
        "include_fragments": fragments,
    }
    if additional_translation_units is not None:
        value["additional_translation_units"] = additional_translation_units
    return json.dumps(value)


def main() -> None:
    current = read_analyzer_source(ROOT)
    raw = (ROOT / "src/analyzer.cpp").read_text(encoding="utf-8")
    translation_units = json.loads((ROOT / "src/analyzer_source_manifest.json").read_text(encoding="utf-8"))[
        "additional_translation_units"
    ]
    expected = raw
    for path in translation_units:
        module_source = (ROOT / path).read_text(encoding="utf-8")
        expected += f'#line 1 "{path}"\n' + module_source
    assert current.text == expected
    assert set(current.file_sha256) == {"src/analyzer.cpp", *translation_units}
    assert current.expanded_sha256 == hashlib.sha256(current.text.encode("utf-8")).hexdigest()
    reader = analyzer_source_reader(ROOT)
    assert reader.read_text() == current.text and reader.read_bytes() == current.text.encode("utf-8")
    with reader.open() as stream:
        assert stream.read() == current.text
    try:
        Path(reader)
    except TypeError:
        pass
    else:
        raise AssertionError("analyzer reader must not fall back to the raw translation-unit path")
    expanded = expand_analyzer_files(
        manifest(["src/analyzer_first.inc", "src/analyzer_second.inc"]),
        {
            "src/analyzer.cpp": '#include "analyzer_first.inc"\nint main_value;\n#include "analyzer_second.inc"\n',
            "src/analyzer_first.inc": "int first;\n",
            "src/analyzer_second.inc": "int second;\n",
        },
    )
    assert expanded == (
        '#line 1 "src/analyzer_first.inc"\nint first;\n#line 2 "src/analyzer.cpp"\n'
        "int main_value;\n"
        '#line 1 "src/analyzer_second.inc"\nint second;\n#line 4 "src/analyzer.cpp"\n'
    )

    multi_unit_manifest = manifest([], ["src/analyzer_window.cpp"])
    multi_unit = expand_analyzer_files(multi_unit_manifest, {
        "src/analyzer.cpp": "int main_unit;\n",
        "src/analyzer_window.cpp": "int window_unit;\n",
    })
    assert multi_unit == (
        "int main_unit;\n"
        '#line 1 "src/analyzer_window.cpp"\n'
        "int window_unit;\n"
    ), "source reader should preserve ordered independent analyzer translation units"

    rejected = (
        (manifest([]), {"src/analyzer.cpp": '#include "missing.inc"\n'}, "unlisted analyzer include"),
        (manifest(["src/analyzer_first.inc"]), {"src/analyzer.cpp": "int x;\n", "src/analyzer_first.inc": "int y;\n"}, "not included"),
        (manifest(["src/../escape.inc"]), {"src/analyzer.cpp": ""}, "unsafe analyzer source path"),
        (manifest(["src/analyzer_first.inc"]), {"src/analyzer.cpp": '#include "analyzer_first.inc"\n', "src/analyzer_first.inc": '#include "nested.inc"\n'}, "nested .inc"),
        (manifest(["src/analyzer_second.inc", "src/analyzer_first.inc"]), {
            "src/analyzer.cpp": '#include "analyzer_first.inc"\n#include "analyzer_second.inc"\n',
            "src/analyzer_first.inc": "int first;\n", "src/analyzer_second.inc": "int second;\n",
        }, "manifest order mismatch"),
        (manifest(["src/analyzer_first.inc", "src/analyzer_first.inc"]), {
            "src/analyzer.cpp": '#include "analyzer_first.inc"\n', "src/analyzer_first.inc": "int first;\n",
        }, "duplicates"),
        (manifest(["src/analyzer_first.inc"]), {"src/analyzer.cpp": "int x;\n"}, "missing analyzer fragments"),
        (manifest([], ["src/../escape.cpp"]), {"src/analyzer.cpp": "int x;\n"}, "unsafe analyzer source path"),
        (manifest([], ["src/analyzer_window.cpp"]), {"src/analyzer.cpp": "int x;\n"}, "missing analyzer translation units"),
        (manifest([], ["src/analyzer_window.cpp", "src/analyzer_window.cpp"]), {
            "src/analyzer.cpp": "int x;\n", "src/analyzer_window.cpp": "int y;\n",
        }, "translation units must not contain duplicates"),
    )
    for source_manifest, files, expected in rejected:
        try:
            expand_analyzer_files(source_manifest, files)
        except ValueError as error:
            assert expected in str(error), (expected, str(error))
        else:
            raise AssertionError(f"expander accepted invalid case: {expected}")

    with tempfile.TemporaryDirectory(prefix="analyzer-source-manifest-") as temporary:
        fixture = Path(temporary)
        (fixture / "src").mkdir()
        (fixture / "src/analyzer_source_manifest.json").write_text(
            manifest(["src/analyzer_first.inc"], ["src/analyzer_window.cpp"])
        )
        (fixture / "src/analyzer.cpp").write_text('#include "analyzer_first.inc"\nint body;\n')
        (fixture / "src/analyzer_first.inc").write_text("int fragment;\n")
        (fixture / "src/analyzer_window.cpp").write_text("int window_module;\n")
        fixture_source = read_analyzer_source(fixture)
        materialized = materialize_expanded_analyzer(fixture, fixture_source)
        assert materialized.read_text() == fixture_source.text
        materialized_source = read_analyzer_source(fixture)
        assert materialized_source.text == fixture_source.text
        assert materialized_source.source_sha256 != fixture_source.source_sha256

        legacy = fixture / "legacy"
        (legacy / "src").mkdir(parents=True)
        (legacy / "src/analyzer.cpp").write_text("int legacy;\n")
        assert read_analyzer_source(legacy).text == "int legacy;\n"
        (legacy / "src/analyzer.cpp").write_text('#include "analyzer_missing.inc"\n')
        try:
            read_analyzer_source(legacy)
        except ValueError as error:
            assert "unlisted analyzer include" in str(error)
        else:
            raise AssertionError("legacy monolithic fallback accepted an unlisted fragment")

    migrated = []
    for folder in (ROOT / "scripts", ROOT / "tests"):
        for path in folder.glob("*.py"):
            text = path.read_text(encoding="utf-8")
            if "analyzer_source" in text:
                ast.parse(text, filename=str(path))
                migrated.append(path)
    assert len(migrated) >= 80, f"expected the analyzer source consumers to migrate, found {len(migrated)}"
    print(f"test_analyzer_source_manifest: 24 checks passed; {len(migrated)} source consumers parse")


if __name__ == "__main__":
    main()
