# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for SetUpLevelLook.py's planning helpers, with a stand-in unreal module."""

import importlib.util
from pathlib import Path
import sys
import types
import unittest
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "SetUpLevelLook.py"


class FakeColor:
    def __init__(self, r=0.0, g=0.0, b=0.0, a=1.0):
        self.r, self.g, self.b, self.a = r, g, b, a


class FakeTarget:
    def __init__(self, **properties):
        self.properties = dict(properties)

    def get_editor_property(self, name):
        return self.properties[name]

    def set_editor_property(self, name, value):
        self.properties[name] = value


def load_script():
    fake_unreal = types.ModuleType("unreal")
    fake_unreal.log = lambda message: None
    fake_unreal.log_error = lambda message: None
    fake_unreal.LinearColor = FakeColor
    fake_unreal.AutoExposureMethod = types.SimpleNamespace(AEM_HISTOGRAM="histogram")
    with mock.patch.dict(sys.modules, {"unreal": fake_unreal}):
        spec = importlib.util.spec_from_file_location("set_up_level_look", SCRIPT_PATH)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    return module


class LookOverridesTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def names(self, **kwargs):
        return [name for name, _value in self.script.look_overrides(**kwargs)]

    def test_overrides_only_the_method_the_speeds_and_the_vignette_without_a_range(self):
        self.assertEqual(
            self.names(),
            ["auto_exposure_method", "auto_exposure_speed_up", "auto_exposure_speed_down", "vignette_intensity"],
        )

    def test_a_range_adds_the_two_limits(self):
        wanted = dict(self.script.look_overrides(min_ev100=-3.7, max_ev100=1.1))
        self.assertEqual(wanted["auto_exposure_min_brightness"], -3.7)
        self.assertEqual(wanted["auto_exposure_max_brightness"], 1.1)

    def test_never_overrides_the_bias_bloom_flares_or_motion_blur(self):
        names = self.names(min_ev100=-3.7, max_ev100=1.1)
        for forbidden in ("auto_exposure_bias", "bloom_intensity", "lens_flare_intensity", "motion_blur_amount"):
            self.assertNotIn(forbidden, names)

    def test_the_floor_is_at_least_four_stops_under_the_ceiling(self):
        # Max is noon + 1 and the floor noon - 3, or lower when the night needs it (the script's comment).
        self.assertLessEqual(self.script.MIN_EV100, self.script.MAX_EV100 - 4.0)


class StrayOverridesTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_finds_override_flags_that_are_not_wanted(self):
        names = ["override_auto_exposure_bias", "override_vignette_intensity", "vignette_intensity", "bloom"]
        self.assertEqual(
            self.script.stray_overrides(names, ["vignette_intensity"]), ["override_auto_exposure_bias"]
        )

    def test_nothing_stray_when_only_wanted_flags_exist(self):
        self.assertEqual(self.script.stray_overrides(["override_a", "a"], ["a"]), [])


class DiffersTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_floats_compare_with_a_tolerance(self):
        self.assertFalse(self.script.differs(0.25000001, 0.25))
        self.assertTrue(self.script.differs(0.4, 0.25))

    def test_colours_compare_by_channel(self):
        self.assertFalse(self.script.differs(FakeColor(0.0, 0.0, 0.0, 1.0), FakeColor(0.0, 0.0, 0.0, 1.0)))
        self.assertTrue(self.script.differs(FakeColor(0.1, 0.0, 0.0, 1.0), FakeColor(0.0, 0.0, 0.0, 1.0)))

    def test_other_values_compare_for_equality(self):
        self.assertFalse(self.script.differs(True, True))
        self.assertTrue(self.script.differs(True, False))


class ConflictTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_an_unbound_volume_conflicts(self):
        self.assertIsNotNone(self.script.conflict_with_the_look(True, True, False))

    def test_a_bound_volume_that_overrides_the_bias_conflicts(self):
        self.assertIn("exposure bias", self.script.conflict_with_the_look(True, False, True))

    def test_a_component_that_overrides_the_bias_conflicts(self):
        self.assertIsNotNone(self.script.conflict_with_the_look(False, False, True))

    def test_a_bound_volume_that_leaves_the_bias_alone_is_fine(self):
        self.assertIsNone(self.script.conflict_with_the_look(True, False, False))


class ChangesTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def test_counts_only_values_that_differ(self):
        target = FakeTarget(fog_density=0.0436, bloom=True)
        changes = self.script.Changes()
        changes.set(target, "fog_density", 0.011, "density")
        changes.set(target, "bloom", True, "bloom")
        self.assertEqual(changes.count, 1)
        self.assertEqual(target.properties["fog_density"], 0.011)

    def test_a_rerun_changes_nothing(self):
        target = FakeTarget(fog_density=0.0436)
        first = self.script.Changes()
        first.set(target, "fog_density", 0.011, "density")
        second = self.script.Changes()
        second.set(target, "fog_density", 0.011, "density")
        self.assertEqual((first.count, second.count), (1, 0))


if __name__ == "__main__":
    unittest.main()
