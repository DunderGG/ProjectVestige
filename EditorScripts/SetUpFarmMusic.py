# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the farm's music: import the recordings, make the tunes and give them to the native music actor in L_Farm.

1. Imports each recording in TUNES from Art/Export, which the scripts Art/Audio/make_farm_*_music.py regenerate.
2. Makes a DA_Tune_* for each tune, with its recordings and the name it has in Docs/Design/MusicDesign.md, "Names". So to change a
   name, edit that table and run this script. A tune without exactly one name there fails the script before anything is saved.
3. Places the actor if it is missing and fills its three sets of tunes. It saves L_Farm only when something changed there: check
   first that the map has no uncommitted change of someone else's.

With the editor closed and VestigeEditor built, run from the project directory in cmd.exe:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpFarmMusic.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Set VESTIGE_REIMPORT_AUDIO=1 to reimport every source WAV. Safe to run again: it saves only what changed.
"""

import math
import os
import re
import sys
import wave

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared  # noqa: E402


AUDIO_FOLDER = "/Game/Vestige/Audio"
MIX_FOLDER = AUDIO_FOLDER + "/Mix"
MUSIC_FOLDER = AUDIO_FOLDER + "/Music"
MAP_PATH = "/Game/Maps/L_Farm"
SOURCE_FOLDER = os.path.join(unreal.Paths.project_dir(), "Art", "Export")

NAMES_FILE = os.path.join(unreal.Paths.project_dir(), "Docs", "Design", "MusicDesign.md")
# It has a name in the same table, but the title screen doesn't show it.
NAMED_ELSEWHERE = ("Title theme",)

# Each tune: the end of its asset's name, the actor's set it belongs to and its recordings. A set keeps this order, which the
# game's choice depends on: moving a tune changes which day plays what.
TUNES = (
    ("Morning1", "morning_tunes", ("S_Music_FarmMorning",)),
    ("Morning2", "morning_tunes", ("S_Music_FarmMorning2_A", "S_Music_FarmMorning2_B")),
    ("Morning3", "morning_tunes", ("S_Music_FarmMorning3_A", "S_Music_FarmMorning3_B")),
    ("Day1", "day_tunes", ("S_Music_FarmDay1_A", "S_Music_FarmDay1_B")),
    ("Day2", "day_tunes", ("S_Music_FarmDay2_A", "S_Music_FarmDay2_B")),
    ("Evening1", "evening_tunes", ("S_Music_FarmEvening1_A", "S_Music_FarmEvening1_B")),
    ("Evening2", "evening_tunes", ("S_Music_FarmEvening2_A", "S_Music_FarmEvening2_B")),
)


def log(message):
    Shared.log("SetUpFarmMusic", message)


def save(asset):
    Shared.save(asset, log)


def read_names(markdown):
    """The tunes' names by suffix ("Morning1"), from the table under "## Names". Every tune in TUNES has exactly one."""
    section = re.search(r"^## Names[ \t]*$(.*?)(?=^## |\Z)", markdown, re.MULTILINE | re.DOTALL)
    if not section:
        raise RuntimeError("MusicDesign.md has no section called Names")

    suffixes = [suffix for suffix, _, _ in TUNES]
    names = {}
    for row in re.findall(r"^\|(.*)\|[ \t]*$", section.group(1), re.MULTILINE):
        cells = [cell.strip() for cell in row.split("|")]
        tune = cells[0]
        if tune == "Tune" or set(tune) <= set("-:") or tune in NAMED_ELSEWHERE:
            continue
        suffix = tune.replace(" ", "")
        if suffix not in suffixes:
            raise RuntimeError(f"MusicDesign.md names a tune this script doesn't know: {tune}")
        if suffix in names:
            raise RuntimeError(f"MusicDesign.md names {tune} twice")
        if len(cells) < 2 or not cells[1]:
            raise RuntimeError(f"MusicDesign.md gives {tune} no name")
        names[suffix] = cells[1]

    missing = [suffix for suffix in suffixes if suffix not in names]
    if missing:
        raise RuntimeError("MusicDesign.md has no name for " + ", ".join(missing))
    return names


def set_up_music_class():
    overall = unreal.EditorAssetLibrary.load_asset(MIX_FOLDER + "/SCL_Overall")
    if not isinstance(overall, unreal.SoundClass):
        raise RuntimeError("SCL_Overall is missing or isn't a SoundClass. Run SetUpAudio.py first.")

    name = "SCL_Music"
    path = MIX_FOLDER + "/" + name
    made = not unreal.EditorAssetLibrary.does_asset_exist(path)
    if made:
        music = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, MIX_FOLDER, unreal.SoundClass, unreal.SoundClassFactory())
    else:
        music = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(music, unreal.SoundClass):
        raise RuntimeError("Can't load or create " + path)

    children = list(overall.get_editor_property("child_classes"))
    added = music not in children
    if added:
        overall.modify()
        overall.set_editor_property("child_classes", children + [music])
    if music.get_editor_property("parent_class") != overall:
        raise RuntimeError("SCL_Music's parent must be SCL_Overall")
    if added:
        save(overall)
    if added or made:
        save(music)
    return music


def get_source_file(name):
    source_file = os.path.join(SOURCE_FOLDER, name + ".wav")
    if not os.path.isfile(source_file):
        raise RuntimeError(f"Can't find {source_file}. Run its script in Art/Audio first.")
    return source_file


def read_source_seconds(name):
    with wave.open(get_source_file(name), "rb") as source:
        return source.getnframes() / source.getframerate()


