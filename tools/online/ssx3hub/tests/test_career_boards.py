"""Career events on the leaderboards, the progress boards and the wipe."""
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
    accounts, career, career_boards, career_sessions, career_store, core, fixture, http_server, internal_api, races,
    records)


def ctm_boards_self_test():  # noqa: C901
    """Round K8 (CTM3_TECH.md 7, 11; HUB.md 77): a career event in the records (a made-up event segment's server log
    and version 3 input log: three heats, the second's finish by the bot): its race of kind 'ctm' with every rider and
    heat, the player's finished heats as runs on the open board (race-ara1), tagged "solo" on every read that gives
    `format` (boards, the top, bests, moderation, the race) beside an ordinary run (null), a co-op race's "coop"; the
    input log kept for the top-10 run; the XP paid, no rating; the segment's badges; without --ctm no `career` and no
    progress calls; the progress boards (each account's one career, the tie order, `of`, paging, around, errors;
    both APIs); the wipe (dry run, the careers, commits, blobs and progress of the epoch, its career runs and their
    kept log, the template kept, the looks reset with a notice, a second run refused, --force)."""
    import io
    core.S = core.State()
    saved = {k: getattr(core.ARGS, k) for k in ("state", "input_logs", "input_logs_cap", "alpha", "test_force_event",
                                                "rate", "builds", "data")}
    saved_g = (career.CTM, records.RECORDS)
    tmp = tempfile.mkdtemp(prefix="ssx3_k8_test_")
    core.ARGS.state, core.ARGS.input_logs, core.ARGS.input_logs_cap = os.path.join(tmp, "hub_state.json"), None, 512.0
    core.ARGS.alpha, core.ARGS.test_force_event, core.ARGS.rate, core.ARGS.builds, core.ARGS.data = False, None, (1000.0, 1000.0), "", ""
    out, real = io.StringIO(), sys.stdout
    fails = []
    logs = os.path.join(tmp, "inputlogs")
    httpd = None

    def check(what, cond):
        if not cond:
            fails.append(what)

    CR = career_store.career_rec()
    A, B, C = (accounts.Account(9400001, "CareerA", "discord"), accounts.Account(9400002, "OpenB", "discord"),
               accounts.Account(9400003, "CareerC", "discord"))
    for a in (A, B, C):
        a.name_set, a.events = True, queue.Queue()
        core.S.accounts[a.id] = a
    lobby = types.SimpleNamespace(code="K8TEST", host=B, settings={"empty_slots": 0})

    recs = fixture.ctm_made_up_records

    def v3_log(path, bad=False):
        """A version 3 input log as pc/net writes it (one slot, 90 ticks, one career's coded bytes)."""
        desc, enc, hashes = b"ssx3race 1\n", bytes([(90 * 25) << 1 & 0x7F | 0x80, ((90 * 25) << 1) >> 7]) \
            + bytes([3] * (90 * 25)), bytes(8 * 3)
        car = bytes(range(40))
        head = ("ssx3inputlog 3\nbuild 0.9.9-alpha.dev+0123abcd\nbuild_id 01234567\ndata 89abcdef\ntables 0\n"
                "epoch alpha\nslots 1\nticks 90\nheats 3 0 30 60\nend -1 -1\nfinish 1 0 20 0\nfinish 3 0 80 0\n"
                "hash_every 30\nhashes 3\nhash_version 1 1\nmotion 0\ncareer 0 39888 40\n"
                f"desc {len(desc)}\nframes {len(enc)}\nsum {records.fnv64(desc + enc + hashes + car) ^ bad:016x}\n.\n")
        with open(path, "wb") as f:
            f.write(head.encode() + desc + enc + hashes + car)

    def heat_line(h, end, place, t, riders, what="another heat"):
        return (f"[ctm] event heat {min(h, 3)} (segment heat {h}) over at race tick {end}: place {place}, time {t}; "
                f"next heat {h + 1}; {what}; riders " + "; ".join(f"{s}: c{c} p{p} t{tt}" for s, c, p, tt in riders))

    def event_seg(acc, number, base, end_hash, text, result, loc=0, ended=True):
        d = os.path.join(tmp, "runs", f"ctm1_{number:02d}_event{loc}_47990_20261221-1200{number:02d}")
        os.makedirs(d, exist_ok=True)
        with open(os.path.join(d, "server.log"), "w") as f:
            f.write(text)
        v3_log(os.path.join(d, races.INPUTLOG_NAME))
        return types.SimpleNamespace(kind="event", sess=types.SimpleNamespace(id=1, acc=acc), number=number,
                                     location=loc, character=4, run_key=os.path.basename(d), wire_id=1000 + number,
                                     dir=d, log_path=os.path.join(d, "server.log"), result=result,
                                     stored=[{"kind": "segment"}] if ended else [], start_hash=base,
                                     last_hash=end_hash, started_at=time.time() - 900, records=None, xp=None)

    def call(path, token=""):
        h = {"Authorization": "Bearer " + token} if token else {}
        req = urllib.request.Request(f"http://127.0.0.1:{port}{path}", headers=h)
        try:
            with urllib.request.urlopen(req, timeout=5) as resp:
                raw, code = resp.read(), resp.status
        except urllib.error.HTTPError as e:
            raw, code = e.read(), e.code
        return code, (json.loads(raw) if raw else None)

    sys.stdout = out
    try:
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        # 0. an ordinary race of B (the open board's run) before --ctm: no `career`, no progress calls
        r = races.Race([B], {"pack": -1, "location": 0, "engine": "", "title": "loc 0", "mode": 0}, lobby)
        r.dir = os.path.join(tmp, "runs", r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write("[build] ALPHA 0.9.9 (0123abcd), build id 0.9.9-alpha+0123abcd\n[net] server: slot 0 crossed the "
                    "finish line at race tick 12000 (the player driving; the bot drove 0 ticks)\n[race] race 1 "
                    "standings (rider: place, final score): " + "; ".join(f"{s}: place {s + 1}, score {12000 + s}"
                                                                         for s in range(6))
                    + "\n[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(6))
                    + "\n")
        r.proc, B.race = None, r
        r.records_start()
        r.finish()
        B.race = None
        rows0 = records.board_json("race-ara1")["rows"]
        check("without --ctm: the open run, no `career` on its row",
              len(rows0) == 1 and "career" not in rows0[0] and rows0[0]["value"] == 200000)
        check("without --ctm: no races.kind",
              "kind" not in [c[1] for c in records.RECORDS.db.execute("PRAGMA table_info(races)")])
        nocall = call("/v1/progressx")
        check(f"without --ctm: /v1/progress is no call (as any unknown path: {nocall[0]})",
              call("/v1/progress") == nocall and call("/v1/progress/medals")[0] == nocall[0])
        # 1. --ctm: the columns, the tag on the ordinary run (null), the career store
        check("ctm_setup_store", career.ctm_setup_store(records.RECORDS) == "")
        check("--ctm: races.kind and race_riders.career added",
              "kind" in [c[1] for c in records.RECORDS.db.execute("PRAGMA table_info(races)")]
              and "career" in [c[1] for c in records.RECORDS.db.execute("PRAGMA table_info(race_riders)")])
        check("--ctm: the ordinary run's career null",
              records.board_json("race-ara1")["rows"][0].get("career", 1) is None)
        career.CTM.store.meta_set("career_totals", {"peaks": [0] * 18 + [1, 1, 2, -1], "collectibles": [10] * 22,
                                                    "big_challenges": [4] * 22})
        car_a = CR.build(recs())
        h0 = CR.parse(car_a)["hash"].hex()
        career.CTM.store.create(A.id, car_a, "alpha")
        career.CTM.store.meta_set("career_new", {"hash": h0, "exe": "test"})
        # 2. a career event: heats 1 (4th) and 2 (3rd, the bot at the finish) and the final (1st, gold)
        riders = lambda p0, t0: [(0, 4, p0, t0)] + [(s, s, (s + (s >= p0)) if s < 6 else 6, 12000 + 100 * s if s < 4
                                                     else 0) for s in range(1, 6)]   # noqa: E731
        text = ("[build] ALPHA 0.9.9 dev (0123abcd), build id 0.9.9-alpha.dev+0123abcd\n"
                "[net] server: slot 0 crossed the finish line at race tick 12950 (the player driving; the bot drove 0 "
                "ticks)\n" + heat_line(1, 12951, 4, 12950, riders(4, 12950)) + "\n"
                "[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 12951, "
                "the next heat began: 0: 215000, 0, 0, 0\n"
                "[net] server: slot 0 crossed the finish line at race tick 25900 (the bot driving; the bot drove 300 "
                "ticks)\n" + heat_line(2, 25901, 3, 12700, riders(3, 12700)) + "\n"
                "[net] server: heat 2 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 25901, "
                "the next heat began: 0: 205000, 5000, 0, 1\n"
                "[net] server: slot 0 crossed the finish line at race tick 38500 (the player driving; the bot drove "
                "300 ticks)\n" + heat_line(3, 38501, 1, 11800, riders(1, 11800), "the event decided") + "\n"
                "[net] server: heat 3 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 38501, "
                "the race's end: 0: 196000, 0, 0, 0\n"
                "[ctm] event over: the event's end: gold, place 1 in the final (heat 3 of the segment); medal gold, "
                "cash $10000\n")
        check("ctm_event_heats: three heats, the human's times and places, AUTO by the crossing",
              [(h, sl[0]["place"], sl[0]["value"], sl[0]["auto"]) for h, sl in career_boards.ctm_event_heats(text)]
              == [(1, 4, 215833, 0), (2, 3, 211666, 1), (3, 1, 196666, 0)]
              and career_boards.ctm_event_heats(text)[0][1][5] == {"place": 6, "value": -1, "dnf": 1, "auto": -1,
                                                                   "character": 5})
        car_a1 = CR.build(recs(medals=[(12, 1)], money=10000), b"", 2, 1, 38502, 0, 4, bytes.fromhex(h0), 1)
        h1 = CR.parse(car_a1)["hash"].hex()
        seg = event_seg(A, 2, h0, h1, text, "the event's end: gold, place 1 in the final (heat 3 of the segment); "
                        "medal gold, cash $10000")
        got, why = career.CTM.store.commit(A.id, types.SimpleNamespace(start_hash=h0, last_hash=h0, last_seq=0, slot=0,
                                                                       character=4, run_key=seg.run_key), car_a1)
        check(f"the event's end commit stored ({why})", got is not None)
        career_boards.ctm_record_event(seg)
        with records.RECORDS.mu:
            race = records.RECORDS.db.execute("SELECT * FROM races WHERE run_key = ?", (seg.run_key,)).fetchone()
            heats = records.RECORDS.db.execute(
                "SELECT heat, slot, place, value, dnf, auto FROM race_heats WHERE run_key = ? "
                "ORDER BY heat, slot", (seg.run_key,)).fetchall()
            runs = records.RECORDS.db.execute("SELECT * FROM runs WHERE run_key = ? ORDER BY heat",
                                              (seg.run_key,)).fetchall()
            rider0 = records.RECORDS.db.execute("SELECT * FROM race_riders WHERE run_key = ? AND slot = 0",
                                                (seg.run_key,)).fetchone()
            xp = records.RECORDS.db.execute("SELECT SUM(xp) FROM xp_events WHERE run_key = ?",
                                            (seg.run_key,)).fetchone()[0]
            rated = records.RECORDS.db.execute("SELECT COUNT(*) FROM rating_events WHERE run_key = ?",
                                               (seg.run_key,)).fetchone()[0]
        check(f"the race: kind ctm, finished, the board, one human and 5 AI, 3 heats ({dict(race) if race else None})",
              race is not None and (race["kind"], race["outcome"], race["board"], race["humans"], race["ai"],
                                    race["heats"], race["event"]) == ("ctm", "finished", "race-ara1", 1, 5, 3, "race")
              and abs(race["started_at"] - seg.started_at) < 1 and race["ranked"] is None)
        check(f"its heats: 3 x 6 riders ({len(heats)})", len(heats) == 18 and heats[0]["value"] == 215833)
        check("its human rider: the account, the final's place, the career (base, end, medal, attribute levels)",
              rider0["account_id"] == A.id and rider0["place"] == 1 and json.loads(rider0["career"])
              == {"base": h0, "end": h1, "medal": "gold", "attributes": 1 + 2 + 3 + 4 + 5 + 6 + 7}
              and rider0["ride_ms"] == 616000)
        check(f"runs: heats 1 and 3 on race-ara1, not the bot's heat 2 ({[r['heat'] for r in runs]})",
              [(r["heat"], r["value"], r["board"]) for r in runs]
              == [(1, 215833, "race-ara1"), (3, 196666, "race-ara1")])
        check("the top-10 run keeps the version 3 log", os.path.isfile(os.path.join(logs, seg.run_key + ".ssx3il"))
              and runs[1]["input_log"] == seg.run_key + ".ssx3il")
        check(f"XP paid ({xp}), never rated ({rated})", (xp or 0) > 0 and rated == 0 and seg.xp == xp)
        check(f"the segment's badges ({seg.records})", seg.records is not None and seg.records["rank"] == 1
              and seg.records["new_best"] and seg.records["board"] == "race-ara1")
        rows = records.board_json("race-ara1")["rows"]
        check(f"the board: the career run #1 tagged solo, the open run null "
              f"({[(x['name'], x.get('career')) for x in rows]})",
              [(x["name"], x["career"], x["format"]) for x in rows] == [("CareerA", "solo", "race"),
                                                                         ("OpenB", None, "race")])
        top = records.boards_json(top=2)
        check("the boards list's top carries the tag",
              next(b for b in top["boards"] if b["id"] == "race-ara1")["top"][0]["career"] == "solo")
        check("bests carry the tag", records.bests_json(A.id)["bests"][0]["career"] == "solo"
              and records.bests_json(B.id)["bests"][0]["career"] is None)
        check("moderation's runs carry the tag",
              internal_api.run_admin_json(records.RECORDS.run_one(runs[1]["id"]))["career"] == "solo")
        rj = internal_api.race_json(records.RECORDS.race_one(seg.run_key),
                                    records.RECORDS.race_riders([seg.run_key])[seg.run_key])
        check("the race reads tagged (career solo); an open race null",
              rj["career"] == "solo" and internal_api.race_json(records.RECORDS.race_one(r.run_key),
                                                                [])["career"] is None)
        with records.RECORDS.mu, records.RECORDS.tx():  # a co-op race (two humans, K11's): "coop"
            records.RECORDS.db.execute(
                "INSERT INTO races (run_key, outcome, humans, kind, event) VALUES ('ctmco', 'finished', "
                "2, 'ctm', 'race')")
            records.RECORDS.db.execute(
                "INSERT INTO runs (board, epoch, account_id, name_at_time, character, value, sv, "
                "run_key, heat, slot, at) VALUES ('race-bra2', 'alpha', ?, 'CareerC', 2, 300000, "
                "300000, 'ctmco', 1, 1, 1)", (C.id,))
        check("a co-op race's run: coop", records.board_json("race-bra2")["rows"][0]["career"] == "coop")
        # round K11: a co-op event (2v2v2) from its server's lines: both humans (slot 1 the partner), 4 AI
        criders = lambda p0, p1: [(0, 4, p0, 12000 + 10 * p0), (1, 2, p1, 12000 + 10 * p1)] + [
            (s, 5 + s, p, 12000 + 10 * p) for s, p in zip(range(2, 6), [x for x in range(1, 7) if x not in (p0, p1)])]
        ccross = lambda end: "".join(f"[net] server: slot {s} crossed the finish line at race tick {end - 50 + s} (the "
                                     "player driving; the bot drove 0 ticks)\n" for s in (0, 1))
        ctext = ("[build] ALPHA 0.9.9 dev (0123abcd), build id 0.9.9-alpha.dev+0123abcd\n"
                 + ccross(13001) + heat_line(1, 13001, 2, 12020, criders(2, 5)) + "\n"
                 + ccross(26001) + heat_line(2, 26001, 1, 12010, criders(1, 4)) + "\n"
                 + ccross(39001) + heat_line(3, 39001, 3, 12030, criders(3, 1), "the event decided") + "\n"
                 "[ctm] event over: the event's end: the duo's gold, the duo 1 of 3 in the final (places 3 and 1; heat 3 "
                 "of the segment); medal gold, cash $10000; partner medal gold, cash $5000\n")
        cseg = event_seg(A, 4, h1, h1, ctext, "the event's end: the duo's gold, the duo 1 of 3 in the final (places 3 "
                         "and 1; heat 3 of the segment); medal gold, cash $10000; partner medal gold, cash $5000",
                         loc=2)
        cseg.parts = [cseg, types.SimpleNamespace(acc=C, start_hash="c0" * 32, last_hash="c1" * 32, character=2)]
        cseg.records_by, cseg.xp_by = {}, {}
        career_boards.ctm_record_event(cseg)
        with records.RECORDS.mu:
            race = records.RECORDS.db.execute("SELECT * FROM races WHERE run_key = ?", (cseg.run_key,)).fetchone()
            rr_ = {r["slot"]: r for r in records.RECORDS.db.execute("SELECT * FROM race_riders WHERE run_key = ?",
                                                                     (cseg.run_key,)).fetchall()}
            cruns = records.RECORDS.db.execute(
                "SELECT account_id, heat, slot, value FROM runs WHERE run_key = ? ORDER BY heat, "
                "slot", (cseg.run_key,)).fetchall()
            cxp = {r[0]: r[1] for r in records.RECORDS.db.execute(
                "SELECT account_id, SUM(xp) FROM xp_events WHERE run_key = ? "
                "GROUP BY account_id", (cseg.run_key,))}
        check(f"K11: a co-op event's race: two humans, 4 AI, 3 heats, read Co-op ({dict(race) if race else None})",
              race is not None and (race["kind"], race["humans"], race["ai"], race["heats"], race["outcome"])
              == ("ctm", 2, 4, 3, "finished")
              and internal_api.race_json(records.RECORDS.race_one(cseg.run_key), [])["career"] == "coop")
        check("K11: its riders: slot 0 the host, slot 1 the partner (its account, character, place, its own career)",
              rr_[0]["account_id"] == A.id and rr_[1]["account_id"] == C.id and rr_[1]["character"] == 2
              and rr_[1]["place"] == 1 and json.loads(rr_[1]["career"])["medal"] == "gold"
              and json.loads(rr_[1]["career"])["base"] == "c0" * 32 and json.loads(rr_[0]["career"])["medal"] == "gold"
              and rr_[2]["account_id"] in (None, -1))
        check(f"K11: both humans' heats as runs ({[tuple(r) for r in cruns]})",
              [(r["account_id"], r["heat"], r["slot"]) for r in cruns]
              == [(A.id, 1, 0), (C.id, 1, 1), (A.id, 2, 0), (C.id, 2, 1), (A.id, 3, 0), (C.id, 3, 1)])
        check(f"K11: XP for both ({cxp}), each its own badge and XP on the segment",
              cxp.get(A.id, 0) > 0 and cxp.get(C.id, 0) > 0 and set(cseg.xp_by) == {A.id, C.id}
              and cseg.xp == cseg.xp_by[A.id])
        st, d = call("/v1/records/race-ara1")
        check("/v1/records/race-ara1 over HTTP: the tag", st == 200 and d["rows"][0]["career"] == "solo")
        # round K3d: a solo career Freestyle event (R&B's Slopestyle: the human alone against the handler's five
        # simulated scores): its score lines, the heats' points as runs on the course's score board, a time-out none
        sims = lambda ps: "; ".join(f"{s}: c{c} p{p} s{v}" for s, c, p, v in zip(range(1, 6), (3, 6, 5, 9, 0), ps, (
            239500, 118260, 51720, 34620, 19740)))
        tline = lambda h, n, end, place, v, nxt, ps, what="another heat": (
            f"[ctm] event heat {n} (segment heat {h}) over at race tick {end}: place {place}, score {v}; next heat "
            f"{nxt}; {what}; riders 0: c4 p{place} s{v}; {sims(ps)}\n")
        tcross = lambda end: (f"[net] server: slot 0 crossed the finish line at race tick {end - 1} (the player "
                              "driving; the bot drove 0 ticks)\n")
        ttext = ("[build] ALPHA 0.9.9 dev (0123abcd), build id 0.9.9-alpha.dev+0123abcd\n"
                 + tcross(9000) + tline(1, 1, 9000, 6, 3560, 2, (1, 2, 3, 4, 5))
                 + tline(2, 2, 18000, 6, -1, 1, (1, 2, 3, 4, 5))
                 + tcross(27000) + tline(3, 1, 27000, 3, 150000, 3, (1, 2, 4, 5, 6))
                 + tcross(36000) + tline(4, 3, 36000, 1, 310000, 0, (2, 3, 4, 5, 6), "the event decided")
                 + "[ctm] event over: the event's end: gold, place 1 in the final (heat 4 of the segment); medal gold, "
                 "cash $10000\n")
        tseg = event_seg(A, 5, h1, h1, ttext, "the event's end: gold, place 1 in the final (heat 4 of the segment); "
                         "medal gold, cash $10000", loc=5)
        th = career_boards.ctm_event_heats(ttext)
        check(f"K3d: the Freestyle heats read: points, the time-out a DNF, the sims' scores ({th})",
              [(n, sl[0]["value"], sl[0]["dnf"], sl[0]["place"]) for n, sl in th]
              == [(1, 3560, 0, 6), (2, -1, 1, 6), (3, 150000, 0, 3), (4, 310000, 0, 1)]
              and th[0][1][1] == {"place": 1, "auto": -1, "character": 3, "value": 239500, "dnf": 0})
        career_boards.ctm_record_event(tseg)
        with records.RECORDS.mu:
            race = records.RECORDS.db.execute("SELECT * FROM races WHERE run_key = ?", (tseg.run_key,)).fetchone()
            rr_ = {r["slot"]: r for r in records.RECORDS.db.execute("SELECT * FROM race_riders WHERE run_key = ?",
                                                                     (tseg.run_key,)).fetchall()}
            truns = [tuple(r) for r in records.RECORDS.db.execute(
                "SELECT board, heat, slot, value FROM runs WHERE run_key = ? "
                "ORDER BY heat", (tseg.run_key,)).fetchall()]
        tr = dict(race) if race else None
        check(f"K3d: the Freestyle event's race: Slopestyle on slopestyle-ass1, one human, five simulated ({tr})",
              race is not None and (race["kind"], race["event"], race["board"], race["humans"], race["ai"],
                                    race["heats"], race["outcome"])
              == ("ctm", "slopestyle", "slopestyle-ass1", 1, 5, 4, "finished"))
        check("K3d: its riders: the human's score and medal, the sims' scores, no times",
              rr_[0]["account_id"] == A.id and rr_[0]["score"] == 310000 and rr_[0]["time_ms"] == -1
              and json.loads(rr_[0]["career"])["medal"] == "gold" and rr_[1]["score"] == 239500
              and len(rr_) == 6)
        check(f"K3d: the heats ridden as runs on the score board (the time-out none: {truns})",
              truns == [("slopestyle-ass1", 1, 0, 3560), ("slopestyle-ass1", 3, 0, 150000),
                        ("slopestyle-ass1", 4, 0, 310000)])
        st, d = call("/v1/records/slopestyle-ass1")
        check(f"K3d: /v1/records/slopestyle-ass1: the best score first, a solo career run ({d and d['rows'][:1]})",
              st == 200 and d["rows"][0]["value"] == 310000 and d["rows"][0]["career"] == "solo")
        check("K11b: a co-op Freestyle event has its segment and board too", career_sessions.ctm_event_course(5, True)
              and career_sessions.ctm_event_course(5) and career_sessions.ctm_event_course(0, True))
        # round K11b: a co-op Freestyle event (the duo's score against the podium doubled): slots 0-1 the humans (each
        # its own score, the duo's place), 2-6 the doubled simulated scores; both humans' heats as runs on the
        # course's board, five AI rows, each career its own medal
        dsims = lambda ps: "; ".join(f"{s}: c{c} p{p} s{v}" for s, c, p, v in zip(range(2, 7), (3, 6, 5, 9, 1), ps, (
            479000, 236520, 103440, 69240, 39480)))
        dline = lambda h, n, end, place, v0, v1, nxt, ps, what="another heat": (
            f"[ctm] event heat {n} (segment heat {h}) over at race tick {end}: place {place}, score {v0}; next heat "
            f"{nxt}; {what}; riders 0: c4 p{place} s{v0}; 1: c0 p{place} s{v1}; {dsims(ps)}\n")
        dcross = lambda end: "".join(f"[net] server: slot {s} crossed the finish line at race tick {end - 2 + s} (the "
                                     "player driving; the bot drove 0 ticks)\n" for s in (0, 1))
        dover = ("the event's end: the duo's gold, the duo 1 of 6 in the final (the duo's score 510000; heat 2 of the "
                 "segment); medal gold, cash $10000; partner medal silver, cash $5000")
        dtext = ("[build] ALPHA 0.9.9 dev (0123abcd), build id 0.9.9-alpha.dev+0123abcd\n"
                 + dcross(9000) + dline(1, 1, 9000, 4, 100000, 90000, 2, (1, 2, 3, 5, 6))
                 + dcross(18000) + dline(2, 3, 18000, 1, 260000, 250000, 0, (2, 3, 4, 5, 6), "the event decided")
                 + f"[ctm] event over: {dover}\n")
        dseg = event_seg(A, 6, h1, h1, dtext, dover, loc=9)
        dseg.parts = [dseg, types.SimpleNamespace(acc=C, start_hash="c0" * 32, last_hash="c1" * 32, character=0)]
        dseg.records_by, dseg.xp_by = {}, {}
        career_boards.ctm_record_event(dseg)
        dbid = f"{career_sessions.ctm_trick_event(9)}-{records.LOCATION_CODES[9].lower()}"
        with records.RECORDS.mu:
            race = records.RECORDS.db.execute("SELECT * FROM races WHERE run_key = ?", (dseg.run_key,)).fetchone()
            rr_ = {r["slot"]: r for r in records.RECORDS.db.execute("SELECT * FROM race_riders WHERE run_key = ?",
                                                                     (dseg.run_key,)).fetchall()}
            druns = [tuple(r) for r in records.RECORDS.db.execute(
                "SELECT board, heat, slot, value FROM runs WHERE run_key = ? "
                "ORDER BY heat, slot", (dseg.run_key,)).fetchall()]
        dr = dict(race) if race else None
        check(f"K11b: the co-op Freestyle event's race: two humans, five simulated, read Co-op ({dr})",
              race is not None and dbid in records.BOARDS and (race["kind"], race["board"], race["humans"], race["ai"],
                                                               race["heats"], race["outcome"])
              == ("ctm", dbid, 2, 5, 2, "finished")
              and internal_api.race_json(records.RECORDS.race_one(dseg.run_key), [])["career"]
              == "coop")
        check("K11b: its riders: each human's own score, its account and medal; the doubled sims as AI",
              rr_[0]["account_id"] == A.id and rr_[0]["score"] == 260000 and rr_[1]["account_id"] == C.id
              and rr_[1]["score"] == 250000 and json.loads(rr_[0]["career"])["medal"] == "gold"
              and json.loads(rr_[1]["career"])["medal"] == "silver" and rr_[2]["score"] == 479000 and len(rr_) == 7)
        check(f"K11b: both humans' heats as runs on {dbid} ({druns})",
              druns == [(dbid, 1, 0, 100000), (dbid, 1, 1, 90000), (dbid, 2, 0, 260000), (dbid, 2, 1, 250000)])
        # a quit (no end of the event, no run: its heat 1 ran) and a crash
        seg2 = event_seg(A, 3, h1, h1, "[build] x, build id 0.9.9-alpha.dev+0123abcd\n" + heat_line(
            1, 9000, 6, 0, [(0, 4, 6, 0)]) + "\n[ctm] event over: a quit in heat 2 of the segment (the event not "
            "decided); medal no medal, cash $0\n", "a quit in heat 2 of the segment (the event not decided); medal no "
            "medal, cash $0", loc=1)
        career_boards.ctm_record_event(seg2)
        with records.RECORDS.mu:
            q = records.RECORDS.db.execute("SELECT outcome, board FROM races WHERE run_key = ?",
                                           (seg2.run_key,)).fetchone()
            nq = records.RECORDS.db.execute("SELECT COUNT(*) FROM runs WHERE run_key = ?",
                                            (seg2.run_key,)).fetchone()[0]
        check(f"a quit: ended, no run ({dict(q) if q else None}, {nq})", q is not None and q["outcome"] == "ended"
              and q["board"] == "race-bra2" and nq == 0)
        # 3. the progress boards
        car_c = CR.build(recs(medals=[(12, 1), (13, 0), (14, 2)], flakes=5, missions=2))
        career.CTM.store.create(C.id, car_c, "alpha")
        pj = career_boards.ctm_progress_json(top=2)
        meds = next(b for b in pj["boards"] if b["id"] == "medals")
        check(f"progress: medal points, C (3 + 4 + 2) over A (3) ({meds})",
              [(x["name"], x["value"]) for x in meds["top"]] == [("CareerC", 9), ("CareerA", 3)]
              and not any("character" in x for x in meds["top"])     # (round K18: the account's, no rider's)
              and meds["of"] == 104 and meds["entries"] == 2)
        of = {b["id"]: b["of"] for b in pj["boards"]}
        check(f"progress: `of` from the totals ({of})", of == {"medals": 104, "completion": 100,
                                                              "collectibles": 10 * 21, "big-challenges": 4 * 21})
        cols = next(b for b in pj["boards"] if b["id"] == "collectibles")
        check("progress: collectibles: only C", [x["value"] for x in cols["top"]] == [5])
        car_a2 = CR.build(recs(medals=[(12, 1), (13, 0), (14, 2)], money=10000), b"", 2, 1, 600, 0, 4,
                          bytes.fromhex(h1), 1)
        career.CTM.store.commit(A.id, types.SimpleNamespace(start_hash=h1, last_hash=h1, last_seq=0, slot=0,
                                                            character=4,
                                                            run_key="later"), car_a2)
        pb = career_boards.ctm_progress_board_json("medals", viewer=A.id, around=A.id)
        check(f"progress: a tie (9): the earlier first, one rank ({[(x['name'], x['rank']) for x in pb['rows']]})",
              [(x["name"], x["rank"], x["you"]) for x in pb["rows"]] == [("CareerC", 1, False), ("CareerA", 1, True)]
              and pb["viewer_row"]["name"] == "CareerA" and len(pb["around"]) == 2)
        st, d = call("/v1/progress")
        check("/v1/progress: 200, four boards", st == 200 and [b["id"] for b in d["boards"]] == [
            "medals", "completion", "collectibles", "big-challenges"])
        check("/v1/progress/medals?limit=1&page=2: CareerA", call("/v1/progress/medals?limit=1&page=2")[1]["rows"][0]
              ["name"] == "CareerA")
        check("/v1/progress errors: no board 404, limit 400, around=me signed out 401",
              call("/v1/progress/nope")[0] == 404 and call("/v1/progress/medals?limit=99")[0] == 400
              and call("/v1/progress/medals?around=me")[0] == 401 and call("/v1/progress?top=9")[0] == 400)
        check("the internal API's progress (viewer)",
              internal_api.internal_reads(["progress", "medals"], types.SimpleNamespace(
            get=lambda k: "", account=lambda k: A.id if k == "viewer" else None, number=lambda *a: 0),
            lambda o: (200, o, {}))[1]["viewer_row"]["name"] == "CareerA")
        # 4. the wipe (the operator's, offline): the careers of epoch alpha and its career runs
        A.riders, A.looks = [4, 0, 8, 5, 9, 6], [[7, 99], [], [], [], [], []]
        nb = career.CTM.store.db.execute("SELECT COUNT(*) FROM career_blobs").fetchone()[0]
        check("wipe: a dry run changes nothing", career_boards.ctm_wipe("alpha", dry_run=True) == 0
              and career.CTM.store.row(A.id)
              is not None and A.looks[0] == [7, 99] and len(records.board_json("race-ara1")["rows"]) == 2)
        check("wipe: runs", career_boards.ctm_wipe("alpha") == 0)
        with records.RECORDS.mu:
            left = records.RECORDS.db.execute("SELECT run_key FROM runs ORDER BY id").fetchall()
            nr = records.RECORDS.db.execute("SELECT COUNT(*) FROM races WHERE kind = 'ctm'").fetchone()[0]
            prog = records.RECORDS.db.execute("SELECT COUNT(*) FROM career_progress").fetchone()[0]
            blobs = [x[0] for x in records.RECORDS.db.execute("SELECT hash FROM career_blobs")]
            ml = records.RECORDS.db.execute("SELECT action, runs FROM mod_log ORDER BY id DESC").fetchone()
        check(f"wipe: the careers, commits and progress gone ({prog})", career.CTM.store.row(A.id) is None
              and career.CTM.store.row(C.id) is None and not career.CTM.store.commits(A.id) and prog == 0)
        check(f"wipe: the blobs but the template's ({len(blobs)} of {nb})", blobs == [h0])
        check(f"wipe: the career runs gone, the open run and the races kept ({[x[0] for x in left]}, {nr})",
              [x[0] for x in left] == [r.run_key] and nr == 6 and ml["action"] == "wipe" and ml["runs"] == 16)
        # (round K3d's Freestyle event: one race more, its 3 runs and its kept log; round K11b's co-op Freestyle
        # event: one race more, its 4 runs and its kept log)
        check("wipe: the career run's kept log gone", not os.path.exists(os.path.join(logs, seg.run_key + ".ssx3il")))
        check("wipe: the looks keep a new career's items, a notice", A.looks[0] == [7]
              and A.notice == career_boards.CTM_WIPE_NOTICE)
        check("wipe: the board", [x["name"] for x in records.board_json("race-ara1")["rows"]] == ["OpenB"])
        check("wipe: the progress boards empty",
              all(b["entries"] == 0 for b in career_boards.ctm_progress_json()["boards"]))
        m = (career.CTM.store.meta("ctm_wiped") or {}).get("alpha", {})
        check(f"wipe: its record ({m})", (m.get("careers"), m.get("runs"), m.get("input_logs")) == (2, 16, 4))
        check("wipe: a second run refused, --force runs (nothing left)", career_boards.ctm_wipe("alpha") == 1
              and career_boards.ctm_wipe("alpha", force=True) == 0)
        # 5. --ctm off again: the reads as today
        keep_ctm, career.CTM = career.CTM, None
        career_boards.ctm_records_off()
        check("without --ctm again: no `career`", "career" not in records.board_json("race-ara1")["rows"][0]
              and "career" not in internal_api.race_json(records.RECORDS.race_one(r.run_key), []))
        check("without --ctm again: /v1/progress as an unknown path", call("/v1/progress") == nocall)
        career.CTM = keep_ctm
    finally:
        sys.stdout = real
        if httpd is not None:
            httpd.shutdown()
            httpd.server_close()
        career_boards.ctm_records_off()
        for k, v in saved.items():
            setattr(core.ARGS, k, v)
        career.CTM, records.RECORDS = saved_g
        shutil.rmtree(tmp, ignore_errors=True)
    if fails:
        print("career boards self-test FAILED:\n  " + "\n  ".join(fails) + "\n--- log ---\n" + out.getvalue()[-6000:])
        return 1
    print("career boards self-test passed (round K8: a career event's race of kind ctm, its heats and riders, the runs "
          "on the open board tagged solo beside an open run, coop, the top-10 version 3 log kept, XP and no rating, "
          "the badges, a quit; the progress boards, both APIs; the wipe; today's reads without --ctm; round K11b: a "
          "co-op Freestyle event's race, riders and runs)")
    return 0
