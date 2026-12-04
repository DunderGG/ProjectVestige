# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the sprinkler item, placement feedback and use hint in a headless editor.

Run ImportProp.py for SM_Sprinkler first. Then, from the project folder in Command Prompt:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpFarmPlacement.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

The script touches the sprinkler item and icon, adds three feedback rows and changes
IA_UseTool's text. Existing feedback rows and input mappings are preserved.
"""

import sys
from pathlib import Path

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ImportItemIcons import DESTINATION, SOURCE, import_texture, log_texture_facts


ITEM_FOLDER = "/Game/Vestige/Items"
ITEM_NAME = "DA_Item_Sprinkler"
ITEM_ID = "Base.Sprinkler"
MESH_PATH = "/Game/Vestige/Meshes/SM_Sprinkler"
ICON_NAME = "T_Icon_Sprinkler"
USE_ACTION = "/Game/Vestige/Input/IA_UseTool"
FEEDBACK_PATH = "/Game/Vestige/UI/DA_FeedbackResponses"
FEEDBACK_ROWS = {
    "Farm.Placement.NoTarget": "Face a farm tile to place this.",
    "Farm.Placement.Blocked": "This tile is blocked. Choose another tile.",
    "Farm.TileOccupied": "A placed object is on this tile.",
}


def load(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        raise RuntimeError("Can't load " + path)
    return asset


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Can't save " + asset.get_path_name())
    unreal.log("SetUpFarmPlacement: saved " + asset.get_path_name())


def update(asset, property_name, value):
    if asset.get_editor_property(property_name) == value:
        return False
    asset.modify()
    asset.set_editor_property(property_name, value)
    return True


def update_text(asset, property_name, value):
    if str(asset.get_editor_property(property_name)) == value:
        return False
    return update(asset, property_name, value)


def ensure_icon():
    path = DESTINATION + "/" + ICON_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return load(path)
    icon = import_texture(str(Path(SOURCE) / (ICON_NAME + ".png")), ICON_NAME)
    if not icon:
        raise RuntimeError("Can't import " + ICON_NAME)
    save(icon)
    return icon


def set_up_item():
    path = ITEM_FOLDER + "/" + ITEM_NAME
    mesh = load(MESH_PATH)
    icon = ensure_icon()
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        item = load(path)
        changed = False
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.VestigeItemData)
        item = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ITEM_NAME, ITEM_FOLDER, unreal.VestigeItemData, factory)
        if not item:
            raise RuntimeError("Can't create " + path)
        changed = True

    changed |= update(item, "content_id", unreal.Name(ITEM_ID))
    changed |= update_text(item, "display_name", "Sprinkler")
    changed |= update(item, "max_stack_size", 1)
    changed |= update(item, "icon", icon)

    fragments = list(item.get_editor_property("fragments"))
    placement = next((entry for entry in fragments if isinstance(entry, unreal.FarmPlaceableFragment)), None)
    if placement is None:
        placement = unreal.new_object(unreal.FarmPlaceableFragment, outer=item)
        changed |= update(item, "fragments", fragments + [placement])
    changed |= update(placement, "placed_mesh", mesh)
    changed |= update(placement, "coverage_radius", 1)
    changed |= update(placement, "waters_at_dawn", True)
    if changed:
        save(item)
    unreal.log("SetUpFarmPlacement: {} places {} with radius {}; waters at dawn: {}".format(
        ITEM_ID, mesh.get_path_name(), placement.get_editor_property("coverage_radius"),
        placement.get_editor_property("waters_at_dawn")))
    log_texture_facts(icon)


def set_up_responses():
    asset = load(FEEDBACK_PATH)
    responses = asset.get_editor_property("responses")
    existing = {str(unreal.GameplayTagLibrary.get_tag_name(tag)) for tag in responses.keys()}
    changed = False
    for key, message in FEEDBACK_ROWS.items():
        tag_name = "Vestige.Feedback." + key
        if tag_name in existing:
            continue
        tag = unreal.GameplayTag()
        tag.import_text('(TagName="{}")'.format(tag_name))
        if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
            raise RuntimeError("Build VestigeEditor with " + tag_name + " before running this script.")
        response = unreal.VestigeFeedbackResponse()
        response.import_text('(Message=NSLOCTEXT("VestigeFeedback", "{}", "{}"))'.format(key, message))
        responses[tag] = response
        changed = True
        unreal.log("SetUpFarmPlacement: added " + tag_name)
    if changed:
        asset.modify()
        asset.set_editor_property("responses", responses)
        save(asset)


def set_up_use_text():
    action = load(USE_ACTION)
    changed = update_text(action, "action_description", "Use item")
    key_settings = action.get_editor_property("player_mappable_key_settings")
    if key_settings:
        changed |= update_text(key_settings, "display_name", "Use item")
    if changed:
        save(action)


set_up_item()
set_up_responses()
set_up_use_text()
unreal.log("SetUpFarmPlacement: done")
