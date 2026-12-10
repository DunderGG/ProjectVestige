# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Editor test for UVestigeBurstEffectsLibrary (Source/VestigeEditor/Effects/) and the saved farm action bursts, run
headless in the real editor, because only the editor's Niagara code can build a system or read inside one. Run it, with the
editor closed and VestigeEditor built, after a change to the library, to SetUpFarmActionFeedback.py or after an engine
update (the script itself checks only that a system plays once, before it saves one). From the project folder in PowerShell:

    $Project = (Resolve-Path "Vestige.uproject").Path
    $Script = (Resolve-Path "EditorScripts/Tests/editor_burst_effects.py").Path
    & "<UE 5.8>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $Project -run=pythonscript "-script=`"$Script`"" `
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash -abslog="<some folder>/editor_burst_effects.log"

It exits non-zero when a check fails and prints one summary line, "editor_burst_effects: <n> checks, <m> failed" (Python's
unreal.log goes to the log file, not the console). It builds only under /Temp/, which is never saved, and reads the saved
assets under /Game/Vestige/Effects/FarmActions/. Named without the test_ prefix so the stand-in test runner, which runs
without the editor, doesn't pick it up.

A library function that returns false reaches Python as None (the wrapper returns only the out parameters otherwise), so a
refusal is checked as "is None".
"""

import json

import unreal

LIBRARY = unreal.VestigeBurstEffectsLibrary
EFFECTS_FOLDER = "/Game/Vestige/Effects/FarmActions"
TEMP_FOLDER = "/Temp/VestigeBurstTest"
SPEC_HASH_TAG = "VestigeBurstSpec"
SAVED_SYSTEMS = ("NS_Farm_Till", "NS_Farm_Plant", "NS_Farm_Water", "NS_Farm_Harvest", "NS_Farm_ClearWithered")
SAVED_EMITTERS = {
    "NS_Farm_Till": ("Clods", "Dust"),
    "NS_Farm_Plant": ("Seeds", "Dust"),
    "NS_Farm_Water": ("Droplets",),
    "NS_Farm_Harvest": ("Leaves",),
    "NS_Farm_ClearWithered": ("Straw",),
}
BOUNDS_EXTENT = unreal.Vector(180.0, 180.0, 230.0)

checks = 0
failures = []


def check(condition, message):
    global checks
    checks += 1
    if not condition:
        failures.append(message)
        unreal.log_error("editor_burst_effects: FAILED " + message)


def load(path):
    asset = unreal.load_object(None, path + "." + path.rsplit("/", 1)[-1])
    check(asset is not None, "can't load " + path)
    return asset


def describe(system):
    text = LIBRARY.describe_niagara_system(system)
    check(text is not None, "DescribeNiagaraSystem failed for " + system.get_name())
    return json.loads(text) if text is not None else None


def loop_behaviours(description):
    """Every Loop Behavior and Life Cycle Mode of the System State and each Emitter State as (where, input, option)."""
    found = []
    scopes = [("system", description["system_scripts"])] + [(e["name"], e["scripts"]) for e in description["emitters"]]
    for where, scripts in scopes:
        for script in scripts:
            for module in script["modules"]:
                for item in module["inputs"]:
                    if item["name"] in ("Loop Behavior", "Life Cycle Mode") and module["name"] in ("SystemState", "EmitterState"):
                        found.append((where, item["name"], item["value"].split(" = ")[-1]))
    return found


def plays_once(description):
    expected = [("system", "Loop Behavior", "Once")]
    for emitter in description["emitters"]:
        expected += [(emitter["name"], "Life Cycle Mode", "Self"), (emitter["name"], "Loop Behavior", "Once")]
    return sorted(loop_behaviours(description)) == sorted(expected) and len(description["emitters"]) > 0


def make_emitter(name, material, count=10):
    spec = unreal.VestigeBurstEmitterSpec()
    spec.set_editor_property("emitter_name", name)
    spec.set_editor_property("material", material)
    spec.set_editor_property("count", count)
    return spec


def make_system_spec(effect_type, emitters):
    spec = unreal.VestigeBurstSystemSpec()
    spec.set_editor_property("effect_type", effect_type)
    spec.set_editor_property("bounds_extent", BOUNDS_EXTENT)
    spec.set_editor_property("emitters", emitters)
    return spec


def has_fixed_bounds(description):
    return json.loads(description["system_data"]).get("bFixedBounds") in (True, "True", "true")


def emitter_names(description):
    return sorted(emitter["name"] for emitter in description["emitters"])


def stored_hash(system):
    return unreal.EditorAssetLibrary.get_metadata_tag(system, SPEC_HASH_TAG)


def quiet_library_log(quiet):
    """A refusal logs an error, which the commandlet counts as a failure of the run (exit code 1), so the refusals are tested with that category silenced."""
    unreal.SystemLibrary.execute_console_command(None, "Log LogVestigeEditor {0}".format("Fatal" if quiet else "Log"))


def test_effect_type():
    path = TEMP_FOLDER + "/NET_Test"
    spec = unreal.VestigeBurstEffectTypeSpec()
    spec.set_editor_property("cull_distance", 1234.0)
    spec.set_editor_property("max_instances", 3)
    spec.set_editor_property("low_spawn_count_scale", 0.25)
    check(LIBRARY.make_burst_effect_type(path, spec) is True, "a new effect type should report a change")
    effect_type = load(path)
    check(LIBRARY.make_burst_effect_type(path, spec) is False, "an up-to-date effect type should report no change")
    spec.set_editor_property("max_instances", 4)
    check(LIBRARY.make_burst_effect_type(path, spec) is True, "an effect type with one value changed should report a change")
    check(effect_type.get_editor_property("update_frequency") == unreal.NiagaraScalabilityUpdateFrequency.SPAWN_ONLY,
          "the effect type should update at spawn only")
    quiet_library_log(True)
    check(LIBRARY.make_burst_effect_type("not a path", spec) is None, "a bad asset path should be refused")
    quiet_library_log(False)
    return effect_type


def test_system_building(effect_type, material):
    path = TEMP_FOLDER + "/NS_Test"
    one = make_system_spec(effect_type, [make_emitter("Bits", material)])

    check(LIBRARY.make_burst_system(path, one, False) is True, "a new system should report a change")
    system = load(path)
    first_hash = stored_hash(system)
    check(bool(first_hash), "a built system should store its spec hash")
    first = describe(system)
    check(plays_once(first), "a built system should play once")
    check(emitter_names(first) == ["Bits"], "a built system should hold the spec's one emitter")
    check(first["effect_type"] == effect_type.get_name(), "a built system should use the spec's effect type")
    check(has_fixed_bounds(first), "a built system should have fixed bounds")

    # The same spec: nothing is rebuilt (the same emitter objects, not renamed ones), and the hash is the same.
    check(LIBRARY.make_burst_system(path, one, False) is False, "a system built from the same spec should report no change")
    unchanged = describe(system)
    check(unchanged["emitter_objects"] == first["emitter_objects"], "an up-to-date system should keep its emitter objects")
    check(stored_hash(system) == first_hash, "an up-to-date system should keep its hash")

    # One value changed: rebuilt, with a new hash and only the live emitters under the system.
    changed = make_system_spec(effect_type, [make_emitter("Bits", material, count=11)])
    check(LIBRARY.make_burst_system(path, changed, False) is True, "a system with one value changed should report a change")
    rebuilt = describe(system)
    check(stored_hash(system) != first_hash, "a rebuilt system should store a new hash")
    check(plays_once(rebuilt), "a rebuilt system should play once")

    # Fewer emitters after more: the removed ones must not stay behind.
    two = make_system_spec(effect_type, [make_emitter("Bits", material), make_emitter("Puffs", material, count=4)])
    check(LIBRARY.make_burst_system(path, two, False) is True, "adding an emitter should rebuild")
    both = describe(system)
    check(emitter_names(both) == ["Bits", "Puffs"], "a two-row spec should give two emitters")
    check(plays_once(both), "every emitter of a two-row system should play once")
    check(LIBRARY.make_burst_system(path, one, False) is True, "removing an emitter should rebuild")
    back = describe(system)
    check(emitter_names(back) == ["Bits"], "a one-row spec should give one emitter again")

    # bRebuild forces a build of an unchanged spec.
    check(LIBRARY.make_burst_system(path, one, True) is True, "bRebuild should rebuild an unchanged system")

    # A refused spec changes nothing and returns false, which Python sees as None.
    good_hash = stored_hash(system)
    good_names = describe(system)["emitters"]
    quiet_library_log(True)
    no_material = make_system_spec(effect_type, [make_emitter("Bits", None)])
    check(LIBRARY.make_burst_system(path, no_material, False) is None, "an emitter without a material should be refused")
    check(LIBRARY.make_burst_system(path, no_material, True) is None, "an emitter without a material should be refused on a rebuild")
    check(stored_hash(system) == good_hash, "a refused spec should leave the stored hash alone")
    check(describe(system)["emitters"] == good_names, "a refused spec should leave the system alone")
    check(LIBRARY.make_burst_system(path, make_system_spec(None, [make_emitter("Bits", material)]), False) is None,
          "a spec without an effect type should be refused")
    check(LIBRARY.make_burst_system(path, make_system_spec(effect_type, []), False) is None,
          "a spec without emitters should be refused")
    twice = make_system_spec(effect_type, [make_emitter("Bits", material), make_emitter("Bits", material)])
    check(LIBRARY.make_burst_system(path, twice, False) is None, "a repeated emitter name should be refused")
    check(LIBRARY.make_burst_system("not a path", one, False) is None, "a bad asset path should be refused")
    quiet_library_log(False)


def test_saved_systems():
    effect_type = load(EFFECTS_FOLDER + "/NET_FarmAction")
    for name in SAVED_SYSTEMS:
        system = load(EFFECTS_FOLDER + "/" + name)
        if system is None:
            continue
        description = describe(system)
        if description is None:
            continue
        check(plays_once(description), name + " should play once: " + str(loop_behaviours(description)))
        check(emitter_names(description) == sorted(SAVED_EMITTERS[name]), name + " should hold its table's emitters")
        check(len(description["emitter_objects"]) == len(description["emitters"]),
              name + " should hold only its live emitters: " + str(description["emitter_objects"]))
        check(description["effect_type"] == effect_type.get_name(), name + " should use NET_FarmAction")
        check(all(e["sim_target"] == "CPUSim" for e in description["emitters"]), name + " should simulate on the CPU")
        check(bool(stored_hash(system)), name + " should carry its spec hash")


def velocity_distribution_inputs(description):
    """Every AddVelocity module's Module.UseVelDistribution input as (emitter, values), over all emitters."""
    found = []
    for emitter in description["emitters"]:
        for script in emitter["scripts"]:
            for module in script["modules"]:
                if module["name"] != "AddVelocity":
                    continue
                values = [item["value"] for item in module["inputs"] if item["name"] == "Module.UseVelDistribution"]
                found.append((emitter["name"], values))
    return found


def test_the_velocity_distribution_is_off():
    """With the distribution on, each bit gets a random fraction of the table's speed, so the table's speeds and its reach
    test would mean nothing. A true Niagara bool prints as 'NiagaraBool (Value=-1)', a false one as 'NiagaraBool ()'."""
    for name in SAVED_SYSTEMS:
        system = load(EFFECTS_FOLDER + "/" + name)
        description = describe(system) if system is not None else None
        if description is None:
            continue
        found = velocity_distribution_inputs(description)
        check(sorted(e for e, _ in found) == emitter_names(description), name + " should have an AddVelocity on every emitter")
        for emitter, values in found:
            check(len(values) == 1, "{0}'s {1} should have one Module.UseVelDistribution input".format(name, emitter))
            check(all("Value=-1" not in value for value in values),
                  "{0}'s {1} should not use a velocity distribution: {2}".format(name, emitter, values))


def main():
    material = load(EFFECTS_FOLDER + "/M_Particle_FarmBit")
    effect_type = test_effect_type()
    if material is not None and effect_type is not None:
        test_system_building(effect_type, material)
    test_saved_systems()
    test_the_velocity_distribution_is_off()
    unreal.log("editor_burst_effects: {0} checks, {1} failed".format(checks, len(failures)))
    if failures:
        raise RuntimeError("editor_burst_effects: {0} check(s) failed: {1}".format(len(failures), "; ".join(failures)))


main()
