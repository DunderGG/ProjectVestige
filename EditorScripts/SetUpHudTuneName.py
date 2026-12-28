# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build WBP_TuneName, the name of the tune that starts, and place one in WBP_Hud, after building VestigeEditor.

This script only loads the note SetUpHudArt.py imported; it never imports or changes a texture. It creates WBP_TuneName (parent
UVestigeTuneNameWidget) when it is missing and states its whole tree: it removes the row and builds it again, so running it twice
gives the same tree (the log lists it). The row is a small note and one line of text with an outline and a shadow, because it stands
against bright sky with no box behind it. The note carries its own rim and shadow, so it takes no tint.
In WBP_Hud it places a size box named TuneNameSize in HudCompositionRoot, on a point anchor at the top right corner, and one instance
named TuneName in it, right-aligned. The C++ reads the box's width and place, and moves it under the compass on a narrow screen.
When it shows, and for how long, are the widget's class defaults (category Style), which this script leaves alone.
Run it with the editor closed: UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"Tune name saved and placed." in the log is the sign of success.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
HUD = UI + "/WBP_Hud"
TUNE_NAME = UI + "/WBP_TuneName"
NOTE = UI + "/HUD/T_HUD_MusicNote"

# Layout units and points.
BOX_WIDTH = 360
MARGIN = 24
TEXT_SIZE = 18
# A warm cream.
TEXT_COLOR = "FFEBC8"
OUTLINE_SIZE = 1
OUTLINE_OPACITY = 0.45
SHADOW_OFFSET = (1, 2)
SHADOW_OPACITY = 0.6
# The texture is 40 x 40, drawn at half its size.
NOTE_SIZE = (20, 20)
NOTE_GAP = 8
# Only seen in the designer.
PREVIEW_TEXT = "Hat on the Fencepost"
# Our own root, or the canvas panel the widget blueprint factory starts a new asset with.
ROOT_NAMES = ("TuneNameRow", "CanvasPanel_0", "CanvasPanel")


def log(message):
    Shared.log("SetUpHudTuneName", message)


def fail(message):
    Shared.fail("SetUpHudTuneName", message)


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


def note_brush(texture):
    result = unreal.SlateBrush()
    result.set_editor_property("resource_object", texture)
    result.set_editor_property("draw_as", unreal.SlateBrushDrawType.IMAGE)
    result.set_editor_property("image_size", vector(*NOTE_SIZE))
    return result


def add_name_text(blueprint, row):
    text = make(blueprint, unreal.TextBlock, "NameText", row)
    # Invariant, so the preview isn't gathered for translation.
    text.set_text(unreal.TextLibrary.make_invariant_text(PREVIEW_TEXT))
    font = text.get_editor_property("font")
    font.set_editor_property("typeface_font_name", "Regular")
    font.set_editor_property("size", TEXT_SIZE)
    outline = unreal.FontOutlineSettings()
    outline.set_editor_property("outline_size", OUTLINE_SIZE)
    outline.set_editor_property("outline_color", unreal.LinearColor(0, 0, 0, OUTLINE_OPACITY))
    font.set_editor_property("outline_settings", outline)
    text.set_editor_property("font", font)
    text.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(*Shared.srgb_to_linear(TEXT_COLOR, fail), 1.0)))
    text.set_shadow_offset(unreal.Vector2D(*SHADOW_OFFSET))
    text.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, SHADOW_OPACITY))
    text.slot.set_padding(unreal.Margin(NOTE_GAP, 0, 0, 0))
    text.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)


def create_or_load_tune_name():
    if unreal.EditorAssetLibrary.does_asset_exist(TUNE_NAME):
        return unreal.load_asset(TUNE_NAME)
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.VestigeTuneNameWidget)
    name = TUNE_NAME.rsplit("/", 1)[1]
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, UI, unreal.WidgetBlueprint, factory)
    if not blueprint:
        fail("Could not create " + TUNE_NAME)
    return blueprint


def build_tune_name():
    note_texture = unreal.load_asset(NOTE)
    if not isinstance(note_texture, unreal.Texture2D):
        fail("Missing " + NOTE + ". Run SetUpHudArt.py first.")
    blueprint = create_or_load_tune_name()
    tree = tree_of(TUNE_NAME)
    if not tree:
        fail("Missing the widget tree of " + TUNE_NAME)
    blueprint.modify()
    for name in ROOT_NAMES:
        old_root = unreal.find_object(tree, name)
        if old_root and not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, old_root):
            fail("Could not remove the old root " + name)

    row = make(blueprint, unreal.HorizontalBox, "TuneNameRow", None)
    note = make(blueprint, unreal.Image, "NoteIcon", row)
    note.set_brush(note_brush(note_texture))
    note.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    add_name_text(blueprint, row)

    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)
    return blueprint


def find_or_make(hud, tree, cls, name, parent, python_class):
    """The HUD's widget called name, made as a cls under parent when it is missing. It must be a python_class."""
    widget = unreal.find_object(tree, name) or make(hud, cls, name, parent)
    if not isinstance(widget, python_class):
        fail(name + " in " + HUD + " is a " + widget.get_class().get_name())
    return widget


def place_in_hud(tune_name_blueprint):
    hud = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    canvas = unreal.find_object(tree, "HudCompositionRoot") if tree else None
    if not hud or not canvas:
        fail("Missing " + HUD + " or its HudCompositionRoot.")
    hud.modify()

    box = find_or_make(hud, tree, unreal.SizeBox, "TuneNameSize", canvas, unreal.SizeBox)
    box.set_width_override(BOX_WIDTH)
    slot = box.slot
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(1, 0), maximum=unreal.Vector2D(1, 0)))
    slot.set_offsets(unreal.Margin(-MARGIN, MARGIN, 0, 0))
    slot.set_alignment(unreal.Vector2D(1, 0))
    slot.set_auto_size(True)

    tune_name = find_or_make(
        hud, tree, tune_name_blueprint.generated_class(), "TuneName", box, unreal.VestigeTuneNameWidget)
    tune_name.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_RIGHT)
    tune_name.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_TOP)
    compile_checked(hud)
    Shared.save(hud, log, fail)
    log("TuneNameSize in WBP_Hud: {0}, TuneName visibility {1}".format(slot.get_layout(), tune_name.get_visibility()).replace("\n", " "))


def dump(widget, depth=0):
    log("  " * depth + "{0} ({1})".format(widget.get_name(), widget.get_class().get_name()))
    if isinstance(widget, unreal.PanelWidget):
        for index in range(widget.get_children_count()):
            dump(widget.get_child_at(index), depth + 1)


def main():
    blueprint = build_tune_name()
    dump(unreal.find_object(tree_of(TUNE_NAME), "TuneNameRow"))
    place_in_hud(blueprint)
    dump(unreal.find_object(tree_of(HUD), "TuneNameSize"))
    log("Tune name saved and placed.")


main()
