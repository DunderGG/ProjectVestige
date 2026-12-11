# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Build the farm's ground in L_Farm as a Landscape (Docs/Systems/30-Landscape.md), headless, with the editor closed and
VestigeEditor built. Run it before BuildHomeFarmBlockout.py, which places no floor and stops when there is no Landscape.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/BuildFarmLandscape.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

(-AllowCommandletRendering, not -nullrhi: saving a Landscape flushes its edit layers and builds its grass maps, which
need a GPU.) Set the environment variable HOMEFARM_LIST_ONLY=1 first for a dry run: it plans the ground, logs the hash and
the counts, and changes and saves nothing.

What it does, in this order:

1. Loads L_Farm and checks the grid and the well as the blockout script does. It stops before changing anything when the
   map holds a Landscape this script doesn't own (one tagged HomeFarm.Landscape), or more than one it owns.
2. Makes the four layer infos (Dust, DeadGrass, PathDirt, Rubble) in /Game/Vestige/Environment/Ground/ through
   UVestigeLandscapeLibrary.
3. Plans the ground in plain Python: 505 by 505 vertices a metre apart, flat at the grid's Z over the whole full farm and
   4 m beyond, gentle rolls past that fading to the grid's Z at the border, and the paint-layer weights from the coordinate
   sheet. Refuses a plan with a slope over MAX_SLOPE_DEGREES.
4. Hashes everything that decides the Landscape. When the map's Landscape carries HomeFarm.LandscapeInput.<same hash> it
   changes nothing. Otherwise it destroys the owned Landscape, makes a new one through the library, turns Nanite on, tags
   and labels it, and saves the layer infos and the map.

The script is the source of truth for the ground: change a constant and rerun, never sculpt or paint it in the editor.
Every line it prints starts with "BuildFarmLandscape:". The planning is plain Python, tested in
EditorScripts/Tests/test_build_farm_landscape.py with a stand-in unreal module.
"""

import hashlib
import math
import os
import random
import struct
import sys
import time
from collections import namedtuple

import unreal

sys.dont_write_bytecode = True  # Leave the project tree free of __pycache__.
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import BuildHomeFarmBlockout as Layout

MAP_PATH = Layout.MAP_PATH
GROUND_FOLDER = "/Game/Vestige/Environment/Ground"
MATERIAL_NAME = "MI_Landscape_Farm"
MATERIAL_PATH = GROUND_FOLDER + "/" + MATERIAL_NAME
BASE_MATERIAL_PATH = GROUND_FOLDER + "/M_Landscape"
LIST_ONLY_VARIABLE = Layout.LIST_ONLY_VARIABLE
LANDSCAPE_TAG = Layout.LANDSCAPE_TAG
INPUT_TAG_PREFIX = "HomeFarm.LandscapeInput."
LANDSCAPE_LABEL = "Landscape"
OUTLINER_FOLDER = "Ground"
HASH_LENGTH = 12

# The Landscape's layout (the guide, "The Landscape's layout"). Epic's recommended 505 by 505 vertices.
COMPONENTS = 4  # per side
SECTIONS_PER_COMPONENT = 2  # per side
QUADS_PER_SECTION = 63
VERTICES = COMPONENTS * SECTIONS_PER_COMPONENT * QUADS_PER_SECTION + 1
VERTEX_SPACING_CM = 100.0
Z_SCALE = 100.0  # one height unit is Z_SCALE / 128 cm
LEVEL_HEIGHT = 32768  # the height of the actor's Z
HEIGHT_UNITS_PER_CM = 128.0 / Z_SCALE
MAX_HEIGHT = 65535
ENABLE_NANITE = True

# The ground's shape. Metres, from the full farm's edge or the Landscape's border.
FLAT_MARGIN_M = 4.0  # flat this far beyond the full farm
ROLL_FULL_M = 40.0  # rolls reach full height this far from the full farm
BORDER_TAPER_M = 16.0  # rolls fade to nothing over the last this many metres
ROLL_LARGE = (120.0, 2.5)  # wavelength m, amplitude m
ROLL_SMALL = (40.0, 0.8)
MAX_SLOPE_DEGREES = 15.0
SEED = 20261211

# The paint layers, in the order of the material's layer blend. The first is the base that takes the rest.
LAYER_DUST, LAYER_DEAD_GRASS, LAYER_PATH_DIRT, LAYER_RUBBLE = "Dust", "DeadGrass", "PathDirt", "Rubble"
LAYER_NAMES = (LAYER_DUST, LAYER_DEAD_GRASS, LAYER_PATH_DIRT, LAYER_RUBBLE)
WEIGHT_TOTAL = 255
GRASS_CORE = 0.44  # the most dead grass inside the core (a kept yard, patchy)
GRASS_WILD = 0.8  # and outside it (overgrown land)
GRASS_NOISE_WAVELENGTH_M = 9.0
GRASS_NOISE_EDGE = (0.35, 0.65)
RUBBLE_NOISE_WAVELENGTH_M = 23.0
RUBBLE_NOISE_EDGE = (0.72, 0.85)
CORE_BLEND_M = 10.0  # how far past the core the wild values are reached
PATH_FEATHER_M = 0.75
FARM_ROAD_STRENGTH = 0.5
NO_GRASS_MARGIN_M = 1.0  # no dead grass this far outside a no-grass zone, since grass follows the weights between vertices
FARMHOUSE_MARGIN_M = 0.5
YARD_PAD_FRONT_M = 1.5  # the service props face west, towards the field
YARD_PAD_BACK_M = 0.5
YARD_PAD_SIDE_M = 0.75

Rect = namedtuple("Rect", "x0 x1 y0 y1")
Plan = namedtuple("Plan", "corner heights weights")  # corner in world cm; heights a list of ints; weights {layer: bytes}


class BuildError(RuntimeError):
    """The map or an asset isn't what the plan assumes; nothing was changed."""


