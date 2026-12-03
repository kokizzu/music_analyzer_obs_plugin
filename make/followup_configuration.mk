.PHONY: test-followup-configuration
test-followup-configuration: scripts/test_followup_configuration.py scripts/makefile_source.py
	$(PYTHON) scripts/test_followup_configuration.py
