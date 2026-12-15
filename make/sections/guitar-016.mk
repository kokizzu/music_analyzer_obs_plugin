

analyze-detector-improvement-routes: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) detector_improvement_routes_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS="$(DETECTOR_REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS)" REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS="$(DETECTOR_REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS)" $(DETECTOR_IMPROVEMENT_ROUTE_SCAN_TARGETS)

detector-improvement-route-report: $(DETECTOR_IMPROVEMENT_ROUTE_REPORT)
	@printf '%s\n' "detector improvement route report: $(DETECTOR_IMPROVEMENT_ROUTE_REPORT)"

detector-improvement-route-report-refresh: FORCE
	+$(MAKE) --always-make $(DETECTOR_IMPROVEMENT_ROUTE_REPORT)
	@printf '%s\n' "detector improvement route report: $(DETECTOR_IMPROVEMENT_ROUTE_REPORT)"

$(DETECTOR_IMPROVEMENT_ROUTE_REPORT): Makefile src/analyzer.cpp src/analyzer.hpp tests/analyzer_guitarset.cpp tests/analyzer_real_note_samples.cpp tests/analyzer_instrument_samples.cpp tests/analyzer_drum_samples.cpp scripts/run_with_duration.sh scripts/find_real_note_attribute_patterns.py scripts/find_guitarset_attribute_patterns.py scripts/inspect_guitarset_attribute_buckets.py scripts/evaluate_real_note_display_shadow.py scripts/evaluate_real_note_vocal_display_fallback.py scripts/find_instrument_owner_patterns.py scripts/find_drum_attribute_patterns.py | $(BUILD_DIR)
	+@tmp="$@.$$$$.tmp"; $(RUN_WITH_DURATION) detector_improvement_routes_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS="$(DETECTOR_REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS)" REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS="$(DETECTOR_REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS)" $(DETECTOR_IMPROVEMENT_ROUTE_SCAN_TARGETS) > "$$tmp" 2>&1; status="$$?"; if [ "$$status" -eq 0 ]; then mv "$$tmp" "$@"; tail -n 1 "$@"; else cat "$$tmp"; exit "$$status"; fi

detector-improvement-route-summary: $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)
	@printf '%s\n' "detector improvement route summary: $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)"

detector-improvement-route-summary-cached:
	@test -f "$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)" || { printf '%s\n' "missing $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY); run make detector-improvement-route-summary-refresh"; exit 2; }
	@cat "$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)"

# Reformat an already measured scan without rebuilding its expensive audio-analysis prerequisites.
detector-improvement-route-summary-from-cached-report: scripts/summarize_detector_route_report.py
	@test -s "$(DETECTOR_IMPROVEMENT_ROUTE_REPORT)" || { printf '%s\n' "missing $(DETECTOR_IMPROVEMENT_ROUTE_REPORT); run make detector-improvement-route-report first"; exit 2; }
	@tmp="$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY).$$$$.tmp"; $(PYTHON) scripts/summarize_detector_route_report.py "$(DETECTOR_IMPROVEMENT_ROUTE_REPORT)" $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY_ARGS) > "$$tmp" && mv "$$tmp" "$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)" && cat "$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)"

detector-improvement-route-summary-refresh: FORCE
	+$(MAKE) --always-make $(DETECTOR_IMPROVEMENT_ROUTE_REPORT)
	+$(MAKE) --always-make $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)
	@printf '%s\n' "detector improvement route summary: $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY)"

$(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY): $(DETECTOR_IMPROVEMENT_ROUTE_REPORT) scripts/summarize_detector_route_report.py | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; $(PYTHON) scripts/summarize_detector_route_report.py "$(DETECTOR_IMPROVEMENT_ROUTE_REPORT)" $(DETECTOR_IMPROVEMENT_ROUTE_SUMMARY_ARGS) > "$$tmp" && mv "$$tmp" "$@" && cat "$@"

analyze-detector-improvements-full: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) detector_improvements_full_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) detector-improvement-samples-full detector-improvement-patterns-full

detector-improvement-audit: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) detector_improvement_audit_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(DETECTOR_IMPROVEMENT_AUDIT_TARGETS)

