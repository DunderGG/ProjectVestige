# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Create the compass widget and install it in WBP_Hud after building VestigeEditor.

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
COMPASS = UI + "/WBP_Compass"
TEXTURES = UI + "/HUD"
SOURCE = os.path.join(PROJECT, "Art", "Export", "HUD")
DIRECTIONS = ("N", "NE", "E", "SE", "S", "SW", "W", "NW")
COMPASS_HEIGHT = 124
HORIZONTAL_INSET = 44
VIEWPORT_TOP_INSET = 16
VIEWPORT_BOTTOM_INSET = 12
PANORAMA_TOP = 53
PANORAMA_BOTTOM = 0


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


def texture(name, wrap=False):
    path = TEXTURES + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        image = unreal.load_asset(path)
        if not isinstance(image, unreal.Texture2D):
            fail("Expected a texture at " + path)
        return image
    source = os.path.join(SOURCE, name + ".png")
    if not os.path.isfile(source):
        fail("Missing " + source)
    task = Shared.create_asset_import_task(source, TEXTURES, name, False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    image = unreal.load_asset(path)
    if not isinstance(image, unreal.Texture2D):
        fail("Could not import " + name)
    settings = {
        "compression_settings": unreal.TextureCompressionSettings.TC_EDITOR_ICON,
        "lod_group": unreal.TextureGroup.TEXTUREGROUP_UI,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        "never_stream": True,
        "srgb": True,
        "address_x": unreal.TextureAddress.TA_WRAP if wrap else unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }
    for key, value in settings.items():
        image.set_editor_property(key, value)
    save(image)
    return image


def make(blueprint, cls, name, parent=None):
    widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(blueprint, cls, name, parent)
    if not widget:
        fail("Could not register " + name)
    return widget


def reimport_horizon():
    image = texture("T_HUD_Horizon", True)
    properties = ("compression_settings", "lod_group", "mip_gen_settings", "never_stream", "srgb", "address_x", "address_y")
    settings = {key: image.get_editor_property(key) for key in properties}
    source = os.path.join(SOURCE, "T_HUD_Horizon.png")
    if not os.path.isfile(source):
        fail("Missing " + source)
    task = Shared.create_asset_import_task(source, TEXTURES, "T_HUD_Horizon", False)
    task.set_editor_property("replace_existing_settings", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = unreal.load_asset(TEXTURES + "/T_HUD_Horizon")
    if not isinstance(imported, unreal.Texture2D):
        fail("Could not reimport the horizon.")
    for key, value in settings.items():
        imported.set_editor_property(key, value)
    # The compass compresses the full image vertically while stretching it horizontally.
    # Mip averaging would blur the narrow landmark silhouettes across the strip.
    imported.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    save(imported)


def place(widget, minimum, maximum, offsets, alignment=(0, 0)):
    slot = widget.slot
    if not isinstance(slot, unreal.CanvasPanelSlot):
        fail("Expected canvas slot for " + widget.get_name())
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(*minimum), maximum=unreal.Vector2D(*maximum)))
    slot.set_offsets(unreal.Margin(*offsets))
    slot.set_alignment(unreal.Vector2D(*alignment))
    slot.set_auto_size(False)


def set_z_order(blueprint, widget, z_order):
    slot = widget.slot if widget else None
    if not isinstance(slot, unreal.CanvasPanelSlot):
        fail("Expected a canvas slot for " + (widget.get_name() if widget else "missing widget"))
    if slot.get_z_order() == z_order:
        return
    blueprint.modify()
    widget.modify()
    slot.modify()
    slot.set_z_order(z_order)


def create_compass(frame, heading):
    factory = unreal.WidgetBlueprintFactory()
    # Register the complete tree before reparenting, so intermediate editor compiles do not
    # report missing required BindWidget fields.
    factory.set_editor_property("parent_class", unreal.UserWidget)
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "WBP_Compass", UI, unreal.WidgetBlueprint, factory
    )
    if not blueprint:
        fail("Could not create " + COMPASS)
    root = make(blueprint, unreal.CanvasPanel, "CompassRoot")
    border = make(blueprint, unreal.Image, "CompassFrame", root)
    border.set_brush_from_texture(frame, True)
    brush = border.get_editor_property("brush")
    brush.set_editor_property("margin", unreal.Margin(0.08, 0.30, 0.08, 0.30))
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    border.set_brush(brush)
    place(border, (0, 0), (1, 1), (0, 0, 0, 0))
    set_z_order(blueprint, border, -1)
    viewport = make(blueprint, unreal.CanvasPanel, "CompassViewport", root)
    viewport.set_clipping(unreal.WidgetClipping.CLIP_TO_BOUNDS)
    place(viewport, (0, 0), (1, 1),
          (HORIZONTAL_INSET, VIEWPORT_TOP_INSET, HORIZONTAL_INSET, VIEWPORT_BOTTOM_INSET))
    set_z_order(blueprint, viewport, 0)
    for name in ("PanoramaA", "PanoramaB"):
        panorama = make(blueprint, unreal.Image, name, viewport)
        place(panorama, (0, 0), (0, 1), (0, PANORAMA_TOP, 1, PANORAMA_BOTTOM))
    for direction in DIRECTIONS:
        label = make(blueprint, unreal.TextBlock, "Direction" + direction, viewport)
        font = label.get_editor_property("font")
        font.set_editor_property("size", 18)
        label.set_editor_property("font", font)
        label.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(0.055, 0.04, 0.025, 1)))
        label.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0))
        label.set_editor_property("justification", unreal.TextJustify.CENTER)
        place(label, (0, 0), (0, 0), (0, 20, 36, 24), (0.5, 0))
    marker = make(blueprint, unreal.Image, "HeadingMarker", viewport)
    marker.set_brush_from_texture(heading, False)
    place(marker, (0, 0), (0, 0), (0, 0, 22, 20), (0.5, 0))
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigeCompassWidget)
    compile_checked(blueprint)
    save(blueprint)
    return blueprint


