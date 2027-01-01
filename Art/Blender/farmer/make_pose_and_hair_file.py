# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 9: her standing pose as a breathing loop of 4 seconds (AS_Farmer_Idle.fbx), and her strands as Alembic
(Groom_Farmer_Hair.abc) with the attributes Unreal's hair reads.

The last 19 strands are the guides that swing the ponytail. Widths are in metres here; ImportFarmer.py sets the
width Unreal draws.
"""

import math

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
from mathutils import Matrix, Quaternion, Vector
import numpy as np

from farmer.common import OUT, WORK
import make_farm_action_animations as F

bpy.ops.wm.read_factory_settings(use_empty=True)
s = bpy.context.scene
s.render.fps = 50
LAST = 200
s.frame_start, s.frame_end = 0, LAST
arm, _ = F.build_armature(scale=100.0)
# an upright, square standing pose on the mannequin's bones (the template's idle leans forward and stands one foot ahead)
UPR = True
Z = Vector((0, 0, 1))
PB = arm.pose.bones
AW = arm.matrix_world.copy()
AWI = AW.inverted()
upd = lambda: bpy.context.view_layer.update()
wh = lambda n: (AW @ PB[n].matrix).translation
rest = {b.name: (AW @ b.matrix_local).to_quaternion() for b in arm.data.bones}


def turn(n, q):  # turn a bone in the world about its own joint
    M = AW @ PB[n].matrix
    t = M.translation.copy()
    sc = M.to_scale()
    PB[n].matrix = AWI @ Matrix.LocRotScale(t, q @ M.to_quaternion(), sc)
    upd()


def aim(n, c, d):
    turn(n, (wh(c) - wh(n)).rotation_difference(Vector(d)))


def square(n, a, b_):
    d = wh(a) - wh(b_)
    turn(n, d.rotation_difference(Vector((1, 0, 0))))


restyaw = math.atan2((wh("upperarm_l") - wh("upperarm_r")).y, (wh("upperarm_l") - wh("upperarm_r")).x) * 0.4
lean0 = wh("neck_01") - wh("pelvis")
print(
    "## idle lean forward deg",
    round(math.degrees(math.atan2(-lean0.y, lean0.z)), 1),
    "foot ahead m",
    round(wh("foot_r").y - wh("foot_l").y, 2),
)
square("pelvis", "thigh_l", "thigh_r")
for n, c, y in (
    ("spine_01", "spine_02", -0.06),
    ("spine_02", "spine_03", -0.03),
    ("spine_03", "spine_04", 0.05),
    ("spine_04", "spine_05", 0.07),
    ("spine_05", "neck_01", 0.05),
):
    aim(n, c, (0, y, 1))
square("spine_05", "upperarm_l", "upperarm_r")
aim("spine_05", "neck_01", (0, 0.05, 1))
aim("neck_01", "head", (0, -0.20, 1))


def world(n, q):
    M = AW @ PB[n].matrix
    PB[n].matrix = AWI @ Matrix.LocRotScale(M.translation, q, M.to_scale())
    upd()


world("head", Quaternion(Z, -restyaw) @ rest["head"])
for S_, x in (("_l", 1), ("_r", -1)):
    aim("clavicle" + S_, "upperarm" + S_, (x, 0.12, -0.20))
    aim("upperarm" + S_, "lowerarm" + S_, (x * 0.19, 0.05, -1))
    aim("lowerarm" + S_, "hand" + S_, (x * 0.16, -0.16, -1))
    aim("hand" + S_, "middle_01" + S_, (x * 0.05, -0.12, -1))
    aim("thigh" + S_, "calf" + S_, (x * 0.085, -0.03, -1))
    aim("calf" + S_, "foot" + S_, (x * 0.075, 0.05, -1))
    toe = (rest["foot" + S_] @ rest["foot" + S_].inverted()) @ (
        AW @ arm.data.bones["ball" + S_].matrix_local
    ).translation - (AW @ arm.data.bones["foot" + S_].matrix_local).translation
    yaw = math.radians(x * 12) - math.atan2(toe.x, -toe.y)
    world("foot" + S_, Quaternion(Z, yaw) @ rest["foot" + S_])
dz = (AW @ arm.data.bones["foot_l"].matrix_local).translation.z - wh("foot_l").z
M = AW @ PB["pelvis"].matrix
PB["pelvis"].matrix = AWI @ (Matrix.Translation((-M.translation.x, 0, dz)) @ M)
upd()
lean1 = wh("neck_01") - wh("pelvis")
print(
    "## upright lean deg",
    round(math.degrees(math.atan2(-lean1.y, lean1.z)), 1),
    "feet",
    [round(v, 3) for v in (*wh("foot_l"), *wh("foot_r"))],
)
print(
    "## head/feet cm",
    [round(x, 1) for x in wh("head")],
    [round(x, 1) for x in wh("foot_l")],
    [round(x, 1) for x in wh("foot_r")],
    [round(x, 1) for x in wh("hand_r")],
)
base = {b.name: b.matrix_basis.copy() for b in PB}
for b in PB:
    b.rotation_mode = "QUATERNION"
AX = Vector((1, 0, 0))  # pitch axis, across the body


W0 = {n: (AW @ PB[n].matrix).to_quaternion() for n in base}
for f in range(0, LAST + 1, 10):
    t = f / LAST * 2 * math.pi
    br = 0.5 - 0.5 * math.cos(t)
    sw = math.sin(t)
    for n, b in base.items():
        PB[n].matrix_basis = b
    upd()
    for n, a in (
        ("spine_03", -0.7 * br),
        ("spine_04", -0.9 * br),
        ("neck_01", 1.0 * br),
        ("head", 0.5 * br + 0.3 * sw),
    ):
        turn(n, Quaternion(AX, math.radians(-a)))
    turn("spine_02", Quaternion(Vector((0, 1, 0)), math.radians(0.35 * sw)))
    for S_, x in (("_l", 1), ("_r", -1)):
        turn("clavicle" + S_, Quaternion(Vector((0, 1, 0)), math.radians(-x * 1.1 * br)))
        turn("upperarm" + S_, Quaternion(Vector((0, 1, 0)), math.radians(x * 0.9 * br)))
    for b in PB:
        b.keyframe_insert("rotation_quaternion", frame=f)
        if b.name in ("pelvis", "root"):
            b.keyframe_insert("location", frame=f)
arm.animation_data.action.name = "AS_Farmer_Idle"
F.export_animation(arm, str(OUT), "AS_Farmer_Idle")
# strands
SH = np.load(WORK / "hair.npz")
D = np.load(WORK / "hair_rest.npz")
bpy.ops.wm.read_factory_settings(use_empty=True)
s = bpy.context.scene
obs = []
W = {
    "scalp": (0.00005, 0.00005, 0.00002),
    "fly": (0.00003, 0.00003, 0.00001),
    "baby": (0.00002, 0.00003, 0.000008),
    "tail": (0.00006, 0.00006, 0.00002),
}
lo = []
hi = []
NG = 19
D = {k_: D[k_] for k_ in D.files}
SH = {k_: SH[k_] for k_ in SH.files}
D["guide"] = D["tail"][-NG:]
D["tail"] = D["tail"][:-NG]
SH["sh_guide"] = SH["sh_tail"][-NG:]
SH["sh_tail"] = SH["sh_tail"][:-NG]
W["guide"] = W["tail"]
for n in W:
    P = D[n]
    k, m = P.shape[:2]
    c = bpy.data.hair_curves.new("Hair_" + n)
    c.add_curves([m] * k)
    c.attributes["position"].data.foreach_set("vector", P.ravel())
    a = c.attributes.get("radius") or c.attributes.new("radius", "FLOAT", "POINT")
    a.data.foreach_set("value", np.tile(np.interp(np.linspace(0, 1, m), [0, 0.6, 1], W[n]), k).astype("f4"))
    sh = np.clip(SH["sh_" + n] / 0.8 + 0.5, 0, 1)
    ru = c.attributes.new("groom_root_uv", "FLOAT2", "CURVE")
    ru.data.foreach_set("vector", np.c_[sh, np.random.default_rng(1).random(k)].astype("f4").ravel())
    gi = c.attributes.new("groom_group_id", "INT", "CURVE")
    gi.data.foreach_set("value", np.full(k, int(n in ("tail", "guide")), "i4"))
    gd = c.attributes.new("groom_guide", "INT", "CURVE")
    gd.data.foreach_set("value", np.full(k, int(n == "guide"), "i4"))
    o = bpy.data.objects.new("Hair_" + n, c)
    s.collection.objects.link(o)
    o.select_set(True)
    obs.append(o)
    lo.append(P.reshape(-1, 3).min(0))
    hi.append(P.reshape(-1, 3).max(0))
bpy.context.view_layer.objects.active = obs[0]
bpy.ops.wm.alembic_export(
    filepath=str(OUT / "Groom_Farmer_Hair.abc"),
    selected=True,
    export_hair=True,
    export_particles=False,
    curves_as_mesh=False,
    global_scale=100.0,
    start=1,
    end=1,
)
lo = np.min(lo, 0) * 100
hi = np.max(hi, 0) * 100
a = np.array([lo[0], -hi[1], lo[2]])
b = np.array([hi[0], -lo[1], hi[2]])
print(
    "## strands",
    sum(D[n].shape[0] for n in W),
    "UE origin",
    ((a + b) / 2).round(2).tolist(),
    "extent",
    ((b - a) / 2).round(2).tolist(),
)
