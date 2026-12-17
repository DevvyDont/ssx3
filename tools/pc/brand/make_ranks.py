#!/usr/bin/env python3
"""Round R5A (docs/online/RANKED.md 3.1, 5.5): SSX3+'s rank badges, level frames and banner colours, original art.

One source for the game and the website: every picture is a list of flat shapes (polygons, filled with a colour or a
two-stop linear gradient) drawn here, and written out twice from the same numbers:
  - the website's SVGs: web/src/Ssx3Web/wwwroot/art/ranks/<id>.svg, art/frames/<id>.svg, art/banners/<id>.svg
    (each listed in web/ART.md: --art-list prints the lines);
  - the game's sprites: rasterized here (16 sub-rows a pixel, exact coverage across) at the sizes the hub draws them,
    packed into one RGBA page, stored as a base64 PNG inside pc/ui/uiart.inc with the sprites' rects, the frames'
    fallback colours and the banners' colours, which the game draws as a gradient (pc/ui/uiassets.cpp puts the page in
    the atlas's rows 2048-2559).
No game art, no Electronic Arts art, no fonts: shapes only (the numbers and words beside them are the UI's own text).
Deterministic: the same script writes the same bytes. Python's standard library only.

    python3 -I tools/pc/brand/make_ranks.py [--sheet OUT.png] [--art-list]

The ranks (RANKED.md 3.1): Bronze, Silver, Gold, Platinum, Diamond, each with divisions I, II, III, and Champion: a
pointy-top hexagon in the tier's metal (a light left half and a darker right half around a plate), the tier's emblem
(one, two, three peaks; Platinum's three under a sun; Diamond's gem; Champion's crown of peaks and star) so the tier
reads by shape as well as colour, and three pips that fill with the division (I one, II two, III three: round LM, the
divisions count upward, III the tier's best; the pictures are R5A's, only their numerals moved). "Unranked" is
a hollow hexagon (placement, locked, none).
The frames (RANKED.md 5.5): a flat-top hexagon (points left and right, as the hub's level slot) whose middle stays
dark for the level's white number; plain below level 10, then Powder, Ice, Glacier, Aurora, Summit, Storm, Avalanche,
Cornice, Couloir and Peak, each with its own rim and one mark that changes its outline; "star" is a level pip past 100.
The banners (RANKED.md 5.5): 0-5 the hub's six slot colours (pc/net/colours.cpp), 6-9 at levels 15, 25, 35, 45.
"""

import base64
import math
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
FORK = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
WWW = os.path.join(FORK, "web", "src", "Ssx3Web", "wwwroot")
INC = os.path.join(FORK, "pc", "ui", "uiart.inc")


# ---- colours ---------------------------------------------------------------------------------------------------------

def rgb(h, a=1.0):
    """'#RRGGBB' (and an alpha 0..1) -> (r, g, b, a) in 0..1."""
    return (int(h[1:3], 16) / 255.0, int(h[3:5], 16) / 255.0, int(h[5:7], 16) / 255.0, a)


def hexof(c):
    return "#%02X%02X%02X" % tuple(int(round(v * 255)) for v in c[:3])


def abgr(h):
    """'#RRGGBB' -> the hub's 0xAABBGGRR (opaque)."""
    r, g, b = int(h[1:3], 16), int(h[3:5], 16), int(h[5:7], 16)
    return 0xFF000000 | (b << 16) | (g << 8) | r


# ---- shapes (unit square, y down) ---------------------------------------------------------------------------------

class Shape:
    """Subpaths (lists of points, even-odd) and a paint: a colour, or ("lin", x0, y0, c0, x1, y1, c1)."""

    def __init__(self, paths, paint):
        self.paths = [list(p) for p in paths]
        self.paint = paint


def hexagon(cx, cy, r, flat):
    """A regular hexagon of circumradius r: flat (points left and right) or pointy (points up and down)."""
    start = 0.0 if flat else 90.0
    return [(cx + r * math.cos(math.radians(start + 60 * i)), cy + r * math.sin(math.radians(start + 60 * i)))
            for i in range(6)]


def circle(cx, cy, r, n=40):
    return [(cx + r * math.cos(2 * math.pi * i / n), cy + r * math.sin(2 * math.pi * i / n)) for i in range(n)]


