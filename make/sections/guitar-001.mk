
.PHONY: measure-candombe-bpm-after-download
measure-candombe-bpm-after-download: scripts/measure_candombe_after_download.sh
	$(SHELL) scripts/measure_candombe_after_download.sh "$(MAKE)" "$(BUILD_DIR)"

test-validate-maestro-subset-archive: tests/test_validate_maestro_subset_archive.py scripts/validate_maestro_subset_archive.py scripts/prepare_maps_piano_samples.py
	$(PYTHON) tests/test_validate_maestro_subset_archive.py

.PHONY: inspect-maestro-audit-capacity
inspect-maestro-audit-capacity: scripts/inspect_storage_capacity.py
	$(PYTHON) scripts/inspect_storage_capacity.py "$(INSTRUMENT_SAMPLE_STORE)"

.PHONY: download-agpt-guitar-samples test-download-agpt-guitar-samples
download-agpt-guitar-samples: scripts/download_agpt_guitar_samples.sh | $(INSTRUMENT_SAMPLE_STORE_LINK)
	$(SHELL) scripts/download_agpt_guitar_samples.sh "$(AGPT_GUITAR_ARCHIVE)" "$(AGPT_GUITAR_ARCHIVE_URL)" "$(AGPT_GUITAR_ARCHIVE_MD5)"

test-download-agpt-guitar-samples: scripts/download_agpt_guitar_samples.sh
	$(SHELL) -n scripts/download_agpt_guitar_samples.sh

.PHONY: extract-agpt-guitar-samples test-extract-agpt-guitar-samples
extract-agpt-guitar-samples: scripts/extract_agpt_guitar_samples.sh download-agpt-guitar-samples | $(INSTRUMENT_SAMPLE_STORE_LINK)
	$(SHELL) scripts/extract_agpt_guitar_samples.sh "$(AGPT_GUITAR_ARCHIVE)" "$(AGPT_GUITAR_EXTRACTED_DIR)"

test-extract-agpt-guitar-samples: scripts/extract_agpt_guitar_samples.sh
	$(SHELL) -n scripts/extract_agpt_guitar_samples.sh

.PHONY: start-agpt-guitar-extraction test-start-agpt-guitar-extraction
start-agpt-guitar-extraction: scripts/start_agpt_guitar_extraction.sh scripts/extract_agpt_guitar_samples.sh $(AGPT_GUITAR_ARCHIVE) | $(INSTRUMENT_SAMPLE_STORE_LINK)
	$(SHELL) scripts/start_agpt_guitar_extraction.sh "$(CURDIR)/scripts/extract_agpt_guitar_samples.sh" "$(AGPT_GUITAR_ARCHIVE)" "$(AGPT_GUITAR_EXTRACTED_DIR)"

test-start-agpt-guitar-extraction: scripts/start_agpt_guitar_extraction.sh
	$(SHELL) -n scripts/start_agpt_guitar_extraction.sh

.PHONY: prepare-agpt-guitar-samples test-prepare-agpt-guitar-samples
prepare-agpt-guitar-samples: scripts/prepare_agpt_guitar_samples.py extract-agpt-guitar-samples | $(INSTRUMENT_SAMPLE_STORE_LINK)
	$(PYTHON) scripts/prepare_agpt_guitar_samples.py --source "$(AGPT_GUITAR_EXTRACTED_DIR)" --output "$(AGPT_GUITAR_SAMPLE_DIR)" --limit "$(AGPT_GUITAR_SAMPLE_LIMIT)" --min-samples "$(AGPT_GUITAR_MIN_GUITAR)" --ffmpeg "$(FFMPEG)"

test-prepare-agpt-guitar-samples: tests/test_prepare_agpt_guitar_samples.py scripts/prepare_agpt_guitar_samples.py
	$(PYTHON) tests/test_prepare_agpt_guitar_samples.py

.PHONY: test-agpt-guitar-samples test-agpt-guitar-samples-parallel
test-agpt-guitar-samples test-agpt-guitar-samples-parallel: REAL_NOTE_SAMPLE_TAG := agpt_guitar
test-agpt-guitar-samples test-agpt-guitar-samples-parallel: REAL_NOTE_SAMPLE_ROOT := $(AGPT_GUITAR_SAMPLE_DIR)
test-agpt-guitar-samples test-agpt-guitar-samples-parallel: REAL_NOTE_SAMPLE_REQUIRED_SAMPLES := $(AGPT_GUITAR_MIN_GUITAR)
test-agpt-guitar-samples test-agpt-guitar-samples-parallel: REAL_NOTE_SAMPLE_MIN_GUITAR := $(AGPT_GUITAR_MIN_GUITAR)
test-agpt-guitar-samples test-agpt-guitar-samples-parallel: REAL_NOTE_SAMPLE_MAX_FAILURES := $(AGPT_GUITAR_MAX_FAILURES)
test-agpt-guitar-samples: test-agpt-guitar-samples-parallel
test-agpt-guitar-samples-parallel: $(BUILD_DIR)/analyzer_real_note_samples prepare-agpt-guitar-samples scripts/run_with_duration.sh
	+$(RUN_REAL_NOTE_SAMPLE_SHARDS)

