# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Prepare a character's approved voice clips for import into the game.

Reads the character's line sheet (Docs/Spoilers/Voice/<Character>-Lines.json) and, for each
line, the processed clip Tools/voice_lines.py made in Saved/VoiceLines/<Character>/ (never the
_dry file). Each clip must be the take that was word-checked and approved by ear: its SHA-256
is pinned in CHOSEN_TAKES below. The script resamples it to 48 kHz, trims the silence before
and after the words, matches its loudness to the others, fades both ends and writes
Art/Export/Voices/<Character>/S_Voice_<Character>_<rest of the key>.wav (Git LFS), the source
EditorScripts/SetUpVoices.py imports (Docs/Systems/28-Voice.md).

The generator can't make the same take again on other hardware, so the exported WAV is the
source once committed; this script records how it was made. Run with FFmpeg on PATH:

    python Art/Audio/prepare_voice_lines.py [--character Hob] [--check-only]

--check-only writes nothing: with the generator's clips present it prepares them and checks
that each exported WAV is identical to the result; without them it checks the exported WAVs.
Either way a failed check exits with status 1.
"""

import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import subprocess
import sys
import wave


REPOSITORY = Path(__file__).resolve().parents[2]
SHEET_DIRECTORY = REPOSITORY / "Docs" / "Spoilers" / "Voice"
GENERATED_DIRECTORY = REPOSITORY / "Saved" / "VoiceLines"
EXPORT_DIRECTORY = REPOSITORY / "Art" / "Export" / "Voices"

# The approved take of each line, by its generated file's SHA-256, so a regenerated or retaken
# clip is never prepared by mistake. A new take gets a new hash here after its listening check.
CHOSEN_TAKES = {
    "Hob.Meet.010": "1f27459c400fb15b162c213fa41778595f9eee518e753df80618d72dabefb532",
    "Hob.Greet.Morning.1": "921d957aa15bb5b43df7e41225c39dd4b646653f4254e906d65c5d43510ed1e9",
    "Hob.Greet.Evening.2": "e10631f152e505ba38d77bd5666d6b1bbc68d805ff17141c6666aef0400656fd",
    "Hob.Again.1": "4f0c496285b73948fd3ae7217e135fc2614c4c5363e1fcf1618256ade5f0a389",
    "Hob.Passing.Harvest": "b853c8f5dec6f9d9cc0241a8c67554526290da26ac87139c59423ea6bc746a6e",
    "Hob.Passing.Late": "f16616465d4ae244904d3b3c2ea71e6d818468f145032b8c4bb0334f6b6b669c",
}

SAMPLE_RATE = 48_000
# Integrated loudness (ITU-R BS.1770) every clip is set to: about 3 dB under the morning bell
# (-17.1 LUFS), 13 to 19 dB over the ambience takes (-32.5 to -39 LUFS).
TARGET_LUFS = -20.0
TARGET_TOLERANCE_LU = 1.0
MAX_PEAK_DBFS = -3.0
MAX_DC_OFFSET = 0.001
# Words start and end where a 10 ms frame first and last rises over this level. The clips'
# silence lies at -63 to -82 dBFS; their softest onsets (an /s/) cross -58 to -50.
EDGE_FRAME_SECONDS = 0.010
EDGE_THRESHOLD_DBFS = -50.0
LEAD_SECONDS = 0.080
TAIL_SECONDS = 0.200
FADE_IN_SECONDS = 0.030
FADE_OUT_SECONDS = 0.060
SILENT_EDGE_SECONDS = 0.005
SILENT_EDGE_DBFS = -60.0
MIN_SECONDS = 1.0
MAX_SECONDS = 8.0  # Vestige.Voice.Hob.EveryVoiceIsAMonoRetainedOneShotInTheVoiceCategory's limit

# BS.1770 K-weighting at 48 kHz: the pre-filter shelf, then the high-pass.
K_WEIGHTING = (
    ((1.53512485958697, -2.69169618940638, 1.19839281085285), (-1.69065929318241, 0.73248077421585)),
    ((1.0, -2.0, 1.0), (-1.99004745483398, 0.99007225036621)),
)
GATE_BLOCK_SECONDS = 0.400
GATE_STEP_SECONDS = 0.100
ABSOLUTE_GATE_LUFS = -70.0
RELATIVE_GATE_LU = -10.0


class CheckFailed(Exception):
    pass


def dbfs(amplitude):
    return 20 * math.log10(amplitude) if amplitude > 0 else -math.inf


def rms(samples):
    return math.sqrt(sum(sample * sample for sample in samples) / len(samples)) if samples else 0.0


def biquad(samples, numerator, denominator):
    b0, b1, b2 = numerator
    a1, a2 = denominator
    x1 = x2 = y1 = y2 = 0.0
    out = []
    for x in samples:
        y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, x, y1, y
        out.append(y)
    return out


def integrated_lufs(samples):
    """Gated integrated loudness of a mono 48 kHz signal (ITU-R BS.1770-4)."""
    weighted = samples
    for numerator, denominator in K_WEIGHTING:
        weighted = biquad(weighted, numerator, denominator)
    block = round(GATE_BLOCK_SECONDS * SAMPLE_RATE)
    step = round(GATE_STEP_SECONDS * SAMPLE_RATE)
    powers = [
        sum(v * v for v in weighted[start:start + block]) / block
        for start in range(0, len(weighted) - block + 1, step)
    ]

    def loudness(power):
        return -0.691 + 10 * math.log10(power) if power > 0 else -math.inf

    gated = [p for p in powers if loudness(p) > ABSOLUTE_GATE_LUFS]
    if not gated:
        return -math.inf
    relative_gate = loudness(sum(gated) / len(gated)) + RELATIVE_GATE_LU
    gated = [p for p in gated if loudness(p) > relative_gate]
    return loudness(sum(gated) / len(gated))


def clip_name(character, line_id):
    rest = line_id[len(character) + 1:]
    return f"S_Voice_{character}_{rest.replace('.', '_')}"


def read_sheet(character):
    path = SHEET_DIRECTORY / f"{character}-Lines.json"
    with path.open(encoding="utf-8") as stream:
        sheet = json.load(stream)
    if sheet.get("profile") != character or not sheet.get("lines"):
        raise CheckFailed(f"{path}: the sheet must be for {character} and name at least one line")
    for line in sheet["lines"]:
        if not line["id"].startswith(character + "."):
            raise CheckFailed(f"{path}: {line['id']} isn't {character}'s")
        if line["id"] not in CHOSEN_TAKES:
            raise CheckFailed(f"{line['id']}: no approved take is pinned in CHOSEN_TAKES")
    return sheet["lines"]


def decode(path):
    """The clip as mono float samples at 48 kHz (SoX resampler, high precision)."""
    data = subprocess.run(
        [
            "ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin", "-i", str(path),
            "-map", "0:a:0", "-ac", "1",
            "-af", f"aresample={SAMPLE_RATE}:resampler=soxr:precision=28",
            "-f", "f32le", "pipe:1",
        ],
        capture_output=True,
        check=True,
    ).stdout
    return [sample for (sample,) in struct.iter_unpack("<f", data)]


def word_edges(samples):
    """First and last sample of the frames louder than the edge threshold."""
    frame = round(EDGE_FRAME_SECONDS * SAMPLE_RATE)
    loud = [
        start for start in range(0, len(samples) - frame + 1, frame)
        if dbfs(rms(samples[start:start + frame])) > EDGE_THRESHOLD_DBFS
    ]
    if not loud:
        raise CheckFailed("no words found over the edge threshold")
    return loud[0], loud[-1] + frame


def prepare(line_id, generated):
    digest = hashlib.sha256(generated.read_bytes()).hexdigest()
    if digest != CHOSEN_TAKES[line_id]:
        raise CheckFailed(f"{line_id}: {generated.name} isn't the approved take (SHA-256 {digest[:12]})")
    source = decode(generated)
    onset, offset = word_edges(source)
    start = max(0, onset - round(LEAD_SECONDS * SAMPLE_RATE))
    end = min(len(source), offset + round(TAIL_SECONDS * SAMPLE_RATE))
    frames = source[start:end]

    gain_db = TARGET_LUFS - integrated_lufs(frames)
    peak_after_gain = dbfs(max(map(abs, frames))) + gain_db
    if peak_after_gain > MAX_PEAK_DBFS:
        gain_db -= peak_after_gain - MAX_PEAK_DBFS + 0.1
    gain = 10 ** (gain_db / 20)
    frames = [sample * gain for sample in frames]

    fade_in = round(FADE_IN_SECONDS * SAMPLE_RATE)
    fade_out = round(FADE_OUT_SECONDS * SAMPLE_RATE)
    for index in range(fade_in):
        frames[index] *= 0.5 - 0.5 * math.cos(math.pi * index / (fade_in - 1))
    for index in range(fade_out):
        frames[-1 - index] *= 0.5 - 0.5 * math.cos(math.pi * index / (fade_out - 1))

    pcm = [max(-32_768, min(32_767, round(sample * 32_767))) for sample in frames]
    lead_cut = start / SAMPLE_RATE
    tail_cut = (len(source) - end) / SAMPLE_RATE
    ending = dbfs(rms(source[max(0, len(source) - fade_out):]))
    # A clip the generator ended before its last word died away: the fade-out ends it, a listen judges it.
    note = f", its last word runs to the clip's end ({ending:.0f} dBFS in its last 60 ms)" if ending > SILENT_EDGE_DBFS else ""
    print(
        f"{line_id}: cut {lead_cut:.2f} s before and {tail_cut:.2f} s after, gain {gain_db:+.2f} dB{note}"
    )
    return pcm


def check(name, pcm):
    """The guide's checks on a prepared clip; returns its facts or raises CheckFailed."""
    seconds = len(pcm) / SAMPLE_RATE
    floats = [sample / 32_768 for sample in pcm]
    peak = dbfs(max(map(abs, floats)))
    dc = sum(floats) / len(floats)
    edge = round(SILENT_EDGE_SECONDS * SAMPLE_RATE)
    lufs = integrated_lufs(floats)
    problems = []
    if not MIN_SECONDS <= seconds <= MAX_SECONDS:
        problems.append(f"length {seconds:.3f} s outside {MIN_SECONDS} to {MAX_SECONDS} s")
    if peak > MAX_PEAK_DBFS:
        problems.append(f"peak {peak:.2f} dBFS over {MAX_PEAK_DBFS}")
    if abs(dc) > MAX_DC_OFFSET:
        problems.append(f"DC offset {dc:.5f}")
    if pcm[0] != 0 or pcm[-1] != 0:
        problems.append("the first or last sample isn't silent")
    for label, part in (("start", floats[:edge]), ("end", floats[-edge:])):
        if dbfs(rms(part)) > SILENT_EDGE_DBFS:
            problems.append(f"its {label} isn't silent ({dbfs(rms(part)):.1f} dBFS)")
    if abs(lufs - TARGET_LUFS) > TARGET_TOLERANCE_LU:
        problems.append(f"loudness {lufs:.2f} LUFS more than {TARGET_TOLERANCE_LU} LU from {TARGET_LUFS}")
    if problems:
        raise CheckFailed(f"{name}: " + "; ".join(problems))
    return f"{seconds:.3f} s, peak {peak:.2f} dBFS, {lufs:.2f} LUFS, DC {dc:+.5f}"


