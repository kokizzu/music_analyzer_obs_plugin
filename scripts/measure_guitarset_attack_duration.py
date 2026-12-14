#!/usr/bin/env python3
"""Measure guitar-row attacks and note-off duration on held-out GuitarSet audio."""
import array
import argparse
import csv
import hashlib
import json
import math
from collections import defaultdict
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

from routing_duration_baseline import ROOT, atomic_json, digest, primary_build
from routing_duration_score import score


CAPTURE_SECONDS = 10
RELEASE_GRACE_SECONDS = 0.3
ATTACK_TOLERANCE_SECONDS = 0.15
PERFORMERS = (('00', 'training'), ('01', 'training'), ('02', 'calibration'), ('05', 'heldout'))


def parse_notes(jams):
    """Convert GuitarSet note_midi annotations to pedal-free note intervals."""
    notes = []
    strings = defaultdict(int)
    annotations = jams.get('annotations')
    if not isinstance(annotations, list):
        raise ValueError('GuitarSet JAMS annotations must be a list')
    for annotation in annotations:
        if annotation.get('namespace') != 'note_midi':
            continue
        source = str(annotation.get('annotation_metadata', {}).get('data_source', 'unknown'))
        events = annotation.get('data')
        if not isinstance(events, list):
            raise ValueError('GuitarSet note_midi data must be a list')
        for event in events:
            start = float(event['time'])
            duration = float(event['duration'])
            pitch = float(event['value'])
            midi = int(round(pitch))
            if not all(math.isfinite(value) for value in (start, duration, pitch)):
                raise ValueError('GuitarSet note event contains a non-finite value')
            if start < 0 or duration <= 0 or not 0 <= midi <= 127:
                raise ValueError('GuitarSet note event has an invalid interval or MIDI pitch')
            notes.append(dict(channel=0, midi=midi, start=start,
                              key_end=start + duration, end=start + duration))
            strings[source] += 1
    if not notes:
        raise ValueError('GuitarSet JAMS has no note_midi events')
    return notes, dict(sorted(strings.items()))


def selection():
    selected = []
    base = ROOT / 'build/guitarset'
    for performer, cohort in PERFORMERS:
        audio_files = sorted(base.glob(performer + '_*_comp_mic.wav'),
                             key=lambda path: hashlib.sha256(path.name.encode()).hexdigest())[:4]
        if len(audio_files) != 4:
            raise RuntimeError('Need four prepared comp_mic excerpts for performer ' + performer)
        for audio in audio_files:
            annotation = audio.with_name(audio.stem.removesuffix('_mic') + '.jams')
            if not annotation.is_file():
                raise RuntimeError('Missing GuitarSet note annotation for ' + audio.name)
            selected.append(dict(id=audio.stem, performer=performer, cohort=cohort,
                                 audio=str(audio.relative_to(ROOT)), annotation=str(annotation.relative_to(ROOT)),
                                 audio_sha256=digest(audio), annotation_sha256=digest(annotation)))
    if len({sample['audio_sha256'] for sample in selected}) != len(selected):
        raise RuntimeError('GuitarSet selection contains duplicate audio')
    return selected


def write_mono_prefix(audio_path, output_path):
    with wave.open(str(audio_path), 'rb') as audio:
        if audio.getsampwidth() != 2 or audio.getcomptype() != 'NONE':
            raise ValueError('GuitarSet capture requires uncompressed PCM16 WAV')
        rate, channels = audio.getframerate(), audio.getnchannels()
        if not 8000 <= rate <= 192000 or channels < 1:
            raise ValueError('GuitarSet audio has unsupported sample geometry')
        frames = audio.readframes(rate * CAPTURE_SECONDS)
    values = array.array('h', frames)
    if sys.byteorder != 'little':
        values.byteswap()
    if len(values) % channels:
        raise ValueError('GuitarSet WAV ended on a partial PCM frame')
    mono = array.array('f', (sum(values[i:i + channels]) / (32768 * channels)
                             for i in range(0, len(values), channels)))
    if len(mono) < rate * CAPTURE_SECONDS:
        raise ValueError('GuitarSet excerpt is shorter than the requested ten seconds')
    if sys.byteorder != 'little':
        mono.byteswap()
    output_path.write_bytes(mono.tobytes())
    return rate


def read_frames(path):
    with path.open(newline='') as stream:
        rows = list(csv.DictReader(stream, delimiter='\t'))
    required = {'end_sample', 'guitar', 'keys', 'voice', 'bass', 'other', 'ambiguous'}
    if not rows or not required.issubset(rows[0]):
        raise ValueError('Primary replay did not emit the complete duration row schema')
    return rows


