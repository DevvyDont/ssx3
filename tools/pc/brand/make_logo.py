#!/usr/bin/env python3
"""SSX3+ logo drafts: hand-drawn SVG (mountains, "3+"), the website's Hub colours and Audiowide (SIL OFL 1.1).
No game art. Renders each option to PNG with the website checks' headless Chromium.

    python3 -I make_logo.py OUTDIR
"""
import os, subprocess, sys
from pathlib import Path

REFS = Path.home() / "ssx/refs/toolchains"
FONTS = REFS / "web-fonts/src"
CHROME = REFS / "ms-playwright/chromium_headless_shell-1255/chrome-headless-shell-linux64/chrome-headless-shell"
LIBS = REFS / "ms-playwright/libs/root/usr/lib/x86_64-linux-gnu"

FONTCSS = ('@font-face { font-family: Audiowide; src: url("file://%s/Audiowide-Regular.ttf"); }'
           '@font-face { font-family: Saira; font-style: italic; font-weight: 100 900; '
           'src: url("file://%s/Saira-Italic%%5Bwdth,wght%%5D.ttf"); }' % (FONTS, FONTS))

DEFS = """
<defs>
  <linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#0C2E5A"/><stop offset="1" stop-color="#04141E"/></linearGradient>
  <linearGradient id="rock" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#3A7FB0"/><stop offset="1" stop-color="#0E3556"/></linearGradient>
  <linearGradient id="shade" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#1A4C75"/><stop offset="1" stop-color="#06203A"/></linearGradient>
  <linearGradient id="far" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#2A5D8A"/><stop offset="1" stop-color="#0B2742"/></linearGradient>
  <linearGradient id="plate" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#FF7A30"/><stop offset="1" stop-color="#D4470C"/></linearGradient>
  <filter id="glow" x="-50%" y="-50%" width="200%" height="200%">
    <feGaussianBlur stdDeviation="10" result="b"/>
    <feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
  <radialGradient id="sun"><stop offset="0" stop-color="#FF8A3D" stop-opacity=".75"/>
    <stop offset=".45" stop-color="#FF6A22" stop-opacity=".28"/><stop offset="1" stop-color="#FF6A22" stop-opacity="0"/>
  </radialGradient>
  <filter id="softglow" x="-50%" y="-50%" width="200%" height="200%">
    <feGaussianBlur stdDeviation="22"/></filter>
</defs>"""


def mountain(ax, ay, bl, br, by, lit, dark, snow=0.0, split=0.1):
    """One low-poly peak: apex (ax, ay), base from bl to br at y=by; the lit left face and the dark right face meet
    on the line from the apex to a point split of the base's width right of the apex; a snow cap down snow of the
    height, with a zigzag edge."""
    sx = ax + split * (br - bl)
    out = ['<polygon points="%g,%g %g,%g %g,%g" fill="%s"/>' % (ax, ay, bl, by, sx, by, lit),
           '<polygon points="%g,%g %g,%g %g,%g" fill="%s"/>' % (ax, ay, sx, by, br, by, dark)]
    if snow:
        h = by - ay
        y = ay + snow * h
        lx = ax + (bl - ax) * snow
        rx = ax + (br - ax) * snow
        mx = ax + (sx - ax) * snow
        t = snow * h * 0.28
        pts_l = [(ax, ay), (lx, y), (lx + (mx - lx) * 0.33, y - t), (lx + (mx - lx) * 0.66, y + t * 0.3),
                 (mx, y - t * 0.6)]
        pts_r = [(ax, ay), (mx, y - t * 0.6), (mx + (rx - mx) * 0.45, y + t * 0.2), (mx + (rx - mx) * 0.75, y - t),
                 (rx, y)]
        out.append('<polygon points="%s" fill="#EAF7FF"/>' % " ".join("%g,%g" % p for p in pts_l))
        out.append('<polygon points="%s" fill="#9CCBE3"/>' % " ".join("%g,%g" % p for p in pts_r))
    return out


