# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build the title screen's enamel button: M_Title_Face, its two instances and WBP_TitleButton.

The face is a box brush: Slate keeps the brush's left and right ends at their shape and stretches the middle. For a
texture brush the ends are a share of the texture's own pixel size, so they would be drawn several times too large. For a
material brush they are a share of the brush's image size (FSlateMaterialResource), so the face is a material that only
draws its texture, and the large texture still gives sharp ends on a 4K screen.

The lamp sits on its own, 14% across, so it lights without moving the label. Under the label is a smaller line, the detail,
which stays collapsed until the game gives it a text (the saved day on Continue), so the label alone stands in the middle.
The button's C++ class picks the face, lamp and text colour of the four looks; this script only fills them in.

Run after SetUpTitleArt.py, with VestigeEditor built, and before SetUpTitle.py. Rerunnable. Headless, with the editor
closed:
UnrealEditor-Cmd.exe <Vestige.uproject> -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
The run ends with exit code 1 even when it works, because the menus that use the button don't compile while it is rebuilt.
"Built WBP_TitleButton" in the log is the sign of success.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

UI = "/Game/Vestige/UI"
ART = UI + "/Title"
WIDGET = "WBP_TitleButton"

# The face texture, and inside it in texture pixels: the height of the drawn face, and the end that must keep its shape
# (the rounded end with its rivet), measured from the texture's side.
FACE_TEXTURE = (1658, 308)
FACE_ART_HEIGHT = 285
FACE_END = 230
# The drawn face's height in layout units (1920x1080 at DPI scale 1), from the mockup's ruler: faces about 439 by 88. The
# button is the whole texture at that scale, the clear rim included: 447 by 95. SetUpTitle.py gives the button that size.
FACE_HEIGHT = 88
FACE_IMAGE_SIZE = (round(FACE_TEXTURE[0] * FACE_HEIGHT / FACE_ART_HEIGHT),
                   round(FACE_TEXTURE[1] * FACE_HEIGHT / FACE_ART_HEIGHT))

LAMP_SIZE = 40
LAMP_ACROSS = 0.14
# The same on both sides, so the label stays centred and clear of the lamp.
LABEL_PADDING = 86
# Capitals about 34 px high at 1080p.
LABEL_FONT_SIZE = 36
# Capitals about 17 px high at 1080p and 12.6 at 1280x800.
DETAIL_FONT_SIZE = 18
# The label's line is taller than its capitals, so the detail moves up into it. The room below lifts both lines, so the
# detail's descenders stay clear of the rim.
DETAIL_RISE = 10
DETAIL_ROOM_BELOW = 6

# sRGB hex, from the mockup (Docs/Design/TitleScreenDesign.md, "First style study").
CREAM = "F1CF9C"
DARK = "142E13"
WHITE = "FFFFFF"

# The four looks: the face, how much it is darkened, the lamp, and the texts' colour and opacity. Slate draws a disabled
# widget at 45% opacity. The face keeps its own, or the scenery shows through it, and is darkened instead; the texts and
# lamp get Slate's fade.
LOOKS = {
    "available": ("MI_Title_ButtonGreen", 1.0, "T_Title_LampOff", CREAM, 1.0),
    "focused": ("MI_Title_ButtonCream", 1.0, "T_Title_LampOn", DARK, 1.0),
    "pressed": ("MI_Title_ButtonCream", 0.5, "T_Title_LampOn", DARK, 1.0),
    "disabled": ("MI_Title_ButtonGreen", 0.3, "T_Title_LampOff", CREAM, 1.0),
}
# The names UVestigeTitleButton and FVestigeTitleButtonStyle give these.
LOOK_PROPERTY = "{0}_look"
FACE_FIELD = "Face"
LAMP_FIELD = "Lamp"
LABEL_FIELD = "LabelColor"

FACES = {"MI_Title_ButtonGreen": "T_Title_ButtonGreen", "MI_Title_ButtonCream": "T_Title_ButtonCream"}


def log(message):
    Shared.log("SetUpTitleButton", message)


def fail(message):
    Shared.fail("SetUpTitleButton", message)


def load_or_create(folder, name, cls, factory):
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return Shared.load(path, fail)
    result = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, cls, factory)
    if not result:
        fail("Could not create " + path)
    return result


def color(hex_color, alpha=1.0):
    return unreal.LinearColor(*Shared.srgb_to_linear(hex_color), alpha)


