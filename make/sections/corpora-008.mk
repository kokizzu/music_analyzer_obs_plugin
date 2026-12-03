

$(IOWA_ORCHESTRA_ATTRIBUTE_TSV): $(BUILD_DIR)/analyzer_real_note_samples $(IOWA_ORCHESTRA_SAMPLE_DIR)/manifest.tsv scripts/build_sharded_tsv.sh scripts/run_with_lock.sh | $(BUILD_DIR)
	+$(SHELL) scripts/run_with_lock.sh "$(IOWA_ORCHESTRA_ATTRIBUTE_LOCK_DIR)" -- "$(SHELL)" scripts/build_sharded_tsv.sh "$@" "$(MAKE)" "$(REAL_NOTE_SAMPLE_TEST_MAKE_JOBS)" $(IOWA_ORCHESTRA_ATTRIBUTE_PARTS)

$(BUILD_DIR)/iowa_orchestra_attributes.shard-%.tsv: FORCE $(BUILD_DIR)/analyzer_real_note_samples $(IOWA_ORCHESTRA_SAMPLE_DIR)/manifest.tsv scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_iowa_orchestra_attributes_shard_$* env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(IOWA_ORCHESTRA_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(IOWA_ORCHESTRA_SAMPLE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=120 MUSIC_ANALYZER_REAL_NOTE_SHARD_COUNT="$(REAL_NOTE_SAMPLE_SHARDS)" MUSIC_ANALYZER_REAL_NOTE_SHARD_INDEX="$*" MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$@" $(BUILD_DIR)/analyzer_real_note_samples > "$(BUILD_DIR)/iowa_orchestra_attributes.shard-$*.out" 2> "$(BUILD_DIR)/iowa_orchestra_attributes.shard-$*.err"

$(IOWA_ORCHESTRA_DETECTED_ATTRIBUTE_ROWS): $(IOWA_ORCHESTRA_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(IOWA_ORCHESTRA_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug > "$@"

$(IOWA_ORCHESTRA_MISS_ATTRIBUTE_ROWS): $(IOWA_ORCHESTRA_ATTRIBUTE_TSV) scripts/inspect_real_note_attribute_buckets.py | $(BUILD_DIR)
	$(PYTHON) scripts/inspect_real_note_attribute_buckets.py "$(IOWA_ORCHESTRA_ATTRIBUTE_TSV)" --dump-rows --include-empty-debug --status miss > "$@"

analyze-iowa-orchestra-attributes: $(IOWA_ORCHESTRA_DETECTED_ATTRIBUTE_ROWS) $(IOWA_ORCHESTRA_MISS_ATTRIBUTE_ROWS)
	@printf '%s\n' "Iowa orchestra attribute rows:"
	@printf '%s\n' "  $(IOWA_ORCHESTRA_DETECTED_ATTRIBUTE_ROWS)"
	@printf '%s\n' "  $(IOWA_ORCHESTRA_MISS_ATTRIBUTE_ROWS)"

prepare-iowa-orchestra-full-samples: scripts/prepare_iowa_zip_samples.py | $(BUILD_DIR)
	IOWA_ZIP_SOURCE_DIR="$(IOWA_ORCHESTRA_FULL_SOURCE_DIR)" IOWA_ZIP_SAMPLE_DIR="$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)" IOWA_ZIP_SAMPLE_LIMIT="$(IOWA_ORCHESTRA_FULL_SAMPLE_LIMIT)" IOWA_ZIP_MIN_SAMPLES="$(IOWA_ORCHESTRA_FULL_MIN_SAMPLES)" IOWA_ZIP_DOWNLOAD_TIMEOUT="$(IOWA_ORCHESTRA_FULL_DOWNLOAD_TIMEOUT)" IOWA_ZIP_DOWNLOAD_RETRIES="$(IOWA_ORCHESTRA_FULL_DOWNLOAD_RETRIES)" IOWA_ZIP_MAX_DOWNLOAD_FAILURES="$(IOWA_ORCHESTRA_FULL_MAX_DOWNLOAD_FAILURES)" IOWA_ZIP_MAX_ZIPS_PER_PAGE="$(IOWA_ORCHESTRA_FULL_MAX_ZIPS_PER_PAGE)" FFMPEG="$(FFMPEG)" CURL="$(CURL)" $(PYTHON) scripts/prepare_iowa_zip_samples.py $(IOWA_ORCHESTRA_FULL_SPEC_ARGS) $(IOWA_ORCHESTRA_FULL_PAGE_ARGS) --source-dir "$(IOWA_ORCHESTRA_FULL_SOURCE_DIR)" --output "$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)" --limit "$(IOWA_ORCHESTRA_FULL_SAMPLE_LIMIT)" --min-samples "$(IOWA_ORCHESTRA_FULL_MIN_SAMPLES)" --max-zips-per-page "$(IOWA_ORCHESTRA_FULL_MAX_ZIPS_PER_PAGE)" --download-timeout "$(IOWA_ORCHESTRA_FULL_DOWNLOAD_TIMEOUT)" --download-retries "$(IOWA_ORCHESTRA_FULL_DOWNLOAD_RETRIES)" --max-download-failures "$(IOWA_ORCHESTRA_FULL_MAX_DOWNLOAD_FAILURES)" --ffmpeg "$(FFMPEG)" --curl "$(CURL)"

$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv: scripts/prepare_iowa_zip_samples.py | $(BUILD_DIR)
	+$(MAKE) prepare-iowa-orchestra-full-samples
	@test -f "$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv"

prepare-iowa-sax-full-mix-fixture: $(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv scripts/prepare_real_note_subset_fixture.py | $(BUILD_DIR)
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=iowa_sax_full_mix_fixture
	$(PYTHON) scripts/prepare_real_note_subset_fixture.py --source-manifest "$(IOWA_ORCHESTRA_FULL_SAMPLE_DIR)/manifest.tsv" --output "$(IOWA_SAX_FULL_MIX_FIXTURE_DIR)" --source-token sax

measure-iowa-sax-full-mix: $(BUILD_DIR)/analyzer_real_note_samples prepare-iowa-sax-full-mix-fixture scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_iowa_sax_full_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(IOWA_SAX_FULL_MIX_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(IOWA_SAX_FULL_MIX_FIXTURE_DIR)" MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=40 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples > "$(IOWA_SAX_FULL_MIX_OUTPUT)"
	@cat "$(IOWA_SAX_FULL_MIX_OUTPUT)"

find-iowa-sax-full-mix-row-confusion-patterns: $(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV)" --bucket-status row_confusion --jobs "$(REAL_NOTE_PATTERN_JOBS)" --top-buckets 8 --limit 8 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 3 --beam-width 240 --show-examples 3 --profile-fields 5

find-iowa-sax-full-mix-first-row-confusion-patterns: $(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV) scripts/find_real_note_attribute_patterns.py
	$(PYTHON) scripts/find_real_note_attribute_patterns.py "$(IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV)" --bucket-status first_row_confusion --jobs "$(REAL_NOTE_PATTERN_JOBS)" --top-buckets 8 --limit 8 --min-positive-samples 5 --max-negative-samples 0 --max-conditions 3 --beam-width 240 --show-examples 3 --profile-fields 5

prepare-tinysol-sax-full-mix-fixture: $(TINYSOL_SAMPLE_DIR)/manifest.tsv scripts/prepare_real_note_subset_fixture.py | $(BUILD_DIR)
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=tinysol_sax_full_mix_fixture
	$(PYTHON) scripts/prepare_real_note_subset_fixture.py --source-manifest "$(TINYSOL_SAMPLE_DIR)/manifest.tsv" --output "$(TINYSOL_SAX_FULL_MIX_FIXTURE_DIR)" --source-token alto-saxophone

prepare-tinysol-flute-full-mix-fixture: $(TINYSOL_SAMPLE_DIR)/manifest.tsv scripts/prepare_real_note_subset_fixture.py | $(BUILD_DIR)
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=tinysol_flute_full_mix_fixture
	$(PYTHON) scripts/prepare_real_note_subset_fixture.py --source-manifest "$(TINYSOL_SAMPLE_DIR)/manifest.tsv" --output "$(TINYSOL_FLUTE_FULL_MIX_FIXTURE_DIR)" --source-token flute

# A fresh, symlink-only independent check for the two Philharmonia wind/brass
# clusters. It is deliberately isolated-note mode: exact octave evidence must
# precede any display-routing recovery rule.
prepare-tinysol-wind-exact-fixture: $(TINYSOL_SAMPLE_DIR)/manifest.tsv scripts/prepare_real_note_subset_fixture.py | $(BUILD_DIR)
	+$(MAKE) ensure-build-sample-storage-link BUILD_SAMPLE_STORAGE_DIR=tinysol_wind_exact_fixture
	$(PYTHON) scripts/prepare_real_note_subset_fixture.py --source-manifest "$(TINYSOL_SAMPLE_DIR)/manifest.tsv" --output "$(TINYSOL_WIND_EXACT_FIXTURE_DIR)" --source-token oboe --source-token trombone

measure-tinysol-wind-exact: $(BUILD_DIR)/analyzer_real_note_samples prepare-tinysol-wind-exact-fixture scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_tinysol_wind_exact env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(TINYSOL_WIND_EXACT_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(TINYSOL_WIND_EXACT_FIXTURE_DIR)" MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=40 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(TINYSOL_WIND_EXACT_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples > "$(TINYSOL_WIND_EXACT_OUTPUT)"
	@cat "$(TINYSOL_WIND_EXACT_OUTPUT)"

measure-tinysol-sax-full-mix: $(BUILD_DIR)/analyzer_real_note_samples prepare-tinysol-sax-full-mix-fixture scripts/run_with_duration.sh | $(BUILD_DIR)
	$(RUN_WITH_DURATION) analyzer_tinysol_sax_full_mix env MUSIC_ANALYZER_REAL_NOTE_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_REAL_NOTE_REQUIRED_SAMPLES="$(TINYSOL_SAX_FULL_MIX_MIN_SAMPLES)" MUSIC_ANALYZER_REAL_NOTE_SAMPLE_ROOT="$(TINYSOL_SAX_FULL_MIX_FIXTURE_DIR)" MUSIC_ANALYZER_REAL_NOTE_FULL_MIX=1 MUSIC_ANALYZER_REAL_NOTE_MIN_BASS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_GUITAR=0 MUSIC_ANALYZER_REAL_NOTE_MIN_PIANO=0 MUSIC_ANALYZER_REAL_NOTE_MIN_VOCALS=0 MUSIC_ANALYZER_REAL_NOTE_MIN_OTHER=0 MUSIC_ANALYZER_REAL_NOTE_MIN_ANY_HIT_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_EXPECTED_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MIN_FIRST_ROW_PERCENT=0 MUSIC_ANALYZER_REAL_NOTE_MAX_DRUM_ACTIVE_PERCENT=100 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURES=999999 MUSIC_ANALYZER_REAL_NOTE_MAX_FAILURE_LINES=40 MUSIC_ANALYZER_REAL_NOTE_ATTRIBUTE_TSV="$(TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV)" $(BUILD_DIR)/analyzer_real_note_samples > "$(TINYSOL_SAX_FULL_MIX_OUTPUT)"
	@cat "$(TINYSOL_SAX_FULL_MIX_OUTPUT)"
