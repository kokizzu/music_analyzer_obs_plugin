# Workflow Makefile modules; include order preserves source semantics.
# See make/README.md. Use scripts/makefile_source.py for source inspection.
# Ordered Makefile sections; definition order is significant.
# See make/README.md. Use scripts/makefile_source.py for source inspection.
.PHONY: plan-basic-pitch-other-vocal-recovery-commit commit-basic-pitch-other-vocal-recovery push-basic-pitch-other-vocal-recovery
plan-basic-pitch-other-vocal-recovery-commit: scripts/manage_basic_pitch_other_vocal_recovery_commit.py
	$(PYTHON) scripts/manage_basic_pitch_other_vocal_recovery_commit.py plan

commit-basic-pitch-other-vocal-recovery: scripts/manage_basic_pitch_other_vocal_recovery_commit.py
	$(PYTHON) scripts/manage_basic_pitch_other_vocal_recovery_commit.py commit

push-basic-pitch-other-vocal-recovery: scripts/manage_basic_pitch_other_vocal_recovery_commit.py
	$(PYTHON) scripts/manage_basic_pitch_other_vocal_recovery_commit.py push

CXX ?= g++
PYTHON ?= python3

# Analyzer include fragments are restricted to this prefix so build rules can
# track the canonical manifest and its source modules with a make wildcard.
ANALYZER_SOURCE_INPUTS := src/analyzer_source_manifest.json $(wildcard src/analyzer_*.inc)

ACTIVE_GOAL_FILE ?= $(HOME)/.codex/active_goal.txt
.PHONY: show-active-goal
show-active-goal: scripts/show_active_goal.sh
	$(SHELL) scripts/show_active_goal.sh "$(ACTIVE_GOAL_FILE)"

.PHONY: list-make-targets test-list-make-targets find-repo-text test-find-repo-text
list-make-targets: scripts/list_make_targets.py
	$(PYTHON) scripts/list_make_targets.py Makefile "$(TERM)"

test-drum-hihat-tail-regression: build/analyzer_drum_samples prepare-drum-samples-spread
	MUSIC_ANALYZER_DRUM_SAMPLES_REQUIRED=1 MUSIC_ANALYZER_DRUM_SAMPLE_REQUIRED_CATEGORIES="hihat" MUSIC_ANALYZER_DRUM_SAMPLE_FILTER_CATEGORY="hihat" MUSIC_ANALYZER_DRUM_SAMPLE_MIN_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_HIHAT_RECALL_PERCENT=94 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_PRIMARY_RECALL_PERCENT=0 MUSIC_ANALYZER_DRUM_SAMPLE_MIN_HIHAT_PRIMARY_RECALL_PERCENT=89 MUSIC_ANALYZER_DRUM_SAMPLES_DIR="build/drum_samples_spread" build/analyzer_drum_samples

test-list-make-targets: scripts/list_make_targets.py
	$(PYTHON) scripts/list_make_targets.py Makefile detection >/dev/null

find-repo-text: scripts/find_repo_text.py
	$(PYTHON) scripts/find_repo_text.py "$(or $(SCOPE),.)" "$(TEXT)" "$(or $(MAX_RESULTS),100)"

test-find-repo-text: scripts/find_repo_text.py
	$(PYTHON) scripts/find_repo_text.py scripts find_repo_text 1 >/dev/null

