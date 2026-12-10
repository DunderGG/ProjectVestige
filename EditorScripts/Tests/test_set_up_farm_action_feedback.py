# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the particle part of SetUpFarmActionFeedback.py, with a stand-in unreal module: the order of its
calls to the burst library, what it saves, and what it does when the library refuses. What the library itself does needs the
real editor and is in editor_burst_effects.py."""

import importlib.util
import json
import math
from pathlib import Path
import sys
import unittest
from unittest import mock


SCRIPT_PATH = Path(__file__).resolve().parents[1] / "SetUpFarmActionFeedback.py"


class Failed(RuntimeError):
    """What the stand-in's failure raises, as Shared.fail raises RuntimeError."""


def load_script():
    """The script as a module with its final main() call left out, so its functions run one at a time."""
    source = SCRIPT_PATH.read_text(encoding="utf-8")
    assert source.rstrip().endswith("main()"), "the script's last line is no longer main()"
    source = source.rstrip()[: -len("main()")]
    fake_unreal = mock.MagicMock()
    fake_unreal.Paths.project_dir.return_value = "C:/Project/"
    fake_unreal.log = lambda message: None
    fake_unreal.log_error = lambda message: None
    with mock.patch.dict(sys.modules, {"unreal": fake_unreal}):
        module = importlib.util.module_from_spec(importlib.util.spec_from_loader("set_up_farm_action_feedback", loader=None))
        module.__file__ = str(SCRIPT_PATH)
        exec(compile(source, str(SCRIPT_PATH), "exec"), module.__dict__)
    return module, fake_unreal


def once_description(emitters):
    """A DescribeNiagaraSystem result for a system that plays once, with the given emitter names."""
    def module(name, inputs):
        return {"name": name, "inputs": [{"name": key, "value": "Enum X::NewEnumerator1 = " + value} for key, value in inputs]}

    return {
        "system_scripts": [{"modules": [module("SystemState", [("Loop Behavior", "Once")])]}],
        "emitters": [
            {"name": name, "scripts": [{"modules": [module("EmitterState", [("Life Cycle Mode", "Self"), ("Loop Behavior", "Once")])]}]}
            for name in emitters
        ],
    }


