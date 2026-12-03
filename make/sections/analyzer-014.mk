
find-real-note-weak-expected-patterns: $(BUILD_DIR)/real_note_full_mix_attributes.tsv $(REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS) $(REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(REAL_NOTE_PATTERN_EXTRA_CANDIDATE_ARGS) $(REAL_NOTE_PATTERN_EXTRA_PROTECTED_ARGS) $(if $(PATTERN_BUCKET),--bucket "$(PATTERN_BUCKET)") --bucket-status weak_expected_row $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" $(or $(PATTERN_ARGS),$(MEASURE_REAL_NOTE_WEAK_EXPECTED_PATTERN_ARGS))

find-real-note-weak-visual-expected-patterns: $(BUILD_DIR)/real_note_full_mix_attributes.tsv $(REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS) $(REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(REAL_NOTE_PATTERN_EXTRA_CANDIDATE_ARGS) $(REAL_NOTE_PATTERN_EXTRA_PROTECTED_ARGS) $(if $(PATTERN_BUCKET),--bucket "$(PATTERN_BUCKET)") --bucket-status weak_visual_expected_row $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" $(or $(PATTERN_ARGS),$(MEASURE_REAL_NOTE_WEAK_VISUAL_EXPECTED_PATTERN_ARGS))

measure-real-note-octave-display-aliases: $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/measure_real_note_octave_display_aliases.py
	$(PYTHON) scripts/measure_real_note_octave_display_aliases.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(OCTAVE_ALIAS_ARGS)

evaluate-real-note-display-shadow: $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/evaluate_real_note_display_shadow.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) real_note_display_shadow $(PYTHON) scripts/evaluate_real_note_display_shadow.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(or $(DISPLAY_SHADOW_ARGS),--summary-only --jobs "$(DISPLAY_SHADOW_JOBS)")

.PHONY: evaluate-real-note-display-shadow-all
evaluate-real-note-display-shadow-all: $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/evaluate_real_note_display_shadow.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) real_note_display_shadow_all $(PYTHON) scripts/evaluate_real_note_display_shadow.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(or $(DISPLAY_SHADOW_ARGS),--shadow-row all --target-row all --compact-routes --threshold-search --max-protected 0 --min-threshold-extra-hits 20 --threshold-limit 8 --jobs "$(DISPLAY_SHADOW_JOBS)")

evaluate-real-note-vocal-shadow-safety: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) real_note_vocal_shadow_safety_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) evaluate-real-note-vocal-shadow-safety-nsynth evaluate-real-note-vocal-shadow-safety-vocadito

evaluate-real-note-vocal-shadow-safety-nsynth: $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/evaluate_real_note_display_shadow.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) real_note_vocal_shadow_nsynth $(PYTHON) scripts/evaluate_real_note_display_shadow.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --shadow-row other --target-row vocals --compact-routes --threshold-search --max-protected 0 --threshold-limit 4

evaluate-real-note-vocal-shadow-safety-vocadito: $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV) scripts/evaluate_real_note_display_shadow.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) real_note_vocal_shadow_vocadito $(PYTHON) scripts/evaluate_real_note_display_shadow.py "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" --shadow-row other --target-row vocals --compact-routes --threshold-search --max-protected 0 --threshold-limit 4

evaluate-real-note-vocal-display-fallback: $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV) $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/evaluate_real_note_vocal_display_fallback.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) real_note_vocal_display_fallback $(PYTHON) scripts/evaluate_real_note_vocal_display_fallback.py "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" --compare-path "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(or $(VOCAL_DISPLAY_FALLBACK_ARGS),--summary-only --top 12)


measure-real-note-attribute-rule: $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/measure_real_note_attribute_rule.py
	$(PYTHON) scripts/measure_real_note_attribute_rule.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(REAL_NOTE_RULE_CONDITION_ARGS) $(REAL_NOTE_RULE_GROUP_BY_ARGS) $(RULE_ARGS)

# Audit the leading electronic-piano-to-Guitar display candidate without replaying
# audio.  The profile must recur on independent MAPS and MAESTRO piano rows before
# it can be considered for a runtime routing change.
measure-electronic-piano-guitar-route-cached: scripts/measure_real_note_attribute_rule.py
	@test -s "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" || { printf '%s\n' "missing $(BUILD_DIR)/real_note_full_mix_attributes.tsv; run make test-real-note-samples-full-mix first"; exit 2; }
	@test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAPS_PIANO_ATTRIBUTE_TSV); run make analyze-maps-piano-attributes first"; exit 2; }
	@test -s "$(MAESTRO_REAL_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAESTRO_REAL_ATTRIBUTE_TSV); run make measure-maestro-real-samples first"; exit 2; }
	@tmp="$(ELECTRONIC_PIANO_GUITAR_ROUTE_AUDIT).tmp"; $(PYTHON) scripts/measure_real_note_attribute_rule.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --condition "status=hit" --condition "family=piano" --condition "buffer_strongest_row=guitar" --condition "guitar_keyboard_score_ratio>=2.147" --condition "noise<=0.001" --condition "slope>=0.086" --compare-path "$(MAPS_PIANO_ATTRIBUTE_TSV)" --compare-path "$(MAESTRO_REAL_ATTRIBUTE_TSV)" --group-by source --group-by buffer_strongest_row --examples 12 > "$$tmp" && mv "$$tmp" "$(ELECTRONIC_PIANO_GUITAR_ROUTE_AUDIT)"
	@cat "$(ELECTRONIC_PIANO_GUITAR_ROUTE_AUDIT)"

# Audit the largest SCMS vocal-to-Other visual-route profile without replaying
# audio.  At least two independent vocal corpora must reproduce it before a
# display-rerouting change can be considered.
measure-scms-vocal-other-route-cached: scripts/measure_real_note_attribute_rule.py
	@for path in "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached vocal route input: $$path"; exit 2; }; done
	@tmp="$(SCMS_VOCAL_OTHER_ROUTE_AUDIT).tmp"; $(PYTHON) scripts/measure_real_note_attribute_rule.py "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)" --condition "status=hit" --condition "family=vocals" --condition "buffer_visual_strongest_row=other" --condition "other_vocal_score_ratio>=2.75" --condition "partial5>=0.002" --condition "third_octave_ratio>=0.035" --compare-path "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" --compare-path "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" --compare-path "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)" --group-by source --group-by buffer_visual_strongest_row --examples 12 > "$$tmp" && mv "$$tmp" "$(SCMS_VOCAL_OTHER_ROUTE_AUDIT)"
	@cat "$(SCMS_VOCAL_OTHER_ROUTE_AUDIT)"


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
