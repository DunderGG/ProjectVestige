# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import copy
import json
import sys
import tempfile
import unittest
import wave
from pathlib import Path
from unittest import mock

# The voice tools import each other by bare name, as they do when run as scripts from Tools/.
TOOLS = Path(__file__).resolve().parents[1]
if str(TOOLS) not in sys.path:
    sys.path.append(str(TOOLS))

import voice_lines as lines_tool
import voice_profile as vp

try:
    import numpy
    import scipy.signal  # noqa: F401
except ImportError:
    numpy = None


class StopHere(Exception):
    """Raised by a stand-in for a model step, to prove the code got that far (or to fail a test that did)."""


def write_reference(path, seconds=4.0, rate=vp.REFERENCE_RATE, channels=1):
    with wave.open(str(path), "wb") as clip:
        clip.setnchannels(channels)
        clip.setsampwidth(2)
        clip.setframerate(rate)
        clip.writeframes(b"\x01\x00" * int(seconds * rate) * channels)


def valid_profile(sha256="a" * 64, status="provisional"):
    return {
        "schema": 1,
        "id": "Hob",
        "version": 1,
        "status": status,
        "language": "English",
        "reference": {"file": "reference.wav", "sha256": sha256, "text": "Morning.", "source": "Hob.Greet.Morning.1"},
        "model": {"repo": vp.BASE_MODEL[0], "revision": vp.BASE_MODEL[1], "dtype": vp.DTYPE},
        "generation": dict(vp.DEFAULT_GENERATION),
        "seed_scheme": vp.SEED_SCHEME,
        "effect": copy.deepcopy(vp.DEFAULT_EFFECT),
        "calibration_lines": ["One.", "Two.", "Three.", "Four."],
        "provenance": {
            "made_with": {"repo": vp.DESIGN_MODEL[0], "revision": vp.DESIGN_MODEL[1]},
            "instruct": "A voice.",
            "seed": 7,
            "record": "report",
            "made": "2026-12-01",
            "locked": "2026-12-02",
            "approved_by": None,
        },
    }


def valid_check(version=1, enabled=True):
    return {
        "schema": 1, "rule": vp.CHECK_RULE, "encoder": vp.ENCODER_ID, "base_revision": vp.BASE_MODEL[1],
        "profile_version": version, "enabled": enabled, "threshold": 0.01, "own_d_min": 0.014, "own_d_max": 0.05,
        "impostor_d_max": 0.0, "margin": vp.MARGIN, "min_seconds": vp.MIN_CHECK_SECONDS, "reasons": [],
        "anchors": [{"label": "abc", "embedding": [1.0, 0.0]}],
    }


class TempFolderCase(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)

    def make_profile_folder(self, root=None, profile_id="Hob"):
        """A profile folder with a real reference whose hash matches; returns (folder, profile)."""
        folder = (root or self.folder) / profile_id
        folder.mkdir(parents=True)
        write_reference(folder / "reference.wav")
        profile = valid_profile(vp.sha256_file(folder / "reference.wav"))
        profile["id"] = profile_id
        (folder / "profile.json").write_text(json.dumps(profile), encoding="utf-8")
        return folder, profile


class LengthCapTests(unittest.TestCase):
    def test_max_tokens_for_includes_six_seconds_and_uses_eight_characters_per_second(self):
        cases = [("", 75), ("12345678", 87), ("1234567890123456", 100)]
        for text, expected in cases:
            with self.subTest(length=len(text)):
                self.assertEqual(vp.max_tokens_for(text), expected)


class ProfileSchemaTests(unittest.TestCase):
    def test_a_valid_profile_has_no_problems(self):
        self.assertEqual(vp.profile_problems(valid_profile()), [])

    def test_an_approved_profile_needs_an_approver(self):
        self.assertTrue(any("approved_by" in p for p in vp.profile_problems(valid_profile(status="approved"))))
        approved = valid_profile(status="approved")
        approved["provenance"]["approved_by"] = "DunderGG"
        self.assertEqual(vp.profile_problems(approved), [])

    def test_unknown_and_missing_keys_are_reported(self):
        profile = valid_profile()
        profile["extra"] = 1
        del profile["language"]
        problems = vp.profile_problems(profile)
        self.assertIn("profile has an unknown key extra", problems)
        self.assertIn("profile needs language", problems)

    def test_bad_fields_are_all_reported_at_once(self):
        profile = valid_profile()
        profile["id"] = "bad id"
        profile["version"] = 0
        profile["status"] = "draft"
        profile["seed_scheme"] = "other"
        profile["calibration_lines"] = ["only one"]
        profile["reference"]["sha256"] = "XYZ"
        profile["model"]["dtype"] = "float16"
        profile["generation"]["temperature"] = 0
        profile["provenance"]["made_with"]["revision"] = "x"
        joined = "; ".join(vp.profile_problems(profile))
        for part in ["profile.id", "profile.version", "profile.status", "seed_scheme", "calibration_lines", "reference.sha256", "model must be", "generation.temperature", "VoiceDesign"]:
            self.assertIn(part, joined)

    def test_a_wrong_schema_number_is_refused(self):
        profile = valid_profile()
        profile["schema"] = 2
        self.assertEqual(vp.profile_problems(profile), ["profile.schema must be 1"])

    def test_a_reference_file_must_sit_beside_the_profile(self):
        profile = valid_profile()
        profile["reference"]["file"] = "../reference.wav"
        self.assertTrue(any("beside profile.json" in p for p in vp.profile_problems(profile)))

    def test_no_effect_is_valid(self):
        profile = valid_profile()
        profile["effect"] = None
        self.assertEqual(vp.profile_problems(profile), [])


def effect_for(effect_id):
    """A valid effect object for any id in the registry, built from its parameter ranges alone."""
    params = {}
    for name, (whole, low, high) in vp.EFFECT_PARAMS[effect_id].items():
        if name.endswith("low_hz"):
            params[name] = 300.0
        elif name.endswith("high_hz"):
            params[name] = 3000.0
        elif whole:
            params[name] = min(max(low, 2), high)
        elif high is None:
            params[name] = max(low, 1.0) + 4.5
        else:
            params[name] = low + (high - low) / 2
    return {"id": effect_id, "version": 1, "params": params}


