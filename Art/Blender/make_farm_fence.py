# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""ART-006. Mortised two-rail boundary bay, its rail-only stone-pier termination and the rails alone.

X follows the run; the floor pivot is the leading post center, and the next post is at PITCH.
The existing map owns collision. These meshes supply only the visible timber, with deeply set
rail ends and a continuous lower rail. In the three approved meshes only the gate bay has an open
split.

The farm's whole boundary is placed from separate posts and rails, so that posts stand upright on a
slope while the rails follow it: SM_Farm_FenceBay_Terminal is the post, and SM_Farm_FenceRails (the
approved bay without its post), _Split (an open gap in the upper rail) and _Fallen (the upper rail out
of the far post, resting on the fieldstone wall of make_fieldstone_wall.py) go between two posts.

    python Art/Blender/make_farm_fence.py [-- --approved] [-- --preview] [-- --context]

The three approved FBX files are written only when missing or with --approved: the exporter stamps the
time into them, so a rerun would change their bytes without changing the mesh.
"""

from pathlib import Path
import sys
from types import SimpleNamespace

import bpy  # First: with Blender as a Python module, bmesh and mathutils exist only after it.
import bmesh
from mathutils import Vector

HERE = Path(__file__).resolve().parent
REPO = next(parent for parent in HERE.parents if (parent / "Vestige.uproject").is_file())
EXPORT = REPO / "Art" / "Export"
PREVIEWS = REPO / "Saved" / "AgentWork" / "fence-perimeter" / "previews"
sys.dont_write_bytecode = True
sys.path.insert(0, str(REPO / "Art" / "Blender"))

from house_kit_plan import SURFACES, tint  # noqa: E402
from vestige_art import geometry, materials, preview, validate  # noqa: E402
from vestige_art.export import export_fbx  # noqa: E402
from vestige_art.run import reset_scene  # noqa: E402


NAME = "SM_Farm_FenceBay"
SLOT = "MI_Farm_WeatheredTimber"
PITCH = 11.5 / 3
HOUSE_TIMBER = SURFACES["MI_House_Timber"]
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))
BOTTOM = -0.10
UPPER = 0.88
LOWER = 0.63
RAIL_HEIGHT = (LOWER + UPPER) / 2   # a placement tilts the rails about this height (make_fieldstone_wall.py)
POST_START = 0.055      # where a rail starts inside its leading post
PIER_START = 0.26       # where the gate bay's rails start, at the stone pier's face
# The fallen upper rail: (length along the bay, sideways, drop below UPPER). It leaves the leading post's
# mortise, swings out past the lower rail and comes to rest with its far end on the wall top.
FALLEN_END = 3.58       # short of the far post; make_fieldstone_wall.py keeps a flat cap stone under it


class TimberMesh:
    def __init__(self):
        self.bm = bmesh.new()
        self.uv = self.bm.loops.layers.uv.new("UVMap")

    def beam(self, origin, grain, right, stations, salt, split=None):
        """Stations specify length, cross-axis offsets, section half widths, and chamfer in metres.

        `split` names the first or last face of a broken rail and offsets its edge lengths.
        The uneven end remains a closed octagonal cap with inward fracture ridges.
        """
        origin = Vector(origin)
        up = grain.cross(right)
        rings = []
        for index, (length, a, b, half_a, half_b, bevel) in enumerate(stations):
            section = (
                (-half_a + bevel, -half_b), (half_a - bevel, -half_b),
                (half_a, -half_b + bevel), (half_a, half_b - bevel),
                (half_a - bevel, half_b), (-half_a + bevel, half_b),
                (-half_a, half_b - bevel), (-half_a, -half_b + bevel),
            )
            tips = split[1] if split and index == split[0] % len(stations) else (0,) * 8
            rings.append([self.bm.verts.new(origin + (length + tip) * grain
                                          + (a + s) * right + (b + t) * up)
                          for (s, t), tip in zip(section, tips)])
        for first, last in zip(rings, rings[1:]):
            for edge in range(len(first)):
                following = (edge + 1) % len(first)
                face = self.bm.faces.new((first[edge], first[following], last[following], last[edge]))
                self.map_face(face, origin, grain, salt, edge)
        for end, ring in enumerate((rings[0][::-1], rings[-1])):
            if split and end == int(split[0] == -1):
                center = sum((vert.co for vert in ring), Vector()) / len(ring)
                center -= grain * (0.023 if end else -0.023)
                middle = self.bm.verts.new(center)
                for i, vert in enumerate(ring):
                    face = self.bm.faces.new((vert, ring[(i + 1) % len(ring)], middle))
                    self.map_cap(face, center, right, up, salt)
            else:
                face = self.bm.faces.new(ring)
                self.map_cap(face, origin, right, up, salt)

    def map_face(self, face, origin, grain, salt, edge):
        """Match the cottage's 2 m grain scale and stay between seams in one scanned plank."""
        face.normal_update()
        across = face.normal.cross(grain).normalized()
        positions = [loop.vert.co - origin for loop in face.loops]
        coordinates = [pos.dot(across) for pos in positions]
        midpoint = (min(coordinates) + max(coordinates)) / 2
        reach = max(abs(value - midpoint) for value in coordinates)
        squeeze = min(1.0, 0.085 / reach) if reach else 1.0
        u_shift = 0.004 * ((edge % 3) - 1)
        for loop, pos, cross in zip(face.loops, positions, coordinates):
            u = HOUSE_TIMBER.plank + (cross - midpoint) * squeeze / HOUSE_TIMBER.tile + u_shift
            v = pos.dot(grain) / HOUSE_TIMBER.tile + salt
            loop[self.uv].uv = (u, v)

    def map_cap(self, face, origin, right, up, salt):
        # This longitudinal scan has no end-grain atlas. A tighter, off-axis sample avoids
        # running the long narrow grain straight through the visible post and fracture faces.
        for loop in face.loops:
            pos = loop.vert.co - origin
            a, b = pos.dot(right), pos.dot(up)
            loop[self.uv].uv = (HOUSE_TIMBER.plank + (0.55 * a + 0.22 * b) / 2,
                                salt + (0.35 * a - 0.60 * b) / 2)

    def peg(self, center, length):
        start = Vector(center) - (length / 2) * Y
        faces = geometry.add_cylinder(self.bm, start, 0.014, length, 6, 0, axis="Y",
                                      top_radius=0.012, cap_top=True, cap_bottom=True)
        for face in faces:
            face.normal_update()
            if abs(face.normal.dot(Y)) > 0.9:
                self.map_cap(face, start, X, Z, 0.74)
            else:
                self.map_face(face, start, Y, 0.74, 0)


