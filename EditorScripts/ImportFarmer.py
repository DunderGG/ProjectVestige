# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Import (or import again) the farmer: her body, clothes, standing pose and hair (Docs/Systems/13-Animation.md,
"The farmer's body and hair"), in an off-screen editor, with every other Unreal closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor.exe on PATH:

    UnrealEditor.exe "%CD:\=/%/Vestige.uproject" -RenderOffScreen -unattended -nosplash -nosound -NoVerifyGC -nop4 ^
        -EnablePlugins=PythonScriptPlugin,AlembicHairImporter ^
        -ExecCmds="py %CD:\=/%/EditorScripts/ImportFarmer.py" -abslog="%CD:\=/%/Saved/Logs/ImportFarmer.log"

Not a commandlet and not -nullrhi: the hair's import and the materials need a renderer. The script closes the editor when
it is done, also after an error, so read the log: its last line is "ImportFarmer: done" only when everything worked.

From Art/Export/Farmer into /Game/Vestige/Characters/Farmer, always updating the asset that is there:

1. The seven textures, T_Farmer_*_BaseColor (with the roughness in its alpha, except the eyes') and _Normal.
2. The seven materials, M_Farmer_*, built here.
3. SK_Farmer on the template's SK_Mannequin, with a material in each of its six slots and PA_Mannequin.
4. AS_Farmer_Idle, her standing pose, with the root bone's scale back to 1 and the foot targets at her feet.
5. Groom_Farmer_Hair, of which only the ponytail (the group Group_1) is simulated, and its binding to the body.
6. Checks all of it, prints the facts and only then saves what changed. The engine's function that makes a new binding saves
   it at once in an open editor, but not with -unattended, so a failed check leaves nothing on disk.

A file that hasn't changed since its import is skipped. MATERIALS_VERSION and HAIR_VERSION below force their own part: raise
one when you change how that part is made. The environment variable VESTIGE_FARMER_IMPORT_ALL=1 forces everything. The body
and the standing pose have no version: after changing how they are imported, or fix_idle, run once with that variable set.
The textures in the project still have their old names, ending in _D and _N: a renamed asset is a new file in Git LFS, 66 MB for
all seven, so that waits for the next run that is needed anyway. Delete those seven before it, whatever it is for. The run makes
the new ones and builds the materials with them. While an old one is there, the script stops before it changes anything.
Afterwards, take this paragraph, OLD_TEXTURE_NAMES and check_old_textures out, with their tests.
Nothing else is ever deleted to be made again: BP_PlayerCharacter holds the binding, and Unreal would make a second one beside it.
Use this script for a changed hair file, not the editor's Reimport command, which keeps the simulation on while the hair's
guide strands are missing.

It doesn't touch BP_PlayerCharacter; SetUpFarmer.py does. Every line it prints starts with "ImportFarmer:".
"""

import os
import sys

import unreal

sys.dont_write_bytecode = True  # no __pycache__ folder in the repository
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import ImportHouseKit, Shared  # noqa: E402

FOLDER = "/Game/Vestige/Characters/Farmer"
SOURCE_FOLDER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Art", "Export", "Farmer")
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
BODIES = "/Game/Characters/Mannequins/Rigs/PA_Mannequin"  # the mannequin's collision shapes: she stands on the same bones

MESH_NAME = "SK_Farmer"
IDLE_NAME = "AS_Farmer_Idle"
GROOM_NAME = "Groom_Farmer_Hair"
BINDING_NAME = "Groom_Farmer_Hair_Binding"
HAIR_MATERIAL_NAME = "M_Farmer_Hair"
HEAD_SLOT = "M_Farmer_Head"
TEXTURE_NAMES = ("T_Farmer_Body_BaseColor", "T_Farmer_Body_Normal", "T_Farmer_Head_BaseColor", "T_Farmer_Head_Normal",
                 "T_Farmer_Top_BaseColor", "T_Farmer_Top_Normal", "T_Farmer_Eyes_BaseColor")
OLD_TEXTURE_NAMES = ("T_Farmer_Body_D", "T_Farmer_Body_N", "T_Farmer_Head_D", "T_Farmer_Head_N",
                     "T_Farmer_Top_D", "T_Farmer_Top_N", "T_Farmer_Eyes_D")
ANIMATION_BLUEPRINT_NAME = "ABP_Farmer"  # made by SetUpFarmer.py, in the same folder

FORCE_VARIABLE = "VESTIGE_FARMER_IMPORT_ALL"
VERSION_TAG = "VestigeFarmerVersion"  # an editor-only note on the asset: the version below that made it
MATERIALS_VERSION = "2"
HAIR_VERSION = "1"

TRIANGLES = 85531
HALF_HEIGHT_CM = (85.0, 105.0)
MAX_FOOT_TARGET_CM = 0.5

# The hair's shading saturates colours, so these are paler than the colours seen in the game.
HAIR_COLORS = {"Dark": (0.150, 0.084, 0.040), "Mid": (0.600, 0.350, 0.155), "Light": (0.980, 0.640, 0.330)}
HAIR_ROUGHNESS = 0.88
HAIR_SPECULAR = 0.08  # at 0.35 the sky's reflection turned the crown silver
HAIR_BACKLIT = 0.30
HAIR_SCATTER = 0.0
HAIR_CODE = """float s = 0.30 + (Seed - 0.5) * 0.25 + (Clump.x - 0.5) * 0.8 + lerp(-0.18, 0.18, smoothstep(0.0, 0.35, Along));
float3 c = lerp(Dark, Mid, saturate(s / 0.45));
return lerp(c, Light, saturate((s - 0.45) / 0.45));"""

HAIR_WIDTH_CM = 0.012  # the thickest strand; the file holds metres, which Unreal reads as centimetres, 100 times too thin
AUTO_LOD_BIAS = -0.1  # cancels the engine's own bias, so the game's camera gets the fewest strands
HAIR_GROUPS = 2  # everything on the head, and the ponytail
TAIL_NAME = "Group_1"
TAIL_STRANDS = 18620
TAIL_GUIDES = 19
INTERPOLATION_POINTS = 100

# The ponytail's swing. The solver's settings stand on both groups; only the ponytail is simulated.
SOLVER = {"sub_steps": 5, "iteration_count": 10, "gravity_preloading": 1.0}
TAIL_FORCES = {"air_drag": 0.5}
TAIL_BEND = {"bend_stiffness": 0.4, "bend_damping": 0.02, "project_bend": False}
TAIL_STRETCH = {"solve_stretch": True, "project_stretch": True, "stretch_stiffness": 10.0, "stretch_damping": 0.0}
TAIL_COLLISION = {"collision_radius": 1.0}
# The engine builds the guide strands only when a level of detail changes, so this value, which means nothing here, does.
REBUILDING_ANGULAR_THRESHOLD = 1.01


def log(message):
    Shared.log("ImportFarmer", message)


def fail(message):
    Shared.fail("ImportFarmer", message)


def asset_path(name):
    return FOLDER + "/" + name


def mark_changed(asset, changed):
    if asset not in changed:
        changed.append(asset)


def set_all(target, values):
    for name, value in values.items():
        target.set_editor_property(name, value)


def change_struct(owner, name, values):
    """Changes some values of a struct inside another one: reading a struct gives a copy."""
    inner = owner.get_editor_property(name).copy()
    set_all(inner, values)
    owner.set_editor_property(name, inner)


def finish_builds():
    """Waits for the meshes, textures, shaders and hair that Unreal builds in the background."""
    unreal.AutomationLibrary.finish_loading_before_screenshot()


def source_file(name):
    extension = ".png" if name in TEXTURE_NAMES else ".abc" if name == GROOM_NAME else ".fbx"
    path = os.path.join(SOURCE_FOLDER, name + extension)
    if not os.path.isfile(path):
        fail("Can't find " + path)
    return path


def needs_import(name):
    """Whether the asset is missing, its file changed since its import, or everything is forced."""
    path = asset_path(name)
    source = source_file(name)
    return (os.environ.get(FORCE_VARIABLE) == "1" or not unreal.EditorAssetLibrary.does_asset_exist(path)
            or ImportHouseKit.imported_md5(path) != ImportHouseKit.file_md5(source))


def has_version(asset, version):
    return str(unreal.EditorAssetLibrary.get_metadata_tag(asset, VERSION_TAG)) == version


def set_version(asset, version):
    unreal.EditorAssetLibrary.set_metadata_tag(asset, VERSION_TAG, version)


# Textures


def texture_settings(name):
    is_normal_map = name.endswith("_Normal")
    kinds = unreal.TextureCompressionSettings
    groups = unreal.TextureGroup
    return (("srgb", not is_normal_map),
            ("compression_settings", kinds.TC_NORMALMAP if is_normal_map else kinds.TC_BC7),
            ("lod_group", groups.TEXTUREGROUP_CHARACTER_NORMAL_MAP if is_normal_map else groups.TEXTUREGROUP_CHARACTER))


def find_or_import_texture(name, changed):
    is_imported = needs_import(name)
    if is_imported:
        task = Shared.create_asset_import_task(source_file(name), FOLDER, name, save=False)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        log("imported " + name)
    texture = Shared.load(asset_path(name), fail)
    if Shared.set_properties_if_different(texture, texture_settings(name)) or is_imported:
        mark_changed(texture, changed)
    return texture


# Materials


def add_node(material, expression_class, x, y, **properties):
    node = unreal.MaterialEditingLibrary.create_material_expression(material, expression_class, x, y)
    if node is None:
        fail("Can't create " + expression_class.__name__)
    set_all(node, properties)
    return node


def connect_nodes(source, output, target, name):
    if not unreal.MaterialEditingLibrary.connect_material_expressions(source, output, target, name):
        fail("Can't connect %s of %s to %s" % (output or "the output", source.get_name(), name))


def connect_property(source, output, material_property):
    if not unreal.MaterialEditingLibrary.connect_material_property(source, output, material_property):
        fail("Can't connect %s of %s to %s" % (output or "the output", source.get_name(), material_property))


def add_constant(material, value, material_property, y):
    node = add_node(material, unreal.MaterialExpressionConstant, -300, y, r=value)
    connect_property(node, "", material_property)


def add_flat_color(material, color):
    node = add_node(material, unreal.MaterialExpressionConstant3Vector, -300, 0, constant=unreal.LinearColor(*color, 1.0))
    connect_property(node, "", unreal.MaterialProperty.MP_BASE_COLOR)


def add_color_texture(material, texture):
    node = add_node(material, unreal.MaterialExpressionTextureSample, -800, 0, texture=texture,
                    sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    connect_property(node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    return node


def build_surface(material, color, normal, specular):
    """Skin and clothes: the colour picture's alpha is the roughness."""
    node = add_color_texture(material, color)
    connect_property(node, "A", unreal.MaterialProperty.MP_ROUGHNESS)
    bump = add_node(material, unreal.MaterialExpressionTextureSample, -800, 400, texture=normal,
                    sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    connect_property(bump, "RGB", unreal.MaterialProperty.MP_NORMAL)
    add_constant(material, specular, unreal.MaterialProperty.MP_SPECULAR, 300)


def build_eyes(material, textures):
    add_color_texture(material, textures["T_Farmer_Eyes_BaseColor"])
    add_constant(material, 0.08, unreal.MaterialProperty.MP_ROUGHNESS, 200)
    add_constant(material, 0.5, unreal.MaterialProperty.MP_SPECULAR, 300)


def build_lashes(material, _textures):
    """Drawn, but casting no shadow: the mask is 1 on screen and 0 in the shadow."""
    set_all(material, {"two_sided": True, "blend_mode": unreal.BlendMode.BLEND_MASKED})
    add_flat_color(material, (0.012, 0.007, 0.004))
    add_constant(material, 0.8, unreal.MaterialProperty.MP_ROUGHNESS, 200)
    add_constant(material, 0.1, unreal.MaterialProperty.MP_SPECULAR, 300)
    switch = add_node(material, unreal.MaterialExpressionShadowReplace, -300, 500)
    for value, pin, y in ((1.0, "Default", 600), (0.0, "Shadow", 500)):
        connect_nodes(add_node(material, unreal.MaterialExpressionConstant, -600, y, r=value), "", switch, pin)
    connect_property(switch, "", unreal.MaterialProperty.MP_OPACITY_MASK)


def build_hair_tie(material, _textures):
    add_flat_color(material, (0.105, 0.058, 0.036))
    add_constant(material, 0.85, unreal.MaterialProperty.MP_ROUGHNESS, 200)
    add_constant(material, 0.2, unreal.MaterialProperty.MP_SPECULAR, 300)


def build_hair(material, _textures):
    """Unreal's hair shading. Dark at the root, and every strand a little lighter or darker than the next."""
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_HAIR)
    # Without its flag, a packaged build draws the engine's default material instead.
    unreal.MaterialEditingLibrary.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_HAIR_STRANDS, True)
    inputs = []
    for name in ("Seed", "Along", "Clump") + tuple(HAIR_COLORS):
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    shade = add_node(material, unreal.MaterialExpressionCustom, -500, 0, inputs=inputs, code=HAIR_CODE,
                     output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    strand = add_node(material, unreal.MaterialExpressionHairAttributes, -1200, 0)
    connect_nodes(strand, "Seed", shade, "Seed")
    connect_nodes(strand, "U", shade, "Along")  # 0 at the root, 1 at the tip
    # The hair file keeps the light or dark of the lock a strand belongs to in the root's U (0.5 is neutral).
    connect_nodes(strand, "Root UV", shade, "Clump")
    for index, (name, color) in enumerate(HAIR_COLORS.items()):
        parameter = add_node(material, unreal.MaterialExpressionVectorParameter, -1000, 300 + 200 * index,
                             parameter_name=name, default_value=unreal.LinearColor(*color, 1.0))
        connect_nodes(parameter, "", shade, name)
    # Backlit is "Custom Data 0", which Python can't name as a material property. Make Material Attributes calls it ClearCoat.
    material.set_editor_property("use_material_attributes", True)
    pack = add_node(material, unreal.MaterialExpressionMakeMaterialAttributes, -100, 0)
    connect_nodes(shade, "", pack, "BaseColor")
    for index, (value, pin) in enumerate(((HAIR_ROUGHNESS, "Roughness"), (HAIR_SPECULAR, "Specular"),
                                          (HAIR_BACKLIT, "ClearCoat"), (HAIR_SCATTER, "Metallic"))):
        connect_nodes(add_node(material, unreal.MaterialExpressionConstant, -300, 300 + 100 * index, r=value), "", pack, pin)
    connect_property(pack, "", unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)


# Every material of hers with the function that fills it. All but the hair's are also the names of the body's slots.
MATERIALS = {
    "M_Farmer_Body": lambda m, t: build_surface(m, t["T_Farmer_Body_BaseColor"], t["T_Farmer_Body_Normal"], 0.35),
    "M_Farmer_Head": lambda m, t: build_surface(m, t["T_Farmer_Head_BaseColor"], t["T_Farmer_Head_Normal"], 0.35),
    "M_Farmer_Top": lambda m, t: build_surface(m, t["T_Farmer_Top_BaseColor"], t["T_Farmer_Top_Normal"], 0.2),
    "M_Farmer_Eyes": build_eyes,
    "M_Farmer_Lashes": build_lashes,
    "M_Farmer_HairTie": build_hair_tie,
    HAIR_MATERIAL_NAME: build_hair,
}
SLOT_NAMES = sorted(name for name in MATERIALS if name != HAIR_MATERIAL_NAME)
ASSET_NAMES = sorted(TEXTURE_NAMES + tuple(MATERIALS) + (MESH_NAME, IDLE_NAME, GROOM_NAME, BINDING_NAME))


def clear_material(material):
    """The material as a new one is, so a value that this script no longer sets doesn't stay behind."""
    library = unreal.MaterialEditingLibrary
    library.delete_all_material_expressions(material)
    for leftover in library.get_material_expressions(material):  # one call doesn't always clear everything
        library.delete_material_expression(material, leftover)
    if library.get_num_material_expressions(material) != 0:
        fail("Can't clear the graph of " + material.get_name())
    set_all(material, {"use_material_attributes": False, "shading_model": unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
                       "blend_mode": unreal.BlendMode.BLEND_OPAQUE, "two_sided": False})


def find_or_build_material(name, textures, changed):
    path = asset_path(name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = Shared.load(path, fail)
        if has_version(material, MATERIALS_VERSION) and os.environ.get(FORCE_VARIABLE) != "1":
            return material
        clear_material(material)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material,
                                                                           unreal.MaterialFactoryNew())
        if material is None:
            fail("Can't create " + path)
    for usage in (unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS):
        unreal.MaterialEditingLibrary.set_base_material_usage(material, usage, True)
    MATERIALS[name](material, textures)
    Shared.check_material_compiles(material, fail)
    set_version(material, MATERIALS_VERSION)
    mark_changed(material, changed)
    log("built " + name)
    return material


# The body and the standing pose


def import_fbx(name, pipeline):
    parameters = unreal.ImportAssetParameters()
    set_all(parameters, {"is_automated": True, "replace_existing": True,
                         "override_pipelines": [unreal.SoftObjectPath(pipeline.get_path_name())]})
    source = unreal.InterchangeManager.create_source_data(source_file(name))
    unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(FOLDER, source, parameters)
    log("imported " + name)


def import_mesh(skeleton):
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_property("use_source_name_for_asset", True)
    set_all(pipeline.get_editor_property("common_meshes_properties"), {
        "recompute_normals": False,
        "vertex_color_import_option": unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE})
    pipeline.get_editor_property("common_skeletal_meshes_and_animations_properties").set_editor_property("skeleton", skeleton)
    set_all(pipeline.get_editor_property("mesh_pipeline"), {
        "import_skeletal_meshes": True, "import_static_meshes": False, "import_morph_targets": True,
        "create_physics_asset": False})
    pipeline.get_editor_property("animation_pipeline").set_editor_property("import_animations", False)
    pipeline.get_editor_property("material_pipeline").set_editor_property("import_materials", False)
    import_fbx(MESH_NAME, pipeline)


def slot_names(mesh):
    return [str(slot.get_editor_property("material_slot_name")) for slot in mesh.get_editor_property("materials")]


def dress(mesh, materials):
    """Each slot gets the material of its name. Returns whether anything changed."""
    names = slot_names(mesh)
    if sorted(names) != SLOT_NAMES:
        fail("%s has the slots %s, not %s" % (MESH_NAME, names, SLOT_NAMES))
    slots = list(mesh.get_editor_property("materials"))
    if all(slot.get_editor_property("material_interface") == materials[name] for slot, name in zip(slots, names)):
        return False
    filled = []  # reading a slot out of the array gives a copy, so the array is built again
    for slot, name in zip(slots, names):
        slot = slot.copy()
        slot.set_editor_property("material_interface", materials[name])
        filled.append(slot)
    mesh.set_editor_property("materials", filled)
    return True


def find_or_import_mesh(skeleton, materials, changed):
    """The body, and whether it changed."""
    is_imported = needs_import(MESH_NAME)
    if is_imported:
        import_mesh(skeleton)
    mesh = Shared.load(asset_path(MESH_NAME), fail)
    is_dressed = dress(mesh, materials)
    has_new_bodies = Shared.set_property_if_different(mesh, "physics_asset", Shared.load(BODIES, fail))
    finish_builds()
    is_changed = is_imported or is_dressed or has_new_bodies
    if is_changed:
        mark_changed(mesh, changed)
    return mesh, is_changed


def import_idle(skeleton):
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_property("use_source_name_for_asset", True)
    set_all(pipeline.get_editor_property("common_skeletal_meshes_and_animations_properties"),
            {"skeleton": skeleton, "import_only_animations": True})
    pipeline.get_editor_property("animation_pipeline").set_editor_property("import_animations", True)
    pipeline.get_editor_property("material_pipeline").set_editor_property("import_materials", False)
    import_fbx(IDLE_NAME, pipeline)


def bone_place(clip, bones, frame):
    """Where the last bone of a chain from the root is, in her own space."""
    place = None
    for bone in bones:
        pose = unreal.AnimationLibrary.get_bone_pose_for_frame(clip, bone, frame, False)
        place = pose if place is None else unreal.MathLibrary.compose_transforms(pose, place)
    return place


def foot_place(clip, side, frame):
    return bone_place(clip, ("root", "pelvis", "thigh_" + side, "calf_" + side, "foot_" + side), frame)


def set_bone_keys(clip, bone, poses):
    """Gives a bone the places and turns of these poses, at scale 1."""
    scales = [unreal.Vector(1.0, 1.0, 1.0)] * len(poses)
    if not clip.get_editor_property("controller").set_bone_track_keys(
            bone, [pose.translation for pose in poses], [pose.rotation for pose in poses], scales):
        fail("Can't set the keys of %s in %s" % (bone, IDLE_NAME))


def fix_idle(clip):
    """The file's root bone carries Blender's scale of 100 from metres to centimetres, which would make her 170 m tall, and
    its foot targets are the mannequin's, to which the game's foot placement would pull her feet."""
    frames = range(unreal.AnimationLibrary.get_num_keys(clip))
    set_bone_keys(clip, "root", [bone_place(clip, ("root",), frame) for frame in frames])
    for side in "lr":
        set_bone_keys(clip, "ik_foot_" + side, [
            unreal.MathLibrary.make_relative_transform(foot_place(clip, side, frame),
                                                       bone_place(clip, ("root", "ik_foot_root"), frame))
            for frame in frames])


def find_or_import_idle(skeleton, changed):
    is_imported = needs_import(IDLE_NAME)
    if is_imported:
        import_idle(skeleton)
    clip = Shared.load(asset_path(IDLE_NAME), fail)
    if is_imported:
        fix_idle(clip)
        mark_changed(clip, changed)
    return clip


# The hair


def tail_index(groom):
    """Which hair group is the ponytail. After an import both groups can say GroupID 0, so its name or its strands tell."""
    groups = groom.get_editor_property("hair_groups_info")
    found = [index for index, group in enumerate(groups)
             if str(group.get_editor_property("group_name")) == TAIL_NAME
             or group.get_editor_property("num_curves") == TAIL_STRANDS]
    if len(groups) != HAIR_GROUPS or len(found) != 1:
        fail("Expected two hair groups with one ponytail, got %s" % [group.export_text() for group in groups])
    return found[0]


def simulated_groups(groom):
    return [index for index, group in enumerate(groom.get_editor_property("hair_groups_physics"))
            if group.get_editor_property("solver_settings").get_editor_property("enable_simulation")]


def import_strands():
    """The strands onto the groom that is there, which loses all its settings, or a new one."""
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path(GROOM_NAME)):
        Shared.load(asset_path(GROOM_NAME), fail)  # the factory only finds a loaded groom, and would make another
    conversion = unreal.GroomConversionSettings()
    conversion.rotation = unreal.Vector(90.0, 0.0, 0.0)  # from Blender's axes
    conversion.scale = unreal.Vector(1.0, -1.0, 1.0)
    options = unreal.GroomImportOptions()
    options.conversion_settings = conversion
    task = Shared.create_asset_import_task(source_file(GROOM_NAME), FOLDER, GROOM_NAME, save=False)
    set_all(task, {"factory": unreal.HairStrandsFactory(), "options": options})
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    log("imported " + GROOM_NAME)
    return Shared.load(asset_path(GROOM_NAME), fail)


