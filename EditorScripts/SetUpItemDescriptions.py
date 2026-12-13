# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""The item descriptions' data step (Docs/Systems/06-UserInterface.md "The bag's detail", Docs/Systems/08-Inventory.md
"The description"), headless, with the editor closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpItemDescriptions.py" ^
        -EnablePlugins=PythonScriptPlugin,UMGToolSet -unattended -nopause -nullrhi -nosplash

UMGToolSet is experimental and is enabled on the command line only, never in Vestige.uproject.
Its output goes to Saved/Logs/Vestige.log (lines start with "SetUpItemDescriptions:").

1. Reads the rows "`DA_Item_X` | Description | text" of Docs/Spoilers/Items/Farm.md and Contamination.md and sets Description on
   /Game/Vestige/Items/DA_Item_X with TextLibrary.edit_text_property_source_string, so the text is keyed and gathered for
   localization (a string set from Python is culture-invariant and never gathered). A row with no asset, a DA_Item_* asset
   with no row, a duplicate row or an empty text fails the script before anything is saved.
2. Adds DescriptionBox (SizeBox) and DescriptionText (TextBlock, a variable) to WBP_Bag if DescriptionText is missing.
   If the UMGToolSet step fails, nothing is saved in WBP_Bag: add the two parts by hand in the designer.

Safe to run again: it saves only what changed.
"""
import os
import re
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared

PREFIX = "SetUpItemDescriptions"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLES = [os.path.join(ROOT, "Docs", "Spoilers", "Items", name) for name in ("Farm.md", "Contamination.md")]
ITEMS = "/Game/Vestige/Items/"
BAG = "/Game/Vestige/UI/WBP_Bag"
ROW = re.compile(r"^\|\s*`[^`]*`\s*\|\s*`(DA_Item_\w+)`\s*\|\s*Description\s*\|\s*(.*?)\s*\|(?:[^|]*\|)?\s*$")

DESCRIPTION_MIN_HEIGHT = 54.0  # two Regular 16 lines, each 26 with the shadow
DESCRIPTION_MAX_WIDTH = 360.0
DESCRIPTION_BOTTOM_PADDING = 8.0
DETAIL_MIN_HEIGHT = 29.0
DESCRIPTION_FONT_SIZE = 16


def log(message):
	Shared.log(PREFIX, message)


def fail(message):
	Shared.fail(PREFIX, message)


def read_rows():
	rows = {}
	for path in TABLES:
		with open(path, encoding="utf-8") as table:
			for line in table:
				match = ROW.match(line.strip())
				if not match:
					continue
				name, text = match.group(1), match.group(2)
				if not text:
					fail("Empty description for " + name)
				if name in rows:
					fail("Duplicate description row for " + name)
				rows[name] = text
	return rows


def check_rows(rows):
	for name in rows:
		if not unreal.EditorAssetLibrary.does_asset_exist(ITEMS + name):
			fail("No asset " + ITEMS + name + " for its description row")
	for asset_path in unreal.EditorAssetLibrary.list_assets(ITEMS, recursive=True, include_folder=False):
		name = asset_path.rsplit("/", 1)[-1].split(".")[0]
		if name.startswith("DA_Item_") and name not in rows:
			fail(name + " has no description row")


def set_descriptions(rows):
	changed = []
	for name, text in rows.items():
		item = Shared.load(ITEMS + name, fail)
		current = item.get_editor_property("description")
		if not unreal.TextLibrary.text_is_culture_invariant(current) and unreal.TextLibrary.conv_text_to_string(current) == text:
			continue
		item.modify()
		if not unreal.TextLibrary.edit_text_property_source_string(item, "Description", text):
			fail("Can't set the description of " + name)
		changed.append(item)
		log("sets the description of " + name)
	for item in changed:
		Shared.save(item, log, fail)
	log(str(len(changed)) + " of " + str(len(rows)) + " descriptions changed")


def find_widget(tree, name):
	for entry in tree.get_editor_property("widgets"):
		if entry.get_editor_property("widget_name") == name:
			return entry.get_editor_property("widget")
	return None


def add_widget(tools, blueprint, widget_class, name, parent, index):
	tools.call_method("AddWidget", (blueprint, widget_class, name, parent, index))
	widget = find_widget(tools.call_method("GetWidgets", (blueprint,)), name)
	if widget is None:
		raise RuntimeError("AddWidget did not make " + name)
	return widget


def set_box_sizes(description_box, detail_box):
	"""Sets the two boxes' minimum heights; returns whether either changed."""
	changed = False
	for box, height in ((description_box, DESCRIPTION_MIN_HEIGHT), (detail_box, DETAIL_MIN_HEIGHT)):
		if box.get_editor_property("min_desired_height") != height:
			box.modify()
			box.set_min_desired_height(height)
			changed = True
			log("sets the minimum height of " + box.get_name() + " to " + str(height))
	return changed


