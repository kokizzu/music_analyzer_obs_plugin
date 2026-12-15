

measure-permissive-beat-tracker-high-tempo-ballroom: $(BTT_PROBE) scripts/measure_permissive_beat_tracker.py $(BALLROOM_TEMPO_FIXTURE_DIR)/maestro-v3.0.0.csv
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(BALLROOM_TEMPO_FIXTURE_DIR)" --probe "$(BTT_PROBE)" --min-tempo "$(BTT_HIGH_TEMPO_MIN)" > "$(BTT_HIGH_TEMPO_BALLROOM_LOG)"

measure-permissive-beat-tracker-high-tempo-filobass: $(BTT_PROBE) scripts/measure_permissive_beat_tracker.py $(FILOBASS_TEMPO_FIXTURE_DIR)/maestro-v3.0.0.csv
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(FILOBASS_TEMPO_FIXTURE_DIR)" --probe "$(BTT_PROBE)" --min-tempo "$(BTT_HIGH_TEMPO_MIN)" > "$(BTT_HIGH_TEMPO_FILOBASS_LOG)"

measure-permissive-beat-tracker-high-tempo-gtzan-rhythm: $(BTT_PROBE) scripts/measure_permissive_beat_tracker.py $(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)/maestro-v3.0.0.csv
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)" --probe "$(BTT_PROBE)" --min-tempo "$(BTT_HIGH_TEMPO_MIN)" > "$(BTT_HIGH_TEMPO_GTZAN_LOG)"

.PHONY: test-extract-btt-range-sweep measure-permissive-beat-tracker-tempo-chunk merge-permissive-beat-tracker-tempo-chunks extract-permissive-beat-tracker-high-tempo-gtzan-rhythm
test-extract-btt-range-sweep: tests/test_extract_btt_range_sweep.py scripts/extract_btt_range_sweep.py
	$(PYTHON) tests/test_extract_btt_range_sweep.py

measure-permissive-beat-tracker-tempo-chunk: $(BTT_PROBE) scripts/measure_permissive_beat_tracker.py
	$(PYTHON) scripts/measure_permissive_beat_tracker.py --root "$(BTT_TEMPO_CHUNK_ROOT)" --probe "$(BTT_PROBE)" --min-tempo "$(BTT_HIGH_TEMPO_MIN)" --start-index "$(BTT_TEMPO_CHUNK_START)" --limit "$(BTT_TEMPO_CHUNK_LIMIT)" > "$(BTT_TEMPO_CHUNK_OUTPUT)"

merge-permissive-beat-tracker-tempo-chunks:
	cat $(BTT_TEMPO_CHUNK_INPUTS) > "$(BTT_TEMPO_CHUNK_OUTPUT)"

extract-permissive-beat-tracker-high-tempo-gtzan-rhythm: scripts/extract_btt_range_sweep.py $(BTT_GTZAN_RHYTHM_RANGE_SWEEP_LOG)
	$(PYTHON) scripts/extract_btt_range_sweep.py --input "$(BTT_GTZAN_RHYTHM_RANGE_SWEEP_LOG)" --output "$(BTT_HIGH_TEMPO_GTZAN_LOG)" --min-tempo "$(BTT_HIGH_TEMPO_MIN)"

summarize-permissive-beat-tracker-high-tempo: scripts/inspect_tempo_confidence_calibration.py $(BTT_HIGH_TEMPO_BALLROOM_LOG) $(BTT_HIGH_TEMPO_FILOBASS_LOG)
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "BTT tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BTT_HIGH_TEMPO_BALLROOM_LOG)"
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "BTT tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BTT_HIGH_TEMPO_FILOBASS_LOG)"

summarize-permissive-beat-tracker: scripts/inspect_tempo_confidence_calibration.py $(BTT_BALLROOM_LOG) $(BTT_FILOBASS_LOG) $(BTT_EGMD_LOG)
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "BTT tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BTT_BALLROOM_LOG)"
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "BTT tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BTT_FILOBASS_LOG)"
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "BTT tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BTT_EGMD_LOG)"

inspect-live-permissive-tracker: scripts/inspect_tempo_confidence_calibration.py $(BALLROOM_BPM_LOG) $(FILOBASS_BPM_LOG)
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "MAESTRO tempo diag" --estimate-field backend_raw --confidence-field backend_confidence --fallback-only-field phase_confidence --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BALLROOM_BPM_LOG)"
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "MAESTRO tempo diag" --estimate-field backend_raw --confidence-field backend_confidence --fallback-only-field phase_confidence --tolerance "$(BPM_DIAG_TOLERANCE)" "$(FILOBASS_BPM_LOG)"

.PHONY: inspect-live-permissive-tracker-borderline
inspect-live-permissive-tracker-borderline: scripts/inspect_tempo_confidence_calibration.py $(BALLROOM_BPM_LOG) $(FILOBASS_BPM_LOG)
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "MAESTRO tempo diag" --estimate-field backend_raw --confidence-field backend_confidence --fallback-only-field phase_confidence --tolerance "$(BPM_DIAG_TOLERANCE)" --details-min-confidence "$(LIVE_BTT_DETAILS_MIN_CONFIDENCE)" --details-max-confidence "$(LIVE_BTT_DETAILS_MAX_CONFIDENCE)" "$(BALLROOM_BPM_LOG)"
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "MAESTRO tempo diag" --estimate-field backend_raw --confidence-field backend_confidence --fallback-only-field phase_confidence --tolerance "$(BPM_DIAG_TOLERANCE)" --details-min-confidence "$(LIVE_BTT_DETAILS_MIN_CONFIDENCE)" --details-max-confidence "$(LIVE_BTT_DETAILS_MAX_CONFIDENCE)" "$(FILOBASS_BPM_LOG)"

