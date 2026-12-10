# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds the farm action animations (Docs/Systems/15-EffectsAndFeedback.md, "The farm action feedback", *Animation*)
on the template mannequin's skeleton and exports one animation-only FBX each (the armature and its keys, no mesh)
into Art/Export: AS_Farm_Till (the pilot), AS_Farm_Plant, AS_Farm_Water and AS_Farm_Harvest (also played by the
bare hand clearing a withered crop). Every action is one entry of the ACTIONS table below: its keyed poses, its
prop, where its impact lands in time and what has to touch what at that moment.

Run (from the project folder; Blender 5.x is tested):
    blender --background --factory-startup --python-exit-code 1 --python Art/Blender/make_farm_action_animations.py
    blender --background --factory-startup --python Art/Blender/make_farm_action_animations.py -- --preview-dir Saved/AgentWork/<slug>
Options after "--": --action Till|Plant|Water|Harvest (repeatable; default all), --export-dir DIR (default
Art/Export), --preview-dir DIR (a contact sheet of each action from the side and from the front, and the game
camera view at 0.10 s and at the impact, into DIR; keep it inside Saved/), --save-blend PATH (the last action).

The armature is rebuilt from Art/Blender/data/mannequin_rest_pose.json: the mannequin's 89 bones, their parents
and their local transforms at the first frame of the template's MM_Idle, read out of the engine by an editor
script, because no editor can export a skeletal mesh headless. Bone names, hierarchy and bone-local frames
are kept exactly (they decide whether Unreal accepts the animation on SK_Mannequin), so the exporter's bone axes
are chosen to give back the mannequin's own frames, not Blender's.

Every action is 0.5 s at 50 frames per second (25 frames, the UseSeconds of the base tools), so the impact lands on
a whole frame: a wind-up with a short hold at the top (anticipation), the strike, the impact, a short
follow-through and the return to the idle pose at 0.50 s (the first
and last keys are the idle pose, so the 0.05 s blends in and out are small). The impact times, chosen by the
artist for where the tool or hand meets the soil, are the IMPACT_SECONDS of the table (the tool data's
ImpactSeconds must be the same):
    Till     0.32 s  the hoe head meets the soil
    Plant    0.32 s  the hand opens over the soil and the seed drops
    Water    0.32 s  the can is tipped furthest, the rose pouring over the tile
    Harvest  0.30 s  the hand closes on the crop, then pulls it up
Upper body only: only spine_01 and the bones above it are keyed, so the legs belong to the walk. The other bones
of the file (legs, fingers, twist and IK bones) stay at the idle pose. A deep reach therefore comes from the
spine alone (no knee bend): the hand lands about 0.55 m above the soil at best, which suits a seed dropped on a
tile and a crop grasped by its top.

