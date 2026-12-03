

.PHONY: status-guitarset-miss-analysis
status-guitarset-miss-analysis:
	python3 scripts/status_guitarset_miss_analysis.py

.PHONY: summarize-latest-guitarset-miss-run
summarize-latest-guitarset-miss-run:
	python3 scripts/summarize_latest_guitarset_miss_run.py

.PHONY: inspect-guitarset-basic-pitch-usage
inspect-guitarset-basic-pitch-usage:
	python3 scripts/inspect_guitarset_basic_pitch_usage.py

.PHONY: summarize-current-real-audio-fixture-coverage
summarize-current-real-audio-fixture-coverage:
	python3 scripts/summarize_current_real_audio_fixture_coverage.py

.PHONY: plan-idmt-bass-import
plan-idmt-bass-import:
	python3 scripts/plan_idmt_bass_import.py

.PHONY: import-idmt-bass-archive
import-idmt-bass-archive:
	python3 scripts/import_idmt_bass_archive.py

.PHONY: inspect-idmt-bass-layout
inspect-idmt-bass-layout:
	python3 scripts/inspect_idmt_bass_layout.py

.PHONY: status-idmt-bass-import
status-idmt-bass-import:
	python3 scripts/status_idmt_bass_import.py

.PHONY: stop-idmt-bass-import
stop-idmt-bass-import:
	python3 scripts/stop_idmt_bass_import.py

.PHONY: import-idmt-bass-single-track-archive
import-idmt-bass-single-track-archive:
	python3 scripts/import_idmt_bass_single_track_archive.py

.PHONY: inspect-idmt-bass-single-track-layout
inspect-idmt-bass-single-track-layout:
	python3 scripts/inspect_idmt_bass_single_track_layout.py

.PHONY: collect-mir1k-clean-vocal-attributes
collect-mir1k-clean-vocal-attributes:
	python3 scripts/run_mir1k_vocal_fixture_test.py --full-mix --attributes

.PHONY: summarize-mir1k-clean-vocal-attributes
summarize-mir1k-clean-vocal-attributes:
	python3 scripts/summarize_mir1k_vocal_attributes.py

.PHONY: inspect-full-mix-owner-scoring
inspect-full-mix-owner-scoring:
	python3 scripts/inspect_full_mix_owner_scoring.py

.PHONY: collect-real-note-full-mix-attributes
collect-real-note-full-mix-attributes:
	python3 scripts/collect_real_note_full_mix_attributes.py

.PHONY: summarize-real-note-full-mix-attributes
summarize-real-note-full-mix-attributes:
	python3 scripts/summarize_real_note_full_mix_attributes.py

.PHONY: status-real-note-full-mix-attribute-collection
status-real-note-full-mix-attribute-collection:
	python3 scripts/status_real_note_full_mix_attribute_collection.py

.PHONY: compare-mir1k-vocal-feature-distributions
compare-mir1k-vocal-feature-distributions:
	python3 scripts/compare_mir1k_vocal_feature_distributions.py

.PHONY: evaluate-mir1k-vocal-recovery-rules
evaluate-mir1k-vocal-recovery-rules:
	python3 scripts/evaluate_mir1k_vocal_recovery_rules.py

.PHONY: plan-mir1k-vocal-test-fixtures
inspect-mir1k-vocal-fixture-pipeline:
	python3 scripts/inspect_mir1k_vocal_fixture_pipeline.py

.PHONY: inspect-mir1k-vocal-fixture-pipeline
plan-mir1k-vocal-test-fixtures:
	python3 scripts/sync_mir1k_vocal_test_fixtures.py plan

.PHONY: apply-mir1k-vocal-test-fixtures
apply-mir1k-vocal-test-fixtures:
	python3 scripts/sync_mir1k_vocal_test_fixtures.py apply

.PHONY: test-mir1k-vocal-full-mix
test-mir1k-vocal-full-mix: $(BUILD_DIR)/analyzer_real_note_samples tests/fixtures/mir1k_clean_vocals/manifest.tsv scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_mir1k_vocal_full_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES=221 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="tests/fixtures/mir1k_clean_vocals" MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=221 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=70 $(BUILD_DIR)/analyzer_real_note_samples
.PHONY: stage-mir1k-vocal-fixture-gate
stage-mir1k-vocal-fixture-gate: scripts/stage_mir1k_vocal_fixture_gate.py
	python3 scripts/stage_mir1k_vocal_fixture_gate.py
.PHONY: commit-mir1k-vocal-fixture-gate
commit-mir1k-vocal-fixture-gate: scripts/commit_mir1k_vocal_fixture_gate.py
	python3 scripts/commit_mir1k_vocal_fixture_gate.py

