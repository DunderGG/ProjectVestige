# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Makes the farmhouse kit's five texture sets, Art/Export/House/T_House_<Set>_{BaseColor,ARM,Normal}.jpg
(2048 pixels), from CC0 scans of Poly Haven (https://polyhaven.com/license). The originals are not
committed: download the 2K JPGs of SOURCES below into a folder, under the names in their URLs (the
colour map may also be called <id>_Diffuse_2k.jpg), and run with plain Python 3, numpy and Pillow:

    python Art/Blender/prepare_house_textures.py --source-dir DIR [--export-dir DIR]

Each file is checked against its MD5 first.
    BaseColor  desaturated, and each channel scaled to the same mean (BASE_MEAN, linear), so no set keeps
               a colour cast and a set times its Tint has the colour house_kit_plan.py gives.
               The brightest pixels roll off softly instead of clipping.
    ARM        the scan's own: red ambient occlusion, green roughness, blue metallic (the siding's blue is
               its paint mask instead).
    Normal     the scan's own, green down as Unreal expects (DirectX).
The siding's board seams are uneven in the photo, so its rows are stretched until the 14 seams are evenly
spaced with one at v = 0, the same way in all three maps: the modelled laps then sit on them.
The kit models each board's lean, so the siding's maps lose theirs: the normal map's mean tilt over a
board's face, and most of the BaseColor's darkening toward its lower edge.
The siding's paint peels: its ARM blue is a mask, 1 paint and 0 bare wood, so a material picks between a
paint tint and a wood tint. The flakes come from a second scan (PAINT), laid twice across the tile; each
board has its own pieces of it and its own amount of wear, most at its lower edge and butt joints.
The roof's paint and dents are toned down, so the waves read as iron and not as bark.
"""

import argparse
import hashlib
import os
import sys

import numpy as np
from PIL import Image

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from house_kit_plan import BASE_MEAN  # noqa: E402

SIZE = 2048
JPG_QUALITY = 92
SHOULDER = 0.8              # brighter than this rolls off toward 1

BOARD_FACE = (0.06, 0.86)   # the part of an evened board clear of its seams, from its top row
BOARD_SHADE_REMOVED = 0.7   # how much of the darkening down each board's face is taken out
ROOF_CONTRAST = 0.55        # how far the roof's brightness keeps from its mean (1: the scan's)
ROOF_DENTS = 0.5            # how much of the normal map's detail beside the waves is kept
SIDING_SEAMS = (80, 220, 368, 518, 656, 809, 947, 1105, 1250, 1404, 1534, 1685, 1835, 1990)     # rows from the top
BOARDS = len(SIDING_SEAMS)

# The paint, per board from the top of the evened siding. Boards 9, 11 and 12 are the trim's
# (house_kit_plan.TRIM_BOARDS, counted from the bottom), so they stay nearly whole.
PAINTED = (0.99, 0.84, 0.95, 0.70, 0.97, 0.99, 0.78, 0.88, 0.97, 0.985, 0.82, 0.985, 0.985, 0.90)   # share of each
BUTT_JOINTS = {0: 918, 1: 942, 2: 538, 3: 1140, 4: 1138, 5: 1150, 6: 1174, 8: 1116, 10: 1052, 13: 1536}   # px
SEED = 7                    # which pieces of the paint scan each board gets
PATCHES = 0.5               # how much the wear gathers in patches over several boards, leaving others whole
EDGE_WEAR = 0.38            # how much sooner the paint goes at a board's lower edge
JOINT_WEAR = 0.2            # and at its butt joint, over about JOINT_REACH pixels
JOINT_REACH = 80
PAINT_GRAIN = 0.45          # the share of the wood's grain that shows through paint
CRACKS = (0.6, 0.35)        # how strongly the paint scan's cracks show on bare wood and on paint
FLAKE_RELIEF = 2.2          # the height of the paint film, in pixels, for the flake edges' normals
SCAN_RELIEF = 0.6           # the share of the paint scan's normal map added to the siding's

URL = "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/{id}/{id}_{map}_2k.jpg"

# Set: (Poly Haven id, share of the photo's colour kept, {map: MD5}). The authors are in CREDITS.md.
SOURCES = {
    "Siding": ("weathered_plank_siding", 0.0, {
        "diff": "970f80b7b3c84f5dfc17b578f725023a", "arm": "4b1facaef73d4694849bb5bf69bf9325",
        "nor_dx": "095a32601a77fd1d44e1b5e596402206"}),
    "Roof": ("worn_corrugated_iron", 0.3, {
        "diff": "11cfe299bae991f40a39db04047342de", "arm": "59fad13e041bd1dcc63b3a2b41d2f981",
        "nor_dx": "fb8232c0ed958f3a91b7c1d25fc34931"}),
    "Inside": ("peeling_painted_wall", 0.12, {
        "diff": "d9dab051d395f410f7644fd8cabe58a4", "arm": "c180b9939a28badc4bfb773cb51f91d2",
        "nor_dx": "5891be6dfb7ffc490e64b581f2781087"}),
    "Floor": ("old_linoleum_flooring_01", 0.2, {
        "diff": "9d503eab059374f985e25210967ca816", "arm": "852dc4b610bc545617e1e230c5074163",
        "nor_dx": "932de5ad6951cd54912a55f059f7693c"}),
    "Planks": ("weathered_planks", 0.2, {
        "diff": "dd5f91445812117d216ed962c2607b7d", "arm": "dfe9c9bbefd9146d62852966f95ef096",
        "nor_dx": "7b8eb6187cb25b6dabe5b626089c3691"}),
}
# The siding's paint: blue-grey paint over orange wood, so red minus blue tells them apart.
PAINT = ("wood_peeling_paint_weathered", {
    "diff": "068bc6219393fa397ea419e8b399b310",
    "nor_dx": "02ed3356a0a8b0d675c3b83ecca42448"})
WOOD_RED = (0.05, 0.13)     # red minus blue (sRGB) from paint to bare wood
MAPS = {"diff": "BaseColor", "arm": "ARM", "nor_dx": "Normal"}


def read_source(folder, asset_id, key, md5):
    names = [f"{asset_id}_{key}_2k.jpg"] + ([f"{asset_id}_Diffuse_2k.jpg"] if key == "diff" else [])
    path = next((os.path.join(folder, n) for n in names if os.path.isfile(os.path.join(folder, n))), None)
    if path is None:
        sys.exit(f"missing {names[0]} in {folder}; download it from {URL.format(id=asset_id, map=key)}")
    with open(path, "rb") as source:
        found = hashlib.md5(source.read()).hexdigest()
    if found != md5:
        sys.exit(f"{path}: MD5 {found}, expected {md5}: not the file this script was made for")
    image = Image.open(path).convert("RGB")
    if image.size != (SIZE, SIZE):
        sys.exit(f"{path}: {image.size}, expected {SIZE} x {SIZE}")
    return np.asarray(image, dtype=np.float32) / 255.0


def even_seams(picture):
    """The rows stretched piecewise so the siding's seams are SIZE / 14 apart, the first at row 0; still tiling."""
    seams = np.array(SIDING_SEAMS + (SIDING_SEAMS[0] + SIZE,), dtype=np.float64)
    board = SIZE / len(SIDING_SEAMS)
    place = np.arange(SIZE) / board
    k = place.astype(int)
    source = seams[k] + (place - k) * (seams[k + 1] - seams[k])
    low = np.floor(source).astype(int)
    share = (source - low).astype(np.float32)[:, None, None]
    return picture[low % SIZE] * (1.0 - share) + picture[(low + 1) % SIZE] * share


