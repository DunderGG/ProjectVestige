# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds SM_ShopDispenser, the coin-operated seed vending machine of the farm shop, and exports
Art/Export/SM_ShopDispenser.fbx.

Run (from the project folder; Blender 5.0 is tested):
    blender --background --python-exit-code 1 --python Art/Blender/make_shop_dispenser.py
This writes only Art/Export/SM_ShopDispenser.fbx. The options (--check-only, --export-dir,
--save-blend, --preview-dir) are the same as for make_bed.py; see Docs/Setup.md, section 11.
A broken asset stops the run with a non-zero exit status before anything is written.

A sibling of the shipping bin (make_shipping_bin.py): teal painted metal on dark-metal feet, a flared
crown like the bin's hopper, brass trim, a brass gear and a stepped rust patch on the same corner.
It is 0.90 x 0.90 m on the ground (the crown's size) and 1.50 m high, the size the interaction box in
Docs/Systems/26-Shops.md is made for. From the floor up: the lower cabinet with the coin plate, the
crank and the chute with its tray; a brass waist band; the window, recessed 19 cm behind a brass
bezel, with a heap of stock in it; the crown; and an arched sign. No lettering, no glass, no
translucent material. Used from the front, holds nothing, so it has no socket.
Pipeline (CONTRIBUTING.md, section 5): metres, Z up, front +X, the pivot on the floor in the middle of
the footprint. The importer flips Y (Art/README.md, "Left and right"): this file's -Y side (the rust
patch and the coin plate) is the +Y side in Unreal, and the crank the other.

What is sold is one material slot, MI_Prop_OfferWindow (the sign, on both faces, and the heap). One
mesh serves every offer: the Blueprint child of each offer overrides that slot with its own instance.
    BP_ShopDispenser_TurnipSeeds        MI_Prop_OfferTurnip
    BP_ShopDispenser_PotatoSeeds        MI_Prop_OfferPotato
    BP_ShopDispenser_CabbageSeeds       MI_Prop_OfferCabbage
    BP_ShopDispenser_CleanupCropSeeds   MI_Prop_OfferCleanupCrop
    BP_ShopDispenser_Sprinkler          MI_Prop_OfferSprinkler
(palette keys in vestige_art/palette.py; MI_Prop_OfferWindow itself is the neutral default).

Parts and materials (the slot names are the Unreal material instances the slots become):
    MI_Prop_PaintTeal    the cabinet, the crown and the roof panel
    MI_Prop_DarkMetal    the feet, the window's inside, the coin slot, the return button, the crank,
                         the chute and the gear's hub
    MI_Prop_Brass        the waist band, the window bezel, the sign's frame and gear, the coin plate,
                         the knob, the crank's grip and the chute's tray
    MI_Prop_Rust         the patch on the lower front corner
    MI_Prop_OfferWindow  the sign's two faces and the stock in the window
Collision: UCX_SM_ShopDispenser_00, one box over the full 0.9 x 0.9 x 1.5 m.
Nothing is textured and there is no UV map: every colour is a flat material.
"""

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

NAME = "SM_ShopDispenser"

# Sizes in metres. X is the front (+X) to the back.
HALF, HEIGHT = 0.45, 1.50            # the crown's footprint and the top of the sign
FRONT, BACK, SIDE = 0.36, -0.40, 0.40  # the cabinet's walls, inside the crown
FOOT_TOP = 0.10
WAIST_LO, WAIST_HI = 0.59, 0.645     # the brass band between the two halves of the cabinet
CROWN_LO, CROWN_HI = 1.17, 1.295
WINDOW_BACK = 0.17
WINDOW = (-0.28, 0.70, 0.28, 1.11)   # the opening: y from, z from, y to, z to
SIGN_BACK, SIGN_FRONT = 0.24, 0.36
SIGN_HALF, SIGN_LO, SIGN_SHOULDER, SIGN_RIM = 0.36, 1.29, 1.36, 0.028
GEAR_Z, GEAR_TEETH, GEAR_ROOT, GEAR_TIP = 1.385, 8, 0.048, 0.066


def octagon(u0, v0, u1, v1, corner):
    """A rectangle with its corners cut off, counter-clockwise: the retro rounded outline."""
    return [(u0 + corner, v0), (u1 - corner, v0), (u1, v0 + corner), (u1, v1 - corner),
            (u1 - corner, v1), (u0 + corner, v1), (u0, v1 - corner), (u0, v0 + corner)]


def cabinet_plan(inset=0.0, corner=0.04):
    """The cabinet's outline seen from above, (x, y)."""
    return octagon(BACK + inset, -SIDE + inset, FRONT - inset, SIDE - inset, corner)


def arch(inset=0.0):
    """The sign's outline in (y, z): straight sides under a flattened half ellipse."""
    half, top = SIGN_HALF - inset, HEIGHT - inset
    points = [(-half, SIGN_LO + inset), (half, SIGN_LO + inset)]
    steps = 6  # even, so one point is exactly at the top
    for k in range(steps + 1):
        a = math.pi * k / steps
        points.append((half * math.cos(a), SIGN_SHOULDER + (top - SIGN_SHOULDER) * math.sin(a)))
    return points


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


