# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build WBP_FocusPrompt, the key prompt at what F would use, and place one in WBP_Hud, after building VestigeEditor.

This script only loads the key cap SetUpHudArt.py imported; it never imports or changes a texture. It creates WBP_FocusPrompt
(parent UVestigeFocusPromptWidget) when it is missing and states its whole tree: it removes the plate and builds it again, so
running it twice gives the same tree (the log lists it). The plate is a border with a rounded box brush (cream, with a brass
outline), so it needs no texture, and grows with its content: the prompt as a key cap and a verb, and under it the step hint in the
same form. A verb wraps at a fixed width, never auto-wrapped, so the plate's size doesn't depend on its last layout.
In WBP_Hud it places one instance named FocusPrompt in HudCompositionRoot, on a point anchor at the top left corner with an auto
sized slot (the C++ moves it by its render translation), drawn under the messages, the caption and the HUD's other parts.
Run it before the build that requires FocusPrompt (BindWidget), and with the editor closed:
UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
A rerun ends with exit code 1 even when it works; "Focus prompt saved and placed." in the log is the sign of success.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
HUD = UI + "/WBP_Hud"
PROMPT = UI + "/WBP_FocusPrompt"
KEY_CAP = UI + "/HUD/T_HUD_KeyCap"

# Layout units and points. The text size and the dark colour are the cards'.
TEXT_SIZE = 18
TEXT_COLOR = (0.055, 0.04, 0.025, 1)
WRAP_WIDTH = 320
# The cream and the brass of T_HUD_CardFrame.
PLATE_COLOR = "F0D2B4"
OUTLINE_COLOR = "E8A854"
OUTLINE_WIDTH = 2
CORNER_RADIUS = 8
PLATE_PADDING = (10, 6, 12, 6)
STEP_TOP_PADDING = 4
KEY_CAP_TEXTURE_SIZE = (32, 28)
KEY_CAP_MARGIN = (0.3, 0.3, 0.3, 0.3)
KEY_CAP_PADDING = (7, 1, 7, 1)
ACTION_LEFT_PADDING = 8
# Under every other part of the canvas (they have 0), so a message or the caption is never covered.
Z_ORDER = -1
# Our own root, or the canvas panel the widget blueprint factory starts a new asset with.
ROOT_NAMES = ("PromptPlate", "CanvasPanel_0", "CanvasPanel")


def log(message):
    Shared.log("SetUpHudFocusPrompt", message)


def fail(message):
    Shared.fail("SetUpHudFocusPrompt", message)


def compile_checked(blueprint):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("Compilation failed for {0}: {1}".format(blueprint.get_path_name(), status))


def tree_of(path):
    name = path.rsplit("/", 1)[1]
    return unreal.load_object(None, "{0}.{1}:WidgetTree".format(path, name))


def make(blueprint, cls, name, parent):
    widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(blueprint, cls, name, parent)
    if not widget:
        fail("Could not add " + name)
    return widget


def vector(x, y):
    result = unreal.DeprecateSlateVector2D()
    result.set_editor_property("x", x)
    result.set_editor_property("y", y)
    return result


def linear(hex_color):
    return unreal.LinearColor(*Shared.srgb_to_linear(hex_color, fail), 1.0)


def plate_brush():
    result = unreal.SlateBrush()
    result.set_editor_property("draw_as", unreal.SlateBrushDrawType.ROUNDED_BOX)
    result.set_editor_property("tint_color", unreal.SlateColor(linear(PLATE_COLOR)))
    outline = unreal.SlateBrushOutlineSettings()
    outline.set_editor_property("rounding_type", unreal.SlateBrushRoundingType.FIXED_RADIUS)
    outline.set_editor_property("corner_radii", unreal.Vector4(CORNER_RADIUS, CORNER_RADIUS, CORNER_RADIUS, CORNER_RADIUS))
    outline.set_editor_property("color", unreal.SlateColor(linear(OUTLINE_COLOR)))
    outline.set_editor_property("width", OUTLINE_WIDTH)
    result.set_editor_property("outline_settings", outline)
    return result


def key_cap_brush(texture):
    result = unreal.SlateBrush()
    result.set_editor_property("resource_object", texture)
    result.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    result.set_editor_property("image_size", vector(*KEY_CAP_TEXTURE_SIZE))
    result.set_editor_property("margin", unreal.Margin(*KEY_CAP_MARGIN))
    return result