def set_hair_look(groom):
    groups = []
    for group in groom.get_editor_property("hair_groups_rendering"):
        group = group.copy()
        change_struct(group, "geometry_settings", {"hair_width_override": True, "hair_width": HAIR_WIDTH_CM})
        groups.append(group)
    # Auto draws fewer strands the smaller she is on screen, without steps.
    set_all(groom, {"hair_groups_rendering": groups, "lod_mode": unreal.GroomLODMode.AUTO, "auto_lod_bias": AUTO_LOD_BIAS})


def set_hair_swing(groom, tail):
    physics = []
    interpolation = []
    for index, (group, guides) in enumerate(zip(groom.get_editor_property("hair_groups_physics"),
                                                groom.get_editor_property("hair_groups_interpolation"))):
        group = group.copy()
        guides = guides.copy()
        change_struct(group, "solver_settings", dict(SOLVER, enable_simulation=index == tail))
        if index == tail:
            change_struct(group, "external_forces", TAIL_FORCES)
            change_struct(group, "strands_parameters", {"strands_size": unreal.GroomStrandsSize.SIZE16})
            constraints = group.get_editor_property("material_constraints").copy()
            change_struct(constraints, "bend_constraint", TAIL_BEND)
            change_struct(constraints, "stretch_constraint", TAIL_STRETCH)
            change_struct(constraints, "collision_constraint", TAIL_COLLISION)
            group.set_editor_property("material_constraints", constraints)
            change_struct(guides, "interpolation_settings", {"guide_type": unreal.GroomGuideType.IMPORTED})
        physics.append(group)
        interpolation.append(guides)
    # Quietly: told about the simulation before the guides are built, Unreal 5.8 stops with an assertion.
    quietly = unreal.PropertyAccessChangeNotifyMode.NEVER
    groom.set_editor_property("hair_groups_physics", physics, quietly)
    groom.set_editor_property("hair_groups_interpolation", interpolation, quietly)
    levels = []
    for group in groom.get_editor_property("hair_groups_lod"):
        group = group.copy()
        level = unreal.HairLODSettings()
        level.set_editor_property("angular_threshold", REBUILDING_ANGULAR_THRESHOLD)
        group.set_editor_property("lo_ds", [level])
        levels.append(group)
    groom.set_editor_property("hair_groups_lod", levels, unreal.PropertyAccessChangeNotifyMode.ALWAYS)  # builds the guides


