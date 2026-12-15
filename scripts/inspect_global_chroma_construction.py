#!/usr/bin/env python3
"""Print global chroma write sites used by full-mix chord detection."""

from pathlib import Path

from analyzer_source import analyzer_source_reader

def main() -> None:
    lines = analyzer_source_reader().read_text(encoding="utf-8").splitlines()
    for index in range(10620, min(len(lines), 10810)):
        print(f"{index + 1:5}: {lines[index]}")


if __name__ == "__main__":
    main()
