.PHONY: test-followup-configuration
test-followup-configuration: scripts/test_followup_configuration.py scripts/makefile_source.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	$(PYTHON) scripts/test_followup_configuration.py
