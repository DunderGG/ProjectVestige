# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build the HUD's card layout after VestigeEditor is built. Run with the editor closed.

Run UnrealEditor-Cmd with -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
The existing named widgets are moved into the new layout so their bindings survive.
"""

import os
import sys

import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, PROJECT)
from EditorScripts import HudHotbarLabel, Shared

HUD = "/Game/Vestige/UI/WBP_Hud"
MONEY = "/Game/Vestige/UI/WBP_Money"
HOTBAR = "/Game/Vestige/UI/WBP_Hotbar"
TEXTURES = "/Game/Vestige/UI/HUD"
SOURCE = os.path.join(PROJECT, "Art", "Export", "HUD")
TEXT_SIZE = 18
INSET = 24
CARD_TOP_INSET = 36
MARGIN = 36
HUD_BLUEPRINT = None


def log(message):
    Shared.log("SetUpHudComposition", message)


def fail(message):
    Shared.fail("SetUpHudComposition", message)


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


def texture(name):
    path = os.path.join(SOURCE, name + ".png")
    if not os.path.isfile(path):
        fail("Missing " + path)
    task = Shared.create_asset_import_task(path, TEXTURES, name, False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    image = unreal.load_asset(TEXTURES + "/" + name)
    if not image:
        fail("Could not import " + name)
    image.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    image.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    image.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    image.set_editor_property("never_stream", True)
    image.set_editor_property("srgb", True)
    save(image)
    return image


def make(cls, name, parent):
    widget = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(HUD_BLUEPRINT, cls, name, parent)
    if not widget:
        fail("Could not register " + name)
    return widget


def canvas_place(canvas, widget, minimum, maximum, offsets, alignment=(0, 0), auto=False):
    slot = widget.slot if widget.get_parent() == canvas else canvas.add_child_to_canvas(widget)
    slot.set_anchors(unreal.Anchors(
        minimum=unreal.Vector2D(*minimum), maximum=unreal.Vector2D(*maximum)
    ))
    slot.set_offsets(unreal.Margin(*offsets))
    slot.set_alignment(unreal.Vector2D(*alignment))
    slot.set_auto_size(auto)
    return slot


def overlay_fill(overlay, widget):
    slot = widget.slot if widget.get_parent() == overlay else overlay.add_child_to_overlay(widget)
    slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    return slot


def frame(parent, name, image, size, margin):
    widget = make(unreal.Image, name, parent)
    # MatchSize sets the engine's deprecated single-precision Slate vector correctly.
    widget.set_brush_from_texture(image, True)
    brush = widget.get_editor_property("brush")
    brush.set_editor_property("margin", unreal.Margin(*margin))
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    widget.set_brush(brush)
    return widget


def style_text(widget):
    font = widget.get_editor_property("font")
    font.set_editor_property("size", TEXT_SIZE)
    widget.set_editor_property("font", font)
    widget.set_editor_property("auto_wrap_text", True)
    widget.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(0.055, 0.04, 0.025, 1)))
    widget.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0))


def label(parent, name, text):
    widget = make(unreal.TextBlock, name, parent)
    widget.set_text(unreal.TextLibrary.make_invariant_text(text))
    style_text(widget)
    return widget


def card(root, name, frame_name, image, left):
    panel = make(unreal.CanvasPanel, name, root)
    # Keep the card one quarter of the viewport in each dimension. The vertical offsets
    # move both edges together, preserving the height while providing the safe margin.
    x = 0.01875 if left else 0.73125
    canvas_place(root, panel, (x, 0.75), (x + 0.25, 1), (0, -MARGIN, 0, MARGIN))
    background = frame(panel, frame_name, image, (768, 432), (0.10, 0.14, 0.10, 0.14))
    canvas_place(panel, background, (0, 0), (1, 1), (0, 0, 0, 0))
    return panel


def captions(widget):
    found = [widget] if isinstance(widget, unreal.VestigeCaptionWidget) else []
    if isinstance(widget, unreal.PanelWidget):
        for child in widget.get_all_children():
            found.extend(captions(child))
    return found


def update_card_insets(blueprint, tree):
    slots = []
    for name in ("HudStatusLines", "TargetLines"):
        widget = unreal.find_object(tree, name)
        if not widget or not isinstance(widget.slot, unreal.CanvasPanelSlot):
            fail("Missing canvas slot for " + name)
        offsets = widget.slot.get_offsets()
        if abs(offsets.top - CARD_TOP_INSET) > 0.01:
            slots.append((widget.slot, offsets))
    if not slots:
        return
    blueprint.modify()
    for slot, offsets in slots:
        offsets.top = CARD_TOP_INSET
        slot.set_offsets(offsets)
    compile_checked(blueprint)
    save(blueprint)
    log("Updated HUD card top insets.")


def main():
    global HUD_BLUEPRINT
    blueprint = unreal.load_asset(HUD)
    HUD_BLUEPRINT = blueprint
    tree = tree_of(HUD)
    if not blueprint or not tree:
        fail("Missing HUD blueprint or widget tree.")
    if unreal.find_object(tree, "HudCompositionRoot"):
        update_card_insets(blueprint, tree)
        log("HUD composition already exists.")
        return

    required = ("StatusText", "StaminaText", "MoneyLine", "PromptBox", "KeyHintsText", "Hotbar", "MessageList")
    parts = {name: unreal.find_object(tree, name) for name in required}
    for name, widget in parts.items():
        if not widget:
            fail("Missing existing HUD widget " + name)
    tile = unreal.find_object(tree, "TileText")
    if not tile:
        fail("Missing existing TileText binding.")
    status_frame = texture("T_HUD_StatusFrame")
    compass_frame = texture("T_HUD_CompassFrame")
    hotbar_frame = texture("T_HUD_HotbarFrame")

    blueprint.modify()
    root_overlay = unreal.find_object(tree, "Root")
    if not isinstance(root_overlay, unreal.Overlay):
        fail("The HUD's Root is not an overlay.")
    existing_captions = captions(root_overlay)
    if len(existing_captions) != 1:
        fail("Expected one caption in the HUD.")
    old_root_children = list(root_overlay.get_all_children())
    # Keep every original binding in the tree while the editor registers new widgets.
    root = make(unreal.CanvasPanel, "HudCompositionRoot", root_overlay)
    overlay_fill(root_overlay, root)
    status = card(root, "StatusCard", "StatusFrame", status_frame, True)
    target = card(root, "TargetCard", "TargetFrame", status_frame, False)

    status_lines = make(unreal.VerticalBox, "HudStatusLines", status)
    canvas_place(status, status_lines, (0, 0), (0.73, 1), (INSET, CARD_TOP_INSET, 0, INSET))
    for name in ("StatusText", "StaminaText", "MoneyLine"):
        widget = parts[name]
        if name != "MoneyLine":
            style_text(widget)
        status_lines.add_child_to_vertical_box(widget)
    vignette = make(unreal.Image, "ZoneVignette", status)
    vignette.set_visibility(unreal.SlateVisibility.COLLAPSED)
    canvas_place(status, vignette, (0.73, 0.55), (1, 1), (0, 0, INSET, INSET))

    target_lines = make(unreal.VerticalBox, "TargetLines", target)
    canvas_place(target, target_lines, (0, 0), (1, 1), (INSET, CARD_TOP_INSET, INSET, INSET))
    label(target_lines, "TargetNameText", "Target details")
    style_text(tile)
    target_lines.add_child_to_vertical_box(tile)

    actions = make(unreal.VerticalBox, "ActionHints", root)
    hints = make(unreal.Border, "ActionHintsPanel", actions)
    hints.set_brush_color(unreal.LinearColor(0.04, 0.035, 0.025, 0.78))
    hints.set_padding(unreal.Margin(14, 10, 14, 10))
    # Each hint already has its own line. Let the panel size to the longest one.
    parts["KeyHintsText"].set_editor_property("auto_wrap_text", False)
    parts["KeyHintsText"].set_editor_property("wrap_text_at", 0)
    hints.set_content(parts["KeyHintsText"])
    actions.add_child_to_vertical_box(parts["PromptBox"])
    canvas_place(root, actions, (0.98125, 0.75), (0.98125, 0.75), (0, -MARGIN - 10, 0, 0), (1, 1), True)

    tray_size = make(unreal.SizeBox, "HotbarTraySize", root)
    hotbar = make(unreal.Overlay, "HotbarTray", tray_size)
    overlay_fill(hotbar, frame(hotbar, "HotbarFrame", hotbar_frame, (768, 128), (0.09, 0.30, 0.09, 0.30)))
    hotbar_slot = hotbar.add_child_to_overlay(parts["Hotbar"])
    hotbar_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)
    hotbar_slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    hotbar_slot.set_padding(unreal.Margin(12, 8, 12, 8))
    tray_size.set_width_override(780)
    tray_size.set_height_override(150)
    canvas_place(root, tray_size, (0.5, 1), (0.5, 1), (0, -MARGIN, 0, 0), (0.5, 1), True)

    compass = make(unreal.CanvasPanel, "CompassViewport", root)
    compass.set_clipping(unreal.WidgetClipping.CLIP_TO_BOUNDS)
    canvas_place(root, compass, (0.25, 0), (0.75, 0), (0, MARGIN, 0, 104))
    # The rivets sit about 30 pixels from each edge of the 128-pixel source.
    # Keep them inside the fixed corners, away from the stretched center.
    canvas_place(compass, frame(compass, "CompassFrame", compass_frame, (1024, 128), (0.08, 0.30, 0.08, 0.30)),
                 (0, 0), (1, 1), (0, 0, 0, 0))
    caption_size = make(unreal.SizeBox, "CaptionSize", root)
    caption_size.set_width_override(900)
    caption_size.set_content(existing_captions[0])
    canvas_place(root, caption_size, (0.5, 1), (0.5, 1), (0, -300, 0, 0), (0.5, 1), True)
    canvas_place(root, parts["MessageList"], (0.5, 1), (0.5, 1), (0, -150, 0, 0), (0.5, 1), True)
    for child in old_root_children:
        if child.get_parent() == root_overlay:
            if not unreal.VestigeWidgetAuthoringLibrary.remove_named_widget(blueprint, child):
                fail("Could not remove old HUD widget " + child.get_name())

    money_tree = tree_of(MONEY)
    money_text = unreal.find_object(money_tree, "MoneyText") if money_tree else None
    if not money_text:
        fail("Missing WBP_Money's MoneyText.")
    money_text.modify()
    style_text(money_text)
    money_blueprint = unreal.load_asset(MONEY)
    money_blueprint.modify()
    hotbar_tree = tree_of(HOTBAR)
    held_text = unreal.find_object(hotbar_tree, "ItemInHandText") if hotbar_tree else None
    if not held_text:
        fail("Missing WBP_Hotbar's ItemInHandText.")
    held_text.modify()
    style_text(held_text)
    hotbar_blueprint = unreal.load_asset(HOTBAR)
    hotbar_blueprint.modify()
    HudHotbarLabel.configure(hotbar_blueprint)
    hud_defaults = unreal.get_default_object(blueprint.generated_class())
    hud_defaults.modify()
    hud_defaults.set_editor_property("stamina_color", unreal.SlateColor(unreal.LinearColor(0.055, 0.04, 0.025, 1)))
    compile_checked(money_blueprint)
    compile_checked(hotbar_blueprint)
    compile_checked(blueprint)
    save(money_blueprint)
    save(hotbar_blueprint)
    save(blueprint)
    log("HUD composition saved.")


main()
