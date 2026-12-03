
$(GUITAR_TECHS_MUSIC_DETECTED_ATTRIBUTE_ROWS): $(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV) scripts/inspect_guitarset_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV)" --dump-rows > "$@"

$(GUITAR_TECHS_MUSIC_MISS_ATTRIBUTE_ROWS): $(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV) scripts/inspect_guitarset_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV)" --dump-rows --misses-only > "$@"

.PHONY: analyze-guitar-techs-music-attributes
analyze-guitar-techs-music-attributes: $(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV) scripts/summarize_guitarset_attributes.py
	$(PYTHON) scripts/summarize_guitarset_attributes.py "$(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV)"
	@printf '%s\n' "attribute TSV: $(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV)"

.PHONY: find-guitar-techs-music-attribute-patterns find-guitar-techs-music-route-patterns
find-guitar-techs-music-attribute-patterns: $(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV) scripts/find_guitarset_attribute_patterns.py scripts/inspect_guitarset_attribute_buckets.py scripts/summarize_guitarset_attributes.py
	$(PYTHON) scripts/find_guitarset_attribute_patterns.py "$(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV)" $(PATTERN_ARGS)

find-guitar-techs-music-route-patterns:
	+$(MAKE) find-guitar-techs-music-attribute-patterns PATTERN_ARGS="$(MEASURE_GUITAR_ROUTE_PATTERN_ARGS) $(GUITAR_CHORD_ROUTE_PROTECTED_ARGS) --protected-path \"$(GUITAR_TECHS_MUSIC_ATTRIBUTE_TSV)\""

$(GUITAR_TECHS_CHORD_MANIFEST): scripts/prepare_guitar_techs_chord_samples.py | $(BUILD_DIR)
	+$(MAKE) download-guitar-techs-chord-samples
	GUITAR_TECHS_CHORD_SAMPLE_DIR="$(GUITAR_TECHS_CHORD_SAMPLE_DIR)" GUITAR_TECHS_CHORD_SAMPLE_LIMIT="$(GUITAR_TECHS_CHORD_SAMPLE_LIMIT)" GUITAR_TECHS_CHORD_MIN_EXCERPTS="$(GUITAR_TECHS_CHORD_MIN_EXCERPTS)" FFMPEG="$(FFMPEG)" $(PYTHON) scripts/prepare_guitar_techs_chord_samples.py --archive "$(GUITAR_TECHS_P1_CHORDS_ARCHIVE)" --archive "$(GUITAR_TECHS_P2_CHORDS_ARCHIVE)" --output "$(GUITAR_TECHS_CHORD_SAMPLE_DIR)" --limit "$(GUITAR_TECHS_CHORD_SAMPLE_LIMIT)" --min-samples "$(GUITAR_TECHS_CHORD_MIN_EXCERPTS)" --ffmpeg "$(FFMPEG)"

test-guitar-techs-chord-samples: test-guitar-techs-chord-samples-parallel

test-guitar-techs-chord-samples-parallel: $(BUILD_DIR)/analyzer_guitarset prepare-guitar-techs-chord-samples scripts/run_with_duration.sh scripts/check_guitarset_shards.py
	+$(RUN_WITH_DURATION) analyzer_guitar_techs_chord_samples_parallel $(MAKE) $(GUITAR_TECHS_CHORD_TEST_MAKE_JOBS) $(GUITAR_TECHS_CHORD_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_guitar_techs_chord_shards $(PYTHON) scripts/check_guitarset_shards.py $(GUITAR_TECHS_CHORD_SHARD_OUTS) --required-excerpts "$(GUITAR_TECHS_CHORD_MIN_EXCERPTS)" --required-windows "$(GUITAR_TECHS_CHORD_MIN_WINDOWS)" --min-recall-percent "$(GUITAR_TECHS_CHORD_MIN_RECALL_PERCENT)" --min-precision-percent "$(GUITAR_TECHS_CHORD_MIN_PRECISION_PERCENT)" --min-guitar-recall-percent "$(GUITAR_TECHS_CHORD_MIN_GUITAR_RECALL_PERCENT)" --max-contamination-percent "$(GUITAR_TECHS_CHORD_MAX_CONTAMINATION_PERCENT)" --max-false-vocal-percent "$(GUITAR_TECHS_CHORD_MAX_FALSE_VOCAL_PERCENT)" --min-chord-checks "$(GUITAR_TECHS_CHORD_MIN_WINDOWS)" --min-chord-recall-percent "$(GUITAR_TECHS_CHORD_MIN_CHORD_RECALL_PERCENT)" --min-chord-precision-percent "$(GUITAR_TECHS_CHORD_MIN_CHORD_PRECISION_PERCENT)"

test-guitar-techs-chord-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_guitarset $(GUITAR_TECHS_CHORD_MANIFEST) scripts/run_with_duration.sh
	@out="$(BUILD_DIR)/guitar_techs_chord_samples_shard_$*.out"; $(RUN_WITH_DURATION) analyzer_guitar_techs_chord_samples_shard_$* env MUSIC_ANALYZER_GUITARSET_MANIFEST="$(GUITAR_TECHS_CHORD_MANIFEST)" MUSIC_ANALYZER_GUITARSET_REQUIRED=1 MUSIC_ANALYZER_GUITARSET_USE_ALL=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_EXCERPTS=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_GUITARSET_MAX_WINDOWS_PER_EXCERPT=4 MUSIC_ANALYZER_GUITARSET_MIN_ACTIVE_NOTES=3 MUSIC_ANALYZER_GUITARSET_MIN_PITCH_CLASSES=3 MUSIC_ANALYZER_GUITARSET_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_GUITAR_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MAX_FALSE_VOCAL_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_CHECKS=0 MUSIC_ANALYZER_GUITARSET_MAX_FAILURE_LINES=80 MUSIC_ANALYZER_GUITARSET_SHARD_COUNT="$(GUITAR_TECHS_CHORD_SHARDS)" MUSIC_ANALYZER_GUITARSET_SHARD_INDEX="$*" $(BUILD_DIR)/analyzer_guitarset > "$$out"

$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV): $(BUILD_DIR)/analyzer_guitarset $(GUITAR_TECHS_CHORD_MANIFEST) scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	+$(SHELL) scripts/run_with_lock.sh "$(GUITAR_TECHS_CHORD_ATTRIBUTE_LOCK_DIR)" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$@" "$(MAKE)" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_MAKE_JOBS)" $(GUITAR_TECHS_CHORD_ATTRIBUTE_PARTS)

