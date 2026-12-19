# Voice acting review

A strict review of the voice acting work described in [VoiceActing.md](../VoiceActing.md), done on 2026-12-02 for @DunderGG. It covers the document, the two tools (`Tools/voice_audition.py`, `Tools/voice_word_check.py`), their tests, the setup notes in `Tools/README.md`, and the licensing and project rules around them. Nothing in the system was changed. This file is spoiler-free.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [L4 · The "never downloads anything" setting can be switched off from outside](#low) | 🔴 Open | Force offline mode even when the environment already sets it. |
| [L5 · Number and abbreviation spellings cause false flags](#low) | 🔴 Open | Reduce false word-check flags for number and abbreviation variants. |
| [L8 · The first audition is kept in agent scratch space](#low) | 🔴 Open | Locate the original audition or a backup, move it out of agent scratch, and update the guide. The documented folder was absent when checked. |
| [N4 · Word-check imports in tests](#nits) | 🔴 Open | Use the same word-check import in both test files. |
| [L6 · Test gaps](#low) | ⚠️ Partial | The main run and report writing have model-free tests. Direct length-cap coverage remains. |
| [S3 · AI voice release considerations](#scope-and-cost-risks-managers-view) | ⏸️ Deferred | Store disclosure and review of AI audio are [release work](../../LICENSING.md#still-to-check). |
| [S1 · Listening cost and amount of voicing](#scope-and-cost-risks-managers-view) | ✅ Done | The maintainer limited the current scope to a few voiced lines. Full voicing waits for locked dialogue. |
| [S2 · Fit with the sound direction](#scope-and-cost-risks-managers-view) | ✅ Done | The [game design](../GameDesign.md#12-presentation) records the decision to keep talks text-led with limited voiced lines. |
| [H1 · The word check misses single wrong, skipped or extra words](#h1-the-word-check-misses-single-wrong-skipped-or-extra-words) | ✅ Done | Every word difference is flagged for listening. |
| [M1 · A run that crashes halfway leaves a misleading report](#m1-a-run-that-crashes-halfway-leaves-a-misleading-report) | ✅ Done | Interrupted runs leave an incomplete report that downstream tools refuse. |
| [M2 · No decision log entry](#m2-no-decision-log-entry) | ✅ Done | The audition tools have a 2026-12-02 [decision log entry](../DecisionLog.md). |
| [M3 · The plan for voices in the game leaves out rules that are already set](#m3-the-plan-for-voices-in-the-game-leaves-out-rules-that-are-already-set) | ✅ Done | The [voice guide](../VoiceActing.md#15-voices-in-the-game) records the rules, and the [system guide](../Systems/28-Voice.md) documents the in-game implementation. |
| [L1 · Two characters whose names differ only in capitals overwrite each other](#low) | ✅ Done | — |
| [L2 · The language isn't checked before the slow part](#low) | ✅ Done | — |
| [L3 · The model check only sees that the folder exists](#low) | ✅ Done | — |
| [L7 · The licensing records don't mention AI voices yet](#low) | ✅ Done | — |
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

- **Where:** `Tools/voice_word_check.py:41` (the 0.15 limit) and `:198`; the claims in that file's opening comment, `Tools/README.md:13` and `Docs/VoiceActing.md:199` and `:208`.
- **What's wrong:** the check counts the word differences between the script and what Whisper heard, divides by the number of words in the script, and flags a clip only above 0.15. One mistake is flagged only in lines of 6 words or fewer. The first audition's lines were 10 to 46 words long, and the dialogue limit allows about 25 to 30, so real lines are always in the range where one mistake passes. Rescoring the first audition: 37 clips matched exactly, 4 had one difference and 1 had two. None was flagged, and nobody knows yet whether those were Whisper mishearing or a real dropped word.
- **Why it matters:** no agent can hear, so this check is the only automatic guard. The documents say it "catches a skipped, repeated or invented word", which is false for any normal line. If you trust "no clip flagged", you'll skip exactly the clips you should listen to.
- **Fix:** keep the score, but also list the differing words themselves for each clip in `words.md` and `report.json` (missing, extra, swapped). Mark any clip with one or more differences as "listen", and a clip over 0.15 as "probably broken". Add tests: a 20-word script with one skipped word is marked and the word is named; the same for an inserted word. Then correct the three documents.

## Medium

### M1. A run that crashes halfway leaves a misleading report

**Fixed 2026-12-05.** The audition clears stale reports and keeps an incomplete JSON checkpoint after each generation pass. It marks the new report complete after the requested checks and report writes finish. The standalone word checker and voice-profile tool refuse incomplete reports and continue to accept older valid reports. A model-free regression test simulates a crash in the clone pass.

- **Where:** `Tools/voice_audition.py:331-342`; the warning in `Docs/VoiceActing.md:170`.
- **What's wrong:** the run deletes the old `words.md` at the start but not the old `report.json` and `report.md`, and writes the new report only at the very end. If the second pass crashes (out of graphics memory, a driver error), all measurements from the first ten minutes are lost, and the folder holds new clips beside the previous run's report. Running the word check on that folder afterwards scores the new audio against the old scripts and rewrites the stale report as if it were current.
- **Fix:** delete all three reports at the start of a run. Write `report.json` after each pass with `"complete": false` and set it to `true` at the end, and have the word check refuse an incomplete report. Add a test that fakes a crash in the second pass.

### M2. No decision log entry

- **Where:** `Docs/DecisionLog.md` has nothing about voices.
- **What's wrong:** the project's rule 10 (`AGENTS.md`) asks for a log entry for every design choice with real alternatives. These are: local Qwen3-TTS for auditions (ElevenLabs, Azure, Kokoro, Piper and XTTS rejected), the Whisper word check, pinned model versions, clips kept out of the repository, and your approval of 2026-12-02 for auditions only. The reasons are in the roadmap item, which moves to the archive when it's ticked.
- **Fix:** one entry of about 100 words linking `VoiceActing.md`. Recording an approval you already gave needs no new yes.

### M3. The plan for voices in the game leaves out rules that are already set

- **Where:** `Docs/VoiceActing.md` section 15 (`:278-301`).
- **What's wrong:** section 15 is the starting brief for the future design. It lists good open questions, but not the rules the design must follow anyway, so a future designer could miss them:
  - **Game rules never play sounds** (rule 9). The conversation code decides what is said; a separate presentation part listens for "a line was shown" and plays the clip.
  - **A reworded line keeps its old clip.** Clips are to be found by the line's key, and a typo fix keeps the key, which is good. But a real rewrite also keeps the key, so the old audio would play under the new text with no warning. Each clip should store a fingerprint of the text it was made from, and an automatic test should compare it with the current text.
  - **Memory and loading** (rule 12). An hour of voice is about 165 MB uncompressed. Clips must be streamed or loaded per conversation, never loaded in a way that freezes the game.
  - **Packaging.** Clips that are referenced only loosely must be registered with the Asset Manager, or Unreal leaves them out of the packaged game and they are silent for players.
  - **Mods.** A mod's lines may have no voice; an unvoiced line must still work as text.
  - **Captions.** The text stays on screen for voiced lines, and is the source of truth.
  - **Store disclosure.** Shipped AI voices must be declared on the Steam page.
  - **Keeping the chosen voices safe.** A voice is its reference clip, which can't be remade exactly on other hardware, and today it lives only in `Saved/`, which Git ignores and nothing backs up. Where it's kept has to be decided before the first voice is chosen, not at production.
- **Fix:** add a short "Rules already set" list above the questions, linking each rule. No design answers are needed yet.

## Low

- **L1. Two characters whose names differ only in capitals overwrite each other** (`Tools/voice_audition.py:119-122`). Windows treats `Hob` and `hob` as the same file name. Fix: compare names case-insensitively, with a test.
- **L2. The language isn't checked before the slow part** (`voice_audition.py:114`, `voice_word_check.py:134`). An unsupported language fails after a model has loaded, and the word check always assumes English. Fix: check the language against the model's list at the start, and refuse a non-English sheet with the word check on.
- **L3. The model check only sees that the folder exists** (`voice_audition.py:67-73`, `voice_word_check.py:180-182`). A half-finished download passes and fails later. Whisper's version isn't checked at all, though the setup notes pin it. Fix: check the model files themselves, and Whisper's version.
- **L4. The "never downloads anything" setting can be switched off from outside** (`voice_audition.py:49`, `voice_word_check.py:113`). The tools set offline mode only if it isn't already set. Today every load reads a local folder, so the risk is small. Fix: always force it on.
- **L5. Number and abbreviation spellings cause false flags** (`voice_word_check.py:94`). "first" against "1st", "2.5", years, "$5" and "OK" against "okay" all count as errors. Harmless today, but noisy once H1 shows every difference. Fix: handle these cases and narrow the document's claim to whole numbers.
- **L6. Test gaps** (`Tools/tests/test_voice_audition.py`). The main run itself, the length cap maths and the report writing have no tests. All can be tested without a model by faking the slow parts.
- **L7. The licensing records don't mention AI voices yet** (`LICENSING.md` "Still to check", `CONTRIBUTING.md` section 11). Nothing is shipped, so nothing is wrong yet. Two risks should be written down: purely AI-made audio may not be protected by copyright (the US Copyright Office's 2025 report), so the CC licence may not stop others reusing it; and a designed voice can still sound like a real person, since the model's training data isn't public. Fix: add both to `VoiceActing.md` section 13 now, and add "doesn't sound like a known person" to the listening checklist in section 11. Changing `LICENSING.md` and `CONTRIBUTING.md` needs your yes.
- **L8. The first audition is kept in agent scratch space** (`VoiceActing.md:80`). `Saved/AgentWork/` gets cleared. Fix: copy it to `Saved/VoiceAudition/` or a backup and point the document there.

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
