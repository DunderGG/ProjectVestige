# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the farm's second daytime piece, 12 bars in E flat major at 63 BPM, on recorded instruments.

    python Art/Audio/make_farm_day_2_music.py              writes Art/Export/S_Music_FarmDay2_A.wav and _B.wav
    python Art/Audio/make_farm_day_2_music.py --check-only checks both without writing them

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

Low and unhurried, for the heat of the day: a sigh of three notes over chords that are set down and left to ring.
Both arrangements are for the game, so the tune wears out more slowly. See vestige_audio/farm_cue.py for how the
notes are written and played.
"""

import sys

from vestige_audio.farm_cue import Arrangement, Score, run_arrangements

SCORE = Score(
	bpm=63,
	seed=19,
	melody=(
		"1 Bb4 1.4, 2.5 C5 0.5, 3 G4 1.8",
		"1 F4 0.9, 2 D4 1.9",
		"1 Bb4 1.4, 2.5 C5 0.5, 3 Eb5 1.8",
		"1 C5 0.9, 2 G4 1.9",
		"0.5 Bb4 0.9, 1.5 Eb5 0.9, 2.5 F5 1.4",
		"0.5 Eb5 0.9, 1.5 C5 0.9, 2.5 G4 1.4",
		"1 C5 0.7, 1.75 Eb5 0.7, 2.5 G5 1.5",
		"1 F5 0.9, 2 Eb5 1.8",
		"1 Eb5 0.9, 2 D5 0.5, 2.5 Bb4 1.5",
		"1 Bb4 1.4, 2.5 C5 0.5, 3 G4 1.8",
		"1 Ab4 0.9, 2 F4 0.9, 3 D4 0.9",
		"1 Eb4 3",
	),
	chords=(
		"Eb2 Bb2 G3 D4",
		"D3 F3 Bb3 D4",
		"C3 G3 Bb3 Eb4",
		"Ab2 Eb3 G3 C4",
		"G2 Eb3 Bb3 Eb4",
		"F2 C3 Ab3 Eb4",
		"Ab2 Eb3 G3 C4",
		"Bb2 F3 Ab3 Eb4",
		"C3 G3 Bb3 Eb4",
		"Ab2 Eb3 G3 C4",
		"Bb2 F3 Ab3 D4",
		"Eb2 Bb2 F3 G3",
	),
	strings=(
		"Eb3 G3 Bb3",
		"D3 F3 Bb3",
		"C3 G3 Eb4",
		"Ab2 Eb3 C4",
		"G2 Eb3 Bb3",
		"F2 C3 Ab3",
		"Ab2 Eb3 C4",
		"Bb2 F3 Bb3",
		"C3 G3 Eb4",
		"Ab2 Eb3 C4",
		"Bb2 F3 Ab3",
		"Eb3 G3 Bb3",
	),
	answers=(
		"",
		"2.5 Bb4 1.5",
		"",
		"2.5 C5 1.5",
		"0 G4 2.5",
		"2.5 C5 1.5",
		"0 Eb4 2.5",
		"2.5 Bb4 1.5",
		"0 G4 2.5",
		"",
		"3 Ab4 1",
		"0 G4 4",
	),
)

ARRANGEMENTS = {
	"A": Arrangement(
		lead="harp",
		double="piano",
		double_gain=0.35,
		pattern=((0, 0, 0.62), (0.5, 1, 0.36), (2, 2, 0.28), (2.03, 3, 0.24)),
		first_string_bar=2,
		answer="clarinet",
		master_gain=0.661,
	),
	"B": Arrangement(
		lead="cellos",
		lead_gain=0.68,
		lead_shift=-12,
		pattern=((0, 0, 0.62), (0.5, 1, 0.36), (2, 2, 0.28), (2.03, 3, 0.24)),
		first_string_bar=None,
		answer="harp",
		answer_gain=0.3,
		master_gain=1.000,
	),
}


if __name__ == "__main__":
	sys.exit(run_arrangements(SCORE, ARRANGEMENTS, "S_Music_FarmDay2", __doc__.splitlines()[0]))
