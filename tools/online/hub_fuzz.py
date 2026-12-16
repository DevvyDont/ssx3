#!/usr/bin/env python3
"""hub_fuzz.py: an HTTP fuzz of the alpha hub (round AH; docs/online/HUB.md section 34; Linux, loopback only).

Starts tools/online/hub_stub.py --alpha on a loopback port (its sign-in through tools/online/fake_discord.py, a dummy
race server that exits at once, every file in a temp folder), signs two riders in through the fake Discord and an
invite, then sends N requests made at random from a seed: every method on the API's paths and junk ones, bodies of
random JSON (deep, huge, wrong types), broken JSON, bad UTF-8, wrong or huge Content-Lengths, chunked bodies, bad
tokens and headers; then rate bursts, a connection flood past --max-conns and slow senders. The gate: the hub never
answers 500 (an exception its guard caught), never crashes or hangs, logs no traceback, and still answers
/v1/status and a signed-in /v1/me at the end.

Round LB2 (fork issue #20): the hub also serves the website's internal API (HUB.md section 40) on a Unix socket, its
secret on the hub's standard input and its writes on; N/3 more requests go there (the right, a wrong and no bearer;
good and bad X-Actor / X-Reason / X-Request-Id; every path, junk paths, queries and cursors; the same bodies and
Content-Lengths), then raw junk, a flood past its 16 connections and slow senders (its 10 s time-out). The same gate
there, and the secret never in the log.

Round S1 (SOCIAL.md 7.4): the social calls (friends, requests, blocks, the prefs, Recent riders, a join from Friends)
are in the mix, the two riders named in their paths and bodies, so requests, accepts, blocks and joins really happen.

Round S2 (SOCIAL.md 7.2): the party's calls (the party, invite / leave / kick / promote, a lobby's invite, an invite's
accept and decline, busy) too; the two riders hold event streams (online) and start the random part in a party of two
in a lobby (an invite, its accept), so the random calls meet a real party.

    tools/online/hub_fuzz.py [--n 3000] [--seed 1] [--keep DIR]
"""
import argparse
import base64
import json
import os
import random
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fake_discord  # noqa: E402

PATHS = ["/v1/status", "/v1/me", "/v1/me/name", "/v1/me/riders", "/v1/me/look", "/v1/names/{s}", "/v1/queue",
         "/v1/lobbies", "/v1/lobbies/{c}/join", "/v1/lobbies/{i}/leave", "/v1/lobbies/{i}/ready",
         "/v1/lobbies/{i}/settings", "/v1/lobbies/{i}/kick", "/v1/lobbies/{i}/start", "/v1/lobbies/{i}/end",
         "/v1/lobbies/{i}/look", "/v1/races/{i}/vote", "/v1/races/{i}/results", "/v1/races/{i}/rejoin",
         "/v1/auth/device", "/v1/auth/device/token", "/v1/auth/refresh", "/v1/auth/logout", "/v1/auth/dev",
         "/v1/crash", "/v1/events", "/device", "/auth/discord/callback", "/auth/invite", "/", "/v1", "/v1/../etc",
         "/v1/records", "/v1/records/{s}", "/v1/records/race-ara1", "/v1/me/records",     # (round LB1)
         "/v1/friends", "/v1/friends/requests", "/v1/friends/requests/{s}", "/v1/friends/requests/{s}/accept",
         "/v1/friends/requests/{s}/decline", "/v1/friends/{s}", "/v1/friends/{s}/join", "/v1/friends/{s}/x",
         "/v1/riders/recent", "/v1/blocks", "/v1/blocks/{s}", "/v1/me/social",             # (round S1)
         "/v1/party", "/v1/party/invite", "/v1/party/leave", "/v1/party/kick", "/v1/party/promote", "/v1/party/x",
         "/v1/lobbies/{i}/invite", "/v1/invites/{s}/accept", "/v1/invites/{s}/decline", "/v1/invites/{s}",
         "/v1/me/busy"]                                                                       # (round S2)
