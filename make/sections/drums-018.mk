

test-real-note-octave-display-aliases: tests/test_measure_real_note_octave_display_aliases.py scripts/measure_real_note_octave_display_aliases.py
	$(PYTHON) tests/test_measure_real_note_octave_display_aliases.py

test-sample-manifest-summary: tests/test_summarize_sample_manifests.py scripts/summarize_sample_manifests.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) test_sample_manifest_summary $(PYTHON) tests/test_summarize_sample_manifests.py

test-instrument-sample-attribute-summary: tests/test_summarize_instrument_sample_attributes.py scripts/summarize_instrument_sample_attributes.py
	$(PYTHON) tests/test_summarize_instrument_sample_attributes.py

test-instrument-sample-owner-buckets: tests/test_inspect_instrument_sample_owner_buckets.py scripts/inspect_instrument_sample_owner_buckets.py
	$(PYTHON) tests/test_inspect_instrument_sample_owner_buckets.py

test-filter-instrument-attribute-rows: tests/test_filter_instrument_attribute_rows.py scripts/filter_instrument_attribute_rows.py
	$(PYTHON) tests/test_filter_instrument_attribute_rows.py

test-filter-drum-attribute-rows: tests/test_filter_drum_attribute_rows.py scripts/filter_drum_attribute_rows.py
	$(PYTHON) tests/test_filter_drum_attribute_rows.py

test-instrument-owner-patterns: tests/test_find_instrument_owner_patterns.py scripts/find_instrument_owner_patterns.py
	$(PYTHON) tests/test_find_instrument_owner_patterns.py

test-refresh-analyzer-detected-attribute-rows: tests/test_refresh_analyzer_detected_attribute_rows.py scripts/refresh_analyzer_detected_attribute_rows.py
	$(PYTHON) tests/test_refresh_analyzer_detected_attribute_rows.py

test-print-analyzer-detected-attributes: tests/test_print_analyzer_detected_attributes.py scripts/print_analyzer_detected_attributes.py
	$(PYTHON) tests/test_print_analyzer_detected_attributes.py

test-analyzer-pattern-report: tests/test_report_analyzer_attribute_patterns.py scripts/report_analyzer_attribute_patterns.py
	$(PYTHON) tests/test_report_analyzer_attribute_patterns.py

test-detector-route-report-summary: tests/test_summarize_detector_route_report.py scripts/summarize_detector_route_report.py
	$(PYTHON) tests/test_summarize_detector_route_report.py

test-measure-analyzer-patterns-target: tests/test_measure_analyzer_patterns_makefile.py Makefile
	$(PYTHON) tests/test_measure_analyzer_patterns_makefile.py

test-build-sharded-tsv: tests/test_build_sharded_tsv.py scripts/build_sharded_tsv.sh
	$(PYTHON) tests/test_build_sharded_tsv.py

test-egmd-miss-analysis: tests/test_analyze_egmd_misses.py scripts/analyze_egmd_misses.py
	$(PYTHON) tests/test_analyze_egmd_misses.py

test-egmd-drum-attribute-summary: tests/test_summarize_egmd_drum_attributes.py scripts/summarize_egmd_drum_attributes.py
	$(PYTHON) tests/test_summarize_egmd_drum_attributes.py

.PHONY: test-egmd-drum-recovery-eval evaluate-mdb-drum-recovery evaluate-star-drum-recovery
test-egmd-drum-recovery-eval: tests/test_evaluate_egmd_drum_recovery.py scripts/evaluate_egmd_drum_recovery.py scripts/summarize_egmd_drum_attributes.py
	$(PYTHON) tests/test_evaluate_egmd_drum_recovery.py

.PHONY: test-search-egmd-false-positive-caps
test-search-egmd-false-positive-caps: tests/test_search_egmd_false_positive_caps.py scripts/search_egmd_false_positive_caps.py scripts/evaluate_egmd_drum_recovery.py
	$(PYTHON) tests/test_search_egmd_false_positive_caps.py

evaluate-mdb-drum-recovery: analyze-mdb-drums-misses scripts/evaluate_egmd_drum_recovery.py scripts/summarize_egmd_drum_attributes.py
	$(PYTHON) scripts/evaluate_egmd_drum_recovery.py "$(MDB_DRUMS_MISS_LOG)" $(DRUM_RECOVERY_ARGS)

evaluate-star-drum-recovery: analyze-star-drums-misses scripts/evaluate_egmd_drum_recovery.py scripts/summarize_egmd_drum_attributes.py
	$(PYTHON) scripts/evaluate_egmd_drum_recovery.py "$(STAR_DRUMS_MISS_LOG)" $(DRUM_RECOVERY_ARGS)

test-drum-debug-row-analysis: tests/test_analyze_drum_debug_rows.py scripts/analyze_drum_debug_rows.py
	$(PYTHON) tests/test_analyze_drum_debug_rows.py

test-drum-primary-analysis: tests/test_analyze_drum_primary_debug.py tests/test_evaluate_drum_rule_grid.py tests/test_evaluate_drum_tom_bleed_caps.py tests/test_find_drum_attribute_patterns.py scripts/analyze_drum_primary_debug.py scripts/evaluate_drum_rule_grid.py scripts/evaluate_drum_tom_bleed_caps.py scripts/find_drum_attribute_patterns.py
	$(PYTHON) tests/test_analyze_drum_primary_debug.py
	$(PYTHON) tests/test_evaluate_drum_rule_grid.py
	$(PYTHON) tests/test_evaluate_drum_tom_bleed_caps.py
	$(PYTHON) tests/test_find_drum_attribute_patterns.py

