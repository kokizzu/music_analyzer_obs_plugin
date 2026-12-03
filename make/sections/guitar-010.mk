
$(BUILD_DIR)/guitar_chord_mix_attributes.shard-%.tsv: FORCE $(BUILD_DIR)/analyzer_guitarset $(GUITAR_CHORD_MIX_MANIFEST) | $(BUILD_DIR)
	@out="$(BUILD_DIR)/guitar_chord_mix_attributes.shard-$*.out"; env MUSIC_ANALYZER_GUITARSET_MANIFEST="$(GUITAR_CHORD_MIX_MANIFEST)" MUSIC_ANALYZER_GUITARSET_REQUIRED=1 MUSIC_ANALYZER_GUITARSET_USE_ALL=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_EXCERPTS=1 MUSIC_ANALYZER_GUITARSET_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_GUITARSET_MAX_WINDOWS_PER_EXCERPT=4 MUSIC_ANALYZER_GUITARSET_MIN_ACTIVE_NOTES=3 MUSIC_ANALYZER_GUITARSET_MIN_PITCH_CLASSES=3 MUSIC_ANALYZER_GUITARSET_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_GUITAR_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MAX_FALSE_VOCAL_PERCENT=100 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_CHECKS=0 MUSIC_ANALYZER_GUITARSET_MIN_CHORD_HITS=0 MUSIC_ANALYZER_GUITARSET_MAX_FAILURE_LINES=80 MUSIC_ANALYZER_GUITARSET_SHARD_COUNT="$(GUITAR_CHORD_MIX_SHARDS)" MUSIC_ANALYZER_GUITARSET_SHARD_INDEX="$*" MUSIC_ANALYZER_GUITARSET_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_guitarset > "$$out"

analyze-guitar-chord-mix-attributes: $(BUILD_DIR)/guitar_chord_mix_attributes.tsv scripts/summarize_guitarset_attributes.py
	$(PYTHON) scripts/summarize_guitarset_attributes.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv"
	@printf '%s\n' "attribute TSV: $(BUILD_DIR)/guitar_chord_mix_attributes.tsv"

analyze-guitar-chord-mix-recovery: $(BUILD_DIR)/guitar_chord_mix_attributes.tsv scripts/analyze_guitar_chord_recovery.py
	$(PYTHON) scripts/analyze_guitar_chord_recovery.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" $(RECOVERY_ARGS)

.PHONY: analyze-downloaded-guitarset-chord-recovery
analyze-downloaded-guitarset-chord-recovery: $(GUITARSET_ATTRIBUTE_TSV) scripts/analyze_guitar_chord_recovery.py
	$(PYTHON) scripts/analyze_guitar_chord_recovery.py "$(GUITARSET_ATTRIBUTE_TSV)" $(RECOVERY_ARGS)

.PHONY: audit-same-root-guitar-quality test-audit-same-root-guitar-quality
audit-same-root-guitar-quality: scripts/audit_same_root_guitar_quality.py $(GUITARSET_ATTRIBUTE_TSV)
	@for path in "$(GUITARSET_ATTRIBUTE_TSV)" "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"; do test -s "$$path" || { printf '%s\n' "missing cached same-root guitar quality input: $$path"; exit 2; }; done
	@tmp="$(SAME_ROOT_GUITAR_QUALITY_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_same_root_guitar_quality.py "$(GUITARSET_ATTRIBUTE_TSV)" "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" > "$$tmp" && mv "$$tmp" "$(SAME_ROOT_GUITAR_QUALITY_AUDIT)" && cat "$(SAME_ROOT_GUITAR_QUALITY_AUDIT)"

test-audit-same-root-guitar-quality: tests/test_audit_same_root_guitar_quality.py scripts/audit_same_root_guitar_quality.py
	$(PYTHON) tests/test_audit_same_root_guitar_quality.py

.PHONY: evaluate-owner-classifier-loco evaluate-owner-classifier-quality-loco test-evaluate-owner-classifier-loco evaluate-drum-primary-loco test-evaluate-drum-primary-loco
evaluate-owner-classifier-loco: scripts/evaluate_owner_classifier_loco.py
	@for path in "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" "$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)" "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached owner-classifier input: $$path"; exit 2; }; done
	@tmp="$(OWNER_CLASSIFIER_LOCO_AUDIT).$$$$.tmp"; $(PYTHON) scripts/evaluate_owner_classifier_loco.py --feature-profile "$(OWNER_CLASSIFIER_FEATURE_PROFILE)" "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" "$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)" "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)" > "$$tmp" && mv "$$tmp" "$(OWNER_CLASSIFIER_LOCO_AUDIT)" && cat "$(OWNER_CLASSIFIER_LOCO_AUDIT)"

