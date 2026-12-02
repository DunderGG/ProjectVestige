# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Regenerate the approved daytime farm ambience takes from the retained CC0 recordings.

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
WIND_SOURCE = SOURCE_DIRECTORY / "751473__borgory__soft-wind-in-the-trees-leaves-rustle.wav"
ROBIN_SOURCE = SOURCE_DIRECTORY / "418425__naturenotesuk__robin-singing.wav"
SAMPLE_RATE = 48000


@dataclass(frozen=True)
class Take:
    name: str
    start: float
    duration: float
    fade_in: float
    fade_out_start: float
    fade_out: float
    gain_db: float


WIND_TAKES = (
    Take("S_Ambience_Wind_01", 1.0, 9.0, 2.2, 6.4, 2.6, 7.5),
    Take("S_Ambience_Wind_02", 77.0, 9.4, 2.0, 6.2, 3.2, 0.0),
    Take("S_Ambience_Wind_03", 100.3, 10.8, 2.1, 7.6, 3.2, 2.5),
)
ROBIN_TAKES = (
    Take("S_Ambience_Robin_01", 5.37, 3.35, 0.18, 3.12, 0.23, -8.5),
    Take("S_Ambience_Robin_02", 16.92, 2.78, 0.16, 2.2, 0.58, -6.0),
    Take("S_Ambience_Robin_03", 30.93, 2.44, 0.16, 2.12, 0.32, -7.4),
    Take("S_Ambience_Robin_04", 0.32, 2.80, 0.15, 2.26, 0.54, -6.1),
    Take("S_Ambience_Robin_05", 10.00, 2.24, 0.15, 1.82, 0.42, -5.8),
    Take("S_Ambience_Robin_06", 22.05, 2.68, 0.15, 2.20, 0.48, -6.5),
    Take("S_Ambience_Robin_07", 27.10, 3.04, 0.15, 2.62, 0.42, -5.4),
)


def prepare_pcm(source, take, eq, channels):
    filters = (
        f"{eq},afade=in:d={take.fade_in}:curve=qsin,"
        f"afade=out:st={take.fade_out_start}:d={take.fade_out}:curve=qsin,volume={take.gain_db}dB"
    )
    return subprocess.run(
        [
            "ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin",
            "-ss", str(take.start), "-t", str(take.duration), "-i", str(source),
            "-af", filters, "-ar", str(SAMPLE_RATE), "-ac", str(channels), "-c:a", "pcm_s16le", "-f", "s16le", "pipe:1",
        ],
        check=True, stdout=subprocess.PIPE,
    ).stdout


def validate(take, pcm, channels):
    samples = [sample for (sample,) in struct.iter_unpack("<h", pcm)]
    expected = round(take.duration * SAMPLE_RATE) * channels
    if len(samples) != expected:
        raise ValueError(f"{take.name}: expected {expected} samples, got {len(samples)}")
    peak = max(map(abs, samples)) / 32768
    if not 0 < peak <= 10 ** (-3 / 20):
        raise ValueError(f"{take.name}: silent or above -3 dBFS")
    for channel in range(channels):
        track = samples[channel::channels]
        if abs(sum(track) / len(track) / 32768) > 0.001:
            raise ValueError(f"{take.name}: channel {channel + 1} DC offset exceeds 0.001")
        if max(abs(track[0]), abs(track[-1])) > 1:
            raise ValueError(f"{take.name}: channel {channel + 1} does not start and end at silence")
    rms = math.sqrt(sum(sample * sample for sample in samples) / len(samples)) / 32768
    print(
        f"{take.name}: {take.duration:.2f} s, {channels} channel(s), "
        f"peak {20 * math.log10(peak):.2f} dBFS, RMS {20 * math.log10(rms):.2f} dBFS"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check-only", action="store_true", help="render and check the takes without writing exports")
    arguments = parser.parse_args()
    pools = (
        (WIND_SOURCE, WIND_TAKES, "highpass=f=105", 2),
        (ROBIN_SOURCE, ROBIN_TAKES, "highpass=f=1250,lowpass=f=7600", 1),
    )
    for source, takes, eq, channels in pools:
        for take in takes:
            pcm = prepare_pcm(source, take, eq, channels)
            validate(take, pcm, channels)
            if not arguments.check_only:
                with wave.open(str(EXPORT_DIRECTORY / (take.name + ".wav")), "wb") as target:
                    target.setparams((channels, 2, SAMPLE_RATE, 0, "NONE", "not compressed"))
                    target.writeframes(pcm)


if __name__ == "__main__":
    main()
