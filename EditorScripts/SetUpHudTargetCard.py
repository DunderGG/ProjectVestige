# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build WBP_TargetCard and put one in WBP_Hud in place of the old target card, after building VestigeEditor.

This script only loads the textures SetUpHudArt.py imported and WBP_GrowthMeter (SetUpHudGrowthMeter.py); it never imports or
changes one. It creates WBP_TargetCard (parent UVestigeTargetCardWidget) when it is missing and states its whole tree: it
removes what is under CardRoot and builds the tree again, so running it twice gives the same tree (the log lists it). The card
is T_HUD_CardFrame nine-sliced, with the picture (the mound and an icon image) at the left and, beside it, the name over a rule,
the state, the growth meter, the note and the contamination line. Below them, over the card's whole width, are the prompt (a key
cap and a verb, which wraps) and the step hint in the same form. It also sets the card's class defaults: the three Style colours.
The contamination level names are LOCTEXT defaults in C++, so the asset keeps none of its own.
The card is an overlay (CardRoot) with the frame as a border around the content, so its height is its content's and the card grows
upward in its SizeBox when a translation needs more lines; the lamp images sit over the frame's right edge. The green corner plate
(decoration) lies on the frame's lower left corner, under the content.
WBP_Hud keeps its card slot: the old canvas TargetCard (frame, lines, lamps) and the prompt box in the key hints column are
removed and one WBP_TargetCard instance named TargetCard takes the old canvas's slot. Run this before the HUD is compiled
against the C++ that binds TargetCard (the class needs the instance), and with the editor closed:
UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
The run ends with exit code 1 even when it works; "Target card saved and placed." in the log is the sign of success.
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
WATERED_COLOR = (0.015, 0.13, 0.25, 1)
CONTAMINATED_COLOR = (0.28, 0.035, 0.16, 1)
# The frame texture is 448 x 192 and drawn at that size; its corners (with the screws) stay whole.
FRAME_TEXTURE_SIZE = (448, 192)
FRAME_MARGIN = (0.10, 0.20, 0.10, 0.20)
# The frame's corner screws are centred about 40 units in from the left edge and 28 from the top and bottom, about 6 in radius.
# The corner plate reaches 54 in from the left edge. The content starts 8 units right of it, also on a card with no picture, so the
# top and bottom keep the small rim the tallest card needs. Padding: left, top, right (clear of the lamp, 48 in) and bottom.
CONTENT_PADDING = (62, 22, 50, 22)
# T_HUD_CornerPlate, drawn for this corner. The frame's rim ends 16 units in from its edges, and at that place the plate covers the
# frame's own corner screw.
PLATE_SIZE = (38, 44)
PLATE_INSET = 16
PICTURE_SIZE = (76, 76)
MOUND_SIZE = (76, 38)
ICON_SIZE = (56, 56)
ICON_BOTTOM_PADDING = 10
PICTURE_RIGHT_PADDING = 8
RULE_TEXTURE_SIZE = (256, 4)
RULE_PADDING = (0, 2, 0, 4)
KEY_CAP_TEXTURE_SIZE = (32, 28)
KEY_CAP_MARGIN = (0.3, 0.3, 0.3, 0.3)
KEY_CAP_PADDING = (7, 1, 7, 1)
PROMPT_ACTION_LEFT_PADDING = 8
PROMPT_TOP_PADDING = 4
FILL = unreal.SlateChildSize(1.0, unreal.SlateSizeRule.FILL)
# The lamp: 36 wide and 92 high, centred on the right edge, 12 units in.
LAMP_SIZE = (36, 92)
LAMP_EDGE_PADDING = 12
METER_PADDING_ABOVE = 4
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


def style_text(widget, wrap, color=TEXT_COLOR, shadow=(0, 0, 0, 0), size=TEXT_SIZE):
    font = widget.get_editor_property("font")
    font.set_editor_property("size", size)
    widget.set_editor_property("font", font)
    widget.set_editor_property("auto_wrap_text", wrap)
    widget.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(*color)))
    widget.set_shadow_color_and_opacity(unreal.LinearColor(*shadow))


