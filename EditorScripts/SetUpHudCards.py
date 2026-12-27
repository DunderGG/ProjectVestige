# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Author the HUD's card layout in WBP_Hud, after SetUpHudTargetCard.py. Run with the editor closed.

This script only loads the textures SetUpHudArt.py imported; it never imports or changes one. It states the cards' and the
hotbar's place in WBP_Hud, so the C++ holds none of it: it moves the named parts (the status texts, the stamina meter and lamps,
the vignette, the target card and the hotbar) out of the old containers, removes the containers and builds them again, so a
second run gives the same tree (the log lists it). The tree under HudCompositionRoot:

- StatusCardSize, a SizeBox 416 wide with a minimum height of 176 on a point anchor at the lower left, 24 units in from both
  edges and growing upward. Inside it StatusCard (an overlay: T_HUD_CardFrame nine-sliced as a border, the lamp images over it)
  and, inside the border, the green corner plate at the lower right (decoration, under the text), the picture column in about
  the left third (30% of the content: the clock's pill, ClockPill with ClockText, on top, and the zone vignette under it, its
  ScaleBox keeping its proportions) and the status lines in the rest: the date (it wraps, so a long translation takes two
  lines), a rule, stamina and its meter, one wrapping row for the "No stamina" and "Exhausted" lines (no space when neither
  shows), a rule, the money line. This script is the one that places the vignette and the pill; the C++ only loads the picture
  and sets the date and clock texts. ClockText is made here on each run (it isn't in PARTS), so run this script before the
  build that adds its binding.
- TargetCardSize, the same SizeBox at the lower right, holding the TargetCard widget (WBP_TargetCard).
- HotbarSize, a SizeBox of the tray's size (828 wide and 190 high, which holds the tab with two lines) at the bottom centre, 24
  units up, holding the Hotbar widget. The C++ reads the tray's height from it.

It also states the stamina lamp's two images (T_HUD_FrameLampBezel and T_HUD_FrameLampGlow) and re-creates the StaminaPulse
animation on StaminaLight with its current timing. It removes the old key hints box (ActionHints, ActionHintsPanel and
KeyHintsText) if the tree still has it. No text is set here: the texts are the ones the widgets already have.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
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
TEXTURES = UI + "/HUD"

# Layout units. Both cards are about 16% of the viewport tall and a quarter of it wide at the reference sizes.
CARD_WIDTH = 416
CARD_MIN_HEIGHT = 176
CARD_MARGIN = 24
HOTBAR_SIZE = (828, 190)
HOTBAR_BOTTOM_MARGIN = 24
# The frame texture is 448 x 192 and drawn at that size; its corners (with the screws, which reach about 46 units in) stay whole.
# The content keeps the small rim top and bottom. It starts at the lamp's inner edge on the left and, as this card has no lamp
# on the right, only just clear of the screws there, so the text column is about 225 units wide:
# "Stamina 100 / 100" stays on one line at both reference sizes.
FRAME_TEXTURE_SIZE = (448, 192)
FRAME_MARGIN = (0.10, 0.20, 0.10, 0.20)
CONTENT_PADDING = (46, 22, 32, 22)
# T_HUD_CornerPlate is drawn for the lower left corner, so the status card mirrors it. The frame's rim ends 16 units in from its edges,
# and at that place the plate covers the frame's own corner screw.
PLATE_SIZE = (38, 44)
PLATE_INSET = 16
VIGNETTE_WEIGHT = 0.30
LINES_WEIGHT = 0.70
# The clearance beside the coins: at least 8 physical pixels at 1280x800 (a UI scale of about 0.72), so 12 units.
LINES_LEFT_PADDING = 12
WARNING_GAP = 8
# The vignette's drawn size only gives its proportions (304 x 288) to the ScaleBox, which scales it to the slot.
VIGNETTE_PROPORTIONS = (38, 36)
RULE_TEXTURE_SIZE = (256, 4)
RULE_PADDING = (0, 2, 0, 4)
# The rule over the coins is level with the corner plate's top, so it ends this much earlier than the other one.
MONEY_RULE_RIGHT_PADDING = 12
# The meter's textures are 32 x 12 nine-slice layers painted at 1 texel per unit; the caps are 6 texels wide.
METER_HEIGHT = 12
METER_TEXTURE_WIDTH = 32
METER_CAP_WIDTH = 6
METER_PADDING = (0, 4, 0, 2)
# The fill is a plain rounded box in this colour. The meter's own FillColorAndOpacity multiplies it, so the script sets that to white.
METER_FILL_COLOR = (0.90, 0.50, 0.08, 1)
METER_EMPTY_TINT = (0.12, 0.09, 0.05, 0.55)
# The lamp: 36 wide and 92 high, centred on the card's outer edge, 12 units in.
LAMP_SIZE = (36, 92)
LAMP_EDGE_PADDING = 12
# One cycle of the pulse, which the C++ loops while stamina is zero.
PULSE_SECONDS = 2.0
PULSE_LOWEST_OPACITY = 0.1
# The clock's pill: T_HUD_ClockPill (152 x 64) at its 2x size. The padding around the 62-wide clock keeps it unstretched.
PILL_SIZE = (76, 32)
PILL_PADDING = (7, 2, 7, 2)
PILL_GAP_BELOW = 2
CLOCK_COLOR = (1.0, 0.55, 0.16, 1.0)
DATE_RIGHT_PADDING = 18
HOLDER = "CardPartsHolder"
PARTS = ("StatusText", "StaminaText", "StaminaMeter", "StaminaWarningText", "ExhaustedText", "MoneyLine", "ZoneVignette",
         "StaminaLens", "StaminaLight", "TargetCard", "Hotbar")
# The key hints box, removed: the hotbar's use key, the bag tab and the prompt at the target show its keys.
HINTS_BOX_PARTS = ("KeyHintsText", "ActionHintsPanel", "ActionHints")
CONTAINERS = ("StatusCardSize", "StatusCard", "StaminaWarnings", "TargetCardSize", "HotbarSize")


def log(message):
    Shared.log("SetUpHudCards", message)


def fail(message):
    Shared.fail("SetUpHudCards", message)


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


def brush(texture, size, draw_as=unreal.SlateBrushDrawType.IMAGE, margin=None, tint=None):
    result = unreal.SlateBrush()
    result.set_editor_property("resource_object", texture)
    result.set_editor_property("draw_as", draw_as)
    result.set_editor_property("image_size", vector(*size))
    if margin:
        result.set_editor_property("margin", unreal.Margin(*margin))
    if tint:
        result.set_editor_property("tint_color", unreal.SlateColor(unreal.LinearColor(*tint)))
    return result


def card_brush():
    """The cards' frame, nine-sliced, for the status card and the bag's panel."""
    return brush(load_texture("T_HUD_CardFrame"), FRAME_TEXTURE_SIZE, unreal.SlateBrushDrawType.BOX, FRAME_MARGIN)


def canvas_place(widget, anchor, offsets, alignment):
    """A point anchor: the offsets are the position and, as the slot is auto sized, nothing else."""
    slot = widget.slot
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(*anchor), maximum=unreal.Vector2D(*anchor)))
    slot.set_offsets(unreal.Margin(*offsets))
    slot.set_alignment(unreal.Vector2D(*alignment))
    slot.set_auto_size(True)