def log(message):
    unreal.log("BuildFarmLandscape: " + message)


def fail(message):
    unreal.log_error("BuildFarmLandscape: " + message)
    raise BuildError(message)


# ---- Planning: plain Python, no engine calls ----------------------------------------------------------------------


def rect(x_range, y_range):
    return Rect(x_range[0], x_range[1], y_range[0], y_range[1])


def grow(zone, margin):
    return Rect(zone.x0 - margin, zone.x1 + margin, zone.y0 - margin, zone.y1 + margin)


def distance_outside(zone, x, y):
    """How far (x, y) is from the rectangle: 0 inside or on it."""
    dx = max(zone.x0 - x, 0.0, x - zone.x1)
    dy = max(zone.y0 - y, 0.0, y - zone.y1)
    return math.hypot(dx, dy)


def smoothstep(low, high, value):
    if value <= low:
        return 0.0
    if value >= high:
        return 1.0
    fraction = (value - low) / (high - low)
    return fraction * fraction * (3.0 - 2.0 * fraction)


def lattice_noise(seed, wavelength_m, size):
    """Smooth value noise in 0 to 1 over a size by size vertex grid a metre apart, as a flat list (X fastest)."""
    cells = int(math.ceil((size - 1) / wavelength_m)) + 2
    generator = random.Random(seed)
    lattice = [[generator.random() for _ in range(cells)] for _ in range(cells)]
    cell = []
    blend = []
    for index in range(size):
        position = index / wavelength_m
        base = int(position)
        fraction = position - base
        cell.append(base)
        blend.append(fraction * fraction * (3.0 - 2.0 * fraction))
    values = []
    for j in range(size):
        row_a, row_b, ty = lattice[cell[j]], lattice[cell[j] + 1], blend[j]
        for i in range(size):
            ci, tx = cell[i], blend[i]
            low = row_a[ci] + (row_a[ci + 1] - row_a[ci]) * tx
            high = row_b[ci] + (row_b[ci + 1] - row_b[ci]) * tx
            values.append(low + (high - low) * ty)
    return values


