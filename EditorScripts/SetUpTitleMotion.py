# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build the materials that move the title picture's windmill wheel, birds and nearest plants.

M_Title_Rotor, M_Title_Sway (with MI_Title_Grass and MI_Title_Flowers) and M_Title_Birds, in /Game/Vestige/UI/Title. All are
translucent UI materials on the material's own time, so they move while the game clock is held and cost the game thread
nothing. Each has a scalar Motion, 0 at rest and by default, which UVestigeTitleSceneWidget sets from reduced motion.
Distances and sizes are in the painting's pixels, as SetUpTitle.py places them.

Run after SetUpTitleArt.py and before SetUpTitle.py. Rerunnable: each material's graph is built anew. Headless, with the
editor closed:
UnrealEditor-Cmd.exe <Vestige.uproject> -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

ART = "/Game/Vestige/UI/Title"
LIB = unreal.MaterialEditingLibrary

# One turn of the wheel, in seconds.
ROTOR_PERIOD = 24.0

# The plants. SWAY_SIDE_PAD is the room SetUpTitle.py leaves on each side of the art, so a bent tip isn't cut off.
SWAY_AMPLITUDE = 4.0
SWAY_SIDE_PAD = 10.0
# Two periods that don't divide each other, so the sway doesn't plainly repeat, and the slower one's share.
SWAY_PERIODS = (5.0, 7.3)
SWAY_SECOND_SHARE = 0.35
# The height of the root in the texture, from the top: the sway grows from nothing there to the tips.
SWAY_ROOT_V = 1230.0 / 1254.0
# Each plant: its texture, the size its art is drawn at (also in SetUpTitle.py's PLANTS: change both, or it is stretched), and
# how long after the grass it bends.
PLANTS = {
    "MI_Title_Grass": ("T_Title_Grass", 123.0, 0.0),
    "MI_Title_Flowers": ("T_Title_Flowers", 106.0, 0.5),
}

# The birds fly inside an image of this size, as SetUpTitle.py places it.
BIRD_BAND = (540.0, 140.0)
# A bird's cell as drawn; the seconds one crossing takes; the seconds from one visit to the next, and the most a visit can be
# late within that.
BIRD_SIZE = 32.0
BIRD_FLIGHT = 6.5
BIRD_CYCLE = 34.0
BIRD_MAX_DELAY = 18.0

ROTOR_CODE = """
float Angle = Motion * frac(Time / Period) * 6.28318530718;
float2 P = UV - 0.5;
float S = sin(Angle);
float C = cos(Angle);
return float2(P.x * C - P.y * S, P.x * S + P.y * C) + 0.5;
"""

SWAY_CODE = """
// The image is SidePad wider on each side than the art it draws.
float U = (UV.x * (ArtSize + 2 * SidePad) - SidePad) / ArtSize;
// Nothing at the root, all of it at the tip, and no kink where the bend starts.
float Height = saturate((RootV - UV.y) / RootV);
float T = Time - Delay;
float Wind = lerp(sin(6.28318530718 * frac(T / PeriodA)), sin(6.28318530718 * frac(T / PeriodB)), SecondShare);
return float2(U + Motion * Amplitude / ArtSize * Height * Height * Wind, UV.y);
"""

