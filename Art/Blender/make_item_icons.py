# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Renders the placeholder item icons of the hotbar and the bag (Docs/GameDesign.md, section 12, "The
hotbar and the bag", Icons; Docs/Systems/08-Inventory.md): Art/Export/Icons/T_Icon_<Item>.png, one
per base item, 128 x 128 with alpha.

Every icon has the same camera and light: an orthographic three-quarter view from the front, left and
above (the direction of the close ThreeQuarter preview, vestige_art/preview.py), framed to fit the
item, on a clear background, with a dark outline so the silhouette reads on any slot. No text.
    tools     the watering can is its exported mesh (Art/Export/SM_WateringCan.fbx); the hoe has no
              mesh yet, so this script models a simple one for its icon only, seen from the side so
              its L shape reads
    machines  the sprinkler is its exported mesh (Art/Export/SM_Sprinkler.fbx)
    harvests  the crop's exported ripe mesh (Art/Export/SM_Crop_<Crop>_Ripe.fbx); for the potato,
              whose harvest is its tubers, the ripe mesh's tubers gathered into a cluster with the
              first stage's sprout as a sprig
    mutated   the same, with MI_Crop_Mutated's one flat colour on every slot, as the field shows it
    seeds     the seed packet all seeds share (modelled here, as no held packet mesh exists yet),
              striped in its crop's colour, with the harvest in front of it as the larger shape
The meshes are read from the FBX files, so a rerun after a crop's script changes picks the change up.

Each icon is rendered at 512 x 512, outlined there and box-filtered down to 128, so its edges are
clean. A rerun gives the same files (no randomness).

Run from the project folder:
    blender --background --python-exit-code 1 --python Art/Blender/make_item_icons.py
    blender --background --python-exit-code 1 --python Art/Blender/make_item_icons.py -- --preview-dir DIR
    blender --background --python-exit-code 1 --python Art/Blender/make_item_icons.py -- --item Sprinkler
