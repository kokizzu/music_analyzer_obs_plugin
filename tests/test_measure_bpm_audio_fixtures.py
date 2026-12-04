#!/usr/bin/env python3
"""Focused checks for labeled BPM fixture selection and miss accounting."""

import importlib.util
import json
from pathlib import Path
import tempfile
import unittest


SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "measure_bpm_audio_fixtures.py"
SPEC = importlib.util.spec_from_file_location("measure_bpm_audio_fixtures", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


class MeasureBpmAudioFixturesTest(unittest.TestCase):
    def test_plan_parser_retains_labels_and_durations(self):
        plans = MODULE.parse_plan_records(
            "MAESTRO tempo plan\tid=slow.wav\texpected=72.00\tduration=10.00\n"
            "MAESTRO tempo plan\tid=fast.wav\texpected=144.00\tduration=12.00\n"
        )
        self.assertEqual(plans["slow.wav"].expected_bpm, 72.0)
        self.assertEqual(plans["slow.wav"].duration_seconds, 10.0)
        self.assertEqual(plans["fast.wav"].expected_bpm, 144.0)

    def test_selection_spans_available_tempo_bands(self):
        plans = MODULE.parse_plan_records(
            "MAESTRO tempo plan\tid=a.wav\texpected=68.00\tduration=11.00\n"
            "MAESTRO tempo plan\tid=b.wav\texpected=82.00\tduration=11.00\n"
            "MAESTRO tempo plan\tid=c.wav\texpected=104.00\tduration=11.00\n"
            "MAESTRO tempo plan\tid=d.wav\texpected=126.00\tduration=11.00\n"
            "MAESTRO tempo plan\tid=e.wav\texpected=148.00\tduration=11.00\n"
        )
        selected = MODULE.select_stratified_recording_ids(plans, 3)
        self.assertEqual([plans[item].expected_bpm for item in selected], [68.0, 104.0, 148.0])

    def test_fixture_discovery_ignores_nested_regression_corpora(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            build = Path(temporary_directory)
            fixture = build / "filobass-tempo-fixture"
            fixture.mkdir()
            (fixture / "maestro-v3.0.0.csv").touch()
            regression_fixture = build / "bpm_missing_regressions" / "fixtures" / "Ballroom"
            regression_fixture.mkdir(parents=True)
            (regression_fixture / "maestro-v3.0.0.csv").touch()

            discovered = MODULE.collect_fixtures([], [build])
            directly_discovered = MODULE.collect_fixtures([], [fixture])

        self.assertEqual(discovered, [("FiloBass", fixture)])
        self.assertEqual(directly_discovered, [("FiloBass", fixture)])

    def test_frame_diagnostics_validate_gates_and_candidates(self):
        rows = [
            {
                "recording_id": "a.wav",
                "frame_index": 0,
                "offset_seconds": 0.05,
                "expected_bpm": 120.0,
                "raw_bpm": 119.0,
                "confidence": 0.3,
                "accepted": False,
                "rejection_reason": "below_display_confidence",
                "candidates": [{"bpm": 120, "score": 1.2}],
            },
            {
                "recording_id": "b.wav",
                "frame_index": 0,
                "offset_seconds": 0.05,
                "expected_bpm": 90.0,
                "raw_bpm": 0.0,
                "confidence": 0.0,
                "accepted": False,
                "rejection_reason": "no_display_estimate",
                "candidates": [],
            },
        ]
        with tempfile.TemporaryDirectory() as temporary_directory:
            diagnostics = Path(temporary_directory) / "frames.jsonl"
            diagnostics.write_text("".join(json.dumps(row) + "\n" for row in rows), encoding="utf-8")

            frame_count, gates, candidate_bpms = MODULE.validate_frame_diagnostics(
                diagnostics, {"a.wav", "b.wav"}
            )

        self.assertEqual(frame_count, 2)
        self.assertEqual(gates["below_display_confidence"], 1)
        self.assertEqual(gates["no_display_estimate"], 1)
        self.assertEqual(candidate_bpms[120], 1)

    def test_no_estimate_rows_remain_in_measured_denominator(self):
        rows = MODULE.parse_diagnostic_lines(
            "MAESTRO tempo diag\tid=hit.wav\texpected=120.00\tgot=121.00\traw=121.00"
            "\tconfidence=0.800\terror=1.00\tstatus=hit\tcandidates=[]\n"
            "MAESTRO tempo diag\tid=suppressed.wav\texpected=90.00\tgot=0.00\traw=88.00"
            "\tconfidence=0.400\terror=90.00\tstatus=no-estimate\tcandidates=[]\n"
        )
        stats = MODULE.summarize_measurements(rows)
        self.assertEqual(stats.measured, 2)
        self.assertEqual(stats.hits, 1)
        self.assertEqual(stats.no_estimate, 1)
        self.assertEqual(stats.mean_estimate_error, 1.0)


if __name__ == "__main__":
    unittest.main()
