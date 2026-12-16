

test-synthsod-inspector: tests/test_inspect_synthsod_dataset.py tests/inspect_synthsod_dataset.py tests/generate_synthsod_fixture.py
	$(PYTHON) tests/test_inspect_synthsod_dataset.py

test-synthsod-prepare: tests/test_prepare_synthsod_musicnet_fixture.py tests/prepare_synthsod_musicnet_fixture.py tests/inspect_synthsod_dataset.py tests/generate_synthsod_fixture.py
	$(PYTHON) tests/test_prepare_synthsod_musicnet_fixture.py

test-polyvocal-inspector: tests/test_inspect_polyvocal_dataset.py tests/inspect_polyvocal_dataset.py tests/generate_polyvocal_fixture.py
	$(PYTHON) tests/test_inspect_polyvocal_dataset.py

test-polyvocal-prepare: tests/test_prepare_polyvocal_musicnet_fixture.py tests/prepare_polyvocal_musicnet_fixture.py tests/inspect_polyvocal_dataset.py tests/generate_polyvocal_fixture.py
	$(PYTHON) tests/test_prepare_polyvocal_musicnet_fixture.py

test-prepared-multitrack-inspector: tests/test_inspect_prepared_multitrack_dataset.py tests/inspect_prepared_multitrack_dataset.py tests/generate_prepared_multitrack_fixture.py
	$(PYTHON) tests/test_inspect_prepared_multitrack_dataset.py

test-prepared-multitrack-prepare: tests/test_prepare_prepared_multitrack_musicnet_fixture.py tests/prepare_prepared_multitrack_musicnet_fixture.py tests/inspect_prepared_multitrack_dataset.py tests/generate_prepared_multitrack_fixture.py
	$(PYTHON) tests/test_prepare_prepared_multitrack_musicnet_fixture.py

test-multtipop-inspector: tests/test_inspect_multtipop_dataset.py tests/inspect_multtipop_dataset.py tests/generate_multtipop_fixture.py
	$(PYTHON) tests/test_inspect_multtipop_dataset.py

test-spheres-inspector: tests/test_inspect_spheres_dataset.py tests/inspect_spheres_dataset.py
	$(PYTHON) tests/test_inspect_spheres_dataset.py

test-guitarset-inspector: tests/test_inspect_guitarset_dataset.py tests/inspect_guitarset_dataset.py tests/generate_guitarset_fixture.py
	$(PYTHON) tests/test_inspect_guitarset_dataset.py

.PHONY: test-guitarset-instructed-chords
test-guitarset-instructed-chords: tests/test_guitarset_instructed_chords.py tests/prepare_guitarset_manifest.py scripts/evaluate_guitarset_instructed_chords.py
	$(PYTHON) tests/test_guitarset_instructed_chords.py

test-urmp-inspector: tests/test_inspect_urmp_dataset.py tests/inspect_urmp_dataset.py
	$(PYTHON) tests/test_inspect_urmp_dataset.py

test-drum-sample-prepare: tests/test_prepare_drum_samples.py scripts/prepare_drum_samples.py
	$(PYTHON) tests/test_prepare_drum_samples.py








test-drum-sample-skip-patterns: tests/test_inspect_drum_sample_skip_patterns.py scripts/inspect_drum_sample_skip_patterns.py scripts/prepare_drum_samples.py
	$(PYTHON) tests/test_inspect_drum_sample_skip_patterns.py

test-hf-drum-kit-prepare: tests/test_prepare_hf_drum_kit_samples.py scripts/prepare_hf_drum_kit_samples.py
	$(PYTHON) tests/test_prepare_hf_drum_kit_samples.py

test-idmt-drums-prepare: tests/test_prepare_idmt_drums_samples.py scripts/prepare_idmt_drums_samples.py
	$(PYTHON) tests/test_prepare_idmt_drums_samples.py

