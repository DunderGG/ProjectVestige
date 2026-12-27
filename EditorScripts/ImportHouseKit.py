# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import (or reimport) the farmhouse building kit (Art/README.md, "The farmhouse kit"), headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/ImportHouseKit.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

Not -nullrhi: without rendering no material compiles, so the check of M_PropTextured fails.

It uses ImportProp.py's functions. The slots, their texture sets and their tints come from SURFACES in
Art/Blender/house_kit_plan.py, and the pieces from its LAYOUT.

1. Imports Art/Export/House/T_House_<Set>_{BaseColor,ARM,Normal}.jpg into /Game/Vestige/Textures/House. A texture whose
   file hasn't changed since its last import isn't imported again, and is saved only if a setting had to be corrected.
2. Makes or updates one instance of M_PropTextured per slot, /Game/Vestige/Materials/MI_House_<Name>: its set's textures and
   its Tint, and for a painted slot PeelingPaint on and its WoodTint. The plan is the source of these values: one changed
   by hand is set back. M_PropTextured must have the PeelingPaint switch (ImportProp.py makes it).
3. Imports or reimports every piece, Art/Export/SM_House_<Piece>.fbx, as /Game/Vestige/Meshes/SM_House_<Piece>, with the
   settings ImportProp.py gives a textured prop: Nanite with its fallback at 100%, the FBX's normals, MikkTSpace tangents,
   the UCX_ shapes as collision, no LODs, no lightmap UVs, cast shadow on. Each slot gets the instance of its name.
4. Checks all of it and prints each mesh's facts (triangles, bounds, collision shapes, slots), to compare with what
   Art/Blender/make_house_kit.py printed.

It saves only after every check passed, and places nothing in a level (BuildHomeFarmBlockout.py does).
Every line it prints starts with "ImportHouseKit:", or with "ImportProp:" when one of that script's functions prints it.
"""

import hashlib
import json
import os
import sys

import unreal

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import ImportProp, Shared  # noqa: E402

sys.path.append(os.path.join(ImportProp.PROJECT_DIR, "Art", "Blender"))
from house_kit_plan import LAYOUT, SURFACES, tint  # noqa: E402

SOURCE_FOLDER = os.path.join(ImportProp.EXPORT_DIR, "House")
TEXTURES_FOLDER = ImportProp.TEXTURES_FOLDER + "/House"
MESH_PREFIX = "SM_House_"
IMPORT_DATA_TAG = "AssetImportData"  # the asset registry's record of the source file, as JSON


def log(message):
    Shared.log("ImportHouseKit", message)


def fail(message):
    Shared.fail("ImportHouseKit", message)


def imported_md5(path):
    """The MD5 of the file the asset was last imported from, or None."""
    record = unreal.EditorAssetLibrary.get_tag_values(path).get(IMPORT_DATA_TAG)
    sources = json.loads(str(record)) if record else []
    return sources[0].get("FileMD5") if sources else None


def file_md5(path):
    with open(path, "rb") as stream:
        return hashlib.md5(stream.read()).hexdigest()


def find_or_import_texture(texture_set, texture_map, changed):
    """The texture, unsaved. Adds it to changed when it needs saving."""
    name = "T_House_%s_%s" % (texture_set, texture_map.name)
    source = os.path.join(SOURCE_FOLDER, name + ".jpg")
    if not os.path.isfile(source):
        fail("Can't find " + source + "; run Art/Blender/prepare_house_textures.py first")
    path = TEXTURES_FOLDER + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path) and imported_md5(path) == file_md5(source):
        texture = Shared.load(path, fail)
        if not Shared.set_properties_if_different(texture, texture_map.settings):
            log(path + " is unchanged")
            return texture
        log("corrected the settings of " + path)
    else:
        texture = ImportProp.import_texture(source, TEXTURES_FOLDER, name, texture_map)
    changed.append(texture)
    return texture


def import_texture_sets(changed):
    """{texture set: {map name: texture}} for every set a slot uses."""
    return {texture_set: {texture_map.name: find_or_import_texture(texture_set, texture_map, changed)
                          for texture_map in ImportProp.TEXTURE_MAPS}
            for texture_set in sorted({surface.textures for surface in SURFACES.values()})}


def same_color(actual, expected):
    return all(abs(a - e) <= ImportProp.COLOR_TOLERANCE for a, e in zip((actual.r, actual.g, actual.b), expected))


def instance_differences(instance, surface, textures):
    """The parameters of the instance that aren't what the plan says, as (name, wanted value)."""
    library = unreal.MaterialEditingLibrary
    different = [(name, texture) for name, texture in textures.items()
                 if library.get_material_instance_texture_parameter_value(instance, name) != texture]
    colors = {ImportProp.TINT_PARAMETER: tint(surface.colour)}
    if surface.wood is not None:
        colors[ImportProp.WOOD_TINT_PARAMETER] = tint(surface.wood)
    different += [(name, color) for name, color in colors.items()
                  if not same_color(library.get_material_instance_vector_parameter_value(instance, name), color)]
    peeling = surface.wood is not None
    if library.get_material_instance_static_switch_parameter_value(
            instance, ImportProp.PEELING_PAINT_PARAMETER) != peeling:
        different.append((ImportProp.PEELING_PAINT_PARAMETER, peeling))
    return different