--preview-dir also writes the 512 px renders and a contact sheet (every icon at 128 px and at the
slot's 44 px as the game samples it, on a dark and a light background) into DIR, which must be outside the repository or
in its git-ignored Saved folder (Saved/AgentWork/<task>/).
"""

import argparse
import math
import os
import sys

import bpy  # must come first
import bmesh
import numpy as np
from mathutils import Matrix, Vector

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from vestige_art import cli  # noqa: E402
from vestige_art.materials import make_material  # noqa: E402
from vestige_art.palette import PALETTE  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
FBX_DIR = os.path.join(ROOT, "Art", "Export")
DEFAULT_ICON_DIR = os.path.join(ROOT, "Art", "Export", "Icons")

ICON_SIZE = 128
SUPERSAMPLE = 4  # rendered at 512 and box-filtered to 128
RENDER_SIZE = ICON_SIZE * SUPERSAMPLE
FRAME_MARGIN = 1.16  # the item's widest extent fills about 86% of the icon
OUTLINE_RADIUS = 6  # px at 512, about 1.5 px at 128
OUTLINE_COLOR = (0.06, 0.05, 0.045)  # stored (sRGB) values, near black with a warm cast
VIEW_DIRECTION = Vector((1.0, -1.0, 0.9)).normalized()  # from the item to the camera
SLOT_SIZE = 44  # the icon's size in a slot at 1280 x 800 (GameDesign.md, section 12)

# The mutated look: MI_Crop_Mutated's flat base colour (linear), on every slot, as the field shows it
# (Docs/Systems/27-Contamination.md, "The mutated ripe look").
MUTATED_LINEAR = (0.831, 0.361, 0.644)

# The seed packet, modelled for the icons (metres). Cream paper with a teal top fold, both palette
# colours, so it belongs with the machines that sell it; a stripe in its crop's colour.
PACKET_WIDTH = 0.10
PACKET_HEIGHT = 0.14
PACKET_THICKNESS = 0.014
PACKET_FOLD = 0.028
PACKET_STRIPE = 0.026
PACKET_LEAN = math.radians(12)  # leans back, away from the crop
PACKET_BACK = 0.05  # the packet stands this far behind the crop, away from the camera
PACKET_LEFT = 0.045  # and this far to the left in the view, so its teal fold shows at the upper left
CROP_IN_FRONT_SIZE = 1.25  # the crop's largest size as a share of the packet's height
# The material whose colour each seed packet's stripe takes, from the crop's ripe mesh. Not the
# cleaning crop's magenta pod: that colour is the contamination cue's alone.
STRIPE_MATERIAL = {
    "Turnip": "M_TurnipTop",
    "Potato": "M_PotatoTuber",
    "Cabbage": "M_CabbageHead",
    "CleanupCrop": "MI_Crop_CleanupCropLeaf",
}

# The potato's harvest is its tubers, which are small and spread out on the ripe plant: its icons show
# the ripe mesh's tubers gathered into a cluster, with the first growth stage's sprout as a green sprig.
POTATO_TUBER_MATERIAL = "M_PotatoTuber"
POTATO_SPRIG_MESH = "SM_Crop_Potato_Stage0"
POTATO_CLUSTER = ((0.0, 0.0, 0.0), (-0.075, 0.05, 0.006), (0.02, 0.085, 0.012))  # tuber centres
POTATO_SPRIG_SCALE = 0.8
POTATO_SPRIG_AT = (-0.07, 0.11, 0.0)  # behind the cluster

# The hoe, modelled for its icon only (metres), seen from the side so it makes an L: a wooden handle,
# a brass ferrule, a bent gooseneck and a wide, shallow steel blade with a bright worn edge.
HOE_HANDLE_LENGTH = 0.38  # shorter than a real hoe's, so the blade is big enough to read in a slot
HOE_HANDLE_RADIUS = 0.019
HOE_NECK = 0.09
HOE_BLADE_WIDTH = 0.16
HOE_BLADE_HEIGHT = 0.085
HOE_BLADE_THICKNESS = 0.008
HOE_BLADE_ANGLE = math.radians(78)  # between the blade and the handle
HOE_FACE_TURN = math.radians(-25)  # turned about the blade's outward axis, so its face shows and the L stays
HOE_WOOD = ("8A5A34", 0.85)
HOE_STEEL = ("7E868C", 0.4)
HOE_EDGE = ("C3C8CC", 0.3)

CROPS = ("Turnip", "Potato", "Cabbage", "CleanupCrop")
# (icon name, item ID, how it is made, its crop, the mesh it uses)
ICONS = (
    [("Hoe", "Base.Hoe", "hoe", None, None),
     ("WateringCan", "Base.WateringCan", "mesh", None, "SM_WateringCan"),
     ("Sprinkler", "Base.Sprinkler", "mesh", None, "SM_Sprinkler")]
    + [(crop + "Seeds", f"Base.{crop}Seeds", "seeds", crop, f"SM_Crop_{crop}_Ripe") for crop in CROPS]
    + [(crop, f"Base.{crop}", "mesh", crop, f"SM_Crop_{crop}_Ripe") for crop in CROPS]
    + [("Mutated" + crop, f"Base.Mutated{crop}", "mutated", crop, f"SM_Crop_{crop}_Ripe")
       for crop in ("Turnip", "Potato", "Cabbage")]
)


def parse_args():
    parser = argparse.ArgumentParser(
        prog="blender --background --python-exit-code 1 --python Art/Blender/make_item_icons.py --",
        description="Renders Art/Export/Icons/T_Icon_<Item>.png for every base item.",
        allow_abbrev=False,
    )
    parser.add_argument("--icon-dir", metavar="DIR", default=DEFAULT_ICON_DIR,
                        help="where the PNG files go (default: Art/Export/Icons)")
    parser.add_argument("--item", choices=[name for name, *_ in ICONS],
                        help="render just this item (default: every base item)")
    parser.add_argument("--preview-dir", metavar="DIR", default=None,
                        help="also write the 512 px renders and a contact sheet into DIR (outside the "
                             "repository, or inside its git-ignored Saved folder)")
    args = parser.parse_args(cli.script_args())
    if args.preview_dir:
        args.preview_dir = os.path.abspath(args.preview_dir)
        if cli.is_inside(args.preview_dir, ROOT) and not cli.is_inside(args.preview_dir, cli.SAVED_DIR):
            parser.error("--preview-dir must be outside the repository or inside its Saved folder")
    args.icon_dir = os.path.abspath(args.icon_dir)
    return args


# The scene -------------------------------------------------------------------------------------

def reset_scene():
    if not bpy.app.background:
        raise RuntimeError("run this script with blender --background: it empties the open file")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 48
    scene.cycles.use_denoising = True
    scene.cycles.seed = 0
    scene.render.film_transparent = True
    scene.render.resolution_x = RENDER_SIZE
    scene.render.resolution_y = RENDER_SIZE
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.view_settings.view_transform = "Standard"
    scene.view_settings.look = "None"

    world = bpy.data.worlds.new("IconWorld")
    scene.world = world
    background = world.node_tree.nodes.get("Background")
    background.inputs["Color"].default_value = (0.55, 0.55, 0.58, 1.0)  # soft fill, so shadows aren't black
    background.inputs["Strength"].default_value = 0.9

    # The key light comes from the upper left of the camera, so the top and the left face are lit.
    sun_data = bpy.data.lights.new("IconSun", "SUN")
    sun_data.energy = 3.2
    sun_data.angle = math.radians(8)
    sun = bpy.data.objects.new("IconSun", sun_data)
    scene.collection.objects.link(sun)
    sun.rotation_euler = (math.radians(40), 0.0, math.radians(-80))

    cam_data = bpy.data.cameras.new("IconCamera")
    cam_data.type = "ORTHO"
    cam = bpy.data.objects.new("IconCamera", cam_data)
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.rotation_euler = (-VIEW_DIRECTION).to_track_quat("-Z", "Y").to_euler()
    return scene, cam


def clear_items():
    for obj in list(bpy.data.objects):
        if obj.type == "MESH":
            bpy.data.objects.remove(obj, do_unlink=True)
    for mesh in list(bpy.data.meshes):
        if mesh.users == 0:
            bpy.data.meshes.remove(mesh)


def frame(cam, objects):
    """Points the orthographic camera at the objects' centre and sizes it to their widest extent."""
    rot = cam.rotation_euler.to_matrix()
    right, up = rot.col[0], rot.col[1]
    points = [obj.matrix_world @ v.co for obj in objects for v in obj.data.vertices]
    xs = [p.dot(right) for p in points]
    ys = [p.dot(up) for p in points]
    centre_x = (min(xs) + max(xs)) / 2
    centre_y = (min(ys) + max(ys)) / 2
    depth = max(p.dot(VIEW_DIRECTION) for p in points)
    cam.data.ortho_scale = max(max(xs) - min(xs), max(ys) - min(ys)) * FRAME_MARGIN
    cam.location = right * centre_x + up * centre_y + VIEW_DIRECTION * (depth + 2.0)
    cam.data.clip_end = 10.0


# The items ---------------------------------------------------------------------------------------

def import_mesh(name):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(FBX_DIR, name + ".fbx"))
    meshes = [obj for obj in bpy.data.objects if obj not in before and obj.type == "MESH"
              and not obj.name.startswith(("UCX_", "SOCKET_"))]
    for obj in [obj for obj in bpy.data.objects if obj not in before and obj not in meshes]:
        bpy.data.objects.remove(obj, do_unlink=True)
    if len(meshes) != 1:
        raise RuntimeError(f"{name}.fbx: expected one render mesh, found {[o.name for o in meshes]}")
    return meshes[0]


