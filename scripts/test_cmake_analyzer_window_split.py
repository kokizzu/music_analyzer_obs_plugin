#!/usr/bin/env python3
"""Configure CMake and build the split analyzer-window translation unit."""

from __future__ import annotations

from pathlib import Path
import shutil
import subprocess
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]


def executable(name: str) -> str:
    system_path = Path("/usr/bin") / name
    if system_path.is_file():
        return str(system_path)
    resolved = shutil.which(name)
    if not resolved:
        raise RuntimeError(f"required build tool is unavailable: {name}")
    return resolved


def main() -> None:
    started = time.monotonic()
    with tempfile.TemporaryDirectory(prefix="music-analyzer-cmake-window-") as temporary:
        build = Path(temporary)
        for command in (
            [executable("cmake"), "-S", str(ROOT), "-B", str(build)],
            [executable("cmake"), "--build", str(build), "--target", "music-analyzer-obs", "analyzer_window_settings"],
            [executable("ctest"), "--test-dir", str(build), "-R", "^analyzer_window_settings$", "--output-on-failure"],
        ):
            subprocess.run(command, cwd=ROOT, check=True)
    print(f"CMake analyzer-window configure/build/test passed in {time.monotonic() - started:.2f}s")


if __name__ == "__main__":
    main()
