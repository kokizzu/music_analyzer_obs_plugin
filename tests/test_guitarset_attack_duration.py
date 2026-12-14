import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from measure_guitarset_attack_duration import parse_notes, summarize


class GuitarSetAttackDurationTests(unittest.TestCase):
    def test_reads_per_string_note_midi_as_attack_and_release_intervals(self):
        jams = {'annotations': [
            {'namespace': 'note_midi', 'annotation_metadata': {'data_source': '2'}, 'data': [
                {'time': .25, 'duration': .2, 'value': 60.04},
                {'time': .75, 'duration': .1, 'value': 64.97},
            ]},
            {'namespace': 'note_midi', 'annotation_metadata': {'data_source': '5'}, 'data': []},
            {'namespace': 'chord', 'annotation_metadata': {}, 'data': [{'time': 0, 'duration': 1, 'value': 'C'}]},
        ]}
        notes, strings = parse_notes(jams)
        self.assertEqual(notes, [
            {'channel': 0, 'midi': 60, 'start': .25, 'key_end': .45, 'end': .45},
            {'channel': 0, 'midi': 65, 'start': .75, 'key_end': .85, 'end': .85},
        ])
        self.assertEqual(strings, {'2': 2})

    def test_rejects_invalid_note_interval(self):
        jams = {'annotations': [
            {'namespace': 'note_midi', 'annotation_metadata': {'data_source': '3'}, 'data': [
                {'time': .2, 'duration': 0, 'value': 60},
            ]},
        ]}
        with self.assertRaises(ValueError):
            parse_notes(jams)

    def test_summarizes_attack_and_early_release_by_cohort(self):
        def record(cohort, notes, held, early, matched, missed):
            return {'cohort': cohort, 'annotated_notes': notes,
                    'score': {'guitar': {'held_note_seconds': held, 'early_release_seconds': early,
                                         'missing_note_seconds': 0, 'internal_dropout_seconds': 0,
                                         'matched_attacks': matched, 'missed_attacks': missed,
                                         'unmatched_predicted_attacks': 0,
                                         'annotation_unsupported_note_seconds': 0}}}

        result = summarize([record('training', 10, 5.0, .5, 8, 2),
                            record('heldout', 4, 2.0, .2, 3, 1)])
        self.assertEqual(result['training']['annotated_notes'], 10)
        self.assertEqual(result['training']['attack_recall_percent'], 80.0)
        self.assertEqual(result['training']['early_release_percent'], 10.0)
        self.assertEqual(result['heldout']['recordings'], 1)
        self.assertEqual(result['heldout']['attack_recall_percent'], 75.0)


if __name__ == '__main__':
    unittest.main()
