#!/usr/bin/env python3
"""Score analyzer chord aliases against GuitarSet's instructed chord sheet."""

import argparse
import csv
import json
import os
import re
import sys
import tempfile
from collections import defaultdict


NATURAL_PITCH_CLASS = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
QUALITY_ALIASES = {
    "": "maj",
    "maj": "maj",
    "major": "maj",
    "m": "min",
    "min": "min",
    "minor": "min",
    "-": "min",
    "7": "7",
    "dom7": "7",
    "dominant7": "7",
    "maj7": "maj7",
    "major7": "maj7",
    "m7": "min7",
    "min7": "min7",
    "minor7": "min7",
    "maj6": "maj6",
    "major6": "maj6",
    "m6": "min6",
    "min6": "min6",
    "minor6": "min6",
    "6": "6",
    "maj9": "maj9",
    "major9": "maj9",
    "m9": "min9",
    "min9": "min9",
    "minor9": "min9",
    "9": "9",
    "add9": "add9",
    "add2": "add2",
    "sus": "sus",
    "sus2": "sus2",
    "sus4": "sus4",
    "dim": "dim",
    "diminished": "dim",
    "o": "dim",
    "°": "dim",
    "dim7": "dim7",
    "hdim7": "min7b5",
    "half-diminished7": "min7b5",
    "ø": "min7b5",
    "ø7": "min7b5",
    "aug": "aug",
    "augmented": "aug",
    "+": "aug",
    "5": "5",
    "pow": "5",
    "power": "5",
    "m7b5": "min7b5",
    "min7b5": "min7b5",
    "7b5": "7b5",
    "11": "11",
    "13": "13",
}
ROOT_PATTERN = re.compile(r"^([A-Ga-g])([#b]?)(.*)$")


def parse_chord_symbol(value):
    if not isinstance(value, str):
        return None
    label = value.strip().replace("♭", "b").replace("♯", "#")
    if not label or label in ("--", "N", "X"):
        return None

    # GuitarSet's performed stream can encode inversions with /1; inversion is
    # not part of the instructed root/quality comparison.
    label = label.split("/", 1)[0]
    match = ROOT_PATTERN.match(label)
    if not match:
        return None
    letter, accidental, suffix = match.groups()
    pitch_class = NATURAL_PITCH_CLASS[letter.upper()]
    if accidental == "#":
        pitch_class += 1
    elif accidental == "b":
        pitch_class -= 1

    suffix = suffix.strip().lstrip(":").strip().lower()
    quality = QUALITY_ALIASES.get(suffix)
    return pitch_class % 12, quality


def split_candidate_labels(value):
    if not isinstance(value, str) or not value.strip() or value.strip() == "--":
        return []
    return [label.strip() for label in value.split("=") if label.strip() and label.strip() != "--"]


def load_instructed_chords(manifest_path):
    result = defaultdict(list)
    with open(manifest_path, "r", encoding="utf-8") as stream:
        for line_number, line in enumerate(stream, 1):
            if not line.strip() or line.startswith("#"):
                continue
            fields = line.rstrip("\n").split("\t")
            if fields[0] != "CHORD_INSTRUCTED":
                continue
            if len(fields) < 5:
                raise ValueError(f"{manifest_path}:{line_number}: malformed instructed-chord row")
            recording_id = fields[1]
            start = float(fields[2])
            end = float(fields[3])
            label = fields[4]
            if not recording_id or not (start >= 0.0 and end > start):
                raise ValueError(f"{manifest_path}:{line_number}: invalid instructed-chord interval")
            result[recording_id].append((start, end, label))

    for segments in result.values():
        segments.sort(key=lambda segment: (segment[0], segment[1]))
    return result


def chord_at(segments, time_seconds):
    for start, end, label in segments:
        if time_seconds < start:
            return None
        if time_seconds < end:
            return label
    return None


def metric(hits, total):
    return {
        "hits": hits,
        "windows": total,
        "percent": round(100.0 * hits / total, 2) if total else None,
    }


