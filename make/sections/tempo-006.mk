

measure-beat-this-filobass: install-beat-this-diagnostic prepare-filobass-tempo-fixture scripts/measure_beat_this_bpm.py
	env TORCH_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" XDG_CACHE_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" $(PYTHON) scripts/measure_beat_this_bpm.py --root "$(FILOBASS_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_FILOBASS_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)"

measure-beat-this-rolling-ballroom: install-beat-this-diagnostic prepare-ballroom-tempo-fixture scripts/measure_beat_this_rolling_bpm.py
	env TORCH_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" XDG_CACHE_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" $(PYTHON) scripts/measure_beat_this_rolling_bpm.py --root "$(BALLROOM_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_ROLLING_BALLROOM_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)"

measure-beat-this-rolling-filobass: install-beat-this-diagnostic prepare-filobass-tempo-fixture scripts/measure_beat_this_rolling_bpm.py
	env TORCH_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" XDG_CACHE_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" $(PYTHON) scripts/measure_beat_this_rolling_bpm.py --root "$(FILOBASS_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_ROLLING_FILOBASS_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)"

measure-beat-this-continuous-ballroom: install-beat-this-diagnostic prepare-ballroom-tempo-fixture scripts/measure_beat_this_rolling_bpm.py
	env TORCH_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" XDG_CACHE_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" $(PYTHON) scripts/measure_beat_this_rolling_bpm.py --root "$(BALLROOM_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_CONTINUOUS_BALLROOM_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)" --cadence-seconds 10 --minimum-stable-seconds 10

measure-beat-this-continuous-filobass: install-beat-this-diagnostic prepare-filobass-tempo-fixture scripts/measure_beat_this_rolling_bpm.py
	env TORCH_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" XDG_CACHE_HOME="$(BEAT_THIS_DIAGNOSTIC_ROOT)/cache" $(PYTHON) scripts/measure_beat_this_rolling_bpm.py --root "$(FILOBASS_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_CONTINUOUS_FILOBASS_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)" --cadence-seconds 10 --minimum-stable-seconds 10

measure-beat-this-sidecar-ballroom: install-beat-this-diagnostic prepare-ballroom-tempo-fixture scripts/measure_beat_this_live_sidecar.py
	+$(MAKE) measure-beat-this-sidecar-ballroom-prepared

measure-beat-this-sidecar-ballroom-prepared: scripts/measure_beat_this_live_sidecar.py
	$(PYTHON) scripts/measure_beat_this_live_sidecar.py --root "$(BALLROOM_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_SIDECAR_BALLROOM_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)" --start "$(BEAT_THIS_SIDECAR_REPLAY_START)" --limit "$(BEAT_THIS_SIDECAR_REPLAY_LIMIT)"

measure-beat-this-sidecar-filobass: install-beat-this-diagnostic prepare-filobass-tempo-fixture scripts/measure_beat_this_live_sidecar.py
	+$(MAKE) measure-beat-this-sidecar-filobass-prepared

measure-beat-this-sidecar-filobass-prepared: scripts/measure_beat_this_live_sidecar.py
	$(PYTHON) scripts/measure_beat_this_live_sidecar.py --root "$(FILOBASS_TEMPO_FIXTURE_DIR)" --output "$(BEAT_THIS_SIDECAR_FILOBASS_LOG)" --runtime-root "$(BEAT_THIS_RUNTIME_ROOT)" --model-cache-root "$(BEAT_THIS_DIAGNOSTIC_ROOT)" --checkpoint "$(BEAT_THIS_DIAGNOSTIC_MODEL)" --start "$(BEAT_THIS_SIDECAR_REPLAY_START)" --limit "$(BEAT_THIS_SIDECAR_REPLAY_LIMIT)"

summarize-beat-this-sidecar-ballroom: scripts/summarize_beat_this_sidecar_replay.py $(BEAT_THIS_SIDECAR_BALLROOM_LOG)
	$(PYTHON) scripts/summarize_beat_this_sidecar_replay.py "$(BEAT_THIS_SIDECAR_BALLROOM_LOG)" --output "$(BEAT_THIS_SIDECAR_BALLROOM_AUDIT)"
	cat "$(BEAT_THIS_SIDECAR_BALLROOM_AUDIT)"

