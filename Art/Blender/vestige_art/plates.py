# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Building blocks for detailed machines: curved armour plates with a real thickness and soft edges, turned
parts, cables, bolts and hanging cloth.

geometry.py makes simple solids for flat-coloured props. This module is for a model that gets textures
(surfaces.py), where gaps between plates, rounded edges and bolts carry the look.

A Part is one rigid piece in a bmesh of its own, built round its own origin. It can be carved, softened,
mirrored and placed, and is then added to the model. A Skin is the shape plates are cut from: a cross-section
that changes along a height. Plates cut from one Skin always fit each other, so a seam is only a gap between
two ranges of angles.

The faces' slots are the surfaces.py surfaces. Five attributes tell the textures more than the shape does:
    second   (vertex)  how much of the second paint covers the first, 0 to 1: surfaces.py wears the border away
    tone     (vertex)  a small brightness difference from part to part
    sheet    (vertex)  on cloth and leather: metres to the nearest side edge and end edge, and along both
    detail   (face)    the share of the texture the face gets: 1 is normal, less for what is hardly seen
    island   (face)    faces with one number are laid out together in the texture; 0 leaves them to surfaces.py
Sheets, lofts and turned parts are laid out as they are made (_unroll), since their rows are known here: one strip
each, where an automatic layout would cut them into many small pieces.
"""

import itertools
import math

import bmesh
import bpy
from mathutils import Matrix, Vector

HIDDEN = 0.3    # `detail` of a plate's inside
BOLT_ISLAND = 1  # every bolt uses the same spot of the texture
_islands = itertools.count(BOLT_ISLAND + 1)


def facet(cut=0.35, soft=0.12):
    """A square of half size 1 with its corners cut off by `cut` and each new corner rounded by `soft`: the armour's
    cross-section, as (x, y) counter-clockwise. A Skin scales it."""
    corners = []
    for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        pair = [Vector((sx, sy * (1 - cut))), Vector((sx * (1 - cut), sy))]
        corners += pair if sx * sy > 0 else pair[::-1]
    points = []
    for before, corner, after in zip(corners[-1:] + corners[:-1], corners, corners[1:] + corners[:1]):
        for other in (before, after):
            step = other - corner
            points.append(tuple(corner + step * min(0.45, soft / step.length)))
    return points


def ring(outline, z, half_x, half_y, x=0.0, y=0.0):
    """One row for Part.loft: the outline scaled and moved."""
    return [Vector((x + half_x * u, y + half_y * v, z)) for u, v in outline]


def circle(sides=24):
    return [(math.cos(2 * math.pi * k / sides), math.sin(2 * math.pi * k / sides)) for k in range(sides)]


def rounded_square(power=3.6, sides=32):
    """A square with very round corners (a superellipse); a higher power is squarer."""
    points = []
    for x, y in circle(sides):
        size = (abs(x) ** power + abs(y) ** power) ** (-1 / power)
        points.append((x * size, y * size))
    return points


def smooth_stations(stations, steps):
    """`steps` stations between each two of the given ones, on a curve through them all (Catmull-Rom)."""
    ends = [stations[0]] + list(stations) + [stations[-1]]
    out = []
    for a, b, c, d in zip(ends, ends[1:], ends[2:], ends[3:]):
        for k in range(steps):
            t = k / steps
            out.append(tuple(0.5 * (2 * q + (r - p) * t + (2 * p - 5 * q + 4 * r - s) * t * t + (3 * q - p - 3 * r + s) * t ** 3)
                             for p, q, r, s in zip(a, b, c, d)))
    return out + [tuple(stations[-1])]


def _fill(values, most):
    """The sorted values with more between those that are further apart than `most`."""
    out = values[:1]
    for low, high in zip(values, values[1:]):
        pieces = max(1, math.ceil((high - low) / most - 1e-6))
        out += [low + (high - low) * (k + 1) / pieces for k in range(pieces)]
    return out


class Skin:
    """A cross-section (see facet, circle) swept up a height. A station is (z, half x, half y) or (z, half x, half y,
    centre x, centre y). A place on the skin is an angle in degrees, 0 the front (+X) and 90 the left (+Y), and z."""

    def __init__(self, outline, stations):
        self.outline = [Vector(p) for p in outline]
        self.stations = [tuple(s) + (0.0,) * (5 - len(s)) for s in stations]
        self.corners = sorted(math.degrees(math.atan2(p.y, p.x)) % 360 for p in self.outline)

    def _unit(self, angle):
        ray = Vector((math.cos(math.radians(angle)), math.sin(math.radians(angle))))
        for a, b in zip(self.outline, self.outline[1:] + self.outline[:1]):
            cross_a, cross_b = ray.x * a.y - ray.y * a.x, ray.x * b.y - ray.y * b.x
            if cross_a <= 1e-9 and cross_b >= -1e-9 and (a + b).dot(ray) > 0 and cross_b - cross_a > 1e-9:
                return a + (b - a) * (-cross_a / (cross_b - cross_a))
        raise ValueError(f"the outline has no point at {angle} degrees")

    def at(self, angle, z):
        stations = self.stations
        z = min(max(z, stations[0][0]), stations[-1][0])
        low, high = next((p for p in zip(stations, stations[1:]) if p[0][0] <= z <= p[1][0]), stations[-2:])
        t = (z - low[0]) / (high[0] - low[0])
        _, half_x, half_y, x, y = (p + (q - p) * t for p, q in zip(low, high))
        unit = self._unit(angle)
        return Vector((x + unit.x * half_x, y + unit.y * half_y, z))

    def normal(self, angle, z):
        lowest, highest = self.stations[0][0], self.stations[-1][0]
        step = 0.02 * (highest - lowest)
        round_ = self.at(angle + 2.0, z) - self.at(angle - 2.0, z)
        up = self.at(angle, min(z + step, highest)) - self.at(angle, max(z - step, lowest))
        return round_.cross(up).normalized()

    def angles(self, start, end, most=20.0):
        """The angles a plate needs from start to end: the outline's own corners, and more where they are far apart."""
        found = [start] + [c + turn for turn in (-360, 0, 360) for c in self.corners if start + 1.5 < c + turn < end - 1.5] + [end]
        return _fill(sorted(found), most)

    def heights(self, low, high, most=1.0):
        """The heights a plate needs, at most `most` metres apart."""
        found = [low] + [s[0] for s in self.stations if low + 1e-4 < s[0] < high - 1e-4] + [high]
        return _fill(found, most)


