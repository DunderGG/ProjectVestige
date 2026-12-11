# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the Landscape's dead grass (Docs/Systems/30-Landscape.md, "Grass"), headless, with the editor closed and
VestigeEditor built. Run Art/Blender/make_dead_grass.py first (it writes the two FBXs); run
EditorScripts/SetUpGroundMaterial.py after this script (it adds the grass output to M_Landscape, which needs the grass type).

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpDeadGrass.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

In /Game/Vestige/Environment/Ground:
1. M_DeadGrass: opaque, two-sided, lit, no World Position Offset, no Pixel Depth Offset, a constant world-up normal. Base Color =
   the BaseColor parameter (the DeadGrass paint layer's colour, so the grass's far edge doesn't show) times a vertex-colour
   ramp (0.7 at the base to 1.2 at the tip), Roughness 0.9. "Used with Nanite" and "Used with Instanced Static
   Meshes" are set and saved on the material.
2. SM_DeadGrass_Tuft and SM_DeadGrass_Stalks, imported from Art/Export: Nanite (fallback at 100% of the triangles), no
   LODs, no collision, no shadows, vertex colours imported, the slot "M_DeadGrass" given M_DeadGrass.
3. LGT_DeadGrass: a Landscape Grass Type with the two meshes as varieties, every value from GRASS_TABLE below (the
   guide's table), the per-quality fields set to the same values. The values are logged as old -> new when they change.

It saves only those assets. Every line it prints starts with "SetUpDeadGrass:".
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared
from EditorScripts import SetUpGroundMaterial as Ground

FOLDER = Ground.FOLDER
MATERIAL_NAME = "M_DeadGrass"
GRASS_TYPE_NAME = "LGT_DeadGrass"
EXPORT_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Export"))
MAX_TRIANGLES = 50

# Bump when the material graph changes, so a rerun rebuilds it.
GRAPH_VERSION = 2
VERSION_COMMENT = ("1. The vertex colour's red: 0 at the foot of a blade, 1 at its tip. "
                   "Built by EditorScripts/SetUpDeadGrass.py, graph version %d." % GRAPH_VERSION)
# The ground colour of the DeadGrass layer, so the grass's far edge doesn't show (Ground.LAYERS holds it).
BASE_COLOUR_HEX = next(layer["colour"] for layer in Ground.LAYERS if layer["name"] == "DeadGrass")
ROUGHNESS = 0.9
FOOT_BRIGHTNESS = 0.7   # the vertex-colour ramp: the foot of a blade ...
TIP_BRIGHTNESS = 1.2    # ... to its tip, around 0.95 on average
SPECULAR = 0.2

# Docs/Systems/30-Landscape.md, "Grass": density is instances per 100 m^2 at full weight; cull distances in cm.
VARIETIES = (
    {"mesh": "SM_DeadGrass_Tuft", "density": 120.0},
    {"mesh": "SM_DeadGrass_Stalks", "density": 30.0},
)
START_CULL_CM = 0
END_CULL_CM = 4000
SCALE_MIN, SCALE_MAX = 0.8, 1.25
WEIGHT_ATTENUATION = 0.5
PLACEMENT_JITTER = 1.0

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary


def log(message):
    Shared.log("SetUpDeadGrass", message)


def fail(message):
    Shared.fail("SetUpDeadGrass", message)


def save(asset):
    Shared.save(asset, log, fail)


def build_material_graph(material):
    g = Ground.Graph(material)
    colour = g.colour("BaseColor", BASE_COLOUR_HEX, 0, 0, "2. Base Color = BaseColor x the ramp")
    ramp_red = g.single(unreal.MaterialExpressionComponentMask, -800, 200,
                        g.node(unreal.MaterialExpressionVertexColor, -1000, 200, VERSION_COMMENT),
                        r=True, g=False, b=False, a=False)
    ramp = g.node(unreal.MaterialExpressionLinearInterpolate, -550, 200, "3. Darker at the foot of a blade",
                  const_a=FOOT_BRIGHTNESS, const_b=TIP_BRIGHTNESS)
    g.connect(ramp_red, ramp, "Alpha")
    base = g.op(unreal.MaterialExpressionMultiply, 300, 100, colour, ramp)
    LIB.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = g.node(unreal.MaterialExpressionScalarParameter, 300, 400, "4. Matte", parameter_name="Roughness",
                   default_value=ROUGHNESS, group=Ground.PARAMETER_GROUP)
    LIB.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    specular = g.node(unreal.MaterialExpressionConstant, 300, 500, r=SPECULAR)
    LIB.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    # Every blade is lit as if it faced straight up, like the ground it grows from and on both its faces: upright blades
    # lit by their own normals read nearly black beside the ground (and a back face gets the flipped normal), so
    # the grass's tone would not match the DeadGrass layer's. A constant, not a texture.
    up = g.node(unreal.MaterialExpressionConstant3Vector, 0, 700, "5. Normal: straight up in world space",
                constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0))
    LIB.connect_material_property(up, "", unreal.MaterialProperty.MP_NORMAL)


def set_up_material():
    path = FOLDER + "/" + MATERIAL_NAME
    created = not ASSETS.does_asset_exist(path)
    if created:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(MATERIAL_NAME, FOLDER, unreal.Material,
                                                                           unreal.MaterialFactoryNew())
        if material is None:
            fail("Can't create " + path)
        log("made " + path)
    else:
        material = Shared.load(path, fail)
    changed = created
    settings = (("blend_mode", unreal.BlendMode.BLEND_OPAQUE), ("two_sided", True),
                ("tangent_space_normal", False),  # the Normal input is a world-space direction
                ("used_with_nanite", True), ("used_with_instanced_static_meshes", True))  # the cook needs both saved
    if Shared.set_properties_if_different(material, settings):
        changed = True
    if not any(e.get_editor_property("desc") == VERSION_COMMENT for e in LIB.get_material_expressions(material)):
        material.modify()
        LIB.delete_all_material_expressions(material)
        for leftover in LIB.get_material_expressions(material):
            LIB.delete_material_expression(material, leftover)
        if LIB.get_num_material_expressions(material) != 0:
            fail("Can't clear the graph of " + MATERIAL_NAME)
        build_material_graph(material)
        changed = True
    errors = LIB.recompile_material(material)
    if errors:
        fail(MATERIAL_NAME + " doesn't compile: " + "; ".join(str(e) for e in errors))
    if changed:
        save(material)
    else:
        log(MATERIAL_NAME + " is up to date: nothing saved")
    return material


def make_pipeline():
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_property("use_source_name_for_asset", True)
    common = pipeline.get_editor_property("common_meshes_properties")
    common.set_editor_property("import_lods", False)
    common.set_editor_property("vertex_color_import_option", unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE)
    meshes = pipeline.get_editor_property("mesh_pipeline")
    for name, value in (("import_static_meshes", True), ("import_skeletal_meshes", False),
                        ("import_geometry_caches", False), ("build_nanite", True), ("generate_lightmap_u_vs", False),
                        ("collision", False), ("force_collision_primitive_generation", False)):
        meshes.set_editor_property(name, value)
    materials = pipeline.get_editor_property("material_pipeline")
    materials.set_editor_property("import_materials", False)  # the slot is given M_DeadGrass below
    return pipeline


def import_mesh(name):
    fbx = os.path.join(EXPORT_DIR, name + ".fbx")
    if not os.path.isfile(fbx):
        fail("Can't find " + fbx + "; run Art/Blender/make_dead_grass.py first")
    path = FOLDER + "/" + name
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    pipeline = make_pipeline()  # kept referenced until the import is done
    parameters = unreal.ImportAssetParameters()
    parameters.set_editor_property("is_automated", True)
    parameters.set_editor_property("replace_existing", True)
    parameters.set_editor_property("override_pipelines", [unreal.SoftObjectPath(pipeline.get_path_name())])
    existing = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None
    if existing is not None:
        parameters.set_editor_property("reimport_asset", existing)
        result = manager.reimport_asset(existing, parameters)
    else:
        result = manager.import_asset(FOLDER, unreal.InterchangeManager.create_source_data(fbx), parameters)
    if not (result[0] if isinstance(result, tuple) else result):
        fail("Interchange couldn't import " + fbx)
    mesh = ASSETS.load_asset(path)
    if mesh is None or not isinstance(mesh, unreal.StaticMesh):
        fail("Importing " + fbx + " didn't give a StaticMesh at " + path)
    return mesh


def mesh_is_current(name):
    """True when the mesh asset was saved after its FBX was written, so a rerun has nothing to import."""
    asset_file = os.path.join(unreal.Paths.project_content_dir(), "Vestige", "Environment", "Ground", name + ".uasset")
    fbx = os.path.join(EXPORT_DIR, name + ".fbx")
    return os.path.isfile(asset_file) and os.path.isfile(fbx) and os.path.getmtime(asset_file) >= os.path.getmtime(fbx)


def set_up_mesh(name, material, editor):
    if mesh_is_current(name):
        mesh = Shared.load(FOLDER + "/" + name, fail)
        check_mesh(mesh, editor)
        log(name + " is up to date: nothing imported or saved")
        return mesh
    mesh = import_mesh(name)
    slots = list(mesh.get_editor_property("static_materials"))
    if len(slots) != 1 or str(slots[0].get_editor_property("material_slot_name")) != MATERIAL_NAME:
        fail("%s should have the one slot %s, has %s" % (
            name, MATERIAL_NAME, [str(s.get_editor_property("material_slot_name")) for s in slots]))
    slots[0].set_editor_property("material_interface", material)
    mesh.modify()
    mesh.set_editor_property("static_materials", slots)
    settings = editor.get_nanite_settings(mesh)
    settings.set_editor_property("enabled", True)
    settings.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
    settings.set_editor_property("fallback_percent_triangles", 1.0)
    settings.set_editor_property("keep_percent_triangles", 1.0)
    editor.set_nanite_settings(mesh, settings, apply_changes=True)
    for section in range(mesh.get_num_sections(0)):
        if editor.is_section_cast_shadow_enabled(mesh, 0, section):
            editor.enable_section_cast_shadow(mesh, False, 0, section)
    check_mesh(mesh, editor)
    save(mesh)
    return mesh


def check_mesh(mesh, editor):
    bounds = mesh.get_bounding_box()
    size = bounds.max - bounds.min
    triangles = mesh.get_num_triangles(0)
    nanite = editor.get_nanite_settings(mesh)
    shapes = mesh.get_editor_property("body_setup").get_editor_property("agg_geom")
    simple = (len(shapes.get_editor_property("convex_elems")) + len(shapes.get_editor_property("box_elems"))
              + len(shapes.get_editor_property("sphere_elems")) + len(shapes.get_editor_property("sphyl_elems")))
    log("fact %s triangles %d, LODs %d, bounds min (%.1f, %.1f, %.1f) max (%.1f, %.1f, %.1f) cm, size %.1f x %.1f x %.1f" % (
        mesh.get_name(), triangles, editor.get_lod_count(mesh), bounds.min.x, bounds.min.y, bounds.min.z, bounds.max.x,
        bounds.max.y, bounds.max.z, size.x, size.y, size.z))
    log("fact %s Nanite %s, simple collision shapes %d, sockets %d, slots %s, cast shadow per section %s" % (
        mesh.get_name(), nanite.get_editor_property("enabled"), simple, len(mesh.get_sockets_by_tag("")),
        [(str(s.get_editor_property("material_slot_name")), s.get_editor_property("material_interface").get_name())
         for s in mesh.get_editor_property("static_materials")],
        [editor.is_section_cast_shadow_enabled(mesh, 0, s) for s in range(mesh.get_num_sections(0))]))
    if triangles > MAX_TRIANGLES:
        fail("%s has %d triangles, over %d" % (mesh.get_name(), triangles, MAX_TRIANGLES))
    if not nanite.get_editor_property("enabled"):
        fail(mesh.get_name() + " has Nanite off")
    if simple:
        fail(mesh.get_name() + " has simple collision: the farmer walks through grass")


def per_platform(struct_class, value):
    result = struct_class()
    result.set_editor_property("default", value)
    return result


def set_property(target, name, value, description):
    old = target.get_editor_property(name)
    if old == value or (hasattr(old, "export_text") and old.export_text() == value.export_text()):
        return False
    target.set_editor_property(name, value)
    log("%s: %s -> %s" % (description, old, value))
    return True


def variety_values(mesh, density):
    """The guide's table for one variety, as (property, value) pairs. Per-quality fields hold the same numbers."""
    return (
        ("grass_mesh", mesh),
        ("grass_density", per_platform(unreal.PerPlatformFloat, density)),
        ("grass_density_quality", per_platform(unreal.PerQualityLevelFloat, density)),
        ("use_grid", True),
        ("placement_jitter", PLACEMENT_JITTER),
        ("start_cull_distance", per_platform(unreal.PerPlatformInt, START_CULL_CM)),
        ("start_cull_distance_quality", per_platform(unreal.PerQualityLevelInt, START_CULL_CM)),
        ("end_cull_distance", per_platform(unreal.PerPlatformInt, END_CULL_CM)),
        ("end_cull_distance_quality", per_platform(unreal.PerQualityLevelInt, END_CULL_CM)),
        ("min_lod", -1),
        ("scaling", unreal.GrassScaling.UNIFORM),
        ("random_rotation", True),
        ("align_to_surface", True),
        ("weight_attenuates_max_scale", True),
        ("max_scale_weight_attenuation", WEIGHT_ATTENUATION),
        ("use_landscape_lightmap", False),
        ("cast_dynamic_shadow", False),
        ("cast_contact_shadow", False),
        ("affect_distance_field_lighting", False),
        ("receives_decals", False),
    )


def set_up_grass_type(meshes):
    path = FOLDER + "/" + GRASS_TYPE_NAME
    created = not ASSETS.does_asset_exist(path)
    if not created:
        grass_type = Shared.load(path, fail)
    else:
        grass_type = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            GRASS_TYPE_NAME, FOLDER, unreal.LandscapeGrassType, unreal.LandscapeGrassTypeFactory())
        if grass_type is None:
            fail("Can't create " + path)
        log("made " + path)
    varieties = list(grass_type.get_editor_property("grass_varieties"))
    changed = created
    while len(varieties) < len(VARIETIES):
        varieties.append(unreal.GrassVariety())
        changed = True
    del varieties[len(VARIETIES):]
    for variety, spec in zip(varieties, VARIETIES):
        for name, value in variety_values(meshes[spec["mesh"]], spec["density"]):
            changed = set_property(variety, name, value, "%s.%s" % (spec["mesh"], name)) or changed
        scale = unreal.FloatInterval()
        scale.set_editor_property("min", SCALE_MIN)
        scale.set_editor_property("max", SCALE_MAX)
        changed = set_property(variety, "scale_x", scale, spec["mesh"] + ".scale_x") or changed
    changed = set_property(grass_type, "enable_density_scaling", True, GRASS_TYPE_NAME + ".enable_density_scaling") or changed
    if changed:
        grass_type.modify()
        grass_type.set_editor_property("grass_varieties", varieties)
        save(grass_type)
    else:
        log(GRASS_TYPE_NAME + " is up to date: nothing saved")
    return grass_type


