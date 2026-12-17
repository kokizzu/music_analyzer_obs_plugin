#!/usr/bin/env python3
"""Tests for the plan/apply build temporary cleanup workflow."""

from __future__ import annotations

import importlib.util
import os
from pathlib import Path
import tempfile
import time
import unittest
from unittest.mock import patch


MODULE_PATH = Path(__file__).parents[1] / "scripts" / "prune_stale_build_temporaries.py"
SPEC = importlib.util.spec_from_file_location("prune_stale_build_temporaries", MODULE_PATH)
assert SPEC and SPEC.loader
PRUNE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PRUNE)


class PruneStaleBuildTemporaryTest(unittest.TestCase):
    def _old_file(self, path: Path, content: bytes = b"partial") -> None:
        path.write_bytes(content)
        old = time.time() - 60 * 24 * 60 * 60
        path.touch()
        os.utime(path, (old, old))

    def test_plan_selects_only_old_process_temps(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            build = Path(temporary) / "build"
            build.mkdir()
            stale = build / "output.123456789.tmp"
            self._old_file(stale)
            recent = build / "recent.123456790.tmp"
            recent.write_bytes(b"new")
            old_unowned = build / "output.tmp"
            self._old_file(old_unowned)
            ordinary = build / "result.txt"
            self._old_file(ordinary)
            (build / "link.123456791.tmp").symlink_to(stale)

            with patch.object(PRUNE, "process_is_running", return_value=False):
                plan = PRUNE.build_plan(build, 30)

            self.assertEqual([item["name"] for item in plan["items"]], [stale.name])

    def test_apply_removes_only_the_reviewed_file(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            build.mkdir()
            stale = build / "output.123456789.tmp"
            self._old_file(stale)
            keep = build / "output.123456790.tmp"
            self._old_file(keep)
            manifest = root / "plan.json"
            with patch.object(PRUNE, "process_is_running", side_effect=lambda pid: pid == 123456790):
                PRUNE.write_plan(PRUNE.build_plan(build, 30), manifest)
                self.assertEqual(PRUNE.apply_plan(manifest, build), 0)
                self.assertEqual(PRUNE.verify_plan(manifest, build), 0)
                refreshed = PRUNE.build_plan(build, 30)
                self.assertEqual(PRUNE.write_plan(refreshed, manifest), 0)

            self.assertFalse(stale.exists())
            self.assertTrue(keep.exists())

    def test_plan_refuses_to_replace_an_unapplied_plan(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            build.mkdir()
            stale = build / "output.123456789.tmp"
            self._old_file(stale)
            manifest = root / "plan.json"
            with patch.object(PRUNE, "process_is_running", return_value=False):
                PRUNE.write_plan(PRUNE.build_plan(build, 30), manifest)
                with self.assertRaisesRegex(RuntimeError, "planned temporary still exists"):
                    PRUNE.write_plan(PRUNE.build_plan(build, 30), manifest)
            self.assertTrue(stale.exists())

    def test_verify_refuses_a_planned_path_that_reappears(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            build.mkdir()
            stale = build / "output.123456789.tmp"
            self._old_file(stale)
            manifest = root / "plan.json"
            with patch.object(PRUNE, "process_is_running", return_value=False):
                PRUNE.write_plan(PRUNE.build_plan(build, 30), manifest)
            with self.assertRaisesRegex(RuntimeError, "still exists"):
                PRUNE.verify_plan(manifest, build)

    def test_apply_checks_entire_plan_before_deleting(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            build.mkdir()
            first = build / "first.123456789.tmp"
            second = build / "second.123456790.tmp"
            self._old_file(first, b"first")
            self._old_file(second, b"second")
            manifest = root / "plan.json"
            with patch.object(PRUNE, "process_is_running", return_value=False):
                PRUNE.write_plan(PRUNE.build_plan(build, 30), manifest)
            second.write_bytes(b"changed")

            with patch.object(PRUNE, "process_is_running", return_value=False):
                with self.assertRaisesRegex(RuntimeError, "changed since review"):
                    PRUNE.apply_plan(manifest, build)
            self.assertTrue(first.exists())
            self.assertTrue(second.exists())

    def test_apply_refuses_a_newly_active_owner(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            build.mkdir()
            stale = build / "output.123456789.tmp"
            self._old_file(stale)
            manifest = root / "plan.json"
            with patch.object(PRUNE, "process_is_running", return_value=False):
                PRUNE.write_plan(PRUNE.build_plan(build, 30), manifest)
            with patch.object(PRUNE, "process_is_running", return_value=True):
                with self.assertRaisesRegex(RuntimeError, "owner is active"):
                    PRUNE.apply_plan(manifest, build)
            self.assertTrue(stale.exists())


if __name__ == "__main__":
    unittest.main()
