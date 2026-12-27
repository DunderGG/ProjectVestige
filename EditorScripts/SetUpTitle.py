# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Author the title screen with UnrealEditor-Cmd -run=pythonscript -script=<path to this file>.

WBP_TitleScene is the picture. The painting fills the window in one group laid out in the painting's own pixels
(PaintingCanvas), so everything placed on it shares its scale and crop. WBP_Title is the menu in front of it: the logo and the
choices form a column at the right. BP_TitleHUD names both, and the farm's WBP_Settings. Run SetUpTitleArt.py and then
SetUpTitleMotion.py and SetUpTitleButton.py first, and SetUpTitleAudio.py for the menu sounds.

Run after building VestigeEditor with -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi. SetUpPauseMenu.py uses the
widget helpers.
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
# The strip of clear sky the birds cross (BIRD_BAND in SetUpTitleMotion.py).
BIRDS_POSITION = (320, 70)
BIRDS_SIZE = (540, 140)
# Each plant: where its root stands, where the root is in its square source art, and the size the art is drawn at. The image
# is SWAY_SIDE_PAD wider on each side, so a bent tip isn't cut off. The pad and the drawn sizes are also in
# SetUpTitleMotion.py (SWAY_SIDE_PAD, PLANTS): change both, or the plants are stretched.
PLANT_SOURCE = 1254
SWAY_SIDE_PAD = 10
PLANTS = (
    ("GrassArt", "MI_Title_Grass", (919, 950), (594, 1230), 123),
    ("FlowersArt", "MI_Title_Flowers", (1460, 950), (626, 1188), 106),
)

# The right-hand column, in layout units (1920x1080 at DPI scale 1).
COLUMN_WIDTH = 640
COLUMN_RIGHT_INSET = 49
COLUMN_VERTICAL_INSET = 24
LOGO_SIZE = (640, 360)
LOGO_BOTTOM_GAP = 20
# The height left under the logo and the choices, against the logo's share of 1: it puts the choices where the mockup has
# them.
BELOW_CHOICES_SHARE = 0.29
# A title button is the whole face texture of SetUpTitleButton.py, clear rim included, so it draws a 439 by 88 face. A row is
# the button and the gap around it: the faces stand 22 apart.
BUTTON_WIDTH = 447
BUTTON_PITCH = 110
BUTTON_GAP = 15
# Under the message, so the warning doesn't sit on Cancel.
MESSAGE_GAP = 8
# More than one line of the message at any interface scale (font rounding can add to it), so the choices' minimum height is
# never less than what they need.
MESSAGE_LINE = 40
MAIN_CHOICES = ("ContinueButton", "NewGameButton", "SettingsButton", "QuitButton")

# WBP_Title's menu sounds, made by SetUpTitleAudio.py. They are set here because rebuilding the menu loses them.
MENU_SOUNDS = {
    "navigate_sound": "/Game/Vestige/Audio/UI/S_UI_Navigate",
    "confirm_sound": "/Game/Vestige/Audio/UI/S_UI_Confirm",
    "back_sound": "/Game/Vestige/Audio/UI/S_UI_Back",
    "refused_sound": "/Game/Vestige/Audio/UI/S_UI_Refused",
}

# Colours as sRGB hex, from the mockup (Docs/Design/TitleScreenDesign.md, "First style study").
BACKDROP = "1A2B29"
CREAM = "F1CF9C"
# The root the factory gives a new Widget Blueprint.
NEW_BLUEPRINT_ROOTS = ("CanvasPanel_0", "CanvasPanel")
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


