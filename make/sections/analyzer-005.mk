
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


analyze-medley-solos-attributes: $(MEDLEY_SOLOS_ATTRIBUTE_TSV) scripts/summarize_instrument_family_attributes.py
	$(PYTHON) scripts/summarize_instrument_family_attributes.py "$(MEDLEY_SOLOS_ATTRIBUTE_TSV)"
	@printf '%s\n' "Medley Solos attribute TSV: $(MEDLEY_SOLOS_ATTRIBUTE_TSV)"

analyze-medley-solos-attributes-cached: scripts/summarize_instrument_family_attributes.py
	@test -s "$(MEDLEY_SOLOS_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MEDLEY_SOLOS_ATTRIBUTE_TSV); run make refresh-medley-solos-attributes-cached first"; exit 2; }
	$(PYTHON) scripts/summarize_instrument_family_attributes.py "$(MEDLEY_SOLOS_ATTRIBUTE_TSV)"
	@printf '%s\n' "Medley Solos cached attribute TSV: $(MEDLEY_SOLOS_ATTRIBUTE_TSV)"

inspect-medley-solos-misses: $(MEDLEY_SOLOS_ATTRIBUTE_TSV) scripts/inspect_instrument_family_misses.py
	$(PYTHON) scripts/inspect_instrument_family_misses.py "$(MEDLEY_SOLOS_ATTRIBUTE_TSV)"

inspect-medley-solos-misses-cached: scripts/inspect_instrument_family_misses.py
	@test -s "$(MEDLEY_SOLOS_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MEDLEY_SOLOS_ATTRIBUTE_TSV); run make inspect-medley-solos-misses first"; exit 2; }
	$(PYTHON) scripts/inspect_instrument_family_misses.py "$(MEDLEY_SOLOS_ATTRIBUTE_TSV)"

inspect-medley-solos-debug-cached: $(BUILD_DIR)/analyzer_instrument_family_samples
	@test -n "$(MEDLEY_SOLOS_DEBUG_SAMPLE_ID)" || { printf '%s\n' "set MEDLEY_SOLOS_DEBUG_SAMPLE_ID to a manifest sample id"; exit 2; }
	@test -s "$(MEDLEY_SOLOS_SAMPLE_DIR)/manifest.tsv" || { printf '%s\n' "missing $(MEDLEY_SOLOS_SAMPLE_DIR)/manifest.tsv; run make prepare-medley-solos-samples first"; exit 2; }
	env MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLE_ROOT="$(MEDLEY_SOLOS_SAMPLE_DIR)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_FAMILY_REQUIRED_SAMPLES=1 MUSIC_ANALYZER_INSTRUMENT_FAMILY_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLE_ID="$(MEDLEY_SOLOS_DEBUG_SAMPLE_ID)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_DEBUG_SAMPLE_ID="$(MEDLEY_SOLOS_DEBUG_SAMPLE_ID)" $(BUILD_DIR)/analyzer_instrument_family_samples

test-medley-solos-samples-serial: $(BUILD_DIR)/analyzer_instrument_family_samples prepare-medley-solos-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_medley_solos_samples env MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_FAMILY_REQUIRED_SAMPLES="$(MEDLEY_SOLOS_MIN_SAMPLES)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLE_ROOT="$(MEDLEY_SOLOS_SAMPLE_DIR)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_MIN_RECALL_PERCENT="$(MEDLEY_SOLOS_MIN_RECALL_PERCENT)" $(BUILD_DIR)/analyzer_instrument_family_samples
