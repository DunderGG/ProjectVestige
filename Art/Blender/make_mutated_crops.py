# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds the mutated ripe meshes of the three spring crops (Docs/Systems/27-Contamination.md, "The mutated
ripe look") and exports them for Unreal. A mutated crop is ripe, grown wrong: bigger than its ripe mesh and
growing in a wrong direction, readable by silhouette alone (the game paints it in one colour with a
magenta rim, and colour-blind players and greyscale screenshots must still tell it apart). Uncanny and a
little funny, never gory: no eyes, teeth, flesh or wounds.

    SM_Crop_Turnip_Mutated   three roots grown into one corkscrewed, heaved-up root, a lopsided leaf spray
    SM_Crop_Potato_Mutated   a knuckled heap of tubers pushed up above the soil, long sprouts arching out
    SM_Crop_Cabbage_Mutated  three unequal heads fanning out of a split cabbage, in a cup of outer leaves
                             curling up and inward

It reuses the plant helpers of make_farm_assets.py (leaves, stems, lumps, the preview scene) without running
that script, so a run writes only these three FBX files in Art/Export/.

Run from the project folder:
    blender --background --python-exit-code 1 --python Art/Blender/make_mutated_crops.py
    blender --background --python-exit-code 1 --python Art/Blender/make_mutated_crops.py -- --preview-dir DIR
Options after the double dash: --preview-dir DIR renders the review previews into DIR (the game camera view
from +X, +Y, -X and -Y, and three close views of each, every one beside the ripe mesh, in colour and in greyscale, and the three
pairs in a row); --no-export builds and checks without writing the FBX files.

Each mesh keeps its crop's own slot names (MI_Crop_<Crop><Part>). The game overrides every slot with
MI_Crop_Mutated, so the form comes from the geometry, not from slot colours; the previews paint the
mutated meshes in the contamination cue as the game does.
"""

import math
import os
import random
import sys

import bpy  # must come first: bmesh and mathutils are provided by bpy
import bmesh
from mathutils import Euler, Matrix, Vector

sys.dont_write_bytecode = True  # no __pycache__ in Art/Blender/
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_farm_assets as farm  # noqa: E402  (the shared plant helpers; nothing runs on import)

MAX_SPREAD = 0.6  # a crop look's width limit (CONTRIBUTING.md, Adding a crop)
MIN_HEIGHT_RATIO, MAX_HEIGHT_RATIO = 1.4, 2.4  # against the crop's own ripe mesh (the potato's is only 13 cm)
MAX_TRIANGLES = 600  # a crop is in the hundreds of triangles (CONTRIBUTING.md, Budgets)
CUE_COLOR = "D63A9C"  # the contamination cue, the colour the game paints a mutated crop in

# Colours of the ripe meshes (the previews' neighbours) and of the mutated meshes' slots. The slots keep the
# crop's own colours; the game replaces them.
TURNIP_COLORS = (("Root", "F2EEE6", 0.6), ("Top", "7A3B8F", 0.6), ("Leaf", "4C9A2A", 0.7))
POTATO_COLORS = {"Leaf": ("3E7B34", 0.7), "Sprout": ("9FC14A", 0.7), "LeafDry": ("B89A3A", 0.8),
                 "Flower": ("EDEBE1", 0.6), "Tuber": ("E0C38F", 0.85)}
CABBAGE_COLORS = {"Leaf": ("6E9A80", 0.5), "Head": ("B7D58C", 0.55)}


def make_slot_material(crop, part, hex_color, roughness):
    return farm.make_material(f"MI_Crop_{crop}{part}", hex_color, roughness)


# ---------------------------------------------------------------------------
# Parts

def add_tube(bm, path, radii, material, sides=6, tip_material=None, tip_from=None):
    """A closed tube along a polyline, a radius at each point (a radius of 0 closes it to a point). Rings
    from index tip_from on (and the cap there) use tip_material. The frame is carried along the path, so a
    helix doesn't flip."""
    rings, side = [], None
    for k, (p, r) in enumerate(zip(path, radii)):
        ahead = path[min(k + 1, len(path) - 1)] - path[max(k - 1, 0)]
        tangent = ahead.normalized()
        if side is None:
            side = tangent.cross(Vector((0.0, 0.0, 1.0)))
            side = side.normalized() if side.length > 1e-6 else Vector((1.0, 0.0, 0.0))
        else:
            side = (side - tangent * side.dot(tangent)).normalized()
        other = tangent.cross(side)
        if r < 1e-6:
            rings.append([bm.verts.new(p)])
        else:
            rings.append([bm.verts.new(p + (side * math.cos(2 * math.pi * j / sides)
                                            + other * math.sin(2 * math.pi * j / sides)) * r)
                          for j in range(sides)])

    def band_material(k):
        return tip_material if tip_from is not None and k >= tip_from else material

    for k, (a, b) in enumerate(zip(rings, rings[1:])):
        for j in range(sides):
            j2 = (j + 1) % sides
            if len(a) == 1:
                face = bm.faces.new((a[0], b[j2], b[j]))
            elif len(b) == 1:
                face = bm.faces.new((a[j], a[j2], b[0]))
            else:
                face = bm.faces.new((a[j], a[j2], b[j2], b[j]))
            face.material_index = band_material(k)
    if len(rings[0]) > 1:
        bm.faces.new(list(reversed(rings[0]))).material_index = band_material(0)
    if len(rings[-1]) > 1:
        bm.faces.new(rings[-1]).material_index = band_material(len(rings) - 1)


