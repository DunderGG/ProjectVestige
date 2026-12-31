# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Small helpers shared by Unreal Editor Python scripts."""

import os
import time
import traceback

import unreal

EDITOR_START_SECONDS = 4.0  # an off-screen editor runs a script before it has finished starting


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


def check_material_compiles(material, fail):
	"""Recompiles the material and fails when it has errors, or when nothing was compiled at all."""
	errors = list(unreal.MaterialEditingLibrary.recompile_material(material))
	if errors:
		fail(material.get_name() + " doesn't compile: " + "; ".join(errors))
	# With -nullrhi nothing compiles and no error is reported, so no errors alone proves nothing.
	statistics = unreal.MaterialEditingLibrary.get_statistics(material)
	if statistics.get_editor_property("num_pixel_shader_instructions") == 0:
		fail(material.get_name() + " wasn't compiled; run with -AllowCommandletRendering, not -nullrhi")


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


def run_and_quit(work, prefix):
	"""For a script run with -ExecCmds in an off-screen editor: calls work once the editor has started, then closes the editor.

	It closes the editor after an error too, so nothing keeps running. The log says which of the two it was."""
	ready_at = time.time() + EDITOR_START_SECONDS
	state = {"has_run": False}

	def tick(_delta):
		if state["has_run"] or time.time() < ready_at:
			return
		state["has_run"] = True  # the work can make Slate tick again
		try:
			unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
			work()
		except Exception:
			unreal.log_error(prefix + ": FAILED: " + traceback.format_exc())
		finally:
			unreal.SystemLibrary.quit_editor()

	unreal.register_slate_post_tick_callback(tick)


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


def srgb_to_linear(hex_color, fail=None):
	"""A colour written as sRGB hex ("FFE0A8"), as linear (r, g, b)."""
	if len(hex_color) != 6:
		message = "Not an RRGGBB colour: " + hex_color
		if fail is None:
			raise RuntimeError(message)
		fail(message)
	result = []
	for i in range(3):
		c = int(hex_color[2 * i:2 * i + 2], 16) / 255.0
		result.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
	return tuple(result)


class FunctionGraph:
	"""Adds nodes to a material function and connects them, failing on the first connection the library refuses.

	scalars maps a scalar parameter's name to its default; group is the parameter group scalar() puts them in.
	"""

	def __init__(self, function, fail, scalars, group):
		self.function = function
		self.fail = fail
		self.scalars = scalars
		self.group = group

	def node(self, expression_class, x, y, comment=None, **properties):
		expression = unreal.MaterialEditingLibrary.create_material_expression_in_function(
			self.function, expression_class, x, y)
		if expression is None:
			self.fail("Can't create " + expression_class.__name__)
		for name, value in properties.items():
			expression.set_editor_property(name, value)
		if comment:
			expression.set_editor_property("desc", comment)
		return expression

	def connect(self, source, target, target_input="", source_output=""):
		if not unreal.MaterialEditingLibrary.connect_material_expressions(source, source_output, target, target_input):
			self.fail("Can't connect %s to %s.%s" % (source.get_name(), target.get_name(), target_input or "(input)"))

	def op(self, expression_class, x, y, a, b=None, comment=None, **properties):
		"""A two-input node (A, B), or one input when b is None (the other side a constant property)."""
		expression = self.node(expression_class, x, y, comment, **properties)
		self.connect(a, expression, "A")
		if b is not None:
			self.connect(b, expression, "B")
		return expression

	def single(self, expression_class, x, y, source, comment=None, **properties):
		expression = self.node(expression_class, x, y, comment, **properties)
		self.connect(source, expression)
		return expression

	def lerp(self, x, y, a, b, alpha, comment=None, **properties):
		"""A linear interpolate; an a or b of None is left to its constant property."""
		expression = self.node(unreal.MaterialExpressionLinearInterpolate, x, y, comment, **properties)
		if a is not None:
			self.connect(a, expression, "A")
		if b is not None:
			self.connect(b, expression, "B")
		self.connect(alpha, expression, "Alpha")
		return expression

	def scalar(self, name, x, y, comment=None, group=None):
		return self.node(unreal.MaterialExpressionScalarParameter, x, y, comment, parameter_name=name,
			default_value=self.scalars[name], group=group or self.group)


__all__ = (
	"FunctionGraph",
	"check_material_compiles",
	"create_asset_import_task",
	"fail",
	"import_wave",
	"load",
	"log",
	"make_input_action",
	"make_key",
	"make_tag",
	"map_input_keys",
	"run_and_quit",
	"save",
	"set_properties_if_different",
	"set_property_if_different",
	"srgb_to_linear",
)