class BurstTableTests(unittest.TestCase):
    def setUp(self):
        self.script, _ = load_script()

    def test_there_is_one_system_for_each_farm_action_with_its_cue_notify(self):
        systems = [name for name, _ in self.script.BURSTS]
        self.assertEqual(
            systems, ["NS_Farm_Till", "NS_Farm_Plant", "NS_Farm_Water", "NS_Farm_Harvest", "NS_Farm_ClearWithered"])
        self.assertEqual(sorted(notify[3] for notify in self.script.NOTIFIES), sorted(systems))

    def test_the_till_and_the_plant_have_a_dust_puff_and_every_other_system_has_one_emitter(self):
        rows = dict(self.script.BURSTS)
        self.assertEqual([row.name for row in rows["NS_Farm_Till"]], ["Clods", "Dust"])
        self.assertEqual([row.name for row in rows["NS_Farm_Plant"]], ["Seeds", "Dust"])
        for name in ("NS_Farm_Till", "NS_Farm_Plant"):
            self.assertEqual(rows[name][1].material, self.script.DUST_MATERIAL, name)
        for name, emitters in rows.items():
            if name not in ("NS_Farm_Till", "NS_Farm_Plant"):
                self.assertEqual(len(emitters), 1, name)
                self.assertEqual(emitters[0].material, self.script.BIT_MATERIAL, name)

    def test_no_particle_lives_longer_than_the_designs_limit(self):
        for name, emitters in self.script.BURSTS:
            for row in emitters:
                self.assertLessEqual(row.life[1], 0.8, name + " " + row.name)
                self.assertGreater(row.life[0], 0.0, name + " " + row.name)
                self.assertLessEqual(row.life[0], row.life[1], name + " " + row.name)

    def test_every_row_has_its_ranges_in_order_and_a_particle_to_spawn(self):
        for name, emitters in self.script.BURSTS:
            for row in emitters:
                self.assertGreaterEqual(row.count, 1, name + " " + row.name)
                self.assertLessEqual(row.speed[0], row.speed[1], name + " " + row.name)
                self.assertLessEqual(row.size[0], row.size[1], name + " " + row.name)
                self.assertLessEqual(row.gravity, 0.0, name + " " + row.name)

    @staticmethod
    def farthest_reach_cm(row):
        """An upper estimate of how far a bit gets from the tile, sideways and up, in cm.

        A bit leaves at the fastest speed, at the cone's edge, and lives the longest. Drag slows it as
        v(t) = v0 * e^(-drag * t), so the sideways distance is v0 * sin(cone) * (1 - e^(-drag * life)) / drag (no drag:
        v0 * sin(cone) * life). Gravity doesn't act sideways. Up, the same with gravity g (negative) pulling towards its
        terminal speed g / drag: y(t) = start + (g / drag) * t + (v0 - g / drag) * (1 - e^(-drag * t)) / drag, whose
        highest value over the life is taken. The size of the sprite isn't counted.
        """
        speed, life, drag = row.speed[1], row.life[1], row.drag
        sideways_speed = speed * math.sin(math.radians(row.cone))
        if drag > 0.0:
            sideways = sideways_speed * (1.0 - math.exp(-drag * life)) / drag
        else:
            sideways = sideways_speed * life
        terminal = row.gravity / drag if drag > 0.0 else 0.0
        up = 0.0
        steps = 100
        for step in range(steps + 1):
            t = life * step / steps
            if drag > 0.0:
                height = terminal * t + (speed - terminal) * (1.0 - math.exp(-drag * t)) / drag
            else:
                height = speed * t + 0.5 * row.gravity * t * t
            up = max(up, height)
        return sideways, row.start + up

    def test_every_rows_reach_stays_inside_the_fixed_bounds(self):
        extent_x, extent_y, extent_z = self.script.BOUNDS_EXTENT_CM
        for name, emitters in self.script.BURSTS:
            for row in emitters:
                sideways, up = self.farthest_reach_cm(row)
                self.assertLessEqual(sideways, min(extent_x, extent_y), name + " " + row.name + " sideways")
                self.assertLessEqual(up, extent_z, name + " " + row.name + " up")

    def test_the_reach_estimate_grows_with_speed_and_shrinks_with_drag(self):
        row = self.script.BURSTS[0][1][0]
        faster = row._replace(speed=(row.speed[0], row.speed[1] * 2.0))
        draggier = row._replace(drag=row.drag * 4.0)
        self.assertGreater(self.farthest_reach_cm(faster)[0], self.farthest_reach_cm(row)[0])
        self.assertLess(self.farthest_reach_cm(draggier)[0], self.farthest_reach_cm(row)[0])
        # The retune the reviewer found: the till's clods once reached about 135 cm sideways, outside the old 75 cm bounds.
        self.assertGreater(self.farthest_reach_cm(row)[0], 75.0)

    def test_emitter_names_are_unique_within_a_system(self):
        for name, emitters in self.script.BURSTS:
            names = [row.name for row in emitters]
            self.assertEqual(len(names), len(set(names)), name)

    def test_the_effect_type_is_the_designs(self):
        self.assertEqual(self.script.CULL_DISTANCE_CM, 2000.0)
        self.assertEqual(self.script.MAX_INSTANCES, 8)
        self.assertEqual(self.script.LOW_SPAWN_COUNT_SCALE, 0.5)
        self.assertEqual(self.script.BOUNDS_EXTENT_CM, (180.0, 180.0, 230.0))


class ColourTests(unittest.TestCase):
    def setUp(self):
        self.script, self.unreal = load_script()
        self.unreal.LinearColor.side_effect = lambda *channels: channels

    def test_black_and_white_are_the_ends_and_alpha_passes_through(self):
        self.assertEqual(self.script.linear_colour("000000", 0.5), (0.0, 0.0, 0.0, 0.5))
        self.assertEqual(self.script.linear_colour("FFFFFF", 1.0), (1.0, 1.0, 1.0, 1.0))

    def test_a_mid_grey_is_darker_in_linear_space(self):
        red, green, blue, alpha = self.script.linear_colour("808080", 1.0)
        self.assertAlmostEqual(red, 0.2158, places=3)
        self.assertEqual(red, green)
        self.assertEqual(red, blue)

    def test_the_dark_end_uses_the_linear_segment(self):
        red, _, _, _ = self.script.linear_colour("0A0000", 1.0)
        self.assertAlmostEqual(red, (10 / 255.0) / 12.92, places=6)


