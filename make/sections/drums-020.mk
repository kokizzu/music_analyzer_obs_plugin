

.PHONY: test-urmp-analyzer-cases
test-urmp-analyzer-cases: build/analyzer_real_note_samples scripts/report_urmp_analyzer_cases.py
	python3 scripts/report_urmp_analyzer_cases.py --verify

.PHONY: report-urmp-mixture-cases
report-urmp-mixture-cases: build/analyzer_real_note_samples scripts/report_urmp_analyzer_cases.py
	python3 scripts/report_urmp_analyzer_cases.py --mixtures

.PHONY: test-urmp-mixture-cases
test-urmp-mixture-cases: build/analyzer_real_note_samples scripts/report_urmp_analyzer_cases.py
	python3 scripts/report_urmp_analyzer_cases.py --mixtures --verify

.PHONY: inspect-full-mix-owner-source
inspect-full-mix-owner-source: scripts/inspect_full_mix_owner_source.py
	python3 scripts/inspect_full_mix_owner_source.py
.PHONY: report-drum-fixture-candidates
report-drum-fixture-candidates: scripts/report_drum_fixture_candidates.py
	python3 scripts/report_drum_fixture_candidates.py

.PHONY: inspect-real-note-drum-test-source
inspect-real-note-drum-test-source: scripts/inspect_real_note_drum_test_source.py
	python3 scripts/inspect_real_note_drum_test_source.py

.PHONY: inspect-analyzer-test-utils-source
inspect-analyzer-test-utils-source: scripts/inspect_analyzer_test_utils_source.py
	python3 scripts/inspect_analyzer_test_utils_source.py

.PHONY: inspect-drum-detector-source
inspect-drum-detector-source: scripts/inspect_drum_detector_source.py
	python3 scripts/inspect_drum_detector_source.py

.PHONY: report-idmt-drum-fixture-manifest
report-idmt-drum-fixture-manifest: scripts/report_idmt_drum_fixture_manifest.py
	python3 scripts/report_idmt_drum_fixture_manifest.py

.PHONY: report-real-drum-samples-debug
report-real-drum-samples-debug: build/analyzer_real_drum_samples
	MUSIC_ANALYZER_REAL_DRUM_VERBOSE=1 build/analyzer_real_drum_samples

.PHONY: report-real-drum-samples-one-shot
report-real-drum-samples-one-shot: build/analyzer_real_drum_samples
	MUSIC_ANALYZER_REAL_DRUM_SOURCE="IDMT Drum One Shot" build/analyzer_real_drum_samples

.PHONY: report-real-drum-samples-one-shot-debug
report-real-drum-samples-one-shot-debug: build/analyzer_real_drum_samples
	MUSIC_ANALYZER_REAL_DRUM_SOURCE="IDMT Drum One Shot" MUSIC_ANALYZER_REAL_DRUM_VERBOSE=1 build/analyzer_real_drum_samples

build/analyzer_real_drum_samples.o: tests/analyzer_real_drum_samples.cpp src/analyzer.hpp src/key_mode_estimator.hpp tests/analyzer_test_utils.hpp tests/wav_reader.hpp
	tmp="$@.$$$$.tmp"; g++ -O2 -g -std=c++17 -fPIC -Wall -Wextra -Isrc -Ithird_party/beat_and_tempo_tracking -c $< -o "$$tmp" && mv "$$tmp" "$@"

build/analyzer_real_drum_samples: build/analyzer_test.o build/analyzer_input_mode_test.o build/analyzer_window_test.o build/wav_reader.o build/btt_BTT.o build/btt_DFT.o build/btt_Filter.o build/btt_STFT.o build/btt_Statistics.o build/btt_fastsin.o build/basic_pitch_onnx_runtime.o build/basic_pitch_onnx_decoder.o build/basic_pitch_onnx_worker.o build/basic_pitch_pcm_history.o build/analyzer_real_drum_samples.o
	tmp="$@.$$$$.tmp"; g++ -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

.PHONY: report-real-drum-samples
report-real-drum-samples: build/analyzer_real_drum_samples
	build/analyzer_real_drum_samples

.PHONY: report-real-drum-samples-matrix
report-real-drum-samples-matrix: build/analyzer_real_drum_samples
	sh ./scripts/run_real_drum_source_matrix.sh

.PHONY: plan-real-drum-improvement-commit
plan-real-drum-improvement-commit:
	python3 scripts/manage_real_drum_improvement_commit.py plan


.PHONY: commit-real-drum-improvement
commit-real-drum-improvement:
	python3 scripts/manage_real_drum_improvement_commit.py apply

.PHONY: push-real-drum-improvement
push-real-drum-improvement:
	python3 scripts/manage_real_drum_improvement_commit.py push

.PHONY: test-real-drum-samples
test-real-drum-samples: build/analyzer_real_drum_samples
	sh ./scripts/test_real_drum_samples.sh

.PHONY: report-real-drum-samples-real-track
report-real-drum-samples-real-track: build/analyzer_real_drum_samples
	sh ./scripts/run_real_drum_source_report.sh "Real Drum Track"

.PHONY: test-real-drum-track-admission
test-real-drum-track-admission: build/analyzer_real_drum_samples
	sh ./scripts/test_real_drum_track_admission.sh

.PHONY: test-real-drum-one-shot-admission
test-real-drum-one-shot-admission: build/analyzer_real_drum_samples
	sh ./scripts/test_real_drum_one_shot_admission.sh

.PHONY: report-real-drum-samples-drum-track
report-real-drum-samples-drum-track: build/analyzer_real_drum_samples
	sh ./scripts/run_real_drum_source_report.sh "IDMT Drum Track"