class EffectParamsTests(unittest.TestCase):
    def each_effect(self):
        for effect_id in vp.EFFECT_PARAMS:
            with self.subTest(effect=effect_id):
                yield effect_id, effect_for(effect_id)

    def test_every_registered_effect_has_a_valid_example_and_the_default_is_valid(self):
        self.assertEqual(vp.effect_problems(vp.DEFAULT_EFFECT), [])
        for _, effect in self.each_effect():
            self.assertEqual(vp.effect_problems(effect), [])

    def test_the_default_effect_is_a_registered_one(self):
        self.assertIn(vp.DEFAULT_EFFECT["id"], vp.EFFECT_PARAMS)

    def test_an_unknown_effect_id_is_refused(self):
        effect = effect_for("robot-v1")
        effect["id"] = "robot-v99"
        self.assertTrue(any("isn't an effect" in p for p in vp.effect_problems(effect)))

    def test_missing_and_unknown_params_are_refused(self):
        for _, effect in self.each_effect():
            name = next(iter(effect["params"]))
            del effect["params"][name]
            effect["params"]["wobble"] = 1
            problems = vp.effect_problems(effect)
            self.assertIn(f"effect.params needs {name}", problems)
            self.assertIn("effect.params has an unknown key wobble", problems)

    def test_each_param_out_of_range_or_of_the_wrong_type_is_refused(self):
        for effect_id, base in self.each_effect():
            for name, (whole, low, high) in vp.EFFECT_PARAMS[effect_id].items():
                if name.endswith(("low_hz", "high_hz")):
                    continue
                bad = [True, "x"] + ([low - 1] if low is not None else []) + ([high + 1] if high is not None else []) + ([base["params"][name] + 0.5] if whole else [])
                for value in bad:
                    effect = copy.deepcopy(base)
                    effect["params"][name] = value
                    self.assertTrue(vp.effect_problems(effect), f"{effect_id}.{name}={value!r} was accepted")

    def test_a_bad_version_is_refused(self):
        for _, effect in self.each_effect():
            for version in (0, True, 1.5):
                self.assertTrue(vp.effect_problems({**effect, "version": version}))

    def test_a_band_must_be_ordered_and_fit_under_half_the_sample_rate(self):
        for effect_id, base in self.each_effect():
            for name in (n for n in vp.EFFECT_PARAMS[effect_id] if n.endswith("low_hz")):
                high = name.replace("low", "high")
                for low_value, high_value in ((base["params"][high], base["params"][name]), (300.0, vp.REFERENCE_RATE / 2)):
                    effect = copy.deepcopy(base)
                    effect["params"][name], effect["params"][high] = low_value, high_value
                    self.assertTrue(any(name in p for p in vp.effect_problems(effect)), f"{effect_id} {name}")

    def test_the_effect_registry_covers_every_chain(self):
        self.assertEqual(set(vp.EFFECT_CHAINS), set(vp.EFFECT_PARAMS))


@unittest.skipIf(numpy is None, "needs numpy and scipy")
class ReadEffectTests(unittest.TestCase):
    def read(self, value):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "effect.json"
            path.write_text(json.dumps(value), encoding="utf-8")
            return vp.read_effect(path)

    def test_a_file_holding_null_means_no_effect(self):
        self.assertIsNone(self.read(None))

    def test_a_valid_effect_is_read(self):
        effect = effect_for("robot-v1")
        self.assertEqual(self.read(effect), effect)

    def test_an_invalid_effect_is_refused(self):
        with self.assertRaises(vp.InputError):
            self.read({"id": "nope"})


@unittest.skipIf(numpy is None, "needs numpy and scipy")
class EffectOutputTests(unittest.TestCase):
    def test_an_invalid_effect_is_not_applied(self):
        effect = effect_for("robot-v1")
        effect["id"] = "nope"
        with self.assertRaises(vp.InputError):
            vp.apply_effect(numpy.zeros(10, dtype=numpy.float32), vp.REFERENCE_RATE, effect)

    def test_no_effect_returns_the_samples_unchanged(self):
        samples = numpy.array([0.1, -0.2], dtype=numpy.float32)
        self.assertIs(vp.apply_effect(samples, vp.REFERENCE_RATE, None), samples)

    def test_every_effect_is_deterministic_and_never_clips(self):
        rate = vp.REFERENCE_RATE
        wave_in = (0.9 * numpy.sin(2 * numpy.pi * 220 * numpy.arange(rate) / rate)).astype(numpy.float32)
        for effect_id in vp.EFFECT_PARAMS:
            with self.subTest(effect=effect_id):
                effect = effect_for(effect_id)
                first = vp.apply_effect(wave_in, rate, effect)
                second = vp.apply_effect(wave_in, rate, effect)
                numpy.testing.assert_array_equal(first, second)
                self.assertLessEqual(float(numpy.max(numpy.abs(first))), 10 ** (effect["params"]["peak_dbfs"] / 20) + 1e-6)

    def test_every_effect_handles_silence_and_empty_input(self):
        for effect_id in vp.EFFECT_PARAMS:
            with self.subTest(effect=effect_id):
                effect = effect_for(effect_id)
                silent = vp.apply_effect(numpy.zeros(2400, dtype=numpy.float32), vp.REFERENCE_RATE, effect)
                self.assertEqual(float(numpy.max(numpy.abs(silent))), 0.0)
                self.assertEqual(vp.apply_effect(numpy.zeros(0), vp.REFERENCE_RATE, effect).size, 0)

    def test_voiced_seconds_counts_only_frames_above_the_silence_level(self):
        rate = vp.REFERENCE_RATE
        loud = numpy.full(rate, 0.1, dtype=numpy.float32)
        quiet = numpy.full(rate, 0.0001, dtype=numpy.float32)
        self.assertAlmostEqual(vp.voiced_seconds(numpy.concatenate([loud, quiet]), rate), 1.0, places=2)
        self.assertEqual(vp.voiced_seconds(numpy.zeros(10), rate), 0.0)


