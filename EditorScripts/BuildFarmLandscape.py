# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Build the farm's ground in L_Farm as a Landscape (Docs/Systems/30-Landscape.md), headless, with the editor closed and
VestigeEditor built. The saved farm placements must match Layout.json.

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
3. Plans the ground in property metres. Grades the northwest woodland and quarry, paints the paths
   from Layout.json and checks the slope against MAX_SLOPE_DEGREES.
4. Hashes everything that decides the Landscape. When the map's Landscape carries HomeFarm.LandscapeInput.<same hash> it
   changes nothing. Otherwise it destroys the owned Landscape, makes a new one through the library, turns Nanite on, tags
   and labels it, and saves the layer infos and the map.

Use Layout.json for placements and paths. Never sculpt or paint the generated Landscape by hand.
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
# Lower the middle of the approved valley view without grading the cottage or fence.
VALLEY_DEPTH_M = 0.30
VALLEY_HALF_LENGTH_M = 13.0
VALLEY_HALF_WIDTH_M = 4.0
VALLEY_START, VALLEY_END = Layout.SHEET["valley"]
VALLEY_CENTER = tuple((start + end) / 2 for start, end in zip(VALLEY_START, VALLEY_END))
VALLEY_LENGTH_M = math.dist(VALLEY_START, VALLEY_END)
VALLEY_DIRECTION = tuple((end - start) / VALLEY_LENGTH_M for start, end in zip(VALLEY_START, VALLEY_END))

# The paint layers, in the order of the material's layer blend. The first is the base that takes the rest.
LAYER_DUST, LAYER_DEAD_GRASS, LAYER_PATH_DIRT, LAYER_RUBBLE = "Dust", "DeadGrass", "PathDirt", "Rubble"
LAYER_NAMES = (LAYER_DUST, LAYER_DEAD_GRASS, LAYER_PATH_DIRT, LAYER_RUBBLE)
WEIGHT_TOTAL = 255
# Keep the original survey registration so the noise and Nanite data stay aligned.
GRID_VERTEX = (234, 263)
GRASS_SEED = 220
GRASS_WAVELENGTH_M = 7
PATH_EDGE_VARIATION = 0.6
# An uneven shelf of loose stone behind the barn, in property metres.
QUARRY_SHELF_CENTER = (95.0, 9.0)
QUARRY_SHELF_RADII_M = (16.0, 10.0)
QUARRY_SHELF_RUBBLE = 0.74
GATE_WORN_RADIUS_M = 7.0
GATE_GRASS_REDUCTION = 0.65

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
    """World cm. The grid is a fixed vertex of the approved Landscape."""
    return Layout.to_world(origin, -GRID_VERTEX[0], -GRID_VERTEX[1])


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


def valley_relief_m(x, y):
    """The middle of the northwest sightline, feathered into the woodland slope."""
    dx, dy = x - VALLEY_CENTER[0], y - VALLEY_CENTER[1]
    if abs(dx) >= VALLEY_HALF_LENGTH_M or abs(dy) >= VALLEY_HALF_LENGTH_M:
        return 0.0
    along_x, along_y = VALLEY_DIRECTION
    along = (dx * along_x + dy * along_y) / VALLEY_HALF_LENGTH_M
    across = (dx * along_y - dy * along_x) / VALLEY_HALF_WIDTH_M
    return -VALLEY_DEPTH_M * (1 - smoothstep(0, 1, math.hypot(along, across)))


def grade_m(x, y):
    """Continuous relief in property metres. Keep the starter plot and cottage flat."""
    woodland = -3.5 * smoothstep(0, 25, 28 - x) * smoothstep(0, 40, 40 - y)
    woodland += valley_relief_m(x, y)
    quarry = 1.8 * smoothstep(0, 16, 44 - y) * smoothstep(54, 75, x)
    quarry += 0.8 * smoothstep(0, 14, 13 - y) * smoothstep(66, 86, x)
    ridge = 1.1 * smoothstep(0, 18, x - 100) * smoothstep(0, 26, 47 - y)
    fade = smoothstep(-64, -12, x) * smoothstep(-85, -20, y) * (1 - smoothstep(122, 210, x))
    return (woodland + quarry + ridge) * fade


def heights_plan(axis_x, axis_y):
    """The heights as ints: graded within the farm, rolls beyond, ground level at the border."""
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
            relief = grade_m(axis_x[i], axis_y[j]) * 100 * HEIGHT_UNITS_PER_CM
            heights.append(LEVEL_HEIGHT + round(offset) + round(relief))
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


def quantise(fractions):
    """Four fractions adding to 1 as ints adding to exactly 255, by largest remainder; a zero stays zero."""
    scaled = [fraction * WEIGHT_TOTAL for fraction in fractions]
    whole = [int(value) for value in scaled]
    remainder = WEIGHT_TOTAL - sum(whole)
    order = sorted(range(len(scaled)), key=lambda index: (scaled[index] - whole[index], scaled[index]), reverse=True)
    for index in order[:remainder]:
        whole[index] += 1
    return whole


def path_samples(paths):
    """The lane already contains sampled curves. Fill longer straight segments every half metre."""
    for path in paths:
        radius = path["width"] / 2
        points = path["points"]
        for a, b in zip(points, points[1:]):
            length = math.dist(a, b)
            count = 1 if length <= 1 else math.ceil(length * 2)
            for i in range(count):
                t = i / count
                yield a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, radius, path["strength"]
        yield *points[-1], radius, path["strength"]


