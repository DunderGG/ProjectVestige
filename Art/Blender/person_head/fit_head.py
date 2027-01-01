# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Fits a 3D head to the head views of a character sheet, and lays the sheet's face onto it. make_head.py is next.

Uses Google's GNM head model and its Head Prediction (Apache-2.0, https://github.com/google/GNM, tried at commit
aa3c115), in a Python 3.12 environment of its own:

    git clone https://github.com/google/GNM && pip install -e "GNM[predict-all]"
    python fit_head.py --sheet SHEET.png --views VIEWS.json --out-dir DIR

Never `pip install gnm`: that is another tool. The first run downloads about 3.5 GB. A fit takes about five
minutes on an ordinary computer and 10 GB of memory.

A head made with this needs @DunderGG's yes before it is committed: the one on record covers the farmer only.

VIEWS.json lists the head views, the front one first, then three-quarter and side. Each has its box on the sheet
in pixels (left, top, right, bottom) and the rows of the crown and the chin. The crown is the skull, guessed under
the hair, the same amount below the hair's top in every view:

    [{"box": [11, 81, 486, 642], "crown": 105, "chin": 380}, ...]

Writes into DIR:
    view_N.png        each view as it was fitted
    fit.npz           the person: identity (253 numbers), expression (383), and the camera of each view
    fit_on_views.jpg  each view, the head over it, and both mixed. Look at this before going on
    head_mesh.npz     the head with a straight neck, metres, Y up, for make_head.py
    head_picture.png  its skin: each part from the view that sees it most directly, the unseen side mirrored
"""

import argparse
import json
from pathlib import Path
import shutil
import tempfile

import cv2
from gnm.prediction import gnm_loader
from gnm.prediction.fitter import collection, first_order_fitter, forward, parameters, sample_data_loader
from gnm.prediction.fitter.losses import face_losses
from gnm.prediction.fitter.processors import (box, gmr as gmr_processor, intrinsics, landmark_weights,
                                              landmarks as landmark_processor, pipeline, pnp_initializer)
from gnm.prediction.fitter.scenarios import collection_builder, presets, scenario
from gnm.prediction.models import catalog
from gnm.prediction.predictors import gmr, landmarks
from gnm.prediction.predictors.detectors import iterative_detector
from gnm.shape import gnm_jax, gnm_numpy
import numpy as np

MODEL = {"version": gnm_numpy.GNMMajorVersion.V4, "variant": gnm_numpy.GNMVariant.HEAD}
CANVAS = 3400               # pixels a side: the detector wants a small head with much room round it
HEAD_PIXELS = 518           # crown to chin on that canvas
VIEW_SHARE = [1.0, 0.55, 0.5]   # how much each view counts where several see the same skin; the front first
PICTURE = 2048
# Where GNM's texture tiles go in one picture: left, bottom and size, as shares of it. The skin is the first.
TILES = {1001: (0, .25, .75), 1002: (.75, .75, .25), 1003: (.75, .5, .25), 1004: (.75, .25, .25),
         1005: (.75, 0, .25), 1006: (0, 0, .25), 1007: (.25, 0, .25)}
EYE_TILES, MOUTH_TILES = (1002, 1003, 1004, 1005), (1006, 1007)
MOUTH_COLOUR, LIP_COLOUR = (120, 130, 170), (45, 45, 85)    # BGR, where no view shows them


def cut_view(sheet, view):
    """The view scaled to HEAD_PIXELS and put in the middle of an empty canvas in the sheet's background colour."""
    left, top, right, bottom = view["box"]
    scale = HEAD_PIXELS / (view["chin"] - view["crown"])
    cut = cv2.resize(sheet[top:bottom, left:right], None, fx=scale, fy=scale,
                     interpolation=cv2.INTER_LANCZOS4 if scale > 1 else cv2.INTER_AREA)
    canvas = np.full((CANVAS, CANVAS, 3), np.median(sheet[:8].reshape(-1, 3), axis=0), np.uint8)
    x = round(CANVAS / 2 - cut.shape[1] / 2)
    y = round(CANVAS / 2 - ((view["crown"] + view["chin"]) / 2 - top) * scale)
    canvas[y:y + cut.shape[0], x:x + cut.shape[1]] = cut
    return canvas


