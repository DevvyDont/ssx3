#!/usr/bin/env python3
"""Round WB5b (docs/online/WEB.md 6.8): the track illustrations, original, one per course of the hub's COURSES.

Every file is drawn here from shapes, in the style of art/tracks/generic.svg (a sky gradient, a mountain line, snow,
and a dashed orange route), with nothing taken from any disc: the peak sets the time of day (1 midday, 2 afternoon,
3 dusk), the course type the route's shape (a race's gates, Slopestyle's rails and kickers, Big Air's kicker and arc,
a Super Pipe's walls, Backcountry's trees, a Marathon's summit flag), and a seed from the track's slug the ridge.

    python3 -I web/tools/track_art.py            # writes src/Ssx3Web/wwwroot/art/tracks/<slug>.svg, prints ART.md's lines

The slug is the website's (Components/Site/TrackText.cs): the title in lower case, "&" as "and", apostrophes
dropped, any other run of non-alphanumerics as one "-". Deterministic: the same script writes the same bytes.
"""

import hashlib
import os
import random
import re
import sys

# (title, type, peak) in the hub's COURSES order (tools/online/ssx3hub/courses.py; a Marathon's title is its own).
COURSES = [
    ("Snow Jam", "race", 1), ("Metro-City", "race", 1), ("Ruthless Ridge", "race", 2), ("Intimidator", "race", 2),
    ("Gravitude", "race", 3), ("R&B", "slopestyle", 1), ("Style Mile", "slopestyle", 2), ("Kick Doubt", "slopestyle", 3),
    ("Crow's Nest", "bigair", 1), ("Launch Time", "bigair", 2), ("Much-2-Much", "bigair", 3),
    ("The Junction", "superpipe", 1), ("Schizophrenia", "superpipe", 2), ("Perpendiculous", "superpipe", 3),
    ("Happiness", "backcountry", 1), ("Ruthless", "backcountry", 2), ("The Throne", "backcountry", 3),
    ("Peak 1", "marathon", 1), ("Peak 2", "marathon", 2), ("All Peak", "marathon", 3),
]

W, H = 280, 240
ORANGE = "#FF6A22"
SNOW = "#F2FAFF"

# The time of day by peak: sky top and bottom, the far ridge, the near mountain, the snow's shade, the sun.
PALETTES = {
    1: dict(top="#1B6A9A", bottom="#7FC4E4", far="#5E9DC2", near="#3E7FA6", shade="#CFE6F3", sun="#FFFFFF", sun_r=12),
    2: dict(top="#1E5A84", bottom="#E8C48E", far="#6C8FA8", near="#3F6A8C", shade="#D6E2EC", sun="#FFE2A3", sun_r=16),
    3: dict(top="#28265A", bottom="#F08A4B", far="#5C4E86", near="#3B356A", shade="#DCCFE3", sun="#FFB46B", sun_r=22),
}


def slug(title):
    s = title.lower().replace("&", " and ").replace("'", "")
    return re.sub(r"[^a-z0-9]+", "-", s).strip("-")


def f(x):
    """A coordinate: one decimal at most, no trailing zeros."""
    return ("%.1f" % x).rstrip("0").rstrip(".")


def ridge(rng, y0, amp, n):
    """A ridge line's points across the width: N segments around Y0, AMP high."""
    pts = []
    for i in range(n + 1):
        x = W * i / n
        y = y0 - rng.uniform(0.2, 1.0) * amp * (1 if i % 2 else 0.45)
        pts.append((x, y))
    return pts


def poly(pts):
    return " ".join(f"{f(x)} {f(y)}" for x, y in pts)


