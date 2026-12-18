# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build the concept's hotbar after building VestigeEditor: the slot tiles, the tray with its tabs, and its place in WBP_Hud.

This script only loads the textures SetUpHudArt.py imported; it never imports or changes one.
It states WBP_Hotbar's whole tree (it removes the old root and builds the tree again, so a second run gives the same tree and
the log lists it): the frame, the row of slots, the tab above the frame with the held item's name and the use key, the bag tab
and, for a gamepad, the two step key caps. It gives WBP_ItemSlot the well (T_HUD_SlotWell) and the selection ring
(T_HUD_SlotSelection), clears the plain frame colour, puts Hotbar directly in WBP_Hud's canvas at bottom centre (the old tray
goes), and moves WBP_Bag's hotbar row clear of the ring.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash, with the editor closed.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
HUD = UI + "/WBP_Hud"
HOTBAR = UI + "/WBP_Hotbar"
ITEM_SLOT = UI + "/WBP_ItemSlot"
BAG = UI + "/WBP_Bag"
TEXTURES = UI + "/HUD"

# Sizes in layout units. The frame texture is 828 x 128 and drawn at that size; the slots are 76 (WBP_ItemSlot's root).
FRAME_SIZE = (828, 128)
TAB_TEXTURE_SIZE = (256, 56)
TAB_MARGIN = (0.16, 0.35, 0.16, 0.35)
TAB_PADDING = (36, 6, 36, 10)
# How far the tabs' bottom edges sit above the frame's bottom: they overlap the frame's top rim a little.
TAB_BOTTOM = FRAME_SIZE[1] - 12
# The tab stops widening here, so it never reaches the bag tab (about 160 wide, 56 from the right edge): the name's room.
HELD_NAME_MAX_WIDTH = 280
KEY_CAP_TEXTURE_SIZE = (32, 28)
KEY_CAP_MARGIN = (0.3, 0.3, 0.3, 0.3)
KEY_CAP_PADDING = (7, 1, 7, 1)
STEP_KEYS_LEFT = 64
BAG_TAB_RIGHT = 56
NAME_TEXT_SIZE = 18
KEY_TEXT_SIZE = 14
TEXT_COLOR = (0.055, 0.04, 0.025, 1)
# The ring's glow reaches 6 units past the 76-unit slot on each side (176 / 152 * 76 = 88).
RING_SIZE = 88
RING_OUTSET = 6
WELL_CONTENT_PADDING = 6
FRAME_THICKNESS = 2
FRAME_CORNER_RADIUS = 15
BAG_ROW_TOP_PADDING = 12
HOTBAR_BOTTOM_MARGIN = 36


def log(message):
    Shared.log("SetUpHudHotbar", message)


def fail(message):
    Shared.fail("SetUpHudHotbar", message)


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


def box_brush(texture, texture_size, margin):
    """A nine-slice brush drawn at the texture's own size: the margins are fractions of it."""
    result = unreal.SlateBrush()
    result.set_editor_property("resource_object", texture)
    result.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    result.set_editor_property("margin", unreal.Margin(*margin))
    result.set_editor_property("image_size", vector(*texture_size))
    return result


def rounded_brush(radius):
    """A plain rounded fill, tinted by the border's colour."""
    result = unreal.SlateBrush()
    result.set_editor_property("draw_as", unreal.SlateBrushDrawType.ROUNDED_BOX)
    outline = result.get_editor_property("outline_settings")
    outline.set_editor_property("corner_radii", unreal.Vector4(radius, radius, radius, radius))
    outline.set_editor_property("rounding_type", unreal.SlateBrushRoundingType.FIXED_RADIUS)
    result.set_editor_property("outline_settings", outline)
    return result


def style_text(widget, size, wrap=False, justification=unreal.TextJustify.LEFT):
    font = widget.get_editor_property("font")
    font.set_editor_property("size", size)
    widget.set_editor_property("font", font)
    widget.set_editor_property("auto_wrap_text", wrap)
    widget.set_editor_property("justification", justification)
    widget.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(*TEXT_COLOR)))
    widget.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0))


def text(blueprint, name, parent, content, size, wrap=False, justification=unreal.TextJustify.LEFT):
    widget = make(blueprint, unreal.TextBlock, name, parent)
    widget.set_text(unreal.TextLibrary.make_invariant_text(content))
    style_text(widget, size, wrap, justification)
    return widget


def key_cap(blueprint, cap_name, text_name, parent, key_texture):
    """A cream cap with its key text on it; returns the cap and the text."""
    cap = make(blueprint, unreal.Border, cap_name, parent)
    cap.set_brush(box_brush(key_texture, KEY_CAP_TEXTURE_SIZE, KEY_CAP_MARGIN))
    cap.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    cap.set_padding(unreal.Margin(*KEY_CAP_PADDING))
    cap.set_visibility(unreal.SlateVisibility.COLLAPSED)
    key = text(blueprint, text_name, cap, "", KEY_TEXT_SIZE, False, unreal.TextJustify.CENTER)
    key.set_visibility(unreal.SlateVisibility.COLLAPSED)
    return cap, key


