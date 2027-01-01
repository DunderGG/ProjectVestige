# Music design

What the game's music should sound like, which pieces there are and how a new one gets made. The other half of the sound documentation is already elsewhere:

- [14-Audio.md](../Systems/14-Audio.md) covers how sound works in the game and, under [Making music](../Systems/14-Audio.md#making-music), how a score in a script becomes a WAV.
- [14-AudioSounds.md](../Systems/14-AudioSounds.md) lists every sound and piece of music with its trigger, and says whether it is in the game yet.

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

Music is an event, and the wind, birds and owls carry the time between. On the farm, a short piece plays at four moments of the day and ends by itself. Nothing loops during chores: from 06:00 to 22:00 takes about 11 minutes, so a one-minute loop would play some ten times every day. The title screen is the exception, since the player may leave it open and silence there feels broken.

| Moment | Starts | Picks from |
| --- | --- | --- |
| **Morning** | Four seconds after the day opens, as today | The three morning tunes, in five recordings |
| **Late morning** | About 10:30 | The two daytime tunes, in four recordings |
| **Afternoon** | About 15:00 | The other daytime tune |
| **Evening** | About 19:30, so it plays through sunset at 20:00 | The two evening tunes, in four recordings |

Every new tune has two recordings, A and B: the same notes played by different instruments. @DunderGG liked all of them on 2026-12-28 and asked to keep them all and let the game pick at random. It does, within limits, because plain chance would play the same tune two evenings in a row half the time:

- **A moment only picks from its own set.** The evening tunes are slower and calmer than the morning's, and they would sound wrong at sunrise.
- **Never the same tune twice in a row.** A and B count as one tune. A morning or an evening never repeats the tune of the day before, and the late morning and the afternoon of one day never share a tune.
- **Otherwise it is random,** which tune and then which recording. The day's number decides, so a day loaded again sounds the same and every farm hears the same order. With only two evening tunes, that means they alternate and the recording is the surprise. The same goes for the afternoon, which gets the tune the late morning left.

In a season of 28 days, a daytime recording then plays about 14 times, an evening one about 7, and a morning one about 5 (the first tune has a single recording, so about 9). With two tunes for two moments, both daytime tunes play every day, so that set wears thin first.

Three rules cover the timing:

- **Two minutes or so between pieces.** Each piece is 38 to 53 seconds, so music fills about 30% of the time from 06:00 to 22:00. From morning to evening the longest wait is about two and a half minutes.
- **Never on the dot.** A start moves up to 15 game minutes (10 seconds) either way, or the music turns into a clock.
- **The night has none.** After the evening piece, the owls and the wind have the farm to themselves, so staying up late feels different from the day.

One cue a day was too little: @DunderGG's play-test on 2026-12-27 found "too long where there is no music playing" and "what feels like long periods with no sounds at all". The old plan left more than ten minutes without music. More pieces answer that better than a longer one or a loop, because each is heard less often. The four moments, the times and the limits on the random choice are the main session's decision, for @DunderGG to overrule, and they are untested until the pieces play in the game.

## Names

Every tune has a name, and the game shows it when the tune starts, as @DunderGG suggested on 2026-12-28. The names are the writer's, and @DunderGG chose them the same day. He asked for homely things that show a family once lived here and no longer does: a cozy home, and the melancholy that it is gone. Not every name carries the loss, or the cozy would go. Avoid more names shaped like "Hat on the Fencepost", since three is enough. Both recordings of a tune share its name.

| Tune | Name | Why |
| --- | --- | --- |
| Title theme | The Gate Left Open | Its phrase ends open. The title screen doesn't show it |
| Morning 1 | A Pocket of Seeds | A small hope you can carry |
| Morning 2 | How Tall We Were | Children's height marks on a doorframe: bright, but in the past tense |
| Morning 3 | The Quiet Cup | Slow and spare. Nobody drinks from it now |
| Day 1 | Hat on the Fencepost | Work in the sun, lightly swaying |
| Day 2 | Done by Hand | Unhurried work |
| Evening 1 | Boots by the Door | It closes the phrase the title leaves open: someone came home |
| Evening 2 | Apron on Its Hook | The day's work set down, and never picked up again |

**On screen:** one line of text with a small note beside it in the top right corner, which the HUD leaves free. It has no box, or it would look like the game's messages, which ask to be read. It often stands against bright sky, so the text needs a soft shadow or outline. It fades in about two seconds after the tune starts, stays about four seconds and fades out. It shows only the first time a tune plays after the game is started, so at most seven times in a sitting: four a day would be 112 in a season, and a cozy detail would turn into a notification. If a menu, the bag or a talk is open at that moment, or the music is turned off, the name is skipped and may show the next time. The game doesn't save which names were shown.

**To change a name,** edit the table and run `EditorScripts/SetUpFarmMusic.py` with the editor closed. The game's texts come from this table.

## Instruments

| Instrument | Role |
| --- | --- |
| Piano | The main voice. It carries the title's melody and the morning's accompaniment |
| Harp | The melody of the first morning tune and of several later recordings, answers, and the broken chords under some pieces |
| Strings (cellos, violas, violins, double bass) | Long, soft chords underneath. They come in late or start thin, so a piece has somewhere to grow. The cellos lead once, in a recording of the second daytime tune |
| Clarinet | Long notes that answer the piano. It leads once, in a recording of the first daytime tune. One wind instrument is enough |
| Vibraphone | Doubles a melody softly, for a little shine. It leads once, in a recording of the third morning tune, and answers in one of the first daytime tune |

Three to five of these in a piece is plenty. Both source libraries hold more instruments, and a place could get one of its own, but the piano or the harp stays in every piece so the score sounds like one game.

## Pieces

| | Title theme | Farm morning |
| --- | --- | --- |
| **Key and tempo** | G major, 64 beats a minute | D major, 72 beats a minute |
| **Length** | 16 bars, 60 seconds, loops without a seam | 10 bars, 38 seconds, ends by itself |
| **Loudness** | -21.5 LUFS | -23 LUFS |
| **Instruments** | Piano, strings, harp, clarinet, vibraphone | Harp, piano, strings from the fourth bar |
| **Shape** | A four-note phrase with long gaps. The second half repeats it with small changes and ends open, back into the start | The harp leads with the piano softly behind it. It rises in the seventh bar and settles on D |
| **Score** | [make_title_music.py](../../Art/Audio/make_title_music.py) | [make_farm_morning_music.py](../../Art/Audio/make_farm_morning_music.py) |
| **Made by** | Claude | Melody and accompaniment by Codex, arrangement for recorded instruments by Claude |
| **Chosen** | @DunderGG, 2026-12-24, third of three versions | @DunderGG, 2026-12-24, second of two versions |

The farm's six later tunes, by Claude, are played on the same recorded notes. Each script writes both recordings, `S_Music_Farm<Moment><Number>_A` and `_B`:

| Tune | Key and tempo | Length | A | B | Shape |
| --- | --- | --- | --- | --- | --- |
| [Morning 2](../../Art/Audio/make_farm_morning_2_music.py) | F major, 76 | 43 seconds | Piano over harp, strings | Harp and vibraphone over piano, strings, clarinet | The brightest. It climbs to its top note in the seventh bar |
| [Morning 3](../../Art/Audio/make_farm_morning_3_music.py) | A major, 66 | 41 seconds | Piano, strings, clarinet | Vibraphone and harp, late strings | The slowest morning, with wide leaps and long gaps |
| [Day 1](../../Art/Audio/make_farm_day_1_music.py) | C major, 72 | 51 seconds | Piano over harp, strings, clarinet | Clarinet over piano, late strings, vibraphone | Curious and swaying, with a raised fourth near the start |
| [Day 2](../../Art/Audio/make_farm_day_2_music.py) | E flat major, 63 | 51 seconds | Harp doubled by piano, strings, clarinet | Cellos over piano, harp | Low and unhurried, for the heat of the day |
| [Evening 1](../../Art/Audio/make_farm_evening_1_music.py) | D major, 60 | 53 seconds | Piano alone | Piano, strings, double bass, clarinet | Quotes the signature phrase, and at the end closes it |
| [Evening 2](../../Art/Audio/make_farm_evening_2_music.py) | B flat major, 62 | 51 seconds | Harp and vibraphone over piano | Piano, strings, harp | A phrase repeated a third lower, stepping down like the light |

The morning and evening tunes are at -23 LUFS and the daytime ones at -24, a little further under the work.

**The signature phrase** is the first four notes of the title theme: A, D, B, F sharp (up a fourth, down a minor third, down a fourth). A later piece for an important place or moment should quote it, in its own key and rhythm, so the score holds together. The morning cue doesn't: it is older than the title theme, and its melody was already approved.

## What the first two pieces taught

**From what @DunderGG heard and chose** (the conclusions are Claude's):

- **The sound of the instruments was the biggest problem, not the script.** The tunes stayed the same, and he found the real instruments "much nicer". Fix the sound before rewriting a tune.
- **Held notes give calculated sound away first.** The theme's calculated piano passed, but the held chords behind it sounded muffled to him. Brightening them helped less than recorded strings did. In a new piece, listen to the long notes first.
- **Arrangement is worth its own version.** One version of the theme only swapped the instruments and another also shared the tune between more of them. The second one won.

**Useful habits from the work:**

- **Sketch the tune first, dress it later.** Both tunes began as quick sketches and survived the change of instruments, so a sketch is cheap and little of it is wasted.
- **Put the current version in the comparison,** and let one version change only one thing. Otherwise a choice doesn't tell us why it won. The six pieces of 2026-12-27 break this on purpose: their two versions share the tune but change the players and how full it is. @DunderGG kept both of each, so we don't know which he likes better, or why.
- **Write for players, not for a grid.** Notes land up to 16 ms early or late, strings start 0.6 to 0.9 s before their chord so it is already half swelled on the beat, and the piano rings on as if its pedal were down. Nobody has compared the pieces without these, so treat them as good defaults and not as proven.
- **Deliver exactly what was chosen.** The final script is a rewrite of the preview's, so subtract one WAV from the other: what is left should be near silence (about -68 dB for these two).

**From writing the next six (2026-12-27):**

- **Name the first notes before going on.** A sketch for a morning cue opened on the third, fifth and second notes of its key, which is how a very well-known lullaby from a game begins. Our own approved morning cue happens to open on the same three, and then goes elsewhere. @DunderGG compared the two on 2026-12-28 and hears no likeness, so the cue stays. Writing the opening down as steps of the scale, and asking which famous tune starts that way, takes a minute and finds this before anyone listens.

**Not known yet:** how the pieces sound in the game, over the birds and menu sounds, and whether they hold up after many mornings or loops. [PlayTest.md](../PlayTest.md) has a listening check over one farm day, which plays four of the thirteen recordings, and the answers belong here. No check covers a whole season of mornings. The recordings also can't improve a weak tune, so composing is now the part to watch.

## Next pieces

1. **A third daytime tune,** if the play-test finds the daytime set repeats too much.
2. **The town, the seasons and other places** get music when they are built. Their mood is decided then, with the place in front of us.

## Making a new piece

1. Write down its purpose first: where it plays, how often the player will hear it, how it should feel, and whether it ends or loops.
2. Write the score as `Art/Audio/make_<piece>_music.py`, with an existing script as the example. A short piece for the farm uses `farm_cue.py`, as `make_farm_day_1_music.py` does, so its script holds only the notes and who plays them. The [audio guide](../Systems/14-Audio.md#making-music) has the technical rules.
3. Make two or three versions that differ in something a listener notices, such as the lead instrument or how busy it is, and check their levels. [What the first two pieces taught](#what-the-first-two-pieces-taught) says what to compare.
4. @DunderGG chooses by ear. Agents can't hear, so no measurement replaces this step.
5. Before the import, @DunderGG plays the chosen version to a song-recognition app on a phone. If the app names a song, an agent compares our notes with that song's published preview, and @DunderGG listens to the whole song. Rewrite any passage that is too close, then repeat steps 4 and 5. An app mostly recognizes recordings, so no match doesn't prove that the tune is original. A tune that reminds anyone of a song gets the same comparison.
6. Put the chosen WAV in `Art/Export/` with its row in [LicensingRecords.md](../LicensingRecords.md). Add the piece to the table above and to the [sound list](../Systems/14-AudioSounds.md).
7. Import it, and add a listening check in the game to [PlayTest.md](../PlayTest.md). Add what the answer teaches to the lessons above.
8. `vestige-reviewer` reviews the script, the import and the licensing records before the commit.
