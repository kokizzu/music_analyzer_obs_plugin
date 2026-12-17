#!/usr/bin/env python3
"""Regression checks for external sample-build directory migration."""

from __future__ import annotations

import importlib.util
from pathlib import Path
import tempfile
import unittest


MODULE_PATH = Path(__file__).parents[1] / "scripts" / "migrate_sample_build_directories.py"
SPEC = importlib.util.spec_from_file_location("migrate_sample_build_directories", MODULE_PATH)
assert SPEC and SPEC.loader
MIGRATE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MIGRATE)


class SampleBuildMigrationTest(unittest.TestCase):
    def _roots(self, root: Path) -> tuple[Path, Path]:
        build = root / "build"
        store = root / "external" / "InstrumentSamples"
        build.mkdir()
        store.mkdir(parents=True)
        return build, store

    def test_migrates_sample_directories_but_not_tooling(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            store = root / "external" / "InstrumentSamples"
            build.mkdir()
            store.mkdir(parents=True)
            source = build / "guitar_samples"
            source.mkdir()
            (source / "clip.wav").write_bytes(b"sample audio")
            android = build / "android-sdk"
            android.mkdir()
            (android / "tool").write_bytes(b"tooling")

            self.assertEqual(MIGRATE.migrate(build, store), 0)
            self.assertTrue(source.is_symlink())
            self.assertEqual((source / "clip.wav").read_bytes(), b"sample audio")
            self.assertTrue((store / "build-cache" / "guitar_samples").is_dir())
            self.assertTrue(android.is_dir())
            self.assertFalse(android.is_symlink())

    def test_plan_deduplicates_identical_external_fixture_and_keeps_build_link(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self._roots(root)
            source = build / "fixture_samples"
            source.mkdir()
            (source / "clip.wav").write_bytes(b"sample audio")
            destination = store / "build-cache" / source.name
            destination.mkdir(parents=True)
            (destination / "clip.wav").write_bytes(b"sample audio")
            plan_path = root / "sample-plan.json"

            plan = MIGRATE.build_plan(build, store)
            self.assertEqual(plan["items"][0]["action"], "deduplicate")
            MIGRATE.write_plan(plan, plan_path)
            self.assertEqual(MIGRATE.apply_plan(plan_path, build, store), 0)

            self.assertTrue(source.is_symlink())
            self.assertEqual(MIGRATE.resolve_link(source), destination)
            self.assertEqual((source / "clip.wav").read_bytes(), b"sample audio")

    def test_plan_moves_missing_external_fixture_and_keeps_build_link(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self._roots(root)
            source = build / "fixture_samples"
            source.mkdir()
            (source / "clip.wav").write_bytes(b"sample audio")
            plan_path = root / "sample-plan.json"

            plan = MIGRATE.build_plan(build, store)
            self.assertEqual(plan["items"][0]["action"], "move")
            MIGRATE.write_plan(plan, plan_path)
            self.assertEqual(MIGRATE.apply_plan(plan_path, build, store), 0)

            destination = store / "build-cache" / source.name
            self.assertTrue(source.is_symlink())
            self.assertEqual(MIGRATE.resolve_link(source), destination)
            self.assertEqual((destination / "clip.wav").read_bytes(), b"sample audio")

    def test_plan_refuses_conflicting_destination_before_any_migration(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self._roots(root)
            movable = build / "a_samples"
            movable.mkdir()
            (movable / "clip.wav").write_bytes(b"move me")
            conflicting = build / "b_samples"
            conflicting.mkdir()
            (conflicting / "clip.wav").write_bytes(b"local")
            destination = store / "build-cache" / conflicting.name
            destination.mkdir(parents=True)
            (destination / "clip.wav").write_bytes(b"different")

            with self.assertRaisesRegex(RuntimeError, "source and external destination differ"):
                MIGRATE.build_plan(build, store)
            self.assertTrue(movable.is_dir())
            self.assertFalse((store / "build-cache" / movable.name).exists())

    def test_apply_refuses_source_changed_since_plan(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self._roots(root)
            source = build / "fixture_samples"
            source.mkdir()
            sample = source / "clip.wav"
            sample.write_bytes(b"before")
            plan_path = root / "sample-plan.json"
            MIGRATE.write_plan(MIGRATE.build_plan(build, store), plan_path)
            sample.write_bytes(b"after")

            with self.assertRaisesRegex(RuntimeError, "planned source changed"):
                MIGRATE.apply_plan(plan_path, build, store)
            self.assertTrue(source.is_dir())
            self.assertFalse((store / "build-cache" / source.name).exists())

    def test_plan_refuses_symlinks_inside_fixture_tree(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self._roots(root)
            source = build / "fixture_samples"
            source.mkdir()
            (source / "target.wav").write_bytes(b"audio")
            (source / "alias.wav").symlink_to(source / "target.wav")

            with self.assertRaisesRegex(RuntimeError, "containing a symlink"):
                MIGRATE.build_plan(build, store)

    def test_plan_refuses_external_build_cache_symlink(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self._roots(root)
            source = build / "fixture_samples"
            source.mkdir()
            (source / "clip.wav").write_bytes(b"audio")
            cache_link = store / "build-cache"
            cache_link.symlink_to(root / "outside", target_is_directory=True)

            with self.assertRaisesRegex(RuntimeError, "build-cache must be a real directory"):
                MIGRATE.build_plan(build, store)
            self.assertTrue(source.is_dir())

    def test_refuses_to_overwrite_existing_external_destination(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            store = root / "external" / "InstrumentSamples"
            build.mkdir()
            store.mkdir(parents=True)
            source = build / "real_sample_sources"
            source.mkdir()
            (source / "audio.wav").write_bytes(b"source")
            destination = store / "build-cache" / source.name
            destination.mkdir(parents=True)

            with self.assertRaisesRegex(RuntimeError, "refusing to overwrite"):
                MIGRATE.migrate(build, store)
            self.assertTrue(source.is_dir())
            self.assertFalse(source.is_symlink())


if __name__ == "__main__":
    unittest.main()
