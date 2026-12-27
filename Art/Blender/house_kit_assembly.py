# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Puts the kit of make_house_kit.py together as the farmhouse, checks the joints and renders it. Not an
asset script: run it through make_house_kit.py with --assemble or --render-dir DIR. It writes nothing
into the repository.

Coordinates here are Blender's with the house's centre at the origin: +X east (the door's side), +Y
north. In Unreal Y and yaw are the other way round; the printed table gives both.

The checks, each of which raises if it fails:
- the panels of each wall abut from corner to corner, and the roof pieces along the ridge (1 mm);
- the house is 10 x 10 m: the collision's footprint;
- no two faces pointing the same way overlap in one plane anywhere that could be seen (z-fighting);
- from points inside, every ray hits the house or leaves through the doorway or the window.
"""

import math
import os
from collections import defaultdict

import bpy
import bmesh
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

from vestige_art import materials
from vestige_art.run import reset_scene

import house_kit_plan as plan
import make_house_kit as kit

HALF = kit.SPAN / 2
TOLERANCE = 0.001
TEXTURE_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Export", "House")
LAMP_COLOUR = (1.0, 0.69, 0.43)     # 3000 K
SKY_COLOUR = (0.55, 0.66, 0.8, 1.0)
GROUND_COLOUR = "B3AA94"        # the game's Dust ground (EditorScripts/SetUpGroundMaterial.py)
EAST, NORTH, WEST, SOUTH = 0, 90, 180, -90      # a piece's yaw when its front faces that way


def house_layout():
    """house_kit_plan.LAYOUT (Unreal cm and yaw) in this file's terms: metres, with Y and yaw negated."""
    return [(name, x / 100, -y / 100, z / 100, WEST if yaw == 180 else -yaw) for name, x, y, z, yaw in plan.LAYOUT]


class Placed:
    """One piece in the house: its object and its collision shapes, moved into place."""

    def __init__(self, asset, name, x, y, z, yaw):
        self.name = name
        self.place = (x, y, z, yaw)
        self.matrix = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(yaw), 4, "Z")
        self.object = asset.main.copy()
        self.object.matrix_world = self.matrix
        bpy.context.scene.collection.objects.link(self.object)
        self.points = [self.matrix @ v.co for v in asset.main.data.vertices]
        self.collision = [self.matrix @ v.co for shape in asset.collision for v in shape.data.vertices]

    def extent(self, axis):
        return min(p[axis] for p in self.points), max(p[axis] for p in self.points)


def build_house(builds):
    reset_scene()
    assets = {name: build() for name, build in builds.items()}
    for asset in assets.values():
        asset.collection.hide_render = True
    return assets, [Placed(assets[name], name, *place) for name, *place in house_layout()]


def print_counts(assets, house):
    total = 0
    print("[house] triangles per piece, and how many of each the house uses:")
    for name, asset in assets.items():
        tris = len(asset.main.data.polygons)
        used = sum(1 for p in house if p.name == name)
        total += tris * used
        print(f"[house]   {name:14s} {tris:5d} x {used}")
    print(f"[house] assembled house: {total} triangles in {len(house)} instances")
    print("[house] placements relative to the house's centre, in Unreal axes (cm, +X east, +Y south):")
    for piece in house:
        x, y, z, yaw = piece.place
        print(f"[house]   {piece.name:14s} x {x * 100:6.0f}  y {-y * 100 + 0:6.0f}  z {z * 100:4.0f}  yaw {-yaw:4d}"
              f"   (sheet X {plan.HOUSE_CENTRE_ON_SHEET_M[0] + x:6.2f}, Y {plan.HOUSE_CENTRE_ON_SHEET_M[1] - y:6.2f})")


# --- Checks --------------------------------------------------------------------------------------------

def check_run(label, intervals, lo, hi):
    """The intervals must fill lo to hi without gap or overlap."""
    edge = lo
    for start, end in sorted(intervals):
        if abs(start - edge) > TOLERANCE:
            raise AssertionError(f"{label}: a gap or overlap of {start - edge:.4f} m at {edge:.3f}")
        edge = end
    if abs(edge - hi) > TOLERANCE:
        raise AssertionError(f"{label}: ends at {edge:.3f}, not {hi:.3f}")
    print(f"[check] {label}: {len(intervals)} pieces abut from {lo} to {hi}")


