#!/usr/bin/env python3
"""Verify and publish the test-only temporal piano routing study."""
import argparse
import csv
import hashlib
import io
import json
import math
import subprocess

from detection_validation_store import Store
from publish_next_detection import git, identity
from routing_duration_baseline import ROOT, digest


PATHS = [
    'make/temporal_piano_routing.mk',
    'docs/temporal_piano_routing.md',
    'scripts/checkpoint_temporal_piano_routing.py',
    'scripts/pedal_note_duration_score.py',
    'scripts/temporal_piano_routing.py',
    'tests/native_piano_route_cells.cpp',
    'tests/native_piano_route_cells.hpp',
    'tests/native_temporal_piano_pair.cpp',
    'tests/temporal_piano_routing.cpp',
    'tests/temporal_piano_routing.hpp',
    'tests/test_pedal_note_duration_score.py',
    'scripts/review_temporal_piano_routing.py',
]
STAGED_PATHS = PATHS + ['Makefile']


def evidence(store, name):
    row = store.connection.execute('select payload from evidence where id=?', (name,)).fetchone()
    assert row, name + ' is missing'
    return json.loads(store.get(row[0]))


def verify_makefile_scope():
    original = git('show', 'HEAD:Makefile')
    current = (ROOT / 'Makefile').read_text()
    include = 'include make/temporal_piano_routing.mk'
    anchor = 'include make/sections/rules-11.mk\n'
    for source_name, source in (('HEAD', original), ('worktree', current)):
        assert source.count(include) == 1, f'{source_name} must contain exactly one temporal study include'
        assert source.count(anchor) == 1, f'{source_name} must contain the rules-11 anchor exactly once'
        lines = source.splitlines()
        index = lines.index('include make/sections/rules-11.mk')
        assert lines[index + 1] == include, f'Keep the include directly after the rules-11 section in {source_name}'


def expected_makefile_content():
    original = git('show', 'HEAD:Makefile')
    anchor = 'include make/sections/rules-11.mk\n'
    include = 'include make/temporal_piano_routing.mk\n'
    if include.strip() in original.splitlines():
        assert original.count(include.strip()) == 1
        return original
    assert original.count(anchor) == 1 and include.strip() not in original.splitlines()
    return original.replace(anchor, anchor + include, 1)


def stage_makefile_include():
    content = expected_makefile_content()
    blob = git('hash-object', '-w', '--stdin', data=content).strip()
    git('update-index', '--add', '--cacheinfo', '100644,' + blob + ',Makefile')
    assert not any(path.startswith('src/') for path in PATHS)