Previews and measurements use a stand-in: simple capsules on the bones, a plain hoe (a 1.2 m handle and a blade) or
a small watering can (the real SM_WateringCan's size, its grip at the hand), held in hand_r, and for the harvest a
stalk to grasp. The pose is judged by where the contact point is at the impact frame: the script prints its height
above the soil and fails unless the impact frame is the lowest of the action, near the soil as the action says, and
over the tile in front of the farmer; the water action must also have the spout pointing down at the impact. The
grip against the real tools' sockets needs checking when the real meshes are held. The stand-in is never exported.
"""

import argparse
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Quaternion, Vector

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REST_POSE_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data", "mannequin_rest_pose.json")
FPS = 50
USE_SECONDS = 0.5
LAST_FRAME = round(USE_SECONDS * FPS)
WINDOW = (0.10, 0.44)                  # seconds: the action proper; the idle ends are not the action
SOIL_TILE_DISTANCE = 0.9               # the soil tile in front of the farmer
TILE_NEAR, TILE_FAR = 0.45, 1.40       # metres in front of the farmer: the contact has to be over the tile
CONTACT_FLOOR = -0.015                 # metres: nothing goes this far below the soil

# Per action and key time (seconds): bone -> (pitch, yaw) in degrees, a rotation of the bone in model space applied
# down the chain. Pitch about the model's +Y leans a spine bone forward and swings an arm that hangs down toward -X
# (backward) for positive values and up and forward for negative values (on an arm held forward, positive pitch
# tips the hand and what it holds down); yaw about +Z turns the torso to the left.
TILL_SWING = {
    0.00: {},
    0.18: {
        "spine_01": (-2, -3), "spine_02": (-3, -4), "spine_03": (-3, -4), "spine_04": (-2, -2),
        "neck_01": (3, 4),
        "clavicle_r": (-4, 0), "upperarm_r": (-160, 0), "lowerarm_r": (-75, 0),
        "upperarm_l": (-25, 0), "lowerarm_l": (-30, 0),
    },
    0.32: {
        "spine_01": (14, 4), "spine_02": (16, 4), "spine_03": (16, 2), "spine_04": (14, 0),
        "neck_01": (-7, -3),
        "clavicle_r": (-2, 0), "upperarm_r": (-51, 16), "lowerarm_r": (-8, 0),
        "upperarm_l": (-70, 0), "lowerarm_l": (-30, 0),
    },
    0.40: {
        "spine_01": (13, 5), "spine_02": (15, 5), "spine_03": (15, 3), "spine_04": (13, 0),
        "neck_01": (-8, -4),
        "clavicle_r": (-2, 0), "upperarm_r": (-55, 16), "lowerarm_r": (-8, 0),
        "upperarm_l": (-66, 0), "lowerarm_l": (-28, 0),
    },
    0.50: {},
}

PLANT_SWING = {
    0.00: {},
    0.18: {
        "spine_01": (0, 0), "spine_02": (0, 0), "spine_03": (0, 0), "spine_04": (0, 0),
        "neck_01": (-3, 0),
        "upperarm_r": (-30, 0), "lowerarm_r": (-50, 0),
        "upperarm_l": (-15, 0), "lowerarm_l": (-20, 0),
    },
    0.32: {
        "spine_01": (24, 0), "spine_02": (26, 0), "spine_03": (26, 0), "spine_04": (24, 0),
        "neck_01": (-36, 0),
        "upperarm_r": (-112, 0), "lowerarm_r": (-12, 0),
        "upperarm_l": (-80, 0), "lowerarm_l": (-25, 0),
    },
    0.40: {
        "spine_01": (14, 0), "spine_02": (16, 0), "spine_03": (16, 0), "spine_04": (14, 0),
        "neck_01": (-16, 0),
        "upperarm_r": (-70, 0), "lowerarm_r": (-40, 0),
        "upperarm_l": (-75, 0), "lowerarm_l": (-25, 0),
    },
    0.50: {},
}

WATER_SWING = {
    0.00: {},
    0.16: {
        "spine_01": (3, 0), "spine_02": (4, 0), "spine_03": (4, 0), "spine_04": (3, 0),
        "upperarm_r": (-60, 0), "lowerarm_r": (-40, 0),
        "upperarm_l": (-15, 0), "lowerarm_l": (-20, 0),
    },
    0.32: {
        "spine_01": (14, 0), "spine_02": (16, 0), "spine_03": (16, 0), "spine_04": (14, 0),
        "neck_01": (-14, 0),
        "upperarm_r": (-92, 0), "lowerarm_r": (-25, 0), "hand_r": (60, 0),
        "upperarm_l": (-20, 0), "lowerarm_l": (-20, 0),
    },
    0.40: {
        "spine_01": (6, 0), "spine_02": (8, 0), "spine_03": (8, 0), "spine_04": (6, 0),
        "neck_01": (-4, 0),
        "upperarm_r": (-58, 0), "lowerarm_r": (-34, 0), "hand_r": (20, 0),
        "upperarm_l": (-18, 0), "lowerarm_l": (-20, 0),
    },
    0.50: {},
}

HARVEST_SWING = {
    0.00: {},
    0.18: {
        "spine_01": (-2, 0), "spine_02": (-2, 0), "spine_03": (-2, 0), "spine_04": (-2, 0),
        "neck_01": (-20, 0),
        "upperarm_r": (-45, 0), "lowerarm_r": (-70, 0),
        "upperarm_l": (-25, 0), "lowerarm_l": (-40, 0),
    },
    0.30: {
        "spine_01": (24, 0), "spine_02": (26, 0), "spine_03": (26, 0), "spine_04": (24, 0),
        "neck_01": (-36, 0),
        "upperarm_r": (-112, 0), "lowerarm_r": (-12, 0),
        "upperarm_l": (-80, 0), "lowerarm_l": (-25, 0),
    },
    0.42: {
        "spine_01": (4, 0), "spine_02": (5, 0), "spine_03": (5, 0), "spine_04": (4, 0),
        "neck_01": (-4, 0),
        "upperarm_r": (-40, 0), "lowerarm_r": (-90, 0),
        "upperarm_l": (-15, 0), "lowerarm_l": (-20, 0),
    },
    0.50: {},
}

def anticipate(swing, windup, hold_until):
    """Adds a hold of the wind-up pose until hold_until, so the farmer pauses at the top before the strike."""
    swing[hold_until] = dict(swing[windup])


anticipate(TILL_SWING, 0.18, 0.20)
anticipate(PLANT_SWING, 0.18, 0.20)
anticipate(WATER_SWING, 0.16, 0.18)
anticipate(HARVEST_SWING, 0.18, 0.20)

# prop: what the right hand holds in the previews. contact: the point that meets the soil (or, for the water,
# pours onto it) at the impact. max_height: how far above the soil it may be at the impact, in metres.
ACTIONS = {
    "Till": {"swing": TILL_SWING, "impact": 0.32, "prop": "hoe", "contact": "blade", "max_height": 0.015},
    "Plant": {"swing": PLANT_SWING, "impact": 0.32, "prop": None, "contact": "fingertips", "max_height": 0.60},
    "Water": {"swing": WATER_SWING, "impact": 0.32, "prop": "can", "contact": "rose", "max_height": 0.80},
    "Harvest": {"swing": HARVEST_SWING, "impact": 0.30, "prop": None, "contact": "fingertips", "max_height": 0.60},
}
for _name, _action in ACTIONS.items():
    _action["name"] = "AS_Farm_" + _name
    _action["frame"] = round(_action["impact"] * FPS)
    assert abs(_action["frame"] / FPS - _action["impact"]) < 1e-9 and _action["impact"] in _action["swing"]
    assert 0.28 <= _action["impact"] <= 0.35

HOE_HANDLE_LENGTH = 1.2
HOE_GRIP_FROM_END = 0.30               # the hand holds the handle 0.30 m from its top
CAN_UPRIGHT_SECONDS = 0.16           # the watering can is held upright at the wind-up key
CAN_SPOUT_ANGLE = 50.0               # degrees the spout rises above the horizontal on the real can
CAN_POUR_ELEVATION = -20.0           # the spout has to point at least this far below the horizontal at the impact
HOE_IMPACT_ANGLE = 60.0                # degrees below the horizontal at the impact, handle pointing forward
# The mannequin's skeleton faces Unreal's +Y (the character's mesh is turned -90 degrees in the game), which is
# -Y here after the mirror. The swing, the hoe and the previews are written for a farmer facing +X and turned
# into the skeleton's axes by FACING.
FACING = Matrix.Rotation(math.radians(-90.0), 3, "Z")
FORWARD = FACING @ Vector((1.0, 0.0, 0.0))

# (bone, radius) capsules for the stand-in figure; each runs from the bone's head to its first child's head.
FIGURE = {
    "pelvis": 0.12, "spine_01": 0.11, "spine_02": 0.115, "spine_03": 0.12, "spine_04": 0.12, "spine_05": 0.11,
    "neck_01": 0.05, "head": 0.10, "clavicle_r": 0.04, "clavicle_l": 0.04,
    "upperarm_r": 0.045, "lowerarm_r": 0.04, "upperarm_l": 0.045, "lowerarm_l": 0.04, "hand_r": 0.035,
    "hand_l": 0.035, "thigh_r": 0.07, "calf_r": 0.055, "foot_r": 0.045, "thigh_l": 0.07, "calf_l": 0.055,
    "foot_l": 0.045,
}


def script_args(argv=None):
    argv = sys.argv if argv is None else argv
    return argv[argv.index("--") + 1:] if "--" in argv else []


def parse_args():
    parser = argparse.ArgumentParser(prog="make_farm_action_animations.py")
    parser.add_argument("--action", action="append", choices=list(ACTIONS))
    parser.add_argument("--export-dir", default=os.path.join(ROOT, "Art", "Export"))
    parser.add_argument("--probe", action="store_true")
    parser.add_argument("--preview-dir", default=None)
    parser.add_argument("--save-blend", default=None)
    args = parser.parse_args(script_args())
    global PROBE
    PROBE = args.probe
    if args.preview_dir:
        saved = os.path.join(ROOT, "Saved")
        full = os.path.abspath(args.preview_dir)
        if full.startswith(ROOT) and not full.startswith(saved):
            parser.error("--preview-dir must be outside the repository or inside Saved/")
        args.preview_dir = full
    return args


# ----------------------------------------------------------------------------------------------------------
# The armature
# ----------------------------------------------------------------------------------------------------------

MIRROR = Matrix.Diagonal((1.0, -1.0, 1.0))  # Unreal is left-handed with Y to the right; Blender has Y to the left


def to_blender_rotation(quaternion_xyzw):
    """The mannequin's local rotation as a Blender rotation matrix (the same rotation, seen with Y mirrored)."""
    x, y, z, w = quaternion_xyzw
    return MIRROR @ Quaternion((w, x, y, z)).to_matrix() @ MIRROR


def build_armature(scale=1.0):
    """Makes the armature of the mannequin's bones, every bone at its local transform of the idle pose, bone Y
    along the Unreal bone's X axis. Returns (armature object,
    {bone name: world head position})."""
    with open(REST_POSE_PATH, encoding="utf-8") as handle:
        bones = json.load(handle)
    by_name = {b["n"]: b for b in bones}
    world = {}
    for bone in bones:  # parents come before children in the file
        translation = Vector((bone["t"][0], -bone["t"][1], bone["t"][2])) * 0.01 * scale  # Unreal centimetres to metres, times scale
        local = Matrix.Translation(translation) @ to_blender_rotation(bone["q"]).to_4x4()
        parent = bone["p"]
        world[bone["n"]] = local if parent not in by_name else world[parent] @ local

    children = {}
    for bone in bones:
        children.setdefault(bone["p"], []).append(bone["n"])

    armature_data = bpy.data.armatures.new("Armature")
    armature = bpy.data.objects.new("Armature", armature_data)
    bpy.context.scene.collection.objects.link(armature)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.object.mode_set(mode="EDIT")
    for bone in bones:
        name = bone["n"]
        frame = world[name]
        c0, c1, c2 = (frame.to_3x3().col[i] for i in range(3))
        # Blender bones run along their own Y: Y = the Unreal X axis, Z = the Unreal Z axis, X = Y cross Z.
        blender_frame = Matrix((-c1, c0, c2)).transposed()
        head = frame.translation
        child_heads = [world[c].translation for c in children.get(name, [])]
        lengths = [(h - head).length for h in child_heads if (h - head).length > 0.02 * scale]
        edit_bone = armature_data.edit_bones.new(name)
        edit_bone.head = head
        edit_bone.tail = head + c0 * 0.05 * scale
        edit_bone.matrix = Matrix.Translation(head) @ blender_frame.to_4x4()
        edit_bone.length = min(lengths) if lengths else 0.05 * scale
        if bone["p"] in by_name:
            edit_bone.parent = armature_data.edit_bones[bone["p"]]
    bpy.ops.object.mode_set(mode="OBJECT")
    return armature, {name: world[name].translation.copy() for name in world}


def key_swing(armature, action):
    """Keys the swing on the pose bones, deltas given in model space and applied down the chain."""
    scene = bpy.context.scene
    scene.render.fps = FPS
    scene.frame_start, scene.frame_end = 0, LAST_FRAME
    swing = action["swing"]
    bone_names = sorted({b for pose in swing.values() for b in pose})
    for pose_bone in armature.pose.bones:
        pose_bone.rotation_mode = "QUATERNION"
    for seconds, pose in sorted(swing.items()):
        frame = round(seconds * FPS)
        for name in bone_names:
            pitch, yaw = pose.get(name, (0.0, 0.0))
            delta = Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(pitch), 3, "Y")
            rest = armature.data.bones[name].matrix_local.to_3x3()  # the Blender bone frame in model space
            local = rest.inverted() @ (FACING @ delta @ FACING.inverted()) @ rest
            pose_bone = armature.pose.bones[name]
            pose_bone.rotation_quaternion = local.to_quaternion()
            pose_bone.keyframe_insert("rotation_quaternion", frame=frame)
    armature.animation_data.action.name = action["name"]


