#!/usr/bin/env python3
"""Calibrate keyboard-only note-envelope changes on frozen MAPS recordings."""

import argparse
import array
import csv
import hashlib
import json
import math
import re
import shutil
import subprocess
import tempfile
import time
import wave
from pathlib import Path

from detection_validation_store import Store
from midi_sustain_reference import read_intervals
from publish_next_detection import git
from routing_duration_baseline import ROOT, digest, primary_build
from routing_duration_score import score
from analyzer_source import read_analyzer_source


BASELINE_DIR = ROOT / "build/routing_duration_baseline/f3c7f7a446eed267"
BASELINE_REPORT = BASELINE_DIR / "report.json"
HELDOUT_BASE = ROOT / "build/maestro_real_samples"
HELDOUT_MANIFEST = HELDOUT_BASE / "maestro-v3.0.0.csv"
PLAN_ID = "temporal-duration-plan"
VARIANTS = (
    dict(id="release-fast-045", release_seconds=0.45, attack_confirm_frames=2),
    dict(id="release-slow-085", release_seconds=0.85, attack_confirm_frames=2),
    dict(id="attack-one-frame", release_seconds=0.65, attack_confirm_frames=1),
)
KEY_FIELDS = (
    "missing_note_seconds",
    "onset_gap_seconds",
    "internal_dropout_seconds",
    "early_release_seconds",
    "annotation_unsupported_note_seconds",
    "missed_attacks",
    "unmatched_predicted_attacks",
)
ANY_ROW_FIELDS = ("missing_note_seconds", "annotation_unsupported_note_seconds", "missed_attacks")
NON_KEY_ROWS = ("bass", "guitar", "voice", "other", "ambiguous")


def source_family(audio_filename):
    name = Path(audio_filename).name.split("--AUDIO_", 1)[0]
    return re.sub(r"^\d+_(?:other|piano)_", "", name)


def fresh_other_test_row(row, audio_sha, midi_sha, used_audio, used_midi, seen_audio, seen_midi,
                         used_families=None, seen_families=None):
    parts = Path(row.get("audio_filename", "")).parts
    other_track = any(
        parts[index - 1:index + 1] == ("maps", "other")
        for index in range(1, len(parts))
    )
    family = source_family(row.get("audio_filename", ""))
    used_families = used_families or set()
    seen_families = seen_families or set()
    return (
        row.get("canonical_composer") == "MAPS"
        and row.get("split") == "test"
        and other_track
        and audio_sha not in used_audio | seen_audio
        and midi_sha not in used_midi | seen_midi
        and family not in used_families | seen_families
    )


def patch_keyboard_smoother(source, release_seconds, attack_confirm_frames):
    if not math.isfinite(release_seconds) or not 0.1 <= release_seconds <= 2.0:
        raise ValueError("Release duration must be between 0.1 and 2 seconds")
    if not 1 <= attack_confirm_frames <= 5:
        raise ValueError("Attack confirmation must be between 1 and 5 frames")
    start = source.find("smooth_note_grid_envelope(snapshot.keyboard_notes")
    if start < 0:
        raise ValueError("Keyboard smoother call was not found")
    end = source.find(");", start)
    if end < 0:
        raise ValueError("Keyboard smoother call was incomplete")
    call = source[start:end]
    if call.count("kNoteAttackConfirmFrames") != 1 or call.count("kNoteEnvelopeReleaseSeconds") != 1:
        raise ValueError("Keyboard smoother arguments changed; refusing a broad edit")
    call = call.replace("kNoteAttackConfirmFrames", str(attack_confirm_frames), 1)
    call = call.replace("kNoteEnvelopeReleaseSeconds", f"{release_seconds:.2f}f", 1)
    return source[:start] + call + source[end:]


def _payload(store, name):
    row = store.connection.execute("select payload from evidence where id=?", (name,)).fetchone()
    if not row:
        raise RuntimeError(f"Missing evidence: {name}")
    return json.loads(store.get(row[0]))


