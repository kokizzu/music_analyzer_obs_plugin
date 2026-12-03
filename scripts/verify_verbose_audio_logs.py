"""Check real Windows self-test logs include both silence skipping and analysis."""
from pathlib import Path

for name in ("MusicAnalyzer", "HalfMusicAnalyzer"):
    path = Path("build/windows-x64/portable") / (name + ".log")
    runs = path.read_text(errors="replace").split("=== Windows diagnostic run ")
    run = next((run for run in reversed(runs) if "analysis gate:" in run), "")
    assert run, f"{name}: self-test did not exercise verbose gates"
    for expected in ("action=skip", "action=analyze", "analysis result:", "duration_ms=", "silence_threshold="):
        assert expected in run, f"{name}: missing {expected}"
    print(f"{name}: runtime gate decisions and analysis timing verified")
