#!/usr/bin/env python3
"""Validate and package reproducible chord-candidate replay evidence."""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import os
import tempfile
from pathlib import Path
from typing import Iterable


INPUT_FIELDS = (
    "recording",
    "sequence",
    "start_sample",
    "sample_rate",
    "audio_frame_count",
    "duration_seconds",
    "hop_seconds",
    "analysis_window_seconds",
    "input_mode",
    "audio_path",
    "midi_path",
)
TRACE_FIELDS = (
    "recording",
    "sequence",
    "frame",
    "time_seconds",
    "center_sample",
    "expected_chords",
    "keyboard_chord",
    "keyboard_confidence",
    "keyboard_raw_chord",
    "keyboard_raw_confidence",
    "strict_template_evidence",
    "recovered_template_evidence",
    "keyboard_smoothed_chord",
    "keyboard_smoothed_confidence",
    "smoothed_template_evidence",
    "keyboard_chord_reason",
    "keyboard_raw_chord_reason",
    "keyboard_smoothed_chord_reason",
    "keyboard_analysis_midis",
    "keyboard_analysis_levels",
    "keyboard_smoothed_midis",
    "keyboard_smoothed_levels",
    "chord_hit",
)


def _read_tsv(path: Path, required_fields: Iterable[str], description: str) -> list[dict[str, str]]:
    with path.open("r", encoding="utf-8", newline="") as source:
        reader = csv.DictReader(source, delimiter="\t")
        if reader.fieldnames is None:
            raise ValueError(f"{description} has no header: {path}")
        missing = sorted(set(required_fields) - set(reader.fieldnames))
        if missing:
            raise ValueError(f"{description} is missing columns: {', '.join(missing)}")
        rows: list[dict[str, str]] = []
        for line_number, row in enumerate(reader, start=2):
            if None in row:
                raise ValueError(f"{description} has extra TSV cells on line {line_number}")
            if any(row.get(field) is None for field in required_fields):
                raise ValueError(f"{description} has a short TSV row on line {line_number}")
            rows.append(row)
    if not rows:
        raise ValueError(f"{description} has no data rows: {path}")
    return rows


def _integer(row: dict[str, str], field: str, context: str) -> int:
    try:
        value = int(row[field])
    except (KeyError, TypeError, ValueError) as error:
        raise ValueError(f"{context} has invalid {field}: {row.get(field)!r}") from error
    return value


def _finite_float(row: dict[str, str], field: str, context: str) -> float:
    try:
        value = float(row[field])
    except (KeyError, TypeError, ValueError) as error:
        raise ValueError(f"{context} has invalid {field}: {row.get(field)!r}") from error
    if not math.isfinite(value):
        raise ValueError(f"{context} has non-finite {field}")
    return value


def _sha256(path: Path, cache: dict[Path, str]) -> str:
    resolved = path.resolve(strict=True)
    if not resolved.is_file():
        raise ValueError(f"expected a regular file: {resolved}")
    if resolved not in cache:
        digest = hashlib.sha256()
        with resolved.open("rb") as source:
            for block in iter(lambda: source.read(1024 * 1024), b""):
                digest.update(block)
        cache[resolved] = digest.hexdigest()
    return cache[resolved]


def _existing_file(value: str, field: str, context: str) -> Path:
    path = Path(value).expanduser()
    if not path.is_absolute():
        path = Path.cwd() / path
    try:
        resolved = path.resolve(strict=True)
    except FileNotFoundError as error:
        raise ValueError(f"{context} {field} does not exist: {path}") from error
    if not resolved.is_file():
        raise ValueError(f"{context} {field} is not a file: {resolved}")
    return resolved


