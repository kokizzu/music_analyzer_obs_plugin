# Reproducible, test-only native routing and pedal-duration qualification.
.PHONY: test-temporal-piano-routing screen-temporal-piano-routing
test-temporal-piano-routing:
	$(PYTHON) scripts/temporal_piano_routing.py test
screen-temporal-piano-routing:
	.separator-venv/bin/python scripts/temporal_piano_routing.py screen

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
.PHONY: review-temporal-piano-routing-logic review-temporal-piano-routing-checkpoint review-temporal-piano-routing-pedal review-temporal-piano-routing-routing review-temporal-piano-routing-tests review-temporal-piano-routing-docs-build review-temporal-piano-duration-reference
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

inspect-temporal-piano-routing:
	.separator-venv/bin/python scripts/checkpoint_temporal_piano_routing.py inspect
stage-temporal-piano-routing:
	.separator-venv/bin/python scripts/checkpoint_temporal_piano_routing.py stage
publish-temporal-piano-routing:
	.separator-venv/bin/python scripts/checkpoint_temporal_piano_routing.py publish
