# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the mutated ripe meshes of the three spring crops (Docs/Systems/27-Contamination.md, "The mutated ripe
look"), headless, with the editor closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpMutatedCrops.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Its output goes to Saved/Logs/Vestige.log (lines start with "SetUpMutatedCrops:").

1. Imports Art/Export/SM_Crop_<Crop>_Mutated.fbx into /Game/Vestige/Meshes like the other crop meshes: Nanite, no
   simple collision (the player walks through crops), no LODs, no lightmap UVs, every slot the MI_Crop_<Crop><Part>
   instance of its name (/Game/Vestige/Materials), cast shadow on. A mesh that exists is left alone; set the
   environment variable VESTIGE_REIMPORT_MUTATED=1 to reimport the three after Art/Blender/make_mutated_crops.py
   changed them (the reimport keeps the path, so the data assets and the field keep pointing at them).
2. Sets MutatedRipeMesh on DA_Crop_Turnip, DA_Crop_Potato and DA_Crop_Cabbage. An asset that already holds the mesh is
   not written.
3. Prints the facts of what Unreal made: triangles, bounds, Nanite, simple collision shapes, sockets, slots with their
   materials, cast shadow per section, and each data asset's value. It saves only after the checks pass.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
EXPORT_DIR = os.path.join(PROJECT_DIR, "Art", "Export")
MESHES_FOLDER = "/Game/Vestige/Meshes"
MATERIALS_FOLDER = "/Game/Vestige/Materials"
CROPS_FOLDER = "/Game/Vestige/Crops"
CROPS = ["Turnip", "Potato", "Cabbage"]
REIMPORT_VARIABLE = "VESTIGE_REIMPORT_MUTATED"
MAX_SPREAD_CM = 60.0  # CONTRIBUTING.md, Adding a crop: no look wider than 60 cm


def log(message):
    Shared.log("SetUpMutatedCrops", message)


def fail(message):
    Shared.fail("SetUpMutatedCrops", message)


def mesh_name(crop):
    return "SM_Crop_%s_Mutated" % crop


def mesh_path(crop):
    return MESHES_FOLDER + "/" + mesh_name(crop)


def make_pipeline():
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_property("use_source_name_for_asset", True)
    pipeline.get_editor_property("common_meshes_properties").set_editor_property("import_lods", False)
    meshes = pipeline.get_editor_property("mesh_pipeline")
    meshes.set_editor_property("import_static_meshes", True)
    meshes.set_editor_property("import_skeletal_meshes", False)
    meshes.set_editor_property("import_geometry_caches", False)
    meshes.set_editor_property("build_nanite", True)
    meshes.set_editor_property("generate_lightmap_u_vs", False)
    meshes.set_editor_property("collision", False)  # crops are walked through: no generated hull
    meshes.set_editor_property("import_collision_according_to_mesh_name", False)
    meshes.set_editor_property("force_collision_primitive_generation", False)
    materials = pipeline.get_editor_property("material_pipeline")
    materials.set_editor_property("import_materials", True)
    materials.set_editor_property("reuse_existing_materials", True)
    materials.set_editor_property("search_location", unreal.InterchangeMaterialSearchLocation.UNDER_PARENT)
    materials.set_editor_property("create_new_materials", False)
    return pipeline


def import_parameters(pipeline, reimport_asset):
    parameters = unreal.ImportAssetParameters()
    parameters.set_editor_property("is_automated", True)
    parameters.set_editor_property("replace_existing", True)
    parameters.set_editor_property("override_pipelines", [unreal.SoftObjectPath(pipeline.get_path_name())])
    if reimport_asset is not None:
        parameters.set_editor_property("reimport_asset", reimport_asset)
    return parameters


def import_mesh(crop, reimport):
    """Returns (mesh, changed): the mesh and whether this run imported or reimported it."""
    path = mesh_path(crop)
    exists = unreal.EditorAssetLibrary.does_asset_exist(path)
    if exists and not reimport:
        log(path + " exists; set " + REIMPORT_VARIABLE + "=1 to reimport it")
        return Shared.load(path, fail), False
    fbx = os.path.join(EXPORT_DIR, mesh_name(crop) + ".fbx")
    if not os.path.isfile(fbx):
        fail("Can't find " + fbx + "; run Art/Blender/make_mutated_crops.py first")
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    pipeline = make_pipeline()  # kept referenced until the import is done
    existing = Shared.load(path, fail) if exists else None
    if existing is not None:
        result = manager.reimport_asset(existing, import_parameters(pipeline, existing))
    else:
        result = manager.import_asset(MESHES_FOLDER, unreal.InterchangeManager.create_source_data(fbx),
                                      import_parameters(pipeline, None))
    if not (result[0] if isinstance(result, tuple) else result):
        fail("Interchange couldn't import " + fbx)
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if mesh is None or not isinstance(mesh, unreal.StaticMesh):
        fail("Importing " + fbx + " didn't give a StaticMesh at " + path)
    log(("reimported " if exists else "imported ") + fbx + " as " + path)
    return mesh, True


