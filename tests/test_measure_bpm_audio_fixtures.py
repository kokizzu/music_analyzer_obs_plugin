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

    def test_fixture_discovery_labels_generic_tempo_fixture_directory(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            fixture = Path(temporary_directory) / "candombe" / "tempo-fixture"
            fixture.mkdir(parents=True)
            (fixture / "maestro-v3.0.0.csv").touch()

            discovered = MODULE.collect_fixtures([], [fixture])

        self.assertEqual(discovered, [("Candombe", fixture)])

    def test_frame_diagnostics_validate_gates_and_candidates(self):
        rows = [
            {
                "recording_id": "a.wav",
                "cadence": "live",
                "frame_index": 0,
                "offset_seconds": 0.05,
                "expected_bpm": 120.0,
                "raw_bpm": 119.0,
                "confidence": 0.3,
                "accepted": False,
                "rejection_reason": "below_display_confidence",
                "candidates": [
                    {"bpm": 120, "score": 1.2, "label_probe": True},
                    {"bpm": 121, "score": 1.0, "label_probe": False},
                ],
            },
            {
                "recording_id": "b.wav",
                "cadence": "live",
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

            frame_count, gates, candidate_bpms, dominant_candidates = MODULE.validate_frame_diagnostics(
                diagnostics, {"a.wav", "b.wav"}, "live"
            )

        self.assertEqual(frame_count, 2)
        self.assertEqual(gates["below_display_confidence"], 1)
        self.assertEqual(gates["no_display_estimate"], 1)
        self.assertEqual(candidate_bpms[121], 1)
        self.assertNotIn(120, candidate_bpms)
        self.assertEqual(dominant_candidates, {"a.wav": 121})

    def test_cadence_configuration_is_explicit(self):
        environment = {}
        MODULE.configure_cadence(environment, "offline")
        self.assertEqual(environment["MUSIC_ANALYZER_MAESTRO_BPM_LIVE_CADENCE"], "0")
        MODULE.configure_cadence(environment, "live")
        self.assertEqual(environment["MUSIC_ANALYZER_MAESTRO_BPM_LIVE_CADENCE"], "1")

    def test_runner_defaults_to_compatible_offline_cadence(self):
        parser = MODULE.argparse.ArgumentParser()
        MODULE._configure_parser(parser)
        args = parser.parse_args(["--binary", "analyzer_maestro"])
        self.assertEqual(args.cadences, ["offline"])

    def test_candidate_tempo_aliases_are_classified(self):
        self.assertEqual(MODULE.classify_candidate_tempo(120.0, 121), "same")
        self.assertEqual(MODULE.classify_candidate_tempo(120.0, 60), "half")
        self.assertEqual(MODULE.classify_candidate_tempo(120.0, 180), "three_halves")
        self.assertEqual(MODULE.classify_candidate_tempo(120.0, 99), "other")

    def test_candidate_alias_summary_counts_missing_candidates(self):
        plans = {
            "same.wav": MODULE.TempoPlan(120.0, 10.0),
            "three-halves.wav": MODULE.TempoPlan(90.0, 10.0),
            "missing.wav": MODULE.TempoPlan(100.0, 10.0),
        }
        relationships = MODULE.summarize_candidate_aliases(
            {"same.wav": 120, "three-halves.wav": 135}, plans, set(plans), 8.0
        )

        self.assertEqual(relationships["same"], 1)
        self.assertEqual(relationships["three_halves"], 1)
        self.assertEqual(relationships["no_candidate"], 1)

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
