# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Build the fence and the dry-stone wall round the home farm in L_Farm (ART-006), headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpFarmFence.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash

Not -nullrhi: without rendering no material compiles, so the check of M_PropTextured fails.

Commit Content/Maps/L_Farm.umap, or copy it, before a run: Git can only bring back a committed version. The script makes
a copy of its own, but only the second load of step 5 shows that the map kept the fence, and by then the file is replaced.

1. Loads L_Farm and checks it: the grid is where Layout.json says, the five approved south-gate pieces are there, and there
   are 300 blockout stand-ins (HomeFarm.Full.Line*) on the first run and none later.
2. Imports the rails, the fieldstone wall and its textures with ImportProp.py's functions, and makes MI_Farm_Fieldstone.
   A file whose MD5 is the one Unreal recorded at its last import isn't imported again. A mesh without a recorded MD5 is
   reimported and saved on every run, and the log says so.
3. Traces the Landscape at every post and plans the fence from the heights: upright posts, and rails and wall pieces that
   follow the slope between them. The same map gives the same fence on every run.
4. Stops here when the map's fence is already the plan's: the map isn't changed or saved. Otherwise it deletes the
   stand-ins and the fence of the last run, and makes one actor per run of fence, tagged Vestige.FarmFence, with an
   Instanced Static Mesh component per mesh.
5. Checks every instance against the plan and every other actor against how it was, copies L_Farm.umap to a new file in
   Saved/AgentWork/fence-perimeter/ and logs its path, saves the assets and the map, then loads the map again and checks
   what was saved. If that last check fails or the editor crashes in it, put the copy back as Content/Maps/L_Farm.umap.

A failed check before the save leaves everything on disk as it was. Change the fence here, never by hand in the map.
Every line it prints starts with "SetUpFarmFence:", or with "ImportProp:" when one of that script's functions prints it.
"""

import gc
import math
import os
import random
import re
import shutil
import sys
from collections import namedtuple

import unreal

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import BuildHomeFarmBlockout as Layout  # noqa: E402
from EditorScripts import ImportHouseKit, ImportProp, Shared  # noqa: E402

MAP_PATH = Layout.MAP_PATH
MAP_FILE = os.path.join(ImportProp.PROJECT_DIR, "Content", "Maps", "L_Farm.umap")
BACKUP_FOLDER = os.path.join(ImportProp.PROJECT_DIR, "Saved", "AgentWork", "fence-perimeter")
FENCE_TAG = "Vestige.FarmFence"
OUTLINER_FOLDER = "HomeFarm/Boundary"
LABEL_PREFIX = "FarmFence_"
STAND_IN_LABEL = re.compile(r"HomeFarm\.Full\.Line[0-4]_\d+[PR]?")
STAND_IN_COUNT = 300
APPROVED_TAG = "Vestige.Art006.Fence"
APPROVED_COUNT = 5

POST = "SM_Farm_FenceBay_Terminal"
GATE_RAILS = "SM_Farm_FenceBay_Gate"
RAILS = "SM_Farm_FenceRails"
SPLIT_RAILS = "SM_Farm_FenceRails_Split"
FALLEN_RAILS = "SM_Farm_FenceRails_Fallen"
WALLS = ("SM_Farm_FieldstoneWall_A", "SM_Farm_FieldstoneWall_B")
TIMBER = "MI_Farm_WeatheredTimber"
STONE = "MI_Farm_Fieldstone"
IMPORTED_MESHES = {RAILS: TIMBER, SPLIT_RAILS: TIMBER, FALLEN_RAILS: TIMBER, WALLS[0]: STONE, WALLS[1]: STONE}
APPROVED_MESHES = (POST, GATE_RAILS)
STONE_NAME = "Fieldstone"  # the textures' folder in Art/Export and in Content

# Centimetres and degrees.
PITCH_CM = 1150.0 / 3.0  # a piece's own length, PITCH in Art/Blender/make_farm_fence.py
MAX_BAY_CM = 400.0
MAX_STRETCH = 1.07
RAIL_HEIGHT_CM = 75.5  # halfway between the lower and the upper rail
GATE_HALF_WIDTH_CM = 250.0  # from the gate's centre to a pier's centre, where the fence starts
APPROVED_BAYS = 4  # east of the gate: their posts and rails are placed, and so is the post that ends them

SEED = 6
FIRST_BREAK = 3  # the bays on either side of the gate that stay whole
BREAK_SPACING = 5  # at least this many bays from one broken bay to the next, and less than twice as many
FALLEN_TURNED = True  # a fallen rail leans to its mesh's -Y; the farm is on the +Y side of every bay, so turn it round
MAX_FALLEN_SLIDE_CM = 4.0  # a fallen rail lies on one stone of the wall under it, so it can't slide off it on a slope
MAX_LEAN_ALONG = 1.5  # small enough to keep the rails' ends inside the post
MAX_LEAN_ACROSS = 2.5
MAX_SINK_CM = 5.0

TRACE_UP_CM = 2000.0
TRACE_DOWN_CM = 2000.0
MAX_TRACES = 20
HIT_IMPACT_POINT, HIT_ACTOR = 5, 9  # in HitResult.to_tuple(), the outputs of Break Hit Result
POSITION_TOLERANCE_CM = 0.1

COMPONENT_SETTINGS = (
    ("mobility", unreal.ComponentMobility.STATIC),
    ("generate_overlap_events", False),
    ("can_ever_affect_navigation", False),
    ("hidden_in_game", False),
    ("cast_shadow", True),
)

Bay = namedtuple("Bay", "run start end")  # run is the name of its run; start and end are points of the fence line
# rotation is (roll, pitch, yaw) in degrees, as unreal.Rotator takes them; stretch is the scale along X; a turned piece
# runs from its bay's end to its start.
Piece = namedtuple("Piece", "run mesh location rotation stretch turned")


class Mismatch(Exception):
    """The map's fence isn't the plan's."""


