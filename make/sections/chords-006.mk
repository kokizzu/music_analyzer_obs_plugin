
capture-analyzer-cases: $(BUILD_DIR)/analyzer_cases scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_cases_capture $(BUILD_DIR)/analyzer_cases > "$(BUILD_DIR)/analyzer_cases_capture.out" 2>&1

# Measure the prepared MAPS chord fixture without archive checks, preparation,
# or downloading.  The regular test target remains the policy gate.
measure-maps-piano-cached: $(BUILD_DIR)/analyzer_maestro scripts/check_maestro_shards.py scripts/run_with_duration.sh
	@test -s "$(MAPS_PIANO_SAMPLE_DIR)/maestro-v3.0.0.csv" && test -d "$(MAPS_PIANO_SAMPLE_DIR)/maps" || { printf '%s\n' "missing prepared MAPS piano CSV or audio under $(MAPS_PIANO_SAMPLE_DIR); run make prepare-maps-piano-samples first"; exit 2; }
	+$(RUN_WITH_DURATION) analyzer_maps_piano_cached $(MAKE) $(MAPS_PIANO_TEST_MAKE_JOBS) $(addprefix measure-maps-piano-cached-shard-,$(MAPS_PIANO_SHARD_INDEXES))
	$(RUN_WITH_DURATION) check_maps_piano_cached $(PYTHON) scripts/check_maestro_shards.py --min-recordings "$(MAPS_PIANO_MIN_RECORDINGS)" --min-windows "$(MAPS_PIANO_REQUIRED_WINDOWS)" --min-recall-percent 0 --min-precision-percent 0 --min-keyboard-recall-percent 0 --max-contamination-percent 100 --max-false-non-keyboard-percent 100 --min-chord-recall-percent 0 --min-chord-precision-percent 0 --min-chord-checks 100000 $(MAPS_PIANO_SHARD_OUTS)

measure-maps-piano-cached-shard-%: FORCE $(BUILD_DIR)/analyzer_maestro scripts/run_with_duration.sh
	@shard="$*"; $(RUN_WITH_DURATION) analyzer_maps_piano_cached_shard_$* env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING="$(MAPS_PIANO_MAX_WINDOWS_PER_RECORDING)" MUSIC_ANALYZER_MAESTRO_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_KEYBOARD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MAX_FALSE_NON_KEYBOARD_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_CHECKS=100000 MUSIC_ANALYZER_MAESTRO_SHARD_COUNT="$(MAPS_PIANO_SHARDS)" MUSIC_ANALYZER_MAESTRO_SHARD_INDEX="$$shard" $(BUILD_DIR)/analyzer_maestro > "$(BUILD_DIR)/maps_piano_samples_shard_$*.out" 2> "$(BUILD_DIR)/maps_piano_samples_shard_$*.err"

$(MAPS_PIANO_ATTRIBUTE_TSV): $(MAPS_PIANO_ATTRIBUTE_PARTS) scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	$(SHELL) scripts/run_with_lock.sh "$(BUILD_DIR)/maps_piano_attributes.lock" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$@" "$(MAKE)" "$(MAPS_PIANO_TEST_MAKE_JOBS)" $(MAPS_PIANO_ATTRIBUTE_PARTS)

$(BUILD_DIR)/maps_piano_attributes.shard-%.tsv: $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-samples | $(BUILD_DIR)
	env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING="$(MAPS_PIANO_MAX_WINDOWS_PER_RECORDING)" MUSIC_ANALYZER_MAESTRO_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_KEYBOARD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MAX_FALSE_NON_KEYBOARD_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_CHECKS=100000 MUSIC_ANALYZER_MAESTRO_SHARD_COUNT="$(MAPS_PIANO_SHARDS)" MUSIC_ANALYZER_MAESTRO_SHARD_INDEX="$*" MUSIC_ANALYZER_MAESTRO_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_maestro > "$(BUILD_DIR)/maps_piano_attributes.shard-$*.out"

analyze-maps-piano-attributes: $(MAPS_PIANO_ATTRIBUTE_TSV)
	$(PYTHON) scripts/analyze_maps_piano_attributes.py "$(MAPS_PIANO_ATTRIBUTE_TSV)"

# Inspect already generated MAPS traits without entering the preparation graph.
analyze-maps-piano-attributes-cached: scripts/analyze_maps_piano_attributes.py
	@test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)" || { printf '%s\n' "missing cached $(MAPS_PIANO_ATTRIBUTE_TSV)"; exit 2; }
	$(PYTHON) scripts/analyze_maps_piano_attributes.py "$(MAPS_PIANO_ATTRIBUTE_TSV)"

summarize-maps-piano-attributes: scripts/analyze_maps_piano_attributes.py
	$(PYTHON) scripts/analyze_maps_piano_attributes.py "$(MAPS_PIANO_ATTRIBUTE_TSV)"

summarize-maps-piano-note-attributes: scripts/analyze_maps_piano_attributes.py
	$(PYTHON) scripts/analyze_maps_piano_attributes.py "$(MAPS_PIANO_NOTE_ATTRIBUTE_TSV)"

