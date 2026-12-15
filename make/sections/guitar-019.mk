

.PHONY: inspect-fret-zealot-diff
inspect-fret-zealot-diff:
	python3 scripts/inspect_fret_zealot_diff.py

.PHONY: test-fret-zealot-auto-root-guard
test-fret-zealot-auto-root-guard:
	python3 tests/check_fret_zealot_auto_root_guard.py

.PHONY: list-android-targets
list-android-targets:
	python3 scripts/list_android_targets.py

.PHONY: inspect-android-project-guard
inspect-android-project-guard:
	python3 scripts/inspect_android_project_guard.py

.PHONY: inspect-guitar-chord-mix-shards
inspect-guitar-chord-mix-shards:
	python3 scripts/inspect_guitar_chord_mix_shards.py

.PHONY: inspect-guitarset-primary-measurement
inspect-guitarset-primary-measurement:
	python3 scripts/inspect_guitarset_primary_measurement.py

.PHONY: debug-guitar-chord-primary-misses
debug-guitar-chord-primary-misses:
	python3 scripts/debug_guitar_chord_primary_misses.py

.PHONY: collect-guitar-chord-primary-attributes
collect-guitar-chord-primary-attributes:
	python3 scripts/collect_guitar_chord_primary_attributes.py

.PHONY: summarize-guitar-chord-primary-attributes
summarize-guitar-chord-primary-attributes:
	python3 scripts/summarize_guitar_chord_primary_attributes.py

.PHONY: inspect-chord-ranking
inspect-chord-ranking: scripts/inspect_chord_ranking.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	python3 scripts/inspect_chord_ranking.py

.PHONY: inspect-chord-alias-order
inspect-chord-alias-order: scripts/inspect_chord_alias_order.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	python3 scripts/inspect_chord_alias_order.py

.PHONY: inspect-guitar-primary-promotion
inspect-guitar-primary-promotion: scripts/inspect_guitar_primary_promotion.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	python3 scripts/inspect_guitar_primary_promotion.py

inspect-real-note-piano-guitar-attributes:
	python3 scripts/inspect_real_note_sample_attributes.py keyboard_electronic_078-042-025

.PHONY: inspect-hihat-detector
inspect-hihat-detector:
	python3 scripts/diagnose_hihat_detector.py

.PHONY: inspect-real-note-full-mix-replay
inspect-real-note-full-mix-replay:
	python3 scripts/diagnose_real_note_full_mix.py

.PHONY: inspect-drum-fixture-debug
inspect-drum-fixture-debug:
	python3 scripts/diagnose_drum_fixture_debug.py

.PHONY: debug-hf-hihat-fixtures
debug-hf-hihat-fixtures:
	sh scripts/run_hihat_fixture_debug.sh

.PHONY: debug-real-note-hihat-false-positives
debug-real-note-hihat-false-positives:
	sh scripts/run_real_note_hihat_false_debug.sh

.PHONY: test-hihat-early-recovery-guard
test-hihat-early-recovery-guard:
	python3 tests/check_hihat_early_recovery_guard.py

test-tonal-hihat-regressions: build/analyzer_real_note_samples
	python3 tests/check_tonal_hihat_regressions.py

inspect-hihat-early-recovery-guard:
	python3 scripts/inspect_hihat_early_recovery_guard.py

inspect-hihat-recovery-change:
	python3 scripts/inspect_hihat_recovery_change.py

.PHONY: summarize-real-note-full-mix-shards
summarize-real-note-full-mix-shards:
	python3 scripts/summarize_real_note_full_mix_shards.py

.PHONY: debug-real-note-top-hihat-brass
debug-real-note-top-hihat-brass:
	sh scripts/run_real_note_sample_debug.sh brass_acoustic_059-043-075

debug-real-note-top-hihat-brass-016:
	sh scripts/run_real_note_sample_debug.sh brass_acoustic_016-082-100

debug-real-note-top-hihat-brass-016-mid:
	sh scripts/run_real_note_sample_debug.sh brass_acoustic_016-069-100

debug-real-note-piano-guitar-confusion:
	sh scripts/run_real_note_sample_debug.sh keyboard_electronic_078-042-025
inspect-guitar-chord-callsite:
	python3 scripts/inspect_guitar_chord_callsite.py

inspect-guitar-chord-finalization:
	python3 scripts/inspect_guitar_chord_finalization.py

inspect-drum-score-arbitration:
	python3 scripts/inspect_drum_score_arbitration.py

inspect-synthetic-drum-case-context:
	python3 scripts/inspect_synthetic_drum_case_context.py

inspect-analyzer-cases-runner:
	python3 scripts/inspect_analyzer_cases_runner.py

test-analyzer-synthetic-drums: build/analyzer_cases
	env MUSIC_ANALYZER_CASE_GROUP=synthetic-drums build/analyzer_cases

inspect-snare-caps:
	python3 scripts/inspect_snare_caps.py

inspect-snare-debug-fields:
	python3 scripts/inspect_snare_debug_fields.py

inspect-git-scope:
	python3 scripts/inspect_git_scope.py

plan-verified-guitar-anchor-commit:
	python3 scripts/commit_verified_guitar_anchor.py plan

inspect-verified-guitar-anchor-stage:
	python3 scripts/commit_verified_guitar_anchor.py inspect

stage-verified-guitar-anchor-commit:
	python3 scripts/commit_verified_guitar_anchor.py stage

commit-verified-guitar-anchor:
	python3 scripts/commit_verified_guitar_anchor.py commit
.PHONY: diagnose-fret-zealot-partial-scale
diagnose-fret-zealot-partial-scale:
	python3 scripts/diagnose_fret_zealot_partial_scale.py
