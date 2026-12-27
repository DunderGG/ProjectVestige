# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Builds the farmhouse's modular building kit, a pre-war prefab panel house, one mesh and one FBX per
piece: Art/Export/SM_House_<Piece>.fbx.

Run (from the project folder; Blender 5.0 is tested):
    blender --background --python-exit-code 1 --python Art/Blender/make_house_kit.py
The options of the other asset scripts (--check-only, --export-dir, --preview-dir, --save-blend; see
Docs/Setup.md, section 11) work for every piece. Two more write nothing into the repository:
    --assemble          put the pieces together as the house and check the joints (house_kit_assembly.py)
    --render-dir DIR    also render the assembled house and a sheet of the pieces into DIR

The pieces (every size that joins is a multiple of 50 cm; front +X is outside; pivot in brackets):
    Wall_200A, Wall_200B, Wall_100   panels [bottom, middle of the width, on the outer face, x = 0]
    WallDoor, WallWindow             2 m panels with the 1.5 x 2.2 m doorway, the 1.2 x 1.2 m window
    Corner                           two 1 m legs [the outside corner]; the legs run along -X and, in
                                     Blender, -Y: the north-east corner in Unreal at yaw 0
    Floor_200                        2 x 2 m slab, 2 cm high [bottom centre]
    Gable                            the triangle over a 10 m wall [bottom centre on the outer face]
    Roof_200A, Roof_200B             one whole slope, 2 m along the ridge [on the eave wall's outer face
                                     at the wall top; +X runs down the slope]
    RoofEnd_Left, RoofEnd_Right      the 0.5 m gable overhang with its bargeboard [the gable wall's and
                                     the eave wall's outer planes, at the wall top]; left and right as
                                     seen in Unreal from outside the eave, facing the house

Joints: each panel end carries half a cover batten, so two pieces meet in the middle of a whole one.
The clapboards' laps are at the same heights in every piece. Nothing reaches past a piece's grid width.

Surfaces: five CC0 texture sets (Art/Export/House/, made by prepare_house_textures.py), each times a
tint (the siding's set has two, paint and bare wood, picked by its ARM blue). The slots, their sets
and tints and the farmhouse's layout are in house_kit_plan.py. The FBX
materials are flat stand-ins that carry only the slot names. Every piece has one UV map at real-world
scale, one tile 0 to 1:
    siding   u along the wall, a lap on every board seam (v); trim and shutters use the same set as
             painted boards: u along the grain, v inside one or two boards that have no butt joint
    roof     u across the waves, crests under the modelled ones; v up the slope
    planks   (timber) v along the grain, u inside one plank of the photo
The roof sheets' top faces have the roof plane's normal: the geometry only draws the waves' outline, the
normal map shades them. So the import must keep the FBX's normals and compute tangents (MikkTSpace).
"""

import math
import os
import sys
from dataclasses import dataclass

import bpy  # noqa: F401 - first: as a Python module, Blender offers bmesh only after bpy
import bmesh
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from house_kit_plan import (BOARDS_PER_TILE, HALF_CM, ROOF_TILE_M, SIDING_TILE_M, SURFACES,  # noqa: E402
                            WALL_H_CM)
from vestige_art import geometry as geo  # noqa: E402
from vestige_art import materials  # noqa: E402
from vestige_art.run import run  # noqa: E402

# --- From the textures (Art/Export/House/, made by prepare_house_textures.py) ---------------------------
WAVES_PER_TILE = 16         # corrugations across one roof tile: 12.5 cm; whole waves per 2 m, so pieces tile
CREST_U = 0.0104            # where the first crest lies in the normal map (then every 1/16)
PLANK_HALF = 0.1            # m; how far from its middle a part may reach inside one plank of about 22 cm
WIDE = 0.4                  # m; a face wider than this shows whole planks or boards
TWO_BOARDS = 0.2            # m; a painted part wider than this shows two boards, else one
BOARD_FACE = (0.14, 0.94)   # the part of a board's pitch clear of its seams, from its lower edge
REPEAT_SLIDE = 0.77         # m; along the wall, for each tile height a board is up: the tile is 2.1 m, the
                            # wall higher, and the same flakes must not stand over each other
CAP_REACH = 0.4             # of a wave's pitch: the ridge cap takes only this strip, around a crest

SIDING, TRIM, SHUTTER, ROOF, RUST, INSIDE, FLOOR, TIMBER = (
    "MI_House_" + name for name in ("Siding", "Trim", "Shutter", "Roof", "RoofRust", "Inside", "Floor", "Timber"))

# --- The house (metres) --------------------------------------------------------------------------------
BOARD_PITCH = SIDING_TILE_M / BOARDS_PER_TILE
WALL_H, WALL_T = WALL_H_CM / 100, 0.25
CORE_FRONT = -0.022         # the structural wall's face; the clapboards stand on it, out to x = 0
BOARD_TOP_X = -0.016        # a board's upper edge; its lower edge is at x = 0, over the board below
BATTEN_HALF, BATTEN_X = 0.05, 0.03
INNER_BATTEN_HALF, INNER_X = 0.04, -WALL_T - 0.012
PLINTH_H, PLINTH_X = 0.25, 0.035
SKIRT_H, SKIRT_X = 0.15, -WALL_T - 0.015
CHAMFER = 0.012
BOARD_END = 0.02            # boards stop this far short of a joint, under the batten
BUTT_GAP = 0.002            # plinth and skirting stop this short of a piece's end: a butt joint
FLOOR_T = 0.02

DOOR_W, DOOR_H = 1.5, 2.2
WINDOW_W, WINDOW_SILL, WINDOW_H = 1.2, 1.0, 1.2

SPAN = HALF_CM / 50         # the width of the gable wall
PITCH = 0.5                 # rise per metre: 1 in 2
ROOF_INSET = WALL_T         # the roof's underside meets the eave wall's top at its inner edge
EAVE_OUT, GABLE_OUT = 0.5, 0.5
BARGE_X = EAVE_OUT + 0.012    # the bargeboard ends just past the sheets, so their ends never flicker
ROOF_PIECE_W = 2.0
DECK_T = 0.15               # vertical thickness of the board deck
RAFTER_D, RAFTER_W = 0.11, 0.08
SHEET_LOW, SHEET_UP = 0.16, 0.175     # the trough heights of the lower and upper sheet over the underside
WAVE_H = 0.045
SHEET_SEAM = (2.25, 2.4)    # the upper sheet laps the lower one between these distances up from the pivot
CAP_TOP, BARGE_TOP, BARGE_BOTTOM = 0.28, 0.235, -0.12
ROOF_COLLISION_TOP = 0.22
GABLE_COVER = 0.08          # how far the gable reaches up into the roof deck
GABLE_HALF = SPAN / 2 - ROOF_INSET + GABLE_COVER / PITCH
GABLE_APEX = GABLE_HALF * PITCH
FRIEZE_H = 0.07

X_AXIS, Y_AXIS, Z_AXIS = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))
UP_SLOPE = Vector((-1.0, 0.0, PITCH)).normalized()      # on a roof piece, from the eave to the ridge
ROOF_NORMAL = Vector((PITCH, 0.0, 1.0)).normalized()


def roof_under(x):
    """The height of the roof's underside above the wall top, x metres out from the eave wall's face."""
    return PITCH * (-x - ROOF_INSET)


# --- Building one mesh ---------------------------------------------------------------------------------

class Builder:
    """A bmesh with its UV map and material slots. Parts are made in a local frame and turned by
    `turn` (the corner's second leg is a wall turned a quarter); the UVs come from the local frame."""

    def __init__(self):
        self.bm = bmesh.new()
        self.uv = self.bm.loops.layers.uv.new("UVMap")
        self.keys = []
        self.turn = Matrix.Identity(3)
        # Slide the texture along and across, so the pieces differ. Planks and trim ignore them.
        self.u_shift = 0.0
        self.v_shift = 0.0
        self.base = 0.0     # m; the piece's height over the floor, for a surface with a fixed v offset

    def slot(self, key):
        if key not in self.keys:
            self.keys.append(key)
        return self.keys.index(key)

    def map_faces(self, faces, grain=Y_AXIS, origin=(0.0, 0.0, 0.0), anchor=None):
        """Real-world UVs, then turns the faces' vertices into place. grain is the way the boards run.
        On planks and painted boards a face stays inside its board, around its own middle or around `anchor`
        (so the two halves of a batten read as one board)."""
        origin = Vector(origin)
        for face in faces:
            face.normal_update()
            normal = face.normal
            along = grain - normal * grain.dot(normal)
            if along.length < 0.3:      # an end grain face: level on a wall, any way on a level face
                along = Z_AXIS.cross(normal) if abs(normal.z) < 0.7 else X_AXIS - normal * normal.x
            along.normalize()
            across = normal.cross(along)
            if max(across, key=abs) < 0:
                across.negate()
            places = [loop.vert.co - origin for loop in face.loops]
            uvs = self.uvs(SURFACES[self.keys[face.material_index]],
                           [(p.dot(along), p.dot(across)) for p in places],
                           None if anchor is None else Vector(anchor).dot(across))
            for loop, uv in zip(face.loops, uvs):
                loop[self.uv].uv = uv
        for vert in {v for face in faces for v in face.verts}:
            vert.co = self.turn @ vert.co

    def uvs(self, surface, points, anchor=None):
        """The UVs of one face's points, given as (along the grain, across it) in metres."""
        tile = surface.tile
        if surface.plank is None and surface.boards is None:
            v_shift = self.v_shift if surface.v_offset is None else self.base + surface.v_offset
            return [((a + self.u_shift) / tile, (c + v_shift) / tile) for a, c in points]
        lo, hi = min(c for _, c in points), max(c for _, c in points)
        whole = anchor is None and hi - lo > WIDE
        middle = (lo + hi) / 2 if anchor is None else anchor
        reach = max(hi - middle, middle - lo)
        if surface.plank is not None:
            if whole:
                return [(c / tile, a / tile) for a, c in points]
            squeeze = min(1.0, PLANK_HALF / reach) if reach > 0 else 1.0
            return [(surface.plank + (c - middle) * squeeze / tile, a / tile) for a, c in points]
        if whole:
            return [(a / tile, c / tile) for a, c in points]
        one, two = surface.boards
        first, last = (two, two + 1) if anchor is None and hi - lo > TWO_BOARDS else (one, one)
        band_lo, band_hi = (first + BOARD_FACE[0]) * BOARD_PITCH, (last + BOARD_FACE[1]) * BOARD_PITCH
        squeeze = min(1.0, (band_hi - band_lo) / 2 / reach) if reach > 0 else 1.0
        centre = (band_lo + band_hi) / 2
        return [(a / tile, (centre + (c - middle) * squeeze) / tile) for a, c in points]

    def box(self, lo, hi, key, grain=Y_AXIS, bevel=0.0):
        faces = geo.add_box(self.bm, lo, hi, self.slot(key), bevel=bevel)
        self.map_faces(faces, grain)

    def prism(self, outline, axis, lo, hi, key, grain=Y_AXIS, anchor=None, faces_by_normal=()):
        """geo.add_prism; faces_by_normal gives faces pointing a way another material: ((direction, key), ...)."""
        faces = geo.add_prism(self.bm, outline, axis, lo, hi, self.slot(key))
        self._repaint(faces, faces_by_normal)
        self.map_faces(faces, grain, anchor=anchor)
        return faces

    def _repaint(self, faces, faces_by_normal):
        for face in faces:
            face.normal_update()
            for direction, key in faces_by_normal:
                if face.normal.dot(direction) > 0.99:
                    face.material_index = self.slot(key)

    def sloped(self, section, x_lo, x_hi, key, grain=Y_AXIS):
        """A cross section (y, height over the roof's underside) run down the slope from x_lo to x_hi."""
        faces = geo.add_prism(self.bm, section, "X", x_lo, x_hi, self.slot(key))
        for vert in {v for face in faces for v in face.verts}:
            vert.co.z += roof_under(vert.co.x)
        if SURFACES[key].textures == "Roof":
            self.map_sheet(faces)
        else:
            self.map_faces(faces, grain)

    def map_sheet(self, faces):
        """u is exactly y, so the texture's waves stay on the modelled ones whatever a face's tilt."""
        for face in faces:
            face.normal_update()
            side = abs(face.normal.y) > 0.99
            for loop in face.loops:
                co = loop.vert.co
                across = co.dot(UP_SLOPE)      # distance up the slope
                u = co.z if side else co.y
                loop[self.uv].uv = ((u + self.u_shift) / ROOF_TILE_M, (across + self.v_shift) / ROOF_TILE_M)

    def quad(self, verts, key, uvs):
        """One face with given UVs; the vertices are already in place."""
        face = self.bm.faces.new(verts)
        face.material_index = self.slot(key)
        for loop, (u, v) in zip(face.loops, uvs):
            loop[self.uv].uv = (u, v)

    def finish(self, name):
        slots = materials.Slots([])
        slots.materials = [materials.make_material(key, SURFACES[key].colour, SURFACES[key].roughness)
                           for key in self.keys]
        asset = geo.finish_object(name, self.bm, slots, shade="angle", angle=40.0)
        smooth_sheets(asset.main.data, self.keys)
        return asset


def smooth_sheets(mesh, keys):
    """Gives the tops of the corrugated sheets the roof plane's normal (the other corners keep their own)."""
    sheets = {index for index, key in enumerate(keys) if SURFACES[key].textures == "Roof"}
    if not sheets:
        return
    normals = [(0.0, 0.0, 0.0)] * len(mesh.loops)      # zero: leave the normal as it is
    for polygon in mesh.polygons:
        if polygon.material_index in sheets and polygon.normal.dot(ROOF_NORMAL) > 0.5:
            for index in polygon.loop_indices:
                normals[index] = tuple(ROOF_NORMAL)
    mesh.normals_split_custom_set(normals)


# --- Clapboards ----------------------------------------------------------------------------------------

@dataclass
class Board:
    """One visible stretch of a clapboard on a wall's local frame: from y0 to y1, z0 to z1."""
    y0: float
    y1: float
    z0: float
    z1: float
    drop: tuple = (0.0, 0.0)    # how far each end has slipped down
    open_ends: tuple = (False, False)   # an end that shows, so it needs its face
    top_inset: tuple = (0.0, 0.0)       # how much shorter the upper edge is: a slanted break, or a gable
    key: str = SIDING
    proud: float = 0.0          # a patch nailed over the boards stands out further


def add_board(build, board, lap_z):
    """The front and the underside lip of a board: the rest is against the wall or under the next board.
    lap_z is where the whole board starts, so a board cut short keeps the lap's slope."""
    def x_at(z):
        return (z - lap_z) / BOARD_PITCH * BOARD_TOP_X + board.proud

    surface = SURFACES[board.key]
    ys = ((board.y0, board.y1), (board.y0 + board.top_inset[0], board.y1 - board.top_inset[1]))
    front, back = [], []
    for level, z in enumerate((board.z0, board.z1)):
        front.append([(x_at(z), ys[level][end], z - board.drop[end]) for end in (0, 1)])
        back.append([(CORE_FRONT - 0.002, ys[level][end], z - board.drop[end]) for end in (0, 1)])   # just inside it
    verts, unslipped = {}, {}
    for side in (front, back):
        for level, z in enumerate((board.z0, board.z1)):
            for point in side[level]:
                unslipped[point] = z    # a slipped board takes its own texture with it

    def vert(point):
        if point not in verts:
            verts[point] = build.bm.verts.new(build.turn @ Vector(point))
        return verts[point]

    def face(across, along, *points):
        build.quad([vert(p) for p in points], board.key,
                   build.uvs(surface, [(along(p), across(p)) for p in points]))

    def height(p):
        return unslipped[p]

    # The patch is one of the planks, which are picked by u: only the siding's own boards slide.
    slide = 0.0 if surface.plank is not None else (
        round((lap_z + build.v_shift) / BOARD_PITCH) // BOARDS_PER_TILE * REPEAT_SLIDE)

    def length(p):
        return p[1] + slide

    face(height, length, front[0][0], front[0][1], front[1][1], front[1][0])
    # The lip and the broken ends get their depth into the UVs, or their texture would have no area.
    face(lambda p: unslipped[p] + p[0], length, back[0][0], back[0][1], front[0][1], front[0][0])
    if board.open_ends[0]:
        face(height, lambda p: p[1] + p[0], back[0][0], front[0][0], front[1][0], back[1][0])
    if board.open_ends[1]:
        face(height, lambda p: p[1] - p[0], front[0][1], back[0][1], back[1][1], front[1][1])


def lap_heights(bottom, top):
    """(k, lap, lower edge, upper edge) of every board that shows between two heights."""
    k = max(1, math.floor(bottom / BOARD_PITCH))   # the board on the ground is all behind the plinth
    while k * BOARD_PITCH < top - 0.01:
        lap = k * BOARD_PITCH
        z0, z1 = max(lap, bottom), min(lap + BOARD_PITCH, top)
        if z1 - z0 > 0.01:
            yield k, lap, z0, z1
        k += 1


def board_runs(y0, y1, z0, z1, opening):
    """The stretches of one lap beside, under and over an opening (half width, bottom, top) or None."""
    if opening is None or z0 >= opening[2] or z1 <= opening[1]:
        return [Board(y0, y1, z0, z1)]
    half, bottom, top = opening
    runs = [Board(y0, -half, z0, z1), Board(half, y1, z0, z1)]
    if z0 < bottom - 0.01:
        runs.append(Board(-half, half, z0, bottom))
    if z1 > top + 0.01:
        runs.append(Board(-half, half, top, z1))
    return runs


def add_siding(build, y0, y1, opening=None, wear=None):
    """Clapboards over a wall face from y0 to y1, ending under the frame around the opening (half
    width, bottom, top). wear maps a board number to its damage."""
    wear = wear or {}
    for k, lap, z0, z1 in lap_heights(0.0, WALL_H):
        runs = board_runs(y0, y1, z0, z1, opening)
        damage = wear.get(k, {})
        for board in runs:
            if "slip" in damage:
                board.drop = damage["slip"]
            if "short" in damage:       # the right end has broken off, leaving a gap to the joint
                board.y1 -= damage["short"]
                board.open_ends = (False, True)
                board.top_inset = (0.0, damage.get("slant", 0.0))
            add_board(build, board, lap)
        if "patch" in damage:           # a newer, bare board nailed over two laps
            lo, hi = damage["patch"]
            add_board(build, Board(lo, hi, z0 + 0.02, z1 + 0.02, open_ends=(True, True), key=TIMBER,
                                   proud=0.022, drop=(0.0, 0.015)), lap)


# Damage per board, counted from the ground: deliberately few, so the panels stay calm.
WEAR = {
    # A is the common panel, so it only sags a little: a gap repeated on every one of them shows as a pattern.
    "Wall_200A": {4: {"slip": (0.0, 0.03)}},
    "Wall_200B": {3: {"patch": (-0.62, 0.08)}, 11: {"short": 0.3, "slant": 0.1}, 14: {"slip": (0.03, 0.0)}},
    "Wall_100": {6: {"slip": (0.025, 0.0)}},
    "WallDoor": {14: {"slip": (0.0, 0.03)}},
    "WallWindow": {3: {"patch": (-0.45, 0.2)}},
}


# --- Trim on a wall face -------------------------------------------------------------------------------

def add_half_batten(build, joint_y, side, half, x_back, x_front, z0, z1):
    """Half a cover batten from the joint toward the panel's middle (side +1 or -1), its free edge
    chamfered. The UVs start at the joint, so the two halves of one batten read as one board."""
    edge = joint_y + side * half
    facing = 1.0 if x_front > x_back else -1.0
    outline = [(x_back, joint_y), (x_front, joint_y), (x_front, edge - side * CHAMFER),
               (x_front - facing * CHAMFER, edge), (x_back, edge)]
    if facing * side < 0:
        outline.reverse()
    build.prism(outline, "Z", z0, z1, TRIM, grain=Z_AXIS, anchor=(0.0, joint_y, 0.0))


def add_joint_trim(build, joint_y, side):
    """The half battens at one end of a panel, outside and inside."""
    add_half_batten(build, joint_y, side, BATTEN_HALF, CORE_FRONT - 0.004, BATTEN_X, 0.2, WALL_H - 0.002)
    add_half_batten(build, joint_y, side, INNER_BATTEN_HALF, -WALL_T + 0.004, INNER_X, SKIRT_H - 0.01,
                    WALL_H - 0.002)


def add_base_boards(build, y0, y1):
    """The plinth outside and the skirting inside, over one stretch of a panel. They end in a narrow
    gap, so the grain's jump between two pieces reads as two boards butted."""
    y0, y1 = y0 + BUTT_GAP, y1 - BUTT_GAP
    build.box((CORE_FRONT - 0.004, y0, 0.0), (PLINTH_X, y1, PLINTH_H), TRIM)
    build.box((SKIRT_X, y0, 0.0), (-WALL_T + 0.004, y1, SKIRT_H), TRIM)


CORE_FACES = ((X_AXIS, TIMBER), (-X_AXIS, INSIDE))     # bare wood shows where a board is missing


def add_wall_collision(asset, y0, y1, z0=0.0, z1=WALL_H):
    geo.add_collision_box(asset, (-WALL_T, y0, z0), (0.0, y1, z1))


# --- The pieces ----------------------------------------------------------------------------------------

def piece_builder(name, along=0.0, boards=0):
    """A builder whose textures are slid by `along` metres and `boards` whole clapboards."""
    build = Builder()
    build.u_shift = along
    build.v_shift = boards * BOARD_PITCH
    return build


# Texture offsets per piece (metres along the wall, whole boards up), so no two show the same knots and flakes.
OFFSETS = {"Wall_200A": (0.0, 0), "Wall_200B": (0.63, 5), "Wall_100": (1.3, 9), "WallDoor": (0.35, 3),
           "WallWindow": (1.62, 11), "Corner": (0.9, 7), "Gable": (0.2, 2)}
CORNER_SECOND_LEG = 0.45    # more metres along, for the corner's other leg


def wall_panel(name, width):
    half = width / 2
    build = piece_builder(name, *OFFSETS[name])
    build.prism([(-half, 0.0), (half, 0.0), (half, WALL_H), (-half, WALL_H)], "X", -WALL_T, CORE_FRONT,
                SIDING, faces_by_normal=CORE_FACES)
    add_siding(build, -half + BOARD_END, half - BOARD_END, wear=WEAR[name])
    add_base_boards(build, -half, half)
    add_joint_trim(build, -half, 1)
    add_joint_trim(build, half, -1)
    asset = build.finish("SM_House_" + name)
    add_wall_collision(asset, -half, half)
    return asset


def door_panel(width=2.0):
    half, clear = width / 2, DOOR_W / 2
    gap = clear + 0.02      # the core's hole is wider than the doorway; the frame lines it
    build = piece_builder("WallDoor", *OFFSETS["WallDoor"])
    build.prism([(-half, 0.0), (-gap, 0.0), (-gap, DOOR_H + 0.02), (gap, DOOR_H + 0.02), (gap, 0.0), (half, 0.0),
                 (half, WALL_H), (-half, WALL_H)], "X", -WALL_T, CORE_FRONT, SIDING, faces_by_normal=CORE_FACES)
    add_siding(build, -half + BOARD_END, half - BOARD_END, opening=(clear + 0.08, 0.0, DOOR_H + 0.1),
               wear=WEAR["WallDoor"])
    for side in (-1, 1):
        add_base_boards(build, *sorted((side * (clear + 0.05), side * half)))
        add_joint_trim(build, side * half, -side)
        lo, hi = sorted((side * clear, side * (clear + 0.11)))
        build.box((-WALL_T - 0.022, lo, 0.0), (0.045, hi, DOOR_H + 0.01), TRIM, grain=Z_AXIS, bevel=CHAMFER)
    build.box((-WALL_T - 0.026, -clear - 0.17, DOOR_H), (0.055, clear + 0.17, DOOR_H + 0.18), TRIM, bevel=CHAMFER)
    # The threshold ends just above the floor slabs, so the two never flicker.
    build.box((-WALL_T - 0.02, -clear - 0.01, 0.0), (0.05, clear + 0.01, FLOOR_T + 0.004), TIMBER)
    asset = build.finish("SM_House_WallDoor")
    add_wall_collision(asset, -half, -clear)
    add_wall_collision(asset, clear, half)
    add_wall_collision(asset, -clear, clear, DOOR_H)
    return asset


def add_holed_wall(build, half, hole_half, hole_lo, hole_hi):
    """The window panel's core: one closed solid with a rectangular hole."""
    outer = [(-half, 0.0), (half, 0.0), (half, WALL_H), (-half, WALL_H)]
    inner = [(-hole_half, hole_lo), (hole_half, hole_lo), (hole_half, hole_hi), (-hole_half, hole_hi)]
    loops = [[build.bm.verts.new((x, y, z)) for y, z in ring] for x, ring in
             ((CORE_FRONT, outer), (CORE_FRONT, inner), (-WALL_T, outer), (-WALL_T, inner))]
    front, front_hole, back, back_hole = loops
    faces = []
    for k in range(4):
        k2 = (k + 1) % 4
        faces += [build.bm.faces.new(corners) for corners in (
            (front[k], front[k2], front_hole[k2], front_hole[k]), (back[k2], back[k], back_hole[k], back_hole[k2]),
            (back[k], back[k2], front[k2], front[k]), (front_hole[k], front_hole[k2], back_hole[k2], back_hole[k]))]
    for face in faces:
        face.material_index = build.slot(SIDING)
    build._repaint(faces, CORE_FACES)
    build.map_faces(faces)


def add_shutter(build, side):
    """A folding shutter, open flat against the wall beside the window: two leaves folded on each
    other, which is what fits between the frame and the panel's end."""
    def span(a, b):
        return sorted((side * a, side * b))

    lo, hi = span(0.715, 0.985)
    build.box((-0.006, lo, WINDOW_SILL), (0.035, hi, WINDOW_SILL + WINDOW_H), SHUTTER, grain=Z_AXIS, bevel=CHAMFER)
    for z in (WINDOW_SILL + 0.1, WINDOW_SILL + WINDOW_H - 0.19):
        lo, hi = span(0.73, 0.97)
        build.box((0.03, lo, z), (0.055, hi, z + 0.09), SHUTTER)
    lo, hi = span(0.846, 0.854)
    build.box((0.03, lo, WINDOW_SILL + 0.22), (0.039, hi, WINDOW_SILL + WINDOW_H - 0.22), TIMBER, grain=Z_AXIS)


def window_panel(width=2.0):
    half, clear, top = width / 2, WINDOW_W / 2, WINDOW_SILL + WINDOW_H
    build = piece_builder("WallWindow", *OFFSETS["WallWindow"])
    add_holed_wall(build, half, clear + 0.02, WINDOW_SILL - 0.02, top + 0.02)
    add_siding(build, -half + BOARD_END, half - BOARD_END, opening=(clear + 0.06, WINDOW_SILL - 0.05, top + 0.05),
               wear=WEAR["WallWindow"])
    add_base_boards(build, -half, half)
    for side in (-1, 1):
        add_joint_trim(build, side * half, -side)
        lo, hi = sorted((side * clear, side * (clear + 0.1)))
        build.box((-WALL_T - 0.022, lo, WINDOW_SILL - 0.07), (0.045, hi, top + 0.01), TRIM, grain=Z_AXIS,
                  bevel=CHAMFER)
        add_shutter(build, side)
    build.box((-WALL_T - 0.026, -clear - 0.12, top), (0.055, clear + 0.12, top + 0.11), TRIM, bevel=CHAMFER)
    build.box((-WALL_T - 0.026, -clear - 0.14, WINDOW_SILL - 0.11), (0.1, clear + 0.14, WINDOW_SILL), TRIM,
              bevel=CHAMFER)
    build.box((-0.15, -0.025, WINDOW_SILL - 0.01), (-0.11, 0.025, top + 0.01), TRIM, grain=Z_AXIS)
    middle = WINDOW_SILL + WINDOW_H / 2
    build.box((-0.145, -clear - 0.01, middle - 0.025), (-0.115, clear + 0.01, middle + 0.025), TRIM)
    asset = build.finish("SM_House_WallWindow")
    add_wall_collision(asset, -half, half)     # closed to the farmer and the camera; light still passes
    return asset


def corner_outline(near, far, leg=1.0):
    """The plan of an L along the corner's two legs, between the wall offsets `near` (inward) and `far`."""
    return [(-leg, near), (near, near), (near, -leg), (far, -leg), (far, far), (-leg, far)]


def corner_piece(leg=1.0):
    build = piece_builder("Corner", *OFFSETS["Corner"])
    build.prism(corner_outline(-WALL_T, CORE_FRONT, leg), "Z", 0.0, WALL_H, SIDING, grain=X_AXIS,
                faces_by_normal=((X_AXIS, TIMBER), (Y_AXIS, TIMBER), (-X_AXIS, INSIDE), (-Y_AXIS, INSIDE)))
    build.prism(corner_outline(CORE_FRONT - 0.004, PLINTH_X, leg - BUTT_GAP), "Z", 0.0, PLINTH_H, TRIM, grain=X_AXIS)
    build.prism(corner_outline(SKIRT_X, -WALL_T + 0.004, leg - BUTT_GAP), "Z", 0.0, SKIRT_H, TRIM, grain=X_AXIS)
    # The corner boards, one L round the outside corner.
    faces = build.prism([(-0.14, -0.03), (-0.03, -0.03), (-0.03, -0.14), (BATTEN_X, -0.14), (BATTEN_X, BATTEN_X),
                         (-0.14, BATTEN_X)], "Z", 0.2, WALL_H - 0.002, TRIM, grain=Z_AXIS)
    for face in faces:      # the two sides show different stretches of the board, not a mirror image
        if face.normal.y > 0.7:
            for loop in face.loops:
                loop[build.uv].uv.x += CORNER_SECOND_LEG
    # The leg along -Y is a wall facing +X; the leg along -X is the same, turned a quarter.
    add_siding(build, -leg + BOARD_END, -0.08, wear={9: {"slip": (0.02, 0.0)}})
    add_joint_trim(build, -leg, 1)
    build.turn = Matrix.Rotation(math.radians(90), 3, "Z")
    build.u_shift += CORNER_SECOND_LEG
    add_siding(build, 0.08, leg - BOARD_END)
    add_joint_trim(build, leg, -1)
    asset = build.finish("SM_House_Corner")
    geo.add_collision_box(asset, (-leg, -WALL_T, 0.0), (0.0, 0.0, WALL_H))
    geo.add_collision_box(asset, (-WALL_T, -leg, 0.0), (0.0, -WALL_T, WALL_H))
    return asset


def floor_piece(size=2.0):
    half = size / 2
    build = Builder()
    build.box((-half, -half, 0.0), (half, half, FLOOR_T), FLOOR, grain=X_AXIS)
    asset = build.finish("SM_House_Floor_200")
    geo.add_collision_box(asset, (-half, -half, 0.0), (half, half, FLOOR_T))
    return asset


def gable_piece():
    build = piece_builder("Gable", *OFFSETS["Gable"])
    build.v_shift += WALL_H     # the piece starts at the wall top, and the laps are counted from the ground
    build.base = WALL_H
    triangle = [(-GABLE_HALF, 0.0), (GABLE_HALF, 0.0), (0.0, GABLE_APEX)]
    build.prism(triangle, "X", -WALL_T, CORE_FRONT, SIDING, faces_by_normal=CORE_FACES)
    # The clapboards carry on from the wall below, so the laps are counted from the ground.
    for _, lap, z0, z1 in lap_heights(WALL_H, WALL_H + GABLE_APEX - 0.02):
        bottom, top = z0 - WALL_H, z1 - WALL_H
        half = GABLE_HALF - bottom / PITCH
        inset = min((top - bottom) / PITCH, half - 0.005)
        top = bottom + inset * PITCH
        board = Board(-half, half, bottom, top, top_inset=(inset, inset))
        add_board(build, board, lap - WALL_H)
    end = SPAN / 2 - 0.1      # the frieze and the rail end inside the roof deck
    build.box((CORE_FRONT - 0.004, -end, -FRIEZE_H), (0.05, end, FRIEZE_H), TRIM, bevel=CHAMFER)
    build.box((-WALL_T - 0.018, -end, -0.06), (-WALL_T + 0.004, end, 0.06), TIMBER)
    # A louvred vent under the ridge.
    for side in (-1, 1):
        lo, hi = sorted((side * 0.3, side * 0.39))
        build.box((CORE_FRONT - 0.004, lo, 0.82), (0.036, hi, 1.48), TRIM, grain=Z_AXIS, bevel=CHAMFER)
        z = 1.12 + side * 0.33
        build.box((CORE_FRONT - 0.006, -0.42, z - 0.045), (0.044, 0.42, z + 0.045), TRIM, bevel=CHAMFER)
    build.box((CORE_FRONT - 0.002, -0.32, 0.84), (0.002, 0.32, 1.46), TIMBER)
    for k in range(4):
        z = 0.89 + 0.14 * k
        build.box((0.0, -0.31, z), (0.026, 0.31, z + 0.08), SHUTTER)
    asset = build.finish("SM_House_Gable")
    geo.add_collision_hull(asset, [(x, y, z) for x in (-WALL_T, 0.0) for y, z in triangle])
    return asset


def sheet_section(y0, y1, trough):
    """A corrugated sheet's cross section from y0 to y1: a zigzag top on a flat underside hidden in the
    deck. Two segments a wave, the crests where the normal map has them."""
    pitch = ROOF_TILE_M / WAVES_PER_TILE
    crest = CREST_U * ROOF_TILE_M
    half = pitch / 2
    inner = [crest + half * k for k in range(math.ceil((y0 - crest) / half + 1e-6),
                                             math.floor((y1 - crest) / half - 1e-6) + 1)]

    def height(y):
        from_crest = abs((y - crest + half) % pitch - half)
        return trough + WAVE_H * (1 - from_crest / half)

    under = DECK_T - 0.01
    return [(y0, under), (y1, under), *((y, height(y)) for y in reversed((y0, *inner, y1)))]


def rectangle(y0, y1, z0, z1):
    return [(y0, z0), (y1, z0), (y1, z1), (y0, z1)]


def add_roof_sheets(build, y0, y1):
    """The two sheets of a slope, the upper lapping the lower."""
    build.sloped(sheet_section(y0, y1, SHEET_LOW), -SHEET_SEAM[1], EAVE_OUT, ROOF)
    build.sloped(sheet_section(y0, y1, SHEET_UP), -SPAN / 2, -SHEET_SEAM[0], ROOF)


def add_ridge_cap(build, y0, y1):
    """A flat cap over the ridge. Its UVs are squeezed into the strip around one crest, where the normal
    map is nearly flat, so it reads as one plain sheet running along the ridge."""
    ridge = -SPAN / 2
    faces = geo.add_prism(build.bm, rectangle(y0, y1, DECK_T + 0.005, CAP_TOP), "X", ridge, ridge + 0.22,
                          build.slot(ROOF))
    for vert in {v for face in faces for v in face.verts}:
        vert.co.z += roof_under(vert.co.x)
    pitch = ROOF_TILE_M / WAVES_PER_TILE
    crest = CREST_U * ROOF_TILE_M
    middle = Vector((ridge + 0.11, 0.0, roof_under(ridge + 0.11) + CAP_TOP)).dot(UP_SLOPE)
    half_width = 0.15       # m; the cap with its edges, from its middle
    for face in faces:
        face.normal_update()
        along = 2 if abs(face.normal.y) > 0.99 else 1   # the end faces stand across the ridge: height, not y
        for loop in face.loops:
            co = loop.vert.co
            across = (co.dot(UP_SLOPE) - middle) / half_width * CAP_REACH * pitch
            loop[build.uv].uv = ((crest + across) / ROOF_TILE_M, (co[along] + build.v_shift) / ROOF_TILE_M)


def add_roof_collision(asset, y0, y1):
    points = [(x, y, roof_under(x) + height) for x in (-SPAN / 2, EAVE_OUT) for y in (y0, y1)
              for height in (-RAFTER_D, ROOF_COLLISION_TOP)]
    geo.add_collision_hull(asset, points)


def roof_piece(name, patched):
    half = ROOF_PIECE_W / 2
    ridge = -SPAN / 2
    build = Builder()
    if patched:     # whole waves, so the crests stay on the modelled ones
        build.u_shift = 7 * ROOF_TILE_M / WAVES_PER_TILE
        build.v_shift = 0.7
    build.sloped(rectangle(-half, half, 0.0, DECK_T), ridge, EAVE_OUT - 0.06, TIMBER)
    for y in (-half / 2, half / 2):     # a rafter every metre, across the pieces too
        build.sloped(rectangle(y - RAFTER_W / 2, y + RAFTER_W / 2, -RAFTER_D, 0.02), ridge, EAVE_OUT - 0.03, TIMBER,
                     grain=UP_SLOPE)
    add_roof_sheets(build, -half, half)
    if patched:     # a replaced sheet, a little crooked at the eave, tucked under the upper one
        build.sloped(sheet_section(-0.4, 0.6, SHEET_LOW + 0.008), -2.35, EAVE_OUT - 0.004, RUST)
    add_ridge_cap(build, -half, half)
    asset = build.finish("SM_House_" + name)
    add_roof_collision(asset, -half, half)
    return asset


def roof_end(name, side):
    """side is the Blender Y direction of the overhang; Left is -1. Seen from outside the eave, facing
    the house, -Y is on the left in Blender and in Unreal alike: the importer changes the sign of Y, not
    the picture. So don't swap the two."""
    def span(a, b):
        return sorted((side * a, side * b))

    ridge = -SPAN / 2
    build = Builder()
    build.sloped(rectangle(*span(0.0, GABLE_OUT - 0.04), 0.0, DECK_T), ridge, EAVE_OUT - 0.06, TIMBER)
    add_roof_sheets(build, *span(0.0, GABLE_OUT - 0.03))
    build.sloped(rectangle(*span(GABLE_OUT - 0.06, GABLE_OUT), BARGE_BOTTOM, BARGE_TOP), ridge, BARGE_X, TRIM,
                 grain=UP_SLOPE)
    add_ridge_cap(build, *span(0.0, GABLE_OUT - 0.01))
    asset = build.finish("SM_House_" + name)
    add_roof_collision(asset, *span(0.0, GABLE_OUT))
    return asset


# --- What each piece must measure ----------------------------------------------------------------------

def wall_bounds(width, x_lo=SKIRT_X, x_hi=PLINTH_X):
    return (x_lo, -width / 2, 0.0), (x_hi, width / 2, WALL_H)


def roof_bounds(y0, y1, low, x_hi=EAVE_OUT):
    return (-SPAN / 2, y0, low), (x_hi, y1, roof_under(-SPAN / 2) + CAP_TOP)


def pieces():
    """{name without SM_House_: (build function, expected bounds)}."""
    framed_x = -WALL_T - 0.026
    rafter_low = roof_under(EAVE_OUT - 0.03) - RAFTER_D
    barge_low = roof_under(BARGE_X) + BARGE_BOTTOM
    end = SPAN / 2 - 0.1
    return {
        "Wall_200A": (lambda: wall_panel("Wall_200A", 2.0), wall_bounds(2.0)),
        "Wall_200B": (lambda: wall_panel("Wall_200B", 2.0), wall_bounds(2.0)),
        "Wall_100": (lambda: wall_panel("Wall_100", 1.0), wall_bounds(1.0)),
        "WallDoor": (door_panel, wall_bounds(2.0, framed_x, 0.055)),
        "WallWindow": (window_panel, wall_bounds(2.0, framed_x, 0.1)),
        "Corner": (corner_piece, ((-1.0, -1.0, 0.0), (PLINTH_X, PLINTH_X, WALL_H))),
        "Floor_200": (floor_piece, ((-1.0, -1.0, 0.0), (1.0, 1.0, FLOOR_T))),
        "Gable": (gable_piece, ((-WALL_T - 0.018, -GABLE_HALF, -FRIEZE_H), (0.05, GABLE_HALF, GABLE_APEX))),
        "Roof_200A": (lambda: roof_piece("Roof_200A", False), roof_bounds(-1.0, 1.0, rafter_low)),
        "Roof_200B": (lambda: roof_piece("Roof_200B", True), roof_bounds(-1.0, 1.0, rafter_low)),
        "RoofEnd_Left": (lambda: roof_end("RoofEnd_Left", -1), roof_bounds(-GABLE_OUT, 0.0, barge_low, BARGE_X)),
        "RoofEnd_Right": (lambda: roof_end("RoofEnd_Right", 1), roof_bounds(0.0, GABLE_OUT, barge_low, BARGE_X)),
    }


def take_own_options():
    """Removes --assemble and --render-dir DIR from the command line; the shared parser knows neither."""
    assemble, render_dir = False, None
    if "--assemble" in sys.argv:
        sys.argv.remove("--assemble")
        assemble = True
    if "--render-dir" in sys.argv:
        index = sys.argv.index("--render-dir")
        render_dir = os.path.abspath(sys.argv[index + 1])
        del sys.argv[index:index + 2]
        assemble = True
    return assemble, render_dir


def main():
    assemble, render_dir = take_own_options()
    if assemble:
        import house_kit_assembly
        house_kit_assembly.run_assembly({name: build for name, (build, _) in pieces().items()}, render_dir)
        return
    for name, (build, bounds) in pieces().items():
        run("SM_House_" + name, build, "kit", bounds=bounds)


if __name__ == "__main__":
    main()