def view_axes():
    """The camera's right and up directions in the world (the same rotation the camera gets)."""
    rot = (-VIEW_DIRECTION).to_track_quat("-Z", "Y").to_matrix()
    return rot.col[0].copy(), rot.col[1].copy()


def material_named(name):
    """An imported material by name; the FBX importer may have added a .001 suffix."""
    for mat in bpy.data.materials:
        if mat.name == name or mat.name.startswith(name + "."):
            return mat
    raise RuntimeError(f"no material {name} after the import")


def base_colour(mat):
    return tuple(mat.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value[:3])


def flat_material(name, linear_rgb, roughness=0.8):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = make_material(name, "FFFFFF", roughness)
        mat.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = (*linear_rgb, 1.0)
    return mat


def mutate(objects):
    """Puts MI_Crop_Mutated's one flat colour on every slot, as the field does."""
    mat = flat_material("Icon_Mutated", MUTATED_LINEAR)
    for obj in objects:
        for slot in obj.material_slots:
            slot.material = mat


def finish(name, bm, mats):
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for mat in mats:
        mesh.materials.append(mat)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def add_box(bm, size, matrix, material_index):
    geom = bmesh.ops.create_cube(bm, size=1.0)
    verts = geom["verts"]
    bmesh.ops.scale(bm, vec=size, verts=verts)
    bmesh.ops.transform(bm, matrix=matrix, verts=verts)
    for face in {f for v in verts for f in v.link_faces}:
        face.material_index = material_index


