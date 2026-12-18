#!/usr/bin/env python3
"""Round MI5: the source courses' music markers, for the song packs' folders (docs/tracks/MUSIC.md 9).

    python3 -I tools/tracks/music_markers.py --pack tricky --image IMG [--out DIR]   # MARKERS.INF (or print it)
    python3 -I tools/tracks/music_markers.py --pack ssx --image IMG [--out DIR]
    python3 -I tools/tracks/music_markers.py --selftest

SSX Tricky and SSX (2000) start their songs' parts from their courses' race lines: an event of a music code on the
line the rider follows, entered or left. The importers leave those codes out of the courses (they are presentation:
ograce.py's "a music cue", race.py's unmapped codes), and location 22 has no world painter, so an imported course sent
no zone states: SSX (2000)'s final stretch and Tricky's breaks never played there (MUSIC.md 5). This writes each
course's markers into its pack's song folder (DATA/AUDIO/TRICKY or SSX2000: MARKERS.INF), presentation data beside the
songs: the courses' files, their simulation ids and their boards' keys are untouched. pc/tracks/music.cpp reads it for
the world it loads and sends SSX 3's music states from the focus rider's progress by the source game's rule.

The codes (the race lines' events: code, argument, start and end distance along the line; the game's event type is the
file's code + 1, as SSX 3's kEventTypeToUID, TRICKY.md 13.4):
- SSX Tricky (SLUS_203.26; the rider's line events 0x118298 -> the handler 0x11a4dc, entered and left each tick):
  0 the song's event 0 (0x11a504), 8 its event 9 (0x11a514), entered by a rider the handler's test passes; 1 / 3 / 5
  zone 1 / 2 / 3's start region, 2 / 4 / 6 its end region (0x21c0a0 entered and left, 0x21c370 one second after a
  region is left: events 1-6). 9 (the finish) and 17 send event 10, the ending: SSX 3's finish sends its state 10
  there, so they are not carried; 7 has no reader.
- SSX (2000) (SLUS_200.95; the rider's handler 0x107798): codes 1-9 queue the song's event code - 1 (0x107920) when
  entered by a viewed rider (0x1880f0). On the disc: 9 (event 8, the final stretch) on 7 courses, 1 (event 0) on
  Mesa Blanca's start line.

MARKERS.INF (ASCII; ';' starts a comment):
    [GLOBAL]
    RULE = TRICKY | SSX2000          the source game's rule (pc/tracks/music.cpp)
    VERSION = 1
    [<ENGINE>_<F|R|S>]               a world of the pack (the compiler's names: free ride, race, Slopestyle)
    MARK = <line> <code> <base> <from> <to>
the race line's index (the world's track path: the importers keep the lines' order), the source code, the line's
distance left at its start and the event's distance left at its start and end (f32 bits, 8 hex digits; from >= to).
Tricky's Slopestyle world rides the .sop's lines (Showoff's, importer.py), its other worlds the .aip's; SSX (2000)'s
worlds all ride the .aip's. Standard library only; the user's disc is read in place, read only.
"""
import argparse
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
for _d in ("importers/tricky", "importers/og"):         # the archives' readers (refpack, cofb: Tricky's; bigf: OG's)
    if os.path.join(HERE, _d) not in sys.path:
        sys.path.append(os.path.join(HERE, _d))
import bigf  # noqa: E402
import cofb  # noqa: E402
import refpack  # noqa: E402

VERSION = 1
NAME = "MARKERS.INF"
# The courses: the importers' tables (importers/tricky/importer.py WORLDS: the engine TRK_<NAME>, the members
# <name lowercased>.aip / .sop; importers/og/importer.py TRACKS: OG_<NAME>, <base>.aip). The selftest checks them.
TRICKY = ("ALASKA", "ALOHA", "ELYSIUM", "GARI", "MEGAPLE", "MERQUER", "MESA", "PIPE", "SNOW", "TRICK", "UNTRACK")
OG = {"ALOHA": "aloha_ice_jam", "ELYSIUM": "elysium_alps", "MEGAPLEX": "tokyo_megaplex", "MERQUERY": "merquery_city",
      "MESA": "mesablanca", "PIPE": "pipedream", "SNOW": "snowdream", "UNTRACK": "untracked", "WARMUP": "warmup"}
