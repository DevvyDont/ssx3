#!/usr/bin/env python3
"""hub_fuzz.py: an HTTP fuzz of the alpha hub (round AH; docs/online/HUB.md section 34; Linux, loopback only).

Starts tools/online/hub_stub.py --alpha on a loopback port (its sign-in through tools/online/fake_discord.py, a dummy
race server that exits at once, every file in a temp folder), signs two riders in through the fake Discord and an
invite, then sends N requests made at random from a seed: every method on the API's paths and junk ones, bodies of
random JSON (deep, huge, wrong types), broken JSON, bad UTF-8, wrong or huge Content-Lengths, chunked bodies, bad
tokens and headers; then rate bursts, a connection flood past --max-conns and slow senders. The gate: the hub never
answers 500 (an exception its guard caught), never crashes or hangs, logs no traceback, and still answers
/v1/status and a signed-in /v1/me at the end.

    tools/online/hub_fuzz.py [--n 3000] [--seed 1] [--keep DIR]
"""
import argparse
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
import urllib.parse

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fake_discord  # noqa: E402

PATHS = ["/v1/status", "/v1/me", "/v1/me/name", "/v1/me/riders", "/v1/me/look", "/v1/names/{s}", "/v1/queue",
         "/v1/lobbies", "/v1/lobbies/{c}/join", "/v1/lobbies/{i}/leave", "/v1/lobbies/{i}/ready",
         "/v1/lobbies/{i}/settings", "/v1/lobbies/{i}/kick", "/v1/lobbies/{i}/start", "/v1/lobbies/{i}/end",
         "/v1/lobbies/{i}/look", "/v1/races/{i}/vote", "/v1/races/{i}/results", "/v1/races/{i}/rejoin",
         "/v1/auth/device", "/v1/auth/device/token", "/v1/auth/refresh", "/v1/auth/logout", "/v1/auth/dev",
         "/v1/crash", "/v1/events", "/device", "/auth/discord/callback", "/auth/invite", "/", "/v1", "/v1/../etc",
         "/v1/records", "/v1/records/{s}", "/v1/records/race-ara1", "/v1/me/records"]     # (round LB1)
KEYS = ["name", "provider", "device_code", "refresh", "ready", "again", "member", "mode", "format", "rider", "event",
        "visibility", "region", "empty_slots", "riders", "looks", "cosmetics", "settings", "track", "rules", "text",
        "kind", "pack", "location", "engine", "title", "heats", "contact", "start", "session", "finish", "junk"]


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
         "device_code": lambda r: "x", "refresh": lambda r: "y", "provider": lambda r: r.choice(["discord", "email"])}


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


def raw_request(port, method, path, body=b"", headers=None, cl=None, timeout=5.0):
    """One request on a fresh socket. @return the status (int), or a word: timeout, reset, closed"""
    h = {"Host": "127.0.0.1", "Connection": "close"}
    h.update(headers or {})
    head = f"{method} {path} HTTP/1.1\r\n".encode("utf-8", "surrogateescape")
    if cl is not False:
        h["Content-Length"] = str(len(body) if cl is None else cl)
    for k, v in h.items():
        head += f"{k}: {v}\r\n".encode("latin-1", "replace")
    try:
        with socket.create_connection(("127.0.0.1", port), timeout=timeout) as s:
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
    log = open(os.path.join(tmp, "hub.log"), "w")
    hubp = subprocess.Popen([sys.executable, os.path.join(HERE, "hub_stub.py"), "--alpha", "--exe", exe, "--http",
                             f"127.0.0.1:{port}", "--race-addr", "127.0.0.1", "--race-ports", "47300-47303",
                             "--state", os.path.join(tmp, "state.json"), "--runs", os.path.join(tmp, "runs"),
                             "--crash-dir", os.path.join(tmp, "crash"), "--admin-sock", sock, "--builds", "*",
                             "--data", "*", "--discord-base", base, "--ai-fill", "5", "--max-conns", "64"],
                            env=env, stdout=log, stderr=subprocess.STDOUT)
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
        print(f"hub_fuzz: 2 riders signed in through the fake Discord; {args.n} requests (seed {args.seed})")
        statuses = {}
        t0 = time.time()
        for n in range(args.n):
            method = rng.choice(["GET", "POST", "PUT", "PATCH", "DELETE", "GET", "POST", "OPTIONS", "HEAD", "BREW"])
            path = rng.choice(PATHS).format(s=rng.choice(["Abc", "%00", "x" * 300, "\u00e9"]),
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
    if any(t in text for t in toks) or "fuzz-secret" in text:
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
