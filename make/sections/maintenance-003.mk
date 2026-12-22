# Makefile maintenance and publication targets.
.PHONY: plan-makefile-split apply-makefile-split verify-makefile-split stage-makefile-split unstage-makefile-split publish-makefile-split test-makefile-source plan-makefile-cleanup publish-makefile-cleanup
plan-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py plan
apply-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py apply
verify-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py verify
stage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py stage
unstage-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py unstage
publish-makefile-split: scripts/split_makefile.py
	$(PYTHON) scripts/split_makefile.py publish
test-makefile-source: tests/test_makefile_source.py scripts/makefile_source.py
	$(PYTHON) tests/test_makefile_source.py
plan-makefile-cleanup: scripts/publish_makefile_cleanup.py
	$(PYTHON) scripts/publish_makefile_cleanup.py plan
publish-makefile-cleanup: scripts/publish_makefile_cleanup.py
	$(PYTHON) scripts/publish_makefile_cleanup.py publish

.PHONY: inspect-drum-sample-store configure-drum-sample-store
inspect-drum-sample-store: scripts/configure_instrument_sample_store.py
	$(PYTHON) scripts/configure_instrument_sample_store.py --status --link "$(DRUM_SAMPLE_STORE_LINK)" --target "$(DRUM_SAMPLE_STORE)"

configure-drum-sample-store: scripts/configure_instrument_sample_store.py
	$(PYTHON) scripts/configure_instrument_sample_store.py --link "$(DRUM_SAMPLE_STORE_LINK)" --target "$(DRUM_SAMPLE_STORE)"

.PHONY: test-configure-instrument-sample-store
test-configure-instrument-sample-store: tests/test_configure_instrument_sample_store.py scripts/configure_instrument_sample_store.py
	$(PYTHON) tests/test_configure_instrument_sample_store.py

SAMPLE_BUILD_MIGRATION_PLAN ?= /home/kyz/.local/state/codex/01a115bb-b6d1-7762-b090-d086f78535a1__sample-build-migration.json
.PHONY: plan-externalize-sample-build-directories apply-externalize-sample-build-directories
plan-externalize-sample-build-directories: scripts/migrate_sample_build_directories.py
	$(PYTHON) scripts/migrate_sample_build_directories.py --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --write-plan "$(SAMPLE_BUILD_MIGRATION_PLAN)"

apply-externalize-sample-build-directories: scripts/migrate_sample_build_directories.py
	$(PYTHON) scripts/migrate_sample_build_directories.py --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --apply-plan "$(SAMPLE_BUILD_MIGRATION_PLAN)"

RAW_MONO_F32_MIGRATION_PLAN ?= $(BUILD_DIR)/.raw-mono-f32-migration-plan.json
RAW_MONO_F32_CLEANUP_PLAN ?= $(BUILD_DIR)/.raw-mono-f32-cleanup-plan.json
RAW_MONO_F32_EMPTY_DIR_PLAN ?= $(BUILD_DIR)/.raw-mono-f32-empty-dir-plan.json
.PHONY: plan-externalize-raw-mono-f32 apply-externalize-raw-mono-f32 verify-externalized-raw-mono-f32 rollback-externalized-raw-mono-f32 plan-cleanup-raw-mono-f32 cleanup-raw-mono-f32 plan-prune-empty-raw-mono-f32-backup-dirs prune-empty-raw-mono-f32-backup-dirs test-raw-mono-f32-migration
plan-externalize-raw-mono-f32: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py plan --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)" --require-sshfs-mount

apply-externalize-raw-mono-f32: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py apply --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)" --require-sshfs-mount

verify-externalized-raw-mono-f32: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py verify --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)" --require-sshfs-mount

rollback-externalized-raw-mono-f32: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py rollback --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)"

plan-cleanup-raw-mono-f32: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py plan-cleanup --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)" --require-sshfs-mount

cleanup-raw-mono-f32: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py cleanup --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)" --require-sshfs-mount

plan-prune-empty-raw-mono-f32-backup-dirs: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py plan-empty-directories --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)" --directory-manifest "$(RAW_MONO_F32_EMPTY_DIR_PLAN)"

