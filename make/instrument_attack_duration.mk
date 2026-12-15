# Note attack and key-duration evidence across annotated instruments.
.PHONY: test-guitarset-attack-duration measure-guitarset-attack-duration plan-guitarset-attack-duration-cleanup apply-guitarset-attack-duration-cleanup verify-guitarset-attack-duration-cleanup
.PHONY: test-guitarset-attack-row-promotion audit-guitarset-attack-row-promotion

test-guitarset-attack-duration: tests/test_guitarset_attack_duration.py scripts/measure_guitarset_attack_duration.py
	$(PYTHON) tests/test_guitarset_attack_duration.py

test-guitarset-attack-row-promotion: tests/test_guitarset_attack_row_promotion.py \
	scripts/audit_guitarset_attack_row_promotion.py
	$(PYTHON) tests/test_guitarset_attack_row_promotion.py

audit-guitarset-attack-row-promotion: scripts/audit_guitarset_attack_row_promotion.py \
	scripts/measure_guitarset_attack_duration.py | $(BUILD_DIR)
	$(PYTHON) scripts/audit_guitarset_attack_row_promotion.py

measure-guitarset-attack-duration: build-routing-duration-primary scripts/measure_guitarset_attack_duration.py
	$(PYTHON) scripts/measure_guitarset_attack_duration.py

plan-guitarset-attack-duration-cleanup: scripts/measure_guitarset_attack_duration.py
	$(PYTHON) scripts/measure_guitarset_attack_duration.py --cleanup-plan

apply-guitarset-attack-duration-cleanup: scripts/measure_guitarset_attack_duration.py
	$(PYTHON) scripts/measure_guitarset_attack_duration.py --cleanup-apply

verify-guitarset-attack-duration-cleanup: scripts/measure_guitarset_attack_duration.py
	$(PYTHON) scripts/measure_guitarset_attack_duration.py --cleanup-verify
