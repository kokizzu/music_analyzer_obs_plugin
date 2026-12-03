

find-dagstuhl-shared-vocal-ownership-patterns: $(DAGSTUHL_CHOIRSET_SHARED_OWNERSHIP_PATTERN_REPORT)
	@cat "$(DAGSTUHL_CHOIRSET_SHARED_OWNERSHIP_PATTERN_REPORT)"

$(DAGSTUHL_CHOIRSET_SHARED_OWNERSHIP_PATTERN_REPORT): Makefile export-dagstuhl-choirset-pattern-rows $(BUILD_DIR)/real_note_full_mix_attributes.tsv $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV) $(VOCALSET_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py | $(BUILD_DIR)
	@for path in "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)"; do test -s "$$path" || { printf '%s\n' "missing cached shared-vocal pattern input: $$path"; exit 2; }; done
	@tmp="$@.$$$$.tmp"; $(PYTHON) scripts/find_real_note_attribute_patterns.py "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" --extra-candidate-path "$(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)" --extra-candidate-path "$(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --bucket "ownership_miss:vocals/*->*" $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" --limit 16 --min-positive-samples 3 --max-negative-samples 0 --max-conditions 2 --show-examples 1 --show-near-misses 8 --protected-scope all --profile-fields 6 > "$$tmp" 2>&1; status="$$?"; mv "$$tmp" "$@"; exit "$$status"

find-dagstuhl-choirset-ownership-patterns: $(DAGSTUHL_CHOIRSET_OWNERSHIP_PATTERN_REPORT)
	@cat "$(DAGSTUHL_CHOIRSET_OWNERSHIP_PATTERN_REPORT)"

$(DAGSTUHL_CHOIRSET_OWNERSHIP_PATTERN_REPORT): export-dagstuhl-choirset-pattern-rows scripts/find_real_note_attribute_patterns.py | $(BUILD_DIR)
	@for path in $(DAGSTUHL_CHOIRSET_PATTERN_EXTRA_PROTECTED_PATHS); do test -s "$$path" || { printf '%s\n' "missing cached protected DCS pattern input: $$path"; exit 2; }; done
	@tmp="$@.$$$$.tmp"; $(PYTHON) scripts/find_real_note_attribute_patterns.py "$(DAGSTUHL_CHOIRSET_PATTERN_OUTPUT)" $(DAGSTUHL_CHOIRSET_PATTERN_EXTRA_PROTECTED_ARGS) --bucket "ownership_miss:vocals/*->*" --jobs "$(REAL_NOTE_PATTERN_JOBS)" $(or $(PATTERN_ARGS),$(MEASURE_REAL_NOTE_BROAD_VOCAL_PATTERN_ARGS)) > "$$tmp" 2>&1; status="$$?"; mv "$$tmp" "$@"; exit "$$status"

inspect-dagstuhl-vocal-evidence: measure-dagstuhl-choirset scripts/inspect_dagstuhl_vocal_evidence.py
	$(PYTHON) scripts/inspect_dagstuhl_vocal_evidence.py --attributes "$(DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT)"

inspect-dagstuhl-choirset-archive: $(DAGSTUHL_CHOIRSET_INSPECTION_OUTPUT)
	@cat "$(DAGSTUHL_CHOIRSET_INSPECTION_OUTPUT)"

$(DAGSTUHL_CHOIRSET_INSPECTION_OUTPUT): $(DAGSTUHL_CHOIRSET_VALIDATION_OUTPUT) scripts/inspect_dagstuhl_choirset_archive.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_dagstuhl_choirset_archive.py --archive "$(DAGSTUHL_CHOIRSET_ARCHIVE)" > "$@"

test-dagstuhl-choirset-archive: tests/test_validate_dagstuhl_choirset.py scripts/validate_dagstuhl_choirset.py
	$(PYTHON) tests/test_validate_dagstuhl_choirset.py

test-validate-choral-singing-dataset: tests/test_validate_choral_singing_dataset.py scripts/validate_choral_singing_dataset.py
	$(PYTHON) tests/test_validate_choral_singing_dataset.py

test-validate-esmuc-choir-dataset: tests/test_validate_esmuc_choir_dataset.py scripts/validate_esmuc_choir_dataset.py
	$(PYTHON) tests/test_validate_esmuc_choir_dataset.py

test-extract-esmuc-choir-dataset: tests/test_extract_esmuc_choir_dataset.py scripts/extract_esmuc_choir_dataset.py scripts/validate_esmuc_choir_dataset.py
	$(PYTHON) tests/test_extract_esmuc_choir_dataset.py

test-prepare-esmuc-choir-dataset: tests/test_prepare_esmuc_choir_dataset_manifest.py scripts/prepare_esmuc_choir_dataset_manifest.py
	$(PYTHON) tests/test_prepare_esmuc_choir_dataset_manifest.py

test-inspect-esmuc-choir-dataset-archive: tests/test_inspect_esmuc_choir_dataset_archive.py scripts/inspect_esmuc_choir_dataset_archive.py
	$(PYTHON) tests/test_inspect_esmuc_choir_dataset_archive.py

test-validate-mir1k-dataset: tests/test_validate_mir1k_dataset.py scripts/validate_mir1k_dataset.py
	$(PYTHON) tests/test_validate_mir1k_dataset.py

test-validate-scms-dataset: tests/test_validate_scms_dataset.py scripts/validate_scms_dataset.py
	$(PYTHON) tests/test_validate_scms_dataset.py

test-inspect-scms-dataset: tests/test_inspect_scms_dataset_archive.py scripts/inspect_scms_dataset_archive.py
	$(PYTHON) tests/test_inspect_scms_dataset_archive.py

test-extract-scms-dataset: tests/test_extract_scms_dataset.py scripts/extract_scms_dataset.py
	$(PYTHON) tests/test_extract_scms_dataset.py

test-prepare-scms-vocal-mix-samples: tests/test_prepare_scms_vocal_mix_samples.py scripts/prepare_scms_vocal_mix_samples.py
	$(PYTHON) tests/test_prepare_scms_vocal_mix_samples.py

test-start-scms-dataset-download: tests/test_start_scms_dataset_download.py scripts/start_scms_dataset_download.sh
	$(PYTHON) tests/test_start_scms_dataset_download.py

test-start-scms-vocal-measurement: tests/test_start_scms_vocal_measurement.py scripts/start_scms_vocal_measurement.sh
	$(PYTHON) tests/test_start_scms_vocal_measurement.py

test-extract-mir1k-dataset: tests/test_extract_mir1k_dataset.py scripts/extract_mir1k_dataset.py scripts/validate_mir1k_dataset.py
	$(PYTHON) tests/test_extract_mir1k_dataset.py

test-prepare-mir1k-vocal-mix-samples: tests/test_prepare_mir1k_vocal_mix_samples.py scripts/prepare_mir1k_vocal_mix_samples.py
	$(PYTHON) tests/test_prepare_mir1k_vocal_mix_samples.py

test-inspect-mir1k-dataset-archive: tests/test_inspect_mir1k_dataset_archive.py scripts/inspect_mir1k_dataset_archive.py
	$(PYTHON) tests/test_inspect_mir1k_dataset_archive.py

test-inspect-mir1k-download: tests/test_inspect_mir1k_download.py scripts/inspect_mir1k_download.py
	$(PYTHON) tests/test_inspect_mir1k_download.py

test-extract-choral-singing-dataset: tests/test_extract_choral_singing_dataset.py scripts/extract_choral_singing_dataset.py scripts/validate_choral_singing_dataset.py
	$(PYTHON) tests/test_extract_choral_singing_dataset.py

test-prepare-choral-singing-dataset: tests/test_prepare_choral_singing_dataset_manifest.py scripts/prepare_choral_singing_dataset_manifest.py
	$(PYTHON) tests/test_prepare_choral_singing_dataset_manifest.py

test-inspect-choral-singing-dataset-archive: tests/test_inspect_choral_singing_dataset_archive.py scripts/inspect_choral_singing_dataset_archive.py
	$(PYTHON) tests/test_inspect_choral_singing_dataset_archive.py

test-extract-dagstuhl-choirset: tests/test_extract_dagstuhl_choirset.py scripts/extract_dagstuhl_choirset.py scripts/validate_dagstuhl_choirset.py
	$(PYTHON) tests/test_extract_dagstuhl_choirset.py

test-prepare-dagstuhl-choirset: tests/test_prepare_dagstuhl_choirset_manifest.py scripts/prepare_dagstuhl_choirset_manifest.py
	$(PYTHON) tests/test_prepare_dagstuhl_choirset_manifest.py

test-summarize-dagstuhl-choirset: tests/test_summarize_dagstuhl_choirset_measurement.py scripts/summarize_dagstuhl_choirset_measurement.py
	$(PYTHON) tests/test_summarize_dagstuhl_choirset_measurement.py

test-export-dagstuhl-choirset-pattern-rows: tests/test_export_dagstuhl_choirset_pattern_rows.py scripts/export_dagstuhl_choirset_pattern_rows.py
	$(PYTHON) tests/test_export_dagstuhl_choirset_pattern_rows.py

test-inspect-vocal-ownership-cross-corpus: tests/test_inspect_vocal_ownership_cross_corpus.py scripts/inspect_vocal_ownership_cross_corpus.py
	$(PYTHON) tests/test_inspect_vocal_ownership_cross_corpus.py

test-inspect-vocal-exact-note-cross-corpus: tests/test_inspect_vocal_exact_note_cross_corpus.py scripts/inspect_vocal_exact_note_cross_corpus.py
	$(PYTHON) tests/test_inspect_vocal_exact_note_cross_corpus.py

.PHONY: inspect-vocal-exact-note-cross-corpus test-inspect-vocal-exact-note-cross-corpus

test-inspect-dagstuhl-vocal-evidence: tests/test_inspect_dagstuhl_vocal_evidence.py scripts/inspect_dagstuhl_vocal_evidence.py
	$(PYTHON) tests/test_inspect_dagstuhl_vocal_evidence.py

$(DAGSTUHL_CHOIRSET_ARCHIVE): scripts/validate_dagstuhl_choirset.py
	mkdir -p "$(DAGSTUHL_CHOIRSET_SOURCE_DIR)"
	if [ -s "$@" ] && ! $(PYTHON) scripts/validate_dagstuhl_choirset.py --archive "$@" --expected-md5 "$(DAGSTUHL_CHOIRSET_ARCHIVE_MD5)" >/dev/null 2>&1; then mv -f "$@" "$@.part"; fi
	if [ ! -s "$@" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" --continue=true --allow-overwrite=true --auto-file-renaming=false --max-tries=5 --retry-wait=5 --max-connection-per-server="$(DAGSTUHL_CHOIRSET_DOWNLOAD_CONNECTIONS)" --split="$(DAGSTUHL_CHOIRSET_DOWNLOAD_CONNECTIONS)" --min-split-size=8M --file-allocation=none --dir "$(DAGSTUHL_CHOIRSET_SOURCE_DIR)" --out "DagstuhlChoirSet.zip.part" "$(DAGSTUHL_CHOIRSET_ARCHIVE_URL)"; else $(CURL) -fL --continue-at - --output "$@.part" "$(DAGSTUHL_CHOIRSET_ARCHIVE_URL)"; fi; fi
	$(PYTHON) scripts/validate_dagstuhl_choirset.py --archive "$@.part" --expected-md5 "$(DAGSTUHL_CHOIRSET_ARCHIVE_MD5)"
	mv -f "$@.part" "$@"

$(CHORAL_SINGING_DATASET_ARCHIVE): scripts/validate_choral_singing_dataset.py
	mkdir -p "$(CHORAL_SINGING_DATASET_SOURCE_DIR)"
	if [ -s "$@" ] && ! $(PYTHON) scripts/validate_choral_singing_dataset.py --archive "$@" --expected-md5 "$(CHORAL_SINGING_DATASET_ARCHIVE_MD5)" >/dev/null 2>&1; then mv -f "$@" "$@.part"; fi
	if [ ! -s "$@" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" --continue=true --allow-overwrite=true --auto-file-renaming=false --max-tries=5 --retry-wait=5 --max-connection-per-server="$(CHORAL_SINGING_DATASET_DOWNLOAD_CONNECTIONS)" --split="$(CHORAL_SINGING_DATASET_DOWNLOAD_CONNECTIONS)" --min-split-size=8M --file-allocation=none --dir "$(CHORAL_SINGING_DATASET_SOURCE_DIR)" --out "ChoralSingingDataset.zip.part" "$(CHORAL_SINGING_DATASET_ARCHIVE_URL)"; else $(CURL) -fL --continue-at - --output "$@.part" "$(CHORAL_SINGING_DATASET_ARCHIVE_URL)"; fi; fi
	if [ -s "$@.part" ]; then $(PYTHON) scripts/validate_choral_singing_dataset.py --archive "$@.part" --expected-md5 "$(CHORAL_SINGING_DATASET_ARCHIVE_MD5)"; mv -f "$@.part" "$@"; fi
	test -s "$@"
