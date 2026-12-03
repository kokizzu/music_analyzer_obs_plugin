
summarize-kraisler: $(KRAISLER_ATTRIBUTE_OUTPUT) prepare-kraisler scripts/summarize_kraisler_measurement.py
	$(PYTHON) scripts/summarize_kraisler_measurement.py --attributes "$(KRAISLER_ATTRIBUTE_OUTPUT)" --manifest "$(KRAISLER_PREPARED_DIR)/manifest.json" --output "$(KRAISLER_MEASUREMENT_OUTPUT)"

.PHONY: download-irmas validate-irmas extract-irmas inspect-irmas prepare-irmas measure-irmas test-irmas-scripts
download-irmas: $(IRMAS_ARCHIVES)

validate-irmas: $(IRMAS_ARCHIVES)

define IRMAS_ARCHIVE_RULE
$(1): FORCE scripts/validate_irmas_archive.py | $(BUILD_DIR)
	mkdir -p "$(IRMAS_SOURCE_DIR)"
	if [ -s "$$@" ] && ! $(PYTHON) scripts/validate_irmas_archive.py --archive "$$@" --md5 "$(2)" >/dev/null 2>&1; then mv -f "$$@" "$$@.corrupt"; fi
	if [ ! -s "$$@" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" -c -x 4 -s 4 -k 1M --file-allocation=none --allow-overwrite=true --auto-file-renaming=false --dir "$(IRMAS_SOURCE_DIR)" --out "$(notdir $(1)).part" "$(3)"; else curl -fL -C - -o "$$@.part" "$(3)"; fi; fi
	if [ -s "$$@.part" ]; then $(PYTHON) scripts/validate_irmas_archive.py --archive "$$@.part" --md5 "$(2)"; mv -f "$$@.part" "$$@"; fi
	$(PYTHON) scripts/validate_irmas_archive.py --archive "$$@" --md5 "$(2)"
endef
$(eval $(call IRMAS_ARCHIVE_RULE,$(IRMAS_TEST_PART1_ARCHIVE),$(IRMAS_TEST_PART1_MD5),$(IRMAS_TEST_PART1_URL)))
$(eval $(call IRMAS_ARCHIVE_RULE,$(IRMAS_TEST_PART2_ARCHIVE),$(IRMAS_TEST_PART2_MD5),$(IRMAS_TEST_PART2_URL)))
$(eval $(call IRMAS_ARCHIVE_RULE,$(IRMAS_TEST_PART3_ARCHIVE),$(IRMAS_TEST_PART3_MD5),$(IRMAS_TEST_PART3_URL)))

extract-irmas: download-irmas scripts/extract_irmas.py
	$(PYTHON) scripts/extract_irmas.py $(foreach archive,$(IRMAS_ARCHIVES),--archive "$(archive)") --output "$(IRMAS_EXTRACT_DIR)"

inspect-irmas: extract-irmas scripts/inspect_irmas.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_irmas.py --root "$(IRMAS_EXTRACT_DIR)" > "$(IRMAS_INVENTORY_OUTPUT)"
	cat "$(IRMAS_INVENTORY_OUTPUT)"

prepare-irmas: extract-irmas scripts/prepare_irmas_manifest.py
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=irmas_labelled_samples
	$(PYTHON) scripts/prepare_irmas_manifest.py --root "$(IRMAS_EXTRACT_DIR)" --output "$(IRMAS_PREPARED_DIR)" --max-per-label "$(IRMAS_MAX_SAMPLES_PER_LABEL)" --minimum-samples "$(IRMAS_MIN_SAMPLES)"

measure-irmas: $(BUILD_DIR)/analyzer_real_note_samples prepare-irmas | $(BUILD_DIR)
	MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(IRMAS_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(IRMAS_PREPARED_DIR)" MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_LABEL_ONLY=1 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(IRMAS_ATTRIBUTE_OUTPUT)" $(BUILD_DIR)/analyzer_real_note_samples > "$(IRMAS_MEASUREMENT_OUTPUT)"

test-irmas-scripts: tests/test_irmas_scripts.py scripts/validate_irmas_archive.py scripts/extract_irmas.py scripts/prepare_irmas_manifest.py scripts/inspect_irmas.py
	$(PYTHON) tests/test_irmas_scripts.py

test-validate-kraisler-archive: tests/test_validate_kraisler_archive.py scripts/validate_kraisler_archive.py
	$(PYTHON) tests/test_validate_kraisler_archive.py

test-extract-kraisler: tests/test_extract_kraisler.py scripts/extract_kraisler.py scripts/validate_kraisler_archive.py
	$(PYTHON) tests/test_extract_kraisler.py

test-prepare-kraisler: tests/test_prepare_kraisler_manifest.py scripts/prepare_kraisler_manifest.py
	$(PYTHON) tests/test_prepare_kraisler_manifest.py

test-summarize-kraisler: tests/test_summarize_kraisler_measurement.py scripts/summarize_kraisler_measurement.py
	$(PYTHON) tests/test_summarize_kraisler_measurement.py

prepare-maestro-real-samples: scripts/prepare_maps_piano_samples.py download-maestro-real-samples | $(BUILD_DIR)
	+$(MAKE) BUILD_SAMPLE_STORAGE_DIR=maestro_real_samples ensure-build-sample-storage-link
	MAPS_PIANO_ARCHIVE="$(MAESTRO_REAL_ARCHIVE)" MAPS_PIANO_SAMPLE_DIR="$(MAESTRO_REAL_SAMPLE_DIR)" MAPS_PIANO_RECORDING_LIMIT="$(MAESTRO_REAL_SAMPLE_LIMIT)" MAPS_PIANO_MIN_RECORDINGS="$(MAESTRO_REAL_MIN_RECORDINGS)" MAPS_PIANO_KINDS=OTHER $(PYTHON) scripts/prepare_maps_piano_samples.py --archive "$(MAESTRO_REAL_ARCHIVE)" --output "$(MAESTRO_REAL_SAMPLE_DIR)" --limit "$(MAESTRO_REAL_SAMPLE_LIMIT)" --min-recordings "$(MAESTRO_REAL_MIN_RECORDINGS)" --kinds OTHER

measure-maestro-real-samples: $(BUILD_DIR)/analyzer_maestro prepare-maestro-real-samples scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) maestro_real_measurement env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAESTRO_REAL_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS="$(MAESTRO_REAL_MIN_RECORDINGS)" MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING="$(MAPS_PIANO_MAX_WINDOWS_PER_RECORDING)" MUSIC_ANALYZER_MAESTRO_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_KEYBOARD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MAX_FALSE_NON_KEYBOARD_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_CHECKS=100000 MUSIC_ANALYZER_MAESTRO_ATTRIBUTE_TSV="$(MAESTRO_REAL_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_maestro > "$(MAESTRO_REAL_MEASUREMENT_OUTPUT)"
	@# Keep the committed accuracy dashboard synchronized with a new real result.
	@if test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)"; then $(MAKE) analyze-independent-piano-chord-evidence analyze-independent-piano-chord-states; else printf '%s\n' "independent piano comparison skipped: missing $(MAPS_PIANO_ATTRIBUTE_TSV)"; fi
	@if test -s "$(BUILD_DIR)/real_note_full_mix_attributes.tsv"; then $(MAKE) update-detection-accuracy-report-cached; else printf '%s\n' "accuracy dashboard refresh skipped: missing $(BUILD_DIR)/real_note_full_mix_attributes.tsv"; fi