class ReferenceHashTests(TempFolderCase):
    def test_a_matching_reference_loads(self):
        folder, profile = self.make_profile_folder()
        self.assertEqual(vp.load_profile(folder)["reference"]["sha256"], profile["reference"]["sha256"])

    def test_a_changed_reference_is_refused_as_a_new_voice(self):
        folder, _ = self.make_profile_folder()
        write_reference(folder / "reference.wav", seconds=5.0)
        with self.assertRaisesRegex(vp.InputError, "a changed reference is a new voice version"):
            vp.load_profile(folder)

    def test_a_git_lfs_pointer_is_refused(self):
        folder, _ = self.make_profile_folder()
        (folder / "reference.wav").write_bytes(b"version https://git-lfs.github.com/spec/v1\noid sha256:abc\nsize 1\n")
        with self.assertRaisesRegex(vp.InputError, "git lfs pull"):
            vp.load_profile(folder)

    def test_a_reference_of_the_wrong_format_is_refused(self):
        folder, _ = self.make_profile_folder()
        write_reference(folder / "reference.wav", rate=16000)
        with self.assertRaisesRegex(vp.InputError, "24000 Hz"):
            vp.load_profile(folder)
        write_reference(folder / "reference.wav", seconds=1.0)
        with self.assertRaisesRegex(vp.InputError, "long"):
            vp.load_profile(folder)
        write_reference(folder / "reference.wav", channels=2)
        with self.assertRaisesRegex(vp.InputError, "mono"):
            vp.load_profile(folder)

    def test_a_missing_reference_is_refused(self):
        folder, _ = self.make_profile_folder()
        (folder / "reference.wav").unlink()
        with self.assertRaisesRegex(vp.InputError, "no reference clip"):
            vp.load_profile(folder)

    def test_the_folder_must_be_named_after_the_id(self):
        folder, _ = self.make_profile_folder(profile_id="Hob")
        renamed = folder.rename(self.folder / "Other")
        with self.assertRaisesRegex(vp.InputError, "named after the id"):
            vp.load_profile(renamed)

    def test_profile_ids_differing_only_in_case_are_refused(self):
        root = self.folder / "profiles"
        root.mkdir()
        try:
            for name in ("Hob", "hob"):
                (root / name).mkdir()
                (root / name / "profile.json").write_text("{}", encoding="utf-8")
        except FileExistsError:
            self.skipTest("the file system folds case")
        with self.assertRaisesRegex(vp.InputError, "differ only in case"):
            vp.find_profiles(root)

    def test_verify_refuses_a_changed_reference_and_passes_a_good_one(self):
        root = self.folder / "profiles"
        root.mkdir()
        good, _ = self.make_profile_folder(root, "Good")
        bad, _ = self.make_profile_folder(root, "Bad")
        args = argparse.Namespace(profiles=root)
        write_reference(bad / "reference.wav", seconds=6.0)
        with mock.patch("builtins.print"):
            self.assertEqual(vp.verify(args), vp.EXIT_BAD_INPUT)
        write_reference(bad / "reference.wav")
        with mock.patch("builtins.print"):
            self.assertEqual(vp.verify(args), vp.EXIT_PASSED)

    def test_verify_with_no_profiles_is_bad_input(self):
        with self.assertRaises(vp.InputError):
            vp.verify(argparse.Namespace(profiles=self.folder / "none"))


class SimilarityRuleTests(unittest.TestCase):
    def test_the_score_is_relative_to_the_nearest_anchor(self):
        score = vp.relative_score([1.0, 0.0], [1.0, 0.0], [("far", [0.0, 1.0]), ("near", [1.0, 1.0])])
        self.assertEqual(score["anchor"], "near")
        self.assertAlmostEqual(score["s_own"], 1.0)
        self.assertAlmostEqual(score["d"], 1.0 - 2 ** -0.5)

    def test_no_anchors_gives_no_score(self):
        self.assertIsNone(vp.relative_score([1.0], [1.0], []))

    def test_calibration_sets_the_threshold_below_the_lowest_own_d(self):
        result = vp.calibrate([0.05, 0.03, 0.04], [0.0, -0.01])
        self.assertTrue(result["enabled"])
        self.assertAlmostEqual(result["threshold"], 0.03 - vp.MARGIN)
        self.assertEqual((result["own_d_min"], result["own_d_max"], result["impostor_d_max"]), (0.03, 0.05, 0.0))
        self.assertEqual(result["failed"], [])

    def test_calibration_is_off_when_an_own_clip_is_not_clearly_closer(self):
        result = vp.calibrate([0.05, vp.MARGIN / 2], [-0.1])
        self.assertFalse(result["enabled"])
        self.assertEqual(result["failed"], ["own_d_min_below_margin"])

    def test_calibration_is_off_when_another_voice_would_pass(self):
        result = vp.calibrate([0.05, 0.03], [0.03 - vp.MARGIN])
        self.assertFalse(result["enabled"])
        self.assertEqual(result["failed"], ["impostor_reaches_threshold"])

    def test_calibration_without_impostors_is_enabled_with_no_impostor_value(self):
        result = vp.calibrate([0.05], [])
        self.assertTrue(result["enabled"])
        self.assertIsNone(result["impostor_d_max"])

    def test_calibration_can_fail_both_ways(self):
        self.assertEqual(vp.calibrate([0.001], [0.5])["failed"], ["own_d_min_below_margin", "impostor_reaches_threshold"])

    def test_a_verdict_is_ok_only_at_the_threshold_with_enough_voiced_audio(self):
        check = valid_check()
        self.assertEqual(vp.similarity_verdict(0.01, 2.0, check), vp.VERDICT_OK)
        self.assertEqual(vp.similarity_verdict(0.0099, 5.0, check), vp.VERDICT_LISTEN)
        self.assertEqual(vp.similarity_verdict(0.5, 1.99, check), vp.VERDICT_LISTEN)

    def test_a_missing_disabled_or_score_less_check_always_says_listen(self):
        self.assertEqual(vp.similarity_verdict(0.5, 5.0, None), vp.VERDICT_LISTEN)
        self.assertEqual(vp.similarity_verdict(0.5, 5.0, valid_check(enabled=False)), vp.VERDICT_LISTEN)
        self.assertEqual(vp.similarity_verdict(None, 5.0, valid_check()), vp.VERDICT_LISTEN)


class CheckFileTests(TempFolderCase):
    def load(self, text):
        (self.folder / "check.json").write_text(text, encoding="utf-8")
        return vp.load_check(self.folder, {"id": "Hob", "version": 1})

    def test_a_missing_check_turns_the_check_off_with_a_note(self):
        check, note = vp.load_check(self.folder, {"id": "Hob", "version": 1})
        self.assertIsNone(check)
        self.assertIn("every verdict is listen", note)

    def test_a_usable_check_loads(self):
        check, note = self.load(json.dumps(valid_check()))
        self.assertTrue(check["enabled"])
        self.assertEqual(note, "similarity check on")

    def test_a_check_for_another_voice_version_encoder_or_revision_is_off(self):
        for change in ({"profile_version": 2}, {"encoder": "other"}, {"base_revision": "zzz"}):
            check, note = self.load(json.dumps({**valid_check(), **change}))
            self.assertIsNone(check)
            self.assertIn("recalibrate", note)

    def test_a_malformed_check_is_off_not_an_error(self):
        self.assertIsNone(self.load("{not json")[0])
        broken = valid_check()
        del broken["threshold"]
        self.assertIsNone(self.load(json.dumps(broken))[0])
        self.assertIsNone(self.load(json.dumps({**valid_check(), "rule": "absolute-v0"}))[0])

    def test_a_disabled_check_loads_but_says_it_is_off(self):
        check, note = self.load(json.dumps(valid_check(enabled=False)))
        self.assertFalse(check["enabled"])
        self.assertIn("is off", note)


