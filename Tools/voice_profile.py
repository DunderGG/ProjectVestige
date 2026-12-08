# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Locked voice profiles for Qwen3-TTS: one approved reference clip per character, with the settings every
line of that character is cloned with, so the voice stays the same from line to line (Docs/VoiceActing.md,
section 17). This module holds the profile format and its checks, the effect, the similarity rule and the
cloning step both tools use; Tools/voice_lines.py reads a line sheet through a profile.

A profile is a folder <profiles>/<Id>/ with profile.json (the voice), reference.wav (the dry designed clip
the voice is cloned from; never edited) and check.json (the similarity check calibrated at lock, derived
data). The default <profiles> folder is Art/Audio/Voices (--profiles points elsewhere).

Run it from the project folder with the voice tools' Python (setup in Tools/README.md):
    ... Tools/voice_profile.py verify [--profiles <folder>]
        every profile: its fields, the reference's SHA-256 and format, and whether its check is usable (no model)
    ... Tools/voice_profile.py lock --id Hob --clip <wav> --report <report.json> --cast-sheet <voices.json>
            --calibration-lines <json> [--impostors <report.json> ...] [--effect <json>] [--new-version]
        locks a designed clip from an audition as the character's reference, clones the calibration lines
        from it and calibrates the similarity check against the other voices in the --impostors reports
    ... Tools/voice_profile.py lock --id Hob --recalibrate --impostors <report.json> ...
        recalibrates the check of the locked profile without changing the voice (the version stays)

Exit codes: 0 done, 1 a calibration clip's words differ from its script (listen to it), 2 an input is
missing or malformed, 3 the run itself failed (the error is printed above).
"""

import argparse
import copy
import datetime
import hashlib
import json
import re
import shutil
import sys
import wave
from pathlib import Path

import voice_word_check
from voice_word_check import EXIT_BAD_INPUT, EXIT_FLAGGED, EXIT_PASSED, VERDICT_LISTEN, VERDICT_OK, InputError

PROJECT = voice_word_check.PROJECT
DEFAULT_PROFILES = PROJECT / "Art" / "Audio" / "Voices"
DEFAULT_LINES_OUT = PROJECT / "Saved" / "VoiceLines"
HUB = voice_word_check.MODELS / "hub"
DESIGN_MODEL = ("Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign", "5ecdb67327fd37bb2e042aab12ff7391903235d3")
BASE_MODEL = ("Qwen/Qwen3-TTS-12Hz-1.7B-Base", "fd4b254389122332181a7c3db7f27e918eec64e3")

PROFILE_SCHEMA = 1
CHECK_SCHEMA = 1
CHECK_RULE = "relative-v1"
ENCODER_ID = "base-speaker-encoder-float32"
SEED_SCHEME = "sha256-line-v1"
DTYPE = "bfloat16"
REFERENCE_RATE = 24000
REFERENCE_SECONDS = (3.0, 15.0)
LFS_POINTER_START = b"version https://git-lfs"
STATUSES = ("provisional", "approved")
MIN_CALIBRATION_LINES = 4
MARGIN = 0.004
MIN_CHECK_SECONDS = 2.0
EMBEDDING_DECIMALS = 6
LABEL_LENGTH = 12

CODEC_HZ = 12.5
CAP_CHARACTERS_PER_SECOND = 8
CAP_EXTRA_SECONDS = 6
HIT_CAP_FRACTION = 0.95
SILENCE_DBFS = -40.0
FRAME_SECONDS = 0.02

ID_PATTERN = re.compile(r"[A-Za-z0-9_-]+")
LINE_ID_PATTERN = re.compile(r"[A-Za-z0-9]+(\.[A-Za-z0-9]+)+")

# The model's own defaults (its generation_config.json at the pinned revision), written into every profile so
# that nothing is left to the model's files or to the library's fallbacks.
DEFAULT_GENERATION = {
    "do_sample": True,
    "temperature": 0.9,
    "top_k": 50,
    "top_p": 1.0,
    "repetition_penalty": 1.05,
    "subtalker_dosample": True,
    "subtalker_temperature": 0.9,
    "subtalker_top_k": 50,
    "subtalker_top_p": 1.0,
}

# The robot-v1 chain's fixed mixing constants. Changing one is a new effect id (robot-v2), never an edit.
ROBOT_COMB_SHARE = 0.55
ROBOT_RING_SHARE = 0.45
ROBOT_BAND_SHARE = 0.6
VOICEBOX_ORDER = 4  # robot-v2's voicebox band-pass order; its comb path's band reaches this much higher
VOICEBOX_COMB_BAND_EXTRA_HZ = 400.0
DEFAULT_EFFECT = {
    "id": "robot-v1",
    "version": 1,
    "params": {
        "strength": 0.55,
        "ring_hz": 55.0,
        "comb_delay_ms": 4.5,
        "comb_taps": 3,
        "comb_gain": 0.55,
        "band_low_hz": 250.0,
        "band_high_hz": 5500.0,
        "filter_order": 4,
        "target_rms_dbfs": -20.0,
        "peak_dbfs": -1.0,
    },
}
# Each effect id's parameters: name -> (whole number?, lowest, highest); None is no limit on that side.
EFFECT_PARAMS = {
    "robot-v2": {
        "robot_strength": (False, 0.0, 1.0),
        "ring_hz": (False, 0.0, None),
        "comb_delay_ms": (False, 0.0, None),
        "comb_taps": (True, 0, 8),
        "comb_gain": (False, 0.0, 1.0),
        "band_low_hz": (False, 0.0, None),
        "band_high_hz": (False, 0.0, None),
        "filter_order": (True, 1, 8),
        "low_copy_semitones": (False, -24.0, 0.0),
        "up_copy_semitones": (False, 0.0, 2.0),
        "dry_gain": (False, 0.0, 1.0),
        "low_copy_gain": (False, 0.0, 1.0),
        "up_copy_gain": (False, 0.0, 1.0),
        "double_low_hz": (False, 0.0, None),
        "double_high_hz": (False, 0.0, None),
        "double_filter_order": (True, 1, 8),
        "double_comb_ms": (False, 0.0, None),
        "double_comb_feedback": (False, 0.0, 0.95),
        "double_comb_mix": (False, 0.0, 1.0),
        "voicebox_low_hz": (False, 0.0, None),
        "voicebox_high_hz": (False, 0.0, None),
        "voicebox_drive": (False, 0.1, 10.0),
        "voicebox_comb_ms": (False, 0.0, None),
        "voicebox_comb_feedback": (False, 0.0, 0.95),
        "voicebox_comb_mix": (False, 0.0, 1.0),
        "target_rms_dbfs": (False, -60.0, 0.0),
        "peak_dbfs": (False, -60.0, 0.0),
    },
    "robot-v1": {
        "strength": (False, 0.0, 1.0),
        "ring_hz": (False, 0.0, None),
        "comb_delay_ms": (False, 0.0, None),
        "comb_taps": (True, 0, 8),
        "comb_gain": (False, 0.0, 1.0),
        "band_low_hz": (False, 0.0, None),
        "band_high_hz": (False, 0.0, None),
        "filter_order": (True, 1, 8),
        "target_rms_dbfs": (False, -60.0, 0.0),
        "peak_dbfs": (False, -60.0, 0.0),
    }
}

# Profile fields: the exact key set of every level.
PROFILE_KEYS = {"schema", "id", "version", "status", "language", "reference", "model", "generation", "seed_scheme", "effect", "calibration_lines", "provenance"}
REFERENCE_KEYS = {"file", "sha256", "text", "source"}
MODEL_KEYS = {"repo", "revision", "dtype"}
EFFECT_KEYS = {"id", "version", "params"}
PROVENANCE_KEYS = {"made_with", "instruct", "seed", "record", "made", "locked", "approved_by"}
MADE_WITH_KEYS = {"repo", "revision"}
CHECK_KEYS = {"schema", "rule", "encoder", "base_revision", "profile_version", "enabled", "threshold", "own_d_min", "own_d_max", "impostor_d_max", "margin", "min_seconds", "reasons", "anchors"}


# --- Small helpers -------------------------------------------------------------------------------------


QWEN_FILES = ("config.json", "model.safetensors", "speech_tokenizer/config.json", "speech_tokenizer/model.safetensors")


def snapshot(model, hub=None):
    """The pinned revision's folder in the Hugging Face cache under VESTIGE_VOICE_MODELS."""
    repo, revision = model
    path = (hub or HUB) / ("models--" + repo.replace("/", "--")) / "snapshots" / revision
    if not path.is_dir():
        raise InputError(f"no {repo} revision {revision} in {hub or HUB}; Tools/README.md says how to download it")
    voice_word_check.require_files(path, QWEN_FILES, f"{repo} revision {revision}")
    return path


