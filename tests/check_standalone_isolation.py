#!/usr/bin/env python3
import sys as _makefile_sys
from pathlib import Path as _MakefilePath
_makefile_sys.path.insert(0, str(_MakefilePath(__file__).resolve().parents[1] / 'scripts'))
from makefile_source import read_makefile

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def require(condition, message):
    if not condition:
        raise SystemExit(f"check_standalone_isolation: {message}")


def main():
    makefile = read_makefile(ROOT / "Makefile", encoding="utf-8")
    cmake = read_makefile(ROOT / "CMakeLists.txt", encoding="utf-8")
    plugin = read_makefile(ROOT / "src" / "plugin.cpp", encoding="utf-8")
    standalone = read_makefile(ROOT / "src" / "standalone.cpp", encoding="utf-8")
    renderer = read_makefile(ROOT / "src" / "visualizer_renderer.cpp", encoding="utf-8")
    icon_header = read_makefile(ROOT / "src" / "app_icon_rgba.hpp", encoding="utf-8")
    bass_guitar_icon_header = read_makefile(ROOT / "src" / "app_icon_bass_guitar_rgba.hpp", encoding="utf-8")

    require("SDL2_CFLAGS" in makefile and "SDL2_LIBS" in makefile, "Makefile must define SDL flags")
    require("$(BUILD_DIR)/standalone.o" in makefile, "standalone object rule missing")
    require("$(BUILD_DIR)/standalone_bass_guitar.o" in makefile, "bass-guitar standalone object rule missing")
    require("$(SDL2_CFLAGS)" in makefile, "standalone compile rule must use SDL cflags")
    require("$(SDL2_LIBS)" in makefile, "standalone link rule must use SDL libs")
    require("MAO_STANDALONE_VERSION" in makefile, "Makefile standalone version macro missing")
    require("MAO_STANDALONE_BASS_GUITAR=1" in makefile, "Makefile bass-guitar standalone macro missing")
    require('"HalfMusic Analyzer"' in standalone and '"DrumBassGuitar Analyzer"' not in standalone,
            "compact standalone window must use the HalfMusic Analyzer name")
    require("profile-standalone:" in makefile and "scripts/profile_standalone.sh" in makefile,
            "Makefile standalone profile target missing")
    require("APP_ICON_HEADER" in makefile and "BASS_GUITAR_APP_ICON_HEADER" in makefile and
            "BASS_GUITAR_ICON_SOURCE" in makefile and "icon-assets:" in makefile and
            "scripts/generate_icon_assets.sh" in makefile,
            "Makefile must regenerate flavor-specific desktop and Android icon assets")

    plugin_rule = makefile.split("$(BUILD_DIR)/plugin.o:", 1)[1].split("\n\n", 1)[0]
    plugin_link = makefile.split("$(BUILD_DIR)/music-analyzer-obs.so:", 1)[1].split("\n\n", 1)[0]
    require("SDL2_CFLAGS" not in plugin_rule, "OBS plugin compile rule must not use SDL cflags")
    require("MAO_STANDALONE_WITH_SDL" not in plugin_rule, "OBS plugin compile rule must not set standalone macro")
    require("MAO_STANDALONE_VERSION" not in plugin_rule, "OBS plugin compile rule must not set standalone version")
    require("SDL2_LIBS" not in plugin_link, "OBS plugin link rule must not use SDL libs")
    require("standalone.o" not in plugin_link, "OBS plugin link rule must not include standalone object")

    require("#include <SDL.h>" not in plugin, "OBS plugin source must not include SDL")
    require("SDL_" not in plugin, "OBS plugin source must not call SDL")
    require(plugin.count("input_mode = mao::AnalysisInputMode::Auto") >= 2,
            "OBS plugin must allow specialized source-name modes while generic sources remain FullMix")
    require("#include <SDL.h>" not in renderer, "shared renderer must not include SDL")
    require("SDL_" not in renderer, "shared renderer must not call SDL")
    require("c == 'p'" in renderer and "c == 'o'" in renderer and "c == 'w'" in renderer,
            "renderer must preserve lowercase pow chord suffix")
    require("simplify_major_minor_chord_label" in renderer,
            "sustain column must normalize to plain major/minor chords")
    require('"BASS+GUITAR"' not in renderer,
            "compact layout name should stay in the window title, not the rendered header")
    require("kHalfMusicKeyboardFirstRow = 1" in renderer and "kHalfMusicKeyboardRowCount = 2" in renderer and
            "kHalfMusicGuitarY = 284" in renderer and
            "draw_compact_guitar_summary" not in renderer and
            "draw_note_column_headers(visualizer, layout, 158 + y_shift)" in renderer,
            "HalfMusic must show two keyboard rows with compact vertical spacing and a fixed guitar position")
    require("int chord_w = 72;" in renderer and renderer.count("kColumnGap = 12") == 2,
            "complete and HalfMusic layouts must keep CHORD close to SUSTAIN")
    require("cpu_percent" in renderer and "ram_mb" in renderer and "battery_percent" in renderer and
            "battery_charging" in renderer and
            '" CPU %.0f"' in renderer and '"%02.0f%%"' not in renderer and
            "std::clamp(snapshot.cpu_percent" not in renderer and '" RAM %.0fMB"' in renderer and
            '" BAT+ %.0f"' in renderer and '" BAT %.0f"' in renderer and '" BAT %.0f%%"' not in renderer and
            renderer.find('" BAT %.0f"') < renderer.find('" RAM %.0fMB"') and
            "draw_status_pair" in renderer,
            "renderer status line must expose CPU, RAM, and charging-aware battery metrics")
    require('AGE %.1fs' in renderer and 'AGE %04.1fs' not in renderer and 'AGE %.1fS' not in renderer and
            '" RMS %.2f"' in renderer and renderer.find('" CPU %.0f"') < renderer.find('" RMS %.2f"'),
            "AGE must use an unpadded lowercase-s unit and RMS must appear after CPU")
    require('LOW %s MID %s HIGH %s' in renderer and "format_band_percentage" in renderer and
            'percentage > 99.0f' in renderer and '"MAX"' in renderer and '"%2.0f%%"' in renderer and
            '"%02.0f%%"' not in renderer,
            "LOW/MID/HIGH status percentages must be fixed-width without zero padding and show MAX above 99 percent")
    require('DROP %llu' in renderer and 'DROP %03llu' not in renderer,
            "DROP status count must not be zero-padded")
    require("apply_process_metrics(&snapshot)" in plugin and "snapshot->cpu_percent" in plugin and
            "snapshot->ram_mb" in plugin and "process_ram_mb()" in plugin,
            "OBS plugin snapshots must expose process CPU and RAM metrics")
    require("std::fill(visualizer->pixels.begin(), visualizer->pixels.end(), 0)" in renderer,
            "renderer must clear the preallocated pixel buffer without vector reassignment")
    require("history.reserve(64)" in renderer, "renderer must reserve drum-history storage up front")
    require("guitar_note_grid_midi_level" in renderer and
            "note_grid_lower_same_pitch_level" in renderer and
            "const float raw_level = guitar_note_grid_midi_level(notes, midi);" in renderer and
            "kGuitarUpperPitchClassShadowScale = 0.40f" in renderer and
            "return raw_level * kGuitarUpperPitchClassShadowScale;" in renderer and
            renderer.count("note_grid_lower_same_pitch_level(notes, midi)") >= 2 and
            "kPianoUpperPitchClassShadowScale = 0.40f" in renderer and
            "level *= kPianoUpperPitchClassShadowScale;" in renderer,
            "piano and guitar renderers must attenuate upper same-pitch harmonic markers without changing analyzer state")

    require("#pragma GCC diagnostic push" in standalone, "standalone SDL include must be warning-guarded")
    require("#pragma GCC diagnostic pop" in standalone, "standalone SDL include guard must be closed")
    require("SDL_SetWindowIcon" in standalone and "SDL_CreateRGBSurfaceWithFormatFrom" in standalone and
            "app_icon_bass_guitar_rgba.hpp" in standalone and "kAppIconRgba" in icon_header and
            "kAppIconRgba" in bass_guitar_icon_header,
            "standalone windows must use flavor-specific embedded generated app icons")
    require("MAO_STANDALONE_WITH_SDL" in standalone, "standalone compile guard missing")
    require("settings_.input_mode = mao::AnalysisInputMode::Auto" in standalone,
            "standalone must honor source-name mode inference")
    close_process = standalone.split("void close_process()", 1)[1].split("\n\t}\n};", 1)[0]
    sigkill_index = close_process.find("(void)kill(pid, SIGKILL);")
    close_index = close_process.find("close(read_fd)")
    require("drain_available_stdout();" in close_process,
            "standalone ffmpeg shutdown must drain child stdout while waiting")
    require(sigkill_index >= 0 and close_index > sigkill_index,
            "standalone ffmpeg shutdown must not close stdout pipe before killing child")
    require("std::vector<float> capture_samples(65536 / sizeof(float))" in standalone and
            "mono_capture.reserve(capture_samples.size())" in standalone,
            "standalone SDL capture loop must reuse aligned capture and downmix buffers")
    require("carry.reserve(sizeof(float))" in standalone,
            "standalone audio byte carry must reserve partial-float storage")
    require("key_requests_source_cycle" in standalone and "SDLK_SPACE" in standalone,
            "standalone must use spacebar for live audio-source cycling")
    require("source_display_label" in standalone and '"/"' in standalone,
            "standalone must label live audio sources as X/Y when multiple sources exist")
    require("build_live_audio_sources" in standalone and "open_live_source" in standalone,
            "standalone must support cycling through live capture sources")
    require("SDL_SetWindowTitle" in standalone,
            "standalone must update the window title when the live source changes")

    obs_cmake = cmake.split("add_library(music-analyzer-obs MODULE", 1)[1].split(")", 1)[0]
    require("src/visualizer_renderer.cpp" in obs_cmake, "CMake OBS target must use shared renderer")
    require("src/standalone.cpp" not in obs_cmake, "CMake OBS target must not include standalone source")
    require("SDL2_LIBRARIES" not in cmake.split("target_link_libraries(music-analyzer-obs", 1)[1].split(")", 1)[0],
            "CMake OBS target must not link SDL")
    require("add_music_analyzer_standalone(music-analyzer-standalone)" in cmake, "CMake standalone target missing")
    require("add_music_analyzer_standalone(music-analyzer-bass-guitar)" in cmake,
            "CMake bass-guitar standalone target missing")
    require("MAO_STANDALONE_BASS_GUITAR=1" in cmake, "CMake bass-guitar standalone macro missing")
    require("MAO_STANDALONE_VERSION" in cmake, "CMake standalone version macro missing")

    print("check_standalone_isolation: ok")


if __name__ == "__main__":
    main()