def axes_matrix(x_axis, y_axis, z_axis, centre):
    m = Matrix((x_axis, y_axis, z_axis)).transposed().to_4x4()
    m.translation = centre
    return m


def add_rod(bm, start, end, thickness, material_index):
    """A square bar from start to end in the local XZ plane."""
    start, end = Vector(start), Vector(end)
    along = (end - start).normalized()
    side = Vector((0.0, 1.0, 0.0))
    add_box(bm, Vector(((end - start).length + thickness, thickness, thickness)),
            axes_matrix(along, side, along.cross(side), (start + end) / 2), material_index)


# The crops

def mesh_islands(bm):
    """The vertex sets of the mesh's connected pieces, largest first."""
    islands, seen = [], set()
    for face in bm.faces:
        if face in seen:
            continue
        island, stack = set(), [face]
        seen.add(face)
        while stack:
            current = stack.pop()
            island.update(current.verts)
            for edge in current.edges:
                for other in edge.link_faces:
                    if other not in seen:
                        seen.add(other)
                        stack.append(other)
        islands.append(island)
    islands.sort(key=len, reverse=True)
    return islands


def build_potato_cluster():
    """The ripe potato's tubers gathered into a small cluster, with the first stage as a sprig behind."""
    plant = import_mesh("SM_Crop_Potato_Ripe")
    names = [slot.material.name.split(".")[0] for slot in plant.material_slots]
    tuber_index = names.index(POTATO_TUBER_MATERIAL)
    bm = bmesh.new()
    bm.from_mesh(plant.data)
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index != tuber_index], context="FACES")
    islands = mesh_islands(bm)
    if len(islands) < len(POTATO_CLUSTER):
        raise RuntimeError(f"SM_Crop_Potato_Ripe: {len(islands)} tubers, expected {len(POTATO_CLUSTER)}")
    for verts, centre in zip(islands, POTATO_CLUSTER):
        mean = sum((v.co for v in verts), Vector()) / len(verts)
        bmesh.ops.translate(bm, vec=Vector(centre) - mean, verts=list(verts))
    for verts in islands[len(POTATO_CLUSTER):]:
        bmesh.ops.delete(bm, geom=list(verts), context="VERTS")
    bm.to_mesh(plant.data)
    bm.free()
    sprig = import_mesh(POTATO_SPRIG_MESH)
    sprig.matrix_world = Matrix.Translation(POTATO_SPRIG_AT) @ Matrix.Scale(POTATO_SPRIG_SCALE, 4)
    return [plant, sprig]


def build_crop(mesh_name):
    """The harvest as the icon shows it: the ripe mesh, or for the potato its tubers."""
    if mesh_name == "SM_Crop_Potato_Ripe":
        return build_potato_cluster()
    return [import_mesh(mesh_name)]


def group_bounds(objects):
    points = [obj.matrix_world @ v.co for obj in objects for v in obj.data.vertices]
    low = Vector((min(p.x for p in points), min(p.y for p in points), min(p.z for p in points)))
    high = Vector((max(p.x for p in points), max(p.y for p in points), max(p.z for p in points)))
    return low, high


# The seeds

