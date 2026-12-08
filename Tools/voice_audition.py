# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Voice audition with Qwen3-TTS, a text-to-speech model that runs on this PC's graphics card: makes a
voice for each character from a written description, reads that character's lines with it, and checks
every clip's words with Whisper (voice_word_check.py). The clips are for listening and choosing voices,
not game audio: an AI voice in the game needs @DunderGG's yes and its licensing records first
(Docs/Systems/14-Audio.md).

Two passes. The design pass (the VoiceDesign model) makes a reference clip per character from the
character's description, then each line from the description plus a delivery hint. The clone pass (the
Base model) reads each line again using the character's saved reference clip or a locked profile
selected with --profiles. A seed per clip makes a rerun repeat it.

The cast sheet is a JSON file of characters, each with an id, a seed, a description, a reference line
and the lines to read (format in Tools/README.md). It quotes the game's dialogue, which is a spoiler, so
it lives under the ignored Saved/ folder, not in the repository. The sheet, the models and any reference
clips are all checked before a model loads.

Run it from the project folder with the voice tools' Python (setup in Tools/README.md):
    C:\\Tools\\qwen3-tts\\.venv\\Scripts\\python.exe Tools/voice_audition.py
    ... --voices <file>     the cast sheet (default Saved/VoiceAudition/voices.json)
    ... --out <folder>      where the clips, report.json and report.md go (default Saved/VoiceAudition/out)
    ... --only Grower       only these characters (ids from the cast sheet)
    ... --profiles <folder>  clone from a locked profile for each selected character
    ... --skip-design       only clone, from --profiles or the reference clips in --out
    ... --skip-clone        only the design pass
    ... --no-word-check     skip the Whisper check

Exit codes: 0 no clip was flagged (or the word check was skipped), 1 a clip was flagged (any word differs; listen to it in
words.md), 2 the cast sheet, a model, a profile or a reference clip is missing or malformed, 3 the run itself failed
(the error is printed above).
"""

import argparse
import gc
import hashlib
import os
import re
import sys
import time
from io import BytesIO
from pathlib import Path

import voice_profile
import voice_word_check
from voice_word_check import EXIT_FLAGGED, EXIT_PASSED, InputError

# NumPy, soundfile, PyTorch and qwen-tts are imported in the functions that use them, after the inputs
# are checked: a run with the wrong Python then fails with exit 3, and the checks run with any Python.
os.environ.setdefault("HF_HUB_OFFLINE", "1")

DEFAULT_VOICES = voice_word_check.PROJECT / "Saved" / "VoiceAudition" / "voices.json"
HUB = voice_profile.HUB
DESIGN_MODEL = voice_profile.DESIGN_MODEL
BASE_MODEL = voice_profile.BASE_MODEL

CODEC_HZ = voice_profile.CODEC_HZ
SILENCE_DBFS = voice_profile.SILENCE_DBFS
FRAME_SECONDS = voice_profile.FRAME_SECONDS
CLONE_SEED_OFFSET = 100
HIT_CAP_FRACTION = voice_profile.HIT_CAP_FRACTION
FILE_NAME_PART = re.compile(r"[A-Za-z0-9_-]+")
LINE_TEXT_FIELDS = ["hint", "text", "source"]


def snapshot(model):
    """The pinned revision's folder in the Hugging Face cache under VESTIGE_VOICE_MODELS."""
    return voice_profile.snapshot(model, HUB)


def missing_text(entry, fields):
    return [field for field in fields if not isinstance(entry.get(field), str) or not entry[field].strip()]


def line_problems(label, number, line):
    if not isinstance(line, dict):
        return [f"{label} line {number} isn't an object"]
    problems = [f"{label} line {number} needs a {field}" for field in missing_text(line, LINE_TEXT_FIELDS)]
    if not FILE_NAME_PART.fullmatch(str(line.get("mood", ""))):
        problems.append(f"{label} line {number} needs a mood of letters, digits, _ or -")
    return problems


