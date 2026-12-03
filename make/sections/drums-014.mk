
test-star-drums-samples-serial: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_star_drums_samples env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(STAR_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT="$(STAR_DRUMS_MIN_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT="$(STAR_DRUMS_MIN_WINDOW_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT="$(STAR_DRUMS_MIN_PRECISION_PERCENT)" MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT="$(STAR_DRUMS_MAX_FALSE_POSITIVE_WINDOWS_PERCENT)" $(BUILD_DIR)/analyzer_egmd

test-star-drums-samples-parallel: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/check_egmd_shards.py scripts/run_with_lock.sh scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) analyzer_star_drums_samples_parallel $(SHELL) scripts/run_with_lock.sh "$(STAR_DRUMS_LOCK_DIR)" -- "$(MAKE)" test-star-drums-samples-parallel-unlocked

test-star-drums-samples-parallel-unlocked: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/check_egmd_shards.py scripts/run_with_duration.sh
	+$(MAKE) $(STAR_DRUMS_TEST_MAKE_JOBS) $(STAR_DRUMS_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_star_drums_shards $(PYTHON) scripts/check_egmd_shards.py --min-recordings "$(STAR_DRUMS_MIN_RECORDINGS)" --min-windows "$(STAR_DRUMS_REQUIRED_WINDOWS)" --min-recall-percent "$(STAR_DRUMS_MIN_RECALL_PERCENT)" --min-precision-percent "$(STAR_DRUMS_MIN_PRECISION_PERCENT)" --max-false-positive-windows-percent "$(STAR_DRUMS_MAX_FALSE_POSITIVE_WINDOWS_PERCENT)" $(STAR_DRUMS_SHARD_OUTS)

test-star-drums-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/run_with_duration.sh
	@shard="$*"; $(RUN_WITH_DURATION) analyzer_star_drums_samples_shard_$* env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_EGMD_MAX_WINDOWS_PER_RECORDING=4 MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT="$(STAR_DRUMS_MIN_WINDOW_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_SHARD_COUNT="$(STAR_DRUMS_SHARDS)" MUSIC_ANALYZER_EGMD_SHARD_INDEX="$$shard" $(BUILD_DIR)/analyzer_egmd > "$(BUILD_DIR)/star_drums_samples_shard_$*.out" 2> "$(BUILD_DIR)/star_drums_samples_shard_$*.err"

analyze-star-drums-misses: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/analyze_egmd_misses.py
	env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(STAR_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_MISSES=1 MUSIC_ANALYZER_EGMD_VERBOSE_MISS_LIMIT=120 MUSIC_ANALYZER_EGMD_VERBOSE_FALSE_POSITIVES=1 MUSIC_ANALYZER_EGMD_VERBOSE_FALSE_POSITIVE_LIMIT=120 $(BUILD_DIR)/analyzer_egmd > "$(STAR_DRUMS_MISS_LOG).summary" 2> "$(STAR_DRUMS_MISS_LOG)"
	$(PYTHON) scripts/analyze_egmd_misses.py "$(STAR_DRUMS_MISS_LOG)"

.PHONY: analyze-star-drum-windows evaluate-star-drum-windows
analyze-star-drum-windows: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples
	env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(STAR_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOWS=1 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOW_LIMIT=4000 $(BUILD_DIR)/analyzer_egmd > "$(STAR_DRUMS_MISS_LOG).windows.summary" 2> "$(STAR_DRUMS_MISS_LOG).windows"
	@printf '%s\n' "STAR drum all-window log: $(STAR_DRUMS_MISS_LOG).windows"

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
