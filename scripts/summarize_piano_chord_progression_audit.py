#!/usr/bin/env python3
"""Summarize continuous chord-label tracking over annotated piano progressions."""

from __future__ import annotations

import argparse
import csv
from collections import defaultdict
from pathlib import Path


def _status(row: dict[str, str]) -> str:
    if row.get("chord_hit") == "1":
        return "correct"
    return "no_label" if row.get("keyboard_chord", "") in {"", "--"} else "wrong"


def summarize(path: Path) -> dict[str, int | float]:
    groups: dict[tuple[str, str], list[dict[str, str]]] = defaultdict(list)
    with path.open(encoding="utf-8", newline="") as source:
        reader = csv.DictReader(source, delimiter="\t")
        required = {
            "recording",
            "sequence",
            "frame",
            "time_seconds",
            "expected_chords",
            "keyboard_chord",
            "chord_hit",
        }
        missing = required - set(reader.fieldnames or ())
        if missing:
            raise ValueError(f"{path}: missing {', '.join(sorted(missing))}")
        for row in reader:
            groups[(row["recording"], row["sequence"])].append(row)

    sequences = frames = eligible = correct = no_label = wrong = transient_losses = 0
    chord_transitions = transitions_resolved_within_200ms = 0
    transition_delays: list[float] = []
    for rows in groups.values():
        rows.sort(key=lambda row: int(row["frame"]))
        if not rows:
            continue
        sequences += 1
        frames += len(rows)
        statuses = [_status(row) for row in rows]
        for row, status in zip(rows, statuses):
            if not row["expected_chords"]:
                continue
            eligible += 1
            if status == "correct":
                correct += 1
            elif status == "no_label":
                no_label += 1
            else:
                wrong += 1

        for first, middle, last in zip(rows, rows[1:], rows[2:]):
            same_expected = first["expected_chords"] != "" and (
                first["expected_chords"] == middle["expected_chords"] == last["expected_chords"]
            )
            if same_expected and first["chord_hit"] == last["chord_hit"] == "1" and middle["chord_hit"] != "1":
                transient_losses += 1

        segments: list[list[dict[str, str]]] = []
        for row in rows:
            expected = row["expected_chords"]
            if not expected:
                continue
            if not segments or segments[-1][-1]["expected_chords"] != expected:
                segments.append([row])
            else:
                segments[-1].append(row)
        for segment in segments[1:]:
            chord_transitions += 1
            start_seconds = float(segment[0]["time_seconds"])
            matched = next((row for row in segment if row["chord_hit"] == "1"), None)
            if matched is None:
                continue
            delay = max(0.0, float(matched["time_seconds"]) - start_seconds)
            transition_delays.append(delay)
            if delay <= 0.200001:
                transitions_resolved_within_200ms += 1

    return {
        "sequences": sequences,
        "frames": frames,
        "eligible_frames": eligible,
        "correct": correct,
        "no_label": no_label,
        "wrong": wrong,
        "transient_losses": transient_losses,
        "chord_transitions": chord_transitions,
        "resolved_transitions": len(transition_delays),
        "transitions_resolved_within_200ms": transitions_resolved_within_200ms,
        "resolved_transition_delay_sum_seconds": sum(transition_delays),
        "mean_resolved_transition_delay_seconds": (
            sum(transition_delays) / len(transition_delays) if transition_delays else 0.0
        ),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("inputs", nargs="+", type=Path)
    args = parser.parse_args()
    totals: dict[str, int | float] = defaultdict(float)
    for path in args.inputs:
        values = summarize(path)
        for key, value in values.items():
            if key != "mean_resolved_transition_delay_seconds":
                totals[key] += value
        print(
            f"piano_chord_progression_audit: source={path.name} sequences={values['sequences']} "
            f"frames={values['frames']} eligible={values['eligible_frames']} "
            f"correct={values['correct']}/{values['eligible_frames']} no_label={values['no_label']} "
            f"wrong={values['wrong']} transient_losses={values['transient_losses']} "
            f"transitions={values['chord_transitions']} "
            f"resolved={values['resolved_transitions']} "
            f"resolved_within_200ms={values['transitions_resolved_within_200ms']} "
            f"mean_resolved_transition_delay={values['mean_resolved_transition_delay_seconds']:.3f}s"
        )

    if len(args.inputs) > 1:
        transitions = int(totals["chord_transitions"])
        resolved = int(totals["transitions_resolved_within_200ms"])
        resolved_count = int(totals["resolved_transitions"])
        mean_delay = (
            float(totals["resolved_transition_delay_sum_seconds"]) / resolved_count
            if resolved_count
            else 0.0
        )
        print(
            f"piano_chord_progression_audit: combined sequences={int(totals['sequences'])} "
            f"frames={int(totals['frames'])} eligible={int(totals['eligible_frames'])} "
            f"correct={int(totals['correct'])}/{int(totals['eligible_frames'])} "
            f"no_label={int(totals['no_label'])} wrong={int(totals['wrong'])} "
            f"transient_losses={int(totals['transient_losses'])} transitions={transitions} "
            f"resolved={resolved_count} "
            f"resolved_within_200ms={resolved} "
            f"mean_resolved_transition_delay={mean_delay:.3f}s"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