def set_hair_material(groom, material):
    """Returns whether it changed. The groups look for a slot with no name, so its name stays empty."""
    slots = groom.get_editor_property("hair_groups_materials")
    if len(slots) == 1 and slots[0].get_editor_property("material") == material:
        return False
    slot = unreal.HairGroupsMaterial()
    slot.set_editor_property("material", material)
    groom.set_editor_property("hair_groups_materials", [slot])
    return True


def find_or_import_groom(material, changed):
    """The groom, and whether it changed. A changed file and changed settings take the same path, an import."""
    is_imported = needs_import(GROOM_NAME) or not has_version(Shared.load(asset_path(GROOM_NAME), fail), HAIR_VERSION)
    if is_imported:
        groom = import_strands()
        if simulated_groups(groom):
            fail("%s still simulates groups %s after its import; nothing was saved" % (GROOM_NAME, simulated_groups(groom)))
        set_hair_material(groom, material)
        set_hair_look(groom)
        set_hair_swing(groom, tail_index(groom))
        set_version(groom, HAIR_VERSION)
    else:
        groom = Shared.load(asset_path(GROOM_NAME), fail)
        is_imported = set_hair_material(groom, material)
    finish_builds()
    if is_imported:
        mark_changed(groom, changed)
    return groom, is_imported


