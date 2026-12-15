

test-instrument-sample-store: tests/test_configure_instrument_sample_store.py scripts/configure_instrument_sample_store.py
	$(PYTHON) tests/test_configure_instrument_sample_store.py

test-sample-build-migration: tests/test_migrate_sample_build_directories.py scripts/migrate_sample_build_directories.py
	$(PYTHON) tests/test_migrate_sample_build_directories.py

test-instrument-family-miss-inspector: tests/test_inspect_instrument_family_misses.py scripts/inspect_instrument_family_misses.py
	$(PYTHON) tests/test_inspect_instrument_family_misses.py

inspect-real-urmp: tests/inspect_urmp_dataset.py
	MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) $(PYTHON) tests/inspect_urmp_dataset.py

inspect-real-urmp-full: tests/inspect_urmp_dataset.py
	MUSIC_ANALYZER_DATASET_ROOT=$(REAL_DATASET_ROOT) MUSIC_ANALYZER_URMP_REQUIRED_PIECES=44 MUSIC_ANALYZER_URMP_REQUIRED_WINDOWS=176 $(PYTHON) tests/inspect_urmp_dataset.py

inspect-real-multitrack-20: inspect-real-urmp

inspect-real-multitrack-full: inspect-real-urmp-full

inspect-urmp-fixture: $(URMP_FIXTURE_ARCHIVE) tests/inspect_urmp_dataset.py | $(BUILD_DIR)
	rm -rf $(URMP_FIXTURE_DIR)
	$(TAR) -xzf $(URMP_FIXTURE_ARCHIVE) -C $(BUILD_DIR)
	+$(MAKE) decode-urmp-fixture
	MUSIC_ANALYZER_URMP_ROOT=$(URMP_FIXTURE_DIR) MUSIC_ANALYZER_URMP_ALLOW_GENERATED_FIXTURE=1 $(PYTHON) tests/inspect_urmp_dataset.py

decode-urmp-fixture:
	$(FFMPEG) -version >/dev/null
	find $(URMP_FIXTURE_DIR) -type f -name '*.flac' -print | while IFS= read -r flac; do \
		wav=$${flac%.flac}.wav; \
		$(FFMPEG) -nostdin -hide_banner -loglevel error -y -i "$$flac" "$$wav"; \
	done

decode-direct-fit-small-fixture:
	$(FFMPEG) -version >/dev/null
	find $(DIRECT_FIT_SMALL_FIXTURE_DIR) -type f -name '*.flac' -print | while IFS= read -r flac; do \
		wav=$${flac%.flac}.wav; \
		$(FFMPEG) -nostdin -hide_banner -loglevel error -y -i "$$flac" "$$wav"; \
	done

update-urmp-fixture: tests/generate_urmp_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_urmp_fixture.py $(URMP_FIXTURE_DIR)
	mkdir -p tests/fixtures
	$(TAR) --sort=name --mtime='UTC 2026-01-01' --owner=0 --group=0 --numeric-owner -czf $(URMP_FIXTURE_ARCHIVE) -C $(BUILD_DIR) urmp-fixture

update-direct-fit-small-fixture: tests/generate_direct_fit_small_fixture.py | $(BUILD_DIR)
	$(PYTHON) tests/generate_direct_fit_small_fixture.py $(DIRECT_FIT_SMALL_FIXTURE_DIR)
	$(FFMPEG) -version >/dev/null
	find $(DIRECT_FIT_SMALL_FIXTURE_DIR) -type f -name '*.wav' -print | while IFS= read -r wav; do \
		flac=$${wav%.wav}.flac; \
		$(FFMPEG) -nostdin -hide_banner -loglevel error -y -i "$$wav" "$$flac"; \
		rm -f "$$wav"; \
	done
	mkdir -p tests/fixtures
	$(TAR) --sort=name --mtime='UTC 2026-01-01' --owner=0 --group=0 --numeric-owner -czf $(DIRECT_FIT_SMALL_FIXTURE_ARCHIVE) -C $(BUILD_DIR) direct-fit-small-fixture

