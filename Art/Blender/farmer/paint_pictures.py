# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 6: paints her pictures: skin, shorts and shoes, the face, the eyes and the top.

4096 pixels a side, 1024 for the eyes. The colour pictures' alpha is the roughness, and the normal maps are
DirectX's, as Unreal reads them. finish_pictures.py has to run after this one. About a minute and a half.
"""

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import cv2
from mathutils.kdtree import KDTree
import numpy as np

from farmer.common import OUT, WORK, rocketbox_file

bpy.ops.wm.open_mainfile(filepath=str(WORK / "5_head.blend"))
N = 2048


def tex(n, k):
    a = cv2.imread(str(rocketbox_file("*", f"Textures/{n}_{k}.tga")))
    if a is None:
        im = bpy.data.images.load(str(rocketbox_file("*", f"Textures/{n}_{k}.tga")))
        a = np.array(im.pixels[:]).reshape(N, N, 4)[::-1, :, 2::-1] * 255
    return a[..., ::-1].astype(np.float32) / 255  # RGB, row 0 = top (v=1)


def raster(ob, parts, attr=None):
    """position and face-part per texel, in this object's own picture"""
    ks = [m.name[2:] for m in ob.data.materials]
    uv = np.empty(len(ob.data.loops) * 2)
    ob.data.uv_layers[0].data.foreach_get("uv", uv)
    uv = uv.reshape(-1, 2)
    co = np.array([v.co for v in ob.data.vertices]) if attr is None else np.repeat(attr[:, None], 3, 1)
    P = np.full((N, N, 3), np.nan, np.float32)
    L = np.full((N, N), -1, np.int8)
    ob.data.calc_loop_triangles()
    for t in ob.data.loop_triangles:
        k = ks[t.material_index]
        if k not in parts:
            continue
        q = uv[list(t.loops)]
        q = q - np.floor(q.mean(0))
        x = q[:, 0] * N - 0.5
        y = (1 - q[:, 1]) * N - 0.5
        X0, X1 = int(max(0, np.floor(x.min()) - 3)), int(min(N - 1, np.ceil(x.max()) + 3))
        Y0, Y1 = int(max(0, np.floor(y.min()) - 3)), int(min(N - 1, np.ceil(y.max()) + 3))
        gx, gy = np.meshgrid(np.arange(X0, X1 + 1), np.arange(Y0, Y1 + 1))
        det = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
        if abs(det) < 1e-9:
            continue
        a = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / det
        b = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / det
        c = 1 - a - b
        ins = (a >= 0) & (b >= 0) & (c >= 0)
        e = 2.5 / np.sqrt(abs(det))
        near = (a > -e) & (b > -e) & (c > -e) & ~ins & (L[Y0 : Y1 + 1, X0 : X1 + 1] < 0)
        m = ins | near
        p = co[list(t.vertices)]
        val = a[..., None] * p[0] + b[..., None] * p[1] + c[..., None] * p[2]
        P[Y0 : Y1 + 1, X0 : X1 + 1][m] = val[m]
        L[Y0 : Y1 + 1, X0 : X1 + 1][ins] = parts.index(k)
        LL = L[Y0 : Y1 + 1, X0 : X1 + 1]
        LL[near & (LL < 0)] = parts.index(k)
    return P, L


lum = lambda a: a @ np.array([0.3, 0.59, 0.11], np.float32)
rng = np.random.default_rng(3)
fine = cv2.GaussianBlur(rng.normal(0, 1, (N, N)).astype(np.float32), (0, 0), 1.2)
fine /= fine.std()
soft = cv2.GaussianBlur(rng.normal(0, 1, (N, N)).astype(np.float32), (0, 0), 40)
soft /= soft.std()
C = lambda r, g, b: np.array([r, g, b], np.float32) / 255
SLATE, OAT, SHOE, SOLE = C(77, 79, 83), C(200, 181, 150), C(73, 75, 79), C(204, 190, 166)


def normal_from(h, P):  # height in metres -> tangent normal, OpenGL
    dx = np.linalg.norm(np.nan_to_num(np.roll(P, -1, 1) - np.roll(P, 1, 1)), axis=2) / 2
    dy = np.linalg.norm(np.nan_to_num(np.roll(P, -1, 0) - np.roll(P, 1, 0)), axis=2) / 2
    dx = np.clip(dx, 1e-4, 2e-3)
    dy = np.clip(dy, 1e-4, 2e-3)
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2 / dx
    gy = (np.roll(h, 1, 0) - np.roll(h, -1, 0)) / 2 / dy
    return -np.clip(gx, -1.2, 1.2), -np.clip(gy, -1.2, 1.2)


