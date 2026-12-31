# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Make the farmer the player character (Docs/Systems/13-Animation.md, "The farmer's body and hair"), in an off-screen
editor, with every other Unreal closed. ImportFarmer.py has run first.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor.exe on PATH:

    UnrealEditor.exe "%CD:\=/%/Vestige.uproject" -RenderOffScreen -unattended -nosplash -nosound -NoVerifyGC -nop4 ^
        -EnablePlugins=PythonScriptPlugin ^
        -ExecCmds="py %CD:\=/%/EditorScripts/SetUpFarmer.py" -abslog="%CD:\=/%/Saved/Logs/SetUpFarmer.log"

The script closes the editor when it is done, also after an error, so read the log: its last line is "SetUpFarmer: done"
only when everything worked.

1. ABP_Farmer, a child of the template's ABP_Unarmed with one animation replaced: AS_Farmer_Idle for MM_Idle.
2. BP_PlayerCharacter: the body SK_Farmer with ABP_Farmer at scale 0.96 and no material of its own on a slot, and a Groom
   component, Hair, under the body, with Groom_Farmer_Hair, its binding and PA_Mannequin for the ponytail to stop at.

Both are changed in place, never deleted or made again: BP_PlayerCharacter would lose its values and every reference to it.
It doesn't touch the held tool or any other value. A rerun changes and saves only what differs, but always checks the hair's
binding. Whether ABP_Farmer replaces the idle can only be read from the saved file, so it is saved and checked before
BP_PlayerCharacter is opened. BP_PlayerCharacter is saved only after every check passed.
Every line it prints starts with "SetUpFarmer:".
"""

import os
import sys

import unreal

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import ImportFarmer, Shared  # noqa: E402

PLAYER = "/Game/Vestige/Blueprints/BP_PlayerCharacter"
PARENT_ANIMATIONS = "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"
PARENT_IDLE = "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"
BODY_COMPONENT = "CharacterMesh0"  # the name ACharacter gives its mesh
HAIR_COMPONENT = "Hair"
SCALE = 0.96  # she was built on the mannequin's bones; this makes her 1.74 m tall
SCALE_TOLERANCE = 0.0001
# How much of her running and turning reaches the ponytail. It swings in the space of the bone.
HAIR_SIMULATION = {"local_simulation": True, "linear_velocity_scale": 0.3, "angular_velocity_scale": 0.3, "local_bone": "head"}


def log(message):
    Shared.log("SetUpFarmer", message)


def fail(message):
    Shared.fail("SetUpFarmer", message)


def load_farmer(name):
    return Shared.load(ImportFarmer.asset_path(name), fail)


# The animation Blueprint


def replaces_the_idle():
    """Whether the saved ABP_Farmer replaces the idle. Python can't read what a child animation Blueprint replaces, but this
    one has no graph of its own, so it refers to her idle only because of that."""
    options = unreal.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True,
                                                    include_searchable_names=False, include_soft_management_references=False,
                                                    include_hard_management_references=False)
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    path = ImportFarmer.asset_path(ImportFarmer.ANIMATION_BLUEPRINT_NAME)
    used = registry.get_dependencies(path, options) or []  # None for an asset that isn't saved yet
    return ImportFarmer.asset_path(ImportFarmer.IDLE_NAME) in [str(name) for name in used]


def make_animation_blueprint(mesh):
    factory = unreal.AnimBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.EditorAssetLibrary.load_blueprint_class(PARENT_ANIMATIONS))
    factory.set_editor_property("target_skeleton", Shared.load(ImportFarmer.SKELETON, fail))
    factory.set_editor_property("preview_skeletal_mesh", mesh)
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        ImportFarmer.ANIMATION_BLUEPRINT_NAME, ImportFarmer.FOLDER, unreal.AnimBlueprint, factory)
    if blueprint is None:
        fail("Can't create " + ImportFarmer.ANIMATION_BLUEPRINT_NAME)
    log("made " + ImportFarmer.ANIMATION_BLUEPRINT_NAME)
    return blueprint


def find_or_make_animation_blueprint(mesh, changed):
    """ABP_Farmer, saved and proven to replace the idle."""
    is_new = not unreal.EditorAssetLibrary.does_asset_exist(ImportFarmer.asset_path(ImportFarmer.ANIMATION_BLUEPRINT_NAME))
    blueprint = make_animation_blueprint(mesh) if is_new else load_farmer(ImportFarmer.ANIMATION_BLUEPRINT_NAME)
    parent = unreal.EditorAssetLibrary.load_blueprint_class(PARENT_ANIMATIONS)
    if not unreal.MathLibrary.class_is_child_of(blueprint.generated_class(), parent):
        fail("%s isn't a child of %s" % (blueprint.get_name(), PARENT_ANIMATIONS))
    if is_new or not replaces_the_idle():
        unreal.AnimationLibrary.add_node_asset_override(blueprint, Shared.load(PARENT_IDLE, fail),
                                                        load_farmer(ImportFarmer.IDLE_NAME), True)
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        Shared.save(blueprint, log, fail)
        changed.append(blueprint)
        unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([ImportFarmer.FOLDER], True)
        if not replaces_the_idle():
            fail("%s doesn't replace %s; %s was not changed" % (blueprint.get_name(), PARENT_IDLE, PLAYER))
    return blueprint


# The player's Blueprint


def find_parts(blueprint):
    """The body's handle, the body, and every groom component."""
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    body_handle = None
    body = None
    grooms = []
    for handle in subsystem.k2_gather_subobject_data_for_blueprint(blueprint):
        part = library.get_associated_object(subsystem.k2_find_subobject_data_from_handle(handle))
        if isinstance(part, unreal.SkeletalMeshComponent) and part.get_name() == BODY_COMPONENT:
            body_handle, body = handle, part
        elif isinstance(part, unreal.GroomComponent) and part not in grooms:
            grooms.append(part)
    if body is None:
        fail("%s has no %s" % (blueprint.get_name(), BODY_COMPONENT))
    if len(grooms) > 1:
        fail("%s has %d groom components: she would wear them all" % (blueprint.get_name(), len(grooms)))
    return body_handle, body, grooms[0] if grooms else None


