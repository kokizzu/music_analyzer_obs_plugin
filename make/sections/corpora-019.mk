

.PHONY: inspect-idmt-bass-recording-017
inspect-idmt-bass-recording-017:
	@python3 scripts/inspect_idmt_bass_recording_017.py

.PHONY: stage-idmt-bass-single-track-fixture show-staged-idmt-bass-single-track-fixture commit-and-push-idmt-bass-single-track-fixture
stage-idmt-bass-single-track-fixture:
	@python3 scripts/stage_idmt_bass_single_track_fixture.py

show-staged-idmt-bass-single-track-fixture:
	@python3 scripts/show_staged_idmt_bass_single_track_fixture.py

commit-and-push-idmt-bass-single-track-fixture:
	@python3 scripts/commit_and_push_idmt_bass_single_track_fixture.py

.PHONY: inspect-bass-note-path
inspect-bass-note-path:
	@python3 scripts/inspect_bass_note_path.py
.PHONY: status-real-note-sample-test
status-real-note-sample-test:
	@python3 scripts/status_real_note_sample_test.py

.PHONY: inspect-real-note-sample-test
inspect-real-note-sample-test:
	@python3 scripts/inspect_real_note_sample_test.py

.PHONY: summarize-real-note-sample-shards
summarize-real-note-sample-shards:
	@python3 scripts/summarize_real_note_sample_shards.py

.PHONY: inspect-real-note-shard-output
inspect-real-note-shard-output:
	@python3 scripts/inspect_real_note_shard_output.py

.PHONY: inspect-bass-natural-harmonic-path
inspect-bass-natural-harmonic-path:
	@python3 scripts/inspect_bass_natural_harmonic_path.py

.PHONY: inspect-idmt-bass-debug-target
inspect-idmt-bass-debug-target:
	@python3 scripts/inspect_idmt_bass_debug_target.py

.PHONY: status-idmt-bass-debug
status-idmt-bass-debug:
	@python3 scripts/status_idmt_bass_debug.py

.PHONY: plan-clean-idmt-bass-single-track-fixture-tmp clean-idmt-bass-single-track-fixture-tmp
plan-clean-idmt-bass-single-track-fixture-tmp:
	@python3 scripts/clean_idmt_bass_single_track_fixture_tmp.py plan

clean-idmt-bass-single-track-fixture-tmp:
	@python3 scripts/clean_idmt_bass_single_track_fixture_tmp.py apply

.PHONY: inspect-fret-zealot-settle-change
inspect-fret-zealot-settle-change:
	@python3 scripts/inspect_fret_zealot_settle_change.py

.PHONY: inspect-fret-zealot-auto-scheduler
inspect-fret-zealot-auto-scheduler:
	@python3 scripts/inspect_fret_zealot_auto_scheduler.py

.PHONY: test-fret-zealot-initial-auto-scale
test-fret-zealot-initial-auto-scale: tests/test_fret_zealot_initial_auto_scale.py
	@python3 tests/test_fret_zealot_initial_auto_scale.py

.PHONY: evaluate-guitarset-extension-promotion
evaluate-guitarset-extension-promotion: scripts/evaluate_guitarset_extension_promotion.py
	@python3 scripts/evaluate_guitarset_extension_promotion.py

.PHONY: inspect-chord-label-parsers
inspect-chord-label-parsers: scripts/inspect_chord_label_parsers.py
	@python3 scripts/inspect_chord_label_parsers.py

.PHONY: inspect-guitar-same-root-alias-guard
inspect-guitar-same-root-alias-guard: scripts/inspect_guitar_same_root_alias_guard.py
	@python3 scripts/inspect_guitar_same_root_alias_guard.py

NSYNTH_SPLIT ?= test
.PHONY: plan-nsynth-acoustic-bass-fixture prepare-nsynth-acoustic-bass-fixture quarantine-nsynth-acoustic-bass-fixture plan-nsynth-acoustic-bass-valid-fixture prepare-nsynth-acoustic-bass-valid-fixture quarantine-nsynth-acoustic-bass-valid-fixture plan-nsynth-acoustic-bass-train-fixture prepare-nsynth-acoustic-bass-train-fixture
plan-nsynth-acoustic-bass-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="$(NSYNTH_SPLIT)" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py plan

prepare-nsynth-acoustic-bass-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="$(NSYNTH_SPLIT)" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py apply

quarantine-nsynth-acoustic-bass-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="$(NSYNTH_SPLIT)" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py quarantine

plan-nsynth-acoustic-bass-valid-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="valid" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py plan

prepare-nsynth-acoustic-bass-valid-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="valid" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py apply

quarantine-nsynth-acoustic-bass-valid-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="valid" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py quarantine

plan-nsynth-acoustic-bass-train-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="train" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py plan

prepare-nsynth-acoustic-bass-train-fixture: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="train" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py apply

.PHONY: inspect-nsynth-acoustic-bass-importer
inspect-nsynth-acoustic-bass-importer: scripts/inspect_nsynth_fixture_importer.py
	@python3 scripts/inspect_nsynth_fixture_importer.py

.PHONY: probe-nsynth-acoustic-bass-valid-range
probe-nsynth-acoustic-bass-valid-range: scripts/prepare_nsynth_acoustic_bass_fixture.py
	@NSYNTH_SPLIT="valid" python3 scripts/prepare_nsynth_acoustic_bass_fixture.py probe

