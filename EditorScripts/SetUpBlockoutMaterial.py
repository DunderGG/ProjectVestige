# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the blockout material (Docs/Levels/HomeFarm/README.md, "How the blockout is built"), headless, with the editor
closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpBlockoutMaterial.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

1. M_Blockout (/Game/Vestige/Materials): a world-aligned grid made of nodes alone, with no texture. Lit, opaque, rough.
   Base Color = BaseColor, with a thin LineColor line at every whole metre of the world and a MajorLineColor line at
   every fifth metre. The lines follow the surface's world position, so they run on the floor and up the walls, and a
   mesh moved or stretched keeps a 1 m grid. Each axis's line is drawn only on faces that are not perpendicular to that
   axis (a floor shows the X and Y lines, a wall facing +X shows the Y and Z lines). Lines are anti-aliased with the
   screen-space derivative of the position and fade out where one pixel covers more than 25 cm, so the far ground
   settles to BaseColor instead of shimmering. Regular nodes only, no Custom node; each step's first node carries a
   comment saying what it does. The graph is rebuilt only when GRAPH_VERSION changes.
   Parameters: BaseColor, LineColor, MajorLineColor (vectors); LineWidth, MajorLineWidth (scalars, centimetres, the
   whole width of the line).
2. MI_Blockout_Ground and MI_Blockout_Structure (same folder): instances of M_Blockout that only set the three
   colours. Ground is a mid olive green-grey and structure a lighter warm sand, so the floor and the walls read
   apart. Both are mid values, not near white, so the sky's exposure and the dark nights still read. Tune the
   colours here and run the script again.

