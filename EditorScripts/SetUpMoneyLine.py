# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

"""The money line's asset step (Docs/Systems/06-UserInterface.md, "The money line and the payout count").

Run headless with the editor closed, after the build that adds UVestigeMoneyWidget:
UnrealEditor-Cmd.exe Vestige.uproject -run=pythonscript -script=EditorScripts/SetUpMoneyLine.py -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

1. Makes WBP_Money (/Game/Vestige/UI) with the parent UVestigeMoneyWidget: a copy of WBP_Hud reparented, that keeps only
   the MoneyText text block (Python can't construct a widget or make one a variable, so the one that is both is reused), now
   alone in the root Overlay with the font, colour and shadow of the old money line; the rest of the layout is moved out of
   the asset's package.
2. Builds MSS_Money_CountTick (/Game/Vestige/Audio/Money), the payout count's tick, with the MetaSound builder: a
   one-shot mono source whose graph makes the click itself, with no wave. On Play draws a pitch factor (Random (Float),
   0.944 to 1.059, about a semitone either way, a new seed each play) that scales two sines (2,250 and 3,560 Hz, an uneven
   ratio of 1.58, so it reads as a small metal disc rather than a tone); pink noise through a band pass at 4.5 kHz
   gives the contact. Each layer has its own AD envelope (0.8 ms attack; 30, 16 and 5 ms decays, curved so most of the
   level is gone in the first third), a Mono Mixer (3) sets their levels, and the longest envelope's On Done finishes
   the source, so a tick lasts about 31 ms and ticks at the 60 ms minimum interval never overlap. Sound class
   SCL_Effects (run EditorScripts/SetUpAudio.py first). The tuning values are graph inputs (TICK_INPUTS), set in place
   when they differ; a graph whose nodes or connections differ stops the script, since the builder can't rebuild a
   saved MetaSound over itself: delete the asset in the editor and run the script again.
3. Sets WBP_Money's Count Tick Sound to MSS_Money_CountTick.
4. In WBP_Hud, replaces the old MoneyText text block of the status panel (StatusLines) with a WBP_Money named MoneyLine, in the
   same place with the same slot padding.
5. Makes WBP_Hud's MoneyLine follow WBP_Money's Count Tick Sound. The line the player hears is that copy, not
   WBP_Money's class defaults: a value saved on the copy wins over the class default, so a sound set only on WBP_Money
   never reaches the HUD (the silent tick of 2026-11-29, Vestige.MoneyLine.TheMoneyLineInTheHudHasATickSound). The
   copy is set to the class default's value, which saves no override of its own, so a later change on WBP_Money
   reaches it again.

Safe to run again: it skips what is done. Writes its log to Saved/SetUpMoneyLine.log.
"""
import os
import re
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
TICK_FOLDER = '/Game/Vestige/Audio/Money'
TICK_NAME = 'MSS_Money_CountTick'
TICK = TICK_FOLDER + '/' + TICK_NAME
EFFECTS_CLASS = '/Game/Vestige/Audio/Mix/SCL_Effects'
METASOUND_AUTHOR = 'Project Vestige'
LINE_NAME = 'MoneyLine'
TRANSIENT = unreal.find_object(None, '/Engine/Transient')

