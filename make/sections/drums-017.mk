
ANALYSIS_SCRIPT_TEST_TARGETS += test-sample-manifest-summary
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-drum-candidate-rows
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-real-note-candidate-rows
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-detector-coverage-candidates test-compare-drum-primary-scores
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-good-sounds-archive-coverage
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-polyphonic-candidate-capacity test-inspect-harmonic-product-octave-evidence test-detection-accuracy-report test-summarize-isolated-guitar-visual
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-tempo-candidate-feasibility
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-urmp-bass-timing
ANALYSIS_SCRIPT_TEST_TARGETS += test-search-egmd-false-positive-caps
ANALYSIS_SCRIPT_TEST_TARGETS += test-audit-drum-false-positive-caps
ANALYSIS_SCRIPT_TEST_TARGETS += test-audit-drum-false-positive-contexts
ANALYSIS_SCRIPT_TEST_TARGETS += test-audit-chord-primary-components

test-drum-sample-shard-check: tests/test_check_drum_sample_shards.py scripts/check_drum_sample_shards.py
	$(PYTHON) tests/test_check_drum_sample_shards.py

test-maps-piano-attribute-summary: tests/test_analyze_maps_piano_attributes.py scripts/analyze_maps_piano_attributes.py
	$(PYTHON) tests/test_analyze_maps_piano_attributes.py

test-instrument-family-attribute-summary: tests/test_summarize_instrument_family_attributes.py scripts/summarize_instrument_family_attributes.py
	$(PYTHON) tests/test_summarize_instrument_family_attributes.py

test-inspect-drum-candidate-rows: tests/test_inspect_drum_candidate_rows.py scripts/inspect_drum_candidate_rows.py
	$(PYTHON) tests/test_inspect_drum_candidate_rows.py

test-inspect-real-note-candidate-rows: tests/test_inspect_real_note_candidate_rows.py scripts/inspect_real_note_candidate_rows.py
	$(PYTHON) tests/test_inspect_real_note_candidate_rows.py

test-inspect-detector-coverage-candidates: tests/test_inspect_detector_coverage_candidates.py scripts/inspect_detector_coverage_candidates.py scripts/inspect_real_note_candidate_rows.py
	$(PYTHON) tests/test_inspect_detector_coverage_candidates.py

test-inspect-good-sounds-archive-coverage: tests/test_inspect_good_sounds_archive_coverage.py scripts/inspect_good_sounds_archive_coverage.py scripts/prepare_good_sounds_samples.py
	$(PYTHON) tests/test_inspect_good_sounds_archive_coverage.py

test-egmd-shard-check: tests/test_check_egmd_shards.py scripts/check_egmd_shards.py
	$(PYTHON) tests/test_check_egmd_shards.py

test-maestro-shard-check: tests/test_check_maestro_shards.py scripts/check_maestro_shards.py
	$(PYTHON) tests/test_check_maestro_shards.py

test-instrument-family-shard-check: tests/test_check_instrument_family_shards.py scripts/check_instrument_family_shards.py
	$(PYTHON) tests/test_check_instrument_family_shards.py

test-musicnet-shard-check: tests/test_check_musicnet_shards.py scripts/check_musicnet_shards.py
	$(PYTHON) tests/test_check_musicnet_shards.py

test-real-note-full-mix-shard-check: tests/test_check_real_note_full_mix_shards.py scripts/check_real_note_full_mix_shards.py
	$(PYTHON) tests/test_check_real_note_full_mix_shards.py

test-real-note-sample-shard-check: tests/test_check_real_note_sample_shards.py scripts/check_real_note_sample_shards.py
	$(PYTHON) tests/test_check_real_note_sample_shards.py

test-guitarset-shard-check: tests/test_check_guitarset_shards.py scripts/check_guitarset_shards.py
	$(PYTHON) tests/test_check_guitarset_shards.py

DRUM_PRIMARY_ROUTE_EXPECTED ?= hihat
DRUM_PRIMARY_ROUTE_PRIMARY ?= none
DRUM_PRIMARY_ROUTE_LIMIT ?= 5

.PHONY: inspect-drum-primary-route
inspect-drum-primary-route: $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv scripts/inspect_drum_primary_route.py
	$(PYTHON) scripts/inspect_drum_primary_route.py "$(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv" --expected "$(DRUM_PRIMARY_ROUTE_EXPECTED)" --primary "$(DRUM_PRIMARY_ROUTE_PRIMARY)" --limit "$(DRUM_PRIMARY_ROUTE_LIMIT)"

.PHONY: summarize-drum-primary-routes
summarize-drum-primary-routes: $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv scripts/summarize_drum_primary_routes.py
	$(PYTHON) scripts/summarize_drum_primary_routes.py "$(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv"

.PHONY: inspect-analyzer-ride-hihat
inspect-analyzer-ride-hihat: scripts/inspect_analyzer_section.py scripts/analyzer_source.py src/analyzer.cpp $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) scripts/inspect_analyzer_section.py --topic "ride_hihat"

.PHONY: inspect-fret-zealot
inspect-fret-zealot: scripts/inspect_fret_zealot.py
	$(PYTHON) scripts/inspect_fret_zealot.py

.PHONY: inspect-fret-zealot-packet
inspect-fret-zealot-packet: scripts/inspect_source_range.py src/fret_control.cpp
	$(PYTHON) scripts/inspect_source_range.py src/fret_control.cpp 390 500

