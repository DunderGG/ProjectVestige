# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""ART-006. Two interchangeable pieces of low, slumped dry-stone wall that run under the farm's fence.

    python Art/Blender/make_fieldstone_wall.py [-- --preview]

Run with Blender's Python after prepare_fieldstone.py. A piece is as long as a fence bay (PITCH), runs
along +X and has its pivot on the ground at the leading post's centre. Three courses of separate rough
stones (buried footing, two faces, through stones on top) hide a low core that stops any view through the
wall. The posts of make_farm_fence.py stand up through it at both ends.

Every piece may follow either piece, either way round, so each run of stones ends a little past the joint
and the two cores are set off sideways by different amounts, which keeps their faces from lying in the same
plane. check_joins() measures that for every pair before anything is exported.
"""

import itertools
import math
from pathlib import Path
import random
import sys
from types import SimpleNamespace

import bpy  # First: with Blender as a Python module, bmesh and mathutils exist only after it.
import bmesh
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
REPO = next(parent for parent in HERE.parents if (parent / "Vestige.uproject").is_file())
EXPORT = REPO / "Art" / "Export"
PREVIEWS = REPO / "Saved" / "AgentWork" / "fence-perimeter" / "previews"
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))

import make_farm_fence as fence  # noqa: E402
from vestige_art import geometry, materials, preview, validate  # noqa: E402
from vestige_art.cli import script_args  # noqa: E402
from vestige_art.export import export_fbx  # noqa: E402
from vestige_art.palette import PALETTE  # noqa: E402
from vestige_art.run import reset_scene  # noqa: E402

PITCH = fence.PITCH
SLOT = "MI_Farm_Fieldstone"
TEXTURE_TILE_M = 1.5
MAX_HALF_WIDTH = 0.238
DEEPEST, HIGHEST = -0.28, 0.46
# Over the "hundreds" of a small prop because about 50 separate stones with two good faces are seen from
# 1 m away. It is Nanite, about 100 instances on the farm.
TRIANGLE_LIMIT = 1500
SMOOTH_ANGLE = 40           # degrees: softens a stone's facets and keeps its edges
# Where the fallen rail's end lands, on a piece laid forwards and on one turned round. Both get a flat cap stone.
REST_X = (PITCH - fence.FALLEN_END + 0.03, fence.FALLEN_END - 0.03)
REST_TOP = 0.43
REST_TOLERANCE = 0.025      # the fallen rail's end reaches down to about 0.41
# The long stone under each post slopes across the wall by this much (rise per metre of y) at the leading
# and the far end. The two differ, so where the ends of neighbouring pieces overlap their tops cross
# instead of lying in one plane.
REST_TILT = (0.025, 0.055)
END_REACH = (0.09, 0.13)    # how far a piece's end stones pass the joint: the post hides the overlap
END_TAPER = 0.07            # how much an end stone narrows towards its tip, so overlapping faces cross

# name: (seed, core centre y at the leading and far end, core top at the leading and far end)
PIECES = {
    "SM_Farm_FieldstoneWall_A": (11, (0.012, 0.028), (0.275, 0.295)),
    "SM_Farm_FieldstoneWall_B": (29, (0.004, 0.020), (0.285, 0.305)),
}
BOUNDS = {
    "SM_Farm_FieldstoneWall_A": ((-0.129, -0.238, -0.270), (3.971, 0.238, 0.442)),
    "SM_Farm_FieldstoneWall_B": ((-0.135, -0.238, -0.265), (3.958, 0.238, 0.460)),
}


class StoneMesh:
    """Closed rough solids with box-projected UVs at one texel density."""

    def __init__(self, rng):
        self.rng = rng
        self.bm = bmesh.new()
        self.uv = self.bm.loops.layers.uv.new("UVMap")

    def loft(self, rings):
        """Joins rings of equal length into one closed solid with capped ends."""
        rings = [[self.bm.verts.new(point) for point in ring] for ring in rings]
        faces = []
        for first, last in zip(rings, rings[1:]):
            for edge in range(len(first)):
                following = (edge + 1) % len(first)
                faces.append(self.bm.faces.new((first[edge], first[following], last[following], last[edge])))
        faces.append(self.bm.faces.new(rings[0][::-1]))
        faces.append(self.bm.faces.new(rings[-1]))
        if geometry.signed_volume(faces) < 0:
            bmesh.ops.reverse_faces(self.bm, faces=faces)
        self.map_faces(faces)

    def map_faces(self, faces):
        shift_u, shift_v = self.rng.random(), self.rng.random()
        for face in faces:
            face.normal_update()
            normal = face.normal
            axis = max(range(3), key=lambda i: abs(normal[i]))
            sign = 1 if normal[axis] >= 0 else -1
            for loop in face.loops:
                x, y, z = loop.vert.co
                u, v = ((sign * y, z), (-sign * x, z), (x, sign * y))[axis]
                loop[self.uv].uv = (u / TEXTURE_TILE_M + shift_u, v / TEXTURE_TILE_M + shift_v)

    def stone(self, x0, x1, z0, z1, slices, points=6, rough=0.018, square=0.6, roll=0.09, tilt=0.0, tip=0):
        """A boulder from x0 to x1 and z0 to z1. `slices` are (y, size): its outline at that depth,
        shrunk towards the middle by `size`, so a smaller outer slice rounds the face off. A smaller
        `square` gives a blockier outline, `roll` leans the stone by up to that many radians, `tilt`
        slopes it across the wall and `tip` (-1 or 1) narrows it towards its end at x0 or x1."""
        rng = self.rng
        centre_x, centre_z = (x0 + x1) / 2, (z0 + z1) / 2
        half_x, half_z = (x1 - x0) / 2, (z1 - z0) / 2
        turn = rng.uniform(-0.25, 0.25)
        lean = rng.uniform(-roll, roll)
        outline = []
        for k in range(points):
            angle = 2 * math.pi * (k + 0.5) / points + turn + rng.uniform(-0.18, 0.18)
            cos, sin = math.cos(angle), math.sin(angle)
            # A squared-off ellipse: stones that stack, not balls.
            outline.append((math.copysign(abs(cos) ** square, cos), math.copysign(abs(sin) ** square, sin)))
        widest = max(abs(u) for u, _ in outline)
        tallest = max(abs(v) for _, v in outline)
        rings = []
        for y, size in slices:
            ring = []
            for u, v in outline:
                x = centre_x + u / widest * half_x * size + rng.uniform(-rough, rough)
                z = centre_z + v / tallest * half_z * size + rng.uniform(-rough, rough)
                depth = y + rng.uniform(-rough, rough)
                z += (x - centre_x) * lean + depth * tilt
                if tip:
                    depth *= 1 - END_TAPER * max(0.0, tip * u / widest)
                ring.append(Vector((x, max(-MAX_HALF_WIDTH, min(MAX_HALF_WIDTH, depth)),
                                    max(DEEPEST, min(HIGHEST, z)))))
            rings.append(ring)
        self.loft(rings)

    def core(self, centres, tops):
        """The hidden filling. Its faces are tilted, so two cores overlapping at a joint never share one."""
        rings = []
        for step in range(7):
            share = step / 6
            x = -0.04 + share * (PITCH + 0.08)
            centre = centres[0] + (centres[1] - centres[0]) * share
            top = tops[0] + (tops[1] - tops[0]) * share
            if 0 < step < 6:
                centre += self.rng.uniform(-0.012, 0.012)
                top += self.rng.uniform(-0.012, 0.008)
            bottom = -0.24 + 0.012 * share
            rings.append([Vector((x, centre - 0.090, bottom - 0.008)), Vector((x, centre + 0.090, bottom + 0.008)),
                          Vector((x, centre + 0.082, top + 0.012)), Vector((x, centre - 0.082, top - 0.012))])
        self.loft(rings)


def split_length(rng, start, end, count, spread=0.35):
    """`count` neighbouring spans from start to end, of uneven length and overlapping a little."""
    weights = [rng.uniform(1 - spread, 1 + spread) for _ in range(count)]
    edges = [start]
    for weight in weights:
        edges.append(edges[-1] + (end - start) * weight / sum(weights))
    return [(a - (0.012 if a > start else 0), b + (0.012 if b < end else 0)) for a, b in zip(edges, edges[1:])]


def build_wall(name):
    seed, centres, tops = PIECES[name]
    rng = random.Random(seed)
    wall = StoneMesh(rng)
    wall.core(centres, tops)

    def ends():
        return -rng.uniform(*END_REACH), PITCH + rng.uniform(*END_REACH)

    def tip(index, count):
        return -1 if index == 0 else 1 if index == count - 1 else 0

    for side in (-1, 1):
        for index, (x0, x1) in enumerate(split_length(rng, *ends(), 8)):       # footing, mostly buried
            outer = rng.uniform(0.205, 0.232)
            wall.stone(x0, x1, DEEPEST + 0.015, rng.uniform(0.11, 0.22),
                       ((side * 0.015, 0.92), (side * outer, 0.86)), roll=0.05, tip=tip(index, 8))
        for index, (x0, x1) in enumerate(split_length(rng, *ends(), 11)):      # face course
            outer = rng.uniform(0.175, 0.220)
            wall.stone(x0, x1, rng.uniform(0.10, 0.15), rng.uniform(0.29, 0.345),
                       ((side * 0.02, 0.86), (side * (outer - 0.045), 1.04), (side * outer, 0.70)), tip=tip(index, 11))

    def cap(x0, x1, top):
        width = rng.uniform(0.170, 0.205)
        lean = rng.uniform(-0.025, 0.025)
        wall.stone(x0, x1, rng.uniform(0.245, 0.275), top,
                   ((lean - width, 0.74), (lean, 1.02), (lean + width, 0.74)), rough=0.022)

    first, last = ends()
    rest_half = 0.20
    spans = ((first, REST_X[0] + rest_half), (REST_X[1] - rest_half, last))
    for (x0, x1), tilt, end in zip(spans, REST_TILT, (-1, 1)):
        wall.stone(x0, x1, 0.265, REST_TOP + 0.006, ((-0.215, 0.90), (0.0, 1.0), (0.215, 0.90)),
                   rough=0.005, square=0.35, roll=0.0, tilt=tilt, tip=end)
    for index, (x0, x1) in enumerate(split_length(rng, spans[0][1] - 0.015, spans[1][0] + 0.015, 9)):
        # High and low by turns, loosely, so the top line slumps and rises.
        cap(x0, x1, rng.uniform(0.40, 0.45) if index % 3 == 1 else rng.uniform(0.33, 0.41))

    return geometry.finish_object(name, wall.bm, SimpleNamespace(materials=[stone_material()]),
                                  shade="angle", angle=SMOOTH_ANGLE)


def stone_material():
    existing = bpy.data.materials.get(SLOT)
    if existing:
        return existing
    material = materials.make_material(SLOT, PALETTE["Stone"][0], PALETTE["Stone"][1])
    nodes, link = material.node_tree.nodes, material.node_tree.links.new
    shader = nodes.get("Principled BSDF")

    def texture(kind):
        node = nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(str(EXPORT / "Fieldstone" / f"T_Farm_Fieldstone_{kind}.png"),
                                          check_existing=True)
        if kind != "BaseColor":
            node.image.colorspace_settings.name = "Non-Color"
        return node.outputs["Color"]

    link(texture("BaseColor"), shader.inputs["Base Color"])
    arm = nodes.new("ShaderNodeSeparateColor")
    link(texture("ARM"), arm.inputs[0])
    link(arm.outputs[1], shader.inputs["Roughness"])
    directx = nodes.new("ShaderNodeSeparateColor")
    link(texture("Normal"), directx.inputs[0])
    flip_green = nodes.new("ShaderNodeMath")
    flip_green.operation = "SUBTRACT"
    flip_green.inputs[0].default_value = 1.0
    link(directx.outputs[1], flip_green.inputs[1])
    blender_rgb = nodes.new("ShaderNodeCombineColor")
    for channel, socket in enumerate((directx.outputs[0], flip_green.outputs[0], directx.outputs[2])):
        link(socket, blender_rgb.inputs[channel])
    normal = nodes.new("ShaderNodeNormalMap")
    link(blender_rgb.outputs[0], normal.inputs["Color"])
    link(normal.outputs[0], shader.inputs["Normal"])
    return material


# --- Checks ------------------------------------------------------------------------------------------

def triangles_of(obj):
    """Each triangle as (three points, the number of the separate solid it belongs to)."""
    mesh = obj.data
    parent = list(range(len(mesh.vertices)))

    def root(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for edge in mesh.edges:
        parent[root(edge.vertices[0])] = root(edge.vertices[1])
    return [([mesh.vertices[i].co.copy() for i in p.vertices], root(p.vertices[0])) for p in mesh.polygons]


def laid(triangles, offset, turned, tag):
    """A piece's triangles as placed in the run: at `offset`, turned 180 degrees about its own middle or not."""
    def place(p):
        return Vector((offset + (PITCH - p.x if turned else p.x), -p.y if turned else p.y, p.z))
    return [([place(p) for p in points], (tag, solid)) for points, solid in triangles]