def creases(a, z):  # the shirt gathers above the waistband: low arcs from the sides, as on the sheet
    r_ = np.random.default_rng(12)
    h = np.zeros_like(z)
    for sg in (1, -1):
        for i in range(8):
            z0 = 1.112 + 0.0125 * i + r_.uniform(-0.003, 0.003)
            ac = r_.uniform(1.15, 1.75)
            sp = r_.uniform(0.45, 1.0)
            dr = r_.uniform(0.010, 0.026)
            w = r_.uniform(0.0038, 0.0065)
            am = r_.uniform(0.0014, 0.0030) * (1 if i < 5 else 0.65)
            d = np.abs(a - sg * ac)
            d = np.minimum(d, 2 * np.pi - d)
            zc = z0 - dr * (1 - np.exp(-((d / sp) ** 2)))
            e = np.exp(-0.5 * (d / sp) ** 4)
            q = (z - zc) / w
            h += am * e * np.where(q > 0, np.exp(-q * q), np.exp(-((q / 0.6) ** 2)))
    return h


def cloth(P, L, which, base, edges, fold_=False):
    """ribbed slate cloth with stitched oatmeal binding. edges: metres to the nearest bound edge."""
    x, y, z = [np.nan_to_num(P[..., i]) for i in range(3)]
    m = L == which
    a = np.arctan2(x, -(y - 0.02))
    s = a * 0.135 / 0.0046 * 2 * np.pi / (2 * np.pi)  # one rib each 4.6 mm
    rib = np.abs(np.cos(np.pi * s)) ** 0.7
    fold = lum(base)
    fold = fold / np.maximum(cv2.GaussianBlur(fold, (0, 0), 60), 0.02)
    fold = np.clip(fold, 0.75, 1.25)
    fold = np.where((z > 1.24) & (y < 0.02) | (z > 1.33), 1, fold)
    kn = 0.5 + 0.5 * np.sin(z / 0.0024 * 2 * np.pi + np.pi * np.floor(s))  # knit loops along each rib
    cr = creases(a, z) * np.clip((z - 1.085) / 0.02, 0, 1) if fold_ else np.zeros_like(z)
    cb = cv2.GaussianBlur(cr.astype(np.float32), (0, 0), 26)
    col = (
        SLATE
        * (
            (0.72 + 0.36 * rib + 0.05 * kn + 0.035 * fine + 0.03 * soft)
            * fold**0.5
            * np.clip(1 + 150 * (cr - cb), 0.72, 1.14)
        )[..., None]
    )
    h = 0.00045 * rib + 0.0001 * kn + cr
    W = 0.0115
    t = np.clip(edges / W, 0, 1)
    bind = edges < W
    cord = 0.5 + 0.5 * np.sin((a * 0.135 + z) / 0.0016 * 2 * np.pi)
    st = (np.abs(t - 0.25) < 0.07) | (np.abs(t - 0.75) < 0.07)
    o = OAT * (0.90 + 0.10 * cord + 0.03 * fine)[..., None]
    o = o * np.where(st, 0.80, 1)[..., None] * np.where(t > 0.93, 0.72, 1)[..., None]
    col = np.where(bind[..., None], o, col)
    h = np.where(bind, 0.0011 * np.sqrt(np.clip(1 - (2 * t - 1) ** 2, 0, 1)) + 0.0004 - 0.0004 * st, h)
    return m, np.clip(col, 0, 1), h


up = bpy.data.objects["Sports_Female_02"]
lo = bpy.data.objects["Sports_Female_01"]
sh = bpy.data.objects["Shoes"]


def ringcolor(ob, part, img, zz, w=0.012):  # mean skin colour of a part near a height
    ks = [m.name[2:] for m in ob.data.materials]
    uv = ob.data.uv_layers[0].data
    c = []
    for p in ob.data.polygons:
        if ks[p.material_index] != part or not zz - w < p.center.z < zz + w:
            continue
        for l in p.loop_indices:
            u = uv[l].uv
            c.append(img[int((1 - u.y % 1) * N) % N, int(u.x % 1 * N) % N])
    return np.median(np.array(c), 0)


neck = tex("f013_head", "color")
body = tex("f013_body", "color")
legs = tex("f021_body", "color")
lin = lambda a: np.power(a, 2.2)
gam = lambda a: np.power(np.clip(a, 0, 1), 1 / 2.2)
# her face is paler than the concept: warm all skin a little, and give all parts the same tone
TONE = cv2.imread(str(WORK / "head_picture.png"))[60, 60][::-1].astype(np.float32) / 255
print("## tone", TONE)
neck = gam(lin(neck) * lin(TONE) / lin(ringcolor(up, "neck", neck, 1.466)))


