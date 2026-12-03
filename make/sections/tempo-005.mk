

inspect-filobass-tempo-onsets: prepare-filobass-tempo-fixture scripts/inspect_bass_tempo_onsets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_bass_tempo_onsets.py --root "$(FILOBASS_TEMPO_FIXTURE_DIR)" --output "$(FILOBASS_ONSET_DIAGNOSTICS)"

test-inspect-bass-tempo-onsets: tests/test_inspect_bass_tempo_onsets.py scripts/inspect_bass_tempo_onsets.py
	$(PYTHON) tests/test_inspect_bass_tempo_onsets.py

prepare-ballroom-tempo-fixture: download-ballroom-tempo scripts/prepare_ballroom_tempo_fixture.py | $(BUILD_DIR)
	$(PYTHON) scripts/prepare_ballroom_tempo_fixture.py --audio-root "$(BALLROOM_AUDIO_DIR)" --annotations-root "$(BALLROOM_ANNOTATIONS_DIR)" --output "$(BALLROOM_TEMPO_FIXTURE_DIR)" --limit "$(BALLROOM_BPM_LIMIT)"

measure-ballroom-bpm: $(BUILD_DIR)/analyzer_maestro prepare-ballroom-tempo-fixture scripts/analyze_egmd_tempo.py scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_ballroom_bpm env MUSIC_ANALYZER_MAESTRO_ROOT="$(BALLROOM_TEMPO_FIXTURE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_VALIDATE_BPM=1 MUSIC_ANALYZER_MAESTRO_MEASURE_ALL_TEMPO=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_TEMPO_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_MIN_BPM_PASS_PERCENT=0 MUSIC_ANALYZER_MAESTRO_BPM_TOLERANCE="$(BPM_DIAG_TOLERANCE)" MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS="$(MAESTRO_BPM_MAX_SECONDS)" $(BUILD_DIR)/analyzer_maestro > "$(BALLROOM_BPM_LOG).summary" 2> "$(BALLROOM_BPM_LOG)"
	+$(MAKE) summarize-ballroom-bpm
	+$(MAKE) update-detection-accuracy-report-cached

summarize-ballroom-bpm: scripts/analyze_egmd_tempo.py $(BALLROOM_BPM_LOG)
	$(PYTHON) scripts/analyze_egmd_tempo.py --prefix "MAESTRO tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BALLROOM_BPM_LOG)"

inspect-tempo-candidate-feasibility: scripts/inspect_tempo_candidate_feasibility.py $(BALLROOM_BPM_LOG) $(FILOBASS_BPM_LOG)
	$(PYTHON) scripts/inspect_tempo_candidate_feasibility.py --tolerance "$(BPM_DIAG_TOLERANCE)" --comparison-log "$(FILOBASS_BPM_LOG)" "$(BALLROOM_BPM_LOG)"
	$(PYTHON) scripts/inspect_tempo_candidate_feasibility.py --tolerance "$(BPM_DIAG_TOLERANCE)" "$(FILOBASS_BPM_LOG)"

inspect-tempo-confidence-calibration: scripts/inspect_tempo_confidence_calibration.py $(BALLROOM_BPM_LOG) $(FILOBASS_BPM_LOG)
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BALLROOM_BPM_LOG)"
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --tolerance "$(BPM_DIAG_TOLERANCE)" "$(FILOBASS_BPM_LOG)"

download-permissive-beat-tracker: scripts/fetch_permissive_beat_tracker.sh | $(BUILD_DIR)
	bash scripts/fetch_permissive_beat_tracker.sh

measure-permissive-beat-tracker: $(BTT_PROBE) scripts/measure_permissive_beat_tracker.py $(BALLROOM_TEMPO_FIXTURE_DIR)/maestro-v3.0.0.csv $(FILOBASS_TEMPO_FIXTURE_DIR)/maestro-v3.0.0.csv
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(BALLROOM_TEMPO_FIXTURE_DIR)" --probe "$(BTT_PROBE)" > "$(BTT_BALLROOM_LOG)"
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(FILOBASS_TEMPO_FIXTURE_DIR)" --probe "$(BTT_PROBE)" > "$(BTT_FILOBASS_LOG)"

measure-permissive-beat-tracker-egmd: $(BTT_PROBE) scripts/measure_permissive_beat_tracker.py $(REAL_GOAL_EGMD_FIXTURE_DIR)/e-gmd-v1.0.0.csv
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(REAL_GOAL_EGMD_FIXTURE_DIR)" --metadata e-gmd-v1.0.0.csv --probe "$(BTT_PROBE)" --seconds 8 > "$(BTT_EGMD_LOG)"

measure-permissive-beat-tracker-gtzan-rhythm: $(BTT_PROBE) scripts/measure_permissive_beat_tracker.py $(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)/maestro-v3.0.0.csv
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)" --probe "$(BTT_PROBE)" > "$(BTT_GTZAN_RHYTHM_LOG)"

.PHONY: measure-permissive-beat-tracker-gtzan-rhythm-range-sweep summarize-permissive-beat-tracker-gtzan-rhythm-range-sweep test-summarize-btt-tempo-sweep
measure-permissive-beat-tracker-gtzan-rhythm-range-sweep: $(BTT_PROBE) scripts/sweep_permissive_beat_tracker.py $(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)/maestro-v3.0.0.csv
	$(PYTHON) scripts/sweep_permissive_beat_tracker.py --root "$(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)" --probe "$(BTT_PROBE)" --min-tempos "$(BTT_GTZAN_RHYTHM_RANGE_SWEEP_MINS)" > "$(BTT_GTZAN_RHYTHM_RANGE_SWEEP_LOG)"

