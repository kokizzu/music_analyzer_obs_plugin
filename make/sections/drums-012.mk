
prepare-mdb-drums-samples: scripts/prepare_mdb_drums_samples.py scripts/run_with_lock.sh | $(BUILD_DIR)
	+@if [ -L "$(MDB_DRUMS_SAMPLE_DIR)" ]; then :; else $(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR="$(notdir $(MDB_DRUMS_SAMPLE_DIR))"; fi
	$(SHELL) scripts/run_with_lock.sh "$(MDB_DRUMS_PREP_LOCK_DIR)" -- env MDB_DRUMS_SAMPLE_DIR="$(MDB_DRUMS_SAMPLE_DIR)" MDB_DRUMS_SOURCE_ROOT="$(MDB_DRUMS_SOURCE_ROOT)" MDB_DRUMS_AUDIO_FLAVOR="$(MDB_DRUMS_AUDIO_FLAVOR)" MDB_DRUMS_RECORDING_LIMIT="$(MDB_DRUMS_RECORDING_LIMIT)" MDB_DRUMS_MIN_RECORDINGS="$(MDB_DRUMS_MIN_RECORDINGS)" $(PYTHON) scripts/prepare_mdb_drums_samples.py --output "$(MDB_DRUMS_SAMPLE_DIR)" --source-root "$(MDB_DRUMS_SOURCE_ROOT)" --audio-flavor "$(MDB_DRUMS_AUDIO_FLAVOR)" --limit "$(MDB_DRUMS_RECORDING_LIMIT)" --min-recordings "$(MDB_DRUMS_MIN_RECORDINGS)"

.PHONY: download-babyslakh probe-babyslakh-download test-download-babyslakh-script download-babyslakh-background stop-babyslakh-background reset-babyslakh-download-control finalize-babyslakh-download discard-babyslakh-corrupt-partial inspect-babyslakh-download inspect-babyslakh-downloader test-download-babyslakh-background-scripts test-babyslakh-background-extraction-scripts inspect-babyslakh-extraction extract-babyslakh-background test-inspect-babyslakh-archive test-extract-babyslakh-archive test-prepare-babyslakh-drums inspect-babyslakh-archive inspect-babyslakh-archive-existing extract-babyslakh inspect-babyslakh prepare-babyslakh-drums measure-babyslakh-drums
.PHONY: probe-egmd-download check-egmd-storage download-egmd-background inspect-egmd-download test-probe-egmd-download-script test-check-egmd-storage-script test-download-egmd-script test-start-egmd-download-script test-inspect-egmd-download-script download-enst-drums inspect-enst-drums prepare-enst-drums-samples measure-enst-drums test-download-enst-drums-script test-prepare-enst-drums-samples probe-virtuosity-drums-source test-probe-virtuosity-drums-source download-virtuosity-drums test-download-virtuosity-drums-script prepare-virtuosity-drums-samples measure-virtuosity-drums analyze-virtuosity-drums-primary-attribute-rows find-virtuosity-drum-primary-attribute-patterns test-prepare-virtuosity-drums-samples download-29k-drums inspect-29k-drums-download inspect-29k-drums-archive prepare-29k-drums-samples measure-29k-drums analyze-29k-drums-primary-attribute-rows find-29k-drum-primary-attribute-patterns find-cached-protected-drum-primary-attribute-patterns test-download-29k-drums-script test-inspect-29k-drums-download test-inspect-29k-drums-archive test-prepare-29k-drums-samples test-measure-29k-drums-makefile download-fsd50k-rim-metadata inspect-fsd50k-rim-metadata test-download-fsd50k-rim-metadata-script test-inspect-fsd50k-rim-metadata
probe-egmd-download: scripts/probe_egmd_download.sh
	$(SHELL) scripts/probe_egmd_download.sh "$(EGMD_ARCHIVE_URL)"

test-probe-egmd-download-script: scripts/probe_egmd_download.sh
	sh -n scripts/probe_egmd_download.sh

check-egmd-storage: scripts/check_egmd_storage.sh
	$(SHELL) scripts/check_egmd_storage.sh "$(EGMD_SOURCE_DIR)" "$(EGMD_ARCHIVE_BYTES)"

test-check-egmd-storage-script: scripts/check_egmd_storage.sh
	sh -n scripts/check_egmd_storage.sh

download-egmd-background: check-egmd-storage scripts/download_egmd.sh scripts/start_egmd_download.sh | $(BUILD_DIR)
	$(SHELL) scripts/start_egmd_download.sh "$(CURDIR)/scripts/download_egmd.sh" "$(EGMD_ARCHIVE)" "$(EGMD_ARCHIVE_URL)" "$(EGMD_ARCHIVE_MD5)" "$(EGMD_DOWNLOAD_LOG)" "$(EGMD_DOWNLOAD_PID)"

inspect-egmd-download: scripts/inspect_egmd_download.sh
	$(SHELL) scripts/inspect_egmd_download.sh "$(EGMD_ARCHIVE)" "$(EGMD_DOWNLOAD_LOG)" "$(EGMD_DOWNLOAD_PID)"

test-download-egmd-script: scripts/download_egmd.sh
	sh -n scripts/download_egmd.sh

test-start-egmd-download-script: scripts/start_egmd_download.sh
	sh -n scripts/start_egmd_download.sh

test-inspect-egmd-download-script: scripts/inspect_egmd_download.sh
	sh -n scripts/inspect_egmd_download.sh

download-enst-drums: scripts/download_enst_drums.sh
	$(SHELL) scripts/download_enst_drums.sh "$(ENST_DRUMS_ARCHIVE)" "$(ENST_DRUMS_ARCHIVE_URL)" "$(ENST_DRUMS_ARCHIVE_MD5)" "$(ENST_DRUMS_LICENSE_ACCEPTED)"

inspect-enst-drums: download-enst-drums scripts/inspect_enst_drums_archive.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_enst_drums_archive.py "$(ENST_DRUMS_ARCHIVE)" > "$(ENST_DRUMS_INSPECTION)"
	cat "$(ENST_DRUMS_INSPECTION)"

prepare-enst-drums-samples: inspect-enst-drums scripts/prepare_enst_drums_samples.py
	+@if [ -L "$(ENST_DRUMS_SAMPLE_DIR)" ]; then :; else $(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR="$(notdir $(ENST_DRUMS_SAMPLE_DIR))"; fi
	$(PYTHON) scripts/prepare_enst_drums_samples.py --archive "$(ENST_DRUMS_ARCHIVE)" --output "$(ENST_DRUMS_SAMPLE_DIR)" --limit-per-category "$(ENST_DRUMS_LIMIT_PER_CATEGORY)" --min-per-category "$(ENST_DRUMS_MIN_PER_CATEGORY)" --reset-generated

measure-enst-drums: $(BUILD_DIR)/analyzer_drum_samples prepare-enst-drums-samples | $(BUILD_DIR)
	env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES="tom,ride,rim" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_SAMPLES_PER_CATEGORY=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY_LIMIT=4000 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(ENST_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 $(BUILD_DIR)/analyzer_drum_samples > "$(ENST_DRUMS_MEASUREMENT)" 2>&1
	cat "$(ENST_DRUMS_MEASUREMENT)"

test-prepare-enst-drums-samples: tests/test_prepare_enst_drums_samples.py scripts/prepare_enst_drums_samples.py
	$(PYTHON) tests/test_prepare_enst_drums_samples.py

probe-virtuosity-drums-source: scripts/probe_virtuosity_drums_source.sh | $(BUILD_DIR)
	$(SHELL) scripts/probe_virtuosity_drums_source.sh "$(VIRTUOSITY_DRUMS_REPOSITORY)" "$(VIRTUOSITY_DRUMS_BRANCH)" > "$(VIRTUOSITY_DRUMS_SOURCE_PROBE)"
	cat "$(VIRTUOSITY_DRUMS_SOURCE_PROBE)"

test-probe-virtuosity-drums-source: scripts/probe_virtuosity_drums_source.sh
	sh -n scripts/probe_virtuosity_drums_source.sh


download-virtuosity-drums: configure-instrument-sample-store scripts/download_virtuosity_drums.sh
	$(SHELL) scripts/download_virtuosity_drums.sh "$(VIRTUOSITY_DRUMS_SOURCE_DIR)" "$(VIRTUOSITY_DRUMS_REPOSITORY)" "$(VIRTUOSITY_DRUMS_COMMIT)"

test-download-virtuosity-drums-script: scripts/download_virtuosity_drums.sh
	sh -n scripts/download_virtuosity_drums.sh

prepare-virtuosity-drums-samples: download-virtuosity-drums scripts/prepare_virtuosity_drums_samples.py
	$(PYTHON) scripts/prepare_virtuosity_drums_samples.py --source "$(VIRTUOSITY_DRUMS_SOURCE_DIR)" --output "$(VIRTUOSITY_DRUMS_SAMPLE_DIR)" --limit-per-category "$(VIRTUOSITY_DRUMS_LIMIT_PER_CATEGORY)" --min-per-category "$(VIRTUOSITY_DRUMS_MIN_PER_CATEGORY)"

measure-virtuosity-drums: $(BUILD_DIR)/analyzer_drum_samples prepare-virtuosity-drums-samples | $(BUILD_DIR)
	env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES="tom,ride,rim" MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY_LIMIT=4000 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(VIRTUOSITY_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 $(BUILD_DIR)/analyzer_drum_samples > "$(VIRTUOSITY_DRUMS_MEASUREMENT)" 2>&1
	cat "$(VIRTUOSITY_DRUMS_MEASUREMENT)"
	+$(MAKE) update-detection-accuracy-report-cached

$(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS): $(VIRTUOSITY_DRUMS_MEASUREMENT) scripts/analyze_drum_primary_debug.py | $(BUILD_DIR)
	$(PYTHON) scripts/analyze_drum_primary_debug.py --dump-rows --include-debug-rows "$(VIRTUOSITY_DRUMS_MEASUREMENT)" > "$@"

analyze-virtuosity-drums-primary-attribute-rows: measure-virtuosity-drums
	+$(MAKE) "$(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS)"
	@printf '%s\n' "Virtuosity Drums primary attribute TSV: $(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS)"

find-virtuosity-drum-primary-attribute-patterns: $(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS) scripts/find_drum_attribute_patterns.py
	$(PYTHON) scripts/find_drum_attribute_patterns.py "$(VIRTUOSITY_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" $(if $(PATTERN_ROUTE),--route "$(PATTERN_ROUTE)") --jobs "$(DRUM_PATTERN_JOBS)" $(PATTERN_ARGS)

test-prepare-virtuosity-drums-samples: tests/test_prepare_virtuosity_drums_samples.py scripts/prepare_virtuosity_drums_samples.py
	$(PYTHON) tests/test_prepare_virtuosity_drums_samples.py

test-download-enst-drums-script: scripts/download_enst_drums.sh tests/test_download_enst_drums_script.py
	sh -n scripts/download_enst_drums.sh
	$(PYTHON) tests/test_download_enst_drums_script.py

download-fsd50k-rim-metadata: configure-instrument-sample-store scripts/download_fsd50k_rim_metadata.sh
	$(SHELL) scripts/download_fsd50k_rim_metadata.sh "$(FSD50K_RIM_SOURCE_DIR)" "$(PYTHON)"
