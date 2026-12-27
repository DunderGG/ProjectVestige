# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Draw the bag as a part of the HUD: its slots like the hotbar's, its panel as a card and its bottom row in the hotbar's tray.

Run it after SetUpBag.py, SetUpItemDescriptions.py, SetUpSettings.py (which makes CBS_SettingRow), SetUpHudHotbar.py and
SetUpHudCards.py, with VestigeEditor built and the editor closed. It changes three widgets and no texture:

- WBP_BagSlot gets the button style that draws nothing (CBS_SettingRow). Without a style Common UI leaves the engine's grey
  button, with its padding, around the slot.
- WBP_ItemSlot's focus colour becomes a yellow and its pick colour a green, and the hand's glow dims further over them. The
  yellow shows on the cream card and tray by the frame's dark edge, which SetUpHudHotbar.py makes. Only the bag's slots are ever
  focused or picked.
- WBP_Bag: the parts the C++ binds are kept, and the containers around them are built again, so a second run gives the same tree
  (the log lists it) and saves nothing. Column stands on the hotbar's bottom margin and holds BagPanelSize (as wide as the
  tray), BagPanel (the cards' frame), PanelContent with the title, a rule, the item's detail and description and BagGrid, and
  under it HotbarTray (the tray's frame with HotbarRow in its middle), so the row stands where WBP_Hud draws the hotbar. The dim
  and the hint stay.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared
from EditorScripts import SetUpHudCards as Cards
from EditorScripts import SetUpHudHotbar as Tray

UI = "/Game/Vestige/UI"
BAG = UI + "/WBP_Bag"
BAG_SLOT = UI + "/WBP_BagSlot"
ITEM_SLOT = UI + "/WBP_ItemSlot"
NO_DRAW_STYLE = UI + "/CBS_SettingRow"

# Layout units. The panel is as wide as the tray, and its grid is centred, so the columns line up with the tray's slots.
PANEL_GAP = 8
# Inside the frame's rim. The grid is 9 x (76 + 5) = 729 wide, so 730 are left for it; the texts start at the first slot's edge.
PANEL_PADDING = (49, 22, 49, 22)
TEXT_INSET = 3
TEXT_GAP = 8
TITLE_SIZE = 22
DETAIL_SIZE = 18
DESCRIPTION_SIZE = 16

# sRGB FFD21E for the focus, a brighter take on the aim's yellow. 65B83F for a picked (and raised) stack: the cards' enamel green is
# too dark to tell from the edge.
FOCUSED_COLOR = (1, 0.645, 0.013, 1)
PICKED_COLOR = (0.13, 0.48, 0.05, 1)
# The hand's glow over a focused or picked slot: any stronger, it washes out the frame's dark edge. A quarter, since a float holds it
# exactly and a rerun compares it.
FRAMED_RING_OPACITY = 0.25

HOLDER = "BagPartsHolder"
PARTS = ("TitleText", "DetailBox", "DescriptionBox", "BagGrid", "HotbarRow")
TEXTS = ("DetailText", "DescriptionText")
LOOK_PROPERTIES = (
    "background", "brush", "brush_color", "padding", "width_override", "height_override", "font", "color_and_opacity",
    "shadow_color_and_opacity", "auto_wrap_text", "justification", "visibility", "horizontal_alignment", "vertical_alignment")

FILL = unreal.HorizontalAlignment.H_ALIGN_FILL
CENTER = unreal.HorizontalAlignment.H_ALIGN_CENTER
LEFT = unreal.HorizontalAlignment.H_ALIGN_LEFT
V_FILL = unreal.VerticalAlignment.V_ALIGN_FILL
V_CENTER = unreal.VerticalAlignment.V_ALIGN_CENTER
V_BOTTOM = unreal.VerticalAlignment.V_ALIGN_BOTTOM


def log(message):
    Shared.log("SetUpBagLook", message)


def fail(message):
    Shared.fail("SetUpBagLook", message)


def as_text(value):
    """A value to compare: two equal structs (a colour, a brush) read from the engine are different Python objects."""
    return value.export_text() if isinstance(value, unreal.StructBase) else str(value)


def set_class_defaults(path, values):
    blueprint = Shared.load(path, fail)
    defaults = unreal.get_default_object(blueprint.generated_class())
    changes = [(name, value) for name, value in values if as_text(defaults.get_editor_property(name)) != as_text(value)]
    if not changes:
        log(path + " is as wanted")
        return
    blueprint.modify()
    defaults.modify()
    for name, value in changes:
        defaults.set_editor_property(name, value)
    Cards.compile_checked(blueprint)
    Shared.save(blueprint, log, fail)


def set_slot_looks():
    if not unreal.EditorAssetLibrary.does_asset_exist(NO_DRAW_STYLE):
        fail("Missing " + NO_DRAW_STYLE + ". Run SetUpSettings.py first.")
    set_class_defaults(BAG_SLOT, [("style", unreal.EditorAssetLibrary.load_blueprint_class(NO_DRAW_STYLE))])
    set_class_defaults(ITEM_SLOT, [
        ("focused_frame_color", unreal.SlateColor(unreal.LinearColor(*FOCUSED_COLOR))),
        ("picked_color", unreal.SlateColor(unreal.LinearColor(*PICKED_COLOR))),
        ("framed_ring_opacity", FRAMED_RING_OPACITY),
    ])


def describe(widget):
    """The tree under a widget as text: its order and every property this script sets, to tell whether a run changed anything."""
    lines = [widget.get_name() + " " + widget.get_class().get_name()]
    for target in (widget, widget.slot):
        for name in LOOK_PROPERTIES:
            try:
                lines.append("  {0}={1}".format(name, as_text(target.get_editor_property(name))))
            except Exception:  # This class has no such property.
                continue
    if isinstance(widget, unreal.PanelWidget):
        for index in range(widget.get_children_count()):
            lines += describe(widget.get_child_at(index))
    return lines


def find_parts(tree):
    parts = {name: unreal.find_object(tree, name) for name in PARTS + TEXTS + ("Root", "Column")}
    missing = [name for name, widget in parts.items() if not widget]
    if missing:
        fail("Missing {0} in {1}. Nothing was changed there.".format(", ".join(missing), BAG))
    return parts


def release_parts(blueprint, parts):
    """Moves the kept parts into a holder and removes the containers they were in."""
    holder = Cards.make(blueprint, unreal.VerticalBox, HOLDER, parts["Root"])
    for name in PARTS:
        holder.add_child_to_vertical_box(parts[name])
    if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, parts["Column"]):
        fail("Could not remove the old Column.")
    return holder


def build_panel(blueprint, column, parts):
    size = Cards.make(blueprint, unreal.SizeBox, "BagPanelSize", column)
    size.set_width_override(Tray.FRAME_SIZE[0])
    Tray.align(size.slot, CENTER, V_FILL, (0, 0, 0, PANEL_GAP))
    # A border, not an image: its desired size is its content's, so the panel grows upward with a longer translation.
    panel = Cards.make(blueprint, unreal.Border, "BagPanel", size)
    panel.set_brush(Cards.card_brush())
    panel.set_brush_color(unreal.LinearColor(1, 1, 1, 1))
    panel.set_padding(unreal.Margin(*PANEL_PADDING))
    content = Cards.make(blueprint, unreal.VerticalBox, "PanelContent", panel)

    content.add_child_to_vertical_box(parts["TitleText"])
    Tray.style_text(parts["TitleText"], TITLE_SIZE)
    Tray.align(parts["TitleText"].slot, LEFT, V_FILL, (TEXT_INSET, 0, TEXT_INSET, 0))
    rule = Cards.rule(blueprint, "BagRule", content, Cards.load_texture("T_HUD_Rule"))
    rule.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    rule.slot.set_padding(unreal.Margin(TEXT_INSET, Cards.RULE_PADDING[1], TEXT_INSET, Cards.RULE_PADDING[3]))
    for box, text, size_of_text in (("DetailBox", "DetailText", DETAIL_SIZE), ("DescriptionBox", "DescriptionText", DESCRIPTION_SIZE)):
        content.add_child_to_vertical_box(parts[box])
        Tray.style_text(parts[text], size_of_text, wrap=True)
        Tray.align(parts[box].slot, FILL, V_FILL, (TEXT_INSET, 0, TEXT_INSET, TEXT_GAP))
    content.add_child_to_vertical_box(parts["BagGrid"])
    Tray.align(parts["BagGrid"].slot, CENTER, V_FILL)


def build_tray(blueprint, column, row):
    size = Cards.make(blueprint, unreal.SizeBox, "HotbarTray", column)
    size.set_width_override(Tray.FRAME_SIZE[0])
    size.set_height_override(Tray.FRAME_SIZE[1])
    Tray.align(size.slot, CENTER, V_FILL)
    layers = Cards.make(blueprint, unreal.Overlay, "HotbarTrayLayers", size)
    frame = Cards.make(blueprint, unreal.Image, "HotbarTrayFrame", layers)
    frame.set_brush(Tray.tray_brush())
    frame.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    Tray.align(frame.slot, FILL, V_FILL)
    layers.add_child_to_overlay(row)
    Tray.align(row.slot, CENTER, V_CENTER)


def build_bag():
    blueprint = Shared.load(BAG, fail)
    tree = Cards.tree_of(BAG)
    if not tree:
        fail("Missing the widget tree of " + BAG)
    parts = find_parts(tree)
    before = describe(parts["Root"])
    blueprint.modify()
    holder = release_parts(blueprint, parts)
    column = Cards.make(blueprint, unreal.VerticalBox, "Column", parts["Root"])
    Tray.align(column.slot, CENTER, V_BOTTOM, (0, 0, 0, Cards.HOTBAR_BOTTOM_MARGIN))
    build_panel(blueprint, column, parts)
    build_tray(blueprint, column, parts["HotbarRow"])
    if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, holder):
        fail("Could not remove the holder.")
    Cards.compile_checked(blueprint)
    if describe(parts["Root"]) == before:
        log(BAG + " is as wanted")
    else:
        Shared.save(blueprint, log, fail)
    Cards.dump(parts["Root"])


def main():
    set_slot_looks()
    build_bag()
    log("Bag look done.")


if __name__ == "__main__":
    main()
