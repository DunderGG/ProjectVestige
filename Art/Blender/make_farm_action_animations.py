# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds the farm action animations (Docs/Systems/15-EffectsAndFeedback.md, "The farm action feedback", *Animation*)
on the template mannequin's skeleton and exports one animation-only FBX each (the armature and its keys, no mesh)
into Art/Export: AS_Farm_Till (the pilot), AS_Farm_Plant, AS_Farm_Water and AS_Farm_Harvest (also played by the
bare hand clearing a withered crop). Every action is one entry of the ACTIONS table below: its keyed poses, its
prop, where its impact lands in time and what has to touch what at that moment. Till is made another way (TILL_KEYS):
a key says where the hoe is, and both arms are solved to it on every frame.

Run (from the project folder; Blender 5.x is tested):
    blender --background --factory-startup --python-exit-code 1 --python Art/Blender/make_farm_action_animations.py
    blender --background --factory-startup --python Art/Blender/make_farm_action_animations.py -- --preview-dir Saved/AgentWork/<slug>
Options after "--": --action Till|Plant|Water|Harvest (repeatable; default all), --export-dir DIR (default
Art/Export), --preview-dir DIR (a contact sheet of each action from the side and from the front, and the game
camera view at 0.18 s and at the impact, into DIR, keep it inside Saved/; for Till the sheets show every second
frame, the game camera's too), --save-blend PATH (the last action), --probe (report a failed check and go on).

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
tile and a crop grasped by its top; the hoe's blade reaches the soil because of the 0.95 m of hoe ahead of the hand.

The till swing holds the real hoe (Art/Export/SM_Hoe.fbx) in hand_r at the offset the farmer Blueprint's HeldTool
has: the right arm is solved to put the hoe where the key says, the forearm taking the hand's turn so the wrist only
bends, and the left arm to hold the handle at SOCKET_LeftHand, easing in from and back out to the idle pose. It fails
unless the left palm stays on the handle from 0.14 to 0.40 s, the blade's edge meets the soil at the impact, 0.7 to
1.0 m in front and near the centre line, cutting down, the hoe clears the body's capsules and no wrist bends too far.
The other previews and measurements use a stand-in: simple capsules on the bones, a small watering can (the real
SM_WateringCan's size, its grip at the hand) held in hand_r, and for the harvest a stalk to grasp. The pose is judged
by where the contact point is at the impact frame: the script prints its height above the soil and fails unless the
impact frame is the lowest of the action, near the soil as the action says, and over the tile in front of the farmer;
the water action must also have the spout pointing down at the impact. The props and the figure are never exported.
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

# Till is not a table of bone angles: it is where the hoe is, and the arms are solved from it (see "The till swing").
# Per key time (seconds): "hoe" is the right palm (metres in front of the farmer, to his right and above the soil)
# and the handle (degrees turned to his left, below the horizontal toward the blade, and rolled about itself);
# "lean", "turn" and "side" are the whole spine's degrees forward, to the left and toward the right; "neck" its pitch;
# "clavicle_l" and "clavicle_r" are (yaw, roll) in degrees. The first and last keys are the idle pose.
TILL_KEYS = {
    0.18: {"hoe": (0.09, 0.18, 0.99, 25.0, -54.0, -4.0), "lean": -4.0, "turn": -1.0, "side": 0.5, "neck": 2.0,
           "clavicle_r": (-1.0, 0.0), "clavicle_l": (-3.0, 2.0)},
    0.32: {"hoe": (0.157, 0.250, 0.821, 26.0, 43.2, -16.0), "lean": 52.0, "turn": -24.0, "side": -17.0, "neck": -21.0,
           "clavicle_r": (16.0, -18.0), "clavicle_l": (-23.0, -15.0)},
    0.40: {"hoe": (0.135, 0.250, 0.824, 26.0, 42.8, -16.0), "lean": 51.0, "turn": -23.0, "side": -17.0, "neck": -20.0,
           "clavicle_r": (16.0, -18.0), "clavicle_l": (-23.0, -15.0)},
}
TILL_HOLD = (0.18, 0.20)                # the wind-up pose is held: anticipation
TILL_STRIKE = 0.20                      # the strike starts here and accelerates into the soil:
TILL_STRIKE_POWER = 1.8                 # its progress is this power of its time
TILL_STRIKE_YAW = 14.0                  # degrees the handle straightens mid strike, so the blade stays in front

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


anticipate(PLANT_SWING, 0.18, 0.20)
anticipate(WATER_SWING, 0.16, 0.18)
anticipate(HARVEST_SWING, 0.18, 0.20)

# prop: what the right hand holds in the previews. contact: the point that meets the soil (or, for the water,
# pours onto it) at the impact. max_height: how far above the soil it may be at the impact, in metres.
ACTIONS = {
    "Till": {"swing": None, "impact": 0.32, "prop": "hoe", "contact": "blade", "max_height": 0.015},
    "Plant": {"swing": PLANT_SWING, "impact": 0.32, "prop": None, "contact": "fingertips", "max_height": 0.60},
    "Water": {"swing": WATER_SWING, "impact": 0.32, "prop": "can", "contact": "rose", "max_height": 0.80},
    "Harvest": {"swing": HARVEST_SWING, "impact": 0.30, "prop": None, "contact": "fingertips", "max_height": 0.60},
}
for _name, _action in ACTIONS.items():
    _action["name"] = "AS_Farm_" + _name
    _action["frame"] = round(_action["impact"] * FPS)
    assert abs(_action["frame"] / FPS - _action["impact"]) < 1e-9 and _action["impact"] in (_action["swing"] or TILL_KEYS)
    assert 0.28 <= _action["impact"] <= 0.35

HOE_PATH = os.path.join(ROOT, "Art", "Export", "SM_Hoe.fbx")
# A copy of HeldTool's relative location on BP_PlayerCharacter (cm on hand_r; its pitch 90 and yaw 180 are MESH_IN_HAND).
# Nothing reads the Blueprint from here: a change to HeldTool there needs these changed and a new till export.
HELD_OFFSET = (-8.0, 2.0, -1.0)
CAN_UPRIGHT_SECONDS = 0.16           # the watering can is held upright at the wind-up key
CAN_SPOUT_ANGLE = 50.0               # degrees the spout rises above the horizontal on the real can
CAN_POUR_ELEVATION = -20.0           # the spout has to point at least this far below the horizontal at the impact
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


# ----------------------------------------------------------------------------------------------------------
# The till swing: the hoe moves, the arms follow it
# ----------------------------------------------------------------------------------------------------------
# The hoe is rigid in the right hand (HeldTool's offset), so a key says where the hoe is and the right arm is solved
# to put it there; the left arm is then solved to the handle's SOCKET_LeftHand. Everything here is in armature space
# (the farmer faces FORWARD) and in Blender's bone frames, where a point (x, y, z) cm in an Unreal hand bone is
# (y, x, z) / 100.

UP = Vector((0.0, 0.0, 1.0))
LEFT = UP.cross(FORWARD)
PALM = {
    "r": Vector((HELD_OFFSET[1], HELD_OFFSET[0], HELD_OFFSET[2])) * 0.01,    # where the hoe's pivot sits
    "l": Vector((-HELD_OFFSET[1], -HELD_OFFSET[0], -HELD_OFFSET[2])) * 0.01,  # the left hand is its mirror
}
# The hoe's own axes (handle, left, up) in the right hand bone: its +X is the hand's +Z, its +Z the hand's +X.
MESH_IN_HAND = Matrix(((0.0, 1.0, 0.0), (0.0, 0.0, 1.0), (1.0, 0.0, 0.0)))
LEFT_HANDLE_IN_HAND = Vector((0.0, 0.0, -1.0))   # the way to the blade, through the left fist
SPINE = ("spine_01", "spine_02", "spine_03", "spine_04")
SPINE_SHARE = (0.23, 0.27, 0.27, 0.23)
ARM_WEIGHT_IN, ARM_WEIGHT_OUT = (0.0, 0.12), (0.42, 0.50)    # seconds: the solved arms ease in from the idle pose
SWIVELS = 72                                     # elbow positions tried round the shoulder to wrist line
HAND_ROLLS = 48                                  # left hand turns tried round the handle
PER_SWIVEL = 4                                   # the best hand turns kept per elbow position for the path
LEFT_GRIP_TILTS = (0.0, -20.0, 20.0)             # degrees the handle may lie slanted across the left fist
FOREARM_TWIST_LIMIT = math.radians(95.0)


def smooth(t):
    return t * t * (3.0 - 2.0 * t)


def swing_twist(rotation, axis):
    """The angle of the part of the rotation that turns about the axis."""
    q = rotation.to_quaternion()
    angle = 2.0 * math.atan2(Vector((q.x, q.y, q.z)).dot(axis), q.w)
    return (angle + math.pi) % (2.0 * math.pi) - math.pi


def frame_of(direction, hinge):
    """A rotation whose columns are the direction, the hinge made square to it, and their cross product."""
    x = direction.normalized()
    y = (hinge - x * hinge.dot(x)).normalized()
    return Matrix((x, y, x.cross(y))).transposed()


class Rig:
    """Forward kinematics of the armature's idle pose with rotations applied to bones."""

    def __init__(self, armature):
        bones = armature.data.bones
        self.parent = {b.name: b.parent.name if b.parent else None for b in bones}
        self.local = {b.name: (b.parent.matrix_local.inverted() @ b.matrix_local) if b.parent else b.matrix_local.copy()
                      for b in bones}
        self.rest = {b.name: b.matrix_local.to_3x3() for b in bones}

    def world(self, name, basis, cache):
        if name not in cache:
            parent = self.parent[name]
            matrix = self.local[name] if parent is None else self.world(parent, basis, cache) @ self.local[name]
            if name in basis:
                matrix = matrix @ basis[name].to_matrix().to_4x4()
            cache[name] = matrix
        return cache[name]

    def head(self, name, basis, cache):
        return self.world(name, basis, cache).translation.copy()

    def model_delta(self, name, pitch, yaw, roll):
        """The bone's rotation for a turn in the farmer's own axes, applied down the chain (as key_swing does)."""
        delta = (Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(pitch), 3, "Y")
                 @ Matrix.Rotation(math.radians(roll), 3, "X"))
        rest = self.rest[name]
        return (rest.inverted() @ FACING @ delta @ FACING.inverted() @ rest).to_quaternion()


def body_basis(rig, key):
    basis = {}
    for bone, share in zip(SPINE, SPINE_SHARE):
        basis[bone] = rig.model_delta(bone, key["lean"] * share, key["turn"] * share, key["side"] * share)
    basis["neck_01"] = rig.model_delta("neck_01", key["neck"], -0.5 * key["turn"], 0.0)
    for side in "rl":
        yaw, roll = key["clavicle_" + side]
        basis["clavicle_" + side] = rig.model_delta("clavicle_" + side, 0.0, yaw, roll)
    return basis


def hoe_rotation(yaw, pitch, roll):
    """The hoe's axes (handle, left, up) for the handle's angles in degrees."""
    turn = (Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(pitch), 3, "Y")
            @ Matrix.Rotation(math.radians(roll), 3, "X"))
    return Matrix((FORWARD, LEFT, UP)).transposed() @ turn


