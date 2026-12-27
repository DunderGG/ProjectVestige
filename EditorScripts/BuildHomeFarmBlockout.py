# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Build the home farm blockout in L_Farm (Docs/Levels/HomeFarm/README.md), headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/BuildHomeFarmBlockout.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Set the environment variable HOMEFARM_LIST_ONLY=1 first for a dry run: it checks the grid and the well, logs the facts,
every mesh actor in the map and how many blockout actors a real run would update, spawn and delete, and changes and saves
nothing.

The farmhouse is built from its modular kit: LAYOUT in Art/Blender/house_kit_plan.py says which piece stands where, and
ImportHouseKit.py imports the pieces. The boundary is made of scaled engine cubes.

What it does, in this order:

1. Loads L_Farm and checks the grid (one, yaw 0, 8 by 8 tiles of 100 cm) and the well (one, 9 m, give or take 0.5 m, from
   the field's east edge) and that the blockout material and the kit's meshes exist. It stops before changing anything if
   one fails.
2. Plans every blockout actor from the constants below (metres from the grid's location, the field's north-west corner,
   turned into world positions). Each carries the tag HomeFarm.Blockout and an ID tag of its own, and sits in the Outliner
   folder Blockout. A rerun updates actors by ID, spawns missing ones and deletes owned actors whose ID is no longer named.
3. Moves the one BP_Bed, BP_Hob and Player Start, and places or moves BP_DirtyWaterSource. These four carry no blockout
   tag and stay where they are in the Outliner. More than one of any of them is an error.
4. On its first run (no owned actor in the map yet) removes the template's leftover mesh actors named by LEFTOVER_LABELS and
   LEFTOVER_MESH_PREFIXES, each logged, after listing every mesh actor in the map.
5. Saves the map.

The script is the source of truth for the blockout: change a constant and rerun, never drag an owned actor in the viewport.
Every line it prints starts with "BuildHomeFarmBlockout:". The planning is plain Python, tested in
EditorScripts/Tests/test_build_home_farm_blockout.py with a stand-in unreal module.
"""

import math
import os
import sys
from collections import Counter, namedtuple

import unreal

sys.dont_write_bytecode = True  # Leave the project tree free of __pycache__.
sys.path.append(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Art", "Blender"))
from house_kit_plan import HALF_CM, HOUSE_CENTRE_ON_SHEET_M, LAYOUT  # noqa: E402

MAP_PATH = "/Game/Maps/L_Farm"
MATERIAL_FOLDER = "/Game/Vestige/Materials"  # The artist's MI_Blockout_Structure instance lives here.
STRUCTURE_MATERIAL_PATH = MATERIAL_FOLDER + "/MI_Blockout_Structure"
CUBE_PATH = "/Engine/BasicShapes/Cube"
KIT_MESH_PREFIX = "/Game/Vestige/Meshes/SM_House_"
SPRING_BLUEPRINT_PATH = "/Game/Vestige/Blueprints/BP_DirtyWaterSource"
LIST_ONLY_VARIABLE = "HOMEFARM_LIST_ONLY"

OWNER_TAG = "HomeFarm.Blockout"
LANDSCAPE_TAG = "HomeFarm.Landscape"  # The ground, made by BuildFarmLandscape.py; this script places no floor on it.
ID_PREFIX = "HomeFarm."
DOOR_TAG = "Vestige.Level.FarmhouseDoor"
OUTLINER_FOLDER = "Blockout"
BOUNDARY_PROFILE = "VestigeBoundary"  # Config/DefaultEngine.ini: blocks the pawn, ignores camera and visibility.
BLOCK_PROFILE = "BlockAll"
NO_COLLISION_PROFILE = "NoCollision"

# The template's leftovers, removed on the first run only, and only static mesh actors. The first run logs every mesh actor
# first so these rules can be corrected from the log.
LEFTOVER_LABELS = ("Floor", "Ground", "Plane")
LEFTOVER_MESH_PREFIXES = ("/Engine/MapTemplates/", "/Game/LevelPrototyping/", "/Game/ThirdPerson/")

# Sheet values (README "Coordinate sheet"), metres from the grid's location, east +X, south +Y. Converted to cm by cm().
EXPECTED_TILE_SIZE_CM = 100.0
EXPECTED_TILES = 8  # The field is 8 by 8 tiles; the sheet and the walking targets assume it.
WELL_DISTANCE_M = 9.0
WELL_TOLERANCE_M = 0.5
YAW_TOLERANCE_DEGREES = 0.01

HOUSE_X_M, HOUSE_Y_M = HOUSE_CENTRE_ON_SHEET_M
FARMHOUSE_X = (HOUSE_X_M - HALF_CM / 100.0, HOUSE_X_M + HALF_CM / 100.0)  # Outside faces, 10 m from west to east.
FARMHOUSE_Y = (HOUSE_Y_M - HALF_CM / 100.0, HOUSE_Y_M + HALF_CM / 100.0)  # And from north to south.
DOOR_Y_CENTER_M = HOUSE_Y_M  # The door is in the middle of the east wall.
FLOOR_TOP_CM = 2.0  # The kit's floor slabs lie on the ground and are 2 cm thick.
# The side a wall, a gable or a roof slope faces, by its yaw in LAYOUT, and the corner a corner piece makes.
SIDE_OF_YAW = {0: "East", 90: "South", 180: "West", -90: "North"}
CORNER_OF_YAW = {0: "NorthEast", 90: "SouthEast", 180: "SouthWest", -90: "NorthWest"}

WALKABLE_X = (-30.0, 30.0)  # 60 by 35 m; the west part is the reserved house plot (X -30 to -17.5, Y -6 to 14).
WALKABLE_Y = (-12.0, 23.0)
BOUNDARY_THICKNESS_M = 1.0
BOUNDARY_HEIGHT_M = 3.0
EDGE_WIDTH_M = 0.5
EDGE_HEIGHT_M = 0.4  # Under the 45 cm step-up; it has no collision anyway.

# More of the sheet, read by BuildFarmLandscape.py to paint the ground (metres from the grid's location).
FULL_FARM_X = (-40.0, 60.0)  # 100 by 80 m; the Landscape is flat over all of it.
FULL_FARM_Y = (-32.0, 48.0)
FIELD_X = (0.0, 8.0)
FIELD_Y = (0.0, 8.0)
APRON_X = (-1.5, 9.5)
APRON_Y = (-1.5, 9.5)
ROUTE_WIDTH_M = 2.0
DOOR_ROUTE_X = (-7.5, -1.5)  # The door's outer face to the apron's west edge, along the door's Y.
YARD_ROUTE_X = (9.5, 17.0)  # The apron's east edge to the service yard, along the well's Y.
FARM_ROAD_X = (20.0, 60.0)  # The reserved road towards the town.
FARM_ROAD_Y = (6.0, 10.0)
SPRING_POOL_X = (8.5, 13.5)
SPRING_POOL_Y = (-5.5, -0.5)

LIGHT_ID = "HomeFarm.Light.Farmhouse"
LIGHT_POSITION_M = (-12.5, 4.0, 3.0)  # The room's centre.
LIGHT_RADIUS_CM = 750.0  # Reaches the room's far corners (about 7.3 m) and no further.
LIGHT_INTENSITY_LUMENS = 600.0  # A first guess; the test author tunes it in the midnight screenshots.
LIGHT_COLOR_RGB = (255, 190, 130)  # A warm lamp, about 3000 K.
DOOR_MARKER_ID = "HomeFarm.DoorMarker"
DOOR_MARKER_X_M = FARMHOUSE_X[1]  # The east wall's outer face, on the door's centre line.

BED_POSITION_M = (-16.0, 0.5)  # Inside the north-west corner. The phase 2 run logs the bed's bounds to confirm it.
BED_YAW = 0.0
HOB_POSITION_M = (-6.0, 2.0)
HOB_Z_CM = 80.0  # Capsule half-height 75 plus a margin, so Hob doesn't spawn in the floor.
START_POSITION_M = (-3.0, 11.0)
START_YAW = -90.0
START_Z_CM = 100.0
SPRING_POSITION_M = (11.0, -3.0)
SPRING_YAW = 0.0  # At yaw 0 the pool's low bank (+Y) faces the field.

# kind is "box" (the cube, scaled to size), "kit" (a farmhouse piece in its own size and materials), "light" or "target".
# mesh is an asset path and center is where the actor's origin goes, which for a kit piece is the mesh's pivot.
Piece = namedtuple("Piece", "id kind center size yaw material collision hidden_in_game cast_shadow mesh", defaults=(None,))
MESH_KINDS = ("box", "kit")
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
    """Stops the build before any change when the yard wasn't placed the way the plan assumes."""
    yaw = (facts.yaw + 180.0) % 360.0 - 180.0
    if abs(yaw) > YAW_TOLERANCE_DEGREES:
        fail("the grid's yaw is {0}, not 0; the plan is laid out for yaw 0".format(facts.yaw))
    if facts.width != EXPECTED_TILES or facts.height != EXPECTED_TILES:
        fail("the grid is {0} by {1} tiles, not {2} by {2}".format(facts.width, facts.height, EXPECTED_TILES))
    if abs(facts.tile_size - EXPECTED_TILE_SIZE_CM) > 0.01:
        fail("the grid's TileSize is {0}, not {1}".format(facts.tile_size, EXPECTED_TILE_SIZE_CM))
    east_edge = facts.origin[0] + facts.width * facts.tile_size
    distance = (facts.well[0] - east_edge) / 100.0
    if abs(distance - WELL_DISTANCE_M) > WELL_TOLERANCE_M:
        fail("the well is {0:.2f} m from the field's east edge, not {1} m (+-{2}); the plan was made for that"
             .format(distance, WELL_DISTANCE_M, WELL_TOLERANCE_M))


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
    """Four hidden blocking walls just outside the walkable area, and a low visible edge just inside it."""
    wx0, wx1 = WALKABLE_X
    wy0, wy1 = WALKABLE_Y
    t = BOUNDARY_THICKNESS_M
    h = BOUNDARY_HEIGHT_M
    e = EDGE_WIDTH_M
    pieces = []
    for name, low, high in (
        ("North", (wx0 - t, wy0 - t), (wx1 + t, wy0)),
        ("South", (wx0 - t, wy1), (wx1 + t, wy1 + t)),
        ("West", (wx0 - t, wy0), (wx0, wy1)),
        ("East", (wx1, wy0), (wx1 + t, wy1)),
    ):
        pieces.append(box("HomeFarm.Boundary." + name, low + (0.0,), high + (h,), "structure",
                          collision=BOUNDARY_PROFILE, hidden_in_game=True, cast_shadow=False))
    for name, low, high in (
        ("North", (wx0, wy0), (wx1, wy0 + e)),
        ("South", (wx0, wy1 - e), (wx1, wy1)),
        ("West", (wx0, wy0 + e), (wx0 + e, wy1 - e)),
        ("East", (wx1 - e, wy0 + e), (wx1, wy1 - e)),
    ):
        pieces.append(box("HomeFarm.Edge." + name, low + (0.0,), high + (EDGE_HEIGHT_M,), "structure",
                          collision=NO_COLLISION_PROFILE, cast_shadow=False))
    return pieces


def plan_pieces():
    """Every blockout actor, in metres relative to the grid's location (z above the grid's Z). Boxes have a low and a
    high corner turned into center and size; the others are single points."""
    pieces = plan_house() + plan_boundary()
    pieces.append(Piece(LIGHT_ID, "light", LIGHT_POSITION_M, (0.0, 0.0, 0.0), 0.0, None, None, False, True))
    pieces.append(Piece(DOOR_MARKER_ID, "target", (DOOR_MARKER_X_M, DOOR_Y_CENTER_M, 0.0), (0.0, 0.0, 0.0), 0.0,
                        None, None, False, False))
    ids = [piece.id for piece in pieces]
    if len(set(ids)) != len(ids):
        fail("the plan names an ID twice")
    return pieces


def world_piece(piece, origin):
    """The piece in world centimetres: center and size converted, z lifted by the grid's Z."""
    center = (round(origin[0] + cm(piece.center[0]), 2), round(origin[1] + cm(piece.center[1]), 2),
              round(origin[2] + cm(piece.center[2]), 2))
    size = tuple(cm(axis) for axis in piece.size)
    return piece._replace(center=center, size=size)


def facing_yaw(source, target):
    """The yaw in degrees that turns an actor at source (x, y) to face target, as the engine measures it."""
    return round(math.degrees(math.atan2(target[1] - source[1], target[0] - source[0])), 1)


def plan_moves(origin):
    """The four gameplay actors' world transforms: (location, yaw)."""
    return {
        "bed": (to_world(origin, BED_POSITION_M[0], BED_POSITION_M[1], FLOOR_TOP_CM), BED_YAW),
        "hob": (to_world(origin, HOB_POSITION_M[0], HOB_POSITION_M[1], HOB_Z_CM),
                facing_yaw(HOB_POSITION_M, START_POSITION_M)),
        "start": (to_world(origin, START_POSITION_M[0], START_POSITION_M[1], START_Z_CM), START_YAW),
        "spring": (to_world(origin, SPRING_POSITION_M[0], SPRING_POSITION_M[1]), SPRING_YAW),
    }


def plan_sync(planned_ids, existing_ids):
    """Which IDs to update, spawn and delete. existing_ids is a list of ids, one per owned actor; None stands for an
    owned actor with no ID tag, which is stale. A second actor with an ID already seen is stale too."""
    wanted = set(planned_ids)
    seen = set()
    stale_positions = []
    for position, existing in enumerate(existing_ids):
        if existing not in wanted or existing in seen:
            stale_positions.append(position)
        else:
            seen.add(existing)
    spawn = [piece_id for piece_id in planned_ids if piece_id not in seen]
    update = [piece_id for piece_id in planned_ids if piece_id in seen]
    return update, spawn, stale_positions


def plan_leftovers(candidates):
    """candidates: (label, mesh path) of static mesh actors the blockout doesn't own. Returns the indices to remove."""
    removed = []
    for index, (label, mesh_path) in enumerate(candidates):
        if label in LEFTOVER_LABELS or any(mesh_path.startswith(prefix) for prefix in LEFTOVER_MESH_PREFIXES):
            removed.append(index)
    return removed


def id_of(tags):
    """The ID tag among an owned actor's tags, or None."""
    for tag in tags:
        if tag.startswith(ID_PREFIX) and tag != OWNER_TAG:
            return tag
    return None


# ---- Engine side: reading and changing the map ----------------------------------------------------------------------


def load_asset(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        fail("Can't load " + path)
    return asset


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
    log("fact: well at ({0:.1f}, {1:.1f}), {2:.2f} m from the field's east edge".format(
        facts.well[0], facts.well[1], (facts.well[0] - facts.origin[0] - facts.width * facts.tile_size) / 100.0))
    for actor_class, name in ((unreal.FarmShippingBin, "shipping bin"), (unreal.FarmShopDispenser, "dispenser"),
                              (unreal.VestigeBed, "bed"), (unreal.VestigeNpcCharacter, "Hob"),
                              (unreal.PlayerStart, "player start"), (unreal.FarmDirtyWaterSource, "dirty-water spring")):
        for actor in actors:
            if isinstance(actor, actor_class):
                position = actor.get_actor_location()
                log("fact: {0} at ({1:.1f}, {2:.1f}, {3:.1f}), yaw {4:.1f}".format(
                    name, position.x, position.y, position.z, actor.get_actor_rotation().yaw))
    return facts


def mesh_actors(actors):
    """(actor, label, mesh path) for every static mesh actor in the map."""
    found = []
    for actor in actors:
        if isinstance(actor, unreal.StaticMeshActor):
            mesh = actor.static_mesh_component.static_mesh
            found.append((actor, actor.get_actor_label(False), mesh.get_path_name() if mesh else ""))
    return found


def configure_mesh(actor, piece, meshes, materials):
    component = actor.static_mesh_component
    component.set_mobility(unreal.ComponentMobility.MOVABLE)  # A static actor can't be moved by a script.
    actor.set_actor_location_and_rotation(unreal.Vector(*piece.center), unreal.Rotator(0.0, 0.0, piece.yaw), False, False)
    scale = tuple(axis / 100.0 for axis in piece.size) if piece.kind == "box" else (1.0, 1.0, 1.0)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    component.set_static_mesh(meshes[piece.mesh])
    # An empty list leaves a kit piece its mesh's own materials, also on an actor that was a cube before.
    component.set_editor_property("override_materials", [materials[piece.material]] if piece.material else [])
    component.set_collision_profile_name(piece.collision)
    if component.get_collision_profile_name() != piece.collision:
        fail("{0} didn't take collision profile {1}; is it in Config/DefaultEngine.ini?".format(piece.id, piece.collision))
    component.set_editor_property("cast_shadow", piece.cast_shadow)
    component.set_mobility(unreal.ComponentMobility.STATIC)
    actor.set_actor_hidden_in_game(piece.hidden_in_game)


def configure_light(actor, piece):
    component = actor.get_component_by_class(unreal.PointLightComponent)
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    actor.set_actor_location(unreal.Vector(*piece.center), False, False)
    component.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
    component.set_editor_property("intensity", LIGHT_INTENSITY_LUMENS)
    component.set_editor_property("attenuation_radius", LIGHT_RADIUS_CM)
    component.set_editor_property("cast_shadows", True)
    red, green, blue = LIGHT_COLOR_RGB
    # Keywords, not positions: FColor's properties are declared B, G, R, A, so unreal.Color(red, green, blue, 255) swaps red and blue.
    component.set_editor_property("light_color", unreal.Color(r=red, g=green, b=blue, a=255))


def label_and_tag(actor, piece, extra_tags=()):
    actor.set_actor_label(piece.id)
    actor.set_folder_path(OUTLINER_FOLDER)
    actor.set_editor_property("tags", [OWNER_TAG, piece.id, *extra_tags])


def spawn_piece(actors, piece):
    if piece.kind in MESH_KINDS:
        return actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*piece.center), unreal.Rotator())
    if piece.kind == "light":
        return actors.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*piece.center), unreal.Rotator())
    return actors.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(*piece.center), unreal.Rotator())


