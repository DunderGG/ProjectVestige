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
    ARM        the scan's own: red ambient occlusion, green roughness, blue metallic.
    Normal     the scan's own, green down as Unreal expects (DirectX).
The siding's board seams are uneven in the photo, so its rows are stretched until the 14 seams are evenly
spaced with one at v = 0, the same way in all three maps: the modelled laps then sit on them.
The kit models each board's lean, so the siding's maps lose theirs: the normal map's mean tilt over a
board's face, and most of the BaseColor's darkening toward its lower edge.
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

URL = "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/{id}/{id}_{map}_2k.jpg"

# Set: (Poly Haven id, share of the photo's colour kept, {map: MD5}). The authors are in CREDITS.md.
SOURCES = {
    "Siding": ("weathered_plank_siding", 0.2, {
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


def base_colour(name, picture, keep):
    linear = to_linear(picture)
    grey = linear @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
    linear = grey[..., None] + (linear - grey[..., None]) * keep
    if name == "Siding":
        linear = even_shade(linear)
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
    for name, (asset_id, keep, checks) in SOURCES.items():
        for key, suffix in MAPS.items():
            picture = read_source(args.source_dir, asset_id, key, checks[key])
            if name == "Siding":
                picture = even_seams(picture)
            if key == "diff":
                picture = base_colour(name, picture, keep)
            elif key == "nor_dx" and name == "Siding":
                picture = flatten_boards(picture)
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