def peaks(dy=0, line=True, scale=1.0):
    """The range: two far peaks, the tall middle one, two near small ones (drawn back to front); moved down by dy."""
    def m(ax, ay, bl, br, lit, dark, snow=0.0, split=0.1):
        return mountain(256 + (ax - 256) * scale, ay * scale + dy + 512 * (1 - scale), 256 + (bl - 256) * scale,
                        256 + (br - 256) * scale, 512 + 40, lit, dark, snow, split)
    out = []
    out += m(110, 250, -120, 330, "#2C5F8C", "#1B4268", 0.22, 0.12)        # far left
    out += m(410, 236, 170, 640, "#2C5F8C", "#1B4268", 0.22, 0.10)        # far right
    out += m(256, 120, 20, 500, "#3F86B8", "#163E63", 0.26, 0.08)         # the tall middle peak
    out += m(60, 330, -140, 250, "#215079", "#0E2F4F", 0.0, 0.12)          # near left
    out += m(470, 318, 280, 660, "#215079", "#0E2F4F", 0.0, 0.10)          # near right
    if line:   # a rider's carved line down the middle peak's lit face
        out.append('<path d="M %g %g C %g %g, %g %g, %g %g S %g %g, %g %g" fill="none" stroke="#FF6A22" '
                   'stroke-width="7" stroke-linecap="round"/>' % tuple(
                       v for pair in [(250, 190), (215, 260), (275, 300), (232, 360), (190, 440), (225, 560)]
                       for v in (256 + (pair[0] - 256) * scale, pair[1] * scale + dy + 512 * (1 - scale))))
    return "\n".join(out)


CHAMFER = "64,0 512,0 512,448 448,512 0,512 0,64"   # the Hub panels' cut corners


def icon_a():
    """A: the badge. The peaks at the foot, "3+" in the sky above them, the plus orange."""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">{DEFS}
<clipPath id="c"><polygon points="{CHAMFER}"/></clipPath>
<g clip-path="url(#c)"><rect width="512" height="512" fill="url(#sky)"/>
{peaks(dy=95, scale=0.86)}</g>
<polygon points="{CHAMFER}" fill="none" stroke="#78D6F5" stroke-opacity=".45" stroke-width="6"/>
<text x="150" y="205" font-family="Audiowide" font-size="200" fill="#EAF7FF">3</text>
<text x="300" y="200" font-family="Audiowide" font-size="190" fill="#FF6A22" filter="url(#glow)">+</text>
</svg>"""


def ridge():
    """B's ridge: five peaks across the whole width, low, so the glyphs rise behind it."""
    out = []
    out += mountain(70, 318, -150, 290, 552, "#2C5F8C", "#1B4268", 0.2, 0.12)
    out += mountain(430, 300, 220, 660, 552, "#2C5F8C", "#1B4268", 0.2, 0.10)
    out += mountain(250, 262, 40, 470, 552, "#3F86B8", "#163E63", 0.24, 0.08)
    out += mountain(120, 372, -80, 330, 552, "#215079", "#0E2F4F", 0.0, 0.12)
    out += mountain(400, 366, 210, 620, 552, "#215079", "#0E2F4F", 0.0, 0.10)
    return "\n".join(out)


def icon_b():
    """B: rising. "3+" huge behind the ridge, as if it rises over the mountain; the plus a sun with a glow."""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">{DEFS}
<clipPath id="c"><polygon points="{CHAMFER}"/></clipPath>
<g clip-path="url(#c)"><rect width="512" height="512" fill="url(#sky)"/>
<circle cx="372" cy="260" r="170" fill="url(#sun)"/>
<text x="34" y="400" font-family="Saira" font-style="italic" font-weight="900" font-size="380"
 fill="#EAF7FF">3</text>
<text x="262" y="372" font-family="Saira" font-style="italic" font-weight="900" font-size="300"
 fill="#FF6A22">+</text>
{ridge()}</g>
<polygon points="{CHAMFER}" fill="none" stroke="#78D6F5" stroke-opacity=".45" stroke-width="6"/>
</svg>"""


def icon_c():
    """C: the summit plus. The plus stands on the tall peak's summit; the "3" beside it in the sky."""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">{DEFS}