def overlap_2d(a, b):
    """Whether two triangles in a plane share more than an edge (separating axis test)."""
    for triangle in (a, b):
        for i in range(3):
            edge = triangle[(i + 1) % 3] - triangle[i]
            axis = Vector((-edge.y, edge.x))
            if axis.length < 1e-9:
                continue
            axis.normalize()
            pa, pb = [p.dot(axis) for p in a], [p.dot(axis) for p in b]
            if max(pa) <= min(pb) + 0.001 or max(pb) <= min(pa) + 0.001:
                return False
    return True


def coplanar_overlaps(triangles):
    """Pairs of triangles from different solids lying within 1 mm and 1 degree of the same plane, which
    would flicker in the game. Only pairs that can be seen matter: ones wholly underground are left out."""
    items = []
    for points, solid in triangles:
        if max(p.z for p in points) <= 0.0:
            continue
        normal = (points[1] - points[0]).cross(points[2] - points[0]).normalized()
        lo = Vector(map(min, zip(*points)))
        hi = Vector(map(max, zip(*points)))
        items.append((lo, hi, normal, points, solid))
    items.sort(key=lambda item: item[0].x)
    found = 0
    for i, (lo, hi, normal, points, solid) in enumerate(items):
        for other_lo, other_hi, other_normal, other, other_solid in items[i + 1:]:
            if other_lo.x > hi.x:
                break
            if (other_solid == solid or abs(normal.dot(other_normal)) < 0.99985
                    or any(other_lo[k] > hi[k] or other_hi[k] < lo[k] for k in (1, 2))
                    or any(abs((p - points[0]).dot(normal)) > 0.001 for p in other)):
                continue
            u = normal.orthogonal().normalized()
            v = normal.cross(u)
            flat = [[Vector((p.dot(u), p.dot(v))) for p in t] for t in (points, other)]
            found += overlap_2d(*flat)
    return found


