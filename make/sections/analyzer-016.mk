

.PHONY: report-full-mix-bass-attributes-script
report-full-mix-bass-attributes-script: scripts/report_full_mix_bass_attributes_script.py
	python3 scripts/report_full_mix_bass_attributes_script.py

.PHONY: report-full-mix-ownership-signatures
report-full-mix-ownership-signatures: scripts/report_full_mix_ownership_signatures.py
	python3 scripts/report_full_mix_ownership_signatures.py

.PHONY: report-real-instrument-expansion-bass-attributes
report-real-instrument-expansion-bass-attributes: build/analyzer_real_note_samples scripts/report_real_instrument_expansion_bass_attributes.py
	python3 scripts/report_real_instrument_expansion_bass_attributes.py

.PHONY: report-real-instrument-expansion-guitar-attributes
report-real-instrument-expansion-guitar-attributes: build/analyzer_real_note_samples scripts/report_real_instrument_expansion_bass_attributes.py
	python3 scripts/report_real_instrument_expansion_bass_attributes.py --family guitar

.PHONY: report-real-instrument-expansion-piano-attributes
report-real-instrument-expansion-piano-attributes: build/analyzer_real_note_samples scripts/report_real_instrument_expansion_bass_attributes.py
	python3 scripts/report_real_instrument_expansion_bass_attributes.py --family piano

.PHONY: report-real-instrument-expansion-other-attributes
report-real-instrument-expansion-other-attributes: build/analyzer_real_note_samples scripts/report_real_instrument_expansion_bass_attributes.py
	python3 scripts/report_real_instrument_expansion_bass_attributes.py --family other

.PHONY: report-real-instrument-expansion-flute-attributes
report-real-instrument-expansion-flute-attributes: build/analyzer_real_note_samples scripts/report_real_instrument_expansion_bass_attributes.py
	python3 scripts/report_real_instrument_expansion_bass_attributes.py --family other --source tinysol-flute

.PHONY: inspect-real-instrument-attribute-reporter
inspect-real-instrument-attribute-reporter: scripts/inspect_real_instrument_reporter_source.py
	python3 scripts/inspect_real_instrument_reporter_source.py

.PHONY: inspect-real-note-attribute-source
inspect-real-note-attribute-source: scripts/inspect_real_note_attribute_source.py
	python3 scripts/inspect_real_note_attribute_source.py

.PHONY: inspect-real-instrument-expansion-preparer
inspect-real-instrument-expansion-preparer: scripts/inspect_real_instrument_expansion_preparer_source.py
	python3 scripts/inspect_real_instrument_expansion_preparer_source.py

.PHONY: inspect-real-instrument-expansion-test
inspect-real-instrument-expansion-test: scripts/inspect_real_instrument_expansion_test_source.py
	python3 scripts/inspect_real_instrument_expansion_test_source.py

.PHONY: report-tinysol-fixture-categories
report-tinysol-fixture-categories: scripts/report_tinysol_fixture_categories.py
	python3 scripts/report_tinysol_fixture_categories.py

.PHONY: inspect-mixed-owner-source
inspect-mixed-owner-source: scripts/inspect_mixed_owner_source.py
	python3 scripts/inspect_mixed_owner_source.py

.PHONY: inspect-full-mix-display-flow-source
inspect-full-mix-display-flow-source: scripts/inspect_full_mix_display_flow_source.py
	python3 scripts/inspect_full_mix_display_flow_source.py

.PHONY: report-full-mix-vocal-guitar-collisions
report-full-mix-vocal-guitar-collisions: build/analyzer_real_note_samples scripts/report_full_mix_vocal_guitar_collisions.py
	python3 scripts/report_full_mix_vocal_guitar_collisions.py

.PHONY: snapshot-full-mix-vocal-guitar-collisions-baseline
snapshot-full-mix-vocal-guitar-collisions-baseline: build/analyzer_real_note_samples scripts/report_full_mix_vocal_guitar_collisions.py
	python3 scripts/report_full_mix_vocal_guitar_collisions.py --snapshot baseline

.PHONY: snapshot-full-mix-vocal-guitar-collisions-candidate
snapshot-full-mix-vocal-guitar-collisions-candidate: build/analyzer_real_note_samples scripts/report_full_mix_vocal_guitar_collisions.py
	python3 scripts/report_full_mix_vocal_guitar_collisions.py --snapshot candidate

.PHONY: compare-full-mix-vocal-guitar-collisions
compare-full-mix-vocal-guitar-collisions: scripts/report_full_mix_vocal_guitar_collisions.py
	python3 scripts/report_full_mix_vocal_guitar_collisions.py --compare baseline candidate

report-full-mix-other-attributes: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_other_attributes.py

