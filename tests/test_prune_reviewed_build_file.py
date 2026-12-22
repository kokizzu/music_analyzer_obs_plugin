#!/usr/bin/env python3
"""Tests for exact reviewed build-file cleanup."""

from __future__ import annotations

import importlib.util
from pathlib import Path
import tempfile
import unittest


MODULE_PATH = Path(__file__).parents[1] / "scripts" / "prune_reviewed_build_file.py"
SPEC = importlib.util.spec_from_file_location("prune_reviewed_build_file", MODULE_PATH)
assert SPEC and SPEC.loader
PRUNE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PRUNE)


class PruneReviewedBuildFileTest(unittest.TestCase):
    def test_plan_apply_and_verify_remove_only_the_reviewed_path(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            nested = build / "reports"
            nested.mkdir(parents=True)
            selected = nested / "old-trace.tsv"
            selected.write_bytes(b"stale trace")
            keep = nested / "current-report.tsv"
            keep.write_bytes(b"active report")
            manifest = root / "plan.json"

            plan = PRUNE.build_plan(build, "reports/old-trace.tsv")
            self.assertEqual(plan["items"][0]["size"], len(b"stale trace"))
            self.assertEqual(PRUNE.write_plan(plan, manifest), 0)
            self.assertEqual(PRUNE.apply_plan(manifest, build), 0)
            self.assertEqual(PRUNE.verify_plan(manifest, build), 0)

            self.assertFalse(selected.exists())
            self.assertTrue(keep.exists())

    def test_apply_refuses_a_file_changed_after_review(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            build.mkdir()
            selected = build / "old-trace.tsv"
            selected.write_bytes(b"reviewed")
            manifest = root / "plan.json"
            PRUNE.write_plan(PRUNE.build_plan(build, selected.name), manifest)
            selected.write_bytes(b"changed")

            with self.assertRaisesRegex(RuntimeError, "changed since review"):
                PRUNE.apply_plan(manifest, build)
            self.assertTrue(selected.exists())

    def test_plan_refuses_paths_outside_build_and_symlinks(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            build.mkdir()
            outside = root / "outside.tsv"
            outside.write_bytes(b"keep")
            (build / "linked.tsv").symlink_to(outside)

            with self.assertRaisesRegex(RuntimeError, "relative and stay under build"):
                PRUNE.build_plan(build, "../outside.tsv")
            with self.assertRaisesRegex(RuntimeError, "symlink"):
                PRUNE.build_plan(build, "linked.tsv")
            self.assertTrue(outside.exists())


if __name__ == "__main__":
    unittest.main()
