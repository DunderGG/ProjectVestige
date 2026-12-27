# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import (or reimport) one prop mesh built on Art/Blender/vestige_art/ (Art/README.md, "Importing into Unreal"),
headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/ImportProp.py SM_ShippingBin" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

The asset name is the argument; the FBX is Art/Export/<name>.fbx and the mesh /Game/Vestige/Meshes/<name>.
A prop SM_<Name> with a folder Art/Export/<Name>/ is textured: the folder holds T_<Name>_BaseColor.png, T_<Name>_ARM.png
and T_<Name>_Normal.png, and the mesh has a slot MI_<Name> for them. SM_Hob is the first. For a textured prop, replace
-nullrhi with -AllowCommandletRendering: without it no material compiles, so the check of M_PropTextured fails.

1. Imports the FBX through the Interchange manager with a pipeline override, or reimports the existing mesh with
   the same override (a plain editor reimport would bring back generated materials and collision): static mesh only,
   Nanite on, no LODs, no lightmap UVs, collision from the UCX_<name>_NN shapes only, no new materials. A textured
   prop also keeps the FBX's normals, and its tangents are computed with MikkTSpace, as its normal map was baked for.
2. Gives each material slot the instance of its name, /Game/Vestige/Materials/MI_Prop_<Key>. A missing instance is
   made from M_Prop with the key's colour and roughness from Art/Blender/vestige_art/palette.py; an existing one
   is left as it is, and a value that differs from the palette is reported, not changed.
   A textured prop's slot MI_<Name> gets the instance MI_<Name> of M_PropTextured with the three textures, imported (or
   reimported) into /Game/Vestige/Textures/<Name>. The Tint of an instance that exists is left as it is. M_PropTextured
   is made if it is missing; one that exists is checked, not changed. Its static switch PeelingPaint, off unless an
   instance turns it on, is for the farmhouse kit (ImportHouseKit.py): ARM's blue is then a paint mask, not metallic.
3. Nanite with its fallback at 100% of the triangles (FallbackTarget PercentTriangles, FallbackPercentTriangles 1).
4. Cast shadow on every section, except for the props in NO_SHADOW (CONTRIBUTING.md, Budgets).
5. Checks what Unreal made against the FBX (as many convex hulls as UCX_ shapes, none for a collision=False prop) and
   prints the facts: triangles, bounds, Nanite, simple collision shapes, sockets,
   slots and their materials, cast shadow per section. A reimport fails unless the mesh was imported from
   Art/Export/<name>.fbx. For a textured prop it also checks the mesh's normal and tangent settings, the textures'
   settings, the instance's textures, and M_PropTextured's parameters, sampler types, what feeds each input,
   usage flags and compile errors.

ImportHouseKit.py uses this script's functions for the kit's meshes and textures.

It saves the mesh, a textured prop's textures and instance, and any other instance or M_PropTextured it made, only
after the checks pass, and nothing else: it places nothing in a level and makes no Blueprint.
Every line it prints starts with "ImportProp:".
"""

import os
import re
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared  # noqa: E402

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
EXPORT_DIR = os.path.join(PROJECT_DIR, "Art", "Export")
MESHES_FOLDER = "/Game/Vestige/Meshes"
MATERIALS_FOLDER = "/Game/Vestige/Materials"
TEXTURES_FOLDER = "/Game/Vestige/Textures"
PARENT_MATERIAL = MATERIALS_FOLDER + "/M_Prop"
TEXTURED_PARENT_NAME = "M_PropTextured"
COLOR_PARAMETER = "BaseColor"
ROUGHNESS_PARAMETER = "Roughness"
TINT_PARAMETER = "Tint"
WOOD_TINT_PARAMETER = "WoodTint"  # the bare wood under peeling paint
PEELING_PAINT_PARAMETER = "PeelingPaint"
# Props whose sections don't cast shadows (Art/README.md, "Importing into Unreal", step 4).
NO_SHADOW = {"SM_Sprinkler"}
# The palette's linear colours are rounded when they are typed or stored; a difference below this isn't reported.
COLOR_TOLERANCE = 0.002


class TextureMap:
    """One of a textured prop's maps: its texture parameter in M_PropTextured is its name, and so is its file's ending.

    The parent's default is an engine texture of the same kind, so the sampler is valid with no texture set."""

    def __init__(self, name, srgb, compression, lod_group, sampler_type, default_texture):
        self.name = name
        self.sampler_type = sampler_type
        self.default_texture = default_texture
        self.settings = (
            ("srgb", srgb),
            ("compression_settings", compression),
            ("lod_group", lod_group),
            ("flip_green_channel", False),  # the normal map is already in Unreal's direction
            ("virtual_texture_streaming", False),  # the samplers aren't virtual ones
        )


