
test-audit-cross-corpus-guitar-primary-order: scripts/audit_cross_corpus_guitar_primary_order.sh
	$(SHELL) -n scripts/audit_cross_corpus_guitar_primary_order.sh

$(GUITAR_CHORD_PRIMARY_DISPLAY_AUDIT): FORCE $(GUITAR_CHORD_DETECTED_ATTRIBUTE_ROWS) $(GAPS_GUITAR_FULL_DETECTED_ATTRIBUTE_ROWS) scripts/analyze_guitar_primary_order.py | $(BUILD_DIR)
	@tmp="$(GUITAR_CHORD_PRIMARY_DISPLAY_AUDIT).$$$$.tmp"; { printf '%s\n' "source=Guitar_Chord_Mix"; $(MAKE) -s analyze-guitar-chord-primary-order; printf '%s\n' "comparison=GAPS_full"; $(MAKE) -s analyze-gaps-guitar-full-primary-order; } > "$$tmp" && mv "$$tmp" "$(GUITAR_CHORD_PRIMARY_DISPLAY_AUDIT)"
	@printf '%s\n' "guitar chord primary display audit: $(GUITAR_CHORD_PRIMARY_DISPLAY_AUDIT)"

measure-guitar-chord-primary-display-audit-cached: $(GUITAR_CHORD_PRIMARY_DISPLAY_AUDIT)

$(GUITAR_CHORD_TONE_RECOVERY_AUDIT): FORCE $(GAPS_GUITAR_FULL_ATTRIBUTE_TSV) $(BUILD_DIR)/guitar_chord_mix_attributes.tsv $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/analyze_guitar_minor_third_candidates.py | $(BUILD_DIR)
	@tmp="$(GUITAR_CHORD_TONE_RECOVERY_AUDIT).$$$$.tmp"; { printf '%s\n' "tone=minor-third"; $(MAKE) -s analyze-guitar-minor-third-candidates; printf '%s\n' "tone=major-third"; $(MAKE) -s analyze-guitar-major-third-candidates; printf '%s\n' "tone=minor-fifth"; $(MAKE) -s analyze-guitar-minor-fifth-candidates; printf '%s\n' "tone=major-fifth"; $(MAKE) -s analyze-guitar-major-fifth-candidates; } > "$$tmp" && mv "$$tmp" "$(GUITAR_CHORD_TONE_RECOVERY_AUDIT)"
	@printf '%s\n' "guitar chord tone recovery audit: $(GUITAR_CHORD_TONE_RECOVERY_AUDIT)"

analyze-guitar-minor-third-candidates: $(GAPS_GUITAR_FULL_ATTRIBUTE_TSV) $(BUILD_DIR)/guitar_chord_mix_attributes.tsv $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/analyze_guitar_minor_third_candidates.py
	$(PYTHON) scripts/analyze_guitar_minor_third_candidates.py "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"

prepare-guitar-techs-chord-case: $(GUITAR_TECHS_CHORD_MANIFEST) scripts/extract_guitarset_manifest_recording.py | $(BUILD_DIR)
	$(PYTHON) scripts/extract_guitarset_manifest_recording.py "$(GUITAR_TECHS_CHORD_MANIFEST)" "$(GUITAR_TECHS_CHORD_CASE_MANIFEST)" --recording-id "$(GUITAR_TECHS_CHORD_CASE_ID)"

inspect-guitar-techs-chord-case: $(BUILD_DIR)/analyzer_guitarset prepare-guitar-techs-chord-case scripts/inspect_guitarset_attribute_buckets.py
	rm -f "$(GUITAR_TECHS_CHORD_CASE_ATTRIBUTE_TSV)" "$(GUITAR_TECHS_CHORD_CASE_OUT)"
	env MUSIC_ANALYZER_GUITARSET_MANIFEST="$(GUITAR_TECHS_CHORD_CASE_MANIFEST)" MUSIC_ANALYZER_GUITARSET_REQUIRED=1 MUSIC_ANALYZER_GUITARSET_USE_ALL=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_EXCERPTS=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_GUITARSET_MAX_WINDOWS_PER_EXCERPT=4 MUSIC_ANALYZER_GUITARSET_MIN_ACTIVE_NOTES=3 MUSIC_ANALYZER_GUITARSET_MIN_PITCH_CLASSES=3 MUSIC_ANALYZER_GUITARSET_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_GUITAR_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MAX_FALSE_VOCAL_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_CHECKS=0 MUSIC_ANALYZER_GUITARSET_MAX_FAILURE_LINES=80 MUSIC_ANALYZER_GUITARSET_ATTRIBUTE_TSV="$(GUITAR_TECHS_CHORD_CASE_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_guitarset > "$(GUITAR_TECHS_CHORD_CASE_OUT)"
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(GUITAR_TECHS_CHORD_CASE_ATTRIBUTE_TSV)" --dump-rows

