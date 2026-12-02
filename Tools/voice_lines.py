# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Reads a character's line sheet in the character's locked voice (Tools/voice_profile.py, Docs/VoiceActing.md
section 17): every line is cloned from the profile's reference clip with the profile's pinned settings and a
seed from the line's id and take, kept as a dry clip, given the profile's effect, scored against the
reference and checked with Whisper. The model is never asked to design a voice here.

The line sheet is a spoiler (it quotes the game's dialogue), so it lives under the ignored Saved/ folder:
    {"profile": "Hob", "lines": [{"id": "Hob.Greet.Morning.1", "text": "...", "source": "...", "take": 1}]}
`take` is optional (default 1); a retake of one line bumps it, which changes that line's seed only.

Run it from the project folder with the voice tools' Python (setup in Tools/README.md):
    ... Tools/voice_lines.py --profile Hob --lines <sheet> [--profiles <folder>] [--out <folder>]
        --profiles <folder>   where the profiles are (default Art/Audio/Voices)
        --out <folder>        clips, report.json, report.md, words.md (default Saved/VoiceLines/<Id>)
        --only <line ids>     only these lines of the sheet
        --no-word-check       skip the Whisper check
        --reprocess           apply the profile's current effect again to the kept dry clips (no model),
                              then check the words; for retuning the effect by ear

Exit codes: 0 no clip was flagged by the word check, 1 a clip was flagged (any word differs), 2 an input
is missing or malformed, 3 the run itself failed (the error is printed above). The similarity verdict is
advisory and never changes the exit code: every line is heard.
"""

import argparse
import json
import sys
import time
from pathlib import Path

import voice_profile
import voice_word_check
from voice_profile import InputError
from voice_word_check import EXIT_FLAGGED, EXIT_PASSED

REPORT_NAME = "report.json"


def read_line_sheet(path, profile_id):
    """Reads and checks the line sheet; returns its lines with the take filled in. Raises InputError."""
    sheet = voice_word_check.read_json(path, "line sheet")
    if not isinstance(sheet, dict) or set(sheet) != {"profile", "lines"} or not isinstance(sheet["lines"], list) or not sheet["lines"]:
        raise InputError(f'{path} must be {{"profile": ..., "lines": [...]}} with at least one line')
    problems = []
    if sheet["profile"] != profile_id:
        problems.append(f"the sheet is for the profile {sheet['profile']!r}, not {profile_id!r}")
    seen, lines = set(), []
    for number, line in enumerate(sheet["lines"], start=1):
        if not isinstance(line, dict) or not {"id", "text", "source"} <= set(line) <= {"id", "text", "source", "take"}:
            problems.append(f"line {number} needs exactly id, text, source and optionally take")
            continue
        line_id = line["id"]
        if not isinstance(line_id, str) or not voice_profile.LINE_ID_PATTERN.fullmatch(line_id):
            problems.append(f"line {number} has a bad id (letters and digits in parts joined by dots)")
            continue
        if not line_id.startswith(profile_id + "."):
            problems.append(f"line {line_id} doesn't start with {profile_id}.")
        if line_id.lower() in seen:
            problems.append(f"line {line_id} appears twice (ids are compared ignoring case)")
        seen.add(line_id.lower())
        for field in ("text", "source"):
            if not voice_profile.is_text(line[field]):
                problems.append(f"line {line_id} needs a {field}")
        take = line.get("take", 1)
        if not voice_profile.is_whole(take) or take < 1:
            problems.append(f"line {line_id} needs a take of 1 or more")
        lines.append({**line, "take": take})
    if problems:
        raise InputError(f"{path}: " + "; ".join(problems))
    return lines


def select_lines(lines, only):
    unknown = sorted(set(only or []) - {line["id"] for line in lines})
    if unknown:
        raise InputError(f"--only names lines that aren't in the sheet: {', '.join(unknown)}")
    return [line for line in lines if not only or line["id"] in only]


def read_previous_report(out_dir):
    path = out_dir / REPORT_NAME
    report = voice_word_check.read_json(path, "report of the earlier run (--reprocess needs it)")
    if not isinstance(report, dict) or not isinstance(report.get("clips"), list):
        raise InputError(f"{path} has no list of clips")
    return report


def reprocess_problems(report, lines, profile, out_dir):
    """Why the kept dry clips can't be reprocessed: a line not in the earlier run, a dry clip made under another
    voice version or take, or a missing file. An empty list means they can."""
    by_id = {clip.get("id"): clip for clip in report["clips"]}
    problems = []
    for line in lines:
        clip = by_id.get(line["id"])
        if clip is None:
            problems.append(f"{line['id']} wasn't made in the earlier run")
        elif clip.get("profile_version") != profile["version"] or clip.get("profile_sha256") != profile["reference"]["sha256"]:
            problems.append(f"{line['id']}'s dry clip was made under voice version {clip.get('profile_version')}, not {profile['version']}: make it again")
        elif clip.get("take") != line["take"] or clip.get("text") != line["text"]:
            problems.append(f"{line['id']} changed (take or text) since the earlier run: make it again")
        elif not (out_dir / clip.get("dry_file", "")).is_file():
            problems.append(f"the dry clip of {line['id']} is missing")
    return problems


def check_inputs(args):
    """Every input check, before any model loads; returns the profile, the check, its note and the lines to do."""
    profile = voice_profile.load_profile(args.profiles / args.profile)
    lines = select_lines(read_line_sheet(args.lines, args.profile), args.only)
    if not args.reprocess:
        voice_profile.snapshot(voice_profile.BASE_MODEL)
    if not args.no_word_check:
        voice_word_check.require_model(voice_word_check.WHISPER_DIR)
    check, note = voice_profile.load_check(args.profiles / args.profile, profile)
    if args.reprocess:
        problems = reprocess_problems(read_previous_report(args.out), lines, profile, args.out)
        if problems:
            raise InputError("; ".join(problems))
    return profile, check, note, lines


def clip_report(profile, line, files, made, score, check, ref_code):
    effect = profile["effect"]
    return {
        "id": line["id"],
        "file": files[0],
        "dry_file": files[1],
        "text": line["text"],
        "source": line["source"],
        "take": line["take"],
        "profile": profile["id"],
        "profile_version": profile["version"],
        "profile_status": profile["status"],
        "profile_sha256": profile["reference"]["sha256"],
        "effect_id": effect["id"] if effect else None,
        "effect_version": effect["version"] if effect else None,
        "ref_code": ref_code,
        **made,
        **score,
        "similarity_verdict": voice_profile.similarity_verdict(score["d"], score["voiced_seconds"], check),
    }


def make_clips(args, profile, check, lines):
    """The model pass: clone each line dry, render, score the dry clip. Returns the report's clip entries."""
    folder = args.profiles / profile["id"]
    reference_wav = folder / profile["reference"]["file"]
    tts = voice_profile.load_base()
    prompt, ref_code = voice_profile.build_prompt(tts, profile, reference_wav)
    made_clips = []
    for line in lines:
        files = voice_profile.clip_files(line["id"], profile["effect"])
        seed = voice_profile.seed_for(profile["id"], line["id"], line["take"])
        made = voice_profile.clone_line(tts, profile, prompt, line["text"], seed, args.out / files[1])
        voice_profile.render(args.out / files[1], args.out / files[0], profile["effect"])
        print(f"  {files[0]}: {made['seconds']} s in {made['generate_s']} s", flush=True)
        made_clips.append((line, files, made))
    embed = voice_profile.speaker_embedder(tts)
    reference = embed(*voice_profile.read_wav(reference_wav))
    anchors = anchors_for(embed, check, args.profiles, profile)
    del tts
    return [clip_report(profile, line, files, made, voice_profile.score_dry(embed, reference, anchors, args.out / files[1]), check, ref_code) for line, files, made in made_clips]


def anchors_for(embed, check, root, profile):
    """The check's stored anchors plus the live embedding of every other locked profile's reference they lack."""
    if check is None:
        return []
    anchors = [(anchor["label"], anchor["embedding"]) for anchor in check["anchors"]]
    known = {label for label, _ in anchors}
    for label, path in voice_profile.other_profile_references(root, profile["id"]):
        if label not in known:
            anchors.append((label, embed(*voice_profile.read_wav(path))))
    return anchors


def reprocess_clips(args, profile, lines):
    """Re-applies the profile's current effect to the kept dry clips; returns the updated clip entries."""
    report = read_previous_report(args.out)
    wanted = {line["id"] for line in lines}
    updated = []
    for clip in report["clips"]:
        if clip["id"] in wanted:
            voice_profile.render(args.out / clip["dry_file"], args.out / clip["file"], profile["effect"])
            clip["effect_id"] = profile["effect"]["id"] if profile["effect"] else None
            clip["effect_version"] = profile["effect"]["version"] if profile["effect"] else None
            for stale in ("heard", "differences", "wer", "verdict"):
                clip.pop(stale, None)
            print(f"  reprocessed {clip['file']}", flush=True)
        updated.append(clip)
    return updated


def kept_clips(out_dir, remade_ids, profile=None):
    """The earlier report's clips for lines this run didn't make (--only), so the report covers the folder;
    with a profile, only those made under its current voice version and reference."""
    path = out_dir / REPORT_NAME
    if not path.is_file():
        return []
    try:
        earlier = json.loads(path.read_text(encoding="utf-8"))["clips"]
    except (ValueError, KeyError, TypeError):
        return []
    return [clip for clip in earlier if isinstance(clip, dict) and clip.get("id") not in remade_ids and (out_dir / str(clip.get("file"))).is_file() and (profile is None or (clip.get("profile_version"), clip.get("profile_sha256")) == (profile["version"], profile["reference"]["sha256"]))]


def write_markdown(report, path):
    lines = [
        "# Voice lines",
        "",
        "Not game audio yet. Contains spoilers: keep it out of the devlog.",
        "",
        f"Profile {report['profile']['id']} version {report['profile']['version']} ({report['profile']['status']}). {report['check_note']}.",
        "",
        "| File | Take | Seconds | d | Similarity | Words (WER) |",
        "|---|---|---|---|---|---|",
    ]
    for clip in report["clips"]:
        d = "" if clip.get("d") is None else f"{clip['d']:.4f}"
        wer = "" if "wer" not in clip else f"{clip['wer']}" + (" " + voice_word_check.VERDICT_LABELS[clip["verdict"]] if clip.get("verdict") in voice_word_check.VERDICT_LABELS else "")
        lines.append(f"| {clip['file']} | {clip['take']} | {clip['seconds']} | {d} | {clip['similarity_verdict']} | {wer} |")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_reports(report, out_dir):
    (out_dir / REPORT_NAME).write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    write_markdown(report, out_dir / "report.md")


def run_lines(args):
    profile, check, note, lines = check_inputs(args)
    print(note, flush=True)
    args.out.mkdir(parents=True, exist_ok=True)
    stale_words = args.out / "words.md"
    if stale_words.is_file():
        stale_words.unlink()
    start = time.perf_counter()
    if args.reprocess:
        clips = reprocess_clips(args, profile, lines)
        gpu = read_previous_report(args.out).get("gpu")
    else:
        import torch

        gpu = torch.cuda.get_device_name(0)
        clips = make_clips(args, profile, check, lines)
    report = {
        "gpu": gpu,
        "profile": {"id": profile["id"], "version": profile["version"], "status": profile["status"], "sha256": profile["reference"]["sha256"]},
        "check_note": note,
        "total_s": round(time.perf_counter() - start, 1),
        "clips": clips,
    }
    if args.reprocess:
        report["reprocessed"] = [line["id"] for line in lines]
    else:
        report["clips"] = kept_clips(args.out, {clip["id"] for clip in clips}, profile) + clips
    write_reports(report, args.out)
    print(f"Wrote {len(clips)} clips to {args.out}", flush=True)
    if args.no_word_check:
        return EXIT_PASSED
    flagged = voice_word_check.check_folder(args.out)
    write_markdown(voice_word_check.read_json(args.out / REPORT_NAME, "report"), args.out / "report.md")
    return EXIT_FLAGGED if flagged else EXIT_PASSED


def main():
    parser = argparse.ArgumentParser(description="Read a line sheet in a character's locked voice and check the clips.")
    parser.add_argument("--profile", required=True, help="Profile id")
    parser.add_argument("--lines", type=Path, required=True, help="Line sheet (JSON)")
    parser.add_argument("--profiles", type=Path, default=voice_profile.DEFAULT_PROFILES, help="Folder of profiles")
    parser.add_argument("--out", type=Path, default=None, help="Output folder (default Saved/VoiceLines/<Id>)")
    parser.add_argument("--only", nargs="*", help="Line ids to make (default: all)")
    parser.add_argument("--no-word-check", action="store_true", help="Skip the Whisper word check")
    parser.add_argument("--reprocess", action="store_true", help="Apply the current effect to the kept dry clips; no model")
    args = parser.parse_args()
    if args.out is None:
        args.out = voice_profile.DEFAULT_LINES_OUT / args.profile
    return voice_word_check.run(lambda: run_lines(args), "voice_lines")


if __name__ == "__main__":
    sys.exit(main())