It changes and saves those three assets and nothing else. Every line it prints starts with "SetUpBlockoutMaterial:",
and it ends with the facts of what it made.
"""

import unreal

MATERIAL_FOLDER = "/Game/Vestige/Materials"
MATERIAL_NAME = "M_Blockout"

# Bump when the graph's shape or a parameter's default changes, so a rerun rebuilds it.
GRAPH_VERSION = 1
# The first node's comment carries the version (a Material has no description property to put it in).
VERSION_COMMENT = ("1. The surface's absolute world position, in centimetres. "
                   "Built by EditorScripts/SetUpBlockoutMaterial.py, graph version %d." % GRAPH_VERSION)

MINOR_SPACING_M = 1.0
MAJOR_SPACING_M = 5.0
FADE_PIXEL_SIZE_M = 0.25  # lines fade out where one pixel covers this much of the world
FACE_THRESHOLD = 0.7  # an axis's line is drawn on faces whose normal's component on it is below this
FACE_SOFTNESS = 20.0  # how sharply that switches
ROUGHNESS = 0.9
SPECULAR = 0.2

# sRGB hex. The instances' tones; the material's own defaults are the ground's.
DEFAULTS = {"BaseColor": "6F7A5A", "LineColor": "4D5742", "MajorLineColor": "2F372A"}
SCALAR_DEFAULTS = {"LineWidth": 3.0, "MajorLineWidth": 7.0}
INSTANCES = {
    "MI_Blockout_Ground": {"BaseColor": "6F7A5A", "LineColor": "4D5742", "MajorLineColor": "2F372A"},
    "MI_Blockout_Structure": {"BaseColor": "B09A7E", "LineColor": "7C6A55", "MajorLineColor": "4E4235"},
}

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary


def log(message):
    unreal.log("SetUpBlockoutMaterial: " + message)


def fail(message):
    unreal.log_error("SetUpBlockoutMaterial: " + message)
    raise RuntimeError(message)


def srgb_to_linear(hex_color):
    """A colour written as sRGB hex ("6F7A5A"), as linear (r, g, b)."""
    if len(hex_color) != 6:
        fail("Not an RRGGBB colour: " + hex_color)
    result = []
    for i in range(3):
        c = int(hex_color[2 * i:2 * i + 2], 16) / 255.0
        result.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return tuple(result)


def linear_color(hex_color):
    return unreal.LinearColor(*srgb_to_linear(hex_color), 1.0)


def load_or_create(name, asset_class, factory):
    path = MATERIAL_FOLDER + "/" + name
    if ASSETS.does_asset_exist(path):
        return ASSETS.load_asset(path), False
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, MATERIAL_FOLDER, asset_class, factory)
    if asset is None:
        fail("Can't create " + path)
    log("made " + path)
    return asset, True


def save(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        fail("Can't save " + asset.get_path_name())
    log("saved " + asset.get_path_name())


class Graph:
    """Adds nodes to the material and connects them, failing on the first connection the library refuses."""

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
        """A node with inputs A and B (B left to a constant property when None), or Value for one-input nodes."""
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(a, expression, "A")
        if b is not None:
            self.connect(b, expression, "B")
        return expression

    def single(self, expression_class, x, y, source, comment=None, **properties):
        expression = self.node(expression_class, x, y, comment, **properties)
        self.connect(source, expression)
        return expression

    def mask(self, x, y, source, r=False, g=False, b=False):
        return self.single(unreal.MaterialExpressionComponentMask, x, y, source, r=r, g=g, b=b, a=False)

    def scalar(self, name, x, y, comment=None):
        return self.node(unreal.MaterialExpressionScalarParameter, x, y, comment, parameter_name=name,
                         default_value=SCALAR_DEFAULTS[name], group="Grid")

    def colour(self, name, x, y, comment=None):
        return self.node(unreal.MaterialExpressionVectorParameter, x, y, comment, parameter_name=name,
                         default_value=linear_color(DEFAULTS[name]), group="Grid")

    def lerp(self, x, y, a, b, alpha, comment=None):
        expression = self.node(unreal.MaterialExpressionLinearInterpolate, x, y, comment)
        self.connect(a, expression, "A")
        self.connect(b, expression, "B")
        self.connect(alpha, expression, "Alpha")
        return expression


def grid_lines(g, y, position, normal_weight, spacing_m, width_param, comment):
    """The coverage (0 to 1) of the lines every spacing_m metres, as one float."""
    cells = g.op(unreal.MaterialExpressionMultiply, -1900, y, position, const_b=0.01 / spacing_m, comment=comment)
    offset = g.op(unreal.MaterialExpressionAdd, -1750, y, cells, const_b=0.5)
    fraction = g.single(unreal.MaterialExpressionFrac, -1600, y, offset)
    centred = g.op(unreal.MaterialExpressionSubtract, -1450, y, fraction, const_b=0.5)
    distance = g.single(unreal.MaterialExpressionAbs, -1300, y, centred)  # in cells, from the nearest line
    ddx = g.single(unreal.MaterialExpressionDDX, -1750, y + 150, cells)
    ddy = g.single(unreal.MaterialExpressionDDY, -1750, y + 250, cells)
    ddx_abs = g.single(unreal.MaterialExpressionAbs, -1600, y + 150, ddx)
    ddy_abs = g.single(unreal.MaterialExpressionAbs, -1600, y + 250, ddy)
    footprint = g.op(unreal.MaterialExpressionAdd, -1450, y + 200, ddx_abs, ddy_abs)  # cells per pixel
    safe_footprint = g.op(unreal.MaterialExpressionMax, -1300, y + 200, footprint, const_b=0.0001)
    half_width = g.op(unreal.MaterialExpressionMultiply, -1300, y + 350, width_param, const_b=0.005 / spacing_m)
    inside = g.op(unreal.MaterialExpressionSubtract, -1100, y, half_width, distance)
    scaled = g.op(unreal.MaterialExpressionDivide, -950, y, inside, safe_footprint)
    biased = g.op(unreal.MaterialExpressionAdd, -800, y, scaled, const_b=0.5)
    covered = g.single(unreal.MaterialExpressionSaturate, -650, y, biased)
    far = g.op(unreal.MaterialExpressionMultiply, -1100, y + 200, footprint, const_b=spacing_m / FADE_PIXEL_SIZE_M)
    near = g.single(unreal.MaterialExpressionOneMinus, -950, y + 200, far)
    near_clamped = g.single(unreal.MaterialExpressionSaturate, -800, y + 200, near)
    faded = g.op(unreal.MaterialExpressionMultiply, -500, y, covered, near_clamped)
    on_face = g.op(unreal.MaterialExpressionMultiply, -350, y, faded, normal_weight)
    return g.op(unreal.MaterialExpressionMax, 0, y,
                g.op(unreal.MaterialExpressionMax, -150, y, g.mask(-250, y - 60, on_face, r=True),
                     g.mask(-250, y, on_face, g=True)),
                g.mask(-250, y + 60, on_face, b=True))


def build_graph(material):
    g = Graph(material)
    position = g.single(unreal.MaterialExpressionTruncateLWC, -2300, 0,
                        g.node(unreal.MaterialExpressionWorldPosition, -2500, 0,
                               VERSION_COMMENT))
    normal = g.node(unreal.MaterialExpressionPixelNormalWS, -2500, 400,
                    "2. Which axes' lines a face shows: axis i is drawn where |normal.i| < %.1f, so a floor shows "
                    "X and Y lines and a wall only the lines that cross it" % FACE_THRESHOLD)
    normal_abs = g.single(unreal.MaterialExpressionAbs, -2300, 400, normal)
    below = g.op(unreal.MaterialExpressionSubtract, -2150, 400, g.node(unreal.MaterialExpressionConstant, -2300, 480,
                                                                         r=FACE_THRESHOLD), normal_abs)
    sharp = g.op(unreal.MaterialExpressionMultiply, -2000, 400, below, const_b=FACE_SOFTNESS)
    face_weight = g.single(unreal.MaterialExpressionSaturate, -1850, 400, sharp)

    minor = grid_lines(g, 700, position, face_weight, MINOR_SPACING_M, g.scalar("LineWidth", -1900, 560),
                       "3. Minor lines: every %g m, anti-aliased by the position's screen derivative, faded out "
                       "where a pixel covers more than %g m" % (MINOR_SPACING_M, FADE_PIXEL_SIZE_M))
    major = grid_lines(g, 1500, position, face_weight, MAJOR_SPACING_M, g.scalar("MajorLineWidth", -1900, 1360),
                       "4. Major lines: every %g m, the same way" % MAJOR_SPACING_M)

    base = g.colour("BaseColor", 300, 600, "5. Base Color = lerp(lerp(BaseColor, LineColor, minor), MajorLineColor, major)")
    line = g.colour("LineColor", 300, 700)
    major_line = g.colour("MajorLineColor", 300, 800)
    with_minor = g.lerp(550, 650, base, line, minor)
    with_major = g.lerp(750, 700, with_minor, major_line, major)
    LIB.connect_material_property(with_major, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rough = g.node(unreal.MaterialExpressionConstant, 750, 850, "6. Rough and nearly non-specular: a matte stand-in",
                   r=ROUGHNESS)
    LIB.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    specular = g.node(unreal.MaterialExpressionConstant, 750, 950, r=SPECULAR)
    LIB.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)


def set_up_material():
    material, _ = load_or_create(MATERIAL_NAME, unreal.Material, unreal.MaterialFactoryNew())
    if any(e.get_editor_property("desc") == VERSION_COMMENT for e in LIB.get_material_expressions(material)):
        log(MATERIAL_NAME + " already has graph version %d" % GRAPH_VERSION)
        return material
    material.modify()
    LIB.delete_all_material_expressions(material)
    build_graph(material)
    errors = LIB.recompile_material(material)
    if errors:
        fail(MATERIAL_NAME + " doesn't compile: " + "; ".join(str(e) for e in errors))
    save(material)
    return material


def set_up_instance(name, material, colours):
    instance, _ = load_or_create(name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    instance.modify()
    LIB.set_material_instance_parent(instance, material)
    for parameter, hex_color in colours.items():
        LIB.set_material_instance_vector_parameter_value(instance, parameter, linear_color(hex_color))
    LIB.update_material_instance(instance)
    save(instance)
    return instance


def report(material, instances):
    expressions = LIB.get_material_expressions(material)
    custom = [e for e in expressions if isinstance(e, unreal.MaterialExpressionCustom)]
    log("fact %s nodes = %d, Custom nodes = %d, texture samples = %d" % (
        MATERIAL_NAME, len(expressions), len(custom),
        len([e for e in expressions if isinstance(e, unreal.MaterialExpressionTextureBase)])))
    log("fact %s scalar parameters = %s, vector parameters = %s" % (
        MATERIAL_NAME, sorted(str(n) for n in LIB.get_scalar_parameter_names(material)),
        sorted(str(n) for n in LIB.get_vector_parameter_names(material))))
    for instance in instances:
        values = {str(v.get_editor_property("parameter_info").get_editor_property("name")):
                  v.get_editor_property("parameter_value")
                  for v in instance.get_editor_property("vector_parameter_values")}
        log("fact %s parent = %s, overrides = %s" % (instance.get_name(), instance.get_editor_property("parent").get_name(),
                                                     sorted(values)))


def main():
    material = set_up_material()
    instances = [set_up_instance(name, material, colours) for name, colours in INSTANCES.items()]
    report(material, instances)
    log("done")


if __name__ == "__main__":
    main()
