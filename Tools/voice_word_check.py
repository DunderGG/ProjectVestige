# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Checks generated voice clips against their script. Whisper (a speech recognition model) writes down
what each clip says, and every word that differs from the script is listed: missing, extra or swapped
for another. A clip with any difference is flagged, with the verdict "listen"; one whose word error
rate (the listed substituted, missing and extra words, joined or split ones excluded, divided by the script's word count) is over FLAG_WER
is flagged as "broken". A homophone ("fair", "fare") or a word Whisper misheard is flagged too, so a
flag means "listen to this one", not "this one is wrong". The differences not counted are spelling
ones: case, punctuation, whole numbers, common ordinal and decimal forms, years from 1000 through 2099
in common spoken forms, whole-dollar amounts, "OK"/"okay", contractions and words joined or split
("micro-fissures", "microfissures"). It can't judge acting, accent or the voice itself; only a listener can.

It reads the report.json that voice_audition.py writes next to its clips (voice_audition.py runs this
check itself at the end), adds what was heard, the word error rate, the differences and the verdict to
each clip, and writes words.md beside it. Run it from the project folder with the voice tools' Python (setup in
Tools/README.md):
    C:\\Tools\\qwen3-tts\\.venv\\Scripts\\python.exe Tools/voice_word_check.py
    ... --out <folder>     the clips' folder (default Saved/VoiceAudition/out)
    ... --model <folder>   the Whisper model (default whisper-large-v3-turbo in VESTIGE_VOICE_MODELS,
                           which defaults to C:\\Tools\\qwen3-tts\\models)

The comparison ignores case, accents, punctuation and the spellings speech can't show: whole numbers
in digits or words ("65", "sixty-five"), common ordinal and decimal forms ("1st", "first"; "2.5",
"two point five"), years from 1000 through 2099 in common spoken forms, whole-dollar amounts ("$5",
"five dollars") and "OK"/"okay", plus common contractions ("you're", "you are"). Exit codes: 0 no clip
was flagged, 1 a clip was flagged, 2 the report, a clip or the model is missing or malformed, 3 the
check itself failed (the error is printed above). The text and report functions use the standard
library only, so the tests in Tools/tests run with any Python 3.9 or later.
"""

import argparse
import json
import os
import re
import sys
import traceback
import unicodedata
from contextlib import contextmanager
from pathlib import Path
from tempfile import NamedTemporaryFile

PROJECT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = PROJECT / "Saved" / "VoiceAudition" / "out"
MODELS = Path(os.environ.get("VESTIGE_VOICE_MODELS", r"C:\Tools\qwen3-tts\models"))
WHISPER_DIR = MODELS / "whisper-large-v3-turbo"
WHISPER_REVISION = "41f01f3fe87f28c78e2fbf8b568835947dd65ed9"  # the revision Tools/README.md downloads
WHISPER_FILES = ("model.safetensors", "config.json", "preprocessor_config.json", "tokenizer.json")
DOWNLOAD_METADATA = Path(".cache") / "huggingface" / "download"  # where a local_dir download records each file's revision
WHISPER_SAMPLE_RATE = 16000
FLAG_WER = 0.15  # a word error rate over this means the clip is probably broken
MAX_JOIN_WORDS = 4  # the most words a spelling join ("any one", "micro fissures") spans
VERDICT_OK, VERDICT_LISTEN, VERDICT_BROKEN = "ok", "listen", "broken"
EXIT_PASSED, EXIT_FLAGGED, EXIT_BAD_INPUT, EXIT_ERROR = 0, 1, 2, 3

ONES = [
    "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten",
    "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen",
]
TENS = ["", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"]
SCALES = [(1_000_000_000, "billion"), (1_000_000, "million"), (1000, "thousand"), (100, "hundred")]
ORDINALS = {
    1: "first", 2: "second", 3: "third", 5: "fifth", 8: "eighth", 9: "ninth", 12: "twelfth",
}

# Both texts get the same expansion, so an ambiguous one ("I'd": "I would" or "I had") still matches,
# and so does "its" for "it's", which sound the same and which Whisper mixes up.
CONTRACTIONS = {
    "can't": "can not", "cannot": "can not", "won't": "will not", "shan't": "shall not", "let's": "let us",
    "it's": "it is", "its": "it is", "that's": "that is", "there's": "there is", "here's": "here is", "what's": "what is",
    "where's": "where is", "who's": "who is", "he's": "he is", "she's": "she is",
}
CONTRACTION_SUFFIXES = [("n't", " not"), ("'re", " are"), ("'ve", " have"), ("'ll", " will"), ("'m", " am"), ("'d", " would")]


class InputError(Exception):
    """A missing or malformed input (a report, a clip, a model, a cast sheet): exit code 2."""


def number_words(number):
    """Spells out a whole number the way Whisper's digits are said: 65 is "sixty five"."""
    if number < 20:
        return ONES[number]
    if number < 100:
        tens, ones = divmod(number, 10)
        return TENS[tens] + ("" if ones == 0 else " " + ONES[ones])
    for scale, name in SCALES:
        if number >= scale:
            count, rest = divmod(number, scale)
            return number_words(count) + " " + name + ("" if rest == 0 else " " + number_words(rest))
    raise ValueError(number)