def log(message):
    Shared.log("SetUpFarmFence", message)


def fail(message):
    Shared.fail("SetUpFarmFence", message)


# ---- Planning: plain Python, no engine calls ----------------------------------------------------------------------


def fence_line(grid):
    """The bays as (run, start, end) without heights, in one chain from the gate's west pier round the farm to its east
    pier, clockwise seen from above: the farm is on the right, a mesh's +Y. Each bay starts where the last one ended, so a
    corner is one point with one post. grid is the farm grid's location."""
    origin = Layout.property_origin(grid)
    x, y = Layout.SHEET["width"], Layout.SHEET["depth"]
    gate_x, gate_y = Layout.to_world(origin, *Layout.SHEET["landmarks"]["gate"])[:2]
    west, north, _ = Layout.to_world(origin, 0, 0)
    east, south, _ = Layout.to_world(origin, x, y)
    if gate_y != south:
        fail("The gate isn't on the farm's south edge")
    stops = ((gate_x - GATE_HALF_WIDTH_CM, south), (west, south), (west, north), (east, north), (east, south),
             (gate_x + GATE_HALF_WIDTH_CM, south))
    bays = []
    for run, start, end in zip(("SouthWest", "West", "North", "East", "SouthEast"), stops, stops[1:]):
        count = math.ceil(math.dist(start, end) / MAX_BAY_CM)
        points = [tuple(a + (b - a) * i / count for a, b in zip(start, end)) for i in range(count + 1)]
        bays += [Bay(run, a, b) for a, b in zip(points, points[1:])]
    return bays


def with_heights(bays, ground):
    """The bays with 3D points; ground(x, y) gives a height and is asked once per point."""
    starts = [bay.start + (ground(*bay.start),) for bay in bays]
    ends = starts[1:] + [bays[-1].end + (ground(*bays[-1].end),)]
    return [bay._replace(start=start, end=end) for bay, start, end in zip(bays, starts, ends)]


def direction(start, end):
    """The pitch and yaw that point a mesh's X from start to end. Unreal's positive pitch lifts X."""
    x, y, z = (b - a for a, b in zip(start, end))
    return math.degrees(math.atan2(z, math.hypot(x, y))), math.degrees(math.atan2(y, x))


def slide(start, end, height):
    """How far along the slope a piece moves so that what is at this height in it stays above its two points: tilting
    it carries the rails downhill, by 16 cm on the steepest bay, out of the upright post they end in."""
    return height * math.tan(math.radians(direction(start, end)[0]))


