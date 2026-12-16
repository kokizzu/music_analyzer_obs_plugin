# Optional model support, runtime configuration, and Windows capture checks.

.PHONY: run-standalone
run-standalone: $(STANDALONE_BIN) scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) standalone $(STANDALONE_BIN)

$(BUILD_DIR)/standalone.o $(BUILD_DIR)/standalone_bass_guitar.o: src/runtime_ini.hpp src/windows_input_capture.hpp src/windows_loopback.hpp src/stereo_downmix.hpp src/capture_diagnostics.hpp src/capture_queue.hpp

$(BUILD_DIR)/standalone_basic_pitch.o: src/standalone.cpp src/analyzer.hpp src/visualizer_renderer.hpp src/runtime_ini.hpp src/standalone_diagnostics.hpp src/standalone_latency.hpp src/standalone_pcm_ingest.hpp src/windows_input_capture.hpp src/windows_loopback.hpp src/stereo_downmix.hpp src/capture_diagnostics.hpp src/capture_queue.hpp src/windows_hardware_control.hpp $(APP_ICON_HEADER) $(SDL2_DEP) scripts/run_with_duration.sh FORCE | $(BUILD_DIR)
	$(SHELL) scripts/run_with_duration.sh standalone_basic_pitch_compile $(CXX) $(CXXFLAGS) $(SDL2_CFLAGS) -DMAO_ENABLE_BASIC_PITCH -DMAO_STANDALONE_WITH_SDL=1 -DMAO_STANDALONE_VERSION=\"$(STANDALONE_VERSION)\" -Isrc -c $< -o $@

$(BUILD_DIR)/music-analyzer-standalone-basic-pitch: $(ANALYZER_TEST_OBJ) $(RENDERER_OBJ) $(BUILD_DIR)/standalone_basic_pitch.o scripts/run_with_duration.sh
	$(SHELL) scripts/run_with_duration.sh standalone_basic_pitch_link $(CXX) -o $@ $(ANALYZER_TEST_OBJ) $(RENDERER_OBJ) $(BUILD_DIR)/standalone_basic_pitch.o $(SDL2_LIBS) -ldl -lm -pthread

.PHONY: standalone-basic-pitch test-standalone-basic-pitch run-standalone-basic-pitch test-standalone-basic-pitch-playback
standalone-basic-pitch: check-standalone-deps $(BUILD_DIR)/music-analyzer-standalone-basic-pitch $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)

test-standalone-basic-pitch: standalone-basic-pitch tests/test_standalone_basic_pitch_cli.py
	$(SHELL) scripts/run_with_duration.sh standalone_basic_pitch_inference env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(BUILD_DIR)/music-analyzer-standalone-basic-pitch --basic-pitch-self-test --basic-pitch-runtime "$(ONNXRUNTIME_LIBRARY)" --basic-pitch-model "$(BASIC_PITCH_ONNX_MODEL)"
	$(SHELL) scripts/run_with_duration.sh standalone_basic_pitch_host env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(BUILD_DIR)/music-analyzer-standalone-basic-pitch --self-test
	$(PYTHON) tests/test_standalone_basic_pitch_cli.py "$(BUILD_DIR)/music-analyzer-standalone-basic-pitch" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

run-standalone-basic-pitch: standalone-basic-pitch
	$(SHELL) scripts/run_with_duration.sh standalone_basic_pitch $(BUILD_DIR)/music-analyzer-standalone-basic-pitch --basic-pitch --basic-pitch-runtime "$(ONNXRUNTIME_LIBRARY)" --basic-pitch-model "$(BASIC_PITCH_ONNX_MODEL)"

test-standalone-basic-pitch-playback: standalone-basic-pitch tests/test_standalone_basic_pitch_playback.py
	$(PYTHON) tests/test_standalone_basic_pitch_playback.py "$(BUILD_DIR)/music-analyzer-standalone-basic-pitch" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

.PHONY: prepare-windows-basic-pitch test-windows-basic-pitch test-windows-basic-pitch-app
prepare-windows-basic-pitch: $(BASIC_PITCH_ONNX_MODEL) scripts/windows_basic_pitch.py
	$(PYTHON) scripts/windows_basic_pitch.py prepare

test-windows-basic-pitch: prepare-windows-basic-pitch scripts/windows_basic_pitch.py
	$(PYTHON) scripts/windows_basic_pitch.py verify

test-windows-basic-pitch-app: prepare-windows-standalone prepare-windows-basic-pitch windows-standalone scripts/windows_basic_pitch.py
	$(PYTHON) scripts/windows_basic_pitch.py app-test

.PHONY: test-runtime-ini test-runtime-ini-windows test-standalone-cli-parser test-standalone-idle-contract test-standalone-diagnostics test-standalone-latency test-sdl-capture-recovery
test-runtime-ini: scripts/test_runtime_ini.py src/runtime_ini.hpp tests/runtime_ini.cpp
	$(PYTHON) scripts/test_runtime_ini.py

test-standalone-cli-parser: $(STANDALONE_BIN) tests/test_standalone_cli_parser.py
	$(PYTHON) tests/test_standalone_cli_parser.py "$(STANDALONE_BIN)"

test-runtime-ini-windows: prepare-windows-standalone prepare-windows-basic-pitch windows-standalone scripts/test_runtime_ini_windows.py
	$(PYTHON) scripts/test_runtime_ini_windows.py

test-standalone-idle-contract: tests/test_standalone_idle_contract.py src/standalone.cpp
	$(PYTHON) tests/test_standalone_idle_contract.py

test-standalone-diagnostics: $(STANDALONE_BIN) tests/test_standalone_diagnostics.py
	$(PYTHON) tests/test_standalone_diagnostics.py "$(STANDALONE_BIN)"

