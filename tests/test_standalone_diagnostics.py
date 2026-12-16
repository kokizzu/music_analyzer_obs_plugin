#!/usr/bin/env python3
"""Verify persistent standalone logs include normal exits and detect crashes."""

from __future__ import annotations

import os
import math
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROTATE_BYTES = 2 * 1024 * 1024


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
            log.seek(previous_size if previous_size < ROTATE_BYTES else 0)
            appended = log.read().decode("utf-8", errors="replace")
        if "Windows diagnostic run" not in appended or "standalone exit status: 0" not in appended:
            fail("Windows standalone did not append its run header and exit status")
        with log_path.open("ab") as log:
            filler_line = b"rotation-test-filler\n"
            log.write(filler_line * (ROTATE_BYTES // len(filler_line) + 1))
        run_version(binary, os.environ.copy())
        rotated_path = Path(str(log_path) + ".1")
        if not rotated_path.is_file() or "Windows diagnostic log rotated" not in log_path.read_text(encoding="utf-8"):
            fail("Windows standalone did not rotate an oversized log")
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

        raw_path = root / "latency-summary-test.f32"
        with raw_path.open("wb") as raw:
            for sample in range(48000):
                raw.write(struct.pack("<f", 0.25 * math.sin(2.0 * math.pi * 440.0 * sample / 48000.0)))
        for debug_audio in (False, True):
            arguments = [str(binary), "--raw-f32le", str(raw_path), "--no-hardware"]
            if debug_audio:
                arguments.append("--debug-audio")
            result = subprocess.run(
                arguments,
                check=False,
                env=env,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
                timeout=30,
            )
            if result.returncode != 0:
                fail(f"raw-audio debug={debug_audio} exited {result.returncode}: {result.stderr.strip()}")
            summaries = [line for line in result.stderr.splitlines() if line.startswith("latency summary:")]
            if bool(summaries) != debug_audio:
                fail(f"debug={debug_audio} emitted unexpected latency summaries")
            if debug_audio:
                for stage in ("analysis", "render", "present"):
                    if not any(f"stage={stage} " in line and "samples=0 " not in line and
                               "retained=0 " not in line and "p95_ms=" in line and "p99_ms=" in line
                               for line in summaries):
                        fail(f"debug-audio omitted bounded {stage} latency percentiles")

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
            [str(binary), "--default-input", "--hold", "--no-hardware", "--debug-audio"],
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
                    heartbeat = next((line for line in text.splitlines()
                                      if line.startswith("capture heartbeat:")), "")
                    if heartbeat:
                        if "dropped_frames=0 dropped_ms=0.000 reconnects=0" not in heartbeat:
                            fail(f"dummy capture heartbeat has unexpected drop/reconnect counts: {heartbeat}")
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

        # Make the crash-containing log oversized without pushing the last run
        # header outside the scanner's tail window. This remains isolated to
        # the temporary preference directory above.
        crash_log = log_path.read_bytes()
        filler_line = b"rotation-test-filler\n"
        filler = filler_line * (ROTATE_BYTES // len(filler_line) + 1)
        log_path.write_bytes(filler + crash_log)
        run_version(binary, env)
        final_log = log_path.read_text(encoding="utf-8")
        if "previous standalone run ended without an exit record" not in final_log:
            fail("next launch did not diagnose the killed standalone run")
        rotated_path = Path(str(log_path) + ".1")
        if not rotated_path.is_file():
            fail("oversized diagnostic log was not rotated to the first backup")
        rotated_log = rotated_path.read_text(encoding="utf-8")
        latest_start = rotated_log.rfind("standalone run started")
        latest_exit = rotated_log.rfind("standalone exit status:")
        if latest_start < 0 or latest_start < latest_exit:
            fail("rotation did not retain the most recent incomplete run evidence")
        active_before_second_rotation = log_path.read_bytes()
        log_path.write_bytes(filler + active_before_second_rotation)
        run_version(binary, env)
        backup_two = Path(str(log_path) + ".2")
        backup_one = Path(str(log_path) + ".1")
        if not backup_two.is_file() or not backup_one.is_file():
            fail("second rotation did not retain both recent log segments")
        retained_crash = backup_two.read_text(encoding="utf-8")
        latest_start = retained_crash.rfind("standalone run started")
        latest_exit = retained_crash.rfind("standalone exit status:")
        if latest_start < 0 or latest_start < latest_exit:
            fail("second rotation discarded recent incomplete-run evidence")
        combined_log = retained_crash + backup_one.read_text(encoding="utf-8") + log_path.read_text(encoding="utf-8")
        if combined_log.count("standalone exit status: 0") != 3:
            fail("normal run exit records were not preserved across rotation")
        if combined_log.count("standalone exit status: 2") != 1:
            fail("nonzero exit record was not preserved across rotation")

    print("test_standalone_diagnostics: persistent exit and crash markers passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
