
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


.PHONY: download-pixabay-rim-shot-candidate measure-pixabay-rim-shot-candidate
download-pixabay-rim-shot-candidate: configure-instrument-sample-store scripts/download_pixabay_rimshot_candidate.sh
	$(SHELL) scripts/download_pixabay_rimshot_candidate.sh "$(PIXABAY_RIM_SHOT_MP3)" "$(PIXABAY_RIM_SHOT_WAV)" "$(PIXABAY_RIM_SHOT_URL)" "$(PIXABAY_RIM_SHOT_SHA256)" "Pixabay/theundecided-Freesound-Rim-Shot"

measure-pixabay-rim-shot-candidate: $(BUILD_DIR)/analyzer_drum_samples download-pixabay-rim-shot-candidate scripts/inspect_pixabay_rimshot_measurement.py scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) pixabay_rim_shot_candidate env MUSIC_ANALYZER_DRUM_SAMPLE_VERBOSE_ALL=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_SAMPLES_PER_CATEGORY=1 MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY=rim MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_KICK_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_TOM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLE_MAX_RIM_FALSE_PERCENT=100 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="$(PIXABAY_RIM_SHOT_SOURCE_DIR)" $(BUILD_DIR)/analyzer_drum_samples > "$(PIXABAY_RIM_SHOT_MEASUREMENT)" 2>&1
	$(PYTHON) scripts/inspect_pixabay_rimshot_measurement.py "$(PIXABAY_RIM_SHOT_MEASUREMENT)" --output "$(PIXABAY_RIM_SHOT_MEASUREMENT_AUDIT)"
	cat "$(PIXABAY_RIM_SHOT_MEASUREMENT)"
	cat "$(PIXABAY_RIM_SHOT_MEASUREMENT_AUDIT)"

download-29k-drums: scripts/download_29k_samples_drums.sh
	$(SHELL) scripts/download_29k_samples_drums.sh "$(SAMPLES29K_DRUMS_ARCHIVE)" "$(SAMPLES29K_DRUMS_ARCHIVE_URL)" "$(SAMPLES29K_DRUMS_ARCHIVE_MD5)" "$(PYTHON)"

inspect-29k-drums-download: scripts/inspect_29k_samples_drums_download.py
	$(PYTHON) scripts/inspect_29k_samples_drums_download.py "$(SAMPLES29K_DRUMS_ARCHIVE)" "$(SAMPLES29K_DRUMS_JOB_LOG)"

inspect-29k-drums-archive: download-29k-drums scripts/inspect_29k_samples_drums.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_29k_samples_drums.py "$(SAMPLES29K_DRUMS_ARCHIVE)" > "$(SAMPLES29K_DRUMS_INSPECTION)"
	cat "$(SAMPLES29K_DRUMS_INSPECTION)"
