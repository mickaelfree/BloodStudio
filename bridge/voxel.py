# SPDX-License-Identifier: GPL-3.0-only
"""Convert closed Sculta OBJ solids into disjoint boxes in OBJ (Z-up) space.

A resolution of N samples the longest side of EACH object in N cells. The
shorter axes use rounded proportional counts. No external OBJ files are read.
"""

from math import ceil, isclose, isfinite
from pathlib import Path

Vec = tuple[float, float, float]
Box = tuple[str, Vec, Vec]
_MAX_BYTES = 16 * 1024 * 1024
_MAX_LINE = 128 * 1024
_MAX_VERTS = 160_000
_MAX_REFS = 540_000
_MAX_CELLS = 6_000_000
_MAX_SCAN_WORK = 5_000_000


def _objects(path):
    vertices, faces = [], []
    name = "result"
    consumed = refs = 0
    with Path(path).open("rb") as src:
        while raw := src.readline(_MAX_LINE + 1):
            consumed += len(raw)
            if consumed > _MAX_BYTES or len(raw) > _MAX_LINE:
                raise ValueError("OBJ trop volumineux (16 Mio, 128 Kio par ligne)")
            fields = raw.partition(b"#")[0].split(None, 1)
            if not fields:
                continue
            tag = fields[0]
            tail = fields[1].strip() if len(fields) == 2 else b""
            if tag == b"o":
                if faces:
                    yield name, faces
                    faces = []
                if not 0 < len(tail) <= 1024:
                    raise ValueError("Nom OBJ vide ou trop long")
                name = tail.decode("utf-8")
            elif tag == b"v":
                xyz = tail.split()
                if len(vertices) >= _MAX_VERTS or len(xyz) != 3 or any(len(c) > 64 for c in xyz):
                    raise ValueError("Sommet OBJ invalide ou trop de sommets")
                v = tuple(map(float, xyz))
                if not all(isfinite(x) and abs(x) <= 1_000_000 for x in v):
                    raise ValueError("Coordonnée OBJ non finie ou hors limites")
                vertices.append(v)
            elif tag == b"f":
                corners = tail.split()
                refs += len(corners)
                if refs > _MAX_REFS or not 3 <= len(corners) <= 16_384:
                    raise ValueError("Face OBJ invalide ou trop de références")
                face = []
                for item in corners:
                    key = item.partition(b"/")[0]
                    if len(key) > 12:
                        raise ValueError("Indice OBJ trop long")
                    i = int(key)
                    if i == 0 or abs(i) > len(vertices):
                        raise ValueError("Indice OBJ hors limites")
                    face.append(vertices[i - 1 if i > 0 else i])
                faces.append(face)
        if faces:
            yield name, faces


def _bounds(name, faces):
    # Every geometric edge must occur in pairs. Weld equal positions so that
    # OBJ exporters may duplicate vertices at material or normal boundaries.
    unmatched = set()
    lo = [float("inf")] * 3
    hi = [-float("inf")] * 3
    for face in faces:
        prev = face[-1]
        for p in face:
            if prev != p:
                edge = (prev, p) if prev < p else (p, prev)
                if edge in unmatched:
                    unmatched.remove(edge)
                else:
                    unmatched.add(edge)
            prev = p
            for i, x in enumerate(p):
                lo[i] = min(lo[i], x)
                hi[i] = max(hi[i], x)
    if unmatched:
        raise ValueError(f"{name} : le maillage OBJ est ouvert")
    size = tuple(b - a for a, b in zip(lo, hi))
    if min(size) < 1e-12:
        raise ValueError(f"{name} : objet sans volume ou trop petit")
    return lo, hi, size


def _exact_box(faces, lo, hi, size):
    # Merely inspecting the eight corners misidentifies a cut corner or a
    # tetrahedron. Require coverage of all six planes, including split faces.
    coverage = [0.0] * 6
    for face in faces:
        for i in range(3):
            c = face[0][i]
            if c in (lo[i], hi[i]) and all(p[i] == c for p in face):
                break
        else:
            return False
        j, k = (i + 1) % 3, (i + 2) % 3
        area2 = 0.0
        prev = face[-1]
        for p in face:
            area2 += (prev[j] - lo[j]) * (p[k] - lo[k]) - (p[j] - lo[j]) * (prev[k] - lo[k])
            prev = p
        coverage[2 * i + (c == hi[i])] += abs(area2) / (2 * size[j] * size[k])
    return all(isclose(v, 1.0, rel_tol=1e-8) for v in coverage)


def _first(x):
    # Half-open intervals [left, right) include centres at the left boundary.
    # Snap tiny interpolation errors on shared edges to the same grid index.
    return ceil(x - 0.5 - 1e-10)


