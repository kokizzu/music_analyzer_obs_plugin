

test-urmp-fixture: $(BUILD_DIR)/analyzer_urmp $(URMP_FIXTURE_ARCHIVE) | $(BUILD_DIR)
	rm -rf $(URMP_FIXTURE_DIR)
	$(TAR) -xzf $(URMP_FIXTURE_ARCHIVE) -C $(BUILD_DIR)
	+$(MAKE) decode-urmp-fixture
	MUSIC_ANALYZER_URMP_ROOT=$(URMP_FIXTURE_DIR) MUSIC_ANALYZER_URMP_ALLOW_GENERATED_FIXTURE=1 $(BUILD_DIR)/analyzer_urmp

test-real-urmp: $(BUILD_DIR)/analyzer_urmp
	MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) MUSIC_ANALYZER_URMP_REQUIRED=1 $(BUILD_DIR)/analyzer_urmp

test-real-urmp-full: $(BUILD_DIR)/analyzer_urmp
	MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) MUSIC_ANALYZER_URMP_REQUIRED=1 MUSIC_ANALYZER_URMP_REQUIRED_PIECES=44 MUSIC_ANALYZER_URMP_REQUIRED_WINDOWS=176 $(BUILD_DIR)/analyzer_urmp

test-real-multitrack-20: test-real-urmp

test-real-multitrack-full: test-real-urmp-full

test-real-goal-20: tests/run_real_goal_gate.py
	+MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) $(PYTHON) tests/run_real_goal_gate.py 20 "$(MAKE)" $(REAL_GOAL_MAKE_JOBS)

test-real-goal-full: tests/run_real_goal_gate.py
	+MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) $(PYTHON) tests/run_real_goal_gate.py full "$(MAKE)" $(REAL_GOAL_MAKE_JOBS)

inspect-real-goal-20: tests/run_real_goal_gate.py
	+MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) $(PYTHON) tests/run_real_goal_gate.py inspect-20 "$(MAKE)" $(REAL_GOAL_MAKE_JOBS)

inspect-real-goal-full: tests/run_real_goal_gate.py
	+MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) $(PYTHON) tests/run_real_goal_gate.py inspect-full "$(MAKE)" $(REAL_GOAL_MAKE_JOBS)

test-real-musicnet-20: $(BUILD_DIR)/analyzer_musicnet
	MUSIC_ANALYZER_MUSICNET_REQUIRED=1 $(BUILD_DIR)/analyzer_musicnet

test-real-musicnet-full: $(BUILD_DIR)/analyzer_musicnet
	MUSIC_ANALYZER_MUSICNET_REQUIRED=1 MUSIC_ANALYZER_MUSICNET_REQUIRED_RECORDINGS=330 MUSIC_ANALYZER_MUSICNET_REQUIRED_WINDOWS=1320 $(BUILD_DIR)/analyzer_musicnet

.PHONY: download-real-urmp inspect-real-urmp-download prepare-real-urmp inspect-urmp-bass-timing test-inspect-urmp-bass-timing analyze-real-urmp-traits analyze-real-urmp-miss-traits summarize-real-urmp-miss-traits summarize-real-urmp-chord-miss-traits summarize-real-urmp-wrong-notes prepare-urmp-sax-exact-fixture measure-urmp-sax-exact measure-urmp-sax-full-mix find-urmp-sax-full-mix-row-confusion-patterns find-urmp-sax-full-mix-first-row-confusion-patterns find-urmp-good-sounds-sax-shared-routing-patterns analyze-urmp-sax-exact test-prepare-urmp-sax-exact-fixture test-urmp-download-scripts test-urmp-archive-extract download-real-musicnet inspect-real-musicnet-download prepare-real-musicnet inspect-downloaded-real-musicnet-20-traits analyze-downloaded-real-musicnet-recording analyze-downloaded-real-musicnet-chord-misses test-downloaded-real-musicnet-20 test-downloaded-real-musicnet-full test-musicnet-archive-extract test-run-musicnet-gate test-summarize-musicnet-attributes
download-real-urmp: $(URMP_ARCHIVE)

inspect-real-urmp-download: scripts/urmp_download_status.sh
	$(SHELL) scripts/urmp_download_status.sh "$(URMP_ARCHIVE)"

test-urmp-download-scripts: scripts/download_urmp_archive.sh scripts/urmp_download_status.sh tests/test_urmp_download_scripts.py
	$(PYTHON) -m pytest -q tests/test_urmp_download_scripts.py

prepare-real-urmp: $(URMP_ARCHIVE) scripts/extract_urmp_archive.sh | $(BUILD_DIR)
	$(SHELL) scripts/extract_urmp_archive.sh "$(URMP_ARCHIVE)" "$(URMP_EXTRACT_DIR)"

inspect-urmp-bass-timing: scripts/inspect_urmp_bass_timing.py | $(BUILD_DIR)
	@test -d "$(URMP_EXTRACT_DIR)/Dataset" || { printf '%s\n' "missing extracted URMP Dataset; run make prepare-real-urmp"; exit 2; }
	$(PYTHON) scripts/inspect_urmp_bass_timing.py --root "$(URMP_EXTRACT_DIR)" --output "$(URMP_BASS_TIMING_AUDIT)"

test-inspect-urmp-bass-timing: tests/test_inspect_urmp_bass_timing.py scripts/inspect_urmp_bass_timing.py
	$(PYTHON) tests/test_inspect_urmp_bass_timing.py