.PHONY: download-dreanss-annotations test-download-dreanss-annotations
download-dreanss-annotations: scripts/download_dreanss_annotations.sh | $(INSTRUMENT_SAMPLE_STORE_LINK)
	$(SHELL) scripts/download_dreanss_annotations.sh "$(DREANSS_ANNOTATION_ARCHIVE)" "$(DREANSS_ANNOTATION_ARCHIVE_URL)" "$(DREANSS_ANNOTATION_ARCHIVE_MD5)"

test-download-dreanss-annotations: scripts/download_dreanss_annotations.sh
	$(SHELL) -n scripts/download_dreanss_annotations.sh

.PHONY: discover-dreanss-audio-sources test-discover-dreanss-audio-sources
discover-dreanss-audio-sources: scripts/discover_dreanss_audio_sources.sh
	$(SHELL) scripts/discover_dreanss_audio_sources.sh

test-discover-dreanss-audio-sources: scripts/discover_dreanss_audio_sources.sh
	$(SHELL) -n scripts/discover_dreanss_audio_sources.sh

.PHONY: inspect-agpt-guitar-download test-inspect-agpt-guitar-download
inspect-agpt-guitar-download: scripts/inspect_agpt_guitar_download.sh
	$(SHELL) scripts/inspect_agpt_guitar_download.sh "$(AGPT_GUITAR_ARCHIVE)"

test-inspect-agpt-guitar-download: scripts/inspect_agpt_guitar_download.sh
	$(SHELL) -n scripts/inspect_agpt_guitar_download.sh

.PHONY: wait-agpt-guitar-download
wait-agpt-guitar-download: scripts/inspect_agpt_guitar_download.sh
	$(SHELL) scripts/inspect_agpt_guitar_download.sh "$(AGPT_GUITAR_ARCHIVE)" "25"

.PHONY: inspect-zip-archive inspect-agpt-guitar-archive test-inspect-agpt-guitar-archive test-inspect-zip-archive
inspect-zip-archive: scripts/inspect_zip_archive.py
	@test -n "$(ZIP_ARCHIVE)" || { printf '%s\n' 'set ZIP_ARCHIVE=path/to/archive.zip'; exit 2; }
	$(PYTHON) scripts/inspect_zip_archive.py "$(ZIP_ARCHIVE)"

inspect-agpt-guitar-archive: scripts/inspect_agpt_guitar_archive.py $(AGPT_GUITAR_ARCHIVE)
	python3 scripts/inspect_agpt_guitar_archive.py "$(AGPT_GUITAR_ARCHIVE)"

test-inspect-agpt-guitar-archive: tests/test_inspect_agpt_guitar_archive.py scripts/inspect_agpt_guitar_archive.py
	python3 tests/test_inspect_agpt_guitar_archive.py

test-inspect-zip-archive: tests/test_inspect_zip_archive.py scripts/inspect_zip_archive.py
	python3 tests/test_inspect_zip_archive.py

.PHONY: inspect-dreanss-annotations
inspect-dreanss-annotations: scripts/inspect_zip_archive.py $(DREANSS_ANNOTATION_ARCHIVE)
	python3 scripts/inspect_zip_archive.py "$(DREANSS_ANNOTATION_ARCHIVE)"

.PHONY: inspect-maestro-real-subset
inspect-maestro-real-subset: scripts/inspect_maestro_real_subset.py
	$(PYTHON) scripts/inspect_maestro_real_subset.py "$(MAESTRO_REAL_SAMPLE_DIR)"

.PHONY: test-inspect-maestro-real-subset
test-inspect-maestro-real-subset: tests/test_inspect_maestro_real_subset.py scripts/inspect_maestro_real_subset.py
	$(PYTHON) tests/test_inspect_maestro_real_subset.py

.PHONY: stop-maestro-real-subset-writers
stop-maestro-real-subset-writers: scripts/stop_maestro_real_subset_writers.py
	$(PYTHON) scripts/stop_maestro_real_subset_writers.py