summarize-permissive-beat-tracker-gtzan-rhythm-range-sweep: scripts/summarize_btt_tempo_sweep.py $(BTT_GTZAN_RHYTHM_RANGE_SWEEP_LOG)
	$(PYTHON) scripts/summarize_btt_tempo_sweep.py --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BTT_GTZAN_RHYTHM_RANGE_SWEEP_LOG)"

test-summarize-btt-tempo-sweep: tests/test_summarize_btt_tempo_sweep.py scripts/summarize_btt_tempo_sweep.py
	$(PYTHON) tests/test_summarize_btt_tempo_sweep.py

.PHONY: inspect-beat-this-environment
inspect-beat-this-environment: scripts/inspect_beat_this_environment.py
	$(PYTHON) scripts/inspect_beat_this_environment.py

.PHONY: inspect-fretspark-sdk
inspect-fretspark-sdk: scripts/inspect_fretspark_sdk.sh
	bash scripts/inspect_fretspark_sdk.sh

.PHONY: android-check-auphy-sct86pro
android-check-auphy-sct86pro: scripts/check_android_auphy_sct86pro_runtime.sh
	bash scripts/check_android_auphy_sct86pro_runtime.sh

.PHONY: test-android-project-static
test-android-project-static: scripts/test_android_project_static.sh
	bash scripts/test_android_project_static.sh

.PHONY: inspect-fretspark-sdk-path
inspect-fretspark-sdk-path: scripts/inspect_fretspark_sdk.sh
	@test -n "$(FRETSPARK_SDK_PATH)"
	bash scripts/inspect_fretspark_sdk.sh FretSpark/fretspark_sdk $(FRETSPARK_SDK_PATH)

.PHONY: report-beat-this-gtzan-job
report-beat-this-gtzan-job: scripts/inspect_beat_this_environment.py
	$(PYTHON) scripts/inspect_beat_this_environment.py --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --diagnostic-log "$(BEAT_THIS_DIAGNOSTIC_LOG)"

.PHONY: install-beat-this-diagnostic test-measure-beat-this-bpm test-measure-beat-this-rolling-bpm test-beat-this-live-sidecar test-measure-beat-this-live-sidecar test-summarize-beat-this-sidecar-replay test-beat-this-obs-sidecar measure-beat-this-gtzan-rhythm measure-beat-this-ballroom measure-beat-this-filobass measure-beat-this-rolling-ballroom measure-beat-this-rolling-filobass measure-beat-this-continuous-ballroom measure-beat-this-continuous-filobass measure-beat-this-sidecar-ballroom measure-beat-this-sidecar-filobass measure-beat-this-sidecar-ballroom-prepared measure-beat-this-sidecar-filobass-prepared summarize-beat-this-sidecar-ballroom summarize-beat-this-sidecar-filobass audit-beat-this-continuous-interval-gate test-audit-beat-this-continuous-interval-gate summarize-beat-this-gtzan-rhythm summarize-beat-this-real-tempo summarize-beat-this-rolling-tempo
install-beat-this-diagnostic: configure-instrument-sample-store scripts/setup_beat_this_diagnostic.sh
	bash scripts/setup_beat_this_diagnostic.sh "$(BEAT_THIS_DIAGNOSTIC_ROOT)" "$(BEAT_THIS_RUNTIME_ROOT)" "$(PYTHON)"

test-measure-beat-this-bpm: tests/test_measure_beat_this_bpm.py scripts/measure_beat_this_bpm.py
	$(PYTHON) tests/test_measure_beat_this_bpm.py

test-measure-beat-this-rolling-bpm: tests/test_measure_beat_this_rolling_bpm.py scripts/measure_beat_this_rolling_bpm.py scripts/measure_beat_this_bpm.py
	$(PYTHON) tests/test_measure_beat_this_rolling_bpm.py

test-beat-this-live-sidecar: tests/test_beat_this_live_sidecar.py scripts/beat_this_live_sidecar.py scripts/measure_beat_this_bpm.py
	$(PYTHON) tests/test_beat_this_live_sidecar.py


test-measure-beat-this-live-sidecar: tests/test_measure_beat_this_live_sidecar.py scripts/measure_beat_this_live_sidecar.py scripts/beat_this_live_sidecar.py scripts/measure_beat_this_bpm.py
	$(PYTHON) tests/test_measure_beat_this_live_sidecar.py

test-beat-this-obs-sidecar: tests/test_beat_this_obs_sidecar.py src/plugin.cpp src/beat_this_sidecar_client.cpp
	$(PYTHON) tests/test_beat_this_obs_sidecar.py

test-summarize-beat-this-sidecar-replay: tests/test_summarize_beat_this_sidecar_replay.py scripts/summarize_beat_this_sidecar_replay.py
	$(PYTHON) tests/test_summarize_beat_this_sidecar_replay.py

test-summarize-beat-this-bpm: tests/test_summarize_beat_this_bpm.py scripts/summarize_beat_this_bpm.py
	$(PYTHON) tests/test_summarize_beat_this_bpm.py

measure-beat-this-gtzan-rhythm: install-beat-this-diagnostic prepare-gtzan-rhythm-tempo-fixture scripts/measure_beat_this_bpm.py
	env TORCH_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" XDG_CACHE_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" $(PYTHON) scripts/measure_beat_this_bpm.py --root "$(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_DIAGNOSTIC_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)"

measure-beat-this-ballroom: install-beat-this-diagnostic prepare-ballroom-tempo-fixture scripts/measure_beat_this_bpm.py
	env TORCH_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" XDG_CACHE_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" $(PYTHON) scripts/measure_beat_this_bpm.py --root "$(BALLROOM_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_BALLROOM_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)"
