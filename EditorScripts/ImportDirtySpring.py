# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build ART-005's mesh and materials from Art/Export/SM_DirtySpring.fbx.

Run UnrealEditor-Cmd.exe Vestige.uproject -run=pythonscript
-script=EditorScripts/ImportDirtySpring.py -AllowCommandletRendering -unattended -nopause.
Default destination is /Game/Developers/VestigeDirtySpring. Add -SpringProduction
to build under /Game/Vestige once the trial has been reviewed.
Add -SpringMaterialsOnly to rebuild existing materials without reimporting the mesh.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ImportProp import check_reimport_source, count_collision_shapes, import_parameters, make_pipeline
from Shared import check_material_compiles, save, srgb_to_linear


NAME = "SM_DirtySpring"
FBX = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "Art", "Export", NAME + ".fbx"))
LIB = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
DEFER_NOTIFY = unreal.PropertyAccessChangeNotifyMode.NEVER
FIELDSTONE = "/Game/Vestige/Textures/Fieldstone/T_Farm_Fieldstone_"

ROCK_PROJECTION = """
// 1.15 m per tile preserves the scale of the scan on the spring's shoulders.
float3 P = Position / 115.0;
float3 N = normalize(LocalNormal);
float3 S = sign(N);
float3 W = pow(abs(N), 5.0);
W /= dot(W, float3(1, 1, 1));
float2 Ux = float2(P.y * S.x, P.z) + float2(0.13, 0.29);
float2 Uy = float2(-P.x * S.y, P.z) + float2(0.51, 0.17);
float2 Uz = float2(P.x * S.z, P.y);
"""

ROCK_SURFACE = ROCK_PROJECTION + """
float3 Scan = W.x * Texture2DSample(RockColor, RockColorSampler, Ux).rgb
            + W.y * Texture2DSample(RockColor, RockColorSampler, Uy).rgb
            + W.z * Texture2DSample(RockColor, RockColorSampler, Uz).rgb;
float Rough = W.x * Texture2DSample(RockARM, RockARMSampler, Ux).g
            + W.y * Texture2DSample(RockARM, RockARMSampler, Uy).g
            + W.z * Texture2DSample(RockARM, RockARMSampler, Uz).g;
// Keep the broad vertex colors that identify granite, moss and dry grass.
float Relief = dot(Scan, float3(0.2126, 0.7152, 0.0722)) * 3.0;
float3 Dry = Col.rgb * clamp(0.76 + 1.42 * (Relief - 0.76), 0.39, 1.55);
float3 Bed = WetColor * lerp(0.84, 1.16, saturate(Relief - 0.45));
return float4(lerp(Dry, Bed, Wet), lerp(clamp(Rough, 0.50, 0.86), 0.32, Wet));
"""

ROCK_NORMAL = ROCK_PROJECTION + """
float2 X = Texture2DSample(RockNormal, RockNormalSampler, Ux).rg * 2.0 - 1.0;
float2 Y = Texture2DSample(RockNormal, RockNormalSampler, Uy).rg * 2.0 - 1.0;
float2 Z = Texture2DSample(RockNormal, RockNormalSampler, Uz).rg * 2.0 - 1.0;
float3 D = W.x * float3(0, X.x * S.x, X.y)
         + W.y * float3(-Y.x * S.y, 0, Y.y)
         + W.z * float3(Z.x * S.z, Z.y, 0);
D -= N * dot(N, D);
return normalize(lerp(N, float3(0, 0, 1), Wet) + D * lerp(0.83, 0.20, Wet));
"""

# These are in local centimetres, with the front of the spring at +Y.
POOL_WAVES = """
float2 bottomOfFalls = float2(15.0, -22.0);
float2 delta = Position.xy - bottomOfFalls;
delta.y *= 1.35;
float distanceFromFalls = length(delta);
float wave = sin(distanceFromFalls * 0.39 - Seconds * 4.1);
float crossWave = sin(dot(Position.xy, float2(0.17, 0.29)) + Seconds * 1.7);
float fade = 1.0 - smoothstep(25.0, 100.0, distanceFromFalls);
return 0.50 + 0.07 * crossWave + 0.22 * fade * wave;
"""

