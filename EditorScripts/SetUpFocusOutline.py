# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Make the focus outline's material, M_FocusOutline, and its instance MI_FocusOutline in /Game/Vestige/Materials
(Docs/Systems/15-EffectsAndFeedback.md, "The focus outline"), and set the instance on BP_HUD's focus marker component.

The material is a post-process pass after the tone mapper. It reads custom depth on two rings round each pixel: a pixel outside the
thing with a hit on the inner ring is the line, and with a hit only on the outer ring the dark edge. Its Strength is 0 and the
instance's is 1, so the weight of the blendable is the fade.
The script states the whole graph, so a rerun gives the same material, and the instance overrides Strength only: tune the constants
below. Run it with the editor closed, after building VestigeEditor. It compiles the material, so it needs a renderer:
UnrealEditor-Cmd <Vestige.uproject> -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -AllowCommandletRendering -unattended -nopause -nosplash.
"Focus outline made." in the log is the sign of success.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

LIB = unreal.MaterialEditingLibrary
FOLDER = "/Game/Vestige/Materials"
MATERIAL = "M_FocusOutline"
INSTANCE = "MI_FocusOutline"
GROUP = "FocusOutline"
HUD = "/Game/Vestige/Blueprints/BP_HUD"

# The tile frame's yellow as it looks on the screen at noon, not the frame's own parameter, and the cards' dark text brown.
LINE_COLOR = "C1B840"
EDGE_COLOR = "42382C"
SCALARS = {
    # Pixels at 1080 lines; the material scales them with the picture's height.
    "LineWidth": 4.0,
    "EdgeWidth": 1.5,
    # How much of the line shows where something stands in front, and how many cm nearer that something must be: the ground at the
    # thing's foot is a little nearer too.
    "CoveredStrength": 0.5,
    "CoveredDepthBias": 25.0,
    # Neutral here and 1 on the instance.
    "Strength": 0.0,
}

OUTLINE_CODE = """
// Nothing drew custom depth where it is as far as the far plane.
const float FarDepth = 1e7;
if (Mask.r < FarDepth)
{
    return Picture.rgb;
}

const int Samples = 16;
const float Step = 6.28318530718 / Samples;
// Custom depth on a ring round this pixel, Radius in pixels at 1080 lines.
struct FRing
{
    float2 ScreenUV;
    float2 Pixel;

    float Read(float Angle, float Radius)
    {
        float2 Offset;
        sincos(Angle, Offset.y, Offset.x);
        float2 RingUV = ViewportUVToSceneTextureUV(ScreenUV + Offset * Radius * Pixel, PPI_CustomDepth);
        return SceneTextureLookup(ClampSceneTextureUV(RingUV, PPI_CustomDepth), PPI_CustomDepth, false).r;
    }
};
FRing Ring;
Ring.ScreenUV = GetViewportUV(Parameters);
// One pixel of a 1080-line picture, as a share of this one.
Ring.Pixel = float2(View.ViewSizeAndInvSize.y * View.ViewSizeAndInvSize.z, 1) / 1080;

float LineHits = 0;
float EdgeHits = 0;
float Depth = Mask.r;
int i;
// The outer ring comes first: nearly all of the screen is far from the thing, hits nothing there, and is done. Half of its samples
// would miss the thin parts, Hob's antennas among them. It is half a step round from the inner ring, so the two together see twice
// the directions.
[unroll]
for (i = 0; i < Samples; i++)
{
    float EdgeDepth = Ring.Read((i + 0.5) * Step, LineWidth + EdgeWidth);
    EdgeHits += EdgeDepth < FarDepth ? 1 : 0;
    Depth = min(Depth, EdgeDepth);
}
[branch]
if (EdgeHits < 1)
{
    return Picture.rgb;
}
[unroll]
for (i = 0; i < Samples; i++)
{
    float LineDepth = Ring.Read(i * Step, LineWidth);
    LineHits += LineDepth < FarDepth ? 1 : 0;
    Depth = min(Depth, LineDepth);
}

// A pinhole in the thing's silhouette, a pixel or two wide, isn't its outside: a line there would be a loose speck.
if (LineHits > Samples - 3)
{
    return Picture.rgb;
}

// At a ring's reach only one direction hits, which softens the rim.
float LineShare = saturate(LineHits / 2);
float Share = max(LineShare, saturate(EdgeHits / 2));
float Covered = SceneDepth.r < Depth - CoveredDepthBias ? CoveredStrength : 1;
float3 Color = lerp(EdgeColor, LineColor, LineShare);
// The picture is sRGB encoded after the tone mapper and the engine converts nothing, so the colours are encoded here.
Color = Color < 0.0031308 ? Color * 12.92 : 1.055 * pow(max(Color, 0.0031308), 1 / 2.4) - 0.055;
return lerp(Picture.rgb, Color, Share * Covered * Strength);
"""


