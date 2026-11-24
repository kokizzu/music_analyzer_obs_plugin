#!/usr/bin/env python3
"""Summarize the frozen keyboard-duration candidate screen."""

import json
import sys
import csv
from pathlib import Path

from detection_validation_store import Store
from routing_duration_baseline import ROOT
from temporal_duration_experiment import source_family


with Store() as store:
    plan_row = store.connection.execute(
        "select payload from evidence where id='temporal-duration-plan'"
    ).fetchone()
    if not plan_row:
        raise SystemExit("No temporal duration plan is recorded")
    plan = json.loads(store.get(plan_row[0]))
    if len(sys.argv) > 1 and sys.argv[1] == "provenance":
        baseline = json.loads((ROOT / "build/routing_duration_baseline/f3c7f7a446eed267/report.json").read_text())
        audited = []
        for sample in [*baseline["selection"], *plan["recordings"]]:
            audio = Path(sample["audio"])
            base = ROOT / "build" / audio.parts[1]
            manifest = base / "maestro-v3.0.0.csv"
            relative = Path(*audio.parts[2:]).as_posix()
            with manifest.open(newline="") as stream:
                row = next((item for item in csv.DictReader(stream) if item["audio_filename"] == relative), None)
            audited.append(dict(
                id=sample["id"], canonical_composer=row["canonical_composer"] if row else None,
                split=row["split"] if row else None, source_family=source_family(sample["audio"]),
                audio_sha256=sample["audio_sha256"], midi_sha256=sample["midi_sha256"],
            ))
        families = [item["source_family"] for item in audited]
        print(json.dumps(dict(recordings=audited, unique_source_families=len(set(families))), indent=2))
        raise SystemExit(0)
    row = store.connection.execute(
        "select payload from evidence where id='temporal-duration-exploration'"
    ).fetchone()
    if not row:
        raise SystemExit("No temporal duration exploration is recorded")
    report = json.loads(store.get(row[0]))

summary = {}
for candidate_id, candidate in report["recordings"].items():
    summary[candidate_id] = {
        "passed": candidate["passed"],
        "recordings": {},
    }
    for name, result in candidate["recordings"].items():
        before, after = result["key_before"], result["key_after"]
        before_any, after_any = result["any_row_before"], result["any_row_after"]
        summary[candidate_id]["recordings"][name] = {
            "key_missing_seconds_delta": round(after["missing_note_seconds"] - before["missing_note_seconds"], 6),
            "key_early_release_seconds_delta": round(after["early_release_seconds"] - before["early_release_seconds"], 6),
            "key_unsupported_seconds_delta": round(after["annotation_unsupported_note_seconds"] - before["annotation_unsupported_note_seconds"], 6),
            "key_missed_attacks_delta": after["missed_attacks"] - before["missed_attacks"],
            "any_row_missing_seconds_delta": round(after_any["missing_note_seconds"] - before_any["missing_note_seconds"], 6),
            "non_keyboard_changed_frames": result["non_keyboard_changed_frames"],
            "keyboard_cells_added": result["keyboard_cells_added"],
            "keyboard_cells_lost": result["keyboard_cells_lost"],
            "cpu_p99_ms_before_after": [result["baseline_latency"]["cpu_p99_ms"], result["candidate_latency"]["cpu_p99_ms"]],
        }

print(json.dumps({
    "plan_sha256": report["plan_sha256"],
    "eligible_candidates": report["eligible_candidates"],
    "decision": report["decision"],
    "candidates": summary,
}, indent=2))
