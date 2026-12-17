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

.PHONY: inspect-drum-sample-store configure-drum-sample-store
inspect-drum-sample-store: scripts/configure_instrument_sample_store.py
	$(PYTHON) scripts/configure_instrument_sample_store.py --status --link "$(DRUM_SAMPLE_STORE_LINK)" --target "$(DRUM_SAMPLE_STORE)"

configure-drum-sample-store: scripts/configure_instrument_sample_store.py
	$(PYTHON) scripts/configure_instrument_sample_store.py --link "$(DRUM_SAMPLE_STORE_LINK)" --target "$(DRUM_SAMPLE_STORE)"

SAMPLE_BUILD_MIGRATION_PLAN ?= /home/kyz/.local/state/codex/01a115bb-b6d1-7762-b090-d086f78535a1__sample-build-migration.json
.PHONY: plan-externalize-sample-build-directories apply-externalize-sample-build-directories
plan-externalize-sample-build-directories: scripts/migrate_sample_build_directories.py
	$(PYTHON) scripts/migrate_sample_build_directories.py --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --write-plan "$(SAMPLE_BUILD_MIGRATION_PLAN)"

apply-externalize-sample-build-directories: scripts/migrate_sample_build_directories.py
	$(PYTHON) scripts/migrate_sample_build_directories.py --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --apply-plan "$(SAMPLE_BUILD_MIGRATION_PLAN)"