def character_point(forward, right, height):
    return FORWARD * forward - LEFT * right + UP * height


class Arm:
    """One arm's two bone solve. The elbow only bends the way it is bent in the idle pose."""

    def __init__(self, rig, side):
        self.rig, self.side = rig, side
        self.upper, self.lower, self.hand = ("upperarm_" + side, "lowerarm_" + side, "hand_" + side)
        lower, hand = rig.local[self.lower], rig.local[self.hand]
        self.a, self.b = lower.translation.length, hand.translation.length
        self.d_upper = lower.translation.normalized()
        self.d_lower = hand.translation.normalized()
        self.rest_upper = rig.local[self.upper].to_3x3()
        self.rest_lower = lower.to_3x3()
        self.rest_hand = hand.to_3x3()
        idle_forearm = self.rest_lower @ self.d_lower
        self.hinge = self.d_upper.cross(idle_forearm).normalized()
        self.idle_bend = self.d_upper.angle(idle_forearm)
        self.outward = LEFT if side == "l" else -LEFT

    def solve(self, clavicle, shoulder, wrist, hand_world, swivel):
        """The arm's local rotations with the wrist at the point and the elbow at the swivel angle round the line."""
        line = wrist - shoulder
        distance = line.length
        reach = min(max(distance, abs(self.a - self.b) + 1e-3), self.a + self.b - 1e-3)
        n = line.normalized()
        first = (-UP - n * (-UP).dot(n)).normalized()         # swivel 0 is the elbow straight down
        second = n.cross(first)
        if self.side == "l":
            second = -second                                  # positive swivel is outward on both arms
        alpha = math.acos(max(-1.0, min(1.0, (self.a ** 2 + reach ** 2 - self.b ** 2) / (2.0 * self.a * reach))))
        upper_dir = n * math.cos(alpha) + (first * math.cos(swivel) + second * math.sin(swivel)) * math.sin(alpha)
        elbow = shoulder + upper_dir * self.a
        lower_dir = (shoulder + n * reach - elbow).normalized()
        bend = upper_dir.angle(lower_dir)
        world_upper = frame_of(upper_dir, upper_dir.cross(lower_dir)) @ frame_of(self.d_upper, self.hinge).inverted()
        hinged = world_upper @ Matrix.Rotation(bend - self.idle_bend, 3, self.hinge) @ self.rest_lower
        # The forearm takes the hand's turn about itself, so the wrist only has to bend.
        deviation = hinged.inverted() @ hand_world @ self.rest_hand.inverted()
        twist = max(-FOREARM_TWIST_LIMIT, min(FOREARM_TWIST_LIMIT, swing_twist(deviation, self.d_lower)))
        world_lower = hinged @ Matrix.Rotation(twist, 3, self.d_lower)
        local_hand = world_lower.inverted() @ hand_world
        wrist_angle = (local_hand @ self.rest_hand.inverted()).to_quaternion().angle
        wrist_angle = min(wrist_angle, 2.0 * math.pi - wrist_angle)
        local_upper = (clavicle @ self.rest_upper).inverted() @ world_upper
        basis = {
            self.upper: local_upper.to_quaternion(),
            self.lower: (self.rest_lower.inverted() @ world_upper.inverted() @ world_lower).to_quaternion(),
            self.hand: (self.rest_hand.inverted() @ local_hand).to_quaternion(),
        }
        return {
            "basis": basis, "elbow": elbow, "wrist": wrist_angle, "bend": bend, "twist": twist,
            "upper_twist": swing_twist(self.rest_upper.inverted() @ local_upper, self.d_upper),
            "short": max(0.0, distance - (self.a + self.b - 1e-3)),
        }

    def cost(self, solved, shoulder, chest):
        """How unnatural a solve is: a bent wrist, a wrung forearm or shoulder, an elbow that isn't down and out."""
        over = lambda angle, free: max(0.0, math.degrees(abs(angle)) - free)
        cost = 0.3 * over(solved["wrist"], 22.0) ** 2 + 0.05 * math.degrees(solved["wrist"])
        cost += 0.15 * over(solved["twist"], 55.0) ** 2 + 0.1 * over(solved["upper_twist"], 60.0) ** 2
        cost += 2e5 * solved["short"] ** 2
        elbow = solved["elbow"]
        direction = (elbow - shoulder).normalized()
        liked = (-UP + self.outward * 0.55 - FORWARD * 0.15).normalized()
        cost += 25.0 * (1.0 - direction.dot(liked))
        cost += 4000.0 * max(0.0, 0.17 - (elbow - chest).xy.length) ** 2 / 0.01
        return cost


