MEASURE_ANALYZER_PATTERN_DRUM_PRIMARY_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_drum_primary.txt
MEASURE_ANALYZER_PATTERN_PROTECTED_DRUM_PRIMARY_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_protected_drum_primary.txt
MEASURE_ANALYZER_PATTERN_DRUM_SPREAD_MATRIX_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_drum_spread_matrix.txt
MEASURE_ANALYZER_PATTERN_DRUM_ACTIVE_FALSE_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_drum_active_false.txt
MEASURE_ANALYZER_PATTERN_DRUM_SPREAD_EXACT_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_drum_spread_exact.txt
MEASURE_ANALYZER_PATTERN_FULL_SKIP_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_full_skip.txt
MEASURE_ANALYZER_PATTERN_FULL_DRUM_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_full_drum.txt
MEASURE_ANALYZER_PATTERN_FULL_DRUM_EXACT_REPORT := $(BUILD_DIR)/measure_analyzer_pattern_full_drum_exact.txt
MEASURE_ANALYZER_PATTERN_DRUM_PROTECTED_ROWS_STAMP := $(BUILD_DIR)/measure_analyzer_pattern_drum_protected_rows.stamp
DETECTOR_IMPROVEMENT_ROUTE_REPORT ?= $(BUILD_DIR)/detector_improvement_route_scan.txt
DETECTOR_IMPROVEMENT_ROUTE_SUMMARY ?= $(BUILD_DIR)/detector_improvement_route_summary.txt
DETECTOR_IMPROVEMENT_ROUTE_SUMMARY_ARGS ?= --min-actionable-corpora 2
DETECTOR_IMPROVEMENT_AUDIT_REPORT ?= $(BUILD_DIR)/detector_improvement_audit.txt
DETECTOR_IMPROVEMENT_AUDIT_TAIL_LINES ?= 60
DETECTOR_IMPROVEMENT_AUDIT_TARGETS ?= detector-improvement-route-summary-refresh find-protected-drum-primary-attribute-patterns find-protected-drum-full-exact-attribute-patterns find-drum-active-false-patterns-full
# Each route miner can use REAL_NOTE_PATTERN_JOBS workers itself.  Keep the
# outer fan-out bounded so several large Python process pools cannot exhaust
# memory before any protected candidate is reported.
DETECTOR_IMPROVEMENT_ROUTE_MAKE_JOBS ?= -j2
MEASURE_ANALYZER_PATTERN_SECTION_OUTPUTS := \
	$(MEASURE_ANALYZER_PATTERN_DETECTED_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_SUMMARY_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_INSTRUMENT_OWNER_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_INSTRUMENT_STATUS_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_SUMMARY_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_OWNERSHIP_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_OCTAVE_DISPLACEMENT_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_ROW_CONFUSION_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_VISUAL_ROW_CONFUSION_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_WEAK_EXPECTED_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_WEAK_VISUAL_EXPECTED_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_GUITAR_CHORD_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_GUITAR_PRIMARY_ORDER_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_GUITAR_CHORD_RECOVERY_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_GUITAR_CHORD_EXTRA_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_DRUM_PRIMARY_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_PROTECTED_DRUM_PRIMARY_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_DRUM_SPREAD_MATRIX_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_DRUM_ACTIVE_FALSE_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_DRUM_SPREAD_EXACT_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_FULL_SKIP_REPORT)
MEASURE_ANALYZER_PATTERN_FULL_SECTION_OUTPUTS := \
	$(MEASURE_ANALYZER_PATTERN_FULL_DRUM_REPORT) \
	$(MEASURE_ANALYZER_PATTERN_FULL_DRUM_EXACT_REPORT)