def to_linear(v):
    return np.where(v <= 0.04045, v / 12.92, ((v + 0.055) / 1.055) ** 2.4)


def to_srgb(v):
    return np.where(v <= 0.0031308, v * 12.92, 1.055 * np.power(v, 1 / 2.4) - 0.055)


def roll_off(v):
    soft = 1.0 - SHOULDER
    return np.where(v > SHOULDER, SHOULDER + soft * (1.0 - np.exp(-(v - SHOULDER) / soft)), v)


def board_phase():
    """Each row's place in its board, 0 at the top and 1 at the bottom (the siding with even seams)."""
    board = SIZE / len(SIDING_SEAMS)
    return (np.arange(SIZE) % board) / board


def unit_normals(normal):
    return (normal / np.linalg.norm(normal, axis=2, keepdims=True) + 1.0) / 2.0


def flatten_boards(picture):
    """The siding's normal map without the lean the modelled boards already have."""
    phase = board_phase()
    face = (phase >= BOARD_FACE[0]) & (phase <= BOARD_FACE[1])
    normal = picture * 2.0 - 1.0
    normal[face, :, 1] -= normal[face, :, 1].mean()
    return unit_normals(normal)


def even_shade(linear):
    """The siding's colour with less of each board's darkening toward its lower edge; the grain stays."""
    bins = 24
    phase = board_phase()
    rows = linear.mean(axis=(1, 2))
    index = (phase * bins).astype(int)
    profile = np.array([rows[index == i].mean() for i in range(bins)])
    smooth = np.interp(phase, (np.arange(bins) + 0.5) / bins, profile, period=1.0)
    return linear * ((rows.mean() / smooth) ** BOARD_SHADE_REMOVED).astype(np.float32)[:, None, None]