detector-improvement-audit-cached: detector-improvement-route-summary-cached detector-improvement-audit-report-cached
	@true

detector-improvement-status-cached: detector-improvement-coverage-cached detector-improvement-audit-cached
	@true

detector-improvement-audit-report: $(DETECTOR_IMPROVEMENT_AUDIT_REPORT)
	@printf '%s\n' "detector improvement audit report: $(DETECTOR_IMPROVEMENT_AUDIT_REPORT)"

detector-improvement-audit-report-cached:
	@test -f "$(DETECTOR_IMPROVEMENT_AUDIT_REPORT)" || { printf '%s\n' "missing $(DETECTOR_IMPROVEMENT_AUDIT_REPORT); run make detector-improvement-audit-report"; exit 2; }
	@tail -n "$(DETECTOR_IMPROVEMENT_AUDIT_TAIL_LINES)" "$(DETECTOR_IMPROVEMENT_AUDIT_REPORT)"
	@printf '%s\n' "detector improvement audit report: $(DETECTOR_IMPROVEMENT_AUDIT_REPORT)"

$(DETECTOR_IMPROVEMENT_AUDIT_REPORT): FORCE Makefile scripts/run_with_duration.sh scripts/summarize_detector_route_report.py scripts/find_real_note_attribute_patterns.py scripts/evaluate_real_note_display_shadow.py scripts/find_drum_attribute_patterns.py scripts/find_drum_active_false_patterns.py | $(BUILD_DIR)
	+@tmp="$@.$$$$.tmp"; $(RUN_WITH_DURATION) detector_improvement_audit_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(DETECTOR_IMPROVEMENT_AUDIT_TARGETS) > "$$tmp" 2>&1; status="$$?"; if [ "$$status" -eq 0 ]; then mv "$$tmp" "$@"; tail -n "$(DETECTOR_IMPROVEMENT_AUDIT_TAIL_LINES)" "$@"; else cat "$$tmp"; exit "$$status"; fi

test-midi-ranges: $(BUILD_DIR)/analyzer_midi_ranges scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_midi_ranges $(BUILD_DIR)/analyzer_midi_ranges

test-fret-control: $(BUILD_DIR)/fret_control_tests scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) fret_control_tests $(BUILD_DIR)/fret_control_tests

test-visualizer-renderer: $(BUILD_DIR)/visualizer_renderer_tests scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) visualizer_renderer_tests $(BUILD_DIR)/visualizer_renderer_tests

test-beat-this-sidecar-client: $(BUILD_DIR)/beat_this_sidecar_client_tests tests/fake_beat_this_sidecar.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) beat_this_sidecar_client_tests $(BUILD_DIR)/beat_this_sidecar_client_tests "$(CURDIR)/tests/fake_beat_this_sidecar.py"

test-analyzer-smoke: $(BUILD_DIR)/analyzer_smoke scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_smoke $(BUILD_DIR)/analyzer_smoke

.PHONY: measure-analyzer-allocations
measure-analyzer-allocations: $(BUILD_DIR)/analyzer_allocation_profile scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_allocation_profile $(BUILD_DIR)/analyzer_allocation_profile

.PHONY: test-pcm-spectral-cache
test-pcm-spectral-cache: $(BUILD_DIR)/pcm_spectral_cache_tests scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) pcm_spectral_cache $(BUILD_DIR)/pcm_spectral_cache_tests

.PHONY: test-pcm-tempo-engine-context
test-pcm-tempo-engine-context: $(BUILD_DIR)/pcm_tempo_engine_context scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) pcm_tempo_engine_context $(BUILD_DIR)/pcm_tempo_engine_context

.PHONY: test-analyzer-sample-rates
test-analyzer-sample-rates: $(BUILD_DIR)/analyzer_sample_rates scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_sample_rates $(BUILD_DIR)/analyzer_sample_rates

.PHONY: test-analyzer-input-safety
test-analyzer-input-safety: $(BUILD_DIR)/analyzer_input_safety scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_input_safety $(BUILD_DIR)/analyzer_input_safety

