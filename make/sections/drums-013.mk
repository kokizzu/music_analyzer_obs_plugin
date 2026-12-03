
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

audit-babyslakh-drum-calibration: measure-babyslakh-drums scripts/audit_babyslakh_drum_calibration.py | $(BUILD_DIR)
	$(PYTHON) scripts/audit_babyslakh_drum_calibration.py --mdb "$(MDB_DRUMS_WINDOW_LOG).summary" --star "$(STAR_DRUMS_MISS_LOG).windows.summary" --babyslakh "$(BABYSLAKH_DRUMS_LOG)" --output "$(BABYSLAKH_DRUM_CALIBRATION_AUDIT)"

test-mdb-drums-samples: test-mdb-drums-samples-parallel

test-mdb-drums-samples-serial: $(BUILD_DIR)/analyzer_egmd prepare-mdb-drums-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_mdb_drums_samples env MUSIC_ANALYZER_EGMD_ROOT="$(MDB_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(MDB_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(MDB_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT="$(MDB_DRUMS_MIN_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT="$(MDB_DRUMS_MIN_WINDOW_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT="$(MDB_DRUMS_MIN_PRECISION_PERCENT)" MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT="$(MDB_DRUMS_MAX_FALSE_POSITIVE_WINDOWS_PERCENT)" $(BUILD_DIR)/analyzer_egmd

test-mdb-drums-samples-parallel: $(BUILD_DIR)/analyzer_egmd prepare-mdb-drums-samples scripts/check_egmd_shards.py scripts/run_with_lock.sh scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) analyzer_mdb_drums_samples_parallel $(SHELL) scripts/run_with_lock.sh "$(MDB_DRUMS_LOCK_DIR)" -- "$(MAKE)" test-mdb-drums-samples-parallel-unlocked