IPATHS = ["/i/v1/status", "/i/v1/accounts", "/i/v1/accounts/{a}", "/i/v1/accounts/by-discord/{d}",   # (round LB2)
          "/i/v1/accounts/by-name/{s}", "/i/v1/names/{s}", "/i/v1/accounts/{a}/name", "/i/v1/accounts/{a}/kick",
          "/i/v1/accounts/{a}/ban", "/i/v1/accounts/{a}/unban", "/i/v1/accounts/{a}/revoke",
          "/i/v1/accounts/{a}/delete", "/i/v1/accounts/{a}/families/{s}", "/i/v1/invites", "/i/v1/invites/{s}",
          "/i/v1/maintenance", "/i/v1/races/live", "/i/v1/races/{i}/end", "/i/v1/races", "/i/v1/races/{s}",
          "/i/v1/records", "/i/v1/records/{b}", "/i/v1/accounts/{a}/records", "/i/v1/runs", "/i/v1/runs/{i}",
          "/i/v1/runs/log", "/i/v1/runs/{i}/remove", "/i/v1/runs/{i}/restore", "/i/v1/accounts/{a}/runs/remove",
          "/i/v1/accounts/{a}/runs/restore", "/i/v1/crashes", "/i/v1/crashes/{s}", "/i/v1/accounts/{a}/export",
          "/i/v1", "/i/v1/../v1/status", "/v1/status", "/", "/i/v1/accounts/{a}/name/x"]
IKEYS = ["name", "force", "board", "note", "message", "reason", "junk"]
KEYS = ["name", "provider", "device_code", "refresh", "ready", "again", "member", "mode", "format", "rider", "event",
        "visibility", "region", "empty_slots", "riders", "looks", "cosmetics", "settings", "track", "rules", "text",
        "kind", "pack", "location", "engine", "title", "heats", "contact", "start", "session", "finish", "junk",
        "requests", "appear_offline", "party_open",                                     # (round S1)
        "busy", "ranked"]                                                                # (round S2)


def rand_value(rng, depth=0):
    k = rng.randrange(10 if depth < 5 else 4)
    if k == 0:
        return rng.choice([0, 1, -1, 5, 9, 14, 2 ** 31, -2 ** 63, 10 ** 30, rng.randrange(-1000, 1000)])
    if k == 1:
        return rng.choice(["", "x", "jam", "showoff", "race", "freeride", "total", "time", "K7M2QA", "\u00e9\u2603",
                           "\x00\x01", "a" * rng.choice([12, 13, 600, 70000]), "../../etc/passwd", "%s%n", "1e309"])
    if k == 2:
        return rng.choice([True, False, None])
    if k == 3:
        return rng.random() * rng.choice([1, 1e308, -1e-308])
    if k in (4, 5):
        return [rand_value(rng, depth + 1) for _ in range(rng.choice([0, 1, 2, 6, 7, 70]))]
    return {rng.choice(KEYS): rand_value(rng, depth + 1) for _ in range(rng.randrange(6))}


TYPED = {"name": lambda r: r.choice(["Fuzz0", "Fuzz1", "ab", "Zoe", "Rider9", "Good_Name", "x" * 13]),
         "ready": lambda r: r.choice([True, False]), "again": lambda r: r.choice([True, False]),
         "member": lambda r: r.choice([1001, 1002, -1, 0]), "mode": lambda r: r.randrange(-1, 6),
         "format": lambda r: r.choice(["jam", "showoff", "x"]), "rider": lambda r: r.randrange(-1, 11),
         "event": lambda r: r.choice(["race", "slopestyle", "bigair", "superpipe", "freeride", "halfpipe"]),
         "riders": lambda r: r.sample(range(10), 6) if r.random() < 0.7 else [1, 1, 1, 1, 1, 1],
         "cosmetics": lambda r: [r.randrange(70000) for _ in range(r.choice([0, 3, 64, 65]))],
         "looks": lambda r: [[r.randrange(100)] for _ in range(6)],
         "track": lambda r: {"pack": r.choice([-1, 0]), "location": r.randrange(-2, 24), "mode": r.randrange(6),
                             "title": "t", "engine": ""},
         "rules": lambda r: {"format": r.choice(["jam", "showoff"]), "heats": r.randrange(-1, 9),
                             "heat_score": r.choice(["best", "total"]), "contact": r.randrange(3),
                             "start": r.randrange(-2, 12), "session": r.choice([0, 300, 7]), "finish": 1},
         "text": lambda r: "crash " * r.randrange(1, 50), "kind": lambda r: "crash",
         "device_code": lambda r: "x", "refresh": lambda r: "y", "provider": lambda r: r.choice(["discord", "email"]),
         # round S1: the social prefs
         "requests": lambda r: r.choice(["anyone", "friends_of_friends", "nobody", "x"]),
         "appear_offline": lambda r: r.choice([True, False, 1]), "party_open": lambda r: r.choice([True, False]),
         # round S2: busy, and a ranked search (a party's: 409 party, or a duo)
         "busy": lambda r: r.choice(["customizing", "", "x", 1]),
         "ranked": lambda r: r.choice(["race", "showoff", "x"])}


