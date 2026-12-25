# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Make the title screen's textures in Art/Export/Title/ from the generated images in Art/Title/Source/.

The cutouts lose their stray, nearly clear pixels and get solid insides. The wheel's blades are spaced evenly
and its hub moves to the exact centre of its picture, so it can turn around the middle. Every picture keeps its
size, so the rectangles and anchors in Docs/Design/TitleScreenDesign.md hold. The painting is copied unchanged.
The two button faces and the two lamps are also cut from their sheets into textures of their own, because a
button drawn from a shared sheet takes its neighbour's colours into its small mips. A file whose pixels would not
change is left alone, so a rerun with another Pillow version doesn't rewrite it.

Run python Art/Title/clean_title_cutouts.py with Python 3.9+, numpy, scipy and Pillow.
"""
import shutil
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage

SOURCE_FOLDER = Path(__file__).resolve().parent / "Source"
EXPORT_FOLDER = SOURCE_FOLDER.parent.parent / "Export" / "Title"

# Alpha at or below the first value becomes clear, at or above the second solid. Specks of fewer samples
# than the third that touch nothing else are removed.
CUTOUTS = {"Logo": (24, 236, 250), "Buttons": (24, 236, 2000), "Lights": (24, 236, 2000),
	"Rotor": (24, 236, 2000), "Birds": (24, 236, 2000), "Grass": (20, 225, 150), "Flowers": (20, 225, 150)}
# Name: sheet, then left, top, width and height in it. The two faces share one size, as do the two lamps, with
# clear room around each for its mips.
PARTS = {"ButtonGreen": ("Buttons", (56, 134, 1658, 308)), "ButtonCream": ("Buttons", (56, 471, 1658, 308)),
	"LampOff": ("Lights", (447, 110, 480, 480)), "LampOn": ("Lights", (1240, 110, 480, 480))}
ROTOR_HUB = (623.0, 628.0)
ROTOR_HUB_RADIUS = 76.0


def clean(pixels, clear, solid, speck):
	alpha = ((pixels[..., 3] - clear) / (solid - clear)).clip(0, 1)
	labels, count = ndimage.label(alpha > 0, np.ones((3, 3)))
	sizes = np.bincount(labels.ravel(), minlength=count + 1)
	alpha[(sizes < speck)[labels]] = 0
	# Clear and nearly clear samples take the colour of the nearest solid one, so scaling can't pull in a fringe.
	distance, nearest = ndimage.distance_transform_edt(alpha < 0.6, return_indices=True)
	colour = np.where((alpha < 0.35)[..., None], pixels[..., :3][nearest[0], nearest[1]], pixels[..., :3])
	colour[(distance > 40) & (alpha == 0)] = 0
	return np.dstack([colour, alpha * 255])


def true_wheel(pixels):
	"""Space the blades evenly and bring the ring and the tips to one radius."""
	steps = 3600
	angles = np.arange(steps) * 2 * np.pi / steps
	radii = np.arange(600)[:, None]
	alpha = ndimage.map_coordinates(pixels[..., 3], [ROTOR_HUB[1] + radii * np.sin(angles),
		ROTOR_HUB[0] + radii * np.cos(angles)], order=1) > 128
	blade = alpha[470:510].mean(axis=0) > 0.5
	edges = np.diff(np.r_[blade[-1], blade].astype(int))
	starts, ends = np.nonzero(edges == 1)[0], np.nonzero(edges == -1)[0]
	if ends[0] < starts[0]:
		ends = np.r_[ends[1:], ends[0] + steps]
	centres = (starts + ends) / 2
	count = len(centres)
	tips = np.array([np.nonzero(alpha[:, int(c) % steps])[0].max() for c in centres], float)
	gaps = (centres + np.r_[centres[1:], centres[0] + steps]) / 2
	rows = np.arange(370, 440)
	rings = np.array([(rows[alpha[370:440, int(g) % steps]]).mean() for g in gaps])

	def around(places, values):
		places, values = np.asarray(places), np.asarray(values)
		order = np.argsort(places % steps)
		return np.interp(np.arange(steps), (places % steps)[order], values[order], period=steps)

	tip_at, ring_at = around(centres, tips), around(gaps, rings)
	tip, ring = tips.mean(), rings.mean()
	size = pixels.shape[0]
	middle = (size - 1) / 2
	ys, xs = np.mgrid[0:size, 0:size] - middle
	radius = np.hypot(xs, ys)
	turn = (np.degrees(np.arctan2(ys, xs)) * steps / 360) % steps
	# Even places for the blades, as close as possible to where they were.
	even = np.arange(count) * steps / count
	even += (centres - even).mean()
	knots = np.r_[even[-1] - steps, even, even[0] + steps]
	sources = np.r_[centres[-1] - steps, centres, centres[0] + steps]
	wrapped = (turn - knots[1]) % steps + knots[1]
	source_turn = np.interp(wrapped, knots, sources)
	index = np.round(source_turn).astype(int) % steps
	r_ring, r_tip = ring_at[index], tip_at[index]
	hub = ROTOR_HUB_RADIUS
	source_radius = np.where(radius < hub, radius, np.where(radius < ring,
		hub + (radius - hub) * (r_ring - hub) / (ring - hub), r_ring + (radius - ring) * (r_tip - r_ring) / (tip - ring)))
	angle = source_turn * 2 * np.pi / steps
	# The hub keeps its own drawing; only the spokes and blades move.
	free = ((radius - hub * 0.9) / (hub * 0.5)).clip(0, 1)
	plain = turn * 2 * np.pi / steps
	angle = plain + ((angle - plain + np.pi) % (2 * np.pi) - np.pi) * free
	places = [ROTOR_HUB[1] + source_radius * np.sin(angle), ROTOR_HUB[0] + source_radius * np.cos(angle)]
	weight = pixels[..., 3:] / 255
	layers = np.dstack([pixels[..., :3] * weight, pixels[..., 3:]])
	moved = np.dstack([ndimage.map_coordinates(layers[..., i], places, order=1) for i in range(4)])
	cover = moved[..., 3:] / 255
	moved[..., :3] = np.divide(moved[..., :3], cover, out=np.zeros_like(moved[..., :3]), where=cover > 0.004)
	return moved


def save_if_changed(pixels, path):
	if path.exists() and np.array_equal(np.asarray(Image.open(path).convert("RGBA")), pixels):
		return
	Image.fromarray(pixels, "RGBA").save(path)


def main():
	EXPORT_FOLDER.mkdir(parents=True, exist_ok=True)
	shutil.copyfile(SOURCE_FOLDER / "Scene-Codex.png", EXPORT_FOLDER / "T_Title_Scene.png")
	for name, limits in CUTOUTS.items():
		pixels = np.asarray(Image.open(SOURCE_FOLDER / f"{name}-Codex.png").convert("RGBA"), np.float64)
		if name == "Rotor":
			pixels = true_wheel(pixels)
		result = clean(pixels, *limits).clip(0, 255).round().astype(np.uint8)
		save_if_changed(result, EXPORT_FOLDER / f"T_Title_{name}.png")
		for part, (sheet, (left, top, width, height)) in PARTS.items():
			if sheet == name:
				save_if_changed(result[top:top + height, left:left + width], EXPORT_FOLDER / f"T_Title_{part}.png")


if __name__ == "__main__":
	main()