# Three birds in one image. The atlas holds three poses side by side; Shoulder is where the body stays put in each.
BIRDS_CODE = """
const float2 Band = float2(BandWidth, BandHeight);
const float2 Shoulder[3] = { float2(402, 375) / 724, float2(374, 367) / 724, float2(380, 362) / 724 }; // up, glide, down
float2 Dx = ddx(UV) * Band / BirdSize / float2(3, 1);
float2 Dy = ddy(UV) * Band / BirdSize / float2(3, 1);
float Visit = floor(Time / Cycle);
float Late = frac(sin(Visit * 12.9898) * 43758.5453) * MaxDelay;    // irregular visits
float4 Out = 0;
for (int i = 0; i < 3; i++)
{
    // Each bird's own chance numbers for this visit, so three never fly as an evenly spaced row.
    float Seed = Visit * 3 + i;
    float3 Chance = frac(sin(Seed * float3(78.233, 39.346, 11.135)) * 43758.5453);
    // At least 0.4 s apart: all fly at one speed, so two that start together would overlap all the way.
    float Start = i * 1.0 + Chance.x * 0.6;
    float P = (Time - Visit * Cycle - Late - Start) / Flight;
    if (P < 0 || P >= 1) continue;
    float Lift = (Chance.y - 0.5) * 30;
    float Size = BirdSize * lerp(0.82, 1.08, Chance.z);
    float2 Pos = float2(lerp(33, Band.x - 26, P), 131 * P * P - 141.4 * P + 77 + Lift);
    float Beat = floor(frac((Time + i * 0.37) / 1.6) * 16);         // 0.1 s poses, then a long glide
    int Pose = (Beat < 8 && fmod(Beat, 4) == 0) ? 0 : (Beat < 8 && fmod(Beat, 4) == 2) ? 2 : 1;
    float2 Cell = (UV * Band - Pos) / Size + Shoulder[Pose];
    if (any(Cell < 0) || any(Cell > 1)) continue;
    float4 S = Texture2DSampleGrad(Atlas, AtlasSampler, float2((Cell.x + Pose) / 3, Cell.y), Dx, Dy);
    S.a *= smoothstep(0, 0.08, P) * (1 - smoothstep(0.92, 1, P));
    Out = S.a > Out.a ? S : Out;
}
return float4(Out.rgb, Out.a * Motion);
"""


def log(message):
    Shared.log("SetUpTitleMotion", message)


def fail(message):
    Shared.fail("SetUpTitleMotion", message)


def load_or_create(name, cls, factory):
    path = ART + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return Shared.load(path, fail)
    result = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, ART, cls, factory)
    if not result:
        fail("Could not create " + path)
    return result


class Graph:
    """One material's graph, built anew, failing on the first connection the editing library refuses."""

    def __init__(self, name):
        self.material = load_or_create(name, unreal.Material, unreal.MaterialFactoryNew())
        LIB.delete_all_material_expressions(self.material)
        self.material.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
        self.material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)

    def node(self, expression_class, x, y, **properties):
        expression = LIB.create_material_expression(self.material, expression_class, x, y)
        if expression is None:
            fail("Can't create " + expression_class.__name__)
        for name, value in properties.items():
            expression.set_editor_property(name, value)
        return expression

    def scalar(self, name, value, x, y):
        return self.node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=value)

    def connect(self, source, target, target_input="", source_output=""):
        if not LIB.connect_material_expressions(source, source_output, target, target_input):
            fail("Can't connect %s to %s.%s" % (source.get_name(), target.get_name(), target_input or "(input)"))

    def custom(self, code, output_type, x, y, inputs, description):
        """A Custom node running code, with inputs given as (name, source node) pairs."""
        node = self.node(unreal.MaterialExpressionCustom, x, y, code=code.strip(), output_type=output_type,
                         description=description)
        pins = []
        for name, _ in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        node.set_editor_property("inputs", pins)
        for name, source in inputs:
            self.connect(source, node, name)
        return node

    def output(self, source, material_property, source_output=""):
        if not LIB.connect_material_property(source, source_output, material_property):
            fail("Can't connect to " + str(material_property))

    def finish(self):
        LIB.recompile_material(self.material)
        Shared.save(self.material, log, fail)


def common_inputs(g):
    return [("UV", g.node(unreal.MaterialExpressionTextureCoordinate, -900, -200)),
            ("Time", g.node(unreal.MaterialExpressionTime, -900, -100)),
            ("Motion", g.scalar("Motion", 0.0, -900, 0))]


def draw_art(g, uv, texture):
    """The texture parameter Art, sampled at uv, as the material's colour and opacity."""
    art = g.node(unreal.MaterialExpressionTextureSampleParameter2D, -300, -100, parameter_name="Art",
                 texture=Shared.load(ART + "/" + texture, fail))
    g.connect(uv, art, "UVs")
    g.output(art, unreal.MaterialProperty.MP_EMISSIVE_COLOR, "RGB")
    g.output(art, unreal.MaterialProperty.MP_OPACITY, "A")