def check_joints(house):
    for yaw, label in ((EAST, "east"), (SOUTH, "south"), (WEST, "west"), (NORTH, "north")):
        turn = Matrix.Rotation(math.radians(yaw), 3, "Z")
        along = turn @ Vector((0.0, 1.0, 0.0))
        panels = [p for p in house if p.name.startswith("Wall") and p.place[3] == yaw]
        spans = [(min(v.dot(along) for v in p.points), max(v.dot(along) for v in p.points)) for p in panels]
        check_run(f"{label} wall", spans, -HALF + 1.0, HALF - 1.0)
    for yaw, label in ((SOUTH, "south"), (NORTH, "north")):
        roofs = [p.extent(0) for p in house if p.name.startswith("Roof") and p.place[3] == yaw]
        check_run(f"{label} roof", roofs, -HALF - kit.GABLE_OUT, HALF + kit.GABLE_OUT)
    walls = [v for p in house if p.name.startswith(("Wall", "Corner", "Floor")) for v in p.collision]
    for axis, name in ((0, "X"), (1, "Y")):
        lo, hi = min(v[axis] for v in walls), max(v[axis] for v in walls)
        if abs(lo + HALF) > TOLERANCE or abs(hi - HALF) > TOLERANCE:
            raise AssertionError(f"the house is {lo:.3f} to {hi:.3f} in {name}, not {-HALF} to {HALF}")
    print(f"[check] footprint {kit.SPAN} x {kit.SPAN} m")


def world_islands(house):
    """Every piece's connected parts as (points, triangles, closed)."""
    islands = []
    cache = {}
    for piece in house:
        if piece.name not in cache:
            bm = bmesh.new()
            bm.from_mesh(piece.object.data)
            bm.verts.ensure_lookup_table()
            parts, seen = [], set()
            for start in bm.faces:
                if start in seen:
                    continue
                seen.add(start)
                faces, stack = [], [start]
                while stack:
                    face = stack.pop()
                    faces.append(face)
                    for edge in face.edges:
                        for other in edge.link_faces:
                            if other not in seen:
                                seen.add(other)
                                stack.append(other)
                verts = list({v for f in faces for v in f.verts})
                index = {v: i for i, v in enumerate(verts)}
                parts.append(([v.co.copy() for v in verts], [[index[v] for v in f.verts] for f in faces],
                              all(len(e.link_faces) == 2 for f in faces for e in f.edges)))
            bm.free()
            cache[piece.name] = parts
        for points, triangles, closed in cache[piece.name]:
            islands.append(([piece.matrix @ p for p in points], triangles, closed, piece.name))
    return islands


def clip(subject, window):
    """The overlap of two counter-clockwise 2D triangles (Sutherland-Hodgman)."""
    output = subject
    for k in range(3):
        a, b = window[k], window[(k + 1) % 3]

        def side(p):
            return (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])

        input_points, output = output, []
        for i, p in enumerate(input_points):
            q = input_points[(i + 1) % len(input_points)]
            sp, sq = side(p), side(q)
            if sp >= 0:
                output.append(p)
            if sp * sq < 0:
                t = sp / (sp - sq)
                output.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
        if not output:
            break
    return output


def area_and_middle(polygon):
    area = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(polygon, polygon[1:] + polygon[:1])) / 2
    middle = (sum(p[0] for p in polygon) / len(polygon), sum(p[1] for p in polygon) / len(polygon))
    return area, middle


class Solids:
    """Answers whether a point is inside one of the closed parts."""

    def __init__(self, islands):
        self.parts = []
        for points, triangles, closed, _ in islands:
            if closed:
                lo = Vector([min(p[i] for p in points) for i in range(3)])
                hi = Vector([max(p[i] for p in points) for i in range(3)])
                self.parts.append((lo, hi, BVHTree.FromPolygons(points, triangles)))

    def contains(self, point):
        direction = Vector((0.5377, 0.6121, 0.5796)).normalized()
        for lo, hi, tree in self.parts:
            if all(lo[i] < point[i] < hi[i] for i in range(3)):
                hits, start = 0, point
                while True:
                    location, *_ = tree.ray_cast(start, direction)
                    if location is None:
                        break
                    hits += 1
                    start = location + direction * 1e-5
                if hits % 2:
                    return True
        return False


