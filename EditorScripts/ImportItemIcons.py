# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Imports the item icons and sets them on the items (Docs/Systems/02-Content.md, item icons).

Run headless with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/ImportItemIcons.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

For every DA_Item_<Name> in /Game/Vestige/Items it looks for Art/Export/Icons/T_Icon_<Name>.png, imports it to /Game/Vestige/UI/Icons
as T_Icon_<Name> (UserInterface2D compression, texture group UI, mipmaps (SimpleAverage), Never Stream, sRGB), sets the item's Icon to it and
saves the texture and the item. Saving the item matters: the Asset Manager reads an asset's bundle tags from what was saved with it
(Systems.md, section 2, pitfalls). An item with no PNG is left as it is and named in the log. Safe to run again.
Writes its log to Saved/ImportItemIcons.log.
"""
import os
import unreal

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG = os.path.join(PROJECT, 'Saved', 'ImportItemIcons.log')
SOURCE = os.path.join(PROJECT, 'Art', 'Export', 'Icons')
DESTINATION = '/Game/Vestige/UI/Icons'
ITEMS = '/Game/Vestige/Items'
lines = []


def log(*args):
    text = ' '.join(str(a) for a in args)
    lines.append(text)
    unreal.log('VestigeIcons: ' + text)


def import_texture(png_path, name):
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', png_path)
    task.set_editor_property('destination_path', DESTINATION)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(DESTINATION + '/' + name)
    if not texture:
        return None
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)  # drawn at 44 px from 128: mips keep the edge and outline clean
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    return texture


def log_texture_facts(texture):
    """The facts the art review checks, so it needn't open the editor."""
    mips = None
    for getter in ('get_num_mips', 'blueprint_get_num_mips'):
        if mips is None and hasattr(texture, getter):
            mips = getattr(texture, getter)()
    log('  texture:', texture.get_name(),
        'size', texture.blueprint_get_size_x(), 'x', texture.blueprint_get_size_y(),
        '| compression', texture.get_editor_property('compression_settings'),
        '| lod group', texture.get_editor_property('lod_group'),
        '| mip gen', texture.get_editor_property('mip_gen_settings'),
        '| mips', mips if mips is not None else 'not exposed to Python',
        '| never stream', texture.get_editor_property('never_stream'),
        '| sRGB', texture.get_editor_property('srgb'))


def main():
    imported = 0
    missing = []
    for asset_path in unreal.EditorAssetLibrary.list_assets(ITEMS):
        item = unreal.load_asset(asset_path)
        item_name = item.get_name()
        if not item_name.startswith('DA_Item_'):
            continue
        short = item_name[len('DA_Item_'):]
        texture_name = 'T_Icon_' + short
        png = os.path.join(SOURCE, texture_name + '.png')
        if not os.path.isfile(png):
            missing.append(short)
            continue
        texture = import_texture(png, texture_name)
        if not texture:
            log('ERROR could not import', png)
            continue
        item.set_editor_property('icon', texture)
        unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
        unreal.EditorAssetLibrary.save_loaded_asset(item, False)
        log('icon set:', item_name, '->', item.get_editor_property('icon').get_path_name())
        log_texture_facts(texture)
        imported += 1
    log('imported', imported, 'icons; no PNG for:', ', '.join(missing) if missing else 'none')


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        import traceback
        log('FAILED', error)
        log(traceback.format_exc())
    with open(LOG, 'w', encoding='utf-8') as output:
        output.write('\n'.join(lines))
