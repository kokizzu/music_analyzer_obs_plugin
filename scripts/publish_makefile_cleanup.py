#!/usr/bin/env python3
"""Publish only the reviewed duplicate-recipe cleanup on the verified primary."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATHS = (
    "Makefile",
    "make/sections/chords-011.mk",
    "make/sections/maintenance-003.mk",
    "make/sections/corpora-021.mk",
    "windows.mk",
    "scripts/publish_makefile_cleanup.py",
)
MESSAGE = "fix(make): remove duplicate workflow recipes"


def git(*args: str) -> str:
    result = subprocess.run(
        ["git", *args], cwd=ROOT, text=True, capture_output=True
    )
    if result.returncode:
        detail = (result.stdout + result.stderr).strip()
        raise RuntimeError(f"git {' '.join(args)} failed: {detail or result.returncode}")
    return result.stdout


def primary_identity() -> tuple[str, str, str, str]:
    sys.path.insert(0, str(ROOT / "scripts"))
    from publish_next_detection import identity

    branch, remote, primary, remote_tip = identity()
    if branch != "master" or primary != "refs/heads/master":
        raise RuntimeError(f"expected verified master primary, found {branch} -> {primary}")
    upstream = git("rev-parse", "--abbrev-ref", "@{upstream}").strip()
    if upstream != f"{remote}/master":
        raise RuntimeError(f"unexpected tracked upstream: {upstream}")
    if git("rev-parse", "@{upstream}").strip() != remote_tip:
        raise RuntimeError("local master is not current with the remote primary")
    if git("rev-list", "--left-right", "--count", "HEAD...@{upstream}").split() != ["0", "0"]:
        raise RuntimeError("local master and its upstream are not synchronized")
    return branch, remote, primary, remote_tip


def changed_paths() -> set[str]:
    raw = git("status", "--porcelain", "--untracked-files=all", "-z")
    return {entry[3:] for entry in raw.split("\0") if entry}


def staged_paths() -> set[str]:
    raw = git("diff", "--cached", "--name-only", "--no-renames", "-z")
    return {path for path in raw.split("\0") if path}


def unstaged_paths() -> set[str]:
    raw = git("diff", "--name-only", "--no-renames", "-z")
    return {path for path in raw.split("\0") if path}


def check_scope() -> tuple[tuple[str, str, str, str], set[str], set[str]]:
    identity = primary_identity()
    unexpected = changed_paths() - set(PATHS)
    if unexpected:
        raise RuntimeError("unexpected worktree paths: " + ", ".join(sorted(unexpected)))
    staged = staged_paths()
    if staged and staged != set(PATHS):
        raise RuntimeError("refusing staged paths outside the exact reviewed scope")
    unstaged = unstaged_paths()
    unexpected_unstaged = unstaged - set(PATHS)
    if unexpected_unstaged:
        raise RuntimeError(
            "unexpected unstaged paths: " + ", ".join(sorted(unexpected_unstaged))
        )
    return identity, staged, unstaged


def main() -> int:
    if len(sys.argv) != 2 or sys.argv[1] not in {"plan", "publish"}:
        raise SystemExit("usage: publish_makefile_cleanup.py {plan|publish}")
    mode = sys.argv[1]
    (branch, remote, primary, _), staged, unstaged = check_scope()
    if mode == "plan":
        stage_state = "exact-reviewed-set" if staged else "none"
        pending = ",".join(sorted(unstaged)) or "none"
        print(
            f"primary={remote}:{primary}; branch={branch}; "
            f"staged={stage_state}; unstaged={pending}"
        )
        for path in PATHS:
            print(path)
        return 0

    git("add", "--", *PATHS)
    staged = staged_paths()
    if staged != set(PATHS):
        raise RuntimeError(
            "staged paths differ from reviewed scope; expected="
            + repr(sorted(PATHS))
            + "; actual="
            + repr(sorted(staged))
        )
    git("diff", "--cached", "--check")
    print(git("diff", "--cached", "--name-status", "--no-renames").strip())
    print(git("diff", "--cached", "--stat", "--no-renames").strip())
    print(git("commit", "-m", MESSAGE).strip())
    git("push", remote, "HEAD:" + primary)

    _, _, _, pushed_tip = primary_identity()
    head = git("rev-parse", "HEAD").strip()
    if pushed_tip != head:
        raise RuntimeError("remote primary does not point at the published commit")
    if changed_paths():
        raise RuntimeError("worktree is not clean after publishing")
    print(f"published={head}; worktree=clean")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        print(f"publish_makefile_cleanup: {error}", file=sys.stderr)
        raise SystemExit(1)
