
# Measure the leading Good Sounds tenor-saxophone-to-Piano route on three
# independently prepared saxophone fixtures before considering any reroute.
measure-tenor-sax-piano-route-cached: scripts/measure_real_note_attribute_rule.py
	@for path in "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV)" "$(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV)" "$(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV)" "$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)"; do test -s "$$path" || { printf '%s\n' "missing cached tenor-sax route input: $$path"; exit 2; }; done
	@tmp="$(TENOR_SAX_PIANO_ROUTE_AUDIT).tmp"; $(PYTHON) scripts/measure_real_note_attribute_rule.py "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" --condition "status=hit" --condition "family=other" --condition "buffer_strongest_row=piano" --condition "adjacent_upper_ratio<=0.007" --condition "debug_midi<=66" --condition "keyboard_guitar_score_ratio>=5.238" --primary-condition "source=sax-tenor" --compare-path "$(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV)" --compare-path "$(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV)" --compare-path "$(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV)" --compare-path "$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)" --group-by source --group-by buffer_strongest_row --examples 12 > "$$tmp" && mv "$$tmp" "$(TENOR_SAX_PIANO_ROUTE_AUDIT)"
	@cat "$(TENOR_SAX_PIANO_ROUTE_AUDIT)"

.PHONY: measure-violin-guitar-route-cached
# Audit the leading Good Sounds violin-to-Guitar route on independent Iowa
# strings and KRAISLER piano--violin mixture evidence.
measure-violin-guitar-route-cached: scripts/measure_real_note_attribute_rule.py
	@for path in "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(IOWA_STRINGS_DETECTED_ATTRIBUTE_ROWS)" "$(KRAISLER_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached violin route input: $$path"; exit 2; }; done
	@tmp="$(VIOLIN_GUITAR_ROUTE_AUDIT).tmp"; $(PYTHON) scripts/measure_real_note_attribute_rule.py "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" --condition "status=hit" --condition "family=other" --condition "buffer_strongest_row=guitar" --condition "adjacent_lower_ratio<=0.002" --condition "keyboard_other_score_ratio>=1.325" --condition "pitch_confidence>=0.956" --primary-condition "source=violin" --compare-path "$(IOWA_STRINGS_DETECTED_ATTRIBUTE_ROWS)" --compare-path "$(KRAISLER_ATTRIBUTE_OUTPUT)" --group-by source --group-by buffer_strongest_row --examples 12 > "$$tmp" && mv "$$tmp" "$(VIOLIN_GUITAR_ROUTE_AUDIT)"
	@cat "$(VIOLIN_GUITAR_ROUTE_AUDIT)"

inspect-real-note-candidate-rows: $(REAL_NOTE_CANDIDATE_ROW_PATHS) scripts/inspect_real_note_candidate_rows.py
	$(PYTHON) scripts/inspect_real_note_candidate_rows.py $(if $(REAL_NOTE_CANDIDATE_RULE),--rule "$(REAL_NOTE_CANDIDATE_RULE)") $(REAL_NOTE_CANDIDATE_ARGS) $(REAL_NOTE_CANDIDATE_ROW_PATHS)

inspect-real-note-shard-errors: scripts/inspect_real_note_shard_errors.py
	@test -n "$(REAL_NOTE_SHARD_ERROR_TAG)" || { printf '%s\n' "set REAL_NOTE_SHARD_ERROR_TAG"; exit 2; }
	$(PYTHON) scripts/inspect_real_note_shard_errors.py --tag "$(REAL_NOTE_SHARD_ERROR_TAG)" $(REAL_NOTE_SHARD_ERROR_ARGS)