.PHONY: plan-stage-fret-zealot-batching
plan-stage-fret-zealot-batching:
	python3 scripts/plan_stage_fret_zealot_batching.py
.PHONY: commit-verified-fret-zealot-batching
commit-verified-fret-zealot-batching:
	python3 scripts/commit_verified_fret_zealot_batching.py
.PHONY: diagnose-upbeat-kick-suppression
diagnose-upbeat-kick-suppression:
	python3 scripts/diagnose_upbeat_kick_suppression.py
.PHONY: commit-verified-drum-recovery
commit-verified-drum-recovery:
	python3 scripts/commit_verified_drum_recovery.py
.PHONY: diagnose-guitar-extension-chords
diagnose-guitar-extension-chords:
	python3 scripts/diagnose_guitar_extension_chords.py
diagnose-fret-zealot-led-queue:
	python3 scripts/diagnose_fret_zealot_led_queue.py
commit-verified-fret-zealot-fallback:
	python3 scripts/commit_verified_fret_zealot_fallback.py
diagnose-guitar-extension-template-selection:
	python3 scripts/diagnose_guitar_extension_template_selection.py
test-guitar-caged-voicings:
	python3 scripts/run_analyzer_cases_guitar_caged.py
diagnose-analyzer-cases-runner:
	python3 scripts/diagnose_analyzer_cases_runner.py
test-extended-chords:
	python3 scripts/run_analyzer_cases_extended_chords.py
.PHONY: diagnose-fret-zealot-partial-updates
diagnose-fret-zealot-partial-updates: scripts/diagnose_fret_zealot_partial_updates.py
	python3 scripts/diagnose_fret_zealot_partial_updates.py
.PHONY: test-fret-zealot-batch-settle
test-fret-zealot-batch-settle: scripts/check_fret_zealot_batch_settle.py
	python3 scripts/check_fret_zealot_batch_settle.py
.PHONY: diagnose-android-fret-zealot-checks
diagnose-android-fret-zealot-checks: scripts/diagnose_android_fret_zealot_checks.py
	python3 scripts/diagnose_android_fret_zealot_checks.py
.PHONY: diagnose-fret-zealot-auto-sender
diagnose-fret-zealot-auto-sender: scripts/diagnose_fret_zealot_auto_sender.py
	python3 scripts/diagnose_fret_zealot_auto_sender.py
.PHONY: commit-fret-zealot-batch-pacing
commit-fret-zealot-batch-pacing: scripts/commit_verified_fret_zealot_batch_pacing.py
	python3 scripts/commit_verified_fret_zealot_batch_pacing.py
.PHONY: diagnose-guitar-residue-clear
diagnose-guitar-residue-clear: scripts/diagnose_guitar_residue_clear.py
	python3 scripts/diagnose_guitar_residue_clear.py
.PHONY: diagnose-extended-chord-test-diff
diagnose-extended-chord-test-diff: scripts/diagnose_extended_chord_test_diff.py
	python3 scripts/diagnose_extended_chord_test_diff.py
.PHONY: commit-guitar-extension-recovery
commit-guitar-extension-recovery: scripts/commit_verified_guitar_extension_recovery.py
	python3 scripts/commit_verified_guitar_extension_recovery.py
.PHONY: diagnose-piano-minor-chord-case
diagnose-piano-minor-chord-case: scripts/diagnose_piano_minor_chord_case.py
	python3 scripts/diagnose_piano_minor_chord_case.py
.PHONY: test-public-multitrack-style
test-public-multitrack-style: build/analyzer_cases scripts/run_analyzer_cases_public_multitrack_style.py
	python3 scripts/run_analyzer_cases_public_multitrack_style.py
.PHONY: report-real-world-samples-process
report-real-world-samples-process: scripts/report_real_world_samples_process.py
	python3 scripts/report_real_world_samples_process.py
.PHONY: wait-real-world-samples-process
wait-real-world-samples-process: scripts/wait_real_world_samples_process.py
	python3 scripts/wait_real_world_samples_process.py
.PHONY: inspect-other-new-note-filter
inspect-other-new-note-filter:
	python3 scripts/inspect_other_new_note_filter.py

.PHONY: inspect-monophonic-other-tests
inspect-monophonic-other-tests:
	python3 scripts/inspect_monophonic_other_tests.py


.PHONY: locate-urmp-fixture
locate-urmp-fixture:
	python3 scripts/locate_urmp_fixture.py

.PHONY: inspect-quiet-monophonic-visual-test
inspect-quiet-monophonic-visual-test:
	python3 scripts/inspect_quiet_monophonic_visual_test.py

.PHONY: inspect-detector-improvement-routes-target
inspect-detector-improvement-routes-target:
	python3 scripts/inspect_detector_improvement_routes_target.py
.PHONY: inspect-makefile-text
inspect-makefile-text: scripts/inspect_makefile_text.py
	@$(PYTHON) scripts/inspect_makefile_text.py

.PHONY: inspect-hihat-suppression-path
inspect-hihat-suppression-path: scripts/inspect_hihat_suppression_path.py
	@$(PYTHON) scripts/inspect_hihat_suppression_path.py

.PHONY: inspect-hihat-caps
inspect-hihat-caps: scripts/inspect_hihat_caps.py
	@$(PYTHON) scripts/inspect_hihat_caps.py

.PHONY: inspect-hihat-initial-classification
inspect-hihat-initial-classification: scripts/inspect_hihat_initial_classification.py
	@$(PYTHON) scripts/inspect_hihat_initial_classification.py
