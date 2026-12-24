# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds SM_Hob, the body of Hob, the caretaker robot, and exports Art/Export/SM_Hob.fbx with its textures,
Art/Export/Hob/T_Hob_BaseColor.png, T_Hob_ARM.png and T_Hob_Normal.png.

Run (from the project folder; Blender 5.0 is tested), about seven minutes on four cores, most of it baking the textures:
    blender --background --python-exit-code 1 --python Art/Blender/make_hob.py
It writes only those four files. The options (--check-only, --export-dir, --save-blend, --preview-dir) are the same
as for make_bed.py; see Docs/Setup.md, section 11. --check-only bakes tiny textures and takes seconds. A broken
asset stops the run with a non-zero exit status before anything is written.

The look is the concept sheet's (Images/ConceptArt/Hob-CGPT.png), a step simpler, and from behind the title
painting's (Art/Title/Source/Scene-Codex.png): a rounded head with a dark face and two upright eyes, ear discs and
two antennas, chipped cream and olive plates over dark joints, spare parts in slate and orange, a leather apron,
pouches, a pack with a canister, and two cloths over the belt. The head and hands are a little larger than on the
sheet, so they read from the game camera.

How it is made: every plate is cut from a Skin with a real thickness and soft edges (vestige_art/plates.py), and the
wear is worked out from the finished shape and baked (vestige_art/surfaces.py). No picture is copied or used as a
source. To repaint something, change its surface name, or its paint() call for the patches of the second colour.

One rigid static mesh, no skeleton: in the game Hob stands at one spot and turns as a whole (Docs/Systems/
10-Robots.md). Hob is ready for one, though: JOINTS holds the centre of every joint, and each limb's parts are built
round their own joint and belong to one bone. Only the cables, the apron and the cloths cross joints and will need
weights or bones of their own. The pose (arms a little out, elbows a little bent) is meant as the rest pose.

Pipeline (CONTRIBUTING.md, section 5): metres, Z up, front +X, the pivot on the floor on the axis of the
character's capsule. Everything stays inside its 35 cm radius and 1.5 m height; only the soles' corners and the tall
antenna's tip pass its rounded ends, by a few centimetres. Hob's left is Blender's +Y and, since the importer flips
Y, Unreal's -Y, which is left there too: Hob isn't mirrored. No collision: the character's capsule is what the player
bumps into. The normals are weighted, so import them; don't recompute them.

Material slots:
    MI_Hob              everything but the eyes: the three textures
    MI_Prop_HobEyes     the eyes: a stand-in. BP_Hob overrides this slot with M_HobEyes (Art/README.md)
"""

import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from vestige_art import geometry as geo  # noqa: E402
from vestige_art import materials  # noqa: E402
from vestige_art.plates import Part, Skin, along, circle, facet, join, ring, rounded_square, smooth_stations  # noqa: E402
from vestige_art.run import run  # noqa: E402
from vestige_art.surfaces import Surfaces, bake  # noqa: E402

NAME = "SM_Hob"
SURFACES = ("Cream", "Slate", "Orange", "Olive", "Metal", "Bronze", "Bolt", "Leather", "Rag", "Drape", "Glass", "Rubber")
EYES = "MI_Prop_HobEyes"
TEXTURE_SIZE = 2048
BAKE_SAMPLES = 16
BUDGET_REASON = ("the game's main character, seen up close in every talk; there is one Hob, and with Nanite the cost follows the pixels it "
                 "covers, not the count")

# The joints, in metres, for Hob's left (+Y); the right side mirrors them.
JOINTS = {
    "waist": Vector((0.0, 0.0, 0.86)),
    "neck": Vector((-0.010, 0.0, 1.170)),
    "head": Vector((-0.010, 0.0, 1.235)),
    "shoulder": Vector((0.0, 0.212, 1.112)),
    "elbow": Vector((-0.020, 0.250, 0.890)),
    "wrist": Vector((0.030, 0.268, 0.665)),
    "hip": Vector((0.0, 0.085, 0.745)),
    "knee": Vector((0.012, 0.098, 0.468)),
    "ankle": Vector((-0.015, 0.104, 0.108)),
}
LEFT, RIGHT = 1.0, -1.0
SIDEWAYS = Vector((0, 1, 0))
HEAD_MIDDLE = Vector((0.002, 0.0, 1.343))


def joint(name, side=LEFT):
    j = JOINTS[name]
    return Vector((j.x, j.y * side, j.z))


def limb_matrix(start, end):
    """From a limb's own space, the start joint at the origin and the limb hanging down -Z with its front toward +X,
    to where the limb is."""
    up = (start - end).normalized()
    side = up.cross(Vector((1, 0, 0))).normalized()
    return Matrix.Translation(start) @ Matrix((side.cross(up), side, up)).transposed().to_4x4()


def forward(place):
    """The matrix for parts that are built along the X axis (the head, the feet): their own Z is Hob's front, their X is
    Hob's left and their Y is up."""
    return Matrix.Translation(place) @ Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))


def bump(angle, middle, width):
    """1 at an angle, falling off smoothly to both sides: for arched plate edges."""
    away = (angle - middle + 180.0) % 360.0 - 180.0
    return math.exp(-(away / width) ** 2)


def blob(place, centre, size):
    """Over 0.5 inside an ellipsoid and evenly less away from it: where a patch of the second paint is."""
    away = Vector((p - c) / s for p, c, s in zip(place, centre, size)).length
    return 1.5 - away


def panel(place, centre, size):
    """Like blob, but with straight sides: paint that follows a plate."""
    return 1.5 - max(abs(p - c) / s for p, c, s in zip(place, centre, size))


def wheel(part, radius, width, place=(0, 0, 0), axis=SIDEWAYS, rim="Bronze", sides=16):
    """A joint: a barrel with a rimmed cap and a hub at both ends."""
    for sign in (1, -1):
        matrix = along(Vector(place), axis * sign)
        half = width / 2
        part.turned([(0.74 * radius, 0.0), (0.74 * radius, 0.34 * half), (0.86 * radius, 0.40 * half), (0.86 * radius, 0.58 * half)],
                    "Metal", sides, matrix, 0.6)
        part.turned([(0.86 * radius, 0.58 * half), (radius, 0.61 * half), (radius, 0.94 * half), (0.95 * radius, half), (0.78 * radius, half),
                     (0.74 * radius, 0.95 * half), (0.74 * radius, 0.80 * half)], rim, sides, matrix, 0.8)
        part.turned([(0.74 * radius, 0.80 * half), (0.48 * radius, 0.80 * half), (0.46 * radius, 0.86 * half), (0.46 * radius, 0.93 * half),
                     (0.41 * radius, 0.97 * half), (0.24 * radius, 0.97 * half)], "Metal", sides, matrix)
        part.turned([(0.24 * radius, 0.94 * half), (0.24 * radius, 1.03 * half), (0.19 * radius, 1.07 * half), (0, 1.07 * half)], "Bolt", 6, matrix)


def piston(part, start, end, radius, sleeve=0.55, slot="Metal"):
    """A hydraulic strut: a thick sleeve from the start, a thin bright rod to the end."""
    start, end = Vector(start), Vector(end)
    middle = start.lerp(end, sleeve)
    part.rod(start, middle, radius, slot, 8)
    part.rod(middle - (end - start).normalized() * 0.006, middle, radius * 1.22, "Bronze", 8)
    part.rod(middle, end, radius * 0.58, "Metal", 6)


