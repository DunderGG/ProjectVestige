# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Make S_Money_CountTick.wav, the placeholder tick of the morning payout count (Docs/Systems/14-AudioSounds.md).

    python Art/Audio/make_money_count_tick.py              writes Art/Export/S_Money_CountTick.wav
    python Art/Audio/make_money_count_tick.py --check-only checks the sound and writes nothing

Plain Python 3, standard library only. A fixed random seed keeps every run identical. Change this script and run it
again; don't edit the WAV by hand.

The 0.07 s tick is one soft, low coin click: a short burst of filtered noise for the onset and two quiet, slightly
inharmonic partials that die within about 25 ms, so ticks 60 ms apart never ring into each other (no buzz at up to
about 16 a second). It is a placeholder: @DunderGG replaces it with his own sound. 48 kHz, 16-bit, mono.
"""

import argparse
import math
import os
import random
import struct
import sys
import wave

SEED = 20261129
SAMPLE_RATE = 48000
DURATION_SECONDS = 0.07
OUTPUT_NAME = "S_Money_CountTick.wav"

# Well under the morning bell (peak -4.5 dBFS), since it plays up to about 20 times in a row under it.
PEAK_DBFS = -12.0
PEAK_TOLERANCE_DB = 0.1
MIN_SECONDS = 0.04
MAX_SECONDS = 0.10
MAX_DC_OFFSET = 0.001
MAX_EDGE_SAMPLE = 0.001

START_SECONDS = 0.002
ATTACK_SECONDS = 0.0008
# Low, warm partials rather than a bright ring; the ratio 1.58 is uneven enough not to read as a pure tone.
PARTIALS = ((1450.0, 0.55, 0.0085), (2290.0, 0.25, 0.0050))  # (Hz, gain, decay seconds)
DETUNE_CENTS = 6.0
NOISE_GAIN = 0.45
NOISE_DECAY_SECONDS = 0.0035
NOISE_LOWPASS_HZ = 3200.0
NOISE_HIGHPASS_HZ = 500.0
FADE_OUT_SECONDS = 0.020


def one_pole_coefficient(cutoff_hz):
    return math.exp(-2.0 * math.pi * cutoff_hz / SAMPLE_RATE)


def add_noise_onset(buffer, start, rng):
    """A short band-limited noise burst: the 'contact' of the coin, without a sharp digital click."""
    low = one_pole_coefficient(NOISE_LOWPASS_HZ)
    high = one_pole_coefficient(NOISE_HIGHPASS_HZ)
    lowpassed = 0.0
    slow = 0.0
    for index in range(len(buffer) - start):
        time = index / SAMPLE_RATE
        envelope = (1.0 - math.exp(-time / ATTACK_SECONDS)) * math.exp(-time / NOISE_DECAY_SECONDS)
        lowpassed = (1.0 - low) * rng.uniform(-1.0, 1.0) + low * lowpassed
        slow = (1.0 - high) * lowpassed + high * slow
        buffer[start + index] += (lowpassed - slow) * NOISE_GAIN * envelope


def add_partials(buffer, start, rng):
    for frequency, gain, decay in PARTIALS:
        detuned = frequency * 2.0 ** (rng.uniform(-DETUNE_CENTS, DETUNE_CENTS) / 1200.0)
        phase = rng.uniform(0.0, 2.0 * math.pi)
        for index in range(len(buffer) - start):
            time = index / SAMPLE_RATE
            envelope = (1.0 - math.exp(-time / ATTACK_SECONDS)) * math.exp(-time / decay)
            buffer[start + index] += math.sin(2.0 * math.pi * detuned * time + phase) * gain * envelope


def synthesize():
    rng = random.Random(SEED)
    buffer = [0.0] * int(DURATION_SECONDS * SAMPLE_RATE)
    start = int(START_SECONDS * SAMPLE_RATE)
    add_noise_onset(buffer, start, rng)
    add_partials(buffer, start, rng)

    fade_samples = int(FADE_OUT_SECONDS * SAMPLE_RATE)
    for index in range(fade_samples):
        phase = (fade_samples - index) / fade_samples
        # Smooth raised-cosine tail, reaching exact silence at the final sample.
        buffer[len(buffer) - fade_samples + index] *= 0.5 - 0.5 * math.cos(math.pi * phase)
    buffer[-1] = 0.0

    mean = sum(buffer) / len(buffer)
    buffer = [value - mean for value in buffer]
    buffer[0] = 0.0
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
            print("make_money_count_tick: " + problem, file=sys.stderr)
        return 1
    print("make_money_count_tick: {0:.3f} s, peak {1:.2f} dBFS, checks passed".format(
        len(samples) / SAMPLE_RATE, 20.0 * math.log10(max(abs(value) for value in samples))))
    if arguments.check_only:
        return 0

    export_folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Export")
    path = os.path.normpath(os.path.join(export_folder, OUTPUT_NAME))
    write_wav(samples, path)
    print("make_money_count_tick: wrote " + path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
