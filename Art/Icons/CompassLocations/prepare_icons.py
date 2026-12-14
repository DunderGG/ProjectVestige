# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Prepare the generated compass icon sources for the HUD-sized exports."""

from __future__ import annotations

from pathlib import Path

import bpy
import numpy as np


SOURCE = Path(__file__).resolve().parent / "Source"
EXPORT = Path(__file__).resolve().parents[2] / "Export" / "Icons" / "CompassLocations"
ICON_SIZE = 256
ICON_MARGIN = 18
SMALL_SIZE = 32
ICON_NAMES = (
	"mountains",
	"pylon_line",
	"settlement",
	"solar_field",
	"farmstead_ruin",
	"city_skyline",
	"broadcast_tower",
	"dam",
)


def resize_axis(pixels: np.ndarray, new_size: int, axis: int) -> np.ndarray:
	old_size = pixels.shape[axis]
	if old_size == new_size:
		return pixels
	shape = list(pixels.shape)
	shape[axis] = new_size
	result = np.zeros(shape, dtype=np.float32)
	scale = old_size / new_size
	for destination in range(new_size):
		start = destination * scale
		end = (destination + 1) * scale
		first_source = int(start)
		last_source = min(old_size, int(np.ceil(end)))
		for source in range(first_source, last_source):
			weight = max(0.0, min(end, source + 1) - max(start, source))
			if weight == 0.0:
				continue
			source_slice = [slice(None)] * pixels.ndim
			destination_slice = [slice(None)] * pixels.ndim
			source_slice[axis] = source
			destination_slice[axis] = destination
			result[tuple(destination_slice)] += pixels[tuple(source_slice)] * weight
		result[tuple(destination_slice)] /= scale
	return result


def resize_area(pixels: np.ndarray, width: int, height: int) -> np.ndarray:
	return resize_axis(resize_axis(pixels, width, axis=1), height, axis=0)


def load_rgba(path: Path) -> np.ndarray:
	image = bpy.data.images.load(str(path), check_existing=False)
	return np.asarray(image.pixels[:], dtype=np.float32).reshape((image.size[1], image.size[0], 4))


def save_rgba(path: Path, pixels: np.ndarray) -> None:
	height, width, _ = pixels.shape
	image = bpy.data.images.new(path.stem, width=width, height=height, alpha=True, float_buffer=True)
	image.pixels.foreach_set(np.clip(pixels, 0.0, 1.0).reshape(-1))
	image.filepath_raw = str(path)
	image.file_format = "PNG"
	image.save()
	bpy.data.images.remove(image)


def prepare_icon(name: str) -> np.ndarray:
	pixels = load_rgba(SOURCE / f"Compass_{name}.png")
	alpha = pixels[:, :, 3]
	rows, columns = np.where(alpha >= 0.5)
	if len(columns) == 0:
		raise RuntimeError(f"No visible icon pixels in Compass_{name}.png")
	left, right = int(columns.min()), int(columns.max() + 1)
	top, bottom = int(rows.min()), int(rows.max() + 1)
	width, height = right - left, bottom - top
	padding_x = max(2, int(width * 0.025))
	padding_y = max(2, int(height * 0.025))
	left = max(0, left - padding_x)
	right = min(pixels.shape[1], right + padding_x)
	top = max(0, top - padding_y)
	bottom = min(pixels.shape[0], bottom + padding_y)
	cropped = pixels[top:bottom, left:right, :].copy()
	# Remove near-transparent fringe pixels while preserving antialiased painted edges.
	cropped[:, :, 3] = np.where(cropped[:, :, 3] < 0.08, 0.0, cropped[:, :, 3])
	cropped[:, :, :3] *= cropped[:, :, 3:4]
	width, height = cropped.shape[1], cropped.shape[0]
	fit = ICON_SIZE - ICON_MARGIN * 2
	scale = min(fit / width, fit / height)
	new_width = max(1, int(round(width * scale)))
	new_height = max(1, int(round(height * scale)))
	resized = resize_area(cropped, new_width, new_height)
	alpha = resized[:, :, 3:4]
	resized[:, :, :3] = np.divide(resized[:, :, :3], alpha, out=np.zeros_like(resized[:, :, :3]), where=alpha > 0)
	canvas = np.zeros((ICON_SIZE, ICON_SIZE, 4), dtype=np.float32)
	left = (ICON_SIZE - new_width) // 2
	top = (ICON_SIZE - new_height) // 2
	canvas[top:top + new_height, left:left + new_width, :] = resized
	output_path = EXPORT / f"T_Compass_{name}.png"
	save_rgba(output_path, canvas)
	print(f"{name}: source={pixels.shape[1]}x{pixels.shape[0]} crop={width}x{height} export={ICON_SIZE}x{ICON_SIZE}")
	return canvas


def checkerboard(width: int, height: int, tile: int) -> np.ndarray:
	canvas = np.ones((height, width, 4), dtype=np.float32)
	for y in range(height):
		for x in range(width):
			shade = 0.88 if ((x // tile + y // tile) % 2 == 0) else 0.96
			canvas[y, x, :3] = shade
	return canvas


def composite(canvas: np.ndarray, icon: np.ndarray, left: int, top: int) -> None:
	height, width = icon.shape[:2]
	background = canvas[top:top + height, left:left + width, :]
	alpha = icon[:, :, 3:4]
	background[:, :, :3] = icon[:, :, :3] * alpha + background[:, :, :3] * (1.0 - alpha)
	background[:, :, 3] = 1.0


def make_contact_sheet(icons: list[np.ndarray], small: bool = False) -> None:
	cell = 48 if small else ICON_SIZE
	margin, gutter, columns, rows = (12, 12, 4, 2) if small else (24, 16, 4, 2)
	width = margin * 2 + columns * cell + (columns - 1) * gutter
	height = margin * 2 + rows * cell + (rows - 1) * gutter
	canvas = checkerboard(width, height, 8 if small else 16)
	for index, icon in enumerate(icons):
		left = margin + (index % columns) * (cell + gutter)
		top = margin + (index // columns) * (cell + gutter)
		if small:
			icon = resize_area(icon, SMALL_SIZE, SMALL_SIZE)
			icon_height = icon_width = SMALL_SIZE
		else:
			icon_height = icon_width = ICON_SIZE
		composite(canvas, icon, left + (cell - icon_width) // 2, top + (cell - icon_height) // 2)
	name = "CompassLocation_ContactSheet_32px.png" if small else "CompassLocation_ContactSheet.png"
	save_rgba(EXPORT / name, canvas)


if __name__ == "__main__":
	EXPORT.mkdir(parents=True, exist_ok=True)
	icons = [prepare_icon(name) for name in ICON_NAMES]
	make_contact_sheet(icons)
	make_contact_sheet(icons, small=True)