# ---------------------------------------------------------------------------
# Head

def build_head(slots):
    outline = rounded_square(3.5, 36)
    back = smooth_stations([(-0.130, 0.062, 0.052, 0, 0.010), (-0.112, 0.103, 0.085, 0, 0.008), (-0.070, 0.136, 0.110, 0, 0.003),
                            (-0.010, 0.148, 0.118), (0.034, 0.149, 0.119)], 3)
    skull = Skin(outline, back)
    parts = []

    # The back half of the shell, with the hollow at the nape cut out of it.
    shell = Part(slots)
    outside = [(-0.1335, 0.050, 0.041, 0, 0.010)] + back
    shell.loft([ring(outline, *r) for r in outside] + [ring(outline, z, x - 0.007, y - 0.007, *middle) for z, x, y, *middle in back[:1:-1]],
               "Cream", (True, True), 1.35)
    hollow = Part(slots)
    hollow.block((-0.066, -0.200, -0.200), (0.066, 0.030, -0.040), "Metal", soft=0.024, segments=4)
    shell.carve(hollow)
    shell.paint(lambda p: max(0.5 - 25 * (p.z + 0.045 + 0.030 * math.sin(9 * p.x)), blob(p, (-0.13, 0.03, 0.0), (0.05, 0.09, 0.07)),
                              blob(p, (0.05, 0.12, 0.0), (0.05, 0.04, 0.035))))
    parts.append(shell)

    # The front frame: out to the brow, over the flat rim round the face and in to the screen.
    front = Part(slots, 0.03)
    front.loft([ring(outline, *r) for r in ((0.034, 0.140, 0.110), (0.0385, 0.147, 0.117), (0.041, 0.149, 0.119), (0.080, 0.148, 0.118),
                                            (0.101, 0.1445, 0.1145), (0.114, 0.138, 0.108), (0.1205, 0.130, 0.100), (0.1225, 0.122, 0.092),
                                            (0.1225, 0.115, 0.085))], "Cream", detail=1.35)
    front.loft([ring(outline, *r) for r in ((0.1225, 0.115, 0.085), (0.1255, 0.1135, 0.0835), (0.1255, 0.1105, 0.0805), (0.121, 0.1085, 0.0785),
                                            (0.106, 0.1065, 0.0765))], "Bronze")
    front.paint(lambda p: max(blob(p, (-0.145, -0.03, 0.06), (0.03, 0.10, 0.035)), blob(p, (-0.09, 0.115, 0.055), (0.06, 0.03, 0.03))))
    front_skin = Skin(outline, [(0.041, 0.149, 0.119), (0.080, 0.148, 0.118), (0.101, 0.1445, 0.1145), (0.114, 0.138, 0.108)])
    front.bolts(front_skin, [(a, 0.100) for a in (40, 66, 114, 140, 220, 246, 294, 320)] + [(a, 0.052) for a in (24, 90, 156, 204, 270, 336)], 0.0042)
    shell_bolts = Part(slots)
    shell_bolts.bolts(skull, [(a, 0.022) for a in (30, 60, 90, 120, 150, 212, 328)] + [(a, -0.075) for a in (20, 160)], 0.0042)
    parts += [front, shell_bolts]

    # What the seam and the hollow show: a dark inner skull, the spine's top, two struts and hoses.
    inner = Part(slots)
    inner.loft([ring(outline, *r) for r in ((-0.040, 0.100, 0.085, 0, 0.012), (-0.020, 0.134, 0.106), (0.060, 0.140, 0.110))], "Metal", (True, False), 0.25)
    for x in (-0.034, 0.0, 0.034):
        inner.turned([(0.0, 0.0), (0.012, 0.0), (0.014, 0.004), (0.014, 0.020), (0.011, 0.024), (0.011, 0.034), (0.014, 0.038), (0.014, 0.060), (0, 0.062)],
                     "Bronze" if x == 0 else "Metal", 12, along((x, -0.052, -0.064), (0, 1, 0.12)))
        inner.cable([(x * 0.9, -0.045, -0.066), (x * 1.1, -0.075, -0.082), (x * 0.9, -0.110, -0.060), (x * 0.7, -0.150, -0.020)], 0.0065, "Rubber")
    inner.block((-0.050, 0.004, -0.068), (0.050, 0.022, -0.040), "Metal", 0.004)
    parts.append(inner)

    # The screen: a shallow dome of dark glass. The eyes follow it, a hair in front.
    def dome(x, y):
        return 0.1165 - 0.62 * x * x - 0.75 * y * y

    def on_dome(points, lift):
        return [Vector((x, y, dome(x, y) + lift)) for x, y in points]
    face = Part(slots)
    face.loft([on_dome([(u * 0.1090 * s, v * 0.0790 * s) for u, v in outline], 0.0) for s in (1.0, 0.8, 0.6, 0.4, 0.2)], "Glass", (False, True), 1.3)
    for side in (LEFT, RIGHT):
        pill = [(0.0135 * u, 0.0135 * v + math.copysign(0.0235, v) if abs(v) > 1e-6 else 0.0) for u, v in circle(24)]
        pill = [(0.050 * side + x, 0.002 + y) for x, y in pill]
        middle = Vector((0.050 * side, 0.002))
        grown = [[(middle.x + (x - middle.x) * s, middle.y + (y - middle.y) * s) for x, y in pill] for s in (1.0, 0.97)]
        face.loft([on_dome(grown[0], 0.0), on_dome(grown[0], 0.0010), on_dome(grown[1], 0.0016)], EYES, (False, True))
    parts.append(face)

    # The face is a little narrower at the jaw than at the brow.
    for part in parts:
        for vert in part.bm.verts:
            vert.co.x *= 1.0 + 0.55 * vert.co.y
        part.placed(forward(HEAD_MIDDLE))

    # Ears, antennas and their leads.
    for side in (LEFT, RIGHT):
        ear = Part(slots)
        out = along((0, 0, 0), SIDEWAYS)
        ear.turned([(0.056, 0.136), (0.056, 0.150), (0.052, 0.154), (0.045, 0.154)], "Metal", 24, out)
        ear.turned([(0.047, 0.150), (0.049, 0.157), (0.049, 0.170), (0.045, 0.175), (0.037, 0.175), (0.034, 0.171), (0.034, 0.166)], "Bronze", 24, out)
        ear.turned([(0.034, 0.166), (0.024, 0.166), (0.022, 0.172), (0.022, 0.178), (0.018, 0.181), (0, 0.181)], "Metal", 20, out)
        if side < 0:
            ear.mirrored()
        ear.placed(Matrix.Translation(HEAD_MIDDLE + Vector((-0.012, 0, -0.002))))
        parts.append(ear)
    tall = Part(slots)
    foot = HEAD_MIDDLE + Vector((-0.040, 0.172, 0.018))
    tall.block(foot + Vector((-0.011, -0.013, -0.012)), foot + Vector((0.011, 0.010, 0.012)), "Metal", 0.003)
    tall.turned([(0.0085, 0.0), (0.0085, 0.026), (0.0065, 0.030), (0.0065, 0.044), (0.0078, 0.046), (0.0078, 0.054), (0.0050, 0.057)], "Metal", 10,
                Matrix.Translation(foot))
    tall.turned([(0.0046, 0.054), (0.0038, 0.124), (0.0062, 0.126), (0.0062, 0.136), (0.0040, 0.139), (0, 0.139)], "Orange", 10, Matrix.Translation(foot))
    tall.cable([foot + Vector((0.0, 0.004, -0.010)), foot + Vector((-0.010, 0.010, -0.050)), foot + Vector((-0.012, -0.030, -0.105)),
                foot + Vector((0.000, -0.085, -0.130))], 0.0030, "Rubber", 6)
    short = Part(slots)
    foot = HEAD_MIDDLE + Vector((-0.040, -0.172, 0.012))
    lean = along(foot, (-0.12, -0.10, 1.0))
    short.block(foot + Vector((-0.010, -0.010, -0.012)), foot + Vector((0.010, 0.013, 0.010)), "Metal", 0.003)
    short.turned([(0.0070, 0.0), (0.0070, 0.022), (0.0048, 0.026), (0.0048, 0.040), (0.0028, 0.044), (0.0018, 0.098), (0, 0.099)], "Metal", 8, lean)
    short.cable([foot + Vector((0.0, -0.004, -0.010)), foot + Vector((0.006, -0.012, -0.055)), foot + Vector((0.010, 0.030, -0.110)),
                 foot + Vector((0.020, 0.075, -0.128))], 0.0030, "Rubber", 6)
    return parts + [tall, short]


