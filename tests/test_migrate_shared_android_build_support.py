#!/usr/bin/env python3
"""Tests for the reviewed cross-filesystem Android/Gradle storage workflow."""

from __future__ import annotations

import importlib.util
from pathlib import Path
import tempfile
import unittest


MODULE_PATH = Path(__file__).parents[1] / "scripts" / "migrate_shared_android_build_support.py"
SPEC = importlib.util.spec_from_file_location("migrate_shared_android_build_support", MODULE_PATH)
assert SPEC and SPEC.loader
MIGRATE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MIGRATE)


class MigrateSharedAndroidBuildSupportTest(unittest.TestCase):
    def _fixture(self, root: Path) -> tuple[Path, Path, Path, Path]:
        repo = root / "repo"
        home = root / "home"
        shared = root / "shared" / "toolchains"
        manifest = root / "plan.json"
        (repo / "build/gradle/gradle-8.10.2/bin").mkdir(parents=True)
        (repo / "build/gradle/gradle-8.10.2/bin/gradle").write_text("gradle-bin", encoding="utf-8")
        (repo / "build/android-downloads").mkdir(parents=True)
        (repo / "build/android-downloads/gradle-8.10.2-bin.zip").write_bytes(b"gradle-archive")
        (repo / "build/android-downloads/commandlinetools-linux-11076708.zip").write_bytes(b"sdk-archive")
        (home / ".gradle/caches/modules-2").mkdir(parents=True)
        (home / ".gradle/caches/modules-2/cache.bin").write_bytes(b"gradle-cache")
        shared.mkdir(parents=True)
        return repo, home, shared, manifest

    def test_plan_apply_verify_cleanup_preserves_linked_data(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, home, shared, manifest = self._fixture(Path(temporary))
            MIGRATE.write_plan(MIGRATE.build_plan(repo, shared, home), manifest)
            self.assertEqual(MIGRATE.apply_plan(manifest, repo, shared, home), 0)
            self.assertEqual(MIGRATE.verify_plan(manifest, repo, shared, home), 0)
            _, items = MIGRATE.read_plan(manifest, repo, shared, home)
            for item in items:
                source = Path(str(item["source"]))
                destination = Path(str(item["destination"]))
                self.assertTrue(source.is_symlink())
                self.assertEqual(source.resolve(), destination)
                self.assertTrue(Path(str(item["backup"])).is_dir())
            MIGRATE.plan_cleanup(manifest, repo, shared, home)
            self.assertEqual(MIGRATE.cleanup_plan(manifest, repo, shared, home), 0)
            self.assertEqual(MIGRATE.verify_plan(manifest, repo, shared, home), 0)
            self.assertTrue((repo / "build/gradle/gradle-8.10.2/bin/gradle").is_file())
            self.assertTrue((home / ".gradle/caches/modules-2/cache.bin").is_file())

    def test_rollback_restores_original_paths_and_keeps_shared_copies(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, home, shared, manifest = self._fixture(Path(temporary))
            MIGRATE.write_plan(MIGRATE.build_plan(repo, shared, home), manifest)
            MIGRATE.apply_plan(manifest, repo, shared, home)
            self.assertEqual(MIGRATE.rollback_plan(manifest, repo, shared, home), 0)
            self.assertTrue((repo / "build/gradle/gradle-8.10.2/bin/gradle").is_file())
            self.assertTrue((repo / "build/android-downloads/gradle-8.10.2-bin.zip").is_file())
            self.assertTrue((home / ".gradle/caches/modules-2/cache.bin").is_file())
            self.assertTrue((shared / "gradle/gradle-8.10.2/bin/gradle").is_file())

    def test_apply_refuses_changed_source_before_copying(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, home, shared, manifest = self._fixture(Path(temporary))
            MIGRATE.write_plan(MIGRATE.build_plan(repo, shared, home), manifest)
            (home / ".gradle/caches/modules-2/cache.bin").write_bytes(b"changed after plan")
            with self.assertRaisesRegex(RuntimeError, "content changed since review"):
                MIGRATE.apply_plan(manifest, repo, shared, home)
            self.assertTrue((repo / "build/gradle/gradle-8.10.2/bin/gradle").is_file())
            self.assertFalse((shared / "gradle").exists())

    def test_apply_reuses_a_verified_destination_after_an_interrupted_copy(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, home, shared, manifest = self._fixture(Path(temporary))
            MIGRATE.write_plan(MIGRATE.build_plan(repo, shared, home), manifest)
            MIGRATE.copy_asset(repo / "build/gradle", shared / "gradle")
            self.assertEqual(MIGRATE.apply_plan(manifest, repo, shared, home), 0)
            self.assertTrue((repo / "build/gradle/gradle-8.10.2/bin/gradle").is_file())
            self.assertTrue((repo / "build/android-downloads").is_symlink())

    def test_plan_refuses_a_shared_destination_collision(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            repo, home, shared, _manifest = self._fixture(Path(temporary))
            (shared / "gradle").mkdir()
            with self.assertRaisesRegex(RuntimeError, "shared destination already exists"):
                MIGRATE.build_plan(repo, shared, home)
            self.assertTrue((repo / "build/gradle/gradle-8.10.2/bin/gradle").is_file())


if __name__ == "__main__":
    unittest.main()