def right_candidates(rig, arm, basis, cache, key):
    """Every elbow position for the right arm with the hoe where the key has it: [(cost, solve)]."""
    forward, right, height, yaw, pitch, roll = key["hoe"]
    hand_world = hoe_rotation(yaw, pitch, roll) @ MESH_IN_HAND.inverted()
    wrist = character_point(forward, right, height) - hand_world @ PALM["r"]
    return arm_candidates(rig, arm, basis, cache, lambda roll_step: (wrist, hand_world), 1)


def left_candidates(rig, arm, basis, cache, target, handle):
    """Every elbow position and hand turn for the left hand round the handle at the target."""
    base = LEFT_HANDLE_IN_HAND.rotation_difference(handle).to_matrix()

    def hand_at(step):
        tilt, roll = divmod(step, HAND_ROLLS)
        hand_world = (Matrix.Rotation(2.0 * math.pi * roll / HAND_ROLLS, 3, handle) @ base
                      @ Matrix.Rotation(math.radians(LEFT_GRIP_TILTS[tilt]), 3, "Y"))
        return target - hand_world @ PALM["l"], hand_world

    return arm_candidates(rig, arm, basis, cache, hand_at, HAND_ROLLS * len(LEFT_GRIP_TILTS))


def arm_candidates(rig, arm, basis, cache, hand_at, rolls):
    side = arm.side
    clavicle = rig.world("clavicle_" + side, basis, cache).to_3x3()
    shoulder = rig.head(arm.upper, basis, cache)
    chest = rig.head("spine_04", basis, cache)
    candidates = []
    hands = [hand_at(step) for step in range(rolls)]
    for index in range(SWIVELS):
        swivel = 2.0 * math.pi * index / SWIVELS - math.pi
        solves = []
        for wrist, hand_world in hands:
            solved = arm.solve(clavicle, shoulder, wrist, hand_world, swivel)
            solves.append((arm.cost(solved, shoulder, chest), solved))
        solves.sort(key=lambda s: s[0])
        candidates.extend(solves[:PER_SWIVEL])
    return candidates