install-user: all
	@if pgrep -x obs >/dev/null 2>&1 || pgrep -x obs-studio >/dev/null 2>&1; then \
		echo "OBS is running; refusing to copy $(BUILD_DIR)/music-analyzer-obs.so. Close OBS first."; \
		exit 1; \
	fi
	mkdir -p $(OBS_USER_PLUGIN_DIR)
	cp $(BUILD_DIR)/music-analyzer-obs.so $(OBS_USER_PLUGIN_DIR)/
	mkdir -p $(OBS_USER_PLUGIN_DATA_DIR)
	cp $(ONNXRUNTIME_LIBRARY) $(OBS_USER_PLUGIN_DATA_DIR)/libonnxruntime.so
	cp $(BASIC_PITCH_ONNX_MODEL) $(OBS_USER_PLUGIN_DATA_DIR)/nmp.onnx

.PHONY: clean-legacy-basic-pitch-user-data
# One-time cleanup for the path used before OBS_USER_PLUGIN_ROOT was resolved
# correctly.  It targets only files installed by this plugin revision.
clean-legacy-basic-pitch-user-data:
	rm -rf "$(OBS_USER_PLUGIN_ROOT)/bin/data/basic_pitch"

clean:
	rm -rf $(BUILD_DIR)

clean-pycache:
	find tests -type d -name '__pycache__' -prune -exec rm -rf {} +
.PHONY: check-worktree
check-worktree: scripts/check_worktree.sh
	bash scripts/check_worktree.sh

.PHONY: commit-verified
commit-verified: scripts/commit_verified.sh
	@test -n "$(COMMIT_MESSAGE)"
	@test -n "$(COMMIT_PATHS)"
	bash scripts/commit_verified.sh "$(COMMIT_MESSAGE)" $(COMMIT_PATHS)

.PHONY: push-current-branch
push-current-branch: scripts/push_current_branch.sh
	bash scripts/push_current_branch.sh

.PHONY: locate-gaps-guitar-sample
locate-gaps-guitar-sample: scripts/locate_gaps_guitar_sample.sh
	@test -n "$(SAMPLE_ID)"
	bash scripts/locate_gaps_guitar_sample.sh "$(SAMPLE_ID)"

.PHONY: inspect-gaps-guitar-full-rows
inspect-gaps-guitar-full-rows: build/gaps_guitar_full_attributes.tsv scripts/inspect_gaps_guitar_full_rows.sh
	@test -n "$(SAMPLE_ID)"
	bash scripts/inspect_gaps_guitar_full_rows.sh "$(SAMPLE_ID)"

.PHONY: analyze-gaps-guitar-power-alias-candidates
analyze-gaps-guitar-power-alias-candidates: build/gaps_guitar_full_attributes.tsv scripts/analyze_gaps_guitar_power_alias_candidates.py
	$(PYTHON) scripts/analyze_gaps_guitar_power_alias_candidates.py "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" $(POWER_ALIAS_ARGS)

.PHONY: inspect-analyzer-symbol
inspect-analyzer-symbol: scripts/inspect_analyzer_symbol.sh scripts/analyzer_source.py $(ANALYZER_SOURCE_INPUTS)
	@test -n "$(SYMBOL)"
	bash scripts/inspect_analyzer_symbol.sh "$(SYMBOL)"

.PHONY: rebuild-analyzer-guitarset
rebuild-analyzer-guitarset:
	+$(MAKE) -B build/analyzer_guitarset

.PHONY: analyze-gaps-guitar-display-restore-candidates
analyze-gaps-guitar-display-restore-candidates: build/gaps_guitar_full_attributes.tsv scripts/analyze_gaps_guitar_display_restore_candidates.py
	$(PYTHON) scripts/analyze_gaps_guitar_display_restore_candidates.py "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" $(DISPLAY_RESTORE_ARGS)

.PHONY: analyze-gaps-guitar-major-seventh-candidates
analyze-gaps-guitar-major-seventh-candidates: build/gaps_guitar_full_attributes.tsv scripts/analyze_gaps_guitar_major_seventh_candidates.py
	$(PYTHON) scripts/analyze_gaps_guitar_major_seventh_candidates.py "$(GAPS_GUITAR_FULL_ATTRIBUTE_TSV)" $(MAJOR_SEVENTH_ARGS)
.PHONY: analyze-gaps-guitar-analysis-fifth-power-candidates
analyze-gaps-guitar-analysis-fifth-power-candidates:
	@python3 scripts/analyze_gaps_guitar_analysis_fifth_power_candidates.py build/gaps_guitar_full_attributes.tsv $(ANALYSIS_FIFTH_POWER_ARGS)
