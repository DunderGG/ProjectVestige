# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 5: welds the head onto the body, one surface through the neck. Writes 5_head.blend.

The head is Google's GNM head model (Apache-2.0) fitted to the sheet, kept as data/farmer_head.fbx. Also made
here: the tie, the ears, fuller lips, the lashes, and how open each point of the face is to its surroundings
(openness.npy). Needs the files of make_shoes.py and lay_hair.py. Takes the face's picture out of the head's file
(head_picture.png).
"""

import math

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import bmesh
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import numpy as np

from farmer.common import HEAD, WORK, once

CUT = 1.478
S = 1.03
place = lambda p: (np.asarray(p) - [0.0003, -0.010, 0.1695]) * S + [0, 0.063, 1.484]
bpy.ops.wm.open_mainfile(filepath=str(WORK / "3_shoes.blend"))
bpy.data.objects.remove(bpy.data.objects["Female_Adult_01"])
up = bpy.data.objects["Sports_Female_02"]
b = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=str(HEAD))
hd = (set(bpy.data.objects) - b).pop()
hd.name = "Head"
picture = next(
    image for image in bpy.data.images if image.size[0] == 2048
)  # the face painted from the sheet, for the next step
picture.filepath_raw = str(WORK / "head_picture.png")
picture.file_format = "PNG"
picture.save()
c = np.array([hd.matrix_world @ v.co for v in hd.data.vertices])
hd.parent = None
hd.matrix_world = Matrix.Identity(4)
hd.data.vertices.foreach_set("co", place(c).ravel())
hd.data.update()
for n_ in ("custom_normal", "sharp_edge", "sharp_face"):
    if n_ in hd.data.attributes:
        hd.data.attributes.remove(hd.data.attributes[n_])
# materials: head, eyes
g0 = c
hd.data.materials.clear()
[hd.data.materials.append(bpy.data.materials.new(n)) for n in ("P_ghead", "P_eyes")]


def comps(me):
    p = list(range(len(me.vertices)))

    def f(a):
        while p[a] != a:
            p[a] = p[p[a]]
            a = p[a]
        return a

    for e in me.edges:
        p[f(e.vertices[0])] = f(e.vertices[1])
    return np.array([f(i) for i in range(len(p))])


EY = []
GAZE = math.radians(4.5)
CG, SG = math.cos(GAZE), math.sin(GAZE)  # irises sat too far in: the eyes looked crossed
r = comps(hd.data)
ids, cnt = np.unique(r, return_counts=True)
uv = hd.data.uv_layers[0].data
co = place(c)
for k in ids[np.argsort(-cnt)][1:]:
    q = co[r == k]
    m = (q.max(0) + q.min(0)) / 2
    R = (q[:, 2].max() - q[:, 2].min()) / 2
    EY.append((m, R))
    print("## eye", m.round(4), round(R, 4), "front", q[:, 1].min().round(4))
    for p in hd.data.polygons:
        if r[p.vertices[0]] == k:
            p.material_index = 1
            for v, l in zip(p.vertices, p.loop_indices):
                qx = (co[v][0] - m[0]) * CG + np.sign(m[0]) * (co[v][1] - m[1]) * SG
                uv[l].uv = (0.5 + qx / R * 0.48, 0.5 + (co[v][2] - m[2]) / R * 0.48)


# the hair tie: a brown fabric band, as on the sheet
def band():
    z = np.load(WORK / "tie.npz")
    c = place(z["tie"][None])[0]
    ax = z["AX"]
    u = np.cross(ax, [1, 0, 0])
    u /= np.linalg.norm(u)
    v = np.cross(ax, u)
    vs = []
    fs = []
    NA_, NB = 72, 14
    rg = np.random.default_rng(2)
    ph = rg.uniform(0, 6.28, 4)
    for i in range(NA_):
        t = 2 * math.pi * i / NA_
        rip = 0.00035 * math.sin(9 * t + ph[0]) + 0.00025 * math.sin(14 * t + ph[1])
        w = 0.0082 + 0.0006 * math.sin(3 * t + ph[2])
        o = 0.0007 * math.sin(2 * t + ph[3])
        for k in range(NB):
            a = 2 * math.pi * k / NB
            ca, sa = math.cos(a), math.sin(a)
            r = 0.0128 + 0.0024 * np.sign(ca) * abs(ca) ** 0.6 + rip * (ca > 0)
            h = w * np.sign(sa) * abs(sa) ** 0.6 + o
            r += 0.0004 * math.cos(h / 0.0082 * 9.5) * (ca > 0.2)
            vs.append(c + (u * math.cos(t) + v * math.sin(t)) * r * 1.03 + ax * h)
            fs.append(
                (
                    i * NB + k,
                    ((i + 1) % NA_) * NB + k,
                    ((i + 1) % NA_) * NB + (k + 1) % NB,
                    i * NB + (k + 1) % NB,
                )
            )
    return vs, fs


# the ear's folds: rim, groove, inner ridge with its two arms, the flap in front of the canal, a deeper bowl, a rounder lobe
def ears():
    bm = bmesh.new()
    bm.from_mesh(hd.data)
    bm.normal_update()
    inear = lambda c: abs(c.x) > 0.064 and 0.034 < c.y < 0.073 and 1.556 < c.z < 1.625
    bmesh.ops.subdivide_edges(
        bm,
        edges=[e for e in bm.edges if all(inear(v.co) and abs(v.co.x) > 0.069 for v in e.verts)],
        cuts=2,
        smooth=0.6,
        use_grid_fill=True,
    )
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.normal_update()

    def seg(p, line):  # distance to a drawn line (side view, mm)
        L = np.array(line, float)
        d = np.full(len(p), 1e9)
        for a, b in zip(L[:-1], L[1:]):
            t = np.clip(((p - a) @ (b - a)) / ((b - a) @ (b - a)), 0, 1)
            d = np.minimum(d, np.linalg.norm(p - a - t[:, None] * (b - a), axis=1))
        return d

    G = lambda d, s: np.exp(-0.5 * (d / s) ** 2)
    for sx in (1, -1):
        vs = [v for v in bm.verts if inear(v.co) and v.co.x * sx > 0]
        P = np.array([v.co for v in vs])
        e = P[np.abs(P[:, 0]) > 0.082]
        print(
            "## ear side",
            sx,
            len(vs),
            "outline y",
            e[:, 1].min().round(4),
            e[:, 1].max().round(4),
            "z",
            e[:, 2].min().round(4),
            e[:, 2].max().round(4),
        )
        q = np.c_[P[:, 1] * 1000, P[:, 2] * 1000 - 1500]
        q[:, 0] += OFF.get(sx, (0, 0))[0]
        q[:, 1] += OFF.get(sx, (0, 0))[1]
        h = np.zeros(len(P))
        h -= 1.75 * G(
            seg(q, [(57, 76), (61.3, 84), (63, 92), (62.8, 101), (60.3, 108.5), (55, 112.5)]), 1.15
        )  # groove inside the rim
        h += 1.05 * G(
            seg(q, [(50, 80.5), (54.5, 82.5), (58, 88), (59, 95), (58.2, 100.5)]), 1.9
        )  # inner ridge
        fl = (
            np.clip((61 - q[:, 0]) / 3, 0, 1)
            * np.clip((q[:, 1] - 98) / 3, 0, 1)
            * np.clip((112 - q[:, 1]) / 3, 0, 1)
            * np.clip((q[:, 0] - 44) / 4, 0, 1)
        )
        FL.append((fl,))
        h += 0.35 * G(seg(q, [(58.2, 100.5), (56.2, 106), (53, 109.5)]), 1.5) + 0.5 * G(
            seg(q, [(58.2, 100.5), (54, 103), (49.5, 104)]), 1.5
        )
        h -= 0.7 * G(seg(q, [(55.5, 104.6), (52, 106.6)]), 0.9)
        h += 1.2 * G(seg(q, [(42, 100), (46.5, 96.5), (50.5, 95.5)]), 1.3)  # root of the rim, into the bowl
        h += 2.6 * G(
            np.hypot((q[:, 0] - 43.2) / 1.0, (q[:, 1] - 89.5) / 1.7), 2.0
        )  # flap in front of the canal
        h -= 2.4 * G(np.hypot(q[:, 0] - 49.5, (q[:, 1] - 88.5) * 1.1), 3.2)
        h -= 1.2 * G(np.hypot(q[:, 0] - 46.2, q[:, 1] - 81.5), 1.3)
        h += 1.0 * G(np.hypot(q[:, 0] - 46.5, q[:, 1] - 69.5), 4.0) + 0.6 * G(
            seg(q, [(66, 85), (67, 98), (63.5, 111), (56, 117.5), (48, 114)]), 1.6
        )
        floor = 0.0835 - 0.0010 * (q[:, 1] - 104) / 4 + 0.0012 * (q[:, 0] - 52) / 6
        ax_ = np.abs(P[:, 0])
        up_ = np.clip(floor - ax_, 0, 0.006) * fl * 0.72
        n = np.array([v.normal for v in vs])
        w = np.clip((n[:, 0] * sx + 0.05) / 0.45, 0, 1) * np.clip((np.abs(P[:, 0]) - 0.066) / 0.006, 0, 1)
        for v, a, b, u_ in zip(vs, h, w, up_):
            v.co.x += sx * (a * b * 0.001 + u_ * min(1, b * 1.6))
            v.co.y -= 0.25 * a * b * 0.001
        for _ in range(5):  # rounds off steps from the coarse surface
            k = [
                (v, sum((e_.other_vert(v).co for e_ in v.link_edges), Vector()) / len(v.link_edges))
                for v in vs
                if not v.is_boundary
            ]
            for v, p in k:
                v.co = v.co.lerp(p, 0.35)
    bm.to_mesh(hd.data)
    bm.free()
    hd.data.update()


OFF = {}
FL = []
ears()
# fuller lips, and lashes along the upper lids
bm = bmesh.new()
bm.from_mesh(hd.data)
bm.verts.index_update()
bdv = [v for v in bm.verts if v.is_boundary]
mo = np.array([v.co[:] for v in bdv if abs(v.co.x) < 0.032 and v.co.y < -0.035 and v.co.z < 1.57])
zm = mo[np.abs(mo[:, 0]) < 0.012][:, 2].mean()
print(
    "## mouth line",
    mo.shape,
    zm.round(4),
    mo[:, 0].min().round(3),
    mo[:, 0].max().round(3),
    "y",
    mo[:, 1].min().round(3),
)
co = g_co = np.array([v.co for v in bm.verts])
x, y, z = co.T
dz = z - zm
hw = 0.0275
wx = np.clip(1 - (x / hw) ** 2, 0, 1)
wz = np.clip(1 - (np.abs(dz) / 0.024) ** 2, 0, 1) ** 2
fr = y < -0.03
co[:, 2] += fr * wx**0.6 * wz * dz * 0.26
co[:, 1] -= (
    fr
    * wx**0.8
    * (
        0.0016 * np.exp(-0.5 * ((dz - 0.0055) / 0.004) ** 2)
        + 0.0021 * np.exp(-0.5 * ((dz + 0.0065) / 0.0045) ** 2)
    )
)
for v, q in zip(bm.verts, co):
    v.co = q
LV = []
for sx in (1, -1):
    ec, eR = [(np.array(k0), r0) for k0, r0 in EY if k0[0] * sx > 0][0]
    Bh = BVHTree.FromPolygons([v.co[:] for v in bm.verts], [[v.index for v in f.verts] for f in bm.faces])
    isE = [f.material_index == 1 for f in bm.faces]
    top = []
    c0 = ec
    for xx in np.linspace(-0.0165, 0.0165, 45):
        prev = None
        seen = False
        for zz in np.linspace(0.014, -0.012, 131):
            h_ = Bh.ray_cast(Vector((ec[0] + xx, -0.12, ec[2] + zz)), Vector((0, 1, 0)))
            if h_[0] and isE[h_[2]]:
                if prev is not None:
                    top.append(prev)
                    seen = True
                break
            if h_[0]:
                prev = np.array(h_[0])
    top = np.array(top)
    print("## lid", len(top), (top.min(0) - ec).round(4), (top.max(0) - ec).round(4))
    k_ = np.hanning(7)
    k_ /= k_.sum()
    top = np.stack(
        [np.convolve(np.r_[[top[0, j]] * 3, top[:, j], [top[-1, j]] * 3], k_, "valid") for j in range(3)], 1
    )
    LV.append((sx, c0, np.array(top)))
bm.to_mesh(hd.data)
bm.free()
rg = np.random.default_rng(3)
vs, fs = [], []
for sx, c0, top in LV:
    o_ = np.argsort(top[:, 0] * sx)
    top = top[o_]
    u = np.r_[0, np.cumsum(np.linalg.norm(np.diff(top, axis=0), axis=1))]
    T_ = u[-1]
    for i in range(120):
        t = np.clip((i + rg.uniform(-0.4, 0.4)) / 119, 0.06, 1)
        p = np.array([np.interp(t * T_, u, top[:, j]) for j in range(3)]) + [0, -0.0004, 0.0002]
        L_ = (
            0.0040 + 0.0050 * np.sin(np.pi * min(t * 0.62 + 0.12, 1)) ** 1.0 + 0.0014 * (t > 0.6)
        ) * rg.uniform(0.75, 1.08)
        fan = (t - 0.42) * 1.25 + rg.normal(0, 0.10)
        d = np.array([sx * math.sin(fan), -math.cos(fan), -0.10])
        s_ = np.linspace(0, 1, 5)[:, None]
        P_ = p + d * L_ * s_ + np.array([0, 0, 1]) * L_ * 0.75 * s_**2
        sd = np.cross(d, [0, 0, 1])
        sd /= np.linalg.norm(sd)
        w_ = 0.00016 * (1 - s_) + 0.00002
        b0 = len(vs)
        vs += list(P_ - sd * w_) + list(P_ + sd * w_)
        fs += [(b0 + k, b0 + k + 1, b0 + k + 6, b0 + k + 5) for k in range(4)]
bm = bmesh.new()
bm.from_mesh(hd.data)
hd.data.materials.append(bpy.data.materials.new("P_glash"))
nv = [bm.verts.new(p) for p in vs]
for f in fs:
    bm.faces.new([nv[k] for k in f]).material_index = 2
vt, ft = band()
hd.data.materials.append(bpy.data.materials.new("P_gtie"))
nv = [bm.verts.new(p) for p in vt]
for f in ft:
    bm.faces.new([nv[k] for k in f]).material_index = 3
bm.normal_update()
bmesh.ops.recalc_face_normals(bm, faces=[f for f in bm.faces if f.material_index == 3])
bm.to_mesh(hd.data)
bm.free()
hd.data.update()
print("## lash quads", len(fs))


def cut(ob, z, sign):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.bisect_plane(
        bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0, z), plane_no=(0, 0, 1), dist=1e-5
    )
    bmesh.ops.delete(
        bm,
        geom=[
            f
            for f in bm.faces
            if (f.calc_center_median().z - z) * sign > 0
            and (sign < 0 or abs(f.calc_center_median().x) < 0.12)
        ],
        context="FACES",
    )
    bm.to_mesh(ob.data)
    bm.free()


cut(hd, CUT + 0.002, -1)
cut(up, CUT - 0.002, 1)
axis = lambda z: np.array([0, 0.063 - 0.37 * (z - 1.484)])


def loop(ob, z):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    L = [v.index for v in bm.verts if v.is_boundary and abs(v.co.z - z) < 2e-4 and abs(v.co.x) < 0.1]
    n = sum(1 for e in bm.edges if e.is_boundary and all(abs(v.co.z - z) < 2e-4 for v in e.verts))
    bm.free()
    return L, n


g = lambda o: np.array([v.co for v in o.data.vertices])
gg = np.linspace(-np.pi, np.pi, 181)


def pol(c, z):
    a = axis(z)
    return np.arctan2(c[..., 0], -(c[..., 1] - a[1])), np.hypot(c[..., 0], c[..., 1] - a[1])


def ring(ob, z):
    L, n = loop(ob, z)
    a, r = pol(g(ob)[L], z)
    i = np.argsort(a)
    print("## ring", ob.name, len(L), n, "r", r.min().round(3), r.max().round(3))
    y = np.interp(gg, np.r_[a[i] - 2 * np.pi, a[i], a[i] + 2 * np.pi], np.tile(r[i], 3))
    k = np.hanning(9)
    k /= k.sum()
    return np.convolve(np.r_[y[-5:-1], y, y[1:5]], k, "valid")


rh, rb = ring(hd, CUT + 0.002), ring(up, CUT - 0.002)
mean = 0.5 * rh + 0.5 * rb
sm = lambda x: np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1))
for ob, z0, rr, d in ((hd, CUT + 0.002, rh, 0.030), (up, CUT - 0.002, rb, 0.034)):
    c = g(ob)
    az = np.stack([axis(z) for z in c[:, 2]])
    a = np.arctan2(c[:, 0], -(c[:, 1] - az[:, 1]))
    w = 1 - sm(np.abs(c[:, 2] - z0) / d)
    w *= np.hypot(c[:, 0], c[:, 1] - az[:, 1]) < 0.085
    if ob is hd:
        w *= sm((c[:, 1] + 0.050) / 0.035)  # not the chin
    f = 1 + w * (np.interp(a, gg, mean / rr) - 1)
    on = np.abs(c[:, 2] - z0) < 2e-4
    on &= np.hypot(c[:, 0], c[:, 1] - az[:, 1]) < 0.085
    rad = np.hypot(c[:, 0], c[:, 1] - az[:, 1])
    f[on] = np.interp(a[on], gg, mean) / rad[on]
    c[:, 0] *= f
    c[:, 1] = az[:, 1] + (c[:, 1] - az[:, 1]) * f
    ob.data.vertices.foreach_set("co", c.ravel())
    ob.data.update()


# weights
def groups(ob, W):
    ob.vertex_groups.clear()
    for k, w in W.items():
        gr = ob.vertex_groups.new(name=k)
        for i in np.nonzero(w > 1e-4)[0]:
            gr.add([int(i)], float(w[i]), "REPLACE")


c = g(hd)
back = sm((c[:, 1] - 0.02) / 0.08)
wh = sm((c[:, 2] - (CUT + 0.002)) / (0.030 + 0.045 * back))
wh = np.maximum(wh, sm((0.002 - c[:, 1]) / 0.036))
groups(hd, {"Bip01 Head": wh, "Bip01 Neck": 1 - wh})  # the skin under the chin goes with the head
n = len(up.data.vertices)
W = {x.name: np.zeros(n) for x in up.vertex_groups}
for v in up.data.vertices:
    for x in v.groups:
        W[up.vertex_groups[x.group].name][v.index] += x.weight
c = g(up)
s = sum(W.values())
t = sm((c[:, 2] - 1.446) / (CUT - 0.002 - 1.446)) * sm((0.105 - np.hypot(c[:, 0], c[:, 1] - 0.065)) / 0.035)
for k in W:
    W[k] = W[k] / np.maximum(s, 1e-9) * (1 - t)
W["Bip01 Neck"] += t
groups(up, {k: w for k, w in W.items() if w.max() > 1e-3})
# join and close the last 4 mm with shared points
bpy.ops.object.select_all(action="DESELECT")
hd.data.uv_layers[0].name = up.data.uv_layers[0].name
hd.select_set(True)
up.select_set(True)
bpy.context.view_layer.objects.active = up
bpy.ops.object.join()
ks = [m.name for m in up.data.materials]
hi = ks.index("P_ghead")
bm = bmesh.new()
bm.from_mesh(up.data)
U = bm.loops.layers.uv.active
dl = bm.verts.layers.deform.active
A = [e for e in bm.edges if e.is_boundary and all(abs(v.co.z - (CUT + 0.002)) < 2e-4 for v in e.verts)]
B = [
    e
    for e in bm.edges
    if e.is_boundary and all(abs(v.co.z - (CUT - 0.002)) < 2e-4 and abs(v.co.x) < 0.1 for v in e.verts)
]
print("## edges", len(A), len(B))
va = once(v for e in A for v in e.verts)
uva = {}
for v in va:
    for l in v.link_loops:
        if l.face.material_index == hi:
            uva[v] = l[U].uv.copy()
r = bmesh.ops.bridge_loops(bm, edges=A + B)
fs = r["faces"]
print("## bridge", len(fs))
an = lambda v: math.atan2(v.co.x, -(v.co.y - axis(v.co.z)[1]))
srt = sorted((an(v), v) for v in va if v in uva) if 0 else sorted(((an(v), i) for i, v in enumerate(va)))
AN = np.array([x for x, _ in srt])
IX = [i for _, i in srt]
for f in fs:
    f.material_index = hi
    f.smooth = True
    top = [l for l in f.loops if l.vert in uva]
    for l in f.loops:
        if l.vert in uva:
            l[U].uv = uva[l.vert]
        else:
            j = int(np.argmin([(l.vert.co - t.vert.co).length for t in top]))
            l[U].uv = uva[top[j].vert]
cl = {ks.index(k) for k in ks if k in ("P_tank", "P_shorts")}


def relax(sel, n, z=True):
    W_ = [
        (v, w)
        for v, w in ((v, sel(v.co)) for v in bm.verts)
        if w > 0.01 and not v.is_boundary and not any(e.is_boundary for e in v.link_edges)
    ]
    for _ in range(n):
        q = [
            v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges), 0.5 * w)
            for v, w in W_
        ]
        for (v, _w), p_ in zip(W_, q):
            v.co = p_
    print("## relaxed", len(W_))


s1 = lambda x: max(0, min(1, x))
relax(
    lambda c: s1(
        1.35 - abs(c.z - CUT + 0.006 * (abs(c.x) > 0.03)) / (0.020 + 0.014 * s1((abs(c.x) - 0.03) / 0.02))
    )
    * (math.hypot(c.x, c.y - 0.065) < 0.095)
    * (c.y > -0.012 or c.z < CUT + 0.004),
    40,
)
relax(
    lambda c: s1((abs(c.x) - 0.030) / 0.012)
    * s1((0.084 - abs(c.x)) / 0.014)
    * s1((c.z - 1.455) / 0.015)
    * s1((1.515 - c.z) / 0.012)
    * (c.y > 0.0),
    110,
)  # the side of the neck runs into the shoulder in one line
relax(
    lambda c: s1((0.050 - abs(c.x)) / 0.015)
    * s1((c.y + 0.036) / 0.014)
    * s1((0.012 - c.y) / 0.012)
    * s1((1.512 - c.z) / 0.006)
    * s1((c.z - 1.480) / 0.006),
    12,
)  # under the chin
relax(lambda c: s1(1.5 - math.hypot(abs(c.x) - 0.068, c.z - 1.305) / 0.030) * (c.y < 0.02), 14)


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


evenweights(
    bm,
    lambda c: s1((c.z - 1.452) / 0.010)
    * s1((1.500 - c.z) / 0.012)
    * (math.hypot(c.x, c.y - 0.065) < 0.10)
    * (c.y > -0.012),
    25,
)
bm.normal_update()
print(
    "## open edges near neck",
    sum(
        1
        for e in bm.edges
        if e.is_boundary and all(abs(v.co.z - CUT) < 0.01 and abs(v.co.x) < 0.09 for v in e.verts)
    ),
)
bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
bm.to_mesh(up.data)
bm.free()


# how open each point of the head is to the sky and the room (1 = fully open): painted into folds the game's light can't resolve
def openness():
    me = up.data
    ks = [m.name for m in me.materials]
    skip = {ks.index(k) for k in ("P_glash", "P_gtie")}
    hi = ks.index("P_ghead")
    V = [v.co.copy() for v in me.vertices]
    B = BVHTree.FromPolygons(V, [list(p.vertices) for p in me.polygons if p.material_index not in skip])
    use = sorted(
        {
            v
            for p in me.polygons
            if p.material_index == hi
            for v in p.vertices
            if me.vertices[v].co.z > 1.515 and me.vertices[v].co.y < 0.075
        }
    )
    m = 40
    i = np.arange(m) + 0.5
    cz = np.sqrt(1 - i / m)
    sn = np.sqrt(i / m)
    ph = i * math.pi * (3 - math.sqrt(5))
    D = np.c_[sn * np.cos(ph), sn * np.sin(ph), cz]
    ao = np.ones(len(V), np.float32)
    N_ = np.zeros((len(V), 3))
    for p in me.polygons:
        if p.material_index == hi:
            N_[list(p.vertices)] += np.array(p.normal) * p.area
    for v in use:
        n = Vector(N_[v]).normalized()
        t = n.orthogonal().normalized()
        b = n.cross(t)
        o = V[v] + n * 0.0004
        h = 0
        for d in D:
            r = B.ray_cast(o, t * d[0] + b * d[1] + n * d[2], 0.03)
            if r[0] is not None:
                h += 1 - r[3] / 0.03 * 0.6
        ao[v] = 1 - h / m
    np.save(WORK / "openness.npy", ao)
    print("## openness", len(use), np.percentile(ao[use], [1, 5, 25, 50]).round(2))


openness()
up.data.polygons.foreach_set("use_smooth", [True] * len(up.data.polygons))
print("## tris", len(up.data.polygons))
top = bpy.data.objects["Top"]
top.data.materials.clear()
top.data.materials.append(bpy.data.materials.new("P_top"))
top.data.polygons.foreach_set("material_index", [0] * len(top.data.polygons))
uvl = top.data.uv_layers[0].data
for p in top.data.polygons:
    q = [top.data.vertices[i].co for i in p.vertices]
    us = [math.atan2(c_.x, -(c_.y - 0.03)) / (2 * math.pi) + 0.5 for c_ in q]
    if max(us) - min(us) > 0.5:
        us = [u + 1 if u < 0.5 else u for u in us]
    for l, u, c_ in zip(p.loop_indices, us, q):
        wt = s1((c_.z - 1.36) / 0.06)
        uvl[l].uv = (
            u,
            (c_.z - 1.06 - 0.6 * wt * wt * (3 - 2 * wt) * (math.hypot(c_.x, c_.y - 0.03) - 0.10)) / 0.47,
        )  # over the shoulder the height hardly changes: count the way outward too
top.data.polygons.foreach_set("use_smooth", [True] * len(top.data.polygons))
bpy.ops.wm.save_as_mainfile(filepath=str(WORK / "5_head.blend"))