TEXTURE_MAPS = (
    TextureMap("BaseColor", True, unreal.TextureCompressionSettings.TC_DEFAULT, unreal.TextureGroup.TEXTUREGROUP_WORLD,
               unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, "/Engine/EngineMaterials/DefaultDiffuse"),
    TextureMap("ARM", False, unreal.TextureCompressionSettings.TC_MASKS, unreal.TextureGroup.TEXTUREGROUP_WORLD,
               unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, "/Engine/EngineMaterials/DefaultDiffuse_TC_Masks"),
    TextureMap("Normal", False, unreal.TextureCompressionSettings.TC_NORMALMAP,
               unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,
               "/Engine/EngineMaterials/DefaultNormal"),
)
# The material property, the texture parameter and its output that feeds it. Metallic and the base colour go through the
# PeelingPaint switch (add_peeling_paint).
TEXTURED_PARENT_INPUTS = (
    (unreal.MaterialProperty.MP_AMBIENT_OCCLUSION, "ARM", "R"),
    (unreal.MaterialProperty.MP_ROUGHNESS, "ARM", "G"),
    (unreal.MaterialProperty.MP_NORMAL, "Normal", "RGB"),
)
# Without its flag, a packaged build draws the engine's default material instead.
TEXTURED_PARENT_USAGES = (unreal.MaterialUsage.MATUSAGE_NANITE, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.append(os.path.join(PROJECT_DIR, "Art", "Blender"))
from vestige_art.palette import PALETTE, PREFIX, hex_to_linear  # noqa: E402


def log(message):
    Shared.log("ImportProp", message)


def warn(message):
    unreal.log_warning("ImportProp: " + message)


def fail(message):
    Shared.fail("ImportProp", message)


def save(asset):
    Shared.save(asset, log, fail)


def asset_name_from_arguments():
    names = [arg for arg in sys.argv[1:] if not arg.startswith("-")]
    if len(names) != 1 or not names[0].startswith("SM_"):
        fail("Give one mesh name, such as SM_ShippingBin, after the script's path (got " + str(sys.argv[1:]) + ")")
    return names[0]


def texture_sources(name):
    """The textured prop's PNG per map name, or None for a prop with no textures."""
    base_name = name[len("SM_"):]
    folder = os.path.join(EXPORT_DIR, base_name)
    if not os.path.isdir(folder):
        return None
    sources = {}
    for texture_map in TEXTURE_MAPS:
        source = os.path.join(folder, "T_%s_%s.png" % (base_name, texture_map.name))
        if not os.path.isfile(source):
            fail("Can't find " + source + "; run the prop's script in Art/Blender first")
        sources[texture_map.name] = source
    return sources


def make_pipeline(has_collision, textured):
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_property("use_source_name_for_asset", True)
    common = pipeline.get_editor_property("common_meshes_properties")
    common.set_editor_property("import_lods", False)
    if textured:  # the FBX's normals hold the soft edges, and it has no tangents
        common.set_editor_property("recompute_normals", False)
        common.set_editor_property("recompute_tangents", True)
        common.set_editor_property("use_mikk_t_space", True)
    meshes = pipeline.get_editor_property("mesh_pipeline")
    meshes.set_editor_property("import_static_meshes", True)
    meshes.set_editor_property("import_skeletal_meshes", False)
    meshes.set_editor_property("import_geometry_caches", False)
    meshes.set_editor_property("build_nanite", True)
    meshes.set_editor_property("generate_lightmap_u_vs", False)
    meshes.set_editor_property("collision", has_collision)  # off without UCX_ shapes, or a hull is generated
    meshes.set_editor_property("import_collision_according_to_mesh_name", True)
    meshes.set_editor_property("force_collision_primitive_generation", False)
    materials = pipeline.get_editor_property("material_pipeline")
    materials.set_editor_property("import_materials", True)
    materials.set_editor_property("reuse_existing_materials", True)
    materials.set_editor_property("search_location", unreal.InterchangeMaterialSearchLocation.UNDER_PARENT)
    materials.set_editor_property("create_new_materials", False)
    return pipeline


def import_parameters(pipeline, reimport_asset):
    parameters = unreal.ImportAssetParameters()
    parameters.set_editor_property("is_automated", True)
    parameters.set_editor_property("replace_existing", True)
    parameters.set_editor_property("override_pipelines", [unreal.SoftObjectPath(pipeline.get_path_name())])
    if reimport_asset is not None:
        parameters.set_editor_property("reimport_asset", reimport_asset)
    return parameters


def fbx_path(name):
    fbx = os.path.join(EXPORT_DIR, name + ".fbx")
    if not os.path.isfile(fbx):
        fail("Can't find " + fbx + "; run its script in Art/Blender first")
    return fbx


def count_collision_shapes(fbx, name):
    """The number of distinct UCX_<name>_NN objects in the FBX: their names are stored as plain bytes, binary or
    ASCII FBX alike. Zero for a prop built with collision=False (Art/README.md, "Adding an asset")."""
    with open(fbx, "rb") as stream:
        data = stream.read()
    return len(set(re.findall(rb"UCX_" + re.escape(name.encode("ascii")) + rb"_\d+", data)))


def same_file(first, second):
    return os.path.normcase(os.path.abspath(first)) == os.path.normcase(os.path.abspath(second))


def check_reimport_source(mesh, fbx):
    import_data = mesh.get_editor_property("asset_import_data")
    source = import_data.get_first_filename() if import_data is not None else ""
    if not source or not same_file(source, fbx):
        fail(mesh.get_path_name() + " was imported from " + (source or "an unknown file") + ", not " + fbx
             + "; reimport it by hand or delete it first")


def import_mesh(name, fbx, has_collision, textured):
    mesh_path = MESHES_FOLDER + "/" + name
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    pipeline = make_pipeline(has_collision, textured)  # kept referenced until the import is done
    existing = None
    if unreal.EditorAssetLibrary.does_asset_exist(mesh_path):
        existing = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if existing is not None:
        check_reimport_source(existing, fbx)
        result = manager.reimport_asset(existing, import_parameters(pipeline, existing))
        verb = "reimported"
    else:
        source = unreal.InterchangeManager.create_source_data(fbx)
        result = manager.import_asset(MESHES_FOLDER, source, import_parameters(pipeline, None))
        verb = "imported"
    succeeded = result[0] if isinstance(result, tuple) else result
    if not succeeded:
        fail("Interchange couldn't import " + fbx)
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if mesh is None or not isinstance(mesh, unreal.StaticMesh):
        fail("Importing " + fbx + " didn't give a StaticMesh at " + mesh_path)
    log(verb + " " + fbx + " as " + mesh_path)
    return mesh


def check_palette_values(instance, key):
    hex_color, roughness = PALETTE[key]
    expected = hex_to_linear(hex_color)
    color = unreal.MaterialEditingLibrary.get_material_instance_vector_parameter_value(instance, COLOR_PARAMETER)
    actual = (color.r, color.g, color.b)
    if any(abs(a - e) > COLOR_TOLERANCE for a, e in zip(actual, expected)):
        warn("%s's %s is %s, the palette says %s (linear %s)" % (instance.get_name(), COLOR_PARAMETER,
             tuple(round(c, 4) for c in actual), hex_color, tuple(round(c, 4) for c in expected)))
    actual_roughness = unreal.MaterialEditingLibrary.get_material_instance_scalar_parameter_value(
        instance, ROUGHNESS_PARAMETER)
    if abs(actual_roughness - roughness) > COLOR_TOLERANCE:
        warn("%s's %s is %.3f, the palette says %.3f" % (instance.get_name(), ROUGHNESS_PARAMETER,
             actual_roughness, roughness))


def find_or_make_instance(slot_name, made):
    if not slot_name.startswith(PREFIX) or slot_name[len(PREFIX):] not in PALETTE:
        fail("The slot " + slot_name + " isn't " + PREFIX + "<a key of vestige_art/palette.py>")
    key = slot_name[len(PREFIX):]
    path = MATERIALS_FOLDER + "/" + slot_name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        instance = unreal.EditorAssetLibrary.load_asset(path)
        check_palette_values(instance, key)
        return instance
    parent = unreal.EditorAssetLibrary.load_asset(PARENT_MATERIAL)
    if parent is None:
        fail("Can't load " + PARENT_MATERIAL + " (Art/README.md, \"Importing into Unreal\", step 1)")
    instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        slot_name, MATERIALS_FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if instance is None:
        fail("Can't create " + path)
    hex_color, roughness = PALETTE[key]
    red, green, blue = hex_to_linear(hex_color)
    unreal.MaterialEditingLibrary.set_material_instance_parent(instance, parent)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        instance, COLOR_PARAMETER, unreal.LinearColor(red, green, blue, 1.0))
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(instance, ROUGHNESS_PARAMETER, roughness)
    unreal.MaterialEditingLibrary.update_material_instance(instance)
    # Saved by main() after the check, with the mesh.
    log("made " + path + " from " + hex_color + ", roughness " + str(roughness))
    made.append(instance)
    return instance


