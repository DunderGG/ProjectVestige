# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the thirsty crop's darker, duller look (Docs/Systems/22-FarmFields.md, custom data 7), headless, with the editor closed
and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpCropThirst.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

1. MF_CropThirst (/Game/Vestige/Materials): input BaseColor (the healthy colour), output Color. Regular nodes only, no
   Custom node; the first node of each step carries a comment saying what the step does.
       Thirst = saturate(PerInstanceCustomData(7, default 0))   (1 on the crop of a dry, unripe, unwithered tile)
       Dull   = lerp(Desaturate(BaseColor, ThirstDesaturation), ThirstTint, ThirstTintAmount) * ThirstBrightness
       Color  = lerp(BaseColor, Dull, Thirst)
   A withered or ripe crop has custom data 7 = 0, so its colour passes through unchanged. The parameters' defaults below
   are the tuning (group Thirst); tune them here and run the script again: the graph is rebuilt only when its version or a
   default differs, and its input and output nodes are kept, so the material's call stays linked.
2. M_Crop: a call to MF_CropThirst is put between whatever feeds Base Color (kept as the healthy input, so every MI_Crop_*
   override of BaseColor still applies) and Base Color. A material that already has the call wired is left as it is and not
   saved. Its saved usages and its ripe glow wiring are checked before and after and must not change.

Every line it prints starts with "SetUpCropThirst:", and it ends with the facts of what it made.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared

MATERIAL_FOLDER = "/Game/Vestige/Materials"
FUNCTION_NAME = "MF_CropThirst"
CROP_MATERIAL = "/Game/Vestige/Materials/M_Crop"
GLOW_FUNCTION = "/Game/Vestige/Materials/MF_RipeGlow"
INPUT_NAME = "BaseColor"
OUTPUT_NAME = "Color"
PARAMETER_GROUP = "Thirst"
THIRST_CUSTOM_DATA_INDEX = 7  # FarmTileLooks::ThirstCustomDataIndex

# Bump when the graph's shape changes, so a rerun rebuilds it.
GRAPH_VERSION = 2
DESCRIPTION = ("The thirsty crop look (Docs/Systems/22-FarmFields.md): pass the healthy base colour through, get the "
               "colour to use. Built by EditorScripts/SetUpCropThirst.py, graph version %d." % GRAPH_VERSION)

# The tuning (GameDesign.md section 12, "Dry soil and thirsty crops"): a dull olive, darker than healthy so it reads on
# the pale dry soil and without colour. The tint's green stays at or above its red: the withered straw-brown
# (MI_Crop_Withered, linear 0.25, 0.18, 0.08) is redder.
SCALARS = {
    "ThirstDesaturation": 0.30,  # how much of the colour is lost towards grey
    "ThirstTintAmount": 0.60,  # how far the greyed colour moves towards the olive tint
    "ThirstBrightness": 0.65,  # darkens every leaf, the Sinkwort's pale one too, so they differ in value from healthy
}
TINT_PARAMETER = "ThirstTint"
TINT_HEX = "7A7E3A"  # a dull olive, as sRGB; green at or above red, so not as brown as the withered look

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
BASE_COLOR = unreal.MaterialProperty.MP_BASE_COLOR
EMISSIVE = unreal.MaterialProperty.MP_EMISSIVE_COLOR


def log(message):
    Shared.log("SetUpCropThirst", message)


def fail(message):
    Shared.fail("SetUpCropThirst", message)


def srgb_to_linear(hex_color):
    """A colour written as sRGB hex, as linear (r, g, b)."""
    return Shared.srgb_to_linear(hex_color, fail)


def load(path):
    return Shared.load(path, fail)


def save(asset):
    Shared.save(asset, log, fail)


# 1. MF_CropThirst