$(BUILD_DIR)/standalone_latency_tests: tests/standalone_latency.cpp src/standalone_latency.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

test-standalone-latency: $(BUILD_DIR)/standalone_latency_tests
	$(BUILD_DIR)/standalone_latency_tests

$(BUILD_DIR)/standalone_pcm_ingestion_tests: tests/standalone_pcm_ingestion.cpp src/standalone_pcm_ingest.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

.PHONY: test-standalone-pcm-ingestion
test-standalone-pcm-ingestion: $(BUILD_DIR)/standalone_pcm_ingestion_tests
	$(BUILD_DIR)/standalone_pcm_ingestion_tests

$(BUILD_DIR)/standalone_audio_recovery_tests: tests/standalone_audio_recovery.cpp src/standalone_audio_recovery.hpp src/capture_diagnostics.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

test-sdl-capture-recovery: $(BUILD_DIR)/standalone_audio_recovery_tests
	$(BUILD_DIR)/standalone_audio_recovery_tests

.PHONY: test-audio-capture-recovery-contract
test-audio-capture-recovery-contract: scripts/test_audio_capture_recovery.py src/standalone.cpp src/windows_input_capture.hpp src/windows_loopback.hpp src/capture_diagnostics.hpp
	$(PYTHON) scripts/test_audio_capture_recovery.py

$(BUILD_DIR)/sdl_capture_backlog_tests: tests/sdl_capture_backlog.cpp src/sdl_capture_backlog.hpp src/capture_diagnostics.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

.PHONY: test-sdl-capture-backlog
test-sdl-capture-backlog: $(BUILD_DIR)/sdl_capture_backlog_tests
	$(BUILD_DIR)/sdl_capture_backlog_tests

$(BUILD_DIR)/stereo_downmix_tests: tests/stereo_downmix.cpp src/stereo_downmix.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

.PHONY: test-stereo-downmix
test-stereo-downmix: $(BUILD_DIR)/stereo_downmix_tests
	$(BUILD_DIR)/stereo_downmix_tests

$(BUILD_DIR)/stereo_downmix_benchmark: tests/stereo_downmix_benchmark.cpp src/stereo_downmix.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

.PHONY: measure-stereo-downmix
measure-stereo-downmix: $(BUILD_DIR)/stereo_downmix_benchmark
	$(BUILD_DIR)/stereo_downmix_benchmark

.PHONY: verify-verbose-audio-logs test-quiet-audio-default test-quiet-audio-runtime
verify-verbose-audio-logs: test-quiet-audio-runtime scripts/verify_verbose_audio_logs.py
	$(PYTHON) scripts/verify_verbose_audio_logs.py

test-quiet-audio-default: scripts/test_quiet_audio_default.py
	$(PYTHON) scripts/test_quiet_audio_default.py

test-quiet-audio-runtime: prepare-windows-standalone prepare-windows-basic-pitch windows-standalone scripts/test_quiet_audio_default.py
	$(PYTHON) scripts/test_quiet_audio_default.py --runtime

.PHONY: test-capture-queue test-windows-native-capture
test-capture-queue: scripts/test_capture_queue.py tests/capture_queue.cpp src/capture_queue.hpp
	$(PYTHON) scripts/test_capture_queue.py

test-windows-native-capture: scripts/test_windows_native_capture.py tests/windows_native_capture.cpp src/windows_input_capture.hpp src/capture_queue.hpp
	$(PYTHON) scripts/test_windows_native_capture.py
# Reviewed-path publication helpers for the standalone runtime slice.
standalone-runtime-commit-paths := GNUmakefile make/standalone_runtime.mk make/sections/analyzer-019.mk make/sections/drums-003.mk src/standalone.cpp src/sdl_capture_backlog.hpp src/stereo_downmix.hpp src/capture_diagnostics.hpp src/standalone_diagnostics.hpp src/standalone_latency.hpp src/standalone_pcm_ingest.hpp src/standalone_audio_recovery.hpp src/runtime_ini.hpp src/windows_loopback.hpp src/windows_input_capture.hpp scripts/windows_standalone.py scripts/windows_basic_pitch.py scripts/verify_windows_runtime_bundle.py scripts/test_runtime_ini.py scripts/test_runtime_ini_windows.py scripts/test_capture_queue.py scripts/test_audio_capture_recovery.py scripts/test_windows_native_capture.py scripts/test_quiet_audio_default.py scripts/verify_verbose_audio_logs.py docs/runtime_configuration.md docs/next_detection_improvements.md docs/windows_standalone.md docs/windows_basic_pitch_evaluation.md docs/windows_native_capture.md MusicAnalyzer.ini.example tests/runtime_ini.cpp tests/capture_queue.cpp tests/windows_native_capture.cpp tests/test_standalone_basic_pitch_cli.py tests/test_standalone_cli_parser.py tests/test_standalone_basic_pitch_playback.py tests/test_standalone_diagnostics.py tests/standalone_latency.cpp tests/standalone_pcm_ingestion.cpp tests/check_standalone_isolation.py tests/standalone_audio_recovery.cpp tests/sdl_capture_backlog.cpp tests/stereo_downmix.cpp

stage-standalone-runtime-changes: COMMIT_MESSAGE=--stage-only
stage-standalone-runtime-changes: COMMIT_PATHS=$(standalone-runtime-commit-paths)
stage-standalone-runtime-changes: commit-verified

commit-standalone-runtime-changes: COMMIT_MESSAGE=feat(standalone): improve config, Basic Pitch, and Windows capture
commit-standalone-runtime-changes: COMMIT_PATHS=$(standalone-runtime-commit-paths)
commit-standalone-runtime-changes: commit-verified
