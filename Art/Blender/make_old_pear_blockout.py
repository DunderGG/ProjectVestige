# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""ART-022 r5 temporary bare pear with its fixed swing. Run headless in Blender 5.3.

Build the approved wide-farm preview in metres. Origin at grade, gate on -Y,
seat on +X. The enlargement is baked in. No foliage, rider or production
collision. The level uses the static triangles for this placement check only.
"""

from math import cos, hypot, pi, radians, sin
from pathlib import Path
from random import Random
from tempfile import TemporaryDirectory

import bpy
import numpy as np
from mathutils import Vector

NAME = "SM_OldPear_Blockout"
OUTPUT = Path(__file__).resolve().parents[1] / "Export" / (NAME + ".fbx")


def scaffold(tube):
    rng = Random(2204)
    rand = rng.uniform

    # Buttresses twist away from the core, then divide where they meet the soil.
    for i, (angle, length, radius, turn) in enumerate([
        (0.03, 2.43, .39, .13), (.59, 2.04, .28, -.16),
        (1.14, 2.63, .34, .18), (1.89, 2.24, .26, -.05),
        (2.31, 2.73, .36, .12), (2.92, 3.04, .39, -.13),
        (3.53, 2.88, .37, .1), (4.11, 2.23, .29, -.17),
        (4.76, 2.21, .35, -.15), (5.27, 2.67, .30, -.08),
        (5.83, 2.39, .33, .09)
    ]):
        def polar(distance, shift, height, thickness):
            return (distance*cos(angle+shift), distance*sin(angle+shift),
                    height, thickness*radius)

        path = [polar(.28, -.38, 1.08, .68), polar(.49, -.21, .72, .98),
                polar(.87, -.08, .38, 1), polar(.53*length, .03, .19, .79),
                polar(.76*length, turn, .115, .49),
                polar(.9*length, turn*.7, .055, .26), polar(length, turn*.8, -.05, .09)]
        tube(f"Root_{i:02}", path)
        for k, side in enumerate((-1, 1)):
            x, y, z, r = path[3+k]
            tube(f"Root_{i:02}_toe{k}", [
                (x,y,z,r*.55), polar(length*(.67+.12*k), turn*.7+side*.12, .105, .39),
                polar(length*(.8+.055*k), turn+side*.19, .05, .22),
                polar(length*(.92+.04*k), turn+side*.24, -.04, .065)])

    # Curved core and large scaffolds. Fork anchors share exact centreline points.
    core = [(0,0,-.12,.84), (0,.03,.35,.74), (-.18,.05,.92,.59),
            (-.29,.04,1.43,.51), (-.21,-.06,1.95,.51), (.12,-.14,2.45,.54),
            (.55,-.10,2.95,.52), (.84,.03,3.43,.44), (.76,.11,3.96,.37),
            (.31,.18,4.52,.29), (.04,.28,5.04,.24), (-.48,.21,5.43,.19),
            (-.83,-.03,5.87,.15), (-.88,-.08,6.35,.115), (-1.25,-.28,6.81,.062),
            (-1.38,-.31,7.23,.019)]
    tube("Trunk", core)
    arm = [(.55,-.10,2.95,.355), (1.12,-.19,3.13,.32), (1.68,-.22,3.36,.268),
           (2.13,-.11,3.32,.212), (2.59,0,3.10,.164), (2.8,0,3.1,.16),
           (3.6,0,3.1,.16), (3.82,0,3.1,.14), (4.12,.15,3.22,.11),
           (4.53,.39,3.14,.074), (5.05,.48,3.26,.024)]
    tube("SwingArm", arm)

    # Guide stems end in tapered shoots. Fork angles and step lengths vary by twig.
    serial = 0

    def brush(p, direction, length, radius, depth):
        nonlocal serial
        serial += 1
        dx, dy, dz = direction
        norm = hypot(dx, dy, dz)
        dx, dy, dz = dx/norm, dy/norm, dz/norm
        x,y,z = p[:3]
        path = [(x,y,z,radius)]
        for t, scale in ((.33, .81), (.64,.61), (1, .33 if depth else .13)):
            path.append((x+length*(dx*t+rand(-.08,.08)), y+length*(dy*t+rand(-.08,.08)),
                         min(7.5,z+length*(dz*t+rand(-.08,.08))), radius*scale))
        tube(f"Shoot_{serial:03}", path)
        if depth:
            sign = rng.choice((-1,1))
            for anchor, side in ((path[1], sign), (path[3], -sign)):
                vector = (dx+rand(-.52,.52)-side*.56*dz,
                          dy+rand(-.85,.85), dz+side*.78*dx+rand(-.35,.56))
                brush(anchor, vector, length*rand(.43,.69), radius*.46, depth-1)

    def limb(name, origin, *pts):
        path = [(*origin[:3], min(origin[3]*.87,pts[0][3]*1.26)), *pts]
        tube(name, path)
        return path

    right = limb("EastLeader", core[8], (1.17,.43,4.65,.255), (1.31,.61,5.19,.224),
                 (1.68,.78,5.53,.173), (1.85,.81,6.07,.116), (2.26,.72,6.49,.055),
                 (2.43,.59,6.88,.021))
    upper = limb("EastTable", right[2], (1.93,.36,5.37,.158), (2.55,.18,5.31,.126),
                 (3.02,.08,5.53,.092), (3.43,-.07,5.45,.062), (3.95,-.16,5.61,.019))
    middle = limb("EastFan", core[7], (1.38,-.45,3.91,.222), (1.94,-.66,4.07,.18),
                  (2.5,-.88,3.98,.14), (3.01,-1.06,4.17,.097),
                  (3.53,-1.32,4.15,.064), (4.07,-1.64,4.41,.025))
    left = limb("WestFan", core[7], (.12,-.13,3.96,.30), (-.65,-.26,4.10,.233),
                (-1.2,-.44,4.36,.197), (-1.78,-.59,4.27,.166),
                (-2.32,-.51,4.06,.144), (-2.99,-.35,4.11,.102),
                (-3.54,-.22,3.94,.075), (-4.2,-.16,4.02,.026))
    high = limb("WestTable", core[10], (-.58,.65,5.09,.205), (-1.24,.74,5.24,.169),
                (-1.79,.92,5.09,.148), (-2.47,1.11,5.27,.125), (-2.96,1.37,5.57,.087),
                (-3.27,1.5,6.01,.054), (-3.58,1.44,6.15,.023))
    back = limb("RearLeader", core[6], (.51,.58,3.57,.263), (.09,1.12,3.97,.212),
                (-.16,1.78,4.3,.169), (-.44,2.32,4.86,.137),
                (-.31,2.91,5.22,.096), (-.56,3.58,5.34,.04))
    near = limb("GateLeader", core[9], (-.15,-.41,4.86,.157), (-.62,-1.12,5.03,.132),
                (-.92,-1.78,5.54,.088), (-1.31,-2.36,5.71,.053), (-1.75,-2.86,5.59,.02))

    stems = [core[11:], arm[7:], right[3:], upper, middle, left[4:], high[3:], back[4:], near[2:],
        limb("WestDip",left[6],(-3.35,-.67,3.73,.062),(-3.81,-.76,3.58,.036),(-4.19,-.9,3.29,.02)),
        limb("WestSpur",left[3],(-1.59,-1.17,4.68,.101),(-2.08,-1.7,4.59,.069),(-2.56,-2.31,4.83,.03)),
        limb("WestReach",high[4],(-3.14,1.01,5.18,.084),(-3.52,.91,4.99,.062),(-4.1,.72,5.24,.02)),
        limb("WestHigh",core[12],(-1.56,.04,6.02,.104),(-2.08,.03,6.37,.07),(-2.63,-.17,6.41,.02)),
        limb("Apex",core[13],(-.51,.06,6.69,.079),(-.12,.2,6.78,.057),(.23,.24,7.19,.017)),
        limb("EastTip",upper[3],(3.12,.18,5.96,.061),(3.48,.51,6.31,.022)),
        limb("EastSpur",middle[4],(3.49,-1.02,3.92,.057),(4.1,-.77,3.97,.027)),
        limb("RearEast",back[3],(.53,2.36,4.37,.123),(1.28,2.61,4.72,.1),(1.76,3.08,4.69,.071),(2.21,3.46,4.91,.027)),
        limb("RearWest",back[2],(-.61,1.96,3.96,.129),(-1.34,2.48,4.33,.102),(-2.07,2.75,4.24,.064),(-2.72,3.06,4.48,.02)),
        limb("RearHigh",right[4],(1.43,1.53,6.22,.09),(1.26,2.08,6.62,.067),(1.48,2.69,6.75,.024)),
        limb("GateEast",middle[2],(1.79,-1.36,4.51,.103),(1.45,-1.97,4.68,.079),(1.58,-2.74,4.99,.051),(1.39,-3.04,5.3,.03)),
        limb("GateWest",left[5],(-2.53,-1.24,4.19,.1),(-2.95,-1.98,4.04,.072),(-3.43,-2.38,4.16,.024)),
        limb("SwingFork",arm[8],(4.37,-.31,3.51,.066),(4.61,-.58,3.57,.026))]
    for stem in stems:
        prev, tip = stem[-2:]
        outward = [b-a for a,b in zip(prev[:3],tip[:3])]
        brush(tip, outward, .24 if tip[2]>7 else .4, .019, 1)
        for anchor in stem[1:-1]:
            sign = 1 if anchor[0] > 0 else -1
            brush(anchor, (sign*rand(.12,.79),rand(-.72,.72),rand(.35,1)),
                  .34 if anchor[2]>6.75 else rand(.41,.69), .034, 2)


def wide_pear(tube):
    # The original scaffold spans 10.288 m and peaks at 7.509 m.
    height, width, depth_gain, girth = 11.1, 16., 1.39, 1.68
    reach = width / 10.288
    lift = (height - 2.45) / (7.509 - 2.45)

    def above(x, y, z, radius):
        # Keep the low bend of the trunk rounded. Extend both leaders above it.
        blend = min(1., max(0., (z - 1.95) / 1.9, (abs(x) - .8) / 2.4))
        x *= 1.23 + blend * (reach - 1.23)
        y *= 1.13 + blend * (depth_gain - 1.13)
        z += max(0., z - 2.45) * (lift - 1.)
        # Increase scaffold mass but keep the fine shoots delicate.
        radius *= 1.16 + (girth - 1.16) * min(1., radius / .29)
        return x, y, z, radius

    def reshape(name, path):
        if name.startswith("Root"):
            # Thicken the shoulder, then flatten and tuck the toes inside the
            # wide proxy footprint to avoid raising a ridge across the path.
            wood = [(1.20*x, 1.08*y, z, r*(1.02 + .35*max(0., z)))
                    for x, y, z, r in path]
        elif name == "SwingArm":
            # Use a rising elbow and a low saddle, with straight neighbours
            # either side of the wrap interval so Catmull-Rom stays horizontal.
            wood = [above(*path[0]),
                    (1.52, -.24, 3.66, .32*girth),
                    (2.12, -.26, 3.83, .275*girth),
                    (2.72, -.14, 3.62, .205*girth),
                    (3.32, 0., 3.10, .183),
                    (3.63, 0., 3.10, .16),
                    (4.50, 0., 3.10, .16),
                    (4.86, 0., 3.10, .152),
                    *[above(*point) for point in path[8:]]]
        else:
            wood = [above(*point) for point in path]
        tube(name, wood)

    scaffold(reshape)


def tube(name, points, material, *, wood=False):
    # Sweep rings along the Catmull-Rom centreline. Transport each ring's
    # radial axis so the bark ridges follow the bend without twisting.
    p = np.asarray(points, float)
    p = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]])
    path = []
    for a, b, d, e in zip(p, p[1:], p[2:], p[3:]):
        for t in (0, .25, .5, .75):
            path.append(b + .5 * t * ((d - a) + t * (
                (2*a - 5*b + 4*d - e) + t * (-a + 3*b - 3*d + e))))
    path.append(p[-2])
    n = 20 if max(p[1:-1, 3]) > .12 else 9
    verts, faces = [], []
    u = None
    for i, q in enumerate(path):
        delta = path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]
        axis = Vector(delta[:3]).normalized()
        u = axis.orthogonal().normalized() if u is None else (u - axis * u.dot(axis)).normalized()
        v = axis.cross(u)
        for j in range(n):
            angle = 2 * pi * j / n
            r = max(.002, q[3])
            if wood and r > .12:
                r *= 1 + .04 * cos(5 * angle + .1 * i) + .025 * sin(3 * angle)
            verts.append(Vector(q[:3]) + float(r) * (u * cos(angle) + v * sin(angle)))
            if i:
                k = i * n + j
                neighbor = i * n + (j + 1) % n
                faces.append((k - n, neighbor - n, neighbor, k))
    faces.extend([tuple(reversed(range(n))), tuple(range(len(verts) - n, len(verts)))])
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    mesh.polygons.foreach_set("use_smooth", [True] * len(faces))
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    obj.data.materials.append(material)
    return obj


def material(name, color):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = .82
    return mat


def build_wood():
    bark = material("Weathered clay", (.19, .12, .075))
    wide_pear(lambda name, path: tube(name, path, bark, wood=True))
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=14, location=(-.32, -.899, 2.095))
    scar = bpy.context.object
    scar.data.materials.append(material("Scar", (.21, .149, .106)))
    scar.scale = (.219, .107, .345)
    scar.rotation_euler = (radians(-14), radians(35), radians(-20))
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = bpy.data.objects["Trunk"]
    bpy.ops.object.join()
    bpy.context.object.name = NAME


def build_swing():
    hemp = material("Hemp", (.46, .29, .12))
    pivot = bpy.data.objects.new("Swing pivot", None)
    bpy.context.scene.collection.objects.link(pivot)
    pivot.location = (4.064, 0, 3.10)
    for side in (-1, 1):
        x = side * .2
        for offset in (-.016, .016):
            bpy.ops.mesh.primitive_torus_add(
                major_radius=.17, minor_radius=.017,
                location=(4.064 + x + offset, 0, 3.1), rotation=(0, pi / 2, 0))
            bpy.context.object.data.materials.append(hemp)
        tube("Drop", [(x, 0, -.153, .014), (x, 0, -2.67, .014)], hemp).parent = pivot
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, -2.64))
    seat = bpy.context.object
    seat.name = "Seat"
    seat.data.materials.append(material("Seat", (.24, .105, .038)))
    seat.scale = (.5, .22, .055)
    seat.parent = pivot
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bevel = seat.modifiers.new("Soft edge", "BEVEL")
    bevel.width = .009
    bevel.segments = 3
    bpy.context.view_layer.update()


def join_preview():
    # Keep the r5 handoff triangulation, material boundaries and split normals.
    with TemporaryDirectory() as folder:
        path = str(Path(folder) / "preview.glb")
        bpy.ops.export_scene.gltf(
            filepath=path, export_format="GLB", export_apply=True, export_animations=False)
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.gltf(filepath=path)

    bpy.ops.object.select_all(action="DESELECT")
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    transforms = [obj.matrix_world.copy() for obj in meshes]
    for obj, transform in zip(meshes, transforms):
        obj.parent = None
        obj.matrix_world = transform
        obj.select_set(True)
    bpy.context.view_layer.objects.active = bpy.data.objects[NAME]
    bpy.ops.object.join()
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    mesh = bpy.context.object.data
    mesh.name = NAME
    if [m.name for m in mesh.materials] != ["Weathered clay", "Scar", "Hemp", "Seat"]:
        raise RuntimeError(f"Unexpected r5 materials {[m.name for m in mesh.materials]}")
    print(NAME, len(mesh.loop_triangles), "triangles", tuple(bpy.context.object.dimensions))


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    build_wood()
    build_swing()
    join_preview()
    units = bpy.context.scene.unit_settings
    units.system = "METRIC"
    units.scale_length = 1.0
    bpy.ops.export_scene.fbx(
        filepath=str(OUTPUT), use_selection=True, object_types={"MESH"},
        apply_scale_options="FBX_SCALE_UNITS", axis_forward="X", axis_up="Z",
        mesh_smooth_type="FACE", use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False)


if __name__ == "__main__":
    main()
