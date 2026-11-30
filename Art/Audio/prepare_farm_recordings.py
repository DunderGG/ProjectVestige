# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Prepare recorded farm action sounds from the retained CC0 source files.

    python Art/Audio/prepare_farm_recordings.py              writes the WAVs to Art/Export
    python Art/Audio/prepare_farm_recordings.py --check-only checks the WAVs and writes nothing

Uses only Python's standard library. The four till regions and the quieter planting transient are separate cuts
from the shovel recording. The water takes are five short cuts from the watering recording, and the harvest
recording is level-adjusted. The watering MP3 is retained alongside its decoded 48 kHz PCM WAV because Python's
standard library cannot decode MP3; it was decoded with ffmpeg to 48 kHz, 16-bit PCM and retained as an input. Edit
the source regions or processing here, then rerun. Outputs are mono
48 kHz, 16-bit PCM.
"""

import argparse
import math
import os
import struct
import sys
import wave

SAMPLE_RATE = 48000
TARGET_PEAK_DBFS = -9.0
PEAK_TOLERANCE_DB = 0.15
MAX_DC_OFFSET = 0.002
MAX_EDGE_SAMPLE = 0.002
TILL_SOURCE = "353907__dr19__shovel_dirt.wav"
HARVEST_SOURCE = "387083__jofae__pull-plant.wav"
WATER_SOURCE = "371712__iamgiorgio__f1_watering_decoded.wav"
TILL_REGIONS = ((0.12, 0.78), (3.00, 3.72), (4.70, 5.48), (6.68, 7.38))
TILL_NAMES = tuple("S_Farm_Till_{0:02d}.wav".format(index) for index in range(1, 5))
PLANT_NAME = "S_Farm_Plant.wav"
PLANT_REGION = (0.800, 0.960)
PLANT_PEAK_DBFS = -15.0
PLANT_FILTER_LEAD_SECONDS = 0.010
PLANT_HIGH_PASS_HZ = 180.0
PLANT_LOW_PASS_HZ = 4200.0
WATER_REGIONS = ((0.16, 0.88), (1.02, 1.82), (2.00, 2.72), (2.88, 3.68), (3.82, 4.58))
WATER_NAMES = tuple("S_Farm_Water_{0:02d}.wav".format(index) for index in range(1, 6))
HARVEST_NAME = "S_Farm_Harvest.wav"
WATER_PEAK_DBFS = -12.0


def read_mono(path):
	with wave.open(path, "rb") as source:
		if source.getsampwidth() != 2 or source.getcomptype() != "NONE":
			raise ValueError("expected uncompressed 16-bit PCM: " + path)
		rate = source.getframerate()
		channels = source.getnchannels()
		frames = source.getnframes()
		data = source.readframes(frames)
		values = struct.unpack("<" + "h" * (len(data) // 2), data)
	mono = [sum(values[i:i + channels]) / (channels * 32768.0)
		for i in range(0, len(values), channels)]
	return rate, mono


def resample(samples, source_rate, target_rate):
	if source_rate == target_rate:
		return samples[:]
	output_count = round(len(samples) * target_rate / source_rate)
	output = []
	for index in range(output_count):
		position = index * source_rate / target_rate
		left = min(int(position), len(samples) - 1)
		right = min(left + 1, len(samples) - 1)
		fraction = position - left
		output.append(samples[left] * (1.0 - fraction) + samples[right] * fraction)
	return output


def fade(samples, fade_in_seconds, fade_out_seconds):
	result = samples[:]
	in_count = min(int(fade_in_seconds * SAMPLE_RATE), len(result) // 2)
	out_count = min(int(fade_out_seconds * SAMPLE_RATE), len(result) // 2)
	for index in range(in_count):
		result[index] *= 0.5 - 0.5 * math.cos(math.pi * index / in_count)
	for index in range(out_count):
		result[-out_count + index] *= 0.5 + 0.5 * math.cos(math.pi * index / out_count)
	result[0] = 0.0
	result[-1] = 0.0
	return result


def low_pass(samples, cutoff_hz):
	"""Smooth a signal with a one-pole filter."""
	retained = math.exp(-2.0 * math.pi * cutoff_hz / SAMPLE_RATE)
	current = 0.0
	output = []
	for sample in samples:
		current = retained * current + (1.0 - retained) * sample
		output.append(current)
	return output


def build_plant_clip(source):
	# Use the softer settling sound just after the first till take. Include a short lead
	# for the filters to settle, then remove low handling rumble and soften the transient.
	start, end = (round(seconds * SAMPLE_RATE) for seconds in PLANT_REGION)
	lead = round(PLANT_FILTER_LEAD_SECONDS * SAMPLE_RATE)
	region = source[start - lead:end]
	low = low_pass(region, PLANT_HIGH_PASS_HZ)
	high_passed = [sample - low_sample for sample, low_sample in zip(region, low)]
	segment = low_pass(high_passed, PLANT_LOW_PASS_HZ)[lead:]
	mean = sum(segment) / len(segment)
	centered = [sample - mean for sample in segment]
	return set_peak(fade(centered, 0.004, 0.045), PLANT_PEAK_DBFS)


def set_peak(samples, target_dbfs=TARGET_PEAK_DBFS):
	peak = max(abs(value) for value in samples)
	if peak == 0.0:
		raise ValueError("source region is silent")
	scale = 10.0 ** (target_dbfs / 20.0) / peak
	return [value * scale for value in samples]


def check(name, samples, low_seconds, high_seconds, target_dbfs=TARGET_PEAK_DBFS):
	problems = []
	seconds = len(samples) / SAMPLE_RATE
	if not low_seconds <= seconds <= high_seconds:
		problems.append("duration {0:.3f}s outside {1:.2f} to {2:.2f}s".format(
			seconds, low_seconds, high_seconds))
	peak = max(abs(value) for value in samples)
	peak_db = 20.0 * math.log10(peak) if peak else -math.inf
	if abs(peak_db - target_dbfs) > PEAK_TOLERANCE_DB:
		problems.append("peak {0:.2f} dBFS differs from target {1:.1f} dBFS".format(
			peak_db, target_dbfs))
	if abs(sum(samples) / len(samples)) > MAX_DC_OFFSET:
		problems.append("DC offset exceeds limit")
	if abs(samples[0]) > MAX_EDGE_SAMPLE or abs(samples[-1]) > MAX_EDGE_SAMPLE:
		problems.append("clip edge may click")
	if problems:
		return [name + ": " + problem for problem in problems]
	return []


def write_wav(path, samples):
	pcm = b"".join(struct.pack("<h", max(-32768, min(32767, round(value * 32767.0))))
		for value in samples)
	with wave.open(path, "wb") as output:
		output.setnchannels(1)
		output.setsampwidth(2)
		output.setframerate(SAMPLE_RATE)
		output.writeframes(pcm)


def build_clips(source_folder):
	till_rate, till_source = read_mono(os.path.join(source_folder, TILL_SOURCE))
	harvest_rate, harvest_source = read_mono(os.path.join(source_folder, HARVEST_SOURCE))
	water_rate, water_source = read_mono(os.path.join(source_folder, WATER_SOURCE))
	till_source = resample(till_source, till_rate, SAMPLE_RATE)
	harvest_source = resample(harvest_source, harvest_rate, SAMPLE_RATE)
	water_source = resample(water_source, water_rate, SAMPLE_RATE)
	clips = []
	for name, (start, end) in zip(TILL_NAMES, TILL_REGIONS):
		segment = till_source[round(start * SAMPLE_RATE):round(end * SAMPLE_RATE)]
		segment = set_peak(fade(segment, 0.006, 0.055))
		clips.append((name, segment, 0.45, 0.85, TARGET_PEAK_DBFS))
	clips.append((PLANT_NAME, build_plant_clip(till_source), 0.12, 0.20, PLANT_PEAK_DBFS))
	harvest = set_peak(fade(harvest_source, 0.004, 0.035))
	clips.append((HARVEST_NAME, harvest, 0.30, 0.60, TARGET_PEAK_DBFS))
	for name, (start, end) in zip(WATER_NAMES, WATER_REGIONS):
		segment = water_source[round(start * SAMPLE_RATE):round(end * SAMPLE_RATE)]
		segment = set_peak(fade(segment, 0.008, 0.060), WATER_PEAK_DBFS)
		clips.append((name, segment, 0.55, 0.90, WATER_PEAK_DBFS))
	return clips


def main():
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument("--check-only", action="store_true", help="check outputs without writing")
	args = parser.parse_args()
	root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
	source_folder = os.path.join(root, "Art", "Audio", "Sources")
	export_folder = os.path.join(root, "Art", "Export")
	try:
		clips = build_clips(source_folder)
	except (OSError, ValueError, wave.Error) as error:
		print("prepare_farm_recordings: " + str(error), file=sys.stderr)
		return 1
	problems = []
	for name, samples, low, high, target_dbfs in clips:
		problems.extend(check(name, samples, low, high, target_dbfs))
	if problems:
		for problem in problems:
			print("prepare_farm_recordings: " + problem, file=sys.stderr)
		return 1
	for name, samples, _, _, _ in clips:
		print("prepare_farm_recordings: {0}: {1:.3f}s, mono, {2} Hz, peak {3:.2f} dBFS".format(
			name, len(samples) / SAMPLE_RATE, SAMPLE_RATE,
			20.0 * math.log10(max(abs(value) for value in samples))))
	if args.check_only:
		return 0
	for name, samples, _, _, _ in clips:
		write_wav(os.path.join(export_folder, name), samples)
		print("prepare_farm_recordings: wrote " + os.path.join(export_folder, name))
	return 0


if __name__ == "__main__":
	sys.exit(main())