def see_through(triangles, x_from, x_to):
    """Level rays across the wall, square and at 35 degrees either way, below the lowest cap stones."""
    vertices = [p for points, _ in triangles for p in points]
    tree = BVHTree.FromPolygons(vertices, [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(triangles))])
    holes = []
    for angle in (-35, 0, 35):
        direction = Vector((math.sin(math.radians(angle)), math.cos(math.radians(angle)), 0))
        for i in range(int((x_to - x_from) / 0.008) + 1):
            x = x_from + i * 0.008
            for j in range(27):
                z = 0.005 + j * 0.01
                if tree.ray_cast(Vector((x, 0, z)) - direction, direction)[0] is None:
                    holes.append((angle, round(x, 3), round(z, 3)))
    return tree, holes


def check_joins(pieces):
    """Every piece followed by every piece, each either way round: A-A, A-B, B-A, B-B and all their turns."""
    problems = []
    ways = [(name, turned) for name in pieces for turned in (False, True)]
    for left, right in itertools.product(ways, repeat=2):
        triangles = laid(pieces[left[0]], 0.0, left[1], 0) + laid(pieces[right[0]], PITCH, right[1], 1)
        _, holes = see_through(triangles, 0.35, 2 * PITCH - 0.35)
        near_joint = [t for t in triangles if any(abs(p.x - PITCH) < 0.3 for p in t[0])]
        flicker = coplanar_overlaps(near_joint)
        label = "-".join(f"{name[-1]}{'*' if turned else ''}" for name, turned in (left, right))
        print(f"[join] {label}: see-through rays {len(holes)}, coplanar overlapping pairs {flicker}")
        if holes or flicker:
            problems.append(f"{label}: {len(holes)} holes {holes[:5]}, {flicker} coplanar pairs")
    for name, turned in ways:
        triangles = laid(pieces[name], 0.0, turned, 0)
        tree, _ = see_through(triangles, 1.0, 1.0)
        flicker = coplanar_overlaps(triangles)
        heights = []
        for side in (-0.15, 0.15):
            hit = tree.ray_cast(Vector((fence.FALLEN_END - 0.03, side, 2)), Vector((0, 0, -1)))[0]
            heights.append(hit.z if hit else 0.0)
        profile = [tree.ray_cast(Vector((0.2 + i * 0.05, 0, 2)), Vector((0, 0, -1)))[0].z for i in range(69)]
        label = f"{name[-1]}{'*' if turned else ''}"
        print(f"[piece] {label}: coplanar pairs inside the piece {flicker}, top along the middle "
              f"{min(profile):.3f} to {max(profile):.3f} m, under the fallen rail "
              f"{heights[0]:.3f} / {heights[1]:.3f} m")
        if flicker or any(abs(h - REST_TOP) > REST_TOLERANCE for h in heights):
            problems.append(f"{label}: coplanar pairs {flicker}, rest heights {heights}")
    if problems:
        raise validate.ValidationError("join checks failed:\n  - " + "\n  - ".join(problems))


