

$(BUILD_DIR)/vocadito_attributes.shard-%.tsv: FORCE $(BUILD_DIR)/analyzer_real_note_samples $(VOCADITO_SAMPLE_DIR)/manifest.tsv scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_vocadito_attributes_shard_$* env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(VOCADITO_MIN_VOCALS)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(VOCADITO_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=120 MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(REAL_NOTE_SAMPLE_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX="$*" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/vocadito_attributes.shard-$*.out" 2> "$(BUILD_DIR)/vocadito_attributes.shard-$*.err"

$(VOCADITO_DETECTED_ATTRIBUTE_ROWS): $(VOCADITO_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(VOCADITO_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug > "$@"

$(VOCADITO_MISS_ATTRIBUTE_ROWS): $(VOCADITO_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(VOCADITO_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug --status miss > "$@"

analyze-vocadito-attributes: $(VOCADITO_DETECTED_ATTRIBUTE_ROWS) $(VOCADITO_MISS_ATTRIBUTE_ROWS)
	@printf '%s\n' "Vocadito attribute rows:"
	@printf '%s\n' "  $(VOCADITO_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(VOCADITO_MISS_ATTRIBUTE_ROWS)"

test-vocadito-samples-full-mix:
	+$(MAKE) test-vocadito-samples-full-mix-parallel

test-vocadito-samples-full-mix-parallel: $(BUILD_DIR)/analyzer_real_note_samples prepare-vocadito-samples scripts/run_with_duration.sh scripts/run_with_lock.sh scripts/check_real_note_full_mix_shards.py
	+$(RUN_WITH_DURATION) analyzer_vocadito_samples_full_mix_parallel $(SHELL) scripts/run_with_lock.sh "$(VOCADITO_FULL_MIX_LOCK_DIR)" -- "$(MAKE)" test-vocadito-samples-full-mix-parallel-unlocked

test-vocadito-samples-full-mix-parallel-unlocked: $(BUILD_DIR)/analyzer_real_note_samples prepare-vocadito-samples scripts/run_with_duration.sh scripts/check_real_note_full_mix_shards.py
	+$(MAKE) $(VOCADITO_FULL_MIX_TEST_MAKE_JOBS) $(VOCADITO_FULL_MIX_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_vocadito_full_mix_shards $(PYTHON) scripts/check_real_note_full_mix_shards.py --min-any-hit-percent "$(VOCADITO_FULL_MIX_MIN_ANY_HIT_PERCENT)" --min-expected-row-percent "$(VOCADITO_FULL_MIX_MIN_EXPECTED_ROW_PERCENT)" --min-first-row-percent "$(VOCADITO_FULL_MIX_MIN_FIRST_ROW_PERCENT)" --min-visual-row-percent "$(VOCADITO_FULL_MIX_MIN_VISUAL_ROW_PERCENT)" --bass-min-expected-row-percent 0 --guitar-min-expected-row-percent 0 --piano-min-expected-row-percent 0 --vocals-min-expected-row-percent "$(VOCADITO_FULL_MIX_MIN_VOCALS_EXPECTED_ROW_PERCENT)" --other-min-expected-row-percent 0 --bass-min-first-row-percent 0 --guitar-min-first-row-percent 0 --piano-min-first-row-percent 0 --vocals-min-first-row-percent "$(VOCADITO_FULL_MIX_MIN_VOCALS_FIRST_ROW_PERCENT)" --other-min-first-row-percent 0 --bass-min-visual-row-percent 0 --guitar-min-visual-row-percent 0 --piano-min-visual-row-percent 0 --vocals-min-visual-row-percent "$(VOCADITO_FULL_MIX_MIN_VOCALS_VISUAL_ROW_PERCENT)" --other-min-visual-row-percent 0 --max-drum-active-percent "$(VOCADITO_FULL_MIX_MAX_DRUM_ACTIVE_PERCENT)" $(VOCADITO_FULL_MIX_SHARD_OUTS)

test-vocadito-samples-full-mix-shard-%: FORCE $(BUILD_DIR)/analyzer_real_note_samples prepare-vocadito-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_vocadito_samples_full_mix_shard_$* env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(VOCADITO_FULL_MIX_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX="$*" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(VOCADITO_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(VOCADITO_MIN_VOCALS)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=20 $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/vocadito_full_mix_shard_$*.out" 2> "$(BUILD_DIR)/vocadito_full_mix_shard_$*.err"

.PHONY: vocalset-download-samples-unlocked

download-vocalset-samples: scripts/run_with_lock.sh
	+$(SHELL) scripts/run_with_lock.sh "$(VOCALSET_DOWNLOAD_LOCK_DIR)" -- "$(MAKE)" vocalset-download-samples-unlocked

.PHONY: download-dagstuhl-choirset validate-dagstuhl-choirset-archive extract-dagstuhl-choirset prepare-dagstuhl-choirset inspect-dagstuhl-choirset measure-dagstuhl-choirset export-dagstuhl-choirset-pattern-rows inspect-dagstuhl-cross-corpus-ownership find-dagstuhl-shared-vocal-ownership-patterns find-dagstuhl-choirset-ownership-patterns inspect-dagstuhl-vocal-evidence test-dagstuhl-choirset-20 inspect-dagstuhl-choirset-archive test-dagstuhl-choirset-archive test-extract-dagstuhl-choirset test-prepare-dagstuhl-choirset test-summarize-dagstuhl-choirset test-export-dagstuhl-choirset-pattern-rows test-inspect-vocal-ownership-cross-corpus test-inspect-dagstuhl-vocal-evidence download-choral-singing-dataset download-choral-singing-dataset-unlocked validate-choral-singing-dataset-archive extract-choral-singing-dataset prepare-choral-singing-dataset inspect-choral-singing-dataset measure-choral-singing-dataset summarize-choral-singing-dataset export-choral-singing-dataset-pattern-rows inspect-choral-singing-dataset-cross-corpus-ownership find-choral-singing-dataset-shared-vocal-ownership-patterns inspect-choral-singing-dataset-archive test-validate-choral-singing-dataset test-extract-choral-singing-dataset test-prepare-choral-singing-dataset test-inspect-choral-singing-dataset-archive download-esmuc-choir-dataset download-esmuc-choir-dataset-unlocked validate-esmuc-choir-dataset-archive extract-esmuc-choir-dataset clean-esmuc-choir-dataset-staging prepare-esmuc-choir-dataset inspect-esmuc-choir-dataset measure-esmuc-choir-dataset summarize-esmuc-choir-dataset export-esmuc-choir-dataset-pattern-rows inspect-esmuc-choir-dataset-cross-corpus-ownership find-esmuc-choir-dataset-shared-vocal-ownership-patterns inspect-esmuc-choir-dataset-archive test-validate-esmuc-choir-dataset test-extract-esmuc-choir-dataset test-prepare-esmuc-choir-dataset test-inspect-esmuc-choir-dataset-archive download-mir1k-dataset download-mir1k-dataset-unlocked validate-mir1k-dataset-archive extract-mir1k-dataset clean-mir1k-dataset-staging prepare-mir1k-vocal-mix-samples measure-mir1k-vocal-mix inspect-mir1k-vocal-mix-measurement inspect-mir1k-dataset-archive inspect-mir1k-dataset-download test-validate-mir1k-dataset test-extract-mir1k-dataset test-prepare-mir1k-vocal-mix-samples test-inspect-mir1k-dataset-archive test-inspect-mir1k-download

download-dagstuhl-choirset: configure-instrument-sample-store $(DAGSTUHL_CHOIRSET_ARCHIVE) validate-dagstuhl-choirset-archive

download-choral-singing-dataset: scripts/run_with_lock.sh
	+$(SHELL) scripts/run_with_lock.sh "$(CHORAL_SINGING_DATASET_DOWNLOAD_LOCK_DIR)" -- "$(MAKE)" download-choral-singing-dataset-unlocked

download-choral-singing-dataset-unlocked: configure-instrument-sample-store $(CHORAL_SINGING_DATASET_ARCHIVE) validate-choral-singing-dataset-archive

download-esmuc-choir-dataset: scripts/run_with_lock.sh
	+$(SHELL) scripts/run_with_lock.sh "$(ESMUC_CHOIR_DATASET_DOWNLOAD_LOCK_DIR)" -- "$(MAKE)" download-esmuc-choir-dataset-unlocked

download-esmuc-choir-dataset-unlocked: configure-instrument-sample-store $(ESMUC_CHOIR_DATASET_ARCHIVE) validate-esmuc-choir-dataset-archive

download-mir1k-dataset: scripts/run_with_lock.sh
	+$(SHELL) scripts/run_with_lock.sh "$(MIR1K_DATASET_DOWNLOAD_LOCK_DIR)" -- "$(MAKE)" download-mir1k-dataset-unlocked

download-mir1k-dataset-unlocked: configure-instrument-sample-store $(MIR1K_DATASET_ARCHIVE) validate-mir1k-dataset-archive
