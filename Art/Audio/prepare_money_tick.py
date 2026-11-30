# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Cut the payout count's coin ticks from syncopika's CC0 coin recording.

    python Art/Audio/prepare_money_tick.py              writes the WAVs to Art/Export
    python Art/Audio/prepare_money_tick.py --check-only builds the takes in memory, checks them and writes nothing

Uses only Python's standard library. The source, Art/Audio/Sources/coinsounds011015.wav ("coin sounds" by syncopika,
OpenGameArt, CC0), is twenty seconds of real coins clinking, recorded by its author. Four single clinks are cut from
it with their ring: each is one that the recording lets ring out before the next coin sounds, quiet before its onset,
and its take runs until the ring has fallen into the recording's noise floor, 43 to 46 dB under the onset, and on into
that floor, 265 to 400 ms after the onset, with a 150 ms fade over the end. A take is at most 420 ms, 445 ms at the
MetaSound's lowest pitch (-1 semitone), so at the payout's 60 ms minimum interval up to eight takes sound at once; the
newest is always the loudest, since the older ones are already in their ring or their quiet tail, so overlapping ticks
pile up into a shower of coins rather than a wash. Each take is high-passed at 400 Hz (the recording's handling
rumble; the clink's energy is at 5 to 15 kHz), resampled from 44.1 to 48 kHz with a windowed sinc (linear
interpolation would fold images of the 9 kHz ring back under 24 kHz), faded and set to the same RMS over its first
20 ms (the clinks' peaks differ more than their loudness does), with a ceiling on the peak. Outputs are mono 48 kHz,
16-bit PCM. Edit the
regions or processing here, then rerun.
"""

import argparse
import math
import os
import struct
import sys
import wave

SAMPLE_RATE = 48000
SOURCE = "coinsounds011015.wav"
# Each take: (output name, onset in the source in seconds, length after the onset in seconds). The onsets are the
# clinks' first transients; each ring falls into the noise floor 150 to 250 ms after its onset, and each length ends the
# take before the next coin of the recording that is louder than a faint tap: the first one 25 ms before a coin, the
# fourth one past a tap 25 dB under its onset, 157 ms after it. (The recording holds a near copy of the second clink at
# 10.157 s, which is not used, so no two takes are the same.) The rings: near 9.3 and 10.1 kHz in the first, 9.5 kHz in
# the second, 9.3 and 15.4 kHz in the third, 11.5 kHz in the fourth.
TAKES = (
	("S_Money_CountTick_01.wav", 0.9015, 0.265),
	("S_Money_CountTick_02.wav", 8.8677, 0.390),
	("S_Money_CountTick_03.wav", 2.7177, 0.400),
	("S_Money_CountTick_04.wav", 18.6816, 0.400),
)
PRE_ROLL_SECONDS = 0.0015
FADE_IN_SECONDS = 0.0008
FADE_OUT_SECONDS = 0.150
HIGH_PASS_HZ = 400.0
# Each take's RMS over its first 20 ms, and the most its peak may reach. The morning bell it plays with
# (S_Morning_Slept, through the same class) peaks at -4.5 dBFS with an RMS of -18.8 dBFS, so the ticks stay under it:
# their peaks at -9.7 to -17.4 dBFS, their RMS about 9 dB under the bell's. The
# bell has almost nothing above 2 kHz, where the clinks' energy is, so they are heard through it, not over it.
TARGET_RMS_DBFS = -28.0
RMS_SECONDS = 0.020
RMS_TOLERANCE_DB = 0.15
MAX_PEAK_DBFS = -8.0
# At most 420 ms: eight 60 ms tick intervals hold a take even at -1 semitone, so no more than eight sound at once.
MIN_SECONDS = 0.250
MAX_SECONDS = 0.420
MAX_DC_OFFSET = 0.002
MAX_EDGE_SAMPLE = 0.002
SINC_HALF_WIDTH = 32


def read_mono(path):
	with wave.open(path, "rb") as source:
		if source.getsampwidth() != 2 or source.getcomptype() != "NONE":
			raise ValueError("expected uncompressed 16-bit PCM: " + path)
		rate = source.getframerate()
		channels = source.getnchannels()
		data = source.readframes(source.getnframes())
	values = struct.unpack("<" + "h" * (len(data) // 2), data)
	mono = [sum(values[i:i + channels]) / (channels * 32768.0) for i in range(0, len(values), channels)]
	return rate, mono


def high_pass(samples, rate, cutoff):
	"""A second-order Butterworth high pass (the RBJ cookbook biquad, Q 0.7071)."""
	omega = 2.0 * math.pi * cutoff / rate
	alpha = math.sin(omega) / (2.0 * math.sqrt(0.5))
	cosine = math.cos(omega)
	a0 = 1.0 + alpha
	b0 = (1.0 + cosine) / 2.0 / a0
	b1 = -(1.0 + cosine) / a0
	b2 = b0
	a1 = -2.0 * cosine / a0
	a2 = (1.0 - alpha) / a0
	output = []
	x1 = x2 = y1 = y2 = 0.0
	for x in samples:
		y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
		output.append(y)
		x2, x1, y2, y1 = x1, x, y1, y
	return output


def sinc_resample(samples, source_rate, start_seconds, length_seconds):
	"""Reads length_seconds of samples from start_seconds at SAMPLE_RATE, with a Blackman-windowed sinc."""
	count = round(length_seconds * SAMPLE_RATE)
	cutoff = min(1.0, SAMPLE_RATE / source_rate)
	output = []
	for index in range(count):
		position = (start_seconds + index / SAMPLE_RATE) * source_rate
		centre = int(math.floor(position))
		total = 0.0
		for tap in range(centre - SINC_HALF_WIDTH + 1, centre + SINC_HALF_WIDTH + 1):
			if tap < 0 or tap >= len(samples):
				continue
			distance = position - tap
			argument = math.pi * distance * cutoff
			kernel = cutoff if argument == 0.0 else cutoff * math.sin(argument) / argument
			phase = (distance + SINC_HALF_WIDTH) / (2.0 * SINC_HALF_WIDTH)
			window = 0.42 - 0.5 * math.cos(2.0 * math.pi * phase) + 0.08 * math.cos(4.0 * math.pi * phase)
			total += samples[tap] * kernel * window
		output.append(total)
	return output


def fade(samples):
	result = samples[:]
	in_count = max(1, int(FADE_IN_SECONDS * SAMPLE_RATE))
	out_count = int(FADE_OUT_SECONDS * SAMPLE_RATE)
	for index in range(in_count):
		result[index] *= 0.5 - 0.5 * math.cos(math.pi * index / in_count)
	for index in range(out_count):
		result[-out_count + index] *= 0.5 + 0.5 * math.cos(math.pi * index / out_count)
	result[0] = 0.0
	result[-1] = 0.0
	return result


def remove_dc(samples):
	mean = sum(samples) / len(samples)
	return [value - mean for value in samples]


def onset_rms(samples):
	window = samples[:round(RMS_SECONDS * SAMPLE_RATE)]
	return math.sqrt(sum(value * value for value in window) / len(window))


def set_level(samples):
	rms = onset_rms(samples)
	if rms == 0.0:
		raise ValueError("source region is silent")
	scale = 10.0 ** (TARGET_RMS_DBFS / 20.0) / rms
	return [value * scale for value in samples]


def decibels(value):
	return 20.0 * math.log10(value) if value else -math.inf


def check(name, samples):
	problems = []
	seconds = len(samples) / SAMPLE_RATE
	if not MIN_SECONDS <= seconds <= MAX_SECONDS:
		problems.append("duration {0:.3f}s outside {1:.3f} to {2:.3f}s".format(seconds, MIN_SECONDS, MAX_SECONDS))
	rms_db = decibels(onset_rms(samples))
	if abs(rms_db - TARGET_RMS_DBFS) > RMS_TOLERANCE_DB:
		problems.append("RMS {0:.2f} dBFS differs from target {1:.1f} dBFS".format(rms_db, TARGET_RMS_DBFS))
	peak_db = decibels(max(abs(value) for value in samples))
	if peak_db > MAX_PEAK_DBFS:
		problems.append("peak {0:.2f} dBFS over {1:.1f} dBFS".format(peak_db, MAX_PEAK_DBFS))
	if abs(sum(samples) / len(samples)) > MAX_DC_OFFSET:
		problems.append("DC offset exceeds limit")
	if abs(samples[0]) > MAX_EDGE_SAMPLE or abs(samples[-1]) > MAX_EDGE_SAMPLE:
		problems.append("clip edge may click")
	return [name + ": " + problem for problem in problems]


def write_wav(path, samples):
	pcm = b"".join(struct.pack("<h", max(-32768, min(32767, round(value * 32767.0)))) for value in samples)
	with wave.open(path, "wb") as output:
		output.setnchannels(1)
		output.setsampwidth(2)
		output.setframerate(SAMPLE_RATE)
		output.writeframes(pcm)


def build_takes(source_folder):
	rate, source = read_mono(os.path.join(source_folder, SOURCE))
	takes = []
	for name, onset, length in TAKES:
		start = onset - PRE_ROLL_SECONDS
		# Filter a stretch before the take too, so the filter has settled when the take starts.
		lead = 0.02
		first = max(0, int((start - lead) * rate))
		last = min(len(source), int((start + PRE_ROLL_SECONDS + length) * rate) + SINC_HALF_WIDTH + 1)
		region = high_pass(source[first:last], rate, HIGH_PASS_HZ)
		segment = sinc_resample(region, rate, start - first / rate, PRE_ROLL_SECONDS + length)
		takes.append((name, set_level(fade(remove_dc(segment)))))
	return takes


def main():
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument("--check-only", action="store_true", help="check outputs without writing")
	args = parser.parse_args()
	root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
	source_folder = os.path.join(root, "Art", "Audio", "Sources")
	export_folder = os.path.join(root, "Art", "Export")
	try:
		takes = build_takes(source_folder)
	except (OSError, ValueError, wave.Error) as error:
		print("prepare_money_tick: " + str(error), file=sys.stderr)
		return 1
	problems = []
	for name, samples in takes:
		problems.extend(check(name, samples))
	if problems:
		for problem in problems:
			print("prepare_money_tick: " + problem, file=sys.stderr)
		return 1
	for name, samples in takes:
		print("prepare_money_tick: {0}: {1:.3f}s, mono, {2} Hz, peak {3:.2f} dBFS, RMS {4:.2f} dBFS over 20 ms".format(
			name, len(samples) / SAMPLE_RATE, SAMPLE_RATE, decibels(max(abs(value) for value in samples)),
			decibels(onset_rms(samples))))
	if args.check_only:
		return 0
	for name, samples in takes:
		write_wav(os.path.join(export_folder, name), samples)
		print("prepare_money_tick: wrote " + os.path.join(export_folder, name))
	return 0


if __name__ == "__main__":
	sys.exit(main())
