# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the four menu sounds: navigate, confirm, back and refused.

    python Art/Audio/make_title_menu_sounds.py              writes Art/Export/S_UI_<Name>.wav
    python Art/Audio/make_title_menu_sounds.py --check-only checks the sounds and writes nothing

They are small parts of one old panel: a switch, then soft tones from the title
theme's key. A fixed seed makes every run give the same 48 kHz, 16-bit mono WAVs.
"""

import argparse
import math
from pathlib import Path
import random
import struct
import wave


RATE = 48_000
OUTPUT_FOLDER = Path(__file__).resolve().parents[1] / "Export"


def tone(samples, start, frequency, decay, gain, attack=0.004, colour=0.5):
    """A soft tone whose overtones die faster than its body."""
    first = round(start * RATE)
    for index in range(first, len(samples)):
        seconds = (index - first) / RATE
        phase = math.tau * frequency * seconds
        envelope = (1 - math.exp(-seconds / attack)) * math.exp(-seconds / decay)
        samples[index] += gain * envelope * math.sin(phase + colour * math.exp(-seconds / (decay * 0.4)) * math.sin(phase))


def switch(samples, start, gain, decay, brightness, rng):
    """A dry contact: filtered noise with its lowest part taken away."""
    first = round(start * RATE)
    fast = slow = 0.0
    for index in range(first, len(samples)):
        seconds = (index - first) / RATE
        noise = rng.uniform(-1, 1)
        fast += brightness * (noise - fast)
        slow += 0.05 * (fast - slow)
        samples[index] += gain * (1 - math.exp(-seconds / 0.0006)) * math.exp(-seconds / decay) * (fast - slow)


def navigate(samples, rng):
    switch(samples, 0.001, 1.0, 0.004, 0.30, rng)
    switch(samples, 0.013, 0.45, 0.005, 0.20, rng)
    tone(samples, 0.001, 460, 0.007, 0.35, attack=0.001)


def confirm(samples, rng):
    switch(samples, 0.001, 0.45, 0.004, 0.25, rng)
    tone(samples, 0.002, 587.33, 0.030, 0.75)
    tone(samples, 0.052, 783.99, 0.036, 1.0)


def back(samples, rng):
    switch(samples, 0.001, 0.40, 0.004, 0.20, rng)
    tone(samples, 0.002, 587.33, 0.024, 0.85)
    tone(samples, 0.042, 392.00, 0.032, 1.0)


def refused(samples, rng):
    for start, gain in ((0.001, 1.0), (0.078, 0.85)):
        switch(samples, start, 0.8 * gain, 0.010, 0.08, rng)
        tone(samples, start, 220 * rng.uniform(0.985, 1.0), 0.026, gain, attack=0.003, colour=0.9)


# Name: maker, length in seconds, peak in dBFS, closing fade in seconds, seed.
SOUNDS = {
    "S_UI_Navigate": (navigate, 0.050, -12.0, 0.015, 501),
    "S_UI_Confirm": (confirm, 0.140, -16.0, 0.040, 502),
    "S_UI_Back": (back, 0.120, -17.0, 0.035, 503),
    "S_UI_Refused": (refused, 0.180, -15.0, 0.050, 504),
}


def render(name):
    maker, seconds, peak_dbfs, fade, seed = SOUNDS[name]
    samples = [0.0] * round(seconds * RATE)
    maker(samples, random.Random(seed))
    # Take the offset out under a window, so both ends stay at silence.
    window = [math.sin(math.pi * index / (len(samples) - 1)) ** 2 for index in range(len(samples))]
    fade_frames = round(fade * RATE)
    for offset in range(fade_frames):
        samples[-1 - offset] *= math.sin(math.pi * offset / (2 * fade_frames)) ** 2
    mean = sum(samples) / sum(window)
    samples = [sample - mean * weight for sample, weight in zip(samples, window)]
    scale = 10 ** (peak_dbfs / 20) / max(abs(sample) for sample in samples)
    return [round(sample * scale * 32767) for sample in samples]


def check(name, pcm):
    _, seconds, peak_dbfs, _, _ = SOUNDS[name]
    peak = 20 * math.log10(max(abs(sample) for sample in pcm) / 32767)
    offset = sum(pcm) / len(pcm)
    if len(pcm) != round(seconds * RATE) or abs(peak - peak_dbfs) > 0.1 or peak > -3.0:
        raise ValueError(f"{name}: unexpected length or peak: {len(pcm) / RATE:.3f} s, {peak:.2f} dBFS")
    if abs(offset) > 1 or pcm[0] or pcm[-1]:
        raise ValueError(f"{name}: DC offset {offset:.3f} or an end that isn't silent")
    print(f"{name}: {len(pcm) / RATE:.3f} s, peak {peak:.2f} dBFS, DC {offset:+.3f} LSB, checks passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check-only", action="store_true", help="check the sounds and write nothing")
    arguments = parser.parse_args()
    for name in SOUNDS:
        pcm = render(name)
        check(name, pcm)
        if not arguments.check_only:
            with wave.open(str(OUTPUT_FOLDER / f"{name}.wav"), "wb") as file:
                file.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
                file.writeframes(struct.pack(f"<{len(pcm)}h", *pcm))


if __name__ == "__main__":
    main()