test-drum-gate-matrix-summary: tests/test_summarize_drum_gate_matrix.py scripts/summarize_drum_gate_matrix.py
	$(PYTHON) tests/test_summarize_drum_gate_matrix.py

test-compare-drum-primary-scores: tests/test_compare_drum_primary_scores.py scripts/compare_drum_primary_scores.py
	$(PYTHON) tests/test_compare_drum_primary_scores.py

test-compare-drum-gate-summaries: tests/test_compare_drum_gate_summaries.py scripts/compare_drum_gate_summaries.py
	$(PYTHON) tests/test_compare_drum_gate_summaries.py

test-drum-active-threshold-simulation: tests/test_simulate_drum_active_thresholds.py scripts/simulate_drum_active_thresholds.py
	$(PYTHON) tests/test_simulate_drum_active_thresholds.py

test-drum-active-false-summary: tests/test_summarize_drum_active_false_rows.py scripts/summarize_drum_active_false_rows.py
	$(PYTHON) tests/test_summarize_drum_active_false_rows.py

test-drum-rule-flag-summary: tests/test_summarize_drum_rule_flags.py scripts/summarize_drum_rule_flags.py
	$(PYTHON) tests/test_summarize_drum_rule_flags.py

test-drum-active-false-patterns: tests/test_find_drum_active_false_patterns.py scripts/find_drum_active_false_patterns.py
	$(PYTHON) tests/test_find_drum_active_false_patterns.py

test-real-goal-script: tests/test_run_real_goal_gate.py tests/run_real_goal_gate.py
	$(PYTHON) tests/test_run_real_goal_gate.py

prepare-real-goal-fixtures-parallel: $(URMP_FIXTURE_ARCHIVE) tests/generate_musicnet_fixture.py tests/generate_medleydb_fixture.py tests/generate_musdb_fixture.py tests/generate_slakh_fixture.py tests/generate_choralsynth_fixture.py tests/generate_cocochorales_fixture.py tests/generate_synthsod_fixture.py tests/generate_polyvocal_fixture.py tests/generate_prepared_multitrack_fixture.py tests/generate_multtipop_fixture.py tests/generate_spheres_fixture.py tests/generate_guitarset_fixture.py tests/generate_maestro_fixture.py tests/generate_egmd_fixture.py scripts/run_with_duration.sh | $(BUILD_DIR)
	rm -rf $(REAL_GOAL_FIXTURE_DIR)
	mkdir -p $(REAL_GOAL_FIXTURE_DIR)
	+$(RUN_WITH_DURATION) real_goal_fixture_generation_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(REAL_GOAL_FIXTURE_PREP_TARGETS)

prepare-real-goal-urmp-fixture: $(URMP_FIXTURE_ARCHIVE) | $(BUILD_DIR)
	$(TAR) -xzf $(URMP_FIXTURE_ARCHIVE) -C $(REAL_GOAL_FIXTURE_DIR)
	+$(MAKE) decode-urmp-fixture URMP_FIXTURE_DIR=$(REAL_GOAL_URMP_FIXTURE_DIR)

prepare-real-goal-musicnet-fixture: tests/generate_musicnet_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_musicnet_fixture.py $(REAL_GOAL_MUSICNET_FIXTURE_DIR)

prepare-real-goal-medleydb-fixture: tests/generate_medleydb_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_medleydb_fixture.py $(REAL_GOAL_MEDLEYDB_FIXTURE_DIR)

prepare-real-goal-musdb-fixture: tests/generate_musdb_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_musdb_fixture.py $(REAL_GOAL_MUSDB_FIXTURE_DIR)

prepare-real-goal-slakh-fixture: tests/generate_slakh_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_slakh_fixture.py $(REAL_GOAL_SLAKH_FIXTURE_DIR)

prepare-real-goal-choralsynth-fixture: tests/generate_choralsynth_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_choralsynth_fixture.py $(REAL_GOAL_CHORALSYNTH_FIXTURE_DIR)

prepare-real-goal-cocochorales-fixture: tests/generate_cocochorales_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_cocochorales_fixture.py $(REAL_GOAL_COCOCHORALES_FIXTURE_DIR)

prepare-real-goal-synthsod-fixture: tests/generate_synthsod_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_synthsod_fixture.py $(REAL_GOAL_SYNTHSOD_FIXTURE_DIR)

prepare-real-goal-polyvocal-fixture: tests/generate_polyvocal_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_polyvocal_fixture.py $(REAL_GOAL_POLYVOCAL_FIXTURE_DIR)

prepare-real-goal-prepared-multitrack-fixture: tests/generate_prepared_multitrack_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_prepared_multitrack_fixture.py $(REAL_GOAL_PREPARED_MULTITRACK_FIXTURE_DIR)

prepare-real-goal-multtipop-fixture: tests/generate_multtipop_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_multtipop_fixture.py $(REAL_GOAL_MULTTIPOP_FIXTURE_DIR) --with-audio

prepare-real-goal-spheres-fixture: tests/generate_spheres_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_spheres_fixture.py $(REAL_GOAL_SPHERES_FIXTURE_DIR)

prepare-real-goal-guitarset-fixture: tests/generate_guitarset_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_guitarset_fixture.py $(REAL_GOAL_GUITARSET_FIXTURE_DIR)

prepare-real-goal-maestro-fixture: tests/generate_maestro_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_maestro_fixture.py $(REAL_GOAL_MAESTRO_FIXTURE_DIR)
