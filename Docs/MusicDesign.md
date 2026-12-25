# Music design

What the game's music should sound like, which pieces there are and how a new one gets made. The other half of the sound documentation is already elsewhere:

- [14-Audio.md](Systems/14-Audio.md) covers how sound works in the game and, under [Making music](Systems/14-Audio.md#making-music), how a score in a script becomes a WAV.
- [14-AudioSounds.md](Systems/14-AudioSounds.md) lists every sound and piece of music with its trigger, and says whether it is in the game yet.

## Direction

The music sounds like a few people playing quietly in a room, not like a film score. It is warm, a little wistful and never in a hurry, because the farm is a good place in a world that isn't. @DunderGG set the direction on 2026-12-24 by choosing the title theme and the morning cue by ear, over versions made from calculated tones: "the real instruments sound much nicer". The rest of this section is read from those two pieces, and @DunderGG can overrule any of it.

- **Recorded instruments only.** No synthesizers, even though the world is full of machines. Robots and machines already make the electronic sounds, so an acoustic score stays apart from them.
- **Space is part of the melody.** Phrases are short, with a rest or a quiet answer from another instrument after each. When a piece feels empty, leave it that way before adding a part.
- **Slow and steady:** 60 to 76 beats a minute, in 4/4, with no drums.
- **Major keys with soft edges.** The chords carry added notes (sevenths, ninths), which keeps them from sounding either cheerful or sad.
- **Quiet:** between -24 and -21 LUFS, so the music sits under the farm's sounds at the default volumes.
- **Avoid** big swells, busy strumming, a melody that sounds like a jingle, and anything that resembles a tune from another game, film or composer.

A place or a moment that needs something else, such as a storm or a danger, is a new decision: record it here before writing the piece.

## When music plays

Music is an event, and the wind, birds and owls carry the rest of the day. On the farm, one short piece plays in the morning and ends by itself. Nothing loops during chores: from 06:00 to 22:00 takes about 11 minutes, so a one-minute loop would play some ten times every day. The title screen is the exception, since the player may leave it open and silence there feels broken.

## Instruments

| Instrument | Role |
| --- | --- |
| Piano | The main voice. It carries the title's melody and the morning's accompaniment |
| Harp | The morning's melody, and short rising answers in the title |
| Strings (cellos, violas, violins, double bass) | Long, soft chords underneath. They come in late or start thin, so a piece has somewhere to grow |
| Clarinet | Long notes that answer the piano. One wind instrument is enough |
| Vibraphone | Doubles a melody very softly in the middle of a piece, for a little shine |

Three to five of these in a piece is plenty. Both source libraries hold more instruments, and a place could get one of its own, but the piano or the harp stays in every piece so the score sounds like one game.

## Pieces

| | Title theme | Farm morning |
| --- | --- | --- |
| **Key and tempo** | G major, 64 beats a minute | D major, 72 beats a minute |
| **Length** | 16 bars, 60 seconds, loops without a seam | 10 bars, 38 seconds, ends by itself |
| **Loudness** | -21.5 LUFS | -23 LUFS |
| **Instruments** | Piano, strings, harp, clarinet, vibraphone | Harp, piano, strings from the fourth bar |
| **Shape** | A four-note phrase with long gaps. The second half repeats it with small changes and ends open, back into the start | The harp leads with the piano softly behind it. It rises in the seventh bar and settles on D |
| **Score** | [make_title_music.py](../Art/Audio/make_title_music.py) | [make_farm_morning_music.py](../Art/Audio/make_farm_morning_music.py) |
| **Made by** | Claude | Melody and accompaniment by Codex, arrangement for recorded instruments by Claude |
| **Chosen** | @DunderGG, 2026-12-24, third of three versions | @DunderGG, 2026-12-24, second of two versions |

**The signature phrase** is the first four notes of the title theme: A, D, B, F sharp (up a fourth, down a minor third, down a fourth). A later piece for an important place or moment should quote it, in its own key and rhythm, so the score holds together. The morning cue doesn't: it is older than the title theme, and its melody was already approved.

## What the first two pieces taught

**From what @DunderGG heard and chose** (the conclusions are Claude's):

- **The sound of the instruments was the biggest problem, not the script.** The tunes stayed the same, and he found the real instruments "much nicer". Fix the sound before rewriting a tune.
- **Held notes give calculated sound away first.** The theme's calculated piano passed, but the held chords behind it sounded muffled to him. Brightening them helped less than recorded strings did. In a new piece, listen to the long notes first.
- **Arrangement is worth its own version.** One version of the theme only swapped the instruments and another also shared the tune between more of them. The second one won.

**Useful habits from the work:**

- **Sketch the tune first, dress it later.** Both tunes began as quick sketches and survived the change of instruments, so a sketch is cheap and little of it is wasted.
- **Put the current version in the comparison,** and let one version change only one thing. Otherwise a choice doesn't tell us why it won.
- **Write for players, not for a grid.** Notes land up to 16 ms early or late, strings start 0.6 to 0.9 s before their chord so it is already half swelled on the beat, and the piano rings on as if its pedal were down. Nobody has compared the pieces without these, so treat them as good defaults and not as proven.
- **Deliver exactly what was chosen.** The final script is a rewrite of the preview's, so subtract one WAV from the other: what is left should be near silence (about -68 dB for these two).

**Not known yet:** how the pieces sound in the game, over the birds and menu sounds, and whether they hold up after many mornings or loops. [PlayTest.md](PlayTest.md) has a listening check for each piece, and the answers belong here. No check covers a whole season of mornings. The recordings also can't improve a weak tune, so composing is now the part to watch.

## Next pieces

1. **More morning cues.** A season has 28 mornings, and the same 38 seconds on each of them will wear thin before anything else does. Two more cues in the same style would do. The game plays only one today, so choosing between them needs a design first ([roadmap](Roadmap.md#6-before-a-public-release)).
2. **The town, the seasons and other places** get music when they are built. Their mood is decided then, with the place in front of us.

## Making a new piece

1. Write down its purpose first: where it plays, how often the player will hear it, how it should feel, and whether it ends or loops.
2. Write the score as `Art/Audio/make_<piece>_music.py`, with one of the two existing scripts as the example. The [audio guide](Systems/14-Audio.md#making-music) has the technical rules.
3. Make two or three versions that differ in something a listener notices, such as the lead instrument or how busy it is, and check their levels. [What the first two pieces taught](#what-the-first-two-pieces-taught) says what to compare.
4. @DunderGG chooses by ear. Agents can't hear, so no measurement replaces this step.
5. Put the chosen WAV in `Art/Export/` with its rows in [LicensingRecords.md](LicensingRecords.md) and [CREDITS.md](../CREDITS.md). Add the piece to the table above and to the [sound list](Systems/14-AudioSounds.md).
6. Import it, and add a listening check in the game to [PlayTest.md](PlayTest.md). Add what the answer teaches to the lessons above.
7. `vestige-reviewer` reviews the script, the import and the licensing records before the commit.