def turn_between(first, second):
    """Degrees from one solve's arm to the other's, each bone's squared and summed."""
    total = 0.0
    for bone, rotation in first["basis"].items():
        angle = rotation.rotation_difference(second["basis"][bone]).angle
        total += math.degrees(min(angle, 2.0 * math.pi - angle)) ** 2
    return total


def smooth_path(frames, weight=0.04):
    """Picks one candidate per frame: cheap poses whose arm doesn't jump from frame to frame."""
    total = [c[0] for c in frames[0]]
    back = []
    for previous, candidates in zip(frames, frames[1:]):
        cheapest = sorted(range(len(total)), key=total.__getitem__)
        choices, costs = [], []
        for cost, solved in candidates:
            best, best_total = None, math.inf
            for i in cheapest:
                if total[i] >= best_total:      # no later one can be cheaper: a turn only adds
                    break
                reached = total[i] + weight * turn_between(previous[i][1], solved)
                if reached < best_total:
                    best, best_total = i, reached
            choices.append(best)
            costs.append(cost + best_total)
        back.append(choices)
        total = costs
    index = min(range(len(total)), key=total.__getitem__)
    picked = [index]
    for choices in reversed(back):
        picked.append(choices[picked[-1]])
    picked.reverse()
    return [frames[f][i][1] for f, i in enumerate(picked)]


def idle_key(rig):
    """The key of the idle pose: the hoe where the idle hand holds it."""
    hand = rig.world("hand_r", {}, {})
    mesh = hand.to_3x3() @ MESH_IN_HAND
    palm = hand @ PALM["r"]
    handle = mesh.col[0]
    yaw = math.atan2(handle.dot(LEFT), handle.dot(FORWARD))
    pitch = -math.asin(handle.z)
    level = hoe_rotation(math.degrees(yaw), math.degrees(pitch), 0.0).inverted() @ mesh
    roll = math.atan2(level[2][1], level[1][1])
    return {"hoe": (palm.dot(FORWARD), -palm.dot(LEFT), palm.z, math.degrees(yaw), math.degrees(pitch),
                    math.degrees(roll)),
            "lean": 0.0, "turn": 0.0, "side": 0.0, "neck": 0.0, "clavicle_r": (0.0, 0.0), "clavicle_l": (0.0, 0.0)}