def build_neck(slots):
    neck = Part(slots)
    low, high = JOINTS["neck"].z - 0.02, JOINTS["head"].z + 0.045
    profile = [(0.047, low)]
    z = low + 0.012
    while z < high - 0.014:
        profile += [(0.044, z), (0.036, z + 0.003), (0.036, z + 0.007), (0.044, z + 0.010)]
        z += 0.0135
    neck.turned(profile + [(0.040, high)], "Metal", 16, Matrix.Translation((-0.010, 0, 0)), 0.8)
    for side in (LEFT, RIGHT):
        piston(neck, (0.030, 0.046 * side, 1.165), (0.026, 0.038 * side, 1.250), 0.0075)
        neck.cable([(-0.070, 0.035 * side, 1.280), (-0.088, 0.045 * side, 1.235), (-0.080, 0.060 * side, 1.195),
                    (-0.055, 0.066 * side, 1.160)], 0.0060, "Rubber")
        neck.cable([(0.010, 0.058 * side, 1.245), (0.022, 0.070 * side, 1.215), (0.020, 0.074 * side, 1.190), (0.010, 0.070 * side, 1.165)], 0.0040, "Bronze")
    return [neck]


# ---------------------------------------------------------------------------
# Body

CHEST = Skin(facet(0.42, 0.06), [(0.905, 0.084, 0.112), (0.932, 0.101, 0.133), (1.000, 0.117, 0.157), (1.080, 0.121, 0.166),
                                 (1.130, 0.113, 0.161), (1.165, 0.096, 0.140), (1.186, 0.074, 0.110)])
BELT = Skin(facet(0.55, 0.30), [(0.800, 0.096, 0.130), (0.900, 0.096, 0.130)])
ARM_HOLE = Vector((0.0, 0.0, 1.100))


def build_chest(slots):
    parts = []
    dark = Part(slots)
    dark.wrap(Skin(CHEST.outline, [(z, x - 0.007, y - 0.007) for z, x, y, _, _ in CHEST.stations]), "Metal", cap=(True, True), detail=0.25)
    parts.append(dark)

    def armhole(radius):
        cutter = Part(slots)
        cutter.rod(ARM_HOLE - SIDEWAYS * 0.3, ARM_HOLE + SIDEWAYS * 0.3, radius, "Metal", 32, soft=0.0001)
        return cutter

    front = Part(slots, 0.02)
    front.plate(CHEST, "Cream", (-37, 37), 0.905, 1.150, 0.006, most=12, step=0.045)
    front.paint(lambda p: blob(p, (0.12, 0.10, 0.93), (0.05, 0.035, 0.03)))
    yoke = Part(slots, -0.02)
    yoke.plate(CHEST, "Cream", (-37, 37), 1.1535, 1.186, 0.006)
    yoke.paint(lambda p: blob(p, (0.09, 0.08, 1.17), (0.05, 0.05, 0.05)))
    back = Part(slots, -0.03)
    back.plate(CHEST, "Cream", (143, 217), 0.905, 1.186, 0.006, most=14, step=0.050)
    back.paint(lambda p: blob(p, (-0.1, -0.09, 0.94), (0.06, 0.05, 0.05)))
    parts += [front, yoke, back]
    for side in (LEFT, RIGHT):
        upper = Part(slots, 0.01 * side)
        upper.plate(CHEST, "Cream", (38.2, 141.8), 1.0035, 1.186, 0.006, soft=0.0)
        upper.carve(armhole(0.066))
        upper.paint(lambda p: max(blob(p, (0.06, 0.12, 1.17), (0.05, 0.06, 0.03)), blob(p, (-0.09, 0.13, 1.03), (0.04, 0.05, 0.04))) if side > 0
                    else blob(p, (-0.07, 0.13, 1.16), (0.06, 0.06, 0.035)))
        lower = Part(slots)
        lower.plate(CHEST, "Slate" if side > 0 else "Cream", (38.2, 141.8), 0.905, 1.000, 0.006)
        # The socket behind the hole: rings going in, and the shaft that carries the arm.
        socket = Part(slots)
        turn = along(ARM_HOLE + SIDEWAYS * 0.128, SIDEWAYS)
        socket.turned([(0.070, 0.0), (0.070, 0.026), (0.066, 0.031), (0.060, 0.031), (0.057, 0.026), (0.057, 0.018), (0.050, 0.018),
                       (0.048, 0.024), (0.043, 0.024), (0.041, 0.016), (0.034, 0.016)], "Metal", 24, turn)
        socket.turned([(0.036, 0.010), (0.036, 0.030), (0.032, 0.034), (0.026, 0.034), (0.026, 0.070)], "Metal", 24, turn)
        socket.turned([(0.0295, 0.036), (0.0295, 0.044), (0.026, 0.046)], "Bronze", 24, turn)
        socket.bolts(CHEST, [(a, 1.016) for a in (46, 134)] + [(a, z) for a in (43, 137) for z in (1.150,)] + [(66, 1.172), (114, 1.172)], 0.0045)
        socket.bolts(CHEST, [(a, z) for a in (45, 90, 135) for z in (0.922, 0.986)], 0.0045)
        for part in (upper, lower, socket):
            parts.append(part.mirrored() if side < 0 else part)
    trim = Part(slots)
    trim.bolts(CHEST, [(a, z) for a in (-34, 34) for z in (0.922, 0.985, 1.060, 1.135)] + [(a, 0.918) for a in (-16, 16)] + [(24, 1.128), (24, 0.945)]
               + [(a, 1.170) for a in (-24, 0, 24)] + [(a, z) for a in (147, 213) for z in (0.925, 1.0, 1.08, 1.150)], 0.0045)
    parts.append(trim)

    # The olive door on the front, with its slot and latch.
    door = Part(slots, 0.02)
    door.plate(CHEST, "Olive", (-29, 16), 0.952, 1.122, 0.006, lift=0.005, soft=0.002, most=8, step=0.025)
    door.bolts(CHEST, [(a, z) for a in (-26, 13) for z in (0.965, 1.109)], 0.0042, 0.005)
    door.paint(lambda p: max(blob(p, (0.12, -0.075, 0.958), (0.03, 0.022, 0.016)), blob(p, (0.12, 0.030, 1.118), (0.03, 0.018, 0.012))))
    grip = Part(slots)
    grip.block((0.105, -0.040, 1.074), (0.1275, 0.004, 1.092), "Metal", 0.0035)
    grip.block((0.105, -0.034, 1.0795), (0.1290, -0.002, 1.0865), "Rubber", 0.0012)
    grip.block((0.095, -0.030, 0.915), (0.1175, 0.000, 0.943), "Bronze", 0.003)
    grip.rod((0.112, -0.015, 0.929), (0.1215, -0.015, 0.929), 0.0070, "Metal", 12)
    parts += [door, grip]

    # The collar, higher at the back.
    collar = Part(slots, -0.02)
    round_ = rounded_square(2.5, 32)
    collar.loft([ring(round_, *r) for r in ((1.168, 0.096, 0.124, -0.008), (1.180, 0.094, 0.121, -0.008), (1.196, 0.087, 0.112, -0.009),
                                            (1.2005, 0.082, 0.107, -0.009), (1.2005, 0.076, 0.100, -0.009), (1.196, 0.073, 0.097, -0.009))], "Cream")
    collar.loft([ring(round_, *r) for r in ((1.196, 0.073, 0.097, -0.009), (1.170, 0.068, 0.090, -0.009), (1.166, 0.040, 0.050, -0.009))], "Metal", detail=0.5)
    collar.bolts(Skin(round_, [(1.180, 0.094, 0.121, -0.008), (1.196, 0.087, 0.112, -0.009)]), [(a, 1.188) for a in range(15, 360, 30)])
    for vert in collar.bm.verts:
        vert.co.z += 0.10 * max(0.0, -vert.co.x)
    collar.paint(lambda p: blob(p, (-0.05, -0.10, 1.19), (0.06, 0.05, 0.04)))
    return parts + [collar]


