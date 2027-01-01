# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""What the farmer's steps share: where they read and write. ../make_farmer.py sets the three folders."""

import os
from pathlib import Path

ART_BLENDER = Path(__file__).resolve().parents[1]
HEAD = ART_BLENDER / "data" / "farmer_head.fbx"
MEASURED = ART_BLENDER / "data" / "farmer_hair_measurements.json"
WORK = Path(os.environ["VESTIGE_FARMER_WORK"])      # what one step leaves for the next
OUT = Path(os.environ["VESTIGE_FARMER_OUT"])        # the files for Unreal
ROCKETBOX = Path(os.environ["VESTIGE_ROCKETBOX"])   # a copy of github.com/microsoft/Microsoft-Rocketbox


def rocketbox_file(avatar, path):
    """One file of an avatar, whose folder sits under Adults/ or Professions/."""
    found = sorted((ROCKETBOX / "Assets" / "Avatars").glob(f"*/{avatar}/{path}"))
    if len(found) != 1:
        raise FileNotFoundError(f"{avatar}/{path}: expected one file in {ROCKETBOX}, found {len(found)}")
    return found[0]


def once(items):
    """Each item once, in the order it came. A set of Blender's mesh elements has a new order on every run."""
    return list(dict.fromkeys(items))


def settle(bm):
    """Put the faces in a fixed order before a mesh is saved. Some of Blender's mesh tools add them in a new order on every run."""
    bm.verts.index_update()
    bm.faces.index_update()
    corners = [sorted(vertex.index for vertex in face.verts) for face in bm.faces]
    place = {face: number for number, face in enumerate(sorted(range(len(corners)), key=corners.__getitem__))}
    bm.faces.sort(key=lambda face: place[face.index])
    bm.faces.index_update()
