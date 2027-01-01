"""Parties and invites, with random sequences and a loopback hub."""
import http.server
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

from .. import (
    accounts, api, core, fixture, http_server, matchmaking, parties, presence, races, ranked_queue, ranked_rating,
    records, server_exe, social)
from . import test_rated


def party_self_test():  # noqa: C901
    """Round S2 (SOCIAL.md v2 section 9's S2 row): parties, invites and ranked duos, made-up riders only, on temporary
    files with faked wall and monotonic clocks and a stand-in for the race server's start. Invites (accept, decline,
    expiry at 60 s and 120 s, sooner when the place is gone, full or in an event; a party of one that ends with its
    invite and never shows; undelivered after a block, a removal or a decline's 10 minutes, answered alike; 10 a
    minute; 8 held; a block since: 410); join open and invite only; the review's S2 scenario (a stranger's Code-only
    lobby); leave, remove (the removed list: Join refused, a member's invite accepted), promote (refused while
    searching), the leader leaving; sizes; Quick Match (a party of 2 + 4 solos = one race; parties of 4 and 3 never
    share; the anchor always picked; a blocked pair matched together: Q-S2; a member's old build; a member's cancel; a
    leader's call from a lobby refused with nobody moved; any change stops the search); Race Again (the leader's yes
    takes the present members only; a member's vote 409; a closed vote); every row of 4.5's lobby table with
    lobby.left; time-outs never mid-race; boot; busy; ranked duos (one entry, the refusals in words, a duo + 1 never
    starting, a 4th starting it, a member leaving, call-offs with both present and with a no-show); the early start's
    exclusions; party.updated held in a race; the rename revert; --social off; no account id in any party reply; the
    randomized sequence test with its invariant checker after every step (seeded, repeatable); and on loopback through
    hub_bots.py --social --lead-party (a stand-in race server): parties of 3 (with Race Again) and of 2 through Quick
    Match, a ranked duo that a third searcher doesn't start and a fourth does."""
    import io
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
             core.ARGS.lobby_max, core.ARGS.crash_dir,
             core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.exe, core.ARGS.runs, core.ARGS.vote,
             core.ARGS.showoff, core.ARGS.track, core.ARGS.preset,
             core.ARGS.test_force_event, core.ARGS.ranked_level, records.RECORDS, ranked_rating.RM,
             dict(server_exe.SERVER_KEYS))
    tmp = tempfile.mkdtemp(prefix="ssx3_party_test_")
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
    fails, replies = [], []
    real_start, real_check, real_timer = races.start_race, ranked_queue.ranked_check, races.Race.vote_timer
    BASE = 987650001                            # distinctive account ids: the scan finds any that leaks
    started = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    def mk(name, i):
        a = accounts.Account(BASE + i, name, "email")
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
        if path.startswith(("/v1/party", "/v1/invites", "/v1/friends", "/v1/me/busy")) or path.endswith("/invite"):
            replies.append({k: v for k, v in obj.items() if k != "lobby"})
        return st, obj

    def drain(acc):
        got = []
        while acc.events is not None and not acc.events.empty():
            kind, data = acc.events.get()
            got.append((kind, data))
            if kind in ("friends.updated", "party.updated", "lobby.left"):
                replies.append(data)
        return got

    def kinds(acc, kind):
        return [d for k, d in drain(acc) if k == kind]

    def friend(*xs):
        with core.LOCK:
            for i, a in enumerate(xs):
                for b in xs[i + 1:]:
                    if not social.is_friend(a.id, b.id):
                        social.friends_make(a, b)

    def snap(acc):
        return call(acc, "GET", "/v1/friends")[1].get("social", {})

    def pres(v, name):
        return next((f["presence"] for f in snap(v).get("friends", []) if f["name"] == name), None)

    def invites(acc):
        return snap(acc).get("invites", [])

    def invite(a, b):
        return call(a, "POST", "/v1/party/invite", {"name": b.name})

    def accept(acc, kind="party"):
        inv = next((i for i in invites(acc) if i["kind"] == kind), None)
        return call(acc, "POST", f"/v1/invites/{inv['id'] if inv else 'NOPE'}/accept")

    def reset():
        """Between sections: nobody in a lobby, a search, a race, a party or busy; no invites; everyone online."""
        with core.LOCK:
            for lb in list(core.S.lobbies.values()):
                for m in list(lb.members):
                    lb.remove(m[0], party_move=True)
            core.S.queue.clear()
            core.S.parties.clear()
            core.S.social_invites.clear()
            core.S.invite_cooldowns.clear()
            core.S.invite_sent.clear()
            for a in core.S.accounts.values():
                a.party, a.ticket, a.race, a.ranked_mate = None, None, None, None
                a.busy, a.party_boot = ("", 0.0), False
                if a.events is None and not a.banned:
                    a.events = queue.Queue()
        for a in core.S.accounts.values():
            drain(a)

    def party_of_(*xs):
        """Makes XS[0]'s party of XS (invites and accepts): the party."""
        for b in xs[1:]:
            invite(xs[0], b)
            accept(b)
        return xs[0].party

    def names_of(p):
        return [a.name for a in p.accs()] if p is not None else []

    def sweep():
        with core.LOCK:
            social.social_sweep()

    def qstep():
        with core.LOCK:
            matchmaking.queue_step()

    def psweep():
        with core.LOCK:
            presence.presence_sweep(mono[0])
            social.social_sweep()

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
        if lobby:
            lobby.state, lobby.race = "starting", r
            lobby.broadcast()
        started.append(r)
        return r

    def finish(r, auto=(), called=False, no_shows=()):
        """R's end from a made-up log: every rider places in slot order; AUTO the human slots the bot rode in."""
        n = len(r.humans) + r.ai
        text = "".join(f"[net] server: slot {s}: no player at the go, a no-show (none connected)\n" for s in no_shows)
        if not called:
            text += "".join(f"[net] server: slot {s} crossed the finish line at race tick {7000 + 100 * s} (the "
                            f"{'bot' if s in auto else 'player'} driving; the bot drove {900 if s in auto else 0} "
                            "ticks)\n" for s in range(n))
            text += ("[race] race 1 standings (rider: place, final score): " + "; ".join(
                f"{s}: place {s + 1}, score {7000 + 100 * s}" for s in range(n)) + "\n"
                + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(n)) + "\n")
        with open(r.log_path, "w") as f:
            f.write(text)
        r.proc = types.SimpleNamespace(poll=lambda: races.CALLED_OFF_EXIT) if called else None
        r.no_shows = set(no_shows)
        with core.LOCK:
            r.finish()

    def loc(a):
        return (id(a.race) if social.in_race(a) else None, a.ticket, a.lobby.code if a.lobby is not None else None)

    def invariant():
        """The checker (SOCIAL.md 9's S2 row, the review's S13): each member where its leader is (4.1: logically
        always; the written exceptions keep the hub's own records alike), no account in two parties or two queue
        rows, no entry holding a non-member or only part of a party, no blocked pair within a party, a duo entry only
        from a party of 2, a party of one only with an invite pending, lobbies and their members agreeing."""
        bad, seen = [], {}
        for pid, pt in core.S.parties.items():
            accs_ = pt.accs()
            if pt.id != pid or not 1 <= len(accs_) <= parties.PARTY_MAX or len({a.id for a in accs_}) != len(accs_):
                bad.append(f"party {pid}: bad members {[a.name for a in accs_]}")
            if pt.leader not in accs_:
                bad.append(f"party {pid}: its leader isn't a member")
            for a in accs_:
                if a.party is not pt:
                    bad.append(f"party {pid}: {a.name}.party is another")
                if a.id in seen:
                    bad.append(f"{a.name} in two parties")
                seen[a.id] = pid
                if loc(a) != loc(pt.leader):
                    bad.append(f"party {pid}: {a.name} {loc(a)} isn't where its leader {pt.leader.name} is "
                               f"{loc(pt.leader)}")
            for x in accs_:
                for y in accs_:
                    if (x.id, y.id) in core.S.blocks:
                        bad.append(f"party {pid}: a blocked pair ({x.name}, {y.name})")
            if len(accs_) == 1 and not any(inv["party"] is pt for inv in core.S.social_invites.values()):
                bad.append(f"party {pid}: one member and no invite held (the sweep drops a stale one each second)")
        for a in core.S.accounts.values():
            if a.party is not None and seen.get(a.id) != a.party.id:
                bad.append(f"{a.name}: a party the hub doesn't hold")
        rows = [e[0] for e in core.S.queue]
        if len({a.id for a in rows}) != len(rows):
            bad.append("an account in two queue rows")
        for a in core.S.accounts.values():
            if bool(a.ticket) != any(x is a for x in rows):
                bad.append(f"{a.name}: its ticket and the queue disagree")
        by_t = {}
        for a in rows:
            by_t.setdefault(a.ticket, []).append(a)
        for t, grp in by_t.items():
            if len(grp) > 1:
                pt = grp[0].party
                if pt is None or any(a.party is not pt for a in grp) or {a.id for a in grp} != {a.id for a in
                                                                                             pt.accs()}:
                    bad.append(f"entry {t}: not one whole party ({[a.name for a in grp]})")
                if grp[0].queue_key[2] and (len(grp) != 2 or matchmaking.qladders(grp[0]) != ["race"]):
                    bad.append(f"entry {t}: a ranked group of {len(grp)} on {matchmaking.qladders(grp[0])}")
        for pt in core.S.parties.values():
            if pt.size() >= 2 and any(a.ticket for a in pt.accs()) and len({a.ticket for a in pt.accs()}) != 1:
                bad.append(f"party {pt.id}: only part of it searching")
        for lb in core.S.lobbies.values():
            if not lb.members:
                bad.append(f"lobby {lb.code}: empty")
            for m in lb.members:
                if m[0].lobby is not lb:
                    bad.append(f"lobby {lb.code}: {m[0].name}.lobby is another")
        for a in core.S.accounts.values():
            if a.lobby is not None and (core.S.lobbies.get(a.lobby.code) is not a.lobby or a.lobby.find(a) is None):
                bad.append(f"{a.name}: a lobby that doesn't hold it")
        return bad

    accs = [mk(f"Pty{c}", i) for i, c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ")]
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, Ss, T, U, V, W, X, Y, Z = accs
    sys.stdout = out
    time.time, time.monotonic = (lambda: wall[0]), (lambda: mono[0])
    races.start_race = fake_start
    races.Race.vote_timer = lambda self: None
    try:
        # 1. a party invite: a party of one (never shown in presence), delivered, accepted: a party of two
        friend(A, B, C, D, E)
        st, r = invite(A, B)
        check(f"a party invite ({st}, {r.get('result')})", st == 200 and r.get("result") == "invited"
              and r["party"]["leader"] == "PtyA" and len(r["party"]["members"]) == 1)
        check("the inviter's row: invited", next(f for f in r["social"]["friends"] if f["name"] == "PtyB")["invited"])
        inv = invites(B)
        check(f"the invite reaches its friend ({inv})", len(inv) == 1 and inv[0]["kind"] == "party"
              and inv[0]["from"] == "PtyA" and inv[0]["party"] == {"riders": 1} and len(inv[0]["id"]) == 8
              and 0 < inv[0]["expires_in_ms"] <= 60000)
        pa = pres(C, "PtyA")
        check(f"a party of one never shows in presence ({pa})", pa["state"] == "hub" and pa["party"] == 0
              and pa["joinable"] is False)
        drain(A)
        st, r = accept(B)
        check(f"accept: a party of two ({st}, {r.get('party')})", st == 200 and r.get("result") == "joined"
              and names_of(A.party) == ["PtyA", "PtyB"] and B.party is A.party
              and [m["you"] for m in r["party"]["members"]] == [False, True])
        ups = kinds(A, "party.updated")
        check(f"party.updated to the leader: 'PtyB joined the party' ({ups})",
              ups and ups[-1]["reason"] == "PtyB joined the party" and len(ups[-1]["party"]["members"]) == 2)
        check("GET /v1/party and GET /v1/me's party", call(B, "GET", "/v1/party")[1]["party"]["leader"] == "PtyA"
              and call(B, "GET", "/v1/me")[1]["me"]["party"]["members"][1]["name"] == "PtyB")
        pa = pres(C, "PtyA")
        check(f"a party of two shows: 'in a party of 2', joinable to the leader's friend ({pa})",
              pa["party"] == 2 and pa["joinable"] is True and pa["why"] == "")
        check("the invite is gone once used", not invites(B) and call(B, "POST", f"/v1/invites/{inv[0]['id']}/accept")
              == (410, {"error": "gone", "message": parties.INVITE_GONE}))
        # round R5A: a party of one tells its leader once, not again on each of its invites (SOCIAL.md 13's leftover)
        friend(X, Y, Z)
        drain(Y)
        st1, _ = invite(Y, Z)
        n1 = len(kinds(Y, "party.updated"))
        st2, _ = invite(Y, X)
        n2 = len(kinds(Y, "party.updated"))
        for who in (Z, X):
            call(who, "POST", f"/v1/invites/{invites(who)[0]['id']}/decline")
        check(f"a party of one's second invite: no second party.updated ({st1} {n1}, {st2} {n2}); both declined: it "
              "ends", (st1, n1, st2, n2) == (200, 1, 200, 0) and Y.party is None)
        # decline: a party of one ends with its only invite; the inviter's next invites kept undelivered 10 minutes
        st, r = invite(D, E)
        p1 = D.party
        st, r = call(E, "POST", f"/v1/invites/{invites(E)[0]['id']}/decline")
        check(f"decline: the party of one ends with it ({st})", st == 200 and r.get("result") == "declined"
              and D.party is None and p1.id not in core.S.parties and not invites(E))
        st, r = invite(D, E)
        check("after a decline: answered as delivered, kept from its friend (10 minutes)",
              st == 200 and r.get("result") == "invited" and not invites(E)
              and next(f for f in r["social"]["friends"] if f["name"] == "PtyE")["invited"])
        mono[0] += 61
        sweep()
        check("an undelivered invite expires too (the party of one with it)", D.party is None and not
              any(i["from"] == D.id for i in core.S.social_invites.values()))
        mono[0] += parties.INVITE_COOLDOWN_S
        invite(D, E)
        check("after the cooldown: delivered again", len(invites(E)) == 1)
        # expiry: a party invite at 60 s, a lobby invite at 120 s
        mono[0] += 59
        sweep()
        check("a party invite at 59 s: still there", len(invites(E)) == 1)
        mono[0] += 2
        sweep()
        check("... gone at 61 s (and its party of one)", not invites(E) and D.party is None)
        st, lbd = call(D, "POST", "/v1/lobbies", {})
        call(D, "POST", f"/v1/lobbies/{lbd['lobby']['id']}/settings", {"visibility": 0})
        st, r = call(D, "POST", f"/v1/lobbies/{lbd['lobby']['id']}/invite", {"name": "PtyE"})
        li = invites(E)
        check(f"a lobby invite ({st}, {li})", st == 200 and len(li) == 1 and li[0]["kind"] == "lobby"
              and li[0]["lobby"]["riders"] == 1 and li[0]["lobby"]["event"] == "race" and 0 < li[0]["expires_in_ms"]
              <= 120000)
        mono[0] += 100
        sweep()
        check("a lobby invite at 100 s: still there", len(invites(E)) == 1)
        mono[0] += 21
        sweep()
        check("... gone at 121 s", not invites(E))
        call(D, "POST", f"/v1/lobbies/{lbd['lobby']['id']}/invite", {"name": "PtyE"})
        st, r = accept(E, "lobby")
        check(f"a lobby invite works on a Code-only lobby (as good as the code) ({st})", st == 200
              and E.lobby is D.lobby and r["lobby"]["code"] == D.lobby.code)
        call(E, "POST", f"/v1/lobbies/{D.lobby.id}/leave")
        call(D, "POST", f"/v1/lobbies/{D.lobby.id}/leave")
        # sooner: the inviter leaves the party; the party full; the party in an event
        friend(C, F, G)
        call(C, "POST", "/v1/friends/PtyA/join")
        invite(C, F)
        check("C joined A's party from Friends; its invite to F reaches F", C.party is A.party and len(invites(F)) == 1)
        call(C, "POST", "/v1/party/leave")
        check("the inviter left the party: its invite goes", not invites(F) and C.party is None)
        # 2. undelivered invites, answered alike; Already invited.; 10 a minute; 8 held; a block since: 410
        friend(H, I, J)
        call(J, "POST", "/v1/blocks", {"name": "PtyH"})       # (J blocks H: they are no longer friends)
        friend(I, J)
        party_of_(H, I)
        st1, r1 = call(I, "POST", "/v1/party/invite", {"name": "PtyJ"})     # a member invites J: H is in the party
        check(f"an invite into a party with a block in it: answered as sent, never delivered ({st1})",
              st1 == 200 and r1.get("result") == "invited" and not invites(J))
        check("Already invited.", call(I, "POST", "/v1/party/invite", {"name": "PtyJ"})[1].get("message")
              == "Already invited.")
        many = [mk(f"Inv{i}", 200 + i) for i in range(12)]
        friend(K, *many)
        codes = [invite(K, x)[0] for x in many]
        check(f"10 invites a minute, then 429 ({codes})", codes[:5] == [200] * 5 and 429 in codes)
        mono[0] += 61
        sweep()
        for x in many[:9]:
            friend(x, L)
            mono[0] += 0.5
            invite(x, L)
        held = invites(L)
        check(f"8 invites held, the oldest dropped ({len(held)})", len(held) == 8
              and "Inv0" not in [i["from"] for i in held] and held[0]["from"] == "Inv8")
        st, r = call(L, "POST", "/v1/blocks", {"name": "Inv5"})
        inv5 = next(i for i in held if i["from"] == "Inv5")
        check("a block since delivery: accept answers as an expired invite (410)",
              call(L, "POST", f"/v1/invites/{inv5['id']}/accept") == (410, {"error": "gone",
                                                                            "message": parties.INVITE_GONE}))
        for x in many:
            with core.LOCK:
                parties.party_leave(x, f"{x.name} left the party")
        mono[0] += 61
        sweep()
        # offline (Appear offline answers the same), racing, not a friend
        friend(M, N, O)
        N.events = None
        call(O, "PUT", "/v1/me/social", {"appear_offline": True})
        rn, ro = invite(M, N), invite(M, O)
        check(f"an offline friend and an Appear offline one: one answer ({rn}, {ro})", rn == ro
              and rn == (409, {"error": "not_allowed", "message": "They're offline."}))
        N.events = queue.Queue()
        call(O, "PUT", "/v1/me/social", {"appear_offline": False})
        check("not a friend: 404", invite(M, Z) == (404, {"error": "not_found", "message": "No such friend."}))

        # 3. join: open and invite only; the removed list; the review's S2 scenario (a stranger's Code-only lobby)
        reset()
        friend(P, Q, R, Ss)
        party_of_(P, Q)
        st, r = call(R, "POST", "/v1/friends/PtyP/join")
        check(f"join an open party from Friends ({st})", st == 200 and r.get("result") == "joined"
              and names_of(P.party) == ["PtyP", "PtyQ", "PtyR"])
        call(P, "PUT", "/v1/me/social", {"party_open": False})
        check("invite only: Not open to join", pres(Ss, "PtyP")["why"] == social.SOCIAL_NOT_OPEN
              and pres(Ss, "PtyQ")["why"] == social.SOCIAL_NOT_OPEN)
        check("invite only: You can't join that party.", call(Ss, "POST", "/v1/friends/PtyQ/join")
              == (409, {"error": "not_allowed", "message": parties.PARTY_CANT_JOIN}))
        call(P, "PUT", "/v1/me/social", {"party_open": True})
        drain(R)
        st, r = call(P, "POST", "/v1/party/kick", {"name": "PtyR"})
        check(f"remove: out of the party, told ({st})", st == 200 and names_of(P.party) == ["PtyP", "PtyQ"]
              and R.party is None and kinds(R, "party.updated")[-1] == {"party": None,
                                                                         "reason": "PtyP removed you from the party"})
        rj = call(R, "POST", "/v1/friends/PtyP/join")
        check(f"the removed list: Join refused, the same words ({rj})", rj == (409, {"error": "not_allowed",
                                                                                     "message": parties.PARTY_CANT_JOIN})
              and pres(R, "PtyP")["why"] == social.SOCIAL_NOT_OPEN)
        friend(Q, R)
        call(Q, "POST", "/v1/party/invite", {"name": "PtyR"})
        st, r = accept(R)
        check(f"... a member's invite still works ({st})", st == 200 and R.party is P.party)
        # the review's S2 scenario: a stranger's Code-only lobby
        stranger = mk("Strangr", 300)
        st, lbs = call(stranger, "POST", "/v1/lobbies", {"settings": {"visibility": 0}})
        code = lbs["lobby"]["code"]
        st, r = call(P, "POST", f"/v1/lobbies/{code}/join")
        check(f"the leader's party joins a lobby by code, whole ({st})", st == 200
              and all(a.lobby is core.S.lobbies[code] for a in (P, Q, R)))
        pp = pres(Ss, "PtyP")
        rs = call(Ss, "POST", "/v1/friends/PtyP/join")
        check(f"the review's S2: a party in a stranger's Code-only lobby refuses the leader's friend ({pp}, {rs})",
              pp["joinable"] is False and pp["why"] == social.SOCIAL_NOT_OPEN and rs[0] == 409
              and rs[1]["message"] == social.SOCIAL_CANT_JOIN and Ss.party is None and Ss.lobby is None)
        call(stranger, "POST", f"/v1/lobbies/{core.S.lobbies[code].id}/settings", {"visibility": 1})
        friend(stranger, Ss)
        st, r = call(Ss, "POST", "/v1/friends/PtyP/join")
        check(f"... open to friends with its host Ss's friend: Ss joins the party and the lobby ({st})", st == 200
              and Ss.party is P.party and Ss.lobby is core.S.lobbies[code])
        # 4.5: the leader leaves: the party leaves with them (lobby.left); a member leaves: the lobby and the party
        for a in (P, Q, R, Ss):
            drain(a)
        st, r = call(P, "POST", f"/v1/lobbies/{core.S.lobbies[code].id}/leave")
        lq = kinds(Q, "lobby.left")
        check(f"4.5: the leader leaves the lobby: the party leaves with them ({lq})", st == 200
              and all(a.lobby is None for a in (P, Q, R, Ss)) and names_of(P.party) == ["PtyP", "PtyQ", "PtyR", "PtyS"]
              and lq == [{"reason": "Your party left the lobby with PtyP"}] and stranger.lobby is not None)
        call(P, "POST", f"/v1/lobbies/{code}/join")
        call(Q, "POST", f"/v1/lobbies/{core.S.lobbies[code].id}/leave")
        check("4.5: a member leaves the lobby: the lobby and the party; the party stays",
              Q.lobby is None and Q.party is None and names_of(P.party) == ["PtyP", "PtyR", "PtyS"]
              and P.lobby is core.S.lobbies[code])
        call(stranger, "POST", f"/v1/lobbies/{core.S.lobbies[code].id}/kick", {"member": R.id})
        check("4.5: the host removes a member: the lobby and the party", R.lobby is None and R.party is None
              and names_of(P.party) == ["PtyP", "PtyS"])
        drain(Ss)
        call(stranger, "POST", f"/v1/lobbies/{core.S.lobbies[code].id}/kick", {"member": P.id})
        check("4.5: the host removes the leader: lobby and party; the rest stay, the next one leads",
              P.lobby is None and P.party is None and Ss.lobby is core.S.lobbies[code] and Ss.party is None)
        # time-out in a lobby: only them, as a removal (lobby.left); the party stays in the lobby
        friend(T, U, V)
        party_of_(T, U, V)
        st, lbt = call(T, "POST", "/v1/lobbies", {})
        tl = core.S.lobbies[lbt["lobby"]["code"]]
        check("4.5: the leader's create: the party in it, the leader hosts", tl.host is T
              and [m[0] for m in tl.members] == [T, U, V])
        check("4.5: a member's create and join refused", call(U, "POST", "/v1/lobbies", {})
              == (409, {"error": "party", "message": parties.PARTY_WORDS["lobby"]})
              and call(U, "POST", f"/v1/lobbies/{code}/join")[1].get("message") == parties.PARTY_WORDS["join"])
        V.events = None
        mono[0] += 31
        psweep()
        check("a member's time-out in a lobby: out of the party and the lobby; the party stays",
              V.party is None and V.lobby is None and names_of(T.party) == ["PtyT", "PtyU"] and U.lobby is tl)
        V.events = queue.Queue()
        # a leader's POST /v1/queue from a lobby: refused, nobody moved (the review's S1 scenario)
        rq = call(T, "POST", "/v1/queue", {"mode": 0})
        check(f"the review's S1: the leader's search from a lobby refused, nobody moved ({rq})",
              rq == (409, {"error": "party", "message": parties.PARTY_WORDS["in_lobby"]}) and T.lobby is tl
              and U.lobby is tl
              and not T.ticket and not U.ticket)
        T.events = None
        mono[0] += 31
        psweep()
        check("the leader's time-out in a lobby: only them, as a removal; the rest stay in the lobby",
              T.lobby is None and T.party is None and U.lobby is tl and U.party is None and tl.host is U)
        T.events = queue.Queue()
        call(U, "POST", f"/v1/lobbies/{tl.id}/leave")
        check("invariant after the lobby table", not invariant())

        # 4. leave, promote, the leader leaves; sizes
        reset()
        friend(A, B, C, D, E, F, G)
        party_of_(A, B, C)
        call(A, "POST", "/v1/queue", {"mode": 0})
        check("promote refused while searching", call(A, "POST", "/v1/party/promote", {"name": "PtyB"})
              == (409, {"error": "not_allowed", "message": "Not during a search."}))
        call(B, "DELETE", "/v1/queue")
        drain(B)
        st, r = call(A, "POST", "/v1/party/promote", {"name": "PtyB"})
        check(f"promote: B leads ({st})", st == 200 and A.party.leader is B
              and kinds(B, "party.updated")[-1]["reason"] == "You lead the party now")
        call(A, "POST", "/v1/party/promote", {"name": "PtyB"})
        check("only the leader promotes", A.party.leader is B)
        mono[0] += 1
        party_of_(B, D)
        drain(A)
        call(B, "POST", "/v1/party/leave")
        check(f"the leader leaves: the longest-present member leads ({names_of(A.party)})",
              A.party.leader is A and names_of(A.party) == ["PtyA", "PtyC", "PtyD"]
              and kinds(A, "party.updated")[-1]["reason"] == "You lead the party now")
        party_of_(A, E, F)
        check("a party of 6 (A, C, D, E, F + G)", party_of_(A, G).size() == 6)
        friend(A, H)
        check("a party of 6: an invite refused", invite(A, H) == (409, {"error": "not_allowed",
                                                                         "message": "Your party is full."}))
        check("a party's Showoff Quick Match refused (Q-S8)", call(A, "POST", "/v1/queue", {"mode": 2,
                                                                                          "format": "showoff"})
              == (409, {"error": "party", "message": parties.PARTY_WORDS["showoff"]}))
        for x in (D, E, F):
            call(x, "POST", "/v1/party/leave")
        st, lbh = call(H, "POST", "/v1/lobbies", {})
        for x in (I, K, L, M):
            call(x, "POST", f"/v1/lobbies/{lbh['lobby']['code']}/join")
        rf = call(A, "POST", f"/v1/lobbies/{lbh['lobby']['code']}/join")
        check(f"a lobby without room for the party ({rf})", rf == (409, {
            "error": "full", "message": "That lobby has 1 open spot: your party is 3."}) and A.lobby is None)
        for x in (H, I, K, L, M):
            call(x, "POST", f"/v1/lobbies/{lbh['lobby']['id']}/leave")
        bigair = {"pack": -1, "location": 8, "engine": "", "title": "Big Air", "mode": 2}
        st, r = call(A, "POST", "/v1/lobbies", {"settings": {"track": bigair, "rules": {"format": "showoff"}}})
        check(f"a party of 3 making a lobby with a saved Showoff gets Jam ({st}, {r.get('notice')})", st == 200
              and r["lobby"]["settings"]["rules"]["format"] == "jam" and "Jam" in r.get("notice", "")
              and r["lobby"]["settings"]["event"] == "bigair" and len(r["lobby"]["members"]) == 3)
        call(A, "POST", f"/v1/lobbies/{A.lobby.id}/leave")

        # 5. Quick Match: entries, first fit, the anchor, blocks ignored, builds, a member's cancel, changes stop it
        core.S.queue.clear()
        started.clear()
        for a in accs:
            a.ticket, a.race = None, None
        st, r = call(C, "POST", "/v1/queue", {"mode": 0})
        check("a member's search: 409 party", (st, r.get("message")) == (409, parties.PARTY_WORDS["search"]))
        st, r = call(A, "POST", "/v1/queue", {"mode": 0})
        check(f"the leader's search: one entry, the party's members share its ticket ({st})", st == 200
              and A.ticket and A.ticket == C.ticket == G.ticket and r["queue"]["found"] == 3)
        drain(C)
        st, r = call(C, "DELETE", "/v1/queue")
        qa = [d["queue"] for k, d in drain(A) if k == "queue.status"]
        check(f"a member's cancel ends the party's search ({qa[-1:]})", not A.ticket and not C.ticket and not G.ticket
              and qa and qa[-1]["state"] == "idle" and qa[-1]["message"] == "PtyC cancelled the search"
              and not core.S.queue)
        call(G, "POST", "/v1/party/leave")
        solos = [mk(f"Solo{i}", 400 + i) for i in range(8)]
        call(A, "POST", "/v1/queue", {"mode": 0})          # a party of 2 (A, C) ...
        for x in solos[:4]:
            call(x, "POST", "/v1/queue", {"mode": 0})      # ... + four solos
        qstep()
        check("a party of 2 + four solos: one race of 6", len(started) == 1 and set(started[0].humans)
              == {A, C, *solos[:4]} and A.race is C.race and not core.S.queue)
        for x in [A, C, *solos]:
            x.race = None
        started.clear()
        # parties of 4 and 3 never share. Round MF (TRACKVOTE.md 13): two humans make a match at once (no AI fill's
        # wait): the 4 starts with 2 AI on its tick (an older client's match: no vote), the 3 on the next
        friend(D, E, F, H, I, J, K)
        p4 = party_of_(D, E, F, H)
        p3 = party_of_(I, J, K)
        call(D, "POST", "/v1/queue", {"mode": 0})
        call(I, "POST", "/v1/queue", {"mode": 0})
        qstep()
        check(f"parties of 4 and 3: the 4 starts at once with AI, the 3 never shares "
              f"({[len(x.humans) for x in started]})",
              len(started) == 1 and set(started[0].humans) == set(p4.accs()) and started[0].ai == 2
              and all(a.ticket for a in p3.accs()))
        qstep()
        check("... the 3 starts on the next tick, its own match (3 AI)", len(started) == 2
              and set(started[1].humans) == set(p3.accs()) and started[1].ai == 3)
        for x in [*p4.accs(), *p3.accs()]:
            x.race = None
        started.clear()
        # the anchor always picked: four solos then a party of 5 behind: the four go (2 AI); the 5 waits for the tick
        for x in solos[:4]:
            call(x, "POST", "/v1/queue", {"mode": 0})
        mono[0] += 1
        p5 = party_of_(D, E, F, H, I)
        call(D, "POST", "/v1/queue", {"mode": 0})
        qstep()
        check(f"the anchor always picked: the 4 solos start, the party of 5 never split ({len(started)})",
              len(started) == 1 and set(started[0].humans) == set(solos[:4]) and all(a.ticket for a in p5.accs()))
        call(solos[4], "POST", "/v1/queue", {"mode": 0})
        qstep()
        check("a solo behind the party of 5: 6 on the next tick", len(started) == 2 and set(started[1].humans) ==
              set(p5.accs()) | {solos[4]})
        for x in [*p5.accs(), *solos]:
            x.race = None
        started.clear()
        # two entries matched together though a rider of one blocked a rider of the other (Q-S2)
        call(F, "POST", "/v1/blocks", {"name": "Solo5"})
        call(D, "POST", "/v1/queue", {"mode": 0})
        call(solos[5], "POST", "/v1/queue", {"mode": 0})
        qstep()
        check("Q-S2: a party and a solo it blocked, in one race", len(started) == 1 and F in started[0].humans
              and solos[5] in started[0].humans)
        for x in [*p5.accs(), *solos]:
            x.race = None
        call(F, "DELETE", "/v1/blocks/Solo5")
        started.clear()
        # a member's old build refuses the leader's search, naming them
        core.ARGS.builds = "0.9.0-alpha+0123abcd"
        for x in p5.accs():
            x.build = "0.9.0-alpha+0123abcd"
        E.build = "0.8.3-alpha+12345678"
        core.BUILD.set("0.9.0-alpha+0123abcd")  # (the leader's own call: its header's build)
        rb = call(D, "POST", "/v1/queue", {"mode": 0})
        core.BUILD.set("")
        check(f"a member's old build: the leader's search refused, naming them ({rb})",
              rb == (409, {"error": "party", "message": "PtyE needs the update."}) and not D.ticket)
        core.ARGS.builds = ""
        core.ARGS.data = "0123456789abcdef"
        for x in p5.accs():
            x.data = "0123456789abcdef"
        F.data = "fedcba9876543210"
        core.DATA.set("0123456789abcdef")
        rd = call(D, "POST", "/v1/queue", {"mode": 0})
        core.DATA.set("")
        check(f"a member's game data: refused, naming them ({rd})", rd == (409, {
            "error": "party", "message": "PtyF's game data differs from the service's."}) and not D.ticket)
        core.ARGS.data = ""
        # any change stops the search: leave, a time-out, busy, a ban, a boot, another party's invite
        stops = []
        for how in ("leave", "timeout", "busy", "boot", "invite", "ban"):
            if D.party is None or D.party.size() < 3:
                for x in (E, F, H, I):
                    if x.party is None and not x.banned:
                        invite(D, x)
                        accept(x)
            pt = D.party
            victim = pt.accs()[-1]
            call(D, "POST", "/v1/queue", {"mode": 0})
            for x in pt.accs():
                drain(x)
            if how == "leave":
                call(victim, "POST", "/v1/party/leave")
            elif how == "timeout":
                victim.events = None
                mono[0] += 31
                psweep()
                victim.events = queue.Queue()
            elif how == "busy":
                call(victim, "PUT", "/v1/me/busy", {"busy": "customizing"})
            elif how == "boot":
                with core.LOCK:
                    presence.drop_stale(victim, "a new game session", boot=True)
            elif how == "invite":
                friend(victim, Z)
                invite(Z, victim)
                accept(victim)
            elif how == "ban":
                with core.LOCK:
                    accounts.account_ban(victim, "a test")
                victim.events = None
            msgs = [d["queue"].get("message") for k, d in drain(D) if k == "queue.status"]
            stops.append((how, not any(a.ticket for a in pt.accs()), msgs[-1:] if msgs else None))
            if how == "busy":
                call(victim, "PUT", "/v1/me/busy", {"busy": ""})
                call(victim, "POST", "/v1/party/leave")
            if how == "invite":
                call(victim, "POST", "/v1/party/leave")
            check(f"invariant after the search stopped ({how})", not invariant())
        want = {"leave": "left the party", "timeout": "lost connection", "busy": "is customizing", "boot":
                "left the party", "invite": "left the party", "ban": "left the party"}
        check(f"any change stops the party's search, each member told why ({stops})",
              all(ok and m and m[0].startswith("The search stopped: ") and m[0].endswith(want[h])
                  for h, ok, m in stops))
        with core.LOCK:
            accounts.account_unban([a for a in core.S.accounts.values() if a.banned][0])

        # 6. busy: the leader's moves refused, a lapse after 10 minutes
        reset()
        party_of_(A, B)
        call(B, "PUT", "/v1/me/busy", {"busy": "customizing"})
        wb = "Waiting for PtyB (customizing)."
        check("busy: the leader's search, create and join refused",
              call(A, "POST", "/v1/queue", {"mode": 0})[1].get("message") == wb
              and call(A, "POST", "/v1/lobbies", {})[1].get("message") == wb)
        check("busy shows on the party card", call(A, "GET", "/v1/party")[1]["party"]["members"][1]["busy"]
              == "customizing")
        check("busy: a bad value 400", call(B, "PUT", "/v1/me/busy", {"busy": "x"})[0] == 400)
        drain(A)
        mono[0] += parties.BUSY_S + 1
        sweep()
        ups = kinds(A, "party.updated")
        check(f"busy lapses after 10 minutes (party.updated) ({ups[-1:] if ups else ups})", ups
              and ups[-1]["party"]["members"][1]["busy"] == "" and call(A, "POST", "/v1/queue", {"mode": 0})[0] == 200)
        call(A, "DELETE", "/v1/queue")
        # a block inside a party (2.3): the leader's takes the other out of the party (onto its removed list), never out
        # of a lobby; a member's block of the leader takes the member out
        party_of_(A, C)
        call(A, "POST", "/v1/lobbies", {})
        lb6 = A.lobby
        call(A, "POST", "/v1/blocks", {"name": "PtyB"})
        check("a leader's block: the other out of the party (removed), still in the lobby",
              B.party is None and B.id in A.party.removed and B.lobby is lb6 and names_of(A.party) == ["PtyA", "PtyC"])
        call(C, "POST", "/v1/blocks", {"name": "PtyA"})
        check("a member's block of the leader: the member out (the party of one ends), the lobby as it was",
              C.party is None and A.party is None and C.lobby is lb6 and A.lobby is lb6 and not invariant())
        call(A, "DELETE", "/v1/blocks/PtyB")
        call(C, "DELETE", "/v1/blocks/PtyA")
        friend(A, B, C)                         # (a block ended those friendships)

        # 7. Race Again: the leader's yes takes the present members only; a member's vote 409; the order
        reset()
        friend(P, Q, R, Ss)
        party_of_(P, Q, R, Ss)
        for x in solos[:2]:
            call(x, "POST", "/v1/queue", {"mode": 0})
        call(P, "POST", "/v1/queue", {"mode": 0})
        qstep()
        race = started[-1]
        check("the party's Quick Match race (4 + 2 solos)", set(race.humans) == {P, Q, R, Ss, *solos[:2]})
        with core.LOCK:
            presence.drop_stale(Ss, "a new game session", boot=True)  # Ss restarts mid-race: kept for Rejoin
        check("a boot mid-race: kept in the party for its race", Ss.party is P.party and Ss.party_boot)
        Q.events = None
        mono[0] += 120
        psweep()
        check("a member's time-out never mid-race", Q.party is P.party)
        Q.events = queue.Queue()
        call(R, "PUT", "/v1/me/busy", {"busy": "customizing"})
        drain(P)
        finish(race, auto=(race.humans.index(Q),))        # Q left the race (AUTO at its end)
        check("the race's end: the restarted member leaves before the vote", Ss.party is None and race.vote_open)
        check("a member's own vote: 409 party", call(Q, "POST", f"/v1/races/{race.id}/vote", {"again": True})
              == (409, {"error": "party", "message": parties.PARTY_WORDS["vote"]}))
        call(solos[0], "POST", f"/v1/races/{race.id}/vote", {"again": True})
        call(solos[1], "POST", f"/v1/races/{race.id}/vote", {"again": True})
        drain(Q)
        drain(R)
        call(P, "POST", f"/v1/races/{race.id}/vote", {"again": True})
        check(f"the leader's yes counts for itself only here (Q left, R busy): 3 of 6, open ({sorted(race.votes)})",
              race.votes == {solos[0].id, solos[1].id, P.id} and race.vote_open)
        call(Ss, "POST", f"/v1/races/{race.id}/vote", {"again": True})     # (out of the party now: its own vote)
        nxt = started[-1]
        check(f"Race Again carried at 4: the leader and the present riders only ({[a.name for a in nxt.humans]})",
              nxt is not race and set(nxt.humans) == {P, solos[0], solos[1], Ss})
        rq, rr = kinds(Q, "party.updated"), kinds(R, "party.updated")
        check("the members it didn't take leave the party with the words", Q.party is None and R.party is None
              and rq[-1]["reason"] == rr[-1]["reason"] == "Your party went on to the next event without you")
        call(R, "PUT", "/v1/me/busy", {"busy": ""})
        # the leader's yes counts for each present member; a closed vote leaves the party in the hub
        finish(nxt)
        reset()
        party_of_(P, Q, R)
        call(P, "POST", "/v1/queue", {"mode": 0})
        for x in solos[:3]:
            call(x, "POST", "/v1/queue", {"mode": 0})
        qstep()
        race = started[-1]
        finish(race)
        call(P, "POST", f"/v1/races/{race.id}/vote", {"again": True})
        check(f"the leader's yes: 3 of 6 votes, one for each present member ({sorted(race.votes)})",
              race.votes == {P.id, Q.id, R.id} and race.vote_open)
        call(solos[0], "POST", f"/v1/races/{race.id}/vote", {"again": True})
        nxt = started[-1]
        check("... carried at 4: the party goes on whole", set(nxt.humans) == {P, Q, R, solos[0]} and P.party.size()
              == 3)
        finish(nxt)
        with core.LOCK:
            nxt.close_vote()
        check("a closed vote: everyone in the hub, the party as it is", P.party is not None and P.party.size() == 3
              and all(a.race is None for a in (P, Q, R)) and not invariant())
        # party.updated is held while racing, then sent after race.results
        call(P, "POST", "/v1/queue", {"mode": 0})
        for x in solos[:3]:
            x.race = None
            call(x, "POST", "/v1/queue", {"mode": 0})
        qstep()
        race = started[-1]
        drain(Q)
        call(R, "POST", "/v1/party/leave")
        held = kinds(Q, "party.updated")
        finish(race)
        after = [k for k, d in drain(Q) if k in ("race.results", "party.updated")]
        check(f"party.updated held in a race, sent after race.results ({held}, {after})", not held
              and after[:2] == ["race.results", "party.updated"])
        # round URC2: the podium and the results screen keep the riders out of the hub past a 15-20 s vote: each
        # human's return (its first GET /v1/me since the end) gives the vote --vote s from then, up to vote_cap
        back = [a for a in race.humans if a.race is race]
        with core.LOCK:
            race.vote_ends = time.monotonic() - 0.1     # its time is up, but nobody is back from the race yet
        race.vote_due()
        waited = race.vote_open
        with core.LOCK:
            race.vote_ends = time.monotonic() + 1.0     # (as if the podium had taken the rest)
        drain(back[0])
        call(back[0], "GET", "/v1/me")
        left = race.vote_json()["left_ms"]
        ups = [d["vote"]["left_ms"] for k, d in drain(back[0]) if k == "vote.updated"]
        call(back[0], "GET", "/v1/me")
        once = race.vote_json()["left_ms"]
        with core.LOCK:
            race.vote_ends, race.vote_cap = time.monotonic() + 1.0, time.monotonic() + 3.0
        call(back[1], "GET", "/v1/me")
        capped = race.vote_json()["left_ms"]
        check(f"Race Again: open until a human is back ({waited}); a return gives it --vote s ({left} ms left, "
              f"pushed {ups}), once ({once}), to the cap ({capped})", waited and race.vote_open
              and left > (core.ARGS.vote - 1) * 1000 and ups
              and ups[-1] > (core.ARGS.vote - 1) * 1000 and once <= left and 1000 < capped <= 3000)
        with core.LOCK:
            race.close_vote()

        # 8. ranked duos (RANKED.md 13.2's entry; real records for R2's checks)
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        ranked_queue.ranked_startup()
        ranked_rating.RM.gate = 1
        reset()
        party_of_(A, B)
        st, r = call(A, "POST", "/v1/queue", {"ranked": "race"})
        check(f"a duo: the leader of 2's ranked Race search makes one entry ({st}, {r.get('message')})", st == 200
              and A.ticket == B.ticket and A.ranked_mate is B and B.ranked_mate is A and r["queue"]["duo"]
              and len(core.S.queue) == 2)
        check("a duo's member: 409 party", call(B, "POST", "/v1/queue", {"ranked": "race"})
              == (409, {"error": "party", "message": parties.PARTY_WORDS["search"]}))
        call(A, "DELETE", "/v1/queue")
        check("ranked Showoff from a party: 409 party", call(A, "POST", "/v1/queue", {"ranked": "showoff"})
              == (409, {"error": "party", "message": parties.PARTY_WORDS["solo"]}))
        party_of_(A, C)
        check("ranked from a party of 3: 409 party", call(A, "POST", "/v1/queue", {"ranked": "race"})
              == (409, {"error": "party", "message": parties.PARTY_WORDS["duos"]}))
        with core.LOCK:
            idle3 = ranked_queue.ranked_queue_ctx("race")[2]
        call(C, "POST", "/v1/party/leave")
        with core.LOCK:
            idle2 = ranked_queue.ranked_queue_ctx("race")[2]
        check(f"R2's early start: a party of 3's members aren't eligible ({idle3}, {idle2})", idle2 == idle3 + 3)
        words = []
        ranked_rating.RM.rp[(A.id, "race")], ranked_rating.RM.rp[(B.id, "race")] = 900, 1250
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        ranked_rating.RM.rp[(B.id, "race")] = 1100
        ranked_rating.RM.cooldown[B.id] = (time.time() + 900, "left")
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        ranked_rating.RM.cooldown.pop(B.id)
        ranked_rating.RM.levels[B.id] = 0
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        ranked_rating.RM.levels.pop(B.id)
        B.build = "0.8.3-alpha+12345678"
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        B.build = ""
        check(f"the duo's refusals in words, the partner named, nothing of theirs ({words})",
              [(w[0], w[1]["error"], w[1]["message"]) for w in words] == [
                  (409, "too_far", "You're more than 300 rank points apart: a duo's limit."),
                  (409, "partner_cooldown", "PtyB can't search ranked right now."),
                  (409, "partner_locked", "PtyB hasn't opened ranked yet."),
                  (409, "partner_build", "PtyB needs the update.")] and not core.S.queue)
        r_busy = parties.party_duo_words(core.Fail(409, "partner_busy",
                                                   "Your duo partner is searching, riding or in a lobby."),
                                         B).message  # (a member is where its leader is: R2's busy word, for
                                                     # completeness)
        check(f"partner_busy in words ({r_busy})", r_busy == "PtyB is busy.")
        # a duo + 1 never starts ("a duo needs 4"); a fourth searcher starts it
        call(A, "POST", "/v1/queue", {"ranked": "race"})
        call(solos[2], "POST", "/v1/queue", {"ranked": "race"})
        mono[0] += 200
        qstep()
        with core.LOCK:
            qj = matchmaking.queue_json(A)
        check(f"a duo + 1: never starts; the tile reads found 3, duo, no AI fill ({qj['found']}, "
              f"{qj['ai_fill_in_ms']})", not [r for r in started if r.ranked] and qj["found"] == 3 and qj["duo"]
              and qj["ai_fill_in_ms"] == -1)
        call(solos[3], "POST", "/v1/queue", {"ranked": "race"})
        mono[0] += 61
        qstep()
        rk = [r for r in started if r.ranked]
        check(f"... a fourth searcher starts it ({[a.name for a in rk[-1].humans] if rk else None})", len(rk) == 1
              and set(rk[0].humans) == {A, B, solos[2], solos[3]} and rk[0].duos == [(A.id, B.id)]
              and rk[0].min_humans == 4)
        # a call-off with both present: re-queued as a duo, the party whole
        race = rk[0]
        race.joined = {A.id: 10.0, B.id: 10.0, solos[2].id: 20.0, solos[3].id: 30.0}
        finish(race, called=True, no_shows=(race.humans.index(solos[3]),))
        check("a call-off with the duo present: back as a duo, the party whole", A.ticket and A.ticket == B.ticket
              and A.ranked_mate is B and A.party is B.party and A.party.size() == 2 and not invariant())
        # a member leaving mid-search ends the entry for both with 4.4's words
        drain(A)
        call(B, "POST", "/v1/party/leave")
        qa = [d["queue"] for k, d in drain(A) if k == "queue.status"]
        check(f"a duo member leaves mid-search: the entry ends for both ({qa[-1:]})", not A.ticket and not B.ticket
              and qa[-1]["message"] == "The search stopped: PtyB left the party")
        # a call-off with the member a no-show: the party ends, the leader back in the search alone
        ranked_rating.RM.cooldown.clear()
        party_of_(A, B)
        core.S.queue.clear()
        for a in solos:
            a.ticket, a.race = None, None
        call(A, "POST", "/v1/queue", {"ranked": "race"})
        for x in solos[4:6]:
            ranked_rating.RM.cooldown.pop(x.id, None)
            call(x, "POST", "/v1/queue", {"ranked": "race"})
        mono[0] += 61
        qstep()
        race = [r for r in started if r.ranked][-1]
        drain(A)
        drain(B)
        finish(race, called=True, no_shows=(race.humans.index(B),))
        ua, ub = kinds(A, "party.updated"), kinds(B, "party.updated")
        check(f"a duo's no-show (Q-S12): the party ends, the leader searches on alone ({ua[-1:]}, {ub[-1:]})",
              A.party is None and B.party is None and A.ticket and not B.ticket and A.ranked_mate is None
              and ua[-1] == {"party": None, "reason": "PtyB missed the start: you're back in the search alone"}
              and ub[-1] == {"party": None, "reason": "You missed the start: you left the party"} and not invariant())
        records.RECORDS.db.close()
        records.RECORDS = None
        core.S.queue.clear()
        for a in accs + solos:
            a.ticket, a.ranked_mate, a.race = None, None, None

        # 9. the rename revert (S1's open question): the old owner takes its name back at once, no new cooldown
        st, r = call(W, "PUT", "/v1/me/name", {"name": "PtyW2"})
        t0 = W.name_changed
        taken = call(X, "PUT", "/v1/me/name", {"name": "PtyW"})
        st2, r2 = call(W, "PUT", "/v1/me/name", {"name": "PtyW3"})
        mono[0] += 5
        wall[0] += 60
        st3, r3 = call(W, "PUT", "/v1/me/name", {"name": "PtyW"})
        check(f"a revert: the held name taken back at once, the cooldown not restarted ({st}, {st2}, {st3})",
              st == 200 and st2 == 429 and st3 == 200 and W.name == "PtyW" and W.name_changed == t0
              and taken[1].get("error") == "name_taken")
        check("after the revert: still the rename's cooldown for a new name; the given-up name held for W",
              call(W, "PUT", "/v1/me/name", {"name": "PtyW4"})[0] == 429
              and call(X, "PUT", "/v1/me/name", {"name": "PtyW2"})[1].get("error") == "name_taken"
              and call(W, "PUT", "/v1/me/name", {"name": "PtyW2"})[0] == 200)
        # 10. --social off: the party calls 503 social_off
        core.ARGS.social = "off"
        check("--social off: 503 social_off", call(A, "GET", "/v1/party")[1].get("error") == "social_off"
              and call(A, "POST", "/v1/party/invite", {"name": "PtyB"})[0] == 503)
        core.ARGS.social = "on"
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        time.time, time.monotonic = real_time, real_mono

    # 11. the randomized sequence test (the review's S13): the hub's functions driven with a fake clock through random
    # steps, seeded and repeatable, the invariant checker after every step
    def sequence(seed, steps):
        core.S, records.RECORDS, ranked_rating.RM = core.State(), None, ranked_rating.RankedMem()
        ranked_rating.RM.gate = 1
        rng = random.Random(seed)

        def fake_check(acc, ladder):            # (no records here: ranked's own checks are R2's suite's)
            if ladder not in ranked_rating.LADDERS:
                raise core.Fail(400, "bad_request", "ranked: race or showoff.")
            if acc.banned:
                raise core.Fail(403, "locked", "Ranked opens at level 1.")
        ranked_queue.ranked_check = fake_check
        w, m = [float(fixture.FIXTURE_T0)], [20000.0]
        time.time, time.monotonic = (lambda: w[0]), (lambda: m[0])
        pool = [mk(f"Seq{i:02d}", 600 + i) for i in range(14)]
        fresh = [700]
        for i, a in enumerate(pool):
            for b in pool[i + 1:]:
                if rng.random() < 0.7:
                    with core.LOCK:
                        social.friends_make(a, b)
        trail, bad = [], []
        tracks = [{}, {"settings": {"track": {"pack": -1, "location": 8, "engine": "", "title": "Big Air",
                                              "mode": 2}, "rules": {"format": rng.choice(["showoff", "jam"])}}}]

        def live():
            return [a for a in core.S.accounts.values() if not a.banned and a.name_set]

        def pick(xs):
            xs = list(xs)
            return xs[rng.randrange(len(xs))] if xs else None

        def friends_of(a):
            return [core.S.accounts[i] for i in sorted(core.S.friends.get(a.id, {})) if i in core.S.accounts]

        # the steps' mix: weighted towards making parties (invites, accepts, joins), then moving them about
        OPS = (["invite"] * 6 + ["accept"] * 6 + ["join"] * 3 + ["linvite", "decline", "leave", "kick", "promote",
                                                                 "create", "ljoin", "lleave", "lkick", "start"]
               + ["ready", "qm", "ranked", "cancel", "cancel", "tick", "tick", "tick", "finish", "finish", "vote",
                  "vote", "close", "close", "block", "unblock", "busy", "drop", "back", "sweep", "boot", "ban",
                  "delete", "friend", "open"])
        biggest = 0
        for step in range(steps):
            op = rng.choice(OPS)
            a = pick(live())
            if a is None:
                b = pick(x for x in core.S.accounts.values() if x.banned)
                with core.LOCK:
                    accounts.account_unban(b)
                b.events = queue.Queue()
                a = b
            res = None
            leaders = [p.leader for p in sorted(core.S.parties.values(), key=lambda p: p.id) if p.size() >= 2
                       and not p.leader.banned]
            if op in ("kick", "promote", "qm", "ranked", "create", "ljoin") and leaders and rng.random() < 0.7:
                a = pick(leaders)               # (the leader's own moves, more often than a solo rider's)
            elif op == "invite" and core.S.parties and rng.random() < 0.6:
                a = pick(x for p in sorted(core.S.parties.values(), key=lambda p: p.id) for x in p.accs()
                         if not x.banned) or a
            try:
                if op == "invite":
                    f = pick(friends_of(a))
                    res = call(a, "POST", "/v1/party/invite", {"name": f.name})[0] if f else None
                elif op == "linvite" and a.lobby is not None:
                    f = pick(friends_of(a))
                    res = call(a, "POST", f"/v1/lobbies/{a.lobby.id}/invite", {"name": f.name})[0] if f else None
                elif op in ("accept", "decline"):
                    invs = sorted((i for i in core.S.social_invites.values() if i["delivered"]),
                                  key=lambda i: (i["at"], i["from"], i["to"]))
                    inv = pick(invs)
                    if inv is not None and inv["to"] in core.S.accounts:
                        res = call(core.S.accounts[inv["to"]], "POST", f"/v1/invites/{inv['id']}/{op}")[0]
                elif op == "join":
                    f = pick(friends_of(a))
                    res = call(a, "POST", f"/v1/friends/{f.name}/join")[0] if f else None
                elif op == "leave":
                    res = call(a, "POST", "/v1/party/leave")[0]
                elif op in ("kick", "promote") and a.party is not None:
                    v = pick(x for x in a.party.accs() if x is not a)
                    res = call(a, "POST", f"/v1/party/{op}", {"name": v.name})[0] if v else None
                elif op == "create":
                    res = call(a, "POST", "/v1/lobbies", pick(tracks))[0]
                elif op == "ljoin":
                    lb = pick(sorted(core.S.lobbies.values(), key=lambda x: x.id))
                    res = call(a, "POST", f"/v1/lobbies/{lb.code}/join")[0] if lb else None
                elif op == "lleave" and a.lobby is not None:
                    res = call(a, "POST", f"/v1/lobbies/{a.lobby.id}/leave")[0]
                elif op == "lkick" and a.lobby is not None:
                    v = pick(x[0] for x in a.lobby.members if x[0] is not a)
                    res = call(a, "POST", f"/v1/lobbies/{a.lobby.id}/kick", {"member": v.id})[0] if v else None
                elif op == "ready" and a.lobby is not None:
                    for x in [y[0] for y in a.lobby.members]:
                        call(x, "POST", f"/v1/lobbies/{a.lobby.id}/ready", {"ready": True})
                    res = 200
                elif op == "start" and a.lobby is not None:
                    res = call(a, "POST", f"/v1/lobbies/{a.lobby.id}/start")[0]
                elif op == "qm":
                    res = call(a, "POST", "/v1/queue", {"mode": rng.randrange(4),
                                                        "format": rng.choice(["jam", "showoff"])})[0]
                elif op == "ranked":
                    res = call(a, "POST", "/v1/queue", {"ranked": rng.choice(["race", "race", "showoff"])})[0]
                elif op == "cancel":
                    res = call(a, "DELETE", "/v1/queue")[0]
                elif op == "tick":              # (time passing: the hub's each-second sweeps run too)
                    m[0] += rng.choice([0, 1, 1, 2, 5, 5, 10, 20, 31, 61, 200])
                    with core.LOCK:
                        presence.presence_sweep(m[0])
                        social.social_sweep()
                        matchmaking.queue_step()
                elif op == "finish":
                    r = pick(x for x in sorted(core.S.races.values(), key=lambda x: x.id) if x.state == "racing")
                    if r is not None:
                        hs = list(range(len(r.humans)))
                        if r.ranked and rng.random() < 0.5:
                            finish(r, called=True, no_shows=tuple(s for s in hs if rng.random() < 0.3))
                        else:
                            finish(r, auto=tuple(s for s in hs if rng.random() < 0.2))
                elif op == "vote":
                    r = pick(x for x in sorted(core.S.races.values(), key=lambda x: x.id) if x.vote_open)
                    if r is not None:
                        v = pick(x for x in r.humans if x.race is r and not x.banned)
                        if v is not None:
                            res = call(v, "POST", f"/v1/races/{r.id}/vote", {"again": rng.random() < 0.8})[0]
                elif op == "close":
                    r = pick(x for x in sorted(core.S.races.values(), key=lambda x: x.id) if x.vote_open)
                    if r is not None:
                        r.close_vote()
                elif op in ("block", "unblock"):
                    f = pick(x for x in live() if x is not a)
                    if f is not None:
                        res = (call(a, "POST", "/v1/blocks", {"name": f.name}) if op == "block"
                               else call(a, "DELETE", f"/v1/blocks/{f.name}"))[0]
                elif op == "busy":
                    res = call(a, "PUT", "/v1/me/busy", {"busy": rng.choice(["customizing", ""])})[0]
                elif op == "drop":
                    a.events = None
                elif op == "back":
                    a.events = a.events or queue.Queue()
                elif op == "sweep":
                    m[0] += rng.choice([1, 1, 10, 31, 61, 121])
                    with core.LOCK:
                        presence.presence_sweep(m[0])
                        social.social_sweep()
                elif op == "boot":
                    with core.LOCK:
                        presence.drop_stale(a, "a new game session", boot=True)
                elif op == "ban":
                    if rng.random() < 0.2:
                        with core.LOCK:
                            accounts.account_ban(a, "a test")
                        a.events = None
                    else:
                        b = pick(x for x in core.S.accounts.values() if x.banned)
                        if b is not None:
                            with core.LOCK:
                                accounts.account_unban(b)
                            b.events = queue.Queue()
                elif op == "delete" and rng.random() < 0.2:
                    with core.LOCK:
                        accounts.account_delete(a)
                    n = mk(f"Seq{fresh[0]}", fresh[0])
                    fresh[0] += 1
                    for b in rng.sample(live(), min(5, len(live()))):
                        if b is not n:
                            with core.LOCK:
                                social.friends_make(n, b)
                elif op == "friend":
                    f = pick(x for x in live() if x is not a and not social.blocked_either(a.id, x.id))
                    if f is not None:
                        with core.LOCK:
                            if social.is_friend(a.id, f.id) and rng.random() < 0.3:
                                social.friends_end(a.id, f.id)
                            else:
                                social.friends_make(a, f)
                elif op == "open":
                    res = call(a, "PUT", "/v1/me/social", {"party_open": rng.random() < 0.7})[0]
            except Exception as e:
                import traceback
                bad.append(f"seed {seed} step {step} {op}: {type(e).__name__}: {e} "
                           f"({traceback.format_exc().strip().splitlines()[-3].strip()})")
                break
            for x in core.S.accounts.values():
                if x.events is not None:
                    while not x.events.empty():
                        x.events.get()
            trail.append((op, res))
            biggest = max([biggest] + [p.size() for p in core.S.parties.values()])
            why = invariant()
            if why:
                bad.append(f"seed {seed} step {step} after {op} ({res}): {why[:3]}")
                break
        counts = (sum(1 for o, r in trail if o in ("accept", "join") and r == 200), biggest)
        return trail, bad, counts

    real_out = sys.stdout
    try:
        seen_ops, sizes = set(), []
        for seed in (1, 2, 3, 7):
            trail, bad, counts = sequence(seed, 2500)
            fails.extend(bad)
            seen_ops.update(o for o, r in trail if r == 200)
            sizes.append(counts)
            if bad:
                break
        again = sequence(1, 600)[0]
        first = sequence(1, 600)[0]
        check("the sequence test is repeatable (seed 1, 600 steps twice: the same steps and answers)", again == first)
        check(f"the sequence test reached the paths ({sorted(seen_ops)})", {"invite", "accept", "join", "leave", "kick",
                                                                            "promote", "create", "ljoin", "qm",
                                                                            "ranked", "cancel"} <= seen_ops)
    except Exception as e:
        import traceback
        fails.append(f"sequence: {type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        time.time, time.monotonic = real_time, real_mono
        races.start_race, ranked_queue.ranked_check = real_start, real_check
        races.Race.vote_timer = real_timer
        sys.stdout = real_out
        sys.stdout = real
        (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
         core.ARGS.lobby_max, core.ARGS.crash_dir,
         core.ARGS.ai_fill, core.ARGS.member_timeout, core.ARGS.exe, core.ARGS.runs, core.ARGS.vote, core.ARGS.showoff,
         core.ARGS.track, core.ARGS.preset,
         core.ARGS.test_force_event, core.ARGS.ranked_level, records.RECORDS, ranked_rating.RM, keys) = saved
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keys)
        shutil.rmtree(tmp, ignore_errors=True)

    # 13. on loopback (the real clocks): hub_bots.py --social --lead-party against this hub, a stand-in race server
    # deciding the places (R2's FAKE_RANKED_SERVER)
    saved2 = (core.ARGS.exe, core.ARGS.runs, core.ARGS.ranked_level, core.ARGS.ai_fill, core.ARGS.vote,
              core.ARGS.social, core.ARGS.state, core.ARGS.alpha,
              core.ARGS.builds, core.ARGS.data, core.ARGS.rate, races.MATCH_FOUND_S, races.Race.launch,
              records.RECORDS, ranked_rating.RM, dict(server_exe.SERVER_KEYS),
              core.ARGS.test_trackvote, core.ARGS.track_vote)
    tmp2 = tempfile.mkdtemp(prefix="ssx3_party_loop_")
    fake = os.path.join(tmp2, "fake_server.py")
    with open(fake, "w") as f:
        f.write(test_rated.FAKE_RANKED_SERVER)
    exe = os.path.join(tmp2, "ssx3_server")
    with open(exe, "wb") as f:
        f.write(b"stand-in exe: " + server_exe.MIN_HUMANS_MARK + b"\n")

    def launch(self):
        open(self.env["SSX3_CTL"], "w").close()
        with open(self.log_path, "wb") as err:
            self.proc = subprocess.Popen([sys.executable, "-I", fake], env=self.env, stdout=subprocess.DEVNULL,
                                         stderr=err, stdin=subprocess.DEVNULL)

    def loopback(tag, lead, n, matches, ai_fill, ranked=False, vote=0.0):
        """N bots (TAG_A ...), the first LEAD a party, MATCHES races each; VOTE (round MF): every client has the vote's
        screens (--test-trackvote), the vote that long (the joining window). @return (the bots' log, the races)"""
        core.S, ranked_rating.RM = core.State(), ranked_rating.RankedMem()
        records.RECORDS = records.Records(os.path.join(tmp2, f"{tag}.db"), "alpha") if ranked else None
        ranked_queue.ranked_startup()
        core.ARGS.ai_fill, core.ARGS.test_trackvote, core.ARGS.track_vote = ai_fill, vote > 0, vote or 15.0
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        stop = threading.Event()

        def ticker():                           # (the hub's queue and social ticks)
            while not stop.is_set():
                time.sleep(0.2)
                with core.LOCK:
                    matchmaking.queue_step()
                    social.social_sweep()
        threading.Thread(target=ticker, daemon=True).start()
        bots = os.path.join(core.HERE, "hub_bots.py")
        roles = ",".join(f"{tag}_{c}" for c in "ABCDEF"[:n])
        stopf = os.path.join(tmp2, f"{tag}.stop")
        logf = os.path.join(tmp2, f"{tag}.log")
        with open(logf, "w") as blog:
            bp = subprocess.Popen([sys.executable, bots, "--hub", f"http://127.0.0.1:{port}", "--roles", roles,
                                   "--social", "--lead-party", str(lead), "--matches", str(matches), "--delay", "0",
                                   "--gap", "0.1", "--solo-gap", "1.0" if ranked else "0.3", "--stop", stopf]
                                  + (["--ranked", "race"] if ranked else []), stdout=blog, stderr=subprocess.STDOUT)
            try:
                bp.wait(timeout=90)
            except subprocess.TimeoutExpired:
                open(stopf, "w").close()
                try:
                    bp.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    bp.kill()
                    bp.wait()
        stop.set()
        for _ in range(40):                     # (the last race's server)
            with core.LOCK:
                if all(r.state == "done" for r in core.S.races.values()):
                    break
            time.sleep(0.25)
        with core.LOCK:
            races = [([a.name for a in r.humans], r.ranked, [tuple(sorted(core.S.accounts[i].name for i in d))
                                                           for d in r.duos],
                      r.min_humans) for r in sorted(core.S.races.values(), key=lambda r: r.id)]
        httpd.shutdown()
        httpd.server_close()
        if records.RECORDS is not None:
            records.RECORDS.db.close()
        return open(logf).read(), races
    lfails = []
    try:
        sys.stdout = out
        server_exe.SERVER_KEYS.clear()
        core.ARGS.exe, core.ARGS.runs, core.ARGS.ranked_level, core.ARGS.vote, core.ARGS.social = exe, os.path.join(tmp2, "runs"), 1, 3.0, "on"
        core.ARGS.state, core.ARGS.alpha, core.ARGS.builds, core.ARGS.data, core.ARGS.rate = None, False, "", "", (1000.0, 1000.0)
        os.makedirs(core.ARGS.runs, exist_ok=True)
        races.MATCH_FOUND_S = 0.1
        races.Race.launch = launch
        # round MF (TRACKVOTE.md 13): a party of 3 is three humans: its match forms at once (an older client's: no
        # vote, Race Again after it); solos join a party's match in its vote (the joining window)
        b3, r3 = loopback("Pa", 3, 3, 2, 60.0)
        party3 = {"Pa_A", "Pa_B", "Pa_C"}
        if not ("the party rode 2 race(s)" in b3 and len(r3) == 2 and set(r3[0][0]) == set(r3[1][0]) == party3
                and not r3[0][1] and not r3[1][1]
                and "voted Race Again (200, for the party), after its 2 member(s)" in b3
                and b3.count("a member's own vote: 409 party") == 2
                and "party: the party searches Quick Match as one entry" in b3):
            lfails.append(f"loopback: a party of 3 through Quick Match at once, Race Again with the party ({r3})")
        b2, r2 = loopback("Pb", 2, 6, 1, 60.0, vote=5.0)
        if not ("the party rode 1 race(s)" in b2 and len(r2) == 1 and len(r2[0][0]) == 6
                and {"Pb_A", "Pb_B"} <= set(r2[0][0])):
            lfails.append(f"loopback: a party of 2 + 4 solos joining its vote through Quick Match ({r2})")
        bd, rd = loopback("Rk", 2, 4, 1, 0.5, ranked=True)
        if not ("every bot rode 1 rated match(es)" in bd and len(rd) == 1 and rd[0][1] == "race"
                and len(rd[0][0]) == 4 and rd[0][2] == [("Rk_A", "Rk_B")] and rd[0][3] == ranked_queue.RANKED_DUO_MIN
                and "a duo)" in bd):
            lfails.append(f"loopback: a ranked duo + a 3rd (never starts) + a 4th (starts it) ({rd})")
        if lfails:
            print((b3 + b2 + bd)[-4000:], file=real)
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        lfails.append(f"loopback: {type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        (core.ARGS.exe, core.ARGS.runs, core.ARGS.ranked_level, core.ARGS.ai_fill, core.ARGS.vote, core.ARGS.social,
         core.ARGS.state, core.ARGS.alpha,
         core.ARGS.builds, core.ARGS.data, core.ARGS.rate, races.MATCH_FOUND_S, races.Race.launch, records.RECORDS,
         ranked_rating.RM, keys2, core.ARGS.test_trackvote,
         core.ARGS.track_vote) = saved2
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keys2)
        shutil.rmtree(tmp2, ignore_errors=True)
    fails.extend(lfails)

    # 12. no account id in any party, invite or social reply (every value scanned, numbers and strings, keys too)
    ids = {a.id for a in accs} | {BASE + i for i in range(1000)}
    sids = sorted(str(i) for i in ids)

    def scan(x, at="$"):
        if isinstance(x, bool) or x is None:
            return []
        if isinstance(x, (int, float)):
            return [at] if int(x) in ids else []
        if isinstance(x, str):
            return [at] if any(s in x for s in sids) else []
        if isinstance(x, dict):
            return [h for k, v in x.items() for h in scan(k, at + ".<key>") + scan(v, f"{at}.{k}")]
        if isinstance(x, list):
            return [h for i, v in enumerate(x) for h in scan(v, f"{at}[{i}]")]
        return []
    hits = [h for r in replies for h in scan(r)]
    check("the scan finds an id where one is (its own check)", scan({"a": [{"b": f"x{BASE}y"}, BASE + 1]}) ==
          ["$.a[0].b", "$.a[1]"])
    check(f"no account id in any party or social reply ({len(replies)} replies; {hits[:5]})", not hits
          and len(replies) > 200)
    for f in fails:
        print("party self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"party self-test: {'OK' if not fails else 'FAILED'} (invites, joins, the removed list, Quick Match entries, "
          f"Race Again, the lobby table, time-outs, boot, busy, ranked duos, the rename revert; the sequence test: "
          f"{len(sizes)} seeds x 2500 steps with the invariant checker; {len(replies)} replies scanned for account "
          "ids; on loopback through hub_bots.py --social --lead-party)")
    return 1 if fails else 0
