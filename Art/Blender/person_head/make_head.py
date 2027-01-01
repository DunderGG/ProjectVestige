# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Turns what fit_head.py wrote into a head for Blender, with its picture, and renders it bald. Needs Python with
Blender as a module (pip install bpy==5.3.1 numpy):

    python make_head.py --name NAME --dir DIR

Reads head_mesh.npz and head_picture.png from DIR and writes there:
    <NAME>_Head.fbx     skin and eyes, no shoulders, metres, Z up, facing -Y. ../farmer/join_head.py starts from one
    <NAME>_Head.blend   the same, and each point's number in GNM's model as the attribute gnm_point. Face shapes
                        find their points by it. An FBX can't hold it
    bald_0.png, bald_40.png, bald_90.png   from the front, three-quarter and side, in soft light

The mouth's lining, the teeth and the tongue are left out. A person who speaks needs them: their faces are in
head_mesh.npz, where `shown` is false.
"""

import argparse
import math
from pathlib import Path

import bpy  # First: with Blender as a Python module, mathutils exists only after it.
from mathutils import Vector
import numpy as np

NECK_LEFT = 0.040           # metres of neck kept below the chin


def find_chin(points):
    """The height of the chin: down the middle of the face from the nose's tip, until the profile jumps back.

    The same way of measuring as bl_measure.py in github.com/c2h5oh0802/photo-to-playable-metahuman (MIT), written anew.
    """
    middle = points[(abs(points[:, 0]) < .004) & (points[:, 1] < 0)]
    nose = middle[middle[:, 1].argmin()]
    front, chin = nose[1], None
    for height in np.arange(nose[2], nose[2] - .12, -.0015):
        near = middle[abs(middle[:, 2] - height) < .003]
        if not len(near):
            continue
        if near[:, 1].min() - front > .012:
            break
        front, chin = near[:, 1].min(), height
    return chin


def build(name, folder):
    data = np.load(folder / "head_mesh.npz")
    points = np.stack([data["points"][:, 0], -data["points"][:, 2], data["points"][:, 1]], 1)   # Y up to Z up
    faces, places = data["quads"][data["shown"]], data["places"][data["shown"]]
    chin = find_chin(points[np.unique(faces)])
    above = (points[faces][:, :, 2] > chin - NECK_LEFT).all(1)
    numbers, faces_now = np.unique(faces[above], return_inverse=True)
    mesh = bpy.data.meshes.new(f"{name}_Head")
    mesh.from_pydata(points[numbers].tolist(), [], faces_now.reshape(-1, 4).tolist())
    mesh.uv_layers.new(name="UVMap").data.foreach_set("uv", places[above].reshape(-1).astype("f4"))
    mesh.attributes.new("gnm_point", "INT", "POINT").data.foreach_set("value", numbers.astype("i4"))
    mesh.shade_smooth()
    material = bpy.data.materials.new(f"M_{name}_Head")
    material.use_nodes = True
    shader, picture = material.node_tree.nodes["Principled BSDF"], material.node_tree.nodes.new("ShaderNodeTexImage")
    picture.image = bpy.data.images.load(str(folder / "head_picture.png"))
    material.node_tree.links.new(picture.outputs["Color"], shader.inputs["Base Color"])
    shader.inputs["Roughness"].default_value = .6
    mesh.materials.append(material)
    head = bpy.data.objects.new(mesh.name, mesh)
    bpy.context.scene.collection.objects.link(head)
    top = points[numbers][:, 2].max()
    print(f"{len(numbers)} points, {int(above.sum())} faces, crown to chin {100 * (top - chin):.1f} cm")
    return head


def render_bald(head, folder):
    scene = bpy.context.scene
    points = np.array([vertex.co for vertex in head.data.vertices])
    middle = Vector((0, float(points[:, 1].mean()), float(points[:, 2].max()) - .13))
    scene.render.engine = "CYCLES"
    scene.cycles.samples, scene.cycles.use_denoising = 24, True
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = scene.render.resolution_y = 600
    scene.world = bpy.data.worlds.new("Soft")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.5, .5, .5, 1)
    light = bpy.data.objects.new("Light", bpy.data.lights.new("Light", "AREA"))
    light.data.energy, light.data.size = 9, 1.2
    light.location = (-.4, -1.4, middle.z + .5)
    light.rotation_euler = (middle - light.location).to_track_quat("-Z", "Y").to_euler()
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    camera.data.angle = math.radians(20)
    for item in (light, camera):
        scene.collection.objects.link(item)
    scene.camera = camera
    for degrees in (0, 40, 90):
        turn = math.radians(degrees)
        camera.location = middle + Vector((math.sin(turn), -math.cos(turn), 0))
        camera.rotation_euler = (middle - camera.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = str(folder / f"bald_{degrees}.png")
        bpy.ops.render.render(write_still=True)


def main():
    parser = argparse.ArgumentParser(description="Makes a head for Blender from what fit_head.py wrote.")
    parser.add_argument("--name", required=True, help="the person's name in the files, for example SleeperM")
    parser.add_argument("--dir", type=Path, required=True, help="the folder fit_head.py wrote to")
    args = parser.parse_args()
    folder = args.dir.resolve()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    head = build(args.name, folder)
    head.select_set(True)
    bpy.context.view_layer.objects.active = head
    bpy.ops.export_scene.fbx(filepath=str(folder / f"{args.name}_Head.fbx"), use_selection=True, path_mode="COPY",
                             embed_textures=True, mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(folder / f"{args.name}_Head.blend"))
    render_bald(head, folder)


if __name__ == "__main__":
    main()
