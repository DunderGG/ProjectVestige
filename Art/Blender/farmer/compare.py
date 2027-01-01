# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Measures the built files against the ones in Art/Export/Farmer, which are in the game. Prints, never fails."""

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import cv2
from mathutils.kdtree import KDTree
import numpy as np

from farmer.common import ART_BLENDER, OUT

KEPT = ART_BLENDER.parent / "Export" / "Farmer"


def body(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    found = next(item for item in bpy.data.objects if item.type == "MESH")
    return np.array([found.matrix_world @ vertex.co for vertex in found.data.vertices]), len(found.data.polygons)


def distances(points, others):
    """From each point to the nearest of the others, in millimetres: the order of the points may differ."""
    tree = KDTree(len(others))
    for index, other in enumerate(others):
        tree.insert(other, index)
    tree.balance()
    return np.array([tree.find(point)[2] for point in points]) * 1000


def strands(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.alembic_import(filepath=str(path))
    found = {}
    for item in bpy.data.objects:
        if item.type == "CURVES":
            values = np.empty(len(item.data.points) * 3, "f4")
            item.data.attributes["position"].data.foreach_get("vector", values)
            found[item.name] = values
    return found


def pose(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    armature = next(item for item in bpy.data.objects if item.type == "ARMATURE")
    frames = []
    for frame in range(int(bpy.context.scene.frame_start), int(bpy.context.scene.frame_end) + 1, 20):
        bpy.context.scene.frame_set(frame)
        frames.append([armature.matrix_world @ bone.head for bone in armature.pose.bones])
    return np.array(frames)


if (OUT / "SK_Farmer.fbx").is_file():
    (new, new_faces), (kept, kept_faces) = body(OUT / "SK_Farmer.fbx"), body(KEPT / "SK_Farmer.fbx")
    there, back = distances(new, kept), distances(kept, new)
    print(f"## body: {new_faces} triangles, kept {kept_faces}; points off by {there.mean():.4f} mm on average, "
          f"{max(there.max(), back.max()):.2f} mm at most, {(there > 0.1).sum()} of {len(new)} by more than 0.1 mm")
for picture in sorted(KEPT.glob("T_Farmer_*.png")):
    if (OUT / picture.name).is_file():
        new, kept = (cv2.imread(str(folder / picture.name), cv2.IMREAD_UNCHANGED).astype(int) for folder in (OUT, KEPT))
        off = np.abs(new - kept) if new.shape == kept.shape else None
        print(f"## {picture.name}: " + (f"size {new.shape}, kept {kept.shape}" if off is None else
              f"off by {off.mean():.3f} of 255 on average, {100 * (off.max(2) > 4).mean():.2f} % by more than 4"))
if (OUT / "Groom_Farmer_Hair.abc").is_file():
    new, kept = strands(OUT / "Groom_Farmer_Hair.abc"), strands(KEPT / "Groom_Farmer_Hair.abc")
    for name in sorted(set(new) | set(kept)):
        same = name in new and name in kept and new[name].shape == kept[name].shape
        print(f"## {name}: " + (f"off by {np.abs(new[name] - kept[name]).max():.5f} m at most" if same else "differs"))
if (OUT / "AS_Farmer_Idle.fbx").is_file():
    new, kept = pose(OUT / "AS_Farmer_Idle.fbx"), pose(KEPT / "AS_Farmer_Idle.fbx")
    print("## standing pose: " + (f"joints off by {1000 * np.abs(new - kept).max():.4f} mm at most"
                                  if new.shape == kept.shape else "differs"))