def build_waist(slots):
    core = Part(slots)
    ribs = [(0.055, 0.835)]
    for z in (0.846, 0.862, 0.878, 0.894):
        ribs += [(0.070, z), (0.078, z + 0.003), (0.078, z + 0.008), (0.070, z + 0.011)]
    core.turned(ribs + [(0.060, 0.912)], "Rubber", 24, Matrix.Diagonal((1.0, 1.25, 1.0, 1.0)), 0.8)
    for side in (LEFT, RIGHT):
        piston(core, (0.070, 0.066 * side, 0.835), (0.080, 0.078 * side, 0.925), 0.0085)
        piston(core, (-0.066, 0.070 * side, 0.835), (-0.078, 0.082 * side, 0.925), 0.0085)
        core.cable([(0.055, 0.030 * side, 0.830), (0.088, 0.036 * side, 0.858), (0.090, 0.028 * side, 0.888), (0.070, 0.022 * side, 0.922)], 0.0055, "Bronze")
        core.cable([(-0.050, 0.030 * side, 0.830), (-0.086, 0.020 * side, 0.862), (-0.088, 0.034 * side, 0.892),
                    (-0.070, 0.040 * side, 0.922)], 0.0055, "Rubber")
        core.cable([(0.010, 0.085 * side, 0.830), (0.020, 0.112 * side, 0.868), (0.000, 0.114 * side, 0.895), (0.000, 0.090 * side, 0.922)], 0.0050, "Rubber")

    hips = Part(slots)
    hips.wrap(Skin(facet(0.40, 0.12),
                   [(0.690, 0.036, 0.034), (0.715, 0.056, 0.052), (0.760, 0.070, 0.086), (0.835, 0.082, 0.112), (0.846, 0.076, 0.104)]),
              "Metal", cap=(True, True))
    hips.block((-0.088, -0.034, 0.762), (-0.062, 0.034, 0.818), "Metal", 0.005)
    hips.block((0.062, -0.030, 0.720), (0.082, 0.030, 0.800), "Metal", 0.005)
    hips.bolts(Skin(circle(16), [(0.7, 0.090, 0.1), (0.9, 0.090, 0.1)]), [(180 + a, z) for a in (-14, 14) for z in (0.774, 0.806)], 0.0045)

    belt = Part(slots)
    belt.plate(BELT, "Leather", low=0.834, high=0.872, thick=0.007, lift=0.002, soft=0.0015)
    for angle in (24, 100, 172, 232, 262):
        belt.plate(BELT, "Metal", (angle - 4, angle + 4), 0.830, 0.876, 0.004, lift=0.005)
        belt.bolts(BELT, [(angle, 0.853)], 0.005, 0.005)
    return [core, hips, belt]


def build_pouch(slots, angle, width, depth, height, top, tone=0.0, slot="Leather"):
    """A pouch hanging on the belt: a soft box, a flap over it, a strap and a stud."""
    pouch = Part(slots, tone)
    half = width / 2

    def swell(co):
        return Vector((co.x, co.y * (1.0 if co.z > -height / 2 else 0.93), co.z))
    pouch.block((0.0, -half, -height), (depth, half, 0.0), slot, 0.007, 3, shape=swell)
    pouch.block((-0.002, -half - 0.003, -0.38 * height), (depth + 0.004, half + 0.003, 0.004), slot, 0.005, 2)
    pouch.block((depth - 0.002, -0.0075, -0.66 * height), (depth + 0.0065, 0.0075, -0.02), slot, 0.002, 1)
    pouch.block((depth + 0.002, -0.010, -0.52 * height), (depth + 0.0085, 0.010, -0.36 * height), "Bronze", 0.002, 1)
    pouch.bolt((depth + 0.0085, 0.0, -0.44 * height), (1, 0, 0), 0.004)
    outward = BELT.normal(angle, 0.85)
    turn = math.atan2(outward.y, outward.x)
    return pouch.placed(Matrix.Translation(BELT.at(angle, 0.85) + Vector((0, 0, top - 0.85)) + outward * 0.004) @ Matrix.Rotation(turn, 4, "Z"))