def pick_bone_axes():
    """The exporter's primary and secondary bone axes that give back the mannequin's own bone frames: the
    exported frame is the Blender bone frame times the correction, and the Blender frame is the Unreal frame
    times P (see build_armature), so the correction has to be P inverted."""
    from bpy_extras.io_utils import axis_conversion
    wanted = Matrix(((0, -1, 0), (1, 0, 0), (0, 0, 1))).to_4x4()
    axes = ["X", "Y", "Z", "-X", "-Y", "-Z"]
    for primary in axes:
        for secondary in axes:
            if primary[-1] == secondary[-1]:
                continue
            try:
                correction = axis_conversion(from_forward=secondary, from_up=primary, to_forward="X", to_up="Y").to_4x4()
            except Exception:
                continue
            if all(abs(correction[i][j] - wanted[i][j]) < 1e-5 for i in range(4) for j in range(4)):
                return primary, secondary
    raise RuntimeError("no exporter bone axes give back the mannequin's bone frames")


def export_animation(armature, export_dir, name):
    os.makedirs(export_dir, exist_ok=True)
    path = os.path.join(export_dir, name + ".fbx")
    primary, secondary = pick_bone_axes()
    bpy.ops.object.select_all(action="DESELECT")
    armature.select_set(True)
    bpy.context.view_layer.objects.active = armature
    result = bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"ARMATURE"},
        apply_scale_options="FBX_SCALE_NONE", axis_forward="X", axis_up="Z",
        primary_bone_axis=primary, secondary_bone_axis=secondary, add_leaf_bones=False,
        use_custom_props=False, bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_step=1.0,
        bake_anim_simplify_factor=0.0,
    )
    if "FINISHED" not in result or not os.path.isfile(path):
        raise RuntimeError(f"the FBX export did not finish: {result}")
    print(f"[export] wrote {path} ({os.path.getsize(path)} bytes), bone axes {primary}/{secondary}")
    return path


