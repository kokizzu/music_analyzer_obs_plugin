
prepare-unruly-drums-rim-samples: download-unruly-drums-samples scripts/prepare_unruly_drums_rim_samples.py
	$(PYTHON) scripts/prepare_unruly_drums_rim_samples.py --archive "$(UNRULY_DRUMS_ARCHIVE)" --output "$(UNRULY_DRUMS_RIM_SAMPLE_DIR)" --limit 96

measure-unruly-drums-rim-samples: $(BUILD_DIR)/analyzer_drum_samples prepare-unruly-drums-rim-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_unruly_drums_rim_samples env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(UNRULY_DRUMS_RIM_SAMPLE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(UNRULY_DRUMS_RIM_MEASUREMENT)" 2>&1

$(UNRULY_DRUMS_RIM_PRIMARY_DEBUG_ERR): $(BUILD_DIR)/analyzer_drum_samples prepare-unruly-drums-rim-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_unruly_drums_rim_primary_debug env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY_LIMIT=128 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(UNRULY_DRUMS_RIM_SAMPLE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(UNRULY_DRUMS_RIM_PRIMARY_DEBUG_OUT)" 2> "$@"

$(UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS): $(UNRULY_DRUMS_RIM_PRIMARY_DEBUG_ERR) scripts/analyze_drum_primary_debug.py
	$(PYTHON) scripts/analyze_drum_primary_debug.py --dump-rows --include-debug-rows "$(UNRULY_DRUMS_RIM_PRIMARY_DEBUG_ERR)" > "$@"

analyze-unruly-drums-rim-primary: $(UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS)
	@printf '%s\n' "unruly drums rim primary TSV: $(UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS)"

find-unruly-cross-source-rim-primary-patterns: $(UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS) $(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS) $(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS) scripts/find_drum_attribute_patterns.py
	$(PYTHON) scripts/find_drum_attribute_patterns.py "$(UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS)" "$(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS)" "$(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" --route "rim->snare" --route "rim->crash" --min-positive-samples 2 --max-negative-samples 0 --max-new-active-samples 0 --max-primary-break-samples 0 --max-conditions 2 --beam-width 96 --require-positive-source unruly_drums_rim_primary_attribute_rows --require-positive-source 0x808_rim_primary_attribute_rows --require-positive-source virtuosity_drums_primary_attribute_rows --profile-fields 10 --show-near-misses 8 --jobs 1 > "$(UNRULY_CROSS_SOURCE_RIM_CANDIDATE_AUDIT)"
	@printf '%s\n' "Unruly cross-source Rim candidate audit: $(UNRULY_CROSS_SOURCE_RIM_CANDIDATE_AUDIT)"

evaluate-unruly-rim-primary-candidate: $(UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS) $(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS) $(DRUM_PROTECTED_PRIMARY_ATTRIBUTE_INPUTS) scripts/evaluate_rim_primary_candidate.py
	$(PYTHON) scripts/evaluate_rim_primary_candidate.py --candidate-name unruly_cross_source_rim_v1 --condition 'crash_band>=1.033' --condition 'snare_kick_body_ratio<=1.674' "$(UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS)" "$(ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS)" $(DRUM_PROTECTED_PRIMARY_ATTRIBUTE_INPUTS) > "$(UNRULY_RIM_PRIMARY_CANDIDATE_AUDIT)"
	@cat "$(UNRULY_RIM_PRIMARY_CANDIDATE_AUDIT)"

$(DRUM_SAMPLE_BUILD_DIR)/manifest.tsv: FORCE scripts/prepare_drum_samples.py | $(BUILD_DIR)
	+$(MAKE) prepare-drum-samples

.PHONY: inspect-drum-sample-coverage inspect-drum-sample-skip-patterns
inspect-drum-sample-coverage: scripts/prepare_drum_samples.py
	+@if [ ! -d "$(DRUM_SAMPLE_SOURCE_DIR)" ]; then printf '%s\n' "drum sample coverage: skipped; missing $(DRUM_SAMPLE_SOURCE_DIR)"; exit 0; fi
	DRUM_SAMPLE_SOURCE_DIR="$(DRUM_SAMPLE_SOURCE_DIR)" DRUM_SAMPLE_BUILD_DIR="$(DRUM_SAMPLE_FULL_BUILD_DIR)" DRUM_SAMPLE_LIMIT="$(DRUM_SAMPLE_FULL_LIMIT)" DRUM_SAMPLE_SELECTION="spread" DRUM_SAMPLE_SOURCE_FILTER="$(DRUM_SAMPLE_SOURCE_FILTER)" $(PYTHON) scripts/prepare_drum_samples.py --source "$(DRUM_SAMPLE_SOURCE_DIR)" --output "$(DRUM_SAMPLE_FULL_BUILD_DIR)" --limit-per-category "$(DRUM_SAMPLE_FULL_LIMIT)" --selection "spread" --source-filter "$(DRUM_SAMPLE_SOURCE_FILTER)" --unrar "$(UNRAR)" --audit

inspect-drum-sample-skip-patterns: scripts/inspect_drum_sample_skip_patterns.py scripts/prepare_drum_samples.py
	+@if [ ! -d "$(DRUM_SAMPLE_SOURCE_DIR)" ]; then printf '%s\n' "inspect_drum_sample_skip_patterns: skipped; missing $(DRUM_SAMPLE_SOURCE_DIR)"; exit 0; fi
	$(PYTHON) scripts/inspect_drum_sample_skip_patterns.py --source "$(DRUM_SAMPLE_SOURCE_DIR)" --unrar "$(UNRAR)" --source-filter "$(DRUM_SAMPLE_SOURCE_FILTER)"

test-drum-samples: test-drum-samples-parallel

test-drum-samples-serial: $(BUILD_DIR)/analyzer_drum_samples prepare-drum-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_drum_samples env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT="$(DRUM_SAMPLE_MIN_PRECISION_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_KICK_RECALL_PERCENT="$(DRUM_SAMPLE_MIN_KICK_RECALL_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_SNARE_RECALL_PERCENT="$(DRUM_SAMPLE_MIN_SNARE_RECALL_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_HIHAT_RECALL_PERCENT="$(DRUM_SAMPLE_MIN_HIHAT_RECALL_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_CRASH_RECALL_PERCENT="$(DRUM_SAMPLE_MIN_CRASH_RECALL_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_TOM_RECALL_PERCENT="$(DRUM_SAMPLE_MIN_TOM_RECALL_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RIDE_RECALL_PERCENT="$(DRUM_SAMPLE_MIN_RIDE_RECALL_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RIM_RECALL_PERCENT="$(DRUM_SAMPLE_MIN_RIM_RECALL_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT="$(DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT="$(DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT="$(DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT)" MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(DRUM_SAMPLE_BUILD_DIR)" $(BUILD_DIR)/analyzer_drum_samples

test-drum-samples-parallel: $(BUILD_DIR)/analyzer_drum_samples $(DRUM_SAMPLE_BUILD_DIR)/manifest.tsv scripts/check_drum_sample_shards.py scripts/run_with_lock.sh scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) analyzer_drum_samples_parallel $(SHELL) scripts/run_with_lock.sh "$(DRUM_SAMPLE_LOCK_DIR)" -- "$(MAKE)" test-drum-samples-parallel-unlocked

test-drum-samples-parallel-unlocked: $(BUILD_DIR)/analyzer_drum_samples $(DRUM_SAMPLE_BUILD_DIR)/manifest.tsv scripts/check_drum_sample_shards.py scripts/run_with_duration.sh
	+$(MAKE) $(DRUM_SAMPLE_TEST_MAKE_JOBS) $(DRUM_SAMPLE_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_drum_sample_shards $(PYTHON) scripts/check_drum_sample_shards.py --min-precision-percent "$(DRUM_SAMPLE_MIN_PRECISION_PERCENT)" --kick-min-recall-percent "$(DRUM_SAMPLE_MIN_KICK_RECALL_PERCENT)" --snare-min-recall-percent "$(DRUM_SAMPLE_MIN_SNARE_RECALL_PERCENT)" --hihat-min-recall-percent "$(DRUM_SAMPLE_MIN_HIHAT_RECALL_PERCENT)" --crash-min-recall-percent "$(DRUM_SAMPLE_MIN_CRASH_RECALL_PERCENT)" --tom-min-recall-percent "$(DRUM_SAMPLE_MIN_TOM_RECALL_PERCENT)" --ride-min-recall-percent "$(DRUM_SAMPLE_MIN_RIDE_RECALL_PERCENT)" --rim-min-recall-percent "$(DRUM_SAMPLE_MIN_RIM_RECALL_PERCENT)" --kick-max-false-percent "$(DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT)" --tom-max-false-percent "$(DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT)" --rim-max-false-percent "$(DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT)" $(DRUM_SAMPLE_SHARD_OUTS)

test-drum-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_drum_samples $(DRUM_SAMPLE_BUILD_DIR)/manifest.tsv scripts/run_with_duration.sh
	@category="$*"; $(RUN_WITH_DURATION) analyzer_drum_samples_shard_$* env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES="$$category" MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY="$$category" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(DRUM_SAMPLE_BUILD_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(BUILD_DIR)/drum_samples_test_shard_$*.out" 2> "$(BUILD_DIR)/drum_samples_test_shard_$*.err"

prepare-drum-samples-spread: scripts/prepare_drum_samples.py | $(BUILD_DIR)
	DRUM_SAMPLE_SOURCE_DIR="$(DRUM_SAMPLE_SOURCE_DIR)" DRUM_SAMPLE_BUILD_DIR="$(DRUM_SAMPLE_SPREAD_BUILD_DIR)" DRUM_SAMPLE_LIMIT="$(DRUM_SAMPLE_SPREAD_LIMIT)" DRUM_SAMPLE_SELECTION="spread" DRUM_SAMPLE_SOURCE_FILTER="$(DRUM_SAMPLE_SOURCE_FILTER)" $(PYTHON) scripts/prepare_drum_samples.py --source "$(DRUM_SAMPLE_SOURCE_DIR)" --output "$(DRUM_SAMPLE_SPREAD_BUILD_DIR)" --limit-per-category "$(DRUM_SAMPLE_SPREAD_LIMIT)" --selection "spread" --source-filter "$(DRUM_SAMPLE_SOURCE_FILTER)" --no-archives
