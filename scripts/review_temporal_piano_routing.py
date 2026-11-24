#!/usr/bin/env python3
"""Print the exact staged temporal piano routing patch after scope checks."""

import argparse
import subprocess
from pathlib import Path

from checkpoint_temporal_piano_routing import STAGED_PATHS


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
}
parser = argparse.ArgumentParser()
parser.add_argument("group", choices=groups, nargs="?", default="all")
group = parser.parse_args().group
if group == "duration-reference":
    for path in ("scripts/routing_duration_score.py", "scripts/midi_sustain_reference.py"):
        print(f"===== {path} =====")
        print((ROOT / path).read_text(), end="")
    raise SystemExit(0)
staged = git("diff", "--cached", "--name-only").splitlines()
if sorted(staged) != sorted(STAGED_PATHS):
    raise SystemExit(f"unexpected staged paths: {staged!r}")
selected = groups[group]
if selected is None:
    selected = staged
print(git("diff", "--cached", "--", *selected), end="")