def soften_dents(picture):
    """The roof's normal map with its waves (the mean down each column) and less of everything else."""
    normal = picture * 2.0 - 1.0
    waves = normal.mean(axis=0, keepdims=True)
    return unit_normals(waves + (normal - waves) * ROOF_DENTS)


def calm_contrast(linear):
    """The roof's colour with each pixel's brightness pulled toward the mean."""
    grey = linear.mean(axis=2, keepdims=True)
    middle = grey.mean()
    return linear * ((middle + (grey - middle) * ROOF_CONTRAST) / np.maximum(grey, 0.01))


def smooth_step(low, high, value):
    t = np.clip((value - low) / (high - low), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def blur(picture, sigma):
    """A Gaussian blur of a picture that tiles."""
    rows, columns = np.fft.fftfreq(picture.shape[0]), np.fft.rfftfreq(picture.shape[1])
    keep = np.exp(-2.0 * (np.pi * sigma) ** 2 * (rows[:, None] ** 2 + columns[None, :] ** 2))
    return np.fft.irfft2(np.fft.rfft2(picture) * keep, s=picture.shape).astype(np.float32)


def paint_layers(diff, normal):
    """The paint scan at half size (so twice across the siding's tile), as layers that move together:
    how readily a pixel is bare, the cracks, and the normal's x and y."""
    def half(picture):
        return (picture[0::2, 0::2] + picture[1::2, 0::2] + picture[0::2, 1::2] + picture[1::2, 1::2]) / 4.0

    colour, bent = half(diff), half(normal) * 2.0 - 1.0
    bare = smooth_step(*WOOD_RED, colour[..., 0] - colour[..., 2])
    # The blurred copies make flakes grow and shrink around the scan's own as a board wears more or less.
    readiness = 0.5 * bare + 0.4 * blur(bare, 9) + 0.5 * blur(bare, 36)
    grey = colour.mean(axis=2)
    cracks = np.clip(grey / np.maximum(blur(grey, 5), 0.02), 0.4, 1.3) - 1.0
    # Paint and wood differ in brightness: only the thin dark lines are wanted, not the flakes' rims.
    cracks = np.minimum(cracks, 0.0)
    return np.stack((readiness, cracks, bent[..., 0], bent[..., 1]), axis=2).astype(np.float32)


def board_layers(layers, height, random):
    """One board's own stretch of the paint layers, SIZE pixels long and still tiling: two different
    pieces of the scan, each mirrored or not, fading into each other so neither shows twice."""
    source = layers.shape[0]
    pieces = []
    for _ in range(2):
        across, along = random.choice((-1, 1)), random.choice((-1, 1))
        rows = (random.integers(source) + across * np.arange(height)) % source
        columns = (random.integers(source) + along * np.arange(SIZE)) % source
        piece = layers[rows][:, columns]
        piece[..., 2] *= along
        piece[..., 3] *= across
        pieces.append(piece)
    turn = np.cos(2.0 * np.pi * (np.arange(SIZE) / SIZE + random.random()))
    share = np.clip(0.5 + 3.0 * turn, 0.0, 1.0).astype(np.float32)[None, :, None]
    return pieces[0] * share + pieces[1] * (1.0 - share)


def wear_patches(random):
    """Soft patches about half a metre across, tiling, from about -1 to 1."""
    noise = blur(random.standard_normal((SIZE, SIZE)), 150)
    return noise / (2.0 * noise.std())


def peeling_paint(layers):
    """The paint mask over the whole siding tile (1 paint, 0 wood), and the scan's cracks and normal x, y."""
    random = np.random.default_rng(SEED)
    edges = [round(i * SIZE / BOARDS) for i in range(BOARDS + 1)]
    patches = PATCHES * wear_patches(random)
    mask = np.zeros((SIZE, SIZE), dtype=np.float32)
    rest = np.zeros((SIZE, SIZE, 3), dtype=np.float32)
    for board, (top, bottom) in enumerate(zip(edges, edges[1:])):
        height = bottom - top
        piece = board_layers(layers, height, random)
        phase = (np.arange(height) + 0.5) / height
        wear = piece[..., 0] + (EDGE_WEAR * smooth_step(0.55, 0.95, phase)).astype(np.float32)[:, None]
        wear += patches[top:bottom]
        if board in BUTT_JOINTS:
            away = (np.arange(SIZE) - BUTT_JOINTS[board] + SIZE / 2) % SIZE - SIZE / 2
            wear += (JOINT_WEAR * np.exp(-(away / JOINT_REACH) ** 2)).astype(np.float32)[None, :]
        limit = np.quantile(wear, PAINTED[board])
        film = smooth_step(-0.015, 0.015, limit - wear)
        # Paint near a flake is thin and lets some wood through.
        mask[top:bottom] = film * (1.0 - 0.22 * smooth_step(limit - 0.08, limit, wear))
        rest[top:bottom] = piece[..., 1:]
        rest[top:bottom, :, 1:] -= rest[top:bottom, :, 1:].mean(axis=(0, 1))   # no lean
    return mask, rest


def painted_colour(grey, mask, cracks):
    """The siding's brightness: the grain calmer under paint, cracks, and a shadow under each flake's
    edge. Paint and wood each average the same, so each tint comes out as its colour."""
    grey = grey + (blur(grey, 24) - grey) * (1.0 - PAINT_GRAIN) * mask
    grey = grey * (1.0 + cracks * (CRACKS[0] + (CRACKS[1] - CRACKS[0]) * mask))
    grey = grey * (1.0 - 0.3 * np.clip(np.roll(mask, 5, axis=0) - mask, 0.0, 1.0))
    paint_mean = (grey * mask).sum() / mask.sum()
    wood_mean = (grey * (1.0 - mask)).sum() / (1.0 - mask).sum()
    return grey * (mask / paint_mean + (1.0 - mask) / wood_mean) * BASE_MEAN


def painted_normal(picture, mask, scan_xy):
    """The siding's normal map with the paint scan's relief and the edges of the paint film (DirectX)."""
    normal = picture * 2.0 - 1.0
    film = blur(mask, 1.2) * FLAKE_RELIEF
    normal[..., 0] += scan_xy[..., 0] * SCAN_RELIEF - (np.roll(film, -1, axis=1) - np.roll(film, 1, axis=1)) / 2
    normal[..., 1] += scan_xy[..., 1] * SCAN_RELIEF - (np.roll(film, -1, axis=0) - np.roll(film, 1, axis=0)) / 2
    return unit_normals(normal)


def base_colour(name, picture, keep, paint=None):
    linear = to_linear(picture)
    grey = linear @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
    linear = grey[..., None] + (linear - grey[..., None]) * keep
    if name == "Siding":
        mask, cracks = paint
        # None of the photo's colour is kept: it would show in the wood and in the paint alike.
        grey = even_shade(linear)[..., 0]
        linear = np.repeat(painted_colour(grey, mask, cracks)[..., None], 3, axis=2)
    elif name == "Roof":
        linear = calm_contrast(linear)
    scale = BASE_MEAN / linear.mean(axis=(0, 1))
    for _ in range(6):      # the roll off lowers the means a little: scale again
        scale *= BASE_MEAN / roll_off(linear * scale).mean(axis=(0, 1))
    return to_srgb(roll_off(linear * scale))


def main():
    parser = argparse.ArgumentParser(description="Make the farmhouse kit's textures.")
    parser.add_argument("--source-dir", required=True, help="the folder with the downloaded originals")
    parser.add_argument("--export-dir", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Export"))
    args = parser.parse_args()
    folder = os.path.join(os.path.abspath(args.export_dir), "House")
    os.makedirs(folder, exist_ok=True)
    paint_id, paint_checks = PAINT
    mask, rest = peeling_paint(paint_layers(*(read_source(args.source_dir, paint_id, key, paint_checks[key])
                                               for key in ("diff", "nor_dx"))))
    print(f"[textures] the siding is {mask.mean():.0%} paint")
    for name, (asset_id, keep, checks) in SOURCES.items():
        for key, suffix in MAPS.items():
            picture = read_source(args.source_dir, asset_id, key, checks[key])
            if name == "Siding":
                picture = even_seams(picture)
            if key == "diff":
                picture = base_colour(name, picture, keep, (mask, rest[..., 0]))
            elif key == "arm" and name == "Siding":
                picture[..., 1] -= 0.08 * mask       # paint is a little smoother than the wood
                picture[..., 2] = mask
            elif key == "nor_dx" and name == "Siding":
                picture = painted_normal(flatten_boards(picture), mask, rest[..., 1:])
            elif key == "nor_dx" and name == "Roof":
                picture = soften_dents(picture)
            path = os.path.join(folder, f"T_House_{name}_{suffix}.jpg")
            Image.fromarray(np.clip(picture * 255.0 + 0.5, 0, 255).astype(np.uint8)).save(
                path, quality=JPG_QUALITY, subsampling=0 if key != "diff" else 2)
            note = ""
            if key == "diff":
                linear = to_linear(picture)
                means = " ".join(f"{m:.3f}" for m in linear.mean(axis=(0, 1)))
                note = f", means {means} linear, 99th percentile {np.percentile(linear, 99):.2f}"
            print(f"[textures] {path}: {os.path.getsize(path) / 1e6:.2f} MB{note}")


if __name__ == "__main__":
    main()
