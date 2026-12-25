# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import and wire the CC0 ground PBR maps used by the Landscape and farm soil.

Brown Mud supplies broad Landscape PBR detail; Gravel Floor adds a PathDirt-weighted road surface.
Where the paint weight is zero the three gravel samples use coarse mips.

Run with the editor closed:
    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpGroundPBR.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

Source maps are retained at Art/Export/GroundPBR. Imported textures use a 2048 maximum size,
world-aligned UVs, no displacement, and the existing layer, wetness, and contamination branches.
The Gravel Floor sources are 2048 px PNG downscales of Poly Haven's 4K maps (Mitchell filter, as
Unreal's own MaxTextureSize resize); Brown Mud and Farm Soil keep their 4K sources.
The OpenGL Gravel Floor normal's green channel is flipped on import for Unreal.
"""

import hashlib
import json
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
SOURCE_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Export", "GroundPBR"))
TEXTURE_DIR = "/Game/Vestige/Materials/GroundPBR"
GRAPH_MARKER = "GroundPBR graph v1"
LANDSCAPE_GRAVEL_MARKER = "GroundPBR LandscapeGravel graph v1"
LANDSCAPE_ROAD_LAYER = "PathDirt"
GRAVEL_MIP_MARKER = "Gravel mips: "
GRAVEL_MIP_BIAS = 11.0  # log2 of the 2048 px texture cap
FARM_SOIL_CALL_MARKER = "GroundPBR FarmSoilCallInput v1"
FARM_SOIL_DETAIL_MARKER = "GroundPBR FarmSoil detail tuning v1"
FARM_SOIL_NORMAL_STRENGTH = 0.20
FARM_SOIL_ROUGHNESS_OFFSET = 0.12
PARAMETER_TOLERANCE = 0.0001

SETS = {
    "BrownMud": {
        "repeat_cm": 130.0,
        "albedo_gain": (8.9, 11.0, 14.3),
        "albedo_strength": 0.28,
        "files": {
            "BaseColor": "brown_mud_diff_4k.jpg",
            "Normal": "brown_mud_nor_dx_4k.jpg",
            "ARM": "brown_mud_arm_4k.jpg",
        },
    },
    "FarmSoil": {
        "repeat_cm": 200.0,
        "albedo_gain": (10.3, 20.0, 50.0),
        "albedo_strength": 0.32,
        "files": {
            "BaseColor": "farm_soil_diff_4k.jpg",
            "Normal": "farm_soil_nor_dx_4k.jpg",
            "ARM": "farm_soil_arm_4k.jpg",
        },
    },
    "GravelFloor": {
        "repeat_cm": 230.0,
        # Inverse linear mean of the 4K original, sampled every 16 pixels; the 2K file's mean is within 2%.
        "albedo_gain": (2.57, 3.81, 6.46),
        "albedo_strength": 0.45,
        "files": {
            "BaseColor": "gravel_floor_diff_2k.png",
            "NormalGL": "gravel_floor_nor_gl_2k.png",
            "Roughness": "gravel_floor_rough_2k.png",
        },
    },
}


def log(message):
    Shared.log("SetUpGroundPBR", message)


def fail(message):
    Shared.fail("SetUpGroundPBR", message)


def save(asset):
    Shared.save(asset, log, fail)


def asset_path(name):
    return TEXTURE_DIR + "/" + name


def source_matches(texture, path, source):
    data = texture.get_editor_property("asset_import_data")
    filename = data.get_first_filename() if data else ""
    if not filename or os.path.normcase(os.path.abspath(filename)) != os.path.normcase(source):
        return False

    # UE exposes the resolved filename on the texture and the import MD5 in its registry tag.
    tag = ASSETS.find_asset_data(path).get_tag_value("AssetImportData")
    try:
        records = json.loads(tag or "[]")
    except json.JSONDecodeError:
        return False
    if not isinstance(records, list) or len(records) != 1 or not isinstance(records[0], dict):
        return False
    digest = hashlib.md5(usedforsecurity=False)
    with open(source, "rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest() == str(records[0].get("FileMD5")).lower()


def import_map(set_name, map_name, filename):
    source = os.path.join(SOURCE_DIR, filename)
    if not os.path.isfile(source):
        fail("Missing source map " + source)
    if not ASSETS.does_directory_exist(TEXTURE_DIR):
        ASSETS.make_directory(TEXTURE_DIR)
    name = "T_" + set_name + "_" + map_name
    path = asset_path(name)
    texture = Shared.load(path, fail) if ASSETS.does_asset_exist(path) else None
    if texture is not None and not isinstance(texture, unreal.Texture2D):
        fail("Expected Texture2D at " + path)
    imported = texture is None or not source_matches(texture, path, source)
    if imported:
        task = Shared.create_asset_import_task(source, TEXTURE_DIR, name, save=False)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        texture = Shared.load(path, fail)
        if not isinstance(texture, unreal.Texture2D):
            fail("Import did not create Texture2D: " + path)
    if map_name == "BaseColor":
        compression = unreal.TextureCompressionSettings.TC_DEFAULT
        srgb = True
    elif map_name in ("Normal", "NormalGL"):
        compression = unreal.TextureCompressionSettings.TC_NORMALMAP
        srgb = False
    else:
        compression = unreal.TextureCompressionSettings.TC_MASKS
        srgb = False
    flip_green = map_name == "NormalGL"
    changes = Shared.set_properties_if_different(texture, (
            ("srgb", srgb),
            ("compression_settings", compression),
            ("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE),
            ("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD),
            ("address_x", unreal.TextureAddress.TA_WRAP),
            ("address_y", unreal.TextureAddress.TA_WRAP),
            ("flip_green_channel", flip_green),
            ("max_texture_size", 2048),
            ("never_stream", False)))
    if imported or changes:
        save(texture)
    width, height = texture.blueprint_get_size_x(), texture.blueprint_get_size_y()
    log("fact %s.%s source=%s size=%dx%d runtime_max=2048 srgb=%s compression=%s flip_green=%s mips=%s group=%s wrap=XY" % (
        set_name, map_name, filename, width, height, srgb, compression,
        flip_green,
        texture.get_editor_property("mip_gen_settings"), texture.get_editor_property("lod_group")))
    return texture


class Graph:
    def __init__(self, material):
        self.material = material

    def node(self, expression_class, x, y, comment=None, **properties):
        expression = LIB.create_material_expression(self.material, expression_class, x, y)
        if expression is None:
            fail("Can't create " + expression_class.__name__)
        for name, value in properties.items():
            expression.set_editor_property(name, value)
        if comment:
            expression.set_editor_property("desc", comment)
        return expression

    def connect(self, source, target, input_name="", output_name=""):
        if not LIB.connect_material_expressions(source, output_name, target, input_name):
            fail("Can't connect %s to %s.%s" % (source.get_name(), target.get_name(), input_name or "(input)"))

    def op(self, expression_class, x, y, a, b=None, **properties):
        expression = self.node(expression_class, x, y, **properties)
        self.connect(a, expression, "A")
        if b is not None:
            self.connect(b, expression, "B")
        return expression

    def component(self, source, x, y, **channels):
        expression = self.node(unreal.MaterialExpressionComponentMask, x, y, **channels)
        self.connect(source, expression)
        return expression


def world_uv(g, repeat_cm, x, y, note):
    world = g.node(unreal.MaterialExpressionWorldPosition, x, y, note)
    local = g.node(unreal.MaterialExpressionTruncateLWC, x + 180, y)
    g.connect(world, local)
    xy = g.component(local, x + 360, y, r=True, g=True, b=False, a=False)
    uv = g.node(unreal.MaterialExpressionMultiply, x + 550, y, const_b=1.0 / repeat_cm,
                desc="World-aligned XY UVs; one repeat per %.0f cm" % repeat_cm)
    g.connect(xy, uv, "A")
    return uv


def texture_sample(g, texture, parameter, sampler_type, uv, x, y):
    sample = g.node(unreal.MaterialExpressionTextureSampleParameter2D, x, y,
                    "GroundPBR graph v1: " + parameter,
                    parameter_name=parameter, texture=texture, sampler_type=sampler_type)
    g.connect(uv, sample, "UVs")
    return sample


def add_pbr(material, set_name, prefix, base_property, roughness_property, normal_property,
            ao_property, metallic_property):
    expressions = LIB.get_material_expressions(material)
    if any(GRAPH_MARKER in (expression.get_editor_property("desc") or "") for expression in expressions):
        log(material.get_name() + " already has " + GRAPH_MARKER)
        if set_name == "FarmSoil":
            upgrade_farm_soil_call_input(material)
            upgrade_farm_soil_detail(material)
        return

    settings = SETS[set_name]
    maps = {name: Shared.load(asset_path("T_%s_%s" % (set_name, name)), fail)
            for name in ("BaseColor", "Normal", "ARM")}
    color_root = LIB.get_material_property_input_node(material, base_property)
    roughness_root = LIB.get_material_property_input_node(material, roughness_property)
    if color_root is None or roughness_root is None:
        fail("Missing existing base color or roughness input on " + material.get_name())
    graph = Graph(material)
    y = -1000 if prefix == "Landscape" else 1600
    uv = world_uv(graph, settings["repeat_cm"], -2500, y,
                  "%s uses world XY, continuous across instanced tiles" % set_name)
    diffuse = texture_sample(graph, maps["BaseColor"], prefix + "GroundAlbedo", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,
                             uv, -1450, y - 100)
    normal = texture_sample(graph, maps["Normal"], prefix + "GroundNormal", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                            uv, -1450, y + 450)
    arm = texture_sample(graph, maps["ARM"], prefix + "GroundARM", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,
                         uv, -1450, y + 1000)

    gain = graph.node(unreal.MaterialExpressionConstant3Vector, -1200, y - 250,
                      desc="Neutralizes the source mean so original game layer colors remain the cue",
                      constant=unreal.LinearColor(settings["albedo_gain"][0], settings["albedo_gain"][1],
                                                  settings["albedo_gain"][2], 1.0))
    normalized = graph.op(unreal.MaterialExpressionMultiply, -950, y - 100, diffuse, gain)
    neutral = graph.node(unreal.MaterialExpressionConstant, -950, y - 350, r=1.0)
    strength = graph.node(unreal.MaterialExpressionScalarParameter, -950, y - 500,
                          parameter_name=prefix + "GroundAlbedoStrength",
                          default_value=settings["albedo_strength"], group="Ground PBR")
    albedo_factor = graph.node(unreal.MaterialExpressionLinearInterpolate, -650, y - 150,
                               desc="Low-amplitude albedo variation preserves layer and wetness cues")
    graph.connect(neutral, albedo_factor, "A")
    graph.connect(normalized, albedo_factor, "B")
    graph.connect(strength, albedo_factor, "Alpha")
    detailed_color = graph.op(unreal.MaterialExpressionMultiply, -350, y, color_root, albedo_factor,
                              desc="Original base color and gameplay cue remain upstream")
    LIB.connect_material_property(detailed_color, "", base_property)

    roughness_g = graph.component(arm, -1100, y + 1000, r=False, g=True, b=False, a=False)
    detailed_roughness = graph.op(unreal.MaterialExpressionMultiply, -700, y + 1000, roughness_root,
                                  roughness_g, desc="ARM roughness preserves the existing wet/dry blend")
    LIB.connect_material_property(detailed_roughness, "", roughness_property)

    normal_out = normal
    LIB.connect_material_property(normal_out, "", normal_property)
    ao = graph.component(arm, -1100, y + 1250, r=True, g=False, b=False, a=False)
    LIB.connect_material_property(ao, "", ao_property)
    metallic = graph.component(arm, -1100, y + 1450, r=False, g=False, b=True, a=False)
    LIB.connect_material_property(metallic, "", metallic_property)
    material.modify()
    errors = LIB.recompile_material(material)
    if errors:
        fail(material.get_name() + " compile failed: " + "; ".join(str(error) for error in errors))
    save(material)
    log("fact %s added 3 texture parameters, world repeat %.0fcm, one normal/ARM/albedo set, no WPO" % (
        material.get_name(), settings["repeat_cm"]))


def check_gravel_mips(material, nodes, weight, samples):
    by_type = {type(node): node for node in nodes}
    covered = by_type.get(unreal.MaterialExpressionCeil)
    empty = by_type.get(unreal.MaterialExpressionOneMinus)
    bias = by_type.get(unreal.MaterialExpressionMultiply)
    if len(nodes) != 3 or None in (covered, empty, bias):
        fail("Expected one Ceil, OneMinus and Multiply in the gravel mip chain")

    # UE returns one entry per pin, including None for the unconnected B that uses const_b.
    def inputs(node):
        return list(LIB.get_inputs_for_material_expression(material, node))

    if (inputs(covered) != [weight] or inputs(empty) != [covered] or inputs(bias) != [empty, None]
            or bias.get_editor_property("const_b") != GRAVEL_MIP_BIAS):
        fail("Expected the gravel mip bias to come from (1 - ceil(PathDirt)) times the coarse mip bias")
    for sample in samples:
        pins = dict(zip(LIB.get_material_expression_input_names(sample), inputs(sample)))
        if (sample.get_editor_property("mip_value_mode") != unreal.TextureMipValueMode.TMVM_MIP_BIAS
                or pins.get("Bias") != bias):
            fail("Missing gravel mip bias on " + str(sample.get_editor_property("parameter_name")))


def gravel_parameter(expressions, kind, name):
    matches = [node for node in expressions if isinstance(node, kind)
               and str(node.get_editor_property("parameter_name")) == name]
    if len(matches) != 1:
        fail("Expected one %s on M_Landscape, found %d" % (name, len(matches)))
    return matches[0]


def ensure_gravel_mips(material, expressions):
    weight = gravel_parameter(expressions, unreal.MaterialExpressionLandscapeLayerSample, LANDSCAPE_ROAD_LAYER)
    samples = [gravel_parameter(expressions, unreal.MaterialExpressionTextureSampleParameter2D, name)
               for name in ("LandscapeRoadAlbedo", "LandscapeRoadNormalGL", "LandscapeRoadRoughness")]
    nodes = [node for node in expressions if (node.get_editor_property("desc") or "").startswith(GRAVEL_MIP_MARKER)]
    if nodes:
        check_gravel_mips(material, nodes, weight, samples)
        return False
    if any(sample.get_editor_property("mip_value_mode") != unreal.TextureMipValueMode.TMVM_NONE for sample in samples):
        fail("Unexpected mip mode on the original gravel samples")

    # Paint weights are in [0, 1]. Any contribution, even at a feathered edge, keeps the original mip.
    material.modify()
    Shared.set_property_if_different(weight, "material_expression_editor_x", 1000)
    graph = Graph(material)
    covered = graph.node(unreal.MaterialExpressionCeil, 1300, 4300, GRAVEL_MIP_MARKER + "any paint")
    graph.connect(weight, covered)
    empty = graph.node(unreal.MaterialExpressionOneMinus, 1550, 4300, GRAVEL_MIP_MARKER + "unpainted")
    graph.connect(covered, empty)
    bias = graph.op(unreal.MaterialExpressionMultiply, 1800, 4300, empty, const_b=GRAVEL_MIP_BIAS,
                    desc=GRAVEL_MIP_MARKER + "coarse only off the path")
    for sample in samples:
        sample.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_BIAS)
        graph.connect(bias, sample, "Bias")
    check_gravel_mips(material, [covered, empty, bias], weight, samples)
    return True


def add_landscape_gravel(material):
    settings = SETS["GravelFloor"]
    expressions = LIB.get_material_expressions(material)
    marker_present = any(LANDSCAPE_GRAVEL_MARKER in (expression.get_editor_property("desc") or "")
                         for expression in expressions)
    if not marker_present:
        if not any(GRAPH_MARKER in (expression.get_editor_property("desc") or "") for expression in expressions):
            fail("M_Landscape needs the Brown Mud PBR graph before its PathDirt Gravel Floor detail")
        build_landscape_gravel(material, settings)
        expressions = LIB.get_material_expressions(material)

    strength = gravel_parameter(expressions, unreal.MaterialExpressionScalarParameter, "LandscapeRoadAlbedoStrength")
    added_bias = ensure_gravel_mips(material, expressions)
    if abs(strength.get_editor_property("default_value") - settings["albedo_strength"]) > PARAMETER_TOLERANCE:
        material.modify()
        strength.set_editor_property("default_value", settings["albedo_strength"])
    elif not added_bias:
        log("M_Landscape already has the Gravel Floor strength and off-path mip bias")
        return
    errors = LIB.recompile_material(material)
    if errors:
        fail("M_Landscape compile failed after updating Gravel Floor: " + "; ".join(str(error) for error in errors))
    save(material)
    log("fact M_Landscape Gravel Floor on %s at %.0f cm, strength %.2f, off-path mip bias %.0f" % (
        LANDSCAPE_ROAD_LAYER, settings["repeat_cm"], settings["albedo_strength"], GRAVEL_MIP_BIAS))


def build_landscape_gravel(material, settings):
    properties = {
        "BaseColor": unreal.MaterialProperty.MP_BASE_COLOR,
        "Roughness": unreal.MaterialProperty.MP_ROUGHNESS,
        "Normal": unreal.MaterialProperty.MP_NORMAL,
    }
    roots = {name: LIB.get_material_property_input_node(material, prop) for name, prop in properties.items()}
    for name, root in roots.items():
        if root is None:
            fail("Missing existing %s surface input on M_Landscape" % name)

    maps = {name: Shared.load(asset_path("T_GravelFloor_%s" % name), fail)
            for name in ("BaseColor", "NormalGL", "Roughness")}
    graph = Graph(material)
    uv = world_uv(graph, settings["repeat_cm"], 1500, 3200,
                  LANDSCAPE_GRAVEL_MARKER + ": 2.3 m physical tile, blended by PathDirt")
    diffuse = texture_sample(graph, maps["BaseColor"], "LandscapeRoadAlbedo",
                             unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, uv, 2350, 3100)
    normal_gl = texture_sample(graph, maps["NormalGL"], "LandscapeRoadNormalGL",
                               unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, uv, 2350, 3500)
    roughness_sample = texture_sample(graph, maps["Roughness"], "LandscapeRoadRoughness",
                                      unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, uv, 2350, 3900)
    roughness = graph.component(roughness_sample, 2650, 3900, r=True, g=False, b=False, a=False)
    path_weight = graph.node(unreal.MaterialExpressionLandscapeLayerSample, 1000, 4300,
                             desc=LANDSCAPE_GRAVEL_MARKER + ": existing road paint weight",
                             parameter_name=LANDSCAPE_ROAD_LAYER)

    gain = graph.node(unreal.MaterialExpressionConstant3Vector, 2650, 3000,
                      desc=LANDSCAPE_GRAVEL_MARKER + ": neutralizes gravel albedo to retain the painted layer color",
                      constant=unreal.LinearColor(settings["albedo_gain"][0], settings["albedo_gain"][1],
                                                  settings["albedo_gain"][2], 1.0))
    normalized = graph.op(unreal.MaterialExpressionMultiply, 2900, 3100, diffuse, gain)
    neutral = graph.node(unreal.MaterialExpressionConstant, 2650, 3300,
                         desc=LANDSCAPE_GRAVEL_MARKER + ": neutral multiplier", r=1.0)
    strength = graph.node(unreal.MaterialExpressionScalarParameter, 2650, 3500,
                          desc=LANDSCAPE_GRAVEL_MARKER + ": restrained albedo overlay, also faded by the road weight",
                          parameter_name="LandscapeRoadAlbedoStrength",
                          default_value=settings["albedo_strength"], group="Ground PBR")
    weighted_strength = graph.op(unreal.MaterialExpressionMultiply, 2900, 3750, strength, path_weight)
    factor = graph.node(unreal.MaterialExpressionLinearInterpolate, 3150, 3100,
                        desc=LANDSCAPE_GRAVEL_MARKER + ": Gravel Floor color variation only on PathDirt")
    graph.connect(neutral, factor, "A")
    graph.connect(normalized, factor, "B")
    graph.connect(weighted_strength, factor, "Alpha")
    color_out = graph.op(unreal.MaterialExpressionMultiply, 3450, 3100, roots["BaseColor"], factor,
                         desc=LANDSCAPE_GRAVEL_MARKER + ": preserves Brown Mud and painted layer color")
    LIB.connect_material_property(color_out, "", unreal.MaterialProperty.MP_BASE_COLOR)

    normal_mix = graph.node(unreal.MaterialExpressionLinearInterpolate, 3450, 3500,
                            desc=LANDSCAPE_GRAVEL_MARKER + ": swaps in the gravel normal by PathDirt weight")
    graph.connect(roots["Normal"], normal_mix, "A")
    graph.connect(normal_gl, normal_mix, "B")
    graph.connect(path_weight, normal_mix, "Alpha")
    normal_out = graph.node(unreal.MaterialExpressionNormalize, 3700, 3500,
                            desc=LANDSCAPE_GRAVEL_MARKER + ": normalizes partial layer blends")
    graph.connect(normal_mix, normal_out, "VectorInput")
    LIB.connect_material_property(normal_out, "", unreal.MaterialProperty.MP_NORMAL)

    roughness_blend = graph.node(unreal.MaterialExpressionLinearInterpolate, 3450, 3900,
                                 desc=LANDSCAPE_GRAVEL_MARKER + ": roughness map follows the PathDirt paint weight")
    graph.connect(roots["Roughness"], roughness_blend, "A")
    graph.connect(roughness, roughness_blend, "B")
    graph.connect(path_weight, roughness_blend, "Alpha")
    LIB.connect_material_property(roughness_blend, "", unreal.MaterialProperty.MP_ROUGHNESS)


def upgrade_farm_soil_call_input(material):
    expressions = LIB.get_material_expressions(material)
    calls = [expression for expression in expressions
             if isinstance(expression, unreal.MaterialExpressionMaterialFunctionCall)
             and expression.get_editor_property("material_function") is not None
             and expression.get_editor_property("material_function").get_name() == "MF_ContaminationCracks"]
    if len(calls) != 1:
        fail("Expected one MF_ContaminationCracks call in M_FarmSoil; found %d" % len(calls))
    call = calls[0]
    if FARM_SOIL_CALL_MARKER in (call.get_editor_property("desc") or ""):
        log("M_FarmSoil already applies albedo before contamination cracks")
        return

    color_detail = None
    color_lerp = None
    for expression in expressions:
        desc = expression.get_editor_property("desc") or ""
        if isinstance(expression, unreal.MaterialExpressionLinearInterpolate) and \
                "Low-amplitude albedo variation" in desc:
            color_detail = expression
    # M_FarmSoil's reproducible source graph predates this setup: its first Lerp is the
    # DryColor/WetColor blend and its second is the DryRoughness/WetRoughness blend.
    # UE 5.8 protects MaterialExpressionLinearInterpolate.A from Python reads, so retain
    # that existing first Lerp by its serialized deterministic node name instead of
    # attempting to inspect the protected pin.
    color_lerp = next((expression for expression in expressions
                       if isinstance(expression, unreal.MaterialExpressionLinearInterpolate)
                       and expression.get_name() == "MaterialExpressionLinearInterpolate_0"), None)
    if color_detail is None:
        fail("Can't find the existing Farm Soil albedo detail Lerp")
    if color_lerp is None:
        fail("Can't find the known M_FarmSoil DryColor/WetColor Lerp (MaterialExpressionLinearInterpolate_0)")

    graph = Graph(material)
    detailed_base = graph.op(unreal.MaterialExpressionMultiply, -350, 1900, color_lerp, color_detail,
                             desc=FARM_SOIL_CALL_MARKER + ": texture variation enters before cracks")
    connected_input = None
    # MaterialEditingLibrary resolves function-call pins by their displayed input name.
    # These are the naming variants used by Unreal material functions; stop on the exact
    # pin accepted by the loaded MF_ContaminationCracks call.
    for input_name in ("BaseColor", "Base Color", "Base Colour", "BaseColour", "SoilColor", "Color", "Colour"):
        if LIB.connect_material_expressions(detailed_base, "", call, input_name):
            connected_input = input_name
            break
    if connected_input is None:
        fail("MaterialEditingLibrary.connect_material_expressions refused every MF_ContaminationCracks color input")

    LIB.connect_material_property(call, "", unreal.MaterialProperty.MP_BASE_COLOR)
    call.set_editor_property("desc", FARM_SOIL_CALL_MARKER + ": preserves its existing output over PBR albedo")
    errors = LIB.recompile_material(material)
    if errors:
        fail("M_FarmSoil compile failed after moving albedo before cracks: " + "; ".join(str(error) for error in errors))
    save(material)
    log("fact M_FarmSoil base color order = wet/dry Lerp -> PBR albedo -> MF_ContaminationCracks(%s) -> BaseColor" % (
        connected_input))


def upgrade_farm_soil_detail(material):
    expressions = LIB.get_material_expressions(material)
    marker_present = any(FARM_SOIL_DETAIL_MARKER in (expression.get_editor_property("desc") or "")
                         for expression in expressions)
    if marker_present:
        parameters = {
            "FarmSoilNormalStrength": FARM_SOIL_NORMAL_STRENGTH,
            "FarmSoilRoughnessOffset": FARM_SOIL_ROUGHNESS_OFFSET,
        }
        changed = False
        for parameter_name, value in parameters.items():
            parameter = next((expression for expression in expressions
                              if isinstance(expression, unreal.MaterialExpressionScalarParameter)
                              and expression.get_editor_property("parameter_name") == parameter_name), None)
            if parameter is None:
                fail("Can't find existing Farm Soil tuning parameter " + parameter_name)
            previous_value = parameter.get_editor_property("default_value")
            if abs(previous_value - value) > 0.0001:
                parameter.modify()
                parameter.set_editor_property("default_value", value)
                changed = True
                log("fact M_FarmSoil updated %s from %.2f to %.2f" % (
                    parameter_name, previous_value, value))
        if changed:
            material.modify()
            errors = LIB.recompile_material(material)
            if errors:
                fail("M_FarmSoil tuning update compile failed: " + "; ".join(str(error) for error in errors))
            save(material)
        log("M_FarmSoil damp-surface tuning: normal strength %.2f, roughness offset +%.2f" % (
            FARM_SOIL_NORMAL_STRENGTH, FARM_SOIL_ROUGHNESS_OFFSET))
        return
    normal_sample = next((expression for expression in expressions
                          if isinstance(expression, unreal.MaterialExpressionTextureSampleParameter2D)
                          and expression.get_editor_property("parameter_name") == "FarmSoilGroundNormal"), None)
    normal_root = LIB.get_material_property_input_node(material, unreal.MaterialProperty.MP_NORMAL)
    roughness_root = LIB.get_material_property_input_node(material, unreal.MaterialProperty.MP_ROUGHNESS)
    if normal_sample is None or normal_root is None or roughness_root is None:
        fail("Can't find the Farm Soil normal sample or current normal/roughness roots for tuning")

    graph = Graph(material)
    flat = graph.node(unreal.MaterialExpressionConstant3Vector, 1000, 1700,
                      desc=FARM_SOIL_DETAIL_MARKER + ": tangent-space flat normal",
                      constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0))
    strength = graph.node(unreal.MaterialExpressionScalarParameter, 1000, 1900,
                          desc=FARM_SOIL_DETAIL_MARKER + ": softens source furrows without changing UV scale",
                          parameter_name="FarmSoilNormalStrength", default_value=FARM_SOIL_NORMAL_STRENGTH,
                          group="Ground PBR")
    normal_mix = graph.node(unreal.MaterialExpressionLinearInterpolate, 1250, 1800,
                            desc=FARM_SOIL_DETAIL_MARKER + ": subdued directional furrow relief")
    graph.connect(flat, normal_mix, "A")
    graph.connect(normal_sample, normal_mix, "B")
    graph.connect(strength, normal_mix, "Alpha")
    normal = graph.node(unreal.MaterialExpressionNormalize, 1500, 1800,
                        desc=FARM_SOIL_DETAIL_MARKER + ": normalized after blending flat and sampled normals")
    graph.connect(normal_mix, normal)
    LIB.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)

    roughness_offset = graph.node(unreal.MaterialExpressionScalarParameter, 1000, 2200,
                                  desc=FARM_SOIL_DETAIL_MARKER + ": restrained lift keeps wet soil damp, not lacquered",
                                  parameter_name="FarmSoilRoughnessOffset",
                                  default_value=FARM_SOIL_ROUGHNESS_OFFSET, group="Ground PBR")
    roughness = graph.node(unreal.MaterialExpressionAdd, 1250, 2150,
                           desc=FARM_SOIL_DETAIL_MARKER + ": existing wet/dry roughness times ARM G, plus this offset")
    graph.connect(roughness_root, roughness, "A")
    graph.connect(roughness_offset, roughness, "B")
    LIB.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    errors = LIB.recompile_material(material)
    if errors:
        fail("M_FarmSoil damp-surface tuning compile failed: " + "; ".join(str(error) for error in errors))
    save(material)
    log("fact M_FarmSoil detail tuning: normal strength %.2f, roughness offset +%.2f; wetness and cracks unchanged" % (
        FARM_SOIL_NORMAL_STRENGTH, FARM_SOIL_ROUGHNESS_OFFSET))


def report_material(path):
    material = Shared.load(path, fail)
    log("fact material %s shading=%s blend=%s samplers=%s expressions=%d" % (
        path, material.get_editor_property("shading_model"), material.get_editor_property("blend_mode"),
        LIB.get_statistics(material).num_samplers, len(LIB.get_material_expressions(material))))
    for prop in (unreal.MaterialProperty.MP_BASE_COLOR, unreal.MaterialProperty.MP_ROUGHNESS,
                 unreal.MaterialProperty.MP_NORMAL, unreal.MaterialProperty.MP_AMBIENT_OCCLUSION,
                 unreal.MaterialProperty.MP_METALLIC, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        node = LIB.get_material_property_input_node(material, prop)
        log("fact %s %s <- %s" % (material.get_name(), prop, node.get_name() if node else None))


def main():
    for set_name, settings in SETS.items():
        for map_name, filename in settings["files"].items():
            import_map(set_name, map_name, filename)

    landscape = Shared.load("/Game/Vestige/Environment/Ground/M_Landscape", fail)
    add_pbr(landscape, "BrownMud", "Landscape", unreal.MaterialProperty.MP_BASE_COLOR,
            unreal.MaterialProperty.MP_ROUGHNESS, unreal.MaterialProperty.MP_NORMAL,
            unreal.MaterialProperty.MP_AMBIENT_OCCLUSION, unreal.MaterialProperty.MP_METALLIC)
    add_landscape_gravel(landscape)
    farm_soil = Shared.load("/Game/Vestige/Materials/M_FarmSoil", fail)
    add_pbr(farm_soil, "FarmSoil", "FarmSoil", unreal.MaterialProperty.MP_BASE_COLOR,
            unreal.MaterialProperty.MP_ROUGHNESS, unreal.MaterialProperty.MP_NORMAL,
            unreal.MaterialProperty.MP_AMBIENT_OCCLUSION, unreal.MaterialProperty.MP_METALLIC)

    for name, settings in SETS.items():
        for map_name in settings["files"]:
            texture = Shared.load(asset_path("T_%s_%s" % (name, map_name)), fail)
            log("fact texture %s size=%dx%d max=%d srgb=%s compression=%s" % (
                texture.get_path_name(), texture.blueprint_get_size_x(), texture.blueprint_get_size_y(),
                texture.get_editor_property("max_texture_size"), texture.get_editor_property("srgb"),
                texture.get_editor_property("compression_settings")))
    report_material("/Game/Vestige/Environment/Ground/M_Landscape")
    report_material("/Game/Vestige/Materials/M_FarmSoil")
    log("done")


if __name__ == "__main__":
    main()
