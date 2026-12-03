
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

inspect-fsd50k-rim-metadata: download-fsd50k-rim-metadata scripts/inspect_fsd50k_rim_metadata.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_fsd50k_rim_metadata.py "$(FSD50K_RIM_GROUND_TRUTH_ARCHIVE)" "$(FSD50K_RIM_METADATA_ARCHIVE)" --output "$(FSD50K_RIM_METADATA_AUDIT)"
	cat "$(FSD50K_RIM_METADATA_AUDIT)"

test-download-fsd50k-rim-metadata-script: scripts/download_fsd50k_rim_metadata.sh
	sh -n scripts/download_fsd50k_rim_metadata.sh

test-inspect-fsd50k-rim-metadata: tests/test_inspect_fsd50k_rim_metadata.py scripts/inspect_fsd50k_rim_metadata.py
	$(PYTHON) tests/test_inspect_fsd50k_rim_metadata.py

.PHONY: download-commons-rimshot-candidate inspect-commons-rimshot-candidate test-commons-rimshot-candidate
download-commons-rimshot-candidate: configure-instrument-sample-store scripts/download_commons_rimshot_candidate.sh
	$(SHELL) scripts/download_commons_rimshot_candidate.sh "$(COMMONS_RIMSHOT_AUDIO)" "$(COMMONS_RIMSHOT_URL)" "$(COMMONS_RIMSHOT_SHA1)"

inspect-commons-rimshot-candidate: download-commons-rimshot-candidate scripts/inspect_commons_rimshot_candidate.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_commons_rimshot_candidate.py "$(COMMONS_RIMSHOT_AUDIO)" --output "$(COMMONS_RIMSHOT_CANDIDATE_AUDIT)"
	cat "$(COMMONS_RIMSHOT_CANDIDATE_AUDIT)"

test-commons-rimshot-candidate: scripts/download_commons_rimshot_candidate.sh scripts/inspect_commons_rimshot_candidate.py tests/test_inspect_commons_rimshot_candidate.py
	sh -n scripts/download_commons_rimshot_candidate.sh
	$(PYTHON) tests/test_inspect_commons_rimshot_candidate.py

.PHONY: resolve-pixabay-rimshot-candidate resolve-pixabay-rimshot-f-candidate resolve-pixabay-rim-shot-candidate test-resolve-pixabay-rimshot-candidate
resolve-pixabay-rimshot-candidate: scripts/resolve_pixabay_rimshot_candidate.py | $(BUILD_DIR)
	$(PYTHON) scripts/resolve_pixabay_rimshot_candidate.py --output "$(PIXABAY_RIMSHOT_CANDIDATE_AUDIT)"
	cat "$(PIXABAY_RIMSHOT_CANDIDATE_AUDIT)"

resolve-pixabay-rimshot-f-candidate: scripts/resolve_pixabay_rimshot_candidate.py | $(BUILD_DIR)
	$(PYTHON) scripts/resolve_pixabay_rimshot_candidate.py --page "https://pixabay.com/sound-effects/rimshot-f-56918/" --require "RimShot-f" --require "gnuoctathorpe" --require "Free for use" --candidate-name "pixabay_rimshot_f_candidate" --duration-seconds "unverified" --origin-license "unverified"

resolve-pixabay-rim-shot-candidate: scripts/resolve_pixabay_rimshot_candidate.py | $(BUILD_DIR)
	$(PYTHON) scripts/resolve_pixabay_rimshot_candidate.py --output "$(PIXABAY_RIM_SHOT_CANDIDATE_AUDIT)" --page "https://pixabay.com/sound-effects/musical-rim-shot-90328/" --require "Rim Shot" --require "theundecided" --require "Free for use" --candidate-name "pixabay_rim_shot_candidate" --duration-seconds "4" --origin-license "Pixabay-Content-License"
	cat "$(PIXABAY_RIM_SHOT_CANDIDATE_AUDIT)"

.PHONY: discover-pixabay-rimshot-f-checksum
discover-pixabay-rimshot-f-checksum: configure-instrument-sample-store scripts/discover_pixabay_rimshot_checksum.sh
	$(SHELL) scripts/discover_pixabay_rimshot_checksum.sh "$(PIXABAY_RIMSHOT_F_MP3)" "$(PIXABAY_RIMSHOT_F_URL)"

