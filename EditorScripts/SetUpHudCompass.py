# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Lay out WBP_Compass and its slot in WBP_Hud, after building VestigeEditor and running SetUpHudArt.py.

This script only loads the textures SetUpHudArt.py imported; it never imports or changes one.
It states the whole tree of WBP_Compass: it removes what is under CompassRoot and builds the tree again, so
running it twice gives the same tree (the log lists it). Units are layout units at 1920x1080.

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
COMPASS = UI + "/WBP_Compass"
TEXTURES = UI + "/HUD"
DIRECTIONS = ("N", "NE", "E", "SE", "S", "SW", "W", "NW")

# The pill frame is 828x132 with 6 units of shadow around the 816x120 frame, so the frame starts 12 down in a
# root that is 132 high (the heading marker rises above it).
ROOT_SIZE = (816, 132)
FRAME_TOP = 12
SHADOW = 6
FRAME_TEXTURE = (828, 132)
FRAME_SLICE = (64, 52, 64, 52)
# The window starts past the frame's rivets: texture x 64, y 25.
WINDOW_INSET = 58
WINDOW_TOP = 31
# 82 high, as the covers are: a cover ends exactly at the window's bottom.
WINDOW_HEIGHT = 82
# The compass shows this many of the 360 degrees in its window. C++ overwrites the strip width at runtime, so this
# is only the width the designer preview shows.
VISIBLE_DEGREES = 225
STRIP_WIDTH = round((ROOT_SIZE[0] - 2 * WINDOW_INSET) * 360 / VISIBLE_DEGREES)
PANORAMA_TOP = 34
PANORAMA_HEIGHT = 48
TICKS_TOP = 23
TICKS_HEIGHT = 8
FADE_SIZE = (36, 82)
LABEL_SIZE = (36, 23)
LABEL_FONT_SIZE = 14
MARKER_SIZE = (36, 41)
HUD_TOP = 12


def log(message):
    Shared.log("SetUpHudCompass", message)


def fail(message):
    Shared.fail("SetUpHudCompass", message)


def save(asset):
    Shared.save(asset, log, fail)


def compile_checked(blueprint):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("Compilation failed for {0}: {1}".format(blueprint.get_path_name(), status))


def tree_of(path):
    name = path.rsplit("/", 1)[1]
    return unreal.load_object(None, "{0}.{1}:WidgetTree".format(path, name))


def load_texture(name):
    """Load a texture SetUpHudArt.py imported."""
    texture = unreal.load_asset(TEXTURES + "/" + name)
    if not isinstance(texture, unreal.Texture2D):
        fail("Missing {0}/{1}. Run SetUpHudArt.py first.".format(TEXTURES, name))
    return texture


def make(blueprint, cls, name, parent):
    widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(blueprint, cls, name, parent)
    if not widget:
        fail("Could not add " + name)
    return widget


def place(widget, minimum, maximum, offsets, alignment=(0, 0), z_order=0):
    slot = widget.slot
    if not isinstance(slot, unreal.CanvasPanelSlot):
        fail("Expected a canvas slot for " + widget.get_name())
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(*minimum), maximum=unreal.Vector2D(*maximum)))
    slot.set_offsets(unreal.Margin(*offsets))
    slot.set_alignment(unreal.Vector2D(*alignment))
    slot.set_auto_size(False)
    slot.set_z_order(z_order)


def clear_children(blueprint, panel):
    for child in [panel.get_child_at(index) for index in range(panel.get_children_count())]:
        if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, child):
            fail("Could not remove " + child.get_name())


def image(blueprint, parent, name, texture, offsets, anchors=((0, 0), (0, 0)), alignment=(0, 0)):
    widget = make(blueprint, unreal.Image, name, parent)
    widget.set_brush_from_texture(texture, False)
    place(widget, anchors[0], anchors[1], offsets, alignment)
    return widget


def clipped_canvas(blueprint, parent, name, offsets):
    canvas = make(blueprint, unreal.CanvasPanel, name, parent)
    canvas.set_clipping(unreal.WidgetClipping.CLIP_TO_BOUNDS)
    place(canvas, (0, 0), (1, 1), offsets)
    return canvas


def add_strip(blueprint, window, suffix, panorama, ticks):
    strip = make(blueprint, unreal.CanvasPanel, "Strip" + suffix, window)
    place(strip, (0, 0), (0, 0), (0, 0, STRIP_WIDTH, WINDOW_HEIGHT))
    across = ((0, 0), (1, 0))
    image(blueprint, strip, "Panorama" + suffix, panorama, (0, PANORAMA_TOP, 0, PANORAMA_HEIGHT), across)
    image(blueprint, strip, "Ticks" + suffix, ticks, (0, TICKS_TOP, 0, TICKS_HEIGHT), across)


