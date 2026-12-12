# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Check repeated ground texture imports without loading Unreal."""

import hashlib
import importlib.util
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import Mock, patch


class GroundImportTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.source = Path(directory.name) / "mud.jpg"
        self.source.write_bytes(b"original")
        self.unreal = Mock()
        self.unreal.Texture2D = Mock
        spec = importlib.util.spec_from_file_location("ground", Path(__file__).parents[1] / "SetUpGroundPBR.py")
        self.ground = importlib.util.module_from_spec(spec)
        with patch.dict(sys.modules, unreal=self.unreal), patch.object(sys, "path", sys.path.copy()):
            spec.loader.exec_module(self.ground)
        self.ground.SOURCE_DIR = directory.name
        self.ground.Shared = Mock(set_properties_if_different=self.ground.Shared.set_properties_if_different)
        self.texture = self.ground.Shared.load.return_value
        self.ground.ASSETS.load_asset.return_value = self.texture
        self.texture.blueprint_get_size_x.return_value = self.texture.blueprint_get_size_y.return_value = 2048
        self.properties = dict(
            srgb=True, compression_settings=self.unreal.TextureCompressionSettings.TC_DEFAULT,
            mip_gen_settings=self.unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
            lod_group=self.unreal.TextureGroup.TEXTUREGROUP_WORLD,
            address_x=self.unreal.TextureAddress.TA_WRAP, address_y=self.unreal.TextureAddress.TA_WRAP,
            flip_green_channel=False, max_texture_size=2048, never_stream=False, asset_import_data=Mock())
        self.texture.get_editor_property.side_effect = self.properties.__getitem__
        self.texture.set_editor_property.side_effect = self.properties.__setitem__
        self.properties["asset_import_data"].get_first_filename.return_value = str(self.source)
        record = {"RelativeFilename": self.source.name, "FileMD5": hashlib.md5(self.source.read_bytes()).hexdigest().upper()}
        self.tags = {"AssetImportData": json.dumps([record])}
        self.ground.ASSETS.find_asset_data.return_value.get_tag_value.side_effect = self.tags.get
        self.import_tasks = self.unreal.AssetToolsHelpers.get_asset_tools.return_value.import_asset_tasks

    def import_texture(self):
        self.assertIs(self.ground.import_map("BrownMud", "BaseColor", self.source.name), self.texture)

    def test_unchanged_source_and_settings_leave_asset_untouched(self):
        self.import_texture()
        self.import_tasks.assert_not_called()
        self.texture.modify.assert_not_called()
        self.texture.set_editor_property.assert_not_called()
        self.ground.Shared.save.assert_not_called()

    def test_changed_source_at_same_path_is_imported(self):
        self.source.write_bytes(b"modified")
        self.import_texture()
        self.import_tasks.assert_called_once()
        self.ground.Shared.save.assert_called_once()

    def test_same_bytes_at_a_different_path_update_the_import_source(self):
        self.properties["asset_import_data"].get_first_filename.return_value = str(self.source.with_name("old.jpg"))
        self.import_texture()
        self.import_tasks.assert_called_once()

    def test_missing_import_metadata_requires_an_import(self):
        self.tags.clear()
        self.import_texture()
        self.import_tasks.assert_called_once()

    def test_settings_drift_is_repaired_without_reimport(self):
        self.properties["srgb"] = False
        self.import_texture()
        self.import_tasks.assert_not_called()
        self.assertTrue(self.properties["srgb"])
        self.ground.Shared.save.assert_called_once()