def build_gear(slots):
    parts = [build_pouch(slots, 36, 0.054, 0.034, 0.105, 0.842, 0.04), build_pouch(slots, 64, 0.050, 0.038, 0.118, 0.848, -0.03),
             build_pouch(slots, 92, 0.052, 0.034, 0.100, 0.842, 0.02), build_pouch(slots, 226, 0.062, 0.040, 0.100, 0.866, -0.02),
             build_pouch(slots, 258, 0.052, 0.036, 0.086, 0.850, 0.05)]

    # Two phials with a shared cap behind the middle pouch, and a torch.
    kit = Part(slots)
    out = BELT.normal(64, 0.85)
    foot = BELT.at(64, 0.85) + out * 0.022
    across = Vector((-out.y, out.x, 0))
    for shift in (-0.011, 0.011):
        kit.rod(foot + across * shift, foot + across * shift + Vector((0, 0, 0.052)), 0.0085, "Metal", 12)
    turn = Matrix.Translation(foot) @ Matrix.Rotation(math.atan2(out.y, out.x), 4, "Z")
    kit.block((-0.015, -0.025, 0.034), (0.015, 0.025, 0.062), "Bronze", 0.004, matrix=turn)
    foot = BELT.at(92, 0.85) + BELT.normal(92, 0.85) * 0.020
    kit.turned([(0.010, -0.01), (0.010, 0.022), (0.014, 0.028), (0.014, 0.046), (0.011, 0.049), (0, 0.049)], "Metal", 14, along(foot, (0.1, 0.12, 1)))
    # A loop of hose and a hook under the pouches at the back.
    kit.cable([BELT.at(200, 0.84) + Vector((-0.010, 0, 0)), Vector((-0.135, -0.040, 0.765)), Vector((-0.130, -0.085, 0.750)),
               BELT.at(236, 0.80) + Vector((-0.02, -0.01, 0))], 0.0050, "Bronze")
    parts.append(kit)

    # The apron: from the belt over the right thigh, flaring, with soft folds.
    def apron(u, v, lift=0.0):
        angle = -80 + 92 * u
        outward = BELT.normal(angle, 0.85)
        fold = 0.0100 * v * math.sin(2 * math.pi * (2.2 * u + 0.12 + 0.10 * v)) + 0.0045 * v * math.sin(2 * math.pi * (5.1 * u + 0.4 - 0.4 * v))
        fold += 0.0025 * math.sin(2 * math.pi * (1.7 * v + 1.3 * u))      # creases across, where Hob has knelt
        sag = 0.012 + 0.046 * v ** 0.8 + fold + lift
        return BELT.at(angle, 0.85) + outward * sag + Vector((0, -0.004 * v, 0.030 - 0.290 * v + (0.007 * math.sin(7.0 * u + 1.0) - 0.006 * u) * v))
    skirt = Part(slots)
    skirt.cloth(apron, 0.200, 0.290, 20, 12, "Leather", 0.0035)

    def pocket(u, v):
        bulge = 0.007 * math.sin(math.pi * min(1, 1.15 * v)) * math.sin(math.pi * u)
        return apron(0.30 + 0.46 * u, 0.33 + 0.38 * v, 0.0045 + bulge + 0.004 * (1 - v))
    skirt.cloth(pocket, 0.095, 0.110, 10, 7, "Leather", 0.0045)
    for sheet, places in ((apron, ((0.05, 0.035), (0.95, 0.035), (0.33, 0.035), (0.66, 0.035), (0.04, 0.965), (0.96, 0.965))),
                          (pocket, ((0.05, 0.06), (0.95, 0.06), (0.05, 0.94), (0.95, 0.94)))):
        for u, v in places:
            outward = (sheet(u, v + 0.02) - sheet(u, v - 0.02)).cross(sheet(u + 0.02, v) - sheet(u - 0.02, v))
            skirt.bolt(sheet(u, v), outward.normalized(), 0.0042, "Bronze")
    parts.append(skirt)
    tools = Part(slots)

    def tool(u, reach, radius, slot, head):
        foot, top = apron(u, 0.40, 0.007), apron(u, 0.33, 0.009)
        up = (top - foot).normalized()
        tools.rod(foot, top + up * reach, radius, slot, 10)
        if head:
            tools.rod(top + up * (reach - 0.002), top + up * (reach + 0.012), radius * 1.25, head, 10)
    tool(0.38, 0.030, 0.0050, "Metal", "Bronze")
    tool(0.47, 0.044, 0.0035, "Metal", None)
    tool(0.56, 0.026, 0.0060, "Orange", None)
    tool(0.66, 0.036, 0.0045, "Bronze", "Metal")
    parts.append(tools)

    # Two cloths thrown over the belt at the back: a rag in folds on a longer, torn drape.
    def hanging(first, last, length, folds, deep, base, slant=0.0, phase=0.0):
        def shape(u, v):
            angle = first + (last - first) * u
            outward = BELT.normal(angle, 0.85)
            over = min(1.0, v / 0.10)      # the first tenth goes up behind the belt and over it
            # Folds of uneven width and depth that lean and part on the way down.
            along_u = u + 0.11 * math.sin(2 * math.pi * (1.1 * u + phase)) + 0.10 * v * math.sin(2 * math.pi * (0.8 * u + 2.0 * phase + 0.3))
            size = 0.65 + 0.45 * math.sin(2 * math.pi * (1.3 * u + 0.5 * v + 3.0 * phase))
            swell = size * math.sin(2 * math.pi * (folds * along_u + phase)) + 0.30 * math.sin(2 * math.pi * (2.6 * folds * along_u + 0.7 * v))
            fold = deep * (0.55 + 0.45 * v) * over * swell
            out = -0.010 + (base + 0.010) * math.sin(0.5 * math.pi * over) + 0.030 * v * v + fold
            z = 0.866 + (0.020 + 0.6 * fold) * math.sin(math.pi * min(1.0, over * 0.62)) - length * max(0.0, v - 0.06) * (1 + slant * (u - 0.5))
            return BELT.at(angle, 0.85) + outward * out + Vector((0, 0, z - 0.85))
        return shape

    def torn(seed, depth):
        return lambda u: 1.0 - depth * (0.5 + 0.28 * math.sin(23 * u + seed) + 0.22 * math.sin(61 * u + 2.1 * seed))
    cloths = Part(slots)
    cloths.cloth(hanging(146, 206, 0.360, 3.2, 0.0140, 0.018, 0.05, 0.1), 0.150, 0.360, 32, 14, "Drape", 0.0025, hem=torn(1.0, 0.09))
    cloths.cloth(hanging(110, 163, 0.215, 2.7, 0.0170, 0.036, 0.25, 0.3), 0.150, 0.215, 32, 11, "Rag", 0.0035, hem=torn(4.0, 0.06))
    cloths.cloth(hanging(106, 142, 0.265, 1.8, 0.0100, 0.015, -0.10, 0.7), 0.100, 0.265, 20, 11, "Rag", 0.0035, hem=torn(2.3, 0.06))
    parts.append(cloths)
    return parts


