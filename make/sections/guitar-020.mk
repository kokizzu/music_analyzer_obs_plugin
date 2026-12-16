# AG-PT guitar sample preparation and evaluation.
.PHONY: start-agpt-guitar-preparation
start-agpt-guitar-preparation: scripts/start_agpt_guitar_prepare.sh scripts/prepare_agpt_guitar_samples.py
	$(SHELL) scripts/start_agpt_guitar_prepare.sh "$(CURDIR)/scripts/prepare_agpt_guitar_samples.py" "$(AGPT_GUITAR_EXTRACTED_DIR)" "$(AGPT_GUITAR_SAMPLE_DIR)" "$(AGPT_GUITAR_SAMPLE_LIMIT)" "$(AGPT_GUITAR_MIN_GUITAR)" "ffmpeg"

.PHONY: inspect-agpt-guitar-preparation
inspect-agpt-guitar-preparation: scripts/inspect_agpt_guitar_preparation.sh
	$(SHELL) scripts/inspect_agpt_guitar_preparation.sh "$(AGPT_GUITAR_SAMPLE_DIR)" "$(AGPT_GUITAR_MIN_GUITAR)"

.PHONY: start-agpt-guitar-evaluation
start-agpt-guitar-evaluation: scripts/start_agpt_guitar_evaluation.sh
	$(SHELL) scripts/start_agpt_guitar_evaluation.sh "$(MAKE)" "$(AGPT_GUITAR_SAMPLE_DIR)" "$(AGPT_GUITAR_MIN_GUITAR)"

.PHONY: stop-agpt-guitar-evaluation
stop-agpt-guitar-evaluation: scripts/stop_agpt_guitar_evaluation.sh
	$(SHELL) scripts/stop_agpt_guitar_evaluation.sh "$(AGPT_GUITAR_SAMPLE_DIR)"

.PHONY: summarize-agpt-guitar-evaluation
summarize-agpt-guitar-evaluation: scripts/summarize_agpt_guitar_evaluation.py
	@set -- $(wildcard $(BUILD_DIR)/real_note_agpt_guitar_shard_*.out); test "$$1" != "" || { printf '%s\n' "missing AG-PT shard outputs; run test-agpt-guitar-samples first"; exit 2; }; $(PYTHON) scripts/summarize_agpt_guitar_evaluation.py --output "$(AGPT_GUITAR_MEASUREMENT)" --minimum-samples "$(AGPT_GUITAR_MIN_GUITAR)" "$$@"
	@cat "$(AGPT_GUITAR_MEASUREMENT)"