def make_rotor():
    g = Graph("M_Title_Rotor")
    inputs = common_inputs(g) + [("Period", g.scalar("Period", ROTOR_PERIOD, -900, 100))]
    uv = g.custom(ROTOR_CODE, unreal.CustomMaterialOutputType.CMOT_FLOAT2, -600, -100, inputs, "Turn about the hub")
    draw_art(g, uv, "T_Title_Rotor")
    g.finish()


def make_sway():
    g = Graph("M_Title_Sway")
    texture, size, delay = PLANTS["MI_Title_Grass"]
    scalars = (("ArtSize", size), ("Delay", delay), ("Amplitude", SWAY_AMPLITUDE), ("SidePad", SWAY_SIDE_PAD),
               ("RootV", SWAY_ROOT_V), ("PeriodA", SWAY_PERIODS[0]), ("PeriodB", SWAY_PERIODS[1]),
               ("SecondShare", SWAY_SECOND_SHARE))
    inputs = common_inputs(g) + [(name, g.scalar(name, value, -900, 100 + 80 * index))
                                 for index, (name, value) in enumerate(scalars)]
    uv = g.custom(SWAY_CODE, unreal.CustomMaterialOutputType.CMOT_FLOAT2, -600, -100, inputs, "Bend from the root")
    draw_art(g, uv, texture)
    g.finish()
    for name, (texture, size, delay) in PLANTS.items():
        instance = load_or_create(name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        LIB.set_material_instance_parent(instance, g.material)
        # These return False even when they set the value, so read the values back.
        LIB.set_material_instance_texture_parameter_value(instance, "Art", Shared.load(ART + "/" + texture, fail))
        LIB.set_material_instance_scalar_parameter_value(instance, "ArtSize", size)
        LIB.set_material_instance_scalar_parameter_value(instance, "Delay", delay)
        LIB.update_material_instance(instance)
        art = LIB.get_material_instance_texture_parameter_value(instance, "Art")
        if (art is None or art.get_name() != texture
                or abs(LIB.get_material_instance_scalar_parameter_value(instance, "ArtSize") - size) > 0.001
                or abs(LIB.get_material_instance_scalar_parameter_value(instance, "Delay") - delay) > 0.001):
            fail("Parameters did not stick on " + name)
        Shared.save(instance, log, fail)


def make_birds():
    g = Graph("M_Title_Birds")
    atlas = g.node(unreal.MaterialExpressionTextureObjectParameter, -900, -300, parameter_name="Art",
                   texture=Shared.load(ART + "/T_Title_Birds", fail))
    scalars = (("BandWidth", BIRD_BAND[0]), ("BandHeight", BIRD_BAND[1]), ("BirdSize", BIRD_SIZE),
               ("Flight", BIRD_FLIGHT), ("Cycle", BIRD_CYCLE), ("MaxDelay", BIRD_MAX_DELAY))
    inputs = common_inputs(g) + [("Atlas", atlas)] + [(name, g.scalar(name, value, -900, 100 + 80 * index))
                                                      for index, (name, value) in enumerate(scalars)]
    birds = g.custom(BIRDS_CODE, unreal.CustomMaterialOutputType.CMOT_FLOAT4, -500, -100, inputs, "Three birds")
    colour = g.node(unreal.MaterialExpressionComponentMask, -250, -150, r=True, g=True, b=True, a=False)
    opacity = g.node(unreal.MaterialExpressionComponentMask, -250, 0, r=False, g=False, b=False, a=True)
    g.connect(birds, colour)
    g.connect(birds, opacity)
    g.output(colour, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.output(opacity, unreal.MaterialProperty.MP_OPACITY)
    g.finish()


make_rotor()
make_sway()
make_birds()
log("Built the title's materials.")
