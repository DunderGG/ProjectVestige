# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from Tools import voice_word_check as check


class WordsTests(unittest.TestCase):
    def test_numbers_match_their_spoken_words(self):
        self.assertEqual(check.words("sixty-five"), check.words("65"))
        self.assertEqual(check.words("1,250 coins"), ["one", "thousand", "two", "hundred", "fifty", "coins"])
        self.assertEqual(check.words("100%"), ["one", "hundred", "percent"])

    def test_contractions_match_their_long_forms(self):
        self.assertEqual(check.words("You\u2019re late, and I can\u2019t wait."), check.words("you are late and I cannot wait"))
        self.assertEqual(check.words("We'll see; they've gone"), ["we", "will", "see", "they", "have", "gone"])
        self.assertEqual(check.words("it's slick"), check.words("its slick"))

    def test_dashes_and_punctuation_separate_words(self):
        self.assertEqual(check.words("Rain\u2014again. Dry/wet?"), ["rain", "again", "dry", "wet"])

    def test_accents_are_ignored(self):
        self.assertEqual(check.words("Na\u00efve caf\u00e9"), ["naive", "cafe"])


class WordErrorRateTests(unittest.TestCase):
    def test_spelling_differences_are_not_errors(self):
        self.assertEqual(check.word_error_rate("It's sixty-five, you are sure?", "it is 65 you're sure"), 0.0)

    def test_missing_extra_and_wrong_words_count_against_the_script(self):
        self.assertEqual(check.word_error_rate("a b c d", "a b d"), 0.25)
        self.assertEqual(check.word_error_rate("a b c d", "a x c d e"), 0.5)

    def test_silence_is_a_full_miss(self):
        self.assertEqual(check.word_error_rate("hello there", ""), 1.0)


LETTERS = "a b c d e f g h i j k l m n o p q r s t".split()


def wrong_first(count, length):
    """A script of length letter-words and a hearing of it with the first count words wrong."""
    script = LETTERS[:length]
    return " ".join(script), " ".join(["x"] * count + script[count:])


class CheckFolderTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.out_dir = Path(folder.name)
        self.model_dir = self.out_dir / "whisper"
        self.model_dir.mkdir()

    def write_report(self, clips):
        (self.out_dir / "report.json").write_text(json.dumps({"clips": clips}), encoding="utf-8")
        for clip in clips:
            (self.out_dir / clip["file"]).write_bytes(b"")

    def test_missing_clip_is_reported_before_loading_the_model(self):
        (self.out_dir / "report.json").write_text(json.dumps({"clips": [{"file": "Grower_1_warm_clone.wav", "text": "Morning."}]}), encoding="utf-8")
        with mock.patch.object(check, "load_recognizer") as load:
            with self.assertRaisesRegex(check.InputError, "Grower_1_warm_clone.wav"):
                check.check_folder(self.out_dir, self.model_dir)
        load.assert_not_called()

    def test_missing_model_is_reported_before_loading_it(self):
        self.write_report([{"file": "Grower_1_warm_clone.wav", "text": "Morning."}])
        with mock.patch.object(check, "load_recognizer") as load:
            with self.assertRaisesRegex(check.InputError, "no Whisper model"):
                check.check_folder(self.out_dir, self.model_dir)
        load.assert_not_called()

    def test_malformed_report_is_bad_input(self):
        (self.out_dir / "report.json").write_text("{not json", encoding="utf-8")
        with self.assertRaisesRegex(check.InputError, "isn't valid JSON"):
            check.check_folder(self.out_dir, self.model_dir)
        (self.out_dir / "report.json").write_text(json.dumps({"clips": [{"file": "a.wav"}]}), encoding="utf-8")
        with self.assertRaisesRegex(check.InputError, "each with a file and a text"):
            check.check_folder(self.out_dir, self.model_dir)

    def test_a_clip_is_flagged_only_over_the_threshold_before_rounding(self):
        at_threshold, heard_at = wrong_first(3, 20)
        just_over, heard_over = wrong_first(2, 13)
        self.write_report([{"file": "at.wav", "text": at_threshold}, {"file": "over.wav", "text": just_over}])
        (self.model_dir / "model.safetensors").write_bytes(b"")
        heard = {"at.wav": heard_at, "over.wav": heard_over}
        with mock.patch.object(check, "load_recognizer"), mock.patch.object(check, "transcribe", side_effect=lambda _, path: heard[path.name]), mock.patch("sys.stdout"):
            flagged = check.check_folder(self.out_dir, self.model_dir)

        self.assertEqual(flagged, ["over.wav"])
        report = json.loads((self.out_dir / "report.json").read_text(encoding="utf-8"))
        self.assertEqual(report["word_check"], {"model": "whisper", "flag_wer_above": 0.15, "flagged": ["over.wav"]})
        self.assertEqual([(clip["heard"], clip["wer"]) for clip in report["clips"]], [(heard_at, 0.15), (heard_over, 0.15)])
        words_md = (self.out_dir / "words.md").read_text(encoding="utf-8")
        self.assertIn("## at.wav: WER 0.15\n", words_md)
        self.assertIn("## over.wav: WER 0.15 **FLAGGED**", words_md)


class RunTests(unittest.TestCase):
    def test_failures_get_their_own_exit_codes(self):
        def bad_input():
            raise check.InputError("no cast sheet")

        def crash():
            raise RuntimeError("CUDA out of memory")

        with mock.patch("sys.stderr"):
            self.assertEqual(check.run(lambda: check.EXIT_FLAGGED, "tool"), 1)
            self.assertEqual(check.run(bad_input, "tool"), 2)
            self.assertEqual(check.run(crash, "tool"), 3)


if __name__ == "__main__":
    unittest.main()