class NamingTests(unittest.TestCase):
    def test_clip_files_are_named_by_line_id(self):
        self.assertEqual(vp.clip_files("Hob.Greet.Morning.1", vp.DEFAULT_EFFECT), ("S_Voice_Hob_Greet_Morning_1.wav", "S_Voice_Hob_Greet_Morning_1_dry.wav"))

    def test_without_an_effect_the_dry_and_final_clip_are_one_file(self):
        names = vp.clip_files("Hob.Greet.Morning.1", None)
        self.assertEqual(names[0], names[1])

    def test_a_seed_comes_from_identity_not_position_and_a_retake_changes_it(self):
        self.assertEqual(vp.seed_for("Hob", "Hob.A.1", 1), vp.seed_for("Hob", "Hob.A.1", 1))
        self.assertNotEqual(vp.seed_for("Hob", "Hob.A.1", 1), vp.seed_for("Hob", "Hob.A.1", 2))
        self.assertNotEqual(vp.seed_for("Hob", "Hob.A.1", 1), vp.seed_for("Hob", "Hob.A.2", 1))
        self.assertTrue(0 <= vp.seed_for("Hob", "Hob.A.1", 1) <= 0x7FFFFFFF)

    def test_the_report_source_ends_in_the_line_id(self):
        self.assertEqual(vp.line_id_of("voices.md, Hob.Greet.Morning.1"), "Hob.Greet.Morning.1")
        self.assertEqual(vp.line_id_of("no id here"), "no id here")


class LineSheetTests(TempFolderCase):
    def sheet(self, lines, profile="Hob"):
        path = self.folder / "lines.json"
        path.write_text(json.dumps({"profile": profile, "lines": lines}), encoding="utf-8")
        return path

    @staticmethod
    def line(line_id="Hob.Greet.Morning.1", **changes):
        return {"id": line_id, "text": "Morning.", "source": "test", **changes}

    def test_a_good_sheet_fills_in_the_take(self):
        lines = lines_tool.read_line_sheet(self.sheet([self.line(), self.line("Hob.B.1", take=3)]), "Hob")
        self.assertEqual([line["take"] for line in lines], [1, 3])

    def test_the_sheet_must_be_for_the_profile(self):
        with self.assertRaisesRegex(vp.InputError, "not 'Hob'"):
            lines_tool.read_line_sheet(self.sheet([self.line()], profile="Other"), "Hob")

    def test_an_empty_sheet_or_extra_top_level_key_is_refused(self):
        with self.assertRaises(vp.InputError):
            lines_tool.read_line_sheet(self.sheet([]), "Hob")
        path = self.folder / "extra.json"
        path.write_text(json.dumps({"profile": "Hob", "lines": [self.line()], "more": 1}), encoding="utf-8")
        with self.assertRaises(vp.InputError):
            lines_tool.read_line_sheet(path, "Hob")

    def test_every_line_problem_is_reported_at_once(self):
        path = self.sheet([
            self.line("Other.Greet.1"),
            self.line("Hob.A.1", text=" "),
            self.line("Hob.B.1", take=0),
            self.line("hob.b.1"),
            self.line("bad id"),
            {"id": "Hob.C.1", "text": "x"},
        ])
        with self.assertRaises(vp.InputError) as caught:
            lines_tool.read_line_sheet(path, "Hob")
        message = str(caught.exception)
        for part in ["doesn't start with Hob.", "needs a text", "take of 1 or more", "appears twice", "line 5 has a bad id", "line 6 needs exactly"]:
            self.assertIn(part, message)

    def test_only_selects_lines_and_refuses_unknown_ids(self):
        lines = lines_tool.read_line_sheet(self.sheet([self.line(), self.line("Hob.B.1")]), "Hob")
        self.assertEqual([line["id"] for line in lines_tool.select_lines(lines, ["Hob.B.1"])], ["Hob.B.1"])
        self.assertEqual(len(lines_tool.select_lines(lines, None)), 2)
        with self.assertRaisesRegex(vp.InputError, "Hob.Nope.1"):
            lines_tool.select_lines(lines, ["Hob.Nope.1"])


