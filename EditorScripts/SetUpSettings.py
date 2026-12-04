# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""The settings screen's data step (Docs/Systems/17-Settings.md, Docs/Systems/05-Input.md).

Run headless with the editor closed and VestigeEditor built, after SetUpVolumeBuses.py. Order:

  1. The widgets WBP_SettingArrow, WBP_SettingRow, WBP_SettingButton and WBP_Settings are made once by the headless commandlet method of
     Docs/Systems/06-UserInterface.md, and DA_InputConfig_Menu's entry (a struct array Python can't edit) with them, by importing it as text.
  2. This script, from the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH (it sets the widgets' class
     defaults, so it needs step 1; run it before step 1 and then again after it if the widgets don't exist yet):

        UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
            -script="%CD:\=/%/EditorScripts/SetUpSettings.py" ^
            -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash


Makes IA_Settings, IA_SettingsBack and IA_SettingsApply, IMC_Menu and IMC_Settings and an empty DA_InputConfig_Menu, and sets the class defaults of
WBP_SettingRow, WBP_SettingButton, WBP_Settings, BP_HUD and BP_PlayerController. Safe to run again: it skips what exists and writes what differs.
Writes its log to Saved/SetUpSettings.log.
"""
import os
import unreal

LOG = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'Saved', 'SetUpSettings.log')
lines = []


def log(*args):
    text = ' '.join(str(a) for a in args)
    lines.append(text)
    unreal.log('VestigeData: ' + text)


INPUT = '/Game/Vestige/Input/'
UI = '/Game/Vestige/UI/'
BLUEPRINTS = '/Game/Vestige/Blueprints/'


def make_key(name):
    key = unreal.Key()
    key.set_editor_property('key_name', name)
    return key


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
    changed = False
    for key_name in key_names:
        if has_mapping(context, action, key_name):
            log(context.get_name(), action.get_name(), key_name, 'already mapped')
            continue
        context.map_key(action, make_key(key_name))
        log(context.get_name(), 'maps', action.get_name(), 'to', key_name)
        changed = True
    return changed


def make_context(name):
    path = INPUT + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path), False
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    return tools.create_asset(name, INPUT[:-1], unreal.InputMappingContext, unreal.InputMappingContext_Factory()), True


def make_button_style(name, fill):
    """Makes (or finds) a Common UI button style whose every state draws `fill` (an unreal.LinearColor), or nothing when fill is None.
    Without a style a CommonButtonBase draws the engine's grey button behind its content."""
    path = UI + name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        factory = unreal.BlueprintFactory()
        factory.set_editor_property('parent_class', unreal.CommonButtonStyle)
        blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, UI[:-1], unreal.Blueprint, factory)
    else:
        blueprint = unreal.load_asset(path)
    defaults = unreal.get_default_object(blueprint.generated_class())
    for prop in ('normal_base', 'normal_hovered', 'normal_pressed', 'selected_base', 'selected_hovered', 'selected_pressed', 'disabled'):
        brush = unreal.SlateBrush()
        if fill is None:
            brush.set_editor_property('draw_as', unreal.SlateBrushDrawType.NO_DRAW_TYPE)
        else:
            brush.set_editor_property('draw_as', unreal.SlateBrushDrawType.BOX)
            brush.set_editor_property('tint_color', unreal.SlateColor(fill))
        defaults.set_editor_property(prop, brush)
    blueprint.modify()
    save(blueprint)
    return unreal.EditorAssetLibrary.load_blueprint_class(path)


def widget_class(name):
    return unreal.EditorAssetLibrary.load_blueprint_class(UI + name)


def set_defaults(blueprint_path, values):
    blueprint = unreal.load_asset(blueprint_path)
    defaults = unreal.get_default_object(blueprint.generated_class())
    changed = False
    for prop, value in values.items():
        if defaults.get_editor_property(prop) == value:
            continue
        defaults.set_editor_property(prop, value)
        log(blueprint_path, 'sets', prop, '=', value.get_path_name() if hasattr(value, 'get_path_name') else value)
        changed = True
    if changed:
        blueprint.modify()
        save(blueprint)
    else:
        log(blueprint_path, 'is as wanted')


try:
    settings_action = make_action('IA_Settings', 'Vestige.Input.Settings', 'Settings', 'Settings')
    back_action = make_action('IA_SettingsBack', 'Vestige.Input.SettingsBack', 'Back', 'Back')
    apply_action = make_action('IA_SettingsApply', 'Vestige.Input.SettingsApply', 'Apply', 'Apply')

    # The menu key, from play (IMC_Menu, added by the player controller) and on the screen (IMC_Settings, Common UI's input mapping).
    menu_context, made = make_context('IMC_Menu')
    if map_keys(menu_context, settings_action, ['Escape', 'Gamepad_Special_Right']) or made:
        save(menu_context)
    screen_context, made = make_context('IMC_Settings')
    changed = map_keys(screen_context, settings_action, ['Escape', 'Gamepad_Special_Right'])
    changed = map_keys(screen_context, back_action, ['Gamepad_FaceButton_Right']) or changed
    changed = map_keys(screen_context, apply_action, ['F', 'Gamepad_FaceButton_Left']) or changed
    if changed or made:
        save(screen_context)

    # DA_InputConfig_Menu's entry is a struct Python can't make: the commandlet step adds it.
    config_path = INPUT + 'DA_InputConfig_Menu'
    if not unreal.EditorAssetLibrary.does_asset_exist(config_path):
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        config = tools.create_asset('DA_InputConfig_Menu', INPUT[:-1], unreal.VestigeInputConfig, unreal.DataAssetFactory())
        save(config)
    else:
        config = unreal.load_asset(config_path)

    if all(unreal.EditorAssetLibrary.does_asset_exist(UI + name) for name in ('WBP_SettingRow', 'WBP_SettingButton', 'WBP_Settings')):
        # The row's own look is its Highlight border (a dark panel tint, amber when focused), so its button draws nothing; the
        # arrows draw a dark box.
        set_defaults(UI + 'WBP_SettingRow', {
            'style': make_button_style('CBS_SettingRow', None),
            'focused_color': unreal.LinearColor(0.85, 0.6, 0.15, 0.55),
            'unfocused_color': unreal.LinearColor(0.0, 0.0, 0.0, 0.45),
        })
        set_defaults(UI + 'WBP_SettingButton', {
            'style': make_button_style('CBS_SettingRow', None),
            'focused_color': unreal.LinearColor(0.85, 0.6, 0.15, 0.55),
            'unfocused_color': unreal.LinearColor(0.0, 0.0, 0.0, 0.45),
        })
        set_defaults(UI + 'WBP_SettingArrow', {'style': make_button_style('CBS_SettingArrow', unreal.LinearColor(0.0, 0.0, 0.0, 0.5))})
        set_defaults(UI + 'WBP_Settings', {
            'row_class': widget_class('WBP_SettingRow'),
            'close_action': settings_action,
            'back_action': back_action,
            'apply_action': apply_action,
            'input_mapping': screen_context,
        })
        set_defaults(BLUEPRINTS + 'BP_HUD', {'settings_widget_class': widget_class('WBP_Settings')})
    else:
        log('The settings widgets are not made yet: run the widget commandlet, then this script again.')

    set_defaults(BLUEPRINTS + 'BP_PlayerController', {'input_config': config, 'menu_mapping_context': menu_context})
    log('DONE (DA_InputConfig_Menu has its entry once the widget commandlet has run after this script)')
except Exception as error:
    import traceback
    log('FAILED', error)
    log(traceback.format_exc())

open(LOG, 'w', encoding='utf-8').write('\n'.join(lines))