def star(cx, cy, ro, ri, n=5, rot=-90.0):
    pts = []
    for i in range(2 * n):
        a = math.radians(rot + 180.0 * i / n)
        r = ro if i % 2 == 0 else ri
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def lerp(p, q, t):
    return (p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)


def fill(pts, colour):
    return Shape([pts], colour)


def ring(outer, inner, paint):
    return Shape([outer, inner], paint)


def vgrad(top, bottom, y0=0.0, y1=1.0):
    return ("lin", 0.5, y0, rgb(top) if isinstance(top, str) else top, 0.5, y1,
            rgb(bottom) if isinstance(bottom, str) else bottom)


def hgrad(left, right, x0=0.0, x1=1.0):
    return ("lin", x0, 0.5, rgb(left), x1, 0.5, rgb(right))


def peak(apex, base_l, base_r, lit, shade, split=0.08):
    """A two-tone peak: the lit left face and the shaded right face meet on the line from the apex down."""
    mid = (apex[0] + split * (base_r[0] - base_l[0]), base_l[1])
    return [fill([apex, base_l, mid], lit), fill([apex, mid, base_r], shade)]


# ---- the ranks ------------------------------------------------------------------------------------------------------

# Each tier's metal: the bevel's light and dark halves, the outline, the plate (top, bottom), the emblem (lit, shade).
METALS = {
    "bronze": dict(light="#F2B27C", mid="#C8803C", edge="#4A2408", plate=("#9A5A26", "#5E3210"),
                   emblem=("#FFE2C4", "#F0B888")),
    "silver": dict(light="#F4F8FC", mid="#B4C0CC", edge="#2E3A48", plate=("#7A8898", "#46525F"),
                   emblem=("#FFFFFF", "#D6DEE6")),
    "gold": dict(light="#FFE88E", mid="#E8B42C", edge="#5A3E04", plate=("#B8860E", "#6E4C04"),
                 emblem=("#FFF6D0", "#FFE08A")),
    "platinum": dict(light="#DCFFF8", mid="#8ED8D0", edge="#1E4E4C", plate=("#4AA29C", "#22605C"),
                     emblem=("#F2FFFD", "#BFF2EA")),
    "diamond": dict(light="#DCF0FF", mid="#6CB4F4", edge="#123C6E", plate=("#3A78C8", "#1A4282"),
                    emblem=("#FFFFFF", "#BFE2FF")),
    "champion": dict(light="#FFB27C", mid="#FF6A22", edge="#5A1A02", plate=("#D8480E", "#7A2404"),
                     emblem=("#FFF6E8", "#FFD9B8"), rim="#F5C83C"),
}
TIERS = ("bronze", "silver", "gold", "platinum", "diamond")
DIVISIONS = (1, 2, 3)                   # I, II, III (round LM: I is the tier's first 100 RP, III its best)
BADGE_R = 0.46                          # the badge's circumradius in its square (pointy-top: 0.92 tall)


def emblem(tier, lit, shade):
    """The tier's emblem on the plate (its middle at 0.5, 0.47)."""
    b = 0.585                           # the peaks' base line
    if tier == "bronze":
        return peak((0.5, 0.30), (0.35, b), (0.65, b), lit, shade)
    if tier == "silver":
        return (peak((0.40, 0.385), (0.28, b), (0.52, b), lit, shade)
                + peak((0.565, 0.30), (0.41, b), (0.72, b), lit, shade))
    if tier in ("gold", "platinum", "champion"):
        out = []
        if tier == "platinum":           # a sun behind the middle peak
            out.append(fill(circle(0.5, 0.315, 0.075), rgb("#FFFFFF", 0.55)))
        top = 0.27 if tier != "champion" else 0.33
        out += peak((0.355, 0.40), (0.255, b), (0.465, b), lit, shade)
        out += peak((0.645, 0.40), (0.535, b), (0.745, b), lit, shade)
        out += peak((0.5, top), (0.365, b), (0.635, b), lit, shade)
        if tier == "champion":           # the star over the crown of peaks
            out.append(fill(star(0.5, 0.235, 0.072, 0.031), rgb("#FFE27A")))
        return out
    # diamond: a cut gem (its table, crown and pavilion as facets)
    t0, t1, c0, c1, y0, y1, yb = 0.415, 0.585, 0.315, 0.685, 0.305, 0.385, 0.60
    return [fill([(t0, y0), (t1, y0), (c1, y1), (c0, y1)], lit),
            fill([(c0, y1), (0.5, y1), (0.5, yb)], lit),
            fill([(0.5, y1), (c1, y1), (0.5, yb)], shade),
            fill([(t0, y0), (0.5, y0), (0.44, y1), (c0, y1)], rgb("#FFFFFF", 0.55))]


