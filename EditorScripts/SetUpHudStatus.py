# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Finish the HUD status card after building VestigeEditor.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

HUD = "/Game/Vestige/UI/WBP_Hud"
TEXTURES = "/Game/Vestige/UI/HUD"
SOURCE = os.path.join(PROJECT, "Art", "Export", "HUD")


def log(message):
    Shared.log("SetUpHudStatus", message)


def fail(message):
    Shared.fail("SetUpHudStatus", message)


def save(asset):
    Shared.save(asset, log, fail)


def amber_light():
    name = "T_HUD_AmberLight"
    path = TEXTURES + "/" + name
    image = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not image:
        source = os.path.join(SOURCE, name + ".png")
        if not os.path.isfile(source):
            fail("Missing " + source)
        task = Shared.create_asset_import_task(source, TEXTURES, name, False)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        image = unreal.load_asset(path)
    if not isinstance(image, unreal.Texture2D):
        fail("Could not import " + name)
    for key, value in {
        "compression_settings": unreal.TextureCompressionSettings.TC_EDITOR_ICON,
        "lod_group": unreal.TextureGroup.TEXTUREGROUP_UI,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        "never_stream": True,
        "srgb": True,
    }.items():
        image.set_editor_property(key, value)
    save(image)
    return image


def make(blueprint, cls, name, parent):
    widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(blueprint, cls, name, parent)
    if not widget:
        fail("Could not register " + name)
    return widget


def style_label(widget):
    font = widget.get_editor_property("font")
    font.set_editor_property("size", 18)
    widget.set_editor_property("font", font)
    widget.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(0.055, 0.04, 0.025, 1)))
    widget.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0))
    widget.set_text(unreal.TextLibrary.make_invariant_text(""))


def main():
    light = amber_light()
    hud = unreal.load_asset(HUD)
    tree = unreal.load_object(None, HUD + ".WBP_Hud:WidgetTree")
    if not hud or not tree:
        fail("Missing HUD blueprint or widget tree.")
    if unreal.find_object(tree, "StaminaMeter"):
        fail("Status widgets already exist. Inspect the saved layout before rerunning.")
    status = unreal.find_object(tree, "StatusCard")
    lines = unreal.find_object(tree, "HudStatusLines")
    target_lines = unreal.find_object(tree, "TargetLines")
    vignette = unreal.find_object(tree, "ZoneVignette")
    stamina = unreal.find_object(tree, "StaminaText")
    money = unreal.find_object(tree, "MoneyLine")
    if not all((status, lines, target_lines, vignette, stamina, money)):
        fail("Missing existing HUD card parts.")
    hud.modify()
    meter = make(hud, unreal.ProgressBar, "StaminaMeter", lines)
    meter.set_fill_color_and_opacity(unreal.LinearColor(0.32, 0.19, 0.055, 1))
    warning = make(hud, unreal.TextBlock, "StaminaWarningText", lines)
    exhausted = make(hud, unreal.TextBlock, "ExhaustedText", lines)
    water = make(hud, unreal.TextBlock, "WaterText", target_lines)
    for label in (warning, exhausted, water):
        style_label(label)
        label.set_visibility(unreal.SlateVisibility.COLLAPSED)
    # Keep the money line below the stamina information.
    lines.remove_child(money)
    lines.add_child_to_vertical_box(money)
    indicator = make(hud, unreal.Image, "StaminaLight", status)
    indicator.set_brush_from_texture(light, False)
    indicator.set_visibility(unreal.SlateVisibility.COLLAPSED)
    light_slot = indicator.slot
    light_slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0.85, 0), maximum=unreal.Vector2D(0.85, 0)))
    light_slot.set_offsets(unreal.Margin(0, 24, 28, 28))
    light_slot.set_alignment(unreal.Vector2D(0.5, 0))
    light_slot.set_auto_size(False)
    if not unreal.VestigeWidgetAuthoringLibrary.create_opacity_pulse(hud, "StaminaPulse", "StaminaLight", 1.2, 0.55):
        fail("Could not create the stamina pulse.")
    unreal.BlueprintEditorLibrary.compile_blueprint(hud)
    status_value = str(hud.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status_value:
        fail("HUD compilation failed: " + status_value)
    defaults = unreal.get_default_object(hud.generated_class())
    defaults.modify()
    defaults.set_editor_property("stamina_warning_color", unreal.SlateColor(unreal.LinearColor(0.35, 0.15, 0.015, 1)))
    save(hud)
    log("Status card saved.")


main()
