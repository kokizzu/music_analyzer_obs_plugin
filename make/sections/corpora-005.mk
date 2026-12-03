
$(PHILHARMONIA_DETECTED_ATTRIBUTE_ROWS): $(PHILHARMONIA_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(PHILHARMONIA_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug > "$@"

$(PHILHARMONIA_MISS_ATTRIBUTE_ROWS): $(PHILHARMONIA_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(PHILHARMONIA_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug --status miss > "$@"

analyze-philharmonia-attributes: $(PHILHARMONIA_DETECTED_ATTRIBUTE_ROWS) $(PHILHARMONIA_MISS_ATTRIBUTE_ROWS)
	@printf '%s\n' "Philharmonia attribute rows:"
	@printf '%s\n' "  $(PHILHARMONIA_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(PHILHARMONIA_MISS_ATTRIBUTE_ROWS)"

prepare-philharmonia-samples-full: scripts/prepare_philharmonia_samples.py download-philharmonia-samples | $(BUILD_DIR)
	PHILHARMONIA_SOURCE_DIR="$(PHILHARMONIA_SOURCE_DIR)" PHILHARMONIA_SAMPLE_DIR="$(PHILHARMONIA_FULL_SAMPLE_DIR)" PHILHARMONIA_SAMPLE_LIMIT="$(PHILHARMONIA_FULL_SAMPLE_LIMIT)" FFMPEG="$(FFMPEG)" $(PYTHON) scripts/prepare_philharmonia_samples.py --source "$(PHILHARMONIA_SOURCE_DIR)" --output "$(PHILHARMONIA_FULL_SAMPLE_DIR)" --limit "$(PHILHARMONIA_FULL_SAMPLE_LIMIT)" --min-samples "$(PHILHARMONIA_FULL_MIN_SAMPLES)" --progress-every "$(PHILHARMONIA_FULL_PROGRESS_EVERY)" --ffmpeg "$(FFMPEG)"

$(PHILHARMONIA_FULL_SAMPLE_DIR)/manifest.tsv: scripts/prepare_philharmonia_samples.py download-philharmonia-samples | $(BUILD_DIR)
	+$(MAKE) prepare-philharmonia-samples-full
	@test -f "$(PHILHARMONIA_FULL_SAMPLE_DIR)/manifest.tsv"

test-philharmonia-samples-full test-philharmonia-samples-full-parallel: REAL_NOTE_SAMPLE_TAG := philharmonia_full
test-philharmonia-samples-full test-philharmonia-samples-full-parallel: REAL_NOTE_SAMPLE_ROOT := $(PHILHARMONIA_FULL_SAMPLE_DIR)
test-philharmonia-samples-full test-philharmonia-samples-full-parallel: REAL_NOTE_SAMPLE_REQUIRED_SAMPLES := $(PHILHARMONIA_FULL_MIN_SAMPLES)
test-philharmonia-samples-full test-philharmonia-samples-full-parallel: REAL_NOTE_SAMPLE_MIN_BASS := $(PHILHARMONIA_FULL_MIN_BASS)
test-philharmonia-samples-full test-philharmonia-samples-full-parallel: REAL_NOTE_SAMPLE_MIN_GUITAR := $(PHILHARMONIA_FULL_MIN_GUITAR)
test-philharmonia-samples-full test-philharmonia-samples-full-parallel: REAL_NOTE_SAMPLE_MIN_OTHER := $(PHILHARMONIA_FULL_MIN_OTHER)
test-philharmonia-samples-full test-philharmonia-samples-full-parallel: REAL_NOTE_SAMPLE_MAX_FAILURES := $(PHILHARMONIA_FULL_MAX_FAILURES)
test-philharmonia-samples-full: test-philharmonia-samples-full-parallel

test-philharmonia-samples-full-parallel: $(BUILD_DIR)/analyzer_real_note_samples prepare-philharmonia-samples-full scripts/run_with_duration.sh scripts/check_real_note_sample_shards.py
	+$(RUN_REAL_NOTE_SAMPLE_SHARDS)

$(PHILHARMONIA_FULL_ATTRIBUTE_TSV): FORCE $(BUILD_DIR)/analyzer_real_note_samples $(PHILHARMONIA_FULL_SAMPLE_DIR)/manifest.tsv scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	# The sample drive can retain objects with future timestamps; force the
	# analyzer link before measuring so this report always reflects source.
	+$(MAKE) -B $(BUILD_DIR)/analyzer_real_note_samples
	+$(SHELL) scripts/run_with_lock.sh "$(PHILHARMONIA_FULL_ATTRIBUTE_LOCK_DIR)" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$@" "$(MAKE)" "$(REAL_NOTE_SAMPLE_TEST_MAKE_JOBS)" $(PHILHARMONIA_FULL_ATTRIBUTE_PARTS)

$(BUILD_DIR)/philharmonia_full_attributes.shard-%.tsv: FORCE $(BUILD_DIR)/analyzer_real_note_samples $(PHILHARMONIA_FULL_SAMPLE_DIR)/manifest.tsv scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_philharmonia_full_attributes_shard_$* env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(PHILHARMONIA_FULL_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(PHILHARMONIA_FULL_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=120 MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(REAL_NOTE_SAMPLE_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX="$*" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/philharmonia_full_attributes.shard-$*.out" 2> "$(BUILD_DIR)/philharmonia_full_attributes.shard-$*.err"

$(PHILHARMONIA_FULL_DETECTED_ATTRIBUTE_ROWS): $(PHILHARMONIA_FULL_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug > "$@"

$(PHILHARMONIA_FULL_MISS_ATTRIBUTE_ROWS): $(PHILHARMONIA_FULL_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug --status miss > "$@"

analyze-philharmonia-full-attributes: $(PHILHARMONIA_FULL_DETECTED_ATTRIBUTE_ROWS) $(PHILHARMONIA_FULL_MISS_ATTRIBUTE_ROWS)
	@printf '%s\n' "Philharmonia full attribute rows:"
	@printf '%s\n' "  $(PHILHARMONIA_FULL_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(PHILHARMONIA_FULL_MISS_ATTRIBUTE_ROWS)"

analyze-philharmonia-full-exact-midi-misses: scripts/analyze_exact_midi_misses.py
	@test -f "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(PHILHARMONIA_FULL_ATTRIBUTE_TSV); run make test-philharmonia-samples-full first"; exit 2; }
	$(PYTHON) scripts/analyze_exact_midi_misses.py "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" $(if $(EXACT_MIDI_SAMPLE_ID),--sample-id "$(EXACT_MIDI_SAMPLE_ID)") $(if $(EXACT_MIDI_PRE_OFFSET),--pre-offset "$(EXACT_MIDI_PRE_OFFSET)") $(if $(EXACT_MIDI_SAME_PC_OFFSET),--same-pc-offset "$(EXACT_MIDI_SAME_PC_OFFSET)") $(if $(EXACT_MIDI_SOURCE),--source "$(EXACT_MIDI_SOURCE)") $(if $(EXACT_MIDI_RAW_OFFSET),--raw-offset "$(EXACT_MIDI_RAW_OFFSET)")

# Silent one-sample runtime trace for measured Philharmonia octave/error clusters.
inspect-philharmonia-full-debug-cached: $(BUILD_DIR)/analyzer_real_note_samples
	@test -n "$(PHILHARMONIA_FULL_DEBUG_SAMPLE_ID)" || { printf '%s\n' "set PHILHARMONIA_FULL_DEBUG_SAMPLE_ID to a manifest sample id"; exit 2; }
	@test -s "$(PHILHARMONIA_FULL_SAMPLE_DIR)/manifest.tsv" || { printf '%s\n' "missing $(PHILHARMONIA_FULL_SAMPLE_DIR)/manifest.tsv; prepare samples separately before inspecting"; exit 2; }
	@rm -f "$(PHILHARMONIA_FULL_DEBUG_ATTRIBUTE_TSV)"
	env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(PHILHARMONIA_FULL_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES=1 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_DEBUG_SAMPLE_ID="$(PHILHARMONIA_FULL_DEBUG_SAMPLE_ID)" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(PHILHARMONIA_FULL_DEBUG_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(PHILHARMONIA_FULL_DEBUG_ATTRIBUTE_TSV)" --sample-id "$(PHILHARMONIA_FULL_DEBUG_SAMPLE_ID)" $(REAL_NOTE_ATTRIBUTE_SUMMARY_ARGS)

test-analyze-exact-midi-misses: tests/test_analyze_exact_midi_misses.py scripts/analyze_exact_midi_misses.py
	$(PYTHON) tests/test_analyze_exact_midi_misses.py

# These are explicitly derived samples: real Philharmonia violin recordings
# shifted down one octave for coverage of sample-playback/pitch-shifted timbres.
# They are intentionally kept out of aggregate real-world accuracy dashboards.
prepare-pitch-shifted-violin-samples: scripts/prepare_pitch_shifted_violin_samples.py $(PITCH_SHIFTED_VIOLIN_SOURCE_MANIFEST) | $(BUILD_DIR)
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR="$(notdir $(PITCH_SHIFTED_VIOLIN_SAMPLE_DIR))"
	$(PYTHON) scripts/prepare_pitch_shifted_violin_samples.py --source-manifest "$(PITCH_SHIFTED_VIOLIN_SOURCE_MANIFEST)" --output "$(PITCH_SHIFTED_VIOLIN_SAMPLE_DIR)" --per-midi "$(PITCH_SHIFTED_VIOLIN_PER_MIDI)" --ffmpeg "$(FFMPEG)"

$(PITCH_SHIFTED_VIOLIN_SAMPLE_DIR)/manifest.tsv: scripts/prepare_pitch_shifted_violin_samples.py $(PITCH_SHIFTED_VIOLIN_SOURCE_MANIFEST) | $(BUILD_DIR)
	+$(MAKE) prepare-pitch-shifted-violin-samples

test-pitch-shifted-violin-samples test-pitch-shifted-violin-samples-parallel: REAL_NOTE_SAMPLE_TAG := pitchshifted_violin
test-pitch-shifted-violin-samples test-pitch-shifted-violin-samples-parallel: REAL_NOTE_SAMPLE_ROOT := $(PITCH_SHIFTED_VIOLIN_SAMPLE_DIR)