def add_blob(bm, center, size, rotation, material, rng, u_segments=6, v_segments=4, jitter=0.12):
    """A lumpy, flat-shaded ellipsoid tilted by an Euler rotation (degrees): a tuber, a head."""
    res = bmesh.ops.create_uvsphere(bm, u_segments=u_segments, v_segments=v_segments, radius=1.0)
    for v in res["verts"]:
        k = 1 + rng.uniform(-jitter, jitter)
        v.co = Vector((v.co.x * size[0] * k, v.co.y * size[1] * k, v.co.z * size[2] * k))
    turn = Euler([math.radians(a) for a in rotation]).to_matrix().to_4x4()
    farm.transform_verts(bm, res["verts"], Matrix.Translation(center) @ turn)
    for f in {f for v in res["verts"] for f in v.link_faces}:
        f.material_index = material


def ground(bm):
    """Lifts the mesh so its lowest point is on the soil (z 0): a part that dips below the base is lifted, not
    cut, so the pivot stays where the crop touches the world."""
    low = min(v.co.z for v in bm.verts)
    if low < 0.0:
        bmesh.ops.translate(bm, vec=Vector((0.0, 0.0, -low)), verts=list(bm.verts))


def smooth_profile(t, stops):
    """Linear interpolation through (t, value) stops."""
    for (t0, v0), (t1, v1) in zip(stops, stops[1:]):
        if t <= t1:
            return v0 + (v1 - v0) * (t - t0) / (t1 - t0)
    return stops[-1][1]


# ---------------------------------------------------------------------------
# The three meshes

TURNIP_PROFILE = [(0.0, 0.0), (0.12, 0.38), (0.5, 1.0), (0.85, 0.8), (1.0, 0.4)]
# (height, thickness, phase of its corkscrew): three roots of different sizes, grown together.
TURNIP_STRANDS = [(0.27, 0.060, 0.5), (0.20, 0.056, 2.6), (0.13, 0.052, 4.7)]
TURNIP_RING_TS = [0.0, 0.12, 0.3, 0.5, 0.7, 0.85, 1.0]
TURNIP_TURNS = 1.0  # how many times a root winds round the cluster's axis
TURNIP_LEAN = Vector((-0.02, 0.08))  # the cluster leans this far at its top, so it is lopsided
TURNIP_LEAVES = [(0.2, 0.26), (1.2, 0.28), (2.2, 0.24), (3.0, 0.24), (-0.8, 0.16), (-2.3, 0.12)]  # yaw, length


