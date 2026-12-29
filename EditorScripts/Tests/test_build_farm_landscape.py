# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the farm Landscape's planning (EditorScripts/BuildFarmLandscape.py), with a stand-in unreal module."""

import importlib.util
import math
import sys
import types
import unittest
from pathlib import Path


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "BuildFarmLandscape.py"
ORIGIN = (180.0, 60.0, -0.5)  # The grid's location in L_Farm.
WELL = (280.0, -740.0)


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
        cls.plan = cls.build.plan_landscape(cls.facts)
        cls.size = cls.build.VERTICES
        cls.grid = cls.build.grid_vertex(ORIGIN, cls.plan.corner)

    @classmethod
    def tearDownClass(cls):
        if cls.original is None:
            sys.modules.pop("unreal", None)
        else:
            sys.modules["unreal"] = cls.original

    def farm_index(self, x, y):
        i, j = self.grid
        layout = self.build.Layout
        return (j + y - layout.STARTER_Y) * self.size + i + x - layout.STARTER_X

    def farm_height(self, x, y):
        height_units = self.plan.heights[self.farm_index(x, y)] - self.build.LEVEL_HEIGHT
        return height_units / (100 * self.build.HEIGHT_UNITS_PER_CM)

    # Layout.
    def test_the_corner_puts_the_grids_location_on_a_vertex_in_the_saved_landscape(self):
        self.assertEqual(self.plan.corner, (-23220.0, -26240.0, -0.5))
        self.assertEqual(self.grid, (234, 263))
        self.assertEqual(len(self.plan.heights), 505 * 505)

    def test_a_grid_between_vertices_stops_the_build(self):
        with self.assertRaises(self.build.BuildError):
            self.build.grid_vertex((180.5, 60.0, 0.0), self.plan.corner)

    # Heights.
    def test_the_valley_view_descends_and_the_rocky_land_rises_behind_the_barn(self):
        layout = self.build.Layout.SHEET
        (west_x, west_y), (valley_x, valley_y) = layout["valley"]
        downhill = [
            self.farm_height(round(west_x + fraction * (valley_x - west_x)),
                             round(west_y + fraction * (valley_y - west_y)))
            for fraction in (0, 0.25, 0.5, 0.75, 1)
        ]
        self.assertEqual(downhill, sorted(downhill, reverse=True))
        self.assertGreater(downhill[0] - downhill[-1], 2)

        barn_x, barn_y = layout["buildings"]["barn"]["center"]
        rock_heights = [self.farm_height(round(x), round(y)) for x, y, _ in layout["rocks"]]
        self.assertGreater(max(rock_heights), self.farm_height(barn_x, barn_y))

    def test_working_footprints_and_the_gate_approach_keep_their_elevations(self):
        layout = self.build.Layout.SHEET
        for key, building in layout["buildings"].items():
            x, y = building["center"]
            width, depth = building["size"]
            if key == "cottage":
                # Enclose the rotated footprint so all four corners stay on the flat pad.
                width = depth = math.hypot(width, depth)
            expected_height = 1.8 if key == "barn" else 0
            for row in range(math.ceil(y - depth / 2), math.floor(y + depth / 2) + 1):
                for column in range(math.ceil(x - width / 2), math.floor(x + width / 2) + 1):
                    self.assertAlmostEqual(self.farm_height(column, row), expected_height, places=2,
                                           msg=(key, column, row))

        for x, y, width, depth in layout["fields"].values():
            for row in range(y, y + depth + 1):
                for column in range(x, x + width + 1):
                    self.assertEqual(self.farm_height(column, row), 0, (column, row))

        for landmark in ("well", "spring", "pear"):
            self.assertEqual(self.farm_height(*layout["landmarks"][landmark]), 0, landmark)
        gate_x, gate_y = layout["landmarks"]["gate"]
        for x in range(gate_x - 2, gate_x + 3):
            for y in range(gate_y - 2, gate_y + 3):
                self.assertEqual(self.farm_height(x, y), 0, (x, y))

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

    def test_bare_aprons_and_the_new_well_path(self):
        for x, y in ((36, 33), (38, 51), (46, 59), (109, 57)):
            for layer in ("DeadGrass", "Rubble"):
                self.assertEqual(self.plan.weights[layer][self.farm_index(x, y)], 0)
        # The well sits on a blended dirt spur, outside the bare pads.
        path_dirt = self.plan.weights["PathDirt"]
        self.assertGreater(path_dirt[self.farm_index(39, 43)], 200)
        self.assertEqual(path_dirt[self.farm_index(45, 36)], 0)

    def test_the_path_cores_follow_the_layout_and_blend_into_the_gate_shoulder(self):
        layout = self.build.Layout.SHEET
        path_dirt = self.plan.weights["PathDirt"]
        for path in layout["paths"]:
            for x, y in path["points"]:
                if int(x) == x and int(y) == y:
                    self.assertGreaterEqual(path_dirt[self.farm_index(int(x), int(y))],
                                            int(255 * path["strength"]), (x, y))

        x, y = layout["landmarks"]["gate"]
        core, shoulder, verge = [path_dirt[self.farm_index(x + offset, y)] for offset in (0, 2, 3)]
        self.assertGreater(core, shoulder)
        self.assertGreater(shoulder, verge)
        self.assertEqual(verge, 0)

    def test_a_path_crossing_the_landscape_edge_keeps_only_its_in_bounds_paint(self):
        size = self.size
        inside = (size - 2, size - 2)
        path = {"points": [inside, (size + 2, size + 2)], "width": 2, "strength": 1}
        paint = self.build.path_weights([path], (0.5,) * (size * size), (0, 0))
        self.assertEqual(paint[inside], path["strength"])
        self.assertTrue(all(0 <= x < size and 0 <= y < size for x, y in paint))

    def test_rocky_shelf_paint_feathers_out_along_the_north_slope(self):
        rubble = self.plan.weights["Rubble"]
        # A metre-spaced transect crosses the northern lip of the quarry.
        transect = [rubble[self.farm_index(95, y)] for y in range(1, 13)]
        self.assertGreater(max(transect) - min(transect), 64)
        self.assertLess(max(abs(a - b) for a, b in zip(transect, transect[1:])), 128, transect)

    def test_approved_map_is_a_no_op_on_first_rerun(self):
        material = self.build.MATERIAL_PATH + "." + self.build.MATERIAL_NAME
        grass = [("DeadGrass", self.build.GROUND_FOLDER + "/LGT_DeadGrass.LGT_DeadGrass")]
        self.assertEqual(self.build.plan_hash(self.plan, material, grass), "caadc3fb0199")

    def test_quantising_keeps_a_sum_of_255_and_a_zero_a_zero(self):
        for fractions in ([0.25, 0.25, 0.25, 0.25], [1.0, 0.0, 0.0, 0.0], [0.333333, 0.0, 0.333333, 0.333334],
                          [0.5, 0.0, 0.1, 0.4]):
            result = self.build.quantise(fractions)
            self.assertEqual(sum(result), 255, fractions)
            self.assertTrue(all(value == 0 for value, fraction in zip(result, fractions) if fraction == 0.0), fractions)

    def test_the_same_inputs_give_the_same_plan(self):
        again = self.build.plan_landscape(self.facts)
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


if __name__ == "__main__":
    unittest.main()
