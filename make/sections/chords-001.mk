MEASURE_REAL_NOTE_WEAK_EXPECTED_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 20 --max-negative-samples 20 --max-conditions 2 --beam-width 240 --show-examples 1 --show-near-misses 4 --protected-scope all --include-row-context --profile-fields 5

MEASURE_REAL_NOTE_WEAK_VISUAL_EXPECTED_PATTERN_ARGS ?= --top-buckets 8 --limit 8 --min-positive-samples 20 --max-negative-samples 20 --max-conditions 2 --beam-width 240 --show-examples 1 --show-near-misses 4 --protected-scope all --include-row-context --profile-fields 5
REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS ?=
REAL_NOTE_PATTERN_EXTRA_CANDIDATE_ARGS = $(foreach path,$(REAL_NOTE_PATTERN_EXTRA_CANDIDATE_PATHS),--extra-candidate-path "$(path)")
REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS ?=
REAL_NOTE_PATTERN_EXTRA_PROTECTED_ARGS = $(foreach path,$(REAL_NOTE_PATTERN_EXTRA_PROTECTED_PATHS),--extra-protected-path "$(path)")
VOCADITO_PATTERN_EXTRA_PROTECTED_PATHS ?= $(BUILD_DIR)/real_note_full_mix_attributes.tsv
VOCADITO_PATTERN_EXTRA_PROTECTED_ARGS = $(foreach path,$(VOCADITO_PATTERN_EXTRA_PROTECTED_PATHS),--extra-protected-path "$(path)")
VOCALSET_PATTERN_EXTRA_PROTECTED_PATHS ?= $(BUILD_DIR)/real_note_full_mix_attributes.tsv $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV)
VOCALSET_PATTERN_EXTRA_PROTECTED_ARGS = $(foreach path,$(VOCALSET_PATTERN_EXTRA_PROTECTED_PATHS),--extra-protected-path "$(path)")
DAGSTUHL_CHOIRSET_PATTERN_EXTRA_PROTECTED_PATHS ?= $(BUILD_DIR)/real_note_full_mix_attributes.tsv $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV) $(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)
DAGSTUHL_CHOIRSET_PATTERN_EXTRA_PROTECTED_ARGS = $(foreach path,$(DAGSTUHL_CHOIRSET_PATTERN_EXTRA_PROTECTED_PATHS),--extra-protected-path "$(path)")
GOOD_SOUNDS_FULL_MIX_PATTERN_EXTRA_PROTECTED_PATHS ?= $(BUILD_DIR)/real_note_full_mix_attributes.tsv $(VOCADITO_FULL_MIX_ATTRIBUTE_TSV) $(VOCALSET_FULL_MIX_ATTRIBUTE_TSV)
GOOD_SOUNDS_FULL_MIX_PATTERN_EXTRA_PROTECTED_ARGS = $(foreach path,$(GOOD_SOUNDS_FULL_MIX_PATTERN_EXTRA_PROTECTED_PATHS),--extra-protected-path "$(path)")
GOOD_SOUNDS_FULL_MIX_OWNERSHIP_PATTERN_ARGS ?= --top-buckets 16 --limit 12 --min-positive-samples 2 --max-negative-samples 0 --max-conditions 3 --beam-width 240 --show-examples 3 --show-near-misses 4 --protected-scope all --include-row-context --profile-fields 5
REAL_NOTE_RULE_CONDITIONS ?=
REAL_NOTE_RULE_GROUP_BY ?=
REAL_NOTE_RULE_CONDITION_ARGS = $(foreach condition,$(REAL_NOTE_RULE_CONDITIONS),--condition "$(condition)")
REAL_NOTE_RULE_GROUP_BY_ARGS = $(foreach field,$(REAL_NOTE_RULE_GROUP_BY),--group-by "$(field)")
REAL_NOTE_RUNTIME_ROW_CONFUSION_EXCLUDES ?= \
	--exclude-field buffer_strongest_row \
	--exclude-field buffer_visual_strongest_row \
	--exclude-field expected_midi \
	--exclude-field expected_row_score \
	--exclude-field first_row_score \
	--exclude-field visual_first_row_score \
	--exclude-field strongest_row_score \
	--exclude-field visual_strongest_row_score \
	--exclude-field expected_first_score_ratio \
	--exclude-field expected_strongest_score_ratio \
	--exclude-field expected_visual_first_score_ratio \
	--exclude-field expected_visual_strongest_score_ratio \
	--exclude-field first_expected_score_margin \
	--exclude-field strongest_expected_score_margin \
	--exclude-field visual_first_expected_score_margin \
	--exclude-field visual_strongest_expected_score_margin \
	--exclude-field expected_strongest_pitch_level_ratio \
	--exclude-field strongest_expected_pitch_level_margin \
	--exclude-field expected_visual_strongest_pitch_level_ratio \
	--exclude-field visual_strongest_expected_pitch_level_margin \
	--exclude-field raw_expected_peak \
	--exclude-field raw_expected_ratio \
	--exclude-field raw_tuned_peak \
	--exclude-field raw_tuned_ratio \
	--exclude-field raw_tuned_cent_offset \
	--exclude-field raw_tuned_abs_cent_offset \
	--exclude-field raw_local_best_note \
	--exclude-field raw_local_best_midi \
	--exclude-field raw_local_best_peak \
	--exclude-field raw_expected_rank \
	--exclude-field raw_prev_ratio \
	--exclude-field raw_next_ratio \
	--exclude-field raw_octave_down_ratio \
	--exclude-field raw_octave_up_ratio \
	--exclude-field raw_fifth_up_ratio \
	--exclude-field raw_second_octave_up_ratio \
	--exclude-field raw_upper_major_third_ratio \
	--exclude-field raw_upper_fifth_ratio \
	--exclude-field raw_third_octave_up_ratio \
	--exclude-field raw_best_debug_delta \
	--exclude-field raw_best_debug_abs_delta \
	--exclude-field expected_row_exact_level \
	--exclude-field expected_row_pitch_level \
	--exclude-field expected_row_pitch_delta \
	--exclude-field expected_exact_row_count \
	--exclude-field expected_pitch_row_count \
	--exclude-field expected_row_visual_exact_level \
	--exclude-field expected_row_visual_pitch_level \
	--exclude-field expected_row_visual_pitch_delta \
	--exclude-field expected_visual_exact_row_count \
	--exclude-field expected_visual_pitch_row_count \
	--exclude-field strongest_row_exact_level \
	--exclude-field strongest_row_pitch_level \
	--exclude-field strongest_row_pitch_delta \
	--exclude-field visual_strongest_row_exact_level \
	--exclude-field visual_strongest_row_pitch_level \
	--exclude-field visual_strongest_row_pitch_delta \
	--exclude-field bass_level \
	--exclude-field guitar_level \
	--exclude-field piano_level \
	--exclude-field vocal_level \
	--exclude-field other_level \
	--exclude-field amb_level \
	--exclude-field bass_visual_level \
	--exclude-field guitar_visual_level \
	--exclude-field piano_visual_level \
	--exclude-field vocal_visual_level \
	--exclude-field other_visual_level \
	--exclude-field amb_visual_level \
	--exclude-field debug_delta \
	--exclude-field debug_abs_delta