def build_turnip(name, collection, mats, seed):
    rng = random.Random(seed)
    bm = bmesh.new()
    root, top, leaf = 0, 1, 2
    tops = []
    for height, thickness, phase in TURNIP_STRANDS:
        path, radii = [], []
        for t in TURNIP_RING_TS:
            coil = 0.075 * math.sin(math.pi * min(1.0, t * 1.1)) ** 0.7
            angle = phase + TURNIP_TURNS * 2 * math.pi * t
            lean = TURNIP_LEAN * (t * t)
            path.append(Vector((coil * math.cos(angle) + lean.x, coil * math.sin(angle) + lean.y, height * t)))
            radii.append(thickness * smooth_profile(t, TURNIP_PROFILE))
        add_tube(bm, path, radii, root, sides=6, tip_material=top, tip_from=5)
        tops.append(path[-1])
    # A lopsided spray: leaves from the strands' tops, spread round, with two short ones behind.
    for k, (yaw, length) in enumerate(TURNIP_LEAVES):
        out = Vector((math.cos(yaw), math.sin(yaw), 0.0))
        origin = tops[k % len(tops)]
        farm.add_blade(bm, origin, farm.yaw_towards(out.x, out.y), length * rng.uniform(0.95, 1.05),
                       82 - 5 * k, 48 - 4 * k,
                       farm.TURNIP_STATIONS, farm.TURNIP_WIDTHS, leaf, cup=0.25)
    return farm.finish_plant(name, bm, mats, collection)


# (x, y, z, x radius, y radius, z radius, tilt in degrees about each axis): a heap that leans one way.
POTATO_HEAP = [
    (0.000, 0.020, 0.080, 0.088, 0.072, 0.078, (10, 8, 30)),
    (0.075, -0.015, 0.052, 0.062, 0.050, 0.052, (0, 12, 70)),
    (-0.070, 0.085, 0.066, 0.068, 0.056, 0.060, (15, 0, 110)),
    (0.020, 0.125, 0.046, 0.052, 0.046, 0.044, (0, 0, 20)),
    (-0.035, -0.045, 0.042, 0.050, 0.042, 0.042, (5, 5, 140)),
    (0.010, 0.060, 0.150, 0.064, 0.052, 0.058, (20, 25, 45)),
    (0.055, 0.085, 0.128, 0.050, 0.046, 0.046, (0, 0, 80)),
]
# (yaw, reach, height, droop): long sprouts arching out of the heap, of uneven heights.
POTATO_SPROUTS = [(0.4, 0.15, 0.18, 0.04), (2.0, 0.17, 0.15, 0.05), (3.5, 0.13, 0.15, 0.04), (5.2, 0.15, 0.11, 0.04)]
POTATO_SPROUT_START = 0.14  # the height they leave the heap at


def build_potato(name, collection, mats, seed):
    rng = random.Random(seed)
    bm = bmesh.new()
    sprout, tuber = 0, 1
    for x, y, z, rx, ry, rz, tilt in POTATO_HEAP:
        add_blob(bm, Vector((x, y, z)), (rx, ry, rz), tilt, tuber, rng, u_segments=6, v_segments=4, jitter=0.26)
    for k, (yaw, reach, height, droop) in enumerate(POTATO_SPROUTS):
        out = Vector((math.cos(yaw), math.sin(yaw), 0.0))
        start = Vector((0.0, 0.05, POTATO_SPROUT_START - 0.01)) + out * 0.02
        points, radii = [], []
        for s in [0.0, 0.25, 0.5, 0.75, 1.0]:
            points.append(start + out * (reach * s ** 1.5) + Vector((0.0, 0.0, height * (1 - (1 - s) ** 1.8) - droop * s ** 3)))
            radii.append(0.0 if s == 1.0 else 0.02 * (1 - 0.6 * s))
        add_tube(bm, points, radii, sprout, sides=4)
        # A few small leaflets at the end of the sprout, held close.
        for j, t in enumerate((0.7, 1.0)):
            p, along = farm.point_on(points, t)
            turn = math.radians(70 if j else 0)
            direction = Matrix.Rotation(turn, 3, "Z") @ Vector((along.x, along.y, 0.0))
            farm.add_blade(bm, p, farm.yaw_towards(direction.x, direction.y), 0.1 * rng.uniform(0.9, 1.1), 40, 10,
                           farm.LEAFLET_STATIONS, farm.LEAFLET_WIDTHS, sprout)
    ground(bm)
    return farm.finish_plant(name, bm, mats, collection)


