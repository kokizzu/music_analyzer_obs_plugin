import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from audit_guitarset_attack_row_promotion import promote_all_other_rows_to_guitar, promote_row_to_guitar


class GuitarSetAttackRowPromotionTests(unittest.TestCase):
    def test_promotes_one_row_without_mutating_capture_and_deduplicates_pitches(self):
        frames = [
            {'end_sample': '2400', 'keys': '64,60', 'guitar': '60', 'voice': '',
             'bass': '36', 'other': '', 'ambiguous': ''},
            {'end_sample': '4800', 'keys': '65', 'guitar': '60,64', 'voice': '',
             'bass': '', 'other': '40', 'ambiguous': ''},
        ]
        promoted = promote_row_to_guitar(frames, 'keys')

        self.assertEqual([frame['guitar'] for frame in promoted], ['60,64', '60,64,65'])
        self.assertEqual([frame['keys'] for frame in promoted], ['64,60', '65'])
        self.assertEqual([frame['guitar'] for frame in frames], ['60', '60,64'])

    def test_rejects_guitar_and_unknown_source_rows(self):
        with self.assertRaises(ValueError):
            promote_row_to_guitar([], 'guitar')
        with self.assertRaises(ValueError):
            promote_row_to_guitar([], 'any_row')

    def test_promotes_the_union_of_every_non_guitar_row(self):
        frames = [
            {'end_sample': '2400', 'keys': '64', 'guitar': '60', 'voice': '67',
             'bass': '36', 'other': '50', 'ambiguous': '61'},
        ]

        promoted = promote_all_other_rows_to_guitar(frames)

        self.assertEqual(promoted[0]['guitar'], '36,50,60,61,64,67')
        self.assertEqual(frames[0]['guitar'], '60')


if __name__ == '__main__':
    unittest.main()