def fit(model, pictures):
    """One person to all pictures, with GNM's own preset for that."""
    with tempfile.TemporaryDirectory() as folder:
        for index, picture in enumerate(pictures):
            shutil.copy(picture, f"{folder}/{index:02d}.png")
        sample = sample_data_loader.load_sample(folder)
        landmark_model = landmarks.LandmarkModel.from_remote(**MODEL, preset=catalog.LandmarkModelPreset.VIT_LARGE)
        head_model = gmr.GMRModel.from_remote(**MODEL, preset=catalog.GMRModelPreset.VIT_LARGE,
                                              signature="inference_with_camera_to_image")
        jax_model = gnm_jax.GNM.from_gnm(model)
        builder = collection_builder.CollectionBuilder.from_scenario(
            scenario.Scenario.SINGLE_PERSON_IMAGES, gnm_np=model, image_processor=sample.image_processor)
        fitter = first_order_fitter.FirstOrderFitter(
            stages=presets.same_person_preset(), losses=face_losses.build_face_loss(gnm_np=model), verbose=False,
            forward_fn=lambda parameters, collection: forward.landmark_fitting_forward(
                gnm_jnp=jax_model, parameters=parameters, collection=collection))
        steps = pipeline.ProcessorPipeline(processors=(
            builder.processors[0],
            box.IndependentImageBoxProcessor(detector=iterative_detector.IterativeDetector(model=landmark_model)),
            landmark_processor.DenseLandmarksProcessor(model=landmark_model, refinement_steps=0),
            *builder.processors[1:],
            landmark_weights.OutOfFrameWeightsProcessor(),
            intrinsics.IntrinsicsFromImageSizeProcessor(),
            gmr_processor.GMRProcessor(model=head_model, gnm_np=model),
            pnp_initializer.GNMPnPInitializer(gnm_np=model),
            fitter))
        _, found = steps.process(collection.Collection(), parameters.FittingParameters())
    values = {name: np.asarray(getattr(found.gnm, name).value)
              for name in ("identity", "expression", "rotations", "translation")}
    return {"identity": values["identity"].reshape(-1, 253)[0],
            "view_expressions": values["expression"].reshape(-1, 383),
            "expression": values["expression"].reshape(-1, 383).mean(0),    # one face for all: the views' mean
            "rotations": values["rotations"].reshape(-1, 4, 3),
            "translations": values["translation"].reshape(-1, 3)}


def in_view(model, person, expression, index):
    """The head's points in a view's space, and where they fall on its canvas."""
    points = model(identity=person["identity"], expression=expression, rotations=person["rotations"][index],
                   translation=person["translations"][index])
    return points, CANVAS * points[:, :2] / points[:, 2:] + CANVAS / 2


def face_normals(model, points):
    a, b, c = (points[model.triangles[:, corner]] for corner in range(3))
    return np.cross(b - a, c - a)


