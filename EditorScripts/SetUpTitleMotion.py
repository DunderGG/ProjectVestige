# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build the materials that move the title picture: the windmill wheel, birds and nearest plants, and the wind in the painted
crops and the farmer's ponytail.

M_Title_Scene (the painting), M_Title_Rotor, M_Title_Sway (with MI_Title_Grass and MI_Title_Flowers) and
M_Title_Birds, in /Game/Vestige/UI/Title. All are translucent UI materials on the material's own time,
so they move while the game clock is held and cost the game thread nothing. Each has a scalar Motion, 0 at rest and by default, which UVestigeTitleSceneWidget sets from reduced motion.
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
SWAY_AMPLITUDE = 8.0
SWAY_SIDE_PAD = 10.0
# Two periods that don't divide each other, so the sway doesn't plainly repeat, and the slower one's share.
SWAY_PERIODS = (5.0, 7.3)
SWAY_SECOND_SHARE = 0.35
# The height of the root in the texture, from the top: the sway grows from nothing there to the tips.
SWAY_ROOT_V = 1230.0 / 1254.0
# Each plant: its texture, the size its art is drawn at (also in SetUpTitle.py's PLANTS: change both, or it is stretched), and
# how long after the gust reaches the flowers it bends.
PLANTS = {
    "MI_Title_Grass": ("T_Title_Grass", 123.0, 0.5),
    "MI_Title_Flowers": ("T_Title_Flowers", 106.0, 0.0),
}

# The birds fly inside an image of this size, as SetUpTitle.py places it.
BIRD_BAND = (540.0, 140.0)
# A bird's cell as drawn; the seconds one crossing takes; the seconds from one visit to the next, and the most a visit can be
# late within that.
BIRD_SIZE = 32.0
BIRD_FLIGHT = 6.5
BIRD_CYCLE = 34.0
BIRD_MAX_DELAY = 18.0

# The wind in the painting. T_Title_WindMask (Art/Title/make_title_wind_mask.py) says what moves: red the crop field,
# green the farmer's ponytail, blue the painted plants in front, alpha when each plant answers. The amplitudes are the
# furthest a point moves, in the painting's pixels; 0 stops that one.
CROP_AMPLITUDE = 10.0
PLANT_AMPLITUDE = 8.0
# How much lighter the leaves turn where a gust passes over the field; 0 stops it.
CROP_SHADE = 0.22
# The mask's alpha holds each plant's delay as a share of this; also PLANT_MAX_DELAY in make_title_wind_mask.py.
PLANT_MAX_DELAY = 4.0
# The two rates a plant nods at.
PLANT_PERIODS = (3.6, 2.3)
HAIR_AMPLITUDE = 3.0
# Where the ponytail is tied, also HAIR_TIE in make_title_wind_mask.py.
HAIR_TIE = (402.0, 337.0)
PAINTING_SIZE = (1672.0, 941.0)
# Seconds. A gust crosses the field, leaves rustle in it at two rates, and the hair swings at two more.
GUST_PERIOD = 7.3
RUSTLE_PERIODS = (5.0, 3.5)
HAIR_PERIODS = (2.7, 1.7)
# Seconds the ponytail answers a gust late.
HAIR_DELAY = 0.4

# Each pixel is read from where the wind has carried it from. The waves' lengths (the divisors of P and R) are in pixels.
SCENE_CODE = """
const float Turn = 6.28318530718;
float2 P = UV * float2(Width, Height);
// The wind blows right to left, the way the painted ponytail streams. A gust front crosses with it, calm between.
float Front = pow(saturate(sin(Turn * (frac(Time / GustPeriod) + P.x / 620 - P.y / 900))), 1.5);
// Waves several plants wide, travelling with the gust.
float Rustle = 0.65 * sin(Turn * (frac(Time / RustleA) + P.x / 220 - P.y / 160))
    + 0.35 * sin(Turn * (frac(Time / RustleB) + P.x / 140 - P.y / 110));
// Bent downwind, most where the front is: the wave the eye follows across the field.
float Lean = CropAmplitude * Mask.r * (0.2 + 0.8 * Front) * (0.75 + 0.25 * Rustle);
float2 Offset = float2(-Lean, 0.1 * Lean);
// The ponytail swings about the tie in the same gust, a moment later, the loose ends trailing a little.
float HairGust = 0.35 + 0.65 * pow(saturate(sin(Turn * (frac((Time - HairDelay) / GustPeriod)
    + TieX / 620 - TieY / 900))), 1.5);
float2 FromTie = P - float2(TieX, TieY);
float R = max(length(FromTie), 1);
float Swing = HairAmplitude * Mask.g * HairGust * (0.75 * sin(Turn * (frac(Time / HairA) - R / 400))
    + 0.25 * sin(Turn * (frac(Time / HairB) - R / 250)));
Offset += Swing * float2(-FromTie.y, FromTie.x) / R;
// Each painted plant nods as one piece in the gust, at its own moment. The leafy branches, high at the right, bob up and
// down about their stems; the flowers below lean sideways.
float T = Time - saturate((PlantPhase - 0.25) / 0.75) * PlantMaxDelay;
float PlantGust = 0.45 + 0.55 * pow(saturate(sin(Turn * frac(T / GustPeriod))), 1.5);
float Nod = PlantGust * (0.25 + 0.75 * (0.7 * sin(Turn * frac(T / PlantA)) + 0.3 * sin(Turn * frac(T / PlantB))));
float2 Way = (P.x > 1470 && P.y < 642) ? float2(-0.4, 0.9) : float2(-1, 0.25);
Offset += PlantAmplitude * Mask.b * Nod * Way;
// Heads and sprigs cut by the painting's edge read a little past it: mirrored back, so the edge row isn't smeared.
float2 From = UV - Motion * Offset / float2(Width, Height);
return min(abs(From), 2 - abs(From));
"""

