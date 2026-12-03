
test-medley-solos-samples-parallel: $(BUILD_DIR)/analyzer_instrument_family_samples prepare-medley-solos-samples scripts/check_instrument_family_shards.py scripts/run_with_lock.sh scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) analyzer_medley_solos_samples_parallel $(SHELL) scripts/run_with_lock.sh "$(MEDLEY_SOLOS_LOCK_DIR)" -- "$(MAKE)" test-medley-solos-samples-parallel-unlocked

test-medley-solos-samples-parallel-unlocked: $(BUILD_DIR)/analyzer_instrument_family_samples prepare-medley-solos-samples scripts/check_instrument_family_shards.py scripts/run_with_duration.sh
	+$(MAKE) $(MEDLEY_SOLOS_TEST_MAKE_JOBS) $(MEDLEY_SOLOS_SHARD_TARGETS)
	$(RUN_WITH_DURATION) check_medley_solos_shards $(PYTHON) scripts/check_instrument_family_shards.py --min-samples "$(MEDLEY_SOLOS_MIN_SAMPLES)" --min-recall-percent "$(MEDLEY_SOLOS_MIN_RECALL_PERCENT)" $(MEDLEY_SOLOS_SHARD_OUTS)

test-medley-solos-samples-shard-%: FORCE $(BUILD_DIR)/analyzer_instrument_family_samples prepare-medley-solos-samples scripts/run_with_duration.sh
	@shard="$*"; $(RUN_WITH_DURATION) analyzer_medley_solos_samples_shard_$* env MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_FAMILY_REQUIRED_SAMPLES=1 MUSIC_ANALYZER_INSTRUMENT_FAMILY_SAMPLE_ROOT="$(MEDLEY_SOLOS_SAMPLE_DIR)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_INSTRUMENT_FAMILY_SHARD_COUNT="$(MEDLEY_SOLOS_SHARDS)" MUSIC_ANALYZER_INSTRUMENT_FAMILY_SHARD_INDEX="$$shard" $(BUILD_DIR)/analyzer_instrument_family_samples > "$(BUILD_DIR)/medley_solos_samples_shard_$*.out" 2> "$(BUILD_DIR)/medley_solos_samples_shard_$*.err"

download-maps-piano-samples: $(MAPS_PIANO_ARCHIVE)

