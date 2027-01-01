"""Online Conquer the Mountain's store, sessions and calls, on a fake race server."""
import hashlib
import json
import os
import queue
import re
import shutil
import struct
import sys
import tempfile
import time
import types

from .. import (
    accounts, admin, api, career, career_boards, career_sessions, career_store, core, fixture, gear, lobbies, parties,
    races, records)


CTM_FAKE_SERVER = r'''#!/usr/bin/env python3
"""career_self_test's stand-in for a CTM server (round K4): the new career job, then each segment as its descriptor
says (world 17: a Transport to 0; world 0 at -1: Snow Jam's gate; event 0: won; world 0 after the event: a crash once,
a commit file left without its line; world 1: Quit). Made-up records, never the game's; the ridden record's account part
in all ten at every commit, as pc/ctm writes them (round K18: CR.share)."""
import os, re, struct, sys, time
sys.path.insert(0, CR_DIR)
import career_rec as CR
env = os.environ


def say(line):
    print(line, file=sys.stderr, flush=True)


if env.get("SSX3_CTM_NEW_CAREER"):
    recs = bytearray(CR.CAREER)
    for r in range(10):
        b = r * CR.RECORD
        recs[b + 0xBDF:b + 0xBE6] = bytes([5] * 7)
        struct.pack_into("<IiI", recs, b + 0x278, 3 << 12, 17, 0)
        struct.pack_into("<i", recs, b + 0, 1)
        for i in range(26):
            struct.pack_into("<bbHI", recs, b + 0xAD0 + 8 * i, 0, -1, 0, 0)
        # round K7: gear 7 (owned), 8 (owned, worn), 9 (not owned); each uber grab's variant 2 owned and chosen,
        # grab 0's 4 owned and 3 for sale; cheat character 12 owned
        struct.pack_into("<i", recs, b + 0x28C, 3)
        struct.pack_into("<hHhHhH", recs, b + 0x290, 7, 2, 8, 6, 9, 0)
        for grab in CR.UBER_GRABS:
            struct.pack_into("<BBHH", recs, b + CR.TRICKS + 6 * grab, 2, 2, 8 if grab == 0 else 0,
                             0x1C if grab == 0 else 4)
        recs[b + CR.REWARDS + 0x27] = 1 << 2
    data = CR.build(bytes(recs))
    with open(env["SSX3_CTM_NEW_CAREER"], "wb") as f:
        f.write(data)
    say("[ctm] new career %s file %s (written)" % (CR.parse(data)["hash"].hex(), env["SSX3_CTM_NEW_CAREER"]))
    say("[ctm] totals peaks " + ",".join(["0"] * 22) + " collectibles " + ",".join(["10"] * 22)
        + " big_challenges " + ",".join(["4"] * 22))
    sys.exit(0)
if env.get("SSX3_CTM_SHOP"):             # round K6: the shop job (made-up rules: $100 a point, $500 an item; 9999
    order = open(env["SSX3_CTM_SHOP"]).read().splitlines()  # is another rider's)
    base, ch = order[1].split()[1], int(order[2].split()[1])
    old = CR.parse(open(os.path.join(env["SSX3_CAREER_DIR"], base + ".ssx3car"), "rb").read())
    recs, cheats = bytearray(old["records"]), CR.cheat_choices(old["ext"])
    at, rb = ch * CR.RECORD + 0xAC4, ch * CR.RECORD
    cash = struct.unpack_from("<i", recs, at)[0]
    rec = bytes(recs[rb:rb + CR.RECORD])
    for ln in order[3:]:
        k, *v = ln.split()
        cost = 100 * int(v[1]) if k == "attribute" else 500 if k == "buy" else 0
        if k == "buy" and v[0] == "9999":
            say("[ctm] shop refused: item 9999: not this rider's gear")
            sys.exit(4)
        if cost > cash:
            say("[ctm] shop refused: too little money")
            sys.exit(4)
        cash -= cost
        if k == "attribute":
            recs[ch * CR.RECORD + 0xBDF + int(v[0])] += int(v[1])
        elif k == "worn":                  # round K7: equip (owned only), as the game's rules
            n = struct.unpack_from("<i", recs, rb + 0x28C)[0]
            ids = [int(x) for x in v]
            for i in range(n):
                bid, fl = struct.unpack_from("<hH", recs, rb + 0x290 + 4 * i)
                if bid in ids and not fl & 2:
                    say("[ctm] shop refused: item %d: not owned" % bid)
                    sys.exit(4)
                struct.pack_into("<hH", recs, rb + 0x290 + 4 * i, bid, (fl | 4) if bid in ids else (fl & ~4))
        elif k == "uber":
            g, var = int(v[0]), int(v[1])
            if var != CR.ubers_of(rec)["chosen"][g] and var not in CR.ubers_of(rec)["owned"][g]:
                say("[ctm] shop refused: uber trick %d of grab %d: not owned" % (var, g))
                sys.exit(4)
            recs[rb + CR.TRICKS + 6 * CR.UBER_GRABS[g] + 1] = var
        elif k == "cheat":
            if int(v[0]) and int(v[0]) not in CR.cheats_of(rec):
                say("[ctm] shop refused: cheat character %s: not unlocked" % v[0])
                sys.exit(4)
            cheats[ch] = int(v[0])
    struct.pack_into("<i", recs, at, cash)
    ext = dict(old["ext"], cheats=" ".join(str(c) for c in cheats)) if any(cheats) else dict(old["ext"])
    ext_b = "".join("%s %s\n" % kv for kv in sorted(ext.items())).encode()
    data = CR.build(CR.share(bytes(recs), ch), ext_b, 3, 1, -1, -1, ch, bytes.fromhex(base), 0)
    path = os.path.join(env["SSX3_CAREER_OUT"], "shop-%s.ssx3car" % CR.parse(data)["hash"].hex()[:12])
    with open(path, "wb") as f:
        f.write(data)
    say("[ctm] shop ok base %s hash %s file %s character %d; money $%d" % (base, CR.parse(data)["hash"].hex(), path,
                                                                           ch, cash))
    sys.exit(0)
if env.get("SSX3_SERVER_STANDBY") == "1":   # round COFLOW: started ahead: its race's environment, then "go"
    for ln in iter(sys.stdin.readline, ""):
        if ln == "go\n":
            break
        env.update([ln.rstrip("\n").split("=", 1)] if "=" in ln else [])
    else:
        sys.exit(0)
lines = open(env["SSX3_RACE"]).read().splitlines()
desc = {ln.split(" ", 1)[0]: ln.split(" ", 1)[1] for ln in lines if " " in ln and not ln.startswith("slot ")}
if desc.get("career") == "2":           # round K9: a co-op world: two careers, each collectible paid to both, commits
    bases = {int(ln.split()[1]): ln.split()[2] for ln in lines if ln.startswith("career_rec ")}   # in pairs
    chars = {int(ln.split()[1]): int(re.search(r"char (\d+)", ln).group(1)) for ln in lines if ln.startswith("slot ")}
    cr = {s: bytearray(CR.parse(open(os.path.join(env["SSX3_CAREER_DIR"], bases[s] + ".ssx3car"), "rb").read())
                       ["records"]) for s in (0, 1)}
    out = env["SSX3_CAREER_OUT"]
    say("[net] server: listening on " + env["SSX3_SERVER"])
    time.sleep(0.2)

    def pay(n):
        for s in (0, 1):
            at = chars[s] * CR.RECORD + 0xAC4
            struct.pack_into("<iI", cr[s], at, struct.unpack_from("<i", cr[s], at)[0] + n,
                             struct.unpack_from("<I", cr[s], at + 4)[0] + n)

    def pair(seq, kind, tick, why, outside=False):
        for s in (0, 1):
            path = os.path.join(out, "career-%03d-s%d.ssx3car" % (seq, s))
            data = CR.build(CR.share(bytes(cr[s]), chars[s]), b"", kind, seq, tick, s, chars[s],
                            bytes.fromhex(bases[s]), 1)
            with open(path, "wb") as f:
                f.write(data)
            say("[ctm] commit %d kind %s tick %d slot %d character %d base %s hash %s file %s (%s); money $0 (+0)"
                % (seq, "end" if kind == 2 else "commit", tick, s, chars[s], bases[s], CR.parse(data)["hash"].hex(),
                   "/etc/passwd" if outside and s == 1 else path, why))
        time.sleep(0.1)
    gate = os.path.exists(os.path.join(os.path.dirname(os.path.dirname(out)), "coop_gate"))   # (round K11's test)
    runs = os.path.dirname(os.path.dirname(out))
    rival = os.path.exists(os.path.join(runs, "coop_rival"))     # (round K11b's test)

    def one(seq, s, kind, tick, why):   # (round K12: one slot's commit: the other parked)
        path = os.path.join(out, "career-%03d-s%d.ssx3car" % (seq, s))
        data = CR.build(CR.share(bytes(cr[s]), chars[s]), b"", kind, seq, tick, s, chars[s],
                        bytes.fromhex(bases[s]), 1)
        with open(path, "wb") as f:
            f.write(data)
        say("[ctm] commit %d kind %s tick %d slot %d character %d base %s hash %s file %s (%s); money $0 (+0)"
            % (seq, "end" if kind == 2 else "commit", tick, s, chars[s], bases[s], CR.parse(data)["hash"].hex(),
               path, why))
        time.sleep(0.1)
    stage = int(open(os.path.join(runs, "k12_stage")).read()) if os.path.exists(os.path.join(runs, "k12_stage")) \
        else -1
    if stage >= 0:
        open(os.path.join(runs, "k12_stage"), "w").write(str(stage + 1))
    if stage in (1, 80, 81, 82, 83):    # round COLODGE: one asked at the lodge's door, the other said yes
        pay(500)
        say("[ctm] boundary station arg 4 location 17 ai_tick 700 race_tick 700")
        pair(1, 2, 699, "boundary: a station's menu")
        sys.exit(0)
    if stage == 0:                      # round K12: a park (slot 1 drops), the rider's commits alone, the hub's regroup
        pk, rd = 1, 0
        pay(500)
        pair(1, 1, 600, "the interval")
        say("[ctm] park slot %d kind drop location 14 race_tick 650 commit 1: rider %d is held (a test)" % (pk, pk))
        at = chars[rd] * CR.RECORD + 0xAC4
        struct.pack_into("<i", cr[rd], at, struct.unpack_from("<i", cr[rd], at)[0] + 300)
        one(2, rd, 1, 1200, "the interval")
        end = time.time() + 20
        while time.time() < end and "regroup" not in open(env["SSX3_CTL"]).read():
            time.sleep(0.1)
        say("[ctm] boundary regroup arg 0 location 17 ai_tick 1300 race_tick 1300")
        one(3, rd, 2, 1299, "boundary: the regroup")
        sys.exit(0)
    if stage == 20:                     # round K12b: slot 1 drops; its Continue joins from the snapshot (no regroup)
        pay(500)
        pair(1, 1, 600, "the interval")
        say("[ctm] park slot 1 kind drop location 14 race_tick 650 commit 1: rider 1 is held (a test)")
        one(2, 0, 1, 1200, "the interval")
        end = time.time() + 20
        while time.time() < end and not os.path.exists(os.path.join(os.path.dirname(out), "snapjoin.txt")):
            time.sleep(0.1)
        say("[net] server: slot 1: the snapshot join from slot 0 is complete (a test)")
        say("[ctm] unpark slot 1 race_tick 1250: rider 1 rides again (a test)")
        time.sleep(0.3)
        pair(3, 1, 1800, "the interval")
        say("[ctm] boundary quit arg 1 location 1 ai_tick 1900 race_tick 1900")
        pair(4, 2, 1899, "boundary: Quit")
        sys.exit(0)
    if stage == 40:                     # round K15: a co-op world's gate, then (41) slot 1 gone in the event
        say("[ctm] boundary event arg 0 location 0 ai_tick 50 race_tick 50")
        pair(1, 2, 49, "boundary: the gate")
        sys.exit(0)
    if stage == 41:
        say("[ctm] boundary drop arg 2 location 0 ai_tick 900 race_tick 900")
        pair(1, 2, 899, "boundary: the rider dropped in the event at location 0")
        sys.exit(0)
    if stage == 60:                     # round K17: rides on until the hub ends it
        say("[net] tick 0: a test")
        pay(700)
        end = time.time() + 20
        while time.time() < end and "end" not in open(env["SSX3_CTL"]).read():
            time.sleep(0.1)
        say("[ctm] boundary hub arg 0 location 1 ai_tick 900 race_tick 900")
        pair(1, 2, 899, "boundary: the hub's end")
        sys.exit(0)
    if stage in (2, 10):       # round K12: a co-op Quit (2: slot 1's; 10: the drop-in's host, slot 0)
        say("[ctm] boundary quit arg %d location 1 ai_tick 50 race_tick 50" % (0 if stage == 10 else 1))
        pair(1, 2, 49, "boundary: Quit")
        sys.exit(0)
    if desc.get("freeride") != "1" and desc.get("event") == "4":    # round K11b: a co-op rival time (2v2): the
        ai = [int(re.search(r"char (\d+)", ln).group(1)) for ln in lines if re.match(r"slot [23] ", ln)]   # duo wins
        say("[ctm] event heat 1 (segment heat 1) over at race tick 13000: place 1, time 12010; next heat 0; the event "
            "decided; riders 0: c%d p1 t12010; 1: c%d p3 t12030; 2: c%d p2 t12020; 3: c%d p4 t12040"
            % (chars[0], chars[1], ai[0], ai[1]))
        for s, cash in ((0, 10000), (1, 5000)):     # (made-up: the partner's a repeat, half)
            at = chars[s] * CR.RECORD + 0xAC4
            struct.pack_into("<iI", cr[s], at, struct.unpack_from("<i", cr[s], at)[0] + cash,
                             struct.unpack_from("<I", cr[s], at + 4)[0] + cash)
        say("[ctm] event over: the event's end: gold, the duo won the rival time against the rival pair (place points "
            "4 to 2, places 1 and 3; heat 1 of the segment); medal gold, cash $10000; partner medal gold, cash $5000")
        pair(1, 2, 13001, "the event's end")
    elif desc.get("freeride") != "1":   # round K11: a co-op Race (2v2v2): three heats, the duo's gold for both
        ai = [int(re.search(r"char (\d+)", ln).group(1)) for ln in lines if re.match(r"slot [2-5] ", ln)]
        for h, (p0, p1) in enumerate([(2, 3), (5, 4), (1, 3)], 1):
            places = [p0, p1] + [p for p in range(1, 7) if p not in (p0, p1)]
            say("[ctm] event heat %d (segment heat %d) over at race tick %d: place %d, time %d; next heat %d; %s; "
                "riders %s" % (h, h, 13000 * h, p0, 12000 + 10 * p0, h + 1 if h < 3 else 0, "the event decided"
                               if h == 3 else "another heat", "; ".join("%d: c%d p%d t%d" % (
                                   s, chars[s] if s < 2 else ai[s - 2], places[s], 12000 + 10 * places[s])
                                   for s in range(6))))
        for s, cash in ((0, 10000), (1, 5000)):
            struct.pack_into("<bbHI", cr[s], chars[s] * CR.RECORD + 0xAD0 + 8 * 12, 1, 1, 1, 12010)
        pay(0)
        for s, cash in ((0, 10000), (1, 5000)):
            at = chars[s] * CR.RECORD + 0xAC4
            struct.pack_into("<iI", cr[s], at, struct.unpack_from("<i", cr[s], at)[0] + cash,
                             struct.unpack_from("<I", cr[s], at + 4)[0] + cash)
        say("[ctm] event over: the event's end: the duo's gold, the duo 1 of 3 in the final (places 1 and 3; heat 3 "
            "of the segment); medal gold, cash $10000; partner medal gold, cash $5000")
        pair(1, 2, 39001, "the event's end")
    elif gate and int(desc.get("start", "-1")) != -1:   # (round K11: the world after the event, then Quit)
        say("[ctm] boundary quit arg 0 location 0 ai_tick 50 race_tick 50")
        pair(1, 2, 49, "boundary: Quit")
    elif gate:                          # (round K11: either rider at Snow Jam's gate: the event for both)
        pay(100)
        say("[ctm] boundary event arg 0 location 0 ai_tick 300 race_tick 300")
        pair(1, 2, 299, "boundary: an event gate")
    elif rival and int(desc.get("start", "-1")) != -1:  # (round K11b: the world after the rival event, then Quit)
        say("[ctm] boundary quit arg 0 location 14 ai_tick 50 race_tick 50")
        pair(1, 2, 49, "boundary: Quit")
    elif rival:                         # (round K11b: the vote's Transport to Peak 1's rival time, both riders)
        pay(100)
        say("[ctm] boundary transport arg %d location 17 ai_tick 300 race_tick 300" % (14 | (244 + 1) << 8))
        pair(1, 2, 299, "boundary: Transport")
    elif "career_skip_station" in desc:     # (the second segment: past the lodge's door, then Quit)
        pay(250)
        say("[ctm] boundary quit arg 0 location 17 ai_tick 50 race_tick 50")
        pair(1, 2, 49, "boundary: Quit")
    else:                               # (the first: a pair, a pair half outside out/ (neither stored), the door)
        pay(500)
        pair(1, 1, 600, "the interval")
        pay(500)
        pair(2, 1, 1200, "the interval", outside=True)
        say("[ctm] boundary station arg 4 location 17 ai_tick 1300 race_tick 1300")
        pair(3, 2, 1299, "boundary: a station")
    sys.exit(0)
loc, world, start = int(desc["location"]), desc.get("freeride") == "1", int(desc.get("start", "-1"))
base = desc["career_rec"].split()[1]
ch = int(re.search(r"char (\d+)", [ln for ln in lines if ln.startswith("slot 0 ")][0]).group(1))
recs = bytearray(CR.parse(open(os.path.join(env["SSX3_CAREER_DIR"], base + ".ssx3car"), "rb").read())["records"])
out, seq = env["SSX3_CAREER_OUT"], 0
say("[net] server: listening on " + env["SSX3_SERVER"])
time.sleep(0.2)


def money(n):
    at = ch * CR.RECORD + 0xAC4
    struct.pack_into("<iI", recs, at, struct.unpack_from("<i", recs, at)[0] + n,
                     struct.unpack_from("<I", recs, at + 4)[0] + max(n, 0))


def commit(kind, tick, why, logged=True):
    global seq
    seq += 1
    path = os.path.join(out, "career-%03d-s0.ssx3car" % seq)
    data = CR.build(CR.share(bytes(recs), ch), b"", kind, seq, tick, 0, ch, bytes.fromhex(base), 1)
    with open(path + ".tmp", "wb") as f:
        f.write(data)
    os.replace(path + ".tmp", path)
    if logged:
        say("[ctm] commit %d kind %s tick %d slot 0 character %d base %s hash %s file %s (%s); money $0 (+0)"
            % (seq, "end" if kind == 2 else "commit", tick, ch, base, CR.parse(data)["hash"].hex(), path, why))
    time.sleep(0.1)


marker = os.path.join(os.path.dirname(os.path.dirname(out)), "crashed_once")
trick = os.path.exists(os.path.join(os.path.dirname(os.path.dirname(out)), "trick_gate"))     # (round K3d's test)
k12 = os.path.join(os.path.dirname(os.path.dirname(out)), "k12_stage")
if trick and world and start == -1:     # (round K3d: the first world rides into R&B's gate)
    say("[ctm] boundary event arg 0 location 5 ai_tick 300 race_tick 300")
    commit(2, 299, "boundary: an event gate")
elif trick and world:                   # (round K3d: the world at R&B's bottom after its event, then Quit)
    say("[ctm] boundary quit arg 0 location %d ai_tick 50 race_tick 50" % loc)
    commit(2, 49, "boundary: Quit")
elif trick:                             # (round K3d: R&B's Slopestyle: heat 1 6th, heat 2 on, the final's gold)
    sims = "1: c3 p%d s239500; 2: c6 p%d s118260; 3: c5 p%d s51720; 4: c9 p%d s34620; 5: c0 p%d s19740"
    for h, (n, place, score, nxt, sp) in enumerate([(1, 6, 3560, 2, (1, 2, 3, 4, 5)), (2, 3, 160000, 3,
                                                    (1, 2, 4, 5, 6)), (3, 1, 310000, 0, (2, 3, 4, 5, 6))], 1):
        say("[ctm] event heat %d (segment heat %d) over at race tick %d: place %d, score %d; next heat %d; %s; riders "
            "0: c%d p%d s%d; %s" % (n, h, 9000 * h, place, score, nxt, "the event decided" if h == 3 else
                                    "another heat", ch, place, score, sims % sp))
        say("[net] server: slot 0 crossed the finish line at race tick %d (the player driving)" % (9000 * h - 1))
    money(10000)
    struct.pack_into("<bbHI", recs, ch * CR.RECORD + 0xAD0 + 8 * 17, 1, 1, 1, 310000)   # R&B (score type 17): gold
    say("[ctm] event over: the event's end: gold, place 1 in the final (heat 3 of the segment); medal gold, cash "
        "$10000")
    commit(2, 27001, "the event's end")
elif world and os.path.exists(k12) and open(k12).read() == "9":     # (round K12: a friend drops in: the hub's regroup)
    open(k12, "w").write("10")
    money(70)
    end = time.time() + 20
    while time.time() < end and "regroup" not in open(env["SSX3_CTL"]).read():
        time.sleep(0.1)
    say("[ctm] boundary regroup arg 0 location 3 ai_tick 90 race_tick 90")
    commit(2, 89, "boundary: the regroup")
elif world and loc in (14, 17):         # (round K14: a first-time character's first world is at Happiness)
    money(100)
    commit(1, 600, "the interval")
    say("[ctm] commit 9 kind commit tick 700 slot 0 character %d base %s hash %s file /etc/passwd (a test)"
        % (ch, base, "0" * 64))
    say("[ctm] boundary transport arg %d location 17 ai_tick 901 race_tick 901" % (0 | 0 << 8))
    commit(2, 900, "boundary: Transport")
elif world and loc == 0 and start == -1:
    say("[ctm] boundary event arg 0 location 0 ai_tick 300 race_tick 300")
    commit(2, 299, "boundary: an event gate")
elif not world and loc == 0:
    money(1000)
    struct.pack_into("<bbHI", recs, ch * CR.RECORD + 0xAD0 + 8 * 12, 1, 1, 1, 12345)    # Snow Jam: gold
    say("[ctm] event over: the event's end: gold, place 1 in the final (heat 3 of the segment); medal gold, cash $1000")
    commit(2, 30000, "the event's end")
elif world and loc == 0 and not os.path.exists(marker):
    open(marker, "w").close()
    money(50)
    commit(1, 600, "the interval")
    say("[ctm] AI tick 700: the career's location 0 -> 1 (a test)")
    money(25)
    commit(1, 1200, "the interval", logged=False)
    os._exit(9)
elif world and loc == 1:
    say("[ctm] boundary quit arg 0 location 1 ai_tick 50 race_tick 50")
    commit(2, 49, "boundary: Quit")
else:                                   # (round K6: a lodge's door at a station, as the first world's)
    say("[ctm] boundary station arg 4 location %d ai_tick 50 race_tick 50" % (17 if loc == 0 else loc))
    commit(2, 49, "boundary: a station")
'''


