# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Author the farm's pause menu: IMC_PauseMenu, WBP_PauseMenu and its class on BP_HUD.

The buttons are the title's (WBP_TitleButton), and the widget helpers and the menu sounds come from SetUpTitle.py. Both pages lie in
one box of fixed height, so a row's place depends on neither the text nor the page. The choices start at its top and the question
one row lower:

    row 1  Continue          (empty)
    row 2  Settings          plate
    row 3  Quit to title     plate
    row 4  Quit to desktop   Keep playing
    row 5  (empty)           confirming button

The second press of a double-click then lands on the plate, which takes no click, or on Keep playing, and never on the confirming
button, which stands where the choices have nothing. A new choice adds a row, and the question moves down with it.

Run it after SetUpSettings.py and the title scripts, with VestigeEditor built and the editor closed:
UnrealEditor-Cmd -run=pythonscript -script=<absolute path to this file>
-EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash.
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from EditorScripts import Shared
from EditorScripts import SetUpTitle as Title

NAME = "WBP_PauseMenu"
ROOT = "MenuLayers"
HUD = Title.BLUEPRINTS + "/BP_HUD"

# Layout units (1920x1080 at DPI scale 1).
PAGES_WIDTH = 760
# "Quit to desktop" is 332 wide at the button's font. The title's 447 leaves 275 beside the lamp, and 560 leaves 388, so the text
# doesn't touch it.
BUTTON_WIDTH = 560
CHOICES = ("ContinueButton", "SettingsButton", "QuitToTitleButton", "QuitToDesktopButton")
ANSWERS = ("KeepPlayingButton", "ConfirmQuitButton")
PLATE_ROWS = 2
# One row more than the choices, for the confirming button. The question fills the bottom rows.
PAGE_ROWS = len(CHOICES) + 1
QUESTION_TOP_ROWS = PAGE_ROWS - PLATE_ROWS - len(ANSWERS)
PLATE_PADDING = (24, 16)
QUESTION_TITLE_SIZE = 32
QUESTION_TEXT_SIZE = 22
QUESTION_TEXT_GAP = 8
DIM_OPACITY = 0.5
PLATE_OPACITY = 0.85

# What the menu shares with the title's. The title alone has a sound for a refused start.
SHARED_SOUNDS = ("navigate_sound", "confirm_sound", "back_sound")

FILL = (unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_FILL)
TOP = (unreal.HorizontalAlignment.H_ALIGN_FILL, unreal.VerticalAlignment.V_ALIGN_TOP)
CENTER = (unreal.HorizontalAlignment.H_ALIGN_CENTER, unreal.VerticalAlignment.V_ALIGN_CENTER)


def configure_input():
    """IMC_PauseMenu: the menu key, which opens the menu in IMC_Menu and goes back here, and the gamepad's back."""
    menu = Shared.load(Title.INPUT + "/IA_Settings")
    back = Shared.load(Title.INPUT + "/IA_SettingsBack")
    context = Title.asset(Title.INPUT, "IMC_PauseMenu", unreal.InputMappingContext, unreal.InputMappingContext_Factory())
    context.unmap_all()
    for key in ("Escape", "Gamepad_Special_Right"):
        context.map_key(menu, Shared.make_key(key))
    context.map_key(back, Shared.make_key("Gamepad_FaceButton_Right"))
    Shared.save(context)
    return context, menu, back


def make_question(make, parent):
    """The question on a plate two rows high, then its two answers."""
    plate_size = make(unreal.SizeBox, "ConfirmPlateSize", parent)
    plate_size.set_height_override(PLATE_ROWS * Title.BUTTON_PITCH)
    plate = make(unreal.Border, "ConfirmPlate", plate_size)
    plate.set_brush_color(Title.color(Title.BACKDROP, PLATE_OPACITY))
    plate.set_padding(unreal.Margin(PLATE_PADDING[0], PLATE_PADDING[1], PLATE_PADDING[0], PLATE_PADDING[1]))
    plate.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    plate.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    plate.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
    texts = make(unreal.VerticalBox, "ConfirmTexts", plate)
    Title.label(make, "ConfirmTitleText", QUESTION_TITLE_SIZE, texts)
    text = Title.label(make, "ConfirmText", QUESTION_TEXT_SIZE, texts)
    font = text.get_editor_property("font")
    font.set_editor_property("typeface_font_name", "Regular")
    text.set_editor_property("font", font)
    text.slot.set_padding(unreal.Margin(0, QUESTION_TEXT_GAP, 0, 0))
    for name in ANSWERS:
        Title.choice(make, name, parent, BUTTON_WIDTH)


def make_menu(context, menu, back):
    blueprint, make = Title.start_widget(NAME, unreal.VestigePauseMenuWidget, unreal.CommonActivatableWidget, (ROOT,))
    layers = make(unreal.Overlay, ROOT, None)

    dim = make(unreal.Border, "Dim", layers)
    dim.set_brush_color(unreal.LinearColor(0, 0, 0, DIM_OPACITY))
    dim.set_visibility(unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    Title.align(dim, *FILL)

    pages_size = make(unreal.SizeBox, "PagesSize", layers)
    pages_size.set_width_override(PAGES_WIDTH)
    pages_size.set_height_override(PAGE_ROWS * Title.BUTTON_PITCH)
    Title.align(pages_size, *CENTER)
    pages = make(unreal.Overlay, "Pages", pages_size)

    choices = make(unreal.VerticalBox, "ChoicesPanel", pages)
    Title.align(choices, *TOP)
    for name in CHOICES:
        Title.choice(make, name, choices, BUTTON_WIDTH)

    question = make(unreal.VerticalBox, "ConfirmPanel", pages)
    Title.align(question, *TOP)
    question.slot.set_padding(unreal.Margin(0, QUESTION_TOP_ROWS * Title.BUTTON_PITCH, 0, 0))
    question.set_visibility(unreal.SlateVisibility.COLLAPSED)
    make_question(make, question)

    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigePauseMenuWidget)
    sounds = {name: sound for name, sound in Title.load_menu_sounds().items() if name in SHARED_SOUNDS}
    return Title.set_defaults(blueprint, input_mapping=context, menu_action=menu, back_action=back, **sounds)


def main():
    menu_class = make_menu(*configure_input())
    hud = Shared.load(HUD)
    if Shared.set_property_if_different(
            unreal.get_default_object(hud.generated_class()), "pause_menu_widget_class", menu_class):
        hud.modify()
        Shared.save(hud)
    Shared.log("SetUpPauseMenu", "Saved the pause menu.")


if __name__ == "__main__":
    main()
