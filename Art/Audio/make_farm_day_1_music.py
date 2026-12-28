# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the farm's first daytime piece, 14 bars in C major at 72 BPM, on recorded instruments.

    python Art/Audio/make_farm_day_1_music.py              writes Art/Export/S_Music_FarmDay1_A.wav and _B.wav
    python Art/Audio/make_farm_day_1_music.py --check-only checks both without writing them

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

A swaying accompaniment, and a raised fourth in the second and fourth bars, give it a curious, wandering feel for work in the sun.
Both arrangements are for the game, so the tune wears out more slowly. See vestige_audio/farm_cue.py for how the
notes are written and played.
"""

import sys

from vestige_audio.farm_cue import Arrangement, Score, run_arrangements

SCORE = Score(
	bpm=72,
	seed=17,
	melody=(
		"0.5 E5 0.9, 1.5 D5 0.5, 2 B4 1.8",
		"1 A4 0.9, 2 D5 0.9, 3 A4 0.9",
		"0.5 E5 0.9, 1.5 D5 0.5, 2 G5 1.8",
		"0.5 F#5 0.9, 1.5 E5 0.5, 2 D5 1.7",
		"0.5 C5 0.9, 1.5 B4 0.5, 2 G4 1.7",
		"1 B4 0.9, 2 D5 0.9, 3 G4 0.9",
		"0.5 A4 0.7, 1.25 C5 0.7, 2 E5 1.7",
		"1 D5 0.9, 2 C5 1.7",
		"0.5 E5 0.9, 1.5 G5 0.5, 2 A5 1.8",
		"0.5 G5 0.9, 1.5 E5 0.5, 2 D5 1.7",
		"0.5 C5 0.9, 1.5 D5 0.5, 2 E5 1.7",
		"1 D5 0.9, 2 C5 0.9, 3 A4 0.9",
		"0.5 E5 0.9, 1.5 D5 0.5, 2 B4 1.8",
		"1 A4 0.9, 2 G4 2",
	),
	chords=(
		"C3 G3 B3 E4",
		"C3 A3 D4 F#4",
		"C3 G3 B3 E4",
		"C3 A3 D4 F#4",
		"A2 E3 G3 C4",
		"E2 B2 G3 D4",
		"F2 C3 A3 E4",
		"G2 D3 F3 C4",
		"A2 E3 G3 C4",
		"E2 B2 G3 D4",
		"F2 C3 A3 E4",
		"G2 D3 F3 A3",
		"C3 G3 B3 E4",
		"C3 G3 D4 E4",
	),
	strings=(
		"C3 G3 E4",
		"C3 A3 D4",
		"C3 G3 E4",
		"C3 F#3 D4",
		"A2 E3 C4",
		"E3 G3 B3",
		"F2 C3 A3",
		"G2 D3 C4",
		"A2 E3 C4",
		"E3 G3 B3",
		"F3 A3 C4",
		"G2 D3 A3",
		"C3 G3 E4",
		"C3 G3 E4",
	),
	answers=(
		"",
		"2.5 F#4 1.5",
		"0 G4 2.5",
		"2.5 A4 1.5",
		"",
		"3 B4 1",
		"0 E4 3",
		"2.5 F4 1.5",
		"0 E4 3",
		"2.5 B4 1.5",
		"",
		"3 F4 1",
		"0 E4 3",
		"2.5 E5 2.5",
	),
)

ARRANGEMENTS = {
	"A": Arrangement(
		lead="piano",
		pattern_instrument="harp",
		pattern=((0, 0, 0.60), (1, 1, 0.32), (1.5, 2, 0.26), (2.5, 3, 0.24), (3.5, 2, 0.18)),
		first_string_bar=4,
		answer="clarinet",
		master_gain=0.653,
	),
	"B": Arrangement(
		lead="clarinet",
		lead_gain=0.6,
		pattern=((0, 0, 0.60), (1, 1, 0.32), (1.5, 2, 0.26), (2.5, 3, 0.24), (3.5, 2, 0.18)),
		first_string_bar=8,
		answer="vibraphone",
		master_gain=0.832,
	),
}


if __name__ == "__main__":
	sys.exit(run_arrangements(SCORE, ARRANGEMENTS, "S_Music_FarmDay1", __doc__.splitlines()[0]))
