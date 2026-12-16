# GNU make loads GNUmakefile before Makefile. Keep the existing Makefile as the
# canonical build definition, then extend its OBS target with the Audacious-only
# sources and renderer redirection.
include Makefile
include windows.mk
include make/standalone_runtime.mk
include make/followup_configuration.mk

AUDACIOUS_TITLE_OBJ := $(BUILD_DIR)/audacious_title.o
AUDACIOUS_OVERLAY_OBJ := $(BUILD_DIR)/audacious_overlay.o
UNICODE_TITLE_RENDERER_OBJ := $(BUILD_DIR)/unicode_title_renderer.o
AUDACIOUS_OBJS := $(AUDACIOUS_TITLE_OBJ) $(AUDACIOUS_OVERLAY_OBJ) $(UNICODE_TITLE_RENDERER_OBJ)
AUDACIOUS_TITLE_TEST_BIN := $(BUILD_DIR)/audacious_title_tests
UNICODE_TITLE_TEST_BIN := $(BUILD_DIR)/unicode_title_renderer_tests
AUDACIOUS_OVERLAY_PIXEL_TEST_BIN := $(BUILD_DIR)/audacious_overlay_pixel_tests
DL_LIBS ?= -ldl

# The original Makefile's prerequisite list is expanded before this file can
# append to PLUGIN_OBJS, so add the Audacious objects directly to the existing
# shared-library target. Pango/Cairo are loaded at runtime, so only libdl is
# needed at link time and no extra development package is required.
$(BUILD_DIR)/music-analyzer-obs.so: $(AUDACIOUS_OBJS)
$(BUILD_DIR)/music-analyzer-obs.so: OBS_LIBS += $(DL_LIBS)

# Redirect only plugin.cpp's analyzer-render calls. OBS source registration and
# final texture drawing retain the repository's original, known-good behavior.
$(BUILD_DIR)/plugin.o: GNUmakefile src/audacious_plugin_redirect.hpp src/audacious_overlay.hpp src/runtime_ini.hpp
$(BUILD_DIR)/plugin.o: CXXFLAGS += -include src/audacious_plugin_redirect.hpp

$(AUDACIOUS_TITLE_OBJ): src/audacious_title.cpp src/audacious_title.hpp GNUmakefile | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OBS_CFLAGS) $(LOCAL_SIMDE_CFLAGS) -I$(OBS_INCLUDEDIR)/obs -Isrc -c $< -o $@

$(AUDACIOUS_OVERLAY_OBJ): src/audacious_overlay.cpp src/audacious_overlay.hpp src/audacious_poll_schedule.hpp src/audacious_title.hpp src/audacious_title_state.hpp src/unicode_title_renderer.hpp src/visualizer_renderer.hpp GNUmakefile | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OBS_CFLAGS) $(LOCAL_SIMDE_CFLAGS) -I$(OBS_INCLUDEDIR)/obs -Isrc -c $< -o $@

$(UNICODE_TITLE_RENDERER_OBJ): src/unicode_title_renderer.cpp src/unicode_title_renderer.hpp src/visualizer_renderer.hpp GNUmakefile | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OBS_CFLAGS) $(LOCAL_SIMDE_CFLAGS) -I$(OBS_INCLUDEDIR)/obs -Isrc -c $< -o $@

$(AUDACIOUS_TITLE_TEST_BIN): tests/audacious_title.cpp src/audacious_poll_schedule.hpp src/audacious_title.cpp src/audacious_title.hpp src/audacious_title_state.hpp GNUmakefile | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc tests/audacious_title.cpp src/audacious_title.cpp -o $@

$(UNICODE_TITLE_TEST_BIN): tests/unicode_title_renderer.cpp src/unicode_title_renderer.cpp src/unicode_title_renderer.hpp src/visualizer_renderer.hpp GNUmakefile | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc tests/unicode_title_renderer.cpp src/unicode_title_renderer.cpp $(DL_LIBS) -o $@

$(BUILD_DIR)/audacious_overlay_pixels.o: tests/audacious_overlay_pixels.cpp src/audacious_overlay.hpp src/visualizer_renderer.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o $@

$(AUDACIOUS_OVERLAY_PIXEL_TEST_BIN): $(BUILD_DIR)/audacious_overlay_pixels.o $(ANALYZER_TEST_OBJ) $(AUDACIOUS_OBJS) $(RENDERER_OBJ) $(BUILD_DIR)/fret_control.o
	$(CXX) -o $@ $^ $(DL_LIBS) -lm -pthread

# Compile the real OBS callback into a headless host shim. Section garbage
# collection keeps unrelated OBS entry points out of the executable.
$(BUILD_DIR)/obs_audio_callback_tests.o: tests/obs_audio_callback.cpp src/plugin.cpp src/audacious_plugin_redirect.hpp src/audacious_overlay.hpp src/visualizer_renderer.hpp $(SIMDE_DEP) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OBS_CFLAGS) $(LOCAL_SIMDE_CFLAGS) -I$(OBS_INCLUDEDIR)/obs -Isrc -ffunction-sections -fdata-sections -include src/audacious_plugin_redirect.hpp -c $< -o $@

$(OBS_AUDIO_CALLBACK_TEST_BIN): $(BUILD_DIR)/obs_audio_callback_tests.o $(filter-out $(BUILD_DIR)/plugin.o,$(PLUGIN_OBJS)) $(AUDACIOUS_OBJS)
	$(CXX) -Wl,--gc-sections -o $@ $^ $(OBS_LIBS) $(DL_LIBS) -lm -pthread

