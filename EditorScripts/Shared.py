# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Small helpers shared by Unreal Editor Python scripts."""

import os

import unreal


def load(path, fail=None):
	asset = unreal.EditorAssetLibrary.load_asset(path)
	if asset is None:
		message = "Can't load " + path
		if fail is None:
			raise RuntimeError(message)
		fail(message)
	return asset


def save(asset, log=None, fail=None, check_result=True):
	if check_result and not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
		message = "Can't save " + asset.get_path_name()
		if fail is None:
			raise RuntimeError(message)
		fail(message)
	if log is not None:
		log("saved " + asset.get_path_name())


def make_tag(name, is_valid=None, fail=None, editor_property=False):
	tag = unreal.GameplayTag()
	if editor_property:
		tag.set_editor_property("tag_name", name)
	else:
		tag.import_text('(TagName="{0}")'.format(name))
	if is_valid is not None and not is_valid(tag):
		if fail is None:
			raise RuntimeError("The tag manager doesn't know " + name)
		fail("The tag manager doesn't know " + name + "; build VestigeEditor first")
	return tag


def make_key(name):
	key = unreal.Key()
	key.set_editor_property("key_name", name)
	return key


def log(prefix, message):
	unreal.log(prefix + ": " + message)


def fail(prefix, message):
	unreal.log_error(prefix + ": " + message)
	raise RuntimeError(message)


def set_properties_if_different(asset, settings):
	changes = [(name, value) for name, value in settings if asset.get_editor_property(name) != value]
	if changes:
		asset.modify()
		for name, value in changes:
			asset.set_editor_property(name, value)
	return changes


def set_property_if_different(target, name, value):
	if target.get_editor_property(name) == value:
		return False
	target.set_editor_property(name, value)
	return True


def make_input_action(name, input_folder, mappable_name, display_name, description, log, save):
	path = input_folder + name
	if unreal.EditorAssetLibrary.does_asset_exist(path):
		log(name, "exists")
		return unreal.load_asset(path)
	tools = unreal.AssetToolsHelpers.get_asset_tools()
	action = tools.create_asset(name, input_folder[:-1], unreal.InputAction, unreal.InputAction_Factory())
	action.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
	action.set_editor_property("action_description", description)
	settings = unreal.new_object(unreal.PlayerMappableKeySettings, outer=action)
	settings.set_editor_property("name", mappable_name)
	settings.set_editor_property("display_name", display_name)
	action.set_editor_property("player_mappable_key_settings", settings)
	save(action)
	return action


def map_input_keys(context, action, key_names, has_mapping, make_key, log):
	changed = False
	for key_name in key_names:
		if has_mapping(context, action, key_name):
			log(context.get_name(), action.get_name(), key_name, "already mapped")
			continue
		context.map_key(action, make_key(key_name))
		log(context.get_name(), "maps", action.get_name(), "to", key_name)
		changed = True
	return changed


def import_wave(name, destination, source_file, reimport, log, fail, require_task_object=False,
				log_existing=True):
	path = destination + "/" + name
	if unreal.EditorAssetLibrary.does_asset_exist(path) and not reimport:
		if log_existing:
			log(path + " exists")
		return load(path, fail)
	if not os.path.isfile(source_file):
		fail("Can't find " + source_file)
	if not unreal.EditorAssetLibrary.does_directory_exist(destination):
		unreal.EditorAssetLibrary.make_directory(destination)
	task = create_asset_import_task(source_file, destination, name)
	unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
	wave = unreal.EditorAssetLibrary.load_asset(path)
	if wave is None or not isinstance(wave, unreal.SoundWave):
		fail("Importing " + source_file + " didn't give a SoundWave at " + path)
	if require_task_object and wave not in task.get_objects():
		fail("Importing " + source_file + " didn't give a SoundWave at " + path)
	log("imported " + path)
	return wave

def create_asset_import_task(source_file, destination, name, save=True):
	task = unreal.AssetImportTask()
	for property_name, value in (("filename", source_file), ("destination_path", destination),
							 ("destination_name", name), ("automated", True), ("replace_existing", True),
							 ("replace_existing_settings", True), ("save", save)):
		task.set_editor_property(property_name, value)
	return task


__all__ = (
	"create_asset_import_task",
	"fail",
	"import_wave",
	"load",
	"log",
	"make_input_action",
	"make_key",
	"make_tag",
	"map_input_keys",
	"save",
	"set_properties_if_different",
	"set_property_if_different",
)