def apply_piece(actor, piece, meshes, materials):
    if piece.kind in MESH_KINDS:
        configure_mesh(actor, piece, meshes, materials)
        label_and_tag(actor, piece)
    elif piece.kind == "light":
        configure_light(actor, piece)
        label_and_tag(actor, piece)
    else:
        actor.set_actor_location(unreal.Vector(*piece.center), False, False)
        label_and_tag(actor, piece, (DOOR_TAG,))


def sync_blockout(actors, owned, pieces, meshes, materials, spawn=None, apply=None):
    """Updates owned actors by ID, spawns missing pieces, deletes stale owned actors. spawn and apply are the engine
    calls, replaceable in tests. Returns (updated, spawned, deleted) counts."""
    spawn = spawn or spawn_piece
    apply = apply or apply_piece
    by_id = {piece.id: piece for piece in pieces}
    update, missing, stale = plan_sync([piece.id for piece in pieces], [id_of(tag_names(actor)) for actor in owned])
    for position in stale:
        log("delete stale {0}".format(owned[position].get_actor_label(False)))
        actors.destroy_actor(owned[position])
    by_actor_id = {id_of(tag_names(actor)): actor for index, actor in enumerate(owned) if index not in stale}
    for piece_id in update:
        apply(by_actor_id[piece_id], by_id[piece_id], meshes, materials)
    for piece_id in missing:
        actor = spawn(actors, by_id[piece_id])
        if actor is None:
            fail("Can't spawn " + piece_id)
        apply(actor, by_id[piece_id], meshes, materials)
    log("blockout: {0} updated, {1} spawned, {2} deleted".format(len(update), len(missing), len(stale)))
    return len(update), len(missing), len(stale)


