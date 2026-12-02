# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up a character's voice clips (Docs/Systems/28-Voice.md), headless, with the editor closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpVoices.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Set VESTIGE_VOICE_CHARACTER to set up another character than Hob. Run EditorScripts/SetUpAudio.py once before (it makes
SCL_Overall) and Art/Audio/prepare_voice_lines.py (it writes the clips this script imports). Inputs: the line sheet
Docs/Spoilers/Voice/<Character>-Lines.json (each line's ST_Dialogue key, the text the clip was made from and the take) and
the clips Art/Export/Voices/<Character>/S_Voice_<Character>_<rest of the key>.wav. It makes or updates, and saves:

1. SCL_Voice (/Game/Vestige/Audio/Mix), a child of SCL_Overall, made if missing; its parent is checked after setting.
2. ATT_Voice (/Game/Vestige/Audio/Mix): a sphere, linear falloff, 500 cm inner radius, 3,000 cm falloff distance.
3. Each clip as a SoundWave in /Game/Vestige/Audio/Voices/<Character>: imported if missing, or again when its WAV's length
   differs from the wave's or VESTIGE_REIMPORT_VOICES is 1; checked to be mono; sound class SCL_Voice, attenuation
   ATT_Voice, no concurrency, Retain On Load, not looping, no engine subtitles. The codec stays the project's.
4. DA_Voice_<Character> (/Game/Vestige/Audio/Voices): content ID Base.<Character>, priority 0, one row per line of the sheet
   in its order: Text linked to the ST_Dialogue entry (TextFromStringTable), Sound, RecordedText. It refuses a key ST_Dialogue
   doesn't have, and a sheet text that differs from the table's current source string (a rewritten line needs a new clip).

It changes nothing else. A rerun writes only what differs. Every line it prints starts with "SetUpVoices:".
"""

import json
import os
import wave as wave_file

import unreal

CHARACTER = os.environ.get("VESTIGE_VOICE_CHARACTER", "Hob")
TABLE_ID = "/Game/Vestige/Dialogue/ST_Dialogue.ST_Dialogue"
MIX_FOLDER = "/Game/Vestige/Audio/Mix"
VOICES_FOLDER = "/Game/Vestige/Audio/Voices"
CLIP_FOLDER = VOICES_FOLDER + "/" + CHARACTER
OVERALL_PATH = MIX_FOLDER + "/SCL_Overall"
VOICE_CLASS_NAME = "SCL_Voice"
ATTENUATION_NAME = "ATT_Voice"
ATTENUATION_INNER_RADIUS = 500.0
ATTENUATION_FALLOFF_DISTANCE = 3000.0
VOICE_SET_NAME = "DA_Voice_" + CHARACTER
CONTENT_ID = "Base." + CHARACTER
PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SHEET_FILE = os.path.join(PROJECT_DIR, "Docs", "Spoilers", "Voice", CHARACTER + "-Lines.json")
EXPORT_FOLDER = os.path.join(PROJECT_DIR, "Art", "Export", "Voices", CHARACTER)
REIMPORT = os.environ.get("VESTIGE_REIMPORT_VOICES") == "1"
DURATION_TOLERANCE_SECONDS = 0.001


def log(message):
    unreal.log("SetUpVoices: " + message)


def fail(message):
    unreal.log_error("SetUpVoices: " + message)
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


def make_directory(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def find_or_create(name, folder, asset_class, factory):
    """Returns the asset and whether it was just made."""
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return load(path), False
    make_directory(folder)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory)
    if asset is None:
        fail("Can't create " + path)
    log("created " + path)
    return asset, True


def set_if_different(target, name, value):
    """Sets one property and returns whether it changed."""
    if target.get_editor_property(name) == value:
        return False
    target.set_editor_property(name, value)
    return True


def path_of(asset):
    return asset.get_path_name() if asset is not None else "None"


# Mix ------------------------------------------------------------------------------------------------------------------

def set_up_voice_class():
    if not unreal.EditorAssetLibrary.does_asset_exist(OVERALL_PATH):
        fail("SCL_Overall is missing; run EditorScripts/SetUpAudio.py first")
    overall = load(OVERALL_PATH)
    voice, made = find_or_create(VOICE_CLASS_NAME, MIX_FOLDER, unreal.SoundClass, unreal.SoundClassFactory())
    children = list(overall.get_editor_property("child_classes"))
    added = voice not in children
    if added:
        overall.modify()
        overall.set_editor_property("child_classes", children + [voice])
        log("made " + VOICE_CLASS_NAME + " a child of SCL_Overall")
    # ParentClass isn't editable: the parent's PostEditChangeProperty sets it, and nothing repairs a mismatch on load.
    if voice.get_editor_property("parent_class") != overall:
        fail(VOICE_CLASS_NAME + "'s parent class isn't SCL_Overall after setting Overall's child classes")
    if made or added:
        save(overall)
        save(voice)
    else:
        log(VOICE_CLASS_NAME + " is already a child of SCL_Overall")
    log("fact: {0} parent {1}".format(VOICE_CLASS_NAME, path_of(voice.get_editor_property("parent_class"))))
    return voice


def set_up_attenuation():
    attenuation, made = find_or_create(ATTENUATION_NAME, MIX_FOLDER, unreal.SoundAttenuation,
                                       unreal.SoundAttenuationFactory())
    settings = attenuation.get_editor_property("attenuation")
    changed = set_if_different(settings, "attenuate", True)
    changed = set_if_different(settings, "attenuation_shape", unreal.AttenuationShape.SPHERE) or changed
    changed = set_if_different(settings, "distance_algorithm", unreal.AttenuationDistanceModel.LINEAR) or changed
    extents = settings.get_editor_property("attenuation_shape_extents")
    if extents.x != ATTENUATION_INNER_RADIUS:
        settings.set_editor_property("attenuation_shape_extents",
                                     unreal.Vector(ATTENUATION_INNER_RADIUS, extents.y, extents.z))
        changed = True
    changed = set_if_different(settings, "falloff_distance", ATTENUATION_FALLOFF_DISTANCE) or changed
    if made or changed:
        attenuation.modify()
        attenuation.set_editor_property("attenuation", settings)
        save(attenuation)
    else:
        log(ATTENUATION_NAME + " already has its values")
    log("fact: {0} attenuate {1}, shape {2}, algorithm {3}, inner radius {4} cm, falloff {5} cm".format(
        ATTENUATION_NAME, settings.get_editor_property("attenuate"), settings.get_editor_property("attenuation_shape"),
        settings.get_editor_property("distance_algorithm"),
        settings.get_editor_property("attenuation_shape_extents").x, settings.get_editor_property("falloff_distance")))
    return attenuation


# Waves ----------------------------------------------------------------------------------------------------------------

def clip_name(key):
    return "S_Voice_" + CHARACTER + "_" + key[len(CHARACTER) + 1:].replace(".", "_")


def wav_seconds(source_file):
    with wave_file.open(source_file, "rb") as stream:
        if stream.getnchannels() != 1:
            fail(source_file + " isn't mono")
        return stream.getnframes() / float(stream.getframerate())


def import_wave(name):
    path = CLIP_FOLDER + "/" + name
    source_file = os.path.join(EXPORT_FOLDER, name + ".wav")
    if not os.path.isfile(source_file):
        fail("Can't find " + source_file + "; run Art/Audio/prepare_voice_lines.py first")
    exists = unreal.EditorAssetLibrary.does_asset_exist(path)
    if exists and not REIMPORT:
        wave = load(path)
        if abs(wave.get_editor_property("duration") - wav_seconds(source_file)) <= DURATION_TOLERANCE_SECONDS:
            return wave
        log(name + "'s WAV changed length; importing it again")
    make_directory(CLIP_FOLDER)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source_file)
    task.set_editor_property("destination_path", CLIP_FOLDER)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = unreal.EditorAssetLibrary.load_asset(path)
    if wave is None or not isinstance(wave, unreal.SoundWave):
        fail("Importing " + source_file + " didn't give a SoundWave at " + path)
    if wave.get_editor_property("num_channels") != 1:
        fail(path + " isn't mono")
    log("imported " + path)
    return wave


def set_up_wave(name, voice_class, attenuation):
    wave = import_wave(name)
    changed = set_if_different(wave, "sound_class_object", voice_class)
    changed = set_if_different(wave, "attenuation_settings", attenuation) or changed
    changed = set_if_different(wave, "loading_behavior", unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD) or changed
    changed = set_if_different(wave, "looping", False) or changed
    if wave.get_editor_property("concurrency_set"):
        wave.set_editor_property("concurrency_set", [])
        changed = True
    if wave.get_editor_property("subtitles"):
        wave.set_editor_property("subtitles", [])
        changed = True
    if changed:
        wave.modify()
        save(wave)
    else:
        log(name + " already has its settings")
    log("fact: {0} {1}, {2} channel(s), {3:.3f} s, looping {4}, class {5}, attenuation {6}, concurrency {7}, "
        "loading {8}, subtitles {9}, compression {10}".format(
            name, wave.get_class().get_name(), wave.get_editor_property("num_channels"),
            wave.get_editor_property("duration"), wave.get_editor_property("looping"),
            wave.get_editor_property("sound_class_object").get_name(),
            wave.get_editor_property("attenuation_settings").get_name(),
            len(wave.get_editor_property("concurrency_set")), wave.get_editor_property("loading_behavior"),
            len(wave.get_editor_property("subtitles")), wave.get_editor_property("sound_asset_compression_type")))
    return wave


# Voice set ------------------------------------------------------------------------------------------------------------

def read_sheet():
    if not os.path.isfile(SHEET_FILE):
        fail("Can't find " + SHEET_FILE)
    with open(SHEET_FILE, encoding="utf-8") as stream:
        sheet = json.load(stream)
    if sheet.get("profile") != CHARACTER or not sheet.get("lines"):
        fail(SHEET_FILE + " must be " + CHARACTER + "'s and name at least one line")
    keys = [line["id"] for line in sheet["lines"]]
    if len(set(keys)) != len(keys):
        fail(SHEET_FILE + " names a key twice")
    return sheet["lines"]


def check_line(line):
    """Refuses a key ST_Dialogue lacks and a sheet text that isn't the table's current text."""
    key = line["id"]
    if not unreal.StringTableLibrary.is_registered_table_entry(TABLE_ID, key):
        fail("ST_Dialogue has no key " + key)
    current = unreal.StringTableLibrary.get_table_entry_source_string(TABLE_ID, key)
    if current != line["text"]:
        fail("{0}: the clip says \"{1}\" but ST_Dialogue now says \"{2}\"; make a new clip".format(key, line["text"], current))


def table_and_key(text):
    """The string table and key a text is linked to, or ("", "")."""
    result = unreal.TextLibrary.string_table_id_and_key_from_text(text)
    if not result:
        return "", ""
    if isinstance(result, tuple) and len(result) == 3:
        return (str(result[1]), str(result[2])) if result[0] else ("", "")
    return str(result[0]), str(result[1])


def describe_row(row):
    sound = row.get_editor_property("sound")
    return (table_and_key(row.get_editor_property("text")), path_of(sound),
            row.get_editor_property("recorded_text"))


def make_row(line, wave):
    row = unreal.VestigeVoiceLine()
    row.set_editor_property("text", unreal.TextLibrary.text_from_string_table(TABLE_ID, line["id"]))
    row.set_editor_property("sound", wave)
    row.set_editor_property("recorded_text", line["text"])
    if table_and_key(row.get_editor_property("text")) != (TABLE_ID, line["id"]):
        fail("The row for " + line["id"] + " isn't linked to its ST_Dialogue entry")
    return row


def set_up_voice_set(rows):
    voice_set, made = find_or_create(VOICE_SET_NAME, VOICES_FOLDER, unreal.VestigeVoiceData, unreal.DataAssetFactory())
    current = [describe_row(row) for row in voice_set.get_editor_property("voices")]
    wanted = [describe_row(row) for row in rows]
    changed = made
    changed = set_if_different(voice_set, "content_id", CONTENT_ID) or changed
    changed = set_if_different(voice_set, "priority", 0) or changed
    if current != wanted:
        voice_set.set_editor_property("voices", rows)
        changed = True
    if changed:
        # Saved after every change, so the asset's bundle tags list the clips (02-Content.md, AssetBundles pitfall).
        voice_set.modify()
        save(voice_set)
    else:
        log(VOICE_SET_NAME + " already has its rows")
    log("fact: {0} class {1}, content ID {2}, primary asset ID {3}, priority {4}, {5} rows".format(
        VOICE_SET_NAME, voice_set.get_class().get_name(), voice_set.get_editor_property("content_id"),
        unreal.SystemLibrary.get_primary_asset_id_from_object(voice_set).export_text(), voice_set.get_editor_property("priority"), len(voice_set.get_editor_property("voices"))))
    for (table, key), sound, recorded in (describe_row(row) for row in voice_set.get_editor_property("voices")):
        log("fact: row {0}:{1} -> {2}, recorded \"{3}\"".format(table, key, sound, recorded))
    return voice_set


def main():
    if not unreal.EditorAssetLibrary.does_asset_exist(TABLE_ID.split(".")[0]):
        fail("ST_Dialogue is missing")
    # A text links to a table that is loaded: a table nothing has loaded yet answers with a missing entry.
    load(TABLE_ID.split(".")[0])
    lines = read_sheet()
    for line in lines:
        check_line(line)
    voice_class = set_up_voice_class()
    attenuation = set_up_attenuation()
    rows = [make_row(line, set_up_wave(clip_name(line["id"]), voice_class, attenuation)) for line in lines]
    set_up_voice_set(rows)
    log("done")


if __name__ == "__main__":
    main()
