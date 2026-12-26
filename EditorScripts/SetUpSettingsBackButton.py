# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Add the Back button beside Apply in WBP_Settings (Docs/Systems/17-Settings.md). Run after building VestigeEditor.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.

Puts ApplyButton in a horizontal box, ButtonRow, in its old place, and adds BackButton (WBP_SettingButton) at its right. The
screen sets the button's label and click. Safe to run again: it changes nothing when BackButton is there.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared
from EditorScripts import SetUpSettingsUIScale

PREFIX = "SetUpSettingsBackButton"
BUTTON_GAP = 16.0  # between Keep and Revert too


def log(message):
    Shared.log(PREFIX, message)


def fail(message):
    Shared.fail(PREFIX, message)


def take(parent, children):
    """Removes the children from the vertical box parent and returns each with its slot's values."""
    taken = []
    for child in children:
        slot = child.slot
        taken.append((child, slot.get_editor_property("padding"), slot.get_editor_property("size"),
                      slot.get_editor_property("horizontal_alignment"), slot.get_editor_property("vertical_alignment")))
        parent.remove_child(child)
    return taken


def put_back(parent, taken):
    for child, padding, size, horizontal, vertical in taken:
        slot = parent.add_child_to_vertical_box(child)
        slot.set_padding(padding)
        slot.set_size(size)
        slot.set_horizontal_alignment(horizontal)
        slot.set_vertical_alignment(vertical)


def configure():
    blueprint = unreal.load_asset(SetUpSettingsUIScale.SETTINGS)
    tree = unreal.load_object(None, SetUpSettingsUIScale.SETTINGS + ".WBP_Settings:WidgetTree")
    button_class = unreal.EditorAssetLibrary.load_blueprint_class(SetUpSettingsUIScale.BUTTON)
    if not blueprint or not tree or not button_class:
        fail("Missing the settings blueprint, its widget tree or the setting button class.")
    if unreal.find_object(tree, "BackButton"):
        log("The Back button already exists.")
        return

    apply_button = unreal.find_object(tree, "ApplyButton")
    parent = apply_button.get_parent() if apply_button else None
    if not isinstance(parent, unreal.VerticalBox):
        fail("Expected ApplyButton in a vertical box.")
    blueprint.modify()

    def make(cls, name, panel):
        widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(blueprint, cls, name, panel)
        if not widget:
            fail("Could not register " + name)
        return widget

    children = list(parent.get_all_children())
    following = children[children.index(apply_button) + 1:]

    # Registering a widget compiles the blueprint, so both are made before any bound widget leaves the tree.
    row = make(unreal.HorizontalBox, "ButtonRow", parent)
    back_button = make(button_class, "BackButton", row)

    # The buttons keep the padding above them, not the row, so the row takes no room while the confirm hides both.
    top = apply_button.slot.get_editor_property("padding").get_editor_property("top")
    alignment = apply_button.slot.get_editor_property("horizontal_alignment")
    parent.remove_child(apply_button)
    row.remove_child(back_button)
    row.add_child_to_horizontal_box(apply_button).set_padding(unreal.Margin(0, top, 0, 0))
    row.add_child_to_horizontal_box(back_button).set_padding(unreal.Margin(BUTTON_GAP, top, 0, 0))
    row.slot.set_horizontal_alignment(alignment)

    # The new row is last. Putting the widgets that were below Apply back moves them after it.
    put_back(parent, take(parent, following))

    SetUpSettingsUIScale.compile_and_save(blueprint)
    log("The Back button is beside Apply.")


if __name__ == "__main__":
    configure()
