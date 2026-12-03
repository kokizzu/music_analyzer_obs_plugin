

find-urmp-sax-full-mix-row-confusion-patterns: $(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)" --bucket-status row_confusion $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" --top-buckets 8 --limit 8 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 3 --beam-width 240 --show-examples 3 --profile-fields 5

find-urmp-sax-full-mix-first-row-confusion-patterns: $(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)" --bucket-status first_row_confusion $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" --top-buckets 8 --limit 8 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 3 --beam-width 240 --show-examples 3 --profile-fields 5

analyze-urmp-sax-exact: $(URMP_SAX_EXACT_ATTRIBUTE_TSV) scripts/analyze_exact_midi_misses.py
	$(PYTHON) scripts/analyze_exact_midi_misses.py "$(URMP_SAX_EXACT_ATTRIBUTE_TSV)" $(if $(EXACT_MIDI_SAMPLE_ID),--sample-id "$(EXACT_MIDI_SAMPLE_ID)") $(if $(EXACT_MIDI_PRE_OFFSET),--pre-offset "$(EXACT_MIDI_PRE_OFFSET)") $(if $(EXACT_MIDI_SAME_PC_OFFSET),--same-pc-offset "$(EXACT_MIDI_SAME_PC_OFFSET)") $(if $(EXACT_MIDI_SOURCE),--source "$(EXACT_MIDI_SOURCE)") $(if $(EXACT_MIDI_RAW_OFFSET),--raw-offset "$(EXACT_MIDI_RAW_OFFSET)")

analyze-real-urmp-traits: $(BUILD_DIR)/analyzer_urmp scripts/capture_urmp_measurement.sh
	$(SHELL) scripts/capture_urmp_measurement.sh "$(BUILD_DIR)/analyzer_urmp" "$(URMP_EXTRACT_DIR)" "$(URMP_MEASUREMENT_OUTPUT)"

analyze-real-urmp-miss-traits: $(BUILD_DIR)/analyzer_urmp scripts/capture_urmp_trait_sample.sh
	$(SHELL) scripts/capture_urmp_trait_sample.sh "$(BUILD_DIR)/analyzer_urmp" "$(URMP_EXTRACT_DIR)" "$(URMP_TRAIT_SAMPLE_OUTPUT)"

summarize-real-urmp-traits: scripts/summarize_urmp_misses.py
	$(PYTHON) scripts/summarize_urmp_misses.py "$(URMP_MEASUREMENT_OUTPUT)"

summarize-real-urmp-miss-traits: scripts/summarize_urmp_misses.py
	$(PYTHON) scripts/summarize_urmp_misses.py "$(URMP_TRAIT_SAMPLE_OUTPUT)"

summarize-real-urmp-chord-miss-traits: scripts/summarize_urmp_chord_misses.py
	$(PYTHON) scripts/summarize_urmp_chord_misses.py "$(URMP_TRAIT_SAMPLE_OUTPUT)"

summarize-real-urmp-wrong-notes: scripts/summarize_urmp_wrong_notes.py
	$(PYTHON) scripts/summarize_urmp_wrong_notes.py "$(URMP_TRAIT_SAMPLE_OUTPUT)"

test-urmp-archive-extract: scripts/extract_urmp_archive.sh tests/test_extract_urmp_archive.py
	$(PYTHON) tests/test_extract_urmp_archive.py scripts/extract_urmp_archive.sh

$(URMP_ARCHIVE): FORCE scripts/download_urmp_archive.sh | $(BUILD_DIR)
	$(SHELL) scripts/download_urmp_archive.sh "$@" "$(URMP_ARCHIVE_URL)" "$(URMP_DOWNLOAD_CONNECTIONS)" "$(ARIA2C)"

download-real-musicnet: $(MUSICNET_ARCHIVE) $(MUSICNET_METADATA) $(MUSICNET_MIDI_ARCHIVE)

inspect-real-musicnet-download: scripts/musicnet_download_status.sh
	$(SHELL) scripts/musicnet_download_status.sh "$(MUSICNET_ARCHIVE)"

