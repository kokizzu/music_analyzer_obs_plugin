

test-iowa-piano-samples-max:
	+$(MAKE) IOWA_PIANO_SAMPLE_LIMIT=0 test-iowa-piano-samples-parallel

test-iowa-orchestra-full-samples-max:
	+$(MAKE) IOWA_ORCHESTRA_FULL_SAMPLE_LIMIT=0 IOWA_ORCHESTRA_FULL_MAX_ZIPS_PER_PAGE=0 test-iowa-orchestra-full-samples-parallel

test-good-sounds-samples-max:
	+$(MAKE) GOOD_SOUNDS_SAMPLE_LIMIT=0 test-good-sounds-samples-parallel

test-medley-solos-samples-max:
	+$(MAKE) MEDLEY_SOLOS_LIMIT_PER_INSTRUMENT=0 test-medley-solos-samples-parallel

test-maps-piano-samples-max:
	+$(MAKE) MAPS_PIANO_RECORDING_LIMIT=0 test-maps-piano-samples-parallel

test-maps-piano-note-samples-max:
	+$(MAKE) MAPS_PIANO_NOTE_RECORDING_LIMIT=0 test-maps-piano-note-samples-parallel

test-real-world-samples-max-parallel: scripts/run_with_duration.sh
	+$(RUN_WITH_DURATION) real_world_samples_max $(MAKE) $(PARALLEL_TEST_MAKE_JOBS) $(REAL_WORLD_SAMPLE_MAX_TARGETS)

.PHONY: audit-build-sample-storage relocate-build-sample-storage deduplicate-build-sample-storage compare-build-sample-storage-conflicts merge-build-sample-storage-nonconflicting ensure-build-sample-storage-link
.PHONY: prepare-pitch-shifted-violin-samples test-pitch-shifted-violin-samples test-pitch-shifted-violin-samples-parallel analyze-pitch-shifted-violin-attributes test-pitch-shifted-violin-prepare

# Keep downloaded and generated audio sample corpora off the workspace disk.
# The apply target refuses collisions so an existing external corpus is never
# overwritten or merged implicitly.
audit-build-sample-storage: scripts/relocate_build_sample_directories.sh
	bash scripts/relocate_build_sample_directories.sh --dry-run

relocate-build-sample-storage: scripts/relocate_build_sample_directories.sh
	bash scripts/relocate_build_sample_directories.sh --apply

deduplicate-build-sample-storage: scripts/relocate_build_sample_directories.sh
	bash scripts/relocate_build_sample_directories.sh --deduplicate-identical

# Inspect or safely merge a pre-existing external destination without
# overwriting it.  These keep collision handling inside the Makefile workflow.
compare-build-sample-storage-conflicts: scripts/relocate_build_sample_directories.sh
	bash scripts/relocate_build_sample_directories.sh --compare-conflicts

merge-build-sample-storage-nonconflicting: scripts/relocate_build_sample_directories.sh
	bash scripts/relocate_build_sample_directories.sh --merge-nonconflicting

# Usage: make ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=good_sounds_samples
ensure-build-sample-storage-link: scripts/relocate_build_sample_directories.sh
	@test -n "$(BUILD_SAMPLE_STORAGE_DIR)"
	bash scripts/relocate_build_sample_directories.sh --ensure-link "$(BUILD_SAMPLE_STORAGE_DIR)"

test-real-world-samples-max: scripts/run_with_duration.sh
	+$(MAKE) test-real-world-samples-max-parallel

summarize-sample-manifests: scripts/summarize_sample_manifests.py scripts/run_with_duration.sh
	$(RUN_WITH_DURATION) sample_manifest_summary $(PYTHON) scripts/summarize_sample_manifests.py $(SAMPLE_MANIFEST_SUMMARY_PATHS)

detector-improvement-samples: test-detector-samples-parallel

detector-improvement-patterns: measure-analyzer-patterns

detector-improvement-patterns-cached: measure-analyzer-patterns-cached

detector-improvement-patterns-cached-summary: measure-analyzer-patterns-cached-summary

# Compare cached labelled chord outcomes without rebuilding or playing corpus audio.
analyze-cross-corpus-chord-evidence-cached: scripts/summarize_cross_corpus_chord_evidence.py
	@test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAPS_PIANO_ATTRIBUTE_TSV); run make analyze-maps-piano-attributes first"; exit 2; }
	@test -s "$(GUITARSET_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(GUITARSET_ATTRIBUTE_TSV); run make analyze-guitarset-attributes first"; exit 2; }
	$(PYTHON) scripts/summarize_cross_corpus_chord_evidence.py "$(MAPS_PIANO_ATTRIBUTE_TSV)" "$(GUITARSET_ATTRIBUTE_TSV)"

