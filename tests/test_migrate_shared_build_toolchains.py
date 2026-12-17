#!/usr/bin/env python3
"""Tests for the reviewed shared-toolchain move and rollback workflow."""

from __future__ import annotations

import importlib.util
from pathlib import Path
import tempfile
import unittest


MODULE_PATH = Path(__file__).parents[1] / "scripts" / "migrate_shared_build_toolchains.py"
SPEC = importlib.util.spec_from_file_location("migrate_shared_build_toolchains", MODULE_PATH)
assert SPEC and SPEC.loader
MIGRATE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MIGRATE)


class MigrateSharedBuildToolchainsTest(unittest.TestCase):
    def _fixture(self, root: Path) -> tuple[Path, Path, Path]:
        repo = root / "repo"
        shared = root / "shared"
        manifest = root / "plan.json"
        for name, source_relative, _destination_relative, kind in MIGRATE.ASSETS:
            source = repo / source_relative
            if kind == "file":
                source.parent.mkdir(parents=True, exist_ok=True)
                source.write_bytes(f"asset:{name}".encode())
                continue
            source.mkdir(parents=True)
            for relative in MIGRATE.SENTINELS.get(name, ()):
                target = source / relative
                if name.endswith("wine-test-prefix") and relative == "dosdevices/c:":
                    (source / "drive_c").mkdir()
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.symlink_to("../drive_c")
                else:
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_text(f"sentinel:{name}:{relative}", encoding="utf-8")
        return repo, shared, manifest

    def test_plan_apply_verify_and_rollback_preserve_assets(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, shared, manifest = self._fixture(Path(temporary))
            plan = MIGRATE.build_plan(repo, shared)
            self.assertEqual(len(plan["items"]), len(MIGRATE.ASSETS))
            MIGRATE.write_plan(plan, manifest)
            self.assertEqual(MIGRATE.apply_plan(manifest, repo, shared), 0)

            for item in plan["items"]:
                source = Path(item["source"])
                destination = Path(item["destination"])
                self.assertTrue(source.is_symlink())
                self.assertEqual(source.resolve(), destination)
            self.assertEqual(MIGRATE.rollback_plan(manifest, repo, shared), 0)
            for _name, source_relative, _destination_relative, _kind in MIGRATE.ASSETS:
                source = repo / source_relative
                self.assertFalse(source.is_symlink())
                self.assertTrue(source.exists())
            self.assertEqual(
                (repo / "build/android-sdk/platform-tools/adb").read_text(encoding="utf-8"),
                "sentinel:android-sdk:platform-tools/adb",
            )

    def test_plan_refuses_destination_collision_without_moving_sources(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, shared, _manifest = self._fixture(Path(temporary))
            collision = shared / "android-sdk"
            collision.mkdir(parents=True)
            with self.assertRaisesRegex(RuntimeError, "shared toolchain root already exists"):
                MIGRATE.build_plan(repo, shared)
            self.assertTrue((repo / "build/android-sdk").is_dir())

    def test_plan_refuses_relative_symlink_that_escapes_asset(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, shared, _manifest = self._fixture(Path(temporary))
            prefix = repo / "build/windows-x64/wine-test-prefix"
            (prefix / "escape").symlink_to("../../outside")
            with self.assertRaisesRegex(RuntimeError, "relative symlink escapes"):
                MIGRATE.build_plan(repo, shared)
            self.assertTrue((repo / "build/android-sdk").is_dir())

    def test_apply_preflights_all_assets_before_any_move(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, shared, manifest = self._fixture(Path(temporary))
            MIGRATE.write_plan(MIGRATE.build_plan(repo, shared), manifest)
            changed = repo / "build/windows-x64/wine-test-prefix/user.reg"
            changed.write_text("changed-after-plan", encoding="utf-8")
            with self.assertRaisesRegex(RuntimeError, "identity changed since review"):
                MIGRATE.apply_plan(manifest, repo, shared)
            for _name, source_relative, _destination_relative, _kind in MIGRATE.ASSETS:
                source = repo / source_relative
                self.assertFalse(source.is_symlink())
                self.assertTrue(source.exists())

    def test_rollback_refuses_an_unexpected_build_link(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, shared, manifest = self._fixture(Path(temporary))
            MIGRATE.write_plan(MIGRATE.build_plan(repo, shared), manifest)
            MIGRATE.apply_plan(manifest, repo, shared)
            source = repo / "build/android-sdk"
            source.unlink()
            source.mkdir()
            with self.assertRaisesRegex(RuntimeError, "expected build link"):
                MIGRATE.rollback_plan(manifest, repo, shared)
            self.assertTrue(source.is_dir())
            self.assertTrue((shared / "android-sdk").is_dir())


if __name__ == "__main__":
    unittest.main()
