# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Replace the spring placeholders in their Blueprint after importing the production mesh.

Back up BP_DirtyWaterSource.uasset first. With VestigeEditor built and closed, run from
the project folder in Command Prompt:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/IntegrateDirtySpring.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Only saves BP_DirtyWaterSource. The existing map instance inherits the new defaults.
"""

import unreal


BLUEPRINT_PATH = "/Game/Vestige/Blueprints/BP_DirtyWaterSource"
SPRING_MESH_PATH = "/Game/Vestige/Meshes/SM_DirtySpring"
PLACEHOLDER_PATH = "/Engine/BasicShapes/Cube.Cube"
PLACEHOLDER_NODES = {
    "PoolBed", "FeederBackingStone", "FeederStoneWest", "FeederStoneEast",
    "BankStoneWest", "BankStoneEast", "ScoopStoneWest", "ScoopStoneEast",
    "ShoreStoneWest", "ShoreStoneEast", "WaterSurface", "FeederTrickle",
}

# Keep corners inside the low collision hull expanded by the live 35 cm capsule.
# At the centre, Y 115 leaves a 63 cm gap at contact with the Y 143 bank.
INTERACTION_EXTENT = unreal.Vector(165, 115, 65)
INTERACTION_LOCATION = unreal.Vector(0, 0, 65)


def load_asset(path, asset_type):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(asset, asset_type):
        raise RuntimeError(f"Expected {asset_type.__name__} at {path}, got {asset}")
    return asset


def get_defaults(blueprint):
    defaults = unreal.get_default_object(blueprint.generated_class())
    if not isinstance(defaults, unreal.FarmDirtyWaterSource):
        raise RuntimeError(f"Unexpected parent for {BLUEPRINT_PATH}")
    source = defaults.get_editor_property("source_mesh")
    volume = defaults.get_editor_property("interaction_volume")
    if not isinstance(source, unreal.StaticMeshComponent) or not isinstance(volume, unreal.BoxComponent):
        raise RuntimeError("The spring's native mesh and interaction components must exist")
    if str(volume.get_collision_profile_name()) != "VestigeInteractable":
        raise RuntimeError(f"Unexpected interaction profile {volume.get_collision_profile_name()}")
    if volume.get_collision_enabled() != unreal.CollisionEnabled.QUERY_ONLY:
        raise RuntimeError("The live interaction volume must remain query only")
    if volume.get_editor_property("relative_location") != INTERACTION_LOCATION:
        raise RuntimeError("The live interaction anchor has diverged from the design")
    if str(source.get_collision_profile_name()) != "BlockAllDynamic":
        raise RuntimeError(f"Unexpected blocker profile {source.get_collision_profile_name()}")
    if source.get_collision_enabled() != unreal.CollisionEnabled.QUERY_AND_PHYSICS:
        raise RuntimeError("The spring must block queries and physics")
    response = source.get_collision_response_to_channel(unreal.CollisionChannel.ECC_PAWN)
    if response != unreal.CollisionResponseType.ECR_BLOCK:
        raise RuntimeError("Existing SourceMesh does not block the pawn")
    return source, volume


def placeholder_handles(blueprint, source):
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    root = None
    nodes = {}
    for handle in subsystem.k2_gather_subobject_data_for_blueprint(blueprint):
        data = subsystem.k2_find_subobject_data_from_handle(handle)
        if library.is_root_component(data):
            root = handle
        component = library.get_associated_object(data)
        if isinstance(component, unreal.StaticMeshComponent):
            name = component.get_name().removesuffix("_GEN_VARIABLE")
            if name == source.get_name() and library.is_inherited_component(data):
                continue
            nodes[name] = handle
    if root is None:
        raise RuntimeError("Cannot find the spring Blueprint root")
    return subsystem, root, nodes


def configure_source(source, mesh):
    source.modify()
    source.set_editor_property("relative_location", unreal.Vector())
    source.set_editor_property("relative_rotation", unreal.Rotator())
    source.set_editor_property("relative_scale3d", unreal.Vector(1, 1, 1))
    source.set_editor_property("static_mesh", mesh)
    source.set_material(0, None)
    source.set_editor_property("visible", True)
    source.set_editor_property("cast_shadow", True)


def is_integrated(source, volume, mesh):
    return (
        source.get_editor_property("static_mesh") == mesh
        and source.get_editor_property("relative_location") == unreal.Vector()
        and source.get_editor_property("relative_rotation") == unreal.Rotator()
        and source.get_editor_property("relative_scale3d") == unreal.Vector(1, 1, 1)
        and all(source.get_material(slot) == mesh.get_material(slot) for slot in range(mesh.get_num_sections(0)))
        and source.get_editor_property("visible")
        and source.get_editor_property("cast_shadow")
        and volume.get_unscaled_box_extent() == INTERACTION_EXTENT
    )


def integrate():
    blueprint = load_asset(BLUEPRINT_PATH, unreal.Blueprint)
    mesh = load_asset(SPRING_MESH_PATH, unreal.StaticMesh)
    body = mesh.get_editor_property("body_setup")
    if body is None or len(body.get_editor_property("agg_geom").get_editor_property("convex_elems")) != 2:
        raise RuntimeError("Expected the two authored spring collision hulls")
    if mesh.get_num_sections(0) != 3:
        raise RuntimeError("Expected three rendered spring sections at LOD 0")

    source, volume = get_defaults(blueprint)
    subsystem, root, nodes = placeholder_handles(blueprint, source)
    current_mesh = source.get_editor_property("static_mesh")
    if not nodes and is_integrated(source, volume, mesh):
        unreal.log("ART-005 integration already applied")
        return
    if nodes.keys() != PLACEHOLDER_NODES or current_mesh is None or current_mesh.get_path_name() != PLACEHOLDER_PATH:
        raise RuntimeError(f"Unexpected spring component set: {sorted(nodes)}, native mesh {current_mesh}")

    blueprint.modify()
    if subsystem.delete_subobjects(root, list(nodes.values()), blueprint) != len(nodes):
        raise RuntimeError("Failed to remove exactly the temporary spring shapes")
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)

    source, volume = get_defaults(blueprint)
    configure_source(source, mesh)
    volume.modify()
    volume.set_box_extent(INTERACTION_EXTENT, False)
    source, volume = get_defaults(blueprint)
    if not is_integrated(source, volume, mesh):
        raise RuntimeError("The Blueprint defaults did not accept the requested spring setup")
    if not unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False):
        raise RuntimeError(f"Cannot save {BLUEPRINT_PATH}")
    unreal.log(f"ART-005 integrated {mesh.get_path_name()} using {source.get_collision_profile_name()} "
               f"and interaction extent {volume.get_unscaled_box_extent()}")


if __name__ == "__main__":
    integrate()
