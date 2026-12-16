# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Import the authored HUD layers and add the live lamp overlays to the HUD widgets."""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
HUD = UI + "/WBP_Hud"
COMPASS = UI + "/WBP_Compass"
HOTBAR = UI + "/WBP_Hotbar"
TEXTURES = UI + "/HUD"
SOURCE = os.path.join(PROJECT, "Art", "Export", "HUD")
LAMP_BEZEL = "T_HUD_FrameLampBezel"
LAMP_GLOW = "T_HUD_FrameLampGlow"


def log(message):
    Shared.log("SetUpHudLamps", message)


def fail(message):
    Shared.fail("SetUpHudLamps", message)


def save(asset):
    Shared.save(asset, log, fail)


def tree_of(path):
    name = path.rsplit("/", 1)[1]
    return unreal.load_object(None, "{0}.{1}:WidgetTree".format(path, name))


def compile_checked(blueprint):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("Compilation failed for {0}: {1}".format(blueprint.get_path_name(), status))


def import_texture(name, wrap=False, no_mips=False):
    source = os.path.join(SOURCE, name + ".png")
    if not os.path.isfile(source):
        fail("Missing " + source)
    task = Shared.create_asset_import_task(source, TEXTURES, name, False)
    task.set_editor_property("replace_existing_settings", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    image = unreal.load_asset(TEXTURES + "/" + name)
    if not isinstance(image, unreal.Texture2D):
        fail("Could not import " + name)
    settings = {
        "compression_settings": unreal.TextureCompressionSettings.TC_EDITOR_ICON,
        "lod_group": unreal.TextureGroup.TEXTUREGROUP_UI,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS if no_mips else unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        "never_stream": True,
        "srgb": True,
        "address_x": unreal.TextureAddress.TA_WRAP if wrap else unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }
    for key, value in settings.items():
        image.set_editor_property(key, value)
    save(image)
    actual = {
        "size_x": image.blueprint_get_size_x(),
        "size_y": image.blueprint_get_size_y(),
    }
    actual.update({
        key: image.get_editor_property(key)
        for key in (
            "compression_settings",
            "lod_group",
            "mip_gen_settings",
            "never_stream",
            "srgb",
            "address_x",
            "address_y",
        )
    })
    setting_summary = ", ".join("{0}={1}".format(key, value) for key, value in actual.items())
    log("Imported {0}: {1}".format(name, setting_summary))
    return image


def make(blueprint, cls, name, parent=None):
    widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(blueprint, cls, name, parent)
    if not widget:
        fail("Could not register " + name)
    return widget


def place(widget, anchors, offsets, alignment=(0.5, 0.5), z_order=0):
    slot = widget.slot
    if not isinstance(slot, unreal.CanvasPanelSlot):
        fail("Expected a canvas slot for " + widget.get_name())
    widget.modify()
    slot.modify()
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(*anchors), maximum=unreal.Vector2D(*anchors)))
    slot.set_offsets(unreal.Margin(*offsets))
    slot.set_alignment(unreal.Vector2D(*alignment))
    slot.set_auto_size(False)
    slot.set_z_order(z_order)


def add_lamp(
    blueprint, tree, parent, name, texture_asset, anchors, offsets, alignment=(0.5, 0.5), visible=True, z_order=0
):
    lamp = unreal.find_object(tree, name)
    if lamp:
        if not isinstance(lamp, unreal.Image):
            fail("Expected an image named " + name)
        lamp.set_brush_from_texture(texture_asset, False)
        place(lamp, anchors, offsets, alignment, z_order)
    else:
        lamp = make(blueprint, unreal.Image, name, parent)
        lamp.set_brush_from_texture(texture_asset, False)
        place(lamp, anchors, offsets, alignment, z_order)
    lamp.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE if visible else unreal.SlateVisibility.COLLAPSED)
    return lamp


def update_existing_image(tree, name, texture_asset):
    image = unreal.find_object(tree, name)
    if not isinstance(image, unreal.Image):
        fail("Missing image " + name)
    image.set_brush_from_texture(texture_asset, False)
    return image