SUBMERGED_BED = """
// The pool is centred at (0, 15) and reaches the waterline at Z 19.
float2 basin = (Position.xy - float2(0.0, 15.0)) / float2(184.0, 122.5);
return (1.0 - smoothstep(0.60, 0.96, dot(basin, basin)))
     * smoothstep(4.0, 7.0, Position.z)
     * (1.0 - smoothstep(16.0, 19.0, Position.z));
"""

WET_STONE = """
// Fill in the radial bed colours while retaining the dark rock inside the fissure.
return Tint.rgb * lerp(0.05, 1.0, smoothstep(0.030, 0.120, Col.r));
"""

DRAIN_GLOW = """
// Light only the submerged bed immediately around the fissure.
float2 bed = (Position.xy - float2(-38.5, 53.0)) / float2(65.0, 32.0);
float nearDrain = 1.0 - smoothstep(0.10, 1.0, dot(bed, bed));
return Wet * nearDrain * smoothstep(0.030, 0.150, Col.r);
"""

WATER_NORMAL = """
// Two low-amplitude waves move at different speeds across the water surface.
float3 N = normalize(LocalNormal);
float X = Position.x;
float V = Position.y - Position.z * 0.62;
float B = Seconds;
float2 slope = float2(sin(X * 0.154 + V * 0.058 - B * 3.7)
                          + 0.49 * sin(X * 0.301 - V * 0.041 + B * 2.9),
                      sin(X * 0.093 - V * 0.147 + B * 3.0)
                          + 0.42 * sin(X * 0.18 + V * 0.176 - B * 4.7));
float3 D = float3(slope, 0);
return normalize(N + Strength * (D - N * dot(D, N)));
"""

CASCADE_DETAIL = """
// Long channels move down the curved sheet. Foam breaks up at the splash points.
float X = Position.x - 15.0;
float Y = Position.y;
float V = Y - 0.72 * Position.z;
float T = Seconds;
float channel = 0.46 + 0.27 * sin(X * 0.58 + 1.1 * sin(V * 0.082 - T * 3.1 + X * 0.13))
                      + 0.22 * sin(X * 1.07 + V * 0.09 - T * 3.7);
float broken = 0.45 + 0.32 * sin(X * 0.65 + V * 0.24 - T * 7.7)
                     + 0.23 * sin(X * 0.38 + V * 0.47 - T * 14.2);
float ledge = 0.39 * exp(-pow(abs((Y + 82.0 + 2.5 * sin(X * 0.33)) / 2.6), 2.0))
            + 0.44 * exp(-pow(abs((Y + 54.0 + 2.0 * sin(X * 0.52)) / 2.8), 2.0))
            + 0.82 * exp(-pow(abs((Y + 25.0 + 2.8 * sin(X * 0.35)) / 4.1), 2.0));
float crest = smoothstep(0.51, 0.89, broken);
float strand = smoothstep(0.57, 0.86, channel);
float foam = saturate(crest * ledge + strand * smoothstep(0.18, 0.72, broken) * 0.87);
float arc = smoothstep(0.38, 0.49, Col.g);
return float2(lerp(saturate(channel), 0.16, arc), lerp(foam, 0.16 + 0.44 * crest, arc));
"""


def fail(message):
    raise RuntimeError("ART-005: " + message)


def node(material, expression_type, **properties):
    expression = LIB.create_material_expression(material, expression_type, 0, 0)
    for key, value in properties.items():
        expression.set_editor_property(key, value, notify_mode=DEFER_NOTIFY)
    return expression


def connect(source, target, target_input, output=""):
    if not LIB.connect_material_expressions(source, output, target, target_input):
        fail(f"Can't connect {source.get_name()} to {target.get_name()}.{target_input}")


