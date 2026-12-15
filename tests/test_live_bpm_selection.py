#!/usr/bin/env python3
"""Guard the confidence-based live source-BPM window selection."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from analyzer_source import read_analyzer_source  # noqa: E402


def main() -> None:
    source = read_analyzer_source(ROOT).text
    checks = {
        "extended confidence floor":
            "constexpr float kExtendedSourceConfidenceFloor = 0.58f;" in source,
        "weak short-window confidence":
            "immediate_source.confidence < kExtendedSourceConfidenceFloor" in source,
        "extended promotion margin":
            "kExtendedSourcePromotionMargin = 0.08f" in source,
        "confidence-based promotion":
            "immediate_source.confidence + kExtendedSourcePromotionMargin < extended_source.confidence"
            in source,
        "tempo-change guard":
            "extended_source_is_nearby" in source and
            "extended_source_is_usable && extended_source_is_nearby" in source,
    }
    failed = [name for name, passed in checks.items() if not passed]
    if failed:
        raise SystemExit("live BPM selection regression: " + ", ".join(failed))
    print(f"test_live_bpm_selection: {len(checks)} checks passed")


if __name__ == "__main__":
    main()