def check(asset):
    points = [v.co for v in asset.main.data.vertices]
    lo, hi = Vector(map(min, zip(*points))), Vector(map(max, zip(*points)))
    report = validate.validate_asset(asset, "kit", collision=False, bounds=BOUNDS[asset.main.name],
                                     bounds_tol=0.003)
    reach = END_REACH[1] + 0.02
    limits = (report["tris"] <= TRIANGLE_LIMIT, max(-lo.y, hi.y) <= 0.24, lo.z <= -0.25,
              0.40 <= hi.z <= 0.46 + 1e-6, -reach <= lo.x < 0 and PITCH < hi.x <= PITCH + reach)
    if not all(limits):
        raise validate.ValidationError(f"{asset.main.name}: outside its limits {limits}, {tuple(lo)} {tuple(hi)}")


# --- Previews ----------------------------------------------------------------------------------------

def rail_shift(yaw, pitch):
    """Moves a tilted rails mesh so that it turns about rail height, not about its pivot on the ground.
    Turned about the ground on a 12 degree slope, a rail 0.88 m up slides 0.18 m along the run and
    stops short of one post."""
    height = Vector((0, 0, fence.RAIL_HEIGHT))
    return height - Matrix.Rotation(yaw, 3, "Z") @ Matrix.Rotation(-pitch, 3, "Y") @ height


