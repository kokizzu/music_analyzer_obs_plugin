
sweep-gaps-guitar-pitch-sources: scripts/sweep_gaps_guitar_pitch_sources.py
	$(PYTHON) scripts/sweep_gaps_guitar_pitch_sources.py

measure-gaps-guitar-pipeline-loss: scripts/measure_gaps_guitar_pipeline_loss.py
	$(PYTHON) scripts/measure_gaps_guitar_pipeline_loss.py

measure-gaps-guitar-triad-restore: scripts/measure_gaps_guitar_triad_restore.py
	$(PYTHON) scripts/measure_gaps_guitar_triad_restore.py

locate-gaps-guitar-replay: scripts/locate_gaps_guitar_replay.py
	$(PYTHON) scripts/locate_gaps_guitar_replay.py

report-drum-primary-analysis: scripts/report_drum_primary_analysis.py
	$(PYTHON) scripts/report_drum_primary_analysis.py

wait-drum-primary-analysis: scripts/wait_drum_primary_analysis.py
	$(PYTHON) scripts/wait_drum_primary_analysis.py

report-drum-tom-snare-primary: scripts/analyze_tom_snare_primary.py
	$(PYTHON) scripts/analyze_tom_snare_primary.py

inspect-tom-snare-arbitration: scripts/inspect_tom_snare_arbitration.py
	$(PYTHON) scripts/inspect_tom_snare_arbitration.py

mine-drum-tom-snare-selectors: scripts/mine_drum_tom_snare_selectors.py
	$(PYTHON) scripts/mine_drum_tom_snare_selectors.py

inspect-urmp-pre-envelope-path: scripts/inspect_urmp_pre_envelope_path.py
	$(PYTHON) scripts/inspect_urmp_pre_envelope_path.py

inspect-chord-result-contract: scripts/inspect_chord_result_contract.py
	$(PYTHON) scripts/inspect_chord_result_contract.py


report-real-urmp-process: scripts/report_real_urmp_process.py
	$(PYTHON) scripts/report_real_urmp_process.py

test-real-urmp-logged: scripts/run_real_urmp_logged.py
	$(PYTHON) scripts/run_real_urmp_logged.py

summarize-real-urmp-log: scripts/summarize_real_urmp_log.py
	$(PYTHON) scripts/summarize_real_urmp_log.py

summarize-detection-accuracy-report: scripts/summarize_detection_accuracy_report.py
	$(PYTHON) scripts/summarize_detection_accuracy_report.py

inspect-shared-ownership-ranking: scripts/inspect_shared_ownership_ranking.py
	$(PYTHON) scripts/inspect_shared_ownership_ranking.py

inspect-detector-samples-parallel-target: scripts/inspect_detector_samples_parallel_target.py
	$(PYTHON) scripts/inspect_detector_samples_parallel_target.py

plan-commit-fret-zealot-auto-stabilization: scripts/commit_verified_fret_zealot_auto_stabilization.py
	$(PYTHON) scripts/commit_verified_fret_zealot_auto_stabilization.py


commit-fret-zealot-auto-stabilization: scripts/commit_verified_fret_zealot_auto_stabilization.py
	$(PYTHON) scripts/commit_verified_fret_zealot_auto_stabilization.py apply

.PHONY: inspect-fret-zealot-scale-update
inspect-fret-zealot-scale-update: scripts/inspect_fret_zealot_scale_update.py
	$(PYTHON) scripts/inspect_fret_zealot_scale_update.py

.PHONY: test-fret-zealot-auto-root-stability
test-fret-zealot-auto-root-stability: tests/check_fret_zealot_auto_root_stability.py
	$(PYTHON) tests/check_fret_zealot_auto_root_stability.py

inspect-detection-make-target: scripts/list_detection_make_targets.py
	$(PYTHON) scripts/list_detection_make_targets.py "$(MAKE_TARGET_NAME)"

inspect-detector-source: scripts/inspect_detector_source.py
	$(PYTHON) scripts/inspect_detector_source.py "$(DETECTOR_SOURCE_TERM)" --context "$(or $(DETECTOR_SOURCE_CONTEXT),3)"

.PHONY: inspect-project-source
inspect-project-source: scripts/inspect_project_source.py
	$(PYTHON) scripts/inspect_project_source.py "$(PROJECT_SOURCE_TERM)" --context "$(or $(PROJECT_SOURCE_CONTEXT),3)"

print-real-a2s-tenor-index: download-real-a2s-sax-samples
	$(TAR) -xOzf "$(REAL_A2S_SAX_ARCHIVE)" real_a2s_sax_dataset/Tenor_Sax_Index.csv

inspect-real-a2s-tenor-index-cached: scripts/inspect_real_a2s_tenor_index.py
	$(PYTHON) scripts/inspect_real_a2s_tenor_index.py --index "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/Tenor_Sax_Index.csv"

inspect-real-a2s-sax-score-members: download-real-a2s-sax-samples
	$(TAR) -tzf "$(REAL_A2S_SAX_ARCHIVE)" --wildcards '*.krn'

.PHONY: extract-real-a2s-sax-scale-probes
extract-real-a2s-sax-scale-probes: download-real-a2s-sax-samples
	mkdir -p "$(REAL_A2S_SAX_PROBE_DIR)"
	$(TAR) -xzf "$(REAL_A2S_SAX_ARCHIVE)" -C "$(REAL_A2S_SAX_PROBE_DIR)" $(foreach recording,$(REAL_A2S_SAX_TENOR_MAJOR_SCALE_PROBES),real_a2s_sax_dataset/real/tenor/$(recording).wav)

