

inspect-esmuc-choir-dataset-archive: validate-esmuc-choir-dataset-archive scripts/inspect_esmuc_choir_dataset_archive.py
	$(PYTHON) scripts/inspect_esmuc_choir_dataset_archive.py --archive "$(ESMUC_CHOIR_DATASET_ARCHIVE)" $(ESMUC_CHOIR_DATASET_INSPECT_ARGS)

validate-choral-singing-dataset-archive: $(CHORAL_SINGING_DATASET_ARCHIVE) scripts/validate_choral_singing_dataset.py
	$(PYTHON) scripts/validate_choral_singing_dataset.py --archive "$(CHORAL_SINGING_DATASET_ARCHIVE)" --expected-md5 "$(CHORAL_SINGING_DATASET_ARCHIVE_MD5)"

extract-choral-singing-dataset: validate-choral-singing-dataset-archive scripts/extract_choral_singing_dataset.py
	$(PYTHON) scripts/extract_choral_singing_dataset.py --archive "$(CHORAL_SINGING_DATASET_ARCHIVE)" --output "$(CHORAL_SINGING_DATASET_EXTRACT_DIR)"

prepare-choral-singing-dataset: extract-choral-singing-dataset scripts/prepare_choral_singing_dataset_manifest.py
	$(PYTHON) scripts/prepare_choral_singing_dataset_manifest.py --root "$(CHORAL_SINGING_DATASET_EXTRACT_DIR)/ChoralSingingDataset" --output "$(CHORAL_SINGING_DATASET_PREPARED_DIR)" --minimum-pieces 12

inspect-choral-singing-dataset: prepare-choral-singing-dataset
	MUSIC_ANALYZER_PREPARED_MULTITRACK_ROOT="$(CHORAL_SINGING_DATASET_PREPARED_DIR)" MUSIC_ANALYZER_PREPARED_MULTITRACK_REQUIRED_PIECES=12 $(MAKE) -s inspect-real-prepared-multitrack

measure-choral-singing-dataset: $(BUILD_DIR)/analyzer_musicnet prepare-choral-singing-dataset tests/prepare_prepared_multitrack_musicnet_fixture.py scripts/summarize_dagstuhl_choirset_measurement.py | $(BUILD_DIR)
	MUSIC_ANALYZER_PREPARED_MULTITRACK_ROOT="$(CHORAL_SINGING_DATASET_PREPARED_DIR)" MUSIC_ANALYZER_PREPARED_MULTITRACK_REQUIRED_PIECES=12 MUSIC_ANALYZER_PREPARED_MULTITRACK_PREPARE_PIECES=12 $(PYTHON) tests/prepare_prepared_multitrack_musicnet_fixture.py "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)"
	MUSIC_ANALYZER_MUSICNET_ROOT="$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" MUSIC_ANALYZER_MUSICNET_REQUIRED=1 MUSIC_ANALYZER_MUSICNET_REQUIRED_RECORDINGS=12 MUSIC_ANALYZER_MUSICNET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_GLOBAL_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_ATTRIBUTE_TSV="$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" $(BUILD_DIR)/analyzer_musicnet
	+$(MAKE) summarize-choral-singing-dataset

summarize-choral-singing-dataset: $(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT) prepare-choral-singing-dataset scripts/summarize_dagstuhl_choirset_measurement.py
	$(PYTHON) scripts/summarize_dagstuhl_choirset_measurement.py --corpus-label CSD --attributes "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" --manifest "$(CHORAL_SINGING_DATASET_PREPARED_DIR)/manifest.json" --output "$(CHORAL_SINGING_DATASET_MEASUREMENT_OUTPUT)"

export-choral-singing-dataset-pattern-rows: $(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT) prepare-choral-singing-dataset scripts/export_dagstuhl_choirset_pattern_rows.py | $(BUILD_DIR)
	$(PYTHON) scripts/export_dagstuhl_choirset_pattern_rows.py --attributes "$(CHORAL_SINGING_DATASET_ATTRIBUTE_OUTPUT)" --manifest "$(CHORAL_SINGING_DATASET_PREPARED_DIR)/manifest.json" --output "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)"

inspect-choral-singing-dataset-cross-corpus-ownership: export-choral-singing-dataset-pattern-rows scripts/inspect_vocal_ownership_cross_corpus.py | $(BUILD_DIR)
	@for path in "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)"; do test -s "$$path" || { printf '%s\n' "missing cached cross-corpus vocal input: $$path"; exit 2; }; done
	$(PYTHON) scripts/inspect_vocal_ownership_cross_corpus.py --input "DCS=$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" --input "CSD=$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" --input "Vocadito=$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" --input "VocalSet=$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" --output "$(CHORAL_SINGING_DATASET_CROSS_CORPUS_OWNERSHIP_OUTPUT)"
	@cat "$(CHORAL_SINGING_DATASET_CROSS_CORPUS_OWNERSHIP_OUTPUT)"

find-choral-singing-dataset-shared-vocal-ownership-patterns: $(CHORAL_SINGING_DATASET_SHARED_OWNERSHIP_PATTERN_REPORT)
	@cat "$(CHORAL_SINGING_DATASET_SHARED_OWNERSHIP_PATTERN_REPORT)"

