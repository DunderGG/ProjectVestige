# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the ground's material (Docs/Systems/30-Landscape.md, "The material"), headless, with the editor closed
and VestigeEditor built. Run Art/Blender/make_ground_noise.py first (it writes Art/Export/T_GroundNoise.png).

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpGroundMaterial.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

1. T_GroundNoise (/Game/Vestige/Environment/Ground): imported from Art/Export/T_GroundNoise.png, 512 x 512 RGB,
   sRGB off, Masks compression, mips on, Texture Group World, wrapped on both axes. Red is the mottling mask, green is
   the color-detail multiplier, and blue is the organic-fragment mask.
2. M_Landscape (same folder): the Landscape's material. Opaque, lit, no World Position Offset, no Pixel Depth Offset, no
   normal map. Four layers blended by weight, in the order the Landscape's layer infos use: Dust (the base), DeadGrass,
   PathDirt, Rubble. Two Landscape Layer Blend nodes (one for the colour, one for the roughness) feed Base Color and
   Roughness, so Substrate gets one surface however many layers there are. Each layer has a <Layer>Colour, a
   <Layer>Roughness and a <Layer>NoiseAmount parameter. T_GroundNoise red is sampled at the world position over 2 m,
   7 m and 31 m and averaged for soft broad variation. Green and blue are sampled at a 4 m repeat for larger grit,
   stones and olive organic fragments that survive material mips. The broad noise adds a small roughness variation.
   This uses one sampler. Each layer's colour is multiplied by 1 + noise x NoiseAmount (noise from about -1 to 1), then
   by the grayscale detail multiplier and receives a very subtle organic tint from the blue mask.
   "Used with Nanite" is set and saved
   on the material.
3. MI_Landscape_Farm (same folder): the farm's instance of M_Landscape; it sets every colour, roughness and noise
   amount. Tune the look here (the constants below) and run the script again.

It changes and saves those assets and nothing else. The graph is rebuilt only when GRAPH_VERSION changes; the instance's
values are set on every run. The graph also holds the dead grass's output (LandscapeLayerSample DeadGrass -> LandscapeGrassOutput
with LGT_DeadGrass), so run EditorScripts/SetUpDeadGrass.py first.
Every line it prints starts with "SetUpGroundMaterial:", and it ends with the facts of what it made.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared

FOLDER = "/Game/Vestige/Environment/Ground"
MATERIAL_NAME = "M_Landscape"
INSTANCE_NAME = "MI_Landscape_Farm"
TEXTURE_NAME = "T_GroundNoise"
TEXTURE_FILE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Export",
                                             TEXTURE_NAME + ".png"))

# Bump when the graph's shape or a parameter's default changes, so a rerun rebuilds it.
GRAPH_VERSION = 10
VERSION_COMMENT = ("1. The surface's world position, in centimetres. "
                   "Built by EditorScripts/SetUpGroundMaterial.py, graph version %d." % GRAPH_VERSION)

NOISE_SCALES_CM = (200.0, 700.0, 3100.0)  # one repeat of T_GroundNoise, fine, medium and broad
DETAIL_SCALE_CM = 400.0  # larger detail repeat helps inclusions survive mips at both camera distances
DETAIL_NEUTRAL = 0.8  # neutral RGB multiplier stored in the texture; the graph restores it to 1.0
# The averaged samples (mean 0.5) spread only about +-0.23 (5th to 95th percentile, measured on the texture), so the centred
# noise is scaled by this to span about -1 to 1 for 90 % of the ground; the tails go past it, so NoiseAmount means the swing.
NOISE_CONTRAST = 4.4
ROUGHNESS_VARIATION = 0.018
PARAMETER_GROUP = "Ground"
NOISE_PARAMETER = "GroundNoise"
GRASS_TYPE_NAME = "LGT_DeadGrass"
GRASS_NAME = "DeadGrass"

