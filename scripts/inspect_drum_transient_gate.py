#!/usr/bin/env python3
"""Print the drum-transient decision feeding final real-mix drum gates."""

from pathlib import Path

from analyzer_source import read_analyzer_source


def main() -> None:
    lines = read_analyzer_source(Path(__file__).resolve().parents[1]).text.splitlines()
    for index, line in enumerate(lines):
        if "const bool drum_transient" not in line:
            continue
        print(f"== {path}:{index + 1} ==")
        for current in range(max(0, index - 20), min(len(lines), index + 36)):
            print(f"{current + 1:5}: {lines[current]}")


if __name__ == "__main__":
    main()
