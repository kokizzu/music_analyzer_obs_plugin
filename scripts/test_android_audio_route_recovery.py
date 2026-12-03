#!/usr/bin/env python3
"""Check Android input-only route recovery and callback debouncing."""
from pathlib import Path


SOURCE = Path("android/app/src/main/java/dev/benalu/musicanalyzer/MainActivity.java")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    required = (
        "if (containsInputDevice(addedDevices))",
        "if (containsInputDevice(removedDevices))",
        "private static boolean containsInputDevice(AudioDeviceInfo[] devices)",
        "device.isSource()",
        "AUDIO_ROUTE_RESTART_DEBOUNCE_NANOS",
        "audioRouteRequestNanos",
        "if (audioRouteChangeRequested || now - previous < AUDIO_ROUTE_RESTART_DEBOUNCE_NANOS)",
        "audioRouteChangeRequested = true",
    )
    for fragment in required:
        if fragment not in source:
            raise AssertionError(f"missing Android audio route recovery fragment: {fragment}")
    print("Android audio route recovery: ok")


if __name__ == "__main__":
    main()