def property_input(expression, target, output=""):
    if not LIB.connect_material_property(expression, output, target):
        fail(f"Can't connect {expression.get_name()} to {target}")


def scalar(material, name, value):
    return node(material, unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)


def color(material, name, rgb):
    return node(material, unreal.MaterialExpressionVectorParameter, parameter_name=name,
                default_value=unreal.LinearColor(*srgb_to_linear(rgb), 1.0))


def local_position(material):
    world = node(material, unreal.MaterialExpressionWorldPosition)
    space = unreal.MaterialPositionTransformSource
    local = node(material, unreal.MaterialExpressionTransformPosition,
                 transform_source_type=space.TRANSFORMPOSSOURCE_WORLD,
                 transform_type=space.TRANSFORMPOSSOURCE_LOCAL)
    connect(world, local, "")
    return local


def transform_vector(material, expression, source, target):
    transformed = node(material, unreal.MaterialExpressionTransform, transform_source_type=source,
                       transform_type=target)
    connect(expression, transformed, "")
    return transformed


def local_normal(material):
    return transform_vector(material, node(material, unreal.MaterialExpressionVertexNormalWS),
                            unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                            unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)


def world_normal(material, expression):
    material.set_editor_property("tangent_space_normal", False, notify_mode=DEFER_NOTIFY)
    normal = transform_vector(material, expression, unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                             unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    property_input(normal, MP.MP_NORMAL)


def fieldstone_texture(material, suffix, sampler):
    texture = unreal.EditorAssetLibrary.load_asset(FIELDSTONE + suffix)
    if not isinstance(texture, unreal.Texture2D):
        fail(f"Missing approved Fieldstone texture {suffix}")
    return node(material, unreal.MaterialExpressionTextureObjectParameter, parameter_name="Fieldstone " + suffix,
                texture=texture, sampler_type=sampler)


def mask(material, expression, *, r=False, g=False, b=False, a=False):
    component = node(material, unreal.MaterialExpressionComponentMask, r=r, g=g, b=b, a=a)
    connect(expression, component, "")
    return component


def multiply(material, left, right):
    product = node(material, unreal.MaterialExpressionMultiply)
    connect(left, product, "A")
    connect(right, product, "B")
    return product


def custom(material, code, label, sources, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1):
    inputs = []
    for name in sources:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    detail = node(material, unreal.MaterialExpressionCustom, description=label, inputs=inputs, code=code.strip(),
                  output_type=output_type)
    for name, source in sources.items():
        connect(source, detail, name)
    return detail


def moving_detail(material, code, label):
    return custom(material, code, label, {"Position": local_position(material),
                                         "Seconds": node(material, unreal.MaterialExpressionTime)})


def interpolate(material, first, second, weight):
    mix = node(material, unreal.MaterialExpressionLinearInterpolate)
    connect(first, mix, "A")
    connect(second, mix, "B")
    connect(weight, mix, "Alpha")
    return mix


def glow(material, hue, detail, strength):
    # Display units keep the cue readable under the farm's changing exposure.
    brightness = multiply(material, detail, scalar(material, "Glow Strength", strength))
    exposed = node(material, unreal.MaterialExpressionEyeAdaptationInverse)
    connect(brightness, exposed, "")
    property_input(multiply(material, hue, exposed), MP.MP_EMISSIVE_COLOR)


def build_granite(material):
    vertex = node(material, unreal.MaterialExpressionVertexColor)
    position = local_position(material)
    normal = local_normal(material)
    wet = custom(material, SUBMERGED_BED, "Submerged bed", {"Position": position})
    bed_colour = color(material, "Wet Bed Tint", "845663")
    wet_stone = custom(material, WET_STONE, "Muted wet granite with a dark fissure",
                       {"Tint": bed_colour, "Col": vertex}, unreal.CustomMaterialOutputType.CMOT_FLOAT3)

    sampler = unreal.MaterialSamplerType
    surface = custom(material, ROCK_SURFACE, "Fieldstone colour and roughness in local space", {
        "Position": position, "LocalNormal": normal, "Col": vertex, "WetColor": wet_stone, "Wet": wet,
        "RockColor": fieldstone_texture(material, "BaseColor", sampler.SAMPLERTYPE_COLOR),
        "RockARM": fieldstone_texture(material, "ARM", sampler.SAMPLERTYPE_MASKS),
    }, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    property_input(mask(material, surface, r=True, g=True, b=True), MP.MP_BASE_COLOR)
    property_input(mask(material, surface, a=True), MP.MP_ROUGHNESS)
    relief = custom(material, ROCK_NORMAL, "Triplanar stone relief over the dry and wet bed", {
        "Position": position, "LocalNormal": normal, "Wet": wet,
        "RockNormal": fieldstone_texture(material, "Normal", sampler.SAMPLERTYPE_NORMAL),
    }, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    world_normal(material, relief)

    reflected = custom(material, DRAIN_GLOW, "Local colour on the submerged drain",
                       {"Position": position, "Wet": wet, "Col": vertex})
    glow(material, color(material, "Submerged Reflection Tint", "AE6385"), reflected, 0.085)


def moving_water_normal(material, normal_strength):
    ripple = custom(material, WATER_NORMAL, "Moving water normals", {
        "Position": local_position(material), "LocalNormal": local_normal(material),
        "Seconds": node(material, unreal.MaterialExpressionTime),
        "Strength": scalar(material, "Wave Normal Strength", normal_strength),
    }, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    world_normal(material, ripple)


def build_pool(material):
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT, notify_mode=DEFER_NOTIFY)
    material.set_editor_property("translucency_lighting_mode",
                                 unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,
                                 notify_mode=DEFER_NOTIFY)
    moving_water_normal(material, 0.038)
    hue = color(material, "Contamination Tint", "D63A9C")
    detail = moving_detail(material, POOL_WAVES, "Low waves running from the cascade")
    property_input(color(material, "Surface Tint", "AC5892"), MP.MP_BASE_COLOR)
    property_input(scalar(material, "Roughness", 0.27), MP.MP_ROUGHNESS)
    edge = node(material, unreal.MaterialExpressionFresnel, exponent=3.5, base_reflect_fraction=0.0)
    opacity = custom(material, "return 0.21 + 0.095 * Waves + 0.11 * Rim;",
                     "Clear water across the shallows with a stronger grazing surface",
                     {"Waves": detail, "Rim": edge})
    property_input(opacity, MP.MP_OPACITY)
    glow(material, hue, detail, 0.49)


def build_flow(material):
    # Keep the aerated falling sheet readable where the rock behind it is dark.
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE, notify_mode=DEFER_NOTIFY)
    moving_water_normal(material, 0.12)
    flow = custom(material, CASCADE_DETAIL, "Flow channels and broken foam at the ledges", {
        "Position": local_position(material), "Seconds": node(material, unreal.MaterialExpressionTime),
        "Col": node(material, unreal.MaterialExpressionVertexColor),
    }, unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    channel = mask(material, flow, r=True)
    foam = mask(material, flow, g=True)
    body = color(material, "Cascade Tint", "6E5068")
    highlight = color(material, "Cascade Foam", "F4DFEB")
    property_input(interpolate(material, body, highlight, foam), MP.MP_BASE_COLOR)
    roughness = node(material, unreal.MaterialExpressionLinearInterpolate, const_a=0.19, const_b=0.41)
    connect(foam, roughness, "Alpha")
    property_input(roughness, MP.MP_ROUGHNESS)
    # Keep continuous contamination colour at farm distance, even between narrow highlights.
    strength = custom(material, "return 0.19 + 0.32 * Channel + 1.06 * Foam;",
                      "Glints along flowing strands", {"Channel": channel, "Foam": foam})
    glow(material, interpolate(material, color(material, "Cascade Glow", "AB6A97"), highlight, foam),
         strength, 0.34)


MATERIALS = (
    ("Granite", build_granite),
    ("Pool", build_pool),
    ("Flow", build_flow),
)


def make_or_load(folder, name, asset_class, factory):
    path = folder + "/" + name
    editor_assets = unreal.EditorAssetLibrary
    asset = (editor_assets.load_asset(path) if editor_assets.does_asset_exist(path)
             else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory))
    if not isinstance(asset, asset_class):
        fail(f"{path} isn't a {asset_class.__name__}")
    return asset


def build_materials(folder):
    built = {}
    for label, graph in MATERIALS:
        parent = make_or_load(folder, "M_Spring_" + label, unreal.Material, unreal.MaterialFactoryNew())
        LIB.delete_all_material_expressions(parent)
        parent.set_editor_property("two_sided", label != "Pool", notify_mode=DEFER_NOTIFY)
        graph(parent)
        LIB.layout_material_expressions(parent)
        check_material_compiles(parent, fail)
        statistics = LIB.get_statistics(parent)
        unreal.log(f"ART-005: {parent.get_name()} "
                   f"{statistics.get_editor_property('num_pixel_shader_instructions')} pixel instructions, "
                   f"{statistics.get_editor_property('num_pixel_texture_samples')} pixel texture samples, "
                   f"{statistics.get_editor_property('num_samplers')} samplers")
        instance = make_or_load(folder, "MI_Spring_" + label, unreal.MaterialInstanceConstant,
                                unreal.MaterialInstanceConstantFactoryNew())
        LIB.set_material_instance_parent(instance, parent)
        LIB.update_material_instance(instance)
        built[instance.get_name()] = (parent, instance)
    return built


def import_mesh(folder):
    path = folder + "/" + NAME
    if count_collision_shapes(FBX, NAME) != 2:
        fail("The source FBX must carry its two checked-in convex hulls")
    pipeline = make_pipeline(has_collision=True, textured=False)
    common = pipeline.get_editor_property("common_meshes_properties")
    common.set_editor_property("vertex_color_import_option", unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE)
    common.set_editor_property("recompute_normals", False)
    pipeline.get_editor_property("mesh_pipeline").set_editor_property("build_nanite", False)
    # Assign the three already-built instances by their exported slot names below.
    pipeline.get_editor_property("material_pipeline").set_editor_property("import_materials", False)
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    existing = unreal.EditorAssetLibrary.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if existing is None:
        source = unreal.InterchangeManager.create_source_data(FBX)
        result = manager.import_asset(folder, source, import_parameters(pipeline, None))
    else:
        check_reimport_source(existing, FBX)
        result = manager.reimport_asset(existing, import_parameters(pipeline, existing))
    if not (result[0] if isinstance(result, tuple) else result):
        fail("Interchange couldn't import " + FBX)
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(mesh, unreal.StaticMesh):
        fail("Import did not create " + path)
    return mesh


def set_mesh_details(mesh, materials):
    slots = list(mesh.get_editor_property("static_materials"))
    names = [str(slot.get_editor_property("material_slot_name")) for slot in slots]
    if len(names) != 3 or set(names) != set(materials):
        fail(f"Expected three original FBX slots, got {names}")
    for slot, name in zip(slots, names):
        slot.set_editor_property("material_interface", materials[name][1])
    mesh.set_editor_property("static_materials", slots)

    unreal.load_module("StaticMeshEditor")
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if editor is None:
        fail("No StaticMeshEditorSubsystem")
    reduction = unreal.StaticMeshReductionOptions()
    reduction.set_editor_property("auto_compute_lod_screen_size", False)
    levels = []
    for percent, screen in ((1.0, 1.0), (0.50, 0.25), (0.25, 0.10)):
        level = unreal.StaticMeshReductionSettings()
        level.set_editor_property("percent_triangles", percent)
        level.set_editor_property("screen_size", screen)
        levels.append(level)
    reduction.set_editor_property("reduction_settings", levels)
    lod_count = editor.set_lods(mesh, reduction)
    if lod_count != len(levels):
        fail(f"Expected {len(levels)} LODs, editor returned {lod_count}")
    if editor.get_nanite_settings(mesh).get_editor_property("enabled"):
        fail("Nanite must stay off on the combined translucent mesh")
    if not editor.has_vertex_colors(mesh):
        fail("The imported mesh lost its FBX vertex colours")
    for lod in range(lod_count):
        seen = set()
        for section in range(mesh.get_num_sections(lod)):
            index = editor.get_lod_material_slot(mesh, lod, section)
            if not 0 <= index < len(names):
                fail(f"LOD {lod}: invalid material for section {section}")
            name = names[index]
            editor.enable_section_cast_shadow(mesh, name == "MI_Spring_Granite", lod, section)
            seen.add(name)
        if seen != set(names):
            fail(f"LOD {lod}: material sections did not survive mesh reduction")

    bounds = mesh.get_bounding_box()
    size = bounds.max - bounds.min
    body = mesh.get_editor_property("body_setup")
    collision = body.get_editor_property("agg_geom")
    hull_count = len(collision.get_editor_property("convex_elems"))
    other_count = sum(len(collision.get_editor_property(prop)) for prop in ("box_elems", "sphere_elems", "sphyl_elems"))
    triangles = [mesh.get_num_triangles(lod) for lod in range(lod_count)]
    if hull_count != 2 or other_count or triangles[0] != 7536:
        fail(f"Wrong geometry: {triangles} triangles by LOD, {hull_count} convex and {other_count} other shapes")
    if any(abs(actual - expected) > 0.25 for actual, expected in zip((size.x, size.y, size.z),
                                                                   (393.56, 296.97, 143.03))):
        fail(f"Wrong import scale: {size}")
    unreal.log(f"ART-005: {mesh.get_path_name()} size {size} cm, bounding box {bounds.min} to {bounds.max}")
    unreal.log(f"ART-005: {triangles} triangles per LOD, Nanite off, {hull_count} UCX hulls, "
               f"{len(mesh.get_sockets_by_tag(''))} sockets, slots {names}. Only granite casts shadows.")


def check_existing_material_slots(root, folder):
    mesh = unreal.EditorAssetLibrary.load_asset(root + "/Meshes/" + NAME)
    if not isinstance(mesh, unreal.StaticMesh):
        fail("A materials-only update requires the existing spring mesh")
    slots = {
        str(slot.get_editor_property("material_slot_name")): slot.get_editor_property("material_interface")
        for slot in mesh.get_editor_property("static_materials")
    }
    for label, _ in MATERIALS:
        name = "MI_Spring_" + label
        instance = slots.get(name)
        path = f"{folder}/{name}.{name}"
        if not isinstance(instance, unreal.MaterialInstanceConstant) or instance.get_path_name() != path:
            fail(f"A materials-only update requires the existing mesh slot {name} to point to {path}")
        parent = instance.get_editor_property("parent")
        parent_name = "M_Spring_" + label
        path = f"{folder}/{parent_name}.{parent_name}"
        if not isinstance(parent, unreal.Material) or parent.get_path_name() != path:
            fail(f"A materials-only update requires {name} to use {path}")


def main():
    _, switches, _ = unreal.SystemLibrary.parse_command_line(unreal.SystemLibrary.get_command_line())
    production = "SpringProduction" in switches
    root = "/Game/Vestige" if production else "/Game/Developers/VestigeDirtySpring"
    folder = root + "/Materials/Spring"
    materials_only = "SpringMaterialsOnly" in switches
    if materials_only:
        check_existing_material_slots(root, folder)
    materials = build_materials(folder)
    if not materials_only:
        mesh = import_mesh(root + "/Meshes")
        set_mesh_details(mesh, materials)
    for parent, instance in materials.values():
        save(parent)
        save(instance)
    if not materials_only:
        save(mesh)
    saved = "three spring materials" if materials_only else "mesh and its three spring materials"
    unreal.log(f"ART-005: saved {saved} in {root}")


if __name__ == "__main__":
    main()