def import_texture(source, folder, texture_name, texture_map):
    """One texture with its map's settings, imported or reimported, unsaved."""
    task = Shared.create_asset_import_task(source, folder, texture_name, save=False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.EditorAssetLibrary.load_asset(folder + "/" + texture_name)
    if texture not in list(task.get_objects()) or not isinstance(texture, unreal.Texture2D):
        fail("Importing " + source + " didn't give a Texture2D in " + folder)
    Shared.set_properties_if_different(texture, texture_map.settings)
    log("imported " + texture.get_path_name())
    return texture


def import_textures(name, sources):
    """The prop's textures per map name, imported or reimported, unsaved."""
    base_name = name[len("SM_"):]
    return {texture_map.name: import_texture(sources[texture_map.name], TEXTURES_FOLDER + "/" + base_name,
                                             "T_%s_%s" % (base_name, texture_map.name), texture_map)
            for texture_map in TEXTURE_MAPS}


def connect_expressions(source, output, target, target_input):
    if not unreal.MaterialEditingLibrary.connect_material_expressions(source, output, target, target_input):
        fail("Can't connect %s to %s's %s" % (source.get_name(), target.get_name(), target_input))


def connect_property(expression, output, material_property):
    if not unreal.MaterialEditingLibrary.connect_material_property(expression, output, material_property):
        fail("Can't connect %s's output %s to %s" % (expression.get_name(), output or "(first)", material_property))


def make_tint(material, name, x, y):
    tint = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionVectorParameter, x, y)
    tint.set_editor_property("parameter_name", name)
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    return tint


