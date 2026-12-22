#!/usr/bin/env python3
"""Promote a verified DeFormer checkpoint or measure one released 4 s window."""
from __future__ import annotations

import argparse
import hashlib
import os
import platform
import re
import resource
import signal
import shutil
import stat
import statistics
import sys
import time
from pathlib import Path


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(8 * 1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def scratch_manifest(path: str) -> tuple[Path, list[str], str, int]:
    requested = Path(path)
    if not path or requested.is_symlink():
        raise ValueError("scratch cleanup needs a real task-owned directory")
    root = requested.resolve(strict=True)
    if root.parent != Path("/tmp").resolve() or not root.name.startswith("deformer-measure.") or not root.is_dir():
        raise ValueError(f"refusing cleanup outside a private DeFormer scratch directory: {root}")
    rows = []
    digest = hashlib.sha256()
    total_bytes = 0
    for item in [root, *sorted(root.rglob("*"))]:
        relative = "." if item == root else item.relative_to(root).as_posix()
        info = item.lstat()
        if stat.S_ISLNK(info.st_mode):
            kind, size = "link", 0
            detail = os.readlink(item)
        elif stat.S_ISDIR(info.st_mode):
            kind, size, detail = "dir", 0, ""
        elif stat.S_ISREG(info.st_mode):
            kind, size, detail = "file", info.st_size, ""
            total_bytes += size
        else:
            kind, size, detail = "other", info.st_size, ""
        row = f"{relative}\0{kind}\0{size}\0{info.st_mtime_ns}\0{detail}"
        digest.update(row.encode("utf-8", errors="surrogateescape"))
        rows.append(f"{kind}\t{size}\t{relative}")
    return root, rows, digest.hexdigest(), total_bytes


def plan_scratch_cleanup(path: str) -> int:
    root, rows, fingerprint, total_bytes = scratch_manifest(path)
    print(f"DeFormer scratch cleanup plan\tpath={root}\tfiles_bytes={total_bytes}\tentries={len(rows)}\tfingerprint={fingerprint}")
    for row in rows:
        print(row)
    return 0


def cleanup_scratch(path: str, expected_fingerprint: str) -> int:
    root, _rows, fingerprint, total_bytes = scratch_manifest(path)
    if not expected_fingerprint or fingerprint != expected_fingerprint:
        raise ValueError(f"scratch inventory changed; expected {expected_fingerprint}, found {fingerprint}")
    shutil.rmtree(root)
    print(f"DeFormer scratch cleanup\tpath={root}\tremoved_bytes={total_bytes}\tfingerprint={fingerprint}")
    return 0


def core_dump_manifest() -> tuple[Path, int, str, str]:
    path = Path(__file__).resolve().parents[1] / "core"
    if path.is_symlink():
        raise ValueError(f"refusing to handle a symlink as a core dump: {path}")
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode):
        raise ValueError(f"expected a regular core dump: {path}")
    fingerprint_input = f"{info.st_dev}:{info.st_ino}:{info.st_size}:{info.st_mtime_ns}:{info.st_ctime_ns}"
    fingerprint = hashlib.sha256(fingerprint_input.encode()).hexdigest()
    return path, info.st_size, str(info.st_mtime_ns), fingerprint


def plan_core_dump_cleanup() -> int:
    path, size, modified_ns, fingerprint = core_dump_manifest()
    print(f"DeFormer core cleanup plan\tpath={path}\tbytes={size}\tmtime_ns={modified_ns}\tfingerprint={fingerprint}")
    return 0


def cleanup_core_dump(expected_fingerprint: str) -> int:
    path, size, _modified_ns, fingerprint = core_dump_manifest()
    if not expected_fingerprint or fingerprint != expected_fingerprint:
        raise ValueError(f"core dump changed; expected {expected_fingerprint}, found {fingerprint}")
    path.unlink()
    print(f"DeFormer core cleanup\tpath={path}\tremoved_bytes={size}\tfingerprint={fingerprint}")
    return 0


def promote_checkpoint(source: Path, destination: Path, expected_sha256: str) -> int:
    if not source.is_file():
        raise FileNotFoundError(f"staged checkpoint does not exist: {source}")
    if destination.exists():
        raise FileExistsError(f"refusing to replace existing checkpoint: {destination}")
    if source.stat().st_dev != destination.parent.stat().st_dev:
        raise OSError("staged and final checkpoint must be on the same filesystem")
    actual = sha256(source)
    if actual.lower() != expected_sha256.lower():
        raise ValueError(f"checkpoint SHA-256 mismatch: expected {expected_sha256}, got {actual}")
    size = source.stat().st_size
    os.replace(source, destination)
    print(f"DeFormer checkpoint\tpath={destination}\tbytes={size}\tsha256={actual}")
    return 0