def mix_keys(first, second, t):
    mixed = {}
    for name, value in first.items():
        other = second[name]
        if isinstance(value, tuple):
            mixed[name] = tuple(a + (b - a) * t for a, b in zip(value, other))
        else:
            mixed[name] = value + (other - value) * t
    return mixed


def till_keys(rig):
    keys = dict(TILL_KEYS)
    keys[0.0] = keys[USE_SECONDS] = idle_key(rig)
    keys[TILL_HOLD[1]] = keys[TILL_HOLD[0]]
    return keys


def key_at(keys, seconds):
    times = sorted(keys)
    for start, end in zip(times, times[1:]):
        if seconds <= end + 1e-9:
            t = (seconds - start) / (end - start)
            if start != TILL_STRIKE:
                return mix_keys(keys[start], keys[end], smooth(t))
            progress = max(0.0, t) ** TILL_STRIKE_POWER
            key = mix_keys(keys[start], keys[end], progress)
            forward, right, height, yaw, pitch, roll = key["hoe"]
            yaw -= TILL_STRIKE_YAW * math.sin(math.pi * progress)
            key["hoe"] = (forward, right, height, yaw, pitch, roll)
            return key
    return keys[times[-1]]


def arm_weight(seconds):
    rise = (seconds - ARM_WEIGHT_IN[0]) / (ARM_WEIGHT_IN[1] - ARM_WEIGHT_IN[0])
    fall = (ARM_WEIGHT_OUT[1] - seconds) / (ARM_WEIGHT_OUT[1] - ARM_WEIGHT_OUT[0])
    return smooth(max(0.0, min(1.0, rise, fall)))


def solve_till(armature):
    """The rotation of every keyed bone at every frame. The armature has to be in metres: TILL_KEYS, the palms and the
    hoe are."""
    if armature.data.bones["head"].head_local.z > 3.0:
        raise RuntimeError("the till swing is solved on an armature in metres, then keyed on any other")
    rig = Rig(armature)
    keys = till_keys(rig)
    arms = {side: Arm(rig, side) for side in "rl"}
    frames = [key_at(keys, frame / FPS) for frame in range(LAST_FRAME + 1)]
    weights = [arm_weight(frame / FPS) for frame in range(LAST_FRAME + 1)]
    poses = [body_basis(rig, key) for key in frames]
    identity = Quaternion()
    right = smooth_path([right_candidates(rig, arms["r"], pose, {}, key) for pose, key in zip(poses, frames)])
    for pose, solved, weight in zip(poses, right, weights):
        for bone, rotation in solved["basis"].items():
            pose[bone] = identity.slerp(rotation.normalized(), weight)
    # The left hand goes to where the handle really is, the right arm's easing included.
    socket = hoe_data()[1]
    candidates = []
    for pose in poses:
        cache = {}
        hand = rig.world("hand_r", pose, cache)
        mesh = hand.to_3x3() @ MESH_IN_HAND
        target = hand @ PALM["r"] + mesh @ socket
        candidates.append(left_candidates(rig, arms["l"], pose, cache, target, mesh.col[0].copy()))
    for pose, solved, weight in zip(poses, smooth_path(candidates), weights):
        for bone, rotation in solved["basis"].items():
            pose[bone] = identity.slerp(rotation.normalized(), weight)
    return rig, poses


def hoe_data():
    """(mesh object, SOCKET_LeftHand in the mesh's own axes) of the real hoe, imported from its export once."""
    hoe = bpy.data.objects.get("SM_Hoe")
    if hoe is None:
        selected = list(bpy.context.selected_objects)
        active = bpy.context.view_layer.objects.active
        bpy.ops.import_scene.fbx(filepath=HOE_PATH)
        bpy.context.view_layer.update()
        hoe = bpy.data.objects["SM_Hoe"]
        for empty in [o for o in bpy.context.scene.objects if o.parent is hoe]:
            if empty.name.startswith("SOCKET_LeftHand"):
                hoe["left_hand"] = list(hoe.matrix_world.inverted() @ empty.matrix_world.translation)
            bpy.data.objects.remove(empty)
        hoe.data.transform(hoe.matrix_world)
        hoe.matrix_world = Matrix.Identity(4)
        bpy.ops.object.select_all(action="DESELECT")
        for obj in selected:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = active
    return hoe, Vector(hoe["left_hand"])


def key_till(armature, action, poses):
    """Keys the solved till swing on every frame. The poses are rotations, so they fit an armature of any scale."""
    scene = bpy.context.scene
    scene.render.fps = FPS                  # set here: importing the hoe's FBX sets the scene's frame rate
    scene.frame_start, scene.frame_end = 0, LAST_FRAME
    for pose_bone in armature.pose.bones:
        pose_bone.rotation_mode = "QUATERNION"
    for bone in poses[0]:
        previous = None
        for frame, pose in enumerate(poses):
            rotation = pose[bone].copy()
            if previous:
                rotation.make_compatible(previous)
            previous = rotation
            armature.pose.bones[bone].rotation_quaternion = rotation
            armature.pose.bones[bone].keyframe_insert("rotation_quaternion", frame=frame)
    armature.animation_data.action.name = action["name"]


