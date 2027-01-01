# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 7: moves her onto the mannequin's bones and writes SK_Farmer.fbx, and hair_rest.npz with her hair.

Each part of the body is moved and turned so that its joints land on the mannequin's, then split finer and
rounded. Last, the top's edges are closed under the skin. The file is written in centimetres with bones built in
centimetres: Unreal must not find a scale on the armature.
"""

import json
import math

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import bmesh
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree
import numpy as np

from farmer.common import OUT, WORK, once
import make_farm_action_animations as mannequin

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene


def load(path):
    with bpy.data.libraries.load(path) as (src_, dst_):
        dst_.objects = list(src_.objects)
    got = [o for o in dst_.objects if o and o.type == "MESH"]
    for o in got:
        sc.collection.objects.link(o)
    return {o.name.split(".")[0]: o for o in got}


S_ = load(str(WORK / "5_head.blend"))
up, lo, shoes = S_["Sports_Female_02"], S_["Sports_Female_01"], S_["Shoes"]
topo = S_["Top"]
lv = [v for v in lo.data.vertices if v.co.z > 1.055 and v.co.y > 0.05 and abs(v.co.x) < 0.034]
side = [
    (v.co.z, v.co.y)
    for v in lo.data.vertices
    if v.co.z > 1.04 and v.co.y > 0.05 and 0.034 <= abs(v.co.x) < 0.062
]
for v in lv:  # the waistband spans the hollow of the spine instead of sinking behind the shirt there
    w_ = [math.exp(-0.5 * ((z - v.co.z) / 0.006) ** 2) for z, _ in side]
    y = (
        sum(p * q[1] for p, q in zip(w_, side)) / sum(w_)
        + 0.0015
        + 0.004 * math.exp(-((v.co.x / 0.014) ** 2))
    )
    v.co.z += 0.0012 * math.exp(-((v.co.x / 0.009) ** 2)) * (v.co.z > 1.086)
    k = min(1, (v.co.z - 1.055) / 0.02)
    v.co.y += k * max(0, y - v.co.y)

kt = KDTree(len(lo.data.vertices))
[kt.insert(v.co, v.index) for v in lo.data.vertices if v.co.z > 1.02]
kt.balance()
ln = {g.index: g.name for g in lo.vertex_groups}
for (
    v
) in (
    topo.data.vertices
):  # the shirt's lower end: a little narrower than the waistband and moving with it, so it stays inside when she bends
    t = min(1, max(0, (1.125 - v.co.z) / 0.035))
    if t <= 0:
        continue
    q = Vector((v.co.x, v.co.y - 0.012, 0))
    v.co -= q.normalized() * 0.0012 * min(1, max(0, (1.092 - v.co.z) / 0.006))
    near = lo.data.vertices[kt.find(v.co)[1]]
    have = {topo.vertex_groups[g.group].name: g.weight * (1 - t) for g in v.groups}
    for g in near.groups:
        have[ln[g.group]] = have.get(ln[g.group], 0) + g.weight * t
    for k, x in have.items():
        (topo.vertex_groups.get(k) or topo.vertex_groups.new(name=k)).add([v.index], x, "REPLACE")


def dip(v):  # the waistband hangs lower in front, as on the sheet; the shirt's end goes with it
    f = min(1, max(0, (0.075 - v.co.y) / 0.15))
    h = min(1, max(0, (v.co.z - 0.985) / 0.085)) * min(1, max(0, (1.165 - v.co.z) / 0.06))
    v.co.z -= 0.021 * f * f * (3 - 2 * f) * h * h * (3 - 2 * h)


for ob in (lo, topo):
    for v in ob.data.vertices:
        dip(v)
cnt_ = {}
for p in topo.data.polygons:
    for k in p.edge_keys:
        cnt_[k] = cnt_.get(k, 0) + 1
rim = [i for k, n in cnt_.items() if n == 1 for i in k if topo.data.vertices[i].co.z > 1.13]
ke = KDTree(len(rim))
[ke.insert(topo.data.vertices[i].co, i) for i in rim]
ke.balance()
ku = KDTree(len(up.data.vertices))
[ku.insert(v.co, v.index) for v in up.data.vertices]
ku.balance()
un = {g.index: g.name for g in up.vertex_groups}
for v in topo.data.vertices:  # the trim moves exactly like the skin under it, so no gap opens at the armhole
    if v.co.z < 1.13:
        continue
    t = min(1, max(0, (0.030 - ke.find(v.co)[2]) / 0.020))
    if t <= 0:
        continue
    nr = ku.find_n(v.co, 4)
    iv = [1 / (d + 0.001) for _, _, d in nr]
    have = {topo.vertex_groups[g.group].name: g.weight * (1 - t) for g in v.groups}
    for (_, i, _), w in zip(nr, iv):
        gs = up.data.vertices[i].groups
        tot = sum(g.weight for g in gs) or 1
        for g in gs:
            have[un[g.group]] = have.get(un[g.group], 0) + g.weight / tot * w / sum(iv) * t
    for k, x in have.items():
        (topo.vertex_groups.get(k) or topo.vertex_groups.new(name=k)).add([v.index], x, "REPLACE")


def evenbones(ob, sel, n):  # neighbouring points of the trim move alike, or its edge gets small waves
    nm = {g.index: g.name for g in ob.vertex_groups}
    ks_ = sorted(nm)
    col = {k: i for i, k in enumerate(ks_)}
    W_ = np.zeros((len(ob.data.vertices), len(ks_)))
    for v in ob.data.vertices:
        for g in v.groups:
            W_[v.index, col[g.group]] = g.weight
    W_ /= np.maximum(W_.sum(1, keepdims=True), 1e-9)
    e = np.array([x.vertices[:] for x in ob.data.edges])
    w = np.array([sel(v) for v in ob.data.vertices])[:, None]
    deg = np.bincount(e.ravel(), minlength=len(W_))[:, None]
    for _ in range(n):
        q = np.zeros_like(W_)
        np.add.at(q, e[:, 0], W_[e[:, 1]])
        np.add.at(q, e[:, 1], W_[e[:, 0]])
        W_ = W_ * (1 - 0.6 * w) + q / np.maximum(deg, 1) * 0.6 * w
    for v in ob.data.vertices:
        if w[v.index] > 0.01:
            for i, k in enumerate(ks_):
                x = W_[v.index, i]
                if x > 1e-4:
                    ob.vertex_groups[nm[k]].add([v.index], float(x), "REPLACE")
                else:
                    ob.vertex_groups[nm[k]].remove([v.index])


near_ = lambda v: min(1, max(0, (0.034 - ke.find(v.co)[2]) / 0.012)) if v.co.z > 1.13 else 0
evenbones(topo, near_, 40)
kq = KDTree(len(topo.data.vertices))
[kq.insert(v.co, v.index) for v in topo.data.vertices]
kq.balance()
tn = {g.index: g.name for g in topo.vertex_groups}
for v in up.data.vertices:  # and the skin under the trim moves with the trim, so they stay together
    t = near_(v)
    if t <= 0:
        continue
    nr = kq.find_n(v.co, 6)
    iv = [1 / (d + 0.002) for _, _, d in nr]
    tot = sum(g.weight for g in v.groups) or 1
    have = {un[g.group]: g.weight / tot * (1 - t) for g in v.groups}
    for (_, i, _), w in zip(nr, iv):
        gs = topo.data.vertices[i].groups
        tt = sum(g.weight for g in gs) or 1
        for g in gs:
            have[tn[g.group]] = have.get(tn[g.group], 0) + g.weight / tt * w / sum(iv) * t
    for k, x in have.items():
        (up.vertex_groups.get(k) or up.vertex_groups.new(name=k)).add([v.index], x, "REPLACE")
for ob in (up, lo, shoes, topo):  # four pictures packed in one
    ks = [m.name[2:] for m in ob.data.materials]
    uvd = ob.data.uv_layers[0].data
    for p in ob.data.polygons:
        k = ks[p.material_index]
        if k in ("ghead", "eyes", "glash", "top", "gtie"):
            p.material_index = {"ghead": 1, "eyes": 2, "glash": 3, "top": 4, "gtie": 5}[k]
            continue
        du, dv = {
            "skinU": (0, 0.5),
            "tank": (0, 0.5),
            "neck": (0.5, 0.5),
            "skinL": (0, 0),
            "shorts": (0, 0),
        }.get(k, (0.5, 0))
        c = sum((uvd[l].uv for l in p.loop_indices), Vector((0, 0))) / len(p.loop_indices)
        fl = Vector((math.floor(c.x), math.floor(c.y)))
        for l in p.loop_indices:
            uvd[l].uv = (uvd[l].uv - fl) * 0.5 + Vector((du, dv))
        p.material_index = 0
    ob.data.uv_layers[0].name = "UVMap"
    idx = [p.material_index for p in ob.data.polygons]
    ob.data.materials.clear()
    for n_ in (
        "M_Farmer_Body",
        "M_Farmer_Head",
        "M_Farmer_Eyes",
        "M_Farmer_Lashes",
        "M_Farmer_Top",
        "M_Farmer_HairTie",
    ):
        ob.data.materials.append(bpy.data.materials.get(n_) or bpy.data.materials.new(n_))
    ob.data.polygons.foreach_set("material_index", idx)
bpy.ops.object.select_all(action="DESELECT")
[o.select_set(True) for o in (up, lo, shoes, topo)]
bpy.context.view_layer.objects.active = up
bpy.ops.object.join()
body = up
R = {k[6:]: Vector(v) for k, v in json.load(open(WORK / "joints.json")).items()}  # Rocketbox joints, metres
arm, P = mannequin.build_armature()  # mannequin joints, metres

# ---- one affine per Rocketbox bone: her joint and direction onto the mannequin's, stretched along the bone only
K = 1.05  # overall size; 0.95 in the game undoes it
mid = lambda a, b: (a + b) / 2


def frame(x, y):  # x along, y roughly
    x = x.normalized()
    z = x.cross(y).normalized()
    return Matrix((x, z.cross(x), z)).transposed()


def fit(a, b, up, A, B, UP):
    s = (B - A).length / (b - a).length
    return (
        Matrix.Translation(A)
        @ (frame(B - A, UP) @ Matrix.Diagonal((s, K, K)) @ frame(b - a, up).transposed()).to_4x4()
        @ Matrix.Translation(-a)
    )


X = Vector((1, 0, 0))
Mx = {}
NAME = {}
hipR, hipM = mid(R["L Thigh"], R["R Thigh"]), mid(P["thigh_l"], P["thigh_r"])
acrossHip = P["thigh_l"] - P["thigh_r"]
acrossSh = P["upperarm_l"] - P["upperarm_r"]
# the spine: her joints at the same share of the way from hips to neck along the mannequin's spine
line = [hipM] + [P[n] for n in ("spine_02", "spine_03", "spine_04", "spine_05", "neck_01")]


def along(t):
    L = [0]
    for i in range(1, len(line)):
        L.append(L[-1] + (line[i] - line[i - 1]).length)
    d = t * L[-1]
    for i in range(1, len(line)):
        if d <= L[i] + 1e-9:
            return line[i - 1].lerp(line[i], (d - L[i - 1]) / (L[i] - L[i - 1]))
    return line[-1]


sp = [hipR, R["Spine"], R["Spine1"], R["Spine2"], R["Neck"]]
tot = R["Neck"].z - hipR.z
tg = [along((p.z - hipR.z) / tot) for p in sp]
for i, (n, dst) in enumerate(
    (("Pelvis", "pelvis"), ("Spine", "spine_02"), ("Spine1", "spine_04"), ("Spine2", "spine_05"))
):
    Mx[n] = fit(sp[i], sp[i + 1], X, tg[i], tg[i + 1], acrossHip.lerp(acrossSh, i / 3))
    NAME[n] = dst
LOWER = Vector((0, 0, -0.038))  # her neck is shorter than the mannequin's
Mx["Neck"] = fit(R["Neck"], R["Head"], X, P["neck_01"], P["head"] + LOWER, acrossSh)
NAME["Neck"] = "neck_01"
# the head stays level: turned with the mannequin's idle, not tipped along its neck
hx = frame(P["head"] - P["neck_01"], acrossSh)
Mx["Head"] = (
    Matrix.Translation(P["head"] + LOWER)
    @ (Matrix.Rotation(math.atan2(acrossSh.y, acrossSh.x) * 0.4, 3, "Z") * K).to_4x4()
    @ Matrix.Translation(-R["Head"])
)
NAME["Head"] = "head"
for S, l in (("L", "_l"), ("R", "_r")):
    q = lambda n: R[f"{S} {n}"]
    m = lambda n: P[n + l]
    handUp, HANDUP = q("Finger1") - q("Finger4"), m("index_01") - m("pinky_01")

    def seg(n, c, a, b, up, UP):
        Mx[f"{S} {n}"] = fit(q(n), q(c), up, m(a), m(b), UP)
        NAME[f"{S} {n}"] = a + l

    seg("Clavicle", "UpperArm", "clavicle", "upperarm", Vector((0, 0, 1)), Vector((0, 0, 1)))
    # upper arm: carried down from the clavicle's side without extra twist
    d0, d1 = (q("Forearm") - q("UpperArm")).normalized(), (m("lowerarm") - m("upperarm")).normalized()
    turn = d0.rotation_difference(d1)
    fwd = Vector((0, -1, 0))
    seg("UpperArm", "Forearm", "upperarm", "lowerarm", fwd, turn @ fwd)
    turnF = (
        (q("Hand") - q("Forearm")).normalized().rotation_difference((m("hand") - m("lowerarm")).normalized())
    )
    seg(
        "Forearm",
        "Hand",
        "lowerarm",
        "hand",
        handUp,
        ((turnF @ handUp).normalized() + HANDUP.normalized() * 1.5),
    )
    seg("Hand", "Finger2", "hand", "middle_01", handUp, HANDUP)
    for f, t in (("0", "thumb"), ("1", "index"), ("2", "middle"), ("3", "ring"), ("4", "pinky")):
        seg("Finger" + f, f"Finger{f}1", t + "_01", t + "_02", handUp, HANDUP)
        seg(f"Finger{f}1", f"Finger{f}2", t + "_02", t + "_03", handUp, HANDUP)
        a, b = q(f"Finger{f}1"), q(f"Finger{f}2")  # last joint: straight on, unstretched
        A, B = m(t + "_02"), m(t + "_03")
        D = (B - A).normalized() * (b - a).length * K
        Mx[f"{S} Finger{f}2"] = fit(b, b + (b - a), handUp, B, B + D, HANDUP)
        NAME[f"{S} Finger{f}2"] = t + "_03" + l
    toe, TOE = q("Toe0") - q("Foot"), m("ball") - m("foot")
    seg("Thigh", "Calf", "thigh", "calf", toe, TOE)
    seg("Calf", "Foot", "calf", "foot", toe, TOE)
    # the foot: turned about the vertical only, so the sole stays flat
    yaw = math.atan2(TOE.x, -TOE.y) - math.atan2(toe.x, -toe.y)
    ankle = m("foot")
    Z = ankle.z / q("Foot").z
    F = (
        Matrix.Translation(ankle)
        @ (Matrix.Rotation(yaw, 3, "Z") @ Matrix.Diagonal((K, K, Z))).to_4x4()
        @ Matrix.Translation(-q("Foot"))
    )
    Mx[f"{S} Foot"] = F
    Mx[f"{S} Toe0"] = F
    NAME[f"{S} Foot"] = "foot" + l
    NAME[f"{S} Toe0"] = "ball" + l


def src(group):  # face bones follow the head
    n = group[6:]
    return n if n in Mx else "Head"


def rebind(ob):
    me = ob.data
    W = np.array(ob.matrix_world)
    names = [src(g.name) for g in ob.vertex_groups]
    n = len(me.vertices)
    T = np.zeros((n, 4, 4))
    weights = []
    A = {k: np.array(v) for k, v in Mx.items()}
    for v in me.vertices:
        w = {}
        for g in v.groups:
            if g.weight > 0:
                w[names[g.group]] = w.get(names[g.group], 0) + g.weight
        s = sum(w.values())
        w = {k: x / s for k, x in w.items()}
        weights.append(w)
        for k, x in w.items():
            T[v.index] += x * A[k]
    T = T @ W

    def move(co):
        c = np.empty(n * 3)
        co.foreach_get("co", c)
        c = np.c_[c.reshape(-1, 3), np.ones(n)]
        co.foreach_set("co", np.einsum("nij,nj->ni", T, c)[:, :3].ravel())

    # corner normals are turned with the surface
    if me.shape_keys:
        for k in me.shape_keys.key_blocks:
            move(k.data)
    move(me.vertices)
    ob.parent = None
    ob.matrix_world = Matrix.Identity(4)
    ob.modifiers.clear()
    ob.vertex_groups.clear()
    for i, w in enumerate(weights):
        for k, x in w.items():
            g = ob.vertex_groups.get(NAME[k]) or ob.vertex_groups.new(name=NAME[k])
            g.add([i], x, "ADD")
    me.update()


rebind(body)


def evenneck(ob, n=80):  # the bones' joints leave a step in the neck's side: even it out
    g_ = {ob.vertex_groups[k].index for k in ("neck_01",)}
    W_ = [sum(x.weight for x in v.groups if x.group in g_) for v in ob.data.vertices]
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.verts.ensure_lookup_table()
    s_ = lambda x: max(0, min(1, x))
    top_ = [i for i, m in enumerate(ob.data.materials) if m.name in ("M_Farmer_Body", "M_Farmer_Head")]
    vs = [
        (
            v,
            s_((W_[v.index] - 0.08) / 0.25)
            * s_((abs(v.co.x) - 0.028) / 0.014)
            * s_((0.086 - abs(v.co.x)) / 0.014),
        )
        for v in bm.verts
        if not v.is_boundary and all(f.material_index in top_ for f in v.link_faces)
    ]
    vs = [(v, w) for v, w in vs if w > 0.01]
    print("## neck side points", len(vs))
    for _ in range(n):
        q = [
            v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), 0.5 * w)
            for v, w in vs
        ]
        for (v, w), p in zip(vs, q):
            v.co = p
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()


evenneck(body)


def finer(
    ob,
):  # the ready-made body is coarse: corners show on the outline of arms, legs and back. Split the long edges and round them
    names = [g.name for g in ob.vertex_groups]
    mats = [m.name for m in ob.data.materials]
    s_ = lambda x: np.clip(x, 0, 1)
    fine_ = {i for i, m in enumerate(mats) if m in ("M_Farmer_Body", "M_Farmer_Top")}

    def table(me):
        W = np.zeros((len(me.vertices), len(names)))
        for v in me.vertices:
            for x in v.groups:
                W[v.index, x.group] = x.weight
        return W

    col = lambda W, *ks: W[:, [i for i, k in enumerate(names) if any(k.startswith(j) for j in ks)]].sum(1)

    def where(W, C, top):  # how much each point may move
        arm_ = s_((col(W, "upperarm", "lowerarm", "hand") + 0.8 * col(W, "clavicle") - 0.10) / 0.30)
        leg = (
            s_((col(W, "thigh", "calf") - 0.5) / 0.3)
            * s_((0.757 - C[:, 2]) / 0.02)
            * s_((C[:, 2] - 0.16) / 0.04)
            * 0.7
        )
        back = top * s_((C[:, 1] - 0.0) / 0.03) * s_((C[:, 2] - 1.16) / 0.05) * 0.8
        hips = (
            s_(col(W, "pelvis", "thigh", "spine") * 2)
            * s_((C[:, 2] - 0.785) / 0.02)
            * s_((1.045 - C[:, 2]) / 0.03)
            * 0.9
            * (np.abs(C[:, 0]) < 0.30)
        )
        return (
            np.maximum(np.maximum(np.maximum(arm_, leg), hips) * (1 - top), back)
            * s_(1.9 - 2 * col(W, "hand"))
            * s_(
                1 - 2.5 * col(W, "thumb", "index", "middle", "ring", "pinky", "foot", "ball", "neck", "head")
            )
        )

    def state_(bm):
        C = np.array([v.co[:] for v in bm.verts])
        top = np.array(
            [float(any(mats[f.material_index] == "M_Farmer_Top" for f in v.link_faces)) for v in bm.verts]
        )
        return C, top

    W = table(ob.data)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.verts.ensure_lookup_table()
    C, top = state_(bm)
    k_ = where(W, C, top)
    ed = [
        e
        for e in bm.edges
        if e.calc_length() > 0.009
        and all(k_[v.index] > 0.02 for v in e.verts)
        and all(f.material_index in fine_ for f in e.link_faces)
    ]
    bmesh.ops.subdivide_edges(bm, edges=ed, cuts=1, use_grid_fill=True)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(ob.data)
    bm.free()
    W = table(ob.data)
    W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.verts.ensure_lookup_table()
    C, top = state_(bm)
    k_ = where(W, C, top)
    fixed = {
        v
        for e in bm.edges
        if e.is_boundary or not e.smooth or len({f.material_index for f in e.link_faces}) > 1
        for v in e.verts
    }
    ring = {e.other_vert(v) for v in fixed for e in v.link_edges} - fixed
    for v in fixed:
        k_[v.index] = 0
    for v in ring:
        k_[v.index] *= 0.5
    vs = np.nonzero(k_ > 0.01)[0]
    C0 = C.copy()
    kk = k_[vs][:, None]
    pos = np.full(len(C), -1)
    pos[vs] = np.arange(len(vs))
    n_ = [[e.other_vert(bm.verts[i]).index for e in bm.verts[i].link_edges] for i in vs]
    row = np.repeat(np.arange(len(vs)), [len(j) for j in n_])
    idx = np.concatenate(n_)
    cnt = np.bincount(row)[:, None].astype(float)

    def mean(A):
        B = np.zeros((len(vs), A.shape[1]))
        np.add.at(B, row, A[idx])
        return B / cnt

    for _ in range(40):
        W[vs] += 0.5 * kk * (mean(W) - W[vs])
    for i_ in range(120):
        C[vs] += (0.5 if i_ % 2 == 0 else -0.505) * kk * (mean(C) - C[vs])
    el = (
        np.clip(5 * np.minimum(col(W, "upperarm"), col(W, "lowerarm")), 0, 1)[vs][:, None]
        * np.minimum(kk, 1)
        * (1 - top[vs][:, None])
    )  # the elbow: no lump where the forearm begins
    for _ in range(25):
        C[vs] += 0.5 * el * (mean(C) - C[vs])
    bm.normal_update()
    nn = np.array([v.normal[:] for v in bm.verts])
    D_ = C - C0
    cloth = np.maximum(top, (C0[:, 2] > 0.76) & (col(W, "upperarm", "lowerarm") < 0.5))[:, None]
    C = (
        C0 + D_ * (1 - cloth) + cloth * nn * (D_ * nn).sum(1)[:, None]
    )  # cloth moves only in or out, so its ribs stay straight
    print(
        "## finer: split",
        len(ed),
        "rounded",
        len(vs),
        "moved mm mean/max",
        np.round(np.linalg.norm(C - C0, axis=1)[vs].mean() * 1000, 1),
        np.round(np.linalg.norm(C - C0, axis=1).max() * 1000, 1),
    )
    for i in vs:
        bm.verts[i].co = C[i]
    bm.to_mesh(ob.data)
    bm.free()
    for i in vs:
        keep = np.argsort(-W[i])[:7]
        keep = keep[W[i][keep] > 0.004]
        t_ = W[i][keep].sum()
        for g in ob.vertex_groups:
            g.remove([int(i)])
        for j in keep:
            ob.vertex_groups[int(j)].add([int(i)], float(W[i][j] / t_), "REPLACE")
    ob.data.update()


finer(body)


def lip(
    ob,
):  # the top's open edges at arms and neck go on inward until they are under the skin, so no gap shows
    me = ob.data
    mats = [m.name for m in me.materials]
    it, ib = mats.index("M_Farmer_Top"), mats.index("M_Farmer_Body")

    skin = [p for p in me.polygons if p.material_index == ib and p.center.z > 1.1]
    tree = BVHTree.FromPolygons([v.co for v in me.vertices], [p.vertices[:] for p in skin])
    W_ = [{g.group: g.weight for g in v.groups} for v in me.vertices]
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.verts.ensure_lookup_table()
    uvl = bm.loops.layers.uv[0]
    dl = bm.verts.layers.deform.verify()
    ed = [
        e
        for e in bm.edges
        if e.is_boundary and e.link_faces[0].material_index == it and min(v.co.z for v in e.verts) > 1.2
    ]
    new, gap = {}, []
    for v in once(v for e in ed for v in e.verts):
        co, no, i, d = tree.find_nearest(v.co)
        if d > 0.02:
            continue
        gap.append(d)
        q = co - no * 0.003
        w = bm.verts.new(q)
        f = skin[i].vertices
        iv = [1 / ((me.vertices[k].co - co).length + 1e-4) for k in f]
        for k, x in zip(f, iv):
            for g, y in W_[k].items():
                w[dl][g] = w[dl].get(g, 0) + y * x / sum(iv)
        keep = sorted(w[dl].items(), key=lambda t: -t[1])[:7]
        w[dl].clear()
        for g, y in keep:
            w[dl][g] = y / sum(t[1] for t in keep)
        new[v] = w
    k = 0
    for e in ed:
        a, b = e.verts
        if a not in new or b not in new:
            continue
        l = e.link_loops[0]
        a, b = l.vert, l.link_loop_next.vert
        ua, ub = l[uvl].uv.copy(), l.link_loop_next[uvl].uv.copy()
        for tri_, uv_ in (((b, a, new[a]), (ub, ua, ua)), ((b, new[a], new[b]), (ub, ua, ub))):
            f = bm.faces.new(tri_)
            f.material_index = it
            f.smooth = True
            k += 1
            for c, u in zip(f.loops, uv_):
                c[uvl].uv = u
    bm.to_mesh(me)
    bm.free()
    me.update()
    g = np.array(gap) * 1000
    print(
        "## lip: edges",
        len(ed),
        "points",
        len(new),
        "faces",
        k,
        "gap before, mm median/max",
        np.round([np.median(g), g.max()], 1),
    )


lip(body)
H_ = np.load(WORK / "hair.npz")
MH = np.array(Mx["Head"])
out = {}
for k in H_.files:
    out[k] = (
        H_[k]
        if k.startswith("sh_")
        else (np.c_[H_[k].reshape(-1, 3), np.ones(H_[k].size // 3)] @ MH.T)[:, :3]
        .reshape(H_[k].shape)
        .astype("f4")
    )
np.savez(WORK / "hair_rest.npz", **out)  # strands in the mannequin's rest pose, metres
while len(body.data.uv_layers) > 1:
    body.data.uv_layers.remove(body.data.uv_layers[-1])
for o in (body,):
    while o.data.color_attributes:
        o.data.color_attributes.remove(o.data.color_attributes[0])
farmer = body
farmer.name = farmer.data.name = "SKM_Farmer_Trial"  # the name inside the file; Unreal takes the file's own
bpy.context.view_layer.objects.active = farmer
bpy.ops.object.select_all(action="DESELECT")
farmer.select_set(True)
bpy.ops.object.material_slot_remove_unused()
zs = [v.co.z for v in farmer.data.vertices]
# Unreal reads bones in centimetres and must not find a scale on the armature: build it all in centimetres
farmer.data.transform(Matrix.Scale(100, 4))
bpy.data.objects.remove(arm, do_unlink=True)
arm, _ = mannequin.build_armature(scale=100.0)
farmer.parent = arm
farmer.modifiers.new("Armature", "ARMATURE").object = arm
tri = sum(len(p.vertices) - 2 for p in farmer.data.polygons)
infl = max(sum(1 for x in v.groups if x.weight > 1e-4) for v in farmer.data.vertices)
print(
    "## triangles",
    tri,
    "height",
    round(max(zs) - min(zs), 3),
    "lowest",
    round(min(zs), 3),
    "influences",
    infl,
    "shapes",
    0,
    [m.name for m in farmer.data.materials],
)
a, b = mannequin.pick_bone_axes()
bpy.ops.object.select_all(action="DESELECT")
farmer.select_set(True)
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
sc.render.fps = 50
bpy.ops.export_scene.fbx(
    filepath=str(OUT / "SK_Farmer.fbx"),
    use_selection=True,
    object_types={"ARMATURE", "MESH"},
    global_scale=0.01,
    apply_scale_options="FBX_SCALE_NONE",
    axis_forward="X",
    axis_up="Z",
    primary_bone_axis=a,
    secondary_bone_axis=b,
    add_leaf_bones=False,
    use_custom_props=False,
    bake_anim=False,
    mesh_smooth_type="FACE",
    colors_type="LINEAR",
    use_mesh_modifiers=False,
)
