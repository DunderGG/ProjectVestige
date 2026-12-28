# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Play one of the farm's short pieces: a melody, a broken chord under it, quiet strings and a few answering notes.

A piece is a Score, the notes, and an Arrangement, who plays them. The notes are written as text, one string a bar,
each note as "beat name length" with a comma between notes: "0.5 A4 1, 1.5 C5 0.75". C4 is middle C, and a bar has
four beats, counted from 0. make_farm_morning_music.py is older and holds its own score, because its sound was approved.
"""

from dataclasses import dataclass
import re
from typing import Optional

import numpy as np

from vestige_audio.sampled_instruments import HELD_INSTRUMENTS, Mix, RATE, play, run

BEATS_PER_BAR = 4
LEAD_IN_SECONDS = 0.30
# What is left to ring after the last bar, and the fade at its end.
TAIL_SECONDS = 4.0
FADE_OUT_SECONDS = 3.0
# How far a note lands from its written time, at most.
TIMING_SPREAD_SECONDS = 0.014
# The last two bars are played slower, by this share of a beat.
CLOSING_SLOWDOWN = (0.04, 0.10)
# How long the last bar's notes ring past their written end.
LAST_BAR_RING_BEATS = 3.5

# A melody note's strength: the middle of the range, more for a high note, less for one off the beat or late in the piece.
MELODY_STRENGTH = 0.62
STRENGTH_PER_SEMITONE = 0.012
OFF_BEAT_SHARE = 0.94
CLOSING_SHARE = 0.86
# A plucked or struck melody note rings on past its written end, by this many beats.
RING_BEATS = {"piano": 0.5, "harp": 1.5, "vibraphone": 1.0}
RING_RELEASE_SECONDS = 0.7
# Two notes a semitone apart would blur into each other, so the first is damped this long after the second starts.
DAMP_BEATS = 0.1
DAMP_RELEASE_SECONDS = 0.35
# A bowed or blown note speaks slowly, so it starts this much early, and overlaps the next one a little.
SPEAKING_SECONDS = {"clarinet": 0.05, "cellos": 0.16, "violas": 0.16, "violins": 0.16}
HELD_ATTACK_SECONDS = 0.10
HELD_RELEASE_SECONDS = 0.30

STRING_SECTIONS = (("cellos", -0.3), ("violas", 0.3), ("violins", -0.1))
# The strings start early, so a chord has swelled by its first beat, and the first chord is softer.
STRING_LEAD_SECONDS = 0.7
FIRST_STRINGS_SHARE = 0.65
# A piece that opens with the strings waits this much longer than their early start, so the file begins in silence.
OPENING_STRINGS_SPARE_SECONDS = 0.1
BASS_SHARE = 0.7

# How much of each part goes to the room, and where a part's lowest rumble is cut.
ROOM = {"lead": 0.27, "double": 0.35, "pattern": 0.22, "answers": 0.4, "strings": 0.45}
HIGH_PASS_HZ = {"strings": 60, "pattern": 35}
PAN = {"lead": 0.12, "double": 0.3, "pattern": -0.18, "answers": -0.35}

NOTE_NAMES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def pitch_of(name):
	"""The MIDI note number of a name such as F#4 or Bb3."""
	match = re.fullmatch(r"([A-G])([#b]?)(\d)", name)
	if not match:
		raise ValueError(f"{name} isn't a note name")
	letter, accidental, octave = match.groups()
	return 12 * (int(octave) + 1) + NOTE_NAMES[letter] + {"#": 1, "b": -1, "": 0}[accidental]


def _notes_of(bars):
	"""Every note of a part as (bar, beat, pitch, length in beats)."""
	notes = []
	for bar, text in enumerate(bars):
		for note in filter(None, (part.strip() for part in text.split(","))):
			beat, name, length = note.split()
			notes.append((bar, float(beat), pitch_of(name), float(length)))
	return notes


def _beats_to_semitone(notes, index):
	"""How long until a later note lies a semitone from this one, with the damping's delay, or None."""
	bar, beat, pitch, _ = notes[index]
	for later_bar, later_beat, later_pitch, _ in notes[index + 1:]:
		if abs(later_pitch - pitch) == 1:
			return (later_bar - bar) * BEATS_PER_BAR + later_beat - beat + DAMP_BEATS
	return None


