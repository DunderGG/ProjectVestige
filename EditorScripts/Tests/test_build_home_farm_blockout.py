# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the home farm blockout's planning (EditorScripts/BuildHomeFarmBlockout.py)."""

import importlib.util
import math
import sys
import types
import unittest
from pathlib import Path
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "BuildHomeFarmBlockout.py"
ORIGIN = (180.0, 40.0, 0.0)  # A grid location; the plan works for any.
WALL_THICKNESS_M = 0.25  # The kit's WALL_T (Art/Blender/make_house_kit.py, which needs Blender to import).
# What each kit piece spans along its wall or ridge, in metres.
PIECE_WIDTH_M = {"Wall_200A": 2.0, "Wall_200B": 2.0, "Wall_100": 1.0, "WallDoor": 2.0, "WallWindow": 2.0,
                 "Roof_200A": 2.0, "Roof_200B": 2.0, "RoofEnd_Left": 0.5, "RoofEnd_Right": 0.5}
CORNER_LEG_M = 1.0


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

    def blocking(self):
        """(name, box) of what stops the farmer: the blocking cubes, and the farmhouse's footprint as a whole."""
        boxes = [(piece.id, self.bounds(piece)) for piece in self.pieces
                 if piece.kind == "box" and piece.collision != self.build.NO_COLLISION_PROFILE]
        return boxes + [("the farmhouse", (self.build.FARMHOUSE_X, self.build.FARMHOUSE_Y, (0.0, 3.5)))]

    def house(self):
        return [piece for piece in self.pieces if piece.kind == "kit"]

    def mesh_name(self, piece):
        return piece.mesh[len(self.build.KIT_MESH_PREFIX):]

    def local(self, piece):
        """A kit piece's position in metres from the house's centre."""
        centre_x, centre_y = self.build.HOUSE_CENTRE_ON_SHEET_M
        return (round(piece.center[0] - centre_x, 4), round(piece.center[1] - centre_y, 4), round(piece.center[2], 4))

    def in_group(self, group):
        return [piece for piece in self.house() if piece.id.startswith("HomeFarm." + group + ".")]

    def assert_tiles(self, spans, low, high):
        """The spans cover low to high with no gap and no overlap."""
        cursor = low
        for start, end in sorted(spans):
            self.assertAlmostEqual(start, cursor, msg=str(sorted(spans)))
            cursor = end
        self.assertAlmostEqual(cursor, high, msg=str(sorted(spans)))

    @staticmethod
    def overlap_volume(a, b):
        volume = 1.0
        for (low_a, high_a), (low_b, high_b) in zip(a, b):
            volume *= max(0.0, min(high_a, high_b) - max(low_a, low_b))
        return volume

    @staticmethod
    def contains(box, point):
        return all(low <= value <= high for (low, high), value in zip(box, point))

    # Checks on the plan.
    def test_ids_are_unique_namespaced_and_every_piece_has_size(self):
        ids = [piece.id for piece in self.pieces]
        self.assertEqual(len(ids), len(set(ids)))
        for piece in self.pieces:
            self.assertTrue(piece.id.startswith(self.build.ID_PREFIX))
            self.assertNotEqual(piece.id, self.build.OWNER_TAG)
            if piece.kind == "box":
                self.assertTrue(all(axis > 0 for axis in piece.size), piece.id)

    def test_the_farmhouse_is_the_kit_layouts_63_pieces(self):
        house = self.house()
        self.assertEqual(len(house), 63)
        self.assertEqual([(self.mesh_name(p), *self.local(p), p.yaw) for p in house],
                         [(name, x / 100.0, y / 100.0, z / 100.0, yaw) for name, x, y, z, yaw in self.build.LAYOUT])
        for piece in house:
            fbx = SCRIPT_PATH.parents[1] / "Art" / "Export" / ("SM_House_" + self.mesh_name(piece) + ".fbx")
            self.assertTrue(fbx.is_file(), fbx)
            self.assertIsNone(piece.material, piece.id)  # The kit's own materials.
            self.assertEqual((piece.collision, piece.hidden_in_game, piece.cast_shadow),
                             (self.build.BLOCK_PROFILE, False, True), piece.id)

    def test_the_house_stands_ten_metres_square_round_the_sheets_centre(self):
        self.assertEqual(self.build.HOUSE_CENTRE_ON_SHEET_M, (-12.5, 4.0))
        self.assertEqual((self.build.FARMHOUSE_X, self.build.FARMHOUSE_Y), ((-17.5, -7.5), (-1.0, 9.0)))
        for piece in self.house():
            x, y, z = self.local(piece)
            self.assertLessEqual(max(abs(x), abs(y)), 5.0, piece.id)
            self.assertIn(z, (0.0, 3.5), piece.id)

    def test_the_pieces_carry_the_tags_the_level_tests_look_for(self):
        """Walls, corners and gables are HomeFarm.Wall.<Side>., the roof HomeFarm.Roof. and the slabs HomeFarm.Floor."""
        walls = {"East": (0, 5.0), "South": (1, 5.0), "West": (0, -5.0), "North": (1, -5.0)}
        for side, (axis, face) in walls.items():
            pieces = self.in_group("Wall." + side)
            self.assertTrue(pieces, side)
            for piece in pieces:
                self.assertEqual(self.local(piece)[axis], face, piece.id)
                self.assertTrue(self.mesh_name(piece).startswith(("Wall", "Gable")), piece.id)
        self.assertEqual({side: len([p for p in self.in_group("Wall." + side) if self.mesh_name(p) != "Gable"])
                          for side in walls}, {"East": 5, "South": 5, "West": 4, "North": 4})
        self.assertEqual({p.id.split(".")[2] for p in self.house() if self.mesh_name(p) == "Gable"}, {"East", "West"})
        corners = {"NorthEast": (5.0, -5.0), "SouthEast": (5.0, 5.0), "SouthWest": (-5.0, 5.0), "NorthWest": (-5.0, -5.0)}
        for name, spot in corners.items():
            (corner,) = self.in_group("Wall." + name)
            self.assertEqual((self.mesh_name(corner), self.local(corner)[:2]), ("Corner", spot))
        self.assertEqual(len([p for p in self.house() if p.id.startswith("HomeFarm.Roof.")]), 14)
        self.assertEqual(len(self.in_group("Floor")), 25)

    def test_the_panels_and_corners_close_every_wall(self):
        for side, axis in (("East", 1), ("West", 1), ("North", 0), ("South", 0)):
            spans = [(-5.0, -5.0 + CORNER_LEG_M), (5.0 - CORNER_LEG_M, 5.0)]
            for piece in self.in_group("Wall." + side):
                if self.mesh_name(piece) != "Gable":
                    half = PIECE_WIDTH_M[self.mesh_name(piece)] / 2.0
                    spans.append((self.local(piece)[axis] - half, self.local(piece)[axis] + half))
            self.assert_tiles(spans, -5.0, 5.0)

    def test_the_floor_slabs_cover_the_whole_house(self):
        slabs = self.in_group("Floor")
        for axis in (0, 1):
            self.assertEqual({self.local(slab)[axis] for slab in slabs}, {-4.0, -2.0, 0.0, 2.0, 4.0})
        self.assertEqual(len({self.local(slab)[:2] for slab in slabs}), 25)
        self.assertEqual({self.local(slab)[2] for slab in slabs}, {0.0})

    def test_both_roof_slopes_run_the_whole_house_with_their_overhangs(self):
        for side, outward in (("South", 1.0), ("North", -1.0)):
            spans = []
            for piece in self.in_group("Roof." + side):
                name, (x, y, z) = self.mesh_name(piece), self.local(piece)
                self.assertEqual((y, z), (5.0 * outward, 3.5), piece.id)
                half = PIECE_WIDTH_M[name] / 2.0
                if name.startswith("RoofEnd"):  # Its pivot is at the gable's face and it reaches outwards from there.
                    x += half if x > 0 else -half
                spans.append((x - half, x + half))
            self.assert_tiles(spans, -5.5, 5.5)

    def test_the_door_is_on_the_door_marker_and_the_window_faces_south(self):
        marker = next(piece for piece in self.pieces if piece.id == self.build.DOOR_MARKER_ID)
        (door,) = [piece for piece in self.house() if self.mesh_name(piece) == "WallDoor"]
        self.assertEqual((door.center, door.yaw), (marker.center, 0))
        (window,) = [piece for piece in self.house() if self.mesh_name(piece) == "WallWindow"]
        self.assertEqual((self.local(window), window.yaw), ((0.0, 5.0, 0.0), 90))

    def test_outer_extents_are_multiples_of_fifty_centimetres(self):
        for value in (*self.build.FARMHOUSE_X, *self.build.FARMHOUSE_Y,
                      *self.build.WALKABLE_X, *self.build.WALKABLE_Y):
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

    def test_the_blockout_places_no_floor_since_the_landscape_is_the_ground(self):
        self.assertFalse([piece.id for piece in self.pieces if piece.kind == "box" and piece.id.startswith("HomeFarm.Floor")])
        self.assertEqual({piece.material for piece in self.pieces if piece.kind == "box"}, {"structure"})

    def test_nothing_blocking_is_in_the_field_apron_or_the_yard_routes(self):
        apron = ((-1.5, 9.5), (-1.5, 9.5), (-9, 9))
        door_route = ((-7.5, -1.5), (3.0, 5.0), (0.05, 2.0))  # From the door marker to the apron, 2 m wide.
        for name, solid in self.blocking():
            self.assertEqual(self.overlap_volume(solid, apron), 0.0, name)
            self.assertEqual(self.overlap_volume(solid, door_route), 0.0, name)

    def test_the_camera_clearance_behind_the_player_start_is_free(self):
        x, y = self.build.START_POSITION_M
        self.assertEqual(self.build.START_YAW, -90.0)  # Facing -Y, so behind is +Y.
        behind = ((x - 0.5, x + 0.5), (y, y + 5.0), (0.05, 2.0))
        for name, solid in self.blocking():
            self.assertEqual(self.overlap_volume(solid, behind), 0.0, name)

    def test_the_cryo_patch_and_the_bed_fit_in_the_room_without_meeting(self):
        x0, x1 = self.build.FARMHOUSE_X
        y0, y1 = self.build.FARMHOUSE_Y
        t = WALL_THICKNESS_M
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

    def test_the_bed_stands_on_the_floor_slabs_and_nothing_else_moved(self):
        moves = self.build.plan_moves((0.0, 0.0, 0.0))
        self.assertEqual(moves["bed"], ((-1600.0, 50.0, 2.0), 0.0))
        self.assertEqual(moves["hob"][0], (-600.0, 200.0, 80.0))
        self.assertEqual(moves["start"], ((-300.0, 1100.0, 100.0), -90.0))
        self.assertEqual(moves["spring"], ((1100.0, -300.0, 0.0), 0.0))

    def test_moves_are_world_positions_lifted_by_the_grids_z(self):
        moves = self.build.plan_moves((100.0, 200.0, 50.0))
        self.assertEqual(moves["start"][0], (100.0 - 300.0, 200.0 + 1100.0, 150.0))
        self.assertEqual(moves["hob"][0][2], 130.0)
        self.assertEqual(moves["spring"][0], (1200.0, -100.0, 50.0))

    def test_world_pieces_convert_metres_to_centimetres_from_the_grid(self):
        marker = next(piece for piece in self.pieces if piece.id == self.build.DOOR_MARKER_ID)
        world = self.build.world_piece(marker, ORIGIN)
        self.assertEqual(world.center, (180.0 - 750.0, 40.0 + 400.0, 0.0))
        wall = next(piece for piece in self.pieces if piece.id == "HomeFarm.Boundary.North")
        world_wall = self.build.world_piece(wall, (0.0, 0.0, 10.0))
        self.assertAlmostEqual(world_wall.size[1], 100.0)
        self.assertAlmostEqual(world_wall.center[2], 160.0)
        gable = next(piece for piece in self.pieces if piece.mesh and piece.mesh.endswith("Gable"))
        self.assertEqual(self.build.world_piece(gable, (0.0, 0.0, 10.0)).center, (-750.0, 400.0, 360.0))

    def test_a_kit_piece_keeps_its_size_and_materials_and_a_cube_is_scaled_and_dressed(self):
        self.unreal.ComponentMobility = mock.MagicMock()
        self.unreal.Vector = lambda x, y, z: (x, y, z)
        self.unreal.Rotator = mock.MagicMock()
        kit = next(piece for piece in self.pieces if piece.kind == "kit")
        cube = next(piece for piece in self.pieces if piece.kind == "box")
        for piece, scale, materials in ((kit, (1.0, 1.0, 1.0), []),
                                        (cube, tuple(axis / 100.0 for axis in cube.size), ["grey"])):
            actor = mock.MagicMock()
            component = actor.static_mesh_component
            component.get_collision_profile_name.return_value = piece.collision
            self.build.configure_mesh(actor, piece, {piece.mesh: "mesh"}, {"structure": "grey"})
            actor.set_actor_scale3d.assert_called_once_with(scale)
            component.set_static_mesh.assert_called_once_with("mesh")
            component.set_editor_property.assert_any_call("override_materials", materials)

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
