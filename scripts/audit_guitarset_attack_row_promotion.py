#!/usr/bin/env python3
"""Measure held-out Guitar attack gains and label-unmatched row promotions."""
import hashlib
import json
from pathlib import Path

from measure_guitarset_attack_duration import current_report, parse_notes, read_frames
from routing_duration_baseline import ROOT, atomic_json, digest
from routing_duration_score import ROWS, score


SOURCES = tuple(row for row in ROWS if row != 'guitar')
VARIANTS = SOURCES
METRICS = ('matched_attacks', 'missed_attacks', 'unmatched_predicted_attacks',
           'annotation_unsupported_note_seconds', 'missing_note_seconds',
           'held_note_seconds')


def promote_row_to_guitar(frames, source_row):
    """Return copied rows with one displayed row unioned into Guitar."""
    if source_row not in SOURCES:
        raise ValueError('Promotion source must be a non-Guitar display row')
    promoted = []
    for frame in frames:
        guitar = {int(value) for value in frame['guitar'].split(',') if value}
        source = {int(value) for value in frame[source_row].split(',') if value}
        copied = dict(frame)
        copied['guitar'] = ','.join(str(midi) for midi in sorted(guitar | source))
        promoted.append(copied)
    return promoted


def promote_all_other_rows_to_guitar(frames):
    promoted = frames
    for source_row in SOURCES:
        promoted = promote_row_to_guitar(promoted, source_row)
    return promoted


def summarize(metrics):
    totals = {field: sum(row[field] for row in metrics) for field in METRICS}
    attacks = totals['matched_attacks'] + totals['missed_attacks']
    totals['attack_recall_percent'] = 100 * totals['matched_attacks'] / attacks if attacks else 0.0
    return totals


