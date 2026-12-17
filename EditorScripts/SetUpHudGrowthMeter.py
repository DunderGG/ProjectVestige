# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build WBP_GrowthMeter and put one under the target details in WBP_Hud, after building VestigeEditor.

This script only loads the textures SetUpHudArt.py imported; it never imports or changes one.
It creates WBP_GrowthMeter (parent UVestigeGrowthMeterWidget) when it is missing and states its whole tree: it removes
what is under MeterRoot and builds the tree again, so running it twice gives the same tree (the log lists it). The
number of segments is the number of images in SegmentRow: C++ reads it, so change SEGMENT_COUNT here and nowhere else.
WBP_Hud gets one GrowthMeter under TargetDetailsText in TargetLines, unless it has one already.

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
METER = UI + "/WBP_GrowthMeter"
TEXTURES = UI + "/HUD"

# One segment per growth day up to this many days; a crop that needs more uses the bar.
SEGMENT_COUNT = 12
# The track and fill textures are 32x12 nine-slice layers painted at 1 texel per unit; the caps are 6 texels wide.
METER_HEIGHT = 12
TEXTURE_WIDTH = 32
CAP_WIDTH = 6
SEGMENT_GAP = 2
SEGMENT_IMAGE_SIZE = (4, METER_HEIGHT)
METER_PADDING_ABOVE = 4
FILLED_TINT = (0.30, 0.55, 0.18, 1)
EMPTY_TINT = (0.12, 0.09, 0.05, 0.55)


def log(message):
    Shared.log("SetUpHudGrowthMeter", message)


def fail(message):
    Shared.fail("SetUpHudGrowthMeter", message)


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


def brush(texture, tint, size):
    result = unreal.SlateBrush()
    result.set_editor_property("resource_object", texture)
    result.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    result.set_editor_property("margin", unreal.Margin(CAP_WIDTH / TEXTURE_WIDTH, 0, CAP_WIDTH / TEXTURE_WIDTH, 0))
    image_size = unreal.DeprecateSlateVector2D()
    image_size.set_editor_property("x", size[0])
    image_size.set_editor_property("y", size[1])
    result.set_editor_property("image_size", image_size)
    result.set_editor_property("tint_color", unreal.SlateColor(unreal.LinearColor(*tint)))
    return result


def fill_slot(widget):
    """An overlay slot starts left and top aligned, which would shrink the row and the bar to their desired size."""
    widget.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    widget.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)


def create_or_load_meter():
    if unreal.EditorAssetLibrary.does_asset_exist(METER):
        return unreal.load_asset(METER)
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.VestigeGrowthMeterWidget)
    name = METER.rsplit("/", 1)[1]
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, UI, unreal.WidgetBlueprint, factory)
    if not blueprint:
        fail("Could not create " + METER)
    return blueprint


def root_of(tree):
    """The tree's root: our own, or the canvas panel the widget blueprint factory starts a new asset with."""
    for name in ("MeterRoot", "CanvasPanel_0", "CanvasPanel"):
        widget = unreal.find_object(tree, name)
        if widget:
            return widget
    return None


def clear_tree(blueprint, tree):
    root = root_of(tree)
    if root is None:
        return
    if root.get_name() == "MeterRoot":
        for child in [root.get_child_at(i) for i in range(root.get_children_count())]:
            if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, child):
                fail("Could not remove " + child.get_name())
        return
    if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, root):
        fail("Could not remove the default root " + root.get_name())


def build_meter():
    blueprint = create_or_load_meter()
    tree = tree_of(METER)
    if not tree:
        fail("Missing the widget tree of " + METER)
    fill = load_texture("T_HUD_MeterFill")
    track = load_texture("T_HUD_MeterTrack")
    blueprint.modify()
    clear_tree(blueprint, tree)

    root = unreal.find_object(tree, "MeterRoot")
    if root is None:
        root = make(blueprint, unreal.SizeBox, "MeterRoot", None)
    root.set_height_override(METER_HEIGHT)
    stack = make(blueprint, unreal.Overlay, "MeterStack", root)
    row = make(blueprint, unreal.HorizontalBox, "SegmentRow", stack)
    fill_slot(row)
    for index in range(SEGMENT_COUNT):
        segment = make(blueprint, unreal.Image, "Segment{0}".format(index + 1), row)
        segment.set_brush(brush(track, EMPTY_TINT, SEGMENT_IMAGE_SIZE))
        slot = segment.slot
        slot.set_size(unreal.SlateChildSize(1.0, unreal.SlateSizeRule.FILL))
        slot.set_padding(unreal.Margin(0 if index == 0 else SEGMENT_GAP / 2, 0,
                                       0 if index == SEGMENT_COUNT - 1 else SEGMENT_GAP / 2, 0))
        slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
        slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)

    bar = make(blueprint, unreal.ProgressBar, "GrowthBar", stack)
    fill_slot(bar)
    style = bar.get_editor_property("widget_style")
    style.set_editor_property("background_image", brush(track, EMPTY_TINT, SEGMENT_IMAGE_SIZE))
    style.set_editor_property("fill_image", brush(fill, FILLED_TINT, SEGMENT_IMAGE_SIZE))
    bar.set_editor_property("widget_style", style)
    bar.set_editor_property("bar_fill_type", unreal.ProgressBarFillType.LEFT_TO_RIGHT)
    bar.set_percent(0.0)

    compile_checked(blueprint)
    defaults = unreal.get_default_object(blueprint.generated_class())
    defaults.modify()
    defaults.set_editor_property("filled_brush", brush(fill, FILLED_TINT, SEGMENT_IMAGE_SIZE))
    defaults.set_editor_property("empty_brush", brush(track, EMPTY_TINT, SEGMENT_IMAGE_SIZE))
    compile_checked(blueprint)
    Shared.save(blueprint, log, fail)
    return blueprint


def place_in_hud(meter_blueprint):
    hud = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    if not hud or not tree:
        fail("Missing " + HUD)
    lines = unreal.find_object(tree, "TargetLines")
    water = unreal.find_object(tree, "WaterText")
    contamination = unreal.find_object(tree, "TileText")
    if not lines or not water or not contamination:
        fail("Missing the target card parts in " + HUD)
    hud.modify()
    meter = unreal.find_object(tree, "GrowthMeter")
    if not meter:
        meter = make(hud, meter_blueprint.generated_class(), "GrowthMeter", lines)
        # The meter goes under the details, so the two tile lines move behind it.
        for label in (water, contamination):
            lines.remove_child(label)
            lines.add_child_to_vertical_box(label)
    meter.slot.set_padding(unreal.Margin(0, METER_PADDING_ABOVE, 0, 0))
    meter.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    compile_checked(hud)
    Shared.save(hud, log, fail)


def dump(widget, depth=0):
    log("  " * depth + "{0} ({1})".format(widget.get_name(), widget.get_class().get_name()))
    if isinstance(widget, unreal.PanelWidget) and depth < 2:
        for index in range(widget.get_children_count()):
            dump(widget.get_child_at(index), depth + 1)


def main():
    blueprint = build_meter()
    dump(root_of(tree_of(METER)))
    place_in_hud(blueprint)
    log("Growth meter saved and placed.")


main()