<clipPath id="c"><polygon points="{CHAMFER}"/></clipPath>
<g clip-path="url(#c)"><rect width="512" height="512" fill="url(#sky)"/>
<circle cx="256" cy="150" r="130" fill="url(#sun)"/>
{peaks(dy=60, line=True, scale=0.9)}
</g>
<polygon points="{CHAMFER}" fill="none" stroke="#78D6F5" stroke-opacity=".45" stroke-width="6"/>
<g filter="url(#glow)"><rect x="236" y="72" width="40" height="132" rx="3" fill="#FF6A22"/>
<rect x="190" y="118" width="132" height="40" rx="3" fill="#FF6A22"/></g>
<text x="22" y="200" font-family="Saira" font-style="italic" font-weight="900" font-size="200" fill="#EAF7FF">3</text>
</svg>"""


def icon_d():
    """D: A in a bold italic (Saira, the website's other face), closer to a sports title."""
    return icon_a().replace('font-family="Audiowide" font-size="200" fill="#EAF7FF">3',
                            'font-family="Saira" font-style="italic" font-weight="900" font-size="240" '
                            'fill="#EAF7FF">3').replace(
        'font-family="Audiowide" font-size="190" fill="#FF6A22" filter="url(#glow)">+',
        'font-family="Saira" font-style="italic" font-weight="900" font-size="240" fill="#FF6A22" '
        'filter="url(#glow)">+').replace('<text x="150" y="205"', '<text x="140" y="215"').replace(
        '<text x="300" y="200"', '<text x="290" y="212"')


def icon_small(italic=True):
    """For 16 to 32 px: the badge with one two-tone peak and a big "3+", nothing finer than a few pixels."""
    face = ('font-family="Saira" font-style="italic" font-weight="900" font-size="330"' if italic
            else 'font-family="Audiowide" font-size="270"')
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">{DEFS}
<clipPath id="cs"><polygon points="{CHAMFER}"/></clipPath>
<g clip-path="url(#cs)"><rect width="512" height="512" fill="url(#sky)"/>
<polygon points="256,300 -40,560 552,560" fill="#3F86B8"/><polygon points="256,300 300,560 552,560" fill="#163E63"/>
<polygon points="256,300 196,355 316,355" fill="#EAF7FF"/>
<text x="6" y="300" {face} fill="#EAF7FF">3</text>
<text x="250" y="290" {face} fill="#FF6A22">+</text></g>
<polygon points="{CHAMFER}" fill="none" stroke="#78D6F5" stroke-opacity=".6" stroke-width="16"/>
</svg>"""


def small_svg_for(name):
    return icon_small(italic=(name != "A"))


def wordmark(icon_svg, italic):
    """The wordmark: the badge, then SSX3+ (the plus orange), in Audiowide or Saira's black italic."""
    inner = icon_svg.replace('width="512" height="512"', 'width="300" height="300" x="40" y="50"', 1)
    face = ('font-family="Saira" font-style="italic" font-weight="900" font-size="230"' if italic
            else 'font-family="Audiowide" font-size="190" letter-spacing="4"')
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1200 400" width="1200" height="400">
<rect width="1200" height="400" fill="#04141E"/>{inner}
<text x="380" y="276" {face} fill="#EAF7FF">SSX3<tspan fill="#FF6A22">+</tspan></text></svg>"""


def page(svg, w, h, bg="#04141E"):
    return f"""<!doctype html><html><head><meta charset="utf-8"><style>{FONTCSS}
html,body{{margin:0;padding:0;width:{w}px;height:{h}px;background:{bg};overflow:hidden}}
svg{{display:block}}</style></head><body>{svg}</body></html>"""


def sheet(icons, small_svg=None):
    """Each option at 256, 64, 32 and 16 px, on the dark Hub background and on a light one."""
    rows = []
    for name, svg in icons:
        small_svg = small_svg_for(name)
        cells = []
        for bg in ("#04141E", "#E9EEF2"):
            for s in (256, 64, 32, 16):
                small = (small_svg if s <= 32 else svg).replace('width="512" height="512"',
                                                                 f'width="{s}" height="{s}"', 1)
                cells.append(f'<div style="background:{bg};width:280px;height:280px;display:flex;'
                             f'align-items:center;justify-content:center">{small}</div>')
        rows.append(f'<div style="display:flex;gap:6px;margin-bottom:6px"><div style="width:60px;color:#EAF7FF;'
                    f'font:28px Audiowide;display:flex;align-items:center;justify-content:center">{name}</div>'
                    + "".join(cells) + "</div>")
    return f"""<!doctype html><html><head><meta charset="utf-8"><style>{FONTCSS}
html,body{{margin:0;padding:8px;background:#0a0f14;width:2350px;height:{len(icons)*286+10}px}}</style></head>
<body>{''.join(rows)}</body></html>""", 2366, len(icons) * 286 + 26


def render(html, png, w, h, out):
    f = out / (png + ".html")
    f.write_text(html)
    env = dict(os.environ, LD_LIBRARY_PATH=str(LIBS))
    subprocess.run([str(CHROME), "--no-sandbox", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
                    f"--screenshot={out / (png + '.png')}", f"--window-size={w},{h}", f"file://{f}"],
                   env=env, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def main():
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    icons = [("A", icon_a()), ("B", icon_b()), ("C", icon_c()), ("D", icon_d())]
    for name, svg in icons:
        (out / f"icon_{name}.svg").write_text(svg)
        render(page(svg, 512, 512), f"icon_{name}", 512, 512, out)
        render(page(wordmark(svg, name != "A"), 1200, 400), f"wordmark_{name}", 1200, 400, out)
    (out / "icon_small.svg").write_text(icon_small())
    render(page(icon_small(), 512, 512), "icon_small", 512, 512, out)
    html, w, h = sheet(icons)
    render(html, "sizes", w, h, out)


main()