def seam(ob, a, b, ia, ib):
    ks = [m.name[2:] for m in ob.data.materials]
    uv = ob.data.uv_layers[0].data
    e = {}
    for p in ob.data.polygons:
        k = ks[p.material_index]
        if k in (a, b):
            for i, l in enumerate(p.loop_indices):
                e.setdefault(p.vertices[i], {}).setdefault(k, []).append(uv[l].uv[:])
    A_, B_ = [], []
    for v in e.values():
        if a in v and b in v:
            for q, im, r in ((v[a], ia, A_), (v[b], ib, B_)):
                r.append(np.mean([im[int((1 - w[1] % 1) * N) % N, int(w[0] % 1 * N) % N] for w in q], 0))
    return np.median(np.array(A_), 0), np.median(np.array(B_), 0), len(A_)


sa, sb, n = seam(up, "neck", "skinU", neck, body)
print("## seam", n, sa.round(2), sb.round(2))
Pq, Lq = raster(up, ["skinU", "tank"])
strap = ((Lq == 0) & (body[..., 0] - body[..., 2] < 0.13)).astype(np.uint8)
strap[:700] = 0 if False else strap[:700]
strap = cv2.dilate(strap, np.ones((13, 13), np.uint8))
print("## strap texels", int(strap.sum()))
body = cv2.inpaint((body * 255).astype(np.uint8), strap, 9, cv2.INPAINT_NS).astype(np.float32) / 255
body_s = gam(lin(body) * (lin(sa) / lin(sb)))
arm = ringcolor(up, "skinU", body_s, 1.25, 0.08)
leg = ringcolor(lo, "skinL", legs, 0.70, 0.08)
print("## arm", arm.round(2), "leg", leg.round(2))
legs_s = gam(lin(legs) * lin(arm) / lin(leg))
warm = np.array([1.0, 1.0, 1.0], np.float32)


def skin(a):
    return gam(lin(a) * warm)


# --- upper
P, L = raster(up, ["skinU", "tank"])
nb = tex("f013_body", "normal") * 2 - 1
ks = [m.name[2:] for m in up.data.materials]
tk = ks.index("tank")
ec = {}
for p in up.data.polygons:
    if p.material_index == tk:
        for k in p.edge_keys:
            ec[k] = ec.get(k, 0) + 1
co = np.array([v.co for v in up.data.vertices])
bd = [k for k, c in ec.items() if c == 1 and co[list(k)][:, 2].min() > 1.10]
# the neckline folds over at the front: the visible edge is where the cloth's two pieces meet
seen = {}
uvd = up.data.uv_layers[0].data
for p in up.data.polygons:
    if p.material_index == tk:
        d = {v: np.array(uvd[l].uv[:]) for v, l in zip(p.vertices, p.loop_indices)}
        for k in p.edge_keys:
            seen.setdefault(k, []).append((d[k[0]], d[k[1]]))
pass
S = np.concatenate([co[a] + (co[b] - co[a]) * np.linspace(0, 1, 6)[:, None] for a, b in bd])

kd = KDTree(len(S))
[kd.insert(q, i) for i, q in enumerate(S)]
kd.balance()
E = np.full((N, N), 1.0, np.float32)
idx = np.argwhere((L == 1))
sub = idx[(idx.sum(1) % 1) == 0]
for i, j in sub:
    E[i, j] = min(kd.find(P[i, j])[2] - 0.0015, 0.05)
