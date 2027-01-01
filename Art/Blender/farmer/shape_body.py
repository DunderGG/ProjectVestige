# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 2: reshapes the body to the sheet and gives the clothes a thickness. Writes 2_shape.blend.

Nearly all of her shape is here. Lengths are metres, heights are above the floor, and the tables of numbers were
measured on the front and side views of the sheet, not judged by eye: change those to change her.
"""

import json

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree
import numpy as np

from farmer.common import WORK, once, settle

bpy.ops.wm.open_mainfile(filepath=str(WORK / "1_bodies.blend"))
J = {k.replace("Bip01 ", ""): np.array(v) for k, v in json.load(open(WORK / "joints.json")).items()}
up, lo, hd = [bpy.data.objects[n] for n in ("Sports_Female_02", "Sports_Female_01", "Female_Adult_01")]
T = lambda t, xs, ys: np.interp(t, xs, ys)


def smooth(t, xs, ys):  # interpolation without corners
    xs = np.array(xs, float)
    ys = np.array(ys, float)
    f = np.linspace(xs[0], xs[-1], 400)
    g = np.interp(f, xs, ys)
    k = np.hanning(41)
    k /= k.sum()
    g = np.convolve(np.pad(g, 20, "edge"), k, "valid")
    return np.interp(t, f, g)


for o in (up, lo):
    print(
        "## attrs",
        [a.name for a in o.data.attributes if "normal" in a.name or "sharp" in a.name],
        o.data.has_custom_normals,
    )
    for n_ in ("custom_normal", "sharp_edge", "sharp_face"):
        if n_ in o.data.attributes:
            o.data.attributes.remove(o.data.attributes[n_])
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-6)
    ed = [
        e for e in bm.edges if max(abs(v.co.x) for v in e.verts) < 0.46 and min(v.co.z for v in e.verts) > 0.1
    ]
    bmesh.ops.subdivide_edges(bm, edges=ed, cuts=1, use_grid_fill=True, smooth=1.0, use_only_quads=False)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(o.data)
    bm.free()


def group(ob):
    n = len(ob.data.vertices)
    W = {}
    for v in ob.data.vertices:
        for g in v.groups:
            k = ob.vertex_groups[g.group].name[6:]
            W.setdefault(k, np.zeros(n))[v.index] += g.weight
    s = sum(W.values())
    return {k: w / np.maximum(s, 1e-9) for k, w in W.items()}


def bump(x, z, cx, cz, rx, ru, rd):
    q = ((x - cx) / rx) ** 2 + np.where(z > cz, (z - cz) / ru, (z - cz) / rd) ** 2
    return np.where(q < 1, (1 - q) ** 2 * (1 + 2 * q) * 1.0, 0)


BASE = []


def basey(x, z):  # the torso's own front, smoothed
    B = np.concatenate(BASE)
    out = np.empty(len(x))
    for i in range(len(x)):
        w = np.exp(-((B[:, 0] - x[i]) ** 2 + (B[:, 2] - z[i]) ** 2) / (2 * 0.012**2))
        out[i] = (w @ B[:, 1]) / max(w.sum(), 1e-9)
    return out


# everything below is measured on the sheet's side and front views, not judged by eye
CZ = [
    1.205,
    1.215,
    1.223,
    1.235,
    1.248,
    1.261,
    1.273,
    1.286,
    1.298,
    1.311,
    1.324,
    1.336,
    1.349,
    1.362,
    1.374,
    1.387,
    1.400,
    1.412,
    1.425,
    1.437,
    1.45,
]
CY = [
    0.060,
    0.073,
    0.085,
    0.105,
    0.122,
    0.132,
    0.138,
    0.141,
    0.141,
    0.1405,
    0.138,
    0.133,
    0.125,
    0.110,
    0.090,
    0.066,
    0.043,
    0.023,
    0.007,
    -0.006,
    -0.016,
]  # how far forward
WZ = [1.205, 1.217, 1.229, 1.239, 1.249, 1.259, 1.269, 1.279, 1.298, 1.318, 1.336, 1.362, 1.39, 1.42]
WX = [
    0.114,
    0.115,
    0.117,
    0.126,
    0.133,
    0.140,
    0.146,
    0.149,
    0.150,
    0.148,
    0.145,
    0.135,
    0.126,
    0.120,
]  # half the width


def shift(x, z):  # flatter above the chest, and the cloth hangs straighter under it, as on the sheet
    a = np.abs(x)
    m = np.clip((0.15 - a) / 0.06, 0, 1)
    return m * (
        np.interp(z, [1.355, 1.378, 1.395, 1.41, 1.435, 1.452], [0, 0.010, 0.020, 0.024, 0.012, 0])
        - np.interp(
            z, [1.10, 1.13, 1.155, 1.18, 1.204, 1.217, 1.23], [0, 0.003, 0.004, 0.008, 0.013, 0.008, 0]
        )
        * np.clip((0.13 - a) / 0.05, 0, 1)
    )


def chestH(x, z, base, k=0.014):
    base = base + shift(x, z)
    a = np.abs(x)
    hw = smooth(np.clip(z, WZ[0], WZ[-1]), WZ, WX)
    p = 0.045
    u = np.clip((a - p) / (hw - p), 0, 1)
    r = np.clip(1 - u**2.8, 0, 1) ** 0.5
    f = smooth(np.clip(z, CZ[0], CZ[-1]), CZ, CY)
    m = np.interp(z, [1.27, 1.372, 1.392, 1.425], [0.003, 0.003, 0.008, 0])
    side = np.minimum(f, 0.0)
    ye = -(side + (f - side) * r) + m * np.exp(
        -((a / 0.027) ** 2)
    )  # one wide form: the cloth spans the middle
    ye = np.where(z > 1.206, ye + 0.05 * np.clip((a - hw) / 0.02, 0, 1), 0.05)
    k = k + 0.015 * np.clip((a - 0.075) / 0.05, 0, 1)
    F = np.clip((1.462 - z) / 0.04, 0, 1)
    F = F * F * (3 - 2 * F)
    h = np.clip(0.5 + 0.5 * (base - ye) / k, 0, 1)
    return base + np.minimum(base * (1 - h) + ye * h - k * h * (1 - h) - base, 0) * F


def reshape(c, W):
    """c: rest positions. Moves are weighted by the bones, so nothing tears where parts meet."""
    d = np.zeros_like(c)
    x, y, z = c.T
    n = len(c)
    zero = np.zeros(n)
    g = lambda *k: sum((W.get(i, zero) for i in k), zero.copy())
    tor = g("Pelvis", "Spine", "Spine1", "Spine2", "Neck", "L Clavicle", "R Clavicle")
    # torso: widths and depths by height
    leg = g("L Thigh", "R Thigh")
    tz = [0.80, 0.86, 0.90, 0.96, 1.03, 1.09, 1.14, 1.18, 1.23, 1.28, 1.33, 1.38, 1.44]
    fz = np.linspace(0.80, 1.44, 400)
    gx = np.interp(
        fz,
        [
            0.80,
            0.86,
            0.90,
            0.96,
            1.03,
            1.09,
            1.14,
            1.18,
            1.205,
            1.219,
            1.229,
            1.239,
            1.249,
            1.264,
            1.279,
            1.305,
            1.33,
            1.38,
            1.44,
        ],
        [
            1.05,
            1.04,
            1.02,
            1.02,
            1.02,
            0.98,
            0.885,
            0.86,
            0.85,
            0.83,
            0.825,
            0.865,
            0.90,
            0.955,
            0.995,
            1.02,
            1.045,
            1.06,
            1.05,
        ],
    )
    kx = np.hanning(17)
    kx /= kx.sum()
    gx = np.convolve(np.pad(gx, 8, "edge"), kx, "valid")
    sx = np.interp(z, fz, gx)
    sy = smooth(z, tz, [1.07, 1.07, 1.07, 1.05, 1.0, 0.97, 0.97, 0.98, 1.0, 1.02, 1.04, 1.06, 1.04])
    yc = 0.025
    trunk = np.clip(tor + leg * np.clip((z - 0.80) / 0.10, 0, 1), 0, 1)
    d[:, 0] += trunk * (sx - 1) * x
    d[:, 1] += trunk * (sy - 1) * (y - yc)

    # limbs: thicker round their own axis
    def limb(a, b, w, ts, ks):
        A, B = J[a], J[b]
        u = (B - A) / np.linalg.norm(B - A)
        t = ((c - A) @ u) / np.linalg.norm(B - A)
        r = (c - A) - np.outer((c - A) @ u, u)
        d[:] += (w * (smooth(np.clip(t, ts[0], ts[-1]), ts, ks) - 1))[:, None] * r

    for S in "LR":
        th = W.get(S + " Thigh", zero) * (1 - np.clip((z - 0.80) / 0.10, 0, 1))
        limb(
            S + " Thigh",
            S + " Calf",
            th,
            [-0.1, 0.1, 0.3, 0.55, 0.8, 1.1],
            [1.07, 1.07, 1.09, 1.13, 1.12, 1.08],
        )
        limb(
            S + " Calf",
            S + " Foot",
            W.get(S + " Calf", zero),
            [-0.1, 0.0, 0.15, 0.35, 0.6, 0.9, 1.1],
            [1.08, 1.08, 1.14, 1.18, 1.14, 1.05, 1.0],
        )
        limb(
            S + " UpperArm",
            S + " Forearm",
            W.get(S + " UpperArm", zero),
            [-0.2, 0, 0.2, 0.45, 0.8, 1.1],
            [1.05, 1.04, 1.02, 1.00, 0.99, 0.99],
        )
        limb(
            S + " Forearm",
            S + " Hand",
            W.get(S + " Forearm", zero),
            [-0.1, 0.1, 0.3, 0.6, 0.9, 1.1],
            [0.99, 1.01, 1.03, 1.01, 1.0, 1.0],
        )
    c = c + d
    x, y, z = c.T
    # bust: two rounded forms, long slope above and a clear fold below, slightly joined because the cloth spans them
    front = np.clip((0.075 - y) / 0.05, 0, 1) * np.clip(1 - g("L UpperArm", "R UpperArm") * 2, 0, 1)
    # the outline follows the sheet's side view: two full round forms with the cloth spanning them, highest at 1.315 m
    if n > 2000 and (np.abs(z - 1.3) < 0.02).any():
        k = (front > 0.3) & (z > 1.15) & (z < 1.47) & (np.abs(x) < 0.19)
        BASE.append(c[k].copy())
        c[:, 1] = y + (np.minimum(chestH(x, z, y), y + shift(x, z)) - y) * front
    # her back follows the sheet: highest at the shoulder blades, then straight down to the waist, no hump behind the ribs
    if n > 2000:
        bw = np.clip((c[:, 1] - 0.015) / 0.06, 0, 1)
        bw = bw * bw * (3 - 2 * bw) * np.clip(1 - g("L UpperArm", "R UpperArm") * 2, 0, 1)
        zz = np.linspace(1.12, 1.48, 361)
        by = np.interp(
            zz,
            [
                1.13,
                1.165,
                1.18,
                1.204,
                1.229,
                1.254,
                1.272,
                1.290,
                1.307,
                1.318,
                1.330,
                1.342,
                1.357,
                1.372,
                1.39,
            ],
            [
                0,
                0,
                0.0025,
                0.008,
                0.013,
                0.0175,
                0.019,
                0.0155,
                0.008,
                0.003,
                -0.001,
                -0.003,
                -0.003,
                -0.001,
                0,
            ],
        )
        kb = np.hanning(15)
        kb /= kb.sum()
        by = np.convolve(np.pad(by, 7, "edge"), kb, "valid")
        c[:, 1] -= np.interp(c[:, 2], zz, by, 0, 0) * bw
    # glutes: a little fuller
    e = sum(bump(x, z, s * 0.075, 0.925, 0.10, 0.11, 0.09) for s in (1, -1))
    c[:, 1] += 0.012 * e * np.clip((y - 0.02) / 0.05, 0, 1)
    return c


get = lambda o: np.array([v.co for v in o.data.vertices])


def put(o, c):
    o.data.vertices.foreach_set("co", c.ravel())
    o.data.update()


for o in (up, lo):
    put(o, reshape(get(o), group(o)))
ks = [m.name[2:] for m in up.data.materials]


def thicken(o, part, t, relax=0):
    """Cuts a garment loose from the skin, lifts it by t and closes the edge back to the skin."""
    i = ks.index(part)
    bm = bmesh.new()
    bm.from_mesh(o.data)
    fs = [f for f in bm.faces if f.material_index == i]
    bmesh.ops.split(bm, geom=fs)
    fs = [f for f in bm.faces if f.material_index == i]
    vs = once(v for f in fs for v in f.verts)
    bm.normal_update()
    bd = {v for v in vs if any(e.is_boundary for e in v.link_edges)}
    if relax:
        for _ in range(relax):
            bmesh.ops.smooth_vert(
                bm,
                verts=[v for v in vs if v not in bd],
                factor=0.5,
                use_axis_x=True,
                use_axis_y=True,
                use_axis_z=True,
            )
        bm.normal_update()
    N = {v: v.normal.copy() for v in vs}
    if part == "tank":  # one even direction along the edge, or thin faces there make it ragged
        nb = {}
        for e in bm.edges:
            if e.is_boundary and e.verts[0] in bd and e.verts[1] in bd:
                a_, b_ = e.verts
                nb.setdefault(a_, []).append(b_)
                nb.setdefault(b_, []).append(a_)
        for v in nb:
            w = [x for x in (e.other_vert(v) for e in v.link_edges) if x not in bd]
            if w:
                N[v] = sum((x.normal for x in w), Vector()).normalized()
        for _ in range(14):
            M_ = {v: (N[v] * 2 + sum((N[w] for w in n), Vector())).normalized() for v, n in nb.items()}
            N.update(M_)
    be = [e for e in once(e for f in fs for e in f.edges) if e.is_boundary]
    ex = bmesh.ops.extrude_edge_only(bm, edges=be)  # the rim stays on the skin, the garment moves off it
    for v in vs:
        v.co += N[v] * t
    for e in be:
        e.smooth = False
    if part == "shorts":
        for v in vs:
            if v in bd and v.co.z < 0.90:
                v.co.z = 0.7625
    for f in ex["geom"]:
        if isinstance(f, bmesh.types.BMFace):
            f.material_index = i
    bmesh.ops.recalc_face_normals(bm, faces=[f for f in bm.faces if f.material_index == i])
    settle(bm)
    bm.to_mesh(o.data)
    bm.free()


# the shorts' upper edge follows the tank's waist
cu = get(up)
tk = np.unique([v for p in up.data.polygons if p.material_index == ks.index("tank") for v in p.vertices])
q = cu[tk]
q = q[(q[:, 2] < 1.10)]
O = np.array([0, 0.012])
ang = np.arctan2(q[:, 0], -(q[:, 1] - O[1]))
r = np.hypot(q[:, 0], q[:, 1] - O[1])
o_ = np.argsort(ang)
an = np.r_[ang[o_] - 2 * np.pi, ang[o_], ang[o_] + 2 * np.pi]
rn = np.tile(r[o_], 3)
gg = np.linspace(-np.pi, np.pi, 181)
rg = np.array([np.average(rn, weights=np.exp(-0.5 * ((an - g) / 0.12) ** 2)) for g in gg])
cl = get(lo)
z = cl[:, 2]
ed = cl[np.abs(z - (1.089)) < 0.012]
ae = np.arctan2(ed[:, 0], -(ed[:, 1] - O[1]))
re = np.hypot(ed[:, 0], ed[:, 1] - O[1])
eg = np.array(
    [
        np.average(
            np.tile(re, 3),
            weights=np.exp(-0.5 * ((np.r_[ae - 2 * np.pi, ae, ae + 2 * np.pi] - g) / 0.12) ** 2),
        )
        for g in gg
    ]
)
a = np.arctan2(cl[:, 0], -(cl[:, 1] - O[1]))
f = np.interp(a, gg, rg / eg)
w = np.clip((z - 0.98) / 0.10, 0, 1)
w = w * w * (3 - 2 * w)
f = 1 + w * (f - 1)
cl[:, 0] *= f
cl[:, 1] = O[1] + (cl[:, 1] - O[1]) * f
put(lo, cl)
print("## waist fit", (rg / eg).min().round(3), (rg / eg).max().round(3))
# level the hem before it gets its edge
cl = get(lo)
m = np.abs(cl[:, 2] - 0.765) < 0.0035
cl[m, 2] = 0.765
put(lo, cl)
# her neck meets the body's neck
Cn = np.array([0, 0.055])
NZ = 1.487


def ringr(c):
    q = c[np.abs(c[:, 2] - NZ) < 0.0015]
    a = np.arctan2(q[:, 0], -(q[:, 1] - Cn[1]))
    r = np.hypot(q[:, 0], q[:, 1] - Cn[1])
    i = np.argsort(a)
    return lambda t: np.interp(t, np.r_[a[i] - 2 * np.pi, a[i], a[i] + 2 * np.pi], np.tile(r[i], 3)), len(q)


(ru, n1), (rh, n2) = ringr(get(up)), ringr(get(hd))
kb = hd.data.shape_keys.key_blocks
c = get(hd)
a = np.arctan2(c[:, 0], -(c[:, 1] - Cn[1]))
f = ru(a) / rh(a)
w = np.clip((1.545 - c[:, 2]) / (1.545 - NZ), 0, 1) * (c[:, 2] < 1.545)
w = w * w * (3 - 2 * w)
d = np.zeros_like(c)
d[:, 0] = c[:, 0] * w * (f - 1)
d[:, 1] = (c[:, 1] - Cn[1]) * w * (f - 1)
print("## neck ring", n1, n2, f[w > 0.9].min().round(3), f[w > 0.9].max().round(3))
for k in kb:
    q = np.empty(len(c) * 3)
    k.data.foreach_get("co", q)
    k.data.foreach_set("co", (q.reshape(-1, 3) + d).ravel())
put(hd, c + d)
# lay the lower edge of the head's neck exactly on the body's neck, with enough points to follow it
bm = bmesh.new()
bm.from_mesh(hd.data)
be = [e for e in bm.edges if e.is_boundary and all(abs(v.co.z - NZ) < 0.0015 for v in e.verts)]
bmesh.ops.subdivide_edges(bm, edges=be, cuts=3)
bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])

Bt = BVHTree.FromPolygons([v.co[:] for v in up.data.vertices], [list(p.vertices) for p in up.data.polygons])
lays = [bm.verts.layers.shape[n] for n in bm.verts.layers.shape.keys()]
for v in bm.verts:
    if v.is_boundary and abs(v.co.z - NZ) < 0.0015:
        old = v.co.copy()
        q = Bt.find_nearest(Vector((old.x, old.y, NZ - 0.005)))
        new = q[0] + q[1] * 0.00015
        for l in lays:
            v[l] = v[l] + (new - old)
        v.co = new
bm.to_mesh(hd.data)
bm.free()
cu = get(up)
m = cu[:, 2] > NZ - 0.0012
e_ = cu[m] - np.r_[Cn, NZ]
e_[:, 2] = 0
cu[m] -= e_ / np.linalg.norm(e_, axis=1, keepdims=True) * 0.003
put(up, cu)  # the body's cut edge goes under the head's skin
# relax the old neckline's folded lip into one smooth piece of cloth
it, i2 = ks.index("tank"), ks.index("tank2")
bm = bmesh.new()
bm.from_mesh(up.data)
cl = [f for f in bm.faces if f.material_index in (it, i2)]
old = np.array([v.co[:] for v in once(v for f in cl if f.material_index == i2 for v in f.verts)])
vs = []
for v in once(v for f in cl for v in f.verts):
    if (
        any(f.material_index not in (it, i2) for f in v.link_faces)
        or v.co.y > 0.03
        or abs(v.co.x) > 0.10
        or v.co.z < 1.24
    ):
        continue
    if np.linalg.norm(old - np.array(v.co), axis=1).min() < 0.028:
        vs.append(v)
print("## relaxed", len(vs), "from new cloth", len(old))
for _ in range(400):
    q = [sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges) for v in vs]
    for v, p in zip(vs, q):
        v.co = p
for f in cl:
    f.material_index = it
eb = [
    e
    for e in bm.edges
    if len(e.link_faces) == 2
    and sum(f.material_index == it for f in e.link_faces) == 1
    and all(v.co.z > 1.12 for v in e.verts)
]
nb = {}
for e in eb:
    a, b = e.verts
    nb.setdefault(a, []).append(b)
    nb.setdefault(b, []).append(a)
for _ in range(12):
    q = {v: (n[0].co + n[1].co) / 2 for v, n in nb.items() if len(n) == 2}
    for v, p in q.items():
        v.co = v.co.lerp(p, 0.5)
ST = np.array(
    [
        f.calc_center_median()[:]
        for f in bm.faces
        if f.material_index == it and f.calc_center_median().z > 1.33
    ]
)  # STRAP: flatten the old straps into the shoulders
vs = []
for v in bm.verts:
    if v.is_boundary or v.co.z < 1.29 or abs(v.co.x) > 0.20:
        continue
    d = np.linalg.norm(ST - np.array(v.co), axis=1).min()
    if d < 0.030:
        vs.append((v, min(1, (0.030 - d) / 0.012)))
print("## strap", len(vs))
for _ in range(45):
    q = [
        v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), 0.6 * w)
        for v, w in vs
    ]
    for (v, w), p in zip(vs, q):
        v.co = p


def evenweights(bm, sel, n):  # neighbouring points move together: no creases when she bends
    dl = bm.verts.layers.deform.active
    vs = [(v, w) for v, w in ((v, sel(v.co)) for v in bm.verts) if w > 0.01]
    for _ in range(n):
        new = []
        for v, w in vs:
            d = {}
            m = len(v.link_edges)
            for e in v.link_edges:
                for k, x in e.other_vert(v)[dl].items():
                    d[k] = d.get(k, 0) + x / m
            a = dict(v[dl].items())
            new.append({k: (1 - 0.6 * w) * a.get(k, 0) + 0.6 * w * d.get(k, 0) for k in set(a) | set(d)})
        for (v, _w), d in zip(vs, new):
            v[dl].clear()
            s_ = sum(d.values())
            for k, x in d.items():
                if x > 1e-4:
                    v[dl][k] = x / s_


evenweights(bm, lambda c: min(1, max(0, (c.z - 1.27) / 0.05)) * min(1, max(0, (0.20 - abs(c.x)) / 0.03)), 40)
vs = [
    (v, min(1, (abs(v.co.x) - 0.13) / 0.03, (0.29 - abs(v.co.x)) / 0.04, (v.co.z - 1.33) / 0.03))
    for v in bm.verts
    if not v.is_boundary and 0.13 < abs(v.co.x) < 0.29 and v.co.z > 1.33
]  # DELT: rounder shoulders
for _ in range(14):
    q = [
        v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), 0.5 * w)
        for v, w in vs
    ]
    for (v, w), p in zip(vs, q):
        v.co = p
bm.to_mesh(up.data)
bm.free()
# TRAP: the shoulder muscle slopes up into the neck, as on the sheet, so the neck reads shorter
cu = get(up)
ax_ = np.abs(cu[:, 0])
s3 = lambda q: np.clip(q, 0, 1) ** 2 * (3 - 2 * np.clip(q, 0, 1))
tw = (
    s3((ax_ - 0.030) / 0.040)
    * s3((0.165 - ax_) / 0.080)
    * s3((cu[:, 2] - 1.395) / 0.045)
    * s3((cu[:, 1] - 0.025) / 0.035)
    * s3((0.150 - cu[:, 1]) / 0.040)
)
cu[:, 2] += 0.013 * tw
put(up, cu)
print("## trap points", int((tw > 0.05).sum()))
# the smoothing of the old neckline and straps flattened the upper chest: lay it on the round form again
cu = get(up)
bb = (cu[:, 1] < 0.02) & (np.abs(cu[:, 0]) < 0.165) & (cu[:, 2] > 1.22) & (cu[:, 2] < 1.44)
q = cu[bb]
bt = chestH(q[:, 0], q[:, 2], basey(q[:, 0], q[:, 2])) - q[:, 1]
bw = (
    s3((0.128 - np.abs(q[:, 0])) / 0.045)
    * s3((bt + 0.050) / 0.022)
    * s3((q[:, 2] - 1.22) / 0.03)
    * s3((0.02 - q[:, 1]) / 0.03)
)
print("## upper chest cm", (bt * bw * 100).min().round(1), (bt * bw * 100).max().round(1))
q[:, 1] += np.clip(bt, -0.05, 0.012) * bw
cu[bb] = q
put(up, cu)
# the tank top: a new layer cut from the body's own surface along drawn curves
top = up.copy()
top.data = up.data.copy()
top.name = "Top"
bpy.context.scene.collection.objects.link(top)
sm = lambda x: min(1, max(0, x)) ** 2 * (3 - 2 * min(1, max(0, x)))


def neckf(c):
    b_ = 0.098 + (0.050 - 0.098) * sm((c.y - 0.035) / 0.06)
    dz = max(0, 1.474 - c.z)
    return ((abs(c.x) / 0.089) ** 5 + (dz / b_) ** 5) ** (1 / 5) - 1 if c.z < 1.474 else abs(c.x) / 0.089 - 1


def armf(c):
    xa = (
        float(
            np.interp(
                c.z,
                [1.285, 1.315, 1.343, 1.364, 1.389, 1.414, 1.44],
                [0.150, 0.143, 0.136, 0.130, 0.121, 0.113, 0.112],
            )
        )
        - 0.026 * sm((c.y + 0.035) / 0.03) * sm((1.35 - c.z) / 0.03)
        + 0.030 * max(0, (1.275 - c.z) / 0.02) ** 2
    )
    return (xa - abs(c.x)) / 0.1


bm = bmesh.new()
bm.from_mesh(top.data)
keepm = {it, ks.index("skinU"), ks.index("neck")}
bmesh.ops.delete(
    bm,
    geom=[
        f
        for f in bm.faces
        if f.material_index not in keepm
        or f.calc_center_median().z < 1.05
        or abs(f.calc_center_median().x) > 0.25
    ],
    context="FACES",
)
lowskin = [
    f
    for f in bm.faces
    if f.material_index != it and f.calc_center_median().z < 1.20 and abs(f.calc_center_median().x) > 0.19
]
bmesh.ops.delete(bm, geom=lowskin, context="FACES")
for fn in (neckf, armf):
    val = {v: fn(v.co) for v in bm.verts}
    new = []
    for e in list(bm.edges):
        a, b = e.verts
        x, y = val[a], val[b]
        if x * y < 0:
            t_ = x / (x - y)
            if t_ < 0.12:
                a.co = a.co.lerp(b.co, t_)
                val[a] = 0
            elif t_ > 0.88:
                b.co = a.co.lerp(b.co, t_)
                val[b] = 0
            else:
                _, v = bmesh.utils.edge_split(e, a, t_)
                val[v] = 0
                new.append(v)
    bmesh.ops.connect_verts(bm, verts=[v for v in bm.verts if val.get(v, 1) == 0])
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bmesh.ops.delete(
        bm, geom=[f for f in bm.faces if sum(val.get(v, 0) for v in f.verts) <= 1e-9], context="FACES"
    )
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
seen = set()
best = []  # one piece only
for v in bm.verts:
    if v in seen:
        continue
    st = [v]
    seen.add(v)
    c_ = [v]
    while st:
        for e in st.pop().link_edges:
            for w in e.verts:
                if w not in seen:
                    seen.add(w)
                    st.append(w)
                    c_.append(w)
    best.append(c_)
best.sort(key=len)
bmesh.ops.delete(bm, geom=[v for c_ in best[:-1] for v in c_], context="VERTS")
for _ in range(34):  # even edges, sliding along the body
    nb = {}
    for e in bm.edges:
        if e.is_boundary and e.verts[0].co.z > 1.12:
            a, b = e.verts
            nb.setdefault(a, []).append(b)
            nb.setdefault(b, []).append(a)
    q = {v: (n[0].co + n[1].co) / 2 for v, n in nb.items() if len(n) == 2}
    for v, p in q.items():
        v.co = v.co.lerp(p, 0.5)

UB = BVHTree.FromPolygons([v.co[:] for v in up.data.vertices], [list(p.vertices) for p in up.data.polygons])


def lift(vs_, h, snap=False):  # the trim rests on the skin, never under it
    n_ = 0
    for v in vs_:
        p, n, _, d = UB.find_nearest(v.co)
        if p is None or d > 0.03:
            continue
        g = (v.co - p).dot(n)
        if g < h or snap and g < 0.02:
            v.co += n * (h - g)
            n_ += 1
    return n_


ed = [v for v in bm.verts if v.is_boundary and v.co.z > 1.12]
r1 = {w for v in ed for e in v.link_edges for w in e.verts}
r2 = {w for v in r1 for e in v.link_edges for w in e.verts}
for _ in range(70):  # the edge line, evened out and laid on the skin
    nb = {}
    for e in bm.edges:
        if e.is_boundary and e.verts[0].co.z > 1.12:
            a, b = e.verts
            nb.setdefault(a, []).append(b)
            nb.setdefault(b, []).append(a)
    q = {v: (n[0].co + n[1].co) / 2 for v, n in nb.items() if len(n) == 2}
    for v, p in q.items():
        v.co = v.co.lerp(p, 0.5)
    if _ % 5 == 4:
        lift(ed, 0.0008, True)
for v in ed:
    v.co = v.co
print("## trim lifted", lift(r2 - set(ed), 0.0014))
chest = (
    lambda c: min(1, max(0, (0.03 - c.y) / 0.03))
    * min(1, max(0, (c.z - 1.17) / 0.04))
    * min(1, max(0, (1.452 - c.z) / 0.03))
    * min(1, max(0, (0.165 - abs(c.x)) / 0.02))
)  # finer cloth over the chest: a round outline, no facets
bmesh.ops.subdivide_edges(
    bm,
    edges=[e for e in bm.edges if not e.is_boundary and all(chest(v.co) > 0.05 for v in e.verts)],
    cuts=1,
    smooth=0,
    use_grid_fill=True,
)
bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
vs = [(v, chest(v.co)) for v in bm.verts if not v.is_boundary and chest(v.co) > 0.01]
X = np.array([v.co for v, w in vs])
Yb = basey(X[:, 0], X[:, 2])
Yt = chestH(X[:, 0], X[:, 2], Yb)
Yt = X[:, 1] + np.clip(Yt - X[:, 1], -0.06, 0.02) * np.clip((0.130 - np.abs(X[:, 0])) / 0.03, 0, 1)
print("## chest move cm", ((Yt - X[:, 1]) * 100).min().round(1), ((Yt - X[:, 1]) * 100).max().round(1))
for (v, w), t_ in zip(vs, Yt):
    v.co.y += (t_ - v.co.y) * min(1, max(0, (1.45 - v.co.z) / 0.04)) * w
for i_ in range(16):
    k_ = 0.5 if i_ % 2 == 0 else -0.5
    q = [
        v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), k_ * w)
        for v, w in vs
    ]
    for (v, w), p in zip(vs, q):
        v.co = p
tri = lambda x, a, b, c, d: sm(min((x - a) / (b - a), (d - x) / (d - c)))
sv = [
    (
        v,
        tri(abs(v.co.x), 0.075, 0.10, 0.17, 0.19)
        * tri(v.co.y, -0.085, -0.05, 0.06, 0.12)
        * tri(v.co.z, 1.14, 1.20, 1.265, 1.31),
    )
    for v in bm.verts
    if not v.is_boundary
]
sv = [(v, w) for v, w in sv if w > 0.01]  # the fold at the side of the chest is soft, not a line
bm.normal_update()
o_ = {v: (v.co.copy(), v.normal.copy()) for v, w in sv}
for i_ in range(160):
    q = [
        v.co.lerp(
            sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges),
            (0.5 if i_ % 2 == 0 else -0.49) * w,
        )
        for v, w in sv
    ]
    for (v, w), p in zip(sv, q):
        v.co = p
for v, w in sv:
    c_, n_ = o_[v]
    v.co = c_ + n_ * (v.co - c_).dot(n_)
sw = [
    (
        v,
        tri(abs(v.co.x), 0.080, 0.098, 0.17, 0.19)
        * tri(v.co.y, -0.085, -0.050, 0.050, 0.090)
        * tri(v.co.z, 1.170, 1.200, 1.250, 1.280),
    )
    for v in bm.verts
    if not v.is_boundary
]
sw = [(v, w) for v, w in sw if w > 0.01]  # the old body's crease there folded over itself: open it
for i_ in range(45):
    q = [
        v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), 0.5 * w)
        for v, w in sw
    ]
    for (v, w), p in zip(sw, q):
        v.co = p
ed = [v for v in bm.verts if v.is_boundary and v.co.z > 1.12]
r1 = {w for v in ed for e in v.link_edges for w in e.verts}
r2 = {w for v in r1 for e in v.link_edges for w in e.verts}
r3 = {w for v in r2 for e in v.link_edges for w in e.verts}
r4 = {w for v in r3 for e in v.link_edges for w in e.verts}
r2 = r4  # the edge line moved, so the cloth behind it follows or it folds over the edge
for _ in range(40):  # the edge runs in one even line
    nb = {}
    for e in bm.edges:
        if e.is_boundary and e.verts[0].co.z > 1.12:
            a, b = e.verts
            nb.setdefault(a, []).append(b)
            nb.setdefault(b, []).append(a)
    q = {v: (n[0].co + n[1].co) / 2 for v, n in nb.items() if len(n) == 2}
    for v, p in q.items():
        v.co = v.co.lerp(p, 0.5 if _ % 2 == 0 else -0.42)
for _ in range(30):  # no pleats next to the edge
    q = [
        (v, v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), 0.5))
        for v in r2
        if not v.is_boundary
    ]
    for v, p in q:
        v.co = p
    lift(r2 - set(ed), 0.0014)
for f in bm.faces:
    f.material_index = it
bm.to_mesh(top.data)
bm.free()
print("## top faces", len(top.data.polygons))


def edgepts(o):
    c = {}
    for p in o.data.polygons:
        for k in p.edge_keys:
            c[k] = c.get(k, 0) + 1
    P = [o.data.vertices[i].co for k, n in c.items() if n == 1 for i in k]
    return [p.copy() for p in P if p.z > 1.12]


EP = edgepts(top)
KT = KDTree(len(top.data.vertices))
[KT.insert(v.co, i) for i, v in enumerate(top.data.vertices)]
KT.balance()
KE = KDTree(len(EP))
[KE.insert(p, i) for i, p in enumerate(EP)]
KE.balance()

TB = BVHTree.FromPolygons([v.co[:] for v in top.data.vertices], [list(p.vertices) for p in top.data.polygons])
bm = bmesh.new()
bm.from_mesh(up.data)  # the body under it: skin near the edges, nothing deep inside


def under(f):  # skin that the cloth hides
    c = f.calc_center_median()
    p, _n, _i, d = TB.find_nearest(c)
    a = abs(c.x)
    if c.z < 1.16 and a < 0.17:
        return True
    if a < 0.215 and 1.28 < c.z < 1.37 and a < 0.175 and KE.find(p)[2] > 0.007 and d < 0.022:
        return True
    return KE.find(c)[2] > 0.013 and d < (0.022 if c.z < 1.29 and a < 0.155 else 0.006)


bmesh.ops.delete(bm, geom=[f for f in bm.faces if under(f)], context="FACES")
for v in bm.verts:  # skin covered by the trim sinks 3 mm, so it can't show through
    p, n, _, d = TB.find_nearest(v.co)
    if p is None or d > 0.02 or v.co.z < 1.12:
        continue
    k = KE.find(p)[2]
    w = min(1, max(0, (k - 0.006) / 0.008))
    s_ = 1 if n.dot(v.co - Vector((0, 0, v.co.z))) > 0 else -1
    if 1.27 < v.co.z < 1.38 and 0.12 < abs(v.co.x) < 0.22 and k > 0.002:
        v.co = v.co.lerp(
            p - n * s_ * 0.007, min(1, (k - 0.002) / 0.004)
        )  # the armpit bends most: skin there goes well behind the trim
    elif w > 0 and KE.find(v.co)[2] > 0.006:
        v.co -= n * s_ * 0.003 * w
vs = [
    v
    for v in bm.verts
    if not v.is_boundary
    and 1.27 < v.co.z < 1.38
    and 0.10 < abs(v.co.x) < 0.185
    and KE.find(v.co)[2] < 0.022
    and KE.find(TB.find_nearest(v.co)[0])[2] < 0.0032
]  # no pucker where the armhole turns
for _ in range(10):
    q = [
        v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), 0.5)
        for v in vs
    ]
    for v, p in zip(vs, q):
        v.co = p
bm.to_mesh(up.data)
bm.free()
thicken(top, "tank", 0.0030, 2)
thicken(lo, "shorts", 0.0055, 3)


def evenrim(o, n=160):  # both lines of the trim's rim, the one on the skin and the outer corner, run evenly
    bm = bmesh.new()
    bm.from_mesh(o.data)
    B = [e for e in bm.edges if e.is_boundary and min(v.co.z for v in e.verts) > 1.12]
    bv = {v for e in B for v in e.verts}
    C = [
        e
        for e in bm.edges
        if not e.is_boundary
        and not e.smooth
        and min(v.co.z for v in e.verts) > 1.12
        and not any(v in bv for v in e.verts)
    ]
    print("## rim lines", len(B), len(C))
    mv = 0
    for L in (B, C):
        nb = {}
        for e in L:
            a, b = e.verts
            nb.setdefault(a, []).append(b)
            nb.setdefault(b, []).append(a)
        nb = {v: w for v, w in nb.items() if len(w) == 2}
        o0 = {v: v.co.copy() for v in nb}
        for i in range(n):
            q = {v: (w[0].co + w[1].co) / 2 for v, w in nb.items()}
            for v, p in q.items():
                v.co = v.co.lerp(p, 0.5 if i % 2 == 0 else -0.47)
        mv = max([mv] + [(v.co - c).length for v, c in o0.items()])
    print("## rim moved mm", round(mv * 1000, 2))
    bm.to_mesh(o.data)
    bm.free()


evenrim(top)
for o in (up, lo, hd, top):
    o.data.polygons.foreach_set("use_smooth", [True] * len(o.data.polygons))
for o in (up, lo):
    print("##", o.name, sum(len(p.vertices) - 2 for p in o.data.polygons))
bpy.ops.wm.save_as_mainfile(filepath=str(WORK / "2_shape.blend"))
