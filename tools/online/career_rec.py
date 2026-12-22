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
    tools/online/career_rec.py diff A B [--expect SPEC]     the fields that differ, per record (round K18: the account's
                                                            once); SPEC: the allowed "char:field,..." ("*" any,
                                                            "account" the account's); exit 1 when another differs
                                                            (mBolts.visible: gear items whose flag 0x10 alone changed,
                                                            the working visible flag a load restores from flag 4)
    tools/online/career_rec.py hash FILE                    the hash (checked against the header)
    tools/online/career_rec.py summary FILE [--totals T]    the hub's summary (round K4, CTM3_TECH.md 6.3) as JSON;
                                                            T: a new career job's totals line (the completion)

Round K18 (CTM3_DESIGN.md 2.2 B; CTM3_TECH.md 6.1): one career per account. A record's fields are the account's (FIELDS:
the wallet, medals and bests, peaks, collectibles, Big Challenges, awards, messages: the same in all ten records) or its
rider's own (attributes, gear, uber tricks, difficulty, relations). The game's commits and shop job put the ridden
record's account part into the other nine (pc/ctm/record.h PcCtmAccountShare; share() here), shared() checks it, and
join_riders() makes one career of a stored career from before (ten riders' own: the best of them per field, the money
added up). `diff` names a changed account field once ("account: ..."). Round K18b: the gear that can only be won is the
rider's who wins it: the ext's "items_won" (ten hex masks, a bit per score type) says which medals gave each rider its
item (items_won(), the summary's "items_won").

Round K4: summary_of() is the hub's careers.summary (JSON; round K18: "account": money, medals, best scores,
collectibles, Big Challenges, peaks, completion, the cheat characters owned; "characters": each rider's attributes,
gear owned and worn, uber tricks chosen and owned, its chosen cheat character); totals_of() reads the new career job's
"[ctm] totals ..." line (each location's peak, collectibles and Big Challenges: the game's tables, read at runtime:
the hub keeps them in its records file, never in git).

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
KINDS = {0: "career", 1: "commit", 2: "end", 3: "shop"}     # 3: round K6, a shop job's result (pc/ctm/shop.h)
CHARACTERS = ("Moby", "Kaori", "Allegra", "Mac", "Zoe", "Griff", "Elise", "Nate", "Psymon", "Viggo")  # pc/hub

# cBECharProfileDB's members (include/be/bedbprofile.h): offset, size, name, and round K18's owner: ACCOUNT (one for the
# account: the same in all ten records) or RIDER (each record's own)
ACCOUNT, RIDER = "account", "rider"
FIELDS = [
    (0x000, 4, "bFirstTimeWorldCircuit", ACCOUNT), (0x004, 0x114, "mCollectibles", ACCOUNT),
    (0x118, 0x160, "mMissions", ACCOUNT), (0x278, 4, "peakFlags", ACCOUNT), (0x27C, 4, "locLastHub", ACCOUNT),
    (0x280, 8, "difficulty", RIDER), (0x288, 4, "mpBoltsMap", RIDER), (0x28C, 4, "mNumBolts", RIDER),
    (0x290, 525 * 4, "mBolts", RIDER), (0xAC4, 4, "mMoney", ACCOUNT), (0xAC8, 4, "mTotalMoneyEarned", ACCOUNT),
    (0xACC, 4, "mVisitLocFlags", ACCOUNT), (0xAD0, 0xD0, "mScoreStats", ACCOUNT),
    (0xBA0, 0x18, "mPeakMainEventMedals", ACCOUNT), (0xBB8, 8, "mCareerHighlights", ACCOUNT),
    (0xBC0, 1, "mCharacterID", RIDER), (0xBC1, 0x1E, "mRelations", RIDER), (0xBDF, 7, "statDB", RIDER),
    (0xBE6, 0x1FE, "mTrickChoices", RIDER), (0xDE4, 0x54, "mRiderBest", ACCOUNT), (0xE38, 0xC8, "mMessages", ACCOUNT),
    (0xF00, 4, "mMessageReadBits", ACCOUNT), (0xF04, 4, "mNumMessages", ACCOUNT),
    (0xF08, 8, "mMessageGroupFlags", ACCOUNT), (0xF10, 0x18, "unk_F10", RIDER), (0xF28, 4, "mAwardsReceived", ACCOUNT),
    (0xF2C, 4, "unk_F2C", RIDER), (0xF30, 0x50, "mRewards", ACCOUNT), (0xF80, 8, "mRadioMode", ACCOUNT),
]
assert sum(f[1] for f in FIELDS) == RECORD and all(FIELDS[i][0] + FIELDS[i][1] == FIELDS[i + 1][0]
                                                     for i in range(len(FIELDS) - 1))


def account_ranges() -> list:
    """The account's part of a record as [(offset, size)], adjoining fields as one: pc/ctm/record.cpp's kAccount."""
    out = []
    for off, size, _, owner in FIELDS:
        if owner == ACCOUNT and out and sum(out[-1]) == off:
            out[-1] = (out[-1][0], out[-1][1] + size)
        elif owner == ACCOUNT:
            out.append((off, size))
    return out


def field_of(off: int) -> str:
    for o, n, name, _ in FIELDS:
        if o <= off < o + n:
            return name
    return "?"


def career_hash(records: bytes, ext: bytes) -> bytes:
    return hashlib.sha256(records + ext).digest()


def share(records: bytes, character: int) -> bytes:
    """Round K18: RECORDS with CHARACTER's account part in all ten (pc/ctm/record.cpp PcCtmAccountShare)."""
    recs = bytearray(records)
    for r in range(RECORDS):
        for off, size in account_ranges():
            recs[r * RECORD + off:r * RECORD + off + size] = records[character * RECORD + off:
                                                                     character * RECORD + off + size]
    return bytes(recs)


def shared(records: bytes) -> bool:
    """Round K18: RECORDS is one account's career: all ten hold the same account part."""
    return all(len({records[r * RECORD + off:r * RECORD + off + size] for r in range(RECORDS)}) == 1
               for off, size in account_ranges())


def items_won(ext: dict | None) -> list:
    """Round K18b: each rider's medals that gave it its item (the ext's "items_won": pc/ctm/record.h), as ten lists of
    score types; ten empty ones when absent or malformed."""
    try:
        masks = [int(x, 16) for x in (ext or {}).get("items_won", "").split(" ")]
    except ValueError:
        masks = []
    return [[t for t in range(SCORE_TYPES) if m >> t & 1] for m in masks] if len(masks) == RECORDS \
        else [[] for _ in range(RECORDS)]


def items_won_text(won: list) -> str:
    """items_won's ext value from ten lists of score types."""
    return " ".join("%x" % sum(1 << t for t in w) for w in won)


def golds_of(records: bytes) -> list:
    """Round K18b: the score types each of the ten records has a gold or platinum in: for riders with careers of their
    own (before round K18) the medals that gave each its item."""
    return [[t for t in range(SCORE_TYPES) if struct.unpack_from("<H", records, r * RECORD + 0xAD0 + 8 * t + 2)[0]]
            for r in range(RECORDS)]


LOWER_BETTER = {0, 1, 2, 6, 8, 10, 12, 13, 14, 15, 16}  # mScoreStats' times (the peak runs, the rivals', the Races';
                                    # a rival's points come after its time: 7, 9, 11)
FIRST_EVENT = 12                    # the score types from here on: the event of location type - 12 (0-4 Races, then
RACES = 5                           # the Freestyle courses)
BEST_STATS, BEST_RACE_SECS = 10, 8  # mRiderBest's {value, location} pairs; pair 8 the shortest race


def join_riders(records: bytes, totals: dict | None = None, last: int | None = None) -> bytes:
    """Round K18: one career of RECORDS from before it (ten riders, each with its own progress): the best of the riders
    per field, the money added up. A medal, a Big Challenge, a collectible, an open peak, an award: any rider's; the
    best score or time and the best stats of all; the last station, the messages' list, the playlist and the radio mode
    LAST's (the character last ridden; None: the one that earned the most). The riders' own fields stay. A career that
    is one already comes back unchanged. TOTALS: each location's peak, for the medal counters (else the highest)."""
    if shared(records):
        return records
    recs = [records[r * RECORD:(r + 1) * RECORD] for r in range(RECORDS)]

    def all_of(fmt, off):
        return [struct.unpack_from(fmt, r, off) for r in recs]
    if last is None:
        last = max(range(RECORDS), key=lambda r: struct.unpack_from("<I", recs[r], 0xAC8)[0])
    out = bytearray(recs[last])
    struct.pack_into("<i", out, 0, min(v[0] for v in all_of("<i", 0)))          # the first ride: ridden by any
    for loc in range(LOCATIONS):
        bits = 0
        for v in all_of("<Q", 0x008 + 12 * loc):
            bits |= v[0]
        struct.pack_into("<b", out, 0x004 + 12 * loc, bin(bits).count("1"))
        struct.pack_into("<Q", out, 0x008 + 12 * loc, bits)
    for m in range(MISSIONS):                   # a Big Challenge's word from the rider furthest in it: done (8), open
        struct.pack_into("<I", out, 0x118 + 4 * m, max((v[0] for v in all_of("<I", 0x118 + 4 * m)),    # (not 1)
                                                       key=lambda w: (w & 8, not w & 1, w)))
    played, locked = 0, 0xFFFFFFFF              # the peaks' flags: bits 0-5 a rival's challenge played, 6-19 the locks
    for v in all_of("<I", 0x278):
        played, locked = played | v[0] & 0x3F, locked & v[0]
    struct.pack_into("<I", out, 0x278, played | locked & ~0x3F)
    struct.pack_into("<iI", out, 0xAC4, min(sum(v[0] for v in all_of("<i", 0xAC4)), 0x7FFFFFFF),
                     min(sum(v[0] for v in all_of("<I", 0xAC8)), 0xFFFFFFFF))
    counts = [[0, 0] for _ in range(3)]
    for i in range(SCORE_TYPES):
        v = all_of("<bbHI", 0xAD0 + 8 * i)
        medal = min((x[1] for x in v if x[1] >= 0), default=-1)
        high = [x[3] for x in v if x[3]]
        struct.pack_into("<bbHI", out, 0xAD0 + 8 * i, max(x[0] for x in v), medal, max(x[2] for x in v),
                         (min if i in LOWER_BETTER else max)(high) if high else 0)
        peak = (totals or {}).get("peaks", [])[i - FIRST_EVENT:i - FIRST_EVENT + 1] if i >= FIRST_EVENT else []
        if medal >= 0 and peak and 0 <= peak[0] < 3:
            counts[peak[0]][i - FIRST_EVENT >= RACES] += 1
    for p in range(3):
        for k in range(2):
            off = 0xBA0 + 8 * p + 4 * k
            struct.pack_into("<I", out, off, counts[p][k] if totals else max(v[0] for v in all_of("<I", off)))
    for h in range(8):
        struct.pack_into("<b", out, 0xBB8 + h, max(v[0] for v in all_of("<b", 0xBB8 + h)))
    for k in range(BEST_STATS):
        v = [x for x in all_of("<ii", 0xDE4 + 8 * k) if x[0]]
        if v:
            struct.pack_into("<ii", out, 0xDE4 + 8 * k, *(min if k == BEST_RACE_SECS else max)(v, key=lambda x: x[0]))
    struct.pack_into("<i", out, 0xDE4 + 8 * BEST_STATS, max(v[0] for v in all_of("<i", 0xDE4 + 8 * BEST_STATS)))
    for off, size in ((0xACC, 4), (0xF08, 8), (0xF28, 4), (REWARDS, 0x32), (REWARDS + 0x40, 8)):    # the places seen,
        for i in range(off, off + size):        # the messages' groups, the awards, the rewards and songs: any rider's
            out[i] = 0
            for r in recs:
                out[i] |= r[i]
    both = bytearray(records)
    for off, size in account_ranges():
        both[last * RECORD + off:last * RECORD + off + size] = out[off:off + size]
    return share(bytes(both), last)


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


ATTRIBUTES = ("speed", "accel", "trick", "edging", "spin", "tough", "stability")    # tBEStatDB, eBEAttributes
MEDALS = ("platinum", "gold", "silver", "bronze")   # tBETrackScore.BestMedal 0-3 (eBEMedalID); -1 none
LOCATIONS = 23                  # mCollectibles[23]
SCORE_TYPES = 26                # mScoreStats[26] (be/belibrary getScoreType: 0-11 the backcountry's, 12-25 the events')
MISSIONS = 88                   # mMissions[88]
PEAK2_LOCKED, PEAK3_LOCKED = 1 << 12, 1 << 13       # the bitfield at 0x278
KNOWN_TOTALS = ("peaks", "collectibles", "big_challenges", "missions")


def totals_of(line: str) -> dict:
    """The new career job's totals ("[ctm] totals peaks P,.. collectibles C,.. big_challenges B,.. [missions L,..]",
    pc/ctm/ctm.cpp PcCtmBootJob; the line or its part from "peaks") as lists of ints; {} when it is not one."""
    words = line[line.find("peaks"):].split() if "peaks" in line else []
    out = {}
    for k, v in zip(words[::2], words[1::2]):
        if k in KNOWN_TOTALS:
            try:
                out[k] = [int(x) for x in v.split(",")]
            except ValueError:
                return {}
    return out if {"peaks", "collectibles", "big_challenges"} <= set(out) else {}


def completion(rec: bytes, totals: dict | None):
    """The career's percentage as the game's own stats screen computes it (src/fe/uitemplatemap.cpp): the events won
    (score types 12-25, gold or platinum: of 14), the backcountry's medals (types 0-11, any: of 12), Big Challenges
    done of all, collectibles found of all, the highlights' levels (of 24); each a fifth. None without totals."""
    if not totals:
        return None
    scores = [struct.unpack_from("<bbHI", rec, 0xAD0 + 8 * i) for i in range(SCORE_TYPES)]
    done = sum(1 for _, m, _, _ in scores[12:26] if 0 <= m < 2)
    gold = sum(1 for _, m, _, _ in scores[0:12] if m >= 0)
    peaks = totals["peaks"]
    on = [loc for loc in range(min(len(peaks), LOCATIONS)) if 0 <= peaks[loc] < 3]
    bc_total = sum(totals["big_challenges"][loc] for loc in on if loc < len(totals["big_challenges"]))
    col_total = sum(totals["collectibles"][loc] for loc in on if loc < len(totals["collectibles"]))
    bc = sum(1 for m in range(MISSIONS) if struct.unpack_from("<I", rec, 0x118 + 4 * m)[0] & 8)
    col = sum(struct.unpack_from("<b", rec, 0x004 + 12 * loc)[0] for loc in on)
    hl = sum(struct.unpack_from("<8b", rec, 0xBB8))
    f32 = lambda x: struct.unpack("<f", struct.pack("<f", x))[0]   # noqa: E731 (the game's single precision)
    pct = f32((f32(done * f32(1 / 14)) + f32(gold * f32(1 / 12)) + f32(bc / bc_total if bc_total else 0)
               + f32(col / col_total if col_total else 0) + f32(hl * f32(1 / 24))) * 20)
    return 100 if pct == 100.0 else min(int(pct), 99) if pct >= 99.0 else int(pct)


UBER_GRABS = (0, 1, 2, 3, 4, 9)  # round DS / K7: the grabs with ubers (kGrabButtons L2, L1, R1, R2, L2+L1, R1+R2)
UBER_VARIANTS = (6, 6, 6, 6, 11, 11)    # kGrabDB's numUbers of each (the store offers 2 .. n - 1)
TRICKS = 0xBE6                  # mTrickChoices: 85 six-byte grab entries {first, second choice, for sale, offered}
REWARDS = 0xF30                 # mRewards (tRewardBits); its bCheatChars at +0x27: bit id - 10 (cBERewardInterface)
CHEAT_FIRST, CHEAT_BITS = 10, 24


def ubers_of(rec: bytes) -> dict:
    """Round K7: the record's uber tricks (cBEBAGTInterface's view of mTrickChoices): each uber grab's chosen
    second-tier variant (the entry's second byte: chooseUberVar, setSuperUberVar) and the variants it owns (offered,
    isUberOffered's mask at +4, and no longer for sale, isUberForSale's at +2: the uber-trick store's equip rule)."""
    chosen, owned = [], []
    for g, n in zip(UBER_GRABS, UBER_VARIANTS):
        _, second, sale, offered = struct.unpack_from("<BBHH", rec, TRICKS + 6 * g)
        chosen.append(second)
        owned.append([v for v in range(2, n) if offered >> v & 1 and not sale >> v & 1])
    return {"chosen": chosen, "owned": owned}


def cheats_of(rec: bytes) -> list:
    """Round K7: the cheat characters this character owns (cBERewardInterface::isCheatCharOwned: bCheatChars' bit
    id - 10), as ids."""
    bits = rec[REWARDS + 0x27:REWARDS + 0x27 + 3]
    return [CHEAT_FIRST + b for b in range(CHEAT_BITS) if bits[b // 8] >> (b % 8) & 1]


def cheat_choices(ext: dict | None) -> list:
    """Round K7: each character's chosen cheat character (the ext's "cheats": ten ids, 0 none; the shop job's equip
    order writes it, checked against the record's owned ones), [0] * 10 when absent or malformed."""
    v = (ext or {}).get("cheats", "").split()
    try:
        out = [int(x) for x in v]
    except ValueError:
        return [0] * RECORDS
    return out if len(out) == RECORDS and all(x == 0 or CHEAT_FIRST <= x < CHEAT_FIRST + CHEAT_BITS for x in out) \
        else [0] * RECORDS


def rider_summary(rec: bytes) -> dict:
    """Round K18: what is a rider's own in its record: the attributes, the gear owned and worn, the uber tricks."""
    nbolts = struct.unpack_from("<i", rec, 0x28C)[0]
    owned, worn = [], []
    for b in range(min(max(nbolts, 0), 525)):
        bid, flags = struct.unpack_from("<hH", rec, 0x290 + 4 * b)
        if bid >= 0 and flags & 2:
            owned.append(bid)
        if bid >= 0 and flags & 4:
            worn.append(bid)
    return {"attributes": dict(zip(ATTRIBUTES, struct.unpack_from("<7b", rec, 0xBDF))), "owned": owned, "worn": worn,
            "ubers": ubers_of(rec)}


def account_summary(rec: bytes, totals: dict | None = None) -> dict:
    """Round K18: what is the account's in a record (the same in all ten): the money, the progress, the rewards."""
    money, earned = struct.unpack_from("<iI", rec, 0xAC4)
    medals = [list(struct.unpack_from("<II", rec, 0xBA0 + 8 * p)) for p in range(3)]
    scores = []
    for i in range(SCORE_TYPES):
        played, medal, golds, high = struct.unpack_from("<bbHI", rec, 0xAD0 + 8 * i)
        scores.append({"played": bool(played), "medal": MEDALS[medal] if 0 <= medal < 4 else None,
                       "golds": golds, "best": high})
    flakes = [struct.unpack_from("<b", rec, 0x004 + 12 * loc)[0] for loc in range(LOCATIONS)]
    missions = [m for m in range(MISSIONS) if struct.unpack_from("<I", rec, 0x118 + 4 * m)[0] & 8]
    peak_flags, last_hub = struct.unpack_from("<Ii", rec, 0x278)
    out = {"money": money, "earned": earned, "cheats": cheats_of(rec),
           "medals": medals, "scores": scores, "collectibles": flakes, "collectibles_total": sum(flakes),
           "big_challenges": missions, "peak2": not peak_flags & PEAK2_LOCKED, "peak3": not peak_flags & PEAK3_LOCKED,
           "last_hub": last_hub, "visited": "%08x" % struct.unpack_from("<I", rec, 0xACC)[0],
           "highlights": list(struct.unpack_from("<8b", rec, 0xBB8)),
           "first_time": bool(struct.unpack_from("<i", rec, 0)[0])}
    if totals and totals.get("missions"):
        locs = totals["missions"]
        out["big_challenges_by_location"] = [sum(1 for m in missions if m < len(locs) and locs[m] == loc)
                                             for loc in range(LOCATIONS)]
    pct = completion(rec, totals)
    if pct is not None:
        out["completion"] = pct
    return out


def summary_of(records: bytes, ext: dict | None = None, totals: dict | None = None) -> dict:
    """The hub's careers.summary (round K4; round K18): the account's part (account_summary: every record's), each
    rider's own (rider_summary, by name) with its chosen cheat character, and the ext's values."""
    assert len(records) == CAREER
    acct = account_summary(records[:RECORD], totals)
    chars = {CHARACTERS[r].lower(): rider_summary(records[r * RECORD:(r + 1) * RECORD]) for r in range(RECORDS)}
    for r, c in enumerate(cheat_choices(ext)):  # round K7: the chosen cheat character, only one the account owns
        chars[CHARACTERS[r].lower()]["cheat"] = c if c in acct["cheats"] else 0
    for r, w in enumerate(items_won(ext)):      # round K18b: the medals that gave this rider its item (score types)
        chars[CHARACTERS[r].lower()]["items_won"] = w
    return {"format": FORMAT, "ext": dict(ext or {}), "account": acct, "characters": chars}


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
    print("one career for the account (round K18): %s" % ("yes" if shared(c["records"]) else "NO: ten riders' own"))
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
    one = shared(a) and shared(b)               # round K18: one career an account: its fields named once
    rows = [("account", "account", a[:RECORD], b[:RECORD])] if one else []
    rows += [(str(r), "record %d (%s)" % (r, CHARACTERS[r]), a[r * RECORD:(r + 1) * RECORD],
              b[r * RECORD:(r + 1) * RECORD]) for r in range(RECORDS)]
    owner = {f[2]: f[3] for f in FIELDS}
    for key, label, ra, rb in rows:
        fields = {}
        for off in range(RECORD):
            if ra[off] != rb[off] and not BOLTS_MAP <= off < BOLTS_MAP + 4:
                name = field_of(off)
                if one and (owner[name] == ACCOUNT) != (key == "account"):
                    continue
                if name == "mBolts" and (off - 0x290) % 4 == 2 and ra[off] ^ rb[off] == 0x10 and \
                        ra[off + 1] == rb[off + 1]:
                    name = "mBolts.visible"     # flag 0x10 alone: the working visible flag (a load sets it from 4)
                fields.setdefault(name, []).append(off)
        for name, offs in fields.items():
            ok = (key, name) in allowed or ("*", name) in allowed or (key, "*") in allowed
            bad += not ok
            extra = ""
            if name in ("mMoney", "mTotalMoneyEarned"):
                fmt = "<i" if name == "mMoney" else "<I"
                o = 0xAC4 if name == "mMoney" else 0xAC8
                extra = " (%d -> %d)" % (struct.unpack_from(fmt, ra, o)[0], struct.unpack_from(fmt, rb, o)[0])
            print("  %s: %s: %d bytes at +0x%03x..+0x%03x%s%s" % (label, name, len(offs), offs[0], offs[-1], extra,
                                                                  "" if ok else "  UNEXPECTED"))
    print("diff: %s" % ("as expected" if not bad else "%d unexpected field(s)" % bad))
    return 1 if bad else 0


def cmd_summary(args) -> int:
    import json
    c = parse(Path(args.file).read_bytes())
    totals = totals_of(Path(args.totals).read_text()) if args.totals else None
    print(json.dumps(summary_of(c["records"], c["ext"], totals), indent=1, sort_keys=True))
    return 0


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
    p = sub.add_parser("summary")
    p.add_argument("file")
    p.add_argument("--totals", default="", help="a file holding the new career job's totals line")
    args = ap.parse_args()
    try:
        if args.cmd == "from-dump":
            return cmd_from(args, 0, CAREER)
        if args.cmd == "from-save":
            return cmd_from(args, 12, SAVE)
        return {"store": cmd_store, "show": cmd_show, "diff": cmd_diff, "hash": cmd_hash,
                "summary": cmd_summary}[args.cmd](args)
    except (ValueError, OSError) as e:
        print("career_rec: %s" % e, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