def fill_slot(slot):
    slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)


def card_size_box(blueprint, name, canvas):
    box = make(blueprint, unreal.SizeBox, name, canvas)
    box.set_width_override(CARD_WIDTH)
    box.set_min_desired_height(CARD_MIN_HEIGHT)
    return box


def release_parts(blueprint, tree, canvas):
    """Moves the named parts into a holder, so removing the old containers leaves them in the tree."""
    holder = unreal.find_object(tree, HOLDER) or make(blueprint, unreal.VerticalBox, HOLDER, canvas)
    parts = {}
    for name in PARTS:
        widget = unreal.find_object(tree, name)
        if not widget:
            fail("Missing {0} in {1}. Nothing was changed.".format(name, HUD))
        holder.add_child_to_vertical_box(widget)
        parts[name] = widget
    for name in CONTAINERS:
        widget = unreal.find_object(tree, name)
        if widget and not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, widget):
            fail("Could not remove the old " + name)
    return holder, parts


def lamp(widget, texture, edge_alignment):
    widget.set_brush(brush(texture, LAMP_SIZE))
    slot = widget.slot
    slot.set_horizontal_alignment(edge_alignment)
    slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    slot.set_padding(unreal.Margin(LAMP_EDGE_PADDING, 0, 0, 0))


def corner_plate(blueprint, parent, texture):
    """The enamel plate over the frame's lower right corner. It is bottom aligned, so it stays in the corner when the card grows."""
    widget = make(blueprint, unreal.Image, "StatusCornerPlate", parent)
    plate_brush = brush(texture, PLATE_SIZE)
    plate_brush.set_editor_property("mirroring", unreal.SlateBrushMirrorType.HORIZONTAL)
    widget.set_brush(plate_brush)
    widget.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    widget.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_RIGHT)
    widget.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_BOTTOM)
    widget.slot.set_padding(unreal.Margin(0, 0, PLATE_INSET, PLATE_INSET))


