

test-summarize-piano-chord-state-audit: tests/test_summarize_piano_chord_state_audit.py scripts/summarize_piano_chord_state_audit.py
	$(PYTHON) tests/test_summarize_piano_chord_state_audit.py

test-summarize-piano-chord-progression-audit: tests/test_summarize_piano_chord_progression_audit.py scripts/summarize_piano_chord_progression_audit.py
	$(PYTHON) tests/test_summarize_piano_chord_progression_audit.py

audit-piano-chord-confirmation: scripts/audit_piano_chord_confirmation.py
	@test -s "$(MAPS_PIANO_CHORD_STATE_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing baseline piano chord-state audits"; exit 2; }
	@test -s "$(MAPS_PIANO_CHORD_STATE_CONFIRM1_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_CONFIRM1_AUDIT)" || { printf '%s\n' "missing cached one-frame piano chord-state trial audits"; exit 2; }
	@tmp="$(PIANO_CHORD_CONFIRMATION_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_piano_chord_confirmation.py --baseline "$(MAPS_PIANO_CHORD_STATE_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" --trial "$(MAPS_PIANO_CHORD_STATE_CONFIRM1_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_CONFIRM1_AUDIT)" > "$$tmp" && mv "$$tmp" "$(PIANO_CHORD_CONFIRMATION_AUDIT)" && cat "$(PIANO_CHORD_CONFIRMATION_AUDIT)"

audit-piano-chord-confirm3: scripts/audit_piano_chord_confirmation.py
	@test -s "$(MAPS_PIANO_CHORD_STATE_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing baseline piano chord-state audits"; exit 2; }
	@test -s "$(MAPS_PIANO_CHORD_STATE_CONFIRM3_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_CONFIRM3_AUDIT)" || { printf '%s\n' "missing cached three-frame piano chord-state trial audits"; exit 2; }
	@tmp="$(PIANO_CHORD_CONFIRM3_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_piano_chord_confirmation.py --baseline "$(MAPS_PIANO_CHORD_STATE_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" --trial "$(MAPS_PIANO_CHORD_STATE_CONFIRM3_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_CONFIRM3_AUDIT)" > "$$tmp" && mv "$$tmp" "$(PIANO_CHORD_CONFIRM3_AUDIT)" && cat "$(PIANO_CHORD_CONFIRM3_AUDIT)"

audit-piano-chord-tone018: scripts/audit_piano_chord_confirmation.py
	@test -s "$(MAPS_PIANO_CHORD_STATE_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing baseline piano chord-state audits"; exit 2; }
	@test -s "$(MAPS_PIANO_CHORD_STATE_TONE018_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_TONE018_AUDIT)" || { printf '%s\n' "missing cached 0.18 chord-tone trial audits"; exit 2; }
	@tmp="$(PIANO_CHORD_TONE018_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_piano_chord_confirmation.py --baseline "$(MAPS_PIANO_CHORD_STATE_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" --trial "$(MAPS_PIANO_CHORD_STATE_TONE018_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_TONE018_AUDIT)" > "$$tmp" && mv "$$tmp" "$(PIANO_CHORD_TONE018_AUDIT)" && cat "$(PIANO_CHORD_TONE018_AUDIT)"

audit-piano-chord-margin060: scripts/audit_piano_chord_confirmation.py
	@test -s "$(MAPS_PIANO_CHORD_STATE_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing baseline piano chord-state audits"; exit 2; }
	@test -s "$(MAPS_PIANO_CHORD_STATE_MARGIN060_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_MARGIN060_AUDIT)" || { printf '%s\n' "missing cached 0.05/0.60 chord-margin trial audits"; exit 2; }
	@tmp="$(PIANO_CHORD_MARGIN060_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_piano_chord_confirmation.py --baseline "$(MAPS_PIANO_CHORD_STATE_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" --trial "$(MAPS_PIANO_CHORD_STATE_MARGIN060_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_MARGIN060_AUDIT)" > "$$tmp" && mv "$$tmp" "$(PIANO_CHORD_MARGIN060_AUDIT)" && cat "$(PIANO_CHORD_MARGIN060_AUDIT)"

audit-piano-chord-bassbonus000: scripts/audit_piano_chord_confirmation.py
	@test -s "$(MAPS_PIANO_CHORD_STATE_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing baseline piano chord-state audits"; exit 2; }
	@test -s "$(MAPS_PIANO_CHORD_STATE_BASSBONUS000_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_BASSBONUS000_AUDIT)" || { printf '%s\n' "missing cached zero bass-root-bonus chord trial audits"; exit 2; }
	@tmp="$(PIANO_CHORD_BASSBONUS000_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_piano_chord_confirmation.py --baseline "$(MAPS_PIANO_CHORD_STATE_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" --trial "$(MAPS_PIANO_CHORD_STATE_BASSBONUS000_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_BASSBONUS000_AUDIT)" > "$$tmp" && mv "$$tmp" "$(PIANO_CHORD_BASSBONUS000_AUDIT)" && cat "$(PIANO_CHORD_BASSBONUS000_AUDIT)"

audit-piano-chord-display-confidence: scripts/audit_piano_chord_display_confidence.py
	@test -s "$(MAPS_PIANO_CHORD_STATE_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing cached baseline piano chord-state audits"; exit 2; }
	@tmp="$(PIANO_CHORD_DISPLAY_CONFIDENCE_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_piano_chord_display_confidence.py "$(MAPS_PIANO_CHORD_STATE_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" > "$$tmp" && mv "$$tmp" "$(PIANO_CHORD_DISPLAY_CONFIDENCE_AUDIT)" && cat "$(PIANO_CHORD_DISPLAY_CONFIDENCE_AUDIT)"

test-audit-piano-chord-display-confidence: tests/test_audit_piano_chord_display_confidence.py scripts/audit_piano_chord_display_confidence.py
	$(PYTHON) tests/test_audit_piano_chord_display_confidence.py

audit-piano-chord-display-gate: scripts/audit_piano_chord_display_gate.py
	@test -s "$(BUILD_DIR)/maps_piano_chord_state_confidence060.tsv" && test -s "$(BUILD_DIR)/maestro_real_chord_state_confidence060.tsv" && test -s "$(MAPS_PIANO_CHORD_STATE_CONFIDENCE070_AUDIT)" && test -s "$(MAESTRO_REAL_CHORD_STATE_CONFIDENCE070_AUDIT)" || { printf '%s\n' "missing cached 0.60 or 0.70 display-gate piano replays"; exit 2; }
	@tmp="$(PIANO_CHORD_DISPLAY_GATE_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_piano_chord_display_gate.py --baseline "$(BUILD_DIR)/maps_piano_chord_state_confidence060.tsv" "$(BUILD_DIR)/maestro_real_chord_state_confidence060.tsv" --trial "$(MAPS_PIANO_CHORD_STATE_CONFIDENCE070_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_CONFIDENCE070_AUDIT)" --floor 0.70 > "$$tmp" && mv "$$tmp" "$(PIANO_CHORD_DISPLAY_GATE_AUDIT)" && cat "$(PIANO_CHORD_DISPLAY_GATE_AUDIT)"

test-audit-piano-chord-display-gate: tests/test_audit_piano_chord_display_gate.py scripts/audit_piano_chord_display_gate.py
	$(PYTHON) tests/test_audit_piano_chord_display_gate.py

test-audit-piano-chord-confirmation: tests/test_audit_piano_chord_confirmation.py scripts/audit_piano_chord_confirmation.py scripts/summarize_piano_chord_state_audit.py
	$(PYTHON) tests/test_audit_piano_chord_confirmation.py

audit-independent-piano-exact-chord-fallback: scripts/audit_independent_piano_exact_chord_fallback.py
	@test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAPS_PIANO_ATTRIBUTE_TSV)"; exit 2; }
	@test -s "$(MAESTRO_REAL_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAESTRO_REAL_ATTRIBUTE_TSV)"; exit 2; }
	@tmp="$(INDEPENDENT_PIANO_EXACT_CHORD_FALLBACK_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_independent_piano_exact_chord_fallback.py "$(MAPS_PIANO_ATTRIBUTE_TSV)" "$(MAESTRO_REAL_ATTRIBUTE_TSV)" > "$$tmp" && mv "$$tmp" "$(INDEPENDENT_PIANO_EXACT_CHORD_FALLBACK_AUDIT)" && cat "$(INDEPENDENT_PIANO_EXACT_CHORD_FALLBACK_AUDIT)"

