
.PHONY: measure-basic-pitch-onnx-choir-safe
measure-basic-pitch-onnx-choir-safe: $(BASIC_PITCH_ONNX_CHOIR_SAFE_REPLAY)
	cat "$(BASIC_PITCH_ONNX_CHOIR_SAFE_REPLAY)"

$(BASIC_PITCH_ONNX_CHOIR_STRICT_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.80; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.80; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.80; \
	} > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-choir-strict
measure-basic-pitch-onnx-choir-strict: $(BASIC_PITCH_ONNX_CHOIR_STRICT_REPLAY)
	cat "$(BASIC_PITCH_ONNX_CHOIR_STRICT_REPLAY)"

$(BASIC_PITCH_ONNX_MUSICNET_SAFE_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet MusicNet "$(MUSICNET_EXTRACT_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.70; \
	} > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-musicnet-safe
measure-basic-pitch-onnx-musicnet-safe: $(BASIC_PITCH_ONNX_MUSICNET_SAFE_REPLAY)
	cat "$(BASIC_PITCH_ONNX_MUSICNET_SAFE_REPLAY)"

$(BASIC_PITCH_ONNX_MUSICNET_STRICT_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet MusicNet "$(MUSICNET_EXTRACT_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.80; \
	} > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-musicnet-strict
measure-basic-pitch-onnx-musicnet-strict: $(BASIC_PITCH_ONNX_MUSICNET_STRICT_REPLAY)
	cat "$(BASIC_PITCH_ONNX_MUSICNET_STRICT_REPLAY)"

$(BASIC_PITCH_ONNX_CROSS_DOMAIN_SAFE_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL) | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.85; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.85; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.85; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet MusicNet "$(MUSICNET_EXTRACT_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all 0.85; \
	} > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-cross-domain-safe
measure-basic-pitch-onnx-cross-domain-safe: $(BASIC_PITCH_ONNX_CROSS_DOMAIN_SAFE_REPLAY)
	cat "$(BASIC_PITCH_ONNX_CROSS_DOMAIN_SAFE_REPLAY)"

$(BASIC_PITCH_ONNX_CROSS_DOMAIN_WORKER_SAFE_REPLAY): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL) | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; { \
		printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" worker 0.85; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" worker 0.85; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" worker 0.85; \
		$(BUILD_DIR)/basic_pitch_onnx_musicnet MusicNet "$(MUSICNET_EXTRACT_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" worker 0.85; \
	} > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-cross-domain-worker-safe
measure-basic-pitch-onnx-cross-domain-worker-safe: $(BASIC_PITCH_ONNX_CROSS_DOMAIN_WORKER_SAFE_REPLAY)
	cat "$(BASIC_PITCH_ONNX_CROSS_DOMAIN_WORKER_SAFE_REPLAY)"

$(BASIC_PITCH_ONNX_OWNER_EVIDENCE): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL) scripts/measure_basic_pitch_onnx_owner_evidence.sh | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; $(SHELL) scripts/measure_basic_pitch_onnx_owner_evidence.sh "$(BUILD_DIR)/basic_pitch_onnx_musicnet" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(MUSICNET_EXTRACT_DIR)" > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-owner-evidence
measure-basic-pitch-onnx-owner-evidence: $(BASIC_PITCH_ONNX_OWNER_EVIDENCE)
	cat "$(BASIC_PITCH_ONNX_OWNER_EVIDENCE)"

$(BASIC_PITCH_ONNX_OWNER_EVIDENCE_AUDIT): $(BASIC_PITCH_ONNX_OWNER_EVIDENCE) scripts/summarize_basic_pitch_owner_evidence.py | $(BUILD_DIR)
	$(PYTHON) scripts/summarize_basic_pitch_owner_evidence.py "$(BASIC_PITCH_ONNX_OWNER_EVIDENCE)" --output "$@"

.PHONY: summarize-basic-pitch-onnx-owner-evidence
summarize-basic-pitch-onnx-owner-evidence: $(BASIC_PITCH_ONNX_OWNER_EVIDENCE_AUDIT)
	cat "$(BASIC_PITCH_ONNX_OWNER_EVIDENCE_AUDIT)"

.PHONY: measure-basic-pitch-onnx-musicnet-at-threshold
measure-basic-pitch-onnx-musicnet-at-threshold: $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
	$(BUILD_DIR)/basic_pitch_onnx_musicnet MusicNet "$(MUSICNET_EXTRACT_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"

.PHONY: measure-basic-pitch-onnx-choir-full-at-threshold
measure-basic-pitch-onnx-choir-full-at-threshold: $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
	$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
	$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"; \
	$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" all "$(BASIC_PITCH_ONNX_FUSION_THRESHOLD)"


.PHONY: measure-basic-pitch-sequential-choir
measure-basic-pitch-sequential-choir: $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL)
	@printf 'corpus\tthreshold\twindows\texpected\tnative_hits\tonnx_hits\tfused_hits\tnovel_correct\tnovel_false\n'; \
	$(BUILD_DIR)/basic_pitch_onnx_musicnet DCS "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" sequential 0.80; \
	$(BUILD_DIR)/basic_pitch_onnx_musicnet CSD "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" sequential 0.80; \
	$(BUILD_DIR)/basic_pitch_onnx_musicnet ESMUC "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" sequential 0.80

BASIC_PITCH_ONNX_STRICT_SWEEP ?= $(BUILD_DIR)/basic_pitch_onnx_strict_sweep.tsv

$(BASIC_PITCH_ONNX_STRICT_SWEEP): $(BUILD_DIR)/basic_pitch_onnx_musicnet $(ONNXRUNTIME_LIBRARY) $(BASIC_PITCH_ONNX_MODEL) scripts/measure_basic_pitch_onnx_strict_sweep.sh | $(BUILD_DIR)
	@tmp="$@.$$$$.tmp"; $(SHELL) scripts/measure_basic_pitch_onnx_strict_sweep.sh "$(BUILD_DIR)/basic_pitch_onnx_musicnet" "$(ONNXRUNTIME_LIBRARY)" "$(BASIC_PITCH_ONNX_MODEL)" "$(DAGSTUHL_CHOIRSET_MUSICNET_DIR)" "$(CHORAL_SINGING_DATASET_MUSICNET_DIR)" "$(ESMUC_CHOIR_DATASET_MUSICNET_DIR)" "$(MUSICNET_EXTRACT_DIR)" > "$$tmp" && mv "$$tmp" "$@"

.PHONY: measure-basic-pitch-onnx-strict-sweep
measure-basic-pitch-onnx-strict-sweep: $(BASIC_PITCH_ONNX_STRICT_SWEEP)
	cat "$(BASIC_PITCH_ONNX_STRICT_SWEEP)"

$(BUILD_DIR)/music-analyzer-obs.so: $(PLUGIN_OBJS)
	$(CXX) -shared -o $@ $^ $(OBS_LIBS) -pthread

$(BUILD_DIR)/plugin.o: src/plugin.cpp src/analyzer.hpp src/key_mode_estimator.hpp src/visualizer_renderer.hpp $(SIMDE_DEP) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OBS_CFLAGS) $(LOCAL_SIMDE_CFLAGS) -I$(OBS_INCLUDEDIR)/obs -Isrc -c $< -o $@

$(BUILD_DIR)/beat_this_sidecar_client.o: src/beat_this_sidecar_client.cpp src/beat_this_sidecar_client.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@