def read_export(path):
    with wave.open(str(path), "rb") as stream:
        if (stream.getnchannels(), stream.getsampwidth(), stream.getframerate()) != (1, 2, SAMPLE_RATE):
            raise CheckFailed(f"{path.name}: not mono 16-bit {SAMPLE_RATE} Hz")
        frames = stream.readframes(stream.getnframes())
    return list(struct.unpack(f"<{len(frames) // 2}h", frames))


def write_export(path, pcm):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, SAMPLE_RATE, 0, "NONE", "not compressed"))
        stream.writeframes(struct.pack(f"<{len(pcm)}h", *pcm))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--character", default="Hob")
    parser.add_argument("--check-only", action="store_true", help="check without writing")
    arguments = parser.parse_args()
    character = arguments.character
    try:
        lines = read_sheet(character)
        generated_folder = GENERATED_DIRECTORY / character
        export_folder = EXPORT_DIRECTORY / character
        have_generated = all(
            (generated_folder / f"{clip_name(character, line['id'])}.wav").is_file() for line in lines
        )
        if arguments.check_only and not have_generated:
            print(f"No generated clips in {generated_folder}; checking the exported WAVs only.")
        for line in lines:
            name = clip_name(character, line["id"])
            export = export_folder / f"{name}.wav"
            if have_generated:
                pcm = prepare(line["id"], generated_folder / f"{name}.wav")
                facts = check(name, pcm)
                if arguments.check_only:
                    state = "matches" if export.is_file() and read_export(export) == pcm else "DIFFERS FROM"
                    if state != "matches":
                        raise CheckFailed(f"{name}: the prepared clip differs from {export} (or it is missing)")
                    print(f"{name}: {facts}; {state} the exported WAV")
                else:
                    write_export(export, pcm)
                    print(f"{name}: {facts}; written")
            else:
                if arguments.check_only is False:
                    raise CheckFailed(f"{generated_folder / (name + '.wav')} is missing")
                print(f"{name}: {check(name, read_export(export))}")
    except (CheckFailed, OSError, subprocess.CalledProcessError, KeyError, ValueError) as error:
        print(f"prepare_voice_lines: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
