# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for the farmer's set-up (EditorScripts/SetUpFarmer.py): in which order it saves, and what stops it."""

import importlib.util
import sys
import unittest
from pathlib import Path
from unittest import mock


PROJECT_DIR = Path(__file__).resolve().parents[2]
SCRIPT_PATH = PROJECT_DIR / "EditorScripts" / "SetUpFarmer.py"


class SetUpFarmerTests(unittest.TestCase):
    def setUp(self):
        self.unreal = mock.MagicMock()
        self.unreal.Paths.convert_relative_path_to_full.return_value = str(PROJECT_DIR)
        self.unreal.Texture = type("Texture", (), {})
        modules = mock.patch.dict(sys.modules, {"unreal": self.unreal})
        modules.start()
        self.addCleanup(modules.stop)  # Also forgets the modules the script imported against the stand-in.
        # A package an earlier test imported would hand the script modules bound to that test's stand-in.
        for name in [name for name in sys.modules if name.split(".")[0] == "EditorScripts"]:
            del sys.modules[name]
        path = mock.patch.object(sys, "path", list(sys.path))
        path.start()
        self.addCleanup(path.stop)
        spec = importlib.util.spec_from_file_location("set_up_farmer_under_test", SCRIPT_PATH)
        self.script = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.script)
        self.events = []

    def run_main(self, idle_answers, is_player_right=False):
        """Runs main, noting what it loads and saves. idle_answers is what the saved ABP_Farmer says, each time it is read."""
        script = self.script
        shared = script.Shared
        hair = mock.MagicMock()
        with mock.patch.object(shared, "load", side_effect=lambda path, fail: self.asset(path)), \
                mock.patch.object(shared, "save", side_effect=lambda asset, log, fail: self.events.append("save " + asset.path)), \
                mock.patch.object(script.ImportFarmer, "check_binding"), \
                mock.patch.object(script, "replaces_the_idle", side_effect=idle_answers), \
                mock.patch.object(script, "find_parts", return_value=(None, mock.MagicMock(), hair)), \
                mock.patch.object(script, "set_body", return_value=not is_player_right), \
                mock.patch.object(script, "set_hair", return_value=False), \
                mock.patch.object(script, "check_player", side_effect=lambda *_: self.events.append("check player")):
            script.main()

    def asset(self, path):
        if path == self.script.PLAYER:
            self.events.append("load " + path)
        asset = mock.MagicMock()
        asset.path = path
        return asset

    def animations_path(self):
        return self.script.ImportFarmer.asset_path("ABP_Farmer")

    def test_the_player_is_not_opened_when_the_idle_was_not_replaced(self):
        with self.assertRaisesRegex(RuntimeError, "doesn't replace"):
            self.run_main([False, False])
        self.assertEqual(self.events, ["save " + self.animations_path()])

    def test_the_player_is_saved_last_and_after_its_check(self):
        self.run_main([False, True])
        self.assertEqual(self.events, ["save " + self.animations_path(), "load " + self.script.PLAYER, "check player",
                                       "save " + self.script.PLAYER])

    def test_a_rerun_saves_nothing(self):
        self.run_main([True], is_player_right=True)
        self.assertEqual(self.events, ["load " + self.script.PLAYER, "check player"])


if __name__ == "__main__":
    unittest.main()