.PHONY: test-audacious-title test-audacious-unicode
test-audacious-title: $(AUDACIOUS_TITLE_TEST_BIN)
	$(AUDACIOUS_TITLE_TEST_BIN)

test-audacious-unicode: $(UNICODE_TITLE_TEST_BIN)
	$(UNICODE_TITLE_TEST_BIN)

.PHONY: audacious-overlay-pixel-check
audacious-overlay-pixel-check: $(AUDACIOUS_OVERLAY_PIXEL_TEST_BIN)
	$(AUDACIOUS_OVERLAY_PIXEL_TEST_BIN)

test-audacious-title: audacious-overlay-pixel-check

test: test-audacious-title test-audacious-unicode
.PHONY: list-windows-targets
list-windows-targets:
	$(PYTHON) scripts/list_windows_targets.py

.PHONY: inspect-hardware-control-sources
inspect-hardware-control-sources:
	$(PYTHON) scripts/inspect_hardware_control_sources.py

.PHONY: inspect-fret-control-source
inspect-fret-control-source:
	$(PYTHON) scripts/inspect_fret_control_source.py

.PHONY: inspect-android-hardware-controller
inspect-android-hardware-controller:
	$(PYTHON) scripts/inspect_android_hardware_controller.py

.PHONY: inspect-android-midi-controller
inspect-android-midi-controller:
	$(PYTHON) scripts/inspect_android_midi_controller.py

.PHONY: inspect-windows-standalone-source
inspect-windows-standalone-source:
	$(PYTHON) scripts/inspect_windows_standalone_source.py

.PHONY: inspect-windows-build-script
inspect-windows-build-script:
	$(PYTHON) scripts/inspect_windows_build_script.py

.PHONY: inspect-windows-bluetooth-headers
inspect-windows-bluetooth-headers:
	$(PYTHON) scripts/inspect_windows_bluetooth_headers.py

.PHONY: inspect-windows-hardware-integration
inspect-windows-hardware-integration:
	$(PYTHON) scripts/inspect_windows_hardware_integration.py

.PHONY: verify-windows-hardware-sources
verify-windows-hardware-sources:
	$(PYTHON) scripts/verify_windows_hardware_sources.py

.PHONY: inspect-windows-hardware-api
inspect-windows-hardware-api:
	$(PYTHON) scripts/inspect_windows_hardware_api.py

.PHONY: inspect-windows-standalone-doc
inspect-windows-standalone-doc:
	$(PYTHON) scripts/inspect_windows_standalone_doc.py


.PHONY: plan-deploy-windows-mounted deploy-windows-mounted
plan-deploy-windows-mounted:
	$(PYTHON) scripts/deploy_windows_mounted.py plan

deploy-windows-mounted: windows-standalone
	$(PYTHON) scripts/deploy_windows_mounted.py apply
inspect-windows-litejam-protocol:
	python3 scripts/inspect_windows_litejam_protocol.py
verify-windows-runtime-bundle:
	python3 scripts/verify_windows_runtime_bundle.py
inspect-windows-fret-zealot-protocol:
	python3 scripts/inspect_windows_fret_zealot_protocol.py
review-windows-hardware-diff:
	python3 scripts/review_windows_hardware_diff.py
inspect-windows-deployment:
	python3 scripts/inspect_windows_deployment.py

# Keep the original renderer's internal formatting, sustain and drum regressions
# alongside the public pixel/layout checks without linking the renderer twice.
VISUALIZER_RENDERER_INTERNAL_TEST_BIN := $(BUILD_DIR)/visualizer_renderer_internal_tests
VISUALIZER_LAYOUT_RENDER_CHECK_BIN := $(BUILD_DIR)/visualizer_layout_render_contract

$(BUILD_DIR)/visualizer_renderer_internal_tests.o: tests/visualizer_renderer_internal.cpp src/visualizer_renderer.cpp src/visualizer_renderer.hpp src/analyzer.hpp src/fret_control.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o $@

$(VISUALIZER_RENDERER_INTERNAL_TEST_BIN): $(BUILD_DIR)/visualizer_renderer_internal_tests.o $(ANALYZER_TEST_OBJ) $(BUILD_DIR)/fret_control.o
	$(CXX) -o $@ $^ -lm

$(BUILD_DIR)/visualizer_layout_render_contract.o: tests/visualizer_layout_regression.cpp src/visualizer_renderer.hpp src/analyzer.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Isrc -Itests -c $< -o $@

$(VISUALIZER_LAYOUT_RENDER_CHECK_BIN): $(BUILD_DIR)/visualizer_layout_render_contract.o $(ANALYZER_TEST_OBJ) $(RENDERER_OBJ) $(BUILD_DIR)/fret_control.o
	$(CXX) -o $@ $^ -lm

.PHONY: test-visualizer-renderer-internal
test-visualizer-renderer-internal: $(VISUALIZER_RENDERER_INTERNAL_TEST_BIN)
	$(VISUALIZER_RENDERER_INTERNAL_TEST_BIN)

.PHONY: visualizer-layout-render-check
visualizer-layout-render-check: $(VISUALIZER_LAYOUT_RENDER_CHECK_BIN)
	$(VISUALIZER_LAYOUT_RENDER_CHECK_BIN)

test-visualizer-renderer: test-visualizer-renderer-internal visualizer-layout-render-check
