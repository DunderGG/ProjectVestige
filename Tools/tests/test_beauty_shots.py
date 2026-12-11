# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import json
import tempfile
import unittest
from pathlib import Path

from Tools.BeautyShots import shot_list

SHOT_LIST = Path(__file__).resolve().parents[1] / "BeautyShots" / "shots.json"


def shot(**changes):
    base = {"slug": "farm-morning", "caption": "A caption.", "location": [0, 0], "pitch": -5, "yaw": 90}
    base.update(changes)
    return base


class ShotListTests(unittest.TestCase):
    def test_the_shipped_shot_list_is_valid(self):
        shots = shot_list.load_shots(SHOT_LIST)
        self.assertEqual(6, len(shots))

    def test_the_look_check_lists_are_valid(self):
        for name in ("look_check.json", "look_check_low.json"):
            shots = shot_list.load_shots(SHOT_LIST.with_name(name))
            self.assertEqual(10, len(shots), name)
            self.assertEqual(1, sum(1 for each in shots if each["console"]), name)

    def test_optional_fields_get_defaults(self):
        checked = shot_list.check_shot(shot())
        self.assertIsNone(checked["spoiler"])
        self.assertIsNone(checked["skip_to_time"])
        self.assertFalse(checked["crop_showcase"])
        self.assertEqual(shot_list.DEFAULT_SETTLE_SECONDS, checked["settle_seconds"])

    def test_console_commands_default_to_none_and_are_checked(self):
        self.assertEqual([], shot_list.check_shot(shot())["console"])
        self.assertEqual(["scalability 0", "ShowFlag.VisualizeHDR 1"],
                         shot_list.check_shot(shot(console=[" scalability 0 ", "ShowFlag.VisualizeHDR 1"]))["console"])
        for bad in ("scalability 0", [""], ["a\nb"], [1], None):
            with self.assertRaises(shot_list.ShotListError, msg=str(bad)):
                shot_list.check_shot(shot(console=bad))

    def test_bad_slug_is_refused(self):
        for slug in ("Farm Morning", "farm_morning", "", "-x", None):
            with self.assertRaises(shot_list.ShotListError):
                shot_list.check_shot(shot(slug=slug))

    def test_times_read_as_skip_to_time_does(self):
        self.assertEqual(0, shot_list.parse_time("0600"))
        self.assertEqual(2 * 60, shot_list.parse_time("0800"))
        self.assertEqual(12 * 60 + 30, shot_list.parse_time("1830"))
        self.assertEqual(12 * 60, shot_list.parse_time("18"))
        self.assertEqual(19 * 60, shot_list.parse_time("100"))  # 01:00 is after midnight, so late in the day.

    def test_bad_times_are_refused(self):
        for text in ("2500", "1861", "ab", "", None, 1830):
            with self.assertRaises(shot_list.ShotListError):
                shot_list.parse_time(text)

    def test_missing_or_bad_fields_are_refused(self):
        for changes in ({"caption": ""}, {"caption": "two\nlines"}, {"location": [1]}, {"location": "x"},
                        {"pitch": 120}, {"yaw": "north"}, {"set_day": 0}, {"crop_showcase": "yes"},
                        {"settle_seconds": 0}):
            with self.assertRaises(shot_list.ShotListError, msg=str(changes)):
                shot_list.check_shot(shot(**changes))

    def test_duplicate_slugs_are_refused(self):
        with self.assertRaises(shot_list.ShotListError):
            shot_list.check_shots([shot(), shot()])

    def test_times_must_not_go_back_in_a_day(self):
        early = shot(slug="early", skip_to_time="0800")
        late = shot(slug="late", skip_to_time="1800")
        shot_list.check_shots([early, late])
        with self.assertRaises(shot_list.ShotListError):
            shot_list.check_shots([late, early])

    def test_set_day_allows_the_time_to_start_again(self):
        late = shot(slug="late", skip_to_time="1800")
        early = shot(slug="early", skip_to_time="0800", set_day=2)
        shot_list.check_shots([late, early])

    def test_an_empty_list_is_refused(self):
        with self.assertRaises(shot_list.ShotListError):
            shot_list.check_shots([])

    def test_caption_text_adds_the_spoiler_line(self):
        plain = shot_list.check_shot(shot())
        spoiler = shot_list.check_shot(shot(spoiler="Hob"))
        self.assertEqual("A caption.\n", shot_list.caption_text(plain))
        self.assertEqual("A caption.\nSpoiler: Hob\n", shot_list.caption_text(spoiler))

    def test_captions_command_writes_one_file_per_shot(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "shots.json"
            path.write_text(json.dumps({"shots": [shot(spoiler="Hob")]}), encoding="utf-8")
            self.assertEqual(0, shot_list.main(["captions", str(path), folder, "2026-12-11"]))
            written = (Path(folder) / "2026-12-11-farm-morning.txt").read_text(encoding="utf-8")
            self.assertEqual("A caption.\nSpoiler: Hob\n", written)

    def test_load_reports_bad_json(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "shots.json"
            path.write_text("{not json", encoding="utf-8")
            with self.assertRaises(shot_list.ShotListError):
                shot_list.load_shots(path)
            path.write_text(json.dumps({"shots": [shot()]}), encoding="utf-8")
            self.assertEqual(1, len(shot_list.load_shots(path)))


if __name__ == "__main__":
    unittest.main()
