"""Every 2+ human match rated: the ladders, cooldowns and the backfill."""
import json
import os
import queue
import shutil
import sys
import tempfile
import time
import types

from .. import (
    accounts, core, courses, fixture, levels, profiles, races, ranked_queue, ranked_rating, records, server_exe)
from . import helpers


def rated_self_test():  # noqa: C901
    """Round UR (RANKED.md 19): every match of 2 or more humans rated, made-up riders and server logs on temporary
    files. A private lobby's race rated (XP as any match); a heats series rated heat by heat, a rider who joined in heat
    2 rated for heat 2 only; Free Ride, a solo race, a race ended by the host unrated; the gap rule (a 95 % favourite's
    win +5 at most; round RP: +1 at least, the box's lopsided 1v1 of 2026-12-20); round RP2's halves (a place above the
    middle +1 at least, below it -1 at most, the exact middle free; live with 5 humans); the lobby guard (a pair's 6th
    lobby result in a day out for that pair only: alone, and beside a third rider; Quick Match unlimited; the next day
    counts again); a leaver rated last; Quick Match's cooldown from the second leave in 24 h (a lobby's leave none); a
    no-show unrated with no RP lost and a leave toward the cooldown; the ranked queue's search 503 no_ranked without
    --ranked-queue; showoff and trick read as freestyle; the live numbers equal to a replay; the backfill of a file from
    before v3 (once); the schema's migration (heat, the rename; round LM: 0.9.0's trick rows to freestyle)."""
    import io
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.test_force_event,
             core.ARGS.rate, core.ARGS.crash_dir,
             core.ARGS.exe, core.ARGS.runs, getattr(core.ARGS, "ranked_queue", False), dict(server_exe.SERVER_KEYS))
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.test_force_event = None, "", "", False, None
    core.ARGS.rate, core.ARGS.crash_dir, core.ARGS.ranked_queue = (1000.0, 1000.0), "", False
    tmp = tempfile.mkdtemp(prefix="ssx3_rated_test_")
    core.ARGS.runs = os.path.join(tmp, "runs")
    out, real, real_time = io.StringIO(), sys.stdout, time.time
    day0 = (levels.xp_day(fixture.FIXTURE_T0) + 1) * 86400 + levels.XP_DAY_OFFSET + 3600  # an hour into an XP day
    clock = [float(day0)]
    fails = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = []
    for i, name in enumerate(["Rated_A", "Rated_B", "Rated_C", "Rated_D", "Rated_E"]):
        a = accounts.Account(9400001 + i, name, "email")
        a.name_set, a.created = True, clock[0]
        core.S.accounts[a.id] = a
        accs.append(a)
    A, B, C, D, E = accs
    build = "[build] ALPHA 0.9.0 (0123abcd), build id 0.9.0-alpha+0123abcd\n"

    def lines(order, h, bot=None, ns=(), heat=1, tick=9000, idle0=()):
        """One heat's crossings and riding line: ORDER the slots by finish (humans and AI), H humans."""
        bot = bot or {}
        text = "".join(f"[net] server: slot {s} crossed the finish line at race tick {tick - 2000 + 100 * k} (the "
                       f"player driving; the bot drove 0 ticks)\n" for k, s in enumerate(order) if s not in ns)
        return text + (f"[net] server: heat {heat} riding (slot: ride ms, bot ms, idle ms, the bot at the end) to "
                       f"race tick {tick}, the race's end: " + "; ".join(
                           f"{s}: {0 if s in ns or s in idle0 else 200000}, "
                           f"{179500 if s in ns or s in idle0 else bot.get(s, 0)}, 0, {int(s in ns)}"
                           for s in range(h)) + "\n")

    def standings(order, fin=None):
        fin = set(order) if fin is None else set(fin)
        place = {s: k + 1 for k, s in enumerate(order)}
        return ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{s}: place {place[s]}, score {7000 + 100 * place[s]}{'' if s in fin else ' (did not finish)'}"
            for s in sorted(order)) + "\n" + "[race] race 1 characters (rider: character): "
            + "; ".join(f"{s}: {s}" for s in sorted(order)) + "\n")

    def race_log(h, order, bot=None, ns=(), ended=False):
        text = "".join(f"[net] server: slot {s}: no player at the go, a no-show (none connected)\n" for s in ns)
        text += lines(order, h, bot, ns) + standings(order)
        return text + ("[net] server: the match was ended by the host\n" if ended else "")

    def run(humans, loc, text, lobby=True, event_mode=0, rules=None, minutes=5):
        track = {"pack": -1, "location": loc, "engine": "", "title": f"loc {loc}", "mode": event_mode}
        lb = types.SimpleNamespace(code="RATEDX", host=humans[0], settings={"empty_slots": 0}) if lobby else None
        r = races.Race(humans, track, lb, rules)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write(build + text)
        r.proc = None
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        clock[0] += minutes * 60
        r.finish()
        clock[0] += 60
        got = {}
        for a in humans:
            while not a.events.empty():
                kind, data = a.events.get()
                if kind == "race.results":
                    got[a.id] = data["results"]
            a.events, a.race = None, None
        return r, got

    def evs(r):
        with records.RECORDS.mu:
            return [dict(x) for x in records.RECORDS.db.execute(
                "SELECT * FROM rating_events WHERE run_key = ? ORDER BY heat, "
                "slot", (r.run_key,))]

    def rating(acc, lad="race"):
        with records.RECORDS.mu:
            x = records.RECORDS.db.execute(
                "SELECT * FROM ratings WHERE account_id = ? AND ladder = ? AND season = 'alpha'",
                (acc.id, lad)).fetchone()
        return dict(x) if x else None

    def race_row(r):
        with records.RECORDS.mu:
            return dict(records.RECORDS.db.execute("SELECT * FROM races WHERE run_key = ?", (r.run_key,)).fetchone())

    def pens(acc):
        with records.RECORDS.mu:
            return [dict(x) for x in records.RECORDS.db.execute(
                "SELECT * FROM penalties WHERE account_id = ? ORDER BY id",
                (acc.id,))]

    sys.stdout = out
    time.time = lambda: clock[0]
    timer, races.Race.vote_timer = races.Race.vote_timer, lambda self: None  # (Quick Match's vote: no timer thread)
    try:
        check("rated_ladder: race, Marathon and packs race; trick events; Free Ride and a test race none",
              [ranked_rating.rated_ladder(e)
               for e in ("race", "peakrace", "slopestyle", "bigair", "superpipe", "bcjam", "peakjam",
                         "freeride")] == ["race"] * 2 + ["freestyle"] * 5 + [""]
              and ranked_rating.rated_ladder("race", levels.XP_TEST_RACE + " (--test-force-event)") == "")
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        ranked_queue.ranked_mem_load()
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": False,
                                       "dropin": False, "dropin_heats": False, "builds": set(), "min_humans": True})
        # 1. a private lobby's race: rated, its descriptor's min_humans 1, XP as any match
        r1, res1 = run([A, B], 0, race_log(2, [1, 0, 2, 3, 4, 5]))
        e1 = evs(r1)
        with records.RECORDS.mu:
            xpm = records.RECORDS.db.execute(
                "SELECT xp FROM xp_events WHERE run_key = ? AND reason = 'match' AND account_id "
                "= ?", (r1.run_key, A.id)).fetchone()
        check("a private lobby's race rated (B first), min_humans 1, XP x1.1 only",
              race_row(r1)["ranked"] == "race" and race_row(r1)["rated"] == "ok" and r1.min_humans == 1
              and [(x["account_id"], x["place"], x["heat"]) for x in e1] == [(A.id, 2, 0), (B.id, 1, 0)]
              and res1[A.id]["ranked"]["rated"] is True and xpm[0] == 55
              and "min_humans 1" in r1.descriptor())
        # 2. a heats series: each heat its own result; D joined in heat 2 (the bot rode its heat 1)
        heat = ("[match] heat 1 of 2 over at race tick 9000: 0: place 1, time 6000, dnf 0; 1: place 2, time 6100, "
                "dnf 0; 2: place 3, time 6200, dnf 0\n" + lines([0, 1, 2], 3, idle0=(2,), heat=1)
                + "[match] heat 2 of 2 over at race tick 19000: 0: place 3, time 6300, dnf 0; 1: place 2, time 6100, "
                "dnf 0; 2: place 1, time 6000, dnf 0\n" + lines([2, 1, 0], 3, heat=2, tick=19000)
                + standings([1, 0, 2]))
        r2, res2 = run([A, B, D], 0, heat, rules=dict(courses.rules_default("race", ""), heats=2), minutes=10)
        e2 = evs(r2)
        check("heats: heat 1 rates A and B (D's bot rode it), heat 2 A, B and D; D one match",
              [(x["heat"], x["account_id"], x["place"]) for x in e2]
              == [(1, A.id, 1), (1, B.id, 2), (2, A.id, 3), (2, B.id, 2), (2, D.id, 1)]
              and rating(D)["matches"] == 1 and rating(A)["matches"] == 3)
        with records.RECORDS.mu:
            xd = records.RECORDS.db.execute(
                "SELECT heat, reason FROM xp_events WHERE run_key = ? AND account_id = ? AND "
                "reason = 'ride'", (r2.run_key, D.id)).fetchall()
        check("heats: D's heat 2 paid (no leave for the bot's heat 1)", [tuple(x) for x in xd] == [(2, "ride")])
        # 3. not rated: Free Ride, solo, the host's end
        r3, res3 = run([A, B], 0, race_log(2, [0, 1]), event_mode=4,
                       rules=courses.rules_default("freeride", ""))
        r4, res4 = run([C], 0, race_log(1, [0, 1, 2, 3, 4, 5]))
        r5, res5 = run([A, B], 0, race_log(2, [0, 1, 2, 3, 4, 5], ended=True))
        check("not rated: Free Ride (no ladder), solo (no ladder), ended by the host (why, ranked cleared)",
              r3.ladder == "" and race_row(r3)["ranked"] is None and "ranked" not in (res3.get(A.id) or {})
              and r4.ladder == "" and race_row(r4)["ranked"] is None and r4.min_humans == 0
              and race_row(r5)["ranked"] is None and res5[A.id]["ranked"]["rated"] is False
              and res5[A.id]["ranked"]["why"] == "ended by the host" and not evs(r3) + evs(r4) + evs(r5))
        # 4. the lobby guard: A and B's lobby results today: r1, heats 1 and 2 of r2 (3); two more count (5)
        p = ranked_rating.season_params(None)
        for k in range(2):
            run([A, B], 2 + k, race_log(2, [0, 1, 2, 3, 4, 5]))
        r7, res7 = run([A, B], 4, race_log(2, [0, 1, 2, 3, 4, 5]))
        check("the guard: the pair's 6th lobby result today not rated (both alone: the day's limit)",
              not evs(r7) and res7[A.id]["ranked"]["rated"] is False and res7[A.id]["ranked"]["why"]
              == "the day's limit" and race_row(r7)["rated"] == "ok")
        r8, res8 = run([A, B, C], 5, race_log(3, [2, 0, 1, 3, 4, 5]))
        e8 = {x["account_id"]: x for x in evs(r8)}
        pa = ranked_rating.wl_win((e8[A.id]["mu0"], e8[A.id]["sigma0"]), (e8[C.id]["mu0"], e8[C.id]["sigma0"]), p)
        pb = ranked_rating.wl_win((e8[B.id]["mu0"], e8[B.id]["sigma0"]), (e8[C.id]["mu0"], e8[C.id]["sigma0"]), p)
        pc = [ranked_rating.wl_win((e8[C.id]["mu0"], e8[C.id]["sigma0"]), (e8[o.id]["mu0"], e8[o.id]["sigma0"]), p)
              for o in (A, B)]
        check("the guard beside a third: A and B each rated against C only (e), C against both",
              set(e8) == {A.id, B.id, C.id} and abs(e8[A.id]["expected"] - (2 * pa - 1)) < 1e-12
              and abs(e8[B.id]["expected"] - (2 * pb - 1)) < 1e-12
              and abs(e8[C.id]["expected"] - sum(2 * v - 1 for v in pc) / 2) < 1e-12)
        r9, _ = run([A, B], 0, race_log(2, [0, 1, 2, 3, 4, 5]), lobby=False)
        check("Quick Match has no guard: the same pair rated", len(evs(r9)) == 2)
        clock[0] = day0 + 86400 + 60
        r10, _ = run([A, B], 0, race_log(2, [1, 0, 2, 3, 4, 5]))
        check("the next day the pair counts again", len(evs(r10)) == 2)
        # 5. leaving: rated last; Quick Match's cooldown from the second leave in 24 h; a lobby's none
        n0 = len(pens(C))
        r11, _ = run([A, B, C], 0, race_log(3, [2, 0, 1, 3, 4, 5], bot={2: 31000}), lobby=False)
        e11 = {x["account_id"]: x for x in evs(r11)}
        p1 = pens(C)
        ranked_rating.qm_cooldown_check([C])
        check("a leaver (the bot's share) rated last; a first Quick Match leave: no cooldown",
              e11[C.id]["place"] == 3 and e11[C.id]["outcome"] == "left" and len(p1) == n0 + 1
              and p1[-1]["kind"] == "leave" and p1[-1]["until"] == p1[-1]["at"] and p1[-1]["rp"] == 0)
        r12, _ = run([A, B, C], 1, race_log(3, [2, 0, 1, 3, 4, 5], bot={2: 31000}))
        check("a lobby's leave: rated last, no penalty", {x["account_id"]: x for x in evs(r12)}[C.id]["place"] == 3
              and len(pens(C)) == n0 + 1)
        run([A, B, C], 2, race_log(3, [2, 0, 1, 3, 4, 5], bot={2: 31000}), lobby=False)
        p2 = pens(C)
        try:
            ranked_rating.qm_cooldown_check([C])
            refused = None
        except core.Fail as f:
            refused = f
        try:
            ranked_rating.qm_cooldown_check([A, C])
            party = None
        except core.Fail as f:
            party = f
        check("the second Quick Match leave in 24 h: 5 min; the search refused (409 cooldown, until); a party's "
              "member named without its end", p2[-1]["until"] - p2[-1]["at"] == 300 and refused is not None
              and refused.status == 409 and refused.word == "cooldown" and "until" in (refused.extra or {})
              and party is not None and party.word == "party_cooldown")
        # 6. a replay gives the live numbers
        with records.RECORDS.mu:
            states, revs = ranked_rating.ranked_run(records.RECORDS.db, "alpha")
            live = {(r["account_id"], r["ladder"]): r for r in records.RECORDS.db.execute("SELECT * FROM ratings WHERE "
                                                                                 "season = 'alpha'")}
            nev = records.RECORDS.db.execute("SELECT COUNT(*) FROM rating_events WHERE season = 'alpha'").fetchone()[0]
        same = all(abs(states[k].mu - v["mu"]) < 1e-9 and abs(states[k].sigma - v["sigma"]) < 1e-9
                   and states[k].rp == v["rp"] and states[k].matches == v["matches"]
                   for k, v in live.items())
        check(f"a replay equals the live ratings and events ({len(revs)} events)", same and len(revs) == nev
              and set(states) == set(live))
        # 7. the gap rule: E placed far above C (P >= 0.95 in a 1v1): E's win +5 at most; C's loss as 3.3
        with records.RECORDS.mu, records.RECORDS.tx():
            for acc, mu, rp in ((E, 41.0, 1300), (C, 20.0, 450)):
                records.RECORDS.db.execute(
                    "INSERT OR REPLACE INTO ratings VALUES (?, 'race', 'alpha', ?, 1.5, ?, 1, 9, 0, 0, "
                    "?, ?, ?)", (acc.id, mu, rp, rp, clock[0], clock[0]))
        p = ranked_rating.season_params(None)
        pw = ranked_rating.wl_win((41.0, 1.5), (20.0, 1.5), p)
        r6, res6 = run([E, C], 1, race_log(2, [0, 1, 2, 3, 4, 5]), lobby=False)
        x6 = {x["account_id"]: x for x in evs(r6)}
        free = ranked_rating.rp_points(1300, 1.0, 2 * pw - 1, 2,
                                       ranked_rating.rp_target(x6[E.id]["mu1"], x6[E.id]["sigma1"], p), p, True,
                                       False)[0]
        check(f"the gap rule: P {pw:.3f} >= 0.95, E's win {x6[E.id]['rp1'] - 1300:+d} (uncapped {free:+d}); C's "
              f"loss as 3.3", pw >= 0.95 and x6[E.id]["rp1"] - 1300 == min(5, free) and free > 5
              and x6[C.id]["rp1"] - 450 == ranked_rating.rp_points(450, -1.0, 1 - 2 * pw, 2, ranked_rating.rp_target(
                  x6[C.id]["mu1"], x6[C.id]["sigma1"], p), p, False, True)[0])
        check("the gap rule's unit: capped drops the +3 floor for +gap_min (round RP)",
              ranked_rating.rp_points(1300, 1.0, 0.9, 2, 0.0, p, True, False, True)[0] == p["gap_min"] == 1
              and ranked_rating.rp_points(1300, 1.0, 0.9, 2, 0.0, dict(p, gap_min=None, half_min=None), True, False,
                                          True)[0] == -60
              and ranked_rating.rp_points(1300, 1.0, 0.9, 2, 0.0, p, True, False)[0] == 3)
        # 7b. round RP (RANKED.md 19.2): the box's lopsided 1v1 Trick matches of 2026-12-20 (their rating_events'
        # numbers: the winner P 0.953-0.959, RP 54-104 above the hidden rating's target after a 4-human Jam's DNF).
        # UR's rule (no floor) gives the box's numbers exactly; round RP's floor makes each win +1, nothing else moves.
        box = ((39.82, 5.06, 1452, 12.12, 4.89, 151, (-10, 6, -16)),
               (39.95, 5.04, 1442, 12.00, 4.87, 148, (-8, 6, -14)),
               (40.08, 5.03, 1434, 11.88, 4.86, 145, (-6, 6, -12)),
               (40.20, 5.02, 1428, 11.77, 4.85, 142, (-4, 6, -10)),
               (40.32, 5.00, 1424, 11.66, 4.84, 139, (-3, 6, -9)))
        same, floored = True, True
        for wm, ws_, wr, lm, ls_, lr, want in box:
            pw = ranked_rating.wl_win((wm, ws_), (lm, ls_), p)
            nw, nl = ranked_rating.wl_rate([(wm, ws_), (lm, ls_)], [1, 2], p)
            tw, tl = ranked_rating.rp_target(nw[0], nw[1], p), ranked_rating.rp_target(nl[0], nl[1], p)
            ur = dict(p, gap_min=None, half_min=None)
            same = same and pw >= p["gap_p"] and ranked_rating.rp_points(wr, 1.0, 2 * pw - 1, 2, tw, ur, True, False,
                                                                         True) == want \
                and ranked_rating.rp_points(lr, -1.0, 1 - 2 * pw, 2, tl, ur, False, True) == (-3, -6, 3)
            floored = floored and ranked_rating.rp_points(wr, 1.0, 2 * pw - 1, 2, tw, p, True, False,
                                                          True) == (1, 6, -5) \
                and ranked_rating.rp_points(lr, -1.0, 1 - 2 * pw, 2, tl, p, False, True) == (-3, -6, 3)
        check("round RP: the box's five lopsided 1v1 wins: UR's rule gives their -10 .. -3 (place +6, catch-up -16 .. "
              "-9), the loser -3 (place -6, catch-up +3)", same)
        check("round RP: with the floor the winner gains +1 (catch-up -5), the loser still loses 3", floored)
        walk = {}
        for name, gm in (("ur", None), ("rp", 1)):
            q = dict(p, gap_min=gm, half_min=gm)
            wx, lx = ranked_rating.RState(q), ranked_rating.RState(q)
            wx.mu, wx.sigma, wx.rp, wx.placed, wx.matches = 39.82, 5.06, 1452, True, 49
            lx.mu, lx.sigma, lx.rp, lx.placed, lx.matches = 12.12, 4.89, 151, True, 50
            evs_ = [ranked_rating.ranked_apply([wx, lx], [1, 2], [1, 2], q, clock[0] + k) for k in range(5)]
            walk[name] = (wx, lx, [e[0]["rp1"] - e[0]["rp0"] for e in evs_], [e[1]["rp1"] - e[1]["rp0"] for e in evs_])
        (uw, ul, ud, uld), (rw, rl, rd, rld) = walk["ur"], walk["rp"]
        check(f"round RP: the five walked: UR's winner 1452 -> {uw.rp} ({ud}), RP's 1452 -> {rw.rp} ({rd}); the loser "
              f"151 -> {rl.rp} both; the hidden ratings equal", uw.rp == 1421 and ul.rp == 136 and rw.rp == 1457
              and rl.rp == 136 and all(d >= 1 for d in rd) and all(d <= -1 for d in rld) and uld == rld
              and (uw.mu, uw.sigma, ul.mu, ul.sigma) == (rw.mu, rw.sigma, rl.mu, rl.sigma)
              and abs(rw.mu - 40.431) < 0.01 and abs(rl.mu - 11.554) < 0.01)    # (the box's mu; inputs to 0.01)
        tie = ranked_rating.rp_points(1300, 0.0, 0.917, 2, 1367.0, p, False, False, True)[0]
        check(f"round RP: a capped draw (a tied first) is not a win: no floor ({tie:+d}); a 3-human capped sole first "
              f"+1 at least", tie < 0 and ranked_rating.rp_points(1400, 1.0, 0.95, 3, 1300.0, p, True, False,
                                                                  True)[0] == 1
              and ranked_rating.rp_points(1400, 1.0, 0.95, 3, 1300.0, dict(p, gap_min=None, half_min=None), True,
                                          False, True)[0] < 0)
        # 7c. round RP2 (RANKED.md 23, the user's rule): a place above the middle gains (+1 at least), one below it
        # loses (1 at least), whatever the pull and the lobby's strength; the exact middle is free (round RP's value).
        # rp_points(rp, s, e, n, target, ...): rp3 is round RP's rule (no half rule) for the comparisons.
        rp3 = dict(p, half_min=None)
        fav, fav3 = ranked_rating.rp_points(1400, 0.6, 0.9, 6, 1350.0, p, False,
                                            False), ranked_rating.rp_points(1400, 0.6, 0.9, 6, 1350.0, rp3,
                                                                                    False, False)
        dog, dog3 = ranked_rating.rp_points(100, -0.6, -0.9, 6, 250.0, p, False,
                                            False), ranked_rating.rp_points(100, -0.6, -0.9, 6, 250.0, rp3,
                                                                                    False, False)
        check(f"round RP2: a heavy favourite's 2nd of 6 (RP 50 above its target) {fav} (round RP {fav3}); an "
              f"underdog's 5th of 6 (RP 150 below) {dog} (round RP {dog3}): (change, place, catch-up), the place part "
              "held to the place's half, the split adding up",
              fav == (1, 1, 0) and fav3[0] < 0 and fav3[1] < 0 and dog == (-1, -1, 0) and dog3[0] > 0 < dog3[1]
              and ranked_rating.rp_points(1350, 0.6, 0.9, 6, 1350.0, p, False, False)[0] == 1
              and ranked_rating.rp_points(0, -0.6, -0.9, 6, 250.0, p, False, False)[0] == 0)  # (RP 0: a loss costs
                                                                                              # nothing)
        mid = [(ranked_rating.rp_points(rp, 0.0, e, 5, tgt, p, False, False),
                ranked_rating.rp_points(rp, 0.0, e, 5, tgt, rp3, False, False))
               for rp, e, tgt in ((1400, 0.5, 1350.0), (100, -0.5, 250.0), (750, 0.0, 750.0))]
        check(f"round RP2: the 3rd of 5 is free: {[m[0][0] for m in mid]} as round RP's (a favourite above its target "
              f"loses, an underdog below gains)", all(a == b for a, b in mid) and mid[0][0][0] < 0 < mid[1][0][0])
        one = []
        for rp in (0, 2, 100, 750, 1400):
            for tgt in (0.0, 600.0, 750.0, 1500.0):
                for e in (-0.95, -0.4, 0.0, 0.4, 0.95):
                    for s, cap in ((1.0, False), (1.0, e >= 0.9), (-1.0, False), (0.0, False)):
                        one.append((ranked_rating.rp_points(rp, s, e, 2, tgt, p, s > 0, s < 0, cap),
                                    ranked_rating.rp_points(rp, s, e, 2, tgt, rp3, s > 0, s < 0, cap)))
        check(f"round RP2: a 1v1 as before ({len(one)} cases: a win, a capped win, a loss, a draw)",
              all(a == b for a, b in one))
        s4, s6 = ranked_rating.place_scores([1, 2, 2, 4]), ranked_rating.place_scores([1, 2, 3, 3, 5, 6])
        tied = [(ranked_rating.rp_points(rp, s, e, n, tgt, p, False, False),
                 ranked_rating.rp_points(rp, s, e, n, tgt, rp3, False, False))
                for s, n in ((s4[1], 4), (s6[2], 6)) for rp, e, tgt in ((1400, 0.6, 1300.0), (100, -0.6, 300.0))]
        check(f"round RP2: ties averaging to the middle (2nd = 2nd of 4; 3rd = 3rd of 6) are free: "
              f"{[x[0][0] for x in tied]}", s4[1] == s4[2] == 0.0 and s6[2] == s6[3] == 0.0
              and all(a == b for a, b in tied) and tied[0][0][0] < 0 < tied[1][0][0])
        # ... and live: a Quick Match race of 5 humans, Rated_F first, G (a heavy favourite, RP 50 above its target)
        # second, H third (the middle), J (an underdog, RP 130 below its target) fourth, I last
        more = []
        for i, name in enumerate(["Rated_F", "Rated_G", "Rated_H", "Rated_I", "Rated_J"]):
            a = accounts.Account(9400006 + i, name, "email")
            a.name_set, a.created = True, clock[0]
            core.S.accounts[a.id] = a
            more.append(a)
        F, G, H, I_, J = more
        with records.RECORDS.mu, records.RECORDS.tx():
            for acc, mu, rp in ((F, 25.0, 750), (G, 40.0, 1400), (H, 25.0, 750), (I_, 25.0, 750), (J, 12.0, 100)):
                records.RECORDS.db.execute(
                    "INSERT OR REPLACE INTO ratings VALUES (?, 'race', 'alpha', ?, 1.5, ?, 1, 9, 0, 0, "
                    "?, ?, ?)", (acc.id, mu, rp, rp, clock[0], clock[0]))
        r7c, _ = run(more, 2, race_log(5, [0, 1, 2, 4, 3, 5]), lobby=False)
        x7c = {x["account_id"]: x for x in evs(r7c)}
        ch = {a.id: x7c[a.id]["rp1"] - x7c[a.id]["rp0"] for a in more}

        def was(acc, s, sole=False, last=False):        # the change under round RP's rule from the stored event
            x = x7c[acc.id]
            return ranked_rating.rp_points(x["rp0"], s, x["expected"], 5,
                                           ranked_rating.rp_target(x["mu1"], x["sigma1"], p), rp3, sole, last)[0]
        check(f"round RP2 live (5 humans): places {[x7c[a.id]['place'] for a in more]}; F {ch[F.id]:+d}, G (favoured) "
              f"{ch[G.id]:+d} (round RP {was(G, 0.5):+d}), H {ch[H.id]:+d} (round RP {was(H, 0.0):+d}), J (underdog) "
              f"{ch[J.id]:+d} (round RP {was(J, -0.5):+d}), I {ch[I_.id]:+d}; the place parts keep their half's sign; "
              "each split adds up",
              [x7c[a.id]["place"] for a in (F, G, H, J, I_)] == [1, 2, 3, 4, 5]
              and ch[G.id] >= 1 and was(G, 0.5) < 0 and x7c[G.id]["rp_place"] >= 1
              and ch[J.id] <= -1 and was(J, -0.5) > 0 and x7c[J.id]["rp_place"] <= -1
              and ch[H.id] == was(H, 0.0) and ch[F.id] >= 3 and ch[I_.id] <= -3
              and all(x["rp_place"] + x["rp_catch_up"] == ch[x["account_id"]] for x in x7c.values()))
        # 8. a Quick Match no-show: unrated, no RP lost, a leave toward the cooldown (the third: 15 min)
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute(
                "UPDATE ratings SET placed = 1, rp = 450 WHERE account_id = ? AND ladder = 'race'",
                (C.id,))
        before = rating(C)
        r13, res13 = run([A, B, C], 3, race_log(3, [0, 1, 2, 3, 4, 5], ns=(2,)), lobby=False)
        p3 = pens(C)
        check("a Quick Match no-show: unrated, no RP lost (no -20), a penalty toward the cooldown (15 min)",
              C.id not in {x["account_id"] for x in evs(r13)} and rating(C)["rp"] == before["rp"] == 450
              and rating(C)["mu"] == before["mu"] and p3[-1]["kind"] == "no_show" and p3[-1]["rp"] == 0
              and p3[-1]["until"] - p3[-1]["at"] == 900 and len(evs(r13)) == 2
              and helpers.row_of_slot(res13[A.id], 2).get("ladder") == {"no_show": True, "change": None, "rp": None})
        # 9. the ranked queue off; v2's showoff and 0.9.0's trick read as freestyle
        try:
            ranked_queue.ranked_search(A, "race")
            off = None
        except core.Fail as f:
            off = f
        check("without --ranked-queue a ranked search answers 503 no_ranked", off is not None
              and off.status == 503 and off.word == "no_ranked")
        core.ARGS.ranked_queue = True
        q_next = profiles.next_unlock(1)
        core.ARGS.ranked_queue = False
        check("the next unlock: Ranked at level 5 only with the queue (else the level's own)",
              q_next["kind"] == "ranked" and profiles.next_unlock(1)["kind"] != "ranked"
              and all(profiles.next_unlock(lv) is None or profiles.next_unlock(lv)["kind"] != "ranked"
                      for lv in range(1, 5)))
        check("v2's showoff and 0.9.0's trick read as freestyle (round LM)",
              ranked_queue.ranked_ladder_json("showoff")["ladder"] == "freestyle"
              and ranked_queue.ranked_ladder_json("trick")["ladder"] == "freestyle"
              and set(profiles.profile_json(A, None)["ranked"]) == {"season", "seasons", "race", "freestyle"})
        records.RECORDS.db.close()
        # 10. the backfill: a file from before v3 (no ladders): its 2+ human matches rated once
        records.RECORDS = records.Records(os.path.join(tmp, "old.db"), "alpha")
        with records.RECORDS.mu, records.RECORDS.tx():
            db = records.RECORDS.db
            db.execute("DELETE FROM meta WHERE key = 'ranked_backfill'")
            for k in range(6):
                rk = f"old{k}"
                db.execute("INSERT INTO races (run_key, started_at, ended_at, outcome, pack, location, event, format, "
                           "from_lobby, humans, ai, heats, epoch) VALUES (?, ?, ?, 'finished', -1, 0, ?, '', 1, 2, 4, "
                           "1, 'alpha')", (rk, day0 + 600 * k, day0 + 600 * k + 300, "freeride" if k == 5 else "race"))
                for s, acc in enumerate((A, B)):
                    db.execute("INSERT INTO race_riders (run_key, slot, account_id, name_at_time, character, place, "
                               "finished, dnf, auto, time_ms, score) VALUES (?, ?, ?, ?, 0, ?, 1, 0, 0, 100000, -1)",
                               (rk, s, acc.id, acc.name, 1 + (s + k) % 2))
        n1, n2 = ranked_rating.ranked_backfill(records.RECORDS), ranked_rating.ranked_backfill(records.RECORDS)
        with records.RECORDS.mu:
            got = {r["account_id"]: dict(r)
                   for r in records.RECORDS.db.execute("SELECT * FROM ratings WHERE ladder = 'race'")}
        check("the backfill: 5 past races rated (Free Ride not), once; both riders placed at their 5th",
              n1 == 5 and n2 == 0 and got[A.id]["matches"] == 5 and got[A.id]["placed"] == 1
              and got[B.id]["placed"] == 1)
        records.RECORDS.db.close()
        # 11. the migration: rating_events without heat, v2's showoff ladder
        import sqlite3
        old = os.path.join(tmp, "v2.db")
        records.RECORDS = records.Records(old, "alpha")
        records.RECORDS.db.executescript("DROP TABLE rating_events; CREATE TABLE rating_events (id INTEGER PRIMARY KEY "
                                         "AUTOINCREMENT, run_key TEXT NOT NULL, ladder TEXT NOT NULL, season TEXT NOT NULL, "
                                         "account_id INTEGER NOT NULL, slot INTEGER NOT NULL, place INTEGER NOT NULL, humans "
                                         "INTEGER NOT NULL, outcome TEXT NOT NULL, mu0 REAL, sigma0 REAL, mu1 REAL, sigma1 "
                                         "REAL, rp0 INTEGER, rp1 INTEGER, expected REAL, rp_place INTEGER, rp_catch_up "
                                         "INTEGER, at REAL NOT NULL, UNIQUE (run_key, account_id)); INSERT INTO rating_events "
                                         "(run_key, ladder, season, account_id, slot, place, humans, outcome, at) VALUES "
                                         "('x', 'showoff', 'alpha', 1, 0, 1, 2, 'win', 1.0); INSERT INTO ratings VALUES (1, "
                                         "'showoff', 'alpha', 25, 8, 0, 0, 1, 1, 1, NULL, NULL, 1.0);")
        records.RECORDS.db.close()
        records.RECORDS = records.Records(old, "alpha")
        with records.RECORDS.mu:
            cols = [c[1] for c in records.RECORDS.db.execute("PRAGMA table_info(rating_events)")]
            lads = {r[0] for r in records.RECORDS.db.execute("SELECT ladder FROM ratings UNION SELECT ladder FROM "
                                                             "rating_events")}
        check("the migration: rating_events.heat added, showoff renamed freestyle (UR, then LM)",
              "heat" in cols and lads == {"freestyle"})
        records.RECORDS.db.close()
        # 12. round LM: a schema-3 file as 0.9.0 left it (trick rows in every table that names a ladder): freestyle
        # on open, in one go; a second open changes nothing
        old = os.path.join(tmp, "v090.db")
        records.RECORDS = records.Records(old, "alpha")
        records.RECORDS.db.executescript(
            "INSERT INTO ratings VALUES (1, 'trick', 'alpha', 25, 8, 640, 1, 6, 2, 1, 700, 1.0, 1.0); "
            "INSERT INTO ratings VALUES (1, 'race', 'alpha', 25, 8, 900, 1, 6, 2, 1, 950, 1.0, 1.0); "
            "INSERT INTO rating_events (run_key, heat, ladder, season, account_id, slot, place, humans, outcome, at) "
            "VALUES ('y', 1, 'trick', 'alpha', 1, 0, 1, 2, 'win', 1.0); "
            "INSERT INTO rating_events (run_key, heat, ladder, season, account_id, slot, place, humans, outcome, at) "
            "VALUES ('y', 2, 'trick', 'alpha', 1, 0, 2, 2, 'loss', 2.0); "
            "INSERT INTO penalties (account_id, run_key, ladder, kind, at, until) VALUES (1, 'y', 'trick', 'leave', "
            "1.0, 2.0); "
            "INSERT INTO races (run_key, outcome, ranked) VALUES ('y', 'finished', 'trick'); "
            "INSERT INTO races (run_key, outcome, ranked) VALUES ('z', 'finished', 'race'); "
            "UPDATE seasons SET params = json_set(params, '$.mu_at_0_ladder', json('{\"race\": 6.25, \"trick\": "
            "6.5}'));")
        records.RECORDS.db.close()
        logged = []
        real_log = core.log
        core.log = lambda s: logged.append(s)
        try:
            records.RECORDS = records.Records(old, "alpha")
            records.RECORDS.db.close()
            records.RECORDS = records.Records(old, "alpha")
        finally:
            core.log = real_log
        with records.RECORDS.mu:
            db = records.RECORDS.db
            lm_lads = sorted(r[0] for r in db.execute("SELECT ladder FROM ratings UNION ALL SELECT ladder FROM "
                                                      "rating_events UNION ALL SELECT ladder FROM penalties UNION ALL "
                                                      "SELECT ranked FROM races WHERE ranked IS NOT NULL"))
            mu0 = [json.loads(r[0]).get("mu_at_0_ladder") for r in db.execute("SELECT params FROM seasons")]
        lm_logs = [s for s in logged if "round LM" in s]
        check("the migration (round LM): 0.9.0's trick rows are freestyle, every table; once",
              lm_lads == ["freestyle"] * 5 + ["race"] * 2 and all(m is None or "trick" not in m for m in mu0)
              and any(m and m.get("freestyle") == 6.5 for m in mu0) and len(lm_logs) == 1
              and records.RECORDS.migrate_lm() == 0)
        records.RECORDS.db.close()
        del sqlite3
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout, time.time, races.Race.vote_timer = real, real_time, timer
        records.RECORDS = None
        (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.test_force_event,
         core.ARGS.rate, core.ARGS.crash_dir,
         core.ARGS.exe, core.ARGS.runs, core.ARGS.ranked_queue, keys) = saved
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keys)
        ranked_rating.RM.__init__()
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("rated self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"rated self-test: {'OK' if not fails else 'FAILED'} (v3: a private lobby rated, heats each rated, Free Ride "
          "/ solo / the host's end unrated, the gap rule, the halves, the lobby guard, leaving, Quick Match's cooldown "
          "from the second leave, a no-show, --ranked-queue off, showoff and trick read as freestyle, the replay, the "
          "backfill, the migrations)")
    return 1 if fails else 0


# Round R2's self-test: a stand-in race server for the loopback season (no game: it reads the descriptor, says it
# listens, and ends the race at once in an order its seed picks, with the lines pc/net writes).
FAKE_RANKED_SERVER = r'''
import os, random, sys, time
d = dict(l.split(" ", 1) for l in open(os.environ["SSX3_RACE"]).read().splitlines() if " " in l)
h, n, seed = int(d["humans"]), int(d["riders"]), int(d["seed"], 16)
w = sys.stderr.write
w("[build] ALPHA 0.9.0 (0123abcd), build id 0.9.0-alpha+0123abcd\n")
w("[net] server: listening on %s for %d players\n" % (os.environ["SSX3_SERVER"], h))
sys.stderr.flush()
time.sleep(0.3)
order = list(range(n))
random.Random(seed).shuffle(order)
place = dict((s, k + 1) for k, s in enumerate(order))
w("[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 9000, the race's "
  "end: " + "; ".join("%d: 150000, 0, 0, 0" % s for s in range(h)) + "\n")
for s in order:
    w("[net] server: slot %d crossed the finish line at race tick %d (the player driving; the bot drove 0 ticks)\n"
      % (s, 7000 + 100 * place[s]))
w("[race] race 1 standings (rider: place, final score): " + "; ".join(
    "%d: place %d, score %d" % (s, place[s], 7000 + 100 * place[s]) for s in range(n)) + "\n")
w("[race] race 1 characters (rider: character): " + "; ".join("%d: %d" % (s, s) for s in range(n)) + "\n")
sys.stderr.flush()
'''