def check_coplanar(islands):
    solids = Solids(islands)
    planes = defaultdict(list)
    for points, triangles, _, name in islands:
        for triangle in triangles:
            a, b, c = (points[i] for i in triangle)
            normal = (b - a).cross(c - a)
            if normal.length < 1e-9:
                continue
            normal.normalize()
            key = tuple(round(n, 3) for n in normal) + (round(normal.dot(a) / 0.0004),)
            planes[key].append(((a, b, c), normal, name))
    seen_problems = []
    for faces in planes.values():
        if len(faces) < 2:
            continue
        normal = faces[0][1]
        drop = max(range(3), key=lambda i: abs(normal[i]))
        u, v = (drop + 1) % 3, (drop + 2) % 3
        if normal[drop] < 0:
            u, v = v, u
        flat = [[(p[u], p[v]) for p in tri] for tri, _, _ in faces]
        boxes = [(min(p[0] for p in f), max(p[0] for p in f), min(p[1] for p in f), max(p[1] for p in f))
                 for f in flat]
        order = sorted(range(len(faces)), key=lambda i: boxes[i][0])
        for position, i in enumerate(order):
            for j in order[position + 1:]:
                if boxes[j][0] >= boxes[i][1] - 1e-5:
                    break
                if boxes[j][2] >= boxes[i][3] - 1e-5 or boxes[i][2] >= boxes[j][3] - 1e-5:
                    continue
                overlap = clip(flat[i], flat[j])
                if len(overlap) < 3:
                    continue
                area, middle = area_and_middle(overlap)
                if area < 2e-5:
                    continue
                point = Vector((0.0, 0.0, 0.0))
                point[u], point[v] = middle
                point[drop] = (normal.dot(faces[i][0][0]) - normal[u] * middle[0]
                               - normal[v] * middle[1]) / normal[drop]
                outside = point + normal * 0.0015
                if outside.z < 0.0 or solids.contains(outside):
                    continue
                seen_problems.append((faces[i][2], faces[j][2], tuple(round(c, 3) for c in point),
                                      tuple(round(c, 2) for c in normal), round(area, 5)))
    if seen_problems:
        for problem in seen_problems[:30]:
            print("[check]   z-fight:", problem)
        raise AssertionError(f"{len(seen_problems)} overlapping coplanar faces that can be seen")
    print("[check] no visible coplanar overlapping faces")


def through_opening(origin, direction):
    """Whether a ray from inside leaves through the doorway (east) or the window (south)."""
    openings = ((0, HALF, 1, kit.DOOR_W / 2, 0.0, kit.DOOR_H),
                (1, -HALF, 0, kit.WINDOW_W / 2, kit.WINDOW_SILL, kit.WINDOW_SILL + kit.WINDOW_H))
    for axis, at, across, half, bottom, top in openings:
        if direction[axis] * at <= 0:
            continue
        point = origin + direction * ((at - origin[axis]) / direction[axis])
        if abs(point[across]) <= half and bottom <= point.z <= top:
            return True
    return False


def check_light_tight(islands, count=30000):
    points, triangles = [], []
    for island_points, island_triangles, _, _ in islands:
        start = len(points)
        points += island_points
        triangles += [[start + i for i in t] for t in island_triangles]
    tree = BVHTree.FromPolygons(points, triangles)
    golden = math.pi * (3 - math.sqrt(5))
    leaks, backs = [], []
    for origin in map(Vector, ((0, 0, 1.5), (3.5, 3.5, 3.0), (-3.5, -3.5, 3.0), (-3.5, 3.5, 0.5), (0, 0, 5.3),
                               (4.6, -4.6, 3.4), (-4.6, 4.6, 3.4))):
        for k in range(count):
            z = 1 - 2 * (k + 0.5) / count
            ring = math.sqrt(1 - z * z)
            direction = Vector((ring * math.cos(golden * k), ring * math.sin(golden * k), z))
            location, normal, _, _ = tree.ray_cast(origin, direction)
            if location is None:
                if not through_opening(origin, direction):
                    leaks.append((tuple(origin), tuple(round(c, 3) for c in direction)))
            elif normal.dot(direction) > 0.01:
                backs.append(tuple(round(c, 3) for c in location))
    if leaks or backs:
        print("[check]   leaks:", leaks[:10], "\n[check]   back faces seen:", backs[:10])
        raise AssertionError(f"{len(leaks)} rays escape the house and {len(backs)} hit the inside of a part")
    print("[check] light tight: rays from inside only leave through the doorway and the window")


# --- Renders -------------------------------------------------------------------------------------------

