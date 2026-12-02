# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Regenerate the approved tawny owl calls from the retained CC0 recordings.

Run with FFmpeg on PATH. Use --check-only to render and validate without writing Art/Export.
"""

import argparse
from dataclasses import dataclass
import math
from pathlib import Path
import struct
import subprocess
import wave


ART_DIRECTORY = Path(__file__).resolve().parents[1]
SOURCE_DIRECTORY = ART_DIRECTORY / "Audio" / "Sources"
EXPORT_DIRECTORY = ART_DIRECTORY / "Export"
# Elanor1995, CC0 1.0: https://freesound.org/people/Elanor1995/sounds/688869/
ELANOR = SOURCE_DIRECTORY / "688869__elanor1995__tawny-owl.wav"
# Cinetony, CC0 1.0: https://freesound.org/people/Cinetony/sounds/558214/
CINETONY = SOURCE_DIRECTORY / "558214__cinetony__tawny-owl-call.wav"
SAMPLE_RATE = 48_000
TARGET_ACTIVE_RMS_DBFS = -34.0
MAX_PEAK_DBFS = -3.0
ACTIVE_WINDOW_SAMPLES = SAMPLE_RATE // 5
WINDOW_STEP_SAMPLES = SAMPLE_RATE // 50
FADE_IN_SECONDS = 0.045
FADE_OUT_SECONDS = 0.20


@dataclass(frozen=True)
class Cut:
    name: str
    source: Path
    start: float
    end: float


# Keep the four prominent tonal phrases, preserving a short lead-in and the
# decay after each. The low-frequency bursts between them are separate events.
CUTS = (
    Cut("S_Ambience_Owl_01", ELANOR, 2.32, 3.78),
    Cut("S_Ambience_Owl_02", ELANOR, 7.40, 9.08),
    Cut("S_Ambience_Owl_03", ELANOR, 14.24, 15.91),
    Cut("S_Ambience_Owl_04", ELANOR, 19.82, 21.42),
    Cut("S_Ambience_Owl_05", CINETONY, 0.93, 1.94),
)


def decode(source):
    """Return mono floating-point samples with sub-bass rumble reduced."""
    data = subprocess.run(
        [
            "ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin",
            "-i", str(source), "-map", "0:a:0",
            "-af", "pan=mono|c0=0.5*c0+0.5*c1,highpass=f=85",
            "-ar", str(SAMPLE_RATE), "-f", "f32le", "pipe:1",
        ],
        capture_output=True,
        check=True,
    ).stdout
    return [sample for (sample,) in struct.iter_unpack("<f", data)]


def dbfs(amplitude):
    return 20 * math.log10(amplitude)


def rms(samples):
    return math.sqrt(sum(sample * sample for sample in samples) / len(samples))


def active_rms(samples):
    """Measure the strongest 200 ms, omitting variability from long gaps."""
    return max(
        rms(samples[start:start + ACTIVE_WINDOW_SAMPLES])
        for start in range(0, len(samples) - ACTIVE_WINDOW_SAMPLES + 1, WINDOW_STEP_SAMPLES)
    )


def make_take(cut, source):
    start = round(cut.start * SAMPLE_RATE)
    end = round(cut.end * SAMPLE_RATE)
    if not 0 <= start < end <= len(source):
        raise ValueError(f"{cut.name}: cut extends outside the source")

    frames = source[start:end]
    fade_in = round(FADE_IN_SECONDS * SAMPLE_RATE)
    fade_out = round(FADE_OUT_SECONDS * SAMPLE_RATE)
    for frame in range(fade_in):
        frames[frame] *= math.sin(math.pi / 2 * frame / (fade_in - 1))
    for frame in range(fade_out):
        frames[-1 - frame] *= math.sin(math.pi / 2 * frame / (fade_out - 1))

    original_active_dbfs = dbfs(active_rms(frames))
    gain_db = TARGET_ACTIVE_RMS_DBFS - original_active_dbfs
    gain = 10 ** (gain_db / 20)
    adjusted = [round(sample * gain * 32_768) for sample in frames]
    peak_dbfs = dbfs(max(map(abs, adjusted)) / 32_768)
    if peak_dbfs > MAX_PEAK_DBFS:
        raise ValueError(f"{cut.name}: peak {peak_dbfs:.2f} dBFS exceeds ceiling")
    if abs(sum(adjusted) / len(adjusted) / 32_768) > 0.001:
        raise ValueError(f"{cut.name}: DC offset exceeds 0.001")
    if adjusted[0] != 0 or adjusted[-1] != 0:
        raise ValueError(f"{cut.name}: start and end must be silent")

    rendered_active_dbfs = dbfs(active_rms(adjusted) / 32_768)
    if abs(rendered_active_dbfs - TARGET_ACTIVE_RMS_DBFS) > 0.1:
        raise ValueError(f"{cut.name}: active level missed its target")

    print(
        f"{cut.name}: source {cut.start:.2f}–{cut.end:.2f} s, "
        f"{len(adjusted) / SAMPLE_RATE:.2f} s, gain {gain_db:+.2f} dB, "
        f"active RMS {rendered_active_dbfs:.2f} dBFS, "
        f"whole-clip RMS {dbfs(rms(adjusted) / 32_768):.2f} dBFS, peak {peak_dbfs:.2f} dBFS"
    )
    return struct.pack(f"<{len(adjusted)}h", *adjusted)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-only", action="store_true", help="render without writing WAVs")
    arguments = parser.parse_args()
    sources = {path: decode(path) for path in (ELANOR, CINETONY)}
    for cut in CUTS:
        pcm = make_take(cut, sources[cut.source])
        if not arguments.check_only:
            with wave.open(str(EXPORT_DIRECTORY / f"{cut.name}.wav"), "wb") as target:
                target.setparams((1, 2, SAMPLE_RATE, 0, "NONE", "not compressed"))
                target.writeframes(pcm)


if __name__ == "__main__":
    main()
