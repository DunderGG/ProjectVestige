# Devlog in-world pieces

> **Spoilers.** This names the voice behind the devlog's postcards and what each piece commits to canon. The devlog itself never does.

Every devlog post, published at the separate devlog site, ends with a short, clearly fictional piece from inside the world. @DunderGG decided this on 2026-11-27 ([Lore.md, section 13](Lore.md#13-decision-log)), first for some posts and the same evening for every post, with the voice changing from post to post.

## The postcard voice

The postcards are written by Morrow, the Authority's intermediary ([character sheet](Characters/AuthorityIntermediary.md)), at a time before she learns anything about what the Authority is doing. She is never named in public, and the reader is never meant to work out who writes. Her spoken voice for transmissions is locked in `Art/Audio/Voices/Morrow/` (@DunderGG, 2026-12-02); the public sees it only as an unnamed woman's voice.

## Spoiler rules

These hold for every piece, whatever the voice.

- **No faction.** Never name the Authority or use its vocabulary (assignment, program, service roles, the Continuance as a mandate, its seal).
- **Settled facts only.** A piece may hint at a fact about the person only when it is settled in this folder, and at the world no deeper than the early chapter: what the player can know in Phases 1 and 2 of [StoryTimeline.md](StoryTimeline.md) before "First irregularities" (ordinary life, weather, haze, farming, towns). Never the war's causes, the trials or the family's fate.
- **Never the body.** No hint of the mechanical body, the unchanging face or the conversion.
- **No identity.** No name, pronoun, place or past.
- **No invitation.** No call to action, no "come find me", no address, nothing the reader is asked to do.
- **No knowing wink.** Nothing that tells the reader a secret is there to find.

## Form

- 3 to 6 short lines, about 70 words.
- Opens with a header: a short in-world description of what the piece is ("A postcard with no address, held at the post office for collection."). No "From the world of the game" label; the separate card under the sign-off marks it as fiction.
- Ends with a stamp line. On a postcard or a transmission: a 24-hour time and the weather ("18:20. Haze thinning."). On a notice (an ad, notice or sign): the printed thing's own small line, such as a catalogue page or a print code ("Spring catalogue, page 12."), never a time, since a printed thing wasn't written at a moment.
- Shows the world first: each piece gives readers a real glimpse of the world and its history, within the spoiler rules. It may echo its post's mood or a detail, but never retells the post's development work from inside the world (@DunderGG, 2026-12-12).
- **Never looks like an earlier piece** (@DunderGG, 2027-01-01). Compare it with every piece already published, not only the last one. A `kind` may return only when its paper, colours and layout are clearly different at a glance; new words on the same sheet are not enough.
- **Prefers something that was and is no longer** (@DunderGG, 2027-01-01): a small story from a life, a habit or a place that is gone, written by or for one of the characters, or made by one of the companies in [Brands.md](Brands.md). The spoiler rules still win: nobody a player hasn't met is named, and no piece tells a character's fate.

## Frequency

Every post (@DunderGG, 2026-11-27, replacing "about one in four, never two in a row"). Never announced or labelled as a series. The voice changes from post to post, so the same voice doesn't end two posts in a row.

## Other voices

All under the same spoiler rules. The piece's `kind` sets how the devlog site draws it. The kinds used so far are `postcard`, `notice`, `form`, `service-tag`, `transmission`, `photographs` and `kitchen-printout`. Each has one look, and that look is now used: a new piece gets a new kind, or an old kind redrawn so it is clearly different at a glance (see [Form](#form)).

- **Old ads, notices and signs** (`notice`): printed things still around from before the war, or put up since. The brand behind a printed piece has its voice and guardrails in [Brands.md](Brands.md); a brand not yet listed there gets its entry before the piece is written.
- **Found postcards from strangers** (`postcard` or `form`; first used 2026-12-11, approved by @DunderGG 2026-12-12): ordinary post written before the war by someone unnamed and never met, never sent, showing everyday life in the Automation Age. Never the sleeper's family, never found at the farm, and no name, gender or place for the writer, so no reader takes it for a character to look for. Morrow's postcards keep their own voice; a stranger's card is plainly someone else's everyday life.
- **Characters the game already shows** (Hob, the farm's machines): only once a player has met them in the build, and never naming or introducing anyone a player hasn't met.
- **Intercepted transmissions from Morrow** (`transmission`; approved by @DunderGG on 2026-11-27): occasional, a few lines, clearly fiction, hinting only at lore that won't change and checked against this folder. The speaker is never named and the transmission never reveals who she speaks for or that she speaks for anyone; all the postcard rules above apply.

## Who writes and approves

The devlog editor never writes these pieces. The writer (`vestige-writer`) writes each one, and @DunderGG approves each piece before it is published.

Before publishing, check:

1. Every spoiler rule above.
2. Lore consistency: each fact hinted is settled in this folder and matches the decision log.
3. Length (3 to 6 lines, about 70 words) and the stamp line.
4. The previous post's piece used a different voice.
5. The drawn piece, seen beside every earlier one, looks like none of them: paper, colours and layout.
6. It tells of something that was and is no longer, or there is a reason it doesn't.
7. @DunderGG's approval of this piece.

Then add the piece's row to the table below.

The public-side text in the devlog repository (its `CLAUDE.md` and `PUBLISHING.md`) is spoiler-free: it says such pieces exist and who writes and approves them, and names no character or faction.

## Published pieces

One row per piece, by post and date only. Never quote a piece's text here.

| Post | Date | Voice | Hint | Commits |
|---|---|---|---|---|
| How it started | 2026-11-08 | Postcard | The unassigned-want hint (Morrow's wish for a part of life no one assigned) | That this person once kept a small turnip patch where she was staying |
| Hello from the farm | 2026-11-27 | Old seed ad (notice) | None beyond the early chapter: pre-war ads are still around, and robots once did the house chores | A pre-war seed brand, Sure-Sprout *(working name)* ([Brands.md](Brands.md#sure-sprout-working-name)) |
| Stars, and the sound of money | 2026-12-04 | Transmission, voiced (Morrow's locked voice, with radio static) | The unassigned-want hint (one part of the night that is just hers), with her caution as tension | Nothing new: she travels at night and is careful not to say where she is |
| Off the grey floor | 2026-12-11 | Found pre-printed card from an unnamed pre-war stranger (form, not Morrow); approved by @DunderGG 2026-12-12 | Early-chapter history only: before the war, household machines made people's everyday choices and wrote their letters ([Lore.md, section 3](Lore.md#thinking-machines)); a faint hint of the core theme in one line written by hand | That household machines filled in pre-printed postcards for their owners; nowhere named, no brand |
| Room for the farm | 2026-12-18 | Inspection tag from Hearthwell Mechanical *(working name)* (service tag); published by @DunderGG | None beyond the early chapter: farm machines were once inspected by the book, whatever the inspection missed | That Hearthwell made the brass two-armed sprinkler that waters the eight plots around it, and that its irrigation machines got numbered inspections ([Brands.md](Brands.md#hearthwell-mechanical-working-name)) |
| A dashboard for the farm | 2026-12-25 | Three found photographs with pencilled backs, from an unnamed photographer (photographs, not Morrow); published by @DunderGG | Early-chapter history only: farming before and after the machines took over the harvest; a faint hint of the core theme in the last picture and its note | That small, round, cream and brass robots worked the grain fields before the war, and that Hearthwell advertised harvest machines on roadside signs ([Brands.md](Brands.md#hearthwell-mechanical-working-name)). The photographer, the person in the pictures and the place stay unnamed |
| Someone to hold the hoe | 2027-01-01 | Recipe record from a Hearthwell Mechanical *(working name)* kitchen machine (kitchen printout); published by @DunderGG | Early-chapter history only: households let machines do the remembering ([Lore.md, section 3](Lore.md#thinking-machines)); a faint hint of the core theme in the last entry | That Hearthwell made kitchen machines that kept a household's recipes and asked the family to judge the result, and its line "the taste of home, every time" ([Brands.md](Brands.md#hearthwell-mechanical-working-name)). The family, the grandmother and the town stay unnamed, and they are not the sleeper's family |