def make_scene(make, parent):
    """The painting and what stands on it, scaled together to cover the window. Takes no input."""
    scale = make(unreal.ScaleBox, "SceneScale", parent)
    scale.set_stretch(unreal.Stretch.SCALE_TO_FILL)
    scale.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    align(scale, unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_FILL)
    painting = make(unreal.SizeBox, "PaintingSize", scale)
    painting.set_width_override(PAINTING_SIZE[0])
    painting.set_height_override(PAINTING_SIZE[1])
    # A window of another ratio crops the sides equally, or the bottom, never the top: the wheel and the heads stay.
    align(painting, unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_TOP)
    canvas = make(unreal.CanvasPanel, "PaintingCanvas", painting)

    def place(name, art, position, size):
        # art is a texture, or a material that moves; the scene widget drives the materials.
        image = make(unreal.Image, name, canvas)
        image.set_brush(image_brush(art, size))
        image.slot.set_position(unreal.Vector2D(*position))
        image.slot.set_size(unreal.Vector2D(*size))

    place("SceneArt", "M_Title_Scene", (0, 0), PAINTING_SIZE)
    place("BirdsArt", "M_Title_Birds", BIRDS_POSITION, BIRDS_SIZE)
    # The wheel is not painted on its tower.
    place("RotorArt", "M_Title_Rotor", (ROTOR_AXLE[0] - ROTOR_SIZE / 2, ROTOR_AXLE[1] - ROTOR_SIZE / 2),
          (ROTOR_SIZE, ROTOR_SIZE))
    for name, material, root, source_root, size in PLANTS:
        scale = size / PLANT_SOURCE
        position = (root[0] - source_root[0] * scale - SWAY_SIDE_PAD, root[1] - source_root[1] * scale)
        place(name, material, position, (size + 2 * SWAY_SIDE_PAD, size))


def load_outdated(load):
    """Loads a Widget Blueprint whose saved tree may lack a binding its native class has gained.

    The load compiles it and logs that as an error, which fails the commandlet although the tree is rebuilt next. So the
    compiler's log is off for the load only; set_defaults still fails on a Blueprint that doesn't compile when done.
    """
    unreal.SystemLibrary.execute_console_command(None, "Log LogBlueprint off")
    try:
        return load()
    finally:
        unreal.SystemLibrary.execute_console_command(None, "Log LogBlueprint default")


def start_widget(name, native_class, temporary_class, root_names):
    """The named Widget Blueprint with an empty tree, and the function that adds a widget to it.

    Each tree edit can compile the Blueprint, so it has the temporary parent until all the native class's bindings exist.
    The caller reparents it to the native class when its tree is done. root_names are the names the tree's root can have.
    """
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", temporary_class)
    blueprint = load_outdated(lambda: asset(UI, name, unreal.WidgetBlueprint, factory))
    if isinstance(unreal.get_default_object(blueprint.generated_class()), native_class):
        unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, temporary_class)
    tree = unreal.load_object(None, "{0}/{1}.{1}:WidgetTree".format(UI, name))
    blueprint.modify()
    library = unreal.VestigeWidgetAuthoringLibrary
    # Only the first found is the root. The others can be its children, which go with it.
    for root_name in tuple(root_names) + NEW_BLUEPRINT_ROOTS:
        root = unreal.find_object(tree, root_name)
        if root:
            if not library.remove_named_widget(blueprint, root):
                raise RuntimeError("Could not remove " + root_name)
            break

    def make(cls, widget_name, parent):
        widget = library.add_named_widget(blueprint, cls, widget_name, parent)
        if not widget:
            raise RuntimeError("Could not create " + widget_name)
        return widget

    return blueprint, make


def make_title_scene():
    blueprint, make = start_widget("WBP_TitleScene", unreal.VestigeTitleSceneWidget, unreal.CommonUserWidget,
                                   ("Background",))
    # The plain fill stands behind the painting, so the menu still reads if the art is missing.
    background = make(unreal.Border, "Background", None)
    background.set_brush_color(color(BACKDROP))
    background.set_padding(unreal.Margin(0, 0, 0, 0))
    background.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    background.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    background.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    make_scene(make, background)
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigeTitleSceneWidget)
    return set_defaults(blueprint)


def load_menu_sounds():
    """The menu sounds that are imported. A menu without them is silent, not broken."""
    sounds = {}
    for name, path in MENU_SOUNDS.items():
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            sounds[name] = Shared.load(path)
        else:
            unreal.log_warning("SetUpTitle: " + path + " is missing; run SetUpTitleAudio.py first")
    return sounds


def label(make, name, size, parent):
    """A centred, wrapping text of the menus."""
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