.PHONY: report-full-mix-other-visual-patterns
report-full-mix-other-visual-patterns: report-full-mix-other-attributes
	python3 scripts/report_full_mix_other_visual_patterns.py

.PHONY: report-full-mix-piano-other-ownership
report-full-mix-piano-other-ownership: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_piano_other_ownership.py

.PHONY: report-full-mix-piano-guitar-ownership
report-full-mix-piano-guitar-ownership: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_piano_guitar_ownership.py

report-full-mix-vocal-attributes: build/analyzer_real_note_samples
	python3 scripts/report_full_mix_vocal_attributes.py

report-full-mix-vocal-feature-patterns:
	python3 scripts/report_full_mix_vocal_feature_patterns.py

test-full-mix-guitar-octave-alias: report-full-mix-guitar-attributes
	python3 scripts/test_full_mix_guitar_octave_alias.py

report-external-fixture-coverage:
	python3 scripts/report_external_fixture_coverage.py

report-fixture-storage:
	python3 scripts/report_fixture_storage.py

plan-external-audio-fixture-storage:
	python3 scripts/migrate_audio_fixture_storage.py plan

apply-external-audio-fixture-storage:
	python3 scripts/migrate_audio_fixture_storage.py apply

verify-external-audio-fixture-storage:
	python3 scripts/migrate_audio_fixture_storage.py verify

test-real-note-vocal-display-recall: audit-real-note-vocals
	python3 scripts/test_real_note_vocal_display_recall.py

inspect-external-vocal-manifests:
	python3 scripts/inspect_external_vocal_manifests.py

plan-real-note-vocal-fixture:
	python3 scripts/manage_real_note_vocal_fixture.py plan

apply-real-note-vocal-fixture:
	python3 scripts/manage_real_note_vocal_fixture.py apply

commit-instrument-route-inspection:
	python3 scripts/commit_staged_source_changes.py --message "test: inspect instrument route logic"

commit-full-mix-route-observability:
	python3 scripts/commit_staged_source_changes.py --message "test: expose full mix route examples"

test-instrument-synth-c5: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="build" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="synth" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PATH="C5" build/analyzer_instrument_samples

analyze-instrument-synth-c5: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="build" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="synth" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PATH="C5" MUSIC_ANALYZER_INSTRUMENT_ATTRIBUTE_TSV="build/synth_c5_attributes.tsv" build/analyzer_instrument_samples

report-instrument-synth-c5:
	python3 scripts/report_synth_c5_attributes.py

inspect-synth-c5-display-path:
	python3 scripts/inspect_analyzer_source_range.py 37890 37945

inspect-synth-c5-ranking-path:
	python3 scripts/inspect_synth_c5_ranking_symbols.py

inspect-synth-c5-low-octave-policy:
	python3 scripts/inspect_analyzer_source_range.py 15062 15375

inspect-synth-c5-pre-display-policy:
	python3 scripts/inspect_analyzer_source_range.py 37850 37895

inspect-synth-c5-visible-lower-policy:
	python3 scripts/inspect_analyzer_source_range.py 13664 13750
test-instrument-synth-saw-lead-c4: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="$(INSTRUMENT_SAMPLE_BUILD_ROOT)" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="synth" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PROGRAM="saw_lead" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PATH="C4" build/analyzer_instrument_samples

analyze-instrument-synth-saw-lead-c4: build/analyzer_instrument_samples
	MUSIC_ANALYZER_INSTRUMENT_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_INSTRUMENT_SAMPLE_ROOT="$(INSTRUMENT_SAMPLE_BUILD_ROOT)" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_FAMILY="synth" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PROGRAM="saw_lead" MUSIC_ANALYZER_INSTRUMENT_SAMPLE_FILTER_PATH="C4" MUSIC_ANALYZER_INSTRUMENT_ATTRIBUTE_TSV="$(BUILD_DIR)/saw_lead_c4_attributes.tsv" build/analyzer_instrument_samples

report-instrument-synth-saw-lead-c4:
	$(PYTHON) scripts/report_voice_oohs_g3_attributes.py --attributes "$(BUILD_DIR)/saw_lead_c4_attributes.tsv"
inspect-synth-harmonic-paths:
	python3 scripts/inspect_synth_harmonic_paths.py
export-real-note-vocal-attributes: build/analyzer_real_note_samples
	python3 scripts/export_real_note_vocal_attributes.py

report-real-note-vocal-attributes:
	python3 scripts/report_real_note_vocal_attributes.py
test-external-prepared-multitrack-20:
	sh scripts/run_external_prepared_multitrack_test.sh

export-external-prepared-multitrack-attributes: build/analyzer_musicnet
	python3 scripts/export_prepared_multitrack_attributes.py
