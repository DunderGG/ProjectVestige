# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Import the HUD art layers from Art/Export/HUD into /Game/Vestige/UI/HUD.

Rerunnable: an existing texture is reimported under the same name, so references to it keep working.
Settings: UI texture group, editor icon compression, sRGB, never stream, clamp. Every layer has simple-average mipmaps
(changed after art review: the panorama and the compass ticks are drawn at about 0.4 scale at 1280x800 and flickered
without them). The panorama and the compass ticks wrap in X; their width is a power of two, so the mips meet cleanly at the seam. Run headless with the editor closed:
UnrealEditor-Cmd.exe <Vestige.uproject> -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

SOURCE = os.path.join(PROJECT, "Art", "Export", "HUD")
DESTINATION = "/Game/Vestige/UI/HUD"
WRAPPING = ("T_HUD_Horizon", "T_HUD_CompassTicks")
LAYERS = (
    "T_HUD_CardFrame", "T_HUD_PillFrame", "T_HUD_HotbarFrame",
    "T_HUD_FrameLamp", "T_HUD_FrameLampBezel", "T_HUD_FrameLampGlow",
    "T_HUD_Horizon", "T_HUD_CompassTicks", "T_HUD_CompassFadeLeft", "T_HUD_CompassFadeRight", "T_HUD_Heading",
    "T_HUD_FarmVignette", "T_HUD_SlotWell", "T_HUD_SlotSelection", "T_HUD_Tab",
    "T_HUD_ClockPill", "T_HUD_KeyCap", "T_HUD_MeterTrack", "T_HUD_MeterFill",
    "T_HUD_IconMound", "T_HUD_Rule", "T_HUD_CornerPlate",
)


def log(message):
    Shared.log("SetUpHudArt", message)


def fail(message):
    Shared.fail("SetUpHudArt", message)


def import_layer(name):
    source = os.path.join(SOURCE, name + ".png")
    if not os.path.isfile(source):
        fail("Missing " + source)
    task = Shared.create_asset_import_task(source, DESTINATION, name, False)
    task.set_editor_property("replace_existing_settings", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.EditorAssetLibrary.load_asset(DESTINATION + "/" + name)
    if not isinstance(texture, unreal.Texture2D):
        fail("Import did not produce " + name)
    wraps = name in WRAPPING
    for key, value in (
        ("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON),
        ("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI),
        ("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE),
        ("never_stream", True),
        ("srgb", True),
        ("address_x", unreal.TextureAddress.TA_WRAP if wraps else unreal.TextureAddress.TA_CLAMP),
        ("address_y", unreal.TextureAddress.TA_CLAMP),
    ):
        texture.set_editor_property(key, value)
    Shared.save(texture, log, fail)
    log("Imported {0}: {1}x{2}, wrap X: {3}, compression {4}, mips {5}, group {6}, sRGB {7}, never stream {8}".format(
        name, texture.blueprint_get_size_x(), texture.blueprint_get_size_y(), wraps,
        texture.get_editor_property("compression_settings"), texture.get_editor_property("mip_gen_settings"),
        texture.get_editor_property("lod_group"), texture.get_editor_property("srgb"), texture.get_editor_property("never_stream")))


for layer in LAYERS:
    import_layer(layer)
