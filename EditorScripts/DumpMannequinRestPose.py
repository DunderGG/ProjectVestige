# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Dump the template mannequin's skeleton to Art/Blender/data/mannequin_rest_pose.json, headless, with the editor
closed. The Blender animation scripts (Art/Blender/make_farm_action_animations.py) rebuild the armature from that file,
because no editor can export a skeletal mesh from a headless Blender run. Rerun it only if the template's mannequin
changes.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/DumpMannequinRestPose.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Reads the bone names, parents and local transforms (the first frame of the template's MM_Idle, which is the pose
the walk and idle share; cm and quaternions x, y, z, w) of the mannequin (SKM_Quinn_Simple, on SK_Mannequin) from its mesh. Entries are
{"n": name, "p": parent name ("None" for the root), "t": [x, y, z], "q": [x, y, z, w]}, parents before children.
"""

import json
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared  # noqa: E402

PROJECT_DIR = unreal.Paths.project_dir()
MESH = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"
IDLE = "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"
OUTPUT = os.path.join(PROJECT_DIR, "Art", "Blender", "data", "mannequin_rest_pose.json")


def fail(message):
    Shared.fail("DumpMannequinRestPose", message)


def main():
    mesh = unreal.load_asset(MESH)
    idle = unreal.load_asset(IDLE)
    if not mesh or not idle:
        fail("Can't load " + MESH + " or " + IDLE)
    bones = []
    for name in unreal.AnimationLibrary.get_animation_track_names(idle):
        bone = str(name)
        pose = unreal.AnimationLibrary.get_bone_pose_for_frame(idle, bone, 0, False)
        bones.append({"n": bone, "p": str(mesh.get_bone_parent(bone)),
                      "t": [pose.translation.x, pose.translation.y, pose.translation.z],
                      "q": [pose.rotation.x, pose.rotation.y, pose.rotation.z, pose.rotation.w]})
    if not bones:
        fail("No bones read from " + IDLE)
    with open(OUTPUT, "w", encoding="utf-8") as handle:
        json.dump(bones, handle, separators=(",", ":"))
    unreal.log("DumpMannequinRestPose: wrote %d bones to %s" % (len(bones), OUTPUT))


main()