def assign_materials(mesh):
    """Each slot gets the existing instance of its name. Returns whether a slot changed."""
    slots = list(mesh.get_editor_property("static_materials"))
    changed = False
    for index, slot in enumerate(slots):
        slot_name = str(slot.get_editor_property("material_slot_name"))
        instance = unreal.EditorAssetLibrary.load_asset(MATERIALS_FOLDER + "/" + slot_name)
        if instance is None:
            fail("The slot %s of %s has no instance /Game/Vestige/Materials/%s" % (slot_name, mesh.get_name(), slot_name))
        if slot.get_editor_property("material_interface") != instance:
            slot.set_editor_property("material_interface", instance)
            slots[index] = slot
            changed = True
    if changed:
        mesh.modify()
        mesh.set_editor_property("static_materials", slots)
        log("set the slots of %s by slot name" % mesh.get_name())
    return changed


def set_nanite_and_shadows(mesh, editor):
    changed = False
    settings = editor.get_nanite_settings(mesh)
    if not settings.get_editor_property("enabled"):
        settings.set_editor_property("enabled", True)
        editor.set_nanite_settings(mesh, settings, apply_changes=True)
        changed = True
    for section in range(mesh.get_num_sections(0)):
        if not editor.is_section_cast_shadow_enabled(mesh, 0, section):
            editor.enable_section_cast_shadow(mesh, True, 0, section)
            changed = True
    return changed


def check_and_report(mesh, editor):
    body = mesh.get_editor_property("body_setup")
    shapes = body.get_editor_property("agg_geom")
    shape_count = sum(len(shapes.get_editor_property(name)) for name in
                      ("convex_elems", "box_elems", "sphere_elems", "sphyl_elems"))
    nanite = editor.get_nanite_settings(mesh)
    bounds = mesh.get_bounding_box()
    size = bounds.max - bounds.min
    shadows = [editor.is_section_cast_shadow_enabled(mesh, 0, s) for s in range(mesh.get_num_sections(0))]
    name = mesh.get_name()
    log("fact %s triangles %d, vertices %d, LODs %d" % (name, mesh.get_num_triangles(0), mesh.get_num_vertices(0),
                                                      editor.get_lod_count(mesh)))
    log("fact %s bounds (cm) min (%.1f, %.1f, %.1f) max (%.1f, %.1f, %.1f), size %.1f x %.1f x %.1f" % (
        name, bounds.min.x, bounds.min.y, bounds.min.z, bounds.max.x, bounds.max.y, bounds.max.z, size.x, size.y, size.z))
    log("fact %s Nanite %s, simple collision shapes %d, sockets %d, cast shadow per section %s" % (
        name, "on" if nanite.get_editor_property("enabled") else "off", shape_count,
        len(mesh.get_sockets_by_tag("")), shadows))
    for slot in mesh.get_editor_property("static_materials"):
        material = slot.get_editor_property("material_interface")
        log("fact %s slot %s -> %s" % (name, slot.get_editor_property("material_slot_name"),
                                       material.get_path_name() if material else "none"))
    if not nanite.get_editor_property("enabled"):
        fail(name + ": Nanite is off")
    if shape_count != 0:
        fail(name + ": a crop is walked through, so it has no simple collision; found %d shape(s)" % shape_count)
    if not all(shadows):
        fail(name + ": a section doesn't cast a shadow")
    if max(size.x, size.y) > MAX_SPREAD_CM:
        fail("%s is %.1f cm wide, over %.0f" % (name, max(size.x, size.y), MAX_SPREAD_CM))
    if any(slot.get_editor_property("material_interface") is None for slot in mesh.get_editor_property("static_materials")):
        fail(name + ": a slot has no material")


def set_crop_mesh(crop, mesh):
    """Puts the mesh in the crop's MutatedRipeMesh. Returns (data asset, whether it changed)."""
    data = Shared.load("%s/DA_Crop_%s" % (CROPS_FOLDER, crop), fail)
    ripe = data.get_editor_property("ripe_mesh")
    current = data.get_editor_property("mutated_ripe_mesh")
    if current is not None and current == mesh:
        return data, False
    if ripe is not None and ripe == mesh:
        fail("The mutated mesh must differ from the ripe mesh")
    data.modify()
    data.set_editor_property("mutated_ripe_mesh", mesh)
    return data, True


def main():
    unreal.load_module("StaticMeshEditor")  # the subsystem isn't loaded in a commandlet until its module is
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if editor is None:
        fail("No StaticMeshEditorSubsystem")
    reimport = os.environ.get(REIMPORT_VARIABLE) == "1"
    results = []
    for crop in CROPS:
        mesh, imported = import_mesh(crop, reimport)
        changed = imported
        changed |= assign_materials(mesh)
        changed |= set_nanite_and_shadows(mesh, editor)
        check_and_report(mesh, editor)  # before any save: a failed check leaves everything unsaved
        data, data_changed = set_crop_mesh(crop, mesh)
        results.append((mesh, changed, data, data_changed))
    for mesh, changed, data, data_changed in results:
        if changed:
            Shared.save(mesh, log, fail)
        if data_changed:
            Shared.save(data, log, fail)
        stored = data.get_editor_property("mutated_ripe_mesh")
        log("fact %s MutatedRipeMesh = %s (ripe mesh %s), %s" % (
            data.get_name(), stored.get_path_name(), data.get_editor_property("ripe_mesh").get_name(),
            "changed" if data_changed else "unchanged"))
    log("done")


if __name__ == "__main__":
    main()