def path_weights(paths, noise, corner):
    """Vary the feather while keeping each path's core strength and full extent."""
    weights = {}
    left, top = corner
    right, bottom = left + VERTICES, top + VERTICES
    for px, py, radius, strength in path_samples(paths):
        reach = math.ceil(radius + 0.72)
        x0, y0 = round(px) - reach, round(py) - reach
        x1, y1 = round(px) + reach + 1, round(py) + reach + 1
        for x in range(max(left, x0), min(right, x1)):
            for y in range(max(top, y0), min(bottom, y1)):
                coverage = 1 - smoothstep(radius - 0.42, radius + 0.72, math.hypot(x - px, y - py))
                index = (y - top) * VERTICES + x - left
                variation = PATH_EDGE_VARIATION * (2 * noise[index] - 1)
                coverage += variation * coverage * (1 - coverage)
                weights[x, y] = max(weights.get((x, y), 0), strength * coverage)
    return weights


def cleared_ground():
    """Bare aprons around the rotated cottage, other buildings, plots and spring."""
    for key, margin_x, margin_y in (("cottage", 7, 7), ("greenhouse", 5, 4), ("barn", 8, 7)):
        x, y = Layout.SHEET["buildings"][key]["center"]
        yield Rect(x - margin_x, x + margin_x, y - margin_y, y + margin_y)
    for key in ("starter", "extension", "east"):
        x, y, width, depth = Layout.SHEET["fields"][key]
        yield Rect(x - 2, x + width + 2, y - 2, y + depth + (1 if key == "extension" else 2))
    x, y = Layout.SHEET["landmarks"]["spring"]
    yield Rect(x - 3, x + 3, y - 2, y + 3)


def quarry_shelf_rubble(x, y, noise):
    """Feather the loose stone into the surrounding slope, using the existing ground variation."""
    dx = (x - QUARRY_SHELF_CENTER[0]) / QUARRY_SHELF_RADII_M[0]
    dy = (y - QUARRY_SHELF_CENTER[1]) / QUARRY_SHELF_RADII_M[1]
    coverage = 1 - smoothstep(0.35, 1.0, math.hypot(dx, dy))
    return QUARRY_SHELF_RUBBLE * coverage * (0.65 + 0.35 * noise)


def weights_plan(axis_x, axis_y):
    noise = lattice_noise(GRASS_SEED, GRASS_WAVELENGTH_M, VERTICES)
    paths = path_weights(Layout.SHEET["paths"], noise, (axis_x[0], axis_y[0]))
    clear = {(x, y) for pad in cleared_ground()
             for x in range(math.ceil(pad.x0), math.floor(pad.x1) + 1)
             for y in range(math.ceil(pad.y0), math.floor(pad.y1) + 1)}
    pear_x, pear_y = Layout.SHEET["landmarks"]["pear"]
    gate = Layout.SHEET["landmarks"]["gate"]
    planes = {key: bytearray(VERTICES * VERTICES) for key in LAYER_NAMES}
    for j, y in enumerate(axis_y):
        for i, x in enumerate(axis_x):
            index = j * VERTICES + i
            path = paths.get((x, y), 0)
            variation = noise[index]
            grass = 0.82 * smoothstep(0.23, 0.72, variation)
            rubble = 0.75 * smoothstep(0.56, 0.9, variation) * smoothstep(20, 50, math.hypot(x - 56, y - 45))
            rubble = max(rubble, quarry_shelf_rubble(x, y, variation))
            if (x, y) in clear:
                grass = rubble = 0
            if math.hypot(x - pear_x, y - pear_y) < 3.5:
                grass *= 0.1
            worn = 1 - smoothstep(0, GATE_WORN_RADIUS_M, math.dist((x, y), gate))
            grass *= 1 - GATE_GRASS_REDUCTION * worn
            rest = 1 - path
            fine = rest * (1 - rubble)
            values = quantise([fine * (1 - grass), fine * grass, path, rest * rubble])
            for name, value in zip(LAYER_NAMES, values):
                planes[name][index] = value
    return {name: bytes(plane) for name, plane in planes.items()}


def plan_landscape(facts):
    corner = corner_cm(facts.origin)
    grid_i, grid_j = grid_vertex(facts.origin, corner)
    axis_x = [index - grid_i + Layout.STARTER_X for index in range(VERTICES)]
    axis_y = [index - grid_j + Layout.STARTER_Y for index in range(VERTICES)]
    heights = heights_plan(axis_x, axis_y)
    slope = steepest_slope_degrees(heights, VERTICES)
    if slope > MAX_SLOPE_DEGREES:
        fail("the planned ground has a slope of {0:.1f} degrees; the limit is {1}".format(slope, MAX_SLOPE_DEGREES))
    return Plan(corner, heights, weights_plan(axis_x, axis_y))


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
    facts = Layout.validate(all_actors)
    existing = owned_landscape(all_actors)
    material = unreal.EditorAssetLibrary.load_asset(MATERIAL_PATH)
    if material is None:
        fail("Can't load {0}; run SetUpGroundMaterial.py first".format(MATERIAL_PATH))
    plan = plan_landscape(facts)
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
