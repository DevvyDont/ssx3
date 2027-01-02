"""The ranked queue, seasons and ladder."""
import http.server
import json
import math
import os
import queue
import random
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import types
import urllib.error
import urllib.parse
import urllib.request

from .. import (
    accounts, admin, core, courses, fixture, http_server, internal_api, levels, matchmaking, profiles, races,
    ranked_queue, ranked_rating, records, server_exe)
from . import test_rated


def ranked_self_test():  # noqa: C901
    """Round R2 (RANKED.md section 8's R2 row): ranked on temporary files, made-up riders only. The maths against
    openskill.py's README (2v2, Plackett-Luce), hand values (1v1), round RR's independent Bradley-Terry vector with a
    tie, 3.3's worked examples and (when it sits beside this file) ranked_sim.py's own play over a season; the queue
    (windows widening, pairwise, 6 at once, 3 after 60 s, the early start, 2 never and the unranked offer, 7 split 4 +
    3, 12 as 6 + 6, Showoff's rematch cap, the pool's exclusions, the gate, a cooldown on the other ladder, an old race
    server); live ranked races from made-up server logs (placement, the bot's share at 29 s and 31 s, a no-show in a
    4-human Race: it runs, 3 rated, the no-show's cooldown and -20; a 3-human Race and a Showoff called off, the others
    back at the front of the queue; Showoff's win, leaver and draw); race.results' ranked / ladder; a replay equal to
    the live ratings; a void that survives a replay (and its undo); an XP-only void; a deleted rider's opponents
    unchanged by a replay; the profile's ranks, the ladder and the internal mirror; `ranked repeats`; seasons (new:
    the soft reset and placement 3; carry; ?season=); Champion's gate in a 3-rider ladder; a made-up season through
    hub_bots.py on loopback (a stand-in race server deciding the places)."""
    import io
    import types
    core.S = core.State()
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.test_force_event = None, "", "", False, None
    rate, core.ARGS.rate = core.ARGS.rate, (1000.0, 1000.0)
    crash, core.ARGS.crash_dir = core.ARGS.crash_dir, ""
    saved = (core.ARGS.exe, core.ARGS.runs, core.ARGS.ranked_level, core.ARGS.ranked_season, core.ARGS.ai_fill,
             dict(server_exe.SERVER_KEYS),
             races.MATCH_FOUND_S, races.Race.launch, ranked_queue.RANKED_WINDOW)
    tmp = tempfile.mkdtemp(prefix="ssx3_ranked_test_")
    out, real, real_time = io.StringIO(), sys.stdout, time.time
    clock = [float(fixture.FIXTURE_T0)]
    fails = []
    P0 = dict(ranked_rating.RANKED_PARAMS)

    def check(what, cond):
        if not cond:
            fails.append(what)

    def near(a, b, tol=1e-9):
        return abs(a - b) <= tol

    accs = []
    for i, name in enumerate(["Rank_A", "Rank_B", "Rank_C", "Rank_D", "Rank_E", "Rank_F"]):
        a = accounts.Account(9300001 + i, name, "email")
        a.name_set, a.created = True, clock[0]
        core.S.accounts[a.id] = a
        accs.append(a)
    A, B, C, D, E, F = accs
    build = "[build] ALPHA 0.9.0 (0123abcd), build id 0.9.0-alpha+0123abcd\n"

    def cross(slot, tick, bot=False):
        return (f"[net] server: slot {slot} crossed the finish line at race tick {tick} "
                f"(the {'bot' if bot else 'player'} driving; the bot drove {900 if bot else 0} ticks)\n")

    def riding(rows):
        return ("[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 9000, "
                "the race's end: " + "; ".join(f"{s}: {r}, {b}, {i}, {e}" for s, r, b, i, e in rows) + "\n")

    def standings(rows):
        return ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{s}: place {p}, score {v}{'' if fin else ' (did not finish)'}" for s, p, v, fin in rows) + "\n"
            + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s, *_ in rows) + "\n")

    def no_show(slot, left=False):
        return (f"[net] server: slot {slot}: no player at the go, a no-show "
                f"({'it left its loading screen' if left else 'none connected'})\n")

    def race_log(h, order, bot=None, finished=None, ns=()):
        """A Race's log: H humans (slots 0 .. H-1), ORDER the slots by finish (humans and AI), BOT {slot: bot ms},
        FINISHED (default all), NS the no-shows' slots."""
        n = len(order)
        place = {s: k + 1 for k, s in enumerate(order)}
        fin = set(order) if finished is None else set(finished)
        bot = bot or {}
        text = "".join(no_show(s) for s in ns)
        text += "".join(cross(s, 7000 + 100 * place[s], s in ns) for s in order if s in fin)
        text += riding([(s, 0 if s in ns else 200000, 179500 if s in ns else bot.get(s, 0), 0, int(s in ns))
                        for s in range(h)])
        text += standings([(s, place[s], 7000 + 100 * place[s], s in fin) for s in range(n)])
        return text

    def run(humans, loc, text, ranked="race", called=False, mode=0, minutes=5, joined=None, fmt=None, duos=()):
        track = {"pack": -1, "location": loc, "engine": "", "title": f"loc {loc}", "mode": mode}
        if fmt:
            track["format"] = fmt
        rules = courses.rules_default(courses.track_event(track), fmt
                                      or "") if ranked in ("showoff", "trick", "freestyle") else \
            courses.rules_default("race", "")
        r = races.Race(humans, track, None, rules, ranked, duos)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write(build + text)
        r.proc = types.SimpleNamespace(poll=lambda: races.CALLED_OFF_EXIT) if called else None
        r.joined = dict(joined or {})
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
            a.events = None
        return r, got

    def ev(r):
        with records.RECORDS.mu:
            return {x["account_id"]: dict(x) for x in records.RECORDS.db.execute(
                "SELECT * FROM rating_events WHERE run_key = ?", (r.run_key,))}

    def rating(acc, lad="race", season="alpha"):
        with records.RECORDS.mu:
            x = records.RECORDS.db.execute("SELECT * FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                                           (acc.id, lad, season)).fetchone()
        return dict(x) if x else None

    def snap(season="alpha"):
        with records.RECORDS.mu:
            rs = sorted(tuple(x) for x in records.RECORDS.db.execute("SELECT * FROM ratings WHERE season = ?",
                                                                     (season,)))
            es = sorted(tuple(x)[1:] for x in records.RECORDS.db.execute(
                "SELECT * FROM rating_events WHERE season = ?", (season,)))
        return rs, es

    def row_of(res, acc):
        return next((x for x in res.get("riders", []) if x.get("id") == acc.id), {})

    sys.stdout = out
    time.time = lambda: clock[0]
    try:
        # 1. the maths (ranked_sim.py's self-test values)
        p = dict(P0, model="pl")
        (w1, _), (l1, _) = ranked_rating.wl_rate_teams([[(25.0, 25 / 3), (25.0, 25 / 3)],
                                                        [(25.0, 25 / 3), (25.0, 25 / 3)]],
                                                       [1, 2], p, tau=25 / 300)
        check("openskill README 2v2 (Plackett-Luce): winner mu, loser mu, sigma", near(w1[0], 26.964294621803063)
              and near(l1[0], 23.035705378196937) and near(w1[1], 8.177962604389991))
        s0, b0 = 25 / 3, 25 / 6
        c = math.sqrt(2.0 * (s0 ** 2 + b0 ** 2))
        a1, b1 = ranked_rating.wl_rate([(25.0, s0), (25.0, s0)], [1, 2], p, tau=0.0)
        check("1v1 by hand", near(a1[0], 25 + 0.5 * s0 ** 2 / c) and near(b1[0], 25 - 0.5 * s0 ** 2 / c)
              and near(a1[1], s0 * math.sqrt(1.0 - 0.25 * s0 ** 2 / c ** 2 * s0 / c)))
        pb = dict(P0, tau=0.0)
        t2 = ranked_rating.wl_rate([(25.0, s0), (25.0, s0)], [1, 2], pb)
        t3 = ranked_rating.wl_rate([(25.0, s0)] * 3, [1, 2, 3], pb)
        t4 = ranked_rating.wl_rate([(25.0, s0)] * 4, [1, 2, 3, 3], pb)
        check("Bradley-Terry by hand: 1v1 = Plackett-Luce's, 3 riders zero-sum with 2nd unchanged, tied DNFs equal",
              near(t2[0][0], 25 + s0 ** 2 / c * 0.5) and near(t2[1][1], b1[1]) and near(sum(m for m, _ in t3), 75)
              and near(t3[1][0], 25.0) and near(t4[2][0], t4[3][0]))
        want = [(30.94365796832646, 4.662736447096922), (25.898798873906117, 6.780943955229222),
                (22.678977193582856, 2.9586644385504624), (29.19463641772682, 1.80431292042111)]
        got = ranked_rating.wl_rate([(27.0, 5.0), (25.0, s0), (22.0, 3.0), (30.0, 1.8)], [1, 2, 2, 4], dict(P0))
        check("Bradley-Terry, 4 riders with a tie (round RR's independent vector, 1e-12)",
              all(near(g[0], w[0], 1e-12) and near(g[1], w[1], 1e-12) for g, w in zip(got, want)))
        check("place scores, target, labels", near(ranked_rating.place_scores([1, 2, 3, 4, 5, 6])[1], 0.6)
              and near(ranked_rating.place_scores([1, 2, 2])[1], -0.5)
              and near(ranked_rating.rp_target(25.0, 0.0, P0), 750.0)
              and [ranked_rating.rank_label(v, P0) for v in (0, 150, 299, 750, 1499, 1500)]  # (round LM: III the best)
              == ["Bronze I", "Bronze II", "Bronze III", "Gold II", "Diamond III", "Champion"]
              and ranked_rating.rank_label(1600, P0, ranked_rating.gate_open({"opponents": 2, "matches": 30},
                                                                             P0)) == "Diamond III"
              and ranked_rating.rank_label(1600, P0,
                                           ranked_rating.gate_open({"opponents": 8, "matches": 30}, P0)) == "Champion")

        def example(mus, gap=0.0):
            rat = [(m, 3.0) for m in mus]
            e = ranked_rating.expected_scores(rat, P0)
            cells = []
            for place in range(1, len(mus) + 1):
                others = [r for r in range(1, len(mus) + 1) if r != place]
                ranks = [place] + others
                t = ranked_rating.rp_target(mus[0], 3.0, P0)
                cells.append(ranked_rating.rp_points(t - gap, ranked_rating.place_scores(ranks)[0], e[0], len(mus), t,
                                                     P0, place == 1,
                                                     place == len(mus))[0])
            return cells
        check("3.3's worked examples", example([25.0] * 3) == [20, 0, -20] and example([25.0] * 4) == [22, 7, -7, -22]
              and example([25.0] * 6) == [26, 16, 5, -5, -16, -26] and example([25.0] * 2) == [18, -18]
              and example([30.0, 25.0, 25.0]) == [15, -5, -25] and example([20.0, 25.0, 25.0]) == [25, 5, -15]
              and example([30.0] + [25.0] * 5) == [20, 9, 1, -12, -22, -32]     # (round RP2: 3rd of 6 +1)
              and example([25.0] * 3, 150.0) == [42, 22, -3] and example([25.0] * 3, -150.0) == [3, -22, -42]
              and example([20.0, 25.0]) == [22, -14])
        d, pl, cu = ranked_rating.rp_points(600, 1.0, 0.0, 3, 750.0, P0, True, False)
        check("the change in two parts: place + catch-up", (d, pl, cu) == (42, 20, 22))
        try:                                    # ranked_sim.py's own play, when it sits beside this file
            sys.path.insert(0, core.HERE)
            import ranked_sim
        except ImportError:
            ranked_sim = None
        if ranked_sim is not None:
            rng = random.Random(7)
            sp = ranked_sim.Params(model="bt", tau=0.2)
            sim = [ranked_sim.Ladder(sp) for _ in range(8)]
            hub = [ranked_rating.RState(P0) for _ in range(8)]
            for _ in range(60):
                who = rng.sample(range(8), rng.choice((2, 3, 4, 6)))
                ranks = [rng.randint(1, len(who)) for _ in who]
                ranked_sim.play([sim[k] for k in who], ranks, sp)
                ranked_rating.ranked_apply([hub[k] for k in who], who, ranks, P0, 0.0)
            check("ranked_sim.py's play: the same mu and sigma over 60 matches", all(
                x.mu == y.mu and x.sigma == y.sigma and x.matches == y.matches for x, y in zip(sim, hub)))

        # 2. the queue (ranked_plan, pure)
        def acc_(i):
            return types.SimpleNamespace(id=900 + i, name=f"Q{i}")
        Q = [acc_(i) for i in range(14)]

        def plan(lad, mus, waits, idle=1, online=2, opps=None, fill=60.0):
            ents = [(Q[k], 1000.0 - w) for k, w in enumerate(waits)]
            return ranked_queue.ranked_plan(lad, ents, 1000.0, lambda a: mus[a.id - 900], idle, online,
                                            lambda a: (opps or {}).get(a.id - 900, []), fill)
        check("windows: 6, +3 every 15 s, unlimited from 60 s",
              [ranked_queue.ranked_window(t) for t in (0, 14.9, 15, 59, 60)]
              == [6.0, 6.0, 9.0, 15.0, None])
        st, stt = plan("race", [25, 30, 35, 31], [5, 4, 3, 2])
        check("pairwise: 25-30-31 meet, 35 is out of 25's window",
              stt[900]["found"] == 3 and stt[902]["found"] == 1 and not st)
        st, stt = plan("race", [25, 30, 35, 31], [50, 4, 3, 2])
        check("a window widens with the anchor's wait (15 at 45 s; the pair's smaller window counts)",
              stt[900]["found"] == 3 and stt[900]["window"] == 15.0)
        st, _ = plan("race", [25] * 6, [1] * 6)
        check("6 at once", [(len(g), w) for g, w in st] == [(6, "six")])
        st, stt = plan("race", [25] * 3, [61, 10, 5])
        st2, _ = plan("race", [25] * 3, [59, 10, 5])
        check("3 after 60 s (AI filling), not before", [(len(g), w) for g, w in st] == [(3, "ai_fill")] and not st2
              and stt[900]["ai_fill_in_ms"] == 0)
        st, stt = plan("race", [25] * 3, [16, 10, 5], idle=0)
        st2, stt2 = plan("race", [25] * 3, [14, 10, 5], idle=0)
        st3, _ = plan("race", [25] * 3, [16, 10, 5], idle=1)
        check("the early start: nobody else idle, after 15 s (its countdown)", [w for _, w in st] == ["early"]
              and not st2 and stt2[900]["early_start_in_ms"] == 1000 and not st3)
        st, stt = plan("race", [25] * 2, [200, 190], idle=0)
        st2, stt2 = plan("race", [25] * 2, [170, 160], idle=0)
        check("2 never for Race; the unranked offer after 3 min", not st and stt[900]["unranked_offer"]
              and not stt2[900]["unranked_offer"])
        st, _ = plan("race", [20, 21, 22, 23, 24, 25, 26], [61] * 7)
        check("7 split 4 + 3 (by mu)", sorted(len(g) for g, _ in st) == [3, 4]
              and {a.id for a in max(st, key=lambda x: len(x[0]))[0]} == {903, 904, 905, 906})
        st, _ = plan("race", [25] * 12, [1] * 12)
        check("12 as 6 + 6 at once", [(len(g), w) for g, w in st] == [(6, "six"), (6, "six")])
        st, _ = plan("freestyle", [25, 26], [1, 0])
        check("Showoff: a pair at once", [(len(g), w) for g, w in st] == [(2, "pair")])
        st, _ = plan("freestyle", [25, 26, 26], [3, 2, 1], online=4, opps={0: [901, 901, 901]})
        st2, _ = plan("freestyle", [25, 26], [3, 2], online=3, opps={0: [901, 901, 901]})
        check("Showoff's rematch cap: with 4 online the same two not a 4th time; with 3 it can't be helped",
              [sorted(a.id for a in g) for g, _ in st] == [[900, 902]] and len(st2) == 1)
        ranked_rating.RM.recent = {(Q[0].id, "race"): [0, 1], (Q[1].id, "race"): [14, 2]}
        check("the pool leaves out each rider's last 2 ranked courses (any when none is left)",
              ranked_queue.ranked_pool(Q[:2], "race") == [3, 4, 15, 16]
              and ranked_queue.ranked_pool(Q[:1], "freestyle", "bigair")
              == list(courses.EVENT_LOCATIONS["bigair"]))
        ranked_rating.RM.recent = {(Q[0].id, "race"): [0, 1], (Q[1].id, "race"): [2, 3], (Q[2].id, "race"): [4, 14],
                                   (Q[3].id, "race"): [15, 16]}
        check("the pool: all 8 when the group has ridden every one", ranked_queue.ranked_pool(Q[:4], "race") == list(
            ranked_rating.RANKED_RACE_POOL))
        ranked_rating.RM.recent = {}
        # duos (the user's answer of 2026-12-16): one unit, kept whole in a split; a match with one needs 4 humans
        Q[0].ranked_mate, Q[7].ranked_mate = Q[7], Q[0]
        st, _ = plan("race", [40, 39, 38, 37, 12, 11, 10, 9], [61] * 8)
        check("a duo matched together: 8 split 4 + 4 by mu, the duo (40 and 9) in one part, which starts with 4",
              len(st) == 2 and any({900, 907} <= {a.id for a in g} for g, _ in st)
              and sorted(len(g) for g, _ in st) == [4, 4])
        Q[7].ranked_mate, Q[2].ranked_mate = None, Q[0]
        Q[0].ranked_mate = Q[2]
        st, stt = plan("race", [25] * 3, [61, 61, 61], idle=0)
        st2, _ = plan("race", [25] * 4, [61, 61, 61, 61])
        check("a duo + 1 solo (3 humans): no start (AI fill, early start); with a 4th rider it starts",
              not st and stt[900]["ai_fill_in_ms"] == -1 and stt[900]["early_start_in_ms"] is None
              and [(len(g), w) for g, w in st2] == [(4, "ai_fill")])
        st, _ = plan("race", [25, 33, 40, 25], [5, 5, 4, 3])
        check("a duo's members needn't fit each other's window; the others fit both", not st)
        st, stt = plan("race", [25, 25, 25], [200, 200, 190], idle=0)
        Q[1].ranked_mate, Q[2].ranked_mate = None, None
        Q[0].ranked_mate, Q[1].ranked_mate = Q[1], Q[0]
        st2, stt2 = plan("race", [25, 25], [200, 200], idle=0)
        check("4 humans with a duo for the unranked offer too: none for a duo + 1 or a lone duo after 3 min",
              not st and not stt[900]["unranked_offer"] and not st2 and not stt2[900]["unranked_offer"])
        Q[1].ranked_mate = None
        Q[0].ranked_mate = Q[2].ranked_mate = None

        # 3. live ranked races (made-up server logs)
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        ranked_queue.ranked_mem_load()
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": False,
                                       "dropin": False, "dropin_heats": False, "builds": set(), "min_humans": True})
        core.ARGS.exe = os.path.join(tmp, "no-such-exe")
        check("the season: alpha, open, gate 5", ranked_rating.RM.season == "alpha"
              and ranked_rating.ranked_gate() == 5)
        check("below the queue's gate: the profile unranked (round UR: no locked state)",
              profiles.profile_json(F, None)["ranked"]["race"]["state"] == "unranked")
        try:
            ranked_queue.ranked_search(F, "race")
            check("a search below the gate: 403 locked", False)
        except core.Fail as f:
            check("a search below the gate: 403 locked", f.status == 403 and f.word == "locked")
        server_exe.SERVER_KEYS["min_humans"] = False
        ranked_rating.RM.levels[F.id] = 9
        try:
            ranked_queue.ranked_search(F, "race")
            check("an old race server: no ranked search (503)", False)
        except core.Fail as f:
            check("an old race server: no ranked search (503)", f.status == 503)
        server_exe.SERVER_KEYS["min_humans"] = True
        ranked_rating.RM.levels.pop(F.id)
        core.ARGS.ranked_level = 1
        ranked_queue.ranked_startup()
        check("--ranked-level sets the open season's gate", ranked_rating.ranked_gate() == 1)
        r1, res = run([A, B, C], 0, race_log(3, [0, 3, 1, 4, 2, 5]))
        e1 = ev(r1)
        check("a 3-human Race rated: places among the humans, outcome, placement 1 of 5",
              {aid: (x["place"], x["outcome"], x["humans"]) for aid, x in e1.items()}
              == {A.id: (1, "finished", 3), B.id: (2, "finished", 3), C.id: (3, "finished", 3)}
              and res[A.id]["ranked"] == {"ladder": "race", "season": "alpha", "rated": True}
              and row_of(res[A.id], B)["ladder"]["placement"] == {"played": 1, "of": 5}
              and row_of(res[A.id], B)["ladder"]["label"] is None and "ladder" not in res[A.id]["riders"][1])
        with records.RECORDS.mu:
            rr = records.RECORDS.db.execute("SELECT ranked, season, rated FROM races WHERE run_key = ?",
                                            (r1.run_key,)).fetchone()
            xpm = records.RECORDS.db.execute(
                "SELECT xp FROM xp_events WHERE run_key = ? AND account_id = ? AND reason = "
                "'match'", (r1.run_key, A.id)).fetchone()
        check("races: ranked, season, rated; XP as any match (round UR: 3 humans: 50 x 1.2)",
              tuple(rr) == ("race", "alpha", "ok") and xpm[0] == 60)
        check("no Race Again vote after a ranked match; every human back in the hub",
              not r1.vote_open and all(a.race is None for a in (A, B, C)))
        # the bot's share: 29 s rides its own result, 31 s counts as leaving (tied last, a leave's cooldown)
        r2, res = run([A, B, C, D], 1, race_log(4, [3, 0, 4, 1, 2, 5], bot={3: 29000}))
        r3, res3 = run([A, B, C, D], 2, race_log(4, [3, 0, 4, 1, 2, 5], bot={3: 31000}))
        e2, e3 = ev(r2), ev(r3)
        check("the bot's share: 29 s rides its result (1st), 31 s left (tied last)",
              (e2[D.id]["place"], e2[D.id]["outcome"]) == (1, "finished")
              and (e3[D.id]["place"], e3[D.id]["outcome"]) == (4, "left") and e3[A.id]["place"] == 1)
        with records.RECORDS.mu:
            pen = records.RECORDS.db.execute("SELECT kind, until - at FROM penalties WHERE account_id = ?",
                                             (D.id,)).fetchall()
            lm = records.RECORDS.db.execute("SELECT left_match FROM race_riders WHERE run_key = ? AND slot = 3",
                                            (r3.run_key,)).fetchone()[0]
            dxp = records.RECORDS.db.execute("SELECT COUNT(*) FROM xp_events WHERE run_key = ? AND account_id = ?",
                                             (r3.run_key, D.id)).fetchone()[0]
        check("a leave: 5 min cooldown, left_match, no XP", [tuple(x) for x in pen] == [("leave", 300)] and lm == 1
              and dxp == 0 and ranked_rating.RM.cooldown.get(D.id, (0,))[0] == clock[0] - 60 + 300 - 0)
        ranked_rating.RM.levels[D.id] = 9
        try:
            ranked_queue.ranked_search(D, "showoff")
            check("a leave's cooldown covers the other ladder", False)
        except core.Fail as f:
            check("a leave's cooldown covers the other ladder (409 cooldown, until)", f.status == 409
                  and f.word == "cooldown" and f.extra.get("until"))
        r4, _ = run([A, B, C, D], 3, race_log(4, [0, 1, 2, 3, 4, 5]))
        r5, res5 = run([A, B, C, D], 4, race_log(4, [0, 1, 2, 3, 4, 5]))
        la = row_of(res5[A.id], A)["ladder"]
        xa = rating(A)
        pa = ranked_rating.season_params(None)
        check("placement at the 5th: RP = target(mu - sigma / 2) rounded, placed_now; D still placing",
              xa["placed"] == 1 and xa["matches"] == 5 and la["placed_now"] and la["label"] is not None
              and xa["rp"] == int(round(min(1200.0, ranked_rating.rp_target(xa["mu"], xa["sigma"], pa, 0.5))))
              and rating(D)["placed"] == 0 and row_of(res5[A.id], D)["ladder"]["placement"] == {"played": 4, "of": 5})
        # a no-show in a 4-human Race: it runs, the 3 others rated; the no-show's cooldown and -20 (placed)
        rp_a = rating(A)["rp"]
        r6, res6 = run([A, B, C, D], 0, race_log(4, [1, 2, 3, 4, 5, 0], ns=(0,)))
        e6 = ev(r6)
        with records.RECORDS.mu:
            pa6 = records.RECORDS.db.execute(
                "SELECT kind, rp, until - at FROM penalties WHERE account_id = ? AND run_key = ?",
                (A.id, r6.run_key)).fetchone()
            ns6 = records.RECORDS.db.execute("SELECT no_show FROM race_riders WHERE run_key = ? AND slot = 0",
                                             (r6.run_key,)).fetchone()[0]
        check("a no-show in a 4-human Race: runs, 3 rated, no-show flagged, cooldown, -20 RP",
              set(e6) == {B.id, C.id, D.id} and res6[B.id]["ranked"]["rated"] is True and ns6 == 1
              and tuple(pa6) == ("no_show", -20, 300) and rating(A)["rp"] == rp_a - 20
              and row_of(res6[B.id], A)["ladder"] == {"no_show": True, "change": -20, "rp": rp_a - 20})
        # round R5C: the no-show is no human for the others' XP: 3 humans (x1.2), B beat 2 (C, D), not 3
        with records.RECORDS.mu:
            xb6 = {x[0]: x[1] for x in records.RECORDS.db.execute(
                "SELECT reason, xp FROM xp_events WHERE run_key = ? AND "
                "account_id = ?", (r6.run_key, B.id))}
            xa6 = records.RECORDS.db.execute("SELECT COUNT(*) FROM xp_events WHERE run_key = ? AND account_id = ?",
                                             (r6.run_key, A.id)).fetchone()[0]
        check("a no-show in a 4-human Race: no human in the others' XP (x1.2; B beat 2) and no XP of its own",
              xb6.get("ride") == 80 and xb6.get("beat") == 24 and xb6.get("win") == 20 and xb6.get("match") == 60
              and xa6 == 0)
        # a 3-human Race with a no-show: called off, the others back at the front of the queue with their wait
        E.events = queue.Queue()
        core.S.queue[:] = [(F, 500.0)]
        F.ticket, F.queue_key = 77, ("ranked", "", "race")
        r7, res7 = run([B, C, E], 1, build + no_show(2) + "[net] server: 2 of 3 players at the go; a ranked match "
                       "needs 3: it is called off\n", called=True, joined={B.id: 100.0, C.id: 200.0, E.id: 300.0})
        with records.RECORDS.mu:
            e7 = records.RECORDS.db.execute("SELECT COUNT(*) FROM rating_events WHERE run_key = ?",
                                            (r7.run_key,)).fetchone()
            pe7 = records.RECORDS.db.execute("SELECT kind, rp FROM penalties WHERE run_key = ?",
                                             (r7.run_key,)).fetchall()
        check("a 3-human Race with a no-show: called off, nobody rated, the no-show's cooldown (unplaced: no RP)",
              r7.results["outcome"] == "called_off" and e7[0] == 0 and [tuple(x) for x in pe7] == [("no_show", 0)]
              and res7[B.id]["ranked"] == {"ladder": "race", "season": "alpha", "rated": False, "why": "called off"}
              and E.id in ranked_rating.RM.cooldown and ranked_rating.RM.cooldown[E.id][1] == "no_show")
        check("called off: the others back at the front of the ranked queue, keeping their search time",
              [(a.name, j) for a, j in core.S.queue] == [("Rank_B", 100.0), ("Rank_C", 200.0), ("Rank_F", 500.0)]
              and B.ticket and B.queue_key == ("ranked", "", "race") and not E.ticket)
        core.S.queue[:] = []
        for a in accs:
            a.ticket = None
        # Showoff: called off for a no-show; then a win, a leaver who loses whatever the score, a draw
        so = "[race] race 1 format showoff: event slopestyle, location 5, outcome {o}, winner {w}; 0: score {a}, " \
             "dnf {da}, auto {aa}, bot_ticks 0, spells 0; 1: score {b}, dnf {db}, auto {ab}, bot_ticks 0, spells 0\n"

        def show(a, b, da=0, db=0, aa=0, ab=0, o="win", w=0):
            pl = (1, 2) if w == 0 else (2, 1)
            return (so.format(o=o, w=w, a=a, b=b, da=da, db=db, aa=aa, ab=ab)
                    + standings([(0, pl[0], a, not da), (1, pl[1], b, not db)]))
        r8, res8 = run([B, C], 5, build + no_show(1) + "[net] server: 1 of 2 players at the go; a ranked match "
                       "needs 2: it is called off\n", ranked="showoff", called=True, mode=1, fmt="showoff",
                       joined={B.id: 50.0})
        check("a Showoff with a no-show: called off, the other back in the Showoff queue",
              r8.results["outcome"] == "called_off" and [a.name for a, _ in core.S.queue] == ["Rank_B"]
              and B.queue_key == ("ranked", "", "freestyle"))
        core.S.queue[:] = []
        B.ticket = None
        r9, _ = run([B, C], 5, show(5000, 3000), ranked="showoff", mode=1, fmt="showoff")
        r10, _ = run([B, C], 6, show(2000, 9000, ab=1, o="win", w=1), ranked="showoff", mode=1, fmt="showoff")
        r11, _ = run([B, C], 7, show(0, 0, da=1, db=1, o="draw", w=-1), ranked="showoff", mode=1, fmt="showoff")
        e9, e10, e11 = ev(r9), ev(r10), ev(r11)
        check("Showoff: the higher score wins; a rider on AUTO at the end loses; both DNF a draw",
              (e9[B.id]["outcome"], e9[C.id]["outcome"]) == ("win", "loss")
              and (e10[B.id]["outcome"], e10[C.id]["outcome"]) == ("win", "loss")
              and (e11[B.id]["place"], e11[C.id]["place"], e11[B.id]["outcome"]) == (1, 1, "draw")
              and rating(B, "freestyle")["matches"] == 3 and rating(B, "freestyle")["wins"] == 2)
        # 4. a replay of unchanged inputs gives the live numbers
        live = snap()
        say = []
        n = ranked_rating.ranked_replay(records.RECORDS, "alpha", say=say.append)
        check(f"a replay equals the live ratings ({n} changed)", n == 0 and snap() == live)
        # 5. a void survives a replay (and its undo restores the live numbers); an XP-only void
        v, changed, season = ranked_queue.ranked_void(r2.run_key, 0, "test", "a test void")
        voided = snap()
        with records.RECORDS.mu:
            xv = records.RECORDS.db.execute("SELECT MIN(voided) FROM xp_events WHERE run_key = ?",
                                            (r2.run_key,)).fetchone()
            nul = records.RECORDS.db.execute("SELECT COUNT(*) FROM rating_events WHERE run_key = ? AND mu1 IS NULL",
                                             (r2.run_key,)).fetchone()
            mod = records.RECORDS.db.execute("SELECT action FROM mod_log ORDER BY id DESC LIMIT 1").fetchone()
        check("a void: replayed, the match's numbers cleared, its XP voided, logged", changed and season == "alpha"
              and voided != live and nul[0] == 4 and xv[0] == 1 and mod[0] == "void" and v["kind"] == "match")
        ranked_rating.ranked_replay(records.RECORDS, "alpha", say=lambda s: None)
        check("a void survives a replay", snap() == voided
              and not ranked_queue.ranked_void(r2.run_key, 0, "test", "again")[1])
        ranked_queue.ranked_void(r2.run_key, 0, "test", "undo", undo=True)
        check("an undone void: the live numbers again", snap() == live)
        xa0 = levels.xp_total(records.RECORDS.db, A.id)
        ranked_queue.ranked_void(r4.run_key, A.id, "test", "one rider's XP")
        check("an XP-only void: that rider's XP, no rating change", snap() == live
              and levels.xp_total(records.RECORDS.db, A.id) < xa0 and levels.xp_total(records.RECORDS.db, B.id) > 0)
        ranked_queue.ranked_void(r4.run_key, A.id, "test", "undo", undo=True)
        # 6. the reads: the profile's ranks, the ladder, the internal mirror; repeats
        pj = profiles.profile_json(A, B.id)
        rk = pj["ranked"]["race"]
        check("profile: placed A's race ladder (label, rp, division, placement 5/5, peak), trick unranked",
              rk["state"] == "ranked" and rk["rp"] == rating(A)["rp"] and rk["placement"] == {"played": 5, "of": 5}
              and rk["label"] == ranked_rating.rank_label(rk["rp"], P0) and rk["peak"]["rp"] >= rk["rp"]
              and pj["ranked"]["freestyle"]["state"] == "unranked" and pj["ranked"]["season"]["riders"]["race"] == 4)
        rev = records.RECORDS.db.execute(
            "SELECT run_key, rp1 - rp0, rp_place, rp_catch_up, account_id FROM rating_events "
                                "WHERE rp0 IS NOT NULL AND rp1 IS NOT NULL ORDER BY at DESC, id DESC LIMIT 1"
                                ).fetchone()
        own = profiles.profile_json(core.S.accounts[rev[4]], rev[4], private=True)
        line = [x for x in own["recent"] if x["run_key"] == rev[0]]
        keep_cd = ranked_rating.RM.cooldown.get(A.id)
        ranked_rating.RM.cooldown[A.id] = (time.time() + 60, "left")
        cdj = profiles.profile_json(A, A.id, private=True)["private"]["cooldowns"]
        ranked_rating.RM.cooldown.pop(A.id)
        if keep_cd is not None:
            ranked_rating.RM.cooldown[A.id] = keep_cd
        check("profile: the recent line's RP change (place + catch-up); the rider's own cooldown", line
              and (line[0]["rp_change"], line[0]["rp_place"], line[0]["rp_catch_up"]) == tuple(rev[1:4])
              and cdj is not None and cdj["reason"] == "left")
        pb_ = profiles.profile_json(B, None)
        check("profile: a placing rider (Showoff 3 of 5)", pb_["ranked"]["freestyle"]["state"] == "placement"
              and pb_["ranked"]["freestyle"]["placement"] == {"played": 3, "of": 5})
        pl_ = sorted(x["placement"]["played"] for x in profiles.profile_json(B, B.id, private=True)["recent"]
                     if x["ranked"] == "freestyle" and x["placement"] is not None and x["placement"]["of"] == 5)
        pa_ = [x for x in own["recent"] if x["ranked"] and x["rp_change"] is not None]
        check("profile: the recent placement matches' numbers (round R5A: Placement 1-3 / 5; none on rated ones)",
              pl_ == [1, 2, 3] and pa_ and all(x["placement"] is None for x in pa_))
        lj = ranked_queue.ranked_ladder_json("race", viewer=C.id)
        check("the ladder: placed riders by RP, you, few, no account id", lj["total"] == 4 and lj["few"]
              and [x["place"] for x in lj["rows"]] == [1, 2, 3, 4] and sum(x["you"] for x in lj["rows"]) == 1
              and all(set(x) == {"place", "name", "deleted", "label", "rp", "matches", "wins", "you", "look"}
                      for x in lj["rows"]) and lj["rows"][0]["rp"] >= lj["rows"][-1]["rp"]
              and str(A.id) not in json.dumps(lj))
        check("the ladder: around, paging", len(ranked_queue.ranked_ladder_json("race", around=B.id)["around"]) >= 3
              and ranked_queue.ranked_ladder_json("race", viewer=C.id, page=2, limit=2)["rows"] == lj["rows"][2:])
        for bad in (lambda: ranked_queue.ranked_ladder_json("race", season="nope"),
                    lambda: ranked_queue.ranked_ladder_json("jam"),
                    lambda: profiles.profile_json(A, None, season="nope")):
            try:
                bad()
                check("404 for an unknown season or ladder", False)
            except core.Fail as f:
                check("404 for an unknown season or ladder", f.status == 404)
        A.banned = "test"
        check("a banned rider leaves the ladder", ranked_queue.ranked_ladder_json("race")["total"] == 3
              and profiles.profile_json(A, None)["ranked"] is None)
        A.banned = ""
        tag = (lambda o: (200, o, {}))
        got = internal_api.internal_reads(["ranked", "race"], internal_api.Query(f"viewer={C.id}"), tag)
        check("the internal mirror of the ladder", got[0] == 200 and got[1] == lj)
        who = {"actor": "1", "reason": "test", "rid": ""}
        w1 = internal_api.internal_writes("POST", ["races", r9.run_key, "void"], {}, who, "/i/v1/x")
        w2 = internal_api.internal_writes("POST", ["races", r9.run_key, "void"], {}, who, "/i/v1/x")
        w3 = internal_api.internal_writes("POST", ["races", r9.run_key, "void"], {"undo": True}, who, "/i/v1/x")
        check("the internal void: changed, then no change; undo", w1[1]["changed"] and not w2[1]["changed"]
              and w1[1]["replayed"] == "alpha" and w1[1]["void"]["actor"] == "web:1" and w3[1]["changed"]
              and snap() == live)
        try:
            internal_api.internal_writes("POST", ["races", "nope", "void"], {}, who, "/i/v1/x")
            check("void: 404 for an unknown race", False)
        except core.Fail as f:
            check("void: 404 for an unknown race", f.status == 404)
        rep = ranked_queue.ranked_repeats(3)
        check("ranked repeats: the same order 3 times in a row", [(lad, o, k) for lad, o, k, _ in rep]
              == [("race", [A.id, B.id, C.id, D.id], 3)] and not ranked_queue.ranked_repeats(4))
        check("admin: ranked show / repeats / replay --dry-run", "Rank_A:" in admin.adm_ranked(["show", "Rank_A"], "")
              and "Rank_A > Rank_B" in admin.adm_ranked(["repeats", "2"], "")
              and "0 rider ladder(s) changed" in admin.adm_ranked(["replay", "alpha", "--dry-run"], ""))
        ex = internal_api.export_json(A)["export"]
        check("the export: ratings and rating events", len(ex["ratings"]) == 1 and len(ex["rating_events"]) == 5
              and "account_id" not in ex["ratings"][0])
        # 7. a deleted rider's opponents are unchanged by a replay
        before = [x for x in snap()[0] if x[0] != D.id]
        accounts.account_delete(D)
        ranked_rating.ranked_replay(records.RECORDS, "alpha", say=lambda s: None)
        with records.RECORDS.mu:
            gone = records.RECORDS.db.execute("SELECT (SELECT COUNT(*) FROM ratings WHERE account_id = ?) + (SELECT COUNT(*) "
                                              "FROM rating_events WHERE account_id = ?)", (D.id, D.id)).fetchone()[0]
            kept = records.RECORDS.db.execute("SELECT COUNT(*) FROM race_riders WHERE account_id = ?",
                                              (D.id,)).fetchone()[0]
        check("deletion: its ranks go, its races stay; its opponents unchanged by a replay",
              snap()[0] == before and gone == 0 and kept == 5)
        # 8. seasons: a new epoch with `new` (the soft reset, placement 3), ?season=, then `carry`
        a_alpha = rating(A)
        core.ARGS.ranked_season = "new"
        records.RECORDS.db.close()
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "beta", "Beta")
        ranked_queue.ranked_mem_load()
        with records.RECORDS.mu:
            seas = [tuple(x) for x in records.RECORDS.db.execute(
                "SELECT id, ended_at IS NULL, carried_from FROM seasons "
                "ORDER BY started_at")]
            pr = ranked_rating.season_params(
                records.RECORDS.db.execute("SELECT params FROM seasons WHERE id = 'beta'").fetchone()[0])
            fin, _ = ranked_rating.ranked_run(records.RECORDS.db, "alpha")
        mus = [x.mu for (_, lad), x in fin.items() if lad == "race" and x.placed]     # (the deleted rider's too)
        m = sum(mus) / len(mus)
        a_beta = rating(A, season="beta")
        check("a new season: alpha closed, beta carried from it", seas == [("alpha", 0, None), ("beta", 1, "alpha")]
              and ranked_rating.RM.season == "beta")
        check("the soft reset: mu toward the ladder's mean, sigma at least 4, RP 0, the mapping re-centred",
              near(a_beta["mu"], m + 0.75 * (a_alpha["mu"] - m)) and a_beta["sigma"] == max(a_alpha["sigma"], 4.0)
              and a_beta["rp"] == 0 and a_beta["placed"] == 0 and a_beta["matches"] == 0
              and near(pr["mu_at_0_ladder"]["race"], m - 18.75))
        pjb = profiles.profile_json(A, A.id, private=True)
        pja = profiles.profile_json(A, A.id, private=True, season="alpha")
        check("profiles by season: beta unranked, alpha's final rank and the history",
              pjb["ranked"]["race"]["state"] == "unranked" and pja["ranked"]["race"]["state"] == "ranked"
              and [s["id"] for s in pjb["ranked"]["seasons"]] == ["alpha", "beta"]
              and pjb["ranked"]["seasons"][0]["race"]["final"] == pja["ranked"]["race"]["label"])
        rb, resb = run([A, B, C], 3, race_log(3, [0, 1, 2, 3, 4, 5]))
        check("after a soft reset: placement 3 for a rider placed then", row_of(resb[A.id], A)["ladder"]["placement"]
              == {"played": 1, "of": 3} and rb.season == "beta")
        live_b = snap("beta")
        check("a replay of the new season (its start the soft reset of alpha walked again)",
              ranked_rating.ranked_replay(records.RECORDS, "beta", say=lambda s: None) == 0 and snap("beta") == live_b)
        core.ARGS.ranked_season = "carry"
        records.RECORDS.db.close()
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "gamma")
        with records.RECORDS.mu:
            g = records.RECORDS.db.execute("SELECT season FROM epochs WHERE id = 'gamma'").fetchone()[0]
            ob = records.RECORDS.db.execute("SELECT ended_at IS NULL FROM seasons WHERE id = 'beta'").fetchone()[0]
        check("carry: a new epoch counts toward the open season", g == "beta" and ob == 1)
        core.ARGS.ranked_season = "new"
        records.RECORDS.db.close()
        # 9. Champion's gate in a 3-rider ladder: at Champion's RP with 2 opponents, Diamond III
        records.RECORDS = records.Records(os.path.join(tmp, "gate.db"), "alpha")
        ranked_queue.ranked_mem_load()
        with records.RECORDS.mu, records.RECORDS.tx():
            for a, rp in ((A, 1495), (B, 900), (C, 800)):
                records.RECORDS.db.execute(
                    "INSERT INTO ratings VALUES (?, 'race', 'alpha', ?, 1.8, ?, 1, 25, 10, 2, ?, ?, ?)",
                    (a.id, 45.0 if a is A else 40.0, rp, rp, clock[0], clock[0]))
        rg, resg = run([A, B, C], 0, race_log(3, [0, 1, 2, 3, 4, 5]))
        lg = row_of(resg[B.id], A)["ladder"]
        rk = profiles.profile_json(A, None)["ranked"]["race"]
        check("Champion's gate, 3 riders: Champion's RP shows Diamond III, the gate's count",
              lg["rp"] >= 1500 and lg["label"] == "Diamond III" and rk["label"] == "Diamond III"
              and rk["champion_gate"]["opponents"] == 2 and rk["champion_gate"]["of"] == 8 and rk["in_division"] == 100
              and ranked_queue.ranked_ladder_json("race")["rows"][0]["label"] == "Diamond III")
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute("UPDATE ratings SET opponents = 8 WHERE account_id = ?", (A.id,))
        rk = profiles.profile_json(A, None)["ranked"]["race"]
        check("past the gate: Champion, numbered", rk["label"] == "Champion" and rk["champion_place"] == 1
              and rk["tier"] == "champion"
              and ranked_queue.ranked_ladder_json("race")["rows"][0]["label"] == "Champion #1")
        # 9b. duos: the group entry (too far apart, Showoff solo), one ticket; the no-show rule with a duo
        ranked_rating.RM.cooldown.clear()
        core.S.queue[:] = []
        for a in accs:
            a.ticket, a.race, a.ranked_mate = None, None, None
        ranked_rating.RM.rp[(B.id, "race")], ranked_rating.RM.rp[(C.id, "race")] = 900, 1250
        refused = []

        def refuse(grp, lad="race"):
            try:
                ranked_queue.ranked_search_group(grp, lad)
                refused.append(None)
            except core.Fail as f:
                refused.append((f.status, f.word, f.extra, f.message))
        refuse([B, C])
        refuse([D, F], "showoff")
        refuse([B, C, D])
        ranked_rating.RM.rp[(C.id, "race")] = 1150
        ranked_rating.RM.cooldown[C.id] = (time.time() + 900, "left")
        refuse([B, C])
        ranked_rating.RM.cooldown.pop(C.id)
        lv, ranked_rating.RM.levels[C.id] = ranked_rating.RM.levels.get(C.id), 0
        refuse([B, C])
        if lv is None:
            ranked_rating.RM.levels.pop(C.id)
        else:
            ranked_rating.RM.levels[C.id] = lv
        C.build = "0.8.3-alpha+12345678"
        refuse([B, C])
        C.build = ""
        check("a duo refused: too far apart (350 RP > 300; the gap not shown), a Showoff duo, a group of 3",
              [r[:3] for r in refused[:3]] == [(409, "too_far", {"limit": 300}), (400, "solo_only", {}),
                                               (400, "bad_request", {})] and not core.S.queue)
        check("the partner's checks name the check, nothing of the partner's: a cooldown (no end), the level, a build",
              [r[:3] for r in refused[3:]] == [(409, "partner_cooldown", {}), (409, "partner_locked", {}),
                                               (409, "partner_build", {})]
              and not any(ch.isdigit() for r in refused[3:] for ch in r[3]) and not core.S.queue)
        ranked_rating.RM.rp[(C.id, "race")] = 1150
        ranked_rating.RM.rp.pop((D.id, "race"), None)
        q = ranked_queue.ranked_search_group([B, C], "race")
        check("a duo: one ticket, each the other's mate, queue.status says duo; a new rider's provisional RP 583",
              B.ticket and B.ticket == C.ticket and B.ranked_mate is C and C.ranked_mate is B and q["queue"]["duo"]
              and len(core.S.queue) == 2 and ranked_queue.ranked_duo_rp(types.SimpleNamespace(id=999999)) == 583)
        core.S.queue.append((D, time.monotonic()))
        D.ticket, D.queue_key = 91, ("ranked", "", "race")
        ents, mu_, _, _, _ = ranked_queue.ranked_queue_ctx("race")
        st, _ = ranked_queue.ranked_plan("race", ents, time.monotonic() + 61, mu_, 0, 4, lambda a: [], 60.0)
        core.S.queue.append((F, time.monotonic()))
        F.ticket, F.queue_key = 92, ("ranked", "", "race")
        ents, mu_, _, _, _ = ranked_queue.ranked_queue_ctx("race")
        st2, _ = ranked_queue.ranked_plan("race", ents, time.monotonic() + 61, mu_, 0, 4, lambda a: [], 60.0)
        check("live: the duo + 1 never starts; + a 4th it does", not st and len(st2) == 1
              and set(st2[0][0]) == {B, C, D, F})
        core.S.queue[:] = []
        for a in accs:
            a.ticket = None
        for a in (B, C, E):
            a.events = queue.Queue()
        core.S.queue[:] = []
        for a in accs:
            a.ticket = None
        ranked_queue.ranked_search_group([B, C], "race")
        ranked_queue.ranked_search(E, "race")
        core.S.queue[:] = [e for e in core.S.queue if e[0] is not C]
        C.ticket = None
        split = ranked_queue.ranked_duo_split()  # (round SF: not `out`, the captured output the failure prints)
        told = []
        while not B.events.empty():
            told.append(B.events.get())
        check("the duo is one entry: one leaves, the other leaves too and is told (duo_left); a solo stays",
              split == [B] and [a for a, _ in core.S.queue] == [E] and not B.ticket and B.ranked_mate is None
              and any(k == "queue.status" and d["queue"].get("reason") == "duo_left" for k, d in told))
        core.S.queue[:] = []
        for a in accs:
            a.ticket = None
        r8, _ = run([B, C, D, F], 2, build + no_show(3) + "[net] server: 3 of 4 players at the go; a ranked match "
                    "needs 4: it is called off\n", called=True, duos=[(B.id, C.id)],
                    joined={B.id: 10.0, C.id: 10.0, D.id: 20.0, F.id: 30.0})
        check("a duo's match: min_humans 4 in the descriptor; 3 left at the go: called off, the duo back as one",
              "min_humans 4" in r8.descriptor() and r8.results["outcome"] == "called_off"
              and [(a.name, j) for a, j in core.S.queue] == [("Rank_B", 10.0), ("Rank_C", 10.0), ("Rank_D", 20.0)]
              and B.ticket == C.ticket and B.ranked_mate is C and not F.ticket and F.id in ranked_rating.RM.cooldown)
        core.S.queue[:] = []
        for a in accs:
            a.ticket, a.ranked_mate = None, None
        r9b, res9b = run([B, C, D, E, A], 3, race_log(5, [0, 1, 2, 3, 4, 5], ns=(4,)), duos=[(B.id, C.id)])
        check("a duo's match with a solo no-show and 4 left: it runs, the 4 rated",
              res9b[B.id]["ranked"]["rated"] is True and len(ev(r9b)) == 4 and A.id not in ev(r9b))
        records.RECORDS.db.close()
        records.RECORDS = None
        # 10. a made-up season through hub_bots.py on loopback (a stand-in race server deciding the places)
        time.time = real_time
        core.S = core.State()
        records.RECORDS = records.Records(os.path.join(tmp, "loop.db"), "alpha")
        fake = os.path.join(tmp, "fake_server.py")
        with open(fake, "w") as f:
            f.write(test_rated.FAKE_RANKED_SERVER)
        exe = os.path.join(tmp, "ssx3_server")
        with open(exe, "wb") as f:
            f.write(b"stand-in exe: " + server_exe.MIN_HUMANS_MARK + b"\n")
        server_exe.SERVER_KEYS.clear()
        core.ARGS.exe, core.ARGS.runs, core.ARGS.ranked_level, core.ARGS.ai_fill = exe, os.path.join(tmp,
                                                                                                     "runs"), 1, 60.0
        os.makedirs(core.ARGS.runs, exist_ok=True)
        races.MATCH_FOUND_S = 0.1
        ranked_queue.RANKED_WINDOW = ranked_queue.RANKED_WINDOW[:3] + (0.0,)  # (the windows open at once: the six ride
                                                                              # together each time)

        def launch(self):
            open(self.env["SSX3_CTL"], "w").close()
            with open(self.log_path, "wb") as err:
                self.proc = subprocess.Popen([sys.executable, "-I", fake], env=self.env, stdout=subprocess.DEVNULL,
                                             stderr=err, stdin=subprocess.DEVNULL)
        races.Race.launch = launch
        ranked_queue.ranked_startup()
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        stop = threading.Event()

        def ticker():
            while not stop.is_set():
                time.sleep(0.2)
                with core.LOCK:
                    matchmaking.queue_step()
        threading.Thread(target=ticker, daemon=True).start()
        bots = os.path.join(core.HERE, "hub_bots.py")
        roles = ",".join(f"Bot_{c}" for c in "ABCDEF")
        with open(os.path.join(tmp, "bots.log"), "w") as blog:
            bp = subprocess.Popen([sys.executable, bots, "--hub", f"http://127.0.0.1:{port}", "--roles", roles,
                                   "--ranked", "race", "--matches", "5", "--delay", "0", "--gap", "0.1",
                                   "--stop", os.path.join(tmp, "bots.stop")], stdout=blog, stderr=subprocess.STDOUT)
            try:
                bp.wait(timeout=120)
            except subprocess.TimeoutExpired:
                open(os.path.join(tmp, "bots.stop"), "w").close()
                try:
                    bp.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    bp.kill()
                    bp.wait()
        bout = open(os.path.join(tmp, "bots.log")).read()
        stop.set()
        for _ in range(40):                     # (the last race's server and rating)
            with core.LOCK:
                if all(r.state == "done" for r in core.S.races.values()):
                    break
            time.sleep(0.25)
        with records.RECORDS.mu:
            nr = records.RECORDS.db.execute("SELECT COUNT(*) FROM races WHERE ranked = 'race' AND rated = 'ok'").fetchone()[0]
            mts = [x[0] for x in records.RECORDS.db.execute("SELECT matches FROM ratings WHERE season = 'alpha'")]
        check(f"a made-up season through hub_bots.py: 5 rated 6-human races, every bot placed ({nr}, {mts})",
              "every bot rode 5 rated match(es)" in bout and nr == 5 and mts == [5] * 6)
        req = urllib.request.Request(f"http://127.0.0.1:{port}/v1/ranked/race")
        with urllib.request.urlopen(req, timeout=5) as resp:
            lad = json.loads(resp.read())
        check("GET /v1/ranked/race: 6 placed riders, few, no account id", lad["total"] == 6 and lad["few"]
              and sorted(x["name"] for x in lad["rows"]) == [f"Bot_{c}" for c in "ABCDEF"]
              and all(set(x) == {"place", "name", "deleted", "label", "rp", "matches", "wins", "you", "look"}
                      for x in lad["rows"]))
        live = snap()
        said = []
        check("the loopback season: a replay equals the live ratings",
              ranked_rating.ranked_replay(records.RECORDS, "alpha", say=said.append) == 0 and snap() == live)
        if fails and fails[-1].startswith("the loopback season"):   # (round SF: the evidence, the races' order)
            with records.RECORDS.mu:
                ends = records.RECORDS.db.execute(
                    "SELECT run_key, ended_at FROM races ORDER BY ended_at, run_key").fetchall()
            fails[-1] += " (races by ended_at: " + ", ".join(f"{k.split('_')[0]} {t:.3f}" for k, t in ends) + "; " \
                + "; ".join(x for x in said if not x.endswith("unchanged")) + ")"
        httpd.shutdown()
        httpd.server_close()
        if fails:
            print(bout[-2000:])
        records.RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout, time.time = real, real_time
        records.RECORDS, core.ARGS.rate, core.ARGS.crash_dir = None, rate, crash
        core.ARGS.exe, core.ARGS.runs, core.ARGS.ranked_level, core.ARGS.ranked_season, core.ARGS.ai_fill = saved[:5]
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(saved[5])
        races.MATCH_FOUND_S, races.Race.launch, ranked_queue.RANKED_WINDOW = saved[6], saved[7], saved[8]
        ranked_rating.RM.__init__()
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("ranked self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"ranked self-test: {'OK' if not fails else 'FAILED'} (the maths, the queue, live ranked races, no-shows "
          "and call-offs, Showoff, replay, voids, deletion, the reads, repeats, seasons, Champion's gate, a season "
          "through hub_bots.py)")
    return 1 if fails else 0
