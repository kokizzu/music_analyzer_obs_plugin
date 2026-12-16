
summarize-idmt-drums-results:
	python3 scripts/summarize_idmt_drums_results.py
inspect-analyzer-case-hihat-regression:
	python3 scripts/inspect_analyzer_case_hihat_regression.py
wait-analyzer-cases-process:
	python3 scripts/wait_analyzer_cases_process.py
report-analyzer-cases-process:
	python3 scripts/report_analyzer_cases_process.py
plan-stop-duplicate-analyzer-cases:
	python3 scripts/manage_duplicate_analyzer_cases.py plan

apply-stop-duplicate-analyzer-cases:
	python3 scripts/manage_duplicate_analyzer_cases.py apply
test-analyzer-hihat-regression: build/analyzer_test.o build/analyzer_input_mode_test.o build/analyzer_window_test.o
	/bin/sh scripts/run_analyzer_hihat_regression.sh
inspect-drum-transient-gate:
	python3 scripts/inspect_drum_transient_gate.py
inspect-mdb-hihat-trigger-evidence:
	python3 scripts/inspect_mdb_hihat_trigger_evidence.py
inspect-analyzer-test-object-rule:
	python3 scripts/inspect_analyzer_test_object_rule.py
test-analyzer-cases-logged:
	python3 scripts/run_analyzer_cases_logged.py

summarize-analyzer-cases-log:
	python3 scripts/summarize_analyzer_cases_log.py
list-real-note-test-targets:
	python3 scripts/list_real_note_test_targets.py
inspect-analyzer-cases-main:
	python3 scripts/inspect_analyzer_cases_main.py
summarize-hf-ride-primary-misses:
	python3 scripts/summarize_hf_ride_primary_misses.py
inspect-drum-sample-verbose-controls:
	python3 scripts/inspect_drum_sample_verbose_controls.py

print-drum-sample-verbose-controls:
	python3 scripts/print_drum_sample_verbose_controls.py

inspect-drum-sample-verbose-output:
	python3 scripts/inspect_drum_sample_verbose_output.py

inspect-hf-drum-kit-target:
	python3 scripts/inspect_make_target.py

report-hf-ride-primary-attributes: build/hf_drum_kit_primary_attribute_rows_ride.tsv
	python3 scripts/report_hf_ride_primary_attributes.py

inspect-primary-drum-arbitration:
	python3 scripts/inspect_primary_drum_arbitration.py

inspect-hihat-ride-arbitration:
	python3 scripts/inspect_hihat_ride_arbitration.py

evaluate-hihat-ride-primary-recovery: build/hf_drum_kit_primary_attribute_rows_ride.tsv build/hf_drum_kit_primary_attribute_rows_hihat.tsv
	python3 scripts/evaluate_hihat_ride_primary_recovery.py

report-hf-drum-test-status:
	python3 scripts/report_hf_drum_test_status.py

report-hf-snare-ride-hihat-collisions: build/hf_drum_kit_primary_attribute_rows_snare.tsv
	python3 scripts/report_hf_snare_ride_hihat_collisions.py

verify-drum-regression-targets:
	python3 scripts/verify_drum_regression_targets.py

test-drum-regressions-parallel: verify-drum-regression-targets
	python3 scripts/run_drum_regressions_parallel.py

report-drum-regression-logs:
	python3 scripts/report_drum_regression_logs.py

report-drum-test-controls:
	python3 scripts/report_drum_test_controls.py

report-external-fixture-links:
	python3 scripts/report_external_fixture_links.py

profile-drum-primary-confusions: build/analyzer_drum_samples
	python3 scripts/profile_drum_primary_confusions.py

profile-drum-primary-confusions-hihat: build/analyzer_drum_samples
	DRUM_PROFILE_CATEGORY=hihat python3 scripts/profile_drum_primary_confusions.py

profile-drum-primary-confusions-snare: build/analyzer_drum_samples
	DRUM_PROFILE_CATEGORY=snare python3 scripts/profile_drum_primary_confusions.py

profile-drum-primary-confusions-ride: build/analyzer_drum_samples
	DRUM_PROFILE_CATEGORY=ride python3 scripts/profile_drum_primary_confusions.py

test-drum-tom-primary-regression: build/analyzer_drum_samples
	python3 scripts/test_drum_tom_primary_regression.py

report-drum-tom-body-snare-tie-tom: build/analyzer_drum_samples
	DRUM_RULE_HIT_CATEGORY=tom python3 scripts/report_drum_rule_hits.py

report-drum-tom-body-snare-tie-snare: build/analyzer_drum_samples
	DRUM_RULE_HIT_CATEGORY=snare python3 scripts/report_drum_rule_hits.py

report-drum-classifier-source: scripts/report_drum_classifier_source.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	python3 scripts/report_drum_classifier_source.py

report-spread-rim-ride-hihat-collisions: build/drum_spread_exact_attribute_rows_rim.tsv
	python3 scripts/report_spread_rim_ride_hihat_collisions.py

report-spread-drum-shards:
	python3 scripts/report_spread_drum_shards.py

inspect-complex-real-timbres:
	python3 scripts/inspect_complex_real_timbres.py

list-ready-real-audio-evidence:
	python3 scripts/list_ready_real_audio_evidence.py

summarize-gaps-guitar-attributes:
	python3 scripts/summarize_gaps_guitar_attributes.py

inspect-caged-root-regression:
	python3 scripts/inspect_caged_root_regression.py

inspect-analyzer-hihat-regression-test:
	python3 scripts/inspect_analyzer_hihat_regression_test.py