px_ = np.nan_to_num(P)
w = (
    np.clip((0.315 - np.abs(px_[..., 0])) / 0.10, 0, 1)
    * np.clip((px_[..., 2] - 1.05) / 0.05, 0, 1)
    * (L >= 0)
)
w = np.where(L == 1, 1, w * w * (3 - 2 * w)).astype(
    np.float32
)  # by place on the body, not by place in the picture: no straight seams
t3 = lambda q: (lambda f: f * f * (3 - 2 * f))(
    np.clip((np.nan_to_num(q[..., 2]) - 1.35) / 0.10, 0, 1)
    * np.clip((0.135 - np.abs(np.nan_to_num(q[..., 0]))) / 0.065, 0, 1)
)[
    ..., None
]  # shoulders and neck fade into the face's tone together
w = np.maximum(
    w,
    np.clip((px_[..., 2] - 1.29) / 0.05, 0, 1)
    * np.clip((0.215 - np.abs(px_[..., 0])) / 0.03, 0, 1)
    * (L >= 0),
)
w = np.where(L < 0, 1, w).astype(np.float32)
w = cv2.GaussianBlur(w, (0, 0), 5)
w = np.where(L == 1, 1, w)[..., None]
colU = (
    skin(body_s) * (1 - w)
    + (arm * (1 - t3(P) * (L != 1)[..., None]) + TONE * t3(P) * (L != 1)[..., None])
    * (1 + 0.012 * fine + 0.003 * soft)[..., None]
    * w
)
nU = nb * (1 - w) + np.array([0, 0, 1], np.float32) * w
rU = np.full((N, N), 0.60)
# --- lower
P, L = raster(lo, ["skinL", "shorts"])
nb = tex("f021_body", "normal") * 2 - 1
x, y, z = [np.nan_to_num(P[..., i]) for i in range(3)]
top = max(v.co.z for v in lo.data.vertices)
E = np.minimum((top - z) * 0.55, (z - 0.7625) * 0.9)
side = np.abs(y - (0.022 + 0.0 * z)) - 0.0
E = np.where(
    (np.abs(x) > 0.10) & (z < top),
    np.minimum(E, np.where(side < 0.0045, 0.003 + 0.0085 * side / 0.0045, 1)),
    E,
)
E = np.maximum(E, 0)
plain = np.ones_like(legs)
m, c, h = cloth(P, L, 1, plain, E)
colL = np.where(m[..., None], c, skin(legs_s))
nx, ny = normal_from(h, P)
k = np.where(m, 0.0, 1.0)
nL = np.stack(
    [nb[..., 0] * k + np.where(m, nx, 0), nb[..., 1] * k + np.where(m, ny, 0), nb[..., 2] * k + (1 - k)], -1
)
rL = np.where(m, 0.88, 0.60)
# --- shoes
P, L = raster(sh, ["shoe", "sole"])
x, y, z = [np.nan_to_num(P[..., i]) for i in range(3)]
kn = np.sin(x / 0.0032 * 2 * np.pi) * np.sin(y / 0.0032 * 2 * np.pi + z / 0.0032 * 2 * np.pi)
col = np.where(
    (L == 1)[..., None],
    SOLE * (1 - 0.10 * (np.abs(z - 0.009) < 0.0010) - 0.18 * (z < 0.002) + 0.02 * fine)[..., None],
    SHOE * (1 + 0.13 * kn + 0.05 * fine)[..., None],
)
h = np.where(L == 1, 0, 0.0003 * kn)
nx, ny = normal_from(h, P)
nS = np.stack([nx, ny, np.ones_like(nx)], -1)
rS = np.where(L == 1, 0.6, 0.85)
Pn, Ln = raster(up, ["neck"])
zz = np.nan_to_num(Pn[..., 2])
rr = np.hypot(np.nan_to_num(Pn[..., 0]), np.nan_to_num(Pn[..., 1]) - 0.065)
wn = np.clip((zz - 1.440) / 0.034, 0, 1)
wn = (wn * wn * (3 - 2 * wn) * (Ln == 0) * np.clip((0.10 - rr) / 0.02, 0, 1))[..., None]
neck = np.where(
    (Ln == 0)[..., None],
    (arm * (1 - t3(Pn)) + TONE * t3(Pn)) * (1 + 0.012 * soft[..., None] + 0.010 * fine[..., None]),
    TONE,
)
nn = tex("f013_head", "normal") * 2 - 1
nn = nn * (1 - wn) + np.array([0, 0, 1], np.float32) * wn
q = lambda c, r: np.dstack([np.clip(c, 0, 1), np.broadcast_to(r, (N, N))]).astype(np.float32)
atlas = np.vstack([np.hstack([q(colU, rU), q(skin(neck), 0.60)]), np.hstack([q(colL, rL), q(col, rS)])])
nor = np.vstack([np.hstack([nU, nn]), np.hstack([nL, nS])])
nor /= np.maximum(np.linalg.norm(nor, axis=2, keepdims=True), 1e-6)
sv = lambda f, a: cv2.imwrite(
    str(OUT / f),
    (np.clip(a[..., [2, 1, 0] + ([3] if a.shape[2] == 4 else [])], 0, 1) * 255 + 0.5).astype(np.uint8),
)
sv("T_Farmer_Body_BaseColor.png", atlas)
dx = nor.copy()
dx[..., 1] *= -1
sv("T_Farmer_Body_Normal.png", dx * 0.5 + 0.5)  # DirectX, as Unreal reads it
"""Cleans the light and shade that was painted into the concept picture out of the face, and adds her freckles."""
X0, Y0 = 800, 680  # corner of the face in the 4096 picture
sg = lambda x: np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1))


