# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Set up the audio content (Docs/Systems/14-Audio.md), headless, with the editor closed and VestigeEditor built:

    UnrealEditor-Cmd.exe Vestige.uproject -run=pythonscript -script=EditorScripts/SetUpAudio.py
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Run Art/Audio/make_water_fill_can.py first, so Art/Export/S_Water_FillCan.wav exists. The two morning sounds are
normalized in Art/Export from the CC0 source in Art/Audio/Sources/Bell_Arpeggio_24.wav.

1. SCL_Overall and SCL_Effects (/Game/Vestige/Audio/Mix): made if missing; Effects is made a child of Overall.
2. S_Water_FillCan and the morning sound waves (/Game/Vestige/Audio/Water and /Morning): imported from their WAVs if
   missing (or again when VESTIGE_REIMPORT_AUDIO is 1), their sound class set to SCL_Effects and loading behaviour to
   Retain On Load.
3. S_Shop_Purchase and S_Shop_InsufficientFunds (/Game/Vestige/Audio/Shop): imported from their WAVs with the same
   sound settings, and S_Money_CountTick (/Game/Vestige/Audio/Money), the payout count's tick, which WBP_Money
   plays rather than a feedback row.
4. DA_FeedbackResponses: sets Sound on the two water rows, all Day.Slept rows to S_Morning_Slept, all Day.StayedUp
   rows to S_Morning_StayedUp, both Shop.Bought rows to S_Shop_Purchase, and Shop.NotEnoughMoney to
   S_Shop_InsufficientFunds, leaving their texts.