def max_tokens_for(text):
    """A generous length cap (about 8 characters a second plus 6 s) that still stops a runaway clip."""
    return int(CODEC_HZ * (len(text) / CAP_CHARACTERS_PER_SECOND + CAP_EXTRA_SECONDS))


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def label_of(sha256):
    """A short label for a clip: its hash, never a name or a text."""
    return sha256[:LABEL_LENGTH]


def is_number(value):
    return isinstance(value, (int, float)) and not isinstance(value, bool)


def is_whole(value):
    return isinstance(value, int) and not isinstance(value, bool)


def is_text(value):
    return isinstance(value, str) and bool(value.strip())


def key_problems(value, keys, where):
    """Reports a value that isn't an object or whose key set isn't exactly keys."""
    if not isinstance(value, dict):
        return [f"{where} isn't an object"]
    problems = [f"{where} needs {key}" for key in sorted(keys - value.keys())]
    return problems + [f"{where} has an unknown key {key}" for key in sorted(value.keys() - keys)]


def seed_for(profile_id, line_id, take):
    """The line's seed, from its identity (not its position in a sheet): a retake bumps take."""
    digest = hashlib.sha256(f"{profile_id}/{line_id}/{take}".encode("utf-8")).hexdigest()
    return int(digest[:8], 16) & 0x7FFFFFFF


def clip_files(line_id, effect):
    """The processed clip's file name and the dry one's (the same file when the profile has no effect)."""
    stem = "S_Voice_" + line_id.replace(".", "_")
    return (f"{stem}.wav", f"{stem}_dry.wav") if effect else (f"{stem}.wav", f"{stem}.wav")


# --- Profile fields ------------------------------------------------------------------------------------


def generation_problems(generation):
    problems = key_problems(generation, set(DEFAULT_GENERATION), "generation")
    if problems:
        return problems
    for key, default in DEFAULT_GENERATION.items():
        value = generation[key]
        if isinstance(default, bool):
            if not isinstance(value, bool):
                problems.append(f"generation.{key} must be true or false")
        elif key.endswith("top_k"):
            if not is_whole(value) or value < 1:
                problems.append(f"generation.{key} must be a whole number of at least 1")
        elif not is_number(value):
            problems.append(f"generation.{key} must be a number")
        elif key.endswith("temperature") and value <= 0:
            problems.append(f"generation.{key} must be over 0")
        elif key.endswith("top_p") and not 0 < value <= 1:
            problems.append(f"generation.{key} must be over 0 and at most 1")
        elif key == "repetition_penalty" and value < 1:
            problems.append("generation.repetition_penalty must be at least 1")
    return problems


def effect_problems(effect, rate=REFERENCE_RATE):
    """Problems of an effect object (None, no effect, is valid): the id, version and exact parameters with ranges."""
    if effect is None:
        return []
    problems = key_problems(effect, EFFECT_KEYS, "effect")
    if problems:
        return problems
    if not isinstance(effect["id"], str) or effect["id"] not in EFFECT_PARAMS:
        return [f"effect.id {effect['id']!r} isn't an effect this code knows ({', '.join(EFFECT_PARAMS)})"]
    if not is_whole(effect["version"]) or effect["version"] < 1:
        problems.append("effect.version must be a whole number of at least 1")
    spec = EFFECT_PARAMS[effect["id"]]
    params = effect["params"]
    problems += key_problems(params, set(spec), "effect.params")
    if problems:
        return problems
    for name, (whole, low, high) in spec.items():
        value = params[name]
        if not (is_whole(value) if whole else is_number(value)):
            problems.append(f"effect.params.{name} must be a {'whole number' if whole else 'number'}")
        elif (low is not None and value < low) or (high is not None and value > high):
            problems.append(f"effect.params.{name} is out of range ({low} to {high})")
        elif low == 0.0 and name.endswith(("_hz", "_ms")) and value <= 0:
            problems.append(f"effect.params.{name} must be over 0")
    for low in (name for name in spec if name.endswith("low_hz")):
        high = low.replace("low", "high")
        if not problems and not params[low] < params[high] < rate / 2 - VOICEBOX_COMB_BAND_EXTRA_HZ:
            problems.append(f"effect.params needs {low} < {high} < {rate / 2 - VOICEBOX_COMB_BAND_EXTRA_HZ:g} (below half the sample rate)")
    return problems


