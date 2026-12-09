# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import farm action animations (Docs/Systems/15-EffectsAndFeedback.md, "The farm action feedback",
*Animation*) from Art/Export/<name>.fbx as animation sequences on the template mannequin's skeleton, each with its
montage, headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/ImportFarmActionAnimations.py AS_Farm_Till AS_Farm_Plant AS_Farm_Water AS_Farm_Harvest" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Each argument is a sequence name (AS_Farm_Till, AS_Farm_Plant, AS_Farm_Water, AS_Farm_Harvest); its montage is the
same name with AM_ instead of AS_.

1. Imports the FBX through the Interchange manager with a pipeline override: animation only, on
   /Game/Characters/Mannequins/Meshes/SK_Mannequin, no meshes and no materials. Both assets of that name in
   /Game/Vestige/Animations/FarmActions are deleted first, so a rerun replaces them (the other actions' assets in
   the folder are left alone). The sequence gets the engine's default bone, curve and variable frame stripping settings.
2. Makes the montage in the slot UpperBody (the upper body only; the legs belong to the walk) with 0.05 s blends.
3. Checks and fails on a mismatch: the sequence's length and frame count against the FBX's key range (50 fps),
   one track per bone of Art/Blender/data/mannequin_rest_pose.json and none extra, frame 0 equal to that idle pose
   (the first key matches the walk and idle upper body, so the blend in is small), root motion off, and the
   montage's slot, blends and skeleton. Prints those facts.

