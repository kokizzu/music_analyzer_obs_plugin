#!/usr/bin/env python3
"""Measure BPM performance on bounded locally prepared labeled audio fixtures."""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from typing import NamedTuple


SUMMARY = re.compile(
    r"tempo hits (\d+)/(\d+), no-estimate (\d+), mean abs error ([0-9.]+), max abs error ([0-9.]+)"
)
PLAN = re.compile(
    r"MAESTRO tempo plan\tid=([^\t]+)\texpected=([0-9.]+)\tduration=([0-9.]+)"
)
DIAGNOSTIC = re.compile(
    r"MAESTRO tempo diag\tid=([^\t]+)\texpected=([0-9.]+)\tgot=([0-9.]+)\traw=([0-9.]+)"
    r"\tconfidence=([0-9.]+).*?\terror=([0-9.]+)\tstatus=([^\t]+)"
)
TEMPO_BANDS = ("slow", "medium", "fast")
CADENCE_MODES = ("offline", "live")
TEMPO_ALIAS_RATIOS = (
    ("same", 1.0),
    ("half", 0.5),
    ("double", 2.0),
    ("two_thirds", 2.0 / 3.0),
    ("three_halves", 1.5),
    ("three_quarters", 0.75),
    ("four_thirds", 4.0 / 3.0),
)


class TempoPlan(NamedTuple):
    expected_bpm: float
    duration_seconds: float


class Measurement(NamedTuple):
    recording_id: str
    expected_bpm: float
    got_bpm: float
    raw_bpm: float
    confidence: float
    absolute_error: float
    status: str


class MeasurementSummary(NamedTuple):
    hits: int
    measured: int
    no_estimate: int
    mean_estimate_error: float
    max_estimate_error: float


def parse_fixture(value: str) -> tuple[str, Path]:
    label, separator, root = value.partition("=")
    if not separator or not label or not root:
        raise argparse.ArgumentTypeError("fixture must be LABEL=PATH")
    return label, Path(root)


def parse_plan_records(output: str) -> dict[str, TempoPlan]:
    records: dict[str, TempoPlan] = {}
    for line in output.splitlines():
        match = PLAN.search(line)
        if not match:
            continue
        recording_id, expected, duration = match.groups()
        if recording_id in records:
            raise ValueError(f"duplicate tempo plan entry for {recording_id}")
        records[recording_id] = TempoPlan(float(expected), float(duration))
    return records


def _tempo_band(expected_bpm: float) -> str:
    if expected_bpm < 90.0:
        return "slow"
    if expected_bpm < 130.0:
        return "medium"
    return "fast"


def configure_cadence(environment: dict[str, str], cadence: str) -> None:
    if cadence not in CADENCE_MODES:
        raise ValueError(f"unsupported BPM cadence: {cadence}")
    environment["MUSIC_ANALYZER_MAESTRO_BPM_LIVE_CADENCE"] = "1" if cadence == "live" else "0"


def classify_candidate_tempo(expected_bpm: float, candidate_bpm: int, tolerance: float = 8.0) -> str:
    if expected_bpm <= 0.0 or candidate_bpm <= 0:
        return "no_candidate"
    for relationship, ratio in TEMPO_ALIAS_RATIOS:
        if abs(candidate_bpm - expected_bpm * ratio) <= tolerance:
            return relationship
    return "other"


def select_stratified_recording_ids(
    plans: dict[str, TempoPlan], count: int
) -> list[str]:
    """Choose stable IDs in slow, medium, fast order, round-robin by tempo band."""
    if count <= 0:
        return []
    buckets: dict[str, list[str]] = {band: [] for band in TEMPO_BANDS}
    for recording_id, plan in plans.items():
        buckets[_tempo_band(plan.expected_bpm)].append(recording_id)
    for bucket in buckets.values():
        bucket.sort(key=lambda item: (plans[item].expected_bpm, item))

    selected: list[str] = []
    while len(selected) < count:
        added = False
        for band in TEMPO_BANDS:
            if buckets[band]:
                selected.append(buckets[band].pop(0))
                added = True
                if len(selected) == count:
                    break
        if not added:
            break
    return selected