def log(message):
    Shared.log("SetUpFocusOutline", message)


def fail(message):
    Shared.fail("SetUpFocusOutline", message)


def load_or_create(name, cls, factory):
    path = FOLDER + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return Shared.load(path, fail)
    result = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, cls, factory)
    if not result:
        fail("Could not create " + path)
    return result


def node(material, expression_class, x, y, **properties):
    expression = LIB.create_material_expression(material, expression_class, x, y)
    if expression is None:
        fail("Can't create " + expression_class.__name__)
    for name, value in properties.items():
        expression.set_editor_property(name, value)
    return expression


def color(material, name, hex_color, x, y):
    return node(material, unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name, group=GROUP,
                default_value=unreal.LinearColor(*Shared.srgb_to_linear(hex_color, fail), 1.0))


def scene_texture(material, texture_id, x, y):
    return node(material, unreal.MaterialExpressionSceneTexture, x, y, scene_texture_id=texture_id)


def make_material():
    material = load_or_create(MATERIAL, unreal.Material, unreal.MaterialFactoryNew())
    LIB.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    material.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)

    inputs = [("Picture", scene_texture(material, unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, -900, -500), "Color"),
              ("Mask", scene_texture(material, unreal.SceneTextureId.PPI_CUSTOM_DEPTH, -900, -350), "Color"),
              ("SceneDepth", scene_texture(material, unreal.SceneTextureId.PPI_SCENE_DEPTH, -900, -200), "Color"),
              ("LineColor", color(material, "LineColor", LINE_COLOR, -900, -50), ""),
              ("EdgeColor", color(material, "EdgeColor", EDGE_COLOR, -900, 150), "")]
    for row, (name, value) in enumerate(SCALARS.items()):
        inputs.append((name, node(material, unreal.MaterialExpressionScalarParameter, -900, 350 + 100 * row, parameter_name=name,
                                  default_value=value, group=GROUP), ""))

    outline = node(material, unreal.MaterialExpressionCustom, -400, 0, code=OUTLINE_CODE.strip(), description="Focus outline",
                   output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name, _, _ in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    outline.set_editor_property("inputs", pins)
    for name, source, source_output in inputs:
        if not LIB.connect_material_expressions(source, source_output, outline, name):
            fail("Can't connect " + name)
    if not LIB.connect_material_property(outline, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        fail("Can't connect the emissive colour")
    Shared.check_material_compiles(material, fail)
    Shared.save(material, log, fail)
    return material


def make_instance(material):
    instance = load_or_create(INSTANCE, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    LIB.clear_all_material_instance_parameters(instance)
    LIB.set_material_instance_parent(instance, material)
    # Its result isn't an error sign: setting a value the instance already has gives False.
    LIB.set_material_instance_scalar_parameter_value(instance, "Strength", 1.0)
    LIB.update_material_instance(instance)
    if LIB.get_material_instance_scalar_parameter_value(instance, "Strength") != 1.0:
        fail("Can't set Strength on " + INSTANCE)
    Shared.save(instance, log, fail)
    return instance


def set_on_hud(instance):
    blueprint = Shared.load(HUD, fail)
    marker = unreal.get_default_object(blueprint.generated_class()).get_editor_property("focus_marker")
    if Shared.set_property_if_different(marker, "outline_material", instance):
        blueprint.modify()
        Shared.save(blueprint, log, fail)
    log("BP_HUD's marker draws with " + marker.get_editor_property("outline_material").get_path_name())


def main():
    set_on_hud(make_instance(make_material()))
    log("Focus outline made.")


main()
