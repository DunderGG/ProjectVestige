# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Import the title screen's textures from Art/Export/Title into /Game/Vestige/UI/Title.

Rerunnable: an existing texture is reimported under the same name, so references to it keep working. Only the textures
the title draws today are listed; a later step adds names to TEXTURES. All are UI textures: clamped, never
streamed, "UserInterface2D" (uncompressed) and sRGB, except the wind mask: its channels are weights for the painting's
material, not colours. The painting is drawn about 1:1 or enlarged, so it has no mipmaps. It stays
uncompressed (about 6 MiB, loaded only while the title is up): block compression needs sides divisible by 4, so its 941
rows would have to be resampled, and its sunset sky is where compression bands would show. The logo, the wheel, the
birds, the plants, the two button faces and the two lamps are drawn far below their source size, so they have
simple-average mipmaps and a size cap (the build halves a texture until it fits: the logo is built at 836x470, the
wheel at 627x627, the three bird poses at 543x181, each plant at 313x313, each face at 829x154, each lamp at 120x120).
Run headless with the editor closed:
UnrealEditor-Cmd.exe <Vestige.uproject> -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

SOURCE = os.path.join(PROJECT, "Art", "Export", "Title")
DESTINATION = "/Game/Vestige/UI/Title"
NO_SIZE_CAP = 0
# Textures that hold numbers, imported without the sRGB curve.
LINEAR_TEXTURES = ("T_Title_WindMask",)
# Name: (mipmaps, largest side the built texture keeps).
TEXTURES = {
    "T_Title_Scene": (False, NO_SIZE_CAP),
    "T_Title_WindMask": (False, NO_SIZE_CAP),
    "T_Title_Logo": (True, 1024),
    "T_Title_Rotor": (True, 1024),
    "T_Title_Birds": (True, 1024),
    "T_Title_Grass": (True, 512),
    "T_Title_Flowers": (True, 512),
    "T_Title_ButtonGreen": (True, 1024),
    "T_Title_ButtonCream": (True, 1024),
    "T_Title_LampOff": (True, 128),
    "T_Title_LampOn": (True, 128),
}


def log(message):
    Shared.log("SetUpTitleArt", message)


def fail(message):
    Shared.fail("SetUpTitleArt", message)


def import_texture(name, has_mips, max_size):
    source = os.path.join(SOURCE, name + ".png")
    if not os.path.isfile(source):
        fail("Missing " + source)
    task = Shared.create_asset_import_task(source, DESTINATION, name, False)
    task.set_editor_property("replace_existing_settings", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.EditorAssetLibrary.load_asset(DESTINATION + "/" + name)
    if not isinstance(texture, unreal.Texture2D):
        fail("Import did not produce " + name)
    mips = (unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE if has_mips
            else unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    for key, value in (
        ("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON),
        ("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI),
        ("mip_gen_settings", mips),
        ("max_texture_size", max_size),
        ("never_stream", True),
        ("srgb", name not in LINEAR_TEXTURES),
        ("address_x", unreal.TextureAddress.TA_CLAMP),
        ("address_y", unreal.TextureAddress.TA_CLAMP),
    ):
        texture.set_editor_property(key, value)
    Shared.save(texture, log, fail)
    log("Imported {0}: {1}x{2}, compression {3}, mips {4}, max size {5}, group {6}, sRGB {7}, never stream {8}".format(
        name, texture.blueprint_get_size_x(), texture.blueprint_get_size_y(),
        texture.get_editor_property("compression_settings"), texture.get_editor_property("mip_gen_settings"),
        texture.get_editor_property("max_texture_size"), texture.get_editor_property("lod_group"),
        texture.get_editor_property("srgb"), texture.get_editor_property("never_stream")))


for texture_name, settings in TEXTURES.items():
    import_texture(texture_name, *settings)
