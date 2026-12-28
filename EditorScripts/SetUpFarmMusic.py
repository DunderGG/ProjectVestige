# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import the recordings of the farm's tunes and place the native music actor in L_Farm.

The scripts Art/Audio/make_farm_*_music.py regenerate the source WAVs in Art/Export.
With the editor closed and VestigeEditor built, run from the project directory in cmd.exe:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpFarmMusic.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Set VESTIGE_REIMPORT_AUDIO=1 to reimport every source WAV. Safe to run again: it saves only what changed.
"""

import math
import os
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

# Each tune and its recordings. The first tune has one; the others have two, by different instruments.
TUNES = (
    ("Morning1", ("S_Music_FarmMorning",)),
    ("Morning2", ("S_Music_FarmMorning2_A", "S_Music_FarmMorning2_B")),
    ("Morning3", ("S_Music_FarmMorning3_A", "S_Music_FarmMorning3_B")),
    ("Day1", ("S_Music_FarmDay1_A", "S_Music_FarmDay1_B")),
    ("Day2", ("S_Music_FarmDay2_A", "S_Music_FarmDay2_B")),
    ("Evening1", ("S_Music_FarmEvening1_A", "S_Music_FarmEvening1_B")),
    ("Evening2", ("S_Music_FarmEvening2_A", "S_Music_FarmEvening2_B")),
)


def log(message):
    Shared.log("SetUpFarmMusic", message)


def save(asset):
    Shared.save(asset, log)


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


def set_up_farm_actor(actor_class, recording):
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        raise RuntimeError("Can't load " + MAP_PATH)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    matches = [actor for actor in actors.get_all_level_actors() if isinstance(actor, actor_class)]
    if len(matches) > 1:
        raise RuntimeError(MAP_PATH + " already has multiple VestigeFarmMusic actors")

    placed = not matches
    if placed:
        farm_music = actors.spawn_actor_from_class(actor_class, unreal.Vector(), unreal.Rotator())
        if farm_music is None:
            raise RuntimeError("Can't place VestigeFarmMusic in " + MAP_PATH)
        farm_music.set_actor_label("Farm Music")
        log("placed Farm Music in " + MAP_PATH)
    else:
        farm_music = matches[0]

    changed = farm_music.get_editor_property("morning_music") != recording
    if changed:
        farm_music.modify()
        farm_music.set_editor_property("morning_music", recording)
    if farm_music.get_editor_property("morning_music") != recording:
        raise RuntimeError("Can't assign Farm Music morning_music")
    if placed or changed:
        if not unreal.EditorLoadingAndSavingUtils.save_current_level():
            raise RuntimeError("Can't save " + MAP_PATH)
        log("saved " + MAP_PATH)
    log(f"Farm Music morning_music: {recording.get_path_name()}")


def main():
    actor_class = unreal.VestigeFarmMusic
    music = set_up_music_class()
    recordings = {suffix: [set_up_recording(name, music) for name in names] for suffix, names in TUNES}
    set_up_farm_actor(actor_class, recordings["Morning1"][0])
    log("done")


if __name__ == "__main__":
    main()
