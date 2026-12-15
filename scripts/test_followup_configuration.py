#!/usr/bin/env python3
"""Regression checks for optional detection paths and install/config defaults."""

from __future__ import annotations
from makefile_source import read_makefile
from analyzer_source import read_analyzer_source

import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def read(relative: str) -> str:
    if relative == "src/analyzer.cpp":
        return read_analyzer_source(ROOT).text
    return read_makefile(ROOT / relative, encoding="utf-8")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def main() -> int:
    analyzer = read("src/analyzer.cpp")
    analyzer_header = read("src/analyzer.hpp")
    plugin = read("src/plugin.cpp")
    standalone = read("src/standalone.cpp")
    makefile = read("Makefile")
    failures: list[str] = []

    signature_start = analyzer.index("FullMixOwnership build_full_mix_ownership")
    signature_end = analyzer.index("\n{", signature_start)
    signature = analyzer[signature_start:signature_end]
    for flag in ("bool enable_vocal_detection", "bool enable_other_detection"):
        if flag not in signature:
            failures.append(f"full-mix ownership signature is missing {flag}")

    for call in ("if (enable_vocal_detection)", "if (enable_other_detection)"):
        if call not in analyzer:
            failures.append(f"disabled optional path is not runtime-gated: {call}")

    if "int active_guitar_cells" in analyzer or "++active_guitar_cells" in analyzer:
        failures.append("unused active_guitar_cells warning path remains")

    if "show_other_row" in plugin:
        failures.append("OBS still exposes the non-functional show_other_row setting")

    for flag in ("enable_vocal_detection = false", "enable_other_detection = false"):
        if flag not in analyzer_header:
            failures.append(f"AnalysisSettings default is missing {flag}")
        if f'obs_data_set_default_bool(settings, "{flag.split()[0]}", false)' not in plugin:
            failures.append(f"OBS default is missing {flag}")

    if "experimental_pcm_tempo_correction = false" not in analyzer_header:
        failures.append("unvalidated PCM tempo correction must remain disabled by default")

    for flag in ("enable_vocal_detection", "enable_other_detection"):
        if f"bool {flag} = false" not in standalone:
            failures.append(f"standalone default is missing {flag}")
        if f"settings_.{flag} = options.{flag};" not in standalone:
            failures.append(f"standalone propagation is missing {flag}")
        if f'pending_settings.{flag}' not in plugin or f'settings.{flag}' not in plugin:
            failures.append(f"OBS propagation is missing {flag}")

    for legacy_height in ("configured_height == 540", "configured_height == 520", "configured_height == 490"):
        if legacy_height not in plugin:
            failures.append(f"legacy visualizer height migration is missing {legacy_height}")
    if "show_vocal_row && configured_height == mao::kDefaultVisualizerHeight" not in plugin:
        failures.append("vocal-row height migration is missing")

    install_start = makefile.index("install-user:")
    install_end = makefile.find("\n\n", install_start)
    install_recipe = makefile[install_start : install_end if install_end >= 0 else len(makefile)]
    if "$(BASIC_PITCH_ONNX_MODEL)" in install_recipe:
        failures.append("default install still copies the optional Basic Pitch model")
    install_target = re.search(r"(?m)^install-user-basic-pitch:[^\n]*", makefile)
    if not install_target or "$(BASIC_PITCH_ONNX_MODEL)" not in install_target.group(0):
        failures.append("explicit Basic Pitch install target is missing")

    all_rule = re.search(r"(?ms)^all:.*?(?=^[^\t #].*:|\Z)", makefile)
    if not all_rule:
        failures.append("could not locate the all Makefile rule")
        print("all-rule search failed; matching target lines:")
        for line_number, line in enumerate(makefile.splitlines(), 1):
            if line.startswith("all"):
                print(f"{line_number}: {line}")
    elif "ONNXRUNTIME_LIBRARY" in all_rule.group(0) or "BASIC_PITCH_ONNX_MODEL" in all_rule.group(0):
        failures.append("default all rule still pulls optional Basic Pitch assets")
        print("default all rule:\n" + all_rule.group(0).rstrip())

    if failures:
        print("follow-up configuration regressions:")
        for failure in failures:
            print(f"- {failure}")
        return 1

    make_text = read_makefile(Path("Makefile"))
    require(
        "$(BUILD_DIR)/basic_pitch_onnx_runtime.o:" in make_text
        and "-DMAO_NO_ONNX_RUNTIME" in make_text,
        "default Basic Pitch runtime must compile as a stub",
    )
    require(
        "$(BASIC_PITCH_REAL_RUNTIME_OBJ):" in make_text
        and "$(ONNXRUNTIME_HEADER)" in make_text,
        "real Basic Pitch runtime must remain an explicit ONNX-dependent target",
    )
    install_marker = "install-user-basic-pitch:"
    install_start = make_text.find(install_marker)
    install_line = make_text[install_start:].splitlines()[0] if install_start >= 0 else ""
    require(
        "BASIC_PITCH_PLUGIN ?=" in make_text
        and "$(BASIC_PITCH_PLUGIN)" in install_line,
        "Basic Pitch install must build the opt-in plugin",
    )
    require(
        "$(BUILD_DIR)/basic_pitch_onnx_runtime_tests: $(BASIC_PITCH_REAL_RUNTIME_OBJ)" in make_text,
        "Basic Pitch runtime tests must use the real runtime object",
    )
    require(
        "$(BUILD_DIR)/basic_pitch_onnx_signal_tests: $(BASIC_PITCH_REAL_RUNTIME_OBJS)" in make_text,
        "Basic Pitch signal tests must use the real runtime objects",
    )
    require(
        "$(BUILD_DIR)/basic_pitch_onnx_worker_tests: $(BASIC_PITCH_REAL_RUNTIME_OBJS)" in make_text,
        "Basic Pitch worker tests must use the real runtime objects",
    )
    require(
        "$(BUILD_DIR)/basic_pitch_onnx_musicnet: $(ANALYZER_ONNX_TEST_OBJ)" in make_text
        and "$(BUILD_DIR)/basic_pitch_medleydb_context: $(ANALYZER_ONNX_TEST_OBJ)" in make_text,
        "ONNX analyzer corpus tests must use the real runtime object",
    )
    require(
        "show_other_row" not in read_makefile(Path("src/visualizer_renderer.hpp"))
        and "show_other_row" not in read_makefile(Path("src/visualizer_renderer.cpp")),
        "renderer must not retain the removed no-op Other row setting",
    )
    require(
        "PLUGIN_OBJS :=" in make_text
        and "PLUGIN_OBJS := $(BUILD_DIR)/analyzer.o" in make_text
        and "$(BASIC_PITCH_RUNTIME_OBJS)" not in make_text.split("PLUGIN_OBJS :=", 1)[1].split("\n", 1)[0],
        "default plugin must not link Basic Pitch support objects",
    )
    require(
        "$(BUILD_DIR)/analyzer.o:" in make_text
        and "-DMAO_DISABLE_BASIC_PITCH" in make_text,
        "default analyzer must compile with Basic Pitch disabled",
    )
    require(
        "$(BUILD_DIR)/analyzer_basic_pitch.o:" in make_text
        and "-DMAO_ENABLE_BASIC_PITCH" in make_text,
        "opt-in analyzer must compile with Basic Pitch enabled",
    )
    require(
        "$(BUILD_DIR)/analyzer_test_basic_pitch.o" in make_text
        and "ANALYZER_ONNX_TEST_OBJ := $(BUILD_DIR)/analyzer_test_basic_pitch.o" in make_text,
        "ONNX analyzer tests must use the Basic Pitch-enabled analyzer object",
    )
    print("follow-up configuration: ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
