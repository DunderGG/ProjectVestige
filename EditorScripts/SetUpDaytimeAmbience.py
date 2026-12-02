# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import approved farm ambience WAVs and configure the native actor in L_Farm.

Use Art/Audio/prepare_daytime_ambience.py or Art/Audio/prepare_owl_ambience.py to regenerate exports.
With the editor closed and VestigeEditor built, run from the project directory in cmd.exe:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpDaytimeAmbience.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Set VESTIGE_AMBIENCE_IMPORT_ONLY=1 to create the sound assets without opening the map.
Set VESTIGE_OWL_ONLY=1 to import the five owl WAVs and update the existing actor's owl pool.
Set VESTIGE_REIMPORT_AUDIO=1 to reimport the selected WAVs.
"""

import os

import unreal


AUDIO_FOLDER = "/Game/Vestige/Audio"
MIX_FOLDER = AUDIO_FOLDER + "/Mix"
AMBIENCE_FOLDER = AUDIO_FOLDER + "/Ambience"
EXPORT_FOLDER = os.path.join(unreal.Paths.project_dir(), "Art", "Export")
MAP_PATH = "/Game/Maps/L_Farm"
WIND_NAMES = tuple(f"S_Ambience_Wind_{index:02d}" for index in range(1, 4))
ROBIN_NAMES = tuple(f"S_Ambience_Robin_{index:02d}" for index in range(1, 8))
OWL_NAMES = tuple(f"S_Ambience_Owl_{index:02d}" for index in range(1, 6))
REIMPORT = os.environ.get("VESTIGE_REIMPORT_AUDIO") == "1"
IMPORT_ONLY = os.environ.get("VESTIGE_AMBIENCE_IMPORT_ONLY") == "1"
OWL_ONLY = os.environ.get("VESTIGE_OWL_ONLY") == "1"


def log(message):
    unreal.log("SetUpDaytimeAmbience: " + message)


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


def set_up_ambience_class():
    overall = unreal.EditorAssetLibrary.load_asset(MIX_FOLDER + "/SCL_Overall")
    if not isinstance(overall, unreal.SoundClass):
        raise RuntimeError("SCL_Overall is missing or isn't a SoundClass. Run SetUpAudio.py first.")

    name = "SCL_Ambience"
    path = MIX_FOLDER + "/" + name
    made = not unreal.EditorAssetLibrary.does_asset_exist(path)
    if made:
        ambience = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, MIX_FOLDER, unreal.SoundClass, unreal.SoundClassFactory())
    else:
        ambience = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(ambience, unreal.SoundClass):
        raise RuntimeError("Can't load or create " + path)

    children = list(overall.get_editor_property("child_classes"))
    added = ambience not in children
    if added:
        overall.modify()
        overall.set_editor_property("child_classes", children + [ambience])
    if ambience.get_editor_property("parent_class") != overall:
        raise RuntimeError("SCL_Ambience's parent must be SCL_Overall")
    if added:
        save(overall)
    if added or made:
        save(ambience)
    return ambience


def import_wave(name, ambience):
    path = AMBIENCE_FOLDER + "/" + name
    if REIMPORT or not unreal.EditorAssetLibrary.does_asset_exist(path):
        source_file = os.path.join(EXPORT_FOLDER, name + ".wav")
        if not os.path.isfile(source_file):
            prepare_script = "prepare_owl_ambience.py" if OWL_ONLY else "prepare_daytime_ambience.py"
            raise RuntimeError(f"Can't find {source_file}. Run Art/Audio/{prepare_script} first.")
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source_file)
        task.set_editor_property("destination_path", AMBIENCE_FOLDER)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("replace_existing_settings", True)
        task.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        wave = unreal.EditorAssetLibrary.load_asset(path)
        if wave not in task.get_objects():
            raise RuntimeError("Importing " + source_file + " didn't give an object at " + path)
        log("imported " + path)
    else:
        wave = unreal.EditorAssetLibrary.load_asset(path)

    if not isinstance(wave, unreal.SoundWave):
        raise RuntimeError(path + " is not a SoundWave")
    settings = (
        ("sound_class_object", ambience),
        ("looping", False),
        ("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD),
        ("sound_asset_compression_type", unreal.SoundAssetCompressionType.PROJECT_DEFINED),
        ("attenuation_settings", None),
    )
    changes = [(property_name, value) for property_name, value in settings
               if wave.get_editor_property(property_name) != value]
    if changes:
        wave.modify()
        for property_name, value in changes:
            wave.set_editor_property(property_name, value)
        save(wave)
    log(
        f"{name}: {wave.get_editor_property('num_channels')} channel(s), "
        f"{wave.get_editor_property('duration'):.3f} s, "
        f"class {wave.get_editor_property('sound_class_object').get_name()}, "
        f"loading {wave.get_editor_property('loading_behavior')}, "
        f"compression {wave.get_editor_property('sound_asset_compression_type')}, "
        f"looping {wave.get_editor_property('looping')}, "
        f"attenuation {wave.get_editor_property('attenuation_settings')}"
    )
    return wave


def set_up_farm_actor(pools):
    actor_class = unreal.VestigeFarmAmbience
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        raise RuntimeError("Can't load " + MAP_PATH)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    matches = [actor for actor in actors.get_all_level_actors() if isinstance(actor, actor_class)]
    if len(matches) > 1:
        raise RuntimeError(MAP_PATH + " already has multiple VestigeFarmAmbience actors")

    placed = not matches
    if placed:
        if OWL_ONLY:
            raise RuntimeError("Run the daytime setup to place VestigeFarmAmbience in " + MAP_PATH)
        farm_ambience = actors.spawn_actor_from_class(actor_class, unreal.Vector(), unreal.Rotator())
        if farm_ambience is None:
            raise RuntimeError("Can't place VestigeFarmAmbience in " + MAP_PATH)
        farm_ambience.set_actor_label("Farm Ambience")
        log("placed Farm Ambience in " + MAP_PATH)
    else:
        farm_ambience = matches[0]

    changes = [(property_name, sounds) for property_name, sounds in pools
               if list(farm_ambience.get_editor_property(property_name)) != sounds]
    if changes:
        farm_ambience.modify()
        for property_name, sounds in changes:
            farm_ambience.set_editor_property(property_name, sounds)
    for property_name, sounds in pools:
        if list(farm_ambience.get_editor_property(property_name)) != sounds:
            raise RuntimeError("Can't set Farm Ambience " + property_name)

    if placed or changes:
        if not unreal.EditorLoadingAndSavingUtils.save_current_level():
            raise RuntimeError("Can't save " + MAP_PATH)
        log("saved " + MAP_PATH)
    for property_name, sounds in pools:
        log(f"Farm Ambience {property_name}: {len(sounds)} waves")


def main():
    ambience = set_up_ambience_class()
    if not unreal.EditorAssetLibrary.does_directory_exist(AMBIENCE_FOLDER):
        if not unreal.EditorAssetLibrary.make_directory(AMBIENCE_FOLDER):
            raise RuntimeError("Can't create " + AMBIENCE_FOLDER)
    definitions = (("owl_sounds", OWL_NAMES),) if OWL_ONLY else (
        ("wind_sounds", WIND_NAMES),
        ("bird_sounds", ROBIN_NAMES),
    )
    pools = [(property_name, [import_wave(name, ambience) for name in names])
             for property_name, names in definitions]
    if not IMPORT_ONLY:
        set_up_farm_actor(pools)
    log("done")


if __name__ == "__main__":
    main()