def character_problems(number, character):
    if not isinstance(character, dict):
        return [f"character {number} isn't an object"]
    voice = character.get("id")
    label = voice if isinstance(voice, str) else f"character {number}"
    problems = [f"{label} needs a description"] if missing_text(character, ["description"]) else []
    if not isinstance(voice, str) or not FILE_NAME_PART.fullmatch(voice):
        problems.append(f"{label} needs an id of letters, digits, _ or -")
    if not isinstance(character.get("seed"), int) or isinstance(character.get("seed"), bool):
        problems.append(f"{label} needs a whole-number seed")
    reference = character.get("reference")
    if not isinstance(reference, dict) or missing_text(reference, ["text", "source"]):
        problems.append(f"{label} needs a reference with a text and a source")
    lines = character.get("lines")
    if not isinstance(lines, list):
        return problems + [f"{label} needs a list of lines"]
    for line_number, line in enumerate(lines, start=1):
        problems += line_problems(label, line_number, line)
    return problems


def read_cast_sheet(path, only):
    """Reads and checks the cast sheet; returns it and the characters to audition. Raises InputError."""
    sheet = voice_word_check.read_json(path, "cast sheet")
    if not isinstance(sheet, dict) or not isinstance(sheet.get("characters"), list) or not sheet["characters"]:
        raise InputError(f"{path} needs a list of characters")
    problems = [f"needs a {field}" for field in missing_text(sheet, ["language"])]
    for number, character in enumerate(sheet["characters"], start=1):
        problems += character_problems(number, character)
    if problems:
        raise InputError(f"{path}: " + "; ".join(problems))
    ids = [character["id"] for character in sheet["characters"]]
    duplicates = sorted({voice for voice in ids if ids.count(voice) > 1})
    if duplicates:
        raise InputError(f"{path} has more than one character with the id {', '.join(duplicates)}")
    filename_ids = {}
    for voice in ids:
        name = str(voice)
        previous = filename_ids.setdefault(name.casefold(), name)
        if previous != name:
            raise InputError(f"{path}: character ids {previous} and {name} differ only by case")
    unknown = sorted(set(only or []) - set(ids))
    if unknown:
        raise InputError(f"--only names characters that aren't in {path}: {', '.join(unknown)}")
    return sheet, [character for character in sheet["characters"] if not only or character["id"] in only]


def reference_path(out_dir, voice):
    return out_dir / f"{voice}_0_reference.wav"


def load_locked_profiles(root, characters):
    """Keep the validated reference bytes for the clone pass, even if a profile is replaced meanwhile."""
    profiles = {}
    for character in characters:
        voice = character["id"]
        folder = root / voice
        try:
            profile = voice_profile.load_profile(folder)
            if profile["id"] != voice:
                raise InputError(f"{folder} holds profile {profile['id']}, but the cast sheet selects {voice}")
            reference = folder / profile["reference"]["file"]
            wav_bytes = reference.read_bytes()
        except OSError as error:
            raise InputError(f"cannot read locked profile at {folder}: {error}") from error
        if hashlib.sha256(wav_bytes).hexdigest() != profile["reference"]["sha256"]:
            raise InputError(f"{reference} changed while validating profile {voice}")
        profiles[voice] = (profile, wav_bytes)
    return profiles


WORD_CHECK_LANGUAGE = "english"


def model_languages(folder):
    """The languages a Qwen3-TTS snapshot accepts, read from its config as the library does. Raises InputError."""
    config = voice_word_check.read_json(folder / "config.json", "model config")
    try:
        ids = config["talker_config"]["codec_language_id"]
    except (KeyError, TypeError) as error:
        raise InputError(f"{folder / 'config.json'} lists no languages") from error
    return {"auto"} | {language.lower() for language in ids if "dialect" not in language}


def check_languages(languages, model_folders, word_check):
    """Refuses a language a selected model can't speak, or one the English-only word check can't hear."""
    for folder in model_folders:
        supported = model_languages(folder)
        unsupported = sorted({language for language in languages if language.lower() not in supported})
        if unsupported:
            raise InputError(f"language {', '.join(unsupported)} isn't one {folder.parent.parent.name} speaks ({', '.join(sorted(supported))})")
    if word_check:
        other = sorted({language for language in languages if language.lower() != WORD_CHECK_LANGUAGE})
        if other:
            raise InputError(f"the word check hears English only, but the language is {', '.join(other)}; use --no-word-check")