def make_plan():
    baseline = json.loads(BASELINE_REPORT.read_text())
    assert baseline["complete"] and len(baseline["selection"]) == 8
    training = [sample for sample in baseline["selection"] if sample["cohort"] == "training"]
    prior_heldout = [sample for sample in baseline["selection"] if sample["cohort"] == "heldout"]
    assert len(training) == len(prior_heldout) == 4

    used_audio = {sample["audio_sha256"] for sample in baseline["selection"]}
    used_midi = {sample["midi_sha256"] for sample in baseline["selection"]}
    manifest_sha = digest(HELDOUT_MANIFEST)
    with HELDOUT_MANIFEST.open(newline="") as stream:
        rows = sorted(csv.DictReader(stream), key=lambda row: row["audio_filename"])

    heldout, seen_audio, seen_midi, seen_families = [], set(), set(), set()
    used_families = {source_family(sample["audio"]) for sample in baseline["selection"]}
    for row in rows:
        audio = HELDOUT_BASE / row["audio_filename"]
        midi = HELDOUT_BASE / row["midi_filename"]
        if not audio.is_file() or not midi.is_file():
            continue
        audio_sha, midi_sha = digest(audio), digest(midi)
        if not fresh_other_test_row(row, audio_sha, midi_sha, used_audio, used_midi, seen_audio, seen_midi,
                                    used_families, seen_families):
            continue
        try:
            with wave.open(str(audio), "rb") as source:
                valid_audio = source.getsampwidth() == 2 and source.getcomptype() == "NONE" and source.getnframes() >= source.getframerate() * 60
        except (wave.Error, EOFError):
            valid_audio = False
        if not valid_audio:
            continue
        sample = dict(
            id=f"heldout-{len(heldout) + 1}",
            cohort="heldout",
            canonical_composer=row["canonical_composer"],
            split=row["split"],
            audio=str(audio.relative_to(ROOT)),
            midi=str(midi.relative_to(ROOT)),
            audio_sha256=audio_sha,
            midi_sha256=midi_sha,
            source_family=source_family(row["audio_filename"]),
            manifest_sha256=manifest_sha,
        )
        heldout.append(sample)
        seen_audio.add(audio_sha)
        seen_midi.add(midi_sha)
        seen_families.add(sample["source_family"])
        if len(heldout) == 4:
            break
    if len(heldout) != 4:
        raise RuntimeError(f"Only found {len(heldout)} fresh MAPS test other-track recordings")

    by_id = {sample["id"]: sample for sample in baseline["selection"]}
    training = [by_id[f"training-{index}"] for index in range(1, 5)]
    source_tree = git("rev-parse", "HEAD:src").strip()
    inputs = {
        "build/routing_duration_baseline/f3c7f7a446eed267/report.json": digest(BASELINE_REPORT),
        "build/maestro_real_samples/maestro-v3.0.0.csv": manifest_sha,
        "scripts/temporal_duration_experiment.py": digest(Path(__file__)),
        "scripts/routing_duration_score.py": digest(ROOT / "scripts/routing_duration_score.py"),
        "scripts/midi_sustain_reference.py": digest(ROOT / "scripts/midi_sustain_reference.py"),
        "scripts/routing_duration_baseline.py": digest(ROOT / "scripts/routing_duration_baseline.py"),
        "tests/analyzer_sustained.cpp": digest(ROOT / "tests/analyzer_sustained.cpp"),
        **{path: digest(ROOT / path) for path in read_analyzer_source(ROOT, revision="HEAD").file_sha256},
        "src/detection_policy.hpp": digest(ROOT / "src/detection_policy.hpp"),
    }
    protocol = dict(
        source_tree=source_tree,
        inputs=inputs,
        calibration=[sample["id"] for sample in training],
        development=["training-1", "training-2", "training-3"],
        calibration_gate="Select on training-1..3, then require training-4 before exposing new held-out MAPS audio.",
        recordings=heldout,
        variants=list(VARIANTS),
        scope="Keyboard-row-only note smoother replays from verified primary. New MAPS test split other-track recordings have unique audio hashes, MIDI hashes, and source-MIDI families, disjoint from all eight prior baseline recordings. No held-out outputs are read during candidate selection.",
    )
    protocol["plan_sha256"] = hashlib.sha256(json.dumps(protocol, sort_keys=True).encode()).hexdigest()
    with Store() as store:
        store.evidence(PLAN_ID, "protocol", protocol)
    return protocol


def read_plan():
    with Store() as store:
        plan = _payload(store, PLAN_ID)
    assert all(digest(ROOT / path) == checksum for path, checksum in plan["inputs"].items())
    assert digest(HELDOUT_MANIFEST) == plan["inputs"]["build/maestro_real_samples/maestro-v3.0.0.csv"]
    for sample in plan["recordings"]:
        assert digest(ROOT / sample["audio"]) == sample["audio_sha256"]
        assert digest(ROOT / sample["midi"]) == sample["midi_sha256"]
    return plan


