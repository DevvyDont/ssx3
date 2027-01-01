"""XP, levels, unlocks and profiles."""
import http.server
import json
import os
import queue
import shutil
import sys
import tempfile
import threading
import time
import types
import urllib.error
import urllib.parse
import urllib.request

from .. import (
    accounts, core, fixture, http_server, internal_api, levels, profiles, races, ranked_rating, records, signin)


def xp_self_test():
    """Round R1 (RANKED.md section 8's R1 row): rider levels and profiles on a temporary file. Each XP reason from
    made-up server logs (the riding line of pc/net; rank-up once per board a day, Free Ride's daily cap, the 10:00
    UTC day), the anti-AFK cases as the hub sees them (idle and the bot's ms not counted, a held tuck's ms all ride,
    AUTO at the end nothing, a rider back from AUTO, a host-ended match, solo, a test race), race.results' level and
    own XP; the levels' curve and unlocks; the backfill on a schema-2 file (test races out, discovery from races, no
    rank-up; idempotent) and --xp-rebuild; the profile API (shapes, hidden fields null, no XP numbers and no account
    id for others, everyone hidden before the prefs import, a fixture web.db's private rider hidden from the first
    start, the import's merge: any hide wins), the prefs' writes and the internal mirror; deletion and export."""
    import io
    import sqlite3
    import types
    core.S = core.State()
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.test_force_event = None, "", "", False, None
    rate, core.ARGS.rate = core.ARGS.rate, (1000.0, 1000.0)
    crash, core.ARGS.crash_dir = core.ARGS.crash_dir, ""
    tmp = tempfile.mkdtemp(prefix="ssx3_xp_test_")
    out, real, real_time = io.StringIO(), sys.stdout, time.time
    clock = [float(fixture.FIXTURE_T0)]         # 12:00 UTC: an XP day began at 10:00
    fails = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = []
    for i, name in enumerate(["Rider_A", "Rider_B", "Rider_C", "Rider_D", "Rider_E"]):
        a = accounts.Account(9200001 + i, name, "email")
        a.name_set, a.created = True, clock[0]
        core.S.accounts[a.id] = a
        accs.append(a)
    A, B, C, D, E = accs
    lobby = types.SimpleNamespace(code="R1TEST", host=A, settings={"empty_slots": 0})
    build = "[build] ALPHA 0.9.0 (0123abcd), build id 0.9.0-alpha+0123abcd\n"

    def cross(slot, tick, bot=False):
        return (f"[net] server: slot {slot} crossed the finish line at race tick {tick} "
                f"(the {'bot' if bot else 'player'} driving; the bot drove {900 if bot else 0} ticks)\n")

    def riding(heat, rows, why="the race's end"):
        return (f"[net] server: heat {heat} riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick "
                f"9000, {why}: " + "; ".join(f"{s}: {r}, {b}, {i}, {e}" for s, r, b, i, e in rows) + "\n")

    def standings(rows):
        return ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{s}: place {p}, score {v}{'' if fin else ' (did not finish)'}" for s, p, v, fin in rows) + "\n"
            + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s, *_ in rows) + "\n")

    def race(humans, loc, text, rules=None, mode=0, minutes=5, ended=False):
        track = {"pack": -1, "location": loc, "engine": "", "title": f"loc {loc}", "mode": mode}
        r = races.Race(humans, track, lobby, rules)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write(build + text)
        r.proc, r.ended = None, ended
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        clock[0] += minutes * 60
        r.record_heats()
        r.finish()
        clock[0] += 60
        got = {}
        for a in humans:
            while not a.events.empty():
                kind, data = a.events.get()
                if kind == "race.results":
                    got[a.id] = data["results"]
            a.race = a.events = None
        return r, got

    def lines(r, acc):
        with records.RECORDS.mu:
            return {(e[0], e[1]): e[2] for e in records.RECORDS.db.execute(
                "SELECT reason, heat, xp FROM xp_events WHERE run_key = ? AND account_id = ?", (r.run_key, acc.id))}

    def total(acc):
        with records.RECORDS.mu:
            return levels.xp_total(records.RECORDS.db, acc.id)

    def extra(row):                             # (round ACHUB: the achievements' line of a results' row)
        return sum(x["xp"] for x in row["xp"]["lines"] if x["why"] == "achievement")

    def ai_rows(first, start):
        return [(s, s + 1, start + 100 * s, 1) for s in range(first, 6)]

    sys.stdout = out
    time.time = lambda: clock[0]
    try:
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        with records.RECORDS.mu:
            ver = records.RECORDS.db.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()[0]
            season = records.RECORDS.db.execute("SELECT id, ended_at FROM seasons").fetchall()
            done = records.RECORDS.db.execute("SELECT 1 FROM meta WHERE key = 'xp_backfill'").fetchone()
        check("schema 5 (round ACHUB), the open season, a new file's backfill marked done", ver == "5"
              and done is not None and [tuple(s) for s in season] == [("alpha", None)])
        check("curve: 400, 500, ... at most 2,500",
              [levels.level_req(k) for k in (1, 2, 21, 22, 40)] == [400, 500, 2400,
                                                                                                 2500, 2500]
              and levels.level_of(0) == (1, 0, 400) and levels.level_of(399)[0] == 1
              and levels.level_of(400) == (2, 0, 500)
              and levels.level_of(900)[0] == 3)
        ten = fixture.FIXTURE_T0 - fixture.FIXTURE_T0 % 86400 + 10 * 3600
        check("the day turns at 10:00 UTC",
              levels.xp_day(ten - 1) + 1 == levels.xp_day(ten) == levels.xp_day(ten + 86399))
        # 1. a race of 2 humans and 4 AI on Snow Jam: A first (beat B, win), B second; A rode 3 min, B 2 min of
        # its 3 (1 min idle: no XP for it); every line paid once
        r1, res = race([A, B], 0, cross(0, 7000) + cross(1, 7100) + riding(1, [(0, 180000, 0, 0, 0),
                                                                           (1, 120000, 0, 60000, 0)])
                       + standings([(0, 1, 7000, 1), (1, 2, 7100, 1)] + ai_rows(2, 7200)))
        m2 = 1.1
        la, lb = lines(r1, A), lines(r1, B)
        want_a = {("ride", 1): levels.xp_round(60 * m2), ("finish", 1): levels.xp_round(18 * m2),
                  ("beat", 1): levels.xp_round(9 * m2),
                  ("win", 1): levels.xp_round(15 * m2), ("match", None): 55, ("day_first", None): 100,
                  ("day_win", None): 150, ("discovery", None): 100}
        check("xp: a race's lines (ride, finish, beat, win, match, the day's first and win, discovery)", la == want_a)
        check("xp: idle ms not paid; no beat or win for the second", lb == {
            ("ride", 1): levels.xp_round(40 * m2), ("finish", 1): levels.xp_round(12 * m2), ("match", None): 55,
            ("day_first", None): 100, ("discovery", None): 100})
        with records.RECORDS.mu:
            rr = records.RECORDS.db.execute(
                "SELECT ride_ms, bot_ms, idle_ms, left_match FROM race_riders WHERE run_key = ? "
                "AND slot = 1", (r1.run_key,)).fetchone()
            rh = records.RECORDS.db.execute("SELECT ride_ms, idle_ms FROM race_heats WHERE run_key = ? AND slot = 1",
                                            (r1.run_key,)).fetchone()
            ai = records.RECORDS.db.execute("SELECT COUNT(*) FROM race_riders WHERE run_key = ? AND account_id IS NULL AND "
                                            "ride_ms IS NULL", (r1.run_key,)).fetchone()[0]
        check("riding: race_riders' and race_heats' ms, left_match 0, nothing for AI",
              tuple(rr) == (120000, 0, 60000, 0) and tuple(rh) == (120000, 60000) and ai == 4)
        own = next((x for x in res.get(A.id, {}).get("riders", []) if x.get("id") == A.id), {})
        other = next((x for x in res.get(A.id, {}).get("riders", []) if x.get("id") == B.id), {})
        bself = next((x for x in res.get(B.id, {}).get("riders", []) if x.get("id") == B.id), {})
        check("race.results: own xp on own row only, level on each human's",
              own.get("xp", {}).get("gained") == sum(want_a.values()) + extra(own) and "xp" not in other
              and other.get("level") == levels.level_of(total(B))[0]
              and own.get("level") == levels.level_of(total(A))[0]
              and bself.get("xp", {}).get("gained") == sum(lb.values()) + extra(bself) and extra(own) >= extra(bself) > 0
              and own["xp"]["level_up"] is True and own["xp"]["level"] == levels.level_of(total(A))[0]
              and {"kind": "title", "id": "fresh-tracks", "name": "Fresh Tracks"} in own["xp"]["unlocked"]
              and "xp" not in json.dumps(r1.results))
        check("race.results: the API's copy as the push", r1.results_for(A) == res.get(A.id))
        # 2. the same day again: the day's bonuses and discovery once; B faster (#1: rank-up); B faster still the
        # same day (no second rank-up); the next day C passes A (rank-up), and B's new best is a rank-up again only
        # if the place lifts
        r2, _ = race([A, B], 0, cross(0, 7300) + cross(1, 6900) + riding(1, [(0, 180000, 0, 0, 0),
                                                                           (1, 180000, 0, 0, 0)])
                     + standings([(1, 1, 6900, 1), (0, 2, 7300, 1)] + ai_rows(2, 7400)))
        la, lb = lines(r2, A), lines(r2, B)
        check("xp: the day's bonuses and discovery once; B's win", ("day_first", None) not in la
              and ("discovery", None) not in la and ("day_win", None) in lb and ("day_first", None) not in lb)
        check("xp: rank-up (B #2 -> #1)", lb.get(("rank_up", None)) == 50 and ("rank_up", None) not in la)
        rcd, _ = race([C, D], 0, cross(0, 7500) + cross(1, 7600) + standings([(0, 1, 7500, 1), (1, 2, 7600, 1)]
                                                                            + ai_rows(2, 7700)))
        check("xp: no rank-up for a first run on a board (no best before)", ("rank_up", None) not in lines(rcd, C)
              and ("rank_up", None) not in lines(rcd, D))

        def solo(acc, ticks):
            return race([acc], 0, cross(0, ticks) + standings([(0, 1, ticks, 1)] + ai_rows(1, 8000)))[0]
        d1, d2 = solo(D, 7300), solo(D, 6950)       # D #4 -> #3 (past C), then #3 -> #2 (past A) the same day
        check("xp: rank-up once per board a day", lines(d1, D).get(("rank_up", None)) == 50
              and ("rank_up", None) not in lines(d2, D))
        clock[0] += 86400
        d3, d4 = solo(D, 6800), solo(D, 6790)       # the next day: #2 -> #1, then a new best still #1
        check("xp: the next day a rank-up again; solo: half lines, no day or beat bonuses",
              lines(d3, D) == {("rank_up", None): 50, ("ride", 1): levels.xp_round(20 * 4.5 * 0.5),
                               ("finish", 1): levels.xp_round(20 * 4.5 * 0.3 * 0.5), ("match", None): 25})
        check("xp: a new best that keeps the place: no rank-up", ("rank_up", None) not in lines(d4, D))
        # 3. Free Ride with another human: 10 a minute, 30 minutes a day; alone nothing
        fr = "[race] race 1 free ride: the timer at race tick 36000; riders 2; finished 1 1\n"
        f1, _ = race([A, B], 14, fr + riding(1, [(0, 20 * 60000, 0, 0, 0), (1, 20 * 60000, 0, 0, 0)],
                                             "the free ride's end"), mode=4, minutes=21)
        f2, _ = race([A, B], 14, fr + riding(1, [(0, 20 * 60000, 0, 0, 0), (1, 5 * 60000, 0, 15 * 60000, 0)],
                                             "the free ride's end"), mode=4, minutes=21)
        f3, _ = race([A, B], 14, fr + riding(1, [(0, 20 * 60000, 0, 0, 0), (1, 20 * 60000, 0, 0, 0)],
                                             "the free ride's end"), mode=4, minutes=21)
        f4, _ = race([D], 14, fr.replace("riders 2; finished 1 1", "riders 1; finished 1") + riding(
            1, [(0, 20 * 60000, 0, 0, 0)], "the free ride's end"), mode=4, minutes=21)
        check("xp: Free Ride 10 a minute, capped at 30 minutes a day, alone nothing",
              lines(f1, A) == {("freeride", None): 200} and lines(f2, A) == {("freeride", None): 100}
              and lines(f3, A) == {} and lines(f2, B) == {("freeride", None): 50}
              and lines(f3, B) == {("freeride", None): 50} and lines(f4, D) == {})
        # 4. anti-AFK as the hub sees the riding line: the bot's and idle ms not paid; a held tuck all ride ms (the
        # server's rule: it moves); AUTO at the end nothing; back from AUTO: heat 1's minutes, no finish line there
        tuck, _ = race([D, E], 0, cross(0, 7000) + cross(1, 7100, bot=True)
                       + riding(1, [(0, 240000, 0, 0, 0), (1, 60000, 180000, 0, 1)])
                       + standings([(0, 1, 7000, 1), (1, 2, 7100, 1)] + ai_rows(2, 7300)))
        check("anti-AFK: a held tuck's 4 minutes paid; AUTO at the end: nothing", lines(tuck, D).get(("ride", 1))
              == levels.xp_round(80 * 1.1) and lines(tuck, E) == {})
        # round DR1: the race ended without E's rider, its player gone: an estimated time in the standings, no crossing:
        # AUTO in the results and the heat, no board run, no XP, last in the rating; D's lines as in any race
        def outs(slot, tick):
            return (f"[net] server: slot {slot} is out at race tick {tick}: its player is gone, the event ended "
                    "without its rider (the bot drove 900 ticks)\n")
        gone, res = race([D, E], 0, cross(0, 7000) + outs(1, 7001)
                         + riding(1, [(0, 240000, 0, 0, 0), (1, 60000, 180000, 0, 1)])
                         + standings([(0, 1, 7000, 1), (1, 2, 7400, 1)] + ai_rows(2, 7500)))
        with records.RECORDS.mu:
            gr = [tuple(x) for x in records.RECORDS.db.execute(
                "SELECT slot, auto, left_match FROM race_riders WHERE run_key "
                "= ? AND slot < 2 ORDER BY slot", (gone.run_key,))]
            gh = [tuple(x) for x in records.RECORDS.db.execute(
                "SELECT slot, auto FROM race_heats WHERE run_key = ? AND slot "
                "< 2 ORDER BY slot", (gone.run_key,))]
            gn = [x[0] for x in records.RECORDS.db.execute("SELECT account_id FROM runs WHERE run_key = ?",
                                                           (gone.run_key,))]
            gq = ranked_rating.ranked_order("",
                                            records.RECORDS.db.execute("SELECT * FROM race_riders WHERE run_key = ?",
                                                                       (gone.run_key,)).fetchall())
        check("round DR1: a rider out with its player gone: AUTO, no run, no XP, rated last as a leaver",
              gr == [(0, 0, 0), (1, 1, 1)] and gh == [(0, 0), (1, 1)] and gn == [D.id] and lines(gone, E) == {}
              and lines(gone, D).get(("finish", 1), 0) > 0 and [x[3] for x in gq] == ["finished", "left"]
              and [x["auto"] for x in res[D.id]["riders"][:2]] == [False, True])
        twice, _ = race([D, E], 0, cross(0, 7000) + outs(1, 7001)
                        + "[match] heat 1 of 2 over at race tick 7434: 0: place 1, time 7000, dnf 0; 1: place 2, time "
                          "7400, dnf 0\n" + riding(1, [(0, 90000, 0, 0, 0), (1, 1000, 89000, 0, 1)], "the heat's end")
                        + cross(0, 14300) + cross(1, 14400)
                        + "[match] heat 2 of 2 over at race tick 14834: 0: place 1, time 6900, dnf 0; 1: place 2, time "
                          "7000, dnf 0\n" + riding(2, [(0, 90000, 0, 0, 0), (1, 90000, 0, 0, 0)])
                        + standings([(0, 1, 12, 1), (1, 2, 10, 1)] + ai_rows(2, 7500)), rules={"heats": 2})
        check("round DR1: out in heat 1, back in heat 2: heat 1 the bot's, heat 2 and the result the player's",
              [h[1][1]["auto"] for h in twice.heat_results(twice.log_text())] == [1, 0]
              and next(x for x in twice.results["riders"] if x["slot"] == 1)["auto"] is False)
        # round DR2: the finish clock ran out on E, stuck: a DNF behind everyone, no run or finish XP, rated a DNF; D as
        # in any race. On the bot at the time: AUTO too
        def late(slot, tick, bot=False):
            return (f"[net] server: slot {slot} ran out of time at race tick {tick} (the {'bot' if bot else 'player'} "
                    f"driving; the bot drove {900 if bot else 0} ticks); did not finish\n")

        def home(slot, tick, kind, value):
            return cross(slot, tick).rstrip("\n") + f"; {kind} {value}\n"

        def kept(r):
            """RACE's records: ({slot: (place, finished, dnf, auto)}, [(account, heat, value)] on the board, the rated
            order's words or None)."""
            with records.RECORDS.mu:
                q = records.RECORDS.db.execute
                rs = q("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (r.run_key,)).fetchall()
                hs = q("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (r.run_key,)).fetchall()
                row = q("SELECT * FROM races WHERE run_key = ?", (r.run_key,)).fetchone()
                runs = [tuple(x) for x in q("SELECT account_id, heat, value FROM runs WHERE run_key = ? ORDER BY heat, "
                                            "account_id", (r.run_key,))]
            return ({x["slot"]: (x["place"], x["finished"], x["dnf"], x["auto"]) for x in rs}, runs,
                    [(h, [(o[1], o[2], o[3]) for o in order]) for h,
                     order in ranked_rating.ranked_results(row, rs, hs)])
        for bot in (False, True):
            dnf, res = race([D, E], 0, home(0, 7180, "time", 7000) + late(1, 12430, bot)
                            + riding(1, [(0, 117000, 0, 0, 0), (1, 90000, 15000 if bot else 0, 90000, int(bot))])
                            + standings([(0, 1, 7000, 1), (1, 6, 360000, 0)]
                                        + [(s, s, 7400 + s, 1) for s in range(2, 6)]))
            rs, runs, order = kept(dnf)
            check(f"round DR2: the finish clock ran out: a DNF, no run or finish XP, rated last (bot {bot})",
                  (rs[0], rs[1]) == ((1, 1, 0, 0), (6, 0, 1, int(bot))) and runs == [(D.id, 1, 7000 * 1000 // 60)]
                  and order == [(0, [(0, 1, "finished"), (1, 2, "left" if bot else "dnf")])]
                  and ("finish", 1) not in lines(dnf, E) and (("ride", 1) in lines(dnf, E)) == (not bot)
                  and ("win", 1) in lines(dnf, D) and "cut" not in dnf.results)
        # the server stopped with no standings: D and C home (a computer between them), E out: the two keep their
        # results; E is in race.results alone. Its riding time ends at the finish, not at the stop
        cut, res = race([D, E, C], 0, home(0, 7180, "time", 7000)
                        + "[net] server: computer 4 crossed the finish line at race tick 7300; time 7120\n"
                        + home(2, 7780, "time", 7600), minutes=20)
        rs, runs, order = kept(cut)
        rows = {x["slot"]: x for x in res[D.id]["riders"]}
        check("round DR2: stopped with riders home: their places, times, runs, XP and rating; nothing for the one out",
              cut.results["outcome"] == "finished" and cut.results["cut"] == "limit"
              and rs == {0: (1, 1, 0, 0), 2: (3, 1, 0, 0), 4: (2, 1, 0, 0)} and len(rows) == 6
              and [rows[s]["place"] for s in (0, 4, 2)] == [1, 2, 3] and not rows[1]["finished"]
              and rows[2]["time_ms"] == 7600 * 1000 // 60
              and runs == [(C.id, 1, 7600 * 1000 // 60), (D.id, 1, 7000 * 1000 // 60)]
              and order == [(0, [(0, 1, "finished"), (2, 2, "finished")])] and lines(cut, E) == {}
              and lines(cut, D).get(("ride", 1)) == levels.xp_round(20 * 7180 / 3600 * 1.2)
              and ("win", 1) in lines(cut, D))
        away, _ = race([D, E], 0, "[net] server: slot 1: no player at the go, a no-show\n"
                       + home(0, 7180, "time", 7000), minutes=20)
        check("round DR2: stopped with a no-show: it stays one, and is no rider for the XP",
              away.no_shows == {1} and kept(away)[0] == {0: (1, 1, 0, 0), 1: (2, 0, 1, 1)} and lines(away, E) == {}
              and lines(away, D).get(("ride", 1)) == levels.xp_round(20 * 7180 / 3600 * levels.XP_TABLE["solo"]))
        one, _ = race([D, E], 0, home(0, 7180, "time", 7000), minutes=20)
        rs, runs, order = kept(one)
        check("round DR2: one rider home: its run and finish XP, no win over the one out, nothing to rate",
              list(rs) == [0] and len(runs) == 1 and order == [] and ("finish", 1) in lines(one, D)
              and ("win", 1) not in lines(one, D) and ("day_win", None) not in lines(one, D))
        bots, _ = race([D, E], 0, cross(0, 7180, bot=True).rstrip("\n") + "; time 7000\n")
        old, _ = race([D, E], 0, cross(0, 7180))
        none, _ = race([D, E], 0, "[race] load: location 0\n")
        check("round DR2: the bot alone home, an older server's lines, nobody home: failed as before",
              [x.results["outcome"] for x in (bots, old, none)] == ["failed"] * 3 and kept(bots)[:2] == ({}, [])
              and kept(old)[:2] == ({}, []) and lines(bots, D) == {})
        # ... in heat 2 of 3: heat 1 whole, the standings its line so far, D's finish of heat 2 on the board
        heat1 = (home(0, 7180, "time", 7000) + home(1, 7580, "time", 7400)
                 + "[match] heat 1 of 3 over at race tick 7614: "
                 + "; ".join(f"{s}: place {s + 1}, time {v}, dnf 0" for s, v in enumerate(
                     (7000, 7400, 7500, 7600, 7700, 7800))) + "\n"
                 + "[race] race 1 match so far: heats 3, played 1, scoring points, contact 1, ended not yet"
                 + "".join(f"; {s}: place {s + 1}, total {12 - 2 * s}, finished 1, heats {s + 1}/{7000 + 100 * s}/0"
                           for s in range(6)) + "\n"
                 + riding(1, [(0, 119000, 0, 0, 0), (1, 126000, 0, 0, 0)], "the next heat began"))
        two, _ = race([D, E], 0, heat1 + home(0, 14794, "time", 6990), rules={"heats": 3}, minutes=20)
        rs, runs, order = kept(two)
        check("round DR2: stopped in heat 2: heat 1's results and rating, heat 2's run of the one home",
              two.results["match"]["played"] == 1 and [rs[s][0] for s in range(6)] == [1, 2, 3, 4, 5, 6]
              and runs == [(D.id, 1, 116666), (E.id, 1, 123333), (D.id, 2, 116500)]
              and order == [(1, [(0, 1, "finished"), (1, 2, "finished")])] and ("finish", 2) in lines(two, D)
              and ("finish", 2) not in lines(two, E))
        # ... in a Jam: the points of the one home; how the other would have done is not known
        pts, _ = race([D, E], 8, home(0, 3780, "score", 52000), rules={"format": "jam"}, mode=2)
        rs, runs, order = kept(pts)
        check("round DR2: a Jam stopped: the points of the rider home, no win",
              rs == {0: (1, 1, 0, 0)} and runs == [(D.id, 1, 52000)] and order == []
              and pts.results["riders"][0]["score"] == 52000 and ("win", 1) not in lines(pts, D))
        # round R2 (Q-R16): a rider with no input at all rides Snow Jam to the finish (R1's measurement, RANKED.md
        # 12.2); pc/net's line now counts a neutral pad as idle at any speed: no minutes for it; a held tuck all
        still, _ = race([D, E], 0, cross(0, 14288) + cross(1, 13355)
                        + riding(1, [(0, 0, 0, 238133, 0), (1, 222583, 0, 0, 0)])
                        + standings([(0, 2, 14288, 1), (1, 1, 13355, 1)] + ai_rows(2, 14500)))
        check("anti-AFK (Q-R16): no input to the finish: no minutes for the idle stretch; a held tuck's all paid",
              lines(still, D).get(("ride", 1), 0) == 0 and lines(still, E).get(("ride", 1), 0) > 0)
        jam = (cross(0, 1200) + cross(1, 1300, bot=True)
               + "[match] heat 1 of 2 over at race tick 1434: 0: place 1, score 30000, dnf 0; 1: place 2, score 20000, "
                 "dnf 0\n" + riding(1, [(0, 120000, 0, 0, 0), (1, 60000, 30000, 0, 1)], "the heat's end")
               + cross(0, 3000) + cross(1, 3100)
               + "[match] heat 2 of 2 over at race tick 3434: 0: place 2, score 35000, dnf 0; 1: place 1, score 90000, "
                 "dnf 0\n" + riding(2, [(0, 120000, 0, 0, 0), (1, 120000, 0, 0, 0)])
               + "[race] race 1 format jam: event bigair, location 8, outcome win, winner 1; 0: score 65000, dnf 0, "
                 "auto 0, bot_ticks 0, spells 0, place 2, checkpoints 0, clock_ext 0; 1: score 110000, dnf 0, auto 0, "
                 "bot_ticks 900, spells 1, place 1, checkpoints 0, clock_ext 0\n")
        rj, _ = race([D, E], 8, jam + standings([(1, 1, 110000, 1), (0, 2, 65000, 1)]),
                     rules={"format": "jam", "heats": 2}, mode=2, minutes=6)
        le = lines(rj, E)
        check("anti-AFK: back from AUTO: heat 1's minutes, no finish there; heat 2 in full; the match",
              le.get(("ride", 1)) == levels.xp_round(20 * 1.1) and ("finish", 1) not in le and ("finish", 2) in le
              and ("win", 2) in le and le.get(("match", None)) == 55)
        rend, _ = race([D, E], 0, riding(1, [(0, 90000, 0, 0, 0), (1, 90000, 0, 0, 0)], "the host's end")
                     + standings([(0, 1, 0, 0), (1, 2, 0, 0)] + [(s, s + 1, 0, 0) for s in range(2, 6)]),
                     ended=True)
        check("a match the host ended: its minutes, no finish, beat, win or match lines",
              set(lines(rend, D)) == {("ride", 1)} and lines(rend, D)[("ride", 1)] == levels.xp_round(30 * 1.1))
        # 5. the rules on their own: a test race, a rated match paid as any (round UR: v2's ranked x1.25 dropped),
        # nothing for a crashed race
        base = {"run_key": "k", "outcome": "finished", "board_why": "", "humans": 2, "ranked": None, "event": "race",
                "started_at": 1000.0, "ended_at": 1330.0, "board": "race-ara1"}
        rws = [{"slot": 0, "account_id": 1, "auto": 0, "left_match": None, "finished": 1, "place": 1, "ride_ms": None},
               {"slot": 1, "account_id": 2, "auto": 0, "left_match": None, "finished": 1, "place": 2, "ride_ms": None}]
        plain = sum(e["xp"] for e in levels.xp_race(base, rws, [], {}) if e["account_id"] == 1
                    and e["reason"] == "ride")
        ranked = sum(e["xp"] for e in levels.xp_race(dict(base, ranked="race"), rws, [], {}) if e["account_id"] == 1
                     and e["reason"] == "ride")
        check("rules: a test race nothing, a crashed race nothing, a rated match x1, 5 min less 30 s of loading",
              levels.xp_race(dict(base, board_why="a test race (--test-force-event)"), rws, [], {}) == []
              and levels.xp_race(dict(base, outcome="crashed"), rws, [], {}) == []
              and plain == levels.xp_round(20 * 5 * 1.1) and ranked == plain)
        # 6. --xp-rebuild: the same events again from the tables (live rank-ups, voids applied)
        with records.RECORDS.mu:
            before = records.RECORDS.db.execute("SELECT account_id, run_key, heat, reason, xp FROM xp_events ORDER BY "
                                                "account_id, run_key, heat, reason").fetchall()
        sys.stdout = io.StringIO()
        levels.xp_rebuild(records.RECORDS, dry_run=True)
        dry = sys.stdout.getvalue()
        levels.xp_rebuild(records.RECORDS)
        sys.stdout = out
        with records.RECORDS.mu:
            after = records.RECORDS.db.execute("SELECT account_id, run_key, heat, reason, xp FROM xp_events ORDER BY "
                                               "account_id, run_key, heat, reason").fetchall()
        check("--xp-rebuild: the live events again (dry run: unchanged, printed)", [tuple(x) for x in before]
              == [tuple(x) for x in after] and "0 account(s) changed (dry run" in dry)
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute("INSERT INTO voids VALUES (?, ?, 'xp', ?, 'test', 'a test', NULL)",
                                       (r1.run_key, B.id, clock[0]))
        sys.stdout = io.StringIO()
        levels.xp_rebuild(records.RECORDS)
        sys.stdout = out
        check("--xp-rebuild: a voided rider's race out", lines(r1, B) == {} and lines(r1, A) == want_a)
        # 7. the profile: everyone hidden to others before the prefs import; the rider sees their own
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        tok_a, tok_b = signin.issue(A, None)["access"], signin.issue(B, None)["access"]

        def call(path, token="", method="GET", body=None, etag=""):
            h = {"Authorization": "Bearer " + token} if token else {}
            if etag:
                h["If-None-Match"] = etag
            data = None if body is None else json.dumps(body).encode()
            if data is not None:
                h["Content-Type"] = "application/json"
            req = urllib.request.Request(f"http://127.0.0.1:{port}{path}", data=data, headers=h, method=method)
            try:
                with urllib.request.urlopen(req, timeout=5) as resp:
                    raw, st, hd = resp.read(), resp.status, resp.headers
            except urllib.error.HTTPError as e:
                raw, st, hd = e.read(), e.code, e.headers
            return st, (json.loads(raw) if raw else None), hd, raw.decode(errors="replace")

        def no_ids(raw):
            return all(str(a.id) not in raw for a in accs) and "account_id" not in raw

        st, d, hd, raw = call("/v1/riders/rider_a/profile")
        check("profile: public, case-blind; everyone hidden before the import (every hidden field null)",
              st == 200 and d["rider"]["name"] == "Rider_A" and d["rider"]["hidden"] is True
              and d["totals"] is None and d["courses"] is None and d["recent"] is None
              and hd.get("Cache-Control") == "public, max-age=60" and no_ids(raw))
        check("profile: another rider's level only (no XP numbers), no private part",
              d["level"] == {"level": levels.level_of(total(A))[0]} and "private" not in d and '"xp"' not in raw
              and "into_level" not in raw)
        check("profile: the records and the ranks (round UR: no level gate, never locked)",
              d["records"]["total"] >= 1 and d["records"]["top"][0]["board"] == "race-ara1"
              and d["ranked"]["season"]["id"] == "alpha"
              and d["ranked"]["race"]["state"] in ("unranked", "placement", "ranked")
              and set(d["ranked"]) == {"season", "seasons", "race", "freestyle"})
        st2, _, _, _ = call("/v1/riders/rider_a/profile", etag=hd.get("ETag", ""))
        check("profile: the ETag (304)", st2 == 304)
        st, d, hd, raw = call("/v1/riders/Rider_A/profile", tok_b)
        check("profile: signed in as another: hidden, `you` false, private no-store", st == 200
              and d["rider"]["you"] is False and d["totals"] is None and hd.get("Cache-Control") == "private, no-store"
              and no_ids(raw))
        st, d, hd, raw = call("/v1/me/profile", tok_a)
        check("profile: /v1/me/profile: every stat, the level's numbers, the XP lines, owned unlocks, prefs",
              st == 200 and d["rider"]["you"] is True and d["rider"]["hidden"] is False
              and d["totals"]["races"] >= 5 and d["level"]["xp"] == total(A)
              and d["level"]["next_unlock"]["level"] > d["level"]["level"] and d["private"]["xp_lines"]
              and "fresh-tracks" in d["private"]["owned"]["titles"] and d["private"]["prefs"]["hidden"] is False
              and d["recent"][0]["xp"] >= 0 and d["courses"][0]["races"] >= 1 and no_ids(raw))
        check("profile: errors (unknown rider, season; signed out; a write)", call("/v1/riders/nobody/profile")[0]
              == 404 and call("/v1/riders/Rider_A/profile?season=nope")[0] == 404
              and call("/v1/me/profile")[0] == 401 and call("/v1/riders/Rider_A/profile", method="POST",
                                                            body={})[0] == 405)
        # 8. the prefs' import: web.db's private rider (B) hidden from the first start, any hide wins (C hid in game)
        core.S.prefs_imported_at = 0.0
        st, d, _, _ = call("/v1/me/profile/prefs", tok_a, "PUT", {"title": "fresh-tracks", "banner": 3})
        check("prefs: PUT an owned title and banner", st == 200 and d["prefs"]["title"] == "fresh-tracks"
              and d["prefs"]["banner"] == 3)
        check("prefs: refused: a title not earned, a bad type, an unknown field, another's run",
              call("/v1/me/profile/prefs", tok_a, "PUT", {"title": "summit"})[0] == 400
              and call("/v1/me/profile/prefs", tok_a, "PUT", {"hidden": 1})[0] == 400
              and call("/v1/me/profile/prefs", tok_a, "PUT", {"colour": 1})[0] == 400
              and call("/v1/me/profile/prefs", tok_a, "PUT", {"featured_run": 999999})[0] == 400)
        C.prefs = dict(profiles.prefs_of(C), hidden=True)
        web = os.path.join(tmp, "web.db")
        wdb = sqlite3.connect(web)
        wdb.executescript("CREATE TABLE profile_prefs (account_id INTEGER PRIMARY KEY, races_public INTEGER NOT NULL "
                          "DEFAULT 1, updated_at INTEGER NOT NULL);")
        wdb.executemany("INSERT INTO profile_prefs VALUES (?, ?, 0)", [(B.id, 0), (C.id, 1), (A.id, 1)])
        wdb.commit()
        wdb.close()
        check("prefs: before the import, every profile hidden to others",
              all(profiles.profile_hidden(a, None) and profiles.profile_hidden(a, E.id) for a in accs if a is not E)
              and not profiles.profile_hidden(A, A.id))
        profiles.import_profile_prefs(web)
        check("prefs: the import (any hide wins): B private on the website, C hid in the game, A public",
              profiles.profile_hidden(B, None) and profiles.profile_hidden(C, None)
              and not profiles.profile_hidden(A, None)
              and core.S.prefs_imported_at > 0)
        st, d, _, raw = call("/v1/riders/Rider_A/profile")
        check("profile: public after the import: totals, courses, recent; still no XP numbers or ids", st == 200
              and d["rider"]["hidden"] is False and d["totals"]["races"] >= 5 and d["recent"] and d["courses"]
              and d["rider"]["title"] == {"id": "fresh-tracks", "name": "Fresh Tracks"} and d["rider"]["banner"] == 3
              and '"xp"' not in raw and no_ids(raw))
        st, d, _, _ = call("/v1/riders/Rider_B/profile", tok_a)
        check("profile: B (website private) hidden to A after the import", st == 200 and d["totals"] is None
              and d["rider"]["hidden"] is True)
        st, d, _, _ = call("/v1/me/profile/prefs", tok_b, "PUT", {"hidden": False})
        check("prefs: B shows its stats again in the game", st == 200 and not profiles.profile_hidden(B, None))
        # 9. the internal mirror: GET with ?viewer= (the rider's own: private), PUT the website's /account choice
        got = internal_api.internal_reads(["accounts", str(A.id), "profile"], internal_api.Query(f"viewer={B.id}"),
                                          lambda o: (200, o, {}))
        mine = internal_api.internal_reads(["accounts", str(A.id), "profile"], internal_api.Query(f"viewer={A.id}"),
                                           lambda o: (200, o, {}))
        check("internal: the profile as a viewer sees it; the rider's own with the private part",
              got[1]["rider"]["you"] is False and "private" not in got[1]
              and mine[1]["private"]["prefs"]["banner"] == 3)
        who = {"actor": "test", "reason": "a test", "rid": ""}
        w1 = internal_api.internal_writes("PUT", ["accounts", str(A.id), "profile-prefs"], {"hidden": True}, who,
                                          "/i/v1/x")
        w2 = internal_api.internal_writes("PUT", ["accounts", str(A.id), "profile-prefs"], {"hidden": True}, who,
                                          "/i/v1/x")
        check("internal: PUT profile-prefs (changed, then not)", w1[1]["changed"] is True and w2[1]["changed"] is False
              and profiles.profile_hidden(A, None))
        # 10. the export and a deletion
        exp = internal_api.export_json(A)["export"]
        check("export: the level, every XP event, the unlocks, the prefs", exp["level"]["xp"] == total(A)
              and len(exp["xp_events"]) >= 8 and exp["unlocks"] and exp["prefs"]["hidden"] is True)
        accounts.account_delete(D)
        with records.RECORDS.mu:
            left = sum(records.RECORDS.db.execute(f"SELECT COUNT(*) FROM {t} WHERE account_id = ?",
                                                  (D.id,)).fetchone()[0]
                       for t in ("xp_events", "levels", "unlocks"))
            races_kept = records.RECORDS.db.execute("SELECT COUNT(*) FROM race_riders WHERE account_id = ?",
                                                    (D.id,)).fetchone()[0]
        check("deletion: XP, level and unlocks gone, its races kept", left == 0 and races_kept > 0)
        httpd.shutdown()
        httpd.server_close()
        records.RECORDS.db.close()
        # 11. the backfill on a schema-2 file: test races out, discovery from races, minutes = length less 30 s, no
        # rank-up; idempotent at the next start
        old = os.path.join(tmp, "old.db")
        db = sqlite3.connect(old)
        db.executescript(records.Records.SCHEMA)
        db.execute("INSERT INTO meta VALUES ('schema_version', '2')")
        db.execute("INSERT INTO epochs VALUES ('alpha', 'Alpha', 0, NULL)")
        t0 = fixture.FIXTURE_T0 + 12 * 3600

        def old_race(key, t, humans, board, why="", event="race", outcome="finished"):
            db.execute("INSERT INTO races (run_key, started_at, ended_at, outcome, pack, location, event, humans, ai, "
                       "heats, epoch, board, board_why) VALUES (?, ?, ?, ?, -1, 0, ?, ?, ?, 1, 'alpha', ?, ?)",
                       (key, t, t + 330, outcome, event, len(humans), 6 - len(humans), board, why))
            for s, (aid, place, fin, auto) in enumerate(humans):
                db.execute("INSERT INTO race_riders (run_key, slot, account_id, name_at_time, character, place, "
                           "finished, dnf, auto, time_ms, score) VALUES (?, ?, ?, 'x', 0, ?, ?, ?, ?, 100000, -1)",
                           (key, s, aid, place, fin, int(not fin), auto))
                db.execute("INSERT INTO race_heats VALUES (?, 1, ?, ?, 100000, ?, ?)", (key, s, place, int(not fin),
                                                                                        1 if auto else 0))
        a1, a2 = A.id, B.id
        old_race("b1", t0, [(a1, 1, 1, 0), (a2, 2, 1, 0)], "race-ara1")
        old_race("b2", t0 + 600, [(a1, 2, 1, 0), (a2, 1, 1, 0)], "race-ara1")
        old_race("b3", t0 + 1200, [(a1, 1, 1, 0)], "race-bra2", why="a test race (--test-force-event)")
        old_race("b4", t0 + 1800, [(a1, 1, 1, 0), (a2, 2, 1, 1)], "race-cra3")
        old_race("b5", t0 + 2400, [(D.id, 1, 1, 0), (a1, 2, 1, 0)], "race-dra4")    # (D deleted: nothing for D)
        db.commit()
        db.close()
        records.RECORDS = records.Records(old, "alpha")
        with records.RECORDS.mu:
            ev = records.RECORDS.db.execute("SELECT account_id, run_key, reason, xp, source FROM xp_events ORDER BY "
                                            "id").fetchall()
            lv = {r[0]: r[1] for r in records.RECORDS.db.execute("SELECT account_id, xp FROM levels")}
        one = [e for e in ev if e[0] == a1]
        check("backfill: source backfill, no rank-up, the test race out",
              ev and all(e[4] == "backfill" for e in ev) and not [e for e in ev if e[2] == "rank_up"]
              and not [e for e in ev if e[1] == "b3"])
        check("backfill: discovery from the races (once per board), minutes = the race less 30 s",
              sorted(e[1] for e in one if e[2] == "discovery") == ["b1", "b4", "b5"]
              and [e[3] for e in one if e[1] == "b1" and e[2] == "ride"] == [levels.xp_round(100 * 1.1)])
        check("backfill: AUTO at the finish: nothing for that race", not [e for e in ev if e[0] == a2 and e[1] == "b4"])
        check("backfill: a deleted account nothing, no level", not [e for e in ev if e[0] == D.id] and D.id not in lv)
        check("backfill: levels", lv.get(a1) == sum(e[3] for e in one) and lv.get(a2, 0) > 0)
        n = len(ev)
        records.RECORDS.db.close()
        records.RECORDS = records.Records(old, "alpha")
        with records.RECORDS.mu:
            again = records.RECORDS.db.execute("SELECT COUNT(*) FROM xp_events").fetchone()[0]
        check("backfill: idempotent (the next start adds nothing)", again == n)
        records.RECORDS.db.close()
    except Exception as e:
        import traceback
        fails.append(f"exception: {type(e).__name__}: {e} {traceback.format_exc()[-600:]}")
    finally:
        time.time = real_time
        sys.stdout = real
        core.ARGS.rate, core.ARGS.crash_dir = rate, crash
        records.RECORDS = None
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("xp self-test FAILED:", f)
    print(f"xp self-test: {'OK' if not fails else 'FAILED'} (each XP reason from made-up server logs, anti-AFK, "
          "rank-up and Free Ride's day, race.results, the backfill and --xp-rebuild, the profile API, hidden until "
          "the prefs import, the import's merge, the prefs, the internal mirror, export, deletion)")
    return bool(fails)
