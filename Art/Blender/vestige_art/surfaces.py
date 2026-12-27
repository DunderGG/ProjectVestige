# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Worn surfaces for a detailed model, and baking them into one texture set.

Each surface (painted plate, bare metal, leather, cloth, glass) is a Blender node graph: noise decides where
paint has chipped, edges wear first, dirt gathers in corners and runs down. The graphs follow the model's own
shape, so nothing is painted by hand and a changed model gets matching wear by running its script again. No photo
or other source image is used.

bake() unwraps the model, turns the graphs into three textures and leaves the model with one textured material
(plus any slots that stay as they are, such as eyes that glow). The textures, for a mesh SM_Hob:
    T_Hob_BaseColor   sRGB
    T_Hob_ARM         red: ambient occlusion, green: roughness, blue: metallic. Linear
    T_Hob_Normal      tangent space, green down as Unreal expects (DirectX). Linear
"""

import bmesh
import bpy
import numpy as np
from mathutils import Vector

from .palette import hex_to_linear
from .plates import BOLT_ISLAND

# Paint and cloth: the colour. Everything else about a surface is in its function below.
CREAM, OLIVE, SLATE, ORANGE = "D8C6A2", "5C6B47", "4A545C", "94502A"
RUST_DARK, RUST_LIGHT, GRIME = "2E1D14", "7C4522", "3A2A1C"

DEEP = 0.0006   # m, how far a chip lies under the paint: more than real paint, so it shows from a few metres


class Graph:
    """A thin layer over a material's node tree, so a surface reads as formulas. Values are sockets or numbers."""

    def __init__(self, material):
        self.tree = material.node_tree
        self.tree.nodes.clear()
        self.place = self.node("ShaderNodeTexCoord").outputs["Object"]

    def node(self, kind, inputs=None, **settings):
        node = self.tree.nodes.new(kind)
        for name, value in settings.items():
            setattr(node, name, value)
        for name, value in (inputs or {}).items():
            self.feed(node.inputs[name], value)
        return node

    def feed(self, socket, value):
        if isinstance(value, bpy.types.NodeSocket):
            self.tree.links.new(value, socket)
        else:
            socket.default_value = value

    def math(self, operation, a, b=0.0, c=0.0, clamp=False):
        node = self.node("ShaderNodeMath", {0: a, 1: b, 2: c}, operation=operation)
        node.use_clamp = clamp
        return node.outputs[0]

    def add(self, *values):
        total = values[0]
        for value in values[1:]:
            total = self.math("ADD", total, value)
        return total

    def mul(self, a, b):
        return self.math("MULTIPLY", a, b)

    def less(self, value):
        return self.math("SUBTRACT", 1.0, value)

    def either(self, a, b):
        return self.math("MAXIMUM", a, b)

    def step(self, value, at, width=0.03):
        """0 below `at`, 1 above, with a soft edge `width` wide."""
        return self.node("ShaderNodeMapRange", {"Value": value, "From Min": at - width / 2, "From Max": at + width / 2},
                         interpolation_type="SMOOTHSTEP").outputs[0]

    def span(self, value, low, high, to_low=0.0, to_high=1.0):
        return self.node("ShaderNodeMapRange", {"Value": value, "From Min": low, "From Max": high, "To Min": to_low,
                                                "To Max": to_high}).outputs[0]

    def colour(self, value):
        return (*hex_to_linear(value), 1.0) if isinstance(value, str) else value

    def mix(self, share, a, b, blend="MIX"):
        node = self.node("ShaderNodeMix", data_type="RGBA", blend_type=blend, clamp_factor=True)
        sockets = {s.identifier: s for s in node.inputs}
        self.feed(sockets["Factor_Float"], share)
        self.feed(sockets["A_Color"], self.colour(a))
        self.feed(sockets["B_Color"], self.colour(b))
        return next(s for s in node.outputs if s.identifier == "Result_Color")

    def noise(self, scale, detail=4.0, stretch=None, roughness=0.55, offset=0.0):
        """Between 0 and 1, mostly 0.3 to 0.7. scale is features per metre."""
        place = self.node("ShaderNodeMapping", {"Vector": self.place, "Location": (offset, offset * 0.7, -offset),
                                                "Scale": stretch or (1, 1, 1)}).outputs[0]
        return self.node("ShaderNodeTexNoise", {"Vector": place, "Scale": scale, "Detail": detail,
                                                "Roughness": roughness}).outputs[0]

    def value(self, name):
        return self.node("ShaderNodeAttribute", attribute_name=name).outputs["Fac"]

    def part(self, vector, axis):
        return self.node("ShaderNodeSeparateXYZ", {0: vector}).outputs[axis]