def badge(tier, division):
    """A rank badge: tier in METALS (or "unranked"), division 1 / 2 / 3 (0: none, Champion)."""
    cx, cy, r = 0.5, 0.5, BADGE_R
    if tier == "unranked":
        return [ring(hexagon(cx, cy, r, False), hexagon(cx, cy, r * 0.84, False), rgb("#8AA4BA")),
                fill(hexagon(cx, cy, r * 0.84, False), rgb("#0C2236", 0.55)),
                fill(hexagon(cx, cy, r * 0.30, False), rgb("#8AA4BA", 0.8))]
    m = METALS[tier]
    out = [fill(hexagon(cx, cy, r, False), rgb(m.get("rim", m["edge"])))]
    if "rim" in m:                      # Champion: a gold rim, then the dark edge inside it
        out.append(fill(hexagon(cx, cy, r * 0.93, False), rgb(m["edge"])))
    rb = r * (0.86 if "rim" in m else 0.92)
    bevel = hexagon(cx, cy, rb, False)
    out.append(fill(bevel, rgb(m["mid"])))
    # the bevel's light half: the top vertex, the left side, the bottom vertex (pointy-top: 0 is the bottom, 3 the top)
    out.append(fill([bevel[3], bevel[2], bevel[1], bevel[0]], rgb(m["light"])))
    rp = rb * 0.76
    out.append(fill(hexagon(cx, cy, rp, False), vgrad(m["plate"][0], m["plate"][1], cy - rp, cy + rp)))
    lit, shade = rgb(m["emblem"][0]), rgb(m["emblem"][1])
    out += emblem(tier, lit, shade)
    if division:                        # three pips, filled with the division: I one, II two, III three
        on = division
        for i in range(3):
            px, py, s = 0.4 + 0.1 * i, 0.685, 0.034
            pip = [(px, py - s), (px + s, py), (px, py + s), (px - s, py)]
            out.append(fill(pip, lit if i < on else rgb("#000000", 0.38)))
    return out


# ---- the frames -----------------------------------------------------------------------------------------------------

FRAME_R = 0.4                           # the hexagon's circumradius in its square (the square is 2.5 radii)
# Each frame: its face (top, bottom: dark, for the white level number), its rim, and the fallback colours the hub draws
# without the art (its hexagon's fill and line, RANKED 5.5's words in the comments).
FRAMES = [
    ("plain", "Plain", 1, dict(face=("#165286", "#0E3A62"), rim="#78D6F5")),             # levels 1-9
    ("powder", "Powder", 10, dict(face=("#1E5A8E", "#123C66"), rim="#E4F4FF")),          # pale blue
    ("ice", "Ice", 20, dict(face=("#0F5470", "#09344A"), rim="#7FE6FF")),                # cyan, faceted
    ("glacier", "Glacier", 30, dict(face=("#0C2E66", "#061A40"), rim="#4C9AF6")),        # deep blue, double edge
    ("aurora", "Aurora", 40, dict(face=("#22265E", "#14163C"), rim="#7DF5B8")),          # green to violet
    ("summit", "Summit", 50, dict(face=("#15304E", "#0C1E34"), rim="#FF6A22")),          # SSX3+ orange
    ("storm", "Storm", 60, dict(face=("#22203E", "#141228"), rim="#9A8AEC")),            # violet, a bolt
    ("avalanche", "Avalanche", 70, dict(face=("#3A1A2A", "#22101A"), rim="#F2F6FA")),    # white, falling blocks
    ("cornice", "Cornice", 80, dict(face=("#12383A", "#0A2224"), rim="#CDEFE6")),        # a snow lip overhanging
    ("couloir", "Couloir", 90, dict(face=("#341634", "#200C20"), rim="#EB6EC8")),        # a chute through rock
    ("peak", "Peak", 100, dict(face=("#132848", "#0A1830"), rim="#FFFFFF")),             # white with a star
]


