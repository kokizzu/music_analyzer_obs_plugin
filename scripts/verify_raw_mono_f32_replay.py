#!/usr/bin/env python3
"""Replay one saved 60-second mono recording through the native pair analyzer."""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]
RAW = ROOT / "build/routing_duration_baseline/f3c7f7a446eed267/heldout-1.f32"
REPORT = RAW.parent / "report.json"
BUILD = ROOT / "build/piano_guitar_trial/5423eaeda3f96b38/build.json"


def digest(path: Path) -> str:
    value = hashlib.sha256()
    with path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            value.update(chunk)
    return value.hexdigest()


def atomic_json(path: Path, value: object) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(f".{path.name}.{time.time_ns()}.tmp")
    temporary.write_text(json.dumps(value, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    temporary.replace(path)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--phase", choices=("record", "verify"), required=True)
    parser.add_argument("--baseline", type=Path, required=True)
    args = parser.parse_args()

    try:
        report = json.loads(REPORT.read_text(encoding="utf-8"))
        recording = report["recordings"]["heldout-1"]
        build = json.loads(BUILD.read_text(encoding="utf-8"))
        binary = BUILD.parent / "pair"
        rate = int(recording["rate"])
        raw_digest = digest(RAW)
        binary_digest = digest(binary)
        if raw_digest != recording["prefix_sha256"] or binary_digest != build["binary_sha256"]:
            raise RuntimeError("saved recording or native pair binary differs from its recorded build")
        if args.phase == "record" and RAW.is_symlink():
            raise RuntimeError("baseline must be recorded before the raw file is moved")
        if args.phase == "verify" and not RAW.is_symlink():
            raise RuntimeError("post-migration replay must use the original path symlink")

        with tempfile.TemporaryDirectory(prefix="music-analyzer-raw-mono-replay-") as temporary:
            output = Path(temporary) / "replay.tsv"
            started = time.monotonic()
            subprocess.run([str(binary), str(RAW), str(rate), str(output)], check=True, timeout=1800)
            elapsed = time.monotonic() - started
            with output.open(newline="", encoding="utf-8") as stream:
                reader = csv.DictReader(stream, delimiter="\t")
                fields = reader.fieldnames
                if not fields:
                    raise RuntimeError("native replay produced no TSV header")
                stable_fields = [field for field in fields if not field.endswith("_ms")]
                rows = [{field: row[field] for field in stable_fields} for row in reader]
            semantic_digest = hashlib.sha256(
                json.dumps(rows, sort_keys=True, separators=(",", ":")).encode("utf-8")
            ).hexdigest()
        result = {
            "raw": str(RAW.relative_to(ROOT)),
            "raw_sha256": raw_digest,
            "binary_sha256": binary_digest,
            "rate": rate,
            "windows": len(rows),
            "semantic_sha256": semantic_digest,
            "elapsed_seconds": round(elapsed, 3),
        }
        if args.phase == "record":
            atomic_json(args.baseline, result)
        else:
            baseline = json.loads(args.baseline.read_text(encoding="utf-8"))
            for key in ("raw", "raw_sha256", "binary_sha256", "rate", "windows", "semantic_sha256"):
                if result[key] != baseline.get(key):
                    raise RuntimeError(f"post-migration replay differs from baseline field {key}")
            baseline_seconds = float(baseline["elapsed_seconds"])
            if elapsed > max(2.0, baseline_seconds * 2.0) and elapsed - baseline_seconds > 1.0:
                raise RuntimeError(
                    f"native replay slowed from {baseline_seconds:.3f}s to {elapsed:.3f}s through the external link"
                )
        print(json.dumps(result, sort_keys=True))
        return 0
    except (OSError, RuntimeError, ValueError, KeyError, json.JSONDecodeError, subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
        print(f"raw_mono_f32_replay: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