def ordinal_words(number):
    if number in ORDINALS:
        return ORDINALS[number]
    if number < 20:
        return ONES[number] + "th"
    if number < 100:
        tens, ones = divmod(number, 10)
        tens_word = TENS[tens]
        if ones == 0:
            return tens_word[:-1] + "ieth"
        return tens_word + " " + ordinal_words(ones)
    if number % 100 == 0:
        return number_words(number) + "th"
    base = number - number % 100
    return number_words(base) + " " + ordinal_words(number % 100)


def year_words(number):
    if number == 1000:
        return number_words(number)
    if 1000 <= number <= 1999:
        century, year = divmod(number, 100)
        if year == 0:
            return number_words(century) + " hundred"
        if year < 10:
            return number_words(century) + " oh " + number_words(year)
        return number_words(century) + " " + number_words(year)
    if 2000 <= number <= 2009:
        year = number % 100
        return "two thousand" + ("" if year == 0 else " " + number_words(year))
    if 2010 <= number <= 2099:
        return "twenty " + number_words(number % 100)
    return number_words(number)


def dollar_words(match):
    amount = int(match.group(1).replace(",", ""))
    currency = "dollar" if amount == 1 else "dollars"
    return number_words(amount) + " " + currency


def expand_contraction(token):
    token = token.strip("'")
    if token in CONTRACTIONS:
        return CONTRACTIONS[token]
    for suffix, replacement in CONTRACTION_SUFFIXES:
        if token.endswith(suffix) and len(token) > len(suffix):
            return token[: -len(suffix)] + replacement
    return token


def words(text):
    """The words a listener hears in a line: lower case, no accents or punctuation, numbers and contractions spelled out."""
    text = "".join(char for char in unicodedata.normalize("NFKD", text) if not unicodedata.combining(char))
    text = text.lower().replace("\u2019", "'").replace("\u2018", "'").replace("%", " percent ")
    text = re.sub(r"\$([\d,]+)(?![\d.])", dollar_words, text)
    text = re.sub(r"[\u2013\u2014/-]", " ", text)
    text = re.sub(r"\btwenty oh (one|two|three|four|five|six|seven|eight|nine)\b", r"two thousand \1", text)
    text = re.sub(r"\b(\d+)(st|nd|rd|th)\b", lambda match: ordinal_words(int(match.group(1))), text)
    text = re.sub(r"\b(\d+)\.(\d+)\b", lambda match: number_words(int(match.group(1))) + " point " + " ".join(number_words(int(digit)) for digit in match.group(2)), text)
    text = re.sub(r"\b(1\d{3}|20\d{2})\b", lambda match: year_words(int(match.group(1))), text)
    text = re.sub(r"\d+(?:,\d{3})*", lambda match: " " + number_words(int(match.group().replace(",", ""))) + " ", text)
    tokens = re.sub(r"[^a-z' ]+", " ", text).split()
    tokens = ["okay" if token == "ok" else token for token in tokens]
    return " ".join(expand_contraction(token) for token in tokens).replace("'", "").split()