def frame(fid):
    cx, cy, R = 0.5, 0.5, FRAME_R
    spec = dict((f[0], f[3]) for f in FRAMES)[fid]
    face = hexagon(cx, cy, R * 0.78, True)
    top = cy - R * math.sqrt(3) / 2     # the top edge's y
    bot = cy + R * math.sqrt(3) / 2
    out = []
    pre = []                            # marks behind the frame
    post = []                           # marks over it
    rim_paint = rgb(spec["rim"])
    inner = None                        # an inner line (colour) inside the rim
    rim_in = 0.78
    if fid == "plain":
        rim_in = 0.83
    elif fid == "powder":
        inner = rgb("#9CCBE3")
        rim_paint = vgrad("#FFFFFF", "#BFE3F2", top, bot)
        for x, r in ((0.395, 0.052), (0.5, 0.066), (0.605, 0.052)):    # powder heaped on the top edge
            post.append(fill(circle(x, top + 0.006, r), rgb("#F4FBFF")))
        post.append(fill([(0.33, top + 0.004), (0.67, top + 0.004), (0.67, top + 0.03), (0.33, top + 0.03)],
                         rgb("#F4FBFF")))
    elif fid == "ice":
        v_out = hexagon(cx, cy, R, True)
        v_in = hexagon(cx, cy, R * 0.78, True)
        for i in range(6):              # twelve facets, light and dark in turn
            j = (i + 1) % 6
            mo, mi = lerp(v_out[i], v_out[j], 0.5), lerp(v_in[i], v_in[j], 0.5)
            post.append(fill([v_out[i], mo, mi, v_in[i]], rgb("#C8F6FF" if i % 2 else "#4CC8EA")))
            post.append(fill([mo, v_out[j], v_in[j], mi], rgb("#4CC8EA" if i % 2 else "#C8F6FF")))
        for s in (1, -1):               # shards at the left and right points
            x0 = cx + s * R
            pre.append(fill([(x0 - s * 0.04, cy - 0.05), (x0 + s * 0.085, cy), (x0 - s * 0.04, cy + 0.05)],
                            rgb("#9FEFFF")))
    elif fid == "glacier":
        rim_paint = vgrad("#6AB0FF", "#2A6ED0", top, bot)
        post.append(ring(hexagon(cx, cy, R * 0.90, True), hexagon(cx, cy, R * 0.85, True),
                         vgrad(spec["face"][0], spec["face"][0], top, bot)))
        inner = rgb("#B8DAFF")
    elif fid == "aurora":
        rim_paint = hgrad("#7DF5B8", "#B18CFF", cx - R, cx + R)
        upper, lower = [], []           # a ribbon draped over the top edge, its ends tapered
        for i in range(17):
            u = i / 16
            x = 0.20 + 0.60 * u
            mid = top + 0.012 * math.sin(u * 2 * math.pi * 1.5)
            half = 0.04 * math.sin(math.pi * u) ** 0.7
            upper.append((x, mid - half))
            lower.append((x, mid + half))
        post.append(Shape([upper + lower[::-1]], ("lin", 0.2, 0.5, rgb("#A6FFD2"), 0.8, 0.5, rgb("#CDB6FF"))))
        inner = rgb("#E6FFF4", 0.55)
    elif fid == "summit":
        rim_paint = vgrad("#FF8A42", "#E04E0E", top, bot)
        apex, bl, br = (0.5, top - 0.135), (0.355, top + 0.03), (0.645, top + 0.03)
        pre += peak(apex, bl, br, rgb("#FF7A30"), rgb("#C8400A"))
        cap = 0.42                      # its snow cap
        post.append(fill([apex, lerp(apex, bl, cap), lerp(apex, (0.52, bl[1]), cap * 0.8), lerp(apex, br, cap)],
                         rgb("#FFF4EA")))
        inner = rgb("#FFC8A0", 0.7)
    elif fid == "storm":
        rim_paint = vgrad("#B0A2FF", "#5E4EB8", top, bot)
        x0 = cx + R * 0.62              # a bolt down the right side
        bolt = [(x0 + 0.02, top - 0.07), (x0 - 0.06, cy + 0.01), (x0 + 0.005, cy + 0.01), (x0 - 0.045, bot + 0.07),
                (x0 + 0.075, cy - 0.03), (x0 + 0.01, cy - 0.03), (x0 + 0.075, top - 0.07)]
        post.append(fill([(p[0] + 0.012, p[1] + 0.012) for p in bolt], rgb("#141228", 0.8)))
        post.append(fill(bolt, rgb("#FFC23D")))
        inner = rgb("#D6CCFF", 0.6)
    elif fid == "avalanche":
        inner = rgb("#E8483A")
        for (x, y, s, a) in ((0.34, bot + 0.01, 0.07, 20), (0.465, bot + 0.06, 0.058, -15),
                             (0.59, bot + 0.02, 0.075, 35), (0.71, bot + 0.065, 0.05, 5)):
            sq = [(x + s * math.cos(math.radians(a + 90 * k + 45)), y + s * math.sin(math.radians(a + 90 * k + 45)))
                  for k in range(4)]
            post.append(fill([(px + 0.01, py + 0.012) for px, py in sq], rgb("#22101A", 0.7)))
            post.append(fill(sq, rgb("#F2F6FA")))
            post.append(fill([sq[0], sq[1], (x, y)], rgb("#B8C8D6")))
    elif fid == "cornice":
        rim_paint = vgrad("#F4FFFC", "#4FA894", top, bot)
        lip = [(0.30, top - 0.01), (0.54, top - 0.075), (0.74, top - 0.06), (0.86, top - 0.005), (0.82, top + 0.045),
               (0.75, top + 0.012), (0.64, top + 0.028), (0.30, top + 0.03)]
        post.append(fill(lip, rgb("#F4FFFC")))
        post.append(fill([(0.86, top - 0.005), (0.82, top + 0.045), (0.75, top + 0.012), (0.80, top + 0.004)],
                         rgb("#9AD8C8")))
        inner = rgb("#4FA894")
    elif fid == "couloir":
        rim_paint = vgrad("#5A6070", "#2E323C", top, bot)
        for y0, y1 in ((top - 0.05, top + R * 0.25), (bot - R * 0.25, bot + 0.05)):    # the chute through the rock
            post.append(fill([(0.46, y0), (0.54, y0), (0.535, y1), (0.465, y1)], rgb("#F4F8FC")))
        inner = rgb("#EB6EC8")
    elif fid == "peak":
        rim_paint = vgrad("#FFFFFF", "#FFE7A0", top, bot)
        inner = rgb("#F5C83C")
        post.append(fill(star(0.5, top + 0.005, 0.105, 0.045), rgb("#8A6410")))
        post.append(fill(star(0.5, top - 0.004, 0.092, 0.039), rgb("#FFD24A")))
    # the frame: a dark edge for any background, the rim, the face, its inner line, the marks
    out += pre
    out.append(fill(hexagon(cx, cy, R * 1.045, True), rgb("#04141E", 0.7)))
    out.append(ring(hexagon(cx, cy, R, True), hexagon(cx, cy, R * rim_in, True), rim_paint))
    out.append(fill(hexagon(cx, cy, R * rim_in, True), vgrad(spec["face"][0], spec["face"][1], top, bot)))
    if inner:
        out.append(ring(hexagon(cx, cy, R * rim_in, True), hexagon(cx, cy, R * (rim_in - 0.045), True), inner))
    out += post
    del face
    return out