def gear_outline(teeth, root, tip, centre_z):
    """As in make_shipping_bin.py: a gear in (y, z), four points a tooth."""
    pitch = 2 * math.pi / teeth
    points = []
    for k in range(teeth):
        for turn, radius in ((-0.22, root), (-0.11, tip), (0.11, tip), (0.22, root)):
            a = k * pitch + turn * pitch + math.pi / 2
            points.append((radius * math.cos(a), centre_z + radius * math.sin(a)))
    return points


def add_seed(bm, centre, size, turn, mat):
    """One chunky seed of the heap: a five-sided pebble lying flat on the heap's sloping face."""
    centre = Vector(centre)
    normal = Vector((0.6, 0.0, 0.8))  # out of the heap: forward and up
    ahead = Vector((0.8, 0.0, -0.6))  # down the slope
    side = normal.cross(ahead)
    ends = [bm.verts.new(centre + normal * size * 0.55), bm.verts.new(centre - normal * size * 0.55)]
    ring = []
    for k, reach in enumerate((1.15, 0.85, 0.90, 0.90, 0.85)):  # a little longer one way, like a grain
        a = turn + 2 * math.pi * k / 5
        ring.append(bm.verts.new(centre + (ahead * math.cos(a) + side * math.sin(a)) * size * reach))
    for k in range(5):
        k2 = (k + 1) % 5
        for face in ((ring[k], ring[k2], ends[0]), (ring[k2], ring[k], ends[1])):
            f = bm.faces.new(face)
            f.material_index = mat
            f.normal_update()
            if f.normal.dot(f.calc_center_median() - centre) < 0:
                f.normal_flip()


def build_cabinet(bm, teal, dark, brass):
    for x in (-0.31, 0.27):
        for y in (-0.31, 0.31):
            geo.add_box(bm, (x - 0.08, y - 0.08, 0.0), (x + 0.08, y + 0.08, FOOT_TOP), dark, skip=("-z",))

    # The lower cabinet, chamfered underneath; its top is inside the waist band.
    loft(bm, "Z", [(0.09, cabinet_plan(0.02)), (0.11, cabinet_plan()), (WAIST_LO, cabinet_plan())],
         [teal, teal], first_cap=teal)
    loft(bm, "Z", [(WAIST_LO, cabinet_plan(-0.008)), (WAIST_LO + 0.012, cabinet_plan(-0.022)),
                   (WAIST_HI - 0.012, cabinet_plan(-0.022)), (WAIST_HI, cabinet_plan(-0.008))],
         [brass, brass, brass], first_cap=brass, last_cap=brass)

    # The window section: one shell from the back, round to the front, and in to the recess.
    def outer(inset):
        return octagon(-SIDE + inset, WAIST_HI - 0.005 + inset, SIDE - inset, CROWN_LO + 0.005 - inset, 0.035)

    opening = octagon(*WINDOW, 0.06)
    loft(bm, "X", [(BACK, outer(0.02)), (BACK + 0.02, outer(0.0)), (FRONT - 0.02, outer(0.0)),
                   (FRONT, outer(0.02)), (FRONT, opening), (WINDOW_BACK, opening)],
         [teal, teal, teal, teal, dark], first_cap=teal, last_cap=dark)

    # The brass bezel round the window, standing proud of the front.
    y0, z0, y1, z1 = WINDOW

    def frame(grow):
        return octagon(y0 - grow, z0 - grow, y1 + grow, z1 + grow, 0.06 + grow * 0.45)

    loft(bm, "X", [(FRONT - 0.005, frame(0.042)), (FRONT + 0.04, frame(0.028)), (FRONT + 0.04, frame(0.0)),
                   (FRONT - 0.005, frame(-0.008))], [brass, brass, brass])


def build_crown(bm, teal, dark, brass, offer):
    # The crown flares out like the bin's hopper, to the full footprint.
    def plan(inset):
        return octagon(-HALF + inset, -HALF + inset, HALF - inset, HALF - inset, 0.06)

    loft(bm, "Z", [(CROWN_LO, cabinet_plan(0.0, 0.035)), (CROWN_LO + 0.06, plan(0.0)),
                   (CROWN_HI - 0.02, plan(0.0)), (CROWN_HI, plan(0.022))],
         [teal, teal, teal], first_cap=teal, last_cap=teal)
    # A raised roof panel behind the sign, as on the bin's lid.
    geo.add_box(bm, (-0.36, -0.32, CROWN_HI - 0.005), (0.16, 0.32, CROWN_HI + 0.035), teal,
                bevel=0.015, skip=("-z",))

    # The arched sign: a brass frame, the offer's colour flat on the back and set into the front.
    loft(bm, "X", [(SIGN_BACK, arch(SIGN_RIM)), (SIGN_BACK, arch()), (SIGN_FRONT, arch()),
                   (SIGN_FRONT, arch(SIGN_RIM)), (SIGN_FRONT - 0.014, arch(SIGN_RIM))],
         [brass, brass, brass, brass], first_cap=offer, last_cap=offer)
    face = SIGN_FRONT - 0.014
    geo.add_prism(bm, gear_outline(GEAR_TEETH, GEAR_ROOT, GEAR_TIP, GEAR_Z), "X", face, face + 0.03,
                  brass, skip=("lo",))
    geo.add_cylinder(bm, (face + 0.03, 0.0, GEAR_Z), 0.022, 0.008, 8, dark, axis="X", cap_bottom=False)


