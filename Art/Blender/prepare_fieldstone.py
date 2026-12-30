# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""ART-006. Makes the fieldstone wall's 1K maps, Art/Export/Fieldstone/T_Farm_Fieldstone_{BaseColor,ARM,Normal}.png,
from the CC0 Poly Haven scan Rock Boulder Dry (https://polyhaven.com/a/rock_boulder_dry, license
https://polyhaven.com/license). The originals are not committed: download the three 1K JPGs of SOURCES below
into a folder outside the repository, under the names in their URLs, and run with Blender's Python:

    python Art/Blender/prepare_fieldstone.py -- --source-dir DIR

Each file is checked against its MD5 first.
    BaseColor  mostly desaturated and scaled so its mean is the palette's warm grey "Stone", with a little
               olive moss in patches made here from seeded noise that tiles.
    ARM        the scan's ambient occlusion and roughness; metallic is zero.
    Normal     the scan's DirectX normal, renormalized.
"""

import argparse
import hashlib
from pathlib import Path
import sys

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
import numpy as np

HERE = Path(__file__).resolve().parent
REPO = next(parent for parent in HERE.parents if (parent / "Vestige.uproject").is_file())
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))

from prepare_fence_timber import to_linear, to_srgb, write_rgb_png  # noqa: E402
from vestige_art.cli import script_args  # noqa: E402
from vestige_art.palette import PALETTE, hex_to_linear  # noqa: E402

SIZE = 1024
NAME = "T_Farm_Fieldstone"
URL = "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rock_boulder_dry/rock_boulder_dry_{}_1k.jpg"
SOURCES = {"diff": "da794cd9be3db91e3160cf081109f322",
           "arm": "b5d698f5f09c32c87473bb5849520a1b",
           "nor_dx": "c87209537dbb820f9a870a92e13ccfba"}

CHROMA_KEPT = 0.25          # share of the scan's own colour
CONTRAST = 0.90             # share of the scan's brightness variation
MOSS = "737544"             # sRGB
MOSS_COVER = 0.18           # share of the tile that has any moss
MOSS_STRENGTH = 0.55        # how far the middle of a patch goes towards the moss colour
SEED = 6


def read_rgb(source_dir, key):
    path = source_dir / URL.format(key).rsplit("/", 1)[1]
    if not path.is_file():
        raise FileNotFoundError(f"Download {URL.format(key)} to {path}")
    if hashlib.md5(path.read_bytes()).hexdigest() != SOURCES[key]:
        raise ValueError(f"{path.name} is not the file this script was made for (MD5 differs)")
    image = bpy.data.images.load(str(path))
    image.colorspace_settings.name = "Non-Color"
    if tuple(image.size) != (SIZE, SIZE):
        raise ValueError(f"Expected a {SIZE} x {SIZE} source for {path.name}")
    pixels = np.empty(SIZE * SIZE * image.channels, dtype=np.float32)
    image.pixels.foreach_get(pixels)
    return pixels.reshape(SIZE, SIZE, image.channels)[::-1, :, :3].copy()


def tiling_noise(scale_px, rng):
    """Smooth noise from 0 to 1 that wraps at the tile's edges: white noise low-passed in frequency space."""
    frequencies = np.fft.fftfreq(SIZE)
    squared = frequencies[None, :] ** 2 + frequencies[:, None] ** 2
    spectrum = np.fft.fft2(rng.standard_normal((SIZE, SIZE))) * np.exp(-squared * (np.pi * scale_px) ** 2)
    noise = np.fft.ifft2(spectrum).real
    return (noise - noise.min()) / (noise.max() - noise.min())


def base_color(scan):
    linear = to_linear(scan)
    luminance = linear @ np.array((0.2126, 0.7152, 0.0722), dtype=np.float32)
    grey = luminance[:, :, None]
    colour = grey + (linear - grey) * CHROMA_KEPT
    mean_luminance = luminance.mean()
    colour = mean_luminance + (colour - mean_luminance) * CONTRAST
    colour *= np.array(hex_to_linear(PALETTE["Stone"][0])) / colour.reshape(-1, 3).mean(axis=0)

    rng = np.random.default_rng(SEED)
    patches = tiling_noise(48, rng)
    speckle = tiling_noise(5, rng)
    threshold = np.quantile(patches, 1 - MOSS_COVER)
    mask = np.clip((patches - threshold) / (patches.max() - threshold) * 2, 0, 1)
    mask *= np.clip((speckle - 0.35) * 3, 0, 1) * MOSS_STRENGTH
    moss = np.array(hex_to_linear(MOSS)) * (grey / mean_luminance)
    colour = colour + (moss - colour) * mask[:, :, None]
    return to_srgb(np.clip(colour, 0, 1))


def main():
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument("--source-dir", required=True, type=Path, help="folder with the downloaded JPGs")
    source_dir = parser.parse_args(script_args()).source_dir.resolve()

    arm = read_rgb(source_dir, "arm")
    arm[:, :, 2] = 0
    normal = read_rgb(source_dir, "nor_dx") * 2 - 1
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    maps = {"BaseColor": base_color(read_rgb(source_dir, "diff")), "ARM": arm, "Normal": 0.5 * (normal + 1)}

    output = REPO / "Art" / "Export" / "Fieldstone"
    output.mkdir(parents=True, exist_ok=True)
    for kind, pixels in maps.items():
        write_rgb_png(output / f"{NAME}_{kind}.png", pixels)
        print(f"[fieldstone] {NAME}_{kind}.png {SIZE} x {SIZE} RGB8")


if __name__ == "__main__":
    main()
