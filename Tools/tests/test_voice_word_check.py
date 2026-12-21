# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import json
import tempfile
import time
import unittest
from pathlib import Path
from unittest import mock

from Tools import voice_word_check as check


def write_fake_whisper(model_dir, revision=check.WHISPER_REVISION):
    """A Whisper folder that passes require_model: every needed file, and the download's revision record."""
    model_dir.mkdir(parents=True, exist_ok=True)
    for name in check.WHISPER_FILES:
        (model_dir / name).write_bytes(b"x")
    metadata = model_dir / check.DOWNLOAD_METADATA
    metadata.mkdir(parents=True, exist_ok=True)
    (metadata / "model.safetensors.metadata").write_text(f"{revision}\nhash\n0\n", encoding="utf-8")


class WordsTests(unittest.TestCase):
    def test_numbers_match_their_spoken_words(self):
        self.assertEqual(check.words("sixty-five"), check.words("65"))
        self.assertEqual(check.words("1,250 coins"), ["one", "thousand", "two", "hundred", "fifty", "coins"])
        self.assertEqual(check.words("100%"), ["one", "hundred", "percent"])

    def test_common_number_currency_and_abbreviation_spellings_match(self):
        spelling_pairs = [
            ("1st", "first"),
            ("2.5", "two point five"),
            ("1000", "one thousand"),
            ("1999", "nineteen ninety-nine"),
            ("2025", "twenty twenty-five"),
            ("2001", "twenty oh one"),
            ("2001", "two thousand one"),
            ("$1", "one dollar"),
            ("$5", "five dollars"),
            ("OK", "okay"),
        ]
        for written, spoken in spelling_pairs:
            with self.subTest(written=written, spoken=spoken):
                self.assertEqual(check.words(written), check.words(spoken))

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


NO_DIFFERENCES = {"missing": [], "extra": [], "swapped": []}
TWENTY = " ".join(LETTERS)

# Made-up lines with the lengths and differences of the first audition's five clips that had 1-2 word differences.
THIRTEEN = "The old gate opened slowly when the farmer pulled the rusty iron latch"
TWENTY_THREE = "Along the stone wall the frost left micro-fissures that crept outward for seventy paces before the thaw came and filled every crack"
TWENTY_EIGHT = "The market opened early that morning and every stall owner hoped the weather would hold long enough for the whole village to call it quite a fair, then."


