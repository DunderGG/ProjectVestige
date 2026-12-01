# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""The hotbar-and-bag data step (Docs/Systems/06-UserInterface.md, Docs/Systems/05-Input.md).

Run headless with the editor closed, after the widget commandlet has made the widgets.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpBag.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Makes IA_Bag, IA_BagBack and IMC_Bag; adds IA_Bag to IMC_Farming; sets the class defaults of WBP_Hotbar, WBP_Bag and BP_HUD. Safe to run again: it skips what exists.
Writes its log to Saved/SetUpBag.log.
"""
import os
import unreal

LOG = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'Saved', 'SetUpBag.log')
lines = []


def log(*args):
    text = ' '.join(str(a) for a in args)
    lines.append(text)
    unreal.log('VestigeData: ' + text)


INPUT = '/Game/Vestige/Input/'
UI = '/Game/Vestige/UI/'
TIMES = '×'


def make_key(name):
    key = unreal.Key()
    key.set_editor_property('key_name', name)
    return key


def make_tag(name):
    tag = unreal.GameplayTag()
    tag.set_editor_property('tag_name', name)
    return tag


def save(asset):
    unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
    log('saved', asset.get_path_name())


def make_action(name, mappable_name, display_name, description):
    path = INPUT + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(name, 'exists')
        return unreal.load_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    action = tools.create_asset(name, INPUT[:-1], unreal.InputAction, unreal.InputAction_Factory())
    action.set_editor_property('value_type', unreal.InputActionValueType.BOOLEAN)
    action.set_editor_property('action_description', description)
    settings = unreal.new_object(unreal.PlayerMappableKeySettings, outer=action)
    settings.set_editor_property('name', mappable_name)
    settings.set_editor_property('display_name', display_name)
    action.set_editor_property('player_mappable_key_settings', settings)
    save(action)
    return action


def has_mapping(context, action, key_name):
    for mapping in context.get_editor_property('default_key_mappings').get_editor_property('mappings'):
        if mapping.get_editor_property('action') == action and mapping.get_editor_property('key').get_editor_property('key_name') == key_name:
            return True
    return False


def map_keys(context, action, key_names):
    for key_name in key_names:
        if has_mapping(context, action, key_name):
            log(context.get_name(), action.get_name(), key_name, 'already mapped')
            continue
        context.map_key(action, make_key(key_name))
        log(context.get_name(), 'maps', action.get_name(), 'to', key_name)


try:
    bag = make_action('IA_Bag', 'Vestige.Input.Bag', 'Bag', 'Bag')
    back = make_action('IA_BagBack', 'Vestige.Input.BagBack', 'Back', 'Back')

    farming = unreal.load_asset(INPUT + 'IMC_Farming')
    map_keys(farming, bag, ['Tab', 'Gamepad_FaceButton_Top'])
    save(farming)

    if unreal.EditorAssetLibrary.does_asset_exist(INPUT + 'IMC_Bag'):
        bag_context = unreal.load_asset(INPUT + 'IMC_Bag')
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        bag_context = tools.create_asset('IMC_Bag', INPUT[:-1], unreal.InputMappingContext, unreal.InputMappingContext_Factory())
    map_keys(bag_context, bag, ['Tab', 'Gamepad_FaceButton_Top'])
    map_keys(bag_context, back, ['Escape', 'Gamepad_FaceButton_Right'])
    save(bag_context)

    # DA_InputConfig_Player's entries are EditDefaultsOnly, which Python refuses on a new struct: the commandlet's Config step adds
    # the bag entry (last, so "Tab Bag" ends the key hints).

    # DA_FeedbackResponses' struct fields are EditDefaultsOnly too: the commandlet's Config step adds the two responses.

    def widget_class(name):
        return unreal.EditorAssetLibrary.load_blueprint_class(UI + name)

    def set_defaults(blueprint_path, values):
        blueprint = unreal.load_asset(blueprint_path)
        defaults = unreal.get_default_object(blueprint.generated_class())
        for prop, value in values.items():
            defaults.set_editor_property(prop, value)
            log(blueprint_path, 'sets', prop, '=', value.get_path_name() if hasattr(value, 'get_path_name') else value)
        blueprint.modify()
        save(blueprint)

    set_defaults(UI + 'WBP_Hotbar', {'slot_widget_class': widget_class('WBP_ItemSlot')})
    set_defaults(UI + 'WBP_Bag', {
        'slot_button_class': widget_class('WBP_BagSlot'),
        'drag_visual_class': widget_class('WBP_ItemSlot'),
        'bag_action': bag,
        'back_action': back,
        'input_mapping': bag_context,
    })
    set_defaults('/Game/Vestige/Blueprints/BP_HUD', {'bag_widget_class': widget_class('WBP_Bag')})
    log('DONE')
except Exception as error:
    import traceback
    log('FAILED', error)
    log(traceback.format_exc())

open(LOG, 'w', encoding='utf-8').write('\n'.join(lines))
