#!/usr/bin/env python3
"""Check that live audio capture keeps the platform recovery paths enabled."""

from pathlib import Path


def require(text: str, fragment: str, path: Path) -> None:
    if fragment not in text:
        raise SystemExit(f"{path}: missing required capture recovery fragment: {fragment}")


def main() -> int:
    windows_path = Path("src/standalone.cpp")
    windows_loopback_path = Path("src/windows_loopback.hpp")
    windows_input_path = Path("src/windows_input_capture.hpp")
    diagnostics_path = Path("src/capture_diagnostics.hpp")
    android_path = Path("android/app/src/main/java/dev/benalu/musicanalyzer/MainActivity.java")
    windows = windows_path.read_text(encoding="utf-8")
    loopback = windows_loopback_path.read_text(encoding="utf-8")
    windows_input = windows_input_path.read_text(encoding="utf-8")
    diagnostics = diagnostics_path.read_text(encoding="utf-8")
    android = android_path.read_text(encoding="utf-8")

    for fragment in (
        '"standalone_audio_recovery.hpp"',
        "active_sdl_capture_was_removed",
        "audio device removed; attempting selected-source recovery",
        "SDL audio device added; retrying source recovery",
        "audio source recovery retry in",
        "SDL capture stopped; scheduling selected-source recovery",
        "Pulse/PipeWire monitor stream ended; attempting recovery",
        "bool loopback_reconnect_pending = false;",
        "open_live_source(live_source_index)",
        "WASAPI speaker loopback lost; attempting automatic recovery",
        "std::chrono::milliseconds(delay_ms)",
        "capture_diagnostics.record_dropped_frames(",
        "capture_diagnostics.record_reconnects();",
        "dropped_frames=%llu dropped_ms=%.3f reconnects=%llu",
    ):
        require(windows, fragment, windows_path)
    require(diagnostics, "dropped_milliseconds() const noexcept", diagnostics_path)
    require(diagnostics, "reconnects() const noexcept", diagnostics_path)
    require(windows_input, "dropped_duration_microseconds_", windows_input_path)
    require(windows_input, "reconnects_.fetch_add", windows_input_path)
    require(windows_input, "dropped_ms=%.3f limit_ms=250", windows_input_path)
    require(loopback, "constexpr REFERENCE_TIME kBufferDuration = 100 * 10000;", windows_loopback_path)
    require(loopback, "AUDCLNT_STREAMFLAGS_LOOPBACK", windows_loopback_path)
    require(loopback, "format_->wBitsPerSample == 24", windows_loopback_path)
    require(loopback, "0x00800000", windows_loopback_path)
    if "SDL_ShowSimpleMessageBox" in windows:
        raise SystemExit("src/standalone.cpp: live loopback failure must not block recovery with a modal dialog")

    for fragment in (
        "private boolean runAudioCaptureSession(int bufferFrames, float[] samples, short[] pcmSamples)",
        "count == AudioRecord.ERROR_DEAD_OBJECT || count < 0",
        "AudioRecord read failed; retrying the input route",
        "private static final long AUDIO_RESTART_DELAY_MS = 250L;",
        "SystemClock.sleep(AUDIO_RESTART_DELAY_MS)",
    ):
        require(android, fragment, android_path)

    print("audio capture recovery checks: ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