prune-empty-raw-mono-f32-backup-dirs: scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) scripts/migrate_raw_mono_f32_build_cache.py prune-empty-directories --build "$(BUILD_DIR)" --store "$(INSTRUMENT_SAMPLE_STORE)" --manifest "$(RAW_MONO_F32_MIGRATION_PLAN)" --cleanup-manifest "$(RAW_MONO_F32_CLEANUP_PLAN)" --directory-manifest "$(RAW_MONO_F32_EMPTY_DIR_PLAN)"

test-raw-mono-f32-migration: tests/test_migrate_raw_mono_f32_build_cache.py scripts/migrate_raw_mono_f32_build_cache.py
	$(PYTHON) tests/test_migrate_raw_mono_f32_build_cache.py

RAW_MONO_F32_REPLAY_BASELINE ?= $(BUILD_DIR)/.raw-mono-f32-replay-baseline.json
.PHONY: record-raw-mono-f32-replay-baseline verify-raw-mono-f32-replay
record-raw-mono-f32-replay-baseline: scripts/verify_raw_mono_f32_replay.py
	$(PYTHON) scripts/verify_raw_mono_f32_replay.py --phase record --baseline "$(RAW_MONO_F32_REPLAY_BASELINE)"

verify-raw-mono-f32-replay: scripts/verify_raw_mono_f32_replay.py
	$(PYTHON) scripts/verify_raw_mono_f32_replay.py --phase verify --baseline "$(RAW_MONO_F32_REPLAY_BASELINE)"

BUILD_TEMP_PRUNE_PLAN ?= $(HOME)/.local/state/codex/music_analyzer_obs_plugin-build-temp-prune.json
BUILD_TEMP_MIN_AGE_DAYS ?= 30
.PHONY: plan-prune-stale-build-temporaries apply-prune-stale-build-temporaries verify-prune-stale-build-temporaries test-prune-stale-build-temporaries
plan-prune-stale-build-temporaries: scripts/prune_stale_build_temporaries.py
	$(PYTHON) scripts/prune_stale_build_temporaries.py plan --build "$(BUILD_DIR)" --manifest "$(BUILD_TEMP_PRUNE_PLAN)" --minimum-age-days "$(BUILD_TEMP_MIN_AGE_DAYS)"

apply-prune-stale-build-temporaries: scripts/prune_stale_build_temporaries.py
	$(PYTHON) scripts/prune_stale_build_temporaries.py apply --build "$(BUILD_DIR)" --manifest "$(BUILD_TEMP_PRUNE_PLAN)"

verify-prune-stale-build-temporaries: scripts/prune_stale_build_temporaries.py
	$(PYTHON) scripts/prune_stale_build_temporaries.py verify --build "$(BUILD_DIR)" --manifest "$(BUILD_TEMP_PRUNE_PLAN)"

test-prune-stale-build-temporaries: tests/test_prune_stale_build_temporaries.py scripts/prune_stale_build_temporaries.py
	$(PYTHON) tests/test_prune_stale_build_temporaries.py

REVIEWED_BUILD_PRUNE_PLAN ?= $(BUILD_DIR)/.reviewed-build-prune-plan.json
REVIEWED_BUILD_PRUNE_PATH ?=
.PHONY: plan-prune-reviewed-build-file apply-prune-reviewed-build-file verify-prune-reviewed-build-file test-prune-reviewed-build-file
plan-prune-reviewed-build-file: scripts/prune_reviewed_build_file.py
	@test -n "$(REVIEWED_BUILD_PRUNE_PATH)"
	$(PYTHON) scripts/prune_reviewed_build_file.py plan --build "$(BUILD_DIR)" --manifest "$(REVIEWED_BUILD_PRUNE_PLAN)" --path "$(REVIEWED_BUILD_PRUNE_PATH)"

apply-prune-reviewed-build-file: scripts/prune_reviewed_build_file.py
	$(PYTHON) scripts/prune_reviewed_build_file.py apply --build "$(BUILD_DIR)" --manifest "$(REVIEWED_BUILD_PRUNE_PLAN)"

