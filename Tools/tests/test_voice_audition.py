# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import hashlib
import io
import json
import sys
import tempfile
import unittest
from contextlib import ExitStack
from pathlib import Path
from unittest import mock

# The audition tool imports the word check by its bare name, as it does when run as a script from Tools/.
TOOLS = Path(__file__).resolve().parents[1]
if str(TOOLS) not in sys.path:
    sys.path.append(str(TOOLS))

import voice_audition as audition
from Tools.tests.test_voice_profile import valid_profile, write_reference
from Tools.tests.test_voice_word_check import write_fake_whisper


def character(voice="Grower", seed=7, lines=None):
    return {
        "id": voice,
        "seed": seed,
        "description": "A warm, unhurried voice.",
        "reference": {"text": "Morning.", "source": "test"},
        "lines": [{"mood": "warm", "hint": "Gently.", "text": "Rain again.", "source": "test"}] if lines is None else lines,
    }


class CastSheetTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.path = self.folder / "voices.json"

    def write_sheet(self, characters):
        self.path.write_text(json.dumps({"language": "English", "characters": characters}), encoding="utf-8")

    def test_only_picks_characters_and_a_character_may_have_no_lines(self):
        self.write_sheet([character("Grower"), character("Neighbour", lines=[])])
        _, everyone = audition.read_cast_sheet(self.path, None)
        _, picked = audition.read_cast_sheet(self.path, ["Neighbour"])
        self.assertEqual([entry["id"] for entry in everyone], ["Grower", "Neighbour"])
        self.assertEqual([entry["id"] for entry in picked], ["Neighbour"])

    def test_every_problem_in_a_character_is_reported_at_once(self):
        broken = character(seed=True)
        del broken["description"]
        broken["lines"][0]["mood"] = "warm and slow"
        self.write_sheet([broken])
        with self.assertRaises(audition.InputError) as caught:
            audition.read_cast_sheet(self.path, None)
        for problem in ["Grower needs a description", "Grower needs a whole-number seed", "Grower line 1 needs a mood"]:
            self.assertIn(problem, str(caught.exception))

    def test_duplicate_ids_and_unknown_only_names_are_bad_input(self):
        self.write_sheet([character("Grower"), character("Grower")])
        with self.assertRaisesRegex(audition.InputError, "more than one character with the id Grower"):
            audition.read_cast_sheet(self.path, None)
        self.write_sheet([character("Grower")])
        with self.assertRaisesRegex(audition.InputError, "--only names characters that aren't in .*: grower"):
            audition.read_cast_sheet(self.path, ["grower"])


class ReportMarkdownTests(unittest.TestCase):
    def test_the_wer_column_shows_each_clips_verdict(self):
        def clip(name, wer, verdict):
            return {"file": name, "mood": "warm", "seconds": 1.0, "generate_s": 1.0, "real_time_factor": 1.0, "peak_dbfs": -3.0, "voiced_fraction": 0.9, "hit_cap": False, "wer": wer, "verdict": verdict}

        report = {
            "gpu": "test",
            "passes": {},
            "word_check": {"model": "whisper", "flag_wer_above": 0.15, "flagged": ["listen.wav", "broken.wav"], "broken": ["broken.wav"]},
            "clips": [clip("fine.wav", 0.0, "ok"), clip("listen.wav", 0.05, "listen"), clip("broken.wav", 0.4, "broken")],
        }
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "report.md"
            audition.write_markdown(report, path)
            rows = {line.split("|")[1].strip(): line for line in path.read_text(encoding="utf-8").splitlines() if line.startswith("| ") and ".wav" in line}
        self.assertTrue(rows["fine.wav"].rstrip().endswith("| 0.0 |"))
        self.assertTrue(rows["listen.wav"].rstrip().endswith("LISTEN |"))
        self.assertTrue(rows["broken.wav"].rstrip().endswith("PROBABLY BROKEN |"))
        self.assertNotIn("LISTEN", rows["fine.wav"])


class CheckInputsTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.hub = self.folder / "hub"
        self.whisper = self.folder / "whisper"
        self.out = self.folder / "out"
        self.out.mkdir()
        voices = self.folder / "voices.json"
        voices.write_text(json.dumps({"language": "English", "characters": [character()]}), encoding="utf-8")
        self.args = argparse.Namespace(voices=voices, out=self.out, only=None, profiles=None, skip_design=False, skip_clone=False, no_word_check=False)
        patches = [mock.patch.object(audition, "HUB", self.hub), mock.patch.object(audition.voice_word_check, "WHISPER_DIR", self.whisper)]
        for patch in patches:
            patch.start()
            self.addCleanup(patch.stop)

    def add_model(self, model):
        repo, revision = model
        folder = self.hub / ("models--" + repo.replace("/", "--")) / "snapshots" / revision
        folder.mkdir(parents=True)
        config = {"talker_config": {"codec_language_id": {"english": 1, "german": 2, "beijing_dialect": 3}}}
        for name in audition.voice_profile.QWEN_FILES:
            (folder / name).parent.mkdir(parents=True, exist_ok=True)
            (folder / name).write_bytes(b"x")
        (folder / "config.json").write_text(json.dumps(config), encoding="utf-8")

    def add_whisper(self):
        write_fake_whisper(self.whisper)

    def test_both_skip_flags_make_nothing(self):
        self.args.skip_design = self.args.skip_clone = True
        with self.assertRaisesRegex(audition.InputError, "makes nothing"):
            audition.check_inputs(self.args)

    def test_case_only_ids_are_rejected_before_outputs_or_model_checks(self):
        self.args.voices.write_text(
            json.dumps({"language": "English", "characters": [character("Grower"), character("grower")]}),
            encoding="utf-8",
        )
        self.args.only = ["Grower"]
        self.args.out = self.folder / "new-out"

        with mock.patch.object(audition, "snapshot") as snapshot, \
                mock.patch.object(audition.voice_word_check, "require_model") as require_model, \
                mock.patch.object(audition, "generate_reports") as generate_reports:
            with self.assertRaisesRegex(audition.InputError, "character ids Grower and grower differ only by case"):
                audition.audition(self.args)

        snapshot.assert_not_called()
        require_model.assert_not_called()
        generate_reports.assert_not_called()
        self.assertFalse(self.args.out.exists())

    def test_each_missing_model_is_named_before_any_loads(self):
        with self.assertRaisesRegex(audition.InputError, "no Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign revision"):
            audition.check_inputs(self.args)
        self.add_model(audition.DESIGN_MODEL)
        with self.assertRaisesRegex(audition.InputError, "no Qwen/Qwen3-TTS-12Hz-1.7B-Base revision"):
            audition.check_inputs(self.args)
        self.add_model(audition.BASE_MODEL)
        with self.assertRaisesRegex(audition.InputError, "no Whisper model"):
            audition.check_inputs(self.args)
        self.add_whisper()
        _, characters, _ = audition.check_inputs(self.args)
        self.assertEqual([entry["id"] for entry in characters], ["Grower"])

    def test_a_half_downloaded_model_is_named_before_any_loads(self):
        self.add_model(audition.DESIGN_MODEL)
        self.add_model(audition.BASE_MODEL)
        self.add_whisper()
        repo, revision = audition.BASE_MODEL
        (self.hub / ("models--" + repo.replace("/", "--")) / "snapshots" / revision / "speech_tokenizer" / "model.safetensors").unlink()
        with self.assertRaisesRegex(audition.InputError, "missing or has empty speech_tokenizer/model.safetensors"):
            audition.check_inputs(self.args)

    def test_language_is_checked_against_the_models_and_the_word_check_before_any_loads(self):
        self.add_model(audition.DESIGN_MODEL)
        self.add_model(audition.BASE_MODEL)
        self.add_whisper()
        sheet = json.loads(self.args.voices.read_text(encoding="utf-8"))
        sheet["language"] = "Klingon"
        self.args.voices.write_text(json.dumps(sheet), encoding="utf-8")
        with self.assertRaisesRegex(audition.InputError, "language Klingon isn't one"):
            audition.check_inputs(self.args)
        sheet["language"] = "German"
        self.args.voices.write_text(json.dumps(sheet), encoding="utf-8")
        with self.assertRaisesRegex(audition.InputError, "word check hears English only"):
            audition.check_inputs(self.args)
        self.args.no_word_check = True
        _, characters, _ = audition.check_inputs(self.args)
        self.assertEqual([entry["id"] for entry in characters], ["Grower"])

    def test_cloning_alone_needs_the_saved_reference_clips(self):
        self.add_model(audition.BASE_MODEL)
        self.args.skip_design = True
        self.args.no_word_check = True
        with self.assertRaisesRegex(audition.InputError, "Grower_0_reference.wav; run the design pass first"):
            audition.check_inputs(self.args)
        audition.reference_path(self.out, "Grower").write_bytes(b"")
        _, characters, _ = audition.check_inputs(self.args)
        self.assertEqual([entry["id"] for entry in characters], ["Grower"])


class ProfileAuditionTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        root = Path(folder.name)
        self.out = root / "out"
        self.voices = root / "voices.json"
        self.profiles = root / "profiles"
        self.tts = mock.Mock()
        self.tts.create_voice_clone_prompt.side_effect = lambda **kwargs: kwargs["ref_text"]
        self.tts.generate_voice_design.return_value = ([mock.sentinel.design], 24000)
        self.tts.generate_voice_clone.return_value = ([mock.sentinel.clone], 24000)
        self.torch = mock.Mock(__version__="test")
        self.torch.cuda.get_device_name.return_value = "test GPU"
        self.torch.cuda.max_memory_allocated.return_value = 0
        self.soundfile = mock.Mock()
        self.soundfile.read.side_effect = self.read_fake_reference
        self.stderr = io.StringIO()

        patches = ExitStack()
        self.addCleanup(patches.close)
        patches.enter_context(mock.patch.dict(sys.modules, {"torch": self.torch, "soundfile": self.soundfile}))
        patches.enter_context(mock.patch("sys.stdout", new_callable=io.StringIO))
        patches.enter_context(mock.patch("sys.stderr", self.stderr))
        self.snapshot = patches.enter_context(mock.patch.object(audition, "snapshot"))
        patches.enter_context(mock.patch.object(audition, "model_languages", return_value={"auto", "english", "french"}))
        self.load = patches.enter_context(mock.patch.object(audition, "load", return_value=(self.tts, 0.0)))
        patches.enter_context(mock.patch.object(audition, "save", side_effect=self.save_fake_clip))
        patches.enter_context(mock.patch.object(audition, "measure", return_value={
            "seconds": 1.0, "peak_dbfs": -3.0, "voiced_fraction": 0.9,
        }))

    def save_fake_clip(self, path, wav, rate):
        path.write_bytes(wav.name.encode("ascii"))

    def read_fake_reference(self, source, dtype):
        samples = source.read() if isinstance(source, io.BytesIO) else Path(source).read_bytes()
        return hashlib.sha256(samples).hexdigest(), 24000

    def write_sheet(self, *characters):
        self.voices.write_text(json.dumps({"language": "English", "characters": characters}), encoding="utf-8")

    def add_profile(self, voice, version=2, temperature=0.6):
        folder = self.profiles / voice
        folder.mkdir(parents=True)
        reference = folder / "reference.wav"
        write_reference(reference, seconds=3 + version)
        profile = valid_profile(audition.voice_profile.sha256_file(reference))
        profile.update(id=voice, version=version, language="French")
        profile["reference"]["text"] = f"{voice} locked transcript."
        profile["generation"]["temperature"] = temperature
        (folder / "profile.json").write_text(json.dumps(profile), encoding="utf-8")
        return reference, profile

    def run_cli(self, *options):
        argv = ["voice_audition.py", "--voices", str(self.voices), "--out", str(self.out), "--no-word-check", *options]
        with mock.patch.object(sys, "argv", argv):
            return audition.main()

    def assert_rejected(self, reason, *options):
        code = self.run_cli("--profiles", str(self.profiles), *options)
        self.assertEqual(code, audition.voice_word_check.EXIT_BAD_INPUT, self.stderr.getvalue())
        self.assertIn(reason, self.stderr.getvalue())
        self.snapshot.assert_not_called()
        self.load.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_selected_profiles_supply_the_clone_audio_transcript_and_generation_settings(self):
        voices = [character("Grower"), character("Neighbour", seed=21), character("Other")]
        self.write_sheet(*voices)
        locked = [self.add_profile("Grower"), self.add_profile("Neighbour", version=3, temperature=0.7)]

        code = self.run_cli("--profiles", str(self.profiles), "--skip-design", "--only", "Grower", "Neighbour")

        self.assertEqual(code, audition.EXIT_PASSED, self.stderr.getvalue())
        self.load.assert_called_once_with(audition.BASE_MODEL)
        self.tts.generate_voice_design.assert_not_called()
        self.assertEqual(self.soundfile.read.call_count, len(locked))
        self.assertEqual(self.tts.create_voice_clone_prompt.call_args_list, [
            mock.call(ref_audio=(profile["reference"]["sha256"], 24000), ref_text=profile["reference"]["text"], x_vector_only_mode=False)
            for _, profile in locked
        ])
        self.assertEqual(self.tts.generate_voice_clone.call_args_list, [
            mock.call(text="Rain again.", language=profile["language"], voice_clone_prompt=profile["reference"]["text"],
                      max_new_tokens=audition.max_tokens_for("Rain again."), **profile["generation"])
            for _, profile in locked
        ])
        report = audition.voice_word_check.read_report(self.out)
        self.assertTrue(report["complete"])
        self.assertEqual(
            [(clip["file"], clip["profile_version"], clip["profile_sha256"], clip["seed"]) for clip in report["clips"]],
            [(f"{voice['id']}_1_warm_clone.wav", profile["version"], profile["reference"]["sha256"], voice["seed"] + 101)
             for voice, (_, profile) in zip(voices, locked)],
        )

    def test_clone_uses_the_validated_reference_if_the_file_changes_during_design(self):
        self.write_sheet(character())
        reference, profile = self.add_profile("Grower")
        original_hash = profile["reference"]["sha256"]

        def generate_design(**kwargs):
            write_reference(reference, seconds=6)
            return self.tts.generate_voice_design.return_value

        self.tts.generate_voice_design.side_effect = generate_design
        code = self.run_cli("--profiles", str(self.profiles))

        self.assertEqual(code, audition.EXIT_PASSED, self.stderr.getvalue())
        self.assertEqual(self.load.call_args_list, [mock.call(audition.DESIGN_MODEL), mock.call(audition.BASE_MODEL)])
        self.assertTrue(audition.reference_path(self.out, "Grower").is_file())
        self.tts.create_voice_clone_prompt.assert_called_once_with(
            ref_audio=(original_hash, 24000), ref_text=profile["reference"]["text"], x_vector_only_mode=False,
        )
        self.assertNotEqual(audition.voice_profile.sha256_file(reference), original_hash)

    def test_default_audition_clones_the_new_design_reference_with_cast_settings(self):
        self.write_sheet(character())

        code = self.run_cli()

        self.assertEqual(code, audition.EXIT_PASSED, self.stderr.getvalue())
        self.assertEqual(self.load.call_args_list, [mock.call(audition.DESIGN_MODEL), mock.call(audition.BASE_MODEL)])
        self.soundfile.read.assert_called_once_with(str(audition.reference_path(self.out, "Grower")), dtype="float32")
        self.tts.create_voice_clone_prompt.assert_called_once_with(
            ref_audio=(hashlib.sha256(b"design").hexdigest(), 24000), ref_text="Morning.", x_vector_only_mode=False,
        )
        self.tts.generate_voice_clone.assert_called_once_with(
            text="Rain again.", language="English", voice_clone_prompt="Morning.",
            max_new_tokens=audition.max_tokens_for("Rain again."), **audition.voice_profile.DEFAULT_GENERATION,
        )
        report = audition.voice_word_check.read_report(self.out)
        self.assertEqual([clip["kind"] for clip in report["clips"]], ["reference", "design", "clone"])
        self.assertEqual(report["clips"][-1]["seed"], 108)
        self.assertNotIn("profile_version", report["clips"][-1])

    def test_missing_selected_profile_is_bad_input(self):
        self.write_sheet(character("Grower"), character("Neighbour"))
        self.add_profile("Grower")
        self.assert_rejected(str(self.profiles / "Neighbour" / "profile.json"))

    def test_changed_reference_hash_is_bad_input(self):
        self.write_sheet(character())
        reference, _ = self.add_profile("Grower")
        write_reference(reference, seconds=6)
        self.assert_rejected("the reference was changed", "--skip-design")

    def test_numeric_character_id_is_bad_input(self):
        self.write_sheet(character(7))
        self.assert_rejected("needs an id", "--skip-design")

    def test_malformed_effect_id_in_a_selected_profile_is_bad_input(self):
        self.write_sheet(character())
        reference, profile = self.add_profile("Grower")
        profile["effect"]["id"] = []
        (reference.parent / "profile.json").write_text(json.dumps(profile), encoding="utf-8")
        self.assert_rejected("effect", "--skip-design")

    def test_profiles_cannot_be_requested_without_cloning(self):
        self.write_sheet(character())
        self.assert_rejected("--skip-clone", "--skip-clone")


class AuditionReportTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        root = Path(folder.name)
        self.out = root / "out"
        self.out.mkdir()
        voices = root / "voices.json"
        voices.write_text(json.dumps({"language": "English", "characters": [character()]}), encoding="utf-8")
        self.args = argparse.Namespace(voices=voices, out=self.out, only=None, profiles=None, skip_design=False, skip_clone=False, no_word_check=False)
        self.path = self.out / "report.json"
        self.clip = self.out / "Grower_0_reference.wav"
        fake_torch = mock.Mock(__version__="test", cuda=mock.Mock())
        fake_torch.cuda.get_device_name.return_value = "test GPU"
        patches = [
            mock.patch.dict(sys.modules, {"torch": fake_torch}),
            mock.patch("sys.stdout"),
            mock.patch.object(audition, "snapshot"),
            mock.patch.object(audition, "model_languages", return_value={"auto", "english"}),
            mock.patch.object(audition.voice_word_check, "require_model"),
            mock.patch.object(audition, "design_pass", side_effect=self.fake_design_pass),
        ]
        for patch in patches:
            patch.start()
            self.addCleanup(patch.stop)

    def test_standalone_check_blocks_an_audition_to_the_same_folder(self):
        self.clip.write_bytes(b"previous clip")
        self.path.write_text(json.dumps({"clips": [{"file": self.clip.name, "text": "Morning."}]}), encoding="utf-8")
        self.args.no_word_check = True

        def transcribe(_, path):
            with self.assertRaisesRegex(audition.InputError, "already in use"):
                audition.audition(self.args)
            self.assertEqual(path.read_bytes(), b"previous clip")
            return "Morning."

        with mock.patch.object(audition, "clone_pass"), mock.patch.object(audition.voice_word_check, "load_recognizer"), \
                mock.patch.object(audition.voice_word_check, "transcribe", side_effect=transcribe):
            self.assertEqual(audition.voice_word_check.check_folder(self.out), [])

    def fake_design_pass(self, sheet, characters, out_dir, report):
        self.clip.write_bytes(b"new WAV")
        report["clips"].append({
            "file": self.clip.name, "text": characters[0]["reference"]["text"],
            "mood": "neutral", "seconds": 1.0, "generate_s": 1.0, "real_time_factor": 1.0,
            "peak_dbfs": -3.0, "voiced_fraction": 0.9, "hit_cap": False,
        })
        report["passes"]["design"] = {"load_s": 1.0, "peak_vram_gb": 1.0}

    def read_report(self):
        return json.loads(self.path.read_text(encoding="utf-8"))

    def test_second_pass_failure_leaves_fresh_incomplete_first_pass_report(self):
        self.args.no_word_check = True
        self.clip.write_bytes(b"old WAV")
        unused_reference = self.out / "Neighbour_0_reference.wav"
        unused_reference.write_bytes(b"saved reference")
        self.path.write_text(json.dumps({"clips": [{"file": self.clip.name, "text": "Old script."}]}), encoding="utf-8")
        for name in ("report.md", "words.md"):
            (self.out / name).write_text("stale", encoding="utf-8")

        with mock.patch.object(audition, "clone_pass", side_effect=RuntimeError("clone crashed")):
            with self.assertRaisesRegex(RuntimeError, "clone crashed"):
                audition.audition(self.args)

        report = self.read_report()
        self.assertEqual([clip["text"] for clip in report["clips"]], ["Morning."])
        self.assertIs(report.get("complete"), False)
        self.assertEqual(list(report["passes"]), ["design"])
        self.assertEqual(self.clip.read_bytes(), b"new WAV")
        self.assertEqual(unused_reference.read_bytes(), b"saved reference")
        self.assertFalse((self.out / "report.md").exists())
        self.assertFalse((self.out / "words.md").exists())

    def test_word_check_failure_leaves_report_incomplete(self):
        self.args.skip_clone = True
        with mock.patch.object(audition.voice_word_check, "load_recognizer"):
            with mock.patch.object(audition.voice_word_check, "transcribe", side_effect=RuntimeError("recognizer crashed")):
                with self.assertRaisesRegex(RuntimeError, "recognizer crashed"):
                    audition.audition(self.args)

        report = self.read_report()
        self.assertIs(report.get("complete"), False)
        self.assertEqual(list(report["passes"]), ["design"])
        self.assertFalse((self.out / "words.md").exists())

    def test_completed_report_includes_optional_word_check(self):
        self.args.skip_clone = True
        with mock.patch.object(audition.voice_word_check, "load_recognizer"):
            with mock.patch.object(audition.voice_word_check, "transcribe", return_value="Evening."):
                self.assertEqual(audition.audition(self.args), audition.EXIT_FLAGGED)

        report = audition.voice_word_check.read_report(self.out)
        self.assertIs(report.get("complete"), True)
        self.assertEqual(report["word_check"]["flagged"], [self.clip.name])
        self.assertIn("1 flagged", (self.out / "report.md").read_text(encoding="utf-8"))
        self.assertTrue((self.out / "words.md").is_file())


class LengthCapReportTests(unittest.TestCase):
    def test_record_marks_audio_at_the_95_percent_cap_boundary(self):
        cap = 100
        threshold = audition.HIT_CAP_FRACTION * cap / audition.CODEC_HZ

        for seconds, expected in ((threshold - 0.01, False), (threshold, True)):
            with self.subTest(seconds=seconds):
                report = {"clips": []}
                stats = {"seconds": seconds, "peak_dbfs": -3.0}
                with mock.patch.object(audition, "measure", return_value=stats), \
                        mock.patch.object(audition.voice_profile, "sha256_file", return_value="hash"), \
                        mock.patch("builtins.print"):
                    audition.record(report, {"voice": "Grower"}, Path("clip.wav"), None, 24000, 1.0, cap)

                self.assertIs(report["clips"][0]["hit_cap"], expected)


if __name__ == "__main__":
    unittest.main()
