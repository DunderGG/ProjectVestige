# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Give M_FarmSoil its dry look (Docs/GameDesign.md section 12, "Dry soil and thirsty crops"), headless, with the
editor closed. Run Art/Blender/make_dry_soil_cracks.py and SetUpGroundPBR.py first.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpDrySoil.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

1. Imports Art/Export/T_DrySoilCracks.png (R is the cracks) as a linear BC4 mask in the World group.
2. M_FarmSoil (the tile's water is per-instance custom data 3, its contamination 4):
       the DryColor/WetColor blend's alpha = water ^ WaterColorExponent (roughness keeps the plain water)
       Dry    = 1 - ceil(water)            (1 only at water 0)
       Mask   = T_DrySoilCracks.R * DryCrackStrength * lerp(1, DryCrackContaminatedScale, ceil(contamination)) * Dry
       Base   = lerp(blend with the ground detail, DryCrackColor, Mask)
       Cue    = lerp(ContaminationDryBrightness, 1, ceil(water))
       Base Color = MF_ContaminationCracks(Base / Cue) * Cue
   The function mixes its input towards the magenta by its crack mask, so dividing the input by Cue and multiplying the
   output by it dims only the magenta: the soil comes out unchanged, and the function itself (and so the untilled
   placeholder tiles) isn't edited.
The tuning is the constants below; change one and run the script again. A rerun writes only what differs.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder
from EditorScripts import SetUpGroundPBR as GroundPBR
from EditorScripts import Shared

MATERIAL = "/Game/Vestige/Materials/M_FarmSoil"
INSTANCE = "/Game/Vestige/Materials/MI_FarmSoil_Tilled"
TEXTURE_FOLDER = "/Game/Vestige/Textures"
TEXTURE_NAME = "T_DrySoilCracks"
SOURCE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Export",
                                       TEXTURE_NAME + ".png"))
TEXTURE_SPAN_CM = 400.0  # one repeat of the mask on the ground (make_contamination_cracks.TEXTURE_SPAN_M)
MARKER = "DrySoil v1"
WATER_CUSTOM_DATA_INDEX = 3  # FarmTileLooks::WaterCustomDataIndex
CONTAMINATION_CUSTOM_DATA_INDEX = 4  # FarmTileLooks::ContaminationCustomDataIndex
GROUP = "DrySoil"

SCALARS = {
    "WaterColorExponent": 0.32,  # one watering of two is 80 % of the way from dry to soaked
    "DryCrackStrength": 0.80,
    "DryCrackContaminatedScale": 0.65,  # under the magenta; a little fainter than clean, so dry soil still reads as dry
    "ContaminationDryBrightness": 0.65,  # the magenta on dry soil, of its brightness on watered soil (linear)
}
CRACK_COLOR = ("DryCrackColor", "4A3524")  # sRGB
DRY_COLOR = ("DryColor", "B08E66")  # sRGB; the parameter the material already has

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
BASE_COLOR = unreal.MaterialProperty.MP_BASE_COLOR


def log(message):
    Shared.log("SetUpDrySoil", message)


def fail(message):
    Shared.fail("SetUpDrySoil", message)


def linear_color(hex_color):
    return unreal.LinearColor(*Shared.srgb_to_linear(hex_color, fail), 1.0)


def same_color(a, b):
    return all(abs(x - y) <= 1e-4 for x, y in ((a.r, b.r), (a.g, b.g), (a.b, b.b)))


