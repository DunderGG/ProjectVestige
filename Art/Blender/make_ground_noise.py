# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Generates T_GroundNoise, the small tileable greyscale noise the ground's material (M_Landscape, Docs/Systems/30-Landscape.md,
"The material") uses to vary each paint layer's value, so wear and patchiness read as big shapes. It is made from a seed
with no photograph behind it: fractal value noise on a wrapping lattice, so the texture tiles in both directions.

Writes Art/Export/T_GroundNoise.png, 512 x 512, 8-bit greyscale, the values stretched so the mean is 0.5 and nearly all
values lie between 0.1 and 0.9. EditorScripts/SetUpGroundMaterial.py imports it (sRGB off, Grayscale compression, mips on,
Texture Group World, wrap on both axes).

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
# Lattice cells across the texture and each octave's weight: a big blotch every 128 px down to a 8 px grain. All are
# divisors of SIZE, so every octave wraps exactly.
OCTAVES = ((4, 1.0), (8, 0.55), (16, 0.3), (32, 0.16), (64, 0.08))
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
    return np.clip(stretched, 0.0, 1.0)


def write_png(path, values):
    pixels = np.round(values * 255.0).astype(np.uint8)
    raw = b"".join(b"\x00" + row.tobytes() for row in pixels)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 0, 0, 0, 0)))  # 8-bit greyscale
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

    wrap_step = np.abs(values[:, 0] - values[:, -1]).mean()
    inner_step = np.abs(np.diff(values, axis=1)).mean()
    print("make_ground_noise: wrote %s (%dx%d), min %.3f, max %.3f, mean %.3f" % (
        path, SIZE, SIZE, values.min(), values.max(), values.mean()))
    print("make_ground_noise: wrap step %.4f against an inner step of %.4f (a seam would show as a wrap step well above the inner one)" % (
        wrap_step, inner_step))


if __name__ == "__main__":
    main()
