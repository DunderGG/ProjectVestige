# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds SM_Hoe, the farmer's hoe, and exports Art/Export/SM_Hoe.fbx with its textures, Art/Export/Hoe/T_Hoe_BaseColor.png,
T_Hoe_ARM.png and T_Hoe_Normal.png.

Run (from the project folder; Blender 5.0 is tested), under a minute on four cores:
    blender --background --python-exit-code 1 --python Art/Blender/make_hoe.py
It writes only those four files. The options (--check-only, --export-dir, --save-blend, --preview-dir) are the same as
for make_bed.py; see Docs/Setup.md, section 11. Afterwards run make_item_icons.py -- --item Hoe, which renders the
hotbar's icon from the exported mesh and textures.

An old hoe that has been kept going: a hand-worn wooden handle, cracked once and mended with a steel splint and two
bands, leather where the right hand holds it and cloth where the left one does, a brass ferrule, a forged neck, and a
wide blade with the watering can's teal paint left on its upper half and a bright edge. The blade and the handle are
a little larger than a real hoe's, so they read from the game camera.

It is held like the watering can: metres, the pivot where the right hand grips, the handle along +X (the front) and the
blade hanging to -Z, so the farmer Blueprint's one HeldTool offset holds both tools, the hoe level at the farmer's side.
SOCKET_Grip marks the pivot and SOCKET_LeftHand the middle of the cloth, for the left hand in the till animation.
No collision: a tool in the hand has none. The normals are weighted, so import them; don't recompute them.
"""

import math
import os
import sys

from mathutils import Matrix, Vector

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from vestige_art import geometry as geo  # noqa: E402
from vestige_art import surfaces  # noqa: E402
from vestige_art.palette import PALETTE  # noqa: E402
from vestige_art.plates import Part, along, circle, join, smooth_stations  # noqa: E402
from vestige_art.run import run  # noqa: E402

NAME = "SM_Hoe"
TEXTURE_SIZE = 512       # about 820 texels a metre, over three times what the game camera shows at 1080p
BAKE_SAMPLES = 16

FORWARD = Vector((1, 0, 0))
ACROSS = Vector((0, 1, 0))
SIDES = 12

# Along the handle, in metres from the right hand.
HANDLE_BACK, HANDLE_FRONT = -0.300, 0.800
RIGHT_WRAP = (-0.075, 0.075)
LEFT_WRAP = (0.320, 0.440)
LEFT_HAND = sum(LEFT_WRAP) / 2
UNDER = 0.022                               # the wood ends this far under a wrap, whose ends lean
MEND = (0.560, 0.700)                       # the splint over the crack

BLADE_TOP = Vector((1.004, 0.0, -0.034))    # the middle of the blade's upper rim
BLADE_ANGLE = 80.0                          # degrees between the blade and the handle
BLADE_DOWN = Vector((-math.cos(math.radians(BLADE_ANGLE)), 0.0, -math.sin(math.radians(BLADE_ANGLE))))
BLADE_OUT = ACROSS.cross(BLADE_DOWN) * -1.0  # away from the farmer
BLADE_HEIGHT = 0.155
# Down the blade: (distance from the top, half width, thickness).
BLADE_ROWS = ((0.000, 0.034, 0.0070), (0.006, 0.054, 0.0085), (0.018, 0.074, 0.0085), (0.036, 0.088, 0.0080),
              (0.075, 0.097, 0.0070), (0.115, 0.102, 0.0055), (0.142, 0.103, 0.0038), (BLADE_HEIGHT, 0.101, 0.0018))
BLADE_DISH = 0.010                          # m, how far the sides bend toward the farmer
# Across the blade, -1 to 1, and how far the edge is worn or nicked away there, in metres.
BLADE_EDGE = ((-1.0, 0.017), (-0.90, 0.006), (-0.62, 0.001), (-0.50, 0.007), (-0.40, 0.001), (0.0, 0.0), (0.42, 0.002),
              (0.74, 0.003), (0.92, 0.008), (1.0, 0.022))


# ---------------------------------------------------------------------------
# The surfaces only the hoe has. Object space is the mesh's own: x runs along the handle.

def wood(material):
    """A handle worn grey, darker and smoother where hands have polished it, with one long crack at the mend."""
    look = surfaces.Look(material)
    g = look.g
    x, y, z = (g.part(g.place, axis) for axis in range(3))
    grain = g.noise(1.0, 5.0, stretch=(5, 170, 170), roughness=0.65)
    broad = g.noise(1.0, 3.0, stretch=(3, 45, 45), offset=4.0)
    colour = g.mix(g.span(grain, 0.36, 0.66), "4F3521", "A67C4F")
    colour = g.mix(g.span(broad, 0.42, 0.66, 0.0, 0.50), colour, "9A8A72")     # weathered grey

    def near(middle, reach):
        return g.math("SUBTRACT", 1.0, g.math("ABSOLUTE", g.mul(g.add(x, -middle), 1.0 / reach)), clamp=True)
    held = g.math("MULTIPLY", g.either(near(0.0, 0.20), near(LEFT_HAND, 0.17)), 1.3, clamp=True)
    colour = g.mix(g.mul(held, 0.62), colour, "5E3719")
    wander = g.add(y, g.mul(g.add(g.noise(1.0, 3.0, stretch=(22, 0, 0)), -0.5), 0.020))
    shut = g.span(g.math("ABSOLUTE", g.add(x, -sum(MEND) / 2)), 0.070, 0.170, 0.0024, 0.0)    # half its width
    crack = g.mul(g.less(g.node("ShaderNodeMapRange", {"Value": g.math("ABSOLUTE", wander), "From Min": 0.0, "From Max": g.either(shut, 1e-5)}).outputs[0]),
                  g.step(z, 0.0, 0.004))
    crack = g.mul(crack, g.step(shut, 0.0002, 0.0002))
    colour = g.mix(g.mul(crack, 0.9), colour, "1D130C")
    height = g.add(g.mul(grain, g.span(held, 0.0, 1.0, 0.0011, 0.0004)), g.mul(broad, 0.0006), g.mul(crack, -0.0016))
    roughness = g.add(g.span(grain, 0.3, 0.7, 0.84, 0.70), g.mul(held, -0.24))
    return look.finish(colour, roughness, 0.0, height)


def blade(material):
    """Steel with teal paint left where the `second` attribute says, flaking off toward the edge, which the soil keeps
    bright."""
    look = surfaces.Look(material)
    g = look.g
    rough = g.add(g.mul(g.add(look.mid, -0.5), 1.5), g.mul(g.add(look.fine, -0.5), 0.6), g.mul(g.add(look.big, -0.5), 0.8))
    kept = g.add(g.value("second"), rough, g.mul(look.edge, -0.30))
    paint = g.step(kept, 0.50, 0.03)
    bright = g.math("ADD", g.span(g.value("second"), -0.28, -0.50), g.mul(look.edge, 0.4), clamp=True)
    scratched = g.noise(1.0, 3.0, stretch=(110, 900, 110))
    steel = g.mix(g.span(scratched, 0.30, 0.70), "8B9194", "A6ACAF")
    rusty = g.mul(g.span(g.add(look.mid, g.mul(look.big, 0.6)), 0.84, 1.04), g.less(bright))
    steel = g.mix(g.mul(rusty, 0.80), steel, surfaces.rust(look))
    steel = g.mix(g.mul(bright, 0.85), steel, "E2E6E7")
    teal = g.mix(g.span(look.big, 0.35, 0.65), PALETTE["PaintTeal"][0], "38877F")
    colour = g.mix(g.mul(g.step(kept, 0.43, 0.05), 0.7), steel, surfaces.RUST_LIGHT)    # rust creeping out under the flakes
    colour = g.mix(paint, colour, teal)
    height = g.add(g.mul(paint, 0.0006), g.mul(look.mid, 0.0008), g.mul(scratched, 0.0002), g.mul(g.mul(look.fine, rusty), 0.0005))
    roughness = g.mix(paint, g.add(0.46, g.mul(bright, -0.14), g.mul(rusty, 0.32)), g.span(look.mid, 0.3, 0.7, 0.42, 0.56))
    return look.finish(colour, g.part(roughness, 0), g.mul(g.less(paint), g.less(g.mul(rusty, 0.8))), height)


surfaces.SURFACES |= {"HoeWood": wood, "HoeBlade": blade,
                      "HoeIron": lambda material: surfaces.metal(material, "4C4D4D", "A8A297")}
USED = ("HoeWood", "HoeBlade", "Leather", "Rag", "Bronze", "HoeIron", "Bolt")


# ---------------------------------------------------------------------------
# The parts

def centre(x):
    """The handle's middle line: a branch, not a pipe. Straight through the right hand and into the head."""
    share = min(max((x - RIGHT_WRAP[1]) / (HANDLE_FRONT - RIGHT_WRAP[1]), 0.0), 1.0)
    back = min(max((RIGHT_WRAP[0] - x) / (RIGHT_WRAP[0] - HANDLE_BACK), 0.0), 1.0)
    return Vector((x, 0.004 * math.sin(2 * math.pi * share), 0.007 * math.sin(math.pi * share) - 0.008 * back * back))