def check_inputs(args):
    """Checks inputs before any model loads; returns the sheet, selected cast and their locked profiles."""
    if args.skip_design and args.skip_clone:
        raise InputError("--skip-design with --skip-clone makes nothing")
    if args.profiles is not None and args.skip_clone:
        raise InputError("--profiles requires the clone pass and cannot be used with --skip-clone")
    sheet, characters = read_cast_sheet(args.voices, args.only)
    profiles = load_locked_profiles(args.profiles, characters) if args.profiles is not None else {}
    model_folders = []
    if not args.skip_design:
        model_folders.append(snapshot(DESIGN_MODEL))
    if not args.skip_clone:
        model_folders.append(snapshot(BASE_MODEL))
    languages = {sheet["language"]} | {profile["language"] for profile, _ in profiles.values()}
    check_languages(languages, model_folders, not args.no_word_check)
    if not args.no_word_check:
        voice_word_check.require_model(voice_word_check.WHISPER_DIR)
    if args.skip_design and args.profiles is None:
        missing = [str(reference_path(args.out, character["id"])) for character in characters if not reference_path(args.out, character["id"]).is_file()]
        if missing:
            raise InputError(f"no reference clips {', '.join(missing)}; run the design pass first")
    return sheet, characters, profiles


def max_tokens_for(text):
    return voice_profile.max_tokens_for(text)


def to_dbfs(value):
    import numpy as np

    return round(20.0 * float(np.log10(max(value, 1e-9))), 1)


def measure(wav, sample_rate):
    import numpy as np

    wav = np.asarray(wav, dtype=np.float32).reshape(-1)
    if wav.size == 0:
        return {"seconds": 0.0, "peak_dbfs": None, "rms_dbfs": None, "voiced_fraction": 0.0, "lead_silence_s": None, "tail_silence_s": None}
    frame = max(1, int(FRAME_SECONDS * sample_rate))
    count = wav.size // frame
    frame_rms = np.sqrt(np.mean(wav[: count * frame].reshape(count, frame) ** 2, axis=1))
    voiced = frame_rms > 10 ** (SILENCE_DBFS / 20)
    voiced_frames = np.flatnonzero(voiced)
    return {
        "seconds": round(wav.size / sample_rate, 2),
        "peak_dbfs": to_dbfs(float(np.max(np.abs(wav)))),
        "rms_dbfs": to_dbfs(float(np.sqrt(np.mean(wav ** 2)))),
        "voiced_fraction": round(float(voiced.mean()) if count else 0.0, 2),
        "lead_silence_s": round(voiced_frames[0] * FRAME_SECONDS, 2) if voiced_frames.size else None,
        "tail_silence_s": round((count - 1 - voiced_frames[-1]) * FRAME_SECONDS, 2) if voiced_frames.size else None,
    }


def timed(call, seed, **kwargs):
    import torch

    torch.manual_seed(seed)
    torch.cuda.manual_seed_all(seed)
    torch.cuda.synchronize()
    start = time.perf_counter()
    wavs, sample_rate = call(**kwargs)
    torch.cuda.synchronize()
    return wavs[0], sample_rate, time.perf_counter() - start


def save(path, wav, sample_rate):
    import numpy as np
    import soundfile

    soundfile.write(str(path), np.clip(np.asarray(wav, dtype=np.float32).reshape(-1), -1.0, 1.0), sample_rate, subtype="PCM_16")


def load(model):
    import torch
    from qwen_tts import Qwen3TTSModel

    path = snapshot(model)
    torch.cuda.reset_peak_memory_stats()
    start = time.perf_counter()
    tts = Qwen3TTSModel.from_pretrained(str(path), device_map="cuda:0", dtype=torch.bfloat16, attn_implementation="sdpa")
    return tts, time.perf_counter() - start


def free_gpu_memory():
    """Returns a dropped model's memory to the graphics card; the caller deletes its own references first."""
    import torch

    gc.collect()
    torch.cuda.empty_cache()


def pass_stats(load_s):
    import torch

    return {"load_s": round(load_s, 1), "peak_vram_gb": round(torch.cuda.max_memory_allocated() / 2 ** 30, 2)}


