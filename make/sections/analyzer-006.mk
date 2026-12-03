
.PHONY: test-inspect-real-a2s-sax-scale
test-inspect-real-a2s-sax-scale: tests/test_inspect_real_a2s_sax_scale.py scripts/inspect_real_a2s_sax_scale.py
	$(PYTHON) tests/test_inspect_real_a2s_sax_scale.py

.PHONY: prepare-real-a2s-tenor-scale-probes prepare-real-a2s-tenor-scale-probes-cached test-prepare-real-a2s-tenor-scale-probes measure-real-a2s-tenor-scale-probes analyze-real-a2s-tenor-scale-probes find-real-a2s-tenor-scale-routing-patterns
prepare-real-a2s-tenor-scale-probes: extract-real-a2s-sax-scale-probes extract-real-a2s-sax-metadata scripts/prepare_real_a2s_sax_scale_fixture.py
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=real_a2s_tenor_scale_fixture
	$(PYTHON) scripts/prepare_real_a2s_sax_scale_fixture.py $(REAL_A2S_SAX_TENOR_SCALE_INPUTS) $(REAL_A2S_SAX_TENOR_EXERCISE_INPUTS) --output "$(REAL_A2S_SAX_SCALE_FIXTURE_DIR)" --ffmpeg "$(FFMPEG)" --midi-offset "$(REAL_A2S_SAX_SCALE_MIDI_OFFSET)"

prepare-real-a2s-tenor-scale-probes-cached: scripts/prepare_real_a2s_sax_scale_fixture.py
	@for recording in $(REAL_A2S_SAX_TENOR_MAJOR_SCALE_PROBES); do test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/$$recording.wav" || { printf '%s\n' "missing scale probe; run make extract-real-a2s-sax-scale-probes first"; exit 2; }; done
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex1.wav" || { printf '%s\n' "missing exercise probe; run make extract-real-a2s-sax-exercise-probes first"; exit 2; }
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex2.wav" || { printf '%s\n' "missing exercise probe; run make extract-real-a2s-sax-exercise-probes first"; exit 2; }
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex3.wav" || { printf '%s\n' "missing exercise probe; run make extract-real-a2s-sax-exercise-probes first"; exit 2; }
	@for recording in $(REAL_A2S_SAX_TENOR_MAJOR_SCALE_PROBES); do test -s "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/$$recording.krn" || { printf '%s\n' "missing tenor score; run make extract-real-a2s-sax-metadata first"; exit 2; }; done
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=real_a2s_tenor_scale_fixture
	$(PYTHON) scripts/prepare_real_a2s_sax_scale_fixture.py $(REAL_A2S_SAX_TENOR_SCALE_INPUTS) $(REAL_A2S_SAX_TENOR_EXERCISE_INPUTS) --output "$(REAL_A2S_SAX_SCALE_FIXTURE_DIR)" --ffmpeg "$(FFMPEG)" --midi-offset "$(REAL_A2S_SAX_SCALE_MIDI_OFFSET)"

test-prepare-real-a2s-tenor-scale-probes: tests/test_prepare_real_a2s_sax_scale_fixture.py scripts/prepare_real_a2s_sax_scale_fixture.py
	$(PYTHON) tests/test_prepare_real_a2s_sax_scale_fixture.py