def summarize(records):
    groups = defaultdict(list)
    for record in records:
        groups[record['cohort']].append(record)
    result = {}
    fields = ('held_note_seconds', 'missing_note_seconds', 'early_release_seconds',
              'internal_dropout_seconds', 'matched_attacks', 'missed_attacks',
              'unmatched_predicted_attacks', 'annotation_unsupported_note_seconds')
    for cohort, entries in sorted(groups.items()):
        metrics = [entry['score']['guitar'] for entry in entries]
        sums = {field: sum(row[field] for row in metrics) for field in fields}
        attack_total = sums['matched_attacks'] + sums['missed_attacks']
        held = sums['held_note_seconds']
        sums.update(recordings=len(entries), annotated_notes=sum(entry['annotated_notes'] for entry in entries),
                    attack_recall_percent=(100 * sums['matched_attacks'] / attack_total if attack_total else 0.0),
                    early_release_percent=(100 * sums['early_release_seconds'] / held if held else 0.0))
        result[cohort] = sums
    return result


def current_report():
    current_path = ROOT / 'build/guitarset_attack_duration/current.json'
    current = json.loads(current_path.read_text())
    report_path = ROOT / current['report']
    try:
        report_path.relative_to(ROOT / 'build/guitarset_attack_duration')
    except ValueError as error:
        raise RuntimeError('Current GuitarSet report is outside its task output directory') from error
    if digest(report_path) != current['sha256']:
        raise RuntimeError('Current GuitarSet report hash mismatch')
    report = json.loads(report_path.read_text())
    if not report.get('complete'):
        raise RuntimeError('Cannot clean incomplete GuitarSet measurement')
    return report_path, report


def cleanup_plan():
    report_path, report = current_report()
    files = []
    for sample_id, record in sorted(report['recordings'].items()):
        path = report_path.parent / (sample_id + '.f32')
        if not path.exists():
            continue
        checksum = digest(path)
        if checksum != record['pcm_prefix_sha256']:
            raise RuntimeError('Refusing to plan cleanup for changed input: ' + str(path))
        files.append(dict(path=str(path.relative_to(ROOT)), sha256=checksum, size_bytes=path.stat().st_size))
    plan_path = report_path.parent / 'cleanup-plan.json'
    plan = dict(report=str(report_path.relative_to(ROOT)), report_sha256=digest(report_path), files=files)
    atomic_json(plan_path, plan)
    print('GuitarSet cleanup plan:', plan_path.relative_to(ROOT))
    for item in files:
        print(item['path'], item['size_bytes'], item['sha256'])
    print('files', len(files), 'bytes', sum(item['size_bytes'] for item in files))


def cleanup_apply():
    report_path, report = current_report()
    plan_path = report_path.parent / 'cleanup-plan.json'
    plan = json.loads(plan_path.read_text())
    if plan['report'] != str(report_path.relative_to(ROOT)) or plan['report_sha256'] != digest(report_path):
        raise RuntimeError('Cleanup plan is stale or belongs to a different report')
    allowed = {str((report_path.parent / (name + '.f32')).relative_to(ROOT))
               for name in report['recordings']}
    removals = []
    for item in plan['files']:
        if item['path'] not in allowed or not item['path'].endswith('.f32'):
            raise RuntimeError('Cleanup plan contains an unowned path: ' + item['path'])
        path = ROOT / item['path']
        if not path.exists():
            continue
        if not path.is_file() or path.stat().st_size != item['size_bytes'] or digest(path) != item['sha256']:
            raise RuntimeError('Cleanup input no longer matches preview: ' + item['path'])
        removals.append(path)
    for path in removals:
        path.unlink()
    if any((ROOT / item['path']).exists() for item in plan['files']):
        raise RuntimeError('GuitarSet cleanup did not remove the reviewed input selection')
    print('Removed or already absent', len(plan['files']), 'reviewed PCM intermediates')


def cleanup_verify():
    report_path, report = current_report()
    plan = json.loads((report_path.parent / 'cleanup-plan.json').read_text())
    if plan['report_sha256'] != digest(report_path):
        raise RuntimeError('Cleanup plan report hash mismatch')
    remaining = [item['path'] for item in plan['files'] if (ROOT / item['path']).exists()]
    if remaining:
        raise RuntimeError('GuitarSet cleanup artifacts remain: ' + ', '.join(remaining))
    print('Verified removal of', len(plan['files']), 'reviewed PCM intermediates')


