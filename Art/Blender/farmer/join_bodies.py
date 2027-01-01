# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 1: one body out of ready-made ones, by Microsoft Rocketbox (MIT). Writes 1_bodies.blend and joints.json.

Sports_Female_02 above the waist and Sports_Female_01 below it: their joints agree within a thousandth of a
millimetre. Female_Adult_01's head comes along to measure against and is dropped in join_head.py. Each face gets
a material named after what it is (P_skinU, P_tank, P_shorts...), and the later steps go by those names.
"""

from collections import defaultdict
import json

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import bmesh
from mathutils import Matrix, Vector
import numpy as np

from farmer.common import WORK, once, rocketbox_file

WAIST, HEM, NECK, ANKLE = 1.085, 0.765, 1.487, 0.085
bpy.ops.wm.read_factory_settings(use_empty=True)


def bring(n):
    b = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(rocketbox_file(n, f"Export/{n}_facial.fbx")))
    new = [o for o in bpy.data.objects if o not in b]
    o = [x for x in new if x.type == "MESH"][0]
    r = [x for x in new if x.type == "ARMATURE"][0]
    o.name = n
    r.name = "rig_" + n
    J = {b.name: r.matrix_world @ b.head_local for b in r.data.bones}
    MW = o.matrix_world.copy()
    o.modifiers.clear()
    o.parent = None
    o.matrix_world = Matrix.Identity(4)
    o.data.transform(MW, shape_keys=True)
    return o, J


up, J = bring("Sports_Female_02")
lo, J2 = bring("Sports_Female_01")
hd, J3 = bring("Female_Adult_01")
for a, b in ((J, J2), (J, J3)):
    print("## joints differ mm", max((a[k] - b[k]).length for k in a if k in b) * 1000)
im = bpy.data.images.load(str(rocketbox_file("Sports_Female_02", "Textures/f013_body_color.tga")))
H = im.size[1]
px = np.array(im.pixels[:]).reshape(H, im.size[0], 4)
MAT = {
    n: bpy.data.materials.new("P_" + n)
    for n in ("skinU", "neck", "tank", "shorts", "skinL", "head", "lashes", "tank2")
}


def setmats(ob, labels):
    ob.data.materials.clear()
    [ob.data.materials.append(m) for m in MAT.values()]
    ks = list(MAT)
    for p, l in zip(ob.data.polygons, labels):
        p.material_index = ks.index(l)


def drop(ob, flag):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i, x in enumerate(flag) if x], context="FACES")
    bm.to_mesh(ob.data)
    bm.free()


def cut(ob, co, no, only=None, clear=None):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    ks = list(MAT)
    fs = [f for f in bm.faces if only is None or ks[f.material_index] in only]
    g = fs + once(e for f in fs for e in f.edges) + once(v for f in fs for v in f.verts)
    bmesh.ops.bisect_plane(
        bm, geom=g, plane_co=co, plane_no=no, dist=1e-5, clear_outer=False, clear_inner=False
    )
    if clear:
        n = Vector(no)
        c = Vector(co)
        bmesh.ops.delete(
            bm,
            geom=[
                f
                for f in bm.faces
                if (only is None or ks[f.material_index] in only)
                and (f.calc_center_median() - c).dot(n) * clear > 0
            ],
            context="FACES",
        )
    bm.to_mesh(ob.data)
    bm.free()


def comps(ob):
    n = len(ob.data.vertices)
    p = list(range(n))

    def f(a):
        while p[a] != a:
            p[a] = p[p[a]]
            a = p[a]
        return a

    for e in ob.data.edges:
        p[f(e.vertices[0])] = f(e.vertices[1])
    r = [f(i) for i in range(n)]
    big = max(once(r), key=r.count)
    return [r[q.vertices[0]] == big for q in ob.data.polygons]


# upper
o = up
uv = o.data.uv_layers.active.data
nm = [m.name for m in o.data.materials]
main = comps(o)
lab = []
dl = []
for p, mn in zip(o.data.polygons, main):
    n = nm[p.material_index]
    if "opac" in n or not mn:
        lab.append("neck")
        dl.append(True)
        continue
    if "head" in n:
        q = p.center
        lab.append("neck")
        dl.append(q.z > 1.30 and abs(q.x) < 0.06 and (q.y > 0.152 or q.z > 1.42 and q.y > 0.128))
        continue
    P = [uv[l].uv for l in p.loop_indices]
    P = P + [sum(P, Vector((0, 0))) / len(P)]
    c = np.mean([px[int(q.y % 1 * H) % H, int(q.x % 1 * H) % H, :3] for q in P], 0)
    l = "skinU" if c[0] - c[2] > 0.12 else "tank"
    lab.append(l)
    dl.append(p.center.z < 0.5 or l == "tank" and p.center.z < 0.93)

ef = defaultdict(list)
[ef[k].append(p.index) for p in o.data.polygons for k in p.edge_keys]
ne = [[x for k in p.edge_keys for x in ef[k] if x != p.index] for p in o.data.polygons]
for _ in range(2):
    new = lab[:]
    for i, l in enumerate(lab):
        if l == "tank" and not dl[i]:
            c = [lab[x] for x in ne[i]]
            if c.count(l) <= 1 and c.count("skinU") >= 2:
                new[i] = "skinU"
    print("## relabelled", sum(a != b for a, b in zip(lab, new)))
    lab = new
setmats(o, lab)
drop(o, dl)
cut(o, (0, 0, WAIST - 0.012), (0, 0, 1), ["tank"], -1)  # tank ends just under the waistband
cut(o, (0, 0, NECK), (0, 0, 1), ["neck"])
cut(o, (0, 0, NECK + 0.014), (0, 0, 1), ["neck"], 1)  # a little more, to go under the head's skin


# the sheet's neckline is higher: the skin below this curve becomes cloth
def curve(co):
    return co.z - (1.358 + 0.046 * (abs(co.x) / 0.085) ** 3)


bm = bmesh.new()
bm.from_mesh(o.data)
kk = list(MAT)
si, t2 = kk.index("skinU"), kk.index("tank2")
nk = kk.index("neck")
uvl = bm.loops.layers.uv.active
inr = (
    lambda f: f.material_index in (si, nk)
    and f.calc_center_median().y < 0.062
    and abs(f.calc_center_median().x) < 0.105
    and f.calc_center_median().z > 1.25
)
fs = [f for f in bm.faces if inr(f)]
new = []
for e in once(e for f in fs for e in f.edges):
    a, b = e.verts
    x, y = curve(a.co), curve(b.co)
    if x * y < 0:
        t = x / (x - y)
        if t < 0.08:
            a.co = a.co.lerp(b.co, t)
            new.append(a)
        elif t > 0.92:
            b.co = a.co.lerp(b.co, t)
            new.append(b)
        else:
            _, v = bmesh.utils.edge_split(e, a, t)
            new.append(v)
bmesh.ops.connect_verts(bm, verts=once(new))
bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
n = 0
for f in bm.faces:
    if inr(f) and sum(curve(v.co) for v in f.verts) < 0 and max(curve(v.co) for v in f.verts) < 0.009:
        f.material_index = t2
        n += 1
        for l in f.loops:
            l[uvl].uv = (
                0.02 + (l.vert.co.x + 0.12) * 1.15,
                0.05 + (l.vert.co.z - 1.25) * 1.15,
            )  # a free corner of the picture
tk_ = kk.index("tank")
m_ = 0
for f in bm.faces:  # the folded lip under the old neckline
    c = f.calc_center_median()
    v_ = sum(l[uvl].uv.y for l in f.loops) / len(f.loops) % 1
    if f.material_index == tk_ and c.y < 0 and c.z < 1.325 and abs(c.x) < 0.1 and v_ > 0.52:
        f.material_index = t2
        m_ += 1
        for l in f.loops:
            l[uvl].uv = (0.02 + (l.vert.co.x + 0.12) * 1.15, 0.36 + (1.33 - l.vert.co.z) * 1.15)
print("## neckline faces", n, "lip", m_)
bm.to_mesh(o.data)
bm.free()
# lower
o = lo
nm = [m.name for m in o.data.materials]
setmats(o, ["skinL"] * len(o.data.polygons))
drop(
    o,
    [
        "head" in nm[i] or z > 1.2 or x > 0.32
        for i, z, x in [(0, p.center.z, abs(p.center.x)) for p in o.data.polygons]
    ],
)
cut(o, (0, 0, WAIST + 0.004), (0, 0, 1), None, 1)
cut(o, (0, 0, HEM), (0, 0, 1))
for p in o.data.polygons:
    if p.center.z > HEM:
        p.material_index = list(MAT).index("shorts")
# head
o = hd
nm = [m.name for m in o.data.materials]
uv = o.data.uv_layers.active.data
lab = ["lashes" if "opac" in nm[p.material_index] else "head" for p in o.data.polygons]
d = [
    "body" in nm[p.material_index]
    or (lambda q: q[1] < 0.40 and q[0] > 0.48 and "head" in nm[p.material_index])(
        np.mean([uv[l].uv[:] for l in p.loop_indices], 0)
    )
    or ("opac" in nm[p.material_index] and p.center.y > 0.05)
    for p in o.data.polygons
]
setmats(o, lab)
drop(o, d)
cut(o, (0, 0, NECK), (0, 0, 1), None, -1)
for ob in (up, lo):
    ob.shape_key_clear()
for ob in list(bpy.data.objects):
    if ob.type == "ARMATURE":
        bpy.data.objects.remove(ob)

json.dump({k: list(v) for k, v in J.items()}, open(WORK / "joints.json", "w"))
for ob in (up, lo, hd):
    c = np.array([v.co for v in ob.data.vertices])
    print("##", ob.name, len(ob.data.polygons), c.min(0).round(3), c.max(0).round(3))
bpy.ops.wm.save_as_mainfile(filepath=str(WORK / "1_bodies.blend"))


# section table
def sec(pts, z, d=0.012):
    q = pts[np.abs(pts[:, 2] - z) < d]
    return q


U = np.array(
    [
        v.co
        for p in up.data.polygons
        if p.material_index == 2
        for v in [up.data.vertices[i] for i in p.vertices]
    ]
)
Lw = np.array([v.co for v in lo.data.vertices])
for z in np.arange(1.40, 1.07, -0.03):
    q = sec(U, z, 0.02)
    print(
        "## tank z%.2f width %.0f front %.0f back %.0f"
        % (z, np.ptp(q[:, 0]) * 1000, q[:, 1].min() * 1000, q[:, 1].max() * 1000)
    )
for z in np.arange(1.09, 0.1, -0.05):
    q = sec(Lw, z, 0.025)
    ql = q[q[:, 0] > 0]
    print(
        "## low z%.2f width %.0f y %.0f %.0f | leg %.0f..%.0f"
        % (
            z,
            np.ptp(q[:, 0]) * 1000,
            q[:, 1].min() * 1000,
            q[:, 1].max() * 1000,
            ql[:, 0].min() * 1000,
            ql[:, 0].max() * 1000,
        )
    )