def remove_leftovers(actors, candidates):
    """First run only. candidates: (actor, label, mesh path) of unowned static mesh actors."""
    for actor, label, mesh_path in candidates:
        log("mesh actor {0}: {1} at {2}".format(label, mesh_path, actor.get_actor_location()))
    for index in plan_leftovers([(label, mesh_path) for _, label, mesh_path in candidates]):
        actor, label, mesh_path = candidates[index]
        log("remove template leftover {0} ({1})".format(label, mesh_path))
        actors.destroy_actor(actor)


def move_actor(actor, name, move):
    location, yaw = move
    actor.set_actor_location_and_rotation(unreal.Vector(*location), unreal.Rotator(0.0, 0.0, yaw), False, False)
    log("moved {0} to {1}, yaw {2}".format(name, tuple(round(axis, 1) for axis in location), yaw))
    bounds_origin, extent = actor.get_actor_bounds(False, False)
    log("fact: {0} bounds centre ({1:.1f}, {2:.1f}), half-size ({3:.1f}, {4:.1f})".format(
        name, bounds_origin.x, bounds_origin.y, extent.x, extent.y))


def place_gameplay_actors(actors, all_actors, moves):
    for actor_class, key, name in ((unreal.VestigeBed, "bed", "BP_Bed"), (unreal.VestigeNpcCharacter, "hob", "BP_Hob"),
                                   (unreal.PlayerStart, "start", "PlayerStart")):
        actor = find_one(all_actors, actor_class, name)
        if actor is None:
            fail("L_Farm has no {0} to move".format(name))
        move_actor(actor, name, moves[key])
    spring = find_one(all_actors, unreal.FarmDirtyWaterSource, "BP_DirtyWaterSource")
    if spring is None:
        blueprint = load_asset(SPRING_BLUEPRINT_PATH)
        location, yaw = moves["spring"]
        spring = actors.spawn_actor_from_class(blueprint.generated_class(), unreal.Vector(*location),
                                               unreal.Rotator(0.0, 0.0, yaw))
        if spring is None:
            fail("Can't spawn BP_DirtyWaterSource")
        spring.set_actor_label("BP_DirtyWaterSource")
        log("placed BP_DirtyWaterSource")
    move_actor(spring, "BP_DirtyWaterSource", moves["spring"])