def add_peeling_paint(material, arm, tint, tinted):
    """The static switch PeelingPaint. Off, the base colour is multiplied by Tint and ARM's blue is metallic. On, ARM's
    blue is a paint mask (1 paint, 0 bare wood) that picks between Tint and WoodTint, and nothing is metal.

    arm and tint are the ARM sampler and the Tint parameter; tinted is the base colour's multiply."""
    library = unreal.MaterialEditingLibrary
    wood_tint = make_tint(material, WOOD_TINT_PARAMETER, -1150, -450)
    peeling = library.create_material_expression(material, unreal.MaterialExpressionStaticBoolParameter, -800, -600)
    peeling.set_editor_property("parameter_name", PEELING_PAINT_PARAMETER)
    peeling.set_editor_property("default_value", False)
    painted = library.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, -800, -450)
    not_metal = library.create_material_expression(material, unreal.MaterialExpressionConstant, -550, 300)
    not_metal.set_editor_property("r", 0.0)
    tint_switch = library.create_material_expression(material, unreal.MaterialExpressionStaticSwitch, -550, -300)
    metallic_switch = library.create_material_expression(material, unreal.MaterialExpressionStaticSwitch, -350, 350)
    for source, output, target, target_input in (
            (wood_tint, "", painted, "A"), (tint, "", painted, "B"), (arm, "B", painted, "Alpha"),
            (painted, "", tint_switch, "True"), (tint, "", tint_switch, "False"), (peeling, "", tint_switch, "Value"),
            (tint_switch, "", tinted, "B"),
            (not_metal, "", metallic_switch, "True"), (arm, "B", metallic_switch, "False"),
            (peeling, "", metallic_switch, "Value")):
        connect_expressions(source, output, target, target_input)
    connect_property(metallic_switch, "", unreal.MaterialProperty.MP_METALLIC)


