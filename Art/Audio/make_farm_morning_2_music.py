# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the farm's second morning cue, 12 bars in F major at 76 BPM, on recorded instruments.

    python Art/Audio/make_farm_morning_2_music.py              writes Art/Export/S_Music_FarmMorning2_A.wav and _B.wav
    python Art/Audio/make_farm_morning_2_music.py --check-only checks both without writing them

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

The brightest of the morning cues: a three-note figure that leaps up and steps back, an answer below it and a climb in the seventh bar.
Both arrangements are for the game, so the tune wears out more slowly. See vestige_audio/farm_cue.py for how the
notes are written and played.
"""

import sys

from vestige_audio.farm_cue import Arrangement, Score, run_arrangements

SCORE = Score(
	bpm=76,
	seed=11,
	melody=(
		"0.5 A4 1, 1.5 D5 0.75, 2.5 C5 1.4",
		"0.5 F4 0.5, 1 A4 1.2, 2.5 E4 1.3",
		"0.5 D4 0.5, 1 F4 0.9, 2 A4 0.8, 3 C5 0.9",
		"0.5 D5 1.2, 2 C5 0.7, 2.75 G4 1.2",
		"0.5 A4 0.9, 1.5 C5 0.9, 2.5 E5 1.4",
		"0.5 D5 0.5, 1 C5 1.2, 2.5 A4 1.3",
		"0.5 Bb4 0.7, 1.25 D5 0.9, 2.25 F5 1.6",
		"0.5 E5 0.9, 1.5 D5 0.8, 2.5 C5 1.4",
		"0.5 A4 1, 1.5 D5 0.75, 2.5 C5 1.4",
		"0.5 G4 0.5, 1 A4 1.2, 2.5 E4 1.3",
		"0.5 D4 0.5, 1 F4 1, 2.25 A4 0.7, 3 G4 0.9",
		"0.75 F4 3",
	),
	chords=(
		"F2 C3 A3 E4",
		"D2 A2 F3 C4",
		"Bb2 F3 A3 D4",
		"C3 G3 Bb3 D4",
		"A2 F3 A3 C4",
		"D2 A2 F3 C4",
		"G2 D3 Bb3 F4",
		"C3 G3 Bb3 D4",
		"Bb2 F3 A3 D4",
		"A2 E3 G3 C4",
		"C3 G3 Bb3 D4",
		"F2 C3 G3 A3",
	),
	strings=(
		"F2 C3 A3",
		"D3 F3 C4",
		"Bb2 F3 D4",
		"C3 G3 D4",
		"A2 F3 C4",
		"D3 F3 A3",
		"G2 D3 Bb3",
		"C3 G3 Bb3",
		"Bb2 F3 D4",
		"A2 E3 C4",
		"C3 G3 Bb3",
		"F2 C3 A3",
	),
	answers=(
		"",
		"2 C5 2",
		"",
		"3 E4 1",
		"0 F4 3",
		"2 F4 2",
		"",
		"1 G4 3",
		"0 F4 3",
		"2 C4 2",
		"",
		"2 C5 2.5",
	),
)

ARRANGEMENTS = {
	"A": Arrangement(
		lead="piano",
		pattern_instrument="harp",
		pattern=((0, 0, 0.62), (0.5, 1, 0.36), (1.5, 2, 0.30), (2.5, 3, 0.24)),
		first_string_bar=4,
		master_gain=0.759,
	),
	"B": Arrangement(
		lead="harp",
		double="vibraphone",
		double_gain=0.22,
		pattern=((0, 0, 0.70), (1.38, 1, 0.42), (2.75, 3, 0.22)),
		first_string_bar=4,
		answer="clarinet",
		master_gain=0.668,
	),
}


if __name__ == "__main__":
	sys.exit(run_arrangements(SCORE, ARRANGEMENTS, "S_Music_FarmMorning2", __doc__.splitlines()[0]))
