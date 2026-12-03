

report-external-prepared-multitrack-attributes:
	python3 scripts/report_prepared_multitrack_attributes.py
profile-real-note-vocal-misses:
	python3 scripts/profile_real_note_vocal_misses.py

report-code-baseline-diff:
	python3 scripts/report_code_baseline_diff.py

test-real-note-vocal-recall-regression: audit-real-note-vocals
	python3 scripts/check_real_note_vocal_recall.py build/real_note_vocal_audit.out --minimum-hits 167

.PHONY: inspect-real-drum-runner
inspect-real-drum-runner: scripts/inspect_real_drum_runner.py
	python3 scripts/inspect_real_drum_runner.py

.PHONY: report-external-drum-manifests
report-external-drum-manifests: scripts/report_external_drum_manifests.py
	python3 scripts/report_external_drum_manifests.py

.PHONY: report-real-drum-corpus
report-real-drum-corpus: build/analyzer_real_drum_samples scripts/report_real_drum_corpus.sh
	sh scripts/report_real_drum_corpus.sh

.PHONY: report-real-drum-corpus-debug
report-real-drum-corpus-debug: build/analyzer_real_drum_samples scripts/report_real_drum_corpus.sh
	sh scripts/report_real_drum_corpus.sh --verbose

.PHONY: commit-real-drum-corpus-coverage
commit-real-drum-corpus-coverage: scripts/manage_real_drum_corpus_coverage.py
	python3 scripts/manage_real_drum_corpus_coverage.py commit

.PHONY: push-real-drum-corpus-coverage
push-real-drum-corpus-coverage: scripts/manage_real_drum_corpus_coverage.py
	python3 scripts/manage_real_drum_corpus_coverage.py push

.PHONY: test-real-drum-corpus
test-real-drum-corpus: build/analyzer_real_drum_samples scripts/report_real_drum_corpus.sh
	sh scripts/report_real_drum_corpus.sh --verify

.PHONY: inspect-full-mix-attribute-report
inspect-full-mix-attribute-report: scripts/inspect_full_mix_attribute_report.py
	python3 scripts/inspect_full_mix_attribute_report.py

.PHONY: report-full-mix-piano-attributes
report-full-mix-piano-attributes: build/analyzer_real_note_samples scripts/report_full_mix_bass_attributes.py
	python3 scripts/report_full_mix_bass_attributes.py piano --all-shards

.PHONY: report-full-mix-piano-attributes-shard0
report-full-mix-piano-attributes-shard0: build/analyzer_real_note_samples scripts/report_full_mix_bass_attributes.py
	python3 scripts/report_full_mix_bass_attributes.py piano

.PHONY: report-full-mix-piano-attributes-sample
report-full-mix-piano-attributes-sample: build/analyzer_real_note_samples scripts/report_full_mix_bass_attributes.py
	python3 scripts/report_full_mix_bass_attributes.py piano --shard-count=16

.PHONY: inspect-full-mix-electric-piano-source
inspect-full-mix-electric-piano-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "measured_other_owned_electric_piano_supported"

.PHONY: inspect-full-mix-visual-boost-source
inspect-full-mix-visual-boost-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "boost_existing"

.PHONY: inspect-note-grid-source
inspect-note-grid-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.hpp --topic "NoteGrid"

.PHONY: inspect-low-electronic-keyboard-source
inspect-low-electronic-keyboard-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "low_electronic"

.PHONY: inspect-full-mix-electric-piano-source
inspect-full-mix-electric-piano-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "measured_other_owned_electric_piano_supported"

.PHONY: inspect-full-mix-visual-boost-source
inspect-full-mix-visual-boost-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "boost_existing"

.PHONY: inspect-note-grid-source
inspect-note-grid-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.hpp --topic "NoteGrid"

.PHONY: inspect-low-electronic-keyboard-source
inspect-low-electronic-keyboard-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "low_electronic"

.PHONY: inspect-low-keyboard-restore-source
inspect-low-keyboard-restore-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "restore_full_mix_low_keyboard"

.PHONY: inspect-full-mix-electric-piano-source
inspect-full-mix-electric-piano-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "measured_other_owned_electric_piano_supported"

.PHONY: inspect-full-mix-visual-boost-source
inspect-full-mix-visual-boost-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "boost_existing"

.PHONY: inspect-note-grid-source
inspect-note-grid-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.hpp --topic "NoteGrid"

.PHONY: inspect-low-electronic-keyboard-source
inspect-low-electronic-keyboard-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "low_electronic"

.PHONY: inspect-low-keyboard-restore-source
inspect-low-keyboard-restore-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "restore_full_mix_low_keyboard"

.PHONY: inspect-diminished-chord-source
inspect-diminished-chord-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "diminished"

.PHONY: inspect-urmp-chord-report
inspect-urmp-chord-report: scripts/inspect_urmp_chord_report.py
	python3 scripts/inspect_urmp_chord_report.py

.PHONY: report-urmp-chord-attributes
report-urmp-chord-attributes: scripts/report_urmp_chord_attributes.py report-urmp-other-recovery-profile
	python3 scripts/report_urmp_chord_attributes.py

.PHONY: report-urmp-chord-attributes-cached
report-urmp-chord-attributes-cached: scripts/report_urmp_chord_attributes.py
	python3 scripts/report_urmp_chord_attributes.py

.PHONY: inspect-full-mix-electric-piano-source
inspect-full-mix-electric-piano-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "measured_other_owned_electric_piano_supported"

.PHONY: inspect-full-mix-visual-boost-source
inspect-full-mix-visual-boost-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "boost_existing"

.PHONY: inspect-note-grid-source
inspect-note-grid-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.hpp --topic "NoteGrid"

.PHONY: inspect-low-electronic-keyboard-source
inspect-low-electronic-keyboard-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "low_electronic"

.PHONY: inspect-low-keyboard-restore-source
inspect-low-keyboard-restore-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "restore_full_mix_low_keyboard"

.PHONY: inspect-diminished-chord-source
inspect-diminished-chord-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "diminished"

.PHONY: inspect-urmp-chord-report
inspect-urmp-chord-report: scripts/inspect_urmp_chord_report.py
	python3 scripts/inspect_urmp_chord_report.py

.PHONY: report-urmp-chord-attributes
report-urmp-chord-attributes: scripts/report_urmp_chord_attributes.py report-urmp-other-recovery-profile
	python3 scripts/report_urmp_chord_attributes.py

.PHONY: report-urmp-chord-attributes-cached
report-urmp-chord-attributes-cached: scripts/report_urmp_chord_attributes.py
	python3 scripts/report_urmp_chord_attributes.py

.PHONY: inspect-global-chord-state-source
inspect-global-chord-state-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "snapshot.global_chord"

.PHONY: inspect-stabilize-chord-source
inspect-stabilize-chord-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "stabilize_chord"

.PHONY: inspect-stabilize-chord-body
inspect-stabilize-chord-body: scripts/inspect_stabilize_chord_source.py
	python3 scripts/inspect_stabilize_chord_source.py

.PHONY: inspect-chord-timing-source
inspect-chord-timing-source: scripts/inspect_analyzer_section.py
	python3 scripts/inspect_analyzer_section.py --source src/analyzer.cpp --topic "kChordHoldSeconds"

.PHONY: inspect-chord-temporal-tests
inspect-chord-temporal-tests: scripts/inspect_chord_temporal_tests.py
	python3 scripts/inspect_chord_temporal_tests.py