inspect-analyzer-caged-root-runtime: build/analyzer_test.o build/analyzer_input_mode_test.o build/analyzer_window_test.o tests/analyzer_caged_root_regression.cpp scripts/run_analyzer_caged_root_regression.sh
	sh scripts/run_analyzer_caged_root_regression.sh

inspect-analysis-snapshot:
	python3 scripts/inspect_analysis_snapshot.py

inspect-chord-template-ranking:
	python3 scripts/inspect_chord_template_ranking.py

inspect-global-chord-path:
	python3 scripts/inspect_global_chord_path.py

inspect-global-chord-tracking:
	python3 scripts/inspect_global_chord_tracking.py

inspect-mixed-global-display-chord:
	python3 scripts/inspect_mixed_global_display_chord.py

inspect-stronger-chord:
	python3 scripts/inspect_stronger_chord.py

inspect-global-chroma-construction:
	python3 scripts/inspect_global_chroma_construction.py

plan-stage-verified-drum-changes:
	python3 scripts/plan_stage_verified_drum_changes.py

list-idmt-drum-evidence:
	python3 scripts/list_idmt_drum_evidence.py

summarize-idmt-hihat-attributes:
	python3 scripts/summarize_idmt_hihat_attributes.py

evaluate-idmt-hihat-recovery:
	python3 scripts/evaluate_idmt_hihat_recovery.py
.PHONY: inspect-idmt-hihat-suppression
inspect-idmt-hihat-suppression:
	python3 scripts/inspect_idmt_hihat_suppression.py
.PHONY: evaluate-gaps-guitar-misses
evaluate-gaps-guitar-misses:
	python3 scripts/evaluate_gaps_guitar_misses.py
.PHONY: inspect-make-targets
inspect-make-targets:
	python3 scripts/inspect_make_targets.py
.PHONY: inspect-vocal-make-targets
inspect-vocal-make-targets:
	python3 scripts/inspect_make_targets.py vocal
.PHONY: report-vocalset-test-state
report-vocalset-test-state:
	python3 scripts/report_vocalset_test_state.py
.PHONY: wait-vocalset-test-state
wait-vocalset-test-state:
	python3 scripts/wait_vocalset_test_state.py
.PHONY: inspect-guitar-chord-primary-promotion
inspect-guitar-chord-primary-promotion:
	python3 scripts/inspect_guitar_chord_primary_promotion.py
.PHONY: inspect-guitar-extension-promotion-core
inspect-guitar-extension-promotion-core:
	$(PYTHON) scripts/inspect_source_range.py src/analyzer.cpp 18670 18870
.PHONY: report-analyzer-build-state
report-analyzer-build-state:
	python3 scripts/report_analyzer_build_state.py
.PHONY: test-gaps-guitar-full-primary-display
test-gaps-guitar-full-primary-display: analyze-gaps-guitar-full-attributes
	python3 tests/check_gaps_guitar_primary_display.py build/gaps_guitar_full_attributes.tsv 177
.PHONY: summarize-real-audio-fixture-coverage
summarize-real-audio-fixture-coverage:
	python3 scripts/summarize_real_audio_fixture_coverage.py
.PHONY: inspect-fret-zealot-current
inspect-fret-zealot-current:
	python3 scripts/inspect_fret_zealot_current.py

.PHONY: inspect-real-audio-targets
inspect-real-audio-targets:
	python3 scripts/inspect_make_target_name.py summarize-real-audio-fixture-coverage list-ready-real-audio-evidence

.PHONY: list-real-note-corpus-targets
list-real-note-corpus-targets:
	python3 scripts/list_make_targets_matching.py bass piano vocal real-note musicnet maestro maps iowa urmp

.PHONY: audit-high-bass-ownership
audit-high-bass-ownership:
	python3 scripts/audit_high_bass_ownership.py

.PHONY: inspect-bass-recovery-source
inspect-bass-recovery-source:
	python3 scripts/inspect_bass_recovery_source.py

.PHONY: inspect-other-display-source
inspect-other-display-source:
	python3 scripts/inspect_other_display_source.py
.PHONY: inspect-fret-zealot-scale
inspect-fret-zealot-scale:
	python3 scripts/diagnose_fret_zealot_scale.py

.PHONY: test-fret-zealot-scale-reconciliation
test-fret-zealot-scale-reconciliation:
	python3 tests/check_fret_zealot_scale_reconciliation.py

.PHONY: summarize-melodic-drum-false-positives
summarize-melodic-drum-false-positives:
	python3 scripts/summarize_melodic_drum_false_positives.py build/real_note_full_mix_attributes.tsv

summarize-real-note-row-confusion:
	python3 scripts/summarize_real_note_row_confusion.py build/real_note_full_mix_attributes.tsv

inspect-note-owner-classifier:
	python3 scripts/inspect_note_owner_classifier.py

inspect-guitar-octave-shadow:
	python3 scripts/inspect_guitar_octave_shadow.py

inspect-analyzer-case-hihat-decay:
	python3 scripts/inspect_analyzer_case_context.py 'OBS hihat decay guard'

inspect-analyzer-case-distorted-guitar-chord:
	python3 scripts/inspect_analyzer_case_context.py 'complex real timbre distorted guitar chord'

inspect-chord-dim-alias:
	python3 scripts/inspect_chord_dim_alias.py

list-analyzer-test-targets:
	python3 scripts/list_analyzer_test_targets.py

.PHONY: inspect-fret-zealot-sync
inspect-fret-zealot-sync:
	python3 scripts/inspect_fret_zealot_sync.py