def build():
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        fail("Can't load " + MAP_PATH)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    all_actors = list(actors.get_all_level_actors())
    facts = read_facts(all_actors)
    check_facts(facts)
    pieces = [world_piece(piece, facts.origin) for piece in plan_pieces()]
    meshes = {path: load_asset(path) for path in sorted({piece.mesh for piece in pieces if piece.kind in MESH_KINDS})}
    materials = {"structure": load_asset(STRUCTURE_MATERIAL_PATH)}
    owned = [actor for actor in all_actors if OWNER_TAG in tag_names(actor)]
    candidates = [entry for entry in mesh_actors(all_actors) if OWNER_TAG not in tag_names(entry[0])]
    if os.environ.get(LIST_ONLY_VARIABLE):
        for actor, label, mesh_path in candidates:
            log("mesh actor {0}: {1} at {2}".format(label, mesh_path, actor.get_actor_location()))
        update, missing, stale = plan_sync([piece.id for piece in pieces], [id_of(tag_names(actor)) for actor in owned])
        log("{0} owned actors, {1} to update, {2} to spawn, {3} to delete; list only, nothing changed".format(
            len(owned), len(update), len(missing), len(stale)))
        return
    if not any(LANDSCAPE_TAG in tag_names(actor) for actor in all_actors):
        fail("L_Farm has no Landscape tagged {0}; run BuildFarmLandscape.py first".format(LANDSCAPE_TAG))
    moves = plan_moves(facts.origin)
    if not owned:
        remove_leftovers(actors, candidates)
    sync_blockout(actors, owned, pieces, meshes, materials)
    place_gameplay_actors(actors, [actor for actor in actors.get_all_level_actors()], moves)
    # Moving or rescaling an actor from a script doesn't mark the map dirty, and a save of a clean map writes nothing.
    unreal.EditorLevelLibrary.get_editor_world().modify(True)
    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        fail("Can't save " + MAP_PATH)
    log("saved " + MAP_PATH)


if __name__ == "__main__":
    build()
