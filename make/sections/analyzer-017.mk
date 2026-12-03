.PHONY: verify-analyzer plan-analyzer-verification-publication stage-analyzer-verification-publication publish-analyzer-verification

# Run the deterministic, model-free analyzer verification set.
verify-analyzer: test-bpm-regression

plan-analyzer-verification-publication: scripts/publish_analyzer_verification.py
	$(PYTHON) scripts/publish_analyzer_verification.py plan

stage-analyzer-verification-publication: scripts/publish_analyzer_verification.py
	$(PYTHON) scripts/publish_analyzer_verification.py stage

publish-analyzer-verification: scripts/publish_analyzer_verification.py
	$(PYTHON) scripts/publish_analyzer_verification.py publish
