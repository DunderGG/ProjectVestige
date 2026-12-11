# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the farm Landscape's planning (EditorScripts/BuildFarmLandscape.py), with a stand-in unreal module."""

import importlib.util
import sys
import types
import unittest
from pathlib import Path


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "BuildFarmLandscape.py"
ORIGIN = (180.0, 60.0, -0.5)  # The grid's location in L_Farm.
WELL = (1880.0, 360.0)
PROPS = [(1880.0, 360.0), (1880.0, 600.0), (1880.0, 900.0), (1880.0, 1000.0), (1880.0, 1100.0), (1880.0, 1200.0), (1880.0, 1300.0)]


class FakeProxy:
    def __init__(self, tags):
        self.tags = list(tags)

    def get_editor_property(self, name):
        if name != "tags":
            raise AssertionError("Unexpected editor property: " + name)
        return self.tags


class BuildFarmLandscapeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        stand_in = types.ModuleType("unreal")
        stand_in.log = lambda message: None
        stand_in.log_error = lambda message: None
        stand_in.LandscapeProxy = FakeProxy
        cls.original = sys.modules.get("unreal")
        sys.modules["unreal"] = stand_in
        spec = importlib.util.spec_from_file_location("build_farm_landscape_under_test", SCRIPT_PATH)
        cls.build = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(cls.build)
        cls.facts = cls.build.Layout.Facts(ORIGIN, 100.0, 8, 8, 0.0, WELL)
        cls.plan = cls.build.plan_landscape(cls.facts, PROPS)
        cls.size = cls.build.VERTICES
        cls.grid = cls.build.grid_vertex(ORIGIN, cls.plan.corner)

    @classmethod
    def tearDownClass(cls):
        if cls.original is None:
            sys.modules.pop("unreal", None)
        else:
            sys.modules["unreal"] = cls.original

    # Helpers: vertices in metres from the grid.
    def vertices(self):
        for j in range(self.size):
            for i in range(self.size):
                yield i, j, i - self.grid[0], j - self.grid[1]

    def weight(self, layer, i, j):
        return self.plan.weights[layer][j * self.size + i]

    # Layout.
    def test_the_corner_puts_the_grids_location_on_a_vertex_and_the_farm_in_the_middle(self):
        self.assertEqual(self.plan.corner, (-24020.0, -24340.0, -0.5))
        self.assertEqual(self.grid, (242, 244))
        self.assertEqual(len(self.plan.heights), 505 * 505)

    def test_a_grid_between_vertices_stops_the_build(self):
        with self.assertRaises(self.build.BuildError):
            self.build.grid_vertex((180.5, 60.0, 0.0), self.plan.corner)

    # Heights.
    def test_the_full_farm_and_its_margin_are_flat_at_ground_level(self):
        farm = self.build.full_farm()
        count = 0
        for i, j, x, y in self.vertices():
            if self.build.distance_outside(farm, x, y) <= self.build.FLAT_MARGIN_M:
                count += 1
                self.assertEqual(self.plan.heights[j * self.size + i], self.build.LEVEL_HEIGHT, (x, y))
        self.assertGreater(count, 101 * 81)

    def test_the_border_is_at_ground_level_all_round(self):
        last = self.size - 1
        for index in range(self.size):
            for i, j in ((index, 0), (index, last), (0, index), (last, index)):
                self.assertEqual(self.plan.heights[j * self.size + i], self.build.LEVEL_HEIGHT, (i, j))

    def test_the_land_beyond_rolls_and_no_slope_is_over_the_limit(self):
        self.assertGreater(len({height for height in self.plan.heights}), 100)
        self.assertGreater(max(self.plan.heights) - self.build.LEVEL_HEIGHT, 100)  # Over a metre up somewhere.
        self.assertLessEqual(self.build.steepest_slope_degrees(self.plan.heights, self.size), self.build.MAX_SLOPE_DEGREES)
        self.assertGreaterEqual(min(self.plan.heights), 0)
        self.assertLessEqual(max(self.plan.heights), self.build.MAX_HEIGHT)

    def test_a_steep_plan_is_measured_as_steep(self):
        heights = [self.build.LEVEL_HEIGHT] * (3 * 3)
        heights[4] += 100  # 78 cm up over 100 cm.
        self.assertGreater(self.build.steepest_slope_degrees(heights, 3), 30.0)

    # Weights.
    def test_every_vertex_adds_up_to_255(self):
        names = self.build.LAYER_NAMES
        for index in range(self.size * self.size):
            self.assertEqual(sum(self.plan.weights[name][index] for name in names), 255, index)

    def test_there_is_no_dead_grass_within_a_metre_of_any_no_grass_zone(self):
        _, _, no_grass = self.build.zones(self.facts, [((x - ORIGIN[0]) / 100.0, (y - ORIGIN[1]) / 100.0) for x, y in PROPS])
        self.assertEqual(len(no_grass), 6)
        for zone in no_grass:
            grown = self.build.grow(zone, 1.0)
            checked = 0
            for i, j, x, y in self.vertices():
                if self.build.distance_outside(grown, x, y) == 0.0:
                    checked += 1
                    self.assertEqual(self.weight("DeadGrass", i, j), 0, (zone, x, y))
            self.assertGreater(checked, 0)

    def test_dead_grass_grows_in_the_core_and_more_outside_it(self):
        core = self.build.rect(self.build.Layout.WALKABLE_X, self.build.Layout.WALKABLE_Y)
        inside = outside = inside_count = outside_count = 0
        for i, j, x, y in self.vertices():
            if self.build.distance_outside(core, x, y) == 0.0:
                inside += self.weight("DeadGrass", i, j)
                inside_count += 1
            elif self.build.distance_outside(core, x, y) > self.build.CORE_BLEND_M:
                outside += self.weight("DeadGrass", i, j)
                outside_count += 1
        self.assertGreater(inside, 0)
        self.assertGreater(outside / outside_count, 2.0 * inside / inside_count)

    def test_rubble_stays_outside_the_core(self):
        core = self.build.rect(self.build.Layout.WALKABLE_X, self.build.Layout.WALKABLE_Y)
        outside = 0
        for i, j, x, y in self.vertices():
            if self.build.distance_outside(core, x, y) == 0.0:
                self.assertEqual(self.weight("Rubble", i, j), 0, (x, y))
            else:
                outside += self.weight("Rubble", i, j)
        self.assertGreater(outside, 0)

    def test_the_routes_and_the_yard_pad_are_path_dirt_and_the_farm_road_half(self):
        grid_i, grid_j = self.grid
        layout = self.build.Layout
        for x in (-6, -4, -2):  # The door route, along Y 4.
            self.assertEqual(self.weight("PathDirt", grid_i + x, grid_j + 4), 255, x)
        for x in (10, 13, 16):  # The field-to-yard route, along the well's Y (3).
            self.assertEqual(self.weight("PathDirt", grid_i + x, grid_j + 3), 255, x)
        self.assertEqual(self.weight("PathDirt", grid_i + 16, grid_j + 8), 255)  # The pad before the dispensers.
        self.assertAlmostEqual(self.weight("PathDirt", grid_i + 40, grid_j + 8), 127, delta=1)  # The farm road.
        self.assertEqual(self.weight("PathDirt", grid_i - 20, grid_j + 30), 0)  # Open ground.
        self.assertEqual(layout.FARM_ROAD_Y, (6.0, 10.0))

    def test_the_field_is_dust_only(self):
        grid_i, grid_j = self.grid
        for x in range(0, 9):
            for y in range(0, 9):
                self.assertEqual(self.weight("Dust", grid_i + x, grid_j + y), 255, (x, y))

    def test_quantising_keeps_a_sum_of_255_and_a_zero_a_zero(self):
        for fractions in ([0.25, 0.25, 0.25, 0.25], [1.0, 0.0, 0.0, 0.0], [0.333333, 0.0, 0.333333, 0.333334],
                          [0.5, 0.0, 0.1, 0.4]):
            result = self.build.quantise(fractions)
            self.assertEqual(sum(result), 255, fractions)
            self.assertTrue(all(value == 0 for value, fraction in zip(result, fractions) if fraction == 0.0), fractions)

    def test_the_same_inputs_give_the_same_plan(self):
        again = self.build.plan_landscape(self.facts, PROPS)
        self.assertEqual(again, self.plan)

    # The hash and ownership.
    def test_the_hash_is_stable_and_covers_every_input(self):
        build = self.build
        digest = build.plan_hash(self.plan, "/Game/M", [])
        self.assertEqual(digest, build.plan_hash(self.plan, "/Game/M", []))
        self.assertEqual(len(digest), build.HASH_LENGTH)
        self.assertNotEqual(digest, build.plan_hash(self.plan, "/Game/Other", []))
        self.assertNotEqual(digest, build.plan_hash(self.plan, "/Game/M", [("DeadGrass", "/Game/LGT")]))
        moved = self.plan._replace(corner=(self.plan.corner[0] + 100.0,) + self.plan.corner[1:])
        self.assertNotEqual(digest, build.plan_hash(moved, "/Game/M", []))
        heights = list(self.plan.heights)
        heights[1000] += 1
        self.assertNotEqual(digest, build.plan_hash(self.plan._replace(heights=heights), "/Game/M", []))
        weights = dict(self.plan.weights)
        weights["Rubble"] = b"\x01" + weights["Rubble"][1:]
        self.assertNotEqual(digest, build.plan_hash(self.plan._replace(weights=weights), "/Game/M", []))

    def test_the_hash_inputs_include_the_materials_grass_outputs(self):
        class Output:
            def __init__(self, grasses):
                self.grasses = grasses

            def get_editor_property(self, name):
                return self.grasses

        class Grass:
            def __init__(self, name, path):
                self.values = {"name": name, "grass_type": types.SimpleNamespace(get_path_name=lambda: path)}

            def get_editor_property(self, name):
                return self.values[name]

        class Material:
            def get_base_material(self):
                return self

        output_class = type("MaterialExpressionLandscapeGrassOutput", (Output,), {})
        stand_in = sys.modules["unreal"]
        stand_in.MaterialExpressionLandscapeGrassOutput = output_class
        stand_in.MaterialEditingLibrary = types.SimpleNamespace(get_material_expressions=lambda base: [
            object(), output_class([Grass("Zed", "/Game/Z"), Grass("DeadGrass", "/Game/LGT_DeadGrass")])])
        self.assertEqual(self.build.grass_outputs(Material()), [("DeadGrass", "/Game/LGT_DeadGrass"), ("Zed", "/Game/Z")])

    def test_no_landscape_means_none_and_one_owned_is_found(self):
        owned = FakeProxy(["Other", self.build.LANDSCAPE_TAG, self.build.INPUT_TAG_PREFIX + "abc"])
        self.assertIsNone(self.build.owned_landscape([object()]))
        self.assertIs(self.build.owned_landscape([object(), owned]), owned)

    def test_a_landscape_the_script_does_not_own_or_two_it_owns_stop_the_build(self):
        owned = FakeProxy([self.build.LANDSCAPE_TAG])
        with self.assertRaises(self.build.BuildError):
            self.build.owned_landscape([FakeProxy([]), owned])
        with self.assertRaises(self.build.BuildError):
            self.build.owned_landscape([FakeProxy([self.build.LANDSCAPE_TAG]), owned])

    def test_the_landscape_is_rebuilt_only_when_missing_or_made_from_another_input(self):
        build = self.build
        tag = build.INPUT_TAG_PREFIX + "abc"
        same = FakeProxy([build.LANDSCAPE_TAG, tag])
        other = FakeProxy([build.LANDSCAPE_TAG, build.INPUT_TAG_PREFIX + "def"])
        self.assertTrue(build.needs_rebuild(None, tag))
        self.assertTrue(build.needs_rebuild(other, tag))
        self.assertFalse(build.needs_rebuild(same, tag))

    def test_a_map_without_service_props_stops_the_build(self):
        with self.assertRaises(self.build.BuildError):
            self.build.plan_landscape(self.facts, [])


if __name__ == "__main__":
    unittest.main()
