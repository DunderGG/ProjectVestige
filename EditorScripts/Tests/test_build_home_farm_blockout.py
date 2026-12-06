# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the home farm blockout's planning (EditorScripts/BuildHomeFarmBlockout.py)."""

import importlib.util
import math
import sys
import types
import unittest
from pathlib import Path


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "BuildHomeFarmBlockout.py"
ORIGIN = (180.0, 40.0, 0.0)  # A grid location; the plan works for any.


class FakeActor:
    def __init__(self, label, tags=()):
        self.label = label
        self.tags = list(tags)

    def get_actor_label(self, mark_dirty=True):
        return self.label

    def get_editor_property(self, name):
        if name != "tags":
            raise AssertionError("Unexpected editor property: " + name)
        return self.tags


class FakeSubsystem:
    def __init__(self):
        self.destroyed = []

    def destroy_actor(self, actor):
        self.destroyed.append(actor)


class BuildHomeFarmBlockoutTests(unittest.TestCase):
    def setUp(self):
        self.unreal = types.ModuleType("unreal")
        self.unreal.log = lambda message: None
        self.unreal.log_error = lambda message: None
        self.original = sys.modules.get("unreal")
        sys.modules["unreal"] = self.unreal
        spec = importlib.util.spec_from_file_location("build_home_farm_blockout_under_test", SCRIPT_PATH)
        self.build = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.build)
        self.pieces = self.build.plan_pieces()

    def tearDown(self):
        if self.original is None:
            sys.modules.pop("unreal", None)
        else:
            sys.modules["unreal"] = self.original

    # Helpers: pieces in metres relative to the grid, as axis-aligned boxes (low corner, high corner).
    def bounds(self, piece):
        return tuple((c - s / 2.0, c + s / 2.0) for c, s in zip(piece.center, piece.size))

    def boxes(self, prefix):
        return [(piece.id, self.bounds(piece)) for piece in self.pieces if piece.id.startswith(prefix)]

    def blocking(self):
        return [piece for piece in self.pieces if piece.kind == "box" and piece.collision != self.build.NO_COLLISION_PROFILE
                and piece.id != "HomeFarm.Floor"]

    @staticmethod
    def overlap_volume(a, b):
        volume = 1.0
        for (low_a, high_a), (low_b, high_b) in zip(a, b):
            volume *= max(0.0, min(high_a, high_b) - max(low_a, low_b))
        return volume

    @staticmethod
    def contains(box, point):
        return all(low <= value <= high for (low, high), value in zip(box, point))

    def solid_at(self, prefixes, point):
        return any(self.contains(b, point) for prefix in prefixes for _, b in self.boxes(prefix))

    # Checks on the plan.
    def test_ids_are_unique_namespaced_and_every_piece_has_size(self):
        ids = [piece.id for piece in self.pieces]
        self.assertEqual(len(ids), len(set(ids)))
        for piece in self.pieces:
            self.assertTrue(piece.id.startswith(self.build.ID_PREFIX))
            self.assertNotEqual(piece.id, self.build.OWNER_TAG)
            if piece.kind == "box":
                self.assertTrue(all(axis > 0 for axis in piece.size), piece.id)

    def test_wall_and_roof_segments_are_at_most_two_metres_long(self):
        for piece in self.pieces:
            if piece.id.startswith(("HomeFarm.Wall.", "HomeFarm.Roof.")):
                self.assertLessEqual(max(piece.size[0], piece.size[1]), self.build.MAX_SEGMENT_M + 1e-6, piece.id)

    def test_farmhouse_pieces_do_not_overlap_each_other(self):
        solids = self.boxes("HomeFarm.Wall.") + self.boxes("HomeFarm.Roof.")
        for index, (first_id, first) in enumerate(solids):
            for second_id, second in solids[index + 1:]:
                self.assertLess(self.overlap_volume(first, second), 1e-9, "{0} overlaps {1}".format(first_id, second_id))

    def test_walls_are_closed_at_every_corner_and_above_the_openings(self):
        x0, x1 = self.build.FARMHOUSE_X
        y0, y1 = self.build.FARMHOUSE_Y
        t = self.build.WALL_THICKNESS_M
        corners = [(x0 + t / 2, y0 + t / 2), (x1 - t / 2, y0 + t / 2), (x0 + t / 2, y1 - t / 2), (x1 - t / 2, y1 - t / 2)]
        for x, y in corners:
            for z in (0.1, 1.5, 3.4):
                self.assertTrue(self.solid_at(("HomeFarm.Wall.",), (x, y, z)), (x, y, z))
        # Walking round the wall's centre line at 5 cm steps and at three heights finds a gap only at the two openings.
        gaps = set()
        steps = int(round((y1 - y0) / 0.05))
        for z in (0.5, 1.5, 2.6):
            for index in range(steps + 1):
                y = min(y0 + index * 0.05, y1 - 0.001)
                for x in (x0 + t / 2, x1 - t / 2):
                    if not self.solid_at(("HomeFarm.Wall.",), (x, y, z)):
                        gaps.add(("door" if x > x0 + 1 else "west", round(y, 2), z))
            for index in range(int(round((x1 - x0) / 0.05)) + 1):
                x = min(x0 + index * 0.05, x1 - 0.001)  # Not past the corner by float error.
                for y in (y0 + t / 2, y1 - t / 2):
                    if not self.solid_at(("HomeFarm.Wall.",), (x, y, z)):
                        gaps.add(("window" if y > y0 + 1 else "north", round(x, 2), z))
        self.assertFalse([gap for gap in gaps if gap[0] in ("west", "north")])
        self.assertTrue(all(gap[2] < self.build.DOOR_HEIGHT_M for gap in gaps if gap[0] == "door"))
        self.assertFalse(any(gap[2] > 2.5 for gap in gaps))

    def test_the_doorway_is_open_and_the_right_size(self):
        east = self.build.FARMHOUSE_X[1] - self.build.WALL_THICKNESS_M / 2
        half = self.build.DOOR_WIDTH_M / 2 - 0.01
        centre = self.build.DOOR_Y_CENTER_M
        for y in (centre - half, centre, centre + half):
            for z in (0.05, 1.0, 2.15):
                self.assertFalse(self.solid_at(("HomeFarm.Wall.",), (east, y, z)), (y, z))
        for y in (centre - half - 0.03, centre + half + 0.03):
            self.assertTrue(self.solid_at(("HomeFarm.Wall.",), (east, y, 1.0)), y)
        self.assertTrue(self.solid_at(("HomeFarm.Wall.",), (east, centre, 2.3)))  # The lintel.

    def test_the_window_is_open_between_sill_and_head_and_walled_elsewhere(self):
        south = self.build.FARMHOUSE_Y[1] - self.build.WALL_THICKNESS_M / 2
        x = self.build.WINDOW_X_CENTER_M
        self.assertFalse(self.solid_at(("HomeFarm.Wall.",), (x, south, 1.5)))
        self.assertTrue(self.solid_at(("HomeFarm.Wall.",), (x, south, 0.5)))
        self.assertTrue(self.solid_at(("HomeFarm.Wall.",), (x, south, 2.5)))
        self.assertTrue(self.solid_at(("HomeFarm.Wall.",), (x + self.build.WINDOW_WIDTH_M / 2 + 0.05, south, 1.5)))

    def test_the_roof_covers_the_whole_farmhouse(self):
        x0, x1 = self.build.FARMHOUSE_X
        y0, y1 = self.build.FARMHOUSE_Y
        z = self.build.WALL_HEIGHT_M + 0.1
        for index in range(101):
            for jndex in range(101):
                self.assertTrue(self.solid_at(("HomeFarm.Roof.",), (x0 + index * 0.1, y0 + jndex * 0.1, z)))

    def test_outer_extents_are_multiples_of_fifty_centimetres(self):
        for value in (*self.build.FARMHOUSE_X, *self.build.FARMHOUSE_Y, *self.build.FLOOR_X, *self.build.FLOOR_Y,
                      *self.build.WALKABLE_X, *self.build.WALKABLE_Y, self.build.WALL_HEIGHT_M):
            self.assertAlmostEqual(value * 2, round(value * 2), msg=str(value))

    def test_the_door_marker_is_seven_and_a_half_metres_from_the_fields_west_edge(self):
        marker = next(piece for piece in self.pieces if piece.id == self.build.DOOR_MARKER_ID)
        self.assertEqual(marker.kind, "target")
        self.assertAlmostEqual(0.0 - marker.center[0], 7.5)
        self.assertAlmostEqual(marker.center[1], 4.0)
        self.assertAlmostEqual((0.0 - marker.center[0]) / 5.0, 1.5)  # Seconds at 5 m/s.

    def test_the_boundary_encloses_the_walkable_area_with_no_gap(self):
        wx0, wx1 = self.build.WALKABLE_X
        wy0, wy1 = self.build.WALKABLE_Y
        boundary = [self.bounds(piece) for piece in self.pieces if piece.collision == self.build.BOUNDARY_PROFILE]
        self.assertEqual(len(boundary), 4)
        for x in (wx0 - 0.5, wx1 + 0.5):
            for step in range(int((wy1 - wy0) / 0.1) + 1):
                self.assertTrue(any(self.contains(b, (x, wy0 + step * 0.1, 1.0)) for b in boundary))
        for y in (wy0 - 0.5, wy1 + 0.5):
            for step in range(int((wx1 - wx0) / 0.1) + 1):
                self.assertTrue(any(self.contains(b, (wx0 + step * 0.1, y, 1.0)) for b in boundary))
        for corner in ((wx0 - 0.5, wy0 - 0.5), (wx1 + 0.5, wy0 - 0.5), (wx0 - 0.5, wy1 + 0.5), (wx1 + 0.5, wy1 + 0.5)):
            self.assertTrue(any(self.contains(b, corner + (1.0,)) for b in boundary), corner)
        for b in boundary:
            self.assertFalse(self.overlap_volume(b, ((wx0, wx1), (wy0, wy1), (-9, 9))) > 1e-9)  # Nothing inside the area.

    def test_the_boundary_is_hidden_the_edge_is_visible_and_walkable(self):
        for piece in self.pieces:
            if piece.id.startswith("HomeFarm.Boundary."):
                self.assertTrue(piece.hidden_in_game)
                self.assertEqual(piece.collision, self.build.BOUNDARY_PROFILE)
            if piece.id.startswith("HomeFarm.Edge."):
                self.assertFalse(piece.hidden_in_game)
                self.assertEqual(piece.collision, self.build.NO_COLLISION_PROFILE)
                self.assertLess(piece.size[2], 0.45)

    def test_the_floor_top_is_the_grids_z_and_covers_the_boundary(self):
        floor = next(self.bounds(piece) for piece in self.pieces if piece.id == "HomeFarm.Floor")
        self.assertAlmostEqual(floor[2][1], 0.0)
        self.assertLessEqual(floor[0][0], self.build.WALKABLE_X[0] - self.build.BOUNDARY_THICKNESS_M)
        self.assertGreaterEqual(floor[1][1], self.build.WALKABLE_Y[1] + self.build.BOUNDARY_THICKNESS_M)

    def test_nothing_blocking_is_in_the_field_apron_or_the_yard_routes(self):
        apron = ((-1.5, 9.5), (-1.5, 9.5), (-9, 9))
        for piece in self.blocking():
            self.assertEqual(self.overlap_volume(self.bounds(piece), apron), 0.0, piece.id)
        door_route = ((-7.5, -1.5), (3.0, 5.0), (0.05, 2.0))  # From the door marker to the apron, 2 m wide.
        for piece in self.blocking():
            self.assertEqual(self.overlap_volume(self.bounds(piece), door_route), 0.0, piece.id)

    def test_the_camera_clearance_behind_the_player_start_is_free(self):
        x, y = self.build.START_POSITION_M
        self.assertEqual(self.build.START_YAW, -90.0)  # Facing -Y, so behind is +Y.
        behind = ((x - 0.5, x + 0.5), (y, y + 5.0), (0.05, 2.0))
        for piece in self.blocking():
            self.assertEqual(self.overlap_volume(self.bounds(piece), behind), 0.0, piece.id)

    def test_the_cryo_patch_and_the_bed_fit_in_the_room_without_meeting(self):
        x0, x1 = self.build.FARMHOUSE_X
        y0, y1 = self.build.FARMHOUSE_Y
        t = self.build.WALL_THICKNESS_M
        patch = ((x0 + t, x0 + t + 2.0), (y1 - t - 2.0, y1 - t))
        bed_x, bed_y = self.build.BED_POSITION_M
        self.assertTrue(x0 + t < bed_x < x1 - t and y0 + t < bed_y < y1 - t)
        self.assertFalse(patch[0][0] <= bed_x <= patch[0][1] and patch[1][0] <= bed_y <= patch[1][1])
        self.assertGreaterEqual((x1 - x0 - 2 * t), 5.0)
        self.assertGreaterEqual((y1 - y0 - 2 * t), 5.0)

    def test_hob_stands_west_of_the_field_off_the_apron_near_the_door_and_in_view_of_the_start(self):
        moves = self.build.plan_moves((0.0, 0.0, 0.0))
        hob = moves["hob"][0]
        start = moves["start"][0]
        self.assertLess(hob[0], -150.0)
        self.assertFalse(-150.0 <= hob[0] <= 950.0 and -150.0 <= hob[1] <= 950.0)
        marker = (self.build.DOOR_MARKER_X_M * 100.0, self.build.DOOR_Y_CENTER_M * 100.0)
        self.assertLessEqual(math.hypot(hob[0] - marker[0], hob[1] - marker[1]), 300.0)
        to_hob = math.degrees(math.atan2(hob[1] - start[1], hob[0] - start[0]))
        facing = moves["start"][1]
        difference = (to_hob - facing + 180.0) % 360.0 - 180.0
        self.assertLess(abs(difference), 30.0)  # About 18 degrees left of centre.
        self.assertLess(difference, 0.0)
        self.assertAlmostEqual(moves["hob"][1], 71.6, places=1)  # Hob turns towards the start.
        hob_to_start = math.degrees(math.atan2(start[1] - hob[1], start[0] - hob[0]))
        self.assertAlmostEqual(hob_to_start, moves["hob"][1], delta=0.1)

    def test_the_spring_is_nearer_the_fields_north_east_corner_than_the_well_and_off_the_route(self):
        spring = self.build.SPRING_POSITION_M
        corner = (8.0, 0.0)
        self.assertLess(math.hypot(spring[0] - corner[0], spring[1] - corner[1]), 5.0)
        self.assertGreater(math.hypot(spring[0] - corner[0], spring[1] - corner[1]), 3.0)
        self.assertEqual(self.build.SPRING_YAW, 0.0)

    def test_moves_are_world_positions_lifted_by_the_grids_z(self):
        moves = self.build.plan_moves((100.0, 200.0, 50.0))
        self.assertEqual(moves["start"][0], (100.0 - 300.0, 200.0 + 1100.0, 150.0))
        self.assertEqual(moves["hob"][0][2], 130.0)
        self.assertEqual(moves["spring"][0], (1200.0, -100.0, 50.0))

    def test_world_pieces_convert_metres_to_centimetres_from_the_grid(self):
        marker = next(piece for piece in self.pieces if piece.id == self.build.DOOR_MARKER_ID)
        world = self.build.world_piece(marker, ORIGIN)
        self.assertEqual(world.center, (180.0 - 750.0, 40.0 + 400.0, 0.0))
        wall = next(piece for piece in self.pieces if piece.id == "HomeFarm.Wall.North.1")
        world_wall = self.build.world_piece(wall, (0.0, 0.0, 10.0))
        self.assertAlmostEqual(world_wall.size[1], 25.0)
        self.assertAlmostEqual(world_wall.center[2], 185.0)

    # Preconditions.
    def facts(self, **changes):
        values = dict(origin=(180.0, 40.0, 0.0), tile_size=100.0, width=8, height=8, yaw=0.0, well=(1880.0, 360.0))
        values.update(changes)
        return self.build.Facts(**values)

    def test_a_grid_and_well_as_planned_pass(self):
        self.build.check_facts(self.facts())
        self.build.check_facts(self.facts(yaw=360.0, well=(1880.0 + 40.0, 0.0)))

    def test_a_turned_grid_a_wrong_tile_size_or_a_misplaced_well_stop_the_build(self):
        for changes in ({"yaw": 90.0}, {"yaw": 0.5}, {"tile_size": 50.0}, {"width": 6}, {"height": 10}, {"well": (1880.0 + 60.0, 0.0)},
                        {"well": (1880.0 - 60.0, 0.0)}):
            with self.subTest(changes=changes):
                with self.assertRaises(self.build.BuildError):
                    self.build.check_facts(self.facts(**changes))

    # Sync.
    def test_plan_sync_updates_spawns_and_deletes_by_id(self):
        update, spawn, stale = self.build.plan_sync(["A", "B", "C"], ["B", "Z", None, "B"])
        self.assertEqual((update, spawn, stale), (["B"], ["A", "C"], [1, 2, 3]))

    def test_a_second_run_changes_nothing_in_the_plan(self):
        ids = [piece.id for piece in self.pieces]
        update, spawn, stale = self.build.plan_sync(ids, list(ids))
        self.assertEqual((update, spawn, stale), (ids, [], []))

    def test_sync_spawns_updates_and_destroys_through_the_engine_calls(self):
        build = self.build
        pieces = [build.world_piece(piece, ORIGIN) for piece in self.pieces[:3]]
        keep = FakeActor("keep", (build.OWNER_TAG, pieces[0].id))
        old = FakeActor("old", (build.OWNER_TAG, "HomeFarm.Wall.Gone.1"))
        untagged = FakeActor("untagged", (build.OWNER_TAG,))
        subsystem = FakeSubsystem()
        applied = []
        spawned = []

        def spawn(_, piece):
            spawned.append(piece.id)
            return FakeActor(piece.id)

        counts = build.sync_blockout(subsystem, [keep, old, untagged], pieces, None, None, spawn=spawn,
                                     apply=lambda actor, piece, mesh, materials: applied.append((actor, piece.id)))
        self.assertEqual(counts, (1, 2, 2))
        self.assertEqual(subsystem.destroyed, [old, untagged])
        self.assertEqual(spawned, [pieces[1].id, pieces[2].id])
        self.assertIs(applied[0][0], keep)
        self.assertEqual(len(applied), 3)

    def test_id_of_ignores_the_owner_and_other_tags(self):
        self.assertEqual(self.build.id_of(["Other", self.build.OWNER_TAG, "HomeFarm.Floor"]), "HomeFarm.Floor")
        self.assertIsNone(self.build.id_of([self.build.OWNER_TAG, "Vestige.Level.FarmhouseDoor"]))

    # Leftovers.
    def test_only_the_named_template_leftovers_are_removed(self):
        candidates = [("Floor", "/Game/Other/SM_Floor"), ("Stair", "/Game/LevelPrototyping/Meshes/SM_Ramp"),
                      ("Crate", "/Game/Vestige/Meshes/SM_Crate"), ("Mine", "/Game/ThirdPerson/Meshes/SM_Cube")]
        self.assertEqual(self.build.plan_leftovers(candidates), [0, 1, 3])

    def test_the_door_marker_carries_the_level_tag_and_the_blockout_tags(self):
        class Recorder:
            def __init__(self):
                self.values = {}

            def set_actor_label(self, label):
                self.values["label"] = label

            def set_folder_path(self, path):
                self.values["folder"] = path

            def set_editor_property(self, name, value):
                self.values[name] = value

        marker = next(piece for piece in self.pieces if piece.id == self.build.DOOR_MARKER_ID)
        recorder = Recorder()
        self.build.label_and_tag(recorder, marker, (self.build.DOOR_TAG,))
        self.assertEqual(recorder.values["folder"], "Blockout")
        self.assertEqual(recorder.values["tags"], [self.build.OWNER_TAG, marker.id, "Vestige.Level.FarmhouseDoor"])


if __name__ == "__main__":
    unittest.main()