class Kit:
    """The fence's meshes, built once, for laying out preview scenes the way the game's script does."""

    def __init__(self):
        reset_scene()
        assets = {"post": fence.build_bay(terminal=True)}
        for name in fence.RAILS:
            assets[name.removeprefix("SM_Farm_Fence")] = fence.build_rails(name)
        for name in PIECES:
            assets[name[-1]] = build_wall(name)
        self.meshes = {key: asset.main.data for key, asset in assets.items()}
        for asset in assets.values():
            bpy.data.objects.remove(asset.main)
        self.placed = []

    def put(self, key, location, yaw=0.0, pitch=0.0, stretch=1.0):
        obj = bpy.data.objects.new(key, self.meshes[key])
        obj.location, obj.rotation_euler = location, (0, -pitch, yaw)
        obj.scale.x = stretch
        bpy.context.scene.collection.objects.link(obj)
        self.placed.append(obj)

    def bay(self, start, end, rails, wall, turned):
        """Rails and a wall piece from the post at `start` to the post at `end`, following the slope."""
        start, end = Vector(start), Vector(end)
        delta = end - start
        flat = math.hypot(delta.x, delta.y)
        yaw, pitch, stretch = math.atan2(delta.y, delta.x), math.atan2(delta.z, flat), delta.length / PITCH
        self.put(rails, start + rail_shift(yaw, pitch), yaw, pitch, stretch)
        if turned:
            self.put(wall, end, yaw + math.pi, -pitch, stretch)
        else:
            self.put(wall, start, yaw, pitch, stretch)

    def run(self, posts, rails, walls):
        for index, post in enumerate(posts):
            self.put("post", post, yaw=math.pi if index % 2 else 0.0)
        for start, end, rail, wall in zip(posts, posts[1:], rails, walls):
            self.bay(start, end, rail, wall[0], wall.endswith("*"))

    def clear(self):
        for obj in list(bpy.context.scene.collection.objects):
            bpy.data.objects.remove(obj)
        self.placed = []


