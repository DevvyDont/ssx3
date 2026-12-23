"""Lobby spectators."""
import os
import queue
import shutil
import struct
import sys
import tempfile
import time

from .. import (
    accounts, api, core, courses, lobbies, races, ranked_queue, ranked_rating, records, server_exe, social, tokens)


def spectators_self_test():  # noqa: C901
    """Round SV2 (SPECTATORS.md 4.2; the user's decisions, section 8): lobby spectators, made-up riders on temporary
    files, the race server stood in for (Race.start: no process; the test drives match.found, race.ready and the end).
    The caps (6 riders + 4 spectators, a Showoff's 2 + 4), the toggles (yourself, the host anyone, both ways; the ready
    lost; a full side refused; an older client never made one), the host spectating, the start rules (riders ready,
    Showoff exactly 2 riders plus spectators, 6 plus 4), spectator tokens (slot 0xFF, the spectate flag: the public
    and the sealed part), race.ready / match.found, an older client's view (`members` exactly the riders), joins over
    full rider places (by code, a party, an invite, from Friends), a join while the event loads and while it runs
    (race.ready at once; Watch again), a spectator leaving mid-event, presence, the results (no spectator in the
    standings, records, ratings, XP or history; their race.results says `spectate`, no XP), a match lobby without
    spectators, and every member row's account id only where the lobby JSON already had one."""
    import io
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
             core.ARGS.lobby_max, core.ARGS.crash_dir,
             core.ARGS.exe, core.ARGS.runs, core.ARGS.showoff, core.ARGS.track, core.ARGS.preset,
             core.ARGS.test_force_event,
             getattr(core.ARGS, "lobby_spectators", lobbies.SPECTATORS_MAX), records.RECORDS,
             dict(server_exe.SERVER_KEYS), races.Race.start)
    tmp = tempfile.mkdtemp(prefix="ssx3_spect_test_")
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.social, core.ARGS.crash_dir = None, "", "", False, "on", ""
    core.ARGS.rate, core.ARGS.lobby_max, core.ARGS.exe, core.ARGS.runs = (1000.0, 1000.0), 6, "/nonexistent/stand-in", \
        os.path.join(tmp, "runs")
    core.ARGS.showoff, core.ARGS.track, core.ARGS.preset, core.ARGS.test_force_event, core.ARGS.lobby_spectators = None, None, "", None, 4
    os.makedirs(core.ARGS.runs, exist_ok=True)
    server_exe.SERVER_KEYS.clear()
    server_exe.SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": False,
                                   "dropin": False,
                                   "dropin_heats": False, "min_humans": True, "builds": set()})
    out, real = io.StringIO(), sys.stdout
    fails, capable = [], set()
    build = "[build] ALPHA 0.9.6 (0123abcd), build id 0.9.6-alpha+0123abcd\n"
    trick = {"pack": -1, "location": 5, "engine": "", "title": "R&B", "mode": 1, "type": "slopestyle"}

    def check(what, cond):
        if not cond:
            fails.append(what)

    def mk(name, i, spect=True):
        a = accounts.Account(987660001 + i, name, "email")
        a.name_set, a.created = True, time.time()
        a.events = queue.Queue()
        if spect:
            capable.add(a.id)
        core.S.accounts[a.id] = a
        return a

    def call(acc, method, path, body=None):
        core.FEATURES.set("trackvote, spectate" if acc.id in capable else "trackvote")
        try:
            with core.LOCK:
                obj = api.route(method, path, acc, dict(body or {}))
            return 200, obj
        except core.Fail as f:
            return f.status, dict(f.extra, error=f.word, message=f.message)

    def drain(acc):
        got = []
        while acc.events is not None and not acc.events.empty():
            got.append(acc.events.get())
        return got

    def kind(acc, k):
        return [d for x, d in drain(acc) if x == k]

    def ids(rows):
        return [r["id"] for r in rows]

    def lobby(code):
        with core.LOCK:
            return core.S.lobbies[code].json()

    def make(host, settings=None):
        st, obj = call(host, "POST", "/v1/lobbies", {"settings": settings or {}})
        return obj["lobby"]["code"], obj["lobby"]["id"]

    def join(acc, code):
        return call(acc, "POST", f"/v1/lobbies/{code}/join")

    def spect(acc, lid, on, member=None):
        body = {"on": on} if member is None else {"on": on, "member": member.id}
        return call(acc, "POST", f"/v1/lobbies/{lid}/spectate", body)

    def ready(acc, lid, on=True):
        return call(acc, "POST", f"/v1/lobbies/{lid}/ready", {"ready": on})

    def leave_all():
        with core.LOCK:
            for lb in list(core.S.lobbies.values()):
                for m in list(lb.members):
                    lb.remove(m[0], party_move=True)
            core.S.parties.clear()
            core.S.social_invites.clear()
            for a in core.S.accounts.values():
                a.party, a.race, a.ticket = None, None, None
        for a in core.S.accounts.values():
            drain(a)

    def fake_start(self):                       # Race.start: no server (start_race's own checks all ran)
        self.dir = os.path.join(tmp, f"race{self.id}")
        os.makedirs(self.dir, exist_ok=True)
        self.log_path = os.path.join(self.dir, "server.log")
        open(self.log_path, "w").close()
        self.proc = None

    def go(r, racing=True):
        """The race server's part of Race.run: loading (match.found), then racing (race.ready, the records' row)."""
        with core.LOCK:
            r.state = "loading"
            r.found_all()
            if racing:
                r.state = "racing"
                r.ready_all()
        if racing:
            r.records_start()

    def finish(r):
        n = len(r.humans) + r.ai
        text = build + "".join(f"[net] server: slot {x} crossed the finish line at race tick {7000 + 100 * x} (the "
                               "player driving; the bot drove 0 ticks)\n" for x in range(n))
        text += (f"[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick "
                 f"9000, the race's end: " + "; ".join(f"{x}: 200000, 0, 0, 0" for x in range(len(r.humans))) + "\n")
        text += ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{x}: place {x + 1}, score {7000 + 100 * x}" for x in range(n)) + "\n"
            + "[race] race 1 characters (rider: character): " + "; ".join(f"{x}: {x}" for x in range(n)) + "\n")
        with open(r.log_path, "w") as f:
            f.write(text)
        with core.LOCK:
            r.finish()

    def token_parts(hexs):
        """A connect token's slot and flags: the public part's, and the sealed part's (None: no cryptography)."""
        t = bytes.fromhex(hexs)
        pub = (t[201], t[202])
        if tokens._Crypto is None:
            return pub, None
        nonce, sealed = t[32:56], t[56:200]
        expiry = struct.unpack_from("<Q", t, 24)[0]
        return pub, None if r_key[0] is None else (lambda p: (p[24], p[25]))(
            tokens._Crypto(tokens.hchacha20(r_key[0], nonce[:16])).decrypt(b"\0\0\0\0" + nonce[16:], sealed,
                                                                           tokens.MAGIC + struct.pack("<QQ",
                                                                                                      tokens.PROTOCOL_ID, expiry)))

    r_key = [None]
    sys.stdout = out
    races.Race.start = fake_start
    try:
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        ranked_queue.ranked_mem_load()
        H, R1, R2, R3, R4, R5 = (mk(f"SpH{c}", i) for i, c in enumerate("ABCDEF"))
        W1, W2, W3, W4, W5 = (mk(f"SpW{c}", 10 + i) for i, c in enumerate("ABCDE"))
        O1, O2 = mk("SpOldA", 20, spect=False), mk("SpOldB", 21, spect=False)

        # 1. the caps: 6 riders, then 4 spectators (the rider places full), then full; an older client: full
        code, lid = make(H)
        joins = [join(a, code)[0] for a in (R1, R2, R3, R4, R5)]
        jw = [join(a, code) for a in (W1, W2, W3, W4)]
        lj = lobby(code)
        check(f"6 riders, then 4 spectators ({joins}, {[x[0] for x in jw]})", joins == [200] * 5
              and [x[0] for x in jw] == [200] * 4 and ids(lj["members"]) == [a.id for a in (H, R1, R2, R3, R4, R5)]
              and ids(lj["spectators"]) == [a.id for a in (W1, W2, W3, W4)] and lj["spectator_places"] == 4
              and all(r.get("spectator") for r in lj["spectators"]))
        check("an older client's view: `members` exactly the riders, no row says spectator",
              len(lj["members"]) == 6 and not any("spectator" in r for r in lj["members"]))
        check("the 11th: full", join(W5, code) == (409, {"error": "full", "message": "That lobby is full."}))
        check("an older client into full rider places: full", join(O1, code) == (409, {
            "error": "full", "message": "That lobby is full."}))

        # 2. the toggles: a full side refused; yourself; the ready lost; the host's both ways; an older client
        check("a rider to spectator with the spectator places full: refused", spect(R5, lid, True) == (409, {
            "error": "full", "message": "The spectator places are full (4)."}))
        check("a spectator to rider with the rider places full: refused", spect(W1, lid, False) == (409, {
            "error": "full", "message": "The rider places are full."}))
        call(W4, "POST", f"/v1/lobbies/{lid}/leave")
        ready(R5, lid)
        st, o = spect(R5, lid, True)
        row = next((r for r in o.get("lobby", {}).get("spectators", []) if r["id"] == R5.id), {})
        check(f"a rider spectates (its ready lost) ({st})", st == 200 and row.get("ready") is False
              and R5.id not in ids(o["lobby"]["members"]))
        check("a spectator readies: refused", ready(R5, lid) == (409, {"error": "not_allowed",
                                                                       "message": "You are spectating."}))
        st, o = spect(W1, lid, False)
        check(f"a spectator rides in the freed place ({st})", st == 200 and W1.id in ids(o["lobby"]["members"]))
        check("a member can't move another", spect(R1, lid, True, R2)[1].get("message") == "Only the host can do that.")
        st1, o1 = spect(H, lid, False, R5)
        check(f"the host makes a spectator a rider: rider places full ({st1})", st1 == 409)
        st1, o1 = spect(H, lid, True, R1)
        st2, o2 = spect(H, lid, False, R5)
        check(f"the host makes a rider a spectator, and a spectator a rider ({st1}, {st2})", st1 == st2 == 200
              and R1.id in ids(o2["lobby"]["spectators"]) and R5.id in ids(o2["lobby"]["members"]))
        call(R1, "POST", f"/v1/lobbies/{lid}/leave")
        check("an older client: a free spectator place is no place for it", join(O1, code)[0] == 409)
        call(W2, "POST", f"/v1/lobbies/{lid}/leave")
        call(R2, "POST", f"/v1/lobbies/{lid}/leave")    # a rider place free
        check("an older client takes a free rider place", join(O1, code)[0] == 200)
        check("an older client can't spectate", spect(O1, lid, True)[1].get("message") == "Update the game to "
              "spectate.")
        check("the host can't make an older client one", spect(H, lid, True, O1)[1].get("message")
              == f"{O1.name} needs the newest game to spectate.")

        # 3. the host spectates: it still starts; the start counts riders (everyone ready); 6 riders + 4 spectators
        st, o = spect(H, lid, True)
        check(f"the host spectates ({st})", st == 200 and H.id in ids(o["lobby"]["spectators"])
              and next(r for r in o["lobby"]["spectators"] if r["id"] == H.id)["host"] is True)
        for a in (W2, R1, R2):
            join(a, code)                       # (riders: R3 R4 R5 W1 O1 + W2; spectators: W3 H + R1 R2)
        lj = lobby(code)
        check(f"6 riders and 4 spectators ({len(lj['members'])}, {len(lj['spectators'])})",
              len(lj["members"]) == 6 and len(lj["spectators"]) == 4)
        check("start: the riders not ready", call(H, "POST", f"/v1/lobbies/{lid}/start")[1].get("message")
              == "Everyone must be ready.")
        for m in lj["members"]:
            ready(core.S.accounts[m["id"]], lid)
        st, o = call(H, "POST", f"/v1/lobbies/{lid}/start")
        r = core.S.lobbies[code].race
        r_key[0] = r.key if r is not None else None
        check(f"the spectating host starts 6 riders + 4 spectators ({st}, {o.get('message')})", st == 200
              and r is not None and [a.id for a in r.humans] == [m["id"] for m in lj["members"]]
              and len(r.humans) == 6 and r.ai == 0 and {a.id for a in r.spectators} == set(ids(lj["spectators"])))
        go(r)
        ev = {a.id: drain(a) for a in r.humans + r.spectators}
        rr = {i: [d for x, d in e if x == "race.ready"] for i, e in ev.items()}
        mf = {i: [d["match"] for x, d in e if x == "match.found"] for i, e in ev.items()}
        sp = rr[R1.id][0]["race"] if rr[R1.id] else {}
        pub, priv = token_parts(sp.get("token", "00" * tokens.TOKEN_BYTES))
        check(f"a spectator's race.ready: spectate, slot 255, its token's slot 0xFF and flag ({sp.get('slot')}, "
              f"{pub}, {priv})", sp.get("spectate") is True and sp.get("slot") == 255 and sp.get("spectators") == 4
              and pub == (0xFF, 1) and priv in (None, (0xFF, 1)))
        rd = rr[R3.id][0]["race"] if rr[R3.id] else {}
        pub3, priv3 = token_parts(rd.get("token", "00" * tokens.TOKEN_BYTES))
        check(f"a rider's race.ready: its slot, the spectators' count ({rd.get('slot')}, {pub3})",
              rd.get("slot") == r.humans.index(R3) and "spectate" not in rd and rd.get("spectators") == 4
              and pub3 == (rd.get("slot"), 0) and priv3 in (None, (rd.get("slot"), 0)))
        check("match.found: a spectator's says spectate, a rider's not; riders only in its line-up",
              all(len(x) == 1 for x in mf.values()) and mf[R1.id][0].get("spectate") is True
              and "spectate" not in mf[R3.id][0] and mf[R3.id][0].get("spectators") == 4
              and not {x["id"] for x in mf[R3.id][0]["riders"]} & {a.id for a in r.spectators})
        desc = r.descriptor()
        check("the descriptor: 6 humans, no spectator", f"humans 6" in desc
              and not any(str(a.id) in desc for a in r.spectators))
        with core.LOCK:
            me_w = api.me_json(R1)
        check(f"a spectator's me: Watch again ({me_w.get('active_race')}, {me_w.get('active_spectate')})",
              me_w.get("active_race") == r.id and me_w.get("active_spectate") is True)
        st, o = call(R1, "POST", f"/v1/races/{r.id}/rejoin")
        check(f"Watch again: the same spectator token ({st})", st == 200 and o["race"]["token"] == sp.get("token")
              and o["race"]["spectate"] is True)
        check("the toggle during the event: refused", spect(W1, lid, True)[1].get("message")
              == "The event is under way.")

        # 4. joins while the event runs: by code (race.ready at once), an older client refused, from Friends
        call(R2, "POST", f"/v1/lobbies/{lid}/leave")    # a spectator leaves mid-event: out of the race
        check("a spectator who leaves the lobby mid-event watches no more", R2 not in r.spectators and R2.race is None)
        drain(W4)
        st, o = join(W4, code)
        got = drain(W4)
        mf4 = [d["match"] for x, d in got if x == "match.found"]
        rr4 = [d["race"] for x, d in got if x == "race.ready"]
        check(f"a join while the event runs: a spectator, match.found and race.ready at once ({st}, "
              f"{[x for x, _ in got]})", st == 200 and W4 in r.spectators and W4.race is r
              and W4.id in ids(o["lobby"]["spectators"]) and len(mf4) == 1 and mf4[0].get("spectate") is True
              and len(rr4) == 1 and rr4[0]["spectate"] is True and rr4[0]["slot"] == 255)
        check("an older client while the event runs: refused", join(O2, code) == (409, {
            "error": "not_allowed", "message": "That lobby's event is under way. Try again after it."}))
        with core.LOCK:
            social.friends_make(W5, R3)
            social.friends_make(W5, H)
            social.friends_make(W5, W4)
            pres = social.presence_json(R3, W5)
            pres_w = social.presence_json(W4, W5)
        check(f"presence: the spectator places full: not joinable ({pres})", pres["state"] == "racing"
              and pres["joinable"] is False and pres.get("spectators") == 4 and "spectating" not in pres)
        check(f"presence: a spectator reads Spectating ({pres_w})", pres_w.get("spectating") is True)
        st, o = call(W5, "POST", f"/v1/friends/{R3.name}/join")
        check(f"Join from Friends: the spectator places full ({st}, {o.get('message')})", st == 409)
        call(R1, "POST", f"/v1/lobbies/{lid}/leave")
        with core.LOCK:
            pres = social.presence_json(R3, W5)
        check(f"presence: a friend's running private lobby takes you as a spectator ({pres})",
              pres["joinable"] is True and pres.get("spectators") == 3)
        st, o = call(W5, "POST", f"/v1/friends/{R3.name}/join")
        check(f"Join from Friends a friend's running event: watches it ({st}, {o.get('message')})", st == 200
              and W5 in r.spectators and kind(W5, "race.ready"))

        # 5. the results: no spectator anywhere; their race.results says spectate, no XP
        for a in r.humans + r.spectators:
            drain(a)
        watchers = list(r.spectators)
        finish(r)
        res = {a.id: kind(a, "race.results") for a in r.humans + watchers}
        sres = res[W4.id][0]["results"] if res[W4.id] else {}
        rres = res[R3.id][0]["results"] if res[R3.id] else {}
        check(f"race.results: spectators' say spectate, no rider row for them, no XP ({len(sres.get('riders', []))})",
              sres.get("spectate") is True and len(sres.get("riders", [])) == 6
              and not any(x.get("id") in {a.id for a in watchers} for x in sres["riders"])
              and not any("xp" in x for x in sres["riders"]))
        check("race.results: a rider's has its own XP", any(x.get("id") == R3.id and "xp" in x
                                                            for x in rres.get("riders", [])))
        spect_ids = {a.id for a in watchers} | {R1.id, R2.id}
        with records.RECORDS.mu:
            rid = {x[0] for x in records.RECORDS.db.execute("SELECT account_id FROM race_riders WHERE run_key = ?",
                                                            (r.run_key,))}
            xid = {x[0] for x in records.RECORDS.db.execute("SELECT account_id FROM xp_events WHERE run_key = ?",
                                                            (r.run_key,))}
            eid = {x[0] for x in records.RECORDS.db.execute("SELECT account_id FROM rating_events WHERE run_key = ?",
                                                            (r.run_key,))}
        check(f"records: the race's riders, never a spectator ({len(rid)})", {a.id for a in r.humans} <= rid
              and not rid & spect_ids)
        check(f"XP: riders only ({len(xid)})", xid and not xid & spect_ids)
        check(f"ratings: riders only ({len(eid)})", eid and not eid & spect_ids)
        check("match history: the riders', none for a spectator", not records.RECORDS.race_page(account_id=W4.id)
              and records.RECORDS.race_page(account_id=R3.id))
        lj = lobby(code)
        check("after the event: the lobby open, spectators still spectate, nobody ready", lj["state"] == "open"
              and {W4.id, W5.id, H.id} <= set(ids(lj["spectators"])) and not any(m["ready"] and not m["host"]
                                                                                 for m in lj["members"]))
        leave_all()

        # 6. Showoff: 2 riders plus spectators; the settings count riders; a lobby still loading takes a spectator
        code, lid = make(H, {"track": trick, "rules": {"format": "showoff"}})
        for a in (R1, W1, W2, W3):
            join(a, code)
        lj = lobby(code)
        check(f"Showoff: 2 riders + spectators ({ids(lj['members'])}, {ids(lj['spectators'])})",
              ids(lj["members"]) == [H.id, R1.id] and ids(lj["spectators"]) == [W1.id, W2.id, W3.id])
        check("an older client into a Showoff's two: its words", join(O1, code)[1].get("message")
              == "That lobby plays Showoff, a 1v1: it has its two riders.")
        ready(R1, lid)
        st, o = call(H, "POST", f"/v1/lobbies/{lid}/start")
        r = core.S.lobbies[code].race
        check(f"Showoff starts with exactly 2 riders and 3 spectators ({st}, {o.get('message')})", st == 200
              and r is not None and len(r.humans) == 2 and len(r.spectators) == 3)
        go(r, racing=False)
        st, o = join(W4, code)
        got = [x for x, _ in drain(W4)]
        check(f"a join while the event loads: match.found now, race.ready with the others ({got})",
              st == 200 and W4 in r.spectators and "match.found" in got and "race.ready" not in got)
        with core.LOCK:
            r.state = "racing"
            r.ready_all()
        check("... race.ready", any(x == "race.ready" and d["race"]["spectate"] for x, d in drain(W4)))
        with core.LOCK:
            r.state = "done"
            core.S.lobbies[code].after_race()
        call(W1, "POST", f"/v1/lobbies/{lid}/leave")
        spect(H, lid, True)
        ready(R1, lid)
        st, o = call(H, "POST", f"/v1/lobbies/{lid}/start")
        check(f"Showoff with 1 rider: refused ({o.get('message')})", st == 409 and o.get("message")
              == "Showoff is a 1v1: exactly 2 riders.")
        leave_all()
        code, lid = make(H)
        for a in (R1, R2, W1, W2):
            join(a, code)
        spect(W1, lid, True)
        spect(W2, lid, True)
        st, o = call(H, "PATCH", f"/v1/lobbies/{lid}/settings", {"track": trick, "rules": {"format": "showoff"}})
        check(f"to Showoff with 3 riders: refused ({o.get('message')})", st == 409
              and o.get("message") == "Showoff is a 1v1: the lobby has 3 riders.")
        spect(R2, lid, True)
        st, o = call(H, "PATCH", f"/v1/lobbies/{lid}/settings", {"track": trick, "rules": {"format": "showoff"}})
        check(f"to Showoff with 2 riders + 3 spectators ({st}, {o.get('message')})", st == 200)
        leave_all()

        # 7. parties and invites over full rider places (decision 7)
        P1, P2, P3 = mk("SpPtA", 30), mk("SpPtB", 31, spect=False), mk("SpPtC", 32)
        with core.LOCK:
            for a, b in ((P1, P2), (P1, P3), (P2, P3), (P1, H), (H, W1), (H, O2)):
                social.friends_make(a, b)
        for b in (P2, P3):
            call(P1, "POST", "/v1/party/invite", {"name": b.name})
            inv = next(i for i in call(b, "GET", "/v1/friends")[1]["social"]["invites"] if i["kind"] == "party")
            call(b, "POST", f"/v1/invites/{inv['id']}/accept")
        code, lid = make(H)
        for a in (R1, R2, R3, R4):
            join(a, code)
        st, o = join(P1, code)
        lj = lobby(code)
        check(f"a party of 3 into 1 rider place: the older client rides, the rest spectate ({st}, "
              f"{o.get('message')})", st == 200 and P2.id in ids(lj["members"])
              and {P1.id, P3.id} <= set(ids(lj["spectators"])) and len(lj["members"]) == 6)
        call(P1, "POST", f"/v1/lobbies/{lid}/leave")
        join(R5, code)
        st, o = join(P1, code)
        check(f"a party with an older client and no rider place: refused ({o.get('message')})", st == 409
              and o.get("message", "").startswith("That lobby has 2 open spots"))
        st, o = call(H, "POST", f"/v1/lobbies/{lid}/invite", {"name": W1.name})
        inv = next((i for i in call(W1, "GET", "/v1/friends")[1]["social"]["invites"] if i["kind"] == "lobby"), None)
        st2, o2 = call(W1, "POST", f"/v1/invites/{inv['id'] if inv else 'X'}/accept")
        check(f"an invite into full rider places: a spectator ({st}, {st2})", st == st2 == 200
              and W1.id in ids(lobby(code)["spectators"]))
        check("an invite to an older client: full", call(H, "POST", f"/v1/lobbies/{lid}/invite",
                                                         {"name": O2.name})[1].get("message") == "Your lobby is full.")
        leave_all()

        # 8. matchmaking untouched: a match lobby has no spectator places and refuses the call
        with core.LOCK:
            mlb = lobbies.Lobby(R1, {"track": courses.POOL[0], "rules": courses.rules_fit(None, "race", 0),
                                     "event": "race"}, "MMTEST")
            mlb.matchmade = True
            core.S.lobbies[mlb.code] = mlb
            R1.lobby = mlb
            check("a match lobby: no spectator places", lobbies.spectator_cap(mlb) == 0)
        check("a match lobby: spectate refused", spect(R1, str(mlb.id), True)[1].get("message")
              == "Spectating is for private lobbies.")
        check("a match lobby's JSON has no spectators", "spectators" not in lobby("MMTEST"))
        records.RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
         core.ARGS.lobby_max, core.ARGS.crash_dir,
         core.ARGS.exe, core.ARGS.runs, core.ARGS.showoff, core.ARGS.track, core.ARGS.preset,
         core.ARGS.test_force_event, core.ARGS.lobby_spectators,
         records.RECORDS, keys, races.Race.start) = saved
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keys)
        core.FEATURES.set("")
        ranked_rating.RM.__init__()
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("spectators self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"spectators self-test: {'OK' if not fails else 'FAILED'} (the caps 6 + 4 and 2 + 4, the toggles, the host "
          "spectating, the start rules, spectator tokens, an older client's view, joins over full places by code, "
          "party, invite and Friends, joins while loading and running, Watch again, the results without spectators, "
          "a match lobby without them)")
    return 1 if fails else 0
