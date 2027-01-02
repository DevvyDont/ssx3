#!/usr/bin/env python3
"""ach_ride_check.py: achievements earned in the ride, through a local hub with real race servers and two real clients
(round ACLIVE; docs/online/HUB.md section 98). ctm_session.py's clients, hub and options; its folders and its rules hold
here too. A PASS or FAIL line per step.

    tools/online/ach_ride_check.py --server SRV --exe EXE --out DIR --scenario NAME[,NAME...] [--windows] [--frames]

What a test forces says so in its line: a career's start (49 collectibles, 9 Big Challenges), a counter's start just
below a step, a Big Challenge's offer and pass.
"""
import json
import os
import signal
import sqlite3
import struct
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import career_rec as CR  # noqa: E402
import ctm_session as S  # noqa: E402

TOAST = r"ui: achievements: in the ride: (\S+)"
SHOWN = []                                      # (client, achievement): what its game said in a ride


def steps(r, name):
    """NAME's stored steps, {(id, step): seen}."""
    aid = next(a["id"] for a in json.loads((r.out / "hub" / "state.json").read_text())["accounts"]
               if a["name"] == name)
    db = sqlite3.connect(r.out / "hub" / "results.db", timeout=10)
    try:
        return aid, {(a, s): seen for a, s, seen in db.execute(
            "SELECT id, step, seen FROM ach_steps WHERE account_id = ?", (aid,))}
    finally:
        db.close()


def below(r, name, **agg):
    """NAME's counters set (a test's): the next of each earns its step. Its `air` is in ms, `rail` in cm."""
    aid, _ = steps(r, name)
    db = sqlite3.connect(r.out / "hub" / "results.db", timeout=10)
    with db:
        row = db.execute("SELECT agg FROM ach_state WHERE account_id = ?", (aid,)).fetchone()
        now = dict(json.loads(row[0]) if row else {}, **agg)
        if row:
            db.execute("UPDATE ach_state SET agg = ? WHERE account_id = ?", (json.dumps(now), aid))
        else:
            db.execute("INSERT INTO ach_state (account_id, agg, sig, rules, updated_at) VALUES (?, ?, '0|0|0', 1, 0)",
                       (aid, json.dumps(now)))
    db.close()
    r.note(f"  {name}'s counters start at {agg} (a test's)")


def watch(r, c, since, secs, want=1, shot="toast"):
    """C's ride for SECS, or until it has said WANT steps: a picture of each. @return the achievements"""
    end, got = time.monotonic() + secs, []
    while time.monotonic() < end and len(got) < want and c.alive():
        ms = c.log.all(TOAST, since)
        if len(ms) > len(got):
            got.append(ms[len(got)].group(1))
            SHOWN.append((c.name, got[-1]))
            time.sleep(0.6)
            c.shot(f"{shot}_{got[-1]}")
        time.sleep(0.1)
    return got


def late(r, c, since):
    """The hub's stored-to-shown time: each step's server line, hub line and client line are in the logs; here only the
    count of what was told twice."""
    said = [m.group(1) for m in c.log.all(TOAST, since)]
    return len(said) == len(set(said)), said


def event(r, rules, label, primed, want, secs):
    """An event of a lobby of two with RULES: what it says in the ride; then the first game is killed."""
    a, b = r.a1, r.b1
    a.send("hub create")
    r.need("a lobby", r.until(lambda: r.hublog.find(r"lobby \S+"), 15))
    time.sleep(4)
    a.send(f"hub {rules}")
    time.sleep(3)
    below(r, a.name, **primed)
    b.send("hub ready")
    runs = r.out / "hub" / "runs"
    n = len(list(runs.glob("race*/server.log")))
    since = {c.name: c.log.mark() for c in (a, b)}
    a.send("hub start:2")
    r.need(f"{label} starts", r.until(lambda: len(list(runs.glob("race*/server.log"))) > n, 90))
    log = S.Log(max(runs.glob("race*/server.log"), key=lambda p: p.stat().st_mtime))
    r.need("both ride it", r.until(lambda: log.find(r"^\[net\] tick [1-9]\d*:"), 120))
    got = watch(r, a, since[a.name], secs, want, label.split()[0].lower())
    r.step(f"{label}: told in the ride", len(got) >= want, ", ".join(got))
    return log, since, got


def quit_at_once(r, label, got):
    """The first game killed right after a step was told: it is there, also after the hub is killed and started."""
    a = r.a1
    _, had = steps(r, a.name)
    a.proc and r.kill_pid(a)
    time.sleep(1)
    r.hub_stop(kill=True)
    r.hub_start()
    _, now = steps(r, a.name)
    ids = {i for i, _ in now}
    r.step(f"{label}: the game and the hub killed: the steps are there", got and set(got) <= ids and set(had) <= set(now),
           ", ".join(f"{i} {s}" for i, s in sorted(now)))