test-analyzer-internal: $(BUILD_DIR)/analyzer_internal scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_internal $(BUILD_DIR)/analyzer_internal

test-analyzer-cases: $(BUILD_DIR)/analyzer_cases scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_cases $(BUILD_DIR)/analyzer_cases

.PHONY: test-analyzer-frontend-parity
test-analyzer-frontend-parity: $(BUILD_DIR)/analyzer_cases scripts/run_with_duration.sh
	MUSIC_ANALYZER_CASE_GROUP=frontend-parity $(RUN_WITH_DURATION) analyzer_frontend_parity $(BUILD_DIR)/analyzer_cases

test-analyzer-midi-ranges: $(BUILD_DIR)/analyzer_midi_ranges scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_midi_ranges $(BUILD_DIR)/analyzer_midi_ranges

test-analyzer-urmp: $(BUILD_DIR)/analyzer_urmp scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_urmp $(BUILD_DIR)/analyzer_urmp

test-analyzer-musicnet: $(BUILD_DIR)/analyzer_musicnet scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_musicnet $(BUILD_DIR)/analyzer_musicnet

test-analyzer-multtipop: $(BUILD_DIR)/analyzer_multtipop scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_multtipop $(BUILD_DIR)/analyzer_multtipop

test-analyzer-guitarset: $(BUILD_DIR)/analyzer_guitarset scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_guitarset $(BUILD_DIR)/analyzer_guitarset

test-analyzer-maestro: $(BUILD_DIR)/analyzer_maestro scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_maestro $(BUILD_DIR)/analyzer_maestro

test-analyzer-egmd: $(BUILD_DIR)/analyzer_egmd scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_egmd $(BUILD_DIR)/analyzer_egmd

.PHONY: start-agpt-guitar-preparation
start-agpt-guitar-preparation: scripts/start_agpt_guitar_prepare.sh scripts/prepare_agpt_guitar_samples.py
	$(SHELL) scripts/start_agpt_guitar_prepare.sh "$(CURDIR)/scripts/prepare_agpt_guitar_samples.py" "$(AGPT_GUITAR_EXTRACTED_DIR)" "$(AGPT_GUITAR_SAMPLE_DIR)" "$(AGPT_GUITAR_SAMPLE_LIMIT)" "$(AGPT_GUITAR_MIN_GUITAR)" "ffmpeg"

.PHONY: inspect-agpt-guitar-preparation
inspect-agpt-guitar-preparation: scripts/inspect_agpt_guitar_preparation.sh
	$(SHELL) scripts/inspect_agpt_guitar_preparation.sh "$(AGPT_GUITAR_SAMPLE_DIR)" "$(AGPT_GUITAR_MIN_GUITAR)"

.PHONY: start-agpt-guitar-evaluation
start-agpt-guitar-evaluation: scripts/start_agpt_guitar_evaluation.sh
	$(SHELL) scripts/start_agpt_guitar_evaluation.sh "$(MAKE)" "$(AGPT_GUITAR_SAMPLE_DIR)" "$(AGPT_GUITAR_MIN_GUITAR)"

.PHONY: stop-agpt-guitar-evaluation
stop-agpt-guitar-evaluation: scripts/stop_agpt_guitar_evaluation.sh
	$(SHELL) scripts/stop_agpt_guitar_evaluation.sh "$(AGPT_GUITAR_SAMPLE_DIR)"

.PHONY: summarize-agpt-guitar-evaluation
summarize-agpt-guitar-evaluation: scripts/summarize_agpt_guitar_evaluation.py
	@set -- $(wildcard $(BUILD_DIR)/real_note_agpt_guitar_shard_*.out); test "$$1" != "" || { printf '%s\n' "missing AG-PT shard outputs; run test-agpt-guitar-samples first"; exit 2; }; $(PYTHON) scripts/summarize_agpt_guitar_evaluation.py --output "$(AGPT_GUITAR_MEASUREMENT)" --minimum-samples "$(AGPT_GUITAR_MIN_GUITAR)" "$$@"
	@cat "$(AGPT_GUITAR_MEASUREMENT)"