.PHONY: inspect-live-high-tempo-tracker
inspect-live-high-tempo-tracker: scripts/inspect_tempo_confidence_calibration.py $(BALLROOM_BPM_LOG) $(FILOBASS_BPM_LOG)
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "MAESTRO tempo diag" --estimate-field high_backend_raw --confidence-field high_backend_confidence --fallback-only-field phase_confidence --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BALLROOM_BPM_LOG)"
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "MAESTRO tempo diag" --estimate-field high_backend_raw --confidence-field high_backend_confidence --fallback-only-field phase_confidence --tolerance "$(BPM_DIAG_TOLERANCE)" "$(FILOBASS_BPM_LOG)"

inspect-beat-tracker-backends: scripts/inspect_beat_tracker_backends.py
	$(PYTHON) scripts/inspect_beat_tracker_backends.py

analyze-bpm-diagnostics: analyze-egmd-bpm

test-core-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) test_core_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) test-visualizer-renderer test-analyzer-internal test-analyzer-smoke test-analyzer-cases test-analyzer-midi-ranges test-analyzer-urmp test-analyzer-musicnet test-analyzer-multtipop test-analyzer-guitarset test-analyzer-maestro test-analyzer-egmd test-pcm-spectral-cache test-pcm-tempo-engine-context test-analyzer-sample-rates test-analyzer-input-safety

ANALYSIS_SCRIPT_TEST_TARGETS := inspect-real-dataset-catalog inspect-real-goal-coverage test-musicnet-remote test-medleydb-inspector test-medleydb-prepare test-musdb-inspector test-slakh-inspector test-slakh-prepare test-choralsynth-inspector test-choralsynth-prepare test-cocochorales-inspector test-cocochorales-prepare test-synthsod-remote test-synthsod-archive-extract test-synthsod-inspector test-synthsod-prepare test-polyvocal-inspector test-polyvocal-prepare test-prepared-multitrack-inspector test-prepared-multitrack-prepare test-multtipop-inspector test-spheres-inspector test-guitarset-inspector test-urmp-inspector test-drum-sample-prepare test-hf-drum-kit-prepare test-idmt-drums-prepare test-mdb-drums-prepare test-star-drums-prepare test-medley-solos-prepare test-maps-piano-prepare test-bach10-mf0-synth-prepare test-instrument-sample-attribute-summary test-instrument-sample-owner-buckets test-filter-instrument-attribute-rows test-filter-drum-attribute-rows test-instrument-owner-patterns test-refresh-analyzer-detected-attribute-rows test-print-analyzer-detected-attributes test-analyzer-pattern-report test-measure-analyzer-patterns-target test-build-sharded-tsv test-drum-sample-shard-check test-egmd-shard-check test-maestro-shard-check test-instrument-family-shard-check test-musicnet-shard-check test-real-note-full-mix-shard-check test-real-note-sample-shard-check test-guitarset-shard-check test-philharmonia-prepare test-good-sounds-prepare test-iowa-piano-prepare test-iowa-zip-prepare test-idmt-bass-lines-prepare test-idmt-guitar-prepare test-tinysol-prepare test-vocadito-prepare test-vocalset-prepare test-guitar-fretboard-note-prepare test-guitar-techs-prepare test-guitar-techs-chord-prepare test-guitar-chord-mix-prepare test-gaps-guitar-prepare test-guitarset-miss-analysis test-guitarset-attribute-summary test-guitarset-attribute-buckets test-guitarset-attribute-patterns test-guitar-chord-recovery-analysis test-guitar-primary-order-analysis test-guitar-chord-extra-components-analysis test-real-note-miss-analysis test-real-note-attribute-summary test-real-note-attribute-buckets test-real-note-attribute-patterns test-real-note-attribute-rule test-real-note-display-shadow-eval test-egmd-miss-analysis test-egmd-drum-attribute-summary test-egmd-drum-recovery-eval test-drum-debug-row-analysis test-drum-primary-analysis test-drum-gate-matrix-summary test-drum-active-threshold-simulation test-drum-active-false-summary test-drum-active-false-patterns test-real-goal-script android-check
ANALYSIS_SCRIPT_TEST_TARGETS += test-drum-rule-flag-summary
ANALYSIS_SCRIPT_TEST_TARGETS += test-inspect-vocal-exact-note-cross-corpus
ANALYSIS_SCRIPT_TEST_TARGETS += test-maps-piano-attribute-summary
ANALYSIS_SCRIPT_TEST_TARGETS += test-compare-drum-gate-summaries
ANALYSIS_SCRIPT_TEST_TARGETS += test-real-note-octave-display-aliases
ANALYSIS_SCRIPT_TEST_TARGETS += test-real-note-vocal-display-fallback-eval
ANALYSIS_SCRIPT_TEST_TARGETS += test-detector-route-report-summary
ANALYSIS_SCRIPT_TEST_TARGETS += test-drum-sample-skip-patterns
