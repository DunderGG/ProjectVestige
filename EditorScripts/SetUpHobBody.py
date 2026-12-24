# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up Hob's body and place Hob (Docs/Systems/10-Robots.md), headless, with the editor closed and VestigeEditor built.
Import SM_Hob with ImportProp.py first.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpHobBody.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

(With -nullrhi no material compiles, so the check of M_HobEyes fails and nothing is saved.)

1. M_HobEyes (/Game/Vestige/Materials): an emissive cyan that blinks, driven by the material's time (no tick), so Hob is found
   after dark (parameters EyeColor, EyeStrength and BlinkPeriod, set on every run). Used with Nanite, which SM_Hob is: without
   that flag a packaged build draws the eyes in the engine's default material, and the editor hides it.
   The cyan is @DunderGG's choice (2026-11-25), visibly greener than water's azure 58AEFF.
2. BP_Hob (/Game/Vestige/Characters, parent AVestigeNpcCharacter): CharacterId VestigeCharacter:Base.Hob, and one component,
   Body, with SM_Hob, no collision (the capsule is what the player bumps into) and M_HobEyes on the slot MI_Prop_HobEyes,
   set on every run.
3. L_Farm: places one BP_Hob if the map has none, and saves the map. The spot, beside the farmhouse door and facing the Player
   Start, is BuildHomeFarmBlockout.py's: that script owns it, and moves a Hob who is already there.

It changes those assets, and the map only when it places Hob, and nothing else. Every line it prints starts with "SetUpHobBody:".
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import BuildHomeFarmBlockout, Shared  # noqa: E402

MATERIAL_FOLDER = "/Game/Vestige/Materials"
CHARACTER_FOLDER = "/Game/Vestige/Characters"
BLUEPRINT_NAME = "BP_Hob"
MAP_PATH = "/Game/Maps/L_Farm"

# A cyan with more green than water's azure (58AEFF): about 00E6C8, as emissive light.
EYE_COLOR = unreal.LinearColor(0.0, 0.8, 0.6, 1.0)
# Low enough that the cyan shows: the centre of a brighter eye reads white, and whiter still at night.
EYE_STRENGTH = 2.5
BLINK_PERIOD_SECONDS = 4.0
EYE_PARAMETERS = {"EyeColor": EYE_COLOR, "EyeStrength": EYE_STRENGTH, "BlinkPeriod": BLINK_PERIOD_SECONDS}
BLINK_FRACTION = 0.04

EYE_MATERIAL = MATERIAL_FOLDER + "/M_HobEyes"
BODY = "Body"
BODY_MESH = "/Game/Vestige/Meshes/SM_Hob"
# Relative to the capsule's centre; the mesh's pivot is between the soles. The capsule's half height is 75 cm, but a standing
# character floats 1.9 to 2.4 cm over the floor (the engine's floor gap), so its centre is about 77 cm above the ground.
BODY_LOCATION = unreal.Vector(0.0, 0.0, -77.0)
# The mesh's stand-in slot for the eyes (Art/README.md, "Importing into Unreal").
EYE_SLOT = "MI_Prop_HobEyes"


def log(message):
    Shared.log("SetUpHobBody", message)


def fail(message):
    Shared.fail("SetUpHobBody", message)


def load(path):
    return Shared.load(path, fail)


def save(asset):
    Shared.save(asset, log, fail)


def set_up_eyes():
    path = EYE_MATERIAL
    lib = unreal.MaterialEditingLibrary
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = load(path)
        log(path + " exists")
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_HobEyes", MATERIAL_FOLDER, unreal.Material,
                                                                           unreal.MaterialFactoryNew())
        build_eyes(material)
        log("made " + path)

    # The look is three parameters, set on every run, so the model's eyes can reuse the material and a rerun tunes it.
    expressions = lib.get_material_expressions(material)
    for expression in expressions:
        if not isinstance(expression, (unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter)):
            continue
        name = str(expression.get_editor_property("parameter_name"))
        if name in EYE_PARAMETERS:
            expression.set_editor_property("default_value", EYE_PARAMETERS[name])
            log("set " + name + " = " + str(expression.get_editor_property("default_value")))
    lib.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_NANITE, True)
    Shared.check_material_compiles(material, fail)
    save(material)


def build_eyes(material):
    lib = unreal.MaterialEditingLibrary

    def node(expression_class, x, y):
        return lib.create_material_expression(material, expression_class, x, y)

    def parameter(expression_class, name, x, y):
        expression = node(expression_class, x, y)
        expression.set_editor_property("parameter_name", name)
        return expression

    # blink = 1 - floor(frac(time / period) + fraction): 0 for the last fraction of each period, 1 the rest.
    time = node(unreal.MaterialExpressionTime, -1600, 0)
    period = parameter(unreal.MaterialExpressionScalarParameter, "BlinkPeriod", -1600, 120)
    divide = node(unreal.MaterialExpressionDivide, -1300, 0)
    frac = node(unreal.MaterialExpressionFrac, -1100, 0)
    add = node(unreal.MaterialExpressionAdd, -900, 0)
    add.set_editor_property("const_b", BLINK_FRACTION)
    floor = node(unreal.MaterialExpressionFloor, -700, 0)
    blink = node(unreal.MaterialExpressionOneMinus, -500, 0)
    color = parameter(unreal.MaterialExpressionVectorParameter, "EyeColor", -700, 200)
    glow = node(unreal.MaterialExpressionMultiply, -300, 100)
    strength = parameter(unreal.MaterialExpressionScalarParameter, "EyeStrength", -300, 260)
    lit = node(unreal.MaterialExpressionMultiply, -100, 100)

    lib.connect_material_expressions(time, "", divide, "A")
    lib.connect_material_expressions(period, "", divide, "B")
    lib.connect_material_expressions(divide, "", frac, "")
    lib.connect_material_expressions(frac, "", add, "A")
    lib.connect_material_expressions(add, "", floor, "")
    lib.connect_material_expressions(floor, "", blink, "")
    lib.connect_material_expressions(color, "", glow, "A")
    lib.connect_material_expressions(blink, "", glow, "B")
    lib.connect_material_expressions(glow, "", lit, "A")
    lib.connect_material_expressions(strength, "", lit, "B")
    lib.connect_material_property(lit, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)


