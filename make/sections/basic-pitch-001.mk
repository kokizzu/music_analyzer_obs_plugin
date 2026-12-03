
android-bass-guitar:
	ANDROID_HOME="$(ANDROID_SDK_ROOT)" ANDROID_SDK_ROOT="$(ANDROID_SDK_ROOT)" $(GRADLE) -p android :app:assembleBassGuitarDebug

android-lint:
	ANDROID_HOME="$(ANDROID_SDK_ROOT)" ANDROID_SDK_ROOT="$(ANDROID_SDK_ROOT)" $(GRADLE) -p android :app:lintCompleteDebug :app:lintBassGuitarDebug

android-check: tests/check_android_project.py
	$(PYTHON) tests/check_android_project.py

deps: $(SIMDE_LOCAL_HEADER)

check-standalone-deps:
	@test -f "$(if $(SDL2_SYSTEM_HEADER),$(SDL2_SYSTEM_HEADER),$(SDL2_LOCAL_HEADER))"

install-standalone-deps: $(SDL2_DEP)

$(SIMDE_LOCAL_HEADER): | $(DEPS_DIR)
	cd $(DEPS_DIR) && apt-get download libsimde-dev
	dpkg-deb -x $(DEPS_DIR)/libsimde-dev_*.deb $(DEPS_DIR)

$(SDL2_LOCAL_HEADER): | $(DEPS_DIR)
	cd $(DEPS_DIR) && apt-get download libsdl2-dev
	dpkg-deb -x $(DEPS_DIR)/libsdl2-dev_*.deb $(DEPS_DIR)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(DEPS_DIR): | $(BUILD_DIR)
	mkdir -p $(DEPS_DIR)

# Optional research-only ONNX probe.  It is deliberately not a prerequisite of
# `all` or `install-user`: the live fusion path must first pass protected-corpus
# gates and run off the OBS audio thread.
$(ONNXRUNTIME_HEADER) $(BASIC_PITCH_ONNX_MODEL): scripts/download_basic_pitch_onnx_probe.sh | $(BUILD_DIR)
	$(SHELL) scripts/download_basic_pitch_onnx_probe.sh "$(ONNXRUNTIME_VERSION)" "$(ONNXRUNTIME_ROOT)" "$(BASIC_PITCH_ONNX_MODEL)"

$(BUILD_DIR)/basic_pitch_onnx_probe.o: tests/basic_pitch_onnx_probe.cpp $(ONNXRUNTIME_HEADER) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -I"$(ONNXRUNTIME_ROOT)/include" -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_probe: $(BUILD_DIR)/basic_pitch_onnx_probe.o
	$(CXX) -o $@ $^ -ldl

.PHONY: test-basic-pitch-onnx-probe
test-basic-pitch-onnx-probe: $(BUILD_DIR)/basic_pitch_onnx_probe $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	$(BUILD_DIR)/basic_pitch_onnx_probe "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

$(BUILD_DIR)/basic_pitch_onnx_runtime.o: src/basic_pitch_onnx_runtime.cpp src/basic_pitch_onnx_runtime.hpp $(ONNXRUNTIME_HEADER) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -I"$(ONNXRUNTIME_ROOT)/include" -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_runtime_tests.o: tests/basic_pitch_onnx_runtime.cpp src/basic_pitch_onnx_runtime.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_runtime_tests: $(BUILD_DIR)/basic_pitch_onnx_runtime.o $(BUILD_DIR)/basic_pitch_onnx_runtime_tests.o
	$(CXX) -o $@ $^ -ldl

.PHONY: test-basic-pitch-onnx-runtime
test-basic-pitch-onnx-runtime: $(BUILD_DIR)/basic_pitch_onnx_runtime_tests $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	$(BUILD_DIR)/basic_pitch_onnx_runtime_tests "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

$(BUILD_DIR)/basic_pitch_onnx_signal_tests.o: tests/basic_pitch_onnx_signal.cpp src/basic_pitch_onnx_runtime.hpp src/basic_pitch_onnx_decoder.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_signal_tests: $(BUILD_DIR)/basic_pitch_onnx_runtime.o $(BUILD_DIR)/basic_pitch_onnx_decoder.o $(BUILD_DIR)/basic_pitch_onnx_signal_tests.o
	$(CXX) -o $@ $^ -ldl

.PHONY: test-basic-pitch-onnx-signal
test-basic-pitch-onnx-signal: $(BUILD_DIR)/basic_pitch_onnx_signal_tests $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	$(BUILD_DIR)/basic_pitch_onnx_signal_tests "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

$(BUILD_DIR)/basic_pitch_onnx_decoder.o: src/basic_pitch_onnx_decoder.cpp src/basic_pitch_onnx_decoder.hpp src/basic_pitch_onnx_runtime.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_decoder_tests.o: tests/basic_pitch_onnx_decoder.cpp src/basic_pitch_onnx_decoder.hpp src/basic_pitch_onnx_runtime.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_decoder_tests: $(BUILD_DIR)/basic_pitch_onnx_decoder.o $(BUILD_DIR)/basic_pitch_onnx_decoder_tests.o
	$(CXX) -o $@ $^

.PHONY: test-basic-pitch-onnx-decoder
test-basic-pitch-onnx-decoder: $(BUILD_DIR)/basic_pitch_onnx_decoder_tests
	$(BUILD_DIR)/basic_pitch_onnx_decoder_tests

