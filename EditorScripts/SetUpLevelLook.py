# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the farm's lighting and look (Docs/Systems/29-Lighting.md), headless, with the editor closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpLevelLook.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

1. BP_LevelLook (/Game/Vestige/Lighting, parent Actor): one PostProcessComponent, "LevelLook", unbound, priority 0, weight 1, that
   overrides only the auto-exposure method (histogram), the exposure range (when MIN_EV100 and MAX_EV100 are set), the two
   adaptation speeds and the vignette. Every other override is cleared.
2. L_Farm: places one BP_LevelLook if the map has none; the sun gets no light shafts and no cloud shadows; the sky light shows a
   solid black lower hemisphere; the height fog sits on the floor, thin, with no colour of its own (the sky atmosphere colours
   it), no volumetric fog and no second layer; the placed AVestigeSkyLighting keeps the class default NightExposureBias.

A rerun writes only what differs and saves the Blueprint and the map only when something changed. Every value it changes is logged
as "old -> new". It stops without saving when the map holds a post-process volume or component it doesn't own that would fight the
look. Every line it prints starts with "SetUpLevelLook:".
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared  # noqa: E402

LEVEL_LOOK_FOLDER = "/Game/Vestige/Lighting"
LEVEL_LOOK_NAME = "BP_LevelLook"
LEVEL_LOOK_PATH = LEVEL_LOOK_FOLDER + "/" + LEVEL_LOOK_NAME
COMPONENT_NAME = "LevelLook"
MAP_PATH = "/Game/Maps/L_Farm"
OUTLINER_FOLDER = "Lighting"
PLACE_HEIGHT_CM = 500.0

# The exposure range in EV100, measured 2026-12-11 at High with Tools/BeautyShots/look_check.json's console lines (Visualize HDR's
# Average Scene EV100): noon outside 0.1 (0.12 and 0.16), 22:00 -5.9, 02:00 -5.7, inside at noon -1.0. Max is noon + 1. The usual
# floor, noon - 3 (-2.9), would darken the night by more than the old bias did (the rule asked for a bias of +0.5), so the floor is
# the brighter night's scene EV + 2 (-3.7) and NightExposureBias is the value that matches the old night's picture (mean
# luminance of the 22:00 still outside, 18.4 before): -1.0 gives 17.0, -0.5 gave 21.5. Retune both after a lighting change
# (Systems/29-Lighting.md, Exposure).
MIN_EV100 = -3.7
MAX_EV100 = 1.1
EXPOSURE_SPEED_UP = 3.0
EXPOSURE_SPEED_DOWN = 1.0
VIGNETTE = 0.25
FOG_DENSITY = 0.011
FOG_HEIGHT_FALLOFF = 0.2

BLACK = unreal.LinearColor(0.0, 0.0, 0.0, 1.0)
WHITE = unreal.LinearColor(1.0, 1.0, 1.0, 1.0)


def log(message):
    Shared.log("SetUpLevelLook", message)


def fail(message):
    Shared.fail("SetUpLevelLook", message)


def look_overrides(min_ev100=None, max_ev100=None):
    """The post-process settings the look overrides, as (property name, value), and nothing else."""
    wanted = [
        ("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM),
        ("auto_exposure_speed_up", EXPOSURE_SPEED_UP),
        ("auto_exposure_speed_down", EXPOSURE_SPEED_DOWN),
        ("vignette_intensity", VIGNETTE),
    ]
    if min_ev100 is not None:
        wanted.append(("auto_exposure_min_brightness", float(min_ev100)))
    if max_ev100 is not None:
        wanted.append(("auto_exposure_max_brightness", float(max_ev100)))
    return wanted


def stray_overrides(names, wanted_names):
    """The override flags (python names start with "override_") that are not for a wanted property."""
    wanted_flags = {"override_" + name for name in wanted_names}
    return sorted(name for name in names if name.startswith("override_") and name not in wanted_flags)


def differs(current, wanted):
    if isinstance(wanted, float):
        return abs(float(current) - wanted) > 1e-4
    if isinstance(wanted, unreal.LinearColor):
        return any(abs(getattr(current, channel) - getattr(wanted, channel)) > 1e-4 for channel in "rgba")
    return current != wanted


class Changes:
    """Counts and logs every value written, so the caller knows whether to save."""

    def __init__(self):
        self.count = 0

    def set(self, target, name, wanted, label):
        current = target.get_editor_property(name)
        if not differs(current, wanted):
            return
        target.set_editor_property(name, wanted)
        self.count += 1
        log("%s: %s -> %s" % (label, current, wanted))


def apply_look_settings(component, changes, label):
    """Writes the look's overrides on a PostProcessComponent (a template or a placed one) and clears every other override."""
    settings = component.get_editor_property("settings")
    wanted = look_overrides(MIN_EV100, MAX_EV100)
    wanted_names = [name for name, _value in wanted]
    for flag in stray_overrides(dir(settings), wanted_names):
        if settings.get_editor_property(flag):
            settings.set_editor_property(flag, False)
            changes.count += 1
            log("%s: %s true -> false" % (label, flag))
    for name, value in wanted:
        if not settings.get_editor_property("override_" + name):
            settings.set_editor_property("override_" + name, True)
            changes.count += 1
            log("%s: override_%s false -> true" % (label, name))
        current = settings.get_editor_property(name)
        if differs(current, value):
            settings.set_editor_property(name, value)
            changes.count += 1
            log("%s: %s %s -> %s" % (label, name, current, value))
    component.set_editor_property("settings", settings)


def get_blueprint():
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL_LOOK_PATH):
        return Shared.load(LEVEL_LOOK_PATH, fail), False
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.Actor)
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        LEVEL_LOOK_NAME, LEVEL_LOOK_FOLDER, unreal.Blueprint, factory)
    if blueprint is None:
        fail("Can't create " + LEVEL_LOOK_PATH)
    log("made " + LEVEL_LOOK_PATH)
    return blueprint, True


