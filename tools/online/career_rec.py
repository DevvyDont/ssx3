#!/usr/bin/env python3
"""career_rec.py: the career file of online Conquer the Mountain (round K1, docs/online/CTM3_TECH.md 6.2).

A career is the game's own ten character records (cBECharProfileDB, 0xF88 bytes each, the retail layout) with each
record's heap pointer at +0x288 (mpBoltsMap) zeroed, plus a small PC-only text (ext: "key value" lines), named by the
SHA-256 of the records then the ext. The career file holds one (pc/ctm/record.h has the layout; this tool and the game
read and write it alike): a 0x80-byte header ("SSX3CAR1"; the format, sizes, the kind, a commit's number, tick, slot,
character, base hash and segment seed; the hash), the records, the ext. A race descriptor names each human's career
by its hash ("career_rec <slot> <hex>"); the game reads SSX3_CAREER_DIR/<hash>.ssx3car and writes its commits as
career-<seq>-s<slot>.ssx3car in SSX3_CAREER_OUT. The hub (round K4) stores careers and commits from these files.

    tools/online/career_rec.py from-dump DUMP --out FILE    the game's profile 0 (SSX3_NET_TABLES_DUMP, 39,760 bytes)
    tools/online/career_rec.py from-save SAVE --out FILE    a career save (BASLUS-20772-GAM0001, 39,777 bytes)
    tools/online/career_rec.py store FILE DIR               copies FILE to DIR/<hash>.ssx3car; prints the hash
    tools/online/career_rec.py show FILE [--char N]         the header, each character's money, collectibles, ...
    tools/online/career_rec.py diff A B [--expect SPEC]     the fields that differ, per record; SPEC: the allowed
                                                            "char:field,..." ("*" any); exit 1 when another differs
                                                            (mBolts.visible: gear items whose flag 0x10 alone changed,
                                                            the working visible flag a load restores from flag 4)
    tools/online/career_rec.py hash FILE                    the hash (checked against the header)

A dump, a save and a career file hold the game's own records (disc data): keep them outside the repos.
"""
import argparse
import hashlib
import shutil
import struct
import sys
from pathlib import Path

MAGIC = b"SSX3CAR1"
HEADER = 0x80
FORMAT = 1
RECORDS = 10
RECORD = 0xF88                  # sizeof(cBECharProfileDB)
BOLTS_MAP = 0x288               # mpBoltsMap, a host pointer: zero in a career file
EXT_MAX = 1024
CAREER = RECORDS * RECORD       # 39,760: a dump's size
SAVE = 12 + CAREER + 1 + 4      # 39,777: the rider name, the records, the flag byte, MEM_crc16 as a word
KINDS = {0: "career", 1: "commit", 2: "end"}
CHARACTERS = ("Moby", "Kaori", "Allegra", "Mac", "Zoe", "Griff", "Elise", "Nate", "Psymon", "Viggo")  # pc/hub

# cBECharProfileDB's members (include/be/bedbprofile.h): offset, size, name
FIELDS = [
    (0x000, 4, "bFirstTimeWorldCircuit"), (0x004, 0x114, "mCollectibles"), (0x118, 0x160, "mMissions"),
    (0x278, 4, "peakFlags"), (0x27C, 4, "locLastHub"), (0x280, 8, "difficulty"), (0x288, 4, "mpBoltsMap"),
    (0x28C, 4, "mNumBolts"), (0x290, 525 * 4, "mBolts"), (0xAC4, 4, "mMoney"), (0xAC8, 4, "mTotalMoneyEarned"),
    (0xACC, 4, "mVisitLocFlags"), (0xAD0, 0xD0, "mScoreStats"), (0xBA0, 0x18, "mPeakMainEventMedals"),
    (0xBB8, 8, "mCareerHighlights"), (0xBC0, 1, "mCharacterID"), (0xBC1, 0x1E, "mRelations"),
    (0xBDF, 7, "statDB"), (0xBE6, 0x1FE, "mTrickChoices"), (0xDE4, 0x54, "mRiderBest"),
    (0xE38, 0xC8, "mMessages"), (0xF00, 4, "mMessageReadBits"), (0xF04, 4, "mNumMessages"),
    (0xF08, 8, "mMessageGroupFlags"), (0xF10, 0x18, "unk_F10"), (0xF28, 4, "mAwardsReceived"),
    (0xF2C, 4, "unk_F2C"), (0xF30, 0x50, "mRewards"), (0xF80, 8, "mRadioMode"),
]
assert sum(f[1] for f in FIELDS) == RECORD and all(FIELDS[i][0] + FIELDS[i][1] == FIELDS[i + 1][0]
                                                     for i in range(len(FIELDS) - 1))