def percentile(values: list[float], fraction: float) -> float:
    ordered = sorted(values)
    position = (len(ordered) - 1) * fraction
    lower = int(position)
    upper = min(lower + 1, len(ordered) - 1)
    return ordered[lower] + (ordered[upper] - ordered[lower]) * (position - lower)


def resident_kib() -> tuple[int | None, int | None]:
    current = high_water = None
    try:
        for line in Path("/proc/self/status").read_text().splitlines():
            if line.startswith("VmRSS:"):
                current = int(line.split()[1])
            elif line.startswith("VmHWM:"):
                high_water = int(line.split()[1])
    except OSError:
        pass
    if high_water is None:
        high_water = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    return current, high_water


def measure(args: argparse.Namespace) -> int:
    if not args.source or not args.checkpoint:
        raise ValueError("measurement needs both --source and --checkpoint")
    source = Path(args.source).resolve()
    checkpoint = Path(args.checkpoint).resolve()
    if not (source / "deformer" / "inference.py").is_file():
        raise FileNotFoundError(f"not an official DeFormer source checkout: {source}")
    if not checkpoint.is_file():
        raise FileNotFoundError(f"checkpoint does not exist: {checkpoint}")

    sys.path.insert(0, str(source))
    import torch
    from deformer.inference import Separator, load_model

    print(f"DeFormer runtime\tpython={platform.python_version()}\ttorch={torch.__version__}\tbackend={torch.version.hip or torch.version.cuda or 'cpu'}", flush=True)
    version_match = re.match(r"^(\d+)\.(\d+)", torch.__version__)
    if version_match is None or tuple(map(int, version_match.groups())) < (2, 6):
        raise RuntimeError(f"DeFormer requires torch>=2.6; found {torch.__version__}")

    if args.device == "auto":
        device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    else:
        device = torch.device(args.device)
    if device.type == "cuda" and not torch.cuda.is_available():
        raise RuntimeError("the requested CUDA/ROCm device is unavailable to this PyTorch process")

    print(f"DeFormer runtime\tdevice={device}\tcpu_count={os.cpu_count()}\ttorch_threads={torch.get_num_threads()}", flush=True)
    try:
        print(f"DeFormer runtime\tload_average={','.join(f'{v:.2f}' for v in os.getloadavg())}")
    except OSError:
        pass
    if device.type == "cuda":
        props = torch.cuda.get_device_properties(device)
        print(f"DeFormer runtime\taccelerator={props.name}\tdevice_memory_bytes={props.total_memory}")

    start = time.perf_counter()
    model = load_model(checkpoint, device=device)
    if device.type == "cuda":
        torch.cuda.synchronize(device)
    load_ms = (time.perf_counter() - start) * 1000.0
    print(f"DeFormer model_load\tms={load_ms:.2f}", flush=True)
    cfg = model.cfg
    sample_count = int(cfg.segment_samples)
    sample_rate = int(cfg.sample_rate)
    generator = torch.Generator(device="cpu").manual_seed(1701)
    wav = torch.randn((int(cfg.audio_channels), sample_count), generator=generator).mul_(0.05)
    separator = Separator(model, overlap=0.5, batch_size=1)

    def run_window():
        if device.type == "cuda":
            torch.cuda.synchronize(device)
        began = time.perf_counter()
        stems = separator.separate_tensor(wav)
        if device.type == "cuda":
            torch.cuda.synchronize(device)
        elapsed = (time.perf_counter() - began) * 1000.0
        return stems, elapsed

    if device.type == "cuda":
        loaded_vram = torch.cuda.memory_allocated(device)
        torch.cuda.reset_peak_memory_stats(device)
    else:
        loaded_vram = peak_vram = 0

    print("DeFormer inference\tstage=first_window_started", flush=True)
    first, first_ms = run_window()
    expected_shape = (len(cfg.sources), int(cfg.audio_channels), sample_count)
    if tuple(first.shape) != expected_shape:
        raise RuntimeError(f"unexpected output shape: {tuple(first.shape)} != {expected_shape}")
    del first
    for _ in range(args.warmups):
        print("DeFormer inference\tstage=warmup_started", flush=True)
        stems, _ = run_window()
        del stems
    samples: list[float] = []
    for _ in range(args.repetitions):
        print(f"DeFormer inference\tstage=timed_window_started\tindex={len(samples) + 1}", flush=True)
        stems, elapsed_ms = run_window()
        samples.append(elapsed_ms)
        del stems

    mean_ms = statistics.fmean(samples)
    p50_ms = percentile(samples, 0.50)
    p95_ms = percentile(samples, 0.95)
    print(f"DeFormer window\tsample_rate={sample_rate}\tseconds={sample_count / sample_rate:.3f}\tshape=2x{sample_count}")
    print(f"DeFormer latency_ms\tmodel_load={load_ms:.2f}\tfirst_window={first_ms:.2f}\twarm_mean={mean_ms:.2f}\tp50={p50_ms:.2f}\tp95={p95_ms:.2f}\tmin={min(samples):.2f}\tmax={max(samples):.2f}\trepetitions={len(samples)}")
    print(f"DeFormer cadence\twindows_per_second={1000.0 / mean_ms:.2f}\trequired_windows_per_second=20\twarm_mean_fits_50ms={int(mean_ms <= 50.0)}\tp95_fits_50ms={int(p95_ms <= 50.0)}")
    current_rss, peak_rss = resident_kib()
    print(f"DeFormer memory\trss_current_kib={current_rss}\trss_peak_kib={peak_rss}")
    if device.type == "cuda":
        peak_vram = torch.cuda.max_memory_allocated(device)
        print(f"DeFormer memory\tvram_loaded_bytes={loaded_vram}\tvram_peak_bytes={peak_vram}\tvram_peak_increment_bytes={max(0, peak_vram - loaded_vram)}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", default="", help="path to an official DeFormer checkout")
    parser.add_argument("--checkpoint", default="", help="local released checkpoint")
    parser.add_argument("--device", choices=("auto", "cpu", "cuda"), default="auto")
    parser.add_argument("--warmups", type=int, default=1)
    parser.add_argument("--repetitions", type=int, default=7)
    parser.add_argument("--timeout-seconds", type=int, default=180)
    parser.add_argument("--promote-from", default="", help="verified staged checkpoint to rename")
    parser.add_argument("--promote-to", default="", help="final checkpoint path")
    parser.add_argument("--expected-sha256", default="", help="required SHA-256 for checkpoint promotion")
    parser.add_argument("--plan-cleanup-scratch", default=None, help="list one private task-owned scratch tree")
    parser.add_argument("--cleanup-scratch", default=None, help="remove one planned private task-owned scratch tree")
    parser.add_argument("--expected-inventory-sha256", default="", help="required plan fingerprint for scratch cleanup")
    parser.add_argument("--plan-cleanup-core-dump", action="store_true", help="inspect the exact project-root core dump")
    parser.add_argument("--cleanup-core-dump", action="store_true", help="remove the reviewed project-root core dump")
    parser.add_argument("--expected-core-dump-fingerprint", default="", help="required identity from the core cleanup plan")
    args = parser.parse_args()
    if args.plan_cleanup_core_dump:
        return plan_core_dump_cleanup()
    if args.cleanup_core_dump:
        return cleanup_core_dump(args.expected_core_dump_fingerprint)
    if args.plan_cleanup_scratch is not None:
        return plan_scratch_cleanup(args.plan_cleanup_scratch)
    if args.cleanup_scratch is not None:
        return cleanup_scratch(args.cleanup_scratch, args.expected_inventory_sha256)
    if args.promote_from:
        if not args.promote_to or not args.expected_sha256:
            parser.error("checkpoint promotion requires --promote-to and --expected-sha256")
        return promote_checkpoint(Path(args.promote_from), Path(args.promote_to), args.expected_sha256)
    if args.warmups < 0 or args.repetitions < 1:
        parser.error("--warmups must be nonnegative and --repetitions must be positive")
    if args.timeout_seconds < 1:
        parser.error("--timeout-seconds must be positive")

    def timeout_handler(_signum, _frame):
        raise TimeoutError(f"benchmark exceeded {args.timeout_seconds} seconds")

    signal.signal(signal.SIGALRM, timeout_handler)
    signal.alarm(args.timeout_seconds)
    try:
        return measure(args)
    except Exception as exc:
        print(f"DeFormer benchmark failed\t{type(exc).__name__}: {exc}", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("DeFormer benchmark interrupted before the current window completed", file=sys.stderr)
        return 130
    finally:
        signal.alarm(0)


if __name__ == "__main__":
    raise SystemExit(main())
