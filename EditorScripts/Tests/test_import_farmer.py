# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the farmer's import (EditorScripts/ImportFarmer.py): what a rerun touches, and how her hair is treated."""

import hashlib
import importlib.util
import json
import os
import sys
import unittest
from pathlib import Path
from unittest import mock


PROJECT_DIR = Path(__file__).resolve().parents[2]
SCRIPT_PATH = PROJECT_DIR / "EditorScripts" / "ImportFarmer.py"
SOURCE_FOLDER = PROJECT_DIR / "Art" / "Export" / "Farmer"


class Thing:
    """An Unreal object or struct with these properties. Remembers what was set, and how."""

    def __init__(self, **properties):
        self.properties = properties
        self.calls = []

    def get_editor_property(self, name):
        return self.properties[name]

    def set_editor_property(self, name, value, *how):
        self.properties[name] = value
        self.calls.append((name, *how))

    def copy(self):
        return Thing(**{name: value.copy() if isinstance(value, Thing) else value for name, value in self.properties.items()})

    def modify(self):
        pass

    def export_text(self):
        return str(self.properties)

    def get_name(self):
        return "Thing"


def hair_group(name, strands):
    return Thing(group_name=name, num_curves=strands)


def physics_group(simulated):
    constraints = Thing(bend_constraint=Thing(), stretch_constraint=Thing(), collision_constraint=Thing())
    return Thing(solver_settings=Thing(enable_simulation=simulated), external_forces=Thing(), strands_parameters=Thing(),
                 material_constraints=constraints)


def fresh_groom(simulated=(False, False)):
    return Thing(
        hair_groups_info=[hair_group("Group_0", 34780), hair_group("Group_1", 18620)],
        hair_groups_physics=[physics_group(value) for value in simulated],
        hair_groups_interpolation=[Thing(interpolation_settings=Thing()) for _ in simulated],
        hair_groups_rendering=[Thing(geometry_settings=Thing()) for _ in simulated],
        hair_groups_lod=[Thing() for _ in simulated],
        hair_groups_materials=[])