def binding_differences(binding, groom, mesh):
    """What the binding holds that isn't hers, by property. The head's slot number doesn't follow a new body by itself."""
    wanted = {"groom": groom, "target_skeletal_mesh": mesh, "matching_section": slot_names(mesh).index(HEAD_SLOT)}
    return [name for name, value in wanted.items() if binding.get_editor_property(name) != value]


def find_or_make_binding(groom, mesh, has_new_parts, changed):
    path = asset_path(BINDING_NAME)
    section = slot_names(mesh).index(HEAD_SLOT)
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        binding = unreal.GroomLibrary.create_new_groom_binding_asset_with_path(path, groom, mesh, INTERPOLATION_POINTS, None,
                                                                               section)
        if binding is None:
            fail("Can't make " + path)
        log("made " + BINDING_NAME)
        mark_changed(binding, changed)
    else:
        binding = Shared.load(path, fail)
        if has_new_parts or binding_differences(binding, groom, mesh):
            # Python has no names of its own for these setters.
            binding.call_method("SetGroom", (groom,))
            binding.call_method("SetTargetSkeletalMesh", (mesh,))
            binding.call_method("SetMatchingSection", (section,))
            # None of them starts a build. Writing any property does, also with the value it has.
            level = binding.get_editor_property("target_mesh_requested_min_lod")
            binding.set_editor_property("target_mesh_requested_min_lod", level, unreal.PropertyAccessChangeNotifyMode.ALWAYS)
            log("built %s again" % BINDING_NAME)
            mark_changed(binding, changed)
    finish_builds()
    return binding


