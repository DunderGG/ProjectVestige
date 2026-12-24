# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""The volume control buses and the sound classes' volume modulators (Docs/Systems/14-Audio.md, Docs/Systems/17-Settings.md).

Run headless with the editor closed and VestigeEditor built, from the project folder in cmd.exe:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpVolumeBuses.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Makes CB_Volume_Master, CB_Volume_Music, CB_Volume_Effects and CB_Volume_Voice in /Game/Vestige/Audio/Mix on the plugin's Volume
parameter, and sets the Modulation > Volume > Modulators of each sound class: SCL_Overall {Master}; SCL_Effects, SCL_Ambience and
SCL_UI {Master, Effects}; SCL_Voice {Master, Voice}; SCL_Music {Master, Music}. A class lists the master bus and its category's bus because
a sound takes the modulation of its own class only, not of its parents'. Safe to run again: it writes only what differs.
It never makes a sound class: SetUpAudio.py, SetUpDaytimeAmbience.py, SetUpFarmMusic.py, SetUpVoices.py and SetUpTitleAudio.py own
them, and a missing one stops the script.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared


MIX_FOLDER = "/Game/Vestige/Audio/Mix"
VOLUME_PARAMETER = "/AudioModulation/Volume"

BUSES = {
    "Master": "CB_Volume_Master",
    "Music": "CB_Volume_Music",
    "Effects": "CB_Volume_Effects",
    "Voice": "CB_Volume_Voice",
}

# Each sound class and the categories whose buses reach its sounds.
CLASS_BUSES = {
    "SCL_Overall": ("Master",),
    "SCL_Effects": ("Master", "Effects"),
    "SCL_Ambience": ("Master", "Effects"),
    "SCL_UI": ("Master", "Effects"),
    "SCL_Voice": ("Master", "Voice"),
    "SCL_Music": ("Master", "Music"),
}


def log(message):
    Shared.log("SetUpVolumeBuses", message)


def save(asset):
    Shared.save(asset, log)


def make_bus(name, parameter):
    path = MIX_FOLDER + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        bus = unreal.EditorAssetLibrary.load_asset(path)
        made = False
    else:
        bus = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, MIX_FOLDER, unreal.SoundControlBus, unreal.SoundControlBusFactory())
        made = True
    if not isinstance(bus, unreal.SoundControlBus):
        raise RuntimeError("Can't load or create " + path)

    changed = made
    if bus.get_editor_property("parameter") != parameter:
        bus.set_editor_property("parameter", parameter)
        changed = True
    if changed:
        save(bus)
    else:
        log(name + " is as wanted")
    return bus


def set_modulators(class_name, buses):
    path = MIX_FOLDER + "/" + class_name
    sound_class = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(sound_class, unreal.SoundClass):
        raise RuntimeError(path + " is missing or isn't a SoundClass. Run the script that makes it first.")

    # The class's FSoundClassProperties holds the modulation settings; Python hands out copies, so each level is set back.
    properties = sound_class.get_editor_property("properties")
    settings = properties.get_editor_property("modulation_settings")
    destination = settings.get_editor_property("volume_modulation_destination")
    wanted = set(buses)
    current = set(destination.get_editor_property("modulators"))
    if current == wanted and destination.get_editor_property("enable_modulation"):
        log(class_name + " is as wanted")
        return

    destination.set_editor_property("enable_modulation", True)
    destination.set_editor_property("modulators", wanted)
    settings.set_editor_property("volume_modulation_destination", destination)
    properties.set_editor_property("modulation_settings", settings)
    sound_class.modify()
    sound_class.set_editor_property("properties", properties)
    save(sound_class)
    log(class_name + " modulators: " + ", ".join(sorted(bus.get_name() for bus in wanted)))


try:
    parameter = unreal.EditorAssetLibrary.load_asset(VOLUME_PARAMETER)
    if parameter is None:
        raise RuntimeError(VOLUME_PARAMETER + " not found: is the Audio Modulation plugin enabled?")

    made_buses = {category: make_bus(name, parameter) for category, name in BUSES.items()}
    for class_name, categories in CLASS_BUSES.items():
        set_modulators(class_name, [made_buses[category] for category in categories])
    log("DONE")
except Exception as error:
    import traceback
    log("FAILED " + str(error))
    log(traceback.format_exc())
    raise
