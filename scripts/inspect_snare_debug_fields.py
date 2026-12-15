#!/usr/bin/env python3
"""List snare diagnostics published by the analyzer snapshot."""

from pathlib import Path

from analyzer_source import analyzer_source_reader

def main() -> None:
    for path in (Path("src/analyzer.hpp"), analyzer_source_reader()):
        print(f"## {path}")
        for line_number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
            if "drum_debug_snare" in line:
                print(f"{line_number}: {line}")


if __name__ == "__main__":
    main()