def import_mask():
    path = TEXTURE_FOLDER + "/" + TEXTURE_NAME
    if not os.path.isfile(SOURCE):
        fail("Missing " + SOURCE + ": run Art/Blender/make_dry_soil_cracks.py first")
    texture = Shared.load(path, fail) if ASSETS.does_asset_exist(path) else None
    imported = texture is None or not GroundPBR.source_matches(texture, path, SOURCE)
    if imported:
        task = Shared.create_asset_import_task(SOURCE, TEXTURE_FOLDER, TEXTURE_NAME, save=False)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        texture = Shared.load(path, fail)
    if not isinstance(texture, unreal.Texture2D):
        fail("Expected Texture2D at " + path)
    changes = Shared.set_properties_if_different(texture, (
        ("srgb", False),
        ("compression_settings", unreal.TextureCompressionSettings.TC_ALPHA),
        ("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD),
        ("address_x", unreal.TextureAddress.TA_WRAP),
        ("address_y", unreal.TextureAddress.TA_WRAP),
        ("never_stream", False)))
    if imported or changes:
        Shared.save(texture, log, fail)
    log("fact %s size=%dx%d srgb=%s compression=%s group=%s" % (
        path, texture.blueprint_get_size_x(), texture.blueprint_get_size_y(), texture.get_editor_property("srgb"),
        texture.get_editor_property("compression_settings"), texture.get_editor_property("lod_group")))
    return texture


def statistics(material):
    """Compiles the material; needs -AllowCommandletRendering."""
    Shared.check_material_compiles(material, fail)
    return LIB.get_statistics(material)


def log_statistics(label, stats):
    log("fact %s M_FarmSoil pixel shader instructions %d, vertex %d, samplers %d, pixel texture samples %d" % (
        label, stats.num_pixel_shader_instructions, stats.num_vertex_shader_instructions, stats.num_samplers,
        stats.num_pixel_texture_samples))


def parameter(expressions, kind, name):
    matches = [e for e in expressions
               if isinstance(e, kind) and str(e.get_editor_property("parameter_name")) == name]
    if len(matches) != 1:
        fail("Expected one parameter %s on M_FarmSoil, found %d" % (name, len(matches)))
    return matches[0]


def inputs_of(material, node):
    return list(LIB.get_inputs_for_material_expression(material, node))


def only(nodes, what):
    if len(nodes) != 1:
        fail("Expected one %s on M_FarmSoil, found %d" % (what, len(nodes)))
    return nodes[0]


def find_graph(material):
    """The nodes SetUpGroundPBR.py left that this script builds on: (colour blend, detailed colour, cracks call, the
    call's input name)."""
    expressions = LIB.get_material_expressions(material)
    marker = GroundPBR.FARM_SOIL_CALL_MARKER
    call = only([e for e in expressions if isinstance(e, unreal.MaterialExpressionMaterialFunctionCall)
                 and marker in (e.get_editor_property("desc") or "")], "marked MF_ContaminationCracks call")
    detailed = only([e for e in expressions if isinstance(e, unreal.MaterialExpressionMultiply)
                     and marker in (e.get_editor_property("desc") or "")], "marked ground detail Multiply")
    # The same node name SetUpGroundPBR.py relies on, checked here by what feeds it.
    blend = only([e for e in expressions if e.get_name() == "MaterialExpressionLinearInterpolate_0"],
                 "DryColor/WetColor blend")
    feeders = {str(e.get_editor_property("parameter_name")) for e in inputs_of(material, blend)
               if isinstance(e, unreal.MaterialExpressionVectorParameter)}
    if feeders != {"DryColor", "WetColor"}:
        fail("MaterialExpressionLinearInterpolate_0 is fed by %s, not DryColor and WetColor" % sorted(feeders))
    names = [str(n) for n in LIB.get_material_expression_input_names(call)]
    fed = [name for name, node in zip(names, inputs_of(material, call)) if node is not None]
    if len(fed) != 1:
        fail("Expected one connected input on the cracks call, found %s of %s" % (fed, names))
    return blend, detailed, call, fed[0]


def build(material, texture):
    blend, detailed, call, call_input = find_graph(material)
    if inputs_of(material, call).count(detailed) != 1 or LIB.get_material_property_input_node(
            material, BASE_COLOR) != call:
        fail("M_FarmSoil isn't wired as SetUpGroundPBR.py leaves it: detail -> cracks call -> Base Color")
    material.modify()
    g = GroundPBR.Graph(material)

    def scalar(name, x, y):
        return g.node(unreal.MaterialExpressionScalarParameter, x, y, MARKER + ": tuning", parameter_name=name,
                      default_value=SCALARS[name], group=GROUP)

    def custom_data(index, x, y, note):
        raw = g.node(unreal.MaterialExpressionPerInstanceCustomData, x, y, MARKER + ": " + note,
                     data_index=index, const_default_value=0.0)
        clamped = g.node(unreal.MaterialExpressionSaturate, x + 200, y)
        g.connect(raw, clamped)
        return clamped

    def lerp(x, y, a, b, alpha, note, **properties):
        node = g.node(unreal.MaterialExpressionLinearInterpolate, x, y, MARKER + ": " + note, **properties)
        if a is not None:
            g.connect(a, node, "A")
        if b is not None:
            g.connect(b, node, "B")
        g.connect(alpha, node, "Alpha")
        return node

    def ceil(source, x, y):
        node = g.node(unreal.MaterialExpressionCeil, x, y)
        g.connect(source, node)
        return node

    water = custom_data(WATER_CUSTOM_DATA_INDEX, -2000, 2600, "the tile's water, 0 dry to 1 soaked")
    curve = g.node(unreal.MaterialExpressionPower, -1550, 2600,
                   MARKER + ": water ^ WaterColorExponent, so one watering already looks moist")
    g.connect(water, curve, "Base")
    g.connect(scalar("WaterColorExponent", -1800, 2720), curve, "Exp")
    g.connect(curve, blend, "Alpha")

    wet = ceil(water, -1550, 2850)
    dry = g.node(unreal.MaterialExpressionOneMinus, -1350, 2850, MARKER + ": 1 only at water 0")
    g.connect(wet, dry)
    contaminated = ceil(custom_data(CONTAMINATION_CUSTOM_DATA_INDEX, -2000, 3050, "the tile's contamination"),
                        -1550, 3050)
    scale = lerp(-1350, 3050, None, scalar("DryCrackContaminatedScale", -1550, 3150), contaminated,
                 "contaminated tiles show the dry cracks fainter", const_a=1.0)

    uv = GroundPBR.world_uv(g, TEXTURE_SPAN_CM, -2500, 3400, MARKER + ": the dry crack mask, by world position")
    sample = g.node(unreal.MaterialExpressionTextureSampleParameter2D, -1550, 3400, MARKER + ": dry crack mask",
                    parameter_name="DryCrackMask", texture=texture,
                    sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_ALPHA,
                    sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS, group=GROUP)
    g.connect(uv, sample, "UVs")
    strength = g.node(unreal.MaterialExpressionMultiply, -1100, 3200)
    g.connect(sample, strength, "A", "R")
    g.connect(scalar("DryCrackStrength", -1350, 3280), strength, "B")
    on_dry = g.op(unreal.MaterialExpressionMultiply, -900, 3100, strength, scale)
    mask = g.op(unreal.MaterialExpressionMultiply, -700, 3000, on_dry, dry)
    color = g.node(unreal.MaterialExpressionVectorParameter, -700, 3200, MARKER + ": tuning",
                   parameter_name=CRACK_COLOR[0], default_value=linear_color(CRACK_COLOR[1]), group=GROUP)
    cracked = g.node(unreal.MaterialExpressionLinearInterpolate, -450, 3000,
                     MARKER + ": dry cracks over the soil, under the contamination magenta")
    g.connect(detailed, cracked, "A")
    g.connect(color, cracked, "B", "RGB")
    g.connect(mask, cracked, "Alpha")

    cue = lerp(-450, 3400, scalar("ContaminationDryBrightness", -700, 3450), None, wet,
               "the magenta's brightness: dimmed on dry soil, full on watered", const_b=1.0)
    divided = g.op(unreal.MaterialExpressionDivide, -200, 3100, cracked, cue,
                   desc=MARKER + ": divided here and multiplied after the call, so only the magenta is dimmed")
    g.connect(divided, call, call_input)
    dimmed = g.op(unreal.MaterialExpressionMultiply, 200, 3100, call, cue,
                  desc=MARKER + ": the soil back to itself, the magenta at Cue")
    if not LIB.connect_material_property(dimmed, "", BASE_COLOR):
        fail("Can't connect M_FarmSoil's Base Color")


def tune(material, texture):
    """Brings the parameters to the constants above. Returns whether anything changed."""
    expressions = LIB.get_material_expressions(material)
    wanted = [(unreal.MaterialExpressionScalarParameter, name, value) for name, value in SCALARS.items()]
    wanted += [(unreal.MaterialExpressionVectorParameter, name, linear_color(hex_color))
               for name, hex_color in (CRACK_COLOR, DRY_COLOR)]
    changed = False
    for kind, name, value in wanted:
        node = parameter(expressions, kind, name)
        have = node.get_editor_property("default_value")
        current = same_color(have, value) if isinstance(value, unreal.LinearColor) else abs(have - value) <= 1e-4
        if not current:
            node.modify()
            node.set_editor_property("default_value", value)
            log("set %s" % name)
            changed = True
    mask = parameter(expressions, unreal.MaterialExpressionTextureSampleParameter2D, "DryCrackMask")
    return Shared.set_property_if_different(mask, "texture", texture) or changed


def tune_instance():
    """MI_FarmSoil_Tilled inherits the master's values; an override of one of ours would hide the tuning."""
    instance = Shared.load(INSTANCE, fail)
    changed = False
    for entry in instance.get_editor_property("vector_parameter_values"):
        name = str(entry.get_editor_property("parameter_info").get_editor_property("name"))
        log("fact MI_FarmSoil_Tilled overrides %s = %s" % (name, entry.get_editor_property("parameter_value")))
        for wanted_name, hex_color in (CRACK_COLOR, DRY_COLOR):
            value = linear_color(hex_color)
            if name == wanted_name and not same_color(entry.get_editor_property("parameter_value"), value):
                LIB.set_material_instance_vector_parameter_value(instance, name, value)
                changed = True
    for entry in instance.get_editor_property("scalar_parameter_values"):
        log("fact MI_FarmSoil_Tilled overrides %s = %s" % (
            entry.get_editor_property("parameter_info").get_editor_property("name"),
            entry.get_editor_property("parameter_value")))
    if changed:
        LIB.update_material_instance(instance)
        Shared.save(instance, log, fail)


def main():
    texture = import_mask()
    material = Shared.load(MATERIAL, fail)
    log_statistics("before:", statistics(material))
    built = any(MARKER in (e.get_editor_property("desc") or "") for e in LIB.get_material_expressions(material))
    if not built:
        build(material, texture)
    changed = tune(material, texture)
    if changed or not built:
        log_statistics("after:", statistics(material))
        Shared.save(material, log, fail)
    else:
        log("M_FarmSoil already has " + MARKER + " with this tuning")
    tune_instance()
    node = LIB.get_material_property_input_node(material, BASE_COLOR)
    log("fact M_FarmSoil Base Color <- %s, expressions %d, used with instanced static meshes %s" % (
        node.get_name(), len(LIB.get_material_expressions(material)),
        material.get_editor_property("used_with_instanced_static_meshes")))
    log("done")


if __name__ == "__main__":
    main()
