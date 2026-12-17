#!/usr/bin/env python3
"""Self-test of the Tricky decoders on synthetic data only (no game data): python3 -I .../tricky/selftest.py"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import aip  # noqa: E402
import cofb  # noqa: E402
import ltg  # noqa: E402
import pbd  # noqa: E402
import refpack  # noqa: E402
import ssf  # noqa: E402
import ssh  # noqa: E402
import surfaces  # noqa: E402

FAILS = []


def check(ok, what):
    if not ok:
        FAILS.append(what)
        print("FAIL", what)


def t_refpack():
    # hand-made stream: 4 literals "abcd" (0xE0), 2-byte copy 3 from distance 5 after 1 literal "e",
    # 3-byte copy 4 from distance 2, 4-byte copy 5 from distance 1 with 2 literals "fg", stop with 1 literal "h"
    stream = bytes([0x10, 0xFB, 0, 0, 20, 0xE0]) + b"abcd" + bytes([0x01, 4]) + b"e" + bytes([0x80, 0x00, 1])
    stream += bytes([0xC2, 0, 0, 0]) + b"fg" + bytes([0xFD]) + b"h"
    want = b"abcd" + b"e" + b"abc" + b"bcbc" + b"fg" + b"ggggg" + b"h"
    check(refpack.unpack(stream) == want, "refpack: the four command forms")
    for n in (0, 1, 3, 4, 5, 111, 112, 113, 300):
        raw = bytes((i * 7 + n) & 0xFF for i in range(n))
        check(refpack.unpack(refpack.encode_literal(raw)) == raw, "refpack: literal round trip %d" % n)
    try:
        refpack.unpack(bytes([0x10, 0xFB, 0, 0, 4, 0x00, 9, 0xFC]))
        check(False, "refpack: a copy before the start is an error")
    except refpack.RefPackError:
        pass


def t_cofb():
    ents = [("data/models/a.pbd", b"x" * 200), ("data/models/a.ssh", b"y" * 3), ("b", b"")]
    blob = cofb.write(ents)
    got = cofb.read(blob)
    check([(n, blob[o:o + s]) for n, o, s in got] == ents, "cofb: write / read")
    check(all(o % cofb.ALIGN == 0 for _, o, _ in got), "cofb: members 0x80-aligned")
    check(cofb.write([(n, blob[o:o + s]) for n, o, s in got]) == blob, "cofb: rebuild identical")


def t_ssh():
    pal = bytes(range(256)) * 4
    shapes = [
        {"name": "0000", "blocks": [
            {"type": 2, "w": 4, "h": 2, "cx": 0, "cy": 0, "flags": 0, "data": bytes([0, 1, 2, 3, 255, 4, 5, 6])},
            {"type": 0x21, "w": 256, "h": 1, "cx": 256, "cy": 0, "flags": 0, "data": pal},
            {"type": 0x70, "text": ""}]},
        {"name": "0001", "blocks": [
            {"type": 5, "w": 2, "h": 2, "cx": 0, "cy": 0, "flags": 0, "data": bytes([10, 20, 30, 0x80] * 4)},
            {"type": 0x70, "text": "lm"}]},
    ]
    blob = ssh.write({"creator": "G278", "shapes": shapes})
    back = ssh.read(blob)
    check(back["shapes"] == shapes, "ssh: write / read")
    check(ssh.write(back) == blob, "ssh: rebuild identical")
    check(all((off + 16) % 0x80 == 0 for off in (struct.unpack_from("<I", blob, 20 + 8 * i)[0] for i in range(2))),
          "ssh: pixels 0x80-aligned")
    p = ssh.palette(back["shapes"][0])
    check(p[5] == tuple(pal[20:24]), "ssh: palette in index order")
    w, h, px = ssh.rgba(back["shapes"][1])
    check((w, h, px[:4]) == (2, 2, bytes([10, 20, 30, 255])), "ssh: rgba alpha 0x80 -> 255")
    check(ssh.rgba(back["shapes"][1], ps2_alpha=False)[2][3] == 0x80, "ssh: raw alpha kept")
    # 12 shapes: the name table ends at 0x70, so the first shape follows it with no gap (round T6A)
    many = ssh.write({"creator": "G278", "shapes": [dict(shapes[1], name="%04d" % i) for i in range(12)]})
    check(struct.unpack_from("<I", many, 20)[0] == 0x70 and b"Buy ERTS" not in many[:0x70],
          "ssh: no pad before an aligned shape")


def t_faces():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import world_objects
    v = [(0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (0.0, 1.0, 0.0)]
    check(world_objects.oriented_face((0, 1, 2), v, (0.0, 0.0, 1.0)) == (0, 2, 1), "faces: Tricky's normal: re-wound")
    check(world_objects.oriented_face((0, 1, 2), v, (0.0, 0.0, -1.0)) == (0, 1, 2), "faces: the opposite: kept")
    check(world_objects.object_surface(12, "x") == 9 and world_objects.object_surface(9, "x") == surfaces.ROCK,
          "faces: a record's surface word: 12 wood as on rails, else the patch table")


def t_pbd():
    patch = {"lm": (0.0, 0.0625, 0.0625, 0.0625), "uv": [(0.0, 0.0, 1.0, 1.0)] * 4,
             "coef": [(float(i), -float(i), 0.5 * i, 1.0) for i in range(16)], "box": (0.0,) * 6,
             "corners": [(1.0, 2.0, 3.0, 1.0)] * 4, "surface": 3, "flags": 0x80000029, "texture": 7, "lightmap": 2,
             "word_1b4": -1, "word_1b8": 5, "word_1bc": 6}
    mat = {"texture": 3, "texture_hi": 0xFFFF, "word_04": -1, "f_08": (0.0, 0.0, 0.0), "f_14": 1.0, "word_18": 6,
           "f_1c": 2.0, "colour": (0.5, 0.5, 0.5), "zero_2c": (0,) * 5, "flags": 0x15008, "flipbook": -1}
    rec = pbd.encode_patch(patch)
    check(len(rec) == 0x1C0 and pbd.decode_patch(rec) == patch, "pbd: patch record round trip")
    check(pbd.decode_patch(rec)["texture"] == 7 and struct.unpack_from("<HH", rec, 0x1B0) == (7, 2),
          "pbd: texture / light page at +0x1B0")
    mrec = pbd.encode_material(mat)
    check(len(mrec) == 0x48 and pbd.decode_material(mrec) == mat, "pbd: material record round trip")
    counts = {k: 0 for k in pbd.COUNTS}
    offs = {k: 0 for k in pbd.OFFSETS}
    counts.update(patches=1, materials=1)
    offs.update(patches=0x90, materials=0x90 + 0x1C0)
    data = pbd.encode_header({"counts": counts, "offsets": offs}) + b"\0" * 8 + rec + mrec
    check(all(pbd.roundtrip(data).values()), "pbd: header / table round trip")
    check([s[:3] for s in pbd.table_spans(data)] == [("patches", 0x90, 1), ("materials", 0x250, 1)],
          "pbd: table spans")


def t_aip():
    paths = [{"params": (2, 100, 4, 50, 101, 4, 1), "start": (1.0, 2.0, 3.0), "box": (0.0,) * 6,
              "points": [(1.0, 0.0, 0.0, 10.0), (0.0, 1.0, 0.0, 5.0)], "events": [(100, 3, 1.0, 2.0)]},
             {"params": (2, 100, 4, 50, 101, 4, 0), "start": (4.0, 5.0, 6.0), "box": (0.0,) * 6,
              "points": [(0.0, -1.0, 0.0, 1.0)], "events": []}]
    a = {"starts": [1, 0], "paths": paths, "group_b": b"\1\0\0\0rest"}
    blob = aip.encode(a)
    check(aip.decode(blob) == a, "aip: encode / decode")
    check(aip.lanes(a) == [(0, 1, (4.0, 5.0, 6.0), (0.0, -1.0, 0.0)), (1, 0, (1.0, 2.0, 3.0), (1.0, 0.0, 0.0))],
          "aip: lanes in start-list order")


def t_ltg():
    def sub(models, lists):
        full = dict({k: [] for k in ltg.KINDS}, **lists)
        return {"box": [0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0.5, 0.5, 0.5], "models": models, "lists": full}
    cell = {"box": [0.0, 0.0, -1.0, 2.0, 2.0, 1.0, 1.0, 1.0, 0.0],
            "subs": [sub(1, {"patches": [0, 1], "models": [3, 7], "lights_crossing": [2]}), sub(0, {}),
                     sub(2, {"models": [4, 3], "splines": [5]}), sub(0, {"models": [9], "particle_models": [0]})]}
    g = {"header": {"box": [0.0, 0.0, -1.0, 4.0, 2.0, 1.0, 2.0, 1.0, 0.0], "cell_size": 2.0, "columns": 2,
                    "rows": 1, "sub_size": 1.0, "sub_side": 2}, "cells": [None, cell]}
    blob = ltg.encode(g)
    check(ltg.decode(blob) == g and ltg.encode(ltg.decode(blob)) == blob, "ltg: encode / decode")
    check(ltg.split(g) == ({3, 4}, {7, 9}), "ltg: the models parts and the gem tails")
    bad = bytearray(blob)
    bad[0] ^= 1
    try:
        ltg.decode(bytes(bad))
        check(False, "ltg: a bad magic is an error")
    except ltg.LtgError:
        pass


def t_surfaces():
    check(sorted(surfaces.TABLE) == list(range(20)), "surfaces: total over 0-19")
    check(surfaces.lookup(0, "x")[2] and surfaces.lookup(0, "x")[0] == surfaces.lookup(1, "x")[0],
          "surfaces: Reset takes standard snow plus the reset flag")
    check(not surfaces.lookup(17, "x")[1], "surfaces: NoCollision is not collidable")
    try:
        surfaces.lookup(20, "x")
        check(False, "surfaces: 20 is an error")
    except surfaces.SurfaceError:
        pass


def t_modes():
    """Round AK: the mode events' records: 7 hides an instance, 25 switches a spline (value 0 off, else on), 21 runs
    another event (TRICKY.md 49)."""
    rec = lambda *v: struct.pack("<%di" % len(v), *v)      # noqa: E731
    s = {"events": [(0, 0, "RaceMode", 0), (0, 0, "HideShowOff", 0), (0, 0, "ShowoffMode", 0)],
         "event_records": [[rec(7, 16, 5, 1), rec(25, 16, 9, 0), rec(21, 12, 1)],
                           [rec(25, 16, 5, 0), rec(25, 16, 6, 1), rec(7, 16, 8, 1)], [rec(4, 12, 0)]]}
    m = ssf.mode_lists(s)
    race = m["RaceMode"]
    check(race["instances"] == {5, 8} and race["splines"] == {9, 5} and race["on"] == {6} and not race["other"],
          "modes: Race's instances, splines off and on, through its call")
    check(m["ShowoffMode"]["other"] == {4: 1} and not m["ShowoffMode"]["instances"], "modes: another record counted")
    check(ssf.mode_hidden(s)["RaceMode"] == ({5, 8}, {}), "modes: mode_hidden is the instances only")
    check(m["FreerideMode"] == {"instances": set(), "splines": set(), "on": set(), "other": {}},
          "modes: a mode without its event")


def t_rail_modes():
    """Round AK2: a rail's modes from the mode events' type-25 lists; a rail off in every mode that an effect chain
    switches on starts off (TRICKY.md 50)."""
    import world_objects
    rec = lambda *v: struct.pack("<%di" % len(v), *v)      # noqa: E731
    s = {"events": [(0, 0, "RaceMode", 0), (0, 0, "FreerideMode", 0), (0, 0, "ShowoffMode", 0)],
         "event_records": [[rec(25, 16, 3, 0), rec(25, 16, 4, 0), rec(25, 16, 5, 0), rec(25, 16, 6, 0)],
                           [rec(25, 16, 4, 0), rec(25, 16, 5, 0), rec(25, 16, 6, 0)],
                           [rec(25, 16, 4, 0), rec(25, 16, 5, 0)]],
         "effects": [[rec(4, 12, 0), rec(25, 16, 4, 1)], [rec(25, 16, 6, 1)]]}
    lists = ssf.mode_lists(s)
    check(ssf.chain_rails(s) == {4: {1}, 6: {1}}, "rail modes: the chains' switches")
    check(world_objects.rail_modes(s, lists, 0) == (7, True, False), "rail modes: a rail no event lists")
    check(world_objects.rail_modes(s, lists, 3) == (5, True, False), "rail modes: off in Race only")
    check(world_objects.rail_modes(s, lists, 4) == (7, True, True), "rail modes: off everywhere, on from a chain")
    check(world_objects.rail_modes(s, lists, 5) == (7, False, False), "rail modes: off everywhere, never on")
    try:
        world_objects.rail_modes(s, lists, 6)
        check(False, "rail modes: off in two modes and on from a chain refused")
    except world_objects.ObjectsError:
        check(True, "rail modes: off in two modes and on from a chain refused")


def main():
    for t in (t_refpack, t_cofb, t_ssh, t_pbd, t_aip, t_ltg, t_surfaces, t_faces, t_modes, t_rail_modes):
        t()
    print("selftest: %s" % ("%d failures" % len(FAILS) if FAILS else "ok"))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