# Explicitly approved, resumable external corpus acquisitions. This registry
# is task-scoped: a target belongs here only while it is an active accuracy
# coverage gap, rather than merely being supported by the project.
APPROVED_CORPUS_DOWNLOAD_TARGETS ?= measure-maestro-real-samples measure-kraisler measure-ballroom-bpm download-filobass download-gtzan-rhythm download-candombe
CORPUS_DOWNLOAD_LOG_TARGET ?= $(word 1,$(APPROVED_CORPUS_DOWNLOAD_TARGETS))
PKG_CONFIG ?= pkg-config
TAR ?= tar
FFMPEG ?= ffmpeg
CURL ?= curl
ARIA2C ?= aria2c
BUILD_DIR ?= build
INSTRUMENT_SAMPLE_STORE ?= /media/kyz/sshflashtor/InstrumentSamples
INSTRUMENT_SAMPLE_STORE_LINK ?= $(BUILD_DIR)/InstrumentSamples
ONNXRUNTIME_VERSION ?= 1.29.0
ONNXRUNTIME_ROOT ?= $(BUILD_DIR)/onnxruntime-linux-x64-$(ONNXRUNTIME_VERSION)
ONNXRUNTIME_HEADER ?= $(ONNXRUNTIME_ROOT)/include/onnxruntime_c_api.h
ONNXRUNTIME_LIBRARY ?= $(ONNXRUNTIME_ROOT)/lib/libonnxruntime.so
BASIC_PITCH_ONNX_MODEL ?= $(BUILD_DIR)/basic_pitch/nmp.onnx
ZEROX808_CC0_REPOSITORY ?= https://github.com/averagenative/0x808.git
ZEROX808_CC0_SOURCE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/0x808_cc0
ZEROX808_RIM_SAMPLE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/0x808_rim_samples
ZEROX808_RIM_MEASUREMENT ?= $(BUILD_DIR)/0x808_rim_measurement.log
ZEROX808_RIM_PRIMARY_DEBUG_OUT ?= $(BUILD_DIR)/0x808_rim_primary_debug.out
ZEROX808_RIM_PRIMARY_DEBUG_ERR ?= $(BUILD_DIR)/0x808_rim_primary_debug.err
ZEROX808_RIM_PRIMARY_ATTRIBUTE_ROWS ?= $(BUILD_DIR)/0x808_rim_primary_attribute_rows.tsv
ZEROX808_VIRTUOSITY_RIM_CANDIDATE_AUDIT ?= $(BUILD_DIR)/0x808_virtuosity_rim_candidate_audit.txt
UNRULY_CROSS_SOURCE_RIM_CANDIDATE_AUDIT ?= $(BUILD_DIR)/unruly_cross_source_rim_candidate_audit.txt
UNRULY_RIM_PRIMARY_CANDIDATE_AUDIT ?= $(BUILD_DIR)/unruly_rim_primary_candidate_audit.txt
RIM_PRIMARY_CANDIDATE_AUDIT ?= $(BUILD_DIR)/rim_primary_candidate_audit.txt
UNRULY_DRUMS_ARCHIVE_URL ?= https://github.com/sfzinstruments/karoryfer.unruly-drums/releases/download/v1.100/Unruly_Drums_1100.zip
UNRULY_DRUMS_SOURCE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/unruly_drums_cc0
UNRULY_DRUMS_ARCHIVE ?= $(UNRULY_DRUMS_SOURCE_DIR)/Unruly_Drums_1100.zip
UNRULY_DRUMS_RIM_SAMPLE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/unruly_drums_rim_samples
UNRULY_DRUMS_RIM_MEASUREMENT ?= $(BUILD_DIR)/unruly_drums_rim_measurement.log
UNRULY_DRUMS_RIM_PRIMARY_DEBUG_OUT ?= $(BUILD_DIR)/unruly_drums_rim_primary_debug.out
UNRULY_DRUMS_RIM_PRIMARY_DEBUG_ERR ?= $(BUILD_DIR)/unruly_drums_rim_primary_debug.err
UNRULY_DRUMS_RIM_PRIMARY_ATTRIBUTE_ROWS ?= $(BUILD_DIR)/unruly_drums_rim_primary_attribute_rows.tsv
UNRULY_DRUMS_DOWNLOAD_CHUNKS ?= 4
AGPT_GUITAR_SOURCE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/agpt_guitar
AGPT_GUITAR_ARCHIVE ?= $(AGPT_GUITAR_SOURCE_DIR)/aGPTset_z.zip
AGPT_GUITAR_ARCHIVE_URL ?= https://zenodo.org/records/10159492/files/aGPTset_z.zip?download=1
AGPT_GUITAR_ARCHIVE_MD5 ?= 1dff8103f9ad6e1a86cee2e5e39cbe87
AGPT_GUITAR_EXTRACTED_DIR ?= $(AGPT_GUITAR_SOURCE_DIR)/extracted
AGPT_GUITAR_SAMPLE_DIR ?= $(AGPT_GUITAR_SOURCE_DIR)/prepared_notes
AGPT_GUITAR_SAMPLE_LIMIT ?= 2000
AGPT_GUITAR_MIN_GUITAR ?= 1000
AGPT_GUITAR_MAX_FAILURES ?= 999999
AGPT_GUITAR_MEASUREMENT ?= $(BUILD_DIR)/agpt_guitar_measurement.tsv
AGPT_GUITAR_FULL_MIX_ATTRIBUTE_TSV ?= $(BUILD_DIR)/agpt_guitar_full_mix_attributes.tsv
AGPT_GUITAR_FULL_MIX_MEASUREMENT ?= $(BUILD_DIR)/agpt_guitar_full_mix_measurement.out
AGPT_GUITAR_VISUAL_PRIMARY_MEASUREMENT ?= $(BUILD_DIR)/agpt_guitar_visual_primary.tsv
AGPT_GUITAR_VISUAL_PATTERN_REPORT ?= $(BUILD_DIR)/agpt_guitar_visual_pattern_report.txt
AGPT_GUITAR_VISUAL_PATTERN_MAX_CONDITIONS ?= 3
AGPT_GUITAR_VISUAL_PATTERN_BEAM_WIDTH ?= 240
DREANSS_SOURCE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/dreanss
DREANSS_ANNOTATION_ARCHIVE ?= $(DREANSS_SOURCE_DIR)/dreanss_v1.zip
DREANSS_ANNOTATION_ARCHIVE_URL ?= https://zenodo.org/records/1290739/files/dreanss_v1.zip?download=1
DREANSS_ANNOTATION_ARCHIVE_MD5 ?= 17b7554ac68cabd84b513f23bb9e967c

