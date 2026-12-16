SDL2_LOCAL_HEADER := $(DEPS_DIR)/usr/include/SDL2/SDL.h
SDL2_DEP := $(if $(SDL2_SYSTEM_HEADER),,$(SDL2_LOCAL_HEADER))
SDL2_CFLAGS := $(if $(SDL2_SYSTEM_HEADER),$(shell $(PKG_CONFIG) --cflags sdl2 2>/dev/null),-I$(DEPS_DIR)/usr/include/SDL2 -I$(DEPS_DIR)/usr/include/x86_64-linux-gnu -D_REENTRANT)

SDL2_LIBS := $(if $(SDL2_SYSTEM_HEADER),$(shell $(PKG_CONFIG) --libs sdl2 2>/dev/null),/lib/x86_64-linux-gnu/libSDL2-2.0.so.0)
SIMDE_SYSTEM_HEADER := $(firstword $(wildcard /usr/include/simde/x86/sse2.h /usr/local/include/simde/x86/sse2.h))
SIMDE_LOCAL_HEADER := $(DEPS_DIR)/usr/include/simde/x86/sse2.h
SIMDE_DEP := $(if $(SIMDE_SYSTEM_HEADER),,$(SIMDE_LOCAL_HEADER))
LOCAL_SIMDE_CFLAGS := $(if $(SIMDE_SYSTEM_HEADER),,-I$(DEPS_DIR)/usr/include)
OBS_LIBS := $(shell $(PKG_CONFIG) --libs libobs)

CXXFLAGS ?= -O2 -g
CXXFLAGS += -std=c++17 -fPIC -Wall -Wextra