def freeze_audio():
    plan = read_plan()
    output_dir = ROOT / "build/temporal_duration_replays" / plan["plan_sha256"][:16]
    output_dir.mkdir(parents=True, exist_ok=True)
    prepared = {}
    for sample in plan["recordings"]:
        path = output_dir / f"{sample['id']}.f32"
        if not path.exists():
            with wave.open(str(ROOT / sample["audio"]), "rb") as audio:
                assert audio.getsampwidth() == 2 and audio.getcomptype() == "NONE"
                rate, channels = audio.getframerate(), audio.getnchannels()
                values = array.array("h", audio.readframes(rate * 60))
            if sys_byteorder() != "little":
                values.byteswap()
            mono = array.array("f", (
                sum(values[index:index + channels]) / (32768 * channels)
                for index in range(0, len(values), channels)
            ))
            if sys_byteorder() != "little":
                mono.byteswap()
            assert len(mono) // int(rate * .05 + .5) == 1200
            path.write_bytes(mono.tobytes())
        prepared[sample["id"]] = dict(path=str(path.relative_to(ROOT)), sha256=digest(path))
    with Store() as store:
        store.evidence("temporal-duration-prepared", "provenance", dict(
            plan_sha256=plan["plan_sha256"], recordings=prepared,
            scope="First 60 seconds of original PCM16 WAV, downmixed using the existing duration-baseline conversion."))
    return prepared


def sys_byteorder():
    import sys
    return sys.byteorder


def _compile_variant(build_dir, work, release_seconds, attack_confirm_frames):
    work.mkdir(parents=True, exist_ok=True)
    source_dir = work / "src"
    shutil.copytree(build_dir / "src", source_dir)
    analyzer = source_dir / "analyzer.cpp"
    analyzer.write_text(patch_keyboard_smoother(analyzer.read_text(), release_seconds, attack_confirm_frames))
    vendor = build_dir / "third_party/beat_and_tempo_tracking"
    sdk = next((ROOT / "build").glob("onnxruntime-*/include/onnxruntime_c_api.h")).parent
    analyzer_object = work / "analyzer.o"
    subprocess.run([
        "g++", "-O2", "-std=c++17", "-I" + str(sdk), "-I" + str(vendor),
        "-c", str(analyzer), "-o", str(analyzer_object),
    ], check=True)
    objects = [str(path) for path in sorted(build_dir.glob("*.o")) if path.name != "analyzer.o"]
    if not objects:
        raise RuntimeError("The verified primary object files are missing")
    binary = work / "replay"
    subprocess.run([
        "g++", "-O2", "-std=c++17", "-I" + str(source_dir), "-I" + str(sdk), "-I" + str(vendor),
        str(build_dir / "replay.cpp"), str(analyzer_object), *objects,
        "-lm", "-pthread", "-ldl", "-o", str(binary),
    ], check=True)
    return binary


def _replay(binary, raw, rate, output):
    started = time.perf_counter()
    subprocess.run([str(binary), str(raw), str(rate), str(output), "throughput", "native"], check=True, timeout=1800)
    return time.perf_counter() - started


def _read_frames(path):
    with path.open(newline="") as stream:
        rows = list(csv.DictReader(stream, delimiter="\t"))
    if not rows:
        raise RuntimeError(f"No replay frames in {path}")
    return rows


def _p99(values):
    values = sorted(values)
    return values[math.ceil(len(values) * .99) - 1]


def _latency(rows):
    return dict(
        wall_p99_ms=round(_p99([float(row["wall_ms"]) for row in rows]), 6),
        cpu_p99_ms=round(_p99([float(row["cpu_ms"]) for row in rows]), 6),
        max_wall_ms=round(max(float(row["wall_ms"]) for row in rows), 6),
    )


def _latency_passes(candidate, baseline):
    return candidate["cpu_p99_ms"] <= baseline["cpu_p99_ms"] * 1.05 + 0.05