def piece_between(run, mesh, start, end, turned=False, height=0.0):
    """A mesh from one ground point to the next, stretched to reach."""
    if turned:
        start, end = end, start
    length = math.dist(start, end)
    stretch = length / PITCH_CM
    if stretch > MAX_STRETCH:
        fail("%s would be stretched %.3f times at %s" % (mesh, stretch, start))
    pitch, yaw = direction(start, end)
    moved = slide(start, end, height) / length
    location = tuple(a + (b - a) * moved for a, b in zip(start, end))
    return Piece(run, mesh, location, (0.0, pitch, yaw), stretch, turned)


def broken_bays(count, rng):
    """The bays with a broken upper rail, spread over the whole and clear of the gate."""
    broken = []
    bay = FIRST_BREAK + int(rng.random() * BREAK_SPACING)
    while bay < count - APPROVED_BAYS:
        broken.append(bay)
        bay += BREAK_SPACING + int(rng.random() * BREAK_SPACING)
    return broken


def plan_rails(bays, rng):
    """{bay number: rails}, for the bays that aren't placed already. Splits and falls take turns."""
    pieces = {0: piece_between(bays[0].run, GATE_RAILS, bays[0].start, bays[0].end, height=RAIL_HEIGHT_CM)}
    broken = broken_bays(len(bays), rng)
    for index in range(1, len(bays) - APPROVED_BAYS):
        run, start, end = bays[index]
        mesh = RAILS
        if index in broken:
            falls = broken.index(index) % 2 == 1 and abs(slide(start, end, RAIL_HEIGHT_CM)) <= MAX_FALLEN_SLIDE_CM
            mesh = FALLEN_RAILS if falls else SPLIT_RAILS
        turned = rng.random() < 0.5
        if mesh == FALLEN_RAILS:
            turned = FALLEN_TURNED
        pieces[index] = piece_between(run, mesh, start, end, turned, RAIL_HEIGHT_CM)
    return pieces


def plan_walls(bays, rails, rng):
    """One wall piece per bay, never the same one the same way round twice in a row. Under a fallen rail it is turned
    with the rail, whose end lies on the stone made for it."""
    pieces = []
    last = None
    for index, (run, start, end) in enumerate(bays):
        choices = [(mesh, turned) for mesh in WALLS for turned in (False, True) if (mesh, turned) != last]
        if index in rails and rails[index].mesh == FALLEN_RAILS:
            choices = [choice for choice in choices if choice[1] == rails[index].turned]
        last = choices[int(rng.random() * len(choices))]
        pieces.append(piece_between(run, last[0], start, end, last[1]))
    return pieces


def plan_posts(bays, rng):
    """One post where each bay starts: none at the gate's piers, nor where the approved section has its own."""
    pieces = []
    for run, start, end in bays[1:len(bays) - APPROVED_BAYS]:
        turned = rng.random() < 0.5
        yaw = direction(start, end)[1] + (180.0 if turned else 0.0)
        roll, pitch = ((2.0 * rng.random() - 1.0) * lean for lean in (MAX_LEAN_ACROSS, MAX_LEAN_ALONG))
        sunk = start[2] - MAX_SINK_CM * rng.random()
        pieces.append(Piece(run, POST, start[:2] + (sunk,), (roll, pitch, yaw), 1.0, turned))
    return pieces


def plan_fence(bays):
    """Every piece of the fence, from bays with heights."""
    rng = random.Random(SEED)  # only random() is used: its sequence is the same in every Python version
    rails = plan_rails(bays, rng)
    return list(rails.values()) + plan_walls(bays, rails, rng) + plan_posts(bays, rng)


def by_run_and_mesh(pieces):
    """{run: {mesh: [piece]}}"""
    runs = {}
    for piece in pieces:
        runs.setdefault(piece.run, {}).setdefault(piece.mesh, []).append(piece)
    return runs


def is_stand_in(label):
    return STAND_IN_LABEL.fullmatch(label) is not None


def changed_actors(before, after):
    """The actors that aren't as they were, or that are there only once."""
    return sorted(path for path in before.keys() | after.keys() if before.get(path) != after.get(path))


# ---- Importing ----------------------------------------------------------------------------------------------------


def is_unchanged(path, source):
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        return False
    recorded = ImportHouseKit.imported_md5(path)
    if not recorded:
        log(path + " has no recorded MD5, so it is imported again")
    return recorded == ImportHouseKit.file_md5(source)