def text(blueprint, name, parent, content, wrap, **style):
    widget = make(blueprint, unreal.TextBlock, name, parent)
    widget.set_text(unreal.TextLibrary.make_invariant_text(content))
    style_text(widget, wrap, **style)
    return widget


def image_brush(texture, size, draw_as=unreal.SlateBrushDrawType.IMAGE, margin=None):
    result = unreal.SlateBrush()
    result.set_editor_property("resource_object", texture)
    result.set_editor_property("draw_as", draw_as)
    result.set_editor_property("image_size", vector(*size))
    if margin:
        result.set_editor_property("margin", unreal.Margin(*margin))
    return result


def lamp_image(blueprint, name, parent, texture, visibility):
    widget = make(blueprint, unreal.Image, name, parent)
    widget.set_brush(image_brush(texture, LAMP_SIZE))
    widget.set_visibility(visibility)
    widget.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_RIGHT)
    widget.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    widget.slot.set_padding(unreal.Margin(0, 0, LAMP_EDGE_PADDING, 0))
    return widget


def corner_plate(blueprint, parent, texture):
    """The enamel plate over the frame's lower left corner. It is bottom aligned, so it stays in the corner when the card grows."""
    widget = make(blueprint, unreal.Image, "TargetCornerPlate", parent)
    widget.set_brush(image_brush(texture, PLATE_SIZE))
    widget.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    widget.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_LEFT)
    widget.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_BOTTOM)
    widget.slot.set_padding(unreal.Margin(PLATE_INSET, 0, 0, PLATE_INSET))