class Look:
    """The masks every surface uses."""

    # Where the model gets dusty: the axis (0 X, 1 Y, 2 Z), and in metres where the dust starts and is thickest.
    # The default is something that stands on the ground; a held tool's script sets its own.
    dusty = (2, 0.32, 0.0)

    def __init__(self, material):
        g = self.g = Graph(material)
        flat = g.node("ShaderNodeNewGeometry").outputs["True Normal"]
        self.round = g.node("ShaderNodeBevel", {"Radius": 0.0045}, samples=6).outputs[0]
        bent = g.node("ShaderNodeVectorMath", {0: flat, 1: self.round}, operation="DOT_PRODUCT").outputs["Value"]
        near = g.node("ShaderNodeAmbientOcclusion", {"Distance": 0.03}, samples=6).outputs["AO"]
        self.wide = g.node("ShaderNodeAmbientOcclusion", {"Distance": 0.12}, samples=8).outputs["AO"]
        self.cavity = g.span(near, 0.75, 0.25)
        self.edge = g.mul(g.span(bent, 0.985, 0.86), g.less(self.cavity))
        self.big, self.mid, self.fine = g.noise(9), g.noise(38, 5.0), g.noise(150, 4.0)
        self.streak = g.noise(1.0, 4.0, stretch=(70, 70, 7))
        axis, clean, dustiest = self.dusty
        self.low = g.span(g.part(g.place, axis), clean, dustiest)     # 1 where it is dustiest

    def finish(self, colour, roughness, metallic, height):
        """Dirt over everything, then the four results bake() reads."""
        g = self.g
        dirt = g.math("ADD", g.mul(self.cavity, 0.75), g.mul(g.span(self.streak, 0.50, 0.72), 0.42), clamp=True)
        dirt = g.math("ADD", dirt, g.mul(self.low, g.span(self.mid, 0.35, 0.65, 0.15, 0.55)), clamp=True)
        ground = g.mix(self.low, GRIME, "6E573C")
        tone = g.add(1.0, g.value("tone"), g.span(self.big, 0.3, 0.7, -0.10, 0.10))
        colour = g.node("ShaderNodeHueSaturation", {"Color": colour, "Value": tone}).outputs[0]
        self.colour = g.mix(g.mul(dirt, 0.80), colour, ground)
        self.roughness = g.math("ADD", roughness, g.mul(dirt, 0.25), clamp=True)
        self.metallic = g.mul(metallic, g.less(g.mul(dirt, 0.8)))
        self.normal = g.node("ShaderNodeBump", {"Height": height, "Distance": 1.0, "Strength": 1.0, "Normal": self.round}).outputs[0]
        return self


def rust(look):
    g = look.g
    return g.mix(g.span(g.noise(60, 5.0, offset=3.0), 0.42, 0.64), RUST_DARK, RUST_LIGHT)


