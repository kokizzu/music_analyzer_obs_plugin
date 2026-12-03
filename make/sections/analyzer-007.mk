
filter-hf-drum-primary-attribute-rows: $(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS) scripts/filter_drum_attribute_rows.py
	$(PYTHON) scripts/filter_drum_attribute_rows.py "$(HF_DRUM_KIT_PRIMARY_ATTRIBUTE_ROWS)" $(FILTER_DRUM_ATTRIBUTE_ARGS)

filter-drum-full-attribute-rows: $(BUILD_DIR)/drum_full_attribute_rows.tsv scripts/filter_drum_attribute_rows.py
	$(PYTHON) scripts/filter_drum_attribute_rows.py "$(BUILD_DIR)/drum_full_attribute_rows.tsv" $(FILTER_DRUM_ATTRIBUTE_ARGS)

filter-drum-full-exact-attribute-rows: $(DRUM_FULL_EXACT_ATTRIBUTE_ROWS) scripts/filter_drum_attribute_rows.py
	$(PYTHON) scripts/filter_drum_attribute_rows.py "$(DRUM_FULL_EXACT_ATTRIBUTE_ROWS)" $(FILTER_DRUM_ATTRIBUTE_ARGS)

measure-analyzer-attributes: analyze-instrument-sample-attributes analyze-real-note-attributes analyze-guitar-chord-mix-attributes analyze-drum-primary-misses analyze-mdb-drum-attributes
	@printf '%s\n' ""
	@printf '%s\n' "measurement report files:"
	@printf '%s\n' "  instrument TSV: $(BUILD_DIR)/instrument_sample_attributes.tsv"
	@printf '%s\n' "  real-note TSV: $(BUILD_DIR)/real_note_full_mix_attributes.tsv"
	@printf '%s\n' "  guitar chord TSV: $(BUILD_DIR)/guitar_chord_mix_attributes.tsv"
	@printf '%s\n' "  drum primary logs: $(BUILD_DIR)/*_primary_debug.err"
	@printf '%s\n' "  MDB drum log: $(MDB_DRUMS_MISS_LOG)"
	@printf '%s\n' ""
	@printf '%s\n' "real-note detailed non-hit attributes:"
	$(PYTHON) scripts/summarize_real_note_attributes.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(MEASURE_REAL_NOTE_ARGS)
	@printf '%s\n' ""
	@printf '%s\n' "generated sample owner attribute buckets:"
	$(PYTHON) scripts/inspect_instrument_sample_owner_buckets.py "$(BUILD_DIR)/instrument_sample_attributes.tsv" $(MEASURE_INSTRUMENT_OWNER_ARGS)
	@printf '%s\n' ""
	@printf '%s\n' "guitar chord miss attribute buckets:"
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" $(MEASURE_GUITAR_BUCKET_ARGS)

$(INSTRUMENT_DETECTED_ATTRIBUTE_ROWS): $(BUILD_DIR)/instrument_sample_attributes.tsv scripts/inspect_instrument_sample_owner_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_instrument_sample_owner_buckets.py "$(BUILD_DIR)/instrument_sample_attributes.tsv" --dump-rows > "$@"

$(REAL_NOTE_DETECTED_ATTRIBUTE_ROWS): $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --dump-rows > "$@"

$(REAL_NOTE_MISS_ATTRIBUTE_ROWS): $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --dump-rows --misses-only > "$@"

$(GUITAR_CHORD_DETECTED_ATTRIBUTE_ROWS): $(BUILD_DIR)/guitar_chord_mix_attributes.tsv scripts/inspect_guitarset_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" --dump-rows > "$@"

$(GUITAR_CHORD_MISS_ATTRIBUTE_ROWS): $(BUILD_DIR)/guitar_chord_mix_attributes.tsv scripts/inspect_guitarset_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_guitarset_attribute_buckets.py "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" --dump-rows --misses-only > "$@"

measure-analyzer-attribute-rows:
	+$(MAKE) $(MEASURE_ANALYZER_MAKE_JOBS) analyze-instrument-sample-attributes analyze-real-note-attributes analyze-guitar-chord-mix-attributes analyze-drum-primary-attribute-rows
	+$(MAKE) $(MEASURE_ANALYZER_MAKE_JOBS) $(MEASURE_ANALYZER_ROW_DUMPS)
	@printf '%s\n' "attribute row dumps:"
	@printf '%s\n' "  $(INSTRUMENT_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(REAL_NOTE_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(REAL_NOTE_MISS_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(GUITAR_CHORD_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(GUITAR_CHORD_MISS_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv"
	@if [ -f "$(BUILD_DIR)/drum_full_attribute_rows.tsv" ]; then printf '%s\n' "  $(BUILD_DIR)/drum_full_attribute_rows.tsv"; else printf '%s\n' "  full drum rows skipped; run make measure-analyzer-attribute-rows-full for exhaustive drum rows"; fi

measure-analyzer-attribute-rows-full: measure-analyzer-attribute-rows analyze-drum-rule-grid $(BUILD_DIR)/drum_full_attribute_rows.tsv
	@printf '%s\n' "full drum attribute row dump:"
	@printf '%s\n' "  $(BUILD_DIR)/drum_full_attribute_rows.tsv"

require-cached-analyzer-attribute-rows:
	@missing=0; for rows in $(CACHED_ANALYZER_PATTERN_INPUT_PATHS); do if [ ! -f "$$rows" ]; then printf '%s\n' "missing cached analyzer pattern input: $$rows"; missing=1; fi; done; if [ "$$missing" -ne 0 ]; then printf '%s\n' "run make measure-analyzer-attribute-rows to regenerate cached analyzer rows"; exit 2; fi