def set_parameter(instance, name, value):
    library = unreal.MaterialEditingLibrary
    if isinstance(value, bool):
        library.set_material_instance_static_switch_parameter_value(instance, name, value)
    elif isinstance(value, unreal.Texture):
        library.set_material_instance_texture_parameter_value(instance, name, value)
    else:
        library.set_material_instance_vector_parameter_value(instance, name, unreal.LinearColor(*value, 1.0))


def set_up_instance(slot_name, surface, textures, parent, changed):
    """MI_House_<Name> as the plan says, unsaved. Adds it to changed when it needs saving."""
    instance = ImportProp.find_or_make_textured_instance(slot_name, parent)
    different = instance_differences(instance, surface, textures)
    for name, value in different:
        set_parameter(instance, name, value)
    if different:
        unreal.MaterialEditingLibrary.update_material_instance(instance)
        log("%s: set %s" % (slot_name, ", ".join(name for name, _ in different)))
        changed.append(instance)
    if instance_differences(instance, surface, textures):
        fail(slot_name + " didn't take the plan's values")
    statistics = unreal.MaterialEditingLibrary.get_statistics(instance)
    if statistics.get_editor_property("num_pixel_shader_instructions") == 0:
        fail(slot_name + " doesn't compile; look for its errors in the log")
    return instance


def assign_slots(mesh, instances):
    slots = list(mesh.get_editor_property("static_materials"))
    for index, slot in enumerate(slots):
        slot_name = str(slot.get_editor_property("material_slot_name"))
        if slot_name not in instances:
            fail("%s's slot %s isn't in house_kit_plan.py's SURFACES" % (mesh.get_name(), slot_name))
        slot.set_editor_property("material_interface", instances[slot_name])
        slots[index] = slot
    mesh.set_editor_property("static_materials", slots)


def import_piece(name, instances, editor):
    """One kit piece, checked, unsaved."""
    fbx = ImportProp.fbx_path(name)
    hulls = ImportProp.count_collision_shapes(fbx, name)
    if hulls == 0:
        fail(fbx + " has no UCX_ shapes")
    mesh = ImportProp.import_mesh(name, fbx, has_collision=True, textured=True)
    assign_slots(mesh, instances)
    ImportProp.set_nanite(mesh, editor)
    ImportProp.set_shadows(mesh, editor, cast_shadow=True)
    ImportProp.check_and_report(mesh, editor, cast_shadow=True, expected_hulls=hulls)
    ImportProp.check_normals(mesh, editor)
    if editor.get_lod_count(mesh) != 1:
        fail(name + " has more than one LOD")
    return mesh


def main():
    unreal.load_module("StaticMeshEditor")  # the subsystem isn't loaded in a commandlet until its module is
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if editor is None:
        fail("No StaticMeshEditorSubsystem")
    changed = []  # what to save, textures before the instances that use them
    parent = ImportProp.find_or_make_textured_parent(changed)
    ImportProp.check_textured_parent(parent)
    texture_sets = import_texture_sets(changed)
    for textures in texture_sets.values():
        for texture_map in ImportProp.TEXTURE_MAPS:
            ImportProp.check_texture(textures[texture_map.name], texture_map)
    instances = {slot_name: set_up_instance(slot_name, surface, texture_sets[surface.textures], parent, changed)
                 for slot_name, surface in SURFACES.items()}
    meshes = [import_piece(MESH_PREFIX + piece, instances, editor) for piece in sorted({entry[0] for entry in LAYOUT})]
    # A failed check above leaves everything unsaved, and the headless editor exits without saving it.
    for asset in changed + meshes:
        Shared.save(asset, log, fail)
    log("done: %d textures and instances changed, %d meshes" % (len(changed), len(meshes)))


if __name__ == "__main__":
    main()
