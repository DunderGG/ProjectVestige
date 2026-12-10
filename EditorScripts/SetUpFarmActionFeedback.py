# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Set up the farm action feedback: the sounds (Docs/Systems/14-Audio.md, farm actions) and the particle bursts
(Docs/Systems/15-EffectsAndFeedback.md, *The effects*), headless, with the editor closed and VestigeEditor built (the
bursts are made by its UVestigeBurstEffectsLibrary, which Python can't replace: it reaches nothing inside a Niagara
system). From the project folder in PowerShell:

    $Project = (Resolve-Path "Vestige.uproject").Path
    $Script = (Resolve-Path "EditorScripts/SetUpFarmActionFeedback.py").Path
    & "<UE 5.8>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $Project -run=pythonscript "-script=`"$Script`"" `
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Set VESTIGE_REBUILD_BURSTS=1 to rebuild every burst system even when its values didn't change: after an engine update,
or when the library's build changed. A hand edit to a burst system in the editor survives until the next rebuild and is
then lost: change the table (BURSTS below) instead. After a change to the library or an engine update, run
EditorScripts/Tests/editor_burst_effects.py too (its docstring has the command): the script itself checks only that each
burst system plays once, before it saves one.

Run EditorScripts/SetUpAudio.py first (it makes SCL_Effects) and Art/Audio/prepare_farm_recordings.py, so the ten
Art/Export/S_Farm_*.wav files exist.

1. SCON_FarmActions (Max Count 2, stop oldest) and ATT_FarmActions (sphere, linear, 500 cm inner radius, 1,000 cm
   falloff) in /Game/Vestige/Audio/Mix: made if missing, their values set.
2. The ten farm action waves in /Game/Vestige/Audio/Farming: imported if missing (or again when
   VESTIGE_REIMPORT_AUDIO is 1), sound class SCL_Effects, Retain On Load, not looping.
3. MSS_Farm_Till and MSS_Farm_Water, MetaSound sources in the same folder, built with the MetaSound builder: a
   WaveAsset array graph input "Sounds" holding the takes, a Random Get (WaveAsset:Array) node (No Repeats 1, Seed -1,
   Enable Shared State on, the default Shared State Behavior) triggered by On Play, and a mono Wave Player that plays the
   pick once and finishes the source. The take list can be updated in place.
4. MSS_Farm_ClearWithered, a MetaSound source in the same folder: a WaveAsset graph input "Sound" holding
   S_Farm_Harvest, a mono Wave Player (Pitch Shift -4 semitones) triggered by On Play, and a One-Pole Low Pass Filter
   (Cutoff Frequency 2,000 Hz) between the player and the output; the player's On Finished finishes the source. The
   harvest, duller and slower, with no second layer: none of the CC0 sources in Art/Audio/Sources is a dry rustle. A
   legacy graph can update the wave in place. A fresh graph also exposes pitch and cutoff as inputs.
5. MSS_Farm_Plant randomly picks one of the four till takes without immediate repeats. The picked index supplies
   the start time, pitch shift and gain for its filtered soil tail. Graph inputs are updated in place.
6. MSS_Farm_Till, MSS_Farm_Plant, MSS_Farm_Water, S_Farm_Harvest and MSS_Farm_ClearWithered: sound class SCL_Effects, concurrency
   SCON_FarmActions, attenuation ATT_FarmActions.
7. M_Particle_FarmBit (masked, lit, two-sided, its normal world up) and M_Particle_FarmDust (translucent,
   Volumetric NonDirectional lighting) in /Game/Vestige/Effects/FarmActions: sprite materials that take their colour from the particle and shape the sprite
   as a soft disc, both Used with Niagara Sprites. Their graphs are rebuilt only when MATERIAL_VERSION changes.
8. NET_FarmAction, the Niagara effect type of every burst (cull beyond 20 m, at most 8 alive, checked at spawn only, spawn
   count halved at Low), and NS_Farm_Till, NS_Farm_Plant, NS_Farm_Water, NS_Farm_Harvest and NS_Farm_ClearWithered, one
   emitter per row of BURSTS (the till and the plant have two), made by UVestigeBurstEffectsLibrary. A system whose rows didn't change
   isn't touched or saved. A library function that fails returns None to Python and logs under LogVestigeEditor: the
   script stops there and saves nothing more.
9. GCN_Farm_Till, GCN_Farm_Plant, GCN_Farm_Water, GCN_Farm_Harvest and GCN_Farm_ClearWithered in /Game/Vestige/Abilities: Blueprints
   of the engine's GameplayCueNotify_Burst, each with its GameplayCue.Farm.* tag, one Burst Sound, its action's sound, and one
   Burst Particles entry, its action's system, with the default spawn condition and placement (always, at the cue's location, not
   attached).

Existing MetaSound structures are checked before any asset is changed. For a structural change, deliberately delete the
named MetaSound in the editor and rerun with the editor closed. The script recreates the source and restores its farm
cue reference. A rerun only saves what differs. Every line it
prints starts with "SetUpFarmActionFeedback:"; the lines starting "SetUpFarmActionFeedback: fact:" are what Unreal made.
"""

import json
import os
import re
import sys
from collections import Counter, namedtuple
from functools import cache

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared  # noqa: E402

MIX_FOLDER = "/Game/Vestige/Audio/Mix"
FARMING_FOLDER = "/Game/Vestige/Audio/Farming"
ABILITIES_FOLDER = "/Game/Vestige/Abilities"
EFFECTS_CLASS = MIX_FOLDER + "/SCL_Effects"
CONCURRENCY_NAME = "SCON_FarmActions"
ATTENUATION_NAME = "ATT_FarmActions"
CONCURRENCY_MAX_COUNT = 2
ATTENUATION_INNER_RADIUS = 500.0
ATTENUATION_FALLOFF_DISTANCE = 1000.0
EXPORT_FOLDER = os.path.join(unreal.Paths.project_dir(), "Art", "Export")
TILL_TAKES = ["S_Farm_Till_0{0}".format(take) for take in range(1, 5)]
WATER_TAKES = ["S_Farm_Water_0{0}".format(take) for take in range(1, 6)]
HARVEST_WAVE = "S_Farm_Harvest"
TILL_METASOUND = "MSS_Farm_Till"
PLANT_METASOUND = "MSS_Farm_Plant"
WATER_METASOUND = "MSS_Farm_Water"
METASOUND_AUTHOR = "Project Vestige"
SOUNDS_INPUT = "Sounds"
WAVE_ARRAY_TYPE = "WaveAsset:Array"
RANDOM_GET_CLASS = ("Array", "Random Get", WAVE_ARRAY_TYPE)
WAVE_PLAYER_CLASS = ("UE", "Wave Player", "Mono")
RANDOM_NO_REPEATS = 1
RANDOM_SEED = -1
CLEAR_METASOUND = "MSS_Farm_ClearWithered"
SOUND_INPUT = "Sound"
WAVE_TYPE = "WaveAsset"
LOW_PASS_CLASS = ("UE", "One-Pole Low Pass Filter", "Audio")
MULTIPLY_CLASS = ("UE", "Multiply", "Audio by Float")
# Each row follows TILL_TAKES: start seconds, pitch shift in semitones, gain in dB. The start times are seconds into
# the takes Art/Audio/prepare_farm_recordings.py cuts (TILL_REGIONS): moving a region's start moves these by as much,
# so planting keeps playing the same stretch of soil.
PLANT_TUNING = (
    (0.047, 24.0, 11.0),
    (0.354, 0.0, 10.0),
    (0.389, 0.0, 10.0),
    (0.334, 0.0, 10.0),
)
PLANT_CUTOFF_HZ = 2200.0
PLANT_START_TIMES = "Start Times"
PLANT_PITCH_SHIFTS = "Pitch Shifts"
PLANT_GAINS = "Linear Gains"
PLANT_CUTOFF = "Cutoff Frequency"
TIME_ARRAY_TYPE = "Time:Array"
FLOAT_ARRAY_TYPE = "Float:Array"
# The harvest take, duller and slower: 4 semitones down (about 0.50 s instead of 0.40 s) and one 6 dB per octave pole
# at 2 kHz. An offline copy of that put the spectral centroid at about 1.1 kHz instead of 2.3 kHz and the RMS about
# 2 dB under the harvest; a second pole or a lower cutoff left most of the energy under 500 Hz, which small speakers
# play poorly.
CLEAR_PITCH_SHIFT_SEMITONES = -4.0
CLEAR_CUTOFF_HZ = 2000.0
CLEAR_PITCH = "Pitch Shift"
CLEAR_CUTOFF = "Cutoff Frequency"
LITERALS = unreal.MetasoundFrontendLiteralBlueprintAccess
EFFECTS_FOLDER = "/Game/Vestige/Effects/FarmActions"
EFFECT_TYPE_NAME = "NET_FarmAction"
BIT_MATERIAL = "M_Particle_FarmBit"
DUST_MATERIAL = "M_Particle_FarmDust"
# Raised when the material graphs below change, so the saved materials are rebuilt (kept in the Desc of the graph's Particle Color node).
MATERIAL_VERSION = "SetUpFarmActionFeedback materials 2"
# The effect type: cull beyond 20 m, at most 8 bursts alive (a ninth isn't spawned), spawn counts halved at Low.
CULL_DISTANCE_CM = 2000.0
MAX_INSTANCES = 8
LOW_SPAWN_COUNT_SCALE = 0.5
# Fixed bounds of every burst around the tile: 180 cm each way and 230 cm up, the farthest reach the table test estimates
# for the fastest bit (gravity and drag, no shrinking), so no bit can leave them.
BOUNDS_EXTENT_CM = (180.0, 180.0, 230.0)
NOTIFIES = (
    ("GCN_Farm_Till", "GameplayCue.Farm.Till", FARMING_FOLDER + "/" + TILL_METASOUND, "NS_Farm_Till"),
    ("GCN_Farm_Plant", "GameplayCue.Farm.Plant", FARMING_FOLDER + "/" + PLANT_METASOUND, "NS_Farm_Plant"),
    ("GCN_Farm_Water", "GameplayCue.Farm.Water", FARMING_FOLDER + "/" + WATER_METASOUND, "NS_Farm_Water"),
    ("GCN_Farm_Harvest", "GameplayCue.Farm.Harvest", FARMING_FOLDER + "/" + HARVEST_WAVE, "NS_Farm_Harvest"),
    ("GCN_Farm_ClearWithered", "GameplayCue.Farm.ClearWithered", FARMING_FOLDER + "/" + CLEAR_METASOUND, "NS_Farm_ClearWithered"),
)

# One burst emitter per row: its name, sprite material, spawn count, colour (sRGB hex and alpha), cone half-angle in
# degrees, speed range cm/s, size range cm, lifetime range s, gravity cm/s^2 (negative is down), drag and the height it
# starts at above the tile (cm). Starting values, tuned by looking at stills (Docs/Systems/15-EffectsAndFeedback.md).
BurstRow = namedtuple("BurstRow", "name material count colour alpha cone speed size life gravity drag start")
BURSTS = (
    ("NS_Farm_Till", (
        BurstRow("Clods", BIT_MATERIAL, 28, "4A3626", 1.0, 45.0, (110.0, 380.0), (9.0, 15.0), (0.5, 0.7), -980.0, 1.0, 0.0),
        BurstRow("Dust", DUST_MATERIAL, 6, "E0CFB0", 0.55, 70.0, (40.0, 80.0), (45.0, 70.0), (0.35, 0.5), 0.0, 3.0, 0.0),
    )),
    ("NS_Farm_Plant", (
        BurstRow("Seeds", BIT_MATERIAL, 30, "FFF0B0", 1.0, 20.0, (420.0, 670.0), (9.0, 13.0), (0.7, 0.8), -980.0, 0.1, 0.0),
        BurstRow("Dust", DUST_MATERIAL, 4, "E0CFB0", 0.5, 60.0, (20.0, 50.0), (25.0, 40.0), (0.3, 0.45), 0.0, 3.0, 0.0),
    )),
    ("NS_Farm_Water", (
        BurstRow("Droplets", BIT_MATERIAL, 44, "D8F0FF", 1.0, 20.0, (420.0, 670.0), (11.0, 16.0), (0.7, 0.8), -980.0, 0.1, 0.0),
    )),
    ("NS_Farm_Harvest", (
        BurstRow("Leaves", BIT_MATERIAL, 20, "D4E868", 1.0, 20.0, (340.0, 560.0), (13.0, 19.0), (0.7, 0.8), -800.0, 0.1, 0.0),
    )),
    ("NS_Farm_ClearWithered", (
        BurstRow("Straw", BIT_MATERIAL, 22, "C8AC64", 1.0, 20.0, (420.0, 670.0), (12.0, 18.0), (0.7, 0.8), -980.0, 0.1, 0.0),
    )),
)
REBUILD_BURSTS = os.environ.get("VESTIGE_REBUILD_BURSTS") == "1"
BURST_LIBRARY = unreal.VestigeBurstEffectsLibrary
MATERIALS = unreal.MaterialEditingLibrary
REIMPORT = os.environ.get("VESTIGE_REIMPORT_AUDIO") == "1"


def log(message):
	Shared.log("SetUpFarmActionFeedback", message)


def fail(message):
	Shared.fail("SetUpFarmActionFeedback", message)


def load(path):
	return Shared.load(path, fail)


def save(asset):
	Shared.save(asset, log, fail)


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
    return Shared.set_property_if_different(target, name, value)


def check_result(result, what):
    if result != unreal.MetaSoundBuilderResult.SUCCEEDED:
        fail("The MetaSound builder failed to " + what)


# Mix ------------------------------------------------------------------------------------------------------------------

def set_up_concurrency():
    concurrency, made = find_or_create(CONCURRENCY_NAME, MIX_FOLDER, unreal.SoundConcurrency,
                                       unreal.SoundConcurrencyFactory())
    settings = concurrency.get_editor_property("concurrency")
    changed = set_if_different(settings, "enable_max_count_platform_scaling", False)
    changed = set_if_different(settings, "max_count", CONCURRENCY_MAX_COUNT) or changed
    changed = set_if_different(settings, "resolution_rule", unreal.MaxConcurrentResolutionRule.STOP_OLDEST) or changed
    changed = set_if_different(settings, "limit_to_owner", False) or changed
    if made or changed:
        concurrency.modify()
        concurrency.set_editor_property("concurrency", settings)
        save(concurrency)
    else:
        log(CONCURRENCY_NAME + " already has its values")
    log("fact: {0} max count {1}, resolution {2}".format(
        CONCURRENCY_NAME, settings.get_editor_property("max_count"), settings.get_editor_property("resolution_rule")))
    return concurrency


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
    log("fact: {0} shape {1}, algorithm {2}, inner radius {3} cm, falloff {4} cm".format(
        ATTENUATION_NAME, settings.get_editor_property("attenuation_shape"),
        settings.get_editor_property("distance_algorithm"),
        settings.get_editor_property("attenuation_shape_extents").x, settings.get_editor_property("falloff_distance")))
    return attenuation


# Waves ----------------------------------------------------------------------------------------------------------------

def import_wave(name):
    source_file = os.path.join(EXPORT_FOLDER, name + ".wav")
    path = FARMING_FOLDER + "/" + name
    if (REIMPORT or not unreal.EditorAssetLibrary.does_asset_exist(path)) and not os.path.isfile(source_file):
        fail("Can't find " + source_file + "; run Art/Audio/prepare_farm_recordings.py first")
    return Shared.import_wave(name, FARMING_FOLDER, source_file, REIMPORT, log, fail, log_existing=False)


def set_up_wave(name, effects):
    wave = import_wave(name)
    changes = Shared.set_properties_if_different(wave, (
        ("sound_class_object", effects),
        ("loading_behavior", unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD),
        ("looping", False),
    ))
    changed = bool(changes)
    if changed:
        save(wave)
    log("fact: {0} {1}, {2} channel(s), {3:.3f} s, looping {4}, class {5}, loading {6}".format(
        name, wave.get_class().get_name(), wave.get_editor_property("num_channels"), wave.get_editor_property("duration"),
        wave.get_editor_property("looping"), wave.get_editor_property("sound_class_object").get_name(),
        wave.get_editor_property("loading_behavior")))
    return wave


# MetaSounds -----------------------------------------------------------------------------------------------------------

def class_name(names):
    namespace, name, variant = names
    return unreal.MetasoundFrontendClassName(namespace=namespace, name=name, variant=variant)


def find_input(builder, node, input_name):
    handle, result = builder.find_node_input_by_name(node, input_name)
    check_result(result, "find the input " + input_name)
    return handle


def find_output(builder, node, output_name):
    handle, result = builder.find_node_output_by_name(node, output_name)
    check_result(result, "find the output " + output_name)
    return handle


def connect(builder, output, node_input, what):
    check_result(builder.connect_nodes(output, node_input), "connect " + what)


def add_random_wave_pick(builder, on_play, sounds):
    random_get, result = builder.add_node_by_class_name(class_name(RANDOM_GET_CLASS))
    check_result(result, "add the Random Get node")
    literals = unreal.MetasoundFrontendLiteralBlueprintAccess
    for name, value in (
        ("No Repeats", literals.create_int_meta_sound_literal(RANDOM_NO_REPEATS)),
        ("Seed", literals.create_int_meta_sound_literal(RANDOM_SEED)),
        ("Enable Shared State", literals.create_bool_meta_sound_literal(True)),
    ):
        check_result(builder.set_node_input_default(find_input(builder, random_get, name), value), "set " + name)
    connect(builder, on_play, find_input(builder, random_get, "Next"), "On Play to Next")
    connect(builder, sounds, find_input(builder, random_get, "In Array"), "Sounds to In Array")
    return random_get


def build_randomizer(name, waves):
    """Returns a source builder holding the randomizer graph for the given takes."""
    subsystem = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    builder, on_play, on_finished, audio_outs, result = subsystem.create_source_builder(
        name + "_Builder", unreal.MetaSoundOutputAudioFormat.MONO, True)
    check_result(result, "create a source builder")
    if len(audio_outs) != 1:
        fail("A mono source builder gave {0} audio outputs".format(len(audio_outs)))

    sounds_literal = unreal.MetasoundFrontendLiteralBlueprintAccess.create_object_array_meta_sound_literal(waves)
    sounds, result = builder.add_graph_input_node(SOUNDS_INPUT, WAVE_ARRAY_TYPE, sounds_literal)
    check_result(result, "add the Sounds input")

    random_get = add_random_wave_pick(builder, on_play, sounds)
    player, result = builder.add_node_by_class_name(class_name(WAVE_PLAYER_CLASS))
    check_result(result, "add the Wave Player node")

    connect(builder, find_output(builder, random_get, "On Next"), find_input(builder, player, "Play"),
            "On Next to Play")
    connect(builder, find_output(builder, random_get, "Value"), find_input(builder, player, "Wave Asset"),
            "Value to Wave Asset")
    connect(builder, find_output(builder, player, "Out Mono"), audio_outs[0], "Out Mono to the output")
    connect(builder, find_output(builder, player, "On Finished"), on_finished, "On Finished to the source's On Finished")
    return builder


def clear_tuning_inputs():
    return (
        (CLEAR_PITCH, LITERALS.create_float_meta_sound_literal(CLEAR_PITCH_SHIFT_SEMITONES)),
        (CLEAR_CUTOFF, LITERALS.create_float_meta_sound_literal(CLEAR_CUTOFF_HZ)),
    )


def build_clear_withered(wave, legacy=False):
    """Returns a source builder holding the clear withered graph: the wave pitched down and low-passed."""
    subsystem = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    builder, on_play, on_finished, audio_outs, result = subsystem.create_source_builder(
        CLEAR_METASOUND + "_Builder", unreal.MetaSoundOutputAudioFormat.MONO, True)
    check_result(result, "create a source builder")
    if len(audio_outs) != 1:
        fail("A mono source builder gave {0} audio outputs".format(len(audio_outs)))

    literals = unreal.MetasoundFrontendLiteralBlueprintAccess
    sound, result = builder.add_graph_input_node(SOUND_INPUT, WAVE_TYPE,
                                                 literals.create_object_meta_sound_literal(wave))
    check_result(result, "add the Sound input")
    player, result = builder.add_node_by_class_name(class_name(WAVE_PLAYER_CLASS))
    check_result(result, "add the Wave Player node")
    low_pass, result = builder.add_node_by_class_name(class_name(LOW_PASS_CLASS))
    check_result(result, "add the One-Pole Low Pass Filter node")

    for (name, literal), node in zip(clear_tuning_inputs(), (player, low_pass)):
        target = find_input(builder, node, name)
        if legacy:
            check_result(builder.set_node_input_default(target, literal), "set " + name)
        else:
            source, result = builder.add_graph_input_node(name, "Float", literal)
            check_result(result, "add the graph input " + name)
            connect(builder, source, target, name)

    connect(builder, on_play, find_input(builder, player, "Play"), "On Play to Play")
    connect(builder, sound, find_input(builder, player, "Wave Asset"), "Sound to Wave Asset")
    connect(builder, find_output(builder, player, "Out Mono"), find_input(builder, low_pass, "In"),
            "Out Mono to the filter's In")
    connect(builder, find_output(builder, low_pass, "Out"), audio_outs[0], "the filter's Out to the output")
    connect(builder, find_output(builder, player, "On Finished"), on_finished, "On Finished to the source's On Finished")
    return builder


def plant_tuning_inputs():
    starts, pitches, gain_db = zip(*PLANT_TUNING)
    return (
        (PLANT_START_TIMES, TIME_ARRAY_TYPE, starts),
        (PLANT_PITCH_SHIFTS, FLOAT_ARRAY_TYPE, pitches),
        (PLANT_GAINS, FLOAT_ARRAY_TYPE, tuple(10.0 ** (value / 20.0) for value in gain_db)),
    )


def add_plant_take_selection(builder, on_play, player, gain, waves):
    literals = unreal.MetasoundFrontendLiteralBlueprintAccess
    sounds, result = builder.add_graph_input_node(SOUNDS_INPUT, WAVE_ARRAY_TYPE,
                                                 literals.create_object_array_meta_sound_literal(waves))
    check_result(result, "add the planting Sounds input")
    pick = add_random_wave_pick(builder, on_play, sounds)
    picked = find_output(builder, pick, "On Next")
    index = find_output(builder, pick, "Index")
    connect(builder, picked, find_input(builder, player, "Play"), "On Next to Play")
    connect(builder, find_output(builder, pick, "Value"), find_input(builder, player, "Wave Asset"),
            "picked wave to Wave Asset")

    targets = ((player, "Start Time"), (player, "Pitch Shift"), (gain, "AdditionalOperands"))
    for (name, data_type, values), (target, pin) in zip(plant_tuning_inputs(), targets):
        array, result = builder.add_graph_input_node(name, data_type,
                                                     literals.create_float_array_meta_sound_literal(values))
        check_result(result, "add the planting " + name + " input")
        lookup, result = builder.add_node_by_class_name(class_name(("Array", "Get", data_type)))
        check_result(result, "add a lookup for " + name)
        connect(builder, array, find_input(builder, lookup, "Array"), name + " to its lookup")
        connect(builder, picked, find_input(builder, lookup, "Trigger"), "On Next to the " + name + " lookup")
        connect(builder, index, find_input(builder, lookup, "Index"), "picked index to the " + name + " lookup")
        connect(builder, find_output(builder, lookup, "Element"), find_input(builder, target, pin),
                "picked " + name + " element to " + pin)


def build_plant(waves):
    """Build the one-shot that plays one of four filtered soil tails."""
    subsystem = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    builder, on_play, on_finished, audio_outs, result = subsystem.create_source_builder(
        PLANT_METASOUND + "_Builder", unreal.MetaSoundOutputAudioFormat.MONO, True)
    check_result(result, "create a source builder")
    if len(audio_outs) != 1:
        fail("A mono source builder gave {0} audio outputs".format(len(audio_outs)))

    literals = unreal.MetasoundFrontendLiteralBlueprintAccess
    cutoff, result = builder.add_graph_input_node(
        PLANT_CUTOFF, "Float", literals.create_float_meta_sound_literal(PLANT_CUTOFF_HZ))
    check_result(result, "add the planting cutoff input")

    player, result = builder.add_node_by_class_name(class_name(WAVE_PLAYER_CLASS))
    check_result(result, "add the Wave Player node")
    low_pass, result = builder.add_node_by_class_name(class_name(LOW_PASS_CLASS))
    check_result(result, "add the One-Pole Low Pass Filter node")
    gain, result = builder.add_node_by_class_name(class_name(MULTIPLY_CLASS))
    check_result(result, "add the audio gain node")

    add_plant_take_selection(builder, on_play, player, gain, waves)
    connect(builder, cutoff, find_input(builder, low_pass, "Cutoff Frequency"), "Cutoff Frequency")
    connect(builder, find_output(builder, player, "Out Mono"), find_input(builder, low_pass, "In"),
            "Out Mono to the filter's In")
    connect(builder, find_output(builder, low_pass, "Out"), find_input(builder, gain, "PrimaryOperand"),
            "the filter's Out to Multiply")
    connect(builder, find_output(builder, gain, "Out"), audio_outs[0], "Multiply to the output")
    connect(builder, find_output(builder, player, "On Finished"), on_finished, "On Finished to the source's On Finished")
    return builder


# The frontend graph's nodes and edges are serialized but are not exposed by the Python builder.
GUID = r"[0-9A-F]{32}"
NODE_HEADER = re.compile(rf'\(ID=({GUID}),ClassID=({GUID}),Name="([^"]*)",Interface=')
CLASS_HEADER = re.compile(rf'\(ID=({GUID}),Metadata=\(ClassName=\(([^)]*)\),((?:Version=\([^)]*\),)?Type=\w+)')
EDGE = re.compile(rf'FromNodeID=({GUID}),FromVertexID=({GUID}),ToNodeID=({GUID}),ToVertexID=({GUID})')
VERTEX = re.compile(rf'Name="([^"]*)",TypeName="([^"]*)",VertexID=({GUID})')
NODE_LITERAL = re.compile(rf'\(VertexID=({GUID}),Value=\(')
INTERFACE_VERSION = re.compile(r'\(Name="[^"]*",Number=\([^)]*\)\)')
INPUT_TEMPLATE = 'Namespace="UE",Name="Input",Variant="Template"'


def graph_structure(metasound):
    """Describe the node classes, fixed literals, and pin-to-pin routing independent of GUIDs and layout."""
    document = metasound.get_editor_property("root_metasound_document")
    pages = document.get_editor_property("root_graph").get_editor_property("paged_graphs")
    if len(pages) != 1:
        raise ValueError("unexpected MetaSound page count")

    text = document.export_text()
    interface_text = text.split(",Interfaces=(", 1)[1].split("),RootGraph=", 1)[0]
    interfaces = tuple(sorted(INTERFACE_VERSION.findall(interface_text)))
    if INTERFACE_VERSION.sub("", interface_text).strip(","):
        raise ValueError("unexpected interface export")

    _, dependencies = text.split(",Subgraphs=,Dependencies=", 1)
    page = pages[0].export_text()
    if ",Variables=(" in page or ",Template=None," not in dependencies:
        raise ValueError("unexpected MetaSound variables or document template")

    classes = {guid: (name, version_and_type) for guid, name, version_and_type in CLASS_HEADER.findall(dependencies)}
    nodes = {}
    vertices = {}
    rewrites = set()
    for graph_node in pages[0].get_editor_property("nodes"):
        node = graph_node.export_text()
        header = NODE_HEADER.match(node)
        if not header:
            raise ValueError("unexpected node export")
        guid, class_id, name = header.groups()
        node_class = classes[class_id]
        if node_class[0] == INPUT_TEMPLATE:
            rewrites.add(guid)
        properties = node[header.end():].split(",Style=", 1)[0]
        properties = properties.removesuffix(",ClassInterfaceOverride=None").removesuffix(",Configuration=None")
        if ",Configuration=" in properties or ",ClassInterfaceOverride=" in properties:
            raise ValueError("unexpected node configuration or interface override")

        interface, _, literals = properties.partition(",InputLiterals=(")
        pins = {pin_id: (pin_name, data_type) for pin_name, data_type, pin_id in VERTEX.findall(interface)}
        literal_parts = NODE_LITERAL.split(literals.removesuffix(")"))
        if literal_parts[0] or (literals and len(literal_parts) == 1):
            raise ValueError("unexpected node literal export")
        fixed = []
        for pin_id, value in zip(literal_parts[1::2], literal_parts[2::2]):
            value = value.removesuffix(",")
            if not value.endswith("))"):
                raise ValueError("unterminated node literal")
            fixed.append((pins[pin_id], value[:-2]))

        nodes[guid] = (name, node_class, tuple(sorted(fixed)))
        vertices[guid] = pins

    incoming = {guid: [] for guid in nodes}
    for source, source_pin, target, target_pin in EDGE.findall(page):
        incoming[target].append((vertices[target][target_pin], source, vertices[source][source_pin]))

    @cache
    def resolve(guid):
        # BuildToAsset inserts a pass-through for each displayed graph input. A transient builder's graph has direct
        # edges, so compare the routing on either side of those editor-only nodes.
        edges = tuple(sorted((target_pin, resolve(source), source_pin) for target_pin, source, source_pin in incoming[guid]))
        return nodes[guid], edges

    for template in rewrites:
        if nodes[template][2] or len(incoming[template]) != 1:
            raise ValueError("unexpected graph input template")

    for target, edges in incoming.items():
        for index, (target_pin, source, source_pin) in enumerate(edges):
            if source not in rewrites:
                continue
            (_, upstream, upstream_pin), = incoming[source]
            if upstream in rewrites or nodes[upstream][1][1] != "Type=Input" or source_pin[1] != upstream_pin[1]:
                raise ValueError("unexpected graph input routing")
            incoming[target][index] = target_pin, upstream, upstream_pin

    return interfaces, Counter(resolve(guid) for guid in nodes if guid not in rewrites)


def graph_structure_matches(saved, expected):
    try:
        expected_structure = graph_structure(expected)
    except (IndexError, KeyError, ValueError, RecursionError) as error:
        fail("Can't inspect the temporary graph " + expected.get_name() + ": " + str(error))
    try:
        return graph_structure(saved) == expected_structure
    except (IndexError, KeyError, ValueError, RecursionError):
        return False


def transient_source(builder, name):
    transient = builder.build_new_meta_sound(name)
    # The builder returns the document interface. Look up the UObject to read its source properties.
    source = unreal.find_object(None, transient.get_path_name()) if transient else None
    if not isinstance(source, unreal.MetaSoundSource):
        fail("Can't inspect the temporary graph for " + name)
    return source


def check_existing_graphs(graphs):
    """Validate all saved graphs before importing waves or saving any asset."""
    existing = {}
    for name, build, placeholder, _ in graphs:
        path = FARMING_FOLDER + "/" + name
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            continue
        metasound = load(path)
        if not isinstance(metasound, unreal.MetaSoundSource):
            fail(path + " isn't a MetaSound source")
        expected = transient_source(build(placeholder), name + "_Expected")
        legacy = False
        if not graph_structure_matches(metasound, expected):
            if name == CLEAR_METASOUND:
                old_clear = transient_source(build_clear_withered(None, legacy=True), name + "_Legacy")
                legacy = graph_structure_matches(metasound, old_clear)
            if not legacy:
                fail(path + " differs from the script's graph. To rebuild it, delete this MetaSound in the editor, "
                     "close the editor and rerun the script. It will recreate the asset and restore its farm cue reference.")
        existing[name] = (metasound, legacy)
    return existing


def set_up_graph(name, build, waves, existing, inputs):
    """Create missing assets or update the graph inputs that differ."""
    path = FARMING_FOLDER + "/" + name
    editor = unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem)
    if existing is None:
        _, result = editor.build_to_asset(build(waves), METASOUND_AUTHOR, name, FARMING_FOLDER)
        check_result(result, "build " + path)
        metasound = load(path)
        log("built " + path)
        save(metasound)
        return metasound

    metasound, legacy = existing
    builder, result = editor.find_or_begin_building(metasound)
    check_result(result, "open a builder on " + path)
    changed = False
    for input_name, literal in inputs(waves, legacy):
        saved, result = builder.get_graph_input_default(input_name)
        check_result(result, "read the graph input " + input_name)
        if saved.export_text() == literal.export_text():
            continue
        check_result(builder.set_graph_input_default(input_name, literal), "set the graph input " + input_name)
        log(name + " updated " + input_name)
        changed = True
    if changed:
        metasound.modify()
        save(metasound)
    else:
        log(name + " already has its graph and inputs")
    return metasound


def randomizer_inputs(waves, legacy):
    return [(SOUNDS_INPUT, LITERALS.create_object_array_meta_sound_literal(waves))]


def plant_inputs(waves, legacy):
    return randomizer_inputs(waves, legacy) + [
        (name, LITERALS.create_float_array_meta_sound_literal(values)) for name, _, values in plant_tuning_inputs()
    ] + [(PLANT_CUTOFF, LITERALS.create_float_meta_sound_literal(PLANT_CUTOFF_HZ))]


def clear_inputs(wave, legacy):
    sound = ((SOUND_INPUT, LITERALS.create_object_meta_sound_literal(wave)),)
    return sound if legacy else sound + clear_tuning_inputs()


def set_mix(sound, effects, concurrency, attenuation):
    changed = set_if_different(sound, "sound_class_object", effects)
    changed = set_if_different(sound, "override_concurrency", False) or changed
    if set(sound.get_editor_property("concurrency_set")) != {concurrency}:
        sound.set_editor_property("concurrency_set", [concurrency])
        changed = True
    changed = set_if_different(sound, "attenuation_settings", attenuation) or changed
    if changed:
        sound.modify()
        save(sound)
    else:
        log(sound.get_name() + " already has its class, concurrency and attenuation")
    log("fact: {0} {1}, class {2}, concurrency {3}, attenuation {4}".format(
        sound.get_name(), sound.get_class().get_name(), sound.get_editor_property("sound_class_object").get_name(),
        [item.get_name() for item in sound.get_editor_property("concurrency_set")],
        sound.get_editor_property("attenuation_settings").get_name()))


# Cue notifies ---------------------------------------------------------------------------------------------------------

def make_tag(name):
    tag = unreal.GameplayTag()
    tag.import_text('(TagName="{0}")'.format(name))
    if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
        fail("The tag manager doesn't know " + name + "; build VestigeEditor first")
    return tag


def tag_name_of(defaults):
    return str(unreal.GameplayTagLibrary.get_tag_name(defaults.get_editor_property("gameplay_cue_tag")))


def burst_sounds(defaults):
    return list(defaults.get_editor_property("burst_effects").get_editor_property("burst_sounds"))


def burst_particles(defaults):
    return list(defaults.get_editor_property("burst_effects").get_editor_property("burst_particles"))


def has_only(entries, asset_name, asset):
    """Whether the Burst array holds exactly one entry, of this asset, with the default spawn condition and placement."""
    return len(entries) == 1 and entries[0].get_editor_property(asset_name) == asset and \
        not entries[0].get_editor_property("override_spawn_condition") and \
        not entries[0].get_editor_property("override_placement_info")


def set_up_notify(name, tag_name, sound_path, system):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.GameplayCueNotify_Burst)
    blueprint, made = find_or_create(name, ABILITIES_FOLDER, unreal.Blueprint, factory)
    defaults = unreal.get_default_object(blueprint.generated_class())
    tag = make_tag(tag_name)
    sound = load(sound_path)
    changed = made
    if tag_name_of(defaults) != tag_name:
        defaults.set_editor_property("gameplay_cue_tag", tag)
        changed = True
    if not has_only(burst_sounds(defaults), "sound", sound) or not has_only(burst_particles(defaults), "niagara_system", system):
        # BurstEffects is EditDefaultsOnly and its fields protected; import_text sets only the burst sounds and particles.
        effects = defaults.get_editor_property("burst_effects")
        effects.import_text("(BurstSounds=((Sound=\"{0}\")),BurstParticles=((NiagaraSystem=\"{1}\")))".format(
            sound.get_path_name(), system.get_path_name()))
        defaults.set_editor_property("burst_effects", effects)
        changed = True
    if changed:
        blueprint.modify()
        defaults.modify()
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        save(blueprint)
    else:
        log(name + " already has its tag, sound and particles")
    defaults = unreal.get_default_object(blueprint.generated_class())
    sounds = burst_sounds(defaults)
    particles = burst_particles(defaults)
    placement = defaults.get_editor_property("default_placement_info")
    condition = defaults.get_editor_property("default_spawn_condition")
    log("fact: {0} is a GameplayCueNotify_Burst {1}, tag {2}, burst sounds {3}, burst particles {4}, attach {5}, policy {6}, chance {7}".format(
        name, isinstance(defaults, unreal.GameplayCueNotify_Burst), tag_name_of(defaults),
        [item.get_editor_property("sound").get_name() for item in sounds],
        [item.get_editor_property("niagara_system").get_name() for item in particles],
        placement.get_editor_property("attach_policy"), condition.get_editor_property("locally_controlled_policy"),
        condition.get_editor_property("chance_to_play")))


# Particle effects -----------------------------------------------------------------------------------------------------

def linear_channel(value):
    """One sRGB channel (0 to 1) as a linear one."""
    return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4


def linear_colour(hex_colour, alpha):
    channels = [int(hex_colour[index:index + 2], 16) / 255.0 for index in (0, 2, 4)]
    return unreal.LinearColor(*[linear_channel(channel) for channel in channels], alpha)


class MaterialGraph:
    """Adds nodes to a material and connects them, failing on the first connection the editing library refuses."""

    def __init__(self, material):
        self.material = material

    def node(self, expression_class, x, y, **properties):
        expression = MATERIALS.create_material_expression(self.material, expression_class, x, y)
        if expression is None:
            fail("Can't create " + expression_class.__name__)
        for name, value in properties.items():
            expression.set_editor_property(name, value)
        return expression

    def connect(self, source, target, target_input="", source_output=""):
        if not MATERIALS.connect_material_expressions(source, source_output, target, target_input):
            fail("Can't connect %s to %s.%s" % (source.get_name(), target.get_name(), target_input or "(input)"))

    def to_property(self, source, material_property, source_output=""):
        if not MATERIALS.connect_material_property(source, source_output, material_property):
            fail("Can't connect %s to %s" % (source.get_name(), material_property))


def build_particle_graph(material, translucent):
    """The particle's colour as the base colour; the sprite as a soft disc, from the distance of its UV to the middle:
    1 - 2 x distance, clamped. Masked, that is the opacity mask; translucent, its square times the particle's alpha is
    the opacity."""
    g = MaterialGraph(material)
    colour = g.node(unreal.MaterialExpressionParticleColor, -900, 0, desc=MATERIAL_VERSION)
    uv = g.node(unreal.MaterialExpressionTextureCoordinate, -1300, 200)
    middle = g.node(unreal.MaterialExpressionConstant2Vector, -1300, 350, r=0.5, g=0.5)
    distance = g.node(unreal.MaterialExpressionDistance, -1100, 250)
    g.connect(uv, distance, "A")
    g.connect(middle, distance, "B")
    twice = g.node(unreal.MaterialExpressionMultiply, -900, 250, const_b=2.0)
    g.connect(distance, twice, "A")
    inverse = g.node(unreal.MaterialExpressionOneMinus, -700, 250)
    g.connect(twice, inverse)
    disc = g.node(unreal.MaterialExpressionSaturate, -500, 250)
    g.connect(inverse, disc)
    roughness = g.node(unreal.MaterialExpressionConstant, -500, 100, r=1.0)
    g.to_property(colour, unreal.MaterialProperty.MP_BASE_COLOR, "RGB")
    g.to_property(roughness, unreal.MaterialProperty.MP_ROUGHNESS)
    if translucent:
        soft = g.node(unreal.MaterialExpressionPower, -300, 250, const_exponent=2.0)
        g.connect(disc, soft, "Base")
        opacity = g.node(unreal.MaterialExpressionMultiply, -100, 250)
        g.connect(soft, opacity, "A")
        g.connect(colour, opacity, "B", "A")
        g.to_property(opacity, unreal.MaterialProperty.MP_OPACITY)
    else:
        g.to_property(disc, unreal.MaterialProperty.MP_OPACITY_MASK)
        # Every bit faces straight up in world space, so the high sun lights it fully instead of at the grazing angle
        # of a sprite that faces the camera (which rendered every bit at about half its colour).
        up = g.node(unreal.MaterialExpressionConstant3Vector, -500, 400, constant=unreal.LinearColor(0.0, 0.0, 1.0, 0.0))
        g.to_property(up, unreal.MaterialProperty.MP_NORMAL)


def set_up_particle_material(name, translucent):
    """Makes or updates one particle material and returns it. Saved only when something changed."""
    path = EFFECTS_FOLDER + "/" + name
    settings = {
        "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT if translucent else unreal.BlendMode.BLEND_MASKED,
        "two_sided": True,
    }
    if not translucent:
        settings["tangent_space_normal"] = False
    if translucent:
        # The cheapest lit translucency: lit by the ambient and the sun's volume lighting, with no per-pixel direction.
        settings["translucency_lighting_mode"] = unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL
    material, made = find_or_create(name, EFFECTS_FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    changed = made
    if not any(expression.get_editor_property("desc") == MATERIAL_VERSION for expression in MATERIALS.get_material_expressions(material)):
        for expression in MATERIALS.get_material_expressions(material):
            MATERIALS.delete_material_expression(material, expression)
        if MATERIALS.get_num_material_expressions(material) != 0:
            fail("Can't clear the graph of " + path)
        build_particle_graph(material, translucent)
        changed = True
    for setting, value in settings.items():
        changed = set_if_different(material, setting, value) or changed
    changed = set_if_different(material, "used_with_niagara_sprites", True) or changed
    if changed:
        material.modify()
        MATERIALS.recompile_material(material)
        save(material)
    else:
        log(name + " already set up")
    log("fact: {0} blend {1}, two-sided {2}, lighting {3}, niagara sprites {4}, expressions {5}".format(
        name, material.get_editor_property("blend_mode"), material.get_editor_property("two_sided"),
        material.get_editor_property("translucency_lighting_mode"), material.get_editor_property("used_with_niagara_sprites"),
        MATERIALS.get_num_material_expressions(material)))
    return material


def set_up_effect_type():
    """Makes or updates NET_FarmAction through the library and returns it."""
    path = EFFECTS_FOLDER + "/" + EFFECT_TYPE_NAME
    spec = unreal.VestigeBurstEffectTypeSpec()
    spec.set_editor_property("cull_distance", CULL_DISTANCE_CM)
    spec.set_editor_property("max_instances", MAX_INSTANCES)
    spec.set_editor_property("low_spawn_count_scale", LOW_SPAWN_COUNT_SCALE)
    changed = BURST_LIBRARY.make_burst_effect_type(path, spec)
    if changed is None:
        fail("MakeBurstEffectType failed for " + path + "; the reason is in the log under LogVestigeEditor")
    effect_type = unreal.load_object(None, path + "." + EFFECT_TYPE_NAME)
    if changed:
        save(effect_type)
    else:
        log(EFFECT_TYPE_NAME + " already set up")
    return effect_type


def make_emitter_spec(row, materials):
    spec = unreal.VestigeBurstEmitterSpec()
    spec.set_editor_property("emitter_name", row.name)
    spec.set_editor_property("material", materials[row.material])
    spec.set_editor_property("count", row.count)
    spec.set_editor_property("colour", linear_colour(row.colour, row.alpha))
    spec.set_editor_property("cone_degrees", row.cone)
    spec.set_editor_property("speed_min", row.speed[0])
    spec.set_editor_property("speed_max", row.speed[1])
    spec.set_editor_property("size_min", row.size[0])
    spec.set_editor_property("size_max", row.size[1])
    spec.set_editor_property("lifetime_min", row.life[0])
    spec.set_editor_property("lifetime_max", row.life[1])
    spec.set_editor_property("gravity", row.gravity)
    spec.set_editor_property("drag", row.drag)
    spec.set_editor_property("start_height", row.start)
    return spec


def loop_behaviours(description):
    """Every Loop Behavior and Life Cycle Mode in a system's description as (where, input, option), the option being
    the name the editor shows ("Once", "Self"). Read from the stack: no runtime API says whether a system loops."""
    found = []
    scopes = [("system", description["system_scripts"])] + [(e["name"], e["scripts"]) for e in description["emitters"]]
    for where, scripts in scopes:
        for script in scripts:
            for module in script["modules"]:
                for item in module["inputs"]:
                    if item["name"] in ("Loop Behavior", "Life Cycle Mode") and module["name"] in ("SystemState", "EmitterState"):
                        found.append((where, item["name"], item["value"].split(" = ")[-1]))
    return found


def check_plays_once(system, emitter_names):
    """Fails unless the system's System State and each emitter's Emitter State play once on their own life cycle."""
    text = BURST_LIBRARY.describe_niagara_system(system)
    if text is None:
        fail("DescribeNiagaraSystem failed for " + system.get_name() + "; the reason is in the log under LogVestigeEditor")
    found = loop_behaviours(json.loads(text))
    expected = [("system", "Loop Behavior", "Once")]
    for emitter in emitter_names:
        expected += [(emitter, "Life Cycle Mode", "Self"), (emitter, "Loop Behavior", "Once")]
    if Counter(found) != Counter(expected):
        fail("{0} doesn't play once: found {1}, expected {2}".format(system.get_name(), sorted(found), sorted(expected)))


def set_up_burst_system(name, rows, effect_type, materials):
    """Makes or updates one burst system through the library, checks it plays once before saving, and returns it."""
    path = EFFECTS_FOLDER + "/" + name
    spec = unreal.VestigeBurstSystemSpec()
    spec.set_editor_property("effect_type", effect_type)
    spec.set_editor_property("bounds_extent", unreal.Vector(*BOUNDS_EXTENT_CM))
    spec.set_editor_property("emitters", [make_emitter_spec(row, materials) for row in rows])
    changed = BURST_LIBRARY.make_burst_system(path, spec, REBUILD_BURSTS)
    if changed is None:
        fail("MakeBurstSystem failed for " + path + "; the reason is in the log under LogVestigeEditor")
    system = unreal.load_object(None, path + "." + name)
    if changed:
        check_plays_once(system, [row.name for row in rows])
        save(system)
    else:
        log(name + " already built from this table")
    return system


def set_up_effects():
    """Makes the materials, the effect type and the five burst systems; returns the systems by name."""
    make_directory(EFFECTS_FOLDER)
    materials = {
        BIT_MATERIAL: set_up_particle_material(BIT_MATERIAL, translucent=False),
        DUST_MATERIAL: set_up_particle_material(DUST_MATERIAL, translucent=True),
    }
    effect_type = set_up_effect_type()
    return {name: set_up_burst_system(name, rows, effect_type, materials) for name, rows in BURSTS}


def main():
    if len(TILL_TAKES) != len(PLANT_TUNING):
        fail("Planting needs one set of tuning values for each till take")
    graphs = (
        (TILL_METASOUND, lambda waves: build_randomizer(TILL_METASOUND, waves), [], randomizer_inputs),
        (PLANT_METASOUND, build_plant, [], plant_inputs),
        (WATER_METASOUND, lambda waves: build_randomizer(WATER_METASOUND, waves), [], randomizer_inputs),
        (CLEAR_METASOUND, build_clear_withered, None, clear_inputs),
    )
    existing = check_existing_graphs(graphs)

    effects = load(EFFECTS_CLASS)
    concurrency = set_up_concurrency()
    attenuation = set_up_attenuation()
    till_waves = [set_up_wave(name, effects) for name in TILL_TAKES]
    water_waves = [set_up_wave(name, effects) for name in WATER_TAKES]
    harvest = set_up_wave(HARVEST_WAVE, effects)
    for (name, build, _, inputs), waves in zip(graphs, (till_waves, till_waves, water_waves, harvest)):
        metasound = set_up_graph(name, build, waves, existing.get(name), inputs)
        set_mix(metasound, effects, concurrency, attenuation)
    set_mix(harvest, effects, concurrency, attenuation)
    systems = set_up_effects()
    for name, tag_name, sound_path, system_name in NOTIFIES:
        set_up_notify(name, tag_name, sound_path, systems[system_name])
    log("done")


main()
