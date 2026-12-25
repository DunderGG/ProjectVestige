# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for SetUpDrySoil.py's values, with a stand-in unreal module."""

import importlib.util
from pathlib import Path
import sys
import unittest
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "SetUpDrySoil.py"


def load_script():
    fake_unreal = mock.MagicMock()
    fake_unreal.log = lambda message: None
    fake_unreal.log_error = lambda message: None
    with mock.patch.dict(sys.modules, {"unreal": fake_unreal}):
        spec = importlib.util.spec_from_file_location("set_up_dry_soil", SCRIPT_PATH)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    return module


class TuningTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_the_custom_data_indices_are_the_cplusplus_ones(self):
        self.assertEqual(self.script.WATER_CUSTOM_DATA_INDEX, 3)
        self.assertEqual(self.script.CONTAMINATION_CUSTOM_DATA_INDEX, 4)

    def test_one_watering_is_about_four_fifths_of_the_way_to_soaked(self):
        self.assertAlmostEqual(0.5 ** self.script.SCALARS["WaterColorExponent"], 0.8, delta=0.02)

    def test_the_cracks_and_the_dimmed_magenta_are_partial(self):
        for name in ("DryCrackStrength", "DryCrackContaminatedScale", "ContaminationDryBrightness"):
            self.assertTrue(0.0 < self.script.SCALARS[name] < 1.0, name)


if __name__ == "__main__":
    unittest.main()