def field_of(off: int) -> str:
    for o, n, name in FIELDS:
        if o <= off < o + n:
            return name
    return "?"


def career_hash(records: bytes, ext: bytes) -> bytes:
    return hashlib.sha256(records + ext).digest()


def build(records: bytes, ext: bytes = b"", kind: int = 0, seq: int = 0, tick: int = -1, slot: int = -1,
          character: int = -1, base: bytes = bytes(32), seed: int = 0) -> bytes:
    """A career file (a career's: kind 0, the commit fields empty)."""
    assert len(records) == CAREER and len(ext) <= EXT_MAX
    recs = bytearray(records)
    for r in range(RECORDS):
        recs[r * RECORD + BOLTS_MAP:r * RECORD + BOLTS_MAP + 4] = bytes(4)
    head = MAGIC + struct.pack("<6I3i", HEADER, FORMAT, RECORDS, RECORD, len(ext), kind, seq, tick, slot)
    head += struct.pack("<i", character) + base + career_hash(bytes(recs), ext) + struct.pack("<I", seed)
    head += bytes(HEADER - len(head))
    return head + bytes(recs) + ext


def parse(data: bytes) -> dict:
    """A career file's fields; raises ValueError as the game refuses it (pc/ctm/record.cpp PcCtmFileParse)."""
    if len(data) < HEADER or data[:8] != MAGIC:
        raise ValueError("not a career file")
    header, fmt, records, size, ext, kind, seq = struct.unpack_from("<7I", data, 8)
    tick, slot, character = struct.unpack_from("<3i", data, 0x24)
    if (header, fmt, records, size) != (HEADER, FORMAT, RECORDS, RECORD) or ext > EXT_MAX:
        raise ValueError("another layout (header %d, format %d, %d x %d, ext %d)" % (header, fmt, records, size, ext))
    if len(data) != HEADER + CAREER + ext:
        raise ValueError("%d bytes, the header says %d" % (len(data), HEADER + CAREER + ext))
    recs = data[HEADER:HEADER + CAREER]
    extb = data[HEADER + CAREER:]
    for r in range(RECORDS):
        if recs[r * RECORD + BOLTS_MAP:r * RECORD + BOLTS_MAP + 4] != bytes(4):
            raise ValueError("record %d holds a pointer at +0x288" % r)
    lines = extb.decode("ascii").split("\n") if extb else []
    if extb and (lines[-1] != "" or any(" " not in ln for ln in lines[:-1])):
        raise ValueError("the ext is not \"key value\" lines")
    keys = [ln.split(" ", 1)[0] for ln in lines[:-1]]
    if keys != sorted(set(keys)):
        raise ValueError("the ext's keys are not in order")
    h = career_hash(recs, extb)
    if h != data[0x50:0x70]:
        raise ValueError("the hash %s is not the content's %s" % (data[0x50:0x70].hex()[:12], h.hex()[:12]))
    return {"kind": kind, "seq": seq, "tick": tick, "slot": slot, "character": character,
            "base": data[0x30:0x50], "hash": h, "seed": struct.unpack_from("<I", data, 0x70)[0],
            "records": recs, "ext": dict(ln.split(" ", 1) for ln in lines[:-1])}


def summary(rec: bytes) -> dict:
    collected = sum(struct.unpack_from("<b", rec, 0x004 + 12 * loc)[0] for loc in range(23))
    nbolts = struct.unpack_from("<i", rec, 0x28C)[0]
    owned = shown = 0
    for b in range(min(max(nbolts, 0), 525)):
        flags = struct.unpack_from("<H", rec, 0x290 + 4 * b + 2)[0]
        owned += bool(flags & 2)        # bought (cBECharProfileDB::setBoltBought)
        shown += bool(flags & 4)        # worn, as saved (0x10: the working copy)
    money, earned = struct.unpack_from("<iI", rec, 0xAC4)
    return {"money": money, "earned": earned, "collectibles": collected, "points": sum(rec[0xBDF:0xBE6]),
            "bolts": nbolts, "owned": owned, "shown": shown, "first_time": struct.unpack_from("<i", rec, 0)[0],
            "visited": "%08x" % struct.unpack_from("<I", rec, 0xACC)[0]}


def records_of(path: Path) -> bytes:
    data = path.read_bytes()
    return parse(data)["records"] if data[:8] == MAGIC else data


