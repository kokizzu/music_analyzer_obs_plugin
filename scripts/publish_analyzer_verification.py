#!/usr/bin/env python3
"""Stage and publish only the reviewed offline analyzer verification work."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PATHS = (
    "Makefile",
    "make/sections/analyzer-020.mk",
    "make/sections/tempo-008.mk",
    "make/sections/analyzer-017.mk",
    "tests/test_backbeat_tempo.py",
    "tests/test_measure_analyzer_patterns_makefile.py",
    "scripts/publish_analyzer_verification.py",
)
MESSAGE = "test(analyzer): add offline BPM verification suite"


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
    head = git("rev-parse", "HEAD").strip()
    if head != remote_tip or git("rev-list", "--left-right", "--count", "HEAD...@{upstream}").split() != ["0", "0"]:
        raise RuntimeError("local master and its verified upstream are not synchronized")
    return branch, remote, primary, remote_tip


def porcelain_paths() -> set[str]:
    entries = git("status", "--porcelain", "--untracked-files=all", "-z").split("\0")
    paths: set[str] = set()
    index = 0
    while index < len(entries):
        entry = entries[index]
        index += 1
        if not entry:
            continue
        status, path = entry[:2], entry[3:]
        paths.add(path)
        if "R" in status or "C" in status:
            if index >= len(entries):
                raise RuntimeError("incomplete rename/copy status record")
            paths.add(entries[index])
            index += 1
    return paths


def staged_paths() -> set[str]:
    return set(git("diff", "--cached", "--name-only", "--no-renames", "-z").split("\0")) - {""}


def unstaged_paths() -> set[str]:
    return set(git("diff", "--name-only", "--no-renames", "-z").split("\0")) - {""}


def check_scope(*, allow_staged: bool) -> set[str]:
    primary_identity()
    paths = porcelain_paths()
    unexpected = paths - set(PATHS)
    if unexpected:
        raise RuntimeError("unexpected worktree paths: " + ", ".join(sorted(unexpected)))
    staged = staged_paths()
    if staged and not allow_staged:
        raise RuntimeError("refusing to alter existing staged work")
    if staged - set(PATHS):
        raise RuntimeError("staged paths exceed the exact reviewed scope")
    return paths


def main() -> int:
    if len(sys.argv) != 2 or sys.argv[1] not in {"plan", "stage", "publish"}:
        raise SystemExit("usage: publish_analyzer_verification.py {plan|stage|publish}")
    mode = sys.argv[1]

    if mode == "plan":
        paths = check_scope(allow_staged=False)
        branch, remote, primary, _ = primary_identity()
        print(f"primary={remote}:{primary}; branch={branch}")
        print("reviewed paths:")
        print("\n".join(sorted(paths)) or "(none)")
        print(git("diff", "--stat", "--no-renames", "--", *PATHS).strip() or "(no tracked diff)")
        return 0

    if mode == "stage":
        paths = check_scope(allow_staged=False)
        if paths != set(PATHS):
            raise RuntimeError("worktree paths differ from the complete reviewed selection")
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
        print(git("diff", "--cached", "--no-ext-diff", "--no-renames", "--unified=3", "--", *PATHS))
        return 0

    staged = staged_paths()
    paths = check_scope(allow_staged=True)
    if staged != set(PATHS) or paths != staged or unstaged_paths():
        raise RuntimeError("staged selection or worktree content changed after diff review")
    git("diff", "--cached", "--check")
    branch, remote, primary, old_tip = primary_identity()
    print(git("commit", "-m", MESSAGE).strip())
    head = git("rev-parse", "HEAD").strip()
    if git("rev-parse", "HEAD^").strip() != old_tip:
        raise RuntimeError("published commit does not directly follow the verified primary tip")
    print(git("push", remote, "HEAD:" + primary).strip())

    sys.path.insert(0, str(ROOT / "scripts"))
    from publish_next_detection import identity

    pushed_branch, pushed_remote, pushed_primary, pushed_tip = identity()
    if (pushed_branch, pushed_remote, pushed_primary, pushed_tip) != (branch, remote, primary, head):
        raise RuntimeError("remote primary does not point at the published commit")
    if porcelain_paths():
        raise RuntimeError("worktree is not clean after publishing")
    print(f"published={head}; worktree=clean")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.CalledProcessError, AssertionError) as error:
        print(f"publish_analyzer_verification: {error}", file=sys.stderr)
        raise SystemExit(1)