class ImportFarmerTests(unittest.TestCase):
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
        environment = mock.patch.dict(os.environ)
        environment.start()
        self.addCleanup(environment.stop)
        os.environ.pop("VESTIGE_FARMER_IMPORT_ALL", None)
        spec = importlib.util.spec_from_file_location("import_farmer_under_test", SCRIPT_PATH)
        self.farmer = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.farmer)
        self.library = self.unreal.EditorAssetLibrary
        self.import_tasks = self.unreal.AssetToolsHelpers.get_asset_tools.return_value.import_asset_tasks

        # The sources are in Git LFS, so a checkout can hold pointers instead: only their names are used.
        self.source = b"the file"
        read = mock.patch.object(self.farmer.ImportHouseKit, "file_md5", return_value=hashlib.md5(self.source).hexdigest())
        read.start()
        self.addCleanup(read.stop)

    def exists(self, asset, source=None, version="1"):
        """The asset is in the project, imported from a file with this content."""
        md5 = hashlib.md5(self.source if source is None else source).hexdigest()
        self.library.does_asset_exist.return_value = True
        self.library.get_tag_values.return_value = {"AssetImportData": json.dumps([{"FileMD5": md5}])}
        self.library.get_metadata_tag.return_value = version
        self.library.load_asset.return_value = asset
        return asset

    def texture(self, name):
        return Thing(**dict(self.farmer.texture_settings(name)))

    # What is skipped

    def test_every_source_file_is_there(self):
        for name in self.farmer.TEXTURE_NAMES + ("SK_Farmer", "AS_Farmer_Idle", "Groom_Farmer_Hair"):
            self.assertEqual(Path(self.farmer.source_file(name)).parent, SOURCE_FOLDER)

    def test_an_unchanged_texture_is_neither_imported_nor_saved(self):
        texture = self.exists(self.texture("T_Farmer_Head_BaseColor"))
        changed = []
        self.assertIs(self.farmer.find_or_import_texture("T_Farmer_Head_BaseColor", changed), texture)
        self.import_tasks.assert_not_called()
        self.assertEqual(changed, [])
        self.assertEqual(texture.calls, [])

    def test_a_texture_whose_file_changed_is_imported_again(self):
        texture = self.exists(self.texture("T_Farmer_Head_BaseColor"), source=b"an older file")
        changed = []
        self.farmer.find_or_import_texture("T_Farmer_Head_BaseColor", changed)
        self.import_tasks.assert_called_once()
        self.assertEqual(changed, [texture])

    def test_a_texture_in_another_group_is_changed_in_place_and_saved(self):
        for name in ("T_Farmer_Head_BaseColor", "T_Farmer_Head_Normal"):
            texture = self.texture(name)
            group = texture.properties["lod_group"]
            texture.properties["lod_group"] = self.unreal.TextureGroup.TEXTUREGROUP_WORLD
            self.exists(texture)
            changed = []
            self.farmer.find_or_import_texture(name, changed)
            self.import_tasks.assert_not_called()
            self.assertEqual(texture.calls, [("lod_group",)])
            self.assertIs(texture.properties["lod_group"], group)
            self.assertEqual(changed, [texture])

    def test_the_environment_variable_forces_an_unchanged_file(self):
        self.exists(self.texture("T_Farmer_Head_BaseColor"))
        os.environ["VESTIGE_FARMER_IMPORT_ALL"] = "1"
        self.assertTrue(self.farmer.needs_import("T_Farmer_Head_BaseColor"))

    def test_a_material_is_built_again_only_for_another_version(self):
        for version, is_built in ((self.farmer.MATERIALS_VERSION, False), ("0", True), ("", True)):
            material = self.exists(mock.MagicMock(), version=version)
            changed = []
            with mock.patch.dict(self.farmer.MATERIALS, {"M_Farmer_Eyes": mock.MagicMock()}) as builders, \
                    mock.patch.object(self.farmer, "clear_material"), \
                    mock.patch.object(self.farmer.Shared, "check_material_compiles"):
                self.farmer.find_or_build_material("M_Farmer_Eyes", {}, changed)
                self.assertEqual(builders["M_Farmer_Eyes"].called, is_built, version)
            self.assertEqual(changed, [material] if is_built else [])

    def test_an_unchanged_groom_is_neither_imported_nor_saved(self):
        material = object()
        groom = fresh_groom((False, True))
        groom.properties["hair_groups_materials"] = [Thing(material=material)]
        self.exists(groom)
        changed = []
        self.assertEqual(self.farmer.find_or_import_groom(material, changed), (groom, False))
        self.import_tasks.assert_not_called()
        self.assertEqual(changed, [])
        self.assertEqual(groom.calls, [])

    # Textures

    def test_a_texture_with_an_old_name_stops_the_import_before_it_changes_anything(self):
        for name in ("T_Farmer_Body_D", "T_Farmer_Body_N", "T_Farmer_Head_D", "T_Farmer_Head_N",
                     "T_Farmer_Top_D", "T_Farmer_Top_N", "T_Farmer_Eyes_D"):
            old = "/Game/Vestige/Characters/Farmer/" + name
            self.library.does_asset_exist.side_effect = lambda path, old=old: path == old
            with self.assertRaisesRegex(RuntimeError, name):
                self.farmer.main()
        self.import_tasks.assert_not_called()
        self.library.save_loaded_asset.assert_not_called()

    def test_without_old_textures_the_import_goes_on(self):
        self.library.does_asset_exist.side_effect = lambda path: False
        self.farmer.check_old_textures()

    def test_a_normal_map_is_data_and_every_other_texture_is_colour_in_the_character_groups(self):
        kinds = self.unreal.TextureCompressionSettings
        groups = self.unreal.TextureGroup
        for name in self.farmer.TEXTURE_NAMES:
            settings = dict(self.farmer.texture_settings(name))
            is_normal_map = name in ("T_Farmer_Body_Normal", "T_Farmer_Head_Normal", "T_Farmer_Top_Normal")
            self.assertEqual(settings["srgb"], not is_normal_map, name)
            self.assertIs(settings["compression_settings"], kinds.TC_NORMALMAP if is_normal_map else kinds.TC_BC7, name)
            self.assertIs(settings["lod_group"], groups.TEXTUREGROUP_CHARACTER_NORMAL_MAP if is_normal_map
                          else groups.TEXTUREGROUP_CHARACTER, name)

    # The hair

    def test_the_ponytail_is_found_by_its_name_or_its_strands(self):
        for tail in (hair_group("Group_1", 5), hair_group("None", 18620)):
            for groups in ([hair_group("Group_0", 34780), tail], [tail, hair_group("Group_0", 34780)]):
                self.assertEqual(self.farmer.tail_index(Thing(hair_groups_info=groups)), groups.index(tail))

    def test_hair_without_one_ponytail_is_refused(self):
        head = hair_group("Group_0", 34780)
        tail = hair_group("Group_1", 18620)
        for groups in ([head], [head, head], [tail, tail], [head, tail, head]):
            with self.assertRaises(RuntimeError):
                self.farmer.tail_index(Thing(hair_groups_info=groups))

    def test_a_groom_that_still_simulates_after_its_import_is_refused(self):
        groom = self.exists(fresh_groom((False, True)), source=b"an older file")
        changed = []
        with self.assertRaisesRegex(RuntimeError, "still simulates"):
            self.farmer.find_or_import_groom(object(), changed)
        self.assertEqual(groom.calls, [])
        self.assertEqual(changed, [])
        self.library.save_loaded_asset.assert_not_called()

    def test_only_the_ponytail_swings_and_the_guides_are_built_last(self):
        groom = self.exists(fresh_groom(), source=b"an older file")
        changed = []
        self.farmer.find_or_import_groom(object(), changed)
        self.assertEqual(self.farmer.simulated_groups(groom), [1])
        self.assertEqual(changed, [groom])
        modes = self.unreal.PropertyAccessChangeNotifyMode
        self.assertEqual(groom.calls[-3:], [("hair_groups_physics", modes.NEVER), ("hair_groups_interpolation", modes.NEVER),
                                            ("hair_groups_lod", modes.ALWAYS)])

    # The binding

    def body(self):
        return Thing(materials=[Thing(material_slot_name=name) for name in ("M_Farmer_Body", "M_Farmer_Head", "M_Farmer_Top")])

    def binding(self, groom, mesh, section):
        binding = self.exists(Thing(groom=groom, target_skeletal_mesh=mesh, matching_section=section,
                                    target_mesh_requested_min_lod=0))
        binding.call_method = mock.MagicMock()
        return binding

    def update_binding(self, groom, mesh, has_new_parts):
        changed = []
        self.farmer.find_or_make_binding(groom, mesh, has_new_parts, changed)
        self.unreal.GroomLibrary.create_new_groom_binding_asset_with_path.assert_not_called()
        self.library.delete_asset.assert_not_called()
        self.library.delete_loaded_asset.assert_not_called()
        return changed

    def test_a_binding_that_fits_is_left_alone(self):
        groom, mesh = object(), self.body()
        binding = self.binding(groom, mesh, 1)
        self.assertEqual(self.update_binding(groom, mesh, False), [])
        binding.call_method.assert_not_called()

    def test_an_existing_binding_is_updated_in_place_and_never_deleted(self):
        groom, mesh = object(), self.body()
        for section, has_new_parts in ((0, False), (1, True)):
            binding = self.binding(groom, mesh, section)
            self.assertEqual(self.update_binding(groom, mesh, has_new_parts), [binding])
            binding.call_method.assert_has_calls([
                mock.call("SetGroom", (groom,)), mock.call("SetTargetSkeletalMesh", (mesh,)),
                mock.call("SetMatchingSection", (1,))])
            always = self.unreal.PropertyAccessChangeNotifyMode.ALWAYS
            self.assertEqual(binding.calls, [("target_mesh_requested_min_lod", always)])

    def test_a_second_binding_in_the_folder_is_refused(self):
        names = self.farmer.ASSET_NAMES + ["Groom_Farmer_Hair_Binding1"]
        self.library.list_assets.return_value = ["%s/%s.%s" % (self.farmer.FOLDER, name, name) for name in names]
        with self.assertRaises(RuntimeError):
            self.farmer.check_folder()


if __name__ == "__main__":
    unittest.main()