def report(material, grass_type):
    dirty = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
    for name in ("blend_mode", "two_sided", "used_with_nanite", "used_with_instanced_static_meshes", "shading_model"):
        log("fact %s.%s = %s" % (MATERIAL_NAME, name, material.get_editor_property(name)))
    for prop in (unreal.MaterialProperty.MP_BASE_COLOR, unreal.MaterialProperty.MP_ROUGHNESS,
                 unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET, unreal.MaterialProperty.MP_NORMAL):
        node = LIB.get_material_property_input_node(material, prop)
        log("fact %s %s <- %s" % (MATERIAL_NAME, prop, node.get_class().get_name() if node else None))
    log("fact %s dirty after saving = %s" % (MATERIAL_NAME, material.get_outermost() in dirty))
    log("fact %s enable_density_scaling = %s" % (GRASS_TYPE_NAME, grass_type.get_editor_property("enable_density_scaling")))
    for variety in grass_type.get_editor_property("grass_varieties"):
        log("fact %s variety %s: density %s / quality %s, start cull %s / %s, end cull %s / %s, jitter %s, grid %s, "
            "scaling %s x %s, shadow %s contact %s DF %s decals %s, align %s rotation %s, attenuation %s %s" % (
                GRASS_TYPE_NAME, variety.get_editor_property("grass_mesh").get_name(),
                variety.get_editor_property("grass_density").export_text(), variety.get_editor_property("grass_density_quality").export_text(),
                variety.get_editor_property("start_cull_distance").export_text(), variety.get_editor_property("start_cull_distance_quality").export_text(),
                variety.get_editor_property("end_cull_distance").export_text(), variety.get_editor_property("end_cull_distance_quality").export_text(),
                variety.get_editor_property("placement_jitter"), variety.get_editor_property("use_grid"),
                variety.get_editor_property("scaling"), variety.get_editor_property("scale_x").export_text(),
                variety.get_editor_property("cast_dynamic_shadow"), variety.get_editor_property("cast_contact_shadow"),
                variety.get_editor_property("affect_distance_field_lighting"), variety.get_editor_property("receives_decals"),
                variety.get_editor_property("align_to_surface"), variety.get_editor_property("random_rotation"),
                variety.get_editor_property("weight_attenuates_max_scale"), variety.get_editor_property("max_scale_weight_attenuation")))


def main():
    unreal.load_module("StaticMeshEditor")
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if editor is None:
        fail("No StaticMeshEditorSubsystem")
    material = set_up_material()
    meshes = {spec["mesh"]: set_up_mesh(spec["mesh"], material, editor) for spec in VARIETIES}
    grass_type = set_up_grass_type(meshes)
    report(material, grass_type)
    log("done")


if __name__ == "__main__":
    main()
