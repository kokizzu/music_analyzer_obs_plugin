
ifneq ($(wildcard $(SCMS_DATASET_ATTRIBUTE_OUTPUT)),)
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_CANDIDATE_PATHS += $(SCMS_DATASET_ATTRIBUTE_OUTPUT)
endif
ifneq ($(wildcard $(KRAISLER_ATTRIBUTE_OUTPUT)),)
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_CANDIDATE_PATHS += $(KRAISLER_ATTRIBUTE_OUTPUT)
endif
ifneq ($(wildcard $(IRMAS_ATTRIBUTE_OUTPUT)),)
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_CANDIDATE_PATHS += $(IRMAS_ATTRIBUTE_OUTPUT)
endif
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_PROTECTED_PATHS := $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)
ifneq ($(wildcard $(KRAISLER_ATTRIBUTE_OUTPUT)),)
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_PROTECTED_PATHS += $(KRAISLER_ATTRIBUTE_OUTPUT)
endif
ifneq ($(wildcard $(IRMAS_ATTRIBUTE_OUTPUT)),)
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_PROTECTED_PATHS += $(IRMAS_ATTRIBUTE_OUTPUT)
endif
ifneq ($(wildcard $(VOCALSET_ARCHIVE)),)
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_PROTECTED_PATHS += $(VOCALSET_DETECTED_ATTRIBUTE_ROWS)
endif
ifneq ($(wildcard $(INSTRUMENT_DETECTED_ATTRIBUTE_ROWS)),)
DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_PROTECTED_PATHS += $(INSTRUMENT_DETECTED_ATTRIBUTE_ROWS)
endif
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS :=
ifneq ($(wildcard $(GUITAR_CHORD_MIX_MANIFEST)),)
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS += find-guitar-chord-mix-route-patterns
endif
ifneq ($(wildcard $(GUITAR_TECHS_CHORD_MANIFEST)),)
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS += find-guitar-techs-chord-route-patterns
endif
ifneq ($(wildcard $(EGFXSET_GUITAR_MANIFEST)),)
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS += find-egfxset-guitar-route-patterns
endif
ifneq ($(wildcard $(GAPS_GUITAR_MANIFEST)),)
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS += find-gaps-guitar-route-patterns
endif
ifneq ($(wildcard $(GAPS_GUITAR_FULL_MANIFEST)),)
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS += find-gaps-guitar-full-route-patterns
endif
ifneq ($(wildcard $(GUITARSET_MANIFEST)),)
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS += find-guitarset-route-patterns
endif
ifneq ($(wildcard $(GUITAR_TECHS_MUSIC_MANIFEST)),)
DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS += find-guitar-techs-music-route-patterns
endif
DETECTOR_REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS ?= $(DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_CANDIDATE_PATHS)
DETECTOR_REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS ?= $(DETECTOR_REAL_NOTE_PATTERN_OPTIONAL_PROTECTED_PATHS)
DETECTOR_IMPROVEMENT_ROUTE_SCAN_TARGETS := find-real-note-focused-row-confusion-patterns find-real-note-coverage-row-confusion-patterns find-real-note-focused-visual-row-confusion-patterns find-real-note-coverage-visual-row-confusion-patterns find-real-note-ownership-patterns evaluate-real-note-display-shadow-all evaluate-real-note-vocal-shadow-safety evaluate-real-note-vocal-display-fallback find-vocadito-full-mix-ownership-patterns find-vocadito-full-mix-broad-vocal-ownership-patterns find-vocadito-full-mix-visual-row-confusion-patterns $(DETECTOR_GUITAR_PATTERN_ROUTE_TARGETS) find-instrument-owner-patterns find-instrument-status-patterns find-drum-full-exact-attribute-patterns-cached
TEST_FIXTURE_PARALLEL_TARGETS := test-real-note-samples test-direct-fit-small-fixture test-synthsod-fixture test-prepared-multitrack-fixture test-multtipop-audio-root-fixture
SAMPLE_MANIFEST_SUMMARY_PATHS ?= $(sort $(wildcard $(BUILD_DIR)/*samples*/manifest.tsv $(BUILD_DIR)/*_samples/manifest.tsv $(BUILD_DIR)/*-manifest.tsv $(BUILD_DIR)/guitarset-manifest.tsv))
.PHONY: test-detector-samples test-detector-samples-full test-detector-samples-parallel test-detector-samples-full-parallel
.PHONY: summarize-sample-manifests test-sample-manifest-summary

ifneq ($(wildcard $(DRUM_SAMPLE_SOURCE_DIR)),)
test-drum-samples-optional: test-drum-samples-parallel
test-drum-samples-spread-optional: test-drum-samples-spread-parallel
test-drum-machine-samples-optional: test-drum-machine-samples-parallel
test-drum-samples-full-optional: test-drum-samples-full
test-drum-samples-full-parallel-optional: test-drum-samples-full-parallel
else
test-drum-samples-optional:
	printf '%s\n' "test-drum-samples: skipped; missing $(DRUM_SAMPLE_SOURCE_DIR)"
test-drum-samples-spread-optional:
	printf '%s\n' "test-drum-samples-spread: skipped; missing $(DRUM_SAMPLE_SOURCE_DIR)"
test-drum-machine-samples-optional:
	printf '%s\n' "test-drum-machine-samples: skipped; missing $(DRUM_SAMPLE_SOURCE_DIR)"
test-drum-samples-full-optional:
	printf '%s\n' "test-drum-samples-full: skipped; missing $(DRUM_SAMPLE_SOURCE_DIR)"
test-drum-samples-full-parallel-optional:
	printf '%s\n' "test-drum-samples-full-parallel: skipped; missing $(DRUM_SAMPLE_SOURCE_DIR)"
endif

ifneq ($(wildcard $(GOOD_SOUNDS_ARCHIVE)),)
test-good-sounds-samples-optional: test-good-sounds-samples-parallel
else
test-good-sounds-samples-optional:
	printf '%s\n' "test-good-sounds-samples: skipped; missing $(GOOD_SOUNDS_ARCHIVE)"
endif

ifneq ($(wildcard $(IDMT_BASS_LINES_ARCHIVE)),)
test-idmt-bass-lines-samples-optional: test-idmt-bass-lines-samples-parallel
else
test-idmt-bass-lines-samples-optional:
	printf '%s\n' "test-idmt-bass-lines-samples: skipped; missing $(IDMT_BASS_LINES_ARCHIVE)"
endif

ifneq ($(wildcard $(IDMT_GUITAR_ARCHIVE)),)
test-idmt-guitar-samples-optional: test-idmt-guitar-samples-parallel
else
test-idmt-guitar-samples-optional:
	printf '%s\n' "test-idmt-guitar-samples: skipped; missing $(IDMT_GUITAR_ARCHIVE)"
endif

ifneq ($(wildcard $(MEDLEY_SOLOS_ARCHIVE)),)
test-medley-solos-samples-optional: test-medley-solos-samples-parallel
else
test-medley-solos-samples-optional:
	printf '%s\n' "test-medley-solos-samples: skipped; missing $(MEDLEY_SOLOS_ARCHIVE)"
endif

ifneq ($(wildcard $(MAPS_PIANO_ARCHIVE)),)
test-maps-piano-samples-optional: test-maps-piano-samples-parallel
test-maps-piano-note-samples-optional: test-maps-piano-note-samples-parallel
else
test-maps-piano-samples-optional:
	printf '%s\n' "test-maps-piano-samples: skipped; missing $(MAPS_PIANO_ARCHIVE)"
test-maps-piano-note-samples-optional:
	printf '%s\n' "test-maps-piano-note-samples: skipped; missing $(MAPS_PIANO_ARCHIVE)"
endif

ifneq ($(or $(BACH10_MF0_SYNTH_SOURCE_ROOT),$(wildcard $(BACH10_MF0_SYNTH_ARCHIVE))),)
test-bach10-mf0-synth-samples-optional: test-bach10-mf0-synth-samples-parallel
else
test-bach10-mf0-synth-samples-optional:
	printf '%s\n' "test-bach10-mf0-synth-samples: skipped; missing $(BACH10_MF0_SYNTH_ARCHIVE)"
endif

ifneq ($(wildcard $(VOCALSET_ARCHIVE)),)
test-vocalset-samples-optional: test-vocalset-samples-parallel
test-vocalset-samples-full-mix-optional: test-vocalset-samples-full-mix-parallel
else
test-vocalset-samples-optional:
	printf '%s\n' "test-vocalset-samples: skipped; missing $(VOCALSET_ARCHIVE)"
test-vocalset-samples-full-mix-optional:
	printf '%s\n' "test-vocalset-samples-full-mix: skipped; missing $(VOCALSET_ARCHIVE)"
endif

test-drum-real-world-samples-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) drum_real_world_samples_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(DRUM_REAL_WORLD_SAMPLE_TARGETS)

test-drum-real-world-samples-full-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) drum_real_world_samples_full_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(DRUM_REAL_WORLD_SAMPLE_FULL_TARGETS)

test-real-world-samples-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) real_world_samples_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(REAL_WORLD_SAMPLE_TARGETS)

test-real-world-samples-full-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) real_world_samples_full_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(REAL_WORLD_SAMPLE_FULL_TARGETS)

test-detector-samples-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) detector_samples_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(DETECTOR_SAMPLE_REGRESSION_TARGETS)

test-detector-samples: test-detector-samples-parallel

test-detector-samples-full-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) detector_samples_full_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(DETECTOR_SAMPLE_FULL_REGRESSION_TARGETS)

test-detector-samples-full: test-detector-samples-full-parallel

test-fixtures-parallel: $(BUILD_DIR)/analyzer_real_note_samples $(BUILD_DIR)/analyzer_urmp $(BUILD_DIR)/analyzer_musicnet $(BUILD_DIR)/analyzer_multtipop scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) test_fixtures_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(TEST_FIXTURE_PARALLEL_TARGETS)

test-fixtures-parallel-isolated: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) test_fixtures_parallel_isolated $(MAKE) REAL_GOAL_FIXTURE_DIR="$(REAL_GOAL_PARALLEL_FIXTURE_DIR)" test-fixtures-parallel

test-drum-real-world-samples: scripts/run_with_duration.sh
	+$(MAKE) test-drum-real-world-samples-parallel

test-drum-real-world-samples-full: scripts/run_with_duration.sh
	+$(MAKE) test-drum-real-world-samples-full-parallel

test-real-world-samples: scripts/run_with_duration.sh
	+$(MAKE) test-real-world-samples-parallel

test-configured-real-world-samples: tests/run_real_goal_gate.py
	+$(PYTHON) tests/run_real_goal_gate.py optional-20 "$(MAKE)" $(REAL_GOAL_MAKE_JOBS)

test-real-world-samples-full: scripts/run_with_duration.sh
	+$(MAKE) test-real-world-samples-full-parallel