def scene_for(slope=0.0):
    """The shared preview lights and ground; `slope` tilts the ground up along +X."""
    scene, camera = preview._setup_scene()
    scene.render.resolution_x, scene.render.resolution_y = 1920, 1080
    scene.cycles.samples = 24
    ground = preview._make_ground(0.0)
    ground.rotation_euler.y = -slope
    return scene, camera


def shoot(scene, camera, name, target, offset, lens=50):
    camera.data.lens = lens
    preview._aim(camera, Vector(target) + Vector(offset), Vector(target))
    preview._render(scene, str(PREVIEWS / f"{name}.png"))


def game_shot(scene, camera, name, target, heading):
    """The player's camera: 4 m from the target, 30 degrees down, 90 degrees wide, `heading` towards it."""
    camera.data.sensor_fit = "HORIZONTAL"
    camera.data.angle = preview.GAME_CAMERA_FOV
    pitch = preview.GAME_CAMERA_PITCH
    offset = Vector((-math.cos(heading) * math.cos(pitch), -math.sin(heading) * math.cos(pitch),
                     math.sin(pitch))) * preview.GAME_CAMERA_DISTANCE
    preview._aim(camera, Vector(target) + offset, Vector(target))
    preview._render(scene, str(PREVIEWS / f"{name}.png"))


def add_tile(at):
    preview._make_tile().location = at