summarize-beat-this-sidecar-filobass: scripts/summarize_beat_this_sidecar_replay.py $(BEAT_THIS_SIDECAR_FILOBASS_SHARD_LOGS)
	$(PYTHON) scripts/summarize_beat_this_sidecar_replay.py $(BEAT_THIS_SIDECAR_FILOBASS_SHARD_LOGS) --output "$(BEAT_THIS_SIDECAR_FILOBASS_AUDIT)"
	cat "$(BEAT_THIS_SIDECAR_FILOBASS_AUDIT)"

audit-beat-this-continuous-interval-gate: scripts/audit_beat_this_continuous_interval_gate.py $(BEAT_THIS_CONTINUOUS_BALLROOM_LOG) $(BEAT_THIS_CONTINUOUS_FILOBASS_LOG) | $(BUILD_DIR)
	$(PYTHON) scripts/audit_beat_this_continuous_interval_gate.py "$(BEAT_THIS_CONTINUOUS_BALLROOM_LOG)" "$(BEAT_THIS_CONTINUOUS_FILOBASS_LOG)" --output "$(BEAT_THIS_CONTINUOUS_INTERVAL_GATE_AUDIT)"
	cat "$(BEAT_THIS_CONTINUOUS_INTERVAL_GATE_AUDIT)"

test-audit-beat-this-continuous-interval-gate: scripts/audit_beat_this_continuous_interval_gate.py tests/test_audit_beat_this_continuous_interval_gate.py
	$(PYTHON) tests/test_audit_beat_this_continuous_interval_gate.py

summarize-beat-this-gtzan-rhythm: scripts/summarize_beat_this_bpm.py $(BEAT_THIS_DIAGNOSTIC_LOG)
	$(PYTHON) scripts/summarize_beat_this_bpm.py --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BEAT_THIS_DIAGNOSTIC_LOG)"

summarize-beat-this-real-tempo: scripts/summarize_beat_this_bpm.py $(BEAT_THIS_BALLROOM_LOG) $(BEAT_THIS_FILOBASS_LOG)
	$(PYTHON) scripts/summarize_beat_this_bpm.py --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BEAT_THIS_BALLROOM_LOG)"
	$(PYTHON) scripts/summarize_beat_this_bpm.py --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BEAT_THIS_FILOBASS_LOG)"

summarize-beat-this-rolling-tempo: scripts/summarize_beat_this_bpm.py $(BEAT_THIS_ROLLING_BALLROOM_LOG) $(BEAT_THIS_ROLLING_FILOBASS_LOG)
	$(PYTHON) scripts/summarize_beat_this_bpm.py --prefix "Beat This rolling tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BEAT_THIS_ROLLING_BALLROOM_LOG)"
	$(PYTHON) scripts/summarize_beat_this_bpm.py --prefix "Beat This rolling tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BEAT_THIS_ROLLING_FILOBASS_LOG)"

summarize-permissive-beat-tracker-gtzan-rhythm: scripts/inspect_tempo_confidence_calibration.py $(BTT_GTZAN_RHYTHM_LOG)
	$(PYTHON) scripts/inspect_tempo_confidence_calibration.py --prefix "BTT tempo diag" --tolerance "$(BPM_DIAG_TOLERANCE)" "$(BTT_GTZAN_RHYTHM_LOG)"