# The tick's tuning, as graph inputs of MSS_Money_CountTick (name, MetaSound data type, default): they show by name in
# the MetaSound editor, and a rerun sets a changed value on the saved asset in place. Levels, recorded off the game's
# master submix during a payout: a tick peaks at -19.7 dBFS (about -30 dBFS RMS over its 31 ms) where the morning bell
# it plays under peaks at -13.5 dBFS (RMS -21), so it stays under the bell; but the bell's energy is under 1 kHz and the
# tick's at 2 to 4 kHz, where it is 6 to 12 dB over the bell, so it is heard through it. First gains 4 dB (partials) and
# 8.5 dB (contact) lower put it at the edge of that band's level, too faint under the bell.
TICK_INPUTS = (
    ('Pitch Min', 'Float', 0.944),  # about a semitone down
    ('Pitch Max', 'Float', 1.059),  # about a semitone up
    ('Low Partial Hz', 'Float', 2250.0),
    ('High Partial Hz', 'Float', 3560.0),  # 1.58 times the low one: uneven, so it reads as metal, not as a chord
    ('Contact Band Hz', 'Float', 4500.0),
    ('Contact Resonance', 'Float', 0.5),
    ('Attack', 'Time', 0.0008),
    ('Low Decay', 'Time', 0.030),  # the longest layer: it ends the sound
    ('High Decay', 'Time', 0.016),
    ('Contact Decay', 'Time', 0.005),
    ('Partial Curve', 'Float', 0.3),  # under 1: most of the level is gone in the first third of the decay
    ('Contact Curve', 'Float', 0.5),
    ('Low Level', 'Float', 0.41),
    ('High Level', 'Float', 0.24),
    ('Contact Level', 'Float', 0.40),
)
# The graph: (node id, (namespace, name, variant), {input: int literal}); every other value comes from TICK_INPUTS.
TICK_NODES = (
    ('pitch', ('UE', 'RandomFloat', ''), {'Seed': -1}),  # -1: a new seed each play
    ('low_frequency', ('UE', 'Multiply', 'Float'), {}),
    ('high_frequency', ('UE', 'Multiply', 'Float'), {}),
    ('low_sine', ('UE', 'Sine', 'Audio'), {}),
    ('high_sine', ('UE', 'Sine', 'Audio'), {}),
    ('noise', ('UE', 'Noise', 'Audio'), {}),
    ('contact_band', ('UE', 'State Variable Filter', 'Audio'), {}),
    ('low_envelope', ('AD Envelope', 'AD Envelope', 'Audio'), {}),
    ('high_envelope', ('AD Envelope', 'AD Envelope', 'Audio'), {}),
    ('contact_envelope', ('AD Envelope', 'AD Envelope', 'Audio'), {}),
    ('low_layer', ('UE', 'Multiply', 'Audio'), {}),
    ('high_layer', ('UE', 'Multiply', 'Audio'), {}),
    ('contact_layer', ('UE', 'Multiply', 'Audio'), {}),
    ('mixer', ('AudioMixer', 'Audio Mixer (Mono, 3)', ''), {}),
)
# (from node, its output, to node, its input); 'source' is the source's On Play, On Finished and audio output, and
# 'input' a graph input of TICK_INPUTS.
TICK_CONNECTIONS = (
    ('source', 'On Play', 'pitch', 'Next'),
    ('input', 'Pitch Min', 'pitch', 'Min'),
    ('input', 'Pitch Max', 'pitch', 'Max'),
    ('pitch', 'Value', 'low_frequency', 'PrimaryOperand'),
    ('input', 'Low Partial Hz', 'low_frequency', 'AdditionalOperands'),
    ('pitch', 'Value', 'high_frequency', 'PrimaryOperand'),
    ('input', 'High Partial Hz', 'high_frequency', 'AdditionalOperands'),
    ('low_frequency', 'Out', 'low_sine', 'Frequency'),
    ('high_frequency', 'Out', 'high_sine', 'Frequency'),
    ('noise', 'Audio', 'contact_band', 'In'),
    ('input', 'Contact Band Hz', 'contact_band', 'Cutoff Frequency'),
    ('input', 'Contact Resonance', 'contact_band', 'Resonance'),
    ('pitch', 'On Next', 'low_envelope', 'Trigger'),
    ('pitch', 'On Next', 'high_envelope', 'Trigger'),
    ('pitch', 'On Next', 'contact_envelope', 'Trigger'),
    ('input', 'Attack', 'low_envelope', 'Attack Time'),
    ('input', 'Attack', 'high_envelope', 'Attack Time'),
    ('input', 'Attack', 'contact_envelope', 'Attack Time'),
    ('input', 'Low Decay', 'low_envelope', 'Decay Time'),
    ('input', 'High Decay', 'high_envelope', 'Decay Time'),
    ('input', 'Contact Decay', 'contact_envelope', 'Decay Time'),
    ('input', 'Partial Curve', 'low_envelope', 'Decay Curve'),
    ('input', 'Partial Curve', 'high_envelope', 'Decay Curve'),
    ('input', 'Contact Curve', 'contact_envelope', 'Decay Curve'),
    ('low_sine', 'Audio', 'low_layer', 'PrimaryOperand'),
    ('low_envelope', 'Out Envelope', 'low_layer', 'AdditionalOperands'),
    ('high_sine', 'Audio', 'high_layer', 'PrimaryOperand'),
    ('high_envelope', 'Out Envelope', 'high_layer', 'AdditionalOperands'),
    ('contact_band', 'Band Pass', 'contact_layer', 'PrimaryOperand'),
    ('contact_envelope', 'Out Envelope', 'contact_layer', 'AdditionalOperands'),
    ('low_layer', 'Out', 'mixer', 'In 0'),
    ('input', 'Low Level', 'mixer', 'Gain 0'),
    ('high_layer', 'Out', 'mixer', 'In 1'),
    ('input', 'High Level', 'mixer', 'Gain 1'),
    ('contact_layer', 'Out', 'mixer', 'In 2'),
    ('input', 'Contact Level', 'mixer', 'Gain 2'),
    ('mixer', 'Out', 'source', 'Out Mono'),
    ('low_envelope', 'On Done', 'source', 'On Finished'),
)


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


def check_result(result, what):
    if result != unreal.MetaSoundBuilderResult.SUCCEEDED:
        raise RuntimeError('the MetaSound builder failed to ' + what)


