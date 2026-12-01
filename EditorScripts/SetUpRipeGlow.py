# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the ripe crop glow's art (Docs/Systems/15-EffectsAndFeedback.md, "The ripe crop glow"), headless, with the
editor closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpRipeGlow.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

1. MPC_World (/Game/Vestige/Materials): the world's material parameter collection, with the scalar NightFade (default 0),
   which AVestigeSkyLighting writes. A parameter that is already there keeps its ID, so materials that read it stay valid.
2. MF_RipeGlow (/Game/Vestige/Materials): one output, RipeGlow, the glow's emissive colour. Regular nodes only, no Custom
   node; the first node of each step carries a comment saying what the step does.
   Vertex stage, through one VertexInterpolator (the value is constant over an instance):
       Ripe   = PerInstanceCustomData(5, default 0)
       Phase  = frac(sin(dot(ObjectPositionWS.xy / 100, (12.9898, 78.233))) * 43758.5453)
       Pulse  = lerp(RipeGlowMin, 1, 0.5 + 0.5 * sin(2 pi (Time / RipeGlowPeriod + Phase)))
       Night  = lerp(1, RipeGlowNightScale, MPC_World.NightFade)
       out.x  = Ripe * RipeGlowDayStrength * Pulse * Night
       Mutated = PerInstanceCustomData(6, default 0); same Phase and Night, its own Pulse (MutatedGlowPeriod, MutatedGlowMin)
       out.y  = Mutated * MutatedGlowDayStrength * MutatedPulse * Night
   The interpolator carries (out.x, out.y) as a float2.
   Pixel stage: Fresnel(RipeGlowRimExponent, base reflect 0) * (RipeGlowColor * out.x + MutatedGlowColor * out.y)
   * EyeAdaptationInverse.
   The parameters' defaults below are the tuning (groups RipeGlow and MutatedGlow; no MI_Crop_* overrides them, MI_Crop_Mutated
   included: this script clears any override of them it finds). Tune them here and run the
   script again: the graph is rebuilt only when its version or a default differs, and the output node is kept, so the
   materials' links to it hold.
3. M_Crop and M_FarmPlaceholder: a call to MF_RipeGlow feeds Emissive Color (both use the legacy pins, which Substrate
   converts; whatever already fed Emissive Color is kept and added to). A material that already has the call wired is
   left as it is and not saved.
4. L_Farm: the placed AVestigeSkyLighting's WorldParameters is set to MPC_World; the map is saved only when it differs.

