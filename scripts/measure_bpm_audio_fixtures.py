#!/usr/bin/env python3
"""Measure BPM performance on bounded locally prepared labeled audio fixtures."""

import argparse
import os
from pathlib import Path
import re
import subprocess
import sys


SUMMARY = re.compile(
    r"tempo hits (\d+)/(\d+), no-estimate (\d+), mean abs error ([0-9.]+), max abs error ([0-9.]+)"
)
DIAGNOSTIC = re.compile(
    r"MAESTRO tempo diag\tid=([^\t]+)\texpected=([0-9.]+)\tgot=([0-9.]+)\traw=([0-9.]+)"
    r"\tconfidence=([0-9.]+).*?\terror=([0-9.]+)\tstatus=([^\t]+)"
)


def parse_fixture(value: str) -> tuple[str, Path]:
    label, separator, root = value.partition("=")
    if not separator or not label or not root:
        raise argparse.ArgumentTypeError("fixture must be LABEL=PATH")
    return label, Path(root)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", required=True)
    parser.add_argument("--fixture", action="append", type=parse_fixture, required=True)
    parser.add_argument("--required-recordings", type=int, default=5)
    parser.add_argument("--scan-recordings", type=int, default=100)
    parser.add_argument("--max-seconds", type=int, default=3)
    parser.add_argument("--tolerance", type=int, default=8)
    parser.add_argument("--min-pass-percent", type=int, default=0)
    args = parser.parse_args()

    for label, root in args.fixture:
        manifest = root / "maestro-v3.0.0.csv"
        if not manifest.is_file():
            print(f"{label}: missing local labeled fixture: {manifest}", file=sys.stderr)
            return 2
        env = os.environ.copy()
        env.update(
            {
                "MUSIC_ANALYZER_MAESTRO_ROOT": str(root),
                "MUSIC_ANALYZER_MAESTRO_REQUIRED": "1",
                "MUSIC_ANALYZER_MAESTRO_REQUIRED_RECORDINGS": "1",
                "MUSIC_ANALYZER_MAESTRO_REQUIRED_WINDOWS": "1",
                "MUSIC_ANALYZER_MAESTRO_MIN_ACTIVE_NOTES_PER_WINDOW": "1",
                "MUSIC_ANALYZER_MAESTRO_MIN_PITCH_CLASSES_PER_WINDOW": "1",
                "MUSIC_ANALYZER_MAESTRO_INSPECT_ONLY": "1",
                "MUSIC_ANALYZER_MAESTRO_VALIDATE_BPM": "1",
                "MUSIC_ANALYZER_MAESTRO_MEASURE_ALL_TEMPO": "0",
                "MUSIC_ANALYZER_MAESTRO_REQUIRED_TEMPO_RECORDINGS": str(args.required_recordings),
                "MUSIC_ANALYZER_MAESTRO_MAX_RECORDINGS": str(args.scan_recordings),
                "MUSIC_ANALYZER_MAESTRO_MIN_BPM_PASS_PERCENT": str(args.min_pass_percent),
                "MUSIC_ANALYZER_MAESTRO_BPM_TOLERANCE": str(args.tolerance),
                "MUSIC_ANALYZER_MAESTRO_BPM_MAX_SECONDS": str(args.max_seconds),
            }
        )
        result = subprocess.run([args.binary], env=env, capture_output=True, text=True, check=False)
        output = result.stdout + result.stderr
        print(f"== {label} ({root}) ==")
        if result.returncode != 0:
            print(output, end="" if output.endswith("\n") else "\n")
            print(f"{label}: analyzer exited with {result.returncode}", file=sys.stderr)
            return result.returncode
        summary = SUMMARY.search(output)
        if not summary:
            print(output, end="" if output.endswith("\n") else "\n")
            print(f"{label}: BPM summary line was missing", file=sys.stderr)
            return 1
        hits, measured, _, mean_error, max_error = summary.groups()
        for line in output.splitlines():
            if line.startswith("analyzer_maestro: tempo hits") or line.startswith("analyzer_maestro: inspect"):
                print(line)
            diagnostic = DIAGNOSTIC.search(line)
            if diagnostic:
                recording_id, expected, got, raw, confidence, error, status = diagnostic.groups()
                print(
                    f"id={recording_id} expected={expected} got={got} raw={raw} "
                    f"confidence={confidence} error={error} status={status}"
                )
        if int(measured) < args.required_recordings:
            print(
                f"{label}: expected at least {args.required_recordings} recordings, measured {measured}",
                file=sys.stderr,
            )
            return 1
        print(
            f"{label}: {hits}/{measured} within {args.tolerance} BPM; "
            f"mean absolute error {mean_error}, maximum {max_error}"
        )
    return 0


if __name__ == "__main__":
    sys.exit(main())
