

validate-mir1k-dataset-archive: $(MIR1K_DATASET_ARCHIVE) scripts/validate_mir1k_dataset.py
	$(PYTHON) scripts/validate_mir1k_dataset.py --archive "$(MIR1K_DATASET_ARCHIVE)" --expected-md5 "$(MIR1K_DATASET_ARCHIVE_MD5)"

extract-mir1k-dataset: validate-mir1k-dataset-archive scripts/extract_mir1k_dataset.py
	$(PYTHON) scripts/extract_mir1k_dataset.py --archive "$(MIR1K_DATASET_ARCHIVE)" --output "$(MIR1K_DATASET_EXTRACT_DIR)"

clean-mir1k-dataset-staging: scripts/extract_mir1k_dataset.py
	$(PYTHON) scripts/extract_mir1k_dataset.py --archive "$(MIR1K_DATASET_ARCHIVE)" --output "$(MIR1K_DATASET_EXTRACT_DIR)" --discard-stale-staging

prepare-mir1k-vocal-mix-samples: extract-mir1k-dataset scripts/prepare_mir1k_vocal_mix_samples.py
	$(PYTHON) scripts/prepare_mir1k_vocal_mix_samples.py --root "$(MIR1K_DATASET_EXTRACT_DIR)" --output "$(MIR1K_DATASET_SAMPLE_DIR)" --limit "$(MIR1K_DATASET_SAMPLE_LIMIT)" --minimum-samples "$(MIR1K_DATASET_MIN_SAMPLES)"

measure-mir1k-vocal-mix: $(BUILD_DIR)/analyzer_real_note_samples prepare-mir1k-vocal-mix-samples scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_mir1k_vocal_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(MIR1K_DATASET_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(MIR1K_DATASET_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)" $(BUILD_DIR)/analyzer_real_note_samples > "$(MIR1K_DATASET_MEASUREMENT_OUTPUT)"

inspect-mir1k-vocal-mix-measurement: scripts/inspect_mir1k_measurement.py
	$(PYTHON) scripts/inspect_mir1k_measurement.py --measurement "$(MIR1K_DATASET_MEASUREMENT_OUTPUT)" --attributes "$(MIR1K_DATASET_ATTRIBUTE_OUTPUT)"

inspect-mir1k-dataset-archive: validate-mir1k-dataset-archive scripts/inspect_mir1k_dataset_archive.py
	$(PYTHON) scripts/inspect_mir1k_dataset_archive.py --archive "$(MIR1K_DATASET_ARCHIVE)" $(MIR1K_DATASET_INSPECT_ARGS)

inspect-mir1k-dataset-download: scripts/inspect_mir1k_download.py
	$(PYTHON) scripts/inspect_mir1k_download.py --archive "$(MIR1K_DATASET_ARCHIVE)" --lock-dir "$(MIR1K_DATASET_DOWNLOAD_LOCK_DIR)"

validate-esmuc-choir-dataset-archive: $(ESMUC_CHOIR_DATASET_ARCHIVE) scripts/validate_esmuc_choir_dataset.py
	$(PYTHON) scripts/validate_esmuc_choir_dataset.py --archive "$(ESMUC_CHOIR_DATASET_ARCHIVE)" --expected-md5 "$(ESMUC_CHOIR_DATASET_ARCHIVE_MD5)"

extract-esmuc-choir-dataset: validate-esmuc-choir-dataset-archive scripts/extract_esmuc_choir_dataset.py
	$(PYTHON) scripts/extract_esmuc_choir_dataset.py --archive "$(ESMUC_CHOIR_DATASET_ARCHIVE)" --output "$(ESMUC_CHOIR_DATASET_EXTRACT_DIR)"

clean-esmuc-choir-dataset-staging: scripts/extract_esmuc_choir_dataset.py
	$(PYTHON) scripts/extract_esmuc_choir_dataset.py --archive "$(ESMUC_CHOIR_DATASET_ARCHIVE)" --output "$(ESMUC_CHOIR_DATASET_EXTRACT_DIR)" --discard-stale-staging

prepare-esmuc-choir-dataset: extract-esmuc-choir-dataset scripts/prepare_esmuc_choir_dataset_manifest.py
	$(PYTHON) scripts/prepare_esmuc_choir_dataset_manifest.py --root "$(ESMUC_CHOIR_DATASET_EXTRACT_DIR)" --output "$(ESMUC_CHOIR_DATASET_PREPARED_DIR)" --minimum-pieces 19

inspect-esmuc-choir-dataset: prepare-esmuc-choir-dataset
	MUSIC_ANALYZER_PREPARED_MULTITRACK_ROOT="$(ESMUC_CHOIR_DATASET_PREPARED_DIR)" MUSIC_ANALYZER_PREPARED_MULTITRACK_REQUIRED_PIECES=19 $(MAKE) -s inspect-real-prepared-multitrack

measure-esmuc-choir-dataset: $(BUILD_DIR)/analyzer_musicnet prepare-esmuc-choir-dataset tests/prepare_prepared_multitrack_musicnet_fixture.py scripts/summarize_dagstuhl_choirset_measurement.py | $(BUILD_DIR)
	MUSIC_ANALYZER_PREPARED_MULTITRACK_ROOT="$(ESMUC_CHOIR_DATASET_PREPARED_DIR)" MUSIC_ANALYZER_PREPARED_MULTITRACK_REQUIRED_PIECES=19 MUSIC_ANALYZER_PREPARED_MULTITRACK_PREPARE_PIECES=19 $(PYTHON) tests/prepare_prepared_multitrack_musicnet_fixture.py "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)"
	MUSIC_ANALYZER_MUSICNET_ROOT="$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" MUSIC_ANALYZER_MUSICNET_REQUIRED=1 MUSIC_ANALYZER_MUSICNET_REQUIRED_RECORDINGS=19 MUSIC_ANALYZER_MUSICNET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_GLOBAL_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_ATTRIBUTE_TSV="$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)" $(BUILD_DIR)/analyzer_musicnet
	+$(MAKE) summarize-esmuc-choir-dataset

summarize-esmuc-choir-dataset: $(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT) prepare-esmuc-choir-dataset scripts/summarize_dagstuhl_choirset_measurement.py
	$(PYTHON) scripts/summarize_dagstuhl_choirset_measurement.py --corpus-label ESMUC --attributes "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)" --manifest "$(ESMUC_CHOIR_DATASET_PREPARED_DIR)/manifest.json" --output "$(ESMUC_CHOIR_DATASET_MEASUREMENT_OUTPUT)"

export-esmuc-choir-dataset-pattern-rows: $(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT) prepare-esmuc-choir-dataset scripts/export_dagstuhl_choirset_pattern_rows.py | $(BUILD_DIR)
	$(PYTHON) scripts/export_dagstuhl_choirset_pattern_rows.py --attributes "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)" --manifest "$(ESMUC_CHOIR_DATASET_PREPARED_DIR)/manifest.json" --output "$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)"

.PHONY: inspect-high-vocal-octave-evidence-cached test-inspect-high-vocal-octave-evidence inspect-polyphonic-candidate-capacity test-inspect-polyphonic-candidate-capacity inspect-harmonic-product-octave-evidence-cached test-inspect-harmonic-product-octave-evidence

inspect-polyphonic-candidate-capacity: $(POLYPHONIC_CANDIDATE_CAPACITY_AUDIT)
	@cat "$(POLYPHONIC_CANDIDATE_CAPACITY_AUDIT)"

$(POLYPHONIC_CANDIDATE_CAPACITY_AUDIT): scripts/inspect_polyphonic_candidate_capacity.py | $(BUILD_DIR)
	@for path in "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached polyphonic capacity input: $$path"; exit 2; }; done
	@tmp="$@.$$$$.tmp"; $(PYTHON) scripts/inspect_polyphonic_candidate_capacity.py "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)" > "$$tmp" && mv "$$tmp" "$@"