.PHONY: analyze-gaps-guitar-low-root-power-candidates
analyze-gaps-guitar-low-root-power-candidates:
	@python3 scripts/analyze_gaps_guitar_low_root_power_candidates.py
.PHONY: find-gaps-guitar-rows
find-gaps-guitar-rows:
	@test -n "$(EXPECTED)"
	@python3 scripts/find_gaps_guitar_rows.py --expected "$(EXPECTED)" $(if $(MISSING),--missing "$(MISSING)") $(FIND_GAPS_GUITAR_ROWS_ARGS)
.PHONY: analyze-gaps-guitar-analysis-note-candidates
analyze-gaps-guitar-analysis-note-candidates:
	@python3 scripts/analyze_gaps_guitar_analysis_note_candidates.py $(ANALYSIS_NOTE_ARGS) "$(GUITAR_ANALYSIS_NOTE_PATH)"
.PHONY: analyze-gaps-guitar-analysis-minor-alias-candidates
analyze-gaps-guitar-analysis-minor-alias-candidates:
	@python3 scripts/analyze_gaps_guitar_analysis_minor_alias_candidates.py build/gaps_guitar_full_attributes.tsv $(ANALYSIS_MINOR_ALIAS_ARGS)
.PHONY: analyze-gaps-guitar-analysis-add9-alias-candidates
analyze-gaps-guitar-analysis-add9-alias-candidates:
	@python3 scripts/analyze_gaps_guitar_analysis_add9_alias_candidates.py build/gaps_guitar_full_attributes.tsv $(ANALYSIS_ADD9_ALIAS_ARGS)
.PHONY: analyze-guitar-rootless-dim-candidates
analyze-guitar-rootless-dim-candidates:
	@python3 scripts/analyze_guitar_rootless_dim_candidates.py $(ROOTLESS_DIM_ARGS) build/gaps_guitar_full_attributes.tsv build/guitar_techs_chord_attributes.tsv build/guitar_chord_mix_attributes.tsv
.PHONY: test-gaps-guitar-regressions
test-gaps-guitar-regressions: build/gaps_guitar_full_attributes.tsv
	@python3 scripts/check_gaps_guitar_regressions.py build/gaps_guitar_full_attributes.tsv
.PHONY: search-repo
search-repo:
	@sh scripts/search_repo.sh "$(QUERY)"

.PHONY: show-repo-lines
show-repo-lines:
	@sh scripts/show_repo_lines.sh "$(FILE)" "$(START)" "$(END)"
inspect-analyzer-hihat-cap-sites:
	$(PYTHON) scripts/inspect_hihat_cap_sites.py
summarize-mdb-hihat-cap:
	$(PYTHON) scripts/summarize_mdb_hihat_cap.py
inspect-egmd-verbose-output:
	$(PYTHON) scripts/inspect_egmd_verbose_output.py
list-mdb-early-hihat-candidates:
	$(PYTHON) scripts/list_mdb_early_hihat_candidates.py
mine-mdb-drum-selectors:
	$(MAKE) analyze-mdb-drum-windows
	$(PYTHON) scripts/mine_mdb_drum_selectors.py
inspect-analyzer-kick-cap-sites:
	$(PYTHON) scripts/inspect_kick_cap_sites.py
mine-mdb-drum-pair-selectors:
	$(MAKE) analyze-mdb-drum-windows
	$(PYTHON) scripts/mine_mdb_drum_pair_selectors.py
list-mdb-snare-candidates:
	$(MAKE) analyze-mdb-drum-windows
	$(PYTHON) scripts/list_mdb_snare_candidates.py
summarize-mdb-crash-recovery:
	$(MAKE) analyze-mdb-drum-windows
	$(PYTHON) scripts/summarize_mdb_crash_recovery.py
analyze-star-drums-verbose-windows:
	$(PYTHON) scripts/analyze_star_drum_verbose_windows.py

list-star-hihat-misses:
	$(MAKE) analyze-star-drums-verbose-windows
	$(PYTHON) scripts/list_star_hihat_misses.py
inspect-fret-zealot-auto-root:
	python3 scripts/inspect_fret_zealot_auto_root.py
report-idmt-drums-processes:
	python3 scripts/report_idmt_drums_processes.py
wait-idmt-drums-processes:
	python3 scripts/wait_idmt_drums_processes.py