CODES = {"tricky": (0, 1, 2, 3, 4, 5, 6, 8), "ssx": (1, 2, 3, 4, 5, 6, 7, 8, 9)}
RULE = {"tricky": "TRICKY", "ssx": "SSX2000"}
TITLE = {"tricky": "SSX Tricky", "ssx": "SSX (2000)"}


class MarkerError(ValueError):
    pass


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def bits(x):
    return "%08x" % struct.unpack("<I", struct.pack("<f", x))[0]


def tricky_lines(aip):
    """SSX Tricky's .aip / .sop -> [(base, [(code, arg, start, end)])] of its race lines (group B: (1, size, count, 0),
    then serialized paths: extras, node and event counts, start, box, nodes, events; importers/tricky/race.py)."""
    magic, ngroups, off_a, off_b = struct.unpack_from("<4I", aip, 0)
    if magic != 0x0A0A0A0A or ngroups != 2:
        raise MarkerError("not a Tricky path file")
    o = 0x10 + off_b
    one, size, count, zero = struct.unpack_from("<4I", aip, o)
    if one != 1 or zero != 0 or o + 8 + size != len(aip):
        raise MarkerError("the race lines' header (%d, %d, %d, %d)" % (one, size, count, zero))
    o += 16
    lines = []
    for _ in range(count):
        n, = struct.unpack_from("<i", aip, o)
        o += 4
        base = None
        for _ in range(n):
            cid, sz = struct.unpack_from("<ii", aip, o)
            if cid == 0 and sz == 4:
                base, = struct.unpack_from("<f", aip, o + 8)
            o += 8 + sz
        nn, ne = struct.unpack_from("<ii", aip, o)
        o += 8 + 36 + 16 * nn
        evs = [struct.unpack_from("<iiff", aip, o + 16 * k) for k in range(ne)]
        o += 16 * ne
        if base is None:
            raise MarkerError("a race line without its distance left (extra 0)")
        lines.append((base, evs))
    if o != len(aip):
        raise MarkerError("%d bytes after the race lines" % (len(aip) - o))
    return lines


def og_lines(aip):
    """SSX (2000)'s .aip -> [(base, [(code, arg, start, end)])] of its race lines (importers/og/ogaip.py: the counts,
    the start list, then each path's word (a race line's distance left at its start), points and events)."""
    n_line, n_ai, _ = struct.unpack_from("<3I", aip, 0)
    o, lines = 12 + 32, []
    for k in range(n_line + n_ai):
        word, npt, nev = struct.unpack_from("<III", aip, o)
        o += 48 + 16 * npt
        evs = [struct.unpack_from("<iiff", aip, o + 16 * i) for i in range(nev)]
        o += 16 * nev
        if k < n_line:
            lines.append((struct.unpack("<f", struct.pack("<I", word))[0], evs))
    if o != len(aip):
        raise MarkerError("the paths end at %d, the file at %d" % (o, len(aip)))
    return lines


def marks(lines, codes):
    """[(line, code, base, from, to)] of the events of @p codes on @p lines, distances left in f32 (from >= to)."""
    out = []
    for k, (base, evs) in enumerate(lines):
        for code, _arg, a, b in evs:
            if code in codes:
                hi, lo = f32(base - a), f32(base - b)
                out.append((k, code, base, max(hi, lo), min(hi, lo)))
    return out


def member(archive, names, want, unpack=True):
    """The member @p want (its name's last part) of the archive whose names / bytes @p names gives."""
    for n, raw in names.items():
        if n.split("/")[-1].lower() == want.lower():
            return refpack.unpack(raw) if unpack and refpack.is_refpack(raw) else raw
    raise MarkerError("%s: no member %s" % (archive, want))