VIEWS = {
    # name: (camera, target, horizontal field of view in degrees)
    "player_start": ((9.5, -11.0, 2.7), (9.5, -5.0, 1.8), 90),
    "from_field": ((14.0, -1.5, 2.6), (5.0, 0.0, 2.6), 90),
    "south_west": ((-12.0, -12.0, 5.5), (0.0, -0.5, 2.2), 75),
    "behind_above": ((-10.0, 10.0, 11.0), (0.0, 0.0, 2.0), 75),
    "inside_from_door": ((4.6, 0.3, 1.9), (-3.0, -1.2, 2.0), 95),
    "inside_back": ((-4.5, 0.8, 2.0), (3.0, -1.0, 2.0), 95),
    "start": ((9.5, -11.0, 2.7), (7.0, -3.0, 1.9), 80),
    "field": ((13.0, -2.5, 2.4), (5.0, -0.5, 2.4), 80),
    "north_west": ((-9.5, 8.0, 2.4), (-3.0, 4.0, 2.2), 80),
    "corner": ((7.2, -7.4, 1.7), (4.6, -4.8, 1.6), 65),
    "ridge": ((8.4, -1.2, 6.6), (5.2, 0.0, 5.9), 50),
    "close_roof": ((1.2, -7.6, 5.6), (1.2, -4.2, 4.0), 55),
    "close_joint": ((4.4, -6.7, 1.5), (3.0, -5.0, 1.25), 70),
    "close_eave": ((8.3, -7.6, 2.0), (4.8, -4.8, 3.5), 60),
    "close_door": ((8.2, -1.3, 1.7), (5.0, 0.0, 1.4), 70),
    "close_wall": ((6.5, -1.8, 1.5), (5.0, -2.1, 1.3), 75),   # 1.5 m from a panel
    "inside_close": ((3.4, -3.3, 1.7), (4.75, -4.1, 0.7), 80),     # the inside wall and the floor
}


def texture_image(textures, kind):
    path = os.path.join(TEXTURE_DIR, f"T_House_{textures}_{kind}.jpg")
    if not os.path.isfile(path):
        raise RuntimeError(f"missing {path}: run prepare_house_textures.py first")
    image = bpy.data.images.load(path, check_existing=True)
    if kind != "BaseColor":
        image.colorspace_settings.name = "Non-Color"
    return image


def game_material(key):
    """The preview of the game's material instance: BaseColor x Tint, green roughness and blue metallic
    from ARM, and the DirectX normal map with its green turned for Blender. A painted surface takes its
    Tint from the paint's and the wood's by ARM's blue, and isn't metal. ARM's red (ambient occlusion)
    is left out: Unreal only dims indirect light with it, which Cycles works out itself."""
    surface = plan.SURFACES[key]
    material = bpy.data.materials.new("Game_" + key)
    tree = material.node_tree
    nodes, link = tree.nodes, tree.links.new

    def texture(kind):
        node = nodes.new("ShaderNodeTexImage")
        node.image = texture_image(surface.textures, kind)
        return node.outputs["Color"]

    tint = nodes.new("ShaderNodeVectorMath")
    tint.operation = "MULTIPLY"
    link(texture("BaseColor"), tint.inputs[0])
    tint.inputs[1].default_value = plan.tint(surface.colour)
    arm = nodes.new("ShaderNodeSeparateColor")
    link(texture("ARM"), arm.inputs[0])
    if surface.wood is not None:
        paint = nodes.new("ShaderNodeMix")
        paint.data_type = "VECTOR"
        link(arm.outputs[2], paint.inputs["Factor"])
        paint.inputs[4].default_value = plan.tint(surface.wood)
        paint.inputs[5].default_value = plan.tint(surface.colour)
        link(paint.outputs[1], tint.inputs[1])
    bent = nodes.new("ShaderNodeSeparateColor")
    link(texture("Normal"), bent.inputs[0])
    flip = nodes.new("ShaderNodeMath")
    flip.operation = "SUBTRACT"
    flip.inputs[0].default_value = 1.0
    link(bent.outputs[1], flip.inputs[1])
    upward = nodes.new("ShaderNodeCombineColor")
    for socket, value in enumerate((bent.outputs[0], flip.outputs[0], bent.outputs[2])):
        link(value, upward.inputs[socket])
    normal = nodes.new("ShaderNodeNormalMap")
    link(upward.outputs[0], normal.inputs["Color"])
    shader = nodes.get("Principled BSDF")
    link(tint.outputs[0], shader.inputs["Base Color"])
    link(arm.outputs[1], shader.inputs["Roughness"])
    if surface.wood is None:
        link(arm.outputs[2], shader.inputs["Metallic"])
    link(normal.outputs[0], shader.inputs["Normal"])
    return material