RENDERER_OBJ := $(BUILD_DIR)/visualizer_renderer.o
BTT_SOURCE_DIR := third_party/beat_and_tempo_tracking
BTT_C_SOURCES := $(wildcard $(BTT_SOURCE_DIR)/src/*.c)
BTT_OBJS := $(patsubst $(BTT_SOURCE_DIR)/src/%.c,$(BUILD_DIR)/btt_%.o,$(BTT_C_SOURCES))
BASIC_PITCH_RUNTIME_OBJS := $(BUILD_DIR)/basic_pitch_onnx_runtime.o $(BUILD_DIR)/basic_pitch_onnx_decoder.o $(BUILD_DIR)/basic_pitch_onnx_worker.o $(BUILD_DIR)/basic_pitch_pcm_history.o
PLUGIN_OBJS := $(BUILD_DIR)/analyzer.o $(BUILD_DIR)/analyzer_input_mode.o $(BUILD_DIR)/analyzer_window.o $(RENDERER_OBJ) $(BUILD_DIR)/beat_this_sidecar_client.o $(BUILD_DIR)/plugin.o $(BTT_OBJS) $(BASIC_PITCH_RUNTIME_OBJS)
ANALYZER_OFFLINE_BUILD_DIR := $(BUILD_DIR)/analyzer-offline
ANALYZER_OFFLINE_BTT_OBJS := $(patsubst $(BTT_SOURCE_DIR)/src/%.c,$(ANALYZER_OFFLINE_BUILD_DIR)/btt_%.o,$(BTT_C_SOURCES))
ANALYZER_OFFLINE_TEST_OBJ := $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_test.o $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_input_mode_test.o $(ANALYZER_OFFLINE_BUILD_DIR)/analyzer_window_test.o $(ANALYZER_OFFLINE_BUILD_DIR)/wav_reader.o $(ANALYZER_OFFLINE_BTT_OBJS)
ANALYZER_TEST_OBJ := $(BUILD_DIR)/analyzer_test.o $(BUILD_DIR)/analyzer_input_mode_test.o $(BUILD_DIR)/analyzer_window_test.o $(BUILD_DIR)/wav_reader.o $(BTT_OBJS) $(BASIC_PITCH_RUNTIME_OBJS)
TEST_BINS := $(BUILD_DIR)/fret_control_tests $(BUILD_DIR)/visualizer_renderer_tests $(BUILD_DIR)/analyzer_internal $(BUILD_DIR)/analyzer_smoke $(BUILD_DIR)/analyzer_cases $(BUILD_DIR)/analyzer_midi_ranges $(BUILD_DIR)/analyzer_urmp $(BUILD_DIR)/analyzer_musicnet $(BUILD_DIR)/analyzer_multtipop $(BUILD_DIR)/analyzer_guitarset $(BUILD_DIR)/analyzer_maestro $(BUILD_DIR)/analyzer_egmd $(BUILD_DIR)/analyzer_drum_samples $(BUILD_DIR)/analyzer_instrument_samples $(BUILD_DIR)/analyzer_real_note_samples $(BUILD_DIR)/analyzer_instrument_family_samples $(BUILD_DIR)/analyzer_wav_reader_tests
BTT_PROBE := $(BUILD_DIR)/btt_tempo_probe
STANDALONE_BIN := $(BUILD_DIR)/music-analyzer-standalone
BASS_GUITAR_STANDALONE_BIN := $(BUILD_DIR)/music-analyzer-bass-guitar
ONLINE_CPU_COUNT := $(or $(shell nproc 2>/dev/null),$(shell getconf _NPROCESSORS_ONLN 2>/dev/null),4)
PARALLEL_TEST_JOBS ?= $(ONLINE_CPU_COUNT)
PARALLEL_TEST_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(PARALLEL_TEST_JOBS))
REAL_GOAL_MAKE_JOBS ?= $(PARALLEL_TEST_MAKE_JOBS)
MEASURE_ANALYZER_JOBS ?= $(PARALLEL_TEST_JOBS)
MEASURE_ANALYZER_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(MEASURE_ANALYZER_JOBS))
REFRESH_ANALYZER_ATTRIBUTE_JOBS ?= $(MEASURE_ANALYZER_JOBS)
REAL_NOTE_FULL_MIX_SHARDS ?= $(PARALLEL_TEST_JOBS)
REAL_NOTE_FULL_MIX_SHARD_INDEXES := $(shell i=0; while [ $$i -lt $(REAL_NOTE_FULL_MIX_SHARDS) ]; do printf '%s ' $$i; i=$$((i + 1)); done)
REAL_NOTE_FULL_MIX_SHARD_TARGETS := $(addprefix test-real-note-samples-full-mix-shard-,$(REAL_NOTE_FULL_MIX_SHARD_INDEXES))
REAL_NOTE_FULL_MIX_SHARD_OUTPUT_PREFIX ?= real_note_full_mix_shard
REAL_NOTE_FULL_MIX_LOCK_DIR ?= $(BUILD_DIR)/$(REAL_NOTE_FULL_MIX_SHARD_OUTPUT_PREFIX).lock
REAL_NOTE_FULL_MIX_ATTRIBUTE_LOCK_DIR ?= $(BUILD_DIR)/real_note_full_mix_attributes.lock
REAL_NOTE_FULL_MIX_SHARD_OUTS = $(addprefix $(BUILD_DIR)/$(REAL_NOTE_FULL_MIX_SHARD_OUTPUT_PREFIX)_,$(addsuffix .out,$(REAL_NOTE_FULL_MIX_SHARD_INDEXES)))
REAL_NOTE_FULL_MIX_ATTRIBUTE_PARTS := $(addprefix $(BUILD_DIR)/real_note_full_mix_attributes.shard-,$(addsuffix .tsv,$(REAL_NOTE_FULL_MIX_SHARD_INDEXES)))
GOOD_SOUNDS_FULL_MIX_SHARDS ?= $(REAL_NOTE_FULL_MIX_SHARDS)
GOOD_SOUNDS_FULL_MIX_SHARD_INDEXES := $(shell i=0; while [ $$i -lt $(GOOD_SOUNDS_FULL_MIX_SHARDS) ]; do printf '%s ' $$i; i=$$((i + 1)); done)
GOOD_SOUNDS_FULL_MIX_SHARD_TARGETS := $(addprefix test-good-sounds-full-mix-shard-,$(GOOD_SOUNDS_FULL_MIX_SHARD_INDEXES))
GOOD_SOUNDS_FULL_MIX_SHARD_OUTS := $(addprefix $(BUILD_DIR)/good_sounds_full_mix_shard_,$(addsuffix .out,$(GOOD_SOUNDS_FULL_MIX_SHARD_INDEXES)))
GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_PARTS := $(addprefix $(BUILD_DIR)/good_sounds_full_mix_attributes.shard-,$(addsuffix .tsv,$(GOOD_SOUNDS_FULL_MIX_SHARD_INDEXES)))
GOOD_SOUNDS_FULL_MIX_TEST_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(GOOD_SOUNDS_FULL_MIX_SHARDS))
GOOD_SOUNDS_FULL_MIX_ATTRIBUTE_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(GOOD_SOUNDS_FULL_MIX_SHARDS))
REAL_NOTE_FULL_MIX_VERBOSE_SHARD_TARGETS := $(addprefix analyze-real-note-misses-shard-,$(REAL_NOTE_FULL_MIX_SHARD_INDEXES))
REAL_NOTE_FULL_MIX_VERBOSE_SHARD_OUTS := $(addprefix $(BUILD_DIR)/real_note_full_mix_verbose_shard_,$(addsuffix .out,$(REAL_NOTE_FULL_MIX_SHARD_INDEXES)))
REAL_NOTE_FULL_MIX_VERBOSE_SHARD_ERRS := $(addprefix $(BUILD_DIR)/real_note_full_mix_verbose_shard_,$(addsuffix .err,$(REAL_NOTE_FULL_MIX_SHARD_INDEXES)))
REAL_NOTE_FULL_MIX_TEST_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(REAL_NOTE_FULL_MIX_SHARDS))
REAL_NOTE_FULL_MIX_ATTRIBUTE_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(REAL_NOTE_FULL_MIX_SHARDS))
VOCADITO_FULL_MIX_SHARDS ?= $(PARALLEL_TEST_JOBS)
VOCADITO_FULL_MIX_SHARD_INDEXES := $(shell i=0; while [ $$i -lt $(VOCADITO_FULL_MIX_SHARDS) ]; do printf '%s ' $$i; i=$$((i + 1)); done)
VOCADITO_FULL_MIX_SHARD_TARGETS := $(addprefix test-vocadito-samples-full-mix-shard-,$(VOCADITO_FULL_MIX_SHARD_INDEXES))
VOCADITO_FULL_MIX_SHARD_OUTS := $(addprefix $(BUILD_DIR)/vocadito_full_mix_shard_,$(addsuffix .out,$(VOCADITO_FULL_MIX_SHARD_INDEXES)))
VOCADITO_FULL_MIX_LOCK_DIR ?= $(BUILD_DIR)/vocadito_full_mix_shard.lock
VOCADITO_FULL_MIX_ATTRIBUTE_TSV ?= $(BUILD_DIR)/vocadito_full_mix_attributes.tsv
VOCADITO_FULL_MIX_ATTRIBUTE_LOCK_DIR ?= $(BUILD_DIR)/vocadito_full_mix_attributes.lock
VOCADITO_FULL_MIX_ATTRIBUTE_PARTS := $(addprefix $(BUILD_DIR)/vocadito_full_mix_attributes.shard-,$(addsuffix .tsv,$(VOCADITO_FULL_MIX_SHARD_INDEXES)))
VOCADITO_FULL_MIX_TEST_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(VOCADITO_FULL_MIX_SHARDS))
VOCADITO_FULL_MIX_ATTRIBUTE_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(VOCADITO_FULL_MIX_SHARDS))
REAL_NOTE_FULL_MIX_MAX_VISUAL_PIANO_ELECTRONIC_GUITAR ?= 160
REAL_NOTE_FULL_MIX_MIN_VISIBLE_LIT_EXACT_SAMPLE_PERCENT ?= 73
REAL_NOTE_FULL_MIX_MIN_VISIBLE_LIT_EXACT_FAMILY_SAMPLE_PERCENT ?= bass=90 guitar=74 piano=67 vocals=90
REAL_NOTE_FULL_MIX_VISUAL_STRENGTH_EXCLUDED_FAMILIES ?= other
REAL_NOTE_FULL_MIX_MAX_ROW_SOURCE_ROUTES ?= \
	piano/electronic->guitar=320 \
	other/acoustic->guitar=195 \
	other/acoustic->piano=180 \
	piano/electronic->bass=100 \
	piano/electronic->other=95 \
	other/acoustic->bass=75 \
	guitar/acoustic->piano=75
REAL_NOTE_FULL_MIX_MAX_VISUAL_SOURCE_ROUTES ?= \
	other/acoustic->piano=190 \
	piano/electronic->bass=180 \
	piano/electronic->other=160 \
	piano/electronic->guitar=$(REAL_NOTE_FULL_MIX_MAX_VISUAL_PIANO_ELECTRONIC_GUITAR) \
	other/acoustic->bass=140 \
	guitar/acoustic->piano=135
REAL_NOTE_FULL_MIX_SOURCE_ROUTE_LIMIT_ARGS = \
	$(foreach route,$(REAL_NOTE_FULL_MIX_MAX_ROW_SOURCE_ROUTES),--max-row-source-route "$(route)") \
	$(foreach route,$(REAL_NOTE_FULL_MIX_MAX_VISUAL_SOURCE_ROUTES),--max-visual-source-route "$(route)")
REAL_NOTE_FULL_MIX_VISUAL_STRENGTH_ARGS = \
	--check-only \
	--min-visible-lit-exact-sample-percent "$(REAL_NOTE_FULL_MIX_MIN_VISIBLE_LIT_EXACT_SAMPLE_PERCENT)" \
	$(foreach family,$(REAL_NOTE_FULL_MIX_VISUAL_STRENGTH_EXCLUDED_FAMILIES),--exclude-family "$(family)") \
	$(foreach threshold,$(REAL_NOTE_FULL_MIX_MIN_VISIBLE_LIT_EXACT_FAMILY_SAMPLE_PERCENT),--min-visible-lit-exact-family-sample-percent "$(threshold)")
REAL_NOTE_SAMPLE_SHARDS ?= $(PARALLEL_TEST_JOBS)
REAL_NOTE_SAMPLE_SHARD_INDEXES := $(shell i=0; while [ $$i -lt $(REAL_NOTE_SAMPLE_SHARDS) ]; do printf '%s ' $$i; i=$$((i + 1)); done)
VOCALSET_FULL_MIX_SHARDS ?= $(REAL_NOTE_SAMPLE_SHARDS)
VOCALSET_FULL_MIX_SHARD_INDEXES := $(shell i=0; while [ $$i -lt $(VOCALSET_FULL_MIX_SHARDS) ]; do printf '%s ' $$i; i=$$((i + 1)); done)
VOCALSET_FULL_MIX_SHARD_TARGETS := $(addprefix test-vocalset-samples-full-mix-shard-,$(VOCALSET_FULL_MIX_SHARD_INDEXES))
VOCALSET_FULL_MIX_SHARD_OUTS := $(addprefix $(BUILD_DIR)/vocalset_full_mix_shard_,$(addsuffix .out,$(VOCALSET_FULL_MIX_SHARD_INDEXES)))
VOCALSET_FULL_MIX_LOCK_DIR ?= $(BUILD_DIR)/vocalset_full_mix_shard.lock
VOCALSET_FULL_MIX_ATTRIBUTE_TSV ?= $(BUILD_DIR)/vocalset_full_mix_attributes.tsv
VOCALSET_EXPANDED_FULL_MIX_ATTRIBUTE_TSV ?= $(BUILD_DIR)/vocalset_expanded_full_mix_attributes.tsv
VOCALSET_FULL_MIX_ATTRIBUTE_LOCK_DIR ?= $(BUILD_DIR)/vocalset_full_mix_attributes.lock
VOCALSET_FULL_MIX_ATTRIBUTE_PARTS := $(addprefix $(BUILD_DIR)/vocalset_full_mix_attributes.shard-,$(addsuffix .tsv,$(VOCALSET_FULL_MIX_SHARD_INDEXES)))
VOCALSET_FULL_MIX_TEST_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(VOCALSET_FULL_MIX_SHARDS))
VOCALSET_FULL_MIX_ATTRIBUTE_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(VOCALSET_FULL_MIX_SHARDS))
REAL_NOTE_SAMPLE_TAG ?= isolated
REAL_NOTE_SAMPLE_ROOT ?= $(REAL_NOTE_SAMPLE_DIR)

# Directly invoke the production OBS filter callback through a headless shim.
OBS_AUDIO_CALLBACK_TEST_BIN := $(BUILD_DIR)/obs_audio_callback_tests
.PHONY: test-obs-audio-callback
test-obs-audio-callback: $(OBS_AUDIO_CALLBACK_TEST_BIN)
	$(OBS_AUDIO_CALLBACK_TEST_BIN)
