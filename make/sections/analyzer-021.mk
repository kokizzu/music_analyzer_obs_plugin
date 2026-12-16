# Analyzer core translation units and their shared test objects.
.PHONY: build-analyzer-source-modules
build-analyzer-source-modules: $(BUILD_DIR)/analyzer.o $(BUILD_DIR)/analyzer_input_mode.o $(BUILD_DIR)/analyzer_window.o

$(BUILD_DIR)/analyzer.o: src/analyzer.cpp src/analyzer_source_manifest.json $(wildcard src/analyzer_*.inc) src/analyzer.hpp src/analyzer_input_mode.hpp src/key_mode_estimator.hpp src/pcm_spectral_tempo.hpp src/pcm_tempo_evidence.hpp src/basic_pitch_vocal_fusion.hpp src/basic_pitch_onnx_worker.hpp src/basic_pitch_pcm_history.hpp $(BTT_SOURCE_DIR)/BTT.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OBS_CFLAGS) -Isrc -I$(BTT_SOURCE_DIR) -c $< -o $@

$(BUILD_DIR)/analyzer_input_mode.o: src/analyzer_input_mode.cpp src/analyzer_input_mode.hpp src/analyzer.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/analyzer_window.o: src/analyzer_window.cpp src/analyzer.hpp src/key_mode_estimator.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/analyzer_input_mode_test.o: src/analyzer_input_mode.cpp src/analyzer_input_mode.hpp src/analyzer.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_window_test.o: src/analyzer_window.cpp src/analyzer.hpp src/key_mode_estimator.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/standalone.o: src/standalone.cpp src/analyzer.hpp src/key_mode_estimator.hpp src/visualizer_renderer.hpp src/standalone_diagnostics.hpp src/standalone_latency.hpp src/standalone_pcm_ingest.hpp src/capture_diagnostics.hpp src/stereo_downmix.hpp src/windows_loopback.hpp $(APP_ICON_HEADER) $(SDL2_DEP) FORCE | $(BUILD_DIR)
	+$(MAKE) check-standalone-deps
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) $(SDL2_CFLAGS) -DMAO_STANDALONE_WITH_SDL=1 -DMAO_STANDALONE_VERSION=\"$(STANDALONE_VERSION)\" -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/standalone_bass_guitar.o: src/standalone.cpp src/analyzer.hpp src/key_mode_estimator.hpp src/visualizer_renderer.hpp src/standalone_diagnostics.hpp src/standalone_latency.hpp src/standalone_pcm_ingest.hpp src/capture_diagnostics.hpp src/stereo_downmix.hpp src/windows_loopback.hpp $(BASS_GUITAR_APP_ICON_HEADER) $(SDL2_DEP) FORCE | $(BUILD_DIR)
	+$(MAKE) check-standalone-deps
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) $(SDL2_CFLAGS) -DMAO_STANDALONE_WITH_SDL=1 -DMAO_STANDALONE_BASS_GUITAR=1 -DMAO_STANDALONE_VERSION=\"$(STANDALONE_VERSION)\" -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(STANDALONE_BIN): $(ANALYZER_TEST_OBJ) $(RENDERER_OBJ) $(BUILD_DIR)/standalone.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ $(SDL2_LIBS) -lm -pthread && mv "$$tmp" "$@"

$(BASS_GUITAR_STANDALONE_BIN): $(ANALYZER_TEST_OBJ) $(RENDERER_OBJ) $(BUILD_DIR)/standalone_bass_guitar.o
	tmp="$@.$$$$.tmp"; $(CXX) -o "$$tmp" $^ $(SDL2_LIBS) -lm -pthread && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_test.o: src/analyzer.cpp src/analyzer_source_manifest.json $(wildcard src/analyzer_*.inc) src/analyzer.hpp src/analyzer_input_mode.hpp src/key_mode_estimator.hpp src/pcm_spectral_tempo.hpp src/pcm_tempo_evidence.hpp src/basic_pitch_vocal_fusion.hpp src/basic_pitch_onnx_worker.hpp src/basic_pitch_pcm_history.hpp $(BTT_SOURCE_DIR)/BTT.h | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -I$(BTT_SOURCE_DIR) -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/btt_%.o: $(BTT_SOURCE_DIR)/src/%.c $(BTT_SOURCE_DIR)/BTT.h | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CC) $(CFLAGS) -fPIC -I$(BTT_SOURCE_DIR) -I$(BTT_SOURCE_DIR)/src -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(ANALYZER_OFFLINE_BUILD_DIR):
	mkdir -p "$@"

$(ANALYZER_OFFLINE_BUILD_DIR)/btt_%.o: $(BTT_SOURCE_DIR)/src/%.c $(BTT_SOURCE_DIR)/BTT.h | $(ANALYZER_OFFLINE_BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CC) $(CFLAGS) -fPIC -I$(BTT_SOURCE_DIR) -I$(BTT_SOURCE_DIR)/src -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_test.o: src/analyzer.cpp src/analyzer_source_manifest.json $(wildcard src/analyzer_*.inc) src/analyzer.hpp src/analyzer_input_mode.hpp src/key_mode_estimator.hpp src/pcm_spectral_tempo.hpp src/pcm_tempo_evidence.hpp | $(ANALYZER_OFFLINE_BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -I$(BTT_SOURCE_DIR) -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_input_mode_test.o: src/analyzer_input_mode.cpp src/analyzer_input_mode.hpp src/analyzer.hpp | $(ANALYZER_OFFLINE_BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_window_test.o: src/analyzer_window.cpp src/analyzer.hpp src/key_mode_estimator.hpp | $(ANALYZER_OFFLINE_BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(BUILD_DIR)/analyzer_internal.o: tests/analyzer_internal.cpp src/analyzer.cpp src/analyzer_source_manifest.json $(wildcard src/analyzer_*.inc) src/analyzer.hpp src/analyzer_input_mode.hpp src/key_mode_estimator.hpp | $(BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -I$(BTT_SOURCE_DIR) -c $< -o "$$tmp" && mv "$$tmp" "$@"

$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_internal.o: tests/analyzer_internal.cpp src/analyzer.cpp src/analyzer_source_manifest.json $(wildcard src/analyzer_*.inc) src/analyzer.hpp src/analyzer_input_mode.hpp src/key_mode_estimator.hpp | $(ANALYZER_OFFLINE_BUILD_DIR)
	tmp="$@.$$$$.tmp"; $(CXX) $(CXXFLAGS) -Isrc -Itests -I$(BTT_SOURCE_DIR) -c $< -o "$$tmp" && mv "$$tmp" "$@"
