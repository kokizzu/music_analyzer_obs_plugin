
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

.PHONY: verify-star-drums-archive
verify-star-drums-archive: scripts/validate_zip_archive.py
	@test -s "$(STAR_DRUMS_ARCHIVE)" || { printf '%s\n' "missing STAR Drums archive: $(STAR_DRUMS_ARCHIVE)"; exit 2; }
	$(PYTHON) scripts/validate_zip_archive.py "$(STAR_DRUMS_ARCHIVE)"

download-star-drums-samples: $(STAR_DRUMS_ARCHIVE)

$(STAR_DRUMS_ARCHIVE): FORCE | $(BUILD_DIR)
	mkdir -p "$(STAR_DRUMS_SOURCE_DIR)"
	@if [ -s "$(STAR_DRUMS_ARCHIVE)" ] && ! $(PYTHON) -m zipfile -t "$(STAR_DRUMS_ARCHIVE)" >/dev/null 2>&1; then mv -f "$(STAR_DRUMS_ARCHIVE)" "$(STAR_DRUMS_ARCHIVE).corrupt"; fi
	@if [ ! -s "$(STAR_DRUMS_ARCHIVE)" ]; then curl -fL -C - -o "$(STAR_DRUMS_ARCHIVE)" "$(STAR_DRUMS_URL)"; fi
	$(PYTHON) -m zipfile -t "$(STAR_DRUMS_ARCHIVE)" >/dev/null

prepare-star-drums-samples: scripts/prepare_star_drums_samples.py download-star-drums-samples | $(BUILD_DIR)
	STAR_DRUMS_ARCHIVE="$(STAR_DRUMS_ARCHIVE)" STAR_DRUMS_SAMPLE_DIR="$(STAR_DRUMS_SAMPLE_DIR)" STAR_DRUMS_AUDIO_FLAVOR="$(STAR_DRUMS_AUDIO_FLAVOR)" STAR_DRUMS_RECORDING_LIMIT="$(STAR_DRUMS_RECORDING_LIMIT)" STAR_DRUMS_MIN_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" FFMPEG="$(FFMPEG)" $(PYTHON) scripts/prepare_star_drums_samples.py --archive "$(STAR_DRUMS_ARCHIVE)" --output "$(STAR_DRUMS_SAMPLE_DIR)" --audio-flavor "$(STAR_DRUMS_AUDIO_FLAVOR)" --limit "$(STAR_DRUMS_RECORDING_LIMIT)" --min-recordings "$(STAR_DRUMS_MIN_RECORDINGS)" --ffmpeg "$(FFMPEG)"

test-star-drums-samples: test-star-drums-samples-parallel


test-star-drums-samples-serial: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_star_drums_samples env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS="$(STAR_DRUMS_MIN_RECORDINGS)" MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS="$(STAR_DRUMS_REQUIRED_WINDOWS)" MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT="$(STAR_DRUMS_MIN_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT="$(STAR_DRUMS_MIN_WINDOW_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT="$(STAR_DRUMS_MIN_PRECISION_PERCENT)" MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT="$(STAR_DRUMS_MAX_FALSE_POSITIVE_WINDOWS_PERCENT)" $(BUILD_DIR)/analyzer_egmd

test-star-drums-samples-parallel: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/check_egmd_shards.py scripts/run_with_lock.sh scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) analyzer_star_drums_samples_parallel $(SHELL) scripts/run_with_lock.sh "$(STAR_DRUMS_LOCK_DIR)" -- "$(MAKE)" test-star-drums-samples-parallel-unlocked

test-star-drums-samples-parallel-unlocked: $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/check_egmd_shards.py scripts/run_with_duration.sh
	+$(MAKE) $(STAR_DRUMS_TEST_MAKE_JOBS) $(STAR_DRUMS_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_star_drums_shards $(PYTHON) scripts/check_egmd_shards.py --min-recordings "$(STAR_DRUMS_MIN_RECORDINGS)" --min-windows "$(STAR_DRUMS_REQUIRED_WINDOWS)" --min-recall-percent "$(STAR_DRUMS_MIN_RECALL_PERCENT)" --min-precision-percent "$(STAR_DRUMS_MIN_PRECISION_PERCENT)" --max-false-positive-windows-percent "$(STAR_DRUMS_MAX_FALSE_POSITIVE_WINDOWS_PERCENT)" $(STAR_DRUMS_SHARD_OUTS)

test-star-drums-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_egmd prepare-star-drums-samples scripts/run_with_duration.sh
	@shard="$*"; $(RUN_WITH_DURATION) analyzer_star_drums_samples_shard_$* env MUSIC_ANALYZER_EGMD_ROOT="$(STAR_DRUMS_SAMPLE_DIR)" MUSIC_ANALYZER_EGMD_REQUIRED=1 MUSIC_ANALYZER_EGMD_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_EGMD_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_EGMD_MAX_WINDOWS_PER_RECORDING=4 MUSIC_ANALYZER_EGMD_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_EGMD_MIN_WINDOW_RECALL_PERCENT="$(STAR_DRUMS_MIN_WINDOW_RECALL_PERCENT)" MUSIC_ANALYZER_EGMD_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_EGMD_MAX_FALSE_POSITIVE_WINDOWS_PERCENT=100 MUSIC_ANALYZER_EGMD_SHARD_COUNT="$(STAR_DRUMS_SHARDS)" MUSIC_ANALYZER_EGMD_SHARD_INDEX="$$shard" $(BUILD_DIR)/analyzer_egmd > "$(BUILD_DIR)/star_drums_samples_shard_$*.out" 2> "$(BUILD_DIR)/star_drums_samples_shard_$*.err"
