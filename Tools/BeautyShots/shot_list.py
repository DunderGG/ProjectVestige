# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Loads and checks the beauty pass's shot list (shots.json).

Plain Python with no `unreal` import, so the driver the game runs (drive_shots.py), the PowerShell
script and the unit test all read the list the same way.
"""

import json
import os
import re
import sys

SLUG_PATTERN = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*$")
DEFAULT_SETTLE_SECONDS = 2.5
DEFAULT_FOV = 90.0
MIN_PITCH = -89.0
MAX_PITCH = 89.0
MINUTES_PER_DAY = 24 * 60
# The in-game day starts at 06:00; a time before that means after midnight, as SkipToTime reads it.
DAY_START_MINUTES = 6 * 60


class ShotListError(ValueError):
    """The shot list is malformed; the message names the shot and the field."""


def parse_time(text):
    """'1830' or '18' to minutes into the game day (06:00 is 0 and 05:59 is the day's last minute)."""
    if not isinstance(text, str) or not re.fullmatch(r"\d{1,4}", text):
        raise ShotListError("skip_to_time must be digits like \"1830\" or \"19\", got %r" % (text,))
    value = int(text)
    hours, minutes = (value, 0) if len(text) <= 2 else (value // 100, value % 100)
    if hours > 23 or minutes > 59:
        raise ShotListError("skip_to_time %r is not a time of day" % text)
    return (hours * 60 + minutes - DAY_START_MINUTES) % MINUTES_PER_DAY


def _number(shot, key, low=None, high=None):
    value = shot.get(key)
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ShotListError("shot %r: %s must be a number" % (shot.get("slug"), key))
    if (low is not None and value < low) or (high is not None and value > high):
        raise ShotListError("shot %r: %s %s is outside %s to %s" % (shot.get("slug"), key, value, low, high))
    return float(value)


def _text(shot, key, required):
    value = shot.get(key)
    if value is None:
        if required:
            raise ShotListError("shot %r: %s is required" % (shot.get("slug"), key))
        return None
    if not isinstance(value, str) or not value.strip() or "\n" in value:
        raise ShotListError("shot %r: %s must be one non-empty line" % (shot.get("slug"), key))
    return value.strip()


def check_shot(shot):
    """Returns the shot as a dict with every optional field filled in, or raises ShotListError."""
    if not isinstance(shot, dict):
        raise ShotListError("a shot must be an object")
    slug = shot.get("slug")
    if not isinstance(slug, str) or not SLUG_PATTERN.match(slug):
        raise ShotListError("slug %r must be lowercase words joined by hyphens" % (slug,))
    location = shot.get("location")
    if (not isinstance(location, list) or len(location) != 2
            or any(isinstance(v, bool) or not isinstance(v, (int, float)) for v in location)):
        raise ShotListError("shot %r: location must be [x, y] in metres from the field's north-west corner" % slug)
    set_day = shot.get("set_day")
    if set_day is not None and (isinstance(set_day, bool) or not isinstance(set_day, int) or set_day < 1):
        raise ShotListError("shot %r: set_day must be a whole number from 1" % slug)
    skip_to_time = shot.get("skip_to_time")
    if skip_to_time is not None:
        parse_time(skip_to_time)
    for key in ("crop_showcase", "hide_farmer"):
        if not isinstance(shot.get(key, False), bool):
            raise ShotListError("shot %r: %s must be true or false" % (slug, key))
    console = shot.get("console", [])
    if not isinstance(console, list) or any(
            not isinstance(command, str) or not command.strip() or "\n" in command for command in console):
        raise ShotListError("shot %r: console must be a list of non-empty one-line commands" % slug)
    return {
        "slug": slug,
        "console": [command.strip() for command in console],
        "caption": _text(shot, "caption", True),
        "spoiler": _text(shot, "spoiler", False),
        "location": [float(v) for v in location],
        "pitch": _number(shot, "pitch", MIN_PITCH, MAX_PITCH),
        "yaw": _number(shot, "yaw", -360.0, 360.0),
        "fov": _number({**shot, "fov": shot.get("fov", DEFAULT_FOV)}, "fov", 20.0, 120.0),
        "set_day": set_day,
        "skip_to_time": skip_to_time,
        "crop_showcase": shot.get("crop_showcase", False),
        "hide_farmer": shot.get("hide_farmer", False),
        "settle_seconds": _number({**shot, "settle_seconds": shot.get("settle_seconds", DEFAULT_SETTLE_SECONDS)},
                                  "settle_seconds", 0.5, 30.0),
    }


def check_shots(shots):
    """Checks the whole list: each shot, unique slugs and times that only move forward within a day.

    The clock only runs forward (SkipToTime), so the list is in the order the day happens. SetDay starts
    a new run of times.
    """
    if not isinstance(shots, list) or not shots:
        raise ShotListError("shots must be a non-empty list")
    checked = []
    seen = set()
    last_minutes = None
    for raw in shots:
        shot = check_shot(raw)
        if shot["slug"] in seen:
            raise ShotListError("slug %r is used twice" % shot["slug"])
        seen.add(shot["slug"])
        if shot["set_day"] is not None:
            last_minutes = None
        if shot["skip_to_time"] is not None:
            minutes = parse_time(shot["skip_to_time"])
            if last_minutes is not None and minutes < last_minutes:
                raise ShotListError("shot %r goes back in time to %s; the clock only runs forward, "
                                    "so order the list by time or set_day" % (shot["slug"], shot["skip_to_time"]))
            last_minutes = minutes
        checked.append(shot)
    return checked


def load_shots(path):
    """Reads shots.json and returns the checked shots."""
    with open(path, "r", encoding="utf-8-sig") as handle:
        try:
            document = json.load(handle)
        except json.JSONDecodeError as error:
            raise ShotListError("%s is not valid JSON: %s" % (path, error))
    if not isinstance(document, dict):
        raise ShotListError("%s must hold an object with a shots list" % path)
    return check_shots(document.get("shots"))


def caption_text(shot):
    """The caption file's text: one line, then the optional Spoiler line, as the devlog inbox wants."""
    lines = [shot["caption"]]
    if shot["spoiler"]:
        lines.append("Spoiler: " + shot["spoiler"])
    return "\n".join(lines) + "\n"


def main(arguments):
    """Command line for the PowerShell script: `check <list>` prints the shot count, `captions <list> <folder> <date>`
    writes <date>-<slug>.txt for every shot with caption_text."""
    if len(arguments) == 2 and arguments[0] == "check":
        print(len(load_shots(arguments[1])))
        return 0
    if len(arguments) == 4 and arguments[0] == "captions":
        shots = load_shots(arguments[1])
        for shot in shots:
            path = os.path.join(arguments[2], "%s-%s.txt" % (arguments[3], shot["slug"]))
            with open(path, "w", encoding="utf-8", newline="\n") as handle:
                handle.write(caption_text(shot))
        return 0
    print("usage: shot_list.py check <list> | captions <list> <folder> <date>", file=sys.stderr)
    return 2


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except ShotListError as error:
        print("shot list error: %s" % error, file=sys.stderr)
        sys.exit(1)