def import_stone_textures(changed):
    folder = ImportProp.TEXTURES_FOLDER + "/" + STONE_NAME
    textures = {}
    for texture_map in ImportProp.TEXTURE_MAPS:
        name = "T_Farm_%s_%s" % (STONE_NAME, texture_map.name)
        source = os.path.join(ImportProp.EXPORT_DIR, STONE_NAME, name + ".png")
        if not os.path.isfile(source):
            fail("Can't find " + source + "; run Art/Blender/prepare_fieldstone.py first")
        if is_unchanged(folder + "/" + name, source):
            texture = Shared.load(folder + "/" + name, fail)
        else:
            texture = ImportProp.import_texture(source, folder, name, texture_map)
            changed.append(texture)
        ImportProp.check_texture(texture, texture_map)
        textures[texture_map.name] = texture
    return textures


def set_up_stone(parent, changed):
    """MI_Farm_Fieldstone with its textures. Its Tint is left alone: the colour is in the texture."""
    library = unreal.MaterialEditingLibrary
    textures = import_stone_textures(changed)
    instance = ImportProp.find_or_make_textured_instance(STONE, parent)
    different = [name for name, texture in textures.items()
                 if library.get_material_instance_texture_parameter_value(instance, name) != texture]
    for name in different:
        library.set_material_instance_texture_parameter_value(instance, name, textures[name])
    if different:
        library.update_material_instance(instance)
        changed.append(instance)
    for texture_map in ImportProp.TEXTURE_MAPS:
        ImportProp.check_instance_texture(instance, texture_map, textures[texture_map.name])
    if library.get_statistics(instance).get_editor_property("num_pixel_shader_instructions") == 0:
        fail(STONE + " doesn't compile; look for its errors in the log")
    return instance


def load_timber(parent):
    """The approved section's material. As a child of M_PropTextured it can be drawn instanced in a packaged game."""
    timber = Shared.load(ImportProp.MATERIALS_FOLDER + "/" + TIMBER, fail)
    if timber.get_editor_property("parent") != parent:
        fail(TIMBER + " isn't an instance of " + ImportProp.TEXTURED_PARENT_NAME)
    return timber


def check_runs_along_x(mesh):
    """The plan needs the pivot at one end and the piece along X; an axis swapped by the FBX would pass every other check."""
    bounds = mesh.get_bounding_box()
    if bounds.min.x < -PITCH_CM / 4 or abs(bounds.max.x - PITCH_CM) > PITCH_CM / 4:
        fail("%s reaches from X %.1f to %.1f, not from 0 to %.1f" % (mesh.get_name(), bounds.min.x, bounds.max.x, PITCH_CM))


def import_mesh(name, material, editor, changed):
    path = ImportProp.MESHES_FOLDER + "/" + name
    fbx = ImportProp.fbx_path(name)
    if ImportProp.count_collision_shapes(fbx, name):
        fail(fbx + " has UCX_ shapes; the hidden boundary boxes are the fence's collision")
    if is_unchanged(path, fbx):
        mesh = Shared.load(path, fail)
    else:
        mesh = ImportProp.import_mesh(name, fbx, has_collision=False, textured=True)
        changed += ImportProp.assign_materials(mesh, material)
        ImportProp.set_nanite(mesh, editor)
        ImportProp.set_shadows(mesh, editor, cast_shadow=True)
        changed.append(mesh)
    ImportProp.check_and_report(mesh, editor, cast_shadow=True, expected_hulls=0)
    ImportProp.check_normals(mesh, editor)
    if mesh.get_material(0) != material:
        fail("%s doesn't use %s" % (name, material.get_name()))
    check_runs_along_x(mesh)
    return mesh


def import_art(changed):
    """{mesh name: mesh} for every mesh the plan uses. Adds what needs saving to changed, a material before its meshes."""
    unreal.load_module("StaticMeshEditor")  # the subsystem isn't loaded in a commandlet until its module is
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if editor is None:
        fail("No StaticMeshEditorSubsystem")
    parent = Shared.load(ImportProp.MATERIALS_FOLDER + "/" + ImportProp.TEXTURED_PARENT_NAME, fail)
    ImportProp.check_textured_parent(parent)
    materials = {TIMBER: load_timber(parent), STONE: set_up_stone(parent, changed)}
    meshes = {name: Shared.load(ImportProp.MESHES_FOLDER + "/" + name, fail) for name in APPROVED_MESHES}
    for name, material in IMPORTED_MESHES.items():
        meshes[name] = import_mesh(name, materials[material], editor, changed)
    fallen = meshes[FALLEN_RAILS].get_bounding_box()
    if -fallen.min.y <= fallen.max.y:
        fail("%s leans to +Y, from Y %.1f to %.1f; FALLEN_TURNED expects -Y" % (FALLEN_RAILS, fallen.min.y, fallen.max.y))
    return meshes