def _comparison(before, after, midi_path, rate, before_wall, after_wall):
    notes = read_intervals(midi_path.read_bytes())
    baseline_score, candidate_score = score(before, notes, rate), score(after, notes, rate)
    changed_non_key = sum(
        any(row.get(field) != candidate.get(field) for field in NON_KEY_ROWS)
        for row, candidate in zip(before, after)
    )
    if len(before) != len(after):
        raise RuntimeError("Candidate replay frame count changed")
    return dict(
        key_before=baseline_score["keys"],
        key_after=candidate_score["keys"],
        any_row_before=baseline_score["any_row"],
        any_row_after=candidate_score["any_row"],
        non_keyboard_changed_frames=changed_non_key,
        keyboard_cells_lost=sum(
            len({midi for midi in row["keys"].split(",") if midi}
                - {midi for midi in candidate["keys"].split(",") if midi})
            for row, candidate in zip(before, after)
        ),
        keyboard_cells_added=sum(
            len({midi for midi in candidate["keys"].split(",") if midi}
                - {midi for midi in row["keys"].split(",") if midi})
            for row, candidate in zip(before, after)
        ),
        baseline_latency=_latency(before),
        candidate_latency=_latency(after),
        baseline_replay_seconds=round(before_wall, 6),
        candidate_replay_seconds=round(after_wall, 6),
    )


def _passes_record(metrics):
    before, after = metrics["key_before"], metrics["key_after"]
    before_any, after_any = metrics["any_row_before"], metrics["any_row_after"]
    key_ok = all(after[field] <= before[field] + 1e-8 for field in KEY_FIELDS)
    any_ok = all(after_any[field] <= before_any[field] + 1e-8 for field in ANY_ROW_FIELDS)
    latency_ok = _latency_passes(metrics["candidate_latency"], metrics["baseline_latency"])
    return key_ok and any_ok and latency_ok and metrics["non_keyboard_changed_frames"] == 0


def _useful_gain(metrics):
    before, after = metrics["key_before"], metrics["key_after"]
    return (
        before["missing_note_seconds"] - after["missing_note_seconds"] >= 0.05
        or before["missed_attacks"] - after["missed_attacks"] >= 1
        or before["early_release_seconds"] - after["early_release_seconds"] >= 0.05
    )


def explore():
    plan = read_plan()
    build_dir, build = primary_build()
    assert build["inputs"]["source_tree"] == plan["source_tree"]
    with Store() as store:
        baseline_recheck = _payload(store, "temporal-duration-baseline-recheck")
    assert baseline_recheck["source_tree"] == plan["source_tree"]
    baseline = json.loads(BASELINE_REPORT.read_text())
    results, inputs = {}, {}
    development = [f"training-{index}" for index in range(1, 4)]
    for variant in VARIANTS:
        with tempfile.TemporaryDirectory(prefix="duration-candidate-") as temp:
            binary = _compile_variant(build_dir, Path(temp), variant["release_seconds"], variant["attack_confirm_frames"])
            recordings = {}
            for name in development:
                sample = next(item for item in baseline["selection"] if item["id"] == name)
                raw = ROOT / "build/routing_duration_baseline/f3c7f7a446eed267" / f"{name}.f32"
                before_path = BASELINE_DIR / f"{name}.tsv"
                output_path = Path(temp) / f"{name}.tsv"
                rate = baseline["recordings"][name]["rate"]
                before_wall = 0.0
                after_wall = _replay(binary, raw, rate, output_path)
                comparison = _comparison(
                    _read_frames(before_path), _read_frames(output_path), ROOT / sample["midi"], rate,
                    before_wall, after_wall,
                )
                comparison["baseline_latency"] = baseline_recheck["recordings"][name]["latency"]
                recordings[name] = comparison
                inputs[name] = dict(audio_sha256=sample["audio_sha256"], midi_sha256=sample["midi_sha256"])
                print(variant["id"], name, json.dumps(comparison), flush=True)
            results[variant["id"]] = dict(
                variant=variant, binary_sha256=digest(binary), recordings=recordings,
                passed=all(_passes_record(item) for item in recordings.values())
                       and sum(_useful_gain(item) for item in recordings.values()) >= 2,
            )
    passed = [name for name, result in results.items() if result["passed"]]
    ranking = sorted(passed, key=lambda name: sum(
        results[name]["recordings"][recording]["key_before"]["missing_note_seconds"]
        - results[name]["recordings"][recording]["key_after"]["missing_note_seconds"]
        + 0.05 * (results[name]["recordings"][recording]["key_before"]["missed_attacks"]
                  - results[name]["recordings"][recording]["key_after"]["missed_attacks"])
        for recording in development
    ), reverse=True)
    report = dict(
        plan_sha256=plan["plan_sha256"],
        primary_binary_sha256=build["binary_sha256"],
        baseline_source_tree=build["inputs"]["source_tree"],
        recordings=results,
        eligible_candidates=ranking,
        decision="calibration_required" if ranking else "cancel_no_training_candidate",
        latency_reference="Current-primary baseline replayed with the same standalone process active; frozen note fields matched exactly.",
        scope="Training-1..3 candidate screen. MIDI CC64 intervals distinguish key-held and pedal-supported duration; unsupported MIDI time is not an acoustic false-positive label.",
    )
    with Store() as store:
        store.evidence("temporal-duration-exploration", "development", report)
    print(json.dumps(dict(eligible_candidates=ranking, decision=report["decision"])), flush=True)


