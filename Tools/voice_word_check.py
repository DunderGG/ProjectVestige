# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Checks generated voice clips against their script. Whisper (a speech recognition model) writes down
what each clip says, and a clip is flagged when its word error rate, the substituted, missing and
extra words divided by the script's word count, is over FLAG_WER. It catches a skipped, repeated or
invented word and a garbled take. It can't judge acting, accent or the voice itself; only a listener
can.

It reads the report.json that voice_audition.py writes next to its clips (voice_audition.py runs this
check itself at the end), adds what was heard and the word error rate to each clip, and writes
words.md beside it. Run it from the project folder with the voice tools' Python (setup in
Tools/README.md):
    C:\\Tools\\qwen3-tts\\.venv\\Scripts\\python.exe Tools/voice_word_check.py
    ... --out <folder>     the clips' folder (default Saved/VoiceAudition/out)
    ... --model <folder>   the Whisper model (default whisper-large-v3-turbo in VESTIGE_VOICE_MODELS,
                           which defaults to C:\\Tools\\qwen3-tts\\models)

The comparison ignores case, accents, punctuation and the spellings speech can't show: numbers in
digits or words ("65", "sixty-five") and common contractions ("you're", "you are"). Exit codes: 0 no
clip was flagged, 1 a clip was flagged, 2 the report, a clip or the model is missing or malformed,
3 the check itself failed (the error is printed above). The text and report functions use the
standard library only, so the tests in Tools/tests run with any Python 3.9 or later.
"""

import argparse
import json
import os
import re
import sys
import traceback
import unicodedata
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = PROJECT / "Saved" / "VoiceAudition" / "out"
MODELS = Path(os.environ.get("VESTIGE_VOICE_MODELS", r"C:\Tools\qwen3-tts\models"))
WHISPER_DIR = MODELS / "whisper-large-v3-turbo"
WHISPER_SAMPLE_RATE = 16000
FLAG_WER = 0.15
EXIT_PASSED, EXIT_FLAGGED, EXIT_BAD_INPUT, EXIT_ERROR = 0, 1, 2, 3

ONES = [
    "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten",
    "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen",
]
TENS = ["", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"]
SCALES = [(1_000_000_000, "billion"), (1_000_000, "million"), (1000, "thousand"), (100, "hundred")]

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
    text = re.sub(r"[\u2013\u2014/-]", " ", text)
    text = re.sub(r"\d+(?:,\d{3})*", lambda match: " " + number_words(int(match.group().replace(",", ""))) + " ", text)
    tokens = re.sub(r"[^a-z' ]+", " ", text).split()
    return " ".join(expand_contraction(token) for token in tokens).replace("'", "").split()


def word_error_rate(script, heard):
    """Word-level edit distance between the script and what was heard, over the script's word count."""
    expected, actual = words(script), words(heard)
    previous = list(range(len(actual) + 1))
    for row, expected_word in enumerate(expected, start=1):
        current = [row] + [0] * len(actual)
        for column, actual_word in enumerate(actual, start=1):
            substitution = previous[column - 1] + (expected_word != actual_word)
            current[column] = min(previous[column] + 1, current[column - 1] + 1, substitution)
        previous = current
    return previous[-1] / max(len(expected), 1)


def load_recognizer(model_dir):
    os.environ.setdefault("HF_HUB_OFFLINE", "1")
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


def write_words_markdown(report, path):
    check = report["word_check"]
    lines = [
        "# Word check",
        "",
        "Contains spoilers: keep it out of the devlog.",
        "",
        f"Whisper model `{check['model']}`; a clip is flagged when its word error rate is over {check['flag_wer_above']}.",
        f"Flagged {len(check['flagged'])} of {len(report['clips'])}.",
        "",
    ]
    for clip in report["clips"]:
        marker = " **FLAGGED**" if clip["file"] in check["flagged"] else ""
        lines += [f"## {clip['file']}: WER {clip['wer']}{marker}", "", f"- Script: {clip['text']}", f"- Heard: {clip['heard']}", ""]
    path.write_text("\n".join(lines), encoding="utf-8")


def read_json(path, what):
    """Reads a JSON file, raising InputError when it is missing or isn't JSON."""
    if not path.is_file():
        raise InputError(f"no {what} at {path}")
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise InputError(f"{path} isn't valid JSON: {error}") from error


def read_report(out_dir):
    """Reads out_dir's report.json, raising InputError unless it lists clips that all exist."""
    report_path = out_dir / "report.json"
    report = read_json(report_path, "report")
    clips = report.get("clips") if isinstance(report, dict) else None
    if not isinstance(clips, list) or not all(isinstance(clip, dict) and isinstance(clip.get("file"), str) and isinstance(clip.get("text"), str) for clip in clips):
        raise InputError(f"{report_path} needs a list of clips, each with a file and a text")
    missing = [clip["file"] for clip in clips if not (out_dir / clip["file"]).is_file()]
    if missing:
        raise InputError(f"clips listed in {report_path} are missing: {', '.join(missing)}")
    return report


def require_model(model_dir):
    if not (model_dir / "model.safetensors").is_file():
        raise InputError(f"no Whisper model in {model_dir}; Tools/README.md says how to download it")


def check_folder(out_dir, model_dir=WHISPER_DIR):
    """Transcribes every clip in out_dir's report.json, records the results there and in words.md, and
    returns the flagged clips' file names. Raises InputError, before loading the model, when the report,
    a clip or the model is missing or malformed."""
    report = read_report(out_dir)
    require_model(model_dir)

    recognizer = load_recognizer(model_dir)
    flagged = []
    for clip in report["clips"]:
        clip["heard"] = transcribe(recognizer, out_dir / clip["file"])
        error_rate = word_error_rate(clip["text"], clip["heard"])
        clip["wer"] = round(error_rate, 2)
        if error_rate > FLAG_WER:
            flagged.append(clip["file"])
        marker = "  FLAGGED" if clip["file"] in flagged else ""
        print(f"{clip['file']}: WER {clip['wer']}{marker}", flush=True)

    report["word_check"] = {"model": model_dir.name, "flag_wer_above": FLAG_WER, "flagged": flagged}
    (out_dir / "report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    write_words_markdown(report, out_dir / "words.md")
    print(f"Word check: flagged {len(flagged)} of {len(report['clips'])}; details in {out_dir / 'words.md'}", flush=True)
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