# ----------------------------------------------------------------------------------------------------------
# The stand-in figure, the hoe and the previews (never exported)
# ----------------------------------------------------------------------------------------------------------

def make_material(name, color):
    material = bpy.data.materials.new(name)
    material.diffuse_color = color
    return material


def attach_to_bone(obj, armature, bone_name, world_matrix):
    obj.parent = armature
    obj.parent_type = "BONE"
    obj.parent_bone = bone_name
    obj.matrix_parent_inverse = Matrix.Identity(4)
    obj.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()
    parent_matrix = obj.matrix_world.copy()
    obj.matrix_parent_inverse = parent_matrix.inverted() @ world_matrix


def add_capsule(armature, bone_name, radius, head, tail, material):
    direction = tail - head
    length = max(direction.length, 0.02)
    bpy.ops.mesh.primitive_cylinder_add(vertices=10, radius=radius, depth=length, location=(0, 0, 0))
    obj = bpy.context.active_object
    obj.name = "Preview_" + bone_name
    obj.data.materials.append(material)
    obj.color = material.diffuse_color
    rotation = direction.normalized().to_track_quat("Z", "Y").to_matrix().to_4x4()
    attach_to_bone(obj, armature, bone_name, Matrix.Translation((head + tail) / 2) @ rotation)
    return obj