REAL_DATASET_ROOT ?= $(INSTRUMENT_SAMPLE_STORE_LINK)
MUSICNET_SOURCE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/musicnet
MUSICNET_ARCHIVE ?= $(MUSICNET_SOURCE_DIR)/musicnet.tar.gz
MUSICNET_METADATA ?= $(MUSICNET_SOURCE_DIR)/musicnet_metadata.csv
MUSICNET_MIDI_ARCHIVE ?= $(MUSICNET_SOURCE_DIR)/musicnet_midis.tar.gz
MUSICNET_EXTRACT_DIR ?= $(MUSICNET_SOURCE_DIR)/extracted
MUSICNET_20_MEASUREMENT_OUTPUT ?= $(MUSICNET_SOURCE_DIR)/musicnet_20_measurement.out
MUSICNET_FULL_MEASUREMENT_OUTPUT ?= $(MUSICNET_SOURCE_DIR)/musicnet_full_measurement.out
MUSICNET_20_ATTRIBUTE_OUTPUT ?= $(MUSICNET_SOURCE_DIR)/musicnet_20_attributes.tsv
MUSICNET_FULL_ATTRIBUTE_OUTPUT ?= $(MUSICNET_SOURCE_DIR)/musicnet_full_attributes.tsv
MUSICNET_RECORDING_MEASUREMENT_OUTPUT ?= $(MUSICNET_SOURCE_DIR)/musicnet_recording_measurement.out
MUSICNET_RECORDING_ATTRIBUTE_OUTPUT ?= $(MUSICNET_SOURCE_DIR)/musicnet_recording_attributes.tsv
MUSICNET_ROUTING_OUTPUT ?= $(BUILD_DIR)/musicnet_routing.tsv
MUSICNET_ANALYSIS_RECORDING_IDS ?=
MUSICNET_ANALYSIS_MAX_RECORDINGS ?= 1
MUSICNET_DOWNLOAD_CONNECTIONS ?= 8
MUSICNET_ARCHIVE_URL ?= https://zenodo.org/api/records/5120004/files/musicnet.tar.gz/content
MUSICNET_METADATA_URL ?= https://zenodo.org/api/records/5120004/files/musicnet_metadata.csv/content
MUSICNET_MIDI_ARCHIVE_URL ?= https://zenodo.org/api/records/5120004/files/musicnet_midis.tar.gz/content
DAGSTUHL_CHOIRSET_SOURCE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/dagstuhl_choirset
DAGSTUHL_CHOIRSET_ARCHIVE ?= $(DAGSTUHL_CHOIRSET_SOURCE_DIR)/DagstuhlChoirSet.zip
DAGSTUHL_CHOIRSET_EXTRACT_DIR ?= $(DAGSTUHL_CHOIRSET_SOURCE_DIR)/extracted
DAGSTUHL_CHOIRSET_PREPARED_DIR ?= $(DAGSTUHL_CHOIRSET_SOURCE_DIR)/prepared-multitrack
DAGSTUHL_CHOIRSET_PREPARE_LOCK_DIR ?= $(BUILD_DIR)/locks/dagstuhl_choirset_prepare.lock
DAGSTUHL_CHOIRSET_MUSICNET_DIR ?= $(DAGSTUHL_CHOIRSET_SOURCE_DIR)/musicnet-fixture
DAGSTUHL_CHOIRSET_ATTRIBUTE_OUTPUT ?= $(BUILD_DIR)/dagstuhl_choirset_attributes.tsv
DAGSTUHL_CHOIRSET_MEASUREMENT_OUTPUT ?= $(BUILD_DIR)/dagstuhl_choirset_measurement.tsv
DAGSTUHL_CHOIRSET_VALIDATION_OUTPUT ?= $(BUILD_DIR)/dagstuhl_choirset_validation.txt
DAGSTUHL_CHOIRSET_INSPECTION_OUTPUT ?= $(BUILD_DIR)/dagstuhl_choirset_inventory.txt
DAGSTUHL_CHOIRSET_PATTERN_OUTPUT ?= $(BUILD_DIR)/dagstuhl_choirset_pattern_rows.tsv
DAGSTUHL_CHOIRSET_OWNERSHIP_PATTERN_REPORT ?= $(BUILD_DIR)/dagstuhl_choirset_ownership_pattern_report.txt
DAGSTUHL_CHOIRSET_CROSS_CORPUS_OWNERSHIP_OUTPUT ?= $(BUILD_DIR)/dagstuhl_choirset_cross_corpus_ownership.tsv
DAGSTUHL_CHOIRSET_SHARED_OWNERSHIP_PATTERN_REPORT ?= $(BUILD_DIR)/dagstuhl_choirset_shared_ownership_pattern_report.txt
DAGSTUHL_CHOIRSET_ARCHIVE_URL ?= https://zenodo.org/api/records/3897182/files/DagstuhlChoirSet.zip/content
