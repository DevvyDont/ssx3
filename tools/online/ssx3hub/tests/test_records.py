"""The records file and the leaderboards."""
import http.server
import json
import os
import queue
import re
import shutil
import sys
import tempfile
import threading
import types
import urllib.error
import urllib.parse
import urllib.request

from .. import accounts, admin, core, http_server, internal_api, levels, races, records, signin


def records_self_test():
    """Round LB1 (fork issue #20): the records end to end, on a temporary file: races from made-up server logs (the
    lines pc/net writes) through Race.record_heats / finish; eligibility (DNF, AUTO, Free Ride, a test race and a
    0-point run left out; a match's heats each a run; round LE: contact off, any AI count and Showoff counted, a
    Showoff's rows `format` showoff; the format derived, the file still schema 2); each account's best; the badges in
    race.results (L2);
    epochs; the API v1 (public reads, around=me, /v1/me/records, paging, the ETag, the errors; no account id in any
    reply; the current name, "Deleted rider"); moderation (a run, an account on a board, restore; the log); the
    consistent copy; the offline dump."""
    import io
    import types
    core.S = core.State()
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.test_force_event = None, "", "", False, None
    rate, core.ARGS.rate = core.ARGS.rate, (1000.0, 1000.0)
    tmp = tempfile.mkdtemp(prefix="ssx3_records_test_")
    out, real = io.StringIO(), sys.stdout
    fails = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = []
    for i, name in enumerate(["Rider_A", "Rider_B", "Rider_C", "Rider_D"]):
        a = accounts.Account(9100001 + i, name, "email")
        core.S.accounts[a.id] = a
        accs.append(a)
    A, B, C, D = accs
    lobby = types.SimpleNamespace(code="LB1TST", host=A, settings={"empty_slots": 0})
    build = "[build] ALPHA 0.5.0 (0123abcd), build id 0.5.0-alpha+0123abcd\n"

    def cross(slot, tick, bot=False):
        return (f"[net] server: slot {slot} crossed the finish line at race tick {tick} "
                f"(the {'bot' if bot else 'player'} driving; the bot drove {900 if bot else 0} ticks)\n")

    def race(humans, loc, text, rules=None, mode=0, lb=lobby):
        track = {"pack": -1, "location": loc, "engine": "", "title": f"loc {loc}", "mode": mode}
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
        r.record_heats()
        r.finish()
        got = {}
        for a in humans:
            while not a.events.empty():
                kind, data = a.events.get()
                if kind == "race.results":
                    got[a.id] = data["results"]
            a.race = a.events = None
        return r, got

    def standings(rows, chars):
        return ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{s}: place {p}, score {v}{'' if fin else ' (did not finish)'}" for s, p, v, fin in rows) + "\n"
            + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {c}" for s, c in chars) + "\n")

    def board_runs(board):
        with records.RECORDS.mu:
            return records.RECORDS.db.execute("SELECT account_id, value, heat FROM runs WHERE board = ? ORDER BY id",
                                              (board,)).fetchall()

    sys.stdout = out
    try:
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        check("catalogue: Snow Jam's race board", records.BOARDS.get("race-ara1", {}).get("kind") == "time_ms")
        check("catalogue: no Showoff or Free Ride board",
              not [b for b in records.BOARDS if "showoff" in b or "freeride" in b])
        check("catalogue: Big Air Jam, Peak 1 Race", "bigair-aba1" in records.BOARDS
              and "peakrace-abc1" in records.BOARDS
              and records.BOARDS["peakrace-abc1"]["name"] == "Peak 1 Race")
        # 1. a race (A, B humans + 4 AI): A finishes as itself, B's finish the bot's (AUTO); AI never recorded
        txt = cross(0, 7000) + cross(1, 7060, bot=True) + standings(
            [(0, 1, 7000, 1), (1, 2, 7060, 1), (2, 3, 7100, 1), (3, 4, 7200, 1), (4, 5, 7300, 1), (5, 6, 0, 0)],
            [(0, 4), (1, 0), (2, 8), (3, 5), (4, 9), (5, 6)])
        r1, res = race([A, B], 0, txt)
        runs = board_runs("race-ara1")
        check("race: one run (A's; B AUTO, AI left out)", [(x[0], x[1]) for x in runs] == [(A.id, 7000 * 1000 // 60)])
        ra = next((x for x in res.get(A.id, {}).get("riders", []) if x["id"] == A.id), {})
        rb = next((x for x in res.get(A.id, {}).get("riders", []) if x["id"] == B.id), {})
        check("badges: A new best #1", ra.get("new_best") is True and ra.get("rank") == 1 and ra.get("best") == 116666)
        check("badges: none for B (AUTO)", "rank" not in rb)
        check("results: the board", res.get(A.id, {}).get("board") == {"id": "race-ara1", "kind": "time_ms",
                                                                         "epoch": "alpha"})
        with records.RECORDS.mu:
            riders = records.RECORDS.db.execute("SELECT COUNT(*), SUM(account_id IS NULL) FROM race_riders WHERE run_key = ?",
                                                (r1.run_key,)).fetchone()
            row = records.RECORDS.db.execute("SELECT outcome, board, build, humans, ai FROM races WHERE run_key = ?",
                                             (r1.run_key,)).fetchone()
        check("race: every rider kept (4 AI)", tuple(riders) == (6, 4))
        check("race: its row", row is not None
              and tuple(row) == ("finished", "race-ara1", "0.5.0-alpha+0123abcd", 2, 4))
        # 2. again: A slower (no new best), C faster (#1), B as itself (#3 of 3); then A faster than C
        _, res = race([A, B, C], 0, cross(0, 7200) + cross(1, 7600) + cross(2, 6900) + standings(
            [(2, 1, 6900, 1), (0, 2, 7200, 1), (1, 3, 7600, 1), (3, 4, 7700, 1), (4, 5, 7800, 1), (5, 6, 7900, 1)],
            [(0, 4), (1, 0), (2, 8), (3, 5), (4, 9), (5, 6)]))
        rows = {x["id"]: x for x in res.get(A.id, {}).get("riders", [])}
        check("best: A's stays (not new), now #2", rows.get(A.id, {}).get("new_best") is False
              and rows.get(A.id, {}).get("rank") == 2 and rows.get(A.id, {}).get("best") == 116666)
        check("best: C new #1, B #3", rows.get(C.id, {}).get("rank") == 1 and rows.get(C.id, {}).get("new_best")
              and rows.get(B.id, {}).get("rank") == 3)
        _, res = race([A], 0, cross(0, 6800) + standings([(0, 1, 6800, 1)] + [(s, s + 1, 7000 + s, 1)
                                                                               for s in range(1, 6)],
                                                          [(s, s) for s in range(6)]))
        ra = res.get(A.id, {}).get("riders", [{}])[0]
        check("best: A (1 human + AI) new #1", ra.get("new_best") is True and ra.get("rank") == 1)
        # 3. the excluded: a DNF, Free Ride, a test race. Round LE (the user, 2026-12-11): every other online run counts
        # whatever its rules: contact off, two or three humans with no AI riders (AI off; a lobby's empty slots), a
        # Showoff (on its event's Jam board, its rows `format` showoff), each heat of a Showoff its own run
        n0 = len(board_runs("race-ara1"))
        race([D], 0, standings([(0, 6, 0, 0)] + [(s, s, 7000 + s, 1) for s in range(1, 6)], [(s, s) for s in range(6)]))
        check("excluded: a DNF", len(board_runs("race-ara1")) == n0)
        race([D], 2, cross(0, 6000) + standings([(0, 1, 6000, 1)], [(0, 3)]), rules={"contact": 0})
        race([C, D], 2, cross(0, 5900) + cross(1, 6100) + standings([(0, 1, 5900, 1), (1, 2, 6100, 1)],
                                                                    [(0, 3), (1, 4)]), rules={"ai": 0})
        r3h, _ = race([B, C, D], 3, cross(0, 6000) + cross(1, 6050) + cross(2, 6100, bot=True) + standings(
            [(0, 1, 6000, 1), (1, 2, 6050, 1), (2, 3, 6100, 1)], [(0, 3), (1, 4), (2, 5)]), rules={"contact": 0},
            lb=types.SimpleNamespace(code="LB1TS3", host=B, settings={"empty_slots": 1}))
        check("counted (LE): contact off; two humans with AI off; three with empty slots and contact off (AUTO out)",
              [(x[0], x[1]) for x in board_runs("race-cra3")] == [(D.id, 100000), (C.id, 98333), (D.id, 101666)]
              and r3h.ai == 0 and [(x[0], x[1]) for x in board_runs("race-dra4")] == [(B.id, 100000),
                                                                                       (C.id, 100833)])
        # round SJ (the user, 2026-12-11): a solo race counts with AI riders or without (a lobby's empty slots, or its
        # AI riders off); a solo Jam is a Jam of one (below: 4b). On Metro-City's board (Snow Jam's ranks stay).
        race([D], 1, cross(0, 6000) + standings([(0, 1, 6000, 1)], [(0, 3)]),
             lb=types.SimpleNamespace(code="LB1TS2", host=D, settings={"empty_slots": 1}))
        race([D], 1, cross(0, 5940) + standings([(0, 1, 5940, 1)], [(0, 3)]), rules={"ai": 0})
        check("solo: a race of one human with no AI counts (empty slots; AI riders off)",
              [(x[0], x[1]) for x in board_runs("race-bra2")] == [(D.id, 100000), (D.id, 99000)])
        so = (cross(0, 3000) + cross(1, 3100) + standings([(0, 1, 5000, 1), (1, 2, 4000, 1)], [(0, 3), (1, 4)])
              + "[race] race 1 format showoff: event bigair, location 10, outcome win, winner 0; 0: score 5000, dnf 0, "
                "auto 0, bot_ticks 0, spells 0, discarded 0; 1: score 4000, dnf 0, auto 0, bot_ticks 0, spells 0, "
                "discarded 0\n")
        rso, res = race([C, D], 10, so, rules={"format": "showoff"}, mode=2)
        rc = next((x for x in res.get(C.id, {}).get("riders", []) if x["id"] == C.id), {})
        check("counted (LE): a Showoff of two on Much-2-Much's Big Air board (C #1 new best; the board in results)",
              rso.board == "bigair-eba3" and [(x[0], x[1]) for x in board_runs("bigair-eba3")]
              == [(C.id, 5000), (D.id, 4000)] and rc.get("rank") == 1 and rc.get("new_best") is True
              and res.get(C.id, {}).get("board", {}).get("id") == "bigair-eba3")
        # a 2-heat Super Pipe Showoff (The Junction): heat 1 both; heat 2 B better, D a DNF; B's board row its best heat
        so2 = (cross(0, 1200) + cross(1, 1300)
               + "[match] heat 1 of 2 over at race tick 1434: 0: place 2, score 3000, dnf 0; 1: place 1, score 3500, "
                 "dnf 0\n" + cross(0, 3000)
               + "[match] heat 2 of 2 over at race tick 3434: 0: place 1, score 6000, dnf 0; 1: place 2, score 0, "
                 "dnf 1\n"
               + standings([(0, 1, 9000, 1), (1, 2, 3500, 1)], [(0, 1), (1, 2)])
               + "[race] race 1 format showoff: event superpipe, location 11, outcome win, winner 0; 0: score 6000, "
                 "dnf 0, auto 0, bot_ticks 0, spells 0, discarded 0; 1: score 0, dnf 1, auto 0, bot_ticks 0, spells 0, "
                 "discarded 0\n")
        race([B, D], 11, so2, rules={"format": "showoff", "heats": 2}, mode=2)
        check("counted (LE): a 2-heat Showoff: each heat its own run (B's two, D's heat 1; D's DNF out)",
              sorted((x[0], x[1], x[2]) for x in board_runs("superpipe-bhp1"))
              == sorted([(B.id, 3000, 1), (D.id, 3500, 1), (B.id, 6000, 2)])
              and [(x["account_id"], x["value"]) for x in records.RECORDS.board_rows("superpipe-bhp1", "alpha")]
              == [(B.id, 6000), (D.id, 3500)])
        race([C, D], 14, "[race] race 1 free ride: the timer at race tick 36000; riders 2; finished 1 1\n", mode=4)
        core.ARGS.test_force_event = "bigair"
        r_t = races.Race([D], {"pack": -1, "location": 0, "mode": 0, "title": "t"}, lobby)
        core.ARGS.test_force_event = None
        check("excluded: Free Ride, a test race", r_t.board is None and not board_runs("race-abc1")
              and not board_runs("freeride-abc1"))
        # 4. a 2-heat Big Air Jam of 3: heat 1 all three; heat 2: C on AUTO at its finish, D a DNF, A 0 points
        jam = (cross(0, 1200) + cross(1, 1300) + cross(2, 1400)
               + "[match] heat 1 of 2 over at race tick 1434: 0: place 2, score 3000, dnf 0; 1: place 1, score 4000, "
                 "dnf 0; 2: place 3, score 2000, dnf 0\n"
               + cross(0, 3000) + cross(1, 3100, bot=True)
               + "[match] heat 2 of 2 over at race tick 3434: 0: place 2, score 0, dnf 0; 1: place 1, score 9000, "
                 "dnf 0; 2: place 3, score 0, dnf 1\n"
               + standings([(1, 1, 13000, 1), (0, 2, 3000, 1), (2, 3, 2000, 1)], [(0, 1), (1, 2), (2, 3)])
               + "[race] race 1 format jam: event bigair, location 8, outcome win, winner 1; 0: score 0, dnf 0, auto "
                 "0, bot_ticks 0, spells 0, place 2, checkpoints 0, clock_ext 0; 1: score 9000, dnf 0, auto 1, "
                 "bot_ticks 900, spells 1, place 1, checkpoints 0, clock_ext 0; 2: score 0, dnf 1, auto 0, "
                 "bot_ticks 0, spells 0, place 3, checkpoints 0, clock_ext 0\n")
        rj, res = race([A, C, D], 8, jam, rules={"format": "jam", "heats": 2}, mode=2)
        check("heats: heat 1's three runs, heat 2 none (AUTO, DNF, 0 points)",
              sorted((x[0], x[1], x[2]) for x in board_runs("bigair-aba1")) == [(A.id, 3000, 1), (C.id, 4000, 1),
                                                                                (D.id, 2000, 1)])
        rows = {x["id"]: x for x in res.get(A.id, {}).get("riders", [])}
        check("heats: badges (C #1, A #2, D #3; all new)", [rows.get(a.id, {}).get("rank") for a in (C, A, D)]
              == [1, 2, 3] and all(rows.get(a.id, {}).get("new_best") for a in (A, C, D)))
        with records.RECORDS.mu:
            nh = records.RECORDS.db.execute("SELECT COUNT(*) FROM race_heats WHERE run_key = ?",
                                            (rj.run_key,)).fetchone()[0]
        check("heats: race_heats 2 x 3", nh == 6)
        # 4b. round SJ: a solo Jam (a private lobby's Jam of one: Launch Time's Big Air) is a run like any Jam's
        _, res = race([B], 9, cross(0, 2000) + standings([(0, 1, 7000, 1)], [(0, 2)])
                      + "[race] race 1 format jam: event bigair, location 9, outcome win, winner 0; 0: score 7000, "
                        "dnf 0, auto 0, bot_ticks 0, spells 0, place 1, checkpoints 0, clock_ext 0\n",
                      rules={"format": "jam", "heats": 1}, mode=2)
        rb = res.get(B.id, {}).get("riders", [{}])[0]
        check("solo: a Jam of one recorded (#1, new best)", [(x[0], x[1]) for x in board_runs("bigair-cba2")]
              == [(B.id, 7000)] and rb.get("rank") == 1 and rb.get("new_best") is True)
        # 4d. round SR1 (MODES_ONLINE.md 28): a solo 2-heat Big Air restarted in its heat 2: the abandoned attempt's
        # heat 1 (50000) enters no board and no race_heats row; the run's heats do; a crossing at R + 1 is not the run's
        sr = (cross(0, 1200) + "[match] heat 1 of 2 over at race tick 1434: 0: place 1, score 50000, dnf 0\n"
              + "[net] server: heat 2 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 1999, "
                "the restart: 0: 9000, 0, 0, 0\n"
              + "[match] restart 1 at race tick 2000: attempt 1 is abandoned in heat 2 of 2; the event restarts from "
                "heat 1 at race tick 2002 (after the barrier)\n" + cross(0, 2001, bot=True)
              + cross(0, 3000) + "[match] heat 1 of 2 over at race tick 3434: 0: place 1, score 6000, dnf 0\n"
              + "[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 3434, "
                "the heat's end: 0: 23000, 0, 0, 0\n"
              + cross(0, 5000) + "[match] heat 2 of 2 over at race tick 5434: 0: place 1, score 6500, dnf 0\n"
              + standings([(0, 1, 12500, 1)], [(0, 3)])
              + "[race] race 1 format jam: event bigair, location 9, outcome win, winner 0; 0: score 12500, dnf 0, "
                "auto 0, bot_ticks 0, spells 0, place 1, checkpoints 0, clock_ext 0\n")
        rs, _ = race([C], 9, sr, rules={"format": "jam", "heats": 2}, mode=2)
        with records.RECORDS.mu:
            hs = records.RECORDS.db.execute("SELECT heat, slot, value FROM race_heats WHERE run_key = ? ORDER BY heat",
                                            (rs.run_key,)).fetchall()
        check("restart: the run's heats on the board (6000, 6500), the abandoned 50000 not",
              sorted((x[1], x[2]) for x in board_runs("bigair-cba2") if x[0] == C.id) == [(6000, 1), (6500, 2)])
        check("restart: race_heats the run's two", [tuple(x) for x in hs] == [(1, 0, 6000), (2, 0, 6500)])
        check("restart: run_text from the last restart; the riding lines the run's",
              levels.run_text(sr)[1] == 2002 and "score 50000" not in levels.run_text(sr)[0]
              and levels.run_text("x")[1] == 0
              and levels.ride_lines(sr) == {1: {0: (23000, 0, 0, 0)}})
        # 4c. round LM (RANKED.md 21): each row's best heat (the BEST HEAT column) and the heats' rules kept in the
        # results' match beside a trick format's outcome (scoring total); the records left out (RECORDS None)
        jam_lm = jam.replace("[race] race 1 format jam", "[race] race 1 match: heats 2, played 2, scoring total, "
                             "contact 0, ended complete; 0: place 2, total 3000, finished 2, heats 2/3000/0 2/0/0; 1: "
                             "place 1, total 13000, finished 2, heats 1/4000/0 1/9000/0; 2: place 3, total 2000, "
                             "finished 1, heats 3/2000/0 3/0/1\n[race] race 1 format jam")
        race_lm = (standings([(0, 1, 7300, 1), (1, 2, 7500, 1)], [(0, 1), (1, 2)])
                   + "[race] race 1 match: heats 3, played 3, scoring time, contact 1, ended complete; 0: place 1, "
                     "total 10900, finished 3, heats 1/3600/0 2/3700/0 1/3600/0; 1: place 2, total 7500, finished "
                     "2, heats 2/3650/0 1/3600/0 2/0/1\n")
        keep, records.RECORDS = records.RECORDS, None
        try:
            _, res_j = race([A, C, D], 8, jam_lm, rules={"format": "jam", "heats": 2, "heat_score": "total"}, mode=2)
            _, res_r = race([A, B], 0, race_lm, rules={"heats": 3, "race_score": "time"})
        finally:
            records.RECORDS = keep
        rj_ = res_j.get(A.id, {})
        bj = {x["id"]: x.get("best_heat") for x in rj_.get("riders", [])}
        br = {x["id"]: x.get("best_heat") for x in res_r.get(A.id, {}).get("riders", [])}
        check("round LM: best heats (a Jam's top score; a race's fastest heat in ms) and the Jam's scoring kept",
              bj == {A.id: 3000, C.id: 9000, D.id: 2000} and br == {A.id: 60000, B.id: 60000}
              and rj_.get("match", {}).get("scoring") == "total" and rj_.get("match", {}).get("played") == 2
              and rj_.get("match", {}).get("result") == "win"
              and res_r.get(A.id, {}).get("match", {}).get("scoring") == "time")
        # 5. the API v1 on a loopback port
        A.name, D.name_set = "Rider_A2", True                       # a rename: the board shows the current name
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        tok_a = signin.issue(A, None)["access"]

        def call(path, token="", etag=""):
            h = {"Authorization": "Bearer " + token} if token else {}
            if etag:
                h["If-None-Match"] = etag
            req = urllib.request.Request(f"http://127.0.0.1:{port}{path}", headers=h)
            try:
                with urllib.request.urlopen(req, timeout=5) as resp:
                    raw, st, hd = resp.read(), resp.status, resp.headers
            except urllib.error.HTTPError as e:
                raw, st, hd = e.read(), e.code, e.headers
            return st, (json.loads(raw) if raw else None), hd, raw.decode(errors="replace")

        st, d, hd, raw = call("/v1/records")
        ent = {b["id"]: b["entries"] for b in (d or {}).get("boards", [])}
        check("api: /v1/records", st == 200 and ent.get("race-ara1") == 3 and ent.get("bigair-aba1") == 3
              and d["epoch"] == "alpha" and hd.get("Cache-Control") == "public, max-age=60")
        st, d, hd, raw = call("/v1/records/race-ara1?limit=2")
        names = [x["name"] for x in (d or {}).get("rows", [])]
        check("api: a board's top 2 of 3, the current name", st == 200 and d["total"] == 3 and names ==
              ["Rider_A2", "Rider_C"] and d["rows"][0]["rank"] == 1 and d["rows"][0]["value"] == 113333)
        check("api: no account id in a reply", str(A.id) not in raw and "account_id" not in raw)
        st2, _, hd2, _ = call("/v1/records/race-ara1?limit=2", etag=hd.get("ETag", ""))
        check("api: If-None-Match 304", st2 == 304 and hd2.get("ETag") == hd.get("ETag"))
        # round WLB: the boards list's top= (each board's first rows as its page's; none without it)
        st, d, _, raw = call("/v1/records?top=2")
        tops = {b["id"]: b["top"] for b in (d or {}).get("boards", [])}
        check("api: top=2, each board's first rows as its page", st == 200 and len(tops) == len(records.BOARDS)
              and tops["race-ara1"] == call("/v1/records/race-ara1?limit=2")[1]["rows"]
              and tops["superpipe-ehp3"] == [] and "account_id" not in raw
              and "top" not in call("/v1/records")[1]["boards"][0])
        check("api: top= 0-3 only", call("/v1/records?top=4")[0] == 400 and call("/v1/records?top=x")[0] == 400
              and "top" not in call("/v1/records?top=0")[1]["boards"][0])
        st, d, _, _ = call("/v1/records/race-ara1?page=2&limit=2")
        check("api: page 2", st == 200 and [x["rank"] for x in d["rows"]] == [3] and d["offset"] == 2)
        check("api: around=me needs sign-in", call("/v1/records/race-ara1?around=me")[0] == 401)
        st, d, hd, raw = call("/v1/records/race-ara1?around=me", tok_a)
        check("api: around=me", st == 200 and [x["you"] for x in d["around"]] == [True, False, False]
              and d["viewer_row"]["rank"] == 1 and hd.get("Cache-Control") == "private, no-store")
        st, d, _, raw = call("/v1/me/records", tok_a)
        mine = {x["board"]: x["rank"] for x in (d or {}).get("bests", [])}
        check("api: /v1/me/records", st == 200 and mine == {"race-ara1": 1, "bigair-aba1": 2}
              and str(A.id) not in raw)
        check("api: /v1/me/records signed out", call("/v1/me/records")[0] == 401)
        # round LE: each row's `format` (race | jam | showoff): a Showoff's runs tagged on their event's Jam board
        fm = {b: [x["format"] for x in call(f"/v1/records/{b}")[1]["rows"]]
              for b in ("race-ara1", "bigair-aba1", "bigair-eba3", "superpipe-bhp1")}
        check("format: race rows, Jam rows, Showoff rows (LE)", fm == {
            "race-ara1": ["race"] * 3, "bigair-aba1": ["jam"] * 3, "bigair-eba3": ["showoff"] * 2,
            "superpipe-bhp1": ["showoff"] * 2})
        st, d, _, _ = call("/v1/me/records", signin.issue(C, None)["access"])
        mine = {x["board"]: x["format"] for x in (d or {}).get("bests", [])}
        check("format: /v1/me/records (C: a Showoff best tagged)", st == 200 and mine.get("bigair-eba3") == "showoff"
              and mine.get("race-ara1") == "race" and mine.get("bigair-aba1") == "jam")
        adm = records.board_json("bigair-eba3", admin=True)["rows"]
        check("format: the admin's rows and runs", [x["format"] for x in adm] == ["showoff"] * 2
              and internal_api.run_admin_json(records.RECORDS.run_one(adm[0]["run_id"]))["format"] == "showoff"
              and "1v1" in admin.adm_records(["board", "bigair-eba3"], ""))
        check("api: errors", call("/v1/records/nope")[0] == 404 and call("/v1/records?epoch=nope")[0] == 404
              and call("/v1/records/race-ara1?limit=500")[0] == 400
              and call("/v1/records/race-ara1?around=7")[0] == 400)
        req = urllib.request.Request(f"http://127.0.0.1:{port}/v1/records", data=b"{}", method="POST")
        try:
            urllib.request.urlopen(req, timeout=5)
            check("api: POST 405", False)
        except urllib.error.HTTPError as e:
            check("api: POST 405", e.code == 405)
        # 6. moderation: a run, an account on a board, restore; the log; the admin read; a deleted account
        best_c = next(x for x in call("/v1/records/race-ara1")[1]["rows"] if x["name"] == "Rider_C")
        check("mod: remove a run", records.RECORDS.moderate("remove", "test-mod", "a test",
                                                            run_id=best_c["run_id"]) == 1)
        check("mod: the board without it", [x["name"] for x in call("/v1/records/race-ara1")[1]["rows"]] ==
              ["Rider_A2", "Rider_B"])
        adm = records.board_json("race-ara1", admin=True)
        gone = [x for x in adm["rows"] if x["removed"]]
        check("mod: the admin read", len(gone) == 1 and gone[0]["removed"]["by"] == "test-mod" and
              gone[0]["rank"] is None and adm["total"] == 3)
        check("mod: an account on every board",
              records.RECORDS.moderate("remove", "test-mod", "all", account_id=A.id) == 4)
        check("mod: restore", records.RECORDS.moderate("restore", "test-mod", "back", account_id=A.id,
                                                       board="race-ara1") == 3
              and records.RECORDS.moderate("restore", "test-mod", "back", run_id=best_c["run_id"]) == 1)
        check("mod: the log", [m["action"]
                               for m in records.RECORDS.mod_log()] == ["restore", "restore", "remove", "remove"])
        try:
            records.RECORDS.moderate("remove", "test-mod", " ", run_id=1)
            check("mod: a reason required", False)
        except ValueError:
            pass
        check("mod: the admin command", "1 run(s)" in admin.adm_records(["remove", str(best_c["run_id"]), "x"], "")
              and "1 run(s)" in admin.adm_records(["restore", str(best_c["run_id"]), "x"], ""))
        core.S.accounts.pop(B.id)                                   # B deleted: its runs stay
        check("deleted: 'Deleted rider'", "Deleted rider" in [x["name"] for x in call("/v1/records/race-ara1")[1]
                                                                ["rows"]])
        # 6b. round LE: the format is derived (races.format, kept for every race since LB1), so the file is still
        # schema 2 with L4's columns: an older hub opens it as before, its own reads (L4's SQL, below) work on it and
        # show the Showoff runs untagged; a run whose race row is missing reads as its board's format
        with records.RECORDS.mu:
            ver = records.RECORDS.db.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()[0]
            cols = {tb: [c[1] for c in records.RECORDS.db.execute(f"PRAGMA table_info({tb})")]
                    for tb in ("runs", "races")}
            old = records.RECORDS.db.execute("SELECT *, RANK() OVER (ORDER BY sv) AS rank FROM bests WHERE board = ? AND "
                                             "epoch = ? ORDER BY sv, at, id", ("bigair-eba3", "alpha")).fetchall()
            olds = records.RECORDS.db.execute("SELECT * FROM bests WHERE account_id = ? AND epoch = ? ORDER BY board",
                                              (C.id, "alpha")).fetchall()
            records.RECORDS.db.execute(
                "INSERT INTO runs (board, epoch, account_id, name_at_time, character, value, sv, "
                "run_key, heat, slot, build, at) VALUES ('slopestyle-ass1', 'alpha', ?, 'x', 1, 10, "
                "-10, 'race0_orphan', 1, 0, '', 1.0)", (C.id,))
        check("schema: 5 since round ACHUB (R1's levels and ranks' tables; runs keep L4's columns)", ver == "5"
              and cols["runs"] == ["id", "board", "epoch", "account_id", "name_at_time", "character", "value", "sv",
                                   "run_key", "heat", "slot", "build", "at", "removed_at", "removed_by",
                                   "removed_reason", "input_log"] and "format" in cols["races"])
        check("schema: L4's reads on it (Showoff rows, untagged)", [x["value"] for x in old] == [5000, 4000]
              and "bigair-eba3" in [x["board"] for x in olds])
        check("format: a run with no race row reads as its board's", [x["format"] for x in call(
            "/v1/records/slopestyle-ass1")[1]["rows"]] == ["jam"])
        # 7. epochs: a new one starts empty; the old one stays readable
        dest = records.RECORDS.backup(os.path.join(tmp, "results.backup.db"))
        records.RECORDS.db.close()
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "beta", "Beta")
        d = call("/v1/records")[1]
        check("epoch: beta empty, alpha kept", d["epoch"] == "beta" and not any(b["entries"] for b in d["boards"])
              and [(e["id"], e["current"], e["ended_at"] is not None) for e in d["epochs"]]
              == [("alpha", False, True), ("beta", True, False)]
              and call("/v1/records/race-ara1?epoch=alpha")[1]["total"] == 3)
        _, res = race([C], 0, cross(0, 7300) + standings([(0, 1, 7300, 1)], [(0, 8)]))
        check("epoch: a new best in beta", res.get(C.id, {}).get("riders", [{}])[0].get("rank") == 1
              and res[C.id]["board"]["epoch"] == "beta")
        httpd.shutdown()
        httpd.server_close()
        # 8. the consistent copy and the offline dump
        records.RECORDS.db.close()
        records.RECORDS = records.Records(dest, "alpha", readonly=True)
        dump = io.StringIO()
        sys.stdout = dump
        records.records_dump()
        sys.stdout = out
        check("backup + dump", "race-ara1 (Snow Jam - Race): 3 entries" in dump.getvalue()
              and "Rider_A2" in dump.getvalue() and re.search(r"bigair-eba3 .*\n.* 1v1\n", dump.getvalue()))
        records.RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        records.RECORDS, core.ARGS.rate = None, rate
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("records self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"records self-test: {'OK' if not fails else 'FAILED'} (recording, eligibility, bests, heats, badges, the API"
          " v1, moderation, epochs, the copy and the dump)")
    return 1 if fails else 0
