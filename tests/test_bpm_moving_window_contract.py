#!/usr/bin/env python3
"""Guard the OBS BPM contract against stale tracker fallbacks."""

from __future__ import annotations

import pathlib
import re
import sys


ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from analyzer_source import read_analyzer_source  # noqa: E402

ANALYZER = read_analyzer_source(ROOT).text
HEADER = (ROOT / "src" / "analyzer.hpp").read_text()


def require(pattern: str, text: str, message: str) -> None:
    if not re.search(pattern, text, re.DOTALL):
        raise AssertionError(message)


def main() -> int:
    require(
        r"(?:const )?SourceBpmEstimate immediate_source = "
        r"estimate_source_bpm\(interval_seconds, 3\.0f\);",
        ANALYZER,
        "BPM estimator must compute a three-second source window",
    )
    require(
        r"snapshot\.immediate_source_bpm = immediate_source_bpm;"
        r".*?bpm_display_stability_\.update\("
        r".*?snapshot\.estimated_bpm = stable_display_bpm;",
        ANALYZER,
        "every analysis hop must publish the fresh source estimate through the display stabilizer",
    )
    for fallback in [
        "kEnablePermissiveBeatTrackerFallback",
        "kEnablePhaseBeatTrackerConsensus",
        "kEnableHighTempoBeatTrackerFallback",
    ]:
        require(
            rf"constexpr bool {fallback} = false;",
            HEADER,
            f"{fallback} must stay disabled so it cannot replace the moving-window BPM",
        )
    print("test_bpm_moving_window_contract: ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