$(MUSICNET_ARCHIVE): FORCE scripts/download_musicnet_archive.sh | $(BUILD_DIR)
	$(SHELL) scripts/download_musicnet_archive.sh "$@" "$(MUSICNET_ARCHIVE_URL)" "$(MUSICNET_DOWNLOAD_CONNECTIONS)" "$(ARIA2C)"

$(MUSICNET_METADATA): FORCE | $(BUILD_DIR)
	mkdir -p "$(MUSICNET_SOURCE_DIR)"
	$(CURL) -fL -C - -o "$@.part" "$(MUSICNET_METADATA_URL)"
	mv -f "$@.part" "$@"

$(MUSICNET_MIDI_ARCHIVE): FORCE scripts/download_musicnet_archive.sh | $(BUILD_DIR)
	$(SHELL) scripts/download_musicnet_archive.sh "$@" "$(MUSICNET_MIDI_ARCHIVE_URL)" "$(MUSICNET_DOWNLOAD_CONNECTIONS)" "$(ARIA2C)"

prepare-real-musicnet: $(MUSICNET_ARCHIVE) scripts/extract_musicnet_archive.sh | $(BUILD_DIR)
	$(SHELL) scripts/extract_musicnet_archive.sh "$(MUSICNET_ARCHIVE)" "$(MUSICNET_EXTRACT_DIR)"

test-musicnet-archive-extract: scripts/extract_musicnet_archive.sh tests/test_extract_musicnet_archive.py
	$(PYTHON) tests/test_extract_musicnet_archive.py scripts/extract_musicnet_archive.sh

test-run-musicnet-gate: scripts/run_musicnet_gate.sh tests/test_run_musicnet_gate.py
	$(PYTHON) tests/test_run_musicnet_gate.py scripts/run_musicnet_gate.sh

test-summarize-musicnet-attributes: scripts/summarize_musicnet_attributes.py tests/test_summarize_musicnet_attributes.py
	$(PYTHON) tests/test_summarize_musicnet_attributes.py

inspect-downloaded-real-musicnet: $(BUILD_DIR)/analyzer_musicnet prepare-real-musicnet
	MUSIC_ANALYZER_MUSICNET_ROOT="$(MUSICNET_EXTRACT_DIR)" MUSIC_ANALYZER_MUSICNET_REQUIRED=1 MUSIC_ANALYZER_MUSICNET_INSPECT_ONLY=1 $(BUILD_DIR)/analyzer_musicnet

analyze-downloaded-real-musicnet-20-traits: scripts/summarize_musicnet_attributes.py
	$(PYTHON) scripts/summarize_musicnet_attributes.py "$(MUSICNET_20_ATTRIBUTE_OUTPUT)"

analyze-downloaded-real-musicnet-chord-misses: scripts/analyze_musicnet_chord_misses.py
	$(PYTHON) scripts/analyze_musicnet_chord_misses.py "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)"

.PHONY: summarize-downloaded-real-musicnet-attributes summarize-downloaded-real-musicnet-routing test-summarize-musicnet-routing audit-dominant-seventh-extension test-audit-dominant-seventh-extension
summarize-downloaded-real-musicnet-attributes: scripts/summarize_musicnet_attributes.py
	$(PYTHON) scripts/summarize_musicnet_attributes.py "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)"

summarize-downloaded-real-musicnet-routing: $(MUSICNET_FULL_ATTRIBUTE_OUTPUT) scripts/summarize_musicnet_routing.py
	$(PYTHON) scripts/summarize_musicnet_routing.py "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)" --output "$(MUSICNET_ROUTING_OUTPUT)"

