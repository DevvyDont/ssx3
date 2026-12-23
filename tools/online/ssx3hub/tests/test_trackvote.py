"""The track vote and the match lobby."""
import os
import queue
import shutil
import sys
import tempfile
import time
import types

from .. import (
    accounts, api, core, courses, fixture, matchmaking, races, ranked_rating, records, server_exe, social, trackpacks,
    trackvote)

TRICK_EVENTS = ("slopestyle", "bigair", "superpipe")    # Matchmaking's Trick events ticks


def trackvote_self_test():  # noqa: C901
    """Round TV1 (TRACKVOTE.md 9's list; HUB.md 63): matchmaking's track vote and the match lobby, made-up riders only,
    faked clocks, the race server's start a stand-in (the real start_race and its descriptor check run). The pools
    (the backcountry under Slopestyle, the Marathons in Race and Jam only, Track Packs by conversion; each track passes
    the hub's own checks and its descriptor the race server's); one queue per format and the events' overlap; the
    ballot (2 tracks and Random), the marathon share, Random never a Marathon nor on the ballot, the repeat rule; the
    votes (a majority, a tie a fair draw, no votes a draw of all three, an early end only when full and all voted, a
    changed vote, refusals); match.found / match.vote / match.decided and the race's id, reveal and match.found; the
    server slot held by a vote; joiners (events, Track Packs, an older client, a party that doesn't fit); leavers (a
    Jam closes, the other back at its place; a Race carries on; DELETE /v1/queue; no cooldown); a party voting as
    individuals and leaving whole; a mixed-build match (a random track at once, Race Again); the match lobby (back,
    Go again, the timer and its late rider, a joiner in the next vote, every rider picked, too few riders, Leave,
    no host's calls, no joins by code); the pair guard's input (a repeat recorded as a lobby's); the hub log. Round MF
    (TRACKVOTE.md 13): two humans at least (a lone searcher never matched; a Race left with one closes; a Race lobby's
    one rider going again back to searching), the format a fair draw among what everyone ticked (two riders: about a
    third each over 300 seeded draws; three: Race or Jam), the fallback to the format that seats the most, a party of
    two at once, a friend's presence in a vote. Round ML (TRACKVOTE.md 14): at the timer the riders back without a pick
    vote with the Go again riders (a Jam, a Race) and ride; only the riders still on the results are left out, with
    "Your group started the next event." when the next vote starts and "Your match lobby closed." when none does
    (nobody back; the one back left; a Showoff's one back rider goes back to the queue)."""
    import io
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
             core.ARGS.lobby_max, core.ARGS.crash_dir,
             core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.exe, core.ARGS.runs, core.ARGS.vote,
             core.ARGS.showoff, core.ARGS.track, core.ARGS.preset,
             core.ARGS.test_force_event, core.ARGS.ranked_level, core.ARGS.track_vote, core.ARGS.marathon_share,
             core.ARGS.again_wait,
             core.ARGS.test_trackvote, records.RECORDS, ranked_rating.RM, dict(server_exe.SERVER_KEYS),
             dict(trackpacks.PACKS))
    saved_up = (list(races.SERVER_UP), getattr(core.ARGS, "server_up", 0.0))  # round TV2p
    races.SERVER_UP.clear()
    core.ARGS.server_up = 0.0
    tmp = tempfile.mkdtemp(prefix="ssx3_tv_test_")
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.social, core.ARGS.crash_dir = None, "", "", False, "on", ""
    core.ARGS.rate, core.ARGS.lobby_max, core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.vote = (1000.0,
                                                                                                        1000.0), 6, 60.0, 30.0, 20.0
    core.ARGS.exe, core.ARGS.runs, core.ARGS.showoff, core.ARGS.track, core.ARGS.preset = "stand-in", os.path.join(tmp,
                                                                                                                   "runs"), None, None, ""
    core.ARGS.test_force_event, core.ARGS.ranked_level, core.ARGS.test_trackvote = None, 0, False
    core.ARGS.track_vote, core.ARGS.marathon_share, core.ARGS.again_wait = 15.0, 0.15, 45.0
    os.makedirs(core.ARGS.runs, exist_ok=True)
    server_exe.SERVER_KEYS.clear()
    server_exe.SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": True,
                                   "dropin": False,
                                   "dropin_heats": False, "dropin_trick": False, "min_humans": True, "builds": set()})
    trackpacks.PACKS.update(tracks=[{"game": "tricky", "pack": 1, "engine": "TRK_TEST", "title": "Test Pack Course",
                                     "modes": ("race", "jam", "showoff", "freeride"), "hash": "ab" * 32,
                                     "board": "ab" * 32,
                                     "order": 1, "clock": 6000, "dir": tmp}])
    records.RECORDS, ranked_rating.RM = None, ranked_rating.RankedMem()
    out, real, real_time, real_mono = io.StringIO(), sys.stdout, time.time, time.monotonic
    wall, mono = [float(fixture.FIXTURE_T0)], [9000.0]
    fails, checks, started, draws = [], [0], [], "not run"
    real_timer, real_start_m, real_vote_timer = trackvote.pending_timer, races.Race.start, races.Race.vote_timer
    capable = set()

    def check(what, cond):
        checks[0] += 1
        if not cond:
            fails.append(what)

    def mk(name, i, tv=True, packs=True):
        a = accounts.Account(987640001 + i, name, "email")
        a.name_set, a.created = True, wall[0]
        a.events = queue.Queue()
        a.tracks = {"TRK_TEST": "ab" * 8} if packs else {}
        if tv:
            capable.add(a.id)
            a.features = frozenset({trackvote.TRACKVOTE_FEATURE})
        core.S.accounts[a.id] = a
        return a

    def call(acc, method, path, body=None):
        core.FEATURES.set(trackvote.TRACKVOTE_FEATURE if acc.id in capable else "")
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

    def kinds(acc):
        return [k for k, _ in drain(acc)]

    def qstep(secs=0.0):
        mono[0] += secs
        with core.LOCK:
            matchmaking.queue_step()

    def fake_start_m(self):                     # Race.start: no server (start_race's own checks all ran)
        self.dir = os.path.join(tmp, f"race{self.id}")
        os.makedirs(self.dir, exist_ok=True)
        self.log_path = os.path.join(self.dir, "server.log")
        open(self.log_path, "w").close()
        self.state = "racing"
        started.append(self)

    def finish(r):
        """R's end from a made-up log: every rider places in slot order."""
        n = len(r.humans) + r.ai
        with open(r.log_path, "w") as f:
            f.write("[race] race 1 standings (rider: place, final score): " + "; ".join(
                f"{s}: place {s + 1}, score {7000 + 100 * s}" for s in range(n)) + "\n"
                + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(n)) + "\n")
        r.proc = None
        with core.LOCK:
            r.finish()

    def reset():
        with core.LOCK:
            core.S.queue.clear()
            core.S.pending.clear()
            core.S.lobbies.clear()
            core.S.races.clear()
            core.S.parties.clear()
            core.S.max_races = 0
            for a in core.S.accounts.values():
                a.party, a.ticket, a.race, a.lobby, a.pending, a.mm_tracks = None, None, None, None, None, []
        started.clear()
        for a in core.S.accounts.values():
            drain(a)

    def search(acc, fmt, events=("slopestyle", "bigair", "superpipe")):
        picks = [{"mode": 0}] if not fmt else [{"mode": courses.QUEUE_EVENTS.index(e), "format": fmt} for e in events]
        return call(acc, "POST", "/v1/queue", {"picks": picks})

    def one_pending():
        return next(iter(core.S.pending.values()), None)

    accs = [mk(f"Tv{c}", i) for i, c in enumerate("ABCDEFGHIJ")]
    A, B, C, D, E, F, G, H, I, J = accs
    O = mk("TvOld", 20, tv=False)               # an older client (no X-SSX3-Features)
    N = mk("TvNoPack", 21, packs=False)         # no Track Packs added
    sys.stdout = out
    time.time, time.monotonic = (lambda: wall[0]), (lambda: mono[0])
    trackvote.pending_timer = lambda p: None
    races.Race.start, races.Race.vote_timer = fake_start_m, (lambda self: None)
    try:
        # 1. the pools
        race_pool = trackvote.mm_pool("", {"race"}, [A, B])
        keys = [trackvote.track_key(t) for t in race_pool]
        check(f"Race pool: 5 races, the backcountry's 3, the 3 Marathons, the pack's course ({keys})", keys == [
            "race:0", "race:1", "race:2", "race:3", "race:4", "backcountry:14", "backcountry:15", "backcountry:16",
            "marathon:14", "marathon:15", "marathon:16", "pack:1:TRK_TEST"])
        jam_ss = [trackvote.track_key(t) for t in trackvote.mm_pool("jam", {"slopestyle"}, [A])]
        check(f"Jam on Slopestyle: its 3, the backcountry's, the Marathons', the pack's ({jam_ss})", jam_ss == [
            "slopestyle:5", "slopestyle:6", "slopestyle:7", "backcountry:14", "backcountry:15", "backcountry:16",
            "marathon:14", "marathon:15", "marathon:16", "pack:1:TRK_TEST"])
        so = [trackvote.track_key(t) for t in trackvote.mm_pool("showoff", {"slopestyle", "bigair"}, [A, N])]
        check(f"Showoff: no Marathons; no pack course when a rider lacks it ({so})", so == [
            "slopestyle:5", "slopestyle:6", "slopestyle:7", "bigair:8", "bigair:9", "bigair:10", "backcountry:14",
            "backcountry:15", "backcountry:16"])
        B.tracks = {"TRK_TEST": "cd" * 8}       # another conversion
        check("a pack course only in the same conversion", all(t["type"] != "pack" for t in trackvote.mm_pool(
            "", {"race"}, [A, B])) and not trackvote.mm_pool("", {"race"}, [A, B],
                                                             marathons=False)[-1].get("type") == "marathon")
        B.tracks = {"TRK_TEST": "ab" * 8}
        bad = []
        for fmt, evs in (("", {"race"}), ("jam", set(TRICK_EVENTS)), ("showoff", set(TRICK_EVENTS))):
            for t in trackvote.mm_pool(fmt, evs, [A, B]):
                ev = courses.track_event(t)
                rules = trackvote.mm_rules(t, fmt)
                why = courses.track_problem(t, ev) or courses.mode_problem(t, rules)
                r = races.Race([A, B], t, None, rules, rid=999)
                why = why or races.descriptor_problem(r.descriptor())
                if why or (ev in ("race",) and r.ai != 4) or (ev in courses.MARATHON + courses.TRICK and r.ai):
                    bad.append((fmt, trackvote.track_key(t), ev, r.ai, why))
        check(f"every pool track passes the hub's checks and the race server's descriptor check; a Race fills with "
              f"AI (the backcountry's too), a Marathon and the trick events none ({bad})", not bad)

        # 2. one queue per format, the events' overlap, the vote's start (match.found)
        reset()
        search(A, "jam", ("slopestyle", "bigair"))
        search(B, "jam", ("superpipe",))
        search(C, "jam", ("bigair",))
        qstep()                                 # (round MF: two humans match at once; no 60 s wait)
        p = one_pending()
        check(f"Jam: A (SS, BA) and C (BA) match, B (SP) does not ({p and [a.name for a in p.humans]}, "
              f"{p and p.events})", p is not None and p.humans == [A, C] and p.events == {"bigair"}
              and B.ticket and not A.ticket and A.pending is p)
        ev = dict(drain(A))
        m = (ev.get("match.found") or {}).get("match", {})
        v = m.get("vote", {})
        check(f"match.found: the vote ({v})", m.get("id") == p.id and m.get("matchmade") and m.get("track") is None
              and [o["option"] for o in v.get("options", [])] == [0, 1, 2] and v["options"][2]["random"]
              and all(o["track"]["type"] == "bigair" for o in v["options"][:2]) and v.get("ends_in_ms") == 15000
              and v.get("mine") == -1 and v.get("votes") == [] and v.get("open_slots") == 4 and v["format"] == "jam"
              and len(m.get("riders", [])) == 2 and m.get("starts_in_ms") == 17000
              and ev.get("queue.status", {}).get("queue", {}).get("state") == "found")

        # 3. votes: a changed vote, refusals, no early end while not full, the end at 15 s, race id and reveal
        st1, _ = call(A, "POST", f"/v1/matches/{p.id}/vote", {"option": 1})
        st2, r2 = call(A, "POST", f"/v1/matches/{p.id}/vote", {"option": 0})
        st3, _ = call(A, "POST", f"/v1/matches/{p.id}/vote", {"option": 7})
        st4, _ = call(B, "POST", f"/v1/matches/{p.id}/vote", {"option": 0})
        call(C, "POST", f"/v1/matches/{p.id}/vote", {"option": 0})
        drain(C)
        check(f"a vote changed counts once; bad option 400; not in it 409 ({st1}, {st2}, {st3}, {st4})",
              (st1, st2, st3, st4) == (200, 200, 400, 409) and r2["match"]["vote"]["mine"] == 0
              and r2["match"]["vote"]["options"][0]["voters"] == [A.id] and p.state == "voting")
        check("all voted but not full: no early end", p.state == "voting" and not started)
        qstep(15)
        r = started[-1] if started else None
        dec = [d for k, d in drain(C) if k == "match.decided"]
        check(f"at 15 s: decided (option 0: 2 votes), its race keeps the id, the reveal's 2 s ({dec})",
              r is not None and r.id == p.id and r.trackvote and r.found_s == trackvote.REVEAL_S and dec
              and dec[0]["option"] == 0 and dec[0]["track"] == p.options[0]["track"] and r.track == dec[0]["track"]
              and r.match_json()["vote"]["state"] == "decided" and r.match_json()["matchmade"]
              and A.mm_tracks == [trackvote.track_key(r.track)] and "the vote ended: " in out.getvalue())
        check(f"no server timed yet: Loading's countdown is the reveal's 2 s "
              f"({dec and dec[0]['match']['starts_in_ms']}, {r and r.match_json()['starts_in_ms']})",
              dec and dec[0]["match"]["starts_in_ms"] == 2000
              and r.match_json()["starts_in_ms"] == 2000 and r.starts_at == mono[0] + trackvote.REVEAL_S)

        # 3b. round TV2p (TRACKVOTE.md 15): the countdown ends at race.ready: the servers' starts timed (the median
        # of the last 5, plus SERVER_UP_MARGIN), match.decided and the race's match.found say the time left to the
        # deadline race.ready waits for; a Race of an older client's match too; --server-up before any is timed
        ests = [races.server_up_estimate()]
        for secs in (6.0, 7.2, 5.8, 6.4, 30.0, 6.6, 6.2):
            races.server_up_note(secs)
            ests.append(round(races.server_up_estimate(), 3))
        core.ARGS.server_up = 8.0
        up_arg = races.server_up_estimate()     # (timed starts win over --server-up)
        races.SERVER_UP.clear()
        up_none = races.server_up_estimate()
        core.ARGS.server_up = 0.0
        check(
            f"the server-start estimate: none 0, then the median of the last 5 + {races.SERVER_UP_MARGIN} s ({ests}); "
            f"--server-up 8 before any ({up_none}) but not after ({up_arg})",
            ests == [0.0, 6.25, 6.85, 6.25, 6.45, 6.65, 6.85, 6.65] and up_none == 8.0 and up_arg == 6.65)
        for secs in (6.0, 6.5, 6.2):
            races.server_up_note(secs)
        reset()
        search(F, "showoff", ("bigair",))
        search(G, "showoff", ("bigair",))
        qstep()
        p = one_pending()
        voting = dict(drain(F)).get("match.found", {}).get("match", {}).get("starts_in_ms")
        qstep(15)
        r = started[-1] if started else None
        dec = [d for k, d in drain(F) if k == "match.decided"]
        rm0 = r and r.match_json()["starts_in_ms"]
        mono[0] += 4.0
        rm4 = r and r.match_json()["starts_in_ms"]
        mono[0] += 4.0
        rm8 = r and r.match_json()["starts_in_ms"]
        check(f"a voted match with servers timed at 6.0-6.5 s: match.found while voting says the vote and 6.45 s "
              f"({voting}); match.decided 6.45 s ({dec and dec[0]['match']['starts_in_ms']}); the race's match.found "
              f"the time left to race.ready's deadline ({rm0}, 4 s later {rm4}, past it {rm8})",
              voting == 15000 + 6450 and dec and dec[0]["match"]["starts_in_ms"] == 6450 and r is not None
              and r.starts_at == p.starts_at and rm0 == 6450 and rm4 == 2450 and rm8 == 0
              and abs(r.countdown_s - 6.45) < 1e-9)
        reset()
        search(O, "showoff", ("bigair",))       # an older client's match: no vote, Match found's 5 s or the start
        search(H, "showoff", ("bigair",))
        qstep()
        r = started[-1] if started else None
        old_ms = r and r.match_json()["starts_in_ms"]
        races.SERVER_UP.clear()
        for secs in (3.0, 3.1, 3.2):
            races.server_up_note(secs)
        reset()
        search(O, "showoff", ("bigair",))
        search(I, "showoff", ("bigair",))
        qstep()
        r = started[-1] if started else None
        fast_ms = r and r.match_json()["starts_in_ms"]
        check(f"an older client's match: Match found's countdown the server's start (6.45 s: {old_ms}), never under "
              f"its 5 s ({fast_ms})", old_ms == 6450 and fast_ms == 5000 and r is not None and not r.trackvote)
        races.SERVER_UP.clear()

        # 4. ties, no votes, Random (never a Marathon, never on the ballot), the early end when full
        wins, rand_bad, nov = {}, [], set()
        for seed in range(60):
            reset()
            trackvote.VOTE_RNG.seed(seed)
            core.ARGS.marathon_share = 1.0
            search(D, "showoff", ("slopestyle",))
            search(E, "showoff", ("slopestyle",))
            qstep()
            p = one_pending()
            if seed < 20:                       # a tie between 0 and 1
                call(D, "POST", f"/v1/matches/{p.id}/vote", {"option": 0})
                call(E, "POST", f"/v1/matches/{p.id}/vote", {"option": 1})
                wins[p.winner] = wins.get(p.winner, 0) + 1
            elif seed < 40:                     # no votes
                qstep(15)
                nov.add(p.winner)
            else:                               # Random wins (both voted: full, the early end)
                call(D, "POST", f"/v1/matches/{p.id}/vote", {"option": 2})
                call(E, "POST", f"/v1/matches/{p.id}/vote", {"option": 2})
                t = started[-1].track if started else {}
                if trackvote.mm_marathon(t) or trackvote.track_key(t) in {trackvote.track_key(x)
                                                                          for x in p.cards()} or p.state != "decided":
                    rand_bad.append(trackvote.track_key(t))
        check(f"a tie: a fair draw of the tied (never Random: {wins}); no votes: all three drawn ({sorted(nov)}); "
              f"Random: never a Marathon nor a ballot track, the early end when full ({rand_bad})",
              set(wins) == {0, 1} and nov == {0, 1, 2} and not rand_bad)
        core.ARGS.marathon_share = 0.15
        # 4b. round TV2p: no votes spread over the three cards (600 seeded votes of a Showoff: each card 160-240 wins),
        # and the client is told the drawn card (match.decided's option, the vote's winner and "drawn": "none")
        spread, told_bad = [0, 0, 0], []
        trackvote.VOTE_RNG.seed(77)
        for _ in range(600):
            reset()
            search(D, "showoff", ("slopestyle",))
            search(E, "showoff", ("slopestyle",))
            qstep()
            p = one_pending()
            qstep(15)
            spread[p.winner] += 1
            dec = [d for k, d in drain(D) if k == "match.decided"]
            v = dec[0]["match"]["vote"] if dec else {}
            if not dec or dec[0]["option"] != p.winner or v.get("winner") != p.winner or v.get("drawn") != "none":
                told_bad.append(p.id)
        check(f"no votes: a fair draw of the three (600 votes: {spread}), the drawn card told ({told_bad[:3]})",
              all(160 <= c <= 240 for c in spread) and not told_bad)

        # 5. the marathon share and the repeat rule
        trackvote.VOTE_RNG.seed(5)
        n_m, two_m, so_m = 0, 0, 0
        for _ in range(3000):
            o = trackvote.mm_ballot("", {"race"}, [A])
            c = sum(1 for x in o if x.get("marathon"))
            n_m += c > 0
            two_m += c > 1
        for _ in range(300):
            so_m += any(x.get("marathon") for x in trackvote.mm_ballot("showoff", {"slopestyle"}, [A]))
        core.ARGS.marathon_share = 0.0
        zero = sum(any(x.get("marathon") for x in trackvote.mm_ballot("jam", {"slopestyle"}, [A])) for _ in range(300))
        core.ARGS.marathon_share = 0.15
        check(f"the marathon share: {n_m} of 3000 Race ballots (0.15), never two, none in a Showoff ({so_m}), none at "
              f"0 ({zero})", 360 <= n_m <= 540 and not two_m and not so_m and not zero)
        A.mm_tracks, B.mm_tracks = ["race:0", "race:1"], ["race:2", "backcountry:14"]
        lb = types.SimpleNamespace(last_track={"pack": -1, "location": 3, "type": "race"})
        seen = set()
        for _ in range(300):
            seen |= {trackvote.track_key(x["track"]) for x in trackvote.mm_ballot("", {"race"}, [A, B], lb)
                     if "track" in x}
        A.mm_tracks = ["bigair:8", "bigair:9"]
        few = set()
        for _ in range(100):
            few |= {trackvote.track_key(x["track"]) for x in trackvote.mm_ballot("showoff", {"bigair"}, [A])
                    if "track" in x}
        check(f"the repeat rule: each human's last 2 and the lobby's last left out ({sorted(seen)}); with fewer "
              f"than 2 left, the whole pool ({sorted(few)})", not seen & {"race:0", "race:1", "race:2",
                                                                       "backcountry:14", "race:3"}
              and len(seen) >= 6 and few == {"bigair:8", "bigair:9", "bigair:10"})
        A.mm_tracks, B.mm_tracks = [], []

        # 6. the server slot: a vote holds it
        reset()
        core.S.max_races = 1
        search(A, "showoff", ("bigair",))
        search(B, "showoff", ("bigair",))
        qstep()
        p = one_pending()
        search(C, "showoff", ("bigair",))
        search(D, "showoff", ("bigair",))
        qstep()
        held = len(core.S.pending) == 1 and core.S.waiting and C.ticket and matchmaking.queue_json(C)["waiting_server"]
        qstep(15)
        check(f"a vote holds the race server slot (the others wait); its race starts at the cap ({held}, "
              f"{len(started)})", held and len(started) == 1 and started[0].id == p.id)
        reset()
        core.S.max_races = 1
        search(E, "")
        search(F, "")
        search(A, "showoff", ("bigair",))
        search(B, "showoff", ("bigair",))
        qstep()
        qstep()
        check(f"two formats due, one slot: one vote (the oldest's, a Race), the other waits ({len(core.S.pending)})",
              len(core.S.pending) == 1 and one_pending().fmt == "" and core.S.waiting and A.ticket)

        # 7. joiners: events, packs, an older client, a party that doesn't fit; match.vote to the others
        reset()
        trackvote.VOTE_RNG.seed(11)
        search(A, "jam", ("bigair",))
        search(B, "jam", ("bigair",))
        qstep(61)
        p = one_pending()
        drain(A)
        search(C, "jam", ("slopestyle",))       # no overlap
        search(O, "jam", ("bigair",))           # an older client
        search(D, "jam", ("bigair", "superpipe"))
        qstep(3)
        ka, kd = kinds(A), dict(drain(D))
        jm = (kd.get("match.found") or {}).get("match", {})
        check(f"a joiner: D (BA + SP) joins with 12 s left, C (SS) and the older client don't "
              f"({[a.name for a in p.humans]}, {ka})", p.humans == [A, B, D] and C.ticket and O.ticket
              and not D.ticket and D.pending is p
              and jm.get("vote", {}).get("ends_in_ms") == 12000 and "match.vote" in ka and p.events == {"bigair"})
        p.options[0]["track"] = dict(trackvote.mm_pool("jam", {"slopestyle"}, [A])[-1])  # a pack course on the ballot
        p.options[0]["track"]["type"] = "pack"
        search(N, "jam", ("bigair", "slopestyle"))
        qstep()
        check("a joiner without the ballot's Track Packs course doesn't join it (round MF: it may match C instead)",
              N not in p.humans and N.pending is not p)
        # 8. leavers: a Race carries on; a Jam closes, the other back at its place; no cooldown
        reset()
        search(A, "", ())
        qstep(61)
        qstep(120)
        check("round MF: a lone Race searcher keeps searching (no match of one, no AI fill's wait)", not core.S.pending
              and not started and A.ticket and A.pending is None)
        search(B, "", ())
        qstep()
        p = one_pending()
        check("... a second searcher: the Race votes (two humans, open to joiners)", p is not None
              and p.humans == [A, B] and p.open_slots() == 4)
        reset()
        search(A, "jam", ("bigair",))
        t_a = mono[0]
        qstep(5)
        search(B, "jam", ("bigair",))
        qstep(61)
        p = one_pending()
        ticket_a = p.joined[A.id][1]
        st, _ = call(B, "POST", f"/v1/matches/{p.id}/leave")
        ka = dict(drain(A))
        back = next((j for a, j in core.S.queue if a is A), None)
        st2, _ = search(B, "jam", ("bigair",))
        check(f"a Jam's leaver: closed, A back at its place (joined {back} = {t_a}, its ticket), told; B searches "
              f"again at once ({st}, {st2})", st == 200 and p.id not in core.S.pending and p.state == "closed"
              and back == t_a and A.ticket == ticket_a and "match.cancelled" in ka and st2 == 200)
        reset()
        search(A, "", ())
        t_a = mono[0]
        qstep(2)
        search(B, "", ())
        search(C, "", ())
        qstep()
        p = one_pending()
        st, _ = call(C, "DELETE", "/v1/queue")
        check(f"a Race carries on with 2 (DELETE /v1/queue leaves the vote: {st})", st == 200 and p.humans == [A, B]
              and p.state == "voting" and C.pending is None and not C.ticket)
        drain(A)
        st, _ = call(B, "POST", f"/v1/matches/{p.id}/leave")
        ka = dict(drain(A))
        back = next((j for a, j in core.S.queue if a is A), None)
        check(f"round MF: a Race left with one human closes; A back to searching at its place, told ({st}, {back})",
              st == 200 and p.state == "closed" and p.id not in core.S.pending and back == t_a and A.ticket
              and "match.cancelled" in ka and not B.ticket and not started)

        # 9. a party: one entry, votes as individuals, leaves whole; a party that doesn't fit doesn't join
        reset()
        with core.LOCK:
            social.friends_make(F, G)
        call(F, "POST", "/v1/party/invite", {"name": "TvG"})
        inv = call(G, "GET", "/v1/friends")[1]["social"]["invites"]
        call(G, "POST", f"/v1/invites/{inv[0]['id'] if inv else 'NOPE'}/accept")
        call(F, "POST", "/v1/queue", {"picks": [{"mode": 2, "format": "jam"}]})
        search(H, "jam", ("bigair",))
        qstep(61)
        p = one_pending()
        sf, _ = call(F, "POST", f"/v1/matches/{p.id}/vote", {"option": 0}) if p else (0, 0)
        sg, _ = call(G, "POST", f"/v1/matches/{p.id}/vote", {"option": 1}) if p else (0, 0)
        check(f"a party in a vote: each member votes ({sf}, {sg})", p is not None and set(p.humans) == {F, G, H}
              and (sf, sg) == (200, 200) and p.votes == {F.id: 0, G.id: 1})
        with core.LOCK:
            pr = social.presence_json(F, G)
            snap = social.social_json(G)
        check(f"round MF: a friend's presence in a vote (no race yet): racing, the vote's event ({pr})",
              pr["state"] == "racing" and pr["format"] == "jam" and pr["event"] == "bigair" and pr["riders"] == 3
              and pr["of"] == 6 and any(x["name"] == "TvF" for x in snap.get("friends", [])))
        call(G, "POST", f"/v1/matches/{p.id}/leave")
        check("a party member's leave takes the party out", p.humans == [H] and F.pending is None
              and p.state == "closed" and H.ticket)
        reset()
        for x in (A, B, C, D, E):
            search(x, "jam", ("bigair",))
        qstep(61)
        p = one_pending()
        F.party = G.party = None
        with core.LOCK:
            social.friends_make(F, G)
        call(F, "POST", "/v1/party/invite", {"name": "TvG"})
        inv = call(G, "GET", "/v1/friends")[1]["social"]["invites"]
        call(G, "POST", f"/v1/invites/{inv[0]['id'] if inv else 'NOPE'}/accept")
        call(F, "POST", "/v1/queue", {"picks": [{"mode": 2, "format": "jam"}]})
        qstep()
        check("a party of 2 doesn't join a vote with 1 slot (round MF: two humans, its own match)",
              len(p.humans) == 5 and F.pending is not p and G.pending is not p and F not in p.humans)

        # 10. a mixed-build match: a random track at once (never a Marathon), Race Again after
        reset()
        search(A, "", ())
        search(O, "", ())
        qstep(61)
        r = started[-1] if started else None
        check(f"a mixed match: no vote, a random track ({r and r.track.get('title')}), no Marathon", not core.S.pending
              and r is not None and not r.trackvote and not trackvote.mm_marathon(r.track) and r.ai == 4)
        finish(r)
        check("a mixed match's end: Race Again, no match lobby", r.vote_open and not any(
            lb.matchmade for lb in core.S.lobbies.values()))

        # 11. the match lobby: back, Go again, the late rider, a joiner in the next vote, the pair guard's input
        reset()
        for x in (A, B, C):
            search(x, "jam", ("bigair", "superpipe"))
        qstep(61)
        p = one_pending()
        qstep(15)
        r1 = started[-1]
        finish(r1)
        lb = A.lobby
        lj = lb.json() if lb else {}
        ka = kinds(A)
        check(f"after a voted match: its match lobby, every rider on the results, no Race Again ({lj.get('members')})",
              lb is not None and lb.matchmade and B.lobby is lb and C.lobby is lb and not r1.vote_open
              and lj.get("matchmade") and [x["where"] for x in lj["members"]] == ["results"] * 3
              and not any(x["host"] for x in lj["members"]) and lj["format"] == "jam" and lj["next_in_ms"] == -1
              and "race.results" in ka and "lobby.updated" in ka and ka.index("race.results") < ka.index(
                  "lobby.updated"))
        refused = [call(A, "POST", f"/v1/lobbies/{lb.id}/{v}", {})[0] for v in ("start", "ready", "settings")]
        sj, _ = call(D, "POST", f"/v1/lobbies/{lb.code}/join", {})
        check(f"a match lobby: no host's calls, no joins by code ({refused}, {sj})", refused == [409] * 3 and sj == 409)
        call(A, "POST", f"/v1/lobbies/{lb.id}/back")
        t_back = mono[0]
        call(B, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        wh = {x["name"]: x["where"] for x in lb.json()["members"]}
        check(f"back and Go again ({wh}, next in {lb.json()['next_in_ms']} ms)", wh == {
            "TvA": "back", "TvB": "again", "TvC": "results"} and lb.json()["next_in_ms"] == 45000)
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        qstep(44)
        check("the next vote waits for the late rider until 45 s after the first back", not core.S.pending
              and lb.state == "open")
        search(D, "jam", ("bigair", "superpipe"))       # a searcher, to join the next vote
        drain(C)
        mono[0] = t_back + 45
        qstep()
        p2 = one_pending()
        kc = [d for k, d in drain(C) if k == "lobby.left"]
        check(f"at 45 s: the next vote (A, B, then the searcher D joins), C left out ({kc})", p2 is not None
              and p2.lobby is lb and set(p2.humans) == {A, B, D} and C.lobby is None and kc and kc[0]["reason"]
              == "Your group started the next event."
              and trackvote.track_key(r1.track) not in {trackvote.track_key(t) for t in p2.cards()})
        st, _ = call(C, "POST", f"/v1/lobbies/{lb.id}/back")
        check(f"the late rider's back: 409 (it is out; {st})", st == 409)
        qstep(15)
        r2 = started[-1]
        check("the next race: the lobby's, with its joiner as a member", r2.id == p2.id and r2.lobby is lb
              and D.lobby is lb and lb.state == "starting")
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "test", "Test")
        try:
            r1.in_records = r2.in_records = False
            records.RECORDS.race_start(r1)
            records.RECORDS.race_start(r2)
            fl = dict(records.RECORDS.db.execute("SELECT race_id, from_lobby FROM races").fetchall())
        finally:
            records.RECORDS.close() if hasattr(records.RECORDS, "close") else None
            records.RECORDS = None
        check(f"the pair guard's input: the repeat recorded as a lobby's (from_lobby {fl})", fl == {r1.id: 0,
                                                                                                 r2.id: 1})
        finish(r2)
        for x in (A, B, D):
            call(x, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        p3 = one_pending()
        check("every rider picked Go again: the next vote at once", p3 is not None and p3.lobby is lb
              and set(p3.humans) == {A, B, D})
        check("... the hub log says so (round ML: everyone picked, not the timer)", p3 is not None and any(
            f"match {p3.id}: lobby {lb.code} goes again (Jam): " in x and "; everyone picked; the vote: " in x
            for x in out.getvalue().splitlines()))
        call(D, "POST", f"/v1/matches/{p3.id}/leave")
        check("a match lobby's rider leaving the vote leaves the lobby", D.lobby is None and p3.humans == [A, B])

        # 11b. round ML (TRACKVOTE.md 14): at the timer, the riders back in the lobby without a pick vote with the
        # Go again riders; only the riders still on the results are left out, told what happened
        def match_lobby(fmt, riders, events=("bigair", "superpipe")):
            reset()
            for x in riders:
                search(x, fmt, events)
            qstep()
            qstep(15)
            finish(started[-1])
            for x in riders:
                drain(x)
            return riders[0].lobby

        lb = match_lobby("jam", [A, B, C])
        call(A, "POST", f"/v1/lobbies/{lb.id}/back")
        t_back = mono[0]
        call(B, "POST", f"/v1/lobbies/{lb.id}/back")
        call(B, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        qstep(44)
        waits = not core.S.pending and lb.state == "open" and A.lobby is lb
        drain(A)
        mark = len(out.getvalue())
        mono[0] = t_back + 45
        qstep()
        p2 = one_pending()
        ea, kc = drain(A), [d for k, d in drain(C) if k == "lobby.left"]
        lines = out.getvalue()[mark:]
        check(f"round ML: at 45 s, A (back, no pick) votes with B (Go again); only C (on the results) is left out, "
              f"with the next event's words ({p2 and [a.name for a in p2.humans]}, {kc})", waits and p2 is not None
              and p2.lobby is lb and p2.humans == [A, B] and A.lobby is lb and A.pending is p2 and C.lobby is None
              and kc and kc[0]["reason"] == "Your group started the next event."
              and not any(k == "lobby.left" for k, _ in ea))
        check("... A gets the lobby starting, then the vote's match.found (from the lobby)", [k for k, _ in ea][-2:]
              == ["lobby.updated", "match.found"] and ea[-2][1]["lobby"]["state"] == "starting"
              and ea[-1][1]["match"].get("from_lobby") is True)
        check(f"... the hub log: C left out (the next event started), A back without a pick ({lines.strip()[:160]})",
              "TvC left out (results): the next event started" in lines and "the next race" not in lines
              and f"lobby {lb.code} goes again (Jam): TvA, TvB (back without a pick: TvA); the timer, 45 s after the "
              "first rider back; the vote: " in lines)
        sv, _ = call(A, "POST", f"/v1/matches/{p2.id}/vote", {"option": 0}) if p2 else (0, 0)
        qstep(15)
        r2 = started[-1]
        check(f"... A votes ({sv}) and rides the next event, in the lobby", sv == 200 and r2.id == p2.id
              and r2.lobby is lb and set(r2.humans) == {A, B} and A.race is r2)

        lb = match_lobby("jam", [A, B, C])
        mark = len(out.getvalue())
        mono[0] += races.VOTE_BACK_CAP + 45 - 1
        qstep()
        waits = lb.code in core.S.lobbies and not core.S.pending
        mono[0] += 1
        qstep()
        left = {x.name: [d["reason"] for k, d in drain(x) if k == "lobby.left"] for x in (A, B, C)}
        lines = out.getvalue()[mark:]
        check(f"round ML: nobody back by the timer (75 + 45 s): the lobby closes, each told so ({left})", waits
              and lb.code not in core.S.lobbies and not core.S.pending and not started[1:] and all(
                  v == ["Your match lobby closed."] for v in left.values()) and not any(x.ticket for x in (A, B, C))
              and "TvA left out (results): the lobby closed" in lines and "started" not in lines)

        lb = match_lobby("jam", [A, B, C])
        call(A, "POST", f"/v1/lobbies/{lb.id}/back")
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": False})
        mono[0] += 45
        qstep()
        left = {x.name: [d["reason"] for k, d in drain(x) if k == "lobby.left"] for x in (B, C)}
        check(f"round ML: the one back leaves, the others stay on the results: the lobby closes at 45 s ({left})",
              lb.code not in core.S.lobbies and not core.S.pending and A.lobby is None
              and all(v == ["Your match lobby closed."] for v in left.values()))

        lb = match_lobby("showoff", [E, F], ("bigair",))
        call(E, "POST", f"/v1/lobbies/{lb.id}/back")
        mono[0] += 45
        qstep()
        ee, ef = drain(E), [d["reason"] for k, d in drain(F) if k == "lobby.left"]
        check(f"round ML: a Showoff, E back (no pick), F on the results at 45 s: E back to searching (two humans), "
              f"F told the lobby closed ({[d.get('reason') for k, d in ee if k == 'lobby.left']}, {ef})",
              lb.code not in core.S.lobbies and not core.S.pending and E.lobby is None and F.lobby is None and E.ticket
              and trackvote.mm_formats(E) == ["showoff"] and not F.ticket and ef == ["Your match lobby closed."]
              and [d["reason"] for k, d in ee if k == "lobby.left"] == ["Too few riders to go again: searching again."]
              and any(k == "queue.status" and d["queue"]["state"] == "searching" for k, d in ee))

        # 11c. round ML: a rider watching the match's replay from the lobby (back {watching: true}) counts as one still
        # on the results: left out at the timer with the same words; a Go again it had pressed is cleared
        lb = match_lobby("jam", [A, B, C])
        call(A, "POST", f"/v1/lobbies/{lb.id}/back")
        t_back = mono[0]
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        call(B, "POST", f"/v1/lobbies/{lb.id}/back")
        call(C, "POST", f"/v1/lobbies/{lb.id}/back")
        sw, jw = call(C, "POST", f"/v1/lobbies/{lb.id}/back", {"watching": True})
        wh = {x["name"]: x["where"] for x in jw.get("lobby", {}).get("members", [])}
        check(f"round ML: back {{watching: true}}: the rider's `where` is watching ({sw}, {wh})", sw == 200
              and wh == {"TvA": "again", "TvB": "back", "TvC": "watching"})
        drain(C)
        mark = len(out.getvalue())
        mono[0] = t_back + 45
        qstep()
        p2 = one_pending()
        kc = [d["reason"] for k, d in drain(C) if k == "lobby.left"]
        lines = out.getvalue()[mark:]
        check(f"... at 45 s the vote takes A (Go again) and B (back); C, watching, is left out with the next event's "
              f"words ({p2 and [a.name for a in p2.humans]}, {kc})", p2 is not None and p2.humans == [A, B]
              and C.lobby is None and kc == ["Your group started the next event."]
              and "TvC left out (watching): the next event started" in lines)
        st, _ = call(C, "POST", f"/v1/lobbies/{lb.id}/back")
        check(f"... its back after the watch: 409 (out of the lobby; the game lands on the Play tab; {st})", st == 409)

        lb = match_lobby("jam", [A, B])
        call(A, "POST", f"/v1/lobbies/{lb.id}/back")
        t_back = mono[0]
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        call(B, "POST", f"/v1/lobbies/{lb.id}/back")
        call(A, "POST", f"/v1/lobbies/{lb.id}/back", {"watching": True})
        call(B, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        qstep()
        held = not core.S.pending and lb.state == "open" and lb.where.get(A.id) == "watching"
        mark = len(out.getvalue())
        call(A, "POST", f"/v1/lobbies/{lb.id}/back")
        back = lb.where.get(A.id)
        qstep(10)
        still = not core.S.pending
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        p2 = one_pending()
        lines = out.getvalue()[mark:]
        check(f"round ML: Go again, then Watch: the Go again is cleared, so B's Go again doesn't start the vote "
              f"({held}); back from the watch: back, not again ({back}), still waiting ({still}); its Go again then: "
              f"everyone picked, the vote at once ({p2 and [a.name for a in p2.humans]})", held
              and back == "back" and still and p2 is not None and set(p2.humans) == {A, B}
              and "TvA watches the replay (again: its Go again cleared)" in out.getvalue()
              and "TvA is back from the replay" in lines and "; everyone picked; the vote: " in lines
              and mono[0] < t_back + 45)

        lb = match_lobby("showoff", [E, F], ("bigair",))
        call(E, "POST", f"/v1/lobbies/{lb.id}/back")
        call(E, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        call(F, "POST", f"/v1/lobbies/{lb.id}/back")
        call(F, "POST", f"/v1/lobbies/{lb.id}/back", {"watching": True})
        mono[0] += 45
        qstep()
        ef = [d["reason"] for k, d in drain(F) if k == "lobby.left"]
        check(f"round ML: a Showoff, E going again, F watching at 45 s: E back to searching, F told the lobby closed "
              f"({ef})", lb.code not in core.S.lobbies and not core.S.pending and E.ticket and F.lobby is None
              and not F.ticket
              and ef == ["Your match lobby closed."])

        # 12. too few riders: a Showoff lobby where one leaves; Leave
        reset()
        search(E, "showoff", ("bigair",))
        search(F, "showoff", ("bigair",))
        qstep()
        qstep(15)
        finish(started[-1])
        lb = E.lobby
        call(E, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        st, lv = call(F, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": False})
        check(f"Showoff: one goes again, the other leaves: back to the queue at once, the lobby gone ({st}, {lv})",
              st == 200 and lv["lobby"]["state"] == "none" and F.lobby is None and E.lobby is None
              and lb.code not in core.S.lobbies and E.ticket and trackvote.mm_formats(E) == ["showoff"]
              and not F.ticket)

        # 14. round MF (TRACKVOTE.md 13): two humans at least; the format a fair draw among what everyone ticked
        def search_all(acc, fmts=("", "jam", "showoff")):
            picks = [{"mode": 0}] if "" in fmts else []
            picks += [{"mode": courses.QUEUE_EVENTS.index(e), "format": f} for f in fmts if f
                      for e in TRICK_EVENTS]
            return call(acc, "POST", "/v1/queue", {"picks": picks})

        two, three, bad2, bad3 = {}, {}, [], []
        for seed in range(300):
            reset()
            trackvote.VOTE_RNG.seed(1000 + seed)
            search_all(A)
            search_all(B)
            qstep()
            p = one_pending()
            if p is None or set(p.humans) != {A, B} or B.ticket:
                bad2.append(seed)
            else:
                two[p.fmt] = two.get(p.fmt, 0) + 1
        for seed in range(100):
            reset()
            trackvote.VOTE_RNG.seed(2000 + seed)
            for x in (A, B, C):
                search_all(x)
            qstep()
            p = one_pending()
            if p is None or set(p.humans) != {A, B, C}:
                bad3.append(seed)
            else:
                three[p.fmt] = three.get(p.fmt, 0) + 1
        draws = f"two riders {dict(sorted(two.items()))}, three {dict(sorted(three.items()))}"
        check(f"two riders ticking everything: Race, Jam and Showoff about a third each over 300 seeded draws "
              f"({two}; wrong {bad2[:5]})", not bad2 and set(two) == {"", "jam", "showoff"}
              and all(70 <= n <= 130 for n in two.values()))
        check(f"three riders ticking everything: Race or Jam, never Showoff ({three}; wrong {bad3[:5]})", not bad3
              and set(three) == {"", "jam"} and all(25 <= n <= 75 for n in three.values()))
        reset()
        search_all(A)
        for _ in range(5):
            qstep(61)
        lone = not core.S.pending and not started and A.ticket
        call(A, "DELETE", "/v1/queue")
        search(B, "showoff", ("bigair",))
        qstep(61)
        check(f"a lone searcher is never matched, whatever it ticked or however long ({lone}, {B.ticket})",
              lone and not core.S.pending and not started and B.ticket)
        reset()
        search_all(A)                           # everything
        mono[0] += 1
        search_all(B, ("",))                    # Race only, before C
        mono[0] += 1
        search_all(C, ("showoff",))             # Showoff only
        qstep()
        p = one_pending()
        check(f"no format seats all three: the one that seats the most, whose riders searched first (Race: A, B; "
              f"{p and (p.fmt, [a.name for a in p.humans])})", p is not None and p.fmt == "" and p.humans == [A, B]
              and C.ticket)
        qstep()
        check("... C (Showoff only) keeps searching alone", len(core.S.pending) == 1 and C.ticket)
        reset()
        search_all(A, ("showoff",))
        search_all(B)
        qstep()
        p = one_pending()
        check(f"the oldest searcher's formats only: A (Showoff) and B (everything) play Showoff "
              f"({p and p.fmt})", p is not None and p.fmt == "showoff" and set(p.humans) == {A, B})
        reset()
        search(A, "jam", ("slopestyle",))
        search(B, "jam", ("bigair",))
        qstep(61)
        check("no overlap in their events: no match", not core.S.pending and A.ticket and B.ticket)
        reset()
        trackvote.VOTE_RNG.seed(3)
        search_all(A)
        search_all(B)
        qstep()
        p = one_pending()
        m = [ln for ln in out.getvalue().splitlines() if f"match {p.id}: " in ln]
        check(f"the hub log names the draw ({m[:1]})", m and "drawn of Race, Jam, Showoff" in m[0])
        # the match lobby: a Race lobby's one rider going again goes back to searching (the next vote needs two)
        reset()
        search(A, "", ())
        search(B, "", ())
        qstep()
        qstep(15)
        finish(started[-1])
        lb = A.lobby
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        st, lv = call(B, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": False})
        check(f"a Race lobby: one goes again, the other leaves: back to searching at once, the lobby gone ({st})",
              st == 200 and A.lobby is None and lb.code not in core.S.lobbies and A.ticket
              and trackvote.mm_formats(A) == [""]
              and not core.S.pending and len(started) == 1)
        qstep(61)
        check("... and never a match of one", not core.S.pending and len(started) == 1 and A.ticket)
        reset()
        search(A, "", ())
        search(B, "", ())
        qstep()
        qstep(15)
        finish(started[-1])
        lb = A.lobby
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        drain(B)
        mono[0] += 46
        qstep()
        lb_ = [d["reason"] for k, d in drain(B) if k == "lobby.left"]
        check(f"a Race lobby at its 45 s with one rider going again, the other on the results: back to searching, no "
              f"vote of one (round ML: the other told the lobby closed: {lb_})", not core.S.pending and A.ticket
              and A.lobby is None and B.lobby is None and len(started) == 1 and lb_ == ["Your match lobby closed."])
        reset()
        search(A, "", ())
        search(B, "", ())
        qstep()
        qstep(15)
        finish(started[-1])
        lb = A.lobby
        call(A, "POST", f"/v1/lobbies/{lb.id}/again", {"yes": True})
        call(B, "POST", f"/v1/lobbies/{lb.id}/back")
        mono[0] += 46
        qstep()
        p = one_pending()
        check(f"round ML: a Race lobby at its 45 s, one going again, one back without a pick: both vote "
              f"({p and [a.name for a in p.humans]})", p is not None and p.lobby is lb and p.humans == [A, B]
              and not A.ticket and not B.ticket and B.pending is p)
        # a party of two is two humans: its match forms at once (a vote: the joining window)
        reset()
        F.party = G.party = None
        with core.LOCK:
            social.friends_make(F, G)
        call(F, "POST", "/v1/party/invite", {"name": "TvG"})
        inv = call(G, "GET", "/v1/friends")[1]["social"]["invites"]
        call(G, "POST", f"/v1/invites/{inv[0]['id'] if inv else 'NOPE'}/accept")
        call(F, "POST", "/v1/queue", {"picks": [{"mode": 0}]})
        qstep()
        p = one_pending()
        check(f"a party of two: its own match at once, open to joiners ({p and [a.name for a in p.humans]})",
              p is not None and set(p.humans) == {F, G} and p.open_slots() == 4)

        # 13. the header
        core.FEATURES.set("TrackVote, other")
        api.check_client(J, "", "", False)
        f1 = J.features
        core.FEATURES.set("")
        api.check_client(J, "", "", False)
        check(f"X-SSX3-Features: tokens, any case ({sorted(f1)}); a later call without it clears it",
              f1 == {"trackvote", "other"} and trackvote.has_trackvote(J) is False)
    finally:
        sys.stdout = real
        time.time, time.monotonic = real_time, real_mono
        trackvote.pending_timer = real_timer
        races.Race.start, races.Race.vote_timer = real_start_m, real_vote_timer
        core.FEATURES.set("")
        (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
         core.ARGS.lobby_max, core.ARGS.crash_dir,
         core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.exe, core.ARGS.runs, core.ARGS.vote, core.ARGS.showoff,
         core.ARGS.track, core.ARGS.preset,
         core.ARGS.test_force_event, core.ARGS.ranked_level, core.ARGS.track_vote, core.ARGS.marathon_share,
         core.ARGS.again_wait,
         core.ARGS.test_trackvote, records.RECORDS, ranked_rating.RM, sk, pk) = saved
        races.SERVER_UP.clear()
        races.SERVER_UP.extend(saved_up[0])
        core.ARGS.server_up = saved_up[1]
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(sk)
        trackpacks.PACKS.clear()
        trackpacks.PACKS.update(pk)
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("trackvote self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-4000:])
    print(f"trackvote self-test: {'OK' if not fails else 'FAILED'} ({checks[0]} checks: the pools and their checks; "
          "one queue per format, the events' overlap; the ballot, the marathon share, Random, the repeat rule; votes, "
          "ties, no votes, the early end; the slot held; joiners; leavers; a party; a mixed match; the match lobby, "
          "its timer and late rider, a joiner, the pair guard's input; too few riders; the header; round MF: two "
          f"humans at least, the fair draw ({draws}: '' Race), the fallback, a party of two, presence in a vote; "
          "round ML: the timer takes the riders back without a pick into the next vote, the late riders' words)")
    return 1 if fails else 0
