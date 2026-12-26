# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set the messages that say how to aim in DA_FeedbackResponses, with VestigeEditor built and the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpAimFeedback.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Updates the messages of Tool.NoTarget and Farm.Placement.NoTarget in place, keeping their localization keys and
sounds, and adds Interaction.NoTarget without a sound. Stops before saving if a message is neither the old text nor
the new one, so it never overwrites a text edited by hand. Saves only DA_FeedbackResponses, and only when a row changes.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared


FEEDBACK_PATH = "/Game/Vestige/UI/DA_FeedbackResponses"
TAG_PREFIX = "Vestige.Feedback."

# Row: the text it had, the text it gets. SetUpFarmPlacement.py makes the placement row with the same new text.
CHANGED_ROWS = {
    "Tool.NoTarget": ("Stand facing a farm tile.", "Walk toward a farm tile to aim at it."),
    "Farm.Placement.NoTarget": ("Face a farm tile to place this.", "Walk toward a farm tile to place this."),
}
NEW_ROW = "Interaction.NoTarget"
NEW_ROW_TEXT = "Walk toward something to use it."


def log(message):
    Shared.log("SetUpAimFeedback", message)


def fail(message):
    Shared.fail("SetUpAimFeedback", message)


def replace_message(key, response, old_text, new_text):
    """The row with new_text in place of old_text and everything else as it was, or None when it already has new_text."""
    message = str(response.get_editor_property("message"))
    if message == new_text:
        return None
    # The exported row holds the message as NSLOCTEXT(namespace, key, text), so only the text changes.
    old_literal = '"' + old_text + '"'
    exported = response.export_text()
    if message != old_text or exported.count(old_literal) != 1:
        fail("Unexpected text in " + key + ": " + exported)
    expected = exported.replace(old_literal, '"' + new_text + '"')
    replacement = unreal.VestigeFeedbackResponse()
    replacement.import_text(expected)
    if replacement.export_text() != expected:
        fail("Changing the text of " + key + " changed more than its text: " + replacement.export_text())
    return replacement


def make_silent_response(key, text):
    response = unreal.VestigeFeedbackResponse()
    response.import_text('(Message=NSLOCTEXT("VestigeFeedback", "{0}", "{1}"))'.format(key, text))
    return response


def main():
    asset = Shared.load(FEEDBACK_PATH, fail)
    responses = asset.get_editor_property("responses")
    tags = {str(unreal.GameplayTagLibrary.get_tag_name(tag)): tag for tag in responses.keys()}
    changed = False

    for key, (old_text, new_text) in CHANGED_ROWS.items():
        tag = tags.get(TAG_PREFIX + key)
        if tag is None:
            fail("Missing " + TAG_PREFIX + key)
        replacement = replace_message(key, responses[tag], old_text, new_text)
        if replacement is not None:
            responses[tag] = replacement
            changed = True

    new_tag = tags.get(TAG_PREFIX + NEW_ROW)
    if new_tag is None:
        new_tag = Shared.make_tag(TAG_PREFIX + NEW_ROW, unreal.GameplayTagLibrary.is_gameplay_tag_valid, fail)
        responses[new_tag] = make_silent_response(NEW_ROW, NEW_ROW_TEXT)
        changed = True
    new_response = responses[new_tag]
    if str(new_response.get_editor_property("message")) != NEW_ROW_TEXT or new_response.get_editor_property("sound") is not None:
        fail("Unexpected message or sound in " + NEW_ROW + ": " + new_response.export_text())

    if changed:
        asset.modify()
        asset.set_editor_property("responses", responses)
        Shared.save(asset, log, fail)
    else:
        log("no changes needed")

    for tag, response in asset.get_editor_property("responses").items():
        name = str(unreal.GameplayTagLibrary.get_tag_name(tag))
        if name.endswith(".NoTarget"):
            log(name + " = " + response.export_text())


if __name__ == "__main__":
    main()
