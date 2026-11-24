#!/usr/bin/env python3
"""Review, stage, and publish the canceled duration experiment evidence."""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PATHS = (
    "docs/temporal_duration_experiment_results.md",
    "docs/temporal_piano_routing.md",
    "make/temporal_piano_routing.mk",
    "scripts/checkpoint_temporal_piano_routing.py",
    "scripts/report_temporal_duration_experiment.py",
    "scripts/review_temporal_piano_routing.py",
    "scripts/temporal_duration_checkpoint.py",
    "scripts/temporal_duration_experiment.py",
    "tests/test_temporal_duration_experiment.py",
)
EXPECTED_PRIMARY = "master"
COMMIT_SUBJECT = "Record canceled temporal duration experiments"
REVIEW_GROUPS = {
    "review-logic": (
        "scripts/temporal_duration_experiment.py",
        "tests/test_temporal_duration_experiment.py",
    ),
    "review-support": (
        "docs/temporal_duration_experiment_results.md",
        "docs/temporal_piano_routing.md",
        "make/temporal_piano_routing.mk",
        "scripts/checkpoint_temporal_piano_routing.py",
        "scripts/report_temporal_duration_experiment.py",
        "scripts/review_temporal_piano_routing.py",
        "scripts/temporal_duration_checkpoint.py",
    ),
}


def run(args: list[str], *, capture: bool = True) -> str:
    result = subprocess.run(
        args,
        cwd=ROOT,
        text=True,
        stdout=subprocess.PIPE if capture else None,
        stderr=subprocess.STDOUT if capture else None,
        check=False,
    )
    output = result.stdout or ""
    if result.returncode:
        raise RuntimeError(f"{args!r} failed ({result.returncode}):\n{output}")
    return output.strip()


def verify_identity() -> dict[str, str]:
    branch = run(["git", "branch", "--show-current"])
    upstream = run(["git", "rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{u}"])
    remote_url = run(["git", "remote", "get-url", "origin"])
    github = json.loads(run(["gh", "repo", "view", "--json", "nameWithOwner,defaultBranchRef,url"]))
    default_branch = github["defaultBranchRef"]["name"]
    remote_slug = re.search(r"[:/]([^/:]+/[^/]+?)(?:\.git)?$", remote_url)
    if not remote_slug:
        raise RuntimeError(f"Could not identify GitHub repository from origin URL: {remote_url}")
    if remote_slug.group(1).casefold() != github["nameWithOwner"].casefold():
        raise RuntimeError(
            f"origin identifies {remote_slug.group(1)}, but GitHub identifies {github['nameWithOwner']}"
        )
    if default_branch != EXPECTED_PRIMARY or branch != default_branch:
        raise RuntimeError(f"Expected verified primary {default_branch!r}; current branch is {branch!r}")
    if upstream != f"origin/{default_branch}":
        raise RuntimeError(f"Expected tracked upstream origin/{default_branch}; found {upstream}")
    remote_ref = json.loads(run([
        "gh", "api", f"repos/{github['nameWithOwner']}/git/ref/heads/{default_branch}"
    ]))
    remote_tip = remote_ref["object"]["sha"]
    head = run(["git", "rev-parse", "HEAD"])
    if remote_tip != head:
        raise RuntimeError(f"Primary diverged: origin/{default_branch}={remote_tip}, HEAD={head}")
    return {
        "repository": github["nameWithOwner"],
        "remote_url": remote_url,
        "branch": branch,
        "upstream": upstream,
        "head": head,
        "remote_tip": remote_tip,
    }


def status_lines() -> list[str]:
    return run(["git", "status", "--porcelain=v1", "--untracked-files=all"]).splitlines()


def changed_path(line: str) -> str:
    return line[3:].strip().strip('"')


def staged_paths() -> set[str]:
    return set(run(["git", "diff", "--cached", "--name-only"]).splitlines())


def verify_scope(*, require_staged: bool) -> set[str]:
    status = status_lines()
    staged = staged_paths()
    unexpected_staged = staged - set(PATHS)
    if unexpected_staged:
        raise RuntimeError(f"Unexpected staged paths: {sorted(unexpected_staged)}")
    if require_staged:
        unstaged_selected = [
            line for line in status
            if changed_path(line) in PATHS and line[1] != " "
        ]
        if unstaged_selected:
            raise RuntimeError(f"Selected files have unstaged changes: {unstaged_selected}")
        if not staged:
            raise RuntimeError("No selected changes are staged")
    return staged


