# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""ART-005. Build the spring from the measured farm study, without touching the map.

blender --background --factory-startup --python-exit-code 1 --python Art/Blender/make_dirty_spring.py
Standard --check-only, --save-blend, --export-dir and --preview-dir options after --.
Metres. The open shore is Blender -Y (Unreal +Y after import), with the high rock on +X.
Import linear vertex colours (Replace). The three Blender node graphs are previews, not
Unreal shaders. The submerged drain is in the bed, under a single unbroken water plane.
"""

import math
import os
import random
import sys
from math import cos, sin, tau

import bmesh
import bpy
from mathutils import Vector

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from vestige_art import cli, export, geometry as geo, materials, preview, validate
from vestige_art.palette import hex_to_linear
from vestige_art.run import reset_scene

NAME = "SM_DirtySpring"
STONE, POOL, FLOW = range(3)
WATER = 0.19
SEED = 805
GRANITE = ("968577", "82786D", "A28F7C", "756E68", "AB9880")
MOSS = ("535A32", "596732", "71763B", "687039")
REASON = ("A single 4 x 3 m landmark with visible strata, ground cover, two falls and "
          "a submerged drain, bounded by the 10k building budget.")


def shader(label, tint, roughness, frequency, relief):
    """Object-space grain keeps the blend editable without any external texture files."""
    mat = materials.make_material("MI_Spring_" + label, tint, roughness)
    tree = mat.node_tree
    bsdf = tree.nodes["Principled BSDF"]
    colour = tree.nodes.new("ShaderNodeVertexColor")
    colour.layer_name = "Col"
    colour.location = (-810, 420)
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = frequency
    noise.inputs["Detail"].default_value = 5.0
    noise.inputs["Roughness"].default_value = .73
    noise.location = (-820, 30)
    coords = tree.nodes.new("ShaderNodeTexCoord")
    coords.location = (-1060, 0)
    tree.links.new(coords.outputs["Object"], noise.inputs["Vector"])
    bump = tree.nodes.new("ShaderNodeBump")
    bump.location = (-340, -80)
    bump.inputs["Strength"].default_value = .42
    bump.inputs["Distance"].default_value = relief
    tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    mix = tree.nodes.new("ShaderNodeMixRGB")
    mix.location = (-350, 370)
    mix.blend_type = "OVERLAY"
    mix.inputs[0].default_value = .94
    tree.links.new(colour.outputs["Color"], mix.inputs[1])
    tree.links.new(noise.outputs["Fac"], mix.inputs[2])
    tree.links.new(mix.outputs[0], bsdf.inputs["Base Color"])
    if label == "Pool":
        # Tint the transmitted light so dark cracks stay dark below the surface.
        clear = tree.nodes.new("ShaderNodeBsdfTransparent")
        clear.location = (210, -160)
        clear.inputs[0].default_value = (.78, .19, .32, 1)
        blend = tree.nodes.new("ShaderNodeMixShader")
        blend.location = (450, 160)
        blend.inputs[0].default_value = .72
        tree.links.new(bsdf.outputs[0], blend.inputs[1])
        tree.links.new(clear.outputs[0], blend.inputs[2])
        output = tree.nodes["Material Output"]
        output.location = (700, 160)
        tree.links.new(blend.outputs[0], output.inputs[0])
        mat.surface_render_method = "BLENDED"
    if label != "Granite":
        tree.links.new(colour.outputs["Color"], bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = .07 if label == "Pool" else .19
    return mat


class Slots:
    def __init__(self):
        self.materials = [shader("Granite", "998673", .84, 19, .013),
                          shader("Pool", "D63A9C", .27, 5, .012),
                          shader("Flow", "B62763", .24, 14, .007)]


class Spring:
    def __init__(self):
        self.bm = bmesh.new()
        self.colour = self.bm.verts.layers.float_color.new("Col")
        self.rng = random.Random(SEED)

    def point(self, x, y, z, tint, light=1):
        v = self.bm.verts.new((x, y, z))
        v[self.colour] = (*[min(1., c * light) for c in hex_to_linear(tint)], 1.)
        return v

    def face(self, verts, slot=STONE):
        self.bm.faces.new(verts).material_index = slot

    def strip(self, a, b, slot=STONE, close=True):
        for i in range(len(a) - (not close)):
            j = (i + 1) % len(a)
            self.face((a[i], a[j], b[j], b[i]), slot)

    def rock(self, x, y, width, depth, top, base=0., tint=None, tilt=.12, moss=False, n=9,
             slope=0., flat=False):
        """Broken planes from an irregular elliptical footprint, a shoulder and a sloping cap."""
        rng = self.rng
        colour = tint or rng.choice(GRANITE)
        outline = []
        phase = rng.random()
        for i in range(n):
            angle = tau * (i + phase + rng.uniform(-.13, .13)) / n
            r = rng.uniform(.86, 1.08)
            outline.append((r * cos(angle), r * sin(angle)))
        # Preserve the measured envelope while varying the side slopes.
        xs, ys = zip(*outline)
        lean = rng.uniform(-.28, .28)
        cap = rng.uniform(.49, .77)
        if flat:
            cap = .94
        rings = []
        for k, scale in enumerate((.87, 1., cap)):
            ring = []
            for u, v in outline:
                a = ((u-min(xs))/(max(xs)-min(xs)) - .5)
                b = ((v-min(ys))/(max(ys)-min(ys)) - .5)
                dx = a*scale + (1-scale)*lean
                dy = b*scale + (1-scale)*.14
                t = (0., rng.uniform(.42, .72), 1-abs(tilt)*.5+tilt*a)[k]
                shade = (.42, .84, 1.06)[k] * rng.uniform(.82, 1.16)
                z = base+(top-base)*t + slope*dx*width
                pigment = MOSS[0] if moss and k == 2 and b > -.24 else colour
                ring.append(self.point(x+width*dx, y+depth*dy, z, pigment, shade))
            if rings:
                self.strip(rings[-1], ring)
            rings.append(ring)
        self.face(reversed(rings[0]))
        self.face(rings[2])
        if moss:
            # Small overlapping mats on the high, damp edge of the cap.
            for i in range(7):
                dx, dy = rng.uniform(-.17, .17), rng.uniform(-.045, .18)
                h = top - (top-base)*(abs(tilt)*.5-tilt*(dx-(1-cap)*lean)/cap)
                self.rock(x+width*dx, y+depth*dy, width*rng.uniform(.13, .25), depth*.24,
                          h+.008, h-.028, rng.choice(MOSS), .07, n=6,
                          slope=tilt*(top-base)/(width*cap))

    def basin(self):
        """Radial bands grow from a pinched fault into the shoals, lip and outer skirt."""
        rng = self.rng
        sections = 64
        bands = [[] for _ in range(8)]
        water = []
        for i in range(sections):
            a = tau*i/sections
            u, v = cos(a), sin(a)
            px, py = 1.84*u, 1.225*v-.15
            fx = -.385+.27*u
            fy = -.53+.055*u-.035*abs(u)+.047*v*rng.uniform(.7, 1.4)
            h = rng.uniform(.21, .26) if v > -.65 else rng.uniform(.196, .215)
            rim = rng.uniform(.951, .996)
            skirt = .97+.03*abs(cos(12*a))
            points = ((fx, fy, .007, "140D18"), (fx, fy, .108+rng.uniform(-.01, .01), "2C1528"),
                      (fx+.061*u, fy+.057*v, .113, "AE8073"),
                      (px*.58, py*.58-.10, .086, "795C56"),
                      (px*.82, py*.82-.03, .133, "A67C67"),
                      (px*rim, py*rim, h, "907058"),
                      (1.86*u, 1.24*v-.15, .192+.016*abs(sin(9*a)), "776043"),
                      (1.96*u*skirt, 1.339*v*skirt-.15, 0, "554334"))
            for ring, (x, y, z, tint) in zip(bands, points):
                ring.append(self.point(x, y, z, tint, rng.uniform(.65, 1.2)))
            water.append(self.point(px, py, WATER, "98184E"))
        self.face(bands[0])
        for a, b in zip(bands, bands[1:]):
            self.strip(b, a)
        self.face(water, POOL)


    def banks(self):
        # The inlet backing, the dry bridge and the two shoulders.
        self.rock(.09, 1.275, 1.62, .4114, .87, tint="332833", tilt=.04)
        self.rock(.09, 1.07, 1.41, .54, 1.115, .788, "97816B", .23, True)
        self.rock(-.89, .88, 1.23, .95, 1.083, tilt=.36, moss=True)
        self.rock(1.01, .87, 1.04, 1.04, 1.4303, tilt=-.42, moss=True)
        self.rock(-1.38, .59, .77, .87, .59, tilt=.3, moss=True)
        self.rock(1.47, .47, .69, .81, .76, tilt=-.3, moss=True)
        self.rock(-1.69, .01, .5664, .88, .37, tilt=.27, moss=True)
        self.rock(1.625, -.08, .6748, .83, .465, tilt=-.27, moss=True)
        self.rock(.09, .87, 1.11, .54, .445, tint="665055", tilt=.06)
        self.rock(.11, .56, .83, .38, .317, tint="755655", tilt=-.08)
        for side in (-1, 1):
            self.rock(1.58*side, -.58, .55, .63, .34, tilt=.2)
            self.rock(1.20*side, -.90, .77, .48, .29, tilt=.17)
            self.rock(.81*side, -1.14, .44, .36, .24, tilt=-.15)
            self.rock(.15+.40*side, .47, .36, .36, .385, tint="664E43")
        # Flat lip on the field side, with the wider hand contact left of centre.
        self.rock(-.33, -1.25, .90, .38, .2194, tint="BD9C7D", tilt=.035, flat=True)
        self.rock(.45, -1.27, .64, .32, .2448, tint="A68D72", tilt=.11, flat=True)

    def blades(self, x, y, z, height):
        rng = self.rng
        for i in range(12):
            a = tau*i/12 + rng.uniform(-.17, .17)
            dx, dy = cos(a), sin(a)
            lean = height*rng.uniform(.25, .76)
            h = height*rng.uniform(.47, 1.12)
            foot = Vector((x+.036*dx, y+.036*dy, z))
            width = Vector((dy, -dx, 0))*rng.uniform(.007, .015)
            tip = foot + Vector((lean*dx, lean*dy, h))
            mid = foot + Vector((lean*dx*.24, lean*dy*.24, h*.61))
            light = rng.choice(("C5AB55", "CCA052", "C5BB70", "A6A64D"))
            foot.z = 0.
            a, b = [self.point(*p, "57552D") for p in (foot-width, foot+width)]
            c, d = [self.point(*p, light, .72) for p in (mid-width*.74, mid+width*.74)]
            self.face((a, b, d, c))
            self.face((c, d, self.point(*tip, light)))

    def details(self):
        rng = self.rng
        for cx, cy, h, spread in ((-1.42,.77,.27,.12), (1.45,.64,.27,.12), (-1.63,-.43,.2,.13),
                                  (.70,-1.16,.11,.08), (-1.12,-.93,.16,.12), (1.33,-.77,.16,.09),
                                  (-.58,.65,.25,.13), (.61,.53,.26,.1)):
            for i in range(3):
                self.blades(cx+rng.uniform(-spread, spread), cy+rng.uniform(-spread, spread), h-.06, h+.085)
        for i in range(102):
            a = rng.uniform(-3.6, .5)
            r = rng.uniform(.72, .99)
            x, y = 1.84*r*cos(a), 1.225*r*sin(a)-.15
            size = rng.uniform(.044, .154)
            base = .095 + .32*(r-.72)
            self.rock(x, y, size, size*.79, base+size*.46, 0.,
                      rng.choice(("BDA38B", "A7826C", "7B6755", "745757", "DBC69A")), n=5)

    def cascade(self):
        # Flow over each step in one connected skin. The lip rolls over before the drop.
        stations = ((1.19,.695,.20), (.94,.695,.23), (.87,.656,.24), (.82,.456,.29),
                    (.67,.454,.31), (.59,.440,.34), (.55,.329,.36), (.41,.328,.38),
                    (.35,.301,.402), (.30,.194,.46), (.22,.191,.50))
        last = None
        for i, (y, z, width) in enumerate(stations):
            row = []
            for j in range(13):
                x = .15+width*(j/12-.5)+.011*sin(i*.7)
                colour = "F77790" if j in (1, 5, 11) or i in (3, 6, 9) else "B62763"
                row.append(self.point(x, y+.008*sin(j*4), z+.003*sin(j*5), colour))
            if last:
                self.strip(row, last, FLOW, close=False)
            last = row
        # Broken highlights, not extra transparent sheets.
        for r in (.19, .29, .455):
            for start, span in ((3.42, .94), (4.66, 1.34)):
                prev = None
                for j in range(17):
                    t = start+span*j/16
                    inner = r+.005*cos(11*t)
                    outer = inner+.002+.011*sin(math.pi*j/16)
                    row = [self.point(.15+cos(t)*s*1.35, .19+sin(t)*s*.78, .193, "FFBDCA")
                           for s in (inner, outer)]
                    if prev:
                        self.strip(prev, row, FLOW, close=False)
                    prev = row


def build():
    spring = Spring()
    spring.basin()
    spring.banks()
    spring.details()
    spring.cascade()
    asset = geo.finish_object(NAME, spring.bm, Slots(), shade="angle", angle=31.)
    # Low polygonal barrier round the rim, then a second hull over the outcrop.
    bank = [(-1.95, .18), (-1.73, -.76), (-1.32, -1.10), (-.68, -1.43),
            (.68, -1.43), (1.32, -1.10), (1.73, -.76), (1.95, .18),
            (1.64, .91), (1.08, 1.34), (.7, 1.46), (-.7, 1.46), (-1.56, 1.19)]
    geo.add_collision_hull(asset, [(x, y, z) for x, y in bank for z in (0., .54)])
    geo.add_collision_hull(asset, [(x, y, z) for x in (-1.36, 1.36) for y in (.48, 1.22)
                                   for z in (.54, 1.05+.12*x)])
    return asset


def main():
    args = cli.parse_args(NAME)
    reset_scene()
    asset = build()
    validate.validate_asset(asset, "prop", size=(3.9356, 2.9704, 1.4303), size_tol=.002,
                            budget_reason=REASON)
    if len(asset.main.data.polygons) >= 10000:
        raise ValueError("Exceeded the spring landmark triangle budget")
    if args.check_only:
        return
    # Match the linear vertex colour export in make_dead_grass.py, including the UCX hulls.
    os.makedirs(args.export_dir, exist_ok=True)
    path = os.path.join(args.export_dir, NAME + ".fbx")
    for obj in asset.objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = asset.main
    result = bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"MESH"}, apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="X", axis_up="Z", mesh_smooth_type=asset.smooth_type, use_mesh_modifiers=True,
        use_custom_props=False, colors_type="LINEAR", use_tspace=False, add_leaf_bones=False, bake_anim=False)
    if "FINISHED" not in result or not os.path.isfile(path):
        raise RuntimeError(f"FBX export failed: {result}")
    bpy.ops.object.select_all(action="DESELECT")
    if args.save_blend:
        export.save_blend(args.save_blend)
    if args.preview_dir:
        preview.render_previews(asset, args.preview_dir)


if __name__ == "__main__":
    main()