test-audit-independent-piano-exact-chord-fallback: tests/test_audit_independent_piano_exact_chord_fallback.py scripts/audit_independent_piano_exact_chord_fallback.py
	$(PYTHON) tests/test_audit_independent_piano_exact_chord_fallback.py

.PHONY: audit-chord-primary-components test-audit-chord-primary-components
audit-chord-primary-components: scripts/audit_chord_primary_components.py | $(BUILD_DIR)
	@test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAPS_PIANO_ATTRIBUTE_TSV)"; exit 2; }
	@test -s "$(MAESTRO_REAL_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAESTRO_REAL_ATTRIBUTE_TSV)"; exit 2; }
	@tmp="$(CHORD_PRIMARY_COMPONENT_AUDIT).$$$$.tmp"; $(PYTHON) scripts/audit_chord_primary_components.py "$(MAPS_PIANO_ATTRIBUTE_TSV)" "$(MAESTRO_REAL_ATTRIBUTE_TSV)" $(CHORD_PRIMARY_COMPONENT_ARGS) > "$$tmp" && mv "$$tmp" "$(CHORD_PRIMARY_COMPONENT_AUDIT)" && cat "$(CHORD_PRIMARY_COMPONENT_AUDIT)"

test-audit-chord-primary-components: tests/test_audit_chord_primary_components.py scripts/audit_chord_primary_components.py
	$(PYTHON) tests/test_audit_chord_primary_components.py

test-cross-corpus-chord-evidence: tests/test_summarize_cross_corpus_chord_evidence.py scripts/summarize_cross_corpus_chord_evidence.py
	$(PYTHON) tests/test_summarize_cross_corpus_chord_evidence.py

detector-improvement-routes: analyze-detector-improvement-routes

.PHONY: detector-improvement-routes-bounded
detector-improvement-routes-bounded: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) detector_improvement_routes_bounded $(MAKE) -j4 PARALLEL_TEST_JOBS=4 REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS="$(DETECTOR_REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS)" REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS="$(DETECTOR_REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS)" $(DETECTOR_IMPROVEMENT_ROUTE_SCAN_TARGETS)

detector-improvement-samples-full: test-detector-samples-full-parallel

detector-improvement-patterns-full: measure-analyzer-patterns-full

analyze-detector-improvements: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) detector_improvements_parallel $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) detector-improvement-samples detector-improvement-patterns
