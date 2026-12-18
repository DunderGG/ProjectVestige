# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build WBP_TargetCard and put one in WBP_Hud in place of the old target card, after building VestigeEditor.

This script only loads the textures SetUpHudArt.py imported and WBP_GrowthMeter (SetUpHudGrowthMeter.py); it never imports or
changes one. It creates WBP_TargetCard (parent UVestigeTargetCardWidget) when it is missing and states its whole tree: it
removes what is under CardRoot and builds the tree again, so running it twice gives the same tree (the log lists it).
WBP_Hud keeps its card slot: the old canvas TargetCard (frame, lines, lamps) and the prompt box in the key hints column are
removed and one WBP_TargetCard instance named TargetCard takes the old canvas's slot. Run this before the HUD is compiled
against the C++ that binds TargetCard (the class needs the instance), and with the editor closed:
UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
HUD = UI + "/WBP_Hud"
CARD = UI + "/WBP_TargetCard"
METER = UI + "/WBP_GrowthMeter"
TEXTURES = UI + "/HUD"

TEXT_SIZE = 18
TEXT_COLOR = (0.055, 0.04, 0.025, 1)
# The lines sit inside the frame's rim: left and bottom, the top clear of the rim, the right clear of the lamp.
LINES_OFFSETS = (24, 36, 56, 24)
FRAME_MARGIN = (0.10, 0.14, 0.10, 0.14)
LAMP_SIZE = (32, 32)
# The lamp's slot: centred on the right edge, 36 wide and 92 high.
LAMP_OFFSETS = (-12, -46, 36, 92)
METER_PADDING_ABOVE = 4
PROMPT_BACKDROP = (0, 0, 0, 0.45)
PROMPT_PADDING = (16, 8, 16, 8)
ROOT_NAMES = ("CardRoot", "CanvasPanel_0", "CanvasPanel")


def log(message):
    Shared.log("SetUpHudTargetCard", message)


def fail(message):
    Shared.fail("SetUpHudTargetCard", message)


def compile_checked(blueprint):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("Compilation failed for {0}: {1}".format(blueprint.get_path_name(), status))


def tree_of(path):
    name = path.rsplit("/", 1)[1]
    return unreal.load_object(None, "{0}.{1}:WidgetTree".format(path, name))


def load_texture(name):
    texture = unreal.load_asset(TEXTURES + "/" + name)
    if not isinstance(texture, unreal.Texture2D):
        fail("Missing {0}/{1}. Run SetUpHudArt.py first.".format(TEXTURES, name))
    return texture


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


def canvas_place(widget, minimum, maximum, offsets, alignment=(0, 0)):
    slot = widget.slot
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(*minimum), maximum=unreal.Vector2D(*maximum)))
    slot.set_offsets(unreal.Margin(*offsets))
    slot.set_alignment(unreal.Vector2D(*alignment))
    slot.set_auto_size(False)


def style_text(widget, wrap, color=TEXT_COLOR, shadow=(0, 0, 0, 0)):
    font = widget.get_editor_property("font")
    font.set_editor_property("size", TEXT_SIZE)
    widget.set_editor_property("font", font)
    widget.set_editor_property("auto_wrap_text", wrap)
    widget.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(*color)))
    widget.set_shadow_color_and_opacity(unreal.LinearColor(*shadow))


def text(blueprint, name, parent, content, wrap, **style):
    widget = make(blueprint, unreal.TextBlock, name, parent)
    widget.set_text(unreal.TextLibrary.make_invariant_text(content))
    style_text(widget, wrap, **style)
    return widget


def lamp_image(blueprint, name, parent, texture, visibility):
    widget = make(blueprint, unreal.Image, name, parent)
    brush = unreal.SlateBrush()
    brush.set_editor_property("resource_object", texture)
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.IMAGE)
    brush.set_editor_property("image_size", vector(*LAMP_SIZE))
    widget.set_brush(brush)
    widget.set_visibility(visibility)
    canvas_place(widget, (1, 0.5), (1, 0.5), LAMP_OFFSETS, (1, 0))
    return widget


def create_or_load_card():
    if unreal.EditorAssetLibrary.does_asset_exist(CARD):
        return unreal.load_asset(CARD)
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.VestigeTargetCardWidget)
    name = CARD.rsplit("/", 1)[1]
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, UI, unreal.WidgetBlueprint, factory)
    if not blueprint:
        fail("Could not create " + CARD)
    return blueprint


def root_of(tree):
    """The tree's root: our own, or the canvas panel the widget blueprint factory starts a new asset with."""
    for name in ROOT_NAMES:
        widget = unreal.find_object(tree, name)
        if widget:
            return widget
    return None


