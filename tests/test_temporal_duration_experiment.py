import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from temporal_duration_experiment import fresh_other_test_row, patch_keyboard_smoother, source_family, _latency_passes


base = dict(canonical_composer='MAPS', split='test', audio_filename='maps/other/piece.wav')
assert fresh_other_test_row(base, 'audio-a', 'midi-a', set(), set(), set(), set())
assert not fresh_other_test_row(dict(base, split='train'), 'audio-a', 'midi-a', set(), set(), set(), set())
assert not fresh_other_test_row(dict(base, audio_filename='maps/piano/piece.wav'), 'audio-a', 'midi-a', set(), set(), set(), set())
assert not fresh_other_test_row(base, 'audio-a', 'midi-a', {'audio-a'}, set(), set(), set())
assert not fresh_other_test_row(base, 'audio-a', 'midi-a', set(), {'midi-a'}, set(), set())
assert not fresh_other_test_row(base, 'audio-a', 'midi-a', set(), set(), {'audio-a'}, set())
assert not fresh_other_test_row(base, 'audio-a', 'midi-a', set(), set(), set(), {'midi-a'})
first = 'maps/other/0001_other_MIDI-Unprocessed_ORIG_MID--AUDIO_01.wav'
same_family = 'maps/other/0002_other_MIDI-Unprocessed_ORIG_MID--AUDIO_02.wav'
assert source_family(first) == source_family(same_family)
assert not fresh_other_test_row(dict(base, audio_filename=same_family), 'audio-b', 'midi-b', set(), set(), set(), set(), {source_family(first)}, set())
assert source_family('maps/piano/0007_piano_MIDI-Unprocessed_ORIG_MID--AUDIO_04.wav') == source_family(first)
assert _latency_passes({'cpu_p99_ms': 21.05}, {'cpu_p99_ms': 20.0})
assert not _latency_passes({'cpu_p99_ms': 21.2}, {'cpu_p99_ms': 20.0})

source = '''
smooth_note_grid_envelope(snapshot.keyboard_notes, snapshot.keyboard,
    interval_seconds, keyboard_new_notes, kNoteAttackConfirmFrames,
    kNoteEnvelopeReleaseSeconds, kNoteEnvelopeVisibleFloor);
smooth_note_grid_envelope(snapshot.guitar_notes, snapshot.guitar,
    interval_seconds, guitar_new_notes, kNoteAttackConfirmFrames,
    kNoteEnvelopeReleaseSeconds, kNoteEnvelopeVisibleFloor);
'''
changed = patch_keyboard_smoother(source, 0.85, 1)
assert 'keyboard_new_notes, 1,' in changed
assert '0.85f, kNoteEnvelopeVisibleFloor' in changed
assert 'guitar_new_notes, kNoteAttackConfirmFrames,' in changed
assert changed.count('kNoteEnvelopeReleaseSeconds') == 1

try:
    patch_keyboard_smoother(source.replace('snapshot.keyboard_notes', 'snapshot.other_notes'), 0.85, 1)
except ValueError:
    pass
else:
    raise AssertionError('A missing Keyboard call must fail closed')

print('Keyboard duration candidate scoping passed')