test-maps-piano-samples: test-maps-piano-samples-parallel

test-maps-piano-samples-serial: $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_maps_piano_samples env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS="$(MAPS_PIANO_MIN_RECORDINGS)" MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS="$(MAPS_PIANO_REQUIRED_WINDOWS)" MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING="$(MAPS_PIANO_MAX_WINDOWS_PER_RECORDING)" MUSIC_ANALYZER_MAESTRO_MIN_RECALL_PERCENT="$(MAPS_PIANO_MIN_RECALL_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_PRECISION_PERCENT="$(MAPS_PIANO_MIN_PRECISION_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_KEYBOARD_RECALL_PERCENT="$(MAPS_PIANO_MIN_KEYBOARD_RECALL_PERCENT)" MUSIC_ANALYZER_MAESTRO_MAX_CONTAMINATION_PERCENT="$(MAPS_PIANO_MAX_CONTAMINATION_PERCENT)" MUSIC_ANALYZER_MAESTRO_MAX_FALSE_NON_KEYBOARD_PERCENT="$(MAPS_PIANO_MAX_FALSE_NON_KEYBOARD_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_CHORD_RECALL_PERCENT="$(MAPS_PIANO_MIN_CHORD_RECALL_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_CHORD_PRECISION_PERCENT="$(MAPS_PIANO_MIN_CHORD_PRECISION_PERCENT)" MUSIC_ANALYZER_MAESTRO_MIN_CHORD_CHECKS="$(MAPS_PIANO_MIN_CHORD_CHECKS)" $(BUILD_DIR)/analyzer_maestro

test-maps-piano-samples-parallel: $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-samples scripts/check_maestro_shards.py scripts/run_with_lock.sh scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) analyzer_maps_piano_samples_parallel $(SHELL) scripts/run_with_lock.sh "$(MAPS_PIANO_LOCK_DIR)" -- "$(MAKE)" test-maps-piano-samples-parallel-unlocked

test-maps-piano-samples-parallel-unlocked: $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-samples scripts/check_maestro_shards.py scripts/run_with_duration.sh
	+$(MAKE) $(MAPS_PIANO_TEST_MAKE_JOBS) $(MAPS_PIANO_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_maps_piano_shards $(PYTHON) scripts/check_maestro_shards.py --min-recordings "$(MAPS_PIANO_MIN_RECORDINGS)" --min-windows "$(MAPS_PIANO_REQUIRED_WINDOWS)" --min-recall-percent "$(MAPS_PIANO_MIN_RECALL_PERCENT)" --min-precision-percent "$(MAPS_PIANO_MIN_PRECISION_PERCENT)" --min-keyboard-recall-percent "$(MAPS_PIANO_MIN_KEYBOARD_RECALL_PERCENT)" --max-contamination-percent "$(MAPS_PIANO_MAX_CONTAMINATION_PERCENT)" --max-false-non-keyboard-percent "$(MAPS_PIANO_MAX_FALSE_NON_KEYBOARD_PERCENT)" --min-chord-recall-percent "$(MAPS_PIANO_MIN_CHORD_RECALL_PERCENT)" --min-chord-precision-percent "$(MAPS_PIANO_MIN_CHORD_PRECISION_PERCENT)" --min-chord-checks "$(MAPS_PIANO_MIN_CHORD_CHECKS)" $(MAPS_PIANO_SHARD_OUTS)

test-maps-piano-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_maestro prepare-maps-piano-samples scripts/run_with_duration.sh
	@shard="$*"; $(RUN_WITH_DURATION) analyzer_maps_piano_samples_shard_$* env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING="$(MAPS_PIANO_MAX_WINDOWS_PER_RECORDING)" MUSIC_ANALYZER_MAESTRO_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_KEYBOARD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MAX_CONTAMINATION_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MAX_FALSE_NON_KEYBOARD_PERCENT=100 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MAESTRO_MIN_CHORD_CHECKS="$(MAPS_PIANO_MIN_CHORD_CHECKS)" MUSIC_ANALYZER_MAESTRO_SHARD_COUNT="$(MAPS_PIANO_SHARDS)" MUSIC_ANALYZER_MAESTRO_SHARD_INDEX="$$shard" $(BUILD_DIR)/analyzer_maestro > "$(BUILD_DIR)/maps_piano_samples_shard_$*.out" 2> "$(BUILD_DIR)/maps_piano_samples_shard_$*.err"