def build_figure(armature, heads, materials):
    parents = {}
    with open(REST_POSE_PATH, encoding="utf-8") as handle:
        for bone in json.load(handle):
            parents[bone["n"]] = bone["p"]
    kids = {}
    for name, parent in parents.items():
        kids.setdefault(parent, []).append(name)
    follow = {"pelvis": "spine_01", "spine_01": "spine_02", "spine_02": "spine_03", "spine_03": "spine_04",
              "spine_04": "spine_05", "spine_05": "neck_01", "neck_01": "neck_02", "clavicle_r": "upperarm_r",
              "clavicle_l": "upperarm_l", "upperarm_r": "lowerarm_r", "lowerarm_r": "hand_r",
              "upperarm_l": "lowerarm_l", "lowerarm_l": "hand_l", "thigh_r": "calf_r", "calf_r": "foot_r",
              "thigh_l": "calf_l", "calf_l": "foot_l", "foot_r": "ball_r", "foot_l": "ball_l"}
    for name, radius in FIGURE.items():
        head = heads[name]
        if name == "head":
            tail = head + Vector((0, 0, 0.2))
        elif name in ("hand_r", "hand_l"):
            tail = head + (heads[name] - heads["lowerarm_" + name[-1]]).normalized() * 0.1
        else:
            tail = heads[follow[name]]
        material = materials["right"] if name.endswith("_r") else materials["body"]
        add_capsule(armature, name, radius, head, tail, material)


def add_cylinder(name, radius, depth, vertices, bone_name, armature, world_matrix, material):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth)
    obj = bpy.context.active_object
    obj.name = name
    obj.data.materials.append(material)
    obj.color = material.diffuse_color
    attach_to_bone(obj, armature, bone_name, world_matrix)
    return obj


