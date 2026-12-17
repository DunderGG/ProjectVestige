# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Editor test for UVestigeWidgetAuthoringLibrary (WrapRootWidget, CreateOpacityPulse). Run headless after
building VestigeEditor, from the project folder in PowerShell:

    $Project = (Resolve-Path "Vestige.uproject").Path
    $Script = (Resolve-Path "EditorScripts/Tests/editor_widget_authoring.py").Path
    & "<UE 5.8>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $Project -run=pythonscript "-script=`"$Script`"" `
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash -abslog="<some folder>/editor_widget_authoring.log"

It exits non-zero when a check fails and prints one summary line. In UE 5.8, `create_asset` returned None when this
WidgetBlueprintFactory fixture used `/Temp/`, so the test uses the mounted `/Game/Vestige/Temp_WidgetAuthoringTest_<guid>`
path. It is a unique temporary unsaved test asset, not a production asset; the script deletes only that exact asset path
in its finally block. The test is named without the test_ prefix so the stand-in Python runner does not pick it up.
"""

import gc
import uuid

import unreal


LIBRARY = unreal.VestigeWidgetAuthoringLibrary
TEMP_PREFIX = "/Game/Vestige/Temp_WidgetAuthoringTest_" + uuid.uuid4().hex
ASSET_NAME = "WBP_WrapRootTest"
ASSET_PATH = TEMP_PREFIX + "/" + ASSET_NAME
WRAPPER_NAME = "TestRootWrapper"
AUTO_WIDGET_VARIABLE_PROPERTIES = (
    "authorize_automatic_widget_variable_creation",
    "b_authorize_automatic_widget_variable_creation",
    "bAuthorizeAutomaticWidgetVariableCreation",
)

checks = 0
failures = []
fixture_asset_created = False
fixture_object_path = None
fixture_asset_path = None


def check(condition, message):
    global checks
    checks += 1
    if not condition:
        failures.append(message)
        unreal.log_error("editor_widget_authoring: FAILED " + message)


def quiet_library_log(quiet):
    """Intentional refusal logs otherwise make the commandlet report an error."""
    level = "Fatal" if quiet else "Log"
    unreal.SystemLibrary.execute_console_command(None, "Log LogVestigeEditor " + level)


def has_generated_widget_variable(blueprint, variable_name):
    """Check compiled Blueprint reflection instead of its editor-only variable array."""
    generated_class = blueprint.generated_class()
    if generated_class is None:
        return False, "the Blueprint has no generated class"

    defaults = unreal.get_default_object(generated_class)
    if defaults is None:
        return False, "the generated class has no default object"

    try:
        defaults.get_editor_property(variable_name)
    except Exception as error:
        return False, repr(error)
    return True, ""


def get_widget_variable_flag(widget):
    """Use the Pythonized property name, then the exact C++ UPROPERTY name."""
    errors = []
    for property_name in ("is_variable", "bIsVariable"):
        try:
            return bool(widget.get_editor_property(property_name)), ""
        except Exception as error:
            errors.append("{0}: {1}".format(property_name, repr(error)))
    return None, "; ".join(errors)


def try_disable_automatic_widget_variables(settings):
    errors = []
    for property_name in AUTO_WIDGET_VARIABLE_PROPERTIES:
        try:
            original_value = settings.get_editor_property(property_name)
        except Exception as error:
            errors.append("{0}: {1}".format(property_name, repr(error)))
            continue

        try:
            settings.set_editor_property(property_name, False)
            if settings.get_editor_property(property_name) is False:
                return property_name, original_value, "", ""
            errors.append(property_name + ": setter did not change the setting to false")
        except Exception as error:
            errors.append("{0} setter: {1}".format(property_name, repr(error)))

        try:
            settings.set_editor_property(property_name, original_value)
            if settings.get_editor_property(property_name) != original_value:
                return None, None, "; ".join(errors), "restoring {0} did not restore its original value".format(property_name)
        except Exception as error:
            return None, None, "; ".join(errors), "restoring {0} failed: {1}".format(property_name, repr(error))

    return None, None, "; ".join(errors), ""


def test_wrap_and_repeat(blueprint, tree, original_root, marker):
    settings = None
    setting_property_name = None
    original_auto_variable_setting = None
    wrapper = None
    try:
        try:
            settings_class = unreal.load_class(None, "/Script/Engine.UserInterfaceSettings")
            if settings_class is None:
                raise RuntimeError("could not load /Script/Engine.UserInterfaceSettings")
            settings = unreal.get_default_object(settings_class)
            if settings is None:
                raise RuntimeError("could not get the UUserInterfaceSettings default object")
            setting_property_name, original_auto_variable_setting, override_error, restore_error = \
                try_disable_automatic_widget_variables(settings)
            if restore_error:
                check(False, "could not restore the automatic widget-variable setting after an unsuccessful override: " + restore_error)
            if override_error:
                unreal.log_warning(
                    "editor_widget_authoring: UE 5.8 Python could not override "
                    "UUserInterfaceSettings.bAuthorizeAutomaticWidgetVariableCreation through "
                    "{0}: {1}. Continuing with the current in-memory default; the generated-class "
                    "property assertion remains required.".format(
                        ", ".join(AUTO_WIDGET_VARIABLE_PROPERTIES), override_error))
        except Exception as error:
            unreal.log_warning(
                "editor_widget_authoring: UE 5.8 Python could not access "
                "UUserInterfaceSettings.bAuthorizeAutomaticWidgetVariableCreation: {0}. "
                "Continuing with the current in-memory default; the generated-class property "
                "assertion remains required. A scoped C++ test override is the safe alternative.".format(repr(error)))

        wrapper = LIBRARY.wrap_root_widget(blueprint, unreal.CanvasPanel, WRAPPER_NAME)
    finally:
        if settings is not None and setting_property_name is not None:
            try:
                settings.set_editor_property(setting_property_name, original_auto_variable_setting)
                restored_setting = settings.get_editor_property(setting_property_name)
                check(restored_setting == original_auto_variable_setting,
                      "the automatic widget-variable setting should be restored in memory")
            except Exception as error:
                check(False, "could not restore the in-memory automatic widget-variable setting: " + repr(error))

    check(isinstance(wrapper, unreal.CanvasPanel), "a valid panel should wrap the current root")
    if not isinstance(wrapper, unreal.CanvasPanel):
        return None

    check(wrapper.get_name() == WRAPPER_NAME, "the wrapper should have the requested stable name")
    check(wrapper.get_children_count() == 1, "the wrapper should contain exactly the original root")
    check(wrapper.get_child_at(0) == original_root, "the original root should remain the wrapper's child")
    check(original_root.slot is not None, "the original root should receive a parent slot after wrapping")
    check(unreal.find_object(tree, "TestMarker") == marker, "the original root's existing child should be preserved")
    wrapper_is_variable, variable_flag_error = get_widget_variable_flag(wrapper)
    if wrapper_is_variable is None:
        unreal.log_warning("editor_widget_authoring: UE Python does not expose UWidget.bIsVariable: " + variable_flag_error)
    else:
        check(wrapper_is_variable, "the wrapper should be marked as a Blueprint variable")

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    check("UPTODATE" in status, "the wrapped Blueprint should compile cleanly, status is " + status)
    has_wrapper_variable, variable_error = has_generated_widget_variable(blueprint, WRAPPER_NAME)
    check(has_wrapper_variable,
          "the renamed wrapper should be registered as a generated Blueprint variable: " + variable_error)

    repeated = LIBRARY.wrap_root_widget(blueprint, unreal.CanvasPanel, WRAPPER_NAME)
    check(repeated == wrapper, "a repeated call should return the same wrapper")
    check(wrapper.get_children_count() == 1, "a repeated call should not add another wrapper")
    check(wrapper.get_child_at(0) == original_root, "a repeated call should preserve the original root child")
    return wrapper


def test_refusals(blueprint, tree, original_root, marker, wrapper):
    collision_class = unreal.Overlay if not isinstance(original_root, unreal.Overlay) else unreal.CanvasPanel
    quiet_library_log(True)
    try:
        collision = LIBRARY.wrap_root_widget(blueprint, collision_class, original_root.get_name())
        check(collision is None, "using the current root's name for an incompatible wrapper should be refused")
        check(original_root.slot is not None, "a refused root-name collision should leave the wrapped root parented as before")
        check(wrapper.get_child_at(0) == original_root, "a refused root-name collision should leave root identity unchanged")
        check(unreal.find_object(tree, "TestMarker") == marker, "a refused root-name collision should preserve descendants")

        invalid_name = LIBRARY.wrap_root_widget(blueprint, unreal.CanvasPanel, "")
        check(invalid_name is None, "an empty wrapper name should be refused")
        check(wrapper.get_children_count() == 1, "an invalid name should leave the root hierarchy unchanged")
        check(wrapper.get_child_at(0) == original_root, "an invalid name should preserve the original root")

        invalid_class = LIBRARY.wrap_root_widget(blueprint, unreal.PanelWidget, "AbstractWrapper")
        check(invalid_class is None, "the abstract panel base class should be refused")
        check(wrapper.get_children_count() == 1, "an invalid panel class should leave the root hierarchy unchanged")
        check(wrapper.get_child_at(0) == original_root, "an invalid panel class should preserve the original root")

        duplicate_name = LIBRARY.wrap_root_widget(blueprint, unreal.CanvasPanel, "TestMarker")
        check(duplicate_name is None, "a name already used by a descendant should be refused")
        check(wrapper.get_children_count() == 1, "a descendant-name collision should leave the root hierarchy unchanged")
        check(wrapper.get_child_at(0) == original_root, "a descendant-name collision should preserve the original root")
    finally:
        quiet_library_log(False)


def pulse_keys(blueprint, animation_name):
    """Return (the animation, [(frame, value)]) read back from the Blueprint. The animation is None when absent."""
    animation = unreal.find_object(blueprint, animation_name)
    if animation is None:
        return None, []
    keys = []
    for binding in unreal.MovieSceneSequenceExtensions.get_bindings(animation):
        for track in unreal.MovieSceneBindingExtensions.get_tracks(binding):
            for section in unreal.MovieSceneTrackExtensions.get_sections(track):
                for channel in unreal.MovieSceneSectionExtensions.get_all_channels(section):
                    keys.extend((key.get_time().frame_number.value, key.get_value()) for key in channel.get_keys())
    return animation, keys


def test_opacity_pulse(blueprint, widget):
    name = "TestPulse"
    created = LIBRARY.create_opacity_pulse(blueprint, name, widget.get_name(), 2.0, 0.1)
    check(created, "a valid opacity pulse should be created")
    animation, keys = pulse_keys(blueprint, name)
    check(animation is not None and len(keys) == 3, "the pulse should have an animation with three keys, has {0}".format(len(keys)))
    if len(keys) == 3:
        check(keys[0][0] == 0 and abs(keys[0][1] - 1.0) < 0.001, "the pulse should start at full opacity")
        check(abs(keys[1][1] - 0.1) < 0.001, "the middle key should hold the lowest opacity")
        check(keys[2][0] == 2 * keys[1][0] and abs(keys[2][1] - 1.0) < 0.001,
              "the pulse should return to full opacity after the requested duration")
        first_end = keys[2][0]

    retimed = LIBRARY.create_opacity_pulse(blueprint, name, widget.get_name(), 1.0, 0.5)
    check(retimed, "a repeated call should retime the existing pulse")
    retimed_animation, retimed_keys = pulse_keys(blueprint, name)
    check(retimed_animation == animation and len(retimed_keys) == 3, "retiming should keep the animation and replace its keys")
    if len(keys) == 3 and len(retimed_keys) == 3:
        check(abs(retimed_keys[1][1] - 0.5) < 0.001, "retiming should apply the new lowest opacity")
        check(retimed_keys[2][0] * 2 == first_end, "retiming to half the length should halve the last key's frame")

    other = LIBRARY.add_named_widget(blueprint, unreal.TextBlock, "TestOtherMarker", widget.get_parent())
    check(other is not None, "could not add a second widget for the retime refusal")

    quiet_library_log(True)
    try:
        check(not LIBRARY.create_opacity_pulse(blueprint, "BadPulse", widget.get_name(), 61.0, 0.1), "a duration over 60 s should be refused")
        check(not LIBRARY.create_opacity_pulse(blueprint, "BadPulse", widget.get_name(), 1.0, -0.1), "a negative lowest opacity should be refused")
        if other is not None:
            check(not LIBRARY.create_opacity_pulse(blueprint, name, other.get_name(), 1.0, 0.5),
                  "retiming a pulse through a different widget should be refused")
        check(not LIBRARY.create_opacity_pulse(blueprint, "BadPulse", widget.get_name(), 0.0, 0.1), "a zero duration should be refused")
        check(not LIBRARY.create_opacity_pulse(blueprint, "BadPulse", widget.get_name(), 1.0, 1.0), "a lowest opacity of 1 should be refused")
        check(not LIBRARY.create_opacity_pulse(blueprint, "BadPulse", "NoSuchWidget", 1.0, 0.1), "a missing widget should be refused")
        check(not LIBRARY.create_opacity_pulse(blueprint, "WidgetTree", widget.get_name(), 1.0, 0.1),
              "a name used by another object of the Blueprint should be refused")
    finally:
        quiet_library_log(False)
    refused_animation, _ = pulse_keys(blueprint, "BadPulse")
    check(refused_animation is None, "a refused pulse should not leave an animation behind")


def exercise_fixture():
    global fixture_asset_created
    global fixture_object_path
    global fixture_asset_path

    try:
        factory = unreal.WidgetBlueprintFactory()
        factory.set_editor_property("parent_class", unreal.UserWidget)
        blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            ASSET_NAME, TEMP_PREFIX, unreal.WidgetBlueprint, factory
        )
        check(blueprint is not None, "could not create the temporary Widget Blueprint fixture")
        if blueprint is None:
            return

        fixture_object_path = blueprint.get_path_name()
        expected_object_path = ASSET_PATH + "." + ASSET_NAME
        check(fixture_object_path == expected_object_path,
              "the created Blueprint path should be {0}, is {1}".format(expected_object_path, fixture_object_path))
        if fixture_object_path != expected_object_path:
            return
        fixture_asset_path = fixture_object_path.partition(".")[0]
        check(fixture_asset_path == ASSET_PATH, "the recorded asset path should match this unique fixture package")
        if fixture_asset_path != ASSET_PATH:
            return
        fixture_asset_created = True

        tree = unreal.load_object(None, ASSET_PATH + "." + ASSET_NAME + ":WidgetTree")
        check(tree is not None, "could not load the temporary WidgetTree")
        if tree is None:
            return

        original_root = LIBRARY.add_named_widget(blueprint, unreal.CanvasPanel, "TestRoot", None)
        check(original_root is not None, "could not add a named CanvasPanel root to the empty WidgetTree")
        if original_root is None:
            return
        check(original_root.slot is None, "the newly created root should not have a parent slot")

        marker = LIBRARY.add_named_widget(blueprint, unreal.TextBlock, "TestMarker", original_root)
        check(marker is not None, "could not add a marker child to the temporary root")
        if marker is None:
            return

        # A colliding name must fail before the root is wrapped or renamed.
        quiet_library_log(True)
        try:
            incompatible = unreal.Overlay if not isinstance(original_root, unreal.Overlay) else unreal.CanvasPanel
            refused = LIBRARY.wrap_root_widget(blueprint, incompatible, original_root.get_name())
            check(refused is None, "an incompatible wrapper using the root's name should be refused")
        finally:
            quiet_library_log(False)
        check(original_root.slot is None, "a refused root-name collision should leave the original root unparented")
        check(original_root.get_children_count() == 1 and original_root.get_child_at(0) == marker,
              "a refused root-name collision should preserve its original child hierarchy")

        wrapper = test_wrap_and_repeat(blueprint, tree, original_root, marker)
        if wrapper is not None:
            test_refusals(blueprint, tree, original_root, marker, wrapper)
            test_opacity_pulse(blueprint, marker)
    except Exception as error:
        check(False, "unexpected editor exception: " + repr(error))


def cleanup_fixture():
    if not fixture_asset_created:
        return

    expected_object_path = ASSET_PATH + "." + ASSET_NAME
    is_exact_fixture_path = fixture_object_path == expected_object_path and fixture_asset_path == ASSET_PATH
    is_unique_mounted_prefix = TEMP_PREFIX.startswith("/Game/Vestige/Temp_WidgetAuthoringTest_")
    if not is_exact_fixture_path or not is_unique_mounted_prefix:
        check(False, "refusing cleanup outside this test's unique mounted fixture path")
        return

    try:
        gc.collect()
        removed = unreal.EditorAssetLibrary.delete_asset(fixture_asset_path)
        check(removed, "could not delete the temporary fixture asset " + fixture_asset_path)
    except Exception as error:
        check(False, "could not clean up temporary fixture " + fixture_asset_path + ": " + repr(error))


def main():
    try:
        exercise_fixture()
    finally:
        # exercise_fixture returns before deletion so its Blueprint, WidgetTree and widget references are released.
        cleanup_fixture()

    unreal.log("editor_widget_authoring: {0} checks, {1} failed".format(checks, len(failures)))
    if failures:
        raise RuntimeError("editor_widget_authoring: {0} check(s) failed: {1}".format(len(failures), "; ".join(failures)))


main()
