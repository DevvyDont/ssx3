#!/usr/bin/env python3
"""finish_input_check.py: does the simulation read a finished rider's pad? (round NC, 2026-12-13;
docs/online/SESSION.md section 40)

A race server's input log (SSX3_NET_INPUT_LOG: pc/net/inputlog.h, every closed frame, each finish crossing and the
server's state hashes) is re-run offline (SSX3_NET_REPLAY, through inputlog_check.py's re-run) in variants identical
to it but for one finished slot's pad:
- "mash": every tick from the slot's finish crossing + 1 to its heat's end (the next heat's first tick, or the log's
  end) gets a mashed pad (every button pressed or released at random, the sticks random, a new pad each tick), the
  way a player mashes while spectating;
- "control": the same mashing over the --window ticks before the crossing (the rider still racing), which must
  change the simulation (the test can see a pad the simulation reads).
Each re-run compares its state hashes with the log's (the original run's): MATCH for every "mash" variant and
MISMATCH for the control say the simulation never reads a finished rider's pad (pc/net/race.cpp PcRaceTickInput
gives a finished rider's slot a neutral pad), so a client may send neutral input from its finish on.

    finish_input_check.py --server EXE --iso ISO --log FILE [--out DIR] [--packs DIR] [--window N] [--keep]
                          [--mash SLOT:FIRST:LAST:MATCH|MISMATCH ...]

--server: a Linux host build (ssx3_host or ssx3_server); --packs: the Track Packs root a track race re-runs on (its
"ssx" / "tricky" folder: the race's mount, as inputlog_check.py's). --mash adds a variant: SLOT's pad mashed over race
ticks FIRST .. LAST, and the re-run's outcome expected (a free ride's lap: its finish line is no crossing the log
holds, as the game's finish is not used there; the window from it to the next lap's start, from the race's log).
Exit 0: every variant as expected; 1: not; 3: refused.
Python's standard library only; run it with -I.
"""
import argparse
import os
import random
import shutil
import sys
import tempfile
import types

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inputlog_check as il   # noqa: E402  (this folder's: the format and the re-run)


def mashed(raw, ticks, slot, first, last, rnd):
    """RAW with SLOT's pad mashed over ticks FIRST .. LAST (its flags kept)."""
    out = bytearray(raw)
    for t in range(first, last + 1):
        for k in range(24):
            v = rnd.choice((0, 255)) if k < 16 else rnd.randrange(256)
            out[(slot * il.COLUMNS + 1 + k) * ticks + t] = v
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--server", required=True)
    ap.add_argument("--iso", default=os.environ.get("SSX3_ISO"))
    ap.add_argument("--log", required=True)
    ap.add_argument("--out")
    ap.add_argument("--packs")
    ap.add_argument("--window", type=int, default=60)
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--mash", action="append", default=[])
    a = ap.parse_args()
    if not a.iso:
        print("finish_input_check: --iso ISO (or $SSX3_ISO) is needed")
        return 2
    head, desc, enc, hashes = il.read_log(a.log)
    ticks, slots = int(head["ticks"]), int(head["slots"])
    raw = il.decode(enc, ticks, slots)
    heats = [int(x) for x in head.get("heats", "0").split()[1:]]
    out = os.path.abspath(a.out or tempfile.mkdtemp(prefix="finish_input_"))  # (the re-run starts in the exe's folder)
    os.makedirs(out, exist_ok=True)
    ra = types.SimpleNamespace(server=a.server, iso=a.iso, sandbox=None, packs=a.packs, timeout=0)
    rnd = random.Random(1)
    variants = []
    for heat, slot, tick, bot in head["finish"]:
        later = [f for f in heats if f > tick]
        last = (later[0] if later else ticks) - 1
        if slot >= slots or last <= tick:
            continue
        variants.append(("mash heat %d slot %d ticks %d-%d (finished at %d)" % (heat, slot, tick + 1, last, tick),
                         mashed(raw, ticks, slot, tick + 1, last, rnd), "MATCH"))
    for m in a.mash:
        slot, first, last, want = m.split(":")
        slot, first, last = int(slot), int(first), min(int(last), ticks - 1)
        if want not in ("MATCH", "MISMATCH") or slot >= slots or first > last:
            print("finish_input_check: --mash %s: SLOT:FIRST:LAST:MATCH|MISMATCH" % m)
            return 2
        variants.append(("mash slot %d ticks %d-%d (--mash)" % (slot, first, last),
                         mashed(raw, ticks, slot, first, last, rnd), want))
    if not variants:
        print("finish_input_check: no finish crossing with ticks after it in %s" % a.log)
        return 1
    if head["finish"]:
        heat, slot, tick, bot = head["finish"][0]
        lo = max(heats[heat - 1] if heat - 1 < len(heats) else 0, tick - a.window)
        variants.append(("control heat %d slot %d ticks %d-%d (before its finish at %d)" % (heat, slot, lo, tick - 1,
                         tick), mashed(raw, ticks, slot, lo, tick - 1, rnd), "MISMATCH"))
    variants.insert(0, ("the log as it is", raw, "MATCH"))
    bad = 0
    for i, (what, data, want) in enumerate(variants):
        path = os.path.join(out, "v%d.ssx3il" % i)
        il.write_log(path, head, desc, il.encode(bytes(data)), hashes)
        try:
            text, secs = il.rerun(ra, path, head, desc, os.path.join(out, "run%d" % i))
        except il.Refused as e:
            print("REFUSED: %s: %s" % (what, e))
            return 3
        got = "MATCH" if ": MATCH" in text else "MISMATCH"
        first = ""
        for line in text.splitlines():
            if "the first state hash that differs" in line:
                first = " (" + line.split("] ", 1)[1] + ")"
        ok = got == want
        bad += not ok
        print("%s %s: %s%s, %.0f s" % ("ok  " if ok else "BAD ", what, got, first, secs))
    if not a.keep and not a.out:
        shutil.rmtree(out, ignore_errors=True)
    print("RESULT: %s" % ("PASS: no finished rider's pad is read" if not bad else "FAIL"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