def recheck_baseline():
    baseline = json.loads(BASELINE_REPORT.read_text())
    build_dir, build = primary_build()
    results = {}
    with tempfile.TemporaryDirectory(prefix="duration-baseline-recheck-") as temp:
        for name in ("training-1", "training-2", "training-3"):
            output = Path(temp) / f"{name}.tsv"
            raw = BASELINE_DIR / f"{name}.f32"
            elapsed = _replay(build_dir / "replay", raw, baseline["recordings"][name]["rate"], output)
            current, historical = _read_frames(output), _read_frames(BASELINE_DIR / f"{name}.tsv")
            assert len(current) == len(historical)
            timed = {"wall_ms", "cpu_ms", "rss_kb"}
            assert all(
                {key: row[key] for key in row if key not in timed}
                == {key: row[key] for key in old if key not in timed}
                for row, old in zip(current, historical)
            ), f"Current primary output changed for {name}"
            results[name] = dict(
                frames=len(current), latency=_latency(current), replay_seconds=round(elapsed, 6),
                output_fields_match=True,
            )
            print(name, json.dumps(results[name]), flush=True)
    report = dict(
        source_tree=build["inputs"]["source_tree"],
        primary_binary_sha256=build["binary_sha256"],
        recordings=results,
        scope="Current verified-primary analyzer replayed during the standalone Basic Pitch session; output note fields match the frozen baseline, while CPU and wall timing were remeasured contemporaneously with the candidate screen.",
    )
    with Store() as store:
        store.evidence("temporal-duration-baseline-recheck", "diagnostic", report)
    print(json.dumps(dict(recordings=results), indent=2), flush=True)


def reconcile_latency():
    plan = read_plan()
    with Store() as store:
        report = _payload(store, "temporal-duration-exploration")
        recheck = _payload(store, "temporal-duration-baseline-recheck")
    assert report["plan_sha256"] == plan["plan_sha256"]
    assert recheck["source_tree"] == report["baseline_source_tree"] == plan["source_tree"]
    for candidate in report["recordings"].values():
        for recording_id, metrics in candidate["recordings"].items():
            metrics["baseline_latency"] = recheck["recordings"][recording_id]["latency"]
        candidate["passed"] = (
            all(_passes_record(metrics) for metrics in candidate["recordings"].values())
            and sum(_useful_gain(metrics) for metrics in candidate["recordings"].values()) >= 2
        )
    report["eligible_candidates"] = [
        name for name, candidate in report["recordings"].items() if candidate["passed"]
    ]
    report["decision"] = "calibration_required" if report["eligible_candidates"] else "cancel_no_training_candidate"
    report["latency_reference"] = "Current-primary baseline replayed with the same standalone process active; frozen note fields matched exactly."
    with Store() as store:
        store.evidence("temporal-duration-exploration", "development", report)
    print(json.dumps({"eligible_candidates": report["eligible_candidates"], "decision": report["decision"]}, indent=2), flush=True)


def _selected_candidate(plan):
    with Store() as store:
        exploration = _payload(store, "temporal-duration-exploration")
    assert exploration["plan_sha256"] == plan["plan_sha256"]
    if not exploration["eligible_candidates"]:
        return None
    return exploration["eligible_candidates"][0]