Every line it prints starts with "SetUpRipeGlow:", and it ends with the facts of what it made.
"""

import unreal

MATERIAL_FOLDER = "/Game/Vestige/Materials"
COLLECTION_NAME = "MPC_World"
FUNCTION_NAME = "MF_RipeGlow"
MATERIALS = ("/Game/Vestige/Materials/M_Crop", "/Game/Vestige/Materials/M_FarmPlaceholder")
MUTATED_INSTANCE = "/Game/Vestige/Materials/MI_Crop_Mutated"
MAP_PATH = "/Game/Maps/L_Farm"
SKY_LIGHTING_CLASS = "VestigeSkyLighting"

NIGHT_FADE = "NightFade"  # VestigeSkyLighting::NightFadeParameter
RIPE_GLOW_CUSTOM_DATA_INDEX = 5  # FarmTileLooks::RipeGlowCustomDataIndex
MUTATED_GLOW_CUSTOM_DATA_INDEX = 6  # FarmTileLooks::MutatedGlowCustomDataIndex
OUTPUT_NAME = "RipeGlow"
PARAMETER_GROUP = "RipeGlow"

# Bump when the graph's shape changes, so a rerun rebuilds it.
GRAPH_VERSION = 2
DESCRIPTION = ("The ripe crop glow (Docs/Systems/15-EffectsAndFeedback.md): add the output to Emissive Color. "
               "Built by EditorScripts/SetUpRipeGlow.py, graph version %d." % GRAPH_VERSION)

# The tuning: GameDesign.md section 12, "Ripe crops glow", and the guide's parameter list.
RIPE_GLOW_COLOR_HEX = "FFE0A8"  # warm cream, as sRGB
SCALARS = {
    "RipeGlowDayStrength": 3.0,  # display units after EyeAdaptationInverse: 1 is about a white lit surface
    "RipeGlowNightScale": 0.15,  # tuned from the midnight screenshots (2026-11-29); not the design ratio, the glow ignores the exposure bias
    "RipeGlowMin": 0.45,  # the pulse's low point, as a fraction of the peak
    "RipeGlowPeriod": 2.4,  # seconds per pulse
    "RipeGlowRimExponent": 2.0,  # the fresnel's exponent: higher keeps the glow nearer the silhouette
    "MutatedGlowDayStrength": 4.5,  # the ripe mutated glow, GameDesign.md section 12
    "MutatedGlowMin": 0.25,  # its pulse's low point
    "MutatedGlowPeriod": 3.6,  # seconds per pulse: slower than the ripe glow, so the two read apart
}
COLOR_PARAMETER = "RipeGlowColor"
MUTATED_GLOW_COLOR_HEX = "D63A9C"  # the contamination colour, as sRGB
MUTATED_COLOR_PARAMETER = "MutatedGlowColor"
MUTATED_GROUP = "MutatedGlow"

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary


def log(message):
    unreal.log("SetUpRipeGlow: " + message)


def fail(message):
    unreal.log_error("SetUpRipeGlow: " + message)
    raise RuntimeError(message)


def srgb_to_linear(hex_color):
    """A colour written as sRGB hex ("FFE0A8"), as linear (r, g, b)."""
    if len(hex_color) != 6:
        fail("Not an RRGGBB colour: " + hex_color)
    result = []
    for i in range(3):
        c = int(hex_color[2 * i:2 * i + 2], 16) / 255.0
        result.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return tuple(result)


def emissive_plan(current_input_is_glow, glow_feeds_current_input, has_other_input):
    """What to do with a material's Emissive Color: "keep" (the glow already feeds it), "connect" (nothing feeds it) or
    "add" (something else feeds it, so the glow is added to it)."""
    if current_input_is_glow or glow_feeds_current_input:
        return "keep"
    return "add" if has_other_input else "connect"


def load(path):
    asset = ASSETS.load_asset(path)
    if asset is None:
        fail("Can't load " + path)
    return asset


def save(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        fail("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


def create(name, asset_class, factory):
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, MATERIAL_FOLDER, asset_class, factory)
    if asset is None:
        fail("Can't create " + MATERIAL_FOLDER + "/" + name)
    log("made " + MATERIAL_FOLDER + "/" + name)
    return asset


# 1. MPC_World

def set_up_collection():
    path = MATERIAL_FOLDER + "/" + COLLECTION_NAME
    if ASSETS.does_asset_exist(path):
        collection = load(path)
    else:
        collection = create(COLLECTION_NAME, unreal.MaterialParameterCollection,
                            unreal.MaterialParameterCollectionFactoryNew())
    scalars = list(collection.get_editor_property("scalar_parameters"))
    if any(str(p.get_editor_property("parameter_name")) == NIGHT_FADE for p in scalars):
        log(path + " already has " + NIGHT_FADE)
        return collection
    parameter = unreal.CollectionScalarParameter()  # its constructor makes the parameter's ID
    parameter.set_editor_property("parameter_name", NIGHT_FADE)
    parameter.set_editor_property("default_value", 0.0)
    scalars.append(parameter)
    collection.modify()
    collection.set_editor_property("scalar_parameters", scalars)
    save(collection)
    return collection


# 2. MF_RipeGlow

class FunctionGraph:
    """Adds nodes to a material function and connects them, failing on the first connection the library refuses."""

    def __init__(self, function):
        self.function = function

    def node(self, expression_class, x, y, comment=None, **properties):
        expression = LIB.create_material_expression_in_function(self.function, expression_class, x, y)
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
        """A two-input node (A, B), or one input when b is None (the other side a constant property)."""
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(a, expression, "A")
        if b is not None:
            self.connect(b, expression, "B")
        return expression

    def single(self, expression_class, x, y, source, comment=None, **properties):
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(source, expression)
        return expression

    def lerp(self, x, y, a, b, alpha, comment=None, **properties):
        expression = self.node(unreal.MaterialExpressionLinearInterpolate, x, y, comment, **properties)
        if a is not None:
            self.connect(a, expression, "A")
        if b is not None:
            self.connect(b, expression, "B")
        self.connect(alpha, expression, "Alpha")
        return expression

    def scalar(self, name, x, y, comment=None, group=PARAMETER_GROUP):
        return self.node(unreal.MaterialExpressionScalarParameter, x, y, comment, parameter_name=name,
                         default_value=SCALARS[name], group=group)


def build_function_graph(function, collection, output):
    g = FunctionGraph(function)

    # 1. Ripe: the tile's custom data 5, 1 on a ripe crop, 0 otherwise and on meshes drawn outside the field.
    ripe = g.node(unreal.MaterialExpressionPerInstanceCustomData, -2400, -300,
                  "1. Ripe = per-instance custom data 5 (FarmTileLooks::RipeGlowCustomDataIndex), 0 outside the field",
                  data_index=RIPE_GLOW_CUSTOM_DATA_INDEX, const_default_value=0.0)

    # 2. Phase: a hash of the instance's position in metres (vertex stage: in the pixel stage an instanced mesh's
    #    object position is the component's), so neighbours pulse out of step and no wave runs across the field.
    position = g.node(unreal.MaterialExpressionObjectPositionWS, -2400, 0,
                      "2. Phase = frac(sin(dot(ObjectPositionWS.xy / 100, (12.9898, 78.233))) * 43758.5453), "
                      "in the vertex stage so it is the instance's position")
    xy = g.single(unreal.MaterialExpressionComponentMask, -2200, 0, position, r=True, g=True, b=False, a=False)
    metres = g.op(unreal.MaterialExpressionDivide, -2050, 0, xy, const_b=100.0)
    metres_float = g.single(unreal.MaterialExpressionTruncateLWC, -1900, 0, metres)
    seed = g.node(unreal.MaterialExpressionConstant2Vector, -1900, 100, r=12.9898, g=78.233)
    dot = g.op(unreal.MaterialExpressionDotProduct, -1750, 0, metres_float, seed)
    sine = g.single(unreal.MaterialExpressionSine, -1600, 0, dot, period=0.0)  # period 0: plain sin(x)
    scaled = g.op(unreal.MaterialExpressionMultiply, -1450, 0, sine, const_b=43758.5453)
    phase = g.single(unreal.MaterialExpressionFrac, -1300, 0, scaled)

    # 3. Pulse: a smooth sine between RipeGlowMin and 1, RipeGlowPeriod seconds long. Time pauses with the game.
    time = g.node(unreal.MaterialExpressionTime, -1600, 250,
                  "3. Pulse = lerp(RipeGlowMin, 1, 0.5 + 0.5 sin(2 pi (Time / RipeGlowPeriod + Phase)))")
    period = g.scalar("RipeGlowPeriod", -1600, 350)
    cycles = g.op(unreal.MaterialExpressionDivide, -1400, 250, time, period)
    shifted = g.op(unreal.MaterialExpressionAdd, -1150, 150, cycles, phase)
    wave = g.single(unreal.MaterialExpressionSine, -1000, 150, shifted, period=1.0)  # sin(2 pi x)
    half_wave = g.op(unreal.MaterialExpressionMultiply, -850, 150, wave, const_b=0.5)
    unit_wave = g.op(unreal.MaterialExpressionAdd, -700, 150, half_wave, const_b=0.5)
    pulse_min = g.scalar("RipeGlowMin", -700, 280)
    pulse = g.lerp(-500, 150, pulse_min, None, unit_wave, const_b=1.0)

    # 4. Night: the strength falls to RipeGlowNightScale as MPC_World.NightFade goes from 0 (day) to 1 (night).
    night_fade = g.node(unreal.MaterialExpressionCollectionParameter, -900, 500,
                        "4. Night = lerp(1, RipeGlowNightScale, MPC_World.NightFade), NightFade written by "
                        "AVestigeSkyLighting")
    night_fade.set_editor_property("collection", collection)
    night_fade.set_editor_property("parameter_name", NIGHT_FADE)
    night_scale = g.scalar("RipeGlowNightScale", -900, 620)
    night = g.lerp(-650, 500, None, night_scale, night_fade, const_a=1.0)

    # 5. Strength = Ripe x RipeGlowDayStrength x Pulse x Night, passed to the pixel stage by one interpolator.
    day_strength = g.scalar("RipeGlowDayStrength", -500, -300,
                            "5. Strength = Ripe x RipeGlowDayStrength x Pulse x Night (x), and the same for the "
                            "mutated glow (y), to the pixel stage through one float2 VertexInterpolator")
    ripe_strength = g.op(unreal.MaterialExpressionMultiply, -300, -300, ripe, day_strength)
    pulsed = g.op(unreal.MaterialExpressionMultiply, -300, 150, ripe_strength, pulse)
    strength = g.op(unreal.MaterialExpressionMultiply, -150, 300, pulsed, night)

    # 5b. Mutated: custom data 6, its own slower, deeper pulse from the same phase, the same night factor.
    mutated = g.node(unreal.MaterialExpressionPerInstanceCustomData, -2400, 800,
                     "5b. Mutated = per-instance custom data 6 (FarmTileLooks::MutatedGlowCustomDataIndex), 0 outside "
                     "the field; Pulse from MutatedGlowPeriod and MutatedGlowMin, the same phase and night",
                     data_index=MUTATED_GLOW_CUSTOM_DATA_INDEX, const_default_value=0.0)
    mutated_period = g.scalar("MutatedGlowPeriod", -1600, 900, group=MUTATED_GROUP)
    mutated_cycles = g.op(unreal.MaterialExpressionDivide, -1400, 850, time, mutated_period)
    mutated_shifted = g.op(unreal.MaterialExpressionAdd, -1150, 850, mutated_cycles, phase)
    mutated_wave = g.single(unreal.MaterialExpressionSine, -1000, 850, mutated_shifted, period=1.0)
    mutated_half = g.op(unreal.MaterialExpressionMultiply, -850, 850, mutated_wave, const_b=0.5)
    mutated_unit = g.op(unreal.MaterialExpressionAdd, -700, 850, mutated_half, const_b=0.5)
    mutated_min = g.scalar("MutatedGlowMin", -700, 980, group=MUTATED_GROUP)
    mutated_pulse = g.lerp(-500, 850, mutated_min, None, mutated_unit, const_b=1.0)
    mutated_day = g.scalar("MutatedGlowDayStrength", -500, 700, group=MUTATED_GROUP)
    mutated_base = g.op(unreal.MaterialExpressionMultiply, -300, 750, mutated, mutated_day)
    mutated_pulsed = g.op(unreal.MaterialExpressionMultiply, -300, 850, mutated_base, mutated_pulse)
    mutated_strength = g.op(unreal.MaterialExpressionMultiply, -150, 700, mutated_pulsed, night)

    strengths = g.op(unreal.MaterialExpressionAppendVector, -50, 500, strength, mutated_strength)
    interpolator = g.node(unreal.MaterialExpressionVertexInterpolator, 100, 500)
    g.connect(strengths, interpolator, "VS")

    # 6. Pixel stage: the rim, in the glow's colour, held at display strength whatever the exposure.
    fresnel = g.node(unreal.MaterialExpressionFresnel, 0, -100,
                     "6. Glow = Fresnel(RipeGlowRimExponent) x (RipeGlowColor x Strength.x + MutatedGlowColor x "
                     "Strength.y) x EyeAdaptationInverse",
                     base_reflect_fraction=0.0, exponent=SCALARS["RipeGlowRimExponent"])
    rim_exponent = g.scalar("RipeGlowRimExponent", -200, -150)
    g.connect(rim_exponent, fresnel, "ExponentIn")
    color = g.node(unreal.MaterialExpressionVectorParameter, 0, 50, parameter_name=COLOR_PARAMETER,
                   default_value=unreal.LinearColor(*srgb_to_linear(RIPE_GLOW_COLOR_HEX), 1.0), group=PARAMETER_GROUP)
    mutated_color = g.node(unreal.MaterialExpressionVectorParameter, 0, 150, parameter_name=MUTATED_COLOR_PARAMETER,
                           default_value=unreal.LinearColor(*srgb_to_linear(MUTATED_GLOW_COLOR_HEX), 1.0),
                           group=MUTATED_GROUP)
    ripe_mask = g.single(unreal.MaterialExpressionComponentMask, 250, 450, interpolator, r=True, g=False, b=False,
                         a=False)
    mutated_mask = g.single(unreal.MaterialExpressionComponentMask, 250, 600, interpolator, r=False, g=True, b=False,
                            a=False)
    ripe_tint = g.node(unreal.MaterialExpressionMultiply, 450, 0)
    g.connect(color, ripe_tint, "A", "RGB")
    g.connect(ripe_mask, ripe_tint, "B")
    mutated_tint = g.node(unreal.MaterialExpressionMultiply, 450, 150)
    g.connect(mutated_color, mutated_tint, "A", "RGB")
    g.connect(mutated_mask, mutated_tint, "B")
    colours = g.op(unreal.MaterialExpressionAdd, 650, 50, ripe_tint, mutated_tint)
    tinted = g.op(unreal.MaterialExpressionMultiply, 850, -50, fresnel, colours)
    exposure = g.node(unreal.MaterialExpressionEyeAdaptationInverse, 850, 300)  # LightValue 1, Alpha 1 by default
    glow = g.op(unreal.MaterialExpressionMultiply, 1050, 100, tinted, exposure)
    g.connect(glow, output)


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
    wanted[COLOR_PARAMETER] = srgb_to_linear(RIPE_GLOW_COLOR_HEX)
    wanted[MUTATED_COLOR_PARAMETER] = srgb_to_linear(MUTATED_GLOW_COLOR_HEX)
    if set(defaults) != set(wanted):
        return False
    for name, value in wanted.items():
        have = defaults[name]
        pairs = zip(have, value) if isinstance(value, tuple) else [(have, value)]
        if any(abs(a - b) > 1e-4 for a, b in pairs):
            return False
    return True


def set_up_function(collection):
    path = MATERIAL_FOLDER + "/" + FUNCTION_NAME
    if ASSETS.does_asset_exist(path):
        function = load(path)
        if is_function_current(function):
            log(path + " already has graph version %d and the tuning's defaults" % GRAPH_VERSION)
            return function, False
        log(path + " differs: graph rebuilt")
    else:
        function = create(FUNCTION_NAME, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())
    function.modify()
    outputs = []
    for expression in LIB.get_material_function_expressions(function):
        if isinstance(expression, unreal.MaterialExpressionFunctionOutput):
            outputs.append(expression)
        else:
            LIB.delete_material_expression_in_function(function, expression)
    # Keep the output node (its ID is what the materials' calls link to); remove any extra.
    for extra in outputs[1:]:
        LIB.delete_material_expression_in_function(function, extra)
    if outputs:
        output = outputs[0]
    else:
        output = LIB.create_material_expression_in_function(function, unreal.MaterialExpressionFunctionOutput, 900, 100)
    output.set_editor_property("output_name", OUTPUT_NAME)
    output.set_editor_property("description", "The glow's emissive colour: add it to Emissive Color")
    output.set_editor_property("material_expression_editor_x", 900)
    output.set_editor_property("material_expression_editor_y", 100)
    function.set_editor_property("description", DESCRIPTION)
    function.set_editor_property("expose_to_library", False)
    build_function_graph(function, collection, output)
    LIB.update_material_function(function, None)
    save(function)
    return function, True


# 3. M_Crop and M_FarmPlaceholder

def find_glow_calls(material, function):
    return [e for e in LIB.get_material_expressions(material)
            if isinstance(e, unreal.MaterialExpressionMaterialFunctionCall)
            and e.get_editor_property("material_function") == function]


def wire_material(path, function):
    material = load(path)
    emissive = unreal.MaterialProperty.MP_EMISSIVE_COLOR
    current = LIB.get_material_property_input_node(material, emissive)
    calls = find_glow_calls(material, function)
    feeds_current = bool(current) and any(i in calls for i in LIB.get_inputs_for_material_expression(material, current))
    plan = emissive_plan(current in calls if current else False, feeds_current, current is not None)
    if plan == "keep":
        log(path + " already adds " + FUNCTION_NAME + " to Emissive Color")
        return material, False
    material.modify()
    if calls:
        call = calls[0]
    else:
        call = LIB.create_material_expression(material, unreal.MaterialExpressionMaterialFunctionCall, -400, 450)
        call.set_material_function(function)
        call.set_editor_property("desc", "The ripe crop glow (Systems.md, section 15): adds to Emissive Color")
    if plan == "connect":
        if not LIB.connect_material_property(call, OUTPUT_NAME, emissive):
            fail("Can't connect " + FUNCTION_NAME + " to Emissive Color of " + path)
        log(path + ": " + FUNCTION_NAME + " connected to Emissive Color")
    else:
        current_output = LIB.get_material_property_input_node_output_name(material, emissive)
        add = LIB.create_material_expression(material, unreal.MaterialExpressionAdd, -150, 450)
        if not (LIB.connect_material_expressions(current, current_output, add, "A")
                and LIB.connect_material_expressions(call, OUTPUT_NAME, add, "B")
                and LIB.connect_material_property(add, "", emissive)):
            fail("Can't add " + FUNCTION_NAME + " to the Emissive Color of " + path)
        log(path + ": " + FUNCTION_NAME + " added to what fed Emissive Color")
    errors = LIB.recompile_material(material)
    if errors:
        fail(path + " doesn't compile: " + "; ".join(str(e) for e in errors))
    save(material)
    return material, True


def recompile_unchanged(materials):
    """A material whose call was already wired still compiles the function's new graph; report its errors."""
    for material in materials:
        errors = LIB.recompile_material(material)
        if errors:
            fail(material.get_path_name() + " doesn't compile: " + "; ".join(str(e) for e in errors))