.PHONY: inspect-fret-zealot-integration
inspect-fret-zealot-integration: scripts/inspect_fret_zealot_integration.py
	$(PYTHON) scripts/inspect_fret_zealot_integration.py

.PHONY: inspect-fret-zealot-frames
inspect-fret-zealot-frames: scripts/inspect_fret_zealot_frames.py android/app/src/main/java/dev/benalu/musicanalyzer/FretZealotSdkController.java
	$(PYTHON) scripts/inspect_fret_zealot_frames.py

.PHONY: inspect-fret-zealot-update-path
inspect-fret-zealot-update-path: scripts/inspect_source_range.py android/app/src/main/java/dev/benalu/musicanalyzer/FretZealotSdkController.java
	$(PYTHON) scripts/inspect_source_range.py android/app/src/main/java/dev/benalu/musicanalyzer/FretZealotSdkController.java 90 250

.PHONY: inspect-fret-zealot-android-tests
inspect-fret-zealot-android-tests: scripts/inspect_source_range.py tests/check_android_project.py
	$(PYTHON) scripts/inspect_source_range.py tests/check_android_project.py 1 90

.PHONY: test-fret-zealot-android-dispatch
test-fret-zealot-android-dispatch: tests/check_android_project.py
	$(PYTHON) tests/check_android_project.py

.PHONY: list-android-make-targets
list-android-make-targets: scripts/list_android_make_targets.py Makefile
	$(PYTHON) scripts/list_android_make_targets.py

.PHONY: inspect-android-native-cmake
inspect-android-native-cmake: scripts/inspect_source_range.py android/app/src/main/cpp/CMakeLists.txt
	$(PYTHON) scripts/inspect_source_range.py android/app/src/main/cpp/CMakeLists.txt 1 220

.PHONY: inspect-basic-pitch-android-guards
inspect-basic-pitch-android-guards: scripts/inspect_basic_pitch_android_guards.py
	$(PYTHON) scripts/inspect_basic_pitch_android_guards.py

.PHONY: inspect-basic-pitch-runtime
inspect-basic-pitch-runtime: scripts/inspect_source_range.py src/basic_pitch_onnx_runtime.cpp
	$(PYTHON) scripts/inspect_source_range.py src/basic_pitch_onnx_runtime.cpp 1 230

.PHONY: inspect-basic-pitch-runtime-header
inspect-basic-pitch-runtime-header: scripts/inspect_source_range.py src/basic_pitch_onnx_runtime.hpp
	$(PYTHON) scripts/inspect_source_range.py src/basic_pitch_onnx_runtime.hpp 1 180

.PHONY: repository-state
repository-state: scripts/report_repository_state.sh
	$(SHELL) scripts/report_repository_state.sh

.PHONY: report-analyzer-case-processes
report-analyzer-case-processes: scripts/report_analyzer_case_processes.sh
	$(SHELL) scripts/report_analyzer_case_processes.sh

.PHONY: report-drum-pattern-processes
report-drum-pattern-processes: scripts/report_drum_pattern_processes.sh
	$(SHELL) scripts/report_drum_pattern_processes.sh

.PHONY: report-egmd-processes
report-egmd-processes: scripts/report_egmd_processes.sh
	$(SHELL) scripts/report_egmd_processes.sh

.PHONY: wait-for-drum-pattern-processes
wait-for-drum-pattern-processes: scripts/wait_for_drum_pattern_processes.py
	$(PYTHON) scripts/wait_for_drum_pattern_processes.py

.PHONY: analyze-tom-snare-primary
analyze-tom-snare-primary: $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv scripts/analyze_tom_snare_primary.py
	$(PYTHON) scripts/analyze_tom_snare_primary.py

.PHONY: inspect-analyzer-tom-snare
inspect-analyzer-tom-snare: scripts/inspect_analyzer_section.py scripts/analyzer_source.py src/analyzer.cpp $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) scripts/inspect_analyzer_section.py --topic "tom_from_snare_primary_recovery"

.PHONY: analyze-hihat-none
analyze-hihat-none: $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv scripts/analyze_hihat_none.py
	$(PYTHON) scripts/analyze_hihat_none.py

.PHONY: inspect-drum-debug-flags
inspect-drum-debug-flags: scripts/inspect_analyzer_section.py src/analyzer.hpp
	$(PYTHON) scripts/inspect_analyzer_section.py --source src/analyzer.hpp --topic "DrumDebug"

.PHONY: inspect-analyzer-hihat-activation
inspect-analyzer-hihat-activation: scripts/inspect_analyzer_section.py scripts/analyzer_source.py src/analyzer.cpp $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) scripts/inspect_analyzer_section.py --topic "drum_level_[HiHat] ="

.PHONY: inspect-analyzer-hihat-caps
inspect-analyzer-hihat-caps: scripts/inspect_analyzer_section.py scripts/analyzer_source.py src/analyzer.cpp $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) scripts/inspect_analyzer_section.py --topic "cap_drum_level(HiHat"

.PHONY: inspect-analyzer-drum-activation-block
inspect-analyzer-drum-activation-block: scripts/inspect_source_range.py scripts/analyzer_source.py src/analyzer.cpp $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) scripts/inspect_source_range.py src/analyzer.cpp 31700 32200

.PHONY: inspect-analyzer-drum-transient
