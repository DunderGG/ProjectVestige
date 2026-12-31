# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""The gate before the export. validate_asset() prints what the asset is and raises
ValidationError, listing every problem, if it breaks a rule. run() turns the error into a
non-zero exit status, so a broken asset is never exported by a script that "succeeds".

What it checks (the rules are in CONTRIBUTING.md, section 5):
- the scene is metric with unit scale 1.0, and holds only this asset's objects;
- the main object is named like the Unreal asset (SM_...), with no parent and an identity
  transform (everything is in the vertices), and its pivot on the floor in the middle of its
  footprint;
- the size, if the script says what it must be;
- triangles against the budget of its kind, or a stated reason for going over;
- every polygon is a triangle, no zero-area faces, no doubled vertices, no loose vertices, no
  flipped face next to a neighbour, no edge shared by more than two faces, no closed piece that is
  inside out;
- material slots: every one has a material named MI_..., and every one is used;
- a textured mesh has exactly one UV map, inside the texture;
- collision: UCX_<Mesh>_NN shapes, convex, closed, simple, no material, identity transform, the
  highest one reaching 0.46 m so the farmer can't step onto it (and none if the script says the
  player walks through the asset).

A "kit" piece (a building kit's wall, roof or floor, make_house_kit.py) snaps to a grid instead of
standing in the middle of its footprint: its pivot and bottom rules are replaced by the exact bounds
the script expects (bounds=), it has no lowest collision top (a floor slab is meant to be walked on),
and it needs exactly one UV map, which may leave the texture (the surfaces tile).

"prop" and "building" stand on the ground. A "tool" is held instead: its pivot is where the hand grips,
marked by a SOCKET_Grip empty, and it has no collision. A crop (the pivot at the soil, no collision, under
1,000 triangles) needs its own pivot rule: add it with the first script for one.
"""

import hashlib
import re

import bmesh
import bpy
from mathutils import Matrix, Vector

from .geometry import signed_volume

# Triangles an asset of each kind must stay under: CONTRIBUTING.md, section 5, Budgets ("hundreds" for a
# small prop, under about 2,000 for a tool, under about 10,000 for a building).
BUDGETS = {"prop": 1000, "tool": 2000, "building": 10000, "kit": 2000}   # "kit" is one piece; the whole house is a building

UCX_MAX_VERTS = 32
# The farmer steps up anything 0.45 m high or lower: that is Unreal's default MaxStepHeight for a character,
# and the project sets none (VestigeCharacter.cpp only sets the capsule size). A solid thing whose
# highest collision shape ends at or under it would be climbed onto, not bumped into.
FARMER_STEP_HEIGHT = 0.45
MIN_COLLISION_TOP = FARMER_STEP_HEIGHT + 0.01   # m
GRIP_SOCKET = "SOCKET_Grip"
SOCKET_REACH = 0.03   # m, how far a socket may be from the surface: the middle of a thick handle
EPS_AREA = 1e-9    # m^2
EPS_DOUBLE = 1e-5  # m
EPS_TRANSFORM = 1e-6


class ValidationError(Exception):
    pass


def _fmt(values):
    return "(" + ", ".join(f"{v:.3f}" for v in values) + ")"


def _identity_problem(obj, label):
    if obj.parent is not None:
        return f"{label} has a parent ({obj.parent.name})"
    delta = obj.matrix_world - Matrix.Identity(4)
    if max(abs(c) for row in delta for c in row) > EPS_TRANSFORM:
        return f"{label} has a location, rotation or scale; build it at the origin in the vertices"
    return None


def _islands(bm):
    """Groups of faces joined by shared edges."""
    seen, islands = set(), []
    for start in bm.faces:
        if start in seen:
            continue
        island, stack = [], [start]
        seen.add(start)
        while stack:
            face = stack.pop()
            island.append(face)
            for edge in face.edges:
                for other in edge.link_faces:
                    if other not in seen:
                        seen.add(other)
                        stack.append(other)
        islands.append(island)
    return islands


def _is_closed(faces):
    return all(len(edge.link_faces) == 2 for face in faces for edge in face.edges)


def _fingerprint(obj):
    mesh = obj.data
    mesh.calc_loop_triangles()
    tris = []
    for t in mesh.loop_triangles:
        pts = [tuple(round(c, 5) for c in mesh.vertices[i].co) for i in t.vertices]
        tris.append((tuple(sorted(pts)), t.material_index))
    tris.sort()
    slots = [s.material.name if s.material else None for s in obj.material_slots]
    return hashlib.sha1(repr((tris, slots)).encode()).hexdigest()[:12]


def _check_collision(asset, problems, report):
    name = asset.main.name
    tops = []
    for index, obj in enumerate(asset.collision):
        label = obj.name
        if obj.name != f"UCX_{name}_{index:02d}":
            problems.append(f"{label}: expected the name UCX_{name}_{index:02d}")
        if obj.type != "MESH":
            problems.append(f"{label}: a collision shape must be a mesh")
            continue
        problem = _identity_problem(obj, label)
        if problem:
            problems.append(problem)
        if len(obj.material_slots):
            problems.append(f"{label}: a collision shape must have no material")
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        bm.normal_update()
        if len(bm.verts) > UCX_MAX_VERTS:
            problems.append(f"{label}: {len(bm.verts)} vertices; keep a collision shape simple (at most {UCX_MAX_VERTS})")
        if not bm.faces or not _is_closed(bm.faces):
            problems.append(f"{label}: must be a closed solid")
        elif signed_volume(bm.faces) <= 0:
            problems.append(f"{label}: is inside out")
        for face in bm.faces:
            origin = face.verts[0].co
            if any((v.co - origin).dot(face.normal) > 1e-4 for v in bm.verts):
                problems.append(f"{label}: is not convex (Unreal makes a convex hull of it, which would differ)")
                break
        report["collision"].append(f"{label}: {len(bm.verts)} verts, {len(bm.faces)} tris")
        tops.append(max((v.co.z for v in bm.verts), default=0.0))
        bm.free()
    report["collision_top"] = max(tops, default=None)


def _check_sockets(asset, kind, problems, report):
    names = [socket.name for socket in asset.sockets]
    report["sockets"] = [f"{s.name} {_fmt(s.matrix_world.translation)}" for s in asset.sockets]
    if kind == "tool" and GRIP_SOCKET not in names:
        problems.append(f"a tool needs a {GRIP_SOCKET} empty where the hand grips (add_socket)")
    for socket in asset.sockets:
        label, place = socket.name, socket.matrix_world.translation
        if not re.fullmatch(r"SOCKET_[A-Za-z0-9]+", label):
            problems.append(f"{label}: name a socket SOCKET_<Name>")
        if socket.type != "EMPTY" or socket.parent is not asset.main:
            problems.append(f"{label}: a socket must be an empty with the mesh as its parent")
        turned = socket.matrix_world.to_3x3() - Matrix.Identity(3)
        if max(abs(c) for row in turned for c in row) > EPS_TRANSFORM:
            problems.append(f"{label}: is turned or scaled")
        found, nearest, _, _ = asset.main.closest_point_on_mesh(place)
        if not found or (nearest - place).length > SOCKET_REACH:
            problems.append(f"{label}: is more than {SOCKET_REACH} m from the mesh")
        if label == GRIP_SOCKET and place.length > EPS_TRANSFORM:
            problems.append(f"{label}: must be at the origin, a tool's pivot is where the hand grips")


def validate_asset(asset, kind, size=None, size_tol=0.01, pivot_tol=0.02, collision=True,
                   budget_reason=None, bounds=None, bounds_tol=0.002):
    """Checks the asset, prints a summary and raises ValidationError listing every problem.

    kind           "prop", "tool", "building" or "kit": picks the triangle budget. A prop and a building stand on the
                   ground, so the origin must be where the asset touches it, in the middle of its footprint. A
                   tool's origin is where the hand grips it, with a SOCKET_Grip there; pass collision=False.
                   A kit piece has bounds instead.
    bounds         for a kit piece only, and required there: ((x, y, z) lowest, (x, y, z) highest)
                   around the pivot, in metres, as the grid needs them.
    bounds_tol     how far a kit piece's bounds may be from them, in metres.
    size           the size the asset must have, (x, y, z) in metres, None for an axis that is free.
                   Use it when a size is a promise to something else (the footprint the game's
                   interaction box is made for).
    collision      True (the default): the player bumps into it, so UCX_ shapes are required, and the
                   highest must reach 0.46 m, since the farmer steps up 0.45 m.
                   False: the player walks through it, so there must be none.
    budget_reason  the reason to go over the budget; without one, going over is an error.
    """
    if kind not in BUDGETS:
        raise ValueError(f"kind must be one of {sorted(BUDGETS)}, not {kind!r}")
    if (kind == "kit") != (bounds is not None):
        raise ValueError("bounds= is required for a kit piece and only for a kit piece")
    problems, notes = [], []
    main = asset.main
    name = main.name
    scene = bpy.context.scene
    bpy.context.view_layer.update()  # so matrix_world is current, whatever was changed last
    report = {"name": name, "kind": kind, "collision": []}

    if not re.fullmatch(r"SM_[A-Za-z0-9]+(_[A-Za-z0-9]+)*", name):
        problems.append(f"the main object is called {name}; name it like the Unreal asset, SM_<Name> (CodingGuidelines.md, 14.2)")
    if scene.unit_settings.system != "METRIC" or abs(scene.unit_settings.scale_length - 1.0) > 1e-9:
        problems.append("the scene units must be metric with unit scale 1.0, so one Blender metre is one Unreal metre")
    stray = [o.name for o in scene.objects if o not in asset.objects]
    if stray:
        problems.append(f"objects that are not part of the asset are in the scene: {stray}")
    if main.type != "MESH":
        raise ValidationError(f"{name} is not a mesh")
    problem = _identity_problem(main, name)
    if problem:
        problems.append(problem)

    mesh = main.data
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.normal_update()
    if not bm.faces:
        problems.append(f"{name} has no faces")
    xs = [v.co.x for v in bm.verts] or [0.0]
    ys = [v.co.y for v in bm.verts] or [0.0]
    zs = [v.co.z for v in bm.verts] or [0.0]
    lo, hi = Vector((min(xs), min(ys), min(zs))), Vector((max(xs), max(ys), max(zs)))
    dims = hi - lo
    tris = sum(len(f.verts) - 2 for f in bm.faces)
    report.update(tris=tris, verts=len(bm.verts), bounds=(tuple(lo), tuple(hi)), size=tuple(dims))

    if any(len(f.verts) != 3 for f in bm.faces):
        problems.append("not every polygon is a triangle; finish_object() triangulates, so the mesh was changed after it")
    held = kind == "tool"
    if kind == "kit":
        for label, want, have in (("lowest", bounds[0], lo), ("highest", bounds[1], hi)):
            if any(abs(w - h) > bounds_tol for w, h in zip(want, have)):
                problems.append(f"the {label} corner of the bounds is {_fmt(have)} but the grid needs {_fmt(want)} "
                                f"(+/- {bounds_tol})")
    elif not held:
        if abs(lo.z) > 0.002:
            problems.append(f"the pivot should be at the bottom: the lowest point is at z = {lo.z:.4f}")
        center = (lo + hi) / 2
        if abs(center.x) > pivot_tol or abs(center.y) > pivot_tol:
            problems.append(f"the pivot should be in the middle of the footprint: its centre is at x = {center.x:.3f}, y = {center.y:.3f}")
    if size is not None:
        for axis, want, have in zip("XYZ", size, dims):
            if want is not None and abs(have - want) > size_tol:
                problems.append(f"size {axis} is {have:.3f} m but must be {want:.3f} m (+/- {size_tol})")

    limit = BUDGETS[kind]
    if tris >= limit:
        if budget_reason:
            notes.append(f"{tris} triangles is over the {kind} budget of under {limit}; reason: {budget_reason}")
        else:
            problems.append(f"{tris} triangles is over the {kind} budget of under {limit} (CONTRIBUTING.md, Budgets); "
                            "simplify it or pass budget_reason= with a reason")
    elif budget_reason:
        notes.append("budget_reason is set but the asset is within its budget; remove it")

    zero = [f for f in bm.faces if f.calc_area() < EPS_AREA]
    if zero:
        problems.append(f"{len(zero)} zero-area faces")
    doubles = bmesh.ops.find_doubles(bm, verts=bm.verts, dist=EPS_DOUBLE)["targetmap"]
    if doubles:
        problems.append(f"{len(doubles)} doubled vertices (closer than {EPS_DOUBLE} m)")
    loose = [v for v in bm.verts if not v.link_faces]
    if loose:
        problems.append(f"{len(loose)} loose vertices")
    flipped = 0
    for edge in bm.edges:
        if len(edge.link_loops) == 2 and edge.link_loops[0].vert == edge.link_loops[1].vert:
            flipped += 1
    if flipped:
        problems.append(f"{flipped} edges where neighbouring faces wind the opposite way (a flipped face)")
    non_manifold = sum(1 for edge in bm.edges if len(edge.link_faces) > 2)
    if non_manifold:
        problems.append(f"{non_manifold} edges shared by more than two faces (parts that overlap or touch along an edge)")
    islands = _islands(bm)
    inside_out = sum(1 for island in islands if _is_closed(island) and signed_volume(island) <= 0)
    if inside_out:
        problems.append(f"{inside_out} closed pieces are inside out")
    report["islands"] = len(islands)
    bm.free()

    per_slot = {}
    for poly in mesh.polygons:
        per_slot[poly.material_index] = per_slot.get(poly.material_index, 0) + len(poly.vertices) - 2
    slots = []
    if not main.material_slots:
        problems.append("the mesh has no material slot")
    for index, slot in enumerate(main.material_slots):
        material = slot.material
        label = material.name if material else None
        slots.append((label, per_slot.get(index, 0)))
        if material is None:
            problems.append(f"slot {index} has no material")
        elif not re.fullmatch(r"MI_[A-Za-z0-9_]+", material.name):
            problems.append(f"slot {index}: the material {material.name!r} should be named MI_<Name>, the Unreal instance it becomes")
        if per_slot.get(index, 0) == 0:
            problems.append(f"slot {index} ({label}) has no faces: remove it, an unused slot is a wasted draw call")
    if any(i >= len(main.material_slots) for i in per_slot):
        problems.append("faces use a material slot that does not exist")
    report["slots"] = slots
    report["uv_layers"] = [layer.name for layer in mesh.uv_layers]
    if kind == "kit":
        if len(mesh.uv_layers) != 1:
            problems.append(f"a kit piece needs exactly one UV map, not {len(mesh.uv_layers)}")
    elif asset.textures:
        if len(mesh.uv_layers) != 1:
            problems.append(f"a textured mesh needs exactly one UV map, not {len(mesh.uv_layers)}")
        elif any(not -1e-4 <= c <= 1 + 1e-4 for loop in mesh.uv_layers[0].uv for c in loop.vector):
            problems.append("the UV map leaves the texture (0 to 1)")
    shaded_flat = sum(1 for p in mesh.polygons if not p.use_smooth)
    report["flat_polys"], report["smooth_polys"] = shaded_flat, len(mesh.polygons) - shaded_flat

    if collision and not asset.collision:
        problems.append(f"a {kind} needs UCX_{name}_00 collision (the player bumps into it); "
                        "Unreal would make its own convex hull otherwise")
    if not collision and asset.collision:
        problems.append("collision=False says the player walks through it, but it has UCX_ shapes")
    if held and collision:
        problems.append("a tool is held, so it has no collision: pass collision=False")
    _check_collision(asset, problems, report)
    if mesh.polygons:
        _check_sockets(asset, kind, problems, report)
    top = report["collision_top"]
    if collision and kind != "kit" and top is not None and top < MIN_COLLISION_TOP - 1e-6:
        problems.append(f"the highest collision shape ends at z = {top:.3f} m, but the farmer steps up {FARMER_STEP_HEIGHT:.2f} m "
                        "(Unreal's default MaxStepHeight, which the project keeps), so they would climb onto it instead "
                        f"of being stopped: make a shape reach at least {MIN_COLLISION_TOP:.2f} m, or, if the player "
                        "should walk over it, give it no collision (collision=False)")

    report["fingerprint"] = _fingerprint(main)
    report["notes"] = notes
    report["problems"] = problems
    _print_report(report, limit)
    if problems:
        raise ValidationError(f"{name} failed {len(problems)} check(s):\n  - " + "\n  - ".join(problems))
    return report


def _print_report(report, limit):
    print(f"[validate] {report['name']} ({report['kind']})")
    print(f"[validate]   triangles {report['tris']} (budget under {limit}), vertices {report['verts']}, "
          f"separate pieces {report['islands']}")
    lo, hi = report["bounds"]
    print(f"[validate]   size X x Y x Z {_fmt(report['size'])} m, bounds {_fmt(lo)} to {_fmt(hi)}, origin (0, 0, 0)")
    print("[validate]   material slots: " + ", ".join(f"{n} {t} tris" for n, t in report["slots"]))
    print(f"[validate]   shading: {report['flat_polys']} flat / {report['smooth_polys']} smooth polygons; "
          f"UV maps: {report['uv_layers'] or 'none'}")
    top = report["collision_top"]
    print(f"[validate]   collision: {report['collision'] or 'none'}" + ("" if top is None else f", highest top z = {top:.3f} m"))
    print(f"[validate]   sockets: {report.get('sockets') or 'none'}")
    print(f"[validate]   geometry fingerprint {report['fingerprint']} (Blender {bpy.app.version_string})")
    for note in report["notes"]:
        print(f"[validate]   NOTE {note}")
    for problem in report["problems"]:
        print(f"[validate]   PROBLEM {problem}")
    if not report["problems"]:
        print("[validate]   OK")


SKELETAL_BUDGETS = {
    "body": 14000,
    "hair": 12000,
    "outfit": 14000,
}

# Core SK_Mannequin deform hierarchy (Art/Blender/data/mannequin_rest_pose.json),
# without dynamic hair bones (CharacterCreationDesign.md §1.2, §3).
REQUIRED_BONES = {
    "root", "pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05",
    "neck_01", "neck_02", "head",
    "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
    "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
    "thigh_l", "calf_l", "foot_l", "ball_l",
    "thigh_r", "calf_r", "foot_r", "ball_r",
}

# Modular body-section hiding contract (CharacterCreationDesign.md §3):
# each base body exports 5 distinct skin sections so Unreal's ShowMaterialSection
# can hide covered sections cleanly without FBX merging slots, plus eyes.
REQUIRED_BODY_SKIN_SECTIONS = ("HeadNeck", "Torso", "Arms", "Hands", "LegsFeet")
REQUIRED_BODY_MATERIALS = {f"M_Sleeper_Skin_{section}" for section in REQUIRED_BODY_SKIN_SECTIONS} | {"M_Sleeper_Eyes"}


def validate_skeletal_asset(armature_obj, mesh_obj, part_kind, require_uv=True, require_body_sections=True):
    """Validates a modular Sleeper skeletal mesh against Project Vestige rules."""
    if part_kind not in SKELETAL_BUDGETS:
        raise ValueError(f"part_kind must be one of {sorted(SKELETAL_BUDGETS)}")
    problems = []
    name = mesh_obj.name
    scene = bpy.context.scene
    bpy.context.view_layer.update()

    if not re.fullmatch(r"SKM_Sleeper_[A-Za-z0-9]+(_[A-Za-z0-9]+)*", name):
        problems.append(f"{name}: must follow CodingGuidelines.md 14.2 / CharacterCreationDesign.md §3 (SKM_Sleeper_<Part>)")
    if armature_obj.name != "Armature":
        problems.append(f"armature must be named 'Armature' (got {armature_obj.name!r}) to avoid extra UE root bone")
    arm_tf = _identity_problem(armature_obj, armature_obj.name)
    if arm_tf:
        problems.append(arm_tf)
    if mesh_obj.parent not in (None, armature_obj):
        problems.append(f"{name} has unexpected parent ({mesh_obj.parent.name}); parent only to 'Armature' or leave unparented")
    mesh_delta = mesh_obj.matrix_world - Matrix.Identity(4)
    if max(abs(c) for row in mesh_delta for c in row) > EPS_TRANSFORM:
        problems.append(f"{name} has a location, rotation or scale; apply transforms so matrix_world is identity")
    if not any(m.type == "ARMATURE" and m.object == armature_obj for m in mesh_obj.modifiers):
        problems.append(f"{name}: missing ARMATURE modifier targeting {armature_obj.name!r}")
    if scene.unit_settings.system != "METRIC" or abs(scene.unit_settings.scale_length - 1.0) > 1e-9:
        problems.append("scene units must be METRIC with scale_length = 1.0")

    bone_names = {b.name for b in armature_obj.data.bones}
    missing_bones = REQUIRED_BONES - bone_names
    if missing_bones:
        problems.append(f"missing required skeleton bones: {sorted(missing_bones)}")

    mesh = mesh_obj.data
    tris = sum(len(p.vertices) - 2 for p in mesh.polygons)
    limit = SKELETAL_BUDGETS[part_kind]
    if tris > limit:
        problems.append(f"{name}: {tris} tris exceeds {part_kind} budget of {limit}")

    if require_uv and len(mesh.uv_layers) == 0:
        problems.append(f"{name}: missing UV map (required for cloth RGB mask / skin / eye / hair textures)")

    # Verify max 4 bone influences per vertex and non-zero skinning (counting only deform bones in Armature,
    # ignoring non-bone helper vertex groups such as MPFB 'body' / 'JointCubes').
    bone_vg_indices = {vg.index for vg in mesh_obj.vertex_groups if vg.name in bone_names}
    unweighted = 0
    over_limit = 0
    for v in mesh.vertices:
        active_groups = [g for g in v.groups if g.group in bone_vg_indices and g.weight > 1e-5]
        if len(active_groups) == 0:
            unweighted += 1
        elif len(active_groups) > 4:
            over_limit += 1
    if unweighted:
        problems.append(f"{name}: {unweighted} vertices have zero bone weights")
    if over_limit:
        problems.append(f"{name}: {over_limit} vertices exceed 4 bone influences")

    # Verify M_Sleeper_* material slot naming, usage, and 5-section body contract
    per_slot = {}
    for poly in mesh.polygons:
        per_slot[poly.material_index] = per_slot.get(poly.material_index, 0) + len(poly.vertices) - 2

    if not mesh_obj.material_slots:
        problems.append(f"{name}: has no material slots")
    slot_names = set()
    for idx, slot in enumerate(mesh_obj.material_slots):
        if slot.material is None or not re.fullmatch(r"M_Sleeper_[A-Za-z0-9_]+", slot.material.name):
            mat_name = slot.material.name if slot.material else None
            problems.append(f"{name} slot {idx}: expected M_Sleeper_<Name>, got {mat_name!r}")
        else:
            slot_names.add(slot.material.name)
        if per_slot.get(idx, 0) == 0:
            mat_name = slot.material.name if slot.material else None
            problems.append(f"{name} slot {idx} ({mat_name}): has no faces (unused material slot)")

    if part_kind == "body" and require_body_sections:
        missing_sections = REQUIRED_BODY_MATERIALS - slot_names
        if missing_sections:
            problems.append(f"{name}: missing required 5-section body materials: {sorted(missing_sections)}")

    if problems:
        raise ValidationError(f"{name} failed {len(problems)} skeletal check(s):\n  - " + "\n  - ".join(problems))
    print(f"[validate] {name} ({part_kind}): {tris}/{limit} tris, {len(mesh.vertices)} verts — OK")