def corner_cm(origin):
    """The Landscape's corner in world cm: the full farm's centre less half the Landscape, at the grid's Z."""
    half = (VERTICES - 1) / 2.0
    centre_x = (Layout.FULL_FARM_X[0] + Layout.FULL_FARM_X[1]) / 2.0
    centre_y = (Layout.FULL_FARM_Y[0] + Layout.FULL_FARM_Y[1]) / 2.0
    return Layout.to_world(origin, centre_x - half, centre_y - half)


def grid_vertex(origin, corner):
    """The vertex the grid's location falls on, or a stop when it falls between vertices."""
    result = []
    for axis in (0, 1):
        vertex = (origin[axis] - corner[axis]) / VERTEX_SPACING_CM
        if abs(vertex - round(vertex)) > 1e-6:
            fail("the grid's location isn't on a vertex of the Landscape (axis {0}: vertex {1})".format(axis, vertex))
        result.append(int(round(vertex)))
    return tuple(result)


def full_farm():
    return rect(Layout.FULL_FARM_X, Layout.FULL_FARM_Y)


def heights_plan(axis_x, axis_y):
    """The heights as ints: flat over the full farm and its margin, rolls beyond, ground level at the border."""
    size = len(axis_x)
    large = lattice_noise(SEED, ROLL_LARGE[0], size)
    small = lattice_noise(SEED + 1, ROLL_SMALL[0], size)
    farm = full_farm()
    heights = []
    for j in range(size):
        for i in range(size):
            distance = distance_outside(farm, axis_x[i], axis_y[j])
            ramp = smoothstep(FLAT_MARGIN_M, ROLL_FULL_M, distance)
            border = min(i, j, size - 1 - i, size - 1 - j)
            taper = smoothstep(0.0, BORDER_TAPER_M, border)
            rolls_m = ROLL_LARGE[1] * (2.0 * large[j * size + i] - 1.0) + ROLL_SMALL[1] * (2.0 * small[j * size + i] - 1.0)
            offset = rolls_m * 100.0 * ramp * taper * HEIGHT_UNITS_PER_CM
            heights.append(LEVEL_HEIGHT + int(round(offset)))
    return heights


def steepest_slope_degrees(heights, size):
    """The steepest slope between a vertex and its neighbours (the four sides and the diagonals), in degrees."""
    steepest = 0.0
    for j in range(size):
        for i in range(size):
            here = heights[j * size + i]
            for di, dj in ((1, 0), (0, 1), (1, 1), (-1, 1)):
                ni, nj = i + di, j + dj
                if not (0 <= ni < size and nj < size):
                    continue
                rise_cm = abs(heights[nj * size + ni] - here) / HEIGHT_UNITS_PER_CM
                run_cm = VERTEX_SPACING_CM * math.hypot(di, dj)
                steepest = max(steepest, math.degrees(math.atan2(rise_cm, run_cm)))
    return steepest


def yard_pad(props_m):
    """The pad before the service props (their fronts face west) and the strip between them, from their positions in m."""
    return Rect(min(x for x, _ in props_m) - YARD_PAD_FRONT_M, max(x for x, _ in props_m) + YARD_PAD_BACK_M,
                min(y for _, y in props_m) - YARD_PAD_SIDE_M, max(y for _, y in props_m) + YARD_PAD_SIDE_M)


def zones(facts, props_m):
    """The rectangles the weights follow, in metres from the grid: (full-strength paths, half-strength paths, no-grass zones)."""
    half_route = Layout.ROUTE_WIDTH_M / 2.0
    door_y = Layout.DOOR_Y_CENTER_M
    well_y = (facts.well[1] - facts.origin[1]) / 100.0
    door_route = rect(Layout.DOOR_ROUTE_X, (door_y - half_route, door_y + half_route))
    yard_route = rect(Layout.YARD_ROUTE_X, (well_y - half_route, well_y + half_route))
    pad = yard_pad(props_m)
    farmhouse = grow(rect(Layout.FARMHOUSE_X, Layout.FARMHOUSE_Y), FARMHOUSE_MARGIN_M)
    no_grass = [rect(Layout.APRON_X, Layout.APRON_Y), farmhouse, door_route, yard_route, pad,
                rect(Layout.SPRING_POOL_X, Layout.SPRING_POOL_Y)]
    return [door_route, yard_route, pad], [rect(Layout.FARM_ROAD_X, Layout.FARM_ROAD_Y)], no_grass