def rand_body(rng):
    k = rng.randrange(12)
    if k < 3:                                   # well-typed: deeper into the routes
        b = {key: TYPED[key](rng) for key in rng.sample(sorted(TYPED), rng.randrange(1, 5))}
        if rng.random() < 0.3:
            b["settings"] = {"track": TYPED["track"](rng), "rules": TYPED["rules"](rng)}
        return json.dumps(b).encode()
    if k < 6:
        return json.dumps({rng.choice(KEYS): rand_value(rng) for _ in range(rng.randrange(5))}).encode()
    if k == 6:
        return json.dumps(rand_value(rng)).encode()
    if k == 7:
        return b"[" * rng.choice([10, 1000, 100000]) + b"]" * 10
    if k == 8:
        return bytes(rng.randrange(256) for _ in range(rng.randrange(200)))
    if k == 9:
        return b'{"name": "\xff\xfe", "riders": [1,2'
    if k == 10:
        return urllib.parse.urlencode({"code": "BCDF-GHJK", "action": "discord", "ticket": "x", "invite": "y"}).encode()
    return b""


def hold_stream(port, token, addr):
    """Round S2: GET /v1/events held open for TOKEN (the rider online), drained by a thread. @return the socket"""
    import threading
    c = socket.create_connection(("127.0.0.1", port), timeout=5)
    c.sendall(f"GET /v1/events HTTP/1.1\r\nHost: 127.0.0.1\r\nAuthorization: Bearer {token}\r\n"
              f"X-Forwarded-For: {addr}\r\n\r\n".encode())
    c.recv(4096)
    c.settimeout(None)

    def drain():
        try:
            while c.recv(65536):
                pass
        except OSError:
            pass
    threading.Thread(target=drain, daemon=True).start()
    return c


def raw_request(port, method, path, body=b"", headers=None, cl=None, timeout=5.0):
    """One request on a fresh socket (PORT: a TCP port, or a Unix socket's path). @return the status (int), or a
    word: timeout, reset, closed"""
    h = {"Host": "127.0.0.1", "Connection": "close"}
    h.update(headers or {})
    head = f"{method} {path} HTTP/1.1\r\n".encode("utf-8", "surrogateescape")
    if cl is not False:
        h["Content-Length"] = str(len(body) if cl is None else cl)
    for k, v in h.items():
        head += f"{k}: {v}\r\n".encode("latin-1", "replace")
    try:
        if isinstance(port, str):
            s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            s.settimeout(timeout)
            s.connect(port)
        else:
            s = socket.create_connection(("127.0.0.1", port), timeout=timeout)
        with s:
            s.sendall(head + b"\r\n" + body)
            data = b""
            while b"\r\n" not in data:
                chunk = s.recv(4096)
                if not chunk:
                    return "closed"
                data += chunk
            m = re.match(rb"HTTP/1\.[01] (\d{3})", data)
            return int(m.group(1)) if m else "garbled"
    except socket.timeout:
        return "timeout"
    except OSError:
        return "reset"