def main():
    parser = argparse.ArgumentParser()
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument('--cleanup-plan', action='store_true')
    actions.add_argument('--cleanup-apply', action='store_true')
    actions.add_argument('--cleanup-verify', action='store_true')
    args = parser.parse_args()
    if args.cleanup_plan:
        cleanup_plan()
        return
    if args.cleanup_apply:
        cleanup_apply()
        return
    if args.cleanup_verify:
        cleanup_verify()
        return

    directory, build = primary_build()
    samples = selection()
    inputs = dict(primary_build_sha256=digest(directory / 'build.json'),
                  replay_sha256=build['binary_sha256'],
                  selection=samples,
                  scripts={name: digest(ROOT / name) for name in
                           ('scripts/measure_guitarset_attack_duration.py',
                            'scripts/routing_duration_score.py',
                            'scripts/routing_duration_baseline.py')},
                  capture_seconds=CAPTURE_SECONDS,
                  release_grace_seconds=RELEASE_GRACE_SECONDS,
                  attack_tolerance_seconds=ATTACK_TOLERANCE_SECONDS,
                  scope='Original GuitarSet comp_mic PCM; 10-second prefixes; full-mix primary analyzer; Guitar row scored against per-string note_midi annotations; annotation offsets are not acoustic-decay ground truth')
    key = hashlib.sha256(json.dumps(inputs, sort_keys=True).encode()).hexdigest()[:16]
    output = ROOT / 'build/guitarset_attack_duration' / key
    output.mkdir(parents=True, exist_ok=True)
    report_path = output / 'report.json'
    report = json.loads(report_path.read_text()) if report_path.exists() else dict(inputs=inputs, recordings={}, complete=False)
    if report['inputs'] != inputs:
        raise RuntimeError('GuitarSet attack/duration checkpoint input mismatch')
    atomic_json(report_path, report)

    for sample in samples:
        audio_path, annotation_path = ROOT / sample['audio'], ROOT / sample['annotation']
        raw_path, frames_path = output / (sample['id'] + '.f32'), output / (sample['id'] + '.tsv')
        notes, string_counts = parse_notes(json.loads(annotation_path.read_text()))
        previous = report['recordings'].get(sample['id'])
        if previous:
            if (raw_path.exists() and digest(raw_path) != previous['pcm_prefix_sha256']) or \
                    digest(frames_path) != previous['frames_sha256']:
                raise RuntimeError('GuitarSet checkpoint artifact changed: ' + sample['id'])
        else:
            with tempfile.TemporaryDirectory(prefix='guitarset-attack-duration-') as temporary:
                raw_path = Path(temporary) / (sample['id'] + '.f32')
                rate = write_mono_prefix(audio_path, raw_path)
                prefix_sha256 = digest(raw_path)
                subprocess.run([str(directory / 'replay'), str(raw_path), str(rate), str(frames_path),
                                'throughput', 'native'], check=True, timeout=900)
            rows = read_frames(frames_path)
            metrics = score(rows, notes, rate, RELEASE_GRACE_SECONDS, ATTACK_TOLERANCE_SECONDS)
            if metrics['guitar']['held_note_seconds'] <= 0:
                raise RuntimeError('No annotated Guitar duration within capture for ' + sample['id'])
            previous = dict(performer=sample['performer'], cohort=sample['cohort'], rate=rate,
                            frames=len(rows), annotated_notes=len(notes), annotated_strings=string_counts,
                            pcm_prefix_sha256=prefix_sha256,
                            frames_sha256=digest(frames_path), score=metrics)
            report['recordings'][sample['id']] = previous
            atomic_json(report_path, report)
            guitar = metrics['guitar']
            print(sample['id'], 'notes', len(notes), 'matched/missed attacks',
                  guitar['matched_attacks'], '/', guitar['missed_attacks'],
                  'early-release seconds', guitar['early_release_seconds'], flush=True)
        if digest(audio_path) != sample['audio_sha256'] or digest(annotation_path) != sample['annotation_sha256']:
            raise RuntimeError('GuitarSet source changed during measurement: ' + sample['id'])

    report['summary'] = summarize([dict(id=name, **values) for name, values in report['recordings'].items()])
    report['complete'] = len(report['recordings']) == len(samples)
    if not report['complete']:
        raise RuntimeError('GuitarSet attack/duration measurement is incomplete')
    atomic_json(report_path, report)
    atomic_json(output.parent / 'current.json',
                dict(report=str(report_path.relative_to(ROOT)), sha256=digest(report_path)))
    print(json.dumps(report['summary'], sort_keys=True), flush=True)
    print(report_path.relative_to(ROOT), flush=True)


if __name__ == '__main__':
    main()