def import_recording(name):
    source_file = get_source_file(name)
    path = MUSIC_FOLDER + "/" + name
    if not unreal.EditorAssetLibrary.does_directory_exist(MUSIC_FOLDER):
        if not unreal.EditorAssetLibrary.make_directory(MUSIC_FOLDER):
            raise RuntimeError("Can't create " + MUSIC_FOLDER)
    task = Shared.create_asset_import_task(source_file, MUSIC_FOLDER, name, save=False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if unreal.EditorAssetLibrary.load_asset(path) not in task.get_objects():
        raise RuntimeError("Importing " + source_file + " didn't give an object at " + path)
    log("imported " + path)


def set_up_recording(name, music):
    path = MUSIC_FOLDER + "/" + name
    imported = os.environ.get("VESTIGE_REIMPORT_AUDIO") == "1" or not unreal.EditorAssetLibrary.does_asset_exist(path)
    if imported:
        import_recording(name)

    recording = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(recording, unreal.SoundWave):
        raise RuntimeError(path + " is not a SoundWave")
    channels = recording.get_editor_property("num_channels")
    seconds = recording.get_editor_property("duration")
    source_seconds = read_source_seconds(name)
    if channels != 2 or not math.isclose(seconds, source_seconds, abs_tol=0.01):
        raise RuntimeError(f"{path} should be {source_seconds:.3f} s of stereo, as its WAV, but has {channels} channel(s) "
                           f"and {seconds:.3f} s. Set VESTIGE_REIMPORT_AUDIO=1 to import it again.")

    settings = (
        ("sound_class_object", music),
        ("looping", False),
        ("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD),
        ("sound_asset_compression_type", unreal.SoundAssetCompressionType.PROJECT_DEFINED),
        ("attenuation_settings", None),
    )
    changes = Shared.set_properties_if_different(recording, settings)
    for setting, value in settings:
        if recording.get_editor_property(setting) != value:
            raise RuntimeError(f"Can't set {path} {setting} to {value}")
    if imported or changes:
        save(recording)
    log(
        f"{name}: SoundWave, {channels} channel(s), {seconds:.3f} s, "
        f"class {music.get_name()}, loading {recording.get_editor_property('loading_behavior')}, "
        f"compression {recording.get_editor_property('sound_asset_compression_type')}, "
        f"looping {recording.get_editor_property('looping')}, "
        f"attenuation {recording.get_editor_property('attenuation_settings')}"
    )
    return recording


def make_tune(asset_name):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.VestigeTuneData)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        asset_name, MUSIC_FOLDER, unreal.VestigeTuneData, factory)


def set_up_tune(suffix, tune_name, recordings):
    asset_name = "DA_Tune_" + suffix
    path = MUSIC_FOLDER + "/" + asset_name
    made = not unreal.EditorAssetLibrary.does_asset_exist(path)
    tune = make_tune(asset_name) if made else unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(tune, unreal.VestigeTuneData):
        raise RuntimeError("Can't load or create " + path)

    changed = list(tune.get_editor_property("recordings")) != recordings
    if changed:
        tune.modify()
        tune.set_editor_property("recordings", recordings)
    current = tune.get_editor_property("name")
    if unreal.TextLibrary.text_is_culture_invariant(current) or unreal.TextLibrary.conv_text_to_string(current) != tune_name:
        tune.modify()
        # Keyed, so the name is gathered for translation. A string set from Python in any other way never is.
        if not unreal.TextLibrary.edit_text_property_source_string(tune, "Name", tune_name):
            raise RuntimeError("Can't set the name of " + path)
        changed = True
    if made or changed:
        save(tune)
    log(f"{asset_name}: \"{tune.get_editor_property('name')}\", {[recording.get_name() for recording in recordings]}")
    return tune


def find_or_place_actor(actor_class):
    """The map's music actor, and whether it was placed now."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    matches = [actor for actor in actors.get_all_level_actors() if isinstance(actor, actor_class)]
    if len(matches) > 1:
        raise RuntimeError(MAP_PATH + " already has multiple VestigeFarmMusic actors")
    if matches:
        return matches[0], False

    farm_music = actors.spawn_actor_from_class(actor_class, unreal.Vector(), unreal.Rotator())
    if farm_music is None:
        raise RuntimeError("Can't place VestigeFarmMusic in " + MAP_PATH)
    farm_music.set_actor_label("Farm Music")
    log("placed Farm Music in " + MAP_PATH)
    return farm_music, True


def set_up_farm_actor(actor_class, tune_sets):
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        raise RuntimeError("Can't load " + MAP_PATH)
    farm_music, changed = find_or_place_actor(actor_class)
    for set_name, tunes in tune_sets.items():
        if list(farm_music.get_editor_property(set_name)) != tunes:
            farm_music.modify()
            farm_music.set_editor_property(set_name, tunes)
            changed = True
        if list(farm_music.get_editor_property(set_name)) != tunes:
            raise RuntimeError("Can't assign Farm Music " + set_name)
        log(f"Farm Music {set_name}: {[tune.get_name() for tune in tunes]}")
    if changed:
        if not unreal.EditorLoadingAndSavingUtils.save_current_level():
            raise RuntimeError("Can't save " + MAP_PATH)
        log("saved " + MAP_PATH)


def main():
    actor_class = unreal.VestigeFarmMusic
    with open(NAMES_FILE, encoding="utf-8") as design:
        tune_names = read_names(design.read())

    music = set_up_music_class()
    tune_sets = {}
    for suffix, set_name, recording_names in TUNES:
        recordings = [set_up_recording(name, music) for name in recording_names]
        tune_sets.setdefault(set_name, []).append(set_up_tune(suffix, tune_names[suffix], recordings))
    set_up_farm_actor(actor_class, tune_sets)
    log("done")


if __name__ == "__main__":
    main()