def parse_diagnostic_lines(output: str) -> list[Measurement]:
    rows = []
    for line in output.splitlines():
        match = DIAGNOSTIC.search(line)
        if not match:
            continue
        recording_id, expected, got, raw, confidence, error, status = match.groups()
        rows.append(
            Measurement(
                recording_id,
                float(expected),
                float(got),
                float(raw),
                float(confidence),
                float(error),
                status,
            )
        )
    return rows


def summarize_measurements(rows: list[Measurement]) -> MeasurementSummary:
    """Keep no-estimates in the hit-rate denominator while separating their error."""
    hits = sum(row.status == "hit" for row in rows)
    no_estimate = sum(row.status == "no-estimate" or row.got_bpm <= 0.0 for row in rows)
    estimated_errors = [row.absolute_error for row in rows if row.got_bpm > 0.0]
    return MeasurementSummary(
        hits,
        len(rows),
        no_estimate,
        sum(estimated_errors) / len(estimated_errors) if estimated_errors else 0.0,
        max(estimated_errors, default=0.0),
    )


def _guess_fixture_label(root: Path) -> str:
    name = f"{root.parent.name} {root.name}".lower()
    aliases = (
        ("ballroom", "Ballroom"),
        ("gtzan", "GTZAN-Rhythm"),
        ("candombe", "Candombe"),
        ("filobass", "FiloBass"),
        ("kraisler", "Kraisler"),
    )
    for token, label in aliases:
        if token in name:
            return label
    return root.name


def collect_fixtures(
    explicit: list[tuple[str, Path]], discovery_roots: list[Path]
) -> list[tuple[str, Path]]:
    fixtures: list[tuple[str, Path]] = []
    seen: set[Path] = set()
    for label, root in explicit:
        resolved = root.resolve()
        if resolved not in seen:
            fixtures.append((label, root))
            seen.add(resolved)
    discovered: list[tuple[str, Path]] = []
    for discovery_root in discovery_roots:
        if not discovery_root.is_dir():
            continue
        manifests = list(discovery_root.rglob("maestro-v3.0.0.csv"))
        direct_manifest = discovery_root / "maestro-v3.0.0.csv"
        if direct_manifest.is_file() and direct_manifest not in manifests:
            manifests.append(direct_manifest)
        for manifest in manifests:
            root = manifest.parent
            label = _guess_fixture_label(root)
            if not root.name.endswith("-tempo-fixture") and label == root.name:
                continue
            resolved = root.resolve()
            if resolved not in seen:
                discovered.append((label, root))
                seen.add(resolved)
    used_labels = {label for label, _ in fixtures}
    for label, root in sorted(discovered, key=lambda item: (item[0].lower(), str(item[1]))):
        if label in used_labels:
            label = f"{label} ({root.name})"
        fixtures.append((label, root))
        used_labels.add(label)
    return fixtures