def paint(material, first, second=OLIVE, wear=0.0):
    """Painted plate. The second paint covers it where the `second` attribute says, with a flaked border. Paint chips
    off along edges, in scattered spots and round the border, down to rusty metal. wear: more or less of it."""
    look = Look(material)
    g = look.g
    rough = g.add(g.mul(g.add(look.mid, -0.5), 0.9), g.mul(g.add(look.fine, -0.5), 0.45))
    cover = g.step(g.add(g.value("second"), g.mul(rough, 1.1), g.mul(g.add(look.big, -0.5), 0.9)), 0.5, 0.02)
    border = g.math("SUBTRACT", 1.0, g.math("ABSOLUTE", g.add(g.mul(g.value("second"), 5.0), -2.5)), clamp=True)
    spots = g.span(g.noise(34, 3.0, offset=7.0), 0.58, 0.70)
    worn = g.add(g.mul(look.edge, 0.74), rough, g.mul(spots, 0.46), g.mul(border, 0.12), g.mul(g.add(look.big, -0.5), 0.9), wear)
    chip, deep = g.step(worn, 0.34, 0.03), g.step(worn, 0.39, 0.05)
    colour = g.mix(cover, first, second)
    colour = g.mix(g.mul(g.span(g.add(look.mid, g.mul(look.big, 0.7)), 0.82, 1.10), 0.30), colour, "8C6A45")       # stains in the paint
    colour = g.mix(g.span(worn, 0.02, 0.34, 0.0, 0.50), colour, "7B5B39")              # rust bleeding out from a chip
    colour = g.mix(g.step(worn, 0.30, 0.04), colour, g.mix(0.50, colour, "F2E6C8"))    # and paint rubbed thin at its rim
    colour = g.mix(chip, colour, RUST_LIGHT)
    colour = g.mix(deep, colour, rust(look))
    height = g.add(g.mul(chip, -DEEP), g.mul(cover, 0.0002), g.mul(look.big, 0.0016), g.mul(g.mul(look.fine, deep), 0.0008),
                   g.mul(look.fine, 0.00010))
    roughness = g.add(g.span(look.mid, 0.3, 0.7, 0.42, 0.60), g.mul(chip, 0.28))
    return look.finish(colour, roughness, g.mul(chip, 0.35), height)


def metal(material, base, light, shine=0.40, rusty=0.0):
    """Bare metal, brighter where it is rubbed, with rust taking hold in patches."""
    look = Look(material)
    g = look.g
    spread = g.step(g.add(look.mid, g.mul(look.big, 0.5), g.mul(look.edge, -0.1), rusty), 0.98, 0.16)
    colour = g.mix(g.math("ADD", g.mul(look.edge, 0.9), g.span(look.fine, 0.5, 0.75, 0.0, 0.3), clamp=True), base, light)
    colour = g.mix(g.mul(spread, 0.85), colour, rust(look))
    roughness = g.add(g.span(look.fine, 0.3, 0.7, shine - 0.08, shine + 0.12), g.mul(spread, 0.35))
    height = g.add(g.mul(look.fine, 0.00015), g.mul(g.mul(look.fine, spread), 0.0006), g.mul(look.mid, 0.0006))
    return look.finish(colour, roughness, g.less(g.mul(spread, 0.8)), height)


def seam(look):
    """Rows of stitches near a sheet's edges, 1 on the thread."""
    g = look.g
    node = g.node("ShaderNodeAttribute", attribute_name="sheet")
    split = g.node("ShaderNodeSeparateColor", {0: node.outputs["Color"]}).outputs
    side, end, down, across = split[0], split[1], split[2], node.outputs["Alpha"]

    def row(distance, run):
        near = g.less(g.step(g.math("ABSOLUTE", g.add(distance, -0.010)), 0.0012, 0.0008))
        return g.mul(near, g.step(g.math("FRACT", g.math("DIVIDE", run, 0.0085)), 0.35, 0.1))
    on_sheet = g.step(g.add(side, end), 0.0005, 0.0004)
    return g.mul(on_sheet, g.either(row(side, down), row(end, across)))


