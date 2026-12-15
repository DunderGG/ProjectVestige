# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Keep the held-item label on one centred line in the hotbar tray."""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import HudHotbarLabel, Shared


def log(message):
    Shared.log("SetUpHudHotbarLabel", message)


def fail(message):
    Shared.fail("SetUpHudHotbarLabel", message)


def main():
    blueprint = unreal.load_asset("/Game/Vestige/UI/WBP_Hotbar")
    if not blueprint:
        fail("Missing WBP_Hotbar.")
    HudHotbarLabel.configure(blueprint)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    status = str(blueprint.get_editor_property("status")).upper().replace("_", "")
    if "UPTODATE" not in status:
        fail("Hotbar compilation failed: " + status)
    Shared.save(blueprint, log, fail)


main()
