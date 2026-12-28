# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the farm's first evening piece, 12 bars in D major at 60 BPM, on recorded instruments.

    python Art/Audio/make_farm_evening_1_music.py              writes Art/Export/S_Music_FarmEvening1_A.wav and _B.wav
    python Art/Audio/make_farm_evening_1_music.py --check-only checks both without writing them

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

It opens on the title theme's first four notes, slower and lower. The title leaves its phrase open. Here the phrase comes
back at the end and stops on its third note, so the day closes.
Both arrangements are for the game, so the tune wears out more slowly. See vestige_audio/farm_cue.py for how the
notes are written and played.
"""

import sys

from vestige_audio.farm_cue import Arrangement, Score, run_arrangements

SCORE = Score(
	bpm=60,
	seed=23,
	melody=(
		"1 E4 1.4, 2.5 A4 1.5",
		"0.5 F#4 1.4, 2 C#4 1.9",
		"1 D4 0.9, 2 F#4 0.9, 3 B4 1.7",
		"1 A4 0.9, 2 E4 1.9",
		"1 F#4 1.4, 2.5 B4 1.5",
		"0.5 G4 1.4, 2 D4 1.8",
		"1 A4 0.9, 2 C#5 0.9, 3 E5 1.4",
		"0.5 D5 1.4, 2 B4 0.9, 3 A4 1",
		"1 G4 0.9, 2 F#4 1.9",
		"1 G4 0.9, 2 E4 1.8",
		"1 E4 1.4, 2.5 A4 1.5",
		"0.5 F#4 3.5",
	),
	chords=(
		"D2 A2 F#3 C#4",
		"B2 F#3 A3 B3",
		"G2 D3 F#3 B3",
		"A2 E3 G3 B3",
		"B2 F#3 A3 D4",
		"E2 B2 G3 B3",
		"F#2 C#3 A3 E4",
		"G2 D3 F#3 B3",
		"E2 B2 G3 D4",
		"A2 E3 G3 D4",
		"D2 A2 F#3 C#4",
		"D2 A2 F#3 A3",
	),
	strings=(
		"D3 F#3 A3",
		"B2 F#3 A3",
		"G2 D3 B3",
		"A2 E3 B3",
		"B2 F#3 D4",
		"E3 G3 B3",
		"F#2 C#3 A3",
		"G2 D3 B3",
		"E3 G3 B3",
		"A2 E3 G3",
		"D3 F#3 A3",
		"D3 A3 D4",
	),
	answers=(
		"",
		"2.5 A4 1.5",
		"",
		"2.5 B4 1.5",
		"",
		"2.5 B4 1.5",
		"0 F#4 2",
		"",
		"2.5 B4 1.5",
		"2.5 D5 1.5",
		"0 C#5 2.5",
		"2 A4 3",
	),
)

ARRANGEMENTS = {
	"A": Arrangement(
		lead="piano",
		pattern=((0, 0, 0.60), (0.5, 1, 0.34), (1, 2, 0.28), (2.5, 3, 0.18)),
		first_string_bar=None,
		master_gain=0.989,
	),
	"B": Arrangement(
		lead="piano",
		pattern=((0, 0, 0.60), (0.5, 1, 0.34), (1, 2, 0.28), (2.5, 3, 0.18)),
		first_string_bar=0,
		string_strength=0.17,
		bass=True,
		answer="clarinet",
		master_gain=0.759,
	),
}


if __name__ == "__main__":
	sys.exit(run_arrangements(SCORE, ARRANGEMENTS, "S_Music_FarmEvening1", __doc__.splitlines()[0]))