def build_hoe(armature, hoe, material_wood, material_metal):
    """Puts the real hoe in the right hand at HeldTool's offset, coloured by wood and metal for the previews."""
    bpy.context.scene.frame_set(0)
    hoe.data.materials.clear()
    hoe.data.materials.append(material_wood)
    hoe.data.materials.append(material_metal)
    for polygon in hoe.data.polygons:
        polygon.material_index = 1 if polygon.center.x > 0.79 else 0
    hand = armature.matrix_world @ armature.pose.bones["hand_r"].matrix
    mesh = hand.to_3x3() @ MESH_IN_HAND
    attach_to_bone(hoe, armature, "hand_r", Matrix.Translation(hand @ PALM["r"]) @ mesh.to_4x4())


# ----------------------------------------------------------------------------------------------------------
# The till swing's checks
# ----------------------------------------------------------------------------------------------------------

HANDS_ON_SECONDS = (0.14, 0.40)          # both hands are on the handle
LEFT_HAND_LIMIT = 0.03                   # metres from the left palm to SOCKET_LeftHand then
SIDEWAYS_LIMIT = 0.10                    # metres off the centre line the blade may be at the impact
EDGE_DISTANCE = (0.70, 1.00)             # metres in front of the farmer the blade lands
EDGE_HEIGHT = 0.015                      # metres above or below the soil
WRIST_LIMIT = 35.0                       # degrees from the idle hand: the hoe's fixed grip with its head down takes 25
                                         # to 33 whatever the pose, so this catches a swing that asks for more
EDGE_MIDDLE = Vector((0.978, 0.0, -0.187))   # the middle of the cutting edge, in the hoe's own axes
HOE_RADIUS = 0.021
# (bone, the bone its capsule ends at, radius): what the hoe mustn't pass through.
BODY = (("pelvis", "spine_02", 0.13), ("spine_02", "spine_04", 0.13), ("spine_04", "neck_01", 0.12),
        ("neck_01", "head", 0.06), ("thigh_r", "calf_r", 0.10), ("calf_r", "foot_r", 0.055),
        ("thigh_l", "calf_l", 0.10), ("calf_l", "foot_l", 0.055))


def segment_distance(point, start, end):
    line = end - start
    t = max(0.0, min(1.0, (point - start).dot(line) / line.length_squared))
    return (point - start - line * t).length


def till_frame(armature, hoe):
    """The measurements of the posed armature: a dictionary of the numbers the checks and the report use."""
    bones = armature.pose.bones
    right = bones["hand_r"].matrix
    mesh = right.to_3x3() @ MESH_IN_HAND
    grip = right @ PALM["r"]
    place = lambda co: grip + mesh @ co
    edge = place(EDGE_MIDDLE)
    socket = place(hoe_data()[1])
    points = [place(Vector((-0.30 + 0.05 * i, 0.0, 0.0))) for i in range(27)]
    points += [place(v.co) for v in hoe.data.vertices if v.co.x > 0.85][::4]
    head_top = bones["head"].head + (bones["head"].head - bones["neck_01"].head).normalized() * 0.09
    capsules = [(bones[a].head, bones[b].head, r) for a, b, r in BODY] + [(bones["head"].head, head_top, 0.11)]
    clearance = min(segment_distance(p, a, b) - r - HOE_RADIUS for p in points for a, b, r in capsules)
    result = {
        "edge_z": min(place(v.co).z for v in hoe.data.vertices), "edge_forward": edge.dot(FORWARD),
        "edge_right": -edge.dot(LEFT), "left": (bones["hand_l"].matrix @ PALM["l"] - socket).length,
        "clearance": clearance,
        "lean": math.degrees((bones["neck_01"].head - bones["spine_01"].head).angle(UP)),
    }
    for side in "rl":
        local = armature.data.bones["lowerarm_" + side].matrix_local.inverted() @ armature.data.bones["hand_" + side].matrix_local
        now = bones["lowerarm_" + side].matrix.inverted() @ bones["hand_" + side].matrix
        angle = (now.to_3x3() @ local.to_3x3().inverted()).to_quaternion().angle
        result["wrist_" + side] = math.degrees(min(angle, 2.0 * math.pi - angle))
        upper = bones["lowerarm_" + side].head - bones["upperarm_" + side].head
        lower = bones["hand_" + side].head - bones["lowerarm_" + side].head
        result["elbow_" + side] = math.degrees(upper.angle(lower))
    return result


def till_measurements(armature, hoe):
    rows = []
    for frame in range(LAST_FRAME + 1):
        bpy.context.scene.frame_set(frame)
        rows.append(till_frame(armature, hoe))
    return rows