class PlaysOnceTests(unittest.TestCase):
    def setUp(self):
        self.script, self.unreal = load_script()
        self.library = mock.MagicMock()
        self.script.BURST_LIBRARY = self.library
        self.system = mock.MagicMock()
        self.system.get_name.return_value = "NS_Test"

    def describe_as(self, description):
        self.library.describe_niagara_system.return_value = None if description is None else json.dumps(description)

    def test_a_system_that_plays_once_passes(self):
        self.describe_as(once_description(["Clods", "Dust"]))
        self.script.check_plays_once(self.system, ["Clods", "Dust"])

    def test_a_looping_system_fails(self):
        description = once_description(["Clods"])
        description["system_scripts"][0]["modules"][0]["inputs"][0]["value"] = "Enum X::NewEnumerator0 = Infinite"
        self.describe_as(description)
        with self.assertRaisesRegex(RuntimeError, "doesn't play once"):
            self.script.check_plays_once(self.system, ["Clods"])

    def test_a_looping_emitter_fails(self):
        description = once_description(["Clods"])
        description["emitters"][0]["scripts"][0]["modules"][0]["inputs"][1]["value"] = "Enum X::NewEnumerator0 = Infinite"
        self.describe_as(description)
        with self.assertRaisesRegex(RuntimeError, "doesn't play once"):
            self.script.check_plays_once(self.system, ["Clods"])

    def test_an_emitter_on_the_systems_life_cycle_fails(self):
        description = once_description(["Clods"])
        description["emitters"][0]["scripts"][0]["modules"][0]["inputs"][0]["value"] = "Enum X::NewEnumerator0 = System"
        self.describe_as(description)
        with self.assertRaisesRegex(RuntimeError, "doesn't play once"):
            self.script.check_plays_once(self.system, ["Clods"])

    def test_a_missing_state_module_fails(self):
        description = once_description(["Clods"])
        description["emitters"][0]["scripts"] = []
        self.describe_as(description)
        with self.assertRaisesRegex(RuntimeError, "doesn't play once"):
            self.script.check_plays_once(self.system, ["Clods"])

    def test_an_emitter_the_table_doesnt_name_fails(self):
        self.describe_as(once_description(["Clods", "Extra"]))
        with self.assertRaisesRegex(RuntimeError, "doesn't play once"):
            self.script.check_plays_once(self.system, ["Clods"])

    def test_a_description_the_library_refuses_stops_the_script(self):
        self.describe_as(None)
        with self.assertRaisesRegex(RuntimeError, "DescribeNiagaraSystem failed"):
            self.script.check_plays_once(self.system, ["Clods"])


