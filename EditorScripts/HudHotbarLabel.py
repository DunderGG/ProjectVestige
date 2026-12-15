# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""Layout shared by the HUD composition and hotbar label setup scripts."""

import unreal


def configure(blueprint):
    path = "/Game/Vestige/UI/WBP_Hotbar.WBP_Hotbar:WidgetTree"
    tree = unreal.load_object(None, path)
    label = unreal.find_object(tree, "ItemInHandText") if tree else None
    if not blueprint or not label or not isinstance(label.slot, unreal.VerticalBoxSlot):
        raise RuntimeError("Missing WBP_Hotbar's ItemInHandText or its vertical box slot.")
    blueprint.modify()
    label.modify()
    label.slot.modify()
    label.set_editor_property("auto_wrap_text", False)
    label.set_editor_property("wrap_text_at", 0)
    label.set_editor_property("justification", unreal.TextJustify.CENTER)
    label.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