.PHONY: inspect-maps-piano-low-miss-rows
inspect-maps-piano-low-miss-rows: scripts/inspect_maps_piano_low_miss_rows.py
	$(PYTHON) scripts/inspect_maps_piano_low_miss_rows.py "$(MAPS_PIANO_NOTE_ATTRIBUTE_TSV)"

prepare-maps-piano-note-samples: scripts/prepare_maps_piano_samples.py download-maps-piano-samples | $(BUILD_DIR)
	MAPS_PIANO_ARCHIVE="$(MAPS_PIANO_ARCHIVE)" MAPS_PIANO_SAMPLE_DIR="$(MAPS_PIANO_NOTE_SAMPLE_DIR)" MAPS_PIANO_RECORDING_LIMIT="$(MAPS_PIANO_NOTE_RECORDING_LIMIT)" MAPS_PIANO_MIN_RECORDINGS="$(MAPS_PIANO_NOTE_MIN_RECORDINGS)" MAPS_PIANO_KINDS="ISOL" $(PYTHON) scripts/prepare_maps_piano_samples.py --archive "$(MAPS_PIANO_ARCHIVE)" --output "$(MAPS_PIANO_NOTE_SAMPLE_DIR)" --limit "$(MAPS_PIANO_NOTE_RECORDING_LIMIT)" --min-recordings "$(MAPS_PIANO_NOTE_MIN_RECORDINGS)" --kinds "ISOL"

test-maps-piano-note-samples: test-maps-piano-note-samples-parallel

test-maps-piano-note-samples-serial: $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-note-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_maps_piano_note_samples env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_NOTE_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS="$(MAPS_PIANO_NOTE_MIN_RECORDINGS)" MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS="$(MAPS_PIANO_NOTE_REQUIRED_WINDOWS)" MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING="$(MAPS_PIANO_NOTE_MAX_WINDOWS_PER_RECORDING)" MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_RECALL_PERCENT="$(MAPS_PIANO_NOTE_MIN_RECALL_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_PRECISION_PERCENT="$(MAPS_PIANO_NOTE_MIN_PRECISION_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_KEYBOARD_RECALL_PERCENT="$(MAPS_PIANO_NOTE_MIN_KEYBOARD_RECALL_PERCENT)" MUSIC_ANALYZER_MAESTRO_MAX_CONTAMINATION_PERCENT="$(MAPS_PIANO_NOTE_MAX_CONTAMINATION_PERCENT)" MUSIC_ANALYZER_MAESTRO_MAX_FALSE_NON_KEYBOARD_PERCENT="$(MAPS_PIANO_NOTE_MAX_FALSE_NON_KEYBOARD_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_CHORD_CHECKS=100000 $(BUILD_DIR)/analyzer_maestro

test-maps-piano-note-samples-parallel: $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-note-samples scripts/check_maestro_shards.py scripts/run_with_lock.sh scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) analyzer_maps_piano_note_samples_parallel $(SHELL) scripts/run_with_lock.sh "$(MAPS_PIANO_NOTE_LOCK_DIR)" -- "$(MAKE)" test-maps-piano-note-samples-parallel-unlocked

test-maps-piano-note-samples-parallel-unlocked: $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-note-samples scripts/check_maestro_shards.py scripts/run_with_duration.sh
	+$(MAKE) $(MAPS_PIANO_NOTE_TEST_MAKE_JOBS) $(MAPS_PIANO_NOTE_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_maps_piano_note_shards $(PYTHON) scripts/check_maestro_shards.py --min-recordings "$(MAPS_PIANO_NOTE_MIN_RECORDINGS)" --min-windows "$(MAPS_PIANO_NOTE_REQUIRED_WINDOWS)" --min-recall-percent "$(MAPS_PIANO_NOTE_MIN_RECALL_PERCENT)" --min-precision-percent "$(MAPS_PIANO_NOTE_MIN_PRECISION_PERCENT)" --min-keyboard-recall-percent "$(MAPS_PIANO_NOTE_MIN_KEYBOARD_RECALL_PERCENT)" --max-contamination-percent "$(MAPS_PIANO_NOTE_MAX_CONTAMINATION_PERCENT)" --max-false-non-keyboard-percent "$(MAPS_PIANO_NOTE_MAX_FALSE_NON_KEYBOARD_PERCENT)" --min-chord-recall-percent 0 --min-chord-precision-percent 0 --min-chord-checks 100000 $(MAPS_PIANO_NOTE_SHARD_OUTS)

test-maps-piano-note-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-note-samples scripts/run_with_duration.sh
	@shard="$*"; $(RUN_WITH_DURATION) analyzer_maps_piano_note_samples_shard_$* env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_NOTE_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING="$(MAPS_PIANO_NOTE_MAX_WINDOWS_PER_RECORDING)" MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_KEYBOARD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MAX_FALSE_NON_KEYBOARD_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_CHECKS=100000 MUSIC_ANALYZER_MAESTRO_SHARD_COUNT="$(MAPS_PIANO_NOTE_SHARDS)" MUSIC_ANALYZER_MAESTRO_SHARD_INDEX="$$shard" $(BUILD_DIR)/analyzer_maestro > "$(BUILD_DIR)/maps_piano_note_samples_shard_$*.out" 2> "$(BUILD_DIR)/maps_piano_note_samples_shard_$*.err"
