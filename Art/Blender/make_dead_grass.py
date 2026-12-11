# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds SM_DeadGrass_Tuft and SM_DeadGrass_Stalks, the two meshes the Landscape's dead grass scatters
(Docs/Systems/30-Landscape.md, "Grass"), and exports Art/Export/SM_DeadGrass_Tuft.fbx and
Art/Export/SM_DeadGrass_Stalks.fbx.

Run (from the project folder; Blender 5.x):
    blender --background --python-exit-code 1 --python Art/Blender/make_dead_grass.py
The options are those of make_bed.py (--check-only, --export-dir, --save-blend, --preview-dir); with --save-blend
or --preview-dir the second mesh gets the same names with its asset name in front. EditorScripts/SetUpDeadGrass.py
imports the two FBXs and makes their material.

Both are small clumps of blades, each blade a thin bent strip of three triangles (a lower quad and a tip) that leans
away from the middle, so a clump reads from any side without a texture:
    SM_DeadGrass_Tuft    14 blades, 20 to 35 cm tall, a low round tuft: 42 triangles
    SM_DeadGrass_Stalks  8 blades, 40 to 60 cm tall, thinner and more upright, a few long stems: 24 triangles
Pivot at the middle of the base on the ground, metres, Z up. No collision (the farmer walks through grass), no UV map.
The one material slot is called M_DeadGrass, the Unreal material it becomes (the editor's material, not an instance).
Vertex colour (the only vertex colour in the project's meshes, written into the FBX here, not by vestige_art's
exporter): the red channel runs from 0 at the base to 1 at the tip, so the material can darken the foot of every blade.
Heights and leans come from a fixed seed: the same script gives the same meshes.
"""

import math
import os
import random
import sys

import bmesh
import bpy

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from vestige_art import cli, geometry as geo, preview, validate  # noqa: E402
from vestige_art.materials import make_material  # noqa: E402
from vestige_art.run import reset_scene  # noqa: E402

SEED = 20261211
MATERIAL_NAME = "M_DeadGrass"
# The Unreal material's colour: the same as the Landscape's DeadGrass layer, so the end of the grass doesn't show.
COLOUR_HEX = "7C7F5E"
ROUGHNESS = 0.9
# name: (blade count, height range m, base half-width m, lean at the tip m (away from the middle), start radius m)
VARIETIES = {
    "SM_DeadGrass_Tuft": (14, (0.20, 0.35), 0.038, (0.05, 0.12), 0.03),
    "SM_DeadGrass_Stalks": (8, (0.40, 0.60), 0.025, (0.04, 0.10), 0.02),
}
BEND_HEIGHT = 0.55  # the blade's middle joint, as a share of its height
BEND_LEAN = 0.35    # the joint's share of the tip's lean (the blade curves over towards its tip)
MIDDLE_WIDTH = 0.75 # the strip's width at the joint, against its base


class OneSlot:
    """What geometry.finish_object wants of its slots: the materials, in slot order."""

    def __init__(self, material):
        self.materials = [material]


def add_blade(bm, angle, base_radius, height, half_width, lean, mat):
    """A strip from the ground to a tip: base quad, joint quad, tip. Three triangles after triangulation."""
    outward = (math.cos(angle), math.sin(angle))
    side = (-outward[1], outward[0])
    joint = height * BEND_HEIGHT

    def point(radial, along_side, z):
        return (outward[0] * radial + side[0] * along_side, outward[1] * radial + side[1] * along_side, z)

    foot = base_radius
    verts = [
        bm.verts.new(point(foot, -half_width, 0.0)), bm.verts.new(point(foot, half_width, 0.0)),
        bm.verts.new(point(foot + lean * BEND_LEAN, -half_width * MIDDLE_WIDTH, joint)),
        bm.verts.new(point(foot + lean * BEND_LEAN, half_width * MIDDLE_WIDTH, joint)),
        bm.verts.new(point(foot + lean, 0.0, height)),
    ]
    # Counter-clockwise seen from outside (the blade's outer face); the material is two-sided.
    bm.faces.new((verts[0], verts[1], verts[3], verts[2])).material_index = mat
    bm.faces.new((verts[2], verts[3], verts[4])).material_index = mat


def build(name):
    count, (low, high), half_width, (lean_low, lean_high), base_radius = VARIETIES[name]
    rng = random.Random(SEED + count)
    material = make_material("MI_DeadGrass", COLOUR_HEX, ROUGHNESS)  # renamed M_DeadGrass after validation
    bm = bmesh.new()
    # Even spread of angles with a little jitter; the opposite blade of each pair shares height and lean, so the
    # clump's footprint is centred on the pivot.
    for pair in range(count // 2):
        angle = (pair + rng.uniform(-0.2, 0.2)) * (math.pi / (count // 2))
        height = rng.uniform(low, high)
        lean = rng.uniform(lean_low, lean_high)
        for turn in (0.0, math.pi):
            add_blade(bm, angle + turn, base_radius, height, half_width, lean, 0)
    asset = geo.finish_object(name, bm, OneSlot(material), shade="flat")
    add_vertex_colour(asset.main)
    return asset


def add_vertex_colour(obj):
    """Red from 0 at the base to 1 at the tip (height over the mesh's own height), one colour per vertex."""
    mesh = obj.data
    top = max(v.co.z for v in mesh.vertices)
    attribute = mesh.color_attributes.new(name="Col", type="FLOAT_COLOR", domain="POINT")
    for vertex in mesh.vertices:
        value = vertex.co.z / top
        attribute.data[vertex.index].color = (value, value, value, 1.0)


def export(asset, export_dir):
    """As vestige_art.export.export_fbx, but with the vertex colours written (linear)."""
    os.makedirs(export_dir, exist_ok=True)
    path = os.path.join(export_dir, asset.main.name + ".fbx")
    bpy.ops.object.select_all(action="DESELECT")
    asset.main.select_set(True)
    bpy.context.view_layer.objects.active = asset.main
    result = bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"MESH"}, apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="X", axis_up="Z", mesh_smooth_type=asset.smooth_type, use_mesh_modifiers=True,
        use_custom_props=False, colors_type="LINEAR", use_tspace=False, add_leaf_bones=False, bake_anim=False)
    bpy.ops.object.select_all(action="DESELECT")
    if "FINISHED" not in result or not os.path.isfile(path):
        raise RuntimeError(f"the FBX export did not finish: {result}")
    print(f"[export] wrote {path} ({os.path.getsize(path)} bytes)")


def main():
    args = cli.parse_args("SM_DeadGrass_Tuft")
    for name in VARIETIES:
        reset_scene()
        asset = build(name)
        # The framework wants every slot named MI_<Name> (an instance); this one is the master material M_DeadGrass.
        validate.validate_asset(asset, "prop", collision=False)
        asset.main.data.materials[0].name = MATERIAL_NAME
        if args.preview_dir:
            preview.render_previews(asset, os.path.join(args.preview_dir, name))
        if args.check_only:
            continue
        export(asset, args.export_dir)
        if args.save_blend:
            base, extension = os.path.splitext(args.save_blend)
            bpy.ops.wm.save_as_mainfile(filepath=f"{base}_{name}{extension}")
    print("[make_dead_grass] done")


if __name__ == "__main__":
    try:
        main()
    except Exception:  # noqa: BLE001 - a failed run must never look like a success
        import traceback
        traceback.print_exc()
        sys.exit(1)
