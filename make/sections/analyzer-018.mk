.PHONY: test-analyzer-source-manifest inspect-analyzer-source-manifest

test-analyzer-source-manifest: tests/test_analyzer_source_manifest.py scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS) src/analyzer.cpp
	$(PYTHON) tests/test_analyzer_source_manifest.py

inspect-analyzer-source-manifest: scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS) src/analyzer.cpp
	$(PYTHON) scripts/analyzer_source.py inspect