def build_manifest(
    inputs_path: Path,
    trace_path: Path,
    binary_path: Path,
    corpus: str,
    replay_target: str,
    sample_root: Path | None = None,
) -> dict[str, object]:
    inputs_path = inputs_path.resolve(strict=True)
    trace_path = trace_path.resolve(strict=True)
    binary_path = binary_path.resolve(strict=True)
    if not binary_path.is_file():
        raise ValueError(f"analyzer binary is not a file: {binary_path}")

    input_rows = _read_tsv(inputs_path, INPUT_FIELDS, "replay-input TSV")
    trace_rows = _read_tsv(trace_path, TRACE_FIELDS, "candidate-trace TSV")
    sequences: dict[str, dict[str, object]] = {}
    digest_cache: dict[Path, str] = {}

    for row_number, row in enumerate(input_rows, start=2):
        sequence = row["sequence"]
        context = f"replay-input line {row_number} ({sequence})"
        if not sequence or sequence in sequences:
            raise ValueError(f"{context} has an empty or duplicate sequence")
        sample_rate = _integer(row, "sample_rate", context)
        audio_frame_count = _integer(row, "audio_frame_count", context)
        start_sample = _integer(row, "start_sample", context)
        duration_seconds = _finite_float(row, "duration_seconds", context)
        hop_seconds = _finite_float(row, "hop_seconds", context)
        analysis_window_seconds = _finite_float(row, "analysis_window_seconds", context)
        if sample_rate <= 0 or audio_frame_count <= 0 or start_sample < 0:
            raise ValueError(f"{context} has invalid sample bounds or rate")
        if duration_seconds <= 0 or hop_seconds <= 0 or analysis_window_seconds <= 0:
            raise ValueError(f"{context} has non-positive replay timing")
        if start_sample + duration_seconds * sample_rate > audio_frame_count + 1:
            raise ValueError(f"{context} replay span extends beyond the source audio")
        if row["input_mode"] != "IsolatedKeyboard":
            raise ValueError(f"{context} uses unsupported input mode {row['input_mode']!r}")

        audio_path = _existing_file(row["audio_path"], "audio_path", context)
        midi_path = _existing_file(row["midi_path"], "midi_path", context)
        sequences[sequence] = {
            "recording": row["recording"],
            "sequence": sequence,
            "start_sample": start_sample,
            "sample_rate": sample_rate,
            "audio_frame_count": audio_frame_count,
            "duration_seconds": duration_seconds,
            "hop_seconds": hop_seconds,
            "analysis_window_seconds": analysis_window_seconds,
            "input_mode": row["input_mode"],
            "audio_path": str(audio_path),
            "audio_sha256": _sha256(audio_path, digest_cache),
            "midi_path": str(midi_path),
            "midi_sha256": _sha256(midi_path, digest_cache),
            "trace_rows": 0,
            "matched_frames": 0,
            "first_center_sample": None,
            "last_center_sample": None,
        }

    frames_by_sequence: dict[str, list[dict[str, str]]] = {key: [] for key in sequences}
    for row in trace_rows:
        sequence = row["sequence"]
        if sequence not in sequences:
            raise ValueError(f"candidate trace references unknown sequence {sequence!r}")
        if row["recording"] != sequences[sequence]["recording"]:
            raise ValueError(f"candidate trace recording does not match sequence {sequence!r}")
        frames_by_sequence[sequence].append(row)

    if set(sequence for sequence, frames in frames_by_sequence.items() if frames) != set(sequences):
        missing = sorted(set(sequences) - {key for key, frames in frames_by_sequence.items() if frames})
        raise ValueError(f"candidate trace has no frames for sequence(s): {', '.join(missing)}")

    for sequence, frames in frames_by_sequence.items():
        entry = sequences[sequence]
        start_sample = int(entry["start_sample"])
        sample_rate = int(entry["sample_rate"])
        audio_frame_count = int(entry["audio_frame_count"])
        hop_seconds = float(entry["hop_seconds"])
        prior_frame = -1
        prior_center = -1
        matched_frames = 0
        for row in frames:
            context = f"candidate trace sequence {sequence}"
            frame = _integer(row, "frame", context)
            center_sample = _integer(row, "center_sample", context)
            time_seconds = _finite_float(row, "time_seconds", context)
            if frame != prior_frame + 1:
                raise ValueError(f"{context} frame indexes are not contiguous from zero")
            expected_center = round(start_sample + frame * sample_rate * hop_seconds)
            if abs(center_sample - expected_center) > 1:
                raise ValueError(f"{context} center sample does not match the recorded replay timing")
            if center_sample < 0 or center_sample >= audio_frame_count or center_sample <= prior_center:
                raise ValueError(f"{context} has an out-of-range or non-increasing center sample")
            if abs(time_seconds - center_sample / sample_rate) > 0.00051 + 1.0 / sample_rate:
                raise ValueError(f"{context} time does not match its center sample")
            hit = _integer(row, "chord_hit", context)
            if hit not in (0, 1):
                raise ValueError(f"{context} has invalid chord_hit value {hit}")
            for confidence_field in ("keyboard_confidence", "keyboard_raw_confidence", "keyboard_smoothed_confidence"):
                _finite_float(row, confidence_field, context)
            if row["expected_chords"]:
                matched_frames += hit
            prior_frame = frame
            prior_center = center_sample
        entry["trace_rows"] = len(frames)
        entry["matched_frames"] = matched_frames
        entry["first_center_sample"] = _integer(frames[0], "center_sample", f"candidate trace {sequence}")
        entry["last_center_sample"] = _integer(frames[-1], "center_sample", f"candidate trace {sequence}")

    corpus_name = corpus.upper()
    sample_dir_variable = "MAPS_PIANO_SAMPLE_DIR" if corpus_name == "MAPS" else "MAESTRO_REAL_SAMPLE_DIR"
    if sample_root is None:
        replay_command = [
            "make", "-s", replay_target,
            f"PIANO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES={len(sequences)}",
        ]
        resolved_sample_root = None
    else:
        resolved_sample_root = str(sample_root.expanduser().resolve())
        replay_command = [
            "make", "-s", replay_target,
            f"{sample_dir_variable}={resolved_sample_root}",
            f"PIANO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES={len(sequences)}",
        ]

    input_fields = list(INPUT_FIELDS)
    with inputs_path.open("r", encoding="utf-8", newline="") as source:
        input_fields = list(csv.DictReader(source, delimiter="\t").fieldnames or input_fields)
    with trace_path.open("r", encoding="utf-8", newline="") as source:
        trace_fields = list(csv.DictReader(source, delimiter="\t").fieldnames or TRACE_FIELDS)

    return {
        "format": "music-analyzer-chord-candidate-evidence-v1",
        "corpus": corpus_name,
        "evidence_scope": (
            "Expected chord labels are derived from MIDI note sets, not human-verified chord symbols. "
            "This package is diagnostic replay evidence; it does not establish human chord accuracy."
        ),
        "replay": {
            "make_target": replay_target,
            "command": replay_command,
            "sample_root": resolved_sample_root,
        },
        "analyzer_binary": {"path": str(binary_path), "sha256": _sha256(binary_path, digest_cache)},
        "inputs_tsv": {"path": str(inputs_path), "sha256": _sha256(inputs_path, digest_cache)},
        "trace_tsv": {"path": str(trace_path), "sha256": _sha256(trace_path, digest_cache)},
        "input_fields": input_fields,
        "trace_fields": trace_fields,
        "sequence_count": len(sequences),
        "trace_row_count": len(trace_rows),
        "sequences": list(sequences.values()),
    }


def _write_json_atomically(output: Path, manifest: dict[str, object]) -> None:
    output = output.expanduser()
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            "w", encoding="utf-8", dir=output.parent,
            prefix=f".{output.name}.", suffix=".tmp", delete=False,
        ) as target:
            temporary_path = Path(target.name)
            json.dump(manifest, target, indent=2, sort_keys=True)
            target.write("\n")
            target.flush()
            os.fsync(target.fileno())
        os.replace(temporary_path, output)
    finally:
        if temporary_path is not None and temporary_path.exists():
            temporary_path.unlink()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--corpus", choices=("MAPS", "MAESTRO"), required=True)
    parser.add_argument("--inputs", type=Path, required=True)
    parser.add_argument("--trace", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--replay-target", required=True)
    parser.add_argument("--sample-root", type=Path)
    args = parser.parse_args()
    try:
        manifest = build_manifest(
            args.inputs, args.trace, args.binary, args.corpus, args.replay_target,
            args.sample_root,
        )
        _write_json_atomically(args.output, manifest)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(
        f"packaged {manifest['sequence_count']} {manifest['corpus']} chord replay sequences, "
        f"{manifest['trace_row_count']} trace rows -> {args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