def draw(title, kind, peak):
    key = slug(title)
    rng = random.Random(int.from_bytes(hashlib.sha256(key.encode()).digest()[:8], "big"))
    p = PALETTES[peak]
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}">',
           f"  <!-- Round WB5b (WEB.md 6.8): {title.replace('--', '-')}, original, drawn by web/tools/track_art.py. -->",
           "  <defs>",
           f'    <linearGradient id="sky" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{p["top"]}"/>'
           f'<stop offset="1" stop-color="{p["bottom"]}"/></linearGradient>',
           "  </defs>",
           f'  <rect width="{W}" height="{H}" fill="url(#sky)"/>']

    # The sun, low at dusk.
    sx = rng.uniform(30, 90) if rng.random() < 0.5 else rng.uniform(190, 250)
    sy = {1: 38, 2: 62, 3: 96}[peak] + rng.uniform(-8, 8)
    out.append(f'  <circle cx="{f(sx)}" cy="{f(sy)}" r="{p["sun_r"]}" fill="{p["sun"]}" opacity=".9"/>')

    # The far ridge, then the near mountain with its snow cap; higher on higher peaks.
    far = ridge(rng, 150 - peak * 6, 40 + peak * 10, rng.randint(5, 8))
    out.append(f'  <path d="M0 {H}V{f(far[0][1])}L{poly(far)}V{H}Z" fill="{p["far"]}"/>')
    px = rng.uniform(110, 190)
    py = {1: 62, 2: 48, 3: 34}[peak] + rng.uniform(-6, 6)
    left = (px - rng.uniform(110, 150), 170.0)
    right = (px + rng.uniform(110, 150), 165.0)
    shoulder_l = (px - rng.uniform(40, 60), py + rng.uniform(34, 50))
    shoulder_r = (px + rng.uniform(40, 60), py + rng.uniform(30, 46))
    out.append(f'  <path d="M{poly([left, shoulder_l, (px, py), shoulder_r, right])}V{H}H{f(left[0])}Z" '
               f'fill="{p["near"]}"/>')
    cap = [(px, py), (px + 22, py + 26), (px + 9, py + 22), (px, py + 32), (px - 10, py + 21), (px - 24, py + 28)]
    out.append(f'  <path d="M{poly(cap)}Z" fill="{SNOW}"/>')

    if key == "metro-city":                    # a city below the mountain
        x = 8.0
        while x < W - 20:
            w = rng.uniform(10, 18)
            h = rng.uniform(18, 46)
            out.append(f'  <rect x="{f(x)}" y="{f(178 - h)}" width="{f(w)}" height="{f(h + 8)}" fill="{p["far"]}" '
                       f'opacity=".85"/>')
            x += w + rng.uniform(2, 6)

    # The snow in front, with a shade line.
    a = rng.uniform(176, 192)
    b = rng.uniform(150, 166)
    out.append(f'  <path d="M0 {H}V{f(a)}Q{f(W * .3)} {f(a - 26)} {f(W * .55)} {f((a + b) / 2)}T{W} {f(b)}V{H}Z" '
               f'fill="{SNOW}"/>')
    out.append(f'  <path d="M0 {f(a + 18)}Q{f(W * .4)} {f(a - 2)} {W} {f(b + 30)}" fill="none" stroke="{p["shade"]}" '
               f'stroke-width="3"/>')

    route = f'fill="none" stroke="{ORANGE}" stroke-width="5" stroke-dasharray="10 8" stroke-linecap="round"'
    if kind == "race":
        x0 = px + rng.uniform(-6, 6)
        path = f"M{f(x0)} {f(py + 30)}q{f(-60 + rng.uniform(-10, 10))} 50 {f(-10)} 80t{f(-30)} 70t{f(-40)} 70"
        out.append(f'  <path d="{path}" {route}/>')
        for gx, gy, c in ((x0 - 30, py + 70, ORANGE), (x0 - 6, py + 118, "#2F80C0"), (x0 - 52, py + 160, ORANGE)):
            out.append(f'  <path d="M{f(gx)} {f(gy)}v-16l11 5-11 5" fill="{c}" stroke="#16384C" stroke-width="1.2"/>')
    elif kind == "slopestyle":
        out.append(f'  <path d="M{f(px)} {f(py + 34)}C{f(px - 70)} 120 {f(px + 60)} 160 30 230" {route}/>')
        for kx, ky in ((px - 22, 132.0), (px - 4, 192.0)):
            out.append(f'  <path d="M{f(kx - 16)} {f(ky)}h32v-11z" fill="{SNOW}" stroke="{p["near"]}" '
                       f'stroke-width="2" stroke-linejoin="round"/>')
        rx, ry = px + 24, 166.0
        out.append(f'  <path d="M{f(rx)} {f(ry)}l46 -10" stroke="#16384C" stroke-width="4" stroke-linecap="round"/>')
        out.append(f'  <path d="M{f(rx + 6)} {f(ry - 1)}v10M{f(rx + 40)} {f(ry - 8)}v10" stroke="#16384C" '
                   f'stroke-width="2.5"/>')
    elif kind == "bigair":
        kx = rng.uniform(90, 120)
        out.append(f'  <path d="M{f(kx - 40)} 214Q{f(kx + 10)} 214 {f(kx + 30)} 176V214Z" fill="{SNOW}" '
                   f'stroke="{p["near"]}" stroke-width="2.5" stroke-linejoin="round"/>')
        out.append(f'  <path d="M{f(kx - 90)} 150Q{f(kx - 40)} 214 {f(kx + 30)} 176Q{f(kx + 100)} 70 {f(kx + 160)} 200" '
                   f'{route}/>')
    elif kind == "superpipe":
        top, bot = 132.0, 236.0
        out.append(f'  <path d="M{f(px - 34)} {f(top)}L30 {f(bot)}H250L{f(px + 34)} {f(top)}Z" fill="{p["shade"]}"/>')
        out.append(f'  <path d="M{f(px - 20)} {f(top)}Q{f(px - 10)} {f(top + 6)} {f(px)} {f(top + 6)}T{f(px + 20)} '
                   f'{f(top)}L200 {f(bot)}Q140 200 80 {f(bot)}Z" fill="{SNOW}"/>')
        out.append(f'  <path d="M{f(px - 22)} {f(top + 4)}L{f(px + 18)} {f(top + 22)}L{f(px - 30)} {f(top + 50)}L'
                   f'{f(px + 50)} {f(top + 86)}L{f(px - 70)} {f(bot - 4)}" {route}/>')
    elif kind == "backcountry":
        out.append(f'  <path d="M{f(px)} {f(py + 34)}c-50 30 40 60 -20 92s-30 40 -60 74" {route}/>')
        for _ in range(9):
            tx = rng.choice((rng.uniform(10, px - 50), rng.uniform(px + 30, W - 10)))
            ty = rng.uniform(150, 222)
            s = rng.uniform(10, 16) * (ty / 190)
            out.append(f'  <path d="M{f(tx)} {f(ty - 2.4 * s)}l{f(s)} {f(2.4 * s)}h{f(-2 * s)}z" fill="#1F4A3A"/>')
    else:                                       # marathon: the whole mountain, summit flag to the bottom
        out.append(f'  <path d="M{f(px)} {f(py + 2)}v-20" stroke="#16384C" stroke-width="2.5"/>')
        out.append(f'  <path d="M{f(px)} {f(py - 18)}l14 5-14 5z" fill="{ORANGE}"/>')
        out.append(f'  <path d="M{f(px)} {f(py + 6)}C{f(px + 70)} {f(py + 50)} {f(px - 90)} 120 {f(px - 20)} 150'
                   f'S{f(px + 80)} 200 {f(px - 40)} 236" {route}/>')
        for cx, cy in ((px + 14, py + 40), (px - 34, 128.0), (px + 20, 186.0)):
            out.append(f'  <circle cx="{f(cx)}" cy="{f(cy)}" r="4" fill="{SNOW}" stroke="{ORANGE}" stroke-width="2"/>')
    out.append("</svg>")
    return key, "\n".join(out) + "\n"


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    folder = os.path.join(here, "..", "src", "Ssx3Web", "wwwroot", "art", "tracks")
    lines = []
    for title, kind, peak in COURSES:
        key, svg = draw(title, kind, peak)
        with open(os.path.join(folder, key + ".svg"), "w", encoding="utf-8", newline="\n") as out:
            out.write(svg)
        lines.append(f"- `art/tracks/{key}.svg`: original (round WB5b), drawn by `tools/track_art.py`: {title}. "
                     "This repository's licence.")
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