def validate_frame_diagnostics(
    path: Path, expected_ids: set[str], expected_cadence: str
) -> tuple[int, Counter[str], Counter[int], dict[str, int]]:
    frame_count = 0
    rejection_counts: Counter[str] = Counter()
    leading_candidate_bpms: Counter[int] = Counter()
    candidate_votes: dict[str, Counter[int]] = {}
    found_ids: set[str] = set()
    with path.open(encoding="utf-8") as source:
        for line_number, line in enumerate(source, start=1):
            try:
                row = json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"invalid JSONL at {path}:{line_number}: {error}") from error
            required = {
                "recording_id",
                "cadence",
                "frame_index",
                "offset_seconds",
                "expected_bpm",
                "raw_bpm",
                "confidence",
                "accepted",
                "rejection_reason",
                "candidates",
            }
            missing = required - row.keys()
            if missing:
                raise ValueError(f"missing diagnostic keys in {path}:{line_number}: {sorted(missing)}")
            if row["cadence"] != expected_cadence:
                raise ValueError(f"unexpected cadence in {path}:{line_number}: {row['cadence']}")
            if not isinstance(row["candidates"], list):
                raise ValueError(f"candidates must be an array in {path}:{line_number}")
            for candidate in row["candidates"]:
                if (
                    not isinstance(candidate, dict)
                    or "bpm" not in candidate
                    or "score" not in candidate
                    or not isinstance(candidate.get("label_probe", False), bool)
                ):
                    raise ValueError(f"malformed candidate in {path}:{line_number}")
            frame_count += 1
            found_ids.add(row["recording_id"])
            reason = row["rejection_reason"] or "accepted"
            rejection_counts[reason] += 1
            leading_candidate = next(
                (candidate for candidate in row["candidates"] if not candidate.get("label_probe", False)),
                None,
            )
            if leading_candidate:
                bpm = int(leading_candidate["bpm"])
                leading_candidate_bpms[bpm] += 1
                candidate_votes.setdefault(row["recording_id"], Counter())[bpm] += 1
    if not expected_ids.issubset(found_ids):
        missing = sorted(expected_ids - found_ids)
        raise ValueError(f"frame diagnostics omit selected recordings: {', '.join(missing)}")
    if frame_count == 0:
        raise ValueError(f"frame diagnostics are empty: {path}")
    dominant_candidates = {
        recording_id: votes.most_common(1)[0][0]
        for recording_id, votes in candidate_votes.items()
        if votes
    }
    return frame_count, rejection_counts, leading_candidate_bpms, dominant_candidates


def summarize_candidate_aliases(
    dominant_candidates: dict[str, int], plans: dict[str, TempoPlan], expected_ids: set[str], tolerance: float
) -> Counter[str]:
    relationships: Counter[str] = Counter()
    for recording_id in expected_ids:
        candidate_bpm = dominant_candidates.get(recording_id)
        relationship = (
            classify_candidate_tempo(plans[recording_id].expected_bpm, candidate_bpm, tolerance)
            if candidate_bpm is not None
            else "no_candidate"
        )
        relationships[relationship] += 1
    return relationships


def _base_environment(
    root: Path, scan_recordings: int, tolerance: int, cadence: str
) -> dict[str, str]:
    env = os.environ.copy()
    env.update(
        {
            "MUSIC_ANALYZER_MAESTRO_ROOT": str(root),
            "MUSIC_ANALYZER_MAESTRO_REQUIRED": "1",
            "MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS": "1",
            "MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS": "1",
            "MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW": "1",
            "MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW": "1",
            "MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY": "1",
            "MUSIC_ANALYZER_MAESTRO_VALIDATE_BPM": "1",
            "MUSIC_ANALYZER_MAESTRO_MEASURE_ALL_TEMPO": "1",
            "MUSIC_ANALYZER_MAESTRO_MAX_RECORDINGS": str(scan_recordings),
            "MUSIC_ANALYZER_MAESTRO_MIN_BPM_PASS_PERCENT": "0",
            "MUSIC_ANALYZER_MAESTRO_BPM_TOLERANCE": str(tolerance),
        }
    )
    configure_cadence(env, cadence)
    return env