.PHONY: report-urmp-mixture-ownership-attributes
report-urmp-mixture-ownership-attributes: scripts/report_urmp_mixture_ownership_attributes.py
	python3 scripts/report_urmp_mixture_ownership_attributes.py

.PHONY: report-urmp-other-recovery-profile
report-urmp-other-recovery-profile: build/analyzer_real_note_samples scripts/report_urmp_other_recovery_profile.py
	python3 scripts/report_urmp_other_recovery_profile.py

.PHONY: report-urmp-other-recovery-profile-reuse
report-urmp-other-recovery-profile-reuse: scripts/report_urmp_other_recovery_profile.py
	python3 scripts/report_urmp_other_recovery_profile.py --reuse

.PHONY: plan-detection-improvement-commit
plan-detection-improvement-commit: scripts/manage_detection_improvement_commit.py
	python3 scripts/manage_detection_improvement_commit.py plan

.PHONY: apply-detection-improvement-commit
apply-detection-improvement-commit: scripts/manage_detection_improvement_commit.py
	python3 scripts/manage_detection_improvement_commit.py apply

.PHONY: commit-detection-improvement
commit-detection-improvement: scripts/manage_detection_improvement_commit.py
	python3 scripts/manage_detection_improvement_commit.py commit

.PHONY: push-detection-improvement
push-detection-improvement: scripts/manage_detection_improvement_commit.py
	python3 scripts/manage_detection_improvement_commit.py push

.PHONY: debug-urmp-mixture-case
debug-urmp-mixture-case: build/analyzer_real_note_samples scripts/debug_urmp_mixture_case.py
	python3 scripts/debug_urmp_mixture_case.py

.PHONY: report-urmp-chord-opportunities
report-urmp-chord-opportunities: scripts/report_urmp_chord_opportunities.py
	python3 scripts/report_urmp_chord_opportunities.py

.PHONY: report-urmp-chord-cases
report-urmp-chord-cases: scripts/report_urmp_chord_cases.py
	python3 scripts/report_urmp_chord_cases.py

.PHONY: test-urmp-chord-cases-reuse
test-urmp-chord-cases-reuse: scripts/report_urmp_chord_cases.py
	python3 scripts/report_urmp_chord_cases.py --verify

.PHONY: test-urmp-chord-cases
test-urmp-chord-cases: build/analyzer_real_note_samples scripts/report_urmp_other_recovery_profile.py scripts/report_urmp_chord_cases.py
	python3 scripts/report_urmp_other_recovery_profile.py
	python3 scripts/report_urmp_chord_cases.py --verify

.PHONY: plan-nsynth-test-fixtures
plan-nsynth-test-fixtures: scripts/prepare_nsynth_test_fixtures.sh
	bash scripts/prepare_nsynth_test_fixtures.sh plan

.PHONY: setup-nsynth-test-fixtures
setup-nsynth-test-fixtures: scripts/prepare_nsynth_test_fixtures.sh
	bash scripts/prepare_nsynth_test_fixtures.sh apply

.PHONY: verify-nsynth-test-fixtures
verify-nsynth-test-fixtures: scripts/prepare_nsynth_test_fixtures.sh scripts/check_nsynth_test_fixtures.py
	bash scripts/prepare_nsynth_test_fixtures.sh verify
	python3 scripts/check_nsynth_test_fixtures.py

.PHONY: inspect-chord-detector-source
inspect-chord-detector-source: scripts/inspect_chord_detector_source.py
	python3 scripts/inspect_chord_detector_source.py

.PHONY: inspect-analysis-snapshot-source
inspect-analysis-snapshot-source: scripts/inspect_analysis_snapshot_source.py
	python3 scripts/inspect_analysis_snapshot_source.py

.PHONY: inspect-full-mix-debug-write-source
inspect-full-mix-debug-write-source: scripts/inspect_full_mix_debug_write_source.py
	python3 scripts/inspect_full_mix_debug_write_source.py

.PHONY: inspect-mixed-other-display-source
inspect-mixed-other-display-source: scripts/inspect_mixed_other_display_source.py
	python3 scripts/inspect_mixed_other_display_source.py

.PHONY: inspect-full-mix-other-predicates-source
inspect-full-mix-other-predicates-source: scripts/inspect_full_mix_other_predicates_source.py
	python3 scripts/inspect_full_mix_other_predicates_source.py

.PHONY: plan-urmp-mixture-cases
plan-urmp-mixture-cases: scripts/plan_urmp_mixture_cases.py
	python3 scripts/plan_urmp_mixture_cases.py

.PHONY: apply-urmp-mixture-cases
apply-urmp-mixture-cases: scripts/plan_urmp_mixture_cases.py
	python3 scripts/plan_urmp_mixture_cases.py apply

.PHONY: plan-real-instrument-expansion-fixtures
plan-real-instrument-expansion-fixtures: scripts/prepare_real_instrument_expansion.py
	python3 scripts/prepare_real_instrument_expansion.py plan

.PHONY: apply-real-instrument-expansion-fixtures
apply-real-instrument-expansion-fixtures: scripts/prepare_real_instrument_expansion.py
	python3 scripts/prepare_real_instrument_expansion.py apply

.PHONY: test-real-instrument-expansion
test-real-instrument-expansion: build/analyzer_real_note_samples scripts/test_real_instrument_expansion.py
	python3 scripts/test_real_instrument_expansion.py

.PHONY: report-full-mix-display-mirror-source
report-full-mix-display-mirror-source: scripts/report_full_mix_display_mirror_source.py
	python3 scripts/report_full_mix_display_mirror_source.py