def build_packet(stripe_colour, stripe_name):
    """A paper seed packet standing behind the crop, its face turned to the camera, leaning back, with a
    stripe in its crop's colour."""
    paper_hex, paper_rough = PALETTE["BedSheet"]
    teal_hex, teal_rough = PALETTE["PaintTeal"]
    mats = [make_material("Icon_PacketPaper", paper_hex, paper_rough),
            make_material("Icon_PacketFold", teal_hex, teal_rough),
            flat_material("Icon_PacketStripe_" + stripe_name, stripe_colour)]
    bm = bmesh.new()
    body = PACKET_HEIGHT - PACKET_FOLD
    add_box(bm, Vector((PACKET_THICKNESS, PACKET_WIDTH, body)), Matrix.Translation((0, 0, body / 2)), 0)
    # The folded top, a little wider and thinner.
    add_box(bm, Vector((PACKET_THICKNESS * 0.7, PACKET_WIDTH * 1.04, PACKET_FOLD)),
            Matrix.Translation((0, 0, body + PACKET_FOLD / 2)), 1)
    # The crop's stripe across the face, just under the fold, where the crop in front doesn't hide it.
    add_box(bm, Vector((0.002, PACKET_WIDTH, PACKET_STRIPE)),
            Matrix.Translation((PACKET_THICKNESS / 2 + 0.001, 0, body - PACKET_STRIPE * 0.9)), 2)
    obj = finish("Icon_SeedPacket", bm, mats)
    yaw = math.atan2(VIEW_DIRECTION.y, VIEW_DIRECTION.x)  # its face (+X) towards the camera
    right, _ = view_axes()
    ahead = Vector((VIEW_DIRECTION.x, VIEW_DIRECTION.y, 0.0)).normalized()
    offset = -ahead * PACKET_BACK - Vector((right.x, right.y, 0.0)).normalized() * PACKET_LEFT
    obj.matrix_world = (Matrix.Translation(offset) @ Matrix.Rotation(yaw, 4, "Z")
                        @ Matrix.Rotation(-PACKET_LEAN, 4, "Y"))
    return obj


def build_seeds(crop, mesh_name):
    objects = build_crop(mesh_name)
    low, high = group_bounds(objects)
    scale = PACKET_HEIGHT * CROP_IN_FRONT_SIZE / max(max(high - low), 1e-6)
    centre = Vector(((low.x + high.x) / 2, (low.y + high.y) / 2, low.z))
    for obj in objects:
        obj.matrix_world = Matrix.Scale(scale, 4) @ Matrix.Translation(-centre) @ obj.matrix_world
    packet = build_packet(base_colour(material_named(STRIPE_MATERIAL[crop])), crop)
    return [packet] + objects


# The hoe