class ReprocessTests(TempFolderCase):
    def setUp(self):
        super().setUp()
        self.profiles = self.folder / "profiles"
        self.profiles.mkdir()
        self.profile_folder, self.profile = self.make_profile_folder(self.profiles)
        self.out = self.folder / "out"
        self.out.mkdir()
        self.sheet = self.folder / "lines.json"
        self.line = {"id": "Hob.A.1", "text": "Morning.", "source": "test"}
        self.sheet.write_text(json.dumps({"profile": "Hob", "lines": [self.line]}), encoding="utf-8")
        (self.out / "S_Voice_Hob_A_1_dry.wav").write_bytes(b"x")
        self.clip = {
            "id": "Hob.A.1", "file": "S_Voice_Hob_A_1.wav", "dry_file": "S_Voice_Hob_A_1_dry.wav", "text": "Morning.", "take": 1,
            "seconds": 1.0, "similarity_verdict": "listen", "d": None, "profile_version": 1, "profile_sha256": self.profile["reference"]["sha256"], "heard": "x", "wer": 0.0, "verdict": "ok",
        }
        self.write_report([self.clip])
        self.args = argparse.Namespace(profile="Hob", profiles=self.profiles, lines=self.sheet, out=self.out, only=None, no_word_check=False, reprocess=True)

    def write_report(self, clips):
        (self.out / "report.json").write_text(json.dumps({"gpu": "test gpu", "clips": clips}), encoding="utf-8")

    def check_inputs_without_models(self):
        def forbidden(*_):
            raise AssertionError("a model step ran")

        with mock.patch.object(vp, "snapshot", forbidden), mock.patch.object(vp, "load_base", forbidden), mock.patch.object(lines_tool.voice_word_check, "require_model"):
            return lines_tool.check_inputs(self.args)

    def test_reprocess_checks_its_inputs_without_the_base_model(self):
        profile, check, note, lines = self.check_inputs_without_models()
        self.assertEqual(profile["id"], "Hob")
        self.assertIsNone(check)
        self.assertEqual([line["id"] for line in lines], ["Hob.A.1"])

    def test_a_normal_run_does_look_for_the_base_model(self):
        self.args.reprocess = False
        with mock.patch.object(vp, "snapshot", side_effect=StopHere), mock.patch.object(lines_tool.voice_word_check, "require_model"):
            with self.assertRaises(StopHere):
                lines_tool.check_inputs(self.args)

    def test_reprocess_runs_without_loading_a_model_or_torch(self):
        rendered = []
        words = mock.Mock(return_value=False)
        with mock.patch.object(vp, "snapshot", side_effect=StopHere), mock.patch.object(vp, "load_base", side_effect=StopHere), \
                mock.patch.object(vp, "render", lambda dry, final, effect: rendered.append((dry.name, final.name, effect["id"]))), \
                mock.patch.object(lines_tool.voice_word_check, "require_model"), mock.patch.object(lines_tool.voice_word_check, "check_folder", words), \
                mock.patch.object(lines_tool.voice_word_check, "read_json", wraps=lines_tool.voice_word_check.read_json), \
                mock.patch("builtins.print"):
            code = lines_tool.run_lines(self.args)
        self.assertEqual(code, lines_tool.EXIT_PASSED)
        self.assertEqual(rendered, [("S_Voice_Hob_A_1_dry.wav", "S_Voice_Hob_A_1.wav", vp.DEFAULT_EFFECT["id"])])
        report = json.loads((self.out / "report.json").read_text(encoding="utf-8"))
        self.assertEqual(report["reprocessed"], ["Hob.A.1"])
        self.assertEqual(report["gpu"], "test gpu")
        for stale in ("heard", "wer", "verdict"):
            self.assertNotIn(stale, report["clips"][0])
        words.assert_called_once()

    def test_a_flagged_word_check_gives_the_flagged_exit_code(self):
        with mock.patch.object(vp, "render"), mock.patch.object(lines_tool.voice_word_check, "require_model"), \
                mock.patch.object(lines_tool.voice_word_check, "check_folder", return_value=True), mock.patch("builtins.print"):
            self.assertEqual(lines_tool.run_lines(self.args), lines_tool.EXIT_FLAGGED)

    def test_reprocess_needs_the_earlier_report(self):
        (self.out / "report.json").unlink()
        with self.assertRaises(vp.InputError):
            self.check_inputs_without_models()

    def test_reprocess_refuses_a_dry_clip_made_under_another_voice_version(self):
        self.write_report([{**self.clip, "profile_version": 0}])
        with self.assertRaisesRegex(vp.InputError, "make it again"):
            self.check_inputs_without_models()

    def test_reprocess_refuses_a_changed_take_text_or_missing_dry_file(self):
        for change, expected in (({"take": 2}, "changed"), ({"text": "Evening."}, "changed")):
            self.write_report([{**self.clip, **change}])
            with self.assertRaisesRegex(vp.InputError, expected):
                self.check_inputs_without_models()
        self.write_report([self.clip])
        (self.out / "S_Voice_Hob_A_1_dry.wav").unlink()
        with self.assertRaisesRegex(vp.InputError, "missing"):
            self.check_inputs_without_models()

    def test_reprocess_refuses_a_line_the_earlier_run_never_made(self):
        self.write_report([])
        with self.assertRaisesRegex(vp.InputError, "wasn't made"):
            self.check_inputs_without_models()

    def test_a_changed_reference_stops_the_run_before_anything_else(self):
        write_reference(self.profile_folder / "reference.wav", seconds=7.0)
        with self.assertRaisesRegex(vp.InputError, "new voice version"):
            self.check_inputs_without_models()


class LockGateTests(TempFolderCase):
    def args(self, accept):
        return argparse.Namespace(recalibrate=False, accept_reference_words=accept, out=self.folder / "out")

    def context(self):
        return {"profile": valid_profile(), "folder": self.folder / "Hob", "clip": self.folder / "clip.wav", "entry": {"text": "Morning."}}

    def run_lock(self, accept, gate="heard: mourning"):
        with mock.patch.object(vp, "prepare_lock", return_value=self.context()), mock.patch.object(vp, "reference_word_gate", return_value=gate), \
                mock.patch.object(vp, "load_base", side_effect=StopHere) as load_base, mock.patch("builtins.print"):
            try:
                return vp.lock(self.args(accept)), load_base
            except StopHere:
                return "reached the model", load_base

    def test_differing_reference_words_stop_the_lock_before_any_model_loads(self):
        code, load_base = self.run_lock(accept=False)
        self.assertEqual(code, vp.EXIT_FLAGGED)
        load_base.assert_not_called()

    def test_accept_reference_words_lets_the_lock_go_on(self):
        code, load_base = self.run_lock(accept=True)
        self.assertEqual(code, "reached the model")
        load_base.assert_called_once()

    def test_a_clean_reference_needs_no_flag(self):
        code, _ = self.run_lock(accept=False, gate="")
        self.assertEqual(code, "reached the model")

    def test_the_parser_has_the_gate_flag(self):
        with mock.patch.object(sys, "argv", ["voice_profile.py", "lock", "--id", "Hob", "--accept-reference-words"]), \
                mock.patch.object(vp.voice_word_check, "run", side_effect=lambda work, name: work()) as run, \
                mock.patch.object(vp, "lock") as lock:
            vp.main()
        run.assert_called_once()
        self.assertTrue(lock.call_args.args[0].accept_reference_words)

    def test_prepare_lock_refuses_before_any_model_for_missing_inputs(self):
        root = self.folder / "profiles"
        root.mkdir()
        args = argparse.Namespace(profiles=root, id="Hob", impostors=[], recalibrate=False, new_version=False, clip=None, report=None, cast_sheet=None, calibration_lines=None, effect=None, language="English")
        with mock.patch.object(vp, "snapshot", side_effect=StopHere):
            with self.assertRaisesRegex(vp.InputError, "lock needs --clip, --report"):
                vp.prepare_lock(args)
            args.recalibrate = True
            with self.assertRaisesRegex(vp.InputError, "needs a locked profile"):
                vp.prepare_lock(args)
            args.recalibrate = False
            args.id = "bad id"
            with self.assertRaisesRegex(vp.InputError, "--id"):
                vp.prepare_lock(args)

    def test_a_locked_profile_needs_new_version_to_be_replaced(self):
        root = self.folder / "profiles"
        root.mkdir()
        self.make_profile_folder(root)
        clip = self.folder / "clip.wav"
        write_reference(clip)
        args = argparse.Namespace(profiles=root, id="Hob", impostors=[], recalibrate=False, new_version=False, clip=clip, report=clip, cast_sheet=clip, calibration_lines=clip, effect=None, language="English")
        with self.assertRaisesRegex(vp.InputError, "--new-version"):
            vp.prepare_lock(args)

    def make_profile_folder(self, root, profile_id="Hob"):
        folder = root / profile_id
        folder.mkdir()
        write_reference(folder / "reference.wav")
        profile = valid_profile(vp.sha256_file(folder / "reference.wav"))
        (folder / "profile.json").write_text(json.dumps(profile), encoding="utf-8")