class WordDifferencesTests(unittest.TestCase):
    def test_the_made_up_lines_have_the_audition_lengths(self):
        self.assertEqual([len(check.words(line)) for line in (THIRTEEN, TWENTY_THREE, TWENTY_EIGHT)], [13, 23, 28])

    def test_an_exact_match_has_no_differences(self):
        self.assertEqual(check.word_differences(TWENTY, TWENTY), NO_DIFFERENCES)

    def test_spelling_differences_are_not_differences(self):
        self.assertEqual(check.word_differences("It's sixty-five, you are sure?", "it is 65 you're sure"), NO_DIFFERENCES)

    def test_a_skipped_word_is_missing(self):
        heard = TWENTY.replace(" j ", " ")
        self.assertEqual(check.word_differences(TWENTY, heard), {"missing": ["j"], "extra": [], "swapped": []})

    def test_an_invented_word_is_extra(self):
        heard = TWENTY.replace(" j ", " j zz ")
        self.assertEqual(check.word_differences(TWENTY, heard), {"missing": [], "extra": ["zz"], "swapped": []})

    def test_a_wrong_word_is_a_swap_of_script_word_and_heard_word(self):
        heard = TWENTY.replace(" j ", " zz ")
        self.assertEqual(check.word_differences(TWENTY, heard), {"missing": [], "extra": [], "swapped": [["j", "zz"]]})

    def test_one_word_changing_form_in_a_long_line_is_found(self):
        self.assertEqual(check.word_differences(THIRTEEN, THIRTEEN.replace("opened", "open")), {"missing": [], "extra": [], "swapped": [["opened", "open"]]})

    def test_a_word_spelled_as_one_or_two_is_not_a_difference(self):
        self.assertEqual(check.word_differences("Not any one of them", "not anyone of them"), NO_DIFFERENCES)
        heard = TWENTY_THREE.replace("micro-fissures", "microfissures").replace("seventy", "70")
        self.assertEqual(check.word_differences(TWENTY_THREE, heard), NO_DIFFERENCES)

    def test_a_join_does_not_hide_other_differences_beside_it(self):
        heard = "not anyone of zz them"
        self.assertEqual(check.word_differences("Not any one of them", heard), {"missing": [], "extra": ["zz"], "swapped": []})

    def test_a_homophone_is_a_swap_however_the_punctuation_falls(self):
        for tail in ("quite a fare then.", "quite a fare, then?", "quite a fare, then."):
            heard = TWENTY_EIGHT.replace("quite a fair, then.", tail)
            self.assertEqual(check.word_differences(TWENTY_EIGHT, heard), {"missing": [], "extra": [], "swapped": [["fair", "fare"]]}, tail)
        heard = TWENTY_EIGHT.replace("morning and", "morning, and").replace("fair, then.", "fare, then.")
        self.assertEqual(check.word_differences(TWENTY_EIGHT, heard)["swapped"], [["fair", "fare"]])

    def test_a_short_line_differing_only_by_a_join_is_ok(self):
        self.assertEqual(check.word_differences("Any one there?", "Anyone there?"), NO_DIFFERENCES)
        self.assertEqual(check.word_error_rate("Any one there?", "Anyone there?"), 0.0)

    def test_a_garbled_long_take_is_checked_quickly(self):
        script = " ".join(f"alpha{'x' * (index % 5)}" for index in range(120))
        heard = " ".join(f"omega{'y' * (index % 7)}" for index in range(120))
        started = time.perf_counter()
        result = check.word_differences(script, heard)
        self.assertLess(time.perf_counter() - started, 1.0)
        self.assertEqual(len(result["swapped"]), 120)

    def test_a_missing_word_and_a_swap_are_listed_together(self):
        self.assertEqual(check.word_differences("a b c d e", "a x c e"), {"missing": ["d"], "extra": [], "swapped": [["b", "x"]]})

    def test_silence_misses_every_word(self):
        self.assertEqual(check.word_differences("hello there", ""), {"missing": ["hello", "there"], "extra": [], "swapped": []})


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

    def test_a_half_downloaded_or_unpinned_whisper_is_refused(self):
        write_fake_whisper(self.model_dir)
        (self.model_dir / "tokenizer.json").write_bytes(b"")
        with self.assertRaisesRegex(check.InputError, "missing or has empty tokenizer.json"):
            check.require_model(self.model_dir)
        write_fake_whisper(self.model_dir, revision="0" * 40)
        with self.assertRaisesRegex(check.InputError, "not the pinned"):
            check.require_model(self.model_dir)
        write_fake_whisper(self.model_dir)
        check.require_model(self.model_dir)

    def test_incomplete_report_is_rejected_before_loading_the_model(self):
        report = {"complete": False, "clips": [{"file": "clip.wav", "text": "Morning."}]}
        path = self.out_dir / "report.json"
        path.write_text(json.dumps(report), encoding="utf-8")
        (self.out_dir / "clip.wav").write_bytes(b"")
        write_fake_whisper(self.model_dir)
        argv = ["voice_word_check.py", "--out", str(self.out_dir), "--model", str(self.model_dir)]

        with mock.patch.object(check, "load_recognizer") as load, mock.patch.object(check, "transcribe", return_value="Morning."):
            with mock.patch("sys.stderr") as stderr, mock.patch("sys.stdout"), mock.patch("sys.argv", argv):
                self.assertEqual(check.main(), check.EXIT_BAD_INPUT)
        load.assert_not_called()
        self.assertIn("incomplete", "".join(call.args[0] for call in stderr.write.call_args_list))
        self.assertEqual(json.loads(path.read_text(encoding="utf-8")), report)
        self.assertFalse((self.out_dir / "words.md").exists())

    def run_check(self, clips):
        """Checks clips (file -> (script, heard)) with the model faked; returns the flagged list, the report and its clips by file."""
        self.write_report([{"file": name, "text": script} for name, (script, _) in clips.items()])
        write_fake_whisper(self.model_dir)
        heard = {name: said for name, (_, said) in clips.items()}
        with mock.patch.object(check, "load_recognizer"), mock.patch.object(check, "transcribe", side_effect=lambda _, path: heard[path.name]), mock.patch("sys.stdout"):
            flagged = check.check_folder(self.out_dir, self.model_dir)
        report = json.loads((self.out_dir / "report.json").read_text(encoding="utf-8"))
        return flagged, report, {clip["file"]: clip for clip in report["clips"]}

    def run_main(self, script, heard):
        self.write_report([{"file": "clip.wav", "text": script}])
        write_fake_whisper(self.model_dir)
        argv = ["voice_word_check.py", "--out", str(self.out_dir), "--model", str(self.model_dir)]
        with mock.patch.object(check, "load_recognizer"), mock.patch.object(check, "transcribe", return_value=heard), mock.patch("sys.stdout"), mock.patch("sys.argv", argv):
            return check.main()

    def test_an_exact_match_is_ok_and_not_flagged(self):
        flagged, report, clips = self.run_check({"exact.wav": (TWENTY, TWENTY)})
        self.assertEqual(flagged, [])
        self.assertEqual(clips["exact.wav"]["verdict"], "ok")
        self.assertEqual(clips["exact.wav"]["differences"], NO_DIFFERENCES)
        self.assertEqual(report["word_check"]["flagged"], [])
        self.assertEqual(report["word_check"]["broken"], [])

    def test_one_skipped_word_in_a_long_line_is_flagged_to_listen(self):
        flagged, report, clips = self.run_check({"skip.wav": (TWENTY, TWENTY.replace(" j ", " "))})
        self.assertEqual(flagged, ["skip.wav"])
        self.assertEqual(clips["skip.wav"]["verdict"], "listen")
        self.assertEqual(clips["skip.wav"]["differences"]["missing"], ["j"])
        self.assertEqual(clips["skip.wav"]["wer"], 0.05)
        self.assertEqual(report["word_check"]["flagged"], ["skip.wav"])
        self.assertEqual(report["word_check"]["broken"], [])

    def test_one_invented_word_in_a_long_line_is_flagged_to_listen(self):
        flagged, _, clips = self.run_check({"extra.wav": (TWENTY, TWENTY.replace(" j ", " j zz "))})
        self.assertEqual(flagged, ["extra.wav"])
        self.assertEqual(clips["extra.wav"]["verdict"], "listen")
        self.assertEqual(clips["extra.wav"]["differences"]["extra"], ["zz"])

    def test_the_first_audition_clips_are_sorted_into_ok_and_listen(self):
        fare = TWENTY_EIGHT.replace("fair", "fare")
        flagged, _, clips = self.run_check(
            {
                "opened.wav": (THIRTEEN, THIRTEEN.replace("opened", "open")),
                "joined.wav": (TWENTY_THREE, TWENTY_THREE.replace("micro-fissures", "microfissures").replace("seventy", "70")),
                "fare_1.wav": (TWENTY_EIGHT, fare),
                "fare_2.wav": (TWENTY_EIGHT, fare.replace("fare, then.", "fare, then?")),
                "fare_3.wav": (TWENTY_EIGHT, fare.replace("morning and", "morning, and")),
            }
        )
        self.assertEqual(flagged, ["opened.wav", "fare_1.wav", "fare_2.wav", "fare_3.wav"])
        self.assertEqual(clips["joined.wav"]["verdict"], "ok")
        self.assertEqual(clips["opened.wav"]["differences"]["swapped"], [["opened", "open"]])
        for name in ("fare_1.wav", "fare_2.wav", "fare_3.wav"):
            self.assertEqual(clips[name]["verdict"], "listen", name)
            self.assertEqual(clips[name]["differences"]["swapped"], [["fair", "fare"]], name)

    def test_a_clip_is_broken_only_over_the_threshold_before_rounding(self):
        at_threshold, heard_at = wrong_first(3, 20)
        just_over, heard_over = wrong_first(2, 13)
        flagged, report, clips = self.run_check({"at.wav": (at_threshold, heard_at), "over.wav": (just_over, heard_over)})

        self.assertEqual(flagged, ["at.wav", "over.wav"])
        self.assertEqual(report["word_check"]["flagged"], ["at.wav", "over.wav"])
        self.assertEqual(report["word_check"]["broken"], ["over.wav"])
        self.assertEqual(report["word_check"]["flag_wer_above"], 0.15)
        self.assertEqual(report["word_check"]["model"], "whisper")
        self.assertEqual([(clip["heard"], clip["wer"]) for clip in report["clips"]], [(heard_at, 0.15), (heard_over, 0.15)])
        self.assertEqual(clips["at.wav"]["verdict"], "listen")
        self.assertEqual(clips["over.wav"]["verdict"], "broken")

    def test_words_md_marks_each_verdict_and_names_the_differing_words(self):
        broken_script, broken_heard = wrong_first(5, 20)
        self.run_check({"fine.wav": (TWENTY, TWENTY), "listen.wav": (TWENTY, TWENTY.replace(" j ", " zz ")), "broken.wav": (broken_script, broken_heard)})
        words_md = (self.out_dir / "words.md").read_text(encoding="utf-8")
        sections = {section.split(":", 1)[0]: section for section in words_md.split("## ")[1:]}
        self.assertNotIn("LISTEN", sections["fine.wav"])
        self.assertNotIn("BROKEN", sections["fine.wav"])
        self.assertIn("LISTEN", sections["listen.wav"])
        self.assertNotIn("BROKEN", sections["listen.wav"])
        self.assertIn("zz", sections["listen.wav"])
        self.assertIn("PROBABLY BROKEN", sections["broken.wav"])

    def test_a_clip_to_listen_to_makes_the_tool_exit_with_one(self):
        self.assertEqual(self.run_main(TWENTY, TWENTY.replace(" j ", " ")), check.EXIT_FLAGGED)

    def test_a_join_only_difference_is_ok_with_a_zero_rate_and_exits_with_zero(self):
        flagged, _, clips = self.run_check({"short.wav": ("Any one there?", "Anyone there?")})
        self.assertEqual(flagged, [])
        self.assertEqual(clips["short.wav"]["verdict"], "ok")
        self.assertEqual(clips["short.wav"]["wer"], 0.0)
        self.assertEqual(self.run_main("Any one there?", "Anyone there?"), check.EXIT_PASSED)

    def test_a_fully_garbled_long_take_is_broken_quickly(self):
        script = " ".join(f"alpha{'x' * (index % 5)}" for index in range(150))
        heard = " ".join(f"omega{'y' * (index % 7)}" for index in range(150))
        started = time.perf_counter()
        flagged, report, clips = self.run_check({"garbled.wav": (script, heard)})
        self.assertLess(time.perf_counter() - started, 1.0)
        self.assertEqual(clips["garbled.wav"]["verdict"], "broken")
        self.assertEqual(report["word_check"]["broken"], ["garbled.wav"])

    def test_a_clean_folder_exits_with_zero(self):
        self.assertEqual(self.run_main(TWENTY, TWENTY), check.EXIT_PASSED)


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