def star_pip():
    """A level pip past 100 (RANKED 5.5: a star every 10 levels)."""
    return [fill(star(0.5, 0.54, 0.46, 0.2), rgb("#8A6410")), fill(star(0.5, 0.5, 0.42, 0.18), rgb("#FFD24A"))]


# ---- the banners ----------------------------------------------------------------------------------------------------

BANNERS = [                             # (left, right): 0-5 the slot colours, 6-9 at levels 15, 25, 35, 45
    ("#46A0FF", "#46A0FF"), ("#50E010", "#50E010"), ("#FF9600", "#FF9600"), ("#EB6EC8", "#EB6EC8"),
    ("#F5E63C", "#F5E63C"), ("#00D7D7", "#00D7D7"),
    ("#FF8638", "#EB6EC8"), ("#9FE8FF", "#3E8CF0"), ("#7DF5B8", "#B18CFF"), ("#F5C83C", "#FFF4C8"),
]


def banner(i):
    left, right = BANNERS[i]
    return [fill([(0, 0), (1, 0), (1, 1), (0, 1)], hgrad(left, right))]


# ---- SVG ------------------------------------------------------------------------------------------------------------

def num(v):
    s = "%.2f" % v
    s = s.rstrip("0").rstrip(".") if "." in s else s
    return "0" if s in ("-0", "") else s


def colour_attr(c, name):
    out = f'{name}="{hexof(c)}"'
    if c[3] < 0.999:
        out += f' {name}-opacity="{num(c[3])}"'
    return out


