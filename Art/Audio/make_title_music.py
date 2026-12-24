# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the title theme, a seamless one-minute G-major loop at 64 BPM, on recorded instruments.

    python Art/Audio/make_title_music.py              writes Art/Export/S_Music_Title.wav
    python Art/Audio/make_title_music.py --check-only checks the theme without writing the WAV

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

A piano plays a four-note phrase with long gaps over slow strings. A harp and a clarinet answer it in the gaps,
and a vibraphone doubles it softly in the second half. The score is written here in MIDI note numbers.
Every note and echo that runs past the end is added to the beginning, so the file loops without a fade. The fade
in at the start of the title belongs to playback, not to this file. See vestige_audio/sampled_instruments.py
for the recordings, and for numpy and scipy, which it needs.
"""

import sys

import numpy as np

from vestige_audio.sampled_instruments import Mix, RATE, play, run

BPM = 64
BEAT = 60 / BPM
BARS = 16
CHORD_SECONDS = 8 * BEAT
SEED = 7
# How far a note lands from its written time, at most.
TIMING_SPREAD_SECONDS = 0.014
# Puts the theme at -21.5 LUFS, the level it was approved at.
MASTER_GAIN = 0.716

# (bar, beat, MIDI note, length in beats, strength). The phrase leaves the rest of each two bars empty.
MELODY = (
	(0, 1.0, 69, 1.4, 0.70), (0, 2.0, 74, 1.9, 0.78), (0, 3.5, 71, 1.8, 0.66), (1, 1.0, 66, 3.4, 0.58),
	(2, 1.0, 67, 1.4, 0.64), (2, 2.0, 71, 1.9, 0.72), (2, 3.5, 69, 1.8, 0.62), (3, 1.0, 64, 3.4, 0.56),
	(4, 1.0, 64, 1.4, 0.60), (4, 2.0, 67, 1.9, 0.68), (4, 3.5, 74, 1.8, 0.72), (5, 1.0, 71, 3.6, 0.60),
	(6, 1.5, 69, 2.0, 0.60), (6, 3.5, 64, 3.6, 0.54),
	# The second half answers the first: an echo, a higher middle and an open ending.
	(8, 1.0, 69, 1.4, 0.68), (8, 2.0, 74, 1.9, 0.76), (8, 3.5, 71, 1.8, 0.64), (9, 1.0, 66, 2.6, 0.56),
	(9, 2.5, 74, 2.2, 0.36),
	(10, 1.0, 66, 1.4, 0.62), (10, 2.0, 69, 1.6, 0.70), (10, 3.25, 74, 2.0, 0.76), (11, 1.0, 71, 3.6, 0.60),
	(12, 1.0, 67, 1.4, 0.62), (12, 2.0, 71, 1.9, 0.70), (12, 3.5, 69, 1.8, 0.60), (13, 1.0, 64, 3.4, 0.54),
	(14, 1.5, 72, 1.8, 0.60), (14, 3.0, 69, 2.4, 0.54), (15, 1.5, 64, 3.6, 0.46),
)

# One chord for every two bars: the string notes from low to high, then the low piano notes that open it.
CHORDS = (
	((55, 59, 62, 66), (43, 50, 59)),
	((52, 59, 62, 67), (40, 47, 55)),
	((52, 55, 60, 62), (48, 55, 64)),
	((50, 57, 60, 64), (38, 45, 55)),
	((55, 59, 62, 66), (43, 50, 59)),
	((50, 54, 59, 66), (47, 54, 62)),
	((52, 55, 60, 64), (48, 55, 62)),
	((50, 55, 57, 60), (38, 45, 52)),
)

# The same columns as the melody: long notes that answer the piano in its gaps.
CLARINET = (
	(5, 2.5, 62, 3.2, 0.224), (7, 1.0, 60, 5.2, 0.224), (9, 2.0, 62, 4.5, 0.238), (11, 2.0, 66, 2.0, 0.238),
	(11, 4.0, 64, 1.2, 0.21), (12, 1.2, 67, 5.0, 0.238), (13, 3.0, 64, 3.2, 0.21), (15, 0.5, 57, 3.6, 0.182),
)

LOW_PIANO_STRENGTHS = (0.50, 0.32, 0.25)
STRING_SECTIONS = (("cellos", -0.30), ("cellos", 0.05), ("violas", 0.30), ("violins", -0.25))
STRING_STRENGTH = 0.22
BASS_STRENGTH = 0.13
# The strings start early, so a chord has swelled by its first beat.
STRING_LEAD_SECONDS = 0.9
# The first half is played softer, and the first chord leaves out the violins.
FIRST_HALF_STRINGS = 0.72
SECOND_HALF_CHORD = 4
VIBRAPHONE_BARS = range(8, 12)
VIBRAPHONE_SHARE = 0.45

ROOM = {"piano": 0.22, "strings": 0.45, "vibraphone": 0.4, "harp": 0.35, "clarinet": 0.4}
HIGH_PASS_HZ = {"strings": 45, "piano": 35}


class Theme:
	def __init__(self):
		self.rng = np.random.default_rng(SEED)
		self.mix = Mix(round(BARS * 4 * BEAT * RATE), loop=True)

	def onset(self, bar, beat):
		"""A written time in samples, a little early or late as a player would be."""
		return round(((bar * 4 + beat) * BEAT + self.rng.uniform(-TIMING_SPREAD_SECONDS, TIMING_SPREAD_SECONDS)) * RATE)

	def melody(self):
		for bar, beat, pitch, beats, strength in MELODY:
			# The pedal is down: a note rings until the chord changes.
			until_change = CHORD_SECONDS - ((bar % 2) * 4 + beat) * BEAT
			note = play("piano", pitch, max(beats * BEAT, until_change + 0.15), strength, self.rng, release=0.5)
			self.mix.add("piano", note, self.onset(bar, beat), 0.12)
			if bar in VIBRAPHONE_BARS:
				note = play("vibraphone", pitch, 2.5, strength * VIBRAPHONE_SHARE, self.rng, release=1.0)
				self.mix.add("vibraphone", note, self.onset(bar, beat), 0.35)

	def chord(self, number, held, low):
		bar = number * 2
		for order, (pitch, strength) in enumerate(zip(low, LOW_PIANO_STRENGTHS)):
			note = play("piano", pitch, CHORD_SECONDS - 0.5 * order * BEAT, strength, self.rng, release=0.6)
			self.mix.add("piano", note, self.onset(bar, 0.04 + 0.5 * order), -0.15)

		start = round((bar * 4 * BEAT - STRING_LEAD_SECONDS) * RATE)
		note = play("double_bass", low[0], CHORD_SECONDS, BASS_STRENGTH, self.rng, attack=1.2, release=1.8)
		self.mix.add("strings", note, start, 0.2)
		strength = STRING_STRENGTH * (1.0 if number >= SECOND_HALF_CHORD else FIRST_HALF_STRINGS)
		for (section, pan), pitch in zip(STRING_SECTIONS, held):
			if number == 0 and section == "violins":
				continue
			note = play(section, pitch, CHORD_SECONDS, strength, self.rng, attack=1.8, release=2.2)
			self.mix.add("strings", note, start, pan)

		if number % 2 == 1:
			for order, pitch in enumerate(sorted(pitch + 12 if pitch < 60 else pitch for pitch in held)):
				note = play("harp", pitch, 2.2, 0.28 + 0.02 * order, self.rng, release=1.2)
				self.mix.add("harp", note, self.onset(bar + 1, 2.0 + 0.5 * order), -0.4)

	def render(self):
		self.melody()
		for number, (held, low) in enumerate(CHORDS):
			self.chord(number, held, low)
		for bar, beat, pitch, beats, strength in CLARINET:
			note = play("clarinet", pitch, beats * BEAT, strength, self.rng, attack=0.12, release=0.5)
			self.mix.add("clarinet", note, self.onset(bar, beat), 0.3)
		samples = self.mix.render(ROOM, HIGH_PASS_HZ) * MASTER_GAIN
		return samples - samples.mean(axis=0)


if __name__ == "__main__":
	sys.exit(run(lambda: Theme().render(), "S_Music_Title", loop=True, description=__doc__.splitlines()[0]))