.PHONY: analyze-independent-piano-chord-evidence
analyze-independent-piano-chord-evidence: scripts/summarize_cross_corpus_chord_evidence.py
	@test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAPS_PIANO_ATTRIBUTE_TSV); run make analyze-maps-piano-attributes first"; exit 2; }
	@test -s "$(MAESTRO_REAL_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAESTRO_REAL_ATTRIBUTE_TSV); run make measure-maestro-real-samples first"; exit 2; }
	$(PYTHON) scripts/summarize_cross_corpus_chord_evidence.py "$(MAPS_PIANO_ATTRIBUTE_TSV)" "$(MAESTRO_REAL_ATTRIBUTE_TSV)" > "$(MAESTRO_REAL_CHORD_EVIDENCE_OUTPUT)"
	@cat "$(MAESTRO_REAL_CHORD_EVIDENCE_OUTPUT)"

.PHONY: analyze-independent-piano-chord-states test-independent-piano-chord-states audit-independent-piano-exact-chord-fallback test-audit-independent-piano-exact-chord-fallback
analyze-independent-piano-chord-states: scripts/summarize_independent_piano_chord_states.py
	@test -s "$(MAPS_PIANO_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAPS_PIANO_ATTRIBUTE_TSV); run make analyze-maps-piano-attributes first"; exit 2; }
	@test -s "$(MAESTRO_REAL_ATTRIBUTE_TSV)" || { printf '%s\n' "missing $(MAESTRO_REAL_ATTRIBUTE_TSV); run make measure-maestro-real-samples first"; exit 2; }
	$(PYTHON) scripts/summarize_independent_piano_chord_states.py "$(MAPS_PIANO_ATTRIBUTE_TSV)" "$(MAESTRO_REAL_ATTRIBUTE_TSV)" > "$(MAESTRO_REAL_CHORD_STATE_OUTPUT)"
	@cat "$(MAESTRO_REAL_CHORD_STATE_OUTPUT)"

test-independent-piano-chord-states: tests/test_summarize_independent_piano_chord_states.py scripts/summarize_independent_piano_chord_states.py
	$(PYTHON) tests/test_summarize_independent_piano_chord_states.py

# Replays contiguous annotated stable-chord windows through one AnalysisEngine.
# This specifically tests the runtime switch-confirm/no-label hold behavior,
# whereas the normal attributes intentionally analyze each window independently.
.PHONY: measure-maps-piano-chord-state-cached measure-maestro-real-chord-state-cached measure-maps-piano-chord-progression-cached measure-maestro-real-chord-progression-cached analyze-independent-piano-chord-progression-cached measure-maps-piano-chord-display-gate070 measure-maestro-real-chord-display-gate070 analyze-independent-piano-chord-stability-cached test-summarize-piano-chord-state-audit audit-piano-chord-confirmation audit-piano-chord-confirm3 audit-piano-chord-tone018 audit-piano-chord-margin060 audit-piano-chord-bassbonus000 audit-piano-chord-display-confidence test-audit-piano-chord-confirmation test-audit-piano-chord-display-confidence package-maps-piano-chord-candidate-evidence-cached package-maestro-real-chord-candidate-evidence-cached
measure-maps-piano-chord-state-cached: $(BUILD_DIR)/analyzer_maestro scripts/run_with_duration.sh | $(BUILD_DIR)
	@test -s "$(MAPS_PIANO_SAMPLE_DIR)/maestro-v3.0.0.csv" && test -d "$(MAPS_PIANO_SAMPLE_DIR)/maps" || { printf '%s\n' "missing prepared MAPS piano CSV or audio under $(MAPS_PIANO_SAMPLE_DIR); run make prepare-maps-piano-samples first"; exit 2; }
	$(RUN_WITH_DURATION) maps_piano_chord_state_audit env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING=1 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_CHORD_STATE_AUDIT_TSV="$(MAPS_PIANO_CHORD_STATE_AUDIT)" MUSIC_ANALYZER_MAESTRO_CHORD_STATE_AUDIT_MAX_SEQUENCES="$(PIANO_CHORD_STATE_AUDIT_MAX_SEQUENCES)" $(BUILD_DIR)/analyzer_maestro

