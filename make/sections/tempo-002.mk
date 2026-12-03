

.PHONY: measure-agpt-guitar-full-mix
measure-agpt-guitar-full-mix: $(BUILD_DIR)/analyzer_real_note_samples scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) analyzer_agpt_guitar_full_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(AGPT_GUITAR_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(AGPT_GUITAR_MIN_GUITAR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES="$(AGPT_GUITAR_MAX_FAILURES)" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples > "$(AGPT_GUITAR_FULL_MIX_MEASUREMENT)"

.PHONY: start-agpt-guitar-full-mix-measurement
start-agpt-guitar-full-mix-measurement: $(BUILD_DIR)/analyzer_real_note_samples scripts/start_agpt_guitar_full_mix_measurement.sh
	$(SHELL) scripts/start_agpt_guitar_full_mix_measurement.sh "$(CURDIR)/$(BUILD_DIR)/analyzer_real_note_samples" "$(AGPT_GUITAR_SAMPLE_DIR)" "$(AGPT_GUITAR_MIN_GUITAR)" "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" "$(AGPT_GUITAR_FULL_MIX_MEASUREMENT)"

.PHONY: inspect-agpt-guitar-full-mix
inspect-agpt-guitar-full-mix: scripts/summarize_real_note_attributes.py
	@test -s "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" || { printf '%s\n' "missing AG-PT full-mix attributes; run make measure-agpt-guitar-full-mix first"; exit 2; }
	$(PYTHON) scripts/summarize_real_note_attributes.py "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)"

.PHONY: summarize-agpt-guitar-visual-primary
summarize-agpt-guitar-visual-primary: scripts/summarize_agpt_guitar_visual_primary.py
	@test -s "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" || { printf '%s\n' "missing completed AG-PT full-mix attributes"; exit 2; }
	$(PYTHON) scripts/summarize_agpt_guitar_visual_primary.py --input "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" --output "$(AGPT_GUITAR_VISUAL_PRIMARY_MEASUREMENT)"
	@cat "$(AGPT_GUITAR_VISUAL_PRIMARY_MEASUREMENT)"

.PHONY: inspect-agpt-guitar-visual-examples
inspect-agpt-guitar-visual-examples: scripts/inspect_agpt_guitar_visual_examples.py
	$(PYTHON) scripts/inspect_agpt_guitar_visual_examples.py

.PHONY: analyze-agpt-guitar-visual-candidates
analyze-agpt-guitar-visual-candidates: scripts/find_real_note_attribute_patterns.py
	@test -s "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" || { printf '%s\n' "missing completed AG-PT full-mix attributes"; exit 2; }
	@test -s "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" || { printf '%s\n' "missing protected real-note attributes"; exit 2; }
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" --top-buckets 8 --bucket-status visual_row_confusion --limit 8 --min-positive-samples 20 --max-negative-samples 0 --max-conditions "$(AGPT_GUITAR_VISUAL_PATTERN_MAX_CONDITIONS)" --beam-width "$(AGPT_GUITAR_VISUAL_PATTERN_BEAM_WIDTH)" --include-row-context --protected-scope all --extra-protected-path "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --show-examples 3 --show-near-misses 8 --profile-fields 8 > "$(AGPT_GUITAR_VISUAL_PATTERN_REPORT)"
	@cat "$(AGPT_GUITAR_VISUAL_PATTERN_REPORT)"

.PHONY: start-agpt-guitar-visual-mining
start-agpt-guitar-visual-mining: scripts/start_agpt_guitar_visual_mining.sh
	@test -s "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" || { printf '%s\n' "missing completed AG-PT full-mix attributes"; exit 2; }
	@test -s "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" || { printf '%s\n' "missing protected real-note attributes"; exit 2; }
	$(SHELL) scripts/start_agpt_guitar_visual_mining.sh "$(AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV)" "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(AGPT_GUITAR_VISUAL_PATTERN_REPORT)"

.PHONY: inspect-agpt-guitar-visual-mining
inspect-agpt-guitar-visual-mining: scripts/inspect_agpt_guitar_visual_miner.sh
	$(SHELL) scripts/inspect_agpt_guitar_visual_miner.sh

.PHONY: test-agpt-guitar-preparation-scripts
test-agpt-guitar-preparation-scripts:
	$(SHELL) -n scripts/start_agpt_guitar_prepare.sh scripts/start_agpt_guitar_evaluation.sh scripts/stop_agpt_guitar_evaluation.sh scripts/start_agpt_guitar_full_mix_measurement.sh scripts/start_agpt_guitar_visual_mining.sh scripts/inspect_agpt_guitar_preparation.sh scripts/inspect_agpt_guitar_visual_miner.sh

.PHONY: test-summarize-agpt-guitar-evaluation
test-summarize-agpt-guitar-evaluation: tests/test_summarize_agpt_guitar_evaluation.py scripts/summarize_agpt_guitar_evaluation.py
	$(PYTHON) tests/test_summarize_agpt_guitar_evaluation.py

.PHONY: test-summarize-agpt-guitar-visual-primary
test-summarize-agpt-guitar-visual-primary: tests/test_summarize_agpt_guitar_visual_primary.py scripts/summarize_agpt_guitar_visual_primary.py
	$(PYTHON) tests/test_summarize_agpt_guitar_visual_primary.py

.PHONY: analyze-egmd-bpm measure-egmd-bpm-cached summarize-egmd-bpm analyze-real-egmd-bpm analyze-mdb-bpm analyze-maestro-bpm analyze-kraisler-bpm measure-kraisler-bpm-cached summarize-kraisler-bpm download-ballroom-tempo download-ballroom-annotations download-permissive-beat-tracker test-download-ballroom-tempo-script test-prepare-ballroom-tempo-fixture prepare-ballroom-tempo-fixture measure-ballroom-bpm summarize-ballroom-bpm download-filobass inspect-filobass prepare-filobass-tempo-fixture measure-filobass-bpm summarize-filobass-bpm inspect-filobass-tempo-onsets inspect-tempo-candidate-feasibility inspect-tempo-confidence-calibration inspect-beat-tracker-backends analyze-bpm-diagnostics test-analyze-egmd-tempo test-inspect-tempo-candidate-feasibility measure-permissive-beat-tracker-high-tempo measure-permissive-beat-tracker-high-tempo-ballroom measure-permissive-beat-tracker-high-tempo-filobass measure-permissive-beat-tracker-high-tempo-gtzan-rhythm summarize-permissive-beat-tracker-high-tempo

test-analyze-egmd-tempo: tests/test_analyze_egmd_tempo.py scripts/analyze_egmd_tempo.py
	$(PYTHON) tests/test_analyze_egmd_tempo.py

test-inspect-tempo-candidate-feasibility: tests/test_inspect_tempo_candidate_feasibility.py scripts/inspect_tempo_candidate_feasibility.py
	$(PYTHON) tests/test_inspect_tempo_candidate_feasibility.py

.PHONY: summarize-immediate-source-bpm-3s test-summarize-immediate-source-bpm
summarize-immediate-source-bpm-3s: scripts/summarize_immediate_source_bpm.py | $(BUILD_DIR)
	@test -s "$(BUILD_DIR)/ballroom_bpm_3s_source_diagnostics.log" || { printf '%s\n' "missing Ballroom 3 s source diagnostics; run the 3 s replay first"; exit 2; }
	@inputs="--input Ballroom=$(BUILD_DIR)/ballroom_bpm_3s_source_diagnostics.log"; if test -s "$(FILOBASS_IMMEDIATE_SOURCE_BPM_3S_LOG)"; then inputs="$$inputs --input FiloBass=$(FILOBASS_IMMEDIATE_SOURCE_BPM_3S_LOG)"; fi; if test -s "$(GTZAN_IMMEDIATE_SOURCE_BPM_3S_LOG)"; then inputs="$$inputs --input GTZAN-Rhythm=$(GTZAN_IMMEDIATE_SOURCE_BPM_3S_LOG)"; fi; $(PYTHON) scripts/summarize_immediate_source_bpm.py --tolerance "$(BPM_DIAG_TOLERANCE)" $$inputs --output "$(IMMEDIATE_SOURCE_BPM_3S_AUDIT)"
	cat "$(IMMEDIATE_SOURCE_BPM_3S_AUDIT)"

test-summarize-immediate-source-bpm: tests/test_summarize_immediate_source_bpm.py scripts/summarize_immediate_source_bpm.py
	$(PYTHON) tests/test_summarize_immediate_source_bpm.py

.PHONY: measure-ballroom-immediate-source-bpm-3s measure-filobass-immediate-source-bpm-3s

measure-ballroom-immediate-source-bpm-3s: $(BUILD_DIR)/analyzer_maestro prepare-ballroom-tempo-fixture scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_ballroom_bpm_3s_source env MUSIC_ANALYZER_MAESTRO_ROOT="$(BALLROOM_TEMPO_FIXTURE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW=1 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_VALIDATE_BPM=1 MUSIC_ANALYZER_MAESTRO_MEASURE_ALL_TEMPO=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_TEMPO_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_MIN_BPM_PASS_PERCENT=0 MUSIC_ANALYZER_MAESTRO_BPM_TOLERANCE="$(BPM_DIAG_TOLERANCE)" MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS=3 $(BUILD_DIR)/analyzer_maestro > "$(BUILD_DIR)/ballroom_bpm_3s_source_diagnostics.log.summary" 2> "$(BUILD_DIR)/ballroom_bpm_3s_source_diagnostics.log"
	$(PYTHON) scripts/summarize_immediate_source_bpm.py --tolerance "$(BPM_DIAG_TOLERANCE)" --input "Ballroom=$(BUILD_DIR)/ballroom_bpm_3s_source_diagnostics.log"
