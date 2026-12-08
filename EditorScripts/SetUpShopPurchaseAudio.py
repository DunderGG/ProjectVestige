# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Import and configure only the insufficient-funds cue and its one feedback row.

From the project folder in PowerShell, with Unreal Editor closed:

    $Project = (Resolve-Path "Vestige.uproject").Path
    $Script = (Resolve-Path "EditorScripts/SetUpShopPurchaseAudio.py").Path
    & "<UE 5.8>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $Project -run=pythonscript "-script=`"$Script`"" `
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Run Art/Audio/make_shop_insufficient_funds.py first, and close the Unreal Editor. This entrypoint changes and saves
only S_Shop_InsufficientFunds under /Game/Vestige/Audio/Shop and the Shop.NotEnoughMoney row in DA_FeedbackResponses.
It leaves the success cue's package and rows and every other response unchanged. Set
VESTIGE_REIMPORT_SHOP_FUNDS=1 to replace an existing import.
Every line it prints starts with "SetUpShopPurchaseAudio:".
"""

import os

import unreal
from EditorScripts import Shared


SOUND_NAME = "S_Shop_InsufficientFunds"
SOUND_SOURCE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", SOUND_NAME + ".wav")
SOUND_FOLDER = "/Game/Vestige/Audio/Shop"
SOUND_CLASS_PATH = "/Game/Vestige/Audio/Mix/SCL_Effects"
FEEDBACK_RESPONSES = "/Game/Vestige/UI/DA_FeedbackResponses"
FEEDBACK_TAG = "Vestige.Feedback.Shop.NotEnoughMoney"
REIMPORT = os.environ.get("VESTIGE_REIMPORT_SHOP_FUNDS") == "1"


def log(message):
	Shared.log("SetUpShopPurchaseAudio", message)


def fail(message):
	Shared.fail("SetUpShopPurchaseAudio", message)


def load(path):
	return Shared.load(path, fail)


def make_tag(name):
	return Shared.make_tag(name, unreal.GameplayTagLibrary.is_gameplay_tag_valid, fail)


def set_feedback_sound(sound):
    asset = load(FEEDBACK_RESPONSES)
    responses = asset.get_editor_property("responses")
    make_tag(FEEDBACK_TAG)
    matches = [key for key in responses.keys() if str(unreal.GameplayTagLibrary.get_tag_name(key)) == FEEDBACK_TAG]
    if not matches:
        fail("DA_FeedbackResponses has no row " + FEEDBACK_TAG)
    response = responses[matches[0]]
    if response.get_editor_property("sound") == sound:
        log("the row " + FEEDBACK_TAG + " already plays " + sound.get_name())
        return
    # Sound is EditDefaultsOnly, which set_editor_property refuses on a struct; import_text sets only this field.
    response.import_text("(Sound={0})".format(sound.get_path_name()))
    if response.get_editor_property("sound") != sound:
        fail("Couldn't set the sound of the row " + FEEDBACK_TAG)
    responses[matches[0]] = response
    log("set the sound of the row " + FEEDBACK_TAG)
    asset.modify()
    asset.set_editor_property("responses", responses)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        fail("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


def import_wave():
	return Shared.import_wave(SOUND_NAME, SOUND_FOLDER, SOUND_SOURCE, REIMPORT, log, fail)


effects = load(SOUND_CLASS_PATH)
if not isinstance(effects, unreal.SoundClass):
    fail(SOUND_CLASS_PATH + " isn't a SoundClass")

sound = import_wave()
changed = bool(Shared.set_properties_if_different(sound, (
    ("sound_class_object", effects),
    ("loading_behavior", unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD),
    ("looping", False),
    ("attenuation_settings", None),
)))
if changed:
	Shared.save(sound, log, fail)

duration = sound.get_editor_property("duration")
channels = sound.get_editor_property("num_channels")
log("result class={0}, channels={1}, duration={2:.3f}s, looping={3}, sound_class={4}, loading={5}, attenuation={6}".format(
    sound.get_class().get_name(), channels, duration, sound.get_editor_property("looping"),
    sound.get_editor_property("sound_class_object").get_name(), sound.get_editor_property("loading_behavior"),
    sound.get_editor_property("attenuation_settings")))
set_feedback_sound(sound)
log("done; only the new shop sound and its one response row are in scope")