# (yaw, offset from the centre, height, radii, outward tilt in degrees): three unequal heads fanning out.
CABBAGE_HEADS = [
    (0.9, 0.075, 0.22, (0.10, 0.095, 0.19), 18),
    (3.0, 0.10, 0.19, (0.085, 0.08, 0.135), 32),
    (5.0, 0.10, 0.14, (0.075, 0.07, 0.10), 42),
]


def build_cabbage(name, collection, mats, seed):
    rng = random.Random(seed)
    bm = bmesh.new()
    leaf, head = 0, 1
    # Three unequal heads fanning out from the centre, each tilted outward: a split, overgrown cabbage that
    # reads the same from every side (two heads side by side looked like a figure from some angles).
    for yaw, offset, z, radii, tilt in CABBAGE_HEADS:
        out = Vector((math.cos(yaw), math.sin(yaw), 0.0))
        add_blob(bm, out * offset + Vector((0, 0, z)), radii, (-tilt, 0, math.degrees(yaw) - 90), head, rng,
                 u_segments=8, v_segments=5, jitter=0.05)
    # The cup: outer leaves rising and curling inward past the vertical, so the rim shows from all sides.
    count = 7
    for k in range(count):
        yaw = 2 * math.pi * k / count + 0.35 + rng.uniform(-0.1, 0.1)
        out = Vector((math.cos(yaw), math.sin(yaw), 0.0))
        length = rng.uniform(0.26, 0.31)
        farm.add_blade(bm, out * 0.10 + Vector((0, 0, 0.004)), farm.yaw_towards(out.x, out.y), length,
                       8 + rng.uniform(-5, 5), 100 + rng.uniform(-8, 8),
                       farm.CABBAGE_STATIONS, farm.CABBAGE_WIDTHS, leaf, cup=0.45)
    # One leaf that didn't curl in, flopped out on the side: the plant is lopsided.
    out = Vector((math.cos(-1.9), math.sin(-1.9), 0.0))
    farm.add_blade(bm, out * 0.09 + Vector((0, 0, 0.004)), farm.yaw_towards(out.x, out.y), 0.22,
                   28, 4, farm.CABBAGE_STATIONS, farm.CABBAGE_WIDTHS, leaf, cup=0.35)
    ground(bm)
    return farm.finish_plant(name, bm, mats, collection)


def build_all():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    turnip = [make_slot_material("Turnip", p, c, r) for p, c, r in TURNIP_COLORS]
    potato = {p: make_slot_material("Potato", p, c, r) for p, (c, r) in POTATO_COLORS.items()}
    cabbage = {p: make_slot_material("Cabbage", p, c, r) for p, (c, r) in CABBAGE_COLORS.items()}
    return [
        build_turnip("SM_Crop_Turnip_Mutated", farm.new_collection("Crop_Turnip_Mutated"), turnip, seed=50),
        build_potato("SM_Crop_Potato_Mutated", farm.new_collection("Crop_Potato_Mutated"),
                     [potato["Sprout"], potato["Tuber"]], seed=51),
        build_cabbage("SM_Crop_Cabbage_Mutated", farm.new_collection("Crop_Cabbage_Mutated"),
                      [cabbage["Leaf"], cabbage["Head"]], seed=52),
    ]


def build_ripe_meshes():
    """The three ripe meshes as make_farm_assets.py builds them, in this scene, for comparison."""
    coll = farm.new_collection("Ripe")
    turnip = [farm.make_material(f"M_Turnip{p}", c, r) for p, c, r in TURNIP_COLORS]
    potato = {p: farm.make_material(f"M_Potato{p}", c, r) for p, (c, r) in POTATO_COLORS.items()}
    cabbage = {p: farm.make_material(f"M_Cabbage{p}", c, r) for p, (c, r) in CABBAGE_COLORS.items()}
    return {
        "Turnip": farm.build_turnip("Ripe_Turnip", coll, turnip, 7, 0.21, (45, 15), root_scale=1.1, seed=13),
        "Potato": farm.build_potato("Ripe_Potato", coll, potato, stems=6, height=0.14, reach=0.13, leaflets=3,
                                    leaflet_size=0.08, seed=23, droop=0.5, dry_share=0.65, tubers=3),
        "Cabbage": farm.build_cabbage("Ripe_Cabbage", coll, cabbage, farm.CABBAGE_RIPE, seed=34),
    }


