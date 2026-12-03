# Makefile maintenance and publication targets.
.PHONY: plan-makefile-split apply-makefile-split verify-makefile-split stage-makefile-split unstage-makefile-split publish-makefile-split test-makefile-source plan-makefile-cleanup publish-makefile-cleanup
plan-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py plan
apply-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py apply
verify-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py verify
stage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py stage
unstage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py unstage
publish-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py publish
test-makefile-source: tests/test_makefile_source.py scripts/makefile_source.py
	$(PYTHON) tests/test_makefile_source.py
plan-makefile-cleanup: scripts/publish_makefile_cleanup.py
	$(PYTHON) scripts/publish_makefile_cleanup.py plan
publish-makefile-cleanup: scripts/publish_makefile_cleanup.py
	$(PYTHON) scripts/publish_makefile_cleanup.py publish