def svg(shapes, w=100, h=100, title=""):
    defs, body = [], []
    for k, s in enumerate(shapes):
        d = " ".join("M" + " ".join(f"{num(x * w)} {num(y * h)}" for x, y in p) + "Z" for p in s.paths)
        if isinstance(s.paint, tuple) and s.paint and s.paint[0] == "lin":
            _, x0, y0, c0, x1, y1, c1 = s.paint
            defs.append(f'<linearGradient id="g{k}" gradientUnits="userSpaceOnUse" x1="{num(x0 * w)}" '
                        f'y1="{num(y0 * h)}" x2="{num(x1 * w)}" y2="{num(y1 * h)}"><stop offset="0" '
                        f'{colour_attr(c0, "stop-color")}/><stop offset="1" {colour_attr(c1, "stop-color")}/>'
                        f'</linearGradient>')
            paint = f'fill="url(#g{k})"'
        else:
            if s.paint[3] <= 0.0:
                continue
            paint = colour_attr(s.paint, "fill")
        rule = ' fill-rule="evenodd"' if len(s.paths) > 1 else ""
        body.append(f'<path d="{d}" {paint}{rule}/>')
    head = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}"'
            + (' preserveAspectRatio="none"' if w != h else "") + ">")
    t = f"<title>{title}</title>" if title else ""
    return head + t + ("<defs>" + "".join(defs) + "</defs>" if defs else "") + "".join(body) + "</svg>\n"


# ---- the rasterizer -------------------------------------------------------------------------------------------------

SUB = 16                                # sub-rows a pixel row


def paint_at(paint, x, y):
    if paint[0] != "lin":
        return paint
    _, x0, y0, c0, x1, y1, c1 = paint
    dx, dy = x1 - x0, y1 - y0
    t = ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy)
    t = 0.0 if t < 0 else 1.0 if t > 1 else t
    return tuple(c0[k] + (c1[k] - c0[k]) * t for k in range(4))


def coverage(paths, w, h, sx, sy):
    """Each pixel's covered share (even-odd) of the subpaths scaled by (sx, sy): {row: [w floats]}."""
    edges = []
    for p in paths:
        for i in range(len(p)):
            (xa, ya), (xb, yb) = p[i], p[(i + 1) % len(p)]
            if ya != yb:
                edges.append((xa * sx, ya * sy, xb * sx, yb * sy))
    if not edges:
        return {}
    ymin = max(0, int(math.floor(min(min(e[1], e[3]) for e in edges))))
    ymax = min(h - 1, int(math.ceil(max(max(e[1], e[3]) for e in edges))))
    rows = {}
    for row in range(ymin, ymax + 1):
        acc = [0.0] * (w + 2)
        diff = [0.0] * (w + 2)
        for k in range(SUB):
            y = row + (k + 0.5) / SUB
            xs = []
            for xa, ya, xb, yb in edges:
                if (ya <= y < yb) or (yb <= y < ya):
                    xs.append(xa + (y - ya) * (xb - xa) / (yb - ya))
            xs.sort()
            for j in range(0, len(xs) - 1, 2):
                a, b = max(0.0, xs[j]), min(float(w), xs[j + 1])
                if b <= a:
                    continue
                ia, ib = int(a), int(b)
                if ia == ib:
                    acc[ia] += b - a
                    continue
                acc[ia] += ia + 1 - a
                if ib < w:
                    acc[ib] += b - ib
                diff[ia + 1] += 1.0
                diff[ib] -= 1.0
        run = 0.0
        out = [0.0] * w
        any_ = False
        for x in range(w):
            run += diff[x]
            v = (acc[x] + run) / SUB
            if v > 0.0:
                out[x] = 1.0 if v > 1.0 else v
                any_ = True
        if any_:
            rows[row] = out
    return rows