def draw_on_views(model, person, pictures):
    rows = []
    expressions = person["view_expressions"]
    for index, picture in enumerate(pictures):
        points, places = in_view(model, person, expressions[min(index, len(expressions) - 1)], index)
        normals = face_normals(model, points)
        normals /= np.linalg.norm(normals, axis=1, keepdims=True) + 1e-12
        light = np.clip(normals @ np.array([-.35, -.45, -.82]), 0, 1)
        drawn = picture.copy()
        for face in np.argsort(-points[model.triangles].mean(1)[:, 2]):     # the farthest first
            corners = np.round(places[model.triangles[face]] * 16).astype(np.int32)
            cv2.fillConvexPoly(drawn, corners, [float(60 + 180 * light[face])] * 3, cv2.LINE_AA, 4)
        middle = slice(CANVAS // 2 - 400, CANVAS // 2 + 400)
        rows.append(np.hstack([shown[middle, middle]
                               for shown in (picture, drawn, cv2.addWeighted(picture, .5, drawn, .5, 0))]))
    return np.vstack(rows)


def into_one_picture(places, tiles):
    places = places.copy()
    for tile, (left, bottom, size) in TILES.items():
        places[tiles == tile] = places[tiles == tile] * size + [left, bottom]
    return places


def facing(model, points):
    """How directly the camera sees each point: 1 straight on, 0 from the edge."""
    normals, faces = np.zeros_like(points), face_normals(model, points)
    for corner in range(3):
        np.add.at(normals, model.triangles[:, corner], faces)
    normals /= np.linalg.norm(normals, axis=1, keepdims=True) + 1e-12
    return -(normals * points / np.linalg.norm(points, axis=1, keepdims=True)).sum(1)


def face_mask(model):
    """1 on the face, fading to 0 before the hairline, where the pictures show hair and not skin."""
    mask, edges = model.vertex_group("hockey_mask").astype(float).copy(), model.edge_list
    for _ in range(14):
        total, count = np.zeros(len(mask)), np.zeros(len(mask))
        for one, other in ((0, 1), (1, 0)):
            np.add.at(total, edges[:, one], mask[edges[:, other]])
            np.add.at(count, edges[:, one], 1)
        mask = np.minimum(mask, total / np.maximum(count, 1))
    return mask


def paint(model, person, pictures):
    """The skin's picture, mixed from the views and, for the side no view shows, from their mirror image."""
    places, direct = [], []
    for index in range(len(pictures)):
        points, on_canvas = in_view(model, person, person["expression"], index)
        places.append(on_canvas)
        direct.append(facing(model, points))
    mirror = model.mirror_indices
    layers = [(0, None, VIEW_SHARE[0])]
    for index in range(1, len(pictures)):
        layers += [(index, None, VIEW_SHARE[index]), (index, mirror, VIEW_SHARE[index])]
    sources = []
    for index, order, share in layers:
        seen = direct[index] if order is None else direct[index][order]
        sources.append((places[index] if order is None else places[index][order], np.clip(seen - .25, 0, 1) ** 2 * share))

    triangles, tiles = model.triangles, model.triangle_udim_tiles
    group = lambda name: model.vertex_group(name) > .5
    lips = group("upper_lip") | group("lower_lip") | group("upper_lip_region") | group("lower_lip_region")
    lining, mask = group("mouth_sock"), face_mask(model)
    is_mouth, is_eye = np.isin(tiles, MOUTH_TILES), np.isin(tiles, EYE_TILES)
    shape = (PICTURE, PICTURE)
    map_x = np.full((len(layers), *shape), -1, np.float32)
    map_y, weight = map_x.copy(), np.zeros_like(map_x)
    used, kind, keep = np.zeros(shape, bool), np.zeros(shape, np.uint8), np.zeros(shape, np.float32)
    corners = into_one_picture(model.triangle_uvs, tiles) * [PICTURE, -PICTURE] + [0, PICTURE]
    for face, triangle in enumerate(triangles):
        place = corners[face]
        x0, y0 = np.maximum(np.floor(place.min(0)).astype(int) - 1, 0)
        x1, y1 = np.minimum(np.ceil(place.max(0)).astype(int) + 2, PICTURE)
        x, y = np.meshgrid(np.arange(x0, x1) + .5 - place[0, 0], np.arange(y0, y1) + .5 - place[0, 1])
        one, two = place[1] - place[0], place[2] - place[0]
        area = one[0] * two[1] - one[1] * two[0]
        if abs(area) < 1e-9:
            continue
        b, c = (x * two[1] - y * two[0]) / area, (one[0] * y - one[1] * x) / area
        inside = (1 - b - c > -.15) & (b > -.15) & (c > -.15)       # a little over the edge, so no seam shows
        if not inside.any():
            continue
        shares = np.stack([(1 - b - c)[inside], b[inside], c[inside]], 1)
        rows, columns = np.nonzero(inside)
        rows, columns = rows + y0, columns + x0
        on_lips = lips[triangle].all()
        used[rows, columns] = True
        kind[rows, columns] = 2 if is_mouth[face] else 3 if on_lips else 1
        if is_mouth[face] or lining[triangle].all():
            keep[rows, columns] = 0
        elif is_eye[face] or on_lips and direct[0][triangle].mean() > .2:
            keep[rows, columns] = 1
        else:
            keep[rows, columns] = np.clip((shares @ mask[triangle] - .3) / .6, 0, 1)
        for layer, (where, share) in enumerate(sources):
            place_in_view = shares @ where[triangle]
            map_x[layer, rows, columns], map_y[layer, rows, columns] = place_in_view[:, 0], place_in_view[:, 1]
            # The eyes come from the front view alone, or they would show two irises.
            weight[layer, rows, columns] = float(layer == 0) if is_eye[face] else np.clip(shares @ share[triangle], 0, 1)
    weight **= 2        # favours the view that sees a point most directly
    mixed, total = np.zeros((*shape, 3), np.float32), np.full(shape, 1e-4, np.float32)
    for layer, (index, _, _) in enumerate(layers):
        mixed += weight[layer][..., None] * cv2.remap(pictures[index], map_x[layer], map_y[layer], cv2.INTER_CUBIC,
                                                      borderMode=cv2.BORDER_REPLICATE)
        total += weight[layer]
    cheeks = places[0][group("left_cheek_region") | group("right_cheek_region")].astype(int)
    skin = np.median(pictures[0][cheeks[:, 1], cheeks[:, 0]].astype(float), 0)
    plain = np.where((kind == 2)[..., None], np.float32(MOUTH_COLOUR), skin.astype(np.float32))
    plain[kind == 3] = LIP_COLOUR
    share = (keep * np.clip(total / .02, 0, 1))[..., None]
    picture = np.clip(mixed / total[..., None] * share + plain * (1 - share), 0, 255).astype(np.uint8)
    picture[~used] = skin
    return picture


def main():
    parser = argparse.ArgumentParser(description="Fits a 3D head to the head views of a character sheet.")
    parser.add_argument("--sheet", type=Path, required=True)
    parser.add_argument("--views", type=Path, required=True, help="JSON: the views' boxes, crowns and chins")
    parser.add_argument("--out-dir", type=Path, required=True)
    parser.add_argument("--keep-fit", action="store_true", help="use the fit.npz that is there; only paint again")
    args = parser.parse_args()
    views = json.loads(args.views.read_text(encoding="utf-8"))
    if not 2 <= len(views) <= len(VIEW_SHARE):
        parser.error(f"{args.views} must list two or three views, the front one first")
    sheet = cv2.imread(str(args.sheet), cv2.IMREAD_COLOR)
    if sheet is None:
        parser.error(f"can't read {args.sheet}")
    args.out_dir.mkdir(parents=True, exist_ok=True)
    pictures = [cut_view(sheet, view) for view in views]
    files = [args.out_dir / f"view_{index}.png" for index in range(len(views))]
    for file, picture in zip(files, pictures):
        cv2.imwrite(str(file), picture)

    model = gnm_loader.load_gnm_from_remote(gnm_numpy.GNM, **MODEL)
    if args.keep_fit:
        person = dict(np.load(args.out_dir / "fit.npz"))
    else:
        person = fit(model, files)
        np.savez(args.out_dir / "fit.npz", **person)
    cv2.imwrite(str(args.out_dir / "fit_on_views.jpg"), draw_on_views(model, person, pictures))
    cv2.imwrite(str(args.out_dir / "head_picture.png"), paint(model, person, pictures))

    points = model(identity=person["identity"], expression=person["expression"], rotations=np.zeros((4, 3)),
                   translation=np.zeros(3))
    shown = np.zeros(len(model.quads), bool)
    for name in ("skin", "eye_exteriors"):
        shown[model.quad_indices_for_group(name)] = True
    shown[model.quad_indices_for_group("mouth_sock")] = False
    np.savez(args.out_dir / "head_mesh.npz", points=points, quads=model.quads, shown=shown,
             places=into_one_picture(model.quad_uvs, model.quad_udim_tiles))
    print(f"wrote {args.out_dir}; look at fit_on_views.jpg first")


if __name__ == "__main__":
    main()