# ---- Reading the map ----------------------------------------------------------------------------------------------


def load_level():
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        fail("Can't load " + MAP_PATH)


def level_actors():
    return list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())


def sort_actors(actors):
    """The stand-ins, the fence of the last run and everything else."""
    stand_ins, fence, others = [], [], []
    for actor in actors:
        if is_stand_in(str(actor.get_actor_label(False))):
            stand_ins.append(actor)
        elif FENCE_TAG in Layout.tag_names(actor):
            fence.append(actor)
        else:
            others.append(actor)
    return stand_ins, fence, others


def check_level(stand_ins, others):
    """Returns the farm grid's location."""
    facts = Layout.read_facts(others)
    Layout.check_facts(facts)
    if len(stand_ins) not in (0, STAND_IN_COUNT):
        fail("L_Farm has %d of the %d fence stand-ins; expected all or none" % (len(stand_ins), STAND_IN_COUNT))
    approved = sum(1 for actor in others if APPROVED_TAG in Layout.tag_names(actor))
    if approved != APPROVED_COUNT:
        fail("L_Farm has %d actors tagged %s, not %d" % (approved, APPROVED_TAG, APPROVED_COUNT))
    return facts.origin


def numbers(vector, axes="xyz"):
    return tuple(round(getattr(vector, axis), 3) for axis in axes)


def describe_component(component):
    mesh = component.get_editor_property("static_mesh") if isinstance(component, unreal.StaticMeshComponent) else None
    return (component.get_class().get_name(), mesh.get_path_name() if mesh else "",
            numbers(component.get_world_location()), numbers(component.get_world_rotation(), ("roll", "pitch", "yaw")),
            numbers(component.get_world_scale()), component.get_editor_property("hidden_in_game"),
            str(component.get_collision_profile_name()), str(component.get_collision_enabled()))


def snapshot(actors):
    """{actor path: its place, visibility, meshes and collision}, plain values only."""
    result = {}
    for actor in actors:
        # The Landscape's components are left out: the editor adds and drops its grass by itself.
        components = ([] if isinstance(actor, unreal.LandscapeProxy)
                      else actor.get_components_by_class(unreal.PrimitiveComponent))
        result[actor.get_path_name()] = (
            numbers(actor.get_actor_location()), numbers(actor.get_actor_rotation(), ("roll", "pitch", "yaw")),
            numbers(actor.get_actor_scale3d()), actor.get_editor_property("hidden"),
            sorted(describe_component(component) for component in components))
    return result


def trace_ground(x, y):
    """The Landscape's height at a point, whatever stands on it."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    passed = []
    for _ in range(MAX_TRACES):
        result = unreal.SystemLibrary.line_trace_single(
            world, unreal.Vector(x, y, TRACE_UP_CM), unreal.Vector(x, y, -TRACE_DOWN_CM),
            unreal.TraceTypeQuery.ECC_VISIBILITY, False, passed, unreal.DrawDebugTrace.NONE, True)
        hit = result[-1] if isinstance(result, tuple) else result
        if hit is None:
            break
        values = hit.to_tuple()
        if isinstance(values[HIT_ACTOR], unreal.LandscapeProxy):
            return values[HIT_IMPACT_POINT].z
        if values[HIT_ACTOR] is None:
            break
        passed.append(values[HIT_ACTOR])
    fail("No Landscape under (%.1f, %.1f)" % (x, y))


# ---- Changing the map ---------------------------------------------------------------------------------------------


def add_component(actor, name):
    """Adds an Instanced Static Mesh component to an actor in the level the way the Details panel's Add button does, so the
    map saves it."""
    component_class = unreal.InstancedStaticMeshComponent
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    before = list(actor.get_components_by_class(component_class))
    root = subsystem.k2_gather_subobject_data_for_instance(actor)[0]  # the actor itself
    # No Blueprint context: that is what makes it a component of this one actor.
    handle, reason = subsystem.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=root, new_class=component_class))
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        fail("Can't add %s: %s" % (name, reason))
    subsystem.rename_subobject(handle, name)
    added = [component for component in actor.get_components_by_class(component_class) if component not in before]
    if len(added) != 1:
        fail("Adding %s gave the actor %d components" % (name, len(added)))
    return added[0]


def add_instances(actor, mesh, pieces):
    component = add_component(actor, mesh.get_name())
    component.set_editor_property("static_mesh", mesh)
    component.set_collision_profile_name("NoCollision")
    for name, value in COMPONENT_SETTINGS:
        component.set_editor_property(name, value)
    transforms = [unreal.Transform(unreal.Vector(*piece.location), unreal.Rotator(*piece.rotation),
                                   unreal.Vector(piece.stretch, 1.0, 1.0)) for piece in pieces]
    component.add_instances(transforms, False, world_space=True)


def build_run(run, start, pieces_by_mesh, meshes):
    """One actor, standing where the run starts."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actors.spawn_actor_from_class(unreal.Actor, unreal.Vector(*start), unreal.Rotator())
    if actor is None:
        fail("Can't spawn the actor for " + run)
    actor.set_actor_label(LABEL_PREFIX + run)
    actor.set_folder_path(OUTLINER_FOLDER)
    actor.set_editor_property("tags", [FENCE_TAG])
    root = actor.get_editor_property("root_component")
    if root is None:
        fail("The editor spawned the actor for " + run + " without a scene root")
    root.set_editor_property("mobility", unreal.ComponentMobility.STATIC)  # a static component needs a static parent
    for name, pieces in pieces_by_mesh.items():
        add_instances(actor, meshes[name], pieces)


