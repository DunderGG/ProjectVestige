# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Make S_Feedback_ActionRefused.wav, a low double pulse for blocked actions.

Run this script from the project folder. Use --check-only to validate the
deterministic synthesis without writing the mono 48 kHz, 16-bit PCM export.
"""

import argparse
import math
from pathlib import Path
import struct
import wave


SAMPLE_RATE = 48000
DURATION_SECONDS = 0.26
PEAK_DBFS = -10.0
ATTACK_SECONDS = 0.004
FADE_SECONDS = 0.045
PULSES = ((0.006, 376.0, 0.038, 1.0), (0.074, 282.0, 0.046, 0.88))
OUTPUT_PATH = Path(__file__).resolve().parents[1] / "Export" / "S_Feedback_ActionRefused.wav"


def synthesize():
    samples = [0.0] * round(DURATION_SECONDS * SAMPLE_RATE)
    for start, frequency, decay, gain in PULSES:
        start_index = round(start * SAMPLE_RATE)
        for index in range(start_index, len(samples)):
            seconds = (index - start_index) / SAMPLE_RATE
            phase = math.tau * frequency * seconds
            envelope = (1.0 - math.exp(-seconds / ATTACK_SECONDS)) * math.exp(-seconds / decay)
            # A small overtone defines the onset and decays faster than the body.
            overtone = 0.14 * math.sin(phase * 2.0) * math.exp(-seconds / 0.018)
            samples[index] += gain * envelope * (math.sin(phase) + overtone)

    fade_samples = round(FADE_SECONDS * SAMPLE_RATE)
    for offset in range(fade_samples):
        samples[-1 - offset] *= 0.5 * (1.0 - math.cos(math.pi * offset / fade_samples))

    peak = max(abs(sample) for sample in samples)
    scale = 10.0 ** (PEAK_DBFS / 20.0) / peak
    return [sample * scale for sample in samples]


def check(samples):
    duration = len(samples) / SAMPLE_RATE
    peak = max(abs(sample) for sample in samples)
    peak_dbfs = 20.0 * math.log10(peak) if peak else -math.inf
    if not 0.2 <= duration <= 0.35:
        raise ValueError(f"Expected a short cue, got {duration:.3f} s")
    if abs(peak_dbfs - PEAK_DBFS) > 0.1:
        raise ValueError(f"Unexpected peak of {peak_dbfs:.2f} dBFS")
    if abs(sum(samples) / len(samples)) >= 0.001:
        raise ValueError("DC offset exceeds 0.001")
    if samples[0] != 0.0 or samples[-1] != 0.0:
        raise ValueError("The cue must start and end at silence")
    print(f"make_action_refused: {duration:.3f} s, peak {peak_dbfs:.2f} dBFS, checks passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check-only", action="store_true", help="check the sound and write nothing")
    arguments = parser.parse_args()
    samples = synthesize()
    check(samples)
    if not arguments.check_only:
        frames = struct.pack(f"<{len(samples)}h", *(round(sample * 32767) for sample in samples))
        with wave.open(str(OUTPUT_PATH), "wb") as output:
            output.setparams((1, 2, SAMPLE_RATE, 0, "NONE", "not compressed"))
            output.writeframes(frames)
        print(f"make_action_refused: wrote {OUTPUT_PATH}")


if __name__ == "__main__":
    main()
