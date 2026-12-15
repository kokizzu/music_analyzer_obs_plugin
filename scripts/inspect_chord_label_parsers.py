#!/usr/bin/env python3
"""List chord-label parsing and template helpers in the analyzer source."""

from pathlib import Path

from analyzer_source import read_analyzer_source


ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    for number, line in enumerate(read_analyzer_source(ROOT).text.splitlines(), 1):
        lowered = line.lower()
        if "chord" in lowered and ("parse" in lowered or "template" in lowered):
            print(f"{number}: {line}")


if __name__ == "__main__":
    main()