def _edge(p, q, y):
    t = (y - p[1]) / (q[1] - p[1])
    return p[0] + t * (q[0] - p[0]), p[2] + t * (q[2] - p[2])


def _fill(name, faces, lo, step, counts, budget):
    nx, ny, nz = counts
    columns = [[0] * nx for _ in range(ny)]
    # One bit per Z centre plus an extra bit above the object. Each triangle
    # intersection flips all centres above it. Front/back pairs therefore fill
    # solids, preserve cavities, and cancel overlaps of a concave polygon fan.
    full = (1 << (nz + 1)) - 1
    for face in faces:
        points = [tuple((p[i] - lo[i]) / step[i] for i in range(3)) for p in face]
        for n in range(2, len(points)):
            a, b, c = sorted((points[0], points[n - 1], points[n]), key=lambda v: v[1])
            start, end = max(0, _first(a[1])), min(ny, _first(c[1]))
            budget -= end - start
            if budget < 0:
                raise ValueError("Budget de calcul des faces OBJ dépassé")
            for j in range(start, end):
                y = j + 0.5
                left, z0 = _edge(a, c, y)
                right, z1 = _edge(a, b, y) if j < _first(b[1]) else _edge(b, c, y)
                if left > right:
                    left, right, z0, z1 = right, left, z1, z0
                x0, x1 = max(0, _first(left)), min(nx, _first(right))
                if x0 >= x1:
                    continue
                budget -= x1 - x0
                if budget < 0:
                    raise ValueError("Budget de calcul des intersections OBJ dépassé")
                dz = (z1 - z0) / (right - left)
                for i in range(x0, x1):
                    cut = min(nz, max(0, _first(z0 + (i + 0.5 - left) * dz)))
                    columns[j][i] ^= full ^ ((1 << cut) - 1)
    if any(v >> nz for row in columns for v in row):
        raise ValueError(f"{name} : intersections OBJ impaires, maillage incohérent")
    return columns, budget


def _merged(columns):
    """Grow a maximal Z run along X and then Y. Consume each cell once."""
    ny, nx = len(columns), len(columns[0])
    for y, row in enumerate(columns):
        for x in range(nx):
            while row[x]:
                bits = row[x]
                z = (bits & -bits).bit_length() - 1
                shifted = bits >> z
                length = (shifted ^ (shifted + 1)).bit_length() - 1
                mask = ((1 << length) - 1) << z
                end = x + 1
                while end < nx and row[end] & mask == mask:
                    end += 1
                top = y
                while top < ny and all(columns[top][i] & mask == mask for i in range(x, end)):
                    for i in range(x, end):
                        columns[top][i] ^= mask
                    top += 1
                yield (x, y, z), (end - x, top - y, length)


def boxes(path, resolution=14, max_parts=1300) -> tuple[list[Box], set[str]]:
    """Return (name, centre, size) boxes and the names of sampled objects.

    Names and units are unchanged. Invalid geometry, excessive work or a part
    limit breach raise ValueError rather than exporting a truncated scene.
    """
    if type(resolution) is not int or not 1 <= resolution <= 64:
        raise ValueError("La résolution doit être un entier de 1 à 64")
    if type(max_parts) is not int or not 1 <= max_parts <= 10_000:
        raise ValueError("La limite de pièces doit être un entier de 1 à 10 000")
    out, approx = [], set()
    cells, budget = _MAX_CELLS, _MAX_SCAN_WORK
    for name, faces in _objects(path):
        lo, hi, size = _bounds(name, faces)
        if len(out) >= max_parts:
            raise ValueError(f"Limite de {max_parts} pièces dépassée")
        if _exact_box(faces, lo, hi, size):
            out.append((name, tuple((a + b) / 2 for a, b in zip(lo, hi)), size))
            continue
        approx.add(name)
        longest = max(size)
        counts = tuple(max(1, round(resolution * v / longest)) for v in size)
        cells -= counts[0] * counts[1] * counts[2]
        if cells < 0:
            raise ValueError("Budget de voxels dépassé, réduire la résolution")
        step = tuple(v / n for v, n in zip(size, counts))
        columns, budget = _fill(name, faces, lo, step, counts, budget)
        before = len(out)
        for start, span in _merged(columns):
            if len(out) >= max_parts:
                raise ValueError(f"Limite de {max_parts} pièces dépassée, réduire la résolution")
            dims = tuple(n * s for n, s in zip(span, step))
            centre = tuple(a + i * s + d / 2 for a, i, s, d in zip(lo, start, step, dims))
            out.append((name, centre, dims))
        if before == len(out):
            raise ValueError(f"{name} : aucun voxel plein, augmenter la résolution")
    if not out:
        raise ValueError("Aucune face OBJ")
    return out, approx
