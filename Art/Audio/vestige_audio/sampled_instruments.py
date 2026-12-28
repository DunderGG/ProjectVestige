# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Play a written score on recordings of real instruments.

The recordings are single notes from two CC0 sample libraries by Versilian Studios, VCSL and VSCO 2 Community
Edition. samples.json lists each note: the pitch it sounds at, how far it is out of tune, and the SHA-256 of
its file at a fixed commit of the library. A note is downloaded the first time a score needs it, checked
against its SHA-256 and kept in Saved/AudioSamples/, which Git ignores. The Git history holds only the
finished music, because the notes for one piece are well over 100 MB.

Needs Python 3.9 or later with numpy and scipy. Only the imports from the standard library run without them.
"""

import argparse
import functools
import hashlib
import json
import math
from pathlib import Path
import sys
import urllib.parse
import urllib.request
import wave

import numpy as np
from scipy.signal import butter, fftconvolve, sosfilt

RATE = 48_000
REPOSITORY = Path(__file__).resolve().parents[3]
CACHE_FOLDER = REPOSITORY / "Saved" / "AudioSamples"
EXPORT_FOLDER = REPOSITORY / "Art" / "Export"
CATALOGUE = json.loads(Path(__file__).with_name("samples.json").read_text(encoding="utf-8"))

# Instruments that hold a note for as long as they are bowed or blown. The others ring and die away.
HELD_INSTRUMENTS = frozenset(("cellos", "violas", "violins", "double_bass", "clarinet"))
# A recording is never moved further than this from its own pitch, or it stops sounding like the instrument.
MAX_PITCH_SHIFT = 3
# A note of strength 1 has this RMS over its loudness window (seconds from its start).
NOTE_RMS = 0.1
HELD_LOUDNESS_WINDOW = (1.0, 3.0)
# A held note with less than this inside the window is measured as if it were played longer.
SHORTEST_HELD_MEASURE_SECONDS = 0.5
RINGING_LOUDNESS_WINDOW = (0.02, 0.8)
# A recording starts where it first passes this share of its peak, less a short lead.
ONSET_SHARE = 0.04
ONSET_LEAD_SECONDS = 0.004
# A held note longer than its recording repeats the part between its swell and its end, crossfaded.
HELD_SKIP_SECONDS = 1.2
HELD_CROSSFADE_SECONDS = 0.8
# How far a player lands from the exact pitch, at most.
TUNING_SPREAD_CENTS = 2.0

ROOM_SECONDS = 2.2
ROOM_FIRST_ECHO_SECONDS = 0.018
ROOM_BAND_HZ = (180, 5200)
ROOM_SEED = 3
# Decays by 60 dB over the room's length.
ROOM_DECAY = 6.9
MAX_PEAK_DBFS = -3.0


def _file_of(library, sample):
	"""The recording's path, downloaded once and checked."""
	path = CACHE_FOLDER / library / sample["file"]
	if path.is_file():
		data = path.read_bytes()
	else:
		url = CATALOGUE["libraries"][library]["url"] + urllib.parse.quote(sample["file"])
		print(f"downloading {sample['file']}")
		with urllib.request.urlopen(url, timeout=60) as response:
			data = response.read()
	if hashlib.sha256(data).hexdigest() != sample["sha256"]:
		raise ValueError(f"{path} isn't the recording samples.json names. Delete it to download it again.")
	if not path.is_file():
		path.parent.mkdir(parents=True, exist_ok=True)
		path.write_bytes(data)
	return path