.PHONY: inspect-tempo-tracker-consensus test-inspect-tempo-tracker-consensus inspect-three-tempo-tracker-consensus inspect-high-tempo-three-tracker-consensus test-inspect-three-tempo-tracker-consensus
inspect-tempo-tracker-consensus: scripts/inspect_tempo_tracker_consensus.py $(BALLROOM_BPM_LOG) $(BTT_BALLROOM_LOG) $(FILOBASS_BPM_LOG) $(BTT_FILOBASS_LOG) $(GTZAN_RHYTHM_BPM_LOG) $(BTT_GTZAN_RHYTHM_LOG)
	$(PYTHON) scripts/inspect_tempo_tracker_consensus.py --tolerance "$(BPM_DIAG_TOLERANCE)" --phase-gates "$(TEMPO_CONSENSUS_PHASE_GATES)" --btt-gates "$(TEMPO_CONSENSUS_BTT_GATES)" --agreement-gates "$(TEMPO_CONSENSUS_AGREEMENT_GATES)" --corpus Ballroom "$(BALLROOM_BPM_LOG)" "$(BTT_BALLROOM_LOG)" --corpus FiloBass "$(FILOBASS_BPM_LOG)" "$(BTT_FILOBASS_LOG)" --corpus GTZAN "$(GTZAN_RHYTHM_BPM_LOG)" "$(BTT_GTZAN_RHYTHM_LOG)"

test-inspect-tempo-tracker-consensus: tests/test_inspect_tempo_tracker_consensus.py scripts/inspect_tempo_tracker_consensus.py
	$(PYTHON) tests/test_inspect_tempo_tracker_consensus.py

inspect-three-tempo-tracker-consensus: scripts/inspect_three_tempo_tracker_consensus.py $(BALLROOM_BPM_LOG) $(BTT_BALLROOM_LOG) $(BEAT_THIS_BALLROOM_LOG) $(FILOBASS_BPM_LOG) $(BTT_FILOBASS_LOG) $(BEAT_THIS_FILOBASS_LOG) $(GTZAN_RHYTHM_BPM_LOG) $(BTT_GTZAN_RHYTHM_LOG) $(BEAT_THIS_DIAGNOSTIC_LOG)
	$(PYTHON) scripts/inspect_three_tempo_tracker_consensus.py --tolerance "$(BPM_DIAG_TOLERANCE)" --corpus Ballroom "$(BALLROOM_BPM_LOG)" "$(BTT_BALLROOM_LOG)" "$(BEAT_THIS_BALLROOM_LOG)" --corpus FiloBass "$(FILOBASS_BPM_LOG)" "$(BTT_FILOBASS_LOG)" "$(BEAT_THIS_FILOBASS_LOG)" --corpus GTZAN "$(GTZAN_RHYTHM_BPM_LOG)" "$(BTT_GTZAN_RHYTHM_LOG)" "$(BEAT_THIS_DIAGNOSTIC_LOG)" --output "$(THREE_TEMPO_TRACKER_CONSENSUS_LOG)"
	cat "$(THREE_TEMPO_TRACKER_CONSENSUS_LOG)"

inspect-high-tempo-three-tracker-consensus: scripts/inspect_three_tempo_tracker_consensus.py $(GTZAN_RHYTHM_BPM_LOG) $(BTT_HIGH_TEMPO_GTZAN_LOG) $(BEAT_THIS_DIAGNOSTIC_LOG)
	$(PYTHON) scripts/inspect_three_tempo_tracker_consensus.py --tolerance "$(BPM_DIAG_TOLERANCE)" --min-expected 150 --corpus GTZAN "$(GTZAN_RHYTHM_BPM_LOG)" "$(BTT_HIGH_TEMPO_GTZAN_LOG)" "$(BEAT_THIS_DIAGNOSTIC_LOG)" --output "$(HIGH_TEMPO_THREE_TEMPO_TRACKER_CONSENSUS_LOG)"
	cat "$(HIGH_TEMPO_THREE_TEMPO_TRACKER_CONSENSUS_LOG)"

test-inspect-three-tempo-tracker-consensus: tests/test_inspect_three_tempo_tracker_consensus.py scripts/inspect_three_tempo_tracker_consensus.py
	$(PYTHON) tests/test_inspect_three_tempo_tracker_consensus.py

measure-permissive-beat-tracker-high-tempo: measure-permissive-beat-tracker-high-tempo-ballroom measure-permissive-beat-tracker-high-tempo-filobass measure-permissive-beat-tracker-high-tempo-gtzan-rhythm
