# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up Hob's reminder of crops at risk (Docs/Systems/11-Dialogue.md, "Crops at risk"), headless, with the editor closed and
VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpHobCropReminder.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Needs Hob's trust track (EditorScripts/SetUpHobTrust.py has run). It makes or updates, and saves:

1. ST_Dialogue: the six H-11 entries of Docs/Spoilers/Dialogue/Hob-Trust.md (key = the line ID). It stops before changing anything
   when an entry already in the table differs from the writer's file, so no older text can change.
2. The seven conversations in /Game/Vestige/Dialogue: three captions said in passing and four talks of one line.

It changes nothing else. A rerun rewrites the same values. Its own lines start with "SetUpHobCropReminder:"; the helpers it shares
with SetUpHobTrust.py print that script's name.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared
from EditorScripts import SetUpHobTrust as Trust

CROP_LINES = [
    "Hob.Passing.CropsAtRisk",
    "Hob.Passing.CropsLastNights",
    "Hob.Passing.CropsLost",
    "Hob.Crops.AtRisk.1",
    "Hob.Crops.AtRisk.2",
    "Hob.Crops.Lost.1",
]

# "Once a season" for a flag: over the 5 days between two days of one window, under the 23 between two windows.
SEASON_DAYS = 7
# The at-risk talks are at least three days apart.
TALK_SPACING_DAYS = 2

AT_RISK_CAPTION_PRIORITY = 40
LOST_CAPTION_PRIORITY = 15
AT_RISK_TALK_PRIORITY = 54
LOST_TALK_PRIORITY = 53

AT_RISK_TOLD = "Crops.AtRiskTold"
LOST_TOLD = "Crops.LostTold"

# The captions: (name, priority, first day, last day, risk, the talk's flag, days that talk keeps the caption away).
CAPTIONS = [
    ("CropsAtRisk", AT_RISK_CAPTION_PRIORITY, 22, 25, "AT_RISK", AT_RISK_TOLD, 0),
    ("CropsLastNights", AT_RISK_CAPTION_PRIORITY, 26, 27, "AT_RISK", AT_RISK_TOLD, 0),
    ("CropsLost", LOST_CAPTION_PRIORITY, 22, 27, "LOST", LOST_TOLD, SEASON_DAYS),
]

# The talks: (name, line ID, priority, first day, last day, risk, flag condition, flag it sets). An asset per text, since a pool could
# repeat one. The second text advises watering twice, which is wasted on day 27, so that day has the first text only.
TALKS = [
    ("HobCropsAtRisk1", "Hob.Crops.AtRisk.1", AT_RISK_TALK_PRIORITY, 22, 26, "AT_RISK",
     Trust.not_flag(AT_RISK_TOLD, SEASON_DAYS), AT_RISK_TOLD),
    ("HobCropsAtRisk2", "Hob.Crops.AtRisk.2", AT_RISK_TALK_PRIORITY, 22, 26, "AT_RISK",
     Trust.flag_set(AT_RISK_TOLD, TALK_SPACING_DAYS + 1, SEASON_DAYS), AT_RISK_TOLD),
    ("HobCropsAtRiskLastNight", "Hob.Crops.AtRisk.1", AT_RISK_TALK_PRIORITY, 27, 27, "AT_RISK",
     Trust.not_flag(AT_RISK_TOLD, TALK_SPACING_DAYS), AT_RISK_TOLD),
    ("HobCropsLost", "Hob.Crops.Lost.1", LOST_TALK_PRIORITY, 22, 27, "LOST",
     Trust.not_flag(LOST_TOLD, SEASON_DAYS), LOST_TOLD),
]


def log(message):
    Shared.log("SetUpHobCropReminder", message)


def fail(message):
    Shared.fail("SetUpHobCropReminder", message)


def check_lines(lines):
    """Stops when the file lacks a crop line, or when an entry already in ST_Dialogue differs from the file, before any change."""
    missing = [key for key in CROP_LINES if key not in lines]
    if missing:
        fail("{0} has no line {1}".format(Trust.LINES_FILE, ", ".join(missing)))
    table_id = unreal.StringTableLibrary.get_table_id(Trust.load(Trust.TABLE_PATH))
    in_table = {str(key) for key in unreal.StringTableLibrary.get_keys_from_string_table(table_id)}
    differing = [key for key, (_, line_text) in lines.items() if key in in_table
                 and unreal.StringTableLibrary.get_table_entry_source_string(table_id, key) != line_text]
    if differing:
        fail("ST_Dialogue differs from {0} in {1}".format(Trust.LINES_FILE, ", ".join(differing)))
    log("fact: {0} of the file's {1} lines are in ST_Dialogue with the file's text".format(
        len([key for key in lines if key in in_table]), len(lines)))


def base_conditions(from_day, to_day, risk):
    return [("met", True), ("date", 1, "", from_day, to_day), ("crop_risk", risk)]


def set_up_captions():
    for name, priority, from_day, to_day, risk, told_flag, told_days in CAPTIONS:
        said_flag = "Passing." + name
        conditions = base_conditions(from_day, to_day, risk) + [
            Trust.not_flag(said_flag, SEASON_DAYS), Trust.not_flag(told_flag, told_days), Trust.not_flag("PassingSaid", 0)]
        Trust.write_dialogue("HobPassing" + name, priority, conditions,
                             [Trust.line("Hob.Passing." + name, outcomes=[("flag", said_flag), ("flag", "PassingSaid")])],
                             delivery=unreal.VestigeDialogueDelivery.PASSING)


def set_up_talks():
    for name, line_id, priority, from_day, to_day, risk, told_condition, told_flag in TALKS:
        Trust.write_dialogue(name, priority, base_conditions(from_day, to_day, risk) + [told_condition],
                             [Trust.line(line_id, outcomes=[("flag", told_flag)])])


def main():
    lines, _ = Trust.read_lines()
    check_lines(lines)
    Trust.fill_string_table(lines, CROP_LINES)
    set_up_captions()
    set_up_talks()
    log("done")


if __name__ == "__main__":
    main()
