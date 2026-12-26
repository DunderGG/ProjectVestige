# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Draw T_Title_WindMask, the map of what the wind moves in the title painting.

Red is the crop field between the far fence and the near fence, weaker further away. Green is the farmer's ponytail,
nothing at the tie and most at the loose ends. Blue is the painted plants in front (sunflowers, pink flowers, the leafy
branches at the right edge), nothing at a stem and full over a head, so a head moves as one piece. Alpha is when each
plant answers the wind, never 0 (Unreal's PNG import would replace the colours under a clear pixel). Red, green and blue
are exactly 0 away from their outlines, so the fences' length, the figures, the table, its cloth, the bench and the menu's
side stay still. Four sunflowers stand still too, because the soft edge round them bent solid things: two in front of the
crate (heads at (16, 652) and (96, 786)) and two beside the table (at (557, 818) and (633, 886)). One fence post and the
stones may still shift slightly within about 30 pixels of another sunflower head, in that soft edge.
The outlines are in the painting's pixels (1672x941); the mask is half that size, which its soft edges survive.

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
# Wide sideways, where the field moves, and narrower up and down.
CROP_FEATHER = (30.0, 12.0)
# Weight of the furthest and nearest rows, by their height in the painting.
CROP_DEPTH = ((690, 0.45), (840, 1.0))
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


# The plants in front. Each group answers the wind together, its delay in seconds; plants whose soft edges touch must share
# a group. The delays grow from right to left, the way the wind blows.
# A head is (x, y, radius, the foot of its stem or None, share of the full movement); less where it stands against a post,
# a rail or a stone, which the soft edge around it would bend.
# A spray is (outline, stem foot, reach from the foot to full movement, share).
# A branch is (outline, share); it hangs from the right edge of the painting.
PLANT_SPRAY_REACH = 80.0
# A branch bobs, so it is held on the painting's top rows.
BRANCH_TOP_FADE = 24.0
PLANT_MAX_DELAY = 4.0
PLANTS = (
    (0.3, [("branch", [(1505, 0), (1672, 0), (1672, 95), (1540, 80)], 1.0),
           ("branch", [(1562, 112), (1672, 100), (1672, 252), (1615, 250), (1610, 172), (1570, 166)], 1.0)]),
    (0.9, [("branch", [(1556, 368), (1600, 312), (1672, 300), (1672, 462), (1598, 462), (1590, 410)], 1.0)]),
    (0.5, [("branch", [(1560, 610), (1558, 588), (1588, 540), (1640, 520), (1672, 520), (1672, 610)], 1.0)]),
    (0.2, [("head", 1630, 880, 64, None, 0.85)]),
    (0.8, [("spray", [(1570, 700), (1620, 668), (1672, 668), (1672, 752), (1612, 755), (1568, 745)], (1618, 850), 110, 1.0)]),
    (1.4, [("spray", [(1388, 778), (1445, 768), (1496, 776), (1492, 800), (1450, 850), (1392, 850)], (1428, 880), 90, 1.0),
           ("spray", [(1262, 850), (1300, 832), (1370, 828), (1385, 880), (1330, 902), (1275, 890)], (1335, 935), 80, 0.8)]),
    (2.1, [("head", 763, 858, 30, (742, 925), 0.6), ("head", 797, 920, 22, None, 0.6),
           ("head", 824, 894, 21, None, 0.6), ("head", 849, 926, 23, None, 0.6)]),
)
# Around a head: full movement this far past its petals, then fading out over this much.
HEAD_MARGIN, HEAD_FADE = 6.0, 24.0


def smooth(ramp):
    ramp = np.clip(ramp, 0, 1)
    return ramp * ramp * (3 - 2 * ramp)


def around(points, margin, fade):
    """1 inside the polygon and margin pixels past it, falling smoothly to exactly 0 over fade more."""
    image = Image.new("L", PAINTING, 0)
    ImageDraw.Draw(image).polygon(points, fill=255)
    away = ndimage.distance_transform_edt(np.asarray(image) == 0)
    return smooth(1 - (away - margin) / fade)


def plant(part, x, y):
    """One head, spray or branch's movement, 0 to 1."""
    if part[0] == "head":
        _, cx, cy, radius, foot, share = part
        weight = smooth(1 - (np.hypot(x - cx, y - cy) - radius - HEAD_MARGIN) / HEAD_FADE)
        if foot:
            # The stem bends: nothing at its foot, the head's movement where it meets the head.
            sx, sy = cx - foot[0], cy - foot[1]
            along = np.clip(((x - foot[0]) * sx + (y - foot[1]) * sy) / (sx * sx + sy * sy), 0, 1)
            away = np.hypot(x - foot[0] - along * sx, y - foot[1] - along * sy)
            weight = np.maximum(weight, smooth(along) * smooth(1 - (away - 6) / 18))
    elif part[0] == "spray":
        _, points, foot, reach, share = part
        weight = around(points, 4, 18) * smooth(np.hypot(x - foot[0], y - foot[1]) / reach)
    else:
        _, points, share = part
        weight = around(points, 6, 22) * smooth((PAINTING[0] - x) / PLANT_SPRAY_REACH) * smooth(y / BRANCH_TOP_FADE)
    return share * weight


def plants(x, y):
    """The plants' weights, and each pixel's delay as a share of the longest, from the nearest plant."""
    total = np.zeros_like(x)
    owner = np.zeros_like(x)
    for seconds, parts in PLANTS:
        group = np.max([plant(part, x, y) for part in parts], axis=0)
        newer = group > total
        total = np.where(newer, group, total)
        owner = np.where(newer, seconds, owner)
    nearest = ndimage.distance_transform_edt(total == 0, return_distances=False, return_indices=True)
    delay = owner[tuple(nearest)] / PLANT_MAX_DELAY
    return total, delay


def outline(points, feather):
    """1 inside the polygon, falling smoothly to exactly 0 at its edge."""
    image = Image.new("L", PAINTING, 0)
    ImageDraw.Draw(image).polygon(points, fill=255)
    across, down = feather if isinstance(feather, tuple) else (feather, feather)
    inside = ndimage.distance_transform_edt(np.asarray(image) > 0, sampling=(across / down, 1))
    return smooth(inside / across)


def weights():
    """The crop, ponytail and plant weights and the plants' delays, 0 to 1, at the painting's size."""
    y, x = np.mgrid[0:PAINTING[1], 0:PAINTING[0]].astype(np.float64)
    (far, far_weight), (near, near_weight) = CROP_DEPTH
    crops = outline(CROPS, CROP_FEATHER) * np.interp(y, (far, near), (far_weight, near_weight))
    reach = np.clip((np.hypot(x - HAIR_TIE[0], y - HAIR_TIE[1]) - HAIR_REACH[0]) / (HAIR_REACH[1] - HAIR_REACH[0]), 0, 1)
    above = np.clip((np.interp(x, *zip(*SHIRT_TOP)) - y) / HAIR_FADE, 0, 1)
    hair = outline(PONYTAIL, HAIR_FEATHER) * reach * above * above * (3 - 2 * above)
    return (crops, hair) + plants(x, y)


def main():
    crops, hair, flowers, delay = weights()
    pixels = np.dstack([crops, hair, flowers, 0.25 + 0.75 * delay])
    # Resized channel by channel: Pillow would otherwise weigh the colours by alpha.
    channels = [Image.fromarray((pixels[..., c] * 255).round().astype(np.uint8), "L").resize(MASK, Image.BOX)
                for c in range(4)]
    image = Image.merge("RGBA", channels)
    if EXPORT.exists() and np.array_equal(np.asarray(Image.open(EXPORT).convert("RGBA")), np.asarray(image)):
        return
    image.save(EXPORT)


if __name__ == "__main__":
    main()