def edit_distance_table(expected, actual):
    """The word-level edit distance table: table[row][column] is the distance between the first row
    script words and the first column heard words."""
    table = [list(range(len(actual) + 1))]
    for row, expected_word in enumerate(expected, start=1):
        current = [row] + [0] * len(actual)
        for column, actual_word in enumerate(actual, start=1):
            substitution = table[-1][column - 1] + (expected_word != actual_word)
            current[column] = min(table[-1][column] + 1, current[column - 1] + 1, substitution)
        table.append(current)
    return table


def word_error_rate(script, heard):
    """The differences word_differences lists (missing, extra and swapped words, joined or split words
    excluded) over the script's word count."""
    return error_rate_of(word_differences(script, heard), script)


def error_rate_of(differences, script):
    return sum(len(found) for found in differences.values()) / max(len(words(script)), 1)


def align(expected, actual):
    """Aligns two word lists with the edit distance's cheapest path. Returns (op, script word, heard
    word) in order, where op is "match", "swap" (a wrong word), "miss" (a script word not heard) or
    "extra" (a heard word not in the script)."""
    table = edit_distance_table(expected, actual)
    row, column = len(expected), len(actual)
    steps = []
    while row > 0 or column > 0:
        if row > 0 and column > 0 and table[row][column] == table[row - 1][column - 1] + (expected[row - 1] != actual[column - 1]):
            op = "match" if expected[row - 1] == actual[column - 1] else "swap"
            steps.append((op, expected[row - 1], actual[column - 1]))
            row, column = row - 1, column - 1
        elif row > 0 and table[row][column] == table[row - 1][column] + 1:
            steps.append(("miss", expected[row - 1], None))
            row -= 1
        else:
            steps.append(("extra", None, actual[column - 1]))
            column -= 1
    steps.reverse()
    return steps


def find_joined_words(expected, actual):
    """Finds a script window and a heard window that read the same with the spaces removed, at least
    one of them more than one word ("any one" and "anyone"). Returns (script start, script end, heard
    start, heard end) or None. A join spans at most MAX_JOIN_WORDS words, so this stays fast on a
    long garbled span."""
    heard_windows = {}
    for heard_start in range(len(actual)):
        for heard_end in range(heard_start + 1, min(heard_start + MAX_JOIN_WORDS, len(actual)) + 1):
            heard_windows.setdefault("".join(actual[heard_start:heard_end]), (heard_start, heard_end))
    for start in range(len(expected)):
        for end in range(start + 1, min(start + MAX_JOIN_WORDS, len(expected)) + 1):
            window = heard_windows.get("".join(expected[start:end]))
            if window and (end - start > 1 or window[1] - window[0] > 1):
                return start, end, window[0], window[1]
    return None


def remove_joined_words(expected, actual):
    """Removes runs of words that read the same with the spaces taken out ("any one" and "anyone"),
    which are spelling, not a different word. Returns the two lists without them."""
    expected, actual = list(expected), list(actual)
    found = find_joined_words(expected, actual)
    while found:
        start, end, heard_start, heard_end = found
        del expected[start:end]
        del actual[heard_start:heard_end]
        found = find_joined_words(expected, actual)
    return expected, actual


def word_differences(script, heard):
    """Every word that differs between the script and what was heard, after the normalization of
    words(): {"missing": script words not heard, "extra": heard words not in the script, "swapped":
    [script word, heard word] pairs}. A run of differing words that only differs in where the spaces
    are ("micro-fissures" heard as "microfissures") isn't a difference."""
    differences = {"missing": [], "extra": [], "swapped": []}
    span = []
    for step in align(words(script), words(heard)) + [("match", None, None)]:
        if step[0] != "match":
            span.append(step)
            continue
        expected = [word for _, word, _ in span if word is not None]
        actual = [word for _, _, word in span if word is not None]
        span = []
        if not expected and not actual:
            continue
        expected, actual = remove_joined_words(expected, actual)
        for op, expected_word, actual_word in align(expected, actual):
            if op == "miss":
                differences["missing"].append(expected_word)
            elif op == "extra":
                differences["extra"].append(actual_word)
            elif op == "swap":
                differences["swapped"].append([expected_word, actual_word])
    return differences


def has_differences(differences):
    return any(differences.values())


def verdict_for(error_rate, differences):
    """"broken" over FLAG_WER, "listen" for any other difference, otherwise "ok"."""
    if error_rate > FLAG_WER:
        return VERDICT_BROKEN
    return VERDICT_LISTEN if has_differences(differences) else VERDICT_OK