class DesignEntryTests(TempFolderCase):
    def test_a_reference_must_be_a_designed_clip_from_the_report(self):
        clip = self.folder / "a.wav"
        write_reference(clip)
        report = {"clips": [{"file": "a.wav", "kind": "clone", "voice": "Hob", "text": "x", "source": "s", "seed": 1}]}
        with self.assertRaisesRegex(vp.InputError, "isn't a VoiceDesign clip"):
            vp.find_design_entry(report, clip)
        report["clips"][0]["kind"] = "design"
        self.assertEqual(vp.find_design_entry(report, clip)["voice"], "Hob")

    def test_a_clip_that_differs_from_the_reports_hash_is_refused(self):
        clip = self.folder / "a.wav"
        write_reference(clip)
        report = {"clips": [{"file": "a.wav", "kind": "reference", "voice": "Hob", "text": "x", "source": "s", "seed": 1, "sha256": "0" * 64}]}
        with self.assertRaisesRegex(vp.InputError, "SHA-256"):
            vp.find_design_entry(report, clip)

    def test_the_instruct_is_rebuilt_from_the_cast_sheet(self):
        sheet = {"characters": [{"id": "Hob", "description": "Gruff.", "lines": [{"text": "Hi.", "hint": "Slowly."}]}]}
        self.assertEqual(vp.rebuild_instruct({"voice": "Hob", "kind": "reference", "text": "Hi."}, sheet), "Gruff.")
        self.assertEqual(vp.rebuild_instruct({"voice": "Hob", "kind": "design", "text": "Hi."}, sheet), "Gruff. Delivery: Slowly.")
        with self.assertRaises(vp.InputError):
            vp.rebuild_instruct({"voice": "Hob", "kind": "design", "text": "Other."}, sheet)
        with self.assertRaises(vp.InputError):
            vp.rebuild_instruct({"voice": "Nobody", "kind": "reference", "text": "Hi."}, sheet)


# --- Impostor inputs and the model-side steps, with a fake model -----------------------------------------


class ImpostorInputTests(TempFolderCase):
    def report(self, name, clips):
        folder = self.folder / name
        folder.mkdir()
        for clip in clips:
            write_reference(folder / clip["file"])
        path = folder / "report.json"
        path.write_text(json.dumps({"clips": clips}), encoding="utf-8")
        return path

    def test_a_clone_whose_character_has_no_reference_is_refused(self):
        path = self.report("a", [{"file": "mia_clone.wav", "voice": "Mia", "kind": "clone"}])
        with self.assertRaisesRegex(vp.InputError, "no reference clip of them"):
            vp.impostor_inputs([path], "Hob")

    def test_an_incomplete_audition_cannot_supply_anchors(self):
        path = self.report("a", [{"file": "mia.wav", "voice": "Mia", "kind": "reference"}])
        report = json.loads(path.read_text(encoding="utf-8"))
        report["complete"] = False
        path.write_text(json.dumps(report), encoding="utf-8")
        with self.assertRaisesRegex(vp.InputError, "incomplete"):
            vp.impostor_inputs([path], "Hob")

    def test_the_reference_may_come_from_another_report(self):
        clone = self.report("a", [{"file": "mia_clone.wav", "voice": "Mia", "kind": "clone"}])
        reference = self.report("b", [{"file": "mia_ref.wav", "voice": "Mia", "kind": "reference"}])
        anchors, validation = vp.impostor_inputs([clone, reference], "Hob")
        self.assertEqual([a["voice"] for a in anchors], ["Mia"])
        self.assertEqual([v["voice"] for v in validation], ["Mia"])

    def test_the_targets_own_clips_are_neither_anchors_nor_validation(self):
        path = self.report("a", [{"file": "hob.wav", "voice": "Hob", "kind": "reference"}, {"file": "hob_clone.wav", "voice": "Hob", "kind": "clone"}])
        self.assertEqual(vp.impostor_inputs([path], "Hob"), ([], []))

    def test_a_listed_file_that_is_missing_is_bad_input(self):
        path = self.report("a", [{"file": "mia.wav", "voice": "Mia", "kind": "reference"}])
        (path.parent / "mia.wav").unlink()
        with self.assertRaisesRegex(vp.InputError, "isn't beside it"):
            vp.impostor_inputs([path], "Hob")


class FakeTorch:
    """Stands in for torch in clone_line: records the seeds, never needs a GPU."""

    def __init__(self):
        self.seeds = []
        self.cuda = mock.Mock()
        self.cuda.manual_seed_all.side_effect = lambda seed: self.seeds.append(("cuda", seed))

    def manual_seed(self, seed):
        self.seeds.append(("cpu", seed))


class FakeModel(TempFolderCase):
    """A fake Base model with only the two calls the tools may make, and patches for audio, torch and embedding.
    The fake wav is the file's name, so embed() can tell the dry clip from the processed one."""

    def setUp(self):
        super().setUp()
        self.torch = FakeTorch()
        patcher = mock.patch.dict(sys.modules, {"torch": self.torch})
        patcher.start()
        self.addCleanup(patcher.stop)
        self.tts = mock.Mock(spec=["create_voice_clone_prompt", "generate_voice_clone"])
        codes = mock.Mock()
        codes.detach.return_value.cpu.return_value.numpy.return_value.tobytes.return_value = b"codes"
        self.tts.create_voice_clone_prompt.return_value = [mock.Mock(ref_code=codes)]
        self.tts.generate_voice_clone.return_value = ([[0.0] * 24000], 24000)
        self.written = []
        self.rendered = []
        self.embedded = []
        self.vectors = {"reference.wav": [1.0, 0.0]}
        for name, replacement in (
            ("read_wav", lambda path: (Path(path).name, 24000)),
            ("write_wav", lambda path, wav, rate: self.written.append(Path(path).name)),
            ("render", lambda dry, final, effect: self.rendered.append((dry.name, final.name))),
            ("voiced_seconds", lambda wav, rate: 3.0),
            ("speaker_embedder", lambda tts: self.embed),
        ):
            patcher = mock.patch.object(vp, name, replacement)
            patcher.start()
            self.addCleanup(patcher.stop)

    def embed(self, wav, rate):
        self.embedded.append(wav)
        if wav.endswith("_dry.wav"):
            return [1.0, 0.1]
        return self.vectors.get(wav, [0.0, 1.0])


