# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the farm's fence (EditorScripts/SetUpFarmFence.py): the plan, what it deletes, when it saves."""

import importlib.util
import math
import re
import sys
import tempfile
import types
import unittest
from collections import Counter, namedtuple
from pathlib import Path
from unittest import mock


PROJECT_DIR = Path(__file__).resolve().parents[2]
SCRIPT_PATH = PROJECT_DIR / "EditorScripts" / "SetUpFarmFence.py"
ORIGIN = (180.0, 60.0, -0.5)
POST_HALF_WIDTH_CM = 12.2  # near the upper rail (add_post in Art/Blender/make_farm_fence.py)
RAIL_START_CM, RAIL_END_CM = 5.5, 1150.0 / 3.0 - 4.5  # how deep a rail's ends sit in the posts
RAIL_HEIGHTS_CM = (63.0, 88.0)

Vector = namedtuple("Vector", "x y z")
Rotator = namedtuple("Rotator", "roll pitch yaw", defaults=(0.0, 0.0, 0.0))
Transform = namedtuple("Transform", "location rotation scale")


def turn(rotation, point):
    """Rotates a point as Unreal does, by FRotator::Quaternion's formula: not the matrix the script uses."""
    (sr, cr), (sp, cp), (sy, cy) = ((math.sin(math.radians(a) / 2), math.cos(math.radians(a) / 2)) for a in rotation)
    q = (cr * sp * sy - sr * cp * cy, -cr * sp * cy - sr * cp * sy, cr * cp * sy - sr * sp * cy)
    w = cr * cp * cy + sr * sp * sy

    def cross(a, b):
        return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])

    once = cross(q, point)
    twice = cross(q, once)
    return tuple(p + 2 * (w * a + b) for p, a, b in zip(point, once, twice))


def transform_location(transform, point):
    scaled = tuple(p * s for p, s in zip(point, transform.scale))
    return Vector(*(a + b for a, b in zip(transform.location, turn(transform.rotation, scaled))))


class Component:
    """An Instanced Static Mesh component, or a plain mesh component when it has no instances."""

    def __init__(self, mesh=None):
        self.values = {"static_mesh": mesh, "hidden_in_game": False, "mobility": "movable",
                       "generate_overlap_events": True, "can_ever_affect_navigation": True, "cast_shadow": True}
        self.profile = "BlockAll"
        self.instances = []

    get_editor_property = property(lambda self: self.values.__getitem__)
    set_editor_property = property(lambda self: self.values.__setitem__)
    get_class = lambda self: types.SimpleNamespace(get_name=lambda: type(self).__name__)
    get_world_location = lambda self: Vector(0, 0, 0)
    get_world_rotation = lambda self: Rotator()
    get_world_scale = lambda self: Vector(1, 1, 1)
    get_collision_profile_name = lambda self: self.profile
    get_collision_enabled = lambda self: "none" if self.profile == "NoCollision" else "all"
    get_instance_count = lambda self: len(self.instances)

    def set_collision_profile_name(self, name):
        self.profile = name

    def add_instances(self, transforms, return_indices, world_space=False):
        assert world_space
        self.instances += transforms

    def get_instance_transform(self, index, world_space=False):
        return self.instances[index] if world_space and index < len(self.instances) else None


class InstancedComponent(Component):
    pass


class Actor:
    def __init__(self, label, location=(0, 0, 0), tags=(), components=()):
        self.label, self.location, self.components = label, Vector(*location), list(components)
        self.values = {"tags": list(tags), "hidden": False, "root_component": Component()}

    get_editor_property = property(lambda self: self.values.__getitem__)
    set_editor_property = property(lambda self: self.values.__setitem__)
    get_actor_label = lambda self, create: self.label
    get_path_name = lambda self: "L_Farm." + self.label
    get_actor_location = lambda self: self.location
    get_actor_rotation = lambda self: Rotator()
    get_actor_scale3d = lambda self: Vector(1, 1, 1)
    set_folder_path = lambda self, path: None

    def set_actor_label(self, label):
        self.label = label

    def get_components_by_class(self, component_class):
        return [component for component in self.components if isinstance(component, component_class)]


