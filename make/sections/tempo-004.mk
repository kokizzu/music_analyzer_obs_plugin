

download-ballroom-tempo: configure-instrument-sample-store scripts/download_ballroom_tempo_dataset.sh
	bash scripts/download_ballroom_tempo_dataset.sh "$(INSTRUMENT_SAMPLE_STORE)" "$(CURL)" "" "" "" "$(ARIA2C)" "$(BALLROOM_DOWNLOAD_CONNECTIONS)" "$(BALLROOM_DOWNLOAD_MAX_RESUME_ATTEMPTS)"

test-download-ballroom-tempo-script: tests/test_download_ballroom_tempo_dataset.py scripts/download_ballroom_tempo_dataset.sh
	$(PYTHON) tests/test_download_ballroom_tempo_dataset.py

test-prepare-ballroom-tempo-fixture: tests/test_prepare_ballroom_tempo_fixture.py scripts/prepare_ballroom_tempo_fixture.py
	$(PYTHON) tests/test_prepare_ballroom_tempo_fixture.py

download-ballroom-annotations: configure-instrument-sample-store scripts/download_ballroom_annotations.sh
	bash scripts/download_ballroom_annotations.sh "$(INSTRUMENT_SAMPLE_STORE)"

.PHONY: download-filobass
download-filobass: configure-instrument-sample-store scripts/download_filobass_dataset.sh
	bash scripts/download_filobass_dataset.sh "$(INSTRUMENT_SAMPLE_STORE)" "$(CURL)"

.PHONY: download-gtzan-rhythm
download-gtzan-rhythm: configure-instrument-sample-store scripts/download_gtzan_rhythm_dataset.sh
	bash scripts/download_gtzan_rhythm_dataset.sh "$(INSTRUMENT_SAMPLE_STORE)" "$(CURL)" "$(GTZAN_RHYTHM_AUDIO_URL)" "$(GTZAN_RHYTHM_ANNOTATIONS_URL)"

.PHONY: download-candombe download-candombe-annotations inspect-candombe inspect-candombe-annotations prepare-candombe-tempo-fixture measure-candombe-bpm summarize-candombe-bpm
download-candombe: configure-instrument-sample-store scripts/download_candombe_dataset.sh
	bash scripts/download_candombe_dataset.sh "$(INSTRUMENT_SAMPLE_STORE)" "$(CURL)" "$(ARIA2C)" "$(CANDOMBE_AUDIO_URL)" "$(CANDOMBE_ANNOTATIONS_URL)"

download-candombe-annotations: configure-instrument-sample-store scripts/download_candombe_dataset.sh
	bash scripts/download_candombe_dataset.sh "$(INSTRUMENT_SAMPLE_STORE)" "$(CURL)" "$(ARIA2C)" "$(CANDOMBE_AUDIO_URL)" "$(CANDOMBE_ANNOTATIONS_URL)" annotations-only

inspect-candombe: download-candombe scripts/inspect_candombe_dataset.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_candombe_dataset.py --root "$(CANDOMBE_SOURCE_DIR)" --output "$(CANDOMBE_INSPECTION_OUTPUT)"

inspect-candombe-annotations: download-candombe-annotations scripts/inspect_candombe_dataset.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_candombe_dataset.py --root "$(CANDOMBE_SOURCE_DIR)" --annotations-only --output "$(CANDOMBE_INSPECTION_OUTPUT)"

prepare-candombe-tempo-fixture: inspect-candombe scripts/prepare_candombe_tempo_fixture.py
	$(PYTHON) scripts/prepare_candombe_tempo_fixture.py --root "$(CANDOMBE_SOURCE_DIR)" --output "$(CANDOMBE_TEMPO_FIXTURE_DIR)" --ffmpeg "$(FFMPEG)" --limit "$(CANDOMBE_BPM_LIMIT)"

measure-candombe-bpm: $(BUILD_DIR)/analyzer_maestro prepare-candombe-tempo-fixture scripts/analyze_egmd_tempo.py scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_candombe_bpm env MUSIC_ANALYZER_MAESTRO_ROOT="$(CANDOMBE_TEMPO_FIXTURE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_VALIDATE_BPM=1 MUSIC_ANALYZER_MAESTRO_MEASURE_ALL_TEMPO=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_TEMPO_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_MIN_BPM_PASS_PERCENT=0 MUSIC_ANALYZER_MAESTRO_BPM_TOLERANCE="$(BPM_DIAG_TOLERANCE)" MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS="$(MAESTRO_BPM_MAX_SECONDS)" $(BUILD_DIR)/analyzer_maestro > "$(CANDOMBE_BPM_LOG).summary" 2> "$(CANDOMBE_BPM_LOG)"
	+$(MAKE) summarize-candombe-bpm
	+$(MAKE) update-detection-accuracy-report-cached

summarize-candombe-bpm: scripts/analyze_egmd_tempo.py $(CANDOMBE_BPM_LOG)
	$(PYTHON) scripts/analyze_egmd_tempo.py --prefix "MAESTRO tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(CANDOMBE_BPM_LOG)"

.PHONY: test-download-candombe-script test-inspect-candombe test-prepare-candombe-tempo-fixture
test-download-candombe-script: scripts/download_candombe_dataset.sh scripts/validate_zip_archive.py
	bash -n scripts/download_candombe_dataset.sh
	$(PYTHON) tests/test_validate_zip_archive.py

test-inspect-candombe: tests/test_inspect_candombe_dataset.py scripts/inspect_candombe_dataset.py
	$(PYTHON) tests/test_inspect_candombe_dataset.py

test-prepare-candombe-tempo-fixture: tests/test_prepare_candombe_tempo_fixture.py scripts/prepare_candombe_tempo_fixture.py
	$(PYTHON) tests/test_prepare_candombe_tempo_fixture.py

