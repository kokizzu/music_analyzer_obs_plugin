

report-sneakybass-fixture-audit:
	$(PYTHON) scripts/report_sneakybass_fixture_audit.py --log "$(BUILD_DIR)/sneakybass_fixture_audit.log"

report-sneakybass-fixture-attributes:
	$(PYTHON) scripts/report_sneakybass_fixture_attributes.py --attributes "$(BUILD_DIR)/sneakybass_fixture_attributes.tsv"
commit-real-bass-fixture-audit:
	python3 scripts/commit_staged_source_changes.py --message "test: add external real bass fixture audit"
SNEAKYBASS_SOURCE_NAME ?= double bass
test-instrument-vocal-voice-oohs-g3: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="$(INSTRUMENT_SAMPLE_BUILD_ROOT)" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="vocals" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PROGRAM="voice_oohs" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PATH="G3" build/analyzer_instrument_samples

analyze-instrument-vocal-voice-oohs-g3: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="$(INSTRUMENT_SAMPLE_BUILD_ROOT)" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="vocals" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PROGRAM="voice_oohs" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PATH="G3" MUSIC_ANALYZER_INSTRUMENT_ATTRIBUTE_TSV="$(BUILD_DIR)/voice_oohs_g3_attributes.tsv" build/analyzer_instrument_samples

report-instrument-vocal-voice-oohs-g3:
	$(PYTHON) scripts/report_voice_oohs_g3_attributes.py --attributes "$(BUILD_DIR)/voice_oohs_g3_attributes.tsv"
commit-vocal-source-hint-recovery:
	python3 scripts/commit_staged_source_changes.py --message "fix: recover low vocals from keyboard ownership"

commit-synthetic-overtone-pruning:
	python3 scripts/commit_staged_source_changes.py --message "fix: prefer synthetic note fundamentals over overtones"

commit-synthetic-c5-fundamentals:
	python3 scripts/commit_staged_source_changes.py --message "fix: recover high synthetic fundamentals from subharmonics"

commit-generated-gm-hihat-recovery:
	python3 scripts/commit_staged_source_changes.py --message "fix: recover generated GM hi-hat tails"

commit-real-bass-tracking-diagnostics:
	python3 scripts/commit_staged_source_changes.py --message "test: add external bass tracking diagnostics"

commit-fixture-source-inventory:
	python3 scripts/commit_staged_source_changes.py --message "test: inventory external fixture sources"

inspect-drum-fixture-harness:
	python3 scripts/inspect_drum_fixture_harness.py

test-drum-kit-hihat: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="build" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="hihat" build/analyzer_instrument_samples

analyze-drum-kit-hihat: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="build" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="hihat" MUSIC_ANALYZER_INSTRUMENT_ATTRIBUTE_TSV="build/drum_hihat_attributes.tsv" build/analyzer_instrument_samples

inspect-hihat-suppression:
	python3 scripts/inspect_hihat_suppression.py

inspect-hihat-drum-policy:
	python3 scripts/inspect_analyzer_source_range.py 31480 31740

inspect-bass-detector-paths:
	python3 scripts/inspect_bass_detector_paths.py

inspect-bass-alias-policy:
	python3 scripts/inspect_analyzer_source_range.py 1000 1245

report-sneakybass-octave-aliases:
	python3 scripts/report_sneakybass_octave_aliases.py

report-sneakybass-tracking-alignment:
	python3 scripts/report_sneakybass_tracking_alignment.py

inventory-external-fixture-sources:
	python3 scripts/inventory_external_fixture_sources.py

inspect-instrument-route-logic:
	python3 scripts/inspect_instrument_route_logic.py

report-full-mix-route-examples:
	python3 scripts/report_full_mix_route_examples.py

test-real-note-samples-full-mix-route-examples:
	MUSIC_ANALYZER_REAL_NOTE_ROUTE_EXAMPLES=1 MUSIC_ANALYZER_REAL_NOTE_ROUTE_EXAMPLE_LIMIT=48 $(MAKE) test-real-note-samples-full-mix

debug-real-note-piano-guitar-route: build/analyzer_real_note_samples
	sh scripts/run_real_note_debug_sample.sh keyboard_electronic_001-071-025

debug-real-note-piano-guitar-visual-route: build/analyzer_real_note_samples
	sh scripts/run_real_note_debug_sample.sh keyboard_electronic_002-033-050

debug-real-note-vocal-miss-route: build/analyzer_real_note_samples
	sh scripts/run_real_note_debug_sample.sh vocadito_35_A1_004_A2

debug-real-note-vocal-vibrato-miss-route: build/analyzer_real_note_samples
	sh scripts/run_real_note_debug_sample.sh vocalset_f7_scales_vibrato_i_19_C_4

debug-real-note-vocal-piano-miss-route: build/analyzer_real_note_samples
	sh scripts/run_real_note_debug_sample.sh vocalset_f7_scales_belt_u_3_D_4

