#!/usr/bin/env python3
"""The launcher's own brand file (round L1a; DESIGN.md 4.6): the top bar's text wordmark. The icon and the logo are
the fork's brand (tools/pc/brand/, round DF): the launcher's build packs the .ico with DF's tools/pc/win_icon.py and
links ssx3plus_128.png from there (SSX3Plus.Launcher.csproj).

    python3 -I launcher/tools/brand.py text OUT.png     the wordmark "SSX3+" (Saira's black italic, the plus in the
                                                        Hub orange #FF6A22) on a transparent ground, rendered by the
                                                        website checks' headless Chromium (DEPS)

Only the standard library. The output is committed (launcher/src/SSX3Plus.Launcher/Assets/Brand/ssx3plus_text.png),
so a build needs neither Chromium nor this script; run it again when the wordmark changes.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

def deps():
    """DEPS as tools/pc/env.sh finds it: SSX3_DEPS, else the workspace's refs/toolchains, else deps/."""
    fork = Path(__file__).resolve().parents[2]
    if os.environ.get("SSX3_DEPS"):
        return Path(os.environ["SSX3_DEPS"])
    ws = Path(os.environ.get("SSX3_WS", fork.parent))
    return ws / "refs/toolchains" if (ws / "refs/toolchains").is_dir() else fork / "deps"


def make_text(out):
    d = deps()
    fonts = d / "web-fonts/src"
    chrome = sorted(d.glob("ms-playwright/chromium_headless_shell-*/chrome-headless-shell-linux64/"
                           "chrome-headless-shell"))
    if not chrome:
        sys.exit("brand: the headless Chromium is missing (web/build.sh browsers)")
    w, h = 330, 120          # "SSX3+" at 96 px, drawn at 3x the top bar's 32 px height
    html = f"""<!doctype html><html><head><meta charset="utf-8"><style>
@font-face {{ font-family: Saira; font-style: italic; font-weight: 100 900;
  src: url("file://{fonts}/Saira-Italic%5Bwdth,wght%5D.ttf"); }}
html,body{{margin:0;padding:0;width:{w}px;height:{h}px;background:transparent;overflow:hidden}}
svg{{display:block}}</style></head><body>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}">
<text x="6" y="96" font-family="Saira" font-style="italic" font-weight="900" font-size="104"
 fill="#EAF7FF">SSX3<tspan fill="#FF6A22" font-size="72" dy="-24">+</tspan></text></svg></body></html>"""
    libs = d / "ms-playwright/libs/root/usr/lib/x86_64-linux-gnu"
    env = dict(os.environ, LD_LIBRARY_PATH=str(libs))
    with tempfile.TemporaryDirectory() as t:
        page = Path(t) / "text.html"
        page.write_text(html)
        subprocess.run([str(chrome[-1]), "--no-sandbox", "--disable-gpu", "--hide-scrollbars",
                        "--force-device-scale-factor=1", "--default-background-color=00000000",
                        f"--screenshot={Path(out).resolve()}", f"--window-size={w},{h}", f"file://{page}"],
                       env=env, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "text":
        make_text(sys.argv[2])
    else:
        sys.exit(__doc__)


main()
