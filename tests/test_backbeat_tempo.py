#!/usr/bin/env python3
from pathlib import Path
import sys
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from evaluate_backbeat_tempo import backbeat_candidate


class Tests(unittest.TestCase):
    def test_quarter_kick_and_backbeat_snare(self):
        kick = [(i * .5, 1.) for i in range(6)]
        snare = [(.5, 1.), (1.5, 1.), (2.5, 1.)]
        self.assertEqual(backbeat_candidate(60, kick, snare), 120)

    def test_small_timing_jitter_still_supports_the_double_time_candidate(self):
        kick = [(time, 1.) for time in (0., .51, .99, 1.52, 1.98, 2.515)]
        snare = [(.505, 1.), (1.505, 1.), (2.505, 1.)]
        self.assertEqual(backbeat_candidate(60, kick, snare), 120)

    def test_native_double_time_is_not_changed(self):
        kick = [(i * .5, 1.) for i in range(6)]
        snare = [(.5, 1.), (1.5, 1.), (2.5, 1.)]
        self.assertEqual(backbeat_candidate(120, kick, snare), 120)

    def test_missing_quarter_support_keeps_native(self):
        snare = [(.5, 1.), (1.5, 1.), (2.5, 1.)]
        self.assertEqual(backbeat_candidate(60, snare, snare), 60)

    def test_misaligned_kick_pulse_rejects_the_candidate(self):
        kick = [(i * .75, 1.) for i in range(6)]
        snare = [(.5, 1.), (1.5, 1.), (2.5, 1.)]
        self.assertEqual(backbeat_candidate(60, kick, snare), 60)

    def test_irregular_and_weak_backbeat_rejected(self):
        kick = [(i * .5, 1.) for i in range(6)]
        self.assertEqual(backbeat_candidate(60, kick, [(.5, 1.), (1.2, 1.), (2.5, 1.)]), 60)
        self.assertEqual(backbeat_candidate(60, kick, [(.5, .1), (1.5, .1), (2.5, .1)]), 60)


if __name__ == "__main__":
    unittest.main()