def build_hoe():
    wood = make_material("Icon_HoeWood", *HOE_WOOD)
    steel = make_material("Icon_HoeSteel", *HOE_STEEL)
    edge = make_material("Icon_HoeEdge", *HOE_EDGE)
    brass_hex, brass_rough = PALETTE["Brass"]
    brass = make_material("Icon_HoeBrass", brass_hex, brass_rough)
    bm = bmesh.new()
    # The handle along +Z from the grip at the origin; the L lies in the local XZ plane.
    handle = bmesh.ops.create_cone(bm, cap_ends=True, segments=10, radius1=HOE_HANDLE_RADIUS,
                                   radius2=HOE_HANDLE_RADIUS * 0.85, depth=HOE_HANDLE_LENGTH)
    bmesh.ops.translate(bm, vec=(0, 0, HOE_HANDLE_LENGTH / 2), verts=handle["verts"])
    for face in {f for v in handle["verts"] for f in v.link_faces}:
        face.material_index = 0
    top = HOE_HANDLE_LENGTH
    ferrule = bmesh.ops.create_cone(bm, cap_ends=True, segments=10, radius1=HOE_HANDLE_RADIUS * 1.3,
                                    radius2=HOE_HANDLE_RADIUS * 1.3, depth=0.05)
    bmesh.ops.translate(bm, vec=(0, 0, top - 0.025), verts=ferrule["verts"])
    for face in {f for v in ferrule["verts"] for f in v.link_faces}:
        face.material_index = 3
    # The gooseneck: up and forward out of the ferrule, then bending forward and down.
    bend = Vector((HOE_NECK * 0.45, 0.0, top + 0.045))
    tip = Vector((HOE_NECK, 0.0, top + 0.02))
    add_rod(bm, (0.0, 0.0, top - 0.01), bend, 0.014, 1)
    add_rod(bm, bend, tip, 0.014, 1)
    # The blade, wide and shallow, standing out from the neck at HOE_BLADE_ANGLE to the handle (seen
    # from the grip): its height runs along `out`, its width along Y.
    out = Vector((math.sin(HOE_BLADE_ANGLE), 0.0, -math.cos(HOE_BLADE_ANGLE)))
    width = Vector((0.0, 1.0, 0.0))
    normal = out.cross(width)
    add_box(bm, Vector((HOE_BLADE_HEIGHT, HOE_BLADE_WIDTH, HOE_BLADE_THICKNESS)),
            axes_matrix(out, width, normal, tip + out * (HOE_BLADE_HEIGHT / 2)), 1)
    # The worn cutting edge, a bright strip along the blade's far end.
    add_box(bm, Vector((0.016, HOE_BLADE_WIDTH * 1.001, HOE_BLADE_THICKNESS * 1.2)),
            axes_matrix(out, width, normal, tip + out * (HOE_BLADE_HEIGHT - 0.008)), 2)
    obj = finish("Icon_Hoe", bm, [wood, steel, edge, brass])
    # The L in the view's plane: the handle from the lower left to the upper right, the blade at the
    # top pointing down and to the right, then turned about the blade's outward axis so its face shows.
    right, up = view_axes()
    handle_dir = (right + up).normalized()
    blade_dir = (right - up).normalized()
    basis = axes_matrix(blade_dir, handle_dir.cross(blade_dir), handle_dir, Vector())
    obj.matrix_world = basis @ Matrix.Rotation(HOE_FACE_TURN, 4, "X")
    return [obj]


def build_icon(kind, crop, mesh_name):
    if kind == "hoe":
        return build_hoe()
    if kind == "seeds":
        return build_seeds(crop, mesh_name)
    objects = build_crop(mesh_name)
    if kind == "mutated":
        mutate(objects)
    return objects


# The images --------------------------------------------------------------------------------------

def read_rgba(path):
    image = bpy.data.images.load(path)
    width, height = image.size
    pixels = np.array(image.pixels[:], dtype=np.float32).reshape(height, width, 4)
    bpy.data.images.remove(image)
    return pixels


def write_rgba(path, pixels):
    height, width = pixels.shape[:2]
    image = bpy.data.images.new(os.path.basename(path), width, height, alpha=True)
    image.alpha_mode = "STRAIGHT"
    image.pixels[:] = np.clip(pixels, 0, 1).astype(np.float32).ravel()
    image.filepath_raw = path
    image.file_format = "PNG"
    image.save()
    bpy.data.images.remove(image)


def dilate(alpha, radius):
    out = alpha.copy()
    padded = np.pad(alpha, radius)
    height, width = alpha.shape
    for dy in range(-radius, radius + 1):
        for dx in range(-radius, radius + 1):
            if dx * dx + dy * dy <= radius * radius:
                out = np.maximum(out, padded[radius + dy:radius + dy + height, radius + dx:radius + dx + width])
    return out


def outline_and_shrink(pixels):
    """Puts the dark outline behind the item and box-filters the image to the icon size, in
    premultiplied alpha so the edges don't darken or fringe."""
    rgb, alpha = pixels[..., :3], pixels[..., 3]
    ring = dilate(alpha, OUTLINE_RADIUS)
    out_alpha = alpha + ring * (1 - alpha)
    out_premult = rgb * alpha[..., None] + np.array(OUTLINE_COLOR) * (ring * (1 - alpha))[..., None]
    size = pixels.shape[0] // SUPERSAMPLE
    premult = out_premult.reshape(size, SUPERSAMPLE, size, SUPERSAMPLE, 3).mean(axis=(1, 3))
    small_alpha = out_alpha.reshape(size, SUPERSAMPLE, size, SUPERSAMPLE).mean(axis=(1, 3))
    small_rgb = np.where(small_alpha[..., None] > 1e-4, premult / np.maximum(small_alpha[..., None], 1e-4), 0)
    return np.concatenate([small_rgb, small_alpha[..., None]], axis=-1)


