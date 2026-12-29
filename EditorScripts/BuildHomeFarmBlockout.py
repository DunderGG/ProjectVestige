# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Validate the saved Home Farm against Layout.json without changing the map.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/BuildHomeFarmBlockout.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

The approved map owns its dressing and local edits. Never synchronize the whole map from
the cottage kit. Keep the historical command name so old invocations are safe.
"""

import json
import math
import os
import sys
from collections import Counter, namedtuple
from pathlib import Path

import unreal

sys.dont_write_bytecode = True  # Leave the project tree free of __pycache__.
sys.path.append(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Art", "Blender"))
from house_kit_plan import HALF_CM, LAYOUT  # noqa: E402

MAP_PATH = "/Game/Maps/L_Farm"
CUBE_PATH = "/Engine/BasicShapes/Cube"
KIT_MESH_PREFIX = "/Game/Vestige/Meshes/SM_House_"
LIST_ONLY_VARIABLE = "HOMEFARM_LIST_ONLY"

OWNER_TAG = "HomeFarm.Blockout"
LANDSCAPE_TAG = "HomeFarm.Landscape"  # The ground, made by BuildFarmLandscape.py; this script places no floor on it.
ID_PREFIX = "HomeFarm."
DOOR_TAG = "Vestige.Level.FarmhouseDoor"
BOUNDARY_PROFILE = "VestigeBoundary"  # Config/DefaultEngine.ini: blocks the pawn, ignores camera and visibility.
BLOCK_PROFILE = "BlockAll"
SHEET = json.loads((Path(__file__).resolve().parents[1] / "Docs/Levels/HomeFarm/Layout.json").read_text(encoding="utf-8-sig"))
STARTER_X, STARTER_Y, GRID_WIDTH, GRID_HEIGHT = SHEET["fields"]["starter"]
FULL_FARM_X = (0, SHEET["width"])
FULL_FARM_Y = (0, SHEET["depth"])
COTTAGE = SHEET["buildings"]["cottage"]
POSITION_TOLERANCE_CM = 0.15
YAW_TOLERANCE_DEGREES = 0.1

# Local kit coordinates, before the cottage is rotated into the property.
HOUSE_X_M, HOUSE_Y_M = 0, 0
FARMHOUSE_X = FARMHOUSE_Y = (-HALF_CM / 100, HALF_CM / 100)
DOOR_Y_CENTER_M = 0
FLOOR_TOP_CM = 2.0  # The kit's floor slabs lie on the ground and are 2 cm thick.
# The side a wall, a gable or a roof slope faces, by its yaw in LAYOUT, and the corner a corner piece makes.
SIDE_OF_YAW = {0: "East", 90: "South", 180: "West", -90: "North"}
CORNER_OF_YAW = {0: "NorthEast", 90: "SouthEast", 180: "SouthWest", -90: "NorthWest"}

LIGHT_ID = "HomeFarm.Light.Farmhouse"
LIGHT_POSITION_M = (0, 0, 3)
DOOR_MARKER_ID = "HomeFarm.DoorMarker"
DOOR_MARKER_X_M = FARMHOUSE_X[1]  # The east wall's outer face, on the door's centre line.

BED_POSITION_M = (-3.5, -3.5)
HOB_Z_CM = 80
START_Z_CM = 100

# kind is "box" (the cube, scaled to size), "kit" (a farmhouse piece in its own size and materials), "light" or "target".
# mesh is an asset path and center is where the actor's origin goes, which for a kit piece is the mesh's pivot.
Piece = namedtuple("Piece", "id kind center size yaw material collision hidden_in_game cast_shadow mesh", defaults=(None,))
Facts = namedtuple("Facts", "origin tile_size width height yaw well")


class BuildError(RuntimeError):
    """The map or an asset isn't what the plan assumes; nothing was changed."""


def log(message):
    unreal.log("BuildHomeFarmBlockout: " + message)


def fail(message):
    unreal.log_error("BuildHomeFarmBlockout: " + message)
    raise BuildError(message)


def cm(metres):
    """Metres to centimetres, rounded to a hundredth of a centimetre so constants don't carry float noise."""
    return round(metres * 100.0, 2)


# ---- Planning: plain Python, no engine calls ----------------------------------------------------------------------