class FarmGrid(Actor):
    pass


class FarmWell(Actor):
    pass


class Landscape(Actor):
    pass


class Level:
    """The map: its actors, what was saved, and the subsystem calls the script changes it with."""

    def __init__(self, actors):
        self.actors = actors
        self.saves = 0

    get_all_level_actors = lambda self: list(self.actors)

    def destroy_actor(self, actor):
        self.actors.remove(actor)
        return True

    def spawn_actor_from_class(self, actor_class, location, rotation):
        self.actors.append(Actor("Actor", location))
        return self.actors[-1]

    def save(self):
        self.saves += 1
        return True


def load_script(unreal):
    """The script against a stand-in unreal module; returns it and what undoes that."""
    modules = mock.patch.dict(sys.modules, {"unreal": unreal})
    modules.start()
    # A package an earlier test imported would hand the script modules bound to that test's stand-in.
    for name in [name for name in sys.modules if name.split(".")[0] == "EditorScripts"]:
        del sys.modules[name]
    path = mock.patch.object(sys, "path", list(sys.path))
    path.start()
    spec = importlib.util.spec_from_file_location("set_up_farm_fence_under_test", SCRIPT_PATH)
    script = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(script)
    return script, (path.stop, modules.stop)


class FarmFenceTests(unittest.TestCase):
    def setUp(self):
        self.unreal = mock.MagicMock()
        self.unreal.Paths.convert_relative_path_to_full.return_value = str(PROJECT_DIR)
        for name, value in (("Vector", Vector), ("Rotator", Rotator), ("Transform", Transform), ("Actor", Actor),
                            ("FarmGrid", FarmGrid), ("FarmWell", FarmWell), ("LandscapeProxy", Landscape),
                            ("PrimitiveComponent", Component), ("StaticMeshComponent", Component),
                            ("InstancedStaticMeshComponent", InstancedComponent)):
            setattr(self.unreal, name, value)
        self.unreal.ComponentMobility.STATIC = "static"
        self.unreal.CollisionEnabled.NO_COLLISION = "none"
        self.unreal.MathLibrary.transform_location.side_effect = transform_location
        # Only the names the real editor has: EditorScripts/Tests/editor_landscape_library.py traces with this one.
        self.unreal.TraceTypeQuery = types.SimpleNamespace(ECC_VISIBILITY="visibility")
        self.fence, undo = load_script(self.unreal)
        for stop in undo[::-1]:
            self.addCleanup(stop)
        from EditorScripts import BuildFarmLandscape  # The heights the Landscape was made from.
        self.ground = lambda x, y: BuildFarmLandscape.grade_m((x + 3620.0) / 100, (y + 5040.0) / 100) * 100 + ORIGIN[2]
        self.bays = self.fence.with_heights(self.fence.fence_line(ORIGIN), self.ground)
        self.pieces = self.fence.plan_fence(self.bays)
        count = len(self.bays)
        self.rails = [None] * count
        for index, piece in self.fence.plan_rails(self.bays, self.fence.random.Random(self.fence.SEED)).items():
            self.rails[index] = piece
        self.assertEqual([piece for piece in self.rails if piece], self.pieces[:count - self.fence.APPROVED_BAYS])
        self.walls = [piece for piece in self.pieces if piece.mesh in self.fence.WALLS]
        self.posts = [piece for piece in self.pieces if piece.mesh == self.fence.POST]

    def point(self, piece, x=0.0, z=0.0):
        """Where a point of the piece's mesh ends up, by Unreal's own rotation."""
        return transform_location(Transform(piece.location, piece.rotation, (piece.stretch, 1.0, 1.0)), (x, 0.0, z))

    def assert_close(self, actual, expected, tolerance=0.01):
        self.assertLess(math.dist(actual, expected), tolerance, "%s is not %s" % (actual, expected))

    # The fence line.
    def test_the_fence_line_is_the_blockouts(self):
        self.assertEqual(Counter(bay.run for bay in self.bays),
                         {"SouthWest": 15, "West": 20, "North": 30, "East": 20, "SouthEast": 15})
        corners = [bay.start[:2] for last, bay in zip(self.bays, self.bays[1:]) if last.run != bay.run]
        for actual, expected in zip(corners, ((-3620, 2960), (-3620, -5040), (8380, -5040), (8380, 2960)), strict=True):
            self.assert_close(actual, expected)
        self.assert_close(self.bays[0].start[:2], (2130, 2960))
        self.assert_close(self.bays[-1].end[:2], (2630, 2960))

    def test_every_bay_starts_where_the_last_one_ended(self):
        for last, bay in zip(self.bays, self.bays[1:]):
            self.assertEqual(last.end, bay.start)

    def test_a_height_is_asked_once_per_point(self):
        ground = mock.Mock(return_value=0.0)
        self.fence.with_heights(self.fence.fence_line(ORIGIN), ground)
        self.assertEqual(ground.call_count, len(self.bays) + 1)

    # Unreal's rotation.
    def test_pitch_and_yaw_point_a_mesh_from_start_to_end(self):
        for end in ((400, 0, 80), (400, 0, -80), (-400, 0, 80), (0, 400, 80), (0, -400, -80), (300, -200, 50)):
            for turned in (False, True):
                piece = self.fence.piece_between("Run", "Mesh", (0, 0, 0), end, turned)
                first, last = (end, (0, 0, 0)) if turned else ((0, 0, 0), end)
                self.assert_close(self.point(piece), first)
                self.assert_close(self.point(piece, self.fence.PITCH_CM), last)

    def test_the_scripts_axes_are_unreals(self):
        for rotation in ((0, 12, 90), (2.5, -1.5, 180), (-2, 1, -90), (30, 40, 50)):
            for axis, local in zip(self.fence.axes(rotation), ((1, 0, 0), (0, 0, 1))):
                self.assert_close(turn(rotation, local), axis, 1e-9)

    # Where pieces land.
    def test_wall_pieces_reach_from_post_point_to_post_point(self):
        self.assertEqual(len(self.walls), 100)
        for wall, bay in zip(self.walls, self.bays):
            first, last = (bay.end, bay.start) if wall.turned else (bay.start, bay.end)
            self.assert_close(self.point(wall), first)
            self.assert_close(self.point(wall, self.fence.PITCH_CM), last)

    def test_rails_reach_from_above_one_post_point_to_above_the_next(self):
        """At the rails' own height: their mesh hangs above the ground, so its foot slides along the slope."""
        height = self.fence.RAIL_HEIGHT_CM
        for rails, bay in zip(self.rails, self.bays):
            if rails is None:
                continue
            first, last = (bay.end, bay.start) if rails.turned else (bay.start, bay.end)
            for x, target in ((0.0, first), (self.fence.PITCH_CM, last)):
                reached = self.point(rails, x, height)
                self.assert_close(reached[:2], target[:2])
                self.assertAlmostEqual(reached[2] - target[2], height, delta=2.0)

    def test_every_rail_ends_inside_the_leaning_posts(self):
        posts = {tuple(round(value, 1) for value in post.location[:2]): post for post in self.posts}
        for rails, bay in zip(self.rails, self.bays):
            if rails is None or rails.mesh == self.fence.GATE_RAILS:
                continue
            run = [(b - a) / math.dist(bay.start[:2], bay.end[:2]) for a, b in zip(bay.start[:2], bay.end[:2])]
            for height in RAIL_HEIGHTS_CM:
                for x, target in ((RAIL_START_CM, rails.turned), (RAIL_END_CM, not rails.turned)):
                    corner = (bay.end if target else bay.start)[:2]
                    post = posts.get(tuple(round(value, 1) for value in corner))
                    center = self.point(post, z=height) if post else corner  # The approved section's own post is upright.
                    offset = [a - b for a, b in zip(self.point(rails, x, height), center)]
                    along = abs(offset[0] * run[0] + offset[1] * run[1])
                    self.assertLess(along, POST_HALF_WIDTH_CM, (rails, height))

    def test_no_piece_is_stretched_too_far(self):
        for piece in self.pieces:
            self.assertTrue(0.999 < piece.stretch <= self.fence.MAX_STRETCH, piece)
        with self.assertRaises(RuntimeError):
            self.fence.piece_between("Run", "Mesh", (0, 0, 0), (400, 0, 200))

    # Posts.
    def test_one_post_per_point_and_none_where_one_stands(self):
        spots = Counter(tuple(round(value, 1) for value in post.location[:2]) for post in self.posts)
        expected = {tuple(round(value, 1) for value in bay.start[:2]) for bay in self.bays[1:96]}
        self.assertEqual(set(spots), expected)
        self.assertEqual(set(spots.values()), {1})
        for corner in ((-3620.0, 2960.0), (-3620.0, -5040.0), (8380.0, -5040.0), (8380.0, 2960.0)):
            self.assertIn(corner, spots)
        for x in (2130.0, 2630.0, 3013.3, 3396.7, 3780.0, 4163.3):  # The two piers and the approved section's posts.
            self.assertNotIn((x, 2960.0), spots)

    def test_posts_stand_upright_whatever_the_slope(self):
        for post, bay in zip(self.posts, self.bays[1:]):
            foot, top = self.point(post), self.point(post, z=100.0)
            self.assertLessEqual(math.degrees(math.acos((top[2] - foot[2]) / 100.0)), 3.0)
            self.assertTrue(0.0 <= bay.start[2] - foot[2] <= 5.0)

    # The gate and the broken bays.
    def test_the_gate_piece_starts_at_the_west_pier_and_runs_west(self):
        gate = [index for index, rails in enumerate(self.rails) if rails and rails.mesh == self.fence.GATE_RAILS]
        self.assertEqual(gate, [0])
        self.assert_close(self.point(self.rails[0])[:2], (2130, 2960))
        self.assertAlmostEqual(abs(self.rails[0].rotation[2]), 180.0)
        self.assertAlmostEqual(self.rails[0].stretch, 1.0, places=4)

    def test_the_approved_section_gets_a_wall_and_nothing_else(self):
        self.assertEqual([index for index, rails in enumerate(self.rails) if rails is None], [96, 97, 98, 99])

    def test_broken_bays_are_few_apart_and_clear_of_the_gate(self):
        for seed in range(200):
            broken = self.fence.broken_bays(100, self.fence.random.Random(seed))
            self.assertTrue(broken)
            self.assertLessEqual(len(broken), 100 / 5)
            self.assertTrue(all(b - a >= 2 for a, b in zip(broken, broken[1:])))
            self.assertTrue(3 <= broken[0] and broken[-1] < 96)
        used = {rails.mesh for rails in self.rails if rails}
        self.assertTrue({self.fence.SPLIT_RAILS, self.fence.FALLEN_RAILS} <= used)

    def test_every_fallen_rail_leans_into_the_farm(self):
        """The mesh leans to -Y in Unreal, as Blender's +Y becomes on import."""
        center = (2380.0, -1040.0)
        fallen = [rails for rails in self.rails if rails and rails.mesh == self.fence.FALLEN_RAILS]
        self.assertTrue(fallen)
        with mock.patch.object(self.fence, "MAX_FALLEN_SLIDE_CM", 1000.0):  # Any run, whatever the seed picks.
            for seed in range(20):
                rails = self.fence.plan_rails(self.bays, self.fence.random.Random(seed))
                fallen += [piece for piece in rails.values() if piece.mesh == self.fence.FALLEN_RAILS]
        self.assertEqual({rails.run for rails in fallen}, {bay.run for bay in self.bays})
        for rails in fallen:
            lean = turn(rails.rotation, (0.0, -1.0, 0.0))
            middle = self.point(rails, self.fence.PITCH_CM / 2)
            inward = [target - at for target, at in zip(center, middle)]
            across = max(range(2), key=lambda axis: abs(lean[axis]))  # The runs follow the map's axes.
            self.assertGreater(lean[across] * inward[across], 0.0, rails)

    def test_a_fallen_rail_lies_on_the_stone_made_for_it(self):
        for rails, wall in zip(self.rails, self.walls):
            if rails and rails.mesh == self.fence.FALLEN_RAILS:
                self.assertEqual(rails.turned, wall.turned)
                self.assertLess(math.dist(rails.location, wall.location), 5.0)

    def test_no_two_wall_pieces_in_a_row_are_the_same(self):
        looks = [(wall.mesh, wall.turned) for wall in self.walls]
        self.assertEqual(len(set(looks)), 4)
        self.assertTrue(all(a != b for a, b in zip(looks, looks[1:])))

    def test_the_plan_is_the_same_every_time(self):
        self.assertEqual(self.fence.plan_fence(self.bays), self.pieces)

    def test_the_pitch_is_the_blender_scripts(self):
        source = (PROJECT_DIR / "Art" / "Blender" / "make_farm_fence.py").read_text(encoding="utf-8")
        self.assertAlmostEqual(eval(re.search(r"^PITCH = ([\d./ ]+)$", source, re.MULTILINE)[1]) * 100, self.fence.PITCH_CM)

    # The map.
    def test_only_the_stand_ins_labels_match(self):
        for label in ("HomeFarm.Full.Line0_1", "HomeFarm.Full.Line4_15P", "HomeFarm.Full.Line2_20R"):
            self.assertTrue(self.fence.is_stand_in(label), label)
        for label in ("HomeFarm.Full.Line5_1", "HomeFarm.Full.Line0_1X", "HomeFarm.Full.Line0_1P2", "HomeFarm.Full.Pier0",
                      "HomeFarm.Full.GateLeaf0_0", "HomeFarm.Boundary.North", "XHomeFarm.Full.Line0_1",
                      "HomeFarm_Full_Line0_1", "HomeFarm.Full.Line0_1\n"):
            self.assertFalse(self.fence.is_stand_in(label), label)

    def level(self, stand_ins=300):
        """L_Farm with everything the script looks at; the engine calls the script makes work on it."""
        grid, well = FarmGrid("Grid", ORIGIN), FarmWell("Well", (280, -740, 0))
        grid.values.update(tile_size=100, width=8, height=8)
        well.values.update(grid.values)
        actors = [grid, well, Landscape("Landscape"), Actor("HomeFarm.Full.Pier0", components=[Component()])]
        actors += [Actor("Approved%d" % i, tags=["Vestige.Art006.Fence"], components=[Component()]) for i in range(5)]
        actors += [Actor("HomeFarm.Full.Line%d_%d%s" % (i % 5, i // 15 + 1, ("", "P", "R")[i % 3]))
                   for i in range(stand_ins)]
        level = Level(actors)
        subsystem = mock.MagicMock()
        subsystem.get_all_level_actors.side_effect = level.get_all_level_actors
        subsystem.destroy_actor.side_effect = level.destroy_actor
        subsystem.spawn_actor_from_class.side_effect = level.spawn_actor_from_class
        self.unreal.get_editor_subsystem.return_value = subsystem
        self.unreal.EditorLoadingAndSavingUtils.save_current_level.side_effect = level.save

        def add_component(actor, name):
            actor.components.append(InstancedComponent())
            return actor.components[-1]

        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.map_file = Path(folder.name) / "L_Farm.umap"
        self.map_file.write_text("the map before")
        self.backups = Path(folder.name) / "Backups"
        meshes = {}
        for name in (*self.fence.IMPORTED_MESHES, *self.fence.APPROVED_MESHES):
            meshes[name] = mock.MagicMock()
            meshes[name].get_name.return_value = name
        self.saved_assets = []
        for target, name, value in (
                (self.fence, "add_component", add_component), (self.fence, "trace_ground", self.ground),
                (self.fence, "MAP_FILE", str(self.map_file)), (self.fence, "BACKUP_FOLDER", str(self.backups)),
                (self.fence, "import_art", lambda changed: changed.append("art") or meshes),
                (self.fence.Shared, "save", lambda asset, *_: self.saved_assets.append(asset))):
            patch = mock.patch.object(target, name, value)
            patch.start()
            self.addCleanup(patch.stop)
        return level

    def fence_actors(self, level):
        return [actor for actor in level.actors if self.fence.FENCE_TAG in actor.values["tags"]]

    def test_a_run_replaces_only_the_stand_ins(self):
        level = self.level()
        kept = [actor for actor in level.actors if not self.fence.is_stand_in(actor.label)]
        self.fence.main()
        runs = self.fence_actors(level)
        self.assertEqual(level.actors, kept + runs)
        self.assertEqual([actor.label for actor in runs],
                         ["FarmFence_" + run for run in ("SouthWest", "West", "North", "East", "SouthEast")])
        self.assertEqual(sum(len(c.instances) for actor in runs for c in actor.components), len(self.pieces))
        self.assertEqual((level.saves, self.saved_assets), (1, ["art"]))

    def test_a_rerun_leaves_a_fence_as_planned_alone(self):
        level = self.level()
        self.fence.main()
        actors = list(level.actors)
        self.fence.main()
        self.assertEqual(level.actors, actors)
        self.assertEqual((level.saves, self.saved_assets), (1, ["art", "art"]))  # New art is saved all the same.
        self.assertEqual(len(list(self.backups.iterdir())), 1)

    def test_a_rerun_replaces_a_fence_that_differs_and_nothing_else(self):
        def copy_component(actor):
            actor.components.append(actor.components[0])

        changes = (lambda actor: actor.components[0].instances.pop(),
                   lambda actor: actor.components[0].values.update(cast_shadow=False),
                   lambda actor: actor.components[0].set_collision_profile_name("BlockAll"),
                   lambda actor: actor.values.update(hidden=True),
                   lambda actor: actor.set_actor_label("Mine"),
                   copy_component)
        level = self.level()
        self.fence.main()
        kept = [actor for actor in level.actors if actor not in self.fence_actors(level)]
        for saves, change in enumerate(changes, 2):
            old = self.fence_actors(level)
            change(old[2])
            self.fence.main()
            runs = self.fence_actors(level)
            self.assertEqual(level.actors, kept + runs)
            self.assertFalse(set(old) & set(runs))
            self.assertEqual(level.saves, saves)

    def test_the_map_is_copied_to_a_new_file_before_each_save(self):
        level = self.level()

        def save():
            self.assertEqual(self.saved_assets, ["art"] * (level.saves + 1))
            self.assertEqual(len(list(self.backups.iterdir())), level.saves + 1)
            level.saves += 1
            self.map_file.write_text("saved %d" % level.saves)
            return True

        self.unreal.EditorLoadingAndSavingUtils.save_current_level.side_effect = save
        self.fence.main()
        self.fence_actors(level)[0].values.update(hidden=True)
        self.fence.main()
        self.assertEqual([(path.name, path.read_text()) for path in sorted(self.backups.iterdir())],
                         [("L_Farm-before-1.umap", "the map before"), ("L_Farm-before-2.umap", "saved 1")])
        logged = [str(call.args[0]) for call in self.unreal.log.call_args_list]
        self.assertTrue(any(str(self.backups / "L_Farm-before-2.umap") in line for line in logged))

    def test_a_map_that_cannot_be_copied_is_not_saved(self):
        level = self.level()
        self.map_file.unlink()
        with self.assertRaises(FileNotFoundError):
            self.fence.main()
        self.assertEqual((level.saves, self.saved_assets), (0, []))

    def test_an_actor_without_a_scene_root_stops_the_save(self):
        level = self.level()
        spawn = level.spawn_actor_from_class

        def spawn_without_root(*args):
            actor = spawn(*args)
            actor.values["root_component"] = None
            return actor

        self.unreal.get_editor_subsystem.return_value.spawn_actor_from_class.side_effect = spawn_without_root
        self.assert_nothing_saved(level)

    def test_timber_that_is_not_a_child_of_the_textured_parent_stops_the_import(self):
        parent, timber = object(), mock.MagicMock()
        self.unreal.EditorAssetLibrary.load_asset.return_value = timber
        timber.get_editor_property.return_value = parent
        self.assertIs(self.fence.load_timber(parent), timber)
        timber.get_editor_property.return_value = object()
        with self.assertRaises(RuntimeError):
            self.fence.load_timber(parent)

    def test_only_a_file_with_the_recorded_md5_is_unchanged(self):
        self.unreal.EditorAssetLibrary.does_asset_exist.return_value = True
        source = str(SCRIPT_PATH)
        md5 = self.fence.ImportHouseKit.file_md5(source)
        for recorded, expected in ((md5, True), ("0" * 32, False), (None, False)):
            with mock.patch.object(self.fence.ImportHouseKit, "imported_md5", return_value=recorded):
                self.assertEqual(self.fence.is_unchanged("/Game/Asset", source), expected)

    def assert_nothing_saved(self, level):
        with self.assertRaises(RuntimeError):
            self.fence.main()
        self.assertEqual((level.saves, self.saved_assets), (0, []))
        self.assertFalse(self.backups.exists())

    def test_a_wrong_number_of_stand_ins_stops_before_any_change(self):
        for count in (1, 299, 301):
            with self.subTest(count=count):
                level = self.level(count)
                actors = list(level.actors)
                self.assert_nothing_saved(level)
                self.assertEqual(level.actors, actors)

    def test_a_missing_approved_piece_stops_before_any_change(self):
        level = self.level()
        del level.actors[4]
        actors = list(level.actors)
        self.assert_nothing_saved(level)
        self.assertEqual(level.actors, actors)

    def test_a_change_to_another_actor_stops_the_save(self):
        changes = (lambda actor: setattr(actor, "location", Vector(0, 0, 1)),
                   lambda actor: actor.values.update(hidden=True),
                   lambda actor: actor.components[0].set_collision_profile_name("NoCollision"),
                   lambda actor: actor.components[0].values.update(static_mesh=mock.MagicMock()))
        for change in changes:
            level = self.level()
            pier = next(actor for actor in level.actors if actor.label == "HomeFarm.Full.Pier0")
            build_run = self.fence.build_run
            with mock.patch.object(self.fence, "build_run", lambda *args: (build_run(*args), change(pier))):
                self.assert_nothing_saved(level)

    def test_an_instance_out_of_place_stops_the_save(self):
        level = self.level()
        with mock.patch.object(InstancedComponent, "get_instance_transform",
                               lambda component, index, world: component.instances[index]._replace(location=(0, 0, 0))):
            self.assert_nothing_saved(level)

    def test_the_trace_passes_what_stands_on_the_landscape(self):
        def hit(actor, z):
            values = [None] * 12
            values[self.fence.HIT_ACTOR], values[self.fence.HIT_IMPACT_POINT] = actor, Vector(0, 0, z)
            return mock.Mock(to_tuple=lambda: tuple(values))

        trace = self.unreal.SystemLibrary.line_trace_single
        trace.side_effect = [hit(Actor("Tree"), 500.0), hit(Landscape("Landscape"), 12.0)]
        self.assertEqual(self.fence.trace_ground(0.0, 0.0), 12.0)
        self.assertEqual(trace.call_args.args[3], "visibility")
        trace.side_effect = [None]
        with self.assertRaises(RuntimeError):
            self.fence.trace_ground(0.0, 0.0)


if __name__ == "__main__":
    unittest.main()