# Compare the same normalized raw-chroma predicate across independent chord
# corpora before any dominant-seventh display extension is considered.
audit-dominant-seventh-extension: scripts/audit_dominant_seventh_extensions.py
	@for path in "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)" "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)"; do test -s "$$path" || { printf '%s\n' "missing cached dominant-seventh audit input: $$path"; exit 2; }; done
	@tmp="$(DOMINANT_SEVENTH_EXTENSION_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_dominant_seventh_extensions.py "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)" "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" "$(BUILD_DIR)/guitar_chord_mix_attributes.tsv" "$(GUITAR_TECHS_CHORD_ATTRIBUTE_TSV)" > "$$tmp" && mv "$$tmp" "$(DOMINANT_SEVENTH_EXTENSION_AUDIT)"
	@cat "$(DOMINANT_SEVENTH_EXTENSION_AUDIT)"

test-audit-dominant-seventh-extension: tests/test_audit_dominant_seventh_extensions.py scripts/audit_dominant_seventh_extensions.py
	$(PYTHON) tests/test_audit_dominant_seventh_extensions.py

.PHONY: analyze-choir-chord-traits
analyze-choir-chord-traits: scripts/summarize_musicnet_attributes.py
	@for path in "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached choir chord input: $$path"; exit 2; }; done
	@for path in "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)"; do printf '%s\n' "=== $$path ==="; $(PYTHON) scripts/summarize_musicnet_attributes.py "$$path"; done

.PHONY: audit-global-chord-confidence
audit-global-chord-confidence: scripts/audit_global_chord_confidence.py
	@for path in "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)" "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached global-chord confidence input: $$path"; exit 2; }; done
	@tmp="$(GLOBAL_CHORD_CONFIDENCE_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_global_chord_confidence.py "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)" "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)" > "$$tmp" && mv "$$tmp" "$(GLOBAL_CHORD_CONFIDENCE_AUDIT)" && cat "$(GLOBAL_CHORD_CONFIDENCE_AUDIT)"

.PHONY: test-audit-global-chord-confidence
test-audit-global-chord-confidence: tests/test_audit_global_chord_confidence.py scripts/audit_global_chord_confidence.py
	$(PYTHON) tests/test_audit_global_chord_confidence.py

test-summarize-musicnet-routing: tests/test_summarize_musicnet_routing.py scripts/summarize_musicnet_routing.py
	$(PYTHON) tests/test_summarize_musicnet_routing.py

.PHONY: inspect-downloaded-real-musicnet-chord-traits
inspect-downloaded-real-musicnet-chord-traits: scripts/inspect_musicnet_chord_traits.py
	$(PYTHON) scripts/inspect_musicnet_chord_traits.py "$(MUSICNET_FULL_ATTRIBUTE_OUTPUT)"

analyze-downloaded-real-musicnet-recording: $(BUILD_DIR)/analyzer_musicnet prepare-real-musicnet scripts/run_musicnet_gate.sh
	@test -n "$(MUSICNET_ANALYSIS_RECORDING_IDS)" || { printf '%s\n' "set MUSICNET_ANALYSIS_RECORDING_IDS=<MusicNet id>" >&2; exit 2; }
	MUSIC_ANALYZER_MUSICNET_RECORDING_IDS="$(MUSICNET_ANALYSIS_RECORDING_IDS)" MUSIC_ANALYZER_MUSICNET_REQUIRED=1 MUSIC_ANALYZER_MUSICNET_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MUSICNET_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MUSICNET_MAX_RECORDINGS="$(MUSICNET_ANALYSIS_MAX_RECORDINGS)" MUSIC_ANALYZER_MUSICNET_MAX_WINDOWS_PER_RECORDING=12 MUSIC_ANALYZER_MUSICNET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_SIMPLE_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_GLOBAL_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_GLOBAL_SIMPLE_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_GLOBAL_SIMPLE_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_CHORD_CHECKS=1 $(SHELL) scripts/run_musicnet_gate.sh "$(BUILD_DIR)/analyzer_musicnet" "$(MUSICNET_EXTRACT_DIR)" "$(MUSICNET_RECORDING_MEASUREMENT_OUTPUT)" "" "" "$(MUSICNET_RECORDING_ATTRIBUTE_OUTPUT)"