# The layers in the order of the Landscape's layer infos. Colours are sRGB hex: a washed-out wasteland (GameDesign.md,
# section 12), paler and greyer than tilled soil, and clear of the cues (the water's azure, contamination's D63A9C, the
# ripe glow's FFE0A8, the tile frame's yellow, the withered crop's 8A7650). The DeadGrass colour is the dead grass
# meshes' base colour, so the grass's 40 m edge doesn't read. NoiseAmount is the value swing around the colour.
LAYERS = (
    {"name": "Dust", "colour": "B3AA94", "roughness": 0.90, "noise": 0.15},
    {"name": "DeadGrass", "colour": "7C7F5E", "roughness": 0.92, "noise": 0.20},
    {"name": "PathDirt", "colour": "55493E", "roughness": 0.85, "noise": 0.15},
    {"name": "Rubble", "colour": "96958F", "roughness": 0.93, "noise": 0.30},
)
SPECULAR = 0.2

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary


def log(message):
    Shared.log("SetUpGroundMaterial", message)


def fail(message):
    Shared.fail("SetUpGroundMaterial", message)


def srgb_to_linear(hex_color):
    """A colour written as sRGB hex ("A39B88"), as linear (r, g, b)."""
    if len(hex_color) != 6:
        fail("Not an RRGGBB colour: " + hex_color)
    result = []
    for i in range(3):
        c = int(hex_color[2 * i:2 * i + 2], 16) / 255.0
        result.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return tuple(result)


def linear_color(hex_color):
    return unreal.LinearColor(*srgb_to_linear(hex_color), 1.0)


def save(asset):
    Shared.save(asset, log, fail)