def build_hoe(armature, frame, material_wood, material_metal):
    """A plain hoe in the right hand, placed so that at the impact frame its handle points forward and down."""
    bpy.context.scene.frame_set(frame)
    angle = math.radians(HOE_IMPACT_ANGLE)
    handle_dir = FORWARD * math.cos(angle) + Vector((0.0, 0.0, -math.sin(angle)))
    pose_hand = armature.matrix_world @ armature.pose.bones["hand_r"].head
    rotation = handle_dir.to_track_quat("Z", "Y").to_matrix().to_4x4()
    # Handle: from 0.25 m behind the grip to 0.75 m ahead of it.
    centre = pose_hand + handle_dir * (HOE_HANDLE_LENGTH / 2 - HOE_GRIP_FROM_END)
    add_cylinder("Preview_Hoe_Handle", 0.018, HOE_HANDLE_LENGTH, 8, "hand_r", armature,
                 Matrix.Translation(centre) @ rotation, material_wood)
    # Blade: a thin plate across the end of the handle, bent toward the farmer.
    tip = pose_hand + handle_dir * (HOE_HANDLE_LENGTH - HOE_GRIP_FROM_END)
    bpy.ops.mesh.primitive_cube_add(size=1.0)
    blade = bpy.context.active_object
    blade.name = "Preview_Hoe_Blade"
    blade.scale = (0.16, 0.02, 0.12)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    blade.data.materials.append(material_metal)
    blade.color = material_metal.diffuse_color
    attach_to_bone(blade, armature, "hand_r", Matrix.Translation(tip) @ rotation @ Matrix.Translation((0, 0, -0.04)))


def build_can(armature, material_body, material_rose):
    """The watering can in the right hand (the real can's size and shape: grip at the origin, body 0.18 m by 0.16 m
    under it, a spout 0.22 m long rising 50 degrees toward the front), held upright with the spout forward at the
    wind-up key."""
    bpy.context.scene.frame_set(round(CAN_UPRIGHT_SECONDS * FPS))
    pose_hand = armature.matrix_world @ armature.pose.bones["hand_r"].head
    base = Matrix.Translation(pose_hand) @ FACING.to_4x4()
    angle = math.radians(CAN_SPOUT_ANGLE)
    direction = Vector((math.sin(angle), 0.0, math.cos(angle)))
    tilt = Matrix.Rotation(angle, 4, "Y")
    start = Vector((0.05, 0.0, -0.226))
    add_cylinder("Preview_Can_Body", 0.08, 0.18, 12, "hand_r", armature,
                 base @ Matrix.Translation((0.0, 0.0, -0.171)), material_body)
    add_cylinder("Preview_Can_Spout", 0.012, 0.22, 8, "hand_r", armature,
                 base @ Matrix.Translation(start + direction * 0.11) @ tilt, material_body)
    add_cylinder("Preview_Can_Rose", 0.028, 0.03, 10, "hand_r", armature,
                 base @ Matrix.Translation(start + direction * 0.235) @ tilt, material_rose)


def build_stalk(position, material):
    """A crop to grasp, for the harvest preview: a thin stalk 0.5 m high (a ripe crop, grasped by its top) at the position on the soil."""
    bpy.ops.mesh.primitive_cone_add(vertices=8, radius1=0.04, radius2=0.01, depth=0.50,
                                    location=(position.x, position.y, 0.25))
    stalk = bpy.context.active_object
    stalk.name = "Preview_Stalk"
    stalk.data.materials.append(material)
    stalk.color = material.diffuse_color


def lowest_corner(obj):
    return min(((obj.matrix_world @ Vector(corner)) for corner in obj.bound_box), key=lambda p: p.z)


def contact_point(armature, action, frame):
    """The world position of the point that meets the soil, at the frame."""
    bpy.context.scene.frame_set(frame)
    kind = action["contact"]
    if kind == "blade":
        return lowest_corner(bpy.data.objects["Preview_Hoe_Blade"])
    if kind == "rose":
        return lowest_corner(bpy.data.objects["Preview_Can_Rose"])
    bones = armature.pose.bones
    hand = armature.matrix_world @ bones["hand_r"].head
    forearm = armature.matrix_world @ bones["lowerarm_r"].head
    return hand + (hand - forearm).normalized() * 0.10  # the fingertips


