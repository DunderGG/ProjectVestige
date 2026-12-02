# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import the first Farm morning music cue and place its native actor in L_Farm.

Run Art/Audio/make_farm_morning_music.py to regenerate the source WAV.
With the editor closed and VestigeEditor built, run from the project directory in cmd.exe:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpFarmMusic.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Set VESTIGE_REIMPORT_AUDIO=1 to reimport the source WAV.
"""

import math
import os

import unreal


AUDIO_FOLDER = "/Game/Vestige/Audio"
MIX_FOLDER = AUDIO_FOLDER + "/Mix"
MUSIC_FOLDER = AUDIO_FOLDER + "/Music"
MAP_PATH = "/Game/Maps/L_Farm"
WAVE_NAME = "S_Music_FarmMorning"
SOURCE_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", WAVE_NAME + ".wav")


def log(message):
    unreal.log("SetUpFarmMusic: " + message)


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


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


def set_up_wave(music):
    path = MUSIC_FOLDER + "/" + WAVE_NAME
    if os.environ.get("VESTIGE_REIMPORT_AUDIO") == "1" or not unreal.EditorAssetLibrary.does_asset_exist(path):
        if not os.path.isfile(SOURCE_FILE):
            raise RuntimeError(f"Can't find {SOURCE_FILE}. Run Art/Audio/make_farm_morning_music.py first.")
        if not unreal.EditorAssetLibrary.does_directory_exist(MUSIC_FOLDER):
            if not unreal.EditorAssetLibrary.make_directory(MUSIC_FOLDER):
                raise RuntimeError("Can't create " + MUSIC_FOLDER)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", SOURCE_FILE)
        task.set_editor_property("destination_path", MUSIC_FOLDER)
        task.set_editor_property("destination_name", WAVE_NAME)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("replace_existing_settings", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        wave = unreal.EditorAssetLibrary.load_asset(path)
        if wave not in task.get_objects():
            raise RuntimeError("Importing " + SOURCE_FILE + " didn't give an object at " + path)
        imported = True
        log("imported " + path)
    else:
        wave = unreal.EditorAssetLibrary.load_asset(path)
        imported = False

    if not isinstance(wave, unreal.SoundWave):
        raise RuntimeError(path + " is not a SoundWave")
    channels = wave.get_editor_property("num_channels")
    seconds = wave.get_editor_property("duration")
    if channels != 2 or not math.isclose(seconds, 35.0, abs_tol=0.01):
        raise RuntimeError(f"Expected a 35-second stereo cue, got {channels} channel(s) and {seconds:.3f} s")

    settings = (
        ("sound_class_object", music),
        ("looping", False),
        ("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD),
        ("sound_asset_compression_type", unreal.SoundAssetCompressionType.PROJECT_DEFINED),
        ("attenuation_settings", None),
    )
    changes = [(name, value) for name, value in settings if wave.get_editor_property(name) != value]
    if changes:
        wave.modify()
        for name, value in changes:
            wave.set_editor_property(name, value)
    for name, value in settings:
        if wave.get_editor_property(name) != value:
            raise RuntimeError(f"Can't set {path} {name} to {value}")
    if imported or changes:
        save(wave)
    log(
        f"{WAVE_NAME}: SoundWave, {channels} channel(s), {seconds:.3f} s, "
        f"class {music.get_name()}, loading {wave.get_editor_property('loading_behavior')}, "
        f"compression {wave.get_editor_property('sound_asset_compression_type')}, "
        f"looping {wave.get_editor_property('looping')}, "
        f"attenuation {wave.get_editor_property('attenuation_settings')}"
    )
    return wave


def set_up_farm_actor(actor_class, wave):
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

    changed = farm_music.get_editor_property("morning_music") != wave
    if changed:
        farm_music.modify()
        farm_music.set_editor_property("morning_music", wave)
    if farm_music.get_editor_property("morning_music") != wave:
        raise RuntimeError("Can't assign Farm Music morning_music")
    if placed or changed:
        if not unreal.EditorLoadingAndSavingUtils.save_current_level():
            raise RuntimeError("Can't save " + MAP_PATH)
        log("saved " + MAP_PATH)
    log(f"Farm Music morning_music: {wave.get_path_name()}")


def main():
    actor_class = unreal.VestigeFarmMusic
    music = set_up_music_class()
    wave = set_up_wave(music)
    set_up_farm_actor(actor_class, wave)
    log("done")


if __name__ == "__main__":
    main()