def build_function_graph(function, color_input, output):
    g = Shared.FunctionGraph(function, fail, SCALARS, PARAMETER_GROUP)

    # 1. Thirst: the tile's custom data 7, 1 on the crop of a dry unripe tile, 0 otherwise and outside the field.
    thirst_raw = g.node(unreal.MaterialExpressionPerInstanceCustomData, -900, 300,
                        "1. Thirst = saturate(per-instance custom data 7 (FarmTileLooks::ThirstCustomDataIndex)), 0 on "
                        "a ripe or withered crop and outside the field",
                        data_index=THIRST_CUSTOM_DATA_INDEX, const_default_value=0.0)
    thirst = g.node(unreal.MaterialExpressionSaturate, -700, 300)
    g.connect(thirst_raw, thirst, "")

    # 2. Dull: desaturate, move towards the olive tint, darken.
    desaturation = g.scalar("ThirstDesaturation", -900, 0,
                            "2. Dull = lerp(Desaturate(BaseColor, ThirstDesaturation), ThirstTint, ThirstTintAmount) "
                            "x ThirstBrightness")
    grey = g.node(unreal.MaterialExpressionDesaturation, -650, -100)
    g.connect(color_input, grey)  # its colour pin has no name
    g.connect(desaturation, grey, "Fraction")
    tint = g.node(unreal.MaterialExpressionVectorParameter, -650, 50, parameter_name=TINT_PARAMETER,
                  default_value=unreal.LinearColor(*srgb_to_linear(TINT_HEX), 1.0), group=PARAMETER_GROUP)
    tint_amount = g.scalar("ThirstTintAmount", -650, 150)
    toward_tint = g.node(unreal.MaterialExpressionLinearInterpolate, -400, 0)
    g.connect(grey, toward_tint, "A")
    g.connect(tint, toward_tint, "B", "RGB")
    g.connect(tint_amount, toward_tint, "Alpha")
    brightness = g.scalar("ThirstBrightness", -400, 150)
    dull = g.node(unreal.MaterialExpressionMultiply, -200, 0)
    g.connect(toward_tint, dull, "A")
    g.connect(brightness, dull, "B")

    # 3. Colour: healthy at Thirst 0, dull at Thirst 1.
    result = g.lerp(50, 100, color_input, dull, thirst,
                    "3. Color = lerp(BaseColor, Dull, Thirst): a crop with custom data 7 = 0 keeps its colour")
    g.connect(result, output)


def function_defaults(function):
    """The defaults of the function's parameters, by name."""
    defaults = {}
    for expression in LIB.get_material_function_expressions(function):
        if isinstance(expression, unreal.MaterialExpressionScalarParameter):
            defaults[str(expression.get_editor_property("parameter_name"))] = expression.get_editor_property(
                "default_value")
        elif isinstance(expression, unreal.MaterialExpressionVectorParameter):
            value = expression.get_editor_property("default_value")
            defaults[str(expression.get_editor_property("parameter_name"))] = (value.r, value.g, value.b)
    return defaults


def is_function_current(function):
    if function.get_editor_property("description") != DESCRIPTION:
        return False
    defaults = function_defaults(function)
    wanted = dict(SCALARS)
    wanted[TINT_PARAMETER] = srgb_to_linear(TINT_HEX)
    if set(defaults) != set(wanted):
        return False
    for name, value in wanted.items():
        have = defaults[name]
        pairs = zip(have, value) if isinstance(value, tuple) else [(have, value)]
        if any(abs(a - b) > 1e-4 for a, b in pairs):
            return False
    return True


def create_function():
    function = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        FUNCTION_NAME, MATERIAL_FOLDER, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())
    if function is None:
        fail("Can't create " + MATERIAL_FOLDER + "/" + FUNCTION_NAME)
    log("made " + MATERIAL_FOLDER + "/" + FUNCTION_NAME)
    return function


def keep_first(function, node_class):
    """The function's first node of node_class, with any extra ones deleted; None when there is none."""
    found = [e for e in LIB.get_material_function_expressions(function) if isinstance(e, node_class)]
    for extra in found[1:]:
        LIB.delete_material_expression_in_function(function, extra)
    return found[0] if found else None