def replace_fence(old_actors, bays, pieces, meshes):
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in old_actors:
        if not actors.destroy_actor(actor):
            fail("Can't delete " + str(actor.get_actor_label(False)))
    starts = {}
    for bay in bays:
        starts.setdefault(bay.run, bay.start)
    for run, pieces_by_mesh in by_run_and_mesh(pieces).items():
        build_run(run, starts[run], pieces_by_mesh, meshes)


# ---- Checking the result ------------------------------------------------------------------------------------------


def axes(rotation):
    """The directions Unreal turns a mesh's X and Z to (FRotationMatrix)."""
    (sr, cr), (sp, cp), (sy, cy) = ((math.sin(math.radians(angle)), math.cos(math.radians(angle))) for angle in rotation)
    return (cp * cy, cp * sy, sp), (-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp)


def ends(piece):
    """Where the plan puts a piece's origin and its far point: X PITCH_CM of a rails or wall mesh, Z PITCH_CM of a post."""
    along, up = axes(piece.rotation)
    axis, length = (up, PITCH_CM) if piece.mesh == POST else (along, PITCH_CM * piece.stretch)
    return piece.location, tuple(a + b * length for a, b in zip(piece.location, axis))


def check_instance(component, index, piece):
    """Compares points, not angles, so it also proves the engine turns a piece the way the plan expects."""
    transform = component.get_instance_transform(index, True)
    if transform is None:
        raise Mismatch("%s of %s has no instance %d" % (piece.mesh, piece.run, index))
    far = unreal.Vector(0.0, 0.0, PITCH_CM) if piece.mesh == POST else unreal.Vector(PITCH_CM, 0.0, 0.0)
    for local, expected in zip((unreal.Vector(0.0, 0.0, 0.0), far), ends(piece)):
        actual = unreal.MathLibrary.transform_location(transform, local)
        if math.dist((actual.x, actual.y, actual.z), expected) > POSITION_TOLERANCE_CM:
            raise Mismatch("%s of %s, instance %d, reaches %s, not %s" % (piece.mesh, piece.run, index, actual, expected))


def check_component(component, pieces):
    mesh = component.get_editor_property("static_mesh")
    name = pieces[0].mesh
    if mesh is None or mesh.get_name() != name:
        raise Mismatch("A component of %s doesn't draw %s" % (pieces[0].run, name))
    if component.get_instance_count() != len(pieces):
        raise Mismatch("%s of %s has %d instances, not %d" % (
            name, pieces[0].run, component.get_instance_count(), len(pieces)))
    if component.get_collision_enabled() != unreal.CollisionEnabled.NO_COLLISION:
        raise Mismatch("%s of %s has collision" % (name, pieces[0].run))
    for setting, value in COMPONENT_SETTINGS:
        if component.get_editor_property(setting) != value:
            raise Mismatch("%s of %s should have %s %s" % (name, pieces[0].run, setting, value))
    for index, piece in enumerate(pieces):
        check_instance(component, index, piece)