@dataclass(frozen=True)
class Score:
	"""The notes of a piece. Every part has one string a bar."""

	bpm: float
	melody: tuple
	# The notes the broken chord picks from, low to high.
	chords: tuple
	# Three notes for the cellos, violas and violins.
	strings: tuple
	# Long, quiet notes in the melody's gaps.
	answers: tuple
	seed: int

	def __post_init__(self):
		lengths = {len(part) for part in (self.melody, self.chords, self.strings, self.answers)}
		if len(lengths) != 1:
			raise ValueError(f"The parts have different numbers of bars: {sorted(lengths)}")


@dataclass(frozen=True)
class Arrangement:
	"""Who plays a score, and how loud. The gains are shares of a full-strength note."""

	lead: str
	# (beat, which note of the chord, strength) of each note under the melody.
	pattern: tuple
	# Puts a morning or evening piece at -23 LUFS and a daytime piece at -24, a little further under the work.
	master_gain: float
	lead_gain: float = 0.9
	# Moves the melody, in semitones: an octave down suits the cellos.
	lead_shift: int = 0
	double: str = ""
	double_gain: float = 0.3
	pattern_instrument: str = "piano"
	pattern_gain: float = 0.6
	# The bar the strings join in, or None for no strings.
	first_string_bar: Optional[int] = 0
	string_strength: float = 0.13
	bass: bool = False
	answer: str = ""
	answer_gain: float = 0.22


