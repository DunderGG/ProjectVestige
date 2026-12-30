# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Make the fence's 1K maps from the existing processed 2K cottage timber maps.

Run with Blender's Python. Base color is averaged in linear light. The packed ARM channels
are averaged as scalar data, and the DirectX normal is normalized after filtering.
"""

import struct
import zlib

import bpy
import numpy as np


def read_rgb(path):
    image = bpy.data.images.load(str(path))
    image.colorspace_settings.name = "Non-Color"
    if tuple(image.size) != (2048, 2048) or image.channels != 4:
        raise ValueError(f"Expected a 2048 x 2048 RGB source for {path.name}")
    pixels = np.empty(2048 * 2048 * 4, dtype=np.float32)
    image.pixels.foreach_get(pixels)
    bpy.data.images.remove(image)
    return pixels.reshape(2048, 2048, 4)[::-1, :, :3]


def average(pixels):
    return pixels.reshape(1024, 2, 1024, 2, 3).mean(axis=(1, 3))


def to_linear(srgb):
    return np.where(srgb <= 0.04045, srgb / 12.92, ((srgb + 0.055) / 1.055) ** 2.4)


def to_srgb(linear):
    return np.where(linear <= 0.0031308, linear * 12.92, 1.055 * linear ** (1 / 2.4) - 0.055)


def resize_map(kind, pixels):
    if kind == "BaseColor":
        return to_srgb(average(to_linear(pixels)))
    if kind == "Normal":
        vectors = average(pixels * 2 - 1)
        lengths = np.linalg.norm(vectors, axis=2, keepdims=True)
        if np.any(lengths < 1e-6):
            raise ValueError("The filtered source normal has a zero-length vector")
        return 0.5 * (vectors / lengths + 1)
    return average(pixels)


def chunk(code, payload):
    return (struct.pack(">I", len(payload)) + code + payload
            + struct.pack(">I", zlib.crc32(code + payload)))


def write_rgb_png(path, pixels):
    """Write untagged RGB bytes. Unreal assigns sRGB/compression by map role on import."""
    rgb = np.rint(np.clip(pixels, 0, 1) * 255).astype(np.uint8)
    height, width, _ = rgb.shape
    rows = b"".join(b"\0" + row.tobytes() for row in rgb)
    path.write_bytes(b"\x89PNG\r\n\x1a\n"
                     + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))
    if path.stem.endswith("_Normal"):
        lengths = np.linalg.norm((rgb.astype(np.float32) / 255) * 2 - 1, axis=2)
        if np.max(np.abs(lengths - 1)) > 0.007:
            raise ValueError(f"Unit normal deviation exceeds byte quantization tolerance for {path}")
        print(f"[timber] normal lengths after byte quantization {lengths.min():.5f}–{lengths.max():.5f}")


def prepare(repo, output):
    source = repo / "Art" / "Export" / "House"
    output.mkdir(parents=True, exist_ok=True)
    for kind in ("BaseColor", "Normal", "ARM"):
        pixels = read_rgb(source / f"T_House_Planks_{kind}.jpg")
        target = output / f"T_Farm_WeatheredTimber_{kind}.png"
        write_rgb_png(target, resize_map(kind, pixels))
        print(f"[timber] {target.name} 1024 x 1024 RGB8")


if __name__ == "__main__":
    from pathlib import Path

    here = Path(__file__).resolve().parent
    repo = next(parent for parent in here.parents if (parent / "Vestige.uproject").is_file())
    prepare(repo, repo / "Art" / "Export" / "WeatheredTimber")