analyze-guitar-major-third-candidates: $(GAPS_GUITAR_FULL_ATTRIBUTE_TSV) $(BUILD_DIR)/guitar_chord_mix_attributes.tsv $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/analyze_guitar_minor_third_candidates.py
	$(PYTHON) scripts/analyze_guitar_minor_third_candidates.py --quality major "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"

analyze-guitar-minor-fifth-candidates: $(GAPS_GUITAR_FULL_ATTRIBUTE_TSV) $(BUILD_DIR)/guitar_chord_mix_attributes.tsv $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/analyze_guitar_minor_third_candidates.py
	$(PYTHON) scripts/analyze_guitar_minor_third_candidates.py --tone fifth "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"

analyze-guitar-major-fifth-candidates: $(GAPS_GUITAR_FULL_ATTRIBUTE_TSV) $(BUILD_DIR)/guitar_chord_mix_attributes.tsv $(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV) scripts/analyze_guitar_minor_third_candidates.py
	$(PYTHON) scripts/analyze_guitar_minor_third_candidates.py --quality major --tone fifth "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"

audition-sample: scripts/audition_sample.sh
	bash scripts/audition_sample.sh "$(AUDIO)" "$(START)" "$(DURATION)"

analyze-guitar-chord-mix-extra-components: $(BUILD_DIR)/guitar_chord_mix_attributes.tsv scripts/analyze_guitar_chord_extra_components.py
	$(PYTHON) scripts/analyze_guitar_chord_extra_components.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" $(EXTRA_COMPONENT_ARGS)

inspect-guitar-chord-mix-attribute-buckets: $(BUILD_DIR)/guitar_chord_mix_attributes.tsv scripts/inspect_guitarset_attribute_buckets.py
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" $(if $(INSPECT_ARGS),$(INSPECT_ARGS),$(BUCKET_ARGS))

find-guitar-chord-mix-attribute-patterns: $(BUILD_DIR)/guitar_chord_mix_attributes.tsv scripts/find_guitarset_attribute_patterns.py scripts/inspect_guitarset_attribute_buckets.py
	$(PYTHON) scripts/find_guitarset_attribute_patterns.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" $(if $(PATTERN_BUCKET),--bucket "$(PATTERN_BUCKET)") $(PATTERN_ARGS)

find-guitar-chord-mix-route-patterns:
	+$(MAKE) find-guitar-chord-mix-attribute-patterns PATTERN_ARGS="$(MEASURE_GUITAR_ROUTE_PATTERN_ARGS) $(GUITAR_CHORD_ROUTE_PROTECTED_ARGS) --protected-path \"$(BUILD_DIR)/guitar_chord_mix_attributes.tsv\""

prepare-egfxset-guitar-samples: scripts/prepare_hf_guitar_chord_mix.py | $(BUILD_DIR)
	EGFXSET_GUITAR_SAMPLE_DIR="$(EGFXSET_GUITAR_SAMPLE_DIR)" EGFXSET_GUITAR_SAMPLE_LIMIT="$(EGFXSET_GUITAR_SAMPLE_LIMIT)" EGFXSET_GUITAR_MIN_EXCERPTS="$(EGFXSET_GUITAR_MIN_EXCERPTS)" EGFXSET_GUITAR_DOWNLOAD_JOBS="$(EGFXSET_GUITAR_DOWNLOAD_JOBS)" $(PYTHON) scripts/prepare_hf_guitar_chord_mix.py --output "$(EGFXSET_GUITAR_SAMPLE_DIR)" --sources "egfxset" --limit "$(EGFXSET_GUITAR_SAMPLE_LIMIT)" --min-samples "$(EGFXSET_GUITAR_MIN_EXCERPTS)" --min-notes 1 --min-pitch-classes 1 --jobs "$(EGFXSET_GUITAR_DOWNLOAD_JOBS)"