class CloneLineTests(FakeModel):
    def test_all_nine_settings_and_the_seed_reach_the_model(self):
        profile = valid_profile()
        profile["generation"]["temperature"] = 0.7
        vp.clone_line(self.tts, profile, ["prompt"], "Morning.", 1234, self.folder / "a_dry.wav")
        kwargs = self.tts.generate_voice_clone.call_args.kwargs
        for key, value in profile["generation"].items():
            self.assertEqual(kwargs[key], value)
        self.assertEqual(len(profile["generation"]), 9)
        self.assertEqual(kwargs["text"], "Morning.")
        self.assertEqual(kwargs["language"], "English")
        self.assertEqual(kwargs["voice_clone_prompt"], ["prompt"])
        self.assertEqual(kwargs["max_new_tokens"], vp.max_tokens_for("Morning."))
        self.assertEqual(self.torch.seeds, [("cpu", 1234), ("cuda", 1234)])
        self.assertEqual(self.written, ["a_dry.wav"])

    def test_the_prompt_is_a_list_built_in_icl_mode_from_the_reference_text(self):
        prompt, label = vp.build_prompt(self.tts, valid_profile(), self.folder / "reference.wav")
        self.assertIsInstance(prompt, list)
        self.assertEqual(len(label), vp.LABEL_LENGTH)
        kwargs = self.tts.create_voice_clone_prompt.call_args.kwargs
        self.assertEqual(kwargs["ref_text"], "Morning.")
        self.assertFalse(kwargs["x_vector_only_mode"])

    def test_the_fake_model_has_no_voice_design_call(self):
        with self.assertRaises(AttributeError):
            self.tts.generate_voice_design


class MakeClipsTests(FakeModel):
    def setUp(self):
        super().setUp()
        self.profiles = self.folder / "profiles"
        self.profiles.mkdir()
        folder = self.profiles / "Hob"
        folder.mkdir()
        write_reference(folder / "reference.wav")
        self.profile = valid_profile(vp.sha256_file(folder / "reference.wav"))
        self.out = self.folder / "out"
        self.out.mkdir()
        self.args = argparse.Namespace(profiles=self.profiles, out=self.out)
        self.lines = [{"id": "Hob.A.1", "text": "One.", "source": "s", "take": 1}, {"id": "Hob.A.2", "text": "Two.", "source": "s", "take": 2}]
        self.check = {**valid_check(), "anchors": [{"label": "abc", "embedding": [0.0, 1.0]}]}

    def run_make_clips(self):
        with mock.patch.object(vp, "load_base", return_value=self.tts), mock.patch("builtins.print"):
            return lines_tool.make_clips(self.args, self.profile, self.check, self.lines)

    def test_the_prompt_is_built_once_and_each_line_gets_its_own_seed(self):
        self.run_make_clips()
        self.tts.create_voice_clone_prompt.assert_called_once()
        calls = self.tts.generate_voice_clone.call_args_list
        self.assertEqual([call.kwargs["text"] for call in calls], ["One.", "Two."])
        seeds = [vp.seed_for("Hob", line["id"], line["take"]) for line in self.lines]
        self.assertEqual(self.torch.seeds, [("cpu", seeds[0]), ("cuda", seeds[0]), ("cpu", seeds[1]), ("cuda", seeds[1])])
        self.assertIs(calls[0].kwargs["voice_clone_prompt"], calls[1].kwargs["voice_clone_prompt"])

    def test_similarity_is_scored_on_the_dry_clip_and_the_report_names_the_processed_clip_for_the_word_check(self):
        clips = self.run_make_clips()
        self.assertEqual(self.written, ["S_Voice_Hob_A_1_dry.wav", "S_Voice_Hob_A_2_dry.wav"])
        self.assertEqual(self.rendered, [("S_Voice_Hob_A_1_dry.wav", "S_Voice_Hob_A_1.wav"), ("S_Voice_Hob_A_2_dry.wav", "S_Voice_Hob_A_2.wav")])
        scored = [name for name in self.embedded if name.startswith("S_Voice")]
        self.assertEqual(scored, ["S_Voice_Hob_A_1_dry.wav", "S_Voice_Hob_A_2_dry.wav"])
        self.assertEqual([clip["file"] for clip in clips], ["S_Voice_Hob_A_1.wav", "S_Voice_Hob_A_2.wav"])
        self.assertEqual([clip["dry_file"] for clip in clips], ["S_Voice_Hob_A_1_dry.wav", "S_Voice_Hob_A_2_dry.wav"])
        self.assertEqual(clips[0]["similarity_verdict"], vp.VERDICT_OK)
        self.assertEqual(clips[0]["profile_version"], 1)

    def test_without_a_check_every_verdict_is_listen_and_nothing_is_scored(self):
        self.check = None
        clips = self.run_make_clips()
        self.assertEqual({clip["similarity_verdict"] for clip in clips}, {vp.VERDICT_LISTEN})
        self.assertIsNone(clips[0]["d"])