def quantise(fractions):
    """Four fractions adding to 1 as ints adding to exactly 255, by largest remainder; a zero stays zero."""
    scaled = [fraction * WEIGHT_TOTAL for fraction in fractions]
    whole = [int(value) for value in scaled]
    remainder = WEIGHT_TOTAL - sum(whole)
    order = sorted(range(len(scaled)), key=lambda index: (scaled[index] - whole[index], scaled[index]), reverse=True)
    for index in order[:remainder]:
        whole[index] += 1
    return whole


def weights_plan(axis_x, axis_y, facts, props_m):
    """The four layers' weights as bytes, one per vertex, each vertex adding up to 255."""
    size = len(axis_x)
    grass_noise = lattice_noise(SEED + 2, GRASS_NOISE_WAVELENGTH_M, size)
    rubble_noise = lattice_noise(SEED + 3, RUBBLE_NOISE_WAVELENGTH_M, size)
    full_paths, half_paths, no_grass = zones(facts, props_m)
    no_grass = [grow(zone, NO_GRASS_MARGIN_M) for zone in no_grass]
    core = rect(Layout.WALKABLE_X, Layout.WALKABLE_Y)
    planes = {name: bytearray(size * size) for name in LAYER_NAMES}
    for j in range(size):
        y = axis_y[j]
        for i in range(size):
            x = axis_x[i]
            path = max([1.0 - smoothstep(0.0, PATH_FEATHER_M, distance_outside(zone, x, y)) for zone in full_paths]
                       + [FARM_ROAD_STRENGTH * (1.0 - smoothstep(0.0, PATH_FEATHER_M, distance_outside(zone, x, y)))
                          for zone in half_paths])
            outside = smoothstep(0.0, CORE_BLEND_M, distance_outside(core, x, y))
            noise_index = j * size + i
            rubble = outside * smoothstep(*RUBBLE_NOISE_EDGE, rubble_noise[noise_index])
            grass_cap = GRASS_CORE + (GRASS_WILD - GRASS_CORE) * outside
            grass = grass_cap * smoothstep(*GRASS_NOISE_EDGE, grass_noise[noise_index])
            if any(distance_outside(zone, x, y) == 0.0 for zone in no_grass):
                grass = 0.0
            open_ground = 1.0 - path
            rubble_part = open_ground * rubble
            grass_part = open_ground * grass * (1.0 - rubble)
            dust_part = 1.0 - path - rubble_part - grass_part
            dust, dead_grass, dirt, stones = quantise([dust_part, grass_part, path, rubble_part])
            planes[LAYER_DUST][noise_index] = dust
            planes[LAYER_DEAD_GRASS][noise_index] = dead_grass
            planes[LAYER_PATH_DIRT][noise_index] = dirt
            planes[LAYER_RUBBLE][noise_index] = stones
    return {name: bytes(plane) for name, plane in planes.items()}


def plan_landscape(facts, props_world):
    """The corner, heights and weights. props_world are the service props' (x, y) in world cm."""
    corner = corner_cm(facts.origin)
    grid_i, grid_j = grid_vertex(facts.origin, corner)
    axis_x = [index - grid_i for index in range(VERTICES)]  # metres from the grid
    axis_y = [index - grid_j for index in range(VERTICES)]
    props_m = [((x - facts.origin[0]) / 100.0, (y - facts.origin[1]) / 100.0) for x, y in props_world]
    if not props_m:
        fail("the map has no service props (well, shipping bin, dispensers) to put the yard's pad before")
    heights = heights_plan(axis_x, axis_y)
    slope = steepest_slope_degrees(heights, VERTICES)
    if slope > MAX_SLOPE_DEGREES:
        fail("the planned ground has a slope of {0:.1f} degrees; the limit is {1}".format(slope, MAX_SLOPE_DEGREES))
    return Plan(corner, heights, weights_plan(axis_x, axis_y, facts, props_m))