class Part:
    """One piece, or several that move together. The methods that add geometry return its faces."""

    def __init__(self, slots, tone=0.0):
        self.slots, self.tone = slots, tone
        self.bm = bmesh.new()
        self._layers()

    def _layers(self):
        layers = self.bm.verts.layers
        self.second = layers.float.get("second") or layers.float.new("second")
        self.shade = layers.float.get("tone") or layers.float.new("tone")
        self.sheet = layers.float_color.get("sheet") or layers.float_color.new("sheet")
        faces = self.bm.faces.layers.float
        self.detail = faces.get("detail") or faces.new("detail")
        numbers = self.bm.faces.layers.int
        self.island = numbers.get("island") or numbers.new("island")
        self.uv = self.bm.loops.layers.uv.get("UVMap") or self.bm.loops.layers.uv.new("UVMap")

    def _finish(self, faces, slot, detail=1.0):
        index = self.slots[slot]
        for face in faces:
            face.material_index = index
            face[self.detail] = detail
            face.smooth = True
        for vert in {v for f in faces for v in f.verts}:
            vert[self.shade] = self.tone
        return faces

    def _strip(self, low, high, closed):
        """Quads between two rows of vertices, facing outwards when the rows run counter-clockwise seen from `high`. A row
        of one vertex is a point where the rows close."""
        count = max(len(low), len(high))
        faces = []
        for k in range(count if closed else count - 1):
            corners = [low[k % len(low)], low[(k + 1) % len(low)], high[(k + 1) % len(high)], high[k % len(high)]]
            faces.append(self.bm.faces.new(list(dict.fromkeys(corners))))
        return faces

    def _sheet(self, rows, closed, island=None):
        """All the quads through rows of vertices, laid out flat in the texture as one piece in its true size."""
        bands = [self._strip(low, high, closed) for low, high in zip(rows, rows[1:])]
        island = island or next(_islands)
        count = max(len(row) for row in rows)
        full = [[row[k % len(row)].co for k in range(count + 1 if closed else count)] for row in rows]
        steps = [max((row[k + 1] - row[k]).length for row in full) for k in range(len(full[0]) - 1)]
        ups = [max((a - b).length for a, b in zip(low, high)) for low, high in zip(full, full[1:])]
        across, along_ = [0.0, *itertools.accumulate(steps)], [0.0, *itertools.accumulate(ups)]
        for j, band in enumerate(bands):
            for k, face in enumerate(band):
                face[self.island] = island
                places = [(rows[j][k % len(rows[j])], k, j), (rows[j][(k + 1) % len(rows[j])], k + 1, j),
                          (rows[j + 1][(k + 1) % len(rows[j + 1])], k + 1, j + 1), (rows[j + 1][k % len(rows[j + 1])], k, j + 1)]
                for loop in face.loops:
                    column, row = next((c, r) for vert, c, r in places if vert is loop.vert)
                    loop[self.uv].uv = (across[column], along_[row])
        return [face for band in bands for face in band]

    # -- plates ---------------------------------------------------------------------------------------------

    def plate(self, skin, slot, angles=(0.0, 360.0), low=None, high=None, thick=0.004, lift=0.0, inside=None, soft=0.0012,
              most=20.0, step=1.0, detail=1.0):
        """A piece of `skin` with a thickness: from one angle to another and from a low to a high edge. low and high
        are heights, or functions of the angle for a cut-out or slanted edge. lift moves it out from the skin.
        `inside` is the slot of the inner side. most and step are the largest distances between its rows, in degrees and
        metres: smaller where a patch of the second paint needs them."""
        closed = abs(angles[1] - angles[0] - 360.0) < 1e-6
        around = skin.angles(*angles, most=most)
        if closed:
            around = around[:-1]
        low = skin.stations[0][0] if low is None else low
        high = skin.stations[-1][0] if high is None else high
        low_at, high_at = (edge if callable(edge) else (lambda _, e=edge: e) for edge in (low, high))
        lows, highs = [low_at(a) for a in around], [high_at(a) for a in around]
        levels = skin.heights(min(lows), max(highs), step)
        shares = [(z - levels[0]) / (levels[-1] - levels[0]) for z in levels]
        rows = [[], []]
        for share in shares:
            for side, offset in enumerate((lift, lift - thick)):
                row = []
                for angle, z0, z1 in zip(around, lows, highs):
                    z = z0 + (z1 - z0) * share
                    row.append(self.bm.verts.new(skin.at(angle, z) + skin.normal(angle, z) * offset))
                rows[side].append(row)
        outer, inner = rows
        faces = self._sheet(outer, closed)
        back = self._sheet(inner[::-1], closed)
        rim = self._sheet([inner[0], outer[0]], closed) + self._sheet([outer[-1], inner[-1]], closed)
        if not closed:
            for k, flip in ((0, False), (-1, True)):
                near, far = [r[k] for r in outer], [r[k] for r in inner]
                rim += self._sheet([far, near] if flip else [near, far], False)
        self._finish(faces, slot, detail)
        self._finish(rim, slot, 0.75 * detail)
        self._finish(back, inside or slot, HIDDEN * detail)
        if soft:
            front = set(faces)
            edges = [e for e in {e for f in rim for e in f.edges} if any(f in front for f in e.link_faces)]
            self._bevel(edges, soft)
        return [f for f in faces if f.is_valid]

    def wrap(self, skin, slot, low=None, high=None, cap=(False, False), detail=1.0, most=20.0):
        """All of a skin as one closed surface without a thickness, for what is seen from outside only."""
        around = skin.angles(0.0, 360.0, most=most)[:-1]
        levels = skin.heights(skin.stations[0][0] if low is None else low, skin.stations[-1][0] if high is None else high)
        return self.loft([[skin.at(a, z) for a in around] for z in levels], slot, cap, detail)

    def loft(self, rows, slot, cap=(False, False), detail=1.0):
        """A closed surface through rows of points, each row counter-clockwise seen from the next. It may turn back
        inwards, for a lip."""
        rows = [[self.bm.verts.new(p) for p in row] for row in rows]
        faces = self._sheet(rows, True)
        if cap[0]:
            faces.append(self.bm.faces.new(rows[0][::-1]))
        if cap[1]:
            faces.append(self.bm.faces.new(rows[-1]))
        return self._finish(faces, slot, detail)

    # -- turned and drawn parts -------------------------------------------------------------------------------

    def turned(self, profile, slot, sides=20, matrix=None, detail=1.0, island=None):
        """A part from a lathe: (radius, z) points from the bottom to the top, the outside to the right of the way up.
        A radius of 0 closes an end."""
        matrix = matrix or Matrix()
        rows = []
        for radius, z in profile:
            if radius < 1e-6:
                rows.append([self.bm.verts.new(matrix @ Vector((0, 0, z)))])
            else:
                rows.append([self.bm.verts.new(matrix @ Vector((radius * x, radius * y, z))) for x, y in circle(sides)])
        faces = self._sheet(rows, True, island)
        return self._finish(faces, slot, detail)

    def rod(self, start, end, radius, slot, sides=12, soft=None, detail=1.0):
        """A straight round bar with chamfered ends."""
        start, end = Vector(start), Vector(end)
        length = (end - start).length
        soft = min(0.25 * radius, 0.2 * length) if soft is None else soft
        profile = [(0, 0), (radius - soft, 0), (radius, soft), (radius, length - soft), (radius - soft, length), (0, length)]
        return self.turned(profile, slot, sides, along(start, end - start), detail)

    def cable(self, points, radius, slot, sides=6, steps=3, detail=0.7):
        """A cable or hose on a curve through the points; the ends stay open, so sink them into something."""
        points = [Vector(p) for p in smooth_stations([tuple(p) for p in points], steps)]
        rows, side = [], None
        for k, point in enumerate(points):
            ahead = (points[min(k + 1, len(points) - 1)] - points[max(k - 1, 0)]).normalized()
            side = side or ahead.orthogonal()
            side = (side - ahead * side.dot(ahead)).normalized()
            other = ahead.cross(side)
            rows.append([self.bm.verts.new(point + (side * x + other * y) * radius) for x, y in circle(sides)])
        return self._finish(self._sheet(rows, True), slot, detail)

    def block(self, low, high, slot, soft=0.003, segments=2, matrix=None, shape=None, detail=1.0):
        """A box with rounded edges from corner to corner. shape(co) may move each corner first."""
        low, high = Vector(low), Vector(high)
        known = set(self.bm.faces)
        verts = bmesh.ops.create_cube(self.bm, size=1.0)["verts"]
        for vert in verts:
            vert.co = Vector(((low[i] + high[i]) / 2 + vert.co[i] * (high[i] - low[i])) for i in range(3))
            if shape:
                vert.co = shape(vert.co.copy())
        faces = [f for f in self.bm.faces if f not in known]
        self._finish(faces, slot, detail)
        if soft:
            self._bevel({e for f in faces for e in f.edges}, soft, segments)
        faces = [f for f in self.bm.faces if f not in known]
        if matrix:
            for vert in {v for f in faces for v in f.verts}:
                vert.co = matrix @ vert.co
        return faces

    def bolt(self, place, outward, radius=0.004, slot="Bolt", height=None):
        """A small domed bolt head, a hair sunk in."""
        height = height or 0.45 * radius
        profile = [(radius, -0.4 * radius), (0.80 * radius, height), (0, height)]
        return self.turned(profile, slot, 8, along(Vector(place), Vector(outward)), 0.8, BOLT_ISLAND)

    def bolts(self, skin, places, radius=0.004, lift=0.0, slot="Bolt"):
        for angle, z in places:
            outward = skin.normal(angle, z)
            self.bolt(skin.at(angle, z) + outward * lift, outward, radius, slot)

    # -- cloth ------------------------------------------------------------------------------------------------

    def cloth(self, shape, width, length, columns, rows, slot, thick=0.003, inside=None, hem=None, detail=1.0):
        """A sheet hanging from its top edge. shape(u, v) gives the point at u (0 to 1 across, counter-clockwise seen
        from above, so its outside faces outwards) and v (0 the top, 1 the bottom). width and length are its size in
        metres, for the seams and the weave. hem(u) may end it early for a frayed or torn edge."""
        def place(u, v):
            return Vector(shape(u, v * (hem(u) if hem else 1.0)))
        layers = [[], []]
        step = 1e-3
        for j in range(rows + 1):
            for layer in layers:
                layer.append([])
            for i in range(columns + 1):
                u, v = i / columns, j / rows
                across = place(min(u + step, 1), v) - place(max(u - step, 0), v)
                down = place(u, min(v + step, 1)) - place(u, max(v - step, 0))
                outward = down.cross(across).normalized()
                for layer, offset in zip(layers, (0.0, -thick)):
                    vert = self.bm.verts.new(place(u, v) + outward * offset)
                    vert[self.sheet] = (min(u, 1 - u) * width, min(v, 1 - v) * length, v * length, u * width)
                    layer[-1].append(vert)
        front, back = layers
        faces, behind = self._sheet(front[::-1], False), self._sheet(back, False)
        rim = self._sheet([front[0], back[0]], False) + self._sheet([back[-1], front[-1]], False)
        rim += self._sheet([[r[0] for r in back], [r[0] for r in front]], False)
        rim += self._sheet([[r[-1] for r in front], [r[-1] for r in back]], False)
        self._finish(faces, slot, detail)
        self._finish(rim, slot, detail)
        self._finish(behind, inside or slot, 0.6 * detail)
        return faces

    # -- changing it --------------------------------------------------------------------------------------------

    def _bevel(self, edges, width, segments=1):
        bmesh.ops.bevel(self.bm, geom=list(edges), offset=width, offset_type="OFFSET", segments=segments, profile=0.5,
                        affect="EDGES", clamp_overlap=True, material=-1)

    def paint(self, amount):
        """Sets where the second paint is: where amount(place) is over 0.5. It should fall evenly away from there, below 0
        too, since the texture reads it between the vertices."""
        for vert in self.bm.verts:
            vert[self.second] = amount(vert.co)

    def carve(self, *cutters):
        """Cuts other Parts (closed solids) out of this one; the cut faces keep the cutter's slots."""
        scene = bpy.context.scene
        body = _object("Carve", self.bm, self.slots)
        scene.collection.objects.link(body)
        made = [body]
        for number, cutter in enumerate(cutters):
            obj = _object(f"Cutter{number}", cutter.bm, self.slots)
            scene.collection.objects.link(obj)
            made.append(obj)
            modifier = body.modifiers.new("Cut", "BOOLEAN")
            modifier.operation, modifier.solver, modifier.object = "DIFFERENCE", "EXACT", obj
            modifier.material_mode = "INDEX"
        result = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = bpy.data.meshes.new_from_object(result)
        self.bm.free()
        self.bm = bmesh.new()
        self.bm.from_mesh(mesh)
        self._layers()
        for obj in made:
            data = obj.data
            bpy.data.objects.remove(obj)
            bpy.data.meshes.remove(data)
        bpy.data.meshes.remove(mesh)
        for face in self.bm.faces:
            face.smooth = True
            face[self.island] = 0       # cutting spoils the layout
            if not face[self.detail]:
                face[self.detail] = 1.0
        return self

    def mirrored(self):
        """Turns a left part into a right one."""
        for vert in self.bm.verts:
            vert.co.y = -vert.co.y
        bmesh.ops.reverse_faces(self.bm, faces=self.bm.faces[:])
        return self

    def placed(self, matrix):
        for vert in self.bm.verts:
            vert.co = matrix @ vert.co
        return self


