# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the Farm's morning cue, a short D-major instrumental at 72 BPM.

    python Art/Audio/make_farm_morning_music.py              writes Art/Export/S_Music_FarmMorning.wav
    python Art/Audio/make_farm_morning_music.py --check-only checks the cue and writes nothing

The score is written here in MIDI note numbers. The standard-library renderer uses
a fixed seed for the performance and produces a 48 kHz, 16-bit stereo WAV.
"""

import argparse
from array import array
import hashlib
import math
from pathlib import Path
import random
import sys
import wave


RATE = 48_000
BPM = 72
BEAT = 60 / BPM
LEAD_IN = 0.30
LENGTH = 35.0
SEED = 52819
# Gains selected in the listening pass. The master gain includes the final 3 dB reduction.
ACCOMPANIMENT_GAIN = 0.34
MELODY_GAIN = 0.75 * 10 ** (-17 / 20)
MASTER_GAIN = 1.2506839457233345
OUTPUT = Path(__file__).resolve().parents[1] / "Export" / "S_Music_FarmMorning.wav"


# One line per bar. Each event is (beat within bar, MIDI note, length in beats, strength).
MELODY = (
    ((0.75, 66, 0.9, 0.74), (2.0, 69, 0.65, 0.68), (3.0, 64, 0.9, 0.56)),
    ((0.5, 64, 0.55, 0.55), (1.25, 62, 0.7, 0.60), (2.5, 59, 1.15, 0.54)),
    ((0.75, 66, 0.9, 0.70), (2.0, 69, 0.6, 0.70), (3.0, 71, 0.9, 0.68)),
    ((0.5, 69, 0.8, 0.60), (1.75, 66, 0.6, 0.57), (2.75, 64, 1.2, 0.55)),
    ((0.0, 64, 1.4, 0.64), (2.0, 66, 0.55, 0.56), (2.75, 64, 0.7, 0.51)),
    ((0.5, 62, 1.0, 0.59), (2.25, 59, 1.2, 0.53)),
    ((0.75, 66, 0.75, 0.64), (1.75, 69, 0.55, 0.69), (2.5, 73, 0.7, 0.70),
     (3.35, 71, 0.55, 0.59)),
    ((0.5, 69, 1.2, 0.64), (2.4, 64, 1.1, 0.53)),
    ((0.75, 66, 0.85, 0.58), (2.0, 69, 0.55, 0.57), (3.0, 64, 0.8, 0.49)),
    ((0.65, 62, 2.45, 0.54),),
)

# Widely spaced voicings keep chord attacks out of the way of the lead.
ACCOMPANIMENT = (
    ((0.0, 50, 2.7, 0.72), (1.38, 57, 2.1, 0.42), (2.75, 66, 1.3, 0.19)),
    ((0.0, 47, 2.8, 0.61), (1.88, 54, 1.8, 0.39), (3.37, 62, 0.8, 0.27)),
    ((0.0, 43, 2.9, 0.66), (1.36, 50, 2.4, 0.43), (2.72, 59, 1.1, 0.22)),
    ((0.0, 45, 2.9, 0.58), (1.2, 52, 1.9, 0.40), (3.3, 61, 0.85, 0.20)),
    ((0.0, 52, 2.8, 0.68), (1.36, 59, 1.9, 0.40), (3.25, 67, 1.05, 0.17)),
    ((0.0, 43, 2.85, 0.66), (1.41, 50, 2.0, 0.47), (2.78, 57, 1.3, 0.25)),
    ((0.0, 42, 2.5, 0.67), (1.35, 50, 2.3, 0.45), (3.15, 57, 0.95, 0.29)),
    ((0.0, 45, 2.85, 0.60), (1.37, 52, 2.1, 0.42), (2.8, 59, 1.2, 0.22)),
    ((0.0, 43, 2.9, 0.53), (1.39, 50, 2.25, 0.42), (2.74, 57, 1.3, 0.24)),
    ((0.0, 50, 3.1, 0.55), (1.35, 57, 2.45, 0.33), (2.04, 66, 1.6, 0.17)),
)


def voice(pitch, seconds, strength, plucked, rng):
    """Render a damped string with a brief, softly filtered attack."""
    frames = round((seconds + 0.24) * RATE)
    samples = array("f", [0.0]) * frames
    frequency = 440 * 2 ** ((pitch - 69) / 12)
    frequency *= 2 ** (rng.uniform(-1.9, 1.9) / 1200)
    levels = (1.0, 0.46, 0.18, 0.085, 0.072, 0.032) if plucked else (1.0, 0.31, 0.094, 0.034)
    attack_frames = round(RATE * (0.012 if plucked else 0.018))
    release_frames = round(0.24 * RATE)
    decay_scale = (1.03 if plucked else 1.52) * (1.0 - 0.0025 * (pitch - 55))

    for mode, level in enumerate(levels, start=1):
        stiffness = 0.000048 if plucked else 0.00017
        step = math.tau * frequency * mode * math.sqrt(1 + stiffness * (mode * mode - 1)) / RATE
        phase = rng.uniform(-0.45, 0.45)
        amplitude = strength * level * rng.uniform(0.86, 1.12)
        decay = math.exp(-((1.0 + 0.43 * (mode - 1)) / decay_scale) / RATE)
        for index in range(frames):
            samples[index] += amplitude * math.sin(phase + step * index)
            amplitude *= decay

    # A quiet, low-passed transient gives each attack some texture.
    filtered_noise = 0.0
    for index in range(round(0.05 * RATE)):
        filtered_noise += 0.16 * (rng.uniform(-1, 1) - filtered_noise)
        samples[index] += strength * 0.094 * filtered_noise * math.exp(-index / (0.008 * RATE))

    for index in range(attack_frames):
        samples[index] *= math.sin(math.pi * index / (2 * attack_frames)) ** 2
    for index in range(1, release_frames + 1):
        samples[-index] *= math.sin(math.pi * (index - 1) / (2 * release_frames)) ** 2
    return samples


def render():
    rng = random.Random(SEED)
    frames = round(LENGTH * RATE)
    left = array("f", [0.0]) * frames
    right = array("f", [0.0]) * frames
    for part, plucked, gain in ((ACCOMPANIMENT, False, ACCOMPANIMENT_GAIN), (MELODY, True, MELODY_GAIN)):
        for bar, notes in enumerate(part):
            for beat, pitch, beats, strength in notes:
                # The last bar settles slightly behind the pulse.
                settle = 0.075 * beat if bar == len(part) - 1 else 0.0
                start = round((LEAD_IN + (bar * 4 + beat) * BEAT + settle + rng.uniform(-0.016, 0.016)) * RATE)
                note = voice(pitch, beats * BEAT, strength, plucked, rng)
                pan = (0.22 if plucked else -0.25) + rng.uniform(-0.12, 0.12)
                left_gain = gain * math.sqrt((1 - pan) / 2)
                right_gain = gain * math.sqrt((1 + pan) / 2)
                for index, value in enumerate(note, start):
                    left[index] += left_gain * value
                    right[index] += right_gain * value

    # Short, low-level cross-channel reflections for a small room.
    reflections = ((0.039, 0.115), (0.073, 0.075), (0.121, 0.048), (0.191, 0.029))
    room_taps = [(round(seconds * RATE), gain) for seconds, gain in reflections]
    for index in range(frames - 1, room_taps[0][0] - 1, -1):
        for delay, gain in room_taps:
            if index >= delay:
                left[index] += right[index - delay] * gain
                right[index] += left[index - delay] * gain

    pcm = array("h")
    for left_sample, right_sample in zip(left, right):
        pcm.append(round(left_sample * MASTER_GAIN * 32767))
        pcm.append(round(right_sample * MASTER_GAIN * 32767))
    return pcm


def check(pcm):
    seconds = len(pcm) / (2 * RATE)
    peak_db = 20 * math.log10(max(max(pcm), -min(pcm)) / 32767)
    rms_db = 20 * math.log10(math.sqrt(sum(sample * sample for sample in pcm) / len(pcm)) / 32767)
    if len(pcm) != round(LENGTH * RATE) * 2 or peak_db > -3.0:
        raise ValueError(f"Unexpected duration or peak: {seconds:.3f}s, {peak_db:.2f} dBFS")
    if any(pcm[: RATE // 5]) or any(pcm[-RATE // 5 :]):
        raise ValueError("The first and last 0.1 seconds must be silent")
    if any(abs(sum(pcm[channel::2]) / (len(pcm) // 2)) > 1 for channel in range(2)):
        raise ValueError("Unexpected DC offset")
    print(f"{seconds:.3f}s, {RATE} Hz, 16-bit stereo, peak {peak_db:.2f} dBFS, RMS {rms_db:.2f} dBFS")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-only", action="store_true", help="Render and verify without writing the WAV")
    args = parser.parse_args()
    pcm = render()
    check(pcm)
    if sys.byteorder == "big":
        pcm.byteswap()
    pcm_bytes = pcm.tobytes()
    print(f"PCM SHA-256 {hashlib.sha256(pcm_bytes).hexdigest()}")
    if not args.check_only:
        with wave.open(str(OUTPUT), "wb") as file:
            file.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
            file.writeframes(pcm_bytes)
        print(OUTPUT)


if __name__ == "__main__":
    main()