def triangles(obj):
    return sum(len(p.vertices) - 2 for p in obj.data.polygons)


def check(meshes, ripes):
    """The art rules of the brief (the width limit, clearly taller than the ripe mesh, hundreds of triangles).
    Returns the list of problems."""
    problems = []
    bpy.context.view_layer.update()
    for obj in meshes:
        crop = obj.name.split("_")[2]
        ripe = ripes[crop]
        dims, ripe_dims = obj.dimensions, ripe.dimensions
        spread, ratio = max(dims.x, dims.y), dims.z / ripe_dims.z
        print(f"{obj.name}: {triangles(obj)} tris (ripe {triangles(ripe)}), {dims.x:.3f} x {dims.y:.3f} x {dims.z:.3f} m "
              f"(ripe {ripe_dims.x:.3f} x {ripe_dims.y:.3f} x {ripe_dims.z:.3f}), x{ratio:.2f} the ripe height")
        if spread > MAX_SPREAD:
            problems.append(f"{obj.name} is {spread:.3f} m wide, over {MAX_SPREAD}")
        if not MIN_HEIGHT_RATIO <= ratio <= MAX_HEIGHT_RATIO:
            problems.append(f"{obj.name} is x{ratio:.2f} its ripe height, outside {MIN_HEIGHT_RATIO} to {MAX_HEIGHT_RATIO}")
        if triangles(obj) > MAX_TRIANGLES:
            problems.append(f"{obj.name} has {triangles(obj)} triangles, over {MAX_TRIANGLES}")
        corners = [Vector(c) for c in obj.bound_box]
        if min(c.z for c in corners) < -0.001:
            problems.append(f"{obj.name} reaches below its base")
        used = {p.material_index for p in obj.data.polygons}
        if used != set(range(len(obj.data.materials))):
            problems.append(f"{obj.name} has an unused material slot")
        # Asymmetry: the footprint's centre of mass must lie off the pivot, or the silhouette is a symmetric blob.
        points = [v.co for v in obj.data.vertices]
        offset = math.hypot(sum(p.x for p in points) / len(points), sum(p.y for p in points) / len(points))
        print(f"    centre of mass {offset * 100:.1f} cm off the pivot")
        if offset < 0.012:
            problems.append(f"{obj.name} is symmetric about its pivot (centre of mass {offset * 100:.1f} cm off)")
    return problems


def export(meshes):
    import addon_utils
    addon_utils.enable("io_scene_fbx", default_set=True)
    os.makedirs(farm.EXPORT_DIR, exist_ok=True)
    for obj in meshes:
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(
            filepath=os.path.join(farm.EXPORT_DIR, obj.name + ".fbx"),
            use_selection=True,
            object_types={"MESH"},
            apply_scale_options="FBX_SCALE_UNITS",
            axis_forward="X",
            axis_up="Z",
            mesh_smooth_type="FACE",
            use_mesh_modifiers=True,
            add_leaf_bones=False,
            bake_anim=False,
        )
        print(f"Exported {obj.name}.fbx")
    bpy.ops.object.select_all(action="DESELECT")


# ---------------------------------------------------------------------------
# Previews: the art review's fixed setup, each mutated mesh beside its ripe one on 1 m tiles.

def write_greyscale(path):
    """Saves a luminance copy of a rendered PNG beside it as <name>_Grey.png."""
    import numpy as np
    image = bpy.data.images.load(path)
    pixels = np.empty(len(image.pixels), dtype=np.float32)
    image.pixels.foreach_get(pixels)
    rgba = pixels.reshape(-1, 4)
    rgba[:, :3] = (rgba[:, 0] * 0.299 + rgba[:, 1] * 0.587 + rgba[:, 2] * 0.114)[:, None]
    image.pixels.foreach_set(rgba.reshape(-1))
    image.filepath_raw = path[:-4] + "_Grey.png"
    image.file_format = "PNG"
    image.save()
    bpy.data.images.remove(image)