def use_game_materials(assets):
    made = {}
    for asset in assets.values():
        slots = asset.main.data.materials
        for index, slot in enumerate(slots):
            key = slot.name
            if key not in made:
                made[key] = game_material(key)
            slots[index] = made[key]
    print("[house] tints (the colour a surface averages, and the Tint parameter, linear):")
    for key, surface in plan.SURFACES.items():
        for colour in filter(None, (surface.colour, surface.wood)):
            print(f"[house]   {key:18s} {surface.textures:7s} {colour}  "
                  + ", ".join(f"{v:.3f}" for v in plan.tint(colour)))


def capsule(name, radius, height, at, colour):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=8, radius=radius)
    for v in bm.verts:
        v.co.z += (height - radius if v.co.z > 0 else radius)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(materials.make_material("Preview_" + name, colour, 0.8))
    obj = bpy.data.objects.new(name, mesh)
    obj.location = at
    bpy.context.scene.collection.objects.link(obj)


def setup_render():
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 16
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1280, 720
    scene.view_settings.view_transform = "Standard"
    world = bpy.data.worlds.new("Sky")
    scene.world = world
    background = world.node_tree.nodes.get("Background")
    background.inputs["Color"].default_value = SKY_COLOUR
    background.inputs["Strength"].default_value = 0.8
    sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
    sun.data.energy = 3.0
    sun.rotation_euler = (math.radians(52), 0.0, math.radians(40))     # from the south-east
    scene.collection.objects.link(sun)
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    scene.collection.objects.link(camera)
    scene.camera = camera
    bm = bmesh.new()
    bm.faces.new([bm.verts.new((x, y, -0.003)) for x, y in ((-60, -60), (60, -60), (60, 60), (-60, 60))])
    mesh = bpy.data.meshes.new("Ground")
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(materials.make_material("Preview_Ground", GROUND_COLOUR, 0.95))
    scene.collection.objects.link(bpy.data.objects.new("Ground", mesh))
    return scene, camera, sun, background