It changes and saves those assets and nothing else. Run it again at any time: it only writes what differs. Every line it
prints starts with "SetUpAudio:".
"""

import os

import unreal

MIX_FOLDER = "/Game/Vestige/Audio/Mix"
WATER_FOLDER = "/Game/Vestige/Audio/Water"
MORNING_FOLDER = "/Game/Vestige/Audio/Morning"
SHOP_FOLDER = "/Game/Vestige/Audio/Shop"
MONEY_FOLDER = "/Game/Vestige/Audio/Money"
OVERALL_NAME = "SCL_Overall"
EFFECTS_NAME = "SCL_Effects"
SPLASH_NAME = "S_Water_FillCan"
SPLASH_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", "S_Water_FillCan.wav")
SLEPT_NAME = "S_Morning_Slept"
SLEPT_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", SLEPT_NAME + ".wav")
STAYED_UP_NAME = "S_Morning_StayedUp"
STAYED_UP_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", STAYED_UP_NAME + ".wav")
SHOP_PURCHASE_NAME = "S_Shop_Purchase"
SHOP_PURCHASE_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", SHOP_PURCHASE_NAME + ".wav")
SHOP_FUNDS_NAME = "S_Shop_InsufficientFunds"
SHOP_FUNDS_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", SHOP_FUNDS_NAME + ".wav")
COUNT_TICK_NAME = "S_Money_CountTick"
COUNT_TICK_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", COUNT_TICK_NAME + ".wav")
FEEDBACK_RESPONSES = "/Game/Vestige/UI/DA_FeedbackResponses"
SPLASH_TAGS = ("Vestige.Feedback.Water.CanFilled", "Vestige.Feedback.Water.WellRanDry")
SLEPT_TAGS = (
    "Vestige.Feedback.Day.Slept",
    "Vestige.Feedback.Day.Slept.LastDay",
    "Vestige.Feedback.Day.Slept.NewSeason",
)
STAYED_UP_TAGS = (
    "Vestige.Feedback.Day.StayedUp",
    "Vestige.Feedback.Day.StayedUp.LastDay",
    "Vestige.Feedback.Day.StayedUp.NewSeason",
)
SHOP_PURCHASE_TAGS = (
    "Vestige.Feedback.Shop.Bought",
    "Vestige.Feedback.Shop.BoughtIntoBag",
)
SHOP_FUNDS_TAGS = ("Vestige.Feedback.Shop.NotEnoughMoney",)
REIMPORT = os.environ.get("VESTIGE_REIMPORT_AUDIO") == "1"


def log(message):
    unreal.log("SetUpAudio: " + message)


def fail(message):
    unreal.log_error("SetUpAudio: " + message)
    raise RuntimeError(message)


def load(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        fail("Can't load " + path)
    return asset


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        fail("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


def make_sound_class(name):
    """Returns the class and whether it was just made."""
    path = MIX_FOLDER + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(path + " exists")
        return load(path), False
    sound_class = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, MIX_FOLDER, unreal.SoundClass, unreal.SoundClassFactory())
    if sound_class is None:
        fail("Can't create " + path)
    log("created " + path)
    return sound_class, True


def set_up_sound_classes():
    overall, overall_made = make_sound_class(OVERALL_NAME)
    effects, effects_made = make_sound_class(EFFECTS_NAME)
    changed = overall_made or effects_made
    children = list(overall.get_editor_property("child_classes"))
    if effects not in children:
        children.append(effects)
        overall.modify()
        overall.set_editor_property("child_classes", children)
        log("made " + EFFECTS_NAME + " a child of " + OVERALL_NAME)
        changed = True
    # ParentClass isn't editable: the parent's PostEditChangeProperty sets it. Check, since nothing repairs a mismatch on load.
    if effects.get_editor_property("parent_class") != overall:
        fail(EFFECTS_NAME + "'s parent class isn't " + OVERALL_NAME + " after setting Overall's child classes")
    if changed:
        save(overall)
        save(effects)
    return effects


def import_wave(name, destination_path, source_file):
    path = destination_path + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path) and not REIMPORT:
        log(path + " exists")
        return load(path)
    if not os.path.isfile(source_file):
        fail("Can't find " + source_file)
    if not unreal.EditorAssetLibrary.does_directory_exist(destination_path):
        unreal.EditorAssetLibrary.make_directory(destination_path)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source_file)
    task.set_editor_property("destination_path", destination_path)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = unreal.EditorAssetLibrary.load_asset(path)
    if wave is None or not isinstance(wave, unreal.SoundWave):
        fail("Importing " + source_file + " didn't give a SoundWave at " + path)
    log("imported " + path)
    return wave


def set_up_wave(name, destination_path, source_file, effects):
    wave = import_wave(name, destination_path, source_file)
    wave.modify()
    changed = False
    if wave.get_editor_property("sound_class_object") != effects:
        wave.set_editor_property("sound_class_object", effects)
        changed = True
    retain = unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD
    if wave.get_editor_property("loading_behavior") != retain:
        wave.set_editor_property("loading_behavior", retain)
        changed = True
    if wave.get_editor_property("looping"):
        wave.set_editor_property("looping", False)
        changed = True
    if changed:
        save(wave)
    else:
        log(name + " already has its sound class and loading behaviour")
    return wave


def make_tag(name):
    tag = unreal.GameplayTag()
    tag.import_text('(TagName="{0}")'.format(name))
    if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
        fail("The tag manager doesn't know " + name + "; build VestigeEditor first")
    return tag


def set_feedback_sounds(sounds_and_tags):
    asset = load(FEEDBACK_RESPONSES)
    responses = asset.get_editor_property("responses")
    changed = False
    for wave, tag_names in sounds_and_tags:
        for tag_name in tag_names:
            make_tag(tag_name)
            matches = [key for key in responses.keys() if str(unreal.GameplayTagLibrary.get_tag_name(key)) == tag_name]
            if not matches:
                fail("DA_FeedbackResponses has no row " + tag_name)
            response = responses[matches[0]]
            if response.get_editor_property("sound") == wave:
                log("the row " + tag_name + " already plays " + wave.get_name())
                continue
            # Sound is EditDefaultsOnly, which set_editor_property refuses on a struct; import_text sets only the named field.
            response.import_text("(Sound={0})".format(wave.get_path_name()))
            if response.get_editor_property("sound") != wave:
                fail("Couldn't set the sound of the row " + tag_name)
            responses[matches[0]] = response
            log("set the sound of the row " + tag_name)
            changed = True
    if not changed:
        return
    asset.modify()
    asset.set_editor_property("responses", responses)
    save(asset)


effects_class = set_up_sound_classes()
splash = set_up_wave(SPLASH_NAME, WATER_FOLDER, SPLASH_FILE, effects_class)
slept = set_up_wave(SLEPT_NAME, MORNING_FOLDER, SLEPT_FILE, effects_class)
stayed_up = set_up_wave(STAYED_UP_NAME, MORNING_FOLDER, STAYED_UP_FILE, effects_class)
shop_purchase = set_up_wave(SHOP_PURCHASE_NAME, SHOP_FOLDER, SHOP_PURCHASE_FILE, effects_class)
shop_funds = set_up_wave(SHOP_FUNDS_NAME, SHOP_FOLDER, SHOP_FUNDS_FILE, effects_class)
set_up_wave(COUNT_TICK_NAME, MONEY_FOLDER, COUNT_TICK_FILE, effects_class)
set_feedback_sounds(((splash, SPLASH_TAGS), (slept, SLEPT_TAGS), (stayed_up, STAYED_UP_TAGS),
                     (shop_purchase, SHOP_PURCHASE_TAGS), (shop_funds, SHOP_FUNDS_TAGS)))
log("done")