def build_textured_parent(material):
    """M_PropTextured's graph: BaseColor times Tint, ARM's red, green and blue as ambient occlusion, roughness and
    metallic, the normal map, and the switch that turns ARM's blue into a paint mask."""
    library = unreal.MaterialEditingLibrary
    samples = {}
    for index, texture_map in enumerate(TEXTURE_MAPS):
        sample = library.create_material_expression(
            material, unreal.MaterialExpressionTextureSampleParameter2D, -800, 300 * index)
        sample.set_editor_property("parameter_name", texture_map.name)
        # Not EditorAssetLibrary: it doesn't find every engine asset (it misses DefaultDiffuse_TC_Masks).
        default_texture = unreal.load_asset(texture_map.default_texture)
        if default_texture is None:
            fail("Can't load " + texture_map.default_texture)
        sample.set_editor_property("texture", default_texture)
        sample.set_editor_property("sampler_type", texture_map.sampler_type)
        samples[texture_map.name] = sample
    tint = make_tint(material, TINT_PARAMETER, -1150, -250)
    tinted = library.create_material_expression(material, unreal.MaterialExpressionMultiply, -350, -100)
    connect_expressions(samples["BaseColor"], "RGB", tinted, "A")
    add_peeling_paint(material, samples["ARM"], tint, tinted)
    connect_property(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for material_property, map_name, output in TEXTURED_PARENT_INPUTS:
        connect_property(samples[map_name], output, material_property)
    for usage in TEXTURED_PARENT_USAGES:
        library.set_base_material_usage(material, usage, True)


def find_or_make_textured_parent(made):
    path = MATERIALS_FOLDER + "/" + TEXTURED_PARENT_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return Shared.load(path, fail)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        TEXTURED_PARENT_NAME, MATERIALS_FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        fail("Can't create " + path)
    build_textured_parent(material)
    log("made " + path)
    made.append(material)
    return material


def is_tint(node, name):
    """Whether node is the colour parameter of that name, white by default."""
    if not isinstance(node, unreal.MaterialExpressionVectorParameter):
        return False
    color = node.get_editor_property("default_value")
    return str(node.get_editor_property("parameter_name")) == name and (color.r, color.g, color.b) == (1.0, 1.0, 1.0)


def uses_output(target, source, output):
    return unreal.MaterialEditingLibrary.get_input_node_output_name_for_material_expression(target, source) == output


def peeling_paint_branches(material, switch, what):
    """The nodes a switch takes when PeelingPaint is on and when it is off. Fails unless the switch follows that
    parameter and the parameter is off by default."""
    if not isinstance(switch, unreal.MaterialExpressionStaticSwitch):
        fail("%s's %s doesn't go through the %s switch" % (material.get_name(), what, PEELING_PAINT_PARAMETER))
    switched_on, switched_off, value = unreal.MaterialEditingLibrary.get_inputs_for_material_expression(material, switch)
    if (not isinstance(value, unreal.MaterialExpressionStaticBoolParameter)
            or str(value.get_editor_property("parameter_name")) != PEELING_PAINT_PARAMETER):
        fail("%s's %s switch doesn't follow %s" % (material.get_name(), what, PEELING_PAINT_PARAMETER))
    if value.get_editor_property("default_value"):
        fail("%s's %s should be off by default" % (material.get_name(), PEELING_PAINT_PARAMETER))
    return switched_on, switched_off


def check_metallic(material, arm):
    switch = unreal.MaterialEditingLibrary.get_material_property_input_node(
        material, unreal.MaterialProperty.MP_METALLIC)
    painted, plain = peeling_paint_branches(material, switch, "metallic")
    if plain != arm or not uses_output(switch, arm, "B"):
        fail("%s's metallic isn't ARM's B with %s off" % (material.get_name(), PEELING_PAINT_PARAMETER))
    if not isinstance(painted, unreal.MaterialExpressionConstant) or painted.get_editor_property("r") != 0.0:
        fail("%s's metallic isn't 0 with %s on" % (material.get_name(), PEELING_PAINT_PARAMETER))


def check_base_color(material, base_color, arm):
    library = unreal.MaterialEditingLibrary
    tinted = library.get_material_property_input_node(material, unreal.MaterialProperty.MP_BASE_COLOR)
    if not isinstance(tinted, unreal.MaterialExpressionMultiply):
        fail("%s's base colour isn't BaseColor times a tint" % material.get_name())
    texture, switch = library.get_inputs_for_material_expression(material, tinted)
    if texture != base_color or not uses_output(tinted, base_color, "RGB"):
        fail("%s's base colour doesn't multiply BaseColor's RGB" % material.get_name())
    painted, plain = peeling_paint_branches(material, switch, "tint")
    if not is_tint(plain, TINT_PARAMETER):
        fail("%s's base colour isn't BaseColor times %s with %s off" % (
            material.get_name(), TINT_PARAMETER, PEELING_PAINT_PARAMETER))
    if isinstance(painted, unreal.MaterialExpressionLinearInterpolate):
        wood, paint, mask = library.get_inputs_for_material_expression(material, painted)
        if is_tint(wood, WOOD_TINT_PARAMETER) and paint == plain and mask == arm and uses_output(painted, arm, "B"):
            return
    fail("%s's tint isn't lerp(%s, %s, ARM's B) with %s on" % (
        material.get_name(), WOOD_TINT_PARAMETER, TINT_PARAMETER, PEELING_PAINT_PARAMETER))


def check_textured_parent_inputs(material, samplers):
    """Fails unless each material property is fed by the right output, so a swapped channel doesn't go unseen."""
    library = unreal.MaterialEditingLibrary
    for material_property, map_name, output in TEXTURED_PARENT_INPUTS:
        node = library.get_material_property_input_node(material, material_property)
        actual = library.get_material_property_input_node_output_name(material, material_property)
        if node != samplers[map_name] or actual != output:
            fail("%s's %s should be fed by %s's %s, not by %s's %s" % (
                material.get_name(), material_property, map_name, output, node.get_name() if node else "nothing", actual))
    check_metallic(material, samplers["ARM"])
    check_base_color(material, samplers["BaseColor"], samplers["ARM"])


def check_textured_parent(material):
    library = unreal.MaterialEditingLibrary
    samplers = {}
    for expression in library.get_material_expressions(material):
        if isinstance(expression, unreal.MaterialExpressionTextureSampleParameter2D):
            samplers[str(expression.get_editor_property("parameter_name"))] = expression
    for texture_map in TEXTURE_MAPS:
        sampler = samplers.get(texture_map.name)
        if sampler is None:
            fail(material.get_name() + " has no texture parameter " + texture_map.name)
        if sampler.get_editor_property("sampler_type") != texture_map.sampler_type:
            fail("%s's %s isn't sampled as %s" % (material.get_name(), texture_map.name, texture_map.sampler_type))
    check_textured_parent_inputs(material, samplers)
    for usage in TEXTURED_PARENT_USAGES:
        if not library.has_material_usage(material, usage):
            fail("%s isn't set to be used with %s" % (material.get_name(), usage))
    Shared.check_material_compiles(material, fail)
    log("%s: samplers, inputs, usage flags and compile checked" % material.get_name())


def find_or_make_textured_instance(instance_name, parent):
    """An instance of M_PropTextured in the materials folder, unsaved."""
    path = MATERIALS_FOLDER + "/" + instance_name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        instance = Shared.load(path, fail)
        if instance.get_editor_property("parent") != parent:
            fail(path + " isn't an instance of " + TEXTURED_PARENT_NAME)
    else:
        instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            instance_name, MATERIALS_FOLDER, unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew())
        if instance is None:
            fail("Can't create " + path)
        unreal.MaterialEditingLibrary.set_material_instance_parent(instance, parent)
        log("made " + path)
    return instance