def find_component_template(blueprint):
    """Returns the Blueprint's PostProcessComponent template, adding it under the root when missing."""
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    library = unreal.SubobjectDataBlueprintFunctionLibrary
    root_handle = None
    for handle in subsystem.k2_gather_subobject_data_for_blueprint(blueprint):
        data = subsystem.k2_find_subobject_data_from_handle(handle)
        obj = library.get_associated_object(data)
        if isinstance(obj, unreal.PostProcessComponent):
            return obj, False
        if root_handle is None:
            root_handle = handle
    params = unreal.AddNewSubobjectParams(parent_handle=root_handle, new_class=unreal.PostProcessComponent,
                                          blueprint_context=blueprint)
    handle, reason = subsystem.add_new_subobject(params)
    if not library.is_handle_valid(handle):
        fail("Can't add the post-process component: " + str(reason))
    subsystem.rename_subobject(handle, COMPONENT_NAME)
    log("added the " + COMPONENT_NAME + " post-process component")
    return library.get_associated_object(subsystem.k2_find_subobject_data_from_handle(handle)), True


def set_up_blueprint():
    blueprint, made = get_blueprint()
    component, added = find_component_template(blueprint)
    changes = Changes()
    if made or added:
        changes.count += 1
    label = LEVEL_LOOK_NAME
    changes.set(component, "unbound", True, label + " unbound")
    changes.set(component, "priority", 0.0, label + " priority")
    changes.set(component, "blend_weight", 1.0, label + " blend_weight")
    apply_look_settings(component, changes, label)
    if changes.count:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        Shared.save(blueprint, log, fail)
    else:
        log(LEVEL_LOOK_NAME + " already matches")
    return blueprint


def one_of(actors, actor_class, label):
    found = [actor for actor in actors if isinstance(actor, actor_class)]
    if len(found) != 1:
        fail("L_Farm has %d %s, expected exactly 1" % (len(found), label))
    return found[0]


def conflict_with_the_look(is_volume, unbound, overrides_bias):
    """Why a post-process volume or component the script doesn't own would fight the look, or None."""
    if is_volume and unbound:
        return "is an unbound PostProcessVolume; remove it by hand or say so"
    if overrides_bias:
        return "overrides the exposure bias; the night's bias belongs to the sky lighting"
    return None


def check_nothing_fights_the_look(actors):
    """Stops when a post-process volume (bound or not) or component the script doesn't own would override the look or the night's bias."""
    for actor in actors:
        if isinstance(actor, unreal.PostProcessVolume):
            settings = actor.get_editor_property("settings")
            reason = conflict_with_the_look(True, actor.get_editor_property("unbound"),
                                            settings.get_editor_property("override_auto_exposure_bias"))
            if reason:
                fail("%s %s" % (actor.get_name(), reason))
        if actor.get_class().get_name() in (LEVEL_LOOK_NAME + "_C",) or isinstance(actor, unreal.VestigeSkyLighting):
            continue
        for component in actor.get_components_by_class(unreal.PostProcessComponent):
            settings = component.get_editor_property("settings")
            reason = conflict_with_the_look(False, False, settings.get_editor_property("override_auto_exposure_bias"))
            if reason:
                fail("%s %s" % (actor.get_name(), reason))


