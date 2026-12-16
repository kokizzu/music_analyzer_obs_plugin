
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

.PHONY: test-basic-pitch-onnx-worker-soak
test-basic-pitch-onnx-worker-soak: $(BUILD_DIR)/basic_pitch_onnx_worker_tests $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	$(BUILD_DIR)/basic_pitch_onnx_worker_tests "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" --soak "$(BASIC_PITCH_WORKER_SOAK_CYCLES)" "$(BASIC_PITCH_WORKER_SOAK_SUBMISSIONS)"

# Keep sanitizer objects separate from the normal plugin/test build.
BASIC_PITCH_WORKER_TSAN_DIR ?= $(BUILD_DIR)/basic_pitch_worker_tsan
BASIC_PITCH_WORKER_TSAN_FLAGS ?= -O1 -g -fno-omit-frame-pointer -fsanitize=thread
# GCC TSan's fixed shadow layout collides with randomized mappings on this host.
BASIC_PITCH_WORKER_TSAN_RUNNER ?= setarch x86_64 -R

$(BASIC_PITCH_WORKER_TSAN_DIR): | $(BUILD_DIR)
	mkdir -p "$@"

$(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_runtime.o: src/basic_pitch_onnx_runtime.cpp src/basic_pitch_onnx_runtime.hpp $(ONNXRUNTIME_HEADER) | $(BASIC_PITCH_WORKER_TSAN_DIR)
	$(CXX) $(CXXFLAGS) $(BASIC_PITCH_WORKER_TSAN_FLAGS) -I"$(ONNXRUNTIME_ROOT)/include" -Isrc -c $< -o $@

$(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_decoder.o: src/basic_pitch_onnx_decoder.cpp src/basic_pitch_onnx_decoder.hpp src/basic_pitch_onnx_runtime.hpp | $(BASIC_PITCH_WORKER_TSAN_DIR)
	$(CXX) $(CXXFLAGS) $(BASIC_PITCH_WORKER_TSAN_FLAGS) -Isrc -c $< -o $@

$(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_worker.o: src/basic_pitch_onnx_worker.cpp src/basic_pitch_onnx_worker.hpp src/basic_pitch_onnx_runtime.hpp src/basic_pitch_onnx_decoder.hpp | $(BASIC_PITCH_WORKER_TSAN_DIR)
	$(CXX) $(CXXFLAGS) $(BASIC_PITCH_WORKER_TSAN_FLAGS) -Isrc -c $< -o $@

$(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_worker_tests.o: tests/basic_pitch_onnx_worker.cpp src/basic_pitch_onnx_worker.hpp src/basic_pitch_onnx_runtime.hpp | $(BASIC_PITCH_WORKER_TSAN_DIR)
	$(CXX) $(CXXFLAGS) $(BASIC_PITCH_WORKER_TSAN_FLAGS) -Isrc -c $< -o $@

$(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_worker_tests: $(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_runtime.o $(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_decoder.o $(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_worker.o $(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_worker_tests.o
	$(CXX) $(CXXFLAGS) $(BASIC_PITCH_WORKER_TSAN_FLAGS) -o $@ $^ -ldl -pthread

.PHONY: test-basic-pitch-onnx-worker-tsan
test-basic-pitch-onnx-worker-tsan: $(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_worker_tests $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	TSAN_OPTIONS=halt_on_error=1:second_deadlock_stack=1 $(BASIC_PITCH_WORKER_TSAN_RUNNER) $(BASIC_PITCH_WORKER_TSAN_DIR)/basic_pitch_onnx_worker_tests "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)"

$(BUILD_DIR)/basic_pitch_result_timing_tests: tests/basic_pitch_result_timing.cpp src/basic_pitch_result_timing.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

.PHONY: test-basic-pitch-result-timing
test-basic-pitch-result-timing: $(BUILD_DIR)/basic_pitch_result_timing_tests
	$(BUILD_DIR)/basic_pitch_result_timing_tests

$(BUILD_DIR)/basic_pitch_pcm_history.o: src/basic_pitch_pcm_history.cpp src/basic_pitch_pcm_history.hpp src/basic_pitch_onnx_runtime.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_pcm_history_tests.o: tests/basic_pitch_pcm_history.cpp src/basic_pitch_pcm_history.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(BUILD_DIR)/basic_pitch_pcm_history_tests: $(BUILD_DIR)/basic_pitch_pcm_history.o $(BUILD_DIR)/basic_pitch_pcm_history_tests.o
	$(CXX) -o $@ $^

.PHONY: test-basic-pitch-pcm-history
test-basic-pitch-pcm-history: $(BUILD_DIR)/basic_pitch_pcm_history_tests
	$(BUILD_DIR)/basic_pitch_pcm_history_tests

$(BUILD_DIR)/basic_pitch_vocal_fusion_tests.o: tests/basic_pitch_vocal_fusion.cpp src/basic_pitch_vocal_fusion.hpp src/analyzer.hpp src/key_mode_estimator.hpp | $(BUILD_DIR)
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

BASIC_PITCH_ONNX_MUSICNET_STRICT_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_musicnet_strict_replay.tsv
BASIC_PITCH_ONNX_CROSS_DOMAIN_SAFE_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_cross_domain_safe_replay.tsv
BASIC_PITCH_ONNX_CROSS_DOMAIN_WORKER_SAFE_REPLAY ?= $(BUILD_DIR)/basic_pitch_onnx_cross_domain_worker_safe_replay.tsv
BASIC_PITCH_ONNX_OWNER_EVIDENCE ?= $(BUILD_DIR)/basic_pitch_onnx_owner_evidence.tsv
BASIC_PITCH_ONNX_OWNER_EVIDENCE_AUDIT ?= $(BUILD_DIR)/basic_pitch_onnx_owner_evidence_audit.txt

$(BASIC_PITCH_ONNX_CHOIR_FULL_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
	} > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-choir-full
measure-basic-pitch-onnx-choir-full: $(BASIC_PITCH_ONNX_CHOIR_FULL_REPLAY)
	cat "$(BASIC_PITCH_ONNX_CHOIR_FULL_REPLAY)"

$(BASIC_PITCH_ONNX_CHOIR_SAFE_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.70; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.70; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.70; \
	} > "$$tmp" && mv "$$tmp" "$@"
