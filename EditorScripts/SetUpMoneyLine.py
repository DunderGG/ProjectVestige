# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""The money line's asset step (Docs/Systems/06-UserInterface.md, "The money line and the payout count").

Run headless with the editor closed, after the build that adds UVestigeMoneyWidget.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpMoneyLine.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

1. Makes WBP_Money (/Game/Vestige/UI) with the parent UVestigeMoneyWidget: a copy of WBP_Hud reparented, that keeps only
   the MoneyText text block (Python can't construct a widget or make one a variable, so the one that is both is reused), now
   alone in the root Overlay with the font, colour and shadow of the old money line; the rest of the layout is moved out of
   the asset's package.
2. Imports the four coin takes S_Money_CountTick_01 to _04 (/Game/Vestige/Audio/Money) from Art/Export (run
   Art/Audio/prepare_money_tick.py first) if missing, or again when VESTIGE_REIMPORT_AUDIO is 1: sound class SCL_Effects
   (run EditorScripts/SetUpAudio.py first), Retain On Load, not looping, and uncompressed (PCM): the project's perceptual
   codec rebuilt their quiet 9 to 15 kHz ring with an error 3 to 10 dB under it, heard as short, synthetic coins
   (Docs/Systems/14-Audio.md, the payout tick). Then builds MSS_Money_CountTick in the same
   folder, the payout count's tick, with the MetaSound builder: a one-shot mono source whose WaveAsset array graph input
   "Sounds" holds the takes, picked by a Random Get (WaveAsset:Array) node (No Repeats 1, Seed -1, Enable Shared State
   on, as in MSS_Farm_Till) on On Play and played once by a mono Wave Player whose Pitch Shift is a Random (Float)
   drawn on the same On Play (Pitch Min to Pitch Max semitones, Seed -1); the player's On Finished finishes the source.
   A take lasts 265 to 400 ms, the coin's ring and the quiet tail it falls into, so at the 60 ms minimum interval up to
   eight overlap, the newest loudest; no concurrency asset is needed (Docs/Systems/14-Audio.md, the payout tick).
   The takes and the pitch range are graph inputs, set in place when they differ; a graph whose nodes or
   connections differ stops the script, since the builder can't rebuild a saved MetaSound over itself: delete the asset
   (only WBP_Money and WBP_Hud name it, and this script sets them again) and run the script again.
3. Sets WBP_Money's Count Tick Sound to MSS_Money_CountTick.
4. In WBP_Hud, replaces the old MoneyText text block of the status panel (StatusLines) with a WBP_Money named MoneyLine, in the
   same place with the same slot padding.
5. Makes WBP_Hud's MoneyLine follow WBP_Money's Count Tick Sound. The line the player hears is that copy, not
   WBP_Money's class defaults: a value saved on the copy wins over the class default, so a sound set only on WBP_Money
   never reaches the HUD (the silent tick of 2026-11-29, Vestige.MoneyLine.TheMoneyLineInTheHudHasATickSound). The
   copy is set to the class default's value, which saves no override of its own, so a later change on WBP_Money
   reaches it again.

Safe to run again: it skips what is done, and a run that changed nothing compiles and saves neither WBP_Money nor
WBP_Hud. Writes its log to Saved/SetUpMoneyLine.log.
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

EXPORT_FOLDER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'Art', 'Export')
TICK_TAKES = ['S_Money_CountTick_%02d' % take for take in range(1, 5)]
REIMPORT = os.environ.get('VESTIGE_REIMPORT_AUDIO') == '1'
SOUNDS_INPUT = 'Sounds'
WAVE_ARRAY_TYPE = 'WaveAsset:Array'