def plan_hash(plan, material_path, grass_outputs):
    """The first HASH_LENGTH hex digits of a SHA-1 over everything that decides the Landscape."""
    digest = hashlib.sha1()

    def add(text):
        digest.update(text.encode("utf-8") + b"\0")

    add("corner {0}".format(tuple(round(value, 2) for value in plan.corner)))
    add("scale {0} {0} {1}".format(VERTEX_SPACING_CM, Z_SCALE))
    add("size {0} {1} {2} {3}".format(COMPONENTS, COMPONENTS, SECTIONS_PER_COMPONENT, QUADS_PER_SECTION))
    add("nanite {0}".format(ENABLE_NANITE))
    digest.update(struct.pack("<{0}H".format(len(plan.heights)), *plan.heights))
    for name in LAYER_NAMES:
        add("layer " + name)
        digest.update(plan.weights[name])
    add("material " + material_path)
    for grass_name, grass_type_path in grass_outputs:
        add("grass {0} {1}".format(grass_name, grass_type_path))
    return digest.hexdigest()[:HASH_LENGTH]


# ---- Engine side: reading and changing the map ----------------------------------------------------------------------


def tag_names(actor):
    return [str(tag) for tag in actor.get_editor_property("tags")]


def service_props(actors):
    """The well, the shipping bin and the seed dispensers' world (x, y) in cm."""
    found = []
    for actor in actors:
        if isinstance(actor, (unreal.FarmWell, unreal.FarmShippingBin, unreal.FarmShopDispenser)):
            location = actor.get_actor_location()
            found.append((location.x, location.y))
    return found


def grass_outputs(material):
    """The (grass name, grass type path) pairs, sorted, that the material's grass output nodes name. The hash covers them
    because each Landscape component stores its grass types when the map is saved, and the packaged game uses only those."""
    base = material.get_base_material()
    found = []
    for expression in unreal.MaterialEditingLibrary.get_material_expressions(base):
        if isinstance(expression, unreal.MaterialExpressionLandscapeGrassOutput):
            for grass in expression.get_editor_property("grass_types"):
                grass_type = grass.get_editor_property("grass_type")
                found.append((str(grass.get_editor_property("name")), grass_type.get_path_name() if grass_type else ""))
    return sorted(found)


def owned_landscape(actors):
    """The one Landscape this script owns, or None; a stop when the map holds one it doesn't own or two it does."""
    landscapes = [actor for actor in actors if isinstance(actor, unreal.LandscapeProxy)]
    owned = [actor for actor in landscapes if LANDSCAPE_TAG in tag_names(actor)]
    if len(owned) != len(landscapes):
        fail("L_Farm has a Landscape not tagged {0}; this script doesn't own it".format(LANDSCAPE_TAG))
    if len(owned) > 1:
        fail("L_Farm has {0} Landscapes tagged {1}; the script owns exactly one".format(len(owned), LANDSCAPE_TAG))
    return owned[0] if owned else None


def needs_rebuild(existing, input_tag):
    """Whether the Landscape must be made again: there is none, or it carries another input's tag."""
    return existing is None or input_tag not in tag_names(existing)


def make_layer_infos():
    library = unreal.VestigeLandscapeLibrary
    infos = []
    for name in LAYER_NAMES:
        info = library.find_or_create_layer_info(name, GROUND_FOLDER, "LI_" + name)
        if info is None:
            fail("Couldn't make the layer info LI_" + name)
        infos.append(info)
    return infos