def set_up_textured_instance(name, textures, made):
    """MI_<Name> with the prop's textures, unsaved. Returns the instance and its parent."""
    parent = find_or_make_textured_parent(made)
    instance = find_or_make_textured_instance("MI_" + name[len("SM_"):], parent)
    for map_name, texture in textures.items():
        unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(instance, map_name, texture)
    return instance, parent


def assign_materials(mesh, textured_instance):
    """Returns the instances it made, unsaved. textured_instance is the textured prop's MI_<Name>, or None."""
    made = []
    textured_slots = 0
    slots = list(mesh.get_editor_property("static_materials"))
    changed = False
    for index, slot in enumerate(slots):
        slot_name = str(slot.get_editor_property("material_slot_name"))
        if textured_instance is not None and slot_name == textured_instance.get_name():
            instance = textured_instance
            textured_slots += 1
        else:
            instance = find_or_make_instance(slot_name, made)
        if slot.get_editor_property("material_interface") != instance:
            slot.set_editor_property("material_interface", instance)
            slots[index] = slot
            changed = True
    if textured_instance is not None and textured_slots != 1:
        fail("%s has %d slots named %s, not one" % (mesh.get_name(), textured_slots, textured_instance.get_name()))
    if changed:
        mesh.modify()
        mesh.set_editor_property("static_materials", slots)
        log("set the slots' materials by slot name")
    return made


