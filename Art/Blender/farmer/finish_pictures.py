# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Step 8: two repairs to the pictures of paint_pictures.py. Needs SK_Farmer.fbx too. Run it once per painting."""

import bpy
import cv2
import numpy as np

from farmer.common import OUT

# The ready-made body wore a watch. Its mark is covered with the skin next to it, in colour and relief.
k = 2.048
for n in ("BaseColor", "Normal"):
    a = cv2.imread(str(OUT / f"T_Farmer_Body_{n}.png"), -1)
    x0, x1, y0, y1 = [int(v * k) for v in (935, 975, 325, 465)]
    w = x1 - x0
    src = a[y0:y1, x0 - w : x0][:, ::-1].astype(np.float32).copy()  # the skin just above the wrist, mirrored
    if n == "Normal":
        src[..., 2] = 255 - src[..., 2]  # mirrored relief: red (x) is channel 2 in BGR
    m = np.zeros((y1 - y0, w), np.float32)
    m[int(8 * k) : -int(8 * k), int(1 * k) : -int(4 * k)] = 1
    m = cv2.GaussianBlur(m, (0, 0), 3.5 * k)[..., None]
    r = a[y0:y1, x0:x1].astype(np.float32)
    a[y0:y1, x0:x1] = np.clip(r * (1 - m) + src * m + 0.5, 0, 255).astype(a.dtype)
    cv2.imwrite(str(OUT / f"T_Farmer_Body_{n}.png"), a)

# Every pixel that no part of her uses takes the colour of the nearest used one. Seen from afar Unreal blends
# neighbours, and skin beside the shorts' pieces in the picture showed as skin on the shorts' seams.
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(OUT / "SK_Farmer.fbx"))
o = [o for o in bpy.data.objects if o.type == "MESH"][0]
nm = [m.name for m in o.data.materials]
uv = np.empty(len(o.data.loops) * 2, "f4")
o.data.uv_layers[0].data.foreach_get("uv", uv)
uv = uv.reshape(-1, 2)
for k in ("Body", "Top"):
    i_ = nm.index("M_Farmer_" + k)
    c = cv2.imread(str(OUT / f"T_Farmer_{k}_BaseColor.png"), -1)
    H, W = c.shape[:2]
    m = np.zeros((H, W), np.uint8)
    for p in o.data.polygons:
        if p.material_index == i_:
            q_ = uv[list(p.loop_indices)]
            q_ = q_ - np.floor(q_.min(0))
            far = q_.max(0) > 1
            for sx in (
                (0, -1) if far[0] else (0,)
            ):  # a piece that runs over the picture's edge goes on at the other side
                for sy in ((0, -1) if far[1] else (0,)):
                    q = (q_ + [sx, sy]) * [W, -H] + [0, H] - 0.5
                    cv2.fillConvexPoly(m, np.round(q * 16).astype(np.int32), 255, cv2.LINE_8, 4)
    d, l = cv2.distanceTransformWithLabels(255 - m, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
    ys, xs = np.nonzero(m)
    lut = np.zeros((l.max() + 1, 2), np.int32)
    lut[l[ys, xs]] = np.c_[ys, xs]
    src = lut[l]
    print("##", k, "used", round((m > 0).mean(), 3))
    for n in ("BaseColor", "Normal"):
        a = cv2.imread(str(OUT / f"T_Farmer_{k}_{n}.png"), -1)
        b = a.copy()
        g = m == 0
        b[g] = a[src[..., 0][g], src[..., 1][g]]
        cv2.imwrite(str(OUT / f"T_Farmer_{k}_{n}.png"), b)