def verify_evidence():
    with Store() as store:
        screen = evidence(store, 'temporal-piano-routing-screen')
        native_plan = evidence(store, 'temporal-piano-native-plan')
        native = evidence(store, 'temporal-piano-native')
        rows4 = evidence(store, 'temporal-piano-native-rows4')
        qualification = evidence(store, 'temporal-piano-routing-qualification-plan')
        heldout = evidence(store, 'temporal-piano-routing-heldout')
        pedal = evidence(store, 'temporal-piano-routing-pedal-duration')
        correction = evidence(store, 'temporal-piano-routing-qualification-provenance-correction')
        cells = evidence(store, 'temporal-piano-native-cells')

        for plan in (screen, native_plan, rows4['plan']):
            assert all(digest(ROOT / path) == value for path, value in plan['inputs'].items())
        qualification_script = qualification['inputs']['scripts/temporal_piano_routing.py']
        current_script = digest(ROOT / 'scripts/temporal_piano_routing.py')
        assert qualification_script != current_script
        assert all(digest(ROOT / path) == value for path, value in qualification['inputs'].items()
            if path != 'scripts/temporal_piano_routing.py')
        assert correction['qualification_plan_sha256'] == qualification['plan_sha256']
        manifest = ROOT / correction['manifest']
        assert digest(manifest) == correction['manifest_sha256']
        for sample in correction['recordings']:
            assert digest(ROOT / sample['audio']) == sample['audio_sha256']
            assert digest(ROOT / sample['midi']) == sample['midi_sha256']
            assert sample['canonical_composer'] == 'MAPS' and sample['split'] == 'test'

        assert cells['passed'] and native['passed']
        assert native['decision'] == 'requires_calibration_new_heldout_controls_live_worker_and_latency'
        assert not rows4['passed'] and rows4['decision'] == 'cancel_native_candidate'
        assert digest(ROOT / native['binary']) == native['binary_sha256']
        assert digest(ROOT / rows4['binary']) == rows4['binary_sha256']
        assert qualification['native_binary_sha256'] == native['binary_sha256']
        assert not heldout['passed'] and heldout['decision'] == 'cancel_native_candidate'
        assert heldout['plan_sha256'] == qualification['plan_sha256']
        assert pedal['parent_plan_sha256'] == heldout['plan_sha256']

        for name in ('training-1', 'training-2', 'training-3'):
            sample = next(item for item in json.loads((ROOT / 'build/routing_duration_baseline/f3c7f7a446eed267/report.json').read_text())['selection'] if item['id'] == name)
            entry = evidence(store, 'temporal-piano-routing-' + name)
            baseline = list(csv.DictReader(io.StringIO(store.get(entry['files']['primary']).decode()), delimiter='\t'))
            output = list(csv.DictReader(io.StringIO(store.get(native['recordings'][name]['output']).decode()), delimiter='\t'))
            assert len(baseline) == len(output) == 1200
            notes_path = ROOT / sample['midi']
            assert digest(notes_path) == sample['midi_sha256']
            from midi_sustain_reference import read_intervals
            from routing_duration_score import score
            notes = read_intervals(notes_path.read_bytes())
            rate = 44100
            before = score(baseline, notes, rate)
            after_rows = [dict(row, keys=row['after_keys'], guitar=row['after_guitar'], voice=row['after_voice']) for row in output]
            after = score(after_rows, notes, rate)
            recovered = before['keys']['missing_note_seconds'] - after['keys']['missing_note_seconds']
            assert math.isclose(recovered, native['recordings'][name]['actual_recovered_held_seconds'], abs_tol=1e-8)
            assert native['recordings'][name]['any_row_no_correct_note_loss']

        for name in ('training-4', 'heldout-1', 'heldout-2', 'heldout-3', 'heldout-4'):
            captured = evidence(store, 'temporal-piano-routing-qualification-' + name)
            assert captured['plan_sha256'] == qualification['plan_sha256'] and captured['frame_count'] == 1200
            for payload in captured['files'].values():
                store.get(payload)

    verify_makefile_scope()
    return dict(primary_source_tree=native_plan['source_tree'], development_native_passed=native['passed'],
        calibration_heldout_decision=heldout['decision'], wider_grid_decision=rows4['decision'],
        heldout_count=len(heldout['recordings']), files_to_publish=len(PATHS),
        historical_scope_note='Qualification source hash is preserved; provenance correction confirms MAPS test split in the hashed local manifest.')


def run_tests():
    for target in ('test-temporal-piano-routing', 'test-native-piano-route-cells', 'test-pedal-note-duration-score'):
        subprocess.run(['make', target], cwd=ROOT, check=True)