inspect-guitar-fretboard-note-failure: $(BUILD_DIR)/analyzer_real_note_samples prepare-guitar-fretboard-note-samples scripts/analyze_real_note_misses.py scripts/inspect_real_note_shard_errors.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) guitar_fretboard_verbose_shard env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(GUITAR_FRETBOARD_NOTES_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(GUITAR_FRETBOARD_NOTES_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=80 MUSIC_ANALYZER_REAL_NOTE_VERBOSE_MISSES=1 MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(REAL_NOTE_SAMPLE_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX=9 $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/real_note_guitar_fretboard_verbose.out" 2> "$(BUILD_DIR)/real_note_guitar_fretboard_verbose.err"
	$(PYTHON) scripts/inspect_real_note_shard_errors.py --path "$(BUILD_DIR)/real_note_guitar_fretboard_verbose.err"
	$(PYTHON) scripts/analyze_real_note_misses.py "$(BUILD_DIR)/real_note_guitar_fretboard_verbose.err"

inspect-vocalset-note-failures: $(BUILD_DIR)/analyzer_real_note_samples prepare-vocalset-samples scripts/analyze_real_note_misses.py scripts/inspect_real_note_shard_errors.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) vocalset_verbose_misses env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(VOCALSET_MIN_VOCALS)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(VOCALSET_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS="$(VOCALSET_MIN_VOCALS)" MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=128 MUSIC_ANALYZER_REAL_NOTE_VERBOSE_MISSES=1 $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/real_note_vocalset_verbose.out" 2> "$(BUILD_DIR)/real_note_vocalset_verbose.err"
	$(PYTHON) scripts/inspect_real_note_shard_errors.py --path "$(BUILD_DIR)/real_note_vocalset_verbose.err" --limit 0
	$(PYTHON) scripts/analyze_real_note_misses.py "$(BUILD_DIR)/real_note_vocalset_verbose.err"

# Read only existing exports.  This is suitable for trait investigation when
# a corpus archive is absent or intentionally must not be revalidated.
inspect-real-note-candidate-rows-cached: scripts/inspect_real_note_candidate_rows.py
	@test -n "$(REAL_NOTE_CANDIDATE_ROW_PATHS)" || { printf '%s\n' "set REAL_NOTE_CANDIDATE_ROW_PATHS"; exit 2; }
	@for path in $(REAL_NOTE_CANDIDATE_ROW_PATHS); do test -s "$$path" || { printf '%s\n' "missing cached candidate rows: $$path"; exit 2; }; done
	$(PYTHON) scripts/inspect_real_note_candidate_rows.py $(if $(REAL_NOTE_CANDIDATE_RULE),--rule "$(REAL_NOTE_CANDIDATE_RULE)") $(REAL_NOTE_CANDIDATE_ARGS) $(REAL_NOTE_CANDIDATE_ROW_PATHS)

inspect-detector-coverage-candidates: scripts/inspect_detector_coverage_candidates.py scripts/inspect_real_note_candidate_rows.py
	@test -f "$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)" || { printf '%s\n' "missing $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY); run make detector-improvement-route-summary first"; exit 2; }
	$(PYTHON) scripts/inspect_detector_coverage_candidates.py "$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)" $(DETECTOR_COVERAGE_CANDIDATE_ARGS) $(DETECTOR_COVERAGE_CANDIDATE_ROW_PATHS)

detector-improvement-coverage-cached:
	+$(MAKE) inspect-detector-coverage-candidates DETECTOR_COVERAGE_CANDIDATE_ARGS="$(DETECTOR_COVERAGE_SUMMARY_ARGS)"

$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV): $(BUILD_DIR)/analyzer_real_note_samples prepare-vocadito-samples scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	+$(SHELL) scripts/run_with_lock.sh "$(VOCADITO_FULL_MIX_ATTRIBUTE_LOCK_DIR)" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$@" "$(MAKE)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_MAKE_JOBS)" $(VOCADITO_FULL_MIX_ATTRIBUTE_PARTS)

$(BUILD_DIR)/vocadito_full_mix_attributes.shard-%.tsv: $(BUILD_DIR)/analyzer_real_note_samples prepare-vocadito-samples | $(BUILD_DIR)
	env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(VOCADITO_FULL_MIX_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX="$*" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$@" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(VOCADITO_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(VOCADITO_MIN_VOCALS)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=20 $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/vocadito_full_mix_attributes.shard-$*.out"

analyze-vocadito-full-mix-attributes: $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV) scripts/summarize_real_note_attributes.py
	$(PYTHON) scripts/summarize_real_note_attributes.py "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" $(REAL_NOTE_ATTRIBUTE_SUMMARY_ARGS)
	@printf '%s\n' "attribute TSV: $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)"
