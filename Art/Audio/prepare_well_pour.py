# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Prepare the well-fill cue from JohnsonBrandEditing's CC0 Water Pour.

Run with FFmpeg on PATH. Use --check-only to decode and validate the cut
without writing Art/Export/S_Water_FillCan.wav.
"""

import argparse
import math
from pathlib import Path
import struct
import subprocess
import wave


ART_DIRECTORY = Path(__file__).resolve().parents[1]
SOURCE = ART_DIRECTORY / "Audio" / "Sources" / "173930__johnsonbrandediting__water-pour.mp3"
OUTPUT = ART_DIRECTORY / "Export" / "S_Water_FillCan.wav"
SAMPLE_RATE = 48000
DURATION_SECONDS = 2.2
FILTERS = (
    "atrim=start=1.48:end=3.68,asetpts=PTS-STARTPTS,highpass=f=65,volume=12dB,"
    "afade=t=in:st=0:d=0.018,afade=t=out:st=1.48:d=0.72:curve=hsin"
)


def decode():
    return subprocess.run(
        ["ffmpeg", "-hide_banner", "-loglevel", "error", "-i", str(SOURCE), "-map", "0:a:0",
         "-af", FILTERS, "-ac", "1", "-ar", str(SAMPLE_RATE), "-c:a", "pcm_s16le", "-f", "s16le", "pipe:1"],
        check=True, stdout=subprocess.PIPE,
    ).stdout


def validate(pcm):
    samples = [sample / 32768 for (sample,) in struct.iter_unpack("<h", pcm)]
    if len(samples) != round(DURATION_SECONDS * SAMPLE_RATE):
        raise ValueError(f"Expected {DURATION_SECONDS:.2f} s, got {len(samples) / SAMPLE_RATE:.3f} s")
    peak = max(map(abs, samples))
    peak_dbfs = 20 * math.log10(peak) if peak else -math.inf
    if not -12 <= peak_dbfs <= -3:
        raise ValueError(f"Unexpected peak of {peak_dbfs:.2f} dBFS")
    if abs(sum(samples) / len(samples)) >= 0.001:
        raise ValueError("DC offset exceeds 0.001")
    if samples[0] != 0.0 or samples[-1] != 0.0:
        raise ValueError("The cue must start and end at silence")
    print(f"prepare_well_pour: {DURATION_SECONDS:.3f} s, peak {peak_dbfs:.2f} dBFS, checks passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check-only", action="store_true", help="check the cut and write nothing")
    arguments = parser.parse_args()
    pcm = decode()
    validate(pcm)
    if not arguments.check_only:
        with wave.open(str(OUTPUT), "wb") as output:
            output.setparams((1, 2, SAMPLE_RATE, 0, "NONE", "not compressed"))
            output.writeframes(pcm)
        print(f"prepare_well_pour: wrote {OUTPUT}")


if __name__ == "__main__":
    main()
