# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Build ART-005's mesh and materials from Art/Export/SM_DirtySpring.fbx.

Run UnrealEditor-Cmd.exe Vestige.uproject -run=pythonscript
-script=EditorScripts/ImportDirtySpring.py -AllowCommandletRendering -unattended -nopause.
Default destination is /Game/Developers/VestigeDirtySpring. Add -SpringProduction
to build under /Game/Vestige once the trial has been reviewed.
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

FLOW_STREAKS = """
// Move the narrow bands toward +Y and down the two steps.
float along = Position.y - Position.z * 0.85 - Seconds * 43.0;
float across = Position.x + 0.8 * sin(along * 0.24);
float strand = 0.5 + 0.5 * sin(across * 0.82);
float glint = 0.5 + 0.5 * sin(along * 0.49 + across * 0.23);
return 0.50 + 0.42 * strand * strand * glint;
"""


def fail(message):
    raise RuntimeError("ART-005: " + message)


def node(material, expression_type, **properties):
    expression = LIB.create_material_expression(material, expression_type, 0, 0)
    for key, value in properties.items():
        expression.set_editor_property(key, value, notify_mode=unreal.PropertyAccessChangeNotifyMode.NEVER)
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
    # Keep the exported moss, dry granite and foliage, softening only the submerged bed.
    vertex = node(material, unreal.MaterialExpressionVertexColor)
    position = local_position(material)
    wet = custom(material, SUBMERGED_BED, "Submerged bed", {"Position": position})
    bed_colour = color(material, "Wet Bed Tint", "845E50")
    wet_stone = custom(material, WET_STONE, "Muted wet granite with a dark fissure",
                       {"Tint": bed_colour, "Col": vertex}, unreal.CustomMaterialOutputType.CMOT_FLOAT3)

    # A flatter bed normal removes highlights along the basin's radial support triangles.
    up = node(material, unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0, 0, 1, 1))
    bed_normal = node(material, unreal.MaterialExpressionTransform,
                      transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                      transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    connect(up, bed_normal, "")
    property_input(interpolate(material, up, bed_normal, wet), MP.MP_NORMAL)

    grain = node(material, unreal.MaterialExpressionNoise, scale=0.135, levels=2, level_scale=3.0,
                 noise_function=unreal.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX3D,
                 output_min=0.70, output_max=1.30)
    connect(position, grain, "")
    property_input(multiply(material, interpolate(material, vertex, wet_stone, wet), grain), MP.MP_BASE_COLOR)
    property_input(multiply(material, scalar(material, "Dry Roughness", 0.77), grain), MP.MP_ROUGHNESS)

    reflected = custom(material, DRAIN_GLOW, "Local colour on the submerged drain",
                       {"Position": position, "Wet": wet, "Col": vertex})
    glow(material, color(material, "Submerged Reflection Tint", "AE6385"), reflected, 0.085)


def build_pool(material):
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("translucency_lighting_mode",
                                 unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    hue = color(material, "Contamination Tint", "D63A9C")
    detail = moving_detail(material, POOL_WAVES, "Low waves running from the cascade")
    property_input(color(material, "Surface Tint", "AA688E"), MP.MP_BASE_COLOR)
    property_input(scalar(material, "Roughness", 0.29), MP.MP_ROUGHNESS)
    # A quiet, clear face leaves the modelled crack and pebbles visible under the surface.
    opacity = node(material, unreal.MaterialExpressionLinearInterpolate, const_a=0.17, const_b=0.28)
    connect(detail, opacity, "Alpha")
    property_input(opacity, MP.MP_OPACITY)
    glow(material, hue, detail, 0.075)


def build_flow(material):
    vertex = node(material, unreal.MaterialExpressionVertexColor)
    detail = moving_detail(material, FLOW_STREAKS, "Running streaks across two stone ledges")
    property_input(multiply(material, vertex, detail), MP.MP_BASE_COLOR)
    property_input(scalar(material, "Roughness", 0.27), MP.MP_ROUGHNESS)
    glow(material, vertex, detail, 0.63)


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
        parent.set_editor_property("two_sided", label != "Pool")
        graph(parent)
        LIB.layout_material_expressions(parent)
        check_material_compiles(parent, fail)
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


def main():
    _, switches, _ = unreal.SystemLibrary.parse_command_line(unreal.SystemLibrary.get_command_line())
    production = "SpringProduction" in switches
    root = "/Game/Vestige" if production else "/Game/Developers/VestigeDirtySpring"
    materials = build_materials(root + "/Materials/Spring")
    mesh = import_mesh(root + "/Meshes")
    set_mesh_details(mesh, materials)
    for parent, instance in materials.values():
        save(parent)
        save(instance)
    save(mesh)
    unreal.log("ART-005: saved mesh and its three spring materials in " + root)


if __name__ == "__main__":
    main()