measure-maestro-real-chord-state-cached: $(BUILD_DIR)/analyzer_maestro scripts/run_with_duration.sh | $(BUILD_DIR)
	@test -s "$(MAESTRO_REAL_SAMPLE_DIR)/maestro-v3.0.0.csv" || { printf '%s\n' "missing prepared MAESTRO CSV under $(MAESTRO_REAL_SAMPLE_DIR); run make prepare-maestro-real-samples first"; exit 2; }
	$(RUN_WITH_DURATION) maestro_real_chord_state_audit env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAESTRO_REAL_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING=1 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_CHORD_STATE_AUDIT_TSV="$(MAESTRO_REAL_CHORD_STATE_AUDIT)" MUSIC_ANALYZER_MAESTRO_CHORD_STATE_AUDIT_MAX_SEQUENCES="$(PIANO_CHORD_STATE_AUDIT_MAX_SEQUENCES)" $(BUILD_DIR)/analyzer_maestro

# Scan real MIDI annotations for an eight-second span with multiple chord
# changes, then replay that span continuously through one analyzer engine.
measure-maps-piano-chord-progression-cached: $(BUILD_DIR)/analyzer_maestro scripts/run_with_duration.sh scripts/package_chord_candidate_evidence.py | $(BUILD_DIR)
	@test -s "$(MAPS_PIANO_SAMPLE_DIR)/maestro-v3.0.0.csv" && test -d "$(MAPS_PIANO_SAMPLE_DIR)/maps" || { printf '%s\n' "missing prepared MAPS piano CSV or audio under $(MAPS_PIANO_SAMPLE_DIR); run make prepare-maps-piano-samples first"; exit 2; }
	$(RUN_WITH_DURATION) maps_piano_chord_progression_audit env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAPS_PIANO_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING=1 MUSIC_ANALYZER_MAESTRO_MAX_RECORDINGS=1500 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_CHORD_PROGRESSION_AUDIT_TSV="$(MAPS_PIANO_CHORD_PROGRESSION_AUDIT)" MUSIC_ANALYZER_MAESTRO_CHORD_PROGRESSION_INPUTS_TSV="$(MAPS_PIANO_CHORD_PROGRESSION_INPUTS)" MUSIC_ANALYZER_MAESTRO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES="$(PIANO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES)" MUSIC_ANALYZER_MAESTRO_REQUIRED_CHORD_PROGRESSION_SEQUENCES="$(PIANO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES)" $(BUILD_DIR)/analyzer_maestro
	+$(MAKE) -s package-maps-piano-chord-candidate-evidence-cached

measure-maestro-real-chord-progression-cached: $(BUILD_DIR)/analyzer_maestro scripts/run_with_duration.sh scripts/package_chord_candidate_evidence.py | $(BUILD_DIR)
	@test -s "$(MAESTRO_REAL_SAMPLE_DIR)/maestro-v3.0.0.csv" || { printf '%s\n' "missing prepared MAESTRO CSV under $(MAESTRO_REAL_SAMPLE_DIR); run make prepare-maestro-real-samples first"; exit 2; }
	$(RUN_WITH_DURATION) maestro_real_chord_progression_audit env MUSIC_ANALYZER_MAESTRO_ROOT="$(MAESTRO_REAL_SAMPLE_DIR)" MUSIC_ANALYZER_MAESTRO_REQUIRED=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS=1 MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS=1 MUSIC_ANALYZER_MAESTRO_MAX_WINDOWS_PER_RECORDING=1 MUSIC_ANALYZER_MAESTRO_MAX_RECORDINGS=1500 MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY=1 MUSIC_ANALYZER_MAESTRO_CHORD_PROGRESSION_AUDIT_TSV="$(MAESTRO_REAL_CHORD_PROGRESSION_AUDIT)" MUSIC_ANALYZER_MAESTRO_CHORD_PROGRESSION_INPUTS_TSV="$(MAESTRO_REAL_CHORD_PROGRESSION_INPUTS)" MUSIC_ANALYZER_MAESTRO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES="$(PIANO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES)" MUSIC_ANALYZER_MAESTRO_REQUIRED_CHORD_PROGRESSION_SEQUENCES="$(PIANO_CHORD_PROGRESSION_AUDIT_MAX_SEQUENCES)" $(BUILD_DIR)/analyzer_maestro
	+$(MAKE) -s package-maestro-real-chord-candidate-evidence-cached