def career_self_test():  # noqa: C901
    """Round K4 (CTM3_TECH.md 6, 11): the career store and the segment chain, with a stand-in CTM server (a script):
    career_rec's summary and completion; round K18's one career per account (the shared part, the store's conversion of
    ten riders' careers, another rider at the lodge); the store's chain (a new career, commits on its hash, every
    refusal: another base, slot, an older commit, a moved career, a damaged file, a career for a commit); a solo
    session through world -> Transport -> world -> event gate -> event -> world -> a crash (a commit file without its
    line swept in) -> parked -> continue -> Quit -> ended, the commit chain consistent and the summary right; the
    new career job's template reused; the CTM pool's cap (a second session waits for the port); the career file only
    for its own account; GET /v1/me/career; a session refused while one runs and Quick Match refused during it."""
    import io
    import struct
    import types
    core.S = core.State()
    saved = {k: getattr(core.ARGS, k) for k in ("exe", "runs", "race_addr", "race_bind", "sandbox", "server_env",
                                                "ctm_server_env", "ctm_ports", "max_ctm", "end_grace", "race_hi",
                                                "race_lo", "load_wait", "ctm_event_exit", "ctm_commit", "state")}
    saved_g = (career.CTM, records.RECORDS)
    tmp = tempfile.mkdtemp(prefix="ssx3_career_test_")
    fails = []
    out, real = io.StringIO(), sys.stdout

    def check(what, cond):
        if not cond:
            fails.append(what)

    CR = career_store.career_rec()
    # 1. career_rec: the summary and the completion (made-up records and totals)
    rec = bytearray(CR.RECORD)
    rec[0xBDF:0xBE6] = bytes([5, 6, 7, 8, 9, 10, 11])
    struct.pack_into("<iI", rec, 0xAC4, 1234, 5678)
    struct.pack_into("<i", rec, 0x28C, 3)
    struct.pack_into("<hHhHhH", rec, 0x290, 7, 2, 8, 6, 9, 0x10)
    for i in range(26):
        struct.pack_into("<bbHI", rec, 0xAD0 + 8 * i, 0, -1, 0, 0)
    totals = {"peaks": [0] * 17 + [0, 0, 1, 1, 2], "collectibles": [10] * 22, "big_challenges": [4] * 22}
    s0 = {**CR.account_summary(bytes(rec), totals), **CR.rider_summary(bytes(rec))}
    check("summary: money, earned, attributes", (s0["money"], s0["earned"], s0["attributes"]["stability"])
          == (1234, 5678, 11))
    check("summary: owned (flag 2) and worn (flag 4)", (s0["owned"], s0["worn"]) == ([7, 8], [8]))
    check("completion: nothing done 0", s0["completion"] == 0)
    for i in range(26):                         # every event won, every Big Challenge, flake and highlight
        struct.pack_into("<bbHI", rec, 0xAD0 + 8 * i, 1, 0, 1, 100)
    for m in range(88):
        struct.pack_into("<I", rec, 0x118 + 4 * m, 8)
    for loc in range(23):
        struct.pack_into("<b", rec, 0x004 + 12 * loc, 10)
    rec[0xBB8:0xBC0] = bytes([3] * 8)
    tot88 = dict(totals, big_challenges=[4] * 22)   # (88 done of 88: 4 x 22)
    check("completion: everything 100", CR.account_summary(bytes(rec), tot88)["completion"] == 100)
    for i in range(12, 26):                     # the events silver: none of the 14 done, 4 fifths left: 80
        struct.pack_into("<bbHI", rec, 0xAD0 + 8 * i, 1, 2, 0, 100)
    check("completion: the events silver 80", CR.account_summary(bytes(rec), tot88)["completion"] == 80)
    check("totals_of: the job's line", CR.totals_of("12:00 [ctm] totals peaks 0,1 collectibles 3,4 big_challenges "
                                                    "5,6")["collectibles"] == [3, 4])
    check("totals_of: not a totals line {}", CR.totals_of("[ctm] commit 1") == {})

    # 2. the store's chain (in memory)
    records.RECORDS = None
    store = career_store.CareerStore(None)
    base_recs = bytearray(CR.CAREER)
    car = CR.build(bytes(base_recs))
    h0 = CR.parse(car)["hash"].hex()
    check("store: a new career", store.create(7, car, "test")["hash"] == h0)
    check("store: a second create keeps the first (None)", store.create(7, car, "test") is None)
    seg = types.SimpleNamespace(start_hash=h0, last_hash=h0, last_seq=0, slot=0, character=4, run_key="t1")

    def commit_file(recs, seq, base=h0, kind=1, slot=0, ch=4):
        return CR.build(CR.share(bytes(recs), ch), b"", kind, seq, 600 * seq, slot, ch, bytes.fromhex(base), 1)

    r1 = bytearray(base_recs)
    struct.pack_into("<i", r1, 4 * CR.RECORD + 0xAC4, 500)
    got, why = store.commit(7, seg, commit_file(r1, 1))
    check(f"store: commit 1 stored ({why})", got is not None and got["delta"].get("money") == 500)
    seg.last_seq, seg.last_hash = 1, got["hash"] if got else h0
    check("store: another base refused", store.commit(7, seg, commit_file(r1, 2, base="11" * 32))[0] is None)
    check("store: another slot refused", store.commit(7, seg, commit_file(r1, 2, slot=1))[0] is None)
    check("store: another character refused", store.commit(7, seg, commit_file(r1, 2, ch=5))[0] is None)
    check("store: an older commit refused", store.commit(7, seg, commit_file(r1, 1))[0] is None)
    check("store: a career file refused", store.commit(7, seg, CR.build(bytes(r1)))[0] is None)
    bad = bytearray(commit_file(r1, 2))
    bad[0x80 + 100] ^= 1
    check("store: a damaged file refused", store.commit(7, seg, bytes(bad))[0] is None)
    other = types.SimpleNamespace(**dict(vars(seg), last_hash=h0, last_seq=0, run_key="t2"))
    check("store: a commit on a career moved on refused", store.commit(7, other, commit_file(r1, 3))[0] is None)
    got2, _ = store.commit(7, seg, commit_file(r1, 2, kind=2))
    check("store: an unchanged end commit recorded", got2 is not None and got2["kind"] == "segment"
          and store.row(7)["seq"] == 2 and store.row(7)["hash"] == seg.last_hash)
    check("store: the file of a stored hash", store.file(seg.last_hash) is not None and
          CR.parse(store.file(seg.last_hash))["hash"].hex() == seg.last_hash)

    # round K18: one career per account: the account's part (pc/ctm/record.cpp's table is this one), a career whose
    # records differ in it refused, and a store from before it made one, once
    src = os.path.join(core.HERE, "..", "..", "pc", "ctm", "record.cpp")
    if os.path.isfile(src):                     # (not beside a release's hub)
        with open(src) as f:
            table = f.read().split("} kAccount[] = {", 1)[-1].split("};", 1)[0]
        check("K18: pc/ctm/record.cpp's account part is career_rec's",
              [(int(a, 16), int(n, 16)) for a, n in re.findall(r"\{(0x[0-9A-F]+), (0x[0-9A-F]+)\}", table)]
              == CR.account_ranges())
    check("K18: share and shared", CR.shared(CR.share(bytes(r1), 4)) and not CR.shared(bytes(r1))
          and [struct.unpack_from("<i", CR.share(bytes(r1), 4), r * CR.RECORD + 0xAC4)[0]
               for r in (0, 4, 9)] == [500] * 3)
    loose = CR.build(bytes(r1), b"", 1, 3, 1800, 0, 4, bytes.fromhex(h0), 1)
    check("K18: a commit whose riders differ in the account's part refused",
          "not one career" in store.commit(7, seg, loose)[1] and store.row(7)["seq"] == 2)
    old = bytearray(fixture.ctm_made_up_records())
    for c, cash, earned, flakes, missions, hub, locks, scores in (
            (4, 1000, 3000, 0b011, (1, 2), 17, 3 << 12, {12: (1, 1, 7000), 17: (3, 0, 90000)}),
            (3, 500, 700, 0b110, (3,), 19, 2 << 12, {12: (3, 0, 6500), 17: (1, 2, 200000)})):
        b = c * CR.RECORD
        struct.pack_into("<iI", old, b + 0xAC4, cash, earned)
        struct.pack_into("<bxxxQ", old, b + 0x004, bin(flakes).count("1"), flakes)
        for m in missions:
            struct.pack_into("<I", old, b + 0x118 + 4 * m, 8)
        struct.pack_into("<Ii", old, b + 0x278, locks, hub)
        for i, (medal, golds, best) in scores.items():
            struct.pack_into("<bbHI", old, b + 0xAD0 + 8 * i, 1, medal, golds, best)
        old[b + 0xBDF] = 5 + c
    for c in range(10):                         # (the others: never ridden, both peaks locked)
        if c not in (3, 4):
            struct.pack_into("<Ii", old, c * CR.RECORD + 0x278, 3 << 12, 17)
    old, h = bytes(old), CR.career_hash(bytes(old), b"cheats 0 0 0 0 0 0 0 0 0 0\n").hex()
    with store.mu, store.tx():
        for aid in (8, 9):                      # (9: one career already, in the old summary's shape)
            recs = old if aid == 8 else CR.share(old, 4)
            store.db.execute("INSERT INTO careers VALUES (?, 1, 'test', 1, ?, ?, 5, ?, '{\"characters\": {}}', 1)",
                             (aid, recs, b"cheats 0 0 0 0 0 0 0 0 0 0\n", h if aid == 8 else "9" * 64))
            store.db.execute("INSERT INTO career_commits (account_id, seq, kind, character, hash_before, hash_after, "
                             "at) VALUES (?, 5, 'segment', 3, '', ?, 1)", (aid, h if aid == 8 else "9" * 64))
        store.keep_blob(h, old + b"cheats 0 0 0 0 0 0 0 0 0 0\n", 1)
        store.db.execute("UPDATE careers SET hash = ? WHERE account_id = 9",
                         (CR.career_hash(CR.share(old, 4), b"cheats 0 0 0 0 0 0 0 0 0 0\n").hex(),))
        store.db.execute("UPDATE meta SET value = '1' WHERE key = 'career_schema'")
    store.meta_set("career_totals", totals)
    same = types.SimpleNamespace(db=store.db, mu=store.mu, tx=store.tx)
    said, stdout = io.StringIO(), sys.stdout
    sys.stdout = said
    try:
        st2 = career_store.CareerStore(same)
        row = st2.row(8)
        dump = list(store.db.iterdump())
        career_store.CareerStore(same)          # (a second open)
    finally:
        sys.stdout = stdout
    a, ch = json.loads(row["summary"])["account"], json.loads(row["summary"])["characters"]
    check(f"K18: the riders' careers made one: the money added, the best of each ({a['money']}, {a['earned']}, "
          f"{a['scores'][12]}, {a['scores'][17]}, {a['collectibles'][0]}, {a['big_challenges']}, {a['last_hub']}, "
          f"{a['peak2']}, {a['medals']})", CR.shared(row["records"]) and (a["money"], a["earned"]) == (1500, 3700)
          and (a["scores"][12]["medal"], a["scores"][12]["best"]) == ("gold", 6500)
          and (a["scores"][17]["medal"], a["scores"][17]["golds"], a["scores"][17]["best"]) == ("gold", 2, 200000)
          and a["collectibles"][0] == 3 and a["big_challenges"] == [1, 2, 3] and a["last_hub"] == 19 and a["peak2"]
          and not a["peak3"] and a["medals"] == [[1, 1], [0, 0], [0, 0]])
    check(f"K18b: ... each rider's own golds: the medals that gave it its item ({ch['zoe']['items_won']}, "
          f"{ch['mac']['items_won']})", (ch["zoe"]["items_won"], ch["mac"]["items_won"], ch["moby"]["items_won"])
          == ([12], [17], []) and b"items_won 0 0 0 20000 1000 0 0 0 0 0\n" in row["ext"])
    check("K18: ... each rider's attributes its own",
          (ch["zoe"]["attributes"]["speed"], ch["mac"]["attributes"]["speed"], ch["moby"]["attributes"]["speed"])
          == (9, 8, 5))
    cm = st2.commits(8)[-1]
    check(f"K18: ... a commit of its own, the version from before kept, logged ({cm['kind']})",
          cm["kind"] == "migrate" and cm["hash_before"] == h and cm["hash_after"] == row["hash"] and row["seq"] == 6
          and st2.blob(h) is not None and st2.file(row["hash"]) is not None
          and "account 8: its riders' careers made one" in said.getvalue()
          and "1 of 3 career(s) joined" in said.getvalue())
    check("K18: one career already: only its summary's shape", st2.row(9)["seq"] == 5
          and json.loads(st2.row(9)["summary"])["account"]["money"] == 1000 and "account 9:" not in said.getvalue())
    check("K18: a second open changes nothing", list(store.db.iterdump()) == dump
          and said.getvalue().count("joined") == 1)

    # 3. the session chain with the stand-in server (HTTP calls through ctm_route under LOCK)
    fake = os.path.join(tmp, "fake_server.py")
    with open(fake, "w") as f:
        f.write(CTM_FAKE_SERVER.replace("CR_DIR", repr(core.HERE)))
    os.chmod(fake, 0o755)
    core.ARGS.exe, core.ARGS.runs, core.ARGS.race_addr, core.ARGS.race_bind = fake, os.path.join(tmp,
                                                                                                 "runs"), "127.0.0.1", "127.0.0.1"
    core.ARGS.sandbox, core.ARGS.server_env, core.ARGS.ctm_server_env = None, [], []
    core.ARGS.ctm_ports, core.ARGS.max_ctm, core.ARGS.end_grace, core.ARGS.race_lo, core.ARGS.race_hi = "47990-47991", 1, 2, 47900, None
    core.ARGS.load_wait, core.ARGS.ctm_event_exit, core.ARGS.ctm_commit = 15000, 5, 600
    os.makedirs(core.ARGS.runs)
    sys.stdout = out
    try:
        check("ctm_setup: refuses the race ports",
              "race ports" in (lambda: (setattr(core.ARGS, "ctm_ports", "47900-47901"),
                                        career.ctm_setup(None))[1])())
        core.ARGS.ctm_ports = "47990-47991"
        check("ctm_setup", career.ctm_setup(None) == "")
        A, B = accounts.Account(9300001, "CtmA", "email"), accounts.Account(9300002, "CtmB", "email")
        for a in (A, B):
            a.name_set, a.events = True, queue.Queue()
            core.S.accounts[a.id] = a

        def call(acc, method, path, body=None):
            try:
                with core.LOCK:
                    return 200, api.route(method, path, acc, body or {})
            except core.Fail as e:
                return e.status, {"error": e.word}

        check("GET /v1/me/career before any: null", call(A, "GET", "/v1/me/career")[1].get("career", 1) is None)
        # round K5: the client's gate (/v1/status's features name "ctm" only with --ctm) and the Transport rule
        check("/v1/status's features name ctm", "ctm" in api.status_json().get("features", []))
        check("a Transport to Snow Jam's Race: its event segment",
              career_sessions.ctm_transport_next(
                  0 | (career_sessions.CTM_START_EVENT + 1) << 8) == {"kind": "event", "location": 0, "start": -1})
        check("a Transport to Crow's Nest's Big Air: its event segment (round K3d)",
              career_sessions.ctm_transport_next(
                  8 | (career_sessions.CTM_START_EVENT + 1) << 8) == {"kind": "event", "location": 8, "start": -1})
        check("a Transport to an event elsewhere: the world there",
              career_sessions.ctm_transport_next(
                  17 | (career_sessions.CTM_START_EVENT + 1) << 8) == {"kind": "world", "location": 17, "start": -1})
        check("a Transport to a start point: the world there",
              career_sessions.ctm_transport_next(17 | 4 << 8) == {"kind": "world", "location": 17, "start": 3})
        # a lobby's event leaves its race on the account: under way it refuses a session, finished it doesn't
        left = []
        ev = type("Ev", (), {"state": "racing", "vote_open": False, "votes": {A.id}, "id": 1, "spectators": (),
                             "push_vote": lambda self: left.append(1)})()
        A.race = ev
        check("a session with an event under way: 409 busy",
              call(A, "POST", "/v1/career/sessions", {"character": 4}) == (409, {"error": "busy"}))
        ev.state, ev.vote_open = "done", True   # (its Race Again vote open: left by the start)
        st, o = call(A, "POST", "/v1/career/sessions", {"character": 4})
        check(f"POST /v1/career/sessions after a finished event: 200 ({o})", st == 200)
        check("... and it left the event's vote", A.race is None and not ev.votes and left == [1])
        check("a second session: 409", call(A, "POST", "/v1/career/sessions", {"character": 4})[0] == 409)
        check("Quick Match during a session: 409 in_session", call(A, "POST", "/v1/queue", {})[1].get("error")
              == "in_session")
        st, o = call(B, "POST", "/v1/career/sessions", {"character": 2})
        check("B's session waits for the port (--max-ctm 1)", st == 200 and o["session"]["state"] == "waiting")

        def wait(acc, cond, secs=30):
            end = time.monotonic() + secs
            while time.monotonic() < end:
                st, o = call(acc, "GET", "/v1/career/session")
                if cond(o.get("session")):
                    return o.get("session")
                time.sleep(0.1)
            return o.get("session")

        sa = wait(A, lambda s: s and s["state"] == "parked")
        check(f"A parked after the crash ({sa and sa.get('why')})", sa is not None and sa["state"] == "parked"
              and "without its end commit" in sa.get("why", "") and sa["next"]["location"] == 1)
        check("B still waits while A is parked? no: A's port went back, B runs",
              wait(B, lambda s: s and s["state"] in ("running", "parked")) is not None)
        segs = career.CTM.sessions[A.id].segments
        check("A's segments: world 14 (round K14: the character's first time, as offline), world 0, event 0, world 0",
              [(g.kind, g.location) for g in segs] == [("world", 14), ("world", 0), ("event", 0), ("world", 0)])
        check("a file outside out/ refused", any("outside" in w for _, w in segs[0].refused))
        check("the crashed segment's unlogged commit swept in", [c["commit"] for c in segs[3].stored] == [1, 2])
        check("the event's result read", segs[2].result.startswith("the event's end: gold"))
        st, o = call(A, "POST", "/v1/career/session/continue", {})
        check("continue: 200 (waiting for the port B holds)", st == 200)
        sb = wait(B, lambda s: s and s["state"] == "parked")
        check("B's session parks (its world 17 -> 0 -> event ... crash marker set: a station)", sb is not None)
        # round K6: the lodge's orders (B parked at a station; the stand-in's shop: $100 a point, $500 an item)
        check(f"B parked at a station: the session says so ({sb and sb.get('station')})",
              sb is not None and sb.get("station") == {"location": 17, "arg": 4})
        hb = sb["career"] if sb else ""
        money0 = career.CTM.store.row(B.id) and json.loads(career.CTM.store.row(B.id)["summary"])["account"]["money"]
        good = {"character": 2, "base": hb, "attributes": [1, 0, 0, 0, 0, 0, 0], "buy": [77]}
        check("an order from A (not at a station): 409 not_at_lodge",
              call(A, "POST", "/v1/career/orders", dict(good, character=4))[1].get("error") == "not_at_lodge")
        check("an order for another rider: 400", call(B, "POST", "/v1/career/orders", dict(good, character=3))[0]
              == 400)
        check("an order on another career: 409 stale",
              call(B, "POST", "/v1/career/orders", dict(good, base="ab" * 32))[1].get("error") == "stale")
        check("an empty order: 400", call(B, "POST", "/v1/career/orders", dict(good, attributes=[0] * 7, buy=[]))[0]
              == 400)
        check("an order buying an item twice: 400", call(B, "POST", "/v1/career/orders", dict(good, buy=[5, 5]))[0]
              == 400)
        check("negative points: 400", call(B, "POST", "/v1/career/orders",
                                           dict(good, attributes=[-1, 0, 0, 0, 0, 0, 0]))[0] == 400)
        # (round K18's; before B's orders: A's stand-in rides and quits within a second)
        ha = career.CTM.sessions[A.id].hash
        check("K18: the rider changes at a lodge's door only: 409",
              call(A, "POST", "/v1/career/session/rider", {"character": 5})[1].get("error") == "not_at_lodge"
              and career.CTM.sessions[A.id].hash == ha and career.CTM.sessions[A.id].character == 4)
        st, o = call(B, "POST", "/v1/career/orders", good)
        check(f"an order: 200, running ({o})", st == 200 and o["session"]["order"]["state"] == "running")
        check("a second order while one runs: 409", call(B, "POST", "/v1/career/orders", good)[0] == 409)
        check("Continue while an order runs: 409", call(B, "POST", "/v1/career/session/continue", {})[0] == 409)
        sb = wait(B, lambda s: s and s.get("order", {}).get("state") != "running")
        rowb = career.CTM.store.row(B.id)
        check(f"the order done: the career's new hash ({sb and sb.get('order')})",
              sb is not None and sb["order"]["state"] == "done" and sb["career"] == rowb["hash"] != hb)
        cb = career.CTM.store.commits(B.id)[-1]
        sumb = {**json.loads(rowb["summary"])["account"], **json.loads(rowb["summary"])["characters"]["allegra"]}
        check(f"a shop commit on the career's hash ({cb['kind']}, {cb['delta']})",
              cb["kind"] == "shop" and cb["hash_before"] == hb and cb["character"] == 2)
        check(f"the shop's money and point ({sumb['money']} from {money0}, speed {sumb['attributes']['speed']})",
              sumb["money"] == money0 - 600 and sumb["attributes"]["speed"] == 6)
        hb2 = sb["career"] if sb else ""
        check("the old base refused now: 409 stale", call(B, "POST", "/v1/career/orders", good)[1].get("error")
              == "stale")
        st, o = call(B, "POST", "/v1/career/orders", dict(good, base=hb2, buy=[9999]))
        sb = wait(B, lambda s: s and s.get("order", {}).get("state") != "running")
        check(f"the shop's refusal passed on, the career unchanged ({sb and sb.get('order')})",
              sb is not None and sb["order"]["state"] == "refused" and "9999" in sb["order"].get("why", "")
              and career.CTM.store.row(B.id)["hash"] == hb2)
        # round K18: one career per account: another rider at the lodge's door: the wallet and the progress stay, the
        # attributes and the gear are that rider's own; the session rides on with it
        check("K18: no such rider: 400", call(B, "POST", "/v1/career/session/rider", {"character": 10})[0] == 400)
        st, o = call(B, "POST", "/v1/career/session/rider", {"character": 5})
        check(f"K18: Griff rides on from the lodge ({o.get('session', {}).get('character')})",
              st == 200 and o["session"]["character"] == 5 and o["session"]["career"] == hb2)
        check("K18: ... Allegra's order: 400 now",
              call(B, "POST", "/v1/career/orders", dict(good, base=hb2))[0] == 400)
        cash = json.loads(career.CTM.store.row(B.id)["summary"])["account"]["money"]
        call(B, "POST", "/v1/career/orders", dict(good, character=5, base=hb2, buy=[],
                                                  attributes=[0, 1, 0, 0, 0, 0, 0]))
        check("K18: the rider stays while its order is checked: 409",
              call(B, "POST", "/v1/career/session/rider", {"character": 2})[1].get("error") == "order_running")
        sb = wait(B, lambda s: s and s.get("order", {}).get("state") != "running")
        now = json.loads(career.CTM.store.row(B.id)["summary"])
        at = {n: (now["characters"][n]["attributes"]["speed"], now["characters"][n]["attributes"]["accel"])
              for n in ("allegra", "griff", "zoe")}
        check(f"K18: Griff's point from the one wallet, each rider's attributes its own ({sb and sb.get('order')}, "
              f"${cash} -> ${now['account']['money']}, {at})", sb is not None and sb["order"]["state"] == "done"
              and now["account"]["money"] == cash - 100 and at == {"allegra": (6, 5), "griff": (5, 6), "zoe": (5, 5)}
              and CR.shared(career.CTM.store.row(B.id)["records"]))
        hb2 = sb["career"] if sb else ""
        st, o = call(B, "POST", "/v1/career/session/continue", {})
        check(f"Continue after the lodge: the next segment from the shop's career ({st})",
              st == 200 and career.CTM.sessions[B.id].hash == hb2)
        wait(B, lambda s: s and s["state"] != "waiting")
        segb = career.CTM.sessions[B.id].segments[-1] if career.CTM.sessions.get(B.id) else None
        check("... its descriptor names it and rides past the station once", segb is not None
              and segb.start_hash == hb2 and f"career_rec 0 {hb2}" in segb.descriptor()
              and segb.character == 5
              and "career_skip_station 4 17" in segb.descriptor())
        call(B, "DELETE", "/v1/career/session")
        sa = wait(A, lambda s: s is None, 30)
        check("A's session ends at its Quit (world 1)", sa is None and career.CTM.done
              and any(d.acc is A and d.why == "the player's Quit" for d in career.CTM.done))
        # the chain: hash_before = the previous hash_after; the career at the last; every blob's hash holds
        rows = career.CTM.store.commits(A.id)
        check("A's chain: new, then each commit on the one before",
              rows[0]["kind"] == "new" and all(rows[i]["hash_before"] == rows[i - 1]["hash_after"]
                                               for i in range(1, len(rows))))
        check("A's chain: 8 rows (new, 2 + 1 + 1 + 2 + 1 commits)", len(rows) == 8)
        row = career.CTM.store.row(A.id)
        check("A's career at the chain's last", row["hash"] == rows[-1]["hash_after"] and row["seq"] == 7)
        check("every blob's hash holds",
              all(hashlib.sha256(b"".join(career.CTM.store.blob(r["hash_after"]))).hexdigest()
                  == r["hash_after"] for r in rows))
        summ = call(A, "GET", "/v1/me/career")[1]["career"]["summary"]["account"]
        check(f"A's summary: money 100 + 1000 + 50 + 25 ({summ['money']})", summ["money"] == 1175)
        check("A's summary: Snow Jam gold, completion from the job's totals",
              summ["scores"][12]["medal"] == "gold" and summ["completion"] == 1)
        check("the new career job ran once (B took the template)",
              len([d for d in os.listdir(core.ARGS.runs) if d.startswith("ctm_new_career")]) == 1
              and career.CTM.store.commits(B.id)[:1]
              and career.CTM.store.commits(B.id)[0]["hash_after"] == rows[0]["hash_after"])
        q = f"hash={row['hash']}"
        check("the career file: its owner's", career.ctm_file_call(A, q)[0] == 200)
        check("the career file: not another account's", career.ctm_file_call(B, q)[0] == 404)
        check("the career file: a malformed hash 400", career.ctm_file_call(A, "hash=zz")[0] == 400)
        # round K7: online looks, uber tricks and cheat characters from the online career (the stand-in's records:
        # gear 7 and 8 owned, 9 not; each grab's variant 2 owned, grab 0's 4 too and 3 for sale; cheat 12 unlocked)
        A.riders, A.looks, A.ubers = [4, 0, 8, 5, 9, 6], [[] for _ in range(6)], None
        ow = gear.ctm_owned(A)
        check(f"K7: owned online: the record's flag-2 items, the ubers owned or chosen ({ow[4]})",
              ow[4]["owned"] == {7, 8} and ow[4]["ubers"][0] == {2, 4} and ow[4]["ubers"][5] == {2}
              and ow[4]["cheat"] == 0)
        check("K7: a forged look (PUT /v1/me/look): 403 not_owned",
              call(A, "PUT", "/v1/me/look", {"rider": 4, "cosmetics": [7, 9]})[1].get("error") == "not_owned"
              and A.looks[0] == [])
        check("K7: an owned look taken", call(A, "PUT", "/v1/me/look", {"rider": 4, "cosmetics": [7]})[0] == 200
              and A.looks[0] == [7])
        st, o = call(A, "PUT", "/v1/me/riders", {"riders": A.riders, "looks": [[8], [9], [], [], [], []]})
        check(f"K7: a forged Riders list's looks: 403, none taken ({st})", st == 403 and A.looks[:2] == [[7], []])
        call(A, "PUT", "/v1/me/riders", {"riders": A.riders, "looks": [[7]] + [[]] * 5,
                                          "ubers": [[3, 2, 2, 2, 2, 2], [4, 2, 2, 2, 2, 2]] + [[]] * 4})
        check(f"K7: uber tricks not owned are the defaults ({A.ubers[:2]})",
              A.ubers[:2] == [[], [4, 2, 2, 2, 2, 2]])
        A.looks[1] = [9]                        # (a look stored before the career moved: never forwarded)
        check("K7: an unowned stored look forwarded as the default", gear.looks_forward(A)[:2] == [[7], []]
              and lobbies.member_json(A)["looks"][1] == [] and api.me_json(A)["looks"][1] == [])
        A.looks[1] = []
        # the equip orders (Customize: any rider, no lodge, no session running)
        hA = career.CTM.store.row(A.id)["hash"]

        def equip(body, ok=True):
            st, o = call(A, "POST", "/v1/career/orders",
                         dict({"character": 4, "base": career.CTM.store.row(A.id)["hash"]},
                              **body))
            if st != 200:
                return st, o
            end = time.monotonic() + 20
            while time.monotonic() < end and (career.CTM.equip.get(A.id) or {}).get("state") == "running":
                time.sleep(0.05)
            return st, call(A, "GET", "/v1/me/career")[1]

        st, o = call(A, "POST", "/v1/career/orders", {"character": 4, "base": hA, "worn": [7]})
        check(f"K7: an equip order: 200, running ({st} {o})", st == 200
              and o.get("order", {}).get("state") == "running")
        check("K7: a second order while one runs: 409", call(A, "POST", "/v1/career/orders",
                                                             {"character": 4, "base": hA, "worn": [8]})[0] == 409)
        check("K7: a session during the order: 409 order_running",
              call(A, "POST", "/v1/career/sessions", {"character": 4})[1].get("error") == "order_running")
        end = time.monotonic() + 20
        while time.monotonic() < end and (career.CTM.equip.get(A.id) or {}).get("state") == "running":
            time.sleep(0.05)
        o = call(A, "GET", "/v1/me/career")[1]
        zoe = o["career"]["summary"]["characters"]["zoe"]
        evs = []
        while not A.events.empty():
            evs.append(A.events.get_nowait()[0])
        check(f"K7: the order done: worn 7, a shop commit, career.order pushed ({o.get('order')}, {zoe['worn']})",
              o.get("order", {}).get("state") == "done" and zoe["worn"] == [7] and o["career"]["hash"] != hA
              and career.CTM.store.commits(A.id)[-1]["kind"] == "shop" and "career.order" in evs)
        st, o = equip({"worn": [9]})
        check(f"K7: an unowned item worn: the shop's refusal, the career unchanged ({o.get('order')})",
              o.get("order", {}).get("state") == "refused" and "not owned" in o["order"].get("why", ""))
        st, o = equip({"ubers": [4, 2, 2, 2, 2, 2], "cheat": 12})
        zoe = o["career"]["summary"]["characters"]["zoe"]
        check(f"K7: uber tricks and a cheat character equipped ({zoe['ubers']['chosen']}, {zoe.get('cheat')})",
              o.get("order", {}).get("state") == "done" and zoe["ubers"]["chosen"][0] == 4 and zoe.get("cheat") == 12
              and gear.ctm_cheat(A, 4) == 12 and gear.ctm_cheat(A, 0) == 0)
        st, o = equip({"cheat": 13})
        check("K7: a cheat character not unlocked: refused", o.get("order", {}).get("state") == "refused")
        check("K7: an uber trick out of range: 400", equip({"ubers": [1, 2, 2, 2, 2, 2]})[0] == 400)
        check("K7: an equip order on another career: 409 stale",
              call(A, "POST", "/v1/career/orders", {"character": 4, "base": hA, "worn": []})[1].get("error")
              == "stale")
        check("K7: attributes outside a lodge: 409 not_at_lodge",
              equip({"attributes": [1, 0, 0, 0, 0, 0, 0]})[1].get("error") == "not_at_lodge")
        check("K7: an uber trick bought outside a lodge: 409 not_at_lodge",
              equip({"buy_ubers": [[0, 3]]})[1].get("error") == "not_at_lodge")
        # a race's descriptor: the online look, the online cheat character (without --ctm: today's)
        port, nxt = core.S.port, core.S.next_race
        B.riders, B.looks = [2, 0, 8, 5, 9, 6], [[] for _ in range(6)]
        race = races.Race([A, B], {"pack": -1, "location": 15, "engine": "", "title": "", "mode": 0}, None)
        d = race.descriptor().splitlines()
        check(f"K7: the descriptor: A's look and cheat character from the online career ({race.chars})",
              race.chars[0] == 4 and "look 0 7" in d and any(x.startswith("slot 0 ") and " cheat 12 " in x for x in d)
              and any(x.startswith("slot 1 ") and " cheat 0 " in x for x in d))
        A.looks[0] = [9]
        check("K7: the descriptor leaves an unowned look out", not any(x.startswith("look 0") for x in race.descriptor()
                                                                       .splitlines()))
        keep_ctm, career.CTM = career.CTM, None  # (a hub without --ctm: today's looks, no check, no cheat characters)
        d = race.descriptor().splitlines()
        check("K7: without --ctm: any look forwarded and taken, no cheat character",
              "look 0 9" in d and any(x.startswith("slot 0 ") and " cheat 0 " in x for x in d)
              and call(A, "PUT", "/v1/me/look", {"rider": 4, "cosmetics": [9, 123]})[0] == 200)
        career.CTM = keep_ctm
        A.looks[0] = [7]
        core.S.port, core.S.next_race = port, nxt
        # round K9: a co-op session (the stand-in pairing): two careers, commits in pairs, the partner's file
        P, Q = accounts.Account(9300021, "CoopP", "email"), accounts.Account(9300022, "CoopQ", "email")
        for a in (P, Q):
            a.name_set, a.events, a.riders = True, queue.Queue(), [4]
            core.S.accounts[a.id] = a
        check("K9: co-op with oneself: 400", call(P, "POST", "/v1/career/sessions", {"character": 4, "coop": P.id})[0]
              == 400)
        check("K9: co-op with nobody: 404", call(P, "POST", "/v1/career/sessions", {"character": 4, "coop": 1})[0]
              == 404)
        P.race = Q.race = type("Ev", (), {"state": "done", "vote_open": False})()   # (both back from a lobby's event)
        st, o = call(P, "POST", "/v1/career/sessions", {"character": 4, "coop": Q.id})
        check(f"K9: the first request waits for the partner's ({o})", st == 200 and o["session"] is None
              and o["pairing"]["partner"] == Q.id and call(P, "GET", "/v1/career/session")[1].get("pairing"))
        st, o = call(Q, "POST", "/v1/career/sessions", {"character": 3, "coop": P.id})
        check(f"K9: the partner's request: one co-op session, P the host ({o})", st == 200 and o["session"]
              and o["session"]["coop"] == {"partner": "CoopP", "slot": 1, "character": 4, "look": {}}
              and career.CTM.sessions.get(P.id) is career.CTM.sessions.get(Q.id) and not career.CTM.pairs)
        sp = wait(P, lambda s: s and s["state"] == "parked")
        cs = career.CTM.sessions.get(P.id)
        check(f"K9: parked at the lodge's door ({sp and sp.get('why')})", sp is not None
              and sp.get("station") == {"location": 17, "arg": 4} and cs is not None and len(cs.segments) == 1)
        g = cs.segments[0] if cs else None
        d = g.descriptor().splitlines() if g else []
        check("K9: the co-op descriptor: two humans, career 2, both careers, slot 1 the partner's",
              g is not None and "humans 2" in d and "riders 2" in d and "career 2" in d
              and f"career_rec 0 {g.start_hash}" in d and f"career_rec 1 {g.parts[1].start_hash}" in d
              and any(x.startswith("slot 1 ctrl 1 char 3 ") and " flags 0x03 " in x for x in d))
        check("K9: both careers' files beside the server", g is not None and all(os.path.exists(os.path.join(
            g.dir, "careers", f"{part.start_hash}.ssx3car")) for part in g.parts))
        check(f"K9: the pair half outside out/ refused, neither stored ({g and g.refused})", g is not None
              and len(g.refused) == 1 and g.refused[0][0] == 2 and "outside" in g.refused[0][1])
        rp, rq = career.CTM.store.commits(P.id), career.CTM.store.commits(Q.id)
        check("K9: both chains: new, the interval, the end (commits 1 and 3)",
              [r["kind"] for r in rp] == [r["kind"] for r in rq] == ["new", "interim", "segment"]
              and [json.loads(r["delta"])["commit"] for r in rp[1:]] == [1, 3]
              and rp[1]["run_key"] == rq[1]["run_key"] == g.run_key)
        mp = json.loads(career.CTM.store.row(P.id)["summary"])["account"]["money"]
        mq = json.loads(career.CTM.store.row(Q.id)["summary"])["account"]["money"]
        check(f"K9: both careers paid ({mp}, {mq})", rp[-1]["hash_after"] == cs.hash and rq[-1]["hash_after"]
              == cs.hash2 and json.loads(rp[2]["delta"]).get("money") == json.loads(rq[2]["delta"]).get("money") == 500)
        check("K9: the partner reads the host's career the segment rode; not a stranger",
              career.ctm_file_call(Q, f"hash={g.start_hash}")[0] == 200
              and career.ctm_file_call(accounts.Account(9300023, "CoopR", "email"), f"hash={g.start_hash}")[0] == 404)
        # round COSCREEN: done with an event's results: the partner told
        while not Q.events.empty():
            Q.events.get_nowait()
        st, o = call(P, "POST", "/v1/career/session/ready", {"segment": 1})
        ev = []
        while not Q.events.empty():
            ev.append(str(Q.events.get_nowait()))
        sq = call(Q, "GET", "/v1/career/session")[1]["session"]
        check(f"COSCREEN: ready with the results of segment 1: the partner's session says so ({st}, {sq['coop']})",
              st == 200 and "partner_ready" not in o["session"]["coop"] and sq["coop"].get("partner_ready") == 1
              and any("career.session" in e for e in ev))
        check("COSCREEN: ready for a segment not begun, for none, alone: refused",
              call(P, "POST", "/v1/career/session/ready", {"segment": 99})[0] == 409
              and call(P, "POST", "/v1/career/session/ready", {})[0] == 400
              and call(A, "POST", "/v1/career/session/ready", {"segment": 1})[0] == 409)
        check("K12: a parked co-op session's lodge opens for each player (a stale base: 409 stale)",
              call(Q, "POST", "/v1/career/orders", {"character": 3, "base": "0" * 64, "attributes": [1] + [0] * 6})
              [1].get("error") == "stale")
        st, o = call(Q, "POST", "/v1/career/session/continue", {})
        check(f"COLODGE: nobody's Continue takes the other out of the lodge ({st}, {o.get('error')})",
              st == 409 and o.get("error") == "together")
        for a in (Q, P):
            st, o = call(a, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": True})
        check(f"K9: both ready ({st})", st == 200 and o["session"]["state"] != "parked")
        st, o = call(P, "POST", "/v1/career/session/continue", {})      # (the evening's B3: a late press)
        check(f"CTMPOL1: a Continue right after it: the same session, no refusal ({st}, {o.get('error')})",
              st == 200 and o["session"]["id"] == cs.id and len(cs.segments) <= 2)
        sq = wait(Q, lambda s: s and s["state"] == "running" and len(cs.segments) >= 3 and s["segment"]
                  and s["segment"].get("server"), 30)   # (round K12: slot 0's Quit: P leaves, Q rides on solo)
        g2 = cs.segments[1]
        d2 = g2.descriptor().splitlines()
        check("K9: the next segment from both careers as stored, past the door once",
              len(cs.segments) >= 2 and f"career_rec 0 {rp[-1]['hash_after']}" in d2
              and f"career_rec 1 {rq[-1]['hash_after']}" in d2 and "career_skip_station 4 17" in d2)
        check(f"K9: each player its slot and token ({g2.tokens and sorted(v[0] for v in g2.tokens.values())})",
              sorted(v[0] for v in g2.tokens.values()) == [0, 1] and g2.json(Q).get("careers") == [
                  g2.start_hash, g2.parts[1].start_hash])
        check(f"K12: slot 0's Quit: P leaves, Q rides on solo ({sq and sq.get('coop')})", sq is not None
              and career.CTM.sessions.get(P.id) is None and career.CTM.sessions.get(Q.id) is cs and "coop" not in sq
              and len(cs.segments[2].parts) == 1 and cs.segments[2].acc is Q)
        call(Q, "DELETE", "/v1/career/session")
        sq = wait(Q, lambda s: s is None, 30)
        check("K12: Q's End session ends it", sq is None and career.CTM.sessions.get(Q.id) is None)
        rp, rq = career.CTM.store.commits(P.id), career.CTM.store.commits(Q.id)
        check("K9: both chains on: each row on the one before, both careers at their last",
              len(rp) == 4 and len(rq) >= 4 and all(r[i]["hash_before"] == r[i - 1]["hash_after"] for r in (rp, rq)
                                                    for i in range(1, len(r)))
              and career.CTM.store.row(P.id)["hash"] == rp[-1]["hash_after"] and career.CTM.store.row(Q.id)["hash"]
              == rq[-1]["hash_after"])
        st, o = call(P, "POST", "/v1/career/sessions", {"character": 4, "coop": Q.id})
        check("K9: a request withdrawn (DELETE)", call(P, "DELETE", "/v1/career/session")[0] == 200
              and P.id not in career.CTM.pairs)
        # round K11: a co-op event: either rider at a Race course's gate takes both into its event (2v2v2: two
        # humans, 4 AI), both end commits stored as a pair, then both at the course's bottom (the stand-in's Quit)
        open(os.path.join(core.ARGS.runs, "coop_gate"), "w").close()
        career_sessions.CTM_STANDBY_S = 0       # round COFLOW: the next server from the segment's first moment
        hp, hq = career.CTM.store.row(P.id)["hash"], career.CTM.store.row(Q.id)["hash"]
        call(P, "POST", "/v1/career/sessions", {"character": 4, "coop": Q.id})
        st, o = call(Q, "POST", "/v1/career/sessions", {"character": 3, "coop": P.id})
        cs = career.CTM.sessions.get(P.id)
        check(f"K11: a co-op session ({st})", st == 200 and cs is not None)
        wait(Q, lambda s: s and cs is not None and len(cs.segments) >= 4 and s["state"] == "running", 60)
        call(Q, "DELETE", "/v1/career/session")     # (round K12: P's Quit left Q riding solo: its End session)
        sq = wait(Q, lambda s: s is None, 60)
        segs = cs.segments if cs else []
        check(f"K11: world -> the co-op event at Snow Jam's gate -> the world at its start, sitting -> P's Quit (K12: Q solo) "
              f"({[(g.kind, g.location, g.start) for g in segs]})", sq is None and [(g.kind, g.location, g.start)
                                                                                  for g in segs[1:3]]
              == [("event", 0, -1), ("world", 0, career_sessions.CTM_EVENT_SIT)] and segs[0].kind == "world"
              and len(segs[3].parts) == 1 and segs[3].acc is Q and career.CTM.sessions.get(P.id) is None)
        career_sessions.CTM_STANDBY_S = 8
        left_over = [d for d in os.listdir(core.ARGS.runs) if "_next_" in d and d not in [g.run_key for g in segs]]
        check(f"COFLOW: the segments after the first took the server that waited, none left over ({left_over})",
              all(g.standby is not None and g.proc is g.standby.proc for g in segs[1:3]) and segs[0].standby is None
              and cs.standby is None and not left_over)
        ev = segs[1] if len(segs) > 1 else None
        d = ev.descriptor().splitlines() if ev else []
        ai = [int(x.split()[5]) for x in d if x.startswith(("slot 2 ", "slot 3 ", "slot 4 ", "slot 5 "))]
        check(f"K11: the co-op event's descriptor: Race, two humans, 4 AI riders (none a human's character: {ai}), "
              "career 2, both careers", ev is not None and all(x in d for x in (
                  "mode 0", "event 0", "humans 2", "ai 4", "riders 6", "career 2", "intro 1",
                  f"career_rec 0 {ev.start_hash}", f"career_rec 1 {ev.parts[1].start_hash}"))
              and any(x.startswith("slot 1 ctrl 1 char 3 ") for x in d) and len(ai) == 4 and len(set(ai)) == 4
              and not set(ai) & {4, 3} and not any(x.startswith("freeride") for x in d))
        rp, rq = career.CTM.store.commits(P.id), career.CTM.store.commits(Q.id)
        ep = [r for r in rp if ev and r["run_key"] == ev.run_key]
        eq = [r for r in rq if ev and r["run_key"] == ev.run_key]
        check("K11: the event's end commit stored for both careers, each paid its own (10,000 and 5,000)",
              len(ep) == len(eq) == 1 and ep[0]["kind"] == eq[0]["kind"] == "segment"
              and json.loads(ep[0]["delta"]).get("money") == 10000 and json.loads(eq[0]["delta"]).get("money") == 5000
              and ep[0]["hash_before"] != hp and eq[0]["hash_before"] != hq)
        mp = json.loads(career.CTM.store.row(P.id)["summary"])["account"]
        mq = json.loads(career.CTM.store.row(Q.id)["summary"])["account"]
        check("K11: Snow Jam's gold in both careers' summaries",
              all(any(x.get("medal") == "gold" for x in m.get("scores", [])) for m in (mp, mq)))
        os.remove(os.path.join(core.ARGS.runs, "coop_gate"))
        # round K11b: a co-op Transport to Peak 1's rival time (the vote's, the host's record open): its event for
        # both (2v2: Zoe and Mac against the pair's Griff and a stand-in), both end commits as a pair, each paid its
        # own, then both at its backcountry
        open(os.path.join(core.ARGS.runs, "coop_rival"), "w").close()
        hp, hq = career.CTM.store.row(P.id)["hash"], career.CTM.store.row(Q.id)["hash"]
        call(P, "POST", "/v1/career/sessions", {"character": 4, "coop": Q.id})
        st, o = call(Q, "POST", "/v1/career/sessions", {"character": 3, "coop": P.id})
        cs = career.CTM.sessions.get(P.id)
        check(f"K11b: a co-op session ({st})", st == 200 and cs is not None)
        wait(Q, lambda s: s and cs is not None and len(cs.segments) >= 4 and s["state"] == "running", 60)
        call(Q, "DELETE", "/v1/career/session")
        sq = wait(Q, lambda s: s is None, 60)
        segs = cs.segments if cs else []
        check(f"K11b: world -> the co-op rival time at Peak 1 -> the world at its backcountry -> P's Quit "
              f"({[(g.kind, g.location, g.start, getattr(g, 'event', 0)) for g in segs]})", sq is None
              and [(g.kind, g.location, g.start, g.event) for g in segs[1:3]]
              == [("event", 14, -1, 4), ("world", 14, career_sessions.CTM_EVENT_SIT, 0)] and len(segs[1].parts) == 2)
        ev = segs[1] if len(segs) > 1 else None
        d = ev.descriptor().splitlines() if ev else []
        ai = [int(x.split()[5]) for x in d if x.startswith(("slot 2 ", "slot 3 "))]
        check(f"K11b: its descriptor: rival time, two humans, Griff and a stand-in ({ai})", ev is not None
              and all(x in d for x in ("mode 5", "event 4", "humans 2", "ai 2", "riders 4", "career 2",
                                       f"career_rec 1 {ev.parts[1].start_hash}")) and len(ai) == 2 and ai[0] == 5
              and ai[1] not in (3, 4, 5))
        rp, rq = career.CTM.store.commits(P.id), career.CTM.store.commits(Q.id)
        ep = [r for r in rp if ev and r["run_key"] == ev.run_key]
        eq = [r for r in rq if ev and r["run_key"] == ev.run_key]
        check("K11b: the event's end commit stored for both careers, each paid its own (10,000 and 5,000)",
              len(ep) == len(eq) == 1 and json.loads(ep[0]["delta"]).get("money") == 10000
              and json.loads(eq[0]["delta"]).get("money") == 5000)
        os.remove(os.path.join(core.ARGS.runs, "coop_rival"))
        # round K3d: a solo rider at a Freestyle course's gate (R&B): its career event, the human alone (the
        # handler's five simulated scores: no AI riders), then the world at its bottom (the stand-in's Quit)
        open(os.path.join(core.ARGS.runs, "trick_gate"), "w").close()
        T = accounts.Account(9300031, "TrickT", "email")
        T.name_set, T.events, T.riders = True, queue.Queue(), [4]
        core.S.accounts[T.id] = T
        st, o = call(T, "POST", "/v1/career/sessions", {"character": 4})
        ts = career.CTM.sessions.get(T.id)
        check(f"K3d: a solo session ({st})", st == 200 and ts is not None)
        sq = wait(T, lambda s: s is None, 60)
        segs = ts.segments if ts else []
        check(f"K3d: world -> R&B's career Slopestyle at its gate -> the world at its bottom -> the Quit "
              f"({[(g.kind, g.location, g.start) for g in segs]})", sq is None and [(g.kind, g.location, g.start)
                                                                                  for g in segs[1:]]
              == [("event", 5, -1), ("world", 5, core.ARGS.ctm_event_exit)] and segs[0].kind == "world")
        ev = segs[1] if len(segs) > 1 else None
        d = ev.descriptor().splitlines() if ev else []
        check(f"K3d: the Freestyle event's descriptor: Slopestyle (mode 1, event 1), the human alone, career 1 ({d})",
              ev is not None and all(x in d for x in ("location 5", "path 0", "mode 1", "event 1", "humans 1", "ai 0",
                                                       "riders 1", "career 1", "intro 1", "stats_max 0",
                                                       f"career_rec 0 {ev.start_hash}"))
              and any(x.startswith("slot 0 ctrl 0 char 4 ") for x in d)
              and not any(x.startswith(("slot 1 ", "freeride", "match")) for x in d))
        rt = career.CTM.store.commits(T.id)
        et = [r for r in rt if ev and r["run_key"] == ev.run_key]
        mt = json.loads(career.CTM.store.row(T.id)["summary"])["account"]
        check("K3d: the event's end commit stored: its cash, R&B's gold in the summary (score type 17)",
              len(et) == 1 and et[0]["kind"] == "segment" and json.loads(et[0]["delta"]).get("money") == 10000
              and mt["scores"][17]["medal"] == "gold" and mt["scores"][17]["best"] == 310000)
        check("K3d: its heats read as Freestyle's (points)", ev is not None and [
            (n, sl[0]["value"]) for n, sl in career_boards.ctm_event_heats(open(ev.log_path).read())]
              == [(1, 3560), (2, 160000), (3, 310000)])
        os.remove(os.path.join(core.ARGS.runs, "trick_gate"))
        # round K12: a party of two rides together (career.invite, the pair); a drop parks the partner, its Continue
        # regroups; the lodge in co-op (one player's order while the other rides on); a co-op Quit: that player
        # leaves, the other rides on solo; then a friend's drop-in on a solo session
        open(os.path.join(core.ARGS.runs, "k12_stage"), "w").write("0")
        career_sessions.CTM_SNAPJOIN = False    # (K12's regroup: the drop's Continue; round K12b's join below)
        pt = parties.Party(P)
        pt.members.append([Q, time.monotonic()])
        Q.party = pt
        while not Q.events.empty():
            Q.events.get_nowait()
        hp, hq = career.CTM.store.row(P.id)["hash"], career.CTM.store.row(Q.id)["hash"]
        st, o = call(P, "POST", "/v1/career/sessions", {"character": 4, "party": True})
        ev = []
        while not Q.events.empty():
            ev.append(Q.events.get_nowait())
        check(f"K12: ride together: the first request waits, the partner invited ({st}, {o})", st == 200
              and o["session"] is None and any("career.invite" in str(e) and "CoopP" in str(e) for e in ev))
        check("K12: ride together without a party of two: 409", call(A, "POST", "/v1/career/sessions",
                                                                    {"character": 4, "party": True})[0] == 409)
        st, o = call(Q, "POST", "/v1/career/sessions", {"character": 3, "party": True})
        cs = career.CTM.sessions.get(P.id)
        check(f"K12: the partner's: one co-op session ({st})", st == 200 and cs is not None
              and career.CTM.sessions.get(Q.id) is cs and o["session"]["coop"]["partner"] == "CoopP")
        sq = wait(Q, lambda x: x and x.get("coop", {}).get("away") == "dropped", 30)
        sp = call(P, "GET", "/v1/career/session")[1]["session"]
        check(f"K12: the drop parks the partner: its view parked, away; the host's riding ({sq}, {sp})",
              sq is not None and sq["state"] == "parked" and sq["segment"] is None
              and sp["state"] == "running" and sp["coop"].get("partner_away") == "dropped")
        time.sleep(0.5)
        g = cs.segments[0] if cs else None
        rq = [r for r in career.CTM.store.commits(Q.id) if g and r["run_key"] == g.run_key]
        rp = [r for r in career.CTM.store.commits(P.id) if g and r["run_key"] == g.run_key]
        check(f"K12: after the park the riding career's commits alone ({len(rp)}, {len(rq)})",
              len(rq) == 1 and len(rp) == 2 and json.loads(rp[1]["delta"]).get("money") == 300)
        st, o = call(Q, "POST", "/v1/career/session/continue", {})
        check(f"K12: the dropped player's Continue: the regroup ({st})", st == 200)
        career_sessions.CTM_SNAPJOIN = True     # (on for K12b's tests below; off by default since the user's call)
        sp = wait(P, lambda x: x and x["state"] == "parked", 30)
        g = cs.segments[-1] if cs else None
        check(f"K12: the regroup: the next segment co-op again at the boundary's place "
              f"({[x.location for x in cs.segments]})",
              len(cs.segments) == 2 and cs.segments[0].boundary[0] == "regroup" and g.location == 17
              and len(g.parts) == 2 and g.parts[1].acc is Q)
        check("K15: ... and the two are a party again", parties.party_of(P) is not None
              and parties.party_of(P) is parties.party_of(Q))
        sq = call(Q, "GET", "/v1/career/session")[1]["session"]
        check(f"COLODGE: a yes at the lodge's door: both in it, the port given back ({sp}, {cs.port})", all(
              x is not None and x["state"] == "parked" and x.get("station") == {"location": 17, "arg": 4}
              and x["coop"]["lodge"]["partner"] == {"menu": "", "ready": False, "here": True, "from": h, "career": h}
              for x, h in ((sp, cs.hash2), (sq, cs.hash))) and cs.port is None)
        for a, h in ((P, cs.hash2), (Q, cs.hash)):
            check(f"COLODGE: {a.name} reads the partner's career", career.ctm_file_call(a, f"hash={h}")[0] == 200)
        st, o = call(P, "POST", "/v1/career/orders", {"character": 4, "base": cs.hash, "attributes": [1] + [0] * 6})
        check(f"K12: the lodge's order in co-op ({st}, {o.get('error')})", st == 200)
        sp = wait(P, lambda x: x and (x.get("order") or {}).get("state") in ("done", "refused"), 30)
        check(f"K12: the order done on the player's own career ({sp and sp.get('order')})", sp is not None
              and sp["order"]["state"] == "done" and cs.hash == sp["order"]["hash"])
        shop, was = cs.hash, sq["coop"]["lodge"]["partner"]["career"]
        sq = call(Q, "GET", "/v1/career/session")[1]["session"]
        check(f"COLODGE: the partner sees its new career, and the one it came in with ({sq['coop']['lodge']})",
              sq["coop"]["lodge"]["partner"]["career"] == shop != was == sq["coop"]["lodge"]["partner"]["from"]
              and career.ctm_file_call(Q, f"hash={shop}")[0] == 200)
        st, o = call(P, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": True})
        sq = call(Q, "GET", "/v1/career/session")[1]["session"]
        check(f"COLODGE: one ready: the other told, nobody leaves ({st}, {sq['coop']['lodge']})", st == 200
              and sq["coop"]["lodge"]["partner"]["ready"] and cs.state == "parked" and len(cs.segments) == 2)
        st, o = call(P, "POST", "/v1/career/session/lodge", {"menu": "buy", "ready": False})
        check("COLODGE: back to the shop: not ready", st == 200 and not o["session"]["coop"]["lodge"]["you"]["ready"])
        check("COLODGE: no such menu, no ready, a stranger: refused",
              call(P, "POST", "/v1/career/session/lodge", {"menu": "bar", "ready": True})[0] == 400
              and call(P, "POST", "/v1/career/session/lodge", {"menu": "buy"})[0] == 400
              and call(A, "POST", "/v1/career/session/lodge", {"menu": "buy", "ready": True})[0] == 409)
        call(Q, "POST", "/v1/career/orders", {"character": 3, "base": cs.hash2, "attributes": [0, 1] + [0] * 5})
        call(P, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": True})
        st, o = call(Q, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": True})
        check(f"COLODGE: both ready, an order still checked: they wait for it ({cs.state})", st == 200
              and cs.state == "parked")
        wait(P, lambda x: x is None, 40)
        sq = wait(Q, lambda x: x is None, 5)
        segs = cs.segments
        check(f"K12: the next co-op segment from both shops' careers, side by side at the door; Q's Quit: Q leaves, P "
              f"rides on solo, then its Quit ({[(x.location, x.start, len(x.parts)) for x in segs]})",
              sq is None and len(segs) == 4 and segs[2].start == career_sessions.CTM_EVENT_SIT
              and segs[2].skip == (4, 17) and any(r["hash_after"] == segs[2].parts[1].start_hash and r["kind"] == "shop"
                                                  for r in career.CTM.store.commits(Q.id))
              and segs[2].location == 17 and segs[2].start_hash == shop and len(segs[2].parts) == 2
              and len(segs[3].parts) == 1 and segs[3].acc is P and segs[3].location == 1
              and any(x is cs and x.why == "the player's Quit" for x in career.CTM.done))
        rp, rq = career.CTM.store.commits(P.id), career.CTM.store.commits(Q.id)
        check("K12: both chains whole (each row on the one before)", all(
            r[i]["hash_before"] == r[i - 1]["hash_after"] for r in (rp, rq) for i in range(1, len(r))))
        # a friend drops in: P rides solo, Q (its party) asks to ride together: the world ends for the regroup, the
        # next segment co-op; P's Quit: Q rides on solo
        open(os.path.join(core.ARGS.runs, "k12_stage"), "w").write("9")
        st, o = call(P, "POST", "/v1/career/sessions", {"character": 4})
        wait(P, lambda x: x and x["state"] == "running" and x["segment"] and x["segment"].get("server"), 30)
        time.sleep(0.3)
        st, o = call(Q, "POST", "/v1/career/sessions", {"character": 3, "party": True})
        cs = career.CTM.sessions.get(P.id)
        check(f"K12: the drop-in: Q joins P's session ({st}, {o.get('session', {}).get('coop')})", st == 200
              and cs is not None and career.CTM.sessions.get(Q.id) is cs
              and o["session"]["coop"].get("away") == "joining")
        sq = wait(Q, lambda x: x is None, 40)
        segs = cs.segments if cs else []
        check(f"K12: the drop-in's regroup, the co-op segment, P's Quit, Q solo "
              f"({[(x.location, len(x.parts)) for x in segs]})",
              sq is None and len(segs) == 3 and segs[0].boundary[0] == "regroup" and len(segs[1].parts) == 2
              and segs[1].location == 3 and len(segs[2].parts) == 1 and segs[2].acc is Q)
        # round K12b: a drop parks Q; its Continue while P rides the world on: the same segment's token again (Q's
        # new game joins from P's snapshot), no regroup; the server's unpark: Q rides, both commit again
        open(os.path.join(core.ARGS.runs, "k12_stage"), "w").write("20")
        while not Q.events.empty():
            Q.events.get_nowait()
        call(P, "POST", "/v1/career/sessions", {"character": 4, "party": True})
        st, o = call(Q, "POST", "/v1/career/sessions", {"character": 3, "party": True})
        cs = career.CTM.sessions.get(P.id)
        sq = wait(Q, lambda x: x and x.get("coop", {}).get("away") == "dropped", 30)
        g = cs.segments[0] if cs else None
        tok = g.tokens.get(Q.id) if g else None
        check(f"K12b: the drop parks Q ({st}, {sq})", sq is not None and tok is not None and sq["segment"] is None)
        st, o = call(Q, "POST", "/v1/career/session/continue", {})
        mine = o.get("session") or {}
        sp = call(P, "GET", "/v1/career/session")[1]["session"]
        check(f"K12b: the Continue: the running segment's own token again, no regroup ({st}, {mine.get('state')})",
              st == 200 and mine.get("state") == "running" and (mine.get("segment") or {}).get("token")
              == tok[1].hex() and mine["segment"].get("slot") == 1 and cs.away.get(Q.id) == "snapjoin"
              and sp["coop"].get("partner_away") == "joining" and len(cs.segments) == 1)
        sq = wait(Q, lambda x: x and x.get("state") == "running" and not x.get("coop", {}).get("away")
                  and not cs.away, 30)
        check(f"K12b: the unpark: Q rides again in the same segment ({cs.away}, {len(cs.segments)})",
              sq is not None and len(cs.segments) == 1 and not cs.snapjoin)
        wait(P, lambda x: x is None, 40)
        segs = cs.segments
        rq = [r for r in career.CTM.store.commits(Q.id) if r["run_key"] == g.run_key]
        rp = [r for r in career.CTM.store.commits(P.id) if r["run_key"] == g.run_key]
        check(f"K12b: Q's commits before the drop and after the join, P's all; Q's Quit, P solo "
              f"({len(rq)}, {len(rp)}, {[(x.location, len(x.parts)) for x in segs]})",
              len(rq) == 3 and len(rp) == 4 and g.boundary[0] == "quit" and len(segs) == 2
              and len(segs[1].parts) == 1 and segs[1].acc is P)
        rq = career.CTM.store.commits(Q.id)
        check("K12b: Q's chain whole", all(rq[i]["hash_before"] == rq[i - 1]["hash_after"]
                                          for i in range(1, len(rq))))
        # round COLODGE: the lodge with a partner who is gone, one who never is ready, one who leaves; a hub's restart
        for stage in (80, 81, 82, 83):
            open(os.path.join(core.ARGS.runs, "k12_stage"), "w").write(str(stage))
            for a in (Q, P):
                call(a, "DELETE", "/v1/career/session")
            wait(P, lambda x: x is None, 40)
            wait(Q, lambda x: x is None, 40)
            for a, ch in ((P, 4), (Q, 3)):
                call(a, "POST", "/v1/career/sessions", {"character": ch, "party": True})
            cs = career.CTM.sessions.get(P.id)
            wait(P, lambda x: x and x["state"] == "parked", 30)
            if stage == 80:
                evq, Q.events = Q.events, None
                Q.seen = time.monotonic() - 60
                call(P, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": True})
                career_sessions.ctm_lodge_sweep(time.monotonic())
                sp = call(P, "GET", "/v1/career/session")[1]["session"]
                check(f"COLODGE: the partner gone in the lodge: told ({sp['coop']['lodge']['partner']})",
                      not sp["coop"]["lodge"]["partner"]["here"] and cs.state == "parked")
                st, o = call(P, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": False, "alone": True})
                check(f"COLODGE: alone, not ready: refused ({st})", st == 409)
                st, o = call(P, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": True, "alone": True})
                Q.events = evq
                sq = call(Q, "GET", "/v1/career/session")[1]["session"]
                check(f"COLODGE: on alone: the gone partner's lodge stays for it ({st}, {sq['coop']})", st == 200
                      and sq["coop"].get("away") == "lodge" and sq.get("station") and "lodge" not in sq["coop"]
                      and sq["station"].get("from") == cs.hash2
                      and len(cs.segments[-1].parts) == 1 and cs.segments[-1].acc is P)
            elif stage == 81:
                came = cs.hash2
                call(P, "POST", "/v1/career/session/lodge", {"menu": "lodge", "ready": True, "alone": True})
                sq = call(Q, "GET", "/v1/career/session")[1]["session"]
                check(f"COLODGE: on alone, the partner still shopping: its lodge stays ({sq['coop']})",
                      sq["coop"].get("away") == "lodge"
                      and sq.get("station") == {"location": 17, "arg": 4, "from": came})
                h = cs.hash2
                st, o = call(Q, "POST", "/v1/career/orders", {"character": 3, "base": h, "attributes": [1] + [0] * 6})
                sq = wait(Q, lambda x: x and (x.get("order") or {}).get("state") in ("done", "refused"), 30)
                check(f"COLODGE: ... and its order goes through ({st}, {sq and sq.get('order')})", sq is not None
                      and sq["order"]["state"] == "done" and cs.hash2 == career.CTM.store.row(Q.id)["hash"] != h)
                check(f"COLODGE: ... the career it came in with still said ({sq and sq.get('station')})",
                      sq is not None and sq["station"].get("from") == came != cs.hash2)
            elif stage == 82:
                h = cs.hash
                call(P, "POST", "/v1/career/orders", {"character": 4, "base": h, "attributes": [1] + [0] * 6})
                call(Q, "DELETE", "/v1/career/session")
                sp = wait(P, lambda x: x and (x.get("order") or {}).get("state") in ("done", "refused"), 30)
                check(f"COLODGE: the partner leaves in the lodge, this one's order under way: done, its lodge stays "
                      f"({sp})", sp is not None and sp["order"]["state"] == "done" and sp["state"] == "parked"
                      and "coop" not in sp and sp["career"] == career.CTM.store.row(P.id)["hash"] != h)
                st, o = call(P, "POST", "/v1/career/session/continue", {})
                check(f"COLODGE: ... and it rides on from there ({st})", st == 200)
            else:
                froms = dict(cs.shared["from"])
                call(P, "POST", "/v1/career/orders", {"character": 4, "base": cs.hash, "attributes": [1] + [0] * 6})
                wait(P, lambda x: x and (x.get("order") or {}).get("state") in ("done", "refused"), 30)
                with core.LOCK:
                    career.ctm_sessions_keep()
                    kept = dict(career.CTM.sessions)
                    for a in (P, Q):
                        del career.CTM.sessions[a.id]
                    career.ctm_sessions_back()
                    back = career.CTM.sessions.get(P.id)
                    for a in kept:
                        career.CTM.sessions.setdefault(a, kept[a])
                check(f"COLODGE: a restarted hub: both in the lodge still ({back and back.shared})", back is not None
                      and back is not cs and back.shared is not None and back.shared["from"] == froms
                      and back.hash != froms[P.id] and career.CTM.sessions.get(Q.id) is back)
            for a in (P, Q):
                r = career.CTM.store.commits(a.id)
                check(f"COLODGE: {stage}: {a.name}'s chain whole", all(
                    r[i]["hash_before"] == r[i - 1]["hash_after"] for i in range(1, len(r))))
        os.remove(os.path.join(core.ARGS.runs, "k12_stage"))
        for a in (Q, P):
            call(a, "DELETE", "/v1/career/session")
        wait(P, lambda x: x is None, 40)
        # round K15: the partner gone in a co-op event: the other rides on alone on the mountain, the dropped one may
        # rejoin; an invite taken back; the career's last rider; a killed hub's segment
        while not Q.events.empty():
            Q.events.get_nowait()
        call(P, "POST", "/v1/career/sessions", {"character": 4, "party": True})
        st, o = call(P, "DELETE", "/v1/career/session")
        ev = []
        while not Q.events.empty():
            ev.append(Q.events.get_nowait())
        check(f"K15: an invite taken back is told ({st})", st == 200 and o["session"] is None
              and P.id not in career.CTM.pairs
              and [('"from": "CoopP"' in str(e) or "'from': 'CoopP'" in str(e)) for e in ev if "career.invite"
                   in str(e)] == [True, False])
        open(os.path.join(core.ARGS.runs, "k12_stage"), "w").write("40")
        call(P, "POST", "/v1/career/sessions", {"character": 4, "party": True})
        st, o = call(Q, "POST", "/v1/career/sessions", {"character": 3, "party": True})
        cs = career.CTM.sessions.get(P.id)
        sq = wait(Q, lambda x: x and x.get("coop", {}).get("away") == "dropped", 40)
        segs = list(cs.segments) if cs else []
        check(f"K15: a drop in a co-op event: the other rides on, on the mountain "
              f"({[(x.kind, x.location, len(x.parts)) for x in segs]}, {sq and sq.get('note')})",
              sq is not None and sq["state"] == "parked" and sq.get("note") == "Connection lost"
              and [(x.kind, x.location, len(x.parts)) for x in segs[:3]]
              == [("world", segs[0].location, 2), ("event", 0, 2), ("world", 0, 1)] and segs[2].acc is P)
        for a in (Q, P):
            call(a, "DELETE", "/v1/career/session")
        wait(P, lambda x: x is None, 40)
        check("K15: the career's last rider", call(Q, "GET", "/v1/me/career")[1]["career"]["rider"] == 3)
        # (the hub killed with a segment under way: its two last commits only in the segment's folder)
        d = os.path.join(core.ARGS.runs, "ctm99_01_world1_1_test")
        os.makedirs(os.path.join(d, "out"))
        row, lines, prev = career.CTM.store.row(P.id), [], None
        for seq, kind in ((1, 1), (2, 2)):
            r = bytearray(career.CTM.store.blob(row["hash"])[0])
            struct.pack_into("<i", r, 4 * career_store.career_rec().RECORD + 0xAC4, 7000 + seq)
            data = career_store.career_rec().build(career_store.career_rec().share(bytes(r), 4), b"", kind, seq,
                                                   60 * seq, 0, 4,
                                                   bytes.fromhex(row["hash"]), 1)
            path = os.path.join(d, "out", f"career-{seq:03d}-s0.ssx3car")
            with open(path, "wb") as f:
                f.write(data)
            prev = career_store.career_rec().parse(data)["hash"].hex()
            if seq == 1:                        # (the second one's line never came)
                lines.append(f"[ctm] commit 1 kind commit tick 60 slot 0 character 4 base {row['hash']} hash {prev} "
                             f"file {path} (the interval)")
        with open(os.path.join(d, "server.log"), "w") as f:
            f.write("\n".join(lines) + "\n")
        career.CTM.store.meta_set(career_sessions.CTM_OPEN + os.path.basename(d), [[P.id, 0, 4, row["hash"]]])
        career.CTM.store.meta_set(career_sessions.CTM_OPEN + "ctm98_01_world1_1_gone", [[Q.id, 0, 3, "0" * 64]])
        n = career.ctm_recover()
        now = career.CTM.store.row(P.id)
        check(f"K15: a killed hub's segment: its commits stored at the next start, once ({n})", n == 2
              and now["hash"] == prev and now["seq"] == row["seq"] + 2
              and not career.CTM.store.meta_keys(career_sessions.CTM_OPEN)
              and career.ctm_recover() == 0 and career.CTM.store.row(P.id)["seq"] == now["seq"])
        career.CTM.store.meta_set(career_sessions.CTM_OPEN + os.path.basename(d), [[P.id, 0, 4, row["hash"]]])
        check("K15: ... and nothing twice, or on a career that moved", career.ctm_recover() == 0
              and career.CTM.store.row(P.id)["hash"] == prev)
        # ... and its session: parked for both, with the next id (a running client drops an id it had)
        career.CTM.store.meta_set("career_sessions", [{"host": P.id, "character": 4, "partner": Q.id, "character2": 3,
                                                       "location": 5, "at": int(time.time())},
                                                      {"host": A.id, "character": 4, "partner": None,
                                                       "character2": None,
                                                       "location": 5, "at": int(time.time()) - 90000}])
        was = career.CTM.next_id
        n, sq = career.ctm_sessions_back(), call(Q, "GET", "/v1/career/session")[1]["session"]
        check(f"K15: a session kept over the hub's restart ({n}, {sq})", n == 1 and sq is not None
              and sq["state"] == "parked" and sq["note"] == "The service restarted" and sq["id"] == was + 1
              and sq["coop"]["partner"] == "CoopP" and sq["next"]["location"] == 5 and sq["character"] == 3
              and career.CTM.store.meta("career_next_id") == was + 1)
        P.party = Q.party = None
        st, o = call(Q, "POST", "/v1/lobbies", {})
        sp = call(P, "GET", "/v1/career/session")[1]["session"]
        check(f"K15: a paused session: the partner's lobby takes it out of it ({st}, {o.get('error')})", st == 200
              and Q.lobby is not None and career.CTM.sessions.get(Q.id) is None and sp["state"] == "parked"
              and "coop" not in sp)
        call(Q, "POST", f"/v1/lobbies/{Q.lobby.id if Q.lobby is not None else 0}/leave", {})
        call(P, "DELETE", "/v1/career/session")
        check("K15: ... and none once they left", career.CTM.sessions.get(P.id) is None
              and career.CTM.sessions.get(Q.id) is None
              and not career.CTM.store.meta("career_sessions"))
        # round K17: the operator's `ctm`, and a player signed out for good in the middle of a co-op segment
        open(os.path.join(core.ARGS.runs, "k12_stage"), "w").write("60")
        call(P, "POST", "/v1/career/sessions", {"character": 4, "coop": Q.id})
        call(Q, "POST", "/v1/career/sessions", {"character": 3, "coop": P.id})
        cs = career.CTM.sessions.get(P.id)
        wait(P, lambda x: cs.cur is not None and cs.cur.rode, 20)
        with core.LOCK:
            text, line = admin.adm_ctm([], ""), admin.adm_status([], "")
        check(f"K17: `ctm` and `status` name the session ({text})", "CoopP and CoopQ: running at " in text
              and "2 rider" not in text and "0 paused" in text and f"port {cs.cur.port}" in text and "careers " in text
              and "Conquer the Mountain: 1 of 1 riding" in line)
        hp, hq, seg = career.CTM.store.row(P.id)["seq"], career.CTM.store.row(Q.id)["seq"], cs.cur
        with core.LOCK:
            accounts.account_ban(Q, "a test")
        sp = wait(P, lambda x: x and x["state"] == "parked", 20)
        check(f"K17: a banned player's session ends with both commits stored; the partner's stays, paused ({sp})",
              sp is not None and "coop" not in sp and career.CTM.sessions.get(Q.id) is None and seg.boundary[0] == "hub"
              and (career.CTM.store.row(P.id)["seq"], career.CTM.store.row(Q.id)["seq"]) == (hp + 1, hq + 1))
        with core.LOCK:
            accounts.account_unban(Q)
            text = admin.adm_ctm(["end", "all"], "")
        check(f"K17: `ctm end all` ({text})", text == "ctm end: 1 session(s)" and not career.CTM.sessions)
        os.remove(os.path.join(core.ARGS.runs, "k12_stage"))
        check("no CTM process left", all(g.proc is None or g.proc.poll() is not None
                                         for d in career.CTM.done for g in d.segments))
        # the looks' migration (the operator's job) on a scratch state and records file
        core.ARGS.state = os.path.join(tmp, "state.json")
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "test")
        check("K7 migration: the store on the scratch records file", career.ctm_setup(records.RECORDS) == "")
        C, D, E = (accounts.Account(9300011, "MigC", "discord"), accounts.Account(9300012, "MigD", "email"),
                   accounts.Account(9300013, "MigE", "dev"))
        for a in (C, D, E):
            a.name_set, a.events = True, queue.Queue()
            a.looks = [[7, 9], [], [8], [], [], [9]] if a is not D else [[7], [], [], [], [], []]
        core.S.accounts = {a.id: a for a in (C, D, E)}
        check("K7 migration: a dry run changes nothing", career.ctm_migrate_looks(True) == 0 and C.looks[0] == [7, 9]
              and career.CTM.store.meta("ctm_looks_migrated") is None)
        check("K7 migration: made the template (the new career job), reset the unowned items",
              career.ctm_migrate_looks() == 0 and C.looks == [[7], [], [8], [], [], []] and D.looks[0] == [7]
              and E.looks[0] == [7, 9] and career.CTM.store.meta("career_new") is not None)
        check("K7 migration: the notices", (C.notice, D.notice, E.notice)
              == (career.LOOKS_NOTICE, "Alpha Tester title unlocked.", ""))
        with records.RECORDS.mu:
            got = records.RECORDS.db.execute(
                "SELECT account_id FROM unlocks WHERE kind = 'title' AND id = 'alpha-tester' "
                "ORDER BY account_id").fetchall()
        check(f"K7 migration: Alpha Tester for every tester, not a dev account ({got})",
              [r[0] for r in got] == [C.id, D.id])
        m = career.CTM.store.meta("ctm_looks_migrated") or {}
        check(f"K7 migration: its record ({m})", (m.get("accounts"), m.get("items_reset"), m.get("marked"))
              == (2, 2, 2))
        with open(core.ARGS.state) as f:
            kept = {a["id"]: a for a in json.load(f)["accounts"]}
        check("K7 migration: the state file keeps the looks and the notice",
              kept[C.id]["looks"][0] == [7] and kept[C.id].get("notice") == career.LOOKS_NOTICE and E.id not in kept)
        check("K7 migration: a second run refused", career.ctm_migrate_looks() == 1)
        C.looks[0] = [7, 9]
        check("K7 migration: --force runs again (the title kept once)", career.ctm_migrate_looks(force=True) == 0
              and C.looks[0] == [7] and (career.CTM.store.meta("ctm_looks_migrated") or {}).get("marked") == 0)
        # round K17: a deleted account's career goes; what another career needs stays, and the template
        tmpl = career.CTM.store.meta("career_new")["hash"]
        for a in (D, E):
            career.CTM.store.create(a.id, career.CTM.store.file(tmpl), "test")
        r = bytearray(career.CTM.store.blob(tmpl)[0])
        struct.pack_into("<i", r, 4 * career_store.career_rec().RECORD + 0xAC4, 4321)
        career.CTM.store.commit(D.id, types.SimpleNamespace(start_hash=tmpl, last_hash=tmpl, last_seq=0, slot=0,
                                                            character=4,
                                                            run_key="k17"),
                                career_store.career_rec().build(career_store.career_rec().share(bytes(r), 4), b"", 2,
                                                                1, 60, 0, 4,
                                                                bytes.fromhex(tmpl), 1))
        own = career.CTM.store.row(D.id)["hash"]
        with core.LOCK:
            accounts.account_delete(D)
        check("K17: a deleted account's career is gone, its own versions too; another's and the template stay",
              career.CTM.store.row(D.id) is None and not career.CTM.store.commits(D.id) and own != tmpl
              and career.CTM.store.blob(own) is None and career.CTM.store.blob(tmpl) is not None
              and career.CTM.store.row(E.id)["hash"] == tmpl and not career.CTM.store.db.execute(
                  "SELECT 1 FROM career_progress WHERE account_id = ?", (D.id,)).fetchone())
        check("K7: GET /v1/me carries the notice; DELETE /v1/me/notice clears it",
              call(C, "GET", "/v1/me")[1]["me"].get("notice") == career.LOOKS_NOTICE
              and call(C, "DELETE", "/v1/me/notice")[0] == 200 and C.notice == ""
              and not call(C, "GET", "/v1/me")[1]["me"].get("notice"))
    finally:
        sys.stdout = real
        for k, v in saved.items():
            setattr(core.ARGS, k, v)
        career.CTM, records.RECORDS = saved_g
        career_boards.ctm_records_off()         # round K8: the scratch file's --ctm reads end with it
        shutil.rmtree(tmp, ignore_errors=True)
    if fails:
        print("career self-test FAILED:\n  " + "\n  ".join(fails) + "\n--- log ---\n" + out.getvalue()[-6000:])
        return 1
    print("career self-test passed (round K4: career_rec's summary and completion, the store's chain and refusals, a "
          "solo session world -> Transport -> world -> event -> world -> crash -> continue -> Quit, the pool's cap, "
          "the career file; round K5: the status feature, a Transport to an event; round K6: the lodge's orders, the shop "
          "job's result stored on the career's hash, its refusal, the next segment from the shop's career; round K7: "
          "looks and uber tricks checked against the online career, the forward filter, equip orders, the online "
          "cheat character in the descriptor, today's behaviour without --ctm, the looks' migration on a scratch "
          "state and records file, the notice; round K9: a co-op session from two requests, its descriptor and "
          "both careers, commits in pairs (one refused: neither stored), the partner's file, the next segment; round "
          "K12: ride together from a party of two, the drop's park and regroup, the lodge in co-op, "
          "a co-op Quit, a friend's drop-in; round K12b: the dropped player's Continue joins the running segment "
          "from the partner's snapshot, no regroup; round K11b: a co-op Transport to a rival event, its 2v2 "
          "descriptor, both end commits; round K15: a drop in a co-op event, an invite taken back, the last rider, a "
          "killed hub's segment)")
    return 0
