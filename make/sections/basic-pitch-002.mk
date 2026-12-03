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
