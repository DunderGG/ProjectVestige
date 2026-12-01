# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the night sky's art (Docs/Systems/04-Time.md, "The night sky"), headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpNightSky.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Run Art/Blender/make_night_sky.py first (with its defaults), so Art/Export/T_NightSky.png exists.

1. T_NightSky (/Game/Vestige/Textures): imported again from the PNG on every run, then set to BC1 (Default compression,
   no alpha), sRGB, mips, Texture Group Skybox, Wrap in X and Clamp in Y, Never Stream (the material reads the view
   direction, not the dome's UVs, so the streamer can't judge the mip it needs).
2. M_NightSky (/Game/Vestige/Materials): the stars only, added over the atmosphere's own sky. Unlit, Additive, Two
   Sided, Is Sky off; Apply Fogging, Compute Fog Per Pixel and Apply Cloud Fogging on (fog and cloud dim the stars);
   Translucency Pass Before DOF; depth test on, so terrain and meshes hide the stars; Output Depth and Velocity off and
   Responsive AA off. A legacy Unlit material with Front Material left unconnected: under Substrate the engine converts
   it to an Unlit BSDF, so it compiles as an optimized unlit, the one additive case that adds no fog colour of its own
   (SUBSTRATE_OPTIMIZED_UNLIT, BasePassPixelShader.usf). Its graph is rebuilt from scratch on every run, with regular
   nodes only (no Custom node); each step's first node carries a comment saying what the step does: the view
   direction, the star map's coordinates (the hemisphere layout of make_night_sky.py), the mip from the view, the
   sample, and the stars' strength, which goes to Emissive Color. Nothing else is added: the atmosphere draws the sky
   and the sun's and moon's disks, and no capture sees the dome.
   Parameters: StarMap (texture), StarBrightness (art, default 1), StarFade (set by code, default 0, so the sky is the
   day sky until the game says otherwise) and HorizonFadeZ (default 0.12, about 7 degrees).
3. MI_NightSky (/Game/Vestige/Materials): an instance of M_NightSky with StarMap T_NightSky, StarBrightness 0.7 and
   HorizonFadeZ 0.12. StarFade is not overridden.
4. L_Farm: slot 0 of the sky dome of the placed AVestigeSkyLighting is set to MI_NightSky, and the map saved, only when
   it differs. Needs VestigeEditor built, so the dome component exists.