class CalibrationRunTests(FakeModel):
    def setUp(self):
        super().setUp()
        self.out = self.folder / "out"
        self.profile = valid_profile()
        self.anchor_clip = self.folder / "mia_ref.wav"
        self.clone_clip = self.folder / "mia_clone.wav"
        write_reference(self.anchor_clip)
        self.clone_clip.write_bytes(b"different bytes")
        self.vectors["mia_ref.wav"] = [0.0, 1.0]
        self.vectors["mia_clone.wav"] = [0.0, 1.0]
        self.context = {
            "anchors": [{"voice": "Mia", "path": self.anchor_clip}],
            "validation": [{"voice": "Mia", "path": self.clone_clip}],
            "others": [],
        }

    def calibrate(self):
        with mock.patch("builtins.print"):
            return vp.calibrate_profile(self.tts, self.profile, self.folder / "reference.wav", self.context, self.out)

    def test_a_separable_voice_gets_an_enabled_check_with_one_entry_per_calibration_line(self):
        check, entries = self.calibrate()
        self.assertTrue(check["enabled"])
        self.assertEqual(check["reasons"], [])
        self.assertEqual(len(entries), 4)
        self.assertEqual(self.tts.create_voice_clone_prompt.call_count, 1)
        self.assertEqual(vp.check_problems(check), [])

    def test_anchors_carry_a_hash_label_and_an_embedding_and_no_name(self):
        check, _ = self.calibrate()
        self.assertEqual(len(check["anchors"]), 1)
        anchor = check["anchors"][0]
        self.assertEqual(set(anchor), {"label", "embedding"})
        self.assertEqual(anchor["label"], vp.label_of(vp.sha256_file(self.anchor_clip)))
        text = json.dumps(check)
        self.assertNotIn("Mia", text)
        self.assertNotIn("mia_ref", text)
        self.assertNotIn(str(self.folder), text)

    def test_an_impostor_that_reaches_the_threshold_turns_the_check_off(self):
        self.vectors["mia_clone.wav"] = [1.0, 0.1]
        check, _ = self.calibrate()
        self.assertFalse(check["enabled"])
        self.assertEqual(check["reasons"], ["impostor_reaches_threshold"])

    def test_no_anchors_turns_the_check_off(self):
        self.context.update(anchors=[], validation=[])
        check, entries = self.calibrate()
        self.assertFalse(check["enabled"])
        self.assertEqual(check["reasons"], ["no_anchors"])
        self.assertEqual(len(entries), 4)

    def test_a_disabled_calibration_still_writes_the_profile_and_exits_zero(self):
        self.vectors["mia_clone.wav"] = [1.0, 0.1]
        self.vectors["clip.wav"] = [1.0, 0.0]
        profiles = self.folder / "profiles"
        clip = self.folder / "clip.wav"
        write_reference(clip)
        profile = valid_profile(vp.sha256_file(clip))
        context = {**self.context, "profile": profile, "folder": profiles / "Hob", "clip": clip, "entry": {"text": "Morning."}}
        args = argparse.Namespace(recalibrate=False, accept_reference_words=False, out=self.out)
        with mock.patch.object(vp, "prepare_lock", return_value=context), mock.patch.object(vp, "reference_word_gate", return_value=""), \
                mock.patch.object(vp, "load_base", return_value=self.tts), mock.patch.object(vp.voice_word_check, "check_folder", return_value=False), \
                mock.patch("builtins.print"):
            code = vp.lock(args)
        self.assertEqual(code, vp.EXIT_PASSED)
        written = json.loads((profiles / "Hob" / "check.json").read_text(encoding="utf-8"))
        self.assertFalse(written["enabled"])
        self.assertEqual(written["reasons"], ["impostor_reaches_threshold"])
        self.assertEqual(json.loads((profiles / "Hob" / "profile.json").read_text(encoding="utf-8"))["id"], "Hob")
        self.assertTrue((profiles / "Hob" / "reference.wav").is_file())
        self.assertTrue((self.out / "calibration" / "report.json").is_file())


class KeptClipsTests(TempFolderCase):
    def setUp(self):
        super().setUp()
        profile = valid_profile("b" * 64)
        self.profile = profile
        clips = []
        for number, (version, sha) in enumerate([(1, "b" * 64), (1, "c" * 64), (2, "b" * 64)], start=1):
            name = f"S_Voice_Hob_A_{number}.wav"
            (self.folder / name).write_bytes(b"x")
            clips.append({"id": f"Hob.A.{number}", "file": name, "profile_version": version, "profile_sha256": sha})
        (self.folder / "report.json").write_text(json.dumps({"clips": clips}), encoding="utf-8")

    def test_without_a_profile_every_other_line_is_kept(self):
        self.assertEqual([c["id"] for c in lines_tool.kept_clips(self.folder, {"Hob.A.1"})], ["Hob.A.2", "Hob.A.3"])

    def test_clips_made_under_another_version_or_reference_are_dropped(self):
        self.assertEqual([c["id"] for c in lines_tool.kept_clips(self.folder, set(), self.profile)], ["Hob.A.1"])

    def test_a_clip_whose_file_is_gone_is_dropped(self):
        (self.folder / "S_Voice_Hob_A_1.wav").unlink()
        self.assertEqual(lines_tool.kept_clips(self.folder, set(), self.profile), [])

    def test_no_report_keeps_nothing(self):
        (self.folder / "report.json").unlink()
        self.assertEqual(lines_tool.kept_clips(self.folder, set(), self.profile), [])


class RecalibrateFlagTests(TempFolderCase):
    def args(self, **changes):
        root = self.folder / "profiles"
        root.mkdir(exist_ok=True)
        base = dict(profiles=root, id="Hob", impostors=[], recalibrate=True, new_version=False, clip=None, report=None, cast_sheet=None, calibration_lines=None, effect=None, language="English")
        return argparse.Namespace(**{**base, **changes})

    def test_recalibrate_refuses_the_flags_that_make_a_new_voice(self):
        for name, value in (("clip", Path("a.wav")), ("report", Path("r.json")), ("cast_sheet", Path("c.json")), ("effect", Path("e.json")), ("calibration_lines", Path("l.json")), ("new_version", True)):
            with self.subTest(flag=name), mock.patch.object(vp, "snapshot", side_effect=StopHere):
                with self.assertRaisesRegex(vp.InputError, "--" + name.replace("_", "-")):
                    vp.prepare_lock(self.args(**{name: value}))

    def test_a_refused_recalibrate_exits_with_bad_input_before_any_model(self):
        with mock.patch.object(vp, "load_base", side_effect=StopHere):
            code = vp.voice_word_check.run(lambda: vp.lock(self.args(clip=Path("a.wav"), accept_reference_words=False, out=self.folder / "out")), "voice_profile")
        self.assertEqual(code, vp.EXIT_BAD_INPUT)


class WriteCheckJsonTests(TempFolderCase):
    def test_the_file_round_trips_with_one_line_per_anchor(self):
        check = {**valid_check(), "anchors": [{"label": "a" * 12, "embedding": [0.1] * 50}, {"label": "b" * 12, "embedding": [0.2] * 50}]}
        path = self.folder / "check.json"
        vp.write_check_json(path, check)
        self.assertEqual(json.loads(path.read_text(encoding="utf-8")), check)
        self.assertLess(len(path.read_text(encoding="utf-8").splitlines()), 40)
        self.assertEqual(vp.check_problems(check), [])


if __name__ == "__main__":
    unittest.main()