package-maps-piano-chord-candidate-evidence-cached: scripts/package_chord_candidate_evidence.py | $(BUILD_DIR)
	@test -s "$(MAPS_PIANO_CHORD_PROGRESSION_INPUTS)" && test -s "$(MAPS_PIANO_CHORD_PROGRESSION_AUDIT)" || { printf '%s\n' "missing MAPS chord replay inputs or trace; run make measure-maps-piano-chord-progression-cached first"; exit 2; }
	$(PYTHON) scripts/package_chord_candidate_evidence.py --corpus MAPS --inputs "$(MAPS_PIANO_CHORD_PROGRESSION_INPUTS)" --trace "$(MAPS_PIANO_CHORD_PROGRESSION_AUDIT)" --binary "$(BUILD_DIR)/analyzer_maestro" --output "$(MAPS_PIANO_CHORD_PROGRESSION_REPLAY_MANIFEST)" --replay-target measure-maps-piano-chord-progression-cached --sample-root "$(MAPS_PIANO_SAMPLE_DIR)"

package-maestro-real-chord-candidate-evidence-cached: scripts/package_chord_candidate_evidence.py | $(BUILD_DIR)
	@test -s "$(MAESTRO_REAL_CHORD_PROGRESSION_INPUTS)" && test -s "$(MAESTRO_REAL_CHORD_PROGRESSION_AUDIT)" || { printf '%s\n' "missing MAESTRO chord replay inputs or trace; run make measure-maestro-real-chord-progression-cached first"; exit 2; }
	$(PYTHON) scripts/package_chord_candidate_evidence.py --corpus MAESTRO --inputs "$(MAESTRO_REAL_CHORD_PROGRESSION_INPUTS)" --trace "$(MAESTRO_REAL_CHORD_PROGRESSION_AUDIT)" --binary "$(BUILD_DIR)/analyzer_maestro" --output "$(MAESTRO_REAL_CHORD_PROGRESSION_REPLAY_MANIFEST)" --replay-target measure-maestro-real-chord-progression-cached --sample-root "$(MAESTRO_REAL_SAMPLE_DIR)"

analyze-independent-piano-chord-progression-cached: scripts/summarize_piano_chord_progression_audit.py
	@test -s "$(MAPS_PIANO_CHORD_PROGRESSION_AUDIT)" || { printf '%s\n' "missing $(MAPS_PIANO_CHORD_PROGRESSION_AUDIT); run make measure-maps-piano-chord-progression-cached first"; exit 2; }
	@test -s "$(MAESTRO_REAL_CHORD_PROGRESSION_AUDIT)" || { printf '%s\n' "missing $(MAESTRO_REAL_CHORD_PROGRESSION_AUDIT); run make measure-maestro-real-chord-progression-cached first"; exit 2; }
	$(PYTHON) scripts/summarize_piano_chord_progression_audit.py "$(MAPS_PIANO_CHORD_PROGRESSION_AUDIT)" "$(MAESTRO_REAL_CHORD_PROGRESSION_AUDIT)"

.PHONY: test-chord-candidate-evidence
test-chord-candidate-evidence: tests/test_package_chord_candidate_evidence.py scripts/package_chord_candidate_evidence.py
	$(PYTHON) tests/test_package_chord_candidate_evidence.py

measure-maps-piano-chord-display-gate070:
	+$(MAKE) measure-maps-piano-chord-state-cached MAPS_PIANO_CHORD_STATE_AUDIT="$(MAPS_PIANO_CHORD_STATE_CONFIDENCE070_AUDIT)"

measure-maestro-real-chord-display-gate070:
	+$(MAKE) measure-maestro-real-chord-state-cached MAESTRO_REAL_CHORD_STATE_AUDIT="$(MAESTRO_REAL_CHORD_STATE_CONFIDENCE070_AUDIT)"

analyze-independent-piano-chord-stability-cached: scripts/summarize_piano_chord_state_audit.py | $(BUILD_DIR)
	@test -s "$(MAPS_PIANO_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing cached $(MAPS_PIANO_CHORD_STATE_AUDIT); run make measure-maps-piano-chord-state-cached first"; exit 2; }
	@test -s "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" || { printf '%s\n' "missing cached $(MAESTRO_REAL_CHORD_STATE_AUDIT); run make measure-maestro-real-chord-state-cached first"; exit 2; }
	$(PYTHON) scripts/summarize_piano_chord_state_audit.py "$(MAPS_PIANO_CHORD_STATE_AUDIT)" "$(MAESTRO_REAL_CHORD_STATE_AUDIT)" > "$(INDEPENDENT_PIANO_CHORD_STABILITY_OUTPUT)"
	@cat "$(INDEPENDENT_PIANO_CHORD_STABILITY_OUTPUT)"
