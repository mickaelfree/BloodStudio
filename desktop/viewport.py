# SPDX-License-Identifier: GPL-3.0-only
"""Isometric, Y-up projection and hit testing of the Blood scene export."""
import math
import cairo

COS = math.sqrt(3) / 2


def ink(ctx, code, alpha=1):
    ctx.set_source_rgba(*(int(code[k:k + 2], 16) / 255 for k in (0, 2, 4)), alpha)


def text(ctx, x, y, value, size=12, color="abc3cf", bold=False):
    ctx.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, int(bold))
    ctx.set_font_size(size)
    ctx.move_to(x, y)
    ink(ctx, color)
    ctx.show_text(value[:120].replace("\0", "?"))


def line(ctx, points, color, width=1, opacity=1):
    ctx.move_to(*points[0])
    for point in points[1:]:
        ctx.line_to(*point)
    ink(ctx, color, opacity)
    ctx.set_line_width(width)
    ctx.stroke()


def inside(x, y, poly):
    # All projected box faces are convex.
    signs = []
    for (a, b), (c, d) in zip(poly, poly[1:] + poly[:1]):
        signs.append((c - a) * (y - b) - (d - b) * (x - a))
    return min(signs) < 0 and max(signs) <= 0 or max(signs) > 0 and min(signs) >= 0


def projection(x, y, z):
    return COS * (x - z), (x + z) / 2 - y


def offset(point, delta):
    return tuple(x + y for x, y in zip(point, delta))


