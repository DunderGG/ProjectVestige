# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Generates T_GroundNoise, the tileable linear RGB masks the ground material (M_Landscape,
Docs/Systems/30-Landscape.md, "The material") uses for world-scale mottling and a separately sampled detail field.
Red holds fractal value noise, green is a grayscale grain/inclusion multiplier, and blue is an organic-fragment mask.
They are made from a seed with no photograph behind them and wrap in both directions.

Writes Art/Export/T_GroundNoise.png, 512 x 512, 8-bit RGB. Red is a noise mask centered at 0.5, green is a color
multiplier centered near 0.8, and blue is an organic-fragment mask. EditorScripts/SetUpGroundMaterial.py imports it
(sRGB off, Masks compression, mips on, Texture Group World, wrap on both axes).

From the project folder:
    blender --background --python-exit-code 1 --python Art/Blender/make_ground_noise.py -- [--out-dir DIR] [--seed N]
Prints the size, the value range and the step across the wrap against an inner step (no seam when it is not larger).
"""

import argparse
import os
import struct
import sys
import zlib

import numpy as np

SIZE = 512
SEED = 20261211
# Lattice cells across the texture and each octave's weight. Mid frequencies carry enough weight to avoid broad clouds;
# the 64-256 cell octaves add grain down to 2 px. All divide SIZE, so every octave wraps exactly.
OCTAVES = ((4, 0.40), (8, 0.72), (16, 0.78), (32, 0.58), (64, 0.36), (128, 0.22), (256, 0.12))
FLECK_PROFILES = (
    # Counts and radii give the detail enough projected area to survive material mips and the farm camera.
    (260, (1.8, 3.2), (1.6, 2.8), (1.7, 2.8), "grit"),
    (150, (3.2, 5.8), (2.6, 4.8), (1.1, 1.6), "stone"),
    (120, (2.0, 3.4), (4.2, 7.5), (1.0, 1.5), "organic"),
)
DETAIL_NEUTRAL = 0.8
DETAIL_GRAIN_AMOUNT = 0.10
LOW_PERCENTILE = 1.0
HIGH_PERCENTILE = 99.0
LOW_TARGET = 0.1
HIGH_TARGET = 0.9
GAME_TEXTURE_NAME = "T_GroundNoise"


def smoothstep(t):
    return t * t * (3.0 - 2.0 * t)


def octave(rng, cells):
    """Value noise over a wrapping lattice of cells x cells random values, sampled at SIZE x SIZE."""
    lattice = rng.random((cells, cells))
    coordinate = np.arange(SIZE) * (cells / SIZE)
    base = np.floor(coordinate).astype(int)
    fraction = smoothstep(coordinate - base)
    i0 = base % cells
    i1 = (base + 1) % cells
    # Rows are y, columns are x.
    top = lattice[i0][:, i0] * (1 - fraction)[None, :] + lattice[i0][:, i1] * fraction[None, :]
    bottom = lattice[i1][:, i0] * (1 - fraction)[None, :] + lattice[i1][:, i1] * fraction[None, :]
    return top * (1 - fraction)[:, None] + bottom * fraction[:, None]


def scatter_flecks(rng):
    """Return grayscale color variation and a separate mask for subtle olive organic fragments."""
    detail = np.full((SIZE, SIZE), DETAIL_NEUTRAL)
    organic = np.zeros((SIZE, SIZE))
    grain = (0.65 * octave(rng, 128) + 0.35 * octave(rng, 256)) - 0.5
    detail *= 1.0 + DETAIL_GRAIN_AMOUNT * grain
    profiles = {
        "grit": ((0.50, 0.69), (0.0, 0.08)),
        "stone": ((0.58, 0.98), (0.0, 0.05)),
        "organic": ((0.70, 0.90), (0.70, 1.0)),
    }
    for count, radius_x_range, radius_y_range, shape_power_range, kind in FLECK_PROFILES:
        for _ in range(count):
            centre_x = int(rng.integers(0, SIZE))
            centre_y = int(rng.integers(0, SIZE))
            radius_x = rng.uniform(*radius_x_range)
            radius_y = rng.uniform(*radius_y_range)
            shape_power = rng.uniform(*shape_power_range)
            angle = rng.uniform(0.0, 2.0 * np.pi)
            extent = int(np.ceil(3.0 * max(radius_x, radius_y)))
            offsets = np.arange(-extent, extent + 1)
            grid_x, grid_y = np.meshgrid(offsets, offsets)
            rotated_x = grid_x * np.cos(angle) + grid_y * np.sin(angle)
            rotated_y = -grid_x * np.sin(angle) + grid_y * np.cos(angle)
            distance = (np.abs(rotated_x / radius_x) ** shape_power
                        + np.abs(rotated_y / radius_y) ** shape_power) ** (2.0 / shape_power)
            edge = np.clip((1.12 - distance) / 0.28, 0.0, 1.0)
            edge = edge * edge * (3.0 - 2.0 * edge)
            x_indices = (centre_x + offsets) % SIZE
            y_indices = (centre_y + offsets) % SIZE
            region = np.ix_(y_indices, x_indices)
            coverage = edge * rng.uniform(0.78, 0.94)
            detail_tint, organic_tint = profiles[kind]
            target_detail = rng.uniform(*detail_tint)
            target_organic = rng.uniform(*organic_tint)
            detail[region] = detail[region] * (1.0 - coverage) + target_detail * coverage
            organic[region] = organic[region] * (1.0 - coverage) + target_organic * coverage
    return np.clip(detail, 0.0, 1.0), np.clip(organic, 0.0, 1.0)


def make_noise(seed):
    rng = np.random.default_rng(seed)
    total = np.zeros((SIZE, SIZE))
    weights = 0.0
    for cells, weight in OCTAVES:
        total += octave(rng, cells) * weight
        weights += weight
    total /= weights
    low, high = np.percentile(total, [LOW_PERCENTILE, HIGH_PERCENTILE])
    stretched = (total - low) / (high - low) * (HIGH_TARGET - LOW_TARGET) + LOW_TARGET
    stretched += 0.5 - stretched.mean()
    # Red holds the noise; green and blue hold detail. Avoid alpha so every material mask is a valid RGB channel.
    detail, organic = scatter_flecks(rng)
    return np.dstack((np.clip(stretched, 0.1, 0.9), detail, organic))


def write_png(path, values):
    pixels = np.round(values * 255.0).astype(np.uint8)
    raw = b"".join(b"\x00" + row.tobytes() for row in pixels)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0)))  # 8-bit RGB masks
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


def main():
    arguments = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    parser = argparse.ArgumentParser()
    parser.add_argument("--out-dir", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Export"))
    parser.add_argument("--seed", type=int, default=SEED)
    options = parser.parse_args(arguments)

    values = make_noise(options.seed)
    os.makedirs(options.out_dir, exist_ok=True)
    path = os.path.normpath(os.path.join(options.out_dir, GAME_TEXTURE_NAME + ".png"))
    write_png(path, values)

    print("make_ground_noise: wrote %s (%dx%d RGB masks)" % (path, SIZE, SIZE))
    for channel, name in enumerate(("R noise", "G detail", "B organic")):
        values_channel = values[:, :, channel]
        wrap_step = np.abs(values_channel[:, 0] - values_channel[:, -1]).mean()
        inner_step = np.abs(np.diff(values_channel, axis=1)).mean()
        print("make_ground_noise: %s min %.3f, max %.3f, mean %.3f, wrap step %.4f vs inner %.4f" % (
            name, values_channel.min(), values_channel.max(), values_channel.mean(), wrap_step, inner_step))


if __name__ == "__main__":
    main()