ROTOR_CODE = """
float Angle = Motion * frac(Time / Period) * 6.28318530718;
float2 P = UV - 0.5;
float S = sin(Angle);
float C = cos(Angle);
return float2(P.x * C - P.y * S, P.x * S + P.y * C) + 0.5;
"""

# The leaves turn their lighter sides up where the front passes. Exactly the painting's colour at rest.
SHADE_CODE = """
const float Turn = 6.28318530718;
float2 P = UV * float2(Width, Height);
float Front = pow(saturate(sin(Turn * (frac(Time / GustPeriod) + P.x / 620 - P.y / 900))), 1.5);
float Flicker = 0.8 + 0.2 * sin(Turn * (frac(Time / RustleB) + P.x / 70 - P.y / 45));
return Color * (1 + Motion * CropShade * Mask.r * Front * Flicker);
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
        for name, *_ in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        node.set_editor_property("inputs", pins)
        for name, source, *source_output in inputs:
            self.connect(source, node, name, *source_output)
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
    return art


def make_scene():
    g = Graph("M_Title_Scene")
    mask = g.node(unreal.MaterialExpressionTextureSampleParameter2D, -900, -350, parameter_name="WindMask",
                  texture=Shared.load(ART + "/T_Title_WindMask", fail))
    # The mask is imported without sRGB; the default colour sampler would not compile with it.
    mask.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    scalars = (("CropAmplitude", CROP_AMPLITUDE), ("HairAmplitude", HAIR_AMPLITUDE), ("Width", PAINTING_SIZE[0]),
               ("Height", PAINTING_SIZE[1]), ("TieX", HAIR_TIE[0]), ("TieY", HAIR_TIE[1]),
               ("GustPeriod", GUST_PERIOD), ("RustleA", RUSTLE_PERIODS[0]), ("RustleB", RUSTLE_PERIODS[1]),
               ("HairA", HAIR_PERIODS[0]), ("HairB", HAIR_PERIODS[1]), ("HairDelay", HAIR_DELAY),
               ("PlantAmplitude", PLANT_AMPLITUDE), ("PlantMaxDelay", PLANT_MAX_DELAY), ("PlantA", PLANT_PERIODS[0]),
               ("PlantB", PLANT_PERIODS[1]), ("CropShade", CROP_SHADE))
    common = common_inputs(g)
    values = {name: g.scalar(name, value, -900, 100 + 80 * index) for index, (name, value) in enumerate(scalars)}
    inputs = common + [("Mask", mask), ("PlantPhase", mask, "A")] + [
        (name, node) for name, node in values.items() if name != "CropShade"]
    uv = g.custom(SCENE_CODE, unreal.CustomMaterialOutputType.CMOT_FLOAT2, -600, -100, inputs, "Wind in crops, plants and hair")
    art = draw_art(g, uv, "T_Title_Scene")
    shade_inputs = common + [("Mask", mask), ("Color", art, "RGB")] + [
        (name, values[name]) for name in ("Width", "Height", "GustPeriod", "RustleB", "CropShade")]
    shade = g.custom(SHADE_CODE, unreal.CustomMaterialOutputType.CMOT_FLOAT3, 0, -100, shade_inputs, "Leaves turning")
    g.output(shade, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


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


make_scene()
make_rotor()
make_sway()
make_birds()
log("Built the title's materials.")