class View:
    def __init__(self):
        self.reset()

    def reset(self):
        self.center = None
        self.span = (12, 9)
        self.pan = (0, 0)
        self.zoom = 1.0
        self.scale = 20.0
        self.targets = []
        self.anchor = (0, 0, 0)

    def fit(self, parts):
        self.reset()
        if not parts:
            self.center = (0, 0)
            return
        self.anchor = next(iter(parts.values())).position
        bounds = []
        for part in parts.values():
            x, y = self.project(part.position)
            dx, dy, dz = part.size
            w, h = (dx + dz) * COS / 2, (dx + dz) / 4 + dy / 2
            bounds.append((x - w, x + w, y - h, y + h))
        l, r, t, b = [op(items) for op, items in zip((min, max, min, max), zip(*bounds))]
        self.center = ((l + r) / 2, (t + b) / 2)
        self.span = (max(6, r - l), max(5, b - t))

    def project(self, pos):
        return projection(*(a - b for a, b in zip(pos, self.anchor)))

    def pick(self, x, y):
        for key, faces in reversed(self.targets):
            if any(inside(x, y, poly) for poly in faces):
                return key
        return None

    def delta(self, dx, dy, vertical, step):
        if vertical:
            values = 0, -dy / self.scale, 0
        else:
            values = (dy + dx / (2 * COS)) / self.scale, 0, (dy - dx / (2 * COS)) / self.scale
        return tuple(round(v / step) * step for v in values)

    def draw(self, cr, w, h, doc, shift=(0, 0, 0)):
        cr.set_line_join(cairo.LINE_JOIN_ROUND)
        grad = cairo.LinearGradient(0, 0, w * .35, h)
        grad.add_color_stop_rgb(0, .074, .131, .184)
        grad.add_color_stop_rgb(1, .039, .077, .118)
        cr.set_source(grad)
        cr.paint()
        self.targets = []
        if doc.readonly:
            self.report(cr, w, h, doc.report)
            return
        if self.center is None:
            self.fit(doc.parts)
        scale = max(1e-40, min(max(1, w - 105) / self.span[0], max(1, h - 132) / self.span[1])) * self.zoom
        self.scale = scale
        spacing = scale * 2 ** math.ceil(math.log2(18 / scale))
        for sign in (-1, 1):
            start = (w / 2 + self.pan[0]) - sign * (h / 2 + self.pan[1]) * 2 * COS
            pitch = 2 * COS * spacing
            for i in range(-int(h * 2 / pitch) - 2, int((w + 2 * h) / pitch) + 2):
                at = start % pitch + i * pitch
                line(cr, [(at, 0), (at + sign * h * 2 * COS, h)], "789ebb", .8, .13)
        if not doc.parts:
            text(cr, max(20, w / 2 - 105), h / 2 - 7, "Votre scène est vide", 20, "dceef4", True)
            text(cr, max(20, w / 2 - 105), h / 2 + 22, "Ajoutez un bloc pour commencer.", 13)
            return

        def depth(part):
            pos = offset(part.position, shift) if part.id == doc.selected else part.position
            return sum(p - a - s / 2 for p, a, s in zip(pos, self.anchor, part.size))

        for part in sorted(doc.parts.values(), key=depth):
            active = part.id == doc.selected
            pos = offset(part.position, shift) if active else part.position
            u, v = self.project(pos)
            x = w / 2 + self.pan[0] + (u - self.center[0]) * scale
            y = h / 2 + self.pan[1] + (v - self.center[1]) * scale
            dx, dy, dz = (n * scale / 2 for n in part.size)
            if (abs(x) > w + dx + dz or abs(y) > h + dy + dx + dz):
                continue
            def corner(a, b, side=-1):
                return x + (a * dx - b * dz) * COS, y + side * dy + (a * dx + b * dz) / 2
            l, f, r, back = corner(-1, 1), corner(1, 1), corner(1, -1), corner(-1, -1)
            lb, fb, rb = corner(-1, 1, 1), corner(1, 1, 1), corner(1, -1, 1)
            faces = [(l, f, fb, lb), (f, r, rb, fb), (l, back, r, f)]
            self.targets.append((part.id, faces))
            colors = ("ec735f", "b94747", "ffb195") if active else ("529a9e", "316672", "b0e1dc")
            for face, color in zip(faces, colors):
                cr.move_to(*face[0])
                for p in face[1:]:
                    cr.line_to(*p)
                cr.close_path()
                ink(cr, color)
                cr.fill_preserve()
                ink(cr, "ffe0b9" if active else "1a3e4e")
                cr.set_line_width(1.7 if active else 1.0)
                cr.stroke()

        ox, oy = 49, h - 50
        for dx, dy, axis, color in [(26, 15, "X", "ff937e"), (0, -30, "Y", "94edb1"), (-26, 15, "Z", "90bfff")]:
            line(cr, [(ox, oy), (ox + dx, oy + dy)], color, 2)
            text(cr, ox + dx * 1.35 - 4, oy + dy * 1.35 + 4, axis, 11, color, True)
        text(cr, w - 89, h - 23, f"{self.zoom:.0%}", 12)
        if doc.active:
            text(cr, 20, 29, f"#{doc.active.id}   {doc.active.name[:36]}", 13, "ffb195", True)

    def report(self, cr, w, h, report):
        items = report_items(report)
        x = max(25, min(70, w * .1))
        text(cr, x, 55, "LECTURE SEULE", 12, "ffb195", True)
        text(cr, x, 97, f"{report['instances']:,} instances".replace(",", " "), 27, "ecf2f8", True)
        text(cr, x, 127, f"{len(items)} classes   ·   Répartition des instances", 13)
        for i, (name, count) in enumerate(items[:max(0, (h - 160) // 43)]):
            y = 172 + i * 43
            text(cr, x, y, name[:max(10, int((w - 2*x - 90) / 8))], 13, "d3e2ed", True)
            text(cr, w - x - 68, y, str(count), 13, "a9e3dd")
            cr.rectangle(x, y + 9, w - 2 * x, 6)
            ink(cr, "203546")
            cr.fill()
            cr.rectangle(x, y + 9, (w - 2 * x) * count / max(1, items[0][1]), 6)
            ink(cr, "75c9bf")
            cr.fill()


def report_items(report):
    if "types" in report:
        rows = [(t["name"], t["instances"]) for t in report["types"]]
    else:
        rows = report["classes"].items()
    return sorted(rows, key=lambda row: (-row[1], row[0]))
