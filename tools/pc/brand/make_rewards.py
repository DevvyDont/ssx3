#!/usr/bin/env python3
"""Round ACART (ACHIEVEMENTS.md (private notes) 1, 6): the achievements' art, original, beside make_ranks.py's.

One source for the game and the website, as there: every picture is a list of flat shapes drawn here, and written twice:
  - the website's SVGs under web/src/Ssx3Web/wwwroot/art/ (each listed in web/ART.md: --art-list prints the lines):
      signs/<green|blue|black|double>.svg, marks/<id>.svg, frames/<id>.svg, crest.svg;
      banners/<id>.svg (the picture, 8 to 1, its motif at the right end) and banners/<id>-stripe.svg (the profile's
      stripe: one repeat, 24 to 1);
      nameplates/<id>.svg and cards/<id>.svg: a border in nine slices, for CSS border-image
      (nameplates: `border-image: url(..) 40 round`, cards: `.. 72 round`);
  - the game's sprites: rasterized here, packed into one RGBA page, stored as a base64 PNG inside pc/ui/uirewards.inc
    (pc/ui/uirewards.cpp puts it in the atlas from row 2816 on and draws with it).
No game art, no Electronic Arts art, no fonts. Deterministic. Python's standard library only.

    python3 -I tools/pc/brand/make_rewards.py [--sheet OUT.png] [--art-list] [--only WORD]

--only WORD draws the pictures whose id has WORD onto --sheet and writes nothing else (while drawing).
"""
import base64
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_ranks as R                                                      # noqa: E402
from make_ranks import Shape, abgr, circle, fill, hexagon, lerp, peak, rgb, ring, star       # noqa: E402

INC = os.path.join(R.FORK, "pc", "ui", "uirewards.inc")
INK = "#08161F"                         # the dark line round what must read on snow
SLOTS = ("#46A0FF", "#50E010", "#FF9600", "#EB6EC8", "#F5E63C", "#00D7D7")      # the hub's six slot colours


# ---- drawing in a picture's own units ------------------------------------------------------------------------------

def c(h, a=1.0):
    return rgb(h, a) if isinstance(h, str) else h


def P(pts, colour, a=1.0):
    return fill(pts, c(colour, a))


def box(x, y, w, h, colour, a=1.0):
    return P([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], colour, a)


def gbox(x, y, w, h, top, bottom):
    return fill([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], ("lin", x, y, c(top), x, y + h, c(bottom)))


def slab(x, y, w, h, lean, colour, a=1.0):
    """A box whose top is moved right by lean."""
    return P([(x + lean, y), (x + w + lean, y), (x + w, y + h), (x, y + h)], colour, a)


def turn(pts, cx, cy, deg):
    s, k = math.sin(math.radians(deg)), math.cos(math.radians(deg))
    return [(cx + (x - cx) * k - (y - cy) * s, cy + (x - cx) * s + (y - cy) * k) for x, y in pts]


def line(pts, width, colour, a=1.0, closed=False, caps=True):
    """A thick line: a box a piece, a disc at each joint."""
    out, r = [], width / 2.0
    pts = list(pts) + ([pts[0]] if closed else [])
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        d = math.hypot(x1 - x0, y1 - y0) or 1.0
        nx, ny = -(y1 - y0) / d * r, (x1 - x0) / d * r
        out.append(P([(x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny), (x0 - nx, y0 - ny)], colour, a))
    if width > 1.5:
        for x, y in (pts if caps else pts[1:-1]):
            out.append(P(circle(x, y, r, 14), colour, a))
    return out


def arcband(cx, cy, r0, r1, a0, a1, colour, a=1.0, n=14):
    t = [math.radians(a0 + (a1 - a0) * i / n) for i in range(n + 1)]
    return P([(cx + r1 * math.cos(v), cy + r1 * math.sin(v)) for v in t]
             + [(cx + r0 * math.cos(v), cy + r0 * math.sin(v)) for v in reversed(t)], colour, a)


def diamond(cx, cy, rx, ry):
    return [(cx, cy - ry), (cx + rx, cy), (cx, cy + ry), (cx - rx, cy)]


def cut(size, inset, chamfer):
    """The square of `size` inset and its corners cut."""
    a, b, k = inset, size - inset, chamfer
    return [(a + k, a), (b - k, a), (b, a + k), (b, b - k), (b - k, b), (a + k, b), (a, b - k), (a, a + k)]


def rounded(size, inset, r, n=8):
    a, b = inset, size - inset
    out = []
    for cx, cy, s in ((b - r, a + r, -90), (b - r, b - r, 0), (a + r, b - r, 90), (a + r, a + r, 180)):
        out += [(cx + r * math.cos(math.radians(s + 90 * i / n)), cy + r * math.sin(math.radians(s + 90 * i / n)))
                for i in range(n + 1)]
    return out


def rrect(x, y, w, h, r, n=5):
    out = []
    for cx, cy, s in ((x + w - r, y + r, -90), (x + w - r, y + h - r, 0), (x + r, y + h - r, 90), (x + r, y + r, 180)):
        out += [(cx + r * math.cos(math.radians(s + 90 * i / n)), cy + r * math.sin(math.radians(s + 90 * i / n)))
                for i in range(n + 1)]
    return out


def pine(x, base, h, colour, snow=None):
    """A pine of three tiers."""
    out = []
    for k, (w, y0, y1) in enumerate(((0.26, 0.0, 0.42), (0.36, 0.24, 0.70), (0.46, 0.48, 0.94))):
        top, bot = base - h + h * y0, base - h + h * y1
        out.append(P([(x, top), (x + w * h, bot), (x - w * h, bot)], colour))
        if snow:
            out.append(P([(x, top), (x + w * h * 0.42, top + (bot - top) * 0.42), (x, top + (bot - top) * 0.3),
                          (x - w * h * 0.42, top + (bot - top) * 0.42)], snow))
    out.append(box(x - 0.05 * h, base - 0.06 * h, 0.1 * h, 0.06 * h, colour))
    return out


def snowpeak(ax, ay, l, r, base, lit, shade, cap=0.36, white="#FFFFFF", dim="#C4DCF0"):
    """A peak of two faces with a jagged snow cap."""
    mid = ax + 0.10 * (r - l)
    out = [P([(ax, ay), (l, base), (mid, base)], lit), P([(ax, ay), (mid, base), (r, base)], shade)]
    at = lambda x, t: (ax + (x - ax) * t, ay + (base - ay) * t)
    L, M, Q = at(l, cap), at(mid, cap * 1.25), at(r, cap)
    out.append(P([(ax, ay), L, lerp(L, at(mid, cap), 0.35)[:1] + (lerp(L, M, 0.35)[1] - cap * 0.25 * (base - ay),),
                  lerp(L, at(mid, cap), 0.62)[:1] + (M[1],), at(mid, cap * 0.92)], white))
    out.append(P([(ax, ay), at(mid, cap * 0.92), lerp(at(mid, cap), Q, 0.4)[:1] + (M[1],),
                  lerp(at(mid, cap), Q, 0.66)[:1] + (M[1] - cap * 0.5 * (base - ay),), Q], dim))
    return out


def flake(cx, cy, r, colour, width, a=1.0, rot=0.0, arms=True):
    out = []
    for i in range(6):
        t = math.radians(60 * i + rot)
        dx, dy = math.cos(t), math.sin(t)
        out += line([(cx, cy), (cx + r * dx, cy + r * dy)], width, colour, a, caps=False)
        for q, k in (((0.52, 0.34), (0.78, 0.22)) if arms else ()):
            for s in (-1, 1):
                u = t + s * math.radians(55)
                bx, by = cx + q * r * dx, cy + q * r * dy
                out += line([(bx, by), (bx + k * r * math.cos(u), by + k * r * math.sin(u))], width * 0.85, colour, a,
                            caps=False)
    out.append(P(hexagon(cx, cy, width * 1.5, True), colour, a))
    return out


# ---- the trail signs (64 x 64) ---------------------------------------------------------------------------------------

def sign(k):
    """A dark line, a white edge, the sign's colour with a lighter upper half: it reads on snow and on the dark pages."""
    if k in ("green", "blue"):
        col, hi = {"green": ("#1E9A3C", "#35B956"), "blue": ("#1C5FD0", "#3C7FF0")}[k]
        f = (lambda r: circle(32, 32, r)) if k == "green" else (lambda r: [(32 - r, 32 - r), (32 + r, 32 - r),
                                                                          (32 + r, 32 + r), (32 - r, 32 + r)])
        q = 1.0 if k == "green" else 0.87
        out = [P(f(31 * q), INK), P(f(29 * q), "#FFFFFF"), P(f(23.5 * q), col)]
        if k == "green":
            out.append(arcband(32, 32, 0, 23.5, 180, 360, hi, n=30))
        else:
            out.append(P([(32 - 20.4, 32 - 20.4), (32 + 20.4, 32 - 20.4), (32 - 20.4, 32 + 20.4)], hi))
        return out
    out = []
    spots = [(32, 31, 31)] if k == "black" else [(16.6, 16.2, 29), (47.4, 16.2, 29)]
    for cx, rx, ry in spots:
        e = 2.0 if k == "black" else 1.5
        w = 6.4 if k == "black" else 5.0
        q = ry / rx
        out += [P(diamond(cx, 32, rx, ry), INK), P(diamond(cx, 32, rx - e, ry - e * q), "#FFFFFF"),
                P(diamond(cx, 32, rx - e - w, ry - (e + w) * q), "#10161E")]
        ix, iy = rx - e - w, ry - (e + w) * q
        out.append(P([(cx, 32 - iy), (cx, 32), (cx - ix, 32)], "#3A4654"))
    return out


# ---- the name marks (64 x 64; read at 16) ----------------------------------------------------------------------------