def leather(material, base, light):
    look = Look(material)
    g = look.g
    grain = g.node("ShaderNodeTexVoronoi", {"Vector": g.place, "Scale": 260.0}).outputs[0]
    rubbed = g.math("ADD", g.mul(look.edge, 0.75), g.span(g.add(look.mid, g.mul(look.big, 0.4)), 0.70, 1.00, 0.0, 0.40), clamp=True)
    thread = seam(look)
    colour = g.mix(rubbed, base, light)
    colour = g.mix(g.mul(g.span(look.big, 0.5, 0.3), 0.35), colour, "1F1610")
    colour = g.mix(thread, colour, "A98B5D")
    height = g.add(g.mul(grain, 0.00035), g.mul(look.mid, 0.0022), g.mul(thread, 0.0007))
    return look.finish(colour, g.span(look.fine, 0.3, 0.7, 0.66, 0.86), 0.0, height)


def cloth(material, base, light, stain):
    """Coarse woven cloth, faded and stained, darker toward the hem."""
    look = Look(material)
    g = look.g
    threads = g.either(g.noise(1.0, 2.0, stretch=(420, 420, 60)), g.noise(1.0, 2.0, stretch=(60, 60, 420), offset=2.0))
    colour = g.mix(g.span(threads, 0.38, 0.72), base, light)
    colour = g.mix(g.span(g.add(look.big, g.mul(look.mid, 0.6)), 0.78, 1.02, 0.0, 0.65), colour, stain)
    thread = seam(look)
    colour = g.mix(g.mul(thread, 0.7), colour, light)
    height = g.add(g.mul(threads, 0.0014), g.mul(thread, 0.0005), g.mul(look.mid, 0.0016))
    return look.finish(colour, 0.92, 0.0, height)


def glass(material):
    """The dark face: smooth, with wiped dust that shows only where light catches it."""
    look = Look(material)
    g = look.g
    dust = g.span(g.add(look.big, g.mul(look.mid, 0.5)), 0.62, 0.95)
    look.finish(g.mix(g.mul(dust, 0.10), "0B0E10", "6B6250"), g.span(dust, 0.0, 1.0, 0.14, 0.38), 0.0, g.mul(look.big, 0.0002))
    return look


def rubber(material, base):
    look = Look(material)
    g = look.g
    return look.finish(g.mix(g.mul(look.edge, 0.6), base, "57504A"), g.span(look.fine, 0.3, 0.7, 0.60, 0.80), 0.0, g.mul(look.fine, 0.0002))


SURFACES = {
    "Cream": lambda m: paint(m, CREAM),
    "Slate": lambda m: paint(m, SLATE, wear=-0.02),
    "Orange": lambda m: paint(m, ORANGE, CREAM, wear=0.05),
    "Olive": lambda m: paint(m, OLIVE, CREAM),
    "Metal": lambda m: metal(m, "2B2A2A", "8C857B"),
    "Bronze": lambda m: metal(m, "6B4A2A", "C08A50", 0.36),
    "Bolt": lambda m: metal(m, "33261C", "8A7255", 0.50, rusty=0.12),
    "Leather": lambda m: leather(m, "4A382A", "8A6C4C"),
    "Rag": lambda m: cloth(m, "8E754F", "B99C6C", "5C4527"),
    "Drape": lambda m: cloth(m, "4B5355", "6F7878", "54452F"),
    "Glass": glass,
    "Rubber": lambda m: rubber(m, "1D1B1A"),
}


class Surfaces:
    """The model's slots while it is built: names from SURFACES first, then materials that are kept as slots of their
    own. surfaces["Cream"] is the index to give a face."""

    def __init__(self, names, kept=()):
        self.names, self.kept = list(names), list(kept)
        self.looks, self.materials = {}, []
        for name in self.names:
            material = _material("Surface_" + name)
            self.looks[material.name] = SURFACES[name](material)
            self.materials.append(material)
        self.materials += self.kept

    def __getitem__(self, name):
        if name in self.names:
            return self.names.index(name)
        return len(self.names) + [m.name for m in self.kept].index(name)


