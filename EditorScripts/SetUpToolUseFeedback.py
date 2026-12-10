# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Sets each base tool's use time, use animation and impact time (Docs/Systems/15-EffectsAndFeedback.md, "The farm action feedback",
*The data*), headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpToolUseFeedback.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

TOOLS is the table: one row per tool asset with its UseMontage and ImpactSeconds. A row whose montage asset doesn't exist
yet is skipped with a line saying so, so the table can name the montages before the artist has imported them. Safe to run
again: it changes only what differs, and saves only what it changed. Every line it prints starts with "SetUpToolUseFeedback:".
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared

TOOL_FOLDER = "/Game/Vestige/Tools"
MONTAGE_FOLDER = "/Game/Vestige/Animations/FarmActions"

# Every base tool takes 0.5 s per use, the length of the farm action montages.
USE_SECONDS = 0.5

# (tool asset, montage asset, ImpactSeconds). The impact is when the tool meets the soil in the montage.
TOOLS = [
    ("DA_Tool_Hoe", "AM_Farm_Till", 0.32),
    ("DA_Tool_Seeds", "AM_Farm_Plant", 0.32),
    ("DA_Tool_WateringCan", "AM_Farm_Water", 0.32),
    ("DA_Tool_Hand", "AM_Farm_Harvest", 0.30),
]


def log(message):
    Shared.log("SetUpToolUseFeedback", message)


def fail(message):
    Shared.fail("SetUpToolUseFeedback", message)


def set_up_tool(tool_name, montage_name, impact_seconds):
    montage_path = MONTAGE_FOLDER + "/" + montage_name
    if not unreal.EditorAssetLibrary.does_asset_exist(montage_path):
        log("skipped %s: %s doesn't exist yet" % (tool_name, montage_path))
        return
    tool = Shared.load(TOOL_FOLDER + "/" + tool_name, fail)
    montage = Shared.load(montage_path, fail)
    changes = []
    # A float property reads back as a 32-bit float, so compare with a tolerance.
    if abs(tool.get_editor_property("use_seconds") - USE_SECONDS) > 1e-6:
        tool.modify()
        tool.set_editor_property("use_seconds", USE_SECONDS)
        changes.append(("use_seconds", USE_SECONDS))
    if abs(tool.get_editor_property("use_seconds") - montage.get_editor_property("sequence_length")) > 0.001:
        log("note: %s UseSeconds is %.3f but %s is %.3f s long; the montage is played at a fitted rate"
            % (tool_name, tool.get_editor_property("use_seconds"), montage_name, montage.get_editor_property("sequence_length")))
    current = tool.get_editor_property("use_montage")
    if current is None or current.get_path_name() != montage.get_path_name():
        tool.modify()
        tool.set_editor_property("use_montage", montage)
        changes.append(("use_montage", montage))
    if abs(tool.get_editor_property("impact_seconds") - impact_seconds) > 1e-6:
        tool.modify()
        tool.set_editor_property("impact_seconds", impact_seconds)
        changes.append(("impact_seconds", impact_seconds))
    if not changes:
        log("%s already has %s, UseSeconds %s and ImpactSeconds %s" % (tool_name, montage_name, USE_SECONDS, impact_seconds))
        return
    Shared.save(tool, log, fail)
    log("%s: set %s" % (tool_name, ", ".join(name for name, _ in changes)))
    log("%s now has UseSeconds %.3f, ImpactSeconds %.3f" % (tool_name, tool.get_editor_property("use_seconds"), tool.get_editor_property("impact_seconds")))


def main():
    for tool_name, montage_name, impact_seconds in TOOLS:
        set_up_tool(tool_name, montage_name, impact_seconds)


main()
