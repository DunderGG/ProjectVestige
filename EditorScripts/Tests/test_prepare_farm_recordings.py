# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Tests for the onset check of Art/Audio/prepare_farm_recordings.py: a till or harvest take whose hit comes late fails the
check, so the sound lands with the tool's impact. Also checks the exported takes themselves."""

import importlib.util
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[2]
SCRIPT_PATH = ROOT / "Art" / "Audio" / "prepare_farm_recordings.py"
LFS_POINTER_HEADER = b"version https://git-lfs.github.com/spec/v1"


def load_script():
    spec = importlib.util.spec_from_file_location("prepare_farm_recordings", SCRIPT_PATH)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def take(script, silence_seconds, length_seconds=0.45):
    """A take with this much quiet before a hit that reaches the target peak, with a fade out so its end is silent."""
    rate = script.SAMPLE_RATE
    peak = 10.0 ** (script.TARGET_PEAK_DBFS / 20.0)
    samples = [0.0] * round(length_seconds * rate)
    start = round(silence_seconds * rate)
    for index in range(start, len(samples)):
        samples[index] = peak * (1.0 if index == start else 0.1) * (1 if index % 2 else -1)
    samples[-1] = 0.0
    return samples


class OnsetCheckTests(unittest.TestCase):
    def setUp(self):
        self.script = load_script()

    def run_check(self, samples, needs_early_hit=True):
        return self.script.check("take", samples, 0.40, 0.85, self.script.TARGET_PEAK_DBFS, needs_early_hit)

    def test_a_take_that_hits_at_once_passes(self):
        self.assertEqual(self.run_check(take(self.script, 0.004)), [])

    def test_a_take_with_a_late_hit_fails_naming_the_hit(self):
        problems = self.run_check(take(self.script, 0.2))
        self.assertEqual(len(problems), 1)
        self.assertIn("hit at", problems[0])

    def test_the_hit_is_found_to_the_millisecond(self):
        self.assertAlmostEqual(self.script.hit_seconds(take(self.script, 0.1)), 0.1, delta=0.001)

    def test_a_take_that_needs_no_early_hit_may_hit_late(self):
        self.assertEqual(self.run_check(take(self.script, 0.2), needs_early_hit=False), [])


class ExportedTakesTests(unittest.TestCase):
    def test_every_till_and_harvest_take_hits_within_the_limit(self):
        script = load_script()
        names = script.TILL_NAMES + (script.HARVEST_NAME,)
        for name in names:
            with self.subTest(take=name):
                path = ROOT / "Art" / "Export" / name
                if not path.exists():
                    self.skipTest(name + " is not checked out")
                with path.open("rb") as stream:
                    if stream.readline(len(LFS_POINTER_HEADER) + 2).rstrip(b"\r\n") == LFS_POINTER_HEADER:
                        self.skipTest(name + " is a Git LFS pointer; run git lfs pull to check the WAV")
                _, samples = script.read_mono(str(path))
                self.assertLessEqual(script.hit_seconds(samples), script.MAX_HIT_SECONDS, name)


if __name__ == "__main__":
    unittest.main()
