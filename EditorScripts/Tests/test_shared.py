# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Tests for helpers shared by Unreal Editor scripts."""

import importlib.util
from pathlib import Path
import sys
import unittest
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "Shared.py"


class SharedTests(unittest.TestCase):
	def setUp(self):
		self.fake_unreal = mock.MagicMock()
		with mock.patch.dict(sys.modules, {"unreal": self.fake_unreal}):
			spec = importlib.util.spec_from_file_location("shared_helpers", SCRIPT_PATH)
			self.shared = importlib.util.module_from_spec(spec)
			spec.loader.exec_module(self.shared)

	def test_load_returns_asset(self):
		asset = object()
		self.fake_unreal.EditorAssetLibrary.load_asset.return_value = asset
		self.assertIs(self.shared.load("/Game/Asset", self.fail), asset)

	def test_load_fails_when_asset_is_missing(self):
		self.fake_unreal.EditorAssetLibrary.load_asset.return_value = None
		with self.assertRaisesRegex(RuntimeError, "Can't load /Game/Missing"):
			self.shared.load("/Game/Missing", lambda message: (_ for _ in ()).throw(RuntimeError(message)))

	def test_save_reports_failure(self):
		asset = mock.MagicMock()
		asset.get_path_name.return_value = "/Game/Asset"
		self.fake_unreal.EditorAssetLibrary.save_loaded_asset.return_value = False
		with self.assertRaisesRegex(RuntimeError, "Can't save /Game/Asset"):
			self.shared.save(asset, lambda message: None)

	def test_log_preserves_script_prefix(self):
		self.shared.log("SetUp", "saved /Game/Asset")
		self.fake_unreal.log.assert_called_once_with("SetUp: saved /Game/Asset")

	def test_properties_are_modified_only_when_different(self):
		asset = mock.MagicMock()
		asset.get_editor_property.side_effect = lambda name: {"first": 1, "second": 2}[name]
		changes = self.shared.set_properties_if_different(asset, (("first", 1), ("second", 3)))
		self.assertEqual(changes, [("second", 3)])
		asset.modify.assert_called_once_with()
		asset.set_editor_property.assert_called_once_with("second", 3)

	def test_invalid_tag_uses_the_callers_failure_handler(self):
		with self.assertRaisesRegex(RuntimeError, "not registered"):
			self.shared.make_tag("Base.Missing", lambda tag: False,
				lambda message: (_ for _ in ()).throw(RuntimeError("not registered")))

	def test_input_mapping_returns_whether_it_added_a_mapping(self):
		context = mock.MagicMock()
		action = mock.MagicMock()
		key = object()
		changed = self.shared.map_input_keys(context, action, ("I",), lambda *_: False,
			lambda name: key, lambda *args: None)
		self.assertTrue(changed)
		context.map_key.assert_called_once_with(action, key)

	def test_input_mapping_skips_existing_mappings(self):
		context = mock.MagicMock()
		action = mock.MagicMock()
		changed = self.shared.map_input_keys(context, action, ("I",), lambda *_: True,
			lambda name: self.fail("key should not be constructed"), lambda *args: None)
		self.assertFalse(changed)
		context.map_key.assert_not_called()

	def run_and_quit(self, work):
		with mock.patch.object(self.shared, "EDITOR_START_SECONDS", 0.0):
			self.shared.run_and_quit(work, "Test")
		tick = self.fake_unreal.register_slate_post_tick_callback.call_args[0][0]
		tick(0.0)
		tick(0.0)
		return self.fake_unreal.SystemLibrary.quit_editor

	def test_an_off_screen_script_runs_once_and_closes_the_editor(self):
		work = mock.MagicMock()
		self.run_and_quit(work).assert_called_once()
		work.assert_called_once()

	def test_an_off_screen_script_closes_the_editor_after_an_error(self):
		self.run_and_quit(mock.MagicMock(side_effect=RuntimeError("broken"))).assert_called_once()
		self.assertIn("broken", self.fake_unreal.log_error.call_args[0][0])

	def test_an_off_screen_script_waits_for_the_asset_registry(self):
		registry = self.fake_unreal.AssetRegistryHelpers.get_asset_registry.return_value
		self.run_and_quit(lambda: registry.wait_for_completion.assert_called_once())
		self.fake_unreal.log_error.assert_not_called()

	def check_compile(self, errors, instructions):
		material = mock.MagicMock()
		material.get_name.return_value = "M_Test"
		library = self.fake_unreal.MaterialEditingLibrary
		library.recompile_material.return_value = errors
		library.get_statistics.return_value.get_editor_property.return_value = instructions
		failures = []
		self.shared.check_material_compiles(material, failures.append)
		return failures

	def test_material_with_compile_errors_fails(self):
		failures = self.check_compile(["bad node"], 100)
		self.assertEqual(failures, ["M_Test doesn't compile: bad node"])

	def test_material_with_nothing_compiled_fails(self):
		failures = self.check_compile([], 0)
		self.assertEqual(len(failures), 1)
		self.assertIn("wasn't compiled", failures[0])

	def test_material_that_compiles_passes(self):
		self.assertEqual(self.check_compile([], 100), [])


if __name__ == "__main__":
	unittest.main()
