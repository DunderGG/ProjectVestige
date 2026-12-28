# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Pure-Python tests for SetUpFarmMusic.py's reading of the tunes' names, with a stand-in unreal module."""

import importlib.util
from pathlib import Path
import sys
import unittest
from unittest import mock


ROOT = Path(__file__).resolve().parents[2]
SCRIPT_PATH = ROOT / "EditorScripts" / "SetUpFarmMusic.py"


def load_script():
    fake_unreal = mock.MagicMock()
    fake_unreal.Paths.project_dir.return_value = str(ROOT)
    with mock.patch.dict(sys.modules, {"unreal": fake_unreal}):
        spec = importlib.util.spec_from_file_location("set_up_farm_music", SCRIPT_PATH)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    return module


class ReadNamesTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()
        self.suffixes = [suffix for suffix, _, _ in self.script.TUNES]

    def table(self, rows):
        lines = ["## Names", "", "Text.", "", "| Tune | Name | Why |", "| --- | --- | --- |"]
        lines += ["| {0} | {1} | Because |".format(tune, name) for tune, name in rows]
        return "\n".join(lines + ["", "## Instruments", "", "| Morning 1 | Not a name |", ""])

    def good_rows(self):
        return [(suffix[:-1] + " " + suffix[-1], "Name of " + suffix) for suffix in self.suffixes]

    def test_reads_the_designs_table_for_every_tune(self):
        with open(self.script.NAMES_FILE, encoding="utf-8") as design:
            names = self.script.read_names(design.read())
        self.assertEqual(sorted(names), sorted(self.suffixes))
        self.assertEqual(len(set(names.values())), len(self.suffixes))
        self.assertNotIn("The Gate Left Open", names.values())

    def test_skips_the_title_theme_and_other_sections(self):
        names = self.script.read_names(self.table(self.good_rows() + [("Title theme", "Elsewhere")]))
        self.assertEqual(names["Morning1"], "Name of Morning1")
        self.assertEqual(len(names), len(self.suffixes))

    def test_refuses_a_table_that_is_not_one_name_for_each_tune(self):
        good = self.good_rows()
        cases = {
            "no section": "## Instruments\n",
            "missing tune": self.table(good[1:]),
            "doubled tune": self.table(good + [good[0]]),
            "empty name": self.table([(good[0][0], "")] + good[1:]),
            "unknown tune": self.table(good + [("Night 1", "Stars")]),
        }
        for label, markdown in cases.items():
            with self.subTest(label):
                with self.assertRaises(RuntimeError):
                    self.script.read_names(markdown)


class RecordingTests(unittest.TestCase):
    def test_every_recording_has_its_source_and_is_listed_once(self):
        script = load_script()
        recordings = [name for _, _, names in script.TUNES for name in names]
        self.assertEqual(len(recordings), len(set(recordings)))
        for name in recordings:
            self.assertTrue((ROOT / "Art" / "Export" / (name + ".wav")).is_file(), name)


if __name__ == "__main__":
    unittest.main()