evaluate-owner-classifier-quality-loco: scripts/evaluate_owner_classifier_loco.py
	+$(MAKE) -s evaluate-owner-classifier-loco OWNER_CLASSIFIER_FEATURE_PROFILE=quality OWNER_CLASSIFIER_LOCO_AUDIT="$(OWNER_CLASSIFIER_QUALITY_LOCO_AUDIT)"

.PHONY: audit-owner-classifier-quality-margin
audit-owner-classifier-quality-margin: scripts/audit_owner_classifier_quality_margin.py scripts/evaluate_owner_classifier_loco.py
	@$(PYTHON) scripts/audit_owner_classifier_quality_margin.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" "$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)" "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)"

test-evaluate-owner-classifier-loco: tests/test_evaluate_owner_classifier_loco.py scripts/evaluate_owner_classifier_loco.py
	$(PYTHON) tests/test_evaluate_owner_classifier_loco.py

evaluate-drum-primary-loco: scripts/evaluate_drum_primary_loco.py | $(BUILD_DIR)
	@for path in "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)"; do test -s "$$path" || { printf '%s\n' "missing cached drum-primary LOCO input: $$path"; exit 2; }; done
	@tmp="$(DRUM_PRIMARY_LOCO_AUDIT).$$$$.tmp"; $(PYTHON) scripts/evaluate_drum_primary_loco.py "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" > "$$tmp" && mv "$$tmp" "$(DRUM_PRIMARY_LOCO_AUDIT)" && cat "$(DRUM_PRIMARY_LOCO_AUDIT)"

test-evaluate-drum-primary-loco: tests/test_evaluate_drum_primary_loco.py scripts/evaluate_drum_primary_loco.py
	$(PYTHON) tests/test_evaluate_drum_primary_loco.py

.PHONY: evaluate-owner-score-calibration-loco test-evaluate-owner-score-calibration-loco
evaluate-owner-score-calibration-loco: scripts/evaluate_owner_score_calibration_loco.py
	@for path in "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" "$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)" "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached owner-score-calibration input: $$path"; exit 2; }; done
	@tmp="$(OWNER_SCORE_CALIBRATION_LOCO_AUDIT).$$$$.tmp"; $(PYTHON) scripts/evaluate_owner_score_calibration_loco.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" "$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)" "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)" > "$$tmp" && mv "$$tmp" "$(OWNER_SCORE_CALIBRATION_LOCO_AUDIT)" && cat "$(OWNER_SCORE_CALIBRATION_LOCO_AUDIT)"

test-evaluate-owner-score-calibration-loco: tests/test_evaluate_owner_score_calibration_loco.py scripts/evaluate_owner_score_calibration_loco.py
	$(PYTHON) tests/test_evaluate_owner_score_calibration_loco.py

# Inspect an existing real-audio chord export without re-preparing its corpus.
analyze-guitar-chord-mix-recovery-cached: scripts/analyze_guitar_chord_recovery.py
	@test -s "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" || { printf '%s\n' "missing build/guitar_chord_mix_attributes.tsv; run make analyze-guitar-chord-mix-attributes first"; exit 2; }
	$(PYTHON) scripts/analyze_guitar_chord_recovery.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" $(RECOVERY_ARGS)

# Recompute controlled real-audio chord metrics from an existing manifest only.
refresh-guitar-chord-mix-attributes-cached: $(BUILD_DIR)/analyzer_guitarset scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	@test -s "$(GUITAR_CHORD_MIX_MANIFEST)" || { printf '%s\n' "missing $(GUITAR_CHORD_MIX_MANIFEST); run make prepare-guitar-chord-mix-samples first"; exit 2; }
	@rm -f "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv"
	+$(SHELL) scripts/run_with_lock.sh "$(GUITAR_CHORD_MIX_ATTRIBUTE_LOCK_DIR)" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(MAKE)" "$(GUITAR_CHORD_MIX_ATTRIBUTE_MAKE_JOBS)" $(GUITAR_CHORD_MIX_ATTRIBUTE_PARTS)