# Checks


def check_textures(textures):
    for name, texture in textures.items():
        wrong = [key for key, value in texture_settings(name) if texture.get_editor_property(key) != value]
        if wrong:
            fail("%s has the wrong %s" % (name, ", ".join(wrong)))
        log("fact: %s %dx%d" % (name, texture.blueprint_get_size_x(), texture.blueprint_get_size_y()))


def check_mesh(mesh, skeleton, materials):
    if mesh.get_editor_property("skeleton") != skeleton:
        fail(MESH_NAME + " isn't on " + SKELETON)
    if mesh.get_editor_property("physics_asset") != Shared.load(BODIES, fail):
        fail(MESH_NAME + " doesn't have " + BODIES)
    triangles = int(str(unreal.EditorAssetLibrary.get_tag_values(asset_path(MESH_NAME)).get("Triangles", 0)))
    if triangles != TRIANGLES:
        fail("%s has %d triangles, not %d" % (MESH_NAME, triangles, TRIANGLES))
    half_height = mesh.get_bounds().box_extent.z
    if not HALF_HEIGHT_CM[0] < half_height < HALF_HEIGHT_CM[1]:
        fail("%s is %.1f cm for half her height" % (MESH_NAME, half_height))
    names = slot_names(mesh)
    worn = [slot.get_editor_property("material_interface") for slot in mesh.get_editor_property("materials")]
    if sorted(names) != SLOT_NAMES or worn != [materials[name] for name in names]:
        fail("%s has the wrong materials: %s" % (MESH_NAME, dict(zip(names, worn))))
    log("fact: %s %d triangles, half height %.1f cm, slots %s" % (MESH_NAME, triangles, half_height, names))