MEASURE_GUITAR_PATTERN_ARGS ?= --top-buckets 4 --limit 4 --min-positive-recordings 3 --max-negative-recordings 0 --max-conditions 3 --beam-width 180 --show-examples 1
MEASURE_GUITAR_ROUTE_PATTERN_ARGS ?= $(MEASURE_GUITAR_PATTERN_ARGS) --runtime-only
EXTRA_COMPONENT_ARGS ?= --simulate-prune primary-equivalent --simulate-prune primary-equivalent-plain --simulate-prune primary-equivalent-plain-observed-playable --simulate-prune common-observed-playable --simulate-prune primary-same-root-equivalent --simulate-prune observed-playable --simulate-prune primary-equivalent-observed-playable
MEASURE_DRUM_PATTERN_ARGS ?= --top-routes 4 --limit 4 --min-positive-samples 3 --max-negative-samples 0 --max-conditions 3 --beam-width 220 --show-examples 1
MEASURE_PROTECTED_DRUM_PATTERN_ARGS ?= --top-routes 4 --limit 4 --min-positive-samples 20 --min-route-positive-samples 20 --max-negative-samples 0 --max-new-active-samples 0 --max-primary-break-samples 0 --max-conditions 1 --beam-width 40 --show-examples 1 --show-near-misses 2
MEASURE_DRUM_FULL_PATTERN_ARGS ?= --top-routes 4 --limit 4 --min-positive-samples 20 --min-route-positive-samples 20 --max-negative-samples 0 --max-new-active-samples 0 --max-primary-break-samples 0 --max-conditions 3 --beam-width 64 --show-examples 1 --show-near-misses 2 --profile-fields 5
MEASURE_DRUM_ACTIVE_FALSE_PATTERN_ARGS ?= --top-routes 6 --limit 6 --min-positive-samples 8 --max-protected-samples 0 --max-conditions 2 --beam-width 160 --show-examples 1 --show-near-misses 2 --protected-margin 0.002 --protected-relative-margin 0.001 --min-near-protected-score 0.10 --exclude-fields kick_level
DRUM_PATTERN_JOBS ?= $(PARALLEL_TEST_JOBS)
REAL_NOTE_PATTERN_JOBS ?= $(PARALLEL_TEST_JOBS)
INSTRUMENT_PATTERN_JOBS ?= $(PARALLEL_TEST_JOBS)
DISPLAY_SHADOW_JOBS ?= $(REAL_NOTE_PATTERN_JOBS)
OBS_USER_PLUGIN_DIR ?= $(HOME)/.config/obs-studio/plugins/music-analyzer-obs/bin/64bit
OBS_USER_PLUGIN_ROOT ?= $(abspath $(OBS_USER_PLUGIN_DIR)/../..)
OBS_USER_PLUGIN_DATA_DIR ?= $(OBS_USER_PLUGIN_ROOT)/data/basic_pitch
URMP_FIXTURE_ARCHIVE := tests/fixtures/urmp-mini.tar.gz
DIRECT_FIT_SMALL_FIXTURE_ARCHIVE := tests/fixtures/direct-fit-small.tar.gz
URMP_FIXTURE_DIR := $(BUILD_DIR)/urmp-fixture
BACH10_FIXTURE_DIR := $(BUILD_DIR)/bach10-fixture
BACH10_MF0_SYNTH_URL ?= https://zenodo.org/api/records/1481156/files/Bach10-mf0-syth.tar.gz/content
BACH10_MF0_SYNTH_SOURCE_DIR ?= $(REAL_SAMPLE_SOURCE_DIR)/bach10_mf0_synth
BACH10_MF0_SYNTH_ARCHIVE ?= $(BACH10_MF0_SYNTH_SOURCE_DIR)/Bach10-mf0-syth.tar.gz
BACH10_MF0_SYNTH_SOURCE_ROOT ?=
BACH10_MF0_SYNTH_SAMPLE_DIR ?= $(BUILD_DIR)/bach10_mf0_synth_musicnet
BACH10_MF0_SYNTH_RECORDING_LIMIT ?= 0
BACH10_MF0_SYNTH_MIN_RECORDINGS ?= 10
BACH10_MF0_SYNTH_REQUIRED_WINDOWS ?= 40
BACH10_MF0_SYNTH_MAX_WINDOWS_PER_RECORDING ?= 4
BACH10_MF0_SYNTH_MIN_RECALL_PERCENT ?= 40
BACH10_MF0_SYNTH_MIN_PRECISION_PERCENT ?= 60
BACH10_MF0_SYNTH_MIN_CHORD_RECALL_PERCENT ?= 0
BACH10_MF0_SYNTH_MIN_CHORD_PRECISION_PERCENT ?= 0
BACH10_MF0_SYNTH_MIN_SIMPLE_CHORD_RECALL_PERCENT ?= 50
BACH10_MF0_SYNTH_MIN_GLOBAL_SIMPLE_CHORD_PRECISION_PERCENT ?= 55
BACH10_MF0_SYNTH_MIN_GLOBAL_SIMPLE_CHORD_RECALL_PERCENT ?= 50
BACH10_MF0_SYNTH_SHARDS ?= 4
BACH10_MF0_SYNTH_SHARD_INDEXES := $(shell i=0; while [ $$i -lt $(BACH10_MF0_SYNTH_SHARDS) ]; do printf '%s ' $$i; i=$$((i + 1)); done)
BACH10_MF0_SYNTH_SHARD_TARGETS := $(addprefix test-bach10-mf0-synth-samples-shard-,$(BACH10_MF0_SYNTH_SHARD_INDEXES))