def score_rows(chords_by_recording, prediction_rows):
    report = {
        "corpus": "GuitarSet",
        "reference": "instructed chord annotation (lead-sheet progression)",
        "interval_rule": "start inclusive, end exclusive; compare at analyzer window center",
        "windows": 0,
        "recordings": 0,
        "unannotated_windows": 0,
        "unparseable_reference_windows": 0,
        "unsupported_reference_quality_windows": 0,
    }
    unsupported_reference_labels = defaultdict(int)
    exact_first = exact_any = root_first = 0
    exact_total = root_total = 0
    major_minor_first = major_minor_total = 0
    evaluated_recordings = set()

    for row_number, row in enumerate(prediction_rows, 1):
        try:
            recording_id = row["recording_id"]
            center = float(row["center_seconds"])
            detected = row["guitar_chord"]
        except (KeyError, TypeError, ValueError) as error:
            raise ValueError(f"prediction row {row_number}: missing or invalid analyzer fields") from error

        reference_label = chord_at(chords_by_recording.get(recording_id, []), center)
        if reference_label is None:
            report["unannotated_windows"] += 1
            continue

        expected = parse_chord_symbol(reference_label)
        if expected is None:
            report["unparseable_reference_windows"] += 1
            unsupported_reference_labels[reference_label] += 1
            continue
        expected_root, expected_quality = expected
        candidates = split_candidate_labels(detected)
        parsed_candidates = [parse_chord_symbol(label) for label in candidates]
        first = parsed_candidates[0] if parsed_candidates else None
        exact_total += expected_quality is not None
        root_total += 1
        report["windows"] += 1
        evaluated_recordings.add(recording_id)

        if first is not None:
            root_first += first[0] == expected_root
            exact_first += expected_quality is not None and first == expected
            if expected_quality in ("maj", "min"):
                major_minor_total += 1
                major_minor_first += first == expected
        elif expected_quality in ("maj", "min"):
            major_minor_total += 1

        if expected_quality is not None and any(candidate == expected for candidate in parsed_candidates):
            exact_any += 1

        if expected_quality is None:
            report["unsupported_reference_quality_windows"] += 1
            unsupported_reference_labels[reference_label] += 1

    report["recordings"] = len(evaluated_recordings)
    report["root_first_label"] = metric(root_first, root_total)
    report["exact_first_label"] = metric(exact_first, exact_total)
    report["exact_any_alias"] = metric(exact_any, exact_total)
    report["major_minor_first_label"] = metric(major_minor_first, major_minor_total)
    report["unsupported_reference_labels"] = dict(sorted(unsupported_reference_labels.items()))
    return report


def evaluate_files(manifest_path, predictions_path):
    chords = load_instructed_chords(manifest_path)
    with open(predictions_path, "r", encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t")
        required = {"recording_id", "center_seconds", "guitar_chord"}
        if not required.issubset(reader.fieldnames or []):
            missing = ", ".join(sorted(required.difference(reader.fieldnames or [])))
            raise ValueError(f"prediction TSV is missing required columns: {missing}")
        report = score_rows(chords, reader)
    if not report["windows"]:
        raise ValueError("no analyzer windows overlapped parseable instructed chord labels")
    return report


def write_json_atomic(path, report):
    parent = os.path.dirname(os.path.abspath(path))
    os.makedirs(parent, exist_ok=True)
    fd, temporary_path = tempfile.mkstemp(prefix=".guitarset-chord-report-", suffix=".tmp", dir=parent)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as stream:
            json.dump(report, stream, indent=2, sort_keys=True)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_path, path)
    except Exception:
        try:
            os.unlink(temporary_path)
        except OSError:
            pass
        raise


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", required=True)
    parser.add_argument("--predictions", required=True)
    parser.add_argument("--output", help="optional JSON report path")
    parser.add_argument("--min-windows", type=int, default=1)
    args = parser.parse_args(argv)
    try:
        report = evaluate_files(args.manifest, args.predictions)
    except (OSError, ValueError, csv.Error) as error:
        print(f"evaluate_guitarset_instructed_chords: {error}", file=sys.stderr)
        return 1
    if report["windows"] < args.min_windows:
        print(
            f"evaluate_guitarset_instructed_chords: expected at least {args.min_windows} labeled windows, "
            f"got {report['windows']}",
            file=sys.stderr,
        )
        return 1
    if args.output:
        write_json_atomic(args.output, report)
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