def render_both(scene, path, width, height):
    farm.render(scene, path, width, height)
    write_greyscale(path)


def paint_cue(obj, cue):
    """The game's look: every slot the contamination cue (a render-time stand-in for MI_Crop_Mutated)."""
    obj["slot_materials"] = [m.name for m in obj.data.materials]
    for k in range(len(obj.data.materials)):
        obj.data.materials[k] = cue


def game_camera_from(cam, target, degrees):
    """farm.game_camera, with the camera turned round the target by degrees about Z (0 looks at +X)."""
    farm.game_camera(cam, target)
    turn = Matrix.Rotation(math.radians(degrees), 3, "Z")
    farm.aim(cam, target + turn @ (cam.location - target), target)


def render(meshes, ripes, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    scene, cam = farm.setup_preview_scene()
    soil = farm.build_soil(farm.new_collection("Soil"), farm.make_material("M_Soil", "6B4A2B", 0.95))
    cue = farm.make_material("PV_MutatedCue", CUE_COLOR, 0.5)
    for obj in meshes:
        paint_cue(obj, cue)
    everything = meshes + list(ripes.values())
    for obj in everything:
        obj.hide_render = True
    soil.hide_render = True
    extra = []

    def place(obj, x, y):
        extra.append(farm.tile_copy(soil, (x, y, 0.0)))
        obj.location = (x, y, farm.RIDGE_TOP)
        obj.hide_render = False

    def clear(objs):
        for o in objs:
            o.hide_render = True
            o.location = (0.0, 0.0, 0.0)
        farm.remove_all(extra)

    for mutated in meshes:
        crop = mutated.name.split("_")[2]
        ripe = ripes[crop]
        place(mutated, 0.0, 0.0)
        place(ripe, 0.0, 1.0)  # the normal ripe mesh on the next tile, a 1 m tile beside for scale
        bpy.context.view_layer.update()
        farm.game_camera(cam, Vector((0.0, 0.5, 0.15)))
        render_both(scene, os.path.join(out_dir, f"{mutated.name}_Game.png"), 1280, 720)
        # The game camera from the other sides too (a shape must read from every side): +Y, -X and -Y.
        for side, turn in (("PlusY", 90), ("MinusX", 180), ("MinusY", 270)):
            game_camera_from(cam, Vector((0.0, 0.5, 0.15)), turn)
            render_both(scene, os.path.join(out_dir, f"{mutated.name}_Game{side}.png"), 1280, 720)
        farm.game_camera(cam, Vector((0.0, 0.5, 0.15)))
        center, radius = Vector((0.0, 0.5, 0.17)), 0.62
        cam.data.sensor_fit = "AUTO"
        cam.data.lens = 50
        views = {"Front": Vector((1, 0, 0.12)), "Side": Vector((0, -1, 0.12)), "ThreeQuarter": Vector((1, -1, 0.9))}
        for view, direction in views.items():
            farm.aim(cam, center + direction.normalized() * radius * 3.4, center)
            render_both(scene, os.path.join(out_dir, f"{mutated.name}_{view}.png"), 640, 640)
        clear([mutated, ripe])

    # The three pairs in a row from the game camera: ripe then mutated, as the field shows them.
    row = []
    for k, mutated in enumerate(meshes):
        row += [ripes[mutated.name.split("_")[2]], mutated]
    for k, obj in enumerate(row):
        place(obj, 0.0, k - (len(row) - 1) / 2)
    farm.game_camera(cam, Vector((0.0, 0.0, 0.15)))
    render_both(scene, os.path.join(out_dir, "Compare_RipeAndMutated_Game.png"), 1600, 720)
    clear(row)


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    built = build_all()
    ripe_meshes = build_ripe_meshes()
    found = check(built, ripe_meshes)
    if found:
        for problem in found:
            print("ERROR: " + problem)
        sys.exit(1)
    if "--no-export" not in args:
        export(built)
    if "--preview-dir" in args:
        render(built, ripe_meshes, os.path.abspath(args[args.index("--preview-dir") + 1]))