def inspect():
    branch, remote, primary, tip = identity()
    status = git('status', '--short').splitlines()
    focused = [line for line in status if any(path in line for path in PATHS)]
    staged = git('diff', '--cached', '--name-only').splitlines()
    print(json.dumps(dict(branch=branch, remote=remote, primary=primary, remote_tip=tip,
        head=git('rev-parse', 'HEAD').strip(), focused_worktree=focused, staged=staged), indent=2), flush=True)
    for path in ('Makefile', 'make/pitch_continuity_controls.mk', 'make/pitch_heldout.mk',
        'make/routing_duration.mk', 'make/sections/rules-20.mk'):
        try:
            head = git('show', 'HEAD:' + path).splitlines()[:8]
        except subprocess.CalledProcessError:
            head = ['<not tracked at HEAD>']
        current = (ROOT / path).read_text().splitlines()[:8]
        print(json.dumps(dict(path=path, status=git('status', '--short', '--', path).strip(),
            head_prefix=head, worktree_prefix=current)), flush=True)
    if staged:
        print(git('diff', '--cached', '--stat'), flush=True)


def stage():
    if 'include make/temporal_piano_routing.mk' in git('show', 'HEAD:Makefile'):
        raise RuntimeError('The initial study is already committed; use the duration checkpoint for follow-up evidence')
    run_tests()
    summary = verify_evidence()
    branch, remote, primary, tip = identity()
    head = git('rev-parse', 'HEAD').strip()
    assert head == tip, 'Primary branch changed; inspect before publishing'
    staged = set(git('diff', '--cached', '--name-only').splitlines())
    assert staged <= set(STAGED_PATHS), 'Preserve unrelated staged work'
    if 'Makefile' in staged:
        assert git('show', ':Makefile') == expected_makefile_content(), 'Preserve unrelated staged Makefile work'
    else:
        stage_makefile_include()
    try:
        git('add', '--', *PATHS)
    except subprocess.CalledProcessError as error:
        print(json.dumps({
            'stage_error': str(error),
            'stdout': error.stdout,
            'stderr': error.stderr,
        }, indent=2))
        raise
    git('diff', '--cached', '--check')
    names = git('diff', '--cached', '--name-only').splitlines()
    assert set(names) == set(STAGED_PATHS), 'Unexpected staged path selection'
    patch = git('diff', '--cached')
    with Store() as store:
        with store.connection:
            patch_hash = store.put(patch.encode())
        store.evidence('temporal-piano-routing-publication-review', 'diff', dict(
            head=head, branch=branch, remote=remote, primary=primary, remote_tip=tip,
            paths=names, patch_payload=patch_hash, summary=summary))
    print(json.dumps(dict(paths=names, summary=summary), indent=2), flush=True)
    print(git('diff', '--cached', '--stat'), flush=True)


def publish():
    branch, remote, primary, tip = identity()
    head = git('rev-parse', 'HEAD').strip()
    assert branch == primary.removeprefix('refs/heads/')
    subject = 'Record test-only piano routing and pedal duration study'
    if head == tip:
        committed_subject = git('show', '-s', '--format=%s', head).strip()
        committed_paths = set(git('diff-tree', '--no-commit-id', '--name-only', '-r', head).splitlines())
        if committed_subject == subject and committed_paths == set(STAGED_PATHS):
            print('Reviewed temporal routing study is already on the verified primary tip', flush=True)
            return
        stage()
        print(git('commit', '-m', subject), flush=True)
        head = git('rev-parse', 'HEAD').strip()
    else:
        assert git('rev-parse', head + '^').strip() == tip, 'Local commit is not directly based on the current primary remote tip'
        assert git('show', '-s', '--format=%s', head).strip() == subject
        names = git('diff-tree', '--no-commit-id', '--name-only', '-r', head).splitlines()
        assert set(names) == set(STAGED_PATHS), 'Committed scope differs from the reviewed temporal routing files'
    print(git('push', remote, 'HEAD:' + primary), flush=True)
    assert identity()[3] == git('rev-parse', 'HEAD').strip()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('mode', choices=('verify', 'inspect', 'stage', 'publish'))
    mode = parser.parse_args().mode
    if mode == 'inspect':
        inspect()
    elif mode == 'verify':
        run_tests()
        print(json.dumps(verify_evidence(), indent=2), flush=True)
    elif mode == 'stage':
        stage()
    else:
        publish()


if __name__ == '__main__':
    main()
