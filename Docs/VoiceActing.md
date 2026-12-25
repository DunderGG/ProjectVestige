# Voice acting

How Project Vestige turns its written dialogue into character voices with AI text-to-speech: what exists, how each part works, how to run it, its limits and what still has to be designed. This document is spoiler-free: it names only what is already public (the caretaker robot, Hob, and an everyday greeting) and quotes no story dialogue.

> **Status (2026-12-02).** An offline audition pipeline and locked voice profiles exist. They run on a developer PC: the audition makes trial clips so a person can choose voices and checks the clips' words automatically, and a locked profile (Hob's and Morrow's, approved by @DunderGG on 2026-12-02, in `Art/Audio/Voices/`; Morrow's is for devlog clips only, [section 17](#17-locked-voice-profiles)) makes every later line of that character from one approved reference. **No voice audio is in the game and the game has no system that plays voice lines.** Putting AI voices in the game needs @DunderGG's yes and licensing records first ([CONTRIBUTING.md, section 6](../CONTRIBUTING.md#6-contributing-audio): "Sounds, music or voices made with an AI generator need the maintainer's yes first"; [Systems/14-Audio.md](Systems/14-Audio.md), the rule on where our sounds come from). The investigation and its decisions are the voice acting item in [Roadmap.md](Roadmap.md), "Later still".

## Contents

1. [The approach](#1-the-approach)
2. [The tools and why they were chosen](#2-the-tools-and-why-they-were-chosen)
3. [How the parts fit together](#3-how-the-parts-fit-together)
4. [Where everything lives](#4-where-everything-lives)
5. [Setup](#5-setup)
6. [The cast sheet](#6-the-cast-sheet)
7. [Running an audition](#7-running-an-audition)
8. [What a run writes](#8-what-a-run-writes)
9. [Designed and cloned voices](#9-designed-and-cloned-voices)
10. [The word check](#10-the-word-check)
11. [Listening and choosing a voice](#11-listening-and-choosing-a-voice)
12. [Repeating a take](#12-repeating-a-take)
13. [Licensing and ethics](#13-licensing-and-ethics)
14. [Spoilers](#14-spoilers)
15. [Voices in the game](#15-voices-in-the-game)
16. [Troubleshooting](#16-troubleshooting)
17. [Locked voice profiles](#17-locked-voice-profiles)

## 1. The approach

- **Voices are made during development, never while the game runs.** Lines are generated on a developer PC and would ship as ordinary audio files, imported like any other sound. Players need no graphics card for it, nothing is downloaded and nothing is sent to a service.
- **The written dialogue stays the source.** The writer's scripts and the game's text are not changed for the voices. A clip can be regenerated, or replaced by a human recording later, without rewriting anything.
- **Each voice is designed, not copied.** A character's voice is made from a written description of it (age, pitch, pace, timbre, manner). No actor's or real person's recording is used.
- **People judge the sound, tools judge the words.** No agent can hear. A speech recognition model checks that each clip says its script; a person decides whether it sounds right.
- **Free and local.** Paid voice services are outside the current scope (@DunderGG, 2026-12-02).

## 2. The tools and why they were chosen

| Tool | Role | License | Why |
|---|---|---|---|
| [Qwen3-TTS](https://github.com/QwenLM/Qwen3-TTS), [VoiceDesign](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign) model (1.7 B parameters) | Makes a voice from a written description and reads lines in it | Apache-2.0 (code and weights) | Free, runs locally, designs a voice without any recording, takes a delivery instruction per line |
| Qwen3-TTS [Base](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-Base) model (1.7 B) | Reads lines in the voice of a reference clip (cloning) | Apache-2.0 | Keeps one character's voice the same across all their lines |
| [Whisper large-v3-turbo](https://huggingface.co/openai/whisper-large-v3-turbo) | Speech recognition: writes down what a clip says, for the word check | MIT | Accurate, local and small (1.5 GB); it loads after the voice models are freed, so it needs no extra graphics memory |

Considered and not used:

- **ElevenLabs:** its free plan's recordings can't be used commercially, and subscribing later doesn't license them retroactively. Paid plans are outside the cost direction.
- **Azure AI Speech and other paid services:** outside the cost direction.
- **Kokoro** (Apache-2.0, small, ready-made voices): kept as the lightweight alternative for placeholder or draft read-throughs. It can't design a voice from a description. Piper is a second placeholder option, with each voice's license checked separately.
- **Coqui XTTS and the Windows built-in voices:** kept off the shortlist (the roadmap item).

## 3. How the parts fit together

```mermaid
flowchart TD
	A["Writer's voice-ready scripts<br/>Docs/Spoilers/Dialogue"] --> B["Cast sheet (JSON)<br/>Saved/VoiceAudition/voices.json"]
	B --> C["Design pass: VoiceDesign model<br/>description to a reference clip,<br/>then each line with a delivery hint"]
	C --> D["Clone pass: Base model<br/>each line again in the<br/>reference clip's voice"]
	D --> E["Word check: Whisper<br/>heard words vs the script"]
	E --> F["report.md and words.md"]
	F --> G["A person listens and chooses"]
	G -.-> H["Not built: bulk generation,<br/>loudness and trimming,<br/>import, playback in the game"]
```

`Tools/voice_audition.py` runs the design pass, the clone pass and the word check in one call. Before it loads any model it checks everything the run needs (the cast sheet, the models, the reference clips when the design pass is skipped), so a mistake stops the run in a second, not after minutes of generation. `Tools/voice_word_check.py` can also run on its own over a folder of clips. Each pass loads one model, generates every clip, then frees it before the next model loads, so only one model is on the graphics card at a time.

## 4. Where everything lives

| Path | What | In the repository |
|---|---|---|
| `Tools/voice_audition.py` | The audition generator: both passes, then the word check | Yes |
| `Tools/voice_word_check.py` | The word check (Whisper and word error rate) | Yes |
| `Tools/tests/test_voice_word_check.py` | Tests of the word check: its text rules, the word differences and the verdicts (the 0.15 threshold is checked before rounding), what it writes to `report.json` and `words.md`, missing or malformed input, and the exit codes; no model needed | Yes |
| `Tools/tests/test_voice_audition.py` | Tests of the audition's checks before loading: the cast sheet's rules, `--only`, the models and the saved reference clips; no model or graphics card needed | Yes |
| `Tools/README.md`, "Voice tools setup" | Install commands, model downloads, cast sheet example | Yes |
| `Docs/Spoilers/Dialogue/` | The scripts the lines come from | Yes (spoilers) |
| `C:\Tools\qwen3-tts\.venv\` | The voice tools' own Python 3.12, with PyTorch, qwen-tts and Transformers | No |
| `C:\Tools\qwen3-tts\models\hub\` | The two Qwen3-TTS models, about 4.2 GB each, in Hugging Face's cache layout | No |
| `C:\Tools\qwen3-tts\models\whisper-large-v3-turbo\` | Whisper, 1.5 GB | No |
| `Saved/VoiceAudition/voices.json` | The default cast sheet | No (`Saved/` is ignored) |
| `Saved/VoiceLines/<Character>/` | `voice_lines.py`'s takes and their word-check reports | No |
| `Art/Export/Voices/<Character>/S_Voice_<Character>_<rest of the key>.wav` | The in-game clips: each chosen, word-checked and approved by ear, copied from `Saved/VoiceLines/`, the source the import reads ([Systems/28-Voice.md](Systems/28-Voice.md)) | Yes (Git LFS), with its licensing rows |
| `Docs/Spoilers/Voice/<Character>-Lines.json` | The in-game clips' line sheet: each line's string-table key, the text the clip was made from and the take | Yes (spoilers) |
| `Saved/VoiceAudition/out/` | The default output folder | No |

The models folder can be moved: set the environment variable `VESTIGE_VOICE_MODELS` to its new path. The first audition (six characters, 42 clips) is in `Saved/AgentWork/voice-audition/` on @DunderGG's PC only.

## 5. Setup

The exact commands are in [Tools/README.md, "Voice tools setup"](../Tools/README.md#voice-tools-setup). In short:

- **Hardware:** an NVIDIA graphics card with about 6 GB of its memory free. On an RTX 4070 Ti SUPER a run peaked at 4.4 GiB as PyTorch counts it (`peak_vram_gb` in `report.json`, also shown in `report.md`), which leaves out the CUDA context and PyTorch's cached memory, often another half GiB or more; close the Unreal editor if memory is short. About 10 GB of disk for the models.
- **Python:** a separate Python 3.12 in `C:\Tools\qwen3-tts\.venv`, so PyTorch and its many packages stay out of the system Python. PyTorch is installed first from PyTorch's CUDA package index; otherwise pip installs a build that can't use the graphics card. Then `qwen-tts`, which brings its own pinned Transformers.
- **Models:** downloaded once at pinned revisions. `voice_audition.py` loads Qwen3-TTS only from the pinned revision's folder, so a model update upstream can't silently change the voices. Both tools set `HF_HUB_OFFLINE`, so a run never downloads anything.

## 6. The cast sheet

The cast sheet is a JSON file listing the characters to audition. Its format, with a spoiler-free example, is in `Tools/README.md`.

| Field | Used for |
|---|---|
| `language` | The language every line is read in (`"English"`). Checked before any model loads against the languages the models list; the word check hears English only, so another language needs `--no-word-check` |
| `characters[].id` | File names and `--only`; unique; letters, digits, `_` and `-` only |
| `characters[].seed` | The random seed, a whole number: the same seed and settings give the same take ([section 12](#12-repeating-a-take)) |
| `characters[].description` | The voice itself: what the VoiceDesign model is asked to sound like |
| `characters[].reference.text` | The line the reference clip says. The clone pass also uses it as the clip's transcript |
| `characters[].reference.source` | Where the text comes from (a scene or line ID), for the reports |
| `characters[].lines[].mood` | A one-word label used in the file name (`calm`, `warm`); letters, digits, `_` and `-` only |
| `characters[].lines[].hint` | The delivery instruction for this line ("quietly, as if tired") |
| `characters[].lines[].text` | What is said |
| `characters[].lines[].source` | Where the text comes from |

Every field in the table is required; a character's `lines` list may be empty, which auditions only its reference clip. Other keys (a `_note`, say) are ignored. The audition checks the whole sheet before it starts and names the problems it finds.

Writing a good description: say age, gender, pitch, pace, timbre (husky, bright, thin), accent if any, and attitude, in one or two plain sentences. Base it on the character sheet's dialogue voice in `Docs/Spoilers/Characters/`. Never describe a voice as a real person's ("sounds like a famous actor"); see [section 13](#13-licensing-and-ethics).

Choosing lines: a reference line of about 6 to 12 seconds in the character's ordinary manner, then a few short lines that differ in mood (an everyday line, a happy one, a serious or sad one). The audition is for finding the voice, not for reading a whole scene.

Lines that can't be voiced as written: a line that names the player can't be said, because the player picks the name (the scripts write it as `PLAYER`). Leave such lines out of an audition. Text in square brackets in the scripts is a production note, not spoken.

## 7. Running an audition

From the project folder, with the voice tools' Python:

```powershell
C:\Tools\qwen3-tts\.venv\Scripts\python.exe Tools/voice_audition.py --voices Saved\VoiceAudition\voices.json
$LASTEXITCODE
```

To keep a log as well, run it through `cmd`, which doesn't turn the warnings into PowerShell errors (see "Warnings" below):

```powershell
cmd /c "C:\Tools\qwen3-tts\.venv\Scripts\python.exe Tools/voice_audition.py --voices Saved\VoiceAudition\voices.json > Saved\VoiceAudition\run.log 2>&1"
$LASTEXITCODE
```

| Option | Effect |
|---|---|
| `--voices <file>` | The cast sheet (default `Saved/VoiceAudition/voices.json`) |
| `--out <folder>` | Where clips and reports go (default `Saved/VoiceAudition/out`); existing files of the same name are overwritten and the reports start over ([section 8](#8-what-a-run-writes)) |
| `--only <id> <id>` | Only these characters |
| `--profiles <folder>` | Clone each selected character from its locked profile in `<folder>/<Id>/` ([section 17](#17-locked-voice-profiles)) |
| `--skip-design` | Run only the clone pass, using `--profiles` if supplied or the reference clips already in `--out` |
| `--skip-clone` | Run only the design pass. Combining this with `--skip-design` or `--profiles` is an error (exit 2) |
| `--no-word-check` | Skip Whisper |

To check clips again without generating them: `C:\Tools\qwen3-tts\.venv\Scripts\python.exe Tools/voice_word_check.py --out <folder>`. Its `--model <folder>` picks another Whisper folder. Run on its own, it updates `report.json` and `words.md`; `report.md` is rewritten only by the audition.

**Exit codes** (both tools):

| Code | Meaning |
|---|---|
| `0` | No clip was flagged, or the word check was skipped with `--no-word-check` |
| `1` | At least one clip was flagged (any word differs): listen to it, see `words.md` |
| `2` | Missing or malformed input: the cast sheet, a model, a locked profile, `report.json`, a clip or a reference clip. The message names what's wrong. The audition checks its inputs before loading a model, so this comes at once |
| `3` | Anything else went wrong during the run; Python's error and traceback are printed |

**Before it starts**, the audition deletes a `words.md` left in `--out` by an earlier run, so a stale word check can't be read as this run's.

**Time** (RTX 4070 Ti SUPER, the first audition): 42 clips, 312 seconds of audio, took 730 seconds to generate, about 2.3 seconds of work per second of audio. A model loads in 3 to 4 seconds. Short clips are relatively slower (up to 6.5 times their length) than long ones (about 2 times). A one-character audition of 7 clips took 69 seconds to generate. Checking the 42 clips with `voice_word_check.py` on its own took 23 seconds.

**Warnings that don't matter:** qwen-tts prints notes about SoX and flash-attn on every run, and Transformers prints a deprecation note about `return_token_timestamps`. Judge a run by `$LASTEXITCODE`, not by red text or `$?`. In Windows PowerShell 5.1, redirecting a run's output with `*>` or `2>&1` turns every warning into an error record in the log and sets `$?` to false, even when the run succeeded; that's why the log example above goes through `cmd`.

## 8. What a run writes

All in the `--out` folder:

| File | Contents |
|---|---|
| `<id>_0_reference.wav` | The character's reference clip (design pass) |
| `<id>_<n>_<mood>_design.wav` | Line *n* made from the description and the line's hint |
| `<id>_<n>_<mood>_clone.wav` | Line *n* in the reference clip's voice |
| `report.json` | Every measurement and the run's completion status |
| `report.md` | The measurements as a table, one row per clip, written at the end |
| `words.md` | Each clip's script beside what Whisper heard, with its word error rate and the differing words; clips to listen to marked LISTEN, probably broken ones PROBABLY BROKEN |

**Each run starts the reports over.** After input validation, the audition removes the previous `report.json`, `report.md` and `words.md` before generating clips. It writes `report.json` with `"complete": false` at the start and after each generation pass, so an interruption leaves the measurements from the last finished pass available for diagnosis. It sets `"complete": true` after the selected passes, any requested word check and the Markdown reports are finished. The standalone word checker and the voice-profile tool reject incomplete audition reports. Older reports without a completion field are still accepted.

An audition overwrites WAVs as it generates them and lists only that run's clips. WAVs from earlier runs stay in the folder, including references for `--skip-design`. Auditions and standalone word checks use `.report.lock` to prevent overlapping writes to the same folder. Use a separate `--out` folder for each attempt you want to keep or run concurrently.

Clips are WAV, 24 kHz, mono, 16-bit, as the model makes them: no loudness matching, trimming or effects.

`report.json` has `complete`, `gpu`, `torch`, `passes` (each pass's model load time and peak graphics memory), `total_s`, `word_check` (the Whisper model, the "probably broken" threshold, the flagged files and the broken ones) and one entry per clip:

| Clip field | Meaning |
|---|---|
| `voice`, `kind`, `mood`, `text`, `source`, `seed` | What was asked for; `kind` is `reference`, `design` or `clone` |
| `file` | The WAV's name |
| `seconds` | Length of the audio |
| `generate_s`, `real_time_factor` | Time to make it, and that time divided by the audio's length |
| `max_new_tokens`, `hit_cap` | The length cap (12.5 sound tokens a second, for the text's length at 8 characters a second plus 6 seconds) and whether the clip reached 95 % of it, which means it was probably cut off or ran on |
| `peak_dbfs`, `rms_dbfs` | Peak and average level in decibels below full scale |
| `voiced_fraction` | Share of 20 ms frames above -40 dBFS, roughly how much of the clip is speech |
| `lead_silence_s`, `tail_silence_s` | Quiet before the first and after the last voiced frame, for trimming |
| `heard`, `wer`, `differences`, `verdict` | Whisper's transcript, the word error rate, the missing, extra and swapped words, and the verdict `ok`, `listen` or `broken` (after the word check) |

## 9. Designed and cloned voices

The two passes answer different questions.

- **A design clip** is made from the description and the line's hint alone. It follows the hint well, but every design clip is a fresh guess at the voice: two lines of one character can sound like two different people. Design clips show whether the description is right.
- **A clone clip** is read in the voice of the character's reference clip, so all of a character's clones sound like one person. The clone pass reads the saved audition WAV or the locked profile's WAV when `--profiles` is supplied. Qwen3-TTS's clone call takes no delivery instruction, so `voice_audition.py` doesn't pass the hint to it: a clone's mood comes from the words and from the reference clip's manner. Clone clips show whether the voice holds up across moods.

For the game, the plan is the clone path: choose a reference clip, then read every line of that character from it. Whether clones carry enough emotion for the sad or excited lines is one of the things the audition is for. If they don't, options to try are a reference clip per mood, or design clips for a few strong lines.

## 10. The word check

`voice_word_check.py` gives each clip to Whisper, compares what was heard with the script and computes the **word error rate**: the number of listed differences (wrong, missing and extra words; words joined or split don't count) divided by the script's word count. It also lists every word that differs: `missing` (script words not heard), `extra` (heard words not in the script) and `swapped` (a script word heard as another). Each clip gets a verdict: `ok` (no difference), `listen` (any difference, rate 0.15 or under) or `broken` (rate **over 0.15**). A clip with `listen` or `broken` is flagged, and the tool exits with 1. The comparison uses the exact rate; `report.json` stores it rounded to two decimals. The rate can be above 1 when a clip adds many words. Clips of any length work: Whisper hears a clip over 30 seconds in parts (a 48-second test clip scored 0.01). Whisper is told the speech is English, so for a cast sheet in another `language`, run the audition with `--no-word-check`.

Before comparing, both texts are normalized the same way, so differences speech can't show don't count:

- case, accents and punctuation are ignored ("café" and "cafe" match); dashes and slashes separate words;
- whole numbers are spelled out (`65` and "sixty-five" match; `%` is "percent");
- common ordinal and decimal spellings match (`1st` and "first", `2.5` and "two point five"); years from 1000 through 2099 match common spoken forms, and whole-dollar amounts match (`$5` and "five dollars");
- "OK" and "okay" count as the same word;
- common contractions are expanded ("you're" and "you are" match; an ambiguous one like "I'd" gets the same expansion on both sides);
- "its" and "it's" count as the same word, because Whisper mixes them up.

It catches a skipped, repeated or invented word, a line read twice, a take that trails into noise and a garbled take. In testing, a clip checked against the wrong script scored 1.56 and was marked broken. An earlier version flagged only a rate over 0.15, so one wrong word in a line of seven or more passed; on the first audition no clip was flagged (the highest rate was 0.09), yet five clips had one or two word differences. Rescored with the current rule, the first audition would have marked those five for listening.

It can't judge acting, emotion, accent, voice identity or whether a made-up name is pronounced the way the writer meant (Whisper writes what it thinks it heard). These are flagged too, since the tool can't tell them from a real mistake, so a flag means "listen to this one". Expect it for things that aren't errors:

- homophones ("fair" and "fare"), where Whisper picks the other spelling;
- a wrong word Whisper misheard when the clip is fine;
- a slurred ending ("opened" heard as "open"), which may or may not be audible to a person.

A flagged clip isn't automatically bad and a passing clip isn't automatically good. The flag says where to listen first. The one spelling exception is words joined or split ("micro-fissures" heard as "microfissures", "any one" as "anyone"): they read the same, so they aren't flagged.

## 11. Listening and choosing a voice

What a person listens for, per character:

- **Fit:** does it match the character sheet (age, warmth, manner)?
- **Identity:** do the clones all sound like the same person, and like the reference?
- **Delivery:** does each line's mood come across? Is the pace natural?
- **Pronunciation:** names, made-up words, numbers.
- **Likeness:** it doesn't sound like a known person (an actor, a singer, someone from the news); see [section 13](#13-licensing-and-ethics).
- **Faults:** clicks, breaths in odd places, a metallic sound, words run together, an ending cut off (see `hit_cap`), long silences (see `lead_silence_s` and `tail_silence_s`).

The clips are at different loudness (`rms_dbfs` in `report.json` shows by how much), and no tool matches their loudness yet. Compare voices at a similar volume, turning the louder one down, so a louder voice doesn't sound better just for being louder.

What to do about a problem:

- **A voice that doesn't fit:** change the description and rerun the character (`--only <id>`) into a new `--out` folder.
- **A good voice with a bad clone take:** copy the `--out` folder and the cast sheet, change the character's `seed` in the copied sheet, and run `--voices <the copied sheet> --only <id> --skip-design --out <the copied folder>`. That keeps the reference clip and remakes all of that character's clone takes, each with a new seed. The original sheet keeps the seed that makes the reference clip; keep the copied sheet beside the clones it made.
- **A bad reference clip:** rerun the whole character (`--only <id>`) with another seed, into a new `--out` folder. Don't do this for any other bad take: a new seed also makes a new reference clip, which changes the voice (and overwrites `<id>_0_reference.wav` if the rerun uses the same `--out` folder).
- **A bad design take:** design clips are only for judging the description, so one bad take needs no rerun.

When a voice is chosen, keep its reference clip, description, reference text, seed and the model revisions together; that set is the voice ([section 12](#12-repeating-a-take)). Chosen voices are kept as locked profiles in `Art/Audio/Voices/<Id>/` ([section 17](#17-locked-voice-profiles)).

## 12. Repeating a take

Each clip sets the random seed before it is made:

| Clip | Seed |
|---|---|
| Reference | the character's `seed` |
| Design line *n* | `seed + n` |
| Clone line *n* | `seed + 100 + n` |

With the same cast sheet entry and `language`, the same pinned models and the same software, a rerun should give the same clip. Other graphics cards, drivers or PyTorch versions can change the result slightly, which hasn't been tested. So the reference clip itself, not only its seed, is what keeps a voice: the clone pass needs only the clip and its text. Because clones are made from the saved 16-bit file, the first audition's clones, which were made from the unsaved clip in memory, may differ very slightly from a rerun with the same seeds.

What a change to the cast sheet remakes:

- a line's `text`: that line's design and clone clips;
- a line's `hint`: that line's design clip only, since clones don't use hints;
- a line's `mood`: only the file names; the mood is a label, and the hint carries the delivery;
- the `description`: the reference clip and every design clip, and with the reference clip every clone of that character;
- the `reference` text: the reference clip and every clone;
- the `seed`: every clip of that character;
- the `language`: every clip of every character;
- adding, removing or reordering lines: every later line gets a new number, so a new seed, a new take and a new file name.

## 13. Licensing and ethics

- **The tools:** Qwen3-TTS code and models are Apache-2.0, Whisper is MIT, and the project's scripts are GPL-3.0-or-later like the rest of `Tools/`.
- **The tool.** @DunderGG approved installing Qwen3-TTS for local auditions (2026-12-02) and then its clips for Hob's first six in-game lines, from Hob's locked profile ([section 17](#17-locked-voice-profiles)), with their licensing rows (2026-12-02), and Morrow's locked profile for occasional devlog clips, not the game (2026-12-02). Using it for more lines or other characters still needs his yes.
- **The output needs clearance of its own.** A model's license is not by itself permission to ship what it makes. Before any generated voice is committed or put in the game: @DunderGG's yes, a check that the clips can be published under the assets' CC BY-NC-SA 4.0 and sold in builds, the tool and model recorded in [CREDITS.md](../CREDITS.md) and in [LicensingRecords.md](LicensingRecords.md), and the AI voices declared in each store's AI disclosure. Until then clips stay in `Saved/`. A clip that has all of these, a clean word check and a listening check passed by @DunderGG goes into the game as [Systems/28-Voice.md](Systems/28-Voice.md) says: its WAV in `Art/Export/Voices/<Character>/` and its line in the line sheet ([section 14](#14-spoilers)).
- **No real voices.** Voices are designed from descriptions only. Never clone a recording of a real person, never describe a voice as a real person's, and never use a recording found online as a reference. [CONTRIBUTING.md, section 11](../CONTRIBUTING.md#11-licensing-and-credit) forbids anything generated from, or imitating, someone else's protected work.
- **Copyright of the output.** Purely AI-made audio may not be protected by copyright (the US Copyright Office's 2025 report on AI and copyrightability), so publishing the clips under CC BY-NC-SA 4.0 may not stop others reusing them. This is on the lawyer's list in [LICENSING.md, "Still to check"](../LICENSING.md#still-to-check).
- **Resemblance to real voices.** A voice designed from a description can still sound like a real person, because the models' training data isn't public. The listening check ([section 11](#11-listening-and-choosing-a-voice)) includes "doesn't sound like a known person"; a voice that does is redesigned, not shipped.
- **People who record.** If a person ever records a line, their consent is recorded in `LicensingRecords.md` and `CREDITS.md` with the tool (the roadmap item's licensing gate), and the recording is contributed material under [CONTRIBUTING.md](../CONTRIBUTING.md). Cloning a consenting person's recording would change the rule above and needs @DunderGG's yes first.

## 14. Spoilers

The game's dialogue is a spoiler, so everything that quotes it stays out of the public side of the project:

- a real cast sheet, the clips and the reports (`report.json`, `report.md`, `words.md`) stay under `Saved/`, which Git ignores;
- `report.md` and `words.md` carry a note to keep them out of the devlog; `report.json` has none, so treat it the same way;
- this document and `Tools/README.md` use made-up examples, apart from the public ones named at the top.

One exception, for a committed voice profile ([section 17](#17-locked-voice-profiles)): its `profile.json` may quote only a non-story everyday line that is already in the game (a greeting shown in the first days), or a line of an in-world piece already published on the devlog, as the reference transcript, the instruct text the reference was designed from, and neutral calibration lines. The writer confirms each of these is spoiler-free before the commit; line sheets, generated lines and reports stay under `Saved/` as above.

A second exception, for lines in the game: an approved in-game clip ([section 13](#13-licensing-and-ethics)) is committed as game content, like the string table that already holds its words, and its line sheet goes in `Docs/Spoilers/Voice/<Character>-Lines.json`, inside the spoilers folder, never beside the art. The writer confirms each voiced line is spoiler-free before the commit. Audition clips, takes not chosen and every report stay under `Saved/`, and no in-game clip goes to the devlog without the devlog's spoiler check.

A third case, clips made for the devlog (Morrow's voice, @DunderGG, 2026-12-02): the line is an in-world piece the writer wrote and @DunderGG approved under the devlog's rules (`Docs/Spoilers/Devlog.md`), so it is never a game line. Its line sheet stays under `Saved/` until the post is published. The clip is exported as the devlog's `PUBLISHING.md` says. Not every post has one, and a clip carries no AI note of its own (@DunderGG, 2026-12-02).

## 15. Voices in the game

Playing voice lines in the game is designed in [Systems/28-Voice.md](Systems/28-Voice.md) (2026-12-02): a clip is found by the string-table key of the text shown, voice sets are content a mod can add to or override, the voice component in `Audio/` plays the line the conversation component shows (talks flat, passing lines at the speaker, cut when the line ends), clips are loaded ahead of need and a text without a clip simply shows, each clip keeps the words it was made from so a rewrite is caught, and voices have their own volume category, `SCL_Voice`. How much is voiced is [GameDesign.md, section 12](GameDesign.md#12-presentation): for now Hob's six picked barks and greetings.

The questions the design started from: 1 to 3 are settled by [GameDesign.md](GameDesign.md) and the writer, 4 to 9 by [Systems/28-Voice.md](Systems/28-Voice.md), and 10 by its import step.

1. **How much is voiced?** Every line, only key scenes, or a short spoken greeting with the rest as text. This sets the amount of generation, listening and memory.
2. **Which characters, and the player?** The player character is assumed silent.
3. **The player's name.** Voiced lines can't say it. Lines that name the player stay unvoiced or are rewritten (the writer's call).
4. **Where voice clips are referenced from.** On the line, beside the line in a separate table, or found by line ID; how a mod adds voiced lines; and how an unvoiced line (a mod's, or one not yet recorded) keeps working as text.
5. **Loading.** Clips are soft-referenced and must never load synchronously during play; when a conversation's clips load and unload.
6. **Timing.** Whether a talk waits for its clip or the player can skip it, and whether a passing line's caption lasts as long as its clip.
7. **Mixing.** One voice at a time, voices in the world (fading with distance) or flat, and other sounds turned down while someone speaks.
8. **Settings and accessibility.** A voice volume slider, captions for voiced lines, and the subtitles option planned in [Systems/17-Settings.md](Systems/17-Settings.md).
9. **Translation.** Unreal's dialogue wave assets support a recording per language and subtitles; plain sound assets are simpler. Which is used decides how a translated game gets voices.
10. **Production.** The roadmap's batch step (a line sheet of line ID, speaker, text and direction; files named by line ID; loudness normalized), plus what the audition showed it needs: silence trimmed, every clip word-checked and listened to, then imported. (Where the chosen voices are kept is settled: [section 17](#17-locked-voice-profiles).)

## 16. Troubleshooting

| Problem | Cause and fix |
|---|---|
| Exit 3 and "Torch not compiled with CUDA enabled" | PyTorch was installed without graphics card support; the tools always run on the graphics card. Uninstall `torch` from the voice tools' Python and install it again from PyTorch's CUDA index, as `Tools/README.md` shows. |
| Exit 2, "no Qwen/... revision ... in ..." | The model isn't downloaded at the pinned revision, or `VESTIGE_VOICE_MODELS` points at the wrong folder. |
| Exit 2, "no Whisper model in ..." | Whisper isn't downloaded, or `--model` or `VESTIGE_VOICE_MODELS` is wrong. |
| Exit 2, "... is missing or has empty ..." | A model's download stopped part way. Run the download in `Tools/README.md` again. |
| Exit 2, "the Whisper model ... is revision ..., not the pinned ..." | Whisper was downloaded at another revision, or without `local_dir`, which records it. Run the download in `Tools/README.md` again. |
| Exit 2, "no reference clip ..." | `--skip-design` needs the reference clips from an earlier design pass in the same `--out` folder. |
| Exit 2, "clips listed in ... are missing" | A clip in `report.json` was deleted or moved. Rerun the audition, or point `--out` at the right folder. |
| Exit 2, "incomplete audition report" | The audition stopped before it finished. Rerun the audition to produce a complete report. |
| Exit 2, naming the cast sheet ("needs a whole-number seed", "isn't valid JSON", "more than one character with the id ...") | The cast sheet is missing a field, has a bad value or isn't valid JSON. The message names the problems it found. Duplicate ids and `--only` names are checked only once everything else is right, so fix what it names and rerun until the run starts. Compare the sheet with the example in `Tools/README.md`. |
| Exit 2, "--only names characters that aren't in ..." | A typo in `--only`; ids are case-sensitive. |
| Exit 3 and a Python traceback | Something failed during the run itself (a driver error, the disk full). Read the last lines of the traceback; if it's out of graphics memory, see below. |
| Exit 1 | A clip was flagged. Read `words.md` and listen to the flagged clips. If one is really wrong, remake it as [section 11](#11-listening-and-choosing-a-voice) describes, or reword the line. |
| `hit_cap` is true | The clip reached its length cap and is probably cut off or rambling. Remake it as [section 11](#11-listening-and-choosing-a-voice) describes. |
| Out of graphics memory | Close other programs using the graphics card (the Unreal editor, a game). |
| PowerShell shows red text or `$?` is false but `$LASTEXITCODE` is 0 | Warnings on the error stream, made into error records by a `*>` or `2>&1` redirect. The run succeeded; use the `cmd` log command in [section 7](#7-running-an-audition). |
| A voice changes between design clips | Expected; see [section 9](#9-designed-and-cloned-voices). Judge the voice on the clones. |

## 17. Locked voice profiles

Design clips invent a new voice each time ([section 9](#9-designed-and-cloned-voices)): measured on the first audition, a character's design clips were as far from its reference as another character was, while its clones held the voice. So each voiced character gets a **locked profile**, and every line is cloned from it.

**What a profile is.** A folder `<profiles>/<Id>/` with three files. `profile.json` is the voice: the id, a `version`, a `status` (`provisional` until @DunderGG listens and a person edits `status` and `provenance.approved_by`; `approved` needs the name), the reference's transcript and SHA-256, the Base model's pinned revision, all nine sampling settings written out (so neither the model's own files nor the library's fallbacks decide anything), the seed scheme, the effect, the calibration sentences and the provenance (the VoiceDesign revision, the full instruct text and the seed the reference was designed with). `reference.wav` is the designed clip, mono, 24 kHz, 3 to 15 s, always dry and never edited or processed. `check.json` is the similarity check calibrated at lock (derived data). The folder is `Art/Audio/Voices` (@DunderGG approved committing Hob's reference and its licensing records on 2026-12-02); `--profiles <folder>` points the tools elsewhere, for example at a profile that isn't approved yet. Any change to the reference, model, dtype or settings is a new `version` (`lock --new-version`), because it is a different voice. Cloning is always ICL mode (reference clip plus its transcript), never speaker embedding alone.

**Locking.** `Tools/voice_profile.py lock` takes a designed clip that an audition report lists (kind `reference` or `design`; a clip with no such record is refused, so a reference is always designed from a description, never a recording), rebuilds the instruct from the cast sheet, checks the clip's words against its transcript and refuses on any difference (Whisper sometimes mishears the slurred ending of a good clip; after listening, `--accept-reference-words` locks it anyway and prints the difference), clones the calibration sentences from it, scores them and writes the three files. `Tools/voice_profile.py verify` checks every profile and hash without a model; a Git LFS pointer instead of the audio fails with "run `git lfs pull`".

**Auditioning locked voices.** Use `Tools/voice_audition.py --voices <cast sheet> --profiles <folder> --skip-design` for a clone-only reel. Add `--only <Id>` to select a character from a larger cast sheet. Every selected character needs a valid profile with the matching id and reference hash. Provisional profiles can be heard for review. The audition uses each profile's reference WAV, transcript, language and sampling settings, and keeps the audition's per-clip seeds. It writes dry clips and records `profile_version` and `profile_sha256` for each clone in `report.json`. Omit `--skip-design` to generate design clips alongside the locked clones.

**Making lines.** `Tools/voice_lines.py --profile <Id> --lines <sheet>` clones each line of a line sheet (`{"profile": "Hob", "lines": [{"id": "Hob.Greet.Morning.1", "text": ..., "source": ..., "take": 1}]}`, kept under `Saved/` because it is a spoiler) with the profile's settings and a seed from the profile id, line id and take, so a line keeps its seed when the sheet is reordered and a retake bumps `take`. It refuses a profile whose reference hash differs. Each line gives `S_Voice_<Id>_<Line_Id>.wav` (processed, the import candidate) and `..._dry.wav` beside it; a profile with no effect writes only the plain file. The report has the seed, profile version, effect id and version, similarity, the word check and a short hash of the reference's codec codes (a drift between machines would show there). Bit-exact repeats need the same graphics card and PyTorch; the kept WAV is what counts.

**The effect.** A character's sound (Hob's robot voice, say) is a deterministic filter applied to the dry clone, never a word in the voice description, which would make a new voice every time. A voice that must sound human (Morrow's) has `effect` set to `null`: `lock --effect <file>` with a file holding `null`, and `voice_lines.py` then writes only the plain clip. Otherwise `effect` in `profile.json` names an algorithm by `id` (changing its code is a new id, so an old profile never silently sounds different), a `version` for retuning its parameters (which does not change the voice `version`) and the parameters. Similarity is scored on the dry clip; the word check runs on the processed one, since the effect is what threatens intelligibility and players hear it. `voice_lines.py --reprocess` applies the profile's current effect to the kept dry clips with no model, so tuning by ear takes seconds. The effect is baked offline: the game imports the processed clips and never uses the `_dry` files, which are kept for retuning ([Systems/28-Voice.md](Systems/28-Voice.md)).

**The similarity check.** The speaker encoder separates characters poorly in absolute terms, so the check is relative: for a dry clip, `d` is its similarity to the reference minus its similarity to the nearest *anchor* (another voice's reference). It is calibrated at lock: the calibration sentences' lowest `d` less a margin (0.004) is the threshold. It is **on** only if every calibration clone is clearly closer to its own reference than to any anchor and no other character's clone would pass as this one; otherwise the lock still succeeds with the check off and every verdict is `listen`. A line is `ok` when the check is on, its `d` reaches the threshold and it has at least 2 s of voiced audio, else `listen`. It is advisory: every line is heard anyway, and `ok` is not approval. Anchors come from the other locked profiles and from `--impostors <audition report.json>` (their references are anchors, their clones are the test clips). They are stored in `check.json` as embeddings with hash labels only, and a changed voice version, encoder or Base revision turns the check off until `lock --recalibrate` rewrites it.

**Pitfalls.**

- Never edit, trim or process `reference.wav`, and never regenerate a locked reference from its seed: the WAV is the voice.
- Short barks (under 2 s voiced) are always `listen`.
- An effect code change is a new effect id, never an edit of an existing one.
- Dialogue is a spoiler: line sheets, generated lines and reports stay under `Saved/`.

Related: [Roadmap.md](Roadmap.md) (the voice acting item), [Tools/README.md](../Tools/README.md) (setup and commands), [Systems/14-Audio.md](Systems/14-Audio.md) (sound rules and AI audio), [Systems/11-Dialogue.md](Systems/11-Dialogue.md) (the dialogue system), [Spoilers/Dialogue/README.md](Spoilers/Dialogue/README.md) (the scripts; spoilers).
