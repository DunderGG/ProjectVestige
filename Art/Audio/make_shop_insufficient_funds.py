# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Make S_Shop_InsufficientFunds.wav, a gentle insufficient-funds response (Docs/Systems/14-Audio.md).

    python Art/Audio/make_shop_insufficient_funds.py              writes Art/Export/S_Shop_InsufficientFunds.wav
    python Art/Audio/make_shop_insufficient_funds.py --check-only checks the sound and writes nothing

Plain Python 3, standard library only. A fixed random seed keeps every run identical. Change this script and run it
again; don't edit the WAV by hand.

The 0.38 s cue is a quiet pair of rounded, gently descending plucks. It is a synthetic 2D feedback one-shot, not a
recording or a natural-world sound. 48 kHz, 16-bit, mono.
"""

import argparse
import math
import os
import random
import struct
import sys
import wave

SEED = 20261128
SAMPLE_RATE = 48000
DURATION_SECONDS = 0.38
OUTPUT_NAME = "S_Shop_InsufficientFunds.wav"

PEAK_DBFS = -10.0
PEAK_TOLERANCE_DB = 0.1
MIN_SECONDS = 0.25
MAX_SECONDS = 0.60
MAX_DC_OFFSET = 0.001
MAX_EDGE_SAMPLE = 0.001

NOTE_STARTS = (0.012, 0.108)
NOTE_HZ = (587.33, 523.25)  # D5 to C5: a small downward step, quieter and lower than the success cue.
NOTE_DECAYS = (0.090, 0.080)
NOTE_PARTIALS = ((1.0, 0.80), (2.04, 0.12))
NOTE_ATTACK_SECONDS = 0.006
NOTE_PITCH_DROP = 0.004
FADE_OUT_SECONDS = 0.055


def add_pluck(buffer, start_seconds, fundamental, decay_seconds, rng):
    start = int(start_seconds * SAMPLE_RATE)
    partial_phases = [rng.uniform(0.0, 2.0 * math.pi) for _ in NOTE_PARTIALS]
    for index in range(len(buffer) - start):
        time = index / SAMPLE_RATE
        attack = 1.0 - math.exp(-time / NOTE_ATTACK_SECONDS)
        pitch = fundamental * (1.0 - NOTE_PITCH_DROP * math.exp(-time / 0.060))
        value = 0.0
        for partial_index, (ratio, gain) in enumerate(NOTE_PARTIALS):
            partial_decay = decay_seconds / (1.0 + 0.7 * partial_index)
            envelope = attack * math.exp(-time / partial_decay)
            phase = 2.0 * math.pi * pitch * ratio * time + partial_phases[partial_index]
            value += math.sin(phase) * gain * envelope
        buffer[start + index] += value * 0.5


def synthesize():
    rng = random.Random(SEED)
    buffer = [0.0] * int(DURATION_SECONDS * SAMPLE_RATE)
    for start, frequency, decay in zip(NOTE_STARTS, NOTE_HZ, NOTE_DECAYS):
        add_pluck(buffer, start, frequency, decay, rng)

    fade_samples = int(FADE_OUT_SECONDS * SAMPLE_RATE)
    for index in range(fade_samples):
        phase = (fade_samples - index) / fade_samples
        buffer[len(buffer) - fade_samples + index] *= 0.5 - 0.5 * math.cos(math.pi * phase)
    buffer[-1] = 0.0

    peak = max(abs(value) for value in buffer)
    scale = 10.0 ** (PEAK_DBFS / 20.0) / peak
    return [value * scale for value in buffer]


def check(samples):
    """Return any problems found in the generated samples."""
    problems = []
    seconds = len(samples) / SAMPLE_RATE
    if not MIN_SECONDS <= seconds <= MAX_SECONDS:
        problems.append("length {0:.3f} s is outside {1} to {2} s".format(seconds, MIN_SECONDS, MAX_SECONDS))
    peak = max(abs(value) for value in samples)
    peak_db = 20.0 * math.log10(peak) if peak > 0.0 else -math.inf
    if peak_db > PEAK_DBFS + PEAK_TOLERANCE_DB:
        problems.append("peak {0:.2f} dBFS is above {1} dBFS".format(peak_db, PEAK_DBFS))
    if peak_db == -math.inf:
        problems.append("the sound is silent")
    dc = sum(samples) / len(samples)
    if abs(dc) >= MAX_DC_OFFSET:
        problems.append("DC offset {0:.5f} is too large".format(dc))
    if abs(samples[0]) > MAX_EDGE_SAMPLE or abs(samples[-1]) > MAX_EDGE_SAMPLE:
        problems.append("the sound doesn't start and end at silence (it would click)")
    return problems


def write_wav(samples, path):
    frames = b"".join(struct.pack("<h", max(-32768, min(32767, int(round(value * 32767.0))))) for value in samples)
    with wave.open(path, "wb") as output:
        output.setnchannels(1)
        output.setsampwidth(2)
        output.setframerate(SAMPLE_RATE)
        output.writeframes(frames)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check-only", action="store_true", help="check the sound and write nothing")
    arguments = parser.parse_args()

    samples = synthesize()
    problems = check(samples)
    if problems:
        for problem in problems:
            print("make_shop_insufficient_funds: " + problem, file=sys.stderr)
        return 1
    print("make_shop_insufficient_funds: {0:.3f} s, peak {1:.2f} dBFS, checks passed".format(
        len(samples) / SAMPLE_RATE, 20.0 * math.log10(max(abs(value) for value in samples))))
    if arguments.check_only:
        return 0

    export_folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Export")
    path = os.path.normpath(os.path.join(export_folder, OUTPUT_NAME))
    write_wav(samples, path)
    print("make_shop_insufficient_funds: wrote " + path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