refresh-guitar-techs-chord-attributes: $(BUILD_DIR)/analyzer_guitarset $(GUITAR_TECHS_CHORD_MANIFEST) scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	+$(SHELL) scripts/run_with_lock.sh "$(GUITAR_TECHS_CHORD_ATTRIBUTE_LOCK_DIR)" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" "$(MAKE)" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_MAKE_JOBS)" $(GUITAR_TECHS_CHORD_ATTRIBUTE_PARTS)

$(BUILD_DIR)/guitar_techs_chord_attributes.shard-%.tsv: FORCE $(BUILD_DIR)/analyzer_guitarset $(GUITAR_TECHS_CHORD_MANIFEST) | $(BUILD_DIR)
	@out="$(BUILD_DIR)/guitar_techs_chord_attributes.shard-$*.out"; env MUSIC_ANALYZER_GUITARSET_MANIFEST="$(GUITAR_TECHS_CHORD_MANIFEST)" MUSIC_ANALYZER_GUITARSET_REQUIRED=1 MUSIC_ANALYZER_GUITARSET_USE_ALL=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_EXCERPTS=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_GUITARSET_MAX_WINDOWS_PER_EXCERPT=4 MUSIC_ANALYZER_GUITARSET_MIN_ACTIVE_NOTES=3 MUSIC_ANALYZER_GUITARSET_MIN_PITCH_CLASSES=3 MUSIC_ANALYZER_GUITARSET_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_GUITAR_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MAX_FALSE_VOCAL_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_CHECKS=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_HITS=0 MUSIC_ANALYZER_GUITARSET_MAX_FAILURE_LINES=80 MUSIC_ANALYZER_GUITARSET_SHARD_COUNT="$(GUITAR_TECHS_CHORD_SHARDS)" MUSIC_ANALYZER_GUITARSET_SHARD_INDEX="$*" MUSIC_ANALYZER_GUITARSET_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_guitarset > "$$out"


$(GUITAR_TECHS_CHORD_DETECTED_ATTRIBUTE_ROWS): $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/inspect_guitarset_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" --dump-rows > "$@"

$(GUITAR_TECHS_CHORD_MISS_ATTRIBUTE_ROWS): $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/inspect_guitarset_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" --dump-rows --misses-only > "$@"

analyze-guitar-techs-chord-attributes: $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/summarize_guitarset_attributes.py
	$(PYTHON) scripts/summarize_guitarset_attributes.py "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"
	@printf '%s\n' "attribute TSV: $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"

analyze-guitar-techs-chord-extra-components: $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/analyze_guitar_chord_extra_components.py
	$(PYTHON) scripts/analyze_guitar_chord_extra_components.py "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" $(EXTRA_COMPONENT_ARGS)

inspect-guitar-techs-chord-attribute-buckets: $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/inspect_guitarset_attribute_buckets.py scripts/summarize_guitarset_attributes.py
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" $(BUCKET_ARGS)

find-guitar-techs-chord-attribute-patterns: $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/find_guitarset_attribute_patterns.py scripts/inspect_guitarset_attribute_buckets.py scripts/summarize_guitarset_attributes.py
	$(PYTHON) scripts/find_guitarset_attribute_patterns.py "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" $(PATTERN_ARGS)

find-guitar-techs-chord-route-patterns:
	+$(MAKE) find-guitar-techs-chord-attribute-patterns PATTERN_ARGS="$(MEASURE_GUITAR_ROUTE_PATTERN_ARGS) $(GUITAR_CHORD_ROUTE_PROTECTED_ARGS) --protected-path \"$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)\""

$(GUITAR_CHORD_MIX_MANIFEST): | $(BUILD_DIR) scripts/prepare_hf_guitar_chord_mix.py
	GUITAR_CHORD_MIX_SAMPLE_DIR="$(GUITAR_CHORD_MIX_SAMPLE_DIR)" GUITAR_CHORD_MIX_LIMIT="$(GUITAR_CHORD_MIX_LIMIT)" GUITAR_CHORD_MIX_MIN_EXCERPTS="$(GUITAR_CHORD_MIX_MIN_EXCERPTS)" $(PYTHON) scripts/prepare_hf_guitar_chord_mix.py --output "$(GUITAR_CHORD_MIX_SAMPLE_DIR)" --limit "$(GUITAR_CHORD_MIX_LIMIT)" --min-samples "$(GUITAR_CHORD_MIX_MIN_EXCERPTS)"