test-mdb-drums-prepare: tests/test_prepare_mdb_drums_samples.py scripts/prepare_mdb_drums_samples.py
	$(PYTHON) tests/test_prepare_mdb_drums_samples.py

test-star-drums-prepare: tests/test_prepare_star_drums_samples.py scripts/prepare_star_drums_samples.py
	$(PYTHON) tests/test_prepare_star_drums_samples.py

test-medley-solos-prepare: tests/test_prepare_medley_solos_samples.py scripts/prepare_medley_solos_samples.py
	$(PYTHON) tests/test_prepare_medley_solos_samples.py

test-maps-piano-prepare: tests/test_prepare_maps_piano_samples.py scripts/prepare_maps_piano_samples.py
	$(PYTHON) tests/test_prepare_maps_piano_samples.py

test-bach10-mf0-synth-prepare: tests/test_prepare_bach10_mf0_synth_musicnet_fixture.py scripts/prepare_bach10_mf0_synth_musicnet_fixture.py
	$(PYTHON) tests/test_prepare_bach10_mf0_synth_musicnet_fixture.py

test-philharmonia-prepare: tests/test_prepare_philharmonia_samples.py scripts/prepare_philharmonia_samples.py
	$(PYTHON) tests/test_prepare_philharmonia_samples.py

test-pitch-shifted-violin-prepare: tests/test_prepare_pitch_shifted_violin_samples.py scripts/prepare_pitch_shifted_violin_samples.py
	$(PYTHON) tests/test_prepare_pitch_shifted_violin_samples.py

test-good-sounds-prepare: tests/test_prepare_good_sounds_samples.py scripts/prepare_good_sounds_samples.py
	$(PYTHON) tests/test_prepare_good_sounds_samples.py

test-iowa-piano-prepare: tests/test_prepare_iowa_piano_samples.py scripts/prepare_iowa_piano_samples.py
	$(PYTHON) tests/test_prepare_iowa_piano_samples.py

test-iowa-zip-prepare: tests/test_prepare_iowa_zip_samples.py scripts/prepare_iowa_zip_samples.py
	$(PYTHON) tests/test_prepare_iowa_zip_samples.py

test-idmt-bass-lines-prepare: tests/test_prepare_idmt_bass_lines_samples.py scripts/prepare_idmt_bass_lines_samples.py
	$(PYTHON) tests/test_prepare_idmt_bass_lines_samples.py

test-idmt-guitar-prepare: tests/test_prepare_idmt_guitar_samples.py scripts/prepare_idmt_guitar_samples.py scripts/prepare_guitar_techs_samples.py
	$(PYTHON) tests/test_prepare_idmt_guitar_samples.py

test-tinysol-prepare: tests/test_prepare_tinysol_samples.py scripts/prepare_tinysol_samples.py
	$(PYTHON) tests/test_prepare_tinysol_samples.py

test-vocadito-prepare: tests/test_prepare_vocadito_samples.py scripts/prepare_vocadito_samples.py
	$(PYTHON) tests/test_prepare_vocadito_samples.py

test-vocalset-prepare: tests/test_prepare_vocalset_samples.py scripts/prepare_vocalset_samples.py
	$(PYTHON) tests/test_prepare_vocalset_samples.py

test-guitar-fretboard-note-prepare: tests/test_prepare_guitar_fretboard_notes.py scripts/prepare_guitar_fretboard_notes.py
	$(PYTHON) tests/test_prepare_guitar_fretboard_notes.py

test-guitar-techs-prepare: tests/test_prepare_guitar_techs_samples.py scripts/prepare_guitar_techs_samples.py
	$(PYTHON) tests/test_prepare_guitar_techs_samples.py

test-guitar-techs-chord-prepare: tests/test_prepare_guitar_techs_chord_samples.py scripts/prepare_guitar_techs_chord_samples.py scripts/prepare_guitar_techs_samples.py
	$(PYTHON) tests/test_prepare_guitar_techs_chord_samples.py

