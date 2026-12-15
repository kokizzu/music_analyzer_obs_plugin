.PHONY: test-bpm-moving-window-contract test-live-bpm-selection test-bpm-display-stability test-bpm-regression test-analyzer-bpm-dynamics test-analyzer-state-resets

test-bpm-moving-window-contract: tests/test_bpm_moving_window_contract.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS) src/analyzer.hpp
	$(PYTHON) tests/test_bpm_moving_window_contract.py

test-live-bpm-selection: tests/test_live_bpm_selection.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) tests/test_live_bpm_selection.py

$(BUILD_DIR)/bpm_display_stability_tests: tests/bpm_display_stability.cpp src/bpm_display_stability.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -Itests $< -o $@

test-bpm-display-stability: $(BUILD_DIR)/bpm_display_stability_tests
	$(BUILD_DIR)/bpm_display_stability_tests

# These deterministic checks need no corpus, network access, or downloaded model.
test-bpm-regression: test-backbeat-tempo test-bpm-moving-window-contract test-live-bpm-selection test-tempo-candidate-gate test-pcm-tempo-score-cache test-bpm-display-stability test-analyze-egmd-tempo

test-analyzer-bpm-dynamics: $(BUILD_DIR)/analyzer_cases scripts/run_with_duration.sh
	MUSIC_ANALYZER_CASE_GROUP=bpm-dynamics $(RUN_WITH_DURATION) analyzer_bpm_dynamics $(BUILD_DIR)/analyzer_cases

test-analyzer-state-resets: $(BUILD_DIR)/analyzer_cases scripts/run_with_duration.sh
	MUSIC_ANALYZER_CASE_GROUP=state-resets $(RUN_WITH_DURATION) analyzer_state_resets $(BUILD_DIR)/analyzer_cases