.PHONY: extract-real-a2s-sax-exercise-probes
extract-real-a2s-sax-exercise-probes: download-real-a2s-sax-samples
	mkdir -p "$(REAL_A2S_SAX_PROBE_DIR)"
	$(TAR) -xzf "$(REAL_A2S_SAX_ARCHIVE)" -C "$(REAL_A2S_SAX_PROBE_DIR)" real_a2s_sax_dataset/real/tenor/Ex1.wav real_a2s_sax_dataset/real/tenor/Ex2.wav real_a2s_sax_dataset/real/tenor/Ex3.wav

.PHONY: inspect-real-a2s-sax-scale-probes
inspect-real-a2s-sax-scale-probes: extract-real-a2s-sax-scale-probes scripts/inspect_real_a2s_sax_scale.py
	$(PYTHON) scripts/inspect_real_a2s_sax_scale.py --wav "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/GMajScale.wav" --kern "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/GMajScale.krn"


.PHONY: inspect-real-a2s-sax-scale-probes-cached
inspect-real-a2s-sax-scale-probes-cached: scripts/inspect_real_a2s_sax_scale.py
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/GMajScale.wav" || { printf '%s\n' "missing scale probe; run make extract-real-a2s-sax-scale-probes first"; exit 2; }
	@test -s "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/GMajScale.krn" || { printf '%s\n' "missing tenor score; run make extract-real-a2s-sax-metadata first"; exit 2; }
	$(PYTHON) scripts/inspect_real_a2s_sax_scale.py --wav "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/GMajScale.wav" --kern "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/GMajScale.krn"

.PHONY: inspect-real-a2s-sax-exercise-probes-cached
inspect-real-a2s-sax-exercise-probes-cached: scripts/inspect_real_a2s_sax_scale.py
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex1.wav" || { printf '%s\n' "missing exercise probe; run make extract-real-a2s-sax-exercise-probes first"; exit 2; }
	$(PYTHON) scripts/inspect_real_a2s_sax_scale.py --wav "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex1.wav" --kern "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/Ex1.krn"
	$(PYTHON) scripts/inspect_real_a2s_sax_scale.py --wav "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex2.wav" --kern "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/Ex2.krn"
	$(PYTHON) scripts/inspect_real_a2s_sax_scale.py --wav "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex3.wav" --kern "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/Ex3.krn"


.PHONY: test-inspect-real-a2s-sax-scale
test-inspect-real-a2s-sax-scale: tests/test_inspect_real_a2s_sax_scale.py scripts/inspect_real_a2s_sax_scale.py
	$(PYTHON) tests/test_inspect_real_a2s_sax_scale.py

.PHONY: prepare-real-a2s-tenor-scale-probes prepare-real-a2s-tenor-scale-probes-cached test-prepare-real-a2s-tenor-scale-probes measure-real-a2s-tenor-scale-probes analyze-real-a2s-tenor-scale-probes find-real-a2s-tenor-scale-routing-patterns
prepare-real-a2s-tenor-scale-probes: extract-real-a2s-sax-scale-probes extract-real-a2s-sax-metadata scripts/prepare_real_a2s_sax_scale_fixture.py
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=real_a2s_tenor_scale_fixture
	$(PYTHON) scripts/prepare_real_a2s_sax_scale_fixture.py $(REAL_A2S_SAX_TENOR_SCALE_INPUTS) $(REAL_A2S_SAX_TENOR_EXERCISE_INPUTS) --output "$(REAL_A2S_SAX_SCALE_FIXTURE_DIR)" --ffmpeg "$(FFMPEG)" --midi-offset "$(REAL_A2S_SAX_SCALE_MIDI_OFFSET)"

prepare-real-a2s-tenor-scale-probes-cached: scripts/prepare_real_a2s_sax_scale_fixture.py
	@for recording in $(REAL_A2S_SAX_TENOR_MAJOR_SCALE_PROBES); do test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/$$recording.wav" || { printf '%s\n' "missing scale probe; run make extract-real-a2s-sax-scale-probes first"; exit 2; }; done
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex1.wav" || { printf '%s\n' "missing exercise probe; run make extract-real-a2s-sax-exercise-probes first"; exit 2; }
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex2.wav" || { printf '%s\n' "missing exercise probe; run make extract-real-a2s-sax-exercise-probes first"; exit 2; }
	@test -s "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex3.wav" || { printf '%s\n' "missing exercise probe; run make extract-real-a2s-sax-exercise-probes first"; exit 2; }
	@for recording in $(REAL_A2S_SAX_TENOR_MAJOR_SCALE_PROBES); do test -s "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/$$recording.krn" || { printf '%s\n' "missing tenor score; run make extract-real-a2s-sax-metadata first"; exit 2; }; done
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=real_a2s_tenor_scale_fixture
	$(PYTHON) scripts/prepare_real_a2s_sax_scale_fixture.py $(REAL_A2S_SAX_TENOR_SCALE_INPUTS) $(REAL_A2S_SAX_TENOR_EXERCISE_INPUTS) --output "$(REAL_A2S_SAX_SCALE_FIXTURE_DIR)" --ffmpeg "$(FFMPEG)" --midi-offset "$(REAL_A2S_SAX_SCALE_MIDI_OFFSET)"

test-prepare-real-a2s-tenor-scale-probes: tests/test_prepare_real_a2s_sax_scale_fixture.py scripts/prepare_real_a2s_sax_scale_fixture.py
	$(PYTHON) tests/test_prepare_real_a2s_sax_scale_fixture.py