def reference_problems(reference):
    problems = key_problems(reference, REFERENCE_KEYS, "reference")
    if problems:
        return problems
    for key in ("file", "text", "source"):
        if not is_text(reference[key]):
            problems.append(f"reference.{key} must be text")
    if not isinstance(reference["sha256"], str) or not re.fullmatch(r"[0-9a-f]{64}", reference["sha256"]):
        problems.append("reference.sha256 must be 64 lowercase hex digits")
    if is_text(reference["file"]) and Path(reference["file"]).name != reference["file"]:
        problems.append("reference.file must be a file name beside profile.json")
    return problems


def provenance_problems(provenance, status):
    problems = key_problems(provenance, PROVENANCE_KEYS, "provenance")
    if problems:
        return problems
    problems += key_problems(provenance["made_with"], MADE_WITH_KEYS, "provenance.made_with")
    if not problems and tuple(provenance["made_with"][key] for key in ("repo", "revision")) != DESIGN_MODEL:
        problems.append("provenance.made_with must be the VoiceDesign model: a reference is designed from a description, never a recording")
    if not is_text(provenance["instruct"]):
        problems.append("provenance.instruct must be the text the reference was designed from")
    if not is_whole(provenance["seed"]):
        problems.append("provenance.seed must be a whole number")
    for key in ("record", "made", "locked"):
        if not is_text(provenance[key]):
            problems.append(f"provenance.{key} must be text")
    approved_by = provenance["approved_by"]
    if approved_by is not None and not is_text(approved_by):
        problems.append("provenance.approved_by must be a name or null")
    if status == "approved" and not is_text(approved_by):
        problems.append("an approved profile needs provenance.approved_by")
    return problems


def profile_problems(profile):
    """Every problem of a profile's fields (not of its files); an empty list means the profile is well formed."""
    problems = key_problems(profile, PROFILE_KEYS, "profile")
    if problems:
        return problems
    if profile["schema"] != PROFILE_SCHEMA:
        return [f"profile.schema must be {PROFILE_SCHEMA}"]
    if not isinstance(profile["id"], str) or not ID_PATTERN.fullmatch(profile["id"]):
        problems.append("profile.id must be letters, digits, _ or -")
    if not is_whole(profile["version"]) or profile["version"] < 1:
        problems.append("profile.version must be a whole number of at least 1")
    if profile["status"] not in STATUSES:
        problems.append(f"profile.status must be one of {', '.join(STATUSES)}")
    if not is_text(profile["language"]):
        problems.append("profile.language must be text")
    if profile["seed_scheme"] != SEED_SCHEME:
        problems.append(f"profile.seed_scheme must be {SEED_SCHEME}")
    lines = profile["calibration_lines"]
    if not isinstance(lines, list) or len(lines) < MIN_CALIBRATION_LINES or not all(is_text(line) for line in lines):
        problems.append(f"profile.calibration_lines must be a list of at least {MIN_CALIBRATION_LINES} texts")
    problems += reference_problems(profile["reference"])
    problems += key_problems(profile["model"], MODEL_KEYS, "model")
    if isinstance(profile["model"], dict) and set(profile["model"]) == MODEL_KEYS:
        if (profile["model"]["repo"], profile["model"]["revision"]) != BASE_MODEL or profile["model"]["dtype"] != DTYPE:
            problems.append(f"model must be {BASE_MODEL[0]} at {BASE_MODEL[1]} in {DTYPE}")
    problems += generation_problems(profile["generation"])
    problems += effect_problems(profile["effect"])
    problems += provenance_problems(profile["provenance"], profile["status"])
    return problems


def wav_problems(path):
    """Problems with a reference WAV: a Git LFS pointer, an unreadable file, or not mono 24 kHz of 3 to 15 s."""
    with open(path, "rb") as stream:
        if stream.read(len(LFS_POINTER_START)) == LFS_POINTER_START:
            return [f"{path} is a Git LFS pointer, not the audio; run `git lfs pull`"]
    try:
        with wave.open(str(path), "rb") as clip:
            channels, rate, seconds = clip.getnchannels(), clip.getframerate(), clip.getnframes() / clip.getframerate()
    except (wave.Error, EOFError) as error:
        return [f"{path} isn't a 16-bit WAV file: {error}"]
    problems = []
    if channels != 1:
        problems.append(f"{path} must be mono, not {channels} channels")
    if rate != REFERENCE_RATE:
        problems.append(f"{path} must be {REFERENCE_RATE} Hz, not {rate}")
    if not REFERENCE_SECONDS[0] <= seconds <= REFERENCE_SECONDS[1]:
        problems.append(f"{path} must be {REFERENCE_SECONDS[0]:g} to {REFERENCE_SECONDS[1]:g} s long, not {seconds:.1f}")
    return problems


def load_profile(folder):
    """Reads and checks <folder>/profile.json and its reference.wav (hash included); returns the profile.
    Raises InputError naming every problem."""
    profile = voice_word_check.read_json(folder / "profile.json", "profile")
    problems = profile_problems(profile)
    if problems:
        raise InputError(f"{folder / 'profile.json'}: " + "; ".join(problems))
    if folder.name.lower() != profile["id"].lower():
        raise InputError(f"{folder} holds the profile {profile['id']}; the folder must be named after the id")
    reference = folder / profile["reference"]["file"]
    if not reference.is_file():
        raise InputError(f"no reference clip at {reference}")
    wav_problem = wav_problems(reference)
    if wav_problem:
        raise InputError("; ".join(wav_problem))
    actual = sha256_file(reference)
    if actual != profile["reference"]["sha256"]:
        raise InputError(f"{reference} has SHA-256 {actual}, but the profile {profile['id']} records {profile['reference']['sha256']}: the reference was changed; a changed reference is a new voice version")
    return profile


