# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Render the farm's third morning cue, 10 bars in A major at 66 BPM, on recorded instruments.

    python Art/Audio/make_farm_morning_3_music.py              writes Art/Export/S_Music_FarmMorning3_A.wav and _B.wav
    python Art/Audio/make_farm_morning_3_music.py --check-only checks both without writing them

Either way, a recording the score needs is downloaded to Saved/AudioSamples/ the first time.

The slowest of the morning cues, with wide leaps and long gaps, for a misty start.
Both arrangements are for the game, so the tune wears out more slowly. See vestige_audio/farm_cue.py for how the
notes are written and played.
"""

import sys

from vestige_audio.farm_cue import Arrangement, Score, run_arrangements

SCORE = Score(
	bpm=66,
	seed=13,
	melody=(
		"1 A4 0.9, 2 E5 1.4, 3.5 C#5 1.4",
		"1 B4 1.9, 3 A4 0.9",
		"1 A4 0.9, 2 F#5 1.4, 3.5 E5 1.4",
		"1 C#5 0.9, 2 B4 1.9",
		"1 C#5 0.7, 1.75 E5 0.7, 2.5 A5 1.4",
		"0.75 G#5 1.1, 2 E5 1.8",
		"1 F#5 0.9, 2 E5 0.9, 3 C#5 0.9",
		"1 D5 0.9, 2 B4 0.9, 3 A4 0.9",
		"1 A4 0.9, 2 B4 0.9, 3 C#5 0.9",
		"0.5 A4 0.9, 1.5 E5 2.5",
	),
	chords=(
		"A2 E3 B3 C#4",
		"F#2 C#3 A3 E4",
		"D2 A2 F#3 C#4",
		"E2 B2 F#3 A3",
		"F#2 C#3 A3 E4",
		"C#3 G#3 B3 E4",
		"D2 A2 F#3 C#4",
		"B2 F#3 A3 D4",
		"E2 B2 F#3 A3",
		"A2 E3 B3 C#4",
	),
	strings=(
		"A2 E3 C#4",
		"F#2 C#3 A3",
		"D3 F#3 C#4",
		"E2 F#3 B3",
		"F#3 A3 E4",
		"C#3 G#3 E4",
		"D3 A3 F#4",
		"B2 F#3 D4",
		"E2 F#3 B3",
		"A2 E3 C#4",
	),
	answers=(
		"",
		"2 E4 2",
		"",
		"2.5 F#4 1.5",
		"0 E4 1.5",
		"2.5 B4 1.5",
		"0 A4 2.5",
		"2 F#4 2",
		"0 E4 3",
		"2.5 C#4 2.5",
	),
)

ARRANGEMENTS = {
	"A": Arrangement(
		lead="piano",
		pattern=((0, 0, 0.60), (0.5, 1, 0.34), (1, 2, 0.28), (2.5, 3, 0.18)),
		first_string_bar=2,
		answer="clarinet",
		master_gain=0.804,
	),
	"B": Arrangement(
		lead="vibraphone",
		lead_gain=0.6,
		double="harp",
		double_gain=0.55,
		pattern_instrument="harp",
		pattern=((0, 0, 0.60), (0.5, 1, 0.34), (1, 2, 0.28), (2.5, 3, 0.18)),
		first_string_bar=6,
		master_gain=0.902,
	),
}


if __name__ == "__main__":
	sys.exit(run_arrangements(SCORE, ARRANGEMENTS, "S_Music_FarmMorning3", __doc__.splitlines()[0]))