def set_up_function():
    path = MATERIAL_FOLDER + "/" + FUNCTION_NAME
    if ASSETS.does_asset_exist(path):
        function = load(path)
        if is_function_current(function):
            log(path + " already has graph version %d and the tuning's defaults" % GRAPH_VERSION)
            return function, False
        log(path + " differs: graph rebuilt")
    else:
        function = create_function()
    function.modify()
    # Keep the input and output nodes (their IDs are what the material's call links to); delete the rest.
    for expression in LIB.get_material_function_expressions(function):
        if not isinstance(expression, (unreal.MaterialExpressionFunctionInput, unreal.MaterialExpressionFunctionOutput)):
            LIB.delete_material_expression_in_function(function, expression)
    color_input = keep_first(function, unreal.MaterialExpressionFunctionInput)
    if color_input is None:
        color_input = LIB.create_material_expression_in_function(
            function, unreal.MaterialExpressionFunctionInput, -1100, 0)
    output = keep_first(function, unreal.MaterialExpressionFunctionOutput)
    if output is None:
        output = LIB.create_material_expression_in_function(function, unreal.MaterialExpressionFunctionOutput, 300, 100)
    color_input.set_editor_property("input_name", INPUT_NAME)
    color_input.set_editor_property("description", "The healthy base colour")
    color_input.set_editor_property("input_type", unreal.FunctionInputType.FUNCTION_INPUT_VECTOR3)
    color_input.set_editor_property("material_expression_editor_x", -1100)
    color_input.set_editor_property("material_expression_editor_y", 0)
    output.set_editor_property("output_name", OUTPUT_NAME)
    output.set_editor_property("description", "The base colour to use: dark and dull while the tile is dry")
    output.set_editor_property("material_expression_editor_x", 300)
    output.set_editor_property("material_expression_editor_y", 100)
    function.set_editor_property("description", DESCRIPTION)
    function.set_editor_property("expose_to_library", False)
    build_function_graph(function, color_input, output)
    LIB.update_material_function(function, None)
    save(function)
    return function, True


# 2. M_Crop

def calls_of(material, function):
    return [e for e in LIB.get_material_expressions(material)
            if isinstance(e, unreal.MaterialExpressionMaterialFunctionCall)
            and e.get_editor_property("material_function") == function]


def usages_of(material):
    return {name: material.get_editor_property(name) for name in (
        "used_with_instanced_static_meshes", "used_with_nanite", "used_with_static_lighting", "used_with_skeletal_mesh",
        "used_with_particle_sprites", "used_with_clothing")}


def glow_wiring_of(material):
    """What feeds Emissive Color, as text: the node's class, and the function's name for a call."""
    node = LIB.get_material_property_input_node(material, EMISSIVE)
    if node is None:
        return "none"
    text = node.get_class().get_name()
    if isinstance(node, unreal.MaterialExpressionMaterialFunctionCall):
        text += " " + node.get_editor_property("material_function").get_name()
    glow_calls = [e for e in LIB.get_inputs_for_material_expression(material, node)
                  if isinstance(e, unreal.MaterialExpressionMaterialFunctionCall)
                  and e.get_editor_property("material_function").get_path_name().startswith(GLOW_FUNCTION)]
    return text + " (glow calls feeding it: %d)" % len(glow_calls)


def wiring_plan(feeder_is_call, call_exists):
    """What to do with Base Color: "keep" (the call feeds it), "refuse" (a call exists but another node feeds Base Color,
    so inserting a second link would loop) or "insert" (no call yet)."""
    if feeder_is_call:
        return "keep"
    return "refuse" if call_exists else "insert"