measure-real-a2s-tenor-scale-probes: $(BUILD_DIR)/analyzer_real_note_samples prepare-real-a2s-tenor-scale-probes-cached | $(BUILD_DIR)
	env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(REAL_A2S_SAX_SCALE_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(REAL_A2S_SAX_SCALE_FIXTURE_DIR)" MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples

analyze-real-a2s-tenor-scale-probes: $(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV) scripts/analyze_exact_midi_misses.py
	$(PYTHON) scripts/analyze_exact_midi_misses.py "$(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV)" $(if $(EXACT_MIDI_SAMPLE_ID),--sample-id "$(EXACT_MIDI_SAMPLE_ID)") $(if $(EXACT_MIDI_PRE_OFFSET),--pre-offset "$(EXACT_MIDI_PRE_OFFSET)") $(if $(EXACT_MIDI_SAME_PC_OFFSET),--same-pc-offset "$(EXACT_MIDI_SAME_PC_OFFSET)") $(if $(EXACT_MIDI_SOURCE),--source "$(EXACT_MIDI_SOURCE)") $(if $(EXACT_MIDI_RAW_OFFSET),--raw-offset "$(EXACT_MIDI_RAW_OFFSET)")

find-real-a2s-tenor-scale-routing-patterns: $(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV)" --bucket-status first_row_confusion --top-buckets 6 --min-positive-samples 3 --max-negative-samples 0 --include-row-context --profile-fields 10 --show-examples 2

$(REAL_A2S_SAX_ARCHIVE): FORCE | $(BUILD_DIR)
	mkdir -p "$(REAL_A2S_SAX_SOURCE_DIR)"
	if [ -s "$(REAL_A2S_SAX_ARCHIVE)" ] && ! $(TAR) -tzf "$(REAL_A2S_SAX_ARCHIVE)" >/dev/null 2>&1; then mv -f "$(REAL_A2S_SAX_ARCHIVE)" "$(REAL_A2S_SAX_ARCHIVE).part"; fi
	if [ ! -s "$(REAL_A2S_SAX_ARCHIVE)" ] && [ -s "$(REAL_A2S_SAX_ARCHIVE).part" ] && $(TAR) -tzf "$(REAL_A2S_SAX_ARCHIVE).part" >/dev/null 2>&1; then mv "$(REAL_A2S_SAX_ARCHIVE).part" "$(REAL_A2S_SAX_ARCHIVE)"; fi
	if [ ! -s "$(REAL_A2S_SAX_ARCHIVE)" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" -c -x 8 -s 8 -k 1M --file-allocation=none --allow-overwrite=true --auto-file-renaming=false --dir "$(REAL_A2S_SAX_SOURCE_DIR)" --out "real_a2s_sax_dataset.tgz.part" "$(REAL_A2S_SAX_ARCHIVE_URL)"; else curl -fL -C - -o "$(REAL_A2S_SAX_ARCHIVE).part" "$(REAL_A2S_SAX_ARCHIVE_URL)"; fi; fi
	if [ -s "$(REAL_A2S_SAX_ARCHIVE).part" ]; then $(TAR) -tzf "$(REAL_A2S_SAX_ARCHIVE).part" >/dev/null; mv "$(REAL_A2S_SAX_ARCHIVE).part" "$(REAL_A2S_SAX_ARCHIVE)"; fi
	$(TAR) -tzf "$(REAL_A2S_SAX_ARCHIVE)" >/dev/null

$(MEDLEY_SOLOS_METADATA): | $(BUILD_DIR)
	mkdir -p "$(MEDLEY_SOLOS_SOURCE_DIR)"
	curl -fL -C - -o "$(MEDLEY_SOLOS_METADATA)" "$(MEDLEY_SOLOS_METADATA_URL)"

$(MEDLEY_SOLOS_ARCHIVE): FORCE | $(BUILD_DIR)
	mkdir -p "$(MEDLEY_SOLOS_SOURCE_DIR)"
	if [ -s "$(MEDLEY_SOLOS_ARCHIVE)" ] && ! $(TAR) -tzf "$(MEDLEY_SOLOS_ARCHIVE)" >/dev/null 2>&1; then mv -f "$(MEDLEY_SOLOS_ARCHIVE)" "$(MEDLEY_SOLOS_ARCHIVE).part"; fi
	if [ ! -s "$(MEDLEY_SOLOS_ARCHIVE)" ] && [ -s "$(MEDLEY_SOLOS_ARCHIVE).part" ] && $(TAR) -tzf "$(MEDLEY_SOLOS_ARCHIVE).part" >/dev/null 2>&1; then mv "$(MEDLEY_SOLOS_ARCHIVE).part" "$(MEDLEY_SOLOS_ARCHIVE)"; fi
	if [ ! -s "$(MEDLEY_SOLOS_ARCHIVE)" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" -c -x 8 -s 8 -k 1M --file-allocation=none --allow-overwrite=true --auto-file-renaming=false --dir "$(MEDLEY_SOLOS_SOURCE_DIR)" --out "Medley-solos-DB.tar.gz.part" "$(MEDLEY_SOLOS_URL)"; else curl -fL -C - -o "$(MEDLEY_SOLOS_ARCHIVE).part" "$(MEDLEY_SOLOS_URL)"; fi; fi
	if [ -s "$(MEDLEY_SOLOS_ARCHIVE).part" ]; then $(TAR) -tzf "$(MEDLEY_SOLOS_ARCHIVE).part" >/dev/null; mv "$(MEDLEY_SOLOS_ARCHIVE).part" "$(MEDLEY_SOLOS_ARCHIVE)"; fi
	$(TAR) -tzf "$(MEDLEY_SOLOS_ARCHIVE)" >/dev/null

prepare-medley-solos-samples: scripts/prepare_medley_solos_samples.py download-medley-solos-samples | $(BUILD_DIR)
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=medley_solos_samples
	MEDLEY_SOLOS_METADATA="$(MEDLEY_SOLOS_METADATA)" MEDLEY_SOLOS_ARCHIVE="$(MEDLEY_SOLOS_ARCHIVE)" MEDLEY_SOLOS_SAMPLE_DIR="$(MEDLEY_SOLOS_SAMPLE_DIR)" MEDLEY_SOLOS_LIMIT_PER_INSTRUMENT="$(MEDLEY_SOLOS_LIMIT_PER_INSTRUMENT)" MEDLEY_SOLOS_MIN_SAMPLES="$(MEDLEY_SOLOS_MIN_SAMPLES)" MEDLEY_SOLOS_MIN_COUNTS="$(MEDLEY_SOLOS_MIN_COUNTS)" FFMPEG="$(FFMPEG)" $(PYTHON) scripts/prepare_medley_solos_samples.py --metadata "$(MEDLEY_SOLOS_METADATA)" --archive "$(MEDLEY_SOLOS_ARCHIVE)" --output "$(MEDLEY_SOLOS_SAMPLE_DIR)" --limit-per-instrument "$(MEDLEY_SOLOS_LIMIT_PER_INSTRUMENT)" --min-samples "$(MEDLEY_SOLOS_MIN_SAMPLES)" --min-counts "$(MEDLEY_SOLOS_MIN_COUNTS)" --ffmpeg "$(FFMPEG)"

test-medley-solos-samples: test-medley-solos-samples-parallel

$(MEDLEY_SOLOS_ATTRIBUTE_TSV): $(BUILD_DIR)/analyzer_instrument_family_samples prepare-medley-solos-samples | $(BUILD_DIR)
	env MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLE_ROOT="$(MEDLEY_SOLOS_SAMPLE_DIR)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_FAMILY_REQUIRED_SAMPLES="$(MEDLEY_SOLOS_MIN_SAMPLES)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_INSTRUMENT_FAMILY_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_instrument_family_samples > "$@.out"

# Recompute metrics from the prepared corpus without forcing its download/prepare
# prerequisite.  This is safe for routine detector iterations and keeps the
# persisted report synchronized with the analyzer currently under test.
refresh-medley-solos-attributes-cached: $(BUILD_DIR)/analyzer_instrument_family_samples scripts/run_with_lock.sh | $(BUILD_DIR)
	@test -s "$(MEDLEY_SOLOS_SAMPLE_DIR)/manifest.tsv" || { printf '%s\n' "missing $(MEDLEY_SOLOS_SAMPLE_DIR)/manifest.tsv; run make prepare-medley-solos-samples first"; exit 2; }
	@rm -f "$(MEDLEY_SOLOS_ATTRIBUTE_TSV)"
	+$(SHELL) scripts/run_with_lock.sh "$(MEDLEY_SOLOS_LOCK_DIR)" -- env MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLE_ROOT="$(MEDLEY_SOLOS_SAMPLE_DIR)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_FAMILY_REQUIRED_SAMPLES="$(MEDLEY_SOLOS_MIN_SAMPLES)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_INSTRUMENT_FAMILY_ATTRIBUTE_TSV="$(MEDLEY_SOLOS_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_instrument_family_samples
