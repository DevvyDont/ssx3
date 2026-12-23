"""Quick Match's searches and matches."""
import os
import queue
import shutil
import sys
import tempfile
import time

from .. import (
    accounts, api, core, courses, fixture, matchmaking, parties, races, ranked_queue, ranked_rating, records,
    server_exe, social)


def matchmaking_self_test():  # noqa: C901
    """Round MM (HUB.md 57): several searches at once (POST /v1/queue `picks`), made-up riders only, with faked
    clocks and a stand-in for the race server's start. Ranked: two picks, one matches and the rider leaves the other
    in the same step (no second Match found); both able to match in the same tick (one match; the other queue keeps
    its rider); Cancel leaves every queue; a call-off puts each rider back in all its picks; other picks re-search,
    the same ones keep the search. Refused (400): a mixed list, an empty one, nine picks, an unknown ladder, a mode
    out of range. A party of 2 (round SP): ranked Race + Showoff a duo on Race, Showoff alone 409 party; a member's
    409; casual Race + Showoff searches Race, Showoff alone 409 party in the game's words; Race + Jam one entry for
    both; a party of 3: ranked 409 party (duos, solo), Race + Jam + Showoff searches Race and Jam. Quick Match picks: a match takes the group out of every
    queue, the found status names the pick; the same tick on two keys makes one match. queue.status's picks rows,
    presence's picks; old single-pick clients unchanged (the old fields, a single search matching a multi-pick
    searcher, the old switch rules)."""
    import io
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
             core.ARGS.lobby_max, core.ARGS.crash_dir,
             core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.exe, core.ARGS.runs, core.ARGS.vote,
             core.ARGS.showoff, core.ARGS.track, core.ARGS.preset,
             core.ARGS.test_force_event, core.ARGS.ranked_level, records.RECORDS, ranked_rating.RM,
             dict(server_exe.SERVER_KEYS))
    tmp = tempfile.mkdtemp(prefix="ssx3_mm_test_")
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.social, core.ARGS.crash_dir = None, "", "", False, "on", ""
    core.ARGS.rate, core.ARGS.lobby_max, core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.vote = (1000.0,
                                                                                                        1000.0), 6, 60.0, 30.0, 20.0
    core.ARGS.exe, core.ARGS.runs, core.ARGS.showoff, core.ARGS.track, core.ARGS.preset = "", os.path.join(tmp,
                                                                                                           "runs"), None, None, ""
    core.ARGS.test_force_event, core.ARGS.ranked_level = None, 0
    os.makedirs(core.ARGS.runs, exist_ok=True)
    server_exe.SERVER_KEYS.clear()
    server_exe.SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": False,
                                   "dropin": False,
                                   "dropin_heats": False, "min_humans": True, "builds": set()})
    records.RECORDS, ranked_rating.RM = None, ranked_rating.RankedMem()
    ranked_rating.RM.gate = 1
    out, real, real_time, real_mono = io.StringIO(), sys.stdout, time.time, time.monotonic
    wall, mono = [float(fixture.FIXTURE_T0)], [9000.0]
    fails, started, checks = [], [], [0]
    real_start, real_check = races.start_race, ranked_queue.ranked_check

    def check(what, cond):
        checks[0] += 1
        if not cond:
            fails.append(what)

    def mk(name, i):
        a = accounts.Account(987660001 + i, name, "email")
        a.name_set, a.created = True, wall[0]
        a.events = queue.Queue()
        core.S.accounts[a.id] = a
        return a

    def call(acc, method, path, body=None):
        try:
            with core.LOCK:
                obj = api.route(method, path, acc, dict(body or {}))
            st = 200
        except core.Fail as f:
            st, obj = f.status, dict(f.extra, error=f.word, message=f.message)
        return st, obj

    def drain(acc):
        got = []
        while acc.events is not None and not acc.events.empty():
            got.append(acc.events.get())
        return got

    def founds(acc):
        return [d["queue"] for k, d in drain(acc) if k == "queue.status" and d["queue"]["state"] == "found"]

    def qstep():
        with core.LOCK:
            matchmaking.queue_step()

    def fake_check(acc, ladder):                # (no records here: ranked's own checks are R2's suite's)
        if ladder not in ranked_rating.LADDERS:
            raise core.Fail(400, "bad_request", "ranked: race or freestyle.")
        if acc.banned:
            raise core.Fail(403, "locked", "Ranked opens at level 1.")

    def fake_start(humans, track, lobby, rules=None, ranked="", duos=()):
        r = races.Race(humans, track, lobby, rules, ranked, duos)
        r.state = "racing"
        r.dir = os.path.join(tmp, f"race{r.id}")
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        open(r.log_path, "w").close()
        r.joined = {}
        core.S.races[r.id] = r
        for a in humans:
            a.race = r
        started.append(r)
        return r

    def reset():
        with core.LOCK:
            core.S.queue.clear()
            core.S.parties.clear()
            core.S.social_invites.clear()
            core.S.invite_cooldowns.clear()
            core.S.invite_sent.clear()
            for a in core.S.accounts.values():
                a.party, a.ticket, a.race, a.ranked_mate, a.lobby = None, None, None, None, None
                a.busy, a.party_boot = ("", 0.0), False
        started.clear()
        for a in core.S.accounts.values():
            drain(a)

    def rows_ok():
        rows = [e[0] for e in core.S.queue]
        return len({a.id for a in rows}) == len(rows) and all(bool(a.ticket) == any(x is a for x in rows)
                                                              for a in core.S.accounts.values())

    def in_queue(a, key):
        return any(x is a and key in matchmaking.qkeys(x) for x, _ in core.S.queue)

    RR, RS = ("ranked", "", "race"), ("ranked", "", "freestyle")     # (UR / LM: a request's showoff is freestyle)
    BOTH = {"picks": [{"ranked": "race"}, {"ranked": "showoff"}]}
    accs = [mk(f"Mm{c}", i) for i, c in enumerate("ABCDEFGHIJ")]
    A, B, C, D, E, F, G, H, I, J = accs
    sys.stdout = out
    time.time, time.monotonic = (lambda: wall[0]), (lambda: mono[0])
    races.start_race, ranked_queue.ranked_check = fake_start, fake_check
    try:
        # 1. two ranked picks: Showoff pairs A with B; A leaves the Race queue in the same step (C, D stay)
        st, r = call(A, "POST", "/v1/queue", BOTH)
        rows = r.get("queue", {}).get("picks", [])
        check(f"two ranked picks: one search, a row each ({st}, {rows})", st == 200 and matchmaking.qkeys(A) == [RR, RS]
              and [x.get("ranked") for x in rows] == ["race", "freestyle"] and r["queue"]["ranked"] == "race"
              and all(x["needed"] == ranked_rating.RANKED_SIZE[x["ranked"]] for x in rows) and len(core.S.queue) == 1)
        call(C, "POST", "/v1/queue", {"ranked": "race"})        # old single-pick clients
        call(D, "POST", "/v1/queue", {"ranked": "race"})
        qstep()
        check("Race alone (3 riders, under a minute) and Showoff alone (A): nothing yet",
              not started and len(core.S.queue) == 3)
        drain(A)
        call(B, "POST", "/v1/queue", {"ranked": "showoff"})
        qstep()
        fa = founds(A)
        check(f"the Showoff pair forms: A and B; A out of the Race queue too ({[x.humans for x in started]})",
              len(started) == 1 and set(started[0].humans) == {A, B} and started[0].ranked == "freestyle"
              and not A.ticket and not in_queue(A, RR) and in_queue(C, RR) and in_queue(D, RR) and rows_ok())
        check(f"A hears one Match found, naming Showoff ({fa})", len(fa) == 1 and fa[0].get("pick") == {"ranked":
                                                                                                    "freestyle"})
        mono[0] += 61
        qstep()
        check("a minute on: the Race queue (C, D) can't start without A; A hears nothing more",
              len(started) == 1 and not founds(A) and len(core.S.queue) == 2)
        # 2. both able to match in the same tick: one match (Race first), B stays in the Showoff queue
        reset()
        for x in (A, C, D):
            call(x, "POST", "/v1/queue", BOTH if x is A else {"ranked": "race"})
        qstep()
        mono[0] += 61
        call(B, "POST", "/v1/queue", {"ranked": "showoff"})
        drain(A)
        qstep()
        fa = founds(A)
        check(f"the same tick: Race (A, C, D after a minute) and Showoff (A, B) both could: one match ("
              f"{[(sorted(a.name for a in x.humans), x.ranked) for x in started]})",
              len(started) == 1 and set(started[0].humans) == {A, C, D} and started[0].ranked == "race"
              and len(fa) == 1 and fa[0].get("pick") == {"ranked": "race"} and B.ticket and in_queue(B, RS)
              and not A.ticket and rows_ok())
        qstep()
        check("the next tick: B alone stays searching, no second match for A", len(started) == 1 and B.ticket
              and not founds(A))
        # 3. a call-off: back in all its picks (A Race and Showoff, C and D Race), at the front
        r1 = started[0]
        r1.no_shows = set()
        with core.LOCK:
            ranked_rating.ranked_after(r1, "called_off")
        check(f"a call-off: each back in all its picks ({[(a.name, matchmaking.qkeys(a)) for a, _ in core.S.queue]})",
              matchmaking.qkeys(A) == [RR, RS] and matchmaking.qkeys(C) == [RR] and A.ticket and C.ticket and D.ticket
              and core.S.queue[-1][0] is B and rows_ok())
        # 4. Cancel leaves every queue
        st, r = call(A, "DELETE", "/v1/queue")
        check("Cancel: out of both queues", st == 200 and r["queue"]["state"] == "idle" and not A.ticket
              and not in_queue(A, RR) and not in_queue(A, RS) and rows_ok())
        # 5. other picks re-search; the same ones (any order) keep the search
        reset()
        call(A, "POST", "/v1/queue", {"picks": [{"ranked": "race"}]})
        t1 = A.ticket
        mono[0] += 5
        call(A, "POST", "/v1/queue", BOTH)
        t2 = A.ticket
        st, r = call(A, "POST", "/v1/queue", {"picks": [{"ranked": "showoff"}, {"ranked": "race"}]})
        check(f"other picks: a new search; the same picks: kept ({t1}, {t2}, {A.ticket})", t1 and t2 and t1 != t2
              and A.ticket == t2 and matchmaking.qkeys(A) == [RR, RS] and r["queue"]["elapsed_ms"] == 0
              and len(core.S.queue) == 1)
        # 6. refusals
        reset()
        bad = [{"picks": [{"ranked": "race"}, {"mode": 0}]}, {"picks": []}, {"picks": [{"mode": 0}] * 9},
               {"picks": [{"ranked": "duo"}]}, {"picks": [{"mode": 7}]}, {"picks": [{"mode": -1}]},
               {"picks": "race"}]
        got = [call(A, "POST", "/v1/queue", b)[:2] for b in bad]
        check(f"refused: mixed, empty, nine, an unknown ladder, modes out of range, not a list ({got})",
              all(s == 400 and o["error"] == "bad_request" for s, o in got) and not A.ticket and not core.S.queue
              and "together" in got[0][1]["message"])
        # 7. Quick Match picks: a Showoff pair with an old client; A leaves its Race and Jam queues
        reset()
        courses.QUEUE_RNG.seed(7)
        st, r = call(A, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 1, "format": "jam"},
                                                        {"mode": 2, "format": "showoff"}]})
        rows = r["queue"].get("picks", [])
        check(f"three casual picks: one entry, three rows ({rows})", st == 200 and len(rows) == 3
              and set(matchmaking.qkeys(A)) == {("race", "", ""), ("slopestyle", "jam", ""), ("bigair", "showoff", "")}
              and {(x["mode"], x["format"]) for x in rows} == {(0, ""), (1, "jam"), (2, "showoff")}
              and all("found" in x and "needed" in x for x in rows) and len(core.S.queue) == 1)
        st, r = call(B, "POST", "/v1/queue", {"mode": 2, "format": "showoff"})
        mono[0] += 1                # (round MF: A's Showoff with B seats as many as its Race with C: B searched first)
        call(C, "POST", "/v1/queue", {"mode": 0})
        check(f"an old client's single search: the old fields and one row ({r['queue']})", st == 200
              and r["queue"]["state"] == "searching" and r["queue"]["needed"] == 2 and "members" in r["queue"]
              and len(r["queue"]["picks"]) == 1 and r["queue"]["picks"][0]["format"] == "showoff")
        drain(A)
        qstep()
        fa = founds(A)
        check(f"the Showoff key pairs A (three picks) with B (one): A out of Race and Jam, C stays ("
              f"{[(sorted(a.name for a in x.humans), x.track.get('format')) for x in started]}, {fa})",
              len(started) == 1 and set(started[0].humans) == {A, B} and started[0].track.get("format") == "showoff"
              and not A.ticket and not in_queue(A, ("race", "", "")) and in_queue(C, ("race", "", ""))
              and len(fa) == 1 and fa[0].get("pick") == {"mode": 2, "event": "bigair", "format": "showoff"}
              and rows_ok())
        # 8. Quick Match, the same tick on two keys: one match
        reset()
        call(A, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 1, "format": "jam"}]})
        call(B, "POST", "/v1/queue", {"mode": 1, "format": "jam"})
        for x in (C, D):
            call(x, "POST", "/v1/queue", {"mode": 0})
        mono[0] += 61
        drain(A)
        qstep()
        fa = founds(A)
        check(f"Race (A, C, D + AI) and Jam (A, B) due together: one match ({len(started)}, {fa})",
              len(started) == 1 and A in started[0].humans and len(fa) == 1 and not A.ticket and rows_ok())
        qstep()
        check("and A is never in a second one", sum(A in x.humans for x in started) == 1 and rows_ok())
        # 9. presence: a friend sees the casual picks; a ranked search none
        reset()
        with core.LOCK:
            social.friends_make(A, E)
        call(A, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 3, "format": "jam"}]})
        pr = next(f["presence"] for f in call(E, "GET", "/v1/friends")[1]["social"]["friends"] if f["name"] == "MmA")
        check(f"presence: searching with both picks ({pr})", pr["state"] == "searching"
              and len(pr.get("picks", [])) == 2 and {(x["event"], x["format"]) for x in pr["picks"]}
              == {("race", ""), ("superpipe", "jam")})
        call(A, "POST", "/v1/queue", BOTH)
        pr = next(f["presence"] for f in call(E, "GET", "/v1/friends")[1]["social"]["friends"] if f["name"] == "MmA")
        check(f"presence: a ranked search shows no picks ({pr})", pr["state"] == "searching" and "picks" not in pr
              and pr["event"] == "")
        # 10. a party of 2 (round SP: what a party can't play left out, refused only when nothing is left): ranked
        #     Race + Showoff a duo on Race; Showoff alone refused; casual Race + Showoff (a 0.9.4 game's search after
        #     its rider ticked Showoff alone) searches Race; Showoff alone refused in the game's words; then 3 riders
        reset()

        def join_party(leader, b):
            with core.LOCK:
                social.friends_make(leader, b)
            call(leader, "POST", "/v1/party/invite", {"name": b.name})
            inv = call(b, "GET", "/v1/friends")[1]["social"]["invites"]
            call(b, "POST", f"/v1/invites/{inv[0]['id'] if inv else 'NOPE'}/accept")

        join_party(F, G)
        check("a party of 2", F.party is not None and F.party is G.party and F.party.size() == 2)
        s1 = call(F, "POST", "/v1/queue", BOTH)
        s2 = call(G, "POST", "/v1/queue", {"picks": [{"ranked": "race"}]})
        t1 = F.ticket
        s3 = call(F, "POST", "/v1/queue", {"picks": [{"ranked": "race"}]})
        check(f"party ranked Race + Showoff: a duo on Race, Showoff left out; a member 409 party; Race again kept "
              f"({s1[0]}, {s2[0]}, {s3[0]})", s1[0] == 200 and t1 and t1 == G.ticket and F.ranked_mate is G
              and matchmaking.qkeys(F) == matchmaking.qkeys(G) == [RR] and s1[1]["queue"]["duo"] is True
              and s2[0] == 409
              and s3[0] == 200 and F.ticket == t1 and rows_ok())
        s4 = call(F, "POST", "/v1/queue", {"picks": [{"ranked": "showoff"}]})
        s4b = call(F, "POST", "/v1/queue", {"ranked": "freestyle"})
        check(f"party ranked Showoff alone (picks, the old single search): 409 party, solo; the duo's search stays "
              f"({s4}, {s4b[0]})", s4 == s4b == (409, {"error": "party", "message": parties.PARTY_WORDS["solo"]})
              and F.ticket == t1 and matchmaking.qkeys(F) == [RR])
        s5 = call(F, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 1, "format": "showoff"},
                                                     {"mode": 2, "format": "showoff"}]})
        rows5 = s5[1].get("queue", {}).get("picks", [])
        check(f"party casual Race + Showoff (a 0.9.4 game's): Race searched, Showoff left out ({s5[0]}, {rows5})",
              s5[0] == 200 and F.ticket and F.ticket == G.ticket and F.ticket != t1
              and matchmaking.qkeys(F) == matchmaking.qkeys(G) == [("race", "", "")] and len(rows5) == 1
              and not F.ranked_mate and rows_ok())
        t5 = F.ticket
        s6 = call(F, "POST", "/v1/queue", {"picks": [{"mode": 1, "format": "showoff"},
                                                     {"mode": 3, "format": "showoff"}]})
        s6b = call(F, "POST", "/v1/queue", {"mode": 2, "format": "showoff"})
        check(f"party Showoff alone (picks, the old single search): 409 party in the game's words, no 1v1 ({s6}, "
              f"{s6b[0]}); the search stays", s6 == s6b == (409, {"error": "party",
                                                                 "message": "A party plays Showoff in a lobby."})
              and F.ticket == G.ticket == t5 and matchmaking.qkeys(F) == [("race", "", "")])
        s7 = call(F, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 2, "format": "jam"}]})
        check(f"party Race + Jam: one entry, both picks for both ({s7[0]})", s7[0] == 200 and F.ticket == G.ticket
              and set(matchmaking.qkeys(F)) == set(matchmaking.qkeys(G)) == {("race", "", ""), ("bigair", "jam", "")}
              and len(s7[1]["queue"]["picks"]) == 2 and rows_ok())
        call(F, "DELETE", "/v1/queue")
        join_party(F, H)
        s8 = call(F, "POST", "/v1/queue", BOTH)
        s8b = call(F, "POST", "/v1/queue", {"picks": [{"ranked": "showoff"}]})
        s9 = call(F, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 2, "format": "jam"},
                                                     {"mode": 2, "format": "showoff"}]})
        check(f"a party of 3: ranked Race + Showoff 409 duos, Showoff alone 409 solo, Race + Jam + Showoff searches "
              f"Race and Jam ({s8[0]}, {s8b[0]}, {s9[0]})", F.party.size() == 3
              and s8 == (409, {"error": "party", "message": parties.PARTY_WORDS["duos"]})
              and s8b == (409, {"error": "party", "message": parties.PARTY_WORDS["solo"]}) and s9[0] == 200
              and F.ticket == G.ticket == H.ticket
              and set(matchmaking.qkeys(H)) == {("race", "", ""), ("bigair", "jam", "")}
              and rows_ok())
        # 11. the old switch rules: an old client's ranked search from Quick Match, and back
        reset()
        call(H, "POST", "/v1/queue", {"mode": 0})
        th = H.ticket
        call(H, "POST", "/v1/queue", {"mode": 1, "format": "jam"})
        k1 = list(matchmaking.qkeys(H))
        call(H, "POST", "/v1/queue", {"ranked": "race"})
        k2, t2 = list(matchmaking.qkeys(H)), H.ticket
        call(H, "POST", "/v1/queue", {"mode": 0})
        check(f"old clients: a second Quick Match keeps the first ({k1}); ranked replaces it ({k2}); and back",
              k1 == [("race", "", "")] and H.ticket and k2 == [RR] and t2 != th
              and matchmaking.qkeys(H) == [("race", "", "")]
              and rows_ok())
        # 12. the ranked queue behind --ranked-queue (off by default since the user's merge): the real check refuses
        reset()
        core.ARGS.ranked_queue = False
        try:
            real_check(H, "race")
            off = None
        except core.Fail as e:
            off = (e.status, e.word)
        s6 = call(H, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 2, "format": "jam"}]})
        check(f"--ranked-queue off: a ranked search 503 no_ranked ({off}); Quick Match picks still search ({s6[0]})",
              off == (503, "no_ranked") and s6[0] == 200 and len(matchmaking.qkeys(H)) == 2)
        core.ARGS.ranked_queue = True
    finally:
        core.ARGS.ranked_queue = True
        sys.stdout = real
        time.time, time.monotonic = real_time, real_mono
        races.start_race, ranked_queue.ranked_check = real_start, real_check
        (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
         core.ARGS.lobby_max, core.ARGS.crash_dir,
         core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.exe, core.ARGS.runs, core.ARGS.vote, core.ARGS.showoff,
         core.ARGS.track, core.ARGS.preset,
         core.ARGS.test_force_event, core.ARGS.ranked_level, records.RECORDS, ranked_rating.RM, sk) = saved
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(sk)
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("matchmaking self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"matchmaking self-test: {'OK' if not fails else 'FAILED'} ({checks[0]} checks: two ranked picks, one "
          "matching; both due in one tick; Cancel; a call-off back in all picks; picks changed and kept; refusals; "
          "Quick Match picks with an old client; a party's picks: what it can't play left out; presence's picks; "
          "old switch rules; the ranked queue off)")
    return 1 if fails else 0