def add_post(wood):
    # The post's top is riven off-center, with the footprint held on the boundary line.
    wood.beam((0, 0, 0), Z, X, (
        (BOTTOM, 0.0, 0.0, 0.148, 0.146, 0.017),
        (0.59, 0.0, 0.0, 0.139, 0.136, 0.025),
        (0.93, -0.007, -0.008, 0.125, 0.126, 0.021),
        (1.10, -0.015, -0.014, 0.122, 0.118, 0.019),
        (1.19, -0.026, -0.016, 0.103, 0.108, 0.020),
    ), 0.17, split=(-1, (0.013, -0.014, -0.065, -0.031, 0.012, 0.038, 0.0, -0.026)))
    for elevation, offset in ((LOWER, 0.003), (UPPER, -0.008)):
        wood.peg((0.073, 0.0, elevation + offset), 0.276 if elevation == LOWER else 0.274)


def build_bay(gate=False, terminal=False):
    wood = TimberMesh()
    if not gate:
        add_post(wood)
    if terminal:
        return finish(f"{NAME}_Terminal", wood)

    add_rails(wood, PIER_START if gate else POST_START, "split" if gate else "notched")
    return finish(f"{NAME}_Gate" if gate else NAME, wood)


def add_rails(wood, start, upper):
    """Both rails from `start`. `upper` is "notched" (whole), "split" (open gap) or "fallen"."""
    upper_end = PITCH - 0.045
    lower_end = PITCH - 0.027

    wood.beam((0, 0, LOWER), X, Y, (
        (start, -0.016, 0.0, 0.049, 0.076, 0.010),
        (0.70, -0.013, -0.018, 0.048, 0.069, 0.013),
        (1.83, 0.018, -0.049, 0.056, 0.063, 0.017),
        (3.03, 0.012, -0.024, 0.053, 0.075, 0.012),
        (lower_end, -0.001, 0.007, 0.050, 0.071, 0.010),
    ), 0.61)
    upper_start = ((start, 0.018, 0.0, 0.058, 0.074, 0.010),
                   (1.02, 0.024, -0.021, 0.051, 0.069, 0.014))
    upper_finish = ((3.11, -0.018, -0.018, 0.054, 0.067, 0.016),
                    (upper_end, -0.013, -0.069, 0.051, 0.075, 0.010))
    if upper == "split":
        wood.beam((0, 0, UPPER), X, Y, upper_start + (
            (2.31, 0.013, -0.108, 0.042, 0.058, 0.010),
        ), 0.36, split=(-1, (0.08, 0.02, 0.15, 0.054, -0.08, 0.019, -0.035, -0.082)))
        wood.beam((0, 0, UPPER), X, Y, (
            (2.65, -0.024, -0.060, 0.048, 0.054, 0.012),
        ) + upper_finish, 0.89, split=(0, (0.020, -0.040, 0.050, 0.013, -0.092, -0.031, 0.045, 0.067)))
    elif upper == "notched":
        # A 34 mm notch across the worn edge. The underside runs through it and 106 mm of
        # timber remains at the narrowest ring, so the damage cannot read as a gap at play distance.
        wood.beam((0, 0, UPPER), X, Y, upper_start + (
            (2.08, 0.010, -0.084, 0.047, 0.070, 0.012),
            (2.11, 0.008, -0.101, 0.046, 0.053, 0.012),
            (2.17, 0.006, -0.084, 0.047, 0.070, 0.012),
        ) + upper_finish, 0.36)
    elif upper == "fallen":
        wood.beam((0, 0, UPPER), X, Y, (
            (start, 0.012, 0.0, 0.056, 0.072, 0.010),
            (0.45, 0.050, -0.040, 0.052, 0.070, 0.012),
            (1.20, 0.150, -0.125, 0.050, 0.067, 0.014),
            (2.35, 0.168, -0.255, 0.053, 0.066, 0.016),
            (FALLEN_END, 0.152, -0.405, 0.051, 0.068, 0.012),
        ), 0.36, split=(-1, (0.035, -0.012, 0.047, 0.006, -0.040, 0.018, -0.022, 0.028)))
    else:
        raise ValueError(f"Unknown upper rail: {upper}")


