# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the water feedback in DA_FeedbackResponses, with VestigeEditor built and the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpDirtyWaterFeedback.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Updates the empty-can message in place, keeping its localization key and sound, and adds a text-only
report for a dirty fill, and a refusal for dirty water into a can holding clean water (the empty can's
sound). Saves only DA_FeedbackResponses and only when a row changes.
"""

import re

import unreal


FEEDBACK_PATH = "/Game/Vestige/UI/DA_FeedbackResponses"
EMPTY = "Vestige.Feedback.Water.CanEmpty"
DIRTY_FILL = "Vestige.Feedback.Water.DirtyCanFilled"
LEGACY_EMPTY_TEXT = "Your can is empty. Fill it at the well."
EMPTY_TEXT = "Your can is empty. Fill it at a water source."
DIRTY_FILL_TEXT = "Can filled. Dirty water contaminates soil."
HOLDS_CLEAN = "Vestige.Feedback.Water.CanHoldsClean"
HOLDS_CLEAN_TEXT = "Use up your clean water first. Dirty water would spoil it."


def migrate_empty_response(response):
    message = str(response.get_editor_property("message"))
    if message == EMPTY_TEXT:
        return response, False
    old_literal = '"' + LEGACY_EMPTY_TEXT + '"'
    exported = response.export_text()
    if message != LEGACY_EMPTY_TEXT or exported.count(old_literal) != 1:
        raise RuntimeError("Cannot migrate the empty-can message with its localization and audio intact.")

    replacement = unreal.VestigeFeedbackResponse()
    replacement.import_text(exported.replace(old_literal, '"' + EMPTY_TEXT + '"', 1))
    if str(replacement.get_editor_property("message")) != EMPTY_TEXT:
        raise RuntimeError("The empty-can message was not updated.")
    if replacement.get_editor_property("sound") != response.get_editor_property("sound"):
        raise RuntimeError("Migrating the empty-can message changed its sound.")
    return replacement, True


def main():
    asset = unreal.EditorAssetLibrary.load_asset(FEEDBACK_PATH)
    if asset is None:
        raise RuntimeError("Cannot load " + FEEDBACK_PATH)
    responses = asset.get_editor_property("responses")
    tags = {str(unreal.GameplayTagLibrary.get_tag_name(tag)): tag for tag in responses.keys()}
    if EMPTY not in tags:
        raise RuntimeError("Missing " + EMPTY + ". Run SetUpWell.py first.")

    empty_response, changed = migrate_empty_response(responses[tags[EMPTY]])
    if changed:
        responses[tags[EMPTY]] = empty_response

    if DIRTY_FILL in tags:
        dirty_response = responses[tags[DIRTY_FILL]]
    else:
        tag = unreal.GameplayTag()
        tag.import_text('(TagName="{}")'.format(DIRTY_FILL))
        if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
            raise RuntimeError("Build VestigeEditor with " + DIRTY_FILL + " before running this script.")
        dirty_response = unreal.VestigeFeedbackResponse()
        dirty_response.import_text('(Message=NSLOCTEXT("VestigeFeedback", "Water.DirtyCanFilled", "{}"))'.format(DIRTY_FILL_TEXT))
        responses[tag] = dirty_response
        changed = True
    if str(dirty_response.get_editor_property("message")) != DIRTY_FILL_TEXT or dirty_response.get_editor_property("sound") is not None:
        raise RuntimeError("Unexpected dirty fill message or sound in " + FEEDBACK_PATH)

    if HOLDS_CLEAN in tags:
        holds_response = responses[tags[HOLDS_CLEAN]]
    else:
        tag = unreal.GameplayTag()
        tag.import_text('(TagName="{}")'.format(HOLDS_CLEAN))
        if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
            raise RuntimeError("Build VestigeEditor with " + HOLDS_CLEAN + " before running this script.")
        # The refusal cue is the empty can's sound: copy its row and swap only the message.
        empty_export = empty_response.export_text()
        message_pattern = r'NSLOCTEXT\("([^"]*)",\s*"[^"]*",\s*"' + re.escape(EMPTY_TEXT) + '"\\)'
        if len(re.findall(message_pattern, empty_export)) != 1:
            raise RuntimeError("Cannot find the empty-can message to copy the refusal sound row from.")
        holds_response = unreal.VestigeFeedbackResponse()
        holds_response.import_text(
            re.sub(message_pattern, lambda m: 'NSLOCTEXT("{}", "Water.CanHoldsClean", "{}")'.format(m.group(1), HOLDS_CLEAN_TEXT), empty_export)
        )
        responses[tag] = holds_response
        changed = True
    if str(holds_response.get_editor_property("message")) != HOLDS_CLEAN_TEXT:
        raise RuntimeError("Unexpected can-holds-clean message in " + FEEDBACK_PATH)
    if holds_response.get_editor_property("sound") != empty_response.get_editor_property("sound"):
        raise RuntimeError("The can-holds-clean row must use the empty can's refusal sound.")

    if changed:
        asset.modify()
        asset.set_editor_property("responses", responses)
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError("Cannot save " + FEEDBACK_PATH)
        unreal.log("SetUpDirtyWaterFeedback: saved " + FEEDBACK_PATH)
    else:
        unreal.log("SetUpDirtyWaterFeedback: no changes needed.")

    unreal.log("SetUpDirtyWaterFeedback: empty can = " + empty_response.export_text())
    unreal.log("SetUpDirtyWaterFeedback: dirty fill = " + dirty_response.export_text())


if __name__ == "__main__":
    main()
