# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for SetUpCropThirst.py's planning, with a stand-in unreal module."""

import importlib.util
from pathlib import Path
import sys
import unittest
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "SetUpCropThirst.py"


def load_script():
    fake_unreal = mock.MagicMock()
    fake_unreal.log = lambda message: None
    fake_unreal.log_error = lambda message: None
    with mock.patch.dict(sys.modules, {"unreal": fake_unreal}):
        spec = importlib.util.spec_from_file_location("set_up_crop_thirst", SCRIPT_PATH)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    return module


class WiringPlanTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_keeps_when_the_call_feeds_base_color(self):
        self.assertEqual(self.script.wiring_plan(True, True), "keep")

    def test_inserts_when_there_is_no_call(self):
        self.assertEqual(self.script.wiring_plan(False, False), "insert")

    def test_refuses_when_a_call_exists_but_something_else_feeds_base_color(self):
        self.assertEqual(self.script.wiring_plan(False, True), "refuse")


class TuningTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_the_parameters_are_the_guides(self):
        self.assertEqual(sorted(self.script.SCALARS), ["ThirstBrightness", "ThirstDesaturation", "ThirstTintAmount"])

    def test_the_custom_data_index_is_the_cplusplus_one(self):
        self.assertEqual(self.script.THIRST_CUSTOM_DATA_INDEX, 7)

    def test_the_look_is_partial_and_darkens(self):
        scalars = self.script.SCALARS
        self.assertTrue(0.0 < scalars["ThirstDesaturation"] < 1.0)
        self.assertTrue(0.0 < scalars["ThirstTintAmount"] < 1.0)
        self.assertTrue(0.0 < scalars["ThirstBrightness"] < 1.0)

    def test_the_tint_is_an_olive_no_redder_than_it_is_green(self):
        red, green, blue = self.script.srgb_to_linear(self.script.TINT_HEX)
        self.assertGreaterEqual(green, red)
        self.assertGreater(red, blue)

    def test_refuses_a_colour_that_isnt_six_digits(self):
        with self.assertRaises(RuntimeError):
            self.script.srgb_to_linear("FFF")


class IsFunctionCurrentTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def fake_function(self, brightness=None):
        defaults = dict(self.script.SCALARS)
        if brightness is not None:
            defaults["ThirstBrightness"] = brightness
        defaults[self.script.TINT_PARAMETER] = self.script.srgb_to_linear(self.script.TINT_HEX)
        function = mock.MagicMock()
        function.get_editor_property.return_value = self.script.DESCRIPTION
        return function, defaults

    def test_current_when_every_default_matches(self):
        function, defaults = self.fake_function()
        with mock.patch.object(self.script, "function_defaults", return_value=defaults):
            self.assertTrue(self.script.is_function_current(function))

    def test_not_current_when_a_default_differs(self):
        function, defaults = self.fake_function(brightness=1.5)
        with mock.patch.object(self.script, "function_defaults", return_value=defaults):
            self.assertFalse(self.script.is_function_current(function))

    def test_not_current_when_the_tint_is_missing(self):
        function, defaults = self.fake_function()
        del defaults[self.script.TINT_PARAMETER]
        with mock.patch.object(self.script, "function_defaults", return_value=defaults):
            self.assertFalse(self.script.is_function_current(function))


if __name__ == "__main__":
    unittest.main()