def build_pack(slots):
    parts = []
    pack = Part(slots, -0.02)
    pack.plate(CHEST, "Olive", (155, 205), 0.945, 1.150, 0.016, lift=0.016, soft=0.004, most=9, step=0.035)
    pack.plate(CHEST, "Metal", (163, 197), 1.060, 1.138, 0.006, lift=0.020, soft=0.002)
    pack.paint(lambda p: max(blob(p, (-0.135, 0.05, 0.96), (0.04, 0.02, 0.03)), blob(p, (-0.135, -0.055, 1.12), (0.04, 0.018, 0.025))))
    pack.bolts(CHEST, [(a, z) for a in (158, 202) for z in (0.958, 1.050, 1.138)], 0.0045, 0.016)
    for z in (1.078, 1.090, 1.102, 1.114):
        pack.block((-0.1445, -0.018, z), (-0.136, 0.022, z + 0.006), "Rubber", 0.0012, 1)
    straps = Part(slots)
    for side in (LEFT, RIGHT):
        angles = sorted((180 - 34 * side, 180 - 45 * side))
        straps.plate(CHEST, "Leather", angles, 0.945, 1.184, 0.0045, lift=0.0055, soft=0.0012)
        for z in (0.985, 1.085):
            straps.plate(CHEST, "Bronze", (angles[0] - 1.5, angles[1] + 1.5), z, z + 0.024, 0.004, lift=0.0095, soft=0.0012)
            straps.plate(CHEST, "Leather", (angles[0] + 2.0, angles[1] - 2.0), z + 0.006, z + 0.018, 0.004, lift=0.0110, soft=0.0008)
        straps.plate(CHEST, "Leather", sorted((180 - 20 * side, 180 - 45 * side)), 1.022, 1.040, 0.0045, lift=0.0180 if side > 0 else 0.0175, soft=0.0012)

    # The canister, on two brackets, with a valve and a hose into the pack.
    can = Part(slots, 0.03)
    middle = Matrix.Translation((-0.172, -0.030, 0.0))
    can.turned([(0, 0.888), (0.014, 0.888), (0.030, 0.893), (0.037, 0.903), (0.038, 0.912)], "Metal", 24, middle)
    can.turned([(0.038, 0.912), (0.0365, 0.914), (0.0365, 0.996), (0.038, 0.998)], "Olive", 24, middle)
    can.turned([(0.038, 0.998), (0.0390, 1.000), (0.0390, 1.010), (0.037, 1.013), (0.034, 1.025), (0.024, 1.036), (0.016, 1.040),
                (0.016, 1.046)], "Metal", 24, middle)
    for z in (0.934, 0.978):
        can.turned([(0.0365, z - 0.0015), (0.0385, z), (0.0385, z + 0.010), (0.0365, z + 0.0115)], "Bronze", 24, middle)
    can.turned([(0.019, 1.044), (0.019, 1.056), (0.013, 1.059), (0.013, 1.068), (0.016, 1.070), (0.016, 1.080), (0.012, 1.083), (0, 1.083)],
               "Bronze", 14, middle)
    can.rod((-0.172, -0.030, 1.064), (-0.172, -0.062, 1.064), 0.0060, "Metal", 10)
    can.turned([(0, 0.0), (0.012, 0.0), (0.012, 0.006), (0.009, 0.008), (0, 0.008)], "Orange", 10, along((-0.172, -0.058, 1.064), (0, -1, 0)))
    for z in (0.931, 0.975):
        can.block((-0.150, -0.046, z), (-0.112, -0.014, z + 0.016), "Metal", 0.003)
    can.cable([(-0.172, -0.020, 1.064), (-0.170, 0.012, 1.066), (-0.158, 0.034, 1.045), (-0.134, 0.036, 1.018)], 0.0050, "Rubber")
    can.cable([(-0.172, -0.030, 0.892), (-0.170, -0.026, 0.868), (-0.140, -0.020, 0.858), (-0.085, -0.020, 0.880)], 0.0045, "Rubber")
    can.paint(lambda p: max(blob(p, (-0.21, -0.03, 0.918), (0.03, 0.03, 0.010)), blob(p, (-0.17, 0.0, 0.985), (0.03, 0.02, 0.02))))
    return parts + [pack, straps, can]


# ---------------------------------------------------------------------------
# Arms

def build_arm(slots, side):
    """One arm, built as a left one in the space of each limb and mirrored for the right. The left one is made of spare
    parts: a bare shoulder, a slate sleeve and an orange forearm."""
    spare = side > 0
    shoulder, elbow, wrist = (joint(n, side) for n in ("shoulder", "elbow", "wrist"))
    upper, lower = limb_matrix(shoulder, elbow), limb_matrix(elbow, wrist)
    long, short = (shoulder - elbow).length, (elbow - wrist).length
    made = []

    top = Part(slots)
    top.rod((0, -0.050, 0.0), (0, -0.014, 0.0), 0.024, "Metal", 16)
    wheel(top, 0.046 if spare else 0.038, 0.066 if spare else 0.056)
    top.block((-0.022, -0.020, -0.066), (0.022, 0.020, -0.018), "Metal", 0.005)
    top.rod((0, 0, -0.060), (0, 0, -long + 0.030), 0.0215, "Metal", 16)
    for x in (-0.024, 0.024):
        piston(top, (x, 0.010, -0.060), (x * 0.95, 0.006, -long + 0.028), 0.0075)
    top.cable([(-0.020, 0.020, -0.030), (-0.040, 0.030, -0.080), (-0.042, 0.022, -0.150), (-0.024, 0.012, -long + 0.010)], 0.0042, "Rubber")
    made.append((top, upper))
    if spare:
        hood = Part(slots)
        hood.plate(Skin(circle(20), [(-0.020, 0.052, 0.052), (0.020, 0.052, 0.052)]), "Slate", (30, 150), -0.018, 0.018, 0.005, soft=0.0015, most=15)
        hood.placed(along((0, 0, 0), SIDEWAYS))
        made.append((hood, upper))
        sleeve = Part(slots, 0.03)
        skin = Skin(facet(0.55, 0.30), [(-0.178, 0.0400, 0.0385), (-0.165, 0.0425, 0.0410), (-0.095, 0.0430, 0.0415), (-0.082, 0.0405, 0.0390)])
        sleeve.plate(skin, "Slate", (-126, 230), thick=0.005, inside="Metal", soft=0.0016, most=12)
        sleeve.bolts(skin, [(a, z) for a in (-110, -40, 30, 100, 170, 214) for z in (-0.166, -0.094)], 0.0042)
        made.append((sleeve, upper))
    else:
        pad = Part(slots, 0.02)
        skin = Skin(rounded_square(2.7, 32),
                    smooth_stations([(-0.170, 0.046, 0.043, 0, 0.004), (-0.110, 0.053, 0.050, 0, 0.004), (-0.030, 0.060, 0.056, 0, 0.002),
                                     (0.022, 0.056, 0.052), (0.048, 0.036, 0.034), (0.057, 0.012, 0.012)], 2))
        pad.plate(skin, "Cream", (-38, 218), lambda a: -0.168 + 0.105 * (1 - bump(a, 90, 78)) + 0.012 * bump(a, 90, 16), 0.057, 0.006,
                  soft=0.0018, inside="Metal", most=12)
        pad.paint(lambda p: max(blob(p, (0.03, 0.03, 0.035), (0.06, 0.05, 0.040)), blob(p, (-0.05, 0.03, -0.02), (0.03, 0.05, 0.05)),
                                blob(p, (0.03, 0.05, -0.15), (0.03, 0.03, 0.02))))
        pad.bolts(skin, [(a, z) for a in (20, 90, 160) for z in (-0.040, 0.020)] + [(a, -0.130) for a in (55, 125)], 0.0045)
        pad.bolt((0, 0, 0.056), (0, 0, 1), 0.0125, "Bronze")
        made.append((pad, upper))

    bend = Part(slots)
    wheel(bend, 0.037, 0.074)
    bend.block((-0.017, -0.017, 0.022), (0.017, 0.017, 0.044), "Metal", 0.004)
    bend.block((-0.018, -0.018, -0.050), (0.018, 0.018, -0.020), "Metal", 0.004)
    made.append((bend, lower))

    sleeve = Part(slots, -0.01)
    skin = Skin(facet(0.46, 0.16),
                [(-0.202, 0.0355, 0.0340), (-0.190, 0.0390, 0.0370), (-0.150, 0.0430, 0.0405), (-0.090, 0.0490, 0.0455),
                 (-0.050, 0.0480, 0.0445), (-0.026, 0.0430, 0.0400)])
    paint = "Orange" if spare else "Cream"

    def cuff(angle):
        return -0.028 - 0.034 * bump(angle, 0, 55)
    sleeve.plate(skin, paint, (-46, 134), -0.202, cuff, 0.005, inside="Metal", soft=0.0016, most=14)
    sleeve.plate(skin, paint, (137, 311), -0.202, cuff, 0.005, inside="Metal", soft=0.0016, most=14)
    sleeve.bolts(skin, [(a, z) for a in (-36, 20, 70, 124, 148, 200, 250, 300) for z in (-0.186, -0.075)] + [(a, -0.130) for a in (124, 148)], 0.0042)
    sleeve.paint((lambda p: max(blob(p, (0.02, 0.03, -0.195), (0.06, 0.05, 0.030)), blob(p, (0.045, -0.01, -0.085), (0.02, 0.025, 0.03)))) if spare else
                 (lambda p: blob(p, (-0.03, 0.035, -0.07), (0.035, 0.03, 0.03))))
    sleeve.rod((0, 0, -0.030), (0, 0, -short + 0.012), 0.024, "Metal", 16, detail=0.6)
    sleeve.turned([(0.026, -0.206), (0.030, -0.203), (0.030, -0.194), (0.026, -0.190)], "Bronze", 18)
    for x in (-0.017, 0.017):
        sleeve.rod((x, 0.016, -0.180), (x, 0.012, -short + 0.002), 0.0050, "Metal", 8)
    made += [(sleeve, lower), (build_hand(slots, side), lower @ Matrix.Translation((0, 0, -short)) @ Matrix.Scale(1.16, 4))]
    parts = []
    for part, matrix in made:
        if side < 0:
            part.mirrored()
        parts.append(part.placed(matrix))
    return parts


