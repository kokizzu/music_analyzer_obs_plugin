

.PHONY: inspect-makefile-drum-targets
inspect-makefile-drum-targets: scripts/inspect_analyzer_section.py
	@$(PYTHON) scripts/inspect_analyzer_section.py --source Makefile --topic "analyzer_drum_samples"

.PHONY: inspect-makefile-test-drum-targets
inspect-makefile-test-drum-targets: scripts/inspect_analyzer_section.py
	@$(PYTHON) scripts/inspect_analyzer_section.py --source Makefile --topic "test-drum-samples"

.PHONY: report-real-drum-test-status
report-real-drum-test-status: scripts/report_real_drum_test_status.py
	@$(PYTHON) scripts/report_real_drum_test_status.py

.PHONY: inspect-egmd-drum-debug-output
inspect-egmd-drum-debug-output: scripts/inspect_analyzer_section.py
	@$(PYTHON) scripts/inspect_analyzer_section.py --source tests/analyzer_egmd.cpp --topic "drum_debug_rule_flags"

.PHONY: report-dense-hihat-recovery
report-dense-hihat-recovery: scripts/report_dense_hihat_recovery.py
	@$(PYTHON) scripts/report_dense_hihat_recovery.py

.PHONY: measure-mdb-dense-hihat-recovery
measure-mdb-dense-hihat-recovery: $(BUILD_DIR)/analyzer_egmd prepare-mdb-drums-samples scripts/run_with_duration.sh scripts/report_dense_hihat_recovery.py
	$(RUN_WITH_DURATION) analyzer_mdb_dense_hihat_recovery env MUSIC_ANALYZER_EGMD_ROOT="$(MDB_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(MDB_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="80" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_ALL=1 $(BUILD_DIR)/analyzer_egmd > "$(BUILD_DIR)/mdb_dense_hihat_recovery.out" 2> "$(BUILD_DIR)/mdb_dense_hihat_recovery.log"
	@$(PYTHON) scripts/report_dense_hihat_recovery.py

.PHONY: inspect-hihat-test-diagnostics
inspect-hihat-test-diagnostics: scripts/inspect_hihat_test_diagnostics.py
	@$(PYTHON) scripts/inspect_hihat_test_diagnostics.py
.PHONY: inspect-real-note-harness
inspect-real-note-harness:
	python3 scripts/inspect_real_note_harness.py
.PHONY: analyze-real-note-ownership
analyze-real-note-ownership: build/analyzer_real_note_samples
	python3 scripts/analyze_real_note_ownership.py

.PHONY: report-real-note-ownership
report-real-note-ownership:
	python3 scripts/analyze_real_note_ownership.py --report

.PHONY: report-real-note-shard-errors
report-real-note-shard-errors:
	python3 scripts/analyze_real_note_ownership.py --shard-errors
.PHONY: debug-real-note-sample
debug-real-note-sample: build/analyzer_real_note_samples
	python3 scripts/debug_real_note_sample.py

.PHONY: debug-real-note-guitar-reference
debug-real-note-guitar-reference: build/analyzer_real_note_samples
	python3 scripts/debug_real_note_sample.py guitar_acoustic_010-046-025
.PHONY: inspect-full-mix-arbitration
inspect-full-mix-arbitration:
	python3 scripts/inspect_full_mix_arbitration.py
.PHONY: analyze-real-note-guitar-ownership
analyze-real-note-guitar-ownership: build/analyzer_real_note_samples
	python3 scripts/analyze_real_note_guitar_ownership.py
.PHONY: analyze-real-note-guitar-misses
analyze-real-note-guitar-misses: build/analyzer_real_note_samples
	python3 scripts/analyze_real_note_guitar_misses.py
.PHONY: test-real-note-guitar-full-mix-recall
test-real-note-guitar-full-mix-recall: analyze-real-note-guitar-misses
	python3 scripts/check_real_note_guitar_full_mix_recall.py
.PHONY: report-real-note-guitar-misses
report-real-note-guitar-misses:
	python3 scripts/analyze_real_note_guitar_misses.py --report
.PHONY: analyze-real-note-piano-guitar-routes
analyze-real-note-piano-guitar-routes: build/analyzer_real_note_samples
	python3 scripts/analyze_real_note_piano_guitar_routes.py
.PHONY: inspect-full-mix-guitar-row
inspect-full-mix-guitar-row:
	python3 scripts/inspect_full_mix_guitar_row.py
analyze-real-note-low-guitar-shapes:
	python3 scripts/analyze_real_note_low_guitar_shapes.py
report-low-guitar-shape-separation:
	python3 scripts/report_low_guitar_shape_separation.py
test-real-note-low-electronic-piano-guitar-shadow: build/analyzer_real_note_samples
	python3 scripts/check_real_note_low_electronic_piano_guitar_shadow.py
inspect-full-mix-ownership-classifier:
	python3 scripts/inspect_full_mix_ownership_classifier.py
report-piano-guitar-owner-aliases:
	python3 scripts/report_piano_guitar_owner_aliases.py
report-same-pitch-guitar-owner-separation:
	python3 scripts/report_same_pitch_guitar_owner_separation.py
list-fixture-import-tools:
	python3 scripts/list_fixture_import_tools.py
report-real-audio-fixture-coverage:
	python3 scripts/summarize_real_audio_fixture_coverage.py
report-guitarset-miss-process:
	python3 scripts/report_guitarset_miss_process.py
inspect-guitarset-chord-selection:
	python3 scripts/inspect_guitarset_chord_selection.py