test-mdb-drums-samples-parallel-unlocked: $(BUILD_DIR)/analyzer_egmd prepare-mdb-drums-samples scripts/check_egmd_shards.py scripts/run_with_duration.sh
	+$(MAKE) $(MDB_DRUMS_TEST_MAKE_JOBS) $(MDB_DRUMS_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_mdb_drums_shards $(PYTHON) scripts/check_egmd_shards.py --min-recordings "$(MDB_DRUMS_MIN_RECORDINGS)" --min-windows "$(MDB_DRUMS_REQUIRED_WINDOWS)" --min-recall-percent "$(MDB_DRUMS_MIN_RECALL_PERCENT)" --min-precision-percent "$(MDB_DRUMS_MIN_PRECISION_PERCENT)" --max-false-positive-windows-percent "$(MDB_DRUMS_MAX_FALSE_POSITIVE_WINDOWS_PERCENT)" $(MDB_DRUMS_SHARD_OUTS)

test-mdb-drums-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_egmd prepare-mdb-drums-samples scripts/run_with_duration.sh
	@shard="$*"; $(RUN_WITH_DURATION) analyzer_mdb_drums_samples_shard_$* env MUSIC_ANALYZER_EGMD_ROOT="$(MDB_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_EGMD_MAX_WINDOWS_PER_RECORDING=4 MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT="$(MDB_DRUMS_MIN_WINDOW_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_SHARD_COUNT="$(MDB_DRUMS_SHARDS)" MUSIC_ANALYZER_EGMD_SHARD_INDEX="$$shard" $(BUILD_DIR)/analyzer_egmd > "$(BUILD_DIR)/mdb_drums_samples_shard_$*.out" 2> "$(BUILD_DIR)/mdb_drums_samples_shard_$*.err"

analyze-mdb-drums-misses: $(BUILD_DIR)/analyzer_egmd prepare-mdb-drums-samples scripts/analyze_egmd_misses.py
	env MUSIC_ANALYZER_EGMD_ROOT="$(MDB_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(MDB_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(MDB_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_MISSES=1 MUSIC_ANALYZER_EGMD_VERBOSE_MISS_LIMIT=240 MUSIC_ANALYZER_EGMD_VERBOSE_FALSE_POSITIVES=1 MUSIC_ANALYZER_EGMD_VERBOSE_FALSE_POSITIVE_LIMIT=240 $(BUILD_DIR)/analyzer_egmd > "$(MDB_DRUMS_MISS_LOG).summary" 2> "$(MDB_DRUMS_MISS_LOG)"
	$(PYTHON) scripts/analyze_egmd_misses.py "$(MDB_DRUMS_MISS_LOG)"

.PHONY: analyze-mdb-drum-windows inspect-mdb-rim-coverage test-inspect-mdb-rim-coverage
analyze-mdb-drum-windows: $(BUILD_DIR)/analyzer_egmd prepare-mdb-drums-samples
	env MUSIC_ANALYZER_EGMD_ROOT="$(MDB_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(MDB_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(MDB_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOWS=1 MUSIC_ANALYZER_EGMD_VERBOSE_WINDOW_LIMIT=4000 $(BUILD_DIR)/analyzer_egmd > "$(MDB_DRUMS_WINDOW_LOG).summary" 2> "$(MDB_DRUMS_WINDOW_LOG)"
	@printf '%s\n' "MDB drum all-window log: $(MDB_DRUMS_WINDOW_LOG)"

inspect-mdb-rim-coverage: analyze-mdb-drum-windows scripts/inspect_mdb_rim_coverage.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_mdb_rim_coverage.py "$(MDB_DRUMS_WINDOW_LOG)" --output "$(MDB_RIM_COVERAGE_AUDIT)"
	cat "$(MDB_RIM_COVERAGE_AUDIT)"

test-inspect-mdb-rim-coverage: tests/test_inspect_mdb_rim_coverage.py scripts/inspect_mdb_rim_coverage.py scripts/evaluate_egmd_drum_recovery.py
	$(PYTHON) tests/test_inspect_mdb_rim_coverage.py

.PHONY: evaluate-mdb-drum-windows
evaluate-mdb-drum-windows: analyze-mdb-drum-windows scripts/evaluate_egmd_drum_recovery.py
	$(PYTHON) scripts/evaluate_egmd_drum_recovery.py "$(MDB_DRUMS_WINDOW_LOG)" $(DRUM_RECOVERY_ARGS)

analyze-mdb-drum-attributes: analyze-mdb-drums-misses scripts/summarize_egmd_drum_attributes.py
	$(PYTHON) scripts/summarize_egmd_drum_attributes.py "$(MDB_DRUMS_MISS_LOG)" $(DRUM_ATTRIBUTE_ARGS)

download-star-drums-samples: $(STAR_DRUMS_ARCHIVE)

$(STAR_DRUMS_ARCHIVE): FORCE | $(BUILD_DIR)
	mkdir -p "$(STAR_DRUMS_SOURCE_DIR)"
	@if [ -s "$(STAR_DRUMS_ARCHIVE)" ] && ! $(PYTHON) -m zipfile -t "$(STAR_DRUMS_ARCHIVE)" >/dev/null 2>&1; then mv -f "$(STAR_DRUMS_ARCHIVE)" "$(STAR_DRUMS_ARCHIVE).corrupt"; fi
	@if [ ! -s "$(STAR_DRUMS_ARCHIVE)" ]; then curl -fL -C - -o "$(STAR_DRUMS_ARCHIVE)" "$(STAR_DRUMS_URL)"; fi
	$(PYTHON) -m zipfile -t "$(STAR_DRUMS_ARCHIVE)" >/dev/null

prepare-star-drums-samples: scripts/prepare_star_drums_samples.py download-star-drums-samples | $(BUILD_DIR)
	STAR_DRUMS_ARCHIVE="$(STAR_DRUMS_ARCHIVE)" STAR_DRUMS_SAMPLE_DIR="$(STAR_DRUMS_SAMPLE_DIR)" STAR_DRUMS_AUDIO_FLAVOR="$(STAR_DRUMS_AUDIO_FLAVOR)" STAR_DRUMS_RECORDING_LIMIT="$(STAR_DRUMS_RECORDING_LIMIT)" STAR_DRUMS_MIN_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" FFMPEG="$(FFMPEG)" $(PYTHON) scripts/prepare_star_drums_samples.py --archive "$(STAR_DRUMS_ARCHIVE)" --output "$(STAR_DRUMS_SAMPLE_DIR)" --audio-flavor "$(STAR_DRUMS_AUDIO_FLAVOR)" --limit "$(STAR_DRUMS_RECORDING_LIMIT)" --min-recordings "$(STAR_DRUMS_MIN_RECORDINGS)" --ffmpeg "$(FFMPEG)"

test-star-drums-samples: test-star-drums-samples-parallel