def check_fence(fence, pieces):
    """Raises Mismatch unless the map's fence is the plan's, instance by instance."""
    planned = by_run_and_mesh(pieces)
    actors = {str(actor.get_actor_label(False)): actor for actor in fence}
    if len(fence) != len(planned) or set(actors) != {LABEL_PREFIX + run for run in planned}:
        raise Mismatch("The fence's actors are " + ", ".join(sorted(actors)))
    for run, pieces_by_mesh in planned.items():
        actor = actors[LABEL_PREFIX + run]
        if actor.get_editor_property("hidden"):
            raise Mismatch(run + " is hidden in game")
        components = {}
        for component in actor.get_components_by_class(unreal.InstancedStaticMeshComponent):
            mesh = component.get_editor_property("static_mesh")
            components.setdefault(mesh.get_name() if mesh else "", []).append(component)
        drawn = sorted(name for name, found in components.items() for _ in found)
        if drawn != sorted(pieces_by_mesh):
            raise Mismatch("%s draws %s, not %s" % (run, drawn, sorted(pieces_by_mesh)))
        for name, wanted in pieces_by_mesh.items():
            check_component(components[name][0], wanted)


def fence_difference(fence, pieces):
    """The first thing in the map's fence that isn't as planned, or None."""
    try:
        check_fence(fence, pieces)
    except Mismatch as difference:
        return str(difference)
    return None


def check_map(pieces, before=None):
    """Checks the loaded map: the fence as planned, no stand-in left and, given a snapshot, everything else as it was."""
    stand_ins, fence, others = sort_actors(level_actors())
    if stand_ins:
        fail("%d stand-ins are left" % len(stand_ins))
    difference = fence_difference(fence, pieces)
    if difference is not None:
        fail(difference)
    if before is not None:
        changed = changed_actors(before, snapshot(others))
        if changed:
            fail("Actors that aren't the fence's changed: " + ", ".join(changed))


def save_assets(changed):
    for asset in changed:
        Shared.save(asset, log, fail)


def back_up_map():
    """Copies the map as it is on disk to a new file, and returns the copy's path."""
    os.makedirs(BACKUP_FOLDER, exist_ok=True)
    number = 1
    while os.path.exists(os.path.join(BACKUP_FOLDER, "L_Farm-before-%d.umap" % number)):
        number += 1
    backup = os.path.join(BACKUP_FOLDER, "L_Farm-before-%d.umap" % number)
    shutil.copy2(MAP_FILE, backup)
    log("copied the map from before this run to " + backup)
    return backup


def rebuild():
    """Everything up to the save. Returns the plan, or None when the map's fence was the plan's already."""
    stand_ins, old_fence, others = sort_actors(level_actors())
    grid = check_level(stand_ins, others)
    changed = []
    meshes = import_art(changed)
    bays = with_heights(fence_line(grid), trace_ground)
    pieces = plan_fence(bays)
    for run, pieces_by_mesh in by_run_and_mesh(pieces).items():
        log("plan: %s, %s" % (run, ", ".join("%d of %s" % (len(found), name) for name, found in pieces_by_mesh.items())))
    difference = "there are stand-ins" if stand_ins else fence_difference(old_fence, pieces)
    if difference is None:
        save_assets(changed)
        return None
    log("building the fence: " + difference)
    before = snapshot(others)
    replace_fence(stand_ins + old_fence, bays, pieces, meshes)
    check_map(pieces, before)
    log("deleted %d stand-ins and %d actors of the last run; %d other actors are unchanged" % (
        len(stand_ins), len(old_fence), len(others)))
    # A failed check above leaves everything unsaved, and the headless editor exits without saving it.
    backup = back_up_map()
    save_assets(changed)
    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        fail("Can't save " + MAP_PATH)
    log("saved %s. If anything fails from here on, copy %s over %s" % (MAP_PATH, backup, MAP_FILE))
    return pieces


def main():
    load_level()
    pieces = rebuild()
    if pieces is None:
        log("done: the fence is already as planned, so the map isn't saved")
        return
    gc.collect()  # a Python reference to an actor would keep the old map in memory
    load_level()
    check_map(pieces)
    log("done: %d instances, checked again in the saved map" % len(pieces))


if __name__ == "__main__":
    main()