def _object(name, bm, slots):
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    for material in slots.materials:
        mesh.materials.append(material)
    return bpy.data.objects.new(name, mesh)


def along(start, direction):
    """The matrix that takes +Z to `direction`, from `start`."""
    return Matrix.Translation(start) @ Vector(direction).to_track_quat("Z", "Y").to_matrix().to_4x4()


def join(name, parts, slots, collection, angle=50.0):
    """All parts as one triangulated object, softly shaded. The normals are weighted by area, so a flat plate stays
    flat right up to its rounded edge. Keep them on import (Unreal: don't recompute normals)."""
    whole = bmesh.new()
    for part in parts:
        mesh = bpy.data.meshes.new("Part")
        part.bm.to_mesh(mesh)
        part.bm.free()
        whole.from_mesh(mesh)
        bpy.data.meshes.remove(mesh)
    bmesh.ops.remove_doubles(whole, verts=whole.verts[:], dist=1e-5)
    bmesh.ops.triangulate(whole, faces=whole.faces[:], quad_method="SHORT_EDGE", ngon_method="BEAUTY")
    bmesh.ops.dissolve_degenerate(whole, edges=whole.edges[:], dist=2e-5)
    bmesh.ops.triangulate(whole, faces=[f for f in whole.faces if len(f.verts) > 3])
    limit = math.radians(angle)
    for edge in whole.edges:
        edge.smooth = len(edge.link_faces) == 2 and edge.calc_face_angle(math.pi) < limit
    obj = _object(name, whole, slots)
    whole.free()
    collection.objects.link(obj)
    weighted = obj.modifiers.new("Normals", "WEIGHTED_NORMAL")
    weighted.keep_sharp = True
    weighted.weight = 60
    with bpy.context.temp_override(object=obj, active_object=obj, selected_objects=[obj]):
        bpy.ops.object.modifier_apply(modifier=weighted.name)
    return obj