def import_texture():
    path = FOLDER + "/" + TEXTURE_NAME
    if not os.path.isfile(TEXTURE_FILE):
        fail("Missing " + TEXTURE_FILE + ": run Art/Blender/make_ground_noise.py first")
    if not ASSETS.does_directory_exist(FOLDER):
        ASSETS.make_directory(FOLDER)
    task = Shared.create_asset_import_task(TEXTURE_FILE, FOLDER, TEXTURE_NAME, save=False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = Shared.load(path, fail)
    settings = {
        "srgb": False,
        "compression_settings": unreal.TextureCompressionSettings.TC_MASKS,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        "lod_group": unreal.TextureGroup.TEXTUREGROUP_WORLD,
        "address_x": unreal.TextureAddress.TA_WRAP,
        "address_y": unreal.TextureAddress.TA_WRAP,
        "never_stream": False,
    }
    for name, value in settings.items():
        texture.set_editor_property(name, value)
    save(texture)
    return texture


class Graph:
    """Adds nodes to the material and connects them, failing on the first connection the library refuses."""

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

    def connect(self, source, target, target_input="", source_output=""):
        if not LIB.connect_material_expressions(source, source_output, target, target_input):
            fail("Can't connect %s to %s.%s" % (source.get_name(), target.get_name(), target_input or "(input)"))

    def op(self, expression_class, x, y, a, b=None, comment=None, **properties):
        """A node with inputs A and B (B left to a constant property when None)."""
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(a, expression, "A")
        if b is not None:
            self.connect(b, expression, "B")
        return expression

    def single(self, expression_class, x, y, source, comment=None, **properties):
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(source, expression)
        return expression

    def scalar(self, name, value, x, y, comment=None):
        return self.node(unreal.MaterialExpressionScalarParameter, x, y, comment, parameter_name=name,
                         default_value=value, group=PARAMETER_GROUP)

    def colour(self, name, hex_color, x, y, comment=None):
        return self.node(unreal.MaterialExpressionVectorParameter, x, y, comment, parameter_name=name,
                         default_value=linear_color(hex_color), group=PARAMETER_GROUP)


def layer_blend(g, x, y, comment):
    """A Landscape Layer Blend with one weight-blended layer per entry of LAYERS (the layers' inputs come after)."""
    blend_type = getattr(unreal, "LandscapeLayerBlendType", None)
    layer_input = getattr(unreal, "LayerBlendInput", None)
    if blend_type is None or layer_input is None:
        fail("Python doesn't know LandscapeLayerBlendType / LayerBlendInput: the layer blend's layers need a function "
             "in UVestigeLandscapeLibrary instead (see art-2.md)")
    node = g.node(unreal.MaterialExpressionLandscapeLayerBlend, x, y, comment)
    layers = []
    for index, layer in enumerate(LAYERS):
        entry = layer_input()
        entry.set_editor_property("layer_name", layer["name"])
        entry.set_editor_property("blend_type", blend_type.LB_WEIGHT_BLEND)
        entry.set_editor_property("preview_weight", 1.0 if index == 0 else 0.0)
        layers.append(entry)
    node.set_editor_property("layers", layers)
    return node


def connect_layer(g, source, blend, layer_name):
    """The blend's input for a layer is named "Layer <name>" in the engine; fall back to the bare name."""
    for input_name in ("Layer " + layer_name, layer_name):
        if LIB.connect_material_expressions(source, "", blend, input_name):
            return
    fail("Can't connect %s to the layer blend's %s input" % (source.get_name(), layer_name))


def build_graph(material, texture):
    g = Graph(material)

    # 1. The world position's XY, scaled to a repeat of each noise scale.
    position = g.single(unreal.MaterialExpressionTruncateLWC, -2300, 0,
                        g.node(unreal.MaterialExpressionWorldPosition, -2500, 0, VERSION_COMMENT))
    ground_xy = g.single(unreal.MaterialExpressionComponentMask, -2100, 0, position, r=True, g=True, b=False, a=False)
    noise_object = g.node(unreal.MaterialExpressionTextureObjectParameter, -1900, -250,
                          "2. T_GroundNoise red sampled at 2 m, 7 m and 31 m; green/blue detail sampled once",
                          parameter_name=NOISE_PARAMETER, texture=texture, group=PARAMETER_GROUP,
                          sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    samples = []
    for index, scale in enumerate(NOISE_SCALES_CM):
        uv = g.op(unreal.MaterialExpressionMultiply, -1900, 100 + 250 * index, ground_xy, const_b=1.0 / scale)
        sample = g.node(unreal.MaterialExpressionTextureSample, -1650, 100 + 250 * index,
                        sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        g.connect(uv, sample, "UVs")
        g.connect(noise_object, sample, "Tex")
        samples.append(g.single(unreal.MaterialExpressionComponentMask, -1500, 100 + 250 * index, sample,
                                r=True, g=False, b=False, a=False))  # red is the broad noise mask
    detail_uv = g.op(unreal.MaterialExpressionMultiply, -1900, -500, ground_xy,
                     const_b=1.0 / DETAIL_SCALE_CM)
    detail_sample = g.node(unreal.MaterialExpressionTextureSample, -1650, -500,
                           "Green grayscale detail plus blue organic inclusion mask",
                           sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    g.connect(detail_uv, detail_sample, "UVs")
    g.connect(noise_object, detail_sample, "Tex")
    detail_green = g.single(unreal.MaterialExpressionComponentMask, -1500, -500, detail_sample,
                            r=False, g=True, b=False, a=False)
    detail_multiplier = g.op(unreal.MaterialExpressionMultiply, -1250, -500, detail_green,
                             const_b=1.0 / DETAIL_NEUTRAL,
                             comment="Green is stored around DETAIL_NEUTRAL as a linear grayscale multiplier")
    organic_mask = g.single(unreal.MaterialExpressionComponentMask, -1500, -700, detail_sample,
                            r=False, g=False, b=True, a=False)
    organic_tint = g.node(unreal.MaterialExpressionVectorParameter, -1250, -700,
                          "A restrained olive shift for procedural organic fragments", parameter_name="OrganicTint",
                          default_value=unreal.LinearColor(0.010, 0.018, -0.003, 1.0), group=PARAMETER_GROUP)
    organic_shift = g.op(unreal.MaterialExpressionMultiply, -1000, -700, organic_mask, organic_tint)

    sample_sum = g.op(unreal.MaterialExpressionAdd, -1250, 250, samples[0], samples[1])
    sample_sum = g.op(unreal.MaterialExpressionAdd, -1050, 250, sample_sum, samples[2])
    average = g.op(unreal.MaterialExpressionMultiply, -850, 250, sample_sum, const_b=1.0 / len(samples))
    centred = g.op(unreal.MaterialExpressionMultiply, -650, 250,
                   g.op(unreal.MaterialExpressionSubtract, -750, 250, average, const_b=0.5), const_b=NOISE_CONTRAST,
                   comment="3. Noise around 0, about -1 to 1 for 90 % of the ground (NOISE_CONTRAST)")

    # 2. Per layer: its colour (a parameter) times 1 + noise x its NoiseAmount, and its roughness (a parameter).
    colour_blend = layer_blend(g, 500, 0, "4. Base Color: the layers' colours blended by their paint weights")
    roughness_blend = layer_blend(g, 500, 900, "5. Roughness: the layers' roughness blended by the same weights")
    for index, layer in enumerate(LAYERS):
        name = layer["name"]
        y = 400 * index - 200
        amount = g.scalar(name + "NoiseAmount", layer["noise"], -750, y)
        factor = g.op(unreal.MaterialExpressionAdd, -350, y,
                      g.op(unreal.MaterialExpressionMultiply, -550, y, centred, amount), const_b=1.0)
        tinted = g.op(unreal.MaterialExpressionMultiply, 0, y, g.colour(name + "Colour", layer["colour"], -350, y + 120),
                      factor)
        detail_color = g.op(unreal.MaterialExpressionMultiply, 250, y, tinted, detail_multiplier,
                            comment="A 4 m repeat adds the fine grayscale color detail")
        detailed_tinted = g.op(unreal.MaterialExpressionAdd, 400, y, detail_color, organic_shift,
                               comment="Low-contrast organic flecks add a subtle olive tint")
        connect_layer(g, detailed_tinted, colour_blend, name)
        roughness_detail = g.op(unreal.MaterialExpressionMultiply, -350, 900 + 150 * index, centred,
                                const_b=ROUGHNESS_VARIATION,
                                comment="Small roughness change from the same detail mask; no added sampler")
        roughness = g.op(unreal.MaterialExpressionAdd, 0, 900 + 150 * index,
                         g.scalar(name + "Roughness", layer["roughness"], 0, 900 + 150 * index), roughness_detail)
        connect_layer(g, roughness, roughness_blend, name)

    LIB.connect_material_property(colour_blend, "", unreal.MaterialProperty.MP_BASE_COLOR)
    LIB.connect_material_property(roughness_blend, "", unreal.MaterialProperty.MP_ROUGHNESS)
    specular = g.node(unreal.MaterialExpressionConstant, 500, 1700, "6. Nearly non-specular: a matte ground",
                      r=SPECULAR)
    LIB.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)

    # 7. The dead grass: the DeadGrass layer's weight drives LGT_DeadGrass (made by EditorScripts/SetUpDeadGrass.py).
    grass_type = ASSETS.load_asset(FOLDER + "/" + GRASS_TYPE_NAME) if ASSETS.does_asset_exist(
        FOLDER + "/" + GRASS_TYPE_NAME) else None
    if grass_type is None:
        fail("Can't load " + GRASS_TYPE_NAME + ": run EditorScripts/SetUpDeadGrass.py first")
    weight = g.node(unreal.MaterialExpressionLandscapeLayerSample, 500, 2000,
                    "7. Grass: the DeadGrass layer's weight feeds the grass output", parameter_name="DeadGrass")
    grass_output = g.node(unreal.MaterialExpressionLandscapeGrassOutput, 800, 2000)
    grass_input = unreal.GrassInput()
    grass_input.set_editor_property("name", GRASS_NAME)
    grass_input.set_editor_property("grass_type", grass_type)
    grass_output.set_editor_property("grass_types", [grass_input])
    g.connect(weight, grass_output, GRASS_NAME)


def set_up_material(texture):
    path = FOLDER + "/" + MATERIAL_NAME
    if ASSETS.does_asset_exist(path):
        material = Shared.load(path, fail)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(MATERIAL_NAME, FOLDER, unreal.Material,
                                                                           unreal.MaterialFactoryNew())
        if material is None:
            fail("Can't create " + path)
        log("made " + path)
    material.modify()
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("two_sided", False)
    material.set_editor_property("used_with_nanite", True)  # the engine sets it only in memory; the cook needs it saved
    if any(e.get_editor_property("desc") == VERSION_COMMENT for e in LIB.get_material_expressions(material)):
        log(MATERIAL_NAME + " already has graph version %d" % GRAPH_VERSION)
    else:
        LIB.delete_all_material_expressions(material)
        for leftover in LIB.get_material_expressions(material):  # a graph with layer blends isn't always cleared in one call
            LIB.delete_material_expression(material, leftover)
        if LIB.get_num_material_expressions(material) != 0:
            fail("Can't clear the graph of " + MATERIAL_NAME)
        build_graph(material, texture)
    errors = LIB.recompile_material(material)
    if errors:
        fail(MATERIAL_NAME + " doesn't compile: " + "; ".join(str(e) for e in errors))
    save(material)
    return material


def set_up_instance(material):
    path = FOLDER + "/" + INSTANCE_NAME
    if ASSETS.does_asset_exist(path):
        instance = Shared.load(path, fail)
    else:
        instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            INSTANCE_NAME, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if instance is None:
            fail("Can't create " + path)
        log("made " + path)
    instance.modify()
    LIB.set_material_instance_parent(instance, material)
    for layer in LAYERS:
        name = layer["name"]
        LIB.set_material_instance_vector_parameter_value(instance, name + "Colour", linear_color(layer["colour"]))
        LIB.set_material_instance_scalar_parameter_value(instance, name + "Roughness", layer["roughness"])
        LIB.set_material_instance_scalar_parameter_value(instance, name + "NoiseAmount", layer["noise"])
    LIB.update_material_instance(instance)
    save(instance)
    return instance


def report(texture, material, instance):
    for name in ("srgb", "compression_settings", "mip_gen_settings", "lod_group", "address_x", "address_y"):
        log("fact %s.%s = %s" % (TEXTURE_NAME, name, texture.get_editor_property(name)))
    log("fact %s size = %dx%d" % (TEXTURE_NAME, texture.blueprint_get_size_x(), texture.blueprint_get_size_y()))
    for name in ("blend_mode", "two_sided", "used_with_nanite", "shading_model"):
        log("fact %s.%s = %s" % (MATERIAL_NAME, name, material.get_editor_property(name)))
    expressions = LIB.get_material_expressions(material)
    blends = [e for e in expressions if isinstance(e, unreal.MaterialExpressionLandscapeLayerBlend)]
    for blend in blends:
        log("fact %s layer blend layers = %s" % (MATERIAL_NAME, [
            "%s/%s" % (str(layer.get_editor_property("layer_name")), layer.get_editor_property("blend_type"))
            for layer in blend.get_editor_property("layers")]))
    for output in [e for e in expressions if isinstance(e, unreal.MaterialExpressionLandscapeGrassOutput)]:
        log("fact %s grass outputs = %s" % (MATERIAL_NAME, [(str(i.get_editor_property("name")), i.get_editor_property("grass_type").get_path_name())
                                                          for i in output.get_editor_property("grass_types")]))
    custom = [e for e in expressions if isinstance(e, unreal.MaterialExpressionCustom)]
    log("fact %s nodes = %d, Custom nodes = %d, layer blends = %d, texture samples = %d" % (
        MATERIAL_NAME, len(expressions), len(custom), len(blends),
        len([e for e in expressions if isinstance(e, unreal.MaterialExpressionTextureSample)])))
    for prop in (unreal.MaterialProperty.MP_BASE_COLOR, unreal.MaterialProperty.MP_ROUGHNESS,
                 unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET, unreal.MaterialProperty.MP_NORMAL):
        node = LIB.get_material_property_input_node(material, prop)
        log("fact %s %s <- %s" % (MATERIAL_NAME, prop, node.get_class().get_name() if node else None))
    log("fact %s scalar parameters = %s, vector parameters = %s, texture parameters = %s" % (
        MATERIAL_NAME, sorted(str(n) for n in LIB.get_scalar_parameter_names(material)),
        sorted(str(n) for n in LIB.get_vector_parameter_names(material)),
        sorted(str(n) for n in LIB.get_texture_parameter_names(material))))
    stats = LIB.get_statistics(material)  # 0 under -nullrhi, which compiles no shaders
    log("fact %s statistics: pixel shader instructions %s, samplers %s" % (
        MATERIAL_NAME, stats.num_pixel_shader_instructions, stats.num_samplers))
    dirty = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
    log("fact %s dirty after saving = %s" % (MATERIAL_NAME, material.get_outermost() in dirty))
    log("fact %s parent = %s" % (INSTANCE_NAME, instance.get_editor_property("parent").get_path_name()))


def main():
    texture = import_texture()
    material = set_up_material(texture)
    instance = set_up_instance(material)
    report(texture, material, instance)
    log("done")


if __name__ == "__main__":
    main()
