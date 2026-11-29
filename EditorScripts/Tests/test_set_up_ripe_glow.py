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
            ["RipeGlowDayStrength", "RipeGlowMin", "RipeGlowNightScale", "RipeGlowPeriod", "RipeGlowRimExponent"],
        )

    def test_the_glow_is_dimmer_at_night_and_the_pulse_never_goes_dark(self):
        scalars = self.script.SCALARS
        self.assertTrue(0.0 < scalars["RipeGlowNightScale"] < 1.0)
        self.assertTrue(0.0 < scalars["RipeGlowMin"] < 1.0)
        self.assertTrue(scalars["RipeGlowPeriod"] > 0.0)

    def test_the_custom_data_index_is_the_cplusplus_one(self):
        self.assertEqual(self.script.RIPE_GLOW_CUSTOM_DATA_INDEX, 5)


if __name__ == "__main__":
    unittest.main()