def check_idle(clip, skeleton):
    if clip.get_editor_property("skeleton") != skeleton:
        fail(IDLE_NAME + " isn't on " + SKELETON)
    scale = bone_place(clip, ("root",), 0).scale3d.x
    if abs(scale - 1.0) > 0.01:
        fail("%s's root bone has the scale %s" % (IDLE_NAME, scale))
    distances = {}
    for side in "lr":
        target = bone_place(clip, ("root", "ik_foot_root", "ik_foot_" + side), 0)
        distances[side] = unreal.MathLibrary.vector_distance(foot_place(clip, side, 0).translation, target.translation)
        if distances[side] > MAX_FOOT_TARGET_CM:
            fail("%s's foot target %s is %.1f cm from her foot" % (IDLE_NAME, side, distances[side]))
    log("fact: %s %.2f s, root scale %.2f, foot targets %.2f and %.2f cm from her feet"
        % (IDLE_NAME, clip.get_play_length(), scale, distances["l"], distances["r"]))


def check_groom(groom, material):
    tail = tail_index(groom)
    group = groom.get_editor_property("hair_groups_info")[tail]
    strands = group.get_editor_property("num_curves")
    guides = group.get_editor_property("num_guides")
    if str(group.get_editor_property("group_name")) != TAIL_NAME or strands != TAIL_STRANDS or guides != TAIL_GUIDES:
        fail("The ponytail isn't %s with %d strands and %d guides: %s"
             % (TAIL_NAME, TAIL_STRANDS, TAIL_GUIDES, group.export_text()))
    if simulated_groups(groom) != [tail]:
        fail("Hair groups %s are simulated, not only the ponytail (%d)" % (simulated_groups(groom), tail))
    slots = groom.get_editor_property("hair_groups_materials")
    if [slot.get_editor_property("material") for slot in slots] != [material]:
        fail(GROOM_NAME + " doesn't have only " + HAIR_MATERIAL_NAME)
    log("fact: %s ponytail %d strands, %d guides; simulated groups %s" % (GROOM_NAME, strands, guides, [tail]))


