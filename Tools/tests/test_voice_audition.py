# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

# The audition tool imports the word check by its bare name, as it does when run as a script from Tools/.
TOOLS = Path(__file__).resolve().parents[1]
if str(TOOLS) not in sys.path:
    sys.path.append(str(TOOLS))

import voice_audition as audition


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
        self.args = argparse.Namespace(voices=voices, out=self.out, only=None, skip_design=False, skip_clone=False, no_word_check=False)
        patches = [mock.patch.object(audition, "HUB", self.hub), mock.patch.object(audition.voice_word_check, "WHISPER_DIR", self.whisper)]
        for patch in patches:
            patch.start()
            self.addCleanup(patch.stop)

    def add_model(self, model):
        repo, revision = model
        (self.hub / ("models--" + repo.replace("/", "--")) / "snapshots" / revision).mkdir(parents=True)

    def add_whisper(self):
        self.whisper.mkdir()
        (self.whisper / "model.safetensors").write_bytes(b"")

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
        _, characters = audition.check_inputs(self.args)
        self.assertEqual([entry["id"] for entry in characters], ["Grower"])

    def test_cloning_alone_needs_the_saved_reference_clips(self):
        self.add_model(audition.BASE_MODEL)
        self.args.skip_design = True
        self.args.no_word_check = True
        with self.assertRaisesRegex(audition.InputError, "Grower_0_reference.wav; run the design pass first"):
            audition.check_inputs(self.args)
        audition.reference_path(self.out, "Grower").write_bytes(b"")
        _, characters = audition.check_inputs(self.args)
        self.assertEqual([entry["id"] for entry in characters], ["Grower"])


class AuditionReportTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        root = Path(folder.name)
        self.out = root / "out"
        self.out.mkdir()
        voices = root / "voices.json"
        voices.write_text(json.dumps({"language": "English", "characters": [character()]}), encoding="utf-8")
        self.args = argparse.Namespace(voices=voices, out=self.out, only=None, skip_design=False, skip_clone=False, no_word_check=False)
        self.path = self.out / "report.json"
        self.clip = self.out / "Grower_0_reference.wav"
        fake_torch = mock.Mock(__version__="test", cuda=mock.Mock())
        fake_torch.cuda.get_device_name.return_value = "test GPU"
        patches = [
            mock.patch.dict(sys.modules, {"torch": fake_torch}),
            mock.patch("sys.stdout"),
            mock.patch.object(audition, "snapshot"),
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


if __name__ == "__main__":
    unittest.main()