def place_level_look(blueprint, actors, subsystem, grid, changes):
    placed = [actor for actor in actors if actor.get_class() == blueprint.generated_class()]
    if len(placed) > 1:
        fail("L_Farm has %d BP_LevelLook actors, expected 1" % len(placed))
    if placed:
        return placed[0]
    where = grid.get_actor_location() + unreal.Vector(0.0, 0.0, PLACE_HEIGHT_CM)
    actor = subsystem.spawn_actor_from_class(blueprint.generated_class(), where)
    if actor is None:
        fail("Can't spawn BP_LevelLook")
    actor.set_actor_label(LEVEL_LOOK_NAME)
    actor.set_folder_path(OUTLINER_FOLDER)
    changes.count += 1
    log("placed BP_LevelLook at %s" % where)
    return actor


def set_up_sun(sun, changes):
    light = sun.get_component_by_class(unreal.DirectionalLightComponent)
    for name in ("enable_light_shaft_occlusion", "enable_light_shaft_bloom", "cast_cloud_shadows"):
        changes.set(light, name, False, "sun " + name)


def set_up_sky_light(sky, changes):
    light = sky.get_component_by_class(unreal.SkyLightComponent)
    changes.set(light, "lower_hemisphere_is_black", True, "sky light lower_hemisphere_is_black")
    changes.set(light, "lower_hemisphere_color", BLACK, "sky light lower_hemisphere_color")
    for name in ("real_time_capture", "cast_shadows"):
        if not light.get_editor_property(name):
            fail("The sky light's %s is off; the guide needs it on" % name)
    if light.get_editor_property("mobility") != unreal.ComponentMobility.MOVABLE:
        fail("The sky light is not movable; the guide needs a movable, real-time-captured sky light")


def set_up_fog(fog, grid, changes):
    where = fog.get_actor_location()
    floor_z = grid.get_actor_location().z
    if abs(where.z - floor_z) > 1e-3:
        fog.set_actor_location(unreal.Vector(where.x, where.y, floor_z), False, True)
        changes.count += 1
        log("fog Z %s -> %s" % (where.z, floor_z))
    component = fog.get_editor_property("component")
    changes.set(component, "fog_density", FOG_DENSITY, "fog density")
    changes.set(component, "fog_height_falloff", FOG_HEIGHT_FALLOFF, "fog height falloff")
    changes.set(component, "fog_inscattering_luminance", BLACK, "fog inscattering")
    changes.set(component, "directional_inscattering_luminance", BLACK, "fog directional inscattering")
    changes.set(component, "sky_atmosphere_ambient_contribution_color_scale", WHITE, "fog sky ambient scale")
    changes.set(component, "enable_volumetric_fog", False, "fog volumetric")
    second = component.get_editor_property("second_fog_data")
    if differs(second.get_editor_property("fog_density"), 0.0):
        old = second.get_editor_property("fog_density")
        second.set_editor_property("fog_density", 0.0)
        component.set_editor_property("second_fog_data", second)
        changes.count += 1
        log("fog second layer density %s -> 0.0" % old)


def reset_night_bias(sky_lighting, changes):
    default = unreal.get_default_object(unreal.VestigeSkyLighting).get_editor_property("night_exposure_bias")
    changes.set(sky_lighting, "night_exposure_bias", default, "VestigeSkyLighting night_exposure_bias")


def set_up_map(blueprint):
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        fail("Can't load " + MAP_PATH)
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = list(subsystem.get_all_level_actors())
    check_nothing_fights_the_look(actors)
    changes = Changes()
    grid = one_of(actors, unreal.FarmGrid, "farm grids")
    place_level_look(blueprint, actors, subsystem, grid, changes)
    actors = list(subsystem.get_all_level_actors())
    set_up_sun(one_of(actors, unreal.DirectionalLight, "directional lights"), changes)
    set_up_sky_light(one_of(actors, unreal.SkyLight, "sky lights"), changes)
    set_up_fog(one_of(actors, unreal.ExponentialHeightFog, "height fogs"), grid, changes)
    reset_night_bias(one_of(actors, unreal.VestigeSkyLighting, "sky lightings"), changes)
    if changes.count:
        if not unreal.EditorLoadingAndSavingUtils.save_current_level():
            fail("Can't save " + MAP_PATH)
        log("saved " + MAP_PATH)
    else:
        log(MAP_PATH + " already matches")


def main():
    set_up_map(set_up_blueprint())
    log("done")


if __name__ == "__main__":
    main()