def build_stock(bm, offer):
    """The heap behind the window: a low mound against the back wall with loose seeds on it."""
    loft(bm, "Z", [(0.70, octagon(0.175, -0.27, 0.35, 0.27, 0.05)),
                   (0.79, octagon(0.175, -0.22, 0.31, 0.21, 0.06)),
                   (0.90, octagon(0.175, -0.10, 0.23, 0.07, 0.025))],
         [offer, offer], last_cap=offer)
    seeds = (  # centre, size, turn
        ((0.338, -0.180, 0.752), 0.056, 0.3), ((0.350, -0.040, 0.750), 0.060, 2.1),
        ((0.340, 0.105, 0.752), 0.057, 4.0), ((0.320, 0.200, 0.745), 0.048, 1.2),
        ((0.296, -0.105, 0.818), 0.058, 3.3), ((0.300, 0.055, 0.815), 0.060, 5.2),
        ((0.265, 0.170, 0.805), 0.047, 0.9), ((0.245, -0.050, 0.885), 0.056, 1.7),
        ((0.240, -0.185, 0.812), 0.048, 4.6), ((0.215, 0.020, 0.910), 0.045, 2.8),
    )
    for centre, size, turn in seeds:
        add_seed(bm, centre, size, turn, offer)


def build_controls(bm, dark, brass):
    # The coin plate, its slot and the return button, on the -Y side of the front.
    plate = (-0.30, 0.345, -0.09, 0.56)
    y0, z0, y1, z1 = plate
    loft(bm, "X", [(FRONT - 0.005, octagon(*plate, 0.03)), (FRONT + 0.025, octagon(*plate, 0.03)),
                   (FRONT + 0.038, octagon(y0 + 0.014, z0 + 0.014, y1 - 0.014, z1 - 0.014, 0.022))],
         [brass, brass], last_cap=brass)
    face = FRONT + 0.038
    geo.add_box(bm, (face - 0.005, -0.250, 0.405), (face + 0.012, -0.218, 0.515), dark, skip=("-x",))
    geo.add_cylinder(bm, (face, -0.150, 0.440), 0.028, 0.016, 6, dark, axis="X", cap_bottom=False)

    # The crank: a brass boss, a dark arm and a brass grip.
    geo.add_cylinder(bm, (FRONT - 0.005, 0.17, 0.465), 0.082, 0.035, 8, brass, axis="X",
                     top_radius=0.068, cap_bottom=False)
    geo.add_tube(bm, [(FRONT + 0.045, 0.158, 0.480), (FRONT + 0.045, 0.262, 0.385)], 0.022, 6, dark)
    geo.add_cylinder(bm, (FRONT + 0.055, 0.262, 0.385), 0.032, 0.035, 6, brass, axis="X")

    # The chute: a dark mouth in a thick frame, and the brass tray that catches the packet.
    mouth = (-0.20, 0.165, 0.20, 0.31)
    y0, z0, y1, z1 = mouth
    rim = octagon(y0 - 0.035, z0 - 0.03, y1 + 0.035, z1 + 0.035, 0.05)
    hole = octagon(*mouth, 0.03)
    loft(bm, "X", [(FRONT - 0.005, rim), (FRONT + 0.045, rim), (FRONT + 0.045, hole), (FRONT + 0.004, hole)],
         [dark, dark, dark], last_cap=dark)
    tray = ((0.355, 0.132), (0.430, 0.132), (HALF, 0.205), (0.428, 0.205), (0.414, 0.170), (0.355, 0.170))
    geo.add_prism(bm, [(z, x) for x, z in reversed(tray)], "Y", -0.20, 0.20, brass)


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


def build():
    slots = materials.Slots(["PaintTeal", "DarkMetal", "Brass", "Rust", "OfferWindow"])
    teal, dark, brass, rust, offer = (slots[key] for key in slots.keys)
    bm = bmesh.new()
    build_cabinet(bm, teal, dark, brass)
    build_crown(bm, teal, dark, brass, offer)
    build_stock(bm, offer)
    build_controls(bm, dark, brass)
    build_rust(bm, rust)
    # 30 degrees, not the default 35: the crown's corner chamfers meet its flat roof at 32.7, and smoothing
    # across them shades the whole roof like a pillow.
    asset = geo.finish_object(NAME, bm, slots, shade="angle", angle=30.0)
    geo.add_collision_box(asset, (-HALF, -HALF, 0.0), (HALF, HALF, HEIGHT))
    return asset


if __name__ == "__main__":
    run(NAME, build, "prop", size=(0.9, 0.9, 1.5), size_tol=0.001)