def game_sample(pixels, size):
    """Roughly what Slate draws for a 128 px icon at `size` px with mips: the 64 px mip (a 2 x 2 box of
    the icon), sampled bilinearly. Premultiplied."""
    premult = np.concatenate([pixels[..., :3] * pixels[..., 3:], pixels[..., 3:]], axis=-1)
    half = premult.shape[0] // 2
    mip = premult.reshape(half, 2, half, 2, 4).mean(axis=(1, 3))
    coords = (np.arange(size) + 0.5) * half / size - 0.5
    lo = np.clip(np.floor(coords).astype(int), 0, half - 1)
    hi = np.clip(lo + 1, 0, half - 1)
    t = np.clip(coords - lo, 0, 1)
    rows = mip[lo] * (1 - t)[:, None, None] + mip[hi] * t[:, None, None]
    out = rows[:, lo] * (1 - t)[None, :, None] + rows[:, hi] * t[None, :, None]
    alpha = out[..., 3:]
    return np.concatenate([np.where(alpha > 1e-4, out[..., :3] / np.maximum(alpha, 1e-4), 0), alpha], axis=-1)


def contact_sheet(icons, path):
    """Every icon at 128 px and at the slot's 44 px (as the game samples it), on a dark row and a light row. Image rows run
    bottom to top in Blender, so the sheet is built top-down and flipped at the end."""
    gap = 8
    columns = len(icons)
    width = columns * (ICON_SIZE + gap) + gap
    small_height = SLOT_SIZE + 2 * gap
    height = 2 * (ICON_SIZE + 2 * gap) + 2 * small_height
    sheet = np.ones((height, width, 4), dtype=np.float32)
    backgrounds = ((0.13, 0.13, 0.14), (0.72, 0.70, 0.66))
    y = 0
    for size, band in ((ICON_SIZE, ICON_SIZE + 2 * gap), (SLOT_SIZE, small_height)):
        for background in backgrounds:
            sheet[y:y + band, :, :3] = background
            for i, (_, pixels) in enumerate(icons):
                img = np.flipud(pixels if size == ICON_SIZE else game_sample(pixels, size))
                x = gap + i * (ICON_SIZE + gap) + (ICON_SIZE - size) // 2
                top = y + gap
                a = img[..., 3:]
                region = sheet[top:top + size, x:x + size, :3]
                sheet[top:top + size, x:x + size, :3] = img[..., :3] * a + region * (1 - a)
            y += band
    write_rgba(path, np.flipud(sheet))


def main():
    args = parse_args()
    try:
        scene, cam = reset_scene()
        os.makedirs(args.icon_dir, exist_ok=True)
        work_dir = args.preview_dir or bpy.app.tempdir
        os.makedirs(work_dir, exist_ok=True)
        rendered = []
        icons = [entry for entry in ICONS if args.item is None or entry[0] == args.item]
        for name, item_id, kind, crop, mesh_name in icons:
            clear_items()
            objects = build_icon(kind, crop, mesh_name)
            frame(cam, objects)
            raw = os.path.join(work_dir, f"Raw_T_Icon_{name}.png")
            scene.render.filepath = raw
            bpy.ops.render.render(write_still=True)
            icon = outline_and_shrink(read_rgba(raw))
            out = os.path.join(args.icon_dir, f"T_Icon_{name}.png")
            write_rgba(out, icon)
            rendered.append((name, icon))
            if not args.preview_dir:
                os.remove(raw)
            print(f"[icons] {item_id}: {out}")
        if args.preview_dir:
            contact_sheet(rendered, os.path.join(args.preview_dir, "IconSheet.png"))
        print(f"[icons] done: {len(rendered)} icons")
    except Exception:  # noqa: BLE001 - report every kind of failure the same way
        import traceback
        traceback.print_exc()
        print("[icons] FAILED", file=sys.stderr)
        sys.stdout.flush()
        sys.exit(1)


main()
