"""Friends, blocks, presence and the social file."""
import http.server
import json
import os
import queue
import re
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
    accounts, admin, api, core, courses, fixture, http_server, internal_api, matchmaking, races, ranked_queue,
    ranked_rating, records, signin, social)


def social_self_test():  # noqa: C901
    """Round S1 (SOCIAL.md v2 section 9's S1 row): friends, blocks and presence, made-up riders only, on temporary
    files. Each request path (crossing requests accept; a decline leaves the sender's Sent unchanged and keeps a
    re-send undelivered for 30 days; cancel; a re-send within 24 h raises no toast; expiry); the receiver's prefs'
    one refusal (identical bodies), "Unblock X first.", every limit and 429, remove; a block (friendship gone, the
    blocked side's request kept undelivered, no presence, joinable per viewer, the lobby refusal both ways with the
    removal's and Code only's identical body, and the two still matched together in Quick Match and in ranked: Q-S2);
    the prefs (friends of friends, no one; Appear offline answered as offline, out of online.riders and the early
    start count, as it is to its lobby); each presence state; coalescing; nothing to a racer and one snapshot after
    race.results; a fresh stream; a rename shown and its old name held; a deleted account gone, a banned one hidden and
    back; Recent riders on a made-up results.db; the export and deletion; the social file (round trip, a failed save
    retried, orphans dropped, an unknown version left alone, a pre-0.9.0 state file untouched); --social off,
    features, instance; R2's counts with in_race; and no account id in any social reply (a scan of every value)."""
    import io
    import socket as so
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
             core.ARGS.lobby_max, core.ARGS.crash_dir,
             core.ARGS.ai_fill, core.ARGS.member_timeout, records.RECORDS, ranked_rating.RM)
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.social, core.ARGS.crash_dir = None, "", "", False, "on", ""
    core.ARGS.rate, core.ARGS.lobby_max, core.ARGS.ai_fill = (1000.0, 1000.0), 6, 60.0
    records.RECORDS, ranked_rating.RM = None, ranked_rating.RankedMem()
    ranked_rating.RM.gate = 1
    tmp = tempfile.mkdtemp(prefix="ssx3_social_test_")
    out, real, real_time, real_mono = io.StringIO(), sys.stdout, time.time, time.monotonic
    wall, mono = [float(fixture.FIXTURE_T0)], [5000.0]
    fails, replies = [], []
    real_start, real_ranked_start = races.start_race, ranked_queue.ranked_start
    BASE = 987654301                            # distinctive account ids: the scan finds any that leaks

    def check(what, cond):
        if not cond:
            fails.append(what)

    def mk(name, i):
        a = accounts.Account(BASE + i, name, "email")
        a.name_set, a.created = True, wall[0]
        core.S.accounts[a.id] = a
        return a

    def online(*xs):
        for a in xs:
            a.events = queue.Queue()

    def call(acc, method, path, body=None, scan=None):
        """A /v1 call through route(); the social calls' replies are kept for the id scan (a lobby's or a search's
        rows carry account ids by design: SOCIAL.md 7.2's note, section 11)."""
        try:
            with core.LOCK:
                obj = api.route(method, path, acc, dict(body or {}))
            st = 200
        except core.Fail as f:
            st, obj = f.status, dict(f.extra, error=f.word, message=f.message)
        if scan or (scan is None and path.startswith(("/v1/friends", "/v1/blocks", "/v1/me/social"))):
            replies.append({k: v for k, v in obj.items() if k != "lobby"})
        return st, obj

    def drain(acc):
        got = []
        while acc.events is not None and not acc.events.empty():
            kind, data = acc.events.get()
            got.append((kind, data))
            if kind == "friends.updated":
                replies.append(data)
        return got

    def updates(acc):
        return [d["social"] for k, d in drain(acc) if k == "friends.updated"]

    def snap(acc):
        return call(acc, "GET", "/v1/friends")[1].get("social", {})

    def sweep():
        with core.LOCK:
            return social.social_sweep()

    def names(rows):
        return [x["name"] for x in rows]

    def req(a, name):
        return call(a, "POST", "/v1/friends/requests", {"name": name})

    def friend(a, b):
        with core.LOCK:
            social.friends_make(a, b)

    def pres(v, name):
        return next((f["presence"] for f in snap(v).get("friends", []) if f["name"] == name), None)

    accs = [mk(f"Soc{c}", i) for i, c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ")]
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, Ss, T, U, V, W, X, Y, Z = accs
    fill = [mk(f"Fill{i:03d}", 100 + i) for i in range(130)]
    online(*accs)
    sys.stdout = out
    time.time, time.monotonic = (lambda: wall[0]), (lambda: mono[0])
    try:
        # 1. requests: send (case-blind), the receiver's push, Already sent., accept
        st, r = req(A, "sOcB")
        check(f"a request ({st})", st == 200 and r.get("result") == "sent"
              and names(r["social"]["requests_out"]) == ["SocB"])
        sb = snap(B)
        check("the receiver sees it (no toast flag)", names(sb["requests_in"]) == ["SocA"]
              and sb["requests_in"][0]["quiet"] is False and sb["requests_in"][0]["level"] == 1)
        drain(B)
        core.S.social_hash.pop(B.id, None)
        sweep()
        check("the receiver's friends.updated", [names(x["requests_in"]) for x in updates(B)] == [["SocA"]])
        check("Already sent.", req(A, "SocB") == (409, {"error": "not_allowed", "message": "Already sent."}))
        st, r = call(B, "POST", "/v1/friends/requests/SocA/accept")
        check(f"accept ({st})", st == 200 and r.get("result") == "accepted" and names(r["social"]["friends"]) ==
              ["SocA"] and not r["social"]["requests_in"])
        sa = snap(A)
        check("the sender's side: friends, nothing pending", names(sa["friends"]) == ["SocB"] and not
              sa["requests_out"] and sa["friends"][0]["since"] == records.iso(wall[0]))
        check("You're already friends.", req(A, "SocB")[1].get("message") == "You're already friends.")
        check("That's you. / No such rider.", req(A, "SocA")[1].get("message") == "That's you."
              and req(A, "Nobody9") == (404, {"error": "not_found", "message": "No such rider."}))
        # crossing requests: an accept
        req(C, "SocD")
        st, r = req(D, "SocC")
        check(f"crossing requests accept ({st})", st == 200 and r.get("result") == "accepted"
              and social.is_friend(C.id, D.id) and not core.S.requests)
        # a decline: the sender's Sent unchanged; a re-send kept undelivered for 30 days, answered alike
        req(E, "SocF")
        before = snap(E)
        st, r = call(F, "POST", "/v1/friends/requests/SocE/decline")
        check(f"decline ({st})", st == 200 and not r["social"]["requests_in"])
        check("a decline leaves the sender's Sent unchanged", snap(E) == before)
        check("a repeat after a decline: Already sent.", req(E, "SocF")[1].get("message") == "Already sent.")
        check("a declined request can't be accepted after", call(F, "POST", "/v1/friends/requests/SocE/accept")[0]
              == 404)
        ex_f = internal_api.export_json(F)["export"]["social"]
        ex_e = internal_api.export_json(E)["export"]["social"]
        check("export: the decliner's declines, never the sender's",
              [d["name"] for d in ex_f["declines"]] == ["SocE"] and not ex_f["requests_in"]
              and not ex_e["declines"] and names(ex_e["requests_out"]) == ["SocF"])
        st, r = call(E, "DELETE", "/v1/friends/requests/SocF")
        check(f"cancel an undelivered request ({st})", st == 200 and not r["social"]["requests_out"])
        st, r = req(E, "SocF")
        check("a re-send in the decline's 30 days: answered as sent", st == 200 and r.get("result") == "sent"
              and names(r["social"]["requests_out"]) == ["SocF"])
        check("... and never delivered", not snap(F)["requests_in"])
        # cancel; a re-send within 24 h: delivered, no toast; after 24 h a toast again
        req(A, "SocC")
        check("C sees A's request", names(snap(C)["requests_in"]) == ["SocA"])
        call(A, "DELETE", "/v1/friends/requests/SocC")
        check("cancel: gone from both", not snap(C)["requests_in"] and not snap(A)["requests_out"])
        mono[0] += 3600
        req(A, "SocC")
        check("a re-send within 24 h of a cancel: delivered, quiet (no toast)",
              [(x["name"], x["quiet"]) for x in snap(C)["requests_in"]] == [("SocA", True)])
        call(A, "DELETE", "/v1/friends/requests/SocC")
        mono[0] += social.SOCIAL_QUIET_S + 1
        req(A, "SocC")
        check("a re-send after 24 h: a toast again", [x["quiet"] for x in snap(C)["requests_in"]] == [False])
        check("No such request.", call(C, "POST", "/v1/friends/requests/SocZ/accept")[1].get("message")
              == "No such request." and call(A, "DELETE", "/v1/friends/requests/SocZ")[0] == 404)
        # expiry (30 days, the wall clock): the requests and the decline go; then a request is delivered
        wall[0] += social.SOCIAL_REQUEST_S + 10
        check("an expired request: gone from both at once", not snap(C)["requests_in"] and not snap(A)["requests_out"])
        with core.LOCK:
            social.social_expire(wall[0])
        check("expiry drops the requests and the decline", (A.id, C.id) not in core.S.requests
              and (E.id, F.id) not in core.S.requests and (F.id, E.id) not in core.S.declines)
        req(E, "SocF")
        check("after the decline's 30 days: delivered", names(snap(F)["requests_in"]) == ["SocE"])
        call(E, "DELETE", "/v1/friends/requests/SocF")

        # 2. the receiver's prefs: one refusal, identical bodies; friends of friends with a mutual friend
        check("prefs: a bad value 400", call(G, "PUT", "/v1/me/social", {"requests": "some"})[0] == 400
              and call(G, "PUT", "/v1/me/social", {"junk": True})[0] == 400
              and call(G, "PUT", "/v1/me/social", {"appear_offline": 1})[0] == 400)
        call(G, "PUT", "/v1/me/social", {"requests": "nobody"})
        r1 = req(H, "SocG")
        call(G, "PUT", "/v1/me/social", {"requests": "friends_of_friends"})
        r2 = req(H, "SocG")
        call(G, "PUT", "/v1/me/social", {"requests": "anyone"})
        for x in fill[:50]:
            req(x, "SocG")
        r3 = req(H, "SocG")
        check(f"the receiver's prefs and their 50 waiting: one refusal, the same body ({r1}, {r2}, {r3})",
              r1 == r2 == r3 and r1[0] == 409 and r1[1]["message"] == social.SOCIAL_REFUSED)
        for x in fill[:50]:
            call(x, "DELETE", "/v1/friends/requests/SocG")
        call(G, "PUT", "/v1/me/social", {"requests": "friends_of_friends"})
        friend(G, I)
        friend(H, I)
        st, r = req(H, "SocG")
        check(f"friends of friends with a friend in common: delivered ({st})", st == 200
              and names(snap(G)["requests_in"]) == ["SocH"])
        call(H, "DELETE", "/v1/friends/requests/SocG")
        call(G, "PUT", "/v1/me/social", {"requests": "anyone"})
        # 3. Unblock X first.
        call(A, "POST", "/v1/blocks", {"name": "SocH"})
        check("Unblock SocH first.", req(A, "SocH") == (409, {"error": "not_allowed",
                                                              "message": "Unblock SocH first."}))
        call(A, "DELETE", "/v1/blocks/SocH")
        check("unblock twice: 404", call(A, "DELETE", "/v1/blocks/SocH")[0] == 404)

        # 4. the limits: 10 pending, 20 a day (429), 100 friends (send, accept, crossing), 100 blocks
        core.S.social_day.pop(J.id, None)
        for x in fill[:10]:
            req(J, x.name)
        check("10 pending", req(J, fill[10].name) == (409, {"error": "not_allowed", "message":
                                                            "You have 10 requests waiting. Cancel one first."}))
        for x in fill[:10]:
            call(J, "DELETE", f"/v1/friends/requests/{x.name}")
        for x in fill[10:20]:
            req(J, x.name)
        call(J, "DELETE", f"/v1/friends/requests/{fill[10].name}")
        check("20 a day: 429", req(J, fill[30].name) == (429, {"error": "rate_limited",
                                                               "message": "Try again tomorrow."}))
        wall[0] += 86400
        check("the next day: sent again", req(J, fill[30].name)[0] == 200)
        for x in fill[10:31]:
            call(J, "DELETE", f"/v1/friends/requests/{x.name}", scan=False)
        req(fill[120], "SocK")
        req(K, fill[121].name)
        for x in fill[:100]:
            friend(K, x)
        words = {"error": "not_allowed", "message": "You have 100 friends. Remove one first."}
        check("100 friends: send, accept, crossing", req(K, fill[110].name) == (409, words)
              and call(K, "POST", f"/v1/friends/requests/{fill[120].name}/accept") == (409, words))
        for x in fill[:100]:
            with core.LOCK:
                social.friends_end(K.id, x.id)
        core.S.requests.clear()
        for x in fill[:100]:
            call(L, "POST", "/v1/blocks", {"name": x.name}, scan=False)
        check("100 blocks", call(L, "POST", "/v1/blocks", {"name": fill[100].name}) ==
              (409, {"error": "not_allowed", "message": "You have 100 blocks."}))
        for x in fill[:100]:
            call(L, "DELETE", f"/v1/blocks/{x.name}", scan=False)
        # 5. remove a friend: gone from both, silently
        st, r = call(A, "DELETE", "/v1/friends/SocB")
        check(f"remove ({st})", st == 200 and not r["social"]["friends"] and not snap(B)["friends"]
              and call(A, "DELETE", "/v1/friends/SocB")[0] == 404)

        # 6. a block: K blocks L (friends): the friendship ends; L's request after it kept undelivered
        friend(K, L)
        req(K, "SocQ")
        st, r = call(K, "POST", "/v1/blocks", {"name": "SocL"})
        check(f"block ({st})", st == 200 and names(r["social"]["blocked"]) == ["SocL"] and not
              social.is_friend(K.id, L.id) and not social.is_friend(L.id, K.id))
        check("a block: no presence either way", "SocK" not in names(snap(L)["friends"])
              and "SocL" not in names(snap(K)["friends"]))
        st, r = req(L, "SocK")
        check("the blocked rider's request: sent, never delivered", st == 200 and names(r["social"]["requests_out"])
              == ["SocK"] and not snap(K)["requests_in"])
        req(N, "SocO")
        call(O, "POST", "/v1/blocks", {"name": "SocN"})
        check("a request before the block: still in the sender's Sent, gone from the blocker's Requests",
              names(snap(N)["requests_out"]) == ["SocO"] and not snap(O)["requests_in"])
        call(K, "POST", "/v1/blocks", {"name": "SocQ"})
        check("the blocker's own request goes", "SocQ" not in names(snap(K)["requests_out"]))
        call(K, "DELETE", "/v1/blocks/SocQ")
        call(O, "DELETE", "/v1/blocks/SocN")
        check("unblock: undelivered stays undelivered", not snap(O)["requests_in"]
              and names(snap(N)["requests_out"]) == ["SocO"])
        call(N, "DELETE", "/v1/friends/requests/SocO")
        # joinable per viewer: M hosts (friends can join), K in it; L (blocked by K) reads "Not open to join"
        for x in (K, L, N, O):
            friend(M, x)
        st, lbj = call(M, "POST", "/v1/lobbies", {})
        code, lid = lbj["lobby"]["code"], lbj["lobby"]["id"]
        check("a new lobby: friends can join (Q-S3)", lbj["lobby"]["settings"]["visibility"] == 1)
        call(K, "POST", f"/v1/lobbies/{code}/join")
        pl, pn = pres(L, "SocM"), pres(N, "SocM")
        check(f"joinable per viewer: blocked {pl}, not {pn}", pl["joinable"] is False
              and pl["why"] == social.SOCIAL_NOT_OPEN
              and pn["joinable"] is True and pn["why"] == "" and pn["state"] == "lobby" and pn["riders"] == 2)
        refused = [call(L, "POST", f"/v1/lobbies/{code}/join")]
        st, lbl = call(L, "POST", "/v1/lobbies", {})
        refused.append(call(K, "POST", f"/v1/lobbies/{lbl['lobby']['code']}/join"))     # the other way
        call(L, "POST", f"/v1/lobbies/{lbl['lobby']['id']}/leave")
        call(N, "POST", "/v1/friends/SocM/join")
        check("a join from Friends", N.lobby is core.S.lobbies.get(code))
        call(M, "POST", f"/v1/lobbies/{lid}/kick", {"member": N.id})
        refused.append(call(N, "POST", f"/v1/lobbies/{code}/join"))                    # a removal
        check("a removed rider reads Not open to join", pres(N, "SocM")["why"] == social.SOCIAL_NOT_OPEN)
        call(M, "POST", f"/v1/lobbies/{lid}/settings", {"visibility": 0})
        check("Code only: Not open to join", pres(O, "SocM")["why"] == social.SOCIAL_NOT_OPEN)
        refused.append(call(O, "POST", "/v1/friends/SocM/join"))                       # Code only from Friends
        check(f"the lobby refusals: a block both ways, a removal, Code only: one body ({refused})",
              all(x == (409, {"error": "not_allowed", "message": social.SOCIAL_CANT_JOIN}) for x in refused))
        check("Code only: a code still works", call(O, "POST", f"/v1/lobbies/{code}/join")[0] == 200)
        call(O, "POST", f"/v1/lobbies/{lid}/leave")
        call(M, "POST", f"/v1/lobbies/{lid}/settings", {"visibility": 1})
        call(K, "POST", f"/v1/lobbies/{code}/join")     # (its refused join above took it out: round HL's rule)
        friend(P, K)
        check("its host isn't your friend: Not open to join", pres(P, "SocK")["why"] == social.SOCIAL_NOT_OPEN
              and pres(N, "SocK") is None)
        # matchmaking ignores blocks (Q-S2): Quick Match and ranked put K and L in one race
        made = []
        races.start_race = lambda humans, *a, **k: made.append(list(humans))
        ranked_queue.ranked_start = lambda group, *a, **k: made.append(list(group))
        call(K, "POST", f"/v1/lobbies/{lid}/leave")
        call(K, "POST", "/v1/queue", {"mode": 0})
        call(L, "POST", "/v1/queue", {"mode": 0})
        mono[0] += core.ARGS.ai_fill + 1
        with core.LOCK:
            matchmaking.queue_step()
        check(f"Quick Match: the blocked pair in one race ({made})", any({K, L} <= set(g) for g in made))
        made.clear()
        for x in (K, L, Q, R, T, U):
            x.queue_key, x.ticket, x.ranked_mate = ("ranked", "", "race"), core.S.next_ticket, None
            core.S.next_ticket += 1
            core.S.queue.append((x, mono[0]))
        with core.LOCK:
            matchmaking.queue_step()
        check(f"ranked: the blocked pair in one match ({made})", any({K, L} <= set(g) for g in made))
        for x in accs:
            x.ticket, x.race = None, None
        core.S.queue.clear()
        races.start_race, ranked_queue.ranked_start = real_start, real_ranked_start

        # 7. Appear offline: answered exactly as offline; out of the counts; as it is to its lobby
        for x in (X, Y, W):
            friend(V, x)
        call(X, "PUT", "/v1/me/social", {"appear_offline": True})
        call(X, "POST", "/v1/lobbies", {})
        Y.events = None
        call(W, "POST", f"/v1/lobbies/{X.lobby.code}/join")
        px, py = pres(V, "SocX"), pres(V, "SocY")
        check(f"Appear offline reads offline ({px}, {py})", px == py == {"state": "offline"})
        jx, jy = call(V, "POST", "/v1/friends/SocX/join"), call(V, "POST", "/v1/friends/SocY/join")
        check(f"Appear offline: a join answers as offline ({jx}, {jy})", jx == jy and jx[0] == 409)
        friend(W, X)
        check("Appear offline: its lobby's members see it as it is", pres(W, "SocX")["state"] == "lobby")
        with core.LOCK:
            on = api.status_json()["online"]["riders"]
            core.ARGS.alpha = True
            on_alpha = api.status_json()["online"]["riders"]
            core.ARGS.alpha = False
        check(f"out of online.riders ({on}, {on_alpha})", on == len(core.S.accounts) - 1
              and on_alpha == sum(a.events is not None for a in core.S.accounts.values()) - 1)
        call(X, "POST", f"/v1/lobbies/{X.lobby.id}/leave")
        call(W, "POST", f"/v1/lobbies/{W.lobby.id}/leave")
        with core.LOCK:
            idle1 = ranked_queue.ranked_queue_ctx("race")[2]
            call(X, "PUT", "/v1/me/social", {"appear_offline": False})
            idle2 = ranked_queue.ranked_queue_ctx("race")[2]
        check(f"out of R2's early start count ({idle1}, {idle2})", idle2 == idle1 + 1)
        Y.events = queue.Queue()

        # 8. each presence state, as V sees it
        for x in (Q, R, T, U, Ss, Z):
            friend(V, x)
        call(Q, "POST", "/v1/queue", {"mode": 0})
        R.queue_key, R.ticket = ("ranked", "", "race"), 99
        st, lbt = call(T, "POST", "/v1/lobbies", {})
        tl = core.S.lobbies[lbt["lobby"]["code"]]
        tl.state = "starting"
        race = types.SimpleNamespace(id=7, state="racing", event="race", rules={"format": ""}, ranked="race",
                                     track={"title": "Metro-City"}, humans=[U, Ss], ai=4, vote_open=False, lobby=None)
        U.race = race
        Ss.race, Ss.events = race, queue.Queue()        # a member who left the race: in the hub, Rejoin
        Z.race = types.SimpleNamespace(id=8, state="racing", event="freeride", rules={"format": ""}, ranked="",
                                       track={"title": "Peak 1"}, humans=[Z], ai=0, vote_open=False, lobby=tl)
        p = {n: pres(V, n) for n in ("SocQ", "SocR", "SocT", "SocU", "SocS", "SocZ", "SocW", "SocY")}
        check(f"presence: hub {p['SocW']}", p["SocW"]["state"] == "hub" and not p["SocW"]["joinable"])
        check(f"presence: searching Quick Match {p['SocQ']}", p["SocQ"]["state"] == "searching"
              and p["SocQ"]["event"] == "race")
        check(f"presence: a ranked search reads just Searching {p['SocR']}", p["SocR"]["state"] == "searching"
              and p["SocR"]["event"] == "" and p["SocR"]["ranked"] is False)
        check(f"presence: a lobby starting {p['SocT']}", p["SocT"]["state"] == "lobby" and not p["SocT"]["joinable"]
              and p["SocT"]["why"] == "Their event is under way.")
        check(f"presence: racing, ranked {p['SocU']}", p["SocU"] == {
            "state": "racing", "event": "race", "format": "", "course": "Metro-City", "riders": 2, "of": 6,
            "ranked": True, "party": 0, "joinable": False, "why": "Their event is under way."})
        check(f"presence: a member who quit the race reads Racing {p['SocS']}", p["SocS"]["state"] == "racing")
        check(f"presence: Free Ride {p['SocZ']}", p["SocZ"]["state"] == "racing" and p["SocZ"]["event"] == "freeride")
        check(f"presence: back online, in the hub {p['SocY']}", p["SocY"]["state"] == "hub")
        tl.state = "open"
        Z.race = types.SimpleNamespace(id=8, state="done", event="race", rules={}, ranked="", track={}, humans=[Z],
                                       ai=0, vote_open=False, lobby=tl)
        check("a race over (no vote open): not Racing", pres(V, "SocZ")["state"] == "hub")
        U.race = types.SimpleNamespace(id=9, state="done", event="race", rules={"format": ""}, ranked="",
                                       track={"title": "Snow Jam"}, humans=[U], ai=5, vote_open=True, lobby=None)
        check("Quick Match's results and vote: Racing", pres(V, "SocU")["state"] == "racing")
        core.ARGS.lobby_max = 1
        check("a full lobby", pres(V, "SocT")["why"] == "Their lobby is full.")
        core.ARGS.lobby_max = 6
        check("an open lobby: joinable", pres(V, "SocT")["joinable"] is True)
        check("in_race: a lobby's race over is none; racing and a vote are", not social.in_race(Z) and social.in_race(U)
              and social.in_race(Ss))
        with core.LOCK:
            idle_a = ranked_queue.ranked_queue_ctx("race")[2]
            Z.race = None
            idle_b = ranked_queue.ranked_queue_ctx("race")[2]
        check(f"R2's early start count with in_race: a lobby's race over doesn't hide a rider ({idle_a}, {idle_b})",
              idle_a == idle_b)
        for x in (Q, R, U, Ss):
            x.race, x.ticket = None, None
        core.S.queue.clear()
        call(T, "POST", f"/v1/lobbies/{tl.id}/leave")

        # 9. coalescing: one push a second at most, none when unchanged, none from an invite's countdown
        for x in accs:
            drain(x)
        sweep()
        for x in accs:
            drain(x)
        check("nothing changed: no push", sweep() == 0)
        call(Q, "PUT", "/v1/me/social", {"requests": "nobody"})
        call(Q, "POST", "/v1/queue", {"mode": 0})
        call(Q, "DELETE", "/v1/queue")
        call(Q, "POST", "/v1/queue", {"mode": 0})
        sweep()
        check("several changes in a second: one push to a friend", len(updates(V)) == 1)
        check("... and none again", sweep() == 0)
        s1 = {"friends": [], "invites": [{"id": "K7M2QAXB", "kind": "party", "expires_in_ms": 52000}]}
        check("an invite's countdown is out of the hash", social.social_hash(s1) == social.social_hash(
            dict(s1, invites=[{"id": "K7M2QAXB", "kind": "party", "expires_in_ms": 51000}])))
        call(Q, "DELETE", "/v1/queue")
        # 10. nothing to a racer; one snapshot after race.results (a lobby race's real finish)
        st, lbr = call(R, "POST", "/v1/lobbies", {})
        rl = core.S.lobbies[lbr["lobby"]["code"]]
        friend(R, Q)
        sweep()
        drain(R)
        rr = races.Race([R], dict(courses.POOL[0]), rl)
        rr.dir = os.path.join(tmp, "race")
        os.makedirs(rr.dir, exist_ok=True)
        rr.log_path = os.path.join(rr.dir, "server.log")
        with open(rr.log_path, "w") as f:
            f.write("[race] race 1 standings (rider: place, final score): 0: place 1, score 7100\n"
                    "[race] race 1 characters (rider: character): 0: 4\n")
        R.race, rl.race, rl.state, rr.state = rr, rr, "starting", "racing"
        call(Q, "PUT", "/v1/me/social", {"requests": "anyone"})
        call(Q, "PUT", "/v1/me/social", {"appear_offline": True})
        sweep()
        check("nothing social to a racer", not updates(R) and R.id in core.S.social_held)
        with core.LOCK:
            rr.finish()
        kinds = [k for k, _ in drain(R)]
        check(f"one snapshot right after race.results ({kinds})", "race.results" in kinds
              and kinds.count("friends.updated") == 1 and kinds.index("friends.updated") > kinds.index("race.results"))
        check("... and none at the next sweep", (sweep(), updates(R))[1] == [])
        call(Q, "PUT", "/v1/me/social", {"appear_offline": False})
        call(R, "POST", f"/v1/lobbies/{rl.id}/leave")
        # 11. a fresh stream: its hash forgotten, a snapshot at the next sweep
        sweep()
        drain(V)
        with core.LOCK:
            social.social_stream_open(V)
        sweep()
        check("a fresh stream resets the hash: a snapshot", len(updates(V)) == 1)

        # 12. a rename shown; the old name held 30 days (404; taken by nobody else; its owner takes it back)
        friend(A, B)
        sweep()
        drain(B)
        with core.LOCK:
            accounts.name_take(A, "SocA2")
        sweep()
        check("a rename shows at once", [names(x["friends"]) for x in updates(B)][-1:] == [["SocA2"]])
        check("the old name: No such rider.", req(C, "SocA") == (404, {"error": "not_found",
                                                                       "message": "No such rider."}))
        with core.LOCK:
            bad = accounts.name_verdict("SocA", C, renaming=True)
            mine = accounts.name_verdict("SocA", A, renaming=True, force=True)
        check("held: nobody else takes it; its owner may", bad is not None and bad.word == "name_taken"
              and mine is None and call(C, "GET", "/v1/names/SocA", scan=False)[0] == 409)
        with core.LOCK:
            accounts.name_take(A, "SocA", cooldown=False)
        check("its owner took it back: SocA2 held now", "soca" not in core.S.names_held
              and "soca2" in core.S.names_held)
        wall[0] += accounts.NAME_HOLD_S + 1
        with core.LOCK:
            free = accounts.name_verdict("SocA2", C, renaming=True)
        check("after 30 days the name is free", free is None)

        # 13. a banned rider hidden and back; a deleted one gone
        friend(E, F)
        req(E, "SocG")
        with core.LOCK:
            accounts.account_ban(E, "a test")
        check("banned: hidden, its requests dropped", "SocE" not in names(snap(F)["friends"])
              and not [k for k in core.S.requests if E.id in k] and req(F, "SocE")[0] == 404)
        with core.LOCK:
            accounts.account_unban(E)
        check("unbanned: back as it was", "SocE" in names(snap(F)["friends"]))
        friend(D, G)
        req(D, "SocH")
        call(D, "POST", "/v1/blocks", {"name": "SocI"})
        with core.LOCK:
            accounts.account_delete(D)
        check("deleted: gone from every list and row", "SocD" not in names(snap(C)["friends"])
              and not any(D.id in k for book in (core.S.requests, core.S.declines, core.S.blocks) for k in book)
              and not any(D.id == a or D.id in m for a, m in core.S.friends.items()))

        # 14. the social file: round trip, a failed save retried, orphans dropped, an unknown version, the state file
        friend(F, G)
        call(F, "PUT", "/v1/me/social", {"requests": "friends_of_friends"})
        req(H, "SocJ")
        call(J, "POST", "/v1/friends/requests/SocH/decline")
        core.ARGS.state = os.path.join(tmp, "missing", "hub_state.json")
        st, _ = call(J, "POST", "/v1/blocks", {"name": "SocK"})
        check(f"a failed save: still 200, retried ({st})", st == 200 and core.S.social_save_due
              and "kept in memory" in out.getvalue())
        os.makedirs(os.path.dirname(core.ARGS.state))
        sweep()
        check("the retry saved it", not core.S.social_save_due and os.path.isfile(social.social_path())
              and social.social_path().endswith("hub_state.social.json"))
        check("the social file is 0600", os.stat(social.social_path()).st_mode & 0o777 == 0o600)
        with core.LOCK:
            accounts.name_take(fill[2], "Fill002x")  # (a live hold for the state file's round trip)
            social.social_expire(wall[0])
            accounts.save_state()
        data, held = social.social_data(), dict(core.S.names_held)
        state_bytes = open(core.ARGS.state, "rb").read()
        old_s = core.S
        core.S = core.State()
        with core.LOCK:
            accounts.load_state()
            social.load_social()
        check("the social file round-trips", social.social_data() == data and core.S.names_held == held
              and json.loads(state_bytes)["version"] == 2)
        friend(core.S.accounts[K.id], core.S.accounts[M.id])
        with core.LOCK:
            social.save_social()
        check("social changes leave the state file untouched", open(core.ARGS.state, "rb").read() == state_bytes)
        core.S = old_s
        with open(social.social_path()) as f:
            raw = json.load(f)
        raw["friends"].append([BASE, BASE + 999, 1.0])
        raw["blocks"].append([BASE + 998, BASE, 1.0])
        with open(social.social_path(), "w") as f:
            json.dump(raw, f)
        core.S = core.State()
        with core.LOCK:
            accounts.load_state()
            social.load_social()
        check("rows naming a missing account dropped at load", "2 rows naming a missing account dropped"
              in out.getvalue() and BASE + 999 not in core.S.friends.get(BASE, {}))
        with open(social.social_path(), "w") as f:
            json.dump(dict(raw, version=2), f)
        before_bytes = open(social.social_path(), "rb").read()
        core.S = core.State()
        with core.LOCK:
            accounts.load_state()
            social.load_social()
            social.friends_make(core.S.accounts[K.id], core.S.accounts[L.id])
            social.save_social()
        check("an unknown version: not loaded, never saved over", core.S.social_ro and not core.S.blocks
              and open(social.social_path(), "rb").read() == before_bytes)
        old_state = {"version": 2, "next_id": 1001, "accounts": [{"id": BASE + 500, "name": "OldOne", "name_set": True,
                     "name_changed": 0.0, "provider": "discord", "riders": [4, 0, 8, 5, 9, 6]}],
                     "identities": [], "families": []}
        core.ARGS.state = os.path.join(tmp, "old", "hub_state.json")
        os.makedirs(os.path.dirname(core.ARGS.state))
        with open(core.ARGS.state, "w") as f:
            json.dump(old_state, f)
        old_bytes = open(core.ARGS.state, "rb").read()
        core.S = core.State()
        with core.LOCK:
            accounts.load_state()
            social.load_social()
            acc_old = core.S.accounts.get(BASE + 500)
            acc_old.events = queue.Queue()
        check("a pre-0.9.0 state file loads", acc_old is not None and not core.S.names_held and not core.S.friends)
        call(acc_old, "PUT", "/v1/me/social", {"appear_offline": True})
        check("a pre-0.9.0 state file untouched; the social file beside it", open(core.ARGS.state, "rb").read() ==
              old_bytes and os.path.isfile(social.social_path()))
        core.S = old_s
        core.ARGS.state = None

        # 15. --social off; features and instance
        with core.LOCK:
            st_on = api.status_json()
        core.ARGS.social = "off"
        with core.LOCK:
            st_off = api.status_json()
        check("features and instance", st_on["features"] == ["social", "spectate"]     # (round SV2: spectate)
              and st_off["features"] == ["spectate"]
              and re.fullmatch(r"[0-9a-f]{16}", st_on["instance"]) and st_on["instance"] == st_off["instance"])
        check("--social off: 503 social_off, no push", call(A, "GET", "/v1/friends")[0] == 503
              and call(A, "POST", "/v1/blocks", {"name": "SocB"})[1].get("error") == "social_off" and sweep() == 0)
        core.ARGS.social = "on"
        call(B, "POST", "/v1/blocks", {"name": "SocC"})
        replies.append(st_on)

        # 16. the admin's counts (never who) and clear-requests
        req(fill[1], "SocA")
        req(fill[1], "SocB")
        with core.LOCK:
            line = admin.adm_social(["SocB"], "SocB")
            cleared = admin.adm_social(["clear-requests", fill[1].name], f"clear-requests {fill[1].name}")
        check(f"admin social: counts only ({line})", "friends 1" in line and "requests in 1" in line
              and "blocks made 1" in line and "SocA" not in line and "SocC" not in line)
        check(f"admin social clear-requests ({cleared})", cleared.startswith("social: 2 outgoing")
              and not [k for k in core.S.requests if k[0] == fill[1].id])
    finally:
        time.time, time.monotonic = real_time, real_mono
        races.start_race, ranked_queue.ranked_start = real_start, real_ranked_start

    # 17. over HTTP (the real clocks): Recent riders (a pre-route dispatch), friends.updated on a stream, the rate limit
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
    httpd.daemon_threads = True
    port = httpd.server_address[1]
    threading.Thread(target=httpd.serve_forever, daemon=True).start()

    def http_call(method, path, token, body=None):
        h = {"Content-Type": "application/json", "Authorization": "Bearer " + token}
        rq = urllib.request.Request(f"http://127.0.0.1:{port}{path}", method=method, headers=h,
                                    data=json.dumps(body).encode() if body is not None else None)
        try:
            with urllib.request.urlopen(rq, timeout=5) as r:
                return r.status, json.loads(r.read() or b"{}")
        except urllib.error.HTTPError as e:
            return e.code, json.loads(e.read() or b"{}")
    try:
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        now = time.time()
        gone, banned = BASE + 90, fill[5]
        with core.LOCK:
            accounts.account_ban(banned, "a test")
            for x in (A, B, C, G, H):
                x.events = None
        with records.RECORDS.mu, records.RECORDS.tx():
            for key, ago, outcome, rows in (("r1", 2, "finished", [A, gone, banned, B]), ("r2", 1, "finished", [A, C]),
                                            ("r3", 40, "finished", [A, E]), ("r4", 0.5, "failed", [A, F])):
                records.RECORDS.db.execute(
                    "INSERT INTO races (run_key, started_at, outcome, pack, location, title) VALUES "
                    "(?, ?, ?, -1, 1, 'Metro-City')", (key, now - ago * 86400, outcome))
                for slot, x in enumerate(rows):
                    records.RECORDS.db.execute(
                        "INSERT INTO race_riders (run_key, slot, account_id, name_at_time) VALUES "
                        "(?, ?, ?, 'x')", (key, slot, x if isinstance(x, int) else x.id))
        with core.LOCK:
            call(A, "POST", "/v1/blocks", {"name": "SocC"})
            st, lbg = call(G, "POST", "/v1/lobbies", {})
            call(A, "POST", f"/v1/lobbies/{lbg['lobby']['code']}/join")
            tok_a, tok_b = signin.issue(A, None)["access"], signin.issue(B, None)["access"]
        st, rec = http_call("GET", "/v1/riders/recent", tok_a)
        replies.append(rec)
        rows = {x["name"]: x for x in rec.get("riders", [])}
        check(f"Recent riders: the lobby first, newest first, deleted / banned / old / failed left out ({st}, {rec})",
              st == 200 and [x["name"] for x in rec["riders"]] == ["SocG", "SocC", "SocB"]
              and rows["SocC"]["blocked"] is True and rows["SocB"]["friend"] is True
              and rows["SocB"]["course"] == "Metro-City" and rows["SocG"]["last_raced"] is None
              and rows["SocB"]["last_raced"] is not None)
        records.RECORDS = None
        st, rec = http_call("GET", "/v1/riders/recent", tok_a)
        replies.append(rec)
        check(f"records off: 503 records_off with the lobby's riders ({st})", st == 503
              and rec.get("error") == "records_off" and [x["name"] for x in rec.get("riders", [])] == ["SocG"])
        # friends.updated on a real event stream (its open resets the hash)
        c = so.create_connection(("127.0.0.1", port), timeout=5)
        c.sendall(f"GET /v1/events HTTP/1.1\r\nHost: x\r\nAuthorization: Bearer {tok_b}\r\n\r\n".encode())
        c.recv(4096)
        for _ in range(50):
            with core.LOCK:
                if B.events is not None:
                    break
            time.sleep(0.05)
        http_call("POST", "/v1/friends/requests", tok_a, {"name": "SocH"})
        with core.LOCK:
            social.social_sweep()
        got, end = b"", time.monotonic() + 5
        while b"event: friends.updated" not in got and time.monotonic() < end:
            got += c.recv(65536)
        c.close()
        check("friends.updated on the event stream", b"event: friends.updated" in got)
        for line in got.decode(errors="replace").splitlines():
            if line.startswith("data: "):
                replies.append(json.loads(line[6:]))
        core.ARGS.rate, core.ARGS.alpha = (10.0, 20.0), True  # (the limits are the alpha's)
        codes = [http_call("GET", "/v1/friends", tok_a)[0] for _ in range(30)]
        core.ARGS.alpha = False
        check(f"the hub's per-call limit: 429 ({codes.count(429)} of 30)", codes.count(429) >= 5
              and codes.count(200) >= 15)
    finally:
        httpd.shutdown()
        sys.stdout = real
        (core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.rate, core.ARGS.social,
         core.ARGS.lobby_max, core.ARGS.crash_dir,
         core.ARGS.ai_fill, core.ARGS.member_timeout, records.RECORDS, ranked_rating.RM) = saved
        shutil.rmtree(tmp, ignore_errors=True)

    # 18. no account id in any social reply: every value scanned, numbers and strings, keys too
    ids = {a.id for a in accs + fill} | {BASE + 90, BASE + 500, BASE + 998, BASE + 999}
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
    check(f"no account id in any social reply ({len(replies)} replies; {hits[:5]})", not hits and len(replies) > 150)
    for f in fails:
        print("social self-test FAILED:", f)
    print(f"social self-test: {'OK' if not fails else 'FAILED'} ({len(replies)} social replies scanned for account "
          "ids)")
    return 1 if fails else 0