def record(report, clip, path, wav, sample_rate, seconds, cap):
    stats = measure(wav, sample_rate)
    audio_s = stats["seconds"]
    report["clips"].append({
        **clip,
        "file": path.name,
        "sha256": voice_profile.sha256_file(path),
        "generate_s": round(seconds, 2),
        "real_time_factor": round(seconds / audio_s, 2) if audio_s else None,
        "max_new_tokens": cap,
        "hit_cap": audio_s >= HIT_CAP_FRACTION * cap / CODEC_HZ,
        **stats,
    })
    print(f"  {path.name}: {audio_s:.2f} s of audio in {seconds:.2f} s, peak {stats['peak_dbfs']} dBFS", flush=True)


def design_pass(sheet, characters, out_dir, report):
    tts, load_s = load(DESIGN_MODEL)
    for character in characters:
        voice = character["id"]
        print(f"[design] {voice}", flush=True)
        reference = character["reference"]
        cap = max_tokens_for(reference["text"])
        wav, sample_rate, seconds = timed(tts.generate_voice_design, character["seed"], text=reference["text"], instruct=character["description"], language=sheet["language"], max_new_tokens=cap, **voice_profile.DEFAULT_GENERATION)
        path = reference_path(out_dir, voice)
        save(path, wav, sample_rate)
        clip = {"voice": voice, "kind": "reference", "mood": "neutral", "text": reference["text"], "source": reference["source"], "seed": character["seed"]}
        record(report, clip, path, wav, sample_rate, seconds, cap)
        for index, line in enumerate(character["lines"], start=1):
            seed = character["seed"] + index
            cap = max_tokens_for(line["text"])
            instruct = f"{character['description']} Delivery: {line['hint']}"
            wav, sample_rate, seconds = timed(tts.generate_voice_design, seed, text=line["text"], instruct=instruct, language=sheet["language"], max_new_tokens=cap, **voice_profile.DEFAULT_GENERATION)
            path = out_dir / f"{voice}_{index}_{line['mood']}_design.wav"
            save(path, wav, sample_rate)
            clip = {"voice": voice, "kind": "design", "mood": line["mood"], "text": line["text"], "source": line["source"], "seed": seed}
            record(report, clip, path, wav, sample_rate, seconds, cap)
    report["passes"]["design"] = pass_stats(load_s)
    del tts
    free_gpu_memory()


def clone_character(tts, sheet, character, reference, out_dir, report, profile):
    voice = character["id"]
    reference_text = profile["reference"]["text"] if profile is not None else character["reference"]["text"]
    language = profile["language"] if profile is not None else sheet["language"]
    generation = profile["generation"] if profile is not None else voice_profile.DEFAULT_GENERATION
    prompt = tts.create_voice_clone_prompt(ref_audio=reference, ref_text=reference_text, x_vector_only_mode=False)
    for index, line in enumerate(character["lines"], start=1):
        seed = character["seed"] + CLONE_SEED_OFFSET + index
        cap = max_tokens_for(line["text"])
        wav, sample_rate, seconds = timed(tts.generate_voice_clone, seed, text=line["text"], language=language, voice_clone_prompt=prompt, max_new_tokens=cap, **generation)
        path = out_dir / f"{voice}_{index}_{line['mood']}_clone.wav"
        save(path, wav, sample_rate)
        clip = {"voice": voice, "kind": "clone", "mood": line["mood"], "text": line["text"], "source": line["source"], "seed": seed}
        if profile is not None:
            clip.update(profile_version=profile["version"], profile_sha256=profile["reference"]["sha256"])
        record(report, clip, path, wav, sample_rate, seconds, cap)


def clone_pass(sheet, characters, out_dir, report, profiles):
    """Clones from locked profiles when selected, or the audition's saved reference clips."""
    references = load_references(characters, out_dir, profiles)
    tts, load_s = load(BASE_MODEL)
    for character in characters:
        voice = character["id"]
        profile = profiles[voice][0] if profiles else None
        print(f"[clone] {voice}", flush=True)
        clone_character(tts, sheet, character, references[voice], out_dir, report, profile)
    report["passes"]["clone"] = pass_stats(load_s)
    del tts
    free_gpu_memory()


