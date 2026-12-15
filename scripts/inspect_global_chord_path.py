#!/usr/bin/env python3
"""Print global-chord detector call sites and nearby root-selection code."""

from pathlib import Path

from analyzer_source import read_analyzer_source


def main() -> None:
    lines = read_analyzer_source(Path(__file__).resolve().parents[1]).text.splitlines()
    for index in range(35845, min(len(lines), 36110)):
        print(f"{index + 1:5}: {lines[index]}")


if __name__ == "__main__":
    main()