def shoot(scene, camera, at, target, fov, path):
    camera.location = Vector(at)
    camera.rotation_euler = (Vector(target) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    camera.data.sensor_fit = "HORIZONTAL"
    camera.data.angle = math.radians(fov)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print(f"[render] wrote {path}")


def show_collision(assets, house):
    """The UCX_ shapes of the whole house as magenta wire. Returns the objects, to remove after."""
    material = materials.make_material("Preview_Collision", "FF00FF", 0.5)
    bsdf = material.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Emission Color"].default_value = (1.0, 0.0, 1.0, 1.0)
    bsdf.inputs["Emission Strength"].default_value = 3.0
    wires = []
    for piece in house:
        for shape in assets[piece.name].collision:
            wire = bpy.data.objects.new("Wire", shape.data.copy())
            wire.data.materials.clear()
            wire.data.materials.append(material)
            wire.matrix_world = piece.matrix
            modifier = wire.modifiers.new("Wire", "WIREFRAME")
            modifier.thickness = 0.02
            bpy.context.scene.collection.objects.link(wire)
            wires.append(wire)
    return wires


def checker_material():
    material = bpy.data.materials.new("Preview_Checker")
    tree = material.node_tree
    uv = tree.nodes.new("ShaderNodeUVMap")
    checker = tree.nodes.new("ShaderNodeTexChecker")
    checker.inputs["Scale"].default_value = 8.0       # eight squares a tile
    checker.inputs["Color1"].default_value = (0.8, 0.35, 0.1, 1.0)
    checker.inputs["Color2"].default_value = (0.15, 0.2, 0.3, 1.0)
    tree.links.new(uv.outputs["UV"], checker.inputs["Vector"])
    tree.links.new(checker.outputs["Color"], tree.nodes.get("Principled BSDF").inputs["Base Color"])
    return material


def add_lamp(energy):
    lamp = bpy.data.objects.new("Lamp", bpy.data.lights.new("Lamp", "POINT"))
    lamp.data.color = LAMP_COLOUR
    lamp.data.energy = energy
    lamp.data.shadow_soft_size = 0.15
    lamp.location = (0.0, 0.0, 3.0)
    bpy.context.scene.collection.objects.link(lamp)
    return lamp


def render_house(assets, house, folder):
    os.makedirs(folder, exist_ok=True)
    use_game_materials(assets)
    scene, camera, sun, background = setup_render()
    capsule("Farmer", 0.42, 1.92, (9.5, -7.0, 0.0), "3D5A80")
    capsule("Hob", 0.35, 1.5, (6.5, 2.0, 0.0), "E9DEC4")
    wanted = os.environ.get("HOUSE_VIEWS", "").split()
    lamp = add_lamp(250.0)

    def take(name):
        return not wanted or name in wanted

    for name, (at, target, fov) in VIEWS.items():
        if take(name):
            # Indoors the room's lamp is on, with more samples and a brighter exposure.
            inside = name.startswith("inside")
            lamp.hide_render = not inside
            scene.view_settings.exposure = 0.5 if inside else 0.0
            scene.cycles.samples = 48 if inside else 16
            shoot(scene, camera, at, target, fov, os.path.join(folder, name + ".png"))
    scene.view_settings.exposure = 0.0
    scene.cycles.samples = 48
    if take("sunset"):
        # A low orange sun from the south-east, as in the title picture.
        was = sun.rotation_euler.copy(), sun.data.energy
        sun.rotation_euler, sun.data.energy = (math.radians(78), 0.0, math.radians(55)), 4.5
        sun.data.color = (1.0, 0.55, 0.28)
        background.inputs["Color"].default_value = (0.45, 0.4, 0.55, 1.0)
        shoot(scene, camera, (14.0, -5.5, 1.9), (4.0, -1.0, 2.4), 70, os.path.join(folder, "sunset.png"))
        sun.rotation_euler, sun.data.energy = was
        sun.data.color = (1.0, 1.0, 1.0)
        background.inputs["Color"].default_value = SKY_COLOUR
    if take("night"):
        sun.hide_render = True
        background.inputs["Strength"].default_value = 0.004
        lamp.hide_render = False
        shoot(scene, camera, (11.0, -12.0, 4.5), (0.0, -0.5, 2.0), 75, os.path.join(folder, "night.png"))
        sun.hide_render = False
        background.inputs["Strength"].default_value = 0.8
        lamp.hide_render = True
    scene.cycles.samples = 16
    if take("collision"):
        wires = show_collision(assets, house)
        shoot(scene, camera, *VIEWS["south_west"][:3], os.path.join(folder, "collision.png"))
        for wire in wires:
            bpy.data.objects.remove(wire)
    if take("uv_checker"):
        checker = checker_material()
        originals = {asset.main.name: list(asset.main.data.materials) for asset in assets.values()}
        for asset in assets.values():
            for index in range(len(asset.main.data.materials)):
                asset.main.data.materials[index] = checker
        shoot(scene, camera, (9.5, -9.5, 4.0), (2.0, -2.0, 2.0), 75, os.path.join(folder, "uv_checker.png"))
        for asset in assets.values():
            for index, material in enumerate(originals[asset.main.name]):
                asset.main.data.materials[index] = material
    if take("pieces"):
        render_sheet(scene, camera, assets, house, folder)


def render_sheet(scene, camera, assets, house, folder):
    """All pieces side by side, outer faces toward the camera."""
    for piece in house:
        piece.object.hide_render = True
    rows = (("Wall_100", "Wall_200A", "Wall_200B", "WallDoor", "WallWindow", "Corner"),
            ("RoofEnd_Left", "Roof_200A", "Roof_200B", "RoofEnd_Right", "Floor_200"), ("Gable",))
    spots = ((-8.6, -6.3, -3.5, -0.6, 2.3, 5.4), (-6.4, -3.6, -0.6, 2.2, 5.4), (0.0,))
    depths, heights = (0.0, 7.0, 9.0), (0.0, 1.0, 5.4)
    for row, xs, depth, height in zip(rows, spots, depths, heights):
        for name, x in zip(row, xs):
            obj = assets[name].main.copy()
            roof = name.startswith("Roof")
            z = height + (0.0 if not roof else 0.6)
            # The front turns to the camera (-Y); the roof pieces then slope down toward it.
            obj.matrix_world = Matrix.Translation((x + (0.4 if name == "Corner" else 0.0), depth, z)) @ Matrix.Rotation(
                math.radians(-90 if name != "Corner" else -60), 4, "Z")
            obj.hide_render = False
            scene.collection.objects.link(obj)
    for name in ("Farmer", "Hob"):
        bpy.data.objects[name].hide_render = True
    shoot(scene, camera, (-1.0, -15.0, 9.5), (-1.0, 2.0, 2.5), 65, os.path.join(folder, "pieces.png"))


def run_assembly(builds, render_dir):
    assets, house = build_house(builds)
    print_counts(assets, house)
    check_joints(house)
    islands = world_islands(house)
    check_coplanar(islands)
    check_light_tight(islands)
    if render_dir:
        render_house(assets, house, render_dir)