def check_till(armature, hoe):
    rows = till_measurements(armature, hoe)
    for frame, row in enumerate(rows):
        print(f"[till] {frame / FPS:.2f} s: edge z {row['edge_z']:+.3f} forward {row['edge_forward']:.3f} right "
              f"{row['edge_right']:+.3f}, left hand {row['left']:.3f} m, wrists {row['wrist_r']:.0f}/{row['wrist_l']:.0f}, "
              f"elbows {row['elbow_r']:.0f}/{row['elbow_l']:.0f}, clearance {row['clearance']:+.3f}, "
              f"lean {row['lean']:.0f}")
    impact = round(ACTIONS["Till"]["impact"] * FPS)
    hit = rows[impact]
    held = [r for f, r in enumerate(rows) if HANDS_ON_SECONDS[0] - 1e-9 <= f / FPS <= HANDS_ON_SECONDS[1] + 1e-9]
    worst_left = max(r["left"] for r in held)
    worst_clearance = min(r["clearance"] for r in rows)
    worst_wrist = max(max(r["wrist_r"], r["wrist_l"]) for r in rows)
    before = rows[impact - 1]
    if worst_left > LEFT_HAND_LIMIT:
        refuse(f"Till: the left hand is {worst_left:.3f} m from the handle (at most {LEFT_HAND_LIMIT})")
    if abs(hit["edge_z"]) > EDGE_HEIGHT:
        refuse(f"Till: the blade is {hit['edge_z']:+.3f} m from the soil at the impact")
    if not EDGE_DISTANCE[0] <= hit["edge_forward"] <= EDGE_DISTANCE[1]:
        refuse(f"Till: the blade lands {hit['edge_forward']:.2f} m in front, not {EDGE_DISTANCE}")
    if abs(hit["edge_right"]) > SIDEWAYS_LIMIT:
        refuse(f"Till: the blade lands {hit['edge_right']:+.3f} m off the centre line")
    if not (before["edge_z"] > hit["edge_z"] and before["edge_forward"] >= hit["edge_forward"] - 0.05):
        refuse("Till: the blade isn't cutting down (and toward the farmer) into the impact")
    if worst_clearance < 0.0:
        refuse(f"Till: the hoe passes {-worst_clearance:.3f} m into the body")
    if worst_wrist > WRIST_LIMIT:
        refuse(f"Till: a wrist turns {worst_wrist:.0f} degrees from the idle hand (at most {WRIST_LIMIT})")
    print(f"[check] Till: blade {hit['edge_z']:+.3f} m at {hit['edge_forward']:.2f} m, {hit['edge_right']:+.3f} m right; "
          f"left hand at most {worst_left:.3f} m while held; clearance at least {worst_clearance:+.3f} m; "
          f"wrists at most {worst_wrist:.0f} degrees; spine leans {hit['lean']:.0f} degrees from upright at the impact")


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
    if bpy.context.scene.render.fps != FPS:
        raise RuntimeError(f"the scene is at {bpy.context.scene.render.fps} fps, not {FPS}: the file would play slow")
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
        hoe = bpy.data.objects["SM_Hoe"]
        return min((hoe.matrix_world @ v.co for v in hoe.data.vertices), key=lambda p: p.z)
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
    scene.display.shading.color_type = "MATERIAL"
    scene.world = scene.world or bpy.data.worlds.new("Sky")
    scene.world.color = (0.35, 0.47, 0.6)
    scene.display.shading.background_type = "WORLD"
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


def contact_sheet(numpy, preview_dir, name, seconds, columns):
    """Renders the scene's camera at each time and lays the pictures out left to right, top to bottom."""
    scene = bpy.context.scene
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
    tiles += [numpy.ones_like(tiles[0])] * (-len(tiles) % columns)
    rows = [numpy.concatenate(tiles[i:i + columns], axis=1) for i in range(0, len(tiles), columns)]
    sheet = numpy.concatenate(rows[::-1], axis=0)     # image rows run bottom up
    out = bpy.data.images.new("sheet_" + name, width=sheet.shape[1], height=sheet.shape[0])
    out.pixels = sheet.ravel().tolist()
    out.filepath_raw = os.path.join(preview_dir, name)
    out.file_format = "PNG"
    out.save()


def render_frames(preview_dir, key, impact_seconds):
    import numpy

    os.makedirs(preview_dir, exist_ok=True)
    scene = bpy.context.scene
    every_second = key == "till"
    setup_render(*((480, 480) if every_second else (360, 360)))
    camera_data = bpy.data.cameras.new("Cam")
    camera = bpy.data.objects.new("Cam", camera_data)
    scene.collection.objects.link(camera)
    scene.camera = camera
    seconds = ([frame / FPS for frame in range(0, LAST_FRAME + 1, 2)] + [0.50] * (LAST_FRAME % 2) if every_second
               else sorted({0.0, 0.10, 0.18, 0.24, impact_seconds, 0.40, 0.50}))
    columns = 7 if every_second else len(seconds)
    views = {
        "side": ((-4.0, -0.5, 1.1), (0.0, -0.5, 1.1), 2.6 if every_second else 3.2),
        "front": ((0.0, -4.5, 1.1), (0.0, 0.0, 1.1), 2.6 if every_second else 3.2),
    }
    for view_name, (location, target, scale) in views.items():
        place_camera(camera, location, target, orthographic_scale=scale)
        contact_sheet(numpy, preview_dir, f"{key}_{view_name}.png", seconds, columns)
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
    if every_second:
        setup_render(480, 270)
        contact_sheet(numpy, preview_dir, f"{key}_game_camera_frames.png", seconds, 4)
    os.remove(os.path.join(preview_dir, "_tile.png"))
    print(f"[preview] wrote {preview_dir}/{key}_*.png")


