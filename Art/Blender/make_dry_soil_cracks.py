# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Makes the crack mask of dry soil (Docs/GameDesign.md section 12, "Dry soil and thirsty crops"):
Art/Export/T_DrySoilCracks.png, read by M_FarmSoil (EditorScripts/SetUpDrySoil.py).

The texture is a mask, not a colour. Import it with sRGB off, compression Alpha (BC4), Texture Group
World, address Wrap and mips on.
    R  the cracks: wide lines that close into plates about 30 cm across, 2 to 3 cm wide, no specks
    G, B  unused (0)
Contamination's cracks (make_contamination_cracks.py) are broken lines about 67 cm apart with specks,
so the two differ by shape as well as colour.

It tiles seamlessly and covers the same metres of ground as the contamination mask; the material
samples it by world position, so the plates run on across neighbouring tiles.

Run from the project folder:
    blender --background --python-exit-code 1 --python Art/Blender/make_dry_soil_cracks.py
"""

import os
import random
import sys

import bpy  # noqa: F401  (must come first)
import numpy as np

sys.dont_write_bytecode = True  # no __pycache__ in Art/Blender/
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_contamination_cracks as cracks  # noqa: E402  (the helpers; nothing runs on import)

PATH = os.path.join(cracks.farm.EXPORT_DIR, "T_DrySoilCracks.png")

PLATE_CELLS = 12  # 12 x 12 cells a repeat: plates about 33 cm across
# The narrowest and widest half width of a crack, in voronoi_edge's distance. That distance falls short of the true one
# away from the middle of a border, so the cracks come out wider than twice these: about 2.2 cm in the middle case.
HALF_WIDTH_M = (0.0080, 0.0096)
BEND_M = 0.025  # how far the noise pushes a crack sideways, so the plates aren't ruled polygons
# The cracked share of any 1 m square: enough that every dry tile shows plates, not so much that far
# tiles darken towards wet (GameDesign.md: at most 15 % of a tile).
MIN_SQUARE_COVER, MAX_SQUARE_COVER = 0.08, 0.15


def make_mask():
    rng = random.Random(22)
    u, v = cracks.grid()
    to_repeats = 1.0 / cracks.TEXTURE_SPAN_M
    bend = BEND_M * to_repeats
    waves = ((7, 1.0), (11, 0.6), (17, 0.3))
    bent_u = u + bend * cracks.noise(u, v, rng, waves)
    bent_v = v + bend * cracks.noise(u, v, rng, waves)
    edge = cracks.voronoi_edge(bent_u, bent_v, PLATE_CELLS, rng)
    narrow, wide = HALF_WIDTH_M
    taper = np.clip(cracks.noise(u, v, rng) * 0.5 + 0.5, 0.0, 1.0)
    return cracks.line(edge, (narrow + (wide - narrow) * taper) * to_repeats)


def cover_problems(mask):
    """Every 1 m square of ground, at every texel offset, is cracked within the limits. Returns the problems."""
    covers = cracks.square_covers(mask)
    lowest, highest = float(covers.min()), float(covers.max())
    print(f"Cracked share of a 1 m square at any offset: {lowest * 100:.1f} to {highest * 100:.1f} %")
    if lowest < MIN_SQUARE_COVER or highest > MAX_SQUARE_COVER:
        return [f"a 1 m square is {lowest * 100:.1f} to {highest * 100:.1f} % cracks, outside "
                f"{MIN_SQUARE_COVER * 100:.0f} to {MAX_SQUARE_COVER * 100:.0f} %"]
    return []


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    crack_mask = make_mask()
    found = cover_problems(crack_mask)
    if found:
        for problem in found:
            print("ERROR: " + problem)
        sys.exit(1)
    os.makedirs(cracks.farm.EXPORT_DIR, exist_ok=True)
    cracks.save_mask(crack_mask, 0.0, "T_DrySoilCracks", PATH)
    print(f"Wrote {PATH}: cracks cover {crack_mask.mean() * 100:.1f} % of the ground")