def calibrate():
    plan = read_plan()
    candidate_id = _selected_candidate(plan)
    if candidate_id is None:
        report = dict(plan_sha256=plan["plan_sha256"], passed=False, decision="cancel_no_training_candidate")
        with Store() as store:
            store.evidence("temporal-duration-calibration", "validation", report)
        print(json.dumps(report), flush=True)
        return
    baseline = json.loads(BASELINE_REPORT.read_text())
    sample = next(item for item in baseline["selection"] if item["id"] == "training-4")
    variant = next(item for item in VARIANTS if item["id"] == candidate_id)
    build_dir, build = primary_build()
    with tempfile.TemporaryDirectory(prefix="duration-calibration-") as temp:
        binary = _compile_variant(build_dir, Path(temp), variant["release_seconds"], variant["attack_confirm_frames"])
        output = Path(temp) / "training-4.tsv"
        raw = BASELINE_DIR / "training-4.f32"
        rate = baseline["recordings"]["training-4"]["rate"]
        elapsed = _replay(binary, raw, rate, output)
        metrics = _comparison(
            _read_frames(BASELINE_DIR / "training-4.tsv"), _read_frames(output),
            ROOT / sample["midi"], rate, 0.0, elapsed,
        )
        result = dict(
            plan_sha256=plan["plan_sha256"], candidate_id=candidate_id, variant=variant,
            binary_sha256=digest(binary), metrics=metrics,
            passed=_passes_record(metrics) and _useful_gain(metrics),
            decision="heldout_required" if _passes_record(metrics) and _useful_gain(metrics) else "cancel_calibration_failed",
        )
        with Store() as store:
            with store.connection:
                result["output_payload"] = store.put(output.read_bytes())
            store.evidence("temporal-duration-calibration", "validation", result)
    print(json.dumps({key: value for key, value in result.items() if key != "output_payload"}, indent=2), flush=True)


def qualify():
    plan = read_plan()
    with Store() as store:
        calibration = _payload(store, "temporal-duration-calibration")
        prepared = _payload(store, "temporal-duration-prepared")
    assert calibration["plan_sha256"] == plan["plan_sha256"]
    if not calibration["passed"]:
        print(json.dumps(dict(decision="cancel_calibration_failed", heldout_replays=0)), flush=True)
        return
    variant = calibration["variant"]
    build_dir, build = primary_build()
    baseline_binary = build_dir / "replay"
    results = {}
    with tempfile.TemporaryDirectory(prefix="duration-heldout-") as temp:
        work = Path(temp)
        candidate = _compile_variant(build_dir, work / "candidate", variant["release_seconds"], variant["attack_confirm_frames"])
        for sample in plan["recordings"]:
            name = sample["id"]
            raw = ROOT / prepared["recordings"][name]["path"]
            assert digest(raw) == prepared["recordings"][name]["sha256"]
            rate = wave.open(str(ROOT / sample["audio"]), "rb").getframerate()
            baseline_path, candidate_path = work / f"{name}-baseline.tsv", work / f"{name}-candidate.tsv"
            base_elapsed = _replay(baseline_binary, raw, rate, baseline_path)
            candidate_elapsed = _replay(candidate, raw, rate, candidate_path)
            metrics = _comparison(
                _read_frames(baseline_path), _read_frames(candidate_path), ROOT / sample["midi"], rate,
                base_elapsed, candidate_elapsed,
            )
            results[name] = dict(metrics=metrics, sample=sample)
            print(name, json.dumps(metrics), flush=True)
        useful = sum(_useful_gain(item["metrics"]) for item in results.values()) >= 2
        passed = useful and all(_passes_record(item["metrics"]) for item in results.values())
        report = dict(
            plan_sha256=plan["plan_sha256"], candidate_id=calibration["candidate_id"], variant=variant,
            primary_binary_sha256=build["binary_sha256"], recordings=results,
            passed=passed, decision="promote_candidate" if passed else "cancel_heldout_failed",
            scope=plan["scope"],
        )
        with Store() as store:
            store.evidence("temporal-duration-heldout", "validation", report)
    print(json.dumps(dict(passed=passed, decision=report["decision"])), flush=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=("plan", "freeze", "explore", "recheck-baseline", "reconcile-latency", "calibrate", "qualify"))
    mode = parser.parse_args().mode
    if mode == "plan":
        print(json.dumps(make_plan(), indent=2), flush=True)
    elif mode == "freeze":
        print(json.dumps(freeze_audio(), indent=2), flush=True)
    elif mode == "explore":
        explore()
    elif mode == "recheck-baseline":
        recheck_baseline()
    elif mode == "reconcile-latency":
        reconcile_latency()
    elif mode == "calibrate":
        calibrate()
    else:
        qualify()


if __name__ == "__main__":
    main()