def mark(k):
    out = []
    if k == "lightning":
        b = [(39, 3), (10, 36), (28, 36), (21, 61), (54, 24), (35, 24), (46, 3)]
        out += line(b, 7, INK, closed=True)
        out += [P(b, "#FFC928"), P([(39, 3), (10, 36), (19, 36), (46, 3)], "#FFF0A0")]
    elif k == "paw-print":
        toes = ((11.5, 29, 6.8, 9, -24), (24.5, 15.5, 7, 10, -8), (39.5, 15.5, 7, 10, 8), (52.5, 29, 6.8, 9, 24))
        pad = [(32, 30), (41, 33), (48, 42), (51, 51), (47, 58.5), (39, 58), (32, 55.5), (25, 58), (17, 58.5), (13, 51),
               (16, 42), (23, 33)]
        ell = lambda x, y, a, b, r: turn([(x + a * math.cos(t * math.pi / 12), y + b * math.sin(t * math.pi / 12))
                                          for t in range(24)], x, y, r)
        out += line(pad, 5.5, INK, closed=True)
        out += [P(ell(x, y, a + 2.8, b + 2.8, r), INK) for x, y, a, b, r in toes]
        out.append(fill(pad, ("lin", 0, 30, c("#F4FCFF"), 0, 59, c("#7FD4FF"))))
        for x, y, a, b, r in toes:
            out.append(P(ell(x, y, a, b, r), "#F4FCFF"))
            out.append(P(turn([(x - 3, y - b + 3), (x, y - b - 3.5), (x + 3, y - b + 3)], x, y, r), "#FF6A22"))
    elif k == "two-up":
        for x, col, hi in ((43, "#FF7A2A", "#FFB070"), (21, "#B8F03C", "#E6FFA8")):
            body = [(x - 15, 50), (x - 13, 36), (x - 7, 30), (x + 7, 30), (x + 13, 36), (x + 15, 50)]
            out += line(body, 6, INK, closed=True) + [P(circle(x, 17, 13), INK), P(circle(x, 17, 10), col),
                                                      P(body, col)]
            out += [arcband(x, 17, 0, 10, 180, 290, hi), P([(x - 15, 50), (x - 13, 36), (x - 7, 30), (x - 4, 30),
                                                           (x - 7, 50)], hi)]
        out += line([(5, 52), (11, 58), (53, 58), (59, 52)], 8.5, INK)      # one board for both
        out += line([(5, 52), (11, 58), (53, 58), (59, 52)], 4.2, "#F4FCFF")
    elif k == "signature":                 # a pen's nib and its stroke
        nib = [(58, 6), (61, 21), (45, 41), (25, 46), (22, 43), (28, 23), (44, 5)]
        swash = [(5, 49), (13, 41), (17, 44), (14, 54), (20, 57), (29, 51), (33, 53), (36, 57), (58, 54)]
        out += line(swash, 9.5, INK) + line(nib, 6, INK, closed=True)
        out += line(swash, 4.4, "#F4FCFF")
        out += [P(nib, "#FFB62E"), P([(58, 6), (44, 5), (28, 23), (22, 43)], "#FFE9A0")]
        out += line([(23.5, 44.5), (40, 26)], 2.6, INK) + [P(circle(41.5, 24.5, 4.2, 16), INK)]
        out.append(P([(44, 5), (58, 6), (61, 21), (56, 27), (38, 11)], "#FF6A22"))
    return out


# ---- the level frames (unit square, as make_ranks.py's) --------------------------------------------------------------

FRAMES = [                              # id, name, face (top, bottom), the line without the art
    ("four-corners", "Four Corners", ("#20364E", "#0E1C2C"), "#F5C83C"),
    ("compass", "Compass", ("#123A44", "#081E26"), "#E8B45C"),
    ("everest", "Everest", ("#1A3A6A", "#0A1A38"), "#DCEEFF"),
    ("last-chair", "Last Chair", ("#1E1440", "#0C0820"), "#FFE08A"),
]
PRISM = ("#FF5A5A", "#FF9A3C", "#FFE04A", "#6EE86A", "#3CD8E8", "#5A8CFF", "#A06CFF", "#FF6CC8")


