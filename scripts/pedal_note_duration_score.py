"""Measure MIDI sustain-pedal support separately from key-held duration."""
from collections import defaultdict
import math

from routing_duration_score import intersections, length, merge


def score(rows, notes, rate):
    if not rows or not 8000 <= rate <= 192000:
        raise ValueError('Need nonempty uniformly sampled capture and a supported rate')
    hop = int(rate * .05 + .5)
    horizon = int(rows[-1]['end_sample']) / rate
    predictions = defaultdict(list)
    for index, row in enumerate(rows, 1):
        if int(row['end_sample']) != index * hop:
            raise ValueError('Capture has a missing, duplicated or reordered hop')
        start, end = index * hop / rate, min(horizon, (index + 1) * hop / rate)
        for value in row['keys'].split(','):
            if value:
                midi = int(value)
                if not 0 <= midi <= 127:
                    raise ValueError('Invalid predicted MIDI')
                predictions[midi].append((start, end))
    predictions = {midi: merge(intervals) for midi, intervals in predictions.items()}
    expected_seconds = detected_seconds = 0.0
    pedal_notes = 0
    for note in notes:
        if note['channel'] == 9:
            continue
        start, key_end, end = note['start'], note['key_end'], note['end']
        midi = note['midi']
        if not all(math.isfinite(value) for value in (start, key_end, end)) or not 0 <= start < key_end <= end:
            raise ValueError('Invalid MIDI interval')
        if not 0 <= midi <= 127:
            raise ValueError('Invalid MIDI pitch')
        if start >= horizon or end <= key_end:
            continue
        pedal_start, pedal_end = min(key_end, horizon), min(end, horizon)
        if pedal_end <= pedal_start:
            continue
        pedal_notes += 1
        interval = [(pedal_start, pedal_end)]
        expected_seconds += pedal_end - pedal_start
        detected_seconds += length(intersections(interval, predictions.get(midi, [])))
    missing = max(0.0, expected_seconds - detected_seconds)
    return dict(pedal_note_count=pedal_notes,
                pedal_supported_expected_seconds=round(expected_seconds, 12),
                pedal_supported_detected_seconds=round(detected_seconds, 12),
                pedal_supported_missing_seconds=round(missing, 12),
                scope='Expected audible-support interval is MIDI key release through sustain-pedal release; acoustic decay is not inferred')