def build_hand(slots, side):
    """A half-open hand: a palm, a guard on its back, three-part fingers curling toward the thigh and a thumb."""
    hand = Part(slots)
    hand.turned([(0.019, 0.010), (0.022, 0.006), (0.022, -0.004), (0.017, -0.008)][::-1], "Bronze", 16)
    hand.rod((0, 0, 0.004), (0, 0, -0.016), 0.015, "Metal", 14)

    def taper(co):
        return Vector((co.x * (1.0 if co.z < -0.040 else 0.72), co.y, co.z))
    hand.block((-0.030, -0.0115, -0.068), (0.030, 0.0105, -0.012), "Metal", 0.0045, 2, shape=taper)
    hand.block((-0.026, 0.0085, -0.060), (0.026, 0.0165, -0.020), "Olive" if side > 0 else "Cream", 0.0035, 2, shape=taper)
    hand.bolt((0.018, 0.0165, -0.053), (0, 1, 0), 0.0030)
    hand.bolt((-0.018, 0.0165, -0.053), (0, 1, 0), 0.0030)
    hand.rod((-0.031, 0.0, -0.070), (0.031, 0.0, -0.070), 0.0075, "Metal", 10)

    def finger(start, bones, radius, swing, curl, fan):
        """bones: lengths; curl: degrees each bone turns, about `fan` (the axis of its joints)."""
        place, ahead = Vector(start), Vector(swing).normalized()
        axis = Vector(fan).normalized()
        for k, (bone, turn) in enumerate(zip(bones, curl)):
            ahead = Matrix.Rotation(math.radians(turn), 3, axis) @ ahead
            end = place + ahead * bone
            thick = radius * (1.0 - 0.10 * k)
            hand.rod(place - axis * thick * 0.95, place + axis * thick * 0.95, thick * 0.92, "Bronze" if k == 1 else "Metal", 8, detail=0.8)
            last = k == len(bones) - 1
            profile = [(thick * 0.72, 0.15 * bone), (thick, 0.26 * bone), (thick * 0.96, 0.80 * bone), (thick * 0.70, 0.95 * bone),
                       (0 if last else thick * 0.5, 1.05 * bone if last else bone)]
            hand.turned([(0, 0.15 * bone)] + profile, "Metal", 8, along(place, ahead))
            place = end
    for k, (reach, curl) in enumerate(((0.92, 10), (1.0, 13), (0.96, 17), (0.80, 22))):
        x = 0.0225 - 0.0150 * k
        finger((x, 0.0, -0.071), (0.030 * reach, 0.024 * reach, 0.021 * reach), 0.0070, (0.10 - 0.05 * k, 0.0, -1.0), (-curl, -24 - curl * 0.4, -30), (1, 0, 0))
    finger((0.024, -0.004, -0.024), (0.028, 0.024, 0.020), 0.0078, (0.85, -0.25, -0.75), (0, 26, 22), (-0.35, -0.85, 0.35))
    return hand


# ---------------------------------------------------------------------------
# Legs