RAILS = {f"{NAME.replace('Bay', 'Rails')}{suffix}": upper
         for suffix, upper in (("", "notched"), ("_Split", "split"), ("_Fallen", "fallen"))}


def build_rails(name):
    wood = TimberMesh()
    add_rails(wood, POST_START, RAILS[name])
    return finish(name, wood)


def finish(name, wood):
    return geometry.finish_object(name, wood.bm, SimpleNamespace(materials=[timber_material()]), shade="flat")


def timber_material():
    material = materials.make_material(SLOT, HOUSE_TIMBER.colour, HOUSE_TIMBER.roughness)
    nodes, link = material.node_tree.nodes, material.node_tree.links.new
    shader = nodes.get("Principled BSDF")
    parameters = tint(HOUSE_TIMBER.colour)
    print(f"[fence] tint linear RGB {parameters}")

    def texture(kind):
        node = nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(str(EXPORT / "WeatheredTimber" / f"T_Farm_WeatheredTimber_{kind}.png"),
                                          check_existing=True)
        if kind != "BaseColor":
            node.image.colorspace_settings.name = "Non-Color"
        return node.outputs["Color"]

    multiplier = nodes.new("ShaderNodeVectorMath")
    multiplier.operation = "MULTIPLY"
    multiplier.inputs[1].default_value = parameters
    link(texture("BaseColor"), multiplier.inputs[0])
    link(multiplier.outputs[0], shader.inputs["Base Color"])

    arm = nodes.new("ShaderNodeSeparateColor")
    link(texture("ARM"), arm.inputs[0])
    link(arm.outputs[1], shader.inputs["Roughness"])
    link(arm.outputs[2], shader.inputs["Metallic"])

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


def check(asset, gate, terminal):
    # Kit bounds enforce the asymmetric lead-post pivot and both rail end contacts at this pitch.
    bounds = ((0.26, -0.072, 0.518), (3.807, 0.078, 0.954)) if gate else (
        (-0.148, -0.146, BOTTOM), (3.807, 0.146, 1.228))
    if terminal:
        bounds = ((-0.148, -0.146, BOTTOM), (0.148, 0.146, 1.228))
    validate.validate_asset(asset, "kit", collision=False, bounds=bounds, bounds_tol=0.005)


