# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Editor test for UVestigeLandscapeLibrary (Source/VestigeEditor/Landscape/), run headless in the real editor, because only
the editor's Landscape code can build a Landscape. Run it, with the editor closed and VestigeEditor built, after a change to
the library, to BuildFarmLandscape.py or after an engine update. From the project folder in PowerShell:

    $Project = (Resolve-Path "Vestige.uproject").Path
    $Script = (Resolve-Path "EditorScripts/Tests/editor_landscape_library.py").Path
    & "<UE 5.8>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $Project -run=pythonscript "-script=`"$Script`"" `
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -AllowCommandletRendering -nosplash -abslog="<some folder>/editor_landscape_library.log"

It exits non-zero when a check fails and prints one summary line, "editor_landscape_library: <n> checks, <m> failed" (Python's
unreal.log goes to the log file, not the console). It works in a new blank map and builds layer infos only in memory under /Game/Vestige/Temp_LandscapeTest (the engine refuses /Temp/ for them),
nothing of it is saved. Named without the test_ prefix so the stand-in test runner, which runs without the editor, doesn't pick
it up.

Placement is checked with a downward trace at the raised vertex and at its transposed place (the heightfield collision exists once the
Landscape is imported); weight orientation is covered by the farm Landscape tests of later commits.

A library function that returns null reaches Python as None, so a refusal is checked as "is None".
"""

import unreal

LIBRARY = unreal.VestigeLandscapeLibrary
TEMP_FOLDER = "/Game/Vestige/Temp_LandscapeTest"
COMPONENTS_X = 2
COMPONENTS_Y = 1
QUADS = 7
VERTS_X = COMPONENTS_X * QUADS + 1
VERTS_Y = COMPONENTS_Y * QUADS + 1
VERTEX_COUNT = VERTS_X * VERTS_Y
FLAT = 32768
WEIGHT_TOTAL = 255
RAISED_X = 3
RAISED_Y = 1
RAISED_UNITS = 640  # 5 m at a Z scale of 100: 640 / 128 * 100 cm
RAISED_CM = 500.0
TRACE_TOLERANCE_CM = 2.0
ORIGIN = unreal.Vector(1000.0, 2000.0, 300.0)
SPACING_CM = 100.0

checks = 0
failures = []


def check(condition, message):
    global checks
    checks += 1
    if not condition:
        failures.append(message)
        unreal.log_error("editor_landscape_library: FAILED " + message)


def quiet_library_log(quiet):
    """A refusal logs an error, which the commandlet counts as a failure of the run (exit code 1), so the refusals are tested with that category silenced."""
    unreal.SystemLibrary.execute_console_command(None, "Log LogVestigeEditor {0}".format("Fatal" if quiet else "Log"))


def landscapes():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    return [actor for actor in actors if isinstance(actor, unreal.Landscape)]


def make_spec(layer_a, layer_b, heights=None, weights_a=None, weights_b=None):
    spec = unreal.VestigeLandscapeSpec()
    spec.set_editor_property("location", unreal.Vector(1000.0, 2000.0, 300.0))
    spec.set_editor_property("scale", unreal.Vector(100.0, 100.0, 100.0))
    spec.set_editor_property("components_x", COMPONENTS_X)
    spec.set_editor_property("components_y", COMPONENTS_Y)
    spec.set_editor_property("sections_per_component", 1)
    spec.set_editor_property("quads_per_section", QUADS)
    spec.set_editor_property("heights", heights if heights is not None else [FLAT] * VERTEX_COUNT)
    layers = []
    for info, weights in ((layer_a, weights_a), (layer_b, weights_b)):
        layer = unreal.VestigeLandscapeLayerSpec()
        layer.set_editor_property("layer_info", info)
        layer.set_editor_property("weights", weights)
        layers.append(layer)
    spec.set_editor_property("layers", layers)
    return spec


def test_layer_infos():
    first = LIBRARY.find_or_create_layer_info("Dust", TEMP_FOLDER, "LI_TestDust")
    check(first is not None, "a new layer info should be made")
    if first is None:
        return None, None
    check(str(first.get_editor_property("layer_name")) == "Dust", "a new layer info should carry its layer name")
    check(first.get_editor_property("blend_method") == unreal.LandscapeTargetLayerBlendMethod.PREMULTIPLIED_ALPHA_BLENDING,
          "a new layer info should use advanced weight blending")
    check(LIBRARY.find_or_create_layer_info("Dust", TEMP_FOLDER, "LI_TestDust") == first, "the same layer info should be found again")
    quiet_library_log(True)
    check(LIBRARY.find_or_create_layer_info("Rubble", TEMP_FOLDER, "LI_TestDust") is None, "a layer info with another layer name should be refused")
    check(LIBRARY.find_or_create_layer_info("Dust", "not a path", "LI_TestBad") is None, "a bad path should be refused")
    check(LIBRARY.find_or_create_layer_info("Dust", "/Engine/EngineMaterials", "DefaultMaterial") is None, "an asset that is not a layer info should be refused")
    quiet_library_log(False)
    second = LIBRARY.find_or_create_layer_info("Grass", TEMP_FOLDER, "LI_TestGrass")
    check(second is not None, "a second layer info should be made")
    return first, second


def trace_down(world, x, y):
    """Where a trace straight down through (x, y) meets the ground, or None. Import builds the heightfield collision, which blocks the visibility channel."""
    result = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, 5000.0), unreal.Vector(x, y, -5000.0), unreal.TraceTypeQuery.ECC_VISIBILITY,
        False, [], unreal.DrawDebugTrace.NONE, True)
    hit = result[-1] if isinstance(result, tuple) else result
    if hit is None or not hit.to_tuple()[0]:
        return None
    return hit.to_tuple()[5].z  # (blocking_hit, initial_overlap, time, distance, location, impact_point, ...)


def test_heights_land_where_specified(world):
    """The one raised vertex (RAISED_X, RAISED_Y) is where X runs fastest, not at the transposed place. Weight orientation is covered by the farm Landscape zone tests."""
    raised = trace_down(world, ORIGIN.x + RAISED_X * SPACING_CM, ORIGIN.y + RAISED_Y * SPACING_CM)
    check(raised is not None and abs(raised - (ORIGIN.z + RAISED_CM)) < TRACE_TOLERANCE_CM,
          "the raised vertex should be {0} cm up, a trace found {1}".format(ORIGIN.z + RAISED_CM, raised))
    transposed = trace_down(world, ORIGIN.x + RAISED_Y * SPACING_CM, ORIGIN.y + RAISED_X * SPACING_CM)
    check(transposed is not None and abs(transposed - ORIGIN.z) < TRACE_TOLERANCE_CM,
          "the transposed vertex should be flat ground at {0} cm, a trace found {1}".format(ORIGIN.z, transposed))


def test_creation(world, dust, grass):
    # Left half grass, right half dust, summing to 255 everywhere.
    weights_dust = [0 if (index % VERTS_X) < VERTS_X // 2 else WEIGHT_TOTAL for index in range(VERTEX_COUNT)]
    weights_grass = [WEIGHT_TOTAL - value for value in weights_dust]
    heights = [FLAT] * VERTEX_COUNT
    heights[RAISED_Y * VERTS_X + RAISED_X] = FLAT + RAISED_UNITS
    before = len(landscapes())
    landscape = LIBRARY.create_landscape(make_spec(dust, grass, heights=heights, weights_a=weights_dust, weights_b=weights_grass))
    check(landscape is not None, "a valid spec should make a Landscape")
    if landscape is None:
        return
    check(len(landscapes()) == before + 1, "one Landscape should have been added")
    components = landscape.get_components_by_class(unreal.LandscapeComponent)
    check(len(components) == COMPONENTS_X * COMPONENTS_Y, "the Landscape should have {0} components, has {1}".format(COMPONENTS_X * COMPONENTS_Y, len(components)))
    location = landscape.get_actor_location()
    check(abs(location.x - 1000.0) < 0.01 and abs(location.y - 2000.0) < 0.01 and abs(location.z - 300.0) < 0.01,
          "the Landscape should sit at the spec's corner, is at " + str(location))
    check(abs(landscape.get_actor_scale3d().x - 100.0) < 0.01, "the Landscape should have the spec's scale")
    check(landscape.get_editor_property("enable_nanite") in (False, True), "the Nanite flag should be readable")
    landscape.set_editor_property("enable_nanite", True)
    check(landscape.get_editor_property("enable_nanite") is True, "the script can turn Nanite on")
    names = sorted(str(name) for name in landscape.get_editor_property("target_layers").keys())
    check(names == ["Dust", "Grass"], "the Landscape should have a target layer per layer, has " + str(names))
    test_heights_land_where_specified(world)


def test_refusals(dust, grass):
    """Every refusal returns None and leaves no Landscape behind."""
    before = len(landscapes())
    good_weights = [WEIGHT_TOTAL, 0] * (VERTEX_COUNT // 2) + [WEIGHT_TOTAL] * (VERTEX_COUNT % 2)
    other_weights = [WEIGHT_TOTAL - value for value in good_weights]
    quiet_library_log(True)
    short = make_spec(dust, grass, heights=[FLAT] * (VERTEX_COUNT - 1), weights_a=good_weights, weights_b=other_weights)
    check(LIBRARY.create_landscape(short) is None, "too few heights should be refused")
    high = make_spec(dust, grass, heights=[65536] + [FLAT] * (VERTEX_COUNT - 1), weights_a=good_weights, weights_b=other_weights)
    check(LIBRARY.create_landscape(high) is None, "a height above 65535 should be refused")
    low = make_spec(dust, grass, heights=[-1] + [FLAT] * (VERTEX_COUNT - 1), weights_a=good_weights, weights_b=other_weights)
    check(LIBRARY.create_landscape(low) is None, "a negative height should be refused")
    under = list(other_weights)
    under[0] = 0 if other_weights[0] == 0 else other_weights[0] - 1
    under[1] = 0 if other_weights[1] == 0 else other_weights[1] - 1
    check(LIBRARY.create_landscape(make_spec(dust, grass, weights_a=good_weights, weights_b=under)) is None,
          "weights that don't add up to 255 should be refused")
    check(LIBRARY.create_landscape(make_spec(dust, grass, weights_a=good_weights, weights_b=other_weights[:-1])) is None,
          "a short weight array should be refused")
    check(LIBRARY.create_landscape(make_spec(dust, dust, weights_a=good_weights, weights_b=other_weights)) is None,
          "a layer given twice should be refused")
    check(LIBRARY.create_landscape(make_spec(dust, None, weights_a=good_weights, weights_b=other_weights)) is None,
          "a layer without a layer info should be refused")
    bad_size = make_spec(dust, grass, weights_a=good_weights, weights_b=other_weights)
    bad_size.set_editor_property("quads_per_section", 10)
    check(LIBRARY.create_landscape(bad_size) is None, "a section size the engine doesn't accept should be refused")
    quiet_library_log(False)
    check(len(landscapes()) == before, "a refused spec should leave no Landscape behind")


def main():
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    check(world is not None, "can't make a blank map")
    if world is not None:
        dust, grass = test_layer_infos()
        if dust is not None and grass is not None:
            test_refusals(dust, grass)
            test_creation(world, dust, grass)
    unreal.log("editor_landscape_library: {0} checks, {1} failed".format(checks, len(failures)))
    if failures:
        raise RuntimeError("editor_landscape_library: {0} check(s) failed: {1}".format(len(failures), "; ".join(failures)))


main()
