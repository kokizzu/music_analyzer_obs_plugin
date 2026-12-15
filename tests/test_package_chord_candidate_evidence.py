import csv
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from package_chord_candidate_evidence import build_manifest


INPUT_FIELDS = (
    'recording', 'sequence', 'start_sample', 'sample_rate', 'audio_frame_count',
    'duration_seconds', 'hop_seconds', 'analysis_window_seconds', 'input_mode',
    'audio_path', 'midi_path',
)
TRACE_FIELDS = (
    'recording', 'sequence', 'frame', 'time_seconds', 'center_sample', 'expected_chords',
    'keyboard_chord', 'keyboard_confidence', 'keyboard_raw_chord', 'keyboard_raw_confidence',
    'strict_template_evidence', 'recovered_template_evidence', 'keyboard_smoothed_chord',
    'keyboard_smoothed_confidence', 'smoothed_template_evidence', 'keyboard_chord_reason',
    'keyboard_raw_chord_reason', 'keyboard_smoothed_chord_reason', 'keyboard_analysis_midis',
    'keyboard_analysis_levels', 'keyboard_smoothed_midis', 'keyboard_smoothed_levels', 'chord_hit',
)


class ChordCandidateEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.audio = self.root / 'audio.wav'
        self.midi = self.root / 'notes.mid'
        self.binary = self.root / 'analyzer_maestro'
        self.inputs = self.root / 'inputs.tsv'
        self.trace = self.root / 'trace.tsv'
        self.audio.write_bytes(b'fake wav bytes')
        self.midi.write_bytes(b'fake midi bytes')
        self.binary.write_bytes(b'fake analyzer executable')
        self._write_tsv(self.inputs, INPUT_FIELDS, [
            dict(recording='rec-1', sequence='rec-1@0', start_sample='0', sample_rate='48000',
                 audio_frame_count='9600', duration_seconds='0.2', hop_seconds='0.05',
                 analysis_window_seconds='0.1', input_mode='IsolatedKeyboard',
                 audio_path=str(self.audio), midi_path=str(self.midi)),
        ])
        self._write_tsv(self.trace, TRACE_FIELDS, [
            dict(recording='rec-1', sequence='rec-1@0', frame='0', time_seconds='0.000',
                 center_sample='0', expected_chords='C', keyboard_chord='C',
                 keyboard_confidence='0.75', keyboard_raw_chord='C', keyboard_raw_confidence='0.7',
                 strict_template_evidence='best=C:1.0;alternative=Am7:0.8',
                 recovered_template_evidence='best=C:1.0;alternative=Am7:0.8',
                 keyboard_smoothed_chord='C', keyboard_smoothed_confidence='0.75',
                 smoothed_template_evidence='best=C:1.0;alternative=Am7:0.8',
                 keyboard_chord_reason='selected', keyboard_raw_chord_reason='selected',
                 keyboard_smoothed_chord_reason='selected', keyboard_analysis_midis='60,64,67',
                 keyboard_analysis_levels='0.5,0.6,0.7', keyboard_smoothed_midis='60,64,67',
                 keyboard_smoothed_levels='0.5,0.6,0.7', chord_hit='1'),
            dict(recording='rec-1', sequence='rec-1@0', frame='1', time_seconds='0.050',
                 center_sample='2400', expected_chords='C', keyboard_chord='C',
                 keyboard_confidence='0.76', keyboard_raw_chord='C', keyboard_raw_confidence='0.72',
                 strict_template_evidence='best=C:1.1;alternative=Am7:0.8',
                 recovered_template_evidence='best=C:1.1;alternative=Am7:0.8',
                 keyboard_smoothed_chord='C', keyboard_smoothed_confidence='0.76',
                 smoothed_template_evidence='best=C:1.1;alternative=Am7:0.8',
                 keyboard_chord_reason='selected', keyboard_raw_chord_reason='selected',
                 keyboard_smoothed_chord_reason='selected', keyboard_analysis_midis='60,64,67',
                 keyboard_analysis_levels='0.5,0.6,0.7', keyboard_smoothed_midis='60,64,67',
                 keyboard_smoothed_levels='0.5,0.6,0.7', chord_hit='1'),
        ])

    def tearDown(self):
        self.temporary.cleanup()

    @staticmethod
    def _write_tsv(path, fields, rows):
        with path.open('w', encoding='utf-8', newline='') as output:
            writer = csv.DictWriter(output, fieldnames=fields, delimiter='\t')
            writer.writeheader()
            writer.writerows(rows)

    def test_records_hashes_settings_and_exact_sequence_inputs(self):
        result = build_manifest(self.inputs, self.trace, self.binary, 'MAPS',
                                'measure-maps-piano-chord-progression-cached', Path('/tmp'))
        self.assertEqual(result['corpus'], 'MAPS')
        self.assertEqual(result['sequence_count'], 1)
        self.assertEqual(result['sequences'][0]['sequence'], 'rec-1@0')
        self.assertEqual(result['sequences'][0]['start_sample'], 0)
        self.assertEqual(result['sequences'][0]['trace_rows'], 2)
        self.assertEqual(result['sequences'][0]['matched_frames'], 2)
        self.assertEqual(result['sequences'][0]['first_center_sample'], 0)
        self.assertEqual(result['sequences'][0]['last_center_sample'], 2400)
        self.assertEqual(len(result['sequences'][0]['audio_sha256']), 64)
        self.assertEqual(len(result['analyzer_binary']['sha256']), 64)
        self.assertIn('strict_template_evidence', result['trace_fields'])
        self.assertIn('MAPS_PIANO_SAMPLE_DIR=/tmp', result['replay']['command'])
        self.assertIn('PIANO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES=1', result['replay']['command'])

    def test_rejects_trace_sequence_that_does_not_match_replay_input(self):
        self._write_tsv(self.trace, TRACE_FIELDS, [
            dict(recording='different-recording', sequence='different-recording@0', frame='0',
                 time_seconds='0.000', center_sample='0', expected_chords='C', keyboard_chord='C',
                 keyboard_confidence='0.75', keyboard_raw_chord='C', keyboard_raw_confidence='0.7',
                 strict_template_evidence='best=C:1.0', recovered_template_evidence='best=C:1.0',
                 keyboard_smoothed_chord='C', keyboard_smoothed_confidence='0.75',
                 smoothed_template_evidence='best=C:1.0', keyboard_chord_reason='selected',
                 keyboard_raw_chord_reason='selected', keyboard_smoothed_chord_reason='selected',
                 keyboard_analysis_midis='60,64,67', keyboard_analysis_levels='0.5,0.6,0.7',
                 keyboard_smoothed_midis='60,64,67', keyboard_smoothed_levels='0.5,0.6,0.7', chord_hit='1'),
        ])
        with self.assertRaisesRegex(ValueError, 'sequence'):
            build_manifest(self.inputs, self.trace, self.binary, 'MAPS', 'replay')

    def test_rejects_trace_with_wrong_sample_timing(self):
        with self.trace.open(encoding='utf-8', newline='') as source:
            rows = list(csv.DictReader(source, delimiter='\t'))
        rows[1]['center_sample'] = '2402'
        self._write_tsv(self.trace, TRACE_FIELDS, rows)
        with self.assertRaisesRegex(ValueError, 'center sample'):
            build_manifest(self.inputs, self.trace, self.binary, 'MAPS', 'replay')


if __name__ == '__main__':
    unittest.main()