def parameter_name_of(entry):
    return str(entry.get_editor_property("parameter_info").get_editor_property("name"))


def without_parameters(entries, parameter_names):
    """The override entries whose parameter isn't one of parameter_names."""
    return [e for e in entries if parameter_name_of(e) not in parameter_names]


def clear_glow_overrides(instance_path, parameter_names):
    """Removes any override of the glow's parameters from a material instance: the tuning lives in the function."""
    instance = load(instance_path)
    scalars = list(instance.get_editor_property("scalar_parameter_values"))
    vectors = list(instance.get_editor_property("vector_parameter_values"))
    kept_scalars = without_parameters(scalars, parameter_names)
    kept_vectors = without_parameters(vectors, parameter_names)
    if len(kept_scalars) == len(scalars) and len(kept_vectors) == len(vectors):
        log(instance_path + " overrides none of the glow's parameters")
        return
    instance.modify()
    instance.set_editor_property("scalar_parameter_values", kept_scalars)
    instance.set_editor_property("vector_parameter_values", kept_vectors)
    LIB.update_material_instance(instance)
    log(instance_path + ": cleared %d glow overrides" % (len(scalars) - len(kept_scalars) + len(vectors) - len(kept_vectors)))
    save(instance)


def save_dirty(materials):
    """Saves the materials the wiring or the recompile left dirty, so the editor doesn't ask for them later."""
    dirty = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
    for material in materials:
        if material.get_outermost() in dirty:
            save(material)