guitarset-debug-windows: build/analyzer_guitarset
	python3 scripts/run_guitarset_debug_windows.py
report-guitarset-major-minor-debug:
	python3 scripts/report_guitarset_major_minor_debug.py

.PHONY: check-fret-zealot-auto-recovery
check-fret-zealot-auto-recovery:
	python3 scripts/check_fret_zealot_auto_recovery.py
.PHONY: stop-low-electronic-piano-guitar-shadow
stop-low-electronic-piano-guitar-shadow:
	python3 scripts/stop_low_electronic_piano_guitar_shadow.py
.PHONY: inspect-real-note-vocal-routes
inspect-real-note-vocal-routes:
	python3 scripts/inspect_real_note_vocal_routes.py
.PHONY: inspect-full-mix-vocal-scoring
inspect-full-mix-vocal-scoring:
	python3 scripts/inspect_full_mix_vocal_scoring.py
.PHONY: inspect-vocal-display-weight
inspect-vocal-display-weight:
	python3 scripts/inspect_vocal_display_weight.py
.PHONY: inspect-full-mix-debug-candidate
inspect-full-mix-debug-candidate:
	python3 scripts/inspect_full_mix_debug_candidate.py
.PHONY: inspect-real-note-debug-output
inspect-real-note-debug-output:
	python3 scripts/inspect_real_note_debug_output.py
.PHONY: collect-real-note-vocal-attributes
collect-real-note-vocal-attributes: build/analyzer_real_note_samples
	python3 scripts/collect_real_note_vocal_attributes.py
.PHONY: inspect-full-mix-vocal-profile
inspect-full-mix-vocal-profile:
	python3 scripts/inspect_full_mix_vocal_profile.py
.PHONY: inspect-vocal-row-population
inspect-vocal-row-population:
	python3 scripts/inspect_vocal_row_population.py
.PHONY: status-guitar-chord-primary-collection
status-guitar-chord-primary-collection:
	python3 scripts/status_guitar_chord_primary_collection.py
.PHONY: find-high-soprano-vocal-mirror-flag
find-high-soprano-vocal-mirror-flag:
	python3 scripts/find_high_soprano_vocal_mirror_flag.py
.PHONY: status-real-note-full-mix
status-real-note-full-mix:
	python3 scripts/status_real_note_full_mix.py
.PHONY: plan-mir1k-vocal-fixtures
plan-mir1k-vocal-fixtures:
	python3 scripts/plan_mir1k_vocal_fixtures.py
.PHONY: import-mir1k-vocal-archive
import-mir1k-vocal-archive:
	python3 scripts/import_mir1k_vocal_archive.py
.PHONY: status-mir1k-vocal-import
status-mir1k-vocal-import:
	python3 scripts/status_mir1k_vocal_import.py
.PHONY: inspect-mir1k-vocal-layout
inspect-mir1k-vocal-layout:
	python3 scripts/inspect_mir1k_vocal_layout.py

.PHONY: inspect-mir1k-vocal-pitch-labels
inspect-mir1k-vocal-pitch-labels:
	python3 scripts/inspect_mir1k_vocal_pitch_labels.py

.PHONY: inspect-real-note-sample-test-contract
inspect-real-note-sample-test-contract:
	python3 scripts/inspect_real_note_sample_test_contract.py

.PHONY: prepare-mir1k-vocal-fixtures
prepare-mir1k-vocal-fixtures:
	python3 scripts/prepare_mir1k_vocal_fixtures.py

.PHONY: test-mir1k-clean-vocal-fixtures
test-mir1k-clean-vocal-fixtures:
	python3 scripts/run_mir1k_vocal_fixture_test.py

.PHONY: test-mir1k-clean-vocal-fixtures-full-mix
test-mir1k-clean-vocal-fixtures-full-mix:
	python3 scripts/run_mir1k_vocal_fixture_test.py --full-mix

.PHONY: test-mir1k-vocal-mix-fixtures-full-mix
test-mir1k-vocal-mix-fixtures-full-mix:
	python3 scripts/run_mir1k_vocal_fixture_test.py --full-mix --mixed-fixtures

.PHONY: measure-mir1k-vocal-mix-fixtures-full-mix
measure-mir1k-vocal-mix-fixtures-full-mix:
	python3 scripts/run_mir1k_vocal_fixture_test.py --full-mix --mixed-fixtures --measure-only

.PHONY: probe-mir1k-vocal-linear-separation
probe-mir1k-vocal-linear-separation:
	python3 scripts/probe_mir1k_vocal_linear_separation.py

.PHONY: inspect-full-mix-ownership-application
inspect-full-mix-ownership-application:
	python3 scripts/inspect_full_mix_ownership_application.py

.PHONY: probe-mir1k-vocal-tree-separation
probe-mir1k-vocal-tree-separation:
	python3 scripts/probe_mir1k_vocal_tree_separation.py

.PHONY: stage-mir1k-vocal-fixture-commit
stage-mir1k-vocal-fixture-commit:
	python3 scripts/stage_mir1k_vocal_fixture_commit.py

.PHONY: commit-push-mir1k-vocal-fixture
commit-push-mir1k-vocal-fixture:
	python3 scripts/commit_push_mir1k_vocal_fixture.py

.PHONY: inspect-runtime-model-assets
inspect-runtime-model-assets:
	python3 scripts/inspect_runtime_model_assets.py

.PHONY: inspect-basic-pitch-vocal-fusion-contract
inspect-basic-pitch-vocal-fusion-contract:
	python3 scripts/inspect_basic_pitch_vocal_fusion_contract.py