def el(yy, xx, cx, cy, rx, ry):
    return np.exp(-0.5 * (((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2)).astype(np.float32)[..., None]


def exec_face(big):
    F = big[Y0 : Y0 + 1300, X0 : X0 + 1500].copy()
    h, w = F.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    # 1. under the nose: the flat patches and the dark outline round them are replaced by the skin beside them
    m = np.zeros((h, w), np.uint8)
    cv2.ellipse(m, (735, 778), (150, 60), 0, 0, 360, 255, -1)
    m[:712] = 0
    m[:745, 690:780] = 0
    s = 4
    sm_ = cv2.resize(
        (np.clip(F, 0, 1) * 255).astype(np.uint8), (w // s, h // s), interpolation=cv2.INTER_AREA
    )
    mm = (cv2.resize(m, (w // s, h // s)) > 40).astype(np.uint8)
    sm_ = cv2.inpaint(sm_, mm, 6, cv2.INPAINT_TELEA)
    big_ = cv2.GaussianBlur(
        cv2.resize(sm_, (w, h), interpolation=cv2.INTER_CUBIC).astype(np.float32) / 255, (0, 0), 9
    )
    base = C(188, 122, 94)
    a = cv2.GaussianBlur((m > 0).astype(np.float32), (0, 0), 11)[..., None]
    F = F * (1 - a) + (0.45 * big_ + 0.55 * base) * a
    # 2. old freckles and lash smudges: small dark spots on the nose, the cheeks and under the eyes
    L = lum(F)
    cl = cv2.morphologyEx(L, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (31, 31)))
    d = cv2.GaussianBlur(cl - L, (0, 0), 1.5)
    z = (
        (yy > 505)
        & (yy < 720)
        & (xx > 330)
        & (xx < 1140)
        & ~((np.abs(xx - 735) > 75) & (np.abs(xx - 735) < 330) & (yy < 508 + 0 * yy))
    ).astype(np.float32)
    z = cv2.GaussianBlur(z, (0, 0), 6)
    k = cv2.GaussianBlur(cv2.dilate((d > 0.018).astype(np.float32), np.ones((7, 7))), (0, 0), 3) * z
    c8 = (np.clip(F, 0, 1) * 255).astype(np.uint8)
    med = cv2.GaussianBlur(cv2.medianBlur(cv2.medianBlur(c8, 41), 41).astype(np.float32) / 255, (0, 0), 5)
    F = F * (1 - k[..., None]) + med * k[..., None]
    # 3. painted shadows, lifted towards the skin around them: beside the nose bridge, under the eyes, under the lip, at the mouth's corners, beside the nostrils
    for cx, cy, rx, ry, k, c in (
        (622, 430, 34, 62, 0.55, C(196, 134, 104)),
        (848, 430, 34, 62, 0.55, C(196, 134, 104)),
        (515, 541, 75, 17, 0.45, C(192, 132, 108)),
        (957, 541, 75, 17, 0.45, C(192, 132, 108)),
        (735, 1022, 120, 20, 0.55, C(190, 130, 98)),
        (578, 945, 20, 13, 0.6, C(182, 120, 92)),
        (892, 945, 20, 13, 0.6, C(182, 120, 92)),
        (597, 775, 16, 40, 0.6, C(188, 122, 94)),
        (874, 775, 16, 40, 0.6, C(188, 122, 94)),
        (735, 858, 26, 34, 0.35, C(196, 134, 104)),
        (735, 1190, 260, 24, 0.5, C(184, 122, 92)),
    ):
        g = el(yy, xx, cx, cy, rx, ry) * k
        F = F * (1 - g) + c * g
    # 4. between the lips
    g = ((np.abs(yy - 939) < 11) & (np.abs(xx - 735) < 118) & (lum(F) > 0.36)).astype(np.uint8)
    g = cv2.GaussianBlur(cv2.dilate(g, np.ones((3, 3))).astype(np.float32), (0, 0), 0.8)[..., None]
    F = F * (1 - g) + C(80, 42, 42) * g
    c8 = (np.clip(F[935:985, 745:810], 0, 1) * 255).astype(np.uint8)
    k_ = el(yy, xx, 776, 955, 6, 5)[935:985, 745:810]
    F[935:985, 745:810] = (
        F[935:985, 745:810] * (1 - k_) + cv2.medianBlur(c8, 21).astype(np.float32) / 255 * k_
    )  # a speck on the lip
    big = big.copy()
    big[Y0 : Y0 + h, X0 : X0 + w] = F
    return big


def freckles(H, p, on):
    """many fine ones, thickest over the nose and cheeks, a few on the forehead; sizes in millimetres on the face"""
    r_ = np.random.default_rng(11)
    h, w = 1300, 1500
    ok = on[Y0 : Y0 + h, X0 : X0 + w]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    mmx = 0.139
    dens = (
        1.0 * el(yy, xx, 735, 590, 75, 62)
        + 0.95 * el(yy, xx, 480, 640, 120, 62)
        + 0.95 * el(yy, xx, 990, 640, 120, 62)
        + 0.13 * el(yy, xx, 735, 200, 300, 110)
        + 0.10 * el(yy, xx, 735, 900, 420, 200)
    )
    dens = dens[..., 0]
    clump = cv2.GaussianBlur(r_.normal(0, 1, (h, w)).astype(np.float32), (0, 0), 22)
    clump /= clump.std()
    dens *= np.clip(1 + 0.55 * clump, 0.1, 2.2)
    for cx in (515, 957):
        dens *= 1 - (el(yy, xx, cx, 455, 95, 62)[..., 0] > 0.42)
    dens *= 1 - ((np.abs(xx - 735) < 165) & (yy > 880) & (yy < 1010))
    dens *= 1 - ((np.abs(xx - 735) < 120) & (yy > 725) & (yy < 850))
    dens *= 1 - ((yy > 265) & (yy < 395) & (np.abs(xx - 735) > 75) & (np.abs(xx - 735) < 350))
    dens *= ok
    D = np.zeros((h, w), np.float32)
    pr = (dens / dens.sum()).ravel()
    idx = r_.choice(h * w, NF, p=pr, replace=False)
    for i in idx:
        cy, cx = divmod(int(i), w)
        r = np.clip(r_.lognormal(np.log(0.25), 0.36), 0.15, 0.60) / mmx
        o = np.clip(r_.normal(0.27, 0.12), 0.07, 0.55) * (0.75 + 0.35 * min(1, r * mmx / 0.45))
        n = int(r * 2.5 + 3)
        y0, x0 = max(0, cy - n), max(0, cx - n)
        g = np.s_[y0 : cy + n + 1, x0 : cx + n + 1]
        dy, dx = yy[g] - cy, xx[g] - cx
        t = r_.uniform(0, np.pi)
        e = r_.uniform(0.7, 1)
        u = dx * np.cos(t) + dy * np.sin(t)
        v = (-dx * np.sin(t) + dy * np.cos(t)) / e
        q = np.hypot(u, v) * (1 + 0.07 * np.sin(r_.integers(2, 5) * np.arctan2(v, u) + r_.uniform(0, 6)))
        D[g] = np.maximum(D[g], o * sg((r - q) / (r * 0.95) + 0.45))
    D = D[..., None]
    F = H[Y0 : Y0 + h, X0 : X0 + w]
    H = H.copy()
    H[Y0 : Y0 + h, X0 : X0 + w] = F * (1 - D * (1 - np.array([0.74, 0.56, 0.46], np.float32)))
    return H


NF = 1700


def folds(H, p, on):
    A, _ = raster(up, ["ghead"], np.load(WORK / "openness.npy"))
    A = np.where(on, np.nan_to_num(A[..., 0], nan=1), 1).astype(np.float32)
    x, y, z = np.abs(p[..., 0]), p[..., 1], p[..., 2]
    ear = sg((x - 0.066) / 0.006) * (z > 1.55) * (z < 1.63)
    nose = (x < 0.022) * (y < -0.035) * sg((z - 1.530) / 0.006) * sg((1.566 - z) / 0.006)
    st = np.clip(0.35 + 0.95 * ear + 0.9 * nose, 0, 1.25)
    k = np.clip((1 - A) / 0.80, 0, 1) ** 1.15 * st
    k = np.clip(k, 0, 0.93)
    yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
    for cx in (675, 797):
        k = np.maximum(
            k, 0.86 * sg((44 - np.hypot(xx - X0 - cx, (yy - Y0 - 775) * 0.95)) / 16) * on
        )  # inside the nostrils
    k = k[..., None]
    H = H * (1 - ear[..., None] * np.array([0.0, 0.05, 0.05], np.float32))
    H = H * (1 - k * np.array([0.62, 0.82, 0.88], np.float32))
    xx_, yy_ = xx - X0, yy - Y0
    g = sg((132 - np.abs(xx_ - 735)) / 14) * sg(
        (9.5 - np.abs(yy_ - 939 - 2.5 * ((xx_ - 735) / 130) ** 2)) / 4
    )
    g = g[..., None]  # the slit between the lips is dark all along, never skin
    return H * (1 - g) + np.minimum(H, C(58, 28, 28)) * g


# --- head: the skin projected from our own concept pictures, twice the size, with pores; hair colour under the hair

N = 4096
big = (
    cv2.resize(cv2.imread(str(WORK / "head_picture.png")), (N, N), interpolation=cv2.INTER_CUBIC)[
        ..., ::-1
    ].astype(np.float32)
    / 255
)
big = exec_face(big)
fine = cv2.GaussianBlur(rng.normal(0, 1, (N, N)).astype(np.float32), (0, 0), 1.6)
fine /= fine.std()
mids = cv2.GaussianBlur(rng.normal(0, 1, (N, N)).astype(np.float32), (0, 0), 9)
mids /= mids.std()
soft = cv2.GaussianBlur(rng.normal(0, 1, (N // 8, N // 8)).astype(np.float32), (0, 0), 9)
soft = cv2.resize(soft / soft.std(), (N, N), interpolation=cv2.INTER_CUBIC)
Ph, Lh = raster(up, ["ghead"])
p = np.nan_to_num(Ph)
on = Lh == 0
cov = on
H = big.copy()
blur = cv2.GaussianBlur(H, (0, 0), 1.3)
H = np.clip(H + 0.6 * (H - blur), 0, 1)
H = H * (1 + 0.010 * fine + 0.010 * mids + 0.018 * soft)[..., None]
gn = (p - np.array([0, 0.063, 1.484])) / 1.03 + np.array([0.0003, -0.010, 0.1695])
earm = np.clip((np.abs(gn[..., 0]) - 0.076) / 0.008, 0, 1) * ((gn[..., 2] > 0.23) & (gn[..., 2] < 0.33))
H = H * (1 - earm[..., None] * np.array([0.02, 0.13, 0.16], np.float32))
for sx in (1, -1):
    cw = (
        0.75
        * np.exp(-0.5 * (((p[..., 0] - sx * 0.0290) / 0.0042) ** 2 + ((p[..., 2] - 1.5490) / 0.0050) ** 2))
        * (p[..., 1] < -0.02)
    )
    H = H * (1 - cw[..., None]) + C(172, 112, 86) * cw[..., None]
H = folds(freckles(H, p, on), p, on)
h = np.load(WORK / "hairline.npz")
d = gn - h["C"]
d /= np.linalg.norm(d, axis=2, keepdims=True) + 1e-9
th = np.arccos(np.clip(d @ h["pole"], -1, 1))
al = np.abs(np.arctan2(d @ h["e2"], d @ h["e1"]))
L0 = np.interp(al, h["gg"], h["hl"])
# SIDEBURN: the pictures' own hair in front of the ears goes; the skin beside it takes over
sd = (
    np.clip((np.abs(p[..., 0]) - 0.052) / 0.007, 0, 1)
    * np.clip((p[..., 2] - 1.575) / 0.010, 0, 1)
    * (p[..., 1] < 0.070)
    * on
    * (1 - earm)
)
sd = cv2.GaussianBlur(sd.astype(np.float32), (0, 0), 14)[..., None]
H = H * (1 - sd) + C(181, 122, 90) * (1 + 0.010 * fine + 0.012 * mids + 0.02 * soft)[..., None] * sd
streak = cv2.GaussianBlur(rng.normal(0, 1, (N, N)).astype(np.float32), (0, 0), 2.2)
streak /= streak.std()
e = (L0 - th) / 0.13 + 0.35 + 0.10 * mids + 0.05 * streak
hm = np.clip(e, 0, 1)
hm = hm * hm * (3 - 2 * hm) * on * (1 - earm)
hairc = C(134, 92, 56) * (1 + 0.10 * streak + 0.05 * mids)[..., None]
H = H * (1 - 0.90 * hm[..., None]) + hairc * (0.90 * hm)[..., None]
w = np.clip((1.506 - p[..., 2]) / 0.026, 0, 1) * on
w = (w * w * (3 - 2 * w))[..., None]
H = H * (1 - w) + TONE * (1 + 0.012 * soft + 0.010 * fine)[..., None] * w
H[~cov] = np.where(big[~cov].sum(1, keepdims=True) > 0, H[~cov], TONE)
ro = 0.56 + 0.02 * fine - 0.06 * np.clip(1 - np.hypot(gn[..., 0], gn[..., 2] - 0.335) / 0.03, 0, 1) * on
sv("T_Farmer_Head_BaseColor.png", np.dstack([np.clip(H, 0, 1), ro.astype(np.float32)]))
P2 = np.where(on[..., None], p, 0)
hh = (0.000008 * fine + 0.000002 * mids) * (1 - hm) * (1 - w[..., 0])
nx, ny = normal_from(hh.astype(np.float32), P2)
n_ = np.stack([nx, -ny, np.ones_like(nx)], -1)
n_ /= np.linalg.norm(n_, axis=2, keepdims=True)
sv("T_Farmer_Head_Normal.png", n_ * 0.5 + 0.5)
# --- eyes: painted, grey-blue as on the sheet. The picture is the eyeball seen from the front.
M = 1024
y, x = np.mgrid[0:M, 0:M].astype(np.float32)
x = (x + 0.5) / M - 0.5
y = 0.5 - (y + 0.5) / M
r = np.hypot(x, y) / 0.48
a = np.arctan2(y, x)
n1 = cv2.GaussianBlur(rng.normal(0, 1, (64, 720)).astype(np.float32), (0, 0), sigmaX=1.6, sigmaY=7)
n1 /= n1.std()
IR, PU = 0.400, 0.165
fib = cv2.remap(
    n1,
    ((a + np.pi) / (2 * np.pi) * 719).astype(np.float32),
    np.clip(r / IR * 63, 0, 63).astype(np.float32),
    cv2.INTER_LINEAR,
)
E_ = np.ones((M, M, 3), np.float32) * C(206, 192, 184)
E_ = E_ * (1 - 0.22 * np.clip((r - 0.45) / 0.5, 0, 1)[..., None] * np.array([0.4, 1, 1], np.float32))
t = np.clip((r - PU) / (IR - PU), 0, 1)[..., None]
ir = C(98, 114, 128) * (1 - t) + C(66, 82, 98) * t
ir = ir * (1 + 0.16 * fib)[..., None]
ir = ir * (1 - 0.62 * np.clip((r - IR * 0.80) / (IR * 0.2), 0, 1)[..., None])
ir = ir + C(150, 128, 96) * (0.16 * np.clip(1 - (r - PU) / 0.07, 0, 1) * (r > PU))[..., None]
k = np.clip((IR - r) / 0.022 + 0.5, 0, 1)[..., None]
E_ = E_ * (1 - k) + ir * k
k = np.clip((PU - r) / 0.012 + 0.5, 0, 1)[..., None]
E_ = E_ * (1 - k) + C(8, 8, 9) * k
E_ = E_ * (1 - 0.55 * np.clip((y / 0.48 - 0.02) / 0.42, 0, 1))[..., None]
sv("T_Farmer_Eyes_BaseColor.png", E_)
# --- the tank top
tp = bpy.data.objects["Top"]
ec = {}
for q_ in tp.data.polygons:
    for k in q_.edge_keys:
        ec[k] = ec.get(k, 0) + 1
co = np.array([v.co for v in tp.data.vertices])
S = np.concatenate(
    [
        co[a] + (co[b] - co[a]) * np.linspace(0, 1, 6)[:, None]
        for (a, b), c in ec.items()
        if c == 1 and co[[a, b]][:, 2].min() > 1.12
    ]
)
kd = KDTree(len(S))
[kd.insert(q, i) for i, q in enumerate(S)]
kd.balance()
P, L = raster(tp, ["top"])
idx = np.argwhere(L == 0)
st = 4
E = np.full((N // st, N // st), 0.05, np.float32)
for i, j in np.argwhere(L[::st, ::st] == 0):
    E[i, j] = min(kd.find(P[i * st, j * st])[2] - 0.0028, 0.05)
oe = (L[::st, ::st] == 0).astype(np.float32)
for _ in range(6):
    s_ = cv2.blur(E * oe, (3, 3))
    n_ = cv2.blur(oe, (3, 3))
    g_ = (oe == 0) & (n_ > 1e-4)
    E[g_] = s_[g_] / n_[g_]
    oe[g_] = 1  # the edge's distance carries on past the cloth's own area
E = cv2.resize(E, (N, N), interpolation=cv2.INTER_LINEAR)
m, c, h = cloth(P, L, 0, np.ones((N, N, 3), np.float32), E, True)
g0 = lum(np.ones(3))
c = np.where(m[..., None], c, 0).astype(np.float32)
ok_ = m.astype(np.float32)
for _ in range(10):  # grow the cloth's own colour past the edges of its pieces
    s_ = cv2.blur(c * ok_[..., None], (5, 5))
    n_ = cv2.blur(ok_, (5, 5))
    g_ = (ok_ == 0) & (n_ > 1e-4)
    c[g_] = s_[g_] / n_[g_][:, None]
    ok_[g_] = 1
c = np.where(ok_[..., None] > 0, c, SLATE * 0.9)
nx, ny = normal_from(h.astype(np.float32), P)
nT = np.stack([nx * m, -ny * m, np.ones_like(nx)], -1)
nT /= np.linalg.norm(nT, axis=2, keepdims=True)
sv("T_Farmer_Top_BaseColor.png", np.dstack([c, np.where(E < 0.0115, 0.8, 0.88).astype(np.float32)]))
sv("T_Farmer_Top_Normal.png", nT * 0.5 + 0.5)