def course_marks(disc, pack, log=print):
    """{world: [(line, code, base, from, to)]} of every course of @p pack on @p disc (a disc reader: read(path))."""
    worlds = {}
    if pack == "tricky":
        for name in TRICKY:
            path = "DATA/MODELS/%s.BIG" % name
            try:
                names = cofb.members(disc.read(path))
                race = marks(tricky_lines(member(path, names, name.lower() + ".aip")), CODES[pack])
                show = marks(tricky_lines(member(path, names, name.lower() + ".sop")), CODES[pack])
            except Exception as e:      # the markers are presentation: a course without them keeps its songs
                log("markers: TRK_%s: left out (%s: %s)" % (name, e.__class__.__name__, e))
                continue
            worlds["TRK_%s_F" % name], worlds["TRK_%s_R" % name], worlds["TRK_%s_S" % name] = race, race, show
    else:
        for name, base in OG.items():
            path = "DATA/MODELS/%s.BIG" % name
            try:
                race = marks(og_lines(member(path, bigf.members(disc.read(path)), base + ".aip")), CODES[pack])
            except Exception as e:
                log("markers: OG_%s: left out (%s: %s)" % (name, e.__class__.__name__, e))
                continue
            for k in "FRS":
                worlds["OG_%s_%s" % (name, k)] = race
    return worlds


def text(worlds, pack):
    out = ["; %s's course music markers (tools/tracks/music_markers.py; docs/tracks/MUSIC.md 9): pc/tracks/music.cpp"
           % TITLE[pack], "; MARK = race line, code, its distance left at its start, the event's from and to (f32)",
           "[GLOBAL]", "RULE = %s" % RULE[pack], "VERSION = %d" % VERSION]
    for w in sorted(worlds):
        out.append("[%s]" % w)
        for line, code, base, hi, lo in worlds[w]:
            out.append("MARK = %d %d %s %s %s" % (line, code, bits(base), bits(hi), bits(lo)))
    return "\n".join(out) + "\n"


def write(disc, out, pack, log=print):
    """The pack's MARKERS.INF in @p out from @p disc. @return [its name], or [] when no course had markers read."""
    worlds = course_marks(disc, pack, log)
    if not worlds:
        return []
    with open(os.path.join(out, NAME), "w", encoding="ascii", newline="\n") as f:
        f.write(text(worlds, pack))
    n = sum(len(v) for k, v in worlds.items() if k.endswith("_R") or k.endswith("_S"))
    log("markers: %d worlds, %d markers (race and Slopestyle worlds)" % (len(worlds), n))
    return [NAME]


def add_to(names, disc, out, pack, log=print):
    """The song converters' convert_disc: @p names (the songs' files, MUSIC.INF last) with MARKERS.INF written into
    @p out from @p disc and listed before MUSIC.INF. A failure is logged and leaves the songs as they are."""
    try:
        mk = write(disc, out, pack, log)
    except Exception as e:              # the markers never cost the songs
        log("markers: not written (%s: %s)" % (e.__class__.__name__, e))
        mk = []
    if names and names[-1] == "MUSIC.INF":
        return names[:-1] + mk + names[-1:]
    return names + mk