def spout_elevation(frame):
    """Degrees of the can's spout above the horizontal (negative: pointing down)."""
    bpy.context.scene.frame_set(frame)
    rose = bpy.data.objects["Preview_Can_Rose"]
    direction = (rose.matrix_world.to_3x3() @ Vector((0.0, 0.0, 1.0))).normalized()
    return math.degrees(math.asin(direction.z))


PROBE = False  # --probe: report a failed check and go on, to tune a pose


def refuse(message):
    if not PROBE:
        raise RuntimeError(message)
    print("[probe] would fail: " + message)


def check_impact(name, armature, action):
    """The hit the eye sees has to be the one the cue, burst and sound fire on: at the impact frame the contact point
    is lower than at every other frame of the action proper, near the soil as the action says, and over the tile in
    front of the farmer."""
    impact = action["frame"]
    points = {frame: contact_point(armature, action, frame) for frame in range(LAST_FRAME + 1)}
    window = {frame: p.z for frame, p in points.items() if WINDOW[0] * FPS <= frame <= WINDOW[1] * FPS}
    lowest = min(window, key=window.get)
    if PROBE:
        bpy.context.scene.frame_set(impact)
        print("[probe] heads at impact: " + " ".join(
            f"{b} {tuple(round(c, 2) for c in (armature.matrix_world @ armature.pose.bones[b].head))}"
            for b in ("pelvis", "spine_01", "spine_04", "upperarm_r", "lowerarm_r", "hand_r", "head")))
        print("[probe] z by frame " + " ".join(f"{f}:{window[f]:+.2f}" for f in window))
    if lowest != impact:
        refuse(f"{name}: the contact is lowest at frame {lowest}, not at the impact frame {impact}")
    height, forward = points[impact].z, points[impact].dot(FORWARD)
    if not CONTACT_FLOOR <= height <= action["max_height"]:
        refuse(f"{name}: the contact is {height:+.3f} m from the soil at the impact frame "
                           f"(allowed {CONTACT_FLOOR:+.3f} to {action['max_height']:+.3f})")
    if not TILE_NEAR <= forward <= TILE_FAR:
        refuse(f"{name}: the contact is {forward:.2f} m in front of the farmer, not over the tile "
                           f"({TILE_NEAR} to {TILE_FAR} m)")
    for frame in (0, round(0.18 * FPS), impact, round(0.40 * FPS), LAST_FRAME):
        p = points[frame]
        print(f"[measure] {name} frame {frame} ({frame / FPS:.2f} s): contact z {p.z:+.3f} m, forward {p.dot(FORWARD):.3f} m")
    print(f"[check] {name}: impact frame {impact} ({action['impact']:.2f} s) is the lowest of the action, contact "
          f"{height:+.3f} m above the soil, {forward:.2f} m in front of the farmer")
    if action["contact"] == "rose":
        elevation = spout_elevation(impact)
        if elevation > CAN_POUR_ELEVATION:
            refuse(f"{name}: the spout points {elevation:+.0f} degrees at the impact, not down to pour")
        print(f"[check] {name}: spout {elevation:+.0f} degrees at the impact (upright {CAN_SPOUT_ANGLE:+.0f})")
    return points[impact]


def build_stage():
    ground = bpy.data.materials.new("Ground")
    ground.diffuse_color = (0.18, 0.15, 0.12, 1)
    tile = bpy.data.materials.new("Tile")
    tile.diffuse_color = (0.33, 0.25, 0.17, 1)
    bpy.ops.mesh.primitive_plane_add(size=12.0, location=tuple(FORWARD * 1.5 + Vector((0, 0, -0.001))))
    bpy.context.active_object.data.materials.append(ground)
    bpy.context.active_object.color = ground.diffuse_color
    bpy.ops.mesh.primitive_plane_add(size=1.0, location=tuple(FORWARD * SOIL_TILE_DISTANCE))
    bpy.context.active_object.data.materials.append(tile)
    bpy.context.active_object.color = tile.diffuse_color
    bpy.context.active_object.name = "Preview_Tile_1m"


def setup_render(width, height):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "OBJECT"
    scene.display.shading.background_type = "VIEWPORT"
    scene.display.shading.background_color = (0.62, 0.72, 0.8)
    scene.render.resolution_x, scene.render.resolution_y = width, height
    scene.render.film_transparent = False
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"


def place_camera(camera, location, target, orthographic_scale=None):
    camera.location = location
    direction = Vector(target) - Vector(location)
    camera.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    if orthographic_scale:
        camera.data.type = "ORTHO"
        camera.data.ortho_scale = orthographic_scale
    else:
        camera.data.type = "PERSP"
        camera.data.angle = math.radians(90.0)  # the game's 90 degree horizontal field of view