.PHONY: start-approved-corpus-downloads stop-approved-corpus-downloads report-approved-corpus-downloads show-approved-corpus-download-log test-approved-corpus-download-manager queue-filobass-bpm-after-download queue-candombe-bpm-after-download test-validate-maestro-subset-archive
start-approved-corpus-downloads: scripts/start_approved_corpus_downloads.sh scripts/run_approved_corpus_download.sh
	$(SHELL) scripts/start_approved_corpus_downloads.sh "$(MAKE)" "$(BUILD_DIR)" $(APPROVED_CORPUS_DOWNLOAD_TARGETS)

stop-approved-corpus-downloads: scripts/stop_approved_corpus_downloads.sh
	$(SHELL) scripts/stop_approved_corpus_downloads.sh "$(BUILD_DIR)" $(APPROVED_CORPUS_DOWNLOAD_TARGETS)

report-approved-corpus-downloads: scripts/report_approved_corpus_downloads.sh
	$(SHELL) scripts/report_approved_corpus_downloads.sh "$(BUILD_DIR)" $(APPROVED_CORPUS_DOWNLOAD_TARGETS)

show-approved-corpus-download-log: scripts/show_approved_corpus_download_log.sh
	$(SHELL) scripts/show_approved_corpus_download_log.sh "$(BUILD_DIR)" "$(CORPUS_DOWNLOAD_LOG_TARGET)"

test-approved-corpus-download-manager: tests/test_approved_corpus_download_manager.py scripts/start_approved_corpus_downloads.sh scripts/run_approved_corpus_download.sh scripts/stop_approved_corpus_downloads.sh scripts/report_approved_corpus_downloads.sh scripts/show_approved_corpus_download_log.sh scripts/measure_filobass_after_download.sh scripts/measure_candombe_after_download.sh scripts/download_ballroom_annotations.sh scripts/download_gtzan_rhythm_dataset.sh scripts/download_candombe_dataset.sh
	$(SHELL) -n scripts/start_approved_corpus_downloads.sh
	$(SHELL) -n scripts/run_approved_corpus_download.sh
	$(SHELL) -n scripts/stop_approved_corpus_downloads.sh
	$(SHELL) -n scripts/report_approved_corpus_downloads.sh
	$(SHELL) -n scripts/show_approved_corpus_download_log.sh
	$(SHELL) -n scripts/measure_filobass_after_download.sh
	$(SHELL) -n scripts/measure_candombe_after_download.sh
	$(SHELL) -n scripts/download_ballroom_annotations.sh
	bash -n scripts/download_gtzan_rhythm_dataset.sh
	bash -n scripts/download_candombe_dataset.sh
	$(PYTHON) tests/test_approved_corpus_download_manager.py

# This is deliberately separate from the download registry: it is a queued
# measurement, not a second acquisition.  The detached manager preserves it
# if the interactive session ends while FiloBass is still transferring.
queue-filobass-bpm-after-download: scripts/measure_filobass_after_download.sh
	$(SHELL) scripts/start_approved_corpus_downloads.sh "$(MAKE)" "$(BUILD_DIR)" measure-filobass-bpm-after-download

queue-candombe-bpm-after-download: scripts/measure_candombe_after_download.sh
	$(SHELL) scripts/start_approved_corpus_downloads.sh "$(MAKE)" "$(BUILD_DIR)" measure-candombe-bpm-after-download