$(BUILD_DIR)/basic_pitch_onnx_worker.o: src/basic_pitch_onnx_worker.cpp src/basic_pitch_onnx_worker.hpp src/basic_pitch_onnx_runtime.hpp src/basic_pitch_onnx_decoder.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_worker_tests.o: tests/basic_pitch_onnx_worker.cpp src/basic_pitch_onnx_worker.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_worker_tests: $(BUILD_DIR)/basic_pitch_onnx_runtime.o $(BUILD_DIR)/basic_pitch_onnx_decoder.o $(BUILD_DIR)/basic_pitch_onnx_worker.o $(BUILD_DIR)/basic_pitch_onnx_worker_tests.o
	$(CXX) -o $@ $^ -ldl -pthread

.PHONY: test-basic-pitch-onnx-worker
test-basic-pitch-onnx-worker: $(BUILD_DIR)/basic_pitch_onnx_worker_tests $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	$(BUILD_DIR)/basic_pitch_onnx_worker_tests "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

$(BUILD_DIR)/basic_pitch_pcm_history.o: src/basic_pitch_pcm_history.cpp src/basic_pitch_pcm_history.hpp src/basic_pitch_onnx_runtime.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_pcm_history_tests.o: tests/basic_pitch_pcm_history.cpp src/basic_pitch_pcm_history.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_pcm_history_tests: $(BUILD_DIR)/basic_pitch_pcm_history.o $(BUILD_DIR)/basic_pitch_pcm_history_tests.o
	$(CXX) -o $@ $^

.PHONY: test-basic-pitch-pcm-history
test-basic-pitch-pcm-history: $(BUILD_DIR)/basic_pitch_pcm_history_tests
	$(BUILD_DIR)/basic_pitch_pcm_history_tests

$(BUILD_DIR)/basic_pitch_vocal_fusion_tests.o: tests/basic_pitch_vocal_fusion.cpp src/basic_pitch_vocal_fusion.hpp src/analyzer.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_vocal_fusion_tests: $(BUILD_DIR)/basic_pitch_vocal_fusion_tests.o
	$(CXX) -o $@ $^

.PHONY: test-basic-pitch-vocal-fusion
test-basic-pitch-vocal-fusion: $(BUILD_DIR)/basic_pitch_vocal_fusion_tests
	$(BUILD_DIR)/basic_pitch_vocal_fusion_tests

.PHONY: test-basic-pitch-onnx inspect-basic-pitch-owner-evidence-core diagnose-basic-pitch-owner-evidence-asan
test-basic-pitch-onnx: test-basic-pitch-onnx-probe test-basic-pitch-onnx-runtime test-basic-pitch-onnx-signal test-basic-pitch-onnx-decoder test-basic-pitch-onnx-worker test-basic-pitch-pcm-history test-basic-pitch-vocal-fusion


inspect-basic-pitch-owner-evidence-core: $(BUILD_DIR)/basic_pitch_onnx_musicnet scripts/inspect_basic_pitch_core.sh
	$(SHELL) scripts/inspect_basic_pitch_core.sh "$(BUILD_DIR)/basic_pitch_onnx_musicnet" core

BASIC_PITCH_OWNER_EVIDENCE_ASAN_LOG ?= $(BUILD_DIR)/basic_pitch_owner_evidence_asan.log

diagnose-basic-pitch-owner-evidence-asan: $(BUILD_DIR)/basic_pitch_onnx_musicnet scripts/run_basic_pitch_owner_evidence_asan.sh
	$(SHELL) scripts/run_basic_pitch_owner_evidence_asan.sh "$(MAKE)" "$(BUILD_DIR)/basic_pitch_onnx_musicnet" "$(CXXFLAGS)" "$(LDFLAGS)" "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" "$(BASIC_PITCH_OWNER_EVIDENCE_ASAN_LOG)"

BASIC_PITCH_ONNX_CHOIR_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_choir_replay.tsv
BASIC_PITCH_ONNX_FUSION_THRESHOLD ?= 0.30

$(BUILD_DIR)/basic_pitch_onnx_musicnet.o: tests/basic_pitch_onnx_musicnet.cpp src/basic_pitch_onnx_runtime.hpp src/basic_pitch_onnx_decoder.hpp src/basic_pitch_pcm_history.hpp src/basic_pitch_vocal_fusion.hpp tests/analyzer_musicnet.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -Itests -I$(BTT_SOURCE_DIR) -c $< -o $@

$(BUILD_DIR)/basic_pitch_onnx_musicnet: $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/basic_pitch_onnx_musicnet.o
	$(CXX) $(LDFLAGS) -o $@ $^ -ldl -lm -pthread

$(BASIC_PITCH_ONNX_CHOIR_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" true-miss "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" true-miss "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" true-miss "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
	} > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-choir
measure-basic-pitch-onnx-choir: $(BASIC_PITCH_ONNX_CHOIR_REPLAY)
	cat "$(BASIC_PITCH_ONNX_CHOIR_REPLAY)"

BASIC_PITCH_ONNX_CHOIR_FULL_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_choir_full_replay.tsv
BASIC_PITCH_ONNX_CHOIR_SAFE_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_choir_safe_replay.tsv
BASIC_PITCH_ONNX_CHOIR_STRICT_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_choir_strict_replay.tsv
BASIC_PITCH_ONNX_MUSICNET_SAFE_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_musicnet_safe_replay.tsv