def internal_fuzz(rng, n, isock, secret, hubp, fails):
    """Round LB2: the internal API's socket: N requests at random, raw junk, a connection flood, slow senders."""
    if raw_request(isock, "GET", "/i/v1/status", headers={"Authorization": "Bearer " + secret}) != 200:
        fails.append("the internal API does not answer")
        return
    statuses = {}
    t0 = time.time()
    for k in range(n):
        method = rng.choice(["GET", "POST", "PUT", "DELETE", "GET", "POST", "PATCH", "HEAD", "BREW"])
        path = rng.choice(IPATHS).format(
            a=rng.choice(["1", "2", "3", "0", "-1", "99999999999999", "x", "\u0662", "discord:400000000000000000",
                          "discord:x"]),
            d=rng.choice(["400000000000000000", "400000000000000001", "1" * 40, "x", "%00"]),
            s=rng.choice(["Fuzz0", "fuzz1", "%00", "x" * 300, "\u00e9", "..%2F..%2Fetc", "20261202-130000_acc1_1",
                          "race1_47300_20261210-120000", "fuzz 0"]),
            i=rng.choice(["1", "2", "0", "-1", "99999999999999999999", "\u0662", "x", "all"]),
            b=rng.choice(["race-ara1", "nope", "%00", "x" * 200]))
        if rng.random() < 0.3:
            path += "?" + rng.choice([
                "limit=0", "limit=101", "limit=x", "after=junk", "after=" + "A" * 300, "around=1&viewer=2",
                "around=me", "epoch=%00", "epoch=nope", "page=0", "page=99999999", "offset=-1",
                "account=1&track=ara1&event=race&outcome=all", "track=xx&event=nope&outcome=x", "removed=maybe",
                "removed=true&board=race-ara1&epoch=alpha", "query=%ff%fe", "query=fuzz", "account=x",
                "after=" + base64.urlsafe_b64encode(json.dumps(rng.choice(
                    [[1], ["x"], [1e300], [10 ** 30], [1.5, "k"], [None], {"a": 1}, "x" * 50])).encode()).decode()])
        headers = {}
        r = rng.random()
        if r < 0.8:
            headers["Authorization"] = "Bearer " + secret
        elif r < 0.9:
            headers["Authorization"] = rng.choice(["Bearer ", "Bearer x", "Basic abc", "Bearer " + secret[:-1],
                                                   "Bearer " + "A" * 5000, "bearer " + secret])
        if rng.random() < 0.85:
            headers["X-Actor"] = rng.choice(["1", "42", "", "x", "1" * 20, "-1", "\u0662"])
        if rng.random() < 0.85:
            headers["X-Reason"] = rng.choice(["fuzz", "a%20b", "%0A", "%FF", "%", "x" * 300, "%E2%9C%93", " ",
                                              "\u00e9"])
        if rng.random() < 0.3:
            headers["X-Request-Id"] = rng.choice(["abc-123", "", "x" * 65, "a b", "\u00e9"])
        if rng.random() < 0.1:
            headers["If-None-Match"] = rng.choice(['"x"', "*", "", '"' + "a" * 32 + '"'])
        if method == "GET" and rng.random() < 0.8:
            body = b""                          # (most reads carry no body: deeper into the routes)
        elif rng.random() < 0.45:
            body = json.dumps({rng.choice(IKEYS): rng.choice([
                "Fuzz0", "fuzzy", "x" * 300, "all", "race-ara1", True, 1, None, [], {}, "", " "])
                for _ in range(rng.randrange(3))}).encode()
        else:
            body = rand_body(rng)
        cl = None
        r = rng.random()
        if r < 0.03:
            cl = -5
        elif r < 0.05:
            cl = "abc"
        elif r < 0.07:
            cl = 10 ** 9
        elif r < 0.09:
            cl, headers["Transfer-Encoding"] = False, "chunked"
        elif r < 0.1:
            body = b"{" + b" " * (70 * 1024) + b"}"
        st = raw_request(isock, method, path, body, headers, cl)
        statuses[st] = statuses.get(st, 0) + 1
        if st == 500 or st in ("timeout", "garbled"):
            fails.append(f"internal request {k}: {method} {path[:60]!r} -> {st}")
        if hubp.poll() is not None:
            fails.append(f"the hub exited ({hubp.returncode}) at internal request {k}")
            return
    print(f"hub_fuzz: internal API: {sum(statuses.values())} requests in {time.time() - t0:.0f} s: "
          + ", ".join(f"{k} x{v}" for k, v in sorted(statuses.items(), key=lambda x: str(x[0]))))
    # raw junk: no request line, binary, a huge header, HTTP/0.9
    for junk in (b"\r\n\r\n", bytes(range(256)) * 4, b"GET / HTTP/1.1\r\nX: " + b"a" * 70000 + b"\r\n\r\n",
                 b"GET /i/v1/status\r\n", b"POST /i/v1/invites HTTP/1.1\r\nContent-Length: 5\r\n\r\n"):
        try:
            with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as c:
                c.settimeout(12)
                c.connect(isock)
                c.sendall(junk)
                c.shutdown(socket.SHUT_WR)
                c.recv(4096)
        except OSError:
            pass
    # a flood of idle connections past its 16, then they go: it serves again
    held = []
    for _ in range(40):
        try:
            c = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            c.settimeout(2)
            c.connect(isock)
            held.append(c)
        except OSError:
            break
    for c in held:
        c.close()
    time.sleep(1)
    after = raw_request(isock, "GET", "/i/v1/status", headers={"Authorization": "Bearer " + secret})
    # slow senders: half a request each (its 10 s read time-out frees them)
    slow = []
    for _ in range(8):
        c = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        c.settimeout(2)
        c.connect(isock)
        c.sendall(b"PUT /i/v1/maintenance HTTP/1.1\r\nAuthorization: Bearer " + secret.encode()
                  + b"\r\nContent-Length: 100\r\n\r\n{\"me")
        slow.append(c)
    time.sleep(12)
    freed = 0
    for c in slow:
        try:
            c.settimeout(1)
            data = c.recv(100)
            freed += data == b"" or data.startswith(b"HTTP/")
        except OSError:
            pass
        c.close()
    # the end: maintenance off (a write may have set it), and the API answers
    raw_request(isock, "DELETE", "/i/v1/maintenance", headers={"Authorization": "Bearer " + secret,
                                                                "X-Actor": "1", "X-Reason": "fuzz"})
    last = raw_request(isock, "GET", "/i/v1/status", headers={"Authorization": "Bearer " + secret})
    print(f"hub_fuzz: internal API: {len(held)} idle connections, after them {after}; 8 slow senders: {freed} "
          f"dropped; at the end {last}")
    if after != 200 or last != 200 or freed < 8:
        fails.append("the internal API: no answer after the flood or at the end, or slow senders kept")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--n", type=int, default=3000)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--keep", default="", help="keep the hub's files and log in DIR")
    args = ap.parse_args()
    rng = random.Random(args.seed)
    tmp = tempfile.mkdtemp(prefix="hub_fuzz_")
    exe = os.path.join(tmp, "race_server")
    with open(exe, "w") as f:
        f.write("#!/bin/sh\necho '[fuzz] a dummy race server' >&2\nexit 1\n")
    os.chmod(exe, 0o755)
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        port = s.getsockname()[1]
    hub = f"http://127.0.0.1:{port}"
    fake, fhttpd, base = fake_discord.serve(0, "100000000000000001", "fuzz-secret", hub + "/auth/discord/callback")
    env = dict(os.environ, DISCORD_CLIENT_ID="100000000000000001", DISCORD_CLIENT_SECRET="fuzz-secret",
               DISCORD_REDIRECT_URI=hub + "/auth/discord/callback")
    sock = os.path.join(tmp, "admin.sock")
    isock, secret = os.path.join(tmp, "internal.sock"), base64.b16encode(os.urandom(32)).decode().lower()
    log = open(os.path.join(tmp, "hub.log"), "w")
    hubp = subprocess.Popen([sys.executable, os.path.join(HERE, "hub_stub.py"), "--alpha", "--exe", exe, "--http",
                             f"127.0.0.1:{port}", "--race-addr", "127.0.0.1", "--race-ports", "47300-47303",
                             "--state", os.path.join(tmp, "state.json"), "--runs", os.path.join(tmp, "runs"),
                             "--crash-dir", os.path.join(tmp, "crash"), "--admin-sock", sock, "--builds", "*",
                             "--data", "*", "--discord-base", base, "--ai-fill", "5", "--max-conns", "64",
                             "--internal-sock", isock, "--internal-writes"],
                            env=env, stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT)
    hubp.stdin.write(f"# the internal API's secret (round LB2)\nSSX3_INTERNAL_SECRET={secret}\n".encode())
    hubp.stdin.close()
    fails = []
    try:
        for _ in range(50):
            if raw_request(port, "GET", "/v1/status") == 200:
                break
            time.sleep(0.2)
        # two riders signed in through the fake Discord, each with an invite from the admin socket
        toks = []
        for i in range(2):
            out = subprocess.run([sys.executable, os.path.join(HERE, "hub_admin.py"), "--sock", sock, "invite",
                                  f"fuzz {i}"], capture_output=True, text=True).stdout
            code = out.split()[1]
            st, d = None, None
            import urllib.request
            req = urllib.request.Request(hub + "/v1/auth/device", data=b'{"provider":"discord"}',
                                         headers={"Content-Type": "application/json", "X-Forwarded-For": f"10.9.0.{i}"})
            d = json.loads(urllib.request.urlopen(req, timeout=5).read())
            st, msg, _ = fake_discord.browse(hub, d["user_code"], f"40000000000000000{i}:Fuzz{i}", code,
                                             {"X-Forwarded-For": f"10.9.0.{i}"})
            req = urllib.request.Request(hub + "/v1/auth/device/token", data=json.dumps(
                {"device_code": d["device_code"]}).encode(), headers={"Content-Type": "application/json"})
            t = json.loads(urllib.request.urlopen(req, timeout=5).read())
            toks.append(t["access"])
            req = urllib.request.Request(hub + "/v1/me/name", method="PUT", data=json.dumps(
                {"name": f"Fuzz{i}"}).encode(), headers={"Content-Type": "application/json",
                                                        "Authorization": "Bearer " + t["access"]})
            urllib.request.urlopen(req, timeout=5).read()
        # round S1: the two riders become friends (and more) first, so the random calls meet real social state
        steps = [(0, "POST", "/v1/friends/requests", {"name": "Fuzz1"}, 200),
                 (1, "POST", "/v1/friends/requests/Fuzz0/accept", {}, 200),
                 (1, "PUT", "/v1/me/social", {"appear_offline": True}, 200), (1, "POST", "/v1/lobbies", {}, 200),
                 (0, "POST", "/v1/friends/Fuzz1/join", {}, 409),          # (Appear offline: answered as offline)
                 (1, "PUT", "/v1/me/social", {"appear_offline": False}, 200),
                 (0, "POST", "/v1/friends/Fuzz1/join", {}, 409),          # (no event stream: offline, the same)
                 (0, "POST", "/v1/blocks", {"name": "Fuzz1"}, 200), (0, "DELETE", "/v1/blocks/Fuzz1", None, 200),
                 (0, "POST", "/v1/friends/requests", {"name": "Fuzz1"}, 200),     # (the block ended the friendship)
                 (0, "GET", "/v1/riders/recent", None, 200),
                 (0, "PUT", "/v1/me/social", {"requests": "friends_of_friends"}, 200),
                 (0, "GET", "/v1/friends", None, 200)]
        for k, (who, method, path, body, want) in enumerate(steps):
            st = raw_request(port, method, path, json.dumps(body).encode() if body is not None else b"",
                             {"Authorization": "Bearer " + toks[who], "X-Forwarded-For": f"10.8.0.{k}",
                              "Content-Type": "application/json"})
            if st != want:
                fails.append(f"social warm-up {method} {path}: {st} (want {want})")
        # round S2: both riders online (event streams, drained), friends again, then a party of two in Fuzz1's lobby
        streams = [hold_stream(port, toks[i], f"10.7.0.{i}") for i in range(2)]

        def json_call(who, method, path, body=None):
            req = urllib.request.Request(hub + path, method=method, data=json.dumps(body).encode() if body is not None
                                         else None, headers={"Authorization": "Bearer " + toks[who],
                                                             "Content-Type": "application/json",
                                                             "X-Forwarded-For": f"10.6.0.{who}"})
            try:
                with urllib.request.urlopen(req, timeout=5) as r:
                    return r.status, json.loads(r.read() or b"{}")
            except urllib.error.HTTPError as e:
                return e.code, json.loads(e.read() or b"{}")
        got = [json_call(1, "POST", "/v1/friends/requests/Fuzz0/accept", {})[0],
               json_call(1, "POST", "/v1/party/invite", {"name": "Fuzz0"})[0]]
        inv = (json_call(0, "GET", "/v1/friends")[1].get("social", {}).get("invites") or [{}])[0]
        st, d = json_call(0, "POST", f"/v1/invites/{inv.get('id', 'NONE')}/accept", {})
        got += [st, json_call(0, "PUT", "/v1/me/busy", {"busy": "customizing"})[0],
                json_call(0, "PUT", "/v1/me/busy", {"busy": ""})[0], json_call(0, "POST", "/v1/queue", {"mode": 0})[0]]
        party = d.get("party") or {}
        if got != [200, 200, 200, 200, 200, 409] or len(party.get("members", [])) != 2 or "lobby" not in d:
            fails.append(f"party warm-up: {got}, the party {party}")
        print(f"hub_fuzz: 2 riders signed in through the fake Discord; {args.n} requests (seed {args.seed})")
        statuses = {}
        t0 = time.time()
        for n in range(args.n):
            method = rng.choice(["GET", "POST", "PUT", "PATCH", "DELETE", "GET", "POST", "OPTIONS", "HEAD", "BREW"])
            path = rng.choice(PATHS).format(s=rng.choice(["Abc", "%00", "x" * 300, "\u00e9", "Fuzz0", "fuzz1",
                                                          "%46uzz1"]),     # (round S1: the riders by name)
                                            c=rng.choice(["K7M2QA", "AAAAAA", "%2e%2e"]),
                                            i=rng.choice(["1", "2", "0", "-1", "99999999999", "\u0662", "x"]))
            if rng.random() < 0.1:
                path += "?" + rng.choice(["code=BCDF-GHJK", "state=x&code=y", "error=access_denied&state=z",
                                          "a=" + "b" * 5000, "limit=0&offset=-1", "page=x&around=me",
                                          "epoch=%00&limit=99999999999999999999", "around=7&page=2"])
            headers = {"X-Forwarded-For": f"10.{rng.randrange(4)}.{rng.randrange(256)}.{rng.randrange(256)}"}
            r = rng.random()
            if r < 0.6 and path != "/v1/auth/logout":       # (the riders stay signed in: deeper calls)
                headers["Authorization"] = "Bearer " + rng.choice(toks)
            elif r < 0.7:
                headers["Authorization"] = rng.choice(["Bearer ", "Bearer x", "Basic abc", "Bearer " + "A" * 5000])
            if rng.random() < 0.3:
                headers["X-SSX3-Build"] = rng.choice(["", "x" * 500, "a1b2c3d4"])
                headers["X-SSX3-Data"] = rng.choice(["", "2cec1430", "zz" * 50])
            body, cl = rand_body(rng), None
            r = rng.random()
            if r < 0.03:
                cl = -5
            elif r < 0.05:
                cl = "abc"
            elif r < 0.07:
                cl = 10 ** 9                    # past the cap: 413 before any read
            elif r < 0.09:
                cl, headers["Transfer-Encoding"] = False, "chunked"
            elif r < 0.1:
                body = b"{" + b" " * (70 * 1024) + b"}"
            if path == "/v1/events" and method == "GET":
                st = raw_request(port, method, path, body, headers, cl, timeout=0.5)
                st = "stream" if st in ("timeout", 200) else st
            else:
                st = raw_request(port, method, path, body, headers, cl)
            statuses[st] = statuses.get(st, 0) + 1
            if st == 500 or st in ("timeout", "garbled"):
                fails.append(f"request {n}: {method} {path[:60]!r} -> {st}")
            if hubp.poll() is not None:
                fails.append(f"the hub exited ({hubp.returncode}) at request {n}")
                break
        for c in streams:
            c.close()
        print(f"hub_fuzz: {sum(statuses.values())} requests in {time.time() - t0:.0f} s: "
              + ", ".join(f"{k} x{v}" for k, v in sorted(statuses.items(), key=lambda x: str(x[0]))))
        # rates: one address's burst past 20 a second is refused; another address is not
        burst = [raw_request(port, "GET", "/v1/status", headers={"X-Forwarded-For": "10.200.0.1"}) for _ in range(60)]
        other = raw_request(port, "GET", "/v1/status", headers={"X-Forwarded-For": "10.200.0.2"})
        print(f"hub_fuzz: rate: 60 calls from one address in {len(burst)}: 200 x{burst.count(200)}, "
              f"429 x{burst.count(429)}; another address {other}")
        if burst.count(429) < 30 or other != 200:
            fails.append("rate: the burst was not limited, or another address was")
        # a flood of idle connections past --max-conns (64), then they go: the hub serves again
        held = []
        for _ in range(100):
            try:
                held.append(socket.create_connection(("127.0.0.1", port), timeout=2))
            except OSError:
                break
        during = raw_request(port, "GET", "/v1/status", timeout=2)
        for c in held:
            c.close()
        time.sleep(1)
        after = raw_request(port, "GET", "/v1/status")
        print(f"hub_fuzz: {len(held)} idle connections held: a call meanwhile {during}; after they closed {after}")
        if after != 200:
            fails.append("the flood: no answer after the connections closed")
        # slow senders: half a request each, then nothing (the hub's 15 s read time-out frees them)
        slow = []
        for _ in range(20):
            c = socket.create_connection(("127.0.0.1", port), timeout=2)
            c.sendall(b"POST /v1/me/riders HTTP/1.1\r\nContent-Length: 100\r\n\r\n{\"ri")
            slow.append(c)
        time.sleep(17)
        freed = 0
        for c in slow:
            try:
                c.settimeout(1)
                freed += c.recv(100) == b""
            except OSError:
                pass
            c.close()
        print(f"hub_fuzz: 20 slow senders: {freed} dropped by the hub's read time-out")
        if freed < 20:
            fails.append("slow senders not dropped")
        last = raw_request(port, "GET", "/v1/me", headers={"Authorization": "Bearer " + toks[1],
                                                           "X-Forwarded-For": "10.250.0.1"})
        if raw_request(port, "GET", "/v1/status") != 200 or last not in (200, 401):
            fails.append(f"the end: /v1/status or /v1/me does not answer ({last})")
        if hubp.poll() is not None:
            fails.append(f"the hub exited ({hubp.returncode})")
        else:
            internal_fuzz(rng, args.n // 3, isock, secret, hubp, fails)
    finally:
        hubp.terminate()
        try:
            hubp.wait(10)
        except subprocess.TimeoutExpired:
            hubp.kill()
        fhttpd.shutdown()
        log.close()
    text = open(os.path.join(tmp, "hub.log"), errors="replace").read()
    caught = re.findall(r"^\S+ hub: \w+ in .*$", text, re.M)
    if "Traceback" in text or caught:
        fails.append(f"the hub's log: {'a traceback' if 'Traceback' in text else ''} {caught[:3]}")
    if any(t in text for t in toks) or "fuzz-secret" in text or secret in text:
        fails.append("a token or the client secret in the hub's log")
    if args.keep:
        shutil.copytree(tmp, args.keep, dirs_exist_ok=True, ignore=shutil.ignore_patterns("*.sock"))
    shutil.rmtree(tmp, ignore_errors=True)
    for f in fails[:20]:
        print("hub_fuzz FAILED:", f)
    print(f"hub_fuzz: {'OK' if not fails else 'FAILED'} (no 500, no hang, no traceback; the hub answers at the end)")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
