# Reproducible, test-only native routing and pedal-duration qualification.
.PHONY: test-temporal-piano-routing screen-temporal-piano-routing
test-temporal-piano-routing:
	$(PYTHON) scripts/temporal_piano_routing.py test
screen-temporal-piano-routing:
	.separator-venv/bin/python scripts/temporal_piano_routing.py screen

.PHONY: test-temporal-duration-experiment
test-temporal-duration-experiment:
	.separator-venv/bin/python tests/test_temporal_duration_experiment.py

.PHONY: plan-temporal-duration-experiment freeze-temporal-duration-experiment explore-temporal-duration-experiment calibrate-temporal-duration-experiment qualify-temporal-duration-experiment
plan-temporal-duration-experiment:
	.separator-venv/bin/python scripts/temporal_duration_experiment.py plan
freeze-temporal-duration-experiment:
	.separator-venv/bin/python scripts/temporal_duration_experiment.py freeze
explore-temporal-duration-experiment:
	.separator-venv/bin/python scripts/temporal_duration_experiment.py explore
calibrate-temporal-duration-experiment:
	.separator-venv/bin/python scripts/temporal_duration_experiment.py calibrate
qualify-temporal-duration-experiment:
	.separator-venv/bin/python scripts/temporal_duration_experiment.py qualify
.PHONY: report-temporal-duration-experiment audit-temporal-duration-provenance
report-temporal-duration-experiment:
	.separator-venv/bin/python scripts/report_temporal_duration_experiment.py
audit-temporal-duration-provenance:
	.separator-venv/bin/python scripts/report_temporal_duration_experiment.py provenance

.PHONY: test-native-piano-route-cells replay-native-temporal-piano-routing inspect-native-temporal-piano-routing
test-native-piano-route-cells:
	$(PYTHON) scripts/temporal_piano_routing.py native-test
replay-native-temporal-piano-routing:
	.separator-venv/bin/python scripts/temporal_piano_routing.py native
inspect-native-temporal-piano-routing:
	$(PYTHON) scripts/temporal_piano_routing.py native-inspect

.PHONY: replay-native-temporal-piano-routing-rows4 inspect-native-temporal-piano-routing-rows4
replay-native-temporal-piano-routing-rows4:
	.separator-venv/bin/python scripts/temporal_piano_routing.py native-rows4
inspect-native-temporal-piano-routing-rows4:
	.separator-venv/bin/python scripts/temporal_piano_routing.py native-rows4-inspect

.PHONY: qualify-native-temporal-piano-routing
qualify-native-temporal-piano-routing:
	.separator-venv/bin/python scripts/temporal_piano_routing.py qualify-native

.PHONY: test-pedal-note-duration-score score-frozen-temporal-piano-pedal-duration audit-temporal-piano-routing-provenance
test-pedal-note-duration-score:
	.separator-venv/bin/python tests/test_pedal_note_duration_score.py
score-frozen-temporal-piano-pedal-duration:
	.separator-venv/bin/python scripts/temporal_piano_routing.py pedal-duration
audit-temporal-piano-routing-provenance:
	.separator-venv/bin/python scripts/temporal_piano_routing.py provenance-audit

.PHONY: verify-temporal-piano-routing inspect-temporal-piano-routing stage-temporal-piano-routing publish-temporal-piano-routing
verify-temporal-piano-routing:
	.separator-venv/bin/python scripts/checkpoint_temporal_piano_routing.py verify
.PHONY: review-temporal-piano-routing
review-temporal-piano-routing:
	$(PYTHON) scripts/review_temporal_piano_routing.py
.PHONY: review-temporal-piano-routing-logic review-temporal-piano-routing-checkpoint review-temporal-piano-routing-pedal review-temporal-piano-routing-routing review-temporal-piano-routing-tests review-temporal-piano-routing-docs-build review-temporal-piano-duration-reference inspect-temporal-piano-analyzer-reference inspect-routing-duration-baseline-reference
review-temporal-piano-routing-logic:
	$(PYTHON) scripts/review_temporal_piano_routing.py logic
review-temporal-piano-routing-checkpoint:
	$(PYTHON) scripts/review_temporal_piano_routing.py checkpoint
review-temporal-piano-routing-pedal:
	$(PYTHON) scripts/review_temporal_piano_routing.py pedal
review-temporal-piano-routing-routing:
	$(PYTHON) scripts/review_temporal_piano_routing.py routing
review-temporal-piano-routing-tests:
	$(PYTHON) scripts/review_temporal_piano_routing.py tests
review-temporal-piano-routing-docs-build:
	$(PYTHON) scripts/review_temporal_piano_routing.py docs-build
review-temporal-piano-duration-reference:
	$(PYTHON) scripts/review_temporal_piano_routing.py duration-reference
inspect-temporal-piano-analyzer-reference:
	$(PYTHON) scripts/review_temporal_piano_routing.py analyzer-reference
inspect-routing-duration-baseline-reference:
	$(PYTHON) scripts/review_temporal_piano_routing.py baseline-reference

inspect-temporal-piano-routing:
	.separator-venv/bin/python scripts/checkpoint_temporal_piano_routing.py inspect
stage-temporal-piano-routing:
	.separator-venv/bin/python scripts/checkpoint_temporal_piano_routing.py stage
publish-temporal-piano-routing:
	.separator-venv/bin/python scripts/checkpoint_temporal_piano_routing.py publish
.PHONY: inspect-temporal-duration-checkpoint inspect-temporal-piano-routing-doc inspect-piano-routing-checkpoint-source stage-temporal-duration-checkpoint review-temporal-duration-checkpoint review-temporal-duration-logic review-temporal-duration-support publish-temporal-duration-checkpoint recheck-temporal-duration-baseline reconcile-temporal-duration-latency

inspect-temporal-duration-checkpoint:
	$(PYTHON) scripts/temporal_duration_checkpoint.py inspect

inspect-temporal-piano-routing-doc:
	$(PYTHON) scripts/temporal_duration_checkpoint.py inspect-routing-doc

inspect-piano-routing-checkpoint-source:
	$(PYTHON) scripts/temporal_duration_checkpoint.py inspect-routing-checkpoint-source

stage-temporal-duration-checkpoint:
	$(PYTHON) scripts/temporal_duration_checkpoint.py stage

review-temporal-duration-checkpoint:
	$(PYTHON) scripts/temporal_duration_checkpoint.py review

review-temporal-duration-logic:
	$(PYTHON) scripts/temporal_duration_checkpoint.py review-logic

review-temporal-duration-support:
	$(PYTHON) scripts/temporal_duration_checkpoint.py review-support

publish-temporal-duration-checkpoint:
	$(PYTHON) scripts/temporal_duration_checkpoint.py publish

recheck-temporal-duration-baseline:
	$(PYTHON) scripts/temporal_duration_experiment.py recheck-baseline

reconcile-temporal-duration-latency:
	$(PYTHON) scripts/temporal_duration_experiment.py reconcile-latency