def cmd_from(args, offset: int, size: int) -> int:
    data = Path(args.src).read_bytes()
    if len(data) != size:
        print("%s: %d bytes, not %d" % (args.src, len(data), size), file=sys.stderr)
        return 2
    out = build(data[offset:offset + CAREER])
    Path(args.out).write_bytes(out)
    print(parse(out)["hash"].hex())
    return 0


def cmd_store(args) -> int:
    data = Path(args.file).read_bytes()
    h = parse(data)["hash"].hex()
    Path(args.dir).mkdir(parents=True, exist_ok=True)
    shutil.copyfile(args.file, Path(args.dir) / (h + ".ssx3car"))
    print(h)
    return 0


def cmd_show(args) -> int:
    c = parse(Path(args.file).read_bytes())
    print("%s: %s %d, tick %d, slot %d, character %d, seed %u" % (args.file, KINDS.get(c["kind"], "?"), c["seq"],
                                                                 c["tick"], c["slot"], c["character"], c["seed"]))
    print("hash %s\nbase %s\next %s" % (c["hash"].hex(), c["base"].hex(), c["ext"]))
    for r in range(RECORDS):
        if args.char is not None and r != args.char:
            continue
        s = summary(c["records"][r * RECORD:(r + 1) * RECORD])
        print("  %d %-8s money $%d earned $%u collectibles %d points %d bolts %d owned %d shown %d first %d visited "
              "%s" % (r, CHARACTERS[r], s["money"], s["earned"], s["collectibles"], s["points"], s["bolts"],
                      s["owned"], s["shown"], s["first_time"], s["visited"]))
    return 0


def cmd_diff(args) -> int:
    a, b = records_of(Path(args.a)), records_of(Path(args.b))
    allowed = set()
    for item in (args.expect.split(",") if args.expect else []):
        ch, _, name = item.partition(":")
        allowed.add((ch.strip(), name.strip()))
    bad = 0
    for r in range(RECORDS):
        ra, rb = a[r * RECORD:(r + 1) * RECORD], b[r * RECORD:(r + 1) * RECORD]
        fields = {}
        for off in range(RECORD):
            if ra[off] != rb[off] and not BOLTS_MAP <= off < BOLTS_MAP + 4:
                name = field_of(off)
                if name == "mBolts" and (off - 0x290) % 4 == 2 and ra[off] ^ rb[off] == 0x10 and \
                        ra[off + 1] == rb[off + 1]:
                    name = "mBolts.visible"     # flag 0x10 alone: the working visible flag (a load sets it from 4)
                fields.setdefault(name, []).append(off)
        for name, offs in fields.items():
            ok = (str(r), name) in allowed or ("*", name) in allowed or (str(r), "*") in allowed
            bad += not ok
            extra = ""
            if name in ("mMoney", "mTotalMoneyEarned"):
                fmt = "<i" if name == "mMoney" else "<I"
                o = 0xAC4 if name == "mMoney" else 0xAC8
                extra = " (%d -> %d)" % (struct.unpack_from(fmt, ra, o)[0], struct.unpack_from(fmt, rb, o)[0])
            print("  record %d (%s): %s: %d bytes at +0x%03x..+0x%03x%s%s" % (r, CHARACTERS[r], name, len(offs),
                  offs[0], offs[-1], extra, "" if ok else "  UNEXPECTED"))
    print("diff: %s" % ("as expected" if not bad else "%d unexpected field(s)" % bad))
    return 1 if bad else 0


def cmd_hash(args) -> int:
    print(parse(Path(args.file).read_bytes())["hash"].hex())
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("from-dump")
    p.add_argument("src")
    p.add_argument("--out", required=True)
    p = sub.add_parser("from-save")
    p.add_argument("src")
    p.add_argument("--out", required=True)
    p = sub.add_parser("store")
    p.add_argument("file")
    p.add_argument("dir")
    p = sub.add_parser("show")
    p.add_argument("file")
    p.add_argument("--char", type=int)
    p = sub.add_parser("diff")
    p.add_argument("a")
    p.add_argument("b")
    p.add_argument("--expect", default="")
    p = sub.add_parser("hash")
    p.add_argument("file")
    args = ap.parse_args()
    try:
        if args.cmd == "from-dump":
            return cmd_from(args, 0, CAREER)
        if args.cmd == "from-save":
            return cmd_from(args, 12, SAVE)
        return {"store": cmd_store, "show": cmd_show, "diff": cmd_diff, "hash": cmd_hash}[args.cmd](args)
    except (ValueError, OSError) as e:
        print("career_rec: %s" % e, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
