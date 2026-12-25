# Voice acting review

A strict review of the voice acting work described in [VoiceActing.md](../VoiceActing.md), done on 2026-12-02 for @DunderGG. It covers the document, the two tools (`Tools/voice_audition.py`, `Tools/voice_word_check.py`), their tests, the setup notes in `Tools/README.md`, and the licensing and project rules around them. Nothing in the system was changed. This file is spoiler-free.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [L4 · The "never downloads anything" setting can be switched off from outside](#low) | ✅ Done | Archived: [resolved finding L4](ResolvedFindingsArchive.md#l4-the-never-downloads-anything-setting-can-be-switched-off-from-outside). |
| [L5 · Number and abbreviation spellings cause false flags](#low) | ✅ Done | Archived: [resolved finding L5](ResolvedFindingsArchive.md#l5-number-and-abbreviation-spellings-cause-false-flags). |
| [L8 · The first audition is kept in agent scratch space](#low) | 🔴 Open | Locate the original audition or a backup, move it out of agent scratch, and update the guide. The documented folder was absent when checked. |
| [N4 · Word-check imports in tests](#nits) | 🔴 Open | Use the same word-check import in both test files. |
| [L6 · Test gaps](#low) | ✅ Done | Added direct model-free tests for token-budget maths and the cap-hit boundary. Archived: [resolved finding L6](ResolvedFindingsArchive.md#l6-test-gaps). |
| [S3 · AI voice release considerations](#scope-and-cost-risks-managers-view) | ⏸️ Deferred | Store disclosure and review of AI audio are [release work](../../LICENSING.md#what-we-checked-and-what-we-dont-know). |
| [S1 · Listening cost and amount of voicing](#scope-and-cost-risks-managers-view) | ✅ Done | The maintainer limited the current scope to a few voiced lines. Full voicing waits for locked dialogue. |
| [S2 · Fit with the sound direction](#scope-and-cost-risks-managers-view) | ✅ Done | The [game design](../GameDesign.md#12-presentation) records the decision to keep talks text-led with limited voiced lines. |
| [H1 · The word check misses single wrong, skipped or extra words](#h1-the-word-check-misses-single-wrong-skipped-or-extra-words) | ✅ Done | Archived: [resolved finding H1](ResolvedFindingsArchive.md) |
| [M1 · A run that crashes halfway leaves a misleading report](#m1-a-run-that-crashes-halfway-leaves-a-misleading-report) | ✅ Done | Archived: [resolved finding M1](ResolvedFindingsArchive.md) |
| [M2 · No decision log entry](#m2-no-decision-log-entry) | ✅ Done | Archived: [resolved finding M2](ResolvedFindingsArchive.md) |
| [M3 · The plan for voices in the game leaves out rules that are already set](#m3-the-plan-for-voices-in-the-game-leaves-out-rules-that-are-already-set) | ✅ Done | Archived: [resolved finding M3](ResolvedFindingsArchive.md) |
| [L1 · Two characters whose names differ only in capitals overwrite each other](#low) | ✅ Done | Archived: [resolved finding L1](ResolvedFindingsArchive.md#l1-two-characters-whose-names-differ-only-in-capitals-overwrite-each-other). |
| [L2 · The language isn't checked before the slow part](#low) | ✅ Done | Archived: [resolved finding L2](ResolvedFindingsArchive.md#l2-the-language-isnt-checked-before-the-slow-part). |
| [L3 · The model check only sees that the folder exists](#low) | ✅ Done | Archived: [resolved finding L3](ResolvedFindingsArchive.md#l3-the-model-check-only-sees-that-the-folder-exists). |
| [L7 · The licensing records don't mention AI voices yet](#low) | ✅ Done | Archived: [resolved finding L7](ResolvedFindingsArchive.md#l7-the-licensing-records-dont-mention-ai-voices-yet). |
| [N1 · Graphics memory units](#nits) | ✅ Done | — |
| [N2 · Rerun and overwrite advice](#nits) | ✅ Done | — |
| [N3 · Same-seed repeatability wording](#nits) | ✅ Done | — |

## Summary

**Verdict: good foundation, changes needed before you rely on it.** There is no critical problem: nothing unsafe is in the game or the repository, the licences of the tools are fine, and the 18 unit tests pass.

What you built is smaller than "a voice acting system", and it's worth being clear about that. It is an **audition kit**: it makes trial voices on your PC so you can choose them by ear, and checks the words automatically. Nothing plays voices in the game yet, and no voice has been chosen. That is the right order to do things in, but the hard and expensive part (putting voices into the game, and listening to every line) is still ahead.

The most important findings:

1. **The automatic word check misses the mistakes it promises to catch (High).** It only raises a flag when more than 15% of a line's words are wrong. In a 20-word line that means three or more mistakes. A single dropped or invented word, which is the most common fault, is never flagged in a line of normal length. Five clips of the first audition had one or two word differences and all passed without a flag.
2. **A failed run can leave a report that describes the wrong clips (Medium).** If generation crashes halfway, the folder holds new clips next to the old report, and a later word check scores the new audio against the old scripts.
3. **The design decisions aren't in the decision log (Medium).** The reasons for choosing these tools live only in a roadmap item that will be archived.
4. **The plan for voices in the game leaves out rules that are already fixed (Medium).** Section 15 lists open questions, but not the project rules the future design must follow (memory, loading, packaging, captions, the store's AI disclosure, and where the chosen voices are kept safe).

Two licensing wording changes need your yes (see "Decisions for you" at the end).

### Counts

| Severity | Count | Meaning |
|---|---|---|
| Critical | 0 | Breaks the game, loses data or creates a legal problem now |
| High | 1 | A promise the tools make is false, and you'd rely on it |
| Medium | 3 | Will cause real trouble later if not fixed |
| Low | 8 | Worth fixing when the tools are next touched |
| Nit | 4 | Wording and tidiness |
| Scope risk | 3 | Management concerns, not bugs |

## How the review was done

A separate reviewer agent (not the one that built the tools) read the Python line by line, checked every claim in `VoiceActing.md` against the code, ran the unit tests with a plain Python, recalculated the first audition's word scores from its `report.json` (numbers only, no dialogue), and checked the licences of the models and libraries installed in `C:\Tools\qwen3-tts`. I checked its main findings against the code before writing this. The full technical report is in `Saved/AgentWork/voice-acting-review/review.md` on your PC.

Several items on the usual checklist don't apply yet, because there is no C++, no data asset and no voice audio in the game: the include-direction layers, the logging macro, saving, Shipping-build safety, mod IDs. Finding M3 below turns them into rules the future design has to follow, so they aren't forgotten.

## Scope and cost risks (manager's view)

These aren't bugs. They are what I'd raise as your manager before more time goes into voices.

- **S1. Listening is the real cost, not generating.** The tools make about one second of audio per 2.3 seconds of graphics card time, which is cheap. But no tool can judge acting, so every line has to be listened to by you, and a bad take means another round. At a few hundred lines per character this is days of listening per character, repeated every time the writer changes a line. Before any more tool work, decide question 1 of section 15 (how much is voiced). A short spoken greeting per character with text for the rest costs a fraction of full voicing, and many games of this kind do exactly that.
- **S2. Voices go against the game's current sound direction.** The sound plan (`Docs/Systems/14-AudioSounds.md`) asks for quiet, text-led talks with "nothing that sounds like a voice". Voicing is a game design decision that changes that. It should go through the game designer and be recorded in `Docs/GameDesign.md` before production starts, not be decided by the tools existing.
- **S3. AI voices carry a reputation and store cost.** Steam requires shipped AI voices to be declared on the store page, and some players avoid games that use them. That doesn't make it wrong, but it is a decision about how the game is presented, and it's yours. The project is a prototype, so there is no hurry: the audition kit can wait until the dialogue is settled.

My recommendation: keep the audition kit, fix H1 and M1 (a small job), record the decision (M2), and put voices in the game on hold until you've decided S1 and S2.

## High

### H1. The word check misses single wrong, skipped or extra words

Archived as [resolved finding H1](ResolvedFindingsArchive.md#h1-the-word-check-misses-single-wrong-skipped-or-extra-words).
## Medium

### M1. A run that crashes halfway leaves a misleading report

Archived as [resolved finding M1](ResolvedFindingsArchive.md#m1-a-run-that-crashes-halfway-leaves-a-misleading-report).
### M2. No decision log entry

Archived as [resolved finding M2](ResolvedFindingsArchive.md#m2-no-decision-log-entry).
### M3. The plan for voices in the game leaves out rules that are already set

Archived as [resolved finding M3](ResolvedFindingsArchive.md#m3-the-plan-for-voices-in-the-game-leaves-out-rules-that-are-already-set).
## Low

### L1. Two characters whose names differ only in capitals overwrite each other

Archived as [resolved finding L1](ResolvedFindingsArchive.md#l1-two-characters-whose-names-differ-only-in-capitals-overwrite-each-other).

### L2. The language isn't checked before the slow part

Archived as [resolved finding L2](ResolvedFindingsArchive.md#l2-the-language-isnt-checked-before-the-slow-part).

### L3. The model check only sees that the folder exists

Archived as [resolved finding L3](ResolvedFindingsArchive.md#l3-the-model-check-only-sees-that-the-folder-exists).

### L4. The "never downloads anything" setting can be switched off from outside

Archived as [resolved finding L4](ResolvedFindingsArchive.md#l4-the-never-downloads-anything-setting-can-be-switched-off-from-outside).

### L5. Number and abbreviation spellings cause false flags

Archived as [resolved finding L5](ResolvedFindingsArchive.md#l5-number-and-abbreviation-spellings-cause-false-flags).

### L6. Test gaps

Archived as [resolved finding L6](ResolvedFindingsArchive.md#l6-test-gaps).

### L7. The licensing records don't mention AI voices yet

Archived as [resolved finding L7](ResolvedFindingsArchive.md#l7-the-licensing-records-dont-mention-ai-voices-yet).

### L8. The first audition is kept in agent scratch space

`VoiceActing.md:80` refers to `Saved/AgentWork/`, which gets cleared. Locate the original audition or a backup, move it out of agent scratch, and update the guide.

## Nits

- **N1.** `report.md` labels graphics memory "GB" where it's GiB, and the measured peak leaves out some memory, so "about 5 GB free" is tight (`voice_audition.py:224, 304`).
- **N2.** `VoiceActing.md:234` says to rerun into a new folder, then warns the rerun overwrites the reference clip, which happens only in the same folder.
- **N3.** `Tools/README.md:35` says the same seed repeats a take exactly; `VoiceActing.md:249` rightly says it may differ on other hardware. Match the README to the document.
- **N4.** The two test files import the word check module in two different ways, which could confuse a future test.

## Checked and fine

- The licences: Qwen3-TTS code and both models (and the speech tokenizer inside them) are Apache-2.0, Whisper is MIT, and the Python libraries are permissive and only used on your PC. Apache-2.0 puts no conditions on the generated audio. No store-bought or downloaded voice is in the repository.
- The new files carry the GPL licence header, and `LICENSING.md` already covers `Tools/*.py`.
- The length cap that stops a runaway clip is calculated correctly and has plenty of margin.
- Repeatable takes: the random seed is set before every clip, so running one character alone gives the same take as a full run. The document's seed table matches the code.
- Only one model is on the graphics card at a time, and each is freed before the next loads.
- Bad input stops the run before any model loads and changes nothing on disk. The exit codes match the document.
- Spoilers: the document and the setup notes use made-up examples, and real clips and reports stay in the ignored `Saved/` folder.
- The document's timings, memory figure and first-audition scores match the recorded data, and its description of the dialogue system matches the code.

## Decisions for you

These change licensing wording, which only you can approve. **Both approved by @DunderGG on 2026-12-02 and made the same day** (with the L7 additions to `VoiceActing.md` sections 11 and 13):

1. Add AI-generated voices and audio to the "Still to check" list in `LICENSING.md`, covering copyright and resemblance to real voices. **I recommend yes.**
2. Extend the AI paragraph in `CONTRIBUTING.md` section 11 so it covers audio and voices as well as images and models. **I recommend yes.**

And one game design decision before more voice work: how much of the game is voiced, if any (S1 and S2). **I recommend deciding it, with the game designer's options, before fixing anything beyond H1 and M1.**
