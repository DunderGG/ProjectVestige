# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import the title theme and the menu sounds, and make their sound class (Docs/Systems/14-Audio.md).

Run Art/Audio/make_title_music.py and Art/Audio/make_title_menu_sounds.py to regenerate the source WAVs.
With the editor closed and VestigeEditor built, run from the project directory in cmd.exe:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpTitleAudio.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Makes SCL_UI under SCL_Overall, imports S_Music_Title and the four S_UI_* waves, and sets the theme on BP_TitleHUD's music
component. SCL_Music must exist (SetUpFarmMusic.py), and so must BP_TitleHUD (SetUpTitle.py). Afterwards run
SetUpVolumeBuses.py, which puts SCL_UI on the volume sliders, and SetUpTitle.py, which sets the menu sounds on WBP_Title.
Safe to run again: it writes only what differs. Set VESTIGE_REIMPORT_AUDIO=1 to reimport the source WAVs.
"""

import math
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared


AUDIO_FOLDER = "/Game/Vestige/Audio"
MIX_FOLDER = AUDIO_FOLDER + "/Mix"
MUSIC_FOLDER = AUDIO_FOLDER + "/Music"
UI_FOLDER = AUDIO_FOLDER + "/UI"
TITLE_HUD = "/Game/Vestige/Blueprints/BP_TitleHUD"
EXPORT_FOLDER = os.path.join(unreal.Paths.project_dir(), "Art", "Export")
REIMPORT = os.environ.get("VESTIGE_REIMPORT_AUDIO") == "1"
DURATION_TOLERANCE_SECONDS = 0.001

THEME = "S_Music_Title"
THEME_SECONDS = 60.0
# Each menu sound and its length in seconds.
MENU_SOUNDS = {
    "S_UI_Navigate": 0.050,
    "S_UI_Confirm": 0.140,
    "S_UI_Back": 0.120,
    "S_UI_Refused": 0.180,
}


def log(message):
    Shared.log("SetUpTitleAudio", message)


def fail(message):
    Shared.fail("SetUpTitleAudio", message)


def save(asset):
    Shared.save(asset, log, fail)


def load_sound_class(name, maker):
    path = MIX_FOLDER + "/" + name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        fail(path + " is missing. Run " + maker + " first.")
    return Shared.load(path, fail)


def find_title_music():
    """BP_TitleHUD and the music component in its defaults."""
    if not unreal.EditorAssetLibrary.does_asset_exist(TITLE_HUD):
        fail(TITLE_HUD + " is missing. Run SetUpTitle.py first.")
    blueprint = Shared.load(TITLE_HUD, fail)
    component = unreal.get_default_object(blueprint.generated_class()).get_editor_property("music")
    if component is None:
        fail(TITLE_HUD + " has no music component")
    return blueprint, component


def set_up_ui_class():
    overall = load_sound_class("SCL_Overall", "SetUpAudio.py")
    path = MIX_FOLDER + "/SCL_UI"
    made = not unreal.EditorAssetLibrary.does_asset_exist(path)
    if made:
        ui_class = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "SCL_UI", MIX_FOLDER, unreal.SoundClass, unreal.SoundClassFactory())
    else:
        ui_class = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(ui_class, unreal.SoundClass):
        fail("Can't load or create " + path)

    children = list(overall.get_editor_property("child_classes"))
    added = ui_class not in children
    if added:
        overall.modify()
        overall.set_editor_property("child_classes", children + [ui_class])
    # The parent class isn't editable. Setting the parent's children sets it, and nothing repairs a mismatch on load.
    if ui_class.get_editor_property("parent_class") != overall:
        fail("SCL_UI's parent must be SCL_Overall")
    if added:
        save(overall)
    if added or made:
        save(ui_class)
    log("SCL_UI: parent " + ui_class.get_editor_property("parent_class").get_name())
    return ui_class


def set_up_wave(name, folder, channels, seconds, settings):
    exists = unreal.EditorAssetLibrary.does_asset_exist(folder + "/" + name)
    wave = Shared.import_wave(name, folder, os.path.join(EXPORT_FOLDER, name + ".wav"), REIMPORT, log, fail,
                              require_task_object=True)
    if not isinstance(wave, unreal.SoundWave):
        fail(name + " is not a SoundWave")
    found = (wave.get_editor_property("num_channels"), wave.get_editor_property("duration"))
    if found[0] != channels or not math.isclose(found[1], seconds, abs_tol=DURATION_TOLERANCE_SECONDS):
        fail(f"{name}: expected {channels} channel(s) and {seconds:.3f} s, got {found[0]} and {found[1]:.3f} s")

    settings = settings + (("attenuation_settings", None),)
    changes = Shared.set_properties_if_different(wave, settings)
    for property_name, value in settings:
        if wave.get_editor_property(property_name) != value:
            fail(f"Can't set {name} {property_name} to {value}")
    if changes or REIMPORT or not exists:
        save(wave)
    log(
        f"{name}: {wave.get_class().get_name()}, {found[0]} channel(s), {found[1]:.3f} s, "
        f"class {wave.get_editor_property('sound_class_object').get_name()}, "
        f"loading {wave.get_editor_property('loading_behavior')}, "
        f"compression {wave.get_editor_property('sound_asset_compression_type')}, "
        f"looping {wave.get_editor_property('looping')}, "
        f"virtualization {wave.get_editor_property('virtualization_mode')}, "
        f"attenuation {wave.get_editor_property('attenuation_settings')}"
    )
    return wave


def set_up_theme(music_class):
    return set_up_wave(THEME, MUSIC_FOLDER, 2, THEME_SECONDS, (
        ("sound_class_object", music_class),
        ("looping", True),
        ("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD),
        # The project's codec fades in the first few milliseconds of every pass, which breaks the loop's join.
        ("sound_asset_compression_type", unreal.SoundAssetCompressionType.PCM),
        # The default starts a silent loop over, so the theme would restart when the player raises Music from 0.
        ("virtualization_mode", unreal.VirtualizationMode.PLAY_WHEN_SILENT),
    ))


def set_up_menu_sounds(ui_class):
    for name, seconds in MENU_SOUNDS.items():
        set_up_wave(name, UI_FOLDER, 1, seconds, (
            ("sound_class_object", ui_class),
            ("looping", False),
            ("loading_behavior", unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD),
            ("sound_asset_compression_type", unreal.SoundAssetCompressionType.PROJECT_DEFINED),
        ))


def assign_theme(blueprint, component, theme):
    if Shared.set_properties_if_different(component, (("theme", theme),)):
        save(blueprint)
    if component.get_editor_property("theme") != theme:
        fail("Can't set the theme on " + TITLE_HUD)
    log("BP_TitleHUD theme: " + theme.get_path_name())


def main():
    # Everything the script needs from others first, so a missing part stops it before it writes anything.
    music_class = load_sound_class("SCL_Music", "SetUpFarmMusic.py")
    blueprint, component = find_title_music()
    set_up_menu_sounds(set_up_ui_class())
    assign_theme(blueprint, component, set_up_theme(music_class))
    log("done")


if __name__ == "__main__":
    main()
