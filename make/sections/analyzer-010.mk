
report-analyzer-patterns-from-rows-full:
	+$(MAKE) report-analyzer-patterns-from-rows REPORT_FULL_DRUM_SKIP=0 MEASURE_DRUM_ACTIVE_EXTRA_PROTECTED_ROWS="$(MEASURE_DRUM_ACTIVE_FULL_EXTRA_PROTECTED_ROWS)"
	+$(RUN_WITH_DURATION) analyzer_pattern_full_report_sections $(MAKE) $(MEASURE_ANALYZER_MAKE_JOBS) $(MEASURE_ANALYZER_PATTERN_FULL_SECTION_OUTPUTS)
	@cat $(MEASURE_ANALYZER_PATTERN_FULL_SECTION_OUTPUTS)

measure-analyzer-patterns: measure-analyzer-attribute-rows
	+$(MAKE) report-analyzer-patterns-from-rows

measure-analyzer-patterns-cached: require-cached-analyzer-attribute-rows
	+$(MAKE) report-analyzer-patterns-from-cached-rows

measure-analyzer-patterns-full: measure-analyzer-attribute-rows analyze-drum-full-gate-matrix-parallel analyze-drum-full-merged-expected-attribute-rows analyze-drum-tom-bleed-caps-cached
	+$(MAKE) report-analyzer-patterns-from-rows-full

measure-analyzer-pattern-report: | $(BUILD_DIR)
	+$(MAKE) -s measure-analyzer-patterns | tee "$(MEASURE_ANALYZER_REPORT)"
	@printf '%s\n' "measurement report: $(MEASURE_ANALYZER_REPORT)"

download-real-note-samples: FORCE | $(BUILD_DIR)
	mkdir -p "$(REAL_SAMPLE_SOURCE_DIR)"
	@if [ -s "$(NSYNTH_SAMPLE_ARCHIVE)" ] && ! $(TAR) -tzf "$(NSYNTH_SAMPLE_ARCHIVE)" >/dev/null 2>&1; then mv -f "$(NSYNTH_SAMPLE_ARCHIVE)" "$(NSYNTH_SAMPLE_ARCHIVE).corrupt"; fi
	@if [ ! -s "$(NSYNTH_SAMPLE_ARCHIVE)" ]; then curl -fL -C - -o "$(NSYNTH_SAMPLE_ARCHIVE)" "$(NSYNTH_SAMPLE_URL)"; fi
	@$(TAR) -tzf "$(NSYNTH_SAMPLE_ARCHIVE)" >/dev/null

$(NSYNTH_SAMPLE_ARCHIVE): | $(BUILD_DIR)
	mkdir -p "$(REAL_SAMPLE_SOURCE_DIR)"
	@if [ ! -s "$(NSYNTH_SAMPLE_ARCHIVE)" ]; then curl -fL -C - -o "$(NSYNTH_SAMPLE_ARCHIVE)" "$(NSYNTH_SAMPLE_URL)"; fi
	@$(TAR) -tzf "$(NSYNTH_SAMPLE_ARCHIVE)" >/dev/null

$(NSYNTH_SAMPLE_ROOT)/examples.json: $(NSYNTH_SAMPLE_ARCHIVE) | $(BUILD_DIR)
	mkdir -p "$(REAL_SAMPLE_SOURCE_DIR)"
	@if ! $(TAR) -tzf "$(NSYNTH_SAMPLE_ARCHIVE)" >/dev/null 2>&1; then mv -f "$(NSYNTH_SAMPLE_ARCHIVE)" "$(NSYNTH_SAMPLE_ARCHIVE).corrupt"; curl -fL -o "$(NSYNTH_SAMPLE_ARCHIVE)" "$(NSYNTH_SAMPLE_URL)"; fi
	$(TAR) -xzf "$(NSYNTH_SAMPLE_ARCHIVE)" -C "$(REAL_SAMPLE_SOURCE_DIR)"
	touch "$@"

prepare-real-note-samples: scripts/prepare_nsynth_samples.py $(NSYNTH_SAMPLE_ROOT)/examples.json | $(BUILD_DIR)
	NSYNTH_SAMPLE_ROOT="$(NSYNTH_SAMPLE_ROOT)" REAL_NOTE_SAMPLE_DIR="$(REAL_NOTE_SAMPLE_DIR)" REAL_NOTE_SAMPLE_LIMIT="$(REAL_NOTE_SAMPLE_LIMIT)" $(PYTHON) scripts/prepare_nsynth_samples.py --nsynth-root "$(NSYNTH_SAMPLE_ROOT)" --output "$(REAL_NOTE_SAMPLE_DIR)" --limit "$(REAL_NOTE_SAMPLE_LIMIT)"

