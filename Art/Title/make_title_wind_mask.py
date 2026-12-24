# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Draw T_Title_WindMask, the map of what the wind moves in the title painting.

Red is the crop field between the far fence and the near fence, weaker further away. Green is the farmer's ponytail,
nothing at the tie and most at the loose ends. Both are exactly 0 outside their outline, so the fences, the figures,
the table and the painted flowers can't move. The outlines are in the painting's pixels (1672x941); the mask is half
that size, which its soft edges survive.

Run python Art/Title/make_title_wind_mask.py with Python 3.9+, numpy, scipy and Pillow.
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

EXPORT = Path(__file__).resolve().parent.parent / "Export" / "Title" / "T_Title_WindMask.png"
PAINTING = (1672, 941)
MASK = (836, 471)
# The field: under the far fence's posts, over the near fence's rail and posts, right of the farmer's legs, left of the
# bushes and trees.
CROPS = [(508, 688), (600, 697), (800, 719), (1000, 744), (1120, 763), (1180, 786), (1212, 816), (1222, 866),
         (1034, 828), (1034, 792), (972, 792), (972, 808), (765, 773), (765, 746), (699, 746), (699, 764), (600, 748),
         (508, 733)]
CROP_FEATHER = 12.0
# Weight of the furthest and nearest rows, by their height in the painting.
CROP_DEPTH = ((690, 0.4), (840, 1.0))
# The loose hair, with a little room to move into. It stops short of the face, the neck, the collar and the shirt.
PONYTAIL = [(398, 327), (370, 332), (343, 339), (303, 360), (302, 378), (312, 402), (327, 423), (335, 440),
            (352, 436), (380, 422), (410, 418), (412, 398), (407, 372), (405, 345)]
HAIR_FEATHER = 8.0
# The shirt starts here (x, y): the ponytail's weight is 0 from this line down, so the shoulder and its bright rim never
# move, and it fades out over HAIR_FADE pixels above it.
SHIRT_TOP = ((335, 440), (350, 436), (362, 428), (380, 420), (412, 416))
HAIR_FADE = 24.0
HAIR_TIE = (402, 337)
# From the tie: no movement up to the first distance, all of it from the second.
HAIR_REACH = (16.0, 85.0)


def outline(points, feather):
    """1 inside the polygon, falling smoothly to exactly 0 at its edge."""
    image = Image.new("L", PAINTING, 0)
    ImageDraw.Draw(image).polygon(points, fill=255)
    inside = ndimage.distance_transform_edt(np.asarray(image) > 0)
    ramp = np.clip(inside / feather, 0, 1)
    return ramp * ramp * (3 - 2 * ramp)


def weights():
    """The crop and ponytail weights, 0 to 1, at the painting's size."""
    y, x = np.mgrid[0:PAINTING[1], 0:PAINTING[0]].astype(np.float64)
    (far, far_weight), (near, near_weight) = CROP_DEPTH
    crops = outline(CROPS, CROP_FEATHER) * np.interp(y, (far, near), (far_weight, near_weight))
    reach = np.clip((np.hypot(x - HAIR_TIE[0], y - HAIR_TIE[1]) - HAIR_REACH[0]) / (HAIR_REACH[1] - HAIR_REACH[0]), 0, 1)
    above = np.clip((np.interp(x, *zip(*SHIRT_TOP)) - y) / HAIR_FADE, 0, 1)
    hair = outline(PONYTAIL, HAIR_FEATHER) * reach * above * above * (3 - 2 * above)
    return crops, hair


def main():
    crops, hair = weights()
    pixels = np.dstack([crops, hair, np.zeros_like(crops)])
    image = Image.fromarray((pixels * 255).round().astype(np.uint8), "RGB").resize(MASK, Image.BOX)
    if EXPORT.exists() and np.array_equal(np.asarray(Image.open(EXPORT).convert("RGB")), np.asarray(image)):
        return
    image.save(EXPORT)


if __name__ == "__main__":
    main()
