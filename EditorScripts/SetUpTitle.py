# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Author the title screen with UnrealEditor-Cmd -run=pythonscript -script=<path to this file>.

The painting fills the window in one group laid out in the painting's own pixels (PaintingCanvas), so everything placed on
it shares its scale and crop. The logo and the choices form a column at the right. Run SetUpTitleArt.py first.

Run after building VestigeEditor with -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
INPUT = "/Game/Vestige/Input"
BLUEPRINTS = "/Game/Vestige/Blueprints"
TITLE_MAP = "/Game/Maps/L_Title"
ART = UI + "/Title"

# The painting and what is placed on it, in the painting's pixels.
PAINTING_SIZE = (1672, 941)
ROTOR_AXLE = (242, 91)
ROTOR_SIZE = 166

# The right-hand column, in layout units (1920x1080 at DPI scale 1).
COLUMN_WIDTH = 640
COLUMN_RIGHT_INSET = 49
COLUMN_VERTICAL_INSET = 24
LOGO_SIZE = (640, 360)
LOGO_BOTTOM_GAP = 20
# The height left under the logo and the choices, against the logo's share of 1: it puts the choices near the mockup's.
BELOW_CHOICES_SHARE = 0.78
BUTTON_WIDTH = 439
# A row is its button and the gap around it, so the visible face is BUTTON_PITCH - BUTTON_GAP high.
BUTTON_PITCH = 68
BUTTON_GAP = 14
# Under the message, so the warning doesn't sit on Cancel.
MESSAGE_GAP = 8
# More than one line of the message at any interface scale (font rounding can add to it), so the choices' minimum height is
# never less than what they need.
MESSAGE_LINE = 34
MAIN_CHOICES = ("ContinueButton", "NewGameButton", "QuitButton")

# Colours as sRGB hex, from the mockup (Docs/TitleScreenDesign.md, "First style study").
BACKDROP = "1A2B29"
BRASS = "DAAC61"
CREAM = "F1CF9C"
PLATE_OPACITY = 0.82
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def asset(folder, name, cls, factory):
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return Shared.load(path)
    result = TOOLS.create_asset(name, folder, cls, factory)
    if not result:
        raise RuntimeError("Could not create " + path)
    return result


def configure_input():
    back = asset(INPUT, "IA_TitleBack", unreal.InputAction, unreal.InputAction_Factory())
    back.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
    Shared.save(back)
    context = asset(INPUT, "IMC_Title", unreal.InputMappingContext, unreal.InputMappingContext_Factory())
    context.unmap_all()
    for key in ("Escape", "Gamepad_FaceButton_Right"):
        context.map_key(back, Shared.make_key(key))
    Shared.save(context)
    return back, context


def set_defaults(blueprint, **properties):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        raise RuntimeError(blueprint.get_name() + " failed to compile: " + status)
    cls = blueprint.generated_class()
    defaults = unreal.get_default_object(cls)
    defaults.modify()
    for name, value in properties.items():
        defaults.set_editor_property(name, value)
    Shared.save(blueprint)
    return cls


def color(hex_color, alpha=1.0):
    return unreal.LinearColor(*Shared.srgb_to_linear(hex_color), alpha)


def vector2(x, y):
    size = unreal.DeprecateSlateVector2D()
    size.set_editor_property("x", x)
    size.set_editor_property("y", y)
    return size


def image_brush(name, size):
    brush = unreal.SlateBrush()
    brush.set_editor_property("resource_object", Shared.load(ART + "/" + name))
    brush.set_editor_property("image_size", vector2(*size))
    return brush


def plate_brush():
    outline = unreal.SlateBrushOutlineSettings()
    outline.set_editor_property("corner_radii", unreal.Vector4(18, 18, 18, 18))
    outline.set_editor_property("color", unreal.SlateColor(color(BRASS)))
    outline.set_editor_property("width", 2)
    outline.set_editor_property("rounding_type", unreal.SlateBrushRoundingType.FIXED_RADIUS)
    brush = unreal.SlateBrush()
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.ROUNDED_BOX)
    brush.set_editor_property("tint_color", unreal.SlateColor(color(BACKDROP, PLATE_OPACITY)))
    brush.set_editor_property("outline_settings", outline)
    return brush


def align(widget, horizontal=None, vertical=None):
    if horizontal is not None:
        widget.slot.set_horizontal_alignment(horizontal)
    if vertical is not None:
        widget.slot.set_vertical_alignment(vertical)