test-guitar-chord-mix-prepare: tests/test_prepare_hf_guitar_chord_mix.py scripts/prepare_hf_guitar_chord_mix.py
	$(PYTHON) tests/test_prepare_hf_guitar_chord_mix.py

test-gaps-guitar-prepare: tests/test_prepare_gaps_guitar_samples.py scripts/prepare_gaps_guitar_samples.py
	$(PYTHON) tests/test_prepare_gaps_guitar_samples.py

test-guitarset-miss-analysis: tests/test_analyze_guitarset_misses.py scripts/analyze_guitarset_misses.py
	$(PYTHON) tests/test_analyze_guitarset_misses.py

test-guitarset-attribute-summary: tests/test_summarize_guitarset_attributes.py scripts/summarize_guitarset_attributes.py
	$(PYTHON) tests/test_summarize_guitarset_attributes.py

test-guitarset-attribute-buckets: tests/test_inspect_guitarset_attribute_buckets.py scripts/inspect_guitarset_attribute_buckets.py scripts/summarize_guitarset_attributes.py
	$(PYTHON) tests/test_inspect_guitarset_attribute_buckets.py

test-guitarset-attribute-patterns: tests/test_find_guitarset_attribute_patterns.py scripts/find_guitarset_attribute_patterns.py scripts/inspect_guitarset_attribute_buckets.py scripts/summarize_guitarset_attributes.py
	$(PYTHON) tests/test_find_guitarset_attribute_patterns.py

test-guitar-chord-recovery-analysis: tests/test_analyze_guitar_chord_recovery.py scripts/analyze_guitar_chord_recovery.py
	$(PYTHON) tests/test_analyze_guitar_chord_recovery.py

test-guitar-primary-order-analysis: tests/test_analyze_guitar_primary_order.py scripts/analyze_guitar_primary_order.py
	$(PYTHON) tests/test_analyze_guitar_primary_order.py

test-guitar-chord-extra-components-analysis: tests/test_analyze_guitar_chord_extra_components.py scripts/analyze_guitar_chord_extra_components.py
	$(PYTHON) tests/test_analyze_guitar_chord_extra_components.py

test-real-note-miss-analysis: tests/test_analyze_real_note_misses.py scripts/analyze_real_note_misses.py
	$(PYTHON) tests/test_analyze_real_note_misses.py

test-real-note-attribute-summary: tests/test_summarize_real_note_attributes.py scripts/summarize_real_note_attributes.py
	$(PYTHON) tests/test_summarize_real_note_attributes.py

test-good-sounds-bass-miss-inspector: tests/test_inspect_good_sounds_bass_misses.py scripts/inspect_good_sounds_bass_misses.py
	$(PYTHON) tests/test_inspect_good_sounds_bass_misses.py

test-real-note-attribute-buckets: tests/test_inspect_real_note_attribute_buckets.py scripts/inspect_real_note_attribute_buckets.py
	$(PYTHON) tests/test_inspect_real_note_attribute_buckets.py

test-real-note-attribute-patterns: tests/test_find_real_note_attribute_patterns.py scripts/find_real_note_attribute_patterns.py
	$(PYTHON) tests/test_find_real_note_attribute_patterns.py

test-real-note-attribute-rule: tests/test_measure_real_note_attribute_rule.py scripts/measure_real_note_attribute_rule.py
	$(PYTHON) tests/test_measure_real_note_attribute_rule.py

test-real-note-display-shadow-eval: tests/test_evaluate_real_note_display_shadow.py scripts/evaluate_real_note_display_shadow.py
	$(PYTHON) tests/test_evaluate_real_note_display_shadow.py

test-real-note-vocal-display-fallback-eval: tests/test_evaluate_real_note_vocal_display_fallback.py scripts/evaluate_real_note_vocal_display_fallback.py
	$(PYTHON) tests/test_evaluate_real_note_vocal_display_fallback.py