.PHONY: plan-stage-fret-zealot-frame-settle stage-fret-zealot-frame-settle
plan-stage-fret-zealot-frame-settle:
	@python3 scripts/stage_fret_zealot_frame_settle.py plan

stage-fret-zealot-frame-settle:
	@python3 scripts/stage_fret_zealot_frame_settle.py apply

.PHONY: commit-fret-zealot-frame-settle
commit-fret-zealot-frame-settle:
	@python3 scripts/commit_fret_zealot_frame_settle.py

.PHONY: evaluate-ambiguous-display-recovery
evaluate-ambiguous-display-recovery:
	@python3 scripts/evaluate_ambiguous_display_recovery.py

.PHONY: inspect-full-mix-display-mirror-support
inspect-full-mix-display-mirror-support:
	@python3 scripts/inspect_full_mix_display_mirror_support.py

.PHONY: inspect-shared-note-cases
inspect-shared-note-cases:
	@python3 scripts/inspect_shared_note_cases.py

.PHONY: check-real-note-guitar-full-mix-recall
check-real-note-guitar-full-mix-recall:
	@python3 scripts/check_real_note_guitar_full_mix_recall.py

.PHONY: test-ambiguous-display-recovery
test-ambiguous-display-recovery: analyze-real-note-attributes tests/test_ambiguous_display_recovery.py
	@python3 tests/test_ambiguous_display_recovery.py

.PHONY: test-high-soprano-vocal-mirror
test-high-soprano-vocal-mirror: tests/test_high_soprano_vocal_mirror.py
	$(PYTHON) tests/test_high_soprano_vocal_mirror.py

.PHONY: inspect-high-soprano-vocal-mirror-change
inspect-high-soprano-vocal-mirror-change: scripts/inspect_high_soprano_vocal_mirror_change.py
	$(PYTHON) scripts/inspect_high_soprano_vocal_mirror_change.py

.PHONY: summarize-high-soprano-vocal-mirror-result
summarize-high-soprano-vocal-mirror-result: scripts/summarize_high_soprano_mirror_result.py
	$(PYTHON) scripts/summarize_high_soprano_mirror_result.py
.PHONY: stage-high-soprano-vocal-mirror
stage-high-soprano-vocal-mirror: scripts/stage_high_soprano_vocal_mirror.py
	$(PYTHON) scripts/stage_high_soprano_vocal_mirror.py
.PHONY: commit-high-soprano-vocal-mirror
commit-high-soprano-vocal-mirror: scripts/commit_high_soprano_vocal_mirror.py
	$(PYTHON) scripts/commit_high_soprano_vocal_mirror.py

.PHONY: plan-stage-ambiguous-display-recovery stage-ambiguous-display-recovery commit-ambiguous-display-recovery
plan-stage-ambiguous-display-recovery:
	@python3 scripts/stage_ambiguous_display_recovery.py plan

stage-ambiguous-display-recovery:
	@python3 scripts/stage_ambiguous_display_recovery.py apply

commit-ambiguous-display-recovery:
	@python3 scripts/commit_ambiguous_display_recovery.py
plan-code-baseline-commit:
	python3 scripts/manage_code_baseline_commit.py plan

stage-code-baseline-commit:
	python3 scripts/manage_code_baseline_commit.py stage

unstage-code-baseline-commit:
	python3 scripts/unstage_code_baseline_commit.py

commit-code-baseline:
	python3 scripts/manage_code_baseline_commit.py commit

verify-code-baseline-commit:
	python3 scripts/manage_code_baseline_commit.py verify

push-code-baseline:
	python3 scripts/manage_code_baseline_commit.py push

report-instrument-sample-storage:
	python3 scripts/report_instrument_sample_storage.py

plan-sneakybass-fixture:
	$(PYTHON) scripts/prepare_sneakybass_fixture.py plan --store "$(INSTRUMENT_SAMPLE_STORE)"

prepare-sneakybass-fixture:
	$(PYTHON) scripts/prepare_sneakybass_fixture.py apply --store "$(INSTRUMENT_SAMPLE_STORE)"

verify-sneakybass-fixture:
	$(PYTHON) scripts/prepare_sneakybass_fixture.py verify --store "$(INSTRUMENT_SAMPLE_STORE)"

analyze-sneakybass-fixture: build/analyzer_instrument_samples verify-sneakybass-fixture
	$(PYTHON) scripts/run_sneakybass_fixture_audit.py --binary "$(BUILD_DIR)/analyzer_instrument_samples" --fixture-root "$(INSTRUMENT_SAMPLE_STORE)/real-fixtures/sneakybass" --log "$(BUILD_DIR)/sneakybass_fixture_audit.log" --attributes "$(BUILD_DIR)/sneakybass_fixture_attributes.tsv" --jobs "$(PARALLEL_TEST_JOBS)" --source-name "$(SNEAKYBASS_SOURCE_NAME)"

analyze-sneakybass-fixture-regular-bass: build/analyzer_instrument_samples verify-sneakybass-fixture
	$(PYTHON) scripts/run_sneakybass_fixture_audit.py --binary "$(BUILD_DIR)/analyzer_instrument_samples" --fixture-root "$(INSTRUMENT_SAMPLE_STORE)/real-fixtures/sneakybass" --log "$(BUILD_DIR)/sneakybass_fixture_regular_bass_audit.log" --attributes "$(BUILD_DIR)/sneakybass_fixture_regular_bass_attributes.tsv" --jobs "$(PARALLEL_TEST_JOBS)" --source-name "bass"
