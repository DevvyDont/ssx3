#!/usr/bin/env python3
"""Round WLB (docs/online/WEB.md 6.9): the website's track pictures, made from raw in-game shots on the developer's
machine, for the box (`sudo ssx3-ops web shots-add DIR`, web/deploy/README.md). CLAUDE.md hard rule 1's 2026-12-14
exception: our own raw screenshots may be shown on the site, served from the box only; **never in git, a test
fixture, CI, an upload or the client download.** So the output must be outside the fork, in a folder git ignores.

    python -I web/tools/shots.py IN --out DIR [--root ROOT]

IN holds 16:9 PNGs at least 1280 wide (the game's SSX3_THUMBS_WEB writes 1280 x 720; docs/tracks/THUMBNAILS.md 5):
a Track Packs course as `<ENGINE>.png` (`TRK_GARI.png`, `OG_SNOW.png`), one of SSX 3's own as `ssx3-<slug>.png`
(`ssx3-snow-jam.png`). Each becomes `<game>-<slug>-<width>.webp` at 480, 960 and 1280 wide in DIR (the hub's game
key, ssx3 / tricky / ssx, and the site's track slug: Components/Site/TrackText.cs), plus SHA256SUMS: the set
shots-add takes. An engine's game and title come from the importers' own tables (tools/tracks/importers/tricky and
og, read, not imported); an SSX 3 slug must be one of the hub's courses (web/tools/track_art.py's list). Any other
file in IN is refused. --root also lays the set out as the box does (ROOT/<set id>/, ROOT/current), for a local
run: `Site__ShotsPath=ROOT web/build.sh run`.

It needs a Python with Pillow and its WebP support (the workspace's tools/.venv-clang has both); nothing else.
"""

import argparse
import ast
import datetime
import hashlib
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

WEB = Path(__file__).resolve().parent.parent
FORK = WEB.parent
WIDTHS = (480, 960, 1280)
QUALITY = 82                # WebP quality: a 960-wide picture in tens of kB


def slug(title):
    """The site's slug (TrackText.Slug): lower case, "&" as "and", apostrophes dropped, other runs as one "-"."""
    s = title.lower().replace("&", " and ").replace("'", "")
    return re.sub(r"[^a-z0-9]+", "-", s).strip("-")


def literal(path, name):
    """The literal value assigned to NAME at the top of PATH (a dict or list of literals), without importing it."""
    tree = ast.parse(path.read_text(encoding="utf-8"), str(path))
    for node in tree.body:
        if isinstance(node, ast.Assign) and any(isinstance(t, ast.Name) and t.id == name for t in node.targets):
            return ast.literal_eval(node.value)
    sys.exit(f"shots: {path}: no {name}")


def known():
    """{input stem: (game, slug)}: every Track Packs course by engine, every SSX 3 course as ssx3-<slug>."""
    names = {}
    for w in literal(FORK / "tools/tracks/importers/tricky/importer.py", "WORLDS").values():
        names[w["engine"]] = ("tricky", slug(w["title"]))
    for _base, _slug, engine, title in literal(FORK / "tools/tracks/importers/og/importer.py", "TRACKS").values():
        names[engine] = ("ssx", slug(title))
    for title, _type, _peak in literal(WEB / "tools/track_art.py", "COURSES"):
        names["ssx3-" + slug(title)] = ("ssx3", slug(title))
    return names


def ignored(path):
    """True when PATH is outside every git work tree, or git ignores it there; False inside the fork."""
    p = path.resolve()
    if p == FORK or FORK in p.parents:
        return False
    for d in [p] + list(p.parents):
        if (d / ".git").exists():
            return subprocess.run(["git", "-C", str(d), "check-ignore", "-q", str(p)]).returncode == 0
    return True


def set_id(sums):
    """A set's id, as shots-add names it: the UTC time and the first 8 hex of its SHA256SUMS' sha256."""
    now = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")
    return f"{now}-{hashlib.sha256(sums).hexdigest()[:8]}"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("input", type=Path, help="the raw 16:9 PNGs (<ENGINE>.png, ssx3-<slug>.png)")
    ap.add_argument("--out", type=Path, required=True, help="the set's folder (new or empty; outside the fork)")
    ap.add_argument("--root", type=Path, help="also lay the set out as the box does, for a local run")
    a = ap.parse_args()
    try:
        from PIL import Image, features
    except ImportError:
        sys.exit("shots: needs Pillow (the workspace's tools/.venv-clang/bin/python has it)")
    if not features.check("webp"):
        sys.exit("shots: this Pillow has no WebP support")
    for d in [a.out] + ([a.root] if a.root else []):
        if not ignored(d):
            sys.exit(f"shots: {d} is in a git work tree and not ignored there: the pictures never go into git")
    if a.out.exists() and any(a.out.iterdir()):
        sys.exit(f"shots: {a.out} isn't empty")
    names = known()
    pngs = sorted(a.input.iterdir()) if a.input.is_dir() else []
    bad = [p.name for p in pngs if p.suffix != ".png" or p.stem not in names or not p.is_file() or p.is_symlink()]
    if bad or not pngs:
        sys.exit(f"shots: {a.input}: " + (f"unexpected files {bad[:8]} (only <ENGINE>.png and ssx3-<slug>.png of "
                                          "known courses)" if bad else "no pictures"))
    a.out.mkdir(parents=True, exist_ok=True)
    sums = []
    for p in pngs:
        game, s = names[p.stem]
        with Image.open(p) as im:
            im.load()
            w, h = im.size
            if w < WIDTHS[-1] or w * 9 != h * 16:
                sys.exit(f"shots: {p.name}: {w} x {h}, not 16:9 at {WIDTHS[-1]} wide or more")
            rgb = im.convert("RGB")
        for width in WIDTHS:
            out = a.out / f"{game}-{s}-{width}.webp"
            pic = rgb if width == w else rgb.resize((width, width * 9 // 16), Image.Resampling.LANCZOS)
            pic.save(out, "WEBP", quality=QUALITY, method=6)
            sums.append(f"{hashlib.sha256(out.read_bytes()).hexdigest()}  {out.name}\n")
        print(f"  {p.name} -> {game}-{s}-{{{','.join(map(str, WIDTHS))}}}.webp")
    text = "".join(sorted(sums, key=lambda x: x.split("  ", 1)[1])).encode()
    (a.out / "SHA256SUMS").write_bytes(text)
    total = sum(f.stat().st_size for f in a.out.iterdir())
    print(f"shots: {len(pngs)} pictures, {len(sums)} files, {total // 1024} KiB in {a.out}")
    if a.root:
        ident = set_id(text)
        a.root.mkdir(parents=True, exist_ok=True)
        shutil.copytree(a.out, a.root / ident, ignore=shutil.ignore_patterns("SHA256SUMS"))
        link = a.root / "current.new"
        if link.is_symlink() or link.exists():
            link.unlink()
        os.symlink(ident, link)
        os.replace(link, a.root / "current")
        print(f"shots: in use at {a.root} as {ident} (Site__ShotsPath={a.root.resolve()})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