.PHONY: discover-pixabay-rim-shot-checksum
discover-pixabay-rim-shot-checksum: configure-instrument-sample-store scripts/discover_pixabay_rimshot_checksum.sh
	$(SHELL) scripts/discover_pixabay_rimshot_checksum.sh "$(PIXABAY_RIM_SHOT_MP3)" "$(PIXABAY_RIM_SHOT_URL)"

test-resolve-pixabay-rimshot-candidate: scripts/resolve_pixabay_rimshot_candidate.py tests/test_resolve_pixabay_rimshot_candidate.py
	$(PYTHON) tests/test_resolve_pixabay_rimshot_candidate.py

.PHONY: download-pixabay-rimshot-candidate measure-pixabay-rimshot-candidate
download-pixabay-rimshot-candidate: configure-instrument-sample-store scripts/download_pixabay_rimshot_candidate.sh
	$(SHELL) scripts/download_pixabay_rimshot_candidate.sh "$(PIXABAY_RIMSHOT_MP3)" "$(PIXABAY_RIMSHOT_WAV)" "$(PIXABAY_RIMSHOT_URL)" "$(PIXABAY_RIMSHOT_SHA256)" "Pixabay/Sajmund-Freesound-Rimshot-sweet"

measure-pixabay-rimshot-candidate: $(BUILD_DIR)/analyzer_drum_samples download-pixabay-rimshot-candidate scripts/inspect_pixabay_rimshot_measurement.py scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) pixabay_rimshot_candidate env MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_SAMPLES_PER_CATEGORY=1 MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(PIXABAY_RIMSHOT_SOURCE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(PIXABAY_RIMSHOT_MEASUREMENT)" 2>&1
	$(PYTHON) scripts/inspect_pixabay_rimshot_measurement.py "$(PIXABAY_RIMSHOT_MEASUREMENT)" --output "$(PIXABAY_RIMSHOT_MEASUREMENT_AUDIT)"
	cat "$(PIXABAY_RIMSHOT_MEASUREMENT)"
	cat "$(PIXABAY_RIMSHOT_MEASUREMENT_AUDIT)"

.PHONY: test-inspect-pixabay-rimshot-measurement
test-inspect-pixabay-rimshot-measurement: scripts/inspect_pixabay_rimshot_measurement.py tests/test_inspect_pixabay_rimshot_measurement.py
	$(PYTHON) tests/test_inspect_pixabay_rimshot_measurement.py

.PHONY: download-pixabay-rimshot-f-candidate measure-pixabay-rimshot-f-candidate
download-pixabay-rimshot-f-candidate: configure-instrument-sample-store scripts/download_pixabay_rimshot_candidate.sh
	$(SHELL) scripts/download_pixabay_rimshot_candidate.sh "$(PIXABAY_RIMSHOT_F_MP3)" "$(PIXABAY_RIMSHOT_F_WAV)" "$(PIXABAY_RIMSHOT_F_URL)" "$(PIXABAY_RIMSHOT_F_SHA256)" "Pixabay/gnuoctathorpe-Freesound-RimShot-f"

measure-pixabay-rimshot-f-candidate: $(BUILD_DIR)/analyzer_drum_samples download-pixabay-rimshot-f-candidate scripts/inspect_pixabay_rimshot_measurement.py scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) pixabay_rimshot_f_candidate env MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_SAMPLES_PER_CATEGORY=1 MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(PIXABAY_RIMSHOT_F_SOURCE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(PIXABAY_RIMSHOT_F_MEASUREMENT)" 2>&1
	$(PYTHON) scripts/inspect_pixabay_rimshot_measurement.py "$(PIXABAY_RIMSHOT_F_MEASUREMENT)" --output "$(PIXABAY_RIMSHOT_F_MEASUREMENT_AUDIT)"
	cat "$(PIXABAY_RIMSHOT_F_MEASUREMENT)"
	cat "$(PIXABAY_RIMSHOT_F_MEASUREMENT_AUDIT)"
