#!/usr/bin/env python3
"""save_fixture.py: a non-fresh memory card save for the online gates (round N6, docs/online/SESSION.md section 21).

Round N6's desync: the boot's autoload loaded a player's career save before the online races copied "the boot's
profiles", so that player's AI riders rode with their career's records on their machine only. A gate that starts
from a fresh save cannot see that class of bug; this tool makes a save to start from instead, never from a player's
folder: the career save BASLUS-20772-GAM0001 in the layout of cBESaveInterface::generateSaveProfile (the 12-byte
rider name, profile 0's ten character records of 0xF88 bytes, the character flag byte, then MEM_crc16 of all that,
seed 0xFBEA, as a 4-byte word), from the game's own profile 0 as the boot copies it (the exe's test knob
SSX3_NET_TABLES_DUMP=FILE), with every character's seven attributes (tBEStatDB at 0xBDF) raised. The game loads it
at boot as it does a player's (round N6 checked it: a build before the fix rode its records, profile 0's points
700), and its records differ from the boot's.

    tools/online/save_fixture.py --tables FILE --out DIR [--raise N] [--name NAME] [--ubers SPEC]

FILE: the dump (39,760 bytes). DIR: the save folder to make: DIR/mc0/BASLUS-20772-GAM0001/ with the save, an empty
icon.sys and a zero-filled ssx1.ico of the game's size (the autoload skips a folder with no icon.sys, or an icon of
another size; it reads neither's contents). The dump and the save hold the game's own records: keep them outside
the repos. N: added to each attribute, capped at 10 (default 5: profile 0's points 350 -> 700, as a
played career's). NAME: the rider name (default FIXTURE).

Round DS (SESSION.md section 37): --ubers SPEC also changes the uber tricks, as the career's uber-trick store does
(the second chosen-variant byte of a grab's entry in the record's mTrickChoices at 0xBE6): "rotate" gives every
character's every grab with ubers its next offered variant (2 .. the grab's variants - 1, wrapping), so any rider's
uber from level 5 differs from the defaults; or CHAR:GRAB=V,... sets single ones (CHAR 0-9, GRAB 0-5: L2, L1, R1, R2,
L2 + L1, R1 + R2; V 2 .. its variants - 1). 0.6.2's desync was such a save: an online race must not see it.
"""
import argparse
import struct
import sys
from pathlib import Path

RECORD = 0xF88          # sizeof(cBECharProfileDB)
CHARS = 10              # kCHAR_NUM: one record per character
STATS = 0xBDF           # offsetof(cBECharProfileDB, statDB): cSpeed .. cStability, 7 signed bytes
SEED = 0xFBEA           # MEM_crc16's seed in every save (64490)
ICON_BYTES = 73144      # ssx1.ico's size in the game's saves (SAVE.md's card layout)
CARD = "BASLUS-20772-GAM0001"
TRICKS = 0xBE6          # offsetof(cBECharProfileDB, mTrickChoices): 85 grab entries of 6 bytes
UBER_GRABS = (0, 1, 2, 3, 4, 9)         # kGrabDB's grabs with ubers (pc/net/race.cpp kUberGrab)
UBER_VARIANTS = (6, 6, 6, 6, 11, 11)    # their numUbers (ssx3hub/gear.py UBER_VARIANTS)


def crc16(data: bytes, seed: int = SEED) -> int:
    """MEM_crc16: crctab's reflected CRC-16 (polynomial 0xA001), checked against saves the game wrote."""
    tab = []
    for i in range(256):
        c = i
        for _ in range(8):
            c = (c >> 1) ^ 0xA001 if c & 1 else c >> 1
        tab.append(c)
    crc = seed & 0xFFFF
    for b in data:
        crc = tab[(b ^ crc) & 0xFF] ^ (crc >> 8)
    return crc


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--tables", type=Path, required=True, help="SSX3_NET_TABLES_DUMP's file")
    ap.add_argument("--out", type=Path, required=True, help="the save folder to make")
    ap.add_argument("--raise", dest="add", type=int, default=5, help="added to each attribute (capped at 10)")
    ap.add_argument("--name", default="FIXTURE", help="the rider name (up to 11 characters)")
    ap.add_argument("--ubers", default="", help="round DS: rotate, or CHAR:GRAB=V,... (the store's uber choices)")
    a = ap.parse_args()
    prof = bytearray(a.tables.read_bytes())
    if len(prof) != RECORD * CHARS:
        print(f"save_fixture: {a.tables}: {len(prof)} bytes, not {RECORD * CHARS}", file=sys.stderr)
        return 1
    before = after = 0
    for c in range(CHARS):
        for k in range(7):
            o = c * RECORD + STATS + k
            v = struct.unpack_from("b", prof, o)[0]
            n = min(10, v + a.add)
            struct.pack_into("b", prof, o, n)
            before, after = before + v, after + n
    ubers = 0
    for c in range(CHARS) if a.ubers == "rotate" else ():
        for g, n in zip(UBER_GRABS, UBER_VARIANTS):
            o = c * RECORD + TRICKS + g * 6 + 1
            prof[o] = 2 + (prof[o] - 2 + 1) % (n - 2)
            ubers += 1
    for spec in a.ubers.split(",") if a.ubers not in ("", "rotate") else ():
        try:
            cg, v = spec.split("=")
            c, g, v = int(cg.split(":")[0]), int(cg.split(":")[1]), int(v)
            ok = 0 <= c < CHARS and 0 <= g < 6 and 2 <= v < UBER_VARIANTS[g]
        except ValueError:
            ok = False
        if not ok:
            print(f"save_fixture: --ubers {spec!r}: CHAR:GRAB=V (CHAR 0-9, GRAB 0-5, V 2 .. its variants - 1)",
                  file=sys.stderr)
            return 1
        prof[c * RECORD + TRICKS + UBER_GRABS[g] * 6 + 1] = v
        ubers += 1
    name = a.name.encode("ascii")[:11].ljust(12, b"\0")
    body = name + bytes(prof) + b"\x01"
    save = body + struct.pack("<I", crc16(body))
    d = a.out / "mc0" / CARD
    d.mkdir(parents=True, exist_ok=True)
    (d / CARD).write_bytes(save)
    (d / "icon.sys").write_bytes(b"")
    (d / "ssx1.ico").write_bytes(bytes(ICON_BYTES))
    print(f"save_fixture: {d / CARD}: {len(save)} bytes, profile 0's points {before} -> {after}, {ubers} uber "
          f"choices changed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