def raster(shapes, w, h):
    """The shapes as w x h premultiplied RGBA floats, then straight RGBA bytes (transparent texels take their
    neighbours' colour, so the game's bilinear filter draws no dark fringe)."""
    px = [[0.0, 0.0, 0.0, 0.0] for _ in range(w * h)]
    for s in shapes:
        if s.paint[0] != "lin" and s.paint[3] <= 0.0:
            continue
        for row, cov in coverage(s.paths, w, h, w, h).items():
            for x in range(w):
                c = cov[x]
                if c <= 0.0:
                    continue
                col = paint_at(s.paint, (x + 0.5) / w, (row + 0.5) / h)
                a = col[3] * c
                p = px[row * w + x]
                for k in range(3):
                    p[k] = col[k] * a + p[k] * (1.0 - a)
                p[3] = a + p[3] * (1.0 - a)
    out = bytearray(w * h * 4)
    known = [False] * (w * h)
    for i, p in enumerate(px):
        if p[3] > 0.0:
            out[4 * i:4 * i + 4] = bytes([min(255, int(round(p[k] / p[3] * 255))) for k in range(3)]
                                         + [min(255, int(round(p[3] * 255)))])
            known[i] = True
    for _ in range(2):                  # the fringe: two rings of transparent texels take a neighbour's colour
        grow = []
        for y in range(h):
            for x in range(w):
                i = y * w + x
                if known[i]:
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h and known[ny * w + nx]:
                        j = ny * w + nx
                        grow.append((i, out[4 * j:4 * j + 3]))
                        break
        for i, c in grow:
            out[4 * i:4 * i + 3] = c
            known[i] = True
    return out


def png(rgba, w, h):
    """An RGBA PNG (filter 0 on every row: the smallest here, the art being flat)."""
    raw = b"".join(b"\x00" + bytes(rgba[y * w * 4:(y + 1) * w * 4]) for y in range(h))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


# ---- the sprites, the page and pc/ui/uiart.inc --------------------------------------------------------------------

# The hub draws a frame in a square 2.5 radii wide around its hexagon, a badge in a square as tall as the badge, both
# at many sizes (canvas units: 1 a pixel at 1080 lines): each picture at the sizes below, the hub picking the
# smallest at least as large as its draw (pc/ui/uiassets.cpp PcUiArt), so the atlas's bilinear filter never shrinks
# one more than 2x.
FRAME_SIZES = (30, 60, 120)             # pixels: hexagon radii 12, 24, 48
BADGE_SIZES = (32, 64)
STAR_SIZES = (16, 32)
PAGE_W = 1024


def pictures():
    """[(id, shapes, sizes)] in the page's order."""
    out = [(f"frame-{f[0]}", frame(f[0]), [(s, s) for s in FRAME_SIZES]) for f in FRAMES]
    out += [(f"badge-{t}-{d}", badge(t, d), [(s, s) for s in BADGE_SIZES]) for t in TIERS for d in DIVISIONS]
    out += [("badge-champion", badge("champion", 0), [(s, s) for s in BADGE_SIZES]),
            ("badge-unranked", badge("unranked", 0), [(s, s) for s in BADGE_SIZES]),
            ("star", star_pip(), [(s, s) for s in STAR_SIZES])]
    out += [(f"banner-{i}", banner(i), []) for i in range(len(BANNERS))]    # (the game draws its colours)
    return out


def pack(items):
    """Shelf packing, tallest first, 1 texel apart: [(id, w, h, x, y)], the page's height."""
    order = sorted(items, key=lambda it: (-it[2], it[0], -it[1]))
    x = y = shelf = 0
    out = []
    for name, w, h in order:
        if x + w > PAGE_W:
            x, y, shelf = 0, y + shelf + 2, 0
        out.append((name, w, h, x, y))
        x += w + 2
        shelf = max(shelf, h)
    return out, y + shelf