prepare-urmp-sax-exact-fixture: prepare-real-urmp $(URMP_SAX_EXACT_FIXTURE_MANIFEST)

$(URMP_SAX_EXACT_FIXTURE_MANIFEST): scripts/prepare_urmp_sax_exact_fixture.py | $(BUILD_DIR)
	@test -d "$(URMP_EXTRACT_DIR)/Dataset" || { printf '%s\n' "missing extracted URMP Dataset; run make prepare-real-urmp"; exit 1; }
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=urmp_sax_exact_fixture
	$(PYTHON) scripts/prepare_urmp_sax_exact_fixture.py --source-root "$(URMP_EXTRACT_DIR)/Dataset" --output "$(URMP_SAX_EXACT_FIXTURE_DIR)" --ffmpeg "$(FFMPEG)"

test-prepare-urmp-sax-exact-fixture: tests/test_prepare_urmp_sax_exact_fixture.py scripts/prepare_urmp_sax_exact_fixture.py
	$(PYTHON) tests/test_prepare_urmp_sax_exact_fixture.py

measure-urmp-sax-exact: $(BUILD_DIR)/analyzer_real_note_samples $(URMP_SAX_EXACT_FIXTURE_MANIFEST) | $(BUILD_DIR)
	env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(URMP_SAX_EXACT_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(URMP_SAX_EXACT_FIXTURE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(URMP_SAX_EXACT_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples > "$(URMP_SAX_EXACT_OUTPUT)"

measure-urmp-sax-full-mix: $(BUILD_DIR)/analyzer_real_note_samples $(URMP_SAX_EXACT_FIXTURE_MANIFEST) | $(BUILD_DIR)
	env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(URMP_SAX_FULL_MIX_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(URMP_SAX_EXACT_FIXTURE_DIR)" MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples > "$(URMP_SAX_FULL_MIX_OUTPUT)"

find-urmp-good-sounds-sax-shared-routing-patterns: $(URMP_GOOD_SOUNDS_SAX_SHARED_PATTERN_REPORT)
	@cat "$(URMP_GOOD_SOUNDS_SAX_SHARED_PATTERN_REPORT)"

$(URMP_GOOD_SOUNDS_SAX_SHARED_PATTERN_REPORT): FORCE $(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV) $(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV) $(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV) $(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV) $(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV) $(BUILD_DIR)/real_note_full_mix_attributes.tsv scripts/find_real_note_attribute_patterns.py | $(BUILD_DIR)
	@raw="$@.$$$$.raw"; tmp="$@.$$$$.tmp"; $(PYTHON) scripts/find_real_note_attribute_patterns.py "$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)" --extra-candidate-path "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --extra-protected-path "$(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV)" --bucket "row_confusion:other/*->piano" $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" --limit 16 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 3 --show-examples 2 --show-near-misses 12 --protected-scope all --profile-fields 8 > "$$raw" 2>&1; status="$$?"; count="$$(awk '/^  \+.*net_rows=/ { count += 1 } END { print count + 0 }' "$$raw")"; { printf 'shared_sax_candidates=%s\n' "$$count"; cat "$$raw"; } > "$$tmp"; rm -f "$$raw"; mv "$$tmp" "$@"; exit "$$status"

.PHONY: find-cross-corpus-octave-correction-patterns
find-cross-corpus-octave-correction-patterns: $(OCTAVE_CORRECTION_CROSS_CORPUS_AUDIT)
	@cat "$(OCTAVE_CORRECTION_CROSS_CORPUS_AUDIT)"

# A detector-level octave correction must work across unrelated orchestral
# captures and preserve all existing real-note, saxophone, and duet evidence.
$(OCTAVE_CORRECTION_CROSS_CORPUS_AUDIT): FORCE scripts/find_real_note_attribute_patterns.py | $(BUILD_DIR)
	@for path in "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" "$(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV)" "$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)" "$(KRAISLER_ATTRIBUTE_OUTPUT)"; do test -s "$$path" || { printf '%s\n' "missing cached octave-audit input: $$path"; exit 2; }; done
	@raw="$@.$$$$.raw"; tmp="$@.$$$$.tmp"; $(PYTHON) scripts/find_real_note_attribute_patterns.py "$(BUILD_DIR)/real_note_full_mix_attributes.tsv" --extra-candidate-path "$(PHILHARMONIA_FULL_ATTRIBUTE_TSV)" --extra-candidate-path "$(IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV)" --extra-protected-path "$(GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(URMP_SAX_FULL_MIX_ATTRIBUTE_TSV)" --extra-protected-path "$(KRAISLER_ATTRIBUTE_OUTPUT)" --bucket "octave_displacement:other/*->+36" $(REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES) --jobs "$(REAL_NOTE_PATTERN_JOBS)" --limit 16 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 4 --show-examples 3 --show-near-misses 10 --protected-scope all --profile-fields 10 > "$$raw" 2>&1; status="$$?"; count="$$(awk '/^  \+.*net_rows=/ { count += 1 } END { print count + 0 }' "$$raw")"; { printf 'shared_octave_correction_candidates=%s\n' "$$count"; cat "$$raw"; } > "$$tmp"; rm -f "$$raw"; mv "$$tmp" "$@"; exit "$$status"
