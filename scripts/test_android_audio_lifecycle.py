#!/usr/bin/env python3
"""Check that Android capture follows the Activity lifecycle."""

from pathlib import Path


source = (
    Path(__file__).resolve().parents[1]
    / "android/app/src/main/java/dev/benalu/musicanalyzer/MainActivity.java"
).read_text(encoding="utf-8")
assert "protected void onPause()" in source
assert "protected void onResume()" in source
assert source.index("protected void onPause()") < source.index("protected void onDestroy()")
assert source.count("stopAudio();") >= 2
assert source.count("startAudio();") >= 3
print("android audio lifecycle: ok")