verify-prune-reviewed-build-file: scripts/prune_reviewed_build_file.py
	$(PYTHON) scripts/prune_reviewed_build_file.py verify --build "$(BUILD_DIR)" --manifest "$(REVIEWED_BUILD_PRUNE_PLAN)"

test-prune-reviewed-build-file: tests/test_prune_reviewed_build_file.py scripts/prune_reviewed_build_file.py
	$(PYTHON) tests/test_prune_reviewed_build_file.py

SHARED_TOOLCHAIN_ROOT ?= $(HOME)/go/src/.local/share/toolchains
SHARED_TOOLCHAIN_PLAN ?= $(HOME)/.local/state/codex/music_analyzer_obs_plugin-shared-toolchains.json
.PHONY: plan-share-build-toolchains apply-share-build-toolchains verify-share-build-toolchains rollback-share-build-toolchains test-share-build-toolchains test-shared-wine-prefixes
plan-share-build-toolchains: scripts/migrate_shared_build_toolchains.py
	$(PYTHON) scripts/migrate_shared_build_toolchains.py plan --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_TOOLCHAIN_PLAN)"

apply-share-build-toolchains: scripts/migrate_shared_build_toolchains.py
	$(PYTHON) scripts/migrate_shared_build_toolchains.py apply --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_TOOLCHAIN_PLAN)"

verify-share-build-toolchains: scripts/migrate_shared_build_toolchains.py
	$(PYTHON) scripts/migrate_shared_build_toolchains.py verify --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_TOOLCHAIN_PLAN)"

rollback-share-build-toolchains: scripts/migrate_shared_build_toolchains.py
	$(PYTHON) scripts/migrate_shared_build_toolchains.py rollback --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_TOOLCHAIN_PLAN)"

test-share-build-toolchains: tests/test_migrate_shared_build_toolchains.py scripts/migrate_shared_build_toolchains.py
	$(PYTHON) tests/test_migrate_shared_build_toolchains.py

SHARED_ANDROID_SUPPORT_PLAN ?= $(BUILD_DIR)/.shared-android-build-support-plan.json
.PHONY: plan-share-android-build-support apply-share-android-build-support verify-share-android-build-support rollback-share-android-build-support plan-cleanup-share-android-build-support cleanup-share-android-build-support test-share-android-build-support
plan-share-android-build-support: scripts/migrate_shared_android_build_support.py
	$(PYTHON) scripts/migrate_shared_android_build_support.py plan --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_ANDROID_SUPPORT_PLAN)"

apply-share-android-build-support: scripts/migrate_shared_android_build_support.py
	$(PYTHON) scripts/migrate_shared_android_build_support.py apply --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_ANDROID_SUPPORT_PLAN)"

verify-share-android-build-support: scripts/migrate_shared_android_build_support.py
	$(PYTHON) scripts/migrate_shared_android_build_support.py verify --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_ANDROID_SUPPORT_PLAN)"

rollback-share-android-build-support: scripts/migrate_shared_android_build_support.py
	$(PYTHON) scripts/migrate_shared_android_build_support.py rollback --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_ANDROID_SUPPORT_PLAN)"

plan-cleanup-share-android-build-support: scripts/migrate_shared_android_build_support.py
	$(PYTHON) scripts/migrate_shared_android_build_support.py plan-cleanup --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_ANDROID_SUPPORT_PLAN)"

cleanup-share-android-build-support: scripts/migrate_shared_android_build_support.py
	$(PYTHON) scripts/migrate_shared_android_build_support.py cleanup --repo-root "$(CURDIR)" --shared-root "$(SHARED_TOOLCHAIN_ROOT)" --manifest "$(SHARED_ANDROID_SUPPORT_PLAN)"

test-share-android-build-support: tests/test_migrate_shared_android_build_support.py scripts/migrate_shared_android_build_support.py
	$(PYTHON) tests/test_migrate_shared_android_build_support.py

test-shared-wine-prefixes: scripts/test_runtime_ini_windows.py
	$(PYTHON) scripts/test_runtime_ini_windows.py