LITERALS = unreal.MetasoundFrontendLiteralBlueprintAccess


def build_tick():
    """Returns a source builder holding the tick's graph (TICK_INPUTS, TICK_NODES and TICK_CONNECTIONS)."""
    subsystem = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    builder, on_play, on_finished, audio_outs, result = subsystem.create_source_builder(
        TICK_NAME + '_Builder', unreal.MetaSoundOutputAudioFormat.MONO, True)
    check_result(result, 'create a source builder')
    if len(audio_outs) != 1:
        raise RuntimeError('a mono source builder gave %d audio outputs' % len(audio_outs))

    inputs = {}
    for name, data_type, value in TICK_INPUTS:
        literal = LITERALS.create_float_meta_sound_literal(value)
        inputs[name], result = builder.add_graph_input_node(name, data_type, literal)
        check_result(result, 'add the graph input ' + name)
    nodes = {}
    for node_id, (namespace, name, variant), literals in TICK_NODES:
        node, result = builder.add_node_by_class_name(
            unreal.MetasoundFrontendClassName(namespace=namespace, name=name, variant=variant))
        check_result(result, 'add the node ' + node_id)
        nodes[node_id] = node
        for input_name, value in literals.items():
            handle, result = builder.find_node_input_by_name(node, input_name)
            check_result(result, 'find the input %s of %s' % (input_name, node_id))
            check_result(builder.set_node_input_default(handle, LITERALS.create_int_meta_sound_literal(value)),
                         'set %s of %s' % (input_name, node_id))

    source_outputs = {'On Play': on_play}
    source_inputs = {'On Finished': on_finished, 'Out Mono': audio_outs[0]}
    for from_id, output_name, to_id, input_name in TICK_CONNECTIONS:
        if from_id == 'source':
            output = source_outputs[output_name]
        elif from_id == 'input':
            output = inputs[output_name]
        else:
            output, result = builder.find_node_output_by_name(nodes[from_id], output_name)
            check_result(result, 'find the output %s of %s' % (output_name, from_id))
        if to_id == 'source':
            node_input = source_inputs[input_name]
        else:
            node_input, result = builder.find_node_input_by_name(nodes[to_id], input_name)
            check_result(result, 'find the input %s of %s' % (input_name, to_id))
        check_result(builder.connect_nodes(output, node_input),
                     'connect %s.%s to %s.%s' % (from_id, output_name, to_id, input_name))
    return builder


def node_int_literals(text):
    """The int input literals of the graph's nodes, read from the document's text (the nodes' InputLiterals)."""
    nodes = text[text.find('Nodes=('):]
    return sorted(int(value) for block in re.findall(r'InputLiterals=\((.*?)\),Style=', nodes)
                  for value in re.findall(r'Type=Integer,AsInteger=\(([^()]*)\)', block))


def tick_structure_is_current(metasound, builder):
    """Whether the saved graph has TICK_NODES' classes and literals, TICK_INPUTS and TICK_CONNECTIONS' edges."""
    text = metasound.get_editor_property('root_metasound_document').export_text()
    # A class with no variant is saved without one. Each graph or interface input used reaches its nodes through a
    # template input node (the editor's stand-in, which it can show in several places): one edge more for each.
    classes = all(('Name="%s",Variant="%s"' % (name, variant) if variant else 'Name="%s"' % name) in text
                  for _, (_, name, variant), _ in TICK_NODES)
    edges = text.count('FromNodeID=')
    expected_edges = len(TICK_CONNECTIONS) + len(set((from_id, output) for from_id, output, _, _ in TICK_CONNECTIONS
                                                     if from_id in ('input', 'source')))
    literals = node_int_literals(text) == sorted(value for _, _, items in TICK_NODES for value in items.values())
    has_inputs = all(builder.get_graph_input_default(name)[1] == unreal.MetaSoundBuilderResult.SUCCEEDED
                     for name, _, _ in TICK_INPUTS)
    log(TICK_NAME, 'graph: classes present', classes, ', edges', edges, 'of', expected_edges, ', node literals match',
        literals, ', graph inputs present', has_inputs)
    return classes and edges == expected_edges and literals and has_inputs


def set_tick_inputs(builder):
    """Sets each graph input that differs from TICK_INPUTS; returns whether any did."""
    changed = False
    for name, _, value in TICK_INPUTS:
        default, result = builder.get_graph_input_default(name)
        check_result(result, 'read the graph input ' + name)
        saved, result = LITERALS.get_float_value_from_literal(default)
        if result == unreal.MetaSoundBuilderResult.SUCCEEDED and abs(saved - value) <= 1e-6 * max(1.0, abs(value)):
            continue
        check_result(builder.set_graph_input_default(name, LITERALS.create_float_meta_sound_literal(value)),
                     'set the graph input ' + name)
        log(TICK_NAME, 'sets', name, '=', value)
        changed = True
    return changed


