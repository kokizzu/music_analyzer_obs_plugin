import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from pedal_note_duration_score import score


def frames(active):
    rate = 8000
    hop = 400
    return [dict(end_sample=index * hop, keys='60' if index in active else '')
            for index in range(1, 7)]


note = dict(channel=0, midi=60, start=0.0, key_end=0.1, end=0.25)
full = score(frames({2, 3, 4, 5}), [note], 8000)
assert full['pedal_note_count'] == 1
assert full['pedal_supported_expected_seconds'] == 0.15
assert full['pedal_supported_detected_seconds'] == 0.15
assert full['pedal_supported_missing_seconds'] == 0

gap = score(frames({2, 4, 5}), [note], 8000)
assert gap['pedal_supported_detected_seconds'] == 0.10
assert gap['pedal_supported_missing_seconds'] == 0.05

without_pedal = score(frames(set()), [dict(note, end=note['key_end'])], 8000)
assert without_pedal['pedal_note_count'] == 0
assert without_pedal['pedal_supported_expected_seconds'] == 0

pedal_after_capture = score(frames(set()), [dict(note, key_end=0.4, end=0.5)], 8000)
assert pedal_after_capture['pedal_note_count'] == 0
assert pedal_after_capture['pedal_supported_expected_seconds'] == 0

channel_10 = score(frames(set()), [dict(note, channel=9)], 8000)
assert channel_10['pedal_note_count'] == 0

try:
    missing_hop = frames({2})
    missing_hop.pop(2)
    score(missing_hop, [note], 8000)
except ValueError:
    pass
else:
    raise AssertionError('A missing capture hop must fail')

print('Pedal-supported duration scoring passed')