def clear_tree(blueprint, tree):
    root = root_of(tree)
    if root is None:
        return
    if root.get_name() == "CardRoot":
        for child in [root.get_child_at(i) for i in range(root.get_children_count())]:
            if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, child):
                fail("Could not remove " + child.get_name())
        return
    if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, root):
        fail("Could not remove the default root " + root.get_name())


def build_card():
    blueprint = create_or_load_card()
    tree = tree_of(CARD)
    if not tree:
        fail("Missing the widget tree of " + CARD)
    frame_texture = load_texture("T_HUD_StatusFrame")
    bezel_texture = load_texture("T_HUD_FrameLampBezel")
    glow_texture = load_texture("T_HUD_FrameLampGlow")
    meter = unreal.load_asset(METER)
    if not meter:
        fail("Missing " + METER + ". Run SetUpHudGrowthMeter.py first.")
    blueprint.modify()
    clear_tree(blueprint, tree)

    root = unreal.find_object(tree, "CardRoot")
    if root is None:
        root = make(blueprint, unreal.CanvasPanel, "CardRoot", None)

    frame = make(blueprint, unreal.Image, "TargetFrame", root)
    frame.set_brush_from_texture(frame_texture, False)
    frame_brush = frame.get_editor_property("brush")
    frame_brush.set_editor_property("margin", unreal.Margin(*FRAME_MARGIN))
    frame_brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    frame.set_brush(frame_brush)
    canvas_place(frame, (0, 0), (1, 1), (0, 0, 0, 0))

    lines = make(blueprint, unreal.VerticalBox, "TargetLines", root)
    canvas_place(lines, (0, 0), (1, 1), LINES_OFFSETS)
    text(blueprint, "TargetNameText", lines, "", True)
    text(blueprint, "TargetDetailsText", lines, "", True)
    growth = make(blueprint, meter.generated_class(), "GrowthMeter", lines)
    growth.slot.set_padding(unreal.Margin(0, METER_PADDING_ABOVE, 0, 0))
    growth.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    water = text(blueprint, "WaterText", lines, "", False)
    water.set_visibility(unreal.SlateVisibility.COLLAPSED)
    contamination = text(blueprint, "TileText", lines, "", True)
    contamination.set_visibility(unreal.SlateVisibility.COLLAPSED)
    prompt_box = make(blueprint, unreal.Border, "PromptBox", lines)
    prompt_box.set_brush_color(unreal.LinearColor(*PROMPT_BACKDROP))
    prompt_box.set_padding(unreal.Margin(*PROMPT_PADDING))
    prompt_box.set_visibility(unreal.SlateVisibility.COLLAPSED)
    text(blueprint, "PromptText", prompt_box, "", False, color=(1, 1, 1, 1), shadow=(0, 0, 0, 1))

    lamp_image(blueprint, "TargetFrameLampBezel", root, bezel_texture, unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    lamp_image(blueprint, "TargetFrameLampGlow", root, glow_texture, unreal.SlateVisibility.COLLAPSED)

    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)
    return blueprint


def swap_into_hud(card_blueprint):
    hud = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    if not hud or not tree:
        fail("Missing " + HUD)
    canvas = unreal.find_object(tree, "HudCompositionRoot")
    if not canvas:
        fail("Missing HudCompositionRoot in " + HUD)
    hud.modify()
    old = unreal.find_object(tree, "TargetCard")
    if isinstance(old, unreal.CanvasPanel):
        old_slot = old.slot
        anchors = old_slot.get_anchors()
        offsets = old_slot.get_offsets()
        alignment = old_slot.get_alignment()
        if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(hud, old):
            fail("Could not remove the old target card")
        card = make(hud, card_blueprint.generated_class(), "TargetCard", canvas)
        card.slot.set_anchors(anchors)
        card.slot.set_offsets(offsets)
        card.slot.set_alignment(alignment)
        card.slot.set_auto_size(False)
    elif old is None or not isinstance(old, unreal.VestigeTargetCardWidget):
        fail("TargetCard in " + HUD + " is neither the old canvas nor a target card widget.")
    else:
        card = old
    card.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    prompt_box = unreal.find_object(tree, "PromptBox")
    if prompt_box and not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(hud, prompt_box):
        fail("Could not remove the old prompt box")
    compile_checked(hud)
    Shared.save(hud, log, fail)


def dump(widget, depth=0):
    log("  " * depth + "{0} ({1})".format(widget.get_name(), widget.get_class().get_name()))
    if isinstance(widget, unreal.PanelWidget):
        for index in range(widget.get_children_count()):
            dump(widget.get_child_at(index), depth + 1)
    elif isinstance(widget, (unreal.Border, unreal.SizeBox)) and widget.get_content():
        dump(widget.get_content(), depth + 1)


def main():
    blueprint = build_card()
    dump(root_of(tree_of(CARD)))
    swap_into_hud(blueprint)
    log("Target card saved and placed.")


main()
