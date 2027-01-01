# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 3: slip-on shoes grown from her own feet, a knitted upper on a pale sole. Writes 3_shoes.blend."""

import math

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import bmesh
from mathutils import Vector
from mathutils.kdtree import KDTree
import numpy as np

from farmer.common import WORK, settle

bpy.ops.wm.open_mainfile(filepath=str(WORK / "2_shape.blend"))
lo = bpy.data.objects["Sports_Female_01"]
ks = [m.name[2:] for m in lo.data.materials]
made = []
for sgn in (1, -1):
    bm = bmesh.new()
    bm.from_mesh(lo.data)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z > 0.150 or v.co.x * sgn < 0], context="VERTS")
    e = [x for x in bm.edges if x.is_boundary]
    bmesh.ops.holes_fill(bm, edges=e)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.normal_update()
    for v in bm.verts:
        v.co += v.normal * 0.0055
    # the sheet's shoe is tall: a full toe box (6.5 cm), rising to a tongue at 12 to 13 cm. The bare foot under it is far lower.
    q = np.array([v.co for v in bm.verts])
    fl = q[q[:, 2] < 0.06][:, :2]
    c = fl.mean(0)
    w_, vv = np.linalg.eigh(np.cov((fl - c).T))
    ax = vv[:, 1]
    ax = ax if ax[1] < 0 else -ax
    t = (fl - c) @ ax
    h0, t0 = t.min(), t.max()
    fr = lambda p: ((p[0] - c[0]) * ax[0] + (p[1] - c[1]) * ax[1] - h0) / (t0 - h0)
    G = [0.34, 0.40, 0.46, 0.52, 0.58, 0.64, 0.70, 0.76, 0.82, 0.88, 0.94, 1.0]
    NOW = [0.13, 0.090, 0.068, 0.058, 0.053, 0.048, 0.044, 0.040, 0.036, 0.032, 0.029, 0.026]
    WANT = [0.13, 0.116, 0.102, 0.088, 0.077, 0.069, 0.064, 0.061, 0.058, 0.055, 0.049, 0.040]
    for v in bm.verts:
        f = fr(v.co)
        v.co.z = max(v.co.z, 0) * (float(np.interp(f, G, np.array(WANT) / np.array(NOW))) if f > 0.34 else 1)
        k = max(0, (f - 0.75) / 0.25)
        v.co.x += ax[0] * 0.010 * k
        v.co.y += ax[1] * 0.010 * k
    m = bpy.data.meshes.new("u")
    bm.to_mesh(m)
    bm.free()
    o = bpy.data.objects.new("shoe", m)
    bpy.context.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o
    foot = np.array([v.co for v in m.vertices])
    fl = foot[foot[:, 2] < 0.06]
    r = o.modifiers.new("r", "REMESH")
    r.mode = "VOXEL"
    r.voxel_size = 0.0045
    s = o.modifiers.new("s", "LAPLACIANSMOOTH") if False else o.modifiers.new("s", "SMOOTH")
    s.factor = 0.6
    s.iterations = 60
    s2 = o.modifiers.new("p", "DISPLACE")
    s2.strength = 0.0065
    s2.mid_level = 0
    d = o.modifiers.new("d", "DECIMATE")
    d.ratio = 0.10
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    for x in list(o.modifiers):
        bpy.ops.object.modifier_apply(modifier=x.name)
    # direction of the foot, heel and toe
    c = fl[:, :2].mean(0)
    w, vv = np.linalg.eigh(np.cov((fl[:, :2] - c).T))
    ax = vv[:, 1]
    ax = ax if ax[1] < 0 else -ax
    t = (fl[:, :2] - c) @ ax
    heel, toe = t.min(), t.max()
    bm = bmesh.new()
    bm.from_mesh(o.data)
    # opening: high at the heel, dips under the ankle, rises to the instep
    OF = [0, 0.08, 0.18, 0.28, 0.34, 0.38, 0.42, 0.46, 0.50]
    OZ = [0.108, 0.100, 0.086, 0.079, 0.083, 0.101, 0.121, 0.17, 0.25]
    fr = lambda p: ((p[0] - c[0]) * ax[0] + (p[1] - c[1]) * ax[1] - heel) / (toe - heel)
    opn = lambda p: float(np.interp(fr(p), OF, OZ))
    for v in bm.verts:
        v.co.z -= opn(v.co)  # bend the opening's curve flat, cut, bend back
    bmesh.ops.bisect_plane(
        bm,
        geom=bm.verts[:] + bm.edges[:] + bm.faces[:],
        plane_co=(0, 0, 0),
        plane_no=(0, 0, 1),
        clear_outer=True,
    )
    for v in bm.verts:
        v.co.z += opn(v.co)
    bmesh.ops.bisect_plane(
        bm,
        geom=bm.verts[:] + bm.edges[:] + bm.faces[:],
        plane_co=(0, 0, 0.016),
        plane_no=(0, 0, 1),
        clear_inner=True,
    )
    SF = [-0.05, 0.1, 0.3, 0.5, 0.7, 0.85, 1.0, 1.1]
    ST = [0.046, 0.043, 0.035, 0.030, 0.029, 0.032, 0.041, 0.043]
    SB = [0.006, 0.001, 0, 0, 0, 0.002, 0.010, 0.012]
    rim = lambda p: float(np.interp(fr(p), SF, ST))
    und = lambda p: float(np.interp(fr(p), SF, SB))
    top = [e for e in bm.edges if e.is_boundary and all(v.co.z > 0.05 for v in e.verts)]
    ctr = sum((v.co for e in top for v in e.verts), Vector()) / (2 * len(top))
    ex = bmesh.ops.extrude_edge_only(bm, edges=top)
    for v in [g for g in ex["geom"] if isinstance(g, bmesh.types.BMVert)]:
        k = ctr - v.co
        k.z = 0
        v.co += k.normalized() * 0.006 + Vector((0, 0, -0.010))
    for e in top:
        e.smooth = True
    for v in bm.verts:
        if v.co.z < rim(v.co):
            v.co.z = min(max(v.co.z, und(v.co) + 0.019), rim(v.co) - 0.007)
    # sole
    q = np.array([v.co for v in bm.verts])
    low = q[q[:, 2] < 0.052][:, :2]

    cc = low.mean(0)
    A = np.linspace(-np.pi, np.pi, 41)[:-1]
    ring = np.array(
        [max((low - cc) @ np.array([math.cos(a), math.sin(a)])) for a in A]
    )  # support distances -> hull
    hull = []

    pts = sorted(set(map(tuple, low.round(5))))

    def half(p):
        h = []
        for z in p:
            while (
                len(h) > 1
                and (h[-1][0] - h[-2][0]) * (z[1] - h[-2][1]) - (h[-1][1] - h[-2][1]) * (z[0] - h[-2][0]) <= 0
            ):
                h.pop()
            h.append(z)
        return h[:-1]

    hull = np.array(half(pts) + half(pts[::-1]))
    L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.r_[hull, hull[:1]], axis=0), axis=1))]
    u = np.linspace(0, L[-1], 37)[:-1]
    H2 = np.c_[np.interp(u, L, np.r_[hull[:, 0], hull[0, 0]]), np.interp(u, L, np.r_[hull[:, 1], hull[0, 1]])]
    for _ in range(2):
        H2 = (np.roll(H2, 1, 0) + 2 * H2 + np.roll(H2, -1, 0)) / 4
    # waist of the sole on the inner side
    lv = []
    dd = H2 - cc
    ln = np.linalg.norm(dd, axis=1, keepdims=True)
    for z, g in ((0, -0.006), (0.14, 0.0035), (0.55, 0.0070), (0.90, 0.0055), (1.0, 0.0030), (1.0, -0.010)):
        r_ = cc + dd * (1 + g / ln)
        lv.append([bm.verts.new((*r_[i], und(r_[i]) + (rim(r_[i]) - und(r_[i])) * z)) for i in range(36)])
    sole = []
    for a, b in zip(lv, lv[1:]):
        for i in range(36):
            sole.append(bm.faces.new((a[i], a[(i + 1) % 36], b[(i + 1) % 36], b[i])))
    sole.append(bm.faces.new(lv[0][::-1]))
    for i in range(36):
        for a in (1, 3):
            ed = bm.edges.get((lv[a][i], lv[a][(i + 1) % 36]))
            if ed and a == 3:
                ed.smooth = False
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    ss = set(sole)
    bm.faces.ensure_lookup_table()
    LV = {v for r in lv for v in r}
    lay = [f.is_valid and all(v in LV for v in f.verts) for f in bm.faces]
    for f, k in zip(bm.faces, lay):
        f.material_index = int(k)
        f.smooth = True
    settle(bm)
    bm.to_mesh(o.data)
    bm.free()
    for n in ("shoe", "sole"):
        o.data.materials.append(bpy.data.materials.get("P_" + n) or bpy.data.materials.new("P_" + n))
    # weights from the nearest point of the foot
    src = [v for v in lo.data.vertices if v.co.z < 0.16 and v.co.x * sgn > 0]
    kd = KDTree(len(src))
    [kd.insert(v.co, i) for i, v in enumerate(src)]
    kd.balance()
    for v in o.data.vertices:
        acc = {}
        for _, i, dist in kd.find_n(v.co, 4):
            for g in src[i].groups:
                nme = lo.vertex_groups[g.group].name
                acc[nme] = acc.get(nme, 0) + g.weight / (dist + 0.002)
        S = sum(acc.values())
        for nme, x in acc.items():
            (o.vertex_groups.get(nme) or o.vertex_groups.new(name=nme)).add([v.index], x / S, "REPLACE")
    made.append(o)
    print("## shoe tris", sum(len(p.vertices) - 2 for p in o.data.polygons))
bpy.ops.object.select_all(action="DESELECT")
[o.select_set(True) for o in made]
bpy.context.view_layer.objects.active = made[0]
bpy.ops.object.join()
made[0].name = "Shoes"
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=0.01)
bpy.ops.object.mode_set(mode="OBJECT")
bm = bmesh.new()
bm.from_mesh(lo.data)
bmesh.ops.delete(bm, geom=[f for f in bm.faces if all(v.co.z < 0.048 for v in f.verts)], context="FACES")
an = [v for v in bm.verts if 0.05 < v.co.z < 0.16 and v.co.y < 0.09]
for _ in range(14):
    q_ = [
        v.co.lerp(
            sum((e.other_vert(v).co for e in v.link_edges), Vector()) / max(1, len(v.link_edges)),
            0.5 * min(1, (0.16 - v.co.z) / 0.03, (v.co.z - 0.05) / 0.01),
        )
        for v in an
    ]
    for v, p_ in zip(an, q_):
        v.co = p_
if 1:
    bm.to_mesh(lo.data)
    bm.free()
bpy.ops.wm.save_as_mainfile(filepath=str(WORK / "3_shoes.blend"))