def ring(x, radius, tilt=0.0, lift=0.0):
    """A row round the handle for Part.loft, going forward. tilt leans it, as a wound strip leans."""
    middle = centre(x) + Vector((0, 0, lift))
    return [middle + Vector((tilt * c, radius * 0.96 * c, radius * 1.04 * s)) for c, s in circle(SIDES)]


def build_handle(slots):
    """In three pieces, since nobody sees the wood under the wraps and inside the socket."""
    handle = Part(slots)
    back = [(HANDLE_BACK, 0.0140), (HANDLE_BACK + 0.004, 0.0205), (HANDLE_BACK + 0.016, 0.0240), (HANDLE_BACK + 0.040, 0.0235),
            (HANDLE_BACK + 0.090, 0.0200), (RIGHT_WRAP[0] + UNDER, 0.0195)]
    middle = [(RIGHT_WRAP[1] - UNDER, 0.0195), (0.160, 0.0190), (0.240, 0.0200), (LEFT_WRAP[0] + UNDER, 0.0198)]
    front = [(LEFT_WRAP[1] - UNDER, 0.0198), (0.520, 0.0205), (0.630, 0.0210), (0.720, 0.0205), (HANDLE_FRONT, 0.0205)]
    handle.loft([ring(*row) for row in back], "HoeWood", (True, False), 0.9)
    handle.loft([ring(*row) for row in middle], "HoeWood", detail=0.9)
    handle.loft([ring(*row) for row in front], "HoeWood", detail=0.9)
    return handle


