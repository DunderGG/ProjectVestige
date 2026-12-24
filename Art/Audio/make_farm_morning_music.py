# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the Farm's morning cue, a short D-major instrumental at 72 BPM, on recorded instruments.

    python Art/Audio/make_farm_morning_music.py              writes Art/Export/S_Music_FarmMorning.wav
    python Art/Audio/make_farm_morning_music.py --check-only checks the cue without writing the WAV

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

A harp plays the melody, doubled softly by a piano that also plays the accompaniment. Quiet strings join from the
fourth bar. The score is written here in MIDI note numbers. See vestige_audio/sampled_instruments.py for the
recordings, and for numpy and scipy, which it needs.
"""

import sys

import numpy as np

from vestige_audio.sampled_instruments import Mix, RATE, play, run

BPM = 72
BEAT = 60 / BPM
LEAD_IN = 0.30
LENGTH = 38.0
FADE_OUT_SECONDS = 2.5
SEED = 5
# How far a note lands from its written time, at most.
TIMING_SPREAD_SECONDS = 0.016
# The last bar settles slightly behind the pulse, by this much more on each beat.
LAST_BAR_SETTLE_SECONDS = 0.075
# Puts the cue at -23 LUFS, the level it was approved at.
MASTER_GAIN = 0.861


# One line per bar. Each event is (beat within bar, MIDI note, length in beats, strength).
MELODY = (
	((0.75, 66, 0.9, 0.74), (2.0, 69, 0.65, 0.68), (3.0, 64, 0.9, 0.56)),
	((0.5, 64, 0.55, 0.55), (1.25, 62, 0.7, 0.60), (2.5, 59, 1.15, 0.54)),
	((0.75, 66, 0.9, 0.70), (2.0, 69, 0.6, 0.70), (3.0, 71, 0.9, 0.68)),
	((0.5, 69, 0.8, 0.60), (1.75, 66, 0.6, 0.57), (2.75, 64, 1.2, 0.55)),
	((0.0, 64, 1.4, 0.64), (2.0, 66, 0.55, 0.56), (2.75, 64, 0.7, 0.51)),
	((0.5, 62, 1.0, 0.59), (2.25, 59, 1.2, 0.53)),
	((0.75, 66, 0.75, 0.64), (1.75, 69, 0.55, 0.69), (2.5, 73, 0.7, 0.70),
		(3.35, 71, 0.55, 0.59)),
	((0.5, 69, 1.2, 0.64), (2.4, 64, 1.1, 0.53)),
	((0.75, 66, 0.85, 0.58), (2.0, 69, 0.55, 0.57), (3.0, 64, 0.8, 0.49)),
	((0.65, 62, 2.45, 0.54),),
)

# Widely spaced voicings keep chord attacks out of the way of the lead.
ACCOMPANIMENT = (
	((0.0, 50, 2.7, 0.72), (1.38, 57, 2.1, 0.42), (2.75, 66, 1.3, 0.19)),
	((0.0, 47, 2.8, 0.61), (1.88, 54, 1.8, 0.39), (3.37, 62, 0.8, 0.27)),
	((0.0, 43, 2.9, 0.66), (1.36, 50, 2.4, 0.43), (2.72, 59, 1.1, 0.22)),
	((0.0, 45, 2.9, 0.58), (1.2, 52, 1.9, 0.40), (3.3, 61, 0.85, 0.20)),
	((0.0, 52, 2.8, 0.68), (1.36, 59, 1.9, 0.40), (3.25, 67, 1.05, 0.17)),
	((0.0, 43, 2.85, 0.66), (1.41, 50, 2.0, 0.47), (2.78, 57, 1.3, 0.25)),
	((0.0, 42, 2.5, 0.67), (1.35, 50, 2.3, 0.45), (3.15, 57, 0.95, 0.29)),
	((0.0, 45, 2.85, 0.60), (1.37, 52, 2.1, 0.42), (2.8, 59, 1.2, 0.22)),
	((0.0, 43, 2.9, 0.53), (1.39, 50, 2.25, 0.42), (2.74, 57, 1.3, 0.24)),
	((0.0, 50, 3.1, 0.55), (1.35, 57, 2.45, 0.33), (2.04, 66, 1.6, 0.17)),
)

# One chord a bar for the strings: cellos, violas, violins.
STRINGS = (
	(50, 57, 66), (47, 54, 62), (43, 55, 59), (45, 52, 61), (52, 59, 67),
	(43, 55, 62), (42, 57, 62), (45, 57, 64), (43, 55, 59), (50, 57, 66),
)
STRING_SECTIONS = (("cellos", -0.3), ("violas", 0.3), ("violins", -0.1))
FIRST_STRING_BAR = 3
STRING_STRENGTH = 0.11
FIRST_STRING_STRENGTH = 0.07
# The strings start early, so a chord has swelled by its first beat.
STRING_LEAD_SECONDS = 0.6

ACCOMPANIMENT_GAIN = 0.62
MELODY_GAIN = 0.9
MELODY_DOUBLE_GAIN = 0.35
# The piano follows the harp it doubles by about a millisecond (samples).
MELODY_DOUBLE_DELAY = 60
# The harp rings this many beats past a written note, and everything rings on in the last bar.
HARP_RING_BEATS = 1.5
LAST_BAR_RING_BEATS = 3

ROOM = {"piano": 0.2, "harp": 0.3, "melody piano": 0.2, "strings": 0.45}
HIGH_PASS_HZ = {"strings": 80}


class MorningCue:
	def __init__(self):
		self.rng = np.random.default_rng(SEED)
		self.mix = Mix(round(LENGTH * RATE), loop=False)

	def onset(self, bar, beat):
		"""A written time in samples, a little early or late as a player would be."""
		settle = LAST_BAR_SETTLE_SECONDS * beat if bar == len(MELODY) - 1 else 0.0
		spread = self.rng.uniform(-TIMING_SPREAD_SECONDS, TIMING_SPREAD_SECONDS)
		return round((LEAD_IN + (bar * 4 + beat) * BEAT + settle + spread) * RATE)

	def accompaniment(self):
		for bar, notes in enumerate(ACCOMPANIMENT):
			for beat, pitch, beats, strength in notes:
				start = self.onset(bar, beat)
				# The pedal is down: a note rings to the end of its bar.
				ring = max(beats, 4 - beat) + (LAST_BAR_RING_BEATS if bar == len(ACCOMPANIMENT) - 1 else 0)
				note = play("piano", pitch, ring * BEAT, strength, self.rng, release=0.6)
				self.mix.add("piano", note, start, -0.18, ACCOMPANIMENT_GAIN)

	def melody(self):
		for bar, notes in enumerate(MELODY):
			for beat, pitch, beats, strength in notes:
				start = self.onset(bar, beat)
				ring = beats + HARP_RING_BEATS + (LAST_BAR_RING_BEATS if bar == len(MELODY) - 1 else 0)
				note = play("harp", pitch, ring * BEAT, strength, self.rng, release=0.6)
				self.mix.add("harp", note, start, 0.2, MELODY_GAIN)
				note = play("piano", pitch, ring * BEAT, strength, self.rng, release=0.6)
				self.mix.add("melody piano", note, start + MELODY_DOUBLE_DELAY, 0.05, MELODY_DOUBLE_GAIN)

	def strings(self):
		for bar in range(FIRST_STRING_BAR, len(STRINGS)):
			last = bar == len(STRINGS) - 1
			start = round((LEAD_IN + bar * 4 * BEAT - STRING_LEAD_SECONDS) * RATE)
			strength = FIRST_STRING_STRENGTH if bar == FIRST_STRING_BAR else STRING_STRENGTH
			for (section, pan), pitch in zip(STRING_SECTIONS, STRINGS[bar]):
				seconds = 4 * BEAT + (1 if last else 0)
				note = play(section, pitch, seconds, strength, self.rng, attack=1.1, release=3.0 if last else 1.5)
				self.mix.add("strings", note, start, pan)

	def render(self):
		self.accompaniment()
		self.melody()
		self.strings()
		samples = self.mix.render(ROOM, HIGH_PASS_HZ) * MASTER_GAIN
		samples -= samples.mean(axis=0)
		fade = round(FADE_OUT_SECONDS * RATE)
		samples[-fade:] *= np.cos(np.linspace(0, np.pi / 2, fade))[:, None] ** 2
		return samples


if __name__ == "__main__":
	sys.exit(run(lambda: MorningCue().render(), "S_Music_FarmMorning", loop=False, description=__doc__.splitlines()[0]))