def tab(blueprint, name, parent, tab_texture):
    result = make(blueprint, unreal.Border, name, parent)
    result.set_brush(box_brush(tab_texture, TAB_TEXTURE_SIZE, TAB_MARGIN))
    result.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    result.set_padding(unreal.Margin(*TAB_PADDING))
    result.set_visibility(unreal.SlateVisibility.COLLAPSED)
    return result


def align(slot, horizontal, vertical, padding=(0, 0, 0, 0)):
    slot.set_horizontal_alignment(horizontal)
    slot.set_vertical_alignment(vertical)
    slot.set_padding(unreal.Margin(*padding))


def build_hotbar():
    blueprint = unreal.load_asset(HOTBAR)
    tree = tree_of(HOTBAR)
    if not blueprint or not tree:
        fail("Missing " + HOTBAR)
    tab_texture = load_texture("T_HUD_Tab")
    key_texture = load_texture("T_HUD_KeyCap")
    frame_texture = load_texture("T_HUD_HotbarFrame")
    blueprint.modify()

    # The old tree goes entirely (its root holds the lamp images), and the new one is stated from its root.
    for old_root in ("HotbarLampRoot", "HotbarRoot"):
        widget = unreal.find_object(tree, old_root)
        if widget and not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, widget):
            fail("Could not remove the old root " + old_root)

    root = make(blueprint, unreal.Overlay, "HotbarRoot", None)

    frame_box = make(blueprint, unreal.SizeBox, "FrameSize", root)
    frame_box.set_width_override(FRAME_SIZE[0])
    frame_box.set_height_override(FRAME_SIZE[1])
    align(frame_box.slot, unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_BOTTOM)
    layers = make(blueprint, unreal.Overlay, "FrameLayers", frame_box)
    frame = make(blueprint, unreal.Image, "HotbarFrame", layers)
    frame.set_brush(box_brush(frame_texture, FRAME_SIZE, (0.09, 0.30, 0.09, 0.30)))
    align(frame.slot, unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_FILL)
    row = make(blueprint, unreal.HorizontalBox, "Row", layers)
    align(row.slot, unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_CENTER)
    slot_row = make(blueprint, unreal.HorizontalBox, "SlotRow", row)
    align(slot_row.slot, unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_CENTER)

    # LB and RB, a pair of caps above the frame's left end (gamepad only).
    step_keys = make(blueprint, unreal.HorizontalBox, "StepKeyCaps", root)
    step_keys.set_visibility(unreal.SlateVisibility.COLLAPSED)
    align(step_keys.slot, unreal.HorizontalAlignment.H_ALIGN_LEFT, unreal.VerticalAlignment.V_ALIGN_BOTTOM,
          (STEP_KEYS_LEFT, 0, 0, TAB_BOTTOM))
    previous_cap, _ = key_cap(blueprint, "PreviousKeyCap", "PreviousKeyText", step_keys, key_texture)
    next_cap, _ = key_cap(blueprint, "NextKeyCap", "NextKeyText", step_keys, key_texture)
    next_cap.slot.set_padding(unreal.Margin(4, 0, 0, 0))
    previous_cap.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    next_cap.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)

    # The held item's tab, rising from the middle of the frame's top edge. It widens to fit and grows upward when the label wraps.
    held_tab = tab(blueprint, "HeldTab", root, tab_texture)
    align(held_tab.slot, unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_BOTTOM, (0, 0, 0, TAB_BOTTOM))
    held_row = make(blueprint, unreal.HorizontalBox, "HeldRow", held_tab)
    use_cap, _ = key_cap(blueprint, "UseKeyCap", "UseKeyText", held_row, key_texture)
    use_cap.slot.set_padding(unreal.Margin(0, 0, 8, 0))
    use_cap.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    name_box = make(blueprint, unreal.SizeBox, "HeldNameBox", held_row)
    name_box.set_max_desired_width(HELD_NAME_MAX_WIDTH)
    name_box.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    # Wrapped at a fixed width, not auto-wrapped: auto-wrap keeps the width of the last layout, so a long name after a short one wrapped to many lines.
    held_text = text(blueprint, "ItemInHandText", name_box, "", NAME_TEXT_SIZE, False, unreal.TextJustify.CENTER)
    held_text.set_editor_property("wrap_text_at", float(HELD_NAME_MAX_WIDTH))
    held_text.set_visibility(unreal.SlateVisibility.COLLAPSED)

    # The bag tab at the right of the top edge.
    bag_tab = tab(blueprint, "BagTab", root, tab_texture)
    align(bag_tab.slot, unreal.HorizontalAlignment.H_ALIGN_RIGHT, unreal.VerticalAlignment.V_ALIGN_BOTTOM,
          (0, 0, BAG_TAB_RIGHT, TAB_BOTTOM))
    bag_row = make(blueprint, unreal.HorizontalBox, "BagRow", bag_tab)
    bag_cap, _ = key_cap(blueprint, "BagKeyCap", "BagKeyText", bag_row, key_texture)
    bag_cap.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    bag_cap.slot.set_padding(unreal.Margin(0, 0, 6, 0))
    bag_cap.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    bag_label = text(blueprint, "BagLabel", bag_row, "Bag", NAME_TEXT_SIZE)
    bag_label.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    # Keyed text, so it is gathered for translation (a string set from Python is invariant).
    if not unreal.TextLibrary.edit_text_property_source_string(bag_label, "Text", "Bag"):
        fail("Can't set the bag tab's label.")

    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)
    return blueprint


