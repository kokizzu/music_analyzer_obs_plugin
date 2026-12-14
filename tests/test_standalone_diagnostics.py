#!/usr/bin/env python3
"""Verify persistent standalone logs include normal exits and detect crashes."""

from __future__ import annotations

import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def fail(message: str) -> None:
    raise SystemExit(f"test_standalone_diagnostics: {message}")


def run_version(binary: Path, env: dict[str, str]) -> subprocess.CompletedProcess[str]:
    result = subprocess.run(
        [str(binary), "--version"],
        check=False,
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        timeout=15,
    )
    if result.returncode != 0:
        fail(f"--version exited {result.returncode}: {result.stderr.strip()}")
    return result


def main() -> int:
    if len(sys.argv) != 2:
        fail("usage: test_standalone_diagnostics.py STANDALONE_BINARY")

    binary = Path(sys.argv[1]).resolve()
    if not binary.is_file():
        fail(f"standalone binary is missing: {binary}")

    if os.name == "nt":
        log_path = binary.with_suffix(".log")
        previous_size = log_path.stat().st_size if log_path.exists() else 0
        result = run_version(binary, os.environ.copy())
        del result
        if not log_path.is_file():
            fail(f"Windows standalone did not create its adjacent log: {log_path}")
        with log_path.open("rb") as log:
            log.seek(previous_size)
            appended = log.read().decode("utf-8", errors="replace")
        if "Windows diagnostic run" not in appended or "standalone exit status: 0" not in appended:
            fail("Windows standalone did not append its run header and exit status")
        print("test_standalone_diagnostics: Windows log exit marker passed")
        return 0

    with tempfile.TemporaryDirectory(prefix="standalone-diagnostics-") as temporary:
        root = Path(temporary)
        env = os.environ.copy()
        env["HOME"] = str(root / "home")
        env["XDG_DATA_HOME"] = str(root / "xdg-data")
        env["SDL_VIDEODRIVER"] = "dummy"
        env["SDL_AUDIODRIVER"] = "dummy"

        first_run = run_version(binary, env)
        if "standalone diagnostics are being written to" not in first_run.stderr:
            fail("log path was not printed to the launching terminal")
        if not first_run.stdout.strip():
            fail("--version output was lost when stderr was redirected")
        logs = list((root / "xdg-data").rglob("standalone.log"))
        if len(logs) != 1:
            fail(f"expected one persistent log under XDG_DATA_HOME, got {logs}")
        log_path = logs[0]
        expected_log = root / "xdg-data" / "kokizzu" / "music_analyzer_obs_plugin" / "standalone.log"
        if log_path != expected_log:
            fail(f"unexpected log location: expected {expected_log}, got {log_path}")
        first_log = log_path.read_text(encoding="utf-8")
        if "standalone run started" not in first_log or "standalone exit status: 0" not in first_log:
            fail("normal --version run did not record its start and exit status")

        invalid = subprocess.run(
            [str(binary), "--invalid-diagnostic-test-option"],
            check=False,
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            timeout=15,
        )
        if invalid.returncode != 2:
            fail(f"invalid option exited {invalid.returncode}, expected 2")
        if "standalone exit status: 2" not in log_path.read_text(encoding="utf-8"):
            fail("nonzero standalone exit status was not persisted")

        process = subprocess.Popen(
            [str(binary), "--default-input", "--hold", "--no-hardware"],
            env=env,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        try:
            deadline = time.monotonic() + 10.0
            while time.monotonic() < deadline:
                if process.poll() is not None:
                    fail(f"held standalone exited early with status {process.returncode}")
                text = log_path.read_text(encoding="utf-8")
                if text.count("standalone run started") >= 3 and "active audio source:" in text:
                    break
                time.sleep(0.02)
            else:
                fail("held standalone did not open the dummy capture source")
            process.kill()
            process.wait(timeout=5)
        finally:
            if process.poll() is None:
                process.kill()
                process.wait(timeout=5)

        run_version(binary, env)
        final_log = log_path.read_text(encoding="utf-8")
        if "previous standalone run ended without an exit record" not in final_log:
            fail("next launch did not diagnose the killed standalone run")
        if final_log.count("standalone exit status: 0") != 2:
            fail("normal run exit records were not preserved across launches")
        if final_log.count("standalone exit status: 2") != 1:
            fail("nonzero exit record was not preserved across launches")

    print("test_standalone_diagnostics: persistent exit and crash markers passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
