

measure-tinysol-flute-full-mix: $(BUILD_DIR)/analyzer_real_note_samples prepare-tinysol-flute-full-mix-fixture scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_tinysol_flute_full_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(TINYSOL_FLUTE_FULL_MIX_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(TINYSOL_FLUTE_FULL_MIX_FIXTURE_DIR)" MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=40 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(TINYSOL_FLUTE_FULL_MIX_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples > "$(TINYSOL_FLUTE_FULL_MIX_OUTPUT)"
	@cat "$(TINYSOL_FLUTE_FULL_MIX_OUTPUT)"

find-tinysol-flute-full-mix-row-confusion-patterns: $(TINYSOL_FLUTE_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(TINYSOL_FLUTE_FULL_MIX_ATTRIBUTE_TSV)" --bucket-status row_confusion --jobs "$(REAL_NOTE_PATTERN_JOBS)" --top-buckets 8 --limit 8 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 3 --beam-width 240 --show-examples 3 --profile-fields 5

find-tinysol-sax-full-mix-first-row-confusion-patterns: $(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV)" --bucket-status first_row_confusion --jobs "$(REAL_NOTE_PATTERN_JOBS)" --top-buckets 8 --limit 8 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 3 --beam-width 240 --show-examples 3 --profile-fields 5

test-iowa-orchestra-full-samples test-iowa-orchestra-full-samples-parallel: REAL_NOTE_SAMPLE_TAG := iowa_orchestra_full
test-iowa-orchestra-full-samples test-iowa-orchestra-full-samples-parallel: REAL_NOTE_SAMPLE_ROOT := $(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)
test-iowa-orchestra-full-samples test-iowa-orchestra-full-samples-parallel: REAL_NOTE_SAMPLE_REQUIRED_SAMPLES := $(IOWA_ORCHESTRA_FULL_MIN_SAMPLES)
test-iowa-orchestra-full-samples test-iowa-orchestra-full-samples-parallel: REAL_NOTE_SAMPLE_MIN_BASS := $(IOWA_ORCHESTRA_FULL_MIN_BASS)
test-iowa-orchestra-full-samples test-iowa-orchestra-full-samples-parallel: REAL_NOTE_SAMPLE_MIN_OTHER := $(IOWA_ORCHESTRA_FULL_MIN_OTHER)
test-iowa-orchestra-full-samples test-iowa-orchestra-full-samples-parallel: REAL_NOTE_SAMPLE_MAX_FAILURES := $(IOWA_ORCHESTRA_FULL_MAX_FAILURES)
test-iowa-orchestra-full-samples test-iowa-orchestra-full-samples-parallel: REAL_NOTE_SAMPLE_MAX_FAILURE_LINES := 120
test-iowa-orchestra-full-samples: test-iowa-orchestra-full-samples-parallel

test-iowa-orchestra-full-samples-parallel: $(BUILD_DIR)/analyzer_real_note_samples prepare-iowa-orchestra-full-samples scripts/run_with_duration.sh scripts/check_real_note_sample_shards.py
	+$(RUN_REAL_NOTE_SAMPLE_SHARDS)

$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV): $(BUILD_DIR)/analyzer_real_note_samples $(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	+$(SHELL) scripts/run_with_lock.sh "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_LOCK_DIR)" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$@" "$(MAKE)" "$(REAL_NOTE_SAMPLE_TEST_MAKE_JOBS)" $(IOWA_ORCHESTRA_FULL_ATTRIBUTE_PARTS)

$(BUILD_DIR)/iowa_orchestra_full_attributes.shard-%.tsv: FORCE $(BUILD_DIR)/analyzer_real_note_samples $(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_iowa_orchestra_full_attributes_shard_$* env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(IOWA_ORCHESTRA_FULL_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=120 MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(REAL_NOTE_SAMPLE_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX="$*" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/iowa_orchestra_full_attributes.shard-$*.out" 2> "$(BUILD_DIR)/iowa_orchestra_full_attributes.shard-$*.err"

$(IOWA_ORCHESTRA_FULL_DETECTED_ATTRIBUTE_ROWS): $(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug > "$@"

$(IOWA_ORCHESTRA_FULL_MISS_ATTRIBUTE_ROWS): $(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug --status miss > "$@"

analyze-iowa-orchestra-full-attributes: $(IOWA_ORCHESTRA_FULL_DETECTED_ATTRIBUTE_ROWS) $(IOWA_ORCHESTRA_FULL_MISS_ATTRIBUTE_ROWS)
	@printf '%s\n' "Iowa orchestra full attribute rows:"
	@printf '%s\n' "  $(IOWA_ORCHESTRA_FULL_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(IOWA_ORCHESTRA_FULL_MISS_ATTRIBUTE_ROWS)"

analyze-iowa-orchestra-full-exact-midi-misses: scripts/analyze_exact_midi_misses.py
	@test -f "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV); run make analyze-iowa-orchestra-full-attributes first"; exit 2; }
	$(PYTHON) scripts/analyze_exact_midi_misses.py "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" $(if $(EXACT_MIDI_SAMPLE_ID),--sample-id "$(EXACT_MIDI_SAMPLE_ID)") $(if $(EXACT_MIDI_PRE_OFFSET),--pre-offset "$(EXACT_MIDI_PRE_OFFSET)") $(if $(EXACT_MIDI_SAME_PC_OFFSET),--same-pc-offset "$(EXACT_MIDI_SAME_PC_OFFSET)") $(if $(EXACT_MIDI_SOURCE),--source "$(EXACT_MIDI_SOURCE)") $(if $(EXACT_MIDI_RAW_OFFSET),--raw-offset "$(EXACT_MIDI_RAW_OFFSET)")

summarize-iowa-orchestra-full-attributes: $(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV) scripts/summarize_real_note_attributes.py
	$(PYTHON) scripts/summarize_real_note_attributes.py "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" $(REAL_NOTE_ATTRIBUTE_SUMMARY_ARGS)
	@printf '%s\n' "attribute TSV: $(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)"

# Silent one-sample runtime trace for measured Iowa octave/error clusters.
inspect-iowa-orchestra-full-debug-cached: $(BUILD_DIR)/analyzer_real_note_samples
	@test -n "$(IOWA_ORCHESTRA_FULL_DEBUG_SAMPLE_ID)" || { printf '%s\n' "set IOWA_ORCHESTRA_FULL_DEBUG_SAMPLE_ID to a manifest sample id"; exit 2; }
	@test -s "$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv" || { printf '%s\n' "missing $(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv; prepare samples separately before inspecting"; exit 2; }
	@rm -f "$(IOWA_ORCHESTRA_FULL_DEBUG_ATTRIBUTE_TSV)"
	env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES=1 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_DEBUG_SAMPLE_ID="$(IOWA_ORCHESTRA_FULL_DEBUG_SAMPLE_ID)" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(IOWA_ORCHESTRA_FULL_DEBUG_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(IOWA_ORCHESTRA_FULL_DEBUG_ATTRIBUTE_TSV)" --sample-id "$(IOWA_ORCHESTRA_FULL_DEBUG_SAMPLE_ID)" $(REAL_NOTE_ATTRIBUTE_SUMMARY_ARGS)

download-idmt-bass-lines-samples: $(IDMT_BASS_LINES_ARCHIVE)

.PHONY: inspect-idmt-bass-tempo-metadata test-inspect-idmt-bass-tempo-metadata
inspect-idmt-bass-tempo-metadata: $(IDMT_BASS_LINES_ARCHIVE) scripts/inspect_idmt_bass_tempo_metadata.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_idmt_bass_tempo_metadata.py --archive "$(IDMT_BASS_LINES_ARCHIVE)" --output "$(IDMT_BASS_LINES_TEMPO_METADATA)"

test-inspect-idmt-bass-tempo-metadata: tests/test_inspect_idmt_bass_tempo_metadata.py scripts/inspect_idmt_bass_tempo_metadata.py
	$(PYTHON) tests/test_inspect_idmt_bass_tempo_metadata.py

$(IDMT_BASS_LINES_ARCHIVE): | $(BUILD_DIR)
	mkdir -p "$(IDMT_BASS_LINES_SOURCE_DIR)"
	if [ ! -s "$(IDMT_BASS_LINES_ARCHIVE)" ] || ! $(PYTHON) -m zipfile -t "$(IDMT_BASS_LINES_ARCHIVE)" >/dev/null 2>&1; then curl -fL -C - -o "$(IDMT_BASS_LINES_ARCHIVE)" "$(IDMT_BASS_LINES_URL)"; fi
	$(PYTHON) -m zipfile -t "$(IDMT_BASS_LINES_ARCHIVE)" >/dev/null
