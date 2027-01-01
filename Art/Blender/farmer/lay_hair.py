# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 4: her hair as strands on the bald head, brushed back to a high ponytail, thin and soft at the hairline.

Every strand is placed by its angle round the hair tie, so this layout fits a ponytail only. The places come from
data/farmer_hair_measurements.json; the strands themselves are all made here, from fixed seeds. Writes hair.npz
(the strands, moved with the head as join_head.py moves it), hairline.npz and tie.npz.
"""

import json
import math

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import numpy as np

from farmer.common import HEAD, MEASURED, WORK

rng = np.random.default_rng(5)
measured = json.loads(MEASURED.read_text(encoding="utf-8"))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(HEAD))
o = bpy.data.objects["SleeperF_Head"]
V = np.array([o.matrix_world @ v.co for v in o.data.vertices])
Q = [list(p.vertices) for p in o.data.polygons]
mid = np.array([V[q].mean(0) for q in Q])
ear = (
    (np.abs(mid[:, 0]) > 0.0775)
    & (mid[:, 2] > 0.225)
    & (mid[:, 2] < 0.335)
    & (mid[:, 1] > -0.055)
    & (mid[:, 1] < 0.03)
)
full = BVHTree.FromPolygons(V.tolist(), Q)
bald = BVHTree.FromPolygons(V.tolist(), [q for q, e in zip(Q, ear) if not e])
unit = lambda a: a / np.linalg.norm(a, axis=-1, keepdims=True)
sm = lambda x: np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1))
tie = np.array(measured["tie"])
C = np.array([0, -0.005, 0.300])
pole = unit(tie - C)
e1 = unit(np.cross(pole, [1, 0, 0]))
e1 = e1 if e1[1] < 0 else -e1
e2 = np.cross(pole, e1)
e2 = e2 if e2[0] < 0 else -e2


def polar(p):
    d = unit(p - C)
    return np.arctan2(d @ e2, d @ e1), np.arccos(np.clip(d @ pole, -1, 1))


def direc(al, th):
    al = np.asarray(al)[..., None]
    th = np.asarray(th)[..., None]
    return pole * np.cos(th) + np.sin(th) * (e1 * np.cos(al) + e2 * np.sin(al))


# the hairline that was read from our earlier hair, which followed the sheet
gg = np.linspace(0, np.pi, 60)
hl = np.array(measured["hairline"])
k = np.array([1, 2, 3, 2, 1.0]) / 9
hl = np.convolve(np.r_[hl[2:0:-1], hl, hl[-2:-4:-1]], k, "valid")
gd = np.degrees(gg)
cap = np.interp(gd, [0, 30, 50, 62, 70, 82, 94, 106], [180, 180, 180, 106, 105, 101, 99, 180])
hl = np.minimum(hl, np.radians(cap))
hl = np.convolve(
    np.r_[hl[3:0:-1], hl, hl[-2:-5:-1]], np.array([1, 2, 3, 4, 3, 2, 1]) / 16, "valid"
)  # no sideburns: the hair in front of the ears is pulled back too


def hairline(a):
    return np.interp(np.abs((np.asarray(a) + np.pi) % (2 * np.pi) - np.pi), gg, hl)


np.savez(WORK / "hairline.npz", gg=gg, hl=hl, C=C, pole=pole, e1=e1, e2=e2, tie=tie)
print("## tie", tie.round(3), "hairline", np.c_[np.degrees(gg), np.degrees(hl)].round(0)[::6].tolist())
NA, NT = 144, 72
ga = np.linspace(-np.pi, np.pi, NA, endpoint=False)
gt = np.linspace(0, 2.6, NT)
G = np.full((NA, NT), np.nan)
for i, x in enumerate(ga):
    for j, y in enumerate(gt):
        d = direc(x, y)
        h = bald.ray_cast(Vector(C + d * 0.3), Vector(-d))
        G[i, j] = np.linalg.norm(np.array(h[0]) - C) if h[0] else np.nan
for i in range(NA):
    b = np.isnan(G[i])
    G[i, b] = np.interp(gt[b], gt[~b], G[i, ~b])
for _ in range(2):
    G = (np.roll(G, 1, 0) + 2 * G + np.roll(G, -1, 0)) / 4
    G[:, 1:-1] = (G[:, :-2] + 2 * G[:, 1:-1] + G[:, 2:]) / 4
DROP = 0.010
EN = np.linalg.norm(tie - C) - DROP
tie0 = tie.copy()
tie = tie - pole * DROP
T0 = 0.085  # the tie sits closer to the head
# pulled hair runs the shortest way over the skull to the tie, so its surface has no hollow in front of the tie
SK = G.copy()
for i in range(NA):
    x_, y_ = G[i] * np.sin(gt), G[i] * np.cos(gt)
    p = np.array([EN * np.sin(T0), EN * np.cos(T0)])
    j = int(np.searchsorted(gt, T0))
    G[i, :j] = EN
    while gt[j] < 1.45:
        c = slice(j + (1 if j < NT - 1 else 0), int(np.searchsorted(gt, 1.6)))
        dx, dy = x_[c] - p[0], y_[c] - p[1]
        k_ = np.arange(NT)[c]
        ang = np.unwrap(np.arctan2(dy, dx))
        ang = np.where(np.arctan2(dy, dx) > 1.6, -9, np.arctan2(dy, dx))
        n = k_[np.argmax(ang)]
        q = np.array([x_[n], y_[n]])
        for m in range(j, n + 1):
            d = np.array([np.sin(gt[m]), np.cos(gt[m])])
            e = q - p
            den = d[0] * e[1] - d[1] * e[0]
            if abs(den) > 1e-9:
                G[i, m] = max(SK[i, m], (p[0] * e[1] - p[1] * e[0]) / den)
        p = q
        j = max(n, j + 1)
for _ in range(4):
    G = (np.roll(G, 1, 0) + 2 * G + np.roll(G, -1, 0)) / 4
for _ in range(2):
    G[:, 5:-1] = (G[:, 4:-2] + 2 * G[:, 5:-1] + G[:, 6:]) / 4
G = np.maximum(G, SK)
print("## hair above the skull, front line mm", ((G - SK)[NA // 2, ::6] * 1000).round(1).tolist())


def rad(a, t):
    x = ((np.asarray(a) + np.pi) % (2 * np.pi)) / (2 * np.pi) * NA
    i = np.floor(x).astype(int) % NA
    fx = x - np.floor(x)
    y = np.clip(np.asarray(t) / 2.6 * (NT - 1), 0, NT - 1.001)
    j = y.astype(int)
    fy = y - j
    k = (i + 1) % NA
    return (G[i, j] * (1 - fx) + G[k, j] * fx) * (1 - fy) + (G[i, j + 1] * (1 - fx) + G[k, j + 1] * fx) * fy


def lift(s, a):
    s = np.clip(s, 0, 1)
    top = 0.5 + 0.5 * np.cos(a)
    return 0.0004 + (0.0030 + 0.0062 * top) * sm(s * 2.2) * (1 - 0.88 * sm((s - 0.62) / 0.36))


NP = 22
SH = []


def clumps(n, per, s0f, spread, ex, wob, taper=0.55, soft=0.035, end=0.99, shade=0.13):
    out = []
    for z in range(n):
        a0 = -np.pi + 2 * np.pi * ((z * 0.618034) % 1.0 + rng.uniform(-0.5, 0.5) / n)
        s0 = s0f()
        k = per
        e = rng.uniform(*ex)
        w = rng.uniform(*wob)
        f = rng.uniform(3, 6)
        ph = rng.uniform(0, 6.28)
        bow = rng.uniform(0.45, 0.95)
        aa = a0 + rng.normal(0, spread, k)
        ss = s0 + rng.normal(0, 0.012, k) + rng.exponential(soft, k)
        ss = ss + np.exp(-(((abs(a0) - 1.2) / 0.38) ** 2)) * rng.exponential(0.034, k)
        u = np.linspace(0, 1, NP)[None]
        s = ss[:, None] * (1 - u) + end * u
        cl = 1 - taper * sm(u * 2.2)
        al = a0 + (aa - a0)[:, None] * cl
        al = al + (
            w * np.sin(s * f + ph)
            + (
                bow * np.sin(a0) * (1 + np.cos(a0)) / 2
                + 0.50 * np.sign(a0) * np.exp(-(((abs(a0) - 1.15) / 0.36) ** 2))
            )
            + rng.normal(0, 0.016, (k, 1)) * np.sin(s * 7 + rng.uniform(0, 6.28, (k, 1)))
        ) * np.sin(np.pi * np.clip(s, 0, 1))
        t = np.maximum(hairline(aa)[:, None] * (1 - s), 0.085)
        d = direc(al, t)
        grow = sm(u * 3.0)
        L = lift(s, al) * rng.uniform(0.25, 1.0, (k, 1)) + e * np.sin(
            np.pi * np.clip(s, 0, 1)
        ) ** 0.7 * rng.uniform(0.6, 1.1, (k, 1))
        rr = rad(al, t) + 0.0003 + L * grow
        q = sm((s - 0.90) / 0.09)
        en = EN + rng.normal(0, 0.0015, (k, 1))
        out.append(C + d * (rr * (1 - q) + en * q)[..., None])
        SH.append(np.clip(rng.normal(0, shade) + rng.normal(0, 0.06, k), -0.4, 0.4))
    return np.concatenate(out)


A = [
    clumps(
        440,
        34,
        lambda: rng.uniform(-0.03, 0.07),
        0.026,
        (0.0002, 0.0046),
        (0.03, 0.13),
        0.62,
        0.060,
        0.99,
        0.17,
    ),
    clumps(
        330,
        34,
        lambda: 1 - math.sqrt(1 - rng.uniform(0.0, 0.80)),
        0.045,
        (0.0, 0.0050),
        (0.03, 0.13),
        0.6,
        0.035,
        0.99,
        0.17,
    ),
    clumps(3000, 1, lambda: rng.uniform(-0.075, 0.03), 0.02, (0.0, 0.0012), (0.01, 0.06), 0.1, 0.02),
]
SC = np.concatenate(A)
shS = np.concatenate(SH)
SH = []
fly = clumps(200, 2, lambda: rng.uniform(-0.02, 0.3), 0.05, (0.003, 0.012), (0.05, 0.18), 0.1)
shF = np.concatenate(SH)
SH = []
# baby hairs: short, fine, each its own way, thinning out over about a centimetre in front of the hairline
k = 5200
aa = rng.uniform(-np.pi, np.pi, k)
side_ = (np.abs(aa) > 0.75) & (np.abs(aa) < 1.65) & (rng.random(k) < 0.35)
aa = np.where(side_, rng.uniform(-0.7, 0.7, k), aa)
s0 = 0.03 - np.abs(rng.normal(0, 0.050, k))
Lb = rng.uniform(0.06, 0.24, k)
u = np.linspace(0, 1, 8)[None]
s = s0[:, None] + Lb[:, None] * u
al = (
    aa[:, None]
    + (0.55 * np.sin(aa)[:, None] * (1 + np.cos(aa))[:, None] / 2 + rng.normal(0, 0.35, (k, 1)))
    * Lb[:, None]
    * u
    + rng.normal(0, 0.03, (k, 1)) * u**2
)
t = hairline(aa)[:, None] * (1 - s)
d = direc(al, t)
BB = C + d * (rad(al, t) + 0.0002 + rng.uniform(0.0002, 0.0022, (k, 1)) * np.sin(np.pi * u * 0.8))[..., None]
AX = np.array([-0.049, 0.662, 0.748])
AX /= np.linalg.norm(AX)
TL_ = np.array(measured["tail"]) - pole * DROP


# the ponytail: broad locks, each with its own wave, instead of one wave shared by all (which caught the light in stripes)
def newtail(M):
    r_ = np.random.default_rng(21)
    m = len(M)
    ker = np.hanning(9)[1:-1]
    ker /= ker.sum()
    Mp = np.r_[2 * M[0] - M[3:0:-1], M, 2 * M[-1] - M[-2:-5:-1]]
    Ms = np.stack([np.convolve(Mp[:, j], ker, "valid") for j in range(3)], 1)
    w_ = sm((np.arange(m) - 9) / 5)[:, None]
    M = M * (1 - w_) + Ms * w_
    e_ = np.linspace(0, 1, 24)[1:, None]
    M = np.r_[M, M[-1] + e_ * np.array([-0.004, 0.004, -0.175])]
    l_ = np.r_[0, np.cumsum(np.linalg.norm(np.diff(M, axis=0), axis=1))]
    M = np.stack(
        [np.interp(np.linspace(0, l_[-1], m), l_, M[:, j]) for j in range(3)], 1
    )  # as long as on the sheet: down to the middle of the back
    L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(M, axis=0), axis=1))]
    TL = L[-1]
    T = unit(np.gradient(M, axis=0))
    A = np.zeros((m, 3))
    a = np.array([1.0, 0, 0])
    for i in range(m):
        a = a - T[i] * (a @ T[i])
        a /= np.linalg.norm(a)
        A[i] = a
    B = np.cross(T, A)
    at = lambda F, s: np.stack([np.interp(s * TL, L, F[:, j]) for j in range(3)], -1)
    print("## tail length", TL.round(3))
    R = lambda s: np.interp(
        s, [0, 0.044, 0.10, 0.22, 0.42, 0.72, 1.0], [0.0095, 0.015, 0.028, 0.043, 0.048, 0.041, 0.022]
    )
    out = []
    sh = []
    NL, NC, NS = 34, 9, 60
    gold = 2.399963
    for l in range(NL):
        rl = np.sqrt((l + 0.5) / NL) * 0.80
        pl = l * gold + r_.normal(0, 0.2)
        lam = r_.uniform(0.092, 0.150)
        ph = r_.uniform(0, 2 * np.pi)
        am = r_.uniform(0.0095, 0.0165)
        tone = r_.normal(0, 0.17)
        drift = r_.normal(0, 0.0035, 2)
        tilt = r_.uniform(0, np.pi)
        chir = r_.choice([-1, 1])
        for c in range(NC):
            a0 = np.array([rl * np.cos(pl), rl * np.sin(pl)]) + r_.normal(0, 0.085, 2)
            ln = (1.0 - 0.34 * r_.uniform(0, 1) ** 1.3) if c < NC - 1 else r_.uniform(0.58, 0.82)
            p2 = ph + r_.normal(0, 0.30)
            la = lam * r_.normal(1, 0.05)
            a2 = am * r_.uniform(0.75, 1.2)
            t2 = tone + r_.normal(0, 0.13)
            f3 = r_.uniform(9, 17)
            p3 = r_.uniform(0, 6.28)
            u = np.linspace(0, 1, m)[None] * ln * np.clip(1 - r_.exponential(0.05, (NS, 1)), 0.75, 1)
            q = u * TL
            g = sm((q - 0.035) / 0.14)
            rr = R(np.clip(u, 0, 1))
            s0 = r_.normal(0, 1, (NS, 2))
            s0 /= np.maximum(1, np.linalg.norm(s0, axis=1, keepdims=True) / 1.9)
            pin = 0.0008 + 0.0019 * np.sin(np.pi * np.clip(u / ln, 0, 1)) ** 0.7 + 0.0003 * u
            k = 2 * np.pi * q / la + p2 + r_.normal(0, 0.11, (NS, 1))
            aw = a2 * r_.normal(1, 0.12, (NS, 1)) * g * (1 + 0.25 * u)
            fr = (
                r_.normal(0, 0.0009, (NS, 1))
                * np.sin(q * r_.uniform(35, 80, (NS, 1)) + r_.uniform(0, 6.28, (NS, 1)))
                * g
            )
            wa, wb = aw * np.sin(k) + 0.0016 * g * np.sin(f3 * u + p3), aw * 0.62 * chir * np.cos(k)
            ca, sa = np.cos(tilt), np.sin(tilt)
            x = a0[0] * rr + s0[:, :1] * pin + wa * ca - wb * sa + drift[0] * g * u * 3 + fr
            y = (a0[1] * rr) * 0.86 + s0[:, 1:] * pin + (wa * sa + wb * ca) * 0.85 + drift[1] * g * u * 3 + fr
            uc = np.clip(u, 0, 1)
            P = at(M, uc) + at(A, uc) * x[..., None] + at(B, uc) * y[..., None]
            P[..., 2] -= np.clip(u - 1, 0, 1) * TL
            out.append(P)
            sh.append(t2 + r_.normal(0, 0.05, NS))
    k = 260
    u = np.linspace(0, 1, m)[None] * r_.uniform(0.45, 1, (k, 1))
    q = u * TL
    an = r_.uniform(0, 6.28, (k, 1))
    g = sm((q - 0.03) / 0.2)
    rr = R(u) * r_.uniform(0.8, 1.12, (k, 1)) + g * r_.exponential(0.006, (k, 1)) * u
    w = (
        r_.uniform(0.006, 0.015, (k, 1))
        * g
        * np.sin(2 * np.pi * q / r_.uniform(0.09, 0.17, (k, 1)) + r_.uniform(0, 6.28, (k, 1)))
    )  # loose single hairs round it
    out.append(
        at(M, u)
        + at(A, u) * (rr * np.cos(an) + w * np.sin(an))[..., None]
        + at(B, u) * (rr * np.sin(an) * 0.86 - w * np.cos(an))[..., None]
    )
    sh.append(r_.normal(0.05, 0.08, k))
    # smooth guide strands for the swing, no waves, so the movement can't pull the waves straight; last in the list
    q_ = np.array(
        [[0, 0]]
        + [[0.42 * np.cos(t), 0.42 * np.sin(t)] for t in np.arange(6) * np.pi / 3]
        + [[0.92 * np.cos(t), 0.92 * np.sin(t)] for t in np.arange(12) * np.pi / 6 + 0.2]
    )
    u = np.linspace(0, 1, m)[None] * np.ones((len(q_), 1))
    rr = R(u)
    out.append(
        at(M, u) + at(A, u) * (q_[:, :1] * rr)[..., None] + at(B, u) * (q_[:, 1:] * rr * 0.86)[..., None]
    )
    sh.append(np.zeros(len(q_)))  # 19 of them
    return np.concatenate(out), np.clip(np.concatenate(sh), -0.4, 0.4)


TL_, shT = newtail(TL_)


def gather(P):
    d = P - tie
    a = d @ AX
    rv = d - a[..., None] * AX
    r = np.linalg.norm(rv, axis=-1)
    lim = 0.0112 + 0.75 * np.maximum(np.abs(a) - 0.0075, 0)
    lim = np.where(np.linalg.norm(d, axis=-1) < 0.05, lim, 9)
    f = np.minimum(1, lim * np.tanh(r / lim * 1.15) / np.maximum(r, 1e-6))
    return tie + a[..., None] * AX + rv * f[..., None]


TL_[:, :14] = gather(TL_[:, :14])
SC[:, -3:] = gather(SC[:, -3:])
np.savez(WORK / "tie.npz", tie=tie, AX=AX)
# the tail hangs a little further back, clear of the shoulder, instead of being pressed flat against it
BK = 0.075
m_ = TL_.shape[1]
g_ = np.clip(np.arange(m_) / 16, 0, 1)[None]
an_ = BK * g_ * g_ * (3 - 2 * g_)
d_ = TL_ - tie
TL_ = np.stack(
    [
        TL_[..., 0],
        tie[1] + d_[..., 1] * np.cos(an_) - d_[..., 2] * np.sin(an_),
        tie[2] + d_[..., 1] * np.sin(an_) + d_[..., 2] * np.cos(an_),
    ],
    -1,
)
S = 1.03
place = lambda p: (p - np.array([0.0003, -0.010, 0.1695])) * S + np.array([0, 0.063, 1.484])
out = {}
for n, P in (("scalp", SC), ("fly", fly), ("baby", BB), ("tail", TL_)):
    npt = P.shape[1]
    p = P.reshape(-1, 3).copy()
    pushed = 0
    if n != "wrap":
        for i in range(len(p)):
            root = i % npt == 0 and n != "tail"
            if n == "tail" and (p[i, 1] > 0.10 or p[i, 2] > 0.40):
                continue
            co, no, _, ds = full.find_nearest(Vector(p[i]), 0.03)
            if co is None:
                continue
            sd = (Vector(p[i]) - co).dot(no)
            want = -0.0006 if root else (0.0004 if n in ("baby",) or i % npt < 3 else 0.0010)
            if root or sd < want:
                p[i] = np.array(co + no * want)
                pushed += 1
    out[n] = place(p.reshape(P.shape)).astype("f4")
    dp_ = np.linalg.norm(p.reshape(P.shape) - P, axis=-1)
    n == "tail" and print(
        "## tail pushed mm by point",
        (dp_.max(0) * 1000).round(0).astype(int).tolist(),
        (dp_ > 0).mean(0).round(2).tolist(),
    )
    print("##", n, P.shape, "pushed %", round(100 * pushed / len(p), 1))
k = len(out["tail"])
out["sh_scalp"] = shS
out["sh_fly"] = shF
out["sh_baby"] = rng.normal(-0.02, 0.08, k and len(BB))
out["sh_tail"] = shT
np.savez(WORK / "hair.npz", **out)