RAIL_BOUNDS = {
    "SM_Farm_FenceRails": ((POST_START, -0.072, 0.518), (3.807, 0.078, 0.954)),
    "SM_Farm_FenceRails_Split": ((POST_START, -0.072, 0.518), (3.807, 0.078, 0.954)),
    "SM_Farm_FenceRails_Fallen": ((POST_START, -0.065, 0.407), (3.807, 0.221, 0.952)),
}


def check_rails(asset):
    validate.validate_asset(asset, "kit", collision=False, bounds=RAIL_BOUNDS[asset.main.name], bounds_tol=0.005)


def render_repeats(asset):
    scene, camera = preview._setup_scene()
    preview._make_ground(0.0)
    tile = preview._make_tile()
    tile.location = (PITCH, -0.82, 0)
    for number in (1, 2):
        section = asset.main.copy()
        section.location.x = number * PITCH
        scene.collection.objects.link(section)
    # Match the two solids retained on the candidate map. Keep them out of the FBX.
    box("Existing ridge proxy", (0.0, -0.21, 0), (3 * PITCH, 0.21, 0.415), "6A6552")
    build_bay(terminal=True).main.location.x = 3 * PITCH
    camera.data.lens = 48
    target = Vector((PITCH * 1.5, 0, 0.48))
    preview._aim(camera, target + Vector((-1.7, -16.8, 5)), target)
    preview._render(scene, str(PREVIEWS / "Fence_ThreeBays.png"))


def box(name, lo, hi, color):
    mesh = bmesh.new()
    geometry.add_box(mesh, lo, hi, 0)
    obj, data = preview._flat_object(name, mesh)
    data.materials.append(materials.make_material(name, color, 0.94))
    return obj


def render_gate():
    build_bay(gate=True)
    next_bay = build_bay()
    next_bay.main.location.x = PITCH
    preview._make_ground(0.0)
    box("Existing ridge proxy", (0.03, -0.21, 0), (2 * PITCH, 0.21, 0.415), "6A6552")
    box("Existing east pier proxy", (-0.30, -0.10, 0), (0.30, 0.50, 1.750), "776F62")
    box("Existing pier cap proxy", (-0.375, -0.175, 1.75), (0.375, 0.575, 1.9), "80776A")
    # Existing gate leaves swing into the property. Local Y is opposite to Unreal Y.
    for level in (0.32, 0.75, 1.18):
        leaf = box("Existing open gate bar proxy", (0, -0.026, level - 0.085),
                   (2.47, 0.026, level + 0.085), "594935")
        leaf.location.y = 0.20
        leaf.rotation_euler.z = 0.5543065
    scene, camera = preview._setup_scene()
    camera.data.lens = 47
    target = Vector((0.55, 0.18, 0.65))
    preview._aim(camera, target + Vector((1, -3.4, 1.5)), target)
    preview._render(scene, str(PREVIEWS / "Fence_GateJoin.png"))


def main():
    arguments = set(sys.argv[sys.argv.index("--") + 1:]) if "--" in sys.argv else set()
    allowed = {"--approved", "--preview", "--context"}
    if arguments - allowed:
        raise ValueError(f"Unknown arguments: {arguments - allowed}")
    for gate, terminal in ((True, False), (False, True), (False, False)):
        reset_scene()
        asset = build_bay(gate, terminal)
        check(asset, gate, terminal)
        approved = EXPORT / f"{asset.main.name}.fbx"
        if "--context" not in arguments and ("--approved" in arguments or not approved.is_file()):
            export_fbx(asset, str(EXPORT))
    for name in RAILS:
        reset_scene()
        asset = build_rails(name)
        check_rails(asset)
        if "--context" not in arguments:
            export_fbx(asset, str(EXPORT))
        if "--preview" in arguments:
            preview.render_previews(asset, str(PREVIEWS))
    if "--context" in arguments:
        render_context()


def render_context():
    PREVIEWS.mkdir(parents=True, exist_ok=True)
    reset_scene()
    render_repeats(build_bay())
    reset_scene()
    render_gate()


if __name__ == "__main__":
    main()