def render_frames(preview_dir, key, impact_seconds):
    import numpy

    os.makedirs(preview_dir, exist_ok=True)
    scene = bpy.context.scene
    setup_render(360, 360)
    camera_data = bpy.data.cameras.new("Cam")
    camera = bpy.data.objects.new("Cam", camera_data)
    scene.collection.objects.link(camera)
    scene.camera = camera
    seconds = sorted({0.0, 0.10, 0.18, 0.24, impact_seconds, 0.40, 0.50})
    views = {
        "side": ((-4.0, -0.5, 1.2), (0.0, -0.5, 1.2), 3.2),
        "front": ((0.0, -4.5, 1.2), (0.0, 0.0, 1.2), 3.2),
    }
    for view_name, (location, target, scale) in views.items():
        place_camera(camera, location, target, orthographic_scale=scale)
        tiles = []
        for t in seconds:
            scene.frame_set(round(t * FPS))
            path = os.path.join(preview_dir, "_tile.png")
            scene.render.filepath = path
            bpy.ops.render.render(write_still=True)
            image = bpy.data.images.load(path, check_existing=False)
            pixels = numpy.array(image.pixels[:], dtype=numpy.float32).reshape(image.size[1], image.size[0], 4)
            bpy.data.images.remove(image)
            tiles.append(pixels)
        sheet = numpy.concatenate(tiles, axis=1)
        out = bpy.data.images.new("sheet_" + view_name, width=sheet.shape[1], height=sheet.shape[0])
        out.pixels = sheet.ravel().tolist()
        out.filepath_raw = os.path.join(preview_dir, f"{key}_{view_name}.png")
        out.file_format = "PNG"
        out.save()
    # The game camera: 4 m from the centre, 30 degrees down, 90 degree horizontal field of view, at the wind-up
    # and at the impact.
    setup_render(960, 540)
    centre = FORWARD * 0.4 + Vector((0.0, 0.0, 0.9))
    elevation = math.radians(30.0)
    camera.location = centre - FORWARD * (4.0 * math.cos(elevation)) + Vector((0.0, 0.0, 4.0 * math.sin(elevation)))
    camera.rotation_euler = (centre - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "PERSP"
    camera.data.angle = math.radians(90.0)
    for name, t in ((f"{key}_game_camera_0.18s.png", 0.18), (f"{key}_game_camera.png", impact_seconds)):
        scene.frame_set(round(t * FPS))
        scene.render.filepath = os.path.join(preview_dir, name)
        bpy.ops.render.render(write_still=True)
    os.remove(os.path.join(preview_dir, "_tile.png"))
    print(f"[preview] wrote {preview_dir}/{key}_*.png")


def run_action(key, action, args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # The exported armature is built in centimetres (the units the file is read in: the exporter's own unit
    # scale only lands on the armature node, which Unreal ignores for an animation), the preview one in metres.
    export_armature, _ = build_armature(scale=100.0)
    key_swing(export_armature, action)
    export_animation(export_armature, args.export_dir, action["name"])
    bpy.data.objects.remove(export_armature)
    armature, heads = build_armature()
    key_swing(armature, action)
    materials = {
        "body": make_material("Body", (0.55, 0.62, 0.66, 1)),
        "right": make_material("Right", (0.80, 0.55, 0.30, 1)),
    }
    wood = make_material("Wood", (0.45, 0.3, 0.15, 1))
    metal = make_material("Metal", (0.7, 0.7, 0.72, 1))
    can = make_material("Can", (0.18, 0.5, 0.48, 1))
    plant = make_material("Plant", (0.3, 0.6, 0.2, 1))
    build_stage()
    bpy.context.scene.frame_set(0)
    build_figure(armature, heads, materials)
    if action["prop"] == "hoe":
        build_hoe(armature, action["frame"], wood, metal)
    elif action["prop"] == "can":
        build_can(armature, can, metal)
    contact = check_impact(key, armature, action)
    if key == "Harvest":
        build_stalk(contact, plant)
    if args.preview_dir:
        render_frames(args.preview_dir, key.lower(), action["impact"])
    if args.save_blend:
        bpy.ops.wm.save_as_mainfile(filepath=args.save_blend)


def main():
    args = parse_args()
    for key in args.action or ACTIONS:
        run_action(key, ACTIONS[key], args)


main()
