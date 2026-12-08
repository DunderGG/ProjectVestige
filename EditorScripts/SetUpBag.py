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
from EditorScripts import Shared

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
	return Shared.make_key(name)


def make_tag(name):
	return Shared.make_tag(name, editor_property=True)


def save(asset):
	Shared.save(asset, log, check_result=False)


def make_action(name, mappable_name, display_name, description):
	return Shared.make_input_action(name, INPUT, mappable_name, display_name, description, log, save)


def has_mapping(context, action, key_name):
    for mapping in context.get_editor_property('default_key_mappings').get_editor_property('mappings'):
        if mapping.get_editor_property('action') == action and mapping.get_editor_property('key').get_editor_property('key_name') == key_name:
            return True
    return False


def map_keys(context, action, key_names):
	Shared.map_input_keys(context, action, key_names, has_mapping, make_key, log)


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