def write_inc(rects, page_h, data):
    lines = ["// pc/ui/uiart.inc: GENERATED by tools/pc/brand/make_ranks.py (round R5A; RANKED.md 3.1, 5.5): SSX3+'s",
             "// rank badges, level frames and banners, original art (shapes only). Do not edit: run the script.",
             "// The page: %d x %d RGBA (a PNG), put in pc/ui's atlas at row 2048 (pc/ui/uiassets.cpp)." % (
                 PAGE_W, page_h), ""]
    lines.append("const int kPcUiArtPageW = %d, kPcUiArtPageH = %d;" % (PAGE_W, page_h))
    lines.append("/** The sprites: id, rect in the page (x, y, w, h). */")
    lines.append("const struct PcUiArtRect { const char* id; short x, y, w, h; } kPcUiArtRects[] = {")
    for name, w, h, x, y in sorted(rects, key=lambda r: (r[0], r[1])):
        lines.append('    {"%s", %d, %d, %d, %d},' % (name, x, y, w, h))
    lines.append("};")
    lines.append("/** Each frame's id, name, level and fallback colours (fill, line; 0xAABBGGRR) without the art. */")
    lines.append("const struct PcUiArtFrame { const char* id; const char* name; int level; unsigned int fill, line; }")
    lines.append("    kPcUiArtFrames[] = {")
    for fid, name, level, spec in FRAMES:
        lines.append('    {"%s", "%s", %d, 0x%08Xu, 0x%08Xu},' % (fid, name, level, abgr(spec["face"][0]),
                                                                   abgr(spec["rim"])))
    lines.append("};")
    lines.append("/** The banners' colours (left, right; 0xAABBGGRR): 0-5 the slot colours, 6-9 at levels 15-45. */")
    lines.append("const unsigned int kPcUiArtBanners[][2] = {")
    for left, right in BANNERS:
        lines.append("    {0x%08Xu, 0x%08Xu}," % (abgr(left), abgr(right)))
    lines.append("};")
    b64 = base64.b64encode(data).decode("ascii")
    lines.append("/** The page as a PNG (%d bytes), in base64 (pc/ui/uiassets.cpp decodes it). */" % len(data))
    lines.append("const char kPcUiArtPng[] =")
    for i in range(0, len(b64), 112):
        lines.append('    "%s"' % b64[i:i + 112] + (";" if i + 112 >= len(b64) else ""))
    with open(INC, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def write_svgs():
    made = []
    os.makedirs(os.path.join(WWW, "art", "ranks"), exist_ok=True)
    os.makedirs(os.path.join(WWW, "art", "frames"), exist_ok=True)
    os.makedirs(os.path.join(WWW, "art", "banners"), exist_ok=True)
    for name, shapes, _ in pictures():
        kind, rest = name.split("-", 1) if "-" in name else (name, "")
        if kind == "badge":
            path, w, h = f"art/ranks/{rest}.svg", 100, 100
        elif kind == "frame":
            path, w, h = f"art/frames/{rest}.svg", 100, 100
        elif kind == "star":
            path, w, h = "art/frames/star.svg", 100, 100
        else:
            path, w, h = f"art/banners/{rest}.svg", 400, 8
        with open(os.path.join(WWW, path), "w", newline="\n") as f:
            f.write(svg(shapes, w, h))
        made.append((path, name))
    return made


def art_lines(made):
    """web/ART.md's lines for the SVGs (the paragraph above them names the script and the licence)."""
    names = {t: t.capitalize() for t in TIERS + ("champion",)}
    frames = {f[0]: f[1] for f in FRAMES}
    out = []
    for path, name in made:
        kind, _, what = name.partition("-")
        if kind == "badge":
            tier, _, div = what.partition("-")
            words = (f"the {names[tier]} {('I', 'II', 'III')[int(div) - 1]} rank badge" if div
                     else "the unranked badge (placement, none)" if tier == "unranked" else f"the {names[tier]} badge")
        elif kind == "frame":
            words = f"the {frames[what]} level frame"
        elif kind == "star":
            words = "the star past level 100"
        else:
            words = f"profile banner {what}"
        out.append(f"- `{path}`: original (round R5A): {words}.")
    return out


def main():
    sheet = None
    if "--sheet" in sys.argv:
        sheet = sys.argv[sys.argv.index("--sheet") + 1]
    made = write_svgs()
    items, rendered = [], {}
    for name, shapes, sizes in pictures():
        for w, h in sizes:
            key = f"{name}@{w}"
            items.append((key, w, h))
            rendered[key] = raster(shapes, w, h)
    rects, page_h = pack(items)
    page = bytearray(PAGE_W * page_h * 4)
    for key, w, h, x, y in rects:
        src = rendered[key]
        for yy in range(h):
            o = ((y + yy) * PAGE_W + x) * 4
            page[o:o + w * 4] = src[yy * w * 4:(yy + 1) * w * 4]
    data = png(page, PAGE_W, page_h)
    write_inc(rects, page_h, data)
    if sheet:
        with open(sheet, "wb") as f:
            f.write(data)
    print(f"make_ranks: {len(made)} SVGs in {WWW}/art; {len(rects)} sprites in a {PAGE_W} x {page_h} page "
          f"({len(data)} bytes of PNG) in {INC}")
    if "--art-list" in sys.argv:
        print("\n".join(art_lines(made)))


if __name__ == "__main__":
    main()
