#!/usr/bin/env python3
"""Stage, review, and publish the bounded offline analyzer improvements."""

from pathlib import Path
import subprocess
import sys
from urllib.parse import urlsplit


ROOT = Path(__file__).resolve().parents[1]
VERIFIED_REPOSITORY = "kokizzu/music_analyzer_obs_plugin"
VERIFIED_DEFAULT_BRANCH = "master"
PATHS = (
    "docs/next_detection_improvements.md",
    "make/sections/analyzer-017.mk",
    "make/sections/core-003.mk",
    "make/sections/vocals-002.mk",
    "scripts/measure_bpm_audio_fixtures.py",
    "scripts/publish_analyzer_offline.py",
    "scripts/run_analyzer_smoke_offline.py",
    "tests/analyzer_maestro.cpp",
)


def git(*args: str, check: bool = True) -> str:
    result = subprocess.run(
        ["git", *args],
        cwd=ROOT,
        check=False,
        capture_output=True,
        text=True,
    )
    if check and result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or result.stdout.strip())
    return result.stdout.rstrip("\n")


def verify_primary() -> tuple[str, str]:
    branch = git("branch", "--show-current")
    if branch not in {"main", "master"}:
        raise RuntimeError(f"refusing to publish from non-primary branch {branch!r}")
    upstream = git("rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{u}")
    remote, separator, upstream_branch = upstream.partition("/")
    if not separator:
        raise RuntimeError(f"could not identify tracking remote and branch from {upstream!r}")
    remote_url = git("remote", "get-url", remote)
    if "://" in remote_url:
        repository_path = urlsplit(remote_url).path.lstrip("/")
    elif ":" in remote_url:
        repository_path = remote_url.split(":", 1)[1].lstrip("/")
    else:
        repository_path = remote_url.rstrip("/").rsplit("/", 1)[-1]
    repository_path = repository_path.removesuffix(".git")
    if repository_path != VERIFIED_REPOSITORY:
        raise RuntimeError(f"unexpected upstream repository identity: {remote_url}")
    default_ref = git("symbolic-ref", f"refs/remotes/{remote}/HEAD", check=False)
    local_default = default_ref.removeprefix(f"refs/remotes/{remote}/") if default_ref else ""
    if local_default and local_default != VERIFIED_DEFAULT_BRANCH:
        raise RuntimeError(f"local remote HEAD {local_default!r} disagrees with GitHub default")
    if branch != VERIFIED_DEFAULT_BRANCH or upstream_branch != VERIFIED_DEFAULT_BRANCH:
        raise RuntimeError(
            f"current branch/tracking branch {branch!r}/{upstream!r} does not match "
            f"verified GitHub default {VERIFIED_DEFAULT_BRANCH!r}"
        )
    print(f"verified upstream: {remote_url} ({remote}/{VERIFIED_DEFAULT_BRANCH})")
    return remote, branch


def status_paths() -> list[tuple[str, str]]:
    entries = git("status", "--porcelain", "--untracked-files=all").splitlines()
    parsed = []
    for entry in entries:
        state = entry[:2]
        path = entry[3:].split(" -> ")[-1]
        parsed.append((state, path))
    return parsed


def print_staged_diff() -> None:
    print("== staged stat ==")
    print(git("diff", "--cached", "--stat") or "(empty)")
    print("== staged diff ==")
    print(git("diff", "--cached", "--") or "(empty)")


def stage() -> None:
    verify_primary()
    existing_staged = set(git("diff", "--cached", "--name-only").splitlines())
    unexpected_staged = sorted(existing_staged - set(PATHS))
    if unexpected_staged:
        raise RuntimeError(f"unrelated staged paths present: {', '.join(unexpected_staged)}")
    unexpected = sorted({path for _, path in status_paths()} - set(PATHS))
    if unexpected:
        raise RuntimeError(f"unrelated worktree paths present: {', '.join(unexpected)}")
    git("add", "--", *PATHS)
    git("diff", "--cached", "--check")
    staged_paths = set(git("diff", "--cached", "--name-only").splitlines())
    if staged_paths != set(PATHS):
        missing = sorted(set(PATHS) - staged_paths)
        extra = sorted(staged_paths - set(PATHS))
        raise RuntimeError(f"staged path mismatch; missing={missing}, extra={extra}")
    print_staged_diff()


def publish() -> None:
    remote, branch = verify_primary()
    state = status_paths()
    unstaged = [path for flags, path in state if flags[1] != " " or flags == "??"]
    if unstaged:
        raise RuntimeError(f"unstaged or untracked work remains: {', '.join(unstaged)}")
    staged_paths = set(git("diff", "--cached", "--name-only").splitlines())
    if staged_paths != set(PATHS):
        missing = sorted(set(PATHS) - staged_paths)
        extra = sorted(staged_paths - set(PATHS))
        raise RuntimeError(f"staged path mismatch; missing={missing}, extra={extra}")
    git("diff", "--cached", "--check")
    git("commit", "-m", "test(analyzer): add offline audio measurement paths")
    git("push")
    if git("status", "--porcelain", "--untracked-files=all"):
        raise RuntimeError("published changes, but the worktree is not clean")
    commit = git("rev-parse", "--short", "HEAD")
    subject = git("log", "-1", "--format=%s")
    print(f"published {commit} to {remote}/{branch}: {subject}")


def main() -> int:
    if len(sys.argv) != 2 or sys.argv[1] not in {"stage", "publish"}:
        print("usage: publish_analyzer_offline.py stage|publish", file=sys.stderr)
        return 2
    try:
        stage() if sys.argv[1] == "stage" else publish()
    except (RuntimeError, subprocess.CalledProcessError) as error:
        print(f"publish_analyzer_offline: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