def wire_material(material, function):
    """Puts the call between what feeds Base Color and Base Color. Returns whether it changed the material."""
    current = LIB.get_material_property_input_node(material, BASE_COLOR)
    if current is None:
        fail(CROP_MATERIAL + " has nothing feeding Base Color: nothing to keep as the healthy input")
    calls = calls_of(material, function)
    plan = wiring_plan(current in calls, bool(calls))
    if plan == "keep":
        log(CROP_MATERIAL + " already passes Base Color through " + FUNCTION_NAME)
        return False
    if plan == "refuse":
        fail("%s has a call to %s that doesn't feed Base Color directly (%s does). Connecting it again would loop; "
             "wire it by hand or delete the call, then run the script again" % (
                 CROP_MATERIAL, FUNCTION_NAME, current.get_class().get_name()))
    material.modify()
    current_output = LIB.get_material_property_input_node_output_name(material, BASE_COLOR)
    call = LIB.create_material_expression(material, unreal.MaterialExpressionMaterialFunctionCall, -250, -300)
    call.set_material_function(function)
    call.set_editor_property("desc", "The thirsty crop look (Systems.md, section 22): dark and dull while custom data 7 is 1")
    if not (LIB.connect_material_expressions(current, current_output, call, INPUT_NAME)
            and LIB.connect_material_property(call, OUTPUT_NAME, BASE_COLOR)):
        fail("Can't put " + FUNCTION_NAME + " between the healthy colour and Base Color of " + CROP_MATERIAL)
    log(CROP_MATERIAL + ": " + FUNCTION_NAME + " put after " + current.get_class().get_name() + " before Base Color")
    return True


def recompile(material):
    errors = LIB.recompile_material(material)
    if errors:
        fail(material.get_path_name() + " doesn't compile: " + "; ".join(str(e) for e in errors))


def report(function, material):
    expressions = LIB.get_material_function_expressions(function)
    custom = [e for e in expressions if isinstance(e, unreal.MaterialExpressionCustom)]
    log("fact %s nodes = %d, Custom nodes = %d" % (FUNCTION_NAME, len(expressions), len(custom)))
    for name, value in sorted(function_defaults(function).items()):
        log("fact %s %s default = %s" % (FUNCTION_NAME, name, value))
    for e in expressions:
        if isinstance(e, unreal.MaterialExpressionPerInstanceCustomData):
            log("fact %s reads per-instance custom data %d" % (FUNCTION_NAME, e.get_editor_property("data_index")))
    current = LIB.get_material_property_input_node(material, BASE_COLOR)
    feeding = current.get_class().get_name() if current else None
    if isinstance(current, unreal.MaterialExpressionMaterialFunctionCall):
        feeding += " " + current.get_editor_property("material_function").get_name()
        feeders = [i.get_class().get_name() for i in LIB.get_inputs_for_material_expression(material, current)]
        log("fact M_Crop Base Color <- %s <- %s" % (feeding, feeders))
    else:
        log("fact M_Crop Base Color <- %s" % feeding)
    log("fact M_Crop Emissive Color <- %s" % glow_wiring_of(material))
    log("fact M_Crop usages = %s" % usages_of(material))
    stats = LIB.get_statistics(material)  # 0 everywhere when run as a commandlet, which compiles no shaders
    log("fact M_Crop statistics: vertex shader instructions %s, pixel shader instructions %s, samplers %s" % (
        stats.num_vertex_shader_instructions, stats.num_pixel_shader_instructions, stats.num_samplers))
    log("fact M_Crop scalar parameters = %s, vector parameters = %s" % (
        sorted(str(n) for n in LIB.get_scalar_parameter_names(material)),
        sorted(str(n) for n in LIB.get_vector_parameter_names(material))))
    dirty = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
    log("fact M_Crop dirty = %s" % (material.get_outermost() in dirty))


def main():
    material = load(CROP_MATERIAL)
    usages_before = usages_of(material)
    glow_before = glow_wiring_of(material)
    function, rebuilt = set_up_function()
    changed = wire_material(material, function)
    if changed or rebuilt:
        recompile(material)  # a rebuilt function changes what the unchanged call compiles to
    if usages_of(material) != usages_before:
        fail("M_Crop's usages changed: %s -> %s" % (usages_before, usages_of(material)))
    if glow_wiring_of(material) != glow_before:
        fail("M_Crop's Emissive Color wiring changed: %s -> %s" % (glow_before, glow_wiring_of(material)))
    if changed:
        save(material)
    elif material.get_outermost() in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages():
        save(material)  # the recompile left it dirty
    report(function, material)
    log("done")


if __name__ == "__main__":
    main()