It saves both assets, only after the checks pass. Every line it prints starts with "ImportFarmActionAnimations:".
"""

import json
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared  # noqa: E402

PROJECT_DIR = unreal.Paths.project_dir()
FOLDER = "/Game/Vestige/Animations/FarmActions"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
REST_POSE = os.path.join(PROJECT_DIR, "Art", "Blender", "data", "mannequin_rest_pose.json")
SLOT = "UpperBody"
BLEND_SECONDS = 0.05
FPS = 50
LENGTH_TOLERANCE = 0.001           # seconds
TRANSLATION_TOLERANCE = 0.001      # cm, frame 0 against the idle pose
ROTATION_TOLERANCE = 1e-7          # 1 - |dot| of the two quaternions


def log(message):
    Shared.log("ImportFarmActionAnimations", message)


def fail(message):
    Shared.fail("ImportFarmActionAnimations", message)


def sequence_names_from_arguments():
    names = [arg for arg in sys.argv[1:] if not arg.startswith("-")]
    if not names or any(not name.startswith("AS_") for name in names):
        fail("Give sequence names, such as AS_Farm_Till, after the script's path (got " + str(sys.argv[1:]) + ")")
    return names


def make_pipeline(skeleton):
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_property("use_source_name_for_asset", True)
    common = pipeline.get_editor_property("common_skeletal_meshes_and_animations_properties")
    common.set_editor_property("import_only_animations", True)
    common.set_editor_property("skeleton", skeleton)
    mesh_pipeline = pipeline.get_editor_property("mesh_pipeline")
    mesh_pipeline.set_editor_property("import_static_meshes", False)
    mesh_pipeline.set_editor_property("import_skeletal_meshes", False)
    pipeline.get_editor_property("animation_pipeline").set_editor_property("import_animations", True)
    pipeline.get_editor_property("material_pipeline").set_editor_property("import_materials", False)
    return pipeline


def import_sequence(name, fbx_path, skeleton):
    for asset_name in (name, "AM_" + name[len("AS_"):]):
        path = FOLDER + "/" + asset_name
        if unreal.EditorAssetLibrary.does_asset_exist(path) and not unreal.EditorAssetLibrary.delete_asset(path):
            fail("Can't delete " + path)
    before = {str(path).split(".")[0] for path in unreal.EditorAssetLibrary.list_assets(FOLDER)}
    params = unreal.ImportAssetParameters()
    params.set_editor_property("is_automated", True)
    params.set_editor_property("replace_existing", True)
    params.set_editor_property("override_pipelines", [unreal.SoftObjectPath(make_pipeline(skeleton).get_path_name())])
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    manager.import_asset(FOLDER, unreal.InterchangeManager.create_source_data(fbx_path), params)
    made = sorted({str(path).split(".")[0] for path in unreal.EditorAssetLibrary.list_assets(FOLDER)} - before)
    if len(made) != 1:
        fail("Expected the import to make one asset in " + FOLDER + ", found " + str(made))
    if not made[0].endswith("/" + name):
        unreal.EditorAssetLibrary.rename_asset(made[0], FOLDER + "/" + name)
    sequence = unreal.load_asset(FOLDER + "/" + name)
    if not sequence:
        fail("The sequence " + FOLDER + "/" + name + " did not load after the import")
    for prop, path in (("bone_compression_settings", "/Engine/Animation/DefaultAnimBoneCompressionSettings"),
                       ("curve_compression_settings", "/Engine/Animation/DefaultAnimCurveCompressionSettings"),
                       ("variable_frame_stripping_settings", "/Engine/Animation/DefaultVariableFrameStrippingSettings")):
        sequence.set_editor_property(prop, unreal.load_asset(path))
        if not sequence.get_editor_property(prop):
            fail("Can't set " + prop + " to " + path)
    return sequence


def check_sequence(sequence, fbx_seconds):
    track_names = [str(track) for track in unreal.AnimationLibrary.get_animation_track_names(sequence)]
    length = sequence.get_editor_property("sequence_length")
    frames = unreal.AnimationLibrary.get_num_frames(sequence)
    log("sequence %s: %.3f s, %d frames, %d tracks" % (sequence.get_name(), length, frames, len(track_names)))
    if abs(length - fbx_seconds) > LENGTH_TOLERANCE or frames != round(fbx_seconds * FPS):
        fail("Length %.3f s / %d frames, but the FBX asks for %.3f s at %d fps" % (length, frames, fbx_seconds, FPS))
    if sequence.get_editor_property("enable_root_motion"):
        fail("Root motion is on; a farm action animation has none")
    with open(REST_POSE, encoding="utf-8") as handle:
        rest = {bone["n"]: bone for bone in json.load(handle)}
    missing = [n for n in rest if n not in track_names]
    extra = [n for n in track_names if n not in rest]
    if missing or extra:
        fail("Tracks differ from the skeleton's bones: missing %s, extra %s" % (missing, extra))
    worst_translation = worst_rotation = 0.0
    for name in track_names:
        pose = unreal.AnimationLibrary.get_bone_pose_for_frame(sequence, name, 0, False)
        idle = rest[name]
        translation = max(abs(pose.translation.x - idle["t"][0]), abs(pose.translation.y - idle["t"][1]),
                          abs(pose.translation.z - idle["t"][2]))
        q = pose.rotation
        dot = abs(q.x * idle["q"][0] + q.y * idle["q"][1] + q.z * idle["q"][2] + q.w * idle["q"][3])
        worst_translation = max(worst_translation, translation)
        worst_rotation = max(worst_rotation, 1.0 - min(1.0, dot))
    log("frame 0 against the idle pose: worst translation %.2e cm, worst rotation %.2e" % (worst_translation, worst_rotation))
    if worst_translation > TRANSLATION_TOLERANCE or worst_rotation > ROTATION_TOLERANCE:
        fail("Frame 0 does not match the idle pose")


def make_montage(sequence, montage_name):
    factory = unreal.AnimMontageFactory()
    factory.set_editor_property("source_animation", sequence)
    montage = unreal.AssetToolsHelpers.get_asset_tools().create_asset(montage_name, FOLDER, unreal.AnimMontage, factory)
    if not montage:
        fail("Can't make " + montage_name)
    old_track = montage.get_editor_property("slot_anim_tracks")[0]
    track = unreal.SlotAnimationTrack()
    track.set_editor_property("slot_name", SLOT)
    track.set_editor_property("anim_track", old_track.get_editor_property("anim_track"))
    montage.set_editor_property("slot_anim_tracks", [track])
    for prop in ("blend_in", "blend_out"):
        blend = montage.get_editor_property(prop)
        blend.set_editor_property("blend_time", BLEND_SECONDS)
        montage.set_editor_property(prop, blend)
    return montage


def check_montage(montage, sequence, skeleton):
    slots = [str(t.get_editor_property("slot_name")) for t in montage.get_editor_property("slot_anim_tracks")]
    blend_in = montage.get_editor_property("blend_in").get_editor_property("blend_time")
    blend_out = montage.get_editor_property("blend_out").get_editor_property("blend_time")
    length = montage.get_editor_property("sequence_length")
    log("montage %s: slots %s, blend in %.3f s, blend out %.3f s, length %.3f s, skeleton %s" % (
        montage.get_name(), slots, blend_in, blend_out, length, montage.get_editor_property("skeleton").get_name()))
    if slots != [SLOT] or abs(blend_in - BLEND_SECONDS) > 1e-6 or abs(blend_out - BLEND_SECONDS) > 1e-6:
        fail("The montage's slot or blends are not " + SLOT + " with " + str(BLEND_SECONDS) + " s blends")
    if abs(length - sequence.get_editor_property("sequence_length")) > LENGTH_TOLERANCE:
        fail("The montage's length differs from the sequence's")
    if montage.get_editor_property("skeleton") != skeleton:
        fail("The montage is not on " + SKELETON)


def import_one(name):
    fbx_path = os.path.join(PROJECT_DIR, "Art", "Export", name + ".fbx")
    if not os.path.isfile(fbx_path):
        fail("Missing " + fbx_path + "; run the Blender script first")
    skeleton = unreal.load_asset(SKELETON)
    if not skeleton:
        fail("Can't load " + SKELETON)
    sequence = import_sequence(name, fbx_path, skeleton)
    check_sequence(sequence, sequence.get_editor_property("sequence_length"))
    montage = make_montage(sequence, "AM_" + name[len("AS_"):])
    check_montage(montage, sequence, skeleton)
    for asset in (sequence, montage):
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            fail("Can't save " + asset.get_path_name())
        log("saved " + asset.get_path_name())


def main():
    for name in sequence_names_from_arguments():
        import_one(name)


main()
