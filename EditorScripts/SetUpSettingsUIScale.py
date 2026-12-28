# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Add the UI scale controls and scrolling to WBP_Settings. Run after building VestigeEditor.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.

The scale's label and slider sit on one border, UIScaleHighlight, which the screen colours as a row while the slider has the
focus. Safe to run again: it saves the asset only when a part is missing or differs.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

SETTINGS = "/Game/Vestige/UI/WBP_Settings"
BUTTON = "/Game/Vestige/UI/WBP_SettingButton"
SCALE_STEP = 1.0 / 9.0

# With the label's and slider's own (8, 4), these give the block a row's inner padding (14, 6) and the gap between two rows.
HIGHLIGHT_PADDING = (6, 2, 6, 2)
HIGHLIGHT_GAP = (0, 2, 0, 2)


def log(message):
    Shared.log("SetUpSettingsUIScale", message)


def fail(message):
    Shared.fail("SetUpSettingsUIScale", message)


def compile_and_save(blueprint):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("Settings blueprint compilation failed: " + status)
    Shared.save(blueprint, log, fail)


def style_panel(tree):
    panel = unreal.find_object(tree, "Panel")
    if not isinstance(panel, unreal.Border):
        fail("Expected the settings panel border.")
    color = panel.get_editor_property("brush_color")
    desired = (0.0, 0.0, 0.0, 0.96)
    if all(abs(actual - wanted) < 0.001 for actual, wanted in zip((color.r, color.g, color.b, color.a), desired)):
        return False
    panel.set_brush_color(unreal.LinearColor(*desired))
    return True


def make(blueprint, cls, name, panel):
    widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(blueprint, cls, name, panel)
    if not widget:
        fail("Could not register " + name)
    return widget


def restore_slot(slot, values):
    slot.set_padding(values[0])
    slot.set_size(values[1])
    slot.set_horizontal_alignment(values[2])
    slot.set_vertical_alignment(values[3])


def slot_values(widget):
    slot = widget.slot
    return (slot.get_editor_property("padding"), slot.get_editor_property("size"),
            slot.get_editor_property("horizontal_alignment"), slot.get_editor_property("vertical_alignment"))


def add_highlight(blueprint, tree):
    """Moves the scale's label and slider onto a border of their own. False when they are on it already."""
    if unreal.find_object(tree, "UIScaleHighlight"):
        return False
    label = unreal.find_object(tree, "UIScaleText")
    slider = unreal.find_object(tree, "UIScaleSlider")
    parent = slider.get_parent()
    if not label or not isinstance(parent, unreal.VerticalBox) or label.get_parent() != parent:
        fail("Expected the UI scale label and slider in one vertical box.")
    children = list(parent.get_all_children())
    moved = [(child, slot_values(child)) for child in (label, slider)]
    following = [(child, slot_values(child)) for child in children[children.index(slider) + 1:]]

    # Registering a widget compiles the blueprint, so both are made before any bound widget leaves the tree.
    highlight = make(blueprint, unreal.Border, "UIScaleHighlight", parent)
    block = make(blueprint, unreal.VerticalBox, "UIScaleBlock", highlight)
    highlight.set_brush_color(unreal.LinearColor(1, 1, 1, 0))  # as a row's; the screen sets the colour
    block.slot.set_padding(unreal.Margin(*HIGHLIGHT_PADDING))  # the slot sets the border's own padding too
    highlight.slot.set_padding(unreal.Margin(*HIGHLIGHT_GAP))

    # The new border is last. Putting the widgets that were below the slider back moves them after it.
    for child, _ in moved + following:
        parent.remove_child(child)
    for child, values in moved:
        restore_slot(block.add_child_to_vertical_box(child), values)
    for child, values in following:
        restore_slot(parent.add_child_to_vertical_box(child), values)
    return True


def configure():
    blueprint = unreal.load_asset(SETTINGS)
    tree = unreal.load_object(None, SETTINGS + ".WBP_Settings:WidgetTree")
    if not blueprint or not tree:
        fail("Missing settings blueprint or widget tree.")
    blueprint.modify()
    panel_changed = style_panel(tree)
    existing_slider = unreal.find_object(tree, "UIScaleSlider")
    if existing_slider:
        if not isinstance(existing_slider, unreal.AnalogSlider):
            fail("Expected an analog UI scale slider.")
        step_changed = abs(existing_slider.get_editor_property("step_size") - SCALE_STEP) > 0.0001
        if step_changed:
            existing_slider.set_step_size(SCALE_STEP)
        highlight_added = add_highlight(blueprint, tree)
        if panel_changed or step_changed or highlight_added:
            compile_and_save(blueprint)
        log("UI scale controls already exist.")
        return

    rows = unreal.find_object(tree, "RowList")
    parent = rows.get_parent() if rows else None
    button_class = unreal.EditorAssetLibrary.load_blueprint_class(BUTTON)
    if not isinstance(parent, unreal.VerticalBox) or not button_class:
        fail("Expected a vertical settings panel and the setting button class.")

    # Register the new panel before moving existing bindings through the tree.
    frame = make(blueprint, unreal.SizeBox, "SettingsScrollFrame", parent)
    frame.set_height_override(500)
    scroll = make(blueprint, unreal.ScrollBox, "SettingsScroll", frame)
    scroll.set_editor_property("scroll_when_focus_changes", unreal.ScrollWhenFocusChanges.INSTANT_SCROLL)
    scroll.set_editor_property("navigation_destination", unreal.DescendantScrollDestination.INTO_VIEW)
    content = make(blueprint, unreal.VerticalBox, "SettingsScrollContent", scroll)

    # Replace the original row-list slot in place and preserve the surrounding slots.
    children = list(parent.get_all_children())
    index = children.index(rows)
    following = [(child, slot_values(child)) for child in children[index + 1:] if child != frame]
    row_slot = slot_values(rows)
    parent.remove_child(rows)
    parent.remove_child(frame)
    for child, _ in following:
        parent.remove_child(child)
    restore_slot(parent.add_child_to_vertical_box(frame), row_slot)
    for child, values in following:
        restore_slot(parent.add_child_to_vertical_box(child), values)
    content.add_child_to_vertical_box(rows)

    label = make(blueprint, unreal.TextBlock, "UIScaleText", content)
    label.set_text(unreal.Text("UI scale: 100%"))
    font = label.get_editor_property("font")
    font.set_editor_property("size", 18)
    label.set_font(font)
    label.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(1, 1, 1, 1)))
    slider = make(blueprint, unreal.AnalogSlider, "UIScaleSlider", content)
    slider.set_editor_property("is_focusable", True)
    slider.set_editor_property("mouse_uses_step", True)
    slider.set_step_size(SCALE_STEP)
    slider.set_slider_handle_color(unreal.LinearColor(0.85, 0.6, 0.15, 1.0))
    reset = make(blueprint, button_class, "ResetUIScaleButton", content)
    for widget in (label, slider, reset):
        widget.slot.set_padding(unreal.Margin(8, 4, 8, 4))
    add_highlight(blueprint, tree)

    compile_and_save(blueprint)
    log("UI scale controls and focus scrolling installed.")


if __name__ == "__main__":
    configure()