def set_nanite(mesh, editor):
    settings = editor.get_nanite_settings(mesh)
    settings.set_editor_property("enabled", True)
    settings.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
    settings.set_editor_property("fallback_percent_triangles", 1.0)
    settings.set_editor_property("keep_percent_triangles", 1.0)
    editor.set_nanite_settings(mesh, settings, apply_changes=True)


def set_shadows(mesh, editor, cast_shadow):
    for section in range(mesh.get_num_sections(0)):
        if editor.is_section_cast_shadow_enabled(mesh, 0, section) != cast_shadow:
            editor.enable_section_cast_shadow(mesh, cast_shadow, 0, section)


def check_and_report(mesh, editor, cast_shadow, expected_hulls):
    body = mesh.get_editor_property("body_setup")
    shapes = body.get_editor_property("agg_geom")
    convex = len(shapes.get_editor_property("convex_elems"))
    other = (len(shapes.get_editor_property("box_elems")) + len(shapes.get_editor_property("sphere_elems"))
             + len(shapes.get_editor_property("sphyl_elems")))
    nanite = editor.get_nanite_settings(mesh)
    bounds = mesh.get_bounding_box()
    size = bounds.max - bounds.min
    log("triangles (LOD 0, the 100%% fallback): %d, vertices %d, LODs %d" % (
        mesh.get_num_triangles(0), mesh.get_num_vertices(0), editor.get_lod_count(mesh)))
    log("bounds (cm): min (%.1f, %.1f, %.1f) max (%.1f, %.1f, %.1f), size %.1f x %.1f x %.1f" % (
        bounds.min.x, bounds.min.y, bounds.min.z, bounds.max.x, bounds.max.y, bounds.max.z, size.x, size.y, size.z))
    log("Nanite %s, fallback target %s at %.2f, keep %.2f" % (
        "on" if nanite.get_editor_property("enabled") else "off", nanite.get_editor_property("fallback_target"),
        nanite.get_editor_property("fallback_percent_triangles"), nanite.get_editor_property("keep_percent_triangles")))
    log("simple collision: %d convex hull(s), %d other shape(s), complexity %s" % (
        convex, other, body.get_editor_property("collision_trace_flag")))
    # Sockets is protected in Python; the sockets an FBX makes have no tag, so this lists them all.
    log("sockets: %d" % len(mesh.get_sockets_by_tag("")))
    for slot in mesh.get_editor_property("static_materials"):
        material = slot.get_editor_property("material_interface")
        log("slot %s -> %s" % (slot.get_editor_property("material_slot_name"),
                               material.get_path_name() if material else "none"))
    shadows = [editor.is_section_cast_shadow_enabled(mesh, 0, s) for s in range(mesh.get_num_sections(0))]
    log("cast shadow per section: %s" % shadows)
    if not nanite.get_editor_property("enabled"):
        fail("Nanite is off")
    if convex != expected_hulls or other != 0:
        fail("The collision should be the FBX's %d UCX_ hull(s) and nothing else" % expected_hulls)
    if any(shadow != cast_shadow for shadow in shadows):
        fail("A section's cast shadow isn't " + str(cast_shadow))