def check_binding(binding, groom, mesh):
    if binding.get_path_name() != "%s.%s" % (asset_path(BINDING_NAME), BINDING_NAME):
        fail("The binding is %s, not %s" % (binding.get_path_name(), BINDING_NAME))
    different = binding_differences(binding, groom, mesh)
    if different:
        fail("%s has the wrong %s" % (BINDING_NAME, ", ".join(different)))
    groups = binding.get_editor_property("group_infos")
    if len(groups) != HAIR_GROUPS or any(group.get_editor_property("ren_root_count") == 0 for group in groups):
        fail("%s wasn't built: %s" % (BINDING_NAME, [group.export_text() for group in groups]))
    log("fact: %s holds %s and %s, slot %d" % (BINDING_NAME, groom.get_name(), mesh.get_name(),
                                               binding.get_editor_property("matching_section")))


def check_folder():
    """Every asset of hers and nothing else, such as a second binding, each imported from her own folder."""
    found = sorted(str(path).rsplit("/", 1)[1].split(".")[0]
                   for path in unreal.EditorAssetLibrary.list_assets(FOLDER, recursive=True))
    if [name for name in found if name != ANIMATION_BLUEPRINT_NAME] != ASSET_NAMES:
        fail("%s holds %s, not %s" % (FOLDER, found, ASSET_NAMES))
    for name in TEXTURE_NAMES + (MESH_NAME, IDLE_NAME, GROOM_NAME):
        record = str(unreal.EditorAssetLibrary.get_tag_values(asset_path(name)).get(ImportHouseKit.IMPORT_DATA_TAG))
        if "/Art/Export/Farmer/" + os.path.basename(source_file(name)) not in record or "MetaHumans" in record:
            fail("%s wasn't imported from %s: %s" % (name, SOURCE_FOLDER, record))
    log("fact: %d assets in %s" % (len(found), FOLDER))


