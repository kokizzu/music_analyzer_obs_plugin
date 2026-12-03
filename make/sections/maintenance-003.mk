
push-medleydb-vocal-fixture: scripts/manage_medleydb_vocal_fixture_commit.py
	python3 scripts/manage_medleydb_vocal_fixture_commit.py push

.PHONY: report-medleydb-vocal-mix-attributes
report-medleydb-vocal-mix-attributes: report-medleydb-vocal-mix scripts/report_medleydb_vocal_mix_attributes.py
	python3 scripts/report_medleydb_vocal_mix_attributes.py
.PHONY: report-medleydb-vocal-stem test-medleydb-vocal-stem
report-medleydb-vocal-stem: build/analyzer_real_note_samples build/medleydb_vocal_stem_samples scripts/test_medleydb_vocal_mix.py
	python3 scripts/test_medleydb_vocal_mix.py --stem
test-medleydb-vocal-stem: build/analyzer_real_note_samples build/medleydb_vocal_stem_samples scripts/test_medleydb_vocal_mix.py
	python3 scripts/test_medleydb_vocal_mix.py --stem --verify
.PHONY: report-medleydb-vocal-stem-attributes
report-medleydb-vocal-stem-attributes: report-medleydb-vocal-stem scripts/report_medleydb_vocal_mix_attributes.py
	python3 scripts/report_medleydb_vocal_mix_attributes.py --stem
.PHONY: report-basic-pitch-medleydb-mix-context report-basic-pitch-medleydb-stem-context test-basic-pitch-medleydb-context
$(BUILD_DIR)/basic_pitch_medleydb_context.o: tests/basic_pitch_medleydb_context.cpp src/analyzer.hpp src/basic_pitch_onnx_runtime.hpp src/basic_pitch_onnx_worker.hpp src/basic_pitch_pcm_history.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -Itests -I$(BTT_SOURCE_DIR) -c $< -o $@

$(BUILD_DIR)/basic_pitch_medleydb_context: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/basic_pitch_medleydb_context.o
	$(CXX) $(LDFLAGS) -o $@ $^ -ldl -lm -pthread

report-basic-pitch-medleydb-mix-context: $(BUILD_DIR)/basic_pitch_medleydb_context apply-medleydb-vocal-mix-fixtures $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	$(BUILD_DIR)/basic_pitch_medleydb_context "$(BUILD_DIR)/medleydb_vocal_mix_context_samples" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

report-basic-pitch-medleydb-stem-context: $(BUILD_DIR)/basic_pitch_medleydb_context apply-medleydb-vocal-mix-fixtures $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	$(BUILD_DIR)/basic_pitch_medleydb_context "$(BUILD_DIR)/medleydb_vocal_stem_context_samples" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

test-basic-pitch-medleydb-context: $(BUILD_DIR)/basic_pitch_medleydb_context apply-medleydb-vocal-mix-fixtures $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL) scripts/test_basic_pitch_medleydb_context.py
	$(PYTHON) scripts/test_basic_pitch_medleydb_context.py

.PHONY: plan-basic-pitch-medleydb-temporal-commit commit-basic-pitch-medleydb-temporal push-basic-pitch-medleydb-temporal
plan-basic-pitch-medleydb-temporal-commit: scripts/manage_basic_pitch_medleydb_temporal_commit.py
	$(PYTHON) scripts/manage_basic_pitch_medleydb_temporal_commit.py plan
commit-basic-pitch-medleydb-temporal: scripts/manage_basic_pitch_medleydb_temporal_commit.py
	$(PYTHON) scripts/manage_basic_pitch_medleydb_temporal_commit.py commit
push-basic-pitch-medleydb-temporal: scripts/manage_basic_pitch_medleydb_temporal_commit.py
	$(PYTHON) scripts/manage_basic_pitch_medleydb_temporal_commit.py push

.PHONY: plan-iowa-piano-temporal-control-commit commit-iowa-piano-temporal-control push-iowa-piano-temporal-control
plan-iowa-piano-temporal-control-commit: scripts/manage_iowa_piano_temporal_control_commit.py
	$(PYTHON) scripts/manage_iowa_piano_temporal_control_commit.py plan