$(EGFXSET_GUITAR_MANIFEST): scripts/prepare_hf_guitar_chord_mix.py | $(BUILD_DIR)
	EGFXSET_GUITAR_SAMPLE_DIR="$(EGFXSET_GUITAR_SAMPLE_DIR)" EGFXSET_GUITAR_SAMPLE_LIMIT="$(EGFXSET_GUITAR_SAMPLE_LIMIT)" EGFXSET_GUITAR_MIN_EXCERPTS="$(EGFXSET_GUITAR_MIN_EXCERPTS)" EGFXSET_GUITAR_DOWNLOAD_JOBS="$(EGFXSET_GUITAR_DOWNLOAD_JOBS)" $(PYTHON) scripts/prepare_hf_guitar_chord_mix.py --output "$(EGFXSET_GUITAR_SAMPLE_DIR)" --sources "egfxset" --limit "$(EGFXSET_GUITAR_SAMPLE_LIMIT)" --min-samples "$(EGFXSET_GUITAR_MIN_EXCERPTS)" --min-notes 1 --min-pitch-classes 1 --jobs "$(EGFXSET_GUITAR_DOWNLOAD_JOBS)"


test-egfxset-guitar-samples: test-egfxset-guitar-samples-parallel

test-egfxset-guitar-samples-parallel: $(BUILD_DIR)/analyzer_guitarset prepare-egfxset-guitar-samples scripts/run_with_duration.sh scripts/check_guitarset_shards.py
	+$(RUN_WITH_DURATION) analyzer_egfxset_guitar_samples_parallel $(MAKE) $(EGFXSET_GUITAR_TEST_MAKE_JOBS) $(EGFXSET_GUITAR_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_egfxset_guitar_shards $(PYTHON) scripts/check_guitarset_shards.py $(EGFXSET_GUITAR_SHARD_OUTS) --required-excerpts "$(EGFXSET_GUITAR_MIN_EXCERPTS)" --required-windows "$(EGFXSET_GUITAR_MIN_WINDOWS)" --min-recall-percent "$(EGFXSET_GUITAR_MIN_RECALL_PERCENT)" --min-precision-percent "$(EGFXSET_GUITAR_MIN_PRECISION_PERCENT)" --min-guitar-recall-percent "$(EGFXSET_GUITAR_MIN_GUITAR_RECALL_PERCENT)" --max-contamination-percent "$(EGFXSET_GUITAR_MAX_CONTAMINATION_PERCENT)" --max-false-vocal-percent "$(EGFXSET_GUITAR_MAX_FALSE_VOCAL_PERCENT)" --min-chord-checks 0 --max-single-note-chord-false-percent "$(EGFXSET_GUITAR_MAX_SINGLE_NOTE_CHORD_FALSE_PERCENT)" --max-single-note-chord-false-count "$(EGFXSET_GUITAR_MAX_SINGLE_NOTE_CHORD_FALSE_COUNT)"

test-egfxset-guitar-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_guitarset $(EGFXSET_GUITAR_MANIFEST) scripts/run_with_duration.sh
	@out="$(BUILD_DIR)/egfxset_guitar_samples_shard_$*.out"; $(RUN_WITH_DURATION) analyzer_egfxset_guitar_samples_shard_$* env MUSIC_ANALYZER_GUITARSET_MANIFEST="$(EGFXSET_GUITAR_MANIFEST)" MUSIC_ANALYZER_GUITARSET_REQUIRED=1 MUSIC_ANALYZER_GUITARSET_USE_ALL=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_EXCERPTS=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_GUITARSET_MAX_WINDOWS_PER_EXCERPT=1 MUSIC_ANALYZER_GUITARSET_MIN_ACTIVE_NOTES=1 MUSIC_ANALYZER_GUITARSET_MIN_PITCH_CLASSES=1 MUSIC_ANALYZER_GUITARSET_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_GUITAR_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MAX_FALSE_VOCAL_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_CHECKS=0 MUSIC_ANALYZER_GUITARSET_MAX_SINGLE_NOTE_CHORD_FALSE_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MAX_FAILURE_LINES=80 MUSIC_ANALYZER_GUITARSET_SHARD_COUNT="$(EGFXSET_GUITAR_SHARDS)" MUSIC_ANALYZER_GUITARSET_SHARD_INDEX="$*" $(BUILD_DIR)/analyzer_guitarset > "$$out"