# The tick's tuning, as graph inputs of MSS_Money_CountTick (name, MetaSound data type, default): they show by name in
# the MetaSound editor, and a rerun sets a changed value on the saved asset in place. The pitch is in semitones, about
# one either way, so four takes don't repeat exactly within a payout's ten to twenty ticks. The takes' level is set by
# Art/Audio/prepare_money_tick.py, not here.
TICK_INPUTS = (
    ('Pitch Min', 'Float', -1.0),
    ('Pitch Max', 'Float', 1.0),
)
# The graph: (node id, (namespace, name, variant), {input: int or bool literal}); every other value is a graph input.
TICK_NODES = (
    ('pick', ('Array', 'Random Get', WAVE_ARRAY_TYPE), {'No Repeats': 1, 'Seed': -1, 'Enable Shared State': True}),
    ('pitch', ('UE', 'RandomFloat', ''), {'Seed': -1}),  # -1: a new seed each play
    ('player', ('UE', 'Wave Player', 'Mono'), {}),
)
# (from node, its output, to node, its input); 'source' is the source's On Play, On Finished and audio output, and
# 'input' a graph input (Sounds or one of TICK_INPUTS). The player reads the pitch's Value, so the graph runs the
# Random (Float) before the player starts on the pick's On Next.
TICK_CONNECTIONS = (
    ('source', 'On Play', 'pick', 'Next'),
    ('source', 'On Play', 'pitch', 'Next'),
    ('input', SOUNDS_INPUT, 'pick', 'In Array'),
    ('input', 'Pitch Min', 'pitch', 'Min'),
    ('input', 'Pitch Max', 'pitch', 'Max'),
    ('pick', 'On Next', 'player', 'Play'),
    ('pick', 'Value', 'player', 'Wave Asset'),
    ('pitch', 'Value', 'player', 'Pitch Shift'),
    ('player', 'Out Mono', 'source', 'Out Mono'),
    ('player', 'On Finished', 'source', 'On Finished'),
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
    """Makes WBP_Money from a copy of WBP_Hud that keeps only its MoneyText; returns the blueprint and whether it made it."""
    if unreal.EditorAssetLibrary.does_asset_exist(MONEY):
        log('WBP_Money exists')
        return unreal.load_asset(MONEY), False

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
    return blueprint, True


def set_preview_text():
    """Gives MoneyText the designer's preview "Coins 250" as culture-invariant text, so the localization gather skips it;
    returns whether it set it."""
    text = unreal.load_object(None, MONEY + '.WBP_Money:WidgetTree.MoneyText')
    if not text:
        raise RuntimeError('WBP_Money has no MoneyText')
    if unreal.TextLibrary.text_is_culture_invariant(text.get_editor_property('text')):
        log('MoneyText preview is invariant')
        return False
    text.modify()
    text.set_editor_property('text', unreal.TextLibrary.make_invariant_text('Coins 250'))
    unreal.load_asset(MONEY).modify()
    log('MoneyText preview set, culture-invariant')
    return True


def check_result(result, what):
    if result != unreal.MetaSoundBuilderResult.SUCCEEDED:
        raise RuntimeError('the MetaSound builder failed to ' + what)


LITERALS = unreal.MetasoundFrontendLiteralBlueprintAccess


def node_literal(value):
    if isinstance(value, bool):
        return LITERALS.create_bool_meta_sound_literal(value)
    return LITERALS.create_int_meta_sound_literal(value)


def build_tick(waves):
    """Returns a source builder holding the tick's graph (the takes, TICK_INPUTS, TICK_NODES and TICK_CONNECTIONS)."""
    subsystem = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    builder, on_play, on_finished, audio_outs, result = subsystem.create_source_builder(
        TICK_NAME + '_Builder', unreal.MetaSoundOutputAudioFormat.MONO, True)
    check_result(result, 'create a source builder')
    if len(audio_outs) != 1:
        raise RuntimeError('a mono source builder gave %d audio outputs' % len(audio_outs))

    inputs = {}
    inputs[SOUNDS_INPUT], result = builder.add_graph_input_node(
        SOUNDS_INPUT, WAVE_ARRAY_TYPE, LITERALS.create_object_array_meta_sound_literal(waves))
    check_result(result, 'add the graph input ' + SOUNDS_INPUT)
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
            check_result(builder.set_node_input_default(handle, node_literal(value)),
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


def node_literals(text):
    """The int and bool input literals of the graph's nodes as text, read from the document (the nodes' InputLiterals)."""
    nodes = text[text.find('Nodes=('):]
    return sorted(value for block in re.findall(r'InputLiterals=\((.*?)\),Style=', nodes)
                  for value in re.findall(r'Type=(?:Integer|Boolean),As(?:Integer|Boolean)=\(([^()]*)\)', block))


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
    literals = node_literals(text) == sorted(str(value) for _, _, items in TICK_NODES for value in items.values())
    has_inputs = all(builder.get_graph_input_default(name)[1] == unreal.MetaSoundBuilderResult.SUCCEEDED
                     for name in [SOUNDS_INPUT] + [name for name, _, _ in TICK_INPUTS])
    log(TICK_NAME, 'graph: classes present', classes, ', edges', edges, 'of', expected_edges, ', node literals match',
        literals, ', graph inputs present', has_inputs)
    return classes and edges == expected_edges and literals and has_inputs


def tick_sounds(builder):
    """The paths of the takes in the graph input Sounds."""
    default, result = builder.get_graph_input_default(SOUNDS_INPUT)
    check_result(result, 'read the graph input ' + SOUNDS_INPUT)
    return [wave.get_path_name() for wave in LITERALS.get_object_array_value_from_literal(default)[0]]


def set_tick_inputs(builder, waves):
    """Sets the takes and each graph input that differs from TICK_INPUTS; returns whether any did."""
    changed = False
    if tick_sounds(builder) != [wave.get_path_name() for wave in waves]:
        check_result(builder.set_graph_input_default(SOUNDS_INPUT, LITERALS.create_object_array_meta_sound_literal(waves)),
                     'set the graph input ' + SOUNDS_INPUT)
        log(TICK_NAME, 'sets', SOUNDS_INPUT, 'to', ', '.join(wave.get_name() for wave in waves))
        changed = True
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


def import_take(name, effects):
    """Imports one coin take if missing (or again with VESTIGE_REIMPORT_AUDIO=1), sets its class and loading; returns it."""
    path = TICK_FOLDER + '/' + name
    if REIMPORT or not unreal.EditorAssetLibrary.does_asset_exist(path):
        source_file = os.path.join(EXPORT_FOLDER, name + '.wav')
        if not os.path.isfile(source_file):
            raise RuntimeError("can't find %s; run Art/Audio/prepare_money_tick.py first" % source_file)
        task = unreal.AssetImportTask()
        task.set_editor_property('filename', source_file)
        task.set_editor_property('destination_path', TICK_FOLDER)
        task.set_editor_property('destination_name', name)
        task.set_editor_property('automated', True)
        task.set_editor_property('replace_existing', True)
        task.set_editor_property('replace_existing_settings', True)
        task.set_editor_property('save', True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        log('imported', path)
    wave = unreal.load_asset(path)
    if not isinstance(wave, unreal.SoundWave):
        raise RuntimeError(path + ' is not a SoundWave')
    changed = False
    for property_name, value in (('sound_class_object', effects), ('looping', False),
                                 ('loading_behavior', unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD),
                                 ('sound_asset_compression_type', unreal.SoundAssetCompressionType.PCM)):
        if wave.get_editor_property(property_name) != value:
            wave.set_editor_property(property_name, value)
            changed = True
    if changed:
        wave.modify()
        save(wave)
    log('fact:', name, wave.get_class().get_name(), ',', wave.get_editor_property('num_channels'),
        'channel(s), %.3f s, looping' % wave.get_editor_property('duration'), wave.get_editor_property('looping'),
        ', class', wave.get_editor_property('sound_class_object').get_name(), ', loading',
        wave.get_editor_property('loading_behavior'), ', compression', wave.get_editor_property('sound_asset_compression_type'))
    return wave


def set_up_tick_sound():
    """Imports the takes and makes MSS_Money_CountTick, or sets its takes and tuning in place, and its sound class;
    returns it."""
    effects = unreal.load_asset(EFFECTS_CLASS)
    if not effects:
        raise RuntimeError('SCL_Effects is missing; run EditorScripts/SetUpAudio.py first')
    waves = [import_take(name, effects) for name in TICK_TAKES]
    editor = unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem)
    made = not unreal.EditorAssetLibrary.does_asset_exist(TICK)
    if made:
        _, result = editor.build_to_asset(build_tick(waves), METASOUND_AUTHOR, TICK_NAME, TICK_FOLDER)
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
    changed = set_tick_inputs(builder, waves)
    if metasound.get_editor_property('sound_class_object') != effects:
        metasound.set_editor_property('sound_class_object', effects)
        changed = True
    if changed or made:
        metasound.modify()
        save(metasound)
    else:
        log(TICK_NAME, 'already has its graph, takes, tuning and sound class')
    one_shot = 'UE.Source.OneShot' in metasound.get_editor_property('root_metasound_document').export_text()
    log('fact:', TICK_NAME, metasound.get_class().get_name(), ', class',
        metasound.get_editor_property('sound_class_object').get_name(), ', one-shot', one_shot,
        ', attenuation', metasound.get_editor_property('attenuation_settings'), ', sounds',
        ', '.join(path.rsplit('.', 1)[-1] for path in tick_sounds(builder)), ', inputs',
        ', '.join('%s %g' % (name, value) for name, _, value in TICK_INPUTS))
    return metasound


def set_tick_sound(blueprint, sound):
    """Sets WBP_Money's Count Tick Sound; returns whether it changed."""
    defaults = unreal.get_default_object(blueprint.generated_class())
    if defaults.get_editor_property('count_tick_sound') == sound:
        log('Count Tick Sound is already', sound.get_path_name())
        return False
    defaults.set_editor_property('count_tick_sound', sound)
    blueprint.modify()
    log('WBP_Money sets count_tick_sound =', sound.get_path_name())
    return True


def hud_line_state(money_blueprint):
    """Returns WBP_Hud's MoneyLine, WBP_Money's Count Tick Sound and whether the line already has it."""
    sound = unreal.get_default_object(money_blueprint.generated_class()).get_editor_property('count_tick_sound')
    line = unreal.find_object(tree_of(HUD), LINE_NAME)
    if not line:
        raise RuntimeError('WBP_Hud has no ' + LINE_NAME)
    return line, sound, line.get_editor_property('count_tick_sound') == sound


def follow_in_hud(money_blueprint):
    """Sets WBP_Hud's MoneyLine to WBP_Money's Count Tick Sound, which leaves the copy no override of its own."""
    line, sound, follows = hud_line_state(money_blueprint)
    if follows:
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
    """Replaces WBP_Hud's MoneyText with a MoneyLine; returns whether it did."""
    hud_blueprint = unreal.load_asset(HUD)
    tree = tree_of(HUD)
    if unreal.find_object(tree, LINE_NAME):
        log('WBP_Hud already has', LINE_NAME)
        return False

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
    return True


try:
    tick_sound = set_up_tick_sound()
    money, made = make_money_widget()
    changed = [made, set_preview_text(), set_tick_sound(money, tick_sound), place_in_hud(money)]
    hud = unreal.load_asset(HUD)
    follows = hud_line_state(money)[2]

    # The first compile after parts were taken out of a tree reports their stale variable GUIDs and drops them; compiling and
    # saving again leaves both assets without them, so the editor reports nothing when it loads them. WBP_Money compiles
    # before the HUD's line is set, so the line its compile reinstances already reads the new class default.
    if any(changed) or not follows:
        for _ in range(2):
            compile_clean(money)
            save(money)
            follow_in_hud(money)
            compile_clean(hud)
            save(hud)
    else:
        log('WBP_Money and WBP_Hud are current; nothing compiled or saved')
    report_hud_line()
    log('DONE')
except Exception as error:
    import traceback
    log('FAILED', error)
    log(traceback.format_exc())

open(LOG, 'w', encoding='utf-8').write('\n'.join(lines))
