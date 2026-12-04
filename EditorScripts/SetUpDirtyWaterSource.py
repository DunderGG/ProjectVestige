# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Build the placeable dirty-water blockout from engine cubes and the project's prop materials.

Run with VestigeEditor built and the editor closed. From the project folder in Command Prompt:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpDirtyWaterSource.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Creates or updates BP_DirtyWaterSource and MI_Prop_Contamination. Does not open or save a map.
"""

import os
import sys

import unreal

sys.dont_write_bytecode = True  # Leave the project tree free of __pycache__.
sys.path.append(os.path.join(unreal.Paths.project_dir(), "Art", "Blender"))
from vestige_art.palette import PALETTE, hex_to_linear  # noqa: E402


BLUEPRINT_FOLDER = "/Game/Vestige/Blueprints"
BLUEPRINT_NAME = "BP_DirtyWaterSource"
MATERIAL_FOLDER = "/Game/Vestige/Materials"
WATER_MATERIAL_NAME = "MI_Prop_Contamination"
WATER_COLOR = "D63A9C"  # Raspberry-magenta, the contamination cue in GameDesign.md §15.
CUBE_PATH = "/Engine/BasicShapes/Cube"

# Engine cubes are 100 cm per side, centred on their pivot. The actor pivot stays on the ground.
# The solid base keeps the pawn out. The rim and water are visual only and sit on that base.
BASIN = ((120, 84, 54), (0, 0, 27))
RIM = (
    ("RimNorth", (120, 7, 16), (0, -38.5, 62)),
    ("RimSouth", (120, 7, 16), (0, 38.5, 62)),
    ("RimEast", (7, 70, 16), (56.5, 0, 62)),
    ("RimWest", (7, 70, 16), (-56.5, 0, 62)),
)
SURFACE = ("WaterSurface", (106, 70, 7), (0, 0, 57.5))


def log(message):
    unreal.log(f"SetUpDirtyWaterSource: {message}")


def load(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        raise RuntimeError(f"Can't load {path}")
    return asset


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Can't save {asset.get_path_name()}")
    log(f"saved {asset.get_path_name()}")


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


def configure_cube(component, cube, material, size, center, blocking=False):
    transform = {
        "relative_location": unreal.Vector(*center),
        "relative_scale3d": unreal.Vector(*(axis / 100 for axis in size)),
        "relative_rotation": unreal.Rotator(),
    }
    changed = False
    for property_name, value in transform.items():
        if component.get_editor_property(property_name) != value:
            component.set_editor_property(property_name, value)
            changed = True
    if component.get_editor_property("static_mesh") != cube:
        component.set_editor_property("static_mesh", cube)
        changed = True
    if component.get_material(0) != material:
        component.set_material(0, material)
        changed = True
    collision = unreal.CollisionEnabled.QUERY_AND_PHYSICS if blocking else unreal.CollisionEnabled.NO_COLLISION
    if component.get_collision_enabled() != collision:
        component.set_collision_enabled(collision)
        changed = True
    # These are temporary engine cubes. Avoid a non-Nanite shadow pass for them.
    if component.get_editor_property("cast_shadow"):
        component.set_editor_property("cast_shadow", False)
        changed = True
    log(f"{component.get_name()}: size {size} cm, center {center} cm, {material.get_name()}, collision {collision.name}")
    return changed


def set_up_blueprint(water):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.FarmDirtyWaterSource)
    blueprint, changed = get_or_create(BLUEPRINT_FOLDER, BLUEPRINT_NAME, unreal.Blueprint, factory)
    if not isinstance(unreal.get_default_object(blueprint.generated_class()), unreal.FarmDirtyWaterSource):
        raise RuntimeError(f"{BLUEPRINT_NAME} is not derived from FarmDirtyWaterSource")

    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    root = None
    existing = {}
    for handle in subsystem.k2_gather_subobject_data_for_blueprint(blueprint):
        data = subsystem.k2_find_subobject_data_from_handle(handle)
        component = library.get_associated_object(data)
        if library.is_root_component(data):
            root = handle
        if isinstance(component, unreal.StaticMeshComponent):
            existing[component.get_name().removesuffix("_GEN_VARIABLE")] = component
    if root is None:
        raise RuntimeError(f"{BLUEPRINT_NAME} has no scene root")

    cube = load(CUBE_PATH)
    metal = load(f"{MATERIAL_FOLDER}/MI_Prop_DarkMetal")
    for name, size, center in (*RIM, SURFACE):
        component = existing.get(name)
        if component is None:
            params = unreal.AddNewSubobjectParams(parent_handle=root, new_class=unreal.StaticMeshComponent,
                                                  blueprint_context=blueprint)
            handle, reason = subsystem.add_new_subobject(params)
            if not library.is_handle_valid(handle) or not subsystem.rename_subobject(handle, name):
                raise RuntimeError(f"Can't add {name}: {reason}")
            component = library.get_associated_object(subsystem.k2_find_subobject_data_from_handle(handle))
            changed = True
        changed |= configure_cube(component, cube, water if name == "WaterSurface" else metal, size, center)

    if changed:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    defaults = unreal.get_default_object(blueprint.generated_class())
    basin = defaults.get_editor_property("source_mesh")
    changed |= configure_cube(basin, cube, metal, *BASIN, blocking=True)
    if changed:
        save(blueprint)
    log(f"place {BLUEPRINT_NAME} at ground level, with its native InteractionVolume")


if __name__ == "__main__":
    set_up_blueprint(set_up_water_material())
