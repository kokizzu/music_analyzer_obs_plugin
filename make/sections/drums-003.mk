
STANDALONE_TEST_TARGETS := test-standalone-isolation test-standalone-cli-parser test-standalone-version-complete test-standalone-version-bass-guitar test-standalone-self-test-complete test-standalone-self-test-bass-guitar
.PHONY: $(STANDALONE_TEST_TARGETS)

test-standalone: android-check scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) test_standalone_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(STANDALONE_TEST_TARGETS)

test-standalone-isolation: tests/check_standalone_isolation.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) check_standalone_isolation $(PYTHON) tests/check_standalone_isolation.py

test-standalone-version-complete: $(STANDALONE_BIN) tests/check_standalone_version.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) check_standalone_version_complete $(PYTHON) tests/check_standalone_version.py $(STANDALONE_BIN)

test-standalone-version-bass-guitar: $(BASS_GUITAR_STANDALONE_BIN) tests/check_standalone_version.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) check_standalone_version_bass_guitar $(PYTHON) tests/check_standalone_version.py $(BASS_GUITAR_STANDALONE_BIN)

test-standalone-self-test-complete: $(STANDALONE_BIN) scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) standalone_self_test env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(STANDALONE_BIN) --self-test

test-standalone-self-test-bass-guitar: $(BASS_GUITAR_STANDALONE_BIN) scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) standalone_bass_guitar_self_test env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(BASS_GUITAR_STANDALONE_BIN) --self-test

profile-standalone: standalone scripts/profile_standalone.sh
	BUILD_DIR="$(BUILD_DIR)" $(SHELL) scripts/profile_standalone.sh

prepare-drum-samples: scripts/prepare_drum_samples.py | $(BUILD_DIR)
	DRUM_SAMPLE_SOURCE_DIR="$(DRUM_SAMPLE_SOURCE_DIR)" DRUM_SAMPLE_BUILD_DIR="$(DRUM_SAMPLE_BUILD_DIR)" DRUM_SAMPLE_LIMIT="$(DRUM_SAMPLE_LIMIT)" DRUM_SAMPLE_SELECTION="$(DRUM_SAMPLE_SELECTION)" DRUM_SAMPLE_SOURCE_FILTER="$(DRUM_SAMPLE_SOURCE_FILTER)" $(PYTHON) scripts/prepare_drum_samples.py --source "$(DRUM_SAMPLE_SOURCE_DIR)" --output "$(DRUM_SAMPLE_BUILD_DIR)" --limit-per-category "$(DRUM_SAMPLE_LIMIT)" --selection "$(DRUM_SAMPLE_SELECTION)" --source-filter "$(DRUM_SAMPLE_SOURCE_FILTER)" --unrar "$(UNRAR)"

# Independent CC0 TR-505 one-shots.  Keep both the source and the generated
# manifest in InstrumentSamples; build/ must not accumulate copied samples.
.PHONY: download-0x808-cc0-drum-samples prepare-0x808-rim-samples measure-0x808-rim-samples
download-0x808-cc0-drum-samples: scripts/download_0x808_cc0_drum_samples.sh
	$(SHELL) scripts/download_0x808_cc0_drum_samples.sh "$(ZEROX808_CC0_SOURCE_DIR)" "$(ZEROX808_CC0_REPOSITORY)"

prepare-0x808-rim-samples: download-0x808-cc0-drum-samples scripts/prepare_drum_samples.py
	+$(MAKE) prepare-drum-samples DRUM_SAMPLE_SOURCE_DIR="$(ZEROX808_CC0_SOURCE_DIR)/samples" DRUM_SAMPLE_BUILD_DIR="$(ZEROX808_RIM_SAMPLE_DIR)" DRUM_SAMPLE_LIMIT=32 DRUM_SAMPLE_SELECTION=spread