def load_recognizer(model_dir):
    os.environ["HF_HUB_OFFLINE"] = "1"
    import torch
    from transformers import pipeline

    return pipeline(
        "automatic-speech-recognition",
        model=str(model_dir),
        dtype=torch.float16,
        device="cuda:0",
    )


def transcribe(recognizer, wav_path):
    import librosa
    import soundfile

    audio, sample_rate = soundfile.read(str(wav_path), dtype="float32")
    if audio.ndim > 1:
        audio = audio.mean(axis=1)
    if sample_rate != WHISPER_SAMPLE_RATE:
        audio = librosa.resample(audio, orig_sr=sample_rate, target_sr=WHISPER_SAMPLE_RATE)
    options = {"language": "english", "task": "transcribe"}
    # Whisper hears 30 s at a time; a longer clip is decoded window by window, which needs timestamps.
    result = recognizer({"raw": audio, "sampling_rate": WHISPER_SAMPLE_RATE}, return_timestamps=True, generate_kwargs=options)
    return result["text"].strip()


VERDICT_LABELS = {VERDICT_LISTEN: "LISTEN", VERDICT_BROKEN: "PROBABLY BROKEN"}


def write_words_markdown(report, path):
    check = report["word_check"]
    lines = [
        "# Word check",
        "",
        "Contains spoilers: keep it out of the devlog.",
        "",
        f"Whisper model `{check['model']}`. A clip is flagged for LISTEN when any word differs from the script (a homophone or a misheard word too), and as PROBABLY BROKEN when its word error rate is over {check['flag_wer_above']}.",
        f"Flagged {len(check['flagged'])} of {len(report['clips'])}, {len(check['broken'])} of them probably broken.",
        "",
    ]
    for clip in report["clips"]:
        marker = f" **{VERDICT_LABELS[clip['verdict']]}**" if clip["verdict"] in VERDICT_LABELS else ""
        lines += [f"## {clip['file']}: WER {clip['wer']}{marker}", "", f"- Script: {clip['text']}", f"- Heard: {clip['heard']}"]
        differences = clip["differences"]
        if differences["missing"]:
            lines.append(f"- Missing: {', '.join(differences['missing'])}")
        if differences["extra"]:
            lines.append(f"- Extra: {', '.join(differences['extra'])}")
        if differences["swapped"]:
            lines.append(f"- Swapped: {', '.join(f'{expected} -> {actual}' for expected, actual in differences['swapped'])}")
        lines.append("")
    path.write_text("\n".join(lines), encoding="utf-8")
    print(f"Word check: flagged {len(check['flagged'])} of {len(report['clips'])} ({len(check['broken'])} probably broken); details in {path}", flush=True)


def read_json(path, what):
    """Reads a JSON file, raising InputError when it is missing or isn't JSON."""
    if not path.is_file():
        raise InputError(f"no {what} at {path}")
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise InputError(f"{path} isn't valid JSON: {error}") from error


def read_report(out_dir):
    """Reads a completed report, raising InputError if any listed clip is missing."""
    report_path = out_dir / "report.json"
    report = read_completed_report(report_path)
    clips = report.get("clips") if isinstance(report, dict) else None
    if not isinstance(clips, list) or not all(isinstance(clip, dict) and isinstance(clip.get("file"), str) and isinstance(clip.get("text"), str) for clip in clips):
        raise InputError(f"{report_path} needs a list of clips, each with a file and a text")
    missing = [clip["file"] for clip in clips if not (out_dir / clip["file"]).is_file()]
    if missing:
        raise InputError(f"clips listed in {report_path} are missing: {', '.join(missing)}")
    return report


def read_completed_report(path):
    """Refuses audition checkpoints. Older reports and other voice tools may omit complete."""
    report = read_json(path, "report")
    if isinstance(report, dict) and report.get("complete", True) is not True:
        raise InputError(f"incomplete audition report at {path}; rerun the audition")
    return report


def write_report(report, path):
    """Replaces a JSON report only after its new contents have been written."""
    stream = NamedTemporaryFile(mode="w", encoding="utf-8", dir=path.parent, delete=False)
    pending = Path(stream.name)
    try:
        with stream:
            json.dump(report, stream, indent=2, ensure_ascii=False)
        pending.replace(path)
    finally:
        pending.unlink(missing_ok=True)