@functools.lru_cache(maxsize=None)
def _recording(library, file, sha256):
	"""The recording as stereo floats from its onset, and its sample rate."""
	path = _file_of(library, {"file": file, "sha256": sha256})
	with wave.open(str(path), "rb") as source:
		channels, width, rate, frames = source.getparams()[:4]
		data = source.readframes(frames)
	if width == 3:
		padded = np.zeros((len(data) // 3, 4), np.uint8)
		padded[:, 1:] = np.frombuffer(data, np.uint8).reshape(-1, 3)
		samples = padded.view("<i4").reshape(-1, channels) / 2 ** 31
	elif width == 2:
		samples = np.frombuffer(data, "<i2").reshape(-1, channels) / 2 ** 15
	else:
		raise ValueError(f"{path} has {8 * width}-bit samples; only 16 and 24 are read")
	if channels == 1:
		samples = np.repeat(samples, 2, axis=1)
	level = np.abs(samples).max(axis=1)
	onset = int(np.argmax(level > ONSET_SHARE * level.max())) - int(ONSET_LEAD_SECONDS * rate)
	return samples[max(0, onset):].astype(np.float32), rate


def _hold(samples, rate, frames):
	"""Lengthen a held note by repeating its steady middle."""
	first, last = int(HELD_SKIP_SECONDS * rate), len(samples) - int(HELD_SKIP_SECONDS * rate)
	overlap = int(HELD_CROSSFADE_SECONDS * rate)
	rise = np.linspace(0, 1, overlap)[:, None]
	held, middle = samples[:last], samples[first:last]
	while len(held) < frames:
		joint = held[-overlap:] * np.sqrt(1 - rise) + middle[:overlap] * np.sqrt(rise)
		held = np.concatenate([held[:-overlap], joint, middle[overlap:]])
	return held


def play(instrument, pitch, seconds, strength, rng, attack=0.0, release=0.35):
	"""One note as stereo samples. Pitch is a MIDI note number, strength is about 0 to 1."""
	entry = CATALOGUE["instruments"][instrument]
	nearest = min(entry["samples"], key=lambda sample: abs(sample["pitch"] - pitch))
	if abs(nearest["pitch"] - pitch) > MAX_PITCH_SHIFT:
		raise ValueError(f"{instrument} has no recording near MIDI note {pitch}")
	samples, rate = _recording(entry["library"], nearest["file"], nearest["sha256"])

	cents = 100 * (pitch - nearest["pitch"]) - nearest["cents"] + rng.uniform(-TUNING_SPREAD_CENTS, TUNING_SPREAD_CENTS)
	step = 2 ** (cents / 1200) * rate / RATE
	frames = int((seconds + release) * RATE)
	held = instrument in HELD_INSTRUMENTS
	start, end = (round(edge * RATE) for edge in (HELD_LOUDNESS_WINDOW if held else RINGING_LOUDNESS_WINDOW))
	played = frames
	if held:
		if frames < start + SHORTEST_HELD_MEASURE_SECONDS * RATE:
			played = end
		samples = _hold(samples, rate, int(played * step) + 2)
	position = np.arange(played) * step
	position = position[position < len(samples) - 1]
	index = position.astype(int)
	share = (position - index)[:, None].astype(np.float32)
	note = samples[index] * (1 - share) + samples[index + 1] * share

	note = note[:frames] * (strength * NOTE_RMS / np.sqrt(np.mean(note[start:end] ** 2)))
	fade_in = min(int(attack * RATE), len(note))
	if fade_in:
		note[:fade_in] *= np.sin(np.linspace(0, np.pi / 2, fade_in))[:, None] ** 2
	fade_out = min(int(release * RATE), len(note))
	note[-fade_out:] *= np.cos(np.linspace(0, np.pi / 2, fade_out))[:, None] ** 2
	return note


def _room():
	"""The echo of a small hall: noise that dies away, darker and thinner than the notes."""
	frames = int(ROOM_SECONDS * RATE)
	echo = np.random.default_rng(ROOM_SEED).standard_normal((frames, 2))
	echo *= np.exp(-ROOM_DECAY * np.arange(frames) / frames)[:, None]
	echo[:int(ROOM_FIRST_ECHO_SECONDS * RATE)] = 0
	echo = sosfilt(butter(2, ROOM_BAND_HZ, "band", fs=RATE, output="sos"), echo, axis=0)
	return echo / np.sqrt((echo ** 2).sum(axis=0))


class Mix:
	"""Notes gathered into parts, then mixed with a room. In a loop, what runs past the end lands at the start."""

	def __init__(self, frames, loop):
		self.frames = frames
		self.loop = loop
		self.parts = {}

	def add(self, part, note, start, pan=0.0, gain=1.0):
		"""Add a note to a part. Pan runs from -1, left, to 1, right."""
		samples = self.parts.setdefault(part, np.zeros((self.frames, 2)))
		note = note * gain * np.sqrt([1 - pan, 1 + pan])
		if self.loop:
			np.add.at(samples, (start + np.arange(len(note))) % self.frames, note)
		else:
			first, last = max(0, start), min(self.frames, start + len(note))
			samples[first:last] += note[first - start:last - start]

	def render(self, room, high_pass):
		"""Mix the parts. Room is each part's share sent to the echo, high_pass a part's lowest frequency in Hz."""
		if set(room) != set(self.parts):
			raise ValueError(f"The parts {sorted(self.parts)} and the room levels {sorted(room)} differ")
		dry = np.zeros((self.frames, 2))
		sent = np.zeros((self.frames, 2))
		for part, samples in self.parts.items():
			if part in high_pass:
				# The filter hears the end of a loop first, so it is already running at the first sample.
				lead = samples[-RATE:] if self.loop else samples[:0]
				sections = butter(2, high_pass[part], "high", fs=RATE, output="sos")
				samples = sosfilt(sections, np.concatenate([lead, samples]), axis=0)[len(lead):]
			dry += samples
			sent += samples * room[part]
		echo = fftconvolve(sent, _room(), axes=0)
		wet = echo[:self.frames].copy()
		if self.loop:
			wet[:len(echo) - self.frames] += echo[self.frames:]
		return dry + wet


def _decibels(value):
	return 20 * math.log10(max(value, 1e-9))


def check(samples, loop):
	"""Stop with an error when the finished piece is too loud, clicks or doesn't start and end as it should."""
	peak = _decibels(np.abs(samples).max())
	if peak > MAX_PEAK_DBFS:
		raise ValueError(f"The peak is {peak:.2f} dBFS, over {MAX_PEAK_DBFS}")
	offset = np.abs(samples.mean(axis=0)).max()
	if offset > 1 / 32767:
		raise ValueError(f"Unexpected DC offset: {offset:.6f}")
	if loop:
		# A loop doesn't start or end in silence. Its last sample must lead into its first as smoothly as the
		# samples around it. The third difference takes out the music's own slopes, so a small click stands out.
		window = RATE // 20
		around = np.concatenate([samples[-window:], samples[:window]])
		bends = np.abs(np.diff(around, 3, axis=0)).max(axis=1)
		across = slice(window - 3, window)
		seam = bends[across].max()
		if seam > np.delete(bends, across).max():
			raise ValueError(f"The loop clicks: a bend of {seam:.5f} at the seam")
	elif max(np.abs(samples[:RATE // 10]).max(), np.abs(samples[-RATE // 100:]).max()) > 2 / 32767:
		raise ValueError("The piece must start and end in silence")
	rms = _decibels(float(np.sqrt(np.mean(samples ** 2))))
	print(f"{len(samples) / RATE:.3f} s, {RATE} Hz, 16-bit stereo, peak {peak:.2f} dBFS, RMS {rms:.2f} dBFS")


def run(render, name, loop, description):
	"""The command line of a music script: render, check, and write Art/Export/<name>.wav."""
	parser = argparse.ArgumentParser(description=description)
	parser.add_argument("--check-only", action="store_true", help="render and check without writing the WAV")
	arguments = parser.parse_args()
	samples = render()
	check(samples, loop)
	data = np.round(samples * 32767).astype("<i2").tobytes()
	print(f"PCM SHA-256 {hashlib.sha256(data).hexdigest()}")
	if not arguments.check_only:
		output = EXPORT_FOLDER / f"{name}.wav"
		with wave.open(str(output), "wb") as file:
			file.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
			file.writeframes(data)
		print(output)
	return 0