def selftest():
    """A made-up Tricky path file and SSX (2000) path file through the readers; the course tables against the
    importers'."""
    def path(extras, nodes, events):
        b = struct.pack("<i", len(extras))
        for cid, data in extras:
            b += struct.pack("<ii", cid, len(data)) + data
        b += struct.pack("<ii", len(nodes), len(events)) + struct.pack("<9f", *([0.0] * 9))
        b += b"".join(struct.pack("<4f", *n) for n in nodes) + b"".join(struct.pack("<iiff", *e) for e in events)
        return b
    lines = [path([(0, struct.pack("<f", 5000.0))], [(1.0, 0.0, 0.0, 3000.0)],
                  [(1, 0, 100.0, 900.0), (11, 4, 5.0, 5.0)]),
             path([(0, struct.pack("<f", 2000.0))], [(1.0, 0.0, 0.0, 2000.0)],
                  [(8, 0, 250.5, 250.5), (2, 0, 800.0, 1500.0)])]
    group_b = struct.pack("<4I", 1, 8 + sum(len(x) for x in lines), len(lines), 0) + b"".join(lines)
    group_a = struct.pack("<2I", 0, 0)
    aip = struct.pack("<4I", 0x0A0A0A0A, 2, 0, len(group_a)) + group_a + group_b
    got = marks(tricky_lines(aip), CODES["tricky"])
    want = [(0, 1, 5000.0, 4900.0, 4100.0), (1, 8, 2000.0, 1749.5, 1749.5), (1, 2, 2000.0, 1200.0, 500.0)]
    assert got == want, got
    og = struct.pack("<3I", 1, 1, 0) + struct.pack("<8I", *([0] * 8))
    og += struct.pack("<III", struct.unpack("<I", struct.pack("<f", 900.0))[0], 1, 2) + struct.pack("<9f", *([0.0] * 9))
    og += struct.pack("<4f", 1.0, 0.0, 0.0, 900.0) + struct.pack("<iiff", 9, 0, 300.0, 300.0)
    og += struct.pack("<iiff", 12, 3, 10.0, 10.0)
    og += struct.pack("<III", 50, 0, 0) + struct.pack("<9f", *([0.0] * 9))
    assert marks(og_lines(og), CODES["ssx"]) == [(0, 9, 900.0, 600.0, 600.0)]
    t = text({"TRK_X_R": got}, "tricky")
    assert "RULE = TRICKY" in t and "MARK = 1 8 44fa0000 44dab000 44dab000" in t, t
    sys.path.insert(0, HERE)
    import importlib.util
    for rel, check in (("importers/tricky/importer.py", lambda m: tuple(m.WORLDS) == TRICKY and all(
            m.WORLDS[k]["engine"] == "TRK_" + k and m.WORLDS[k]["code"] == k.lower() for k in TRICKY)),
            ("importers/og/importer.py", lambda m: {k: v[0] for k, v in m.TRACKS.items()} == OG and all(
                v[2] == "OG_" + k for k, v in m.TRACKS.items()))):
        spec = importlib.util.spec_from_file_location("music_markers_check_" + rel.split("/")[1],
                                                      os.path.join(HERE, rel))
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        assert check(mod), "%s: its course table differs from music_markers.py's" % rel
    print("music_markers selftest: ok")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--pack", choices=sorted(RULE))
    ap.add_argument("--image", help="the pack's disc image (Tricky: .iso; SSX (2000): .bin, .cue or .iso)")
    ap.add_argument("--out", help="write MARKERS.INF here (scratch or a pack's song folder; never git)")
    ap.add_argument("--selftest", action="store_true", help="made-up path files through the readers")
    a = ap.parse_args()
    if a.selftest:
        selftest()
        return 0
    if not a.pack or not a.image:
        ap.error("--pack and --image (or --selftest)")
    import importlib.util
    rel = "importers/tricky/disc.py" if a.pack == "tricky" else "importers/og/disc.py"
    spec = importlib.util.spec_from_file_location("music_markers_disc", os.path.join(HERE, rel))
    dmod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(dmod)
    image = a.image
    if image.lower().endswith(".cue"):
        image = image[:-4] + ".bin"
    disc = dmod.Disc(iso=image) if a.pack == "tricky" else dmod.Disc(image=image)
    if a.out:
        return 0 if write(disc, a.out, a.pack) else 1
    sys.stdout.write(text(course_marks(disc, a.pack), a.pack))
    return 0


if __name__ == "__main__":
    sys.exit(main())