def frame(fid):
    cx, cy, r = 0.5, 0.5, R.FRAME_R
    face = [f[2] for f in FRAMES if f[0] == fid][0]
    top, bot = cy - r * math.sqrt(3) / 2, cy + r * math.sqrt(3) / 2
    hx = lambda q: hexagon(cx, cy, r * q, True)
    plate = fill(hx(0.8), ("lin", 0, top, c(face[0]), 0, bot, c(face[1])))
    edge = P(hx(1.05), "#04141E", 0.75)
    out = []
    if fid == "four-corners":               # a steel rim, a gold bracket with a stone on each of the four corners
        out += [edge, ring(hx(1.0), hx(0.8), ("lin", 0, top, c("#8FA6BC"), 0, bot, c("#4A5E74"))), plate,
                ring(hx(0.8), hx(0.765), c("#A8C0D6"))]
        v, w = hx(1.07), hx(0.74)
        for i, stone in ((1, "#FF5A4A"), (2, "#3CD86A"), (4, "#3C9CFF"), (5, "#C07CFF")):
            a, b = (i - 1) % 6, (i + 1) % 6
            out.append(P([v[i], lerp(v[i], v[a], 0.36), lerp(w[i], w[a], 0.30), w[i], lerp(w[i], w[b], 0.30),
                          lerp(v[i], v[b], 0.36)], "#5A3E04"))
            v1, w1 = hx(1.045), hx(0.775)
            out.append(P([v1[i], lerp(v1[i], v1[a], 0.33), lerp(w1[i], w1[a], 0.27), w1[i], lerp(w1[i], w1[b], 0.27),
                          lerp(v1[i], v1[b], 0.33)], "#F5C83C"))
            out.append(P([v1[i], lerp(v1[i], v1[a], 0.33), lerp(w1[i], w1[a], 0.27), w1[i]] if i in (2, 4) else
                         [v1[i], lerp(v1[i], v1[b], 0.33), lerp(w1[i], w1[b], 0.27), w1[i]],
                         "#FFE890" if i > 3 else "#D09A1C"))
            m = lerp(v[i], w[i], 0.42)
            out += [P(diamond(m[0], m[1], 0.05, 0.06), "#3A2804"), P(diamond(m[0], m[1], 0.036, 0.045), stone),
                    P([(m[0], m[1] - 0.045), (m[0], m[1]), (m[0] - 0.036, m[1])], "#FFFFFF", 0.65)]
    elif fid == "compass":                  # a brass ring of degrees, the rose's points through it, north in orange
        for a in range(8):
            big = a % 2 == 0
            t = math.radians(-90 + 45 * a)
            reach = (0.49 if a in (0, 4) else 0.495) if big else 0.425
            wide = 0.085 if big else 0.05
            tip = (cx + reach * math.cos(t), cy + reach * math.sin(t))
            n = (-math.sin(t) * wide, math.cos(t) * wide)
            b = (cx + 0.28 * math.cos(t), cy + 0.28 * math.sin(t))
            lit, dark = ("#FF8A42", "#D8480E") if a == 0 else ("#FFF0CC", "#C89A50")
            k = 1.22
            out.append(P([(cx + (tip[0] - cx) * 1.03, cy + (tip[1] - cy) * 1.03), (b[0] + n[0] * k, b[1] + n[1] * k),
                          (b[0] - n[0] * k, b[1] - n[1] * k)], "#04141E", 0.75))
            out += [P([tip, (b[0] + n[0], b[1] + n[1]), b], dark), P([tip, b, (b[0] - n[0], b[1] - n[1])], lit)]
        out += [P(hx(0.93), "#04141E", 0.9),
                ring(hx(0.90), hx(0.76), ("lin", 0, top, c("#FFDE98"), 0, bot, c("#A8742C"))),
                fill(hx(0.77), ("lin", 0, top, c(face[0]), 0, bot, c(face[1])))]
        o, q = hx(0.885), hx(0.80)
        for i in range(6):
            for k in range(1, 6):
                a, b = lerp(o[i], o[(i + 1) % 6], k / 6), lerp(q[i], q[(i + 1) % 6], k / 6)
                out += line([a, b], 0.011, "#5A3A0C", caps=False)
        out.append(ring(hx(0.77), hx(0.74), c("#5A3A0C")))
    elif fid == "everest":                  # the massif behind the whole top, a string of prayer flags across the foot
        out += [edge, ring(hx(1.0), hx(0.82), ("lin", 0, top, c("#FFFFFF"), 0, bot, c("#6EA4DC"))),
                fill(hx(0.82), ("lin", 0, top, c(face[0]), 0, bot, c(face[1]))), ring(hx(0.82), hx(0.78), c("#3C78B8"))]
        out.append(P([(0.225, 0.262), (0.325, 0.095), (0.395, 0.135), (0.5, -0.02), (0.60, 0.13), (0.68, 0.085), (0.775, 0.262)],
                     "#04141E"))
        out += snowpeak(0.33, 0.118, 0.25, 0.47, 0.245, "#8FB8E0", "#4A78AC", cap=0.45)
        out += snowpeak(0.675, 0.108, 0.53, 0.75, 0.245, "#8FB8E0", "#4A78AC", cap=0.45)
        out += snowpeak(0.5, 0.008, 0.335, 0.665, 0.245, "#A8CCEE", "#5A88BC", cap=0.42)
        sag = lambda u: (0.17 + 0.66 * u, 0.765 + 0.075 * math.sin(math.pi * u))
        out += line([sag(i / 10) for i in range(11)], 0.012, "#04141E", caps=False)
        for i, col in enumerate(("#3C8CFF", "#FFFFFF", "#F0483C", "#3CC85A", "#FFD23C")):
            x, y = sag((i + 0.5) / 5)
            s = 0.054
            out += [P([(x - s - 0.009, y - 0.012), (x + s + 0.009, y - 0.012), (x + s + 0.009, y + 0.115),
                       (x - s - 0.009, y + 0.115)], "#04141E", 0.85),
                    P([(x - s, y), (x + s, y), (x + s, y + 0.105), (x, y + 0.088), (x - s, y + 0.105)], col)]
    elif fid == "last-chair":               # a rim of every colour between two gold lines, the chair on its cable on top
        out += [P(hx(1.115), "#04141E", 0.8), ring(hx(1.09), hx(1.0), ("lin", 0, top, c("#FFF4C8"), 0, bot,
                                                                     c("#C88A1C")))]
        o, q = hx(1.01), hx(0.83)
        n = 0
        for i in range(6):
            for k in range(4):
                a, b = k / 4, (k + 1) / 4
                col = PRISM[(n // 3) % 8]
                pa, pb = lerp(o[i], o[(i + 1) % 6], a), lerp(o[i], o[(i + 1) % 6], b)
                qa, qb = lerp(q[i], q[(i + 1) % 6], a), lerp(q[i], q[(i + 1) % 6], b)
                out += [P([pa, pb, qb, qa], col), P([pa, pb, qa], "#FFFFFF", 0.38 if n % 2 else 0.14)]
                n += 1
        out += [fill(hx(0.83), ("lin", 0, top, c(face[0]), 0, bot, c(face[1]))),
                ring(hx(0.84), hx(0.79), ("lin", 0, top, c("#FFF4C8"), 0, bot, c("#C88A1C")))]
        out += line([(0.10, 0.065), (0.90, 0.015)], 0.034, "#04141E") + line([(0.10, 0.065), (0.90, 0.015)], 0.014,
                                                                            "#FFF4C8")
        out += chair(0.5, 0.04, 0.23, "#FFE08A", "#04141E")
        out += [P(star(0.5, 0.865, 0.105, 0.046), "#04141E"), P(star(0.5, 0.862, 0.08, 0.034), "#FFE27A")]
    return out


def chair(x, y, h, colour, dark, rider=None):
    """A chairlift's chair hanging from (x, y), h high: its hanger spread to the two arms, back rail and bench; `rider`:
    someone on it, a board on their feet."""
    w = h * 0.52
    runs = [([(x, y), (x, y + h * 0.16)], 0.10),
            ([(x - w, y + h * 0.74), (x - w, y + h * 0.42), (x, y + h * 0.16), (x + w, y + h * 0.42), (x + w, y + h * 0.74)], 0.085),
            ([(x - w, y + h * 0.54), (x + w, y + h * 0.54)], 0.075),
            ([(x - w * 1.08, y + h * 0.76), (x + w * 1.08, y + h * 0.76)], 0.15)]
    out, e = [], 0.14
    for p, t in runs:
        out += line(p, (t + e) * h, dark)
    if rider:
        out += line([(x - w, y + h * 1.12), (x + w * 1.05, y + h * 1.03)], (0.10 + e) * h, dark)
        for d in (-0.13, 0.13):
            out += line([(x + d * h, y + h * 0.78), (x + d * h, y + h * 1.06)], (0.10 + e) * h, dark)
    for p, t in runs[:3]:
        out += line(p, t * h, colour)
    if rider:
        body = [(x - 0.19 * h, y + 0.74 * h), (x - 0.16 * h, y + 0.50 * h), (x + 0.16 * h, y + 0.50 * h), (x + 0.19 * h, y + 0.74 * h)]
        out += line(body, 0.10 * h, dark, closed=True) + [P(circle(x, y + 0.40 * h, 0.15 * h, 24), dark), P(body, rider)]
        out += [P(circle(x, y + 0.40 * h, 0.105 * h, 24), rider)]
        for d in (-0.13, 0.13):
            out += line([(x + d * h, y + h * 0.78), (x + d * h, y + h * 1.06)], 0.10 * h, rider)
        out += line([(x - w, y + h * 1.12), (x + w * 1.05, y + h * 1.03)], 0.09 * h, "#3CD8E8")
    return out + line(runs[3][0], runs[3][1] * h, colour)


# ---- the crest (200 x 250) -------------------------------------------------------------------------------------------

def crest():
    """Last Chair: a shield edged in gold and every colour, the last chair going up at night, a ribbon for the date."""
    def shield(q):
        pts = [(100, 8), (182, 32), (182, 128), (158, 176), (100, 214), (42, 176), (18, 128), (18, 32)]
        return [(100 + (x - 100) * q, 108 + (y - 108) * q) for x, y in pts]
    out = [P(shield(1.06), "#04141E", 0.9), fill(shield(1.02), ("lin", 0, 0, c("#FFF4C8"), 0, 214, c("#B87A14")))]
    o, q = shield(0.965), shield(0.85)
    n, cuts = 0, (2, 3, 2, 2, 2, 2, 3, 2)
    for i in range(8):
        for k in range(cuts[i]):
            a, b = k / cuts[i], (k + 1) / cuts[i]
            j = (i + 1) % 8
            pa, pb, qa, qb = lerp(o[i], o[j], a), lerp(o[i], o[j], b), lerp(q[i], q[j], a), lerp(q[i], q[j], b)
            out += [P([pa, pb, qb, qa], PRISM[(n * 8 // 18) % 8]), P([pa, pb, qa], "#FFFFFF", 0.36 if n % 2 else 0.12)]
            n += 1
    out += [fill(shield(0.86), ("lin", 0, 0, c("#FFF4C8"), 0, 214, c("#C88A1C"))),
            fill(shield(0.82), ("lin", 0, 20, c("#1C1650"), 0, 200, c("#4A3C9A")))]
    for x, y, r in ((58, 62, 2.2), (78, 44, 1.8), (150, 92, 2.0), (52, 92, 1.6), (132, 112, 1.5), (70, 112, 1.8)):
        out.append(P(star(x, y, r * 2, r * 0.8, 4), "#FFFFFF"))
    out += [P(circle(138, 58, 13), "#FFF4D0"), P(circle(132, 54, 12), "#211A58")]           # the moon
    inner = shield(0.82)
    # the mountain in the shield's foot: its faces end on the shield's own edge
    L, B, Rr, LL, RR = inner[5], inner[4], inner[3], inner[6], inner[2]
    out += [P([(70, 128), (100, 176), B, L, LL], "#7C8CD8"), P([(138, 122), (100, 176), B, Rr, RR], "#4C58A8")]
    out += [P([(70, 128), (84, 150), (74, 147), (66, 156), (58, 146), (48, 150)], "#FFFFFF"),
            P([(138, 122), (151, 146), (140, 142), (131, 154), (124, 146)], "#E0E8FF")]
    out.append(P([LL, (62, 164), (100, 172), (140, 160), RR, Rr, B, L], "#F4F8FF"))
    out.append(P([(100, 172), (140, 160), RR, Rr, B], "#C4CCF4"))
    for x, b, h in ((52, 170, 26), (66, 176, 20), (150, 170, 28)):
        out += pine(x, b, h, "#1E1A52")
    out += line([(33, 92), (167, 62)], 5.5, "#0C0828", caps=False) + line([(33, 92), (167, 62)], 2.6, "#FFE9A8", caps=False)
    out += chair(100, 77, 62, "#FFD24A", "#0C0828", "#FF7A2A")
    for x, y, r in ((100, 20, 15), (64, 29, 9), (136, 29, 9)):
        out += [P(star(x, y, r + 4, (r + 4) * 0.46), "#04141E"), P(star(x, y, r, r * 0.44), "#FFE27A"),
                P([(x, y - r), (x, y), (x - r * 0.42, y - r * 0.14)], "#FFFFFF")]
    # the ribbon: y 200 to 230 (PcUiArtCrestDate), its ends folded behind
    for s in (-1, 1):
        X = lambda v: 100 + s * v
        out += [P([(X(62), 212), (X(98), 212), (X(88), 227), (X(98), 243), (X(62), 243)], "#04141E"),
                P([(X(62), 215), (X(92), 215), (X(83.5), 227), (X(92), 240), (X(62), 240)], "#C88A1C"),
                P([(X(62), 233), (X(74), 233), (X(62), 242)], "#6A4408")]
    out += [box(24, 197, 152, 38, "#04141E"), gbox(27, 200, 146, 32, "#FFF8E0", "#FFE09A"), box(27, 203, 146, 1.6, "#C88A1C"),
            box(27, 227.4, 146, 1.6, "#C88A1C")]
    return out


# ---- the banners: a motif of 288 x 96 at the right end, its left edge the colour the rest runs on in ----------------

BW, BH = 288, 96
BANNERS = {                             # id: name, the run's colours (left end, at the motif), the line along the foot
    "three-peaks": ("Three Peaks", "#0C2138", "#1B4A7C", "#FF7A2A"),
    "snowfall": ("Snowfall", "#0A1C3C", "#164078", "#9FE6FF"),
    "start-gate": ("Start Gate", "#3A0E16", "#7A1A22", "#FFFFFF"),
    "finish-line": ("Finish Line", "#14181E", "#2C343E", "#FF7A2A"),
    "cloud-line": ("Cloud Line", "#1C1E4E", "#4A4494", "#FFB48A"),
    "untouched": ("Untouched", "#10273E", "#2A5478", "#DCEFFF"),
    "full-house": ("Full House", "#1E1230", "#402458", "#FFD24A"),
    "ten-riders": ("Ten Riders", "#0E2A30", "#1C5058", "#F4FCFF"),
    "split-screen": ("Split Screen", "#3A1040", "#8A2260", "#FFFFFF"),
}


def cloud(x, y, s, colour, a=1.0):
    """A flat-footed cloud."""
    out = [P(circle(x + dx * s, y - dy * s, r * s, 22), colour, a) for dx, dy, r in
           ((-26, 7, 9), (-12, 14, 14), (7, 17, 17), (24, 9, 11))]
    return [P(rrect(x - 36 * s, y - 9 * s, 72 * s, 12 * s, 5.9 * s), colour, a)] + out


def motif(k):
    _, _, base, _ = BANNERS[k]
    out = [box(0, 0, BW, BH, base)]
    if k == "three-peaks":
        out += [slab(96, 0, 300, BH, 40, "#245C96"), slab(176, 0, 300, BH, 40, "#3274B4")]
        out += snowpeak(112, 44, 56, 176, 96, "#4C86BE", "#2A5C92")
        out += snowpeak(238, 30, 176, 304, 96, "#4C86BE", "#2A5C92")
        out += snowpeak(176, 12, 102, 252, 96, "#6CA4DA", "#2F659E")
        out += line([(176, 13), (176, 1)], 2, "#08161F", caps=False) + [P([(177, 1), (194, 5), (177, 10)], "#FF7A2A")]
        out.append(P([(30, 96), (130, 84), (210, 89), (288, 78), (288, 96)], "#C4DCF0"))
    elif k == "snowfall":
        out += [slab(120, 0, 300, BH, 40, "#1E5294"), slab(210, 0, 300, BH, 40, "#2C6CB4")]
        out += flake(236, 42, 50, "#FFFFFF", 5.4, rot=12)
        out += flake(150, 66, 24, "#BFEBFF", 3.2, rot=-8)
        out += flake(98, 24, 15, "#9FD8F6", 2.4, rot=20)
        out += flake(178, 16, 10, "#DDF5FF", 2.0, rot=5, arms=False)
        out += flake(66, 70, 9, "#7FBCE4", 1.8, rot=15, arms=False)
        for x, y, r in ((122, 50, 2.6), (196, 82, 3), (44, 30, 2), (82, 50, 2), (112, 86, 2.2), (160, 36, 2.2), (30, 80, 1.6)):
            out.append(P(diamond(x, y, r, r), "#CDEFFF"))
    elif k == "start-gate":
        out += [slab(110, 0, 300, BH, 40, "#9A242C"), slab(214, 0, 300, BH, 40, "#B8323A")]
        out.append(P([(40, 96), (150, 74), (288, 70), (288, 96)], "#F2F7FC"))
        out.append(P([(150, 74), (288, 70), (288, 96), (196, 96)], "#C6D8E8"))
        for x in (128, 250):                # the posts, then the beam with its lamps
            out += [box(x - 7, 14, 14, 68, INK), box(x - 4.5, 16, 9, 64, "#E8EEF4"), box(x, 16, 4.5, 64, "#A4B4C4")]
        out += [P([(112, 8), (270, 8), (264, 40), (118, 40)], INK), P([(116, 11), (266, 11), (261, 37), (121, 37)], "#F4F8FC")]
        for i in range(6):
            x = 122 + i * 26
            out.append(P([(x, 11), (x + 12, 11), (x + 8, 37), (x - 4 if i else x, 37)], "#D8202C"))
        out += [P(rrect(160, 15, 62, 18, 8), INK)]
        for x, col in ((172, "#FF4A3C"), (191, "#FFC23D"), (210, "#5CF06A")):
            out += [P(circle(x, 24, 6.4, 20), col), P(circle(x - 2, 22, 2, 10), "#FFFFFF", 0.8)]
        out += line([(135, 62), (243, 62)], 5.5, INK) + line([(135, 62), (243, 62)], 2.6, "#FFC23D")    # the wand
    elif k == "finish-line":
        out += [slab(70, 0, 12, BH, 40, "#FF7A2A"), slab(88, 0, 4, BH, 40, "#FF7A2A")]
        n, w, h = 0, 24, 24                 # the flag's squares, darker toward the run, in a slow wave
        for i in range(9):
            for j in range(-1, 5):
                x = 100 + i * w
                wave = lambda u: 7 * math.sin(u / 36.0)
                L, Rr = lambda y, x=x: (x + 40 * (1 - y / 96.0), y), lambda y, x=x: (x + w + 40 * (1 - y / 96.0), y)
                y0, y1 = j * h, (j + 1) * h
                q = [L(y0 + wave(x)), Rr(y0 + wave(x + w)), Rr(y1 + wave(x + w)), L(y1 + wave(x))]
                f = 0.55 + 0.45 * i / 8 if math.sin(x / 36.0) < 0.35 else 0.48 + 0.40 * i / 8
                light = (i + j) % 2
                col = tuple(v * (f if light else 1.0) for v in (c("#FFFFFF") if light else c("#10151B"))[:3]) + (1.0,)
                out.append(P(q, col))
                n += 1
    elif k == "cloud-line":
        out += [slab(90, 0, 300, BH, 40, "#6A56AC"), slab(160, 0, 300, BH, 40, "#9A6CB4"), slab(226, 0, 300, BH, 40, "#D08AA4")]
        out.append(P(circle(238, 30, 20), "#FFD9A0"))
        out += snowpeak(168, 12, 108, 236, 96, "#6E64B4", "#473E88", cap=0.34, dim="#D8D0F4")
        out += cloud(214, 74, 1.25, "#F0DCEE") + cloud(120, 80, 1.15, "#D0C0E8") + cloud(64, 86, 0.8, "#8E80C4")
        out += cloud(276, 84, 1.1, "#FFF2F2") + cloud(166, 92, 1.2, "#FFFFFF")
        out.append(P([(30, 96), (60, 90), (288, 88), (288, 96)], "#FFFFFF"))
    elif k == "untouched":
        out += [slab(130, 0, 300, BH, 40, "#35658E")]
        out += [P(circle(214, 24, 13), "#F4F8E8"), P(circle(208, 21, 11.5), "#35658E")]
        for x, y in ((120, 16), (150, 30), (176, 12), (252, 14), (268, 34), (92, 34)):
            out.append(P(diamond(x, y, 1.9, 2.8), "#DCEFFF"))
        out.append(P([(36, 96), (100, 68), (176, 52), (250, 60), (288, 50), (288, 96)], "#5E90BA"))
        for x, b, h in ((232, 61, 30), (246, 62, 22), (262, 59, 34), (108, 68, 20)):
            out += pine(x, b, h, "#16344E", "#BFDCF2")
        out.append(P([(70, 96), (150, 76), (222, 74), (288, 62), (288, 96)], "#9CC4E4"))
        out.append(P([(130, 96), (200, 84), (288, 76), (288, 96)], "#F2F9FF"))
    elif k == "full-house":                 # a lodge at night, its six windows lit in the six riders' colours
        out += [slab(90, 0, 300, BH, 40, "#56306E")]
        for x, y in ((100, 20), (128, 40), (80, 52), (276, 16), (262, 34), (146, 12)):
            out.append(P(diamond(x, y, 2, 3), "#E6D4F8"))
        out.append(P([(30, 96), (120, 82), (288, 78), (288, 96)], "#D8D0F0"))
        out += pine(112, 88, 36, "#24143A", "#BCA8DC") + pine(282, 86, 44, "#24143A", "#BCA8DC")
        out += [box(222, 6, 14, 22, "#3A1C14"), box(219, 3, 20, 6, "#FFFFFF")]
        out += [P([(138, 42), (258, 42), (258, 88), (138, 88)], "#7A4426"), box(138, 60, 120, 3, "#4A2412")]
        out += [P([(198, 2), (276, 46), (268, 52), (198, 14), (128, 52), (120, 46)], "#FFFFFF"),
                P([(198, 14), (258, 46.5), (138, 46.5)], "#63351C")]
        for i, col in enumerate(SLOTS):
            x, y = 146 + (i % 3) * 38, 45 if i < 3 else 66
            hh = 13 if i < 3 else 16
            out += [box(x, y, 28, hh, "#2A1208"), box(x + 2, y + 2, 24, hh - 4, col), P([(x + 2, y + 2), (x + 15, y + 2),
                    (x + 6, y + hh - 2), (x + 2, y + hh - 2)], "#FFFFFF", 0.45)]
    elif k == "ten-riders":                 # ten boards stood in the snow
        out += [slab(80, 0, 300, BH, 40, "#25646C"), slab(190, 0, 300, BH, 40, "#2F7A80")]
        cols = ("#FF5A4A", "#FF9600", "#F5E63C", "#50E010", "#1CC88A", "#00D7D7", "#46A0FF", "#7A6CFF", "#C06CF0", "#EB6EC8")
        for i, col in enumerate(cols):
            x = 74 + i * 21.4
            h = (64, 72, 60, 76, 68, 74, 62, 78, 66, 72)[i]
            t = (-4, 3, -2, 5, -5, 2, -3, 4, -2, 3)[i]
            b = rrect(x - 7, 92 - h, 14, h + 12, 6.9)
            o = rrect(x - 9, 90 - h, 18, h + 14, 8.9)
            out += [P(turn(o, x, 92, t), INK), P(turn(b, x, 92, t), col)]
            out += [P(turn([(x - 7, 92 - h * 0.66), (x + 7, 92 - h * 0.8), (x + 7, 92 - h * 0.62), (x - 7, 92 - h * 0.48)],
                           x, 92, t), "#FFFFFF", 0.85),
                    P(turn([(x - 7, 92 - h * 0.34), (x + 7, 92 - h * 0.48), (x + 7, 92 - h * 0.42), (x - 7, 92 - h * 0.28)],
                           x, 92, t), INK, 0.7)]
        out.append(P([(30, 96), (74, 84), (120, 88), (170, 82), (226, 87), (288, 80), (288, 96)], "#F2F9FF"))
    elif k == "split-screen":               # one mountain in two years' colours, a white cut between
        cutx = lambda y: 190 - 40 * y / 96.0
        out += [slab(60, 0, 300, BH, 40, "#B83468"), P(circle(118, 44, 27), "#FFC23D")]
        for y in (40, 50, 60):
            out.append(box(88, y, 60, 3.2, "#B83468"))
        out += [P([(170, 14), (60, 96), (170, 96)], "#FF7A3C"), P([(170, 14), (128, 46), (141, 47), (148, 57), (170, 44)],
                                                                 "#FFF0C8")]
        out.append(P([(190, 0), (BW, 0), (BW, BH), (150, BH)], "#0E3C78"))
        for y in range(8, 96, 16):
            out.append(P([(cutx(y), y), (BW, y), (BW, y + 1.6), (cutx(y + 1.6), y + 1.6)], "#2A66B0"))
        for x in range(160, 300, 20):
            a = max(0.0, (190 - x) / 40.0 * 96)
            if a < 96:
                out.append(P([(x, a), (x + 1.6, max(0.0, a - 4)), (x + 1.6, 96), (x, 96)], "#2A66B0"))
        out += [P([(190, 14), (276, 96), (150, 96), (184.2, 14)], "#3CC8E8"), P([(190, 14), (226, 48), (212, 47), (203, 58),
                  (186, 44), (176, 44), (184.2, 14)], "#F0FFFF"), P([(190, 14), (276, 96), (206, 96)], "#1E88C4"),
                P([(190, 14), (226, 48), (212, 47), (203, 58), (199, 56)], "#B8ECF8")]
        out.append(P([(184, 0), (196, 0), (156, 96), (144, 96)], "#FFFFFF"))
    return out


STW, STH = 192, 8


def stripe(k):
    """A banner as a stripe: one repeat, its ends meeting."""
    a, b, foot = BANNERS[k][1:]
    fl = lambda col: [box(0, 0, STW, STH, col)]
    if k == "three-peaks":
        return fl("#245C96") + [P([(x + 8 * i, 8), (x + 8 * i + 8, 8 - h), (x + 8 * i + 16, 8)], col)
                                for x in (16, 80, 144) for i, h, col in ((0, 5, "#9CC8EE"), (2, 5, "#9CC8EE"), (1, 7.4, "#FFFFFF"))]
    if k == "snowfall":
        return fl("#2C6CB4") + [P(diamond(8 + 16 * i, 4, 3.4 if i % 2 else 2, 3.4 if i % 2 else 2), "#F4FCFF") for i in range(12)]
    if k == "start-gate":
        return fl("#F4F8FC") + [slab(16 * i - 8, 0, 8, STH, 8, "#D8202C") for i in range(13)]
    if k == "finish-line":
        return fl("#10151B") + [box(4 * i, 4 * ((i % 2)), 4, 4, "#FFFFFF") for i in range(48)]
    if k == "cloud-line":
        return fl("#8A62B0") + [P(circle(x + d, 8, r, 20), col) for x in range(0, 200, 32)
                                for d, r, col in ((-12, 4.5, "#E8C0D8"), (12, 4.5, "#E8C0D8"), (0, 6.6, "#FFF2F2"))]
    if k == "untouched":
        return fl("#35658E") + [P([(x, 8), (x + 34, 2), (x + 64, 8)], "#9CC4E4") for x in (0, 64, 128)] \
            + [P([(x - 32, 8), (x, 3.4), (x + 32, 8)], "#F2F9FF") for x in (0, 64, 128, 192)]
    if k == "full-house":
        return fl("#2A1838") + [box(32 * i + 1, 0, 30, STH, col) for i, col in enumerate(SLOTS)]
    if k == "ten-riders":
        cols = ("#FF5A4A", "#FF9600", "#F5E63C", "#50E010", "#1CC88A", "#00D7D7", "#46A0FF", "#7A6CFF", "#C06CF0", "#EB6EC8")
        return [box(19.2 * i, 0, 19.2, STH, col) for i, col in enumerate(cols)]
    return [box(0, 0, 96, STH, "#FF7A3C"), box(96, 0, 96, STH, "#3CC8E8"), slab(90, 0, 8, STH, 4, "#FFFFFF"),
            slab(-6, 0, 8, STH, 4, "#FFFFFF"), slab(186, 0, 8, STH, 4, "#FFFFFF")]


def banner(k):
    """The website's whole banner: 768 x 96, the motif at its right end (the game draws the run itself)."""
    a, b, foot = BANNERS[k][1:]
    x = 768 - BW
    move = lambda p: (p[0], p[1] + x, p[2], p[3], p[4] + x, p[5], p[6]) if p[0] == "lin" else p
    out = [fill([(0, 0), (x + 1, 0), (x + 1, BH), (0, BH)], ("lin", 0, 0, c(a), x, 0, c(b)))]
    out += [Shape([[(px + x, py) for px, py in p] for p in clip(s.paths)], move(s.paint)) for s in motif(k)]
    return out + [box(0, BH - 4, 768, 4, foot)]


def clip(paths):
    """Subpaths cut at the motif's left edge (x >= 0): nothing of it lies on the run."""
    res = []
    for p in paths:
        q = []
        for (x0, y0), (x1, y1) in zip(p, p[1:] + p[:1]):
            if x0 >= 0:
                q.append((x0, y0))
            if (x0 >= 0) != (x1 >= 0):
                q.append((0.0, y0 + (y1 - y0) * (0 - x0) / (x1 - x0)))
        if len(q) > 2:
            res.append(q)
    return res


# ---- the nameplates: nine slices of a 160 x 160 picture, corners 40, a repeat of 80, the border 16 deep -------------

PS, PC, PT = 160, 40, 16
PLATES = (("pinewood", "Pinewood"), ("blue-run", "Blue Run"), ("rope", "Rope"), ("podium", "Podium"),
          ("brushed-steel", "Brushed Steel"), ("neon", "Neon"), ("disco", "Disco"), ("blueprint", "Blueprint"))


def sides(f):
    """f(x0, y0) for the top side's shapes, as points; turned onto all four sides of the square."""
    out = []
    for k in range(4):
        for s in f():
            out.append(Shape([turn(p, PS / 2, PS / 2, 90 * k) for p in s.paths], s.paint))
    return out


def plate(k):
    S = PS
    corners = [(0, 0, 1, 1), (S, 0, -1, 1), (S, S, -1, -1), (0, S, 1, -1)]
    out = []
    if k == "pinewood":                     # four logs crossed at the corners, a pine in two of them
        horiz = lambda y, hi, lo: [box(0, y - 7.5, S, 15, "#2A1408"), gbox(0, y - 5.8, S, 11.6, hi, lo),
                                   box(0, y - 5.8, S, 1.8, "#E8B47C")]
        vert = lambda x, l, r: [box(x - 7.5, 0, 15, S, "#2A1408"), fill([(x - 5.8, 0), (x + 5.8, 0), (x + 5.8, S), (x - 5.8, S)],
                                ("lin", x - 5.8, 0, c(l), x + 5.8, 0, c(r))), box(x - 5.8, 0, 1.8, S, "#E8B47C")]
        out += vert(7.5, "#B8743C", "#70401C") + vert(S - 7.5, "#B8743C", "#70401C")
        out += horiz(7.5, "#C8824A", "#7E4A22") + horiz(S - 7.5, "#C8824A", "#7E4A22")
        for y in (7.5, S - 7.5):            # the grain and a knot in each repeat
            for x, w, d in ((4, 22, 1), (46, 20, 2.5), (74, 26, -0.5), (96, 18, 3), (126, 24, 1), (52, 9, -1)):
                out.append(box(x, y + d, w, 1.1, "#5A3214"))
            out += [P([(58 + 4.5 * math.cos(t * 0.5236), y + 0.8 + 2.2 * math.sin(t * 0.5236)) for t in range(12)], "#4A2810")]
        for x in (7.5, S - 7.5):
            for y, h, d in ((46, 22, 1), (80, 26, -1.2), (100, 16, 2.4)):
                out.append(box(x + d, y, 1.1, h, "#5A3214"))
        for cx, cy, sx, sy in corners:      # the ends of the logs
            x, y = cx + sx * 7.5, cy + sy * 7.5
            out += [P(circle(x, y, 7.5, 26), "#2A1408"), P(circle(x, y, 5.9, 24), "#F0C890"), P(circle(x, y, 4.1, 20), "#C88C50"),
                    P(circle(x, y, 2.9, 18), "#F0C890"), P(circle(x, y, 1.2, 12), "#8A5426")]
        for x, y in ((24.5, 16), (S - 24.5, S - 0.5)):
            out += pine(x, y, 15.5, "#0C2A1A") + pine(x, y - 1, 13, "#2FA05A", "#F4FCFF")
    elif k == "blue-run":                   # the piste's blue with its arrows, a blue square on each corner
        out += [ring(cut(S, 0, 0), cut(S, 13, 0), c("#06203F")), ring(cut(S, 1.6, 0), cut(S, 11.4, 0), c("#1C5FD0")),
                ring(cut(S, 1.6, 0), cut(S, 3.2, 0), c("#6CA4FF"))]
        def chev():
            return [P([(x, 4.2), (x + 5, 4.2), (x + 10, 7.1), (x + 5, 10), (x, 10), (x + 5, 7.1)], "#FFFFFF")
                    for x in (30, 40, 70, 80, 110, 120)]
        out += sides(chev)
        for cx, cy, sx, sy in corners:
            X = lambda a, b: [(cx + sx * a, cy + sy * a), (cx + sx * b, cy + sy * a), (cx + sx * b, cy + sy * b), (cx + sx * a, cy + sy * b)]
            out += [P(X(0, 23), "#06203F"), P(X(1.6, 21.4), "#FFFFFF"), P(X(5, 18), "#1C5FD0")]
            q = [(cx + sx * 11.5 - 6.5, cy + sy * 11.5 - 6.5)]
            out.append(P([q[0], (q[0][0] + 13, q[0][1]), (q[0][0], q[0][1] + 13)], "#4C8CFF"))
    elif k == "rope":                       # a laid rope, tied through a steel ring at each corner
        out += [ring(cut(S, 1, 8), cut(S, 14, 4), c("#2E1A08")), ring(cut(S, 2.6, 7), cut(S, 12.4, 4), c("#C08A4A"))]
        def lay():
            r = []
            for i in range(1, 15):
                x = 10 * i - 1
                r += [P([(x, 12.4), (x + 4, 12.4), (x + 11, 2.6), (x + 7, 2.6)], "#F0CC90"),
                      P([(x - 1.6, 12.4), (x, 12.4), (x + 7, 2.6), (x + 5.4, 2.6)], "#5E3A16")]
            return r
        out += sides(lay)
        for cx, cy, sx, sy in corners:
            x, y = cx + sx * 15, cy + sy * 15
            out += [ring(circle(x, y, 15, 36), circle(x, y, 6.5, 24), c("#101C28")),
                    ring(circle(x, y, 13.4, 36), circle(x, y, 8.1, 24), ("lin", 0, y - 13, c("#F4FAFF"), 0, y + 13, c("#7C90A4")))]
            a = math.degrees(math.atan2(sy, sx))
            for d in (-45, 45):             # the rope's two turns over the ring
                t = math.radians(a + d)
                px, py = x + 10.7 * math.cos(t), y + 10.7 * math.sin(t)
                w = lambda l, h: turn([(px - l, py - h), (px + l, py - h), (px + l, py + h), (px - l, py + h)], px, py, a + d)
                out += [P(w(6.2, 5.4), "#2E1A08"), P(w(5, 4), "#FF7A2A"), P(w(5, 1.2), "#FFC090")]
    elif k == "podium":                     # bronze, silver and gold side by side, the three steps in the lower corners
        rows = ((0, 15, "#2A1C08"), (1.2, 5.2, "#C87A3C"), (5.2, 9.2, "#D4DEE8"), (9.2, 13.8, "#F5C83C"))
        for a, b, col in rows:
            out.append(ring(cut(S, a, 9), cut(S, b, max(1.0, 9 - (b - a) * 0.5)), c(col)))
        out += [ring(cut(S, 1.2, 9), cut(S, 2.4, 8.6), c("#F0B07C")), ring(cut(S, 5.2, 7), cut(S, 6.4, 6.6), c("#FFFFFF")),
                ring(cut(S, 9.2, 5.4), cut(S, 10.6, 5), c("#FFF0A8"))]
        for sx, x in ((1, 0), (-1, S)):     # 2, 1, 3
            X = lambda a, b, t: [(x + sx * a, S), (x + sx * a, S - t), (x + sx * b, S - t), (x + sx * b, S)]
            out += [P(X(0, 14, 23), "#2A1C08"), P(X(11, 26, 31), "#2A1C08"), P(X(23, 37, 17), "#2A1C08"),
                    P(X(1.6, 12, 21.4), "#D4DEE8"), P(X(12.6, 24.4, 29.4), "#F5C83C"), P(X(25, 35.4, 15.4), "#C87A3C")]
            for a, b, t, col in ((1.6, 12, 21.4, "#FFFFFF"), (12.6, 24.4, 29.4, "#FFF0A8"), (25, 35.4, 15.4, "#F0B07C")):
                out.append(P([(x + sx * a, S - t), (x + sx * b, S - t), (x + sx * b, S - t + 3), (x + sx * a, S - t + 3)], col))
        for x in (14, S - 14):
            out += [P(star(x, 15, 14.5, 6.4), "#2A1C08"), P(star(x, 15, 11.6, 5.0), "#FFD24A"),
                    P([(x, 3.4), (x, 15), (x - 4.8, 13.4)], "#FFFFFF", 0.8)]
    elif k == "brushed-steel":              # a bevelled plate with cut corners, bright streaks, a bolt in each corner
        out += [ring(cut(S, 0, 13), cut(S, 16, 7), c("#101820")), ring(cut(S, 1.4, 12.4), cut(S, 14.6, 7.4),
                ("lin", 0, 0, c("#E4ECF4"), 0, S, c("#8494A4")))]
        def brush():
            r = []
            for x, y, w, col in ((40, 4.4, 34, "#FFFFFF"), (84, 5.4, 30, "#F4F8FC"), (52, 7.4, 46, "#8C9CAC"), (40, 9.6, 22, "#FFFFFF"),
                                 (78, 9.4, 40, "#A4B2C0"), (60, 11.6, 30, "#7A8A9A"), (102, 7.0, 16, "#FFFFFF"), (43, 12.2, 12, "#8C9CAC")):
                r.append(box(x, y, w, 0.9, col))
            return r + [slab(70, 1.4, 9, 13.2, 9, "#FFFFFF", 0.75), slab(84, 1.4, 3, 13.2, 9, "#FFFFFF", 0.75)]
        out += sides(brush)
        out += [ring(cut(S, 1.4, 12.4), cut(S, 3, 11.8), c("#FFFFFF")), ring(cut(S, 13, 8), cut(S, 14.6, 7.4), c("#5A6A7A"))]
        for i, (cx, cy, sx, sy) in enumerate(corners):      # a blued gusset, its bolt
            pt = lambda a, b: (cx + sx * a, cy + sy * b)
            out += [P([pt(1.4, 13.8), pt(13.8, 1.4), pt(37, 1.4), pt(30, 14.6), pt(22, 14.6), pt(14.6, 22), pt(14.6, 30), pt(1.4, 37)],
                      "#1E3E66"),
                    P([pt(3, 14.6), pt(14.6, 3), pt(34, 3), pt(29, 13), pt(21.4, 13), pt(13, 21.4), pt(13, 29), pt(3, 34)], "#4C86C0")]
            x, y = pt(12.6, 12.6)
            out += [P(hexagon(x, y, 7.4, True), "#0E1E30"), P(hexagon(x, y, 5.8, True), "#EEF4FA"),
                    P(hexagon(x, y, 5.8, True)[3:6] + [(x, y)], "#FFFFFF"), P(hexagon(x, y, 5.8, True)[0:3] + [(x, y)], "#9AAABA"),
                    P(hexagon(x, y, 2.4, True), "#3A4A5A")]
    elif k == "neon":                       # two tubes on a dark board, their light on it
        out += [ring(rounded(S, 0, 15), rounded(S, 16, 8), c("#120A26", 0.94))]
        for at, r0, col, glow in ((4.7, 11.5, "#FFD0F4", "#FF3CC8"), (11.2, 8.2, "#D8FFFF", "#22D8FF")):
            for w, a in ((4.6, 0.20), (3.4, 0.32), (2.2, 0.9)):
                out.append(ring(rounded(S, at - w, r0 + w), rounded(S, at + w, max(0.5, r0 - w)), c(glow, a)))
            out.append(ring(rounded(S, at - 0.95, r0 + 0.95), rounded(S, at + 0.95, r0 - 0.95), c(col)))
        def clips():
            return [box(x, 1.5, 3.4, 13, "#120A26") for x in (78.3,)] + [box(77, 6.9, 6, 2.2, "#8A7CB8")]
        out += sides(clips)
        for cx, cy, sx, sy in corners:      # a bolt of yellow tube in each corner
            pt = lambda a, b: (cx + sx * a, cy + sy * b)
            z = [pt(27, 2.5), pt(17, 11), pt(23.5, 13.5), pt(13, 24)]
            out += line(z, 9, "#120A26") + line(z, 6.4, "#FFB400", 0.35) + line(z, 4.2, "#FFC21C") + line(z, 1.9, "#FFFBE0")
    elif k == "disco":                      # mirror tiles, a mirror ball in each corner
        cols = ("#FF6CC8", "#FFC8F0", "#A06CFF", "#FFFFFF", "#5AD8FF", "#E83CA0", "#D8C0FF", "#FF9AD8", "#7048E0", "#BFF4FF")
        out.append(ring(cut(S, 0, 0), cut(S, 16, 0), c("#1E0A36")))
        def tiles():
            r = []
            for i in range(16):
                for j in range(2):
                    q = (i % 8) * 7 + j * 3 + (i % 8) * (i % 8) + j * i % 8
                    x, y = 16 + 8 * i, 1 + 7 * j
                    r += [box(x + 0.6, y + 0.6, 6.8, 5.9, cols[q % 10]), P([(x + 0.6, y + 0.6), (x + 5, y + 0.6), (x + 0.6, y + 4.4)],
                                                                           "#FFFFFF", 0.5)]
            return r
        out += sides(tiles)
        for cx, cy, sx, sy in corners:
            x, y, r = cx + sx * 17, cy + sy * 17, 15
            out += [P(circle(x, y, 17, 40), "#1E0A36"), P(circle(x, y, r, 40), "#8A4CC8")]
            rows = 6
            for j in range(rows):           # the ball's tiles: rows of latitude
                y0, y1 = -r + 2 * r * j / rows, -r + 2 * r * (j + 1) / rows
                hw = lambda v: math.sqrt(max(0.0, r * r - v * v)) * 0.95
                n = (3, 5, 6, 6, 5, 3)[j]
                for i in range(n):
                    f = lambda t: math.sin((t / n - 0.5) * math.pi)
                    a, b = f(i + 0.08), f(i + 0.92)
                    col = cols[(i * 3 + j * 7 + (i * j)) % 10]
                    out.append(P([(x + hw(y0 + .5) * a, y + y0 + 0.5), (x + hw(y0 + .5) * b, y + y0 + 0.5), (x + hw(y1 - .5) * b, y + y1 - 0.5),
                                  (x + hw(y1 - .5) * a, y + y1 - 0.5)], col))
            out.append(P(star(x - 5, y - 6, 8, 1.6, 4), "#FFFFFF"))
    elif k == "blueprint":                  # drafting paper: a grid, a dimension line on every side, a mark at the corners
        out += [ring(cut(S, 0, 0), cut(S, 16, 0), c("#0C2A58")), ring(cut(S, 1.4, 0), cut(S, 14.6, 0), c("#1C55A4"))]
        def draft():
            r = [box(x, 1.4, 0.8, 13.2, "#4C86D0") for x in range(20, 142, 10)]
            r += [box(14, 8.6, 132, 1.3, "#FFFFFF")]
            r += [box(x, 3.4 if x == 60 else 5.4, 1.3, 11.2 if x == 60 else 3.2, "#FFFFFF") for x in (40, 50, 60, 70, 80, 90, 100, 110)]
            r += [P([(61.5, 9.25), (69, 6.2), (69, 12.3)], "#FFFFFF"), P([(59.8, 9.25), (52, 6.2), (52, 12.3)], "#FFFFFF")]
            return r
        out += [ring(cut(S, 5, 0), cut(S, 5.8, 0), c("#4C86D0"))] + sides(draft)
        for cx, cy, sx, sy in corners:
            x, y = cx + sx * 14, cy + sy * 14
            X = lambda a, b: [(cx, cy), (cx + sx * a, cy), (cx + sx * a, cy + sy * b), (cx, cy + sy * b)]
            out += [P(X(28.5, 28.5), "#0C2A58"), P([(cx + sx * 1.4, cy + sy * 1.4), (cx + sx * 27, cy + sy * 1.4), (cx + sx * 27, cy + sy * 27),
                                                   (cx + sx * 1.4, cy + sy * 27)], "#1C55A4"),
                    ring(circle(x, y, 9.4, 32), circle(x, y, 7.9, 32), c("#FFFFFF")), box(x - 12, y - 0.7, 24, 1.4, "#FFFFFF"),
                    box(x - 0.7, y - 12, 1.4, 24, "#FFFFFF"), P([(x, y), (x + 7.9, y), (x + 7.3, y + 3), (x + 5.6, y + 5.6), (x + 3, y + 7.3), (x, y + 7.9)],
                                                               "#FFC23D"),
                    P([(x, y), (x - 7.9, y), (x - 7.3, y - 3), (x - 5.6, y - 5.6), (x - 3, y - 7.3), (x, y - 7.9)], "#FFC23D")]
    return out


# ---- the loading cards: nine slices of a 216 x 216 picture, corners 72, a repeat of 72, the border 28 deep -----------

CS, CC, CT = 216, 72, 28
CARDS = (("trail-map", "Trail Map", 24, (23, 23, 23, 23)), ("photo-finish", "Photo Finish", 28, (9, 23, 27, 23)),
         ("postcard", "Postcard", 20, (19, 19, 19, 19)), ("film-strip", "Film Strip", 28, (10, 27, 10, 27)))
# (id, name, how deep its sides' slices are, where the picture starts: left, top, right, bottom)


def card(k):
    S = CS
    out = []
    t4 = lambda f: [Shape([turn(p, S / 2, S / 2, 90 * q) for p in s.paths], s.paint) for q in range(4) for s in f()]
    if k == "trail-map":                    # a folded map: paper, woods and contours, the runs in their colours, the signs
        out += [ring(cut(S, 0, 0), cut(S, 24, 0), c("#2C4A3A")), ring(cut(S, 1.8, 0), cut(S, 22.2, 0), c("#F2EEDC"))]
        wave = lambda y, a, ph, x0=20, x1=196: [(x, y + a * math.sin((x - 72) / 72.0 * 2 * math.pi + ph)) for x in
                                                range(x0, x1 + 1, 4)]
        def paper():
            r = [P([(72, 1.8), (90, 1.8), (90, 22.2), (72, 22.2)], "#DCD6BC"), P([(126, 1.8), (144, 1.8), (144, 22.2), (126, 22.2)], "#FBF8EA")]
            return r
        out += t4(paper)
        def runs():
            r = []
            for y, a, ph, col, w in ((6.2, 1.6, 0.4, "#B8D4A0", 1.2), (18.6, 1.4, 2.0, "#B8D4A0", 1.2), (9.0, 2.6, 0.0, "#1E9A3C", 2.6),
                                     (12.4, 3.4, 2.4, "#1C5FD0", 2.6), (15.4, 2.4, 4.4, "#10161E", 2.6)):
                r += line(wave(y, a, ph), w, col, caps=False)
            return r
        out += t4(runs)
        at = ((20, 20), (S - 20, 20), (S - 20, S - 20), (20, S - 20))
        for (x, y), s in zip(at, (None, "green", "blue", "black")):
            out += [P(circle(x, y, 20, 40), "#2C4A3A"), P(circle(x, y, 18.2, 40), "#F2EEDC")]
            if s:
                out += [Shape([[(x - 15 + px * 30 / 64, y - 15 + py * 30 / 64) for px, py in p] for p in q.paths], q.paint) for q in sign(s)]
            else:                           # the map's compass
                for a in range(4):
                    big = turn([(x, y - 17), (x + 4.4, y - 4.4), (x, y)], x, y, 90 * a)
                    oth = turn([(x, y - 17), (x - 4.4, y - 4.4), (x, y)], x, y, 90 * a)
                    out += [P(big, "#D8480E" if a == 0 else "#2C4A3A"), P(oth, "#FF8A42" if a == 0 else "#8AA48C")]
        for x, y in ((50, 20.5), (S - 50, 20.5), (50, S - 3), (S - 50, S - 3)):
            out += pine(x, y, 15, "#2F7A4A", "#FFFFFF")
    elif k == "photo-finish":               # the finish camera's strip: a time rule above and below, the line at the right
        out += [box(0, 0, S, 24, "#0C1116"), box(0, S - 24, S, 24, "#0C1116"), box(0, 23, 9, S - 46, "#0C1116"),
                box(S - 24, 23, 24, S - 46, "#0C1116")]
        for y, d in ((20.5, -1), (S - 20.5, 1)):
            for i in range(0, 25):
                x = i * 9
                h = 11 if i % 4 == 0 else 5.5
                out.append(box(x - 0.9, y if d > 0 else y - h, 1.8, h, "#F4F8FC" if i % 4 == 0 else "#9AAAB8"))
        out += [box(0, 22.6, S, 1.6, "#F4F8FC"), box(0, S - 24.2, S, 1.6, "#F4F8FC"), box(8.4, 24, 1.6, S - 48, "#F4F8FC")]
        for y in range(0, 24):              # the chequered line down the right side
            for j in range(2):
                if (y + j) % 2:
                    out.append(box(S - 24 + j * 9, y * 9, 9, 9, "#FFFFFF"))
        out += [box(S - 6, 0, 6, S, "#0C1116"), box(S - 28, 0, 4, S, "#E8202C")]      # the line itself
        for y in (0, S):                    # its arrowheads
            s = 1 if y == 0 else -1
            out.append(P([(S - 37, y), (S - 15, y), (S - 26, y + s * 21)], "#0C1116"))
            out.append(P([(S - 33.5, y), (S - 18.5, y), (S - 26, y + s * 15)], "#E8202C"))
        x, y = 29, 36                       # the stopwatch
        out += [box(x - 4, y - 30, 8, 10, "#0C1116"), box(x - 2.6, y - 29, 5.2, 9, "#C4D0DC"),
                P(circle(x, y, 23.5, 44), "#0C1116"), P(circle(x, y, 21.5, 44), "#FF7A2A"), P(circle(x, y, 17, 40), "#F8FBFF")]
        for a in range(12):
            out.append(P(turn([(x - 0.9, y - 16), (x + 0.9, y - 16), (x + 0.9, y - (11.5 if a % 3 == 0 else 13.5)),
                               (x - 0.9, y - (11.5 if a % 3 == 0 else 13.5))], x, y, 30 * a), "#0C1116"))
        out += [P([(x, y), (x, y - 17), (x + 8.5, y - 14.7), (x + 14.7, y - 8.5)], "#FFC23D", 0.8)]
        out += line([(x, y), (x + 9.6, y - 5.6)], 2.8, "#E8202C") + [P(circle(x, y, 3, 16), "#0C1116")]
    elif k == "postcard":                   # card with an airmail edge, a stamp and its postmark
        out += [ring(cut(S, 0, 0), cut(S, 20, 0), c("#3A2E20")), ring(cut(S, 1.2, 0), cut(S, 18.8, 0), c("#FFF8E8"))]
        def air():
            r = []
            for i in range(0, 12):
                x = 18 * i
                r.append(P([(x + 5, 1.2), (x + 14, 1.2), (x + 9, 9.2), (x, 9.2)], "#E0343C" if i % 2 else "#2A62C4"))
            return r
        out += t4(air)
        for cx, cy, sx, sy in ((0, 0, 1, 1), (0, S, 1, -1), (S, S, -1, -1), (S, 0, -1, 1)):     # square the stripes' ends off
            out += [P([(cx + sx * 1.2, cy + sy * 1.2), (cx + sx * 9.2, cy + sy * 1.2), (cx + sx * 9.2, cy + sy * 9.2), (cx + sx * 1.2, cy + sy * 9.2)], "#2A62C4")]
            if not (cx == S and cy == S):   # the photograph's corners
                pt = lambda a, b: (cx + sx * a, cy + sy * b)
                out += [P([pt(12, 12), pt(50, 12), pt(12, 50)], "#3A2E20"), P([pt(13.6, 13.6), pt(46, 13.6), pt(13.6, 46)], "#C89A5C"),
                        P([pt(13.6, 13.6), pt(46, 13.6), pt(40, 19.6), pt(13.6, 19.6)], "#E8C48C")]
        sx, sy, w, h = S - 53, S - 62, 46, 54    # the stamp, a little askew
        edge = []
        for (x0, y0, x1, y1, n) in ((sx, sy, sx + w, sy, 7), (sx + w, sy, sx + w, sy + h, 8), (sx + w, sy + h, sx, sy + h, 7),
                                    (sx, sy + h, sx, sy, 8)):
            dx, dy = (x1 - x0) / n, (y1 - y0) / n
            nx, ny = -dy, dx
            for i in range(n):
                a, b = (x0 + dx * i, y0 + dy * i), (x0 + dx * (i + 1), y0 + dy * (i + 1))
                edge += [a, lerp(a, b, 0.25)] + [(lerp(a, b, 0.5)[0] - 0.25 * (dx * math.cos(u) + nx * math.sin(u)),
                                                 lerp(a, b, 0.5)[1] - 0.25 * (dy * math.cos(u) + ny * math.sin(u)))
                                                for u in (0.5, 1.2, 1.9, 2.6)] + [lerp(a, b, 0.75)]
        cx, cy = sx + w / 2, sy + h / 2
        T = lambda s: Shape([turn(p, cx, cy, 5) for p in s.paths], s.paint)
        art = [Shape([[(x + 1.6, y + 2.2) for x, y in edge]], c("#3A2E20", 0.55)), P(edge, "#FFFFFF"),
               gbox(sx + 5, sy + 5, w - 10, h - 10, "#2C7CC8", "#9FDCF4"), P(circle(sx + 32, sy + 16, 5.5, 22), "#FFE27A")]
        art += snowpeak(sx + 20, sy + 15, sx + 5, sx + 41, sy + h - 5, "#5A8CC4", "#2C5A94", cap=0.42)
        art += [P([(sx + 5, sy + h - 11), (sx + 22, sy + h - 15), (sx + w - 5, sy + h - 9), (sx + w - 5, sy + h - 5), (sx + 5, sy + h - 5)], "#F4FCFF")]
        out += [T(s) for s in art]
        px, py = S - 57, S - 25             # the postmark over its corner
        out += [ring(circle(px, py, 14, 36), circle(px, py, 12, 36), c("#2A2A3A", 0.9)), ring(circle(px, py, 8.4, 30), circle(px, py, 7.2, 30), c("#2A2A3A", 0.9))]
    elif k == "film-strip":                 # perforations above and below, a frame line at each side
        out += [box(0, 0, S, 28, "#14110F"), box(0, S - 28, S, 28, "#14110F"), box(0, 27, 11, S - 54, "#14110F"),
                box(S - 11, 27, 11, S - 54, "#14110F")]
        r = 8                               # the picture's corners are round
        for cx, cy, sx, sy in ((11, 28, 1, 1), (S - 11, 28, -1, 1), (S - 11, S - 28, -1, -1), (11, S - 28, 1, -1)):
            arc = [(cx + sx * (r - r * math.cos(t * math.pi / 16)), cy + sy * (r - r * math.sin(t * math.pi / 16))) for t in range(9)]
            out.append(P([(cx, cy)] + arc, "#14110F"))
        out += [box(0, 0, S, 1.4, "#5A4A38"), box(0, S - 1.4, S, 1.4, "#5A4A38")]
        for i in range(9):
            x = 24 * i + 5.5
            for y in (6.5, S - 20.5):
                out += [P(rrect(x, y, 13, 14, 3.4), "#4A3C2C"), P(rrect(x + 1, y + 1, 11, 12, 2.8), "#F4F0E4")]
        for i in range(3):                  # the edge's marks: a wedge a frame
            x = 72 * i + 21
            out += [P([(x - 2.6, 22.4), (x + 2.8, 24.7), (x - 2.6, 27)], "#FF9A2C"), box(x + 6, 23.9, 9, 1.7, "#FF9A2C"),
                    P([(x - 2.6, S - 27), (x + 2.8, S - 24.7), (x - 2.6, S - 22.4)], "#FF9A2C"), box(x + 6, S - 25.6, 9, 1.7, "#FF9A2C")]
    return out


# ---- the sprites, the page and pc/ui/uirewards.inc -------------------------------------------------------------------

GUTTER = 2                              # texels round each sprite that repeat its edge (slices meet without a seam)
SIGNS = ("green", "blue", "black", "double")
MARKS = (("signature", "Signature"), ("lightning", "Lightning"), ("paw-print", "Paw Print"), ("two-up", "Two Up"))


def pictures():
    """[(kind, id, shapes, w, h)] in their own units."""
    out = [("sign", k, sign(k), 64, 64) for k in SIGNS]
    out += [("mark", k, mark(k), 64, 64) for k, _ in MARKS]
    out += [("frame", f[0], frame(f[0]), 1, 1) for f in FRAMES]
    out += [("crest", "", crest(), 200, 250)]
    out += [("banner", k, motif(k), BW, BH) for k in BANNERS]
    out += [("stripe", k, stripe(k), STW, STH) for k in BANNERS]
    out += [("plate", k, plate(k), PS, PS) for k, _ in PLATES]
    out += [("card", k[0], card(k[0]), CS, CS) for k in CARDS]
    return out


SCALES = {"sign": (0.25, 0.375, 0.75, 1.5), "mark": (0.25, 0.5, 1.0), "frame": (30, 60, 120), "crest": (0.5, 1.0),
          "banner": (0.5, 1.0), "stripe": (1.5,), "plate": (0.5, 1.0), "card": (0.625, 1.25)}
SLICE = {"plate": (PC, PT), "card": (CC, None)}


def unit(shapes, w, h):
    def paint(p):
        return (p[0], p[1] / w, p[2] / h, p[3], p[4] / w, p[5] / h, p[6]) if p[0] == "lin" else p
    return [Shape([[(x / w, y / h) for x, y in p] for p in s.paths], paint(s.paint)) for s in shapes]


def part(img, w, x0, y0, pw, ph):
    return b"".join(bytes(img[((y0 + y) * w + x0) * 4:((y0 + y) * w + x0 + pw) * 4]) for y in range(ph))


def sprites(only=""):
    """[(name, w, h, rgba)]: "sign-green@24", "plate-rope-tl@20" and so on (the number: the whole picture's or slice's width)."""
    out = []
    for kind, pid, shapes, w, h in pictures():
        if only and only not in kind + "-" + pid:
            continue
        u = unit(shapes, w, h)
        for s in SCALES[kind]:
            pw, ph = int(round(w * s)), int(round(h * s))
            img = R.raster(u, pw, ph)
            name = kind + ("-" + pid if pid else "")
            if kind not in SLICE or only:
                out.append((name, pw, ph, img))
                continue
            # nine slices without the middle: the corners whole, the sides only as deep as the border is
            k = int(round(SLICE[kind][0] * s))
            deep = SLICE[kind][1] or dict((i[0], i[2]) for i in CARDS)[pid]
            d, m = int(math.ceil(deep * s)), pw - 2 * k
            for tag, x, y, sw, sh in (("tl", 0, 0, k, k), ("tr", pw - k, 0, k, k), ("bl", 0, ph - k, k, k), ("br", pw - k, ph - k, k, k),
                                      ("t", k, 0, m, d), ("b", k, ph - d, m, d), ("l", 0, k, d, m), ("r", pw - d, k, d, m)):
                out.append((f"{name}-{tag}", sw, sh, part(img, pw, x, y, sw, sh)))
    return out


def page_of(items):
    g = GUTTER
    order = sorted(range(len(items)), key=lambda i: (-items[i][2], items[i][0], -items[i][1]))
    x = y = shelf = 0
    at = {}
    for i in order:
        w, h = items[i][1] + 2 * g, items[i][2] + 2 * g
        if x + w > R.PAGE_W:
            x, y, shelf = 0, y + shelf, 0
        at[i] = (x + g, y + g)
        x += w
        shelf = max(shelf, h)
    ph = y + shelf
    page = bytearray(R.PAGE_W * ph * 4)
    for i, (px, py) in at.items():
        _, w, h, img = items[i]
        for yy in range(-g, h + g):
            s = min(max(yy, 0), h - 1) * w * 4
            row = bytes(img[s:s + w * 4])
            row = row[:4] * g + row + row[-4:] * g
            o = ((py + yy) * R.PAGE_W + px - g) * 4
            page[o:o + len(row)] = row
    return [(items[i][0], items[i][1], items[i][2]) + at[i] for i in range(len(items))], page, ph


def write_inc(rects, ph, data):
    L = ["// pc/ui/uirewards.inc: GENERATED by tools/pc/brand/make_rewards.py (round ACART; ACHIEVEMENTS.md 6): the achievements'",
         "// signs, banners, frames, nameplates, marks, loading cards and crest, original art (shapes only). Do not edit.",
         "// The page: %d x %d RGBA (a PNG), put in pc/ui's atlas at row 2816 (pc/ui/uirewards.cpp)." % (R.PAGE_W, ph), "",
         "const int kPcUiRewardPageW = %d, kPcUiRewardPageH = %d;" % (R.PAGE_W, ph),
         "/** The sprites: id, rect in the page (x, y, w, h). A border's slices: -tl -tr -bl -br its corners, -t -b -l -r its sides. */",
         "const struct PcUiRewardRect { const char* id; short x, y, w, h; } kPcUiRewardRects[] = {"]
    L += ['    {"%s@%d", %d, %d, %d, %d},' % (n, w, x, y, w, h) for n, w, h, x, y in sorted(rects, key=lambda r: (r[0], r[1]))]
    L += ["};", "/** The reward frames: id, name, the colours without the art (fill, line; 0xAABBGGRR). */",
          "const struct PcUiFrameLook { const char* id; const char* name; unsigned int fill, line; } kPcUiRewardFrames[] = {"]
    L += ['    {"%s", "%s", 0x%08Xu, 0x%08Xu},' % (i, n, abgr(f[0]), abgr(l)) for i, n, f, l in FRAMES]
    L += ["};", "/** The banners: id, the run's colours (left end, at the picture), the line along the foot (0xAABBGGRR). */",
          "const struct PcUiBannerLook { const char* id; unsigned int left, right, foot; } kPcUiRewardBanners[] = {"]
    L += ['    {"%s", 0x%08Xu, 0x%08Xu, 0x%08Xu},' % (k, abgr(v[1]), abgr(v[2]), abgr(v[3])) for k, v in BANNERS.items()]
    L += ["};", "/** The nameplates, then the loading cards: id, how deep the sides' slices are; a card's picture: its left, top, right and",
          "bottom margins (units at scale 1). */",
          "const struct PcUiBorderLook { const char* id; float deep; float in[4]; } kPcUiRewardPlates[] = {"]
    L += ['    {"%s", %d.0f, {%d.0f, %d.0f, %d.0f, %d.0f}},' % (k, PT, PT, PT, PT, PT) for k, _ in PLATES]
    L += ["}, kPcUiRewardCards[] = {"] + ['    {"%s", %d.0f, {%d.0f, %d.0f, %d.0f, %d.0f}},' % ((k, d) + m) for k, _, d, m in CARDS] + ["};"]
    b64 = base64.b64encode(data).decode("ascii")
    L += ["/** The page as a PNG (%d bytes), in base64 (pc/ui/uirewards.cpp decodes it). */" % len(data), "const char kPcUiRewardPng[] ="]
    L += ['    "%s"' % b64[i:i + 112] + (";" if i + 112 >= len(b64) else "") for i in range(0, len(b64), 112)]
    with open(INC, "w", newline="\n") as f:
        f.write("\n".join(L) + "\n")


FOLDER = {"sign": "signs", "mark": "marks", "frame": "frames", "banner": "banners", "stripe": "banners", "plate": "nameplates",
          "card": "cards"}


def write_svgs():
    """The website's files: [(path, what it is)]."""
    names = dict([(k, n) for k, n in PLATES + MARKS] + [(k[0], k[1]) for k in CARDS] + [(f[0], f[1]) for f in FRAMES]
                 + [(k, v[0]) for k, v in BANNERS.items()])
    says = {"sign": "the %s trail sign", "mark": "the %s name mark", "frame": "the %s level frame", "banner": "the %s banner",
            "stripe": "the %s banner as a stripe (one repeat)", "plate": "the %s nameplate (nine slices of 40)",
            "card": "the %s loading card's border (nine slices of 72)"}
    words = {"green": "green circle", "blue": "blue square", "black": "black diamond", "double": "double black diamond"}
    made = []
    for kind, pid, shapes, w, h in pictures():
        if kind == "crest":
            path, what, W, H = "art/crest.svg", "Last Chair's crest (every achievement; its ribbon is for the date)", 200, 250
        else:
            path = "art/%s/%s%s.svg" % (FOLDER[kind], pid, "-stripe" if kind == "stripe" else "")
            what = says[kind] % names.get(pid, words.get(pid))
            W, H = (100, 100) if kind == "frame" else (w, h)
        if kind == "banner":
            shapes, w, W = banner(pid), 768, 768
        text = R.svg(unit(shapes, w, h), W, H).replace(' preserveAspectRatio="none"', ' preserveAspectRatio="xMaxYMid slice"'
                                                       if kind == "banner" else "")
        full = os.path.join(R.WWW, path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "w", newline="\n") as f:
            f.write(text)
        made.append((path, what))
    return made


def check():
    """Every picture reward of the hub's list is drawn here, under the same id and name."""
    with open(os.path.join(R.FORK, "tools", "online", "ssx3hub", "achievements.json"), encoding="utf-8") as f:
        todo, want = [json.load(f)], set()
    while todo:
        o = todo.pop()
        if isinstance(o, dict) and "kind" in o and "id" in o:
            want.add((o["kind"], o["id"], o["name"]))
        todo += list(o.values()) if isinstance(o, dict) else o if isinstance(o, list) else []
    have = {("banner", k, v[0]) for k, v in BANNERS.items()} | {("nameplate", k, n) for k, n in PLATES}
    have |= {("frame", f[0], f[1]) for f in FRAMES} | {("mark", k, n) for k, n in MARKS} | {("card", k[0], k[1]) for k in CARDS}
    want = {w for w in want if w[0] not in ("title", "trail")}
    if want != have:
        sys.exit("make_rewards: achievements.json and the art differ: %s" % sorted(want ^ have))
    return len(want)


def main():
    arg = lambda k: sys.argv[sys.argv.index(k) + 1] if k in sys.argv else ""
    only = arg("--only")
    rewards = check()
    rects, page, ph = page_of(sprites(only))
    data = R.png(page, R.PAGE_W, ph)
    if arg("--sheet"):
        with open(arg("--sheet"), "wb") as f:
            f.write(data)
    if only:
        return
    write_inc(rects, ph, data)
    made = write_svgs()
    print(f"make_rewards: {rewards} rewards; {len(made)} SVGs in {R.WWW}/art; {len(rects)} sprites in a {R.PAGE_W} x {ph} page ({len(data)} bytes of "
          f"PNG) in {INC}")
    if "--art-list" in sys.argv:
        print("\n".join(f"- `{p}`: original (round ACART): {w}." for p, w in made))


if __name__ == "__main__":
    main()