def render_scenes():
    PREVIEWS.mkdir(parents=True, exist_ok=True)
    kit = Kit()
    flat = [(i * PITCH, 0, 0) for i in range(4)]

    scene, camera = scene_for()
    kit.run(flat, ["Rails"] * 3, ["A", "B", "A*"])
    add_tile((PITCH * 1.5, -0.9, 0))
    shoot(scene, camera, "Scene_ThreeBays", (PITCH * 1.5, 0, 0.45), (-2.5, -15.5, 4.5))
    game_shot(scene, camera, "Scene_Game", (PITCH * 1.5, 0, 0.5), math.radians(90))
    game_shot(scene, camera, "Scene_GameAlong", (PITCH * 1.2, -0.3, 0.45), math.radians(35))
    shoot(scene, camera, "Scene_PostClose", (PITCH, 0, 0.42), (1.1, -1.5, 0.8))
    shoot(scene, camera, "Scene_PostBack", (PITCH * 2, 0, 0.35), (-1.0, 1.5, 0.9))
    kit.clear()

    slope = math.radians(12)
    scene, camera = scene_for(slope)
    kit.run([(i * 4.0, 0, i * 4.0 * math.tan(slope)) for i in range(4)], ["Rails"] * 3, ["B", "A", "B*"])
    shoot(scene, camera, "Scene_Slope", (6.0, 0, 6.0 * math.tan(slope) + 0.3), (0, -15.0, 3.0))
    game_shot(scene, camera, "Scene_SlopeGame", (4.0, 0, 4.0 * math.tan(slope) + 0.45), math.radians(75))
    kit.clear()

    scene, camera = scene_for()
    kit.run([(2 * PITCH, 0, 0), (PITCH, 0, 0), (0, 0, 0)], ["Rails"] * 2, ["A", "B"])
    kit.run([(0, 0, 0), (0, PITCH, 0), (0, 2 * PITCH, 0)], ["Rails"] * 2, ["B*", "A"])
    add_tile((1.4, 1.4, 0))
    shoot(scene, camera, "Scene_Corner", (0.3, 0.3, 0.35), (4.2, 3.4, 3.2))
    shoot(scene, camera, "Scene_CornerOutside", (0, 0, 0.3), (-1.7, -1.9, 1.4))
    kit.clear()

    five = [(i * PITCH, 0, 0) for i in range(6)]
    scene, camera = scene_for()
    kit.run(five, ["Rails", "Rails_Split", "Rails", "Rails_Fallen", "Rails"], ["A", "B", "B*", "A*", "B"])
    add_tile((PITCH * 2.5, -0.9, 0))
    shoot(scene, camera, "Scene_Broken", (PITCH * 2.5, 0, 0.4), (-3.0, -16.0, 5.0), lens=42)
    game_shot(scene, camera, "Scene_SplitGame", (PITCH * 1.6, 0, 0.55), math.radians(90))
    game_shot(scene, camera, "Scene_FallenGame", (PITCH * 3.5, 0, 0.5), math.radians(-90))
    game_shot(scene, camera, "Scene_FallenGameBehind", (PITCH * 3.5, 0, 0.5), math.radians(90))
    shoot(scene, camera, "Scene_FallenRest", (PITCH * 3.85, 0.1, 0.45), (-0.9, 1.6, 1.0))
    shoot(scene, camera, "Scene_FallenStart", (PITCH * 3.1, 0, 0.7), (1.2, 1.9, 0.9))
    kit.clear()

    # The wall alone, every kind of joint in one row: A A B B A A* B* B A, seen from above and from the side.
    order = ["A", "A", "B", "B", "A", "A*", "B*", "B", "A"]
    scene, camera = scene_for()
    for index, way in enumerate(order):
        if way.endswith("*"):
            kit.put(way[0], ((index + 1) * PITCH, 0, 0), yaw=math.pi)
        else:
            kit.put(way, (index * PITCH, 0, 0))
    scene.render.resolution_x, scene.render.resolution_y = 960, 540
    for joint in range(1, len(order)):
        label = f"{order[joint - 1]}{order[joint]}".replace("*", "t")
        shoot(scene, camera, f"Join_{joint}_{label}_Top", (joint * PITCH, 0, 0.2), (0.0, -0.45, 1.5))
        shoot(scene, camera, f"Join_{joint}_{label}_Side", (joint * PITCH, 0, 0.2), (0.45, -1.35, 0.35))
    kit.clear()


def main():
    arguments = set(script_args())
    if arguments - {"--preview"}:
        raise ValueError(f"Unknown arguments: {arguments - {'--preview'}}")
    pieces = {}
    for name in PIECES:
        reset_scene()
        asset = build_wall(name)
        check(asset)
        pieces[name] = triangles_of(asset.main)
    check_joins(pieces)
    for name in PIECES:      # written only when every check has passed
        reset_scene()
        asset = build_wall(name)
        export_fbx(asset, str(EXPORT))
        if "--preview" in arguments:
            preview.render_previews(asset, str(PREVIEWS))
    if "--preview" in arguments:
        render_scenes()


if __name__ == "__main__":
    main()