def evaluate():
    report_path, baseline_report = current_report()
    report_digest = digest(report_path)
    baseline_inputs = baseline_report['inputs']
    selection = {item['id']: item for item in baseline_inputs['selection']}
    release_grace = baseline_inputs['release_grace_seconds']
    attack_tolerance = baseline_inputs['attack_tolerance_seconds']
    samples = []

    for sample_id, record in sorted(baseline_report['recordings'].items()):
        sample = selection.get(sample_id)
        if (sample is None or sample['cohort'] != record['cohort'] or
                sample['performer'] != record['performer']):
            raise RuntimeError('GuitarSet report sample does not match its frozen selection: ' + sample_id)
        annotation_path = ROOT / sample['annotation']
        frame_path = report_path.parent / (sample_id + '.tsv')
        if digest(annotation_path) != sample['annotation_sha256']:
            raise RuntimeError('GuitarSet annotation changed since the baseline replay: ' + sample_id)
        if digest(frame_path) != record['frames_sha256']:
            raise RuntimeError('GuitarSet frame capture changed since the baseline replay: ' + sample_id)
        notes, _ = parse_notes(json.loads(annotation_path.read_text()))
        frames = read_frames(frame_path)
        baseline = score(frames, notes, record['rate'], release_grace, attack_tolerance)
        if baseline != record['score']:
            raise RuntimeError('Re-scored baseline differs from frozen GuitarSet report: ' + sample_id)

        candidates = {}
        for variant in VARIANTS:
            candidate_frames = promote_row_to_guitar(frames, variant)
            candidate = score(candidate_frames, notes, record['rate'], release_grace, attack_tolerance)
            if candidate['any_row'] != baseline['any_row']:
                raise RuntimeError('Row promotion changed all-row union: ' + sample_id + '/' + variant)
            candidates[variant] = candidate['guitar']
        all_rows = score(promote_all_other_rows_to_guitar(frames), notes, record['rate'],
                         release_grace, attack_tolerance)
        if all_rows['guitar'] != baseline['any_row'] or all_rows['any_row'] != baseline['any_row']:
            raise RuntimeError('Promoting every row does not reproduce the scored all-row union: ' +
                               sample_id)
        samples.append(dict(id=sample_id, cohort=record['cohort'], performer=record['performer'],
                            baseline_guitar=baseline['guitar'], any_row=baseline['any_row'],
                            candidates=candidates))

    cohorts = {}
    for cohort in ('training', 'calibration', 'heldout'):
        entries = [sample for sample in samples if sample['cohort'] == cohort]
        if not entries:
            continue
        baseline_guitar = summarize([entry['baseline_guitar'] for entry in entries])
        any_row = summarize([entry['any_row'] for entry in entries])
        variants = {}
        for variant in VARIANTS:
            candidate = summarize([entry['candidates'][variant] for entry in entries])
            variants[variant] = dict(metrics=candidate,
                                     delta={field: round(candidate[field] - baseline_guitar[field], 12)
                                            for field in METRICS})
        cohorts[cohort] = dict(recordings=len(entries), guitar_baseline=baseline_guitar,
                              all_row_baseline=any_row,
                              attacks_absent_from_all_rows=any_row['missed_attacks'],
                              promotion_variants=variants)

    inputs = dict(baseline_report=str(report_path.relative_to(ROOT)),
                  baseline_report_sha256=report_digest,
                  attack_row_promotion_script_sha256=digest(Path(__file__)),
                  score_script_sha256=digest(ROOT / 'scripts/routing_duration_score.py'),
                  variants=list(VARIANTS),
                  note=('Unmatched predicted attacks and annotation-unsupported seconds are label-based '
                        'false-positive proxies, not acoustic false-positive truth.'))
    key = hashlib.sha256(json.dumps(inputs, sort_keys=True).encode()).hexdigest()[:16]
    output_dir = ROOT / 'build/guitarset_attack_row_promotion' / key
    output_dir.mkdir(parents=True, exist_ok=True)
    output_path = output_dir / 'report.json'
    result = dict(inputs=inputs, cohorts=cohorts,
                  recordings=[dict(id=entry['id'], cohort=entry['cohort'],
                                   performer=entry['performer'],
                                   guitar_baseline=entry['baseline_guitar'],
                                   all_row_baseline=entry['any_row'],
                                   promotion_variants=entry['candidates'])
                              for entry in samples])
    atomic_json(output_path, result)

    print('GuitarSet row-promotion audit:', output_path.relative_to(ROOT))
    print('cohort\tvariant\tmatched\tmissed\tunmatched_predicted\tdelta_unmatched\t'
          'unsupported_s\tdelta_unsupported_s')
    for cohort, values in cohorts.items():
        baseline = values['guitar_baseline']
        print(f"{cohort}\tbaseline_guitar\t{baseline['matched_attacks']}\t{baseline['missed_attacks']}\t"
              f"{baseline['unmatched_predicted_attacks']}\t0\t"
              f"{baseline['annotation_unsupported_note_seconds']:.3f}\t0.000")
        all_rows = values['all_row_baseline']
        all_rows_unsupported_delta = (
            all_rows['annotation_unsupported_note_seconds'] -
            baseline['annotation_unsupported_note_seconds'])
        print(f"{cohort}\tall_row_union\t{all_rows['matched_attacks']}\t{all_rows['missed_attacks']}\t"
              f"{all_rows['unmatched_predicted_attacks']}\t"
              f"{all_rows['unmatched_predicted_attacks'] - baseline['unmatched_predicted_attacks']}\t"
              f"{all_rows['annotation_unsupported_note_seconds']:.3f}\t"
              f"{all_rows_unsupported_delta:.3f}")
        for variant, data in values['promotion_variants'].items():
            metrics, delta = data['metrics'], data['delta']
            print(f"{cohort}\t{variant}\t{metrics['matched_attacks']}\t{metrics['missed_attacks']}\t"
                  f"{metrics['unmatched_predicted_attacks']}\t{delta['unmatched_predicted_attacks']}\t"
                  f"{metrics['annotation_unsupported_note_seconds']:.3f}\t"
                  f"{delta['annotation_unsupported_note_seconds']:.3f}")
        print(f"{cohort}\tattacks_absent_from_all_rows\t{values['attacks_absent_from_all_rows']}")
    return result


if __name__ == '__main__':
    evaluate()
