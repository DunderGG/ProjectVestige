# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Generates the night sky's starfield as an equirectangular texture, from a seed, with no star
catalogue or photograph behind it: every star's place, brightness and colour is drawn here.

The game's map is T_NightSky (Docs/Systems/04-Time.md, "The night sky"): variant B in the hemisphere
layout, 4096 x 1024, written to Art/Export/T_NightSky.png and imported by EditorScripts/SetUpNightSky.py.
The other variants and the full 2:1 layout remain for comparison; they write T_NightSky_<variant>[_full].png.

Variants (the prototype's; @DunderGG chose B on 2026-11-28):
    A  realistic: many faint stars and few bright ones (a magnitude-like distribution), blackbody
       tints (mostly white and pale yellow, some blue-white and orange), a Milky Way band with dust
       lanes and faint unresolved stars along it.
    B  A graded to the game: the same sky (same seed) with the faint end cut, softer and less
       saturated stars, and a subtler Milky Way tinted toward the moonlit night (slate blue).
    C  stylized: fewer, larger, soft round stars, a handful of bright accent stars with a soft halo,
       and a broad painterly band instead of a detailed Milky Way.

Mapping (M_NightSky uses the same): a texel's direction from the viewer is
    u = atan2(y, x) / (2 pi) + 0.5        v = acos(z) / THETA_MAX        (Unreal axes: Z up, v = 0 at the zenith)
THETA_MAX is 90 + HEMISPHERE_BOTTOM_DEG = 104 degrees in the hemisphere layout (the last row ends 14
degrees below the horizon; the material's constant HemisphereBottom must match), and 180 in the full one.
Every star and the Milky Way are drawn in direction space (by angle on the sphere, never in texel
space), so stars stay round at the zenith, are smooth along u there, and nothing breaks at the u = 0 / 1
seam. Stars below BELOW_HORIZON_LIMIT_Z are skipped: the ground hides them. Star sizes are in u texels
(360 / width degrees), the same in both layouts; variant B's faintest stars are 2 texels across at half
maximum, so they stay steady at 1280 x 800.

The texture is colour: import it sRGB on, compression Default (BC1/DXT1), mips on, Texture Group
Skybox, address Wrap in U and Clamp in V, Never Stream (the material doesn't use the mesh's UVs). The stars are drawn with a soft shoulder (1 - exp(-x)), so the
brightest ones saturate gently rather than clipping.

Run from the project folder, with Blender's Python (no bpy needed) or any Python with numpy:
    blender --background --python-exit-code 1 --python Art/Blender/make_night_sky.py -- [--variant A|B|C|all] [--layout hemisphere|full] [--out-dir DIR] [--seed N]
The defaults (variant B, hemisphere layout, seed 20261128) write Art/Export/T_NightSky.png. Prints each
texture's size, star count and memory.
"""

import argparse
import math
import os
import struct
import sys
import time
import zlib

import numpy as np

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
EXPORT_DIR = os.path.join(ROOT, "Art", "Export")
DEFAULT_SEED = 20261128

BELOW_HORIZON_LIMIT_Z = -0.25  # about 14 degrees below the horizon: margin for hills and camera height
# The hemisphere layout's last row ends this far below the horizon. M_NightSky's HemisphereBottom matches it.
HEMISPHERE_BOTTOM_DEG = 14.0
# Layouts: (height as a fraction of width, polar angle of the bottom edge in radians).
LAYOUTS = {
    "hemisphere": (0.25, math.radians(90.0 + HEMISPHERE_BOTTOM_DEG)),
    "full": (0.5, math.pi),
}
DEFAULT_VARIANT = "B"
DEFAULT_LAYOUT = "hemisphere"
GAME_TEXTURE_NAME = "T_NightSky"

# Number of stars brighter than magnitude m grows about 10^(0.48 m) in the real sky.
MAGNITUDE_SLOPE = 0.48
# Seen brightness against flux: below 1 compresses the 1,000-fold range into an 8-bit texture.
BRIGHTNESS_EXPONENT = 0.75
# The brightest stars stop there: at night the auto exposure lifts the sky a lot, and a brighter star
# blooms into a disc the size of a moon.
MAX_SEEN = 4.0

# Star colour classes as (share, temperature range in kelvin). Mostly white and pale yellow.
TEMPERATURE_CLASSES = (
    (0.10, (8500.0, 14000.0)),  # blue-white
    (0.20, (6500.0, 8500.0)),   # white
    (0.40, (5200.0, 6500.0)),   # pale yellow-white
    (0.22, (4000.0, 5200.0)),   # pale orange
    (0.08, (3200.0, 4000.0)),   # orange
)

VARIANTS = {
    "A": dict(
        width=4096, star_count=16000, magnitude_range=(-1.2, 7.0), reference_magnitude=1.5,
        band_star_count=26000, band_magnitude_range=(6.0, 8.6),
        saturation=0.6, core_sigma_texels=0.45, peak=1.0, halo=0.06, halo_from=2.5,
        band_peak=0.04, band_tint_core=(1.0, 0.93, 0.84), band_tint_arm=(0.86, 0.9, 1.0), dust=0.75,
        style="real",
    ),
    "B": dict(
        width=4096, star_count=16000, magnitude_range=(-1.2, 7.0), reference_magnitude=1.5,
        magnitude_cut=5.6,  # the same draw as A, faint end removed: about a third of A's stars
        band_star_count=26000, band_magnitude_range=(6.0, 8.6), band_star_keep=0.25,
        # 0.85 texels: 2 texels across at half maximum, so the faintest stars don't shimmer (the prototype
        # had 0.7); the peak is lowered from 0.8 so each star's total light stays close to the prototype's.
        saturation=0.38, core_sigma_texels=0.85, peak=0.7, halo=0.045, halo_from=2.5,
        band_peak=0.02, band_tint_core=(0.80, 0.84, 0.95), band_tint_arm=(0.70, 0.78, 0.95), dust=0.45,
        style="real",
    ),
    "C": dict(
        width=4096, star_count=900, accent_count=14, saturation=0.35,
        radius_deg=(0.09, 0.30), accent_radius_deg=0.42, accent_halo_deg=1.6,
        band_peak=0.022, band_tint_core=(0.78, 0.82, 0.95), band_tint_arm=(0.72, 0.78, 0.95),
        style="stylized",
    ),
}

# Milky Way: its pole (the band is the great circle around it) tilted so the band crosses the sky
# from one horizon to the other, up to about 68 degrees high, as on a mid-latitude summer night.
GALACTIC_POLE = (0.45, -0.78, 0.38)
GALACTIC_CENTRE_HINT = (0.85, 0.45, 0.0)  # the bright bulge sits low in this direction
BAND_HALF_WIDTH_DEG = 9.0
BULGE_LENGTH_DEG = 35.0


# ---------------------------------------------------------------------------
# Directions and colour


def texel_directions(width, height, theta_max, row_slice=slice(None)):
    """Unit directions (rows, width, 3) of the texel centres in the rows asked for."""
    rows = np.arange(height, dtype=np.float32)[row_slice]
    theta = (rows + 0.5) / height * theta_max
    phi = (np.arange(width, dtype=np.float32) + 0.5) / width * 2.0 * math.pi - math.pi
    st, ct = np.sin(theta)[:, None], np.cos(theta)[:, None]
    return np.stack(np.broadcast_arrays(st * np.cos(phi)[None, :], st * np.sin(phi)[None, :], ct), axis=-1)


def normalize(v):
    v = np.asarray(v, dtype=np.float64)
    return v / np.linalg.norm(v)


def blackbody_rgb(kelvin):
    """Linear RGB of a blackbody (a fit good from 1,000 K to 40,000 K), scaled to luminance 1."""
    t = kelvin / 100.0
    r = 255.0 if t <= 66 else 329.698727446 * (t - 60) ** -0.1332047592
    g = 99.4708025861 * math.log(t) - 161.1195681661 if t <= 66 else 288.1221695283 * (t - 60) ** -0.0755148492
    b = 255.0 if t >= 66 else (0.0 if t <= 19 else 138.5177312231 * math.log(t - 10) - 305.0447927307)
    srgb = np.clip(np.array([r, g, b]) / 255.0, 0.0, 1.0)
    lin = np.where(srgb <= 0.04045, srgb / 12.92, ((srgb + 0.055) / 1.055) ** 2.4)
    return lin / max(1e-6, float(lin @ np.array([0.2126, 0.7152, 0.0722])))


def star_tint(rng, saturation):
    share = np.array([c[0] for c in TEMPERATURE_CLASSES])
    low, high = TEMPERATURE_CLASSES[rng.choice(len(TEMPERATURE_CLASSES), p=share / share.sum())][1]
    colour = blackbody_rgb(rng.uniform(low, high))
    # The eye sees star colours faintly: blend toward white of the same luminance.
    return 1.0 + (colour - 1.0) * saturation


def random_directions(rng, count):
    """Uniform on the sphere, without the part the ground always hides."""
    z = rng.uniform(BELOW_HORIZON_LIMIT_Z, 1.0, count)
    phi = rng.uniform(-math.pi, math.pi, count)
    s = np.sqrt(1.0 - z * z)
    return np.stack([s * np.cos(phi), s * np.sin(phi), z], axis=-1)


def magnitudes(rng, count, low, high):
    """Magnitudes in [low, high] with N(< m) proportional to 10^(MAGNITUDE_SLOPE m)."""
    a = MAGNITUDE_SLOPE * math.log(10.0)
    e0, e1 = math.exp(a * low), math.exp(a * high)
    return np.log(e0 + rng.uniform(0.0, 1.0, count) * (e1 - e0)) / a


# ---------------------------------------------------------------------------
# Drawing


def splat(image, theta_max, direction, sigma, colour, profile="gauss", radius=None):
    """Adds one round spot centred on direction, sized in radians on the sphere (not in texels)."""
    height, width, _ = image.shape
    if radius is None:
        radius = 3.2 * sigma
    theta = math.acos(max(-1.0, min(1.0, direction[2])))
    phi = math.atan2(direction[1], direction[0])
    row0 = max(0, int(math.floor((theta - radius) / theta_max * height)))
    row1 = min(height, int(math.ceil((theta + radius) / theta_max * height)) + 1)
    if row1 <= row0:
        return
    sin_min = min(math.sin(max(1e-4, theta - radius)), math.sin(min(math.pi - 1e-4, theta + radius)))
    near_pole = theta - radius <= 0.0 or theta + radius >= math.pi
    half_cols = width if near_pole else int(math.ceil(radius / max(sin_min, 1e-4) / (2 * math.pi) * width)) + 1
    centre_col = int((phi + math.pi) / (2 * math.pi) * width)
    if 2 * half_cols + 1 >= width:
        cols = np.arange(width)
    else:
        cols = np.arange(centre_col - half_cols, centre_col + half_cols + 1) % width
    rows = np.arange(row0, row1)
    dirs = texel_directions(width, height, theta_max, slice(row0, row1))[:, cols, :]
    cos_angle = np.clip(dirs @ np.asarray(direction, dtype=np.float32), -1.0, 1.0)
    angle_sq = 2.0 * (1.0 - cos_angle)  # chord squared: the angle squared for small spots
    if profile == "gauss":
        weight = np.exp(-angle_sq / (2.0 * sigma * sigma))
    else:  # "disc": a soft-edged round disc of the given radius, for the stylized stars
        d = np.sqrt(angle_sq) / radius
        weight = np.clip((1.0 - d) / 0.45, 0.0, 1.0)
        weight = weight * weight * (3.0 - 2.0 * weight)
    image[np.ix_(rows, cols)] += weight[..., None].astype(np.float32) * np.asarray(colour, dtype=np.float32)


class ValueNoise3D:
    """Smooth 3D value noise on a hashed lattice: evaluated on directions, so seamless on the sphere."""

    def __init__(self, rng):
        self.perm = rng.permutation(256).astype(np.int64)
        self.values = rng.uniform(-1.0, 1.0, 256).astype(np.float32)

    def _hash(self, x, y, z):
        p = self.perm
        return self.values[p[(p[(p[x & 255] + y) & 255] + z) & 255]]

    def __call__(self, points):
        cell = np.floor(points).astype(np.int64)
        f = (points - cell).astype(np.float32)
        f = f * f * (3.0 - 2.0 * f)
        x, y, z = cell[..., 0], cell[..., 1], cell[..., 2]
        fx, fy, fz = f[..., 0], f[..., 1], f[..., 2]
        out = 0.0
        for dx in (0, 1):
            wx = fx if dx else 1.0 - fx
            for dy in (0, 1):
                wy = fy if dy else 1.0 - fy
                for dz in (0, 1):
                    wz = fz if dz else 1.0 - fz
                    out = out + wx * wy * wz * self._hash(x + dx, y + dy, z + dz)
        return out

    def fbm(self, dirs, base_frequency, octaves, gain=0.5):
        total, amplitude, norm, frequency = 0.0, 1.0, 0.0, base_frequency
        for i in range(octaves):
            offset = np.float32(17.3 * (i + 1))
            total = total + amplitude * self(dirs * frequency + offset)
            norm += amplitude
            amplitude *= gain
            frequency *= 2.03
        return total / norm  # about -1 to 1


def galactic_frame():
    pole = normalize(GALACTIC_POLE)
    centre = normalize(np.array(GALACTIC_CENTRE_HINT) - pole * (pole @ normalize(GALACTIC_CENTRE_HINT)))
    return pole, centre, np.cross(pole, centre)


def galactic_coordinates(dirs):
    """Latitude b (from the band's centre line) and longitude l (from the bulge), in radians."""
    pole, centre, side = galactic_frame()
    b = np.arcsin(np.clip(dirs @ pole.astype(np.float32), -1.0, 1.0))
    l = np.arctan2(dirs @ side.astype(np.float32), dirs @ centre.astype(np.float32))
    return b, l


def milky_way(width, height, theta_max, rng, settings):
    """The band's diffuse glow at half resolution (it has no fine detail), as linear RGB."""
    w, h = width // 2, height // 2
    dirs = texel_directions(w, h, theta_max)
    noise = ValueNoise3D(rng)
    b, l = galactic_coordinates(dirs)
    painterly = settings["style"] == "stylized"

    half_width = np.radians(BAND_HALF_WIDTH_DEG) * (1.0 + 0.35 * noise.fbm(dirs, 1.5, 3))
    bulge = np.exp(-0.5 * (l / np.radians(BULGE_LENGTH_DEG)) ** 2)
    half_width = half_width * (1.0 + 0.6 * bulge)
    band = np.exp(-0.5 * (b / half_width) ** 2)
    if painterly:
        clumps = 0.75 + 0.25 * noise.fbm(dirs, 2.0, 2)
        band = band * clumps * (0.8 + 0.5 * bulge)
    else:
        clumps = np.clip(0.65 + 0.55 * noise.fbm(dirs, 5.0, 5, 0.55), 0.0, None)
        band = band * clumps * (0.7 + 1.1 * bulge)
        # Dust lanes: a dark rift wandering along the centre line, broken up by noise.
        rift_offset = np.radians(2.5) * noise.fbm(dirs, 2.5, 2)
        rift = np.exp(-0.5 * ((b - rift_offset) / np.radians(2.2 + 1.5 * bulge)) ** 2)
        rift = rift * np.clip(0.55 + 0.7 * noise.fbm(dirs + 5.0, 6.0, 4), 0.0, 1.0)
        band = band * (1.0 - settings["dust"] * rift)
    tint_core = np.array(settings["band_tint_core"], dtype=np.float32)
    tint_arm = np.array(settings["band_tint_arm"], dtype=np.float32)
    tint = tint_arm + (tint_core - tint_arm) * bulge[..., None]
    glow = (band * settings["band_peak"])[..., None] * tint
    return upsample2(glow.astype(np.float32))


def upsample2(img):
    """Bilinear 2x upsample, wrapping in u."""
    h, w, c = img.shape
    ys = np.clip((np.arange(2 * h) + 0.5) / 2.0 - 0.5, 0, h - 1)
    y0 = np.floor(ys).astype(int)
    y1 = np.minimum(y0 + 1, h - 1)
    fy = (ys - y0)[:, None, None]
    xs = (np.arange(2 * w) + 0.5) / 2.0 - 0.5
    x0 = np.floor(xs).astype(int)
    fx = (xs - x0)[None, :, None]
    x0 %= w
    x1 = (x0 + 1) % w
    rows = img[y0] * (1 - fy) + img[y1] * fy
    return rows[:, x0] * (1 - fx) + rows[:, x1] * fx


def band_weight(dirs):
    b, l = galactic_coordinates(dirs.astype(np.float32))
    bulge = np.exp(-0.5 * (l / np.radians(BULGE_LENGTH_DEG)) ** 2)
    return np.exp(-0.5 * (b / np.radians(BAND_HALF_WIDTH_DEG * (1.0 + 0.6 * bulge))) ** 2) * (0.6 + 0.4 * bulge)


def draw_realistic(image, theta_max, rng, settings):
    texel = 2.0 * math.pi / image.shape[1]  # one u texel, in radians
    mags = magnitudes(rng, settings["star_count"], *settings["magnitude_range"])
    dirs = random_directions(rng, settings["star_count"])
    tints = [star_tint(rng, 1.0) for _ in range(settings["star_count"])]  # full colour, scaled below

    # Faint unresolved stars that thicken the band: drawn where band_weight says, by rejection.
    band_dirs = []
    while sum(len(d) for d in band_dirs) < settings["band_star_count"]:
        cand = random_directions(rng, 20000)
        band_dirs.append(cand[rng.uniform(0, 1, len(cand)) < band_weight(cand)])
    band_dirs = np.concatenate(band_dirs)[: settings["band_star_count"]]
    band_mags = magnitudes(rng, len(band_dirs), *settings["band_magnitude_range"])
    band_tints = [star_tint(rng, 1.0) for _ in range(len(band_dirs))]
    band_keep = rng.uniform(0, 1, len(band_dirs)) < settings.get("band_star_keep", 1.0)

    cut = settings.get("magnitude_cut", 99.0)
    drawn = 0
    all_stars = [(d, m, t) for d, m, t in zip(dirs, mags, tints) if m <= cut]
    all_stars += [(d, m, t) for d, m, t, k in zip(band_dirs, band_mags, band_tints, band_keep) if k]
    for direction, magnitude, tint in all_stars:
        flux = 10.0 ** (-0.4 * (magnitude - settings["reference_magnitude"]))
        seen = min(flux ** BRIGHTNESS_EXPONENT, MAX_SEEN)
        colour = 1.0 + (tint - 1.0) * settings["saturation"]
        # Faint stars dim; bright ones stop getting brighter and grow a little instead (the eye's glare).
        sigma = settings["core_sigma_texels"] * texel * max(1.0, seen) ** 0.25
        splat(image, theta_max, direction, sigma, colour * settings["peak"] * min(seen, 1.0))
        if seen > settings["halo_from"]:
            splat(image, theta_max, direction, sigma * 5.0, colour * settings["halo"] * math.log(seen / settings["halo_from"] + 1.0))
        drawn += 1
    return drawn


def draw_stylized(image, theta_max, rng, settings):
    count = settings["star_count"]
    dirs = random_directions(rng, count)
    # Flatter brightness spread than a real sky: most stars mid-bright, so they read as shapes.
    strength = rng.uniform(0.0, 1.0, count) ** 1.8
    r0, r1 = np.radians(settings["radius_deg"])
    for direction, s in zip(dirs, strength):
        colour = star_tint(rng, settings["saturation"])
        splat(image, theta_max, direction, None, colour * (0.35 + 0.55 * s), profile="disc", radius=float(r0 + (r1 - r0) * s))
    for direction in random_directions(rng, settings["accent_count"] * 3)[: settings["accent_count"]]:
        if direction[2] < 0.15:
            continue  # accents only well above the horizon, where they're seen
        colour = star_tint(rng, settings["saturation"] * 0.7)
        splat(image, theta_max, direction, None, colour * 1.0, profile="disc", radius=float(np.radians(settings["accent_radius_deg"])))
        splat(image, theta_max, direction, np.radians(settings["accent_halo_deg"]) / 2.5, colour * 0.09)
    return count


# ---------------------------------------------------------------------------
# Output


def to_srgb8(linear):
    shoulder = 1.0 - np.exp(-np.clip(linear, 0.0, None))  # soft clip: bright stars saturate gently
    s = np.where(shoulder <= 0.0031308, shoulder * 12.92, 1.055 * np.power(shoulder, 1.0 / 2.4) - 0.055)
    return np.clip(np.round(s * 255.0), 0, 255).astype(np.uint8)


def save_png(rgb8, path):
    """An 8-bit RGB PNG, written directly (no image library needed)."""
    height, width, _ = rgb8.shape
    raw = b"".join(b"\x00" + rgb8[y].tobytes() for y in range(height))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


def seam_and_pole_report(rgb8):
    """Two numbers to check the texture's own edges: the colour step across the u seam and the
    spread across the top row (one point, the zenith, so it should be nearly uniform)."""
    left, right = rgb8[:, 0, :].astype(int), rgb8[:, -1, :].astype(int)
    inner = np.abs(rgb8[:, 1, :].astype(int) - rgb8[:, 0, :].astype(int)).mean()
    return np.abs(left - right).mean(), inner, rgb8[0].astype(int).std()


def texture_name(variant, layout):
    if variant == DEFAULT_VARIANT and layout == DEFAULT_LAYOUT:
        return GAME_TEXTURE_NAME
    return "%s_%s%s" % (GAME_TEXTURE_NAME, variant, "" if layout == DEFAULT_LAYOUT else "_" + layout)


def make_variant(name, layout, seed, out_dir):
    settings = VARIANTS[name]
    height_fraction, theta_max = LAYOUTS[layout]
    width = settings["width"]
    height = int(width * height_fraction)
    rng = np.random.default_rng(seed)
    start = time.time()
    image = np.zeros((height, width, 3), dtype=np.float32)
    band_rng = np.random.default_rng(seed + 1)  # the band's own stream: same band in A and B
    image += milky_way(width, height, theta_max, band_rng, settings)
    draw = draw_realistic if settings["style"] == "real" else draw_stylized
    stars = draw(image, theta_max, rng, settings)
    rgb8 = to_srgb8(image)
    path = os.path.join(out_dir, texture_name(name, layout) + ".png")
    save_png(rgb8, path)
    seam, neighbour, pole = seam_and_pole_report(rgb8)
    bc1_mb = width * height / 2 / 1024 / 1024 * 4 / 3
    print("NIGHTSKY %s: %dx%d, %d stars drawn, %.1f s, seam step %.2f (neighbour step %.2f), zenith row spread %.2f, BC1 with mips %.2f MB -> %s"
        % (name, width, height, stars, time.time() - start, seam, neighbour, pole, bc1_mb, path))


def main(argv):
    parser = argparse.ArgumentParser()
    parser.add_argument("--variant", default=DEFAULT_VARIANT, help="A, B, C or all")
    parser.add_argument("--layout", default=DEFAULT_LAYOUT, choices=sorted(LAYOUTS))
    parser.add_argument("--out-dir", default=EXPORT_DIR)
    parser.add_argument("--seed", type=int, default=DEFAULT_SEED)
    args = parser.parse_args(argv)
    os.makedirs(args.out_dir, exist_ok=True)
    names = sorted(VARIANTS) if args.variant == "all" else [args.variant]
    for name in names:
        make_variant(name, args.layout, args.seed, args.out_dir)


if __name__ == "__main__":
    if "--" in sys.argv:
        main(sys.argv[sys.argv.index("--") + 1:])
    elif "blender" in os.path.basename(sys.argv[0]).lower():
        main([])  # run by Blender with no arguments of its own: Blender's are not ours
    else:
        main(sys.argv[1:])