def rule(blueprint, name, parent, texture):
    widget = make(blueprint, unreal.Image, name, parent)
    widget.set_brush(brush(texture, RULE_TEXTURE_SIZE))
    widget.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    widget.slot.set_padding(unreal.Margin(*RULE_PADDING))
    return widget


def meter_brush(texture, tint):
    margin = (METER_CAP_WIDTH / METER_TEXTURE_WIDTH, 0, METER_CAP_WIDTH / METER_TEXTURE_WIDTH, 0)
    return brush(texture, (4, METER_HEIGHT), unreal.SlateBrushDrawType.BOX, margin, tint)


def meter_fill_brush():
    result = brush(None, (4, METER_HEIGHT), unreal.SlateBrushDrawType.ROUNDED_BOX, None, METER_FILL_COLOR)
    outline = unreal.SlateBrushOutlineSettings()
    outline.set_editor_property("rounding_type", unreal.SlateBrushRoundingType.HALF_HEIGHT_RADIUS)
    result.set_editor_property("outline_settings", outline)
    return result


def build_clock_pill(blueprint, column, date_text, texture):
    """The clock in its pill at the top of the picture column. ClockText is made here, with the date's font, on each run."""
    pill = make(blueprint, unreal.Border, "ClockPill", column)
    pill.set_brush(brush(texture, PILL_SIZE))
    pill.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    pill.set_padding(unreal.Margin(*PILL_PADDING))
    pill.slot.set_size(unreal.SlateChildSize(1.0, unreal.SlateSizeRule.AUTOMATIC))
    pill.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)
    pill.slot.set_padding(unreal.Margin(0, 0, 0, PILL_GAP_BELOW))
    clock = make(blueprint, unreal.TextBlock, "ClockText", pill)
    clock.set_font(date_text.get_editor_property("font"))
    clock.set_auto_wrap_text(False)
    clock.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(*CLOCK_COLOR)))
    clock.set_text(unreal.TextLibrary.make_invariant_text("06:40"))


def build_status_card(blueprint, canvas, parts):
    frame_brush = card_brush()
    rule_texture = load_texture("T_HUD_Rule")
    bezel_texture = load_texture("T_HUD_FrameLampBezel")
    glow_texture = load_texture("T_HUD_FrameLampGlow")
    track_texture = load_texture("T_HUD_MeterTrack")

    size = card_size_box(blueprint, "StatusCardSize", canvas)
    canvas_place(size, (0, 1), (CARD_MARGIN, -CARD_MARGIN, 0, 0), (0, 1))
    card = make(blueprint, unreal.Overlay, "StatusCard", size)

    # A border, not an image: its desired size is its content's, so the card grows upward with a longer translation.
    frame = make(blueprint, unreal.Border, "StatusFrame", card)
    frame.set_brush(frame_brush)
    frame.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    frame.set_padding(unreal.Margin(0, 0, 0, 0))
    fill_slot(frame.slot)
    # The plate is under the content, so a text is never hidden by it; the content has the padding, the plate its own inset.
    layers = make(blueprint, unreal.Overlay, "StatusLayers", frame)
    fill_slot(layers.slot)
    corner_plate(blueprint, layers, load_texture("T_HUD_CornerPlate"))
    content = make(blueprint, unreal.HorizontalBox, "StatusContent", layers)
    content.slot.set_padding(unreal.Margin(*CONTENT_PADDING))
    fill_slot(content.slot)

    # The picture column, 30% of the inner width: the clock's pill on top, the vignette under it keeping its proportions.
    column = make(blueprint, unreal.VerticalBox, "PictureColumn", content)
    column.slot.set_size(unreal.SlateChildSize(VIGNETTE_WEIGHT, unreal.SlateSizeRule.FILL))
    fill_slot(column.slot)
    build_clock_pill(blueprint, column, parts["StatusText"], load_texture("T_HUD_ClockPill"))
    scale = make(blueprint, unreal.ScaleBox, "VignetteScale", column)
    scale.set_stretch(unreal.Stretch.SCALE_TO_FIT)
    scale.slot.set_size(unreal.SlateChildSize(1.0, unreal.SlateSizeRule.FILL))
    fill_slot(scale.slot)
    vignette = parts["ZoneVignette"]
    scale.set_content(vignette)
    vignette.set_brush(brush(None, VIGNETTE_PROPORTIONS))
    vignette.set_visibility(unreal.SlateVisibility.COLLAPSED)

    lines = make(blueprint, unreal.VerticalBox, "HudStatusLines", content)
    lines.slot.set_size(unreal.SlateChildSize(LINES_WEIGHT, unreal.SlateSizeRule.FILL))
    lines.slot.set_padding(unreal.Margin(LINES_LEFT_PADDING, 0, 0, 0))
    fill_slot(lines.slot)
    lines.add_child_to_vertical_box(parts["StatusText"])
    # The date wraps to a second line if a translation needs it; the right padding keeps it clear of the screw.
    parts["StatusText"].set_auto_wrap_text(True)
    parts["StatusText"].slot.set_padding(unreal.Margin(0, 0, DATE_RIGHT_PADDING, 0))
    rule(blueprint, "StatusRule", lines, rule_texture)
    lines.add_child_to_vertical_box(parts["StaminaText"])
    meter_size = make(blueprint, unreal.SizeBox, "StaminaMeterSize", lines)
    meter_size.set_height_override(METER_HEIGHT)
    meter_size.slot.set_padding(unreal.Margin(*METER_PADDING))
    meter_size.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    meter = parts["StaminaMeter"]
    meter_size.set_content(meter)
    style = meter.get_editor_property("widget_style")
    style.set_editor_property("background_image", meter_brush(track_texture, METER_EMPTY_TINT))
    style.set_editor_property("fill_image", meter_fill_brush())
    meter.set_editor_property("widget_style", style)
    meter.set_editor_property("fill_color_and_opacity", unreal.LinearColor(1, 1, 1, 1))
    # "No stamina" and "Exhausted" share one row that wraps if a translation needs it; with both collapsed it takes no space.
    warnings = make(blueprint, unreal.WrapBox, "StaminaWarnings", lines)
    warnings.set_inner_slot_padding(unreal.Vector2D(WARNING_GAP, 0))
    warnings.add_child_to_wrap_box(parts["StaminaWarningText"])
    warnings.add_child_to_wrap_box(parts["ExhaustedText"])
    money_rule = rule(blueprint, "MoneyRule", lines, rule_texture)
    money_rule.slot.set_padding(unreal.Margin(RULE_PADDING[0], RULE_PADDING[1], MONEY_RULE_RIGHT_PADDING, RULE_PADDING[3]))
    lines.add_child_to_vertical_box(parts["MoneyLine"])

    # The bezel, then the glow over it, on the card's left edge.
    card.add_child_to_overlay(parts["StaminaLens"])
    lamp(parts["StaminaLens"], bezel_texture, unreal.HorizontalAlignment.H_ALIGN_LEFT)
    card.add_child_to_overlay(parts["StaminaLight"])
    lamp(parts["StaminaLight"], glow_texture, unreal.HorizontalAlignment.H_ALIGN_LEFT)
    parts["StaminaLight"].set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)


