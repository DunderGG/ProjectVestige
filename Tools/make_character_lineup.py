# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Draw every character with a concept sheet side by side, at one scale.

    python Tools/make_character_lineup.py

Needs Pillow. It writes Docs/Spoilers/Characters/LineUp.jpg from the sheets in
Images/ConceptArt/ and the cut-out masks in Docs/Spoilers/Characters/LineUp/.

To add a character, add a Figure to ROWS and run the script once with
`pip install "rembg[cpu]"`: it cuts out any figure without a mask (the first time it
downloads a 1 GB model) and saves the mask, so later runs need only Pillow. Then add
the character to the README beside the picture.

After replacing a sheet or moving a box, delete that figure's mask, or the new picture
is cut out along the old outline.
"""

from dataclasses import dataclass
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SHEETS = ROOT / "Images/ConceptArt"
MASKS = ROOT / "Docs/Spoilers/Characters/LineUp"
OUTPUT = ROOT / "Docs/Spoilers/Characters/LineUp.jpg"

WIDTH = 2000
PIXELS_PER_METRE = 370
ROW_HEIGHT_METRES = 2.3
LABEL_HEIGHT = 150
MARGIN = 90
GUIDE_STEP_METRES = 0.5
SOLID = 128

TOP_COLOUR = (112, 116, 104)
BOTTOM_COLOUR = (74, 76, 70)
GUIDE_COLOUR = (134, 138, 125)
FLOOR_COLOUR = (190, 180, 150)
TEXT_COLOUR = (244, 236, 214)
QUIET_COLOUR = (206, 202, 184)


@dataclass(frozen=True)
class Figure:
    """One front view on a concept sheet, and how tall the character stands."""

    name: str
    sheet: str
    box: tuple  # Left, top, right and bottom of the front view on the sheet, in pixels.
    metres: float  # From the soles to the top of the head, hair included and antennas not.
    settled: bool = False  # Whether a document gives the height. If not, it is a guess for this picture.
    head_top: int = 0  # Pixels from the box's top to the top of the head, where an antenna is higher.
    note: str = ""


ROWS = (
    (
        Figure("Hob", "Hob-CGPT.png", (235, 0, 600, 832), 1.50, True, head_top=38),
        Figure("Gage", "Engineer-CGPT.png", (300, 0, 680, 742), 1.70, head_top=28),
        Figure("Cleo", "Characters/Cleo-Turnaround-Codex.png", (265, 0, 590, 845), 1.90, True),
        Figure("The Greeter", "Characters/Greeter-Codex.png", (470, 0, 740, 622), 2.10, True),
    ),
    (
        Figure("The sleeper", "Characters/SleeperF-Codex.png", (626, 62, 895, 803), 1.74, True, note="player, feminine build"),
        Figure("The sleeper", "Characters/SleeperM-Codex.png", (491, 38, 750, 752), 1.82, True, note="player, masculine build"),
        Figure("Alice", "Alice-GMN.jpg", (700, 0, 1190, 1140), 1.70),
        Figure("Reed", "Reed-GMN.jpg", (715, 0, 1190, 1140), 1.80),
        Figure("The nomad", "NomadF-CGPT.png", (325, 0, 600, 735), 1.70, note="one of two versions"),
        Figure("The nomad", "NomadM-CGPT.png", (318, 0, 625, 735), 1.80, note="one of two versions"),
    ),
)


def cut_mask(front_view):
    """Find the figure on its background. Only a new character needs this, and rembg."""
    from rembg import new_session, remove

    return remove(front_view, session=new_session("birefnet-general"), only_mask=True)


def load_figure(figure):
    """Return the figure on a transparent background, scaled, with only the pixels it covers."""
    front_view = Image.open(SHEETS / figure.sheet).convert("RGB").crop(figure.box)
    mask_path = MASKS / f"{Path(figure.sheet).stem}.png"
    if not mask_path.exists():
        MASKS.mkdir(exist_ok=True)
        cut_mask(front_view).save(mask_path, optimize=True)
    mask = Image.open(mask_path).convert("L")
    if mask.size != front_view.size:
        raise SystemExit(f"{mask_path} doesn't fit the box of {figure.sheet}. Delete it to have it cut again.")

    left, top, right, soles = mask.point(lambda value: 255 * (value >= SOLID)).getbbox()
    scale = figure.metres * PIXELS_PER_METRE / (soles - (figure.head_top or top))
    front_view.putalpha(mask)
    cutout = front_view.crop((left, top, right, soles))
    size = (round(cutout.width * scale), round(cutout.height * scale))
    return cutout.resize(size, Image.Resampling.LANCZOS)


def draw_background(size):
    """Fade from one plain colour to another, light enough for dark coats and dark enough for white china."""
    fade = Image.linear_gradient("L").resize(size)
    return Image.composite(Image.new("RGB", size, BOTTOM_COLOUR), Image.new("RGB", size, TOP_COLOUR), fade)


def draw_guides(draw, floor):
    """Draw a line for every half metre, so heights can be compared between the rows."""
    font = ImageFont.load_default(22)
    metres = GUIDE_STEP_METRES
    while metres < ROW_HEIGHT_METRES:
        y = floor - round(metres * PIXELS_PER_METRE)
        draw.line((MARGIN, y, WIDTH - MARGIN / 3, y), fill=GUIDE_COLOUR, width=2)
        draw.text((MARGIN - 12, y), f"{metres:.1f} m", font=font, fill=QUIET_COLOUR, anchor="rm")
        metres += GUIDE_STEP_METRES
    draw.line((MARGIN, floor, WIDTH - MARGIN / 3, floor), fill=FLOOR_COLOUR, width=3)


def draw_row(picture, row, floor):
    """Stand a row of figures on one floor line, evenly spaced, with their names below."""
    draw = ImageDraw.Draw(picture)
    draw_guides(draw, floor)
    column = (WIDTH - MARGIN) / len(row)
    for index, figure in enumerate(row):
        centre = round(MARGIN + column * (index + 0.5))
        cutout = load_figure(figure)
        picture.paste(cutout, (centre - cutout.width // 2, floor - cutout.height), cutout)
        height = f"{figure.metres:.2f} m" if figure.settled else f"{figure.metres:.1f} m (a guess)"
        draw.text((centre, floor + 40), figure.name, font=ImageFont.load_default(36), fill=TEXT_COLOUR, anchor="mm")
        for line, text in enumerate((height, figure.note)):
            y = floor + 78 + 30 * line
            draw.text((centre, y), text, font=ImageFont.load_default(22), fill=QUIET_COLOUR, anchor="mm")


def main():
    row_height = round(ROW_HEIGHT_METRES * PIXELS_PER_METRE)
    picture = draw_background((WIDTH, len(ROWS) * (row_height + LABEL_HEIGHT)))
    for index, row in enumerate(ROWS):
        draw_row(picture, row, index * (row_height + LABEL_HEIGHT) + row_height)
    picture.save(OUTPUT, quality=88, optimize=True)
    print(f"Wrote {OUTPUT.relative_to(ROOT)}, {picture.width} x {picture.height}")


if __name__ == "__main__":
    main()
