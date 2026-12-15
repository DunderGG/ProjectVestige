# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Add the target detail line to the HUD after building VestigeEditor."""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared

HUD = "/Game/Vestige/UI/WBP_Hud"


def log(message):
    Shared.log("SetUpHudTarget", message)


def fail(message):
    Shared.fail("SetUpHudTarget", message)


def main():
    hud = unreal.load_asset(HUD)
    tree = unreal.load_object(None, HUD + ".WBP_Hud:WidgetTree")
    if not hud or not tree:
        fail("Missing HUD blueprint or widget tree.")
    if unreal.find_object(tree, "TargetDetailsText"):
        fail("Target details already exist. Inspect the saved layout before rerunning.")
    lines = unreal.find_object(tree, "TargetLines")
    water = unreal.find_object(tree, "WaterText")
    contamination = unreal.find_object(tree, "TileText")
    if not lines or not water or not contamination:
        fail("Missing target card parts.")
    hud.modify()
    details = unreal.VestigeWidgetAuthoringLibrary.add_named_widget(hud, unreal.TextBlock, "TargetDetailsText", lines)
    if not details:
        fail("Could not register target details.")
    font = details.get_editor_property("font")
    font.set_editor_property("size", 18)
    details.set_editor_property("font", font)
    details.set_editor_property("auto_wrap_text", True)
    details.set_color_and_opacity(unreal.SlateColor(unreal.LinearColor(0.055, 0.04, 0.025, 1)))
    details.set_shadow_color_and_opacity(unreal.LinearColor(0, 0, 0, 0))
    details.set_text(unreal.TextLibrary.make_invariant_text(""))
    for label in (water, contamination):
        lines.remove_child(label)
        lines.add_child_to_vertical_box(label)
    unreal.BlueprintEditorLibrary.compile_blueprint(hud)
    status = str(hud.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("HUD compilation failed: " + status)
    Shared.save(hud, log, fail)
    log("Target details saved.")


main()