def set_up_bag():
	blueprint = Shared.load(BAG, fail)
	tools = unreal.get_default_object(unreal.UMGToolSet)
	tree = tools.call_method("GetWidgets", (blueprint,))
	text_entry = find_widget(tree, "DescriptionText")
	if text_entry is not None and find_widget(tree, "DescriptionBox") is not None:
		log("WBP_Bag already has DescriptionText")
		if set_box_sizes(find_widget(tree, "DescriptionBox"), find_widget(tree, "DetailBox")):
			Shared.save(blueprint, log, fail)
		return
	try:
		panel_content = find_widget(tree, "PanelContent")
		detail_box = find_widget(tree, "DetailBox")
		detail_text = find_widget(tree, "DetailText")
		if panel_content is None or detail_box is None or detail_text is None:
			raise RuntimeError("WBP_Bag has no PanelContent, DetailBox or DetailText")
		description_box = add_widget(tools, blueprint, unreal.SizeBox, "DescriptionBox", panel_content, 2)
		description_text = add_widget(tools, blueprint, unreal.TextBlock, "DescriptionText", description_box, -1)
		tools.call_method("ToggleWidgetAsVariable", (blueprint, description_text, True))

		set_box_sizes(description_box, detail_box)
		description_box.set_max_desired_width(DESCRIPTION_MAX_WIDTH)
		description_box.slot.set_padding(unreal.Margin(0.0, 0.0, 0.0, DESCRIPTION_BOTTOM_PADDING))

		# A copy: get_editor_property hands back the struct itself, so changing it would change DetailText's font too.
		font = unreal.SlateFontInfo()
		font.import_text(detail_text.get_editor_property("font").export_text())
		font.set_editor_property("typeface_font_name", "Regular")
		font.set_editor_property("size", DESCRIPTION_FONT_SIZE)
		description_text.set_editor_property("font", font)
		description_text.set_editor_property("color_and_opacity", detail_text.get_editor_property("color_and_opacity"))
		description_text.set_editor_property("shadow_offset", detail_text.get_editor_property("shadow_offset"))
		description_text.set_editor_property("shadow_color_and_opacity", detail_text.get_editor_property("shadow_color_and_opacity"))
		description_text.set_auto_wrap_text(True)
		description_text.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
		detail_text.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)

		unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
		if find_widget(tools.call_method("GetWidgets", (blueprint,)), "DescriptionText") is None:
			raise RuntimeError("WBP_Bag has no DescriptionText after the compile")
	except Exception as error:
		fail("The UMGToolSet step failed (" + str(error) + "). Nothing was saved in WBP_Bag. Add by hand in its designer: "
			"a Size Box named DescriptionBox in PanelContent between DetailBox and BagGrid, and a Text Block named DescriptionText "
			"(Is Variable on, Auto Wrap on) inside it.")
	Shared.save(blueprint, log, fail)


rows = read_rows()
check_rows(rows)
set_descriptions(rows)
set_up_bag()
log("DONE")