def build_wrap(slots, span, turns, slot, thick):
    """A strip wound round the handle, each turn lying over the edge of the one before."""
    part = Part(slots, 0.02)
    step = (span[1] - span[0]) / turns
    tilt = 0.45 * step
    rows = [ring(span[0], 0.0185, tilt)]
    for turn in range(turns):
        start = span[0] + turn * step
        rows += [ring(start + 0.10 * step, 0.0200 + thick, tilt), ring(start + 0.92 * step, 0.0200 + 0.55 * thick, tilt)]
    rows.append(ring(span[1], 0.0185, tilt))
    part.loft(rows, slot, detail=0.9)
    return part


def build_mend(slots):
    """A steel splint over the crack, held by two bands with a bolt each."""
    part = Part(slots)
    start, end = centre(MEND[0]), centre(MEND[1])
    ahead = (end - start).normalized()
    lying = Matrix((ahead, Vector((0, 0, 1)).cross(ahead), ahead.cross(Vector((0, 0, 1)).cross(ahead)))).transposed().to_4x4()
    lying.translation = start
    part.block((0, -0.0085, 0.0195), ((end - start).length, 0.0085, 0.0262), "HoeIron", 0.0018, 1, lying)
    for x in (MEND[0] + 0.022, MEND[1] - 0.022):
        half = 0.0085
        part.loft([ring(x - half, 0.0170, lift=0.0024), ring(x - half, 0.0242, lift=0.0024), ring(x + half, 0.0242, lift=0.0024),
                   ring(x + half, 0.0170, lift=0.0024)], "Bronze", detail=0.9)
        part.bolt(centre(x) + Vector((0, 0, 0.0272)), (0, 0, 1), 0.0056)
    return part