def load_references(characters, out_dir, profiles):
    import soundfile

    references = {}
    for character in characters:
        voice = character["id"]
        if profiles:
            _, wav_bytes = profiles[voice]
            audio = BytesIO(wav_bytes)
        else:
            audio = str(reference_path(out_dir, voice))
        wav, sample_rate = soundfile.read(audio, dtype="float32")
        references[voice] = (wav, sample_rate)
    return references


def write_markdown(report, path):
    passes = ", ".join(f"{name} load {stats['load_s']} s, peak VRAM {stats['peak_vram_gb']} GiB allocated" for name, stats in report["passes"].items())
    flagged = report.get("word_check", {}).get("flagged", [])
    lines = [
        "# Voice audition",
        "",
        "Not game audio. Contains spoilers: keep it out of the devlog.",
        "",
        f"GPU: {report['gpu']}. Passes: {passes}. Word check: " + (f"{len(flagged)} flagged (words.md)." if "word_check" in report else "not run."),
        "",
        "| File | Mood | Audio s | Gen s | RTF | Peak dBFS | Voiced | Hit cap | WER |",
        "|---|---|---|---|---|---|---|---|---|",
    ]
    for clip in report["clips"]:
        wer = "" if "wer" not in clip else f"{clip['wer']}" + (" " + voice_word_check.VERDICT_LABELS[clip["verdict"]] if clip.get("verdict") in voice_word_check.VERDICT_LABELS else "")
        lines.append(f"| {clip['file']} | {clip['mood']} | {clip['seconds']} | {clip['generate_s']} | {clip['real_time_factor']} | {clip['peak_dbfs']} | {clip['voiced_fraction']} | {'YES' if clip['hit_cap'] else ''} | {wer} |")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def audition(args):
    sheet, characters, profiles = check_inputs(args)
    args.out.mkdir(parents=True, exist_ok=True)
    with voice_word_check.lock_reports(args.out):
        return generate_reports(args, sheet, characters, profiles)


def generate_reports(args, sheet, characters, profiles):
    report_path = args.out / "report.json"
    for name in ("report.json", "report.md", "words.md"):
        (args.out / name).unlink(missing_ok=True)

    report = {"complete": False, "passes": {}, "clips": []}
    voice_word_check.write_report(report, report_path)

    import torch

    report.update(gpu=torch.cuda.get_device_name(0), torch=torch.__version__)
    total_start = time.perf_counter()
    if not args.skip_design:
        design_pass(sheet, characters, args.out, report)
        voice_word_check.write_report(report, report_path)
    if not args.skip_clone:
        clone_pass(sheet, characters, args.out, report, profiles)
        voice_word_check.write_report(report, report_path)
    report["total_s"] = round(time.perf_counter() - total_start, 1)
    print(f"Made {len(report['clips'])} clips in {report['total_s']} s in {args.out}", flush=True)
    flagged = []
    if not args.no_word_check:
        flagged = voice_word_check.check_report(report, args.out, voice_word_check.WHISPER_DIR)
        voice_word_check.write_words_markdown(report, args.out / "words.md")
    write_markdown(report, args.out / "report.md")
    report["complete"] = True
    voice_word_check.write_report(report, report_path)
    return EXIT_FLAGGED if flagged else EXIT_PASSED


def main():
    parser = argparse.ArgumentParser(description="Audition character voices with Qwen3-TTS and check their words with Whisper.")
    parser.add_argument("--voices", type=Path, default=DEFAULT_VOICES, help="Cast sheet (JSON)")
    parser.add_argument("--out", type=Path, default=voice_word_check.DEFAULT_OUT, help="Output folder")
    parser.add_argument("--only", nargs="*", help="Character ids to audition (default: all)")
    parser.add_argument("--profiles", type=Path, help="Folder of locked profiles for the selected characters")
    parser.add_argument("--skip-design", action="store_true", help="Only clone, from --profiles or the reference clips in --out")
    parser.add_argument("--skip-clone", action="store_true", help="Only run the design pass")
    parser.add_argument("--no-word-check", action="store_true", help="Skip the Whisper word check")
    args = parser.parse_args()
    return voice_word_check.run(lambda: audition(args), "voice_audition")


if __name__ == "__main__":
    sys.exit(main())