.PHONY: inspect-gtzan-rhythm
inspect-gtzan-rhythm: download-gtzan-rhythm scripts/inspect_gtzan_rhythm_dataset.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_gtzan_rhythm_dataset.py --root "$(GTZAN_RHYTHM_SOURCE_DIR)" --output "$(GTZAN_RHYTHM_INSPECTION_OUTPUT)"

.PHONY: test-inspect-gtzan-rhythm
test-inspect-gtzan-rhythm: tests/test_inspect_gtzan_rhythm_dataset.py scripts/inspect_gtzan_rhythm_dataset.py
	$(PYTHON) tests/test_inspect_gtzan_rhythm_dataset.py

.PHONY: prepare-gtzan-rhythm-tempo-fixture measure-gtzan-rhythm-bpm summarize-gtzan-rhythm-bpm
prepare-gtzan-rhythm-tempo-fixture: inspect-gtzan-rhythm scripts/prepare_gtzan_rhythm_tempo_fixture.py | $(BUILD_DIR)
	$(PYTHON) scripts/prepare_gtzan_rhythm_tempo_fixture.py --audio-root "$(GTZAN_RHYTHM_SOURCE_DIR)/audio" --annotations-root "$(GTZAN_RHYTHM_SOURCE_DIR)/annotations" --output "$(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)" --limit "$(GTZAN_RHYTHM_BPM_LIMIT)"

.PHONY: test-prepare-gtzan-rhythm-tempo-fixture
test-prepare-gtzan-rhythm-tempo-fixture: tests/test_prepare_gtzan_rhythm_tempo_fixture.py scripts/prepare_gtzan_rhythm_tempo_fixture.py
	$(PYTHON) tests/test_prepare_gtzan_rhythm_tempo_fixture.py

measure-gtzan-rhythm-bpm: $(BUILD_DIR)/analyzer_maestro prepare-gtzan-rhythm-tempo-fixture scripts/analyze_egmd_tempo.py scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_gtzan_rhythm_bpm env MUSIC_ANALYZER_MAESTRO_ROOT="$(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_VALIDATE_BPM=1 MUSIC_ANALYZER_MAESTRO_MEASURE_ALL_TEMPO=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_TEMPO_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_MIN_BPM_PASS_PERCENT=0 MUSIC_ANALYZER_MAESTRO_BPM_TOLERANCE="$(BPM_DIAG_TOLERANCE)" MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS="$(MAESTRO_BPM_MAX_SECONDS)" $(BUILD_DIR)/analyzer_maestro > "$(GTZAN_RHYTHM_BPM_LOG).summary" 2> "$(GTZAN_RHYTHM_BPM_LOG)"
	+$(MAKE) summarize-gtzan-rhythm-bpm
	+$(MAKE) update-detection-accuracy-report-cached

summarize-gtzan-rhythm-bpm: scripts/analyze_egmd_tempo.py $(GTZAN_RHYTHM_BPM_LOG)
	$(PYTHON) scripts/analyze_egmd_tempo.py --prefix "MAESTRO tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(GTZAN_RHYTHM_BPM_LOG)"

.PHONY: inspect-filobass test-inspect-filobass
inspect-filobass: download-filobass scripts/inspect_filobass_dataset.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_filobass_dataset.py --root "$(FILOBASS_EXTRACT_DIR)" --output "$(FILOBASS_INSPECTION_OUTPUT)" --min-pairs 20

test-inspect-filobass: tests/test_inspect_filobass_dataset.py scripts/inspect_filobass_dataset.py
	$(PYTHON) tests/test_inspect_filobass_dataset.py

.PHONY: test-prepare-filobass-tempo-fixture
test-prepare-filobass-tempo-fixture: tests/test_prepare_filobass_tempo_fixture.py scripts/prepare_filobass_tempo_fixture.py
	$(PYTHON) tests/test_prepare_filobass_tempo_fixture.py

prepare-filobass-tempo-fixture: inspect-filobass scripts/prepare_filobass_tempo_fixture.py | $(BUILD_DIR)
	$(PYTHON) scripts/prepare_filobass_tempo_fixture.py --root "$(FILOBASS_EXTRACT_DIR)" --pairs "$(FILOBASS_INSPECTION_OUTPUT)" --output "$(FILOBASS_TEMPO_FIXTURE_DIR)" --ffmpeg "$(FFMPEG)" --limit "$(FILOBASS_BPM_LIMIT)"

measure-filobass-bpm: $(BUILD_DIR)/analyzer_maestro prepare-filobass-tempo-fixture scripts/analyze_egmd_tempo.py scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_filobass_bpm env MUSIC_ANALYZER_MAESTRO_ROOT="$(FILOBASS_TEMPO_FIXTURE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_VALIDATE_BPM=1 MUSIC_ANALYZER_MAESTRO_MEASURE_ALL_TEMPO=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_TEMPO_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_MIN_BPM_PASS_PERCENT=0 MUSIC_ANALYZER_MAESTRO_BPM_TOLERANCE="$(BPM_DIAG_TOLERANCE)" MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS="$(MAESTRO_BPM_MAX_SECONDS)" $(BUILD_DIR)/analyzer_maestro > "$(FILOBASS_BPM_LOG).summary" 2> "$(FILOBASS_BPM_LOG)"
	+$(MAKE) summarize-filobass-bpm

summarize-filobass-bpm: scripts/analyze_egmd_tempo.py $(FILOBASS_BPM_LOG)
	$(PYTHON) scripts/analyze_egmd_tempo.py --prefix "MAESTRO tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(FILOBASS_BPM_LOG)"
