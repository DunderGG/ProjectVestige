# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Build the placeable dirty-water spring from engine shapes and project prop materials.

Run with VestigeEditor built and the editor closed. From the project folder in Command Prompt:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpDirtyWaterSource.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Creates or updates the blockout BP_DirtyWaterSource and MI_Prop_Contamination.
Stops if the production spring is already installed. Does not open or save a map.
"""

import os
import sys

import unreal
from EditorScripts import Shared

sys.dont_write_bytecode = True  # Leave the project tree free of __pycache__.
sys.path.append(os.path.join(unreal.Paths.project_dir(), "Art", "Blender"))
from vestige_art.palette import PALETTE, hex_to_linear  # noqa: E402


BLUEPRINT_FOLDER = "/Game/Vestige/Blueprints"
BLUEPRINT_NAME = "BP_DirtyWaterSource"
PRODUCTION_MESH = "/Game/Vestige/Meshes/SM_DirtySpring.SM_DirtySpring"
MATERIAL_FOLDER = "/Game/Vestige/Materials"
WATER_MATERIAL_NAME = "MI_Prop_Contamination"
WATER_COLOR = "D63A9C"  # Raspberry-magenta, the contamination cue in GameDesign.md §15.
CUBE_PATH = "/Engine/BasicShapes/Cube"
CYLINDER_PATH = "/Engine/BasicShapes/Cylinder"

# Dimensions and centre in cm; rotation is (roll, pitch, yaw) in degrees.
# At yaw zero, +Y faces the field. The raised rocks cradle the feeder on the far (-Y) side.
BLOCKER_SIZE = (120, 84, 54)
BLOCKER_CENTER = (0, 0, 27)
OLD_RIM_COMPONENTS = {"RimNorth", "RimSouth", "RimEast", "RimWest"}
STONE_PARTS = (
    ("PoolBed", CYLINDER_PATH, (109, 68, 16), (1, 5, 4.5), (0, 0, 0)),
    ("FeederBackingStone", CUBE_PATH, (20, 11, 42), (-7, -36, 21), (4, -7, 2)),
    ("FeederStoneWest", CUBE_PATH, (36, 24, 27), (-31, -25, 12.5), (13, -13, -10)),
    ("FeederStoneEast", CUBE_PATH, (28, 23, 36), (15, -25, 17.5), (-13, 15, 12)),
    ("BankStoneWest", CUBE_PATH, (25, 35, 18), (-45, 1, 8), (12, -11, 8)),
    ("BankStoneEast", CUBE_PATH, (26, 34, 22), (43, 2, 10), (-13, 13, -13)),
    ("ScoopStoneWest", CUBE_PATH, (34, 22, 14), (-32, 24, 6.5), (-5, -9, -25)),
    ("ScoopStoneEast", CUBE_PATH, (24, 20, 14), (34, 26, 6), (10, 4, 20)),
    ("ShoreStoneWest", CUBE_PATH, (31, 12, 14), (-14, 34, 6), (-5, 8, -12)),
    ("ShoreStoneEast", CUBE_PATH, (19, 11, 12), (14, 36, 5.5), (8, -4, 11)),
)
WATER_PARTS = (
    ("WaterSurface", CYLINDER_PATH, (108, 67, 1.5), (1, 5, 13.25), (0, 0, 0)),
    ("FeederTrickle", CUBE_PATH, (8, 36, 1.8), (-7, -20.5, 26), (46, 0, 0)),
)
WATER_COMPONENTS = {part[0] for part in WATER_PARTS}


def log(message):
    Shared.log("SetUpDirtyWaterSource", message)


def load(path):
	return Shared.load(path)


def save(asset):
	Shared.save(asset, log)


def get_or_create(folder, name, asset_class, factory):
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = load(path)
        if not isinstance(asset, asset_class):
            raise RuntimeError(f"{path} is not a {asset_class.__name__}")
        return asset, False
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory)
    if asset is None:
        raise RuntimeError(f"Can't create {path}")
    return asset, True


def set_up_water_material():
    factory = unreal.MaterialInstanceConstantFactoryNew()
    material, created = get_or_create(MATERIAL_FOLDER, WATER_MATERIAL_NAME, unreal.MaterialInstanceConstant, factory)
    parent = load(f"{MATERIAL_FOLDER}/M_Prop")
    color = unreal.LinearColor(*hex_to_linear(WATER_COLOR), 1.0)
    _, roughness = PALETTE["Water"]
    editor = unreal.MaterialEditingLibrary
    if (created or material.get_editor_property("parent") != parent
            or not editor.get_material_instance_vector_parameter_value(material, "BaseColor").is_near_equal(color, 0.0001)
            or abs(editor.get_material_instance_scalar_parameter_value(material, "Roughness") - roughness) > 0.0001):
        material.modify()
        editor.set_material_instance_parent(material, parent)
        editor.set_material_instance_vector_parameter_value(material, "BaseColor", color)
        editor.set_material_instance_scalar_parameter_value(material, "Roughness", roughness)
        editor.update_material_instance(material)
        save(material)
    log(f"water surface uses {WATER_MATERIAL_NAME}, sRGB #{WATER_COLOR}, roughness {roughness}")
    return material


def configure_shape(component, mesh, material, size, center, rotation=(0, 0, 0), blocking=False):
    transform = {
        "relative_location": unreal.Vector(*center),
        "relative_scale3d": unreal.Vector(*(axis / 100 for axis in size)),
        "relative_rotation": unreal.Rotator(roll=rotation[0], pitch=rotation[1], yaw=rotation[2]),
        "visible": not blocking,
    }
    changed = False
    for property_name, value in transform.items():
        if component.get_editor_property(property_name) != value:
            component.set_editor_property(property_name, value)
            changed = True
    if component.get_editor_property("static_mesh") != mesh:
        component.set_editor_property("static_mesh", mesh)
        changed = True
    if component.get_material(0) != material:
        component.set_material(0, material)
        changed = True
    collision = unreal.CollisionEnabled.QUERY_AND_PHYSICS if blocking else unreal.CollisionEnabled.NO_COLLISION
    if component.get_collision_enabled() != collision:
        component.set_collision_enabled(collision)
        changed = True
    # These are temporary engine shapes. Avoid a separate non-Nanite shadow pass for them.
    if component.get_editor_property("cast_shadow"):
        component.set_editor_property("cast_shadow", False)
        changed = True
    log(f"{component.get_name()}: {mesh.get_name()}, size {size} cm, center {center} cm, rotation {rotation}, "
        f"{material.get_name()}, collision {collision.name}, visible {not blocking}")
    return changed


def set_up_blueprint():
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.FarmDirtyWaterSource)
    blueprint, changed = get_or_create(BLUEPRINT_FOLDER, BLUEPRINT_NAME, unreal.Blueprint, factory)
    defaults = unreal.get_default_object(blueprint.generated_class())
    if not isinstance(defaults, unreal.FarmDirtyWaterSource):
        raise RuntimeError(f"{BLUEPRINT_NAME} is not derived from FarmDirtyWaterSource")
    current_mesh = defaults.get_editor_property("source_mesh").get_editor_property("static_mesh")
    if current_mesh is not None and current_mesh.get_path_name() == PRODUCTION_MESH:
        raise RuntimeError(f"{BLUEPRINT_NAME} already uses the production spring. Use IntegrateDirtySpring.py.")
    water = set_up_water_material()

    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    root = None
    existing = {}
    old_rims = []
    for handle in subsystem.k2_gather_subobject_data_for_blueprint(blueprint):
        data = subsystem.k2_find_subobject_data_from_handle(handle)
        component = library.get_associated_object(data)
        if library.is_root_component(data):
            root = handle
        if isinstance(component, unreal.StaticMeshComponent):
            name = component.get_name().removesuffix("_GEN_VARIABLE")
            if name in OLD_RIM_COMPONENTS:
                old_rims.append(handle)
            else:
                existing[name] = component
    if root is None:
        raise RuntimeError(f"{BLUEPRINT_NAME} has no scene root")

    if old_rims:
        if subsystem.delete_subobjects(root, old_rims, blueprint) != len(old_rims):
            raise RuntimeError(f"Can't remove the old trough rim from {BLUEPRINT_NAME}")
        changed = True

    meshes = {path: load(path) for path in (CUBE_PATH, CYLINDER_PATH)}
    stone = load(f"{MATERIAL_FOLDER}/MI_Prop_Stone")
    for name, path, size, center, rotation in (*STONE_PARTS, *WATER_PARTS):
        component = existing.get(name)
        if component is None:
            params = unreal.AddNewSubobjectParams(parent_handle=root, new_class=unreal.StaticMeshComponent,
                                                  blueprint_context=blueprint)
            handle, reason = subsystem.add_new_subobject(params)
            if not library.is_handle_valid(handle) or not subsystem.rename_subobject(handle, name):
                raise RuntimeError(f"Can't add {name}: {reason}")
            component = library.get_associated_object(subsystem.k2_find_subobject_data_from_handle(handle))
            changed = True
        material = water if name in WATER_COMPONENTS else stone
        changed |= configure_shape(component, meshes[path], material, size, center, rotation)

    if changed:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    defaults = unreal.get_default_object(blueprint.generated_class())
    blocker = defaults.get_editor_property("source_mesh")
    changed |= configure_shape(blocker, meshes[CUBE_PATH], stone, BLOCKER_SIZE, BLOCKER_CENTER, blocking=True)
    if changed:
        save(blueprint)
    log(f"place {BLUEPRINT_NAME} at ground level, with its native InteractionVolume")


if __name__ == "__main__":
    set_up_blueprint()