def find_profiles(root):
    """The profile folders under root (those with a profile.json), sorted; ids must differ ignoring case."""
    folders = sorted(path.parent for path in root.glob("*/profile.json")) if root.is_dir() else []
    names = [folder.name.lower() for folder in folders]
    duplicates = sorted({name for name in names if names.count(name) > 1})
    if duplicates:
        raise InputError(f"{root} has profiles whose ids differ only in case: {', '.join(duplicates)}")
    return folders


# --- The effect ----------------------------------------------------------------------------------------


def robot_v1(samples, rate, params):
    """Ring modulation, a short comb and a band-pass mixed by strength, then the output level."""
    import numpy as np
    from scipy.signal import butter, sosfilt

    wav = np.asarray(samples, dtype=np.float64)
    strength = params["strength"]
    mix = wav
    if strength > 0 and wav.size:
        ring = wav * np.sin(2 * np.pi * params["ring_hz"] * np.arange(wav.size) / rate)
        delay = max(1, int(params["comb_delay_ms"] / 1000 * rate))
        comb = wav.copy()
        for tap in range(1, params["comb_taps"] + 1):
            if tap * delay < wav.size:
                comb[tap * delay:] += params["comb_gain"] ** tap * wav[: -tap * delay]
        comb /= np.max(np.abs(comb)) + 1e-9
        band = butter(params["filter_order"], [params["band_low_hz"], params["band_high_hz"]], btype="band", fs=rate, output="sos")
        mix = (1 - strength) * wav + strength * (ROBOT_COMB_SHARE * comb + ROBOT_RING_SHARE * ring)
        mix = (1 - ROBOT_BAND_SHARE * strength) * mix + ROBOT_BAND_SHARE * strength * sosfilt(band, mix)
    return mix


def robot_v2(samples, rate, params):
    """robot-v1's ring, comb and band at robot_strength, then a synth double (copies an octave down and
    slightly up, band-passed, with a short feedback comb) and a voicebox (band-pass, tanh saturation, a
    faint metal resonance). The input is peak-normalised first, as the chain was tuned on."""
    import librosa
    import numpy as np
    from scipy.signal import butter, lfilter, sosfilt

    def band(signal, low, high, order):
        return sosfilt(butter(order, [low, high], btype="band", fs=rate, output="sos"), signal)

    def feedback_comb(signal, milliseconds, feedback):
        delay = max(1, int(rate * milliseconds / 1000))
        denominator = np.zeros(delay + 1)
        denominator[0], denominator[delay] = 1.0, -feedback
        return lfilter([1.0], denominator, signal)

    wav = np.asarray(samples, dtype=np.float64)
    wav = wav / (np.max(np.abs(wav)) + 1e-9) if wav.size else wav
    robot = robot_v1(wav, rate, {**params, "strength": params["robot_strength"]})
    if not robot.size:
        return robot
    shifted = robot.astype(np.float32)
    low = librosa.effects.pitch_shift(shifted, sr=rate, n_steps=params["low_copy_semitones"])
    up = librosa.effects.pitch_shift(shifted, sr=rate, n_steps=params["up_copy_semitones"])
    double = params["dry_gain"] * robot + params["low_copy_gain"] * low + params["up_copy_gain"] * up
    double = band(double, params["double_low_hz"], params["double_high_hz"], params["double_filter_order"])
    mix = params["double_comb_mix"]
    double = (1 - mix) * double + mix * feedback_comb(double, params["double_comb_ms"], params["double_comb_feedback"])
    low_hz, high_hz = params["voicebox_low_hz"], params["voicebox_high_hz"]
    box = band(double, low_hz, high_hz, VOICEBOX_ORDER)
    drive = params["voicebox_drive"]
    box = np.tanh(drive * box / (np.max(np.abs(box)) + 1e-9)) / np.tanh(drive)
    mix = params["voicebox_comb_mix"]
    metal = band(feedback_comb(box, params["voicebox_comb_ms"], params["voicebox_comb_feedback"]), low_hz, high_hz + VOICEBOX_COMB_BAND_EXTRA_HZ, VOICEBOX_ORDER)
    return (1 - mix) * box + mix * metal


# Each effect id's chain: (samples, rate, params) -> samples before the level step. A new chain is one
# function here, one entry in EFFECT_PARAMS and one in this table, and a new id in the profile.
EFFECT_CHAINS = {"robot-v1": robot_v1, "robot-v2": robot_v2}


def apply_effect(samples, rate, effect):
    """The profile's effect on dry samples, then the level: scaled to target_rms_dbfs, then down so the peak
    is at most peak_dbfs (never clipped). No randomness. effect None returns the samples unchanged."""
    import numpy as np

    if effect is None:
        return samples
    problems = effect_problems(effect, rate)
    if problems:
        raise InputError("; ".join(problems))
    params = effect["params"]
    mix = EFFECT_CHAINS[effect["id"]](samples, rate, params)
    if not mix.size:
        return mix.astype(np.float32)
    rms = float(np.sqrt(np.mean(mix ** 2)))
    if rms > 0:
        mix = mix * (10 ** (params["target_rms_dbfs"] / 20) / rms)
    peak = float(np.max(np.abs(mix)))
    ceiling = 10 ** (params["peak_dbfs"] / 20)
    if peak > ceiling:
        mix = mix * (ceiling / peak)
    return mix.astype(np.float32)


# --- Similarity ----------------------------------------------------------------------------------------


def cosine(first, second):
    dot = sum(a * b for a, b in zip(first, second))
    return dot / ((sum(a * a for a in first) * sum(b * b for b in second)) ** 0.5 or 1.0)


def relative_score(embedding, reference, anchors):
    """How much closer a dry clip is to the reference than to the nearest anchor: d = s_own - s_anchor.
    anchors is a list of (label, embedding); returns None without any."""
    if not anchors:
        return None
    s_own = cosine(embedding, reference)
    s_anchor, label = max((cosine(embedding, vector), label) for label, vector in anchors)
    return {"s_own": s_own, "s_anchor": s_anchor, "anchor": label, "d": s_own - s_anchor}