def add_label(blueprint, window, direction):
    label = make(blueprint, unreal.TextBlock, "Direction" + direction, window)
    font = label.get_editor_property("font")
    font.set_editor_property("size", LABEL_FONT_SIZE)
    label.set_editor_property("font", font)
    label.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(0.055, 0.04, 0.025, 1)))
    label.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0))
    label.set_editor_property("justification", unreal.TextJustify.CENTER)
    place(label, (0, 0), (0, 0), (0, 0, LABEL_SIZE[0], LABEL_SIZE[1]), (0.5, 0))


def frame_brush(texture):
    brush = unreal.SlateBrush()
    brush.set_editor_property("resource_object", texture)
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    brush.set_editor_property("margin", unreal.Margin(
        FRAME_SLICE[0] / FRAME_TEXTURE[0], FRAME_SLICE[1] / FRAME_TEXTURE[1],
        FRAME_SLICE[2] / FRAME_TEXTURE[0], FRAME_SLICE[3] / FRAME_TEXTURE[1]))
    return brush


def dump(widget, depth=0):
    slot = widget.slot
    detail = ""
    if isinstance(slot, unreal.CanvasPanelSlot):
        offsets = slot.get_offsets()
        detail = " offsets=({0}, {1}, {2}, {3}) z={4}".format(
            offsets.left, offsets.top, offsets.right, offsets.bottom, slot.get_z_order())
    log("  " * depth + "{0} ({1}){2}".format(widget.get_name(), widget.get_class().get_name(), detail))
    if isinstance(widget, unreal.PanelWidget):
        for index in range(widget.get_children_count()):
            dump(widget.get_child_at(index), depth + 1)


def build_compass():
    blueprint = unreal.load_asset(COMPASS)
    tree = tree_of(COMPASS)
    root = unreal.find_object(tree, "CompassRoot") if tree else None
    if not blueprint or not isinstance(root, unreal.CanvasPanel):
        fail("Missing " + COMPASS + " or its CompassRoot canvas.")
    frame = load_texture("T_HUD_PillFrame")
    panorama = load_texture("T_HUD_Horizon")
    ticks = load_texture("T_HUD_CompassTicks")
    fade_left = load_texture("T_HUD_CompassFadeLeft")
    fade_right = load_texture("T_HUD_CompassFadeRight")
    heading = load_texture("T_HUD_Heading")

    blueprint.modify()
    clear_children(blueprint, root)

    border = make(blueprint, unreal.Border, "CompassFrame", root)
    border.set_editor_property("background", frame_brush(frame))
    place(border, (0, 0), (0, 0), (-SHADOW, FRAME_TOP - SHADOW, FRAME_TEXTURE[0], FRAME_TEXTURE[1]), z_order=-1)

    window = clipped_canvas(
        blueprint, root, "CompassViewport",
        (WINDOW_INSET, WINDOW_TOP, WINDOW_INSET, ROOT_SIZE[1] - WINDOW_TOP - WINDOW_HEIGHT))
    add_strip(blueprint, window, "A", panorama, ticks)
    add_strip(blueprint, window, "B", panorama, ticks)
    image(blueprint, window, "CompassFadeLeft", fade_left, (0, 0, FADE_SIZE[0], FADE_SIZE[1]))
    image(blueprint, window, "CompassFadeRight", fade_right, (0, 0, FADE_SIZE[0], FADE_SIZE[1]), ((1, 0), (1, 0)), (1, 0))
    for direction in DIRECTIONS:
        add_label(blueprint, window, direction)

    rail = clipped_canvas(blueprint, root, "MarkerRail", (WINDOW_INSET, 0, WINDOW_INSET, ROOT_SIZE[1] - MARKER_SIZE[1]))
    image(blueprint, rail, "HeadingMarker", heading, (0, 0, MARKER_SIZE[0], MARKER_SIZE[1]), alignment=(0.5, 0))

    compile_checked(blueprint)
    save(blueprint)
    dump(root)


def place_in_hud():
    hud = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    widget = unreal.find_object(tree, "Compass") if tree else None
    if not hud or not widget or not isinstance(widget.slot, unreal.CanvasPanelSlot):
        fail("Missing the compass in " + HUD)
    hud.modify()
    widget.modify()
    widget.slot.modify()
    widget.slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0.5, 0), maximum=unreal.Vector2D(0.5, 0)))
    widget.slot.set_alignment(unreal.Vector2D(0.5, 0))
    widget.slot.set_auto_size(False)
    widget.slot.set_offsets(unreal.Margin(0, HUD_TOP, ROOT_SIZE[0], ROOT_SIZE[1]))
    compile_checked(hud)
    save(hud)


def main():
    build_compass()
    place_in_hud()
    log("Compass saved and placed.")


main()
