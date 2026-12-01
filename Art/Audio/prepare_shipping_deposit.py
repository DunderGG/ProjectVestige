# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Prepare the shipping-bin cue from Breviceps's CC0 Wooden Thud (Mono).

Run with FFmpeg on PATH. Use --check-only to prepare and validate the audio
without writing Art/Export/S_Shipping_Deposit.wav.
"""

import argparse
import math
from pathlib import Path
import struct
import subprocess
import wave


ART_DIRECTORY = Path(__file__).resolve().parents[1]
SOURCE = ART_DIRECTORY / "Audio" / "Sources" / "449955__breviceps__wooden-thud-mono.wav"
OUTPUT = ART_DIRECTORY / "Export" / "S_Shipping_Deposit.wav"
SAMPLE_RATE = 48000
DURATION_SECONDS = 0.448
FILTERS = (
    "atrim=start=0.052,asetpts=PTS-STARTPTS,highpass=f=70,volume=-12dB,"
    "aresample=48000,afade=t=in:d=0.010,afade=t=out:st=0.398:d=0.050:curve=hsin"
)


def prepare_pcm():
    return subprocess.run(
        ["ffmpeg", "-hide_banner", "-loglevel", "error", "-i", str(SOURCE), "-map", "0:a:0",
         "-af", FILTERS, "-ac", "1", "-ar", str(SAMPLE_RATE), "-c:a", "pcm_s16le", "-f", "s16le", "pipe:1"],
        check=True, stdout=subprocess.PIPE,
    ).stdout


def validate(pcm):
    samples = [sample / 32768 for (sample,) in struct.iter_unpack("<h", pcm)]
    if len(samples) != round(DURATION_SECONDS * SAMPLE_RATE):
        raise ValueError(f"Expected {DURATION_SECONDS:.3f} s, got {len(samples) / SAMPLE_RATE:.3f} s")
    peak = max(map(abs, samples))
    peak_dbfs = 20 * math.log10(peak) if peak else -math.inf
    if not -14 <= peak_dbfs <= -8:
        raise ValueError(f"Unexpected peak of {peak_dbfs:.2f} dBFS")
    if abs(sum(samples) / len(samples)) >= 0.001:
        raise ValueError("DC offset exceeds 0.001")
    if samples[0] != 0.0 or samples[-1] != 0.0:
        raise ValueError("The cue must start and end at silence")
    print(f"prepare_shipping_deposit: {DURATION_SECONDS:.3f} s, peak {peak_dbfs:.2f} dBFS, checks passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check-only", action="store_true", help="check the cut and write nothing")
    arguments = parser.parse_args()
    pcm = prepare_pcm()
    validate(pcm)
    if not arguments.check_only:
        with wave.open(str(OUTPUT), "wb") as output:
            output.setparams((1, 2, SAMPLE_RATE, 0, "NONE", "not compressed"))
            output.writeframes(pcm)
        print(f"prepare_shipping_deposit: wrote {OUTPUT}")


if __name__ == "__main__":
    main()