def add_hair(blueprint, body_handle):
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    handle, reason = subsystem.add_new_subobject(unreal.AddNewSubobjectParams(
        parent_handle=body_handle, new_class=unreal.GroomComponent, blueprint_context=blueprint))
    if not library.is_handle_valid(handle):
        fail("Can't add the hair: " + str(reason))
    subsystem.rename_subobject(handle, HAIR_COMPONENT)
    log("added %s to %s" % (HAIR_COMPONENT, blueprint.get_name()))
    return library.get_associated_object(subsystem.k2_find_subobject_data_from_handle(handle))


def set_body(body, mesh, animations):
    """Returns whether anything changed."""
    is_changed = Shared.set_property_if_different(body, "skeletal_mesh_asset", mesh)
    is_changed |= Shared.set_property_if_different(body, "anim_class", animations)
    if len(body.get_editor_property("override_materials")) > 0:  # the mannequin's own materials must not land on her
        body.set_editor_property("override_materials", [])
        is_changed = True
    scale = body.get_editor_property("relative_scale3d")
    if any(abs(value - SCALE) > SCALE_TOLERANCE for value in (scale.x, scale.y, scale.z)):
        body.set_editor_property("relative_scale3d", unreal.Vector(SCALE, SCALE, SCALE))
        is_changed = True
    return is_changed


def simulation_differences(hair):
    setup = hair.get_editor_property("simulation_settings").get_editor_property("simulation_setup")
    different = {}
    for name, value in HAIR_SIMULATION.items():
        found = setup.get_editor_property(name)
        is_same = abs(found - value) <= SCALE_TOLERANCE if isinstance(value, float) else found == value
        if not is_same:
            different[name] = value
    return different


def set_hair(hair, groom, binding):
    """Returns whether anything changed."""
    is_changed = Shared.set_property_if_different(hair, "groom_asset", groom)
    is_changed |= Shared.set_property_if_different(hair, "binding_asset", binding)
    is_changed |= Shared.set_property_if_different(hair, "physics_asset", Shared.load(ImportFarmer.BODIES, fail))
    different = simulation_differences(hair)
    if different:
        settings = hair.get_editor_property("simulation_settings").copy()
        ImportFarmer.change_struct(settings, "simulation_setup", different)
        hair.set_editor_property("simulation_settings", settings)
        is_changed = True
    return is_changed


def check_player(blueprint, mesh, animations, groom, binding):
    """Reads the compiled Blueprint again: compiling makes its components anew."""
    _, body, hair = find_parts(blueprint)
    if hair is None or not hair.get_name().startswith(HAIR_COMPONENT):
        fail("%s has no %s after compiling" % (blueprint.get_name(), HAIR_COMPONENT))
    # Setting what is there already changes nothing, so a change here means the Blueprint lost a value.
    if set_body(body, mesh, animations) or set_hair(hair, groom, binding):
        fail("%s didn't keep her body or hair" % blueprint.get_name())
    kept = unreal.get_default_object(blueprint.generated_class()).get_editor_property("mesh")
    if kept.get_editor_property("skeletal_mesh_asset") != mesh or kept.get_editor_property("anim_class") != animations:
        fail("%s's class has another body" % blueprint.get_name())
    log("fact: %s wears %s, %s, scale %.2f, hair %s bound by %s" % (
        blueprint.get_name(), mesh.get_name(), animations.get_name(), kept.get_editor_property("relative_scale3d").x,
        groom.get_name(), binding.get_name()))


def set_up_player(mesh, animations, groom, binding, changed):
    blueprint = Shared.load(PLAYER, fail)
    body_handle, body, hair = find_parts(blueprint)
    is_changed = hair is None
    if hair is None:
        hair = add_hair(blueprint, body_handle)
    is_changed |= set_body(body, mesh, animations)
    is_changed |= set_hair(hair, groom, binding)
    if is_changed:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    check_player(blueprint, mesh, animations, groom, binding)
    if is_changed:
        Shared.save(blueprint, log, fail)
        changed.append(blueprint)


def main():
    changed = []
    mesh = load_farmer(ImportFarmer.MESH_NAME)
    groom = load_farmer(ImportFarmer.GROOM_NAME)
    binding = load_farmer(ImportFarmer.BINDING_NAME)
    ImportFarmer.finish_builds()
    ImportFarmer.check_binding(binding, groom, mesh)
    animations = find_or_make_animation_blueprint(mesh, changed)
    set_up_player(mesh, animations.generated_class(), groom, binding, changed)
    log("%d assets changed" % len(changed))
    log("done")


if __name__ == "__main__":
    Shared.run_and_quit(main, "SetUpFarmer")