def build_target_and_hotbar(blueprint, canvas, parts):
    target = card_size_box(blueprint, "TargetCardSize", canvas)
    canvas_place(target, (1, 1), (-CARD_MARGIN, -CARD_MARGIN, 0, 0), (1, 1))
    target.set_content(parts["TargetCard"])

    tray = make(blueprint, unreal.SizeBox, "HotbarSize", canvas)
    tray.set_width_override(HOTBAR_SIZE[0])
    tray.set_height_override(HOTBAR_SIZE[1])
    canvas_place(tray, (0.5, 1), (0, -HOTBAR_BOTTOM_MARGIN, 0, 0), (0.5, 1))
    tray.set_content(parts["Hotbar"])


def remove_hints_box(blueprint, tree):
    """Removes the old key hints box, the text first, so a second run finds nothing to remove."""
    for name in HINTS_BOX_PARTS:
        widget = unreal.find_object(tree, name)
        if widget and not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, widget):
            fail("Could not remove the old " + name)


def dump(widget, depth=0):
    log("  " * depth + "{0} ({1})".format(widget.get_name(), widget.get_class().get_name()))
    if isinstance(widget, unreal.PanelWidget):
        for index in range(widget.get_children_count()):
            dump(widget.get_child_at(index), depth + 1)
    elif isinstance(widget, (unreal.Border, unreal.SizeBox, unreal.ScaleBox)) and widget.get_content():
        dump(widget.get_content(), depth + 1)


def main():
    blueprint = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    canvas = unreal.find_object(tree, "HudCompositionRoot") if tree else None
    if not blueprint or not canvas:
        fail("Missing " + HUD + " or its HudCompositionRoot.")
    blueprint.modify()
    holder, parts = release_parts(blueprint, tree, canvas)
    build_status_card(blueprint, canvas, parts)
    build_target_and_hotbar(blueprint, canvas, parts)
    remove_hints_box(blueprint, tree)
    if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, holder):
        fail("Could not remove the holder.")
    if not unreal.VestigeWidgetAuthoringLibrary.create_opacity_pulse(
            blueprint, "StaminaPulse", "StaminaLight", PULSE_SECONDS, PULSE_LOWEST_OPACITY):
        fail("Could not create the stamina pulse.")
    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)
    dump(canvas)
    log("Card layout saved.")


if __name__ == "__main__":
    main()
