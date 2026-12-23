"""Riders who go silent, and lobbies and races left by a restarted game."""
import http.server
import json
import random
import sys
import threading
import time
import types
import urllib.error
import urllib.parse
import urllib.request

from .. import core, http_server, lobbies, presence, races


def presence_self_test():
    """Round HL (fork issues #6, #9): a lobby member whose game closes (its event stream ends) leaves after
    --member-timeout s and the host's part passes on; a restarted game (its first sign-in says boot) loses what it was
    in before at once, except a lobby whose race is under way with it (Rejoin Race), left at the race's end; create and
    join clear a stale membership; the AI riders' characters are all different from the humans' and each other's.
    Round PT (fork issue #54): a lobby's members show the characters its race gives them (lobby_picks)."""
    import io
    import socket as so
    import types
    core.S = core.State()
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.member_timeout = None, "", "", False, 30.0
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
    httpd.daemon_threads = True
    port = httpd.server_address[1]
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    out, real = io.StringIO(), sys.stdout
    fails = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    def call(method, path, body=None, token=""):
        h = {"Content-Type": "application/json"}
        if token:
            h["Authorization"] = "Bearer " + token
        req = urllib.request.Request(f"http://127.0.0.1:{port}{path}", method=method, headers=h,
                                     data=json.dumps(body).encode() if body is not None else None)
        try:
            with urllib.request.urlopen(req, timeout=5) as r:
                return r.status, json.loads(r.read() or b"{}")
        except urllib.error.HTTPError as e:
            return e.code, json.loads(e.read() or b"{}")

    def sign_in(name, boot=True):
        st, t = call("POST", "/v1/auth/dev", dict({"name": name}, **({"boot": True} if boot else {})))
        check(f"{name}: signed in ({st})", st == 200)
        return t.get("access", "")

    def stream(tok):
        c = so.create_connection(("127.0.0.1", port), timeout=5)
        c.sendall(f"GET /v1/events HTTP/1.1\r\nHost: x\r\nAuthorization: Bearer {tok}\r\n\r\n".encode())
        c.recv(4096)
        return c

    def wait(cond, secs=10.0):
        """Round PT: COND within SECS seconds of the monotonic clock (a stream's end is seen within about a second).
        The wall clock here may step (a PC's time sync stepped it 7 s each way every 5.5 s: the waits gave up early,
        and an absence stamped in the step's window ran 7 s longer: this suite failed 2 runs in 3)."""
        end = time.monotonic() + secs
        while time.monotonic() < end:
            with core.LOCK:
                if cond():
                    return True
            time.sleep(0.05)
        return False

    sys.stdout = out
    try:
        ta, tb = sign_in("HostA"), sign_in("JoinB")
        a = next(x for x in core.S.accounts.values() if x.name == "HostA")
        b = next(x for x in core.S.accounts.values() if x.name == "JoinB")
        sa, sb = stream(ta), stream(tb)
        st, lb = call("POST", "/v1/lobbies", {}, ta)
        code = lb.get("lobby", {}).get("code", "")
        check("create", st == 200 and code)
        check("join", call("POST", f"/v1/lobbies/{code}/join", {}, tb)[0] == 200)
        lobby = core.S.lobbies.get(code)
        # the host's game closes: its stream ends within about a second; kept until the time-out, then removed
        sa.close()
        check("the closed stream seen", wait(lambda: a.events is None))
        with core.LOCK:
            presence.presence_sweep(time.monotonic() + 10)
            check("still a member before the time-out", lobby.find(a) is not None)
            presence.presence_sweep(a.seen + 31)
            check("removed after the time-out", lobby.find(a) is None and a.lobby is None)
            check("the host's part passed on", lobby.host is b and code in core.S.lobbies)
        # the restarted game: signs in (boot) and creates a lobby of its own
        ta = sign_in("HostA")
        sa = stream(ta)
        st, lb2 = call("POST", "/v1/lobbies", {}, ta)
        code2 = lb2.get("lobby", {}).get("code", "")
        check(f"the restarted game creates a lobby ({st})", st == 200 and code2 and code2 != code)
        # JoinB joins it from its old lobby (a stale membership cleared by the join; its old lobby closes, empty)
        check("join from another lobby", call("POST", f"/v1/lobbies/{code2}/join", {}, tb)[0] == 200)
        check("the old lobby closed", code not in core.S.lobbies and b.lobby is core.S.lobbies.get(code2))
        # the host restarts before the time-out: its boot sign-in clears the membership at once
        lobby2 = core.S.lobbies[code2]
        sign_in("HostA")
        with core.LOCK:
            check("boot: the membership from before cleared", a.lobby is None and lobby2.find(a) is None)
            check("boot: the host's part passed on", lobby2.host is b)
        # a test sign-in again without boot (a renewal) keeps the lobby
        ta = sign_in("HostA")
        call("POST", f"/v1/lobbies/{code2}/join", {}, ta)
        sign_in("HostA", boot=False)
        with core.LOCK:
            check("no boot: kept", a.lobby is lobby2)
            # mid-race: never removed while the lobby's race runs; a boot keeps it for Rejoin Race
            lobby2.race = types.SimpleNamespace(humans=[b, a])
            presence.presence_sweep(time.monotonic() + 3600)
            check("mid-race: kept", lobby2.find(a) is not None and lobby2.find(b) is not None)
        ta = sign_in("HostA")
        with core.LOCK:
            check("mid-race boot: kept for the race", a.lobby is lobby2 and a.stale_lobby is lobby2)
            sb.close()
        check("JoinB's stream closed", wait(lambda: b.events is None))
        with core.LOCK:
            lobby2.after_race()
            check("after the race: the restarted rider left", lobby2.find(a) is None and a.lobby is None)
            presence.presence_sweep(time.monotonic() + 10)
            check("after the race: the time-out counts from its end", lobby2.find(b) is not None)
            presence.presence_sweep(time.monotonic() + 31)
            check("after the race: the absent rider removed, the lobby closed", code2 not in core.S.lobbies)
        # Quick Match: a search with no stream ends after the time-out
        st, _ = call("POST", "/v1/queue", {"mode": 0}, ta)
        with core.LOCK:
            check(f"queue ({st})", st == 200 and a.ticket)
            sa.close()
        check("the closed stream seen (queue)", wait(lambda: a.events is None))
        with core.LOCK:
            presence.presence_sweep(a.seen + 31)
            check("queue: the search dropped", not a.ticket and not core.S.queue)
        # fork issue #9: the AI riders' characters
        ok = True
        for seed in range(1, 400, 7):
            for h in range(1, 6):
                humans = random.Random(seed).sample(range(10), h)
                ai = lobbies.assign_ai(humans, 6 - h, seed)
                ok = ok and len(ai) == 6 - h and len(set(ai + humans)) == 6 and all(0 <= c < 10 for c in ai)
        check("AI characters: six different riders", ok)
        # fork issue #54: three riders with the same list; the lobby's `assigned` (the Riders panel shows it) is the
        # race's line-up: the ready ones in ready order, each one not ready what readying now would give them. Round
        # LU (fork issue #74): the host (LineA) is always ready, first; its Ready / Unready change nothing
        tok3 = {n: sign_in(n) for n in ("LineA", "LineB", "LineC")}
        with core.LOCK:
            for x in core.S.accounts.values():
                if x.name in tok3:
                    x.riders = [4, 0, 8, 5, 9, 6]
        st, d = call("POST", "/v1/lobbies", {}, tok3["LineA"])
        code3, lid3 = d.get("lobby", {}).get("code", ""), d.get("lobby", {}).get("id", 0)

        def shown(reply):
            return {m["name"]: m["assigned"] for m in reply[1].get("lobby", {}).get("members", [])}

        def ready(name, on=True):
            return shown(call("POST", f"/v1/lobbies/{lid3}/ready", {"ready": on}, tok3[name]))

        call("POST", f"/v1/lobbies/{code3}/join", {}, tok3["LineB"])
        seen = [shown(call("POST", f"/v1/lobbies/{code3}/join", {}, tok3["LineC"]))]
        seen += [ready("LineC"), ready("LineB"), ready("LineA", False), ready("LineC", False), ready("LineC")]
        want = [{"LineA": 4, "LineB": 0, "LineC": 0},   # the host ready: Zoe (4); B and C would take Moby (0) now
                {"LineA": 4, "LineB": 8, "LineC": 0},   # C ready: Moby; B would take Psymon (8)
                {"LineA": 4, "LineB": 8, "LineC": 0},   # B ready third: Psymon
                {"LineA": 4, "LineB": 8, "LineC": 0},   # the host's Unready: no change (always ready)
                {"LineA": 4, "LineB": 0, "LineC": 8},   # C not ready again: B moves up to Moby
                {"LineA": 4, "LineB": 0, "LineC": 8}]   # C ready again, third
        check(f"fork issue #54: the lobby's riders as they ready ({seen})", seen == want)
        with core.LOCK:
            hosted = [m for m in core.S.lobbies[code3].json()["members"] if m["host"]]
        check("fork issue #74: the host is ready without pressing Ready", len(hosted) == 1 and hosted[0]["ready"])
        made, real_start = [], races.start_race  # the host's Start, its race not launched (this hub runs none)
        races.start_race = lambda humans, track, lobby, rules=None: made.append(races.Race(humans, track, lobby,
                                                                                              rules))
        try:
            st, _ = call("POST", f"/v1/lobbies/{lid3}/start", {}, tok3["LineA"])
        finally:
            races.start_race = real_start
        line = {r["name"]: r["assigned"] for r in made[0].match_json()["riders"] if r["id"] > 0} if made else {}
        check(f"fork issue #54: the race's line-up is the lobby's ({st}, {line})", st == 200 and line == seen[-1])
    finally:
        sys.stdout = real
        httpd.shutdown()
    for f in fails:
        print("presence self-test FAILED:", f)
    print(f"presence self-test: {'OK' if not fails else 'FAILED'}")
    return 1 if fails else 0