# 4. L_Farm

def set_up_map(collection):
    unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)
    actors = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
              if a.get_class().get_name() == SKY_LIGHTING_CLASS]
    if len(actors) != 1:
        fail("Expected one %s in %s, found %d" % (SKY_LIGHTING_CLASS, MAP_PATH, len(actors)))
    sky = actors[0]
    if sky.get_editor_property("world_parameters") == collection:
        log("already set: %s WorldParameters is %s" % (MAP_PATH, COLLECTION_NAME))
        return sky
    sky.modify()
    sky.set_editor_property("world_parameters", collection)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        fail("Can't save " + MAP_PATH)
    log("set %s WorldParameters to %s and saved the map" % (MAP_PATH, COLLECTION_NAME))
    return sky


def report(collection, function, materials, sky):
    for p in collection.get_editor_property("scalar_parameters"):
        log("fact %s scalar %s default %s" % (COLLECTION_NAME, p.get_editor_property("parameter_name"),
                                               p.get_editor_property("default_value")))
    expressions = LIB.get_material_function_expressions(function)
    custom = [e for e in expressions if isinstance(e, unreal.MaterialExpressionCustom)]
    interpolators = [e for e in expressions if isinstance(e, unreal.MaterialExpressionVertexInterpolator)]
    log("fact %s nodes = %d, Custom nodes = %d, VertexInterpolators = %d" % (
        FUNCTION_NAME, len(expressions), len(custom), len(interpolators)))
    for name, value in sorted(function_defaults(function).items()):
        log("fact %s %s default = %s" % (FUNCTION_NAME, name, value))
    for e in expressions:
        if isinstance(e, unreal.MaterialExpressionCollectionParameter):
            log("fact %s reads %s.%s" % (FUNCTION_NAME, e.get_editor_property("collection").get_name(),
                                          e.get_editor_property("parameter_name")))
        if isinstance(e, unreal.MaterialExpressionPerInstanceCustomData):
            log("fact %s reads per-instance custom data %d" % (FUNCTION_NAME, e.get_editor_property("data_index")))
    dirty = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
    for material in materials:
        name = material.get_name()
        emissive = LIB.get_material_property_input_node(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        front = LIB.get_material_property_input_node(material, unreal.MaterialProperty.MP_FRONT_MATERIAL)
        feeding = emissive.get_class().get_name() if emissive else None
        if isinstance(emissive, unreal.MaterialExpressionMaterialFunctionCall):
            feeding += " " + emissive.get_editor_property("material_function").get_name()
        log("fact %s Emissive Color <- %s; Front Material <- %s (none: legacy pins, converted under Substrate)" % (
            name, feeding, front.get_class().get_name() if front else None))
        log("fact %s used_with_instanced_static_meshes = %s, used_with_nanite = %s, dirty = %s" % (
            name, material.get_editor_property("used_with_instanced_static_meshes"),
            material.get_editor_property("used_with_nanite"), material.get_outermost() in dirty))
        stats = LIB.get_statistics(material)  # 0 everywhere when run as a commandlet, which compiles no shaders
        log("fact %s statistics: vertex shader instructions %s, pixel shader instructions %s, samplers %s, "
            "interpolator scalars %s" % (name, stats.num_vertex_shader_instructions, stats.num_pixel_shader_instructions,
                                  stats.num_samplers, stats.num_interpolator_scalars))
        log("fact %s scalar parameters = %s, vector parameters = %s" % (
            name, sorted(str(n) for n in LIB.get_scalar_parameter_names(material)),
            sorted(str(n) for n in LIB.get_vector_parameter_names(material))))
    chosen = sky.get_editor_property("world_parameters")
    log("fact %s %s WorldParameters = %s" % (MAP_PATH, sky.get_name(), chosen.get_path_name() if chosen else None))


def main():
    collection = set_up_collection()
    function, rebuilt = set_up_function(collection)
    materials = []
    unchanged = []
    for path in MATERIALS:
        material, changed = wire_material(path, function)
        materials.append(material)
        if not changed:
            unchanged.append(material)
    if rebuilt:
        recompile_unchanged(unchanged)
    save_dirty(materials)
    clear_glow_overrides(MUTATED_INSTANCE, set(SCALARS) | {COLOR_PARAMETER, MUTATED_COLOR_PARAMETER})
    sky = set_up_map(collection)
    report(collection, function, materials, sky)
    log("done")


if __name__ == "__main__":
    main()