def key_row(blueprint, prefix, parent, key_texture):
    """A hint's row, <prefix>Box: a key cap and what the key does, which wraps in the rest of the row. Collapsed until it has a text."""
    box = make(blueprint, unreal.HorizontalBox, prefix + "Box", parent)
    box.set_visibility(unreal.SlateVisibility.COLLAPSED)
    box.slot.set_padding(unreal.Margin(0, PROMPT_TOP_PADDING, 0, 0))
    key_cap = make(blueprint, unreal.Border, prefix + "KeyCap", box)
    key_cap.set_brush(image_brush(key_texture, KEY_CAP_TEXTURE_SIZE, unreal.SlateBrushDrawType.BOX, KEY_CAP_MARGIN))
    key_cap.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    key_cap.set_padding(unreal.Margin(*KEY_CAP_PADDING))
    key_cap.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    key_text = text(blueprint, prefix + "KeyText", key_cap, "", False)
    key_text.set_editor_property("justification", unreal.TextJustify.CENTER)
    action = text(blueprint, prefix + "ActionText", box, "", True)
    action.slot.set_size(FILL)
    action.slot.set_padding(unreal.Margin(PROMPT_ACTION_LEFT_PADDING, 0, 0, 0))
    action.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)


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
    if root.get_name() == "CardRoot" and isinstance(root, unreal.Overlay):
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
    frame_texture = load_texture("T_HUD_CardFrame")
    bezel_texture = load_texture("T_HUD_FrameLampBezel")
    glow_texture = load_texture("T_HUD_FrameLampGlow")
    mound_texture = load_texture("T_HUD_IconMound")
    rule_texture = load_texture("T_HUD_Rule")
    key_texture = load_texture("T_HUD_KeyCap")
    meter = unreal.load_asset(METER)
    if not meter:
        fail("Missing " + METER + ". Run SetUpHudGrowthMeter.py first.")
    blueprint.modify()
    clear_tree(blueprint, tree)

    root = unreal.find_object(tree, "CardRoot")
    if root is None:
        root = make(blueprint, unreal.Overlay, "CardRoot", None)

    # A border, not an image: its desired size is its content's, so the card grows with its content.
    frame = make(blueprint, unreal.Border, "TargetFrame", root)
    frame.set_brush(image_brush(frame_texture, FRAME_TEXTURE_SIZE, unreal.SlateBrushDrawType.BOX, FRAME_MARGIN))
    frame.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    frame.set_padding(unreal.Margin(0, 0, 0, 0))
    frame.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    frame.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    # The plate is under the content, so a text is never hidden by it; the content has the padding, the plate its own inset.
    card_layers = make(blueprint, unreal.Overlay, "TargetLayers", frame)
    card_layers.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    card_layers.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    corner_plate(blueprint, card_layers, load_texture("T_HUD_CornerPlate"))
    content = make(blueprint, unreal.VerticalBox, "TargetContent", card_layers)
    content.slot.set_padding(unreal.Margin(*CONTENT_PADDING))
    content.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    content.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)

    # The picture and the lines beside it take the height the hints below them leave.
    details = make(blueprint, unreal.HorizontalBox, "TargetDetailsBox", content)
    details.slot.set_size(FILL)

    # The picture: a mound with the icon standing on it. Hidden while the icon loads, collapsed without one (C++ decides).
    picture = make(blueprint, unreal.SizeBox, "PictureBox", details)
    picture.set_width_override(PICTURE_SIZE[0])
    picture.set_height_override(PICTURE_SIZE[1])
    picture.set_visibility(unreal.SlateVisibility.COLLAPSED)
    picture.slot.set_padding(unreal.Margin(0, 0, PICTURE_RIGHT_PADDING, 0))
    picture.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    layers = make(blueprint, unreal.Overlay, "PictureLayers", picture)
    mound = make(blueprint, unreal.Image, "PictureMound", layers)
    mound.set_brush(image_brush(mound_texture, MOUND_SIZE))
    mound.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    mound.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_BOTTOM)
    icon = make(blueprint, unreal.Image, "PictureIcon", layers)
    icon.set_brush(image_brush(None, ICON_SIZE))
    icon.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)
    icon.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_BOTTOM)
    icon.slot.set_padding(unreal.Margin(0, 0, 0, ICON_BOTTOM_PADDING))

    lines = make(blueprint, unreal.VerticalBox, "TargetLines", details)
    lines.slot.set_size(FILL)
    text(blueprint, "TargetNameText", lines, "", True)
    rule = make(blueprint, unreal.Image, "TargetRule", lines)
    rule.set_brush(image_brush(rule_texture, RULE_TEXTURE_SIZE))
    rule.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    rule.slot.set_padding(unreal.Margin(*RULE_PADDING))
    text(blueprint, "TargetDetailsText", lines, "", True)
    growth = make(blueprint, meter.generated_class(), "GrowthMeter", lines)
    growth.slot.set_padding(unreal.Margin(0, METER_PADDING_ABOVE, 0, 0))
    growth.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    text(blueprint, "TargetNoteText", lines, "", True)
    contamination = text(blueprint, "TileText", lines, "", True, color=CONTAMINATED_COLOR)
    contamination.set_visibility(unreal.SlateVisibility.COLLAPSED)

    # The hints, always the last rows, the prompt first. C++ collapses the prompt's cap when the hint has no key.
    key_row(blueprint, "Prompt", content, key_texture)
    key_row(blueprint, "Step", content, key_texture)

    lamp_image(blueprint, "TargetFrameLampBezel", root, bezel_texture, unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    lamp_image(blueprint, "TargetFrameLampGlow", root, glow_texture, unreal.SlateVisibility.HIT_TEST_INVISIBLE)

    compile_checked(blueprint)
    set_style_defaults(blueprint)
    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)
    return blueprint


def set_style_defaults(blueprint):
    """The Style colours as asset values of WBP_TargetCard; the level names go back to the class default (gathered LOCTEXT)."""
    defaults = unreal.get_default_object(blueprint.generated_class())
    defaults.modify()
    defaults.set_editor_property("text_color", unreal.LinearColor(*TEXT_COLOR))
    defaults.set_editor_property("watered_color", unreal.LinearColor(*WATERED_COLOR))
    defaults.set_editor_property("contaminated_color", unreal.LinearColor(*CONTAMINATED_COLOR))
    native = unreal.get_default_object(unreal.VestigeTargetCardWidget)
    defaults.set_editor_property("contamination_level_names", native.get_editor_property("contamination_level_names"))
    log("Style colours set; contamination level names reset to the class default.")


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
