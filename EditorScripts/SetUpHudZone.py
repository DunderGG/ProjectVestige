# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Create the farm's HUD zone and assign it to BP_HUD after building VestigeEditor.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
The map uses the global game mode and its HUD. Other maps can override the mode.
"""

import os
import re
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
POOL = os.path.join(PROJECT, "Docs", "Spoilers", "HUD", "IdleCardPool.md")
TEXTURE_FOLDER = "/Game/Vestige/UI/HUD"
ZONE_FOLDER = "/Game/Vestige/Zones"
ZONE_NAME = "DA_Zone_Farm"
MAP_PATH = "/Game/Maps/L_Farm"
HUD_PATH = "/Game/Vestige/Blueprints/BP_HUD"
# The level plan puts east at +X and south at +Y, so north is -Y (Docs/Levels/HomeFarm/README.md).
NORTH_YAW = -90.0


def log(message):
    Shared.log("SetUpHudZone", message)


def fail(message):
    Shared.fail("SetUpHudZone", message)


def save(asset):
    Shared.save(asset, log, fail)


def load_texture(name):
    """Load a texture SetUpHudArt.py imported; this script never imports or changes it."""
    texture = unreal.load_asset(TEXTURE_FOLDER + "/" + name)
    if not texture:
        fail("Missing " + TEXTURE_FOLDER + "/" + name + ". Run SetUpHudArt.py first.")
    return texture


def text_pools():
    pools = {"G": [], "L": []}
    with open(POOL, encoding="utf-8-sig") as source:
        for line in source:
            match = re.match(r"^\| ([GL]\d{2}) \| (.*?) \|", line)
            if not match:
                continue
            key, text = match.groups()
            if '"' in text or "\\" in text:
                fail("Escape the text for import: " + key)
            pools[key[0]].append('NSLOCTEXT("VestigeHudIdle", "{0}", "{1}")'.format(key, text))
    if len(pools["G"]) != 20 or len(pools["L"]) != 20:
        fail("Expected 20 gameplay tips and 20 level notes.")
    result = unreal.VestigeZoneTextPools()
    result.import_text("(Tips=({0}),LoreNotes=({1}))".format(",".join(pools["G"]), ",".join(pools["L"])))
    return result


def main():
    vignette = load_texture("T_HUD_FarmVignette")
    panorama = load_texture("T_HUD_Horizon")
    world = unreal.load_asset(MAP_PATH)
    if not world:
        fail("Missing " + MAP_PATH)
    path = ZONE_FOLDER + "/" + ZONE_NAME
    zone = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not zone:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.VestigeZoneData)
        zone = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            ZONE_NAME, ZONE_FOLDER, unreal.VestigeZoneData, factory
        )
    if not zone:
        fail("Could not create " + path)
    zone.modify()
    zone.set_editor_property("content_id", "Base.Farm")
    zone.set_editor_property("display_name", "Home Farm")
    zone.set_editor_property("map", world)
    zone.set_editor_property("level_vignette", vignette)
    zone.set_editor_property("panorama", panorama)
    zone.set_editor_property("north_yaw", NORTH_YAW)
    zone.set_editor_property("text_pools", text_pools())
    save(zone)
    hud = unreal.load_asset(HUD_PATH)
    if not hud:
        fail("Missing " + HUD_PATH)
    defaults = unreal.get_default_object(hud.generated_class())
    zone_id = unreal.PrimaryAssetId(unreal.PrimaryAssetType("VestigeZone"), "Base.Farm")
    defaults.modify()
    defaults.set_editor_property("zone_id", zone_id)
    unreal.BlueprintEditorLibrary.compile_blueprint(hud)
    save(hud)


main()
