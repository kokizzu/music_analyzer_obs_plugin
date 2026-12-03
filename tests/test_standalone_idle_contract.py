#!/usr/bin/env python3
"""Keep the standalone idle loop from polling at the active audio cadence."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src" / "standalone.cpp").read_text(encoding="utf-8")


def main() -> int:
    active = re.search(r"kStandaloneActiveLoopDelayMs\s*=\s*(\d+)", SOURCE)
    idle = re.search(r"kStandaloneIdleLoopDelayMs\s*=\s*(\d+)", SOURCE)
    if not active or not idle:
        raise AssertionError("standalone loop delay constants are missing")
    active_ms = int(active.group(1))
    idle_ms = int(idle.group(1))
    if active_ms != 2:
        raise AssertionError(f"active loop delay changed unexpectedly: {active_ms}ms")
    if idle_ms < 8 or idle_ms > 20:
        raise AssertionError(f"idle loop delay is outside the low-cost responsive range: {idle_ms}ms")
    if "SDL_Delay(analyzer.idle_silence() ? kStandaloneIdleLoopDelayMs" not in SOURCE:
        raise AssertionError("idle loop delay is not selected from analyzer idle state")
    if not re.search(r"if\s*\(skip\)\s*\{\s*engine_\.invalidate_audio_history\(\);\s*return false;", SOURCE):
        raise AssertionError("skipped idle audio must invalidate tempo and model input histories")
    print(f"standalone idle contract: active={active_ms}ms idle={idle_ms}ms")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