def _material(name):
    material = bpy.data.materials.new(name)
    if bpy.app.version < (5, 0, 0):
        material.use_nodes = True
    return material


# ---------------------------------------------------------------------------
# The texture set

def unwrap(obj, gap):
    """Gives every face its place in the texture, without overlaps (the bolts share one). Parts that plates.py laid out
    keep their layout, the rest is unfolded here. A piece's share follows its size and its `detail`."""
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    mesh = obj.data
    islands = np.zeros(len(mesh.polygons), dtype=np.int32)
    mesh.attributes["island"].data.foreach_get("value", islands)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="DESELECT")
    bpy.ops.object.mode_set(mode="OBJECT")
    mesh.polygons.foreach_set("select", islands == 0)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=0.0, area_weight=0.6, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    _spread_islands(obj)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.pack_islands(rotate=True, scale=True, margin_method="FRACTION", margin=gap, shape_method="CONCAVE", merge_overlap=True)
    bpy.ops.object.mode_set(mode="OBJECT")


def _spread_islands(obj):
    """Scales every island to its true size times its `detail` and puts it on a wide grid, so that packing keeps the
    sizes and joins only the islands that share a number."""
    mesh = obj.data
    bm = bmesh.new()
    bm.from_mesh(mesh)
    uv, detail, number = bm.loops.layers.uv.active, bm.faces.layers.float["detail"], bm.faces.layers.int["island"]
    seen, spots = set(), {}
    for start in bm.faces:
        if start in seen:
            continue
        island, stack = [], [start]
        seen.add(start)
        while stack:
            face = stack.pop()
            island.append(face)
            for loop in face.loops:
                for other in loop.edge.link_loops:
                    if other.face not in seen and other.face[number] == face[number] \
                            and (other[uv].uv - loop.link_loop_next[uv].uv).length < 1e-6 \
                            and (other.link_loop_next[uv].uv - loop[uv].uv).length < 1e-6:
                        seen.add(other.face)
                        stack.append(other.face)
        flat = sum(_uv_area(f, uv) for f in island)
        share = sum(f.calc_area() * f[detail] ** 2 for f in island)
        scale = (share / max(flat, 1e-12)) ** 0.5
        shared = island[0][number] == BOLT_ISLAND
        spot = spots.setdefault("shared" if shared else len(spots), len(spots))
        corner = Vector((spot % 32, spot // 32)) * 1.5
        points = [loop[uv].uv for f in island for loop in f.loops]
        low = Vector((min(p.x for p in points), min(p.y for p in points)))
        for face in island:
            for loop in face.loops:
                loop[uv].uv = corner + (loop[uv].uv - low) * scale
    bm.to_mesh(mesh)
    bm.free()


def _uv_area(face, uv):
    points = [loop[uv].uv for loop in face.loops]
    return abs(sum(a.x * b.y - b.x * a.y for a, b in zip(points, points[1:] + points[:1]))) / 2


def bake(obj, surfaces, name, size=2048, samples=16):
    """Gives obj its UV map and one material, MI_<name>, with three baked textures; the kept slots follow it. Returns
    the textures, {name: picture}; run() writes them once the asset has passed its checks."""
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = samples
    scene.cycles.use_denoising = False
    unwrap(obj, 4.0 / size)
    # The margin fills all of the empty space with the nearest colour: black there would darken the small mips.
    pictures = {}
    for kind in ("BaseColor", "ARM", "Normal"):
        image = bpy.data.images.new("Bake", size, size, float_buffer=True)
        image.colorspace_settings.name = "Non-Color"
        for material in surfaces.materials:
            _show(material, surfaces.looks.get(material.name), kind, image)
        bpy.ops.object.bake(type="NORMAL" if kind == "Normal" else "EMIT", margin=size, margin_type="EXTEND",
                            normal_space="TANGENT", normal_r="POS_X", normal_g="NEG_Y", normal_b="POS_Z", use_clear=True)
        pictures[kind] = _picture(image, f"T_{name}_{kind}", srgb=kind == "BaseColor")
        bpy.data.images.remove(image)
        print(f"[bake] {pictures[kind].name}, {size} x {size}")
    _use_textures(obj, surfaces, name, pictures)
    return {picture.name: picture for picture in pictures.values()}


def _show(material, look, kind, image):
    """Wires the material up to give one texture's values, and points the bake at the image."""
    tree = material.node_tree
    for old in [n for n in tree.nodes if n.label == "bake"]:
        tree.nodes.remove(old)
    target = tree.nodes.new("ShaderNodeTexImage")
    target.image, target.label = image, "bake"
    tree.nodes.active = target
    if look is None:
        return
    g = look.g
    output = g.node("ShaderNodeOutputMaterial", label="bake")
    if kind == "Normal":
        shader = g.node("ShaderNodeBsdfDiffuse", {"Normal": look.normal}, label="bake")
    else:
        value = look.colour
        if kind == "ARM":
            value = g.node("ShaderNodeCombineColor", {0: look.wide, 1: look.roughness, 2: look.metallic}, label="bake").outputs[0]
        shader = g.node("ShaderNodeEmission", {"Color": value}, label="bake")
    tree.links.new(shader.outputs[0], output.inputs["Surface"])
    output.is_active_output = True


def _picture(image, name, srgb):
    """The baked values as an 8-bit picture."""
    size = image.size[0]
    pixels = np.empty(size * size * 4, dtype=np.float32)
    image.pixels.foreach_get(pixels)
    pixels = np.clip(pixels, 0.0, 1.0).reshape(-1, 4)
    pixels[:, 3] = 1.0
    if srgb:
        colour = pixels[:, :3]
        pixels[:, :3] = np.where(colour <= 0.0031308, colour * 12.92, 1.055 * np.power(colour, 1 / 2.4) - 0.055)
    picture = bpy.data.images.new(name, size, size, alpha=False)
    picture.colorspace_settings.name = "sRGB" if srgb else "Non-Color"
    picture.pixels.foreach_set(pixels.ravel())
    picture.update()
    return picture


def textured_material(name, images):
    """The material the game will have: the three textures and nothing else. For previews and for the slot's name."""
    material = _material(name)
    g = Graph(material)
    colour = g.node("ShaderNodeTexImage", image=images["BaseColor"]).outputs[0]
    arm = g.node("ShaderNodeSeparateColor", {0: g.node("ShaderNodeTexImage", image=images["ARM"]).outputs[0]}).outputs
    bent = g.node("ShaderNodeSeparateColor", {0: g.node("ShaderNodeTexImage", image=images["Normal"]).outputs[0]}).outputs
    upward = g.node("ShaderNodeCombineColor", {0: bent[0], 1: g.less(bent[1]), 2: bent[2]}).outputs[0]   # green up, as Blender expects
    normal = g.node("ShaderNodeNormalMap", {"Color": upward}).outputs[0]
    shader = g.node("ShaderNodeBsdfPrincipled", {"Base Color": colour, "Roughness": arm[1], "Metallic": arm[2], "Normal": normal})
    output = g.node("ShaderNodeOutputMaterial")
    g.tree.links.new(shader.outputs[0], output.inputs["Surface"])
    return material


def _use_textures(obj, surfaces, name, images):
    baked = len(surfaces.names)
    slots = [max(0, p.material_index - baked + 1) for p in obj.data.polygons]
    obj.data.materials.clear()
    for material in [textured_material("MI_" + name, images), *surfaces.kept]:
        obj.data.materials.append(material)
    obj.data.polygons.foreach_set("material_index", slots)
    for attribute in ("second", "tone", "sheet", "detail", "island"):
        found = obj.data.attributes.get(attribute)
        if found:
            obj.data.attributes.remove(found)
    obj.data.update()