$(MAPS_PIANO_ARCHIVE): FORCE | $(BUILD_DIR)
	mkdir -p "$(MAPS_PIANO_SOURCE_DIR)"
	if [ -s "$(MAPS_PIANO_ARCHIVE)" ] && ! $(PYTHON) -m zipfile -t "$(MAPS_PIANO_ARCHIVE)" >/dev/null 2>&1; then mv -f "$(MAPS_PIANO_ARCHIVE)" "$(MAPS_PIANO_ARCHIVE).part"; fi
	if [ ! -s "$(MAPS_PIANO_ARCHIVE)" ] && [ -s "$(MAPS_PIANO_ARCHIVE).part" ] && $(PYTHON) -m zipfile -t "$(MAPS_PIANO_ARCHIVE).part" >/dev/null 2>&1; then mv "$(MAPS_PIANO_ARCHIVE).part" "$(MAPS_PIANO_ARCHIVE)"; fi
	if [ ! -s "$(MAPS_PIANO_ARCHIVE)" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" -c -x "$(MAPS_PIANO_DOWNLOAD_CONNECTIONS)" -s "$(MAPS_PIANO_DOWNLOAD_CONNECTIONS)" -k 1M --file-allocation=none --allow-overwrite=true --auto-file-renaming=false --dir "$(MAPS_PIANO_SOURCE_DIR)" --out "ENSTDkCl.zip.part" "$(MAPS_PIANO_URL)"; else curl -fL -C - -o "$(MAPS_PIANO_ARCHIVE).part" "$(MAPS_PIANO_URL)"; fi; fi
	if [ -s "$(MAPS_PIANO_ARCHIVE).part" ]; then $(PYTHON) -m zipfile -t "$(MAPS_PIANO_ARCHIVE).part" >/dev/null; mv "$(MAPS_PIANO_ARCHIVE).part" "$(MAPS_PIANO_ARCHIVE)"; fi
	$(PYTHON) -m zipfile -t "$(MAPS_PIANO_ARCHIVE)" >/dev/null

prepare-maps-piano-samples: scripts/prepare_maps_piano_samples.py download-maps-piano-samples | $(BUILD_DIR)
	MAPS_PIANO_ARCHIVE="$(MAPS_PIANO_ARCHIVE)" MAPS_PIANO_SAMPLE_DIR="$(MAPS_PIANO_SAMPLE_DIR)" MAPS_PIANO_RECORDING_LIMIT="$(MAPS_PIANO_RECORDING_LIMIT)" MAPS_PIANO_MIN_RECORDINGS="$(MAPS_PIANO_MIN_RECORDINGS)" MAPS_PIANO_KINDS="$(MAPS_PIANO_KINDS)" $(PYTHON) scripts/prepare_maps_piano_samples.py --archive "$(MAPS_PIANO_ARCHIVE)" --output "$(MAPS_PIANO_SAMPLE_DIR)" --limit "$(MAPS_PIANO_RECORDING_LIMIT)" --min-recordings "$(MAPS_PIANO_MIN_RECORDINGS)" --kinds "$(MAPS_PIANO_KINDS)"

# MAESTRO is a second independently recorded Disklavier corpus.  Its archive
# and the selected WAV/MIDI fixture remain under InstrumentSamples; build only
# retains the stable symlink used by analyzer targets.
download-maestro-real-samples: scripts/validate_maestro_subset_archive.py scripts/prepare_maps_piano_samples.py | $(BUILD_DIR)
	mkdir -p "$(MAESTRO_REAL_SOURCE_DIR)"
	test -s "$(MAESTRO_REAL_ARCHIVE)" || curl -fL -C - -o "$(MAESTRO_REAL_ARCHIVE).part" "$(MAESTRO_REAL_URL)"
	@test ! -s "$(MAESTRO_REAL_ARCHIVE).part" || mv "$(MAESTRO_REAL_ARCHIVE).part" "$(MAESTRO_REAL_ARCHIVE)"
	$(PYTHON) scripts/validate_maestro_subset_archive.py --archive "$(MAESTRO_REAL_ARCHIVE)" --kinds OTHER --min-pairs "$(MAESTRO_REAL_MIN_RECORDINGS)"

.PHONY: download-kraisler validate-kraisler-archive extract-kraisler prepare-kraisler measure-kraisler summarize-kraisler test-validate-kraisler-archive test-extract-kraisler test-prepare-kraisler test-summarize-kraisler
download-kraisler: configure-instrument-sample-store $(KRAISLER_ARCHIVE) validate-kraisler-archive

$(KRAISLER_ARCHIVE): scripts/validate_kraisler_archive.py
	mkdir -p "$(KRAISLER_SOURCE_DIR)"
	if test -s "$@"; then $(PYTHON) scripts/validate_kraisler_archive.py --archive "$@" --expected-md5 "$(KRAISLER_ARCHIVE_MD5)" --minimum-tracks "$(KRAISLER_MIN_TRACKS)"; elif command -v aria2c >/dev/null 2>&1; then aria2c --continue=true --allow-overwrite=true --auto-file-renaming=false --file-allocation=none --max-tries=5 --retry-wait=5 --max-connection-per-server=8 --split=8 --min-split-size=1M --dir "$(KRAISLER_SOURCE_DIR)" --out "KRAISLER.zip.part" "$(KRAISLER_ARCHIVE_URL)" && mv "$@.part" "$@"; else curl -fL -C - -o "$@.part" "$(KRAISLER_ARCHIVE_URL)" && mv "$@.part" "$@"; fi

validate-kraisler-archive: $(KRAISLER_ARCHIVE) scripts/validate_kraisler_archive.py
	$(PYTHON) scripts/validate_kraisler_archive.py --archive "$(KRAISLER_ARCHIVE)" --expected-md5 "$(KRAISLER_ARCHIVE_MD5)" --minimum-tracks "$(KRAISLER_MIN_TRACKS)"

extract-kraisler: validate-kraisler-archive scripts/extract_kraisler.py
	$(PYTHON) scripts/extract_kraisler.py --archive "$(KRAISLER_ARCHIVE)" --output "$(KRAISLER_EXTRACT_DIR)" --expected-md5 "$(KRAISLER_ARCHIVE_MD5)" --minimum-tracks "$(KRAISLER_MIN_TRACKS)"

prepare-kraisler: extract-kraisler scripts/prepare_kraisler_manifest.py
	$(PYTHON) scripts/prepare_kraisler_manifest.py --root "$(KRAISLER_EXTRACT_DIR)" --output "$(KRAISLER_PREPARED_DIR)" --minimum-tracks "$(KRAISLER_MIN_TRACKS)"

measure-kraisler: $(BUILD_DIR)/analyzer_musicnet prepare-kraisler tests/prepare_prepared_multitrack_musicnet_fixture.py scripts/summarize_kraisler_measurement.py | $(BUILD_DIR)
	MUSIC_ANALYZER_PREPARED_MULTITRACK_ROOT="$(KRAISLER_PREPARED_DIR)" MUSIC_ANALYZER_PREPARED_MULTITRACK_REQUIRED_PIECES="$(KRAISLER_MIN_PIECES)" MUSIC_ANALYZER_PREPARED_MULTITRACK_PREPARE_PIECES="$(KRAISLER_MIN_PIECES)" MUSIC_ANALYZER_PREPARED_MULTITRACK_MIN_SOURCES=2 $(PYTHON) tests/prepare_prepared_multitrack_musicnet_fixture.py "$(KRAISLER_MUSICNET_DIR)"
	MUSIC_ANALYZER_MUSICNET_ROOT="$(KRAISLER_MUSICNET_DIR)" MUSIC_ANALYZER_MUSICNET_REQUIRED=1 MUSIC_ANALYZER_MUSICNET_REQUIRED_RECORDINGS="$(KRAISLER_MIN_PIECES)" MUSIC_ANALYZER_MUSICNET_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_CHORD_RECALL_PERCENT=0 MUSIC_ANALYZER_MUSICNET_MIN_GLOBAL_CHORD_PRECISION_PERCENT=0 MUSIC_ANALYZER_MUSICNET_ATTRIBUTE_TSV="$(KRAISLER_ATTRIBUTE_OUTPUT)" $(BUILD_DIR)/analyzer_musicnet
	+$(MAKE) summarize-kraisler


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