def set_canvas_z_order(blueprint, tree, name, z_order):
    widget = unreal.find_object(tree, name)
    if not widget or not isinstance(widget.slot, unreal.CanvasPanelSlot):
        fail("Missing canvas slot for " + name)
    slot = widget.slot
    if slot.get_z_order() == z_order:
        return
    blueprint.modify()
    widget.modify()
    slot.modify()
    slot.set_z_order(z_order)


def wrap_hotbar_root(blueprint):
    new_root = unreal.VestigeWidgetAuthoringLibrary.wrap_root_widget(blueprint, unreal.CanvasPanel, "HotbarLampRoot")
    if not isinstance(new_root, unreal.CanvasPanel) or new_root.get_name() != "HotbarLampRoot":
        fail("Could not create or find the HotbarLampRoot canvas panel.")
    if new_root.get_children_count() < 1:
        fail("HotbarLampRoot has no existing hotbar content.")
    content = new_root.get_child_at(0)
    if not content:
        fail("HotbarLampRoot has no existing hotbar content.")
    slot = content.slot
    if not isinstance(slot, unreal.CanvasPanelSlot):
        fail("HotbarLampRoot content must use a canvas-panel slot.")
    content.modify()
    slot.modify()
    center = unreal.Vector2D(0.5, 0.5)
    slot.set_anchors(unreal.Anchors(minimum=center, maximum=center))
    slot.set_alignment(center)
    slot.set_position(unreal.Vector2D(0, 0))
    slot.set_auto_size(True)
    new_root.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    return new_root


def add_static_frame_lamp(
    blueprint,
    tree,
    parent,
    base_name,
    bezel,
    glow,
    anchors,
    offsets,
    alignment=(0.5, 0.5),
    bezel_z_order=0,
    glow_z_order=1,
):
    add_lamp(blueprint, tree, parent, base_name + "Bezel", bezel, anchors, offsets, alignment, z_order=bezel_z_order)
    return add_lamp(blueprint, tree, parent, base_name + "Glow", glow, anchors, offsets, alignment, z_order=glow_z_order)


def reserve_card_lamp_space(blueprint, tree):
    changes = []
    for name, edge in (("HudStatusLines", "left"), ("TargetLines", "right")):
        widget = unreal.find_object(tree, name)
        if not widget or not isinstance(widget.slot, unreal.CanvasPanelSlot):
            fail("Missing canvas slot for " + name)
        slot = widget.slot
        offsets = slot.get_offsets()
        if abs(getattr(offsets, edge) - 56) > 0.01:
            changes.append((widget, slot, offsets, edge))
    if not changes:
        return
    blueprint.modify()
    for widget, slot, offsets, edge in changes:
        widget.modify()
        slot.modify()
        setattr(offsets, edge, 56)
        slot.set_offsets(offsets)


