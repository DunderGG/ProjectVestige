# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the audio content (Docs/Systems/14-Audio.md), headless, with the editor closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpAudio.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Run Art/Audio/prepare_well_pour.py and Art/Audio/prepare_shipping_deposit.py to regenerate the well-fill and shipping
WAVs. The two morning sounds are normalized in Art/Export from Art/Audio/Sources/Bell_Arpeggio_24.wav.

1. SCL_Overall and SCL_Effects (/Game/Vestige/Audio/Mix): made if missing; Effects is made a child of Overall.
2. S_Water_FillCan and the morning sound waves (/Game/Vestige/Audio/Water and /Morning): imported from their WAVs if
   missing (or again when VESTIGE_REIMPORT_AUDIO is 1), their sound class set to SCL_Effects and loading behaviour to
   Retain On Load. Set VESTIGE_REIMPORT_WELL_SPLASH=1 to reimport just the splash.
3. The shop waves (/Game/Vestige/Audio/Shop) and S_Feedback_ActionRefused (/Game/Vestige/Audio/Feedback):
   imported from their WAVs with the same sound settings. Run Art/Audio/make_action_refused.py to generate the
   refusal WAV. The payout count's tick is a MetaSound that SetUpMoneyLine.py builds.
4. S_Shipping_Deposit (/Game/Vestige/Audio/Shipping): imported with the same settings as the other feedback waves.
5. DA_FeedbackResponses: assigns the feedback sounds to their rows, including the deposit sound to Shipping.Shipped.

It changes and saves those assets and nothing else. Run it again at any time: it only writes what differs. Every line it
prints starts with "SetUpAudio:".
"""

import os

import unreal

MIX_FOLDER = "/Game/Vestige/Audio/Mix"
WATER_FOLDER = "/Game/Vestige/Audio/Water"
MORNING_FOLDER = "/Game/Vestige/Audio/Morning"
SHOP_FOLDER = "/Game/Vestige/Audio/Shop"
FEEDBACK_FOLDER = "/Game/Vestige/Audio/Feedback"
SHIPPING_FOLDER = "/Game/Vestige/Audio/Shipping"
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
REFUSAL_NAME = "S_Feedback_ActionRefused"
REFUSAL_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", REFUSAL_NAME + ".wav")
DEPOSIT_NAME = "S_Shipping_Deposit"
DEPOSIT_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", DEPOSIT_NAME + ".wav")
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
DEPOSIT_TAGS = ("Vestige.Feedback.Shipping.Shipped",)
REFUSAL_TAGS = (
    "Vestige.Feedback.Water.CanEmpty",
    "Vestige.Feedback.Inventory.Full",
    "Vestige.Feedback.Farm.CantPlant",
    "Vestige.Feedback.Farm.OutOfSeason",
    "Vestige.Feedback.Farm.NeedsContamination",
    "Vestige.Feedback.Farm.TooContaminated",
)
REIMPORT = os.environ.get("VESTIGE_REIMPORT_AUDIO") == "1"
REIMPORT_WELL_SPLASH = os.environ.get("VESTIGE_REIMPORT_WELL_SPLASH") == "1"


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


def import_wave(name, destination_path, source_file, reimport):
    path = destination_path + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path) and not reimport:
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
    if wave is None or not isinstance(wave, unreal.SoundWave) or wave not in task.get_objects():
        fail("Importing " + source_file + " didn't give a SoundWave at " + path)
    log("imported " + path)
    return wave


def set_up_wave(name, destination_path, source_file, effects, reimport=REIMPORT):
    wave = import_wave(name, destination_path, source_file, reimport)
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


def log_wave(wave):
    log("{0}: {1}, {2} channel(s), {3:.3f} s, looping {4}, class {5}, loading {6}, attenuation {7}".format(
        wave.get_name(), wave.get_class().get_name(), wave.get_editor_property("num_channels"),
        wave.get_editor_property("duration"), wave.get_editor_property("looping"),
        wave.get_editor_property("sound_class_object").get_name(), wave.get_editor_property("loading_behavior"),
        wave.get_editor_property("attenuation_settings")))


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
splash = set_up_wave(SPLASH_NAME, WATER_FOLDER, SPLASH_FILE, effects_class, REIMPORT or REIMPORT_WELL_SPLASH)
log_wave(splash)
slept = set_up_wave(SLEPT_NAME, MORNING_FOLDER, SLEPT_FILE, effects_class)
stayed_up = set_up_wave(STAYED_UP_NAME, MORNING_FOLDER, STAYED_UP_FILE, effects_class)
shop_purchase = set_up_wave(SHOP_PURCHASE_NAME, SHOP_FOLDER, SHOP_PURCHASE_FILE, effects_class)
shop_funds = set_up_wave(SHOP_FUNDS_NAME, SHOP_FOLDER, SHOP_FUNDS_FILE, effects_class)
refusal = set_up_wave(REFUSAL_NAME, FEEDBACK_FOLDER, REFUSAL_FILE, effects_class)
log_wave(refusal)
deposit = set_up_wave(DEPOSIT_NAME, SHIPPING_FOLDER, DEPOSIT_FILE, effects_class)
log_wave(deposit)
set_feedback_sounds(((splash, SPLASH_TAGS), (slept, SLEPT_TAGS), (stayed_up, STAYED_UP_TAGS),
                     (shop_purchase, SHOP_PURCHASE_TAGS), (shop_funds, SHOP_FUNDS_TAGS), (refusal, REFUSAL_TAGS),
                     (deposit, DEPOSIT_TAGS)))
log("done")