def make_face_materials():
    library = unreal.MaterialEditingLibrary
    material = load_or_create(ART, "M_Title_Face", unreal.Material, unreal.MaterialFactoryNew())
    library.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    art = library.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -300, 0)
    art.set_editor_property("parameter_name", "Art")
    art.set_editor_property("texture", Shared.load(ART + "/" + FACES["MI_Title_ButtonGreen"], fail))
    for output, target in (("RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR), ("A", unreal.MaterialProperty.MP_OPACITY)):
        if not library.connect_material_property(art, output, target):
            fail("Can't connect to " + str(target))
    library.recompile_material(material)
    Shared.save(material, log, fail)
    for name, texture in FACES.items():
        instance = load_or_create(ART, name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        library.set_material_instance_parent(instance, material)
        wanted = Shared.load(ART + "/" + texture, fail)
        # The setter returns False even when it works, so read the value back.
        library.set_material_instance_texture_parameter_value(instance, "Art", wanted)
        if library.get_material_instance_texture_parameter_value(instance, "Art") != wanted:
            fail("Could not give {0} its texture".format(name))
        library.update_material_instance(instance)
        Shared.save(instance, log, fail)


def brush(resource, size, tint=1.0):
    result = unreal.SlateBrush()
    result.set_editor_property("resource_object", Shared.load(ART + "/" + resource, fail))
    image_size = unreal.DeprecateSlateVector2D()
    image_size.set_editor_property("x", size[0])
    image_size.set_editor_property("y", size[1])
    result.set_editor_property("image_size", image_size)
    result.set_editor_property("tint_color", unreal.SlateColor(unreal.LinearColor(tint, tint, tint, 1.0)))
    return result


def face_brush(name, tint):
    result = brush(name, FACE_IMAGE_SIZE, tint)
    result.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    # Left and right only: the whole height scales with the button.
    end = FACE_END / FACE_TEXTURE[0]
    result.set_editor_property("margin", unreal.Margin(end, 0.0, end, 0.0))
    return result


def make_tree():
    """WBP_TitleButton with its tree built anew, under the native class."""
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.CommonUserWidget)
    blueprint = load_or_create(UI, WIDGET, unreal.WidgetBlueprint, factory)
    # Each tree edit can compile the Blueprint, so it has a parent without bindings until they all exist.
    if isinstance(unreal.get_default_object(blueprint.generated_class()), unreal.VestigeTitleButton):
        unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.CommonUserWidget)
    tree = unreal.load_object(None, "{0}/{1}.{1}:WidgetTree".format(UI, WIDGET))
    blueprint.modify()
    library = unreal.VestigeWidgetAuthoringLibrary
    root = unreal.find_object(tree, "Layers")
    if root and not library.remove_named_widget(blueprint, root):
        fail("Could not remove the old tree")

    def make(cls, name, parent):
        widget = library.add_named_widget(blueprint, cls, name, parent)
        if not widget:
            fail("Could not create " + name)
        return widget

    def stretch(widget):
        widget.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
        widget.slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)

    layers = make(unreal.Overlay, "Layers", None)

    face = make(unreal.Border, "Highlight", layers)
    stretch(face)
    face.set_editor_property("show_effect_when_disabled", False)
    face.set_brush(face_brush(*LOOKS["available"][:2]))
    face.set_padding(unreal.Margin(LABEL_PADDING, 0, LABEL_PADDING, 0))
    face.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    face.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)

    texts = make(unreal.VerticalBox, "Texts", face)

    def text(name, size):
        widget = make(unreal.TextBlock, name, texts)
        font = widget.get_editor_property("font")
        font.set_editor_property("size", size)
        font.set_editor_property("typeface_font_name", "Bold")
        widget.set_editor_property("font", font)
        widget.set_editor_property("justification", unreal.TextJustify.CENTER)
        widget.set_color_and_opacity(unreal.SlateColor(color(CREAM)))
        return widget

    text("LabelText", LABEL_FONT_SIZE)
    detail = text("DetailText", DETAIL_FONT_SIZE)
    detail.slot.set_padding(unreal.Margin(0, -DETAIL_RISE, 0, DETAIL_ROOM_BELOW))
    detail.set_visibility(unreal.SlateVisibility.COLLAPSED)

    lamp_layer = make(unreal.CanvasPanel, "LampLayer", layers)
    lamp_layer.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    stretch(lamp_layer)
    lamp = make(unreal.Image, "Lamp", lamp_layer)
    lamp.set_brush(brush(LOOKS["available"][2], (LAMP_SIZE, LAMP_SIZE)))
    anchors = unreal.Anchors()
    for end in ("minimum", "maximum"):
        anchors.set_editor_property(end, unreal.Vector2D(LAMP_ACROSS, 0.5))
    lamp.slot.set_anchors(anchors)
    lamp.slot.set_alignment(unreal.Vector2D(0.5, 0.5))
    lamp.slot.set_position(unreal.Vector2D(0, 0))
    lamp.slot.set_size(unreal.Vector2D(LAMP_SIZE, LAMP_SIZE))

    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigeTitleButton)
    return blueprint


def look_style(face, tint, lamp, label, opacity):
    # The struct's fields are EditDefaultsOnly, which Python can't set one by one on a struct it made, so the whole
    # struct is read from its text form.
    text = "({0}={1},{2}={3},{4}={5})".format(
        FACE_FIELD, face_brush(face, tint).export_text(), LAMP_FIELD, brush(lamp, (LAMP_SIZE, LAMP_SIZE)).export_text(),
        LABEL_FIELD, color(label, opacity).export_text())
    style = unreal.VestigeTitleButtonStyle()
    style.import_text(text)
    wanted = style.get_editor_property("face").get_editor_property("resource_object")
    if wanted is None or style.get_editor_property("lamp").get_editor_property("resource_object") is None:
        fail("Could not read a look from " + text)
    return style


def main():
    make_face_materials()
    blueprint = make_tree()
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("{0} failed to compile: {1}".format(WIDGET, status))
    # After the reparent: it gives the class defaults anew.
    defaults = unreal.get_default_object(blueprint.generated_class())
    defaults.modify()
    for look, values in LOOKS.items():
        defaults.set_editor_property(LOOK_PROPERTY.format(look), look_style(*values))
    # Common UI's own button background draws nothing; without a style it draws the engine's grey one.
    defaults.set_editor_property("style", unreal.EditorAssetLibrary.load_blueprint_class(UI + "/CBS_SettingRow"))
    Shared.save(blueprint, log, fail)
    log("Built {0}: face {1}x{2}, lamp {3}.".format(WIDGET, FACE_IMAGE_SIZE[0], FACE_IMAGE_SIZE[1], LAMP_SIZE))


main()