def main():
    # The panorama keeps its 0/360 repeat and avoids mips that blur its narrow silhouettes.
    import_texture("T_HUD_Horizon", wrap=True, no_mips=True)
    heading = import_texture("T_HUD_Heading")
    vignette_texture = import_texture("T_HUD_FarmVignette")
    bezel = import_texture(LAMP_BEZEL)
    glow = import_texture(LAMP_GLOW)

    hud = unreal.load_asset(HUD)
    hud_tree = tree_of(HUD)
    compass = unreal.load_asset(COMPASS)
    compass_tree = tree_of(COMPASS)
    hotbar = unreal.load_asset(HOTBAR)
    hotbar_tree = tree_of(HOTBAR)
    if not all((hud, hud_tree, compass, compass_tree, hotbar, hotbar_tree)):
        fail("Missing one or more HUD, compass or hotbar Blueprints.")
    hotbar_part = unreal.find_object(hud_tree, "Hotbar")
    hotbar_slot = hotbar_part.slot if hotbar_part else None
    if not isinstance(hotbar_slot, unreal.OverlaySlot):
        fail("Missing WBP_Hud's Hotbar overlay slot.")
    hotbar_part.modify()
    hotbar_slot.modify()
    hotbar_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    hotbar_slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    hotbar_slot.set_padding(unreal.Margin(0, 0, 0, 0))
    set_canvas_z_order(hud, hud_tree, "StatusFrame", -1)
    set_canvas_z_order(hud, hud_tree, "TargetFrame", -1)

    # The existing status animation already targets StaminaLight; keep that same widget and duration.
    status_lens = add_lamp(
        hud,
        hud_tree,
        unreal.find_object(hud_tree, "StatusCard"),
        "StaminaLens",
        bezel,
        (0, 0.5),
        (12, -46, 36, 92),
        (0, 0),
        z_order=0,
    )
    status_lens.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    update_existing_image(hud_tree, "StaminaLight", glow)
    place(unreal.find_object(hud_tree, "StaminaLight"), (0, 0.5), (12, -46, 36, 92), (0, 0), z_order=1)
    status = unreal.find_object(hud_tree, "StaminaLight")
    status.set_visibility(unreal.SlateVisibility.COLLAPSED)
    status.modify()
    status.set_render_opacity(1.0)
    vignette = update_existing_image(hud_tree, "ZoneVignette", vignette_texture)
    vignette.set_visibility(unreal.SlateVisibility.COLLAPSED)

    target_root = unreal.find_object(hud_tree, "TargetCard")
    if not isinstance(target_root, unreal.CanvasPanel):
        fail("Missing target card canvas.")
    add_static_frame_lamp(
        hud,
        hud_tree,
        target_root,
        "TargetFrameLamp",
        bezel,
        glow,
        (1, 0.5),
        (-12, -46, 36, 92),
        (1, 0),
    )
    unreal.find_object(hud_tree, "TargetFrameLampGlow").set_visibility(unreal.SlateVisibility.COLLAPSED)
    reserve_card_lamp_space(hud, hud_tree)

    # The compass widget owns readiness and hides itself when its source data is missing.
    compass_root = unreal.find_object(compass_tree, "CompassRoot")
    if not isinstance(compass_root, unreal.CanvasPanel):
        fail("Missing compass root canvas.")
    set_canvas_z_order(compass, compass_tree, "CompassFrame", -1)
    set_canvas_z_order(compass, compass_tree, "CompassViewport", 0)
    update_existing_image(compass_tree, "HeadingMarker", heading)
    lamp_width = 24
    lamp_height = 72
    add_static_frame_lamp(
        compass,
        compass_tree,
        compass_root,
        "LeftFrameLamp",
        bezel,
        glow,
        (0, 0.5),
        (12, -36, lamp_width, lamp_height),
        (0, 0.5),
        bezel_z_order=1,
        glow_z_order=2,
    )
    add_static_frame_lamp(
        compass,
        compass_tree,
        compass_root,
        "RightFrameLamp",
        bezel,
        glow,
        (1, 0.5),
        (-12, -36, lamp_width, lamp_height),
        (1, 0.5),
        bezel_z_order=1,
        glow_z_order=2,
    )
    unreal.find_object(compass_tree, "LeftFrameLampGlow").set_visibility(unreal.SlateVisibility.COLLAPSED)
    unreal.find_object(compass_tree, "RightFrameLampGlow").set_visibility(unreal.SlateVisibility.COLLAPSED)

    hotbar_root = wrap_hotbar_root(hotbar)
    hotbar_lamp_width = 16
    left_hotbar_glow = add_static_frame_lamp(
        hotbar, hotbar_tree, hotbar_root, "LeftFrameLamp", bezel, glow,
        (0, 0.5), (4, -36, hotbar_lamp_width, lamp_height), (0, 0.5)
    )
    right_hotbar_glow = add_static_frame_lamp(
        hotbar, hotbar_tree, hotbar_root, "RightFrameLamp", bezel, glow,
        (1, 0.5), (-4, -36, hotbar_lamp_width, lamp_height), (1, 0.5)
    )
    left_hotbar_glow.set_visibility(unreal.SlateVisibility.COLLAPSED)
    right_hotbar_glow.set_visibility(unreal.SlateVisibility.COLLAPSED)

    for blueprint in (hotbar, compass, hud):
        compile_checked(blueprint)
        save(blueprint)
    log("Imported HUD art and installed status, target, compass and hotbar lamps.")


main()
