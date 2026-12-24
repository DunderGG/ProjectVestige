# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds the farm shop's two coin-operated vending machines, one mesh per brand, and exports
Art/Export/SM_ShopDispenser_SureSprout.fbx (seeds) and Art/Export/SM_ShopDispenser_Hearthwell.fbx
(machines).

Run (from the project folder; Blender 5.0 is tested):
    blender --background --python-exit-code 1 --python Art/Blender/make_shop_dispenser.py
One run writes both FBX files. The options (--check-only, --export-dir, --preview-dir) are the same as
for make_bed.py; see Docs/Setup.md, section 11. --save-blend without a file writes one .blend per mesh.
A broken asset stops the run with a non-zero exit status before it is written.

Both are the same cabinet in a brand's livery, a sibling of the shipping bin (make_shipping_bin.py):
painted enamel on dark-metal feet, a flared crown like the bin's hopper, coloured trim and a stepped
rust patch on the same corner. Each is 0.90 x 0.90 m on the ground (the crown's size) and 1.50 m high,
the size the interaction box in Docs/Systems/26-Shops.md is made for. From the floor up: the lower
cabinet with the coin plate, the crank (it buys) and the chute with its tray; a waist band; a dark
ledge; the display window, recessed 47 cm behind a bezel, pale inside, with a low base; the crown; and,
standing on it and leaning back 45 degrees to face the game camera, the brand's emblem in layered
relief, up to 1.50 m. The emblem is the sign: its own outline, with no plate or frame round it.
No lettering, no glass, no translucent material. Used from the front, holds nothing in the hand, so it
has no socket. Pipeline (CONTRIBUTING.md, section 5): metres, Z up, front +X, the pivot on the floor
in the middle of the footprint. The importer flips Y (Art/README.md, "Left and right"): this file's -Y
side (the rust patch and the coin plate) is the +Y side in Unreal, and the crank the other.

The two brands (BRANDS below). The emblems are simplified from the brand concept images in
Images/ConceptArt/ (AI-generated); no pixels are copied.
    SureSprout   seeds: sage enamel, amber trim, dark green leaves; a half gear behind a three-leaf sprout in a pot. It
                 steps through all seeds, so its ledge has two arrow-shaped step buttons.
    Hearthwell   machines: cream enamel, copper and brass trim; a gear around a house with a flame in
                 it. It sells one thing, so its ledge has no arrows (step_buttons=True brings them back).

The display is empty in these meshes. The game puts the item for sale into it as its own mesh component
(a crop's ripe mesh, or SM_Sprinkler). For that code, in Unreal axes and cm, relative to either mesh:
    floor point of the display (the item's origin goes here)   x 17, y 0, z 71.5
    box the item is scaled uniformly to fit                    depth 44 (X), width 58 (Y), height 29 (Z)
    scale                                                      the largest that fits, at most 1.25
An item is measured from its origin: depth and width as twice its furthest reach in X and in Y, height as
its reach above the origin (a crop's root below the origin sinks into the base, as into soil). Above 1
because the window is a showcase, seen from 4 m, not a field: at 1 the turnip and potato look lost in it.
The height keeps the top of a tall item clear of the bezel from the game camera.

Parts and materials (the slot names are the Unreal material instances the slots become; the colours are
in vestige_art/palette.py):
    SureSprout (6 slots)
        MI_Prop_SproutEnamel      cabinet, crown, roof panel, the wedge behind the emblem
        MI_Prop_SproutLeaf        the emblem's stem and three leaves
        MI_Prop_SproutAmber       waist band, bezel, base rim, arrows, half gear, coin plate, knob, crank grip, tray
    Hearthwell (6 slots)
        MI_Prop_HearthwellEnamel  cabinet, crown, roof panel, the wedge behind the emblem, the house
        MI_Prop_HearthwellCopper  waist band, bezel, base rim, gear, roof, flame
        MI_Prop_Brass             coin plate, knob, crank grip, tray, chimney
    both
        MI_Prop_DarkMetal         feet, the display's base top, ledge, coin slot, return button, crank,
                                  chute, the emblem's background
        MI_Prop_Rust              the patch on the lower front corner
        MI_Prop_DisplayCream      the inside of the window; the Sure-Sprout pot and the Hearthwell
                                  flame's heart
Collision: UCX_<Mesh>_00, one box over the full 0.9 x 0.9 x 1.5 m.
Nothing is textured and there is no UV map: every colour is a flat material.
"""

import functools
import math
import os
import sys

import bmesh
from mathutils import Vector

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from vestige_art import geometry as geo  # noqa: E402
from vestige_art import materials  # noqa: E402
from vestige_art.run import run  # noqa: E402

PREFIX = "SM_ShopDispenser_"

# Sizes in metres. X is the front (+X) to the back.
HALF, HEIGHT = 0.45, 1.50            # the crown's footprint and the top of the emblem
FRONT, BACK, SIDE = 0.36, -0.40, 0.40  # the cabinet's walls, inside the crown
FOOT_TOP = 0.10
WAIST_LO, WAIST_HI = 0.59, 0.645     # the trim band between the two halves of the cabinet
CROWN_LO, CROWN_HI = 1.17, 1.295
WINDOW_BACK = -0.11
WINDOW = (-0.32, 0.70, 0.32, 1.15)   # the opening: y from, z from, y to, z to
WINDOW_CORNER = 0.045
DISPLAY_FLOOR = 0.715                # the top of the base; the shown item's origin goes here
LEDGE_HALF = 0.362
LEDGE_TOP = ((0.442, 0.590), (0.400, 0.660))  # (x, z) of the sloped top's low and high edge
# A dark disc's back, 3 mm or more in front of the gear's behind it, so the two never flicker.
DISC_BACK = -0.0105
# The emblem leans back on the crown to face the game camera. Its own coordinates: y as in the mesh,
# v up the leaning plane from its bottom edge, and a depth toward the player.
EMBLEM_LEAN = math.radians(45.0)
EMBLEM_X, EMBLEM_Z = 0.385, 1.29     # the hinge line: v = 0, depth 0


def octagon(u0, v0, u1, v1, corner):
    """A rectangle with its corners cut off, counter-clockwise: the retro rounded outline."""
    return [(u0 + corner, v0), (u1 - corner, v0), (u1, v0 + corner), (u1, v1 - corner),
            (u1 - corner, v1), (u0 + corner, v1), (u0, v1 - corner), (u0, v0 + corner)]


def cabinet_plan(inset=0.0, corner=0.04):
    """The cabinet's outline seen from above, (x, y)."""
    return octagon(BACK + inset, -SIDE + inset, FRONT - inset, SIDE - inset, corner)


def loft(bm, axis, rings, mats, first_cap=None, last_cap=None):
    """A skin over outlines stacked along "X" (outline in (y, z)) or "Z" (outline in (x, y)). rings is a
    list of (position on the axis, outline), mats one material per strip between two rings. Every outline
    is counter-clockwise seen from +axis and has the same number of points; rings ordered from the back
    or bottom, out, forward and then back in, face outwards. first_cap/last_cap: a material to close the
    end with, None to leave it open (a side nobody can see)."""
    def point(at, u, v):
        return Vector((at, u, v)) if axis == "X" else Vector((u, v, at))

    loops = [[bm.verts.new(point(at, u, v)) for u, v in outline] for at, outline in rings]
    count = len(loops[0])
    for (lo, hi), mat in zip(zip(loops, loops[1:]), mats):
        for k in range(count):
            k2 = (k + 1) % count
            bm.faces.new((lo[k], lo[k2], hi[k2], hi[k])).material_index = mat
    if first_cap is not None:
        bm.faces.new(list(reversed(loops[0]))).material_index = first_cap
    if last_cap is not None:
        bm.faces.new(loops[-1]).material_index = last_cap


def add_slab(bm, points, normal, sunk, proud, mat):
    """A flat shape on a sloped surface, pushed out along its normal from `sunk` to `proud`, open
    underneath. The points may run either way round."""
    low = [bm.verts.new(p + normal * sunk) for p in points]
    high = [bm.verts.new(p + normal * proud) for p in points]
    top = bm.faces.new(high)
    top.normal_update()
    if top.normal.dot(normal) < 0:
        top.normal_flip()
        low.reverse()
        high.reverse()
    top.material_index = mat
    for k in range(len(points)):
        k2 = (k + 1) % len(points)
        bm.faces.new((low[k], low[k2], high[k2], high[k])).material_index = mat


def relief(bm, outline, depth, mat, back=None):
    """One layer of an emblem, in the emblem's own coordinates: a flat outline in (y, v),
    counter-clockwise seen from the front, standing `depth` proud of the emblem's plane and reaching a
    little behind it (to `back`, if given). Closed, since its back and edges show. Every layer has its own
    depth, so no two layers share a vertex."""
    return geo.add_prism(bm, outline, "X", -0.012 - depth * 0.25 if back is None else back, depth, mat)


def stand_emblem(bm, before):
    """Leans the emblem (every vertex not in the set `before`) back from the hinge line, then raises or
    lowers it so its highest point is the machine's height. Its bottom edge ends up in the crown."""
    # By membership, not index: BMesh reuses the places of deleted vertices, so new ones can come earlier.
    verts = [vert for vert in bm.verts if vert not in before]
    cos, sin = math.cos(EMBLEM_LEAN), math.sin(EMBLEM_LEAN)
    for vert in verts:
        depth, v = vert.co.x, vert.co.z
        vert.co.x = EMBLEM_X + depth * cos - v * sin
        vert.co.z = EMBLEM_Z + depth * sin + v * cos
    rise = HEIGHT - max(vert.co.z for vert in verts)
    for vert in verts:
        vert.co.z += rise
    return rise


def build_prop_up(bm, rise, enamel):
    """A plain wedge on the crown behind the emblem, so the leaning emblem looks mounted, not balanced."""
    cos, sin = math.cos(EMBLEM_LEAN), math.sin(EMBLEM_LEAN)
    depth, v = -0.008, 0.19  # just inside the emblem's back, well inside its outline
    top_x = EMBLEM_X + depth * cos - v * sin
    top_z = EMBLEM_Z + depth * sin + v * cos + rise
    foot = CROWN_HI - 0.004
    front_x = top_x + (top_z - foot) / math.tan(math.pi / 2 - EMBLEM_LEAN)
    geo.add_prism(bm, [(top_z, top_x), (foot, front_x), (foot, top_x - 0.07)], "Y", -0.075, 0.075, enamel)


def polar(cz, radius, degrees):
    a = math.radians(degrees)
    return (radius * math.cos(a), cz + radius * math.sin(a))


def gear_outline(teeth, root, tip, centre_z):
    """A gear in (y, z), four points a tooth, one tooth at the top."""
    pitch = 360.0 / teeth
    return [polar(centre_z, radius, 90.0 + (k + turn) * pitch)
            for k in range(teeth)
            for turn, radius in ((-0.30, root), (-0.17, tip), (0.17, tip), (0.30, root))]


def half_gear_outline(teeth, inner, root, tip, centre_z):
    """The upper half of a ring with gear teeth, in (y, z): the outer edge from right to left, then
    the inner arc back."""
    pitch = 180.0 / teeth
    outer = [polar(centre_z, root, 0.0)]
    for k in range(teeth):
        for turn, radius in ((-0.34, root), (-0.21, tip), (0.21, tip), (0.34, root)):
            outer.append(polar(centre_z, radius, (k + 0.5 + turn) * pitch))
    outer.append(polar(centre_z, root, 180.0))
    arc = [polar(centre_z, inner, 180.0 - 22.5 * k) for k in range(9)]
    return outer + arc


def above(outline, floor):
    """The part of an outline in (y, v) that lies above v = floor."""
    kept = []
    for (y0, v0), (y1, v1) in zip(outline, outline[1:] + outline[:1]):
        if v0 >= floor:
            kept.append((y0, v0))
        if (v0 >= floor) != (v1 >= floor):
            kept.append((y0 + (y1 - y0) * (floor - v0) / (v1 - v0), floor))
    return kept


def leaf_outline(base, degrees, length, width):
    """A pointed leaf in (y, z) growing from `base` at an angle (90 is straight up)."""
    a = math.radians(degrees)
    along, across = (math.cos(a), math.sin(a)), (math.sin(a), -math.cos(a))
    shape = ((0.0, 0.10), (0.30, 0.50), (0.62, 0.42), (1.0, 0.0), (0.62, -0.42), (0.30, -0.50), (0.0, -0.10))
    points = [(base[0] + along[0] * t * length + across[0] * s * width,
               base[1] + along[1] * t * length + across[1] * s * width) for t, s in shape]
    return points  # right side out to the tip and back on the left: counter-clockwise


def build_sprout_emblem(bm, mats):
    """Sure-Sprout: a half gear behind a three-leaf sprout growing from a small pot."""
    leaf, gear, pot, dark = mats["leaf"], mats["trim"], mats["inside"], mats["dark"]
    relief(bm, [polar(0.0, 0.195, 22.5 * k) for k in range(9)], 0.004, dark, back=DISC_BACK)
    relief(bm, half_gear_outline(5, 0.180, 0.222, 0.268, 0.0), 0.014, gear)
    relief(bm, [(-0.046, 0.000), (0.046, 0.000), (0.064, 0.056), (-0.064, 0.056)], 0.026, pot)
    relief(bm, [(-0.082, 0.049), (0.082, 0.049), (0.082, 0.080), (-0.082, 0.080)], 0.032, pot)
    relief(bm, [(-0.013, 0.075), (0.013, 0.075), (0.011, 0.150), (-0.011, 0.150)], 0.020, leaf)
    relief(bm, leaf_outline((0.0, 0.135), 90.0, 0.152, 0.084), 0.029, leaf)
    relief(bm, leaf_outline((0.010, 0.116), 24.0, 0.180, 0.084), 0.024, leaf)
    relief(bm, leaf_outline((-0.010, 0.124), 153.0, 0.180, 0.084), 0.022, leaf)


def build_hearth_emblem(bm, mats):
    """Hearthwell: a gear round a house front with a flame in it."""
    copper, cream, dark, heart = mats["trim"], mats["enamel"], mats["dark"], mats["inside"]
    brass = mats["fitting"]
    centre = 0.122
    relief(bm, above(gear_outline(10, 0.148, 0.186, centre), 0.0), 0.008, copper)
    relief(bm, above([polar(centre, 0.130, 15.0 + 30.0 * k) for k in range(12)], 0.006), 0.012, dark, back=DISC_BACK)
    relief(bm, [(-0.096, 0.012), (0.096, 0.012), (0.096, 0.150), (0.0, 0.218), (-0.096, 0.150)], 0.019, cream)
    # The roof: a chevron whose ends stand out past the walls, and the chimney behind it.
    relief(bm, [(0.060, 0.186), (0.096, 0.186), (0.096, 0.270), (0.060, 0.270)], 0.033, brass)
    relief(bm, [(-0.134, 0.128), (0.0, 0.224), (0.134, 0.128), (0.134, 0.166), (0.0, 0.264), (-0.134, 0.166)],
           0.029, copper)
    relief(bm, [(-0.030, 0.034), (0.028, 0.034), (0.062, 0.068), (0.058, 0.122), (0.034, 0.102), (0.008, 0.192),
                (-0.018, 0.148), (-0.034, 0.126), (-0.066, 0.082)], 0.026, copper)
    relief(bm, [(0.0, 0.042), (0.026, 0.068), (0.002, 0.118), (-0.026, 0.068)], 0.036, heart)


def build_cabinet(bm, mats):
    enamel, trim, dark, inside = mats["enamel"], mats["trim"], mats["dark"], mats["inside"]
    for x in (-0.31, 0.27):
        for y in (-0.31, 0.31):
            geo.add_box(bm, (x - 0.08, y - 0.08, 0.0), (x + 0.08, y + 0.08, FOOT_TOP), dark, skip=("-z",))

    # The lower cabinet, chamfered underneath; its top is inside the waist band.
    loft(bm, "Z", [(0.09, cabinet_plan(0.02)), (0.11, cabinet_plan()), (WAIST_LO, cabinet_plan())],
         [enamel, enamel], first_cap=enamel)
    loft(bm, "Z", [(WAIST_LO, cabinet_plan(-0.008)), (WAIST_LO + 0.012, cabinet_plan(-0.022)),
                   (WAIST_HI - 0.012, cabinet_plan(-0.022)), (WAIST_HI, cabinet_plan(-0.008))],
         [trim, trim, trim], first_cap=trim, last_cap=trim)

    # The window section: one shell from the back, round to the front, and in to the recess.
    def outer(inset):
        return octagon(-SIDE + inset, WAIST_HI - 0.005 + inset, SIDE - inset, CROWN_LO + 0.005 - inset, 0.035)

    opening = octagon(*WINDOW, WINDOW_CORNER)
    loft(bm, "X", [(BACK, outer(0.02)), (BACK + 0.02, outer(0.0)), (FRONT - 0.02, outer(0.0)),
                   (FRONT, outer(0.02)), (FRONT, opening), (WINDOW_BACK, opening)],
         [enamel, enamel, enamel, enamel, inside], first_cap=enamel, last_cap=inside)

    # The trim bezel round the window, standing proud of the front.
    y0, z0, y1, z1 = WINDOW

    def frame(grow):
        return octagon(y0 - grow, z0 - grow, y1 + grow, z1 + grow, WINDOW_CORNER + grow * 0.45)

    loft(bm, "X", [(FRONT - 0.005, frame(0.042)), (FRONT + 0.04, frame(0.028)), (FRONT + 0.04, frame(0.0)),
                   (FRONT - 0.005, frame(-0.008))], [trim, trim, trim])


def build_crown(bm, mats):
    enamel, trim, dark = mats["enamel"], mats["trim"], mats["dark"]
    # The crown flares out like the bin's hopper, to the full footprint.
    def plan(inset):
        return octagon(-HALF + inset, -HALF + inset, HALF - inset, HALF - inset, 0.06)

    loft(bm, "Z", [(CROWN_LO, cabinet_plan(0.0, 0.035)), (CROWN_LO + 0.06, plan(0.0)),
                   (CROWN_HI - 0.02, plan(0.0)), (CROWN_HI, plan(0.022))],
         [enamel, enamel, enamel], first_cap=enamel, last_cap=enamel)
    # A raised roof panel behind the emblem, as on the bin's lid.
    geo.add_box(bm, (-0.36, -0.32, CROWN_HI - 0.005), (0.16, 0.32, CROWN_HI + 0.035), enamel,
                bevel=0.015, skip=("-z",))


def build_display(bm, mats, step_buttons):
    """The base the shown item stands on, the ledge under the window and, if the machine steps through
    several items, the step buttons on it."""
    dark, trim = mats["dark"], mats["trim"]
    x0, x1, y = -0.06, 0.34, 0.282
    loft(bm, "Z", [(WINDOW[1] - 0.005, octagon(x0, -y, x1, y, 0.07)),
                   (DISPLAY_FLOOR - 0.008, octagon(x0, -y, x1, y, 0.07)),
                   (DISPLAY_FLOOR, octagon(x0 + 0.012, -y + 0.012, x1 - 0.012, y - 0.012, 0.065))],
         [trim, trim], last_cap=dark)

    # The ledge: a dark console standing out of the front, its top sloped toward the player.
    (low_x, low_z), (high_x, high_z) = LEDGE_TOP
    profile = ((FRONT - 0.005, low_z - 0.014), (low_x - 0.012, low_z - 0.018), (low_x, low_z - 0.006), (low_x, low_z),
               (high_x, high_z), (FRONT - 0.005, high_z))
    geo.add_prism(bm, [(z, x) for x, z in reversed(profile)], "Y", -LEDGE_HALF, LEDGE_HALF, dark)

    if not step_buttons:
        return
    # Two arrows lying on the slope, pointing away from each other: "step through what is shown".
    run_up = Vector((high_x - low_x, 0.0, high_z - low_z))
    slope = run_up.length
    run_up.normalize()
    normal = Vector((run_up.z, 0.0, -run_up.x))
    middle = Vector(((low_x + high_x) / 2, 0.0, (low_z + high_z) / 2))
    for way in (-1.0, 1.0):
        # (distance out along y from the arrow's centre, position up the slope as a share of it)
        shape = ((0.095, 0.0), (0.005, 0.40), (0.005, 0.19), (-0.085, 0.19),
                 (-0.085, -0.19), (0.005, -0.19), (0.005, -0.40))
        points = [middle + run_up * (up * slope) + Vector((0.0, way * (0.225 + out), 0.0)) for out, up in shape]
        add_slab(bm, points, normal, -0.002, 0.012, trim)


def build_controls(bm, mats):
    dark, fitting = mats["dark"], mats["fitting"]
    # The coin plate, its slot and the return button, on the -Y side of the front.
    plate = (-0.30, 0.345, -0.09, 0.56)
    y0, z0, y1, z1 = plate
    loft(bm, "X", [(FRONT - 0.005, octagon(*plate, 0.03)), (FRONT + 0.025, octagon(*plate, 0.03)),
                   (FRONT + 0.038, octagon(y0 + 0.014, z0 + 0.014, y1 - 0.014, z1 - 0.014, 0.022))],
         [fitting, fitting], last_cap=fitting)
    face = FRONT + 0.038
    geo.add_box(bm, (face - 0.005, -0.250, 0.405), (face + 0.012, -0.218, 0.515), dark, skip=("-x",))
    geo.add_cylinder(bm, (face, -0.150, 0.440), 0.028, 0.016, 6, dark, axis="X", cap_bottom=False)

    # The crank: a boss, a dark arm and a grip.
    geo.add_cylinder(bm, (FRONT - 0.005, 0.17, 0.465), 0.082, 0.035, 8, fitting, axis="X",
                     top_radius=0.068, cap_bottom=False)
    geo.add_tube(bm, [(FRONT + 0.045, 0.158, 0.480), (FRONT + 0.045, 0.262, 0.385)], 0.022, 6, dark)
    geo.add_cylinder(bm, (FRONT + 0.055, 0.262, 0.385), 0.032, 0.035, 6, fitting, axis="X")

    # The chute: a dark mouth in a thick frame, and the tray that catches the packet.
    mouth = (-0.20, 0.165, 0.20, 0.31)
    y0, z0, y1, z1 = mouth
    rim = octagon(y0 - 0.035, z0 - 0.03, y1 + 0.035, z1 + 0.035, 0.05)
    hole = octagon(*mouth, 0.03)
    loft(bm, "X", [(FRONT - 0.005, rim), (FRONT + 0.045, rim), (FRONT + 0.045, hole), (FRONT + 0.004, hole)],
         [dark, dark, dark], last_cap=dark)
    tray = ((0.355, 0.132), (0.430, 0.132), (HALF, 0.205), (0.428, 0.205), (0.414, 0.170), (0.355, 0.170))
    geo.add_prism(bm, [(z, x) for x, z in reversed(tray)], "Y", -0.20, 0.20, fitting)


def build_rust(bm, rust):
    """Stepped patches round the lower front corner (this file's +X, -Y), as on the bin, following the
    cut corner. Each step is proud of the wall and sunk into it."""
    corner = 0.04
    steps = (  # z from, z to, where the arm along +X's face ends (y), where the arm along -Y's ends (x)
        (0.12, 0.20, -0.245, 0.13),
        (0.20, 0.27, -0.29, 0.21),
        (0.27, 0.33, -0.33, 0.27),
    )
    for step, (z_lo, z_hi, along_y, along_x) in enumerate(steps):
        # Each a little deeper and less proud than the one below, so no two steps share an edge.
        sunk, proud = 0.02 + 0.002 * step, 0.012 - 0.001 * step
        out_x, out_y = FRONT + proud, -SIDE - proud
        outline = [(along_x, out_y), (FRONT - corner, out_y), (out_x, -SIDE + corner), (out_x, along_y),
                   (FRONT - sunk, along_y), (FRONT - sunk, -SIDE + corner), (FRONT - corner, -SIDE + sunk),
                   (along_x, -SIDE + sunk)]
        geo.add_prism(bm, outline, "Z", z_lo, z_hi, rust, skip=("lo",))


# Per brand: the palette key of each role (one key may fill several roles, and is then one slot), the
# emblem and whether the machine steps through several items.
EMBLEM_REASON = ("the brand's emblem in layered relief is what tells the two machines apart from the game camera; "
                 "it stays under 1200 and the farm has one")
BRANDS = {
    "SureSprout": {
        "keys": {"enamel": "SproutEnamel", "trim": "SproutAmber", "fitting": "SproutAmber",
                 "dark": "DarkMetal", "rust": "Rust", "inside": "DisplayCream", "leaf": "SproutLeaf"},
        "emblem": build_sprout_emblem,
        "step_buttons": True,
        "budget_reason": EMBLEM_REASON,
    },
    "Hearthwell": {
        "keys": {"enamel": "HearthwellEnamel", "trim": "HearthwellCopper", "fitting": "Brass",
                 "dark": "DarkMetal", "rust": "Rust", "inside": "DisplayCream"},
        "emblem": build_hearth_emblem,
        "step_buttons": False,
        "budget_reason": None,
    },
}


def build(brand):
    spec = BRANDS[brand]
    keys = spec["keys"]
    slots = materials.Slots(list(dict.fromkeys(keys.values())))
    mats = {role: slots[key] for role, key in keys.items()}
    bm = bmesh.new()
    build_cabinet(bm, mats)
    build_crown(bm, mats)
    before = set(bm.verts)
    spec["emblem"](bm, mats)
    build_prop_up(bm, stand_emblem(bm, before), mats["enamel"])
    build_display(bm, mats, spec["step_buttons"])
    build_controls(bm, mats)
    build_rust(bm, mats["rust"])
    # 30 degrees, not the default 35: the crown's corner chamfers meet its flat roof at 32.7, and smoothing
    # across them shades the whole roof like a pillow.
    asset = geo.finish_object(PREFIX + brand, bm, slots, shade="angle", angle=30.0)
    geo.add_collision_box(asset, (-HALF, -HALF, 0.0), (HALF, HALF, HEIGHT))
    return asset


if __name__ == "__main__":
    for brand_name in BRANDS:
        run(PREFIX + brand_name, functools.partial(build, brand_name), "prop", size=(0.9, 0.9, 1.5),
            size_tol=0.001, budget_reason=BRANDS[brand_name]["budget_reason"])