$(CHORAL_SINGING_DATASET_SHARED_OWNERSHIP_PATTERN_REPORT): Makefile export-choral-singing-dataset-pattern-rows $(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT) $(BUILD_DIR)/real_note_full_mix_attributes.tsv $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV) $(VOCALSET_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py | $(BUILD_DIR)
	@for path in "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)"; do test -s "$$path" || { printf '%s\n' "missing cached shared-vocal pattern input: $$path"; exit 2; }; done
	@tmp="$@.$$$$.tmp"; $(PYTHON) scripts/find_real_note_attribute_patterns.py "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" --extra-candidate-path "$(CHORAL_SINGING_DATASET_PATTERN_OUTPUT)" --extra-candidate-path "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" --extra-candidate-path "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --bucket "ownership_miss:vocals/*->*" $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" --limit 16 --min-positive-samples 3 --max-negative-samples 0 --max-conditions 2 --show-examples 1 --show-near-misses 8 --protected-scope all --profile-fields 6 > "$$tmp" 2>&1; status="$$?"; mv "$$tmp" "$@"; exit "$$status"

inspect-choral-singing-dataset-archive: $(CHORAL_SINGING_DATASET_INSPECTION_OUTPUT)
	@cat "$(CHORAL_SINGING_DATASET_INSPECTION_OUTPUT)"

$(CHORAL_SINGING_DATASET_INSPECTION_OUTPUT): validate-choral-singing-dataset-archive scripts/inspect_choral_singing_dataset_archive.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_choral_singing_dataset_archive.py --archive "$(CHORAL_SINGING_DATASET_ARCHIVE)" $(CHORAL_SINGING_DATASET_INSPECT_ARGS) > "$@"

validate-dagstuhl-choirset-archive: $(DAGSTUHL_CHOIRSET_VALIDATION_OUTPUT)
	@cat "$(DAGSTUHL_CHOIRSET_VALIDATION_OUTPUT)"

$(DAGSTUHL_CHOIRSET_VALIDATION_OUTPUT): $(DAGSTUHL_CHOIRSET_ARCHIVE) scripts/validate_dagstuhl_choirset.py | $(BUILD_DIR)
	$(PYTHON) scripts/validate_dagstuhl_choirset.py --archive "$(DAGSTUHL_CHOIRSET_ARCHIVE)" --expected-md5 "$(DAGSTUHL_CHOIRSET_ARCHIVE_MD5)" > "$@"

extract-dagstuhl-choirset: validate-dagstuhl-choirset-archive scripts/extract_dagstuhl_choirset.py
	$(PYTHON) scripts/extract_dagstuhl_choirset.py --archive "$(DAGSTUHL_CHOIRSET_ARCHIVE)" --output "$(DAGSTUHL_CHOIRSET_EXTRACT_DIR)"

prepare-dagstuhl-choirset: extract-dagstuhl-choirset scripts/prepare_dagstuhl_choirset_manifest.py scripts/run_with_lock.sh
	$(SHELL) scripts/run_with_lock.sh "$(DAGSTUHL_CHOIRSET_PREPARE_LOCK_DIR)" -- $(PYTHON) scripts/prepare_dagstuhl_choirset_manifest.py --root "$(DAGSTUHL_CHOIRSET_EXTRACT_DIR)/DagstuhlChoirSet" --output "$(DAGSTUHL_CHOIRSET_PREPARED_DIR)"

inspect-dagstuhl-choirset: prepare-dagstuhl-choirset
	MUSIC_ANALYZER_PREPARED_MULTITRACK_ROOT="$(DAGSTUHL_CHOIRSET_PREPARED_DIR)" $(MAKE) -s inspect-real-prepared-multitrack

measure-dagstuhl-choirset: $(BUILD_DIR)/analyzer_musicnet prepare-dagstuhl-choirset tests/prepare_prepared_multitrack_musicnet_fixture.py scripts/summarize_dagstuhl_choirset_measurement.py | $(BUILD_DIR)
	MUSIC_ANALYZER_PREPARED_MULTITRACK_ROOT="$(DAGSTUHL_CHOIRSET_PREPARED_DIR)" MUSIC_ANALYZER_PREPARED_MULTITRACK_REQUIRED_PIECES=20 MUSIC_ANALYZER_PREPARED_MULTITRACK_PREPARE_PIECES=20 $(PYTHON) tests/prepare_prepared_multitrack_musicnet_fixture.py "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)"
	MUSIC_ANALYZER_MUSICNET_ROOT="$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" MUSIC_ANALYZER_MUSICNET_REQUIRED=1 MUSIC_ANALYZER_MUSICNET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_GLOBAL_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_ATTRIBUTE_TSV="$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" $(BUILD_DIR)/analyzer_musicnet
	$(PYTHON) scripts/summarize_dagstuhl_choirset_measurement.py --attributes "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" --manifest "$(DAGSTUHL_CHOIRSET_PREPARED_DIR)/manifest.json" --output "$(DAGSTUHL_CHOIRSET_MEASUREMENT_OUTPUT)"

test-dagstuhl-choirset-20: measure-dagstuhl-choirset

export-dagstuhl-choirset-pattern-rows: measure-dagstuhl-choirset scripts/export_dagstuhl_choirset_pattern_rows.py | $(BUILD_DIR)
	$(PYTHON) scripts/export_dagstuhl_choirset_pattern_rows.py --attributes "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)" --manifest "$(DAGSTUHL_CHOIRSET_PREPARED_DIR)/manifest.json" --output "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)"

inspect-dagstuhl-cross-corpus-ownership: export-dagstuhl-choirset-pattern-rows scripts/inspect_vocal_ownership_cross_corpus.py | $(BUILD_DIR)
	@for path in "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)"; do test -s "$$path" || { printf '%s\n' "missing cached cross-corpus vocal input: $$path"; exit 2; }; done
	$(PYTHON) scripts/inspect_vocal_ownership_cross_corpus.py --input "DCS=$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" --input "Vocadito=$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" --input "VocalSet=$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" --output "$(DAGSTUHL_CHOIRSET_CROSS_CORPUS_OWNERSHIP_OUTPUT)"
	@cat "$(DAGSTUHL_CHOIRSET_CROSS_CORPUS_OWNERSHIP_OUTPUT)"