measure-0x808-rim-samples: $(BUILD_DIR)/analyzer_drum_samples prepare-0x808-rim-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_0x808_rim_samples env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(ZEROX808_RIM_SAMPLE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(ZEROX808_RIM_MEASUREMENT)" 2>&1

$(ZEROX808_RIM_PRIMARY_DEBUG_ERR): $(BUILD_DIR)/analyzer_drum_samples prepare-0x808-rim-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_0x808_rim_primary_debug env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY_LIMIT=32 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(ZEROX808_RIM_SAMPLE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(ZEROX808_RIM_PRIMARY_DEBUG_OUT)" 2> "$@"

$(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS): $(ZEROX808_RIM_PRIMARY_DEBUG_ERR) scripts/analyze_drum_primary_debug.py
	$(PYTHON) scripts/analyze_drum_primary_debug.py --dump-rows --include-debug-rows "$(ZEROX808_RIM_PRIMARY_DEBUG_ERR)" > "$@"

.PHONY: analyze-0x808-rim-primary-attributes
analyze-0x808-rim-primary-attributes: $(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS)
	@printf '%s\n' "0x808 Rim primary attribute TSV: $(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS)"

.PHONY: find-0x808-virtuosity-rim-primary-patterns
find-0x808-virtuosity-rim-primary-patterns: $(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS) $(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS) scripts/find_drum_attribute_patterns.py
	$(PYTHON) scripts/find_drum_attribute_patterns.py "$(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS)" "$(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" --route "rim->snare" --route "rim->crash" --min-positive-samples 2 --max-negative-samples 0 --max-new-active-samples 0 --max-primary-break-samples 0 --max-conditions 2 --beam-width 96 --require-positive-source 0x808_rim_primary_attribute_rows --require-positive-source virtuosity_drums_primary_attribute_rows --profile-fields 10 --show-near-misses 6 --jobs 1 > "$(ZEROX808_VIRTUOSITY_RIM_CANDIDATE_AUDIT)"
	@printf '%s\n' "0x808/Virtuosity Rim candidate audit: $(ZEROX808_VIRTUOSITY_RIM_CANDIDATE_AUDIT)"

.PHONY: evaluate-rim-primary-candidate
evaluate-rim-primary-candidate: $(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS) $(DRUM_PROTECTED_PRIMARY_ATTRIBUTE_INPUTS) scripts/evaluate_rim_primary_candidate.py
	$(PYTHON) scripts/evaluate_rim_primary_candidate.py "$(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS)" $(DRUM_PROTECTED_PRIMARY_ATTRIBUTE_INPUTS) > "$(RIM_PRIMARY_CANDIDATE_AUDIT)"
	@cat "$(RIM_PRIMARY_CANDIDATE_AUDIT)"

# Independently recorded CC0 acoustic rimshot/rim-click material. The archive
# and generated manifest remain in InstrumentSamples, so build/ only holds
# transient analysis logs.
.PHONY: download-unruly-drums-samples inspect-unruly-drums-rim-paths prepare-unruly-drums-rim-samples measure-unruly-drums-rim-samples analyze-unruly-drums-rim-primary find-unruly-cross-source-rim-primary-patterns evaluate-unruly-rim-primary-candidate
download-unruly-drums-samples: scripts/download_unruly_drums_samples.sh
	$(SHELL) scripts/download_unruly_drums_samples.sh "$(UNRULY_DRUMS_ARCHIVE)" "$(UNRULY_DRUMS_ARCHIVE_URL)" "$(UNRULY_DRUMS_DOWNLOAD_CHUNKS)"


inspect-unruly-drums-rim-paths: download-unruly-drums-samples scripts/inspect_unruly_drums_rim_paths.sh
	$(SHELL) scripts/inspect_unruly_drums_rim_paths.sh "$(UNRULY_DRUMS_ARCHIVE)"


prepare-unruly-drums-rim-samples: download-unruly-drums-samples scripts/prepare_unruly_drums_rim_samples.py
	$(PYTHON) scripts/prepare_unruly_drums_rim_samples.py --archive "$(UNRULY_DRUMS_ARCHIVE)" --output "$(UNRULY_DRUMS_RIM_SAMPLE_DIR)" --limit 96

measure-unruly-drums-rim-samples: $(BUILD_DIR)/analyzer_drum_samples prepare-unruly-drums-rim-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_unruly_drums_rim_samples env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(UNRULY_DRUMS_RIM_SAMPLE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(UNRULY_DRUMS_RIM_MEASUREMENT)" 2>&1

$(UNRULY_DRUMS_RIM_PRIMARY_DEBUG_ERR): $(BUILD_DIR)/analyzer_drum_samples prepare-unruly-drums-rim-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_unruly_drums_rim_primary_debug env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY_LIMIT=128 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(UNRULY_DRUMS_RIM_SAMPLE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(UNRULY_DRUMS_RIM_PRIMARY_DEBUG_OUT)" 2> "$@"
