
analyze-star-drums-misses: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/analyze_egmd_misses.py
	env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(STAR_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_MISSES=1 MUSIC_ANALYZER_EGMD_VERBOSE_MISS_LIMIT=120 MUSIC_ANALYZER_EGMD_VERBOSE_FALSE_POSITIVES=1 MUSIC_ANALYZER_EGMD_VERBOSE_FALSE_POSITIVE_LIMIT=120 $(BUILD_DIR)/analyzer_egmd > "$(STAR_DRUMS_MISS_LOG).summary" 2> "$(STAR_DRUMS_MISS_LOG)"
	$(PYTHON) scripts/analyze_egmd_misses.py "$(STAR_DRUMS_MISS_LOG)"

.PHONY: analyze-star-drum-windows evaluate-star-drum-windows
analyze-star-drum-windows: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples
	env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(STAR_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOWS=1 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOW_LIMIT=4000 $(BUILD_DIR)/analyzer_egmd > "$(STAR_DRUMS_MISS_LOG).windows.summary" 2> "$(STAR_DRUMS_MISS_LOG).windows"
	@printf '%s\n' "STAR drum all-window log: $(STAR_DRUMS_MISS_LOG).windows"

# Re-run both prepared real-mix fixtures without re-preparing their data. This
# protects cached corpora whose source archive path has changed since extraction.
.PHONY: measure-cached-full-mix-drums summarize-cached-full-mix-drums
measure-cached-full-mix-drums: $(BUILD_DIR)/analyzer_egmd | $(BUILD_DIR)
	@test -s "$(MDB_DRUMS_SAMPLE_DIR)/e-gmd-v1.0.0.csv" && test -d "$(MDB_DRUMS_SAMPLE_DIR)/audio" && test -d "$(MDB_DRUMS_SAMPLE_DIR)/midi" || { printf '%s\n' "missing cached MDB full-mix fixture under $(MDB_DRUMS_SAMPLE_DIR); run make prepare-mdb-drums-samples first"; exit 2; }
	@test -s "$(STAR_DRUMS_SAMPLE_DIR)/e-gmd-v1.0.0.csv" && test -d "$(STAR_DRUMS_SAMPLE_DIR)/audio" && test -d "$(STAR_DRUMS_SAMPLE_DIR)/midi" || { printf '%s\n' "missing cached STAR Drums fixture under $(STAR_DRUMS_SAMPLE_DIR); run make prepare-star-drums-samples first"; exit 2; }
	env MUSIC_ANALYZER_EGMD_ROOT="$(MDB_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(MDB_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(MDB_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOWS=1 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOW_LIMIT=4000 $(BUILD_DIR)/analyzer_egmd > "$(MDB_DRUMS_WINDOW_LOG).summary" 2> "$(MDB_DRUMS_WINDOW_LOG)"
	env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(STAR_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOWS=1 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOW_LIMIT=4000 $(BUILD_DIR)/analyzer_egmd > "$(STAR_DRUMS_MISS_LOG).windows.summary" 2> "$(STAR_DRUMS_MISS_LOG).windows"
	@printf '%s\n' "MDB cached full-mix log: $(MDB_DRUMS_WINDOW_LOG)" "STAR cached full-mix log: $(STAR_DRUMS_MISS_LOG).windows"

summarize-cached-full-mix-drums: measure-cached-full-mix-drums scripts/evaluate_egmd_drum_recovery.py
	$(PYTHON) scripts/evaluate_egmd_drum_recovery.py "$(MDB_DRUMS_WINDOW_LOG)"
	$(PYTHON) scripts/evaluate_egmd_drum_recovery.py "$(STAR_DRUMS_MISS_LOG).windows"

evaluate-star-drum-windows: analyze-star-drum-windows scripts/evaluate_egmd_drum_recovery.py
	$(PYTHON) scripts/evaluate_egmd_drum_recovery.py "$(STAR_DRUMS_MISS_LOG).windows" $(DRUM_RECOVERY_ARGS)

.PHONY: search-drum-false-positive-caps
search-drum-false-positive-caps: analyze-mdb-drum-windows analyze-star-drum-windows scripts/search_egmd_false_positive_caps.py
	$(PYTHON) scripts/search_egmd_false_positive_caps.py --input "MDB=$(MDB_DRUMS_WINDOW_LOG)" --input "STAR=$(STAR_DRUMS_MISS_LOG).windows"

.PHONY: audit-drum-false-positive-caps test-audit-drum-false-positive-caps
audit-drum-false-positive-caps: analyze-mdb-drum-windows analyze-star-drum-windows scripts/audit_drum_false_positive_caps.py scripts/search_egmd_false_positive_caps.py $(DRUM_FULL_EXACT_ATTRIBUTE_ROWS) $(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS) $(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS) | $(BUILD_DIR)
	$(PYTHON) scripts/audit_drum_false_positive_caps.py --real-input "MDB=$(MDB_DRUMS_WINDOW_LOG)" --real-input "STAR=$(STAR_DRUMS_MISS_LOG).windows" --protected "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" --protected "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" --protected "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" --output "$(DRUM_FALSE_POSITIVE_CAP_AUDIT)"

test-audit-drum-false-positive-caps: tests/test_audit_drum_false_positive_caps.py scripts/audit_drum_false_positive_caps.py
	$(PYTHON) tests/test_audit_drum_false_positive_caps.py

.PHONY: audit-mdb-full-mix-false-positive-caps audit-mdb-full-mix-competing-active-contexts test-audit-drum-competing-active-contexts audit-mdb-source-scoped-contexts test-audit-drum-source-scoped-contexts
audit-mdb-full-mix-false-positive-caps: analyze-mdb-drum-windows scripts/audit_drum_false_positive_caps.py scripts/search_egmd_false_positive_caps.py $(DRUM_FULL_EXACT_ATTRIBUTE_ROWS) $(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS) $(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS) | $(BUILD_DIR)
	$(PYTHON) scripts/audit_drum_false_positive_caps.py --real-input "MDB=$(MDB_DRUMS_WINDOW_LOG)" --protected "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" --protected "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" --protected "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" --output "$(MDB_FULL_MIX_FALSE_POSITIVE_CAP_AUDIT)"

audit-mdb-full-mix-competing-active-contexts: analyze-mdb-drum-windows analyze-star-drum-windows scripts/audit_drum_competing_active_contexts.py scripts/evaluate_egmd_drum_recovery.py $(DRUM_FULL_EXACT_ATTRIBUTE_ROWS) $(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS) $(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS) | $(BUILD_DIR)
	$(PYTHON) scripts/audit_drum_competing_active_contexts.py --real-input "$(MDB_DRUMS_WINDOW_LOG)" --real-input "$(STAR_DRUMS_MISS_LOG).windows" --protected "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" --protected "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" --protected "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" --output "$(MDB_FULL_MIX_COMPETING_ACTIVE_CONTEXT_AUDIT)" --runtime-replayed-context "$(MDB_COMPETING_ACTIVE_CONTEXT_RUNTIME_REPLAYED)" $(if $(MDB_COMPETING_ACTIVE_CONTEXT_RUNTIME_GAINED),--runtime-gain-context "$(MDB_COMPETING_ACTIVE_CONTEXT_RUNTIME_GAINED)")

test-audit-drum-competing-active-contexts: tests/test_audit_drum_competing_active_contexts.py scripts/audit_drum_competing_active_contexts.py scripts/evaluate_egmd_drum_recovery.py
	$(PYTHON) tests/test_audit_drum_competing_active_contexts.py

audit-mdb-source-scoped-contexts: analyze-mdb-drum-windows analyze-star-drum-windows scripts/audit_drum_source_scoped_contexts.py scripts/evaluate_egmd_drum_recovery.py | $(BUILD_DIR)
	$(PYTHON) scripts/audit_drum_source_scoped_contexts.py --real-input "$(MDB_DRUMS_WINDOW_LOG)" --real-input "$(STAR_DRUMS_MISS_LOG).windows" --output "$(MDB_SOURCE_SCOPED_CONTEXT_AUDIT)" $(MDB_SOURCE_SCOPED_CONTEXT_ARGS)

test-audit-drum-source-scoped-contexts: tests/test_audit_drum_source_scoped_contexts.py scripts/audit_drum_source_scoped_contexts.py scripts/evaluate_egmd_drum_recovery.py
	$(PYTHON) tests/test_audit_drum_source_scoped_contexts.py

.PHONY: audit-drum-false-positive-contexts test-audit-drum-false-positive-contexts
audit-drum-false-positive-contexts: analyze-mdb-drum-windows analyze-star-drum-windows scripts/audit_drum_false_positive_contexts.py scripts/search_egmd_false_positive_caps.py $(DRUM_FULL_EXACT_ATTRIBUTE_ROWS) $(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS) $(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS) | $(BUILD_DIR)
	$(PYTHON) scripts/audit_drum_false_positive_contexts.py --real-input "MDB=$(MDB_DRUMS_WINDOW_LOG)" --real-input "STAR=$(STAR_DRUMS_MISS_LOG).windows" --protected "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" --protected "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" --protected "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" --output "$(DRUM_FALSE_POSITIVE_CONTEXT_AUDIT)"

test-audit-drum-false-positive-contexts: tests/test_audit_drum_false_positive_contexts.py scripts/audit_drum_false_positive_contexts.py
	$(PYTHON) tests/test_audit_drum_false_positive_contexts.py

CACHED_DRUM_FALSE_POSITIVE_CONTEXT_AUDIT ?= $(BUILD_DIR)/cached_drum_false_positive_contexts.txt

.PHONY: audit-cached-drum-false-positive-contexts
audit-cached-drum-false-positive-contexts: scripts/audit_drum_false_positive_contexts.py scripts/search_egmd_false_positive_caps.py scripts/evaluate_egmd_drum_recovery.py | $(BUILD_DIR)
	@test -s "$(MDB_DRUMS_WINDOW_LOG)" || { printf '%s\n' "missing cached MDB windows: $(MDB_DRUMS_WINDOW_LOG)"; exit 2; }
	@test -s "$(STAR_DRUMS_MISS_LOG).windows" || { printf '%s\n' "missing cached STAR windows: $(STAR_DRUMS_MISS_LOG).windows"; exit 2; }
	@test -s "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" && test -s "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" && test -s "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" || { printf '%s\n' "missing cached protected one-shot attributes"; exit 2; }
	$(PYTHON) scripts/audit_drum_false_positive_contexts.py --real-input "MDB=$(MDB_DRUMS_WINDOW_LOG)" --real-input "STAR=$(STAR_DRUMS_MISS_LOG).windows" --protected "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" --protected "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" --protected "$(IDMT_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" --output "$(CACHED_DRUM_FALSE_POSITIVE_CONTEXT_AUDIT)"

CACHED_DRUM_FALSE_POSITIVE_CONTEXT_ONE_SHOT_AUDIT ?= $(BUILD_DIR)/cached_drum_false_positive_contexts_one_shot.txt

.PHONY: audit-cached-drum-false-positive-contexts-one-shot
audit-cached-drum-false-positive-contexts-one-shot: scripts/audit_drum_false_positive_contexts.py scripts/search_egmd_false_positive_caps.py scripts/evaluate_egmd_drum_recovery.py | $(BUILD_DIR)
	@test -s "$(MDB_DRUMS_WINDOW_LOG)" || { printf '%s\n' "missing cached MDB windows: $(MDB_DRUMS_WINDOW_LOG)"; exit 2; }
	@test -s "$(STAR_DRUMS_MISS_LOG).windows" || { printf '%s\n' "missing cached STAR windows: $(STAR_DRUMS_MISS_LOG).windows"; exit 2; }
	@test -s "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" || { printf '%s\n' "missing current full one-shot attributes: $(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)"; exit 2; }
	$(PYTHON) scripts/audit_drum_false_positive_contexts.py --real-input "MDB=$(MDB_DRUMS_WINDOW_LOG)" --real-input "STAR=$(STAR_DRUMS_MISS_LOG).windows" --protected "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" --output "$(CACHED_DRUM_FALSE_POSITIVE_CONTEXT_ONE_SHOT_AUDIT)"

CACHED_DRUM_SOURCE_CONTEXT_AUDIT ?= $(BUILD_DIR)/cached_drum_source_contexts.txt

.PHONY: audit-cached-drum-source-scoped-contexts
audit-cached-drum-source-scoped-contexts: scripts/audit_drum_source_scoped_contexts.py scripts/evaluate_egmd_drum_recovery.py | $(BUILD_DIR)
	@test -s "$(MDB_DRUMS_WINDOW_LOG)" || { printf '%s\n' "missing cached MDB windows: $(MDB_DRUMS_WINDOW_LOG)"; exit 2; }
	@test -s "$(STAR_DRUMS_MISS_LOG).windows" || { printf '%s\n' "missing cached STAR windows: $(STAR_DRUMS_MISS_LOG).windows"; exit 2; }
	$(PYTHON) scripts/audit_drum_source_scoped_contexts.py --real-input "$(MDB_DRUMS_WINDOW_LOG)" --real-input "$(STAR_DRUMS_MISS_LOG).windows" --output "$(CACHED_DRUM_SOURCE_CONTEXT_AUDIT)" $(MDB_SOURCE_SCOPED_CONTEXT_ARGS)


.PHONY: audit-drum-recovery-candidates test-audit-drum-recovery-candidates
audit-drum-recovery-candidates: analyze-mdb-drum-windows analyze-star-drum-windows scripts/find_egmd_drum_recovery_candidates.py | $(BUILD_DIR)
	$(PYTHON) scripts/find_egmd_drum_recovery_candidates.py --real-input "MDB=$(MDB_DRUMS_WINDOW_LOG)" --real-input "STAR=$(STAR_DRUMS_MISS_LOG).windows" --output "$(DRUM_RECOVERY_CANDIDATE_AUDIT)"

test-audit-drum-recovery-candidates: tests/test_find_egmd_drum_recovery_candidates.py scripts/find_egmd_drum_recovery_candidates.py
	$(PYTHON) tests/test_find_egmd_drum_recovery_candidates.py

analyze-star-drum-attributes: analyze-star-drums-misses scripts/summarize_egmd_drum_attributes.py
	$(PYTHON) scripts/summarize_egmd_drum_attributes.py "$(STAR_DRUMS_MISS_LOG)" $(DRUM_ATTRIBUTE_ARGS)

download-medley-solos-samples: $(MEDLEY_SOLOS_METADATA) $(MEDLEY_SOLOS_ARCHIVE)

.PHONY: download-real-a2s-sax-samples
download-real-a2s-sax-samples: $(REAL_A2S_SAX_ARCHIVE)

.PHONY: inspect-real-a2s-sax-archive
inspect-real-a2s-sax-archive: download-real-a2s-sax-samples
	$(TAR) -tzf "$(REAL_A2S_SAX_ARCHIVE)"

.PHONY: extract-real-a2s-sax-metadata
extract-real-a2s-sax-metadata: download-real-a2s-sax-samples
	mkdir -p "$(REAL_A2S_SAX_METADATA_DIR)"
	$(TAR) -xzf "$(REAL_A2S_SAX_ARCHIVE)" -C "$(REAL_A2S_SAX_METADATA_DIR)" --wildcards '*/Tenor_Sax_Index.csv' '*/Dataset_Index.xlsx' '*/krn/tenor/*'

.PHONY: print-real-a2s-tenor-index inspect-real-a2s-tenor-index-cached inspect-real-a2s-sax-score-members list-detection-make-targets inspect-detection-make-target inspect-detector-source

list-detection-make-targets: scripts/list_detection_make_targets.py
	$(PYTHON) scripts/list_detection_make_targets.py

inspect-basic-pitch-display-fusion: scripts/inspect_basic_pitch_display_fusion.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) scripts/inspect_basic_pitch_display_fusion.py

inspect-basic-pitch-replay-contract: scripts/inspect_basic_pitch_replay_contract.py
	$(PYTHON) scripts/inspect_basic_pitch_replay_contract.py

report-basic-pitch-owner-evidence: scripts/report_basic_pitch_owner_evidence.py
	$(PYTHON) scripts/report_basic_pitch_owner_evidence.py

inspect-full-mix-candidate-builder: scripts/inspect_full_mix_candidate_builder.py
	$(PYTHON) scripts/inspect_full_mix_candidate_builder.py

inspect-gaps-guitar-miss-evaluator: scripts/inspect_gaps_guitar_miss_evaluator.py
	$(PYTHON) scripts/inspect_gaps_guitar_miss_evaluator.py

inspect-gaps-guitar-attributes-schema: scripts/inspect_gaps_guitar_attributes_schema.py
	$(PYTHON) scripts/inspect_gaps_guitar_attributes_schema.py