def set_up_tick_sound():
    """Makes MSS_Money_CountTick, or sets its tuning in place, and its sound class; returns it."""
    editor = unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem)
    made = not unreal.EditorAssetLibrary.does_asset_exist(TICK)
    if made:
        _, result = editor.build_to_asset(build_tick(), METASOUND_AUTHOR, TICK_NAME, TICK_FOLDER)
        check_result(result, 'build ' + TICK)
        log('built', TICK)
    metasound = unreal.load_asset(TICK)
    if not isinstance(metasound, unreal.MetaSoundSource):
        raise RuntimeError(TICK + ' is not a MetaSound source')
    builder, result = editor.find_or_begin_building(metasound)
    check_result(result, 'open a builder on ' + TICK)
    if not tick_structure_is_current(metasound, builder):
        # The builder can't rebuild a saved MetaSound over itself (BuildAndOverwriteMetaSound is refused for one) and
        # asset deletion headless doesn't free the name, so a changed graph is made again by hand.
        raise RuntimeError(TICK + "'s nodes or connections differ from this script's: delete it in the editor (only "
                           'WBP_Money and WBP_Hud name it, and this script sets them again) and run this again')
    changed = set_tick_inputs(builder)
    effects = unreal.load_asset(EFFECTS_CLASS)
    if not effects:
        raise RuntimeError('SCL_Effects is missing; run EditorScripts/SetUpAudio.py first')
    if metasound.get_editor_property('sound_class_object') != effects:
        metasound.set_editor_property('sound_class_object', effects)
        changed = True
    if changed or made:
        metasound.modify()
        save(metasound)
    else:
        log(TICK_NAME, 'already has its graph, tuning and sound class')
    one_shot = 'UE.Source.OneShot' in metasound.get_editor_property('root_metasound_document').export_text()
    log('fact:', TICK_NAME, metasound.get_class().get_name(), ', class',
        metasound.get_editor_property('sound_class_object').get_name(), ', one-shot', one_shot,
        ', attenuation', metasound.get_editor_property('attenuation_settings'), ', inputs',
        ', '.join('%s %g' % (name, value) for name, _, value in TICK_INPUTS))
    return metasound


def set_tick_sound(blueprint, sound):
    defaults = unreal.get_default_object(blueprint.generated_class())
    if defaults.get_editor_property('count_tick_sound') == sound:
        log('Count Tick Sound is already', sound.get_path_name())
        return
    defaults.set_editor_property('count_tick_sound', sound)
    blueprint.modify()
    log('WBP_Money sets count_tick_sound =', sound.get_path_name())


def follow_in_hud(money_blueprint):
    """Sets WBP_Hud's MoneyLine to WBP_Money's Count Tick Sound, which leaves the copy no override of its own."""
    sound = unreal.get_default_object(money_blueprint.generated_class()).get_editor_property('count_tick_sound')
    line = unreal.find_object(tree_of(HUD), LINE_NAME)
    if not line:
        raise RuntimeError('WBP_Hud has no ' + LINE_NAME)
    if line.get_editor_property('count_tick_sound') == sound:
        log('WBP_Hud', LINE_NAME, 'already follows Count Tick Sound', sound.get_path_name() if sound else None)
        return
    line.modify()
    line.set_editor_property('count_tick_sound', sound)
    unreal.load_asset(HUD).modify()
    log('WBP_Hud', LINE_NAME, 'set to follow Count Tick Sound', sound.get_path_name() if sound else None)


def report_hud_line():
    """Prints the tick sound of the MoneyLine in WBP_Hud's compiled class, the copy a HUD is made from."""
    compiled = unreal.find_object(None, HUD + '.WBP_Hud_C:WidgetTree.' + LINE_NAME)
    sound = compiled.get_editor_property('count_tick_sound') if compiled else None
    log('fact: the compiled WBP_Hud', LINE_NAME, 'found', bool(compiled), 'with Count Tick Sound',
        sound.get_path_name() if sound else None)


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
    tick_sound = set_up_tick_sound()
    money = make_money_widget()
    set_preview_text()
    set_tick_sound(money, tick_sound)
    place_in_hud(money)
    hud = unreal.load_asset(HUD)

    # The first compile after parts were taken out of a tree reports their stale variable GUIDs and drops them; compiling and
    # saving again leaves both assets without them, so the editor reports nothing when it loads them. WBP_Money compiles
    # before the HUD's line is set, so the line its compile reinstances already reads the new class default.
    for _ in range(2):
        compile_clean(money)
        save(money)
        follow_in_hud(money)
        compile_clean(hud)
        save(hud)
    report_hud_line()
    log('DONE')
except Exception as error:
    import traceback
    log('FAILED', error)
    log(traceback.format_exc())

open(LOG, 'w', encoding='utf-8').write('\n'.join(lines))