report-real-note-debug-sample:
	python3 scripts/report_real_note_debug_sample.py

report-real-note-fixture-coverage:
	python3 scripts/report_real_note_fixture_coverage.py

report-external-fixture-inventory:
	python3 scripts/report_external_fixture_inventory.py

audit-real-note-vocals: build/analyzer_real_note_samples
	sh scripts/run_real_note_vocal_audit.sh

report-real-note-vocal-audit:
	python3 scripts/report_real_note_vocal_audit.py

report-real-note-full-mix-shards:
	python3 scripts/report_real_note_full_mix_shards.py

report-full-mix-guitar-attributes: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_guitar_attributes.py

.PHONY: report-full-mix-guitar-visual-patterns
report-full-mix-guitar-visual-patterns: report-full-mix-guitar-attributes
	python3 scripts/report_full_mix_guitar_visual_patterns.py

.PHONY: report-full-mix-guitar-attack-attributes
report-full-mix-guitar-attack-attributes: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_guitar_attributes.py --attack

.PHONY: report-full-mix-guitar-attack-patterns
report-full-mix-guitar-attack-patterns: report-full-mix-guitar-attack-attributes
	python3 scripts/report_full_mix_guitar_visual_patterns.py --buffer first --input-phase attack

.PHONY: report-full-mix-piano-guitar-onset-ownership
report-full-mix-piano-guitar-onset-ownership: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_piano_guitar_attack_ownership.py

.PHONY: report-full-mix-bass-attributes
report-full-mix-bass-attributes: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_bass_attributes.py

.PHONY: inspect-timbre-classifier-source
inspect-timbre-classifier-source: scripts/inspect_timbre_classifier_source.py
	python3 scripts/inspect_timbre_classifier_source.py

.PHONY: report-full-mix-visual-failures
report-full-mix-visual-failures: scripts/report_full_mix_visual_failures.py
	python3 scripts/report_full_mix_visual_failures.py

.PHONY: report-full-mix-vocal-failures
report-full-mix-vocal-failures: scripts/report_full_mix_vocal_failures.py
	python3 scripts/report_full_mix_vocal_failures.py

.PHONY: inspect-vocal-display-source
inspect-vocal-display-source: scripts/inspect_vocal_display_source.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	python3 scripts/inspect_vocal_display_source.py

.PHONY: report-real-note-fixture-inventory
report-real-note-fixture-inventory: scripts/report_real_note_fixture_inventory.py
	python3 scripts/report_real_note_fixture_inventory.py

.PHONY: report-real-note-full-mix-attributes
report-real-note-full-mix-attributes: build/analyzer_real_note_samples scripts/report_real_note_full_mix_attributes.py
	python3 scripts/report_real_note_full_mix_attributes.py

.PHONY: report-real-note-full-mix-attributes-reuse
report-real-note-full-mix-attributes-reuse: scripts/report_real_note_full_mix_attributes.py
	python3 scripts/report_real_note_full_mix_attributes.py --reuse

.PHONY: report-guitar-profile-search
report-guitar-profile-search: scripts/report_guitar_profile_search.py
	python3 scripts/report_guitar_profile_search.py

.PHONY: report-timbre-classifier
report-timbre-classifier: scripts/report_timbre_classifier.py
	python3 scripts/report_timbre_classifier.py

.PHONY: plan-urmp-multitrack-fixtures
plan-urmp-multitrack-fixtures: scripts/prepare_urmp_multitrack_fixtures.py
	python3 scripts/prepare_urmp_multitrack_fixtures.py plan

.PHONY: apply-urmp-multitrack-fixtures
apply-urmp-multitrack-fixtures: scripts/prepare_urmp_multitrack_fixtures.py
	python3 scripts/prepare_urmp_multitrack_fixtures.py apply

.PHONY: report-urmp-multitrack-inventory
report-urmp-multitrack-inventory: scripts/report_urmp_multitrack_inventory.py
	python3 scripts/report_urmp_multitrack_inventory.py

.PHONY: inspect-real-note-test-source
inspect-real-note-test-source: scripts/inspect_real_note_test_source.py
	python3 scripts/inspect_real_note_test_source.py

.PHONY: plan-urmp-analyzer-cases
plan-urmp-analyzer-cases: scripts/prepare_urmp_analyzer_cases.py
	python3 scripts/prepare_urmp_analyzer_cases.py plan

.PHONY: apply-urmp-analyzer-cases
apply-urmp-analyzer-cases: scripts/prepare_urmp_analyzer_cases.py
	python3 scripts/prepare_urmp_analyzer_cases.py apply

.PHONY: report-urmp-analyzer-cases
report-urmp-analyzer-cases: build/analyzer_real_note_samples scripts/report_urmp_analyzer_cases.py
	python3 scripts/report_urmp_analyzer_cases.py