refresh-analyzer-detected-attribute-rows: scripts/refresh_analyzer_detected_attribute_rows.py
	$(PYTHON) scripts/refresh_analyzer_detected_attribute_rows.py --build-dir "$(BUILD_DIR)" --python "$(PYTHON)" --jobs "$(REFRESH_ANALYZER_ATTRIBUTE_JOBS)"

print-analyzer-detected-attributes: $(MEASURE_ANALYZER_ROW_DUMPS) $(REAL_NOTE_SAMPLE_ATTRIBUTE_EXTRA_DEPS) $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv scripts/print_analyzer_detected_attributes.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_detected_attributes $(PYTHON) scripts/print_analyzer_detected_attributes.py --instrument "$(INSTRUMENT_DETECTED_ATTRIBUTE_ROWS)" --real-note "$(REAL_NOTE_DETECTED_ATTRIBUTE_ROWS)" --guitar-chord "$(GUITAR_CHORD_DETECTED_ATTRIBUTE_ROWS)" --drum-primary "$(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv" --drum-full "$(BUILD_DIR)/drum_full_attribute_rows.tsv" $(REAL_NOTE_SAMPLE_ATTRIBUTE_EXTRA_ARGS) $(ATTRIBUTE_ROW_REPORT_ARGS) $(PRINT_ANALYZER_DETECTED_ATTRIBUTES_ARGS)

print-analyzer-detected-attributes-cached: scripts/print_analyzer_detected_attributes.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_detected_attributes_cached $(PYTHON) scripts/print_analyzer_detected_attributes.py --instrument "$(INSTRUMENT_DETECTED_ATTRIBUTE_ROWS)" --real-note "$(REAL_NOTE_DETECTED_ATTRIBUTE_ROWS)" --guitar-chord "$(GUITAR_CHORD_DETECTED_ATTRIBUTE_ROWS)" --drum-primary "$(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv" --drum-full "$(BUILD_DIR)/drum_full_attribute_rows.tsv" $(REAL_NOTE_SAMPLE_ATTRIBUTE_EXTRA_ARGS) $(ATTRIBUTE_ROW_REPORT_ARGS) $(PRINT_ANALYZER_DETECTED_ATTRIBUTES_ARGS)

measure-analyzer-detected-attributes: measure-analyzer-attribute-rows
	+$(MAKE) print-analyzer-detected-attributes

measure-analyzer-detected-attributes-full: measure-analyzer-attribute-rows-full
	+$(MAKE) print-analyzer-detected-attributes

$(MEASURE_ANALYZER_PATTERN_DETECTED_REPORT): FORCE $(MEASURE_ANALYZER_ROW_DUMPS) $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv scripts/print_analyzer_detected_attributes.py | $(BUILD_DIR)
	+@tmp="$@.$$$$.tmp"; $(MAKE) print-analyzer-detected-attributes > "$$tmp" && mv "$$tmp" "$@"

$(MEASURE_ANALYZER_PATTERN_SUMMARY_REPORT): FORCE $(MEASURE_ANALYZER_ROW_DUMPS) $(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv scripts/report_analyzer_attribute_patterns.py | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; $(PYTHON) scripts/report_analyzer_attribute_patterns.py --instrument "$(INSTRUMENT_DETECTED_ATTRIBUTE_ROWS)" --real-note "$(REAL_NOTE_DETECTED_ATTRIBUTE_ROWS)" --guitar-chord "$(GUITAR_CHORD_DETECTED_ATTRIBUTE_ROWS)" --drum "$(BUILD_DIR)/drum_primary_miss_attribute_rows.tsv" $(PATTERN_REPORT_ARGS) > "$$tmp" && mv "$$tmp" "$@"


$(MEASURE_ANALYZER_PATTERN_INSTRUMENT_OWNER_REPORT): FORCE $(BUILD_DIR)/instrument_sample_attributes.tsv scripts/find_instrument_owner_patterns.py | $(BUILD_DIR)
	+@tmp="$@.$$$$.tmp"; { printf '%s\n' ""; printf '%s\n' "generated instrument owner pattern candidates:"; $(MAKE) find-instrument-owner-patterns PATTERN_ARGS="$(MEASURE_INSTRUMENT_PATTERN_ARGS)"; } > "$$tmp" && mv "$$tmp" "$@"

$(MEASURE_ANALYZER_PATTERN_INSTRUMENT_STATUS_REPORT): FORCE $(BUILD_DIR)/instrument_sample_attributes.tsv scripts/find_instrument_owner_patterns.py | $(BUILD_DIR)
	+@tmp="$@.$$$$.tmp"; { printf '%s\n' ""; printf '%s\n' "generated instrument final-status pattern candidates:"; $(MAKE) find-instrument-status-patterns PATTERN_ARGS="$(MEASURE_INSTRUMENT_STATUS_PATTERN_ARGS)"; } > "$$tmp" && mv "$$tmp" "$@"

$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_SUMMARY_REPORT): FORCE $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/summarize_real_note_attributes.py | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; { printf '%s\n' ""; printf '%s\n' "real-note full-mix coverage summary:"; $(PYTHON) scripts/summarize_real_note_attributes.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" $(MEASURE_REAL_NOTE_SUMMARY_ARGS); } > "$$tmp" && mv "$$tmp" "$@"

$(MEASURE_ANALYZER_PATTERN_REAL_NOTE_REPORT): FORCE $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/find_real_note_attribute_patterns.py | $(BUILD_DIR)
	+@tmp="$@.$$$$.tmp"; { printf '%s\n' ""; printf '%s\n' "real-note full-mix pattern candidates:"; $(MAKE) find-real-note-attribute-patterns PATTERN_ARGS="$(MEASURE_REAL_NOTE_PATTERN_ARGS)"; } > "$$tmp" && mv "$$tmp" "$@"