def fill(widget, share):
    size = unreal.SlateChildSize()
    size.set_editor_property("size_rule", unreal.SlateSizeRule.FILL)
    size.set_editor_property("value", share)
    widget.slot.set_size(size)


def make_scene(make, layers):
    """The painting and what stands on it, scaled together to cover the window. Takes no input."""
    scale = make(unreal.ScaleBox, "SceneScale", layers)
    scale.set_stretch(unreal.Stretch.SCALE_TO_FILL)
    scale.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    align(scale, unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_FILL)
    painting = make(unreal.SizeBox, "PaintingSize", scale)
    painting.set_width_override(PAINTING_SIZE[0])
    painting.set_height_override(PAINTING_SIZE[1])
    # A window of another ratio crops the sides equally, or the bottom, never the top: the wheel and the heads stay.
    align(painting, unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_TOP)
    canvas = make(unreal.CanvasPanel, "PaintingCanvas", painting)

    def place(name, texture, position, size):
        image = make(unreal.Image, name, canvas)
        image.set_brush(image_brush(texture, size))
        image.slot.set_position(unreal.Vector2D(*position))
        image.slot.set_size(unreal.Vector2D(*size))

    place("SceneArt", "T_Title_Scene", (0, 0), PAINTING_SIZE)
    # The wheel is not painted on its tower. It stands at rest here.
    place("RotorArt", "T_Title_Rotor", (ROTOR_AXLE[0] - ROTOR_SIZE / 2, ROTOR_AXLE[1] - ROTOR_SIZE / 2),
          (ROTOR_SIZE, ROTOR_SIZE))


