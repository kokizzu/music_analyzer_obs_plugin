#!/usr/bin/env python3
"""Two-hop wrong-row corroboration; prototype stays out of production."""
import argparse
import csv
import io
import json
import math
from itertools import groupby
from pathlib import Path
import subprocess
import tarfile
import tempfile
from analyzer_diagnostic import primary_tool
from audit_keyboard_recovery import coverage
from detection_validation_store import Store
from midi_sustain_reference import read_intervals
from pitch_attack_queue import simulate_latest,available_result
from pitch_continuity_control_evidence import audio_gates
from routing_duration_baseline import ROOT,digest
from routing_duration_score import score
from publish_next_detection import git
from analyzer_source import materialize_expanded_analyzer,read_analyzer_source


def native_test(work,note_rows=3):
    _,metadata=primary_tool()
    for name in ('analyzer.hpp','joint_grace_restore.hpp'):
        (work/name).write_text(git('show','HEAD:src/'+name))
    if note_rows!=3:
        header=work/'analyzer.hpp';source=header.read_text();anchor='constexpr std::size_t kNoteRowCount = 3;'
        assert source.count(anchor)==1
        header.write_text(source.replace(anchor,f'constexpr std::size_t kNoteRowCount = {note_rows};',1))
    comparison=ROOT/'build/pitch_attack_continuity_native/e0e07f89f02d4b24/non_tempo_snapshot.hpp'
    (work/'native_route_comparison.hpp').write_text(comparison.read_text())
    binary=work/'cell-test'
    subprocess.run(['g++','-O2','-std=c++17','-I'+str(work),'-I'+str(ROOT/'tests'),
        '-I'+str(ROOT/'build/pitch_heldout_tools/06aec4200b7fb541/src'),str(ROOT/'tests/native_piano_route_cells.cpp'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
    with Store() as store:
        store.evidence('temporal-piano-native-cells','unit-validation',dict(passed=True,source_tree=metadata['inputs']['source_tree'],
            inputs={str(p.relative_to(ROOT)):digest(p) for p in (ROOT/'tests/native_piano_route_cells.cpp',ROOT/'tests/native_piano_route_cells.hpp',comparison,Path(__file__))}))
    print('Native source-cell identity, occupied-row preservation, capacity refusal and column repair passed',flush=True)


def inspect_native(work):
    primary_tool();name='training-1';binary=ROOT/'build/detection_tools/temporal-piano-route'
    with Store() as store:
        row=store.connection.execute("select payload from evidence where id='temporal-piano-native-plan'").fetchone()
        plan=json.loads(store.get(row[0]));assert all(digest(ROOT/p)==h for p,h in plan['inputs'].items() if p.endswith(('.cpp','.hpp')))
        row=store.connection.execute('select payload from evidence where id=?',('temporal-piano-routing-'+name,)).fetchone()
        data=json.loads(store.get(row[0]));evidence=store.get(data['files']['evidence']);accepted=store.get(data['files']['identity'])
    inputs=work/'evidence.tsv';inputs.write_bytes(evidence);output=work/'native.tsv'
    subprocess.run([str(binary),str(ROOT/'build/routing_duration_baseline/f3c7f7a446eed267/training-1.f32'),'44100',str(output),str(inputs)],check=True,timeout=180)
    with output.open() as stream: rows=list(csv.DictReader(stream,delimiter='\t'))
    predicted={int(end):{int(m) for m in values.split(',') if m} for end,values in (line.split('\t') for line in accepted.decode().splitlines())}
    differences=[]
    for row in rows:
        expected=pitches(row,'keys')|predicted[int(row['end_sample'])]
        if pitches(row,'after_keys')!=expected:
            differences.append(dict(end_sample=int(row['end_sample']),expected=sorted(expected),actual=sorted(pitches(row,'after_keys')),refused=int(row['refused'])))
    result=dict(binary_sha256=digest(binary),differences=differences,moved=sum(int(r['moved']) for r in rows),refused=sum(int(r['refused']) for r in rows),
        unrelated=sum(int(r['unrelated_changed']) for r in rows),survivor_changes=sum(int(r['survivor_changed']) for r in rows))
    with Store() as store:
        with store.connection: result['output']=store.put(output.read_bytes())
        store.evidence('temporal-piano-native-inspection','failure-diagnostic',result)
    print(json.dumps(result,indent=2),flush=True)


def native_replay(work,note_rows=3,evidence_id='temporal-piano-native',compile_native=True):
    read=lambda path:json.loads(path.read_text())
    primary,metadata=primary_tool()
    primary_source=read_analyzer_source(ROOT,revision='HEAD')
    with Store() as store:
        row=store.connection.execute("select payload from evidence where id='temporal-piano-routing-screen'").fetchone()
        study=json.loads(store.get(row[0]));assert study['decisions']['identity']=='requires_native_calibration_controls_and_heldout'
        assert all(digest(ROOT/p)==h for p,h in study['inputs'].items())
        observations={}
        for name in study['recordings']['identity']:
            row=store.connection.execute('select payload from evidence where id=?',('temporal-piano-routing-'+name,)).fetchone()
            entry=json.loads(store.get(row[0]));assert all(digest(ROOT/p)==h for p,h in entry['inputs'].items())
            observations[name]={key:store.get(value) for key,value in entry['files'].items()}
    assets=[ROOT/'tests'/name for name in ('native_temporal_piano_pair.cpp','native_piano_route_cells.hpp','native_piano_route_cells.cpp','temporal_piano_routing.hpp','note_grid_comparison.hpp')]
    plan=dict(source_tree=metadata['inputs']['source_tree'],note_row_count=note_rows,
        analyzer_source_sha256=primary_source.source_sha256,
        inputs={str(p.relative_to(ROOT)):digest(p) for p in assets+[Path(__file__)]},
        scope='Actual current-primary analyzer plus test-only native post-analysis projection. Frozen audio-only identity evidence; no model execution in this replay. Cell movement, summaries, capacity refusals, untouched bytes and visible survivor cells are checked. Score actual accepted native moves. Row count variants exist only in the replay copy. No live integration or production promotion.')
    plan_id=evidence_id+'-plan'
    with Store() as store: store.evidence(plan_id,'protocol',plan)
    archive=subprocess.run(['git','archive','HEAD','src'],cwd=ROOT,capture_output=True,check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(archive)) as stream:
        for entry in stream:
            assert entry.name=='src' or (entry.name.startswith('src/') and '..' not in Path(entry.name).parts)
            if entry.isfile():
                path=work/entry.name;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(stream.extractfile(entry).read())
    materialize_expanded_analyzer(work,primary_source)
    if note_rows!=3:
        header=work/'src/analyzer.hpp';source=header.read_text();anchor='constexpr std::size_t kNoteRowCount = 3;'
        assert source.count(anchor)==1
        header.write_text(source.replace(anchor,f'constexpr std::size_t kNoteRowCount = {note_rows};',1))
        plan['variant_header_sha256']=digest(header)
        plan['variant_change']=f'temporary primary source copy: kNoteRowCount 3 -> {note_rows}'
        with Store() as store: store.evidence(plan_id,'protocol',plan)
    cpp=work/'src/analyzer.cpp';source=cpp.read_text();marker='\n} // namespace mao'
    assert source.endswith(marker+'\n')
    wrapper='''
unsigned replay_piano_route(AnalysisSnapshot &snapshot,const routing::PianoRouteConsensus::Mask &admitted,unsigned &refused)
{
    bool keys=false,guitar=false,voice=false;unsigned moved=0;
    const auto visible=[](const NoteGrid &grid,int midi) {
        for(const auto &row:grid.rows) if(row[midi%12].midi==midi && joint::visible_level(row[midi%12])>0) return true;
        return false;
    };
    for(int i=0;i<88;++i) if(admitted[i]) {
        const int midi=i+21;const bool g=visible(snapshot.guitar_notes,midi),v=visible(snapshot.vocal_notes,midi);
        if(!routing::transfer_piano_pitch(snapshot.keyboard_notes,snapshot.guitar_notes,snapshot.vocal_notes,midi)) {++refused;continue;}
        keys=true;guitar|=g;voice|=v;++moved;
    }
    if(keys)write_note_grid_label(snapshot.keyboard,snapshot.keyboard_notes,-1);
    if(guitar)write_note_grid_label(snapshot.guitar,snapshot.guitar_notes,-1);
    if(voice)write_note_grid_label(snapshot.vocal,snapshot.vocal_notes,-1);
    return moved;
}
'''
    cpp.write_text('#include "native_piano_route_cells.hpp"\n#include "temporal_piano_routing.hpp"\n'+source[:-len(marker+'\n')]+wrapper+marker+'\n')
    binary=ROOT/'build/detection_tools'/('temporal-piano-route' if note_rows==3 else f'temporal-piano-route-rows{note_rows}')
    binary.parent.mkdir(exist_ok=True)
    includes=['-I'+str(work/'src'),'-I'+str(ROOT/'tests'),'-I'+str(ROOT/'third_party/beat_and_tempo_tracking'),'-I'+str(ROOT/'build/onnxruntime-linux-x64-1.29.0/include')]
    objects=[str(ROOT/p) for p,h in metadata['inputs']['objects'].items() if Path(p).name in ('BTT.o','DFT.o','Filter.o','STFT.o','Statistics.o','fastsin.o')]
    assert len(objects)==6 and all(digest(ROOT/p)==h for p,h in metadata['inputs']['objects'].items())
    sources=[work/'src'/name for name in ('analyzer.cpp','basic_pitch_onnx_runtime.cpp','basic_pitch_onnx_worker.cpp','basic_pitch_onnx_decoder.cpp','basic_pitch_pcm_history.cpp')]
    if compile_native:
        print('Building test-only native routing projection from current primary',flush=True)
        subprocess.run(['g++','-O2','-std=c++17','-DMAO_ENABLE_BASIC_PITCH',*includes,str(ROOT/'tests/native_temporal_piano_pair.cpp'),*map(str,sources),*objects,'-lm','-ldl','-pthread','-o',str(binary)],check=True)
    else:
        assert binary.is_file(), 'Expected previously compiled test-only native variant'
    base=ROOT/'build/routing_duration_baseline/f3c7f7a446eed267';manifest=read(base/'report.json');results={}
    for name,data in observations.items():
        evidence=work/(name+'-evidence.tsv');evidence.write_bytes(data['evidence'])
        rate=manifest['recordings'][name]['rate'];raw=base/(name+'.f32');assert digest(raw)==manifest['recordings'][name]['prefix_sha256']
        output=work/(name+'-native.tsv');subprocess.run([str(binary),str(raw),str(rate),str(output),str(evidence)],check=True,timeout=180)
        with output.open() as stream: rows=list(csv.DictReader(stream,delimiter='\t'))
        expected=list(csv.DictReader(io.StringIO(data['primary'].decode()),delimiter='\t'))
        columns=tuple(expected[0]);assert len(rows)==len(expected)==1200
        if note_rows==3:
            assert all(all(r[k]==e[k] for k in columns) for r,e in zip(rows,expected))
        baseline_field_changes={key:sum(r[key]!=e[key] for r,e in zip(rows,expected)) for key in columns if key!='end_sample'}
        admitted={int(end):{int(m) for m in values.split(',') if m} for end,values in
            (line.rstrip('\n').split('\t') for line in data['identity'].decode().splitlines())}
        for r in rows:
            before_keys=pitches(r,'keys');after_keys=pitches(r,'after_keys');added=after_keys-before_keys
            before_source=pitches(r,'guitar')|pitches(r,'voice')
            after_source=pitches(r,'after_guitar')|pitches(r,'after_voice')
            removed=before_source-after_source
            assert added<=before_source-before_keys and removed==added and len(added)==int(r['moved'])
            assert int(r['moved'])+int(r['refused'])==len(admitted[int(r['end_sample'])])
            assert not r['any_lost'] and not r['any_added'] and r['unrelated_changed']=='0' and r['survivor_changed']=='0'
        after=[dict(r,keys=r['after_keys'],guitar=r['after_guitar'],voice=r['after_voice']) for r in rows]
        sample=next(s for s in manifest['selection'] if s['id']==name);notes=read_intervals((ROOT/sample['midi']).read_bytes())
        original=score(expected,notes,rate);a=score(rows,notes,rate);b=score(after,notes,rate);screened=study['recordings']['identity'][name]
        actual_recovered=original['keys']['missing_note_seconds']-b['keys']['missing_note_seconds']
        route_recovered=a['keys']['missing_note_seconds']-b['keys']['missing_note_seconds']
        any_row_no_loss=(b['any_row']['missing_note_seconds']<=original['any_row']['missing_note_seconds']+1e-8 and
            b['any_row']['matched_attacks']>=original['any_row']['matched_attacks'] and
            b['any_row']['annotation_unsupported_note_seconds']<=original['any_row']['annotation_unsupported_note_seconds']+1e-8)
        expansion_key_losses=sum(len(pitches(e,'keys')-pitches(r,'keys')) for e,r in zip(expected,rows))
        expansion_key_additions=sum(len(pitches(r,'keys')-pitches(e,'keys')) for e,r in zip(expected,rows))
        expansion_foreign_losses=sum(len((pitches(e,'guitar')|pitches(e,'voice'))-
            (pitches(r,'guitar')|pitches(r,'voice'))) for e,r in zip(expected,rows))
        expansion_foreign_additions=sum(len((pitches(r,'guitar')|pitches(r,'voice'))-
            (pitches(e,'guitar')|pitches(e,'voice'))) for e,r in zip(expected,rows))
        timing=sorted(float(r['projection_us']) for r in rows)
        result=dict(frames=len(rows),moved=sum(int(r['moved']) for r in rows),refused=sum(int(r['refused']) for r in rows),
            unrelated_changes=0,survivor_changes=0,screened_recovered_held_seconds=screened['recovered_held_seconds'],
            expanded_baseline_field_changes=baseline_field_changes,
            expanded_baseline_unrelated_frame_changes=sum(value for key,value in baseline_field_changes.items() if key not in ('guitar','keys','voice')),
            expanded_baseline_key_losses=expansion_key_losses,expanded_baseline_key_additions=expansion_key_additions,
            expanded_baseline_foreign_losses=expansion_foreign_losses,expanded_baseline_foreign_additions=expansion_foreign_additions,
            expanded_baseline_keys=round(original['keys']['missing_note_seconds']-a['keys']['missing_note_seconds'],12),
            route_recovered_held_seconds=round(route_recovered,12),
            actual_recovered_held_seconds=round(actual_recovered,12),actual_foreign_removed_seconds=round(
                original['foreign_rows']['guitar_note_seconds']+original['foreign_rows']['voice_note_seconds']-
                b['foreign_rows']['guitar_note_seconds']-b['foreign_rows']['voice_note_seconds'],12),
            any_row_no_correct_note_loss=any_row_no_loss,any_row_matched_attacks_original=original['any_row']['matched_attacks'],
            any_row_matched_attacks_before=a['any_row']['matched_attacks'],
            any_row_matched_attacks_after=b['any_row']['matched_attacks'],
            any_row_missing_original=original['any_row']['missing_note_seconds'],any_row_missing_after=b['any_row']['missing_note_seconds'],
            any_row_unsupported_original=original['any_row']['annotation_unsupported_note_seconds'],
            any_row_unsupported_after=b['any_row']['annotation_unsupported_note_seconds'],
            any_row_unsupported_before=a['any_row']['annotation_unsupported_note_seconds'],
            projection_p99_us=timing[math.ceil(len(timing)*.99)-1],projection_max_us=max(timing))
        with Store() as store:
            with store.connection: result['output']=store.put(output.read_bytes())
        results[name]=result;print(name,json.dumps(result),flush=True)
    passed=sum(r['actual_recovered_held_seconds']>1e-8 for r in results.values())>=2 and all(
        r['any_row_no_correct_note_loss'] and r['actual_recovered_held_seconds']>=-1e-8 and
        r['expanded_baseline_unrelated_frame_changes']==0 for r in results.values())
    decision='requires_calibration_new_heldout_controls_live_worker_and_latency' if passed else 'cancel_native_candidate'
    with Store() as store: store.evidence(evidence_id,'validation',dict(plan=plan,recordings=results,binary=str(binary.relative_to(ROOT)),binary_sha256=digest(binary),passed=passed,
        decision=decision,scope=plan['scope']))
    print(json.dumps(dict(passed=passed,decision=decision)),flush=True)


def qualify_native_route(work):
    import os
    import hashlib
    import numpy as np
    from capture_pitch_attack_evidence import build as build_dense_evidence
    from validate_pitch_continuity_calibration import DICTIONARY,CONTEXT
    from pitch_continuity_control_evidence import audio_gates
    primary,primary_metadata=primary_tool()
    base=ROOT/'build/routing_duration_baseline/f3c7f7a446eed267';manifest=json.loads((base/'report.json').read_text())
    names=('training-4','heldout-1','heldout-2','heldout-3','heldout-4')
    samples={sample['id']:sample for sample in manifest['selection']}
    assert all(samples[name]['cohort']==('training' if name=='training-4' else 'heldout') for name in names)
    native_binary=ROOT/'build/detection_tools/temporal-piano-route'
    with Store() as store:
        row=store.connection.execute("select payload from evidence where id='temporal-piano-native'").fetchone()
        prior=json.loads(store.get(row[0]));assert prior['passed'] and prior['binary_sha256']==digest(native_binary)
    tools=ROOT/'build/pitch_heldout_tools/06aec4200b7fb541';tool_build=json.loads((tools/'build.json').read_text())
    assert all(digest(tools/name)==value for name,value in tool_build['binaries'].items())
    dense_build_path,dense_build=build_dense_evidence();dense_directory=dense_build_path.parent
    dense_binary=dense_directory/'replay';assert digest(dense_binary)==dense_build['binary_sha256']
    model_inputs=dense_build['inputs'];library=ROOT/model_inputs['library'];model=ROOT/model_inputs['model']
    assert digest(library)==model_inputs['library_sha256'] and digest(model)==model_inputs['model_sha256']
    def run_model(command):
        if not hasattr(os,'sched_getaffinity'):
            return subprocess.run(command,check=True,timeout=3600)
        allowed=os.sched_getaffinity(0);os.sched_setaffinity(0,{min(allowed)})
        try:return subprocess.run(command,check=True,timeout=3600)
        finally:os.sched_setaffinity(0,allowed)
    matrix=np.load(DICTIONARY)['dictionary'];context=json.loads(CONTEXT.read_text())
    assets=['scripts/temporal_piano_routing.py','scripts/capture_pitch_attack_evidence.py','scripts/validate_pitch_continuity_calibration.py',
        'scripts/pitch_continuity_control_evidence.py','scripts/pitch_attack_queue.py','scripts/routing_duration_score.py',
        'scripts/midi_sustain_reference.py','scripts/piano_context_features.py','scripts/joint_pitch_reference.py',
        'scripts/transfer_real_piano_dictionary.py','scripts/detection_validation_store.py','scripts/analyzer_diagnostic.py']
    for path in (DICTIONARY,CONTEXT,base/'report.json',tools/'build.json',dense_build_path,primary,native_binary,dense_binary,library,model):
        assets.append(str(path.relative_to(ROOT)))
    for name in names:
        sample=samples[name]
        for field in ('audio','midi'):
            path=ROOT/sample[field];assert digest(path)==sample[field+'_sha256'];assets.append(str(path.relative_to(ROOT)))
        raw=base/(name+'.f32');assert digest(raw)==manifest['recordings'][name]['prefix_sha256'];assets.append(str(raw.relative_to(ROOT)))
    protocol=dict(source_tree=primary_metadata['inputs']['source_tree'],primary_binary_sha256=digest(primary),
        native_binary_sha256=digest(native_binary),dense_build_sha256=digest(dense_build_path),
        feature_binary_sha256=digest(tools/'features'),dictionary_sha256=digest(DICTIONARY),context_sha256=digest(CONTEXT),
        inputs={path:digest(ROOT/path) for path in sorted(set(assets))},recordings=list(names),policy='identity',
        thresholds=dict(consecutive_hops=2,neural_note=.3,maximum_model_age_seconds=.15,completion_preparation_seconds=.005,
            native_projection_row_count=3),
        scope='Training-4 is calibration only; four held-out MAPS other-track recordings remain untouched until every audio-only mask is frozen. The identity thresholds were chosen on training-1..3. Actual primary source replays and test-only native cell projection; MIDI scoring happens only after all admissions are persisted. No production source edits.')
    protocol['capture_affinity']='Basic Pitch evidence capture pinned to one CPU core to leave scheduler capacity for the active standalone app.'
    plan_hash=hashlib.sha256(json.dumps(protocol,sort_keys=True).encode()).hexdigest()
    with Store() as store:
        store.evidence('temporal-piano-routing-qualification-plan','protocol',dict(**protocol,plan_sha256=plan_hash,audio_admissions_frozen=False))
    gate_binary=build(work)
    for name in names:
        sample=samples[name];raw=base/(name+'.f32');rate=manifest['recordings'][name]['rate']
        key='temporal-piano-routing-qualification-'+name
        with Store() as store:
            row=store.connection.execute('select payload from evidence where id=?',(key,)).fetchone()
            cached=json.loads(store.get(row[0])) if row else None
            if cached and cached.get('plan_sha256')==plan_hash:
                for payload in cached['files'].values():store.get(payload)
                print(name,'reusing hash-verified frozen audio-only admissions',flush=True)
                continue
        primary_output=work/(name+'-primary.tsv');feature_output=work/(name+'-features.tsv')
        dense_output=work/(name+'-dense.tsv');requests=work/(name+'-requests.tsv');accepted=work/(name+'-identity.tsv')
        subprocess.run([str(primary),str(raw),str(rate),str(primary_output)],check=True,timeout=1800)
        subprocess.run([str(tools/'features'),str(raw),str(rate),str(feature_output)],check=True,timeout=1800)
        frames,requested=audio_gates(raw,feature_output,rate,matrix,context)
        run_model([str(dense_binary),str(raw),str(rate),str(library),str(model),str(dense_output)])
        events=[];requested=set(requested)
        with dense_output.open() as stream:
            for end,group in groupby(csv.DictReader(stream,delimiter='\t'),key=lambda r:int(r['end_sample'])):
                group=list(group)
                assert [int(r['midi']) for r in group]==list(range(21,109))
                if end in requested:
                    events.append(dict(end_sample=end,ready_sample=end+math.ceil(rate*.005),
                        wall_ms=float(group[0]['wall_ms']),notes={int(r['midi']):float(r['edge4_note']) for r in group}))
        queue=simulate_latest(events,rate)
        with primary_output.open() as stream:primary_rows=list(csv.DictReader(stream,delimiter='\t'))
        assert len(primary_rows)==len(frames)==round(60/.05) and len(queue)<=len(events)
        with requests.open('w') as out:
            for row,(end,strong,continuing) in zip(primary_rows,frames):
                assert int(row['end_sample'])==end
                latest=available_result(queue,end,round(rate*.15));notes={} if latest is None else events[latest['event_index']]['notes']
                foreign=(pitches(row,'guitar')|pitches(row,'voice'))-pitches(row,'keys')
                seed={m for m in foreign&strong if notes.get(m,0)>=.3}
                body={m for m in foreign&continuing if notes.get(m,0)>=.3}
                identity_body=(foreign&continuing)|{m for m in foreign if notes.get(m,0)>=.3}
                out.write(str(end)+'\t'+','.join(map(str,sorted(seed)))+'\t'+','.join(map(str,sorted(body)))+'\t'+
                    ','.join(map(str,sorted(identity_body)))+'\n')
        subprocess.run([str(gate_binary),str(requests),str(accepted),str(round(rate*.05)),'identity'],check=True)
        with accepted.open() as stream:accepted_rows=list(csv.reader(stream,delimiter='\t'))
        assert len(accepted_rows)==len(primary_rows)
        captured=[]
        with dense_output.open() as stream:
            for _,group in groupby(csv.DictReader(stream,delimiter='\t'),key=lambda r:int(r['end_sample'])):
                rows=list(group);captured.append(float(rows[0]['wall_ms']))
        assert len(captured)==1161
        files=dict(primary=primary_output.read_bytes(),features=feature_output.read_bytes(),dense=dense_output.read_bytes(),
            evidence=requests.read_bytes(),identity=accepted.read_bytes())
        with Store() as store:
            with store.connection:payloads={label:store.put(value) for label,value in files.items()}
            store.evidence(key,'audio-only-admissions',dict(plan_sha256=plan_hash,inputs={str(raw.relative_to(ROOT)):digest(raw),
                str(samples[name]['audio']):samples[name]['audio_sha256']},files=payloads,frame_count=len(primary_rows),
                admission_cells=sum(len([m for m in row[1].split(',') if m]) for row in accepted_rows),
                neural_snapshots=len(captured),neural_wall_p99_ms=sorted(captured)[math.ceil(len(captured)*.99)-1],
                request_count=len(events),availability_processed=len(queue)))
        print(name,json.dumps(dict(frames=len(primary_rows),admission_cells=sum(len([m for m in row[1].split(',') if m]) for row in accepted_rows),
            neural_snapshots=len(captured),requests=len(events),worker_processed=len(queue))),flush=True)
    with Store() as store:
        store.evidence('temporal-piano-routing-qualification-plan','protocol',dict(**protocol,plan_sha256=plan_hash,audio_admissions_frozen=True))
        frozen={}
        for name in names:
            row=store.connection.execute('select payload from evidence where id=?',('temporal-piano-routing-qualification-'+name,)).fetchone()
            entry=json.loads(store.get(row[0]));assert entry['plan_sha256']==plan_hash
            frozen[name]={label:store.get(payload) for label,payload in entry['files'].items()}
    results={};base_output=[]
    for name,data in frozen.items():
        sample=samples[name];raw=base/(name+'.f32');rate=manifest['recordings'][name]['rate']
        evidence=work/(name+'-frozen.tsv');evidence.write_bytes(data['evidence']);output=work/(name+'-native.tsv')
        subprocess.run([str(native_binary),str(raw),str(rate),str(output),str(evidence)],check=True,timeout=1800)
        with output.open() as stream:rows=list(csv.DictReader(stream,delimiter='\t'))
        with io.StringIO(data['primary'].decode()) as stream:expected=list(csv.DictReader(stream,delimiter='\t'))
        columns=tuple(expected[0]);assert len(rows)==len(expected)==1200
        assert all(all(row[column]==baseline_row[column] for column in columns) for row,baseline_row in zip(rows,expected))
        admitted={int(end):{int(m) for m in values.split(',') if m} for end,values in
            (line.rstrip('\n').split('\t') for line in data['identity'].decode().splitlines())}
        for row in rows:
            before_keys=pitches(row,'keys');after_keys=pitches(row,'after_keys');added=after_keys-before_keys
            before_source=pitches(row,'guitar')|pitches(row,'voice');after_source=pitches(row,'after_guitar')|pitches(row,'after_voice')
            removed=before_source-after_source
            assert added<=before_source-before_keys and removed==added and len(added)==int(row['moved'])
            assert int(row['moved'])+int(row['refused'])==len(admitted[int(row['end_sample'])])
            assert not row['any_lost'] and not row['any_added'] and row['unrelated_changed']=='0' and row['survivor_changed']=='0'
        after=[dict(row,keys=row['after_keys'],guitar=row['after_guitar'],voice=row['after_voice']) for row in rows]
        notes=read_intervals((ROOT/sample['midi']).read_bytes());assert digest(ROOT/sample['midi'])==sample['midi_sha256']
        before_score=score(rows,notes,rate);after_score=score(after,notes,rate)
        recovered=before_score['keys']['missing_note_seconds']-after_score['keys']['missing_note_seconds']
        no_loss=(after_score['any_row']['missing_note_seconds']<=before_score['any_row']['missing_note_seconds']+1e-8 and
            after_score['any_row']['matched_attacks']>=before_score['any_row']['matched_attacks'] and
            after_score['any_row']['annotation_unsupported_note_seconds']<=before_score['any_row']['annotation_unsupported_note_seconds']+1e-8)
        key_additions=[pitches(row,'after_keys')-pitches(row,'keys') for row in rows]
        after_keys=[pitches(row,'after_keys') for row in rows]
        isolated=sum(midi not in (after_keys[index-1] if index else set()) and
            midi not in (after_keys[index+1] if index+1<len(rows) else set()) for index,added in enumerate(key_additions) for midi in added)
        timing=sorted(float(row['projection_us']) for row in rows)
        result=dict(frames=len(rows),moved=sum(int(row['moved']) for row in rows),refused=sum(int(row['refused']) for row in rows),
            recovered_held_seconds=round(recovered,12),guitar_voice_note_seconds_removed=round(
                before_score['foreign_rows']['guitar_note_seconds']+before_score['foreign_rows']['voice_note_seconds']-
                after_score['foreign_rows']['guitar_note_seconds']-after_score['foreign_rows']['voice_note_seconds'],12),
            any_row_no_correct_note_loss=no_loss,isolated_key_additions=isolated,
            key_early_release_before=before_score['keys']['early_release_seconds'],key_early_release_after=after_score['keys']['early_release_seconds'],
            any_row_matched_attacks_before=before_score['any_row']['matched_attacks'],any_row_matched_attacks_after=after_score['any_row']['matched_attacks'],
            any_row_unsupported_before=before_score['any_row']['annotation_unsupported_note_seconds'],
            any_row_unsupported_after=after_score['any_row']['annotation_unsupported_note_seconds'],
            projection_p99_us=timing[math.ceil(len(timing)*.99)-1],projection_max_us=max(timing))
        with Store() as store:
            with store.connection:result['output']=store.put(output.read_bytes())
        results[name]=result;print(name,json.dumps(result),flush=True)
    heldout={name:result for name,result in results.items() if samples[name]['cohort']=='heldout'}
    calibration=results['training-4']
    passed=(calibration['any_row_no_correct_note_loss'] and calibration['isolated_key_additions']==0 and
        all(result['any_row_no_correct_note_loss'] and result['isolated_key_additions']==0 and result['recovered_held_seconds']>=-1e-8
            for result in heldout.values()) and
        sum(result['recovered_held_seconds']>=.1 and result['guitar_voice_note_seconds_removed']>=.1 for result in heldout.values())>=2)
    decision='requires_1154_controls_and_live_worker_latency' if passed else 'cancel_native_candidate'
    with Store() as store:
        store.evidence('temporal-piano-routing-heldout','validation',dict(plan_sha256=plan_hash,calibration=calibration,
            recordings=heldout,passed=passed,decision=decision,scope=protocol['scope']))
    print(json.dumps(dict(passed=passed,decision=decision)),flush=True)


def score_frozen_pedal_duration():
    from pedal_note_duration_score import score as score_pedal
    base=ROOT/'build/routing_duration_baseline/f3c7f7a446eed267';manifest=json.loads((base/'report.json').read_text())
    samples={sample['id']:sample for sample in manifest['selection']};names=('training-4','heldout-1','heldout-2','heldout-3','heldout-4')
    with Store() as store:
        row=store.connection.execute("select payload from evidence where id='temporal-piano-routing-heldout'").fetchone()
        validation=json.loads(store.get(row[0]));assert validation['plan_sha256']
        results={}
        for name in names:
            row=store.connection.execute('select payload from evidence where id=?',('temporal-piano-routing-qualification-'+name,)).fetchone()
            captured=json.loads(store.get(row[0]));before_bytes=store.get(captured['files']['primary'])
            output_hash=validation['calibration']['output'] if name=='training-4' else validation['recordings'][name]['output']
            after_bytes=store.get(output_hash)
            before=list(csv.DictReader(io.StringIO(before_bytes.decode()),delimiter='\t'))
            after=list(csv.DictReader(io.StringIO(after_bytes.decode()),delimiter='\t'))
            assert len(before)==len(after)==1200
            for row_before,row_after in zip(before,after):row_after['keys']=row_after['after_keys']
            midi=ROOT/samples[name]['midi'];assert digest(midi)==samples[name]['midi_sha256']
            notes=read_intervals(midi.read_bytes());rate=manifest['recordings'][name]['rate']
            original=score_pedal(before,notes,rate);routed=score_pedal(after,notes,rate)
            results[name]=dict(before=original,after=routed,
                pedal_supported_duration_recovered_seconds=round(
                    original['pedal_supported_missing_seconds']-routed['pedal_supported_missing_seconds'],12),
                midi_sha256=samples[name]['midi_sha256'])
            print(name,json.dumps(results[name]),flush=True)
        report=dict(parent_plan_sha256=validation['plan_sha256'],recordings=results,
            passed=validation['passed'],scope='MIDI CC64-supported interval is key release through pedal release; reports duration evidence separately from key-held timing.')
        store.evidence('temporal-piano-routing-pedal-duration','validation',report)


def audit_qualification_provenance():
    base=ROOT/'build/routing_duration_baseline/f3c7f7a446eed267';report=json.loads((base/'report.json').read_text())
    path=ROOT/'build/maestro_real_samples/maestro-v3.0.0.csv';manifest_hash=digest(path)
    with path.open(newline='') as stream:rows=list(csv.DictReader(stream))
    by_audio={row['audio_filename']:row for row in rows};audit=[]
    for sample in report['selection']:
        if sample['id'] not in ('heldout-1','heldout-2','heldout-3','heldout-4'):continue
        relative=sample['audio'].split('build/maestro_real_samples/',1)[1]
        row=by_audio[relative]
        assert row['canonical_composer']=='MAPS' and row['split']=='test' and sample['manifest_sha256']==manifest_hash
        audit.append(dict(id=sample['id'],canonical_composer=row['canonical_composer'],split=row['split'],
            audio=sample['audio'],midi=sample['midi'],audio_sha256=sample['audio_sha256'],midi_sha256=sample['midi_sha256']))
    assert len(audit)==4
    with Store() as store:
        old=store.connection.execute("select payload from evidence where id='temporal-piano-routing-qualification-plan'").fetchone()
        plan=json.loads(store.get(old[0]))
        store.evidence('temporal-piano-routing-qualification-provenance-correction','metadata-audit',dict(
            qualification_plan_sha256=plan['plan_sha256'],previous_scope=plan['scope'],corrected_corpus='MAPS test split, other-track recordings',
            explanation='The local folder name maestro_real_samples was misleading; the selected CSV rows identify composer MAPS and split test. Audio and MIDI files are the same hashed files used during the frozen replay.',
            manifest='build/maestro_real_samples/maestro-v3.0.0.csv',manifest_sha256=manifest_hash,recordings=audit))
    print(json.dumps(dict(corrected_corpus='MAPS test split, other-track recordings',manifest_sha256=manifest_hash,recordings=audit),indent=2),flush=True)


def build(work):
    binary=work/'gate'
    subprocess.run(['g++','-O2','-std=c++17','-I'+str(ROOT/'tests'),str(ROOT/'tests/temporal_piano_routing.cpp'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
    request=work/'parser.tsv';out=work/'parser-out.tsv'
    request.write_text('50\t\t60\n100\t60\t60\n150\t60\t60\n')
    subprocess.run([str(binary),str(request),str(out),'50'],check=True)
    assert out.read_text()=='50\t\n100\t\n150\t60\n','Body-only evidence must not seed ownership'
    request.write_text('50\t\t\t60\n100\t60\t60\t60\n150\t60\t60\t60\n200\t\t\t60\n250\t\t\t\n300\t\t\t60\n')
    subprocess.run([str(binary),str(request),str(out),'50','identity'],check=True)
    assert out.read_text()=='50\t\n100\t\n150\t60\n200\t60\n250\t\n300\t\n','Confirmed identity needs current native plus at least one independent pitch witness; loss must retire it'
    return binary


def pitches(row,key):
    return {int(m) for m in row[key].split(',') if m}


def screen(work,binary):
    import numpy as np
    from validate_pitch_continuity_calibration import DICTIONARY,CONTEXT
    read=lambda path:json.loads(path.read_text())
    primary,metadata=primary_tool()
    base=ROOT/'build/routing_duration_baseline/f3c7f7a446eed267';manifest=read(base/'report.json')
    dense=ROOT/'build/pitch_attack_evidence/c2298a7181c716c3';dense_report=read(dense/'report.json')
    old=ROOT/'build/routing_consensus_pair/e63350f9b5113f8b';old_report=read(old/'report.json')
    tools=ROOT/'build/pitch_heldout_tools/06aec4200b7fb541'
    names=('training-1','training-2','training-3');matrix=np.load(DICTIONARY)['dictionary'];context=read(CONTEXT)
    inputs={str(p.relative_to(ROOT)):digest(p) for p in (DICTIONARY,CONTEXT,base/'report.json',dense/'report.json',old/'report.json',
        ROOT/'tests/temporal_piano_routing.hpp',ROOT/'tests/temporal_piano_routing.cpp',Path(__file__))}
    for helper in ('pitch_attack_queue.py','pitch_continuity_control_evidence.py','routing_duration_score.py','midi_sustain_reference.py',
        'piano_context_features.py','joint_pitch_reference.py','transfer_real_piano_dictionary.py'):
        inputs['scripts/'+helper]=digest(ROOT/'scripts'/helper)
    protocol=dict(source_tree=metadata['inputs']['source_tree'],primary_binary_sha256=digest(primary),inputs=inputs,
        recordings=names,required_consecutive_hops=2,policies=['streak','episode','identity'],scope='Development-only two-hop strict piano/pitch evidence; reroute only currently visible Guitar/Voice pitch missing from Keyboard. Episode requires both current explained projection >=.3 and fresh neural note >=.3. Identity requires current native pitch and at least one of those independent witnesses after two-hop confirmation. No unconditional lifetime or reserved-cohort reads.',
        gates='No unsupported addition, isolated Keyboard flash, attack loss or any-row pitch loss; benefit on at least two recordings. Passing only permits native/capacity, calibration, held-out, controls and live-worker validation.')
    cached={}
    with Store() as store:
        row=store.connection.execute("select payload from evidence where id='temporal-piano-routing-plan'").fetchone()
        previous=json.loads(store.get(row[0])) if row else None
        if previous and previous['source_tree']==metadata['inputs']['source_tree'] and previous['primary_binary_sha256']==digest(primary):
            for name in names:
                row=store.connection.execute('select payload from evidence where id=?',('temporal-piano-routing-'+name,)).fetchone()
                if row:
                    data=json.loads(store.get(row[0]))
                    if all(digest(ROOT/p)==h for p,h in data['inputs'].items()): cached[name]=store.get(data['files']['primary'])
        with store.connection:
            protocol['source_payloads']={str(p.relative_to(ROOT)):store.put(p.read_bytes()) for p in
                (ROOT/'tests/temporal_piano_routing.hpp',ROOT/'tests/temporal_piano_routing.cpp',Path(__file__))}
        store.evidence('temporal-piano-routing-plan','protocol',protocol)
    observations={}
    for name in names:
        raw=base/(name+'.f32');rate=manifest['recordings'][name]['rate'];hop=round(rate*.05)
        assert digest(raw)==manifest['recordings'][name]['prefix_sha256']
        path=work/(name+'-primary.tsv')
        if name in cached:
            path.write_bytes(cached[name]);print(name,'reusing hash-verified current-primary replay',flush=True)
        else: subprocess.run([str(primary),str(raw),str(rate),str(path)],check=True,timeout=120)
        with path.open() as stream: frames=list(csv.DictReader(stream,delimiter='\t'))
        reference=old/('piano-'+name+'.tsv');assert digest(reference)==old_report['recordings']['piano-'+name]['sha256']
        with reference.open() as stream: expected=list(csv.DictReader(stream,delimiter='\t'))
        assert len(frames)==len(expected)==1200
        assert all(all(r[k]==e['after_'+k if k in ('guitar','voice') else k] for k in r) for r,e in zip(frames,expected))
        features=tools/(name+'-features.tsv');gates,requested=audio_gates(raw,features,rate,matrix,context)
        requested=set(requested);events=[];model=dense/(name+'.tsv');assert digest(model)==dense_report['recordings'][name]['sha256']
        with model.open() as stream:
            for end,rows in groupby(csv.DictReader(stream,delimiter='\t'),key=lambda r:int(r['end_sample'])):
                group=list(rows)
                if end in requested: events.append(dict(end_sample=end,ready_sample=end+math.ceil(rate*.005),wall_ms=float(group[0]['wall_ms']),notes={int(r['midi']):float(r['edge4_note']) for r in group}))
        queue=simulate_latest(events,rate);requests=work/(name+'-evidence.tsv');accepted=work/(name+'-accepted.tsv')
        with requests.open('w') as out:
            for frame,(end,strong,continuing) in zip(frames,gates):
                assert int(frame['end_sample'])==end
                latest=available_result(queue,end,round(rate*.15));eligible=set();body=set()
                foreign=(pitches(frame,'guitar')|pitches(frame,'voice'))-pitches(frame,'keys')
                identity_body=foreign&continuing
                if latest:
                    notes=events[latest['event_index']]['notes']
                    eligible={m for m in foreign&strong if notes.get(m,0)>=.3}
                    body={m for m in foreign&continuing if notes.get(m,0)>=.3}
                    identity_body|={m for m in foreign if notes.get(m,0)>=.3}
                out.write(str(end)+'\t'+','.join(map(str,sorted(eligible)))+'\t'+','.join(map(str,sorted(body)))+'\t'+','.join(map(str,sorted(identity_body)))+'\n')
        trials={};artifacts=[('primary',path),('evidence',requests)]
        for policy in ('streak','episode','identity'):
            accepted=work/(name+'-'+policy+'.tsv')
            command=[str(binary),str(requests),str(accepted),str(hop)]
            if policy!='streak': command.append(policy)
            subprocess.run(command,check=True);artifacts.append((policy,accepted))
            with accepted.open() as stream:
                admitted={int(end):{int(m) for m in values.split(',') if m} for end,values in (line.rstrip('\n').split('\t') for line in stream)}
            assert len(admitted)==len(frames)
            trials[policy]=[dict(frame,keys=','.join(map(str,sorted(pitches(frame,'keys')|admitted[int(frame['end_sample'])]))),
                guitar=','.join(map(str,sorted(pitches(frame,'guitar')-admitted[int(frame['end_sample'])]))),
                voice=','.join(map(str,sorted(pitches(frame,'voice')-admitted[int(frame['end_sample'])])))) for frame in frames]
        sample=next(s for s in manifest['selection'] if s['id']==name);assert digest(ROOT/sample['midi'])==sample['midi_sha256']
        for p in (raw,reference,features,model,ROOT/sample['midi']): inputs[str(p.relative_to(ROOT))]=digest(p)
        observations[name]=dict(before=frames,after=trials,sample=sample,rate=rate,gates=gates,events=events,queue=queue)
        with Store() as store:
            with store.connection:
                payloads={label:store.put(p.read_bytes()) for label,p in artifacts}
            store.evidence('temporal-piano-routing-'+name,'audio-observations',dict(files=payloads,inputs={str(raw.relative_to(ROOT)):digest(raw)}))
    # Freeze all audio-only admissions and actual primary replays before MIDI scoring.
    with Store() as store: store.evidence('temporal-piano-routing-inputs','provenance',dict(inputs=inputs))
    results={policy:{} for policy in ('streak','episode','identity')}
    for policy in results:
      for name,observation in observations.items():
        before,after,rate=observation['before'],observation['after'][policy],observation['rate']
        notes=read_intervals((ROOT/observation['sample']['midi']).read_bytes());a=score(before,notes,rate);b=score(after,notes,rate)
        sets=[pitches(r,'keys') for r in after];isolated=added=losses=0;interruptions=[]
        for i,(original,trial) in enumerate(zip(before,after)):
            current=sets[i]-pitches(original,'keys');added+=len(current)
            for midi in current:
                if midi in (sets[i-1] if i else set()) or midi in (sets[i+1] if i+1<len(sets) else set()): continue
                isolated+=1;end=int(trial['end_sample'])
                if i+1==len(sets): reason='right_censored'
                else:
                    next_frame=before[i+1];next_end=int(next_frame['end_sample'])
                    latest=available_result(observation['queue'],next_end,round(rate*.15))
                    if midi not in pitches(next_frame,'guitar')|pitches(next_frame,'voice'): reason='native_source_not_visible'
                    elif latest is None: reason='neural_unavailable_or_expired'
                    elif observation['events'][latest['event_index']]['notes'].get(midi,0)<.3: reason='neural_pitch_confidence_lost'
                    elif midi not in observation['gates'][i+1][2]: reason='current_spectral_support_lost'
                    else: reason='strict_attack_gate_lost'
                key_intervals=[(n['start'],n['key_end']) for n in notes if n['channel']!=9 and n['midi']==midi]
                interruptions.append(dict(end_sample=end,midi=midi,next_hop_stop_reason=reason,
                    key_held_seconds=coverage(key_intervals,end/rate,min(60.,end/rate+.05))))
            rows=('bass','guitar','keys','voice','other','ambiguous')
            losses+=len(set().union(*(pitches(original,key) for key in rows))-set().union(*(pitches(trial,key) for key in rows)))
        metrics=dict(added_keyboard_cells=added,isolated_keyboard_additions=isolated,any_row_pitch_losses=losses,
            recovered_held_seconds=a['keys']['missing_note_seconds']-b['keys']['missing_note_seconds'],
            unsupported_seconds_delta=b['keys']['annotation_unsupported_note_seconds']-a['keys']['annotation_unsupported_note_seconds'],
            matched_attack_delta=b['keys']['matched_attacks']-a['keys']['matched_attacks'],
            guitar_voice_note_seconds_removed=sum(a['foreign_rows'][k]-b['foreign_rows'][k] for k in ('guitar_note_seconds','voice_note_seconds')),interruptions=interruptions)
        results[policy][name]=metrics;print(policy,name,json.dumps(metrics),flush=True)
    decisions={}
    for policy,records in results.items():
        passed=all(r['unsupported_seconds_delta']<=1e-8 and not r['isolated_keyboard_additions'] and not r['any_row_pitch_losses'] and r['matched_attack_delta']>=0 for r in records.values()) and sum(r['recovered_held_seconds']>1e-8 for r in records.values())>=2
        decisions[policy]='requires_native_calibration_controls_and_heldout' if passed else 'cancel_development'
    result=dict(inputs=inputs,recordings=results,decisions=decisions,
        scope=protocol['scope']+' All row-set admissions are counterfactual, not evidence of native cell capacity, unrelated-state preservation or live-worker performance.')
    with Store() as store: store.evidence('temporal-piano-routing-screen','development',result)
    print(json.dumps(decisions),flush=True)


def main():
    parser=argparse.ArgumentParser();parser.add_argument('mode',choices=('test','screen','native-test','native','native-inspect','native-rows4','native-rows4-inspect','qualify-native','pedal-duration','provenance-audit'));args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='temporal-piano-') as temporary:
        if args.mode=='native-test':
            native_test(Path(temporary));return
        if args.mode=='native-rows4':
            native_test(Path(temporary),4);native_replay(Path(temporary),4,'temporal-piano-native-rows4');return
        if args.mode=='native-rows4-inspect':
            native_test(Path(temporary),4);native_replay(Path(temporary),4,'temporal-piano-native-rows4',False);return
        if args.mode=='qualify-native':
            qualify_native_route(Path(temporary));return
        if args.mode=='pedal-duration':
            score_frozen_pedal_duration();return
        if args.mode=='provenance-audit':
            audit_qualification_provenance();return
        if args.mode=='native-inspect':
            inspect_native(Path(temporary));return
        if args.mode=='native':
            native_test(Path(temporary));native_replay(Path(temporary));return
        binary=build(Path(temporary))
        if args.mode=='screen': screen(Path(temporary),binary)
    print('Two-hop route corroboration, missing evidence, clock gap, duplicate and reset tests passed',flush=True)


if __name__=='__main__': main()