It changes and saves those three assets and the map's one slot, and nothing else. Run it again at any time. Every line it prints starts
with "SetUpNightSky:", and it ends with the facts of what it made.
"""

import math
import os

import unreal

TEXTURE_FOLDER = "/Game/Vestige/Textures"
MATERIAL_FOLDER = "/Game/Vestige/Materials"
MAP_PATH = "/Game/Maps/L_Farm"
TEXTURE_NAME = "T_NightSky"
MATERIAL_NAME = "M_NightSky"
INSTANCE_NAME = "MI_NightSky"
TEXTURE_FILE = os.path.join(unreal.Paths.project_dir(), "Art", "Export", TEXTURE_NAME + ".png")

# Matches HEMISPHERE_BOTTOM_DEG in Art/Blender/make_night_sky.py: the star map's last row ends 14 degrees below the horizon.
HEMISPHERE_BOTTOM_DEG = 14.0

STAR_MAP = "StarMap"
STAR_BRIGHTNESS = "StarBrightness"
STAR_FADE = "StarFade"
HORIZON_FADE_Z = "HorizonFadeZ"
DEFAULT_STAR_BRIGHTNESS = 1.0
INSTANCE_STAR_BRIGHTNESS = 0.7  # variant B as @DunderGG chose it
HORIZON_FADE_Z_VALUE = 0.12  # the stars fade out over the lowest 7 degrees above the horizon

MATERIAL_SETTINGS = {
    "blend_mode": unreal.BlendMode.BLEND_ADDITIVE,  # the stars add to the atmosphere's sky behind them
    "shading_model": unreal.MaterialShadingModel.MSM_UNLIT,  # converted to an Unlit BSDF under Substrate
    "two_sided": True,  # the camera is inside the dome
    "is_sky": False,  # a translucent dome, fogged like any far surface
    "use_translucency_vertex_fog": True,  # Apply Fogging: height fog and aerial perspective dim the stars
    "compute_fog_per_pixel": True,  # the dome's large triangles would band per-vertex fog
    "apply_cloud_fogging": True,  # thick cloud hides the stars, thin cloud dims them
    "translucency_pass": unreal.MaterialTranslucencyPass.MTP_BEFORE_DOF,  # drawn into the scene colour at full resolution
    "disable_depth_test": False,  # terrain and meshes hide the stars
    "output_translucent_velocity": False,  # the stars are at infinity: the camera's motion reprojects them
    "enable_responsive_aa": False,
}

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary


def log(message):
    unreal.log("SetUpNightSky: " + message)


def fail(message):
    unreal.log_error("SetUpNightSky: " + message)
    raise RuntimeError(message)


def load(path):
    asset = ASSETS.load_asset(path)
    if asset is None:
        fail("Can't load " + path)
    return asset


def save(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        fail("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


def import_texture():
    if not os.path.isfile(TEXTURE_FILE):
        fail("Missing " + TEXTURE_FILE + ": run Art/Blender/make_night_sky.py first")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", TEXTURE_FILE)
    task.set_editor_property("destination_path", TEXTURE_FOLDER)
    task.set_editor_property("destination_name", TEXTURE_NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = load(TEXTURE_FOLDER + "/" + TEXTURE_NAME)
    settings = {
        "srgb": True,
        "compression_settings": unreal.TextureCompressionSettings.TC_DEFAULT,
        "compression_no_alpha": True,  # BC1 (DXT1): the map has no alpha
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        "lod_group": unreal.TextureGroup.TEXTUREGROUP_SKYBOX,
        "address_x": unreal.TextureAddress.TA_WRAP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
        "never_stream": True,
    }
    for name, value in settings.items():
        texture.set_editor_property(name, value)
    save(texture)
    return texture


class GraphBuilder:
    """Adds nodes to a material and connects them, failing on the first connection the editing library refuses."""

    def __init__(self, material):
        self.material = material

    def node(self, expression_class, x, y, comment=None, **properties):
        expression = LIB.create_material_expression(self.material, expression_class, x, y)
        if expression is None:
            fail("Can't create " + expression_class.__name__)
        for name, value in properties.items():
            expression.set_editor_property(name, value)
        if comment:
            expression.set_editor_property("desc", comment)
        return expression

    def connect(self, source, target, target_input="", source_output=""):
        if not LIB.connect_material_expressions(source, source_output, target, target_input):
            fail("Can't connect %s to %s.%s" % (source.get_name(), target.get_name(), target_input or "(input)"))

    def op(self, expression_class, x, y, a, b=None, comment=None, **properties):
        """A two-input node (A, B), or one input when b is None (the other side a constant property)."""
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(a, expression, "A")
        if b is not None:
            self.connect(b, expression, "B")
        return expression

    def single(self, expression_class, x, y, source, comment=None, **properties):
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(source, expression)
        return expression

    def axis(self, source, axis, x, y):
        """One component of a vector, as its dot product with that axis."""
        unit = self.node(unreal.MaterialExpressionConstant3Vector, x - 150, y,
                         constant=unreal.LinearColor(*[1.0 if i == axis else 0.0 for i in range(3)], 1.0))
        return self.op(unreal.MaterialExpressionDotProduct, x, y, source, unit)

    def scalar(self, name, value, x, y, comment):
        return self.node(unreal.MaterialExpressionScalarParameter, x, y, comment, parameter_name=name, default_value=value)


def build_graph(material, texture):
    g = GraphBuilder(material)

    # 1. The view direction D = -CameraVector (a unit vector from the camera into the sky) and its parts.
    camera = g.node(unreal.MaterialExpressionCameraVectorWS, -3000, 0,
                    "1. View direction D = -CameraVector (the dome's UVs and normals aren't used)")
    direction = g.op(unreal.MaterialExpressionMultiply, -2800, 0, camera, const_b=-1.0)
    dx = g.axis(direction, 0, -2600, -100)
    dy = g.axis(direction, 1, -2600, 0)
    dz_raw = g.axis(direction, 2, -2600, 100)
    dz = g.single(unreal.MaterialExpressionClamp, -2450, 100, dz_raw, min_default=-1.0, max_default=1.0)

    # 2. The star map's coordinates: u = A / 2pi + 0.5 from the azimuth A = atan2(D.y, D.x), and
    #    v = (90 - E) / (90 + HemisphereBottom) from the elevation E = asin(D.z), both angles in radians here.
    azimuth = g.node(unreal.MaterialExpressionArctangent2, -2250, -50,
                     "2. Star map coordinates: u = atan2(D.y, D.x) / 2pi + 0.5, v = (90 - elevation) / (90 + HemisphereBottom)")
    g.connect(dy, azimuth, "Y")
    g.connect(dx, azimuth, "X")
    u_scaled = g.op(unreal.MaterialExpressionMultiply, -2050, -50, azimuth, const_b=1.0 / (2.0 * math.pi))
    u = g.op(unreal.MaterialExpressionAdd, -1850, -50, u_scaled, const_b=0.5)
    elevation = g.single(unreal.MaterialExpressionArcsine, -2250, 150, dz)
    hemisphere_bottom = g.node(unreal.MaterialExpressionConstant, -2250, 250,
                               "HemisphereBottom (degrees): matches HEMISPHERE_BOTTOM_DEG in Art/Blender/make_night_sky.py",
                               r=HEMISPHERE_BOTTOM_DEG)
    span_degrees = g.op(unreal.MaterialExpressionAdd, -2050, 250, hemisphere_bottom, const_b=90.0)
    span = g.op(unreal.MaterialExpressionMultiply, -1850, 250, span_degrees, const_b=math.pi / 180.0)
    from_zenith = g.node(unreal.MaterialExpressionSubtract, -2050, 150, const_a=math.pi / 2.0)
    g.connect(elevation, from_zenith, "B")
    v = g.op(unreal.MaterialExpressionDivide, -1650, 150, from_zenith, span)
    uv = g.op(unreal.MaterialExpressionAppendVector, -1450, 0, u, v)

    # 3. The mip, worked out from the view instead of from screen derivatives: one mip per view is simpler and needs no
    #    fix for the seam where u wraps. One pixel spans about 2 tan(FOV / 2) / ViewWidth radians at the centre of the
    #    screen, and the map has 4096 / 2pi texels per radian along u and slightly fewer along v. So
    #    mip = log2(pixel angle x texels per radian), the same for every sky pixel: no seam line where u wraps, and at
    #    the screen's edges, where pixels span a smaller angle, the stars are filtered a little more, never less, than
    #    they need.
    tan_half_fov = g.node(unreal.MaterialExpressionViewProperty, -1650, -400,
                          "3. Mip from the view: log2(2 tan(FOV/2) / ViewWidth x texels per radian); no DDX, so no seam line",
                          property=unreal.MaterialExposedViewProperty.MEVP_TAN_HALF_FIELD_OF_VIEW)
    view_size = g.node(unreal.MaterialExpressionViewProperty, -1650, -300,
                       property=unreal.MaterialExposedViewProperty.MEVP_VIEW_SIZE)
    first = g.node(unreal.MaterialExpressionConstant2Vector, -1650, -200, r=1.0, g=0.0)
    tan_half_fov_x = g.op(unreal.MaterialExpressionDotProduct, -1450, -400, tan_half_fov, first)
    view_width = g.op(unreal.MaterialExpressionDotProduct, -1450, -300, view_size, first)
    pixel_angle = g.op(unreal.MaterialExpressionDivide, -1250, -350,
                       g.op(unreal.MaterialExpressionMultiply, -1350, -400, tan_half_fov_x, const_b=2.0), view_width)
    texels_per_radian = g.node(unreal.MaterialExpressionTextureProperty, -1450, -200,
                               property=unreal.MaterialExposedTextureProperty.TMTM_TEXTURE_SIZE)
    star_map_object = g.node(unreal.MaterialExpressionTextureObjectParameter, -1650, -100,
                             "StarMap (the map; one parameter for the size and the sample)",
                             parameter_name=STAR_MAP, texture=texture,
                             sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    g.connect(star_map_object, texels_per_radian, "Tex")
    map_width = g.op(unreal.MaterialExpressionDotProduct, -1250, -200, texels_per_radian, first)
    texels_per_pixel = g.op(unreal.MaterialExpressionMultiply, -1050, -300, pixel_angle,
                            g.op(unreal.MaterialExpressionMultiply, -1050, -200, map_width, const_b=1.0 / (2.0 * math.pi)))
    mip = g.single(unreal.MaterialExpressionLogarithm2, -700, -300,
                   g.op(unreal.MaterialExpressionMax, -850, -300, texels_per_pixel, const_b=1.0))

    # 4. The sample, at that mip (Mip Value Mode: Mip Level).
    star_map = g.node(unreal.MaterialExpressionTextureSample, -500, -100,
                      "4. Star map sample at the mip above",
                      sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,
                      mip_value_mode=unreal.TextureMipValueMode.TMVM_MIP_LEVEL)
    g.connect(uv, star_map, "UVs")
    g.connect(star_map_object, star_map, "Tex")
    g.connect(mip, star_map, "Level")

    # 5. The stars' strength: StarBrightness (art) x StarFade (code: 0 by day, 1 at night) x saturate(D.z / HorizonFadeZ).
    brightness = g.scalar(STAR_BRIGHTNESS, DEFAULT_STAR_BRIGHTNESS, -500, 150,
                          "5. Stars = sample x StarBrightness (art) x StarFade (set by AVestigeSkyLighting) x horizon fade")
    fade = g.scalar(STAR_FADE, 0.0, -500, 230, "Set by code; 0 shows the day sky in the editor")
    horizon_z = g.scalar(HORIZON_FADE_Z, HORIZON_FADE_Z_VALUE, -700, 330, "Stars fade out below this D.z (0.12: about 7 degrees)")
    horizon = g.single(unreal.MaterialExpressionSaturate, -300, 330,
                       g.op(unreal.MaterialExpressionDivide, -500, 330, dz, horizon_z))
    strength = g.op(unreal.MaterialExpressionMultiply, -100, 230,
                    g.op(unreal.MaterialExpressionMultiply, -300, 180, brightness, fade), horizon)
    stars = g.node(unreal.MaterialExpressionMultiply, 100, 0,
                   "Emissive = the stars only, added over the atmosphere's sky")
    g.connect(star_map, stars, "A", "RGB")
    g.connect(strength, stars, "B")
    if not LIB.connect_material_property(stars, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        fail("Can't connect the stars to Emissive Color")


def set_up_material(texture):
    path = MATERIAL_FOLDER + "/" + MATERIAL_NAME
    if ASSETS.does_asset_exist(path):
        material = load(path)
        for expression in LIB.get_material_expressions(material):
            LIB.delete_material_expression(material, expression)
        if LIB.get_num_material_expressions(material) != 0:
            fail("Can't clear the graph of " + path)
        log(path + " exists: graph rebuilt")
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(MATERIAL_NAME, MATERIAL_FOLDER, unreal.Material,
                                                                           unreal.MaterialFactoryNew())
        if material is None:
            fail("Can't create " + path)
        log("made " + path)
    for name, value in MATERIAL_SETTINGS.items():
        material.set_editor_property(name, value)
    build_graph(material, texture)
    LIB.recompile_material(material)
    save(material)
    return material


def set_up_instance(material, texture):
    path = MATERIAL_FOLDER + "/" + INSTANCE_NAME
    if ASSETS.does_asset_exist(path):
        instance = load(path)
        log(path + " exists")
    else:
        instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(INSTANCE_NAME, MATERIAL_FOLDER,
                                                                           unreal.MaterialInstanceConstant,
                                                                           unreal.MaterialInstanceConstantFactoryNew())
        if instance is None:
            fail("Can't create " + path)
        log("made " + path)
    LIB.set_material_instance_parent(instance, material)
    LIB.set_material_instance_texture_parameter_value(instance, STAR_MAP, texture)
    LIB.set_material_instance_scalar_parameter_value(instance, STAR_BRIGHTNESS, INSTANCE_STAR_BRIGHTNESS)
    LIB.set_material_instance_scalar_parameter_value(instance, HORIZON_FADE_Z, HORIZON_FADE_Z_VALUE)
    LIB.update_material_instance(instance)
    save(instance)
    return instance


def report(texture, material, instance):
    for name in ("srgb", "compression_settings", "compression_no_alpha", "mip_gen_settings", "lod_group", "address_x",
                 "address_y", "never_stream"):
        log("fact %s.%s = %s" % (TEXTURE_NAME, name, texture.get_editor_property(name)))
    log("fact %s size = %dx%d" % (TEXTURE_NAME, texture.blueprint_get_size_x(), texture.blueprint_get_size_y()))
    for name in MATERIAL_SETTINGS:
        log("fact %s.%s = %s" % (MATERIAL_NAME, name, material.get_editor_property(name)))
    emissive = LIB.get_material_property_input_node(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    front = LIB.get_material_property_input_node(material, unreal.MaterialProperty.MP_FRONT_MATERIAL)
    log("fact %s Emissive Color input = %s, Front Material input = %s (none: the legacy Unlit conversion)" % (
        MATERIAL_NAME, emissive.get_class().get_name() if emissive else None, front.get_class().get_name() if front else None))
    expressions = LIB.get_material_expressions(material)
    custom = [e for e in expressions if isinstance(e, unreal.MaterialExpressionCustom)]
    log("fact %s nodes = %d, Custom nodes = %d" % (MATERIAL_NAME, len(expressions), len(custom)))
    log("fact %s scalar parameters = %s, texture parameters = %s" % (
        MATERIAL_NAME, [str(n) for n in LIB.get_scalar_parameter_names(material)],
        [str(n) for n in LIB.get_texture_parameter_names(material)]))
    statistics = LIB.get_statistics(material)
    log("fact %s statistics: pixel shader instructions %s, samplers %s" % (
        MATERIAL_NAME, statistics.num_pixel_shader_instructions, statistics.num_samplers))
    log("fact %s parent = %s" % (INSTANCE_NAME, instance.get_editor_property("parent").get_path_name()))
    for name in (STAR_BRIGHTNESS, HORIZON_FADE_Z, STAR_FADE):
        log("fact %s.%s = %s" % (INSTANCE_NAME, name, LIB.get_material_instance_scalar_parameter_value(instance, name)))
    log("fact %s.%s = %s" % (INSTANCE_NAME, STAR_MAP,
                              LIB.get_material_instance_texture_parameter_value(instance, STAR_MAP).get_path_name()))


def set_up_map(instance):
    """Sets slot 0 of the placed AVestigeSkyLighting's sky dome on L_Farm to MI_NightSky, and saves the map if it changed."""
    unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)
    actors = [a for a in unreal.EditorLevelLibrary.get_all_level_actors() if a.get_class().get_name() == "VestigeSkyLighting"]
    if len(actors) != 1:
        fail("Expected one VestigeSkyLighting in %s, found %d" % (MAP_PATH, len(actors)))
    domes = [c for c in actors[0].get_components_by_class(unreal.StaticMeshComponent) if c.get_name() == "SkyDome"]
    if not domes:
        fail("The sky lighting has no SkyDome component (build VestigeEditor first)")
    dome = domes[0]
    if dome.get_material(0) == instance:
        log("already set: %s slot 0 is %s" % (MAP_PATH, INSTANCE_NAME))
        return
    dome.set_material(0, instance)
    # set_material doesn't dirty the map, so mark the objects and save the world explicitly.
    actors[0].modify()
    dome.modify()
    unreal.EditorLoadingAndSavingUtils.save_map(unreal.EditorLevelLibrary.get_editor_world(), MAP_PATH)
    log("set %s slot 0 to %s and saved the map" % (MAP_PATH, INSTANCE_NAME))


def main():
    texture = import_texture()
    material = set_up_material(texture)
    instance = set_up_instance(material, texture)
    set_up_map(instance)
    report(texture, material, instance)
    log("done")


main()
