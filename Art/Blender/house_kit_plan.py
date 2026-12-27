# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
The farmhouse kit's plain data: the material slots with their texture sets and tints, and where each
piece of the farmhouse stands. No Blender in here, so the editor's Python can read it when it imports
the kit and places the house (sys.path.append("<project>/Art/Blender"), then "import house_kit_plan").
make_house_kit.py, house_kit_assembly.py and prepare_house_textures.py read the same values, so the
house that is checked and rendered in Blender is the one that is placed.
"""

from dataclasses import dataclass

from vestige_art.palette import hex_to_linear

# --- Textures (Art/Export/House/T_House_<set>_{BaseColor,ARM,Normal}.jpg) ------------------------------
BASE_MEAN = 0.5             # linear mean of each channel of every BaseColor; the tints count on it

SIDING_TILE_M = 2.1         # the side of one siding texture tile; a third over life size, for chunkier boards
BOARDS_PER_TILE = 14        # clapboards in one tile: a 15 cm pitch
ROOF_TILE_M = 2.0
INSIDE_TILE_M = 2.0
FLOOR_TILE_M = 2.0          # a slab's width, so slabs join
PLANKS_TILE_M = 2.0


@dataclass(frozen=True)
class Surface:
    """A material slot: the texture set, the colour it should average (see tint), the stand-in
    roughness and the tile in metres. A painted slot also has the colour of its bare wood: the material
    tints by colour where the ARM map's blue (the paint mask) is 1 and by wood where it is 0, and isn't
    metal. The other fields only matter to the Blender script's UVs."""
    textures: str
    colour: str
    roughness: float
    tile: float
    plank: float = None     # planks set: the middle (u) of the plank this slot uses
    boards: tuple = None    # siding set used as trim: (board for a narrow part, lower board of the two
    #                         for a wide one), counted from v = 0; none of these has a butt joint
    v_offset: float = None  # m; a fixed height offset in place of the piece's own texture shift
    wood: str = None        # the bare wood under peeling paint


TRIM_BOARDS = (4, 1)        # the scan's boards without a butt joint: 4 alone, 1 and 2 together
WOOD = "776C5C"             # weathered wood under the siding's and the shutters' paint

SURFACES = {
    "MI_House_Siding": Surface("Siding", "B1AEA5", 0.85, SIDING_TILE_M, wood=WOOD),
    "MI_House_Trim": Surface("Siding", "94836A", 0.80, SIDING_TILE_M, boards=TRIM_BOARDS, wood="6F6555"),
    "MI_House_Shutter": Surface("Siding", "4C665F", 0.80, SIDING_TILE_M, boards=TRIM_BOARDS, wood=WOOD),
    "MI_House_Roof": Surface("Roof", "566F6A", 0.60, ROOF_TILE_M),
    "MI_House_RoofRust": Surface("Roof", "75503D", 0.85, ROOF_TILE_M),
    # 0.7 m up, so the scan's cluster of flakes sits by the skirting and not at eye height.
    "MI_House_Inside": Surface("Inside", "C4B999", 0.90, INSIDE_TILE_M, v_offset=0.7),
    "MI_House_Floor": Surface("Floor", "8F8468", 0.60, FLOOR_TILE_M),
    "MI_House_Timber": Surface("Planks", "705E49", 0.85, PLANKS_TILE_M, plank=1835 / 2048),
}


def tint(colour):
    """The material instance's Tint parameter, linear (it may exceed 1): a BaseColor texture times this
    averages `colour` (sRGB hex)."""
    return tuple(channel / BASE_MEAN for channel in hex_to_linear(colour))


# --- The farmhouse -------------------------------------------------------------------------------------
# (piece without SM_House_, x, y, z, yaw): Unreal axes (+X east, +Y south), centimetres from the
# house's centre at floor level. The door is in the east wall, the window in the south wall.
HOUSE_CENTRE_ON_SHEET_M = (-12.5, 4.0)      # on the level's coordinate sheet (X east, Y south)
HALF_CM = 500               # half the house's width
WALL_H_CM = 350

_A, _B, _ONE = "Wall_200A", "Wall_200B", "Wall_100"
_BAYS = (-400, -200, 0, 200, 400)

LAYOUT = (
    # East, south, west and north walls. 200A and 200B alternate, so no flake repeats side by side.
    [(piece, HALF_CM, y, 0, 0) for y, piece in ((350, _ONE), (200, _A), (0, "WallDoor"), (-200, _B), (-350, _ONE))]
    + [(piece, x, HALF_CM, 0, 90)
       for x, piece in ((-350, _ONE), (-200, _B), (0, "WallWindow"), (200, _A), (350, _ONE))]
    + [(piece, -HALF_CM, y, 0, 180) for y, piece in ((-300, _A), (-100, _B), (100, _A), (300, _B))]
    + [(piece, x, -HALF_CM, 0, -90) for x, piece in ((300, _B), (100, _A), (-100, _B), (-300, _A))]
    + [("Corner", HALF_CM, -HALF_CM, 0, 0), ("Corner", -HALF_CM, -HALF_CM, 0, -90),
       ("Corner", -HALF_CM, HALF_CM, 0, 180), ("Corner", HALF_CM, HALF_CM, 0, 90)]
    + [("Floor_200", x, y, 0, 0) for x in _BAYS for y in _BAYS]
    + [("Gable", HALF_CM, 0, WALL_H_CM, 0), ("Gable", -HALF_CM, 0, WALL_H_CM, 180)]
    # The two roof slopes, each with one patched piece. They are turned 180 degrees from each other, so seen from
    # outside x 200 on the south is matched by x -200 on the north and mirrored by x 200. The north's patch is at neither.
    + [("Roof_200B" if x == 200 else "Roof_200A", x, HALF_CM, WALL_H_CM, 90) for x in _BAYS]
    + [("Roof_200B" if x == 400 else "Roof_200A", x, -HALF_CM, WALL_H_CM, -90) for x in _BAYS]
    + [("RoofEnd_Left", -HALF_CM, HALF_CM, WALL_H_CM, 90), ("RoofEnd_Right", HALF_CM, HALF_CM, WALL_H_CM, 90),
       ("RoofEnd_Left", HALF_CM, -HALF_CM, WALL_H_CM, -90), ("RoofEnd_Right", -HALF_CM, -HALF_CM, WALL_H_CM, -90)]
)