def choice(make, name, parent, width=None):
    """A choice's button in a row of its own. The row is as wide as its parent, or width wide and centred."""
    # A SizeBox whose button is collapsed takes no room, gap included.
    box = make(unreal.SizeBox, name + "Size", parent)
    box.set_min_desired_height(BUTTON_PITCH)
    if width is not None:
        box.set_width_override(width)
        align(box, unreal.HorizontalAlignment.H_ALIGN_CENTER)
    button = make(unreal.EditorAssetLibrary.load_blueprint_class(UI + "/WBP_TitleButton"), name, box)
    align(button, unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_FILL)
    button.slot.set_padding(unreal.Margin(0, BUTTON_GAP / 2, 0, BUTTON_GAP / 2))


def make_title(back, context):
    blueprint, make = start_widget("WBP_Title", unreal.VestigeTitleWidget, unreal.CommonActivatableWidget,
                                   ("Background", "TitleLayers"))

    # No full-window fill: the picture is a widget of its own behind this one.
    layers = make(unreal.Overlay, "TitleLayers", None)
    width = make(unreal.SizeBox, "ColumnWidth", layers)
    width.set_width_override(COLUMN_WIDTH)
    align(width, unreal.HorizontalAlignment.H_ALIGN_RIGHT, unreal.VerticalAlignment.V_ALIGN_FILL)
    width.slot.set_padding(unreal.Margin(0, COLUMN_VERTICAL_INSET, COLUMN_RIGHT_INSET, COLUMN_VERTICAL_INSET))
    column = make(unreal.VerticalBox, "ContentColumn", width)

    # The class requires TitleText and writes it. The logo is the title, so the text stays collapsed.
    label(make, "TitleText", 40, column).set_visibility(unreal.SlateVisibility.COLLAPSED)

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

    buttons_width = make(unreal.SizeBox, "ChoicesWidth", column)
    align(buttons_width, unreal.HorizontalAlignment.H_ALIGN_CENTER)
    buttons_width.set_width_override(BUTTON_WIDTH)
    # The ordinary choices and the confirmation take the same height, so the logo above them doesn't move between them.
    buttons_width.set_min_desired_height(len(MAIN_CHOICES) * BUTTON_PITCH + MESSAGE_LINE + MESSAGE_GAP)
    buttons = make(unreal.VerticalBox, "Choices", buttons_width)
    align(buttons, vertical=unreal.VerticalAlignment.V_ALIGN_CENTER)

    below = make(unreal.Spacer, "BelowChoices", column)
    fill(below, BELOW_CHOICES_SHARE)

    for name in MAIN_CHOICES:
        choice(make, name, buttons)
    # Below the ordinary choices; during confirmation they are collapsed, so the warning leads Cancel and Replace.
    message = label(make, "MessageText", 22, buttons)
    message.slot.set_padding(unreal.Margin(0, 0, 0, MESSAGE_GAP))
    # It stands on the painting, sometimes on its brightest parts. An outline reads there, and leaves nothing behind when the
    # message is empty, as a plate would.
    font = message.get_editor_property("font")
    outline = font.get_editor_property("outline_settings")
    outline.set_editor_property("outline_size", 2)
    outline.set_editor_property("outline_color", color(BACKDROP))
    font.set_editor_property("outline_settings", outline)
    message.set_editor_property("font", font)
    for name in ("CancelButton", "ReplaceButton"):
        choice(make, name, buttons)
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigeTitleWidget)
    return set_defaults(blueprint, input_mapping=context, back_action=back, **load_menu_sounds())


def make_blueprint(name, parent, **properties):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    blueprint = asset(BLUEPRINTS, name, unreal.Blueprint, factory)
    return set_defaults(blueprint, **properties)


def main():
    title = make_title(*configure_input())
    scene = make_title_scene()
    layout = unreal.EditorAssetLibrary.load_blueprint_class(UI + "/WBP_Layout")
    settings = unreal.EditorAssetLibrary.load_blueprint_class(UI + "/WBP_Settings")
    farm = unreal.load_object(None, "/Game/Maps/L_Farm.L_Farm")
    if not farm:
        raise RuntimeError("Missing farm map")
    hud = make_blueprint("BP_TitleHUD", unreal.VestigeTitleHUD, layout_widget_class=layout,
                         title_widget_class=title, scene_widget_class=scene, settings_widget_class=settings,
                         farm_map=farm)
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


if __name__ == "__main__":
    main()