def test() -> None:
    run(["make", "test-temporal-duration-experiment"], capture=False)
    run(["make", "test-routing-duration-score"], capture=False)


def inspect() -> None:
    identity = verify_identity()
    status = status_lines()
    verify_scope(require_staged=False)
    selected_status = [line for line in status if changed_path(line) in PATHS]
    unrelated_count = sum(changed_path(line) not in PATHS for line in status)
    print(json.dumps({
        "identity": identity,
        "selected_status": selected_status,
        "unrelated_worktree_entry_count": unrelated_count,
        "selected_paths": list(PATHS),
    }, indent=2))


def inspect_routing_doc() -> None:
    print((ROOT / "docs/temporal_piano_routing.md").read_text(), end="")


def inspect_routing_checkpoint_source() -> None:
    print((ROOT / "scripts/checkpoint_temporal_piano_routing.py").read_text(), end="")


def stage() -> None:
    verify_identity()
    outside_index = staged_paths() - set(PATHS)
    if outside_index:
        raise RuntimeError(f"Unrelated staged work exists: {sorted(outside_index)}")
    test()
    run(["git", "diff", "--check", "--", *PATHS])
    status = status_lines()
    selected_changes = [changed_path(line) for line in status if changed_path(line) in PATHS]
    if not selected_changes:
        raise RuntimeError("No selected checkpoint changes found")
    run(["git", "add", "--", *PATHS])
    staged = staged_paths()
    if staged != set(selected_changes):
        raise RuntimeError(f"Staged path set differs from reviewed selected changes: {sorted(staged)}")
    run(["git", "diff", "--cached", "--check"])
    print(json.dumps({"staged": sorted(staged), "tests": "passed"}, indent=2))


def review(group: str | None = None) -> None:
    verify_identity()
    staged = verify_scope(require_staged=True)
    selected = sorted(staged if group is None else set(REVIEW_GROUPS[group]) & staged)
    if not selected:
        raise RuntimeError(f"No staged files in review group {group!r}")
    print(run(["git", "diff", "--cached", "--stat", "--", *selected]))
    print(run(["git", "diff", "--cached", "--", *selected]))
    print(f"\nReviewed staged paths: {', '.join(selected)}")
    run(["git", "diff", "--cached", "--check"])


def publish() -> None:
    identity = verify_identity()
    staged = verify_scope(require_staged=True)
    test()
    run(["git", "diff", "--cached", "--check"])
    run(["git", "commit", "-m", COMMIT_SUBJECT], capture=False)
    commit = run(["git", "rev-parse", "HEAD"])
    if run(["git", "log", "-1", "--pretty=%s"]) != COMMIT_SUBJECT:
        raise RuntimeError("Unexpected commit subject after commit")
    run(["git", "push"], capture=False)
    upstream_head = run(["git", "rev-parse", "@{u}"])
    if upstream_head != commit:
        raise RuntimeError(f"Push did not update tracked upstream: {upstream_head} != {commit}")
    remaining = [line for line in status_lines() if changed_path(line) not in PATHS]
    print(json.dumps({
        "repository": identity["repository"],
        "branch": identity["branch"],
        "commit": commit,
        "subject": COMMIT_SUBJECT,
        "published_paths": sorted(staged),
        "unrelated_worktree_entry_count": len(remaining),
        "unrelated_worktree_entry_sample": remaining[:12],
    }, indent=2))


MODES = {
    "inspect": inspect,
    "inspect-routing-doc": inspect_routing_doc,
    "inspect-routing-checkpoint-source": inspect_routing_checkpoint_source,
    "stage": stage,
    "review": review,
    **REVIEW_GROUPS,
    "publish": publish,
}


def main() -> int:
    if len(sys.argv) != 2 or sys.argv[1] not in MODES:
        print(f"usage: {Path(sys.argv[0]).name} {'|'.join(MODES)}", file=sys.stderr)
        return 2
    try:
        mode = sys.argv[1]
        if mode in REVIEW_GROUPS:
            review(mode)
        else:
            MODES[mode]()
    except (RuntimeError, KeyError, IndexError) as exc:
        print(str(exc), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