def get_blueprint():
    path = CHARACTER_FOLDER + "/" + BLUEPRINT_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(path + " exists")
        return load(path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.VestigeNpcCharacter)
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(BLUEPRINT_NAME, CHARACTER_FOLDER, unreal.Blueprint, factory)
    if blueprint is None:
        fail("Can't create " + path)
    log("made " + path)
    return blueprint


def static_mesh_parts(blueprint):
    """The Blueprint's capsule handle, and its static mesh components by name."""
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    capsule_handle = None
    parts = {}
    for handle in subsystem.k2_gather_subobject_data_for_blueprint(blueprint):
        obj = library.get_associated_object(subsystem.k2_find_subobject_data_from_handle(handle))
        if isinstance(obj, unreal.CapsuleComponent):
            capsule_handle = handle
        elif isinstance(obj, unreal.StaticMeshComponent):
            parts[obj.get_name().split("_GEN_VARIABLE")[0]] = obj
    if capsule_handle is None:
        fail("BP_Hob has no capsule to attach the body to")
    return capsule_handle, parts


def add_body(blueprint, capsule_handle):
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    params = unreal.AddNewSubobjectParams(parent_handle=capsule_handle, new_class=unreal.StaticMeshComponent,
                                          blueprint_context=blueprint)
    handle, reason = subsystem.add_new_subobject(params)
    if not library.is_handle_valid(handle):
        fail("Can't add " + BODY + ": " + str(reason))
    subsystem.rename_subobject(handle, BODY)
    log("added " + BODY)
    return library.get_associated_object(subsystem.k2_find_subobject_data_from_handle(handle))


def build_body(blueprint):
    capsule_handle, parts = static_mesh_parts(blueprint)
    body = parts[BODY] if BODY in parts else add_body(blueprint, capsule_handle)

    mesh = load(BODY_MESH)
    slots = [str(slot.get_editor_property("material_slot_name")) for slot in mesh.get_editor_property("static_materials")]
    if EYE_SLOT not in slots:
        fail("%s has no slot %s (it has %s)" % (BODY_MESH, EYE_SLOT, slots))
    eyes = load(EYE_MATERIAL)
    # Set every run, so a rerun fixes a body that was changed by hand.
    body.set_editor_property("static_mesh", mesh)
    body.set_editor_property("relative_scale3d", unreal.Vector(1.0, 1.0, 1.0))
    body.set_editor_property("relative_location", BODY_LOCATION)
    body.set_editor_property("relative_rotation", unreal.Rotator(0.0, 0.0, 0.0))
    body.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    body.set_editor_property("cast_shadow", True)
    # The whole list, so no override is left on the other slot, which keeps the mesh's own material.
    body.set_editor_property("override_materials", [eyes if slot == EYE_SLOT else None for slot in slots])
    log("fact: {0} is {1} at {2}, materials {3}".format(
        BODY, body.get_editor_property("static_mesh").get_name(), body.get_editor_property("relative_location"),
        ["%s -> %s" % (slot, body.get_material(index).get_name()) for index, slot in enumerate(slots)]))


def set_up_blueprint():
    blueprint = get_blueprint()
    defaults = unreal.get_default_object(blueprint.generated_class())
    defaults.set_editor_property("character_id", unreal.PrimaryAssetId(unreal.PrimaryAssetType("VestigeCharacter"), "Base.Hob"))
    build_body(blueprint)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    save(blueprint)
    return blueprint


def place_hob(blueprint):
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        fail("Can't load " + MAP_PATH)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    all_actors = actors.get_all_level_actors()
    if [actor for actor in all_actors if isinstance(actor, unreal.VestigeNpcCharacter)]:
        log("L_Farm already has a character, none placed")
        return
    grids = [actor for actor in all_actors if isinstance(actor, unreal.FarmGrid)]
    if len(grids) != 1:
        fail("L_Farm has %d farm grids, not the one Hob's spot is measured from" % len(grids))
    origin = grids[0].get_actor_location()
    location, yaw = BuildHomeFarmBlockout.plan_moves((origin.x, origin.y, origin.z))["hob"]
    hob = actors.spawn_actor_from_class(blueprint.generated_class(), unreal.Vector(*location),
                                        unreal.Rotator(0.0, 0.0, yaw))
    if hob is None:
        fail("Can't spawn BP_Hob")
    hob.set_actor_label(BLUEPRINT_NAME)
    log("placed BP_Hob at {0}, yaw {1}".format(hob.get_actor_location(), yaw))
    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        fail("Can't save " + MAP_PATH)
    log("saved " + MAP_PATH)


def main():
    set_up_eyes()
    blueprint = set_up_blueprint()
    place_hob(blueprint)
    log("done")


if __name__ == "__main__":
    main()