def text(blueprint, name, parent):
    widget = make(blueprint, unreal.TextBlock, name, parent)
    widget.set_text(unreal.TextLibrary.make_invariant_text(""))
    font = widget.get_editor_property("font")
    font.set_editor_property("size", TEXT_SIZE)
    widget.set_editor_property("font", font)
    widget.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(*TEXT_COLOR)))
    widget.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0))
    return widget


def key_row(blueprint, prefix, parent, key_texture):
    """A hint's row, <prefix>Box, centred on the plate: a key cap and what the key does."""
    box = make(blueprint, unreal.HorizontalBox, prefix + "Box", parent)
    box.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)
    key_cap = make(blueprint, unreal.Border, prefix + "KeyCap", box)
    key_cap.set_brush(key_cap_brush(key_texture))
    key_cap.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    key_cap.set_padding(unreal.Margin(*KEY_CAP_PADDING))
    key_cap.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    key_text = text(blueprint, prefix + "KeyText", key_cap)
    key_text.set_editor_property("justification", unreal.TextJustify.CENTER)
    action = text(blueprint, prefix + "ActionText", box)
    action.set_editor_property("wrap_text_at", float(WRAP_WIDTH))
    action.slot.set_padding(unreal.Margin(ACTION_LEFT_PADDING, 0, 0, 0))
    action.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    return box


def create_or_load_prompt():
    if unreal.EditorAssetLibrary.does_asset_exist(PROMPT):
        return unreal.load_asset(PROMPT)
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.VestigeFocusPromptWidget)
    name = PROMPT.rsplit("/", 1)[1]
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, UI, unreal.WidgetBlueprint, factory)
    if not blueprint:
        fail("Could not create " + PROMPT)
    return blueprint


def build_prompt():
    blueprint = create_or_load_prompt()
    tree = tree_of(PROMPT)
    if not tree:
        fail("Missing the widget tree of " + PROMPT)
    key_texture = unreal.load_asset(KEY_CAP)
    if not isinstance(key_texture, unreal.Texture2D):
        fail("Missing " + KEY_CAP + ". Run SetUpHudArt.py first.")
    blueprint.modify()
    for name in ROOT_NAMES:
        old_root = unreal.find_object(tree, name)
        if old_root and not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, old_root):
            fail("Could not remove the old root " + name)

    plate = make(blueprint, unreal.Border, "PromptPlate", None)
    plate.set_brush(plate_brush())
    plate.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    plate.set_padding(unreal.Margin(*PLATE_PADDING))
    lines = make(blueprint, unreal.VerticalBox, "PromptLines", plate)
    key_row(blueprint, "Prompt", lines, key_texture)
    step = key_row(blueprint, "Step", lines, key_texture)
    step.slot.set_padding(unreal.Margin(0, STEP_TOP_PADDING, 0, 0))
    step.set_visibility(unreal.SlateVisibility.COLLAPSED)

    compile_checked(blueprint)
    defaults = unreal.get_default_object(blueprint.generated_class())
    defaults.modify()
    defaults.set_editor_property("text_color", unreal.LinearColor(*TEXT_COLOR))
    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)
    return blueprint


def place_in_hud(prompt_blueprint):
    hud = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    canvas = unreal.find_object(tree, "HudCompositionRoot") if tree else None
    if not hud or not canvas:
        fail("Missing " + HUD + " or its HudCompositionRoot.")
    hud.modify()
    prompt = unreal.find_object(tree, "FocusPrompt")
    if prompt is None:
        prompt = make(hud, prompt_blueprint.generated_class(), "FocusPrompt", canvas)
    elif not isinstance(prompt, unreal.VestigeFocusPromptWidget):
        fail("FocusPrompt in " + HUD + " isn't a focus prompt widget.")
    slot = prompt.slot
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0, 0), maximum=unreal.Vector2D(0, 0)))
    slot.set_offsets(unreal.Margin(0, 0, 0, 0))
    slot.set_alignment(unreal.Vector2D(0, 0))
    slot.set_auto_size(True)
    slot.set_z_order(Z_ORDER)
    compile_checked(hud)
    Shared.save(hud, log, fail)
    log("FocusPrompt in WBP_Hud: {0}, visibility {1}".format(slot.get_layout(), prompt.get_visibility()).replace("\n", " "))


def dump(widget, depth=0):
    log("  " * depth + "{0} ({1})".format(widget.get_name(), widget.get_class().get_name()))
    if isinstance(widget, unreal.PanelWidget):
        for index in range(widget.get_children_count()):
            dump(widget.get_child_at(index), depth + 1)


def main():
    blueprint = build_prompt()
    dump(unreal.find_object(tree_of(PROMPT), "PromptPlate"))
    place_in_hud(blueprint)
    log("Focus prompt saved and placed.")


main()
