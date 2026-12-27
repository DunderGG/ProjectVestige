# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the farmhouse kit's import (EditorScripts/ImportHouseKit.py): what a rerun rewrites."""

import hashlib
import importlib.util
import json
import sys
import unittest
from pathlib import Path
from unittest import mock


PROJECT_DIR = Path(__file__).resolve().parents[2]
SCRIPT_PATH = PROJECT_DIR / "EditorScripts" / "ImportHouseKit.py"
SOURCE_PATH = PROJECT_DIR / "Art" / "Export" / "House" / "T_House_Siding_BaseColor.jpg"


class Color:
    def __init__(self, rgb):
        self.r, self.g, self.b = rgb


class ImportHouseKitTests(unittest.TestCase):
    def setUp(self):
        self.unreal = mock.MagicMock()
        self.unreal.Paths.convert_relative_path_to_full.return_value = str(PROJECT_DIR)
        self.unreal.Texture = type("Texture", (), {})
        modules = mock.patch.dict(sys.modules, {"unreal": self.unreal})
        modules.start()
        self.addCleanup(modules.stop)  # Also forgets the modules the script imported against the stand-in.
        # A package an earlier test imported would hand the script modules bound to that test's stand-in.
        for name in [name for name in sys.modules if name.split(".")[0] == "EditorScripts"]:
            del sys.modules[name]
        path = mock.patch.object(sys, "path", list(sys.path))
        path.start()
        self.addCleanup(path.stop)
        spec = importlib.util.spec_from_file_location("import_house_kit_under_test", SCRIPT_PATH)
        self.kit = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.kit)
        self.base_color = next(m for m in self.kit.ImportProp.TEXTURE_MAPS if m.name == "BaseColor")

    def existing_texture(self, md5, settings_right=True):
        """The asset is in the project, imported from a file with this MD5."""
        library = self.unreal.EditorAssetLibrary
        library.does_asset_exist.return_value = True
        library.get_tag_values.return_value = {self.kit.IMPORT_DATA_TAG: json.dumps([{"FileMD5": md5}])}
        texture = mock.MagicMock()
        values = dict(self.base_color.settings)
        if not settings_right:
            values["flip_green_channel"] = True
        texture.get_editor_property.side_effect = values.__getitem__
        library.load_asset.return_value = texture
        return texture

    def find_or_import(self):
        changed = []
        with mock.patch.object(self.kit.ImportProp, "import_texture") as imported:
            texture = self.kit.find_or_import_texture("Siding", self.base_color, changed)
        return texture, imported, changed

    def test_a_texture_whose_file_is_unchanged_is_neither_imported_nor_saved(self):
        existing = self.existing_texture(hashlib.md5(SOURCE_PATH.read_bytes()).hexdigest())
        texture, imported, changed = self.find_or_import()
        self.assertIs(texture, existing)
        imported.assert_not_called()
        self.assertEqual(changed, [])

    def test_a_texture_whose_file_changed_is_imported_again(self):
        self.existing_texture("0" * 32)
        texture, imported, changed = self.find_or_import()
        imported.assert_called_once()
        self.assertEqual(changed, [texture])

    def test_a_wrong_setting_is_corrected_and_saved_without_importing(self):
        existing = self.existing_texture(hashlib.md5(SOURCE_PATH.read_bytes()).hexdigest(), settings_right=False)
        texture, imported, changed = self.find_or_import()
        imported.assert_not_called()
        existing.set_editor_property.assert_called_once_with("flip_green_channel", False)
        self.assertEqual(changed, [existing])

    def instance_as_planned(self, surface, textures):
        """An instance's parameters read back exactly as the plan asks."""
        colors = {self.kit.ImportProp.TINT_PARAMETER: Color(self.kit.tint(surface.colour))}
        if surface.wood is not None:
            colors[self.kit.ImportProp.WOOD_TINT_PARAMETER] = Color(self.kit.tint(surface.wood))
        library = self.unreal.MaterialEditingLibrary
        library.get_material_instance_texture_parameter_value.side_effect = lambda _, name: textures[name]
        library.get_material_instance_vector_parameter_value.side_effect = lambda _, name: colors[name]
        library.get_material_instance_static_switch_parameter_value.return_value = surface.wood is not None
        return mock.MagicMock()

    def test_an_instance_as_the_plan_says_has_no_differences(self):
        textures = {"BaseColor": object()}
        for name, surface in self.kit.SURFACES.items():
            instance = self.instance_as_planned(surface, textures)
            self.assertEqual(self.kit.instance_differences(instance, surface, textures), [], name)

    def test_only_painted_slots_peel_and_get_a_wood_tint(self):
        library = self.unreal.MaterialEditingLibrary
        library.get_material_instance_texture_parameter_value.return_value = None
        library.get_material_instance_vector_parameter_value.return_value = Color((0.0, 0.0, 0.0))
        library.get_material_instance_static_switch_parameter_value.return_value = False
        painted = set()
        for name, surface in self.kit.SURFACES.items():
            wanted = dict(self.kit.instance_differences(mock.MagicMock(), surface, {}))
            self.assertIn(self.kit.ImportProp.TINT_PARAMETER, wanted, name)
            peels = wanted.get(self.kit.ImportProp.PEELING_PAINT_PARAMETER, False)
            self.assertEqual(peels, self.kit.ImportProp.WOOD_TINT_PARAMETER in wanted, name)
            if peels:
                painted.add(name)
        self.assertEqual(painted, {"MI_House_Siding", "MI_House_Trim", "MI_House_Shutter"})

    def test_a_slot_the_plan_does_not_name_stops_the_import(self):
        slot = mock.MagicMock()
        slot.get_editor_property.return_value = "MI_House_Unknown"
        mesh = mock.MagicMock()
        mesh.get_editor_property.return_value = [slot]
        with self.assertRaises(RuntimeError):
            self.kit.assign_slots(mesh, {name: object() for name in self.kit.SURFACES})
        mesh.set_editor_property.assert_not_called()


if __name__ == "__main__":
    unittest.main()
