
$(BUILD_DIR)/beat_this_sidecar_client_tests.o: tests/beat_this_sidecar_client.cpp src/beat_this_sidecar_client.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/beat_this_sidecar_client_tests: $(BUILD_DIR)/beat_this_sidecar_client.o $(BUILD_DIR)/beat_this_sidecar_client_tests.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ && mv "$$tmp" "$@"

$(BUILD_DIR)/visualizer_renderer.o: src/visualizer_renderer.cpp src/visualizer_renderer.hpp src/analyzer.hpp src/key_mode_estimator.hpp src/fret_control.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/fret_control.o: src/fret_control.cpp src/fret_control.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/fret_control_tests.o: tests/fret_control.cpp src/fret_control.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/fret_control_tests: $(BUILD_DIR)/fret_control.o $(BUILD_DIR)/fret_control_tests.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ && mv "$$tmp" "$@"

$(BUILD_DIR)/visualizer_renderer_tests.o: tests/visualizer_renderer.cpp src/visualizer_renderer.cpp src/visualizer_renderer.hpp src/analyzer.hpp src/key_mode_estimator.hpp src/fret_control.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/visualizer_renderer_tests: $(BUILD_DIR)/visualizer_renderer_tests.o $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/visualizer_renderer.o $(BUILD_DIR)/fret_control.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_smoke.o: tests/analyzer_smoke.cpp src/analyzer.hpp src/key_mode_estimator.hpp tests/analyzer_test_utils.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_allocation_profile.o: tests/analyzer_allocation_profile.cpp src/analyzer.hpp src/key_mode_estimator.hpp src/pcm_spectral_tempo.hpp src/pcm_tempo_evidence.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_allocation_profile: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/analyzer_allocation_profile.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(BUILD_DIR)/pcm_spectral_cache_tests.o: tests/pcm_spectral_cache.cpp src/pcm_spectral_tempo.hpp src/pcm_tempo_evidence.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/pcm_spectral_cache_tests: $(BUILD_DIR)/pcm_spectral_cache_tests.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm && mv "$$tmp" "$@"

$(BUILD_DIR)/pcm_tempo_engine_context.o: tests/pcm_tempo_engine_context.cpp src/analyzer.hpp src/key_mode_estimator.hpp src/pcm_spectral_tempo.hpp src/pcm_tempo_evidence.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/pcm_tempo_engine_context: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/pcm_tempo_engine_context.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_sample_rates.o: tests/analyzer_sample_rates.cpp src/analyzer.hpp src/key_mode_estimator.hpp tests/analyzer_test_utils.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_sample_rates: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/analyzer_sample_rates.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_input_safety.o: tests/analyzer_input_safety.cpp src/analyzer.hpp src/key_mode_estimator.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_input_safety: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/analyzer_input_safety.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_window_settings.o: tests/analyzer_window_settings.cpp src/analyzer.hpp src/key_mode_estimator.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_window_settings: $(BUILD_DIR)/analyzer_window.o $(BUILD_DIR)/analyzer_window_settings.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

.PHONY: test-analyzer-window-settings
test-analyzer-window-settings: $(BUILD_DIR)/analyzer_window_settings
	$(BUILD_DIR)/analyzer_window_settings

.PHONY: test-analyzer-cmake-window-split
test-analyzer-cmake-window-split: scripts/test_cmake_analyzer_window_split.py CMakeLists.txt src/analyzer_source_manifest.json src/analyzer_input_mode.cpp src/analyzer_window.cpp src/analyzer.hpp
	$(PYTHON) scripts/test_cmake_analyzer_window_split.py

$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_smoke.o: tests/analyzer_smoke.cpp src/analyzer.hpp src/key_mode_estimator.hpp tests/analyzer_test_utils.hpp | $(ANALYZER_OFFLINE_BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_cases.o: tests/analyzer_cases.cpp src/analyzer.hpp src/key_mode_estimator.hpp tests/analyzer_test_utils.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/key_mode_estimator_tests.o: tests/key_mode_estimator.cpp src/key_mode_estimator.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/key_mode_estimator_tests: $(BUILD_DIR)/key_mode_estimator_tests.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_smoke: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/analyzer_smoke.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_smoke: $(ANALYZER_OFFLINE_TEST_OBJ) $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_smoke.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"


$(BUILD_DIR)/analyzer_internal: $(BUILD_DIR)/analyzer_internal.o $(BUILD_DIR)/analyzer_input_mode_test.o $(BUILD_DIR)/analyzer_window_test.o $(BTT_OBJS) $(BASIC_PITCH_RUNTIME_OBJS)
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_internal: $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_internal.o $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_input_mode_test.o $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_window_test.o $(ANALYZER_OFFLINE_BTT_OBJS)
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_cases: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/analyzer_cases.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_long_run_soak.o: tests/analyzer_long_run_soak.cpp src/analyzer.hpp src/key_mode_estimator.hpp tests/analyzer_test_utils.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_long_run_soak: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/analyzer_long_run_soak.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ -lm -pthread && mv "$$tmp" "$@"

$(BTT_PROBE): tests/btt_tempo_probe.c $(BTT_SOURCE_DIR)/BTT.h $(BTT_SOURCE_DIR)/demos/offline/MKAiff.c $(wildcard $(BTT_SOURCE_DIR)/src/*.c) | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CC) $(CFLAGS) -I$(BTT_SOURCE_DIR) -I$(BTT_SOURCE_DIR)/demos/offline $^ -lm -o "$$tmp" && mv "$$tmp" "$@"