def voiced_seconds(wav, rate):
    """Seconds of 20 ms frames above the silence level (-40 dBFS RMS)."""
    import numpy as np

    wav = np.asarray(wav, dtype=np.float32).reshape(-1)
    frame = max(1, int(FRAME_SECONDS * rate))
    count = wav.size // frame
    if not count:
        return 0.0
    frame_rms = np.sqrt(np.mean(wav[: count * frame].reshape(count, frame) ** 2, axis=1))
    return float(np.count_nonzero(frame_rms > 10 ** (SILENCE_DBFS / 20)) * FRAME_SECONDS)


def similarity_verdict(d, voiced, check):
    """ok when the check is usable, d reaches the threshold and the clip has enough voiced audio; otherwise listen.
    Advisory: every line is heard either way."""
    if check is None or not check["enabled"] or d is None:
        return VERDICT_LISTEN
    return VERDICT_OK if d >= check["threshold"] and voiced >= check["min_seconds"] else VERDICT_LISTEN


def calibrate(own_ds, impostor_ds):
    """The relative rule: threshold = lowest own d - MARGIN. Enabled when every calibration clone is clearly
    closer to its own reference than to any anchor (own_d_min >= MARGIN) and no other voice's clone would
    pass as this one (impostor_d_max < threshold). Returns the numbers and the conditions that failed.
    impostor_ds may be empty (nothing to validate against)."""
    own_min = min(own_ds)
    threshold = own_min - MARGIN
    impostor_max = max(impostor_ds) if impostor_ds else None
    failed = []
    if own_min < MARGIN:
        failed.append("own_d_min_below_margin")
    if impostor_max is not None and impostor_max >= threshold:
        failed.append("impostor_reaches_threshold")
    return {
        "enabled": not failed,
        "threshold": threshold,
        "own_d_min": own_min,
        "own_d_max": max(own_ds),
        "impostor_d_max": impostor_max,
        "failed": failed,
    }


def check_problems(check):
    problems = key_problems(check, CHECK_KEYS, "check")
    if problems:
        return problems
    if check["schema"] != CHECK_SCHEMA or check["rule"] != CHECK_RULE:
        problems.append(f"check must be schema {CHECK_SCHEMA}, rule {CHECK_RULE}")
    if not isinstance(check["enabled"], bool):
        problems.append("check.enabled must be true or false")
    if not isinstance(check["anchors"], list) or not all(isinstance(a, dict) and set(a) == {"label", "embedding"} for a in check["anchors"]):
        problems.append("check.anchors must be a list of {label, embedding}")
    return problems