def _run(binary: str, env: dict[str, str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run([binary], env=env, capture_output=True, text=True, check=False)


def _safe_label(label: str) -> str:
    value = re.sub(r"[^A-Za-z0-9._-]+", "_", label).strip("._-")
    return value or "fixture"


def _configure_parser(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--binary", required=True)
    parser.add_argument("--fixture", action="append", type=parse_fixture, default=[])
    parser.add_argument("--discover-under", action="append", type=Path, default=[])
    parser.add_argument("--required-recordings", type=int, default=5)
    parser.add_argument("--scan-recordings", type=int, default=100)
    parser.add_argument("--max-seconds", type=int, default=3)
    parser.add_argument("--sweep-windows", type=int, nargs="+")
    parser.add_argument("--cadences", type=str, nargs="+", choices=CADENCE_MODES, default=["offline"])
    parser.add_argument("--tolerance", type=int, default=8)
    parser.add_argument("--min-pass-percent", type=int, default=0)
    parser.add_argument("--diagnostics-dir", type=Path)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    _configure_parser(parser)
    args = parser.parse_args(argv)
    windows = list(dict.fromkeys(args.sweep_windows or [args.max_seconds]))
    if not windows or any(window <= 0 for window in windows):
        parser.error("window lengths must be positive integers")
    if args.required_recordings <= 0 or args.scan_recordings <= 0:
        parser.error("recording counts must be positive")

    fixtures = collect_fixtures(args.fixture, args.discover_under)
    if not fixtures:
        print("no labeled local BPM fixtures were found", file=sys.stderr)
        return 2
    if args.diagnostics_dir:
        args.diagnostics_dir.mkdir(parents=True, exist_ok=True)

    for label, root in fixtures:
        manifest = root / "maestro-v3.0.0.csv"
        if not manifest.is_file():
            print(f"{label}: missing local labeled fixture: {manifest}", file=sys.stderr)
            return 2

        plan_env = _base_environment(root, args.scan_recordings, args.tolerance, "offline")
        plan_env["MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS"] = str(max(windows))
        plan_env["MUSIC_ANALYZER_MAESTRO_PLAN_TEMPO"] = "1"
        plan_result = _run(args.binary, plan_env)
        plan_output = plan_result.stdout + plan_result.stderr
        if plan_result.returncode != 0:
            print(plan_output, end="" if plan_output.endswith("\n") else "\n")
            print(f"{label}: tempo planning exited with {plan_result.returncode}", file=sys.stderr)
            return plan_result.returncode
        try:
            plans = parse_plan_records(plan_output)
        except ValueError as error:
            print(f"{label}: {error}", file=sys.stderr)
            return 1
        fixture_required = min(args.required_recordings, len(plans))
        if fixture_required < args.required_recordings and fixture_required < 3:
            is_explicit = any(explicit_root.resolve() == root.resolve() for _, explicit_root in args.fixture)
            if not is_explicit:
                print(
                    f"skipping {label}: only {fixture_required} recordings qualify for a "
                    f"{max(windows)}s window; at least 3 are needed",
                    file=sys.stderr,
                )
                continue
            print(
                f"{label}: only {fixture_required} recordings qualify for a {max(windows)}s window; "
                f"need {args.required_recordings}",
                file=sys.stderr,
            )
            return 1
        selected_ids = select_stratified_recording_ids(plans, fixture_required)
        if len(selected_ids) < fixture_required:
            print(
                f"{label}: only {len(selected_ids)} recordings qualify for a {max(windows)}s window; "
                f"need {fixture_required}",
                file=sys.stderr,
            )
            return 1
        expected_ids = set(selected_ids)
        print(
            f"== {label} ({root}) ==\n"
            f"selected {len(selected_ids)} labeled recordings by tempo band"
            + (f" (requested {args.required_recordings}; using all available)" if len(selected_ids) < args.required_recordings else "")
            + ": "
            + ", ".join(
                f"{recording_id}={plans[recording_id].expected_bpm:.2f}"
                for recording_id in selected_ids
            )
        )

        for cadence in args.cadences:
            for window in windows:
                env = _base_environment(root, args.scan_recordings, args.tolerance, cadence)
                env.update(
                    {
                        "MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS": str(window),
                        "MUSIC_ANALYZER_MAESTRO_TEMPO_RECORDING_IDS": "\n".join(selected_ids),
                        "MUSIC_ANALYZER_MAESTRO_REQUIRED_TEMPO_RECORDINGS": str(len(selected_ids)),
                    }
                )
                diagnostic_path = None
                if args.diagnostics_dir:
                    diagnostic_path = args.diagnostics_dir / f"{_safe_label(label)}_{cadence}_{window}s.jsonl"
                    env["MUSIC_ANALYZER_MAESTRO_BPM_FRAME_DIAGNOSTICS"] = str(diagnostic_path)
                result = _run(args.binary, env)
                output = result.stdout + result.stderr
                if result.returncode != 0:
                    print(output, end="" if output.endswith("\n") else "\n")
                    print(f"{label} ({cadence}/{window}s): analyzer exited with {result.returncode}", file=sys.stderr)
                    return result.returncode
                summary_match = SUMMARY.search(output)
                if not summary_match:
                    print(output, end="" if output.endswith("\n") else "\n")
                    print(f"{label} ({cadence}/{window}s): BPM summary line was missing", file=sys.stderr)
                    return 1
                cpp_hits, cpp_measured, cpp_no_estimate, _, _ = summary_match.groups()
                rows = parse_diagnostic_lines(output)
                stats = summarize_measurements(rows)
                row_ids = {row.recording_id for row in rows}
                if row_ids != expected_ids or len(rows) != len(selected_ids):
                    missing = sorted(expected_ids - row_ids)
                    unexpected = sorted(row_ids - expected_ids)
                    print(
                        f"{label} ({cadence}/{window}s): selected recording mismatch; "
                        f"missing={missing}, unexpected={unexpected}, rows={len(rows)}",
                        file=sys.stderr,
                    )
                    return 1
                if stats.hits != int(cpp_hits) or stats.measured != int(cpp_measured):
                    print(f"{label} ({cadence}/{window}s): parsed diagnostics disagree with analyzer summary", file=sys.stderr)
                    return 1
                if stats.no_estimate != int(cpp_no_estimate):
                    print(f"{label} ({cadence}/{window}s): no-estimate diagnostics disagree with analyzer summary", file=sys.stderr)
                    return 1
                if stats.measured < fixture_required:
                    print(
                        f"{label} ({cadence}/{window}s): expected at least {fixture_required} recordings, "
                        f"measured {stats.measured}",
                        file=sys.stderr,
                    )
                    return 1
                pass_percent = stats.hits * 100.0 / stats.measured if stats.measured else 0.0
                print(
                    f"{cadence}/{window}s: {stats.hits}/{stats.measured} within {args.tolerance} BPM; "
                    f"{stats.no_estimate} suppressed estimates counted as misses; "
                    f"mean abs error on estimates {stats.mean_estimate_error:.2f}, "
                    f"max {stats.max_estimate_error:.2f}; hit rate {pass_percent:.1f}%"
                )
                if pass_percent < args.min_pass_percent:
                    print(
                        f"{label} ({cadence}/{window}s): hit rate {pass_percent:.1f}% is below "
                        f"required {args.min_pass_percent}%",
                        file=sys.stderr,
                    )
                    return 1
                if diagnostic_path:
                    try:
                        frame_count, rejection_counts, candidate_bpms, dominant_candidates = (
                            validate_frame_diagnostics(diagnostic_path, expected_ids, cadence)
                        )
                    except (OSError, ValueError) as error:
                        print(f"{label} ({cadence}/{window}s): {error}", file=sys.stderr)
                        return 1
                    gate_summary = ", ".join(
                        f"{reason}={count}" for reason, count in sorted(rejection_counts.items())
                    )
                    candidate_summary = ", ".join(
                        f"{bpm} BPM={count} frames"
                        for bpm, count in candidate_bpms.most_common(5)
                    ) or "no candidates"
                    alias_counts = summarize_candidate_aliases(
                        dominant_candidates, plans, expected_ids, args.tolerance
                    )
                    alias_summary = ", ".join(
                        f"{name}={alias_counts[name]}/{len(expected_ids)}"
                        for name, _ in TEMPO_ALIAS_RATIOS
                    )
                    alias_summary += f", other={alias_counts['other']}/{len(expected_ids)}"
                    alias_summary += f", no-candidate={alias_counts['no_candidate']}/{len(expected_ids)}"
                    print(
                        f"frame diagnostics: {diagnostic_path} ({frame_count} frames; "
                        f"gates: {gate_summary}; leading candidates: {candidate_summary})"
                    )
                    print(f"dominant candidate/label aliases by recording: {alias_summary}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
