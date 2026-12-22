#!/usr/bin/env python3
"""Regression checks for raw mono-float replay cache migration."""

from __future__ import annotations

import importlib.util
import json
from pathlib import Path
import tempfile
import unittest


MODULE_PATH = Path(__file__).parents[1] / "scripts" / "migrate_raw_mono_f32_build_cache.py"
SPEC = importlib.util.spec_from_file_location("migrate_raw_mono_f32_build_cache", MODULE_PATH)
assert SPEC and SPEC.loader
MIGRATE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MIGRATE)


class RawMonoF32MigrationTest(unittest.TestCase):
    def roots(self, root: Path) -> tuple[Path, Path]:
        build = root / "build"
        store = root / "InstrumentSamples"
        build.mkdir()
        store.mkdir()
        return build, store

    def make_plan(self, build: Path, store: Path, root: Path) -> tuple[dict[str, object], Path, Path]:
        manifest_path = root / "manifest.json"
        cleanup_path = root / "cleanup.json"
        manifest = MIGRATE.build_plan(build, store)
        MIGRATE.write_new_json(manifest_path, manifest)
        return manifest, manifest_path, cleanup_path

    def test_plan_maps_only_regular_f32_and_skips_symlink_directories(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self.roots(root)
            source = build / "analysis" / "one.f32"
            source.parent.mkdir()
            source.write_bytes(b"mono-float")
            (build / "ignored.wav").write_bytes(b"other format")
            external = root / "external"
            external.mkdir()
            (external / "outside.f32").write_bytes(b"outside")
            (build / "external-link").symlink_to(external, target_is_directory=True)
            (build / "file-link.f32").symlink_to(source)

            manifest = MIGRATE.build_plan(build, store)

            self.assertEqual([item["relative"] for item in manifest["items"]], ["analysis/one.f32"])
            self.assertEqual(
                MIGRATE.destination_path(manifest, manifest["items"][0]),
                store / "build-cache/music_analyzer_raw_mono_f32/analysis/one.f32",
            )

    def test_apply_verify_rollback_restores_original_path_and_bytes(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self.roots(root)
            source = build / "routing" / "heldout.f32"
            source.parent.mkdir()
            source.write_bytes(b"saved mono replay audio")
            _, manifest_path, cleanup_path = self.make_plan(build, store, root)

            self.assertEqual(MIGRATE.apply_manifest(manifest_path, build, store), 0)
            self.assertEqual(MIGRATE.verify_manifest(manifest_path, build, store), 0)
            self.assertTrue(source.is_symlink())
            self.assertEqual(source.read_bytes(), b"saved mono replay audio")
            self.assertTrue(MIGRATE.backup_path(MIGRATE.load_manifest(manifest_path, build, store), {"relative": "routing/heldout.f32"}).is_file())
            MIGRATE.destination_path(MIGRATE.load_manifest(manifest_path, build, store), {"relative": "routing/heldout.f32"}).unlink()

            self.assertEqual(MIGRATE.rollback_manifest(manifest_path, build, store), 0)
            self.assertFalse(source.is_symlink())
            self.assertEqual(source.read_bytes(), b"saved mono replay audio")
            self.assertFalse(cleanup_path.exists())

    def test_cleanup_uses_reviewed_exact_backup_paths_and_keeps_links(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self.roots(root)
            source = build / "one.f32"
            source.write_bytes(b"mono data")
            _, manifest_path, cleanup_path = self.make_plan(build, store, root)
            MIGRATE.apply_manifest(manifest_path, build, store)
            manifest = MIGRATE.load_manifest(manifest_path, build, store)
            backup = MIGRATE.backup_path(manifest, manifest["items"][0])

            self.assertEqual(MIGRATE.plan_cleanup(manifest_path, cleanup_path, build, store), 0)
            cleanup = json.loads(cleanup_path.read_text())
            self.assertEqual(cleanup["items"][0]["backup_path"], str(backup))
            self.assertEqual(MIGRATE.cleanup_backups(manifest_path, cleanup_path, build, store), 0)

            self.assertFalse(backup.exists())
            self.assertTrue(source.is_symlink())
            self.assertEqual(source.read_bytes(), b"mono data")
            self.assertEqual(MIGRATE.verify_manifest(manifest_path, build, store, cleanup_path), 0)
            directory_plan = root / "empty-directory-plan.json"
            self.assertEqual(MIGRATE.plan_empty_backup_directories(manifest_path, cleanup_path, directory_plan, build, store), 0)
            self.assertEqual(MIGRATE.prune_empty_backup_directories(manifest_path, cleanup_path, directory_plan, build, store), 0)
            self.assertFalse((build / MIGRATE.BACKUP_DIRECTORY_NAME).exists())

    def test_empty_directory_cleanup_preserves_unreviewed_file(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self.roots(root)
            source = build / "nested" / "one.f32"
            source.parent.mkdir()
            source.write_bytes(b"mono data")
            _, manifest_path, cleanup_path = self.make_plan(build, store, root)
            MIGRATE.apply_manifest(manifest_path, build, store)
            MIGRATE.plan_cleanup(manifest_path, cleanup_path, build, store)
            MIGRATE.cleanup_backups(manifest_path, cleanup_path, build, store)
            backup_root = build / MIGRATE.BACKUP_DIRECTORY_NAME
            unreviewed = backup_root / "keep.txt"
            unreviewed.write_text("keep", encoding="utf-8")
            directory_plan = root / "empty-directory-plan.json"

            MIGRATE.plan_empty_backup_directories(manifest_path, cleanup_path, directory_plan, build, store)
            MIGRATE.prune_empty_backup_directories(manifest_path, cleanup_path, directory_plan, build, store)

            self.assertEqual(unreviewed.read_text(encoding="utf-8"), "keep")
            self.assertFalse((backup_root / "nested").exists())

    def test_plan_refuses_existing_destination_cache(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self.roots(root)
            (build / "one.f32").write_bytes(b"source")
            destination_root = store / "build-cache/music_analyzer_raw_mono_f32"
            destination_root.mkdir(parents=True)

            with self.assertRaisesRegex(RuntimeError, "refusing to reuse"):
                MIGRATE.build_plan(build, store)

    def test_apply_refuses_source_changed_after_plan(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self.roots(root)
            source = build / "one.f32"
            source.write_bytes(b"before")
            _, manifest_path, _ = self.make_plan(build, store, root)
            source.write_bytes(b"changed")

            with self.assertRaisesRegex(RuntimeError, "source changed since plan"):
                MIGRATE.apply_manifest(manifest_path, build, store)
            self.assertEqual(source.read_bytes(), b"changed")

    def test_rollback_can_recreate_local_copy_after_backup_cleanup(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build, store = self.roots(root)
            source = build / "one.f32"
            source.write_bytes(b"mono data")
            _, manifest_path, cleanup_path = self.make_plan(build, store, root)
            MIGRATE.apply_manifest(manifest_path, build, store)
            MIGRATE.plan_cleanup(manifest_path, cleanup_path, build, store)
            MIGRATE.cleanup_backups(manifest_path, cleanup_path, build, store)

            MIGRATE.rollback_manifest(manifest_path, build, store)

            self.assertFalse(source.is_symlink())
            self.assertEqual(source.read_bytes(), b"mono data")


if __name__ == "__main__":
    unittest.main()
