# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""The money line's asset step (Docs/Systems/06-UserInterface.md, "The money line and the payout count").

Run headless with the editor closed, after the build that adds UVestigeMoneyWidget:
UnrealEditor-Cmd.exe Vestige.uproject -run=pythonscript -script=EditorScripts/SetUpMoneyLine.py -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

1. Makes WBP_Money (/Game/Vestige/UI) with the parent UVestigeMoneyWidget: a copy of WBP_Hud reparented, that keeps only
   the MoneyText text block (Python can't construct a widget or make one a variable, so the one that is both is reused), now
   alone in the root Overlay with the font, colour and shadow of the old money line; the rest of the layout is moved out of
   the asset's package.
2. Sets WBP_Money's Count Tick Sound to S_Money_CountTick (/Game/Vestige/Audio/Money) when that asset exists. Run
   EditorScripts/SetUpAudio.py first to import it; run this again after it if it was missing.
3. In WBP_Hud, replaces the old MoneyText text block of the status panel (StatusLines) with a WBP_Money named MoneyLine, in the
   same place with the same slot padding.

Safe to run again: it skips what is done. Writes its log to Saved/SetUpMoneyLine.log.
"""
import os
import unreal

LOG = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'Saved', 'SetUpMoneyLine.log')
lines = []


def log(*args):
    text = ' '.join(str(a) for a in args)
    lines.append(text)
    unreal.log('VestigeData: ' + text)


UI = '/Game/Vestige/UI/'
MONEY = UI + 'WBP_Money'
HUD = UI + 'WBP_Hud'
TICK = '/Game/Vestige/Audio/Money/S_Money_CountTick'
LINE_NAME = 'MoneyLine'
TRANSIENT = unreal.find_object(None, '/Engine/Transient')


def tree_of(path):
    name = path.rsplit('/', 1)[1]
    return unreal.load_object(None, '%s.%s:WidgetTree' % (path, name))


def save(asset):
    unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
    log('saved', asset.get_path_name())


def compile_clean(blueprint):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    log('compiled', blueprint.get_path_name())


def children_of(widget):
    if isinstance(widget, unreal.PanelWidget):
        return list(widget.get_all_children())
    if isinstance(widget, unreal.ContentWidget) and widget.get_content():
        return [widget.get_content()]
    return []


def descendants(widget):
    found = []
    for child in children_of(widget):
        found.append(child)
        found.extend(descendants(child))
    return found


def make_money_widget():
    """Makes WBP_Money from a copy of WBP_Hud that keeps only its MoneyText; returns the blueprint."""
    if unreal.EditorAssetLibrary.does_asset_exist(MONEY):
        log('WBP_Money exists')
        return unreal.load_asset(MONEY)

    # Python can't make a widget part a variable or name it (WBP_Hud's MoneyText is both, with the GUID the compiler wants), so
    # the copy keeps that text block and drops the rest of the layout out of the tree.
    blueprint = unreal.EditorAssetLibrary.duplicate_asset(HUD, MONEY)
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.VestigeMoneyWidget)
    log('made WBP_Money from WBP_Hud with parent', unreal.VestigeMoneyWidget.static_class().get_name())

    tree = tree_of(MONEY)
    text = unreal.find_object(tree, 'MoneyText')
    root = unreal.find_object(tree, 'Root')
    if not text or not root:
        raise RuntimeError('the copy of WBP_Hud has no MoneyText or no Root')

    old_slot = text.slot
    text.get_parent().remove_child(text)
    old_slot.rename(None, TRANSIENT)
    others = []
    for child in children_of(root):
        others.append(child)
        others.extend(descendants(child))
    for widget in others:
        widget.get_parent().remove_child(widget) if widget.get_parent() else None
    for widget in others:
        # Out of the tree's package, so the compiler sees no widget but MoneyText; the parts' slots go with them.
        slot = widget.slot
        widget.rename(None, TRANSIENT)
        if slot:
            slot.rename(None, TRANSIENT)
    root.add_child(text)
    log('WBP_Money holds', text.get_name(), 'in', root.get_name(), 'and', len(others), 'parts of WBP_Hud were taken out')
    return blueprint


def set_preview_text():
    """Gives MoneyText the designer's preview "Coins 250" as culture-invariant text, so the localization gather skips it."""
    text = unreal.load_object(None, MONEY + '.WBP_Money:WidgetTree.MoneyText')
    if not text:
        raise RuntimeError('WBP_Money has no MoneyText')
    if unreal.TextLibrary.text_is_culture_invariant(text.get_editor_property('text')):
        log('MoneyText preview is invariant')
        return
    text.set_editor_property('text', unreal.TextLibrary.make_invariant_text('Coins 250'))
    log('MoneyText preview set, culture-invariant')


def set_tick_sound(blueprint):
    if not unreal.EditorAssetLibrary.does_asset_exist(TICK):
        log('S_Money_CountTick is not imported yet, so Count Tick Sound is left empty; run SetUpAudio.py, then this script again')
        return
    sound = unreal.load_asset(TICK)
    defaults = unreal.get_default_object(blueprint.generated_class())
    if defaults.get_editor_property('count_tick_sound') == sound:
        log('Count Tick Sound is already', sound.get_path_name())
        return
    defaults.set_editor_property('count_tick_sound', sound)
    blueprint.modify()
    log('WBP_Money sets count_tick_sound =', sound.get_path_name())


def place_in_hud(money_blueprint):
    hud_blueprint = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    if unreal.find_object(tree, LINE_NAME):
        log('WBP_Hud already has', LINE_NAME)
        return

    old = unreal.find_object(tree, 'MoneyText')
    if not old:
        raise RuntimeError('WBP_Hud has neither MoneyLine nor MoneyText')
    box = old.get_parent()
    padding = old.slot.get_editor_property('padding')
    siblings = list(box.get_all_children())
    after = siblings[siblings.index(old) + 1:]

    # Remove the old line and everything after it, then add the new line and the rest again, so the order is kept.
    for widget in [old] + after:
        box.remove_child(widget)
    line = unreal.new_object(money_blueprint.generated_class(), outer=tree, name=LINE_NAME)
    for widget in [line] + after:
        slot = box.add_child_to_vertical_box(widget)
        if widget == line:
            slot.set_editor_property('padding', padding)
    log('WBP_Hud: replaced MoneyText with', LINE_NAME, 'in', box.get_name(), 'with padding', padding)
    hud_blueprint.modify()


try:
    money = make_money_widget()
    set_preview_text()
    set_tick_sound(money)
    place_in_hud(money)
    hud = unreal.load_asset(HUD)

    # The first compile after parts were taken out of a tree reports their stale variable GUIDs and drops them; compiling and
    # saving again leaves both assets without them, so the editor reports nothing when it loads them.
    for _ in range(2):
        for blueprint in (money, hud):
            compile_clean(blueprint)
            save(blueprint)
    log('DONE')
except Exception as error:
    import traceback
    log('FAILED', error)
    log(traceback.format_exc())

open(LOG, 'w', encoding='utf-8').write('\n'.join(lines))