commit-iowa-piano-temporal-control: scripts/manage_iowa_piano_temporal_control_commit.py
	$(PYTHON) scripts/manage_iowa_piano_temporal_control_commit.py commit
push-iowa-piano-temporal-control: scripts/manage_iowa_piano_temporal_control_commit.py
	$(PYTHON) scripts/manage_iowa_piano_temporal_control_commit.py push

.PHONY: inspect-iowa-piano-continuous-candidates
inspect-iowa-piano-continuous-candidates: scripts/inspect_iowa_piano_continuous_candidates.py
	$(PYTHON) scripts/inspect_iowa_piano_continuous_candidates.py

.PHONY: apply-iowa-piano-temporal-controls verify-iowa-piano-temporal-controls test-iowa-piano-temporal-controls
apply-iowa-piano-temporal-controls: scripts/prepare_iowa_piano_temporal_controls.py
	$(PYTHON) scripts/prepare_iowa_piano_temporal_controls.py apply
verify-iowa-piano-temporal-controls: scripts/prepare_iowa_piano_temporal_controls.py
	$(PYTHON) scripts/prepare_iowa_piano_temporal_controls.py verify
test-iowa-piano-temporal-controls: $(BUILD_DIR)/basic_pitch_medleydb_context apply-iowa-piano-temporal-controls $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL) scripts/test_iowa_piano_temporal_controls.py
	$(PYTHON) scripts/test_iowa_piano_temporal_controls.py

.PHONY: plan-medleydb-vocal-fixture-update-commit commit-medleydb-vocal-fixture-update push-medleydb-vocal-fixture-update
plan-medleydb-vocal-fixture-update-commit: scripts/manage_medleydb_vocal_fixture_update_commit.py
	python3 scripts/manage_medleydb_vocal_fixture_update_commit.py plan
commit-medleydb-vocal-fixture-update: scripts/manage_medleydb_vocal_fixture_update_commit.py
	python3 scripts/manage_medleydb_vocal_fixture_update_commit.py commit
push-medleydb-vocal-fixture-update: scripts/manage_medleydb_vocal_fixture_update_commit.py
	python3 scripts/manage_medleydb_vocal_fixture_update_commit.py push

.PHONY: plan-low-bass-keyboard-routing-commit commit-low-bass-keyboard-routing push-low-bass-keyboard-routing
plan-low-bass-keyboard-routing-commit: scripts/manage_low_bass_keyboard_routing_commit.py
	$(PYTHON) scripts/manage_low_bass_keyboard_routing_commit.py plan
commit-low-bass-keyboard-routing: scripts/manage_low_bass_keyboard_routing_commit.py
	$(PYTHON) scripts/manage_low_bass_keyboard_routing_commit.py commit
push-low-bass-keyboard-routing: scripts/manage_low_bass_keyboard_routing_commit.py
	$(PYTHON) scripts/manage_low_bass_keyboard_routing_commit.py push

# Detection measurement checkpoint.
include accuracy_next.mk

.PHONY: plan-makefile-split apply-makefile-split verify-makefile-split publish-makefile-split test-makefile-source
plan-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py plan
apply-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py apply
verify-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py verify
publish-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py publish
test-makefile-source: tests/test_makefile_source.py scripts/makefile_source.py
	$(PYTHON) tests/test_makefile_source.py

include make/temporal_piano_routing.mk
include make/visual_row_contract.mk
include make/routing_duration.mk

.PHONY: plan-makefile-split apply-makefile-split verify-makefile-split stage-makefile-split unstage-makefile-split publish-makefile-split test-makefile-source
plan-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py plan
apply-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py apply
verify-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py verify
stage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py stage
unstage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py unstage
publish-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py publish
test-makefile-source: tests/test_makefile_source.py scripts/makefile_source.py
	$(PYTHON) tests/test_makefile_source.py

.PHONY: plan-makefile-split apply-makefile-split verify-makefile-split stage-makefile-split unstage-makefile-split publish-makefile-split test-makefile-source
plan-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py plan
apply-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py apply
verify-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py verify
stage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py stage
unstage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py unstage
publish-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py publish
test-makefile-source: tests/test_makefile_source.py scripts/makefile_source.py
	$(PYTHON) tests/test_makefile_source.py