def remove_armature(armature):
    """Removes the object and its data, so the next armature gets the name "Armature" again."""
    data = armature.data
    bpy.data.objects.remove(armature)
    bpy.data.armatures.remove(data)


def solve_action(action):
    """The solved poses of an action whose arms are solved (Till), else None. Solved once, on an armature in metres."""
    if action["swing"] is not None:
        return None
    armature, _ = build_armature()
    poses = solve_till(armature)[1]
    remove_armature(armature)
    return poses


def key_action(armature, action, poses):
    if poses is None:
        key_swing(armature, action)
    else:
        key_till(armature, action, poses)


def pose_of(armature, unit):
    """{bone: (head in metres, rotation in world axes)} at the current frame. Not against the rest pose: a file without
    a mesh has none, and the importer makes one up."""
    world = armature.matrix_world
    turn = world.to_quaternion()
    return {bone.name: (world @ bone.head * unit, turn @ bone.matrix.to_quaternion()) for bone in armature.pose.bones}


POSITION_TOLERANCE = 0.001               # metres, the exported file against the checked pose
ANGLE_TOLERANCE = 0.1                    # degrees


def check_export(name, path, armature):
    """Reads the exported file back and fails unless every bone, on every frame, is where the checked armature has it.
    The checks above measure that armature; this is what makes them true of the file."""
    scene = bpy.context.scene
    checked = []
    for frame in range(LAST_FRAME + 1):
        scene.frame_set(frame)
        checked.append(pose_of(armature, 1.0))
    before = set(bpy.data.objects)
    primary, secondary = pick_bone_axes()
    bpy.ops.import_scene.fbx(filepath=path, anim_offset=0.0, primary_bone_axis=primary,
                             secondary_bone_axis=secondary)
    imported = [o for o in bpy.data.objects if o not in before]
    read = next(o for o in imported if o.type == "ARMATURE")
    if scene.render.fps != FPS:
        raise RuntimeError(f"{name}: the file is at {scene.render.fps} fps, not {FPS}")
    start, end = read.animation_data.action.frame_range
    if abs(start) > 1e-3 or abs(end - LAST_FRAME) > 1e-3:
        raise RuntimeError(f"{name}: the file is keyed from frame {start} to {end}, not 0 to {LAST_FRAME}")
    # The file's armature is in centimetres or metres; its own bones say which.
    length = lambda a: (a.matrix_world @ a.data.bones["head"].head_local
                        - a.matrix_world @ a.data.bones["pelvis"].head_local).length
    unit = length(armature) / length(read)
    worst_position, worst_angle = (0.0, "", 0), (0.0, "", 0)
    for frame in range(LAST_FRAME + 1):
        scene.frame_set(frame)
        pose = pose_of(read, unit)
        if set(pose) != set(checked[frame]):
            raise RuntimeError(f"{name}: the file's bones aren't the armature's")
        for bone, (head, rotation) in pose.items():
            distance = (head - checked[frame][bone][0]).length
            angle = rotation.rotation_difference(checked[frame][bone][1]).angle
            angle = math.degrees(min(angle, 2.0 * math.pi - angle))
            worst_position = max(worst_position, (distance, bone, frame))
            worst_angle = max(worst_angle, (angle, bone, frame))
    for obj in imported:
        bpy.data.objects.remove(obj)
    scene.frame_set(0)
    if worst_position[0] > POSITION_TOLERANCE or worst_angle[0] > ANGLE_TOLERANCE:
        raise RuntimeError(f"{name}: the exported file isn't the checked pose: {worst_position[1]} is "
                           f"{worst_position[0]:.3f} m off at frame {worst_position[2]}, {worst_angle[1]} "
                           f"{worst_angle[0]:.1f} degrees at frame {worst_angle[2]}")
    print(f"[check] {name}: the file read back matches the checked pose on every bone and frame (at most "
          f"{worst_position[0] * 1000:.3f} mm, {worst_angle[0]:.3f} degrees)")


def run_action(key, action, args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    poses = solve_action(action)
    # The exported armature is built in centimetres (the units the file is read in: the exporter's own unit
    # scale only lands on the armature node, which Unreal ignores for an animation), the preview one in metres.
    export_armature, _ = build_armature(scale=100.0)
    key_action(export_armature, action, poses)
    path = export_animation(export_armature, args.export_dir, action["name"])
    remove_armature(export_armature)
    armature, heads = build_armature()
    key_action(armature, action, poses)
    hoe = hoe_data()[0] if action["prop"] == "hoe" else None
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
        build_hoe(armature, hoe, wood, metal)
    elif action["prop"] == "can":
        build_can(armature, can, metal)
    contact = check_impact(key, armature, action)
    if key == "Till":
        check_till(armature, hoe)
    check_export(key, path, armature)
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


if __name__ == "__main__":
    main()