def build_item_slot():
    blueprint = unreal.load_asset(ITEM_SLOT)
    tree = tree_of(ITEM_SLOT)
    if not blueprint or not tree:
        fail("Missing " + ITEM_SLOT)
    well = load_texture("T_HUD_SlotWell")
    ring_texture = load_texture("T_HUD_SlotSelection")
    frame = unreal.find_object(tree, "Frame")
    panel = unreal.find_object(tree, "Panel")
    if not frame or not panel:
        fail("Missing the slot's Frame or Panel.")
    blueprint.modify()

    # The well is the tile: a dark warm panel with a cream and brass rim, the content kept inside the rim.
    # Square like the slot, so the texture is drawn whole: a nine-slice drew stray bars at the edges' middles.
    well_brush = box_brush(well, (152, 152), (0, 0, 0, 0))
    well_brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.IMAGE)
    panel.set_brush(well_brush)
    panel.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    panel.set_padding(unreal.Margin(*(WELL_CONTENT_PADDING,) * 4))

    # The frame shows only for a picked or focused slot: rounded like the well, and clear until then.
    frame.set_brush(rounded_brush(FRAME_CORNER_RADIUS))
    frame.set_brush_color(unreal.LinearColor(0, 0, 0, 0))

    layers = unreal.find_object(tree, "Layers")
    if not layers:
        fail("Missing the slot's Layers.")
    if not unreal.find_object(tree, "SelectionRing"):
        # The ring is wider than the slot, so it goes in Layers (inside the frame and the well's padding) with a negative padding
        # that takes it out to RING_SIZE.
        ring = make(blueprint, unreal.Image, "SelectionRing", layers)
        ring_brush = unreal.SlateBrush()
        ring_brush.set_editor_property("resource_object", ring_texture)
        ring_brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.IMAGE)
        ring_brush.set_editor_property("image_size", vector(RING_SIZE, RING_SIZE))
        ring.set_brush(ring_brush)
        ring.set_visibility(unreal.SlateVisibility.COLLAPSED)
        outset = RING_OUTSET + FRAME_THICKNESS + WELL_CONTENT_PADDING
        align(ring.slot, unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_FILL, (-outset,) * 4)

    compile_checked(blueprint)
    defaults = unreal.get_default_object(blueprint.generated_class())
    defaults.modify()
    defaults.set_editor_property("frame_color", unreal.SlateColor(unreal.LinearColor(0, 0, 0, 0)))
    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)


def place_in_hud():
    hud = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    if not hud or not tree:
        fail("Missing " + HUD)
    hotbar = unreal.find_object(tree, "Hotbar")
    canvas = unreal.find_object(tree, "HudCompositionRoot")
    if not hotbar or not canvas:
        fail("Missing Hotbar or HudCompositionRoot in " + HUD)
    hud.modify()
    old_tray = unreal.find_object(tree, "HotbarTraySize")
    if old_tray:
        canvas.add_child_to_canvas(hotbar)
    slot = hotbar.slot
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0.5, 1), maximum=unreal.Vector2D(0.5, 1)))
    slot.set_alignment(unreal.Vector2D(0.5, 1))
    slot.set_auto_size(True)
    slot.set_offsets(unreal.Margin(0, -HOTBAR_BOTTOM_MARGIN, 0, 0))
    if old_tray and not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(hud, old_tray):
        fail("Could not remove the old hotbar tray.")
    compile_checked(hud)
    Shared.save(hud, log, fail)


def place_in_bag():
    bag = unreal.load_asset(BAG)
    tree = tree_of(BAG)
    row = unreal.find_object(tree, "HotbarRow") if tree else None
    if not bag or not row:
        fail("Missing the bag's HotbarRow.")
    bag.modify()
    # The selected slot's ring reaches past the tile, so the row keeps clear of the grid above it.
    row.slot.set_padding(unreal.Margin(0, BAG_ROW_TOP_PADDING, 0, 0))
    compile_checked(bag)
    Shared.save(bag, log, fail)


def dump(widget, depth=0):
    log("  " * depth + "{0} ({1})".format(widget.get_name(), widget.get_class().get_name()))
    if isinstance(widget, unreal.PanelWidget):
        for index in range(widget.get_children_count()):
            dump(widget.get_child_at(index), depth + 1)
    elif isinstance(widget, (unreal.Border, unreal.SizeBox)) and widget.get_content():
        dump(widget.get_content(), depth + 1)


def main():
    build_item_slot()
    hotbar = build_hotbar()
    tree = tree_of(HOTBAR)
    dump(unreal.find_object(tree, "HotbarRoot"))
    place_in_hud()
    place_in_bag()
    log("Hotbar saved and placed.")


main()