MEASURE_ANALYZER_CACHED_PATTERN_DETECTED_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_detected.txt
MEASURE_ANALYZER_CACHED_PATTERN_SUMMARY_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_summary.txt
MEASURE_ANALYZER_CACHED_PATTERN_INSTRUMENT_OWNER_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_instrument_owner.txt
MEASURE_ANALYZER_CACHED_PATTERN_INSTRUMENT_STATUS_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_instrument_status.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_SUMMARY_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note_summary.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_OWNERSHIP_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note_ownership.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_OCTAVE_DISPLACEMENT_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note_octave_displacement.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_ROW_CONFUSION_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note_row_confusion.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_VISUAL_ROW_CONFUSION_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note_visual_row_confusion.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_WEAK_EXPECTED_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note_weak_expected.txt
MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_WEAK_VISUAL_EXPECTED_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_real_note_weak_visual_expected.txt
MEASURE_ANALYZER_CACHED_PATTERN_GUITAR_CHORD_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_guitar_chord.txt
MEASURE_ANALYZER_CACHED_PATTERN_DRUM_PRIMARY_REPORT := $(BUILD_DIR)/measure_analyzer_cached_pattern_drum_primary.txt
MEASURE_ANALYZER_CACHED_PATTERN_CANDIDATE_SUMMARY := $(BUILD_DIR)/measure_analyzer_cached_pattern_candidate_summary.txt
MEASURE_ANALYZER_CACHED_PATTERN_COVERAGE_SUMMARY := $(BUILD_DIR)/measure_analyzer_cached_pattern_coverage_summary.txt
MEASURE_ANALYZER_CACHED_PATTERN_SECTION_OUTPUTS := \
	$(MEASURE_ANALYZER_CACHED_PATTERN_DETECTED_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_SUMMARY_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_INSTRUMENT_OWNER_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_INSTRUMENT_STATUS_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_SUMMARY_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_OWNERSHIP_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_OCTAVE_DISPLACEMENT_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_ROW_CONFUSION_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_VISUAL_ROW_CONFUSION_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_WEAK_EXPECTED_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_REAL_NOTE_WEAK_VISUAL_EXPECTED_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_GUITAR_CHORD_REPORT) \
	$(MEASURE_ANALYZER_CACHED_PATTERN_DRUM_PRIMARY_REPORT)
MEASURE_INSTRUMENT_PATTERN_ARGS ?= --limit 4 --min-positive-samples 20 --max-negative-samples 0 --max-conditions 3 --beam-width 160 --show-examples 1 --profile-fields 5
MEASURE_INSTRUMENT_STATUS_PATTERN_ARGS ?= --status-bucket miss:strings --status-bucket miss:synth --limit 4 --min-positive-samples 2 --max-negative-samples 0 --max-conditions 3 --beam-width 160 --show-examples 2 --profile-fields 5 --exclude-field program_name --exclude-field note --exclude-field raw_local_best_note
MEASURE_REAL_NOTE_PATTERN_ARGS ?= --limit 4 --min-positive-samples 3 --max-negative-samples 0 --max-conditions 3 --beam-width 160 --show-examples 1
MEASURE_REAL_NOTE_PRACTICAL_ROW_CONFUSION_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 20 --max-negative-samples 20 --max-conditions 2 --beam-width 240 --show-examples 1 --show-near-misses 4 --profile-fields 5
MEASURE_REAL_NOTE_FOCUSED_ROW_CONFUSION_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 20 --max-negative-samples 20 --max-conditions 3 --beam-width 240 --show-examples 1 --show-near-misses 4 --protected-scope all --profile-fields 5
MEASURE_REAL_NOTE_FOCUSED_VISUAL_ROW_CONFUSION_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 20 --max-negative-samples 20 --max-conditions 2 --beam-width 240 --show-examples 1 --show-near-misses 4 --protected-scope all --include-row-context --profile-fields 5
MEASURE_REAL_NOTE_COVERAGE_ROW_CONFUSION_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 2 --max-negative-samples 0 --max-conditions 3 --beam-width 160 --show-examples 4 --protected-scope all --profile-fields 5
MEASURE_REAL_NOTE_COVERAGE_VISUAL_ROW_CONFUSION_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 2 --max-negative-samples 0 --max-conditions 3 --beam-width 160 --show-examples 4 --protected-scope all --include-row-context --profile-fields 5
MEASURE_REAL_NOTE_ROW_CONFUSION_PATTERN_ARGS ?= $(MEASURE_REAL_NOTE_FOCUSED_ROW_CONFUSION_PATTERN_ARGS)
MEASURE_REAL_NOTE_OWNERSHIP_PATTERN_ARGS ?= --top-buckets 8 --limit 4 --min-positive-samples 1 --max-negative-samples 0 --max-conditions 3 --beam-width 160 --show-examples 4 --protected-scope all --profile-fields 5
MEASURE_REAL_NOTE_BROAD_VOCAL_PATTERN_ARGS ?= --limit 8 --min-positive-samples 20 --max-negative-samples 25 --max-conditions 3 --beam-width 120 --show-examples 1 --show-near-misses 4 --protected-scope all --profile-fields 5
MEASURE_REAL_NOTE_OCTAVE_DISPLACEMENT_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 20 --max-negative-samples 20 --max-conditions 3 --beam-width 240 --show-examples 1 --show-near-misses 4 --protected-scope all --include-row-context
MEASURE_REAL_NOTE_WEAK_EXPECTED_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 20 --max-negative-samples 20 --max-conditions 2 --beam-width 240 --show-examples 1 --show-near-misses 4 --protected-scope all --include-row-context --profile-fields 5
