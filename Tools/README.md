# Tools

Scripts that run from a terminal on the developer's PC, **outside the Unreal Editor**: building, testing and checking the project and its workflow. They never edit code or assets. Scripts that run inside the Editor go in [EditorScripts/](../EditorScripts/README.md) instead.

| File | What it does | How to run it |
|---|---|---|
| [Verify-Vestige.ps1](Verify-Vestige.ps1) | Builds the `VestigeEditor` target, runs the `Vestige` automation tests and prints a short summary ending in a `VERIFY:` line; every run writes unique logs and a structured manifest under `Saved/AgentWork/<Task>/<RunId>/`. The manifest fingerprints relevant staged, unstaged and untracked build/test inputs; unrelated documentation changes do not invalidate it. `-BuildOnly` skips tests, `-Filter Vestige.<Area>` runs one area, and `-GameTarget` also builds the packaged game target. `-EvidenceOnly` performs a read-only lookup for successful evidence matching the current inputs and requested gates; it never starts Unreal and returns nonzero when no match exists. Reuse the same `-Task`, gate switches and filter as the original run. It finds the engine from `-EngineRoot <folder>`, then the `UE_ROOT` environment variable, the Epic launcher install list, the registry and the default `C:\Program Files\Epic Games\UE_5.8`, and names what it tried when none exists. The entry script holds the switches and the order of the steps; it dot-sources its modules from [VerifyVestige/](VerifyVestige/), which count as verification inputs too: `Common.ps1` (printing, stop and failure, switch checks), `Engine.ps1` (finding the engine, its build identity), `Evidence.ps1` (input fingerprint, gates, manifest, evidence lookup), `Build.ps1` (one target's build and summary) and `Tests.ps1` (editor or game test run and summary). Exit codes: 0 verified or matching evidence, 1 failed or no matching evidence, 2 stopped. | From PowerShell in the project folder, with the Unreal Editor closed: `.\Tools\Verify-Vestige.ps1 -Task <name>`; check reusable full-suite evidence with `.\Tools\Verify-Vestige.ps1 -EvidenceOnly`; run focused tooling tests with `python -m unittest Tools.tests.test_verify_vestige -v` |
| [measure_agent_tokens.py](measure_agent_tokens.py) | Reads this project's Claude Code transcripts and prints how many tokens each session and each agent role used, with an estimated cost. Unknown model prices mark affected totals `Incomplete`; the dashboard disables cost-based comparisons when any shown session is incomplete. Prints numbers only, never transcript text. `--html [PATH]` also writes one self-contained HTML dashboard (charts per role, main session against agents, token kinds, task comparison and a run timeline, light and dark, with tables) to `Saved/TokenDashboard/token-dashboard.html`. | From the project folder, with Python 3.9 or later (standard library only): `python Tools/measure_agent_tokens.py`, `--session latest` for newest session including main-only, `--session latest-with-agents` for newest session with subagents, `--last 10 --html` for the dashboard, `python -m unittest Tools.tests.test_measure_agent_tokens -v` for its focused regression tests |
| [archive_roadmap_items.py](archive_roadmap_items.py) | Moves every ticked item (`- [x]`, with its sub-points) from `Docs/Roadmap.md` to the end of the same heading in `Docs/RoadmapArchive.md`, adding a heading the archive lacks in the roadmap's order, and points the moved items' links to the roadmap's own headings at `Roadmap.md`. `--dry-run` only lists what would move. | From the project folder, with Python 3.9 or later (standard library only): `python Tools/archive_roadmap_items.py` |
| [archive_playtest_checks.py](archive_playtest_checks.py) | Moves every heading in `Docs/PlayTest.md` section 2 whose checks have all passed (at least one `- [x]`, no `- [ ]`) to the end of `Docs/PlayTestArchive.md`, and points its links to `PlayTest.md`'s own headings at `PlayTest.md`. `--dry-run` only lists what would move. | From the project folder, with Python 3.9 or later (standard library only): `python Tools/archive_playtest_checks.py` |
| [apply_patches.py](apply_patches.py) | Applies patch files made in a cloud clone to the current branch as local commits: checks for tool attribution lines and for uncommitted changes in the files they touch, runs `git am -3`, aborts the whole run on a conflict and names the files, gives the new commits the author from this checkout's git config and lists them. Never pushes. `--check` only runs the checks. | From the project folder, with Python 3.9 or later (standard library only): `python Tools/apply_patches.py <folder of .patch files> [...]` |
| [voice_audition.py](voice_audition.py) | Auditions character voices with Qwen3-TTS, a text-to-speech model that runs on the PC's graphics card: makes a voice for each character in a cast sheet from its written description, reads the character's lines twice (designed from the description, then cloned from the character's saved reference clip, which keeps one voice across lines) and runs `voice_word_check.py` on them. Checks the cast sheet, the models and any reference clips it needs before loading a model. Writes the clips, `report.json` and `report.md` (length, generation time, level, word error rate and verdict per clip) to `Saved/VoiceAudition/out/`. For choosing voices, not game audio. `--only`, `--skip-design`, `--skip-clone`, `--no-word-check`. Exit codes: 0 no clip was flagged (or the word check was skipped), 1 a clip was flagged (any word differs), 2 the cast sheet, a model or a reference clip is missing or malformed, 3 the run itself failed (with a traceback). | From the project folder, after the [voice tools setup](#voice-tools-setup): `C:\Tools\qwen3-tts\.venv\Scripts\python.exe Tools/voice_audition.py --voices <cast sheet>`; its checks before loading are tested with any Python 3.9 or later: `python -m unittest Tools.tests.test_voice_audition -v` |
| [voice_word_check.py](voice_word_check.py) | Checks generated voice clips against their script: Whisper, a speech recognition model, writes down what each clip says, and every word that differs from the script (missing, extra or swapped for another) is listed. A clip with any difference is flagged to listen to, and one whose word error rate (the listed wrong, missing and extra words, joined or split words excluded, over the script's word count) is over 0.15 is flagged as probably broken. A homophone ("fair", "fare") or a misheard word is flagged too, so a flag means "listen to this one". Case, punctuation, accents, numbers in digits or words, common contractions and words joined or split ("micro-fissures", "microfissures") don't count. Catches a skipped, repeated or invented word or a garbled take, not the acting. Clips of any length work; Whisper hears clips over 30 seconds in parts. Adds what was heard, the differences and the verdict to the clips' `report.json` and writes `words.md` beside it. Exit codes: 0 no clip was flagged, 1 a clip was flagged (any word differs), 2 the report, a clip or the model is missing or malformed, 3 the check itself failed. | `C:\Tools\qwen3-tts\.venv\Scripts\python.exe Tools/voice_word_check.py [--out <folder>]`; its text tests run with any Python 3.9 or later: `python -m unittest Tools.tests.test_voice_word_check -v` |

Each script's header comment has its full options.

## Voice tools setup

The voice tools need an NVIDIA graphics card with about 5 GB of its memory free (a run peaked at 4.4 GiB as PyTorch counts it, `peak_vram_gb` in `report.json`; only one model is loaded at a time) and about 10 GB of disk for the models. They run in their own Python, so PyTorch stays out of the system one. Install PyTorch first, from PyTorch's CUDA index, or pip installs the build without graphics card support:

```powershell
py install 3.12
& "$env:LOCALAPPDATA\Python\pythoncore-3.12-64\python.exe" -m venv C:\Tools\qwen3-tts\.venv
C:\Tools\qwen3-tts\.venv\Scripts\python.exe -m pip install torch==2.11.0 torchaudio==2.11.0 --index-url https://download.pytorch.org/whl/cu130
C:\Tools\qwen3-tts\.venv\Scripts\python.exe -m pip install qwen-tts==0.1.1
```

Then download the models at the revisions the scripts expect: Qwen3-TTS's VoiceDesign and Base models (Apache-2.0) and Whisper large-v3-turbo (MIT). They stay outside the repository and are never committed. The scripts look for them in `C:\Tools\qwen3-tts\models`, or in the folder the `VESTIGE_VOICE_MODELS` environment variable names, and never go online while they run.

```powershell
$env:HF_HOME = "C:\Tools\qwen3-tts\models"
C:\Tools\qwen3-tts\.venv\Scripts\python.exe -c "from huggingface_hub import snapshot_download as get; get('Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign', revision='5ecdb67327fd37bb2e042aab12ff7391903235d3'); get('Qwen/Qwen3-TTS-12Hz-1.7B-Base', revision='fd4b254389122332181a7c3db7f27e918eec64e3'); get('openai/whisper-large-v3-turbo', revision='41f01f3fe87f28c78e2fbf8b568835947dd65ed9', local_dir=r'C:\Tools\qwen3-tts\models\whisper-large-v3-turbo', allow_patterns=['*.json', '*.txt', 'model.safetensors'])"
```

The cast sheet is a JSON file. Each character needs a unique `id` (used in file names), a `seed` (the same seed repeats the same take), a `description` of the voice, a `reference` line to make the voice from and the `lines` to read, each with a `mood` (used in file names), a delivery `hint`, its `text` and a `source` naming where the text comes from. Real dialogue is a spoiler, so a cast sheet of it lives under `Saved/`; the clips' reports quote it too. For example:

```json
{
	"language": "English",
	"characters": [
		{
			"id": "Grower",
			"seed": 1000,
			"description": "A woman in her sixties with a low, unhurried, slightly husky voice and a dry sense of humour.",
			"reference": { "text": "The rain came late this year, but the beans don't mind. They never do.", "source": "example" },
			"lines": [
				{ "mood": "warm", "hint": "Pleased, smiling as she speaks.", "text": "You watered the whole row? Well, look at you.", "source": "example" }
			]
		}
	]
}
```

qwen-tts prints warnings about SoX and flash-attn on every run, and Transformers one about `return_token_timestamps`, which are harmless; judge a run by `$LASTEXITCODE`, not by `$?` or red text. Don't redirect a run's output with `*>` or `2>&1` in Windows PowerShell 5.1: it turns each warning into an error record and sets `$?` to false. To keep a log, run it through `cmd`: `cmd /c "C:\Tools\qwen3-tts\.venv\Scripts\python.exe Tools/voice_audition.py --voices <cast sheet> > run.log 2>&1"`, then read `$LASTEXITCODE`. The word check can't hear the acting: listen to every take before choosing it. An AI voice in the game still needs @DunderGG's yes and its licensing records first ([Docs/Systems/14-Audio.md](../Docs/Systems/14-Audio.md)).

## Adding a script

- A new script goes here when it runs from a terminal and doesn't need the Editor; one that uses the `unreal` Python module goes in `EditorScripts/`.
- Start it with the copyright and SPDX header from [LICENSING.md](../LICENSING.md) (plain `GPL-3.0-or-later`, since these never link with Unreal Engine), and check that the path table there covers it.
- Put a usage comment at the top, add its line to the table above, and write its output under the ignored `Saved/` folder.
