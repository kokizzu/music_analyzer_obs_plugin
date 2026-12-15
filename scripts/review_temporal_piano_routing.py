#!/usr/bin/env python3
"""Print the exact staged temporal piano routing patch after scope checks."""

import argparse
import re
import subprocess
from pathlib import Path

from checkpoint_temporal_piano_routing import STAGED_PATHS
from analyzer_source import read_analyzer_source


ROOT = Path(__file__).resolve().parents[1]


def git(*args):
    return subprocess.run(
        ["git", *args], cwd=ROOT, check=True, text=True, capture_output=True
    ).stdout


groups = {
    "all": None,
    "logic": [
        "scripts/checkpoint_temporal_piano_routing.py",
        "scripts/pedal_note_duration_score.py",
        "scripts/temporal_piano_routing.py",
    ],
    "checkpoint": ["scripts/checkpoint_temporal_piano_routing.py"],
    "pedal": ["scripts/pedal_note_duration_score.py"],
    "routing": ["scripts/temporal_piano_routing.py"],
    "tests": [
        "tests/native_piano_route_cells.cpp",
        "tests/native_piano_route_cells.hpp",
        "tests/native_temporal_piano_pair.cpp",
        "tests/temporal_piano_routing.cpp",
        "tests/temporal_piano_routing.hpp",
        "tests/test_pedal_note_duration_score.py",
    ],
    "docs-build": [
        "Makefile",
        "docs/temporal_piano_routing.md",
        "make/temporal_piano_routing.mk",
        "scripts/review_temporal_piano_routing.py",
    ],
    "duration-reference": [],
    "analyzer-reference": [],
    "baseline-reference": [],
}
parser = argparse.ArgumentParser()
parser.add_argument("group", choices=groups, nargs="?", default="all")
group = parser.parse_args().group
if group == "duration-reference":
    for path in (
        "scripts/routing_duration_score.py",
        "scripts/midi_sustain_reference.py",
        "tests/analyzer_sustained.cpp",
    ):
        print(f"===== {path} =====")
        print((ROOT / path).read_text(), end="")
    raise SystemExit(0)
if group == "baseline-reference":
    path = "scripts/routing_duration_baseline.py"
    print(f"===== {path} =====")
    print((ROOT / path).read_text(), end="")
    raise SystemExit(0)
if group == "analyzer-reference":
    def block(text, marker):
        start = text.index(marker)
        opening = text.index("{", start)
        depth = 0
        for index in range(opening, len(text)):
            if text[index] == "{":
                depth += 1
            elif text[index] == "}":
                depth -= 1
                if depth == 0:
                    return text[start:index + 1]
        raise ValueError(f"Unclosed source block: {marker}")

    for path in ("src/joint_grace_restore.hpp", "src/detection_policy.hpp"):
        print(f"===== {path} =====")
        print((ROOT / path).read_text(), end="")
    header = (ROOT / "src/analyzer.hpp").read_text()
    print("===== NoteTrackingState =====")
    print(block(header, "struct NoteTrackingState"))
    source = read_analyzer_source(ROOT).text
    for marker in ("void smooth_note_grid_envelope(", "void update_note_tracking_from_levels("):
        print(f"===== {marker} =====")
        print(block(source, marker))
    raise SystemExit(0)
staged = git("diff", "--cached", "--name-only").splitlines()
if sorted(staged) != sorted(STAGED_PATHS):
    raise SystemExit(f"unexpected staged paths: {staged!r}")
selected = groups[group]
if selected is None:
    selected = staged
print(git("diff", "--cached", "--", *selected), end="")
