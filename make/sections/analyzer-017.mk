.PHONY: verify-analyzer plan-analyzer-verification-publication stage-analyzer-verification-publication publish-analyzer-verification

# Run the deterministic, model-free analyzer verification set.
verify-analyzer: test-bpm-regression

plan-analyzer-verification-publication: scripts/publish_analyzer_verification.py
	$(PYTHON) scripts/publish_analyzer_verification.py plan

stage-analyzer-verification-publication: scripts/publish_analyzer_verification.py
	$(PYTHON) scripts/publish_analyzer_verification.py stage

publish-analyzer-verification: scripts/publish_analyzer_verification.py
	$(PYTHON) scripts/publish_analyzer_verification.py publish
.PHONY: test-analyzer-smoke-offline test-analyzer-internal-offline measure-bpm-audio-fixtures
.PHONY: test-measure-bpm-audio-fixtures-script
.PHONY: stage-analyzer-offline-changes publish-analyzer-offline-changes
test-analyzer-smoke-offline: $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_smoke scripts/run_analyzer_smoke_offline.py
	python3 scripts/run_analyzer_smoke_offline.py "$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_smoke"

test-analyzer-internal-offline: $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_internal scripts/run_analyzer_smoke_offline.py
	python3 scripts/run_analyzer_smoke_offline.py "$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_internal"

measure-bpm-audio-fixtures: $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_maestro scripts/measure_bpm_audio_fixtures.py
	python3 scripts/measure_bpm_audio_fixtures.py --binary "$(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_maestro" --fixture "Ballroom=$(BALLROOM_TEMPO_FIXTURE_DIR)" --fixture "GTZAN-Rhythm=$(GTZAN_RHYTHM_TEMPO_FIXTURE_DIR)" --discover-under "$(BUILD_DIR)" --discover-under "$(CANDOMBE_TEMPO_FIXTURE_DIR)" --discover-under "$(FILOBASS_TEMPO_FIXTURE_DIR)" --discover-under "$(KRAISLER_TEMPO_FIXTURE_DIR)" --required-recordings 5 --scan-recordings 20 --sweep-windows 3 6 10 --cadences offline live --tolerance 8 --min-pass-percent 0 --diagnostics-dir "$(BUILD_DIR)/bpm-cadence-comparison"

test-measure-bpm-audio-fixtures-script: tests/test_measure_bpm_audio_fixtures.py scripts/measure_bpm_audio_fixtures.py
	$(PYTHON) tests/test_measure_bpm_audio_fixtures.py

stage-analyzer-offline-changes:
	python3 scripts/publish_analyzer_offline.py stage

publish-analyzer-offline-changes:
	python3 scripts/publish_analyzer_offline.py publish