def install_compass(compass):
    hud = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    if not hud or not tree:
        fail("Missing HUD blueprint or widget tree.")
    existing = unreal.find_object(tree, "Compass")
    if existing:
        log("Compass is already installed in the HUD.")
        return
    root = unreal.find_object(tree, "HudCompositionRoot")
    old = unreal.find_object(tree, "CompassViewport")
    if not isinstance(root, unreal.CanvasPanel) or not old or not isinstance(old.slot, unreal.CanvasPanelSlot):
        fail("Missing the existing HUD compass frame.")
    anchors = old.slot.get_anchors()
    offsets = old.slot.get_offsets()
    alignment = old.slot.get_alignment()
    hud.modify()
    widget = make(hud, compass.generated_class(), "Compass", root)
    widget.slot.set_anchors(anchors)
    widget.slot.set_offsets(offsets)
    widget.slot.set_alignment(alignment)
    widget.slot.set_auto_size(False)
    if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(hud, old):
        fail("Could not remove the placeholder compass frame.")
    compile_checked(hud)
    save(hud)


def update_compass_layout(compass):
    tree = tree_of(COMPASS)
    viewport = unreal.find_object(tree, "CompassViewport") if tree else None
    border = unreal.find_object(tree, "CompassFrame") if tree else None
    if not isinstance(viewport, unreal.CanvasPanel) or not isinstance(viewport.slot, unreal.CanvasPanelSlot):
        fail("Invalid CompassViewport slot.")
    if not isinstance(border, unreal.Image) or not isinstance(border.slot, unreal.CanvasPanelSlot):
        fail("Invalid CompassFrame slot.")
    compass.modify()
    viewport.modify()
    viewport.slot.modify()
    viewport.set_clipping(unreal.WidgetClipping.CLIP_TO_BOUNDS)
    viewport.slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0, 0), maximum=unreal.Vector2D(1, 1)))
    viewport.slot.set_offsets(unreal.Margin(
        HORIZONTAL_INSET, VIEWPORT_TOP_INSET, HORIZONTAL_INSET, VIEWPORT_BOTTOM_INSET
    ))
    set_z_order(compass, viewport, 0)
    set_z_order(compass, border, -1)
    panoramas = [unreal.find_object(tree, name) for name in ("PanoramaA", "PanoramaB")] if tree else []
    if len(panoramas) != 2 or any(not item or not isinstance(item.slot, unreal.CanvasPanelSlot) for item in panoramas):
        fail("Invalid panorama slot.")
    compass.modify()
    for panorama in panoramas:
        panorama.modify()
        panorama.slot.modify()
        panorama.slot.set_anchors(unreal.Anchors(
            minimum=unreal.Vector2D(0, 0), maximum=unreal.Vector2D(0, 1)
        ))
        panorama.slot.set_offsets(unreal.Margin(0, PANORAMA_TOP, 1, PANORAMA_BOTTOM))
    compile_checked(compass)
    save(compass)
    hud = unreal.load_asset(HUD)
    hud_tree = tree_of(HUD)
    widget = unreal.find_object(hud_tree, "Compass") if hud_tree else None
    if not hud or not widget or not isinstance(widget.slot, unreal.CanvasPanelSlot):
        fail("Missing installed compass slot.")
    hud.modify()
    widget.modify()
    widget.slot.modify()
    offsets = widget.slot.get_offsets()
    widget.slot.set_offsets(unreal.Margin(offsets.left, offsets.top, offsets.right, COMPASS_HEIGHT))
    compile_checked(hud)
    save(hud)


def main():
    frame = texture("T_HUD_CompassFrame")
    # Reimport in place to keep the zone's soft reference and the texture settings.
    reimport_horizon()
    heading = texture("T_HUD_Heading")
    compass = unreal.load_asset(COMPASS) if unreal.EditorAssetLibrary.does_asset_exist(COMPASS) else None
    if not compass:
        compass = create_compass(frame, heading)
    install_compass(compass)
    update_compass_layout(compass)
    log("Compass saved and installed.")


main()