def check_normals(mesh, editor):
    build = editor.get_lod_build_settings(mesh, 0)
    normals, tangents, mikk = (build.get_editor_property(setting) for setting in (
        "recompute_normals", "recompute_tangents", "use_mikk_t_space"))
    log("recompute normals %s, recompute tangents %s, MikkTSpace %s" % (normals, tangents, mikk))
    if normals or not tangents or not mikk:
        fail("The mesh should keep the FBX's normals and compute its tangents with MikkTSpace")


def check_texture(texture, texture_map):
    log("%s: %d x %d, %s" % (texture.get_name(), texture.blueprint_get_size_x(), texture.blueprint_get_size_y(),
                             ", ".join("%s %s" % (setting, texture.get_editor_property(setting))
                                       for setting, _ in texture_map.settings)))
    for setting, expected in texture_map.settings:
        if texture.get_editor_property(setting) != expected:
            fail("%s's %s isn't %s" % (texture.get_name(), setting, expected))


def check_instance_texture(instance, texture_map, texture):
    if unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(
            instance, texture_map.name) != texture:
        fail("%s's %s isn't %s" % (instance.get_name(), texture_map.name, texture.get_name()))


def check_textured(mesh, editor, instance, parent, textures):
    check_normals(mesh, editor)
    for texture_map in TEXTURE_MAPS:
        check_texture(textures[texture_map.name], texture_map)
        check_instance_texture(instance, texture_map, textures[texture_map.name])
    check_textured_parent(parent)


def main():
    name = asset_name_from_arguments()
    unreal.load_module("StaticMeshEditor")  # the subsystem isn't loaded in a commandlet until its module is
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if editor is None:
        fail("No StaticMeshEditorSubsystem")
    cast_shadow = name not in NO_SHADOW
    fbx = fbx_path(name)
    hulls = count_collision_shapes(fbx, name)
    log("%s has %d UCX_ shape(s)" % (fbx, hulls))
    sources = texture_sources(name)
    textured = sources is not None
    mesh = import_mesh(name, fbx, hulls > 0, textured)
    made = []  # what to save beside the mesh, a parent before its instance
    instance = None
    if textured:
        textures = import_textures(name, sources)
        made += textures.values()
        instance, parent = set_up_textured_instance(name, textures, made)
        made.append(instance)
    made += assign_materials(mesh, instance)
    set_nanite(mesh, editor)
    set_shadows(mesh, editor, cast_shadow)
    # Check before saving: a failed check leaves the mesh and everything made or imported for it unsaved, and the
    # headless editor exits without saving them.
    check_and_report(mesh, editor, cast_shadow, hulls)
    if textured:
        check_textured(mesh, editor, instance, parent, textures)
    for asset in made:
        save(asset)
    save(mesh)
    log("done")


if __name__ == "__main__":
    main()