def make_spec(plan, infos, material):
    spec = unreal.VestigeLandscapeSpec()
    spec.set_editor_property("location", unreal.Vector(*plan.corner))
    spec.set_editor_property("scale", unreal.Vector(VERTEX_SPACING_CM, VERTEX_SPACING_CM, Z_SCALE))
    spec.set_editor_property("components_x", COMPONENTS)
    spec.set_editor_property("components_y", COMPONENTS)
    spec.set_editor_property("sections_per_component", SECTIONS_PER_COMPONENT)
    spec.set_editor_property("quads_per_section", QUADS_PER_SECTION)
    spec.set_editor_property("heights", plan.heights)
    layers = []
    for name, info in zip(LAYER_NAMES, infos):
        layer = unreal.VestigeLandscapeLayerSpec()
        layer.set_editor_property("layer_info", info)
        layer.set_editor_property("weights", list(plan.weights[name]))
        layers.append(layer)
    spec.set_editor_property("layers", layers)
    spec.set_editor_property("material", material)
    return spec


def check_material_saved():
    """The ground's material must already hold its usage flags: a flag set only in memory shows in the editor and not in a package."""
    dirty = [package.get_name() for package in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()]
    if BASE_MATERIAL_PATH in dirty:
        fail("M_Landscape is changed and unsaved after the build (a usage flag?); run SetUpGroundMaterial.py and try again")


def create_landscape(infos, material, plan, input_tag):
    started = time.time()
    landscape = unreal.VestigeLandscapeLibrary.create_landscape(make_spec(plan, infos, material))
    if landscape is None:
        fail("UVestigeLandscapeLibrary couldn't make the Landscape (see LogVestigeEditor)")
    log("created the Landscape in {0:.1f} s".format(time.time() - started))
    landscape.set_editor_property("enable_nanite", ENABLE_NANITE)
    landscape.set_actor_label(LANDSCAPE_LABEL)
    landscape.set_folder_path(OUTLINER_FOLDER)
    landscape.set_editor_property("tags", [LANDSCAPE_TAG, input_tag])
    return landscape


def build():
    started = time.time()
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        fail("Can't load " + MAP_PATH)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    all_actors = list(actors.get_all_level_actors())
    facts = Layout.read_facts(all_actors)
    Layout.check_facts(facts)
    existing = owned_landscape(all_actors)
    material = unreal.EditorAssetLibrary.load_asset(MATERIAL_PATH)
    if material is None:
        fail("Can't load {0}; run SetUpGroundMaterial.py first".format(MATERIAL_PATH))
    plan = plan_landscape(facts, service_props(all_actors))
    outputs = grass_outputs(material)
    log("grass outputs: {0}".format(outputs))
    digest = plan_hash(plan, material.get_path_name(), outputs)
    input_tag = INPUT_TAG_PREFIX + digest
    log("planned {0} by {1} vertices in {2:.1f} s, hash {3}, corner {4}".format(
        VERTICES, VERTICES, time.time() - started, digest, tuple(round(value, 1) for value in plan.corner)))
    for name in LAYER_NAMES:
        log("layer {0}: {1} vertices with any weight, {2} fully".format(
            name, sum(1 for value in plan.weights[name] if value), sum(1 for value in plan.weights[name] if value == WEIGHT_TOTAL)))
    if os.environ.get(LIST_ONLY_VARIABLE):
        log("list only, nothing changed")
        return
    infos = make_layer_infos()
    if not needs_rebuild(existing, input_tag):
        log("the Landscape already has this input; unchanged")
        return
    if existing is not None:
        log("destroying the Landscape with another input")
        actors.destroy_actor(existing)
    create_landscape(infos, material, plan, input_tag)
    check_material_saved()
    for info in infos:
        unreal.EditorAssetLibrary.save_loaded_asset(info, only_if_is_dirty=True)
    unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().modify(True)
    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        fail("Can't save " + MAP_PATH)
    log("saved {0} in {1:.1f} s".format(MAP_PATH, time.time() - started))


if __name__ == "__main__":
    build()