def race(r):
    """A Race of two: a counter's step at its first minute; the game and the hub killed then."""
    r.begin()
    _, _, got = event(r, "rules:loc=0/heats=1", "Race at Snow Jam", {"air": 599500}, 1, 150)
    time.sleep(3)
    quit_at_once(r, "a race", got)


def whole(r):
    """A Race of two to its end: what the ride told is not said again."""
    r.begin()
    log, since, got = event(r, "rules:loc=0/heats=1", "Race at Snow Jam", {"air": 599500}, 1, 150)
    a = r.a1
    r.step("the race ends", r.until(lambda: r.hublog.find(r"race \d+: the server exited"), 400, 1.0), "")
    m = r.until(lambda: a.log.find(r"ui: achievements: the message: .*", since[a.name]), 120, 0.5)
    a.shot("after_the_race")
    once, said = late(r, a, since[a.name])
    news = [x.group(0) for x in a.log.all(r"achievements: \d+ new.*|ui: achievements: .*", since[a.name])]
    r.step("each step told once", once and m and not any(i in m.group(0) for i in got), " | ".join(news))


def trick(r):
    """A Slopestyle Jam of two at R&B: a counter's step at its first minute."""
    r.begin()
    event(r, "rules:loc=5/heats=1", "Slopestyle at R&B", {"rail": 99990, "air": 599500}, 2, 200)


def free(r):
    """A Free Ride of two on the backcountry: two steps at once, one after the other on the screen."""
    r.begin()
    event(r, "rules:loc=14/event=freeride", "Free Ride at Happiness", {"rail": 99990, "air": 599500}, 2, 200)


def nearly(r, c):
    """C's career one short: 49 collectibles and 9 Big Challenges, none of them where the ride starts."""
    data, totals = r.new_career()
    data = S.craft(data, "peaks", totals, c.character)
    x = CR.parse(data)
    rec, b = bytearray(x["records"]), c.character * CR.RECORD
    left = 49
    for loc in range(5, 14):
        n = min(max(totals["collectibles"][loc], 0), left)
        struct.pack_into("<bxxxQ", rec, b + 4 + 12 * loc, n, (1 << n) - 1)
        left -= n
    for m in range(40, 49):
        w = struct.unpack_from("<I", rec, b + 0x118 + 4 * m)[0]
        struct.pack_into("<I", rec, b + 0x118 + 4 * m, (w & ~1) | 8)
    p = r.out / f"nearly_{c.name}.ssx3car"
    p.write_bytes(CR.build(CR.share(bytes(rec), c.character), data[CR.HEADER + CR.CAREER:]))
    r.hub_cmd(f"ctm-career {c.name} {p}")
    r.note(f"  {c.name}'s career starts with {49 - left} collectibles and 9 Big Challenges (a test's)")


def coop(r):
    """Co-op Conquer the Mountain: the 50th collectible and the 10th Big Challenge, told where they happen; then the
    first game, its server and the hub killed before the next commit."""
    r.begin()
    for c in (r.a1, r.b1):
        nearly(r, c)
    since = {c.name: c.log.mark() for c in (r.a1, r.b1)}
    S.ride_together(r)
    got = watch(r, r.a1, since[r.a1.name], 240, 1, "coop")
    watch(r, r.b1, since[r.b1.name], 5, 1, "coop")
    time.sleep(3)                               # (read on both screens: one cut short comes again while loading)
    offer, passed = {"SSX3_CTM_COOP_OFFER": "0:900:1"}, {"SSX3_CTM_COOP_PASS_TEST": "1500"}
    r.server_env(**{f"world__{k}": v for k, v in {**offer, **passed}.items()})
    for c in (r.a1, r.b1):
        c.send(*[f"env {k}={v}" for k, v in {**offer, **passed}.items()])
    since = {c.name: c.log.mark() for c in (r.a1, r.b1)}
    seg = S.go(r, r.a1, 0)                      # (Snow Jam's mountain has the challenges)
    r.need("a part with Big Challenges", seg)
    log = r.server_log()
    if r.until(lambda: log.find(r"offered to rider 0 at tick"), 60):
        time.sleep(0.4)
        r.a1.send("press cross")
    got += watch(r, r.a1, since[r.a1.name], 90, 1, "coop")
    got_b = watch(r, r.b1, since[r.b1.name], 5, 1, "coop")
    r.step("told in the ride, to both riders", {"pocketful-of-snow", "dare-accepted"} <= set(got)
           and "dare-accepted" in got_b, ", ".join(got))
    stored = [m.group(0) for m in r.hublog.all(r"co-op commit \d+ \((interim|segment)\) stored")]
    os.kill(seg["pid"], signal.SIGKILL)
    r.note(f"  the race server (pid {seg['pid']}) killed; commits stored before: {len(stored)}")
    quit_at_once(r, "a career's world", got)


S.SCENARIOS.clear()
S.SCENARIOS.update({f.__name__: f for f in (race, whole, trick, free, coop)})
if __name__ == "__main__":
    sys.exit(S.main())