def check_facts(facts):
    if COTTAGE["size"] != [2 * HALF_CM / 100] * 2:
        fail("The cottage kit dimensions differ from Layout.json")
    if abs((facts.yaw + 180) % 360 - 180) > YAW_TOLERANCE_DEGREES:
        fail("The starter grid must be axis aligned")
    if (facts.width, facts.height) != (GRID_WIDTH, GRID_HEIGHT) or abs(facts.tile_size - SHEET["tileSizeCm"]) > 0.01:
        fail("The starter grid dimensions differ from Layout.json")
    if math.dist(facts.origin, SHEET["gridWorldCm"]) > POSITION_TOLERANCE_CM:
        fail("The grid moved relative to Layout.json")
    if math.dist(facts.well, plan_moves(facts.origin)["well"][0][:2]) > POSITION_TOLERANCE_CM:
        fail("The well moved relative to Layout.json")


def to_world(origin, x_m, y_m, z_cm=0.0):
    return (round(origin[0] + cm(x_m), 2), round(origin[1] + cm(y_m), 2), round(origin[2] + z_cm, 2))


def box(piece_id, low, high, material, collision=BLOCK_PROFILE, hidden_in_game=False, cast_shadow=True):
    """A piece from its low and high corners in metres relative to the grid (the z values are metres above its Z)."""
    center = tuple((a + b) / 2.0 for a, b in zip(low, high))
    size = tuple(b - a for a, b in zip(low, high))
    return Piece(piece_id, "box", center, size, 0.0, material, collision, hidden_in_game, cast_shadow, CUBE_PATH)


def house_group(name, yaw):
    """The part of the ID that says what a kit piece is. The level tests find the walls, gables included, and the roof by it.

    A corner has a name of its own ("Wall.SouthWest"), as it belongs to two sides."""
    if name.startswith("Floor"):
        return "Floor"
    if name.startswith("Roof"):
        return "Roof." + SIDE_OF_YAW[yaw]
    if name == "Corner":
        return "Wall." + CORNER_OF_YAW[yaw]
    return "Wall." + SIDE_OF_YAW[yaw]


def plan_house():
    """The farmhouse's kit pieces, in LAYOUT's order. LAYOUT is in centimetres from the house's centre at floor level."""
    pieces = []
    numbers = Counter()
    for name, x, y, z, yaw in LAYOUT:
        group = house_group(name, yaw)
        numbers[group] += 1
        pieces.append(Piece("{0}{1}.{2}".format(ID_PREFIX, group, numbers[group]), "kit",
                            (HOUSE_X_M + x / 100.0, HOUSE_Y_M + y / 100.0, z / 100.0), (0.0, 0.0, 0.0), yaw,
                            None, BLOCK_PROFILE, False, True, KIT_MESH_PREFIX + name))
    return pieces


def plan_boundary():
    """Hidden blockers in property metres. The visible fence belongs to the saved level."""
    x, y = SHEET["width"], SHEET["depth"]
    spans = (("North", (-1, -1), (x + 1, 0)), ("South", (-1, y), (x + 1, y + 1)),
             ("West", (-1, 0), (0, y)), ("East", (x, 0), (x + 1, y)))
    return [box("HomeFarm.Boundary." + name, low + (-5,), high + (8,), "structure", BOUNDARY_PROFILE, True, False)
            for name, low, high in spans]


def plan_pieces():
    """Kit, door and light are cottage-local. Boundary boxes are property-local."""
    pieces = plan_house() + plan_boundary()
    pieces.append(Piece(LIGHT_ID, "light", LIGHT_POSITION_M, (0.0, 0.0, 0.0), 0.0, None, None, False, True))
    pieces.append(Piece(DOOR_MARKER_ID, "target", (DOOR_MARKER_X_M, DOOR_Y_CENTER_M, 0.0), (0.0, 0.0, 0.0), 0.0,
                        None, None, False, False))
    ids = [piece.id for piece in pieces]
    if len(set(ids)) != len(ids):
        fail("the plan names an ID twice")
    return pieces


def cottage_xy(x, y):
    angle = math.radians(COTTAGE["yaw"])
    c, s = math.cos(angle), math.sin(angle)
    cx, cy = COTTAGE["center"]
    return cx + x * c - y * s, cy + x * s + y * c


def property_origin(grid):
    return to_world(grid, -STARTER_X, -STARTER_Y)


def world_piece(piece, grid):
    x, y, z = piece.center
    yaw = piece.yaw
    if piece.kind != "box":
        x, y = cottage_xy(x, y)
        yaw += COTTAGE["yaw"]
    return piece._replace(center=to_world(property_origin(grid), x, y, cm(z)), yaw=yaw,
                          size=tuple(cm(axis) for axis in piece.size))


