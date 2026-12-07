#!/usr/bin/env python3
"""save_fixture.py: a non-fresh memory card save for the online gates (round N6, notes/online/SESSION.md section 21).

Round N6's desync: the boot's autoload loaded a player's career save before the online races copied "the boot's
profiles", so that player's AI riders rode with their career's records on their machine only. A gate that starts
from a fresh save cannot see that class of bug; this tool makes a save to start from instead, never from a player's
folder: the career save BASLUS-20772-GAM0001 in the layout of cBESaveInterface::generateSaveProfile (the 12-byte
rider name, profile 0's ten character records of 0xF88 bytes, the character flag byte, then MEM_crc16 of all that,
seed 0xFBEA, as a 4-byte word), from the game's own profile 0 as the boot copies it (the exe's test knob
SSX3_NET_TABLES_DUMP=FILE), with every character's seven attributes (tBEStatDB at 0xBDF) raised. The game loads it
at boot as it does a player's (round N6 checked it: a build before the fix rode its records, profile 0's points
700), and its records differ from the boot's.

    tools/online/save_fixture.py --tables FILE --out DIR [--raise N] [--name NAME]

FILE: the dump (39,760 bytes). DIR: the save folder to make: DIR/mc0/BASLUS-20772-GAM0001/ with the save, an empty
icon.sys and a zero-filled ssx1.ico of the game's size (the autoload skips a folder with no icon.sys, or an icon of
another size; it reads neither's contents). The dump and the save hold the game's own records: keep them outside
the repos. N: added to each attribute, capped at 10 (default 5: profile 0's points 350 -> 700, as a
played career's). NAME: the rider name (default FIXTURE).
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
    name = a.name.encode("ascii")[:11].ljust(12, b"\0")
    body = name + bytes(prof) + b"\x01"
    save = body + struct.pack("<I", crc16(body))
    d = a.out / "mc0" / CARD
    d.mkdir(parents=True, exist_ok=True)
    (d / CARD).write_bytes(save)
    (d / "icon.sys").write_bytes(b"")
    (d / "ssx1.ico").write_bytes(bytes(ICON_BYTES))
    print(f"save_fixture: {d / CARD}: {len(save)} bytes, profile 0's points {before} -> {after}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
