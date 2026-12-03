

$(ESMUC_CHOIR_DATASET_ARCHIVE): scripts/validate_esmuc_choir_dataset.py
	mkdir -p "$(ESMUC_CHOIR_DATASET_SOURCE_DIR)"
	if [ -s "$@" ] && ! $(PYTHON) scripts/validate_esmuc_choir_dataset.py --archive "$@" --expected-md5 "$(ESMUC_CHOIR_DATASET_ARCHIVE_MD5)" >/dev/null 2>&1; then mv -f "$@" "$@.part"; fi
	if [ ! -s "$@" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" --continue=true --allow-overwrite=true --auto-file-renaming=false --max-tries=5 --retry-wait=5 --max-connection-per-server="$(ESMUC_CHOIR_DATASET_DOWNLOAD_CONNECTIONS)" --split="$(ESMUC_CHOIR_DATASET_DOWNLOAD_CONNECTIONS)" --min-split-size=8M --file-allocation=none --dir "$(ESMUC_CHOIR_DATASET_SOURCE_DIR)" --out "EsmucChoirDataset_v1.0.0.zip.part" "$(ESMUC_CHOIR_DATASET_ARCHIVE_URL)"; else $(CURL) -fL --continue-at - --output "$@.part" "$(ESMUC_CHOIR_DATASET_ARCHIVE_URL)"; fi; fi
	if [ -s "$@.part" ]; then $(PYTHON) scripts/validate_esmuc_choir_dataset.py --archive "$@.part" --expected-md5 "$(ESMUC_CHOIR_DATASET_ARCHIVE_MD5)"; mv -f "$@.part" "$@"; fi
	test -s "$@"

$(MIR1K_DATASET_ARCHIVE): scripts/validate_mir1k_dataset.py
	mkdir -p "$(MIR1K_DATASET_SOURCE_DIR)"
	if [ -s "$@" ] && ! $(PYTHON) scripts/validate_mir1k_dataset.py --archive "$@" --expected-md5 "$(MIR1K_DATASET_ARCHIVE_MD5)" >/dev/null 2>&1; then mv -f "$@" "$@.part"; fi
	if [ ! -s "$@" ]; then if command -v "$(ARIA2C)" >/dev/null 2>&1; then "$(ARIA2C)" --continue=true --allow-overwrite=true --auto-file-renaming=false --max-tries=5 --retry-wait=5 --max-connection-per-server="$(MIR1K_DATASET_DOWNLOAD_CONNECTIONS)" --split="$(MIR1K_DATASET_DOWNLOAD_CONNECTIONS)" --min-split-size=8M --file-allocation=none --dir "$(MIR1K_DATASET_SOURCE_DIR)" --out "mir1k_yourmt3_16k.tar.gz.part" "$(MIR1K_DATASET_ARCHIVE_URL)"; else $(CURL) -fL --continue-at - --output "$@.part" "$(MIR1K_DATASET_ARCHIVE_URL)"; fi; fi
	if [ -s "$@.part" ]; then $(PYTHON) scripts/validate_mir1k_dataset.py --archive "$@.part" --expected-md5 "$(MIR1K_DATASET_ARCHIVE_MD5)"; mv -f "$@.part" "$@"; fi
	test -s "$@"

.PHONY: download-scms-dataset start-scms-dataset-download scms-dataset-download-status start-scms-vocal-measurement start-scms-vocal-measurement-refresh scms-vocal-measurement-status validate-scms-dataset-archive inspect-scms-dataset extract-scms-dataset prepare-scms-vocal-mix-samples refresh-scms-vocal-mix-samples measure-scms-vocal-mix measure-scms-vocal-mix-refresh measure-scms-vocal-mix-sharded measure-scms-vocal-mix-shard-% inspect-scms-prepared-wav clean-scms-dataset-staging test-validate-scms-dataset test-inspect-scms-dataset test-start-scms-dataset-download test-start-scms-vocal-measurement test-extract-scms-dataset test-prepare-scms-vocal-mix-samples

download-scms-dataset: configure-instrument-sample-store $(SCMS_DATASET_ARCHIVE) validate-scms-dataset-archive

# A foreground terminal is intentionally not required for multi-hour public
# corpus transfers. The actual transfer remains this Make target, with aria2's
# own resume metadata and the checksum gate above; this launcher only records
# its detached PID and log in regenerable build state.
start-scms-dataset-download: configure-instrument-sample-store scripts/start_scms_dataset_download.sh | $(BUILD_DIR)
	$(SHELL) scripts/start_scms_dataset_download.sh --pid-file "$(SCMS_DATASET_DOWNLOAD_PID)" --log-file "$(SCMS_DATASET_DOWNLOAD_LOG)" --archive "$(SCMS_DATASET_ARCHIVE)" --archive-part "$(SCMS_DATASET_ARCHIVE).part" --workdir "$(CURDIR)"

scms-dataset-download-status:
	$(SHELL) scripts/start_scms_dataset_download.sh --status --pid-file "$(SCMS_DATASET_DOWNLOAD_PID)" --log-file "$(SCMS_DATASET_DOWNLOAD_LOG)" --archive "$(SCMS_DATASET_ARCHIVE)" --archive-part "$(SCMS_DATASET_ARCHIVE).part"

start-scms-vocal-measurement: scripts/start_scms_vocal_measurement.sh | $(BUILD_DIR)
	$(SHELL) scripts/start_scms_vocal_measurement.sh --pid-file "$(SCMS_VOCAL_MEASUREMENT_PID)" --log-file "$(SCMS_VOCAL_MEASUREMENT_LOG)" --workdir "$(CURDIR)" --limit "$(SCMS_DATASET_SAMPLE_LIMIT)" --minimum-samples "$(SCMS_DATASET_MIN_SAMPLES)"

start-scms-vocal-measurement-refresh: scripts/start_scms_vocal_measurement.sh | $(BUILD_DIR)
	$(SHELL) scripts/start_scms_vocal_measurement.sh --pid-file "$(SCMS_VOCAL_MEASUREMENT_PID)" --log-file "$(SCMS_VOCAL_MEASUREMENT_LOG)" --workdir "$(CURDIR)" --limit "$(SCMS_DATASET_SAMPLE_LIMIT)" --minimum-samples "$(SCMS_DATASET_MIN_SAMPLES)" --target measure-scms-vocal-mix-refresh

scms-vocal-measurement-status:
	$(SHELL) scripts/start_scms_vocal_measurement.sh --status --pid-file "$(SCMS_VOCAL_MEASUREMENT_PID)" --log-file "$(SCMS_VOCAL_MEASUREMENT_LOG)"

validate-scms-dataset-archive: $(SCMS_DATASET_VALIDATION_OUTPUT)
	@cat "$(SCMS_DATASET_VALIDATION_OUTPUT)"

$(SCMS_DATASET_VALIDATION_OUTPUT): $(SCMS_DATASET_ARCHIVE) scripts/validate_scms_dataset.py | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; $(PYTHON) scripts/validate_scms_dataset.py --archive "$(SCMS_DATASET_ARCHIVE)" --expected-md5 "$(SCMS_DATASET_ARCHIVE_MD5)" > "$$tmp" && mv "$$tmp" "$@"

inspect-scms-dataset: $(SCMS_DATASET_INSPECTION_OUTPUT)
	@cat "$(SCMS_DATASET_INSPECTION_OUTPUT)"

$(SCMS_DATASET_INSPECTION_OUTPUT): $(SCMS_DATASET_VALIDATION_OUTPUT) scripts/inspect_scms_dataset_archive.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_scms_dataset_archive.py --archive "$(SCMS_DATASET_ARCHIVE)" > "$@"

# Inspect before extraction: the archive inventory records the published
# audio/annotation layout used by the importer below.
extract-scms-dataset: $(SCMS_DATASET_EXTRACT_DIR)/.scms-extraction-complete

$(SCMS_DATASET_EXTRACT_DIR)/.scms-extraction-complete: $(SCMS_DATASET_INSPECTION_OUTPUT) scripts/extract_scms_dataset.py
	$(PYTHON) scripts/extract_scms_dataset.py --archive "$(SCMS_DATASET_ARCHIVE)" --output "$(SCMS_DATASET_EXTRACT_DIR)"

clean-scms-dataset-staging: scripts/extract_scms_dataset.py
	$(PYTHON) scripts/extract_scms_dataset.py --archive "$(SCMS_DATASET_ARCHIVE)" --output "$(SCMS_DATASET_EXTRACT_DIR)" --discard-stale-staging

prepare-scms-vocal-mix-samples: $(SCMS_DATASET_SAMPLE_DIR)/manifest.tsv

$(SCMS_DATASET_SAMPLE_DIR)/manifest.tsv: $(SCMS_DATASET_EXTRACT_DIR)/.scms-extraction-complete scripts/prepare_scms_vocal_mix_samples.py
	$(PYTHON) scripts/prepare_scms_vocal_mix_samples.py --root "$(SCMS_DATASET_EXTRACT_DIR)" --output "$(SCMS_DATASET_SAMPLE_DIR)" --limit "$(SCMS_DATASET_SAMPLE_LIMIT)" --minimum-samples "$(SCMS_DATASET_MIN_SAMPLES)" --ffmpeg "$(FFMPEG)"

# Explicitly rebuild the manifest when the requested sample limits change.
# The normal target is cached for routine measurements; this refresh variant
# makes an evidence-expansion run visible and reproducible.
refresh-scms-vocal-mix-samples: $(SCMS_DATASET_EXTRACT_DIR)/.scms-extraction-complete scripts/prepare_scms_vocal_mix_samples.py
	$(PYTHON) scripts/prepare_scms_vocal_mix_samples.py --root "$(SCMS_DATASET_EXTRACT_DIR)" --output "$(SCMS_DATASET_SAMPLE_DIR)" --limit "$(SCMS_DATASET_SAMPLE_LIMIT)" --minimum-samples "$(SCMS_DATASET_MIN_SAMPLES)" --ffmpeg "$(FFMPEG)"

measure-scms-vocal-mix: $(BUILD_DIR)/analyzer_real_note_samples prepare-scms-vocal-mix-samples scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_scms_vocal_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(SCMS_DATASET_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(SCMS_DATASET_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(SCMS_DATASET_ATTRIBUTE_OUTPUT)" $(BUILD_DIR)/analyzer_real_note_samples > "$(SCMS_DATASET_MEASUREMENT_OUTPUT)"

measure-scms-vocal-mix-refresh: refresh-scms-vocal-mix-samples
	+$(MAKE) measure-scms-vocal-mix

# Shards keep the 999-clip full-mix evidence pass inside short command windows.
# Each worker owns a part TSV; the merge is atomic and cannot interleave rows.
measure-scms-vocal-mix-sharded: $(SCMS_VOCAL_MIX_ATTRIBUTE_PARTS) | $(BUILD_DIR)
	@tmp="$(SCMS_DATASET_ATTRIBUTE_OUTPUT).$$$$.tmp"; awk 'FNR == 1 && NR != 1 { next } { print }' $(SCMS_VOCAL_MIX_ATTRIBUTE_PARTS) > "$$tmp" && mv "$$tmp" "$(SCMS_DATASET_ATTRIBUTE_OUTPUT)"