test-real-note-sample-shards: $(BUILD_DIR)/analyzer_real_note_samples scripts/run_with_duration.sh scripts/run_with_lock.sh scripts/check_real_note_sample_shards.py
	+$(RUN_WITH_DURATION) analyzer_real_note_samples_$(REAL_NOTE_SAMPLE_TAG)_locked $(SHELL) scripts/run_with_lock.sh "$(REAL_NOTE_SAMPLE_LOCK_DIR)" -- $(RUN_REAL_NOTE_SAMPLE_SHARDS_UNLOCKED)

test-real-note-sample-shards-unlocked: $(BUILD_DIR)/analyzer_real_note_samples scripts/run_with_duration.sh scripts/check_real_note_sample_shards.py
	+$(RUN_WITH_DURATION) analyzer_real_note_samples_$(REAL_NOTE_SAMPLE_TAG)_parallel $(MAKE) $(REAL_NOTE_SAMPLE_TEST_MAKE_JOBS) $(REAL_NOTE_SAMPLE_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_real_note_samples_$(REAL_NOTE_SAMPLE_TAG)_shards $(PYTHON) scripts/check_real_note_sample_shards.py --min-bass "$(REAL_NOTE_SAMPLE_MIN_BASS)" --min-guitar "$(REAL_NOTE_SAMPLE_MIN_GUITAR)" --min-piano "$(REAL_NOTE_SAMPLE_MIN_PIANO)" --min-vocals "$(REAL_NOTE_SAMPLE_MIN_VOCALS)" --min-other "$(REAL_NOTE_SAMPLE_MIN_OTHER)" $(REAL_NOTE_SAMPLE_HIT_PERCENT_ARGS) --max-failures "$(REAL_NOTE_SAMPLE_MAX_FAILURES)" $(REAL_NOTE_SAMPLE_SHARD_OUTS)

test-real-note-sample-shard-%: FORCE $(BUILD_DIR)/analyzer_real_note_samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_real_note_samples_$(REAL_NOTE_SAMPLE_TAG)_shard_$* env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(REAL_NOTE_SAMPLE_REQUIRED_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(REAL_NOTE_SAMPLE_ROOT)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES="$(REAL_NOTE_SAMPLE_SHARD_MAX_FAILURES)" MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES="$(REAL_NOTE_SAMPLE_MAX_FAILURE_LINES)" MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(REAL_NOTE_SAMPLE_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX="$*" $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/real_note_$(REAL_NOTE_SAMPLE_TAG)_shard_$*.out" 2> "$(BUILD_DIR)/real_note_$(REAL_NOTE_SAMPLE_TAG)_shard_$*.err"

test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_TAG := nsynth
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_ROOT := $(REAL_NOTE_SAMPLE_DIR)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_BASS := $(REAL_NOTE_MIN_BASS)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_GUITAR := $(REAL_NOTE_MIN_GUITAR)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_PIANO := $(REAL_NOTE_MIN_PIANO)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_VOCALS := $(REAL_NOTE_MIN_VOCALS)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_OTHER := $(REAL_NOTE_MIN_OTHER)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_BASS_HIT_PERCENT := $(REAL_NOTE_MIN_BASS_HIT_PERCENT)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_GUITAR_HIT_PERCENT := $(REAL_NOTE_MIN_GUITAR_HIT_PERCENT)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_PIANO_HIT_PERCENT := $(REAL_NOTE_MIN_PIANO_HIT_PERCENT)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_VOCALS_HIT_PERCENT := $(REAL_NOTE_MIN_VOCALS_HIT_PERCENT)
test-real-note-samples test-real-note-samples-parallel: REAL_NOTE_SAMPLE_MIN_OTHER_HIT_PERCENT := $(REAL_NOTE_MIN_OTHER_HIT_PERCENT)
test-real-note-samples: test-real-note-samples-parallel

test-real-note-samples-parallel: $(BUILD_DIR)/analyzer_real_note_samples prepare-real-note-samples scripts/run_with_duration.sh scripts/check_real_note_sample_shards.py
	+$(RUN_REAL_NOTE_SAMPLE_SHARDS)

test-real-note-samples-full-mix: test-real-note-samples-full-mix-parallel

test-real-note-samples-full-mix-serial: $(BUILD_DIR)/analyzer_real_note_samples prepare-real-note-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_real_note_samples_full_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(REAL_NOTE_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS="$(REAL_NOTE_MIN_BASS)" MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR="$(REAL_NOTE_MIN_GUITAR)" MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO="$(REAL_NOTE_MIN_PIANO)" MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS="$(REAL_NOTE_MIN_VOCALS)" MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER="$(REAL_NOTE_MIN_OTHER)" $(REAL_NOTE_FULL_MIX_GATE_ENV) $(BUILD_DIR)/analyzer_real_note_samples

test-real-note-samples-full-mix-parallel: $(BUILD_DIR)/analyzer_real_note_samples scripts/run_with_duration.sh scripts/run_with_lock.sh scripts/check_real_note_full_mix_shards.py
	+@if [ ! -f "$(REAL_NOTE_SAMPLE_DIR)/manifest.tsv" ] || [ "scripts/prepare_nsynth_samples.py" -nt "$(REAL_NOTE_SAMPLE_DIR)/manifest.tsv" ]; then $(MAKE) prepare-real-note-samples; fi
	+$(RUN_WITH_DURATION) analyzer_real_note_samples_full_mix_parallel $(SHELL) scripts/run_with_lock.sh "$(REAL_NOTE_FULL_MIX_LOCK_DIR)" -- "$(MAKE)" REAL_NOTE_FULL_MIX_SHARD_OUTPUT_PREFIX="$(REAL_NOTE_FULL_MIX_SHARD_OUTPUT_PREFIX)" test-real-note-samples-full-mix-parallel-unlocked


test-real-note-samples-full-mix-parallel-unlocked: $(BUILD_DIR)/analyzer_real_note_samples scripts/run_with_duration.sh scripts/check_real_note_full_mix_shards.py
	+$(MAKE) $(REAL_NOTE_FULL_MIX_TEST_MAKE_JOBS) REAL_NOTE_FULL_MIX_SHARD_OUTPUT_PREFIX="$(REAL_NOTE_FULL_MIX_SHARD_OUTPUT_PREFIX)" $(REAL_NOTE_FULL_MIX_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_real_note_full_mix_shards $(PYTHON) scripts/check_real_note_full_mix_shards.py --min-any-hit-percent "$(REAL_NOTE_FULL_MIX_MIN_ANY_HIT_PERCENT)" --min-expected-row-percent "$(REAL_NOTE_FULL_MIX_MIN_EXPECTED_ROW_PERCENT)" --min-first-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_FIRST_ROW_PERCENT)" --min-visual-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_VISUAL_ROW_PERCENT)" --bass-min-expected-row-percent "$(REAL_NOTE_FULL_MIX_MIN_BASS_EXPECTED_ROW_PERCENT)" --guitar-min-expected-row-percent "$(REAL_NOTE_FULL_MIX_MIN_GUITAR_EXPECTED_ROW_PERCENT)" --piano-min-expected-row-percent "$(REAL_NOTE_FULL_MIX_MIN_PIANO_EXPECTED_ROW_PERCENT)" --vocals-min-expected-row-percent "$(REAL_NOTE_FULL_MIX_MIN_VOCALS_EXPECTED_ROW_PERCENT)" --other-min-expected-row-percent "$(REAL_NOTE_FULL_MIX_MIN_OTHER_EXPECTED_ROW_PERCENT)" --bass-min-first-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_BASS_FIRST_ROW_PERCENT)" --guitar-min-first-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_GUITAR_FIRST_ROW_PERCENT)" --piano-min-first-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_PIANO_FIRST_ROW_PERCENT)" --vocals-min-first-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_VOCALS_FIRST_ROW_PERCENT)" --other-min-first-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_OTHER_FIRST_ROW_PERCENT)" --bass-min-visual-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_BASS_VISUAL_ROW_PERCENT)" --guitar-min-visual-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_GUITAR_VISUAL_ROW_PERCENT)" --piano-min-visual-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_PIANO_VISUAL_ROW_PERCENT)" --vocals-min-visual-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_VOCALS_VISUAL_ROW_PERCENT)" --other-min-visual-row-percent "$(REAL_NOTE_FULL_MIX_AGG_MIN_OTHER_VISUAL_ROW_PERCENT)" --max-drum-active-percent "$(REAL_NOTE_FULL_MIX_MAX_DRUM_ACTIVE_PERCENT)" $(REAL_NOTE_FULL_MIX_SOURCE_ROUTE_LIMIT_ARGS) $(REAL_NOTE_FULL_MIX_SHARD_OUTS)
