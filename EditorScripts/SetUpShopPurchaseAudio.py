# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Import and configure the shop purchase cue and its two successful feedback rows.

From the project folder in PowerShell, with Unreal Editor closed:

    $Project = (Resolve-Path "Vestige.uproject").Path
    $Script = (Resolve-Path "EditorScripts/SetUpShopPurchaseAudio.py").Path
    & "<UE 5.8>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $Project -run=pythonscript "-script=`"$Script`"" `
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Run Art/Audio/make_shop_purchase.py first, and close the Unreal Editor. This entrypoint changes and saves only
S_Shop_Purchase under /Game/Vestige/Audio/Shop and DA_FeedbackResponses. It assigns the sound to the two successful
purchase rows and leaves their texts and every other response unchanged. Set VESTIGE_REIMPORT_SHOP_PURCHASE=1 to
replace an existing import.
Every line it prints starts with "SetUpShopPurchaseAudio:".
"""

import os

import unreal


SOUND_NAME = "S_Shop_Purchase"
SOUND_SOURCE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", SOUND_NAME + ".wav")
SOUND_FOLDER = "/Game/Vestige/Audio/Shop"
SOUND_CLASS_PATH = "/Game/Vestige/Audio/Mix/SCL_Effects"
FEEDBACK_RESPONSES = "/Game/Vestige/UI/DA_FeedbackResponses"
SHOP_PURCHASE_TAGS = (
    "Vestige.Feedback.Shop.Bought",
    "Vestige.Feedback.Shop.BoughtIntoBag",
)
REIMPORT = os.environ.get("VESTIGE_REIMPORT_SHOP_PURCHASE") == "1"


def log(message):
    unreal.log("SetUpShopPurchaseAudio: " + message)


def fail(message):
    unreal.log_error("SetUpShopPurchaseAudio: " + message)
    raise RuntimeError(message)


def load(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        fail("Can't load " + path)
    return asset


def make_tag(name):
    tag = unreal.GameplayTag()
    tag.import_text('(TagName="{0}")'.format(name))
    if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
        fail("The tag manager doesn't know " + name + "; build VestigeEditor first")
    return tag


def set_feedback_sound(sound):
    asset = load(FEEDBACK_RESPONSES)
    responses = asset.get_editor_property("responses")
    changed = False
    for tag_name in SHOP_PURCHASE_TAGS:
        make_tag(tag_name)
        matches = [key for key in responses.keys() if str(unreal.GameplayTagLibrary.get_tag_name(key)) == tag_name]
        if not matches:
            fail("DA_FeedbackResponses has no row " + tag_name)
        response = responses[matches[0]]
        if response.get_editor_property("sound") == sound:
            log("the row " + tag_name + " already plays " + sound.get_name())
            continue
        # Sound is EditDefaultsOnly, which set_editor_property refuses on a struct; import_text sets only this field.
        response.import_text("(Sound={0})".format(sound.get_path_name()))
        if response.get_editor_property("sound") != sound:
            fail("Couldn't set the sound of the row " + tag_name)
        responses[matches[0]] = response
        log("set the sound of the row " + tag_name)
        changed = True
    if not changed:
        return
    asset.modify()
    asset.set_editor_property("responses", responses)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        fail("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


def import_wave():
    path = SOUND_FOLDER + "/" + SOUND_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path) and not REIMPORT:
        log(path + " exists")
        return load(path)
    if not os.path.isfile(SOUND_SOURCE):
        fail("Can't find " + SOUND_SOURCE)
    if not unreal.EditorAssetLibrary.does_directory_exist(SOUND_FOLDER):
        unreal.EditorAssetLibrary.make_directory(SOUND_FOLDER)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", SOUND_SOURCE)
    task.set_editor_property("destination_path", SOUND_FOLDER)
    task.set_editor_property("destination_name", SOUND_NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = unreal.EditorAssetLibrary.load_asset(path)
    if wave is None or not isinstance(wave, unreal.SoundWave):
        fail("Importing " + SOUND_SOURCE + " didn't give a SoundWave at " + path)
    log("imported " + path)
    return wave


effects = load(SOUND_CLASS_PATH)
if not isinstance(effects, unreal.SoundClass):
    fail(SOUND_CLASS_PATH + " isn't a SoundClass")

sound = import_wave()
sound.modify()
changed = False
if sound.get_editor_property("sound_class_object") != effects:
    sound.set_editor_property("sound_class_object", effects)
    changed = True
if sound.get_editor_property("loading_behavior") != unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD:
    sound.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
    changed = True
if sound.get_editor_property("looping"):
    sound.set_editor_property("looping", False)
    changed = True
if sound.get_editor_property("attenuation_settings") is not None:
    sound.set_editor_property("attenuation_settings", None)
    changed = True
if changed:
    if not unreal.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
        fail("Can't save " + sound.get_path_name())
    log("saved " + sound.get_path_name())

duration = sound.get_editor_property("duration")
channels = sound.get_editor_property("num_channels")
log("result class={0}, channels={1}, duration={2:.3f}s, looping={3}, sound_class={4}, loading={5}, attenuation={6}".format(
    sound.get_class().get_name(), channels, duration, sound.get_editor_property("looping"),
    sound.get_editor_property("sound_class_object").get_name(), sound.get_editor_property("loading_behavior"),
    sound.get_editor_property("attenuation_settings")))
set_feedback_sound(sound)
log("done; only the shop sound and its two response rows were changed")