@contextmanager
def lock_reports(out_dir):
    """Serializes an audition and standalone word checks targeting the same folder."""
    # Keep the file in place so every process locks the same file. Closing it also releases
    # the lock when the process exits unexpectedly.
    with (out_dir / ".report.lock").open("a+b") as lock:
        try:
            if os.name == "nt":
                import msvcrt

                lock.seek(0)
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl

                fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise InputError(f"reports in {out_dir} are already in use or could not be locked: {error}") from error
        yield


def require_files(folder, names, what):
    """Raises InputError naming each file that is missing or empty, so a half-finished download fails before loading."""
    bad = [name for name in names if not (folder / name).is_file() or (folder / name).stat().st_size == 0]
    if bad:
        raise InputError(f"{what} in {folder} is missing or has empty {', '.join(bad)}; Tools/README.md says how to download it")


def downloaded_revision(model_dir, name):
    """The revision a Hugging Face local_dir download recorded for a file, or None."""
    try:
        return (model_dir / DOWNLOAD_METADATA / f"{name}.metadata").read_text(encoding="utf-8").splitlines()[0].strip()
    except (OSError, IndexError):
        return None


def require_model(model_dir):
    if not (model_dir / "model.safetensors").exists():
        raise InputError(f"no Whisper model in {model_dir}; Tools/README.md says how to download it")
    require_files(model_dir, WHISPER_FILES, "the Whisper model")
    revision = downloaded_revision(model_dir, "model.safetensors")
    if revision != WHISPER_REVISION:
        raise InputError(f"the Whisper model in {model_dir} is revision {revision or 'unknown'}, not the pinned {WHISPER_REVISION}; Tools/README.md says how to download it")


def check_folder(out_dir, model_dir=WHISPER_DIR):
    """Checks a completed report, saves the results and returns the flagged file names."""
    if not out_dir.is_dir():
        raise InputError(f"no report at {out_dir / 'report.json'}")
    with lock_reports(out_dir):
        report = read_report(out_dir)
        flagged = check_report(report, out_dir, model_dir)
        write_report(report, out_dir / "report.json")
        write_words_markdown(report, out_dir / "words.md")
        return flagged


def check_report(report, out_dir, model_dir):
    """Transcribes the listed clips and adds word-check results to the in-memory report."""
    require_model(model_dir)

    recognizer = load_recognizer(model_dir)
    flagged, broken = [], []
    for clip in report["clips"]:
        clip["heard"] = transcribe(recognizer, out_dir / clip["file"])
        clip["differences"] = word_differences(clip["text"], clip["heard"])
        error_rate = error_rate_of(clip["differences"], clip["text"])
        clip["wer"] = round(error_rate, 2)
        clip["verdict"] = verdict_for(error_rate, clip["differences"])
        if clip["verdict"] != VERDICT_OK:
            flagged.append(clip["file"])
        if clip["verdict"] == VERDICT_BROKEN:
            broken.append(clip["file"])
        marker = f"  {VERDICT_LABELS[clip['verdict']]}" if clip["verdict"] in VERDICT_LABELS else ""
        print(f"{clip['file']}: WER {clip['wer']}{marker}", flush=True)

    # flag_wer_above is the "probably broken" threshold; any difference at all makes a clip flagged.
    report["word_check"] = {"model": model_dir.name, "flag_wer_above": FLAG_WER, "flagged": flagged, "broken": broken}
    return flagged


def run(work, tool_name):
    """Runs a voice tool and returns its exit code: work's own, 2 for an InputError, 3 for any other failure."""
    try:
        return work()
    except InputError as error:
        print(f"{tool_name}: {error}", file=sys.stderr)
        return EXIT_BAD_INPUT
    except Exception:
        traceback.print_exc()
        return EXIT_ERROR


def main():
    parser = argparse.ArgumentParser(description="Check generated voice clips against their script with Whisper.")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT, help="Folder with the clips and report.json")
    parser.add_argument("--model", type=Path, default=WHISPER_DIR, help="Whisper model folder")
    args = parser.parse_args()
    return run(lambda: EXIT_FLAGGED if check_folder(args.out, args.model) else EXIT_PASSED, "voice_word_check")


if __name__ == "__main__":
    sys.exit(main())
