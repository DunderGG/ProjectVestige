# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the farm's second evening piece, 12 bars in B flat major at 62 BPM, on recorded instruments.

    python Art/Audio/make_farm_evening_2_music.py              writes Art/Export/S_Music_FarmEvening2_A.wav and _B.wav
    python Art/Audio/make_farm_evening_2_music.py --check-only checks both without writing them

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

The chords step down like the light does: a phrase is played, then repeated a third lower. The lamps come on at the end.
Both arrangements are for the game, so the tune wears out more slowly. See vestige_audio/farm_cue.py for how the
notes are written and played.
"""

import sys

from vestige_audio.farm_cue import Arrangement, Score, run_arrangements

SCORE = Score(
	bpm=62,
	seed=29,
	melody=(
		"1 G4 0.5, 1.5 D5 1.6, 3.25 Bb4 1",
		"1 C5 0.9, 2 A4 1.9",
		"1 Eb4 0.5, 1.5 Bb4 1.6, 3.25 G4 1",
		"1 A4 0.9, 2 F4 1.9",
		"1 G4 0.5, 1.5 D5 1.6, 3.25 F5 1",
		"1 C5 0.9, 2 A4 0.9, 3 D5 1",
		"1 Bb4 0.5, 1.5 F5 1.6, 3.25 D5 1",
		"1 Eb5 0.9, 2 D5 1.8",
		"1 C5 0.9, 2 Bb4 0.9, 3 G4 1",
		"1 A4 0.9, 2 F4 1.9",
		"1 G4 0.5, 1.5 D5 1.6, 3.25 C5 1",
		"1 Bb4 3",
	),
	chords=(
		"Eb2 Bb2 G3 D4",
		"D2 A2 F3 C4",
		"C3 G3 Bb3 C4",
		"Bb2 F3 A3 D4",
		"Eb2 Bb2 G3 D4",
		"D2 A2 F3 C4",
		"G2 D3 F3 Bb3",
		"C3 G3 Bb3 Eb4",
		"F2 C3 Eb3 G3",
		"F2 C3 Eb3 A3",
		"Eb2 Bb2 G3 D4",
		"Bb2 D4 F4 Bb4",
	),
	strings=(
		"Eb3 G3 Bb3",
		"D3 F3 A3",
		"C3 G3 Bb3",
		"Bb2 F3 D4",
		"Eb3 G3 Bb3",
		"D3 F3 A3",
		"G2 D3 Bb3",
		"C3 G3 Eb4",
		"F2 Eb3 G3",
		"F2 C3 A3",
		"Eb3 G3 Bb3",
		"Bb2 F3 D4",
	),
	answers=(
		"",
		"2.5 F4 1.5",
		"",
		"2.5 D5 1.5",
		"0 Bb4 1",
		"",
		"0 D4 3",
		"2.5 G4 1.5",
		"0 Eb4 3",
		"2.5 C5 1.5",
		"",
		"2 F5 3",
	),
)

ARRANGEMENTS = {
	"A": Arrangement(
		lead="harp",
		double="vibraphone",
		double_gain=0.4,
		pattern=((0, 0, 0.62), (0.5, 1, 0.36), (2, 2, 0.28), (2.03, 3, 0.24)),
		first_string_bar=None,
		master_gain=0.832,
	),
	"B": Arrangement(
		lead="piano",
		pattern=((0, 0, 0.62), (0.5, 1, 0.36), (2, 2, 0.28), (2.03, 3, 0.24)),
		first_string_bar=1,
		string_strength=0.17,
		answer="harp",
		answer_gain=0.28,
		master_gain=0.767,
	),
}


if __name__ == "__main__":
	sys.exit(run_arrangements(SCORE, ARRANGEMENTS, "S_Music_FarmEvening2", __doc__.splitlines()[0]))
