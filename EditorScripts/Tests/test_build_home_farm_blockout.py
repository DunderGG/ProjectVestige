# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the home farm blockout's planning (EditorScripts/BuildHomeFarmBlockout.py)."""

import importlib.util
import sys
import types
import unittest
from pathlib import Path
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "BuildHomeFarmBlockout.py"
ORIGIN = (180.0, 60.0, -0.5)
WALL_THICKNESS_M = 0.25  # The kit's WALL_T (Art/Blender/make_house_kit.py, which needs Blender to import).
# What each kit piece spans along its wall or ridge, in metres.
PIECE_WIDTH_M = {"Wall_200A": 2.0, "Wall_200B": 2.0, "Wall_100": 1.0, "WallDoor": 2.0, "WallWindow": 2.0,
                 "Roof_200A": 2.0, "Roof_200B": 2.0, "RoofEnd_Left": 0.5, "RoofEnd_Right": 0.5}
CORNER_LEG_M = 1.0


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

    # Helpers: pieces in local metres, as axis-aligned boxes (low corner, high corner).
    def bounds(self, piece):
        return tuple((c - s / 2.0, c + s / 2.0) for c, s in zip(piece.center, piece.size))

    def house(self):
        return [piece for piece in self.pieces if piece.kind == "kit"]

    def mesh_name(self, piece):
        return piece.mesh[len(self.build.KIT_MESH_PREFIX):]

    def local(self, piece):
        """A kit piece's position in metres from the house's centre."""
        return tuple(round(value, 4) for value in piece.center)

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

    def test_the_house_is_ten_metres_square(self):
        self.assertEqual(self.build.COTTAGE["size"], [10, 10])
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

    def test_door_marker_rotates_with_the_kit(self):
        marker = next(piece for piece in self.pieces if piece.kind == "target")
        world = self.build.world_piece(marker, ORIGIN)
        self.assertEqual(world.center, (389.58, -1453.21, -0.5))
        self.assertEqual(world.yaw, 35)
        self.assertEqual(self.build.plan_moves(ORIGIN)["bed"], ((-105.95, -2227.45, 1.5), 35))

    def test_the_boundary_encloses_the_walkable_area_with_no_gap(self):
        wx0, wx1 = self.build.FULL_FARM_X
        wy0, wy1 = self.build.FULL_FARM_Y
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

    def test_boundary_spans_the_graded_land(self):
        for piece in self.pieces:
            if piece.kind == "box":
                self.assertTrue(piece.hidden_in_game)
                self.assertEqual(self.bounds(piece)[2], (-5, 8))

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

    def test_setup_scripts_share_the_approved_landmarks(self):
        self.unreal.Vector = lambda *xyz: xyz
        self.unreal.Rotator = lambda roll, pitch, yaw: yaw
        for key, x, y, yaw in (("well", 280, -740, 0), ("spring", 7280, 660, 120),
                               ("bin", 2980, 2560, 180), ("seeds", 1480, -2840, 0),
                               ("machines", 1480, -2640, 0), ("hob", 880, -840, -90),
                               ("start", 780, -1180, 35)):
            location, turn = self.build.setup_transform(key)
            self.assertEqual((location[:2], turn), ((x, y), yaw), key)

    def test_misaligned_grid_or_obsolete_well_stops_the_build(self):
        facts = self.build.Facts(ORIGIN, 100, 8, 8, 0, (280, -740))
        self.build.check_facts(facts)
        for changes in ({"yaw": 90}, {"origin": (0, 0, 0)}, {"width": 9}, {"tile_size": 110},
                        {"well": (1880, 360)}, {"well": (880, -1410)}):
            with self.subTest(changes=changes), self.assertRaises(self.build.BuildError):
                self.build.check_facts(facts._replace(**changes))

    def test_blockout_entry_only_validates_the_loaded_map(self):
        self.unreal.EditorLoadingAndSavingUtils = mock.Mock()
        self.unreal.EditorActorSubsystem = object()
        subsystem = mock.Mock()
        dressing = object()
        subsystem.get_all_level_actors.return_value = [dressing]
        self.unreal.get_editor_subsystem = mock.Mock(return_value=subsystem)
        with mock.patch.object(self.build, "validate") as validate:
            self.build.build()
            validate.assert_called_once_with([dressing])
        self.assertEqual(subsystem.mock_calls, [mock.call.get_all_level_actors()])
        self.assertEqual(self.unreal.EditorLoadingAndSavingUtils.mock_calls, [mock.call.load_map("/Game/Maps/L_Farm")])


if __name__ == "__main__":
    unittest.main()