def check_old_textures():
    left = [name for name in OLD_TEXTURE_NAMES if unreal.EditorAssetLibrary.does_asset_exist(asset_path(name))]
    if left:
        fail("Delete the textures with the old names first: " + ", ".join(left))


def main():
    check_old_textures()
    changed = []  # what to save, each asset after those it uses
    skeleton = Shared.load(SKELETON, fail)
    textures = {name: find_or_import_texture(name, changed) for name in TEXTURE_NAMES}
    materials = {name: find_or_build_material(name, textures, changed) for name in MATERIALS}
    mesh, has_new_mesh = find_or_import_mesh(skeleton, materials, changed)
    idle = find_or_import_idle(skeleton, changed)
    groom, has_new_groom = find_or_import_groom(materials[HAIR_MATERIAL_NAME], changed)
    binding = find_or_make_binding(groom, mesh, has_new_mesh or has_new_groom, changed)

    check_textures(textures)
    check_mesh(mesh, skeleton, materials)
    check_idle(idle, skeleton)
    check_groom(groom, materials[HAIR_MATERIAL_NAME])
    check_binding(binding, groom, mesh)
    check_folder()
    for asset in changed:
        Shared.save(asset, log, fail)
    log("%d assets changed" % len(changed))
    log("done")


if __name__ == "__main__":
    Shared.run_and_quit(main, "ImportFarmer")