def make_title(back, context):
    factory = unreal.WidgetBlueprintFactory()
    # Each tree edit can compile the Blueprint. Require the native bindings only once all parts exist.
    factory.set_editor_property("parent_class", unreal.CommonActivatableWidget)
    blueprint = asset(UI, "WBP_Title", unreal.WidgetBlueprint, factory)
    if isinstance(unreal.get_default_object(blueprint.generated_class()), unreal.VestigeTitleWidget):
        unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.CommonActivatableWidget)
    tree = unreal.load_object(None, UI + "/WBP_Title.WBP_Title:WidgetTree")
    blueprint.modify()
    library = unreal.VestigeWidgetAuthoringLibrary
    for name in ("Background", "CanvasPanel_0", "CanvasPanel"):
        root = unreal.find_object(tree, name)
        if root and not library.remove_named_widget(blueprint, root):
            raise RuntimeError("Could not remove " + name)

    def make(cls, name, parent):
        widget = library.add_named_widget(blueprint, cls, name, parent)
        if not widget:
            raise RuntimeError("Could not create " + name)
        return widget

    def label(name, size, parent):
        widget = make(unreal.TextBlock, name, parent)
        font = widget.get_editor_property("font")
        font.set_editor_property("size", size)
        widget.set_editor_property("font", font)
        widget.set_editor_property("auto_wrap_text", True)
        widget.set_editor_property("justification", unreal.TextJustify.CENTER)
        widget.set_color_and_opacity(unreal.SlateColor(color(CREAM)))
        widget.set_shadow_offset(unreal.Vector2D(1, 2))
        widget.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0.8))
        return widget

    # The plain fill stands behind the painting, so the menu still reads if the art is missing.
    background = make(unreal.Border, "Background", None)
    background.set_brush_color(color(BACKDROP))
    background.set_padding(unreal.Margin(0, 0, 0, 0))
    background.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    background.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    layers = make(unreal.Overlay, "TitleLayers", background)
    make_scene(make, layers)

    width = make(unreal.SizeBox, "ColumnWidth", layers)
    width.set_width_override(COLUMN_WIDTH)
    align(width, unreal.HorizontalAlignment.H_ALIGN_RIGHT, unreal.VerticalAlignment.V_ALIGN_FILL)
    width.slot.set_padding(unreal.Margin(0, COLUMN_VERTICAL_INSET, COLUMN_RIGHT_INSET, COLUMN_VERTICAL_INSET))
    column = make(unreal.VerticalBox, "ContentColumn", width)

    # The class requires TitleText and writes it. The logo is the title, so the text stays collapsed.
    label("TitleText", 40, column).set_visibility(unreal.SlateVisibility.COLLAPSED)

    # The logo takes the height the choices leave and shrinks when that is short, so the choices keep their size.
    logo_scale = make(unreal.ScaleBox, "LogoScale", column)
    logo_scale.set_stretch(unreal.Stretch.SCALE_TO_FIT)
    logo_scale.set_stretch_direction(unreal.StretchDirection.DOWN_ONLY)
    logo_scale.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    fill(logo_scale, 1.0)
    logo_scale.slot.set_padding(unreal.Margin(0, 0, 0, LOGO_BOTTOM_GAP))
    logo = make(unreal.Image, "LogoArt", logo_scale)
    logo.set_brush(image_brush("T_Title_Logo", LOGO_SIZE))
    align(logo, unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_BOTTOM)

    plate = make(unreal.Border, "ButtonPlate", column)
    plate.set_brush(plate_brush())
    # The message's empty line is most of the bottom margin in the ordinary choices.
    plate.set_padding(unreal.Margin(24, 18, 24, 8))
    align(plate, unreal.HorizontalAlignment.H_ALIGN_CENTER)
    buttons_width = make(unreal.SizeBox, "ChoicesWidth", plate)
    buttons_width.set_width_override(BUTTON_WIDTH)
    # The ordinary choices and the confirmation take the same height, so the logo above them doesn't move between them.
    buttons_width.set_min_desired_height(len(MAIN_CHOICES) * BUTTON_PITCH + MESSAGE_LINE + MESSAGE_GAP)
    buttons = make(unreal.VerticalBox, "Choices", buttons_width)
    align(buttons, vertical=unreal.VerticalAlignment.V_ALIGN_CENTER)

    below = make(unreal.Spacer, "BelowChoices", column)
    fill(below, BELOW_CHOICES_SHARE)

    button_class = unreal.EditorAssetLibrary.load_blueprint_class(UI + "/WBP_SettingButton")

    def choice(name):
        # A SizeBox whose button is collapsed takes no room, gap included.
        box = make(unreal.SizeBox, name + "Size", buttons)
        box.set_min_desired_height(BUTTON_PITCH)
        button = make(button_class, name, box)
        align(button, unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_FILL)
        button.slot.set_padding(unreal.Margin(0, BUTTON_GAP / 2, 0, BUTTON_GAP / 2))

    # A later Settings button goes between New game and Quit; the logo gives up its height.
    for name in MAIN_CHOICES:
        choice(name)
    # Below the ordinary choices; during confirmation they are collapsed, so the warning leads Cancel and Replace.
    label("MessageText", 18, buttons).slot.set_padding(unreal.Margin(0, 0, 0, MESSAGE_GAP))
    for name in ("CancelButton", "ReplaceButton"):
        choice(name)
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigeTitleWidget)
    return set_defaults(blueprint, input_mapping=context, back_action=back)


def make_blueprint(name, parent, **properties):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    blueprint = asset(BLUEPRINTS, name, unreal.Blueprint, factory)
    return set_defaults(blueprint, **properties)


def main():
    title = make_title(*configure_input())
    layout = unreal.EditorAssetLibrary.load_blueprint_class(UI + "/WBP_Layout")
    farm = unreal.load_object(None, "/Game/Maps/L_Farm.L_Farm")
    if not farm:
        raise RuntimeError("Missing farm map")
    hud = make_blueprint("BP_TitleHUD", unreal.VestigeTitleHUD, layout_widget_class=layout,
                         title_widget_class=title, farm_map=farm)
    mode = make_blueprint("BP_TitleGameMode", unreal.VestigeTitleGameMode, hud_class=hud)
    levels = unreal.EditorLoadingAndSavingUtils
    if unreal.EditorAssetLibrary.does_asset_exist(TITLE_MAP):
        world = levels.load_map(TITLE_MAP)
        changed = world.get_world_settings().get_editor_property("default_game_mode") != mode
    else:
        changed = True
        world = levels.new_blank_map(False)
        actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        if not actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100)):
            raise RuntimeError("Could not place the player start")
    # Saving a map rewrites the file even when nothing differs, so save it only for a change.
    if changed:
        world.get_world_settings().set_editor_property("default_game_mode", mode)
        if not levels.save_map(world, TITLE_MAP):
            raise RuntimeError("Could not save " + TITLE_MAP)
    Shared.log("SetUpTitle", "Saved title screen; map {0}.".format("saved" if changed else "unchanged"))


main()