def load_check(folder, profile):
    """Reads <folder>/check.json; returns (check or None, a note). None, with the reason, when the file is
    missing, malformed or calibrated for another voice version, encoder or Base revision: the check is then off."""
    path = folder / "check.json"
    if not path.is_file():
        return None, f"no check.json for {profile['id']}: every verdict is listen (calibrate with voice_profile.py lock --recalibrate)"
    try:
        check = json.loads(path.read_text(encoding="utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        return None, f"{path} isn't valid JSON ({error}): every verdict is listen"
    problems = check_problems(check)
    if problems:
        return None, f"{path}: {'; '.join(problems)}: every verdict is listen"
    if check["profile_version"] != profile["version"] or check["encoder"] != ENCODER_ID or check["base_revision"] != BASE_MODEL[1]:
        return None, f"{path} was calibrated for another voice version, encoder or Base revision: every verdict is listen (recalibrate)"
    if not check["enabled"]:
        return check, f"the similarity check is off for {profile['id']} (calibration found it can't tell this voice apart); every verdict is listen"
    return check, "similarity check on"


# --- Locking: the inputs -------------------------------------------------------------------------------


def find_design_entry(report, clip):
    """The audition report's entry for a VoiceDesign clip (kind reference or design) with the clip's file
    name and, when the entry has one, its SHA-256. Raises InputError when there is none: a reference must be
    a designed clip an audition recorded, never a recording."""
    clips = report.get("clips") if isinstance(report, dict) else None
    if not isinstance(clips, list):
        raise InputError("the report has no list of clips")
    entries = [c for c in clips if isinstance(c, dict) and c.get("file") == clip.name and c.get("kind") in ("reference", "design")]
    if not entries:
        raise InputError(f"{clip.name} isn't a VoiceDesign clip (kind reference or design) in the audition report; a voice's reference must be a designed clip")
    entry = entries[0]
    if "sha256" in entry and entry["sha256"] != sha256_file(clip):
        raise InputError(f"{clip} doesn't match the SHA-256 the report records for {clip.name}: it isn't the clip the audition made")
    for field in ("voice", "text", "source"):
        if not is_text(entry.get(field)):
            raise InputError(f"the report's entry for {clip.name} has no {field}")
    if not is_whole(entry.get("seed")):
        raise InputError(f"the report's entry for {clip.name} has no seed")
    return entry


def rebuild_instruct(entry, cast_sheet):
    """The text the clip was designed from, as the audition built it: the character's description, plus
    ' Delivery: <hint>' for a design clip (the sheet line whose text matches the entry's)."""
    characters = cast_sheet.get("characters") if isinstance(cast_sheet, dict) else None
    matches = [c for c in characters or [] if isinstance(c, dict) and c.get("id") == entry["voice"]]
    if not matches or not is_text(matches[0].get("description")):
        raise InputError(f"the cast sheet has no description for the character {entry['voice']}")
    character = matches[0]
    if entry["kind"] == "reference":
        return character["description"]
    hints = [line.get("hint") for line in character.get("lines", []) if isinstance(line, dict) and line.get("text") == entry["text"] and is_text(line.get("hint"))]
    if not hints:
        raise InputError(f"the cast sheet has no line with the text of {entry['voice']}'s clip, so its delivery hint is unknown")
    return f"{character['description']} Delivery: {hints[0]}"


def line_id_of(source):
    """The line id at the end of a report's source ('<file>, Hob.Greet.Morning.1'), else the whole source."""
    last = source.rsplit(",", 1)[-1].strip()
    return last if LINE_ID_PATTERN.fullmatch(last) else source


def read_calibration_lines(path):
    lines = voice_word_check.read_json(path, "calibration lines")
    if not isinstance(lines, list) or len(lines) < MIN_CALIBRATION_LINES or not all(is_text(line) for line in lines):
        raise InputError(f"{path} must be a list of at least {MIN_CALIBRATION_LINES} texts")
    return lines


def read_effect(path):
    """The effect object in a JSON file, or None when the file holds null (a voice kept dry)."""
    effect = voice_word_check.read_json(path, "effect")
    problems = effect_problems(effect)
    if problems:
        raise InputError(f"{path}: " + "; ".join(problems))
    return effect


def read_impostor_report(report_path, target_id):
    """The anchors (other voices' reference clips) and validation clips (their clones) of an audition report,
    as dicts {voice, path}. The target's own clips are neither. Raises InputError for a clone whose
    character has no reference in the reports given (without it its d means nothing)."""
    report = voice_word_check.read_completed_report(report_path)
    clips = report.get("clips") if isinstance(report, dict) else None
    if not isinstance(clips, list):
        raise InputError(f"{report_path} has no list of clips")
    anchors, validation = [], []
    for clip in clips:
        if not isinstance(clip, dict) or clip.get("voice") == target_id or clip.get("kind") not in ("reference", "clone"):
            continue
        path = report_path.parent / str(clip.get("file"))
        if not path.is_file():
            raise InputError(f"{report_path} lists {clip.get('file')}, which isn't beside it")
        (anchors if clip["kind"] == "reference" else validation).append({"voice": clip.get("voice"), "path": path})
    return anchors, validation


def impostor_inputs(report_paths, target_id):
    """Combines the --impostors reports; refuses a clone whose character has no reference among them."""
    anchors, validation = [], []
    for report_path in report_paths:
        found = read_impostor_report(report_path, target_id)
        anchors += found[0]
        validation += found[1]
    known = {anchor["voice"] for anchor in anchors}
    missing = sorted({clip["voice"] for clip in validation} - known)
    if missing:
        raise InputError(f"--impostors has clones of {', '.join(map(str, missing))} but no reference clip of them; add the report that holds it")
    return anchors, validation


def other_profile_references(root, own_id):
    """(label, reference path) of every other profile under root that loads; a broken one is skipped."""
    found = []
    for folder in find_profiles(root):
        if folder.name.lower() == own_id.lower():
            continue
        try:
            profile = load_profile(folder)
        except InputError as error:
            print(f"  skipped profile {folder.name} as an anchor: {error}", file=sys.stderr)
            continue
        found.append((label_of(profile["reference"]["sha256"]), folder / profile["reference"]["file"]))
    return found


# --- Audio and model steps (these import numpy, soundfile, torch and qwen_tts) --------------------------


def read_wav(path):
    import soundfile

    wav, rate = soundfile.read(str(path), dtype="float32")
    return (wav.mean(axis=1) if wav.ndim > 1 else wav), rate


def write_wav(path, wav, rate):
    import numpy as np
    import soundfile

    soundfile.write(str(path), np.clip(np.asarray(wav, dtype=np.float32).reshape(-1), -1.0, 1.0), rate, subtype="PCM_16")


def render(dry_path, processed_path, effect):
    """Writes the processed clip from the kept dry one (nothing when the profile has no effect)."""
    if effect is None:
        return
    wav, rate = read_wav(dry_path)
    write_wav(processed_path, apply_effect(wav, rate, effect), rate)


def load_base():
    import torch
    from qwen_tts import Qwen3TTSModel

    return Qwen3TTSModel.from_pretrained(str(snapshot(BASE_MODEL)), device_map="cuda:0", dtype=torch.bfloat16, attn_implementation="sdpa")


def speaker_embedder(tts):
    """A function (wav, rate) -> unit speaker embedding as a list, from a float32 copy of the model's speaker
    encoder (casting the model's own would break its bf16 path)."""
    import librosa
    import torch
    from qwen_tts.core.models.modeling_qwen3_tts import mel_spectrogram

    encoder = copy.deepcopy(tts.model.speaker_encoder).float()
    device = next(encoder.parameters()).device

    def embed(wav, rate):
        if rate != REFERENCE_RATE:
            wav = librosa.resample(wav, orig_sr=rate, target_sr=REFERENCE_RATE)
        mel = mel_spectrogram(torch.from_numpy(wav).unsqueeze(0), n_fft=1024, num_mels=128, sampling_rate=REFERENCE_RATE, hop_size=256, win_size=1024, fmin=0, fmax=12000).transpose(1, 2)
        with torch.inference_mode():
            vector = encoder(mel.to(device).float())[0].cpu().numpy().reshape(-1)
        vector = vector / (float((vector ** 2).sum()) ** 0.5)
        return [round(float(value), EMBEDDING_DECIMALS) for value in vector]

    return embed


def build_prompt(tts, profile, reference_wav):
    """The clone prompt (the list create_voice_clone_prompt returns, ICL mode with the reference text),
    built from the hashed WAV each time and never stored; plus a short hash of its codec codes for the report."""
    wav, rate = read_wav(reference_wav)
    prompt = tts.create_voice_clone_prompt(ref_audio=(wav, rate), ref_text=profile["reference"]["text"], x_vector_only_mode=False)
    codes = prompt[0].ref_code.detach().cpu().numpy()
    return prompt, hashlib.sha256(codes.tobytes()).hexdigest()[:LABEL_LENGTH]


def clone_line(tts, profile, prompt, text, seed, dry_path):
    """Clones one line with the profile's nine settings and the line's seed, saves the dry clip; returns
    the facts for the report."""
    import time

    import torch

    cap = max_tokens_for(text)
    torch.manual_seed(seed)
    torch.cuda.manual_seed_all(seed)
    torch.cuda.synchronize()
    start = time.perf_counter()
    wavs, rate = tts.generate_voice_clone(text=text, language=profile["language"], voice_clone_prompt=prompt, max_new_tokens=cap, **profile["generation"])
    torch.cuda.synchronize()
    seconds = time.perf_counter() - start
    write_wav(dry_path, wavs[0], rate)
    audio_s = len(wavs[0]) / rate
    return {"seed": seed, "generate_s": round(seconds, 2), "seconds": round(audio_s, 2), "max_new_tokens": cap, "hit_cap": audio_s >= HIT_CAP_FRACTION * cap / CODEC_HZ}


def score_dry(embed, profile_reference, anchors, dry_path):
    """Similarity of a dry clip: s_own, the nearest anchor's label, d, the voiced seconds."""
    wav, rate = read_wav(dry_path)
    score = relative_score(embed(wav, rate), profile_reference, anchors)
    return {"voiced_seconds": round(voiced_seconds(wav, rate), 2), **(score or {"s_own": None, "s_anchor": None, "anchor": None, "d": None})}


# --- Locking: the run ----------------------------------------------------------------------------------


def write_json(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def write_check_json(path, check):
    """check.json with each anchor's embedding on one line, so a recalibration is a small diff."""
    anchors = ",\n".join("    " + json.dumps(anchor, separators=(",", ":")) for anchor in check["anchors"])
    text = json.dumps({**check, "anchors": None}, indent=2, ensure_ascii=False)
    path.write_text(text.replace('"anchors": null', '"anchors": [\n' + anchors + "\n  ]") + "\n", encoding="utf-8")


def new_profile(args, entry, instruct, clip, existing, calibration_lines, effect):
    today = datetime.date.today().isoformat()
    return {
        "schema": PROFILE_SCHEMA,
        "id": args.id,
        "version": existing["version"] + 1 if existing else 1,
        "status": "provisional",
        "language": args.language,
        "reference": {"file": "reference.wav", "sha256": sha256_file(clip), "text": entry["text"], "source": line_id_of(entry["source"])},
        "model": {"repo": BASE_MODEL[0], "revision": BASE_MODEL[1], "dtype": DTYPE},
        "generation": dict(DEFAULT_GENERATION),
        "seed_scheme": SEED_SCHEME,
        "effect": effect,
        "calibration_lines": calibration_lines,
        "provenance": {
            "made_with": {"repo": DESIGN_MODEL[0], "revision": DESIGN_MODEL[1]},
            "instruct": instruct,
            "seed": entry["seed"],
            "record": f"audition report.json, clip {clip.name}",
            "made": datetime.date.fromtimestamp(clip.stat().st_mtime).isoformat(),
            "locked": today,
            "approved_by": None,
        },
    }


def prepare_lock(args):
    """All the input checks of `lock`, before any model loads; returns what the run needs."""
    root = args.profiles
    if not ID_PATTERN.fullmatch(args.id):
        raise InputError("--id must be letters, digits, _ or -")
    if any(folder.name.lower() == args.id.lower() and folder.name != args.id for folder in find_profiles(root)):
        raise InputError(f"{root} has a profile whose id differs from {args.id} only in case")
    folder = root / args.id
    existing = load_profile(folder) if (folder / "profile.json").is_file() else None
    anchors, validation = impostor_inputs(args.impostors, args.id)
    others = other_profile_references(root, args.id)
    if args.recalibrate:
        given = [name for name in ("clip", "report", "cast_sheet", "effect", "calibration_lines") if getattr(args, name) is not None]
        given += ["new_version"] if args.new_version else []
        if given:
            raise InputError("--recalibrate only rewrites check.json of the locked voice; it doesn't take " + ", ".join("--" + name.replace("_", "-") for name in given) + " (a different voice is lock --new-version)")
        if not existing:
            raise InputError(f"--recalibrate needs a locked profile {args.id} in {root}")
        context = {"profile": existing, "entry": None, "clip": folder / existing["reference"]["file"]}
    else:
        missing = [name for name in ("clip", "report", "cast_sheet", "calibration_lines") if getattr(args, name) is None]
        if missing:
            raise InputError("lock needs " + ", ".join("--" + name.replace("_", "-") for name in missing))
        if existing and not args.new_version:
            raise InputError(f"{args.id} is already locked (version {existing['version']}); a different clip is a new voice, so add --new-version")
        if not args.clip.is_file():
            raise InputError(f"no clip at {args.clip}")
        problems = wav_problems(args.clip)
        if problems:
            raise InputError("; ".join(problems))
        entry = find_design_entry(voice_word_check.read_completed_report(args.report), args.clip)
        instruct = rebuild_instruct(entry, voice_word_check.read_json(args.cast_sheet, "cast sheet"))
        effect = read_effect(args.effect) if args.effect else copy.deepcopy(existing["effect"] if existing else DEFAULT_EFFECT)
        profile = new_profile(args, entry, instruct, args.clip, existing, read_calibration_lines(args.calibration_lines), effect)
        problems = profile_problems(profile)
        if problems:
            raise InputError("the profile to lock is not valid: " + "; ".join(problems))
        context = {"profile": profile, "entry": entry, "clip": args.clip}
    snapshot(BASE_MODEL)
    voice_word_check.require_model(voice_word_check.WHISPER_DIR)
    context.update(folder=folder, anchors=anchors, validation=validation, others=others)
    return context


def embed_all(embed, entries):
    """[(label, embedding)] of the WAVs in entries (dicts with a path); a repeated clip counts once."""
    seen, found = set(), []
    for entry in entries:
        label = label_of(sha256_file(entry["path"]))
        if label not in seen:
            seen.add(label)
            wav, rate = read_wav(entry["path"])
            found.append((label, embed(wav, rate)))
    return found


def calibrate_profile(tts, profile, reference_wav, context, out_dir):
    """Clones the calibration lines (dry and processed into out_dir), scores them and the other characters'
    clones, and returns (check.json content, the calibration clips' report entries)."""
    out_dir.mkdir(parents=True, exist_ok=True)
    embed = speaker_embedder(tts)
    wav, rate = read_wav(reference_wav)
    reference = embed(wav, rate)
    anchors = embed_all(embed, context["anchors"]) + [(label, embed(*read_wav(path))) for label, path in context["others"]]
    anchors = list({label: (label, vector) for label, vector in anchors}.values())
    prompt, _ = build_prompt(tts, profile, reference_wav)
    entries = []
    own_ds = []
    for number, text in enumerate(profile["calibration_lines"], start=1):
        line_id = f"{profile['id']}.Calibration.{number}"
        name, dry_name = clip_files(line_id, profile["effect"])
        made = clone_line(tts, profile, prompt, text, seed_for(profile["id"], line_id, 1), out_dir / dry_name)
        render(out_dir / dry_name, out_dir / name, profile["effect"])
        score = score_dry(embed, reference, anchors, out_dir / dry_name)
        if score["d"] is not None:
            own_ds.append(score["d"])
        print(f"  {line_id}: {made['seconds']} s, voiced {score['voiced_seconds']} s, d {score['d'] if score['d'] is None else round(score['d'], 4)}", flush=True)
        entries.append({"id": line_id, "file": name, "dry_file": dry_name, "text": text, "source": "calibration", **made, **score})
    impostor_ds = []
    for clip in context["validation"]:
        wav, rate = read_wav(clip["path"])
        score = relative_score(embed(wav, rate), reference, anchors)
        impostor_ds.append(score["d"] if score else None)
    impostor_ds = [d for d in impostor_ds if d is not None]
    check = {"schema": CHECK_SCHEMA, "rule": CHECK_RULE, "encoder": ENCODER_ID, "base_revision": BASE_MODEL[1], "profile_version": profile["version"]}
    if own_ds and anchors:
        result = calibrate(own_ds, impostor_ds)
        worst = max(zip(impostor_ds, context["validation"]), default=None, key=lambda pair: pair[0])
        for condition in result["failed"]:
            print(f"  check off: {condition}" + (f" (nearest other clone: {worst[1]['path'].name}, d {worst[0]:.4f})" if condition == "impostor_reaches_threshold" and worst else ""))
    else:
        result = {"enabled": False, "threshold": None, "own_d_min": None, "own_d_max": None, "impostor_d_max": None, "failed": ["no_anchors"]}
        print("  check off: no anchors (pass the audition reports of the other voices with --impostors)")
    rounded = {key: (round(value, EMBEDDING_DECIMALS) if isinstance(value, float) else value) for key, value in result.items() if key != "failed"}
    check.update(rounded, margin=MARGIN, min_seconds=MIN_CHECK_SECONDS, reasons=result["failed"], anchors=[{"label": label, "embedding": vector} for label, vector in anchors])
    return check, entries


def lock(args):
    context = prepare_lock(args)
    profile, folder = context["profile"], context["folder"]
    if not args.recalibrate:
        gate = reference_word_gate(context["clip"], context["entry"], args.out)
        if gate and not args.accept_reference_words:
            print(f"The reference's words differ from its script ({gate}); a reference should be read exactly: choose another clip, or listen to it and add --accept-reference-words.", file=sys.stderr)
            return EXIT_FLAGGED
        if gate:
            print(f"Accepted after listening: the reference's words differ from its script ({gate})", flush=True)
    tts = load_base()
    check, entries = calibrate_profile(tts, profile, context["clip"], context, args.out / "calibration")
    del tts
    folder.mkdir(parents=True, exist_ok=True)
    if not args.recalibrate:
        shutil.copyfile(context["clip"], folder / profile["reference"]["file"])
        write_json(folder / "profile.json", profile)
    write_check_json(folder / "check.json", check)
    write_json(args.out / "calibration" / "report.json", {"profile": profile["id"], "version": profile["version"], "clips": entries})
    state = "on" if check["enabled"] else "off (" + ", ".join(check["reasons"]) + ")"
    print(f"Locked {profile['id']} version {profile['version']} ({profile['status']}) in {folder}; similarity check {state}; calibration clips in {args.out / 'calibration'}", flush=True)
    flagged = voice_word_check.check_folder(args.out / "calibration")
    return EXIT_FLAGGED if flagged else EXIT_PASSED


def reference_word_gate(clip, entry, out_dir):
    """Runs the word check on the reference clip against its transcript; returns '' or a summary of the differences."""
    gate_dir = out_dir / "reference-check"
    gate_dir.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(clip, gate_dir / clip.name)
    write_json(gate_dir / "report.json", {"clips": [{"file": clip.name, "text": entry["text"]}]})
    voice_word_check.check_folder(gate_dir)
    result = voice_word_check.read_json(gate_dir / "report.json", "report")["clips"][0]
    if result["verdict"] == VERDICT_OK:
        return ""
    return f"heard: {result['heard']}"


# --- verify --------------------------------------------------------------------------------------------


def verify(args):
    folders = find_profiles(args.profiles)
    if not folders:
        raise InputError(f"no profiles in {args.profiles}")
    failed = 0
    for folder in folders:
        try:
            profile = load_profile(folder)
        except InputError as error:
            print(f"{folder.name}: REFUSED: {error}")
            failed += 1
            continue
        check, note = load_check(folder, profile)
        print(f"{profile['id']}: version {profile['version']}, {profile['status']}, reference {label_of(profile['reference']['sha256'])} ok, effect {profile['effect']['id'] if profile['effect'] else 'none'}; {note}")
    return EXIT_BAD_INPUT if failed else EXIT_PASSED


def main():
    parser = argparse.ArgumentParser(description="Lock and check per-character voice profiles.")
    parser.add_argument("--profiles", type=Path, default=DEFAULT_PROFILES, help="Folder of profile folders")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("verify", help="Check every profile and its reference hash (no model)").set_defaults(work=verify)
    locking = commands.add_parser("lock", help="Lock a designed clip as a character's reference, or recalibrate")
    locking.set_defaults(work=lock)
    locking.add_argument("--id", required=True, help="Profile id (letters, digits, _ or -)")
    locking.add_argument("--clip", type=Path, help="The designed clip (a VoiceDesign clip from an audition report)")
    locking.add_argument("--report", type=Path, help="The audition's report.json that lists the clip")
    locking.add_argument("--cast-sheet", type=Path, help="The audition's cast sheet (voices.json)")
    locking.add_argument("--calibration-lines", type=Path, help="JSON list of the calibration sentences (spoiler-free)")
    locking.add_argument("--impostors", type=Path, nargs="*", default=[], help="Audition report.json files of other voices (their references are anchors, their clones validation clips)")
    locking.add_argument("--effect", type=Path, help="JSON effect object, or a file holding null for no effect (default: robot-v1 placeholder, or the profile's own with --new-version)")
    locking.add_argument("--language", default="English", help="Language of the voice (default English)")
    locking.add_argument("--accept-reference-words", action="store_true", help="Lock although Whisper hears a word of the reference differently (only after listening to it)")
    locking.add_argument("--new-version", action="store_true", help="Replace a locked profile with a new voice version")
    locking.add_argument("--recalibrate", action="store_true", help="Rewrite check.json of the locked profile; the version stays")
    locking.add_argument("--out", type=Path, default=None, help="Where the calibration clips go (default Saved/VoiceLines/<Id>)")
    args = parser.parse_args()
    if args.command == "lock" and args.out is None:
        args.out = DEFAULT_LINES_OUT / args.id
    return voice_word_check.run(lambda: args.work(args), "voice_profile")


if __name__ == "__main__":
    sys.exit(main())
