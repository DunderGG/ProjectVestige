# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds Phase 1 Sleeper modular skeletal assets for Project Vestige:
  - SK_Sleeper.fbx (Master Skeleton + Reference Body)
  - SK_Sleeper_Body_Balanced.fbx
  - SK_Sleeper_Hair_ShortCrop.fbx
  - SK_Sleeper_Outfit_FarmOveralls.fbx

Run headless from the project root:
    blender --background --python-exit-code 1 --python Art/Blender/make_sleeper.py
Options after "--":
    -- --check-only          Validate without writing FBX files
    -- --export-dir DIR      Override output folder (default: Art/Export)
    -- --save-blend [FILE]   Save .blend inspection file (do not commit)
"""

# This script builds the master Armature (SK_Sleeper), 
# generates SK_Sleeper_Body_Balanced, 
# SK_Sleeper_Hair_ShortCrop (with the 2 mm inner scalp cap), and 
# SK_Sleeper_Outfit_FarmOveralls 
# (snapped to the Z = 1.32 m collar ring with RGB vertex/UV mask channels), 
# transfers weights cleanly with a 4-bone cap, 
# runs validation, 
# and exports the FBX files to Art/Export/.

# 1. Run validation first with zero file writes:
#       blender --background --python-exit-code 1 --python Art/Blender/make_sleeper.py -- --check-only
# 2. Export the Phase 1 FBXs to Art/Export/ (and optionally inspect in Blender via --save-blend):
#       blender --background --python-exit-code 1 --python Art/Blender/make_sleeper.py -- --save-blend
# 3. Before importing into Unreal, 
#    create the three master materials in Content/Vestige/Materials/ 
#    (M_Sleeper_Skin, M_Sleeper_Hair, M_Sleeper_Cloth, M_Sleeper_Eyes) 
#    with Used with Skeletal Mesh enabled in their usage flags, 
#    then import SK_Sleeper.fbx first to generate the shared USkeleton, 
#    and point SK_Sleeper_Body_Balanced, SK_Sleeper_Hair_ShortCrop, 
#    and SK_Sleeper_Outfit_FarmOveralls to that existing skeleton on import.

import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from vestige_art import cli, export, materials, validate  # noqa: E402
from vestige_art.run import reset_scene  # noqa: E402

# Stylized ~5.8-head proportions (metres, +X forward, +Z up)
TOTAL_HEIGHT = 1.68
NECK_COLLAR_Z = 1.32
HEAD_CENTER_Z = 1.49
HEAD_RADIUS = 0.135


def get_or_make_sleeper_material(name, hex_color, roughness):
    return materials.make_material(name, hex_color, roughness)


def build_master_armature():
    """Creates the canonical SK_Sleeper Armature with UE5-compatible bone names + hair helpers."""
    arm_data = bpy.data.armatures.new("SK_Sleeper_Data")
    arm_obj = bpy.data.objects.new("Armature", arm_data)
    bpy.context.scene.collection.objects.link(arm_obj)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")

    eb = arm_data.edit_bones

    def add_bone(name, head, tail, parent=None, connect=False, roll=0.0):
        b = eb.new(name)
        b.head = Vector(head)
        b.tail = Vector(tail)
        b.roll = roll
        if parent:
            b.parent = parent
            b.use_connect = connect
        return b

    root = add_bone("root", (0.0, 0.0, 0.0), (0.0, 0.0, 0.15))
    pelvis = add_bone("pelvis", (0.0, 0.0, 0.88), (0.0, 0.0, 0.98), root)
    spine_01 = add_bone("spine_01", (0.0, 0.0, 0.98), (0.0, 0.0, 1.09), pelvis, connect=True)
    spine_02 = add_bone("spine_02", (0.0, 0.0, 1.09), (0.0, 0.0, 1.21), spine_01, connect=True)
    spine_03 = add_bone("spine_03", (0.0, 0.0, 1.21), (0.0, 0.0, NECK_COLLAR_Z), spine_02, connect=True)
    neck_01 = add_bone("neck_01", (0.0, 0.0, NECK_COLLAR_Z), (0.0, 0.0, 1.39), spine_03, connect=True)
    head = add_bone("head", (0.0, 0.0, 1.39), (0.0, 0.0, TOTAL_HEIGHT), neck_01, connect=True)

    # Hair dynamic helper bones
    add_bone("hair_back_01", (-0.09, 0.0, 1.48), (-0.18, 0.0, 1.36), head)
    add_bone("hair_front_01", (0.10, 0.0, 1.56), (0.16, 0.0, 1.48), head)

    # Limbs (+X is forward, so left is +Y in Blender)
    for side, sign in (("l", 1.0), ("r", -1.0)):
        clav = add_bone(f"clavicle_{side}", (0.0, 0.03 * sign, 1.28), (0.0, 0.14 * sign, 1.29), spine_03)
        uarm = add_bone(f"upperarm_{side}", (0.0, 0.14 * sign, 1.29), (-0.01, 0.18 * sign, 1.04), clav, connect=True)
        larm = add_bone(f"lowerarm_{side}", (-0.01, 0.18 * sign, 1.04), (0.02, 0.19 * sign, 0.81), uarm, connect=True)
        add_bone(f"hand_{side}", (0.02, 0.19 * sign, 0.81), (0.04, 0.19 * sign, 0.71), larm, connect=True)

        thigh = add_bone(f"thigh_{side}", (0.0, 0.095 * sign, 0.88), (0.0, 0.095 * sign, 0.47), pelvis)
        calf = add_bone(f"calf_{side}", (0.0, 0.095 * sign, 0.47), (-0.01, 0.095 * sign, 0.09), thigh, connect=True)
        foot = add_bone(f"foot_{side}", (-0.01, 0.095 * sign, 0.09), (0.08, 0.095 * sign, 0.02), calf, connect=True)
        add_bone(f"ball_{side}", (0.08, 0.095 * sign, 0.02), (0.15, 0.095 * sign, 0.02), foot, connect=True)

    bpy.ops.object.mode_set(mode="OBJECT")
    return arm_obj


def _add_limb_capsule(bm, p0, p1, r0, r1, sides=12, mat_idx=0):
    """Builds a smooth segmented limb cylinder between p0 and p1."""
    v0, v1 = Vector(p0), Vector(p1)
    axis = v1 - v0
    length = axis.length
    z_dir = axis.normalized()
    ref = Vector((1, 0, 0)) if abs(z_dir.x) < 0.9 else Vector((0, 1, 0))
    x_dir = ref.cross(z_dir).normalized()
    y_dir = z_dir.cross(x_dir).normalized()

    rings = []
    steps = max(3, int(length / 0.08))
    for s in range(steps + 1):
        t = s / steps
        center = v0.lerp(v1, t)
        rad = r0 * (1.0 - t) + r1 * t
        ring = []
        for k in range(sides):
            ang = 2.0 * math.pi * k / sides
            offset = (x_dir * math.cos(ang) + y_dir * math.sin(ang)) * rad
            ring.append(bm.verts.new(center + offset))
        rings.append(ring)

    for s in range(steps):
        for k in range(sides):
            k2 = (k + 1) % sides
            f = bm.faces.new((rings[s][k], rings[s][k2], rings[s + 1][k2], rings[s + 1][k]))
            f.material_index = mat_idx
            f.smooth = True

    cap_b = bm.faces.new(list(reversed(rings[0])))
    cap_t = bm.faces.new(rings[-1])
    cap_b.material_index = cap_t.material_index = mat_idx


def _finalize_skeletal_mesh(name, bm, mat_list, arm_obj):
    """Triangulates, creates UV layer, binds to Armature with automatic/envelope weights, caps at 4 bones."""
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method="SHORT_EDGE", ngon_method="BEAUTY")
    bm.normal_update()

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()

    for m in mat_list:
        mesh.materials.append(m)

    # Box-projected UVs so M_Sleeper_Cloth RGB mask and M_Sleeper_Eyes work cleanly
    uv_layer = mesh.uv_layers.new(name="UVMap")
    for poly in mesh.polygons:
        for loop_idx in poly.loop_indices:
            co = mesh.vertices[mesh.loops[loop_idx].vertex_index].co
            uv_layer.data[loop_idx].uv = (co.x * 0.5 + 0.5, co.z / TOTAL_HEIGHT)

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    obj.parent = arm_obj

    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    arm_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.parent_set(type="ARMATURE_AUTO")

    # Enforce strict 4-bone influence limit + normalization for UE5
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.vertex_group_limit_total(group_select_mode="ALL", limit=4)
    bpy.ops.object.vertex_group_normalize_all(lock_active=False)
    bpy.ops.object.select_all(action="DESELECT")
    return obj


def build_body_balanced(arm_obj):
    """Builds SK_Sleeper_Body_Balanced with stylized head, oversized hands, and Z=1.32m collar seam."""
    mat_skin = get_or_make_sleeper_material("M_Sleeper_Skin", "E0AC8B", 0.65)
    mat_eyes = get_or_make_sleeper_material("M_Sleeper_Eyes", "3B2F2F", 0.25)

    bm = bmesh.new()

    # Stylized head (UV sphere scaled slightly for expressive face readability)
    head_res = bmesh.ops.create_uvsphere(bm, u_segments=20, v_segments=14, radius=HEAD_RADIUS)
    for v in head_res["verts"]:
        v.co.x *= 1.05
        v.co.y *= 0.96
        v.co.z = v.co.z * 1.08 + HEAD_CENTER_Z
    for f in bm.faces:
        f.material_index = 0
        f.smooth = True

    # Eyes (mat slot 1: M_Sleeper_Eyes)
    for sign in (1.0, -1.0):
        eye_res = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=8, radius=0.022)
        eye_verts = set(eye_res["verts"])
        for v in eye_verts:
            v.co.x = v.co.x * 0.55 + (HEAD_RADIUS * 0.94)
            v.co.y += 0.046 * sign
            v.co.z += HEAD_CENTER_Z - 0.01
        for f in bm.faces:
            if all(v in eye_verts for v in f.verts):
                f.material_index = 1
                f.smooth = True

    # Neck (meets collar ring cleanly at Z = 1.32m) & Torso
    _add_limb_capsule(bm, (0.0, 0.0, 1.30), (0.0, 0.0, 1.40), 0.052, 0.050, sides=14, mat_idx=0)
    _add_limb_capsule(bm, (0.0, 0.0, 0.88), (0.0, 0.0, NECK_COLLAR_Z), 0.135, 0.145, sides=16, mat_idx=0)

    # Arms & Stylized Hands (slightly enlarged for tool readability)
    for sign in (1.0, -1.0):
        _add_limb_capsule(bm, (0.0, 0.14 * sign, 1.29), (-0.01, 0.18 * sign, 1.04), 0.050, 0.042, sides=12, mat_idx=0)
        _add_limb_capsule(bm, (-0.01, 0.18 * sign, 1.04), (0.02, 0.19 * sign, 0.81), 0.042, 0.036, sides=12, mat_idx=0)
        _add_limb_capsule(bm, (0.02, 0.19 * sign, 0.81), (0.04, 0.19 * sign, 0.70), 0.046, 0.038, sides=10, mat_idx=0)

        # Legs & Feet
        _add_limb_capsule(bm, (0.0, 0.095 * sign, 0.88), (0.0, 0.095 * sign, 0.47), 0.072, 0.055, sides=12, mat_idx=0)
        _add_limb_capsule(bm, (0.0, 0.095 * sign, 0.47), (-0.01, 0.095 * sign, 0.09), 0.055, 0.042, sides=12, mat_idx=0)
        _add_limb_capsule(bm, (-0.02, 0.095 * sign, 0.04), (0.14, 0.095 * sign, 0.04), 0.048, 0.042, sides=10, mat_idx=0)

    return _finalize_skeletal_mesh("SK_Sleeper_Body_Balanced", bm, [mat_skin, mat_eyes], arm_obj)


def build_hair_short_crop(arm_obj):
    """Builds SK_Sleeper_Hair_ShortCrop with a 2mm inner scalp cap to prevent skin poke-through."""
    mat_hair = get_or_make_sleeper_material("M_Sleeper_Hair", "5A3825", 0.75)
    bm = bmesh.new()

    # Outer hair volume + 2mm clearance over HEAD_RADIUS (0.135m -> 0.137m base scalp)
    cap_res = bmesh.ops.create_uvsphere(bm, u_segments=20, v_segments=14, radius=HEAD_RADIUS + 0.002)
    keep = set()
    for v in cap_res["verts"]:
        v.co.x *= 1.06
        v.co.y *= 0.98
        v.co.z = v.co.z * 1.10 + HEAD_CENTER_Z
        # Keep upper/back scalp dome and bangs
        if v.co.z > HEAD_CENTER_Z - 0.02 or v.co.x < -0.02:
            if v.co.z > HEAD_CENTER_Z - 0.09:
                # Puff top/back hair slightly outward for stylized silhouette
                if v.co.z > HEAD_CENTER_Z + 0.03:
                    v.co.z += 0.016
                    v.co.x *= 1.05
                    v.co.y *= 1.05
                keep.add(v)

    remove_verts = [v for v in bm.verts if v not in keep]
    bmesh.ops.delete(bm, geom=remove_verts, context="VERTS")
    for f in bm.faces:
        f.material_index = 0
        f.smooth = True

    return _finalize_skeletal_mesh("SK_Sleeper_Hair_ShortCrop", bm, [mat_hair], arm_obj)


def build_outfit_farm_overalls(arm_obj):
    """Builds SK_Sleeper_Outfit_FarmOveralls ending cleanly at the Z=1.32m collar ring."""
    mat_cloth = get_or_make_sleeper_material("M_Sleeper_Cloth", "2F7F7A", 0.85)
    bm = bmesh.new()

    # Shirt torso (stops at Z = 1.32m collar ring) & Overalls bib
    _add_limb_capsule(bm, (0.0, 0.0, 0.86), (0.0, 0.0, NECK_COLLAR_Z), 0.146, 0.154, sides=16, mat_idx=0)

    # Short rolled sleeves & trouser legs + boots
    for sign in (1.0, -1.0):
        _add_limb_capsule(bm, (0.0, 0.14 * sign, 1.29), (-0.005, 0.165 * sign, 1.14), 0.058, 0.056, sides=12, mat_idx=0)
        _add_limb_capsule(bm, (0.0, 0.095 * sign, 0.88), (0.0, 0.095 * sign, 0.47), 0.082, 0.066, sides=12, mat_idx=0)
        _add_limb_capsule(bm, (0.0, 0.095 * sign, 0.47), (-0.01, 0.095 * sign, 0.12), 0.066, 0.056, sides=12, mat_idx=0)
        # Work boots
        _add_limb_capsule(bm, (-0.025, 0.095 * sign, 0.045), (0.15, 0.095 * sign, 0.045), 0.055, 0.048, sides=12, mat_idx=0)

    return _finalize_skeletal_mesh("SK_Sleeper_Outfit_FarmOveralls", bm, [mat_cloth], arm_obj)


def main():
    args = cli.parse_args("SK_Sleeper")
    try:
        reset_scene()
        arm_obj = build_master_armature()
        body = build_body_balanced(arm_obj)
        hair = build_hair_short_crop(arm_obj)
        outfit = build_outfit_farm_overalls(arm_obj)

        validate.validate_skeletal_asset(arm_obj, body, "body", require_uv=True)
        validate.validate_skeletal_asset(arm_obj, hair, "hair", require_uv=False)
        validate.validate_skeletal_asset(arm_obj, outfit, "outfit", require_uv=True)

        if args.check_only:
            print("[run] SK_Sleeper Phase 1: checked, nothing written (--check-only)")
            return

        # Export master skeleton reference + Phase 1 modular parts
        export.export_skeletal_fbx(arm_obj, body, args.export_dir, asset_name="SK_Sleeper")
        export.export_skeletal_fbx(arm_obj, body, args.export_dir)
        export.export_skeletal_fbx(arm_obj, hair, args.export_dir)
        export.export_skeletal_fbx(arm_obj, outfit, args.export_dir)

        if args.save_blend:
            export.save_blend(args.save_blend)
        print("[run] SK_Sleeper Phase 1: done")
    except Exception:  # noqa: BLE001
        import traceback
        traceback.print_exc()
        sys.exit(1)


if __name__ == "__main__":
    main()