def build_leg(slots, side):
    """One leg, built as a left one and mirrored for the right. The right thigh is a slate spare; the left shin has olive
    paint and the right one is open at the back, with an orange cap."""
    hip, knee, ankle = (joint(n, side) for n in ("hip", "knee", "ankle"))
    upper, lower = limb_matrix(hip, knee), limb_matrix(knee, ankle)
    long, short = (hip - knee).length, (knee - ankle).length
    made = []

    core = Part(slots)
    wheel(core, 0.046, 0.078)
    core.rod((0, 0, -0.030), (0, 0, -long + 0.030), 0.027, "Metal", 16)
    core.block((-0.024, -0.024, -long + 0.030), (0.024, 0.024, -long + 0.062), "Metal", 0.005)
    for x in (-0.030, 0.030):
        piston(core, (x, 0.0, -0.110), (x, 0.0, -long + 0.030), 0.0085)
    made.append((core, upper))

    thigh = Part(slots, 0.02 * side)
    skin = Skin(facet(0.42, 0.14),
                [(-0.222, 0.0505, 0.0470), (-0.205, 0.0545, 0.0505), (-0.150, 0.0585, 0.0540), (-0.085, 0.0630, 0.0575),
                 (-0.040, 0.0610, 0.0555), (-0.018, 0.0530, 0.0480)])
    paint = "Cream" if side > 0 else "Slate"
    thigh.plate(skin, paint, (-58, 58), lambda a: -0.222 + 0.030 * bump(a, 0, 26), lambda a: -0.018 - 0.010 * bump(a, 0, 40), 0.006,
                inside="Metal", soft=0.002, most=14)
    thigh.plate(skin, "Cream" if side > 0 else "Metal", (61, 178), lambda a: -0.205 + 0.028 * bump(a, 178, 40), -0.030, 0.006, lift=-0.001,
                inside="Metal", soft=0.002, most=14)
    thigh.plate(skin, paint, (181, 299), lambda a: -0.205 + 0.028 * bump(a, 181, 40), lambda a: -0.046, 0.006, lift=-0.001, inside="Metal", soft=0.002, most=14)
    thigh.bolts(skin, [(a, z) for a in (-48, 48) for z in (-0.205, -0.125, -0.040)] + [(a, z) for a in (72, 112, 288) for z in (-0.180, -0.060)]
                + [(a, z) for a in (168, 192) for z in (-0.155, -0.060)], 0.0045)
    if side > 0:
        thigh.paint(lambda p: max(blob(p, (-0.03, 0.05, -0.17), (0.05, 0.03, 0.06)), blob(p, (0.06, -0.04, -0.03), (0.03, 0.03, 0.02))))
        flask = Matrix.Translation((0.004, 0.075, 0.0))
        thigh.turned([(0, -0.178), (0.013, -0.178), (0.018, -0.172), (0.018, -0.092), (0.013, -0.086), (0, -0.086)], "Olive", 16, flask)
        for z in (-0.160, -0.112):
            thigh.turned([(0.0178, z - 0.001), (0.0198, z), (0.0198, z + 0.008), (0.0178, z + 0.009)], "Bronze", 16, flask)
            thigh.block((-0.012, 0.050, z), (0.020, 0.064, z + 0.008), "Metal", 0.002)
        thigh.block((0.0545, -0.013, -0.176), (0.0635, 0.013, -0.156), "Bronze", 0.003)
    made.append((thigh, upper))

    bend = Part(slots)
    wheel(bend, 0.046, 0.094)
    bend.rod(-SIDEWAYS * 0.012, SIDEWAYS * 0.012, 0.043, "Metal", 22)
    bend.block((-0.022, -0.022, -0.060), (0.022, 0.022, -0.024), "Metal", 0.005)
    made.append((bend, lower))

    shin = Part(slots, -0.02 * side)
    skin = Skin(facet(0.46, 0.14),
                [(-0.288, 0.0370, 0.0375, -0.002), (-0.270, 0.0410, 0.0410, -0.002), (-0.200, 0.0490, 0.0475, -0.006),
                 (-0.115, 0.0570, 0.0545, -0.010), (-0.060, 0.0540, 0.0515, -0.006),
                 (-0.020, 0.0500, 0.0480)])

    def top_edge(angle):
        return -0.062 + 0.040 * max(bump(angle, 72, 36), bump(angle, -72, 36))
    shin.plate(skin, "Cream", (-104, 104), lambda a: -0.288 + 0.022 * bump(a, 0, 24), top_edge, 0.006, inside="Metal", soft=0.002, most=14)
    if side > 0:
        shin.plate(skin, "Cream", (107, 253), lambda a: -0.185 - 0.085 * (1 - bump(a, 180, 48)), lambda a: -0.050, 0.006, inside="Metal", soft=0.002, most=14)
        shin.paint(lambda p: max(panel(p, (0.05, 0.0, -0.170), (0.060, 0.034, 0.080)), blob(p, (0.02, 0.05, -0.035), (0.04, 0.02, 0.035)),
                                 blob(p, (0.03, 0.035, -0.275), (0.03, 0.02, 0.022)), panel(p, (-0.06, 0.02, -0.11), (0.05, 0.040, 0.050))))
    else:
        shin.plate(skin, "Orange", (107, 253), -0.112, -0.040, 0.006, lift=0.003, inside="Metal", soft=0.002, most=14)
        shin.paint(lambda p: blob(p, (0.03, 0.045, -0.24), (0.04, 0.025, 0.04)))
        shin.block((0.0400, 0.012, -0.094), (0.0545, 0.040, -0.072), "Metal", 0.004)
    shin.bolts(skin, [(a, z) for a in (-92, -30, 30, 92) for z in (-0.262, -0.100)] + [(a, -0.180) for a in (-92, 92)], 0.0045)
    shin.bolts(skin, [(a, -0.066) for a in (118, 242)], 0.0045, 0.003 if side < 0 else 0.0)   # the orange cap lies 3 mm higher
    shin.rod((0, 0, -0.030), (0, 0, -short + 0.020), 0.0235, "Metal", 16)
    shin.turned([(0.026, -0.200), (0.030, -0.197), (0.030, -0.184), (0.026, -0.181)], "Bronze", 16)
    shin.turned([(0.024, -0.306), (0.029, -0.303), (0.029, -0.292), (0.024, -0.289)], "Bronze", 16)
    for y in (-0.017, 0.017):
        piston(shin, (-0.030, y, -0.090), (-0.022, y, -short + 0.022), 0.0085)
    made.append((shin, lower))

    parts = []
    for part, matrix in made:
        if side < 0:
            part.mirrored()
        parts.append(part.placed(matrix))

    foot = build_foot(slots)
    if side < 0:
        foot.mirrored()
    parts.append(foot.placed(Matrix.Translation((ankle.x, ankle.y, 0.0)) @ Matrix.Rotation(math.radians(8) * side, 4, "Z")))
    return parts


def build_foot(slots):
    """A foot on the floor under the ankle: a split sole, a toe cap, a strap over the instep and a heel."""
    foot = Part(slots)
    height = JOINTS["ankle"].z
    wheel(foot, 0.032, 0.074, (0, 0, height))
    foot.block((-0.020, -0.020, 0.040), (0.022, 0.020, height - 0.016), "Metal", 0.005)
    foot.block((-0.030, -0.034, 0.030), (0.040, 0.034, 0.052), "Metal", 0.005)

    def nose(co):
        return Vector((co.x, co.y * (0.78 if co.x > 0.1 else 1.0), co.z))
    foot.block((0.012, -0.050, 0.0), (0.160, 0.050, 0.023), "Metal", 0.005, 2, shape=nose)
    foot.block((-0.074, -0.044, 0.0), (0.002, 0.044, 0.023), "Metal", 0.005, 2)
    for y in (-0.050, 0.044):
        foot.block((0.050, y - 0.002, 0.004), (0.080, y + 0.008, 0.017), "Bronze", 0.002, 1)
    along_foot = forward((0, 0, 0.020))
    shell = Part(slots, 0.02)
    skin = Skin(rounded_square(2.8, 28),
                smooth_stations([(0.012, 0.043, 0.062), (0.060, 0.045, 0.054), (0.110, 0.043, 0.038), (0.142, 0.036, 0.024),
                                 (0.156, 0.026, 0.012), (0.160, 0.012, 0.005)], 1))
    shell.plate(skin, "Cream", (0, 180), 0.066, 0.160, 0.005, soft=0.0018, most=16)
    shell.plate(skin, "Orange", (0, 180), 0.034, 0.063, 0.006, lift=0.003, soft=0.0018, most=16)
    shell.plate(skin, "Cream", (0, 180), 0.012, 0.032, 0.005, soft=0.0018, most=16)
    shell.bolts(skin, [(a, 0.049) for a in (28, 152)], 0.0045, 0.003)
    shell.bolts(skin, [(a, 0.082) for a in (38, 142)], 0.0040)
    heel = Skin(rounded_square(2.8, 28),
                [(-0.0700, 0.010, 0.012), (-0.0690, 0.022, 0.027), (-0.0665, 0.031, 0.036), (-0.058, 0.037, 0.046), (-0.030, 0.040, 0.050),
                 (-0.022, 0.040, 0.048)])
    shell.plate(heel, "Cream", (0, 180), thick=0.005, soft=0.0018, most=16)
    shell.paint(lambda p: blob(p, (-0.03, 0.03, 0.10), (0.025, 0.03, 0.03)))
    shell.placed(along_foot)
    # One part, so the whole foot turns as one.
    mesh = bpy.data.meshes.new("Shell")
    shell.bm.to_mesh(mesh)
    foot.bm.from_mesh(mesh)
    bpy.data.meshes.remove(mesh)
    return foot


def build():
    slots = Surfaces(SURFACES, [materials.palette_material("HobEyes")])
    parts = build_head(slots) + build_neck(slots) + build_chest(slots) + build_waist(slots) + build_gear(slots) + build_pack(slots)
    for side in (LEFT, RIGHT):
        parts += build_arm(slots, side) + build_leg(slots, side)
    collection = geo.new_collection(NAME)
    asset = geo.Asset(join(NAME, parts, slots, collection), collection, "EDGE")
    asset.bake = lambda quick: bake(asset.main, slots, "Hob", *((512, 1) if quick else (TEXTURE_SIZE, BAKE_SAMPLES)))
    return asset


if __name__ == "__main__":
    run(NAME, build, "prop", size=(None, None, 1.5), size_tol=0.02, pivot_tol=0.05, collision=False, budget_reason=BUDGET_REASON)