MIR1K_VOCAL_ATTRIBUTE_TSV ?= $(BUILD_DIR)/mir1k_vocal_full_mix_attributes.tsv
.PHONY: collect-mir1k-vocal-full-mix-attributes
collect-mir1k-vocal-full-mix-attributes: $(BUILD_DIR)/analyzer_real_note_samples tests/fixtures/mir1k_clean_vocals/manifest.tsv scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_mir1k_vocal_full_mix_attributes env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES=221 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="tests/fixtures/mir1k_clean_vocals" MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=221 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(MIR1K_VOCAL_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples
	@printf '%s\n' "attribute TSV: $(MIR1K_VOCAL_ATTRIBUTE_TSV)"

.PHONY: summarize-mir1k-vocal-ownership
summarize-mir1k-vocal-ownership: $(MIR1K_VOCAL_ATTRIBUTE_TSV) build/real_note_full_mix_attributes.tsv scripts/summarize_mir1k_vocal_ownership.py
	python3 scripts/summarize_mir1k_vocal_ownership.py

.PHONY: plan-clean-mir1k-vocal-test-fixture-stale
plan-clean-mir1k-vocal-test-fixture-stale:
	python3 scripts/clean_mir1k_vocal_test_fixture_stale.py plan

.PHONY: apply-clean-mir1k-vocal-test-fixture-stale
apply-clean-mir1k-vocal-test-fixture-stale:
	python3 scripts/clean_mir1k_vocal_test_fixture_stale.py apply

.PHONY: status-detection-data-worktree
status-detection-data-worktree:
	python3 scripts/status_detection_data_worktree.py

.PHONY: show-mir1k-makefile-blocks
show-mir1k-makefile-blocks:
	python3 scripts/show_mir1k_makefile_blocks.py
.PHONY: inspect-fret-zealot-scale-path
inspect-fret-zealot-scale-path:
	@python3 scripts/inspect_fret_zealot_scale_path.py

.PHONY: inspect-fret-zealot-controller
inspect-fret-zealot-controller:
	@python3 scripts/inspect_fret_zealot_controller.py

.PHONY: inspect-fret-zealot-callers
inspect-fret-zealot-callers:
	@python3 scripts/inspect_fret_zealot_callers.py

.PHONY: test-fret-zealot-frame-settle
test-fret-zealot-frame-settle:
	@python3 tests/check_fret_zealot_frame_settle.py

.PHONY: show-fret-zealot-worktree-diff
show-fret-zealot-worktree-diff:
	@python3 scripts/show_fret_zealot_worktree_diff.py

.PHONY: check-idmt-bass-single-track-setup
check-idmt-bass-single-track-setup:
	@python3 scripts/check_idmt_bass_single_track_setup.py

.PHONY: inspect-idmt-bass-single-track-importer
inspect-idmt-bass-single-track-importer:
	@python3 scripts/inspect_idmt_bass_single_track_importer.py

.PHONY: diagnose-idmt-bass-single-track-archive
diagnose-idmt-bass-single-track-archive:
	@python3 scripts/diagnose_idmt_bass_single_track_archive.py

.PHONY: status-idmt-bass-single-track-import
status-idmt-bass-single-track-import:
	@python3 scripts/status_idmt_bass_single_track_import.py

.PHONY: summarize-idmt-bass-single-track-annotations
summarize-idmt-bass-single-track-annotations:
	@python3 scripts/summarize_idmt_bass_single_track_annotations.py

.PHONY: inspect-real-note-fixture-pipeline
inspect-real-note-fixture-pipeline:
	@python3 scripts/inspect_real_note_fixture_pipeline.py

.PHONY: prepare-idmt-bass-single-track-fixture test-prepare-idmt-bass-single-track-fixture measure-idmt-bass-single-track test-idmt-bass-single-track
prepare-idmt-bass-single-track-fixture: import-idmt-bass-single-track-archive
	@python3 scripts/prepare_idmt_bass_single_track_fixture.py

test-prepare-idmt-bass-single-track-fixture: prepare-idmt-bass-single-track-fixture
	@python3 tests/test_prepare_idmt_bass_single_track_fixture.py

measure-idmt-bass-single-track: $(BUILD_DIR)/analyzer_real_note_samples test-prepare-idmt-bass-single-track-fixture
	@python3 scripts/run_idmt_bass_single_track_measurement.py

test-idmt-bass-single-track: $(BUILD_DIR)/analyzer_real_note_samples test-prepare-idmt-bass-single-track-fixture
	@python3 scripts/run_idmt_bass_single_track_measurement.py --min-recall 95

.PHONY: status-idmt-bass-single-track-measurement
status-idmt-bass-single-track-measurement:
	@python3 scripts/status_idmt_bass_single_track_measurement.py

.PHONY: summarize-idmt-bass-single-track-measurement
summarize-idmt-bass-single-track-measurement:
	@python3 scripts/summarize_idmt_bass_single_track_measurement.py

.PHONY: inspect-bass-tuning-detector
inspect-bass-tuning-detector:
	@python3 scripts/inspect_bass_tuning_detector.py

IDMT_BASS_SAMPLE_ID ?= idmt_bass_005_056
.PHONY: inspect-idmt-bass-sample-attributes
inspect-idmt-bass-sample-attributes:
	@python3 scripts/inspect_idmt_bass_sample_attributes.py --sample-id "$(IDMT_BASS_SAMPLE_ID)"

.PHONY: inspect-idmt-bass-high-register-attributes
inspect-idmt-bass-high-register-attributes:
	@python3 scripts/inspect_idmt_bass_sample_attributes.py --sample-id idmt_bass_017_004

.PHONY: debug-idmt-bass-single-track-sample
debug-idmt-bass-single-track-sample: $(BUILD_DIR)/analyzer_real_note_samples test-prepare-idmt-bass-single-track-fixture
	@python3 scripts/run_idmt_bass_single_track_measurement.py --debug-sample "$(IDMT_BASS_SAMPLE_ID)"

.PHONY: debug-idmt-bass-high-register-sample
debug-idmt-bass-high-register-sample: $(BUILD_DIR)/analyzer_real_note_samples test-prepare-idmt-bass-single-track-fixture
	@python3 scripts/run_idmt_bass_single_track_measurement.py --debug-sample idmt_bass_017_004