def build_head(slots):
    """The ferrule, the socket the handle sits in, the forged neck and the tang on the blade."""
    part = Part(slots)
    place = along(Vector((0, 0, 0)), FORWARD)
    part.turned([(0.0170, 0.762), (0.0262, 0.764), (0.0275, 0.768), (0.0275, 0.784), (0.0262, 0.788), (0.0235, 0.789)], "Bronze", SIDES, place)
    part.turned([(0.0235, 0.789), (0.0245, 0.791), (0.0235, 0.830), (0.0175, 0.880), (0.0150, 0.892), (0.0110, 0.895)], "HoeIron", SIDES, place)
    part.bolt((0.812, -0.0236, 0.0), (0, -1, 0), 0.0055)
    part.bolt((0.812, 0.0236, 0.0), (0, 1, 0), 0.0055)
    tang = BLADE_TOP + BLADE_OUT * 0.0165
    curve = smooth_stations([(0.870, 0.0, 0.0), (0.900, 0.0, 0.001), (0.945, 0.0, 0.011), (0.990, 0.0, 0.007), (1.015, 0.0, -0.014),
                             tuple(tang + BLADE_DOWN * 0.016 - BLADE_OUT * 0.0065)], 2)[1:]
    part.cable(curve, 0.0125, "HoeIron", 10, 1, 1.0)
    # The tang: the neck beaten flat, narrowing down the blade's outer face.
    matrix = blade_space(BLADE_TOP + BLADE_OUT * 0.0030)

    def narrow(co):
        return Vector((co.x * (1.0 if co.z > -0.03 else 0.60), co.y * (1.0 if co.z > -0.03 else 0.55), co.z))
    part.block((-0.024, 0.0, -0.082), (0.024, 0.0125, 0.004), "HoeIron", 0.0030, 1, matrix, narrow)
    for down in (0.040, 0.066):
        thick = 0.0125 - 0.0052 * down / 0.082
        part.bolt(matrix @ Vector((0, thick, -down)), BLADE_OUT, 0.0062)
    return part


def blade_space(place):
    """Blade space: x across, y out from the farmer, z up the blade."""
    matrix = Matrix((-ACROSS, BLADE_OUT, -BLADE_DOWN)).transposed().to_4x4()
    matrix.translation = place
    return matrix


def build_blade(slots):
    part = Part(slots)
    rows = []
    for down, half, thick in BLADE_ROWS:
        front, back = [], []
        for u, worn in BLADE_EDGE:
            # Only the lower third gives way to the wear at the edge.
            lost = worn * max(0.0, (down / BLADE_HEIGHT - 0.68) / 0.32)
            middle = BLADE_TOP + BLADE_DOWN * (down - lost) + ACROSS * (u * half) - BLADE_OUT * (BLADE_DISH * u * u * min(1.0, down / 0.06))
            front.append(middle + BLADE_OUT * thick / 2)
            back.append(middle - BLADE_OUT * thick / 2)
        rows.append(back + front[::-1])
    part.loft(rows, "HoeBlade", (True, True), 1.0)
    part.paint(lambda p: 1.5 - (p - BLADE_TOP).dot(BLADE_DOWN) / 0.070)
    return part


def build():
    surfaces.Look.dusty = (0, 0.45, 1.05)    # the soil reaches the head and some of the handle
    slots = surfaces.Surfaces(USED)
    parts = [build_handle(slots), build_wrap(slots, RIGHT_WRAP, 6, "Leather", 0.0042), build_wrap(slots, LEFT_WRAP, 5, "Rag", 0.0040),
             build_mend(slots), build_head(slots), build_blade(slots)]
    collection = geo.new_collection(NAME)
    asset = geo.Asset(join(NAME, parts, slots, collection), collection, "EDGE")
    geo.add_socket(asset, "Grip", (0, 0, 0))
    geo.add_socket(asset, "LeftHand", centre(LEFT_HAND))
    asset.bake = lambda quick: surfaces.bake(asset.main, slots, "Hoe", *((256, 1) if quick else (TEXTURE_SIZE, BAKE_SAMPLES)))
    return asset


if __name__ == "__main__":
    run(NAME, build, "tool", collision=False)
