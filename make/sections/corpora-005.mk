
prepare-29k-drums-samples: inspect-29k-drums-archive scripts/prepare_29k_samples_drums.py
	$(PYTHON) scripts/prepare_29k_samples_drums.py --archive "$(SAMPLES29K_DRUMS_ARCHIVE)" --output "$(SAMPLES29K_DRUMS_SAMPLE_DIR)" --limit-per-category "$(SAMPLES29K_DRUMS_LIMIT_PER_CATEGORY)" --min-per-category "$(SAMPLES29K_DRUMS_MIN_PER_CATEGORY)"

measure-29k-drums: $(BUILD_DIR)/analyzer_drum_samples prepare-29k-drums-samples | $(BUILD_DIR)
	env MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES="tom,ride" MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY=1 MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_PRIMARY_LIMIT=4000 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(SAMPLES29K_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 $(BUILD_DIR)/analyzer_drum_samples > "$(SAMPLES29K_DRUMS_MEASUREMENT)" 2>&1
	cat "$(SAMPLES29K_DRUMS_MEASUREMENT)"
	+$(MAKE) update-detection-accuracy-report-cached

$(SAMPLES29K_DRUMS_PRIMARY_ATTRIBUTE_ROWS): $(SAMPLES29K_DRUMS_MEASUREMENT) scripts/analyze_drum_primary_debug.py | $(BUILD_DIR)
	$(PYTHON) scripts/analyze_drum_primary_debug.py --dump-rows --include-debug-rows "$(SAMPLES29K_DRUMS_MEASUREMENT)" > "$(SAMPLES29K_DRUMS_PRIMARY_ATTRIBUTE_ROWS)"

analyze-29k-drums-primary-attribute-rows: measure-29k-drums
	+$(MAKE) "$(SAMPLES29K_DRUMS_PRIMARY_ATTRIBUTE_ROWS)"
	+$(MAKE) update-detection-accuracy-report-cached
	@printf '%s\n' "29k drum primary attribute TSV: $(SAMPLES29K_DRUMS_PRIMARY_ATTRIBUTE_ROWS)"

find-29k-drum-primary-attribute-patterns: $(SAMPLES29K_DRUMS_PRIMARY_ATTRIBUTE_ROWS) scripts/find_drum_attribute_patterns.py
	$(PYTHON) scripts/find_drum_attribute_patterns.py "$(SAMPLES29K_DRUMS_PRIMARY_ATTRIBUTE_ROWS)" $(if $(PATTERN_ROUTE),--route "$(PATTERN_ROUTE)") --jobs "$(DRUM_PATTERN_JOBS)" $(PATTERN_ARGS)

find-cached-protected-drum-primary-attribute-patterns: scripts/find_drum_attribute_patterns.py
	@set --; for path in $(DRUM_PROTECTED_PRIMARY_ATTRIBUTE_INPUTS); do if [ -f "$$path" ]; then set -- "$$@" "$$path"; fi; done; if [ "$$#" -eq 0 ]; then printf '%s\n' "cached protected drum primary pattern candidates: skipped; no attribute rows"; else $(PYTHON) scripts/find_drum_attribute_patterns.py "$$@" $(if $(PATTERN_ROUTE),--route "$(PATTERN_ROUTE)") --jobs "$(DRUM_PATTERN_JOBS)" $(PATTERN_ARGS) > "$(CACHED_PROTECTED_DRUM_PRIMARY_PATTERN_REPORT)"; printf '%s\n' "cached protected drum primary patterns: $(CACHED_PROTECTED_DRUM_PRIMARY_PATTERN_REPORT)"; fi

test-download-29k-drums-script: scripts/download_29k_samples_drums.sh
	sh -n scripts/download_29k_samples_drums.sh

test-inspect-29k-drums-download: tests/test_inspect_29k_samples_drums_download.py scripts/inspect_29k_samples_drums_download.py
	$(PYTHON) tests/test_inspect_29k_samples_drums_download.py

test-prepare-29k-drums-samples: tests/test_prepare_29k_samples_drums.py scripts/prepare_29k_samples_drums.py
	$(PYTHON) tests/test_prepare_29k_samples_drums.py

test-measure-29k-drums-makefile: tests/test_measure_29k_drums_makefile.py Makefile
	$(PYTHON) tests/test_measure_29k_drums_makefile.py

test-inspect-29k-drums-archive: tests/test_inspect_29k_samples_drums.py scripts/inspect_29k_samples_drums.py
	$(PYTHON) tests/test_inspect_29k_samples_drums.py

download-babyslakh: scripts/download_babyslakh.sh
	$(SHELL) scripts/download_babyslakh.sh "$(BABYSLAKH_ARCHIVE)" "$(BABYSLAKH_ARCHIVE_URL)" "$(BABYSLAKH_ARCHIVE_MD5)" "$(BABYSLAKH_DOWNLOAD_CONNECTIONS)"

probe-babyslakh-download: scripts/probe_babyslakh_download.sh
	$(SHELL) scripts/probe_babyslakh_download.sh "$(BABYSLAKH_ARCHIVE_URL)"

test-download-babyslakh-script: scripts/download_babyslakh.sh
	sh -n scripts/download_babyslakh.sh

download-babyslakh-background: scripts/start_babyslakh_background_download.sh scripts/download_babyslakh_background_worker.sh
	$(SHELL) scripts/start_babyslakh_background_download.sh "$(BABYSLAKH_ARCHIVE)" "$(BABYSLAKH_ARCHIVE_URL)" "$(BABYSLAKH_ARCHIVE_MD5)" "$(CURDIR)/scripts/download_babyslakh_background_worker.sh" "$(BABYSLAKH_DOWNLOAD_CONNECTIONS)"

stop-babyslakh-background: scripts/stop_babyslakh_background_download.sh
	$(SHELL) scripts/stop_babyslakh_background_download.sh

reset-babyslakh-download-control: scripts/reset_babyslakh_download_control.sh
	$(SHELL) scripts/reset_babyslakh_download_control.sh "$(BABYSLAKH_ARCHIVE)"

finalize-babyslakh-download: scripts/finalize_babyslakh_partial.sh
	$(SHELL) scripts/finalize_babyslakh_partial.sh "$(BABYSLAKH_ARCHIVE)" "$(BABYSLAKH_ARCHIVE_MD5)"

discard-babyslakh-corrupt-partial: scripts/discard_babyslakh_corrupt_partial.sh
	$(SHELL) scripts/discard_babyslakh_corrupt_partial.sh "$(BABYSLAKH_ARCHIVE)" "$(BABYSLAKH_ARCHIVE_MD5)"

inspect-babyslakh-download: scripts/inspect_babyslakh_download.py
	$(PYTHON) scripts/inspect_babyslakh_download.py "$(BABYSLAKH_ARCHIVE)"

inspect-babyslakh-downloader: scripts/inspect_download_accelerator.py
	$(PYTHON) scripts/inspect_download_accelerator.py

test-download-babyslakh-background-scripts: scripts/start_babyslakh_background_download.sh scripts/stop_babyslakh_background_download.sh scripts/reset_babyslakh_download_control.sh scripts/finalize_babyslakh_partial.sh scripts/discard_babyslakh_corrupt_partial.sh scripts/download_babyslakh_background_worker.sh scripts/inspect_babyslakh_download.py
	sh -n scripts/start_babyslakh_background_download.sh
	sh -n scripts/stop_babyslakh_background_download.sh
	sh -n scripts/reset_babyslakh_download_control.sh
	sh -n scripts/finalize_babyslakh_partial.sh
	sh -n scripts/discard_babyslakh_corrupt_partial.sh
	sh -n scripts/download_babyslakh_background_worker.sh
	$(PYTHON) -m py_compile scripts/inspect_babyslakh_download.py

test-babyslakh-background-extraction-scripts: scripts/start_babyslakh_background_extraction.sh scripts/extract_babyslakh_background_worker.sh scripts/inspect_babyslakh_extraction.py
	sh -n scripts/start_babyslakh_background_extraction.sh
	sh -n scripts/extract_babyslakh_background_worker.sh
	$(PYTHON) -m py_compile scripts/inspect_babyslakh_extraction.py

test-inspect-babyslakh-archive: tests/test_inspect_babyslakh_archive.py scripts/inspect_babyslakh_archive.py
	$(PYTHON) tests/test_inspect_babyslakh_archive.py

test-extract-babyslakh-archive: tests/test_extract_babyslakh_archive.py scripts/extract_babyslakh_archive.py
	$(PYTHON) tests/test_extract_babyslakh_archive.py

test-prepare-babyslakh-drums: tests/test_prepare_babyslakh_drums.py scripts/prepare_babyslakh_drums.py tests/inspect_slakh_dataset.py
	$(PYTHON) tests/test_prepare_babyslakh_drums.py

inspect-babyslakh-archive: download-babyslakh scripts/inspect_babyslakh_archive.py
	$(PYTHON) scripts/inspect_babyslakh_archive.py "$(BABYSLAKH_ARCHIVE)"


inspect-babyslakh-archive-existing: scripts/inspect_babyslakh_archive.py
	$(PYTHON) scripts/inspect_babyslakh_archive.py "$(BABYSLAKH_ARCHIVE)"

extract-babyslakh: inspect-babyslakh-archive scripts/extract_babyslakh_archive.py
	$(PYTHON) scripts/extract_babyslakh_archive.py "$(BABYSLAKH_ARCHIVE)" "$(BABYSLAKH_EXTRACTED_DIR)"

extract-babyslakh-background: inspect-babyslakh-archive-existing scripts/start_babyslakh_background_extraction.sh scripts/extract_babyslakh_background_worker.sh scripts/extract_babyslakh_archive.py
	$(SHELL) scripts/start_babyslakh_background_extraction.sh "$(BABYSLAKH_ARCHIVE)" "$(BABYSLAKH_EXTRACTED_DIR)" "$(PYTHON)" "$(CURDIR)/scripts/extract_babyslakh_archive.py" "$(CURDIR)/scripts/extract_babyslakh_background_worker.sh"

inspect-babyslakh-extraction: scripts/inspect_babyslakh_extraction.py
	$(PYTHON) scripts/inspect_babyslakh_extraction.py "$(BABYSLAKH_EXTRACTED_DIR)"

inspect-babyslakh: extract-babyslakh tests/inspect_slakh_dataset.py
	MUSIC_ANALYZER_SLAKH_ROOT="$(BABYSLAKH_EXTRACTED_DIR)" MUSIC_ANALYZER_SLAKH_REQUIRED_TRACKS="$(BABYSLAKH_REQUIRED_TRACKS)" $(PYTHON) tests/inspect_slakh_dataset.py

prepare-babyslakh-drums: inspect-babyslakh-archive-existing scripts/prepare_babyslakh_drums.py tests/inspect_slakh_dataset.py
	$(PYTHON) scripts/prepare_babyslakh_drums.py --root "$(BABYSLAKH_EXTRACTED_DIR)" --output "$(BABYSLAKH_DRUMS_SAMPLE_DIR)" --min-recordings "$(BABYSLAKH_DRUMS_MIN_RECORDINGS)"

measure-babyslakh-drums: $(BUILD_DIR)/analyzer_egmd prepare-babyslakh-drums | $(BUILD_DIR)
	env MUSIC_ANALYZER_EGMD_ROOT="$(BABYSLAKH_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_SOURCE_NAME="BabySlakh drums" MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(BABYSLAKH_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 $(BUILD_DIR)/analyzer_egmd > "$(BABYSLAKH_DRUMS_LOG)" 2>&1
	cat "$(BABYSLAKH_DRUMS_LOG)"

.PHONY: test-audit-babyslakh-drum-calibration audit-babyslakh-drum-calibration
test-audit-babyslakh-drum-calibration: tests/test_audit_babyslakh_drum_calibration.py scripts/audit_babyslakh_drum_calibration.py
	$(PYTHON) tests/test_audit_babyslakh_drum_calibration.py
