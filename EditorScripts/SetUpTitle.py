# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Author the title screen with UnrealEditor-Cmd -run=pythonscript -script=<path to this file>.

Run after building VestigeEditor with -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
INPUT = "/Game/Vestige/Input"
BLUEPRINTS = "/Game/Vestige/Blueprints"
TITLE_MAP = "/Game/Maps/L_Title"
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def asset(folder, name, cls, factory):
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return Shared.load(path)
    result = TOOLS.create_asset(name, folder, cls, factory)
    if not result:
        raise RuntimeError("Could not create " + path)
    return result


def configure_input():
    back = asset(INPUT, "IA_TitleBack", unreal.InputAction, unreal.InputAction_Factory())
    back.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
    Shared.save(back)
    context = asset(INPUT, "IMC_Title", unreal.InputMappingContext, unreal.InputMappingContext_Factory())
    context.unmap_all()
    for key in ("Escape", "Gamepad_FaceButton_Right"):
        context.map_key(back, Shared.make_key(key))
    Shared.save(context)
    return back, context


def set_defaults(blueprint, **properties):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        raise RuntimeError(blueprint.get_name() + " failed to compile: " + status)
    cls = blueprint.generated_class()
    defaults = unreal.get_default_object(cls)
    defaults.modify()
    for name, value in properties.items():
        defaults.set_editor_property(name, value)
    Shared.save(blueprint)
    return cls


def make_title(back, context):
    factory = unreal.WidgetBlueprintFactory()
    # Each tree edit can compile the Blueprint. Require the native bindings only once all parts exist.
    factory.set_editor_property("parent_class", unreal.CommonActivatableWidget)
    blueprint = asset(UI, "WBP_Title", unreal.WidgetBlueprint, factory)
    if isinstance(unreal.get_default_object(blueprint.generated_class()), unreal.VestigeTitleWidget):
        unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.CommonActivatableWidget)
    tree = unreal.load_object(None, UI + "/WBP_Title.WBP_Title:WidgetTree")
    blueprint.modify()
    library = unreal.VestigeWidgetAuthoringLibrary
    for name in ("Background", "CanvasPanel_0", "CanvasPanel"):
        root = unreal.find_object(tree, name)
        if root and not library.remove_named_widget(blueprint, root):
            raise RuntimeError("Could not remove " + name)

    def make(cls, name, parent):
        widget = library.add_named_widget(blueprint, cls, name, parent)
        if not widget:
            raise RuntimeError("Could not create " + name)
        return widget

    def label(name, size, parent):
        widget = make(unreal.TextBlock, name, parent)
        font = widget.get_editor_property("font")
        font.set_editor_property("size", size)
        widget.set_editor_property("font", font)
        widget.set_editor_property("auto_wrap_text", True)
        widget.set_editor_property("justification", unreal.TextJustify.CENTER)
        widget.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(0.055, 0.04, 0.025, 1)))
        return widget

    background = make(unreal.Border, "Background", None)
    background.set_brush_color(unreal.LinearColor(0.012, 0.026, 0.025, 1))
    background.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)
    background.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    width = make(unreal.SizeBox, "CardWidth", background)
    width.set_width_override(580)
    frame = make(unreal.Border, "Frame", width)
    brush = unreal.SlateBrush()
    brush.set_editor_property("resource_object", Shared.load(UI + "/HUD/T_HUD_CardFrame"))
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    size = unreal.DeprecateSlateVector2D()
    size.set_editor_property("x", 448)
    size.set_editor_property("y", 192)
    brush.set_editor_property("image_size", size)
    brush.set_editor_property("margin", unreal.Margin(0.10, 0.20, 0.10, 0.20))
    frame.set_brush(brush)
    content = make(unreal.VerticalBox, "ContentColumn", frame)
    frame.set_padding(unreal.Margin(60, 48, 60, 48))
    label("TitleText", 40, content)
    message = make(unreal.SizeBox, "MessageArea", content)
    message.set_min_desired_height(76)
    label("MessageText", 18, message).slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    plate = make(unreal.Border, "ButtonPlate", content)
    plate.set_brush_color(unreal.LinearColor(0.075, 0.048, 0.028, 1))
    buttons = make(unreal.VerticalBox, "Choices", plate)
    plate.set_padding(unreal.Margin(10, 6, 10, 6))
    button_class = unreal.EditorAssetLibrary.load_blueprint_class(UI + "/WBP_SettingButton")
    for name in ("ContinueButton", "NewGameButton", "QuitButton", "CancelButton", "ReplaceButton"):
        button = make(button_class, name, buttons)
        button.slot.set_padding(unreal.Margin(0, 5, 0, 5))
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigeTitleWidget)
    return set_defaults(blueprint, input_mapping=context, back_action=back)


def make_blueprint(name, parent, **properties):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    blueprint = asset(BLUEPRINTS, name, unreal.Blueprint, factory)
    return set_defaults(blueprint, **properties)


def main():
    title = make_title(*configure_input())
    layout = unreal.EditorAssetLibrary.load_blueprint_class(UI + "/WBP_Layout")
    farm = unreal.load_object(None, "/Game/Maps/L_Farm.L_Farm")
    if not farm:
        raise RuntimeError("Missing farm map")
    hud = make_blueprint("BP_TitleHUD", unreal.VestigeTitleHUD, layout_widget_class=layout,
                         title_widget_class=title, farm_map=farm)
    mode = make_blueprint("BP_TitleGameMode", unreal.VestigeTitleGameMode, hud_class=hud)
    levels = unreal.EditorLoadingAndSavingUtils
    if unreal.EditorAssetLibrary.does_asset_exist(TITLE_MAP):
        world = levels.load_map(TITLE_MAP)
    else:
        world = levels.new_blank_map(False)
        actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        if not actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100)):
            raise RuntimeError("Could not place the player start")
    world.get_world_settings().set_editor_property("default_game_mode", mode)
    if not levels.save_map(world, TITLE_MAP):
        raise RuntimeError("Could not save " + TITLE_MAP)
    Shared.log("SetUpTitle", "Saved title screen and map.")


main()