def plan_moves(grid):
    """World positions and yaw for validation and individual setup scripts."""
    origin = property_origin(grid)
    lifts = {"hob": HOB_Z_CM, "start": START_Z_CM}
    result = {key: (to_world(origin, *SHEET["landmarks"][key], lifts.get(key, 0)), yaw)
              for key, yaw in SHEET["landmarkYaw"].items()}
    result["bed"] = (to_world(origin, *cottage_xy(*BED_POSITION_M), FLOOR_TOP_CM), COTTAGE["yaw"])
    return result


def setup_transform(key):
    location, yaw = plan_moves(SHEET["gridWorldCm"])[key]
    return unreal.Vector(*location), unreal.Rotator(0, 0, yaw)


def id_of(tags):
    """The ID tag among an owned actor's tags, or None."""
    for tag in tags:
        if tag.startswith(ID_PREFIX) and tag != OWNER_TAG:
            return tag
    return None


def tag_names(actor):
    return [str(tag) for tag in actor.get_editor_property("tags")]


def find_one(actors, actor_class, label):
    matches = [actor for actor in actors if isinstance(actor, actor_class)]
    if len(matches) > 1:
        fail("L_Farm has {0} {1} actors; the script moves exactly one".format(len(matches), label))
    return matches[0] if matches else None


def read_facts(actors):
    grid = find_one(actors, unreal.FarmGrid, "FarmGrid")
    well = find_one(actors, unreal.FarmWell, "FarmWell")
    if grid is None or well is None:
        fail("L_Farm needs one FarmGrid and one FarmWell (run SetUpWell.py first)")
    location = grid.get_actor_location()
    facts = Facts((location.x, location.y, location.z), grid.get_editor_property("tile_size"),
                  grid.get_editor_property("width"), grid.get_editor_property("height"),
                  grid.get_actor_rotation().yaw, (well.get_actor_location().x, well.get_actor_location().y))
    log("fact: grid at ({0:.1f}, {1:.1f}, {2:.1f}), TileSize {3}, {4} by {5}, yaw {6}".format(
        *facts.origin, facts.tile_size, facts.width, facts.height, facts.yaw))
    return facts


def check_transform(actor, name, center, yaw):
    if actor is None:
        fail("Missing " + name)
    location = actor.get_actor_location()
    delta = (actor.get_actor_rotation().yaw - yaw + 180) % 360 - 180
    if math.dist((location.x, location.y, location.z), center) > POSITION_TOLERANCE_CM or abs(delta) > YAW_TOLERANCE_DEGREES:
        fail(f"{name} expected at {center}, yaw {yaw}. Found {location}, yaw {actor.get_actor_rotation().yaw}")


def validate(actors):
    facts = read_facts(actors)
    check_facts(facts)
    moves = plan_moves(facts.origin)
    for name, cls in (("bed", unreal.VestigeBed), ("hob", unreal.VestigeNpcCharacter), ("start", unreal.PlayerStart),
                      ("spring", unreal.FarmDirtyWaterSource), ("well", unreal.FarmWell), ("bin", unreal.FarmShippingBin)):
        check_transform(find_one(actors, cls, name), name, *moves[name])
    shops = [actor for actor in actors if isinstance(actor, unreal.FarmShopDispenser)]
    if len(shops) != 2:
        fail("Expected the two farm dispensers")
    for name in ("seeds", "machines"):
        expected = "BP_ShopDispenser_" + name.capitalize() + "_C"
        matches = [actor for actor in shops if actor.get_class().get_name() == expected]
        if len(matches) != 1:
            fail("Expected one " + expected)
        check_transform(matches[0], name, *moves[name])

    by_id = {}
    for actor in actors:
        tags = tag_names(actor)
        if OWNER_TAG in tags:
            by_id.setdefault(id_of(tags), []).append(actor)
    for local in plan_pieces():
        piece = world_piece(local, facts.origin)
        matches = by_id.get(piece.id, [])
        if len(matches) != 1:
            fail("Expected one " + piece.id)
        actor = matches[0]
        check_transform(actor, piece.id, piece.center, piece.yaw)
        if piece.kind == "target" and DOOR_TAG not in tag_names(actor):
            fail("Missing door marker tag")
        if piece.kind == "box":
            scale = actor.get_actor_scale3d()
            if math.dist((scale.x * 100, scale.y * 100, scale.z * 100), piece.size) > POSITION_TOLERANCE_CM:
                fail("Wrong blocker dimensions for " + piece.id)
    log("Validated gameplay placements, cottage kit and boundaries against Layout.json. No changes.")
    return facts


def build():
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        fail("Cannot load " + MAP_PATH)
    validate(list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()))


if __name__ == "__main__":
    build()
