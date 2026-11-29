# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for SetUpRipeGlow.py's planning, with a stand-in unreal module."""

import importlib.util
from pathlib import Path
import sys
import unittest
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "SetUpRipeGlow.py"


def load_script():
    fake_unreal = mock.MagicMock()
    fake_unreal.log = lambda message: None
    fake_unreal.log_error = lambda message: None
    with mock.patch.dict(sys.modules, {"unreal": fake_unreal}):
        spec = importlib.util.spec_from_file_location("set_up_ripe_glow", SCRIPT_PATH)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    return module


class EmissivePlanTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_connects_when_nothing_feeds_the_emissive(self):
        self.assertEqual(self.script.emissive_plan(False, False, False), "connect")

    def test_adds_when_something_else_feeds_it(self):
        self.assertEqual(self.script.emissive_plan(False, False, True), "add")

    def test_keeps_when_the_glow_is_the_input(self):
        self.assertEqual(self.script.emissive_plan(True, False, True), "keep")

    def test_keeps_when_the_glow_already_feeds_an_add(self):
        self.assertEqual(self.script.emissive_plan(False, True, True), "keep")


class ColourTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_the_ripe_colour_is_a_warm_cream_in_linear_space(self):
        red, green, blue = self.script.srgb_to_linear(self.script.RIPE_GLOW_COLOR_HEX)
        self.assertAlmostEqual(red, 1.0, places=3)
        self.assertAlmostEqual(green, 0.745, places=2)
        self.assertAlmostEqual(blue, 0.39, places=2)

    def test_black_and_white_are_the_ends(self):
        self.assertEqual(self.script.srgb_to_linear("000000"), (0.0, 0.0, 0.0))
        self.assertEqual(self.script.srgb_to_linear("FFFFFF"), (1.0, 1.0, 1.0))

    def test_refuses_a_colour_that_isnt_six_digits(self):
        with self.assertRaises(RuntimeError):
            self.script.srgb_to_linear("FFF")


class TuningTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_the_parameters_are_the_guides(self):
        self.assertEqual(
            sorted(self.script.SCALARS),
            ["MutatedGlowDayStrength", "MutatedGlowMin", "MutatedGlowPeriod", "RipeGlowDayStrength", "RipeGlowMin",
             "RipeGlowNightScale", "RipeGlowPeriod", "RipeGlowRimExponent"],
        )

    def test_the_glow_is_dimmer_at_night_and_the_pulse_never_goes_dark(self):
        scalars = self.script.SCALARS
        self.assertTrue(0.0 < scalars["RipeGlowNightScale"] < 1.0)
        self.assertTrue(0.0 < scalars["RipeGlowMin"] < 1.0)
        self.assertTrue(scalars["RipeGlowPeriod"] > 0.0)

    def test_the_custom_data_index_is_the_cplusplus_one(self):
        self.assertEqual(self.script.RIPE_GLOW_CUSTOM_DATA_INDEX, 5)

    def test_the_mutated_custom_data_index_is_the_cplusplus_one(self):
        self.assertEqual(self.script.MUTATED_GLOW_CUSTOM_DATA_INDEX, 6)

    def test_the_mutated_defaults_are_the_designs(self):
        scalars = self.script.SCALARS
        self.assertEqual(scalars["MutatedGlowDayStrength"], 4.5)
        self.assertEqual(scalars["MutatedGlowMin"], 0.25)
        self.assertEqual(scalars["MutatedGlowPeriod"], 3.6)
        self.assertEqual(self.script.MUTATED_GLOW_COLOR_HEX, "D63A9C")

    def test_the_mutated_pulse_is_slower_and_deeper_than_the_ripe_one(self):
        scalars = self.script.SCALARS
        self.assertGreater(scalars["MutatedGlowPeriod"], scalars["RipeGlowPeriod"])
        self.assertLess(scalars["MutatedGlowMin"], scalars["RipeGlowMin"])

    def test_the_mutated_colour_is_magenta_in_linear_space(self):
        red, green, blue = self.script.srgb_to_linear(self.script.MUTATED_GLOW_COLOR_HEX)
        self.assertAlmostEqual(red, 0.67, places=2)
        self.assertAlmostEqual(green, 0.04, places=2)
        self.assertAlmostEqual(blue, 0.33, places=2)


class IsFunctionCurrentTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def fake_function(self, mutated_period=None):
        defaults = {name: value for name, value in self.script.SCALARS.items()}
        if mutated_period is not None:
            defaults["MutatedGlowPeriod"] = mutated_period
        defaults[self.script.COLOR_PARAMETER] = self.script.srgb_to_linear(self.script.RIPE_GLOW_COLOR_HEX)
        defaults[self.script.MUTATED_COLOR_PARAMETER] = self.script.srgb_to_linear(self.script.MUTATED_GLOW_COLOR_HEX)
        function = mock.MagicMock()
        function.get_editor_property.return_value = self.script.DESCRIPTION
        return function, defaults

    def test_current_when_every_default_matches(self):
        function, defaults = self.fake_function()
        with mock.patch.object(self.script, "function_defaults", return_value=defaults):
            self.assertTrue(self.script.is_function_current(function))

    def test_not_current_when_a_mutated_default_differs(self):
        function, defaults = self.fake_function(mutated_period=2.4)
        with mock.patch.object(self.script, "function_defaults", return_value=defaults):
            self.assertFalse(self.script.is_function_current(function))

    def test_not_current_when_the_mutated_colour_is_missing(self):
        function, defaults = self.fake_function()
        del defaults[self.script.MUTATED_COLOR_PARAMETER]
        with mock.patch.object(self.script, "function_defaults", return_value=defaults):
            self.assertFalse(self.script.is_function_current(function))


class ClearOverridesTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def entry(self, name):
        info = mock.MagicMock()
        info.get_editor_property.return_value = name
        item = mock.MagicMock()
        item.get_editor_property.return_value = info
        return item

    def test_drops_only_the_named_parameters(self):
        glow, other = self.entry("RipeGlowColor"), self.entry("BaseColor")
        kept = self.script.without_parameters([glow, other], {"RipeGlowColor"})
        self.assertEqual(kept, [other])


if __name__ == "__main__":
    unittest.main()