class SetUpEffectsTests(unittest.TestCase):
    def setUp(self):
        self.script, self.unreal = load_script()
        self.calls = []
        self.saved = []
        self.library = mock.MagicMock()
        self.library.make_burst_effect_type.side_effect = self.make_effect_type
        self.library.make_burst_system.side_effect = self.make_system
        self.library.describe_niagara_system.side_effect = lambda system: json.dumps(
            once_description([row.name for name, rows in self.script.BURSTS if name == system.name for row in rows]))
        self.script.BURST_LIBRARY = self.library
        self.effect_type_result = True
        self.system_results = {}
        self.script.save = self.saved.append
        self.script.set_up_particle_material = lambda name, translucent: mock.MagicMock(name=name)
        self.script.make_directory = lambda path: None
        self.script.make_emitter_spec = lambda row, materials: row.name
        self.unreal.load_object.side_effect = self.load_object
        self.unreal.VestigeBurstSystemSpec.side_effect = lambda: mock.MagicMock()

    def load_object(self, outer, path):
        asset = mock.MagicMock()
        asset.name = path.rsplit(".", 1)[-1]
        asset.get_name.return_value = asset.name
        return asset

    def make_effect_type(self, path, spec):
        self.calls.append(("effect type", path))
        return self.effect_type_result

    def make_system(self, path, spec, rebuild):
        name = path.rsplit("/", 1)[-1]
        self.calls.append(("system", name))
        return self.system_results.get(name, False)

    def test_the_effect_type_is_made_before_the_systems_which_come_in_table_order(self):
        self.script.set_up_effects()
        self.assertEqual(self.calls[0][0], "effect type")
        self.assertEqual([name for kind, name in self.calls if kind == "system"], [name for name, _ in self.script.BURSTS])

    def test_the_systems_are_made_under_the_effects_folder(self):
        self.script.set_up_effects()
        self.assertEqual(self.calls[0], ("effect type", "/Game/Vestige/Effects/FarmActions/NET_FarmAction"))

    def test_nothing_is_saved_when_the_library_reports_no_change(self):
        self.effect_type_result = False
        self.script.set_up_effects()
        self.assertEqual(self.saved, [])

    def test_only_what_the_library_reports_changed_is_saved(self):
        self.effect_type_result = False
        self.system_results = {"NS_Farm_Plant": True, "NS_Farm_Harvest": True}
        self.script.set_up_effects()
        self.assertEqual([asset.name for asset in self.saved], ["NS_Farm_Plant", "NS_Farm_Harvest"])

    def test_a_changed_effect_type_is_saved_before_the_systems_that_use_it(self):
        self.effect_type_result = True
        self.system_results = {"NS_Farm_Till": True}
        self.script.set_up_effects()
        self.assertEqual([asset.name for asset in self.saved], ["NET_FarmAction", "NS_Farm_Till"])

    def test_a_refused_effect_type_stops_before_any_system_and_saves_nothing(self):
        self.effect_type_result = None
        with self.assertRaisesRegex(RuntimeError, "MakeBurstEffectType failed"):
            self.script.set_up_effects()
        self.assertEqual([kind for kind, _ in self.calls], ["effect type"])
        self.assertEqual(self.saved, [])

    def test_a_refused_system_stops_the_run_and_it_and_the_later_ones_are_not_saved(self):
        self.effect_type_result = False
        self.system_results = {"NS_Farm_Till": True, "NS_Farm_Plant": None, "NS_Farm_Water": True}
        with self.assertRaisesRegex(RuntimeError, "MakeBurstSystem failed for .*NS_Farm_Plant"):
            self.script.set_up_effects()
        self.assertEqual([name for kind, name in self.calls if kind == "system"], ["NS_Farm_Till", "NS_Farm_Plant"])
        self.assertEqual([asset.name for asset in self.saved], ["NS_Farm_Till"])

    def test_a_system_that_would_loop_isnt_saved(self):
        self.effect_type_result = False
        self.system_results = {"NS_Farm_Till": True}
        self.library.describe_niagara_system.side_effect = lambda system: json.dumps(
            once_description(["Clods"]))  # the till has two emitters, so this one's table doesn't match
        with self.assertRaisesRegex(RuntimeError, "doesn't play once"):
            self.script.set_up_effects()
        self.assertEqual(self.saved, [])

    def test_the_rebuild_switch_reaches_the_library(self):
        self.script.REBUILD_BURSTS = True
        self.script.set_up_effects()
        rebuilds = {call.args[2] for call in self.library.make_burst_system.call_args_list}
        self.assertEqual(rebuilds, {True})


class NotifyEntryTests(unittest.TestCase):
    def setUp(self):
        self.script, _ = load_script()

    def entry(self, asset, spawn=False, placement=False):
        item = mock.MagicMock()
        values = {"niagara_system": asset, "override_spawn_condition": spawn, "override_placement_info": placement}
        item.get_editor_property.side_effect = values.__getitem__
        return item

    def test_one_entry_of_the_asset_with_the_defaults_is_what_the_notify_should_hold(self):
        system = object()
        self.assertTrue(self.script.has_only([self.entry(system)], "niagara_system", system))

    def test_another_asset_is_not(self):
        self.assertFalse(self.script.has_only([self.entry(object())], "niagara_system", object()))

    def test_two_entries_are_not(self):
        system = object()
        self.assertFalse(self.script.has_only([self.entry(system), self.entry(system)], "niagara_system", system))

    def test_no_entries_are_not(self):
        self.assertFalse(self.script.has_only([], "niagara_system", object()))

    def test_an_overridden_condition_or_placement_is_not(self):
        system = object()
        self.assertFalse(self.script.has_only([self.entry(system, spawn=True)], "niagara_system", system))
        self.assertFalse(self.script.has_only([self.entry(system, placement=True)], "niagara_system", system))


if __name__ == "__main__":
    unittest.main()