class FarmCue:
	"""One performance of a score."""

	def __init__(self, score, arrangement):
		self.score = score
		self.arrangement = arrangement
		self.rng = np.random.default_rng(score.seed)
		self.bars = len(score.melody)
		self.beat_seconds = 60 / score.bpm
		slowed = dict(zip(range(self.bars - len(CLOSING_SLOWDOWN), self.bars), CLOSING_SLOWDOWN))
		bar_seconds = [BEATS_PER_BAR * self.beat_seconds * (1 + slowed.get(bar, 0)) for bar in range(self.bars)]
		lead_in = LEAD_IN_SECONDS
		if arrangement.first_string_bar == 0:
			lead_in = STRING_LEAD_SECONDS + OPENING_STRINGS_SPARE_SECONDS
		self.bar_starts = lead_in + np.concatenate([[0], np.cumsum(bar_seconds)])
		self.mix = Mix(round((self.bar_starts[-1] + TAIL_SECONDS) * RATE), loop=False)
		melody = [pitch for _, _, pitch, _ in _notes_of(score.melody)]
		self.middle_pitch = sum(melody) / len(melody)

	def _seconds(self, bar, beat):
		start, end = self.bar_starts[bar:bar + 2]
		return start + (end - start) * beat / BEATS_PER_BAR

	def _onset(self, bar, beat):
		"""A written time in samples, a little early or late as a player would be."""
		spread = self.rng.uniform(-TIMING_SPREAD_SECONDS, TIMING_SPREAD_SECONDS)
		return round((self._seconds(bar, beat) + spread) * RATE)

	def _is_last(self, bar):
		return bar == self.bars - 1

	def _strength(self, bar, beat, pitch):
		strength = MELODY_STRENGTH + STRENGTH_PER_SEMITONE * (pitch - self.middle_pitch)
		if beat != int(beat):
			strength *= OFF_BEAT_SHARE
		if bar >= self.bars - len(CLOSING_SLOWDOWN):
			strength *= CLOSING_SHARE
		return strength

	def _add_melodic(self, part, instrument, note, strength, start, damp_beats=None):
		"""Add one note of a tune. A ringing note stops after damp_beats, when they are given."""
		bar, beat, pitch, beats = note
		if instrument in HELD_INSTRUMENTS:
			sound = play(instrument, pitch, beats * self.beat_seconds, strength, self.rng,
				attack=HELD_ATTACK_SECONDS, release=HELD_RELEASE_SECONDS)
			start = max(0, start - round(SPEAKING_SECONDS[instrument] * RATE))
		else:
			# The pedal is down: a note rings at least until the chord changes.
			ring = max(beats, BEATS_PER_BAR - beat) + RING_BEATS[instrument]
			ring += LAST_BAR_RING_BEATS if self._is_last(bar) else 0
			damped = damp_beats is not None and damp_beats < ring
			sound = play(instrument, pitch, (damp_beats if damped else ring) * self.beat_seconds, strength, self.rng,
				release=DAMP_RELEASE_SECONDS if damped else RING_RELEASE_SECONDS)
		self.mix.add(part, sound, start, PAN[part])

	def _melody(self):
		arrangement = self.arrangement
		notes = _notes_of(self.score.melody)
		for index, (bar, beat, written, beats) in enumerate(notes):
			damp_beats = _beats_to_semitone(notes, index)
			strength = self._strength(bar, beat, written)
			note = (bar, beat, written + arrangement.lead_shift, beats)
			start = self._onset(bar, beat)
			self._add_melodic("lead", arrangement.lead, note, strength * arrangement.lead_gain, start, damp_beats)
			if arrangement.double:
				self._add_melodic("double", arrangement.double, (bar, beat, written, beats),
					strength * arrangement.double_gain, start, damp_beats)

	def _pattern(self):
		arrangement = self.arrangement
		instrument = arrangement.pattern_instrument
		for bar, chord in enumerate(self.score.chords):
			pitches = [pitch_of(name) for name in chord.split()]
			for beat, index, strength in arrangement.pattern:
				# The last chord is only set down, so its third belongs in a note the pattern plays before beat 2.
				if self._is_last(bar) and beat >= BEATS_PER_BAR / 2:
					continue
				ring = BEATS_PER_BAR - beat + (LAST_BAR_RING_BEATS if self._is_last(bar) else 0.1)
				share = strength * arrangement.pattern_gain * (CLOSING_SHARE if self._is_last(bar) else 1)
				sound = play(instrument, pitches[index], ring * self.beat_seconds, share, self.rng, release=0.6)
				self.mix.add("pattern", sound, self._onset(bar, beat), PAN["pattern"])

	def _strings(self):
		first = self.arrangement.first_string_bar
		if first is None:
			return
		for bar in range(first, self.bars):
			last = self._is_last(bar)
			start = round((self.bar_starts[bar] - STRING_LEAD_SECONDS) * RATE)
			strength = self.arrangement.string_strength * (FIRST_STRINGS_SHARE if bar == first else 1)
			seconds = self.bar_starts[bar + 1] - self.bar_starts[bar] + (1 if last else 0)
			envelope = {"attack": 1.2, "release": 2.8 if last else 1.6}
			for (section, pan), name in zip(STRING_SECTIONS, self.score.strings[bar].split()):
				sound = play(section, pitch_of(name), seconds, strength, self.rng, **envelope)
				self.mix.add("strings", sound, start, pan)
			if self.arrangement.bass:
				root = pitch_of(self.score.chords[bar].split()[0])
				sound = play("double_bass", root, seconds, strength * BASS_SHARE, self.rng, **envelope)
				self.mix.add("strings", sound, start, 0.2)

	def _answers(self):
		instrument = self.arrangement.answer
		if not instrument:
			return
		for bar, beat, pitch, beats in _notes_of(self.score.answers):
			note = (bar, beat, pitch, beats)
			self._add_melodic("answers", instrument, note, self.arrangement.answer_gain, self._onset(bar, beat))

	def render(self):
		self._melody()
		self._pattern()
		self._strings()
		self._answers()
		room = {part: share for part, share in ROOM.items() if part in self.mix.parts}
		samples = self.mix.render(room, HIGH_PASS_HZ) * self.arrangement.master_gain
		samples -= samples.mean(axis=0)
		fade = round(FADE_OUT_SECONDS * RATE)
		samples[-fade:] *= np.cos(np.linspace(0, np.pi / 2, fade))[:, None] ** 2
		return samples


def run_arrangements(score, arrangements, name, description):
	"""The command line of a farm piece: render, check and write Art/Export/<name>_<letter>.wav for each arrangement."""
	for letter, arrangement in arrangements.items():
		run(FarmCue(score, arrangement).render, f"{name}_{letter}", loop=False, description=description)
	return 0