inspect-harmonic-product-octave-evidence-cached: scripts/inspect_harmonic_product_octave_evidence.py | $(BUILD_DIR)
	@for path in "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" "$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached harmonic-product audit input: $$path"; exit 2; }; done
	@$(PYTHON) scripts/inspect_harmonic_product_octave_evidence.py --input "DCS=$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" --input "CSD=$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" --input "ESMUC=$(ESMUC_CHOIR_DATASET_ATTRIBUTE_OUTPUT)" --output "$(HARMONIC_PRODUCT_OCTAVE_AUDIT)"

test-inspect-harmonic-product-octave-evidence: tests/test_inspect_harmonic_product_octave_evidence.py scripts/inspect_harmonic_product_octave_evidence.py
	$(PYTHON) tests/test_inspect_harmonic_product_octave_evidence.py

test-inspect-polyphonic-candidate-capacity: tests/test_inspect_polyphonic_candidate_capacity.py scripts/inspect_polyphonic_candidate_capacity.py
	$(PYTHON) tests/test_inspect_polyphonic_candidate_capacity.py

inspect-high-vocal-octave-evidence-cached: scripts/inspect_high_vocal_octave_evidence.py
	@for path in "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" "$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)" "$(BUILD_DIR)/real_note_full_mix_attributes.tsv"; do test -s "$$path" || { printf '%s\n' "missing cached high-vocal audit input: $$path"; exit 2; }; done
	$(PYTHON) scripts/inspect_high_vocal_octave_evidence.py --candidate "DCS=$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" --candidate "CSD=$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" --candidate "ESMUC=$(ESMUC_CHOIR_DATASET_PATTERN_OUTPUT)" --protected "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --output "$(HIGH_VOCAL_OCTAVE_AUDIT)"
	@cat "$(HIGH_VOCAL_OCTAVE_AUDIT)"
