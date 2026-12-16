#!/usr/bin/env python3
"""hub_stub.py: a loopback stand-in for SSX 3 Online's service (round H2; docs/online/HUB.md sections 5, 6 and 14).

The /v1 API's first-release calls in memory, for the PC port's online hub (online_hub = http): sign-in (round H5:
the device flow, access / refresh tokens with rotation and revocation, rider names; the rider-name stand-in for tests),
the Riders list and its looks (round H4: each rider's shown bolt ids, PUT /v1/me/look and the lobby's look; every
member's look in lobbies and line-ups), Quick Match (fill to 6, AI riders after a time-out), private lobbies with
codes (ready, start, leave, kick, settings), the results and Quick Match's Race Again vote; pushed events as
server-sent events (GET /v1/events). Each race is real: the stub starts the game's exe as a dedicated race server (as
tools/online/loopback_race.sh does) with a session key made at run time, the descriptor built from the lobby or the
match (humans first, characters by the Riders priority rule, maxed stats; round N8: each human's look of that rider),
and issues each human a real connect token (docs/online/TOKENS.md: token_check.py's issuer and layout). When the
server exits at the race's end its log gives the standings: race.results to the riders, then the lobby's post-race
state or the vote.

Loopback by default (--bind), Python's standard library (plus the `cryptography` package when installed; otherwise
ChaCha20-Poly1305 is done in Python, RFC 8439, checked against it with --self-test). No accounts or data outside this
process: keys and tokens live in the run folder (default %TEMP%/ssx3_hub) and are deleted with each race.

    hub_stub.py --exe SSX3_HOST_EXE [--bind ADDR[,ADDR...]] [--port 47800] [--runs DIR] [--ai-fill 60] [--vote 20]
                [--ctl FILE] [--race-ports 37400] [--server-env K=V ...] [--code CODE] [--track N] [--showoff LOC]
                [--state FILE]
                [--access-ttl 900] [--refresh-ttl 2592000] [--device-ttl 600] [--device-interval 5] [--auto-approve S]
    hub_stub.py --self-test        # the token's AEAD in Python against `cryptography` (where installed)

The exe needs the disc: SSX3_ISO in the environment, or iso_path.txt next to the exe (as play\\ssx3.bat's). --ctl FILE:
the stub stops when FILE says "exit" (and stops its race servers); other lines are commands (round H5): `approve CODE
[IDENTITY]`, `approve all`, `deny CODE`, `revoke NAME|ID|all`, `expire NAME|ID|all`, `end [CODE]` (round OL1b: as
the host's End match in every lobby, or lobby CODE, with a match under way). --code: the first lobby's code
(tests). The sign-in page: http://ADDR:PORT/device on the address the game called (the stand-in for Discord / email:
any identity).
--bind ADDR[,ADDR...] (round XH1; docs/online/SESSION.md section 9.8): the IPv4 addresses the service listens on
(default 127.0.0.1). The first one is the race address: the race servers bind it and race.ready and the connect
tokens name it, so every client must reach it. Two PCs over Tailscale: --bind TAILSCALE_IP,127.0.0.1 (this PC's game
keeps 127.0.0.1, the other PC calls TAILSCALE_IP); never 0.0.0.0, so nothing listens on the LAN or the internet.
--showoff LOC (round OM1a; a test stand-in for round OL1's format picker): every race is a Showoff, the 1v1 trick
format, at SSX 3 location LOC (5-7 Slopestyle, 8-10 Big Air, 11-13 Super Pipe): Quick Match pairs two players (no AI
fill), a lobby starts with exactly two; the results carry the format, both scores, the DNF / AUTO flags and the
outcome (the fields a rating reads; docs/online/MODES_ONLINE.md section 9).
Round OL1b (docs/online/HUB.md section 25): a lobby's settings carry `rules` (format jam / showoff, heats 1-3,
heat_score best / total, race_score points / time, contact 0 / 1, Free Ride's start, session, finish), fitted to the
course's event (rules_fit) and written into the race descriptor (rules_lines): round OL1a's keys are held back and
logged once a server refuses one (server_keys; that server starts again without them); Jam is refused at the start
by a race server before round OM1b (its exe's refusal). Round HB3 (fork issue #82): a Race on the backcountry
(Happiness, Ruthless, The Throne) starts with the drop-in ("dropin 1": MODES_ONLINE.md 16.6) when the race server's
drop-in is HB3's (its exe's DROPIN_MARK) and every human's client is the race server's build (Race.dropin_lines);
always, no switch to turn it off (the user, 2026-12-15). Round HB4 (0.8.3): with a race server of round HB4 (its exe's
DROPIN_HEATS_MARK) and every client on its build, "dropin 2": every heat of the backcountry's Race drops in, and the
Marathon runs too (MODES_ONLINE.md 16.6); with an HB3 server "dropin 1" as before (the Race's first heat only). A
Showoff lobby holds two (a third's join: 409 full); POST /v1/lobbies/{id}/end (the host): the race server's end
command (--end-command, a line of its SSX3_CTL file; exit after --end-grace s), race.results' outcome "ended". Quick
Match takes {mode (0 race, 1 Slopestyle, 2 Big Air, 3 Super Pipe), format} and plays the defaults (rules_default).

Round AH (notes/online/ALPHA.md section 4, HUB.md section 34): --alpha is the alpha hub. HTTP on --http (loopback,
behind Caddy), the races on --race-addr (the public address the tokens name; --race-bind what the servers bind),
--race-ports A-B and --max-races N (past it: "Waiting for a server"). Sign-in is Discord's authorization-code flow
(the identify scope): the /device page sends the browser to Discord, /auth/discord/callback approves the game's code;
DISCORD_CLIENT_ID, DISCORD_CLIENT_SECRET and DISCORD_REDIRECT_URI come from the environment (on the alpha VPS a
root-only systemd EnvironmentFile; never git). A Discord id signs in once an invite code (one-time, made by the admin)
has bound it; any other is refused ("This alpha is invite-only"). Off in alpha mode: /v1/auth/dev, --auto-approve,
`approve`. Every mode: 64 KB bodies (413; /v1/crash 256 KB), typed fields (400), one event stream per account; alpha
mode adds rate limits (per address from Caddy's X-Forwarded-For, and per account), the required --builds / --data,
maintenance, bans, POST /v1/crash (text, 3 a day per account) and an admin socket (--admin-sock; tools/online/
hub_admin.py: invites, accounts, kick, ban, maintenance, max-races, end). --discord-base URL: tests, a fake provider
(tools/online/fake_discord.py). Round DP2: --discord-env - reads Discord's values from the standard input instead (the
alpha VPS's unit hands the container /etc/ssx3/discord.env there, so no process's environment holds them), and the
alpha hub's process is not dumpable (its memory and /proc/PID/environ closed to the race servers, its own uid).

Round LB2 (fork issue #20; docs/online/HUB.md section 40): the website's internal API, `/i/v1/...` on a Unix socket
(--internal-sock PATH; 0660, its folder's group), its bearer secret the SSX3_INTERNAL_SECRET line of
--internal-secret FILE|- (default: the standard input, read once with --discord-env -); writes only with
--internal-writes. --fixture DIR writes the website's deterministic test data and exits. With --internal-sock, --exe
may be left out (a hub that runs no races); --port 0 takes a free port.

Round SJ (docs/online/HUB.md section 43): who a race holds is one table, LINEUPS, the twin of the race server's
(pc/net/format.cpp kLineups): a private lobby starts a Race (AI riders or none), Free Ride and every Jam with one
human; Showoff takes exactly two. A lobby's start that the race server would refuse is refused first, in the player's
words (lineup_problem); a race server's own refusal reaches the game as race.results' optional `reason`.
"""
import argparse
import base64
import collections
import hashlib
import hmac
import html
import http.server
import ipaddress
import json
import math
import os
import queue
import random
import re
import secrets
import select
import shutil
import signal
import socket
import socketserver
import stat
import struct
import subprocess
import sys
import tempfile
import threading
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request

try:
    from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305 as _Crypto
except ImportError:
    _Crypto = None

# ---- connect tokens (docs/online/TOKENS.md; the layout of tools/online/token_check.py's issue) ----------------------

MAGIC = b"SSX3TOK1"
PROTOCOL_ID = 0x0000000133585353          # pc/net/secure.h kSecProtocolId
VERSION = 1
TOKEN_BYTES = 308
PRIV_PLAIN = 128
MAX_ADDRS = 4
M32 = 0xFFFFFFFF


def _rotl(v, n):
    return ((v << n) & M32) | (v >> (32 - n))


def _rounds(s, double_rounds=10):
    def qr(a, b, c, d):
        s[a] = (s[a] + s[b]) & M32
        s[d] = _rotl(s[d] ^ s[a], 16)
        s[c] = (s[c] + s[d]) & M32
        s[b] = _rotl(s[b] ^ s[c], 12)
        s[a] = (s[a] + s[b]) & M32
        s[d] = _rotl(s[d] ^ s[a], 8)
        s[c] = (s[c] + s[d]) & M32
        s[b] = _rotl(s[b] ^ s[c], 7)
    for _ in range(double_rounds):
        qr(0, 4, 8, 12), qr(1, 5, 9, 13), qr(2, 6, 10, 14), qr(3, 7, 11, 15)
        qr(0, 5, 10, 15), qr(1, 6, 11, 12), qr(2, 7, 8, 13), qr(3, 4, 9, 14)


def hchacha20(key, nonce16):
    """HChaCha20 (draft-irtf-cfrg-xchacha 2.2), as token_check.py's."""
    s = list(struct.unpack("<4I", b"expand 32-byte k")) + list(struct.unpack("<8I", key)) \
        + list(struct.unpack("<4I", nonce16))
    _rounds(s)
    return struct.pack("<8I", *(s[0:4] + s[12:16]))


def _chacha_block(key, counter, nonce12):
    init = list(struct.unpack("<4I", b"expand 32-byte k")) + list(struct.unpack("<8I", key)) + [counter] \
        + list(struct.unpack("<3I", nonce12))
    s = list(init)
    _rounds(s)
    return struct.pack("<16I", *[(a + b) & M32 for a, b in zip(s, init)])


def _poly1305(key32, msg):
    r = int.from_bytes(key32[:16], "little") & 0x0ffffffc0ffffffc0ffffffc0fffffff
    s = int.from_bytes(key32[16:], "little")
    p, acc = (1 << 130) - 5, 0
    for i in range(0, len(msg), 16):
        acc = (acc + int.from_bytes(msg[i:i + 16] + b"\x01", "little")) * r % p
    return ((acc + s) & ((1 << 128) - 1)).to_bytes(16, "little")


def aead_encrypt_py(key, nonce12, plain, ad):
    """ChaCha20-Poly1305 (RFC 8439 section 2.8) in Python."""
    out = bytearray()
    for i in range(0, len(plain), 64):
        ks = _chacha_block(key, 1 + i // 64, nonce12)
        out += bytes(a ^ b for a, b in zip(plain[i:i + 64], ks))
    pad = lambda b: b + b"\0" * (-len(b) % 16)
    mac = pad(ad) + pad(bytes(out)) + struct.pack("<QQ", len(ad), len(out))
    return bytes(out) + _poly1305(_chacha_block(key, 0, nonce12)[:32], mac)


def aead_encrypt(key, nonce12, plain, ad):
    if _Crypto is not None:
        return _Crypto(key).encrypt(nonce12, plain, ad)
    return aead_encrypt_py(key, nonce12, plain, ad)


def _addr_bytes(text):
    host, port = text.rsplit(":", 1)
    a = [int(x) for x in host.split(".")]
    return struct.pack("<IH", (a[0] << 24) | (a[1] << 16) | (a[2] << 8) | a[3], int(port))


def issue_token(key, race, servers, slot, player, expire, now=None, rand=os.urandom):
    """A 308-byte connect token: token_check.py's issue() (XChaCha20-Poly1305 over the private part)."""
    now = int(time.time()) if now is None else now
    expiry = now + expire
    keys, nonce, tid = rand(64), rand(24), rand(8)
    addrs = b"".join(_addr_bytes(s) for s in servers).ljust(6 * MAX_ADDRS, b"\0")
    plain = (tid + struct.pack("<QQ", player, race) + bytes([slot, 0, len(servers), 0]) + addrs + keys) \
        .ljust(PRIV_PLAIN, b"\0")
    ad = MAGIC + struct.pack("<QQ", PROTOCOL_ID, expiry)
    sealed = aead_encrypt(hchacha20(key, nonce[:16]), b"\0\0\0\0" + nonce[16:], plain, ad)
    t = (MAGIC + struct.pack("<QQQ", PROTOCOL_ID, now, expiry) + nonce + sealed
         + bytes([len(servers), slot, 0, VERSION]) + addrs + keys + struct.pack("<QQ", race, player))
    assert len(t) == TOKEN_BYTES
    return t


def self_test():
    # RFC 8439 section 2.8.2's test vector, then the Python AEAD against the cryptography package on random inputs
    key = bytes(range(0x80, 0xa0))
    nonce = bytes.fromhex("070000004041424344454647")
    ad = bytes.fromhex("50515253c0c1c2c3c4c5c6c7")
    plain = (b"Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, "
             b"sunscreen would be it.")
    tag = aead_encrypt_py(key, nonce, plain, ad)[-16:]
    ok = tag.hex() == "1ae10b594f09e26a7e902ecbd0600691"
    print(f"RFC 8439 2.8.2 tag: {'OK' if ok else 'WRONG ' + tag.hex()}")
    if _Crypto is None:
        print("cryptography not installed here: the comparison runs where it is (WSL)")
        return 0 if ok else 1
    for i in range(200):
        k, n, p, a = os.urandom(32), os.urandom(12), os.urandom(i % 150), os.urandom(i % 40)
        if aead_encrypt_py(k, n, p, a) != _Crypto(k).encrypt(n, p, a):
            print(f"case {i}: the Python AEAD differs from cryptography's")
            return 1
    print("200 random cases: the Python AEAD equals cryptography's ChaCha20Poly1305")
    return 0 if ok else 1


def auth_self_test():
    """Round H5: the sign-in calls end to end on a loopback port of this process (in memory; no --state)."""
    import io
    import urllib.request
    ARGS.state, ARGS.builds, ARGS.data = None, "", ""
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    httpd.daemon_threads = True
    S.port = hport = httpd.server_address[1]
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    out, real = io.StringIO(), sys.stdout
    secrets_seen, fails = [], []

    def call(method, path, body=None, token="", form=None):
        data = json.dumps(body).encode() if body is not None else None
        headers = {"Content-Type": "application/json"} if body is not None else {}
        if form is not None:
            data, headers = urllib.parse.urlencode(form).encode(), {}
        if token:
            headers["Authorization"] = "Bearer " + token
        req = urllib.request.Request(f"http://127.0.0.1:{S.port}{path}", data=data, method=method, headers=headers)
        try:
            with urllib.request.urlopen(req, timeout=5) as r:
                st, raw = r.status, r.read()
        except urllib.error.HTTPError as e:
            st, raw = e.code, e.read()
        try:
            obj = json.loads(raw)
        except ValueError:
            obj = {"html": raw.decode(errors="replace")}
        for k in ("access", "refresh", "device_code"):
            if isinstance(obj, dict) and obj.get(k):
                secrets_seen.append(obj[k])
        return st, obj

    def check(what, cond):
        if not cond:
            fails.append(what)

    def sign_in(identity, approve_by_page=False):
        st, d = call("POST", "/v1/auth/device", {"provider": "email"})
        check("device: the page on the address called", d.get("verify_url") == f"http://127.0.0.1:{hport}/device")
        check("device: 200 and a code", st == 200 and re.fullmatch(r"[B-Z]{4}-[B-Z]{4}", d.get("user_code", "")))
        st, t = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
        check("device: pending 428", st == 428 and t.get("error") == "authorization_pending")
        if approve_by_page:
            st, pg = call("POST", "/device", form={"code": d["user_code"].lower(), "identity": identity,
                                                  "action": "approve"})
            check("page: approved", st == 200 and "Go back to the game" in pg.get("html", ""))
        else:
            with LOCK:
                check("ctl approve", ctl_command(f"approve {d['user_code']} {identity}").startswith("approve: Signed"))
        st, t = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
        check("device: tokens", st == 200 and t.get("access") and t.get("refresh"))
        st2, _ = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
        check("device: a code signs in once", st2 == 410)
        return t

    sys.stdout = out
    try:
        st, pg = call("GET", "/device?code=BCDF-GHJK")
        check("page: GET", st == 200 and 'value="BCDF-GHJK"' in pg.get("html", ""))
        a = sign_in("tester-a", approve_by_page=True)
        check("a: name not set", a["me"]["name_set"] is False and a["me"]["name"] == "")
        st, r = call("POST", "/v1/queue", {}, a["access"])
        check("a: no queue without a name", st == 403 and r.get("error") == "name_required")
        for bad, word in (("ab", "name_invalid"), ("thirteenchars", "name_invalid"), ("bad name", "name_invalid"),
                          ("_lead", "name_invalid"), ("Zoe", "name_reserved"), ("Rider1042", "name_reserved"),
                          ("SuperAdmin", "name_reserved")):
            st, r = call("GET", "/v1/names/" + urllib.parse.quote(bad), token=a["access"])
            check(f"name {bad!r}: {word}", st == 400 and r.get("error") == word)
        check("name free", call("GET", "/v1/names/Tester-1", token=a["access"])[0] == 200)
        st, r = call("PUT", "/v1/me/name", {"name": "Tester-1"}, a["access"])
        check("a: named", st == 200 and r["me"]["name"] == "Tester-1" and r["me"]["name_set"])
        check("a: cooldown", call("PUT", "/v1/me/name", {"name": "Tester-2"}, a["access"])[0] == 429)
        b = sign_in("tester-b")
        st, r = call("GET", "/v1/names/TESTER-1", token=b["access"])
        sug = r.get("suggestions", [])
        check("b: taken (any case), 3 free suggestions", st == 409 and r.get("error") == "name_taken" and len(sug) == 3
              and all(not name_problem(s) and not name_owner(s) for s in sug))
        check("b: the taken name refused", call("PUT", "/v1/me/name", {"name": "tester-1"}, b["access"])[0] == 409)
        check("b: named", call("PUT", "/v1/me/name", {"name": sug[0]}, b["access"])[0] == 200)
        a2 = sign_in("Tester-A")                                  # the same identity (any case): the same account
        check("same identity, same account", a2["me"]["id"] == a["me"]["id"] and a2["me"]["name"] == "Tester-1")
        # refresh rotation: the old token is spent; the newest spent one within the grace gives a new pair; an older
        # spent one revokes the family
        st, r1 = call("POST", "/v1/auth/refresh", {"refresh": a["refresh"]})
        check("refresh: rotated", st == 200 and r1["refresh"] != a["refresh"] and r1["access"] != a["access"])
        st, r2 = call("POST", "/v1/auth/refresh", {"refresh": r1["refresh"]})
        check("refresh again", st == 200)
        st, r3 = call("POST", "/v1/auth/refresh", {"refresh": r1["refresh"]})
        check("the newest spent one within the grace", st == 200)
        st, r = call("POST", "/v1/auth/refresh", {"refresh": a["refresh"]})
        check("an older spent one: 401", st == 401)
        check("... and the family is revoked", call("POST", "/v1/auth/refresh", {"refresh": r3["refresh"]})[0] == 401)
        check("... with its access tokens", call("GET", "/v1/me", token=r3["access"])[0] == 401)
        check("another sign-in of the account lives", call("GET", "/v1/me", token=a2["access"])[0] == 200)
        # logout
        check("logout", call("POST", "/v1/auth/logout", {"refresh": b["refresh"]}, b["access"])[0] == 200)
        check("logged out: refresh 401", call("POST", "/v1/auth/refresh", {"refresh": b["refresh"]})[0] == 401)
        check("logged out: access 401", call("GET", "/v1/me", token=b["access"])[0] == 401)
        # expire and revoke by the --ctl commands
        with LOCK:
            ctl_command("expire Tester-1")
        st, r = call("POST", "/v1/auth/refresh", {"refresh": a2["refresh"]})
        check("expired: 401 with the words", st == 401 and "expired" in r.get("message", ""))
        c = sign_in("tester-c")
        call("PUT", "/v1/me/name", {"name": "Tester-C"}, c["access"])
        with LOCK:
            check("revoke", ctl_command("revoke tester-c") == "revoke: Tester-C")
        check("revoked: access 401", call("GET", "/v1/me", token=c["access"])[0] == 401)
        check("revoked: refresh 401", call("POST", "/v1/auth/refresh", {"refresh": c["refresh"]})[0] == 401)
        # decline and expiry
        st, d = call("POST", "/v1/auth/device", {"provider": "discord"})
        with LOCK:
            approve(d["user_code"], deny=True)
        check("declined: 403", call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})[1].get(
            "error") == "access_denied")
        ARGS.device_ttl = 0.0
        st, d = call("POST", "/v1/auth/device", {"provider": "discord"})
        check("expired code: 410", call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})[0] == 410)
        check("the dev sign-in cannot take a signed-in name",
              call("POST", "/v1/auth/dev", {"name": "Tester-1"})[0] == 409)
        check("the dev sign-in still works", call("POST", "/v1/auth/dev", {"name": "devtest"})[0] == 200)
        # round OL1b: a lobby's rules (fitted to the event), Showoff's two riders, the host's calls
        tok = [call("POST", "/v1/auth/dev", {"name": n})[1].get("access", "") for n in ("rulesA", "rulesB", "rulesC")]
        big = {"pack": -1, "location": 8, "engine": "", "title": "", "mode": 2}
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": big}}, tok[0])
        lb = d.get("lobby", {})
        lid, code = lb.get("id"), lb.get("code", "")
        check("rules: a new Big Air lobby has Big Air's defaults (Jam, 2 heats, best, contact off)",
              st == 200 and lb.get("settings", {}).get("rules") == rules_default("bigair"))
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": big, "rules": {"format": "showoff",
                                                                                     "heats": 3, "contact": 1}}, tok[0])
        r = d.get("lobby", {}).get("settings", {}).get("rules", {})
        check("rules: Showoff over 3 heats", st == 200 and r.get("format") == "showoff" and r.get("heats") == 3)
        check("rules: a member cannot set them",
              call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {}}, tok[1])[0] == 409)
        check("rules: a second rider joins the Showoff", call("POST", f"/v1/lobbies/{code}/join", {}, tok[1])[0] == 200)
        st, d = call("POST", f"/v1/lobbies/{code}/join", {}, tok[2])
        check("rules: a third rider cannot join a Showoff (409 full)", st == 409 and d.get("error") == "full")
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {"format": "jam", "heats": 9}}, tok[0])
        r = d.get("lobby", {}).get("settings", {}).get("rules", {})
        check("rules: heats kept to 1-3", st == 200 and r.get("heats") == 3 and r.get("format") == "jam")
        check("rules: the third joins the Jam", call("POST", f"/v1/lobbies/{code}/join", {}, tok[2])[0] == 200)
        check("rules: Showoff refused with three riders", call("PATCH", f"/v1/lobbies/{lid}/settings",
                                                              {"rules": {"format": "showoff"}}, tok[0])[0] == 409)
        fr = {"pack": -1, "location": 14, "engine": "", "title": "", "mode": 4}
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": fr, "rules": {"start": 9, "session": 1800,
                                                                                    "finish": 0, "heats": 3}}, tok[0])
        r = d.get("lobby", {}).get("settings", {}).get("rules", {})
        check("rules: Free Ride's start, timer, finish zones (no heats, no format)",
              st == 200 and (r.get("start"), r.get("session"), r.get("finish"), r.get("heats"), r.get("format"))
              == (9, 1800, 0, 1, ""))
        check("rules: Free Ride's lines", rules_lines(r, "freeride") == ["freeride 1", "start 9", "session 1800",
                                                                           "finish 0"])
        check("rules: a race's lines", rules_lines(rules_fit({"heats": 2, "race_score": "time"}, "race", 0), "race")
              == ["heats 2", "race_score time", "contact 1"])
        check("rules: a Slopestyle Jam's lines (no contact line: round PM)",
              rules_lines(rules_default("slopestyle"), "slopestyle") == ["format jam", "heats 1", "heat_score best"])
        check("rules: a Jam's contact is always off (round PM, fork issue #50)",
              rules_fit({"format": "jam", "contact": 1}, "bigair", 8)["contact"] == 0
              and rules_fit({"format": "showoff", "contact": 1}, "bigair", 8)["contact"] == 1)
        check("rules: AI riders, a race's only (round PM, fork issue #49)",
              rules_fit({}, "race", 0)["ai"] == 1 and rules_fit({"ai": 0}, "race", 0)["ai"] == 0
              and rules_fit({"ai": 1}, "bigair", 8)["ai"] == 0 and rules_fit({"ai": 1}, "peakrace", 15)["ai"] == 0
              and rules_log(rules_fit({"ai": 0}, "race", 0), "race")[-1] == "AI riders off")
        check("rules: AI riders off by default on the backcountry's Race, the host's ai kept (round HUI, fork #83)",
              [rules_fit({}, "race", x)["ai"] for x in (0, 7, 14, 15, 16, 22)] == [1, 1, 0, 0, 0, 1]
              and rules_fit({"ai": 1}, "race", 16)["ai"] == 1 and rules_fit({"ai": 0}, "race", 0)["ai"] == 0
              and rules_default("race", location=15)["ai"] == 0 and rules_default("race")["ai"] == 1
              and preset_settings("bcrace")["rules"]["ai"] == 0
              and preset_settings("event=race/loc=14/ai=1")["rules"]["ai"] == 1)
        # round HL2: an event only on its own courses; the presets; the race server's check on a descriptor
        m2m = {"pack": -1, "location": 10, "engine": "", "title": "Much-2-Much", "mode": 0}
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": m2m, "event": "race"}, tok[0])
        check("courses: a Race on Much-2-Much (Big Air's) refused (409, the reason)",
              st == 409 and "doesn't run on Much-2-Much" in d.get("message", ""))
        check("courses: the lobby kept its Free Ride", S.lobbies[code].settings["track"]["location"] == 14)
        for bad, word in (({"pack": 0, "location": 0, "engine": "x", "title": "", "mode": 0}, "Track Packs"),
                          ({"pack": -1, "location": 17, "engine": "", "title": "", "mode": 4}, "not an online"),
                          ({"pack": -1, "location": 99, "engine": "", "title": "", "mode": 0}, "not an online")):
            st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": bad}, tok[0])
            check(f"courses: {word} refused", st == 409 and word in d.get("message", ""))
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": m2m, "event": "bigair"}, tok[0])
        check("courses: Big Air on Much-2-Much taken (event bigair)",
              st == 200 and d.get("lobby", {}).get("settings", {}).get("event") == "bigair")
        def desc(loc, path, ev):
            mode, event = event_codes(ev, loc)
            return f"ssx3race 1\nlocation {loc}\npath {path}\nmode {mode}\nevent {event}\nhumans 1\nriders 1\n" + \
                ("freeride 1\n" if ev == "freeride" else "")
        check("courses: the descriptor check refuses a Race at 10 and Big Air at 0",
              descriptor_problem(desc(10, 2, "race")) and descriptor_problem(desc(0, 2, "bigair")))
        check("courses: the descriptor check takes each event's courses, 22, and path 1's anything",
              not any(descriptor_problem(desc(loc, 0 if e == "freeride" or e in MARATHON else 2, e))
                      for e, locs in EVENT_LOCATIONS.items() for loc in locs + ([] if e in MARATHON else [22]))
              and not descriptor_problem(desc(10, 1, "race")))
        pre = preset_settings("bigair-showoff")
        check("presets: bigair-showoff", pre["track"]["location"] == 8 and pre["rules"]["format"] == "showoff")
        pre = preset_settings("loc=12/format=showoff/heats=3/score=total/contact=0")
        check("presets: keys", (pre["track"]["location"], pre["rules"]["heats"], pre["rules"]["heat_score"],
                                pre["rules"]["contact"]) == (12, 3, "total", 0))
        for spec in ("event=race/loc=10", "loc=17", "colour=red", "event=halfpipe", "event=bcjam/loc=5"):
            try:
                preset_settings(spec)
                check(f"presets: {spec} refused", False)
            except ValueError:
                pass
        # round EV (fork issue #19): the backcountry's three events, by its track's mode
        bc = {"pack": -1, "location": 15, "engine": "", "title": "", "mode": 0}
        check("backcountry: the track's mode names the event (0 Race, 1 Jam, 4 Free Ride; no mode: Free Ride)",
              [track_event(dict(bc, mode=m)) for m in (0, 1, 4)] == ["race", "bcjam", "freeride"]
              and track_event({"pack": -1, "location": 16}) == "freeride")
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(bc, mode=1), "event": "bcjam",
                                                              "rules": {"format": "jam", "heats": 2}}, tok[0])
        r = d.get("lobby", {}).get("settings", {})
        check("backcountry: a Jam on Ruthless taken (event bcjam, Jam, 2 heats)",
              st == 200 and r.get("event") == "bcjam" and r.get("rules", {}).get("format") == "jam"
              and r.get("rules", {}).get("heats") == 2)
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(bc, mode=0), "event": "bcjam"}, tok[0])
        check("backcountry: an event the track's mode does not name refused", st == 409)
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(bc, mode=0), "event": "race"}, tok[0])
        r = d.get("lobby", {}).get("settings", {})
        check("backcountry: a Race on Ruthless taken (race rules: no format)",
              st == 200 and r.get("event") == "race" and r.get("rules", {}).get("format") == "")
        check("backcountry: the descriptor check takes a Race and a Jam at 14-16, not a Jam at 5 or a Race at 17",
              not any(descriptor_problem(desc(loc, 2, e)) for e in ("race", "bcjam") for loc in BACKCOUNTRY)
              and descriptor_problem(desc(5, 2, "bcjam")) and descriptor_problem(desc(17, 2, "race")))
        check("backcountry: the Jam's lines", rules_lines(rules_default("bcjam", "showoff"), "bcjam")
              == ["format showoff", "heats 1", "heat_score best", "contact 1"])
        pre = [preset_settings(x) for x in ("bcrace", "bcjam", "bcjam-showoff", "loc=16")]
        check("backcountry: presets bcrace, bcjam, bcjam-showoff (Happiness), loc=16 (Free Ride)",
              [(x["track"]["location"], track_event(x["track"]), x["rules"]["format"]) for x in pre]
              == [(14, "race", ""), (14, "bcjam", "jam"), (14, "bcjam", "showoff"), (16, "freeride", "")])
        two = [m[0] for m in S.lobbies[code].members][:2]
        port = S.port
        # (round HUI, fork issue #83: the backcountry's Race takes AI riders only when the host turns them on)
        texts = [Race(two, dict(bc, mode=m), None, {"ai": 1} if m == 0 else None).descriptor().splitlines()
                 for m in (0, 1)]
        bcdef = Race(two, dict(bc, mode=0), None).descriptor().splitlines()
        # round PM (fork issue #49): the lobby's AI riders off: no AI in a race's descriptor
        noai = Race(two, dict(bc, mode=0), None, rules_fit({"ai": 0}, "race", 15)).descriptor().splitlines()
        S.next_race, S.port = S.next_race - 4, port     # (not started: no race id or port spent)
        check("AI riders off: a Race's descriptor has no AI (ai 0, riders 2; round PM; round HUI: the backcountry "
              "Race's default)", all("ai 0" in x and "riders 2" in x and "humans 2" in x for x in (noai, bcdef)))
        # round DS: the humans' career uber tricks: an invalid rank is its defaults; "ubers" lines only with a race
        # server that takes them and every human's client having sent its own (a client before DS refuses the key)
        keep, port = (SERVER_KEYS.get("ubers"), [a.ubers for a in two]), S.port
        riders_of({"ubers": [[2, 2, 3, 3, 2, 10], [], [1, 2, 3, 3, 2, 9], [2, 2, 3, 3, 2], [2, 2, 3, 3, 2, 11],
                             [2, 2, 3, True, 2, 9]]}, two[0])
        check("ubers: the riders' body's ranks kept when valid, else the defaults ([])",
              two[0].ubers == [[2, 2, 3, 3, 2, 10], [], [], [], [], []])
        SERVER_KEYS["ubers"], two[0].ubers, two[1].ubers = True, [[2, 2, 3, 3, 2, 10]] * 6, None
        ur = Race(two, dict(bc, mode=0), None)
        lines = [ur.uber_lines()]
        two[1].ubers = [[]] * 6
        lines.append(ur.uber_lines())
        two[1].ubers = [[5, 4, 3, 2, 10, 2]] * 6
        lines.append([x for x in ur.descriptor().splitlines() if x.startswith("ubers")])
        SERVER_KEYS["ubers"] = False
        lines.append(ur.uber_lines())
        S.next_race, S.port = S.next_race - 1, port     # (not started: no race id or port spent)
        SERVER_KEYS["ubers"], (two[0].ubers, two[1].ubers) = keep[0], keep[1]
        check(f"ubers: the descriptor's lines (none while a client sent none, or for the defaults, or for a server "
              f"before DS) {lines}", lines == [[], ["ubers 0 2 2 3 3 2 10"],
                                               ["ubers 0 2 2 3 3 2 10", "ubers 1 5 4 3 2 10 2"], []])
        # round HB3 (fork issue #82): the drop-in start, only on the backcountry's Race, with a race server whose
        # drop-in is HB3's and every human's client on that server's build
        keep, port, sb = dict(SERVER_KEYS), S.port, "0.8.2-alpha+0000ab3c"
        SERVER_KEYS.update(dropin=True, dropin_heats=False, builds={sb})
        builds = [a.build for a in two]
        for a in two:
            a.build = sb

        def key(track, rules=None):
            r = Race(two, track, None, rules)
            S.next_race -= 1
            return [x for x in r.descriptor().splitlines() if x.startswith("dropin")]

        def has(track, rules=None):
            return key(track, rules) == ["dropin 1"]
        got = [has(dict(bc, mode=0)), has(dict(bc, location=14, mode=0)), has(dict(bc, location=16, mode=0)),
               has(dict(bc, mode=1)), has(dict(bc, mode=4)), has(dict(bc, location=0, mode=0)),
               has(dict(bc, mode=0, type="marathon"))]
        two[1].build = "0.8.1-alpha+aac82203"
        got.append(has(dict(bc, mode=0)))
        two[1].build = sb
        SERVER_KEYS["dropin"] = False
        got.append(has(dict(bc, mode=0)))
        check(f"drop-in: dropin 1 on the backcountry's Race (15, 14, 16) only; not a Jam, Free Ride, a front-country "
              f"Race, a Marathon; not with a client of another build or a server without HB3's drop-in "
              f"{got}", got == [True, True, True] + [False] * 6)
        # round HB4 (0.8.3): a race server of round HB4 (DROPIN_HEATS_MARK): "dropin 2" for the backcountry's Race
        # (every heat) and the Marathon runs (Race, Jam, Showoff on each peak), only when every client is its build;
        # 0.8.2's server (HB3's mark alone) keeps "dropin 1" for the Race and none for the Marathon
        sb4 = "0.8.3-alpha+0000ab4c"
        SERVER_KEYS.update(dropin=True, dropin_heats=True, builds={sb4})
        for a in two:
            a.build = sb4
        mt = dict(bc, type="marathon")
        got4 = [key(dict(bc, mode=0)), key(dict(bc, location=14, mode=0), {"heats": 3}),
                key(dict(bc, location=16, mode=0), {"heats": 2})]
        got4 += [key(dict(mt, location=x, mode=m)) for x in (14, 15, 16) for m in (0, 1)]
        got4.append(key(dict(mt, location=14, mode=1, format="showoff")))
        got4 += [key(dict(bc, mode=1)), key(dict(bc, mode=4)), key(dict(bc, location=0, mode=0)),
                 key(dict(mt, mode=4))]
        two[1].build = sb                               # a 0.8.2 client with a 0.8.3 race server: no key
        got4 += [key(dict(bc, mode=0)), key(dict(mt, location=14, mode=0))]
        for a in two:
            a.build = sb
        SERVER_KEYS.update(dropin=True, dropin_heats=False, builds={sb})    # 0.8.2's race server and clients
        got4 += [key(dict(bc, mode=0), {"heats": 3}), key(dict(mt, location=14, mode=0)),
                 key(dict(mt, location=15, mode=1))]
        SERVER_KEYS.clear()
        SERVER_KEYS.update(keep)
        for a, b in zip(two, builds):
            a.build = b
        S.port = port
        want4 = [["dropin 2"]] * 10 + [[]] * 6 + [["dropin 1"], [], []]
        check(f"drop-in (round HB4): dropin 2 on the backcountry's Race (15; 14 of 3 heats; 16 of 2) and each Marathon "
              f"run (Race, Jam on 14, 15, 16; a Showoff) with an HB4 server and clients; none for a Jam, Free Ride, a "
              f"front-country Race, the Marathon's Free Ride, a 0.8.2 client; 0.8.2's server: dropin 1 for the Race "
              f"only {got4}", got4 == want4)
        check("backcountry: a Race's descriptor with AI riders on (path 2, mode 0, event 0, 4 AI) and a Jam's (mode 6, "
              "event 5, no AI)",
              all(x in texts[0] for x in ("location 15", "path 2", "mode 0", "event 0", "ai 4", "riders 6"))
              and all(x in texts[1] for x in ("location 15", "path 2", "mode 6", "event 5", "ai 0", "riders 2")))
        # round FC (fork issue #27): Free Ride on every SSX 3 course, by the course's track mode 4
        crs = {"pack": -1, "location": 8, "engine": "", "title": "", "mode": 4}
        check("courses' Free Ride: mode 4 names it at 0, 5, 8, 11; the courses' own modes their events",
              [track_event(dict(crs, location=x)) for x in (0, 5, 8, 11)] == ["freeride"] * 4
              and [track_event(dict(crs, location=x, mode=m)) for x, m in ((0, 0), (5, 1), (8, 2), (13, 1))]
              == ["race", "slopestyle", "bigair", "superpipe"])
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": crs, "event": "freeride",
                                                              "rules": {"start": 3, "session": 300, "finish": 1}},
                     tok[0])
        r = d.get("lobby", {}).get("settings", {})
        check("courses' Free Ride: taken on Crow's Nest (the start the course's gate: -1; the timer kept)",
              st == 200 and r.get("event") == "freeride" and (r.get("rules", {}).get("start"),
                                                             r.get("rules", {}).get("session")) == (-1, 300))
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {"finish": 0}}, tok[0])
        check("courses' Free Ride: the finish zones switch off on a course too (round FZ, fork issue #80)",
              st == 200 and d.get("lobby", {}).get("settings", {}).get("rules", {}).get("finish") == 0
              and rules_fit({"finish": 0}, "freeride", 15)["finish"] == 0
              and rules_fit({"finish": 0}, "freeride", 22)["finish"] == 0
              and rules_fit({"finish": 1}, "freeride", 8)["finish"] == 1)
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {"finish": 1}}, tok[0])
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(crs, mode=2), "event": "freeride"},
                     tok[0])
        check("courses' Free Ride: refused on a course track whose mode names its own event", st == 409)
        port = S.port
        text = Race([m[0] for m in S.lobbies[code].members][:3], crs, None,
                    rules_fit({"session": 300}, "freeride", 8)).descriptor().splitlines()
        S.next_race, S.port = S.next_race - 1, port     # (not started: no race id or port spent)
        check("courses' Free Ride: the descriptor (path 0, mode 4, event 12, no AI, the gate, the timer)",
              all(x in text for x in ("location 8", "path 0", "mode 4", "event 12", "ai 0", "riders 3",
                                      "freeride 1", "start -1", "session 300", "finish 1")))
        check("courses' Free Ride: the descriptor check takes it at 0-13, not at 99",
              not any(descriptor_problem(desc(loc, 0, "freeride")) for loc in range(14))
              and descriptor_problem(desc(5, 0, "race")) is None and descriptor_problem(desc(99, 0, "freeride")))
        pre = [preset_settings(x) for x in ("freeride-race", "freeride-bigair", "event=freeride/loc=11")]
        check("courses' Free Ride: presets freeride-race (Snow Jam), freeride-bigair, event=freeride/loc=11",
              [(x["track"]["location"], track_event(x["track"]), x["rules"]["start"]) for x in pre]
              == [(0, "freeride", -1), (8, "freeride", -1), (11, "freeride", -1)])
        # round TB (fork issue #26): the track table decides: every row's modes taken, every other mode refused (a
        # lobby of two, so Showoff is open); a track's type; a mode the row lacks (mode_problem); presets' mode=
        tb = [call("POST", "/v1/auth/dev", {"name": n})[1].get("access", "") for n in ("tableA", "tableB")]
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": {"pack": -1, "location": 0}}}, tb[0])
        tlid, tcode = d.get("lobby", {}).get("id"), d.get("lobby", {}).get("code", "")
        check("table: a lobby of two", call("POST", f"/v1/lobbies/{tcode}/join", {}, tb[1])[0] == 200)
        foreign = {"race": "race", "jam": "slopestyle", "showoff": "slopestyle", "freeride": "freeride"}
        took = bad = 0
        for c in COURSES:
            for m in MODES:
                ev = TYPE_EVENTS[c.type].get(m) or foreign[m]
                if ev == foreign[m] and m not in c.modes and c.type == "slopestyle":
                    ev = "bigair"           # (a trick event that is not the course's own)
                t = {"pack": -1, "location": c.location, "engine": "", "title": f"row {c.location}",
                     "mode": pack_mode(ev), "type": c.type}
                st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings",
                             {"track": t, "event": ev, "rules": {"format": "showoff" if m == "showoff" else "jam"}},
                             tb[0])
                got = d.get("lobby", {}).get("settings", {})
                ok = (st == 200 and lobby_mode(got.get("event"), got.get("rules", {}).get("format")) == m
                      and got.get("track", {}).get("type") == c.type) if m in c.modes else st == 409
                took += st == 200
                bad += not ok
        check(f"table: each row's modes taken, the rest refused ({took} taken, {bad} wrong)",
              bad == 0 and took == sum(len(c.modes) for c in COURSES))
        bc14 = {"pack": -1, "location": 14, "engine": "", "title": "Happiness", "mode": 0}
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(bc14, type="slopestyle"),
                                                               "event": "race"}, tb[0])
        check("table: a type with no row there refused (409)", st == 409 and "not a Slopestyle" in d.get("message", ""))
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(bc14, type="nope")}, tb[0])
        check("table: an unknown type refused (400)", st == 400)
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": bc14, "event": "race"}, tb[0])
        check("table: no type (a client before TB): the location's row (backcountry), its Race",
              st == 200 and d.get("lobby", {}).get("settings", {}).get("track", {}).get("type") == "backcountry"
              and d.get("lobby", {}).get("settings", {}).get("event") == "race")
        rb = {"pack": -1, "location": 5, "engine": "", "title": "R&B", "mode": 1, "type": "slopestyle"}
        keep = COURSES[5]
        COURSES[5] = Course(5, "slopestyle", 1, ("jam",))   # (a row with Jam only, for the check)
        try:
            st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings",
                         {"track": rb, "event": "slopestyle", "rules": {"format": "showoff"}}, tb[0])
            check("table: a mode the row lacks refused (Showoff on a Jam-only R&B: 409, the reason)",
                  st == 409 and d.get("message") == "Showoff doesn't run on R&B.")
            st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings",
                         {"track": rb, "event": "slopestyle", "rules": {"format": "jam"}}, tb[0])
            check("table: ... and its Jam taken", st == 200)
        finally:
            COURSES[5] = keep
        pre = [preset_settings(x) for x in ("loc=5/mode=showoff", "loc=14/mode=jam", "loc=14", "loc=10",
                                            "loc=0/mode=freeride")]
        check("table: presets with mode= (R&B Showoff, Happiness Jam, Snow Jam's Free Ride: round FC's); loc=14 Free "
              "Ride, loc=10 Big Air Jam",
              [(x["track"]["location"], track_event(x["track"]), x["rules"]["format"], x["track"]["type"])
               for x in pre] == [(5, "slopestyle", "showoff", "slopestyle"), (14, "bcjam", "jam", "backcountry"),
                                 (14, "freeride", "", "backcountry"), (10, "bigair", "jam", "bigair"),
                                 (0, "freeride", "", "race")])
        for spec in ("loc=0/mode=jam", "loc=5/mode=race", "loc=0/mode=solo"):
            try:
                preset_settings(spec)
                check(f"table: preset {spec} refused", False)
            except ValueError:
                pass
        # round MR (fork issue #24): the Marathon runs (the table's Marathon rows; the lobby of two above)
        mt = {"pack": -1, "location": 15, "engine": "", "title": "Peak 2", "mode": 0, "type": "marathon"}
        check("marathon: a Marathon track's mode names the run (0 Race, 1 Jam / Showoff, 4 Free Ride)",
              [track_event(dict(mt, mode=m)) for m in (0, 1, 4)] == ["peakrace", "peakjam", "freeride"])
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, mode=0), "event": "peakrace",
                                                               "rules": {"heats": 3}}, tb[0])
        r = d.get("lobby", {}).get("settings", {})
        check("marathon: a Marathon Race from Ruthless taken (one heat, no format)",
              st == 200 and r.get("event") == "peakrace" and r.get("rules", {}).get("heats") == 1
              and r.get("rules", {}).get("format") == "")
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, mode=1), "event": "peakjam",
                                                               "rules": {"format": "showoff", "heats": 2}}, tb[0])
        r = d.get("lobby", {}).get("settings", {})
        check("marathon: a Marathon Showoff from Ruthless taken (one heat); the rules' lines",
              st == 200 and r.get("event") == "peakjam" and r.get("rules", {}).get("format") == "showoff"
              and r.get("rules", {}).get("heats") == 1
              and rules_lines(r.get("rules", {}), "peakjam") == ["format showoff", "heats 1", "heat_score best",
                                                                 "contact 1"]
              and rules_lines(rules_fit({}, "peakrace", 15), "peakrace") == ["heats 1", "contact 1"])
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, mode=0), "event": "peakjam"}, tb[0])
        st2, _ = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, location=5), "event": "peakrace"},
                      tb[0])
        check("marathon: a run the track's mode does not name, and a Marathon track at 5, refused",
              st == 409 and st2 == 409)
        pre = [preset_settings(x) for x in ("peak1race", "peak2race", "allpeaksjam", "peak1showoff")]
        check("marathon: presets peak1race, peak2race, allpeaksjam, peak1showoff",
              [(x["track"]["location"], x["track"]["type"], track_event(x["track"]), x["rules"]["format"])
               for x in pre] == [(14, "marathon", "peakrace", ""), (15, "marathon", "peakrace", ""),
                                 (16, "marathon", "peakjam", "jam"), (14, "marathon", "peakjam", "showoff")])
        port = S.port
        two = [m[0] for m in S.lobbies[tcode].members][:2]
        runs = [Race(two, dict(mt, mode=m), None) for m in (0, 1)]
        texts = [r.descriptor().splitlines() for r in runs]
        S.next_race, S.port = S.next_race - 2, port     # (not started: no race id or port spent)
        check("marathon: the race server's limit is the run's clock and 10 min (Peak 2 Race 55, Peak 2 Jam 22); every "
              "run has its clock (round MH)",
              [r.limit_minutes() for r in runs] == [55.0, 22.0]
              and set(MARATHON_CLOCK) == {(e, loc) for e in MARATHON for loc in BACKCOUNTRY})
        check("marathon: a Race's descriptor (path 0, mode 5, event 7, no AI) and a Jam's (mode 6, event 10)",
              all(x in texts[0] for x in ("location 15", "path 0", "mode 5", "event 7", "ai 0", "riders 2"))
              and all(x in texts[1] for x in ("location 15", "path 0", "mode 6", "event 10", "ai 0", "riders 2")))
        check("marathon: the descriptor check takes each run at its start, refuses another start, AI, heats, path 2",
              not any(descriptor_problem(desc(loc, 0, e)) for e in MARATHON for loc in BACKCOUNTRY)
              and descriptor_problem(desc(14, 0, "peakrace").replace("event 6", "event 7"))
              and descriptor_problem(desc(14, 0, "peakrace") + "ai 2\n")
              and descriptor_problem(desc(16, 0, "peakjam") + "heats 2\n")
              and descriptor_problem(desc(14, 2, "peakrace")))
        # round SJ: one human, every format a private lobby offers: the start is refused only where the race server
        # would refuse it (Showoff), in the player's words; else it reaches the race server (503: no --exe here)
        keys = dict(SERVER_KEYS)
        SERVER_KEYS.update(ol1a=True, jam=True, jam_two=False)     # (a race server of round SJ)
        solo = call("POST", "/v1/auth/dev", {"name": "soloA"})[1].get("access", "")
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": {"pack": -1, "location": 0}}}, solo)
        slid, scode = d.get("lobby", {}).get("id"), d.get("lobby", {}).get("code", "")
        refuse = "Showoff is a 1v1: exactly 2 riders."
        took, wrong = 0, []
        for spec, want in (("race", None), ("loc=0/ai=0", None), ("bcrace", None), ("freeride", None),
                           ("freeride-race", None), ("freeride-bigair", None), ("slopestyle", None), ("bigair", None),
                           ("superpipe", None), ("bcjam", None), ("peak1race", None), ("peak2race", None),
                           ("allpeaksrace", None), ("peak1jam", None), ("peak2jam", None), ("allpeaksjam", None),
                           ("loc=16", None), ("slopestyle-showoff", refuse), ("bigair-showoff", refuse),
                           ("superpipe-showoff", refuse), ("bcjam-showoff", refuse), ("peak1showoff", refuse)):
            pre = preset_settings(spec)
            st1, _ = call("PATCH", f"/v1/lobbies/{slid}/settings", {"track": pre["track"], "rules": pre["rules"],
                                                                    "event": track_event(pre["track"])}, solo)
            call("POST", f"/v1/lobbies/{slid}/ready", {"ready": True}, solo)
            st, d = call("POST", f"/v1/lobbies/{slid}/start", {}, solo)
            lb1 = S.lobbies[scode]
            port = S.port
            r1 = Race([lb1.members[0][0]], lb1.settings["track"], lb1, lb1.settings["rules"])
            S.next_race, S.port = S.next_race - 1, port     # (not started: no race id or port spent)
            dp = descriptor_problem(r1.descriptor())
            ok = st1 == 200 and ((st == 503 and d.get("error") == "no_server" and dp is None) if want is None
                                 else (st == 409 and d.get("message") == want and dp is not None
                                       and "takes exactly 2 humans" in dp))
            took += ok and want is None
            if not ok:
                wrong.append(f"{spec}: {st1} {st} {d.get('message')} / {dp}")
        check(f"solo: Race (AI on, off), Free Ride, every Jam (Marathon's too) start alone; every Showoff refused in "
              f"words ({took} taken; wrong: {'; '.join(wrong) or 'none'})", not wrong and took == 17)
        # one table: the race server's kLineups (pc/net/format.cpp, beside this file in the fork) has LINEUPS' rows
        src = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "pc", "net", "format.cpp")
        if os.path.exists(src):
            m = re.search(r"const Lineup kLineups\[\] = \{(.*?)\n\};", open(src, encoding="utf-8").read(), re.S)
            rows = [(f, int(lo), int(hi), int(ai)) for f, lo, hi, ai in
                    re.findall(r"\{kPcRaceFormat(\w+),\s*(\d+),\s*(\d+),\s*(\d)\}", m.group(1) if m else "")]
            mine = [(f.capitalize() or "None", lo, hi, int(ai)) for f, (lo, hi, ai, _) in LINEUPS.items()]
            check(f"lineups: the race server's table equals the hub's ({rows} / {mine})", rows == mine)
        else:
            print(f"lineups: no {src} here (not the fork's tree): the comparison with the server's table is skipped")
        check("lineups: Quick Match's Jam still waits for two, its Showoff pairs two",
              LINEUPS["jam"][3] == 2 and LINEUPS["showoff"][3] == 2 and LINEUPS[""][3] == 1)
        SERVER_KEYS["jam_two"] = True       # a race server before round SJ: its Jam 2-6 only
        jam1 = desc(6, 2, "slopestyle") + "format jam\n"
        check("lineups: an older race server's Jam: 2-6 (the start's words, its descriptor refused)",
              lineup_problem("jam", 1) == "Jam takes 2-6 riders on this race server."
              and lineup_problem("jam", 2) is None and descriptor_problem(jam1))
        SERVER_KEYS.clear()
        SERVER_KEYS.update(keys)
        check("lineups: the descriptor check: a Jam of 1 and 6, not 7 or with AI; Showoff of 2 only",
              descriptor_problem(jam1) is None and descriptor_problem(jam1 + "humans 6\nriders 6\n") is None
              and descriptor_problem(jam1 + "humans 7\nriders 7\n")
              and descriptor_problem(jam1 + "ai 1\nriders 2\n")
              and descriptor_problem(desc(6, 2, "slopestyle") + "format showoff\nhumans 2\nriders 2\n") is None
              and descriptor_problem(desc(6, 2, "slopestyle") + "format showoff\n"))
        check("lineups: a race server's refusal in words (race.results' reason)",
              refusal_words("format jam takes 2-6 humans and no AI (humans 1, ai 0, mission 0, riders 1)")
              == "The race server can't run this race: Jam needs 2-6 riders there."
              and refusal_words("format showoff takes exactly 2 humans and no AI (humans 1, ai 0)")
              == refusal_words("format showoff is a 1v1: exactly 2 humans and no AI (humans 1)")
              == "The race server can't run this race: Showoff is a 1v1, exactly 2 riders."
              and refusal_words("format jam: location 3 is not a Slopestyle course")
              == "The race server can't run this race with these settings."
              and all(len(refusal_words(x)) < 96 for x in ("format jam takes 2-6 humans", "format showoff takes "
                                                           "exactly 2 humans", "x")))
        call("POST", f"/v1/lobbies/{slid}/leave", {}, solo)
        # six humans: the descriptor every member gets carries the lobby's rules (the text only: no server started)
        six = [call("POST", "/v1/auth/dev", {"name": f"six{i}"})[1].get("access", "") for i in range(6)]
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": {"pack": -1, "location": 2, "engine": "",
                                                                    "title": "", "mode": 0},
                                                          "rules": {"heats": 3, "race_score": "time", "contact": 0}}},
                     six[0])
        code6 = d.get("lobby", {}).get("code", "")
        joined = [call("POST", f"/v1/lobbies/{code6}/join", {}, k)[0] for k in six[1:]]
        lb6 = S.lobbies.get(code6)
        ok = st == 200 and joined == [200] * 5 and lb6 is not None and len(lb6.members) == 6
        if ok:
            port = S.port
            race6 = Race([m[0] for m in lb6.members], lb6.settings["track"], lb6, lb6.settings["rules"])
            S.next_race, S.port = S.next_race - 1, port     # (not started: no race id or port spent)
            text = race6.descriptor().splitlines()
            ok = "humans 6" in text and "ai 0" in text and "riders 6" in text and \
                all(x in text or not SERVER_KEYS.get("ol1a") for x in ("heats 3", "race_score time", "contact 0"))
        check("rules: six humans' race descriptor carries the lobby's rules", ok)
        check("end: refused with no match under way", call("POST", f"/v1/lobbies/{lid}/end", {}, tok[0])[0] == 409)
        check("end: refused for a member", call("POST", f"/v1/lobbies/{lid}/end", {}, tok[1])[0] == 409)
    finally:
        sys.stdout = real
        httpd.shutdown()
    logged = out.getvalue()
    check("no token in the log", not any(s in logged for s in secrets_seen))
    for f in fails:
        print("auth self-test FAILED:", f)
    print(f"auth self-test: {'OK' if not fails else 'FAILED'} ({len(secrets_seen)} tokens issued, none logged)")
    return 1 if fails else 0


def tracks_self_test():
    """Round TB (fork issue #26): the track table against the client's, pc/hub/hubtracks.cpp (when the fork's tree is
    beside this script: tools/online/../../pc/hub): the same rows in the same order (location, type, peak, modes,
    title), the same types in the same order with the same event per mode and the same default mode."""
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "pc", "hub", "hubtracks.cpp")
    if not os.path.exists(path):
        print("tracks self-test: no pc/hub/hubtracks.cpp beside this script: the client's table not compared")
        return 0
    text = open(path, encoding="utf-8", errors="replace").read()
    bits = {"kRace": "race", "kJam": "jam", "kShowoff": "showoff", "kFreeRide": "freeride"}
    events = {"-1": None, "kPcHubEventRace": "race", "kPcHubEventSlopestyle": "slopestyle",
              "kPcHubEventBigAir": "bigair", "kPcHubEventSuperPipe": "superpipe", "kPcHubEventFreeRide": "freeride",
              "kPcHubEventBackcountryJam": "bcjam", "kPcHubEventMarathonRace": "peakrace",
              "kPcHubEventMarathonJam": "peakjam"}      # (a new event: add its PcHubEventKind here)
    fails = []
    rows = []
    for loc, typ, peak, modes, title in re.findall(r'^\s*\{(\d+), kPcHubType(\w+), (\d+), ([\w |]+), (0|"[^"]*")\},',
                                                   text, re.M):
        names = [x.strip() for x in modes.split("|") if x.strip() != "0"]
        if any(x not in bits for x in names):
            fails.append(f"row {loc}: modes {modes!r}")
        offered = [bits.get(x) for x in names]
        rows.append(Course(int(loc), typ.lower(), int(peak), tuple(m for m in MODES if m in offered),
                           None if title == "0" else title.strip('"')))
    want = [Course(c.location, c.type, c.peak, tuple(m for m in MODES if m in c.modes), c.title) for c in COURSES]
    for i in range(max(len(rows), len(want))):
        a, b = rows[i] if i < len(rows) else None, want[i] if i < len(want) else None
        if a != b:
            fails.append(f"row {i}: the client's {a}, the stub's {b}")
    types = re.findall(r'\{"([^"]+)", "(\w+)", kPcHubMode(\w+),\s*\{([^}]*)\}\}', text)
    if [t[1] for t in types] != list(TYPES):
        fails.append(f"the types differ: client {[t[1] for t in types]}, the stub's {list(TYPES)}")
    for name, key, default, evs in types:
        ev = [events.get(x.strip(), "?" + x.strip()) for x in evs.split(",")]
        mine = [TYPE_EVENTS.get(key, {}).get(m) for m in MODES]
        if ev != mine:
            fails.append(f"type {key}: the client's events {ev}, the stub's {mine}")
        if {"Race": "race", "Jam": "jam", "Showoff": "showoff", "FreeRide": "freeride"}.get(default) != \
                TYPE_DEFAULT.get(key):
            fails.append(f"type {key}: the client's default mode {default}, the stub's {TYPE_DEFAULT.get(key)}")
        if TYPE_NAMES.get(key) != name:
            fails.append(f"type {key}: the client's name {name!r}, the stub's {TYPE_NAMES.get(key)!r}")
    if len(set((c.location, c.type) for c in COURSES)) != len(COURSES):
        fails.append("two rows share a location and a type")
    for f in fails:
        print("tracks self-test FAILED:", f)
    print(f"tracks self-test: {'OK' if not fails else 'FAILED'} ({len(rows)} rows, {len(types)} types: the client's "
          "pc/hub/hubtracks.cpp and the stub's COURSES agree)" if not fails else "tracks self-test: FAILED")
    return 1 if fails else 0


def presence_self_test():
    """Round HL (fork issues #6, #9): a lobby member whose game closes (its event stream ends) leaves after
    --member-timeout s and the host's part passes on; a restarted game (its first sign-in says boot) loses what it was
    in before at once, except a lobby whose race is under way with it (Rejoin Race), left at the race's end; create and
    join clear a stale membership; the AI riders' characters are all different from the humans' and each other's.
    Round PT (fork issue #54): a lobby's members show the characters its race gives them (lobby_picks)."""
    global S
    import io
    import socket as so
    import types
    S = State()
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.member_timeout = None, "", "", False, 30.0
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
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
            with LOCK:
                if cond():
                    return True
            time.sleep(0.05)
        return False

    sys.stdout = out
    try:
        ta, tb = sign_in("HostA"), sign_in("JoinB")
        a = next(x for x in S.accounts.values() if x.name == "HostA")
        b = next(x for x in S.accounts.values() if x.name == "JoinB")
        sa, sb = stream(ta), stream(tb)
        st, lb = call("POST", "/v1/lobbies", {}, ta)
        code = lb.get("lobby", {}).get("code", "")
        check("create", st == 200 and code)
        check("join", call("POST", f"/v1/lobbies/{code}/join", {}, tb)[0] == 200)
        lobby = S.lobbies.get(code)
        # the host's game closes: its stream ends within about a second; kept until the time-out, then removed
        sa.close()
        check("the closed stream seen", wait(lambda: a.events is None))
        with LOCK:
            presence_sweep(time.monotonic() + 10)
            check("still a member before the time-out", lobby.find(a) is not None)
            presence_sweep(a.seen + 31)
            check("removed after the time-out", lobby.find(a) is None and a.lobby is None)
            check("the host's part passed on", lobby.host is b and code in S.lobbies)
        # the restarted game: signs in (boot) and creates a lobby of its own
        ta = sign_in("HostA")
        sa = stream(ta)
        st, lb2 = call("POST", "/v1/lobbies", {}, ta)
        code2 = lb2.get("lobby", {}).get("code", "")
        check(f"the restarted game creates a lobby ({st})", st == 200 and code2 and code2 != code)
        # JoinB joins it from its old lobby (a stale membership cleared by the join; its old lobby closes, empty)
        check("join from another lobby", call("POST", f"/v1/lobbies/{code2}/join", {}, tb)[0] == 200)
        check("the old lobby closed", code not in S.lobbies and b.lobby is S.lobbies.get(code2))
        # the host restarts before the time-out: its boot sign-in clears the membership at once
        lobby2 = S.lobbies[code2]
        sign_in("HostA")
        with LOCK:
            check("boot: the membership from before cleared", a.lobby is None and lobby2.find(a) is None)
            check("boot: the host's part passed on", lobby2.host is b)
        # a test sign-in again without boot (a renewal) keeps the lobby
        ta = sign_in("HostA")
        call("POST", f"/v1/lobbies/{code2}/join", {}, ta)
        sign_in("HostA", boot=False)
        with LOCK:
            check("no boot: kept", a.lobby is lobby2)
            # mid-race: never removed while the lobby's race runs; a boot keeps it for Rejoin Race
            lobby2.race = types.SimpleNamespace(humans=[b, a])
            presence_sweep(time.monotonic() + 3600)
            check("mid-race: kept", lobby2.find(a) is not None and lobby2.find(b) is not None)
        ta = sign_in("HostA")
        with LOCK:
            check("mid-race boot: kept for the race", a.lobby is lobby2 and a.stale_lobby is lobby2)
            sb.close()
        check("JoinB's stream closed", wait(lambda: b.events is None))
        with LOCK:
            lobby2.after_race()
            check("after the race: the restarted rider left", lobby2.find(a) is None and a.lobby is None)
            presence_sweep(time.monotonic() + 10)
            check("after the race: the time-out counts from its end", lobby2.find(b) is not None)
            presence_sweep(time.monotonic() + 31)
            check("after the race: the absent rider removed, the lobby closed", code2 not in S.lobbies)
        # Quick Match: a search with no stream ends after the time-out
        st, _ = call("POST", "/v1/queue", {"mode": 0}, ta)
        with LOCK:
            check(f"queue ({st})", st == 200 and a.ticket)
            sa.close()
        check("the closed stream seen (queue)", wait(lambda: a.events is None))
        with LOCK:
            presence_sweep(a.seen + 31)
            check("queue: the search dropped", not a.ticket and not S.queue)
        # fork issue #9: the AI riders' characters
        ok = True
        for seed in range(1, 400, 7):
            for h in range(1, 6):
                humans = random.Random(seed).sample(range(10), h)
                ai = assign_ai(humans, 6 - h, seed)
                ok = ok and len(ai) == 6 - h and len(set(ai + humans)) == 6 and all(0 <= c < 10 for c in ai)
        check("AI characters: six different riders", ok)
        # fork issue #54: three riders with the same list; the lobby's `assigned` (the Riders panel shows it) is the
        # race's line-up: the ready ones in ready order, each one not ready what readying now would give them. Round
        # LU (fork issue #74): the host (LineA) is always ready, first; its Ready / Unready change nothing
        tok3 = {n: sign_in(n) for n in ("LineA", "LineB", "LineC")}
        with LOCK:
            for x in S.accounts.values():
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
        with LOCK:
            hosted = [m for m in S.lobbies[code3].json()["members"] if m["host"]]
        check("fork issue #74: the host is ready without pressing Ready", len(hosted) == 1 and hosted[0]["ready"])
        made, real_start = [], start_race      # the host's Start, its race not launched (this hub runs none)
        globals()["start_race"] = lambda humans, track, lobby, rules=None: made.append(Race(humans, track, lobby,
                                                                                               rules))
        try:
            st, _ = call("POST", f"/v1/lobbies/{lid3}/start", {}, tok3["LineA"])
        finally:
            globals()["start_race"] = real_start
        line = {r["name"]: r["assigned"] for r in made[0].match_json()["riders"] if r["id"] > 0} if made else {}
        check(f"fork issue #54: the race's line-up is the lobby's ({st}, {line})", st == 200 and line == seen[-1])
    finally:
        sys.stdout = real
        httpd.shutdown()
    for f in fails:
        print("presence self-test FAILED:", f)
    print(f"presence self-test: {'OK' if not fails else 'FAILED'}")
    return 1 if fails else 0


def alpha_self_test():
    """Round AH: the alpha's sign-in through tools/online/fake_discord.py, invites, bans, limits, crash reports,
    maintenance and the race cap, on a loopback port of this process (a fresh state; its files in a temp folder)."""
    global S
    import io
    import socket as so
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    try:
        import fake_discord
    except ImportError:
        print("alpha self-test: skipped (no fake_discord.py next to hub_stub.py)")
        return 0
    tmp = tempfile.mkdtemp(prefix="hub_alpha_")
    S = State()
    ARGS.alpha, ARGS.state, ARGS.builds, ARGS.data = True, os.path.join(tmp, "state.json"), "*", "*"
    ARGS.crash_dir, ARGS.trust_proxy, ARGS.auto_approve, ARGS.device_rate = os.path.join(tmp, "crash"), True, -1, 5
    ARGS.rate, ARGS.device_ttl = (10.0, 20.0), 600.0
    os.makedirs(ARGS.crash_dir, mode=0o700)
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    httpd.daemon_threads = True
    hub = f"http://127.0.0.1:{httpd.server_address[1]}"
    redirect = hub + "/auth/discord/callback"
    fake, fhttpd, base = fake_discord.serve(0, "100000000000000001", "fake-test-secret", redirect)
    DISCORD.update(id="100000000000000001", secret="fake-test-secret", redirect=redirect, public=hub,
                   authorize=base + "/oauth2/authorize", api=base + "/api/v10")
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    out, real = io.StringIO(), sys.stdout
    fails, codes, ip = [], [], [0]

    def xff():                                  # each step from its own address (Caddy's X-Forwarded-For)
        ip[0] += 1
        return {"X-Forwarded-For": f"203.0.113.{ip[0] % 250}"}

    def call(method, path, body=None, token="", raw=None, headers=None):
        h = dict(headers or xff())
        data = raw if raw is not None else (json.dumps(body).encode() if body is not None else None)
        if data is not None:
            h["Content-Type"] = "application/json"
        if token:
            h["Authorization"] = "Bearer " + token
        req = urllib.request.Request(hub + path, data=data, method=method, headers=h)
        try:
            with urllib.request.urlopen(req, timeout=10) as r:
                st, got = r.status, r.read()
        except urllib.error.HTTPError as e:
            st, got = e.code, e.read()
        try:
            return st, json.loads(got)
        except ValueError:
            return st, {}

    def check(what, cond):
        if not cond:
            fails.append(what)

    def device():
        st, d = call("POST", "/v1/auth/device", {"provider": "discord"})
        check("device: 200, the page on the public address", st == 200 and d.get("verify_url") == hub + "/device")
        return d

    def tokens(d):
        return call("POST", "/v1/auth/device/token", {"device_code": d.get("device_code", "")})

    def invite(note):
        with LOCK:
            text = ctl_command(f"invite {note}")
        code = text.split()[1]
        codes.append(code)
        return code

    sys.stdout = out
    try:
        check("no test sign-in: /v1/auth/dev 404", call("POST", "/v1/auth/dev", {"name": "devtest"})[0] == 404)
        check("no email sign-in", call("POST", "/v1/auth/device", {"provider": "email"})[0] == 400)
        with LOCK:
            check("no approve by ctl", "not in alpha mode" in ctl_command("approve all"))
        # a Discord id with no invite: the invite page; five wrong tries and the game hears "invite-only"
        d = device()
        st, msg, trail = fake_discord.browse(hub, d["user_code"], "200000000000000001:Nobody", "", xff())
        check(f"not invited: refused ({st} {msg})", st == 403 and "invite-only" in msg)
        check("not invited: still waiting after one try", tokens(d)[0] == 428)
        for _ in range(4):
            st, msg, _ = fake_discord.browse(hub, d["user_code"], "200000000000000001:Nobody", "ZZZZZ-ZZZZZ", xff())
        st, t = tokens(d)
        check(f"not invited: the game hears invite-only ({st})", st == 403 and "invite-only" in t.get("message", ""))
        # an invite binds a Discord id at its first sign-in
        code = invite("tester A")
        d = device()
        st, msg, trail = fake_discord.browse(hub, d["user_code"], "300000000000000001:TesterA", code.lower(), xff())
        check(f"invited: welcome ({st} {msg} {trail})", st == 200 and "Welcome" in msg and trail == [200, 303, 302,
                                                                                                    200, 200])
        st, a = tokens(d)
        check("invited: tokens", st == 200 and a.get("access") and a.get("refresh"))
        check("invited: picks a name first", a.get("me", {}).get("name_set") is False)
        check("named", call("PUT", "/v1/me/name", {"name": "TesterA"}, a.get("access", ""))[0] == 200)
        # the same invite again, from another Discord id: refused
        d = device()
        st, msg, _ = fake_discord.browse(hub, d["user_code"], "300000000000000002:TesterB", code, xff())
        check(f"an invite used twice is refused ({st} {msg})", st == 403 and "already used" in msg)
        check("... and that game still waits", tokens(d)[0] == 428)
        # the bound id signs in again with no invite; a Discord Cancel declines
        d = device()
        st, msg, _ = fake_discord.browse(hub, d["user_code"], "300000000000000001:TesterA", None, xff())
        st2, a2 = tokens(d)
        check(f"bound: signed in again ({st} {msg})", st == 200 and "TesterA" in msg and st2 == 200
              and a2.get("me", {}).get("id") == a.get("me", {}).get("id"))
        d = device()
        st, msg, _ = fake_discord.browse(hub, d["user_code"], "deny", None, xff())
        check(f"Discord's Cancel declines ({msg})", "cancelled" in msg and tokens(d)[0] == 403)
        check("a state works once", fake_discord.fetch(hub + "/auth/discord/callback?code=x&state=" + "n" * 32)[0]
              == 400)
        # round DA: Discord's app returns every sign-in to the first registered redirect. The website passes a game's
        # on with relay=web; a state not of the hub's form goes on to the website's callback, once
        d = device()
        st, loc, _ = fake_discord.fetch(hub + "/device", {"code": d["user_code"], "action": "discord"}, xff())
        st, loc, _ = fake_discord.fetch(loc + "&" + urllib.parse.urlencode({"login_as": "300000000000000001:TesterA"}))
        st, _, page = fake_discord.fetch(loc + "&relay=web", headers=xff())
        check(f"a game sign-in passed on by the website: signed in ({st} {fake_discord.msg_of(page)})",
              st == 200 and "TesterA" in page and tokens(d)[0] == 200)
        web = "code=x&state=" + "W" * 300 + "&iss=https%3A%2F%2Fdiscord.com"
        st, loc, _ = fake_discord.fetch(hub + "/auth/discord/callback?" + web)
        check(f"the website's sign-in: on to its callback ({st} {loc[:40]})", st == 303
              and loc == "/signin-discord?" + web + "&relay=hub")
        check("... never back", fake_discord.fetch(hub + "/auth/discord/callback?" + web + "&relay=web")[0] == 400)
        check("... nor a query past 4 KB", fake_discord.fetch(hub + "/auth/discord/callback?" + web + "&x="
                                                              + "y" * 5000)[0] == 400)
        # a code typed that no game waits for
        st, _, page = fake_discord.fetch(hub + "/device", {"code": "BBBB-CCCC", "action": "discord"}, xff())
        check("an unknown code: 404 page", st == 404 and "No sign-in is waiting" in page)
        # the body's limits and types
        tok = a2.get("access") or a.get("access", "")
        check("413 past 64 KB", call("PUT", "/v1/me/riders", raw=b"{" + b" " * 70000 + b"}", token=tok)[0] == 413)
        check("400 not JSON", call("PUT", "/v1/me/riders", raw=b"{nope", token=tok)[0] == 400)
        check("400 a JSON list", call("PUT", "/v1/me/riders", raw=b"[1,2]", token=tok)[0] == 400)
        check("400 deep JSON", call("PUT", "/v1/me/riders", raw=b"[" * 30000 + b"]" * 30000, token=tok)[0] in (400,
                                                                                                             413))
        check("400 a wrong type", call("PUT", "/v1/me/riders", {"riders": "abc"}, tok)[0] == 400)
        st, lb = call("POST", "/v1/lobbies", {"settings": {"track": {"location": 0, "title": "x" * 400,
                                                                     "junk": [1] * 100}, "junk": 1,
                                                           "visibility": 1, "region": 0, "empty_slots": 0}}, tok)
        tr = lb.get("lobby", {}).get("settings", {}).get("track", {})
        check("a lobby's track cleaned", st == 200 and len(tr.get("title", "")) <= 48 and "junk" not in tr
              and "junk" not in lb.get("lobby", {}).get("settings", {}))
        lid = lb.get("lobby", {}).get("id")
        # the race cap: a live race fills it; the start is refused with no_server
        S.max_races = 1
        dummy = Race.__new__(Race)
        dummy.state, dummy.proc, dummy.port = "racing", None, 1
        S.races[999] = dummy
        call("POST", f"/v1/lobbies/{lid}/ready", {"ready": True}, tok)
        st, r = call("POST", f"/v1/lobbies/{lid}/start", {}, tok)
        check(f"the race cap: 503 no_server ({st} {r.get('error')})", st == 503 and r.get("error") == "no_server")
        S.races.pop(999)
        call("POST", f"/v1/lobbies/{lid}/leave", {}, tok)
        # maintenance
        with LOCK:
            ctl_command("maintenance Back at 20:00")
        st, r = call("POST", "/v1/queue", {"mode": 0}, tok)
        check("maintenance: the queue refused (503)", st == 503 and r.get("error") == "maintenance"
              and r.get("message") == "Back at 20:00")
        st, r = call("GET", "/v1/status")
        check("maintenance: the status says so", r.get("status", {}).get("maintenance") is True)
        with LOCK:
            ctl_command("maintenance off")
        st, r = call("POST", "/v1/queue", {"mode": 0, "format": "jam", "region": 0, "riders": [4, 0, 8, 5, 9, 6],
                                           "looks": [[], [], [], [], [], []]}, tok)
        check(f"maintenance off: the queue works (the client's body: {st} {r.get('message', '')})", st == 200)
        call("DELETE", "/v1/queue", {}, tok)
        # round VS: the builds: the 426 names both, the admin lists each signed-in player's
        ARGS.builds = "0.2.0-alpha+579dd0a6,a1-579dd0a6-713e6c8d"
        h = dict(xff(), **{"X-SSX3-Build": "0.2.0-alpha.dev+2fd4882f.local"})
        st, r = call("GET", "/v1/status", headers=h)
        check(f"builds: another build gets 426 naming both ({st} {r.get('message', '')})", st == 426
              and r.get("error") == "old_build" and r.get("need") == "0.2.0-alpha+579dd0a6"
              and r.get("message", "").startswith("You have ALPHA 0.2.0 dev (2fd4882f+local); the server needs "
                                                  "ALPHA 0.2.0 (579dd0a6)."))
        h = dict(xff(), **{"X-SSX3-Build": "a1-579dd0a6-713e6c8d"})
        st, r = call("GET", "/v1/me", token=tok, headers=dict(h, Authorization="Bearer " + tok))
        check(f"builds: alpha 1's id still accepted ({st})", st == 200)
        with LOCK:
            text = adm_status([], "") + "\n" + adm_accounts([], "")
        check(f"builds: the admin lists them ({text!r})", "builds accepted: ALPHA 0.2.0 (579dd0a6), "
              "a1-579dd0a6-713e6c8d" in text and "build a1-579dd0a6-713e6c8d" in text)
        ARGS.builds = "*"
        # crash reports: text, 0600, three a day
        st, r = call("POST", "/v1/crash", {"text": "EXCEPTION_ACCESS_VIOLATION\x00\x07 at 0x1234\n", "kind": "crash"},
                     tok)
        files = glob_crash = sorted(os.listdir(ARGS.crash_dir))
        check("crash: saved", st == 200 and len(files) == 1)
        if files:
            pth = os.path.join(ARGS.crash_dir, files[0])
            body = open(pth, encoding="utf-8").read()
            check("crash: 0600, control characters dropped", (os.name == "nt" or os.stat(pth).st_mode & 0o777 == 0o600)
                  and "\x00" not in body and "at 0x1234" in body)
        check("crash: signed in only", call("POST", "/v1/crash", {"text": "x"})[0] == 401)
        check("crash: 256 KB", call("POST", "/v1/crash", {"text": "x" * (CRASH_MAX + 5000)}, tok)[0] == 413)
        call("POST", "/v1/crash", {"text": "two"}, tok), call("POST", "/v1/crash", {"text": "three"}, tok)
        check("crash: three a day", call("POST", "/v1/crash", {"text": "four"}, tok)[0] == 429 and
              len(os.listdir(ARGS.crash_dir)) == 3 and glob_crash is not None)
        # rates: an address's sign-ins (5 a minute); an account's calls (10 a second, bursts of 20)
        one = {"X-Forwarded-For": "198.51.100.7"}
        sts = [call("POST", "/v1/auth/device", {"provider": "discord"}, headers=one)[0] for _ in range(6)]
        check(f"rate: the 6th sign-in a minute from one address 429 ({sts})", sts[:5] == [200] * 5 and sts[5] == 429)
        # round V6: an IPv6 caller counts by its /64 (stepping through one /64's addresses doesn't reset it)
        sts = [call("POST", "/v1/auth/device", {"provider": "discord"},
                    headers={"X-Forwarded-For": f"2001:db8:5:6::{k + 1:x}"})[0] for k in range(6)]
        other = call("POST", "/v1/auth/device", {"provider": "discord"},
                     headers={"X-Forwarded-For": "2001:db8:5:7::1"})[0]
        check(f"rate: one /64's 6th sign-in 429, another /64's 200 ({sts}, {other})",
              sts[:5] == [200] * 5 and sts[5] == 429 and other == 200)
        check("rate: the keys", rate_addr("2001:db8:5:6::abcd") == "2001:db8:5:6::/64"
              and rate_addr("::ffff:198.51.100.7") == "198.51.100.7" and rate_addr("198.51.100.7") == "198.51.100.7"
              and rate_addr("not an address") == "not an address")
        time.sleep(2.1)
        sts = [call("GET", "/v1/me", token=tok)[0] for _ in range(40)]
        check(f"rate: an account's burst past 20 is 429 ({sts.count(429)})", 429 in sts and sts[:15] == [200] * 15)
        time.sleep(2.1)
        # one event stream per account: a second one closes the first
        port = httpd.server_address[1]

        def stream():
            c = so.create_connection(("127.0.0.1", port), timeout=5)
            c.sendall(f"GET /v1/events HTTP/1.1\r\nHost: x\r\nAuthorization: Bearer {tok}\r\n\r\n".encode())
            c.recv(4096)
            return c
        s1 = stream()
        s2 = stream()
        try:
            s1.settimeout(3)
            while s1.recv(4096):                # (its hello may still come first), then the end
                pass
        except OSError:
            check("one stream per account: the old one closed", False)
        s1.close(), s2.close()
        # a ban: signed out, and no sign-in
        with LOCK:
            check("ban", ctl_command("ban TesterA testing").startswith("ban: TesterA"))
        check("banned: the access token is refused", call("GET", "/v1/me", token=tok)[0] == 401)
        d = device()
        st, msg, _ = fake_discord.browse(hub, d["user_code"], "300000000000000001:TesterA", None, xff())
        check(f"banned: no sign-in ({st} {msg})", st == 403 and tokens(d)[0] == 403)
        with LOCK:
            check("unban", ctl_command("unban TesterA") == "unban: TesterA")
            listing = ctl_command("invites") + ctl_command("accounts") + ctl_command("status")
        check("the admin's lists", "used" in listing and "TesterA" in listing and "300000000000000001" in listing)
        with LOCK:
            check("delete on request", ctl_command("delete TesterA").startswith("delete: account"))
        check("Discord: every token exchange ok", ("token", "bad client") not in fake.calls
              and ("token", "bad grant") not in fake.calls)
        state = open(ARGS.state).read()
        check("the state file: version 2, invite hashes, no codes", '"version": 2' in state
              and digest(code) in state and not any(c in state for c in codes))
        check("the state file: 0600", os.name == "nt" or os.stat(ARGS.state).st_mode & 0o777 == 0o600)
    finally:
        sys.stdout = real
        httpd.shutdown()
        fhttpd.shutdown()
    logged = out.getvalue()
    check("no invite code, client secret or token in the log", not any(c in logged for c in codes)
          and "fake-test-secret" not in logged and (not tok or tok not in logged))
    shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("alpha self-test FAILED:", f)
    if fails and os.environ.get("HUB_TEST_LOG"):
        print(logged)
    print(f"alpha self-test: {'OK' if not fails else 'FAILED'} (Discord sign-in through the fake, invites, bans, "
          f"limits, crash reports, maintenance, the race cap, builds; {len(fake.calls)} calls to the fake)")
    return 1 if fails else 0


# ---- the service's state ---------------------------------------------------------------------------------------------

NAMES = ["Moby", "Kaori", "Allegra", "Mac", "Zoe", "Griff", "Elise", "Nate", "Psymon", "Viggo"]
# the SSX 3 race tracks online races use (round H3: the five race locations the descriptor takes, eBELocationID 0-4,
# the lobby picker's list; imported tracks are H6's). The client shows the game's own name for an SSX 3 location, so
# the titles here are the stub's log's only.
POOL = [{"pack": -1, "location": loc, "engine": "", "title": title, "mode": 0}
        for loc, title in enumerate(["Snow Jam", "BRA2", "CRA3", "DRA4", "ERA5"])]
# Round OM1a: the trick events' Showoff (--showoff LOC): (descriptor mode, event, name) by the location's event
SHOWOFF_EVENTS = {"slopestyle": (1, 1, "Slopestyle"), "bigair": (2, 3, "Big Air"), "superpipe": (3, 2, "Super Pipe")}


def showoff_event(loc):
    """The trick event of SSX 3 location LOC (5-7, 8-10, 11-13), or None."""
    return "slopestyle" if 5 <= loc <= 7 else "bigair" if 8 <= loc <= 10 else "superpipe" if 11 <= loc <= 13 else None


def showoff_track():
    """--showoff's track: the event's course, named "Event - Showoff" (memory: the format beside the event)."""
    ev = showoff_event(ARGS.showoff)
    mode, _, name = SHOWOFF_EVENTS[ev]
    return {"pack": -1, "location": ARGS.showoff, "engine": "", "title": f"{name} - Showoff", "mode": mode,
            "format": "showoff"}


# ---- round OL1b: a lobby's rules and Quick Match's defaults (docs/online/HUB.md section 25) ----
# The event follows the course: (descriptor mode, event) per event (MODES_ONLINE.md 1.1); which events each course runs
# is the track table's (round TB, below). Round EV (fork issue #19; MODES_ONLINE.md section 16): the backcountry (14-16)
# runs three events, its track's `mode` names which (the client's PcPackMode): Free Ride, a Race (the online race on the
# course the game's backcountry race rides) and Backcountry ("bcjam": the game's Rival Points event, Happiness Jam ...,
# a 300 s trick run; Jam or Showoff). Round FC (fork issue #27; MODES_ONLINE.md section 17): Free Ride runs on every
# SSX 3 course too (0-13: the course's gate to its finish, again and again): the table's courses offer it, and a
# course's track with mode 4 (PcPackMode's free ride, as the backcountry's) is its Free Ride.
# Round MR (fork issue #24; MODES_ONLINE.md section 18): the Marathon runs, the career's peak runs (path 0) from the
# backcountry's top, the table's Marathon rows: "peakrace" (the time run, a Race: mode 5, events 6-8) and "peakjam"
# (the points run, Jam or Showoff: mode 6, events 9-11); the event is the start's peak's (event_codes).
EVENT_CODES = {"race": (0, 0), "slopestyle": (1, 1), "bigair": (2, 3), "superpipe": (3, 2), "freeride": (4, 12),
               "bcjam": (6, 5), "peakrace": (5, 6), "peakjam": (6, 9)}
EVENT_NAMES = {"race": "Race", "slopestyle": "Slopestyle", "bigair": "Big Air", "superpipe": "Super Pipe",
               "freeride": "Free Ride", "bcjam": "Backcountry", "peakrace": "Marathon Race", "peakjam": "Marathon"}

# ---- round TB (fork issue #26): the lobby's track table (docs/online/HUB.md section 37) ----
# One row per SSX 3 track a private lobby offers: Course(location, type, peak, modes[, title]). The client's twin is
# pc/hub/hubtracks.cpp (kCourses, kTypes): the same rows in the same order; change both together (--self-test reads
# that file when the fork's tree is beside this script, and compares). A row with no modes is not offered (the
# client's browser hides it). TYPES: the client's PcHubTrackType order (a track's `type` on the wire is its key).
# TYPE_EVENTS: the event (EVENT_CODES' key) each mode runs on a track of that type ("jam" and "showoff" are a trick
# event's formats). TYPE_DEFAULT: a type's mode when a pick names none (the presets; the game's own event: Free Ride on
# the backcountry).
# Round FC (fork issue #27): "freeride" on every course's row; round MR (#24) adds the Marathon rows and events.
Course = collections.namedtuple("Course", "location type peak modes title", defaults=(None,))
MODES = ("race", "jam", "showoff", "freeride")
MODE_NAMES = {"race": "Race", "jam": "Jam", "showoff": "Showoff", "freeride": "Free Ride"}
TYPES = ("race", "slopestyle", "bigair", "superpipe", "backcountry", "marathon", "pack")
TYPE_NAMES = {"race": "Race", "slopestyle": "Slopestyle", "bigair": "Big Air", "superpipe": "Super Pipe",
              "backcountry": "Backcountry", "marathon": "Marathon", "pack": "Track Packs"}
TYPE_EVENTS = {"race": {"race": "race", "freeride": "freeride"},
               "slopestyle": {"jam": "slopestyle", "showoff": "slopestyle", "freeride": "freeride"},
               "bigair": {"jam": "bigair", "showoff": "bigair", "freeride": "freeride"},
               "superpipe": {"jam": "superpipe", "showoff": "superpipe", "freeride": "freeride"},
               "backcountry": {"race": "race", "jam": "bcjam", "showoff": "bcjam", "freeride": "freeride"},
               # round MR (fork issue #24): the peak runs; Free Ride from the run's top is the backcountry's
               "marathon": {"race": "peakrace", "jam": "peakjam", "showoff": "peakjam", "freeride": "freeride"},
               # round TO (alpha A7): a Track Packs track (no COURSES row: the box's catalogue, PACKS): its Race, its
               # Slopestyle as Jam or Showoff, its Free Ride
               "pack": {"race": "race", "jam": "slopestyle", "showoff": "slopestyle", "freeride": "freeride"}}
TYPE_DEFAULT = {"race": "race", "slopestyle": "jam", "bigair": "jam", "superpipe": "jam", "backcountry": "freeride",
                "marathon": "race", "pack": "race"}
COURSES = [
    Course(0, "race", 1, ("race", "freeride")),                          # Snow Jam
    Course(1, "race", 1, ("race", "freeride")),                          # Metro-City
    Course(2, "race", 2, ("race", "freeride")),                          # Ruthless Ridge
    Course(3, "race", 2, ("race", "freeride")),                          # Intimidator
    Course(4, "race", 3, ("race", "freeride")),                          # Gravitude
    Course(5, "slopestyle", 1, ("jam", "showoff", "freeride")),          # R&B
    Course(6, "slopestyle", 2, ("jam", "showoff", "freeride")),          # Style Mile
    Course(7, "slopestyle", 3, ("jam", "showoff", "freeride")),          # Kick Doubt
    Course(8, "bigair", 1, ("jam", "showoff", "freeride")),              # Crow's Nest
    Course(9, "bigair", 2, ("jam", "showoff", "freeride")),              # Launch Time
    Course(10, "bigair", 3, ("jam", "showoff", "freeride")),             # Much-2-Much
    Course(11, "superpipe", 1, ("jam", "showoff", "freeride")),          # The Junction
    Course(12, "superpipe", 2, ("jam", "showoff", "freeride")),          # Schizophrenia
    Course(13, "superpipe", 3, ("jam", "showoff", "freeride")),          # Perpendiculous
    Course(14, "backcountry", 1, ("race", "jam", "showoff", "freeride")),  # Happiness
    Course(15, "backcountry", 2, ("race", "jam", "showoff", "freeride")),  # Ruthless
    Course(16, "backcountry", 3, ("race", "jam", "showoff", "freeride")),  # The Throne
    Course(14, "marathon", 1, ("race", "jam", "showoff", "freeride"), "Peak 1"),     # from Happiness (round MR)
    Course(15, "marathon", 2, ("race", "jam", "showoff", "freeride"), "Peak 2"),     # from Ruthless
    Course(16, "marathon", 3, ("race", "jam", "showoff", "freeride"), "All Peak"),   # from The Throne
]


def course_of(track, strict=False):
    """Round TB: the COURSES row of TRACK (an SSX 3 track: its location and `type`; with no type, the location's first
    row, as the client; STRICT: a type with no row there is None), or None (a Track Packs track, a location not
    offered)."""
    try:
        if int(track.get("pack", -1)) >= 0:
            return None
        loc = int(track.get("location", 0))
    except (TypeError, ValueError):
        return None
    rows = [c for c in COURSES if c.location == loc and c.modes]
    typ = track.get("type")
    hit = next((c for c in rows if c.type == typ), None)
    return hit if hit or (strict and typ is not None) else (rows[0] if rows else None)


def course_event(c, mode):
    """The event (EVENT_CODES' key) MODE runs on course row C, or None."""
    return TYPE_EVENTS.get(c.type, {}).get(mode) if mode in c.modes else None


def course_first(c):
    """Course row C's first mode in MODES' order (the client's bit order), or None."""
    return next((m for m in MODES if m in c.modes), None)


def course_default(c):
    """Course row C's mode when a pick names none: its type's default if offered, else its first."""
    return TYPE_DEFAULT.get(c.type) if TYPE_DEFAULT.get(c.type) in c.modes else course_first(c)


def pack_mode(event):
    """The client's PcPackMode a track carries for EVENT (its `mode`: 0 race, 4 free ride, 2 Big Air, else 1)."""
    return {"race": 0, "peakrace": 0, "freeride": 4, "bigair": 2}.get(event, 1)     # (round MR: peakrace a race's)


def lobby_mode(event, fmt):
    """Round TB: the lobby's mode (MODES) of EVENT with format FMT: Free Ride, a trick event's Jam or Showoff, else
    Race."""
    return "freeride" if event == "freeride" else ("showoff" if fmt == "showoff" else "jam") if event in TRICK \
        else "race"


def settings_line(settings):
    """Round TB: the lobby's next match as the log names it: "EVENT at LOC (TYPE MODE: mode M, event E); rules: ..."
    (hub_check's check_rules compares the race's descriptor with the last one before each start)."""
    track, event = settings["track"], track_event(settings["track"])
    c = course_of(track)
    mode = lobby_mode(event, settings["rules"].get("format"))
    code = event_codes(event, int(track.get("location", 0)))       # a Marathon run's: its start's peak's event
    return (f"{EVENT_NAMES[event]} at {track.get('location')} ({c.type if c else 'pack'} {mode}: mode {code[0]}, "
            f"event {code[1]}); rules: {'; '.join(rules_log(settings['rules'], event))}")


def event_locations():
    """Each event's locations, from the track table (the races 0-4 and 14-16, ...): every event some row offers."""
    out = {}
    for c in COURSES:
        for m in c.modes:
            e = TYPE_EVENTS.get(c.type, {}).get(m)
            if e and c.location not in out.setdefault(e, []):
                out[e].append(c.location)
    return {e: out[e] for e in EVENT_CODES if e in out}


EVENT_LOCATIONS = event_locations()
BACKCOUNTRY = tuple(c.location for c in COURSES if c.type == "backcountry")
QUEUE_EVENTS = ["race", "slopestyle", "bigair", "superpipe"]   # the client's PcHubEventKind 0-3 (no Free Ride)
QUEUE_PICKS_MAX = 8     # round MM (HUB.md 57): a search's picks (casual: Race, Jam and Showoff on 3 events = 7)
QUEUE_RNG = random.Random()     # round MM: a casual multi-pick search's keys in a random order (ties: a fair draw)
FREERIDE_STARTS = {14: 10, 15: 9, 16: 7}  # start points per location: Peak 1-3's backcountry (OF1, OF2)
TIMERS = (300, 600, 900, 1800, 0)   # Free Ride's timer choices, seconds (0: no limit)
TRICK = ("slopestyle", "bigair", "superpipe", "bcjam", "peakjam")
MARATHON = ("peakrace", "peakjam")      # round MR: the Marathon runs' events (one run: one heat, no AI)
# Round MH (fork issue #32): each Marathon run's clock in minutes, by event and start (14-16): a Race's is the server's
# shutoff (pc/net/marathon.cpp PcHook_marathon_lineup: Peak 1 30, Peak 2 45, All Peak 60; the career's goal was 13,
# 19 and 30), a Jam's its event's (720, 720 and 2,100 s). The race server's limit is the run's clock and 10 minutes
# more (Race.limit_minutes: the loading, the results).
MARATHON_CLOCK = {("peakrace", 14): 30, ("peakrace", 15): 45, ("peakrace", 16): 60,
                  ("peakjam", 14): 12, ("peakjam", 15): 12, ("peakjam", 16): 35}


def event_codes(event, loc):
    """The descriptor's (mode, event) of EVENT at SSX 3 location LOC: EVENT_CODES'; round MR: a Marathon run's event
    is its start's peak's (Peak 1's at 14, Peak 2's at 15, All Peak's at 16)."""
    mode, ev = EVENT_CODES[event]
    return (mode, ev + loc - BACKCOUNTRY[0]) if event in MARATHON and loc in BACKCOUNTRY else (mode, ev)


def track_event(track):
    """The event of TRACK (a lobby's or a match's): a Track Packs track's by its mode; an SSX 3 track's from the track
    table: its row's type and the track's `mode` (0 a race, 4 a free ride, else the type's trick event; a mode the type
    lacks: the row's first). Round EV: so a backcountry track's mode names its event."""
    if int(track.get("pack", -1)) >= 0:
        return {1: "slopestyle", 2: "bigair", 4: "freeride"}.get(int(track.get("mode", 0)), "race")
    c = course_of(track)
    if c is not None:
        if "mode" not in track:         # (round EV: no mode, the location's own: Free Ride on the backcountry)
            return course_event(c, course_default(c)) or "race"
        m = int(track.get("mode", 0))
        ev = TYPE_EVENTS.get(c.type, {}).get("race" if m == 0 else "freeride" if m == 4 else "jam")
        if ev is not None and any(TYPE_EVENTS[c.type].get(x) == ev for x in c.modes):
            return ev
        return course_event(c, course_first(c)) or "race"
    loc = int(track.get("location", 0))
    return "race" if loc < 14 else "freeride"


def rules_default(event, fmt="jam", location=None):
    """PcHubRulesDefault: Quick Match's rules, and a new lobby's (D2, D7; main's: Big Air / Super Pipe 2 heats). Round
    HUI (fork issue #83; PcHubRulesAiDefault): AI riders on for a race, but off for the backcountry's Race (LOCATION
    14-16: Happiness, Ruthless, The Throne). The client sends its `ai` (the host's choice, or this default) with
    every lobby's rules: this default is the service's own (presets, Race objects without rules, a client without
    it)."""
    fmt = (fmt if fmt in ("jam", "showoff") else "jam") if event in TRICK else ""
    ai = 1 if event == "race" and location not in BACKCOUNTRY else 0
    return {"format": fmt, "heats": 2 if event in ("bigair", "superpipe") else 1, "heat_score": "best",
            "race_score": "points", "contact": 0 if fmt == "jam" else 1, "start": 0 if event == "freeride" else -1,
            "session": 600 if event == "freeride" else 0, "finish": 1, "ai": ai}


def rules_fit(rules, event, location):
    """PcHubRulesFit: RULES (a client's, maybe partial) kept to what EVENT takes; the missing keys the defaults'."""
    rules = rules or {}
    r = rules_default(event, rules.get("format") or "jam", location)
    for k in r:
        if k in rules and rules[k] is not None:
            r[k] = rules[k]
    try:
        r["heats"] = min(3, max(1, int(r["heats"])))
        r["contact"] = 1 if int(r["contact"]) else 0
        r["start"], r["session"], r["finish"] = int(r["start"]), int(r["session"]), 1 if int(r["finish"]) else 0
        r["ai"] = 1 if int(r["ai"]) and event == "race" else 0     # round PM (fork issue #49): a race's open slots
    except (TypeError, ValueError):
        raise Fail(400, "bad_request", "Bad rules.")
    r["heat_score"] = "total" if r["heat_score"] == "total" else "best"
    r["race_score"] = "time" if r["race_score"] == "time" else "points"
    if event in TRICK:
        r["format"] = "showoff" if r["format"] == "showoff" else "jam"
        if r["format"] == "jam":
            r["contact"] = 0                # round PM (fork issue #50): a Jam's riders are ghosts, no contact rule
    else:
        r["format"] = ""
    if event in MARATHON:
        r["heats"] = 1                      # round MR: one run down the peak (the race server's check)
    if event == "freeride":
        r.update({"heats": 1, "contact": 1})
        if not 0 <= r["start"] < FREERIDE_STARTS.get(location, 0):
            r["start"] = 0 if location in FREERIDE_STARTS else -1
        if r["session"] not in TIMERS:
            r["session"] = 600
        # round FZ (fork issue #80): the finish zones on or off on every course (FC and TO kept them on at 0-13 and 22):
        # on, a finish line offers the rider a reset to the start (MODES_ONLINE.md section 25)
    else:
        r.update({"start": -1, "session": 0, "finish": 1})
    return r


# ---- round HL2: only an event on its own courses (docs/online/HUB.md section 31, MODES_ONLINE.md section 1.1) ----
# SSX 3's own table: cBENewRaceInterface::getLocationDefaultGameEvent / getLocationDefaultGameMode
# (src/be/beintnewrace.cpp, matched): 0-4 race, 5-7 Slopestyle, 8-10 Big Air, 11-13 Super Pipe, 14-21 Free Ride
# (the hubs 17-21 have no start point of their own: not offered); the game's event and mode codes are EVENT_CODES
# (gameEventDB's iValidMode).
def course_events(loc):
    """The events SSX 3 location LOC runs online (every row of the track table there; round EV: the backcountry's
    three), or []."""
    return [e for e, locs in EVENT_LOCATIONS.items() if loc in locs]


def track_problem(track, event=None):
    """Round HL2: why TRACK (a lobby's) cannot be raced online with EVENT (a PcHubEventKind key, or None: the
    course's), in the player's words; None when it can. Round TB: the track table's row (its location and type) must
    offer the event."""
    if not isinstance(track, dict):
        return "That track is not valid."
    try:
        pack, loc = int(track.get("pack", -1)), int(track.get("location", 0))
    except (TypeError, ValueError):
        return "That track is not valid."
    if event is not None and event not in EVENT_CODES:
        return f"There is no event {event!r}."
    if pack >= 0:                       # round TO (alpha A7): the box's catalogue (PACKS) and what it offers there
        return pack_problem(track, event)
    title = track.get("title") or f"location {loc}"
    c = course_of(track, strict=True)
    if c is None:
        typ = track.get("type")
        if typ is not None and course_of(track) is not None:
            return f"{title} is not a {TYPE_NAMES.get(typ, typ)} track online."
        return f"Location {loc} is not an online course."
    runs = [course_event(c, m) for m in MODES if m in c.modes]
    if event is not None and event not in runs:
        return (f"{EVENT_NAMES[event]} doesn't run on {title}: it is a {TYPE_NAMES[c.type]} course "
                f"({', '.join(MODE_NAMES[m] for m in MODES if m in c.modes)}).")
    if event is not None and event != track_event(track):      # round EV: a backcountry track's mode is its event
        return f"{EVENT_NAMES[event]} on {title} needs the track's mode {pack_mode(event)}."
    return None


def mode_problem(track, rules):
    """Round TB: why the lobby's mode (TRACK's event with RULES' format: Race, Jam, Showoff, Free Ride) is not one its
    row of the track table offers, in the player's words; None when it is (or TRACK has no row: track_problem's)."""
    c = course_of(track)
    mode = lobby_mode(track_event(track), (rules or {}).get("format"))
    row = pack_row(track)                       # round TO: a Track Packs track's modes are its catalogue row's
    if row is not None and mode not in row["modes"]:
        return f"{MODE_NAMES[mode]} doesn't run on {row['title']} ({PACK_NAMES[row['game']]})."
    if c is None or mode in c.modes:
        return None
    title = track.get("title") or f"location {c.location}"
    return f"{MODE_NAMES[mode]} doesn't run on {title}."


# ---- round TO (alpha A7): the hub's Track Packs (docs/online/HUB.md section 47) -------------------------------------
# The box converts its own Tricky and SSX (2000) discs with the release's converter into a pack set (`ssx3-ops
# packs-build`: /srv/ssx3/packs/<converter>/{ssx,tricky}/, each pack's folder with its manifest.json, as
# tools/tracks/convert_pack.py writes it on a player's PC); --packs DIR names the set. At the start, and on the admin's
# `packs reload`, the hub reads each manifest: the tracks a private lobby offers, in the Track Packs menu's order (SSX
# (2000)'s, then SSX Tricky's: the client's PcPack order; each pack by its manifest's "order"), each with its game,
# engine, title, modes and content hash. What a pack track offers (row["modes"]): Race where it has a race world;
# Slopestyle as Jam or Showoff where it has a freestyle world and a Showoff clock (the manifest's "clock", 1/100 s;
# Tricky's Untracked has none); Free Ride (private lobbies only, as SSX 3's). Never Quick Match (SSX 3's only).
# A member says which pack tracks it has (PUT /v1/me/tracks: engine -> the first PACK_HASH_SHOWN hex digits of its
# content hash, from its manifests); a member without the lobby's pack track, or with another conversion, is marked
# (`needs`: "pack" or "update") and the host's start is refused with the reason. The race server mounts the track's
# pack folder (SSX3_MOUNTS; the sandbox reads it) and checks the descriptor's `track` line itself (SESSION.md 38).
PACK_GAMES = {"ssx": 0, "tricky": 1}            # a track's `pack`: the client's PcPack (kPcPackSsx 0, kPcPackTricky 1)
PACK_GAME_OF = {v: k for k, v in PACK_GAMES.items()}
PACK_NAMES = {"ssx": "SSX (2000)", "tricky": "SSX Tricky"}
PACK_WORLDS = {"race": "race", "slopestyle": "freestyle", "freeride": "freeride"}   # event: the track line's world
PACK_HASH_SHOWN = 16                            # the hex digits of a content hash a client sends, and /v1 shows
PACK_TRACKS_MAX = 128                           # the tracks a client may name
TRACK_MARK = b"the race's imported track"       # round TN: in a race server that takes the descriptor's track line
ENGINE_RE = re.compile(r"[A-Z0-9_]{1,11}")
HEX_RE = re.compile(r"[0-9a-f]{8,64}")
PACKS = {"dir": "", "set": "", "tracks": [], "notes": []}   # the catalogue (packs_load); tracks in the menu's order


def packs_load(root):
    """Reads the pack set ROOT (--packs: ROOT/<game>/manifest.json and ROOT/<game>/DATA/WORLDS, the converted
    folders) into PACKS, then the boards (boards_refresh). A track is listed with the modes whose worlds are there; a
    pack without a manifest, or one this hub cannot read, is left out (logged). None when this hub's race server
    has no imported tracks (before round TN). @return the tracks listed"""
    real = os.path.realpath(root) if root else ""
    tracks, notes = [], []
    if real and ARGS is not None and ARGS.exe and not server_keys().get("tracks"):
        notes.append("the race server takes no imported track (before round TN): no Track Packs")
        real = ""
    for game in sorted(PACK_GAMES, key=PACK_GAMES.get) if real else ():
        d = os.path.join(real, game)
        try:
            with open(os.path.join(d, "manifest.json"), "rb") as f:
                m = json.loads(f.read().decode("utf-8"))
        except FileNotFoundError:
            notes.append(f"{game}: no pack")
            continue
        except (OSError, ValueError) as e:
            notes.append(f"{game}: its manifest is unreadable ({e.__class__.__name__})")
            continue
        if not isinstance(m, dict) or m.get("format") != 1 or m.get("pack") != game \
                or not isinstance(m.get("tracks"), dict):
            notes.append(f"{game}: not a manifest of format 1 for this pack")
            continue
        worlds, rows = os.path.join(d, "DATA", "WORLDS"), []
        for engine, t in sorted(m["tracks"].items()):
            if not ENGINE_RE.fullmatch(str(engine)) or not isinstance(t, dict) \
                    or not HEX_RE.fullmatch(str(t.get("hash", ""))) or len(t["hash"]) != 64 \
                    or not isinstance(t.get("modes"), list) \
                    or not os.path.isfile(os.path.join(worlds, engine + ".JSON")):
                notes.append(f"{game}: {engine}: left out (its entry or its files)")
                continue
            has = lambda k: os.path.isfile(os.path.join(worlds, f"{engine}_{k}.BIG"))      # noqa: E731
            try:
                clock, order = int(t.get("clock") or 0), int(t.get("order") or 0)
            except (TypeError, ValueError):
                clock = order = 0
            modes = (["race"] if "race" in t["modes"] and has("R") else []) \
                + (["jam", "showoff"] if "freestyle" in t["modes"] and has("S") and clock > 0 else []) \
                + (["freeride"] if "freeride" in t["modes"] and has("F") else [])
            if modes:
                rows.append({"game": game, "pack": PACK_GAMES[game], "engine": engine,
                             "title": str(t.get("title") or engine)[:31], "modes": tuple(modes), "hash": t["hash"],
                             "order": order, "clock": clock, "dir": d})
        rows.sort(key=lambda r: (r["order"] or 1 << 20, r["title"]))     # (the menu's: the JSON's order, the title)
        tracks += rows
    PACKS.update(dir=real, set=os.path.basename(real), tracks=tracks, notes=notes)
    boards_refresh()
    if root:
        log(f"packs: {real or root}: {len(tracks)} tracks ("
            + ", ".join(f"{PACK_NAMES[g]} {sum(r['game'] == g for r in tracks)}" for g in sorted(PACK_GAMES))
            + ")" + (f"; {'; '.join(notes)}" if notes else ""))
    return len(tracks)


def pack_row(track):
    """The catalogue's row of TRACK (a Track Packs track: its `pack` and `engine`), or None."""
    try:
        pack = int(track.get("pack", -1))
    except (TypeError, ValueError, AttributeError):
        return None
    eng = str(track.get("engine", ""))
    return next((r for r in PACKS["tracks"] if r["pack"] == pack and r["engine"] == eng), None) if pack >= 0 else None


def pack_problem(track, event=None):
    """track_problem's Track Packs half: why TRACK cannot run online with EVENT (None: its own), or None."""
    row = pack_row(track)
    title = str(track.get("title") or track.get("engine") or "That track")
    if row is None:
        return f"{title} isn't one of this hub's Track Packs tracks." if PACKS["tracks"] else \
            "Track Packs tracks can't be raced on this hub yet."
    runs = [TYPE_EVENTS["pack"][m] for m in row["modes"]]
    if event is not None and event not in runs:
        return (f"{EVENT_NAMES[event]} doesn't run on {row['title']} ({PACK_NAMES[row['game']]}): it offers "
                f"{', '.join(MODE_NAMES[m] for m in row['modes'])}.")
    own = track_event(track)
    if own not in runs:
        return f"{EVENT_NAMES.get(own, own)} doesn't run on {row['title']} ({PACK_NAMES[row['game']]})."
    if event is not None and event != own:
        return f"{EVENT_NAMES[event]} on {row['title']} needs the track's mode {pack_mode(event)}."
    return None


def pack_track_clean(track):
    """A Track Packs track as the hub keeps it: the catalogue's title, location 22, type "pack" (a client's own
    title and location are not trusted). TRACK unchanged when it is not one."""
    row = pack_row(track)
    if row is not None:
        track.update(title=row["title"], location=22, type="pack")
    return track


def pack_need(acc, track):
    """What ACC lacks to race TRACK: "" (nothing; an SSX 3 track), "pack" (no such track: the pack is not added), or
    "update" (another conversion: its content hash differs)."""
    row = pack_row(track)
    if row is None:
        return ""
    have = (acc.tracks or {}).get(row["engine"], "")
    if not have:
        return "pack"
    return "" if row["hash"][:PACK_HASH_SHOWN] == have[:PACK_HASH_SHOWN] else "update"


PACK_WORDS_MAX = 95     # the client's text field (pc/hub/hub.h kPcHubTextMax, 96 with its NUL)


def pack_need_words(needs, track):
    """The host's refusal (and the members' popup) for NEEDS ([(account, need)]) on TRACK, in the player's words: the
    names when they fit the client's text field (PACK_WORDS_MAX), else how many (each member's row has its mark)."""
    row = pack_row(track)
    pack = PACK_NAMES[row["game"]] if row else "the Track Pack"
    title = row["title"] if row else "this track"
    out = []
    for need, verb in (("pack", f"{pack} for {title}"), ("update", f"to update {pack}")):
        names = [a.name for a, n in needs if n == need]
        if names:
            out.append(f"{', '.join(names)} {'needs' if len(names) == 1 else 'need'} {verb}")
    if not out:
        return ""
    words = "; ".join(out)
    for tail in (" (Track Packs).", "."):
        if len(words) + len(tail) <= PACK_WORDS_MAX:
            return words + tail
    return f"{len([1 for _, n in needs if n])} riders need {pack} for {title} (Track Packs): see the roster."


def tracks_of(body, acc):
    """PUT /v1/me/tracks: the pack tracks ACC's client has ({engine: content hash's first hex digits}, from its
    manifests). @return whether they changed"""
    t = body.get("tracks")
    if not isinstance(t, dict) or len(t) > PACK_TRACKS_MAX:
        raise Fail(400, "bad_request", "Bad tracks.")
    out = {}
    for k, v in t.items():
        if not isinstance(k, str) or not ENGINE_RE.fullmatch(k) or not isinstance(v, str) or not HEX_RE.fullmatch(v):
            raise Fail(400, "bad_request", "Bad tracks.")
        out[k] = v[:PACK_HASH_SHOWN]
    changed = out != acc.tracks
    acc.tracks = out
    return changed


def pack_track_json(row, acc=None):
    """A catalogue track as /v1 gives it (the lobby's track browser): its game, engine, title, modes, the content
    hash's first PACK_HASH_SHOWN hex digits, its place in the menu, and what ACC lacks for it (`needs`)."""
    t = {"pack": row["pack"], "engine": row["engine"]}
    return {"game": row["game"], "pack": row["pack"], "engine": row["engine"], "title": row["title"],
            "modes": list(row["modes"]), "hash": row["hash"][:PACK_HASH_SHOWN], "order": row["order"],
            "needs": pack_need(acc, t) if acc is not None else ""}


# ---- round SJ: who a race holds (docs/online/HUB.md section 43) ----------------------------------------------------
# One rule for the hub and the race server: the server's is pc/net/format.cpp's kLineups (PcNetFormatCheck), this its
# twin, the same rows in the same order (the self-test reads format.cpp's table, when the fork's source is beside this
# file, and compares). Per format (a lobby's rules' "format"; "" a Race, Free Ride or a Marathon run): the humans
# (fewest, most), whether AI riders may fill the other slots, and Quick Match's own fewest (where Quick Match waits for
# more than a lobby may start with: a Jam waits for a second rider, a lobby's Jam starts alone). Free Ride and a
# Marathon run are humans only by their events' rules (Race: the AI fill is a Race's alone), as on the server. A
# lobby's start is refused, in the player's words (lineup_problem), when this table would refuse it, so a race server
# never starts for a line-up it rejects; descriptor_problem checks the descriptor against the same rows.
LINEUPS = {
    #  format      fewest  most  AI     Quick Match's fewest
    "":         (1,      6,    True,  1),       # a Race (AI riders or none), Free Ride, a Marathon run
    "jam":      (1,      6,    False, 2),       # ghosts, each rider's own clock: a Jam of one is a solo run (SJ)
    "showoff":  (2,      2,    False, 2),       # the 1v1
}
LINEUP_NAMES = {"": "A race", "jam": "Jam", "showoff": "Showoff"}
OLD_JAM_REFUSAL = b"format jam takes 2-6 humans"    # a race server before round SJ (its Jam: 2-6 humans)


def lineups():
    """LINEUPS as this hub's race server takes them: a server before round SJ (its exe has OLD_JAM_REFUSAL) takes a
    Jam of 2-6 humans only (server_keys reads its exe)."""
    if server_keys().get("jam_two"):
        return dict(LINEUPS, jam=(2,) + LINEUPS["jam"][1:])
    return LINEUPS


def lineup_problem(fmt, humans, ai=0):
    """Round SJ: why a race of format FMT ("" / jam / showoff) cannot start with HUMANS humans and AI AI riders, in
    the player's words ("Showoff is a 1v1: exactly 2 riders."), or None when it can."""
    fewest, most, ai_ok, _ = lineups().get(fmt or "", LINEUPS[""])
    if fewest <= humans <= most and (ai_ok or not ai):
        return None
    if fmt == "showoff":
        return f"Showoff is a 1v1: exactly {fewest} riders."
    if fewest <= humans <= most:
        return f"{LINEUP_NAMES.get(fmt, fmt)} has no AI riders."
    return f"{LINEUP_NAMES.get(fmt, fmt)} takes {fewest}-{most} riders" + \
        (" on this race server." if lineups() is not LINEUPS else ".")


def refusal_words(why):
    """Round SJ: a race server's refusal of its descriptor (its log's words, PcNetFormatCheck's and the others') in
    the player's words, for race.results' `reason` (the game's "Race did not start" popup)."""
    m = re.search(r"format (\w+) takes (?:exactly )?(\d+)(?:-(\d+))? humans", why or "")
    if m and m.group(1) == "showoff":
        return "The race server can't run this race: Showoff is a 1v1, exactly 2 riders."
    if m:
        lo, hi = m.group(2), m.group(3) or m.group(2)
        return f"The race server can't run this race: {LINEUP_NAMES.get(m.group(1), m.group(1))} needs {lo}-{hi} " \
            "riders there."
    if re.search(r"format showoff is a 1v1", why or ""):          # (a race server before round SJ)
        return "The race server can't run this race: Showoff is a 1v1, exactly 2 riders."
    return "The race server can't run this race with these settings."


def descriptor_lineup_problem(d):
    """Round SJ: PcNetFormatCheck's line-up (kLineups' row: lineups()) on a descriptor's keys D, in the server's
    words, or None."""
    try:
        h, ai, mission, riders = (int(d.get(k, "0")) for k in ("humans", "ai", "mission", "riders"))
    except ValueError:
        return "bad numbers"
    fmt = (d.get("format") or "none").split()[0]
    fmt = "" if fmt == "none" else fmt
    if fmt not in LINEUPS:
        return f"format {fmt}: not a format"
    fewest, most, ai_ok, _ = lineups()[fmt]
    fr = d.get("freeride", "0").strip() == "1"
    if fewest <= h <= most and (ai_ok or not (ai or mission or fr)):
        return None
    span = f"exactly {fewest}" if fewest == most else f"{fewest}-{most}"
    return f"format {fmt or 'none'} takes {span} humans{'' if ai_ok else ' and no AI'} (humans {h}, ai {ai}, " \
        f"mission {mission}, riders {riders}{', freeride 1' if fr else ''})"


def descriptor_problem(text):
    """Round HL2: the race server's own check (pc/net/format.cpp PcNetCourseCheck), on a descriptor's text: a path-2
    or free ride descriptor's mode and event are one event's, and its location is a course of that event. Round MR:
    a path-0 peak event (6-11) is a Marathon run (pc/net/marathon.cpp PcNetMarathonCheck): its peak's mode and start,
    humans only, one heat. Round SJ: then the format's line-up (PcNetFormatCheck: descriptor_lineup_problem)."""
    d = dict(line.split(" ", 1) for line in text.splitlines() if " " in line)
    return descriptor_course_problem(d) or descriptor_lineup_problem(d)


def descriptor_course_problem(d):
    """descriptor_problem's course and Marathon checks (rounds HL2, MR) on a descriptor's keys D."""
    try:
        loc, path, mode, event = (int(d.get(k, "-1")) for k in ("location", "path", "mode", "event"))
    except ValueError:
        return "bad numbers"
    if path == 0 and 6 <= event <= 11:
        run = "peakrace" if event <= 8 else "peakjam"
        peak = (event - 6) % 3
        if (mode, loc) != (EVENT_CODES[run][0], BACKCOUNTRY[peak]):
            return f"event {event} is mode {EVENT_CODES[run][0]}'s Marathon run from {BACKCOUNTRY[peak]}"
        if d.get("ai", "0").strip() != "0" or d.get("heats", "1").strip() != "1" or d.get("freeride") == "1":
            return "a Marathon run is humans only, one heat, no free ride"
        return None
    if path != 2 and d.get("freeride") != "1":
        return None
    name = next((e for e, codes in EVENT_CODES.items() if codes == (mode, event)), None)
    if name is None:
        return f"mode {mode} and event {event} are not one event's"
    if name in MARATHON:
        return "a Marathon run is on path 0"            # round MR
    if loc != 22 and name not in course_events(loc) and not (name == "freeride" and 17 <= loc <= 21):
        return f"location {loc} is not a {EVENT_NAMES[name]} course"
    return None


# Round HL2: the host launcher's lobby presets (ssx3_hub.bat / ssx3_hub_host.bat PRESET; --preset): a name, or keys as
# SSX3_HUB_TEST's rules: (event, loc, format, heats, score, contact, start, session, finish, ai), "/"-separated.
PRESETS = {"race": "event=race", "race-3heats": "event=race/heats=3/score=time",
           "slopestyle": "event=slopestyle/format=jam", "slopestyle-showoff": "event=slopestyle/format=showoff",
           "bigair": "event=bigair/format=jam", "bigair-showoff": "event=bigair/format=showoff",
           "superpipe": "event=superpipe/format=jam", "superpipe-showoff": "event=superpipe/format=showoff",
           "freeride": "event=freeride/session=300",
           # round FC: Free Ride on a course (Snow Jam; Crow's Nest, a Big Air course)
           "freeride-race": "event=freeride/loc=0/session=300", "freeride-bigair": "event=freeride/loc=8/session=300",
           # round EV: the backcountry's Race and Jam (Happiness: location 14)
           "bcrace": "event=race/loc=14", "bcjam": "event=bcjam/format=jam",
           "bcjam-showoff": "event=bcjam/format=showoff",
           # round MR: the Marathon runs (the table's Marathon rows: Peak 1, Peak 2, All Peak)
           "peak1race": "event=peakrace/loc=14", "peak2race": "event=peakrace/loc=15",
           "allpeaksrace": "event=peakrace/loc=16", "peak1jam": "event=peakjam/loc=14/format=jam",
           "peak2jam": "event=peakjam/loc=15/format=jam", "allpeaksjam": "event=peakjam/loc=16/format=jam",
           "peak1showoff": "event=peakjam/loc=14/format=showoff"}


def preset_settings(spec):
    """--preset SPEC (a PRESETS name, "K=V/K=V...", or @FILE of such lines, # comments): a lobby's {track, rules}.
    Raises ValueError with the reason."""
    spec = (spec or "").strip()
    if spec.startswith("@"):
        with open(spec[1:], encoding="utf-8", errors="replace") as f:
            spec = "/".join(x.split("#")[0].strip() for x in f if x.split("#")[0].strip())
    spec = PRESETS.get(spec.lower(), spec)
    kv = {}
    for part in filter(None, re.split(r"[/\s]+", spec)):
        k, sep, v = part.partition("=")
        if not sep or k not in ("event", "mode", "loc", "format", "heats", "score", "contact", "start", "session",
                                "finish", "ai"):
            raise ValueError(f"{part!r}: a preset is one of {', '.join(PRESETS)}, or keys event, mode, loc, format, "
                             "heats, score, contact, start, session, finish, ai (K=V, /-separated)")
        kv[k] = v
    event, mode = kv.get("event"), kv.get("mode")
    if event is not None and event not in EVENT_LOCATIONS:
        raise ValueError(f"event {event!r}: one of {', '.join(EVENT_LOCATIONS)}")
    if mode is not None and mode not in MODES:
        raise ValueError(f"mode {mode!r}: one of {', '.join(MODES)}")
    loc = int(kv["loc"]) if "loc" in kv else EVENT_LOCATIONS[event or "race"][0]
    # round TB: the location's first row of the track table; the event the preset names (round EV: a backcountry
    # track's mode names it), or its mode's, or the row's default mode's (Free Ride on the backcountry)
    c = course_of({"location": loc})
    if event is not None:       # round MR: the location's row that runs the event (a Marathon run: its own row)
        c = next((x for x in COURSES if x.location == loc and x.modes and event in TYPE_EVENTS[x.type].values()), c)
    if c is not None and mode is not None:
        if course_event(c, mode) is None:
            raise ValueError(f"{MODE_NAMES[mode]} doesn't run on location {loc} ({TYPE_NAMES[c.type]}).")
        event = course_event(c, mode)
    ev = event or (course_event(c, course_default(c)) if c is not None else "race")
    track = {"pack": -1, "location": loc, "engine": "", "title": "", "mode": pack_mode(ev),
             "type": c.type if c is not None else "race"}
    why = track_problem(track, event)
    if why:
        raise ValueError(why)
    event = track_event(track)
    rules = {"format": "showoff" if mode == "showoff" else kv.get("format", "jam")}
    for k in ("heats", "contact", "start", "session", "finish", "ai"):
        if k in kv:
            rules[k] = kv[k]
    if "score" in kv:
        rules["heat_score" if event in TRICK else "race_score"] = kv["score"]
    rules = rules_fit(rules, event, loc)
    why = mode_problem(track, rules)            # round TB: a mode the track's row offers
    if why:
        raise ValueError(why)
    return {"track": track, "rules": rules}


def rules_lines(r, event):
    """The descriptor's lines of rules R (RACE.md section 2; round OL1a's keys and OF1's / OM1a's)."""
    if event == "freeride":
        return ["freeride 1", f"start {r['start']}", f"session {r['session']}", f"finish {r['finish']}"]
    lines = [f"format {r['format']}"] if event in TRICK else []
    lines.append(f"heats {r['heats']}")
    if event in TRICK:
        lines.append(f"heat_score {r['heat_score']}")
    elif event not in MARATHON:             # round MR: a Marathon Race is one heat (race_score is mode 0's)
        lines.append(f"race_score {r['race_score']}")
    if event in TRICK and r.get("format") == "jam":
        return lines                        # round PM (fork issue #50): a Jam has no contact line (always ghosts)
    return lines + [f"contact {r['contact']}"]


def rules_log(r, event):
    """The rules as the log names them (hub_check's check_rules): the descriptor's lines, and a race's AI riders
    (round PM, fork issue #49: "AI riders on|off", the descriptor's `ai` count: the open slots, or 0)."""
    return rules_lines(r, event) + ([f"AI riders {'on' if r.get('ai', 1) else 'off'}"] if event == "race" else [])


SERVER_KEYS = {}
DROPIN_MARK = b"riders leave the hold"      # round HB3: in a race server whose drop-in launches the riders forward
DROPIN_HEATS_MARK = b"every heat drops in"  # round HB4: in a race server whose later heats and Marathon drop in too
# round HB3: a build id (host_build.py's: VERSION[.dev]+<fork8>[.local]) as the exe holds it, NUL-terminated
BUILD_ID_IN_EXE = re.compile(rb"(\d+\.\d+\.\d+(?:-[0-9A-Za-z.]+)?\+[0-9a-f]{8}[0-9A-Za-z.]*)\x00")


def server_keys():
    """What the race server takes. Round OL1a's keys (heats, heat_score, race_score, contact) are sent until a server
    refuses one (the descriptor's parser refuses a key it does not know: "unknown key" in its log, before round OL1a):
    then they are held back (logged) and that race's server starts again (Race.refused_rules). Jam: the exe's own
    refusal ("format jam is not available yet", round OM1a) means it does not run Jam (round OM1b's). Round SJ: an
    exe with OLD_JAM_REFUSAL takes a Jam of 2-6 humans only ("jam_two": lineups()). Round HB3: "dropin" (the exe's
    DROPIN_MARK) and "builds", the build ids the exe holds (its own: a client of that build sends it as
    X-SSX3-Build). Round HB4: "dropin_heats" (the exe's DROPIN_HEATS_MARK: it takes "dropin 2")."""
    if not SERVER_KEYS:
        try:
            exe = open(ARGS.exe, "rb").read() if ARGS.exe else b""
        except OSError:
            exe = b""
        SERVER_KEYS["ol1a"] = True
        SERVER_KEYS["jam"] = b"format jam is not available yet" not in exe and bool(exe)
        SERVER_KEYS["jam_two"] = OLD_JAM_REFUSAL in exe      # round SJ: a server before SJ: a Jam of 2-6 only
        SERVER_KEYS["ubers"] = UBERS_MARK in exe             # round DS: the descriptor's ubers lines
        SERVER_KEYS["tracks"] = TRACK_MARK in exe            # round TN: the descriptor's track line (Track Packs)
        SERVER_KEYS["dropin"] = DROPIN_MARK in exe           # round HB3: the drop-in start as 0.8.2 rides it
        SERVER_KEYS["dropin_heats"] = DROPIN_HEATS_MARK in exe   # round HB4: every heat, and the Marathon (0.8.3)
        SERVER_KEYS["min_humans"] = MIN_HUMANS_MARK in exe   # round R2: a ranked match's min_humans and call-off
        # round HB3: its build id (not pc/net/nettest.cpp's input log's 0.0.0-test+00000000)
        SERVER_KEYS["builds"] = {m.decode() for m in BUILD_ID_IN_EXE.findall(exe) if not m.startswith(b"0.0.0-")}
        log(f"race server: Jam {'runs' if SERVER_KEYS['jam'] else 'not available yet (round OM1b)'}"
            + (" (2-6 humans: a race server before round SJ)" if SERVER_KEYS["jam_two"] else ""))
    return SERVER_KEYS


CODE_CHARS = "ABCDEFGHJKMNPQRSTUVWXYZ23456789"      # no 0 O 1 I L
NAME_RE = re.compile(r"^[A-Za-z0-9_-]{3,12}$")

LOCK = threading.RLock()


class ThreadValue(threading.local):
    """The current request's header (each request runs on a thread of its own)."""
    value = ""

    def get(self):
        return self.value

    def set(self, v):
        self.value = v


BUILD, DATA = ThreadValue(), ThreadValue()
ARGS = None


def log(msg):
    print(time.strftime("%H:%M:%S"), msg, flush=True)


class Account:
    @property
    def queue_key(self):
        """The first of queue_keys (an old client's one search): (event, format, "") or ("ranked", "", ladder)."""
        return self._qkeys[0]

    @queue_key.setter
    def queue_key(self, key):
        self._qkeys = [key]

    @property
    def queue_keys(self):
        """Round MM (HUB.md 57): every queue this search waits in, all Quick Match or all ranked (a list of
        queue_key's tuples); the first match found takes the account out of all of them."""
        return self._qkeys

    @queue_keys.setter
    def queue_keys(self, keys):
        self._qkeys = list(keys) or [("race", "", "")]

    def __init__(self, aid, name, provider="dev"):
        self.id, self.name = aid, name
        self.provider = provider               # round H5: "discord" / "email" (the device flow), "dev" (auth/dev)
        self.name_set = bool(name)             # a new device-flow account picks its rider name first
        self.name_changed = 0.0
        self.riders = [4, 0, 8, 5, 9, 6]       # the game's default list until PUT /v1/me/riders
        self.looks = [[] for _ in range(6)]    # round H4: each rank's look, its shown bolt ids ([]: default gear)
        self.ubers = None                      # round DS: each rank's career uber tricks ([]: the defaults); None:
                                               # this client sent none (a build before DS: no ubers lines then)
        self.events = None                     # the open event stream's queue
        self.ticket = None
        self.queue_key = ("race", "", "")       # round OL1b: Quick Match's event and format; round R2: the ranked
                                               # ladder ("": Quick Match; then the key is ("ranked", "", ladder))
        self.unranked_ok = False                # round R2: took the ranked queue's "Race unranked with them?"
        self.ranked_mate = None                 # round R2: the other rider of a ranked Race duo (one ticket)
        self.lobby = None
        self.race = None
        self.build = ""                        # the X-SSX3-Build and X-SSX3-Data of its newest call (round H3)
        self.data = ""
        self.discord_id, self.discord_name = "", ""     # round AH: the Discord id bound by an invite, its username
        self.created = time.time()
        self.banned = ""                       # round AH: the admin's ban (its reason): no sign-in
        self.invite = ""                       # round AH: the invite's note that let it in
        # round HL (fork issue #6): the last time the account showed life (its event stream open, or a call), and a
        # lobby it is kept in only for its race (a restarted game rode back in by Rejoin Race): it leaves at the end.
        # Round PT: on the monotonic clock (time.monotonic), as every time-out of this process: a wall clock that
        # steps (NTP, a VM's time sync) never cuts an absence short or stretches it
        self.seen = time.monotonic()
        self.stale_lobby = None
        self.tracks = None                     # round TO: the pack tracks its client has ({engine: hash's first
                                               # hex digits}: PUT /v1/me/tracks); None: it sent none (none, then)
        self.prefs = dict(PREFS_DEFAULT)       # round R1: the profile's prefs (RANKED.md 6.2, 7.1: hidden, title,
                                               # frame, banner, featured_run)
        # round S2 (SOCIAL.md 4): its party (Party or None), its busy flag (what, until: monotonic), when its last race
        # ended (monotonic: a party's time-out counts again from there), its game restarted during its party's race
        self.party, self.busy, self.race_done_at, self.party_boot = None, ("", 0.0), 0.0, False


class State:
    def __init__(self):
        self.accounts, self.lobbies, self.races = {}, {}, {}
        self.tokens = {}                        # round H5: access token -> (account, expires, family or None)
        self.refresh = {}                       # the SHA-256 of a refresh token (current or spent) -> its family
        self.families, self.devices, self.identities = {}, {}, {}
        self.queue = []                         # [(account, joined)] in queue order
        self.next_id, self.next_lobby, self.next_race, self.next_ticket = 1001, 1, 1, 1
        self.port = 0
        # round AH: the alpha's invites (hash -> record), banned Discord ids (no account yet), OAuth states and invite
        # tickets in flight (one-time, 10 min), the maintenance message, the race cap, crash reports a day
        self.invites, self.bans, self.oauth, self.tickets = {}, {}, {}, {}
        self.maintenance, self.max_races, self.crashes = "", 0, {}
        self.waiting = False                    # Quick Match waits for a free race server (the cap)
        self.prefs_imported_at = 0.0            # round R1: the website's profile prefs imported (0: not yet: every
                                                # rider hidden to others; RANKED.md 6.5, the review's B1)
        # round S1 (SOCIAL.md 7.1): friends, requests, declines, blocks, the social prefs (the social file); the
        # released names' holds (the state file); memory only: the cancels' times (monotonic), each account's
        # requests sent today, the presence signatures, the dirty set, each viewer's last snapshot hash, the viewers
        # held while racing, a save to retry, a social file not to save over; the instance id (status.instance)
        self.friends = {}                       # account id -> {friend's id: since (wall clock)}
        self.requests = {}                      # (from, to) -> {at (wall clock), delivered, quiet}
        self.declines = {}                      # (by, from) -> until (wall clock)
        self.blocks = {}                        # (by, whom) -> at (wall clock)
        self.social_prefs = {}                  # account id -> {requests, appear_offline, party_open} (set ones)
        self.names_held = {}                    # a released name, lower case -> [account id, until (wall), the name]
        self.social_cancels, self.social_day = {}, {}
        self.social_sigs, self.social_hash, self.social_dirty, self.social_held = {}, {}, set(), set()
        self.social_save_due, self.social_ro, self.social_expired_at = False, False, 0.0
        self.instance = secrets.token_hex(8)
        # round S2 (SOCIAL.md 4, 5.1; memory only): the parties (id -> Party), the social invites (id -> record; apart
        # from the alpha's sign-up S.invites), the invite cooldowns after a decline ((inviter, friend) -> until), each
        # inviter's invites of the last minute, the party.updated held for a racer (its reason)
        self.parties, self.next_party, self.social_invites = {}, 1, {}
        self.invite_cooldowns, self.invite_sent, self.party_due = {}, {}, {}

    def push(self, acc, kind, data):
        if acc is not None and acc.events is not None:
            acc.events.put((kind, data))


S = State()


# ---- sign-in (round H5): the device flow, access / refresh tokens, rider names --------------------------------------
#
# The device flow (HUB.md section 7.1; RFC 8628's shape): POST /v1/auth/device gives the game a device code (secret:
# it polls with it) and a user code (shown in the game, confirmed on the stub's page /device, or by the --ctl file's
# `approve CODE`, or after --auto-approve seconds). The page stands in for Discord / email: an "identity" is any text,
# the same identity the same account. A new account picks its rider name (PUT /v1/me/name) before it can queue or
# join a lobby. Tokens are opaque random strings: the access token (Bearer, --access-ttl s) lives in memory; the
# refresh token (--refresh-ttl s) is kept only as its SHA-256, in a family (one sign-in on one device). Each refresh
# rotates it: the old one is spent, and a spent one coming back revokes the family (a copied token), except the
# newest spent one within GRACE s (its reply lost on the way: a new pair again). Logout, the reuse, and the --ctl
# file's `revoke NAME` revoke families (an `auth.revoked` event, then the account's event stream closes); `expire NAME`
# ends them as if their time had run out. An event stream closes when its access token stops being valid, so the game
# refreshes (or finds it is signed out) within about 10 s. --state FILE keeps the accounts, the names, the Riders lists,
# the identities' hashes and the live families' hashes across restarts. No token is ever written or logged.

USER_CODE_CHARS = "BCDFGHJKLMNPQRSTVWXZ"     # RFC 8628 section 6.1: consonants only (no words); shown as XXXX-XXXX
PROVIDERS = {"discord": "Discord", "email": "Email"}
RESERVED = {"ai", "airider", "admin", "server", "host", "system", "guest", "player", "ssx", "ssx3", "ea", "easports",
            "online", "moderator", "support", "staff", "official", "nobody", "unknown",
            "requests", "recent",              # round S1: /v1/friends/requests, /v1/riders/recent (SOCIAL.md 7.2)
            "moby", "kaori", "allegra", "mac", "zoe", "griff", "elise", "nate", "psymon", "viggo"}
BLOCKED = ("admin", "moderator", "official", "staff")     # in any name (the real service's filter has its own list)
GRACE = 60.0
KEEPALIVE = 10                                   # an event stream's keep-alive, seconds


def digest(token):
    return hashlib.sha256(str(token).encode()).hexdigest()


def name_problem(name, dev=False):
    """@return (status, word, message) when @p name cannot be a rider name, else None (@p dev: auth/dev's test names,
    no reserved list)."""
    if not 3 <= len(name) <= 12:
        return 400, "name_invalid", "Names are 3 to 12 characters."
    if not NAME_RE.match(name):
        return 400, "name_invalid", "Use letters, digits, - and _ only."
    if not name[0].isalnum():
        return 400, "name_invalid", "Start with a letter or a digit."
    low = name.lower()
    if not dev and (low in RESERVED or re.fullmatch(r"rider[0-9]*", low) or any(b in low for b in BLOCKED)):
        return 400, "name_reserved", "That name is reserved. Try another."
    return None


def name_owner(name):
    low = name.lower()
    return next((a for a in S.accounts.values() if a.name_set and a.name.lower() == low), None)


def name_verdict(name, acc=None, renaming=False, force=False):
    """H3 (round LB2; WEB.md 3.5): may ACC (None: anyone) take the rider name NAME? The one check behind GET
    /v1/names/{name}, PUT /v1/me/name and the internal API's names and rename. In order: the name's form and the
    reserved list; RENAMING: a test name (online_name) never changes; another account's name (case-insensitive:
    name_owner); RENAMING and not FORCE (an admin's rename): the cooldown (--name-cooldown, 30 days) after a change
    (name_changed 0: never changed, no cooldown; at 30 days the same as before).
    @return None (it may), or the Fail to raise: its `extra` the suggestions of a taken name, and on a cooldown's
    `until` (Unix seconds) its end (the internal API's reply; /v1's replies are unchanged)."""
    bad = name_problem(name)
    if bad:
        return Fail(*bad)
    if renaming and acc is not None and acc.provider == "dev":
        return Fail(409, "not_allowed", "A test name (online_name) does not change here.")
    owner = name_owner(name)
    if (owner is not None and owner is not acc) or name_held(name, acc):    # round S1: a released name's hold
        return Fail(409, "name_taken", "That name is taken. Try another.", {"suggestions": suggestions(name)})
    if (renaming and acc is not None and not force and acc.name_set and acc.name != name and acc.name_changed
            and time.time() - acc.name_changed < ARGS.name_cooldown and not name_revert(name, acc)):
        f = Fail(429, "name_cooldown", "A rider name changes once every 30 days.")
        f.until = acc.name_changed + ARGS.name_cooldown
        return f
    return None


def name_held(name, acc=None):
    """Round S1 (SOCIAL.md 7.2, Q-S11): NAME is a released name held for another account than ACC (30 days after its
    owner's rename: a stale name from a results card or a held snapshot never reaches another rider)."""
    h = S.names_held.get(name.lower())
    return h is not None and h[1] > time.time() and (acc is None or h[0] != acc.id)


def name_revert(name, acc):
    """Round S2 (the S1 open question, decided): NAME is a name ACC gave up, still in its 30-day hold: ACC may take it
    back at once (a revert), without the rename cooldown and without starting a new one."""
    h = S.names_held.get(name.lower())
    return acc is not None and h is not None and h[1] > time.time() and h[0] == acc.id


def name_take(acc, name, cooldown=True):
    """ACC takes the rider name NAME (name_verdict said it may). COOLDOWN: the change starts the account's cooldown (an
    admin's forced rename leaves it as it was: the rider may pick a better name at once). Round S1: the name it
    gives up is held for it for 30 days (NAME_HOLD_S; only it can take it back). Round S2: taking back a name of its
    own still held (name_revert) starts no cooldown (the rename's own runs on)."""
    if name_revert(name, acc):
        cooldown = False
    old = acc.name if acc.name_set else ""
    if old and old.lower() != name.lower():
        S.names_held[old.lower()] = [acc.id, time.time() + NAME_HOLD_S, old]
    S.names_held.pop(name.lower(), None)
    acc.name, acc.name_set = name, True
    if cooldown:
        acc.name_changed = time.time()
    log(f"account {acc.id}: named {name}")
    save_state()


def suggestions(name):
    """Three free names near @p name (a taken name's reply)."""
    base = re.sub(r"[^A-Za-z0-9_-]", "", name).lstrip("-_")[:9] or "Snow"
    out = []
    for _ in range(200):
        cand = f"{base}{secrets.randbelow(1000)}"
        if len(out) == 3:
            break
        if cand not in out and not name_problem(cand) and not name_owner(cand) and not name_held(cand):
            out.append(cand)
    return out


class Family:
    """One sign-in on one device: its refresh token's hash, the spent ones, when it ends, and whether it is revoked."""

    def __init__(self, acc, device, fid=None):
        self.id = fid or secrets.token_hex(8)
        self.acc, self.device = acc, device
        self.current, self.spent = "", {}           # hashes; spent: hash -> when
        self.expires, self.revoked = 0.0, ""
        self.created = self.used = time.time()      # round LB2: the sign-in's start and its newest token (WEB.md H2)


class Device:
    """A device sign-in waiting for its user code's confirmation."""

    def __init__(self, provider):
        self.code = secrets.token_urlsafe(32)
        self.user = "".join(secrets.choice(USER_CODE_CHARS) for _ in range(8))
        self.provider = provider
        self.created = time.time()
        self.expires = self.created + ARGS.device_ttl
        self.status, self.acc = "pending", None
        self.reason = ""                        # round AH: why it was declined (the game shows it)
        self.tries = 0                          # round AH: wrong invite codes for this game's code

    def shown(self):
        return f"{self.user[:4]}-{self.user[4:]}"


def issue(acc, fam):
    """A new access token, and for a family a new refresh token (the old one spent). @return the reply's object"""
    now = time.time()
    access = secrets.token_urlsafe(24)
    S.tokens[access] = (acc, now + ARGS.access_ttl, fam)
    out = {"access": access, "expires_in": int(ARGS.access_ttl), "me": me_json(acc), "status": status_json()}
    if fam is not None:
        fam.used = now                          # round LB2: the device's last use (the internal API's families)
        if fam.current:
            fam.spent[fam.current] = now
        refresh = secrets.token_urlsafe(32)
        fam.current = digest(refresh)
        fam.expires = now + ARGS.refresh_ttl
        S.refresh[fam.current] = fam
        out.update(refresh=refresh, refresh_expires_in=int(ARGS.refresh_ttl))
        save_state()
    return out


def access_account(token):
    """The account of a live access token, else None (expired or revoked ones are dropped)."""
    t = S.tokens.get(token or "")
    if t is None:
        return None
    acc, expires, fam = t
    if time.time() >= expires or (fam is not None and (fam.revoked or time.time() >= fam.expires)):
        S.tokens.pop(token, None)
        return None
    return acc


def revoke_family(fam, why):
    if fam.revoked:
        return
    fam.revoked = why
    for k in [k for k, (_, _, f) in S.tokens.items() if f is fam]:
        del S.tokens[k]
    log(f"auth: {fam.acc.name or fam.acc.id}: a sign-in revoked ({why})")
    save_state()


def refresh_tokens(token, boot=False):
    """POST /v1/auth/refresh: rotation (see the section's comment). Round HL (fork issue #6): @p boot, a game's first
    sign-in since it started: what the account was in before (a game closed) is dropped (drop_stale)."""
    h = digest(token or "")
    fam = S.refresh.get(h)
    now = time.time()
    if fam is None:
        raise Fail(401, "signed_out", "Sign in again.")
    if fam.revoked:
        raise Fail(401, "signed_out", "You were signed out. Sign in again.")
    if h != fam.current:
        newest = max(fam.spent.values()) if fam.spent else 0.0
        if not (fam.spent.get(h) == newest and now - newest < GRACE):
            revoke_family(fam, "a spent refresh token came back")
            raise Fail(401, "signed_out", "Your sign-in was used somewhere else. Sign in again.")
        log(f"auth: {fam.acc.name or fam.acc.id}: the newest spent refresh token again (grace): a new pair")
    if now >= fam.expires:
        raise Fail(401, "signed_out", "Your sign-in expired. Sign in again.")
    if boot:
        log(f"auth: {fam.acc.name or fam.acc.id}: a new game session (the stored sign-in's first renewal)")
        drop_stale(fam.acc, "a new game session", boot=True)
    return issue(fam.acc, fam)


def revoke_account(acc, why, message):
    party_leave(acc, f"{acc.name} left the party")     # round S2 (SOCIAL.md 4.9): first (the leader's role passes)
    leave_everything(acc)
    for fam in [f for f in S.families.values() if f.acc is acc and not f.revoked]:
        revoke_family(fam, why)
    for k in [k for k, (a, _, _) in S.tokens.items() if a is acc]:
        del S.tokens[k]
    S.push(acc, "auth.revoked", {"reason": message})
    S.push(acc, None, None)                     # then its event stream closes


def device_start(body, here):
    """POST /v1/auth/device. HERE: the IP:PORT the request came in on (round XH1: the page's address, so a game on
    another PC is sent to an address it reaches)."""
    provider = str(body.get("provider") or "discord").lower()
    if provider not in PROVIDERS:
        raise Fail(400, "not_allowed", "No such sign-in.")
    if ARGS.alpha and provider != "discord":    # round AH: the alpha signs in with Discord only (D1)
        raise Fail(400, "not_allowed", "The alpha signs in with Discord only.")
    if len(S.devices) >= DEVICES_MAX:
        raise Fail(503, "busy", "Too many sign-ins are waiting. Try again in a minute.")
    d = Device(provider)
    while any(x.user == d.user for x in S.devices.values()):
        d = Device(provider)
    S.devices[d.code] = d
    log(f"auth: device sign-in {d.shown()} ({PROVIDERS[provider]}) waits {ARGS.device_ttl:g} s")
    url = f"{DISCORD['public']}/device" if ARGS.alpha else f"http://{here}/device"
    return {"device_code": d.code, "user_code": d.shown(), "verify_url": url,
            "verify_url_complete": f"{url}?code={d.shown()}", "interval": ARGS.device_interval,
            "expires_in": int(ARGS.device_ttl)}


def device_token(body):
    d = S.devices.get(str(body.get("device_code") or ""))
    if d is None:
        raise Fail(410, "expired_token", "That sign-in is no longer waiting. Start again.")
    if time.time() >= d.expires:
        S.devices.pop(d.code, None)
        raise Fail(410, "expired_token", "The code expired. Start again for a new one.")
    if d.status == "denied":
        S.devices.pop(d.code, None)
        raise Fail(403, "access_denied", d.reason or "Sign-in was declined.")
    if d.status == "pending":
        raise Fail(428, "authorization_pending", "Waiting for the code to be confirmed.")
    S.devices.pop(d.code, None)
    if d.acc.banned or d.acc.id not in S.accounts:    # round AH: banned or deleted since the approval
        S.devices.pop(d.code, None)
        raise Fail(403, "banned", "This account can't sign in to the alpha.")
    fam = Family(d.acc, PROVIDERS[d.provider])
    S.families[fam.id] = fam
    log(f"auth: {d.acc.name or 'account ' + str(d.acc.id)} signed in ({fam.device}, device {d.shown()})")
    drop_stale(d.acc, "a new sign-in")          # round HL (fork issue #6): a game with no stored sign-in
    return issue(d.acc, fam)


def approve(user, identity=None, deny=False):
    """Confirms (or declines) the waiting device sign-in of user code @p user as @p identity (none: a new account).
    @return (ok, message)"""
    u = re.sub(r"[^A-Z]", "", str(user).upper())
    d = next((x for x in S.devices.values() if x.user == u and x.status == "pending" and time.time() < x.expires),
             None)
    if d is None:
        return False, "No sign-in is waiting for that code (it may have expired)."
    if deny:
        d.status = "denied"
        log(f"auth: device sign-in {d.shown()} declined")
        return True, "Declined. The game shows it."
    identity = str(identity or "").strip()[:64] or f"new-{secrets.token_hex(6)}"
    key = digest(d.provider + ":" + identity.lower())     # identities are kept as hashes only
    acc = S.identities.get(key)
    if acc is None:
        acc = Account(S.next_id, "", d.provider)
        S.next_id += 1
        S.accounts[acc.id] = acc
        S.identities[key] = acc
        log(f"account {acc.id}: new ({PROVIDERS[d.provider]} stand-in)")
    d.status, d.acc = "approved", acc
    log(f"auth: device sign-in {d.shown()} approved for {acc.name or 'account ' + str(acc.id)}")
    save_state()
    return True, f"Signed in{' as ' + acc.name if acc.name_set else ''}. Go back to the game."


def find_accounts(what):
    if what == "all":
        return list(S.accounts.values())
    return [a for a in S.accounts.values() if str(a.id) == what or (a.name and a.name.lower() == what.lower())]


def ctl_command(line):
    """One --ctl line (not exit), or one admin command (round AH: --admin-sock, tools/online/hub_admin.py). Under LOCK.
    @return what it did (an invite's code only here: never logged)"""
    w = line.split()
    if not w:
        return "nothing to do"
    if w[0] in ADMIN_COMMANDS:                  # round AH: the alpha's admin commands
        return ADMIN_COMMANDS[w[0]](w[1:], line.split(None, 1)[1] if len(w) > 1 else "")
    if w[0] == "approve" and ARGS.alpha:        # round AH: the alpha approves through Discord only
        return "approve: not in alpha mode (sign-ins go through Discord)"
    if w[0] == "approve" and len(w) >= 2:
        if w[1] == "all":
            codes = [d.user for d in S.devices.values() if d.status == "pending"]
            return f"approve all: {[approve(c)[1] for c in codes]}"
        return f"approve: {approve(w[1], ' '.join(w[2:]) or None)[1]}"
    if w[0] == "deny" and len(w) == 2:
        return f"deny: {approve(w[1], deny=True)[1]}"
    if w[0] in ("revoke", "expire") and len(w) == 2:
        accs = find_accounts(w[1])
        for acc in accs:
            if w[0] == "revoke":
                account_revoke(acc)
            else:
                for fam in S.families.values():
                    if fam.acc is acc:
                        fam.expires = min(fam.expires, time.time())
                for k in [k for k, (a, _, _) in S.tokens.items() if a is acc]:
                    S.tokens[k] = (acc, 0.0, S.tokens[k][2])
        save_state()
        return f"{w[0]}: {', '.join(a.name or str(a.id) for a in accs) or 'no such account'}"
    if w[0] == "end":                           # round OL1b: end [CODE]: as each (or that) lobby's host's End match
        ended = [lb.code for lb in list(S.lobbies.values()) if (len(w) < 2 or w[1] == "all" or lb.code == w[1].upper())
                 and lb.race is not None and lb.race.end_by_host()]
        if len(w) >= 2 and w[1] == "all":       # round AH: and every Quick Match race (the kill switch's first level)
            for r in list(S.races.values()):
                if r.lobby is None and r.end_by_host():
                    ended.append(f"race {r.id}")
        return f"end: {', '.join(ended) or 'no match under way'}"
    return f"unknown command {line!r} (help: the commands)"


# ---- round AH: the admin's commands (the --ctl file's and --admin-sock's; tools/online/hub_admin.py) ----------------

def when(t):
    return time.strftime("%Y-%m-%d %H:%M", time.localtime(t)) if t else "-"


def find_one(what):
    """An account by id, rider name or discord:ID. @return (account or None, message)"""
    if what.startswith("discord:"):
        accs = [a for a in S.accounts.values() if a.discord_id and a.discord_id == what[8:]]
    else:
        accs = find_accounts(what) if what != "all" else []
    if len(accs) != 1:
        return None, f"no single account {what!r} ({len(accs)} match)"
    return accs[0], ""


def adm_help(w, rest):
    return ("commands: status | invite [NOTE] | invites | uninvite NOTE | accounts | kick WHO | ban WHO [REASON] | "
            "unban WHO | delete WHO | revoke WHO|all | expire WHO|all | maintenance MESSAGE | maintenance off | "
            "max-races N | races | end CODE|all | records ... (round LB1: `records help`) | packs [reload] (round "
            "TO) | social WHO | social clear-requests WHO (round S1)   (WHO: an account id, a rider name or "
            "discord:ID)")


def adm_status(w, rest):
    live = live_races()
    on = sorted((a for a in S.accounts.values() if a.events is not None), key=lambda a: a.id)
    accepted = ", ".join(build_label(b) for b in ARGS.builds.split(",")) if ARGS.builds not in ("", "*") else "any"
    return (f"accounts {len(S.accounts)}, signed-in streams {len(on)}, "
            f"searching {len(S.queue)}, lobbies {len(S.lobbies)}, races {len(live)} of "
            f"{S.max_races or 'no cap'}, invites {sum(not i['used_by'] for i in S.invites.values())} unused; "
            f"maintenance: {S.maintenance or 'off'}\n"         # round VS: the builds
            f"builds accepted: {accepted}; signed in: {len(on) or 'none'}"
            + "".join(f"\n  {a.name or a.id}: {build_label(a.build)}" for a in on))


# Round LB2: each admin verb's work is one function (account_kick, account_ban, ..., invite_make, maintenance_set),
# called by the admin socket's command (its text) and by the website's internal API (its JSON, HUB.md section 40):
# one implementation of each rule. Each returns whether anything changed (the internal API's "changed").

def account_live(acc):
    """The account has a sign-in, a token or an open event stream (something a kick would end)."""
    return (acc.events is not None or any(a is acc for a, _, _ in S.tokens.values())
            or any(f.acc is acc and not f.revoked for f in S.families.values()))


def account_kick(acc):
    """Signs ACC out everywhere (it may sign in again; a ban keeps it out). @return it was signed in"""
    live = account_live(acc)
    revoke_account(acc, "kicked by the admin", "You were signed out of the SSX 3 alpha.")
    save_state()
    return live


def account_revoke(acc):
    """The --ctl file's `revoke`: ACC's sign-ins revoked (as a kick, the service's words). @return it was signed in"""
    live = account_live(acc)
    revoke_account(acc, "revoked by the service", "You were signed out by SSX 3 Online. Sign in again.")
    save_state()
    return live


def account_ban(acc, reason):
    """ACC can't sign in (REASON, 80 characters, for the admin); its sign-ins end. A banned account stays banned with
    its first reason. @return it changed"""
    if acc.banned:
        return False
    acc.banned = reason[:80] or "banned"
    revoke_account(acc, "banned", "This account can't sign in to the alpha.")
    social_ban(acc)                             # round S1 (SOCIAL.md 7.5): its requests dropped; hidden while banned
    save_state()
    log(f"admin: account {acc.id} banned")
    return True


def account_unban(acc):
    changed = bool(acc.banned)
    acc.banned = ""
    save_state()
    return changed


def discord_ban(discord_id, reason, on=True):
    """A Discord id with no account yet banned (ON) or unbanned. @return it changed"""
    changed = (discord_id in S.bans) != on
    if on and changed:
        S.bans[discord_id] = reason[:80] or "banned"
    elif not on:
        S.bans.pop(discord_id, None)
    save_state()
    return changed


def account_delete(acc):
    """Deletion on request (ALPHA.md 6.9): the account, its sign-ins and identity; its invite stays, used. Its runs
    stay in the records, as "Deleted rider" (LEADERBOARDS.md section 8)."""
    revoke_account(acc, "deleted", "This account was deleted.")
    social_forget(acc)                          # round S1 (SOCIAL.md 7.1, 7.6): the social file first, then the state
    for k in [k for k, a in S.identities.items() if a is acc]:
        del S.identities[k]
    for k in [k for k, f in S.families.items() if f.acc is acc]:
        fam = S.families.pop(k)
        for h in [fam.current] + list(fam.spent):
            S.refresh.pop(h, None)
    S.accounts.pop(acc.id, None)
    save_state()
    if RECORDS is not None:                     # round R1 (RANKED.md 7.4): its XP, level, unlocks and ranks go; its
        try:                                    # races and runs stay ("Deleted rider"), so nobody else's changes
            with RECORDS.mu, RECORDS.tx():
                for t in ("xp_events", "levels", "unlocks", "ratings", "penalties", "rating_events"):
                    RECORDS.db.execute(f"DELETE FROM {t} WHERE account_id = ?", (acc.id,))
        except Exception as e:
            log(f"admin: account {acc.id}: records: {type(e).__name__}: {e}")
    log(f"admin: account {acc.id} deleted")


def invite_make(note):
    """A new invite (NOTE: printable ASCII, 60 characters; default "invite N"). @return (code, note): the code is
    shown once, to the caller; the state keeps its hash only, and no log has it"""
    note = re.sub(r"[^ -~]", "", note)[:60].strip() or f"invite {len(S.invites) + 1}"
    code = "-".join("".join(secrets.choice(CODE_CHARS) for _ in range(5)) for _ in range(2))
    S.invites[digest(code)] = {"note": note, "created": time.time(), "used_by": 0, "used_at": 0.0, "discord": ""}
    save_state()
    log(f"admin: an invite made ({note})")
    return code, note


def invite_withdraw(note):
    """Withdraws the unused invites with the note NOTE. @return how many"""
    hit = [k for k, i in S.invites.items() if i["note"] == note.strip() and not i["used_by"]]
    for k in hit:
        del S.invites[k]
    save_state()
    return len(hit)


def maintenance_set(message):
    """The kill switch's first level: MESSAGE (200 characters) on, "" off. @return it changed"""
    message = message.strip()[:200]
    changed = message != S.maintenance
    S.maintenance = message
    save_state()
    log(f"admin: maintenance {'on: ' + S.maintenance if S.maintenance else 'off'}")
    return changed


def adm_invite(w, rest):
    code, note = invite_make(rest)
    return f"invite {code} ({note}): one sign-in binds it to that Discord account"


def adm_invites(w, rest):
    rows = []
    for i in sorted(S.invites.values(), key=lambda x: x["created"]):
        acc = S.accounts.get(i["used_by"])
        used = (f"used {when(i['used_at'])} by {acc.name or acc.id if acc else 'a deleted account'}"
                if i["used_by"] else "unused")
        rows.append(f"  {i['note']}: made {when(i['created'])}, {used}")
    return "invites:\n" + ("\n".join(rows) or "  none")


def adm_uninvite(w, rest):
    return f"uninvite: {invite_withdraw(rest)} unused invite(s) {rest.strip()!r} withdrawn"


def adm_accounts(w, rest):
    rows = [f"  {a.id} {a.name or '(no name yet)'}: Discord {a.discord_name or '-'} ({a.discord_id or '-'}), "
            f"since {when(a.created)}, invite {a.invite or '-'}{', BANNED: ' + a.banned if a.banned else ''}"
            f"{', in a lobby' if a.lobby else ''}{', racing' if a.race and a.race.state == 'racing' else ''}"
            f"{', signed in' if a.events is not None else ''}"
            f"{', build ' + build_label(a.build) if a.build else ''}"       # round VS: its newest call's
            for a in sorted(S.accounts.values(), key=lambda a: a.id) if a.provider != "dev"]
    return "accounts:\n" + ("\n".join(rows) or "  none")


def adm_kick(w, rest):
    acc, why = find_one(rest.strip())
    if acc is None:
        return f"kick: {why}"
    account_kick(acc)
    return f"kick: {acc.name or acc.id} signed out (they may sign in again: ban keeps them out)"


def adm_ban(w, rest):
    if not w:
        return "ban WHO [REASON]"
    reason = " ".join(w[1:])[:80] or "banned"
    acc, why = find_one(w[0])
    if acc is None and w[0].startswith("discord:") and w[0][8:].isdigit():
        discord_ban(w[0][8:], reason)           # a Discord id with no account yet
        return f"ban: Discord id {w[0][8:]} can't sign in ({S.bans[w[0][8:]]})"
    if acc is None:
        return f"ban: {why}"
    account_ban(acc, reason)
    return f"ban: {acc.name or acc.id} ({acc.banned})"


def adm_unban(w, rest):
    what = rest.strip()
    if what.startswith("discord:") and what[8:] in S.bans:
        discord_ban(what[8:], "", on=False)
        return f"unban: Discord id {what[8:]}"
    acc, why = find_one(what)
    if acc is None:
        return f"unban: {why}"
    account_unban(acc)
    return f"unban: {acc.name or acc.id}"


def adm_delete(w, rest):
    """Deletion on request (ALPHA.md 6.9): the account, its sign-ins and identity; its invite stays, used."""
    acc, why = find_one(rest.strip())
    if acc is None:
        return f"delete: {why}"
    account_delete(acc)
    return f"delete: account {acc.id} ({acc.name or 'no name'}) deleted"


def adm_maintenance(w, rest):
    maintenance_set("" if rest.strip() in ("", "off") else rest)
    return f"maintenance: {S.maintenance or 'off'} (running races finish; queue and lobby calls refused while on)"


def adm_max_races(w, rest):
    try:
        n = int(rest)
    except ValueError:
        return "max-races N"
    room = (ARGS.race_hi - ARGS.race_lo + 1) if ARGS.race_hi is not None else 100
    S.max_races = max(0, min(n, room))
    save_state()
    log(f"admin: max-races {S.max_races}")
    return f"max-races: {S.max_races} (the race ports hold {room})"


def adm_races(w, rest):
    rows = [f"  race {r.id} on :{r.port}: {r.state}, {EVENT_NAMES.get(r.event, r.event)} at "
            f"{r.track.get('location')}, {', '.join(a.name for a in r.humans)}"
            f"{' (lobby ' + r.lobby.code + ')' if r.lobby else ''}" for r in live_races()]
    return "races:\n" + ("\n".join(rows) or "  none")


ADMIN_COMMANDS = {"help": adm_help, "status": adm_status, "invite": adm_invite, "invites": adm_invites,
                  "uninvite": adm_uninvite, "accounts": adm_accounts, "kick": adm_kick, "ban": adm_ban,
                  "unban": adm_unban, "delete": adm_delete, "maintenance": adm_maintenance,
                  "max-races": adm_max_races, "races": adm_races}     # (round S1: social, below: adm_social)


def auth_tick():
    """Twice a second: --auto-approve's approvals (tests), and spent device codes dropped."""
    while not STOP.is_set():
        time.sleep(0.5)
        with LOCK:
            now = time.time()
            for d in list(S.devices.values()):
                if now >= d.expires + 60:
                    S.devices.pop(d.code, None)
                elif ARGS.auto_approve >= 0 and d.status == "pending" and now - d.created >= ARGS.auto_approve:
                    approve(d.user)
            for book in (S.oauth, S.tickets):   # round AH: OAuth states and invite tickets past their time
                for k in [k for k, v in book.items() if now >= v["expires"]]:
                    del book[k]


def save_state():
    """--state FILE: accounts, names, Riders lists, identity hashes and the live families' hashes (0600, atomic)."""
    if not ARGS or not ARGS.state:
        return
    now = time.time()
    data = {"version": 2, "next_id": S.next_id,
            "accounts": [{"id": a.id, "name": a.name, "name_set": a.name_set, "name_changed": a.name_changed,
                          "provider": a.provider, "riders": a.riders, "looks": a.looks,
                          "discord_id": a.discord_id, "discord_name": a.discord_name, "created": a.created,
                          "banned": a.banned, "invite": a.invite, "prefs": a.prefs}
                         for a in S.accounts.values() if a.provider != "dev"],
            "identities": [[k, a.id] for k, a in S.identities.items()],
            "families": [{"id": f.id, "account": f.acc.id, "device": f.device, "current": f.current,
                          "spent": f.spent, "expires": f.expires, "created": f.created, "used": f.used}
                         for f in S.families.values() if not f.revoked and f.expires > now],
            # round AH (version 2): the invites (hashes), banned Discord ids, the maintenance message (the race cap
            # is the command line's: max-races lasts until a restart)
            "invites": [dict(v, hash=k) for k, v in S.invites.items()], "bans": S.bans,
            "maintenance": S.maintenance, "prefs_imported_at": S.prefs_imported_at,   # (round R1: prefs)
            # round S1 (SOCIAL.md 7.1): the released names' holds (an older hub ignores the key; still version 2)
            "names_held": sorted([k, h[0], h[1], h[2]] for k, h in S.names_held.items() if h[1] > now)}
    tmp = ARGS.state + ".tmp"
    fd = os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w") as f:
        json.dump(data, f)
    os.replace(tmp, ARGS.state)


def load_state():
    if not ARGS.state or not os.path.isfile(ARGS.state):
        return
    data = json.load(open(ARGS.state))
    for a in data.get("accounts", []):
        acc = Account(a["id"], a["name"], a["provider"])
        acc.name_set, acc.name_changed, acc.riders = a["name_set"], a["name_changed"], a["riders"]
        acc.looks = a.get("looks") or acc.looks
        for k in ("discord_id", "discord_name", "created", "banned", "invite"):     # round AH (version 2)
            setattr(acc, k, a.get(k, getattr(acc, k)))
        acc.prefs = dict(PREFS_DEFAULT, **{k: v for k, v in (a.get("prefs") or {}).items() if k in PREFS_DEFAULT})
        S.accounts[acc.id] = acc
    for k, aid in data.get("identities", []):
        if aid in S.accounts:
            S.identities[k] = S.accounts[aid]
    for f in data.get("families", []):
        if f["account"] in S.accounts:
            fam = Family(S.accounts[f["account"]], f["device"], f["id"])
            fam.current, fam.spent, fam.expires = f["current"], f["spent"], f["expires"]
            # round LB2: its start and last use (a file from before: unknown, and the newest token's time)
            fam.created, fam.used = f.get("created", 0.0), f.get("used", f["expires"] - ARGS.refresh_ttl)
            S.families[fam.id] = fam
            for h in [fam.current] + list(fam.spent):
                S.refresh[h] = fam
    S.next_id = max([S.next_id, data.get("next_id", 0)] + [a + 1 for a in S.accounts])
    for v in data.get("invites", []):           # round AH
        S.invites[v.pop("hash")] = v
    S.bans = dict(data.get("bans", {}))
    S.maintenance = data.get("maintenance", "")
    S.prefs_imported_at = float(data.get("prefs_imported_at") or 0.0)     # round R1
    for k, aid, until, name in data.get("names_held", []):                  # round S1: the released names' holds
        if aid in S.accounts and until > time.time():
            S.names_held[str(k)] = [aid, float(until), str(name)]
    log(f"state: {len(S.accounts)} accounts, {len(S.families)} sign-ins from {ARGS.state}"
        + ("" if S.prefs_imported_at else "; profile prefs not imported yet: every rider's stats hidden to others"))


PAGE = """<!doctype html><html><head><meta charset="utf-8"><title>SSX 3 Online sign-in (stand-in)</title><style>
body{{font-family:sans-serif;background:#0d2a3a;color:#eaf7ff;max-width:36em;margin:3em auto;padding:0 1em}}
input{{font-size:1.2em;padding:.3em}} button{{font-size:1.1em;padding:.4em 1em;margin-right:.5em}}
.note{{color:#a9d6ea;font-size:.9em}} .msg{{color:#ffc23d}}</style></head><body><h1>SSX 3 Online</h1>
<p class="msg">{msg}</p><form method="post" action="/device"><p>The code the game shows<br>
<input name="code" value="{code}" size="12" autocomplete="off"></p><p>Sign in as (any name: it stands in for your
Discord or email account; the same name is the same account)<br><input name="identity" size="28" autocomplete="off">
</p><p><button name="action" value="approve">Approve</button><button name="action" value="deny">Decline</button></p>
</form><p class="note">The loopback stand-in for SSX 3 Online's sign-in page (tools/online/hub_stub.py, round H5).
</p></body></html>"""

# ---- round AH: the alpha's Discord sign-in, invites and limits (notes/online/ALPHA.md section 4) ---------------------
#
# The game's device flow stays (HUB.md 7.1); only the page that confirms a code changes. /device (the address the game
# opens: DISCORD_REDIRECT_URI's origin) shows the code and a button; the button makes a one-time `state` and sends the
# browser to Discord's authorize URL (the identify scope). Discord sends it back to /auth/discord/callback with a code;
# the hub exchanges it at Discord's token URL (the client id and secret as HTTP Basic, the same redirect_uri), reads
# GET /users/@me (the id and username) and forgets Discord's token. A Discord id bound to an account approves the
# game's code; an unknown one gets the invite page: a valid unused invite binds that id to a new account (the invite
# is spent); five wrong tries, or none, and the game hears "This alpha is invite-only". Banned ids are refused.

DISCORD = {"id": "", "secret": "", "redirect": "", "public": "", "authorize": "https://discord.com/oauth2/authorize",
           "api": "https://discord.com/api/v10"}
FLOW_TTL = 600.0                    # an OAuth state's and an invite ticket's seconds
BODY_MAX, CRASH_MAX, CRASH_PER_DAY = 64 * 1024, 256 * 1024, 3
DEVICES_MAX, FLOWS_MAX = 2000, 2000
INVITE_TRIES = 5
INVITE_ONLY = "This alpha is invite-only. Ask for an invite code, then sign in again."
# Round DA: Discord sends a sign-in its desktop app authorized (no Discord session in the browser) to the application's
# first registered redirect, whatever redirect_uri the request named. The website's callback (WEB.md 3.6) and this one
# pass such a return to each other, once: the passed-on query carries relay=hub (from here) or relay=web (from there).
WEB_CALLBACK, RELAY_KEY = "/signin-discord", "relay"
HUB_STATE = re.compile(r"[A-Za-z0-9_-]{32}")    # flow_start's states (secrets.token_urlsafe(24))

ALPHA_PAGE = """<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>SSX 3 alpha sign-in</title><style>body{{font-family:sans-serif;background:#0d2a3a;color:#eaf7ff;max-width:36em;
margin:3em auto;padding:0 1em}} input{{font-size:1.3em;padding:.3em;letter-spacing:.1em}} button{{font-size:1.1em;
padding:.5em 1.2em}} .note{{color:#a9d6ea;font-size:.9em}} .msg{{color:#ffc23d}}</style></head><body>
<h1>SSX 3 alpha</h1><p class="msg">{msg}</p>{body}</body></html>"""
DEVICE_FORM = """<form method="post" action="/device"><p>The code the game shows<br><input name="code" value="{code}"
size="12" autocomplete="off"></p><p><button name="action" value="discord">Continue with Discord</button></p></form>
<p class="note">Only continue if this is the code your own game shows: whoever's game shows it gets your sign-in.
Discord tells the alpha your Discord id and username, nothing else (the identify scope).</p>"""
INVITE_FORM = """<form method="post" action="/auth/invite"><input type="hidden" name="ticket" value="{ticket}">
<p>Your invite code<br><input name="invite" size="14" autocomplete="off"></p><p><button>Join the alpha</button></p>
</form><p class="note">The first sign-in with an invite binds it to this Discord account ({who}); it works once.</p>"""


class Limiter:
    """Token buckets (round AH): take(key, rate per second, burst) -> 0 when allowed, else the seconds to wait."""

    def __init__(self):
        self.b, self.mu = {}, threading.Lock()

    def take(self, key, rate, burst):
        now = time.monotonic()
        with self.mu:
            tokens, last = self.b.get(key, (float(burst), now))
            tokens = min(float(burst), tokens + (now - last) * rate)
            ok = tokens >= 1.0
            self.b[key] = (tokens - 1.0 if ok else tokens, now)
            if len(self.b) > 50000:             # forget quiet keys (a full bucket again)
                self.b = {k: v for k, v in self.b.items() if now - v[1] < 600}
            return 0.0 if ok else (1.0 - tokens) / rate


LIMITS = Limiter()


def rate_addr(addr):
    """Round V6: a caller's address as the rate limits key it: an IPv6 caller by its /64 (one host or home network
    holds a whole /64, 2^64 addresses to step through; the website counts the same way), an IPv4-mapped one by its
    IPv4, IPv4 as it is; anything unparsable as given."""
    try:
        ip = ipaddress.ip_address(addr.split("%", 1)[0])
    except ValueError:
        return addr
    if ip.version == 6:
        if ip.ipv4_mapped is not None:
            return str(ip.ipv4_mapped)
        return str(ipaddress.ip_network(f"{ip}/64", strict=False))
    return str(ip)


def rate_check(key, rate, burst):
    """Raises 429 when KEY is over its rate (alpha mode only)."""
    if ARGS.alpha:
        wait = LIMITS.take(key, rate, burst)
        if wait > 0:
            raise Fail(429, "rate_limited", "Too many requests. Wait a moment.", {"retry_ms": int(wait * 1000) + 1})


def discord_call(url, form=None, bearer=""):
    """Discord's API (or --discord-base's fake): FORM POSTed with the client's Basic auth, else a GET with BEARER.
    @return the JSON object; raises OSError or ValueError"""
    headers = {"User-Agent": "SSX3AlphaHub (1)", "Accept": "application/json"}
    data = None
    if form is not None:
        data = urllib.parse.urlencode(form).encode()
        basic = base64.b64encode(f"{DISCORD['id']}:{DISCORD['secret']}".encode()).decode()
        headers.update({"Content-Type": "application/x-www-form-urlencoded", "Authorization": "Basic " + basic})
    elif bearer:
        headers["Authorization"] = "Bearer " + bearer
    req = urllib.request.Request(url, data=data, headers=headers, method="POST" if data is not None else "GET")
    with urllib.request.urlopen(req, timeout=10) as r:
        obj = json.loads(r.read(65536))
    if not isinstance(obj, dict):
        raise ValueError("not an object")
    return obj


def discord_user(code):
    """The Discord id and username behind an authorization CODE (Discord's token is used once, never kept)."""
    tok = discord_call(DISCORD["api"] + "/oauth2/token", form={"grant_type": "authorization_code", "code": code,
                                                              "redirect_uri": DISCORD["redirect"]})
    access = tok.get("access_token")
    if not isinstance(access, str) or not access:
        raise ValueError("no access_token")
    me = discord_call(DISCORD["api"] + "/users/@me", bearer=access)
    did = str(me.get("id", ""))
    if not re.fullmatch(r"[0-9]{1,20}", did):
        raise ValueError("no user id")
    name = me.get("global_name") or me.get("username") or ""
    return did, "".join(ch for ch in str(name) if ch.isprintable())[:40]


def approve_account(d, acc):
    d.status, d.acc = "approved", acc
    log(f"auth: device sign-in {d.shown()} approved for {acc.name or 'account ' + str(acc.id)} (Discord)")
    save_state()


def deny_device(d, reason):
    if d is not None and d.status == "pending":
        d.status, d.reason = "denied", reason


def pending_device(code):
    d = S.devices.get(code)
    return d if d is not None and d.status == "pending" and time.time() < d.expires else None


def flow_start(user_code):
    """POST /device: the code confirmed; a one-time state; @return Discord's authorize URL (or raises Fail)."""
    u = re.sub(r"[^A-Z]", "", str(user_code).upper())
    d = next((x for x in S.devices.values() if x.user == u and x.status == "pending" and time.time() < x.expires),
             None)
    if d is None:
        raise Fail(404, "not_found", "No sign-in is waiting for that code. Start again in the game.")
    if len(S.oauth) >= FLOWS_MAX:
        raise Fail(503, "busy", "Too many sign-ins at once. Try again in a minute.")
    state = secrets.token_urlsafe(24)
    S.oauth[state] = {"device": d.code, "expires": time.time() + FLOW_TTL}
    return DISCORD["authorize"] + "?" + urllib.parse.urlencode(
        {"response_type": "code", "client_id": DISCORD["id"], "scope": "identify", "state": state,
         "redirect_uri": DISCORD["redirect"]}, quote_via=urllib.parse.quote)


def flow_callback(query):
    """GET /auth/discord/callback. @return (status, message, body html[, the Location of a 303])"""
    q = urllib.parse.parse_qs(query)
    state, code, err = (q.get(k, [""])[0][:512] for k in ("state", "code", "error"))
    relay = q.get(RELAY_KEY, [""])[0]
    with LOCK:
        st = S.oauth.pop(state, None)
        if st is None and state and not relay and not HUB_STATE.fullmatch(state) and len(query) <= 4096 \
                and query.isascii() and query.isprintable():
            # round DA: not a state of the hub's (they are 32 characters): the website's sign-in, which Discord's app
            # sent here; on to the website's callback, the query unchanged (a used or expired state of ours stays)
            return 303, "On to the website's sign-in.", "", f"{WEB_CALLBACK}?{query}&{RELAY_KEY}=hub"
        if st is None or time.time() >= st["expires"]:
            return 400, "This sign-in link is no longer valid. Start again in the game.", ""
        if relay == "web":
            log("auth: a game sign-in came back by the website's callback (Discord's app); taken here")
        if err or not code:
            deny_device(pending_device(st["device"]), "Sign-in was cancelled on Discord.")
            return 200, "Sign-in cancelled. The game shows it.", ""
    try:
        did, name = discord_user(code)          # (outside the lock: Discord may take seconds)
    except (OSError, ValueError, KeyError) as e:
        log(f"auth: Discord's answer failed ({type(e).__name__})")
        return 502, "Discord didn't answer as expected. Start again in the game.", ""
    with LOCK:
        d = pending_device(st["device"])
        if d is None:
            return 410, "The game's code expired. Start the sign-in again in the game.", ""
        acc = S.identities.get(digest("discord:" + did))
        if did in S.bans or (acc is not None and acc.banned):
            deny_device(d, "This account can't sign in to the alpha.")
            log(f"auth: a banned Discord id refused (device {d.shown()})")
            return 403, "This Discord account can't sign in to the alpha.", ""
        if acc is not None:
            acc.discord_name = name or acc.discord_name
            approve_account(d, acc)
            return 200, f"Signed in{' as ' + acc.name if acc.name_set else ''}. Go back to the game.", ""
        if len(S.tickets) >= FLOWS_MAX:
            return 503, "Too many sign-ins at once. Try again in a minute.", ""
        ticket = secrets.token_urlsafe(24)
        S.tickets[ticket] = {"device": d.code, "discord": did, "name": name, "expires": time.time() + FLOW_TTL}
        log(f"auth: Discord id {did} is not in the alpha yet: the invite page (device {d.shown()})")
        return 200, "Welcome. This alpha is invite-only.", INVITE_FORM.format(ticket=html.escape(ticket),
                                                                            who=html.escape(name or did))


def flow_invite(form):
    """POST /auth/invite {ticket, invite}. @return (status, message, body html)"""
    ticket = form.get("ticket", [""])[0][:64]
    t = S.tickets.get(ticket)
    if t is None or time.time() >= t["expires"]:
        S.tickets.pop(ticket, None)
        return 410, "This sign-in has expired. Start again in the game.", ""
    d = pending_device(t["device"])
    if d is None:
        S.tickets.pop(ticket, None)
        return 410, "The game's code expired. Start the sign-in again in the game.", ""
    raw = re.sub(r"[^A-Z0-9]", "", form.get("invite", [""])[0][:40].upper())
    code = f"{raw[:5]}-{raw[5:]}"
    inv = S.invites.get(digest(code))
    acc = S.identities.get(digest("discord:" + t["discord"]))
    if acc is None and (inv is None or inv["used_by"]):
        d.tries += 1                            # (per game code: a new trip through Discord does not reset it)
        why = "That invite code was already used." if inv else "That invite code isn't valid."
        log(f"auth: an invite refused for Discord id {t['discord']} ({'used' if inv else 'unknown'}, try {d.tries})")
        if d.tries >= INVITE_TRIES:
            S.tickets.pop(ticket, None)
            deny_device(d, INVITE_ONLY)
            return 403, f"{why} {INVITE_ONLY}", ""
        return 403, f"{why} {INVITE_ONLY}", INVITE_FORM.format(ticket=html.escape(ticket),
                                                              who=html.escape(t["name"] or t["discord"]))
    S.tickets.pop(ticket, None)
    if acc is None:                             # (another sign-in may have bound this id meanwhile: that account)
        acc = Account(S.next_id, "", "discord")
        S.next_id += 1
        acc.discord_id, acc.discord_name, acc.invite = t["discord"], t["name"], inv["note"]
        S.accounts[acc.id] = acc
        S.identities[digest("discord:" + t["discord"])] = acc
        inv.update(used_by=acc.id, used_at=time.time())
        log(f"account {acc.id}: new (Discord id {t['discord']}, invite {inv['note']!r})")
    approve_account(d, acc)
    return 200, "Welcome to the SSX 3 alpha. Go back to the game: pick your rider name there.", ""


def crash_intake(acc, body):
    """Round AH: POST /v1/crash {text, kind}: a tester's text crash report (opt-in, ALPHA.md 6.7) into --crash-dir."""
    if not ARGS.crash_dir:
        raise Fail(404, "not_found", "No crash reports here.")
    text, kind = body.get("text"), str(body.get("kind") or "crash")[:32]
    if not isinstance(text, str) or not text.strip():
        raise Fail(400, "bad_request", "A crash report is text.")
    day = time.strftime("%Y%m%d")
    n = S.crashes.get((acc.id, day), 0)
    if n >= CRASH_PER_DAY:
        raise Fail(429, "rate_limited", "Thanks: three crash reports a day is plenty.")
    S.crashes = {k: v for k, v in S.crashes.items() if k[1] == day}
    S.crashes[(acc.id, day)] = n + 1
    clean = "".join(ch for ch in text if ch in "\n\t" or (ch.isprintable() and ch != "\x7f"))[:CRASH_MAX]
    name = f"{time.strftime('%Y%m%d-%H%M%S')}_acc{acc.id}_{n + 1}"
    head = (f"crash report: account {acc.id} ({acc.name or 'no name'}), kind {re.sub(r'[^a-z0-9_-]', '', kind)}, "
            f"build {BUILD.get()[:40]}, data {DATA.get()[:16]}, received {time.strftime('%Y-%m-%d %H:%M:%S')}\n\n")
    fd = os.open(os.path.join(ARGS.crash_dir, name + ".txt"), os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8", errors="replace") as f:
        f.write(head + clean)
    log(f"crash: a report from account {acc.id} ({len(clean)} characters): {name}.txt")
    return {"crash": {"id": name}}


# Round AH: the request bodies' fields and their types (any other key is ignored); a wrong type is 400
FIELD_TYPES = {"name": str, "provider": str, "device_code": str, "refresh": str, "boot": (bool, int),
               "ready": (bool, int), "again": (bool, int), "member": int, "mode": int, "format": str, "rider": int,
               "event": str, "visibility": (int, str), "region": (int, str), "pool": int, "empty_slots": int,
               "riders": list, "looks": list, "cosmetics": list,
               "settings": dict, "track": dict, "rules": dict, "text": str, "kind": str, "tracks": dict}
TRACK_KEYS = {"pack": int, "location": int, "engine": str, "title": str, "mode": int, "format": str,
              "type": str}             # round TB: an SSX 3 track's type (TYPES), its track table row with the location
SETTINGS_KEYS = ("track", "rules", "empty_slots", "visibility", "region")


def check_fields(body):
    for k, t in FIELD_TYPES.items():
        if k in body and body[k] is not None and not isinstance(body[k], t):
            raise Fail(400, "bad_request", f"Bad field {k}.")
        if isinstance(body.get(k), str) and len(body[k]) > (CRASH_MAX if k == "text" else 512):
            raise Fail(400, "bad_request", f"Field {k} is too long.")


def clean_track(t):
    """A client's track: its known keys only, typed, strings short (round AH: it is stored and sent to everyone)."""
    if not isinstance(t, dict):
        raise Fail(400, "bad_request", "Bad track.")
    out = {}
    for k, typ in TRACK_KEYS.items():
        v = t.get(k)
        if v is None:
            continue
        if not isinstance(v, typ) or (typ is int and not -1000 <= v <= 1000):
            raise Fail(400, "bad_request", f"Bad track field {k}.")
        out[k] = v[:48] if typ is str else v
    out.setdefault("pack", -1)
    out.setdefault("location", 0)
    out.setdefault("engine", "")
    out.setdefault("title", "")
    if "type" in out and out["type"] not in TYPES:
        raise Fail(400, "bad_request", "Bad track field type.")
    c = course_of(out)                  # round TB: a client before the track's type: its location's first row
    if c is not None:
        out.setdefault("type", c.type)
    # round EV: a backcountry track (14-16) with no mode is the Free Ride it was before its mode named the event (TB:
    # its row's default mode)
    out.setdefault("mode", pack_mode(course_event(c, course_default(c))) if c is not None else 0)
    return out


def clean_settings(st):
    """A lobby's settings from a client: the known keys, typed (round AH)."""
    if not isinstance(st, dict):
        raise Fail(400, "bad_request", "Bad settings.")
    out = {k: st[k] for k in SETTINGS_KEYS if k in st and st[k] is not None}
    check_fields(out)
    if "track" in out:
        out["track"] = clean_track(out["track"])
    for k in ("visibility", "region"):         # (the client sends numbers; a string is kept short)
        if isinstance(out.get(k), str):
            out[k] = out[k][:24]
    return out


def live_races():
    return [r for r in S.races.values()
            if r.state in ("allocating", "loading", "racing") or (r.proc is not None and r.proc.poll() is None)]


def at_cap():
    return S.max_races > 0 and len(live_races()) >= S.max_races


def member_json(acc, order=0, assigned=-1, host=False, ready=False, again=False, needs=""):
    """A rider's row. Round TO: `needs`, what they lack to race the lobby's Track Packs track ("" nothing, "pack",
    "update": pack_need)."""
    # round R3: the level (the records' when they are on: the lobby's and the line-up's hexagons; 0 without them)
    level = RM.levels.get(acc.id, 1) if RECORDS is not None else 0
    return {"id": acc.id, "name": acc.name, "level": level, "progress": 0, "riders": acc.riders, "looks": acc.looks,
            "order": order,
            "assigned": assigned, "host": host, "ready": ready, "again": again, "needs": needs}


def ai_json(character=-1):
    """An AI rider's row; round HL (fork issue #9): its character, the race's pick (-1: not known)."""
    return {"id": -1, "name": "AI rider", "level": 0, "progress": 0, "riders": [-1] * 6, "looks": [[]] * 6,
            "order": 0, "assigned": character,
            "host": False, "ready": False, "again": False, "needs": ""}


def assign(humans):
    """PcHubAssign's rule (HUB.md section 12.2): in order, each takes their highest-ranked character not taken yet."""
    taken, out = set(), []
    for acc in humans:
        pick = next((c for c in acc.riders if 0 <= c < 10 and c not in taken), None)
        if pick is None:
            pick = next(c for c in [4, 0, 8, 5, 9, 6, 7, 3, 2, 1] if c not in taken)
        taken.add(pick)
        out.append(pick)
    return out


def lobby_order(lb):
    """Fork issue #54 (HUB.md section 12.2): the order a lobby's race takes its humans in, which assign follows: the
    ready members by when they pressed Ready (first ready, first served; ties, none in practice, by account id).
    Round LU (fork issue #74): the host is always ready (they start the race), and ready since they took the lobby:
    first."""
    return [m[0] for m in sorted((m for m in lb.members if lb.is_ready(m)),
                                 key=lambda m: (m[0] is not lb.host, m[3], m[0].id))]


def lobby_picks(lb):
    """Fork issue #54: each member's character as the lobby shows it (its members' `assigned`), by the race's rule
    and code: the ready members, in lobby_order, take theirs by assign, as the race does at the start (everyone
    ready, in that order); a member not ready yet has the character they would take by readying now (the
    highest-ranked one on their list no ready member took: two not ready may show the same one; the first to ready
    takes it). @return {account id: character}."""
    ready = lobby_order(lb)
    picks = dict(zip((a.id for a in ready), assign(ready)))
    for a in [m[0] for m in lb.members if not lb.is_ready(m)]:
        picks[a.id] = assign(ready + [a])[-1]
    return picks


def assign_ai(humans_chars, n, seed):
    """Round HL (fork issue #9): N AI riders' characters, each one no human and no other AI rider has: the ten in an
    order shuffled from the race's seed (the descriptor carries the picks, so every machine rides the same)."""
    free = [c for c in range(10) if c not in humans_chars]
    random.Random(seed).shuffle(free)
    return free[:n]


# ---- lobbies ---------------------------------------------------------------------------------------------------------

class Lobby:
    def __init__(self, host, settings, code):
        self.id = S.next_lobby
        S.next_lobby += 1
        self.code, self.host, self.settings = code, host, settings
        self.members = [[host, time.monotonic(), False, 0]]  # [account, joined (monotonic), ready, ready order]
        self.state = "open"
        self.ready_counter = 0
        self.race = None
        self.race_ended = 0.0                   # round HL (fork issue #6): when its last race ended (the absences;
                                                # round PT: monotonic)
        self.removed = set()                    # round S1 (SOCIAL.md 4.5): the riders its host removed: kept out of
                                                # it for its life, by any path (their account ids)

    def is_ready(self, m):
        """Round LU (fork issue #74): member row @p m is ready: pressed Ready, or hosts (the host starts the race, so is
        always ready: never asked to ready, counted ready for the start and the line-up)."""
        return m[2] or m[0] is self.host

    def after_race(self):
        """The lobby again after its race: open, nobody ready. Round HL (fork issue #6): absences count from here,
        and a member kept only for the race (a restarted game back by Rejoin Race, its lobby not shown) leaves."""
        self.state, self.race, self.ready_counter = "open", None, 0
        self.race_ended = time.monotonic()
        for m in self.members:
            m[2], m[3] = False, 0
        for a in [m[0] for m in self.members if m[0].stale_lobby is self]:
            log(f"lobby {self.code}: {a.name} leaves after the race (back from a restart by Rejoin Race)")
            self.remove(a, why="You left the lobby after its event: your game restarted.")
        if self.code in S.lobbies:
            self.broadcast()

    def json(self):
        picks = lobby_picks(self)               # fork issue #54: the race's assignment, as it stands
        track = self.settings.get("track") or {}
        return {"id": self.id, "code": self.code, "state": self.state, "settings": self.settings,
                "members": [member_json(m[0], m[3], picks[m[0].id], m[0] is self.host, self.is_ready(m),
                                        needs=pack_need(m[0], track)) for m in self.members]}

    def broadcast(self):
        for a, *_ in self.members:
            S.push(a, "lobby.updated", {"lobby": self.json()})

    def find(self, acc):
        return next((m for m in self.members if m[0] is acc), None)

    def remove(self, acc, why_event=None, why="", party_move=False):
        """ACC out of the lobby. WHY_EVENT (lobby.kicked) with WHY; round S2 (SOCIAL.md 4.5): a removal with WHY and no
        event sends `lobby.left {reason}` (a time-out, the leave after a restart, a party move: a toast, not a dialog).
        A party member leaving or removed leaves its party (4.5: the leader's role passes, the rest stay), unless the
        whole party moves (PARTY_MOVE) or ACC leads a party of one (it moves with its leader)."""
        m = self.find(acc)
        if not m:
            return
        self.members.remove(m)
        acc.lobby = None
        if acc.stale_lobby is self:
            acc.stale_lobby = None
        if why_event:
            S.push(acc, why_event, {"reason": why})
        elif why:
            S.push(acc, "lobby.left", {"reason": why})
        p = getattr(acc, "party", None)
        if p is not None and not party_move and not (acc is p.leader and p.size() == 1):
            party_leave(acc, f"{acc.name} left the party")
        if not self.members:
            S.lobbies.pop(self.code, None)
            log(f"lobby {self.code}: closed (empty)")
            return
        if acc is self.host:                    # the longest-present member hosts
            self.host = min(self.members, key=lambda x: x[1])[0]
            log(f"lobby {self.code}: {self.host.name} hosts now")   # round HL (fork issue #6)
        self.broadcast()


def new_code():
    if ARGS.code and ARGS.code not in S.lobbies:
        return ARGS.code
    while True:
        c = "".join(secrets.choice(CODE_CHARS) for _ in range(6))
        if c not in S.lobbies:
            return c


# ---- races ---------------------------------------------------------------------------------------------------------

CALLED_OFF_EXIT = 5     # round H6: the race server's exit when its load cap calls the race off (pc/net kExitCalledOff)


MATCH_FOUND_S = 5.0                     # Match Found's "loading in 5" (round R2's loopback self-test shortens it)


class Race:
    """One race: its server process, its riders (humans first), and what happens after it."""

    def __init__(self, humans, track, lobby, rules=None, ranked="", duos=()):
        self.id = S.next_race
        S.next_race += 1
        self.humans, self.track, self.lobby = humans, track, lobby
        self.chars = assign(humans)
        self.ai = 6 - len(humans) if not lobby or lobby.settings.get("empty_slots", 0) == 0 else 0
        # round OL1b: the rules (the lobby's, or Quick Match's defaults; --showoff's track carries its format)
        self.event = track_event(track)
        loc = int(track.get("location", 0))
        self.rules = rules_fit(rules if rules is not None else rules_default(self.event, track.get("format") or "jam",
                                                                             loc), self.event, loc)
        if not self.rules.get("ai", 1):
            self.ai = 0                         # round PM (fork issue #49): the lobby's AI riders off
        if self.event != "race":
            self.ai = 0                         # round OM1a / OL1b: trick events and Free Ride are humans only (D1)
        self.ended = False                      # round OL1b: the host ended the match (outcome "ended")
        self.refusal = ""                       # round SJ: the race server's refusal, in the player's words
        self.seed = secrets.randbits(31) | 1
        self.ai_chars = assign_ai(self.chars, self.ai, self.seed)     # round HL (fork issue #9): all different
        self.wire_id = secrets.randbits(31) + 1      # the token's race id (SSX3_NET_RACE_ID)
        if ARGS.race_hi is None:
            S.port += 1
            self.port = ARGS.race_lo + S.port % 100
        else:                                   # round AH: --race-ports A-B: the first port no live race holds
            used = {r.port for r in live_races()}
            self.port = next((p for p in range(ARGS.race_lo, ARGS.race_hi + 1) if p not in used), ARGS.race_lo)
        self.server = f"{ARGS.race_addr}:{self.port}"     # round XH1: the race address (round AH: --race-addr)
        self.bind = f"{ARGS.race_bind}:{self.port}"       # round AH: what the server binds (--race-bind)
        # round AH: the alpha keeps its runs (14 days, a timer deletes them): a hub restart's race ids start again, so
        # the folder ends in its start time (raceN_PORT_YYYYmmdd-HHMMSS: tools that look for runs/race*/ still do)
        stamp = time.strftime("_%Y%m%d-%H%M%S") if ARGS.alpha else ""
        self.dir = os.path.join(ARGS.runs, f"race{self.id}_{self.port}{stamp}")
        # round LB1 (fork issue #20): the race's key in the records (its run folder's name; outside the alpha, whose
        # folders have no time, with the start time too), its board (or why none) and what went in so far
        self.run_key = os.path.basename(self.dir) + ("" if stamp else time.strftime("_%Y%m%d-%H%M%S"))
        self.board, self.board_why = board_of(self)
        self.heats_done, self.recorded, self.in_records = set(), set(), False
        self.keep_runs = set()                  # round L4: its runs that entered a top 10 (their input log is kept)
        self.key = os.urandom(32)
        self.started = time.time()              # round LB2: the internal API's live races
        self.state = "allocating"
        self.results = None
        self.votes = set()
        self.vote_open = False
        self.vote_ends = 0
        self.proc = None
        self.told_exit = False                  # round N10: the stub told the server to exit (--race-minutes)
        self.tokens = {}                        # slot -> the connect token sent (a Rejoin sends it again)
        # round R2 (RANKED.md 3.6, 4): a ranked match's ladder ("": unranked), its season, the descriptor's minimum
        # humans, the slots the race server logged as no-shows, each human's search start (a call-off re-queues)
        self.ranked = ranked if ranked in LADDERS else ""
        self.season = (RM.season or "") if self.ranked else None
        self.duos = [tuple(d) for d in duos] if self.ranked == "race" else []    # [(account id, account id)]
        self.min_humans = (RANKED_DUO_MIN if self.duos else RANKED_MIN_HUMANS[self.ranked]) if self.ranked else 0
        self.no_shows, self.joined = set(), {}

    def limit_minutes(self):
        """How long this race server may run before the stub tells it to exit: --race-minutes (12) per heat, and
        longer for the events whose own clock runs past it: a Marathon run (its clock, MARATHON_CLOCK: round MH, per
        run) and a Free Ride session (its timer; no timer: 3 hours, the host ends it), each with 10 min for the
        loading, the results and slow riders."""
        base = ARGS.race_minutes * max(1, int(self.rules.get("heats", 1) or 1))
        if self.event in MARATHON:
            return max(base, MARATHON_CLOCK.get((self.event, int(self.track.get("location", 0))), 60) + 10.0)
        if self.event == "freeride":
            session = int(self.rules.get("session", 0) or 0)
            return max(base, session / 60.0 + 10.0 if session > 0 else 180.0)
        return base

    def match_json(self):
        riders = [member_json(a, i + 1, c) for i, (a, c) in enumerate(zip(self.humans, self.chars))]
        if self.ranked:                         # round R3: each human's rank in a ranked match's line-up
            for row, a in zip(riders, self.humans):
                r = ranked_rank_short(a, self.ranked) or {}
                pl = r.get("placement") or {}
                row["rank"] = r.get("label") or (f"Placement {pl['played']}/{pl['of']}" if pl else "")
        riders += [ai_json(c) for c in self.ai_chars]
        # round LS: the race server's region as /v1/status names it (the alpha's --region); the ping is the client's
        # to measure (its loading screen shows the race connection's)
        region = ARGS.region if ARGS is not None and ARGS.alpha else "Local (stub)"
        out = {"id": self.id, "from_lobby": self.lobby is not None, "track": self.track, "server": region,
               "ping_ms": 1, "starts_in_ms": 5000, "riders": riders}
        if self.ranked:
            out["ranked"] = self.ranked         # round R3: the line-up's badges and Match found's words
        return out

    def descriptor(self):
        h, n = len(self.humans), len(self.humans) + self.ai
        mode, event = event_codes(self.event, int(self.track.get("location", 0)))
        if ARGS is not None and ARGS.test_force_event:     # round HL2: tests only: another event's codes
            mode, event = EVENT_CODES[ARGS.test_force_event]
        # Free Ride is the career path's (MODES_ONLINE.md 1.3, 8.1); round MR: a Marathon run too (the peak runs').
        # Round TO: a Track Packs track is location 22 on path 2 in every event (round TN's descriptor, its Free Ride
        # too), with its track line
        row = pack_row(self.track)
        path = 2 if row is not None else 0 if self.event == "freeride" or self.event in MARATHON else 2
        loc = 22 if row is not None else self.track.get("location", 0)
        lines = ["ssx3race 1", f"location {loc}", f"path {path}", f"mode {mode}",
                 f"event {event}", "difficulty 0", "race_time 0", "bam 1", f"humans {h}", "mission 0", f"ai {self.ai}",
                 f"riders {n}", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5", f"seed 0x{self.seed:08x}", "intro 1",
                 "rider_streams 1", "stats_max 1"]
        # round OL1b: the rules' lines; the ones this race server does not take yet are held back (logged)
        keys, held = server_keys(), []
        rl = rules_lines(self.rules, self.event)
        if self.lobby is not None and self.lobby.host in self.humans:
            rl.append(f"host {self.humans.index(self.lobby.host)}")     # round OL1a: the host's slot (its End match)
        for line in rl:
            k = line.split()[0]
            if (k in ("heats", "heat_score", "race_score", "contact", "host") and not keys["ol1a"]) \
                    or (line == "format jam" and not keys["jam"]):
                held.append(line)
            else:
                lines.append(line)
        if held:
            log(f"race {self.id}: held back from the descriptor (this race server does not take them yet): "
                f"{'; '.join(held)}")
        lines += self.dropin_lines(row, mode)
        if self.min_humans and server_keys().get("min_humans"):
            lines.append(f"min_humans {self.min_humans}")   # round R2: fewer at the go, the server calls it off
        if row is not None:                     # round TO: the track line (SESSION.md 38): every machine checks it
            lines.append(f"track {row['game']} {row['engine']} {PACK_WORLDS.get(self.event, 'race')} {row['hash']}")
        for s in range(6):                      # loopback_race.sh's slot lines: humans' characters and names
            human = s < h                       # round HL (fork issue #9): the AI riders' characters too
            ch = self.chars[s] if human else self.ai_chars[s - h] if s < n else 4
            fl = 2 | (s & 1) if human else 2
            name = self.humans[s].name.encode("ascii", "replace")[:12] if human else b""
            lines.append(f"slot {s} ctrl {1 if s == 1 else 0} char {ch} cheat 0 map 0 flags 0x0{fl} camera 0 aux 0 "
                         f"name {name.hex().ljust(24, '0')}")
        for s in range(h):                      # round N8: each human's look of the rider assigned (the lobby's)
            acc, ch = self.humans[s], self.chars[s]
            k = acc.riders.index(ch) if ch in acc.riders else -1
            look = acc.looks[k] if 0 <= k < len(acc.looks or []) else []
            if look:
                lines.append(f"look {s} " + " ".join(str(i) for i in look[:LOOK_MAX]))
        lines += self.uber_lines()
        return "\n".join(lines) + "\n"

    def dropin_lines(self, row, mode):
        """Round HB3 (fork issue #82; MODES_ONLINE.md 16.6): the drop-in start, "dropin 1", for a Race (mode 0) on the
        backcountry (an SSX 3 track at 14-16; ROW: its Track Packs row, None), and only when every machine rides it
        alike: the race server's drop-in is HB3's (its exe's DROPIN_MARK: 0.8.1's had another, a build before 0.8.1
        none and refuses the key) and every human's client is the race server's build (its X-SSX3-Build among the exe's
        build ids; the server refuses another build's CONNECT too). An HTTP-only test human (hub_bots.py's "bot")
        leaves it out. The game itself takes it in the first heat with the helicopter's opening only.
        Round HB4 (0.8.3): "dropin 2" when the race server is of round HB4 (its exe's DROPIN_HEATS_MARK; a build before
        refuses the value): the Race's every heat drops in, and a Marathon run (Peak 1, Peak 2, All Peak: its Race, Jam
        or Showoff) gets it too, never with "dropin 1" (an HB3 server's Marathon keeps its own start)."""
        marathon = self.event in MARATHON
        if (self.event != "race" or mode != 0) and not marathon \
                or row is not None or int(self.track.get("location", -1)) not in BACKCOUNTRY:
            return []
        keys = server_keys()
        others = [a.build for a in self.humans if a.build not in keys.get("builds", ())]
        if not self.humans:
            return []
        heats = bool(keys.get("dropin_heats"))
        if not (heats or (keys.get("dropin") and not marathon)) or others:
            log(f"race {self.id}: the {'Marathon run' if marathon else 'gate'}'s own start (no drop-in): "
                + (f"a client of another build than the race server's: {', '.join(sorted(set(others)))[:120]}"
                   if others else "the race server's exe has no drop-in of round HB4" if marathon
                   else "the race server's exe has no drop-in of round HB3"))
            return []
        return ["dropin 2" if heats else "dropin 1"]

    def uber_lines(self):
        """Round DS (SESSION.md section 37): each human's career uber tricks of the rider assigned ("ubers <slot> v x
        6"), so every machine rides the player's own choice; none (every machine on the defaults) unless the race
        server takes the lines and every human's client sent its ubers (a client before round DS refuses the key)."""
        if not server_keys().get("ubers") or any(acc.ubers is None for acc in self.humans):
            return []
        lines = []
        for s, (acc, ch) in enumerate(zip(self.humans, self.chars)):
            k = acc.riders.index(ch) if ch in acc.riders else -1
            u = acc.ubers[k] if 0 <= k < len(acc.ubers) else []
            if uber_ok(u) and u:
                lines.append(f"ubers {s} " + " ".join(str(v) for v in u))
        return lines

    def start(self):
        os.makedirs(os.path.join(self.dir, "server"), exist_ok=True)
        with open(os.path.join(self.dir, "race.txt"), "w", newline="\n") as f:
            f.write(self.descriptor())
        with open(os.path.join(self.dir, "test.key"), "w") as f:
            f.write(self.key.hex() + "\n")
        env = dict(os.environ)
        env.update({"SSX3_SERVER": self.bind, "SSX3_RACE": os.path.join(self.dir, "race.txt"),
                    "SSX3_DEDICATED": "1", "SSX3_NET_KEY_FILE": os.path.join(self.dir, "test.key"),
                    "SSX3_NET_RACE_ID": str(self.wire_id), "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null",
                    "SSX3_GFX": "null", "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0", "SSX3_NET_LOG": "1800",
                    "SSX3_CTL": os.path.join(self.dir, "server.ctl"),
                    "SSX3_SAVE_DIR": os.path.join(self.dir, "server"),
                    "SSX3_SETTINGS": os.path.join(self.dir, "server", "settings.ini"),
                    "SSX3_CRASH_DIR": self.dir, "SSX3_NET_LOAD_WAIT": str(ARGS.load_wait),
                    # round L4: the race's input log in its folder (the hub keeps a top-10 run's), and the epoch
                    "SSX3_NET_INPUT_LOG": os.path.join(self.dir, INPUTLOG_NAME),
                    "SSX3_NET_EPOCH": RECORDS.epoch if RECORDS is not None else "-"})
        # round XH1: nor a client's scripts, which a stub started from a test client's environment inherits (a pad
        # script's START paused the race server: it stopped sending, and its riders' clients gave up)
        for k in ("SSX3_CONNECT", "SSX3_NET_TOKEN", "SSX3_NET_SLOT", "SSX3_RACE_EXIT", "SSX3_NET_PAD",
                  "SSX3_PAD_SCRIPT", "SSX3_TEXT_SCRIPT", "SSX3_HUB_TEST", "SSX3_RACE_RESULTS", "SSX3_ONLINE",
                  "SSX3_ONLINE_HUB", "SSX3_ONLINE_SERVICE", "SSX3_ONLINE_NAME", "SSX3_FRAME_DIR", "SSX3_FRAME_RANGES",
                  "SSX3_NET_REPLAY"):
            env.pop(k, None)
        if self.bind != self.server:            # round AH: the address tokens name (the public one)
            env["SSX3_NET_PUBLIC"] = self.server
        for k in [k for k in env if k.startswith("DISCORD_")]:     # round AH: Discord's values never reach a race
            env.pop(k)
        for kv in ARGS.server_env:
            k, _, v = kv.partition("=")
            env[k] = v
        row = pack_row(self.track)              # round TO: a Track Packs race mounts its pack's folder (only that)
        self.pack_dir = row["dir"] if row is not None else ""
        if self.pack_dir:
            env["SSX3_MOUNTS"] = self.pack_dir
        self.env = env
        self.log_path = os.path.join(self.dir, "server.log")
        self.launch()
        log(f"race {self.id}: server pid {self.proc.pid} on {self.server}, {len(self.humans)} human(s) + {self.ai} AI, "
            f"seed {self.seed:#x}, {self.track['title']}; log {self.log_path}"
            + ("; sandboxed (its ruleset: its log's first line)" if ARGS.sandbox else ""))
        threading.Thread(target=self.run, daemon=True).start()

    def launch(self):
        """Starts the race server on race.txt (its control file empty). Round P12 (ALPHA.md P12): with --sandbox,
        through the launcher (tools/online/race_sandbox.py), which execs it in place (the same pid) under a Landlock
        ruleset: read the release and the disc's folder, read-write only this race's folder and /tmp."""
        open(self.env["SSX3_CTL"], "w").close()
        argv = [ARGS.exe]
        if ARGS.sandbox:
            ro = [os.path.dirname(os.path.abspath(self.env["SSX3_ISO"]))] if self.env.get("SSX3_ISO") else []
            ro += [self.pack_dir] if getattr(self, "pack_dir", "") else []      # round TO: its pack, read only
            argv = [sys.executable, "-I", ARGS.sandbox, "--race", self.dir] \
                + [x for p in ro + ARGS.sandbox_ro for x in ("--ro", p)] \
                + (["--optional"] if ARGS.sandbox_optional else []) + ["--", ARGS.exe]
        with open(self.log_path, "wb") as err:  # (the child keeps its own handle)
            self.proc = subprocess.Popen(argv, env=self.env, stdout=subprocess.DEVNULL, stderr=err,
                                         stdin=subprocess.DEVNULL, cwd=os.path.dirname(ARGS.exe))

    def refused_rules(self):
        """Round OL1b: a server that refused one of round OL1a's rules keys (the parser's "unknown key"): those keys
        are held back from now on and the descriptor is written again. @return 1 when it should be started again"""
        m = re.search(r'unknown key "(\w+)"', self.log_text())
        if not m or m.group(1) not in ("heats", "heat_score", "race_score", "contact") or not SERVER_KEYS.get("ol1a"):
            return False
        SERVER_KEYS["ol1a"] = False
        log(f"race {self.id}: the race server does not take {m.group(1)!r} (before round OL1a): held back, again")
        with open(os.path.join(self.dir, "race.txt"), "w", newline="\n") as f:
            f.write(self.descriptor())
        return True

    def wait_listening(self, timeout):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if self.proc.poll() is not None:
                return False
            try:
                with open(self.log_path, "rb") as f:
                    if b"[net] server: listening on" in f.read():
                        return True
            except OSError:
                pass
            time.sleep(0.25)
        return False

    def run(self):
        t0 = time.monotonic()                   # (round PT: this process's time-outs on the monotonic clock)
        with LOCK:
            self.state = "loading"
            for a in self.humans:
                S.push(a, "match.found", {"match": self.match_json()})
        up = self.wait_listening(90)
        if not up and self.proc.poll() is not None and self.refused_rules():
            self.launch()                       # round OL1b: once more without the keys it refused
            up = self.wait_listening(90)
        time.sleep(max(0.0, MATCH_FOUND_S - (time.monotonic() - t0)))  # Match Found's "loading in 5"
        with LOCK:
            if not up:
                m = re.search(r"SSX3_RACE: [^\n]*?race\.txt: ([^\n]*)", self.log_text())   # round HL2: refused
                if m:
                    log(f"race {self.id}: the race server refused the descriptor: {m.group(1).strip()}")
                    self.refusal = refusal_words(m.group(1))     # round SJ: race.results' reason (the popup's)
                m = re.search(r"\[sandbox\] refused[^\n]*", self.log_text())     # round P12: no Landlock
                if m:
                    log(f"race {self.id}: {m.group(0).strip()}")
                log(f"race {self.id}: the server did not start (see {self.log_path})")
                self.finish(failed=True)
                return
            self.state = "racing"
            for slot, a in enumerate(self.humans):
                self.tokens[slot] = issue_token(self.key, self.wire_id, [self.server], slot, a.id, 3600)
                S.push(a, "race.ready", {"race": self.ready_json(slot)})
            log(f"race {self.id}: race.ready to {', '.join(a.name for a in self.humans)}")
        self.records_start()                    # round LB1: the race's row in the records
        # the results at the race's end: the server's standings line (it exits just after; a real service gets them
        # from the server's report), else its exit; a server past --race-minutes is told to exit
        end = time.monotonic() + self.limit_minutes() * 60
        polls = 0
        while self.proc.poll() is None and not self.standings() and time.monotonic() < end:
            time.sleep(0.25)
            polls += 1
            if polls % 4 == 0:
                self.record_heats()             # round LB1: each heat's runs at the heat's end
        if self.proc.poll() is None and not self.standings():
            self.told_exit = True
            with open(os.path.join(self.dir, "server.ctl"), "w") as f:
                f.write("exit\n")
        with LOCK:
            self.finish()
        try:
            self.proc.wait(timeout=60)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            try:                                # reap it: a killed server left unwaited stays a zombie that
                self.proc.wait(timeout=10)      # ssx3-ops counts as a running race (2026-12-09)
            except subprocess.TimeoutExpired:
                pass
        log(f"race {self.id}: the server exited ({self.proc.returncode})")
        try:
            os.remove(os.path.join(self.dir, "test.key"))
        except OSError:
            pass
        self.keep_inputlog()                    # round L4: the race server's input log, once it has written it

    def end_by_host(self):
        """Round OL1b: the host's End match: the race server's end command (round OL1a's: the line `end` in its
        control file, SSX3_CTL); a server that has not ended in --end-grace seconds (one before round OL1a) is told to
        exit. Either way the results say "ended" and every client comes back to the lobby."""
        if self.ended or self.state not in ("loading", "racing"):
            return False
        self.ended = True
        ctl = os.path.join(self.dir, "server.ctl")
        with open(ctl, "w") as f:
            f.write(ARGS.end_command + "\n")
        log(f"race {self.id}: the host ends the match ({ARGS.end_command!r} to the race server)")

        def fallback():
            time.sleep(ARGS.end_grace)
            if self.proc is not None and self.proc.poll() is None and self.state != "done":
                self.told_exit = True
                with open(ctl, "w") as f:
                    f.write("exit\n")
                log(f"race {self.id}: the server did not end in {ARGS.end_grace} s: told to exit")
        threading.Thread(target=fallback, daemon=True).start()
        return True

    def ready_json(self, slot):
        """race.ready's object for a human slot: the server, the slot and its connect token."""
        server = self.server if not ARGS.bad_race_addr else f"{ARGS.race_addr}:{ARGS.race_lo - 1}"
        return {"race_id": self.id, "slot": slot, "server": server, "token": self.tokens[slot].hex(),
                "expires_ms": 3600000}

    def rejoin(self, acc):
        """Rejoin Race: the same connect token again (the token that holds a slot takes it back: SESSION.md 11)."""
        if self.state != "racing" or acc not in self.humans:
            raise Fail(409, "not_allowed", "That event is over.")     # (round HUI, fork #85)
        slot = self.humans.index(acc)
        log(f"race {self.id}: {acc.name} rejoins slot {slot}")
        S.push(acc, "race.ready", {"race": self.ready_json(slot)})
        return {"race": self.ready_json(slot)}

    def log_text(self):
        try:
            return open(self.log_path, "rb").read().decode("ascii", "replace")
        except OSError:
            return ""

    def standings(self):
        try:
            text = open(self.log_path, "rb").read().decode("ascii", "replace")
        except OSError:
            return []
        if "standings (rider:" in text and "characters (rider: character)" not in text:
            time.sleep(0.5)                     # (the characters' line follows the standings' at once)
            try:
                text = open(self.log_path, "rb").read().decode("ascii", "replace")
            except OSError:
                pass
        chars = {}
        cm = re.search(r"characters \(rider: character\): (.*)", text)
        for part in (cm.group(1).split("; ") if cm else []):
            pm = re.match(r"(\d+): (-?\d+)", part)
            if pm:
                chars[int(pm.group(1))] = int(pm.group(2))
        places = {}
        m = re.search(r"standings \(rider: place, final score\): (.*)", text)
        for part in (m.group(1).split("; ") if m else []):
            pm = re.match(r"(\d+): place (\d+), score (\d+)( \(did not finish\))?", part)
            if pm:
                places[int(pm.group(1))] = (int(pm.group(2)), int(pm.group(3)), pm.group(4) is None)
        # round VF (fork issue #8): AUTO is the bot at the rider's finish (away at its end), not any bot ticks: a
        # rider who came back (a reconnect, Rejoin Race) and finished is its own result
        auto = {int(s): w == "the bot driving"
                for s, w in re.findall(r"slot (\d+) crossed the finish line at race tick \d+ \(([^;]+); the bot "
                                       r"drove \d+", text)}
        out = []
        fr = re.search(r"race \d+ free ride: (.*?) at race tick (\d+); riders (\d+); finished ([0-9 ]*)", text)
        if fr is not None and not places:
            # round OF2: a Free Ride's end (the timer or the host's; round FZ: no longer every rider's finish): no
            # standings (no objective); `finished` 1: the rider crossed a finish line (finish zones on); a row
            # per rider who rode, in slot order, `free_ride` set (the lobby's last race lists them without places)
            done = fr.group(4).split()
            places = {s: (s + 1, 0, s < len(done) and done[s] == "1") for s in range(int(fr.group(3)))}
        so = self.showoff_result(text)
        mr = self.match_result(text)
        if mr is not None and not places and mr["ended_by_host"]:
            # round OL1a: the host ended the match (no standings line): the results so far, from the match line
            places = {r: (v["place"], v["total"], v["finished"] > 0) for r, v in mr["riders"].items()}
        for slot, (place, score, fin) in places.items():
            human = slot < len(self.humans)
            a = self.humans[slot] if human else None
            row = {"place": place, "id": a.id if a else -1, "name": a.name if a else "AI rider",
                   "character": chars.get(slot, self.chars[slot] if human else self.ai_chars[slot - len(self.humans)]
                                          if slot - len(self.humans) < len(self.ai_chars) else -1),
                   "auto": bool(auto.get(slot)),
                   "finished": fin, "time_ms": score * 1000 // 60 if fin else -1, "slot": slot}
            if so is not None and slot in so["slots"]:
                # round OM1a: a Showoff's row: points, not a time; the score is frozen when the bot rode it in (AUTO;
                # round VF: the format's auto, away at the event's end, not bot_ticks > 0: fork issue #8)
                v = so["slots"][slot]
                row.update({"time_ms": -1, "score": v["score"], "dnf": bool(v["dnf"]), "frozen": bool(v["auto"]),
                            "bot_ticks": v["bot_ticks"], "auto": bool(auto.get(slot)) or bool(v["auto"])})
            if mr is not None and slot in mr["riders"]:
                # round OL1a: a match over heats (or ended by the host): its total and each heat's place / score / DNF
                v = mr["riders"][slot]
                row.update({"match_total": v["total"], "heats": v["heats"]})
                if mr["scoring"] != "time":
                    row["time_ms"] = -1
            if self.event == "freeride":
                row.update({"time_ms": -1, "free_ride": True})      # round OF2: no place, no time, no score
            out.append(row)
        return sorted(out, key=lambda r: r["place"])

    def match_result(self, text):
        """Round OL1a: the server's match line ("race N match: heats H, played P, scoring points|time|best|total,
        contact C, ended complete|by the host; R: place X, total T, finished F, heats p/s/d ..."), or None."""
        m = re.search(r"race \d+ match: heats (\d+), played (\d+), scoring (\w+), contact (\d), ended "
                      r"(complete|by the host)(.*)", text)
        if not m:
            return None
        riders = {}
        for r, place, total, fin, heats in re.findall(r"; (\d+): place (\d+), total (-?\d+), finished (\d+), "
                                                      r"heats((?: -?\d+/-?\d+/\d)*)", m.group(6)):
            riders[int(r)] = {"place": int(place), "total": int(total), "finished": int(fin),
                              "heats": [[int(x) for x in h.split("/")] for h in heats.split()]}
        return {"heats": int(m.group(1)), "played": int(m.group(2)), "scoring": m.group(3),
                "contact": int(m.group(4)), "ended_by_host": m.group(5) == "by the host", "riders": riders}

    def showoff_result(self, text):
        """Round OM1a: the server's Showoff line ("race N format showoff: event E, location L, outcome win|draw, winner
        S; 0: score X, dnf D, auto A, bot_ticks B, spells N; 1: ..."), or None. Round OM1b: a Jam's line is the same
        ("format jam", up to six slots, each with its place; outcome draw: a tie for first)."""
        m = re.search(r"format (?:showoff|jam): event (\w+), location (\d+), outcome (\w+), winner (-?\d+)(.*)", text)
        if not m:
            return None
        slots = {int(k): {"score": int(sc), "dnf": int(d), "auto": int(au), "bot_ticks": int(b)}
                 for k, sc, d, au, b in re.findall(r"; (\d+): score (-?\d+), dnf (\d), auto (\d), bot_ticks (\d+)",
                                                   m.group(5))}
        return {"event": m.group(1), "location": int(m.group(2)), "outcome": m.group(3), "winner": int(m.group(4)),
                "slots": slots}

    def crash_report(self, code):
        """Round N10: a server that died on its own (no standings, an exit code other than 0 and the load cap's): the
        exit code, its crash line and where its crash report is (the host's [crash] lines in server.log; on Windows
        the .crash-*.txt and minidump that SSX3_CRASH_DIR puts in the race's folder: game memory, never shared)."""
        exe = f"0x{code & 0xFFFFFFFF:08X}" if code is not None and code > 255 else str(code)
        what = ""
        try:
            text = open(self.log_path, "rb").read().decode("ascii", "replace")
            m = re.search(r"^\[crash\] (exception .*)$", text, re.M)
            what = f": {m.group(1).strip()}" if m else ""
        except OSError:
            pass
        files = sorted(f for f in os.listdir(self.dir) if ".crash-" in f) if os.path.isdir(self.dir) else []
        report = ", ".join(os.path.join(self.dir, f) for f in files) or self.log_path
        log(f"race {self.id}: the server crashed (exit {exe}){what}; crash report: {report}")

    def finish(self, failed=False):
        """The race is over: the results to the riders, then the lobby's post-race state or the vote. Round H6: the
        results say how it ended (`outcome`): finished (standings), called_off (the server's load cap found no rider
        in the race: exit 5, no standings) or failed (the server did not start, or ended with no standings). Round
        N10: crashed (the server died on its own mid-race, no standings: its crash report in the log); every human
        of the race gets the results, so each client (racing, or back in the hub) says the race ended."""
        self.state = "done"
        rows = [] if failed else self.standings()
        code = self.proc.poll() if self.proc is not None else None
        # round OL1b: the host ended it (the lobby's End match here, or the host's pause menu: the server says so)
        self.ended = self.ended or bool(re.search(r"ended by the host", self.log_text()))
        crashed = (not rows and not failed and not self.told_exit and not self.ended and code is not None
                   and code not in (0, CALLED_OFF_EXIT))
        outcome = ("ended" if self.ended and not failed else "finished" if rows else "crashed" if crashed
                   else "called_off" if code == CALLED_OFF_EXIT and not failed else "failed")
        if crashed:
            self.crash_report(code)
        log(f"race {self.id}: the race is over ({outcome}); standings: "
            + (", ".join(f"{r['place']}. {r['name']}{' AUTO' if r['auto'] else ''}" for r in rows) or "none"))
        if failed:
            try:
                os.remove(os.path.join(self.dir, "test.key"))
            except OSError:
                pass
        self.results = {"race_id": self.id, "from_lobby": self.lobby is not None, "track": self.track,
                        "outcome": outcome, "riders": rows, "event": self.event, "rules": self.rules}
        if outcome == "failed" and getattr(self, "refusal", ""):
            self.results["reason"] = self.refusal       # round SJ: why it did not start, in the player's words
        mr = self.match_result(self.log_text()) if rows else None
        if mr is not None:
            # round OL1a: the match's rules and how it ended (the host's end: the results so far)
            self.results["match"] = {k: mr[k] for k in ("heats", "played", "scoring", "contact", "ended_by_host")}
        fmt = self.rules["format"]
        so = self.showoff_result(self.log_text()) if rows and fmt in ("showoff", "jam") else None
        if so is not None:
            # round OM1a: the 1v1's result, as a rating will read it: the format, the event, win or draw, the winner
            w = so["winner"]
            self.results.update({"format": fmt, "event": so["event"],
                                 "match": {"result": so["outcome"], "winner_slot": w,
                                           "winner_id": self.humans[w].id if 0 <= w < len(self.humans) else -1}})
            log(f"race {self.id}: {fmt.capitalize()} {so['event']}: "
                + ("a draw" if w < 0 else f"{self.humans[w].name} wins")
                + "; " + ", ".join(f"{r['name']} {r.get('score', 0)}{' DNF' if r.get('dnf') else ''}"
                                   f"{' AUTO' if r.get('frozen') else ''}" for r in rows))
        self.record_results(rows, outcome)      # round LB1: the records, and the results' badges (L2)
        # round S2 (SOCIAL.md 4.7, 4.8): who left the race (AUTO at its end: the leader's vote doesn't take them), when
        # it ended (a party's time-out counts again from here)
        self.left_ids = {r["id"] for r in rows if r.get("auto") and 0 <= r.get("slot", -1) < len(self.humans)}
        for a in self.humans:
            a.race_done_at = time.monotonic()
        for a in self.humans:
            if a.race is self:
                S.push(a, "race.results", {"results": self.results_for(a)})     # (round R1: its own XP)
                social_after_results(a)         # round S1: the one snapshot after race.results (held while racing)
        party_race_end(self)                    # round S2: the held leaves (a restarted game), before any vote
        if self.ranked:                         # round R2: no Race Again; a call-off re-queues (RANKED.md 3.6)
            ranked_after(self, outcome)
        elif self.lobby is not None and self.lobby.code in S.lobbies:
            self.lobby.after_race()
        elif self.lobby is None and rows:
            self.vote_open = True
            self.vote_ends = time.monotonic() + ARGS.vote     # (round PT: monotonic)
            self.push_vote()
            self.vote_timer()

    def vote_timer(self):
        """The vote's close in --vote s (round S2: a method, so the self-test's fake clock closes it itself)."""
        threading.Timer(ARGS.vote, self.close_vote).start()

    # ---- round LB1 (fork issue #20): the records (docs/online/LEADERBOARDS.md) ----

    def records_start(self):
        """The race's row in the records (once)."""
        if RECORDS is None or self.in_records:
            return
        self.in_records = True
        try:
            RECORDS.race_start(self)
        except Exception as e:                  # (the records never stop a race or its results)
            log(f"race {self.id}: records: {type(e).__name__}: {e}")

    def heat_results(self, text, rows=None):
        """Each heat's results in the server's log TEXT: [(heat, {slot: {place, value, dnf, auto}})], the value in
        the board's units (a race's ms: its 1/60 s ticks; a trick event's points). A match over heats: its "[match]
        heat H of N over at race tick T" lines. One heat (no such line): the standings ROWS (none: []). AUTO: the bot
        drove the slot's finish crossing in the heat's ticks (round VF's rule); -1: no crossing seen."""
        cross = [(int(s), int(t), who == "the bot") for s, t, who in CROSS_RE.findall(text)]
        out, prev = [], -1
        for h, _, end, rest in HEAT_RE.findall(text):
            end = int(end)
            slots = {}
            for slot, place, kind, v, dnf in HEAT_ROW_RE.findall(rest):
                s, v = int(slot), int(v)
                c = [bot for cs, ct, bot in cross if cs == s and prev < ct <= end]
                slots[s] = {"place": int(place), "value": v * 1000 // 60 if kind == "time" else v, "dnf": int(dnf),
                            "auto": int(c[-1]) if c else -1}
            out.append((int(h), slots))
            prev = end
        if out or not rows:
            return out
        slots = {}
        for r in rows:
            c = [bot for cs, _, bot in cross if cs == r["slot"]]
            timed = self.event in TIME_EVENTS
            slots[r["slot"]] = {"place": r["place"], "value": r["time_ms"] if timed else r.get("score", -1),
                                "dnf": int(not r["finished"] or bool(r.get("dnf"))),
                                "auto": 1 if r["auto"] else int(c[-1]) if c else -1}
        return [(1, slots)]

    def build_id(self, text):
        """The race server's build id (its log's line "[build] LABEL, build id ID"), else a human's."""
        m = BUILD_LINE_RE.search(text)
        return m.group(2) if m else (self.humans[0].build if self.humans else "")

    def add_heat_runs(self, h, slots, text):
        """Heat H's eligible runs onto the board: a human's, finished, the player at the finish (not AUTO: a crossing
        by the player seen), a value above 0 (a trick run of no points enters no board)."""
        runs = []
        for s, v in sorted(slots.items()):
            if s >= len(self.humans) or v["dnf"] or v["auto"] != 0 or v["value"] <= 0:
                continue
            a = self.humans[s]
            runs.append({"account_id": a.id, "name": a.name, "character": self.chars[s], "value": v["value"],
                         "run_key": self.run_key, "heat": h, "slot": s, "build": self.build_id(text),
                         "at": time.time()})
        n = RECORDS.add_runs(self.board, runs) if runs else 0
        self.recorded |= {r["account_id"] for r in runs}
        log(f"race {self.id}: records: heat {h}: {n} run(s) on {self.board} (of {len(self.humans)} human(s))")
        if n:                                   # round L4: a run in the board's top 10 now keeps the race's input log
            with RECORDS.mu:
                ids = [x[0] for x in RECORDS.db.execute("SELECT id FROM runs WHERE run_key = ? AND heat = ?",
                                                        (self.run_key, h))]
            top = RECORDS.top10(self.board, RECORDS.epoch, ids)
            if top:
                self.keep_runs |= set(top)
                log(f"race {self.id}: records: heat {h}: run(s) {', '.join(map(str, top))} in the top 10 of "
                    f"{self.board}: the race's input log will be kept")

    def record_heats(self):
        """A match's heats that have ended (their lines in the server's log): their eligible runs, once each."""
        if RECORDS is None or self.board is None or not self.in_records:
            return
        try:
            text = self.log_text()
            for h, slots in self.heat_results(text):
                if h not in self.heats_done:
                    self.heats_done.add(h)
                    self.add_heat_runs(h, slots, text)
        except Exception as e:
            log(f"race {self.id}: records: {type(e).__name__}: {e}")

    def record_results(self, rows, outcome):
        """The race's end in the records: its heats not in yet (a single heat's runs only when it finished), the race
        with every rider and heat; then each eligible human's badges in the results (L2: best, rank, new_best) and the
        board ({id, kind, epoch})."""
        if RECORDS is None:
            return
        try:
            self.records_start()
            text = self.log_text()
            heats = self.heat_results(text, rows)
            if self.board is None:
                if rows and any(r["slot"] < len(self.humans) for r in rows):
                    log(f"race {self.id}: records: no board ({self.board_why})")
            elif HEAT_RE.search(text):
                for h, slots in heats:
                    if h not in self.heats_done:
                        self.heats_done.add(h)
                        self.add_heat_runs(h, slots, text)
            elif outcome == "finished" and heats:
                self.add_heat_runs(1, heats[0][1], text)
            if self.ranked:                     # round R2: the race server's no-shows (RANKED.md 3.6)
                self.no_shows = {int(s) for s in NO_SHOW_RE.findall(text)}
            RECORDS.race_end(self, rows, heats, outcome, self.build_id(text), ride_lines(text))
            self.record_xp(rows)                # round R1: the XP, levels and unlocks (RANKED.md 5, 7.1)
            if self.ranked:
                ranked_record(self, outcome)    # round R2: the rating, before race.results (RANKED.md 7.1)
            if self.board is not None and self.recorded:
                badges = records_badges(self, self.recorded)
                for r in rows:
                    if 0 <= r["slot"] < len(self.humans) and r["id"] in badges:
                        r.update(badges[r["id"]])
                self.results["board"] = {"id": self.board, "kind": BOARDS[self.board]["kind"],
                                         "epoch": RECORDS.epoch}
                log(f"race {self.id}: records: " + ", ".join(
                    f"{r['name']} #{r['rank']}{' NEW BEST' if r['new_best'] else ''}" for r in rows if "rank" in r))
        except Exception as e:
            log(f"race {self.id}: records: {type(e).__name__}: {e}")

    def record_xp(self, rows):
        """Round R1 (RANKED.md 5, 6.2, 7.1): the race's XP for its humans (xp_award, after its rows are in), then on
        each human's row of the results its level after the match (public, as in the lobby), and the receiving rider's
        own XP lines (self.xp, per account: race_results_for puts them on that rider's copy only). Never raises."""
        self.xp = {}
        try:
            got = xp_award(RECORDS, self.run_key, {a.id: a.tracks for a in self.humans})
        except Exception as e:                  # (the records never stop a race or its results)
            log(f"race {self.id}: records: XP: {type(e).__name__}: {e}")
            return
        for r in rows:
            if 0 <= r["slot"] < len(self.humans) and r["id"] in got:
                r["level"] = got[r["id"]]["level"]
        self.xp = got
        for aid, g in got.items():
            RM.levels[aid] = g["level"]         # round R2: the ranked queue's gate reads it from memory
        if got:
            log(f"race {self.id}: records: XP " + ", ".join(
                f"{a.name} +{got[a.id]['gained']} (level {got[a.id]['level']}"
                f"{', up' if got[a.id]['level_up'] else ''})" for a in self.humans if a.id in got))

    def results_for(self, acc):
        """Round R1: race.results for ACC: the shared results, with ACC's own row's `xp` (RANKED.md 6.2: XP numbers
        are the rider's own)."""
        mine = getattr(self, "xp", {}).get(acc.id)
        if not mine or not self.results:
            return self.results
        out = dict(self.results)
        out["riders"] = [dict(r, xp={k: mine[k] for k in ("gained", "lines", "level", "level_up", "into_level",
                                                          "level_xp", "unlocked")})
                         if 0 <= r.get("slot", -1) < len(self.humans) and r.get("id") == acc.id else r
                         for r in self.results.get("riders", [])]
        return out

    def keep_inputlog(self):
        """Round L4 (LEADERBOARDS.md section 12): the race's runs that entered a top 10 keep its input log: the race
        server's (runs/<race>/inputs.ssx3il, written at each heat's end and at its exit) copied into the kept logs'
        folder as <run_key>.ssx3il and set as those runs' reference. The cap: inputlogs_make_room. Never raises."""
        if RECORDS is None or not self.keep_runs:
            return
        try:
            inputlog_keep(self.run_key, os.path.join(self.dir, INPUTLOG_NAME), sorted(self.keep_runs),
                          f"race {self.id}")
        except Exception as e:                  # (the records never stop a race or its results)
            log(f"race {self.id}: records: the input log: {type(e).__name__}: {e}")

    def vote_json(self):
        voters = len(self.humans)
        return {"open": self.vote_open, "yes": len(self.votes), "needed": voters // 2 + 1, "voters": voters,
                "left_ms": max(0, int((self.vote_ends - time.monotonic()) * 1000)), "yes_ids": sorted(self.votes)}

    def push_vote(self):
        for a in self.humans:
            if a.race is self:
                S.push(a, "vote.updated", {"vote": self.vote_json()})

    def again_track(self):
        """Race Again's course and rules: a race moves on to the pool's next track (its defaults); a trick event (round
        UX2) keeps its event, format and rules on the same course (--showoff's: every race a Showoff), so a Showoff's
        Race Again is a Showoff, not a six-rider race."""
        if self.event in TRICK:
            return (showoff_track() if ARGS.showoff is not None else self.track), dict(self.rules)
        return (POOL[(POOL.index(self.track) + 1) % len(POOL)] if self.track in POOL else POOL[0]), None

    def vote(self, acc, yes):
        """Race Again (a majority of yes carries at once). Round S2 (SOCIAL.md 4.7, Q-S7): a party's leader votes for
        it: the yes counts once for each member present, not busy and still in the race's results (vote_counted); a
        member's own vote 409 party. When it carries, a yes-voting leader's members it didn't take leave the party."""
        if not self.vote_open:
            return False
        pt = party_of(acc)
        if pt is not None and acc is not pt.leader and pt.leader in self.humans:
            raise Fail(409, "party", PARTY_WORDS["vote"])
        ids = {acc.id}
        if pt is not None and acc is pt.leader:
            ids |= {a.id for a in pt.accs() if a is not acc and vote_counted(self, a)}
        (self.votes.update if yes else self.votes.difference_update)(ids)
        if len(self.votes) >= len(self.humans) // 2 + 1:
            self.vote_open = False
            self.push_vote()
            again = [a for a in self.humans if a.id in self.votes and a.race is self]
            for a in again:                     # round S2: a party goes on with its leader's present members only
                pt = party_of(a)
                if pt is not None and a is pt.leader:
                    for m in [m for m in pt.accs() if m not in again]:
                        party_leave(m, f"{m.name} left the party", "Your party went on to the next race without you")
            nxt, rules = self.again_track()
            log(f"race {self.id}: Race Again carried ({len(self.votes)} yes): a new match on {nxt['title']}")
            try:
                start_race(again, nxt, None, rules)
            except Fail as f:                   # round AH: no server free (or maintenance): back to the hub
                log(f"race {self.id}: Race Again not started: {f.message}")
                for a in again:
                    S.push(a, "vote.closed", {"vote": self.vote_json()})
                    a.race = None
        else:
            self.push_vote()
        return True

    def close_vote(self):
        with LOCK:
            if self.vote_open:
                self.vote_open = False
                log(f"race {self.id}: the vote closed ({len(self.votes)} yes)")
                for a in self.humans:
                    if a.race is self:
                        S.push(a, "vote.closed", {"vote": self.vote_json()})
                        a.race = None


def start_race(humans, track, lobby, rules=None, ranked="", duos=()):
    if not ARGS.exe:                            # round LB2: a hub for the website's tests runs no race servers
        log("race: not started: this hub has no race server (no --exe)")
        raise Fail(503, "no_server", "This service runs no races.")
    if at_cap():                                # round AH: --max-races ("Waiting for a server")
        log(f"race: not started: every race server is busy ({S.max_races})")
        raise Fail(503, "no_server", "Every race server is busy. Try again in a minute.")
    if ranked and not server_keys().get("min_humans"):
        raise Fail(503, "no_ranked", "Ranked needs a newer race server.")
    r = Race(humans, track, lobby, rules, ranked, duos)
    why = descriptor_problem(r.descriptor())       # round HL2: the race server's own check, before it is started
    if why and not ARGS.test_force_event:
        S.next_race = S.next_race - 1           # (no race id or port spent)
        S.port -= ARGS.race_hi is None
        log(f"race {r.id}: not started: its descriptor is refused ({why})")
        # round SJ: a line-up the server refuses in the player's words (the lobby's start checked it already)
        raise Fail(409, "not_allowed", lineup_problem(r.rules.get("format", ""), len(humans), r.ai)
                   or "That event can't run on that course.")
    if why:
        log(f"race {r.id}: TEST (--test-force-event): the descriptor the server must refuse ({why})")
    S.races[r.id] = r
    for a in humans:
        a.race = r
    if lobby:
        lobby.state, lobby.race = "starting", r
        lobby.broadcast()
    r.start()
    return r


# ---- round LB1 (fork issue #20): the leaderboards' records (docs/online/LEADERBOARDS.md) ---------------------------
# Every race's result goes into one SQLite file (--records; default results.db beside --state; no --state: in memory):
# the race (races), each of its riders, AI and DNF too (race_riders), each heat's places and values (race_heats), and
# each eligible human run (runs: LEADERBOARDS.md section 2) on its board and epoch. A heat's runs go in at the heat's
# end (its "[match] heat H of N over" line in the server's log), a single-heat race's at the race's end. The boards are
# COURSES' (table boards); a board's rows are each account's best run there (the view bests, the tie rule: one value
# shares a rank, the earlier run listed first). The reads (board_json, bests_json, boards_json) take the viewer and the
# account explicitly: the API v1 (Handler.records_call) serves them, and the website's internal API will serve the
# same. Moderation (runs_moderate: remove / restore, each logged in mod_log) is the admin socket's `records` command
# until the internal API. Values are never edited. One connection under its own lock (never the hub's LOCK inside it);
# WAL; `records backup` writes a consistent copy (the sqlite3 backup API) for the ops backup (notes/online/OPS.md).

LOCATION_CODES = ("ARA1", "BRA2", "CRA3", "DRA4", "ERA5", "ASS1", "DSS2", "ESS3", "ABA1", "CBA2", "EBA3", "BHP1",
                  "CHP2", "EHP3", "ABC1", "DBC2", "EBC3")     # eBELocationID 0-16 (pc/record/inputrecord.cpp's)
COURSE_TITLES = ("Snow Jam", "Metro-City", "Ruthless Ridge", "Intimidator", "Gravitude", "R&B", "Style Mile",
                 "Kick Doubt", "Crow's Nest", "Launch Time", "Much-2-Much", "The Junction", "Schizophrenia",
                 "Perpendiculous", "Happiness", "Ruthless", "The Throne")
TIME_EVENTS = ("race", "peakrace")      # boards of the finish time (ms, lower is better); the others: score, higher
DELETED_RIDER = "Deleted rider"         # a deleted account's runs stay, under this name (the user, 2026-12-10)
RECORDS_SCHEMA = 3                      # round L4: runs.input_log, the table input_logs; round R1: levels and ranks
RECORDS = None                          # the open Records (main; the self-test's own)
HEAT_RE = re.compile(r"\[match\] heat (\d+) of (\d+) over at race tick (\d+): (.*)")
HEAT_ROW_RE = re.compile(r"(\d+): place (\d+), (time|score) (-?\d+), dnf (\d)")
CROSS_RE = re.compile(r"slot (\d+) crossed the finish line at race tick (\d+) \((the bot|the player) driving")
BUILD_LINE_RE = re.compile(r"^\[build\] (.*?), build id (\S+)", re.M)
INPUTLOG_NAME = "inputs.ssx3il"         # round L4: the race server's input log in its runs/ folder (pc/net/inputlog.h)
# round LE: a run row's race format (races.format, the same file since LB1: derived, no schema change; run_format)
RUN_FORMAT_SQL = "(SELECT races.format FROM races WHERE races.run_key = {0}.run_key) AS race_format"


def fnv64(data, h=0xCBF29CE484222325):
    """FNV-1a 64 of DATA (an input log's sum: pc/net/inputlog.cpp PcInputLogFnv64)."""
    for b in data:
        h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


def inputlog_header(path):
    """Round L4: an input log's header (pc/net/inputlog.h) as a dict of its lines' values ("finish": the crossings'
    tuples; "bytes": the file's size), its payload's size and sum checked. @return (dict, "") or (None, why)"""
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError as e:
        return None, f"cannot read it ({e.strerror})"
    end = data.find(b"\n.\n")
    if not data.startswith(b"ssx3inputlog ") or end < 0:
        return None, "not an input log"
    head = {"finish": [], "bytes": len(data)}
    for line in data[:end].decode("ascii", "replace").split("\n"):
        k, _, v = line.partition(" ")
        if k == "finish":
            head["finish"].append(tuple(int(x) for x in v.split()))
        else:
            head[k] = v
    try:
        n, total = int(head["desc"]) + int(head["frames"]) + 8 * int(head["hashes"]), int(head["sum"], 16)
    except (KeyError, ValueError):
        return None, "its header is incomplete"
    payload = data[end + 3:]
    if len(payload) != n:
        return None, f"its payload is {len(payload)} bytes, its header says {n}"
    if fnv64(payload) != total:
        return None, "its sum does not hold (changed or damaged)"
    return head, ""


def inputlogs_dir():
    """Where the kept input logs are (--input-logs; default inputlogs/ beside --state), or None (none kept)."""
    if ARGS.input_logs:
        return os.path.abspath(ARGS.input_logs)
    return os.path.join(os.path.dirname(os.path.abspath(ARGS.state)), "inputlogs") if ARGS.state else None


def inputlogs_make_room(need, who):
    """The cap (--input-logs-cap MB): room for NEED more bytes, made by dropping the logs no run needs now (no run of
    theirs in a top 10 or removed; inputlog_spare), oldest first. @return True when there is room"""
    cap = int(ARGS.input_logs_cap * 1048576)
    n, total = RECORDS.inputlog_total()
    if total + need <= cap:
        return True
    dropped, freed = [], 0
    for file, size in RECORDS.inputlog_spare():
        if total - freed + need <= cap:
            break
        try:
            os.remove(os.path.join(inputlogs_dir(), file))
        except OSError:
            pass
        RECORDS.inputlog_drop(file)
        dropped.append(file)
        freed += size
    if dropped:
        more = " ..." if len(dropped) > 4 else ""
        log(f"{who}: records: input logs over the cap ({ARGS.input_logs_cap:g} MB): {len(dropped)} log(s) of runs no "
            f"longer in a top 10 dropped ({freed:,} bytes; {', '.join(dropped[:4])}{more})")
    if total - freed + need <= cap:
        return True
    log(f"{who}: records: input logs at the cap ({ARGS.input_logs_cap:g} MB, {n - len(dropped)} logs, "
        f"{total - freed:,} bytes), every one a top-10 or a removed run's: this log is not kept (raise "
        "--input-logs-cap)")
    return False


def inputlog_keep(run_key, src, run_ids, who):
    """RUN_IDS of race RUN_KEY entered a top 10: its input log SRC (the race server's) is copied into inputlogs_dir()
    as <run_key>.ssx3il (0600, through a .tmp) and becomes their reference, within the cap. @return the file or None"""
    d = inputlogs_dir()
    if d is None:
        log(f"{who}: records: run(s) {', '.join(map(str, run_ids))} in a top 10; no input log is kept (no --state "
            "or --input-logs)")
        return None
    head, why = inputlog_header(src)
    if head is None:
        log(f"{who}: records: run(s) {', '.join(map(str, run_ids))} in a top 10, but the race server's input log "
            f"is not kept: {why} ({src})")
        return None
    if not inputlogs_make_room(head["bytes"], who):
        return None
    os.makedirs(d, mode=0o700, exist_ok=True)
    file = f"{run_key}.ssx3il"
    with open(src, "rb") as f:
        data = f.read()
    tmp = os.path.join(d, file + ".tmp")
    with open(os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "wb") as f:
        f.write(data)
    os.replace(tmp, os.path.join(d, file))
    RECORDS.inputlog_keep(file, run_key, head, hashlib.sha256(data).hexdigest(), run_ids)
    log(f"{who}: records: input log kept for run(s) {', '.join(map(str, run_ids))}: {file}, {len(data):,} bytes, "
        f"{head.get('ticks', '?')} ticks of {head.get('slots', '?')} human slot(s), "
        f"{head.get('heats', '?').split()[0]} heat(s), build {head.get('build', '?')}")
    return file


def iso(t):
    """A time as the API gives it: ISO 8601 in UTC to the second ("2026-12-10T15:20:31Z"), or None."""
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(t)) if t else None


def board_catalogue():
    """The boards: one per COURSES row and board mode (a Race; a trick event's Jam: a solo run is a Jam of one; round
    LE: a Showoff's runs go on its event's Jam board, each row tagged by run_format). No board: Free Ride (no
    objective). Round TO: the Track Packs' boards are pack_boards' (keyed by the track's content hash; boards_refresh
    puts them after these). @return [dict] in COURSES' order"""
    out = []
    for c in COURSES:
        for mode in ("race", "jam"):
            ev = course_event(c, mode)
            if ev is None:
                continue
            timed = ev in TIME_EVENTS
            title = c.title or COURSE_TITLES[c.location]
            name = f"{title} {'Race' if timed else 'Jam'}" if c.type == "marathon" else f"{title} - {EVENT_NAMES[ev]}"
            out.append({"id": f"{ev}-{LOCATION_CODES[c.location].lower()}", "game": "ssx3", "pack": -1,
                        "location": c.location, "code": LOCATION_CODES[c.location], "type": c.type, "peak": c.peak,
                        "event": ev, "event_name": EVENT_NAMES[ev], "format": "" if timed else "jam", "title": title,
                        "name": name, "kind": "time_ms" if timed else "score",
                        "better": "lower" if timed else "higher", "engine": "", "hash": "", "current": True})
    return out


def pack_board_id(event, row):
    """Round TO: a Track Packs track's board for EVENT (race, slopestyle): "<event>-<game>-<the content hash's first 12
    hex digits>" ("slopestyle-tricky-3f9a1c2b7d10"; ^[a-z0-9-]{1,40}$): a conversion that changes the track's files
    is another track, with boards of its own."""
    return f"{event}-{row['game']}-{row['hash'][:12]}"


def pack_boards():
    """Round TO: the boards of the current pack set's tracks (PACKS), in the Track Packs menu's order: a Race board
    where the track offers Race, a Slopestyle board (Jam; a Showoff's runs go on it tagged, as SSX 3's) where it
    offers Jam; never Free Ride. Location 22, code "", peak None, type "" (SSX 3's track table types only); `name`
    says the game ("Snowdream (SSX Tricky) - Race": titles repeat across games)."""
    out = []
    for r in PACKS["tracks"]:
        for mode in ("race", "jam"):
            if mode not in r["modes"]:
                continue
            ev = TYPE_EVENTS["pack"][mode]
            timed = ev in TIME_EVENTS
            out.append({"id": pack_board_id(ev, r), "game": r["game"], "pack": r["pack"], "location": 22, "code": "",
                        "type": "", "peak": None, "event": ev, "event_name": EVENT_NAMES[ev],
                        "format": "" if timed else "jam", "title": r["title"],
                        "name": f"{r['title']} ({PACK_NAMES[r['game']]}) - {EVENT_NAMES[ev]}",
                        "kind": "time_ms" if timed else "score", "better": "lower" if timed else "higher",
                        "engine": r["engine"], "hash": r["hash"][:12], "current": True})
    return out


BOARDS = {b["id"]: b for b in board_catalogue()}


def boards_refresh():
    """Round TO: BOARDS again, in place (its readers hold the dict): SSX 3's (board_catalogue), the current pack set's
    (pack_boards, the menu's order), then the Track Packs boards the records hold for tracks no longer current (an
    older conversion: `current` false; their runs stay readable, nothing new goes on them). The current ones go into
    the records' boards table."""
    cur = board_catalogue() + pack_boards()
    ids, old = {b["id"] for b in cur}, []
    if RECORDS is not None:
        with RECORDS.mu:
            rows = RECORDS.db.execute("SELECT id, json FROM boards WHERE game != 'ssx3' ORDER BY rowid").fetchall()
        for r in rows:
            try:
                b = json.loads(r["json"]) if r["id"] not in ids else None
            except ValueError:
                b = None
            if isinstance(b, dict) and b.get("id") == r["id"]:
                old.append(dict(b, current=False))
    BOARDS.clear()
    BOARDS.update((b["id"], b) for b in cur + old)
    if RECORDS is not None:
        RECORDS.boards_put(cur)


def board_of(race):
    """RACE's board: (board id, "") or (None, why it has none: LEADERBOARDS.md sections 1 and 2). Round LE (the user,
    2026-12-11): every online run counts, whatever its lobby's rules (contact on or off, any humans / AI split) or
    format (a Showoff on its event's Jam board); left out: a test race, a Track Packs track, Free Ride. Which runs of
    a race go on: Race.add_heat_runs (a human's, finished, not AUTO at the finish, above 0; each heat its own run)."""
    if ARGS is not None and ARGS.test_force_event:
        return None, "a test race (--test-force-event)"
    if race.event == "freeride":
        return None, "Free Ride (no objective)"
    if int(race.track.get("pack", -1)) >= 0:    # round TO: the track's own boards (pack_boards)
        row = pack_row(race.track)
        bid = pack_board_id(race.event, row) if row is not None else ""
        if not BOARDS.get(bid, {}).get("current"):
            return None, f"no board for {race.event} on the Track Packs track {race.track.get('engine', '')}"
        return bid, ""
    loc = int(race.track.get("location", 0))
    bid = f"{race.event}-{LOCATION_CODES[loc].lower()}" if 0 <= loc < len(LOCATION_CODES) else ""
    if bid not in BOARDS:
        return None, f"no board for {race.event} at location {loc}"
    return bid, ""


def run_format(board, race_format):
    """Round LE: a run's format as the API gives it (a row's `format`): "showoff" (its race a Showoff: the "1v1"
    tag), else "jam" on a trick event's board, "race" on a race's. RACE_FORMAT: its race's (races.format, stored for
    every race since LB1: "" / jam / showoff; None when the row lacks it)."""
    if race_format == "showoff":
        return "showoff"
    return "race" if BOARDS.get(board, {}).get("kind") == "time_ms" else "jam"


def rider_shown(account_id, stored):
    """The one place that decides how a rider of the records reads (board rows, bests, races; LEADERBOARDS.md 9.1):
    (name, deleted). The account's current rider name; a deleted account's "Deleted rider" and `deleted` (the user,
    2026-12-10: its runs stay; round LB2: the website links a name only when `deleted` is false). Offline
    (--records-dump with no --state) the name stored with the run."""
    if account_id is None:
        return DELETED_RIDER, True
    acc = S.accounts.get(account_id)
    if acc is not None and acc.name_set and acc.name:
        return acc.name, False
    return (stored, False) if not S.accounts else (DELETED_RIDER, True)


def shown_name(account_id, stored):
    """The name a row shows (rider_shown's)."""
    return rider_shown(account_id, stored)[0]


class Records:
    """The records file (round LB1): its tables, the writes at a heat's and a race's end, the reads, moderation."""

    SCHEMA = """
    CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT);
    CREATE TABLE IF NOT EXISTS epochs (id TEXT PRIMARY KEY, label TEXT NOT NULL, started_at REAL NOT NULL,
        ended_at REAL);
    CREATE TABLE IF NOT EXISTS boards (id TEXT PRIMARY KEY, game TEXT NOT NULL, pack INTEGER NOT NULL,
        location INTEGER, code TEXT, type TEXT, peak INTEGER, event TEXT NOT NULL, kind TEXT NOT NULL,
        better TEXT NOT NULL, title TEXT, json TEXT NOT NULL, updated_at REAL);
    CREATE TABLE IF NOT EXISTS races (run_key TEXT PRIMARY KEY, race_id INTEGER, started_at REAL, ended_at REAL,
        outcome TEXT NOT NULL, pack INTEGER, location INTEGER, engine TEXT, title TEXT, mode INTEGER, type TEXT,
        format TEXT, event TEXT, rules_json TEXT, from_lobby INTEGER, humans INTEGER, ai INTEGER, heats INTEGER,
        build TEXT, data_hash TEXT, epoch TEXT, board TEXT, board_why TEXT);
    CREATE TABLE IF NOT EXISTS race_riders (run_key TEXT NOT NULL, slot INTEGER NOT NULL, account_id INTEGER,
        name_at_time TEXT, character INTEGER, place INTEGER, finished INTEGER, dnf INTEGER, auto INTEGER,
        time_ms INTEGER, score INTEGER, match_total INTEGER, PRIMARY KEY (run_key, slot));
    CREATE TABLE IF NOT EXISTS race_heats (run_key TEXT NOT NULL, heat INTEGER NOT NULL, slot INTEGER NOT NULL,
        place INTEGER, value INTEGER, dnf INTEGER, auto INTEGER, PRIMARY KEY (run_key, heat, slot));
    CREATE TABLE IF NOT EXISTS runs (id INTEGER PRIMARY KEY AUTOINCREMENT, board TEXT NOT NULL, epoch TEXT NOT NULL,
        account_id INTEGER, name_at_time TEXT NOT NULL, character INTEGER, value INTEGER NOT NULL,
        sv INTEGER NOT NULL, run_key TEXT NOT NULL, heat INTEGER NOT NULL, slot INTEGER NOT NULL, build TEXT,
        at REAL NOT NULL, removed_at REAL, removed_by TEXT, removed_reason TEXT, input_log TEXT,
        UNIQUE (run_key, heat, slot));
    CREATE INDEX IF NOT EXISTS runs_board ON runs (board, epoch, account_id, sv);
    CREATE INDEX IF NOT EXISTS runs_account ON runs (account_id);
    CREATE TABLE IF NOT EXISTS mod_log (id INTEGER PRIMARY KEY AUTOINCREMENT, at REAL NOT NULL, actor TEXT NOT NULL,
        action TEXT NOT NULL, target TEXT NOT NULL, reason TEXT NOT NULL, runs INTEGER NOT NULL);
    CREATE TABLE IF NOT EXISTS input_logs (file TEXT PRIMARY KEY, run_key TEXT NOT NULL, bytes INTEGER NOT NULL,
        sha256 TEXT NOT NULL, kept_at REAL NOT NULL, build TEXT, data_hash TEXT, epoch TEXT, ticks INTEGER,
        heats INTEGER);
    CREATE VIEW IF NOT EXISTS bests AS SELECT * FROM (SELECT runs.*, ROW_NUMBER() OVER (PARTITION BY board, epoch,
        account_id ORDER BY sv, at, id) AS nth FROM runs WHERE removed_at IS NULL) WHERE nth = 1;
    """
    # round R1 (RANKED.md 7.1, schema 3): the columns added to schema 2's tables (ALTERed on an older file), then the
    # tables of levels, XP and (R2) ranks. As built: race_heats gains ride_ms / bot_ms / idle_ms too (the riding line
    # is per heat, and XP pays heat by heat); race_riders' are the sums over the heats.
    COLUMNS_3 = (("races", "ranked", "TEXT"), ("races", "season", "TEXT"), ("races", "rated", "TEXT"),
                 ("race_riders", "ride_ms", "INTEGER"), ("race_riders", "bot_ms", "INTEGER"),
                 ("race_riders", "idle_ms", "INTEGER"), ("race_riders", "left_match", "INTEGER"),
                 ("race_riders", "no_show", "INTEGER"), ("race_heats", "ride_ms", "INTEGER"),
                 ("race_heats", "bot_ms", "INTEGER"), ("race_heats", "idle_ms", "INTEGER"),
                 ("epochs", "season", "TEXT"))
    SCHEMA_3 = """
    CREATE TABLE IF NOT EXISTS seasons (id TEXT PRIMARY KEY, label TEXT NOT NULL, started_at REAL NOT NULL,
        ended_at REAL, carried_from TEXT, params TEXT NOT NULL);
    CREATE TABLE IF NOT EXISTS ratings (account_id INTEGER NOT NULL, ladder TEXT NOT NULL, season TEXT NOT NULL,
        mu REAL NOT NULL, sigma REAL NOT NULL, rp INTEGER NOT NULL, placed INTEGER NOT NULL, matches INTEGER NOT NULL,
        wins INTEGER NOT NULL, opponents INTEGER NOT NULL, peak_rp INTEGER, peak_at REAL, last_at REAL,
        PRIMARY KEY (account_id, ladder, season));
    CREATE TABLE IF NOT EXISTS rating_events (id INTEGER PRIMARY KEY AUTOINCREMENT, run_key TEXT NOT NULL,
        ladder TEXT NOT NULL, season TEXT NOT NULL, account_id INTEGER NOT NULL, slot INTEGER NOT NULL,
        place INTEGER NOT NULL, humans INTEGER NOT NULL, outcome TEXT NOT NULL, mu0 REAL, sigma0 REAL, mu1 REAL,
        sigma1 REAL, rp0 INTEGER, rp1 INTEGER, expected REAL, rp_place INTEGER, rp_catch_up INTEGER, at REAL NOT NULL,
        UNIQUE (run_key, account_id));
    CREATE TABLE IF NOT EXISTS voids (run_key TEXT NOT NULL, account_id INTEGER NOT NULL DEFAULT 0,
        kind TEXT NOT NULL, at REAL NOT NULL, actor TEXT NOT NULL, reason TEXT NOT NULL, undone_at REAL,
        PRIMARY KEY (run_key, account_id, kind));
    CREATE TABLE IF NOT EXISTS xp_events (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL,
        run_key TEXT, heat INTEGER, reason TEXT NOT NULL, xp INTEGER NOT NULL, rules INTEGER NOT NULL,
        source TEXT NOT NULL, at REAL NOT NULL, voided INTEGER NOT NULL DEFAULT 0);
    CREATE INDEX IF NOT EXISTS xp_account ON xp_events (account_id, at);
    CREATE INDEX IF NOT EXISTS xp_run ON xp_events (run_key);
    CREATE TABLE IF NOT EXISTS levels (account_id INTEGER PRIMARY KEY, xp INTEGER NOT NULL, level INTEGER NOT NULL,
        updated_at REAL NOT NULL);
    CREATE TABLE IF NOT EXISTS penalties (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL,
        run_key TEXT, ladder TEXT NOT NULL, kind TEXT NOT NULL, rp INTEGER NOT NULL DEFAULT 0, at REAL NOT NULL,
        until REAL NOT NULL);
    CREATE TABLE IF NOT EXISTS unlocks (account_id INTEGER NOT NULL, kind TEXT NOT NULL, id TEXT NOT NULL,
        at REAL NOT NULL, PRIMARY KEY (account_id, kind, id));
    CREATE INDEX IF NOT EXISTS race_riders_account ON race_riders (account_id);
    CREATE VIEW IF NOT EXISTS course_stats AS SELECT rr.account_id, r.pack, r.location, r.engine, r.event,
        MAX(r.board) AS board, MAX(r.title) AS title, COUNT(*) AS races,
        SUM(rr.finished AND rr.auto = 0) AS finished, SUM(rr.place = 1) AS wins, SUM(rr.place <= 3) AS podiums,
        SUM(COALESCE(rr.ride_ms, CASE WHEN rr.auto = 0 THEN max(0, r.ended_at - r.started_at - 30) * 1000 ELSE 0 END))
            / 60000.0 AS minutes, MAX(r.ended_at) AS last_at
        FROM race_riders rr JOIN races r USING (run_key)
        WHERE rr.account_id IS NOT NULL AND r.outcome IN ('finished', 'ended')
            AND COALESCE(r.board_why, '') NOT LIKE 'a test race%'
        GROUP BY rr.account_id, r.pack, r.location, r.engine, r.event;
    """

    def __init__(self, path, epoch, label="", readonly=False):
        import sqlite3
        self.path, self.epoch, self.mu = path or ":memory:", epoch, threading.Lock()
        self.readonly = readonly
        if readonly:                            # --records-dump: the file as it is (its open epoch the current)
            self.db = sqlite3.connect(f"file:{urllib.parse.quote(path)}?mode=ro", uri=True, check_same_thread=False)
            self.db.row_factory = sqlite3.Row
            row = self.db.execute("SELECT id FROM epochs WHERE ended_at IS NULL").fetchone()
            self.epoch = row[0] if row else epoch
            return
        self.db = sqlite3.connect(self.path, check_same_thread=False, isolation_level=None)
        self.db.row_factory = sqlite3.Row
        self.db.execute("PRAGMA busy_timeout = 5000")
        if path:
            self.db.execute("PRAGMA journal_mode = WAL")
            self.db.execute("PRAGMA synchronous = NORMAL")
            try:
                os.chmod(path, 0o600)
            except OSError:
                pass
        with self.mu:
            old = self.db.execute("SELECT 1 FROM sqlite_master WHERE name = 'runs'").fetchone() is not None
            if old and "input_log" not in [c[1] for c in self.db.execute("PRAGMA table_info(runs)")]:
                self.db.execute("ALTER TABLE runs ADD COLUMN input_log TEXT")   # round L4: schema 1 -> 2
                log("records: schema 1 -> 2 (round L4: runs.input_log, the table input_logs)")
            self.db.executescript(self.SCHEMA)  # (its own transaction: executescript commits first)
            added = []
            for table, col, kind in self.COLUMNS_3:     # round R1: schema 2 -> 3 (RANKED.md 7.1)
                if col not in [c[1] for c in self.db.execute(f"PRAGMA table_info({table})")]:
                    self.db.execute(f"ALTER TABLE {table} ADD COLUMN {col} {kind}")
                    added.append(f"{table}.{col}")
            self.db.executescript(self.SCHEMA_3)
            if old and added:
                log(f"records: schema 2 -> 3 (round R1: levels, XP, ranks' tables; {len(added)} columns)")
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO meta VALUES ('schema_version', ?)", (str(RECORDS_SCHEMA),))
            # round R1: when the file became schema 3 (--xp-rebuild: races that ended before it are the backfill's,
            # those after the live award's); a new file has nothing to backfill
            if not self.db.execute("SELECT 1 FROM meta WHERE key = 'schema3_at'").fetchone():
                self.db.execute("INSERT INTO meta VALUES ('schema3_at', ?)", (repr(time.time()),))
                if not self.db.execute("SELECT 1 FROM races LIMIT 1").fetchone():
                    self.db.execute("INSERT OR REPLACE INTO meta VALUES ('xp_backfill', ?)",
                                    (json.dumps({"at": time.time(), "events": 0, "races": 0}),))
            self.boards_write([b for b in BOARDS.values() if b.get("current", True)])
            now, carried = time.time(), None
            if not self.db.execute("SELECT 1 FROM epochs WHERE id = ?", (epoch,)).fetchone():
                self.db.execute("UPDATE epochs SET ended_at = ? WHERE ended_at IS NULL", (now,))
                self.db.execute("INSERT INTO epochs (id, label, started_at, ended_at) VALUES (?, ?, ?, NULL)",
                                (epoch, label or epoch.capitalize(), now))
                # round R1: a new epoch closes the open ranked season and opens its own (RANKED.md 3.5's default,
                # `new`; round R2's --ranked-season carry keeps the open one, the new epoch counting toward it)
                if ranked_season_mode() == "new":
                    old = self.db.execute("SELECT id FROM seasons WHERE ended_at IS NULL").fetchone()
                    carried = old[0] if old else None
                    self.db.execute("UPDATE seasons SET ended_at = ? WHERE ended_at IS NULL", (now,))
            else:
                self.db.execute("UPDATE epochs SET ended_at = ? WHERE ended_at IS NULL AND id != ?", (now, epoch))
                self.db.execute("UPDATE epochs SET ended_at = NULL WHERE id = ?", (epoch,))
                if label:
                    self.db.execute("UPDATE epochs SET label = ? WHERE id = ?", (label, epoch))
            lost = self.db.execute("UPDATE races SET outcome = 'lost' WHERE outcome = 'racing'").rowcount
            # round R1: the open ranked season (RANKED.md 3.5; R2 rates it): the epoch's id when none is open yet,
            # and the epoch counts toward the open season
            season = self.db.execute("SELECT id FROM seasons WHERE ended_at IS NULL").fetchone()
            if season is None:                  # (round R2: the soft reset from the season just closed, if any)
                ranked_season_open(self.db, epoch, label, now, carried)
                season = (epoch,)
            self.db.execute("UPDATE epochs SET season = ? WHERE id = ? AND season IS NULL", (season[0], epoch))
        if lost:
            log(f"records: {lost} race(s) under way at the hub's last stop marked lost")
        try:
            xp_backfill(self)                   # round R1: once, on a file with races and no XP (RANKED.md 7.2)
        except Exception as e:                  # (logged; the hub runs on: --xp-rebuild can redo it)
            log(f"records: XP backfill: {type(e).__name__}: {e}")

    def boards_write(self, boards):
        """The boards table's rows of BOARDS (dicts; under self.mu, in a transaction): new ones in, known ones'
        title and json brought up to date."""
        for b in boards:
            self.db.execute("INSERT INTO boards (id, game, pack, location, code, type, peak, event, kind, better, "
                            "title, json) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) ON CONFLICT (id) DO UPDATE "
                            "SET title = excluded.title, json = excluded.json",
                            (b["id"], b["game"], b["pack"], b["location"], b["code"], b["type"], b["peak"],
                             b["event"], b["kind"], b["better"], b["title"], json.dumps(dict(b, current=True))))

    def boards_put(self, boards):
        """Round TO: boards_write in its own transaction (the pack set's boards at its load); none on a read-only
        records file (--records-dump)."""
        if getattr(self, "readonly", False):
            return
        with self.mu, self.tx():
            self.boards_write(boards)

    def tx(self):
        """A write transaction (BEGIN IMMEDIATE .. COMMIT, ROLLBACK on an error). Under self.mu."""
        db = self.db

        class Tx:
            def __enter__(self):
                db.execute("BEGIN IMMEDIATE")

            def __exit__(self, kind, *a):
                db.execute("COMMIT" if kind is None else "ROLLBACK")
        return Tx()

    # ---- the writes -------------------------------------------------------------------------------------------------

    def race_start(self, race):
        """The race's row as it starts (outcome "racing": a hub stopped meanwhile leaves it "lost")."""
        t = race.track
        c = course_of(t)
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO races (run_key, race_id, started_at, outcome, pack, location, "
                            "engine, title, mode, type, format, event, rules_json, from_lobby, humans, ai, heats, "
                            "data_hash, epoch, board, board_why, ranked, season) VALUES (?, ?, ?, 'racing', ?, ?, ?, "
                            "?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                            (race.run_key, race.id, time.time(), int(t.get("pack", -1)), int(t.get("location", 0)),
                             str(t.get("engine", "")), str(t.get("title", "")), int(t.get("mode", 0)),
                             c.type if c else "pack", race.rules.get("format", ""), race.event,
                             json.dumps(race.rules, sort_keys=True), int(race.lobby is not None), len(race.humans),
                             race.ai, int(race.rules.get("heats", 1) or 1), race.humans[0].data if race.humans else "",
                             self.epoch, race.board, race.board_why, getattr(race, "ranked", "") or None,
                             getattr(race, "season", None) if getattr(race, "ranked", "") else None))

    def add_runs(self, board, runs):
        """Eligible runs (dicts: account_id, name, character, value, run_key, heat, slot, build, at) onto BOARD in
        this epoch; a run already in (its race, heat and slot) is kept. @return the runs added"""
        better = BOARDS[board]["better"]
        n = 0
        with self.mu, self.tx():
            for r in runs:
                n += self.db.execute(
                    "INSERT OR IGNORE INTO runs (board, epoch, account_id, name_at_time, character, value, sv, "
                    "run_key, heat, slot, build, at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                    (board, self.epoch, r["account_id"], r["name"], r["character"], r["value"],
                     r["value"] if better == "lower" else -r["value"], r["run_key"], r["heat"], r["slot"],
                     r["build"], r["at"])).rowcount
            if n:
                self.db.execute("UPDATE boards SET updated_at = ? WHERE id = ?", (time.time(), board))
        return n

    def race_end(self, race, rows, heats, outcome, build, ride=None):
        """The race's end: its row, every rider (AI and DNF too), every heat's places and values. Round R1: RIDE (the
        race server's riding lines, ride_lines: {heat: {slot: (ride ms, bot ms, idle ms, the bot at the end)}}; {}
        from a server before 0.9.0) gives each human's and heat's ride_ms, bot_ms and idle_ms, and left_match: AUTO at
        the end (the bot drove the last heat's end or finish crossing, a Showoff's frozen score, the bot's final
        crossing)."""
        ride = ride or {}
        last = max(ride) if ride else None
        with self.mu, self.tx():
            self.db.execute("UPDATE races SET ended_at = ?, outcome = ?, build = ?, heats = ? WHERE run_key = ?",
                            (time.time(), outcome, build, max([1] + [h for h, _ in heats]), race.run_key))
            for r in rows:
                human = 0 <= r["slot"] < len(race.humans)
                mine = [v[r["slot"]] for v in ride.values() if r["slot"] in v] if human else []
                sums = [sum(m[k] for m in mine) for k in range(3)] if mine else [None] * 3
                left = no_show = None
                if human:
                    left = int(bool(r["auto"]) or bool(r.get("frozen"))
                               or bool(last is not None and r["slot"] in ride[last] and ride[last][r["slot"]][3]))
                    if getattr(race, "ranked", ""):     # round R2 (RANKED.md 3.2, 3.6): the bot's share; no-shows
                        left = int(left or bot_share_left(*sums))
                        no_show = int(r["slot"] in race.no_shows)
                self.db.execute("INSERT OR REPLACE INTO race_riders (run_key, slot, account_id, name_at_time, "
                                "character, place, finished, dnf, auto, time_ms, score, match_total, ride_ms, bot_ms, "
                                "idle_ms, left_match, no_show) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, "
                                "?)",
                                (race.run_key, r["slot"], r["id"] if human else None, r["name"], r["character"],
                                 r["place"], int(bool(r["finished"])), int(bool(r.get("dnf", not r["finished"]))),
                                 int(bool(r["auto"])), r["time_ms"], r.get("score", -1), r.get("match_total"),
                                 sums[0], sums[1], sums[2], left, no_show))
            for h, slots in heats:
                for slot, v in slots.items():
                    rd = ride.get(h, {}).get(slot) if 0 <= slot < len(race.humans) else None
                    self.db.execute("INSERT OR REPLACE INTO race_heats (run_key, heat, slot, place, value, dnf, auto, "
                                    "ride_ms, bot_ms, idle_ms) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                                    (race.run_key, h, slot, v["place"], v["value"], v["dnf"], v["auto"],
                                     rd[0] if rd else None, rd[1] if rd else None, rd[2] if rd else None))

    # ---- the reads --------------------------------------------------------------------------------------------------

    def epoch_ok(self, epoch):
        with self.mu:
            return self.db.execute("SELECT 1 FROM epochs WHERE id = ?", (epoch,)).fetchone() is not None

    def board_rows(self, board, epoch):
        """BOARD's ranked rows in EPOCH (each account's best; RANK: one value, one rank), in the board's order."""
        with self.mu:
            return self.db.execute("SELECT *, RANK() OVER (ORDER BY sv) AS rank, " + RUN_FORMAT_SQL.format("bests")
                                   + " FROM bests WHERE board = ? AND epoch = ? ORDER BY sv, at, id",
                                   (board, epoch)).fetchall()

    def tops(self, epoch, n):
        """Round WLB: every board's first N ranked rows in EPOCH, each board's in board_rows' order (the boards list's
        top 3: one query, not one per board). @return {board: [rows]}"""
        out = {}
        with self.mu:
            for r in self.db.execute("SELECT * FROM (SELECT *, RANK() OVER (PARTITION BY board ORDER BY sv) AS rank, "
                                     "ROW_NUMBER() OVER (PARTITION BY board ORDER BY sv, at, id) AS place, "
                                     + RUN_FORMAT_SQL.format("bests") + " FROM bests WHERE epoch = ?) WHERE place <= ? "
                                     "ORDER BY board, place", (epoch, n)):
                out.setdefault(r["board"], []).append(r)
        return out

    def best_of(self, board, epoch, account_id, without_key=None):
        """ACCOUNT_ID's best run on BOARD in EPOCH (WITHOUT_KEY: leaving that race's runs out), or None."""
        with self.mu:
            return self.db.execute("SELECT * FROM runs WHERE board = ? AND epoch = ? AND account_id = ? AND "
                                   "removed_at IS NULL AND run_key != ? ORDER BY sv, at, id LIMIT 1",
                                   (board, epoch, account_id, without_key or "")).fetchone()

    def rank_of(self, board, epoch, sv):
        with self.mu:
            return 1 + self.db.execute("SELECT COUNT(*) FROM bests WHERE board = ? AND epoch = ? AND sv < ?",
                                       (board, epoch, sv)).fetchone()[0]

    def counts(self, epoch):
        with self.mu:
            return {r[0]: r[1] for r in self.db.execute("SELECT board, COUNT(*) FROM bests WHERE epoch = ? GROUP BY "
                                                        "board", (epoch,))}

    def updated(self):
        with self.mu:
            return {r[0]: r[1] for r in self.db.execute("SELECT id, updated_at FROM boards")}

    def epochs(self):
        with self.mu:
            return [{"id": r["id"], "label": r["label"], "started_at": iso(r["started_at"]),
                     "ended_at": iso(r["ended_at"]), "current": r["id"] == self.epoch}
                    for r in self.db.execute("SELECT * FROM epochs ORDER BY started_at")]

    def removed_runs(self, board, epoch):
        with self.mu:
            return self.db.execute("SELECT *, NULL AS rank, " + RUN_FORMAT_SQL.format("runs") + " FROM runs WHERE "
                                   "board = ? AND epoch = ? AND removed_at IS NOT NULL ORDER BY sv, at, id",
                                   (board, epoch)).fetchall()

    def account_bests(self, account_id, epoch):
        with self.mu:
            return self.db.execute("SELECT *, " + RUN_FORMAT_SQL.format("bests") + " FROM bests WHERE account_id = ? "
                                   "AND epoch = ? ORDER BY board", (account_id, epoch)).fetchall()

    # ---- round LB2: the race reads and the moderation's lists (the internal API: HUB.md section 40) -----------------

    def race_page(self, account_id=None, location=None, event=None, outcomes=("finished", "ended"), after=None,
                  limit=50, board=None):
        """Races newest first (started_at, then run_key, both descending) with ACCOUNT_ID among their riders, at SSX 3's
        LOCATION, of EVENT, their outcome in OUTCOMES (None: any but "racing"), after AFTER ((started_at, run_key):
        the previous page's last). @return at most LIMIT + 1 rows (one more: there is a next page)"""
        where, args = ["outcome != 'racing'"], []
        if outcomes:
            where.append(f"outcome IN ({', '.join('?' * len(outcomes))})")
            args += list(outcomes)
        if account_id is not None:
            where.append("run_key IN (SELECT run_key FROM race_riders WHERE account_id = ?)")
            args.append(account_id)
        if location is not None:
            where += ["pack = -1", "location = ?"]
            args.append(location)
        if event:
            where.append("event = ?")
            args.append(event)
        if board:                               # round TO: its board (races.board)
            where.append("board = ?")
            args.append(board)
        if after is not None:
            where.append("(started_at < ? OR (started_at = ? AND run_key < ?))")
            args += [after[0], after[0], after[1]]
        with self.mu:
            return self.db.execute(f"SELECT * FROM races WHERE {' AND '.join(where)} ORDER BY started_at DESC, "
                                   "run_key DESC LIMIT ?", args + [limit + 1]).fetchall()

    def race_one(self, run_key):
        with self.mu:
            return self.db.execute("SELECT * FROM races WHERE run_key = ?", (run_key,)).fetchone()

    def race_riders(self, run_keys):
        """Every rider (AI and DNF too) of the races RUN_KEYS. @return {run_key: [rows in slot order]}"""
        out = {k: [] for k in run_keys}
        if run_keys:
            with self.mu:
                for r in self.db.execute(f"SELECT * FROM race_riders WHERE run_key IN "
                                         f"({', '.join('?' * len(run_keys))}) ORDER BY run_key, slot", list(run_keys)):
                    out[r["run_key"]].append(r)
        return out

    def race_detail(self, run_key):
        """One race's heats (heat, slot order) and runs (removed ones too). @return (heats, runs)"""
        with self.mu:
            return (self.db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot",
                                    (run_key,)).fetchall(),
                    self.db.execute("SELECT * FROM runs WHERE run_key = ? ORDER BY heat, slot", (run_key,)).fetchall())

    def run_one(self, run_id):
        with self.mu:
            return self.db.execute("SELECT *, NULL AS rank, " + RUN_FORMAT_SQL.format("runs") + " FROM runs WHERE "
                                   "id = ?", (run_id,)).fetchone()

    def run_page(self, account_id=None, board=None, epoch=None, removed=None, before=None, limit=50):
        """Runs newest first (id descending), removed ones too (REMOVED True: only them; False: none of them), of
        ACCOUNT_ID, on BOARD, in EPOCH, with ids below BEFORE. @return at most LIMIT + 1 rows"""
        where, args = ["1"], []
        for col, v in (("account_id", account_id), ("board", board), ("epoch", epoch)):
            if v is not None:
                where.append(f"{col} = ?")
                args.append(v)
        if removed is not None:
            where.append("removed_at IS NOT NULL" if removed else "removed_at IS NULL")
        if before is not None:
            where.append("id < ?")
            args.append(before)
        with self.mu:
            return self.db.execute(f"SELECT *, NULL AS rank, {RUN_FORMAT_SQL.format('runs')} FROM runs WHERE "
                                   f"{' AND '.join(where)} ORDER BY id DESC LIMIT ?", args + [limit + 1]).fetchall()

    def best_id(self, board, epoch, account_id):
        """The run that is ACCOUNT_ID's best on BOARD in EPOCH (the view bests), or None."""
        with self.mu:
            r = self.db.execute("SELECT id FROM bests WHERE board = ? AND epoch = ? AND account_id = ?",
                                (board, epoch, account_id)).fetchone()
        return r[0] if r else None

    # ---- round L4: the kept input logs (LEADERBOARDS.md section 12) ------------------------------------------------

    def top10(self, board, epoch, run_ids):
        """Of RUN_IDS (just recorded on BOARD in EPOCH), those in the board's top 10 now: the account's best there
        (the view bests) with a rank of 10 or better (the board's own rank). @return [run id]"""
        with self.mu:
            return [r[0] for r in self.db.execute(
                f"SELECT id FROM bests WHERE board = ? AND epoch = ? AND id IN ({', '.join('?' * len(run_ids))}) AND "
                "(SELECT COUNT(*) FROM bests b WHERE b.board = bests.board AND b.epoch = bests.epoch AND b.sv < "
                "bests.sv) < 10", [board, epoch] + list(run_ids))] if run_ids else []

    def inputlog_keep(self, file, run_key, head, sha, run_ids):
        """The kept log FILE (its HEAD: inputlog_header's) of RUN_KEY becomes RUN_IDS' reference."""
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO input_logs VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                            (file, run_key, head["bytes"], sha, time.time(), head.get("build", ""),
                             head.get("data", ""), head.get("epoch", ""), int(head.get("ticks", 0)),
                             int(head.get("heats", "0").split()[0])))
            self.db.execute(f"UPDATE runs SET input_log = ? WHERE id IN ({', '.join('?' * len(run_ids))})",
                            [file] + list(run_ids))

    def inputlog_total(self):
        with self.mu:
            return self.db.execute("SELECT COUNT(*), COALESCE(SUM(bytes), 0) FROM input_logs").fetchone()

    def inputlog_spare(self):
        """The kept logs no run needs now, oldest first: none of their runs in its board's top 10 (in its epoch) or
        removed (a moderated run keeps its log: the evidence). @return [(file, bytes)]"""
        with self.mu:
            return [(r[0], r[1]) for r in self.db.execute(
                "SELECT file, bytes FROM input_logs l WHERE NOT EXISTS (SELECT 1 FROM runs r WHERE r.input_log = "
                "l.file AND (r.removed_at IS NOT NULL OR r.id IN (SELECT id FROM bests b WHERE b.board = r.board AND "
                "b.epoch = r.epoch AND (SELECT COUNT(*) FROM bests c WHERE c.board = b.board AND c.epoch = b.epoch "
                "AND c.sv < b.sv) < 10))) ORDER BY kept_at, file")]

    def inputlog_drop(self, file):
        """FILE's row and its runs' reference go (the file itself: the caller's)."""
        with self.mu, self.tx():
            self.db.execute("DELETE FROM input_logs WHERE file = ?", (file,))
            self.db.execute("UPDATE runs SET input_log = NULL WHERE input_log = ?", (file,))

    def inputlog_rows(self, limit=50):
        with self.mu:
            return self.db.execute("SELECT l.*, (SELECT GROUP_CONCAT(id) FROM runs WHERE input_log = l.file) AS runs "
                                   "FROM input_logs l ORDER BY kept_at DESC LIMIT ?", (limit,)).fetchall()

    def inputlog_of(self, run_id):
        with self.mu:
            return self.db.execute("SELECT r.id, r.board, r.epoch, r.run_key, r.heat, r.slot, r.value, r.input_log, "
                                   "l.bytes, l.sha256, l.kept_at, l.ticks FROM runs r LEFT JOIN input_logs l ON "
                                   "l.file = r.input_log WHERE r.id = ?", (int(run_id),)).fetchone()

    def mod_page(self, before=None, limit=50):
        """The moderation log newest first, ids below BEFORE. @return at most LIMIT + 1 rows"""
        with self.mu:
            return self.db.execute("SELECT * FROM mod_log WHERE id < ? ORDER BY id DESC LIMIT ?",
                                   (before if before is not None else 2 ** 62, limit + 1)).fetchall()

    def account_data(self, account_id):
        """Everything the records hold about ACCOUNT_ID (its data export): its runs (removed ones too) and its rows of
        race_riders with their races. @return (runs, [(race_riders row, races row)])"""
        with self.mu:
            runs = self.db.execute("SELECT *, NULL AS rank FROM runs WHERE account_id = ? ORDER BY id",
                                   (account_id,)).fetchall()
            rides = self.db.execute("SELECT * FROM race_riders WHERE account_id = ? ORDER BY run_key, slot",
                                    (account_id,)).fetchall()
            races = {r["run_key"]: r for r in self.db.execute(
                "SELECT * FROM races WHERE run_key IN (SELECT run_key FROM race_riders WHERE account_id = ?)",
                (account_id,))}
        return runs, [(x, races.get(x["run_key"])) for x in rides]

    # ---- moderation (the user, 2026-12-10: separate from an account's deletion; values are never edited) ----------

    def moderate(self, action, actor, reason, run_id=None, account_id=None, board=None):
        """ACTION "remove" or "restore": one run (RUN_ID), or all of ACCOUNT_ID's runs on BOARD (None: every board),
        by ACTOR for REASON (both required); logged in mod_log. @return the runs changed"""
        if action not in ("remove", "restore") or not actor or not reason.strip():
            raise ValueError("remove|restore, an actor and a reason")
        if run_id is not None:
            where, args, target = "id = ?", [int(run_id)], f"run {int(run_id)}"
        elif account_id is not None:
            where, args = "account_id = ?", [int(account_id)]
            target = f"account {int(account_id)}, " + (f"board {board}" if board else "every board")
            if board:
                where, args = where + " AND board = ?", args + [board]
        else:
            raise ValueError("a run id or an account")
        now = time.time()
        with self.mu, self.tx():
            boards = [r[0] for r in self.db.execute(f"SELECT DISTINCT board FROM runs WHERE {where}", args)]
            if action == "remove":
                n = self.db.execute(f"UPDATE runs SET removed_at = ?, removed_by = ?, removed_reason = ? WHERE {where} "
                                    "AND removed_at IS NULL", [now, actor[:64], reason.strip()[:200]] + args).rowcount
            else:
                n = self.db.execute(f"UPDATE runs SET removed_at = NULL, removed_by = NULL, removed_reason = NULL "
                                    f"WHERE {where} AND removed_at IS NOT NULL", args).rowcount
            self.db.execute("INSERT INTO mod_log (at, actor, action, target, reason, runs) VALUES (?, ?, ?, ?, ?, ?)",
                            (now, actor[:64], action, target, reason.strip()[:200], n))
            for b in boards:
                self.db.execute("UPDATE boards SET updated_at = ? WHERE id = ?", (now, b))
        log(f"records: {actor} {action}s {target}: {n} run(s) ({reason.strip()[:80]})")
        return n

    def mod_log(self, limit=50, offset=0):
        with self.mu:
            return [{"id": r["id"], "at": iso(r["at"]), "actor": r["actor"], "action": r["action"],
                     "target": r["target"], "reason": r["reason"], "runs": r["runs"]}
                    for r in self.db.execute("SELECT * FROM mod_log ORDER BY id DESC LIMIT ? OFFSET ?",
                                             (limit, offset))]

    def backup(self, dest):
        """A consistent copy of the file (the sqlite3 backup API) at DEST (0600, atomic)."""
        import sqlite3
        tmp = dest + ".tmp"
        if os.path.exists(tmp):
            os.remove(tmp)
        out = sqlite3.connect(tmp)
        try:
            with self.mu:
                self.db.backup(out)
            out.execute("PRAGMA journal_mode = DELETE")     # (the copy one file: no WAL beside it)
        finally:
            out.close()
        os.chmod(tmp, 0o600)
        os.replace(tmp, dest)
        return dest


def records_open():
    """--records FILE (default: results.db beside --state; none: in memory) and --records-epoch. @return Records"""
    path = ARGS.records if ARGS.records not in (None, "") else (
        os.path.join(os.path.dirname(os.path.abspath(ARGS.state)), "results.db") if ARGS.state else "")
    if path == ":memory:":
        path = ""
    rec = Records(path, ARGS.records_epoch, ARGS.records_epoch_label)
    with rec.mu:
        n = rec.db.execute("SELECT COUNT(*) FROM runs").fetchone()[0]
    log(f"records: {path or 'in memory'}, epoch {ARGS.records_epoch}, {n} runs, {len(BOARDS)} boards")
    return rec


def row_json(r, viewer=None, admin=False):
    """One board row as the API gives it: never an account id (the admin read's aside), the name the account has now;
    round LE: its run's `format` (race | jam | showoff: run_format; a Showoff's run shows the "1v1" tag)."""
    ch = r["character"] if r["character"] is not None else -1
    name, deleted = rider_shown(r["account_id"], r["name_at_time"])
    out = {"rank": r["rank"], "run_id": r["id"], "name": name, "deleted": deleted,     # (round LB2: deleted)
           "character": ch, "character_name": NAMES[ch] if 0 <= ch < len(NAMES) else "", "value": r["value"],
           "at": iso(r["at"]), "build": r["build"] or "", "build_label": build_label(r["build"]) if r["build"] else "",
           "epoch": r["epoch"], "run_key": r["run_key"], "heat": r["heat"],
           "format": run_format(r["board"], r["race_format"] if "race_format" in r.keys() else None),
           "you": viewer is not None and r["account_id"] == viewer}
    if admin:
        out.update({"account_id": r["account_id"], "name_at_time": r["name_at_time"],
                    "removed": None if r["removed_at"] is None else {"at": iso(r["removed_at"]), "by": r["removed_by"],
                                                                      "reason": r["removed_reason"]}})
    return out


def board_meta(board, epoch, counts=None, updated=None):
    b = dict(BOARDS[board])
    b["entries"] = (counts if counts is not None else RECORDS.counts(epoch)).get(board, 0)
    b["updated_at"] = iso((updated if updated is not None else RECORDS.updated()).get(board))
    return b


def records_epoch(text):
    """The records' `epoch=` (both APIs): TEXT, or the current epoch. @return the epoch, or raises 404"""
    epoch = text or RECORDS.epoch
    if not RECORDS.epoch_ok(epoch):
        raise Fail(404, "not_found", "No such epoch.")
    return epoch


def records_paging(arg):
    """A board's paging (LEADERBOARDS.md 9.3; both APIs): `limit` 1-50 (default 25), `page` (1-based; wins) or
    `offset`. ARG(name) gives a query value ("": none). @return (offset, limit), or raises 400"""
    def number(k, default, lo, hi):
        try:
            v = int(arg(k) or default)
        except ValueError:
            v = lo - 1
        if not lo <= v <= hi:
            raise Fail(400, "bad_request", f"{k}: a whole number from {lo} to {hi}.")
        return v
    limit = number("limit", 25, 1, 50)
    return ((number("page", 1, 1, 100000) - 1) * limit if arg("page") else number("offset", 0, 0, 10 ** 7)), limit


def boards_json(epoch=None, top=0):
    """GET /v1/records: every board with its entries in EPOCH (default: the current), and the epochs. Round WLB: TOP
    (`top=`, 1-3; 0 none) gives each board `top`, its first TOP rows as its own page's (`[]` for an empty board; never
    a viewer's: `you` false)."""
    epoch = epoch or RECORDS.epoch
    counts, updated = RECORDS.counts(epoch), RECORDS.updated()
    boards = [board_meta(b, epoch, counts, updated) for b in BOARDS]
    if top:
        tops = RECORDS.tops(epoch, top)
        for b in boards:
            b["top"] = [row_json(r) for r in tops.get(b["id"], [])]
    return {"epoch": epoch, "epochs": RECORDS.epochs(), "boards": boards}


def records_top(text):
    """The boards list's `top=` (both APIs; round WLB): "" none, else 1-3. @return int, or raises 400"""
    if text == "":
        return 0
    if not re.fullmatch(r"[0-3]", text):
        raise Fail(400, "bad_request", "top: a whole number from 0 to 3.")
    return int(text)


def board_json(board, epoch=None, offset=0, limit=25, viewer=None, around=None, admin=False):
    """GET /v1/records/{board}: BOARD's rows OFFSET .. OFFSET + LIMIT in EPOCH (default: the current), the total,
    VIEWER's rows marked `you` (an account id, or None), AROUND (an account id) the rows around that account's (two
    above, two below: `around`; [] when it has no entry), its own row (`viewer_row`, with VIEWER). ADMIN: the removed
    runs too, unranked, each with `removed` (and the account ids)."""
    epoch = epoch or RECORDS.epoch
    rows = RECORDS.board_rows(board, epoch)
    if admin:
        rows = sorted(list(rows) + list(RECORDS.removed_runs(board, epoch)), key=lambda r: (r["sv"], r["at"], r["id"]))
    out = {"board": board_meta(board, epoch), "epoch": epoch, "total": len(rows), "offset": offset, "limit": limit,
           "rows": [row_json(r, viewer, admin) for r in rows[offset:offset + limit]], "around": None,
           "viewer_row": None}
    if around is not None:
        k = next((i for i, r in enumerate(rows) if r["account_id"] == around and r["rank"] is not None), None)
        out["around"] = [] if k is None else [row_json(r, viewer, admin) for r in rows[max(0, k - 2):k + 3]]
    if viewer is not None:
        mine = next((r for r in rows if r["account_id"] == viewer and r["rank"] is not None), None)
        out["viewer_row"] = row_json(mine, viewer, admin) if mine else None
    return out


def bests_json(account_id, epoch=None):
    """GET /v1/me/records (and the website's per-account bests): ACCOUNT_ID's best on each board in EPOCH, its rank
    and the board's entries."""
    epoch = epoch or RECORDS.epoch
    counts = RECORDS.counts(epoch)
    out = []
    for r in RECORDS.account_bests(account_id, epoch):
        row = row_json(dict(r, rank=RECORDS.rank_of(r["board"], epoch, r["sv"])), account_id)
        row.update({"board": r["board"], "board_name": BOARDS[r["board"]]["name"], "kind": BOARDS[r["board"]]["kind"],
                    "entries": counts.get(r["board"], 0), "game": BOARDS[r["board"]]["game"]})   # (round TO: game)
        out.append(row)
    return {"epoch": epoch, "bests": out}


def records_badges(race, eligible):
    """L2: each human's `best`, `rank` and `new_best` on RACE's board and epoch (ELIGIBLE: the accounts with a run
    of this race on it). @return {account id: {best, rank, new_best}}"""
    out = {}
    for aid in eligible:
        after = RECORDS.best_of(race.board, RECORDS.epoch, aid)
        if after is None:
            continue
        before = RECORDS.best_of(race.board, RECORDS.epoch, aid, without_key=race.run_key)
        out[aid] = {"best": after["value"], "rank": RECORDS.rank_of(race.board, RECORDS.epoch, after["sv"]),
                    "new_best": after["run_key"] == race.run_key and (before is None or after["sv"] < before["sv"])}
    return out


def adm_records(w, rest):
    """The admin's `records` command (round LB1; until the website's internal API): the boards, a board as the admin
    reads it (removed runs too; round L4: LOG on a run whose input log is kept), remove / restore (a run, or an
    account's runs on a board or every board), the moderation log, the consistent copy for the backup; round L4: the
    kept input logs (inputlogs [N]) and one run's (inputlog RUN_ID)."""
    if RECORDS is None:
        return "records: off"
    sub = w[0] if w else "help"
    try:
        if sub == "boards":
            d = boards_json(w[1] if len(w) > 1 else None)
            return f"records: epoch {d['epoch']}\n" + "\n".join(f"  {b['id']}: {b['entries']} entries ({b['name']})"
                                                                 for b in d["boards"] if b["entries"])
        if sub == "board" and len(w) >= 2 and w[1] in BOARDS:
            d = board_json(w[1], w[2] if len(w) > 2 else None, 0, 50, admin=True)
            with RECORDS.mu:                    # round L4: the runs whose input log is kept
                logged = {x[0] for x in RECORDS.db.execute("SELECT id FROM runs WHERE board = ? AND input_log IS NOT "
                                                           "NULL", (w[1],))}
            return f"records: {w[1]}, epoch {d['epoch']}, {d['total']} rows\n" + "\n".join(
                f"  {r['rank'] or '-'}. run {r['run_id']} {r['name']} (account {r['account_id']}) {r['value']}"
                f" {r['run_key']} heat {r['heat']}" + ("  1v1" if r["format"] == "showoff" else "")
                + ("  LOG" if r["run_id"] in logged else "")
                + (f"  REMOVED {r['removed']['at']} by {r['removed']['by']}: {r['removed']['reason']}"
                   if r["removed"] else "") for r in d["rows"])
        if sub == "inputlogs":                  # round L4: the kept input logs, newest first
            n, total = RECORDS.inputlog_total()
            return (f"records inputlogs: {n} kept, {total:,} bytes (the cap {ARGS.input_logs_cap:g} MB) in "
                    f"{inputlogs_dir() or '(none: no --state or --input-logs)'}\n" + "\n".join(
                        f"  {iso(r['kept_at'])} {r['file']} {r['bytes']:,} bytes, {r['ticks']} ticks, {r['heats']} "
                        f"heat(s), epoch {r['epoch']}, build {r['build']}; runs {r['runs'] or '-'}"
                        for r in RECORDS.inputlog_rows(int(w[1]) if len(w) > 1 else 20)))
        if sub == "inputlog" and len(w) == 2 and w[1].isdigit():
            r = RECORDS.inputlog_of(int(w[1]))
            if r is None:
                return f"records inputlog: no run {w[1]}"
            if not r["input_log"]:
                return (f"records inputlog: run {r['id']} ({r['board']}, {r['run_key']} heat {r['heat']}) has no kept "
                        "input log")
            where = os.path.join(inputlogs_dir() or "", r["input_log"])
            return (f"records inputlog: run {r['id']} ({r['board']}, epoch {r['epoch']}, {r['run_key']} heat "
                    f"{r['heat']}, slot {r['slot']}, value {r['value']}): {where}, {r['bytes'] or 0:,} bytes, "
                    f"{r['ticks']} ticks, sha256 {r['sha256']}, kept {iso(r['kept_at'])}; its check: ssx3-ops "
                    f"inputlog-check {r['id']} (tools/online/inputlog_check.py)")
        if sub in ("remove", "restore") and len(w) >= 3:
            return f"records {sub}: {RECORDS.moderate(sub, 'ops', ' '.join(w[2:]), run_id=int(w[1]))} run(s)"
        if sub in ("remove-account", "restore-account") and len(w) >= 4:
            acc, why = find_one(w[1])
            aid = acc.id if acc is not None else int(w[1]) if w[1].isdigit() else None    # (a deleted account: its id)
            if aid is None:
                return f"records {sub}: {why}"
            if w[2] != "all" and w[2] not in BOARDS:
                return f"records {sub}: no board {w[2]!r}"
            n = RECORDS.moderate(sub.split("-")[0], "ops", " ".join(w[3:]), account_id=aid,
                                 board=None if w[2] == "all" else w[2])
            return f"records {sub}: {n} run(s) of account {aid}"
        if sub == "log":
            return "records log:\n" + "\n".join(f"  {m['at']} {m['actor']} {m['action']} {m['target']}: {m['runs']} "
                                                f"run(s); {m['reason']}" for m in RECORDS.mod_log(int(w[1]) if
                                                                                                 len(w) > 1 else 20))
        if sub == "backup":
            if RECORDS.path == ":memory:":
                return "records backup: in memory (no file)"
            dest = os.path.join(os.path.dirname(RECORDS.path), "results.backup.db")
            return f"records backup: {RECORDS.backup(dest)}"
    except ValueError as e:
        return f"records {sub}: {e}"
    return ("records boards [EPOCH] | board BOARD [EPOCH] | remove RUN_ID REASON | restore RUN_ID REASON | "
            "remove-account WHO BOARD|all REASON | restore-account WHO BOARD|all REASON | log [N] | backup | "
            "inputlogs [N] | inputlog RUN_ID")


ADMIN_COMMANDS["records"] = adm_records


def adm_packs(w, rest):
    """Round TO: `packs`: the Track Packs catalogue (the pack set, its tracks and modes); `packs reload`: --packs read
    again (a lobby's stored pick no longer listed is refused at its next change or start)."""
    if w[:1] == ["reload"]:
        packs_load(ARGS.packs)
        log(f"admin: packs reload: {len(PACKS['tracks'])} tracks")
    lines = [f"packs: {PACKS['dir'] or 'none'} ({len(PACKS['tracks'])} tracks"
             + (f"; {'; '.join(PACKS['notes'])}" if PACKS["notes"] else "") + ")"]
    lines += [f"  {PACK_NAMES[r['game']]}: {r['engine']} {r['title']!r}: {', '.join(r['modes'])}; {r['hash'][:12]}"
              for r in PACKS["tracks"]]
    return "\n".join(lines)


ADMIN_COMMANDS["packs"] = adm_packs


def records_dump(board=None):
    """--records-dump [BOARD]: the records file's boards (entries) and each board's top 10 (or BOARD's 50), offline."""
    d = boards_json()
    print(f"records: {RECORDS.path}, epoch {d['epoch']} (epochs: "
          f"{', '.join(e['id'] + ('*' if e['current'] else '') for e in d['epochs'])})")
    for b in d["boards"]:
        if (board and b["id"] != board) or (not board and not b["entries"]):
            continue
        rows = board_json(b["id"], None, 0, 50 if board else 10)["rows"]
        print(f"{b['id']} ({b['name']}): {b['entries']} entries")
        for r in rows:
            v = (f"{r['value'] // 60000}:{r['value'] // 1000 % 60:02d}.{r['value'] // 10 % 100:02d}"
                 if b["kind"] == "time_ms" else f"{r['value']:,} pts")
            print(f"  {r['rank']:>3}. {r['name']:<12} {r['character_name']:<8} {v:>12}  {r['at']}  {r['run_key']} "
                  f"heat {r['heat']}" + ("  1v1" if r["format"] == "showoff" else ""))
    return 0


# ---- round R1 (docs/online/RANKED.md v2 sections 5-7): rider levels, XP and rider profiles ------------------------
# XP comes only from the race server's results of online matches (records' tables), never from a client. The rules are
# XP_TABLE (rules version XP_RULES); one function computes a race's XP (xp_race) for the live award at a race's end
# (Race.record_results -> xp_award), the one-off backfill at the first start on a schema-2 file, and --xp-rebuild. The
# minutes come from the race server's per-slot riding line (pc/net netgame.cpp RideLine, round R1: the player's, the
# bot's and idle ms per heat); before it (races recorded before 0.9.0) from 7.1's one definition: the race's length
# less 30 s of loading for a rider not on AUTO at the end. Levels are the sum of an account's non-voided XP events
# (the table `levels` a cache); unlocks (titles, frames, banners) are derived from the level and the records. The
# profile (profile_json) is the API's /v1/riders/{name}/profile, /v1/me/profile and the internal mirror; every rider
# reads as hidden to everyone but themselves until the website's prefs are imported (--import-profile-prefs: S.prefs_
# imported_at), then by the rider's own "Hide my stats" (any hide wins at the import).

XP_RULES = 1                            # the XP table's version (xp_events.rules): a new table applies forward only
XP_TABLE = {                            # RANKED.md 5.1 (v2): a match's lines in proportion to its minutes
    "per_min": 20,                      # each minute the player rode (not the bot, not idle), heat by heat
    "finish_share": 0.30,               # a finished heat (not DNF, not AUTO): + this share of its riding XP
    "beat_share": 0.15,                 # each human finished ahead of in a heat: + this share of its riding XP
    "win_share": 0.25,                  # first among 2+ humans in a heat (ahead of every other human)
    "match": 50,                        # a finished match (any event but Free Ride)
    "freeride_per_min": 10,             # Free Ride with another human, per minute ...
    "freeride_cap_min": 30,             # ... up to 30 minutes a day
    "day_first": 100,                   # the day's first finished match with another human
    "day_win": 150,                     # the day's first win among 2+ humans
    "discovery": 100,                   # an account's first finished run on a board, once per board for ever
    "rank_up": 50,                      # a run that lifts the rider's place on a board: at most once per board a day
    "humans_step": 0.10,                # x (1 + 0.1 per other human) on the five match lines
    "solo": 0.5,                        # no other human: riding, finishing and the match at half; no beat / win / day
    "ranked": 1.25,                     # a ranked match (R2): the five match lines x1.25
}
XP_DAY_OFFSET = 10 * 3600               # the day turns at 10:00 UTC (RANKED.md 5.1; the review's nit 9)
XP_LOADING_S = 30                       # 7.1's one definition of minutes: the race's length less 30 s of loading
XP_TEST_RACE = "a test race"            # races.board_why's start for a test race (--test-force-event): no XP
RANKED_GATE = 5                         # the ranked unlock's level in the alpha season (Q-R2b; 10 from the public)
RANKED_PARAMS = {"model": "bt", "mu0": 25.0, "sigma0": 25.0 / 3, "beta": 25.0 / 6, "kappa": 0.0001, "tau": 0.2,
                 "tau_idle": 1.0, "rp_per_mu": 40.0, "mu_at_0": 6.25, "lam": 0.75, "alpha": 0.15, "w0": 14, "w1": 2,
                 "placement": 5, "champion_rp": 1500, "gate_opponents": 8, "gate_matches": 20,
                 "ranked_level": RANKED_GATE,   # a season's parameters (RANKED.md 3.2-3.5; seasons.params; R2 rates)
                 "min_gain": 3, "max_step": 60, "place_k": 0.5, "place_cap": 1200,     # round R2: the points' clamps,
                 "placement_reset": 3, "reset_keep": 0.75, "reset_sigma": 4.0}         # placement, the soft reset
RIDE_RE = re.compile(r"\[net\] server: heat (\d+) riding \(slot: ride ms, bot ms, idle ms, the bot at the end\) to "
                     r"race tick (\d+), [^:\n]*: (.*)")
RIDE_ROW_RE = re.compile(r"(\d+): (\d+), (\d+), (\d+), ([01])")
LEVEL_TITLES = ((1, "fresh-tracks", "Fresh Tracks"), (5, "rookie", "Rookie"), (10, "regular", "Regular"),
                (20, "shredder", "Shredder"), (30, "local", "Local"), (40, "ripper", "Ripper"),
                (50, "big-mountain", "Big Mountain"), (75, "legend", "Legend"), (100, "summit", "Summit"))
PLAY_TITLES = {"century": "Century", "thousand-club": "Thousand Club", "podium-regular": "Podium Regular",
               "freerider": "Freerider", "mountain-guide": "Mountain Guide", "collector": "Collector",
               "peak-to-peak": "Peak to Peak", "record-holder": "Record Holder", "showoff": "Showoff",
               "jam-session": "Jam Session", "heat-seeker": "Heat Seeker", "alpha-tester": "Alpha Tester"}
FRAMES = ((10, "powder", "Powder"), (20, "ice", "Ice"), (30, "glacier", "Glacier"), (40, "aurora", "Aurora"),
          (50, "summit", "Summit"), (60, "storm", "Storm"), (70, "avalanche", "Avalanche"), (80, "cornice", "Cornice"),
          (90, "couloir", "Couloir"), (100, "peak", "Peak"))
FRAME_PLAIN = "plain"                   # levels 1-9 (everyone's)
BANNER_LEVELS = (15, 25, 35, 45)        # banners 0-5 (the hub's six slot colours) everyone's; 6, 7 ... at these
TITLE_NAMES = dict([(t[1], t[2]) for t in LEVEL_TITLES] + list(PLAY_TITLES.items()))
FRAME_NAMES = dict([(FRAME_PLAIN, "Plain")] + [(f[1], f[2]) for f in FRAMES])
PREFS_DEFAULT = {"hidden": False, "title": None, "frame": None, "banner": 0, "featured_run": None}


def ride_lines(text):
    """The race server's riding lines in its log TEXT (pc/net/netgame.cpp RideLine, round R1; one per heat): {heat:
    {slot: (ride ms, bot ms, idle ms, 1 when the bot drove the slot's last tick counted)}}; {} before 0.9.0."""
    out = {}
    for h, _, rest in RIDE_RE.findall(text):
        out[int(h)] = {int(sl): (int(r), int(b), int(i), int(a)) for sl, r, b, i, a in RIDE_ROW_RE.findall(rest)}
    return out


def level_req(level):
    """XP from LEVEL to LEVEL + 1 (RANKED.md 5.3): 400 + 100 (LEVEL - 1), at most 2,500 (level 22 on)."""
    return min(400 + 100 * (level - 1), 2500)


def level_of(xp):
    """XP's level: (level, XP into it, XP the level needs). No cap on levels."""
    lv, need = 1, level_req(1)
    xp = max(0, int(xp))
    while xp >= need:
        xp -= need
        lv += 1
        need = level_req(lv)
    return lv, xp, need


def xp_day(t):
    """The XP day of Unix time T: days turn at 10:00 UTC."""
    return int((float(t) - XP_DAY_OFFSET) // 86400)


def xp_round(v):
    return int(v + 0.5) if v > 0 else 0


def race_minutes(race, rider):
    """7.1's one definition of a rider's minutes in RACE before 0.9.0's riding line: the race's length less 30 s of
    loading for a rider not on AUTO at the end; nothing for one on AUTO."""
    if rider["auto"] or not race["started_at"] or not race["ended_at"]:
        return 0.0
    return max(0.0, race["ended_at"] - race["started_at"] - XP_LOADING_S) / 60.0


class XpCtx:
    """One account's bonuses used so far, as XP's walk over the races reaches a race (the day's firsts, Free Ride's
    daily minutes, the boards discovered, the boards ranked up on each day)."""

    def __init__(self):
        self.boards, self.day_first, self.day_win, self.rank_up, self.fr_used = set(), set(), set(), set(), {}


def xp_race(race, riders, heats, ctxs, rankups=None):
    """One race's XP (RANKED.md 5.1, 5.2; rules XP_RULES): RACE (a races row), RIDERS (its race_riders rows), HEATS
    (its race_heats rows), CTXS ({account id: XpCtx}, updated), RANKUPS ({account id: True} where the race's run
    lifted the rider's place on its board: live races only; None: no rank-up XP, as in the backfill). Nothing for a
    race that did not finish or end, a test race, a rider who left (left_match: AUTO at the end; before 0.9.0, AUTO at
    the finish). @return [{account_id, heat, reason, xp}] (xp > 0)"""
    if race["outcome"] not in ("finished", "ended") or (race["board_why"] or "").startswith(XP_TEST_RACE):
        return []
    t = XP_TABLE
    # round R5C: a ranked match's no-show (never connected by the go: the bot rode its slot from tick 0) was never in
    # the match: not a human for the others' lines (the humans' multiplier, beat, win, the day's win), as the rating
    # leaves it out (ranked_order); the bot riding its slot finished ahead of the 3 others in the loopback's check
    absent = {r["slot"] for r in riders if r["account_id"] is not None and "no_show" in r.keys() and r["no_show"]}
    humans = [r for r in riders if r["account_id"] is not None]
    n = max(int(race["humans"] or 0) - len(absent), len(humans) - len(absent))
    others = n - 1
    mult = (1.0 + t["humans_step"] * others if others else t["solo"]) * (t["ranked"] if race["ranked"] else 1.0)
    ended = race["outcome"] == "ended"          # the host's end: the minutes count, no finish lines (5.2)
    day = xp_day(race["ended_at"] or race["started_at"] or 0)
    human_slots = ({r["slot"] for r in humans} | set(range(int(race["humans"] or 0)))) - absent
    by_slot = {}
    for h in heats:
        by_slot.setdefault(h["slot"], []).append(h)
    out = []
    for r in humans:
        aid = r["account_id"]
        ctx = ctxs.setdefault(aid, XpCtx())
        left = r["left_match"] if r["left_match"] is not None else r["auto"]
        if left:
            continue
        ev = []

        def add(reason, xp, heat=None):
            v = xp_round(xp)
            if v > 0:
                ev.append({"account_id": aid, "heat": heat, "reason": reason, "xp": v})
        if race["event"] == "freeride":
            if others > 0:
                m = r["ride_ms"] / 60000.0 if r["ride_ms"] is not None else race_minutes(race, r)
                used = ctx.fr_used.get(day, 0.0)
                add("freeride", t["freeride_per_min"] * min(m, max(0.0, t["freeride_cap_min"] - used)))
                ctx.fr_used[day] = used + m
            out += ev
            continue
        mine = sorted(by_slot.get(r["slot"], []), key=lambda h: h["heat"])
        if not mine:                            # (no heat rows: the race's own row as its one heat)
            mine = [{"heat": 1, "slot": r["slot"], "place": r["place"], "dnf": int(not r["finished"]),
                     "auto": 1 if r["auto"] else 0, "ride_ms": r["ride_ms"]}]
        total_m = r["ride_ms"] / 60000.0 if r["ride_ms"] is not None else race_minutes(race, r)
        lined = [h for h in mine if "ride_ms" in h.keys() and h["ride_ms"] is not None]
        any_fin = False
        for h in mine:
            hm = h["ride_ms"] / 60000.0 if h in lined else total_m / len(mine) if not lined else 0.0
            ride = t["per_min"] * hm
            fin = not h["dnf"] and h["auto"] == 0
            any_fin = any_fin or fin
            add("ride", ride * mult, h["heat"])
            if fin and not ended:
                add("finish", ride * t["finish_share"] * mult, h["heat"])
                if others:
                    rivals = [x for x in heats if x["heat"] == h["heat"] and x["slot"] in human_slots
                              and x["slot"] != r["slot"]]
                    beaten = sum(1 for x in rivals if x["place"] is not None and h["place"] is not None
                                 and x["place"] > h["place"])
                    add("beat", ride * t["beat_share"] * beaten * mult, h["heat"])
                    if rivals and beaten == len(rivals):
                        add("win", ride * t["win_share"] * mult, h["heat"])
        done = not ended and race["outcome"] == "finished" and bool(r["finished"]) and not r["auto"]
        if done:
            add("match", t["match"] * mult)
        if done and others:
            rivals = [x for x in riders if x["account_id"] is not None and x["slot"] != r["slot"]
                      and x["slot"] not in absent]
            won = all(x["place"] is not None and r["place"] is not None and x["place"] > r["place"] for x in rivals)
            if day not in ctx.day_first:
                ctx.day_first.add(day)
                add("day_first", t["day_first"])
            if won and day not in ctx.day_win:
                ctx.day_win.add(day)
                add("day_win", t["day_win"])
        board = race["board"]
        if board and any_fin and board not in ctx.boards:
            ctx.boards.add(board)
            add("discovery", t["discovery"])
        if board and rankups and rankups.get(aid) and (board, day) not in ctx.rank_up:
            ctx.rank_up.add((board, day))
            add("rank_up", t["rank_up"])
        out += ev
    return out


def xp_rank_ups(db, race, aids):
    """Live races (and --xp-rebuild's): which of AIDS' runs of RACE lifted their place on its board (RANKED.md 5.1):
    the rider had a best there before this race, and their place now (with this race's runs, every rider's) is better
    than it was (the board as it stood: runs before this race's end, not removed then). @return {account id: True}"""
    board, end, key = race["board"], race["ended_at"] or 0, race["run_key"]
    if not board:
        return {}
    epoch = race["epoch"]
    out = {}
    present = "(removed_at IS NULL OR removed_at > ?)"
    for aid in aids:
        prev = db.execute(f"SELECT MIN(sv) FROM runs WHERE board = ? AND epoch = ? AND account_id = ? AND run_key != ? "
                          f"AND at <= ? AND {present}", (board, epoch, aid, key, end, end)).fetchone()[0]
        now = db.execute(f"SELECT MIN(sv) FROM runs WHERE board = ? AND epoch = ? AND account_id = ? AND at <= ? AND "
                         f"{present}", (board, epoch, aid, end, end)).fetchone()[0]
        if prev is None or now is None or now >= prev:
            continue
        before = 1 + db.execute(f"SELECT COUNT(DISTINCT account_id) FROM runs WHERE board = ? AND epoch = ? AND "
                                f"account_id != ? AND run_key != ? AND at <= ? AND sv < ? AND {present}",
                                (board, epoch, aid, key, end, prev, end)).fetchone()[0]
        after = 1 + db.execute(f"SELECT COUNT(DISTINCT account_id) FROM runs WHERE board = ? AND epoch = ? AND "
                               f"account_id != ? AND at <= ? AND sv < ? AND {present}",
                               (board, epoch, aid, end, now, end)).fetchone()[0]
        if after < before:
            out[aid] = True
    return out


def xp_voids(db):
    """The voids in force (RANKED.md 7.1; written by R2's moderation): ({run_key} of whole matches, {(run_key,
    account id)} of one rider's XP)."""
    whole, one = set(), set()
    for v in db.execute("SELECT run_key, account_id, kind FROM voids WHERE undone_at IS NULL"):
        if v["kind"] == "match" and not v["account_id"]:
            whole.add(v["run_key"])
        elif v["kind"] in ("match", "xp"):
            one.add((v["run_key"], v["account_id"]))
    return whole, one


def xp_walk(db, until=None, live_from=None):
    """XP over every recorded race in started_at order (then run_key), from fresh bonuses (the backfill, and
    --xp-rebuild): the races started before UNTIL (None: all); rank-up XP only for races that ended at or after
    LIVE_FROM (the schema-3 migration's time: the live award's; None: none, the backfill's rule). Voided matches and
    riders are left out, and deleted accounts (their race rows stay, "Deleted rider": RANKED.md 7.4) get nothing.
    @return [{account_id, run_key, heat, reason, xp, at, source}]"""
    whole, one = xp_voids(db)
    keep = xp_accounts()
    ctxs, out = {}, []
    races = db.execute("SELECT * FROM races WHERE outcome IN ('finished', 'ended') " +
                       ("AND started_at < ? " if until is not None else "") + "ORDER BY started_at, run_key",
                       (until,) if until is not None else ()).fetchall()
    for race in races:
        if race["run_key"] in whole:
            continue
        riders = [r for r in db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (race["run_key"],))
                  if (race["run_key"], r["account_id"]) not in one]
        heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot",
                           (race["run_key"],)).fetchall()
        live = live_from is not None and (race["ended_at"] or 0) >= live_from
        ups = xp_rank_ups(db, race, [r["account_id"] for r in riders if r["account_id"] is not None]) if live else None
        for e in xp_race(race, riders, heats, ctxs, ups):
            if keep is None or e["account_id"] in keep:
                out.append(dict(e, run_key=race["run_key"], at=race["ended_at"] or race["started_at"],
                                source="live" if live else "backfill"))
    return out


def xp_accounts():
    """The accounts XP may go to: the hub's (S.accounts; a deleted account is gone from it), or None (no state loaded:
    every account in the records)."""
    return set(S.accounts) if S is not None and S.accounts else None


def xp_ctx_load(db, aid, skip):
    """The live award's XpCtx for AID: the bonuses its stored, non-voided XP events used (xp_walk's state at the
    newest race), and the Free Ride minutes of the races before SKIP (the race being paid)."""
    c = XpCtx()
    for e in db.execute("SELECT e.reason, e.xp, e.at, r.board FROM xp_events e LEFT JOIN races r USING (run_key) "
                        "WHERE e.account_id = ? AND e.voided = 0 AND e.reason IN ('discovery', 'day_first', "
                        "'day_win', 'rank_up', 'freeride')", (aid,)):
        d = xp_day(e["at"])
        if e["reason"] == "discovery" and e["board"]:
            c.boards.add(e["board"])
        elif e["reason"] == "day_first":
            c.day_first.add(d)
        elif e["reason"] == "day_win":
            c.day_win.add(d)
        elif e["reason"] == "rank_up" and e["board"]:
            c.rank_up.add((e["board"], d))
    # Free Ride's daily minutes: every Free Ride with others the rider rode that day (paid or not), as the walk counts
    for r in db.execute("SELECT r.*, rr.ride_ms, rr.auto, rr.left_match FROM race_riders rr JOIN races r USING "
                        "(run_key) WHERE rr.account_id = ? AND r.event = 'freeride' AND r.outcome IN ('finished', "
                        "'ended') AND r.humans > 1 AND r.run_key != ? AND COALESCE(r.board_why, '') NOT LIKE ?",
                        (aid, skip, XP_TEST_RACE + "%")):
        if (r["left_match"] if r["left_match"] is not None else r["auto"]):
            continue
        d = xp_day(r["ended_at"] or r["started_at"] or 0)
        m = r["ride_ms"] / 60000.0 if r["ride_ms"] is not None else race_minutes(r, r)
        c.fr_used[d] = c.fr_used.get(d, 0.0) + m
    return c


# ---- levels and unlocks (RANKED.md 5.3, 5.5) ----

def xp_total(db, aid):
    return db.execute("SELECT COALESCE(SUM(xp), 0) FROM xp_events WHERE account_id = ? AND voided = 0",
                      (aid,)).fetchone()[0]


def play_stats(db, aid):
    """What the play titles read for AID (RANKED.md 5.5), from the records (non-test races that finished or ended;
    voided matches left out): finished matches, podiums, Free Ride minutes with others, the boards with a finished run,
    Showoff wins, Jams, 3-heat matches with every heat won, raced in the alpha."""
    whole, one = xp_voids(db)
    rows = db.execute("SELECT r.*, rr.slot, rr.place AS rplace, rr.finished AS rfin, rr.auto AS rauto, rr.ride_ms AS "
                      "rride, rr.left_match AS rleft FROM race_riders rr JOIN races r USING (run_key) WHERE "
                      "rr.account_id = ? AND r.outcome IN ('finished', 'ended') AND COALESCE(r.board_why, '') NOT "
                      "LIKE ?", (aid, XP_TEST_RACE + "%")).fetchall()
    st = {"finished": 0, "podiums": 0, "fr_minutes": 0.0, "boards": set(), "showoff_wins": 0, "jams": 0,
          "heat_seeker": False, "alpha": False}
    for r in rows:
        k = r["run_key"]
        if k in whole or (k, aid) in one:
            continue
        st["alpha"] = st["alpha"] or r["epoch"] == "alpha" or r["season"] == "alpha"
        left = r["rleft"] if r["rleft"] is not None else r["rauto"]
        if r["event"] == "freeride":
            if (r["humans"] or 0) > 1 and not left:
                st["fr_minutes"] += r["rride"] / 60000.0 if r["rride"] is not None else race_minutes(
                    r, {"auto": r["rauto"]})
            continue
        if r["format"] == "jam" and not left:
            st["jams"] += 1
        done = r["outcome"] == "finished" and r["rfin"] and not r["rauto"]
        if done:
            st["finished"] += 1
            st["podiums"] += r["rplace"] is not None and r["rplace"] <= 3
        heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (k,)).fetchall()
        mine = [h for h in heats if h["slot"] == r["slot"]]
        if r["board"] and (any(not h["dnf"] and h["auto"] == 0 for h in mine) or (not mine and done)):
            st["boards"].add(r["board"])
        humans = {x["slot"] for x in db.execute("SELECT slot FROM race_riders WHERE run_key = ? AND account_id IS NOT "
                                                "NULL", (k,))}
        if done and r["format"] == "showoff":
            other = db.execute("SELECT place FROM race_riders WHERE run_key = ? AND account_id IS NOT NULL AND slot "
                               "!= ?", (k, r["slot"])).fetchall()
            st["showoff_wins"] += bool(other) and all(o[0] is not None and r["rplace"] is not None
                                                      and o[0] > r["rplace"] for o in other)
        if len(mine) == 3 and len(humans) >= 2 and not left:
            st["heat_seeker"] = st["heat_seeker"] or all(
                not h["dnf"] and h["auto"] == 0 and all(x["place"] > h["place"] for x in heats
                                                         if x["heat"] == h["heat"] and x["slot"] in humans
                                                         and x["slot"] != h["slot"]) for h in mine)
    return st


def record_holder(db, aid):
    """AID holds a #1 now on a board with 5 or more riders on it (any epoch; RANKED.md 5.5, v2)."""
    for b in db.execute("SELECT board, epoch, sv FROM bests WHERE account_id = ?", (aid,)).fetchall():
        n, better = db.execute("SELECT COUNT(*), SUM(sv < ?) FROM bests WHERE board = ? AND epoch = ?",
                               (b["sv"], b["board"], b["epoch"])).fetchone()
        if n >= 5 and not better:
            return True
    return False


def unlocks_derive(db, aid, level, tracks=None, owned=(), live=True):
    """AID's unlocks now (RANKED.md 5.5): {(kind, id)}: the level's titles, frames and banners, and the play titles
    (play_stats). TRACKS: the client's pack tracks ({engine: hash prefix}; None unknown: Collector stays as OWNED has
    it). LIVE: a race's award (Record Holder and Alpha Tester stay once earned); else a derivation again after a void,
    a removal or a rebuild (Record Holder only while a #1 holds it; Alpha Tester stays)."""
    out = {("title", tid) for lv, tid, _ in LEVEL_TITLES if level >= lv}
    out |= {("frame", fid) for lv, fid, _ in FRAMES if level >= lv}
    out |= {("banner", str(k)) for k in range(6)} | {("banner", str(6 + i)) for i, lv in enumerate(BANNER_LEVELS)
                                                      if level >= lv}
    st = play_stats(db, aid)
    for tid, ok in (("century", st["finished"] >= 100), ("thousand-club", st["finished"] >= 1000),
                    ("podium-regular", st["podiums"] >= 50), ("freerider", st["fr_minutes"] >= 600),
                    ("peak-to-peak", "peakrace-ebc3" in st["boards"]), ("showoff", st["showoff_wins"] >= 25),
                    ("jam-session", st["jams"] >= 50), ("heat-seeker", st["heat_seeker"]),
                    ("alpha-tester", st["alpha"] or ("title", "alpha-tester") in owned)):
        if ok:
            out.add(("title", tid))
    ssx3 = {b for b, v in BOARDS.items() if v.get("game") == "ssx3"}
    if ssx3 and ssx3 <= st["boards"]:
        out.add(("title", "mountain-guide"))
    if tracks is None:
        if ("title", "collector") in owned:
            out.add(("title", "collector"))
    else:
        have = {pack_board_id(TYPE_EVENTS["pack"][m], r) for r in PACKS["tracks"] for m in ("race", "jam")
                if m in r["modes"] and tracks.get(r["engine"]) and r["hash"][:PACK_HASH_SHOWN]
                == tracks[r["engine"]][:PACK_HASH_SHOWN]}       # (pack_need's rule: the client has this conversion)
        if have and have <= st["boards"]:
            out.add(("title", "collector"))
    if record_holder(db, aid) or (live and ("title", "record-holder") in owned):
        out.add(("title", "record-holder"))
    return out


def unlocks_write(db, aid, want, at):
    """AID's unlocks table to WANT (in the caller's transaction): new ones in at AT, ones no longer earned out.
    @return the new ones [(kind, id)] in a toast's order (titles, then frames, then banners)"""
    have = {(r[0], r[1]) for r in db.execute("SELECT kind, id FROM unlocks WHERE account_id = ?", (aid,))}
    new = sorted(want - have, key=lambda u: (("title", "frame", "banner").index(u[0]), u[1]))
    for k, i in new:
        db.execute("INSERT INTO unlocks VALUES (?, ?, ?, ?)", (aid, k, i, at))
    for k, i in have - want:
        db.execute("DELETE FROM unlocks WHERE account_id = ? AND kind = ? AND id = ?", (aid, k, i))
    return new


def level_write(db, aid, at, tracks=None, live=True):
    """AID's level (the cache `levels`) and unlocks from its XP events, in the caller's transaction.
    @return (xp, level before, level now, new unlocks)"""
    xp = xp_total(db, aid)
    row = db.execute("SELECT level FROM levels WHERE account_id = ?", (aid,)).fetchone()
    before = row[0] if row else 1
    lv = level_of(xp)[0]
    db.execute("INSERT INTO levels VALUES (?, ?, ?, ?) ON CONFLICT (account_id) DO UPDATE SET xp = excluded.xp, "
               "level = excluded.level, updated_at = excluded.updated_at", (aid, xp, lv, at))
    owned = {(r[0], r[1]) for r in db.execute("SELECT kind, id FROM unlocks WHERE account_id = ?", (aid,))}
    new = unlocks_write(db, aid, unlocks_derive(db, aid, lv, tracks, owned, live), at)
    return xp, before, lv, new


def unlock_json(u):
    kind, uid = u
    name = TITLE_NAMES.get(uid, uid) if kind == "title" else FRAME_NAMES.get(uid, uid) if kind == "frame" \
        else f"Banner {uid}"
    return {"kind": kind, "id": uid, "name": name}


def xp_insert(db, events, rules=XP_RULES):
    for e in events:
        db.execute("INSERT INTO xp_events (account_id, run_key, heat, reason, xp, rules, source, at) VALUES "
                   "(?, ?, ?, ?, ?, ?, ?, ?)", (e["account_id"], e["run_key"], e["heat"], e["reason"], e["xp"],
                                                rules, e["source"], e["at"]))


def xp_award(rec, run_key, tracks=None):
    """The live award at a race's end (RANKED.md 7.1's writes; Race.record_results, in the records' lock, before
    race.results): RUN_KEY's XP for its humans (xp_race with each one's stored bonuses and the board's rank-ups),
    their levels and unlocks. Once per race (a race whose live events exist is not paid again). TRACKS: {account
    id: the client's pack tracks} (Collector). @return {account id: {gained, lines, level, level_up, into_level,
    level_xp, xp, unlocked}}"""
    db, out = rec.db, {}
    with rec.mu, rec.tx():
        race = db.execute("SELECT * FROM races WHERE run_key = ?", (run_key,)).fetchone()
        if race is None:
            return out
        whole, one = xp_voids(db)
        riders = [r for r in db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (run_key,))
                  if (run_key, r["account_id"]) not in one]
        aids = [r["account_id"] for r in riders if r["account_id"] is not None]
        if not aids:
            return out
        paid = db.execute("SELECT 1 FROM xp_events WHERE run_key = ? LIMIT 1", (run_key,)).fetchone()
        evs = []
        if race["run_key"] not in whole and not paid:
            heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (run_key,)).fetchall()
            ctxs = {aid: xp_ctx_load(db, aid, run_key) for aid in aids}
            evs = [dict(e, run_key=run_key, at=race["ended_at"] or time.time(), source="live")
                   for e in xp_race(race, riders, heats, ctxs, xp_rank_ups(db, race, aids))]
            xp_insert(db, evs)
        now = time.time()
        for aid in aids:
            mine = [e for e in evs if e["account_id"] == aid]
            lines = {}
            for e in mine:
                lines[e["reason"]] = lines.get(e["reason"], 0) + e["xp"]
            xp, before, lv, new = level_write(db, aid, now, (tracks or {}).get(aid))
            _, into, need = level_of(xp)
            out[aid] = {"gained": sum(e["xp"] for e in mine), "lines": [{"why": k, "xp": v} for k, v in lines.items()],
                        "level": lv, "level_up": lv > before, "into_level": into, "level_xp": need, "xp": xp,
                        "unlocked": [unlock_json(u) for u in new]}
    return out


# ---- the backfill and --xp-rebuild (RANKED.md 7.2) ----

def xp_backfill(rec):
    """The one-off backfill (RANKED.md 7.2): at the first start of a schema-3 hub on a file with races and no XP yet,
    every recorded race's XP by the table (rules XP_RULES, source backfill; no rank-up XP), then levels and unlocks.
    Idempotent: skipped once meta's xp_backfill is set or backfill events exist. Logs the counts per account (ids)."""
    db = rec.db
    with rec.mu, rec.tx():
        if db.execute("SELECT 1 FROM meta WHERE key = 'xp_backfill'").fetchone() or db.execute(
                "SELECT 1 FROM xp_events WHERE source = 'backfill' LIMIT 1").fetchone():
            return None
        now = time.time()
        evs = xp_walk(db)
        xp_insert(db, evs)
        keep = xp_accounts()
        aids = sorted(r[0] for r in db.execute("SELECT DISTINCT account_id FROM race_riders WHERE account_id IS NOT "
                                               "NULL") if keep is None or r[0] in keep)
        summary = {}
        for aid in aids:
            xp, _, lv, _ = level_write(db, aid, now, live=False)
            summary[aid] = (sum(1 for e in evs if e["account_id"] == aid), xp, lv)
        db.execute("INSERT OR REPLACE INTO meta VALUES ('xp_backfill', ?)", (json.dumps(
            {"at": now, "events": len(evs), "races": db.execute("SELECT COUNT(*) FROM races").fetchone()[0]}),))
    for aid, (n, xp, lv) in summary.items():
        log(f"records: XP backfill: account {aid}: {n} events, {xp} XP, level {lv}")
    log(f"records: XP backfill: {len(evs)} events for {len(summary)} account(s)")
    return summary


def xp_rebuild(rec, dry_run=False, names=None):
    """--xp-rebuild [--dry-run] (RANKED.md 7.2; ops, offline): every XP event again from the tables (xp_walk: the
    races before the schema-3 migration by the backfill's rules, those after with rank-ups as the live award),
    voids applied; prints each account's change first (NAMES: {id: name} from --state), then (not with --dry-run)
    replaces the events and derives levels and unlocks again. For a fix to the backfill or a rule's code: a new XP
    table applies forward only (XP_RULES). @return 0"""
    db = rec.db
    with rec.mu:
        mig = db.execute("SELECT value FROM meta WHERE key = 'schema3_at'").fetchone()
        live_from = float(mig[0]) if mig else None
        evs = xp_walk(db, live_from=live_from)
        old = {r[0]: r[1] for r in db.execute("SELECT account_id, SUM(xp) FROM xp_events WHERE voided = 0 GROUP BY "
                                              "account_id")}
    new = {}
    for e in evs:
        new[e["account_id"]] = new.get(e["account_id"], 0) + e["xp"]
    changed = 0
    for aid in sorted(set(old) | set(new)):
        a, b = old.get(aid, 0), new.get(aid, 0)
        who = f"account {aid}" + (f" ({names[aid]})" if names and aid in names else "")
        print(f"{who}: {a} XP (level {level_of(a)[0]}) -> {b} XP (level {level_of(b)[0]})"
              + ("" if a != b else ": unchanged"))
        changed += a != b
    print(f"xp-rebuild: {len(evs)} events, {changed} account(s) changed" + (" (dry run: nothing written)"
                                                                         if dry_run else ""))
    if dry_run:
        return 0
    with rec.mu, rec.tx():
        db.execute("DELETE FROM xp_events")
        xp_insert(db, evs)
        now = time.time()
        for aid in sorted(set(old) | set(new) | {r[0] for r in db.execute("SELECT account_id FROM levels")}):
            level_write(db, aid, now, live=False)
    return 0


# ---- the profile (RANKED.md 6.1, 6.2) ----

def prefs_of(acc):
    """ACC's profile prefs (the account's settings in the hub's state, RANKED.md 7.1)."""
    p = getattr(acc, "prefs", None)
    return dict(PREFS_DEFAULT, **(p or {}))


def profile_hidden(acc, viewer):
    """Whether ACC's stats are hidden from VIEWER (an account id or None): never from the rider; from everyone else
    until the website's prefs are imported (S.prefs_imported_at: the review's B1), then by the rider's choice."""
    if viewer is not None and viewer == acc.id:
        return False
    return not S.prefs_imported_at or bool(prefs_of(acc)["hidden"])


def owned_unlocks(db, aid):
    out = {"title": [], "frame": [FRAME_PLAIN], "banner": []}
    for r in db.execute("SELECT kind, id FROM unlocks WHERE account_id = ? ORDER BY at, kind, id", (aid,)):
        out.setdefault(r[0], []).append(r[1])
    return out


def shown_title(prefs, owned, level):
    if prefs["title"] and prefs["title"] in owned["title"]:
        return prefs["title"]
    best = [tid for lv, tid, _ in LEVEL_TITLES if level >= lv and tid in owned["title"]]
    return best[-1] if best else None


def shown_frame(prefs, owned, level):
    if prefs["frame"] and prefs["frame"] in owned["frame"]:
        return prefs["frame"]
    best = [fid for lv, fid, _ in FRAMES if level >= lv and fid in owned["frame"]]
    return best[-1] if best else FRAME_PLAIN


def next_unlock(level):
    """The next unlock by level above LEVEL: the ranked gate, a title, a frame or a banner (the lowest level)."""
    cands = [(lv, "title", tid, name) for lv, tid, name in LEVEL_TITLES if lv > level]
    cands += [(lv, "frame", fid, name) for lv, fid, name in FRAMES if lv > level]
    cands += [(lv, "banner", str(6 + i), f"Banner {6 + i}") for i, lv in enumerate(BANNER_LEVELS) if lv > level]
    if level < ranked_gate():
        cands.append((ranked_gate(), "ranked", "ranked", "Ranked"))
    if not cands:
        return None
    lv, kind, uid, name = min(cands, key=lambda c: (c[0], ("ranked", "title", "frame", "banner").index(c[1])))
    return {"level": lv, "kind": kind, "id": uid, "name": name}


def course_title(row):
    """A course's name for a stats row (pack, location, board, title)."""
    b = BOARDS.get(row["board"] or "")
    if b:
        return b["title"]
    loc, pack = row["location"], row["pack"]
    if (pack is None or pack < 0) and isinstance(loc, int) and 0 <= loc < len(COURSE_TITLES):
        return COURSE_TITLES[loc]
    return row["title"] or ""


def stats_rows(db, aid):
    """AID's recorded matches (non-test, finished or ended; voided matches left out) with its row in each, newest
    first."""
    whole, one = xp_voids(db)
    rows = db.execute("SELECT r.*, rr.slot, rr.place AS rplace, rr.finished AS rfin, rr.auto AS rauto, rr.ride_ms AS "
                      "rride, rr.time_ms AS rtime, rr.score AS rscore, rr.match_total AS rtotal, rr.character AS rchar "
                      "FROM race_riders rr JOIN races r USING (run_key) WHERE rr.account_id = ? AND r.outcome IN "
                      "('finished', 'ended') AND COALESCE(r.board_why, '') NOT LIKE ? ORDER BY r.ended_at DESC, "
                      "r.run_key DESC", (aid, XP_TEST_RACE + "%")).fetchall()
    return [r for r in rows if r["run_key"] not in whole and (r["run_key"], aid) not in one]


def rider_minutes(r):
    return r["rride"] / 60000.0 if r["rride"] is not None else race_minutes(r, {"auto": r["rauto"]})


def profile_json(acc, viewer=None, private=False, season=None):
    """The profile (RANKED.md 6.2) of ACC as VIEWER (an account id, or None) sees it: never an account id; the level
    only for others (no XP numbers); totals, courses and recent null while hidden (profile_hidden). PRIVATE (the
    rider's own /v1/me/profile, or the internal mirror for the rider): the level's numbers, the XP lines, the owned
    unlocks, the prefs. SEASON: the ranks' season (None: the open one; unknown: 404)."""
    rec = RECORDS
    you = viewer is not None and viewer == acc.id
    hidden = profile_hidden(acc, viewer)
    prefs = prefs_of(acc)
    with rec.mu:
        db = rec.db
        if season and not db.execute("SELECT 1 FROM seasons WHERE id = ?", (season,)).fetchone():
            raise Fail(404, "not_found", "No such season.")
        lrow = db.execute("SELECT xp, level FROM levels WHERE account_id = ?", (acc.id,)).fetchone()
        xp = lrow[0] if lrow else 0
        level, into, need = level_of(xp)
        owned = owned_unlocks(db, acc.id)
        rows = stats_rows(db, acc.id)
        chars = {}
        for r in rows:
            if r["rchar"] is not None and r["rchar"] >= 0:
                chars[r["rchar"]] = chars.get(r["rchar"], 0) + 1
        main = max(sorted(chars), key=lambda c: chars[c]) if chars else None
        feat = None
        if prefs["featured_run"] is not None:
            fr = db.execute("SELECT board, id FROM runs WHERE id = ? AND account_id = ? AND removed_at IS NULL",
                            (prefs["featured_run"], acc.id)).fetchone()
            feat = {"board": fr["board"], "run_id": fr["id"]} if fr else None
        ranked = ranked_block(db, acc, level, season)
        xp_lines = [{"at": iso(e["at"]), "run_key": e["run_key"], "reason": e["reason"], "xp": e["xp"]}
                    for e in db.execute("SELECT * FROM xp_events WHERE account_id = ? AND voided = 0 ORDER BY at DESC, "
                                        "id DESC LIMIT 20", (acc.id,))] if private else []
        run_xp = {r[0]: r[1] for r in db.execute("SELECT run_key, SUM(xp) FROM xp_events WHERE account_id = ? AND "
                                                 "voided = 0 GROUP BY run_key", (acc.id,))} if private else {}
        humans_in = {}
        riders_in = {}
        for r in db.execute("SELECT run_key, COUNT(*), SUM(account_id IS NOT NULL) FROM race_riders WHERE run_key IN "
                            "(SELECT run_key FROM race_riders WHERE account_id = ?) GROUP BY run_key", (acc.id,)):
            riders_in[r[0]], humans_in[r[0]] = r[1], r[2]
        cstats = db.execute("SELECT * FROM course_stats WHERE account_id = ?", (acc.id,)).fetchall()
        rated = {r["run_key"]: r for r in db.execute(       # round R2: each rated match's RP change (none in placement)
            "SELECT run_key, rp0, rp1, rp_place, rp_catch_up FROM rating_events WHERE account_id = ? AND rp0 IS NOT "
            "NULL AND rp1 IS NOT NULL", (acc.id,))}
        placing, counts = {}, {}                        # round R5A: each placement match's number ("Placement 3 / 5")
        for r in db.execute("SELECT e.run_key, e.ladder, s.params, s.carried_from, s.id AS season FROM rating_events e "
                            "JOIN seasons s ON s.id = e.season WHERE e.account_id = ? AND e.rp0 IS NULL ORDER BY e.id",
                            (acc.id,)).fetchall():
            k = (r["ladder"], r["season"])
            if k not in counts:
                counts[k] = [0, placement_need(db, acc.id, season_params(r["params"], r["ladder"]), r)]
            counts[k][0] += 1
            placing[r["run_key"]] = (min(counts[k][0], counts[k][1]), counts[k][1])
    epoch = rec.epoch
    tid = shown_title(prefs, owned, level)
    rider = {"name": acc.name, "deleted": False, "you": you, "member_since": iso(acc.created),
             "title": {"id": tid, "name": TITLE_NAMES.get(tid, tid)} if tid else None,
             "frame": shown_frame(prefs, owned, level),
             "banner": prefs["banner"] if str(prefs["banner"]) in owned["banner"] else 0,
             "main_character": main, "main_character_name": NAMES[main] if main is not None else None,
             "featured": feat, "hidden": hidden if not you else bool(prefs["hidden"])}
    bests = bests_json(acc.id, epoch)["bests"]
    order = list(BOARDS)
    top = sorted(bests, key=lambda b: (b["rank"], order.index(b["board"]) if b["board"] in order else 9999))[:5]
    out = {"rider": rider, "level": {"level": level}, "ranked": ranked,
           "totals": None, "records": {"top": top, "total": len(bests)}, "courses": None, "recent": None}
    if private:
        out["level"].update({"xp": xp, "into_level": into, "level_xp": need, "next_unlock": next_unlock(level)})
    if not hidden:
        races = rows
        play = [r for r in races if r["event"] != "freeride"]
        done = [r for r in play if r["outcome"] == "finished" and r["rfin"] and not r["rauto"]]
        fav = {}
        for r in races:
            k = (r["pack"], r["location"], r["engine"] or "", r["event"])
            fav.setdefault(k, [0, r])[0] += 1
        fk = max(fav.items(), key=lambda kv: (kv[1][0], -races.index(kv[1][1])))[1][1] if fav else None
        nheats = 0
        if play:
            with rec.mu:
                nheats = rec.db.execute("SELECT COUNT(*) FROM race_heats h JOIN race_riders rr ON rr.run_key = "
                                        "h.run_key AND rr.slot = h.slot JOIN races r ON r.run_key = h.run_key WHERE "
                                        "rr.account_id = ? AND r.event != 'freeride' AND r.outcome IN ('finished', "
                                        "'ended') AND COALESCE(r.board_why, '') NOT LIKE ?",
                                        (acc.id, XP_TEST_RACE + "%")).fetchone()[0]
        out["totals"] = {"races": len(races), "heats": nheats, "finished": len(done),
                         "wins": sum(1 for r in done if r["rplace"] == 1),
                         "podiums": sum(1 for r in done if r["rplace"] is not None and r["rplace"] <= 3),
                         "ride_minutes": int(sum(rider_minutes(r) for r in play) + 0.5),
                         "free_ride_minutes": int(sum(rider_minutes(r) for r in races if r["event"] == "freeride")
                                                  + 0.5),
                         "courses": len({(r["pack"], r["location"], r["engine"] or "") for r in races}),
                         "first_race_at": iso(min(r["started_at"] for r in races)) if races else None,
                         "last_race_at": iso(max(r["ended_at"] or r["started_at"] for r in races)) if races else None,
                         "favourite": None if fk is None else {"board": fk["board"], "title": course_title(fk),
                                                               "event": fk["event"]}}
        bmap = {b["board"]: b for b in bests}
        courses = []
        for c in sorted(cstats, key=lambda c: (-c["races"], -(c["last_at"] or 0))):
            ssx3 = c["pack"] is None or c["pack"] < 0
            b = bmap.get(c["board"] or "")
            courses.append({"game": game_of(c["pack"]), "pack": c["pack"], "location": c["location"],
                            "code": LOCATION_CODES[c["location"]] if ssx3 and 0 <= c["location"] < len(LOCATION_CODES)
                            else "", "title": course_title(c), "event": c["event"], "board": c["board"],
                            "races": c["races"], "finished": c["finished"] or 0, "wins": c["wins"] or 0,
                            "podiums": c["podiums"] or 0, "minutes": round(c["minutes"] or 0.0, 1),
                            "best": None if b is None else {"value": b["value"], "kind": b["kind"], "rank": b["rank"],
                                                            "entries": b["entries"], "run_id": b["run_id"]},
                            "last_at": iso(c["last_at"])})
        out["courses"] = courses
        recent = []
        for r in races[:10]:
            timed = r["event"] in TIME_EVENTS
            fin = r["rfin"] and not r["rauto"]
            value = (r["rtime"] if timed and fin and (r["rtime"] or -1) > 0 else None) if timed else (
                r["rtotal"] if r["rtotal"] is not None else r["rscore"] if (r["rscore"] or -1) >= 0 else None)
            item = {"run_key": r["run_key"], "at": iso(r["ended_at"] or r["started_at"]), "title": course_title(r),
                    "event": r["event"], "format": r["format"] or "", "ranked": r["ranked"], "place": r["rplace"],
                    "humans": humans_in.get(r["run_key"], r["humans"]), "riders": riders_in.get(r["run_key"], 0),
                    "value": None if r["event"] == "freeride" else value,
                    "kind": None if r["event"] == "freeride" else "time_ms" if timed else "score",
                    "rp_change": None, "rp_place": None, "rp_catch_up": None, "placement": None}
            ev = rated.get(r["run_key"])
            if ev is not None:
                item.update(rp_change=ev["rp1"] - ev["rp0"], rp_place=ev["rp_place"], rp_catch_up=ev["rp_catch_up"])
            pl = placing.get(r["run_key"])
            item["placement"] = None if pl is None else {"played": pl[0], "of": pl[1]}
            if private:
                item["xp"] = run_xp.get(r["run_key"], 0)
            recent.append(item)
        out["recent"] = recent
    if private:
        cd = RM.cooldown.get(acc.id)                            # round R2: a ranked cooldown, both ladders
        out["private"] = {"xp_lines": xp_lines,
                          "cooldowns": {"until": iso(cd[0]), "reason": cd[1]} if cd and cd[0] > time.time() else None,
                          "owned": {"titles": owned["title"], "frames": owned["frame"],
                                    "banners": sorted(int(b) for b in owned["banner"])},
                          "prefs": prefs}
    return out


def prefs_set(acc, body):
    """PUT /v1/me/profile/prefs and the internal PUT .../profile-prefs (RANKED.md 6.2): any subset of hidden (bool),
    title / frame (an owned id; null: the default), banner (an owned number), featured_run (the rider's own run on a
    board, not removed; null: none). Under LOCK. @return (prefs, changed), or raises 400"""
    kinds = {"hidden": (bool,), "title": (str, type(None)), "frame": (str, type(None)), "banner": (int,),
             "featured_run": (int, type(None))}
    for k, v in body.items():
        if k not in kinds:
            raise Fail(400, "bad_request", f"Unknown field {k[:40]!r}.")
        if (isinstance(v, bool) and bool not in kinds[k]) or not isinstance(v, kinds[k]):
            raise Fail(400, "bad_request", f"Bad field {k}.")
    owned = {"title": [], "frame": [FRAME_PLAIN], "banner": [str(k) for k in range(6)]}
    if RECORDS is not None:
        with RECORDS.mu:
            owned = owned_unlocks(RECORDS.db, acc.id)
            if body.get("featured_run") is not None and not RECORDS.db.execute(
                    "SELECT 1 FROM runs WHERE id = ? AND account_id = ? AND removed_at IS NULL",
                    (body["featured_run"], acc.id)).fetchone():
                raise Fail(400, "bad_request", "featured_run: one of your own runs on a board.")
    elif body.get("featured_run") is not None:
        raise Fail(400, "bad_request", "featured_run: one of your own runs on a board.")
    if body.get("title") is not None and body["title"] not in owned["title"]:
        raise Fail(400, "bad_request", "title: a title you have earned.")
    if body.get("frame") is not None and body["frame"] not in owned["frame"]:
        raise Fail(400, "bad_request", "frame: a frame you have earned.")
    if "banner" in body and str(body["banner"]) not in owned["banner"]:
        raise Fail(400, "bad_request", "banner: a banner you have earned.")
    before = prefs_of(acc)
    after = dict(before, **body)
    acc.prefs = after
    changed = after != before
    if changed:
        save_state()
    return after, changed


def import_profile_prefs(path):
    """--import-profile-prefs WEB_DB (RANKED.md 6.5; R4's deployment, run once with the hub stopped): web.db's
    profile_prefs (races_public 0: the rider keeps their races private on the website), read-only, merged into the
    accounts' prefs so that any hide wins (a rider hidden on the website or in the game stays hidden), then
    S.prefs_imported_at set: from then on each rider's own choice decides. @return (riders hidden by the website,
    accounts hidden now)"""
    import sqlite3
    db = sqlite3.connect(f"file:{urllib.parse.quote(path)}?mode=ro", uri=True)
    try:
        private = {int(r[0]) for r in db.execute("SELECT account_id FROM profile_prefs WHERE races_public = 0")}
    finally:
        db.close()
    hid = 0
    for acc in S.accounts.values():
        p = prefs_of(acc)
        if acc.id in private and not p["hidden"]:
            p["hidden"] = True
            hid += 1
        acc.prefs = p
    S.prefs_imported_at = time.time()
    save_state()
    n = sum(1 for a in S.accounts.values() if prefs_of(a)["hidden"])
    log(f"profile prefs: imported from {os.path.basename(path)}: {len(private)} private on the website, {hid} newly "
        f"hidden; {n} of {len(S.accounts)} accounts hidden; each rider's own choice from now on")
    return len(private), n


# ---- round R2 (docs/online/RANKED.md v2 sections 3, 4, 6.2, 7.3, 7.5): ranked ------------------------------------
# Two ladders, Race (3-6 humans, AI filling to six) and Showoff (1v1), each with a hidden rating (Weng and Lin's
# Bayesian approximation, Bradley-Terry full pair: wl_rate, tools/online/ranked_sim.py's `rate`), visible rank points
# (rp_points), placement, Champion's gate and seasons with their own ids. One function orders a match's rated humans
# from the records (ranked_order) and one applies a match (ranked_apply): the live rating at a race's end
# (ranked_record, after the race's rows and XP are in, before race.results) and the replay (ranked_run: a season again
# from its stored inputs, voids applied; ranked_replay writes it) both use them, so a replay of unchanged inputs gives
# the live numbers. The ranked queue (ranked_plan, pure: windows, the split, the start rules) runs in queue_step from
# memory (RM: ratings, levels, cooldowns, recent courses and opponents, loaded at the start and after each write). The
# race server's part (pc/net, round R2): the descriptor's `min_humans N`; at the go it logs each slot with no player as
# a no-show and, with fewer than N connected, exits as called off (CALLED_OFF_EXIT); a server without it (its exe lacks
# MIN_HUMANS_MARK) runs no ranked match (the search is refused).

LADDERS = ("race", "showoff")
LADDER_NAMES = {"race": "Race", "showoff": "Showoff"}
RANKED_MIN_HUMANS = {"race": 3, "showoff": 2}   # the descriptor's min_humans (RANKED.md 3.6)
RANKED_SIZE = {"race": 6, "showoff": 2}
RANKED_RACE_POOL = (0, 1, 2, 3, 4, 14, 15, 16)  # SSX 3's 8 race courses: the five and the backcountry's three (4.1)
RANKED_SHOWOFF_EVENTS = ("slopestyle", "bigair", "superpipe")    # one at random, then one of its 3 courses (4.2)
RANKED_WINDOW = (6.0, 3.0, 15.0, 60.0)          # mu points at 0 s, + this every this many s, unlimited from (4.1)
RANKED_EARLY_S = 15.0                           # the early start: nobody else eligible online and idle (4.1)
RANKED_OFFER_S = 180.0                          # fewer than 3 after this: "Race unranked with them?" (4.1)
RANKED_REMATCH = 3                              # Showoff: the same two at most this many times in a row ...
RANKED_REMATCH_ONLINE = 4                       # ... with this many eligible riders online (4.2)
RANKED_COOLDOWN_S = (300, 900, 3600)            # a leave or no-show: the first in 24 h, the second, then (3.6)
RANKED_NO_SHOW_RP = 20                          # a placed no-show's RP (3.6)
RANKED_BOT_SHARE = (30000, 0.15)                # the bot's share: over 30 s or 15 % of the rider's race (3.2)
RANKED_RECENT = 2                               # a pool leaves out each rider's last 2 ranked courses (4.1, 4.2)
RANKED_REPEATS = 8                              # `ranked repeats`' default (3.6, 7.5)
RANKED_FEW = 10                                 # under this many placed riders: "ranks among N riders" (3.1)
RANKED_TIERS = ("Bronze", "Silver", "Gold", "Platinum", "Diamond")
RANKED_DUO_RP = 300                             # a Race duo: RP at most this far apart, one tier (--ranked-duo-rp)
RANKED_DUO_MIN = 4                              # a ranked Race with a duo in it: 4 humans to start, and at the go
MIN_HUMANS_MARK = b"a ranked match needs"       # round R2's race server (pc/net session.cpp's call-off line)
NO_SHOW_RE = re.compile(r"\[net\] server: slot (\d+): no player at the go, a no-show")
RANKED_RNG = random.Random()                    # the pools' picks (the self-test seeds it)


class RankedMem:
    """What the ranked queue and the profile's gate read without SQLite (RANKED.md 4.3; the review's nit 16): the open
    season and its gate, each rider's (mu, sigma) per ladder, level, cooldown, last ranked courses per ladder and last
    Showoff opponents. Loaded at the start (ranked_mem_load) and again for the riders of each write."""

    def __init__(self):
        self.season, self.gate, self.mu0 = None, None, RANKED_PARAMS["mu0"]
        self.ratings, self.levels, self.cooldown, self.recent, self.opps = {}, {}, {}, {}, {}
        self.rp, self.params = {}, {}           # placed riders' RP per (account, ladder); the open season's params


RM = RankedMem()


def ranked_gate():
    """The ranked unlock's level: the open season's (its params' ranked_level; --ranked-level sets it)."""
    return RM.gate if RM.gate is not None else RANKED_GATE


def season_params(raw, ladder=None):
    """A season's parameters (seasons.params over RANKED_PARAMS: a season stored before R2 lacks R2's keys); LADDER:
    with that ladder's mapping (mu_at_0_ladder, the soft reset's re-centring: RANKED.md 3.5)."""
    p = dict(RANKED_PARAMS)
    try:
        p.update(json.loads(raw) if isinstance(raw, str) else (raw or {}))
    except ValueError:
        pass
    if ladder is not None and ladder in (p.get("mu_at_0_ladder") or {}):
        p["mu_at_0"] = p["mu_at_0_ladder"][ladder]
    return p


# ---- the rating (RANKED.md 3.2; ranked_sim.py's rate, win_prob, place_scores, expected_scores, points) ----

def wl_rate_teams(teams, ranks, p, tau=None):
    """One match (ranked_sim.py `rate`, operation for operation): TEAMS [[(mu, sigma)]], RANKS each team's place (1
    best; equal places tie). tau added to each sigma first; P's model bt (Weng-Lin Algorithm 1, every pair of teams on
    its own c) or pl (Algorithm 4); gamma the paper's (sigma / c). @return the teams' new [(mu, sigma)], same shape.
    The ladders' teams are one rider each (wl_rate); teams are here for openskill.py's README check."""
    t = p["tau"] if tau is None else tau
    teams = [[(m, math.sqrt(s * s + t * t)) for m, s in team] for team in teams]
    tmu = [sum(m for m, _ in team) for team in teams]
    tsq = [sum(s * s for _, s in team) for team in teams]
    n, b2 = len(teams), p["beta"] * p["beta"]
    omega, delta = [0.0] * n, [0.0] * n
    if p["model"] == "pl":
        c = math.sqrt(sum(tsq[i] + b2 for i in range(n)))
        e = [math.exp(tmu[i] / c) for i in range(n)]
        sum_q = [sum(e[i] for i in range(n) if ranks[i] >= ranks[q]) for q in range(n)]
        a = [sum(1 for i in range(n) if ranks[i] == ranks[q]) for q in range(n)]
        for i in range(n):
            om = de = 0.0
            for q in range(n):
                if ranks[q] <= ranks[i]:
                    pr = e[i] / sum_q[q]
                    de += pr * (1.0 - pr) / a[q]
                    om += ((1.0 - pr) if q == i else -pr) / a[q]
            omega[i] = om * tsq[i] / c
            delta[i] = de * tsq[i] / (c * c) * (math.sqrt(tsq[i]) / c)
    else:
        for i in range(n):
            for q in range(n):
                if q == i:
                    continue
                ciq = math.sqrt(tsq[i] + tsq[q] + 2.0 * b2)
                piq = 1.0 / (1.0 + math.exp((tmu[q] - tmu[i]) / ciq))
                score = 1.0 if ranks[q] > ranks[i] else 0.5 if ranks[q] == ranks[i] else 0.0
                gamma = math.sqrt(tsq[i]) / ciq
                omega[i] += tsq[i] / ciq * (score - piq)
                delta[i] += gamma * tsq[i] / (ciq * ciq) * piq * (1.0 - piq)
    out = []
    for i, team in enumerate(teams):
        new = []
        for m, s in team:
            share = s * s / tsq[i]
            new.append((m + share * omega[i], s * math.sqrt(max(1.0 - share * delta[i], p["kappa"]))))
        out.append(new)
    return out


def wl_rate(ratings, ranks, p, tau=None):
    """wl_rate_teams with each rider a team of one: RATINGS [(mu, sigma)]. @return [(mu, sigma)]"""
    return [x[0] for x in wl_rate_teams([[r] for r in ratings], ranks, p, tau)]


def wl_win(a, b, p):
    """P(rider A ahead of rider B): logistic((mu_a - mu_b) / c_ab)."""
    c = math.sqrt(a[1] ** 2 + b[1] ** 2 + 2.0 * p["beta"] ** 2)
    return 1.0 / (1.0 + math.exp((b[0] - a[0]) / c))


def place_scores(ranks):
    """Each rated human's place score (n - 2p + 1) / (n - 1), tied places sharing their mean (RANKED.md 3.3)."""
    n = len(ranks)
    out = []
    for r in ranks:
        pl = sum(1 for x in ranks if x < r) + (sum(1 for x in ranks if x == r) + 1) / 2.0
        out.append((n - 2.0 * pl + 1.0) / (n - 1.0))
    return out


def expected_scores(ratings, p):
    """Each human's expected place score: the mean over the others of 2 P(ahead) - 1 (the lobby's strength, e)."""
    n = len(ratings)
    return [sum(2.0 * wl_win(ratings[i], ratings[j], p) - 1.0 for j in range(n) if j != i) / (n - 1.0)
            for i in range(n)]


def rp_target(mu, sigma, p, k=0.0):
    """The RP a hidden rating points at: rp_per_mu RP per point of mu - k sigma above mu_at_0 (never below 0)."""
    return max(0.0, p["rp_per_mu"] * (mu - k * sigma - p["mu_at_0"]))


def rp_points(rp, s, e, n, tgt, p, sole_first, last):
    """A placed rider's change (RANKED.md 3.3): W(n) (s - lam e) + alpha (target - RP), rounded, clamped (a sole first
    at least +min_gain, a last at most -min_gain, no step past max_step, RP never below 0). @return (change, place,
    catch-up): place the first term rounded, catch-up the rest (the pull and any clamp)."""
    w = p["w0"] + p["w1"] * n
    raw = w * (s - p["lam"] * e) + p["alpha"] * (tgt - rp)
    d = int(round(raw))
    if sole_first:
        d = max(d, p["min_gain"])
    if last:
        d = min(d, -p["min_gain"])
    d = max(-p["max_step"], min(p["max_step"], d))
    d = max(-int(rp), d)
    place = int(round(w * (s - p["lam"] * e)))
    return d, place, d - place


def rank_label(rp, p, gate_open=True):
    """'Gold II' for 750 RP; Champion from champion_rp, behind a closed gate Diamond I (RANKED.md 3.1)."""
    if rp >= p["champion_rp"]:
        return "Champion" if gate_open else "Diamond I"
    d = int(rp) // 100
    return f"{RANKED_TIERS[d // 3]} {('III', 'II', 'I')[d % 3]}"


def rank_division(rp, p, gate_open=True):
    """0 (Bronze III) .. 14 (Diamond I), 15 Champion (past its gate)."""
    return 15 if rp >= p["champion_rp"] and gate_open else min(14, max(0, int(rp) // 100))


def gate_open(st, p):
    """Champion's gate (RANKED.md 3.1): gate_opponents distinct rated opponents and gate_matches matches this season."""
    return st["opponents"] >= p["gate_opponents"] and st["matches"] >= p["gate_matches"]


class RState:
    """One rider on one ladder in one season, as the rating walks (ranked_apply): the hidden rating, RP, placement
    (NEED: the matches it takes: 5, or 3 after a soft reset), matches, wins (sole firsts), the distinct opponents met
    (account ids), the peak and the last rated match's time."""
    __slots__ = ("mu", "sigma", "rp", "placed", "matches", "wins", "opp", "peak_rp", "peak_at", "last_at", "need")

    def __init__(self, p, need=None):
        self.mu, self.sigma, self.rp, self.placed, self.matches, self.wins = p["mu0"], p["sigma0"], 0, False, 0, 0
        self.opp, self.peak_rp, self.peak_at, self.last_at = set(), None, None, None
        self.need = p["placement"] if need is None else need

    def copy(self):
        x = RState.__new__(RState)
        for k in RState.__slots__:
            setattr(x, k, getattr(self, k))
        x.opp = set(self.opp)
        return x


def ranked_apply(states, aids, ranks, p, at):
    """One rated match (ranked_sim.py `play`, as the hub stores it): STATES the rated humans' RState (AIDS their
    account ids), RANKS their places among them, AT the match's end. Idle weeks first (tau_idle per full week since the
    rider's last rated match on the ladder, sigma at most sigma0), then the rating (wl_rate with tau); the place scores
    and the lobby's strength from the ratings before the match; a placed rider's points (rp_points, the target from
    the new rating); placement at the rider's last placement match (RP = target(mu - place_k sigma), at most
    place_cap, rounded to a whole point: the hub stores whole RP); the peak. @return per rider {mu0, sigma0, mu1,
    sigma1, rp0, rp1, expected, rp_place, rp_catch_up, placed_now} (rp0 / rp1 None while not placed)"""
    before = []
    for x in states:
        sig = x.sigma
        if x.last_at is not None and p["tau_idle"] > 0:
            weeks = int((at - x.last_at) // (7 * 86400))
            if weeks > 0:
                sig = min(p["sigma0"], math.sqrt(sig * sig + weeks * p["tau_idle"] ** 2))
        before.append((x.mu, sig))
    after = wl_rate(before, ranks, p)
    n = len(states)
    s, e = place_scores(ranks), expected_scores(before, p)
    worst, best = max(ranks), min(ranks)
    firsts = ranks.count(best)
    out = []
    for i, x in enumerate(states):
        ev = {"mu0": x.mu, "sigma0": x.sigma, "rp0": x.rp if x.placed else None, "expected": e[i], "rp_place": None,
              "rp_catch_up": None, "placed_now": False}
        x.mu, x.sigma = after[i]
        x.matches += 1
        sole = ranks[i] == best and firsts == 1
        x.wins += sole
        x.opp.update(a for k, a in enumerate(aids) if k != i)
        if x.placed:
            d, pl, cu = rp_points(x.rp, s[i], e[i], n, rp_target(x.mu, x.sigma, p), p, sole,
                                  ranks[i] == worst and worst != best)
            x.rp += d
            ev.update(rp_place=pl, rp_catch_up=cu)
        elif x.matches >= x.need:
            x.placed = True
            x.rp = int(round(min(float(p["place_cap"]), rp_target(x.mu, x.sigma, p, p["place_k"]))))
            ev["placed_now"] = True
        if x.placed and (x.peak_rp is None or x.rp > x.peak_rp):
            x.peak_rp, x.peak_at = x.rp, at
        x.last_at = at
        ev.update(mu1=x.mu, sigma1=x.sigma, rp1=x.rp if x.placed else None)
        out.append(ev)
    return out


def ranked_order(ladder, riders):
    """A match's rated humans and their places among them (RANKED.md 3.2), from its race_riders rows (live and in a
    replay alike): the humans who started it less the no-shows. Race: the finishers by place (finish time), then
    everyone else tied last (a DNF, a rider who left: AUTO at the end or the bot's share, both left_match). Showoff
    (two humans): a rider who left loses (both: a draw); else the format's result (MODES_ONLINE.md 9.1: both DNF a
    draw, one DNF loses, the higher score wins, equal scores draw). @return [(account id, slot, place, outcome)]
    (outcome finished | dnf | left, or win | loss | draw)"""
    rated = sorted([r for r in riders if r["account_id"] is not None and not r["no_show"]], key=lambda r: r["slot"])
    if ladder == "showoff":
        if len(rated) != 2:
            return []
        a, b = rated
        la, lb = bool(a["left_match"]), bool(b["left_match"])
        if la or lb:
            res = 0 if la and lb else -1 if la else 1
        elif a["dnf"] or b["dnf"]:
            res = 0 if a["dnf"] and b["dnf"] else -1 if a["dnf"] else 1
        else:
            sa, sb = a["score"] or 0, b["score"] or 0
            res = (sa > sb) - (sa < sb)
        places = (1, 1) if res == 0 else (1, 2) if res > 0 else (2, 1)
        words = ("draw", "draw") if res == 0 else ("win", "loss") if res > 0 else ("loss", "win")
        return [(r["account_id"], r["slot"], places[k], words[k]) for k, r in enumerate(rated)]
    fin = sorted([r for r in rated if r["finished"] and not r["left_match"]], key=lambda r: (r["place"], r["slot"]))
    out = [(r["account_id"], r["slot"], k + 1, "finished") for k, r in enumerate(fin)]
    out += [(r["account_id"], r["slot"], len(fin) + 1, "left" if r["left_match"] else "dnf")
            for r in rated if r not in fin]
    return out


def bot_share_left(ride, bot, idle):
    """The bot's share (RANKED.md 3.2): the bot rode the slot for more than 30 s or 15 % of its race, the lesser."""
    if bot is None:
        return False
    return bot > min(RANKED_BOT_SHARE[0], RANKED_BOT_SHARE[1] * ((ride or 0) + bot + (idle or 0)))


# ---- the records' side: states, seasons, the replay (RANKED.md 3.5, 7.1, 7.3) ----

def ranked_voided(db):
    """The whole matches voided now (voids kind 'match', not undone)."""
    return {r[0] for r in db.execute("SELECT run_key FROM voids WHERE kind = 'match' AND account_id = 0 AND undone_at "
                                     "IS NULL")}


def ranked_inputs(db, season, include_failed=False):
    """SEASON's rated matches and its no-shows' penalties, in the replay's order: races.ended_at, then run_key (a
    match before its own no-shows' RP). @return [(kind 'match' | 'no_show', row)]"""
    evs = [((r["ended_at"] or 0, r["run_key"], 0), "match", r) for r in db.execute(
        "SELECT * FROM races WHERE season = ? AND ranked IS NOT NULL AND outcome = 'finished' AND (rated = 'ok' OR "
        "(? AND rated = 'failed'))", (season, int(bool(include_failed))))]
    evs += [((r["rend"] or 0, r["run_key"], 1), "no_show", r) for r in db.execute(
        "SELECT p.*, r.ended_at AS rend FROM penalties p JOIN races r ON r.run_key = p.run_key WHERE r.season = ? AND "
        "p.kind = 'no_show'", (season,))]
    return [(k, r) for _, k, r in sorted(evs, key=lambda x: x[0])]


def ranked_start_states(db, srow, memo=None):
    """SROW's (a season row) riders as it starts: none, or the soft reset (RANKED.md 3.5) of its carried_from
    season's final ratings, that season walked again in memory (ranked_run: deleted riders too, for their opponents'
    sake): mu <- m + reset_keep (mu - m), m the closing season's mean mu over its placed riders on that ladder; sigma
    at least reset_sigma; RP 0, placement 3 (placement_reset) for a rider placed then, else 5; the opponents again.
    @return ({(account id, ladder): RState}, {ladder: m})"""
    if srow is None or not srow["carried_from"]:
        return {}, {}
    old = db.execute("SELECT * FROM seasons WHERE id = ?", (srow["carried_from"],)).fetchone()
    if old is None:
        return {}, {}
    final, _ = ranked_run(db, old["id"], memo=memo)
    p = season_params(srow["params"])
    out, centre = {}, {}
    for lad in LADDERS:
        placed = [x.mu for (a, lg), x in sorted(final.items()) if lg == lad and x.placed]
        m = sum(placed) / len(placed) if placed else p["mu0"]
        centre[lad] = m
        for (aid, lg), x in sorted(final.items()):
            if lg != lad:
                continue
            y = RState(p, p["placement_reset"] if x.placed else p["placement"])
            y.mu, y.sigma, y.last_at = m + p["reset_keep"] * (x.mu - m), max(x.sigma, p["reset_sigma"]), x.last_at
            out[(aid, lad)] = y
    return out, centre


def ranked_run(db, season, include_failed=False, model=None, memo=None):
    """SEASON walked again in memory from its stored inputs (RANKED.md 7.3): its start (ranked_start_states), its
    rated matches in order (voided ones left out; 'failed' ones only with INCLUDE_FAILED), each ordered by
    ranked_order from its race_riders and applied by ranked_apply with the season's params (MODEL: another model, for
    Q-R9), the no-shows' RP (once placed) in their place. Deleted riders are walked too (their race rows keep their
    id); the caller never writes them. @return ({(account id, ladder): RState}, {(run_key, account id): (event
    numbers, slot, place, humans, outcome, ladder, at)})"""
    memo = {} if memo is None else memo
    if (season, include_failed, model) in memo:
        return memo[(season, include_failed, model)]
    srow = db.execute("SELECT * FROM seasons WHERE id = ?", (season,)).fetchone()
    start, _ = ranked_start_states(db, srow, memo)
    states = {k: v.copy() for k, v in start.items()}
    voided, evs = ranked_voided(db), {}
    for kind, r in ranked_inputs(db, season, include_failed):
        if r["run_key"] in voided:
            continue
        lad = r["ladder"] if kind == "no_show" else r["ranked"]
        p = season_params(srow["params"] if srow else None, lad)
        if model:
            p["model"] = model
        if kind == "no_show":
            x = states.get((r["account_id"], lad))
            if x is not None and x.placed:
                x.rp = max(0, x.rp - RANKED_NO_SHOW_RP)
            continue
        riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (r["run_key"],)).fetchall()
        order = ranked_order(lad, riders)
        if len(order) < 2:
            continue
        sts = [states.setdefault((aid, lad), RState(p)) for aid, _, _, _ in order]
        got = ranked_apply(sts, [o[0] for o in order], [o[2] for o in order], p, r["ended_at"] or 0)
        for (aid, slot, place, word), ev in zip(order, got):
            evs[(r["run_key"], aid)] = (ev, slot, place, len(order), word, lad, r["ended_at"] or 0)
    memo[(season, include_failed, model)] = (states, evs)
    return states, evs


def ranked_state_load(db, aid, lad, srow, p):
    """AID's RState on LAD in the season SROW as the records hold it (live), or a new one: its opponents from the
    season's rated, non-voided matches it rode (race_riders: deleted opponents count, as in a replay), its placement
    3 when it was placed in the season this one carried from."""
    r = db.execute("SELECT * FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                   (aid, lad, srow["id"])).fetchone()
    need = p["placement"]
    if srow["carried_from"]:
        c = db.execute("SELECT placed FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                       (aid, lad, srow["carried_from"])).fetchone()
        need = p["placement_reset"] if c is not None and c[0] else need
    x = RState(p, need)
    if r is not None:
        x.mu, x.sigma, x.rp, x.placed, x.matches, x.wins = r["mu"], r["sigma"], r["rp"], bool(r["placed"]), \
            r["matches"], r["wins"]
        x.peak_rp, x.peak_at, x.last_at = r["peak_rp"], r["peak_at"], r["last_at"]
    voided = ranked_voided(db)
    for k, o in db.execute("SELECT rr.run_key, rr.account_id FROM race_riders rr JOIN rating_events e ON e.run_key = "
                           "rr.run_key AND e.account_id = ? WHERE e.season = ? AND e.ladder = ? AND rr.account_id IS "
                           "NOT NULL AND rr.account_id != ? AND COALESCE(rr.no_show, 0) = 0",
                           (aid, srow["id"], lad, aid)):
        if k not in voided:
            x.opp.add(o)
    return x


def ranked_state_write(db, aid, lad, season, x):
    db.execute("INSERT OR REPLACE INTO ratings VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
               (aid, lad, season, x.mu, x.sigma, x.rp, int(x.placed), x.matches, x.wins, len(x.opp), x.peak_rp,
                x.peak_at, x.last_at))


def ranked_penalize(db, aid, run_key, lad, srow, kind, now):
    """A leave or a no-show (RANKED.md 3.6), in the caller's transaction: the cooldown on both ranked queues (the first
    in 24 h 5 min, the second 15, then 60) and, for a placed no-show, -20 RP (never below 0; the hidden rating
    unchanged). @return the RP taken (0 or less)"""
    n = db.execute("SELECT COUNT(*) FROM penalties WHERE account_id = ? AND at > ?", (aid, now - 86400)).fetchone()[0]
    rp = 0
    if kind == "no_show":
        r = db.execute("SELECT rp, placed FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                       (aid, lad, srow["id"])).fetchone()
        if r is not None and r["placed"]:
            rp = -min(RANKED_NO_SHOW_RP, r["rp"])
            db.execute("UPDATE ratings SET rp = ? WHERE account_id = ? AND ladder = ? AND season = ?",
                       (r["rp"] + rp, aid, lad, srow["id"]))
    db.execute("INSERT INTO penalties (account_id, run_key, ladder, kind, rp, at, until) VALUES (?, ?, ?, ?, ?, ?, ?)",
               (aid, run_key, lad, kind, -RANKED_NO_SHOW_RP if kind == "no_show" and rp else 0, now,
                now + RANKED_COOLDOWN_S[min(n, len(RANKED_COOLDOWN_S) - 1)]))
    return rp


def ranked_season_open(db, epoch, label, now, carried_from):
    """A new season (RANKED.md 3.5; Records' new epoch with --ranked-season new): its row (the epoch's id, the params
    with the gate's level and each ladder's mapping re-centred on the closing season's mean) and its riders' soft
    reset (ranked_start_states) written as their first ratings (live accounts only: a deleted rider's stay in memory).
    In the caller's transaction."""
    p = dict(RANKED_PARAMS, ranked_level=ranked_level_setting())
    db.execute("INSERT OR IGNORE INTO seasons VALUES (?, ?, ?, NULL, ?, ?)",
               (epoch, label or epoch.capitalize(), now, carried_from, json.dumps(p, sort_keys=True)))
    srow = db.execute("SELECT * FROM seasons WHERE id = ?", (epoch,)).fetchone()
    if not carried_from:
        return
    start, centre = ranked_start_states(db, srow)
    p["mu_at_0_ladder"] = {lad: centre[lad] - 750.0 / p["rp_per_mu"] for lad in LADDERS}
    db.execute("UPDATE seasons SET params = ? WHERE id = ?", (json.dumps(p, sort_keys=True), epoch))
    live = ranked_live_ids(db)
    for (aid, lad), x in sorted(start.items()):
        if aid in live:
            ranked_state_write(db, aid, lad, epoch, x)
    log(f"records: ranked season {epoch} opened from {carried_from}'s ratings (soft reset of {len(start)} rider "
        f"ladder(s); the mapping re-centred: " + ", ".join(f"{lad} mean mu {centre[lad]:.2f}" for lad in LADDERS) + ")")


def ranked_level_setting():
    return ARGS.ranked_level if ARGS is not None and getattr(ARGS, "ranked_level", None) else RANKED_GATE


def ranked_season_mode():
    return getattr(ARGS, "ranked_season", "new") if ARGS is not None else "new"


def ranked_live_ids(db):
    """The accounts a replay may write (never a deleted rider's): the hub's accounts, else (a records file alone)
    those with a level row (deletion removes it)."""
    if S is not None and S.accounts:
        return set(S.accounts)
    return {r[0] for r in db.execute("SELECT account_id FROM levels")}


def ranked_replay(rec, season, model=None, include_failed=False, dry_run=False, names=None, say=print):
    """--ranked-replay SEASON (and a void's): the season walked again (ranked_run); prints each rider's before and
    after; then (not DRY_RUN) rewrites the season's ratings and the numeric columns of its rating_events (a voided
    match's numbers cleared), nothing else; INCLUDE_FAILED inserts the 'failed' matches' events and marks them 'ok'.
    Deleted riders are walked, never written. @return the number of rider ladders changed, or -1 (no such season)"""
    with rec.mu:
        db = rec.db
        if not db.execute("SELECT 1 FROM seasons WHERE id = ?", (season,)).fetchone():
            say(f"ranked replay: no season {season!r}")
            return -1
        states, evs = ranked_run(db, season, include_failed, model)
        old = {(r["account_id"], r["ladder"]): r for r in db.execute("SELECT * FROM ratings WHERE season = ?",
                                                                     (season,))}
        live = ranked_live_ids(db)
    changed = 0
    for key in sorted(set(old) | {k for k in states if k[0] in live}):
        o, x = old.get(key), states.get(key)
        a = "none" if o is None else f"mu {o['mu']:.3f} sigma {o['sigma']:.3f} rp {o['rp']} matches {o['matches']}"
        b = "none" if x is None else f"mu {x.mu:.3f} sigma {x.sigma:.3f} rp {x.rp} matches {x.matches}"
        same = a == b
        changed += not same
        who = f"account {key[0]}" + (f" ({names[key[0]]})" if names and key[0] in names else "")
        say(f"{who} {key[1]}: {a} -> {b}" + (": unchanged" if same else ""))
    say(f"ranked replay {season}: {len(evs)} rated rider results, {changed} rider ladder(s) changed"
        + (" (dry run: nothing written)" if dry_run else ""))
    if dry_run:
        return changed
    with rec.mu, rec.tx():
        db.execute("DELETE FROM ratings WHERE season = ?", (season,))
        for (aid, lad), x in sorted(states.items()):
            if aid in live:
                ranked_state_write(db, aid, lad, season, x)
        have = set()
        for r in db.execute("SELECT run_key, account_id FROM rating_events WHERE season = ?", (season,)).fetchall():
            have.add((r[0], r[1]))
            got = evs.get((r[0], r[1]))
            ev = got[0] if got else {}
            db.execute("UPDATE rating_events SET mu0 = ?, sigma0 = ?, mu1 = ?, sigma1 = ?, rp0 = ?, rp1 = ?, "
                       "expected = ?, rp_place = ?, rp_catch_up = ? WHERE run_key = ? AND account_id = ?",
                       tuple(ev.get(k) for k in ("mu0", "sigma0", "mu1", "sigma1", "rp0", "rp1", "expected",
                                                 "rp_place", "rp_catch_up")) + (r[0], r[1]))
        for (k, aid), got in sorted(evs.items()):
            if (k, aid) not in have and aid in live:     # (--include-failed: a match whose write had failed)
                rating_event_write(db, k, aid, season, got)
                db.execute("UPDATE races SET rated = 'ok' WHERE run_key = ?", (k,))
    return changed


def rating_event_write(db, run_key, aid, season, got):
    ev, slot, place, humans, word, lad, at = got
    db.execute("INSERT OR REPLACE INTO rating_events (run_key, ladder, season, account_id, slot, place, humans, "
               "outcome, mu0, sigma0, mu1, sigma1, rp0, rp1, expected, rp_place, rp_catch_up, at) VALUES (?, ?, ?, ?, "
               "?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
               (run_key, lad, season, aid, slot, place, humans, word, ev["mu0"], ev["sigma0"], ev["mu1"],
                ev["sigma1"], ev["rp0"], ev["rp1"], ev["expected"], ev["rp_place"], ev["rp_catch_up"], at))


# ---- the live rating at a race's end (RANKED.md 3.6, 6.2, 7.1's writes) ----

def ranked_ladder_line(x, p, before_rp, before_placed, before_gate, ev):
    """race.results' `ladder` on a rated human's row (RANKED.md 6.2)."""
    st = {"opponents": len(x.opp), "matches": x.matches}
    g = gate_open(st, p)
    out = {"label": rank_label(x.rp, p, g) if x.placed else None, "rp": x.rp if x.placed else None,
           "change": x.rp - before_rp if x.placed and before_placed else None, "place": ev.get("rp_place"),
           "catch_up": ev.get("rp_catch_up"),
           "before": rank_label(before_rp, p, before_gate) if before_placed else None,
           "promoted": False, "demoted": False, "placement": {"played": min(x.matches, x.need), "of": x.need},
           "placed_now": bool(ev.get("placed_now"))}
    if x.placed and before_placed:
        a, b = rank_division(before_rp, p, before_gate), rank_division(x.rp, p, g)
        out["promoted"], out["demoted"] = b > a, b < a
    return out


def ranked_rate(db, race, lad, srow, p, res, lines, aids, now):
    """ranked_record's rating of a finished match (inside its transaction): ranked_order on the race's rows,
    ranked_apply on each rider's stored state, ratings and rating_events written, each leaver's cooldown, races.rated
    'ok'. Fills RES (`rated`, or `why`), LINES {slot: race.results' ladder} and AIDS."""
    row = db.execute("SELECT ended_at FROM races WHERE run_key = ?", (race.run_key,)).fetchone()
    at = row[0] if row and row[0] else now
    riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (race.run_key,)).fetchall()
    order = ranked_order(lad, riders)
    if len(order) < 2:
        res["why"] = "too few riders"
        return
    sts = [ranked_state_load(db, aid, lad, srow, p) for aid, _, _, _ in order]
    was = [(x.rp, x.placed, gate_open({"opponents": len(x.opp), "matches": x.matches}, p)) for x in sts]
    got = ranked_apply(sts, [o[0] for o in order], [o[2] for o in order], p, at)
    for (aid, slot, place, word), x, ev, w in zip(order, sts, got, was):
        ranked_state_write(db, aid, lad, srow["id"], x)
        rating_event_write(db, race.run_key, aid, srow["id"], (ev, slot, place, len(order), word, lad, at))
        lines[slot] = ranked_ladder_line(x, p, w[0], w[1], w[2], ev)
        aids.append(aid)
        if word == "left" or (lad == "showoff" and riders[[r["slot"] for r in riders].index(slot)]
                              ["left_match"]):
            ranked_penalize(db, aid, race.run_key, lad, srow, "leave", now)
    db.execute("UPDATE races SET rated = 'ok' WHERE run_key = ?", (race.run_key,))
    res["rated"] = True


def ranked_record(race, outcome):
    """Round R2: a ranked race's end in the records (RANKED.md 3.2, 3.6, 7.1), after race_end and the XP, before
    race.results: the no-shows' penalties (never rated: the cooldown, -20 RP once placed); a finished match rated
    (ranked_order on its race_riders rows, ranked_apply on each rider's stored state: ratings and rating_events), each
    leaver's cooldown, races.rated 'ok'; or not rated (called off, crashed, failed; fewer than 2 rated humans) with
    the reason. One transaction; a failed write marks races.rated 'failed' (a replay leaves it out unless asked) and
    never stops the race or its results. Sets race.results' `ranked` and each human's `ladder`."""
    lad, rec, now = race.ranked, RECORDS, time.time()
    res = {"ladder": lad, "season": race.season, "rated": False}
    race.results["ranked"] = res
    lines, aids = {}, []
    try:
        with rec.mu, rec.tx():
            db = rec.db
            srow = db.execute("SELECT * FROM seasons WHERE id = ?", (race.season,)).fetchone()
            if srow is None:
                raise ValueError(f"no season {race.season!r}")
            p = season_params(srow["params"], lad)
            for s in sorted(race.no_shows):
                if 0 <= s < len(race.humans):
                    aid = race.humans[s].id
                    aids.append(aid)
                    took = ranked_penalize(db, aid, race.run_key, lad, srow, "no_show", now)
                    r = db.execute("SELECT rp, placed FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                                   (aid, lad, srow["id"])).fetchone()
                    lines[s] = {"no_show": True, "change": took if r is not None and r["placed"] else None,
                                "rp": r["rp"] if r is not None and r["placed"] else None}
            if outcome != "finished":
                res["why"] = "called off" if outcome == "called_off" else outcome
            else:
                ranked_rate(db, race, lad, srow, p, res, lines, aids, now)
    except Exception as e:                      # (the records never stop a race or its results)
        log(f"race {race.id}: records: the rating: {type(e).__name__}: {e}")
        res.update(rated=False, why="a records error")
        lines = {}
        try:
            with rec.mu, rec.tx():
                rec.db.execute("UPDATE races SET rated = 'failed' WHERE run_key = ?", (race.run_key,))
        except Exception as e2:
            log(f"race {race.id}: records: marking the rating failed: {type(e2).__name__}: {e2}")
    for r in race.results.get("riders", []):
        if r.get("slot") in lines and 0 <= r["slot"] < len(race.humans):
            r["ladder"] = lines[r["slot"]]
    ranked_mem_load(aids or [a.id for a in race.humans])
    log(f"race {race.id}: ranked {lad} ({race.season}): " + (
        "rated: " + ", ".join(f"{race.humans[s].name} {v['label'] or 'placement'} "
                              f"{'' if v.get('change') is None else format(v['change'], '+d')}".rstrip()
                              for s, v in sorted(lines.items()) if not v.get("no_show"))
        if res["rated"] else f"not rated ({res.get('why')})")
        + "".join(f"; {race.humans[s].name}: a no-show" for s in sorted(race.no_shows) if s < len(race.humans)))


def ranked_after(race, outcome):
    """A ranked race's end for its humans (RANKED.md 3.6): no Race Again vote (each goes back to the hub); after a
    call-off every human but the no-shows goes back to the front of its ladder's queue, keeping its search time."""
    back = []
    for slot, a in enumerate(race.humans):
        if a.race is race:
            a.race = None
        if outcome == "called_off" and slot not in race.no_shows and a.events is not None and not a.ticket \
                and a.lobby is None and not a.banned:
            back.append(a)
    for a in race.humans:
        a.ranked_mate = None
    pairs = {i: j for d in race.duos for i, j in (d, d[::-1])}
    for a in reversed(back):
        # round MM: back in every ladder it searched (a solo's Race and Showoff; a duo's Race)
        a.queue_keys = getattr(race, "keys", {}).get(a.id) or [("ranked", "", race.ranked)]
        mate = next((b for b in back if b.id == pairs.get(a.id)), None)    # a duo both back: one ticket again
        if mate is not None and mate.ticket:
            a.ticket, a.ranked_mate, mate.ranked_mate = mate.ticket, mate, a
        else:
            a.ticket = S.next_ticket
            S.next_ticket += 1
        S.queue.insert(0, (a, race.joined.get(a.id, time.monotonic())))
    for a in back:
        S.push(a, "queue.status", {"queue": queue_json(a)})
    if back:
        log(f"race {race.id}: called off: {', '.join(a.name for a in back)} back in the ranked queue")
    party_ranked_after(race, back)              # round S2 (SOCIAL.md 4.6, Q-S12): a duo's no-show ends its party


def ranked_mem_load(aids=None):
    """RM from the records: the open season, its gate and mu0; for AIDS (None: everyone) each ladder's (mu, sigma),
    the level, the cooldown, the last ranked courses and Showoff opponents. Never raises."""
    if RECORDS is None:
        return
    try:
        with RECORDS.mu:
            db = RECORDS.db
            srow = ranked_season_row(db)
            if srow is not None:
                p = season_params(srow["params"])
                RM.season, RM.gate, RM.mu0 = srow["id"], int(p.get("ranked_level") or RANKED_GATE), p["mu0"]
                RM.params = {lad: season_params(srow["params"], lad) for lad in LADDERS}
            ids = None if aids is None else sorted(set(aids))
            where = "" if ids is None else f" AND account_id IN ({','.join('?' * len(ids))})"
            arg = () if ids is None else tuple(ids)
            if ids is None:
                RM.ratings, RM.levels, RM.cooldown, RM.recent, RM.opps, RM.rp = {}, {}, {}, {}, {}, {}
            else:
                for d in (RM.ratings, RM.recent, RM.rp):
                    for k in [k for k in d if k[0] in ids]:
                        del d[k]
                for d in (RM.levels, RM.cooldown, RM.opps):
                    for k in ids:
                        d.pop(k, None)
            for r in db.execute("SELECT account_id, ladder, mu, sigma, rp, placed FROM ratings WHERE season = ?"
                                + where, (RM.season,) + arg):
                RM.ratings[(r[0], r[1])] = (r[2], r[3])
                if r[5]:
                    RM.rp[(r[0], r[1])] = r[4]
            for r in db.execute("SELECT account_id, level FROM levels WHERE 1" + where, arg):
                RM.levels[r[0]] = r[1]
            for r in db.execute("SELECT account_id, MAX(until), kind FROM penalties WHERE until > ?" + where
                                + " GROUP BY account_id", (time.time(),) + arg):
                RM.cooldown[r[0]] = (r[1], "left" if r[2] == "leave" else "no_show")
            for r in db.execute("SELECT rr.account_id, r.ranked, r.location, r.run_key FROM race_riders rr JOIN races "
                                "r USING (run_key) WHERE r.ranked IS NOT NULL AND rr.account_id IS NOT NULL AND "
                                "COALESCE(rr.no_show, 0) = 0" + where.replace("account_id", "rr.account_id")
                                + " ORDER BY r.started_at DESC, r.run_key DESC", arg).fetchall():
                lst = RM.recent.setdefault((r[0], r[1]), [])
                if len(lst) < RANKED_RECENT and r[2] not in lst:
                    lst.append(r[2])
                if r[1] == "showoff":
                    o = RM.opps.setdefault(r[0], [])
                    if len(o) < RANKED_REMATCH:
                        other = db.execute("SELECT account_id FROM race_riders WHERE run_key = ? AND account_id IS "
                                           "NOT NULL AND account_id != ?", (r[3], r[0])).fetchone()
                        o.append(other[0] if other else None)
    except Exception as e:
        log(f"ranked: memory: {type(e).__name__}: {e}")


def ranked_startup():
    """At the hub's start: --ranked-level into the open season's params (the gate is a setting), then RM."""
    if RECORDS is None:
        return
    if ARGS is not None and getattr(ARGS, "ranked_level", None):
        with RECORDS.mu, RECORDS.tx():
            srow = RECORDS.db.execute("SELECT * FROM seasons WHERE ended_at IS NULL").fetchone()
            if srow is not None:
                p = json.loads(srow["params"])
                if p.get("ranked_level") != ARGS.ranked_level:
                    log(f"ranked: season {srow['id']}'s gate: level {p.get('ranked_level')} -> {ARGS.ranked_level}")
                    p["ranked_level"] = ARGS.ranked_level
                    RECORDS.db.execute("UPDATE seasons SET params = ? WHERE id = ?",
                                       (json.dumps(p, sort_keys=True), srow["id"]))
    ranked_mem_load()


# ---- the ranked queue (RANKED.md 4) ----

def ranked_window(waited):
    """A searcher's window in mu points after WAITED s (RANKED.md 4.1): 6, + 3 every 15 s, None (unlimited) from 60."""
    if waited >= RANKED_WINDOW[3]:
        return None
    return RANKED_WINDOW[0] + RANKED_WINDOW[1] * int(waited // RANKED_WINDOW[2])


def ranked_plan(ladder, entries, now, mu, idle_others, online, last_opps, ai_fill):
    """The ranked queue's decision for LADDER at NOW (pure; queue_step runs it each second): ENTRIES [(account, joined
    monotonic)] searching it, MU(account) its mu, IDLE_OTHERS how many eligible riders are online and idle (not
    searching, racing or in a lobby; unlocked; no cooldown), ONLINE the eligible riders online, LAST_OPPS(account) its
    last Showoff opponents (newest first), AI_FILL the 60 s. Groups form around the longest-waiting rider; every pair
    within the smaller of the two windows. Race: 6 at once; 3+ after AI_FILL (AI filling to six); the early start (3+
    in the queue, nobody else eligible idle) after 15 s; 7-11 split into two even groups by mu, 12 into 6 + 6; fewer
    than 3 after 3 min: the unranked offer. A duo (two riders each other's ranked_mate: one ticket) is one unit: its
    riders land in the same group (a split keeps it whole), every other rider fits both, and a group with a duo needs
    4 humans to start (the user's answer of 2026-12-16). Showoff: a pair at once, not the same two more than 3 times
    in a row with 4+ eligible online. @return ([(group [accounts], why)], {account id: status})"""
    rem = sorted(entries, key=lambda e: e[1])
    starts, status = [], {}

    def fits(x, y):
        wx, wy = ranked_window(now - x[1]), ranked_window(now - y[1])
        lim = wy if wx is None else wx if wy is None else min(wx, wy)
        return lim is None or abs(mu(x[0]) - mu(y[0])) <= lim

    def ufits(u, v):                            # (units: a solo or a duo; every rider pair within its window)
        return all(fits(x, y) for x in u for y in v)

    def size(units):
        return sum(len(u) for u in units)

    def note(e, found, **kw):
        w = ranked_window(now - e[1])
        status[e[0].id] = dict({"found": found, "window": None if w is None else w, "early_start_in_ms": None,
                                "ai_fill_in_ms": -1, "unranked_offer": False}, **kw)
    if ladder == "showoff":
        while rem:
            a = rem.pop(0)
            mate = next((e for e in rem if fits(a, e) and not (
                online >= RANKED_REMATCH_ONLINE and len(last_opps(a[0])) >= RANKED_REMATCH
                and all(o == e[0].id for o in last_opps(a[0])[:RANKED_REMATCH]))), None)
            if mate is None:
                note(a, 1)
                continue
            rem.remove(mate)
            note(a, 2)
            note(mate, 2)
            starts.append(([a[0], mate[0]], "pair"))
        return starts, status
    early = len(entries) >= 3 and idle_others == 0
    units, of = [], {}                          # a duo (ranked_mate, both searching: one ticket) is one unit
    for e in rem:
        m = getattr(e[0], "ranked_mate", None)
        if m is not None and m.id in of:
            of[m.id].append(e)
        else:
            units.append([e])
            of[e[0].id] = units[-1]
    while units:
        group = [units[0]]
        for u in units[1:]:
            if size(group) + len(u) <= 12 and all(ufits(u, g) for g in group):
                group.append(u)
        units = [u for u in units if not any(u is g for g in group)]
        n = size(group)
        if n > 6:                               # two even groups by mu, a duo kept whole (each part at most 6)
            by = sorted(group, key=lambda u: (-sum(mu(e[0]) for e in u) / len(u), u[0][1]))
            k, top, low = (n + 1) // 2, [], []
            for u in by:
                (top if size(top) + len(u) <= k else low).append(u)
            parts = [top, low]
        else:
            parts = [group]
        for g in parts:
            riders = sorted((e for u in g for e in u), key=lambda e: e[1])
            m = len(riders)
            need = RANKED_DUO_MIN if any(len(u) == 2 for u in g) else RANKED_MIN_HUMANS["race"]
            waited = now - min(e[1] for e in riders)
            why = "six" if m == 6 else "ai_fill" if m >= need and waited >= ai_fill else \
                "early" if m >= need and early and waited >= RANKED_EARLY_S else None
            for e in riders:
                note(e, m, ai_fill_in_ms=max(0, int((ai_fill - waited) * 1000)) if m >= need else -1,
                     early_start_in_ms=max(0, int((RANKED_EARLY_S - waited) * 1000)) if early and m >= need
                     else None, unranked_offer=m == 2 and need == 3 and waited >= RANKED_OFFER_S)
            if why:
                starts.append(([e[0] for e in riders], why))
    return starts, status


def party_big(a):
    """Round S2 (SOCIAL.md 4.6): A is in a party of 3 or more (Quick Match and lobbies only)."""
    p = getattr(a, "party", None)
    return p is not None and p.size() >= 3


def ranked_eligible(a, now):
    """A rider who could search ranked now: signed in with its event stream, not banned, at the gate's level, no
    cooldown."""
    return a.events is not None and not a.banned and RM.levels.get(a.id, 1) >= ranked_gate() \
        and RM.cooldown.get(a.id, (0, ""))[0] <= now


def ranked_queue_ctx(ladder):
    """ranked_plan's inputs for LADDER now, from memory (under LOCK)."""
    entries = [(a, j) for a, j in S.queue if ladder in qladders(a)]   # (round MM: one of its picks)
    now = time.time()
    searching = {a.id for a, _ in S.queue}
    # round S1 (SOCIAL.md 3.3, Q-S13): an Appear offline rider isn't "online" (unless it searches); in_race: acc.race
    # stays set after a lobby's race and a vote it didn't take, so only the race's state says the rider is in one
    # round S2 (SOCIAL.md 4.6): a member of a party of 3 or more can't search ranked, so isn't eligible
    idle = sum(1 for a in S.accounts.values() if a.id not in searching and not in_race(a) and a.lobby is None
               and ranked_eligible(a, now) and not appear_offline(a) and not party_big(a))
    online = sum(1 for a in S.accounts.values() if ranked_eligible(a, now) and not party_big(a)
                 and (a.id in searching or not appear_offline(a)))
    return entries, (lambda a: RM.ratings.get((a.id, ladder), (RM.mu0, 0))[0]), idle, online, \
        (lambda a: RM.opps.get(a.id, []))


def ranked_queue_json(acc, lad=None):
    """queue.status for a ranked searcher (RANKED.md 4.1, 4.3): the ladder, its own rank, the window (in RP; null:
    unlimited), how many riders are found (never who: members stays empty), the AI fill's and the early start's
    countdowns, the unranked offer. Round MM: LAD one of its picks (None: the first)."""
    lad = lad or acc.queue_key[2]
    entries, mu, idle, online, opps = ranked_queue_ctx(lad)
    now = time.monotonic()
    _, status = ranked_plan(lad, entries, now, mu, idle, online, opps, ARGS.ai_fill)
    st = status.get(acc.id, {"found": 1, "window": RANKED_WINDOW[0], "early_start_in_ms": None, "ai_fill_in_ms": -1,
                             "unranked_offer": False})
    joined = next((j for a, j in S.queue if a is acc), now)
    w = st["window"]
    return {"state": "searching", "ticket": acc.ticket, "ranked": lad, "found": st["found"],
            "needed": RANKED_SIZE[lad], "elapsed_ms": int((now - joined) * 1000),
            "window": None if w is None else int(round(w * RANKED_PARAMS["rp_per_mu"])),
            "rank": ranked_rank_short(acc, lad), "ai_fill_in_ms": st["ai_fill_in_ms"] if lad == "race" else -1,
            "early_start_in_ms": st["early_start_in_ms"], "unranked_offer": st["unranked_offer"],
            "waiting_server": S.waiting, "members": [], "duo": getattr(acc, "ranked_mate", None) is not None}


def ranked_rank_short(acc, lad):
    """The searcher's own rank on LAD (the tile's): {state, label, rp, placement}, from the records."""
    if RECORDS is None:
        return None
    with RECORDS.mu:
        lv = RM.levels.get(acc.id, 1)
        j = ranked_ladder_state(RECORDS.db, acc.id, lad, None, lv)
    return {k: j[k] for k in ("state", "label", "rp", "placement")}


def ranked_search(acc, ladder):
    """POST /v1/queue {"ranked": LADDER} (RANKED.md 4.1): 403 locked below the gate, 409 cooldown (both ladders) with
    `until`, 503 when the records are off or the race server takes no ranked match (round R2's min_humans); else
    the search (the queue's key ("ranked", "", LADDER)). Round MM (HUB.md 57): LADDER may be a list (`picks`): one
    search on every ladder in it, the first match found taking the rider out of the others."""
    lads = [ladder] if isinstance(ladder, str) else list(ladder)
    for lad in lads:
        ranked_check(acc, lad)
    if not acc.ticket:
        acc.queue_keys = [("ranked", "", lad) for lad in lads]
        acc.ticket = S.next_ticket
        S.next_ticket += 1
        acc.unranked_ok = False
        acc.ranked_mate = None
        S.queue.append((acc, time.monotonic()))
        log(f"queue: {acc.name} searches ranked {' + '.join(lads)} ({len(S.queue)} searching)")
    return {"queue": queue_json(acc)}


def ranked_check(acc, ladder):
    """A ranked search's checks for ACC (ranked_search, ranked_search_group): 400 an unknown ladder, 503 ranked off
    or an old race server, 403 locked (below the gate, or banned), 409 cooldown with `until`."""
    if ladder not in LADDERS:
        raise Fail(400, "bad_request", "ranked: race or showoff.")
    if not getattr(ARGS, "ranked_queue", False):    # round MM: behind --ranked-queue (the user's merge, 2026-12-16)
        raise Fail(503, "no_ranked", "Ranked search is off on this service.")
    if RECORDS is None or RM.season is None:
        raise Fail(503, "no_ranked", "Ranked is off on this service.")
    if ARGS.exe and not server_keys().get("min_humans"):
        raise Fail(503, "no_ranked", "Ranked needs a newer race server.")
    lv = RM.levels.get(acc.id, 1)
    if acc.banned or lv < ranked_gate():
        raise Fail(403, "locked", f"Ranked opens at level {ranked_gate()}.", {"level": ranked_gate()})
    until = RM.cooldown.get(acc.id, (0, ""))[0]
    if until > time.time():
        raise Fail(409, "cooldown", "You left a ranked match: ranked opens again soon.", {"until": iso(until)})
    if not ranked_build_ok(acc.build):
        raise Fail(426, "old_build", "Ranked needs a newer game: update it.")


RANKED_MIN_BUILD = (0, 9, 0)                    # a client older than 0.9.0 can't show a ranked match's results


def ranked_build_ok(build):
    """A client build that can play ranked: one the service accepts (--builds) and, when its id starts with a
    version, 0.9.0 or later (an id without one, a dev build or a test's, passes)."""
    if ARGS is not None and ARGS.builds and ARGS.builds != "*" and build not in ARGS.builds.split(","):
        return False
    m = re.match(r"(\d+)\.(\d+)\.(\d+)", build or "")
    return m is None or tuple(int(x) for x in m.groups()) >= RANKED_MIN_BUILD


RANKED_PARTNER_WHY = {"locked": "is below ranked's level", "cooldown": "can't play ranked yet",
                      "old_build": "needs to update the game", "no_ranked": "can't play ranked"}


def ranked_check_partner(acc, ladder):
    """ranked_check for a duo's other rider: the refusal names the check (409 partner_locked, partner_cooldown,
    partner_build) but nothing of the partner's own (no level, no cooldown's end)."""
    try:
        ranked_check(acc, ladder)
    except Fail as f:
        word = {"old_build": "partner_build"}.get(f.word, "partner_" + f.word)
        raise Fail(409 if f.status != 503 else 503, word,
                   f"Your duo partner {RANKED_PARTNER_WHY.get(f.word, 'can not play ranked now')}.")


def ranked_duo_rp(acc, ladder="race"):
    """The rank points a duo's closeness compares (RANKED.md 4.1, the user's answer of 2026-12-16): a placed rider's
    RP; a rider in placement, or with no match yet, the RP placement would give now (round(min(1200, target(mu -
    sigma / 2))): 3.4's formula on the rider's rating so far; a new rider's 583, Silver)."""
    rp = RM.rp.get((acc.id, ladder))
    if rp is not None:
        return rp
    p = RM.params.get(ladder) or season_params(None, ladder)
    mu, sigma = RM.ratings.get((acc.id, ladder), (p["mu0"], p["sigma0"]))
    return int(round(min(p["place_cap"], rp_target(mu, sigma, p, p["place_k"]))))


def ranked_duo_limit():
    return int(getattr(ARGS, "ranked_duo_rp", None) or RANKED_DUO_RP)


def ranked_search_group(accs, ladder):
    """The ranked queue's group entry (RANKED.md 4.1 as the user widened it on 2026-12-16; SOCIAL.md 4.6's party step
    calls it with the party's riders): one ticket for 1 or 2 riders. Showoff: solo only (400 solo_only). A duo (Race):
    the first rider passes ranked_check, the other ranked_check_partner (partner_locked, partner_cooldown,
    partner_build: nothing of the partner's own), neither is searching, racing or in a lobby (busy, partner_busy),
    and their rank points (ranked_duo_rp) are at most --ranked-duo-rp apart, a fixed limit that never widens with the
    search (409 too_far with `limit`; the gap only in the hub's log). The two always land in the same match, and a
    match with a duo needs 4 humans (to start, early or not, and at the go: the race server's min_humans); no unranked
    offer. If either leaves the search (or the service), the whole entry leaves (ranked_duo_split).
    @return the first rider's {"queue": ...}"""
    if len(accs) == 1:
        return ranked_search(accs[0], ladder)
    if len(accs) != 2 or accs[0] is accs[1]:
        raise Fail(400, "bad_request", "A ranked group is one rider or a duo.")
    if ladder not in ("race", ["race"]):        # (round MM: picks, a list: a duo's is Race alone)
        raise Fail(400, "solo_only", "Ranked Showoff is 1v1: solo only.")
    ladder = "race"
    ranked_check(accs[0], ladder)
    ranked_check_partner(accs[1], ladder)
    if accs[0].ticket or in_race(accs[0]) or accs[0].lobby is not None:     # (round S1: in_race)
        raise Fail(409, "busy", "Leave your search, race or lobby first.")
    if accs[1].ticket or in_race(accs[1]) or accs[1].lobby is not None:
        raise Fail(409, "partner_busy", "Your duo partner is searching, racing or in a lobby.")
    gap, lim = abs(ranked_duo_rp(accs[0]) - ranked_duo_rp(accs[1])), ranked_duo_limit()
    if gap > lim:
        log(f"queue: {accs[0].name} and {accs[1].name}: no ranked duo ({gap} RP apart, the limit {lim})")
        raise Fail(409, "too_far", f"Too far apart in rank to queue together (at most {lim} RP apart).",
                   {"limit": lim})
    ticket, now = S.next_ticket, time.monotonic()
    S.next_ticket += 1
    for a, b in (accs, accs[::-1]):
        a.queue_key, a.ticket, a.unranked_ok, a.ranked_mate = ("ranked", "", ladder), ticket, False, b
        S.queue.append((a, now))
    log(f"queue: {accs[0].name} and {accs[1].name} search ranked {ladder} as a duo ({len(S.queue)} searching)")
    S.push(accs[1], "queue.status", {"queue": queue_json(accs[1])})
    return {"queue": queue_json(accs[0])}


def ranked_unranked_yes(acc):
    """POST /v1/queue/unranked (RANKED.md 4.1): the searcher takes the offer "Race unranked with them?" (two riders
    after 3 min): when both have, a Quick Match race of the two (AI filling, unranked) starts."""
    if not acc.ticket or "race" not in qladders(acc):     # (round MM: Race among its picks)
        raise Fail(409, "not_allowed", "No ranked Race search.")
    entries, mu, idle, online, opps = ranked_queue_ctx("race")
    _, status = ranked_plan("race", entries, time.monotonic(), mu, idle, online, opps, ARGS.ai_fill)
    if not status.get(acc.id, {}).get("unranked_offer"):
        raise Fail(409, "not_allowed", "No offer to race unranked.")
    acc.unranked_ok = True
    mates = [a for a, _ in entries if a is not acc and status.get(a.id, {}).get("unranked_offer")]
    if mates and all(getattr(a, "unranked_ok", False) for a in mates[:1]):
        group = [acc, mates[0]]
        S.queue[:] = [e for e in S.queue if e[0] not in group]
        for a in group:
            a.ticket = None
            S.push(a, "queue.status", {"queue": dict(queue_json(a), state="found")})
        log(f"queue: {group[0].name} and {group[1].name} race unranked (the ranked offer)")
        start_race(group, RANKED_RNG.choice(POOL), None, rules_default("race", ""))
    return {"queue": queue_json(acc)}


def ranked_pool(group, ladder, event=None):
    """The courses a ranked match of GROUP may take (RANKED.md 4.1, 4.2): the season's pool (Race: SSX 3's 8 race
    courses; Showoff: EVENT's 3 courses) less the last 2 ranked courses on LADDER of every rider in it; all of them if
    that leaves none. No Track Packs courses in the alpha season (Q-R10)."""
    base = list(RANKED_RACE_POOL) if ladder == "race" else list(EVENT_LOCATIONS[event])
    avoid = set()
    for a in group:
        avoid.update(RM.recent.get((a.id, ladder), []))
    return [loc for loc in base if loc not in avoid] or base


def ranked_start(group, ladder, why, entries):
    """A ranked match of GROUP (RANKED.md 4.1, 4.2): the course from the season's pool (Race: SSX 3's 8 race courses;
    Showoff: an event at random, then one of its courses), leaving out the last 2 ranked courses of every rider in it
    (any if that leaves none); Quick Match's rules; the race marked ranked with its minimum humans."""
    if ladder == "race":
        loc = RANKED_RNG.choice(ranked_pool(group, ladder))
        track, rules = {"pack": -1, "location": loc, "engine": "", "title": COURSE_TITLES[loc], "mode": 0}, \
            rules_default("race", "")
    else:
        event = RANKED_RNG.choice(RANKED_SHOWOFF_EVENTS)
        loc = RANKED_RNG.choice(ranked_pool(group, ladder, event))
        track = {"pack": -1, "location": loc, "engine": "", "title": COURSE_TITLES[loc],
                 "mode": EVENT_CODES[event][0], "format": "showoff"}
        rules = rules_default(event, "showoff")
    log(f"ranked {ladder} ({why}): {', '.join(a.name for a in group)} on {track['title']}"
        + (f" + {6 - len(group)} AI" if ladder == "race" else "")
        + "".join(f"; a duo: {a.name} and {a.ranked_mate.name}" for a in group if getattr(a, "ranked_mate", None)
                  is not None and a.ranked_mate in group and a.id < a.ranked_mate.id))
    ids = {a.id for a in group}
    duos = sorted({tuple(sorted((a.id, a.ranked_mate.id))) for a in group
                   if getattr(a, "ranked_mate", None) is not None and a.ranked_mate.id in ids})
    r = start_race(group, track, None, rules, ranked=ladder, duos=duos)
    r.joined = {a.id: j for a, j in entries if a in group}
    r.keys = {a.id: list(qkeys(a)) for a in group}     # round MM: a call-off puts each back in all its picks
    return r


def ranked_duo_split():
    """A duo is one queue entry (the user's answer of 2026-12-16; SOCIAL.md S2's parties): when one of its riders
    left the search (cancelled, another search, signed out, gone), the other leaves it too and is told (queue.status
    idle with `reason` duo_left and a message); it may search again alone. Under LOCK. @return the riders it took out"""
    tickets = {a.id: a.ticket for a, _ in S.queue}
    out = [a for a, _ in S.queue if getattr(a, "ranked_mate", None) is not None
           and tickets.get(a.ranked_mate.id) != a.ticket]
    for a in out:
        S.queue[:] = [e for e in S.queue if e[0] is not a]
        log(f"queue: {a.name}'s duo partner left the ranked search: the duo's search ends")
        a.ticket, a.ranked_mate = None, None
        S.push(a, "queue.status", {"queue": dict(queue_json(a), state="idle", reason="duo_left",
                                                 message="Your duo partner left the search. Search again alone, "
                                                         "or as a duo when both are ready.")})
    return out


def ranked_step():
    """queue_step's ranked part (under LOCK): a duo whose partner left ends its search (ranked_duo_split); each
    ladder's plan; each group that starts leaves the queue (found) and its match starts (a start that fails: the
    group is told and idle, as Quick Match's)."""
    ranked_duo_split()
    for lad in LADDERS:
        entries, mu, idle, online, opps = ranked_queue_ctx(lad)
        if not entries:
            continue
        starts, _ = ranked_plan(lad, entries, time.monotonic(), mu, idle, online, opps, ARGS.ai_fill)
        for group, why in starts:
            S.queue[:] = [e for e in S.queue if e[0] not in group]
            for a in group:
                a.ticket = None
                S.push(a, "queue.status", {"queue": dict(queue_json(a), state="found", ranked=lad,
                                                         found=len(group), pick={"ranked": lad})})
            try:
                ranked_start(group, lad, why, entries)
            except Fail as f:
                log(f"ranked {lad}: not started: {f.message}")
                for a in group:
                    a.race = None
                    S.push(a, "queue.status", {"queue": dict(queue_json(a), state="idle")})


# ---- the reads: the profile's ranks, the ladder (RANKED.md 6.2) ----

def placement_need(db, aid, p, row):
    """The placement matches a rider needs on ROW's ladder in its season (RANKED.md 3.3): the season's placement, or
    its placement_reset for a rider placed in the season it carried from (round R5A: shared with the profile's
    recent matches)."""
    if row["carried_from"]:
        c = db.execute("SELECT placed FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                       (aid, row["ladder"], row["carried_from"])).fetchone()
        if c is not None and c[0]:
            return p["placement_reset"]
    return p["placement"]


def ranked_season_row(db, season=None):
    """The season SEASON (None: the open one); 404 for an unknown id."""
    if season:
        srow = db.execute("SELECT * FROM seasons WHERE id = ?", (season,)).fetchone()
        if srow is None:
            raise Fail(404, "not_found", "No such season.")
        return srow
    return db.execute("SELECT * FROM seasons WHERE ended_at IS NULL ORDER BY started_at DESC LIMIT 1").fetchone()


def ranked_season_json(db, srow):
    counts = {r[0]: r[1] for r in db.execute("SELECT ladder, COUNT(*) FROM ratings WHERE season = ? AND placed = 1 "
                                             "GROUP BY ladder", (srow["id"],))}
    return {"id": srow["id"], "label": srow["label"], "current": srow["ended_at"] is None,
            "riders": {"race": counts.get("race", 0), "showoff": counts.get("showoff", 0)},
            # round R4: the season's ranked gate (the website's "Ranked opens at level 5")
            "ranked_level": int(season_params(srow["params"]).get("ranked_level") or RANKED_GATE)}


def ranked_champions(db, lad, srow, p, hidden=frozenset()):
    """The season's Champions on LAD past the gate, by RP (their numbers: #1, #2 ...), leaving out HIDDEN (banned or
    deleted accounts). @return [account id]"""
    rows = db.execute("SELECT * FROM ratings WHERE season = ? AND ladder = ? AND placed = 1 AND rp >= ? ORDER BY rp "
                      "DESC, peak_at, account_id", (srow["id"], lad, p["champion_rp"])).fetchall()
    return [r["account_id"] for r in rows if r["account_id"] not in hidden and gate_open(r, p)]


def ranked_ladder_state(db, aid, lad, srow, level, hidden=frozenset()):
    """One ladder's block of the profile (RANKED.md 6.2): state locked (below the gate), unranked (no match this
    season), placement or ranked, the rank's fields null until placed; champion_gate while the RP is at Champion's and
    the gate closed (the label then Diamond I)."""
    srow = srow if srow is not None else ranked_season_row(db)
    out = {"state": "locked" if level < ranked_gate() else "unranked", "placement": None, "matches": 0, "wins": 0,
           "tier": None, "division": None, "label": None, "rp": None, "in_division": None, "champion_place": None,
           "champion_gate": None, "peak": None}
    if srow is None:
        return out
    p = season_params(srow["params"], lad)
    r = db.execute("SELECT * FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                   (aid, lad, srow["id"])).fetchone()
    if r is None or (r["matches"] == 0 and not r["placed"]):
        return out
    need = placement_need(db, aid, p, {"ladder": lad, "carried_from": srow["carried_from"]})
    out.update(matches=r["matches"], wins=r["wins"], placement={"played": min(r["matches"], need), "of": need})
    if out["state"] == "locked":
        return out
    if not r["placed"]:
        out["state"] = "placement"
        return out
    g = gate_open(r, p)
    rp = r["rp"]
    champ = rp >= p["champion_rp"] and g
    lab = rank_label(rp, p, g)
    out.update(state="ranked", label=lab, rp=rp, tier="champion" if champ else lab.split()[0].lower(),
               division=None if champ else ("III", "II", "I").index(lab.split()[1]) * -1 + 3,
               in_division=rp - p["champion_rp"] if champ else 100 if rp >= p["champion_rp"] else rp % 100)
    if champ:
        ch = ranked_champions(db, lad, srow, p, hidden)
        out["champion_place"] = ch.index(aid) + 1 if aid in ch else None
    elif rp >= p["champion_rp"]:
        out["champion_gate"] = {"opponents": r["opponents"], "of": p["gate_opponents"], "matches": r["matches"],
                                "matches_of": p["gate_matches"]}
    if r["peak_rp"] is not None:
        out["peak"] = {"label": rank_label(r["peak_rp"], p, g), "rp": r["peak_rp"], "at": iso(r["peak_at"])}
    return out


def ranked_block(db, acc, level, season):
    """The profile's ranks (RANKED.md 6.2): the season (the open one, or SEASON), each ladder's block
    (ranked_ladder_state) and the season history (every season the rider has a rating in: the final rank of a closed
    one, the peak). A banned rider: null. Under RECORDS.mu (the caller's)."""
    if acc.banned:
        return None
    srow = ranked_season_row(db, season)
    sj = ranked_season_json(db, srow) if srow is not None else None
    hidden = frozenset(a.id for a in list(S.accounts.values()) if a.banned)
    out = {"season": sj, "race": ranked_ladder_state(db, acc.id, "race", srow, level, hidden),
           "showoff": ranked_ladder_state(db, acc.id, "showoff", srow, level, hidden), "seasons": []}
    mine = {}
    for r in db.execute("SELECT * FROM ratings WHERE account_id = ?", (acc.id,)):
        mine[(r["season"], r["ladder"])] = r
    for s in db.execute("SELECT * FROM seasons ORDER BY started_at"):
        if s["ended_at"] is not None and not any((s["id"], lad) in mine for lad in LADDERS) and (
                srow is None or s["id"] != srow["id"]):
            continue
        item = {"id": s["id"], "label": s["label"], "current": s["ended_at"] is None}
        for lad in LADDERS:
            r, p = mine.get((s["id"], lad)), season_params(s["params"], lad)
            g = r is not None and gate_open(r, p)
            item[lad] = {"final": rank_label(r["rp"], p, g) if r is not None and r["placed"] and s["ended_at"]
                         is not None else None,
                         "peak": rank_label(r["peak_rp"], p, g) if r is not None and r["peak_rp"] is not None else None}
        out["seasons"].append(item)
    return out


def ranked_ladder_json(ladder, season=None, viewer=None, page=1, limit=50, around=None):
    """GET /v1/ranked/{ladder} and its internal mirror (RANKED.md 6.2): the season's placed riders by RP, Champion
    first and numbered (a rider at Champion's RP behind a closed gate listed as Diamond I, below them); banned and
    deleted accounts left out; VIEWER's row `you`; AROUND (an account id) its row with two above and two below; `few`
    under 10 placed riders ("ranks among N riders"); round R4: `seasons`, every season oldest first (the website's
    season chips). Never an account id."""
    if ladder not in LADDERS:
        raise Fail(404, "not_found", "No such ladder.")
    with LOCK:
        names = {a.id: a.name for a in list(S.accounts.values()) if not a.banned}
    with RECORDS.mu:
        db = RECORDS.db
        srow = ranked_season_row(db, season)
        if srow is None:
            raise Fail(404, "not_found", "No ranked season.")
        p = season_params(srow["params"], ladder)
        sj = ranked_season_json(db, srow)
        seasons = [{"id": s["id"], "label": s["label"], "current": s["ended_at"] is None}
                   for s in db.execute("SELECT id, label, ended_at FROM seasons ORDER BY started_at")]
        rows = [r for r in db.execute("SELECT * FROM ratings WHERE season = ? AND ladder = ? AND placed = 1",
                                      (srow["id"], ladder)) if r["account_id"] in names]
    shown = [(r, gate_open(r, p)) for r in rows]
    shown.sort(key=lambda x: (-(x[0]["rp"] if x[1] or x[0]["rp"] < p["champion_rp"] else p["champion_rp"] - 1),
                              -x[0]["rp"], x[0]["peak_at"] or 0, x[0]["account_id"]))
    out_rows, champ = [], 0
    for k, (r, g) in enumerate(shown):
        lab = rank_label(r["rp"], p, g)
        champ += lab == "Champion"
        out_rows.append({"place": k + 1, "name": names[r["account_id"]], "deleted": False,
                         "label": f"Champion #{champ}" if lab == "Champion" else lab, "rp": r["rp"],
                         "matches": r["matches"], "wins": r["wins"], "you": r["account_id"] == viewer})
    ids = [r["account_id"] for r, _ in shown]
    first = (page - 1) * limit
    out = {"ladder": ladder, "season": sj, "total": len(out_rows), "page": page, "limit": limit,
           "rows": out_rows[first:first + limit], "few": len(out_rows) < RANKED_FEW, "around": None,
           "seasons": seasons}
    if around is not None:
        k = ids.index(around) if around in ids else None
        out["around"] = [] if k is None else out_rows[max(0, k - 2):k + 3]
    return out


def ranked_paging(arg):
    try:
        page, limit = int(arg("page", "1") or 1), int(arg("limit", "50") or 50)
    except ValueError:
        raise Fail(400, "bad_request", "page and limit: numbers.")
    if page < 1 or not 1 <= limit <= 100:
        raise Fail(400, "bad_request", "page from 1, limit 1-100.")
    return page, limit


# ---- moderation: void, replay, repeats (RANKED.md 7.5) ----

def ranked_void(run_key, account, actor, reason, undo=False):
    """Voids a match (ACCOUNT 0: no rating and no XP for anyone in it; ACCOUNT N: that rider's XP only), or undoes
    a void (UNDO: undone_at), logged in mod_log with ACTOR and REASON: the XP events' `voided` again for that race, the
    riders' levels and unlocks derived again, and a replay of the race's ladder season (a whole ranked match). Under
    LOCK (the caller's). @return ({void}, changed, the season replayed or None); 404 for an unknown race."""
    rec, now = RECORDS, time.time()
    kind = "xp" if account else "match"
    with rec.mu:
        db = rec.db
        race = db.execute("SELECT * FROM races WHERE run_key = ?", (run_key,)).fetchone()
        if race is None:
            raise Fail(404, "not_found", "No such race.")
        old = db.execute("SELECT * FROM voids WHERE run_key = ? AND account_id = ? AND kind = ?",
                         (run_key, account, kind)).fetchone()
    active = old is not None and old["undone_at"] is None
    changed = active if undo else not active
    season = None
    if changed:
        with rec.mu, rec.tx():
            db = rec.db
            if undo:
                db.execute("UPDATE voids SET undone_at = ? WHERE run_key = ? AND account_id = ? AND kind = ?",
                           (now, run_key, account, kind))
            else:
                db.execute("INSERT OR REPLACE INTO voids VALUES (?, ?, ?, ?, ?, ?, NULL)",
                           (run_key, account, kind, now, actor, reason))
            db.execute("INSERT INTO mod_log (at, actor, action, target, reason, runs) VALUES (?, ?, ?, ?, ?, 0)",
                       (now, actor, "unvoid" if undo else "void", run_key + (f" account {account}" if account
                                                                              else ""), reason))
            whole, one = xp_voids(db)
            aids = {r[0] for r in db.execute("SELECT DISTINCT account_id FROM xp_events WHERE run_key = ?",
                                             (run_key,))}
            for aid in aids:
                db.execute("UPDATE xp_events SET voided = ? WHERE run_key = ? AND account_id = ?",
                           (int(run_key in whole or (run_key, aid) in one), run_key, aid))
            for aid in sorted(aids):
                level_write(db, aid, now, live=False)
        if kind == "match" and race["ranked"] and race["season"]:
            season = race["season"]
            ranked_replay(rec, season, say=lambda s: None)
        ranked_mem_load()
        log(f"ranked: {'unvoid' if undo else 'void'} {run_key}" + (f" (account {account}'s XP)" if account else "")
            + f" by {actor}: {reason}" + (f"; season {season} replayed" if season else ""))
    with rec.mu:
        v = rec.db.execute("SELECT * FROM voids WHERE run_key = ? AND account_id = ? AND kind = ?",
                           (run_key, account, kind)).fetchone()
    vj = None if v is None else {"run_key": v["run_key"], "account": v["account_id"] or None, "kind": v["kind"],
                                 "at": iso(v["at"]), "actor": v["actor"], "reason": v["reason"],
                                 "undone_at": iso(v["undone_at"])}
    return vj, changed, season


def ranked_repeats(n=RANKED_REPEATS, season=None):
    """`ranked repeats [N]` (RANKED.md 3.6, 7.5): the groups (the same rated riders) whose rated matches ended in the
    same order N or more times in a row in the season, a list to look at. @return [(ladder, [account ids in order],
    longest run, its last match's time)]"""
    out = []
    with RECORDS.mu:
        db = RECORDS.db
        srow = ranked_season_row(db, season)
        if srow is None:
            return out
        voided = ranked_voided(db)
        runs = {}
        for kind, r in ranked_inputs(db, srow["id"]):
            if kind != "match" or r["run_key"] in voided:
                continue
            riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (r["run_key"],)).fetchall()
            order = ranked_order(r["ranked"], riders)
            key = (r["ranked"], frozenset(o[0] for o in order))
            seq = tuple(sorted((o[2], o[0]) for o in order))
            cur = runs.get(key)
            if cur is not None and cur[0] == seq:
                runs[key] = (seq, cur[1] + 1, max(cur[2], cur[1] + 1), r["ended_at"])
            else:
                runs[key] = (seq, 1, max(1, cur[2] if cur else 1), r["ended_at"])
    for (lad, _), (seq, _, best, at) in sorted(runs.items(), key=lambda kv: (kv[0][0], -kv[1][2])):
        if best >= n:
            out.append((lad, [a for _, a in seq], best, at))
    return out


def adm_ranked(w, rest):
    """The admin's `ranked` command (RANKED.md 7.5): void RUN_KEY REASON [--account N], unvoid RUN_KEY [--account N]
    REASON, void-account WHO SEASON REASON, replay SEASON [--dry-run], repeats [N], show WHO."""
    if RECORDS is None:
        return "ranked: the records are off"
    sub = w[0] if w else "help"
    acct = 0
    if "--account" in w:
        k = w.index("--account")
        try:
            acct = int(w[k + 1])
        except (IndexError, ValueError):
            return "ranked: --account N (an account id)"
        w = w[:k] + w[k + 2:]
    try:
        if sub in ("void", "unvoid") and len(w) >= 3:
            v, changed, season = ranked_void(w[1], acct, "admin", " ".join(w[2:])[:200], undo=sub == "unvoid")
            return f"ranked {sub} {w[1]}: " + ("done" if changed else "no change") + (
                f"; season {season} replayed" if season else "")
        if sub == "void-account" and len(w) >= 4:
            who = find_accounts(w[1])
            if len(who) != 1:
                return f"ranked void-account: {len(who)} accounts match {w[1]!r}"
            with RECORDS.mu:
                keys = [r[0] for r in RECORDS.db.execute(
                    "SELECT DISTINCT r.run_key FROM races r JOIN race_riders rr USING (run_key) WHERE r.season = ? AND "
                    "r.ranked IS NOT NULL AND rr.account_id = ? ORDER BY r.ended_at", (w[2], who[0].id))]
            n = sum(ranked_void(k, 0, "admin", " ".join(w[3:])[:200])[1] for k in keys)
            return f"ranked void-account {who[0].name}: {n} of {len(keys)} match(es) voided in {w[2]}"
        if sub == "replay" and len(w) >= 2:
            lines = []
            n = ranked_replay(RECORDS, w[1], dry_run="--dry-run" in w, say=lines.append,
                              names={a.id: a.name for a in S.accounts.values()})
            if n >= 0 and "--dry-run" not in w:
                ranked_mem_load()
            return "\n".join(lines)
        if sub == "repeats":
            n = int(w[1]) if len(w) > 1 else RANKED_REPEATS
            got = ranked_repeats(n)
            names = {a.id: a.name for a in S.accounts.values()}
            return f"ranked repeats ({n} or more in a row): {len(got)}\n" + "\n".join(
                f"  {lad}: {' > '.join(names.get(a, f'account {a}') for a in order)}: {best} in a row (last {iso(at)})"
                for lad, order, best, at in got)
        if sub == "show" and len(w) >= 2:
            who = find_accounts(w[1])
            if len(who) != 1:
                return f"ranked show: {len(who)} accounts match {w[1]!r}"
            with RECORDS.mu:
                rows = RECORDS.db.execute("SELECT * FROM ratings WHERE account_id = ? ORDER BY season, ladder",
                                          (who[0].id,)).fetchall()
            cd = RM.cooldown.get(who[0].id)
            return f"ranked {who[0].name}:" + "".join(
                f"\n  {r['season']} {r['ladder']}: mu {r['mu']:.2f} sigma {r['sigma']:.2f} rp {r['rp']} "
                f"{'placed' if r['placed'] else 'placement'} {r['matches']} matches, {r['wins']} wins, "
                f"{r['opponents']} opponents" for r in rows) + (f"\n  cooldown until {iso(cd[0])} ({cd[1]})"
                                                                 if cd and cd[0] > time.time() else "")
    except Fail as f:
        return f"ranked {sub}: {f.message}"
    except ValueError as e:
        return f"ranked {sub}: {e}"
    return ("ranked: void RUN_KEY REASON [--account N] | unvoid RUN_KEY REASON [--account N] | void-account WHO "
            "SEASON REASON | replay SEASON [--dry-run] | repeats [N] | show WHO")


ADMIN_COMMANDS["ranked"] = adm_ranked


def ranked_self_test():  # noqa: C901
    """Round R2 (RANKED.md section 8's R2 row): ranked on temporary files, made-up riders only. The maths against
    openskill.py's README (2v2, Plackett-Luce), hand values (1v1), round RR's independent Bradley-Terry vector with a
    tie, 3.3's worked examples and (when it sits beside this file) ranked_sim.py's own play over a season; the queue
    (windows widening, pairwise, 6 at once, 3 after 60 s, the early start, 2 never and the unranked offer, 7 split 4 +
    3, 12 as 6 + 6, Showoff's rematch cap, the pool's exclusions, the gate, a cooldown on the other ladder, an old race
    server); live ranked races from made-up server logs (placement, the bot's share at 29 s and 31 s, a no-show in a
    4-human Race: it runs, 3 rated, the no-show's cooldown and -20; a 3-human Race and a Showoff called off, the others
    back at the front of the queue; Showoff's win, leaver and draw); race.results' ranked / ladder; a replay equal to
    the live ratings; a void that survives a replay (and its undo); an XP-only void; a deleted rider's opponents
    unchanged by a replay; the profile's ranks, the ladder and the internal mirror; `ranked repeats`; seasons (new:
    the soft reset and placement 3; carry; ?season=); Champion's gate in a 3-rider ladder; a made-up season through
    hub_bots.py on loopback (a stand-in race server deciding the places)."""
    global S, RECORDS, MATCH_FOUND_S, SERVER_KEYS, RANKED_WINDOW
    import io
    import types
    S = State()
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.test_force_event = None, "", "", False, None
    rate, ARGS.rate = ARGS.rate, (1000.0, 1000.0)
    crash, ARGS.crash_dir = ARGS.crash_dir, ""
    saved = (ARGS.exe, ARGS.runs, ARGS.ranked_level, ARGS.ranked_season, ARGS.ai_fill, dict(SERVER_KEYS),
             MATCH_FOUND_S, Race.launch, RANKED_WINDOW)
    tmp = tempfile.mkdtemp(prefix="ssx3_ranked_test_")
    out, real, real_time = io.StringIO(), sys.stdout, time.time
    clock = [float(FIXTURE_T0)]
    fails = []
    P0 = dict(RANKED_PARAMS)

    def check(what, cond):
        if not cond:
            fails.append(what)

    def near(a, b, tol=1e-9):
        return abs(a - b) <= tol

    accs = []
    for i, name in enumerate(["Rank_A", "Rank_B", "Rank_C", "Rank_D", "Rank_E", "Rank_F"]):
        a = Account(9300001 + i, name, "email")
        a.name_set, a.created = True, clock[0]
        S.accounts[a.id] = a
        accs.append(a)
    A, B, C, D, E, F = accs
    build = "[build] ALPHA 0.9.0 (0123abcd), build id 0.9.0-alpha+0123abcd\n"

    def cross(slot, tick, bot=False):
        return (f"[net] server: slot {slot} crossed the finish line at race tick {tick} "
                f"(the {'bot' if bot else 'player'} driving; the bot drove {900 if bot else 0} ticks)\n")

    def riding(rows):
        return ("[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 9000, "
                "the race's end: " + "; ".join(f"{s}: {r}, {b}, {i}, {e}" for s, r, b, i, e in rows) + "\n")

    def standings(rows):
        return ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{s}: place {p}, score {v}{'' if fin else ' (did not finish)'}" for s, p, v, fin in rows) + "\n"
            + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s, *_ in rows) + "\n")

    def no_show(slot, left=False):
        return (f"[net] server: slot {slot}: no player at the go, a no-show "
                f"({'it left its loading screen' if left else 'none connected'})\n")

    def race_log(h, order, bot=None, finished=None, ns=()):
        """A Race's log: H humans (slots 0 .. H-1), ORDER the slots by finish (humans and AI), BOT {slot: bot ms},
        FINISHED (default all), NS the no-shows' slots."""
        n = len(order)
        place = {s: k + 1 for k, s in enumerate(order)}
        fin = set(order) if finished is None else set(finished)
        bot = bot or {}
        text = "".join(no_show(s) for s in ns)
        text += "".join(cross(s, 7000 + 100 * place[s], s in ns) for s in order if s in fin)
        text += riding([(s, 0 if s in ns else 200000, 179500 if s in ns else bot.get(s, 0), 0, int(s in ns))
                        for s in range(h)])
        text += standings([(s, place[s], 7000 + 100 * place[s], s in fin) for s in range(n)])
        return text

    def run(humans, loc, text, ranked="race", called=False, mode=0, minutes=5, joined=None, fmt=None, duos=()):
        track = {"pack": -1, "location": loc, "engine": "", "title": f"loc {loc}", "mode": mode}
        if fmt:
            track["format"] = fmt
        rules = rules_default(track_event(track), fmt or "") if ranked == "showoff" else rules_default("race", "")
        r = Race(humans, track, None, rules, ranked, duos)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write(build + text)
        r.proc = types.SimpleNamespace(poll=lambda: CALLED_OFF_EXIT) if called else None
        r.joined = dict(joined or {})
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        clock[0] += minutes * 60
        r.finish()
        clock[0] += 60
        got = {}
        for a in humans:
            while not a.events.empty():
                kind, data = a.events.get()
                if kind == "race.results":
                    got[a.id] = data["results"]
            a.events = None
        return r, got

    def ev(r):
        with RECORDS.mu:
            return {x["account_id"]: dict(x) for x in RECORDS.db.execute(
                "SELECT * FROM rating_events WHERE run_key = ?", (r.run_key,))}

    def rating(acc, lad="race", season="alpha"):
        with RECORDS.mu:
            x = RECORDS.db.execute("SELECT * FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                                   (acc.id, lad, season)).fetchone()
        return dict(x) if x else None

    def snap(season="alpha"):
        with RECORDS.mu:
            rs = sorted(tuple(x) for x in RECORDS.db.execute("SELECT * FROM ratings WHERE season = ?", (season,)))
            es = sorted(tuple(x)[1:] for x in RECORDS.db.execute(
                "SELECT * FROM rating_events WHERE season = ?", (season,)))
        return rs, es

    def row_of(res, acc):
        return next((x for x in res.get("riders", []) if x.get("id") == acc.id), {})

    sys.stdout = out
    time.time = lambda: clock[0]
    try:
        # 1. the maths (ranked_sim.py's self-test values)
        p = dict(P0, model="pl")
        (w1, _), (l1, _) = wl_rate_teams([[(25.0, 25 / 3), (25.0, 25 / 3)], [(25.0, 25 / 3), (25.0, 25 / 3)]],
                                         [1, 2], p, tau=25 / 300)
        check("openskill README 2v2 (Plackett-Luce): winner mu, loser mu, sigma", near(w1[0], 26.964294621803063)
              and near(l1[0], 23.035705378196937) and near(w1[1], 8.177962604389991))
        s0, b0 = 25 / 3, 25 / 6
        c = math.sqrt(2.0 * (s0 ** 2 + b0 ** 2))
        a1, b1 = wl_rate([(25.0, s0), (25.0, s0)], [1, 2], p, tau=0.0)
        check("1v1 by hand", near(a1[0], 25 + 0.5 * s0 ** 2 / c) and near(b1[0], 25 - 0.5 * s0 ** 2 / c)
              and near(a1[1], s0 * math.sqrt(1.0 - 0.25 * s0 ** 2 / c ** 2 * s0 / c)))
        pb = dict(P0, tau=0.0)
        t2 = wl_rate([(25.0, s0), (25.0, s0)], [1, 2], pb)
        t3 = wl_rate([(25.0, s0)] * 3, [1, 2, 3], pb)
        t4 = wl_rate([(25.0, s0)] * 4, [1, 2, 3, 3], pb)
        check("Bradley-Terry by hand: 1v1 = Plackett-Luce's, 3 riders zero-sum with 2nd unchanged, tied DNFs equal",
              near(t2[0][0], 25 + s0 ** 2 / c * 0.5) and near(t2[1][1], b1[1]) and near(sum(m for m, _ in t3), 75)
              and near(t3[1][0], 25.0) and near(t4[2][0], t4[3][0]))
        want = [(30.94365796832646, 4.662736447096922), (25.898798873906117, 6.780943955229222),
                (22.678977193582856, 2.9586644385504624), (29.19463641772682, 1.80431292042111)]
        got = wl_rate([(27.0, 5.0), (25.0, s0), (22.0, 3.0), (30.0, 1.8)], [1, 2, 2, 4], dict(P0))
        check("Bradley-Terry, 4 riders with a tie (round RR's independent vector, 1e-12)",
              all(near(g[0], w[0], 1e-12) and near(g[1], w[1], 1e-12) for g, w in zip(got, want)))
        check("place scores, target, labels", near(place_scores([1, 2, 3, 4, 5, 6])[1], 0.6)
              and near(place_scores([1, 2, 2])[1], -0.5) and near(rp_target(25.0, 0.0, P0), 750.0)
              and [rank_label(v, P0) for v in (0, 750, 1499, 1500)] == ["Bronze III", "Gold II", "Diamond I",
                                                                        "Champion"]
              and rank_label(1600, P0, gate_open({"opponents": 2, "matches": 30}, P0)) == "Diamond I"
              and rank_label(1600, P0, gate_open({"opponents": 8, "matches": 30}, P0)) == "Champion")

        def example(mus, gap=0.0):
            rat = [(m, 3.0) for m in mus]
            e = expected_scores(rat, P0)
            cells = []
            for place in range(1, len(mus) + 1):
                others = [r for r in range(1, len(mus) + 1) if r != place]
                ranks = [place] + others
                t = rp_target(mus[0], 3.0, P0)
                cells.append(rp_points(t - gap, place_scores(ranks)[0], e[0], len(mus), t, P0, place == 1,
                                       place == len(mus))[0])
            return cells
        check("3.3's worked examples", example([25.0] * 3) == [20, 0, -20] and example([25.0] * 4) == [22, 7, -7, -22]
              and example([25.0] * 6) == [26, 16, 5, -5, -16, -26] and example([25.0] * 2) == [18, -18]
              and example([30.0, 25.0, 25.0]) == [15, -5, -25] and example([20.0, 25.0, 25.0]) == [25, 5, -15]
              and example([30.0] + [25.0] * 5) == [20, 9, -1, -12, -22, -32]
              and example([25.0] * 3, 150.0) == [42, 22, -3] and example([25.0] * 3, -150.0) == [3, -22, -42]
              and example([20.0, 25.0]) == [22, -14])
        d, pl, cu = rp_points(600, 1.0, 0.0, 3, 750.0, P0, True, False)
        check("the change in two parts: place + catch-up", (d, pl, cu) == (42, 20, 22))
        try:                                    # ranked_sim.py's own play, when it sits beside this file
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import ranked_sim
        except ImportError:
            ranked_sim = None
        if ranked_sim is not None:
            rng = random.Random(7)
            sp = ranked_sim.Params(model="bt", tau=0.2)
            sim = [ranked_sim.Ladder(sp) for _ in range(8)]
            hub = [RState(P0) for _ in range(8)]
            for _ in range(60):
                who = rng.sample(range(8), rng.choice((2, 3, 4, 6)))
                ranks = [rng.randint(1, len(who)) for _ in who]
                ranked_sim.play([sim[k] for k in who], ranks, sp)
                ranked_apply([hub[k] for k in who], who, ranks, P0, 0.0)
            check("ranked_sim.py's play: the same mu and sigma over 60 matches", all(
                x.mu == y.mu and x.sigma == y.sigma and x.matches == y.matches for x, y in zip(sim, hub)))

        # 2. the queue (ranked_plan, pure)
        def acc_(i):
            return types.SimpleNamespace(id=900 + i, name=f"Q{i}")
        Q = [acc_(i) for i in range(14)]

        def plan(lad, mus, waits, idle=1, online=2, opps=None, fill=60.0):
            ents = [(Q[k], 1000.0 - w) for k, w in enumerate(waits)]
            return ranked_plan(lad, ents, 1000.0, lambda a: mus[a.id - 900], idle, online,
                               lambda a: (opps or {}).get(a.id - 900, []), fill)
        check("windows: 6, +3 every 15 s, unlimited from 60 s", [ranked_window(t) for t in (0, 14.9, 15, 59, 60)]
              == [6.0, 6.0, 9.0, 15.0, None])
        st, stt = plan("race", [25, 30, 35, 31], [5, 4, 3, 2])
        check("pairwise: 25-30-31 meet, 35 is out of 25's window",
              stt[900]["found"] == 3 and stt[902]["found"] == 1 and not st)
        st, stt = plan("race", [25, 30, 35, 31], [50, 4, 3, 2])
        check("a window widens with the anchor's wait (15 at 45 s; the pair's smaller window counts)",
              stt[900]["found"] == 3 and stt[900]["window"] == 15.0)
        st, _ = plan("race", [25] * 6, [1] * 6)
        check("6 at once", [(len(g), w) for g, w in st] == [(6, "six")])
        st, stt = plan("race", [25] * 3, [61, 10, 5])
        st2, _ = plan("race", [25] * 3, [59, 10, 5])
        check("3 after 60 s (AI filling), not before", [(len(g), w) for g, w in st] == [(3, "ai_fill")] and not st2
              and stt[900]["ai_fill_in_ms"] == 0)
        st, stt = plan("race", [25] * 3, [16, 10, 5], idle=0)
        st2, stt2 = plan("race", [25] * 3, [14, 10, 5], idle=0)
        st3, _ = plan("race", [25] * 3, [16, 10, 5], idle=1)
        check("the early start: nobody else idle, after 15 s (its countdown)", [w for _, w in st] == ["early"]
              and not st2 and stt2[900]["early_start_in_ms"] == 1000 and not st3)
        st, stt = plan("race", [25] * 2, [200, 190], idle=0)
        st2, stt2 = plan("race", [25] * 2, [170, 160], idle=0)
        check("2 never for Race; the unranked offer after 3 min", not st and stt[900]["unranked_offer"]
              and not stt2[900]["unranked_offer"])
        st, _ = plan("race", [20, 21, 22, 23, 24, 25, 26], [61] * 7)
        check("7 split 4 + 3 (by mu)", sorted(len(g) for g, _ in st) == [3, 4]
              and {a.id for a in max(st, key=lambda x: len(x[0]))[0]} == {903, 904, 905, 906})
        st, _ = plan("race", [25] * 12, [1] * 12)
        check("12 as 6 + 6 at once", [(len(g), w) for g, w in st] == [(6, "six"), (6, "six")])
        st, _ = plan("showoff", [25, 26], [1, 0])
        check("Showoff: a pair at once", [(len(g), w) for g, w in st] == [(2, "pair")])
        st, _ = plan("showoff", [25, 26, 26], [3, 2, 1], online=4, opps={0: [901, 901, 901]})
        st2, _ = plan("showoff", [25, 26], [3, 2], online=3, opps={0: [901, 901, 901]})
        check("Showoff's rematch cap: with 4 online the same two not a 4th time; with 3 it can't be helped",
              [sorted(a.id for a in g) for g, _ in st] == [[900, 902]] and len(st2) == 1)
        RM.recent = {(Q[0].id, "race"): [0, 1], (Q[1].id, "race"): [14, 2]}
        check("the pool leaves out each rider's last 2 ranked courses (any when none is left)",
              ranked_pool(Q[:2], "race") == [3, 4, 15, 16] and ranked_pool(Q[:1], "showoff", "bigair")
              == list(EVENT_LOCATIONS["bigair"]))
        RM.recent = {(Q[0].id, "race"): [0, 1], (Q[1].id, "race"): [2, 3], (Q[2].id, "race"): [4, 14],
                     (Q[3].id, "race"): [15, 16]}
        check("the pool: all 8 when the group has ridden every one", ranked_pool(Q[:4], "race") == list(
            RANKED_RACE_POOL))
        RM.recent = {}
        # duos (the user's answer of 2026-12-16): one unit, kept whole in a split; a match with one needs 4 humans
        Q[0].ranked_mate, Q[7].ranked_mate = Q[7], Q[0]
        st, _ = plan("race", [40, 39, 38, 37, 12, 11, 10, 9], [61] * 8)
        check("a duo matched together: 8 split 4 + 4 by mu, the duo (40 and 9) in one part, which starts with 4",
              len(st) == 2 and any({900, 907} <= {a.id for a in g} for g, _ in st)
              and sorted(len(g) for g, _ in st) == [4, 4])
        Q[7].ranked_mate, Q[2].ranked_mate = None, Q[0]
        Q[0].ranked_mate = Q[2]
        st, stt = plan("race", [25] * 3, [61, 61, 61], idle=0)
        st2, _ = plan("race", [25] * 4, [61, 61, 61, 61])
        check("a duo + 1 solo (3 humans): no start (AI fill, early start); with a 4th rider it starts",
              not st and stt[900]["ai_fill_in_ms"] == -1 and stt[900]["early_start_in_ms"] is None
              and [(len(g), w) for g, w in st2] == [(4, "ai_fill")])
        st, _ = plan("race", [25, 33, 40, 25], [5, 5, 4, 3])
        check("a duo's members needn't fit each other's window; the others fit both", not st)
        st, stt = plan("race", [25, 25, 25], [200, 200, 190], idle=0)
        Q[1].ranked_mate, Q[2].ranked_mate = None, None
        Q[0].ranked_mate, Q[1].ranked_mate = Q[1], Q[0]
        st2, stt2 = plan("race", [25, 25], [200, 200], idle=0)
        check("4 humans with a duo for the unranked offer too: none for a duo + 1 or a lone duo after 3 min",
              not st and not stt[900]["unranked_offer"] and not st2 and not stt2[900]["unranked_offer"])
        Q[1].ranked_mate = None
        Q[0].ranked_mate = Q[2].ranked_mate = None

        # 3. live ranked races (made-up server logs)
        RECORDS = Records(os.path.join(tmp, "results.db"), "alpha")
        ranked_mem_load()
        SERVER_KEYS.clear()
        SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": False,
                            "dropin": False, "dropin_heats": False, "builds": set(), "min_humans": True})
        ARGS.exe = os.path.join(tmp, "no-such-exe")
        check("the season: alpha, open, gate 5", RM.season == "alpha" and ranked_gate() == 5)
        check("below the gate: locked", profile_json(F, None)["ranked"]["race"]["state"] == "locked")
        try:
            ranked_search(F, "race")
            check("a search below the gate: 403 locked", False)
        except Fail as f:
            check("a search below the gate: 403 locked", f.status == 403 and f.word == "locked")
        SERVER_KEYS["min_humans"] = False
        RM.levels[F.id] = 9
        try:
            ranked_search(F, "race")
            check("an old race server: no ranked search (503)", False)
        except Fail as f:
            check("an old race server: no ranked search (503)", f.status == 503)
        SERVER_KEYS["min_humans"] = True
        RM.levels.pop(F.id)
        ARGS.ranked_level = 1
        ranked_startup()
        check("--ranked-level sets the open season's gate", ranked_gate() == 1)
        r1, res = run([A, B, C], 0, race_log(3, [0, 3, 1, 4, 2, 5]))
        e1 = ev(r1)
        check("a 3-human Race rated: places among the humans, outcome, placement 1 of 5",
              {aid: (x["place"], x["outcome"], x["humans"]) for aid, x in e1.items()}
              == {A.id: (1, "finished", 3), B.id: (2, "finished", 3), C.id: (3, "finished", 3)}
              and res[A.id]["ranked"] == {"ladder": "race", "season": "alpha", "rated": True}
              and row_of(res[A.id], B)["ladder"]["placement"] == {"played": 1, "of": 5}
              and row_of(res[A.id], B)["ladder"]["label"] is None and "ladder" not in res[A.id]["riders"][1])
        with RECORDS.mu:
            rr = RECORDS.db.execute("SELECT ranked, season, rated FROM races WHERE run_key = ?",
                                    (r1.run_key,)).fetchone()
            xpm = RECORDS.db.execute("SELECT xp FROM xp_events WHERE run_key = ? AND account_id = ? AND reason = "
                                     "'match'", (r1.run_key, A.id)).fetchone()
        check("races: ranked, season, rated; XP x1.25 (3 humans: 50 x 1.2 x 1.25)",
              tuple(rr) == ("race", "alpha", "ok") and xpm[0] == 75)
        check("no Race Again vote after a ranked match; every human back in the hub",
              not r1.vote_open and all(a.race is None for a in (A, B, C)))
        # the bot's share: 29 s rides its own result, 31 s counts as leaving (tied last, a leave's cooldown)
        r2, res = run([A, B, C, D], 1, race_log(4, [3, 0, 4, 1, 2, 5], bot={3: 29000}))
        r3, res3 = run([A, B, C, D], 2, race_log(4, [3, 0, 4, 1, 2, 5], bot={3: 31000}))
        e2, e3 = ev(r2), ev(r3)
        check("the bot's share: 29 s rides its result (1st), 31 s left (tied last)",
              (e2[D.id]["place"], e2[D.id]["outcome"]) == (1, "finished")
              and (e3[D.id]["place"], e3[D.id]["outcome"]) == (4, "left") and e3[A.id]["place"] == 1)
        with RECORDS.mu:
            pen = RECORDS.db.execute("SELECT kind, until - at FROM penalties WHERE account_id = ?",
                                     (D.id,)).fetchall()
            lm = RECORDS.db.execute("SELECT left_match FROM race_riders WHERE run_key = ? AND slot = 3",
                                    (r3.run_key,)).fetchone()[0]
            dxp = RECORDS.db.execute("SELECT COUNT(*) FROM xp_events WHERE run_key = ? AND account_id = ?",
                                     (r3.run_key, D.id)).fetchone()[0]
        check("a leave: 5 min cooldown, left_match, no XP", [tuple(x) for x in pen] == [("leave", 300)] and lm == 1
              and dxp == 0 and RM.cooldown.get(D.id, (0,))[0] == clock[0] - 60 + 300 - 0)
        RM.levels[D.id] = 9
        try:
            ranked_search(D, "showoff")
            check("a leave's cooldown covers the other ladder", False)
        except Fail as f:
            check("a leave's cooldown covers the other ladder (409 cooldown, until)", f.status == 409
                  and f.word == "cooldown" and f.extra.get("until"))
        r4, _ = run([A, B, C, D], 3, race_log(4, [0, 1, 2, 3, 4, 5]))
        r5, res5 = run([A, B, C, D], 4, race_log(4, [0, 1, 2, 3, 4, 5]))
        la = row_of(res5[A.id], A)["ladder"]
        xa = rating(A)
        pa = season_params(None)
        check("placement at the 5th: RP = target(mu - sigma / 2) rounded, placed_now; D still placing",
              xa["placed"] == 1 and xa["matches"] == 5 and la["placed_now"] and la["label"] is not None
              and xa["rp"] == int(round(min(1200.0, rp_target(xa["mu"], xa["sigma"], pa, 0.5))))
              and rating(D)["placed"] == 0 and row_of(res5[A.id], D)["ladder"]["placement"] == {"played": 4, "of": 5})
        # a no-show in a 4-human Race: it runs, the 3 others rated; the no-show's cooldown and -20 (placed)
        rp_a = rating(A)["rp"]
        r6, res6 = run([A, B, C, D], 0, race_log(4, [1, 2, 3, 4, 5, 0], ns=(0,)))
        e6 = ev(r6)
        with RECORDS.mu:
            pa6 = RECORDS.db.execute("SELECT kind, rp, until - at FROM penalties WHERE account_id = ? AND run_key = ?",
                                     (A.id, r6.run_key)).fetchone()
            ns6 = RECORDS.db.execute("SELECT no_show FROM race_riders WHERE run_key = ? AND slot = 0",
                                     (r6.run_key,)).fetchone()[0]
        check("a no-show in a 4-human Race: runs, 3 rated, no-show flagged, cooldown, -20 RP",
              set(e6) == {B.id, C.id, D.id} and res6[B.id]["ranked"]["rated"] is True and ns6 == 1
              and tuple(pa6) == ("no_show", -20, 300) and rating(A)["rp"] == rp_a - 20
              and row_of(res6[B.id], A)["ladder"] == {"no_show": True, "change": -20, "rp": rp_a - 20})
        # round R5C: the no-show is no human for the others' XP: 3 humans (x1.2 x1.25), B beat 2 (C, D), not 3
        with RECORDS.mu:
            xb6 = {x[0]: x[1] for x in RECORDS.db.execute("SELECT reason, xp FROM xp_events WHERE run_key = ? AND "
                                                          "account_id = ?", (r6.run_key, B.id))}
            xa6 = RECORDS.db.execute("SELECT COUNT(*) FROM xp_events WHERE run_key = ? AND account_id = ?",
                                     (r6.run_key, A.id)).fetchone()[0]
        check("a no-show in a 4-human Race: no human in the others' XP (x1.2 x1.25; B beat 2) and no XP of its own",
              xb6.get("ride") == 100 and xb6.get("beat") == 30 and xb6.get("win") == 25 and xb6.get("match") == 75
              and xa6 == 0)
        # a 3-human Race with a no-show: called off, the others back at the front of the queue with their wait
        E.events = queue.Queue()
        S.queue[:] = [(F, 500.0)]
        F.ticket, F.queue_key = 77, ("ranked", "", "race")
        r7, res7 = run([B, C, E], 1, build + no_show(2) + "[net] server: 2 of 3 players at the go; a ranked match "
                       "needs 3: it is called off\n", called=True, joined={B.id: 100.0, C.id: 200.0, E.id: 300.0})
        with RECORDS.mu:
            e7 = RECORDS.db.execute("SELECT COUNT(*) FROM rating_events WHERE run_key = ?", (r7.run_key,)).fetchone()
            pe7 = RECORDS.db.execute("SELECT kind, rp FROM penalties WHERE run_key = ?", (r7.run_key,)).fetchall()
        check("a 3-human Race with a no-show: called off, nobody rated, the no-show's cooldown (unplaced: no RP)",
              r7.results["outcome"] == "called_off" and e7[0] == 0 and [tuple(x) for x in pe7] == [("no_show", 0)]
              and res7[B.id]["ranked"] == {"ladder": "race", "season": "alpha", "rated": False, "why": "called off"}
              and E.id in RM.cooldown and RM.cooldown[E.id][1] == "no_show")
        check("called off: the others back at the front of the ranked queue, keeping their search time",
              [(a.name, j) for a, j in S.queue] == [("Rank_B", 100.0), ("Rank_C", 200.0), ("Rank_F", 500.0)]
              and B.ticket and B.queue_key == ("ranked", "", "race") and not E.ticket)
        S.queue[:] = []
        for a in accs:
            a.ticket = None
        # Showoff: called off for a no-show; then a win, a leaver who loses whatever the score, a draw
        so = "[race] race 1 format showoff: event slopestyle, location 5, outcome {o}, winner {w}; 0: score {a}, " \
             "dnf {da}, auto {aa}, bot_ticks 0, spells 0; 1: score {b}, dnf {db}, auto {ab}, bot_ticks 0, spells 0\n"

        def show(a, b, da=0, db=0, aa=0, ab=0, o="win", w=0):
            pl = (1, 2) if w == 0 else (2, 1)
            return (so.format(o=o, w=w, a=a, b=b, da=da, db=db, aa=aa, ab=ab)
                    + standings([(0, pl[0], a, not da), (1, pl[1], b, not db)]))
        r8, res8 = run([B, C], 5, build + no_show(1) + "[net] server: 1 of 2 players at the go; a ranked match "
                       "needs 2: it is called off\n", ranked="showoff", called=True, mode=1, fmt="showoff",
                       joined={B.id: 50.0})
        check("a Showoff with a no-show: called off, the other back in the Showoff queue",
              r8.results["outcome"] == "called_off" and [a.name for a, _ in S.queue] == ["Rank_B"]
              and B.queue_key == ("ranked", "", "showoff"))
        S.queue[:] = []
        B.ticket = None
        r9, _ = run([B, C], 5, show(5000, 3000), ranked="showoff", mode=1, fmt="showoff")
        r10, _ = run([B, C], 6, show(2000, 9000, ab=1, o="win", w=1), ranked="showoff", mode=1, fmt="showoff")
        r11, _ = run([B, C], 7, show(0, 0, da=1, db=1, o="draw", w=-1), ranked="showoff", mode=1, fmt="showoff")
        e9, e10, e11 = ev(r9), ev(r10), ev(r11)
        check("Showoff: the higher score wins; a rider on AUTO at the end loses; both DNF a draw",
              (e9[B.id]["outcome"], e9[C.id]["outcome"]) == ("win", "loss")
              and (e10[B.id]["outcome"], e10[C.id]["outcome"]) == ("win", "loss")
              and (e11[B.id]["place"], e11[C.id]["place"], e11[B.id]["outcome"]) == (1, 1, "draw")
              and rating(B, "showoff")["matches"] == 3 and rating(B, "showoff")["wins"] == 2)
        # 4. a replay of unchanged inputs gives the live numbers
        live = snap()
        say = []
        n = ranked_replay(RECORDS, "alpha", say=say.append)
        check(f"a replay equals the live ratings ({n} changed)", n == 0 and snap() == live)
        # 5. a void survives a replay (and its undo restores the live numbers); an XP-only void
        v, changed, season = ranked_void(r2.run_key, 0, "test", "a test void")
        voided = snap()
        with RECORDS.mu:
            xv = RECORDS.db.execute("SELECT MIN(voided) FROM xp_events WHERE run_key = ?", (r2.run_key,)).fetchone()
            nul = RECORDS.db.execute("SELECT COUNT(*) FROM rating_events WHERE run_key = ? AND mu1 IS NULL",
                                     (r2.run_key,)).fetchone()
            mod = RECORDS.db.execute("SELECT action FROM mod_log ORDER BY id DESC LIMIT 1").fetchone()
        check("a void: replayed, the match's numbers cleared, its XP voided, logged", changed and season == "alpha"
              and voided != live and nul[0] == 4 and xv[0] == 1 and mod[0] == "void" and v["kind"] == "match")
        ranked_replay(RECORDS, "alpha", say=lambda s: None)
        check("a void survives a replay", snap() == voided and not ranked_void(r2.run_key, 0, "test", "again")[1])
        ranked_void(r2.run_key, 0, "test", "undo", undo=True)
        check("an undone void: the live numbers again", snap() == live)
        xa0 = xp_total(RECORDS.db, A.id)
        ranked_void(r4.run_key, A.id, "test", "one rider's XP")
        check("an XP-only void: that rider's XP, no rating change", snap() == live
              and xp_total(RECORDS.db, A.id) < xa0 and xp_total(RECORDS.db, B.id) > 0)
        ranked_void(r4.run_key, A.id, "test", "undo", undo=True)
        # 6. the reads: the profile's ranks, the ladder, the internal mirror; repeats
        pj = profile_json(A, B.id)
        rk = pj["ranked"]["race"]
        check("profile: placed A's race ladder (label, rp, division, placement 5/5, peak), showoff unranked",
              rk["state"] == "ranked" and rk["rp"] == rating(A)["rp"] and rk["placement"] == {"played": 5, "of": 5}
              and rk["label"] == rank_label(rk["rp"], P0) and rk["peak"]["rp"] >= rk["rp"]
              and pj["ranked"]["showoff"]["state"] == "unranked" and pj["ranked"]["season"]["riders"]["race"] == 4)
        rev = RECORDS.db.execute("SELECT run_key, rp1 - rp0, rp_place, rp_catch_up, account_id FROM rating_events "
                                "WHERE rp0 IS NOT NULL AND rp1 IS NOT NULL ORDER BY at DESC, id DESC LIMIT 1"
                                ).fetchone()
        own = profile_json(S.accounts[rev[4]], rev[4], private=True)
        line = [x for x in own["recent"] if x["run_key"] == rev[0]]
        keep_cd = RM.cooldown.get(A.id)
        RM.cooldown[A.id] = (time.time() + 60, "left")
        cdj = profile_json(A, A.id, private=True)["private"]["cooldowns"]
        RM.cooldown.pop(A.id)
        if keep_cd is not None:
            RM.cooldown[A.id] = keep_cd
        check("profile: the recent line's RP change (place + catch-up); the rider's own cooldown", line
              and (line[0]["rp_change"], line[0]["rp_place"], line[0]["rp_catch_up"]) == tuple(rev[1:4])
              and cdj is not None and cdj["reason"] == "left")
        pb_ = profile_json(B, None)
        check("profile: a placing rider (Showoff 3 of 5)", pb_["ranked"]["showoff"]["state"] == "placement"
              and pb_["ranked"]["showoff"]["placement"] == {"played": 3, "of": 5})
        pl_ = sorted(x["placement"]["played"] for x in profile_json(B, B.id, private=True)["recent"]
                     if x["ranked"] == "showoff" and x["placement"] is not None and x["placement"]["of"] == 5)
        pa_ = [x for x in own["recent"] if x["ranked"] and x["rp_change"] is not None]
        check("profile: the recent placement matches' numbers (round R5A: Placement 1-3 / 5; none on rated ones)",
              pl_ == [1, 2, 3] and pa_ and all(x["placement"] is None for x in pa_))
        lj = ranked_ladder_json("race", viewer=C.id)
        check("the ladder: placed riders by RP, you, few, no account id", lj["total"] == 4 and lj["few"]
              and [x["place"] for x in lj["rows"]] == [1, 2, 3, 4] and sum(x["you"] for x in lj["rows"]) == 1
              and all(set(x) == {"place", "name", "deleted", "label", "rp", "matches", "wins", "you"}
                      for x in lj["rows"]) and lj["rows"][0]["rp"] >= lj["rows"][-1]["rp"]
              and str(A.id) not in json.dumps(lj))
        check("the ladder: around, paging", len(ranked_ladder_json("race", around=B.id)["around"]) >= 3
              and ranked_ladder_json("race", viewer=C.id, page=2, limit=2)["rows"] == lj["rows"][2:])
        for bad in (lambda: ranked_ladder_json("race", season="nope"), lambda: ranked_ladder_json("jam"),
                    lambda: profile_json(A, None, season="nope")):
            try:
                bad()
                check("404 for an unknown season or ladder", False)
            except Fail as f:
                check("404 for an unknown season or ladder", f.status == 404)
        A.banned = "test"
        check("a banned rider leaves the ladder", ranked_ladder_json("race")["total"] == 3
              and profile_json(A, None)["ranked"] is None)
        A.banned = ""
        tag = (lambda o: (200, o, {}))
        got = internal_reads(["ranked", "race"], Query(f"viewer={C.id}"), tag)
        check("the internal mirror of the ladder", got[0] == 200 and got[1] == lj)
        who = {"actor": "1", "reason": "test", "rid": ""}
        w1 = internal_writes("POST", ["races", r9.run_key, "void"], {}, who, "/i/v1/x")
        w2 = internal_writes("POST", ["races", r9.run_key, "void"], {}, who, "/i/v1/x")
        w3 = internal_writes("POST", ["races", r9.run_key, "void"], {"undo": True}, who, "/i/v1/x")
        check("the internal void: changed, then no change; undo", w1[1]["changed"] and not w2[1]["changed"]
              and w1[1]["replayed"] == "alpha" and w1[1]["void"]["actor"] == "web:1" and w3[1]["changed"]
              and snap() == live)
        try:
            internal_writes("POST", ["races", "nope", "void"], {}, who, "/i/v1/x")
            check("void: 404 for an unknown race", False)
        except Fail as f:
            check("void: 404 for an unknown race", f.status == 404)
        rep = ranked_repeats(3)
        check("ranked repeats: the same order 3 times in a row", [(lad, o, k) for lad, o, k, _ in rep]
              == [("race", [A.id, B.id, C.id, D.id], 3)] and not ranked_repeats(4))
        check("admin: ranked show / repeats / replay --dry-run", "Rank_A:" in adm_ranked(["show", "Rank_A"], "")
              and "Rank_A > Rank_B" in adm_ranked(["repeats", "2"], "")
              and "0 rider ladder(s) changed" in adm_ranked(["replay", "alpha", "--dry-run"], ""))
        ex = export_json(A)["export"]
        check("the export: ratings and rating events", len(ex["ratings"]) == 1 and len(ex["rating_events"]) == 5
              and "account_id" not in ex["ratings"][0])
        # 7. a deleted rider's opponents are unchanged by a replay
        before = [x for x in snap()[0] if x[0] != D.id]
        account_delete(D)
        ranked_replay(RECORDS, "alpha", say=lambda s: None)
        with RECORDS.mu:
            gone = RECORDS.db.execute("SELECT (SELECT COUNT(*) FROM ratings WHERE account_id = ?) + (SELECT COUNT(*) "
                                      "FROM rating_events WHERE account_id = ?)", (D.id, D.id)).fetchone()[0]
            kept = RECORDS.db.execute("SELECT COUNT(*) FROM race_riders WHERE account_id = ?", (D.id,)).fetchone()[0]
        check("deletion: its ranks go, its races stay; its opponents unchanged by a replay",
              snap()[0] == before and gone == 0 and kept == 5)
        # 8. seasons: a new epoch with `new` (the soft reset, placement 3), ?season=, then `carry`
        a_alpha = rating(A)
        ARGS.ranked_season = "new"
        RECORDS.db.close()
        RECORDS = Records(os.path.join(tmp, "results.db"), "beta", "Beta")
        ranked_mem_load()
        with RECORDS.mu:
            seas = [tuple(x) for x in RECORDS.db.execute("SELECT id, ended_at IS NULL, carried_from FROM seasons "
                                                         "ORDER BY started_at")]
            pr = season_params(RECORDS.db.execute("SELECT params FROM seasons WHERE id = 'beta'").fetchone()[0])
            fin, _ = ranked_run(RECORDS.db, "alpha")
        mus = [x.mu for (_, lad), x in fin.items() if lad == "race" and x.placed]     # (the deleted rider's too)
        m = sum(mus) / len(mus)
        a_beta = rating(A, season="beta")
        check("a new season: alpha closed, beta carried from it", seas == [("alpha", 0, None), ("beta", 1, "alpha")]
              and RM.season == "beta")
        check("the soft reset: mu toward the ladder's mean, sigma at least 4, RP 0, the mapping re-centred",
              near(a_beta["mu"], m + 0.75 * (a_alpha["mu"] - m)) and a_beta["sigma"] == max(a_alpha["sigma"], 4.0)
              and a_beta["rp"] == 0 and a_beta["placed"] == 0 and a_beta["matches"] == 0
              and near(pr["mu_at_0_ladder"]["race"], m - 18.75))
        pjb = profile_json(A, A.id, private=True)
        pja = profile_json(A, A.id, private=True, season="alpha")
        check("profiles by season: beta unranked, alpha's final rank and the history",
              pjb["ranked"]["race"]["state"] == "unranked" and pja["ranked"]["race"]["state"] == "ranked"
              and [s["id"] for s in pjb["ranked"]["seasons"]] == ["alpha", "beta"]
              and pjb["ranked"]["seasons"][0]["race"]["final"] == pja["ranked"]["race"]["label"])
        rb, resb = run([A, B, C], 3, race_log(3, [0, 1, 2, 3, 4, 5]))
        check("after a soft reset: placement 3 for a rider placed then", row_of(resb[A.id], A)["ladder"]["placement"]
              == {"played": 1, "of": 3} and rb.season == "beta")
        live_b = snap("beta")
        check("a replay of the new season (its start the soft reset of alpha walked again)",
              ranked_replay(RECORDS, "beta", say=lambda s: None) == 0 and snap("beta") == live_b)
        ARGS.ranked_season = "carry"
        RECORDS.db.close()
        RECORDS = Records(os.path.join(tmp, "results.db"), "gamma")
        with RECORDS.mu:
            g = RECORDS.db.execute("SELECT season FROM epochs WHERE id = 'gamma'").fetchone()[0]
            ob = RECORDS.db.execute("SELECT ended_at IS NULL FROM seasons WHERE id = 'beta'").fetchone()[0]
        check("carry: a new epoch counts toward the open season", g == "beta" and ob == 1)
        ARGS.ranked_season = "new"
        RECORDS.db.close()
        # 9. Champion's gate in a 3-rider ladder: at Champion's RP with 2 opponents, Diamond I
        RECORDS = Records(os.path.join(tmp, "gate.db"), "alpha")
        ranked_mem_load()
        with RECORDS.mu, RECORDS.tx():
            for a, rp in ((A, 1495), (B, 900), (C, 800)):
                RECORDS.db.execute("INSERT INTO ratings VALUES (?, 'race', 'alpha', ?, 1.8, ?, 1, 25, 10, 2, ?, ?, ?)",
                                   (a.id, 45.0 if a is A else 40.0, rp, rp, clock[0], clock[0]))
        rg, resg = run([A, B, C], 0, race_log(3, [0, 1, 2, 3, 4, 5]))
        lg = row_of(resg[B.id], A)["ladder"]
        rk = profile_json(A, None)["ranked"]["race"]
        check("Champion's gate, 3 riders: Champion's RP shows Diamond I, the gate's count",
              lg["rp"] >= 1500 and lg["label"] == "Diamond I" and rk["label"] == "Diamond I"
              and rk["champion_gate"]["opponents"] == 2 and rk["champion_gate"]["of"] == 8 and rk["in_division"] == 100
              and ranked_ladder_json("race")["rows"][0]["label"] == "Diamond I")
        with RECORDS.mu, RECORDS.tx():
            RECORDS.db.execute("UPDATE ratings SET opponents = 8 WHERE account_id = ?", (A.id,))
        rk = profile_json(A, None)["ranked"]["race"]
        check("past the gate: Champion, numbered", rk["label"] == "Champion" and rk["champion_place"] == 1
              and rk["tier"] == "champion" and ranked_ladder_json("race")["rows"][0]["label"] == "Champion #1")
        # 9b. duos: the group entry (too far apart, Showoff solo), one ticket; the no-show rule with a duo
        RM.cooldown.clear()
        S.queue[:] = []
        for a in accs:
            a.ticket, a.race, a.ranked_mate = None, None, None
        RM.rp[(B.id, "race")], RM.rp[(C.id, "race")] = 900, 1250
        refused = []

        def refuse(grp, lad="race"):
            try:
                ranked_search_group(grp, lad)
                refused.append(None)
            except Fail as f:
                refused.append((f.status, f.word, f.extra, f.message))
        refuse([B, C])
        refuse([D, F], "showoff")
        refuse([B, C, D])
        RM.rp[(C.id, "race")] = 1150
        RM.cooldown[C.id] = (time.time() + 900, "left")
        refuse([B, C])
        RM.cooldown.pop(C.id)
        lv, RM.levels[C.id] = RM.levels.get(C.id), 0
        refuse([B, C])
        if lv is None:
            RM.levels.pop(C.id)
        else:
            RM.levels[C.id] = lv
        C.build = "0.8.3-alpha+12345678"
        refuse([B, C])
        C.build = ""
        check("a duo refused: too far apart (350 RP > 300; the gap not shown), a Showoff duo, a group of 3",
              [r[:3] for r in refused[:3]] == [(409, "too_far", {"limit": 300}), (400, "solo_only", {}),
                                               (400, "bad_request", {})] and not S.queue)
        check("the partner's checks name the check, nothing of the partner's: a cooldown (no end), the level, a build",
              [r[:3] for r in refused[3:]] == [(409, "partner_cooldown", {}), (409, "partner_locked", {}),
                                               (409, "partner_build", {})]
              and not any(ch.isdigit() for r in refused[3:] for ch in r[3]) and not S.queue)
        RM.rp[(C.id, "race")] = 1150
        RM.rp.pop((D.id, "race"), None)
        q = ranked_search_group([B, C], "race")
        check("a duo: one ticket, each the other's mate, queue.status says duo; a new rider's provisional RP 583",
              B.ticket and B.ticket == C.ticket and B.ranked_mate is C and C.ranked_mate is B and q["queue"]["duo"]
              and len(S.queue) == 2 and ranked_duo_rp(types.SimpleNamespace(id=999999)) == 583)
        S.queue.append((D, time.monotonic()))
        D.ticket, D.queue_key = 91, ("ranked", "", "race")
        ents, mu_, _, _, _ = ranked_queue_ctx("race")
        st, _ = ranked_plan("race", ents, time.monotonic() + 61, mu_, 0, 4, lambda a: [], 60.0)
        S.queue.append((F, time.monotonic()))
        F.ticket, F.queue_key = 92, ("ranked", "", "race")
        ents, mu_, _, _, _ = ranked_queue_ctx("race")
        st2, _ = ranked_plan("race", ents, time.monotonic() + 61, mu_, 0, 4, lambda a: [], 60.0)
        check("live: the duo + 1 never starts; + a 4th it does", not st and len(st2) == 1
              and set(st2[0][0]) == {B, C, D, F})
        S.queue[:] = []
        for a in accs:
            a.ticket = None
        for a in (B, C, E):
            a.events = queue.Queue()
        S.queue[:] = []
        for a in accs:
            a.ticket = None
        ranked_search_group([B, C], "race")
        ranked_search(E, "race")
        S.queue[:] = [e for e in S.queue if e[0] is not C]
        C.ticket = None
        out = ranked_duo_split()
        told = []
        while not B.events.empty():
            told.append(B.events.get())
        check("the duo is one entry: one leaves, the other leaves too and is told (duo_left); a solo stays",
              out == [B] and [a for a, _ in S.queue] == [E] and not B.ticket and B.ranked_mate is None
              and any(k == "queue.status" and d["queue"].get("reason") == "duo_left" for k, d in told))
        S.queue[:] = []
        for a in accs:
            a.ticket = None
        r8, _ = run([B, C, D, F], 2, build + no_show(3) + "[net] server: 3 of 4 players at the go; a ranked match "
                    "needs 4: it is called off\n", called=True, duos=[(B.id, C.id)],
                    joined={B.id: 10.0, C.id: 10.0, D.id: 20.0, F.id: 30.0})
        check("a duo's match: min_humans 4 in the descriptor; 3 left at the go: called off, the duo back as one",
              "min_humans 4" in r8.descriptor() and r8.results["outcome"] == "called_off"
              and [(a.name, j) for a, j in S.queue] == [("Rank_B", 10.0), ("Rank_C", 10.0), ("Rank_D", 20.0)]
              and B.ticket == C.ticket and B.ranked_mate is C and not F.ticket and F.id in RM.cooldown)
        S.queue[:] = []
        for a in accs:
            a.ticket, a.ranked_mate = None, None
        r9b, res9b = run([B, C, D, E, A], 3, race_log(5, [0, 1, 2, 3, 4, 5], ns=(4,)), duos=[(B.id, C.id)])
        check("a duo's match with a solo no-show and 4 left: it runs, the 4 rated",
              res9b[B.id]["ranked"]["rated"] is True and len(ev(r9b)) == 4 and A.id not in ev(r9b))
        RECORDS.db.close()
        RECORDS = None
        # 10. a made-up season through hub_bots.py on loopback (a stand-in race server deciding the places)
        time.time = real_time
        S = State()
        RECORDS = Records(os.path.join(tmp, "loop.db"), "alpha")
        fake = os.path.join(tmp, "fake_server.py")
        with open(fake, "w") as f:
            f.write(FAKE_RANKED_SERVER)
        exe = os.path.join(tmp, "ssx3_server")
        with open(exe, "wb") as f:
            f.write(b"stand-in exe: " + MIN_HUMANS_MARK + b"\n")
        SERVER_KEYS.clear()
        ARGS.exe, ARGS.runs, ARGS.ranked_level, ARGS.ai_fill = exe, os.path.join(tmp, "runs"), 1, 60.0
        os.makedirs(ARGS.runs, exist_ok=True)
        MATCH_FOUND_S = 0.1
        RANKED_WINDOW = RANKED_WINDOW[:3] + (0.0,)     # (the windows open at once: the six ride together each time)

        def launch(self):
            open(self.env["SSX3_CTL"], "w").close()
            with open(self.log_path, "wb") as err:
                self.proc = subprocess.Popen([sys.executable, "-I", fake], env=self.env, stdout=subprocess.DEVNULL,
                                             stderr=err, stdin=subprocess.DEVNULL)
        Race.launch = launch
        ranked_startup()
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        stop = threading.Event()

        def ticker():
            while not stop.is_set():
                time.sleep(0.2)
                with LOCK:
                    queue_step()
        threading.Thread(target=ticker, daemon=True).start()
        bots = os.path.join(os.path.dirname(os.path.abspath(__file__)), "hub_bots.py")
        roles = ",".join(f"Bot_{c}" for c in "ABCDEF")
        with open(os.path.join(tmp, "bots.log"), "w") as blog:
            bp = subprocess.Popen([sys.executable, bots, "--hub", f"http://127.0.0.1:{port}", "--roles", roles,
                                   "--ranked", "race", "--matches", "5", "--delay", "0", "--gap", "0.1",
                                   "--stop", os.path.join(tmp, "bots.stop")], stdout=blog, stderr=subprocess.STDOUT)
            try:
                bp.wait(timeout=120)
            except subprocess.TimeoutExpired:
                open(os.path.join(tmp, "bots.stop"), "w").close()
                try:
                    bp.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    bp.kill()
                    bp.wait()
        bout = open(os.path.join(tmp, "bots.log")).read()
        stop.set()
        for _ in range(40):                     # (the last race's server and rating)
            with LOCK:
                if all(r.state == "done" for r in S.races.values()):
                    break
            time.sleep(0.25)
        with RECORDS.mu:
            nr = RECORDS.db.execute("SELECT COUNT(*) FROM races WHERE ranked = 'race' AND rated = 'ok'").fetchone()[0]
            mts = [x[0] for x in RECORDS.db.execute("SELECT matches FROM ratings WHERE season = 'alpha'")]
        check(f"a made-up season through hub_bots.py: 5 rated 6-human races, every bot placed ({nr}, {mts})",
              "every bot rode 5 rated match(es)" in bout and nr == 5 and mts == [5] * 6)
        req = urllib.request.Request(f"http://127.0.0.1:{port}/v1/ranked/race")
        with urllib.request.urlopen(req, timeout=5) as resp:
            lad = json.loads(resp.read())
        check("GET /v1/ranked/race: 6 placed riders, few, no account id", lad["total"] == 6 and lad["few"]
              and sorted(x["name"] for x in lad["rows"]) == [f"Bot_{c}" for c in "ABCDEF"]
              and all(set(x) == {"place", "name", "deleted", "label", "rp", "matches", "wins", "you"}
                      for x in lad["rows"]))
        live = snap()
        check("the loopback season: a replay equals the live ratings",
              ranked_replay(RECORDS, "alpha", say=lambda s: None) == 0 and snap() == live)
        httpd.shutdown()
        httpd.server_close()
        if fails:
            print(bout[-2000:])
        RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout, time.time = real, real_time
        RECORDS, ARGS.rate, ARGS.crash_dir = None, rate, crash
        ARGS.exe, ARGS.runs, ARGS.ranked_level, ARGS.ranked_season, ARGS.ai_fill = saved[:5]
        SERVER_KEYS.clear()
        SERVER_KEYS.update(saved[5])
        MATCH_FOUND_S, Race.launch, RANKED_WINDOW = saved[6], saved[7], saved[8]
        RM.__init__()
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("ranked self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"ranked self-test: {'OK' if not fails else 'FAILED'} (the maths, the queue, live ranked races, no-shows "
          "and call-offs, Showoff, replay, voids, deletion, the reads, repeats, seasons, Champion's gate, a season "
          "through hub_bots.py)")
    return 1 if fails else 0


# Round R2's self-test: a stand-in race server for the loopback season (no game: it reads the descriptor, says it
# listens, and ends the race at once in an order its seed picks, with the lines pc/net writes).
FAKE_RANKED_SERVER = r'''
import os, random, sys, time
d = dict(l.split(" ", 1) for l in open(os.environ["SSX3_RACE"]).read().splitlines() if " " in l)
h, n, seed = int(d["humans"]), int(d["riders"]), int(d["seed"], 16)
w = sys.stderr.write
w("[build] ALPHA 0.9.0 (0123abcd), build id 0.9.0-alpha+0123abcd\n")
w("[net] server: listening on %s for %d players\n" % (os.environ["SSX3_SERVER"], h))
sys.stderr.flush()
time.sleep(0.3)
order = list(range(n))
random.Random(seed).shuffle(order)
place = dict((s, k + 1) for k, s in enumerate(order))
w("[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick 9000, the race's "
  "end: " + "; ".join("%d: 150000, 0, 0, 0" % s for s in range(h)) + "\n")
for s in order:
    w("[net] server: slot %d crossed the finish line at race tick %d (the player driving; the bot drove 0 ticks)\n"
      % (s, 7000 + 100 * place[s]))
w("[race] race 1 standings (rider: place, final score): " + "; ".join(
    "%d: place %d, score %d" % (s, place[s], 7000 + 100 * place[s]) for s in range(n)) + "\n")
w("[race] race 1 characters (rider: character): " + "; ".join("%d: %d" % (s, s) for s in range(n)) + "\n")
sys.stderr.flush()
'''


def xp_self_test():
    """Round R1 (RANKED.md section 8's R1 row): rider levels and profiles on a temporary file. Each XP reason from
    made-up server logs (the riding line of pc/net; rank-up once per board a day, Free Ride's daily cap, the 10:00
    UTC day), the anti-AFK cases as the hub sees them (idle and the bot's ms not counted, a held tuck's ms all ride,
    AUTO at the end nothing, a rider back from AUTO, a host-ended match, solo, a test race), race.results' level and
    own XP; the levels' curve and unlocks; the backfill on a schema-2 file (test races out, discovery from races, no
    rank-up; idempotent) and --xp-rebuild; the profile API (shapes, hidden fields null, no XP numbers and no account
    id for others, everyone hidden before the prefs import, a fixture web.db's private rider hidden from the first
    start, the import's merge: any hide wins), the prefs' writes and the internal mirror; deletion and export."""
    global S, RECORDS
    import io
    import sqlite3
    import types
    S = State()
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.test_force_event = None, "", "", False, None
    rate, ARGS.rate = ARGS.rate, (1000.0, 1000.0)
    crash, ARGS.crash_dir = ARGS.crash_dir, ""
    tmp = tempfile.mkdtemp(prefix="ssx3_xp_test_")
    out, real, real_time = io.StringIO(), sys.stdout, time.time
    clock = [float(FIXTURE_T0)]                 # 12:00 UTC: an XP day began at 10:00
    fails = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = []
    for i, name in enumerate(["Rider_A", "Rider_B", "Rider_C", "Rider_D", "Rider_E"]):
        a = Account(9200001 + i, name, "email")
        a.name_set, a.created = True, clock[0]
        S.accounts[a.id] = a
        accs.append(a)
    A, B, C, D, E = accs
    lobby = types.SimpleNamespace(code="R1TEST", host=A, settings={"empty_slots": 0})
    build = "[build] ALPHA 0.9.0 (0123abcd), build id 0.9.0-alpha+0123abcd\n"

    def cross(slot, tick, bot=False):
        return (f"[net] server: slot {slot} crossed the finish line at race tick {tick} "
                f"(the {'bot' if bot else 'player'} driving; the bot drove {900 if bot else 0} ticks)\n")

    def riding(heat, rows, why="the race's end"):
        return (f"[net] server: heat {heat} riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick "
                f"9000, {why}: " + "; ".join(f"{s}: {r}, {b}, {i}, {e}" for s, r, b, i, e in rows) + "\n")

    def standings(rows):
        return ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{s}: place {p}, score {v}{'' if fin else ' (did not finish)'}" for s, p, v, fin in rows) + "\n"
            + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s, *_ in rows) + "\n")

    def race(humans, loc, text, rules=None, mode=0, minutes=5, ended=False):
        track = {"pack": -1, "location": loc, "engine": "", "title": f"loc {loc}", "mode": mode}
        r = Race(humans, track, lobby, rules)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write(build + text)
        r.proc, r.ended = None, ended
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        clock[0] += minutes * 60
        r.record_heats()
        r.finish()
        clock[0] += 60
        got = {}
        for a in humans:
            while not a.events.empty():
                kind, data = a.events.get()
                if kind == "race.results":
                    got[a.id] = data["results"]
            a.race = a.events = None
        return r, got

    def lines(r, acc):
        with RECORDS.mu:
            return {(e[0], e[1]): e[2] for e in RECORDS.db.execute(
                "SELECT reason, heat, xp FROM xp_events WHERE run_key = ? AND account_id = ?", (r.run_key, acc.id))}

    def total(acc):
        with RECORDS.mu:
            return xp_total(RECORDS.db, acc.id)

    def ai_rows(first, start):
        return [(s, s + 1, start + 100 * s, 1) for s in range(first, 6)]

    sys.stdout = out
    time.time = lambda: clock[0]
    try:
        RECORDS = Records(os.path.join(tmp, "results.db"), "alpha")
        with RECORDS.mu:
            ver = RECORDS.db.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()[0]
            season = RECORDS.db.execute("SELECT id, ended_at FROM seasons").fetchall()
            done = RECORDS.db.execute("SELECT 1 FROM meta WHERE key = 'xp_backfill'").fetchone()
        check("schema 3, the open season, a new file's backfill marked done", ver == "3" and done is not None
              and [tuple(s) for s in season] == [("alpha", None)])
        check("curve: 400, 500, ... at most 2,500", [level_req(k) for k in (1, 2, 21, 22, 40)] == [400, 500, 2400,
                                                                                                 2500, 2500]
              and level_of(0) == (1, 0, 400) and level_of(399)[0] == 1 and level_of(400) == (2, 0, 500)
              and level_of(900)[0] == 3)
        ten = FIXTURE_T0 - FIXTURE_T0 % 86400 + 10 * 3600
        check("the day turns at 10:00 UTC", xp_day(ten - 1) + 1 == xp_day(ten) == xp_day(ten + 86399))
        # 1. a race of 2 humans and 4 AI on Snow Jam: A first (beat B, win), B second; A rode 3 min, B 2 min of
        # its 3 (1 min idle: no XP for it); every line paid once
        r1, res = race([A, B], 0, cross(0, 7000) + cross(1, 7100) + riding(1, [(0, 180000, 0, 0, 0),
                                                                           (1, 120000, 0, 60000, 0)])
                       + standings([(0, 1, 7000, 1), (1, 2, 7100, 1)] + ai_rows(2, 7200)))
        m2 = 1.1
        la, lb = lines(r1, A), lines(r1, B)
        want_a = {("ride", 1): xp_round(60 * m2), ("finish", 1): xp_round(18 * m2), ("beat", 1): xp_round(9 * m2),
                  ("win", 1): xp_round(15 * m2), ("match", None): 55, ("day_first", None): 100,
                  ("day_win", None): 150, ("discovery", None): 100}
        check("xp: a race's lines (ride, finish, beat, win, match, the day's first and win, discovery)", la == want_a)
        check("xp: idle ms not paid; no beat or win for the second", lb == {
            ("ride", 1): xp_round(40 * m2), ("finish", 1): xp_round(12 * m2), ("match", None): 55,
            ("day_first", None): 100, ("discovery", None): 100})
        with RECORDS.mu:
            rr = RECORDS.db.execute("SELECT ride_ms, bot_ms, idle_ms, left_match FROM race_riders WHERE run_key = ? "
                                    "AND slot = 1", (r1.run_key,)).fetchone()
            rh = RECORDS.db.execute("SELECT ride_ms, idle_ms FROM race_heats WHERE run_key = ? AND slot = 1",
                                    (r1.run_key,)).fetchone()
            ai = RECORDS.db.execute("SELECT COUNT(*) FROM race_riders WHERE run_key = ? AND account_id IS NULL AND "
                                    "ride_ms IS NULL", (r1.run_key,)).fetchone()[0]
        check("riding: race_riders' and race_heats' ms, left_match 0, nothing for AI",
              tuple(rr) == (120000, 0, 60000, 0) and tuple(rh) == (120000, 60000) and ai == 4)
        own = next((x for x in res.get(A.id, {}).get("riders", []) if x.get("id") == A.id), {})
        other = next((x for x in res.get(A.id, {}).get("riders", []) if x.get("id") == B.id), {})
        bself = next((x for x in res.get(B.id, {}).get("riders", []) if x.get("id") == B.id), {})
        check("race.results: own xp on own row only, level on each human's",
              own.get("xp", {}).get("gained") == sum(want_a.values()) and "xp" not in other
              and other.get("level") == level_of(total(B))[0] and own.get("level") == level_of(total(A))[0]
              and bself.get("xp", {}).get("gained") == sum(lb.values())
              and own["xp"]["level_up"] is True and own["xp"]["level"] == 2
              and {"kind": "title", "id": "fresh-tracks", "name": "Fresh Tracks"} in own["xp"]["unlocked"]
              and "xp" not in json.dumps(r1.results))
        check("race.results: the API's copy as the push", r1.results_for(A) == res.get(A.id))
        # 2. the same day again: the day's bonuses and discovery once; B faster (#1: rank-up); B faster still the
        # same day (no second rank-up); the next day C passes A (rank-up), and B's new best is a rank-up again only
        # if the place lifts
        r2, _ = race([A, B], 0, cross(0, 7300) + cross(1, 6900) + riding(1, [(0, 180000, 0, 0, 0),
                                                                           (1, 180000, 0, 0, 0)])
                     + standings([(1, 1, 6900, 1), (0, 2, 7300, 1)] + ai_rows(2, 7400)))
        la, lb = lines(r2, A), lines(r2, B)
        check("xp: the day's bonuses and discovery once; B's win", ("day_first", None) not in la
              and ("discovery", None) not in la and ("day_win", None) in lb and ("day_first", None) not in lb)
        check("xp: rank-up (B #2 -> #1)", lb.get(("rank_up", None)) == 50 and ("rank_up", None) not in la)
        rcd, _ = race([C, D], 0, cross(0, 7500) + cross(1, 7600) + standings([(0, 1, 7500, 1), (1, 2, 7600, 1)]
                                                                            + ai_rows(2, 7700)))
        check("xp: no rank-up for a first run on a board (no best before)", ("rank_up", None) not in lines(rcd, C)
              and ("rank_up", None) not in lines(rcd, D))

        def solo(acc, ticks):
            return race([acc], 0, cross(0, ticks) + standings([(0, 1, ticks, 1)] + ai_rows(1, 8000)))[0]
        d1, d2 = solo(D, 7300), solo(D, 6950)       # D #4 -> #3 (past C), then #3 -> #2 (past A) the same day
        check("xp: rank-up once per board a day", lines(d1, D).get(("rank_up", None)) == 50
              and ("rank_up", None) not in lines(d2, D))
        clock[0] += 86400
        d3, d4 = solo(D, 6800), solo(D, 6790)       # the next day: #2 -> #1, then a new best still #1
        check("xp: the next day a rank-up again; solo: half lines, no day or beat bonuses",
              lines(d3, D) == {("rank_up", None): 50, ("ride", 1): xp_round(20 * 4.5 * 0.5),
                               ("finish", 1): xp_round(20 * 4.5 * 0.3 * 0.5), ("match", None): 25})
        check("xp: a new best that keeps the place: no rank-up", ("rank_up", None) not in lines(d4, D))
        # 3. Free Ride with another human: 10 a minute, 30 minutes a day; alone nothing
        fr = "[race] race 1 free ride: the timer at race tick 36000; riders 2; finished 1 1\n"
        f1, _ = race([A, B], 14, fr + riding(1, [(0, 20 * 60000, 0, 0, 0), (1, 20 * 60000, 0, 0, 0)],
                                             "the free ride's end"), mode=4, minutes=21)
        f2, _ = race([A, B], 14, fr + riding(1, [(0, 20 * 60000, 0, 0, 0), (1, 5 * 60000, 0, 15 * 60000, 0)],
                                             "the free ride's end"), mode=4, minutes=21)
        f3, _ = race([A, B], 14, fr + riding(1, [(0, 20 * 60000, 0, 0, 0), (1, 20 * 60000, 0, 0, 0)],
                                             "the free ride's end"), mode=4, minutes=21)
        f4, _ = race([D], 14, fr.replace("riders 2; finished 1 1", "riders 1; finished 1") + riding(
            1, [(0, 20 * 60000, 0, 0, 0)], "the free ride's end"), mode=4, minutes=21)
        check("xp: Free Ride 10 a minute, capped at 30 minutes a day, alone nothing",
              lines(f1, A) == {("freeride", None): 200} and lines(f2, A) == {("freeride", None): 100}
              and lines(f3, A) == {} and lines(f2, B) == {("freeride", None): 50}
              and lines(f3, B) == {("freeride", None): 50} and lines(f4, D) == {})
        # 4. anti-AFK as the hub sees the riding line: the bot's and idle ms not paid; a held tuck all ride ms (the
        # server's rule: it moves); AUTO at the end nothing; back from AUTO: heat 1's minutes, no finish line there
        tuck, _ = race([D, E], 0, cross(0, 7000) + cross(1, 7100, bot=True)
                       + riding(1, [(0, 240000, 0, 0, 0), (1, 60000, 180000, 0, 1)])
                       + standings([(0, 1, 7000, 1), (1, 2, 7100, 1)] + ai_rows(2, 7300)))
        check("anti-AFK: a held tuck's 4 minutes paid; AUTO at the end: nothing", lines(tuck, D).get(("ride", 1))
              == xp_round(80 * 1.1) and lines(tuck, E) == {})
        # round R2 (Q-R16): a rider with no input at all rides Snow Jam to the finish (R1's measurement, RANKED.md
        # 12.2); pc/net's line now counts a neutral pad as idle at any speed: no minutes for it; a held tuck all
        still, _ = race([D, E], 0, cross(0, 14288) + cross(1, 13355)
                        + riding(1, [(0, 0, 0, 238133, 0), (1, 222583, 0, 0, 0)])
                        + standings([(0, 2, 14288, 1), (1, 1, 13355, 1)] + ai_rows(2, 14500)))
        check("anti-AFK (Q-R16): no input to the finish: no minutes for the idle stretch; a held tuck's all paid",
              lines(still, D).get(("ride", 1), 0) == 0 and lines(still, E).get(("ride", 1), 0) > 0)
        jam = (cross(0, 1200) + cross(1, 1300, bot=True)
               + "[match] heat 1 of 2 over at race tick 1434: 0: place 1, score 30000, dnf 0; 1: place 2, score 20000, "
                 "dnf 0\n" + riding(1, [(0, 120000, 0, 0, 0), (1, 60000, 30000, 0, 1)], "the heat's end")
               + cross(0, 3000) + cross(1, 3100)
               + "[match] heat 2 of 2 over at race tick 3434: 0: place 2, score 35000, dnf 0; 1: place 1, score 90000, "
                 "dnf 0\n" + riding(2, [(0, 120000, 0, 0, 0), (1, 120000, 0, 0, 0)])
               + "[race] race 1 format jam: event bigair, location 8, outcome win, winner 1; 0: score 65000, dnf 0, "
                 "auto 0, bot_ticks 0, spells 0, place 2, checkpoints 0, clock_ext 0; 1: score 110000, dnf 0, auto 0, "
                 "bot_ticks 900, spells 1, place 1, checkpoints 0, clock_ext 0\n")
        rj, _ = race([D, E], 8, jam + standings([(1, 1, 110000, 1), (0, 2, 65000, 1)]),
                     rules={"format": "jam", "heats": 2}, mode=2, minutes=6)
        le = lines(rj, E)
        check("anti-AFK: back from AUTO: heat 1's minutes, no finish there; heat 2 in full; the match",
              le.get(("ride", 1)) == xp_round(20 * 1.1) and ("finish", 1) not in le and ("finish", 2) in le
              and ("win", 2) in le and le.get(("match", None)) == 55)
        rend, _ = race([D, E], 0, riding(1, [(0, 90000, 0, 0, 0), (1, 90000, 0, 0, 0)], "the host's end")
                     + standings([(0, 1, 0, 0), (1, 2, 0, 0)] + [(s, s + 1, 0, 0) for s in range(2, 6)]),
                     ended=True)
        check("a match the host ended: its minutes, no finish, beat, win or match lines",
              set(lines(rend, D)) == {("ride", 1)} and lines(rend, D)[("ride", 1)] == xp_round(30 * 1.1))
        # 5. the rules on their own: a test race, ranked x1.25, nothing for a crashed race
        base = {"run_key": "k", "outcome": "finished", "board_why": "", "humans": 2, "ranked": None, "event": "race",
                "started_at": 1000.0, "ended_at": 1330.0, "board": "race-ara1"}
        rws = [{"slot": 0, "account_id": 1, "auto": 0, "left_match": None, "finished": 1, "place": 1, "ride_ms": None},
               {"slot": 1, "account_id": 2, "auto": 0, "left_match": None, "finished": 1, "place": 2, "ride_ms": None}]
        plain = sum(e["xp"] for e in xp_race(base, rws, [], {}) if e["account_id"] == 1 and e["reason"] == "ride")
        ranked = sum(e["xp"] for e in xp_race(dict(base, ranked="race"), rws, [], {}) if e["account_id"] == 1
                     and e["reason"] == "ride")
        check("rules: a test race nothing, a crashed race nothing, ranked x1.25, 5 min less 30 s of loading",
              xp_race(dict(base, board_why="a test race (--test-force-event)"), rws, [], {}) == []
              and xp_race(dict(base, outcome="crashed"), rws, [], {}) == []
              and plain == xp_round(20 * 5 * 1.1) and ranked == xp_round(20 * 5 * 1.1 * 1.25))
        # 6. --xp-rebuild: the same events again from the tables (live rank-ups, voids applied)
        with RECORDS.mu:
            before = RECORDS.db.execute("SELECT account_id, run_key, heat, reason, xp FROM xp_events ORDER BY "
                                        "account_id, run_key, heat, reason").fetchall()
        sys.stdout = io.StringIO()
        xp_rebuild(RECORDS, dry_run=True)
        dry = sys.stdout.getvalue()
        xp_rebuild(RECORDS)
        sys.stdout = out
        with RECORDS.mu:
            after = RECORDS.db.execute("SELECT account_id, run_key, heat, reason, xp FROM xp_events ORDER BY "
                                       "account_id, run_key, heat, reason").fetchall()
        check("--xp-rebuild: the live events again (dry run: unchanged, printed)", [tuple(x) for x in before]
              == [tuple(x) for x in after] and "0 account(s) changed (dry run" in dry)
        with RECORDS.mu, RECORDS.tx():
            RECORDS.db.execute("INSERT INTO voids VALUES (?, ?, 'xp', ?, 'test', 'a test', NULL)",
                               (r1.run_key, B.id, clock[0]))
        sys.stdout = io.StringIO()
        xp_rebuild(RECORDS)
        sys.stdout = out
        check("--xp-rebuild: a voided rider's race out", lines(r1, B) == {} and lines(r1, A) == want_a)
        # 7. the profile: everyone hidden to others before the prefs import; the rider sees their own
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        tok_a, tok_b = issue(A, None)["access"], issue(B, None)["access"]

        def call(path, token="", method="GET", body=None, etag=""):
            h = {"Authorization": "Bearer " + token} if token else {}
            if etag:
                h["If-None-Match"] = etag
            data = None if body is None else json.dumps(body).encode()
            if data is not None:
                h["Content-Type"] = "application/json"
            req = urllib.request.Request(f"http://127.0.0.1:{port}{path}", data=data, headers=h, method=method)
            try:
                with urllib.request.urlopen(req, timeout=5) as resp:
                    raw, st, hd = resp.read(), resp.status, resp.headers
            except urllib.error.HTTPError as e:
                raw, st, hd = e.read(), e.code, e.headers
            return st, (json.loads(raw) if raw else None), hd, raw.decode(errors="replace")

        def no_ids(raw):
            return all(str(a.id) not in raw for a in accs) and "account_id" not in raw

        st, d, hd, raw = call("/v1/riders/rider_a/profile")
        check("profile: public, case-blind; everyone hidden before the import (every hidden field null)",
              st == 200 and d["rider"]["name"] == "Rider_A" and d["rider"]["hidden"] is True
              and d["totals"] is None and d["courses"] is None and d["recent"] is None
              and hd.get("Cache-Control") == "public, max-age=60" and no_ids(raw))
        check("profile: another rider's level only (no XP numbers), no private part",
              d["level"] == {"level": level_of(total(A))[0]} and "private" not in d and '"xp"' not in raw
              and "into_level" not in raw)
        check("profile: the records and the ranks (R1: locked below level 5, unranked from it)",
              d["records"]["total"] >= 1 and d["records"]["top"][0]["board"] == "race-ara1"
              and d["ranked"]["season"]["id"] == "alpha" and d["ranked"]["race"]["state"] in ("locked", "unranked")
              and d["ranked"]["race"]["state"] == ("locked" if level_of(total(A))[0] < RANKED_GATE else "unranked"))
        st2, _, _, _ = call("/v1/riders/rider_a/profile", etag=hd.get("ETag", ""))
        check("profile: the ETag (304)", st2 == 304)
        st, d, hd, raw = call("/v1/riders/Rider_A/profile", tok_b)
        check("profile: signed in as another: hidden, `you` false, private no-store", st == 200
              and d["rider"]["you"] is False and d["totals"] is None and hd.get("Cache-Control") == "private, no-store"
              and no_ids(raw))
        st, d, hd, raw = call("/v1/me/profile", tok_a)
        check("profile: /v1/me/profile: every stat, the level's numbers, the XP lines, owned unlocks, prefs",
              st == 200 and d["rider"]["you"] is True and d["rider"]["hidden"] is False
              and d["totals"]["races"] >= 5 and d["level"]["xp"] == total(A)
              and d["level"]["next_unlock"]["level"] > d["level"]["level"] and d["private"]["xp_lines"]
              and "fresh-tracks" in d["private"]["owned"]["titles"] and d["private"]["prefs"]["hidden"] is False
              and d["recent"][0]["xp"] >= 0 and d["courses"][0]["races"] >= 1 and no_ids(raw))
        check("profile: errors (unknown rider, season; signed out; a write)", call("/v1/riders/nobody/profile")[0]
              == 404 and call("/v1/riders/Rider_A/profile?season=nope")[0] == 404
              and call("/v1/me/profile")[0] == 401 and call("/v1/riders/Rider_A/profile", method="POST",
                                                            body={})[0] == 405)
        # 8. the prefs' import: web.db's private rider (B) hidden from the first start, any hide wins (C hid in game)
        S.prefs_imported_at = 0.0
        st, d, _, _ = call("/v1/me/profile/prefs", tok_a, "PUT", {"title": "fresh-tracks", "banner": 3})
        check("prefs: PUT an owned title and banner", st == 200 and d["prefs"]["title"] == "fresh-tracks"
              and d["prefs"]["banner"] == 3)
        check("prefs: refused: a title not earned, a bad type, an unknown field, another's run",
              call("/v1/me/profile/prefs", tok_a, "PUT", {"title": "summit"})[0] == 400
              and call("/v1/me/profile/prefs", tok_a, "PUT", {"hidden": 1})[0] == 400
              and call("/v1/me/profile/prefs", tok_a, "PUT", {"colour": 1})[0] == 400
              and call("/v1/me/profile/prefs", tok_a, "PUT", {"featured_run": 999999})[0] == 400)
        C.prefs = dict(prefs_of(C), hidden=True)
        web = os.path.join(tmp, "web.db")
        wdb = sqlite3.connect(web)
        wdb.executescript("CREATE TABLE profile_prefs (account_id INTEGER PRIMARY KEY, races_public INTEGER NOT NULL "
                          "DEFAULT 1, updated_at INTEGER NOT NULL);")
        wdb.executemany("INSERT INTO profile_prefs VALUES (?, ?, 0)", [(B.id, 0), (C.id, 1), (A.id, 1)])
        wdb.commit()
        wdb.close()
        check("prefs: before the import, every profile hidden to others",
              all(profile_hidden(a, None) and profile_hidden(a, E.id) for a in accs if a is not E)
              and not profile_hidden(A, A.id))
        import_profile_prefs(web)
        check("prefs: the import (any hide wins): B private on the website, C hid in the game, A public",
              profile_hidden(B, None) and profile_hidden(C, None) and not profile_hidden(A, None)
              and S.prefs_imported_at > 0)
        st, d, _, raw = call("/v1/riders/Rider_A/profile")
        check("profile: public after the import: totals, courses, recent; still no XP numbers or ids", st == 200
              and d["rider"]["hidden"] is False and d["totals"]["races"] >= 5 and d["recent"] and d["courses"]
              and d["rider"]["title"] == {"id": "fresh-tracks", "name": "Fresh Tracks"} and d["rider"]["banner"] == 3
              and '"xp"' not in raw and no_ids(raw))
        st, d, _, _ = call("/v1/riders/Rider_B/profile", tok_a)
        check("profile: B (website private) hidden to A after the import", st == 200 and d["totals"] is None
              and d["rider"]["hidden"] is True)
        st, d, _, _ = call("/v1/me/profile/prefs", tok_b, "PUT", {"hidden": False})
        check("prefs: B shows its stats again in the game", st == 200 and not profile_hidden(B, None))
        # 9. the internal mirror: GET with ?viewer= (the rider's own: private), PUT the website's /account choice
        got = internal_reads(["accounts", str(A.id), "profile"], Query(f"viewer={B.id}"), lambda o: (200, o, {}))
        mine = internal_reads(["accounts", str(A.id), "profile"], Query(f"viewer={A.id}"), lambda o: (200, o, {}))
        check("internal: the profile as a viewer sees it; the rider's own with the private part",
              got[1]["rider"]["you"] is False and "private" not in got[1]
              and mine[1]["private"]["prefs"]["banner"] == 3)
        who = {"actor": "test", "reason": "a test", "rid": ""}
        w1 = internal_writes("PUT", ["accounts", str(A.id), "profile-prefs"], {"hidden": True}, who, "/i/v1/x")
        w2 = internal_writes("PUT", ["accounts", str(A.id), "profile-prefs"], {"hidden": True}, who, "/i/v1/x")
        check("internal: PUT profile-prefs (changed, then not)", w1[1]["changed"] is True and w2[1]["changed"] is False
              and profile_hidden(A, None))
        # 10. the export and a deletion
        exp = export_json(A)["export"]
        check("export: the level, every XP event, the unlocks, the prefs", exp["level"]["xp"] == total(A)
              and len(exp["xp_events"]) >= 8 and exp["unlocks"] and exp["prefs"]["hidden"] is True)
        account_delete(D)
        with RECORDS.mu:
            left = sum(RECORDS.db.execute(f"SELECT COUNT(*) FROM {t} WHERE account_id = ?", (D.id,)).fetchone()[0]
                       for t in ("xp_events", "levels", "unlocks"))
            races_kept = RECORDS.db.execute("SELECT COUNT(*) FROM race_riders WHERE account_id = ?",
                                            (D.id,)).fetchone()[0]
        check("deletion: XP, level and unlocks gone, its races kept", left == 0 and races_kept > 0)
        httpd.shutdown()
        httpd.server_close()
        RECORDS.db.close()
        # 11. the backfill on a schema-2 file: test races out, discovery from races, minutes = length less 30 s, no
        # rank-up; idempotent at the next start
        old = os.path.join(tmp, "old.db")
        db = sqlite3.connect(old)
        db.executescript(Records.SCHEMA)
        db.execute("INSERT INTO meta VALUES ('schema_version', '2')")
        db.execute("INSERT INTO epochs VALUES ('alpha', 'Alpha', 0, NULL)")
        t0 = FIXTURE_T0 + 12 * 3600

        def old_race(key, t, humans, board, why="", event="race", outcome="finished"):
            db.execute("INSERT INTO races (run_key, started_at, ended_at, outcome, pack, location, event, humans, ai, "
                       "heats, epoch, board, board_why) VALUES (?, ?, ?, ?, -1, 0, ?, ?, ?, 1, 'alpha', ?, ?)",
                       (key, t, t + 330, outcome, event, len(humans), 6 - len(humans), board, why))
            for s, (aid, place, fin, auto) in enumerate(humans):
                db.execute("INSERT INTO race_riders (run_key, slot, account_id, name_at_time, character, place, "
                           "finished, dnf, auto, time_ms, score) VALUES (?, ?, ?, 'x', 0, ?, ?, ?, ?, 100000, -1)",
                           (key, s, aid, place, fin, int(not fin), auto))
                db.execute("INSERT INTO race_heats VALUES (?, 1, ?, ?, 100000, ?, ?)", (key, s, place, int(not fin),
                                                                                        1 if auto else 0))
        a1, a2 = A.id, B.id
        old_race("b1", t0, [(a1, 1, 1, 0), (a2, 2, 1, 0)], "race-ara1")
        old_race("b2", t0 + 600, [(a1, 2, 1, 0), (a2, 1, 1, 0)], "race-ara1")
        old_race("b3", t0 + 1200, [(a1, 1, 1, 0)], "race-bra2", why="a test race (--test-force-event)")
        old_race("b4", t0 + 1800, [(a1, 1, 1, 0), (a2, 2, 1, 1)], "race-cra3")
        old_race("b5", t0 + 2400, [(D.id, 1, 1, 0), (a1, 2, 1, 0)], "race-dra4")    # (D deleted: nothing for D)
        db.commit()
        db.close()
        RECORDS = Records(old, "alpha")
        with RECORDS.mu:
            ev = RECORDS.db.execute("SELECT account_id, run_key, reason, xp, source FROM xp_events ORDER BY "
                                    "id").fetchall()
            lv = {r[0]: r[1] for r in RECORDS.db.execute("SELECT account_id, xp FROM levels")}
        one = [e for e in ev if e[0] == a1]
        check("backfill: source backfill, no rank-up, the test race out",
              ev and all(e[4] == "backfill" for e in ev) and not [e for e in ev if e[2] == "rank_up"]
              and not [e for e in ev if e[1] == "b3"])
        check("backfill: discovery from the races (once per board), minutes = the race less 30 s",
              sorted(e[1] for e in one if e[2] == "discovery") == ["b1", "b4", "b5"]
              and [e[3] for e in one if e[1] == "b1" and e[2] == "ride"] == [xp_round(100 * 1.1)])
        check("backfill: AUTO at the finish: nothing for that race", not [e for e in ev if e[0] == a2 and e[1] == "b4"])
        check("backfill: a deleted account nothing, no level", not [e for e in ev if e[0] == D.id] and D.id not in lv)
        check("backfill: levels", lv.get(a1) == sum(e[3] for e in one) and lv.get(a2, 0) > 0)
        n = len(ev)
        RECORDS.db.close()
        RECORDS = Records(old, "alpha")
        with RECORDS.mu:
            again = RECORDS.db.execute("SELECT COUNT(*) FROM xp_events").fetchone()[0]
        check("backfill: idempotent (the next start adds nothing)", again == n)
        RECORDS.db.close()
    except Exception as e:
        import traceback
        fails.append(f"exception: {type(e).__name__}: {e} {traceback.format_exc()[-600:]}")
    finally:
        time.time = real_time
        sys.stdout = real
        ARGS.rate, ARGS.crash_dir = rate, crash
        RECORDS = None
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("xp self-test FAILED:", f)
    print(f"xp self-test: {'OK' if not fails else 'FAILED'} (each XP reason from made-up server logs, anti-AFK, "
          "rank-up and Free Ride's day, race.results, the backfill and --xp-rebuild, the profile API, hidden until "
          "the prefs import, the import's merge, the prefs, the internal mirror, export, deletion)")
    return bool(fails)


# ---- round TO: the Track Packs' made-up pack set (the self-test's, --fixture-packs') and the self-test ------------

def packs_fixture_set(root, second=False):
    """A made-up pack set at ROOT (ROOT/{ssx,tricky}/manifest.json and DATA/WORLDS/ files of a few made-up bytes: no
    game data), shaped as tools/tracks/convert_pack.py writes one: SSX (2000)'s Snow Dream (Race, Slopestyle, Free
    Ride) and Untracked (Free Ride only); SSX Tricky's Garibaldi (all three), Snowdream (no freestyle world: Race and
    Free Ride) and Untracked (a freestyle world with no Showoff clock: Free Ride only). SECOND: Garibaldi as another
    conversion (its content hash differs). @return ROOT"""
    tracks = {"ssx": [("OG_SNOW", "Snow Dream", 2, 8845, "RSF"), ("OG_UNTRACK", "Untracked", 9, 0, "F")],
              "tricky": [("TRK_GARI", "Garibaldi", 1, 12000, "RSF"), ("TRK_SNOW", "Snowdream", 2, 0, "RF"),
                         ("TRK_UNTRACK", "Untracked", 9, 0, "SF")]}
    names = {"R": "race", "S": "freestyle", "F": "freeride"}
    for game, rows in tracks.items():
        worlds = os.path.join(root, game, "DATA", "WORLDS")
        os.makedirs(worlds, exist_ok=True)
        for f in os.listdir(worlds):
            os.remove(os.path.join(worlds, f))
        out = {}
        for engine, title, order, clock, kinds in rows:
            label = f"{engine} {'second' if second and engine == 'TRK_GARI' else 'first'} conversion"
            files = {f"{engine}.JSON": json.dumps({"engine": engine, "title": title, "order": order}).encode()}
            files.update({f"{engine}_{k}.BIG": f"made-up {names[k]} world of {label}".encode() for k in kinds})
            for n, data in files.items():
                with open(os.path.join(worlds, n), "wb") as f:
                    f.write(data)
            out[engine] = {"title": title, "modes": [names[k] for k in kinds], "order": order, "clock": clock,
                           "hash": hashlib.blake2b(label.encode(), digest_size=32).hexdigest(),
                           "files": {n: hashlib.blake2b(d, digest_size=32).hexdigest()
                                     for n, d in sorted(files.items())}}
        with open(os.path.join(root, game, "manifest.json"), "w", newline="\n") as f:
            json.dump({"format": 1, "pack": game, "converter": "0" * 64, "serial": "", "tracks": out, "missing": []},
                      f, indent=1, sort_keys=True)
    return root


def packs_self_test():
    """Round TO (alpha A7): the Track Packs on a made-up pack set (packs_fixture_set): the catalogue (the menu's
    order, the modes a track's worlds and Showoff clock allow), the lobby's checks (a member without the track or with
    another conversion marked; the host's start refused with their names, then allowed), PUT /v1/me/tracks, the
    descriptor's track line (Race, Slopestyle, Free Ride; the race server's own checks pass), the pack folder the race
    server mounts and its sandbox's --ro, the boards (ids, names, the order, an older conversion's kept with current
    false), board_of, the records of a pack race (Free Ride none) and the races' board filter."""
    global S, RECORDS, start_race
    import io
    import types
    S = State()
    keep = {k: getattr(ARGS, k) for k in ("state", "builds", "data", "alpha", "test_force_event", "track", "showoff",
                                          "sandbox", "exe", "sandbox_ro", "sandbox_optional", "packs")}
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.test_force_event = None, "", "", False, None
    ARGS.track = ARGS.showoff = None
    tmp = tempfile.mkdtemp(prefix="ssx3_packs_test_")
    out, real, real_start = io.StringIO(), sys.stdout, start_race
    fails, started = [], []

    def check(what, cond):
        if not cond:
            fails.append(what)

    def call(acc, method, path, body=None):
        try:
            return 200, route(method, path, acc, body or {})
        except Fail as e:
            return e.status, {"error": e.word, "message": e.message}

    def run(humans, track, rules=None, text=""):
        lb = types.SimpleNamespace(code="TOTEST", host=humans[0], settings={"empty_slots": 0})
        r = Race(humans, dict(track), lb, rules)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write("[build] ALPHA 0.7.0 (0123abcd), build id 0.7.0-alpha+0123abcd\n" + text)
        r.proc = None
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        r.record_heats()
        r.finish()
        for a in humans:
            a.race = a.events = None
        return r

    sys.stdout = out
    try:
        RECORDS = Records(os.path.join(tmp, "results.db"), "alpha")
        root = packs_fixture_set(os.path.join(tmp, "set"))
        n = packs_load(root)
        engines = [r["engine"] for r in PACKS["tracks"]]
        check(f"catalogue: the menu's order ({engines})",
              engines == ["OG_SNOW", "OG_UNTRACK", "TRK_GARI", "TRK_SNOW", "TRK_UNTRACK"] and n == 5)
        modes = {r["engine"]: r["modes"] for r in PACKS["tracks"]}
        check(f"catalogue: the modes ({modes})", modes == {
            "OG_SNOW": ("race", "jam", "showoff", "freeride"), "OG_UNTRACK": ("freeride",),
            "TRK_GARI": ("race", "jam", "showoff", "freeride"), "TRK_SNOW": ("race", "freeride"),
            "TRK_UNTRACK": ("freeride",)})
        gari = pack_row({"pack": 1, "engine": "TRK_GARI"})
        h16 = gari["hash"][:PACK_HASH_SHOWN]
        T = lambda e, m=0, p=1: {"pack": p, "engine": e, "mode": m, "title": "?", "location": 3, "type": "pack"}  # noqa
        check("track_problem: Garibaldi's Race, Slopestyle and Free Ride run",
              not track_problem(T("TRK_GARI")) and not track_problem(T("TRK_GARI", 1))
              and not track_problem(T("TRK_GARI", 4)))
        check("track_problem: no Slopestyle on Tricky's Untracked (no Showoff clock)",
              "Slopestyle" in (track_problem(T("TRK_UNTRACK", 1)) or ""))
        check("track_problem: no Big Air on a pack track", track_problem(T("TRK_GARI", 2)) is not None)
        check("track_problem: a track the hub lacks", "isn't one of this hub's" in (track_problem(T("TRK_ALASKA"))
                                                                                       or ""))
        check("track_problem: SSX (2000) is pack 0", not track_problem(T("OG_SNOW", 0, 0))
              and track_problem(T("OG_SNOW", 0, 1)) is not None)
        # PUT /v1/me/tracks and GET /v1/me
        A, B, C, D = (Account(9300001 + i, f"Pack_{x}", "email") for i, x in enumerate("ABCD"))
        for a in (A, B, C, D):
            a.name_set = True
            S.accounts[a.id] = a
        for bad in ([], {"tracks": []}, {"tracks": {"trk gari": h16}}, {"tracks": {"TRK_GARI": "XYZ"}},
                    {"tracks": {f"E{i}": h16 for i in range(PACK_TRACKS_MAX + 1)}}):
            st, _ = call(A, "PUT", "/v1/me/tracks", bad) if isinstance(bad, dict) else (400, None)
            check(f"PUT /v1/me/tracks refuses {str(bad)[:40]}", st == 400)
        st, got = call(A, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": gari["hash"], "OG_SNOW": "00" * 8}})
        mine = {t["engine"]: t for t in got.get("me", {}).get("tracks", [])}
        check("PUT /v1/me/tracks: the catalogue with what A lacks", st == 200 and len(mine) == 5
              and mine["TRK_GARI"]["needs"] == "" and mine["OG_SNOW"]["needs"] == "update"
              and mine["TRK_SNOW"]["needs"] == "pack" and mine["TRK_GARI"]["hash"] == h16
              and mine["TRK_GARI"]["game"] == "tricky" and mine["TRK_GARI"]["modes"] == list(modes["TRK_GARI"]))
        check("GET /v1/me: the catalogue", len(call(A, "GET", "/v1/me")[1].get("me", {}).get("tracks", [])) == 5)
        call(C, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": "ab" * 8}})
        # a lobby on Garibaldi: B lacks it, C has another conversion
        st, got = call(A, "POST", "/v1/lobbies", {"settings": {"track": T("TRK_GARI")}})
        lt = got.get("lobby", {}).get("settings", {}).get("track", {})
        check(f"lobby: the catalogue's track ({lt})", st == 200 and lt.get("title") == "Garibaldi"
              and lt.get("location") == 22 and lt.get("type") == "pack" and lt.get("engine") == "TRK_GARI")
        lb = A.lobby
        for a in (B, C):
            call(a, "POST", f"/v1/lobbies/{lb.code}/join")
        needs = {m["name"]: m["needs"] for m in lb.json()["members"]}
        check(f"lobby: the marks ({needs})", needs == {"Pack_A": "", "Pack_B": "pack", "Pack_C": "update"})
        for a in (A, B, C):
            call(a, "POST", f"/v1/lobbies/{lb.id}/ready", {"ready": True})
        start_race = lambda humans, track, lobby, rules=None: started.append((humans, track, rules))  # noqa: E731
        st, got = call(A, "POST", f"/v1/lobbies/{lb.id}/start")
        check(f"start refused: {got.get('message')}", st == 409 and got.get("error") == "track_missing"
              and got.get("message") == "Pack_B needs SSX Tricky for Garibaldi; Pack_C needs to update SSX Tricky "
              "(Track Packs)." and not started)
        many = [(Account(9000 + i, f"Long_Name_{i:02d}"), "pack" if i % 2 else "update") for i in range(5)]
        words = pack_need_words(many, lb.settings["track"])
        check(f"start refused, five long names: {words!r}", len(words) <= PACK_WORDS_MAX
              and words.startswith("5 riders need SSX Tricky for Garibaldi"))
        call(B, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": gari["hash"]}})
        call(C, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": h16}})
        check("lobby: no marks once they have it", not any(m["needs"] for m in lb.json()["members"]))
        st, got = call(A, "POST", f"/v1/lobbies/{lb.id}/start")
        check(f"start allowed ({st} {got.get('message')})", st == 200 and len(started) == 1
              and started[0][1].get("engine") == "TRK_GARI")
        st, got = call(A, "PUT", f"/v1/lobbies/{lb.id}/settings", {"track": T("TRK_UNTRACK", 1), "event":
                                                                      "slopestyle"})
        check("settings: Slopestyle on Untracked refused", st == 409)
        st, got = call(A, "PUT", f"/v1/lobbies/{lb.id}/settings", {"track": T("TRK_UNTRACK", 4)})
        check("settings: Free Ride on Untracked", st == 200 and lb.settings["track"]["engine"] == "TRK_UNTRACK"
              and lb.settings["track"]["location"] == 22)
        start_race = real_start
        # the descriptor, the mount, the sandbox
        for mode, event, rules, world in ((0, "race", None, "race"), (1, "slopestyle", {"format": "jam", "heats": 2},
                                                                       "freestyle"), (4, "freeride", None, "freeride")):
            r = Race([A, B], T("TRK_GARI", mode), types.SimpleNamespace(code="TOTEST", host=A, settings={}), rules)
            d = r.descriptor()
            check(f"descriptor {event}: location 22, path 2, the track line",
                  "location 22\n" in d and "path 2\n" in d and f"track tricky TRK_GARI {world} {gari['hash']}\n" in d)
            check(f"descriptor {event}: the race server's checks pass ({descriptor_problem(d)})",
                  descriptor_problem(d) is None)
            check(f"descriptor {event}: Free Ride's line", ("freeride 1\n" in d) == (event == "freeride"))
            check(f"board_of {event}", board_of(r)[0] == (None if event == "freeride" else pack_board_id(event, gari)))
        r = Race([A], T("TRK_GARI"), None, None)
        r.dir = os.path.join(tmp, "launch")
        os.makedirs(r.dir)
        r.log_path, r.pack_dir = os.path.join(r.dir, "server.log"), pack_row(r.track)["dir"]
        r.env = {"SSX3_CTL": os.path.join(r.dir, "server.ctl"), "SSX3_ISO": "/discs/ssx3_usa.iso"}
        argv = []

        class FakePopen:
            def __init__(self, a, **kw):
                argv.extend(a)
                self.pid = 0
        ARGS.sandbox, ARGS.exe, ARGS.sandbox_ro, ARGS.sandbox_optional = "race_sandbox.py", "/x/ssx3_server", [], False
        real_popen, subprocess.Popen = subprocess.Popen, FakePopen
        try:
            r.launch()
        finally:
            subprocess.Popen = real_popen
            ARGS.sandbox, ARGS.exe = keep["sandbox"], keep["exe"]
        check(f"the sandbox reads the pack ({argv})", r.pack_dir == os.path.join(os.path.realpath(root), "tricky")
              and argv[argv.index(r.pack_dir) - 1] == "--ro" and "--rw" not in argv)
        # the boards
        ids = [b for b in BOARDS]
        ssx3 = [b["id"] for b in board_catalogue()]
        snow = pack_row({"pack": 0, "engine": "OG_SNOW"})
        tsnow = pack_row({"pack": 1, "engine": "TRK_SNOW"})
        want = [pack_board_id("race", snow), pack_board_id("slopestyle", snow), pack_board_id("race", gari),
                pack_board_id("slopestyle", gari), pack_board_id("race", tsnow)]
        check(f"boards: SSX 3's, then the packs' in the menu's order ({ids[len(ssx3):]})",
              ids == ssx3 + want and all(re.fullmatch(r"[a-z0-9-]{1,40}", b) for b in ids))
        g = BOARDS[pack_board_id("race", gari)]
        check(f"boards: Garibaldi's ({g})", g["name"] == "Garibaldi (SSX Tricky) - Race" and g["game"] == "tricky"
              and g["pack"] == 1 and g["location"] == 22 and g["peak"] is None and g["engine"] == "TRK_GARI"
              and g["hash"] == gari["hash"][:12] and g["current"] is True and g["id"] == f"race-tricky-{g['hash']}")
        check("boards: SSX 3's current, no hash", all(BOARDS[b]["current"] and BOARDS[b]["hash"] == "" for b in ssx3))
        # the records: a Race and a Slopestyle Jam on Garibaldi count; Free Ride does not
        cross = "[net] server: slot {} crossed the finish line at race tick {} (the player driving; the bot drove " \
            "0 ticks)\n"
        txt = cross.format(0, 7000) + cross.format(1, 7300) + "[race] race 1 standings (rider: place, final score): " \
            "0: place 1, score 7000; 1: place 2, score 7300\n[race] race 1 characters (rider: character): 0: 1; 1: 2\n"
        r1 = run([A, B], T("TRK_GARI"), {"ai": False}, txt)
        jam = cross.format(0, 1200) + cross.format(1, 1300) + "[race] race 1 format jam: event slopestyle, " \
            "location 22, outcome win, winner 1; 0: score 30000, dnf 0, auto 0, bot_ticks 0, spells 0, place 2, " \
            "checkpoints 0, clock_ext 0; 1: score 41000, dnf 0, auto 0, bot_ticks 0, spells 0, place 1, " \
            "checkpoints 0, clock_ext 0\n[race] race 1 standings (rider: place, final score): 0: place 2, score " \
            "30000; 1: place 1, score 41000\n[race] race 1 characters (rider: character): 0: 1; 1: 2\n"
        run([A, B], T("TRK_GARI", 1), {"format": "jam"}, jam)
        run([A, B], T("TRK_GARI", 4), {"session": 300}, "")
        with RECORDS.mu:
            runs = RECORDS.db.execute("SELECT board, COUNT(*) FROM runs GROUP BY board ORDER BY board").fetchall()
            fr = RECORDS.db.execute("SELECT board, board_why FROM races WHERE event = 'freeride'").fetchone()
        check(f"records: Garibaldi's Race and Jam boards ({[tuple(x) for x in runs]})",
              [tuple(x) for x in runs] == sorted([(pack_board_id("race", gari), 2),
                                                  (pack_board_id("slopestyle", gari), 2)]))
        check(f"records: Free Ride none ({tuple(fr) if fr else None})", fr is not None and fr["board"] is None
              and "Free Ride" in (fr["board_why"] or ""))
        page = RECORDS.race_page(board=pack_board_id("race", gari))
        check("races: the board filter", [x["run_key"] for x in page] == [r1.run_key])
        bj = bests_json(A.id)["bests"]
        check(f"bests: the game ({[(x['board'], x['game']) for x in bj]})", len(bj) == 2
              and all(x["game"] == "tricky" for x in bj))
        # another conversion of Garibaldi: new boards; the old ones kept, current false, after the current ones
        packs_fixture_set(root, second=True)
        packs_load(root)
        gari2 = pack_row({"pack": 1, "engine": "TRK_GARI"})
        old = [b for b in BOARDS.values() if not b["current"]]
        check(f"reload: Garibaldi's new hash ({gari2['hash'][:12]})", gari2["hash"] != gari["hash"]
              and pack_board_id("race", gari2) in BOARDS)
        check(f"reload: the old boards kept, not current, last ({[b['id'] for b in old]})",
              sorted(b["id"] for b in old) == sorted([pack_board_id("race", gari), pack_board_id("slopestyle", gari)])
              and list(BOARDS)[-2:] == [b["id"] for b in old])
        r = Race([A, B], T("TRK_GARI"), None, None)
        check("reload: a new race on the new board", board_of(r)[0] == pack_board_id("race", gari2))
        needs = {t["engine"]: t["needs"] for t in me_json(A, packs=True)["tracks"]}
        check(f"reload: A now needs an update ({needs['TRK_GARI']})", needs["TRK_GARI"] == "update")
        # no pack set: SSX 3's boards, the old pack boards not current; pack tracks refused
        packs_load("")
        check("no packs: pack tracks refused", track_problem(T("TRK_GARI")) is not None and not PACKS["tracks"])
        check("no packs: SSX 3's boards current, the pack boards kept as not current",
              all(BOARDS[b]["current"] for b in ssx3) and not any(b["current"] for b in BOARDS.values()
                                                                    if b["game"] != "ssx3"))
    except Exception as e:                      # (a test's own error: reported, never hidden)
        import traceback
        fails.append(f"{e.__class__.__name__}: {e} ({traceback.format_exc().splitlines()[-3].strip()})")
    finally:
        start_race = real_start
        sys.stdout = real
        for k, v in keep.items():
            setattr(ARGS, k, v)
        PACKS.update(dir="", set="", tracks=[], notes=[])
        RECORDS = None
        BOARDS.clear()
        BOARDS.update((b["id"], b) for b in board_catalogue())
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("packs self-test FAILED:", f)
    print("packs self-test: OK (the catalogue, the lobby's marks and start, PUT /v1/me/tracks, the descriptor, the "
          "sandbox's --ro, the boards, the records, a reload)" if not fails else "packs self-test: FAILED")
    if fails:
        print(out.getvalue()[-3000:])
    return 1 if fails else 0


def records_self_test():
    """Round LB1 (fork issue #20): the records end to end, on a temporary file: races from made-up server logs (the
    lines pc/net writes) through Race.record_heats / finish; eligibility (DNF, AUTO, Free Ride, a test race and a
    0-point run left out; a match's heats each a run; round LE: contact off, any AI count and Showoff counted, a
    Showoff's rows `format` showoff; the format derived, the file still schema 2); each account's best; the badges in
    race.results (L2);
    epochs; the API v1 (public reads, around=me, /v1/me/records, paging, the ETag, the errors; no account id in any
    reply; the current name, "Deleted rider"); moderation (a run, an account on a board, restore; the log); the
    consistent copy; the offline dump."""
    global S, RECORDS
    import io
    import types
    S = State()
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.test_force_event = None, "", "", False, None
    rate, ARGS.rate = ARGS.rate, (1000.0, 1000.0)
    tmp = tempfile.mkdtemp(prefix="ssx3_records_test_")
    out, real = io.StringIO(), sys.stdout
    fails = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = []
    for i, name in enumerate(["Rider_A", "Rider_B", "Rider_C", "Rider_D"]):
        a = Account(9100001 + i, name, "email")
        S.accounts[a.id] = a
        accs.append(a)
    A, B, C, D = accs
    lobby = types.SimpleNamespace(code="LB1TST", host=A, settings={"empty_slots": 0})
    build = "[build] ALPHA 0.5.0 (0123abcd), build id 0.5.0-alpha+0123abcd\n"

    def cross(slot, tick, bot=False):
        return (f"[net] server: slot {slot} crossed the finish line at race tick {tick} "
                f"(the {'bot' if bot else 'player'} driving; the bot drove {900 if bot else 0} ticks)\n")

    def race(humans, loc, text, rules=None, mode=0, lb=lobby):
        track = {"pack": -1, "location": loc, "engine": "", "title": f"loc {loc}", "mode": mode}
        r = Race(humans, track, lb, rules)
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
        with RECORDS.mu:
            return RECORDS.db.execute("SELECT account_id, value, heat FROM runs WHERE board = ? ORDER BY id",
                                      (board,)).fetchall()

    sys.stdout = out
    try:
        RECORDS = Records(os.path.join(tmp, "results.db"), "alpha")
        check("catalogue: Snow Jam's race board", BOARDS.get("race-ara1", {}).get("kind") == "time_ms")
        check("catalogue: no Showoff or Free Ride board", not [b for b in BOARDS if "showoff" in b or "freeride" in b])
        check("catalogue: Big Air Jam, Peak 1 Race", "bigair-aba1" in BOARDS and "peakrace-abc1" in BOARDS
              and BOARDS["peakrace-abc1"]["name"] == "Peak 1 Race")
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
        with RECORDS.mu:
            riders = RECORDS.db.execute("SELECT COUNT(*), SUM(account_id IS NULL) FROM race_riders WHERE run_key = ?",
                                        (r1.run_key,)).fetchone()
            row = RECORDS.db.execute("SELECT outcome, board, build, humans, ai FROM races WHERE run_key = ?",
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
              and [(x["account_id"], x["value"]) for x in RECORDS.board_rows("superpipe-bhp1", "alpha")]
              == [(B.id, 6000), (D.id, 3500)])
        race([C, D], 14, "[race] race 1 free ride: the timer at race tick 36000; riders 2; finished 1 1\n", mode=4)
        ARGS.test_force_event = "bigair"
        r_t = Race([D], {"pack": -1, "location": 0, "mode": 0, "title": "t"}, lobby)
        ARGS.test_force_event = None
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
        with RECORDS.mu:
            nh = RECORDS.db.execute("SELECT COUNT(*) FROM race_heats WHERE run_key = ?", (rj.run_key,)).fetchone()[0]
        check("heats: race_heats 2 x 3", nh == 6)
        # 4b. round SJ: a solo Jam (a private lobby's Jam of one: Launch Time's Big Air) is a run like any Jam's
        _, res = race([B], 9, cross(0, 2000) + standings([(0, 1, 7000, 1)], [(0, 2)])
                      + "[race] race 1 format jam: event bigair, location 9, outcome win, winner 0; 0: score 7000, "
                        "dnf 0, auto 0, bot_ticks 0, spells 0, place 1, checkpoints 0, clock_ext 0\n",
                      rules={"format": "jam", "heats": 1}, mode=2)
        rb = res.get(B.id, {}).get("riders", [{}])[0]
        check("solo: a Jam of one recorded (#1, new best)", [(x[0], x[1]) for x in board_runs("bigair-cba2")]
              == [(B.id, 7000)] and rb.get("rank") == 1 and rb.get("new_best") is True)
        # 5. the API v1 on a loopback port
        A.name, D.name_set = "Rider_A2", True                       # a rename: the board shows the current name
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        tok_a = issue(A, None)["access"]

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
        check("api: top=2, each board's first rows as its page", st == 200 and len(tops) == len(BOARDS)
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
        st, d, _, _ = call("/v1/me/records", issue(C, None)["access"])
        mine = {x["board"]: x["format"] for x in (d or {}).get("bests", [])}
        check("format: /v1/me/records (C: a Showoff best tagged)", st == 200 and mine.get("bigair-eba3") == "showoff"
              and mine.get("race-ara1") == "race" and mine.get("bigair-aba1") == "jam")
        adm = board_json("bigair-eba3", admin=True)["rows"]
        check("format: the admin's rows and runs", [x["format"] for x in adm] == ["showoff"] * 2
              and run_admin_json(RECORDS.run_one(adm[0]["run_id"]))["format"] == "showoff"
              and "1v1" in adm_records(["board", "bigair-eba3"], ""))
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
        check("mod: remove a run", RECORDS.moderate("remove", "test-mod", "a test", run_id=best_c["run_id"]) == 1)
        check("mod: the board without it", [x["name"] for x in call("/v1/records/race-ara1")[1]["rows"]] ==
              ["Rider_A2", "Rider_B"])
        adm = board_json("race-ara1", admin=True)
        gone = [x for x in adm["rows"] if x["removed"]]
        check("mod: the admin read", len(gone) == 1 and gone[0]["removed"]["by"] == "test-mod" and
              gone[0]["rank"] is None and adm["total"] == 3)
        check("mod: an account on every board", RECORDS.moderate("remove", "test-mod", "all", account_id=A.id) == 4)
        check("mod: restore", RECORDS.moderate("restore", "test-mod", "back", account_id=A.id, board="race-ara1") == 3
              and RECORDS.moderate("restore", "test-mod", "back", run_id=best_c["run_id"]) == 1)
        check("mod: the log", [m["action"] for m in RECORDS.mod_log()] == ["restore", "restore", "remove", "remove"])
        try:
            RECORDS.moderate("remove", "test-mod", " ", run_id=1)
            check("mod: a reason required", False)
        except ValueError:
            pass
        check("mod: the admin command", "1 run(s)" in adm_records(["remove", str(best_c["run_id"]), "x"], "")
              and "1 run(s)" in adm_records(["restore", str(best_c["run_id"]), "x"], ""))
        S.accounts.pop(B.id)                                        # B deleted: its runs stay
        check("deleted: 'Deleted rider'", "Deleted rider" in [x["name"] for x in call("/v1/records/race-ara1")[1]
                                                                ["rows"]])
        # 6b. round LE: the format is derived (races.format, kept for every race since LB1), so the file is still
        # schema 2 with L4's columns: an older hub opens it as before, its own reads (L4's SQL, below) work on it and
        # show the Showoff runs untagged; a run whose race row is missing reads as its board's format
        with RECORDS.mu:
            ver = RECORDS.db.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()[0]
            cols = {tb: [c[1] for c in RECORDS.db.execute(f"PRAGMA table_info({tb})")] for tb in ("runs", "races")}
            old = RECORDS.db.execute("SELECT *, RANK() OVER (ORDER BY sv) AS rank FROM bests WHERE board = ? AND "
                                     "epoch = ? ORDER BY sv, at, id", ("bigair-eba3", "alpha")).fetchall()
            olds = RECORDS.db.execute("SELECT * FROM bests WHERE account_id = ? AND epoch = ? ORDER BY board",
                                      (C.id, "alpha")).fetchall()
            RECORDS.db.execute("INSERT INTO runs (board, epoch, account_id, name_at_time, character, value, sv, "
                               "run_key, heat, slot, build, at) VALUES ('slopestyle-ass1', 'alpha', ?, 'x', 1, 10, "
                               "-10, 'race0_orphan', 1, 0, '', 1.0)", (C.id,))
        check("schema: 3 since round R1 (levels and ranks' tables; runs keep L4's columns)", ver == "3"
              and cols["runs"] == ["id", "board", "epoch", "account_id", "name_at_time", "character", "value", "sv",
                                   "run_key", "heat", "slot", "build", "at", "removed_at", "removed_by",
                                   "removed_reason", "input_log"] and "format" in cols["races"])
        check("schema: L4's reads on it (Showoff rows, untagged)", [x["value"] for x in old] == [5000, 4000]
              and "bigair-eba3" in [x["board"] for x in olds])
        check("format: a run with no race row reads as its board's", [x["format"] for x in call(
            "/v1/records/slopestyle-ass1")[1]["rows"]] == ["jam"])
        # 7. epochs: a new one starts empty; the old one stays readable
        dest = RECORDS.backup(os.path.join(tmp, "results.backup.db"))
        RECORDS.db.close()
        RECORDS = Records(os.path.join(tmp, "results.db"), "beta", "Beta")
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
        RECORDS.db.close()
        RECORDS = Records(dest, "alpha", readonly=True)
        dump = io.StringIO()
        sys.stdout = dump
        records_dump()
        sys.stdout = out
        check("backup + dump", "race-ara1 (Snow Jam - Race): 3 entries" in dump.getvalue()
              and "Rider_A2" in dump.getvalue() and re.search(r"bigair-eba3 .*\n.* 1v1\n", dump.getvalue()))
        RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        RECORDS, ARGS.rate = None, rate
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("records self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"records self-test: {'OK' if not fails else 'FAILED'} (recording, eligibility, bests, heats, badges, the API"
          " v1, moderation, epochs, the copy and the dump)")
    return 1 if fails else 0


def inputlog_self_test():
    """Round L4 (fork issue #20; LEADERBOARDS.md section 12): the kept input logs, on a temporary state folder: a run
    that enters a top 10 keeps its race's log (the copy, its reference, its row and sha256), a run outside the top
    10 and an account's slower run keep none, a damaged log is not kept; the cap drops the logs of runs no longer in a
    top 10 (oldest first) and refuses a new log when every kept one is a top-10 or a removed run's; moderation keeps
    a run's log (removed: never dropped); the admin's lines; schema 1 -> 2."""
    global S, RECORDS
    import io
    import sqlite3
    import types
    S = State()
    saved = (ARGS.state, ARGS.input_logs, ARGS.input_logs_cap, ARGS.alpha, ARGS.test_force_event)
    tmp = tempfile.mkdtemp(prefix="ssx3_inputlog_test_")
    ARGS.state, ARGS.input_logs, ARGS.input_logs_cap = os.path.join(tmp, "hub_state.json"), None, 512.0
    ARGS.alpha, ARGS.test_force_event = False, None
    out, real = io.StringIO(), sys.stdout
    fails = []
    logs = os.path.join(tmp, "inputlogs")

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = [Account(9200001 + i, f"Log_{i:02d}", "email") for i in range(14)]
    for a in accs:
        S.accounts[a.id] = a
    lobby = types.SimpleNamespace(code="L4TEST", host=accs[0], settings={"empty_slots": 0})

    def fake_log(path, pad=7, bad=False):
        """A small input log as pc/net writes it (one slot, 90 ticks), PAD its varying byte."""
        desc, enc, hashes = b"ssx3race 1\n", bytes([(90 * 25) << 1 & 0x7F | 0x80, ((90 * 25) << 1) >> 7]) \
            + bytes([pad] * (90 * 25)), bytes(8 * 4)
        head = ("ssx3inputlog 1\nbuild 0.5.0-alpha+0123abcd\nbuild_id 01234567\ndata 89abcdef\ntables 0\nepoch "
                f"alpha\nslots 1\nticks 90\nheats 1 0\nend -1 -1\nfinish 1 0 60 0\nhash_every 30\nhashes 4\n"
                f"desc {len(desc)}\nframes {len(enc)}\nsum {fnv64(desc + enc + hashes) ^ bad:016x}\n.\n")
        with open(path, "wb") as f:
            f.write(head.encode() + desc + enc + hashes)

    def race(acc, ticks, pad=7, bad=False, log_file=True):
        """One human's Snow Jam race (5 AI), finished at TICKS; its server's input log (none: LOG_FILE False)."""
        r = Race([acc], {"pack": -1, "location": 0, "engine": "", "title": "loc 0", "mode": 0}, lobby)
        r.dir = os.path.join(tmp, "runs", r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write("[build] ALPHA 0.5.0 (0123abcd), build id 0.5.0-alpha+0123abcd\n"
                    f"[net] server: slot 0 crossed the finish line at race tick {ticks} (the player driving; the bot "
                    "drove 0 ticks)\n[race] race 1 standings (rider: place, final score): " + "; ".join(
                        f"{s}: place {s + 1}, score {ticks + s}" for s in range(6))
                    + "\n[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(6))
                    + "\n")
        if log_file:
            fake_log(os.path.join(r.dir, INPUTLOG_NAME), pad, bad)
        r.proc, acc.race, acc.events = None, r, queue.Queue()
        r.records_start()
        r.record_heats()
        r.finish()
        r.keep_inputlog()
        acc.race = acc.events = None
        with RECORDS.mu:
            run = RECORDS.db.execute("SELECT id, input_log FROM runs WHERE run_key = ?", (r.run_key,)).fetchone()
        return r, run

    def kept():
        return sorted(f for f in os.listdir(logs) if f.endswith(".ssx3il")) if os.path.isdir(logs) else []

    sys.stdout = out
    try:
        # 0. schema 1 -> 2: an old file's runs gain input_log
        old = os.path.join(tmp, "old.db")
        db = sqlite3.connect(old)
        db.executescript("CREATE TABLE runs (id INTEGER PRIMARY KEY AUTOINCREMENT, board TEXT NOT NULL, epoch TEXT NOT "
                         "NULL, account_id INTEGER, name_at_time TEXT NOT NULL, character INTEGER, value INTEGER NOT "
                         "NULL, sv INTEGER NOT NULL, run_key TEXT NOT NULL, heat INTEGER NOT NULL, slot INTEGER NOT "
                         "NULL, build TEXT, at REAL NOT NULL, removed_at REAL, removed_by TEXT, removed_reason TEXT, "
                         "UNIQUE (run_key, heat, slot)); INSERT INTO runs VALUES (NULL, 'race-ara1', 'alpha', 1, 'x', "
                         "0, 100, 100, 'k', 1, 0, '', 0, NULL, NULL, NULL);")
        db.close()
        RECORDS = Records(old, "alpha")
        with RECORDS.mu:
            cols = [c[1] for c in RECORDS.db.execute("PRAGMA table_info(runs)")]
            ver = RECORDS.db.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()[0]
            n = RECORDS.db.execute("SELECT COUNT(*) FROM bests").fetchone()[0]
        check("schema: 1 -> 3 (runs.input_log, round R1's tables; the old run kept)", "input_log" in cols and ver == "3"
              and n == 1)
        RECORDS.db.close()
        RECORDS = Records(os.path.join(tmp, "results.db"), "alpha")
        # 1. a first run (#1): its race's log kept, referenced, its row and sha256
        r1, run1 = race(accs[0], 7000)
        f1 = os.path.join(logs, f"{r1.run_key}.ssx3il")
        with RECORDS.mu:
            row = RECORDS.db.execute("SELECT * FROM input_logs WHERE file = ?", (os.path.basename(f1),)).fetchone()
        check("keep: a #1 run's log kept and referenced", run1 is not None and run1[1] == os.path.basename(f1)
              and os.path.isfile(f1) and oct(os.stat(f1).st_mode & 0o777) == "0o600")
        check("keep: its row (size, sha256, ticks)", row is not None and row["bytes"] == os.path.getsize(f1)
              and row["sha256"] == hashlib.sha256(open(f1, "rb").read()).hexdigest() and row["ticks"] == 90
              and row["epoch"] == "alpha")
        check("keep: the log line", "input log kept for run(s)" in out.getvalue())
        # 2. the account's slower run (not its best): none; a damaged log: none; no log at all: none
        _, run = race(accs[0], 7500)
        check("keep: a slower run of the same account keeps none", run is not None and run[1] is None)
        _, run = race(accs[1], 7100, bad=True)
        check("keep: a damaged log is not kept", run is not None and run[1] is None
              and "its sum does not hold" in out.getvalue())
        _, run = race(accs[2], 7200, log_file=False)
        check("keep: no log from the server: none", run is not None and run[1] is None and "cannot read it" in
              out.getvalue())
        # 3. outside the top 10: ten better accounts, then an 11th: none
        for i in range(3, 13):
            race(accs[i], 6000 + i)
        _, run = race(accs[13], 6990)
        check("keep: an 11th run keeps none", run is not None and run[1] is None)
        check("keep: run 1's log still kept (out of the top 10 now: kept until the cap needs room)",
              os.path.isfile(f1) and len(kept()) == 11)
        # 4. moderation: a removed run keeps its log (the evidence); restore leaves it
        with RECORDS.mu:
            rid3 = RECORDS.db.execute("SELECT id, input_log FROM runs WHERE account_id = ?", (accs[3].id,)).fetchone()
        RECORDS.moderate("remove", "test-mod", "a test", run_id=rid3[0])
        check("mod: a removed run keeps its log", rid3[1] and os.path.isfile(os.path.join(logs, rid3[1]))
              and RECORDS.inputlog_of(rid3[0])["input_log"] == rid3[1])
        adm = adm_records(["board", "race-ara1"], "")
        check("admin: LOG on a kept run's row", f"run {rid3[0]} " in adm and "LOG" in adm)
        check("admin: inputlogs, inputlog", "11 kept" in adm_records(["inputlogs"], "")
              and rid3[1] in adm_records(["inputlog", str(rid3[0])], ""))
        # 5. the cap: room for half a log more than now; the spare ones (run 1's; the removed run's never) go
        n, total = RECORDS.inputlog_total()
        size = os.path.getsize(f1)
        ARGS.input_logs_cap = (total + size // 2) / 1048576.0
        r5, run5 = race(accs[1], 5000)          # #1 now: its log in; the board's 11th place's (run 1's) goes
        check("cap: a new #1 kept, run 1's log dropped (no longer in the top 10)", run5[1] and not os.path.isfile(f1)
              and RECORDS.inputlog_of(run1[0])["input_log"] is None and "dropped" in out.getvalue())
        check("cap: the removed run's log stays", os.path.isfile(os.path.join(logs, rid3[1])))
        RECORDS.moderate("restore", "test-mod", "back", run_id=rid3[0])
        check("mod: restore leaves its log", RECORDS.inputlog_of(rid3[0])["input_log"] == rid3[1])
        for a in accs[11:13]:                   # the 9th's and 10th's runs removed: with a new #1, every kept log is
            with RECORDS.mu:                    # a top 10's or a removed run's
                rid = RECORDS.db.execute("SELECT id FROM runs WHERE account_id = ?", (a.id,)).fetchone()[0]
            RECORDS.moderate("remove", "test-mod", "a test", run_id=rid)
        ARGS.input_logs_cap = (RECORDS.inputlog_total()[1] + 10) / 1048576.0
        _, run6 = race(accs[2], 4900)
        check("cap: full of top-10 logs: a new one is not kept, said", run6[1] is None and "this log is not kept"
              in out.getvalue())
        check("cap: the kept logs are the table's", sorted(r["file"] for r in RECORDS.inputlog_rows(100)) == kept())
        RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        RECORDS = None
        ARGS.state, ARGS.input_logs, ARGS.input_logs_cap, ARGS.alpha, ARGS.test_force_event = saved
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("input log self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"input log self-test: {'OK' if not fails else 'FAILED'} (keeping a top-10 run's log, none otherwise, a "
          "damaged one refused, the cap, moderation, the admin's lines, schema 1 -> 2)")
    return 1 if fails else 0


# ---- round S1 (docs/online/SOCIAL.md v2 sections 2, 3, 7; step S1): friends, blocks and presence --------------------
#
# Friends, friend requests, declines, blocks and each rider's social prefs live in memory (read on hot paths under
# LOCK) and in their own file beside the state file, hub_state.social.json (social_path: an older hub never opens it,
# so a rollback can't erase a block; version 1, atomic, fsync, 0600; memory only without --state). Every relation is
# stored by account id and shown by the rider's current name, so a rename shows everywhere at once and a deleted
# account vanishes from every list; a released name is held 30 days (name_take, name_verdict: SOCIAL.md 7.2, Q-S11).
# No social reply carries an account id. A request a decline or a block keeps from its receiver stays pending on its
# sender's side, never delivered, so neither can be told from a request not yet answered (2.1). A block covers the
# social features only (Q-S2): requests, joins, presence; matchmaking never reads it. Presence is computed per viewer
# from what the hub tracks already (3.1); once a second social_sweep finds the accounts whose presence inputs changed
# (a signature per account, beside the social calls' own marks), and pushes `friends.updated` (the whole snapshot,
# latest wins) to each viewer whose snapshot differs from the last one sent, never to a rider whose race is under way
# (one snapshot follows its race.results: social_after_results). --social off: every social call 503 social_off.

SOCIAL_VERSION = 1                      # the social file's version
SOCIAL_PREFS_DEFAULT = {"requests": "anyone", "appear_offline": False, "party_open": True}   # Q-S5, Q-S4
SOCIAL_REQUEST_PREFS = ("anyone", "friends_of_friends", "nobody")
SOCIAL_FRIENDS_MAX = 100                # 2.4's limits
SOCIAL_OUT_MAX = 10                     # your pending requests (undelivered ones count)
SOCIAL_IN_MAX = 50                      # requests waiting for you (delivered)
SOCIAL_DAY_MAX = 20                     # requests sent a day (the 10:00 UTC day: xp_day)
SOCIAL_BLOCKS_MAX = 100
SOCIAL_REQUEST_S = 30 * 86400           # a request's life (wall clock)
SOCIAL_DECLINE_S = 30 * 86400           # a decline keeps that sender's requests undelivered (wall clock)
SOCIAL_QUIET_S = 86400                  # a request re-sent within this of the sender's cancel: no toast (monotonic)
NAME_HOLD_S = 30 * 86400                # a released rider name is held for its old owner (Q-S11; wall clock)
RECENT_S = 30 * 86400                   # Recent riders: the races of the last 30 days ...
RECENT_MAX = 20                         # ... the newest 20 riders (and the lobby's members)
SOCIAL_NOT_OPEN = "Not open to join: ask for an invite."    # every reason from someone's choice (3.1)
SOCIAL_CANT_JOIN = "You can't join that lobby."             # the same at a join (2.3, 4.5)
SOCIAL_REFUSED = "That rider isn't taking friend requests."  # the receiver's prefs and their 50 waiting (2.1)


def social_on():
    """--social on (the default): the social calls, `features` has "social", the sweep pushes."""
    return ARGS is None or getattr(ARGS, "social", "on") != "off"


def social_path():
    """The social file: beside --state, named after it (hub_state.json -> hub_state.social.json); "" without it."""
    if not ARGS or not getattr(ARGS, "state", None):
        return ""
    root, ext = os.path.splitext(ARGS.state)
    return root + ".social" + (ext or ".json")


def social_prefs(aid):
    """An account's social prefs (SOCIAL.md 2.5, 4.2): requests, appear_offline, party_open."""
    return dict(SOCIAL_PREFS_DEFAULT, **S.social_prefs.get(aid, {}))


def appear_offline(acc):
    """ACC chose Appear offline (3.3): friends see it offline, and the public counts leave it out."""
    return bool(S.social_prefs.get(acc.id, {}).get("appear_offline"))


def in_race(acc):
    """ACC's race is under way (allocating, loading, racing) or its Race Again vote is open. (acc.race stays set
    after a lobby's race and after a vote that carried without the rider: only the race's state tells.)"""
    r = acc.race
    return r is not None and (getattr(r, "state", "done") != "done" or bool(getattr(r, "vote_open", False)))


def social_hold(acc):
    """Nothing social is pushed to ACC while its race runs (3.2: the client's ring isn't drained in a race); a rider
    who left the race and waits in the hub is held too. One snapshot follows race.results."""
    r = acc.race
    return r is not None and getattr(r, "state", "done") != "done"


def is_friend(a, b):
    return b in S.friends.get(a, {})


def blocked_either(a, b):
    return (a, b) in S.blocks or (b, a) in S.blocks


def social_rider(name):
    """The rider NAME names now (case-blind), else None: unknown, deleted, banned or a held old name (404)."""
    acc = name_owner(str(name)[:64]) if name else None
    return acc if acc is not None and not acc.banned else None


def social_level(acc):
    return RM.levels.get(acc.id, 1)


def social_mark(*aids):
    for aid in aids:
        S.social_dirty.add(aid)


def request_live(r, now):
    return now < r["at"] + SOCIAL_REQUEST_S


def lobby_cap(lb):
    return 2 if (lb.settings.get("rules") or {}).get("format") == "showoff" else ARGS.lobby_max


def lobby_friends_open(lb):
    """The lobby's visibility (the client's 0 invite only, 1 friends; SOCIAL.md 4.5): open to its host's friends."""
    return lb.settings.get("visibility", 1) in (1, "1", "friends")


def lobby_refusal(lb, acc, via):
    """A reason from someone's choice that LB won't admit ACC (VIA "code" or "friends"), else None: the host removed
    it; a block either way with anyone in it; reached from Friends while the lobby is Code only or its host isn't
    ACC's friend. Each reads the same to the rider (SOCIAL_NOT_OPEN / SOCIAL_CANT_JOIN)."""
    if acc.id in lb.removed:
        return "removed"
    if any(blocked_either(m[0].id, acc.id) for m in lb.members):
        return "block"
    if via == "friends" and (not lobby_friends_open(lb) or not is_friend(lb.host.id, acc.id)):
        return "code only"
    return None


def lobby_why(lb, viewer):
    """Why VIEWER can't join LB from its Friends list (3.1, in order), or None: it can."""
    if lb.state != "open":
        return "Their event is under way."
    if len(lb.members) >= lobby_cap(lb):
        return "Their lobby is full."
    if lobby_refusal(lb, viewer, "friends"):
        return SOCIAL_NOT_OPEN
    return None


def presence_state(f, v):
    """Friend F's presence state as V sees it (3.1): offline (no event stream and no race under way, or Appear
    offline but to its lobby's members), racing (a race allocating, loading or racing, or its Quick Match results'
    vote), searching, lobby or hub."""
    if f.banned or (appear_offline(f) and not (v is not None and v.lobby is not None and v.lobby is f.lobby)):
        return "offline"
    r = f.race
    if r is not None and (getattr(r, "state", "done") != "done" or (getattr(r, "vote_open", False)
                                                                    and getattr(r, "lobby", None) is None)):
        return "racing"
    if f.events is None:
        return "offline"
    if f.ticket:
        return "searching"
    return "lobby" if f.lobby is not None else "hub"


def presence_json(f, v):
    """F's presence for viewer V (SOCIAL.md 7.2): the state, the event, format and course, how many riders (never who),
    ranked (a race only: a ranked search reads just "Searching"), and V's own joinable and why."""
    st = presence_state(f, v)
    if st == "offline":
        return {"state": "offline"}
    pt = party_shown(f)                         # round S2: their party (2+), its size; joinable when it admits you
    out = {"state": st, "event": "", "format": "", "course": "", "riders": 0, "of": 0, "ranked": False,
           "party": pt.size() if pt is not None else 0, "joinable": False, "why": ""}
    pwhy = party_admits(pt, v) if pt is not None and v.party is not pt and st in ("hub", "lobby") else ""
    if st == "hub" and pt is not None and v.party is not pt:
        out.update(joinable=pwhy is None, why=pwhy or "")
    if st == "searching" and not f.queue_key[2]:
        out["event"], out["format"] = f.queue_key[0], f.queue_key[1]
        out["picks"] = [pick_json(k) for k in qkeys(f)]     # round MM: every pick (a ranked search: none shown)
    elif st == "lobby":
        lb = f.lobby
        why = lobby_why(lb, v) if v.lobby is not lb else None
        joinable = (v.lobby is not lb and why is None) or pwhy is None
        out.update(event=lb.settings.get("event", ""), format=(lb.settings.get("rules") or {}).get("format", ""),
                   course=(lb.settings.get("track") or {}).get("title", ""), riders=len(lb.members), of=lobby_cap(lb),
                   joinable=joinable, why="" if joinable else (why or ""))
    elif st == "racing":
        r = f.race
        out.update(event=r.event, format=(r.rules or {}).get("format", ""), course=(r.track or {}).get("title", ""),
                   riders=len(r.humans), of=len(r.humans) + int(getattr(r, "ai", 0) or 0), ranked=bool(r.ranked),
                   why="Their event is under way.")
    return out


def social_json(v):
    """V's social snapshot (GET /v1/friends, `friends.updated`; SOCIAL.md 7.2). Riders by their current names only:
    no account id; banned and deleted riders left out; requests_out lists undelivered requests like the others. Round
    S2: `invites` (delivered, still good), each friend's `in_party` and `invited` (an invite of V's to them pending,
    delivered or not)."""
    now, mono = time.time(), time.monotonic()

    def shown(aid):
        a = S.accounts.get(aid)
        return a if a is not None and a.name_set and not a.banned else None
    friends = []
    for fid, since in S.friends.get(v.id, {}).items():
        f = shown(fid)
        if f is not None:
            friends.append({"name": f.name, "level": social_level(f), "since": iso(since),
                            "in_party": v.party is not None and f.party is v.party,      # (round S2)
                            "invited": any(i["from"] == v.id and i["to"] == fid and invite_problem(i, mono) is None
                                           for i in S.social_invites.values()),
                            "presence": presence_json(f, v)})
    rin, rout = [], []
    for (a, b), r in sorted(S.requests.items(), key=lambda x: (x[1]["at"], x[0])):
        if not request_live(r, now):
            continue
        if b == v.id and r["delivered"] and shown(a) is not None:
            rin.append({"name": S.accounts[a].name, "level": social_level(S.accounts[a]), "at": iso(r["at"]),
                        "quiet": bool(r.get("quiet"))})
        elif a == v.id and shown(b) is not None:
            rout.append({"name": S.accounts[b].name, "at": iso(r["at"])})
    blocked = [{"name": S.accounts[w].name, "at": iso(t)} for (by, w), t in sorted(S.blocks.items(), key=lambda x: x[1])
               if by == v.id and shown(w) is not None]
    return {"friends": sorted(friends, key=lambda x: x["name"].lower()), "requests_in": rin, "requests_out": rout,
            "invites": invites_json(v, mono), "blocked": blocked, "prefs": social_prefs(v.id),
            "limits": {"friends": SOCIAL_FRIENDS_MAX, "requests_out": SOCIAL_OUT_MAX}}


def social_hash(snap):
    """The snapshot's hash for the change check (3.2): invites' countdowns left out (they change every second)."""
    s = dict(snap, invites=[{k: v for k, v in i.items() if k != "expires_in_ms"} for i in snap.get("invites", [])])
    return hashlib.sha1(json.dumps(s, sort_keys=True).encode()).hexdigest()


def social_push(v, force=False):
    """`friends.updated` to V when its snapshot differs from the last one sent (FORCE: always). @return pushed"""
    if not social_on() or v.events is None:
        return False
    snap = social_json(v)
    h = social_hash(snap)
    if not force and h == S.social_hash.get(v.id):
        return False
    S.social_hash[v.id] = h
    S.push(v, "friends.updated", {"social": snap})
    return True


def social_reply(v):
    """A social call's reply: V's snapshot, remembered as sent (the sweep pushes only a later change)."""
    snap = social_json(v)
    S.social_hash[v.id] = social_hash(snap)
    return {"social": snap}


def social_after_results(acc):
    """Race.finish, after ACC's race.results: the one snapshot a racer gets (3.2); round S2: its party as it is now
    (party.updated, with a reason held during the race)."""
    if social_on():
        S.social_held.discard(acc.id)
        social_push(acc, force=True)
        if acc.party is not None or acc.id in S.party_due:
            S.push(acc, "party.updated", party_reply(acc, S.party_due.pop(acc.id, "")))


def social_stream_open(acc):
    """A new event stream (3.2, the review's nit 3): the viewer's last hash is forgotten, so the next sweep sends its
    snapshot whatever the client fetched before."""
    S.social_hash.pop(acc.id, None)
    S.social_dirty.add(acc.id)


def social_sig(a):
    """What ACC's friends' snapshots read of it (3.1's inputs): a change marks it dirty (social_sweep)."""
    lb, r = a.lobby, a.race
    lsig = None if lb is None else (
        lb.code, lb.state, lb.host.id, tuple(sorted(m[0].id for m in lb.members)), repr(lb.settings.get("visibility")),
        lb.settings.get("event"), (lb.settings.get("track") or {}).get("title"),
        (lb.settings.get("rules") or {}).get("format"), tuple(sorted(lb.removed)))
    rsig = None if r is None else (getattr(r, "id", 0), getattr(r, "state", ""), bool(getattr(r, "vote_open", False)))
    pt = getattr(a, "party", None)              # round S2: its party (its size, leader, openness, removed list)
    psig = None if pt is None else (pt.id, tuple(x.id for x in pt.accs()), pt.leader.id, pt.open(),
                                    tuple(sorted(pt.removed)))
    return (a.name, a.name_set, bool(a.banned), a.events is not None, bool(a.ticket), tuple(qkeys(a)), lsig, rsig,
            social_level(a), appear_offline(a), psig)


def social_sweep():
    """Once a second (social_tick, under LOCK): expiries once an hour, a failed save again, then the accounts whose
    presence inputs changed (their signature) or that a social call marked, their online friends' snapshots built,
    and `friends.updated` pushed where a viewer's differs from the last sent (at most one a second each; none to a
    rider whose race is under way). @return how many were pushed"""
    if not social_on():
        return 0
    wall = time.time()
    if wall - S.social_expired_at >= 3600:
        social_expire(wall)
    if S.social_save_due:
        save_social()
    invites_sweep(time.monotonic())             # round S2: invites past their life or their place
    party_sweep()                               # round S2: party.updated where a party's view changed
    for a in list(S.accounts.values()):
        sig = social_sig(a)
        if S.social_sigs.get(a.id) != sig:
            S.social_sigs[a.id] = sig
            S.social_dirty.add(a.id)
    viewers = set(S.social_held)
    for aid in S.social_dirty:
        viewers.add(aid)
        viewers.update(S.friends.get(aid, ()))
    S.social_dirty.clear()
    pushed = 0
    for aid in sorted(viewers):
        v = S.accounts.get(aid)
        if v is None or v.events is None:
            S.social_held.discard(aid)
            continue
        if social_hold(v):
            S.social_held.add(aid)
            continue
        S.social_held.discard(aid)
        pushed += social_push(v)
    return pushed


def social_tick():
    """Every second: social_sweep."""
    while not STOP.is_set():
        time.sleep(1)
        with LOCK:
            social_sweep()


def social_expire(wall):
    """Requests past their 30 days, declines past theirs and released names' holds past theirs dropped (at the load
    and once an hour)."""
    S.social_expired_at = wall
    gone = [k for k, r in S.requests.items() if not request_live(r, wall)]
    for k in gone:
        del S.requests[k]
        social_mark(*k)
    old = [k for k, until in S.declines.items() if until <= wall]
    for k in old:
        del S.declines[k]
    if gone or old:
        save_social()
    held = [k for k, h in S.names_held.items() if h[1] <= wall]
    for k in held:
        del S.names_held[k]
    if held:
        save_state()


# ---- the social file (7.1) ----

def social_data():
    """The social file's content (accounts that last: not the test names of auth/dev)."""
    keep = {a.id for a in S.accounts.values() if a.provider != "dev"}
    return {"version": SOCIAL_VERSION,
            "friends": sorted([a, b, since] for a, m in S.friends.items() for b, since in m.items()
                              if a < b and a in keep and b in keep),
            "requests": sorted([a, b, r["at"], int(bool(r["delivered"]))] for (a, b), r in S.requests.items()
                               if a in keep and b in keep),
            "declines": sorted([by, f, until] for (by, f), until in S.declines.items() if by in keep and f in keep),
            "blocks": sorted([by, w, at] for (by, w), at in S.blocks.items() if by in keep and w in keep),
            "prefs": {str(aid): dict(p) for aid, p in sorted(S.social_prefs.items())
                      if aid in keep and dict(SOCIAL_PREFS_DEFAULT, **p) != SOCIAL_PREFS_DEFAULT}}


def save_social():
    """The social file (a temporary file, fsync, rename; 0600). A failed save is logged once, the change stands in
    memory and social_sweep saves again each second until it works; the call that made it still answers 200 (7.1).
    @return saved (or nothing to save to)"""
    path = social_path()
    if not path or S.social_ro:
        S.social_save_due = False
        return True
    tmp = path + ".tmp"
    try:
        fd = os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
        with os.fdopen(fd, "w") as f:
            json.dump(social_data(), f)
            f.flush()
            os.fsync(f.fileno())
        os.replace(tmp, path)
        try:                                    # the rename itself (the folder's entry)
            dfd = os.open(os.path.dirname(os.path.abspath(path)), os.O_RDONLY)
            try:
                os.fsync(dfd)
            finally:
                os.close(dfd)
        except OSError:
            pass
        if S.social_save_due:
            log(f"social: {path} saved again")
        S.social_save_due = False
        return True
    except OSError as e:
        if not S.social_save_due:
            log(f"social: saving {path} failed ({type(e).__name__}: {e}): kept in memory, saved again each second")
        S.social_save_due = True
        return False


def load_social():
    """The social file, after the accounts (load_state). Rows naming an account that no longer exists (deleted while
    an older hub ran) are dropped and counted; expired requests and declines dropped. A file this hub can't read
    (broken, or a newer version) is left as it is: social changes stay in memory and are not saved over it."""
    path = social_path()
    if not path or not os.path.isfile(path):
        return
    try:
        with open(path) as f:
            data = json.load(f)
        if not isinstance(data, dict) or data.get("version") != SOCIAL_VERSION:
            raise ValueError(f"version {data.get('version') if isinstance(data, dict) else '?'}")
    except (OSError, ValueError) as e:
        S.social_ro = True
        log(f"social: {path} not loaded ({type(e).__name__}: {e}): social changes stay in memory, never saved over it")
        return
    wall, orphans = time.time(), 0

    def ids(*xs):
        return all(isinstance(x, int) and x in S.accounts for x in xs) and len(set(xs)) == len(xs)
    try:
        for a, b, since in data.get("friends", []):
            if ids(a, b):
                S.friends.setdefault(a, {})[b] = S.friends.setdefault(b, {})[a] = float(since)
            else:
                orphans += 1
        for a, b, at, delivered in data.get("requests", []):
            if not ids(a, b):
                orphans += 1
            elif wall < float(at) + SOCIAL_REQUEST_S:
                S.requests[(a, b)] = {"at": float(at), "delivered": bool(delivered), "quiet": False}
        for by, f_, until in data.get("declines", []):
            if not ids(by, f_):
                orphans += 1
            elif float(until) > wall:
                S.declines[(by, f_)] = float(until)
        for by, w, at in data.get("blocks", []):
            if ids(by, w):
                S.blocks[(by, w)] = float(at)
            else:
                orphans += 1
        for k, p in (data.get("prefs") or {}).items():
            aid = int(k)
            if aid not in S.accounts:
                orphans += 1
                continue
            S.social_prefs[aid] = {x: p[x] for x in SOCIAL_PREFS_DEFAULT if x in p and (
                p[x] in SOCIAL_REQUEST_PREFS if x == "requests" else isinstance(p[x], bool))}
    except (TypeError, ValueError) as e:
        log(f"social: {path}: a broken row ({type(e).__name__}: {e}); the rows before it kept")
    S.social_expired_at = wall
    log(f"social: {sum(len(m) for m in S.friends.values()) // 2} friendships, {len(S.requests)} requests, "
        f"{len(S.declines)} declines, {len(S.blocks)} blocks from {path}"
        + (f"; {orphans} rows naming a missing account dropped" if orphans else ""))
    if orphans:
        save_social()


# ---- the calls (7.2) ----

def social_gate(acc):
    if not social_on():
        raise Fail(503, "social_off", "Friends are off on this service.")
    if not acc.name_set:
        raise Fail(403, "name_required", "Choose your rider name first.")


def social_name(text):
    name = urllib.parse.unquote(str(text or ""))[:64]
    if not name:
        raise Fail(400, "bad_request", "Name a rider.")
    return name


def social_counts(acc):
    """The admin's counts for ACC (7.5): never who."""
    aid = acc.id
    return {"friends": len(S.friends.get(aid, {})), "requests_in": sum(b == aid for a, b in S.requests),
            "requests_out": sum(a == aid for a, b in S.requests), "blocks": sum(by == aid for by, w in S.blocks),
            "blocked_by": sum(w == aid for by, w in S.blocks)}


def friends_make(a, b):
    """A and B become friends: the requests and declines between them go."""
    now = time.time()
    S.friends.setdefault(a.id, {})[b.id] = now
    S.friends.setdefault(b.id, {})[a.id] = now
    for k in ((a.id, b.id), (b.id, a.id)):
        S.requests.pop(k, None)
        S.declines.pop(k, None)
    social_mark(a.id, b.id)
    log(f"social: {a.id} and {b.id} are friends")


def friends_end(a_id, b_id):
    changed = b_id in S.friends.get(a_id, {})
    S.friends.get(a_id, {}).pop(b_id, None)
    S.friends.get(b_id, {}).pop(a_id, None)
    return changed


def social_request(acc, name):
    """POST /v1/friends/requests {name} (2.1): a request, or an accept when they asked you first (and it reached you).
    Undelivered (their decline in the last 30 days, or their block): kept on your side only, answered alike."""
    to = social_rider(name)
    if to is None:
        raise Fail(404, "not_found", "No such rider.")
    if to is acc:
        raise Fail(409, "not_allowed", "That's you.")
    if is_friend(acc.id, to.id):
        raise Fail(409, "not_allowed", "You're already friends.")
    if (acc.id, to.id) in S.blocks:
        raise Fail(409, "not_allowed", f"Unblock {to.name} first.")
    now = time.time()
    mine = S.requests.get((acc.id, to.id))
    if mine is not None and request_live(mine, now):
        raise Fail(409, "not_allowed", "Already sent.")
    if len(S.friends.get(acc.id, {})) >= SOCIAL_FRIENDS_MAX:
        raise Fail(409, "not_allowed", f"You have {SOCIAL_FRIENDS_MAX} friends. Remove one first.")
    theirs = S.requests.get((to.id, acc.id))
    if theirs is not None and theirs["delivered"] and request_live(theirs, now):
        friends_make(acc, to)                   # crossing requests: an accept
        save_social()
        return dict(social_reply(acc), result="accepted")
    if sum(1 for (a, _), r in S.requests.items() if a == acc.id and request_live(r, now)) >= SOCIAL_OUT_MAX:
        raise Fail(409, "not_allowed", f"You have {SOCIAL_OUT_MAX} requests waiting. Cancel one first.")
    day = xp_day(now)
    sent = S.social_day.get(acc.id)
    if sent is not None and sent[0] == day and sent[1] >= SOCIAL_DAY_MAX:
        raise Fail(429, "rate_limited", "Try again tomorrow.")
    pref = social_prefs(to.id)["requests"]
    waiting = sum(1 for (_, b), r in S.requests.items() if b == to.id and r["delivered"] and request_live(r, now))
    if pref == "nobody" or waiting >= SOCIAL_IN_MAX or (
            pref == "friends_of_friends" and not set(S.friends.get(acc.id, {})) & set(S.friends.get(to.id, {}))):
        raise Fail(409, "not_allowed", SOCIAL_REFUSED)
    delivered = (to.id, acc.id) not in S.blocks and S.declines.get((to.id, acc.id), 0.0) <= now
    cancelled = S.social_cancels.get((acc.id, to.id))
    S.requests[(acc.id, to.id)] = {"at": now, "delivered": delivered, "quiet": delivered and cancelled is not None
                                   and time.monotonic() - cancelled < SOCIAL_QUIET_S}
    S.social_day[acc.id] = [day, (sent[1] if sent is not None and sent[0] == day else 0) + 1]
    social_mark(acc.id, to.id)
    log(f"social: {acc.id} sent a friend request to {to.id}")
    save_social()
    return dict(social_reply(acc), result="sent")


def social_answer(acc, name, accept):
    """POST /v1/friends/requests/{name}/accept | decline (2.1). A decline: gone from your Requests, kept pending on
    the sender's side until it expires, and that sender's requests kept undelivered for 30 days."""
    frm = social_rider(name)
    now = time.time()
    r = S.requests.get((frm.id, acc.id)) if frm is not None else None
    if r is None or not r["delivered"] or not request_live(r, now):
        raise Fail(404, "not_found", "No such request.")
    if accept:
        if len(S.friends.get(acc.id, {})) >= SOCIAL_FRIENDS_MAX:
            raise Fail(409, "not_allowed", f"You have {SOCIAL_FRIENDS_MAX} friends. Remove one first.")
        friends_make(acc, frm)
        save_social()
        return dict(social_reply(acc), result="accepted")
    r["delivered"], r["quiet"] = False, False
    S.declines[(acc.id, frm.id)] = now + SOCIAL_DECLINE_S
    social_mark(acc.id)                         # (the sender's view doesn't change)
    log(f"social: {acc.id} declined a request")
    save_social()
    return dict(social_reply(acc), result="declined")


def social_cancel(acc, name):
    """DELETE /v1/friends/requests/{name}: the sender cancels (delivered or not); a re-send within 24 h: no toast."""
    to = social_rider(name)
    r = S.requests.pop((acc.id, to.id), None) if to is not None else None
    if r is None or not request_live(r, time.time()):
        raise Fail(404, "not_found", "No such request.")
    S.social_cancels[(acc.id, to.id)] = time.monotonic()
    social_mark(acc.id, to.id)
    log(f"social: {acc.id} cancelled a request")
    save_social()
    return dict(social_reply(acc), result="cancelled")


def social_unfriend(acc, name):
    """DELETE /v1/friends/{name} (2.2): gone from both lists at once, silently."""
    f = social_rider(name)
    if f is None or not friends_end(acc.id, f.id):
        raise Fail(404, "not_found", "No such friend.")
    social_mark(acc.id, f.id)
    log(f"social: {acc.id} removed a friend")
    save_social()
    return dict(social_reply(acc), result="removed")


def social_block(acc, name):
    """POST /v1/blocks {name} (2.3): one-way and private. The friendship ends; your request to them goes; theirs to
    you stays pending on their side, never delivered. Matchmaking never reads it (Q-S2)."""
    w = social_rider(name)
    if w is None:
        raise Fail(404, "not_found", "No such rider.")
    if w is acc:
        raise Fail(409, "not_allowed", "That's you.")
    if (acc.id, w.id) not in S.blocks:
        if sum(by == acc.id for by, _ in S.blocks) >= SOCIAL_BLOCKS_MAX:
            raise Fail(409, "not_allowed", f"You have {SOCIAL_BLOCKS_MAX} blocks.")
        S.blocks[(acc.id, w.id)] = time.time()
        friends_end(acc.id, w.id)
        pt = acc.party                          # round S2 (2.3): a shared party: an ordinary leave or remove
        if pt is not None and w.party is pt:
            if acc is pt.leader:
                party_remove(pt, w, lobby_too=False)    # (no one thrown out of a lobby: 2.3's Lobbies row)
            else:
                party_leave(acc, f"{acc.name} left the party")
        S.requests.pop((acc.id, w.id), None)
        theirs = S.requests.get((w.id, acc.id))
        if theirs is not None:
            theirs["delivered"], theirs["quiet"] = False, False
        social_mark(acc.id, w.id)
        log(f"social: {acc.id} blocked a rider")
        save_social()
    return dict(social_reply(acc), result="blocked")


def social_unblock(acc, name):
    """DELETE /v1/blocks/{name}: no friendship comes back; undelivered requests stay undelivered."""
    w = social_rider(name)
    if w is None or S.blocks.pop((acc.id, w.id), None) is None:
        raise Fail(404, "not_found", "No such block.")
    social_mark(acc.id, w.id)
    log(f"social: {acc.id} unblocked a rider")
    save_social()
    return dict(social_reply(acc), result="unblocked")


def social_prefs_set(acc, body):
    """PUT /v1/me/social {requests, appear_offline, party_open} (any subset): 400 bad_request for an unknown field or
    value."""
    for k, v in body.items():
        if k not in SOCIAL_PREFS_DEFAULT or (v not in SOCIAL_REQUEST_PREFS if k == "requests"
                                             else not isinstance(v, bool)):
            raise Fail(400, "bad_request", f"Bad field {k}." if k in SOCIAL_PREFS_DEFAULT else f"No field {k}.")
    p = social_prefs(acc.id)
    if any(p[k] != v for k, v in body.items()):
        p.update(body)
        S.social_prefs[acc.id] = p
        social_mark(acc.id)
        log(f"social: {acc.id} prefs: requests {p['requests']}, appear offline "
            f"{'on' if p['appear_offline'] else 'off'}, party {'open' if p['party_open'] else 'invite only'}")
        save_social()
    return social_reply(acc)


JOIN_WORDS = {"offline": "They're offline.", "hub": "They're not in a lobby.", "searching": "They're searching.",
              "racing": "Their event is under way."}


def social_join(acc, name, body):
    """POST /v1/friends/{name}/join (5.2): into the friend's party when it admits you (and its lobby, if it is in
    one: round S2), else into their lobby when it admits you. The hub picks the place: the client never holds a code
    it wasn't given. Every answer follows the friend's presence as you see it, so an Appear offline friend answers
    exactly as an offline one."""
    f = social_rider(name)
    if f is None or not is_friend(acc.id, f.id):
        raise Fail(404, "not_found", "No such friend.")
    st = presence_state(f, acc)
    if st not in ("hub", "lobby"):
        raise Fail(409, "not_allowed", JOIN_WORDS[st])
    pt = party_shown(f)
    if pt is not None and acc.party is not pt:
        why = party_admits(pt, acc)
        if why is None:
            return party_join_friend(acc, f, pt, body)
        if st == "hub" or acc.lobby is f.lobby:
            if why == SOCIAL_NOT_OPEN:
                log(f"party {pt.id}: {acc.id}'s join refused (not admitted)")
            raise Fail(409, "full" if "full" in why else "not_allowed", PARTY_CANT_JOIN if why == SOCIAL_NOT_OPEN
                       else why)
    if st != "lobby":
        raise Fail(409, "not_allowed", JOIN_WORDS[st])
    return lobby_join(f.lobby, acc, body, "friends")


def lobby_join(lb, acc, body, via):
    """ACC joins LB (POST /v1/lobbies/{code}/join, VIA code; POST /v1/friends/{name}/join, VIA friends). The client
    joins from the hub only (a stale membership or search is dropped first, round HL); full, a Showoff's two and an
    event under way refused; then lobby_refusal's reasons from someone's choice, all in one sentence."""
    if acc.lobby is lb:
        acc.stale_lobby = None                  # round HL: the client shows it again
        return {"lobby": lb.json()}
    pt = party_of(acc)
    if pt is not None:                          # round S2 (SOCIAL.md 4.5): the leader's party joins whole
        if acc is not pt.leader:
            raise Fail(409, "party", PARTY_WORDS["join"])
        party_move_check(pt)
        party_lobby_check(pt, lb, via)
        riders_of(body, acc)
        party_lobby_join(pt, lb, "from Friends" if via == "friends" else "by code")
        return {"lobby": lb.json()}
    if acc.lobby or acc.ticket:                 # round HL (fork issue #6): the client joins from the hub only
        drop_stale(acc, f"joins lobby {lb.code}", keep_race=False)
    if len(lb.members) >= ARGS.lobby_max:
        raise Fail(409, "full", "That lobby is full.")
    if lb.settings["rules"]["format"] == "showoff" and len(lb.members) >= 2:     # round OL1b: a 1v1
        raise Fail(409, "full", "That lobby plays Showoff, a 1v1: it has its two riders.")
    if lb.state != "open":
        raise Fail(409, "not_allowed", "That lobby's event is under way. Try again after it.")
    if lobby_refusal(lb, acc, via):             # round S1: a removal, a block either way, Code only from Friends
        log(f"lobby {lb.code}: {acc.id}'s join refused (not admitted, {via})")
        raise Fail(409, "not_allowed", SOCIAL_CANT_JOIN)
    riders_of(body, acc)
    lb.members.append([acc, time.monotonic(), False, 0])
    acc.lobby = lb
    log(f"lobby {lb.code}: {acc.name} joined ({len(lb.members)}{', from Friends' if via == 'friends' else ''})")
    lb.broadcast()
    return {"lobby": lb.json()}


def social_route(method, p, acc, body):
    """Round S1's /v1 calls (SOCIAL.md 7.2), under LOCK. @return the reply, or None when P isn't one; raises Fail."""
    if not (p[:2] in (["v1", "friends"], ["v1", "blocks"]) or p == ["v1", "me", "social"]):
        return None
    social_gate(acc)
    n = len(p)
    if p == ["v1", "friends"] and method == "GET":
        return social_reply(acc)
    if p == ["v1", "friends", "requests"] and method == "POST":
        return social_request(acc, social_name(body.get("name")))
    if n == 5 and p[2] == "requests" and p[4] in ("accept", "decline") and method == "POST":
        return social_answer(acc, social_name(p[3]), p[4] == "accept")
    if n == 4 and p[1] == "friends" and p[2] == "requests" and method == "DELETE":
        return social_cancel(acc, social_name(p[3]))
    if n == 3 and p[1] == "friends" and method == "DELETE":
        return social_unfriend(acc, social_name(p[2]))
    if n == 4 and p[1] == "friends" and p[3] == "join" and method == "POST":
        return social_join(acc, social_name(p[2]), body)
    if p == ["v1", "blocks"] and method == "POST":
        return social_block(acc, social_name(body.get("name")))
    if n == 3 and p[1] == "blocks" and method == "DELETE":
        return social_unblock(acc, social_name(p[2]))
    if p == ["v1", "me", "social"] and method == "PUT":
        return social_prefs_set(acc, body)
    raise Fail(404, "not_found", f"No call {method} /{'/'.join(p)}.")


# ---- Recent riders (2.1): results.db read outside LOCK (Handler.recent_call, a pre-route dispatch) ----

def recent_rows(aid, now):
    """The riders AID raced with since NOW - 30 days, newest first: [(account id, started_at, course)] (one SQLite
    read under the records' lock, never LOCK)."""
    with RECORDS.mu:
        rows = RECORDS.db.execute(
            "SELECT o.account_id AS aid, r.started_at AS at, r.pack, r.location, r.board, r.title FROM race_riders m "
            "JOIN race_riders o ON o.run_key = m.run_key AND o.account_id > 0 AND o.account_id != m.account_id "
            "JOIN races r ON r.run_key = m.run_key WHERE m.account_id = ? AND r.started_at >= ? "
            "AND r.outcome NOT IN ('failed', 'called_off') ORDER BY r.started_at DESC LIMIT 2000",
            (aid, now - RECENT_S)).fetchall()
    return [(x["aid"], x["at"], course_title(x)) for x in rows]


def recent_json(acc, rows):
    """GET /v1/riders/recent's reply (under LOCK): the lobby's members, then ROWS' riders (deleted and banned ones
    skipped, each once), at most RECENT_MAX of those; a rider you blocked shows `blocked`."""
    now, out, seen = time.time(), [], {acc.id}

    def row(a, at, course):
        theirs = S.requests.get((a.id, acc.id))
        mine = S.requests.get((acc.id, a.id))
        return {"name": a.name, "level": social_level(a), "last_raced": iso(at) if at else None, "course": course,
                "friend": is_friend(acc.id, a.id), "sent": mine is not None and request_live(mine, now),
                "wants_you": theirs is not None and theirs["delivered"] and request_live(theirs, now),
                "blocked": (acc.id, a.id) in S.blocks}
    for m in (acc.lobby.members if acc.lobby is not None else []):
        if m[0].id not in seen and m[0].name_set and not m[0].banned:
            seen.add(m[0].id)
            out.append(row(m[0], None, ""))
    n = 0
    for aid, at, course in rows:
        a = S.accounts.get(aid)
        if aid in seen or a is None or a.banned or not a.name_set or n >= RECENT_MAX:
            continue
        seen.add(aid)
        n += 1
        out.append(row(a, at, course))
    return {"riders": out}


# ---- moderation, export, deletion (7.5, 7.6) ----

def social_ban(acc):
    """A ban (7.5): the account's requests both ways dropped; it vanishes from its friends' lists while banned (the
    snapshots skip it) and is back as it was on unban."""
    gone = [k for k in S.requests if acc.id in k]
    for k in gone:
        del S.requests[k]
        social_mark(*k)
    social_mark(acc.id, *S.friends.get(acc.id, ()))
    if gone:
        save_social()
    party_forget(acc)                           # round S2: its invites both ways (its party: revoke_account)


def social_clear_requests(acc):
    """The admin's `social clear-requests WHO`: the rider's outgoing requests dropped (spam). @return how many"""
    gone = [k for k in S.requests if k[0] == acc.id]
    for k in gone:
        del S.requests[k]
        social_mark(*k)
    if gone:
        save_social()
        log(f"social: {acc.id}'s {len(gone)} outgoing request(s) dropped by the admin")
    return len(gone)


def social_forget(acc):
    """Deletion (7.6): every social row about ACC (friendships, requests and declines both ways, blocks made and of
    it, its prefs, its held names), saved before the account goes from the state file. @return anything removed"""
    aid = acc.id
    changed = bool(S.friends.get(aid))
    for fid in list(S.friends.get(aid, {})):
        friends_end(aid, fid)
        social_mark(fid)
    S.friends.pop(aid, None)
    for book in (S.requests, S.declines, S.blocks):
        for k in [k for k in book if aid in k]:
            del book[k]
            social_mark(*k)
            changed = True
    changed = S.social_prefs.pop(aid, None) is not None or changed
    for k in [k for k, h in S.names_held.items() if h[0] == aid]:
        del S.names_held[k]
    for k in [k for k in S.social_cancels if aid in k]:
        del S.social_cancels[k]
    for book in (S.social_sigs, S.social_hash, S.social_day):
        book.pop(aid, None)
    S.social_held.discard(aid)
    S.social_dirty.discard(aid)
    party_forget(acc)                           # round S2: its invites both ways (its party: revoke_account)
    if changed:
        save_social()
    return changed


def social_export(acc):
    """The export's `social` (7.6): friends, requests in (those delivered) and out (undelivered ones like the others),
    the blocks and declines this rider made, its prefs. Never who blocked or declined it."""
    aid, now = acc.id, time.time()

    def nm(x):
        return S.accounts[x].name if x in S.accounts else DELETED_RIDER
    return {"friends": [{"name": nm(f), "since": iso(t)} for f, t in sorted(S.friends.get(aid, {}).items(),
                                                                           key=lambda x: x[1])],
            "requests_in": [{"name": nm(a), "at": iso(r["at"])} for (a, b), r in S.requests.items()
                            if b == aid and r["delivered"] and request_live(r, now)],
            "requests_out": [{"name": nm(b), "at": iso(r["at"])} for (a, b), r in S.requests.items()
                             if a == aid and request_live(r, now)],
            "blocks": [{"name": nm(w), "at": iso(t)} for (by, w), t in S.blocks.items() if by == aid],
            "declines": [{"name": nm(f), "until": iso(u)} for (by, f), u in S.declines.items()
                         if by == aid and u > now],
            "prefs": social_prefs(aid)}


def adm_social(w, rest):
    """`social WHO`: counts only (friends, requests in and out, blocks made, blocked by); `social clear-requests WHO`:
    the rider's outgoing requests dropped."""
    if not w:
        return "social WHO | social clear-requests WHO"
    if w[0] == "clear-requests":
        acc, why = find_one(" ".join(w[1:]))
        if acc is None:
            return f"social clear-requests: {why}"
        return f"social: {social_clear_requests(acc)} outgoing request(s) of {acc.name or acc.id} dropped"
    acc, why = find_one(rest.strip())
    if acc is None:
        return f"social: {why}"
    c = social_counts(acc)
    return (f"social {acc.name or acc.id}: friends {c['friends']}, requests in {c['requests_in']}, out "
            f"{c['requests_out']}, blocks made {c['blocks']}, blocked by {c['blocked_by']}"
            f"{', appear offline' if appear_offline(acc) else ''}")


ADMIN_COMMANDS["social"] = adm_social


# ---- round S2 (docs/online/SOCIAL.md v2 sections 4, 5, 7.2; step S2): parties, invites, ranked duos ----------------
#
# A party (Party, memory only: a hub restart ends every party) is 1-6 riders who go places together; its leader moves
# it and the members come along: the leader's Quick Match search takes the party as one queue entry (the riders share
# one ticket, R2's shape; queue_step's first fit never splits an entry), the leader's ranked Race search from a party
# of 2 is R2's duo (ranked_search_group), the leader's lobby create, join and leave move the whole party. **The
# invariant** (4.1): every member is where the leader is (the hub, one queue entry, one lobby, one race); the hub's
# paths that move a rider are party-aware (4.9): Lobby.remove (a member leaving or removed leaves the party; the
# leader's leave takes the party out with lobby.left), drop_stale's boot, revoke_account (kick, revoke, ban, delete),
# presence_sweep's time-outs, Race.vote / finish (Race Again, the held leaves), ranked_after (a duo's no-show). Every
# change to a party goes through party_changed: its search stops (any change stops a search, 4.4), the leader rule,
# party.updated to each member, presence marked dirty. Invites (S.social_invites) go to friends only, delivered or
# not (a block either way with anyone in the place, a removal from its lobby, or the friend's decline of this
# inviter's invite in the last 10 minutes: kept undelivered, answered alike), and expire after 60 s (a party's) or
# 120 s (a lobby's), sooner when the place is gone, full or in an event or the inviter left it. With no party, a
# party invite makes a party of one, which lives only while one of its invites is pending (never shown in presence).
# A block covers the social features only (Q-S2): queue_step never reads it.

PARTY_MAX = 6                           # a race's riders (kPcHubSlots)
PARTY_INVITE_S = 60.0                   # a party invite's life (monotonic)
LOBBY_INVITE_S = 120.0                  # a lobby invite's
INVITE_COOLDOWN_S = 600.0               # after a decline: that inviter's invites to that friend kept undelivered
INVITE_RATE = 10                        # invites sent a minute
INVITES_HELD = 8                        # invites held for a rider (the oldest dropped)
BUSY_S = 600.0                          # a busy flag ("customizing") lapses (4.8)
BUSY_WORDS = ("customizing",)
PARTY_CANT_JOIN = "You can't join that party."              # every party refusal from someone's choice (2.3)
INVITE_GONE = "That invite has expired."                    # expired, the place gone or full, a block since (5.1)
PARTY_WORDS = {"search": "Your party leader starts the search.", "lobby": "Your party leader makes the lobby.",
               "join": "Leave your party to join another lobby.", "vote": "Your party leader decides.",
               "duos": "Ranked Race takes duos.", "solo": "Ranked Showoff is solo.",
               "showoff": "Showoff Quick Match is 1v1: make a Showoff lobby for your party.",
               "in_lobby": "Leave the lobby first."}
DUO_WORDS = {"partner_locked": "{} hasn't opened ranked yet.", "partner_cooldown": "{} can't search ranked right now.",
             "partner_build": "{} needs the update.", "partner_busy": "{} is busy."}


class Party:
    """A party (SOCIAL.md 4.1): 1-6 riders who go places together, in memory only; its leader moves it. A party of one
    exists only while one of its invites is pending (4.2) and is never shown in presence."""

    def __init__(self, leader):
        self.id = S.next_party
        S.next_party += 1
        self.leader = leader
        self.members = [[leader, time.monotonic()]]     # [account, joined (monotonic)] in join order
        self.removed = set()                            # the riders its leader removed (account ids): Join refused
        self.sig = None                                 # what its last party.updated showed (party_sweep)
        leader.party = self
        S.parties[self.id] = self

    def accs(self):
        return [m[0] for m in self.members]

    def size(self):
        return len(self.members)

    def open(self):
        """Open to the leader's friends (Q-S4's default) or invite only: the leader's party_open pref."""
        return social_prefs(self.leader.id)["party_open"]

    def state(self):
        a = self.leader
        return "racing" if in_race(a) else "searching" if a.ticket else "lobby" if a.lobby is not None else "hub"


def party_of(acc):
    """ACC's party when it has other members (a shown party), else None: a party of one moves as a solo rider."""
    p = getattr(acc, "party", None)
    return p if p is not None and p.size() >= 2 else None


def busy_of(acc):
    """ACC's busy flag ("customizing": the retail Setup Character / Change rider screens, 4.8), "" once it lapsed."""
    what, until = getattr(acc, "busy", ("", 0.0))
    return what if what and until > time.monotonic() else ""


def race_running(acc):
    """ACC's race is under way (its results not in yet)."""
    r = acc.race
    return r is not None and getattr(r, "state", "done") != "done"


def party_json(p, v):
    """P as member V sees it (SOCIAL.md 7.2): riders by name only, no account id."""
    if p is None:
        return None
    return {"leader": p.leader.name, "open": p.open(), "state": p.state(),
            "members": [{"name": a.name, "level": social_level(a), "riders": a.riders, "looks": a.looks,
                         "leader": a is p.leader, "you": a is v, "away": a.events is None, "busy": busy_of(a)}
                        for a in p.accs()]}


def party_reply(v, reason=""):
    return {"party": party_json(v.party, v), "reason": reason}


def party_sig(p):
    return (p.leader.id, p.open(), p.state(), tuple((a.id, a.name, tuple(a.riders), repr(a.looks), a.events is None,
                                                     busy_of(a), social_level(a)) for a in p.accs()))


def party_push(a, reason=""):
    """party.updated {party, reason} to A; held while its race runs (3.2: the client's ring isn't drained in a race),
    then sent after its race.results (social_after_results)."""
    if not social_on():
        return
    if social_hold(a):
        S.party_due[a.id] = reason or S.party_due.get(a.id, "")
        return
    S.party_due.pop(a.id, None)
    S.push(a, "party.updated", party_reply(a, reason))


def party_broadcast(p, reasons=None, default=""):
    for a in p.accs():
        party_push(a, (reasons or {}).get(a.id, default))
    p.sig = party_sig(p)
    social_mark(*[a.id for a in p.accs()])


def party_stop_search(p, words):
    """Any change to a searching party stops its search (4.4, R2's ranked_duo_split rule for every entry): every
    member's row out of the queue and each told why (queue.status idle, `reason` party, WORDS). A search is never
    carried on smaller. @return it was searching"""
    accs = p.accs()
    if not any(a.ticket for a in accs):
        return False
    S.queue[:] = [e for e in S.queue if not any(e[0] is a for a in accs)]
    for a in accs:
        if a.ticket:
            a.ticket, a.ranked_mate, a.unranked_ok = None, None, False
            S.push(a, "queue.status", {"queue": dict(queue_json(a), state="idle", reason="party", message=words)})
    log(f"party {p.id}: its search stopped")
    social_mark(*[a.id for a in accs])
    return True


def party_pending(p):
    """P has a party invite pending from one of its members (a party of one lives on it)."""
    now = time.monotonic()
    return any(inv["party"] is p and inv["kind"] == "party" and invite_problem(inv, now) is None
               for inv in S.social_invites.values())


def party_end(p, reasons=None, default="The party ended"):
    """P ends: each member out (party.updated null with its reason), its invites dropped. The queue is left as it is
    (the callers stop a search first where one must stop: a duo's no-show keeps the present rider searching)."""
    S.parties.pop(p.id, None)
    accs = p.accs()
    p.members = []
    for a in accs:
        a.party, a.party_boot = None, False
    invites_drop(lambda inv: inv["party"] is p, end=False)
    for a in accs:
        party_push(a, (reasons or {}).get(a.id, default))
    social_mark(*[a.id for a in accs])
    log(f"party {p.id}: ended")


def party_changed(p, words, reasons=None):
    """S1's rule (review S1; SOCIAL.md 4.9): after any change to P's members or leader, its search stops (with
    WORDS), the leader's role passes to the longest-present member when the leader is gone, party.updated goes to
    every member (WORDS, or REASONS' own), presence is marked dirty; a party left with one member and no invite
    pending ends."""
    party_stop_search(p, f"The search stopped: {words}")
    reasons = dict(reasons or {})
    if not p.members:
        S.parties.pop(p.id, None)
        return
    if p.leader not in p.accs():
        p.leader = min(p.members, key=lambda m: m[1])[0]
        reasons[p.leader.id] = "You lead the party now"
        log(f"party {p.id}: {p.leader.id} leads now")
    if p.size() == 1 and not party_pending(p):
        party_end(p)
        return
    party_broadcast(p, reasons, words)


def party_leave(acc, words, self_words="", kick=False):
    """ACC leaves its party (4.2): its search stops first (ACC told too), ACC hears SELF_WORDS, the others WORDS
    (party_changed); KICK puts ACC on the party's removed list for its life. Its party invites go (the inviter left)."""
    p = getattr(acc, "party", None)
    if p is None:
        return
    party_stop_search(p, f"The search stopped: {words}")
    r = acc.race                                # a member's Race Again vote was its leader's: it may vote itself now
    if acc is not p.leader and r is not None and getattr(r, "vote_open", False) and acc.id in r.votes:
        r.votes.discard(acc.id)
        r.push_vote()
    p.members = [m for m in p.members if m[0] is not acc]
    acc.party, acc.party_boot = None, False
    if kick:
        p.removed.add(acc.id)
    invites_drop(lambda inv: inv["party"] is p and inv["from"] == acc.id, end=False)
    party_push(acc, self_words)
    social_mark(acc.id)
    log(f"party {p.id}: {acc.id} {'removed' if kick else 'left'} ({p.size()} left in it)")
    party_changed(p, words)


def party_join(p, acc, via):
    """ACC joins P (the checks done: party_admits, lobby_admits); its invites to P go."""
    p.members.append([acc, time.monotonic()])
    acc.party, acc.party_boot = p, False
    invites_drop(lambda inv: inv["to"] == acc.id and inv["party"] is p)
    log(f"party {p.id}: {acc.id} joined ({p.size()}, {via})")
    party_broadcast(p, {acc.id: ""}, f"{acc.name} joined the party")


def party_remove(p, victim, lobby_too=True):
    """The leader removes VICTIM (4.2): out of the party, onto its removed list ("X removed you from the party"); with
    LOBBY_TOO, out of the party's lobby too (lobby.left)."""
    leader = p.leader
    lb = victim.lobby if lobby_too and victim.lobby is not None and victim.lobby is leader.lobby else None
    party_leave(victim, f"{victim.name} left the party", f"{leader.name} removed you from the party", kick=True)
    if lb is not None:
        lb.remove(victim, why=f"{leader.name} removed you from the party", party_move=True)


def party_vote_leave(p):
    """The party leaves an open Race Again vote it is in (the leader moved it elsewhere): vote_withdraw for each."""
    for a in p.accs():
        vote_withdraw(a)


def party_move_check(p):
    """The leader's search, lobby create or join (4.4, 4.5, 4.8): the party in the hub (a call from a lobby refused
    before anything runs: never a solo drop_stale that would leave the members behind), nobody busy, nobody in an
    event, every member's last build and data accepted (the headers of its newest call). Raises Fail (409 party)."""
    if p.leader.lobby is not None:
        raise Fail(409, "party", PARTY_WORDS["in_lobby"])
    for a in p.accs():
        b = busy_of(a)
        if b:
            raise Fail(409, "party", f"Waiting for {a.name} ({b}).")
    for a in p.accs():
        if race_running(a):
            raise Fail(409, "party", f"{a.name} is in an event. Try again after it.")
    builds = ARGS.builds.split(",") if ARGS.builds and ARGS.builds != "*" else None
    datas = ARGS.data.lower().split(",") if ARGS.data and ARGS.data != "*" else None
    for a in p.accs():
        if a is p.leader:
            continue
        if builds is not None and a.build not in builds:
            raise Fail(409, "party", f"{a.name} needs the update.")
        if datas is not None and a.data.lower() not in datas:
            raise Fail(409, "party", f"{a.name}'s game data differs from the service's.")


def party_search(p, keys):
    """The party's Quick Match entry (4.4): one ticket for every member (R2's shape), the AI fill's 60 s from now.
    Round MM (HUB.md 57): KEYS its picks (one or more queue keys; a tuple: one)."""
    keys = [keys] if isinstance(keys, tuple) else list(keys)
    now, ticket = time.monotonic(), S.next_ticket
    S.next_ticket += 1
    for a in p.accs():
        a.queue_keys, a.ticket, a.unranked_ok, a.ranked_mate = keys, ticket, False, None
        S.queue.append((a, now))
    log(f"queue: party {p.id} ({p.size()} riders) searches ({len(S.queue)} searching)")
    for a in p.accs():
        if a is not p.leader:
            S.push(a, "queue.status", {"queue": queue_json(a)})
    social_mark(*[a.id for a in p.accs()])


def party_duo_words(f, mate):
    """R2's duo refusals in 4.6's words: the partner named, only the check that failed (nothing of the partner's
    own)."""
    if f.word in DUO_WORDS:
        f.message = DUO_WORDS[f.word].format(mate.name)
    elif f.word == "too_far":
        f.message = f"You're more than {f.extra.get('limit', ranked_duo_limit())} rank points apart: a duo's limit."
    return f


def party_queue(pt, acc, body):
    """POST /v1/queue from a party (4.4, 4.6): a member's 409 party; the leader's Quick Match takes the party as one
    entry (Showoff's 1v1 refused); ranked: the leader of 2's Race is R2's duo (ranked_search_group), 3 or more 409
    "Ranked Race takes duos.", Showoff 409 "Ranked Showoff is solo.". Round MM (HUB.md 57): `picks` as a solo's
    (queue_request): a ranked list with Showoff in it 409 "Ranked Showoff is solo."; Quick Match's several queues as
    one entry."""
    if acc is not pt.leader:
        raise Fail(409, "party", PARTY_WORDS["search"])
    picks = body.get("picks") is not None
    if picks:
        keys, ranked = queue_request(body)
        lads = [k[2] for k in keys] if ranked else []
        ranked = "showoff" if "showoff" in lads else "race" if lads else ""
    else:
        ranked = str(body.get("ranked") or "")
    if ranked == "showoff":
        raise Fail(409, "party", PARTY_WORDS["solo"])
    if ranked and pt.size() > 2:
        raise Fail(409, "party", PARTY_WORDS["duos"])
    if ranked and ranked not in LADDERS:
        raise Fail(400, "bad_request", "ranked: race or showoff.")
    party_move_check(pt)
    riders_of(body, acc)
    if ranked:
        if acc.ticket and acc.queue_key == ("ranked", "", ranked) and getattr(acc, "ranked_mate", None) is not None:
            return {"queue": queue_json(acc)}
        party_stop_search(pt, f"{acc.name} started another search")
        party_vote_leave(pt)
        mate = next(a for a in pt.accs() if a is not acc)
        try:
            return ranked_search_group([acc, mate], ranked)
        except Fail as f:
            raise party_duo_words(f, mate)
    if not picks:
        keys = [queue_event_key(body)]
    if any(k[1] == "showoff" for k in keys) or ARGS.showoff is not None:
        raise Fail(409, "party", PARTY_WORDS["showoff"])
    if any(k[1] == "jam" for k in keys) and not server_keys()["jam"]:
        raise Fail(409, "not_allowed", "Jam is not available on this race server yet: pick Showoff.")
    if acc.ticket and set(qkeys(acc)) == set(keys):
        return {"queue": queue_json(acc)}
    party_stop_search(pt, f"{acc.name} started another search")
    party_vote_leave(pt)
    if len(keys) > 1:
        QUEUE_RNG.shuffle(keys)
    party_search(pt, keys)
    return {"queue": queue_json(acc)}


def queue_event_key(body):
    """The old single Quick Match search's queue key (round OL1b): `mode` (PcHubEventKind 0-3) and a trick event's
    `format` (Jam unless "showoff"); 400 for no such mode."""
    try:
        event = QUEUE_EVENTS[int(body.get("mode", 0))]
    except (ValueError, TypeError, IndexError):
        raise Fail(400, "bad_request", "No such Quick Match mode.")
    return (event, ("showoff" if body.get("format") == "showoff" else "jam") if event in TRICK else "", "")


def queue_request(body):
    """Round MM (HUB.md 57): POST /v1/queue's search as queue keys. `picks` [{"ranked": LADDER}, ...] or [{"mode": N,
    "format": F}, ...]: all ranked or all Quick Match (mixed: 400; casual Race fills with AI after a minute, which
    would starve a ranked search), 1 .. QUEUE_PICKS_MAX, duplicates dropped, ranked ones in LADDERS' order; else the
    old single search ({"ranked": LADDER}, unchecked here, or {"mode", "format"}). @return (keys, ranked)"""
    picks = body.get("picks")
    if picks is None:
        if body.get("ranked"):
            return [("ranked", "", str(body["ranked"]))], True
        return [queue_event_key(body)], False
    if not isinstance(picks, list) or not 1 <= len(picks) <= QUEUE_PICKS_MAX \
            or not all(isinstance(x, dict) for x in picks):
        raise Fail(400, "bad_request", f"picks: 1 to {QUEUE_PICKS_MAX} searches.")
    kinds = {bool(x.get("ranked")) for x in picks}
    if len(kinds) > 1:
        raise Fail(400, "bad_request", "Casual and ranked searches can't run together.")
    keys = []
    for x in picks:
        if x.get("ranked"):
            if not isinstance(x["ranked"], str) or x["ranked"] not in LADDERS:
                raise Fail(400, "bad_request", "ranked: race or showoff.")
            k = ("ranked", "", x["ranked"])
        else:
            mode = x.get("mode", 0)
            if not isinstance(mode, int) or isinstance(mode, bool) or not 0 <= mode < len(QUEUE_EVENTS):
                raise Fail(400, "bad_request", "No such Quick Match mode.")
            k = queue_event_key(x)
        if k not in keys:
            keys.append(k)
    ranked = kinds == {True}
    if ranked:
        keys.sort(key=lambda k: LADDERS.index(k[2]))
    return keys, ranked


def queue_cancel(acc):
    """DELETE /v1/queue (and a search switched): any member cancels the party's entry (4.4: "ExampleRider cancelled the
    search" to the others); a solo rider's search as before."""
    p = getattr(acc, "party", None)
    if p is not None and acc.ticket and any(a.ticket == acc.ticket for a in p.accs() if a is not acc):
        party_stop_search(p, f"{acc.name} cancelled the search")
    else:
        leave_everything(acc)


def lobby_admits(lb, a, via, leader=None):
    """A reason from someone's choice that LB won't take A (VIA code / invite / friends / party), else None (4.5;
    S1's lobby_refusal): the host removed it, a block either way with anyone in it; from Friends, Code only or a host
    who isn't A's friend; into a party's lobby (VIA party, LEADER the party's leader): its host is the leader, or it is
    open to friends and its host is A's friend (4.2, the review's S2)."""
    if via != "party":
        return lobby_refusal(lb, a, "friends" if via == "friends" else "code")
    why = lobby_refusal(lb, a, "code")
    if why is None and lb.host is not leader and (not lobby_friends_open(lb) or not is_friend(lb.host.id, a.id)):
        why = "code only"
    return why


def party_admits(p, v, invited=False):
    """Why V can't join P (4.2, in 3.1's order), else None: an event under way, a search, full (the party, or its
    lobby), then one sentence for every reason from someone's choice (invite only, not the leader's friend, the
    removed list, a block either way with anyone in it, its lobby's admission). INVITED: an invite's accept (no
    friendship needed, past the removed list; the invite counts as the lobby's code; blocks still apply)."""
    if in_race(p.leader):
        return "Their event is under way."
    if p.leader.ticket:
        return "Their party is searching."
    if p.size() >= PARTY_MAX:
        return "Their party is full."
    lb = p.leader.lobby
    if lb is not None and v.lobby is not lb:
        if lb.state != "open":
            return "Their event is under way."
        if len(lb.members) >= lobby_cap(lb):
            return "Their lobby is full."
    if not invited and (not p.open() or not is_friend(p.leader.id, v.id) or v.id in p.removed):
        return SOCIAL_NOT_OPEN
    if any(blocked_either(a.id, v.id) for a in p.accs()):
        return SOCIAL_NOT_OPEN
    if lb is not None and v.lobby is not lb and lobby_admits(lb, v, "code" if invited else "party", p.leader):
        return SOCIAL_NOT_OPEN
    return None


def own_place_check(acc, target_lobby=None, party=None):
    """Join or accept from where ACC is (4.2): its race under way, its own lobby (unless it is the place's own) and its
    own search refused; a search of the party it is leaving stops when it leaves (party_leave); a Race Again vote it
    is in is left (vote_withdraw, after the checks)."""
    if race_running(acc):
        raise Fail(409, "not_allowed", "Try again after your event.")
    if acc.lobby is not None and acc.lobby is not target_lobby:
        raise Fail(409, "not_allowed", "Leave your lobby first.")
    mine = getattr(acc, "party", None)
    if acc.ticket and not (mine is not None and mine is not party and mine.size() >= 2
                           and any(a.ticket == acc.ticket for a in mine.accs() if a is not acc)):
        raise Fail(409, "not_allowed", "Cancel your search first.")


def vote_withdraw(acc):
    """ACC leaves an open Race Again vote (it went elsewhere): its vote withdrawn, back in the hub (acc.race cleared),
    so the vote can't carry it into a race."""
    r = acc.race
    if r is not None and getattr(r, "state", "") == "done" and getattr(r, "vote_open", False):
        r.votes.discard(acc.id)
        acc.race = None
        r.push_vote()


def lobby_enter(lb, acc, via):
    """ACC into LB (the checks done): its member row, lobby.updated to everyone."""
    lb.members.append([acc, time.monotonic(), False, 0])
    acc.lobby = lb
    acc.stale_lobby = None
    log(f"lobby {lb.code}: {acc.name} joined ({len(lb.members)}, {via})")


def party_lobby_check(p, lb, via):
    """The leader's party into LB (4.5): the lobby open, room for the whole party ("That lobby has 2 open spots: your
    party is 3."), and every member admitted (one sentence for a reason from someone's choice)."""
    if lb.state != "open":
        raise Fail(409, "not_allowed", "That lobby's event is under way. Try again after it.")
    room = lobby_cap(lb) - len(lb.members)
    if p.size() > room:
        raise Fail(409, "full", f"That lobby has {max(0, room)} open spot{'' if room == 1 else 's'}: your party is "
                   f"{p.size()}.")
    for a in p.accs():
        if lobby_admits(lb, a, via):
            log(f"lobby {lb.code}: party {p.id}'s join refused (not admitted, {via})")
            raise Fail(409, "not_allowed", SOCIAL_CANT_JOIN)


def party_lobby_join(p, lb, via):
    """The whole party joins LB (the checks done), the leader first; its search (if any) stopped, its vote left."""
    if p.leader.ticket:
        party_stop_search(p, f"{p.leader.name} joined a lobby")
    party_vote_leave(p)
    for a in p.accs():
        lobby_enter(lb, a, f"{via}, with a party")
    lb.broadcast()
    party_broadcast(p)


def party_lobby_leave(p, lb):
    """The leader leaves LB: the party leaves with them, back to the hub (each member's lobby.left "Your party left the
    lobby with ExampleRider")."""
    leader = p.leader
    for a in [x for x in p.accs() if x is not leader and x.lobby is lb]:
        lb.remove(a, why=f"Your party left the lobby with {leader.name}", party_move=True)
    lb.remove(leader, party_move=True)
    log(f"lobby {lb.code}: party {p.id} left with its leader ({p.size()})")
    party_broadcast(p)


def party_race_end(race):
    """A race's end (4.7, 4.8), after race.results and before any vote: a member whose game restarted during the race
    (kept for Rejoin event) leaves its party now."""
    for a in race.humans:
        if getattr(a, "party_boot", False) and a.party is not None:
            party_leave(a, f"{a.name} left the party", "You left the party: your game restarted")


def vote_counted(race, a):
    """A party member the leader's Race Again vote counts for (4.7, Q-S7): present (its event stream open), not busy,
    didn't leave the race (AUTO at its end), still on the race's results."""
    return a.events is not None and not busy_of(a) and a.id not in getattr(race, "left_ids", set()) and a.race is race


def party_ranked_after(race, back):
    """A ranked call-off's re-queue (RANKED.md 3.6, SOCIAL.md 4.6, Q-S12): a party's duo with one rider back in the
    search and the other not (the no-show) can't be a search and a party at once: the party ends, the present rider
    searching on alone."""
    ids = {a.id for a in back}
    slots = {a.id: s for s, a in enumerate(race.humans)}
    for i, j in race.duos:
        a, b = S.accounts.get(i), S.accounts.get(j)
        if a is None or b is None or a.party is None or a.party is not b.party or (i in ids) == (j in ids):
            continue
        on, off = (a, b) if i in ids else (b, a)
        missed = slots.get(off.id) in race.no_shows
        log(f"party {a.party.id}: the duo's partner {'missed the start' if missed else 'is not back'}: it ends")
        party_end(a.party, {on.id: f"{off.name} missed the start: you're back in the search alone" if missed
                            else "The party ended: you're back in the search alone",
                            off.id: "You missed the start: you left the party" if missed else "The party ended"})


def party_timeouts(now):
    """presence_sweep's party part (4.8): a member (the leader too) with no event stream for --member-timeout s leaves
    its party (its search stops); never during its race (the time-out counts again from the race's end)."""
    for p in list(S.parties.values()):
        for a in list(p.accs()):
            if a.events is not None or in_race(a) or a.party is not p:
                continue
            since = max(a.seen, getattr(a, "race_done_at", 0.0), a.lobby.race_ended if a.lobby is not None else 0.0)
            if now - since > ARGS.member_timeout:
                log(f"party {p.id}: {a.id} removed: not connected for {now - since:.0f} s")
                party_leave(a, f"{a.name} lost connection", "You were away too long and left the party")


def party_sweep():
    """Once a second (social_sweep): each party's party.updated when what it shows changed (a member away or back, busy
    lapsed, its state, a rename, riders or looks) since the last one sent."""
    for p in list(S.parties.values()):
        sig = party_sig(p)
        if sig != p.sig:
            party_broadcast(p)


# ---- invites (5.1) ----

def invite_problem(inv, now):
    """Why INV is no longer good, else None: expired; its place gone, in an event or full; its inviter gone from it."""
    if now >= inv["expires"]:
        return "expired"
    frm, to = S.accounts.get(inv["from"]), S.accounts.get(inv["to"])
    if frm is None or to is None or frm.banned or to.banned:
        return "gone"
    if inv["kind"] == "party":
        p = inv["party"]
        if S.parties.get(p.id) is not p or frm.party is not p:
            return "gone"
        if in_race(p.leader):
            return "event"
        if p.size() >= PARTY_MAX:
            return "full"
        lb = p.leader.lobby
        if lb is not None and to.lobby is not lb and (lb.state != "open" or len(lb.members) >= lobby_cap(lb)):
            return "full"
        return None
    lb = inv["lobby"]
    if S.lobbies.get(lb.code) is not lb or frm.lobby is not lb:
        return "gone"
    if lb.state != "open":
        return "event"
    if len(lb.members) >= lobby_cap(lb) and to.lobby is not lb:
        return "full"
    return None


def invites_drop(pred, end=True):
    """Drops the invites PRED picks; with END, a party of one left with no invite pending ends (4.2)."""
    gone = [inv for inv in S.social_invites.values() if pred(inv)]
    ends = set()
    for inv in gone:
        S.social_invites.pop(inv["id"], None)
        social_mark(inv["from"], inv["to"])
        p = inv["party"]
        if end and p is not None and p.size() == 1 and S.parties.get(p.id) is p:
            ends.add(p)
    for p in ends:
        if S.parties.get(p.id) is p and p.size() == 1 and not party_pending(p):
            party_end(p, default="")


def invites_sweep(now):
    """Once a second: the invites past their life or no longer good dropped (and a party of one with none left)."""
    invites_drop(lambda inv: invite_problem(inv, now) is not None)


def invite_new(kind, frm, to, party=None, lobby=None, delivered=True):
    """An invite (5.1): an opaque id of 8 from the lobby codes' alphabet (only its receiver can use it); at most 8 held
    for a rider (the oldest dropped)."""
    while True:
        iid = "".join(secrets.choice(CODE_CHARS) for _ in range(8))
        if iid not in S.social_invites:
            break
    now = time.monotonic()
    inv = {"id": iid, "kind": kind, "from": frm.id, "to": to.id, "party": party, "lobby": lobby, "at": now,
           "expires": now + (PARTY_INVITE_S if kind == "party" else LOBBY_INVITE_S), "delivered": delivered}
    S.social_invites[iid] = inv
    if delivered:
        held = sorted((i for i in S.social_invites.values() if i["to"] == to.id and i["delivered"]
                       and invite_problem(i, now) is None), key=lambda i: (i["at"], i["id"]))
        for old in held[:max(0, len(held) - INVITES_HELD)]:
            invites_drop(lambda i, old=old: i is old)
    social_mark(frm.id, to.id)
    log(f"social: {frm.id} invited a friend ({kind} {party.id if party is not None else lobby.code})")
    return inv


def invite_rate(acc):
    """10 invites a minute per inviter (2.4): 429."""
    now = time.monotonic()
    sent = [t for t in S.invite_sent.get(acc.id, []) if now - t < 60.0]
    if len(sent) >= INVITE_RATE:
        S.invite_sent[acc.id] = sent
        raise Fail(429, "rate_limited", "Too many invites. Try again in a minute.")
    S.invite_sent[acc.id] = sent + [now]


def invite_friend(acc, name):
    """The friend an invite names (to friends only, 5.1): 404 "No such friend."; offline (Appear offline answers the
    same) and racing refused."""
    f = social_rider(name)
    if f is None or not is_friend(acc.id, f.id):
        raise Fail(404, "not_found", "No such friend.")
    st = presence_state(f, acc)
    if st == "offline":
        raise Fail(409, "not_allowed", JOIN_WORDS["offline"])
    if st == "racing":
        raise Fail(409, "not_allowed", "Invite after their event.")
    return f


def invite_pending(acc, f, kind):
    now = time.monotonic()
    return any(i["from"] == acc.id and i["to"] == f.id and i["kind"] == kind and invite_problem(i, now) is None
               for i in S.social_invites.values())


def party_invite(acc, name):
    """POST /v1/party/invite {name} (4.2, 5.1): any member invites a friend; with no party, a party of one (you
    leading) while it is pending. Not delivered (answered alike): a block either way with anyone in the party or its
    lobby, a removal from its lobby, the friend's decline of your invite in the last 10 minutes."""
    f = invite_friend(acc, name)
    p = acc.party
    if p is not None and f.party is p:
        raise Fail(409, "not_allowed", "They're already in your party.")
    if p is not None and p.leader.ticket:
        raise Fail(409, "not_allowed", "Your party is searching.")
    if in_race(acc) or (p is not None and in_race(p.leader)):
        raise Fail(409, "not_allowed", "Not during an event.")
    lb = (p.leader if p is not None else acc).lobby
    if lb is not None and f.lobby is not lb and lb.state != "open":
        raise Fail(409, "not_allowed", "Not during an event.")
    if lb is not None and f.lobby is not lb and len(lb.members) >= lobby_cap(lb):
        raise Fail(409, "not_allowed", "Your lobby is full.")
    if p is not None and p.size() >= PARTY_MAX:
        raise Fail(409, "not_allowed", "Your party is full.")
    if invite_pending(acc, f, "party"):
        raise Fail(409, "not_allowed", "Already invited.")
    invite_rate(acc)
    if p is None:
        p = Party(acc)
        log(f"party {p.id}: made by {acc.id} (an invite)")
    lb = p.leader.lobby
    delivered = not any(blocked_either(a.id, f.id) for a in p.accs()) \
        and S.invite_cooldowns.get((acc.id, f.id), 0.0) <= time.monotonic() \
        and not (lb is not None and lb is not f.lobby and lobby_admits(lb, f, "code"))
    invite_new("party", acc, f, party=p, delivered=delivered)
    if p.size() == 1 and p.sig != party_sig(p):         # (round R5A: once, not again on each of its invites)
        party_broadcast(p)
    return dict(social_reply(acc), party=party_json(p, acc), result="invited")


def lobby_invite(acc, lid, name):
    """POST /v1/lobbies/{id}/invite {name} (5.1): any lobby member invites a friend (as good as the code, whatever the
    lobby's visibility). Not delivered (answered alike): a block either way with anyone in it, its removal, the
    friend's decline of your invite in the last 10 minutes."""
    lb = acc.lobby
    if lb is None or str(lb.id) != lid:
        raise Fail(409, "not_allowed", "You are not in that lobby.")
    f = invite_friend(acc, name)
    if f.lobby is lb:
        raise Fail(409, "not_allowed", "They're already in your lobby.")
    if lb.state != "open":
        raise Fail(409, "not_allowed", "The event is under way.")
    if len(lb.members) >= lobby_cap(lb):
        raise Fail(409, "not_allowed", "Your lobby is full.")
    if invite_pending(acc, f, "lobby"):
        raise Fail(409, "not_allowed", "Already invited.")
    invite_rate(acc)
    delivered = not lobby_admits(lb, f, "code") and S.invite_cooldowns.get((acc.id, f.id), 0.0) <= time.monotonic()
    invite_new("lobby", acc, f, lobby=lb, delivered=delivered)
    return dict(social_reply(acc), result="invited")


def invite_of(acc, iid):
    """The invite IID held for ACC, still good (else 410 gone: expired, the place gone or full, never delivered)."""
    inv = S.social_invites.get(str(iid)[:16].upper())
    if inv is None or inv["to"] != acc.id or not inv["delivered"] or invite_problem(inv, time.monotonic()):
        raise Fail(410, "gone", INVITE_GONE)
    return inv


def invite_accept(acc, iid, body):
    """POST /v1/invites/{id}/accept (4.2, 5.1). A party invite: as Join with no friendship to the leader needed and
    past the party's removed list (the invite counts as its lobby's code; blocks still apply: a block since answers
    as an expired invite); you leave your own party first. A lobby invite: as the leader, your party comes along if
    the lobby admits it; as a member, you leave your party first. From your own lobby or search: refused."""
    inv = invite_of(acc, iid)
    if inv["kind"] == "party":
        p = inv["party"]
        if acc.party is p:
            invites_drop(lambda i: i is inv)
            return dict(social_reply(acc), party=party_json(p, acc), result="joined")
        lb = p.leader.lobby
        if any(blocked_either(a.id, acc.id) for a in p.accs()) or (
                lb is not None and acc.lobby is not lb and lobby_admits(lb, acc, "code")):
            raise Fail(410, "gone", INVITE_GONE)
        if p.leader.ticket:
            raise Fail(409, "not_allowed", f"{p.leader.name}'s party is searching.")
        own_place_check(acc, lb, p)
        if acc.party is not None:
            party_leave(acc, f"{acc.name} left the party")
        vote_withdraw(acc)
        riders_of(body, acc)
        if lb is not None and acc.lobby is not lb:
            lobby_enter(lb, acc, "a party invite")
            lb.broadcast()
        party_join(p, acc, "an invite")         # (its invites to P go there: a party of one never ends on the way)
        out = dict(social_reply(acc), party=party_json(p, acc), result="joined")
        if lb is not None:
            out["lobby"] = lb.json()
        return out
    lb = inv["lobby"]
    if acc.lobby is lb:
        invites_drop(lambda i: i is inv)
        return dict(social_reply(acc), lobby=lb.json(), result="joined")
    if lobby_admits(lb, acc, "code"):
        raise Fail(410, "gone", INVITE_GONE)
    p = party_of(acc)
    if p is not None and acc is p.leader:
        if acc.ticket:
            raise Fail(409, "not_allowed", "Cancel your search first.")
        party_move_check(p)
        party_lobby_check(p, lb, "code")
        riders_of(body, acc)
        invites_drop(lambda i: i is inv)
        party_lobby_join(p, lb, "a lobby invite")
    else:
        own_place_check(acc, None, None)
        if acc.party is not None and acc.party.size() >= 2:
            party_leave(acc, f"{acc.name} left the party")
        vote_withdraw(acc)
        riders_of(body, acc)
        invites_drop(lambda i: i is inv)
        lobby_enter(lb, acc, "a lobby invite")
        lb.broadcast()
    return dict(social_reply(acc), lobby=lb.json(), result="joined")


def invite_decline(acc, iid):
    """POST /v1/invites/{id}/decline: gone; that inviter's invites to you kept undelivered for 10 minutes (2.4: the
    inviter sees "Invited" until each would have expired, you nothing). A party of one ends with its last invite."""
    inv = invite_of(acc, iid)
    S.invite_cooldowns[(inv["from"], acc.id)] = time.monotonic() + INVITE_COOLDOWN_S
    invites_drop(lambda i: i is inv)
    log(f"social: {acc.id} declined an invite")
    return dict(social_reply(acc), result="declined")


def party_join_friend(acc, f, p, body):
    """Join from presence into friend F's party P (4.2, 5.2): P admits ACC (party_admits; a refusal from someone's
    choice reads "You can't join that party."), ACC's own place allows it; ACC leaves its own party first; into P's
    lobby too when it is in one."""
    why = party_admits(p, acc)
    if why is not None:
        if why == SOCIAL_NOT_OPEN:
            log(f"party {p.id}: {acc.id}'s join refused (not admitted)")
            why = PARTY_CANT_JOIN
        raise Fail(409, "full" if "full" in why else "not_allowed", why)
    lb = p.leader.lobby
    own_place_check(acc, lb, p)
    if acc.party is not None:
        party_leave(acc, f"{acc.name} left the party")
    vote_withdraw(acc)
    riders_of(body, acc)
    if lb is not None and acc.lobby is not lb:
        lobby_enter(lb, acc, "from Friends")
        lb.broadcast()
    party_join(p, acc, "from Friends")
    out = {"party": party_json(p, acc), "result": "joined"}
    if lb is not None:
        out["lobby"] = lb.json()
    return out


def party_kick(acc, name):
    """POST /v1/party/kick {name}: the leader's (4.2): that member out of the party (and its lobby, if in one), onto the
    party's removed list; refused while the party races."""
    p = acc.party
    if p is None or acc is not p.leader:
        raise Fail(409, "not_allowed", "Only the party leader can do that.")
    v = next((a for a in p.accs() if a is not acc and a.name.lower() == str(name).lower()), None)
    if v is None:
        raise Fail(404, "not_found", "No such member.")
    if p.state() == "racing":
        raise Fail(409, "not_allowed", "Not during an event.")
    party_remove(p, v, lobby_too=True)
    return party_reply(acc)


def party_promote(acc, name):
    """POST /v1/party/promote {name}: the leader's: another member leads; refused while searching or racing."""
    p = acc.party
    if p is None or acc is not p.leader:
        raise Fail(409, "not_allowed", "Only the party leader can do that.")
    v = next((a for a in p.accs() if a is not acc and a.name.lower() == str(name).lower()), None)
    if v is None:
        raise Fail(404, "not_found", "No such member.")
    if p.leader.ticket:
        raise Fail(409, "not_allowed", "Not during a search.")
    if p.state() == "racing":
        raise Fail(409, "not_allowed", "Not during an event.")
    p.leader = v
    log(f"party {p.id}: {v.id} leads now (promoted)")
    party_changed(p, f"{v.name} leads the party now", {v.id: "You lead the party now"})
    return party_reply(acc)


def busy_set(acc, body):
    """PUT /v1/me/busy {busy: "customizing" | ""} (4.8): the party card's "Customizing"; going busy stops the party's
    search; the flag lapses after 10 minutes."""
    b = body.get("busy", "")
    if b not in BUSY_WORDS and b != "":
        raise Fail(400, "bad_request", "busy: customizing or \"\".")
    acc.busy = (b, time.monotonic() + BUSY_S) if b else ("", 0.0)
    p = acc.party
    if p is not None:
        if b:
            party_stop_search(p, f"The search stopped: {acc.name} is customizing")
        party_broadcast(p)
    return {"busy": busy_of(acc), "party": party_json(p, acc)}


def party_route(method, p, acc, body):
    """Round S2's /v1 calls (SOCIAL.md 7.2), under LOCK. @return the reply, or None when P isn't one; raises Fail."""
    n = len(p)
    if not (p[:2] in (["v1", "party"], ["v1", "invites"]) or p == ["v1", "me", "busy"]
            or (n == 4 and p[:2] == ["v1", "lobbies"] and p[3] == "invite")):
        return None
    social_gate(acc)
    if p == ["v1", "party"] and method == "GET":
        return party_reply(acc)
    if p == ["v1", "party", "invite"] and method == "POST":
        return party_invite(acc, social_name(body.get("name")))
    if p == ["v1", "party", "leave"] and method == "POST":
        party_leave(acc, f"{acc.name} left the party")
        return party_reply(acc)
    if p == ["v1", "party", "kick"] and method == "POST":
        return party_kick(acc, social_name(body.get("name")))
    if p == ["v1", "party", "promote"] and method == "POST":
        return party_promote(acc, social_name(body.get("name")))
    if n == 4 and p[1] == "lobbies" and method == "POST":
        return lobby_invite(acc, p[2], social_name(body.get("name")))
    if n == 4 and p[1] == "invites" and p[3] in ("accept", "decline") and method == "POST":
        return invite_accept(acc, p[2], body) if p[3] == "accept" else invite_decline(acc, p[2])
    if p == ["v1", "me", "busy"] and method == "PUT":
        return busy_set(acc, body)
    raise Fail(404, "not_found", f"No call {method} /{'/'.join(p)}.")


def invites_json(v, now):
    """V's invites for the snapshot (7.2): delivered, still good, newest first; the place in counts only."""
    out = []
    for inv in sorted(S.social_invites.values(), key=lambda i: (-i["at"], i["id"])):
        if inv["to"] != v.id or not inv["delivered"] or invite_problem(inv, now) is not None:
            continue
        frm = S.accounts[inv["from"]]
        row = {"id": inv["id"], "kind": inv["kind"], "from": frm.name,
               "expires_in_ms": max(0, int((inv["expires"] - now) * 1000))}
        if inv["kind"] == "party":
            row["party"] = {"riders": inv["party"].size()}
        else:
            lb = inv["lobby"]
            row["lobby"] = {"event": lb.settings.get("event", ""),
                            "format": (lb.settings.get("rules") or {}).get("format", ""),
                            "course": (lb.settings.get("track") or {}).get("title", ""), "riders": len(lb.members)}
        out.append(row)
    return out


def party_shown(f):
    """F's party as presence shows it (3.1): a party with other members, else None."""
    return party_of(f)


def party_forget(acc):
    """A ban or a deletion (7.5, 7.6): the invites from and to ACC dropped (its party: revoke_account)."""
    invites_drop(lambda inv: acc.id in (inv["from"], inv["to"]))
    for k in [k for k in S.invite_cooldowns if acc.id in k]:
        del S.invite_cooldowns[k]
    S.invite_sent.pop(acc.id, None)
    S.party_due.pop(acc.id, None)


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
    global S, RECORDS, RM
    import io
    import socket as so
    import types
    S = State()
    saved = (ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.rate, ARGS.social, ARGS.lobby_max, ARGS.crash_dir,
             ARGS.ai_fill, ARGS.member_timeout, RECORDS, RM)
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.social, ARGS.crash_dir = None, "", "", False, "on", ""
    ARGS.rate, ARGS.lobby_max, ARGS.ai_fill = (1000.0, 1000.0), 6, 60.0
    RECORDS, RM = None, RankedMem()
    RM.gate = 1
    tmp = tempfile.mkdtemp(prefix="ssx3_social_test_")
    out, real, real_time, real_mono = io.StringIO(), sys.stdout, time.time, time.monotonic
    wall, mono = [float(FIXTURE_T0)], [5000.0]
    fails, replies = [], []
    real_start, real_ranked_start = start_race, ranked_start
    BASE = 987654301                            # distinctive account ids: the scan finds any that leaks

    def check(what, cond):
        if not cond:
            fails.append(what)

    def mk(name, i):
        a = Account(BASE + i, name, "email")
        a.name_set, a.created = True, wall[0]
        S.accounts[a.id] = a
        return a

    def online(*xs):
        for a in xs:
            a.events = queue.Queue()

    def call(acc, method, path, body=None, scan=None):
        """A /v1 call through route(); the social calls' replies are kept for the id scan (a lobby's or a search's
        rows carry account ids by design: SOCIAL.md 7.2's note, section 11)."""
        try:
            with LOCK:
                obj = route(method, path, acc, dict(body or {}))
            st = 200
        except Fail as f:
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
        with LOCK:
            return social_sweep()

    def names(rows):
        return [x["name"] for x in rows]

    def req(a, name):
        return call(a, "POST", "/v1/friends/requests", {"name": name})

    def friend(a, b):
        with LOCK:
            friends_make(a, b)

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
        S.social_hash.pop(B.id, None)
        sweep()
        check("the receiver's friends.updated", [names(x["requests_in"]) for x in updates(B)] == [["SocA"]])
        check("Already sent.", req(A, "SocB") == (409, {"error": "not_allowed", "message": "Already sent."}))
        st, r = call(B, "POST", "/v1/friends/requests/SocA/accept")
        check(f"accept ({st})", st == 200 and r.get("result") == "accepted" and names(r["social"]["friends"]) ==
              ["SocA"] and not r["social"]["requests_in"])
        sa = snap(A)
        check("the sender's side: friends, nothing pending", names(sa["friends"]) == ["SocB"] and not
              sa["requests_out"] and sa["friends"][0]["since"] == iso(wall[0]))
        check("You're already friends.", req(A, "SocB")[1].get("message") == "You're already friends.")
        check("That's you. / No such rider.", req(A, "SocA")[1].get("message") == "That's you."
              and req(A, "Nobody9") == (404, {"error": "not_found", "message": "No such rider."}))
        # crossing requests: an accept
        req(C, "SocD")
        st, r = req(D, "SocC")
        check(f"crossing requests accept ({st})", st == 200 and r.get("result") == "accepted"
              and is_friend(C.id, D.id) and not S.requests)
        # a decline: the sender's Sent unchanged; a re-send kept undelivered for 30 days, answered alike
        req(E, "SocF")
        before = snap(E)
        st, r = call(F, "POST", "/v1/friends/requests/SocE/decline")
        check(f"decline ({st})", st == 200 and not r["social"]["requests_in"])
        check("a decline leaves the sender's Sent unchanged", snap(E) == before)
        check("a repeat after a decline: Already sent.", req(E, "SocF")[1].get("message") == "Already sent.")
        check("a declined request can't be accepted after", call(F, "POST", "/v1/friends/requests/SocE/accept")[0]
              == 404)
        ex_f = export_json(F)["export"]["social"]
        ex_e = export_json(E)["export"]["social"]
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
        mono[0] += SOCIAL_QUIET_S + 1
        req(A, "SocC")
        check("a re-send after 24 h: a toast again", [x["quiet"] for x in snap(C)["requests_in"]] == [False])
        check("No such request.", call(C, "POST", "/v1/friends/requests/SocZ/accept")[1].get("message")
              == "No such request." and call(A, "DELETE", "/v1/friends/requests/SocZ")[0] == 404)
        # expiry (30 days, the wall clock): the requests and the decline go; then a request is delivered
        wall[0] += SOCIAL_REQUEST_S + 10
        check("an expired request: gone from both at once", not snap(C)["requests_in"] and not snap(A)["requests_out"])
        with LOCK:
            social_expire(wall[0])
        check("expiry drops the requests and the decline", (A.id, C.id) not in S.requests
              and (E.id, F.id) not in S.requests and (F.id, E.id) not in S.declines)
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
              r1 == r2 == r3 and r1[0] == 409 and r1[1]["message"] == SOCIAL_REFUSED)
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
        S.social_day.pop(J.id, None)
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
            with LOCK:
                friends_end(K.id, x.id)
        S.requests.clear()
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
              is_friend(K.id, L.id) and not is_friend(L.id, K.id))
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
        check(f"joinable per viewer: blocked {pl}, not {pn}", pl["joinable"] is False and pl["why"] == SOCIAL_NOT_OPEN
              and pn["joinable"] is True and pn["why"] == "" and pn["state"] == "lobby" and pn["riders"] == 2)
        refused = [call(L, "POST", f"/v1/lobbies/{code}/join")]
        st, lbl = call(L, "POST", "/v1/lobbies", {})
        refused.append(call(K, "POST", f"/v1/lobbies/{lbl['lobby']['code']}/join"))     # the other way
        call(L, "POST", f"/v1/lobbies/{lbl['lobby']['id']}/leave")
        call(N, "POST", "/v1/friends/SocM/join")
        check("a join from Friends", N.lobby is S.lobbies.get(code))
        call(M, "POST", f"/v1/lobbies/{lid}/kick", {"member": N.id})
        refused.append(call(N, "POST", f"/v1/lobbies/{code}/join"))                    # a removal
        check("a removed rider reads Not open to join", pres(N, "SocM")["why"] == SOCIAL_NOT_OPEN)
        call(M, "POST", f"/v1/lobbies/{lid}/settings", {"visibility": 0})
        check("Code only: Not open to join", pres(O, "SocM")["why"] == SOCIAL_NOT_OPEN)
        refused.append(call(O, "POST", "/v1/friends/SocM/join"))                       # Code only from Friends
        check(f"the lobby refusals: a block both ways, a removal, Code only: one body ({refused})",
              all(x == (409, {"error": "not_allowed", "message": SOCIAL_CANT_JOIN}) for x in refused))
        check("Code only: a code still works", call(O, "POST", f"/v1/lobbies/{code}/join")[0] == 200)
        call(O, "POST", f"/v1/lobbies/{lid}/leave")
        call(M, "POST", f"/v1/lobbies/{lid}/settings", {"visibility": 1})
        call(K, "POST", f"/v1/lobbies/{code}/join")     # (its refused join above took it out: round HL's rule)
        friend(P, K)
        check("its host isn't your friend: Not open to join", pres(P, "SocK")["why"] == SOCIAL_NOT_OPEN
              and pres(N, "SocK") is None)
        # matchmaking ignores blocks (Q-S2): Quick Match and ranked put K and L in one race
        made = []
        globals()["start_race"] = lambda humans, *a, **k: made.append(list(humans))
        globals()["ranked_start"] = lambda group, *a, **k: made.append(list(group))
        call(K, "POST", f"/v1/lobbies/{lid}/leave")
        call(K, "POST", "/v1/queue", {"mode": 0})
        call(L, "POST", "/v1/queue", {"mode": 0})
        mono[0] += ARGS.ai_fill + 1
        with LOCK:
            queue_step()
        check(f"Quick Match: the blocked pair in one race ({made})", any({K, L} <= set(g) for g in made))
        made.clear()
        for x in (K, L, Q, R, T, U):
            x.queue_key, x.ticket, x.ranked_mate = ("ranked", "", "race"), S.next_ticket, None
            S.next_ticket += 1
            S.queue.append((x, mono[0]))
        with LOCK:
            queue_step()
        check(f"ranked: the blocked pair in one match ({made})", any({K, L} <= set(g) for g in made))
        for x in accs:
            x.ticket, x.race = None, None
        S.queue.clear()
        globals()["start_race"], globals()["ranked_start"] = real_start, real_ranked_start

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
        with LOCK:
            on = status_json()["online"]["riders"]
            ARGS.alpha = True
            on_alpha = status_json()["online"]["riders"]
            ARGS.alpha = False
        check(f"out of online.riders ({on}, {on_alpha})", on == len(S.accounts) - 1
              and on_alpha == sum(a.events is not None for a in S.accounts.values()) - 1)
        call(X, "POST", f"/v1/lobbies/{X.lobby.id}/leave")
        call(W, "POST", f"/v1/lobbies/{W.lobby.id}/leave")
        with LOCK:
            idle1 = ranked_queue_ctx("race")[2]
            call(X, "PUT", "/v1/me/social", {"appear_offline": False})
            idle2 = ranked_queue_ctx("race")[2]
        check(f"out of R2's early start count ({idle1}, {idle2})", idle2 == idle1 + 1)
        Y.events = queue.Queue()

        # 8. each presence state, as V sees it
        for x in (Q, R, T, U, Ss, Z):
            friend(V, x)
        call(Q, "POST", "/v1/queue", {"mode": 0})
        R.queue_key, R.ticket = ("ranked", "", "race"), 99
        st, lbt = call(T, "POST", "/v1/lobbies", {})
        tl = S.lobbies[lbt["lobby"]["code"]]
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
        ARGS.lobby_max = 1
        check("a full lobby", pres(V, "SocT")["why"] == "Their lobby is full.")
        ARGS.lobby_max = 6
        check("an open lobby: joinable", pres(V, "SocT")["joinable"] is True)
        check("in_race: a lobby's race over is none; racing and a vote are", not in_race(Z) and in_race(U)
              and in_race(Ss))
        with LOCK:
            idle_a = ranked_queue_ctx("race")[2]
            Z.race = None
            idle_b = ranked_queue_ctx("race")[2]
        check(f"R2's early start count with in_race: a lobby's race over doesn't hide a rider ({idle_a}, {idle_b})",
              idle_a == idle_b)
        for x in (Q, R, U, Ss):
            x.race, x.ticket = None, None
        S.queue.clear()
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
        check("an invite's countdown is out of the hash", social_hash(s1) == social_hash(
            dict(s1, invites=[{"id": "K7M2QAXB", "kind": "party", "expires_in_ms": 51000}])))
        call(Q, "DELETE", "/v1/queue")
        # 10. nothing to a racer; one snapshot after race.results (a lobby race's real finish)
        st, lbr = call(R, "POST", "/v1/lobbies", {})
        rl = S.lobbies[lbr["lobby"]["code"]]
        friend(R, Q)
        sweep()
        drain(R)
        rr = Race([R], dict(POOL[0]), rl)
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
        check("nothing social to a racer", not updates(R) and R.id in S.social_held)
        with LOCK:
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
        with LOCK:
            social_stream_open(V)
        sweep()
        check("a fresh stream resets the hash: a snapshot", len(updates(V)) == 1)

        # 12. a rename shown; the old name held 30 days (404; taken by nobody else; its owner takes it back)
        friend(A, B)
        sweep()
        drain(B)
        with LOCK:
            name_take(A, "SocA2")
        sweep()
        check("a rename shows at once", [names(x["friends"]) for x in updates(B)][-1:] == [["SocA2"]])
        check("the old name: No such rider.", req(C, "SocA") == (404, {"error": "not_found",
                                                                       "message": "No such rider."}))
        with LOCK:
            bad = name_verdict("SocA", C, renaming=True)
            mine = name_verdict("SocA", A, renaming=True, force=True)
        check("held: nobody else takes it; its owner may", bad is not None and bad.word == "name_taken"
              and mine is None and call(C, "GET", "/v1/names/SocA", scan=False)[0] == 409)
        with LOCK:
            name_take(A, "SocA", cooldown=False)
        check("its owner took it back: SocA2 held now", "soca" not in S.names_held and "soca2" in S.names_held)
        wall[0] += NAME_HOLD_S + 1
        with LOCK:
            free = name_verdict("SocA2", C, renaming=True)
        check("after 30 days the name is free", free is None)

        # 13. a banned rider hidden and back; a deleted one gone
        friend(E, F)
        req(E, "SocG")
        with LOCK:
            account_ban(E, "a test")
        check("banned: hidden, its requests dropped", "SocE" not in names(snap(F)["friends"])
              and not [k for k in S.requests if E.id in k] and req(F, "SocE")[0] == 404)
        with LOCK:
            account_unban(E)
        check("unbanned: back as it was", "SocE" in names(snap(F)["friends"]))
        friend(D, G)
        req(D, "SocH")
        call(D, "POST", "/v1/blocks", {"name": "SocI"})
        with LOCK:
            account_delete(D)
        check("deleted: gone from every list and row", "SocD" not in names(snap(C)["friends"])
              and not any(D.id in k for book in (S.requests, S.declines, S.blocks) for k in book)
              and not any(D.id == a or D.id in m for a, m in S.friends.items()))

        # 14. the social file: round trip, a failed save retried, orphans dropped, an unknown version, the state file
        friend(F, G)
        call(F, "PUT", "/v1/me/social", {"requests": "friends_of_friends"})
        req(H, "SocJ")
        call(J, "POST", "/v1/friends/requests/SocH/decline")
        ARGS.state = os.path.join(tmp, "missing", "hub_state.json")
        st, _ = call(J, "POST", "/v1/blocks", {"name": "SocK"})
        check(f"a failed save: still 200, retried ({st})", st == 200 and S.social_save_due
              and "kept in memory" in out.getvalue())
        os.makedirs(os.path.dirname(ARGS.state))
        sweep()
        check("the retry saved it", not S.social_save_due and os.path.isfile(social_path())
              and social_path().endswith("hub_state.social.json"))
        check("the social file is 0600", os.stat(social_path()).st_mode & 0o777 == 0o600)
        with LOCK:
            name_take(fill[2], "Fill002x")     # (a live hold for the state file's round trip)
            social_expire(wall[0])
            save_state()
        data, held = social_data(), dict(S.names_held)
        state_bytes = open(ARGS.state, "rb").read()
        old_s = S
        S = State()
        with LOCK:
            load_state()
            load_social()
        check("the social file round-trips", social_data() == data and S.names_held == held
              and json.loads(state_bytes)["version"] == 2)
        friend(S.accounts[K.id], S.accounts[M.id])
        with LOCK:
            save_social()
        check("social changes leave the state file untouched", open(ARGS.state, "rb").read() == state_bytes)
        S = old_s
        with open(social_path()) as f:
            raw = json.load(f)
        raw["friends"].append([BASE, BASE + 999, 1.0])
        raw["blocks"].append([BASE + 998, BASE, 1.0])
        with open(social_path(), "w") as f:
            json.dump(raw, f)
        S = State()
        with LOCK:
            load_state()
            load_social()
        check("rows naming a missing account dropped at load", "2 rows naming a missing account dropped"
              in out.getvalue() and BASE + 999 not in S.friends.get(BASE, {}))
        with open(social_path(), "w") as f:
            json.dump(dict(raw, version=2), f)
        before_bytes = open(social_path(), "rb").read()
        S = State()
        with LOCK:
            load_state()
            load_social()
            friends_make(S.accounts[K.id], S.accounts[L.id])
            save_social()
        check("an unknown version: not loaded, never saved over", S.social_ro and not S.blocks
              and open(social_path(), "rb").read() == before_bytes)
        old_state = {"version": 2, "next_id": 1001, "accounts": [{"id": BASE + 500, "name": "OldOne", "name_set": True,
                     "name_changed": 0.0, "provider": "discord", "riders": [4, 0, 8, 5, 9, 6]}],
                     "identities": [], "families": []}
        ARGS.state = os.path.join(tmp, "old", "hub_state.json")
        os.makedirs(os.path.dirname(ARGS.state))
        with open(ARGS.state, "w") as f:
            json.dump(old_state, f)
        old_bytes = open(ARGS.state, "rb").read()
        S = State()
        with LOCK:
            load_state()
            load_social()
            acc_old = S.accounts.get(BASE + 500)
            acc_old.events = queue.Queue()
        check("a pre-0.9.0 state file loads", acc_old is not None and not S.names_held and not S.friends)
        call(acc_old, "PUT", "/v1/me/social", {"appear_offline": True})
        check("a pre-0.9.0 state file untouched; the social file beside it", open(ARGS.state, "rb").read() ==
              old_bytes and os.path.isfile(social_path()))
        S = old_s
        ARGS.state = None

        # 15. --social off; features and instance
        with LOCK:
            st_on = status_json()
        ARGS.social = "off"
        with LOCK:
            st_off = status_json()
        check("features and instance", st_on["features"] == ["social"] and st_off["features"] == []
              and re.fullmatch(r"[0-9a-f]{16}", st_on["instance"]) and st_on["instance"] == st_off["instance"])
        check("--social off: 503 social_off, no push", call(A, "GET", "/v1/friends")[0] == 503
              and call(A, "POST", "/v1/blocks", {"name": "SocB"})[1].get("error") == "social_off" and sweep() == 0)
        ARGS.social = "on"
        call(B, "POST", "/v1/blocks", {"name": "SocC"})
        replies.append(st_on)

        # 16. the admin's counts (never who) and clear-requests
        req(fill[1], "SocA")
        req(fill[1], "SocB")
        with LOCK:
            line = adm_social(["SocB"], "SocB")
            cleared = adm_social(["clear-requests", fill[1].name], f"clear-requests {fill[1].name}")
        check(f"admin social: counts only ({line})", "friends 1" in line and "requests in 1" in line
              and "blocks made 1" in line and "SocA" not in line and "SocC" not in line)
        check(f"admin social clear-requests ({cleared})", cleared.startswith("social: 2 outgoing")
              and not [k for k in S.requests if k[0] == fill[1].id])
    finally:
        time.time, time.monotonic = real_time, real_mono
        globals()["start_race"], globals()["ranked_start"] = real_start, real_ranked_start

    # 17. over HTTP (the real clocks): Recent riders (a pre-route dispatch), friends.updated on a stream, the rate limit
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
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
        RECORDS = Records(os.path.join(tmp, "results.db"), "alpha")
        now = time.time()
        gone, banned = BASE + 90, fill[5]
        with LOCK:
            account_ban(banned, "a test")
            for x in (A, B, C, G, H):
                x.events = None
        with RECORDS.mu, RECORDS.tx():
            for key, ago, outcome, rows in (("r1", 2, "finished", [A, gone, banned, B]), ("r2", 1, "finished", [A, C]),
                                            ("r3", 40, "finished", [A, E]), ("r4", 0.5, "failed", [A, F])):
                RECORDS.db.execute("INSERT INTO races (run_key, started_at, outcome, pack, location, title) VALUES "
                                   "(?, ?, ?, -1, 1, 'Metro-City')", (key, now - ago * 86400, outcome))
                for slot, x in enumerate(rows):
                    RECORDS.db.execute("INSERT INTO race_riders (run_key, slot, account_id, name_at_time) VALUES "
                                       "(?, ?, ?, 'x')", (key, slot, x if isinstance(x, int) else x.id))
        with LOCK:
            call(A, "POST", "/v1/blocks", {"name": "SocC"})
            st, lbg = call(G, "POST", "/v1/lobbies", {})
            call(A, "POST", f"/v1/lobbies/{lbg['lobby']['code']}/join")
            tok_a, tok_b = issue(A, None)["access"], issue(B, None)["access"]
        st, rec = http_call("GET", "/v1/riders/recent", tok_a)
        replies.append(rec)
        rows = {x["name"]: x for x in rec.get("riders", [])}
        check(f"Recent riders: the lobby first, newest first, deleted / banned / old / failed left out ({st}, {rec})",
              st == 200 and [x["name"] for x in rec["riders"]] == ["SocG", "SocC", "SocB"]
              and rows["SocC"]["blocked"] is True and rows["SocB"]["friend"] is True
              and rows["SocB"]["course"] == "Metro-City" and rows["SocG"]["last_raced"] is None
              and rows["SocB"]["last_raced"] is not None)
        RECORDS = None
        st, rec = http_call("GET", "/v1/riders/recent", tok_a)
        replies.append(rec)
        check(f"records off: 503 records_off with the lobby's riders ({st})", st == 503
              and rec.get("error") == "records_off" and [x["name"] for x in rec.get("riders", [])] == ["SocG"])
        # friends.updated on a real event stream (its open resets the hash)
        c = so.create_connection(("127.0.0.1", port), timeout=5)
        c.sendall(f"GET /v1/events HTTP/1.1\r\nHost: x\r\nAuthorization: Bearer {tok_b}\r\n\r\n".encode())
        c.recv(4096)
        for _ in range(50):
            with LOCK:
                if B.events is not None:
                    break
            time.sleep(0.05)
        http_call("POST", "/v1/friends/requests", tok_a, {"name": "SocH"})
        with LOCK:
            social_sweep()
        got, end = b"", time.monotonic() + 5
        while b"event: friends.updated" not in got and time.monotonic() < end:
            got += c.recv(65536)
        c.close()
        check("friends.updated on the event stream", b"event: friends.updated" in got)
        for line in got.decode(errors="replace").splitlines():
            if line.startswith("data: "):
                replies.append(json.loads(line[6:]))
        ARGS.rate, ARGS.alpha = (10.0, 20.0), True     # (the limits are the alpha's)
        codes = [http_call("GET", "/v1/friends", tok_a)[0] for _ in range(30)]
        ARGS.alpha = False
        check(f"the hub's per-call limit: 429 ({codes.count(429)} of 30)", codes.count(429) >= 5
              and codes.count(200) >= 15)
    finally:
        httpd.shutdown()
        sys.stdout = real
        (ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.rate, ARGS.social, ARGS.lobby_max, ARGS.crash_dir,
         ARGS.ai_fill, ARGS.member_timeout, RECORDS, RM) = saved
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


def matchmaking_self_test():  # noqa: C901
    """Round MM (HUB.md 57): several searches at once (POST /v1/queue `picks`), made-up riders only, with faked
    clocks and a stand-in for the race server's start. Ranked: two picks, one matches and the rider leaves the other
    in the same step (no second Match found); both able to match in the same tick (one match; the other queue keeps
    its rider); Cancel leaves every queue; a call-off puts each rider back in all its picks; other picks re-search,
    the same ones keep the search. Refused (400): a mixed list, an empty one, nine picks, an unknown ladder, a mode
    out of range. A party of 2: ranked picks with Showoff 409 party, Race alone a duo; a member's 409; casual picks
    with Showoff 409 party, Race + Jam one entry for both. Quick Match picks: a match takes the group out of every
    queue, the found status names the pick; the same tick on two keys makes one match. queue.status's picks rows,
    presence's picks; old single-pick clients unchanged (the old fields, a single search matching a multi-pick
    searcher, the old switch rules)."""
    global S, RECORDS, RM
    import io
    import types
    S = State()
    saved = (ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.rate, ARGS.social, ARGS.lobby_max, ARGS.crash_dir,
             ARGS.ai_fill, ARGS.member_timeout, ARGS.exe, ARGS.runs, ARGS.vote, ARGS.showoff, ARGS.track, ARGS.preset,
             ARGS.test_force_event, ARGS.ranked_level, RECORDS, RM, dict(SERVER_KEYS))
    tmp = tempfile.mkdtemp(prefix="ssx3_mm_test_")
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.social, ARGS.crash_dir = None, "", "", False, "on", ""
    ARGS.rate, ARGS.lobby_max, ARGS.ai_fill, ARGS.member_timeout, ARGS.vote = (1000.0, 1000.0), 6, 60.0, 30.0, 20.0
    ARGS.exe, ARGS.runs, ARGS.showoff, ARGS.track, ARGS.preset = "", os.path.join(tmp, "runs"), None, None, ""
    ARGS.test_force_event, ARGS.ranked_level = None, 0
    os.makedirs(ARGS.runs, exist_ok=True)
    SERVER_KEYS.clear()
    SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": False, "dropin": False,
                        "dropin_heats": False, "min_humans": True, "builds": set()})
    RECORDS, RM = None, RankedMem()
    RM.gate = 1
    out, real, real_time, real_mono = io.StringIO(), sys.stdout, time.time, time.monotonic
    wall, mono = [float(FIXTURE_T0)], [9000.0]
    fails, started, checks = [], [], [0]
    real_start, real_check = start_race, ranked_check

    def check(what, cond):
        checks[0] += 1
        if not cond:
            fails.append(what)

    def mk(name, i):
        a = Account(987660001 + i, name, "email")
        a.name_set, a.created = True, wall[0]
        a.events = queue.Queue()
        S.accounts[a.id] = a
        return a

    def call(acc, method, path, body=None):
        try:
            with LOCK:
                obj = route(method, path, acc, dict(body or {}))
            st = 200
        except Fail as f:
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
        with LOCK:
            queue_step()

    def fake_check(acc, ladder):                # (no records here: ranked's own checks are R2's suite's)
        if ladder not in LADDERS:
            raise Fail(400, "bad_request", "ranked: race or showoff.")
        if acc.banned:
            raise Fail(403, "locked", "Ranked opens at level 1.")

    def fake_start(humans, track, lobby, rules=None, ranked="", duos=()):
        r = Race(humans, track, lobby, rules, ranked, duos)
        r.state = "racing"
        r.dir = os.path.join(tmp, f"race{r.id}")
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        open(r.log_path, "w").close()
        r.joined = {}
        S.races[r.id] = r
        for a in humans:
            a.race = r
        started.append(r)
        return r

    def reset():
        with LOCK:
            S.queue.clear()
            S.parties.clear()
            S.social_invites.clear()
            S.invite_cooldowns.clear()
            S.invite_sent.clear()
            for a in S.accounts.values():
                a.party, a.ticket, a.race, a.ranked_mate, a.lobby = None, None, None, None, None
                a.busy, a.party_boot = ("", 0.0), False
        started.clear()
        for a in S.accounts.values():
            drain(a)

    def rows_ok():
        rows = [e[0] for e in S.queue]
        return len({a.id for a in rows}) == len(rows) and all(bool(a.ticket) == any(x is a for x in rows)
                                                              for a in S.accounts.values())

    def in_queue(a, key):
        return any(x is a and key in qkeys(x) for x, _ in S.queue)

    RR, RS = ("ranked", "", "race"), ("ranked", "", "showoff")
    BOTH = {"picks": [{"ranked": "race"}, {"ranked": "showoff"}]}
    accs = [mk(f"Mm{c}", i) for i, c in enumerate("ABCDEFGHIJ")]
    A, B, C, D, E, F, G, H, I, J = accs
    sys.stdout = out
    time.time, time.monotonic = (lambda: wall[0]), (lambda: mono[0])
    globals()["start_race"], globals()["ranked_check"] = fake_start, fake_check
    try:
        # 1. two ranked picks: Showoff pairs A with B; A leaves the Race queue in the same step (C, D stay)
        st, r = call(A, "POST", "/v1/queue", BOTH)
        rows = r.get("queue", {}).get("picks", [])
        check(f"two ranked picks: one search, a row each ({st}, {rows})", st == 200 and qkeys(A) == [RR, RS]
              and [x.get("ranked") for x in rows] == ["race", "showoff"] and r["queue"]["ranked"] == "race"
              and all(x["needed"] == RANKED_SIZE[x["ranked"]] for x in rows) and len(S.queue) == 1)
        call(C, "POST", "/v1/queue", {"ranked": "race"})        # old single-pick clients
        call(D, "POST", "/v1/queue", {"ranked": "race"})
        qstep()
        check("Race alone (3 riders, under a minute) and Showoff alone (A): nothing yet",
              not started and len(S.queue) == 3)
        drain(A)
        call(B, "POST", "/v1/queue", {"ranked": "showoff"})
        qstep()
        fa = founds(A)
        check(f"the Showoff pair forms: A and B; A out of the Race queue too ({[x.humans for x in started]})",
              len(started) == 1 and set(started[0].humans) == {A, B} and started[0].ranked == "showoff"
              and not A.ticket and not in_queue(A, RR) and in_queue(C, RR) and in_queue(D, RR) and rows_ok())
        check(f"A hears one Match found, naming Showoff ({fa})", len(fa) == 1 and fa[0].get("pick") == {"ranked":
                                                                                                    "showoff"})
        mono[0] += 61
        qstep()
        check("a minute on: the Race queue (C, D) can't start without A; A hears nothing more",
              len(started) == 1 and not founds(A) and len(S.queue) == 2)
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
        with LOCK:
            ranked_after(r1, "called_off")
        check(f"a call-off: each back in all its picks ({[(a.name, qkeys(a)) for a, _ in S.queue]})",
              qkeys(A) == [RR, RS] and qkeys(C) == [RR] and A.ticket and C.ticket and D.ticket
              and S.queue[-1][0] is B and rows_ok())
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
              and A.ticket == t2 and qkeys(A) == [RR, RS] and r["queue"]["elapsed_ms"] == 0 and len(S.queue) == 1)
        # 6. refusals
        reset()
        bad = [{"picks": [{"ranked": "race"}, {"mode": 0}]}, {"picks": []}, {"picks": [{"mode": 0}] * 9},
               {"picks": [{"ranked": "duo"}]}, {"picks": [{"mode": 7}]}, {"picks": [{"mode": -1}]},
               {"picks": "race"}]
        got = [call(A, "POST", "/v1/queue", b)[:2] for b in bad]
        check(f"refused: mixed, empty, nine, an unknown ladder, modes out of range, not a list ({got})",
              all(s == 400 and o["error"] == "bad_request" for s, o in got) and not A.ticket and not S.queue
              and "together" in got[0][1]["message"])
        # 7. Quick Match picks: a Showoff pair with an old client; A leaves its Race and Jam queues
        reset()
        QUEUE_RNG.seed(7)
        st, r = call(A, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 1, "format": "jam"},
                                                        {"mode": 2, "format": "showoff"}]})
        rows = r["queue"].get("picks", [])
        check(f"three casual picks: one entry, three rows ({rows})", st == 200 and len(rows) == 3
              and set(qkeys(A)) == {("race", "", ""), ("slopestyle", "jam", ""), ("bigair", "showoff", "")}
              and {(x["mode"], x["format"]) for x in rows} == {(0, ""), (1, "jam"), (2, "showoff")}
              and all("found" in x and "needed" in x for x in rows) and len(S.queue) == 1)
        call(C, "POST", "/v1/queue", {"mode": 0})
        st, r = call(B, "POST", "/v1/queue", {"mode": 2, "format": "showoff"})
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
        with LOCK:
            friends_make(A, E)
        call(A, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 3, "format": "jam"}]})
        pr = next(f["presence"] for f in call(E, "GET", "/v1/friends")[1]["social"]["friends"] if f["name"] == "MmA")
        check(f"presence: searching with both picks ({pr})", pr["state"] == "searching"
              and len(pr.get("picks", [])) == 2 and {(x["event"], x["format"]) for x in pr["picks"]}
              == {("race", ""), ("superpipe", "jam")})
        call(A, "POST", "/v1/queue", BOTH)
        pr = next(f["presence"] for f in call(E, "GET", "/v1/friends")[1]["social"]["friends"] if f["name"] == "MmA")
        check(f"presence: a ranked search shows no picks ({pr})", pr["state"] == "searching" and "picks" not in pr
              and pr["event"] == "")
        # 10. a party of 2: Showoff among ranked picks refused, Race a duo; casual picks with Showoff refused
        reset()
        with LOCK:
            friends_make(F, G)
        call(F, "POST", "/v1/party/invite", {"name": "MmG"})
        inv = call(G, "GET", "/v1/friends")[1]["social"]["invites"]
        call(G, "POST", f"/v1/invites/{inv[0]['id'] if inv else 'NOPE'}/accept")
        check("a party of 2", F.party is not None and F.party is G.party and F.party.size() == 2)
        s1 = call(F, "POST", "/v1/queue", BOTH)
        s2 = call(G, "POST", "/v1/queue", {"picks": [{"ranked": "race"}]})
        s3 = call(F, "POST", "/v1/queue", {"picks": [{"ranked": "race"}]})
        check(f"party ranked picks: Showoff 409 party, a member 409 party, Race a duo ({s1[0]}, {s2[0]}, {s3[0]})",
              s1[0] == 409 and s1[1]["error"] == "party" and "solo" in s1[1]["message"] and s2[0] == 409
              and s3[0] == 200 and F.ticket and F.ticket == G.ticket and F.ranked_mate is G and qkeys(G) == [RR]
              and s3[1]["queue"]["duo"] is True and rows_ok())
        s4 = call(F, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 1, "format": "showoff"}]})
        check(f"party casual picks with Showoff: 409 party ({s4[0]}); the duo's search stays", s4[0] == 409
              and s4[1]["error"] == "party" and F.ticket == G.ticket and F.ticket)
        s5 = call(F, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 2, "format": "jam"}]})
        check(f"party Race + Jam: one entry, both picks for both ({s5[0]})", s5[0] == 200 and F.ticket == G.ticket
              and set(qkeys(F)) == set(qkeys(G)) == {("race", "", ""), ("bigair", "jam", "")}
              and len(s5[1]["queue"]["picks"]) == 2 and rows_ok())
        # 11. the old switch rules: an old client's ranked search from Quick Match, and back
        reset()
        call(H, "POST", "/v1/queue", {"mode": 0})
        th = H.ticket
        call(H, "POST", "/v1/queue", {"mode": 1, "format": "jam"})
        k1 = list(qkeys(H))
        call(H, "POST", "/v1/queue", {"ranked": "race"})
        k2, t2 = list(qkeys(H)), H.ticket
        call(H, "POST", "/v1/queue", {"mode": 0})
        check(f"old clients: a second Quick Match keeps the first ({k1}); ranked replaces it ({k2}); and back",
              k1 == [("race", "", "")] and H.ticket and k2 == [RR] and t2 != th and qkeys(H) == [("race", "", "")]
              and rows_ok())
        # 12. the ranked queue behind --ranked-queue (off by default since the user's merge): the real check refuses
        reset()
        ARGS.ranked_queue = False
        try:
            real_check(H, "race")
            off = None
        except Fail as e:
            off = (e.status, e.word)
        s6 = call(H, "POST", "/v1/queue", {"picks": [{"mode": 0}, {"mode": 2, "format": "jam"}]})
        check(f"--ranked-queue off: a ranked search 503 no_ranked ({off}); Quick Match picks still search ({s6[0]})",
              off == (503, "no_ranked") and s6[0] == 200 and len(qkeys(H)) == 2)
        ARGS.ranked_queue = True
    finally:
        ARGS.ranked_queue = True
        sys.stdout = real
        time.time, time.monotonic = real_time, real_mono
        globals()["start_race"], globals()["ranked_check"] = real_start, real_check
        (ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.rate, ARGS.social, ARGS.lobby_max, ARGS.crash_dir,
         ARGS.ai_fill, ARGS.member_timeout, ARGS.exe, ARGS.runs, ARGS.vote, ARGS.showoff, ARGS.track, ARGS.preset,
         ARGS.test_force_event, ARGS.ranked_level, RECORDS, RM, sk) = saved
        SERVER_KEYS.clear()
        SERVER_KEYS.update(sk)
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("matchmaking self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"matchmaking self-test: {'OK' if not fails else 'FAILED'} ({checks[0]} checks: two ranked picks, one "
          "matching; both due in one tick; Cancel; a call-off back in all picks; picks changed and kept; refusals; "
          "Quick Match picks with an old client; a party of 2's Showoff refused and Race as a duo; presence's picks; "
          "old switch rules; the ranked queue off)")
    return 1 if fails else 0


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
    global S, RECORDS, RM, MATCH_FOUND_S
    import io
    import types
    S = State()
    saved = (ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.rate, ARGS.social, ARGS.lobby_max, ARGS.crash_dir,
             ARGS.ai_fill, ARGS.member_timeout, ARGS.exe, ARGS.runs, ARGS.vote, ARGS.showoff, ARGS.track, ARGS.preset,
             ARGS.test_force_event, ARGS.ranked_level, RECORDS, RM, dict(SERVER_KEYS))
    tmp = tempfile.mkdtemp(prefix="ssx3_party_test_")
    ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.social, ARGS.crash_dir = None, "", "", False, "on", ""
    ARGS.rate, ARGS.lobby_max, ARGS.ai_fill, ARGS.member_timeout, ARGS.vote = (1000.0, 1000.0), 6, 60.0, 30.0, 20.0
    ARGS.exe, ARGS.runs, ARGS.showoff, ARGS.track, ARGS.preset = "", os.path.join(tmp, "runs"), None, None, ""
    ARGS.test_force_event, ARGS.ranked_level = None, 0
    os.makedirs(ARGS.runs, exist_ok=True)
    SERVER_KEYS.clear()
    SERVER_KEYS.update({"ol1a": True, "jam": True, "jam_two": False, "ubers": False, "tracks": False, "dropin": False,
                        "dropin_heats": False, "min_humans": True, "builds": set()})
    RECORDS, RM = None, RankedMem()
    RM.gate = 1
    out, real, real_time, real_mono = io.StringIO(), sys.stdout, time.time, time.monotonic
    wall, mono = [float(FIXTURE_T0)], [9000.0]
    fails, replies = [], []
    real_start, real_check, real_timer = start_race, ranked_check, Race.vote_timer
    BASE = 987650001                            # distinctive account ids: the scan finds any that leaks
    started = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    def mk(name, i):
        a = Account(BASE + i, name, "email")
        a.name_set, a.created = True, wall[0]
        a.events = queue.Queue()
        S.accounts[a.id] = a
        return a

    def call(acc, method, path, body=None):
        try:
            with LOCK:
                obj = route(method, path, acc, dict(body or {}))
            st = 200
        except Fail as f:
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
        with LOCK:
            for i, a in enumerate(xs):
                for b in xs[i + 1:]:
                    if not is_friend(a.id, b.id):
                        friends_make(a, b)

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
        with LOCK:
            for lb in list(S.lobbies.values()):
                for m in list(lb.members):
                    lb.remove(m[0], party_move=True)
            S.queue.clear()
            S.parties.clear()
            S.social_invites.clear()
            S.invite_cooldowns.clear()
            S.invite_sent.clear()
            for a in S.accounts.values():
                a.party, a.ticket, a.race, a.ranked_mate = None, None, None, None
                a.busy, a.party_boot = ("", 0.0), False
                if a.events is None and not a.banned:
                    a.events = queue.Queue()
        for a in S.accounts.values():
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
        with LOCK:
            social_sweep()

    def qstep():
        with LOCK:
            queue_step()

    def psweep():
        with LOCK:
            presence_sweep(mono[0])
            social_sweep()

    def fake_start(humans, track, lobby, rules=None, ranked="", duos=()):
        r = Race(humans, track, lobby, rules, ranked, duos)
        r.state = "racing"
        r.dir = os.path.join(tmp, f"race{r.id}")
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        open(r.log_path, "w").close()
        r.joined = {}
        S.races[r.id] = r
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
        r.proc = types.SimpleNamespace(poll=lambda: CALLED_OFF_EXIT) if called else None
        r.no_shows = set(no_shows)
        with LOCK:
            r.finish()

    def loc(a):
        return (id(a.race) if in_race(a) else None, a.ticket, a.lobby.code if a.lobby is not None else None)

    def invariant():
        """The checker (SOCIAL.md 9's S2 row, the review's S13): each member where its leader is (4.1: logically
        always; the written exceptions keep the hub's own records alike), no account in two parties or two queue
        rows, no entry holding a non-member or only part of a party, no blocked pair within a party, a duo entry only
        from a party of 2, a party of one only with an invite pending, lobbies and their members agreeing."""
        bad, seen = [], {}
        for pid, pt in S.parties.items():
            accs_ = pt.accs()
            if pt.id != pid or not 1 <= len(accs_) <= PARTY_MAX or len({a.id for a in accs_}) != len(accs_):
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
                    if (x.id, y.id) in S.blocks:
                        bad.append(f"party {pid}: a blocked pair ({x.name}, {y.name})")
            if len(accs_) == 1 and not any(inv["party"] is pt for inv in S.social_invites.values()):
                bad.append(f"party {pid}: one member and no invite held (the sweep drops a stale one each second)")
        for a in S.accounts.values():
            if a.party is not None and seen.get(a.id) != a.party.id:
                bad.append(f"{a.name}: a party the hub doesn't hold")
        rows = [e[0] for e in S.queue]
        if len({a.id for a in rows}) != len(rows):
            bad.append("an account in two queue rows")
        for a in S.accounts.values():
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
                if grp[0].queue_key[2] and (len(grp) != 2 or qladders(grp[0]) != ["race"]):
                    bad.append(f"entry {t}: a ranked group of {len(grp)} on {qladders(grp[0])}")
        for pt in S.parties.values():
            if pt.size() >= 2 and any(a.ticket for a in pt.accs()) and len({a.ticket for a in pt.accs()}) != 1:
                bad.append(f"party {pt.id}: only part of it searching")
        for lb in S.lobbies.values():
            if not lb.members:
                bad.append(f"lobby {lb.code}: empty")
            for m in lb.members:
                if m[0].lobby is not lb:
                    bad.append(f"lobby {lb.code}: {m[0].name}.lobby is another")
        for a in S.accounts.values():
            if a.lobby is not None and (S.lobbies.get(a.lobby.code) is not a.lobby or a.lobby.find(a) is None):
                bad.append(f"{a.name}: a lobby that doesn't hold it")
        return bad

    accs = [mk(f"Pty{c}", i) for i, c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ")]
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, Ss, T, U, V, W, X, Y, Z = accs
    sys.stdout = out
    time.time, time.monotonic = (lambda: wall[0]), (lambda: mono[0])
    globals()["start_race"] = fake_start
    Race.vote_timer = lambda self: None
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
              == (410, {"error": "gone", "message": INVITE_GONE}))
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
              and D.party is None and p1.id not in S.parties and not invites(E))
        st, r = invite(D, E)
        check("after a decline: answered as delivered, kept from its friend (10 minutes)",
              st == 200 and r.get("result") == "invited" and not invites(E)
              and next(f for f in r["social"]["friends"] if f["name"] == "PtyE")["invited"])
        mono[0] += 61
        sweep()
        check("an undelivered invite expires too (the party of one with it)", D.party is None and not
              any(i["from"] == D.id for i in S.social_invites.values()))
        mono[0] += INVITE_COOLDOWN_S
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
              call(L, "POST", f"/v1/invites/{inv5['id']}/accept") == (410, {"error": "gone", "message": INVITE_GONE}))
        for x in many:
            with LOCK:
                party_leave(x, f"{x.name} left the party")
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
        check("invite only: Not open to join", pres(Ss, "PtyP")["why"] == SOCIAL_NOT_OPEN
              and pres(Ss, "PtyQ")["why"] == SOCIAL_NOT_OPEN)
        check("invite only: You can't join that party.", call(Ss, "POST", "/v1/friends/PtyQ/join")
              == (409, {"error": "not_allowed", "message": PARTY_CANT_JOIN}))
        call(P, "PUT", "/v1/me/social", {"party_open": True})
        drain(R)
        st, r = call(P, "POST", "/v1/party/kick", {"name": "PtyR"})
        check(f"remove: out of the party, told ({st})", st == 200 and names_of(P.party) == ["PtyP", "PtyQ"]
              and R.party is None and kinds(R, "party.updated")[-1] == {"party": None,
                                                                         "reason": "PtyP removed you from the party"})
        rj = call(R, "POST", "/v1/friends/PtyP/join")
        check(f"the removed list: Join refused, the same words ({rj})", rj == (409, {"error": "not_allowed",
                                                                                     "message": PARTY_CANT_JOIN})
              and pres(R, "PtyP")["why"] == SOCIAL_NOT_OPEN)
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
              and all(a.lobby is S.lobbies[code] for a in (P, Q, R)))
        pp = pres(Ss, "PtyP")
        rs = call(Ss, "POST", "/v1/friends/PtyP/join")
        check(f"the review's S2: a party in a stranger's Code-only lobby refuses the leader's friend ({pp}, {rs})",
              pp["joinable"] is False and pp["why"] == SOCIAL_NOT_OPEN and rs[0] == 409
              and rs[1]["message"] == SOCIAL_CANT_JOIN and Ss.party is None and Ss.lobby is None)
        call(stranger, "POST", f"/v1/lobbies/{S.lobbies[code].id}/settings", {"visibility": 1})
        friend(stranger, Ss)
        st, r = call(Ss, "POST", "/v1/friends/PtyP/join")
        check(f"... open to friends with its host Ss's friend: Ss joins the party and the lobby ({st})", st == 200
              and Ss.party is P.party and Ss.lobby is S.lobbies[code])
        # 4.5: the leader leaves: the party leaves with them (lobby.left); a member leaves: the lobby and the party
        for a in (P, Q, R, Ss):
            drain(a)
        st, r = call(P, "POST", f"/v1/lobbies/{S.lobbies[code].id}/leave")
        lq = kinds(Q, "lobby.left")
        check(f"4.5: the leader leaves the lobby: the party leaves with them ({lq})", st == 200
              and all(a.lobby is None for a in (P, Q, R, Ss)) and names_of(P.party) == ["PtyP", "PtyQ", "PtyR", "PtyS"]
              and lq == [{"reason": "Your party left the lobby with PtyP"}] and stranger.lobby is not None)
        call(P, "POST", f"/v1/lobbies/{code}/join")
        call(Q, "POST", f"/v1/lobbies/{S.lobbies[code].id}/leave")
        check("4.5: a member leaves the lobby: the lobby and the party; the party stays",
              Q.lobby is None and Q.party is None and names_of(P.party) == ["PtyP", "PtyR", "PtyS"]
              and P.lobby is S.lobbies[code])
        call(stranger, "POST", f"/v1/lobbies/{S.lobbies[code].id}/kick", {"member": R.id})
        check("4.5: the host removes a member: the lobby and the party", R.lobby is None and R.party is None
              and names_of(P.party) == ["PtyP", "PtyS"])
        drain(Ss)
        call(stranger, "POST", f"/v1/lobbies/{S.lobbies[code].id}/kick", {"member": P.id})
        check("4.5: the host removes the leader: lobby and party; the rest stay, the next one leads",
              P.lobby is None and P.party is None and Ss.lobby is S.lobbies[code] and Ss.party is None)
        # time-out in a lobby: only them, as a removal (lobby.left); the party stays in the lobby
        friend(T, U, V)
        party_of_(T, U, V)
        st, lbt = call(T, "POST", "/v1/lobbies", {})
        tl = S.lobbies[lbt["lobby"]["code"]]
        check("4.5: the leader's create: the party in it, the leader hosts", tl.host is T
              and [m[0] for m in tl.members] == [T, U, V])
        check("4.5: a member's create and join refused", call(U, "POST", "/v1/lobbies", {})
              == (409, {"error": "party", "message": PARTY_WORDS["lobby"]})
              and call(U, "POST", f"/v1/lobbies/{code}/join")[1].get("message") == PARTY_WORDS["join"])
        V.events = None
        mono[0] += 31
        psweep()
        check("a member's time-out in a lobby: out of the party and the lobby; the party stays",
              V.party is None and V.lobby is None and names_of(T.party) == ["PtyT", "PtyU"] and U.lobby is tl)
        V.events = queue.Queue()
        # a leader's POST /v1/queue from a lobby: refused, nobody moved (the review's S1 scenario)
        rq = call(T, "POST", "/v1/queue", {"mode": 0})
        check(f"the review's S1: the leader's search from a lobby refused, nobody moved ({rq})",
              rq == (409, {"error": "party", "message": PARTY_WORDS["in_lobby"]}) and T.lobby is tl and U.lobby is tl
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
              == (409, {"error": "party", "message": PARTY_WORDS["showoff"]}))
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
        S.queue.clear()
        started.clear()
        for a in accs:
            a.ticket, a.race = None, None
        st, r = call(C, "POST", "/v1/queue", {"mode": 0})
        check("a member's search: 409 party", (st, r.get("message")) == (409, PARTY_WORDS["search"]))
        st, r = call(A, "POST", "/v1/queue", {"mode": 0})
        check(f"the leader's search: one entry, the party's members share its ticket ({st})", st == 200
              and A.ticket and A.ticket == C.ticket == G.ticket and r["queue"]["found"] == 3)
        drain(C)
        st, r = call(C, "DELETE", "/v1/queue")
        qa = [d["queue"] for k, d in drain(A) if k == "queue.status"]
        check(f"a member's cancel ends the party's search ({qa[-1:]})", not A.ticket and not C.ticket and not G.ticket
              and qa and qa[-1]["state"] == "idle" and qa[-1]["message"] == "PtyC cancelled the search"
              and not S.queue)
        call(G, "POST", "/v1/party/leave")
        solos = [mk(f"Solo{i}", 400 + i) for i in range(8)]
        call(A, "POST", "/v1/queue", {"mode": 0})          # a party of 2 (A, C) ...
        for x in solos[:4]:
            call(x, "POST", "/v1/queue", {"mode": 0})      # ... + four solos
        qstep()
        check("a party of 2 + four solos: one race of 6", len(started) == 1 and set(started[0].humans)
              == {A, C, *solos[:4]} and A.race is C.race and not S.queue)
        for x in [A, C, *solos]:
            x.race = None
        started.clear()
        # parties of 4 and 3 never share; the 4 starts with AI at 60 s
        friend(D, E, F, H, I, J, K)
        p4 = party_of_(D, E, F, H)
        p3 = party_of_(I, J, K)
        call(D, "POST", "/v1/queue", {"mode": 0})
        mono[0] += 30
        call(I, "POST", "/v1/queue", {"mode": 0})
        qstep()
        check("parties of 4 and 3: no race before the AI fill", not started)
        mono[0] += 31
        qstep()
        check(f"... at 60 s the 4 starts with AI, the 3 never shares ({[len(x.humans) for x in started]})",
              len(started) == 1 and set(started[0].humans) == set(p4.accs()) and started[0].ai == 2
              and all(a.ticket for a in p3.accs()))
        qstep()
        check("... the 3 waits for its own 60 s", len(started) == 1)
        call(I, "DELETE", "/v1/queue")
        for x in [*p4.accs(), *p3.accs()]:
            x.race = None
        started.clear()
        # the anchor always picked: four solos then a party of 5 behind: at 60 s the four go (2 AI); the 5 waits
        for x in solos[:4]:
            call(x, "POST", "/v1/queue", {"mode": 0})
        mono[0] += 1
        p5 = party_of_(D, E, F, H, I)
        call(D, "POST", "/v1/queue", {"mode": 0})
        mono[0] += 60
        qstep()
        check(f"the anchor always picked: the 4 solos start, the party of 5 never split ({len(started)})",
              len(started) == 1 and set(started[0].humans) == set(solos[:4]) and all(a.ticket for a in p5.accs()))
        call(solos[4], "POST", "/v1/queue", {"mode": 0})
        qstep()
        check("a solo behind the party of 5: 6 at once", len(started) == 2 and set(started[1].humans) ==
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
        ARGS.builds = "0.9.0-alpha+0123abcd"
        for x in p5.accs():
            x.build = "0.9.0-alpha+0123abcd"
        E.build = "0.8.3-alpha+12345678"
        BUILD.set("0.9.0-alpha+0123abcd")      # (the leader's own call: its header's build)
        rb = call(D, "POST", "/v1/queue", {"mode": 0})
        BUILD.set("")
        check(f"a member's old build: the leader's search refused, naming them ({rb})",
              rb == (409, {"error": "party", "message": "PtyE needs the update."}) and not D.ticket)
        ARGS.builds = ""
        ARGS.data = "0123456789abcdef"
        for x in p5.accs():
            x.data = "0123456789abcdef"
        F.data = "fedcba9876543210"
        DATA.set("0123456789abcdef")
        rd = call(D, "POST", "/v1/queue", {"mode": 0})
        DATA.set("")
        check(f"a member's game data: refused, naming them ({rd})", rd == (409, {
            "error": "party", "message": "PtyF's game data differs from the service's."}) and not D.ticket)
        ARGS.data = ""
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
                with LOCK:
                    drop_stale(victim, "a new game session", boot=True)
            elif how == "invite":
                friend(victim, Z)
                invite(Z, victim)
                accept(victim)
            elif how == "ban":
                with LOCK:
                    account_ban(victim, "a test")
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
        with LOCK:
            account_unban([a for a in S.accounts.values() if a.banned][0])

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
        mono[0] += BUSY_S + 1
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
        with LOCK:
            drop_stale(Ss, "a new game session", boot=True)     # Ss restarts mid-race: kept for Rejoin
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
              == (409, {"error": "party", "message": PARTY_WORDS["vote"]}))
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
              and rq[-1]["reason"] == rr[-1]["reason"] == "Your party went on to the next race without you")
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
        with LOCK:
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
        with LOCK:
            race.close_vote()

        # 8. ranked duos (RANKED.md 13.2's entry; real records for R2's checks)
        RECORDS = Records(os.path.join(tmp, "results.db"), "alpha")
        ranked_startup()
        RM.gate = 1
        reset()
        party_of_(A, B)
        st, r = call(A, "POST", "/v1/queue", {"ranked": "race"})
        check(f"a duo: the leader of 2's ranked Race search makes one entry ({st}, {r.get('message')})", st == 200
              and A.ticket == B.ticket and A.ranked_mate is B and B.ranked_mate is A and r["queue"]["duo"]
              and len(S.queue) == 2)
        check("a duo's member: 409 party", call(B, "POST", "/v1/queue", {"ranked": "race"})
              == (409, {"error": "party", "message": PARTY_WORDS["search"]}))
        call(A, "DELETE", "/v1/queue")
        check("ranked Showoff from a party: 409 party", call(A, "POST", "/v1/queue", {"ranked": "showoff"})
              == (409, {"error": "party", "message": PARTY_WORDS["solo"]}))
        party_of_(A, C)
        check("ranked from a party of 3: 409 party", call(A, "POST", "/v1/queue", {"ranked": "race"})
              == (409, {"error": "party", "message": PARTY_WORDS["duos"]}))
        with LOCK:
            idle3 = ranked_queue_ctx("race")[2]
        call(C, "POST", "/v1/party/leave")
        with LOCK:
            idle2 = ranked_queue_ctx("race")[2]
        check(f"R2's early start: a party of 3's members aren't eligible ({idle3}, {idle2})", idle2 == idle3 + 3)
        words = []
        RM.rp[(A.id, "race")], RM.rp[(B.id, "race")] = 900, 1250
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        RM.rp[(B.id, "race")] = 1100
        RM.cooldown[B.id] = (time.time() + 900, "left")
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        RM.cooldown.pop(B.id)
        RM.levels[B.id] = 0
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        RM.levels.pop(B.id)
        B.build = "0.8.3-alpha+12345678"
        words.append(call(A, "POST", "/v1/queue", {"ranked": "race"}))
        B.build = ""
        check(f"the duo's refusals in words, the partner named, nothing of theirs ({words})",
              [(w[0], w[1]["error"], w[1]["message"]) for w in words] == [
                  (409, "too_far", "You're more than 300 rank points apart: a duo's limit."),
                  (409, "partner_cooldown", "PtyB can't search ranked right now."),
                  (409, "partner_locked", "PtyB hasn't opened ranked yet."),
                  (409, "partner_build", "PtyB needs the update.")] and not S.queue)
        r_busy = party_duo_words(Fail(409, "partner_busy", "Your duo partner is searching, racing or in a lobby."),
                                 B).message     # (a member is where its leader is: R2's busy word, for completeness)
        check(f"partner_busy in words ({r_busy})", r_busy == "PtyB is busy.")
        # a duo + 1 never starts ("a duo needs 4"); a fourth searcher starts it
        call(A, "POST", "/v1/queue", {"ranked": "race"})
        call(solos[2], "POST", "/v1/queue", {"ranked": "race"})
        mono[0] += 200
        qstep()
        with LOCK:
            qj = queue_json(A)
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
        RM.cooldown.clear()
        party_of_(A, B)
        S.queue.clear()
        for a in solos:
            a.ticket, a.race = None, None
        call(A, "POST", "/v1/queue", {"ranked": "race"})
        for x in solos[4:6]:
            RM.cooldown.pop(x.id, None)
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
        RECORDS.db.close()
        RECORDS = None
        S.queue.clear()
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
        ARGS.social = "off"
        check("--social off: 503 social_off", call(A, "GET", "/v1/party")[1].get("error") == "social_off"
              and call(A, "POST", "/v1/party/invite", {"name": "PtyB"})[0] == 503)
        ARGS.social = "on"
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        time.time, time.monotonic = real_time, real_mono

    # 11. the randomized sequence test (the review's S13): the hub's functions driven with a fake clock through random
    # steps, seeded and repeatable, the invariant checker after every step
    def sequence(seed, steps):
        global S, RECORDS, RM
        S, RECORDS, RM = State(), None, RankedMem()
        RM.gate = 1
        rng = random.Random(seed)

        def fake_check(acc, ladder):            # (no records here: ranked's own checks are R2's suite's)
            if ladder not in LADDERS:
                raise Fail(400, "bad_request", "ranked: race or showoff.")
            if acc.banned:
                raise Fail(403, "locked", "Ranked opens at level 1.")
        globals()["ranked_check"] = fake_check
        w, m = [float(FIXTURE_T0)], [20000.0]
        time.time, time.monotonic = (lambda: w[0]), (lambda: m[0])
        pool = [mk(f"Seq{i:02d}", 600 + i) for i in range(14)]
        fresh = [700]
        for i, a in enumerate(pool):
            for b in pool[i + 1:]:
                if rng.random() < 0.7:
                    with LOCK:
                        friends_make(a, b)
        trail, bad = [], []
        tracks = [{}, {"settings": {"track": {"pack": -1, "location": 8, "engine": "", "title": "Big Air",
                                              "mode": 2}, "rules": {"format": rng.choice(["showoff", "jam"])}}}]

        def live():
            return [a for a in S.accounts.values() if not a.banned and a.name_set]

        def pick(xs):
            xs = list(xs)
            return xs[rng.randrange(len(xs))] if xs else None

        def friends_of(a):
            return [S.accounts[i] for i in sorted(S.friends.get(a.id, {})) if i in S.accounts]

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
                b = pick(x for x in S.accounts.values() if x.banned)
                with LOCK:
                    account_unban(b)
                b.events = queue.Queue()
                a = b
            res = None
            leaders = [p.leader for p in sorted(S.parties.values(), key=lambda p: p.id) if p.size() >= 2
                       and not p.leader.banned]
            if op in ("kick", "promote", "qm", "ranked", "create", "ljoin") and leaders and rng.random() < 0.7:
                a = pick(leaders)               # (the leader's own moves, more often than a solo rider's)
            elif op == "invite" and S.parties and rng.random() < 0.6:
                a = pick(x for p in sorted(S.parties.values(), key=lambda p: p.id) for x in p.accs()
                         if not x.banned) or a
            try:
                if op == "invite":
                    f = pick(friends_of(a))
                    res = call(a, "POST", "/v1/party/invite", {"name": f.name})[0] if f else None
                elif op == "linvite" and a.lobby is not None:
                    f = pick(friends_of(a))
                    res = call(a, "POST", f"/v1/lobbies/{a.lobby.id}/invite", {"name": f.name})[0] if f else None
                elif op in ("accept", "decline"):
                    invs = sorted((i for i in S.social_invites.values() if i["delivered"]),
                                  key=lambda i: (i["at"], i["from"], i["to"]))
                    inv = pick(invs)
                    if inv is not None and inv["to"] in S.accounts:
                        res = call(S.accounts[inv["to"]], "POST", f"/v1/invites/{inv['id']}/{op}")[0]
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
                    lb = pick(sorted(S.lobbies.values(), key=lambda x: x.id))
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
                    with LOCK:
                        presence_sweep(m[0])
                        social_sweep()
                        queue_step()
                elif op == "finish":
                    r = pick(x for x in sorted(S.races.values(), key=lambda x: x.id) if x.state == "racing")
                    if r is not None:
                        hs = list(range(len(r.humans)))
                        if r.ranked and rng.random() < 0.5:
                            finish(r, called=True, no_shows=tuple(s for s in hs if rng.random() < 0.3))
                        else:
                            finish(r, auto=tuple(s for s in hs if rng.random() < 0.2))
                elif op == "vote":
                    r = pick(x for x in sorted(S.races.values(), key=lambda x: x.id) if x.vote_open)
                    if r is not None:
                        v = pick(x for x in r.humans if x.race is r and not x.banned)
                        if v is not None:
                            res = call(v, "POST", f"/v1/races/{r.id}/vote", {"again": rng.random() < 0.8})[0]
                elif op == "close":
                    r = pick(x for x in sorted(S.races.values(), key=lambda x: x.id) if x.vote_open)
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
                    with LOCK:
                        presence_sweep(m[0])
                        social_sweep()
                elif op == "boot":
                    with LOCK:
                        drop_stale(a, "a new game session", boot=True)
                elif op == "ban":
                    if rng.random() < 0.2:
                        with LOCK:
                            account_ban(a, "a test")
                        a.events = None
                    else:
                        b = pick(x for x in S.accounts.values() if x.banned)
                        if b is not None:
                            with LOCK:
                                account_unban(b)
                            b.events = queue.Queue()
                elif op == "delete" and rng.random() < 0.2:
                    with LOCK:
                        account_delete(a)
                    n = mk(f"Seq{fresh[0]}", fresh[0])
                    fresh[0] += 1
                    for b in rng.sample(live(), min(5, len(live()))):
                        if b is not n:
                            with LOCK:
                                friends_make(n, b)
                elif op == "friend":
                    f = pick(x for x in live() if x is not a and not blocked_either(a.id, x.id))
                    if f is not None:
                        with LOCK:
                            if is_friend(a.id, f.id) and rng.random() < 0.3:
                                friends_end(a.id, f.id)
                            else:
                                friends_make(a, f)
                elif op == "open":
                    res = call(a, "PUT", "/v1/me/social", {"party_open": rng.random() < 0.7})[0]
            except Exception as e:
                import traceback
                bad.append(f"seed {seed} step {step} {op}: {type(e).__name__}: {e} "
                           f"({traceback.format_exc().strip().splitlines()[-3].strip()})")
                break
            for x in S.accounts.values():
                if x.events is not None:
                    while not x.events.empty():
                        x.events.get()
            trail.append((op, res))
            biggest = max([biggest] + [p.size() for p in S.parties.values()])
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
        globals()["start_race"], globals()["ranked_check"] = real_start, real_check
        Race.vote_timer = real_timer
        sys.stdout = real_out
        sys.stdout = real
        (ARGS.state, ARGS.builds, ARGS.data, ARGS.alpha, ARGS.rate, ARGS.social, ARGS.lobby_max, ARGS.crash_dir,
         ARGS.ai_fill, ARGS.member_timeout, ARGS.exe, ARGS.runs, ARGS.vote, ARGS.showoff, ARGS.track, ARGS.preset,
         ARGS.test_force_event, ARGS.ranked_level, RECORDS, RM, keys) = saved
        SERVER_KEYS.clear()
        SERVER_KEYS.update(keys)
        shutil.rmtree(tmp, ignore_errors=True)

    # 13. on loopback (the real clocks): hub_bots.py --social --lead-party against this hub, a stand-in race server
    # deciding the places (R2's FAKE_RANKED_SERVER)
    saved2 = (ARGS.exe, ARGS.runs, ARGS.ranked_level, ARGS.ai_fill, ARGS.vote, ARGS.social, ARGS.state, ARGS.alpha,
              ARGS.builds, ARGS.data, ARGS.rate, MATCH_FOUND_S, Race.launch, RECORDS, RM, dict(SERVER_KEYS))
    tmp2 = tempfile.mkdtemp(prefix="ssx3_party_loop_")
    fake = os.path.join(tmp2, "fake_server.py")
    with open(fake, "w") as f:
        f.write(FAKE_RANKED_SERVER)
    exe = os.path.join(tmp2, "ssx3_server")
    with open(exe, "wb") as f:
        f.write(b"stand-in exe: " + MIN_HUMANS_MARK + b"\n")

    def launch(self):
        open(self.env["SSX3_CTL"], "w").close()
        with open(self.log_path, "wb") as err:
            self.proc = subprocess.Popen([sys.executable, "-I", fake], env=self.env, stdout=subprocess.DEVNULL,
                                         stderr=err, stdin=subprocess.DEVNULL)

    def loopback(tag, lead, n, matches, ai_fill, ranked=False):
        """N bots (TAG_A ...), the first LEAD a party, MATCHES races each. @return (the bots' log, the races)"""
        global S, RECORDS, RM
        S, RM = State(), RankedMem()
        RECORDS = Records(os.path.join(tmp2, f"{tag}.db"), "alpha") if ranked else None
        ranked_startup()
        ARGS.ai_fill = ai_fill
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        stop = threading.Event()

        def ticker():                           # (the hub's queue and social ticks)
            while not stop.is_set():
                time.sleep(0.2)
                with LOCK:
                    queue_step()
                    social_sweep()
        threading.Thread(target=ticker, daemon=True).start()
        bots = os.path.join(os.path.dirname(os.path.abspath(__file__)), "hub_bots.py")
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
            with LOCK:
                if all(r.state == "done" for r in S.races.values()):
                    break
            time.sleep(0.25)
        with LOCK:
            races = [([a.name for a in r.humans], r.ranked, [tuple(S.accounts[i].name for i in d) for d in r.duos],
                      r.min_humans) for r in sorted(S.races.values(), key=lambda r: r.id)]
        httpd.shutdown()
        httpd.server_close()
        if RECORDS is not None:
            RECORDS.db.close()
        return open(logf).read(), races
    lfails = []
    try:
        sys.stdout = out
        SERVER_KEYS.clear()
        ARGS.exe, ARGS.runs, ARGS.ranked_level, ARGS.vote, ARGS.social = exe, os.path.join(tmp2, "runs"), 1, 3.0, "on"
        ARGS.state, ARGS.alpha, ARGS.builds, ARGS.data, ARGS.rate = None, False, "", "", (1000.0, 1000.0)
        os.makedirs(ARGS.runs, exist_ok=True)
        MATCH_FOUND_S = 0.1
        Race.launch = launch
        b3, r3 = loopback("Pa", 3, 6, 2, 60.0)
        party3 = {"Pa_A", "Pa_B", "Pa_C"}
        if not ("the party rode 2 race(s)" in b3 and len(r3) == 2 and len(r3[0][0]) == 6 and 4 <= len(r3[1][0])
                and not r3[0][1] and not r3[1][1] and party3 <= set(r3[0][0]) and party3 <= set(r3[1][0])
                and "voted Race Again (200, for the party), after its 2 member(s)" in b3
                and b3.count("a member's own vote: 409 party") == 2
                and "party: the party searches Quick Match as one entry" in b3):
            lfails.append(f"loopback: a party of 3 + 3 solos through Quick Match, Race Again with the party ({r3})")
        b2, r2 = loopback("Pb", 2, 6, 1, 60.0)
        if not ("the party rode 1 race(s)" in b2 and len(r2) == 1 and len(r2[0][0]) == 6
                and {"Pb_A", "Pb_B"} <= set(r2[0][0])):
            lfails.append(f"loopback: a party of 2 + 4 solos through Quick Match ({r2})")
        bd, rd = loopback("Rk", 2, 4, 1, 0.5, ranked=True)
        if not ("every bot rode 1 rated match(es)" in bd and len(rd) == 1 and rd[0][1] == "race"
                and len(rd[0][0]) == 4 and rd[0][2] == [("Rk_A", "Rk_B")] and rd[0][3] == RANKED_DUO_MIN
                and "a duo)" in bd):
            lfails.append(f"loopback: a ranked duo + a 3rd (never starts) + a 4th (starts it) ({rd})")
        if lfails:
            print((b3 + b2 + bd)[-4000:], file=real)
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        lfails.append(f"loopback: {type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        (ARGS.exe, ARGS.runs, ARGS.ranked_level, ARGS.ai_fill, ARGS.vote, ARGS.social, ARGS.state, ARGS.alpha,
         ARGS.builds, ARGS.data, ARGS.rate, MATCH_FOUND_S, Race.launch, RECORDS, RM, keys2) = saved2
        SERVER_KEYS.clear()
        SERVER_KEYS.update(keys2)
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


# ---- quick match -----------------------------------------------------------------------------------------------------

def qkeys(a):
    """Round MM (HUB.md 57): the queue keys A's search waits in (Account.queue_keys; a stand-in's queue_key)."""
    return getattr(a, "queue_keys", None) or [a.queue_key]


def qladders(a):
    """Round MM: the ranked ladders A's search waits on ([]: a Quick Match search)."""
    return [k[2] for k in qkeys(a) if k[2]]


def pick_json(key):
    """Round MM: a queue key as queue.status and presence name it: {"ranked": LADDER}, or {"mode": N (the client's
    PcHubEventKind), "event", "format"} (Quick Match's)."""
    if key[2]:
        return {"ranked": key[2]}
    return {"mode": QUEUE_EVENTS.index(key[0]) if key[0] in QUEUE_EVENTS else 0, "event": key[0], "format": key[1]}


def queue_json(acc):
    """queue.status for ACC. Round MM (HUB.md 57): `picks`, one row per queue its search waits in (pick_json with its
    own found, needed and countdowns); the old fields are the first pick's (an old client's one search)."""
    if not acc.ticket:
        return {"state": "idle", "ticket": 0, "found": 0, "needed": 6, "members": []}
    keys = qkeys(acc)
    outs = [ranked_queue_json(acc, k[2]) if k[2] else qm_queue_json(acc, k) for k in keys]
    rows = []
    for k, o in zip(keys, outs):
        row = dict(pick_json(k), found=o["found"], needed=o["needed"], ai_fill_in_ms=o.get("ai_fill_in_ms", -1))
        if k[2]:
            row.update(window=o["window"], early_start_in_ms=o["early_start_in_ms"],
                       unranked_offer=o["unranked_offer"])
        rows.append(row)
    return dict(outs[0], picks=rows)


def qm_queue_json(acc, key):
    """Quick Match's queue.status for ACC on KEY (round MM: one of its picks): the group its entry would start in."""
    same = [e for e in S.queue if not e[0].queue_key[2]] if ARGS.showoff is not None else \
        [e for e in S.queue if key in qkeys(e[0])]
    showoff = ARGS.showoff is not None or key[1] == "showoff"     # round OL1b: per event and format
    need = 2 if showoff else 6
    # round S2 (SOCIAL.md 4.4): the group this searcher's entry would start in (first fit, its anchor's AI fill)
    groups = qm_groups(qm_units(same), need)
    mine = next((g for g in groups if any(e[0] is acc for u in g for e in u)), groups[0] if groups else [])
    entries = [e for u in mine for e in u]
    now = time.monotonic()                      # (round PT: the queue's times are monotonic)
    oldest = mine[0][0][1] if mine else now
    left = max(0, int((oldest + ARGS.ai_fill - now) * 1000)) if key[0] == "race" else -1
    joined = next((j for a, j in S.queue if a is acc), now)
    return {"state": "searching", "ticket": acc.ticket, "found": len(entries), "needed": need,
            "elapsed_ms": int((now - joined) * 1000), "ai_fill_in_ms": -1 if showoff else left,
            "waiting_server": S.waiting, "members": [member_json(a, i + 1) for i, (a, _) in enumerate(entries)]}


def queue_track(key):
    """Round OL1b: Quick Match's course for KEY (event, format): a race's POOL[0] (--track's), a trick event's first
    location; the title the event's and format's ("Big Air - Jam")."""
    event, fmt = key[:2]
    if event == "race":
        return POOL[ARGS.track if ARGS.track is not None else 0]
    loc = EVENT_LOCATIONS[event][0]
    return {"pack": -1, "location": loc, "engine": "", "title": f"{EVENT_NAMES[event]} - {fmt.capitalize()}",
            "mode": EVENT_CODES[event][0], "format": fmt}


def qm_units(rows):
    """Round S2 (SOCIAL.md 4.4): Quick Match's entries, the queue's rows grouped by ticket (a solo searcher, or a party:
    its riders share one ticket), in the order they started searching. @return [[(account, joined), ...], ...]"""
    units, at = [], {}
    for e in rows:
        t = e[0].ticket
        if t is not None and t in at:
            at[t].append(e)
        else:
            units.append([e])
            at[t] = units[-1]
    return units


def qm_groups(units, need):
    """Round S2 (4.4): first fit: the oldest entry (the anchor) and each later one that fits the seats left, never
    split; then the same over what is left. @return [[entry, ...], ...] (the first is the next match's)"""
    groups, rest = [], list(units)
    while rest:
        g, seats = [rest[0]], need - len(rest[0])
        for u in rest[1:]:
            if len(u) <= seats:
                g.append(u)
                seats -= len(u)
        rest = [u for u in rest if not any(u is x for x in g)]
        groups.append(g)
    return groups


def queue_tick():
    """Every second: queue_step."""
    while True:
        time.sleep(1)
        with LOCK:
            queue_step()


def queue_step():
    """Per Quick Match kind (round OL1b: the event and format), a full match, or the AI fill's time-out, makes a
    match; else everyone's queue.status. A race fills six (AI after --ai-fill), a Showoff pairs two, a Jam takes 2-6
    humans (no AI: it starts after --ai-fill with two or more). Round R2: the ranked ladders first (ranked_step).
    Under LOCK."""
    keys = []
    for a, _ in S.queue:
        for k in qkeys(a):                  # round MM: every pick of every search (the anchor's order first)
            if k not in keys:
                keys.append(k)
    S.waiting = bool(keys) and at_cap()   # round AH: no race server free: everyone waits ("Waiting for a
    if not S.waiting:                     # server"), in queue order
        ranked_step()                     # round R2: the ranked queue (RANKED.md 4)
    for key in [k for k in keys if not k[2]] if not S.waiting else []:
        if ARGS.showoff is not None:
            key = ("showoff", "showoff", "")     # round OM1a's test switch: every match a Showoff
            entries = [e for e in S.queue if not e[0].queue_key[2]]
        else:
            entries = [(a, j) for a, j in S.queue if key in qkeys(a)]
        if not entries:
            continue
        event, fmt = key[:2]
        need = 2 if fmt == "showoff" else 6
        # round S2 (SOCIAL.md 4.4): entries (a solo searcher, or a party: one ticket), first fit from the oldest (the
        # anchor, always picked), never split; blocks play no part (Q-S2)
        rows = [e for u in qm_groups(qm_units(entries), need)[0] for e in u]
        waited = time.monotonic() - rows[0][1] >= ARGS.ai_fill
        # round SJ: Quick Match's fewest (LINEUPS: a Jam waits for a second rider; a lobby's starts alone)
        enough = waited and fmt != "showoff" and len(rows) >= LINEUPS.get(fmt, LINEUPS[""])[3]
        if not (len(rows) >= need or enough):
            continue
        group = [a for a, _ in rows]
        # round MM: the group leaves every queue at once (each account is one row of S.queue, whatever its picks)
        S.queue = [e for e in S.queue if e[0] not in group]
        for a in group:
            a.ticket = None
            S.push(a, "queue.status", {"queue": dict(queue_json(a), state="found", pick=pick_json(key))})
        ai = 6 - len(group) if event == "race" else 0
        log(f"quick match ({EVENT_NAMES.get(event, 'Showoff')}{' - ' + fmt if fmt else ''}): "
            f"{', '.join(a.name for a in group)} + {ai} AI")
        try:
            if ARGS.showoff is not None:
                start_race(group, showoff_track(), None)
            else:
                start_race(group, queue_track(key), None, rules_default(event, fmt))
        except Fail as f:               # round AH: never ends this thread; the group is told and idle
            log(f"quick match: not started: {f.message}")
            for a in group:
                a.race = None
                S.push(a, "queue.status", {"queue": dict(queue_json(a), state="idle")})
        break
    for a, _ in S.queue:
        S.push(a, "queue.status", {"queue": queue_json(a)})


# ---- the HTTP API ---------------------------------------------------------------------------------------------------

class Fail(Exception):
    def __init__(self, status, word, message="", extra=None):
        super().__init__(word)
        self.status, self.word, self.message, self.extra = status, word, message, extra or {}


def status_json():
    """/v1/status. Round S1 (SOCIAL.md 3.3, 7.2, 7.7): `features` ("social" with --social on), `instance` (random at
    each start: a client tells a restart by it); Appear offline riders are left out of `online.riders`."""
    racing = sum(r.state == "racing" for r in S.races.values())
    extra = {"features": ["social"] if social_on() else [], "instance": S.instance}
    if ARGS is not None and ARGS.alpha:          # round AH: the alpha's message, maintenance and build
        return dict({"message": S.maintenance or ARGS.message, "region": ARGS.region, "ping_ms": 0,
                     "maintenance": bool(S.maintenance), "min_build": ARGS.builds.split(",")[0] if ARGS.builds != "*"
                     else "", "online": {"riders": sum(a.events is not None and not appear_offline(a)
                                                       for a in S.accounts.values()),
                                         "races": racing, "searching": len(S.queue)}}, **extra)
    return dict({"message": "SSX 3 Online stand-in (hub_stub.py, loopback)", "region": "Local (stub)", "ping_ms": 1,
                 "maintenance": False, "min_build": "",
                 "online": {"riders": sum(not appear_offline(a) for a in S.accounts.values()), "races": racing,
                            "searching": len(S.queue)}}, **extra)


def me_json(acc, packs=False):
    """The account as its client sees it. Round TO: PACKS, the hub's Track Packs tracks (`tracks`, in the menu's
    order, each with what this account lacks for it), on GET /v1/me and PUT /v1/me/tracks."""
    racing = acc.race is not None and acc.race.state == "racing"
    out = {"id": acc.id, "name": acc.name if acc.name_set else "", "name_set": acc.name_set,
           "account": PROVIDERS.get(acc.provider, "Test name"), "level": 0, "progress": 0, "riders": acc.riders,
           "looks": acc.looks, "lobby": acc.lobby.code if acc.lobby else None,
           "active_race": acc.race.id if racing else None,
           "party": party_json(acc.party, acc) if social_on() else None}     # round S2 (SOCIAL.md 7.2)
    if packs:
        out["tracks"] = [pack_track_json(r, acc) for r in PACKS["tracks"]]
    return out


BUILD_RE = re.compile(r"((?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*))(?:-([A-Za-z]+))?(\.dev)?"
                      r"\+(.+?)(\.local)?")


def build_label(bid):
    """Round VS: a build id as the game's corner shows it (host/plat/hostlog.c HostBuildLabelOf):
    0.2.0-alpha+579dd0a6 -> "ALPHA 0.2.0 (579dd0a6)", 0.2.0-alpha.dev+2fd4882f.local -> "ALPHA 0.2.0 dev
    (2fd4882f+local)"; any other id (alpha 1's a1-579dd0a6-713e6c8d) as it is."""
    m = BUILD_RE.fullmatch(bid or "")
    if not m:
        return bid or "an unknown build"
    core, tag, dev, commit, local = m.groups()
    if tag == "dev":
        if dev:
            return bid
        tag, dev = None, ".dev"                 # a version with no tag: 1.0.0-dev+...
    return f"{tag.upper() + ' ' if tag else ''}{core}{' dev' if dev else ''} ({commit}{'+local' if local else ''})"


def check_client(acc, build, data, gated):
    """Round H3: the build (426 old_build: Update needed) and, for queue and lobby calls, the game data (409
    data_mismatch: S17). --builds / --data list what the service accepts; unset, anything goes. Round VS: the account
    keeps the build of its newest call (the admin's status / accounts), and the 426 names both builds: the message
    and "need" / "need_label" (the first --builds id, the current release)."""
    if acc is not None:
        acc.build, acc.data = build[:64], data[:16]
    if ARGS.builds and ARGS.builds != "*" and build not in ARGS.builds.split(","):
        need = ARGS.builds.split(",")[0]
        raise Fail(426, "old_build", f"You have {build_label(build)}; the server needs {build_label(need)}. "
                   "Update the game." + (f" {ARGS.download}" if ARGS.download else ""),
                   {"need": need, "need_label": build_label(need), "have_label": build_label(build)})
    if gated and ARGS.data and ARGS.data != "*" and data.lower() not in ARGS.data.lower().split(","):
        raise Fail(409, "data_mismatch", "Your game data differs from SSX 3 Online's (the disc, or a Track Pack's "
                   "files).")


LOOK_MAX = 64          # a look's bolt ids (the client's kPcHubLookItems)


def look_ok(look):
    """A look: at most LOOK_MAX distinct bolt ids. Online cosmetics are all unlocked for now (HUB.md section 11), so
    ownership is not checked; the real service will check each id exists and belongs to the rider (section 4.5)."""
    return (isinstance(look, list) and len(look) <= LOOK_MAX and len(set(look)) == len(look)
            and all(isinstance(i, int) and 0 <= i < 65535 for i in look))


UBER_VARIANTS = (6, 6, 6, 6, 11, 11)   # round DS: kGrabDB's uber variants of the grabs L2, L1, R1, R2, L2+L1, R1+R2
UBERS_MARK = b"the race's uber tricks"     # round DS: in a race server that takes "ubers" lines (its log's text)


def uber_ok(u):
    """Round DS: one rider's uber tricks: [] (the character's defaults) or each grab's second-tier variant, one the
    career's uber-trick store offers (2 .. the grab's variants - 1; pc/net/race.cpp UberOk)."""
    return isinstance(u, list) and (not u or len(u) == 6 and all(
        isinstance(v, int) and not isinstance(v, bool) and 2 <= v < n for v, n in zip(u, UBER_VARIANTS)))


def riders_of(body, acc):
    """The Riders list and (round H4) its looks, in rank order; round DS: each rank's career uber tricks ("ubers",
    a rank that is not valid: its defaults). @return True when the riders or looks changed."""
    before = (list(acc.riders), [list(x) for x in acc.looks])
    r = body.get("riders")
    if isinstance(r, list) and len(r) == 6 and len(set(r)) == 6 and all(isinstance(c, int) and 0 <= c < 10 for c in r):
        acc.riders = r
    looks = body.get("looks")
    if isinstance(looks, list) and len(looks) == 6 and all(look_ok(x) for x in looks):
        acc.looks = looks
    ubers = body.get("ubers")
    if isinstance(ubers, list) and len(ubers) == 6:
        acc.ubers = [list(u) if uber_ok(u) else [] for u in ubers]
    return before != (acc.riders, acc.looks)


def set_look(body, acc):
    """PUT /v1/me/look (or the lobby's): {rider, cosmetics} sets that rider's look in the account's list."""
    rider, look = body.get("rider"), body.get("cosmetics")
    if not isinstance(rider, int) or rider not in acc.riders:
        raise Fail(400, "bad_rider", "That rider is not in your Riders list.")
    if not look_ok(look):
        raise Fail(400, "bad_look", "That look is not valid.")
    k = acc.riders.index(rider)
    changed = acc.looks[k] != look
    acc.looks[k] = look
    return changed


def look_changed(acc):
    """A member's look changed: their lobby hears it (each client reloads only that rider)."""
    save_state()
    if acc.lobby is not None:
        acc.lobby.broadcast()


def leave_everything(acc):
    if acc.ticket:
        S.queue[:] = [e for e in S.queue if e[0] is not acc]
        acc.ticket = None
    if acc.lobby:
        acc.lobby.remove(acc)


def drop_stale(acc, why, keep_race=True, boot=False):
    """Round HL (fork issue #6): what the account was in before this game (a restart, or a call made from the hub
    while the service still lists it elsewhere): its Quick Match search and its lobby, which passes to another member
    (or closes). With @p keep_race, a lobby whose race is under way with the account in it is kept for that race
    (Rejoin Race), and left at the race's end (the client no longer shows it). Round S2 (SOCIAL.md 4.8): @p boot (a
    restarted game) leaves its party (its search stops), unless the party's race it is in runs: kept for Rejoin event,
    it leaves at the race's end, before any vote (party_race_end). The hub's own calls never drop a party member here:
    a member's search, create and join are refused, a leader's from a lobby too (party_queue, lobby_join)."""
    p = getattr(acc, "party", None)
    if boot and p is not None:
        if keep_race and race_running(acc) and p.leader.race is acc.race:
            acc.party_boot = True
            log(f"party {p.id}: {acc.id}'s game restarted ({why}); kept for its race, leaves at its end")
        else:
            party_leave(acc, f"{acc.name} left the party", "You left the party: your game restarted")
    if acc.ticket:
        S.queue[:] = [e for e in S.queue if e[0] is not acc]
        acc.ticket = None
        log(f"queue: {acc.name}'s search from before dropped ({why})")
    lb = acc.lobby
    if lb is None:
        return
    if keep_race and lb.race is not None and acc in lb.race.humans:
        acc.stale_lobby = lb
        log(f"lobby {lb.code}: {acc.name} is back ({why}); kept for the race under way, leaves at its end")
        return
    log(f"lobby {lb.code}: {acc.name}'s membership from before cleared ({why})")
    lb.remove(acc)


def presence_tick():
    """Round HL (fork issue #6): every second, an account with no event stream for --member-timeout s (a game
    closed, or its link lost) leaves its lobby (the host's part passes on: Lobby.remove) and its search. A lobby's
    race under way keeps its members (the race's own connection may be what is live: Rejoin Race); after it ends,
    they have the time-out again to come back."""
    while not STOP.is_set():
        time.sleep(1)
        if ARGS.member_timeout > 0:
            with LOCK:
                presence_sweep(time.monotonic())


def presence_sweep(now):
    """presence_tick's work at time @p now (under LOCK; round PT: the monotonic clock's, as Account.seen). Round S2:
    the parties' time-outs first (party_timeouts: a member leaves its party, its search stops), then the lobbies' and
    the queue's (a party member's: its party's search stops, never part of an entry)."""
    for a in S.accounts.values():
        if a.events is not None:
            a.seen = now
    party_timeouts(now)
    for lb in list(S.lobbies.values()):
        if lb.race is not None:
            continue
        for a in [m[0] for m in lb.members]:
            since = max(a.seen, lb.race_ended)
            if a.events is None and now - since > ARGS.member_timeout and a.lobby is lb:
                log(f"lobby {lb.code}: {a.name} removed: not connected for {now - since:.0f} s")
                lb.remove(a, why="You were away too long and left the lobby.")
    for a, _ in list(S.queue):
        if a.events is None and now - a.seen > ARGS.member_timeout and a.ticket and party_of(a) is not None:
            log(f"queue: {a.id} removed: not connected for {now - a.seen:.0f} s (its party's search stops)")
            party_leave(a, f"{a.name} lost connection", "You were away too long and left the party")
        if a.events is None and now - a.seen > ARGS.member_timeout and a.ticket:
            log(f"queue: {a.name} removed: not connected for {now - a.seen:.0f} s")
            S.queue[:] = [e for e in S.queue if e[0] is not a]
            a.ticket = None


def route(method, path, acc, body):
    """One call. @return the reply object (200), or raises Fail."""
    p = path.strip("/").split("/")
    if p[:2] == ["v1", "status"]:
        check_client(None, BUILD.get(), "", False)
        return {"status": status_json()}
    if acc is None:
        raise Fail(401, "signed_out", "Sign in first.")
    acc.seen = time.monotonic()                 # round HL (fork issue #6): a call is a sign of life
    gated = (p == ["v1", "queue"] and method == "POST") or (p[:2] in (["v1", "lobbies"], ["v1", "friends"])
                                                            and method == "POST" and (p == ["v1", "lobbies"]
                                                                                      or p[-1] == "join")) \
        or (p[:2] == ["v1", "invites"] and method == "POST" and p[-1] == "accept")     # (round S2: into a place)
    check_client(acc, BUILD.get(), DATA.get(), gated)
    if S.maintenance and (gated or (p[:2] == ["v1", "lobbies"] and p[-1] == "start")
                          or (p[:2] == ["v1", "races"] and p[-1] == "vote")):
        raise Fail(503, "maintenance", S.maintenance)   # round AH: running races finish; nothing new starts
    if p == ["v1", "crash"] and method == "POST":       # round AH: a tester's text crash report (opt-in)
        return crash_intake(acc, body)
    if p == ["v1", "me"] and method == "GET":
        return {"me": me_json(acc, packs=True)}     # (round S2: with its party)
    if p == ["v1", "me", "tracks"] and method == "PUT":     # round TO: the pack tracks this client has
        if tracks_of(body, acc) and acc.lobby is not None:
            acc.lobby.broadcast()                           # (its members' marks)
        return {"me": me_json(acc, packs=True)}
    if len(p) == 3 and p[:2] == ["v1", "names"] and method == "GET":   # round H5: is a name free?
        name = urllib.parse.unquote(p[2])
        bad = name_verdict(name, acc)           # round LB2 (H3): the check the internal API shares
        if bad:
            raise bad
        return {"name": name, "available": True}
    if p == ["v1", "me", "name"] and method == "PUT":
        name = str(body.get("name") or "")
        bad = name_verdict(name, acc, renaming=True)
        if bad:
            raise bad
        name_take(acc, name)
        return {"me": me_json(acc)}
    if not acc.name_set and p[:2] != ["v1", "me"]:
        raise Fail(403, "name_required", "Choose your rider name first.")
    obj = social_route(method, p, acc, body)    # round S1: friends, requests, blocks, prefs (SOCIAL.md 7.2)
    if obj is None:
        obj = party_route(method, p, acc, body)     # round S2: the party, invites, busy (SOCIAL.md 7.2)
    if obj is not None:
        return obj
    if p == ["v1", "me", "riders"] and method == "PUT":
        if riders_of(body, acc):
            look_changed(acc)
        return {"me": me_json(acc)}
    if p == ["v1", "me", "profile", "prefs"] and method == "PUT":      # round R1 (RANKED.md 6.2)
        return {"prefs": prefs_set(acc, body)[0]}
    if p == ["v1", "me", "look"] and method == "PUT":
        if set_look(body, acc):
            look_changed(acc)
        return {"me": me_json(acc)}
    if p == ["v1", "queue"] and method == "POST":
        if party_of(acc) is not None:           # round S2 (SOCIAL.md 4.4, 4.6): the leader takes the party
            return party_queue(party_of(acc), acc, body)
        if acc.lobby:                           # round HL (fork issue #6): the client searches from the hub only
            drop_stale(acc, "Quick Match from the hub", keep_race=False)
        riders_of(body, acc)
        picks = body.get("picks") is not None
        keys, ranked = queue_request(body)      # round MM (HUB.md 57): `picks`, or the old single search
        if picks and acc.ticket and set(qkeys(acc)) != set(keys):
            queue_cancel(acc)                   # round MM: other picks: a new search (its time restarts)
        if ranked:                              # round R2 (RANKED.md 4.1, 4.3): {"ranked": "race" | "showoff"}
            lads = [k[2] for k in keys] if picks else str(body["ranked"])
            if not picks and acc.ticket and acc.queue_key[2] != body["ranked"]:
                queue_cancel(acc)
            if body.get("duo") is not None:     # round R2: a test-only duo (--test-duos) until parties (SOCIAL.md S2)
                if not getattr(ARGS, "test_duos", False):
                    raise Fail(400, "bad_request", "Duos come with parties.")
                mate = next((a for a in S.accounts.values() if a.name_set and a.name == str(body["duo"])
                             and a.events is not None), None)
                if mate is None or mate is acc:
                    raise Fail(404, "not_found", "No such rider online.")
                return ranked_search_group([acc, mate], lads)
            return ranked_search(acc, lads)
        if acc.ticket and acc.queue_key[2]:     # round R2: from a ranked search to Quick Match
            queue_cancel(acc)
        if any(k[1] == "jam" for k in keys) and not server_keys()["jam"] and ARGS.showoff is None:
            raise Fail(409, "not_allowed", "Jam is not available on this race server yet: pick Showoff.")
        if not acc.ticket:
            if len(keys) > 1:
                QUEUE_RNG.shuffle(keys)         # round MM: a tie between picks is a fair draw
            acc.queue_keys = keys
            acc.ticket = S.next_ticket
            S.next_ticket += 1
            S.queue.append((acc, time.monotonic()))     # (round PT: monotonic, as every time-out here)
            log(f"queue: {acc.name} ({len(S.queue)} searching)" + (
                "; picks " + ", ".join(" ".join(x for x in k[:2] if x) for k in keys) if len(keys) > 1 else ""))
        return {"queue": queue_json(acc)}
    if p == ["v1", "queue", "unranked"] and method == "POST":     # round R2: "Race unranked with them?"
        return ranked_unranked_yes(acc)
    if p[:2] == ["v1", "queue"] and method == "DELETE":
        queue_cancel(acc) if acc.ticket else None     # (round S2: any member cancels the party's entry)
        return {"queue": queue_json(acc)}
    if p == ["v1", "lobbies"] and method == "POST":
        pt = party_of(acc)
        if pt is not None:                      # round S2 (SOCIAL.md 4.5): the leader makes it, the party in it
            if acc is not pt.leader:
                raise Fail(409, "party", PARTY_WORDS["lobby"])
            party_move_check(pt)
            if pt.size() > ARGS.lobby_max:
                raise Fail(409, "party", f"Your party is {pt.size()}: a lobby holds {ARGS.lobby_max}.")
            if acc.ticket:
                party_stop_search(pt, f"{acc.name} made a lobby")
            party_vote_leave(pt)
        elif acc.lobby or acc.ticket:           # round HL (fork issue #6): the client creates from the hub only
            drop_stale(acc, "a new lobby", keep_race=False)
        riders_of(body, acc)
        settings = clean_settings(body.get("settings") or {})      # round AH: the known keys, typed
        settings.setdefault("track", POOL[0])
        pack_track_clean(settings["track"])     # round TO: a Track Packs track as the catalogue names it
        if ARGS.track is not None:              # round N11: tests race the location they name (and at the start)
            settings["track"] = POOL[ARGS.track]
        why = track_problem(settings["track"])  # round HL2: a stored pick no longer offered (a Track Packs track)
        if why:
            log(f"lobby: {acc.name}'s track refused ({why}): {POOL[0]['title']} instead")
            settings["track"], settings["rules"] = POOL[0], None
        preset = None
        if ARGS.preset:                         # round HL2: the host launcher's preset (tests): every new lobby
            preset = preset_settings(ARGS.preset)
            settings["track"], settings["rules"] = preset["track"], preset["rules"]
        settings.setdefault("empty_slots", 0)
        settings.setdefault("visibility", 1)    # round S1 (SOCIAL.md 4.5, Q-S3): new lobbies: friends can join
        settings["rules"] = rules_fit(settings.get("rules"), track_event(settings["track"]),     # round OL1b
                                      int(settings["track"].get("location", 0)))
        settings["event"] = track_event(settings["track"])     # round HL2: the course's, for every member to read
        settings.pop("mode", None)
        notice = ""
        if pt is not None and pt.size() > 2 and settings["rules"]["format"] == "showoff":
            # round S2 (4.3): a party of 3+ can't play a Showoff (a 1v1): the new lobby plays Jam (a toast says so)
            settings["rules"] = rules_fit(dict(settings["rules"], format="jam"), settings["event"],
                                          int(settings["track"].get("location", 0)))
            notice = f"Showoff is a 1v1: your party of {pt.size()} plays Jam."
        lb = Lobby(acc, settings, new_code())
        S.lobbies[lb.code] = lb
        acc.lobby = lb
        log(f"lobby {lb.code}: created by {acc.name}" + (f" with its party ({pt.size()})" if pt is not None else ""))
        if preset:
            log(f"lobby {lb.code}: preset {ARGS.preset!r}: {settings_line(settings)}")
        if pt is not None:
            for a in pt.accs():
                if a is not acc:
                    lobby_enter(lb, a, "with the host's party")
            lb.broadcast()
            party_broadcast(pt)
            if notice:
                return {"lobby": lb.json(), "notice": notice}
        return {"lobby": lb.json()}
    if len(p) == 4 and p[:2] == ["v1", "lobbies"]:
        verb = p[3]
        if verb == "join":
            lb = S.lobbies.get(p[2].upper())
            if lb is None:
                raise Fail(404, "not_found", "No lobby has that code.")
            return lobby_join(lb, acc, body, "code")    # (round S1: one function with Friends' join)
        lb = acc.lobby
        if lb is None or str(lb.id) != p[2] or verb not in ("leave", "look", "ready", "settings", "kick", "start",
                                                             "end"):
            raise Fail(409, "not_allowed", "You are not in that lobby.")
        if verb == "leave":
            pt = party_of(acc)
            if pt is not None and acc is pt.leader:     # round S2 (SOCIAL.md 4.5): the party leaves with its leader
                party_lobby_leave(pt, lb)
            else:                               # (a member leaves the lobby and its party: Lobby.remove)
                lb.remove(acc)
            log(f"lobby {lb.code}: {acc.name} left")
            return {"lobby": {"state": "none"}}
        if verb == "look":                     # round H4: PUT /v1/lobbies/{id}/look {rider, cosmetics}
            if set_look(body, acc):
                look_changed(acc)
            return {"lobby": lb.json()}
        if verb == "ready":
            m = lb.find(acc)
            if lb.state != "open":
                raise Fail(409, "not_allowed", "The event is starting.")
            want = bool(body.get("ready"))
            if acc is lb.host:                  # round LU (fork issue #74): the host is always ready (a no-op)
                return {"lobby": lb.json()}
            if want and not m[2]:
                lb.ready_counter += 1
                m[3] = lb.ready_counter
            elif not want:
                m[3] = 0
            m[2] = want
            lb.broadcast()
            return {"lobby": lb.json()}
        if verb in ("settings", "kick", "start", "end") and acc is not lb.host:
            raise Fail(409, "not_allowed", "Only the host can do that.")
        if verb == "settings":
            new = dict(lb.settings)
            new.update(clean_settings(body))    # round AH: the known keys, typed
            # round HL2: an event only on its own courses (the client's `event`, or the course's); never stored
            why = track_problem(new["track"], body.get("event") if "event" in body else None)
            if why:
                log(f"lobby {lb.code}: settings refused: {why}")
                raise Fail(409, "not_allowed", why)
            pack_track_clean(new["track"])      # round TO: a Track Packs track as the catalogue names it
            new["event"] = track_event(new["track"])
            # round OL1b: the rules fit the track's event; Showoff only with two riders at most
            new["rules"] = rules_fit(new.get("rules"), track_event(new["track"]), int(new["track"].get("location", 0)))
            why = mode_problem(new["track"], new["rules"])  # round TB: a mode the track table offers on the track
            if why:
                log(f"lobby {lb.code}: settings refused: {why}")
                raise Fail(409, "not_allowed", why)
            if new["rules"]["format"] == "showoff" and len(lb.members) > 2:
                raise Fail(409, "not_allowed", f"Showoff is a 1v1: the lobby has {len(lb.members)} riders.")
            if lb.state != "open":
                raise Fail(409, "not_allowed", "The event is under way.")
            lb.settings = new
            log(f"lobby {lb.code}: {settings_line(new)}")      # round TB: with the type and mode
            lb.broadcast()
            return {"lobby": lb.json()}
        if verb == "end":                       # round OL1b: the host's End match
            if lb.race is None or not lb.race.end_by_host():
                raise Fail(409, "not_allowed", "No match is under way.")
            return {"lobby": lb.json()}
        if verb == "kick":
            victim = next((a for a, *_ in lb.members if a.id == body.get("member") and a is not acc), None)
            if victim is None:
                raise Fail(409, "not_allowed", "No such member.")
            lb.removed.add(victim.id)           # round S1 (SOCIAL.md 4.5): kept out of this lobby by any path
            lb.remove(victim, "lobby.kicked", "The host removed you from the lobby.")
            return {"lobby": lb.json()}
        if verb == "start":
            if lb.state != "open" or not all(lb.is_ready(m) for m in lb.members):     # (LU: the host is ready)
                raise Fail(409, "not_allowed", "Everyone must be ready.")
            humans = lobby_order(lb)            # fork issue #54: the order its members' `assigned` came from
            fmt = "showoff" if ARGS.showoff is not None else lb.settings["rules"]["format"]
            if fmt == "jam" and not server_keys()["jam"]:
                raise Fail(409, "not_allowed", "Jam is not available on this race server yet: pick Showoff.")
            why = lineup_problem(fmt, len(humans))      # round SJ: the line-up the race server takes (LINEUPS)
            if why:
                log(f"lobby {lb.code}: start refused: {why} ({len(humans)} rider(s), format {fmt or 'none'})")
                raise Fail(409, "not_allowed", why)
            why = None if ARGS.track is not None or ARGS.showoff is not None else track_problem(lb.settings["track"])
            if why and not ARGS.test_force_event:          # round HL2: never start an impossible event
                log(f"lobby {lb.code}: start refused: {why}")
                raise Fail(409, "not_allowed", why)
            needs = [(a, pack_need(a, lb.settings["track"])) for a in humans] \
                if ARGS.track is None and ARGS.showoff is None else []
            why = pack_need_words([x for x in needs if x[1]], lb.settings["track"])
            if why:                             # round TO: every rider has the lobby's Track Packs track, this one
                log(f"lobby {lb.code}: start refused: {why}")
                raise Fail(409, "track_missing", why)
            log(f"lobby {lb.code}: started by {acc.name}: {', '.join(a.name for a in humans)}")
            if ARGS.showoff is not None:
                start_race(humans, showoff_track(), lb)
            else:
                start_race(humans, POOL[ARGS.track] if ARGS.track is not None else lb.settings.get("track") or POOL[0],
                           lb, lb.settings["rules"] if ARGS.track is None else None)
            return {"lobby": lb.json()}
    if len(p) == 4 and p[:2] == ["v1", "races"]:
        r = S.races.get(int(p[2])) if p[2].isascii() and p[2].isdigit() and len(p[2]) < 10 else None
        if r is None:
            raise Fail(404, "not_found", "No such race.")
        if p[3] == "vote" and method == "POST":
            if acc not in r.humans or not r.vote(acc, bool(body.get("again"))):
                raise Fail(409, "not_allowed", "The vote is closed.")
            return {"vote": r.vote_json()}
        if p[3] == "results":
            return {"results": r.results_for(acc) if acc in r.humans else r.results}    # (round R1: own XP)
        if p[3] == "rejoin" and method == "POST":
            return r.rejoin(acc)
    raise Fail(404, "not_found", f"No call {method} {path}.")


class Handler(http.server.BaseHTTPRequestHandler):
    server_version = "hub_stub/1"
    timeout = 15                                # round AH: a request's reads time out (a slow sender is dropped)

    def log_message(self, fmt, *a):
        pass

    def bearer(self):
        h = self.headers.get("Authorization", "")
        return h[7:] if h.startswith("Bearer ") else ""

    def account(self):
        return access_account(self.bearer())

    def reply(self, status, obj, headers=None):
        data = json.dumps(obj).encode() if status != 304 else b""
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        for k, v in (headers or {}).items():        # round LB1: the records' Cache-Control and ETag
            self.send_header(k, v)
        if status == 429 and isinstance(obj, dict) and obj.get("retry_ms"):
            self.send_header("Retry-After", str(obj["retry_ms"] // 1000 + 1))
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(data)

    def addr(self):
        """Round AH: the caller's address: behind Caddy (--trust-proxy, a loopback peer) X-Forwarded-For's last."""
        peer = self.client_address[0]
        if ARGS.trust_proxy and peer in ("127.0.0.1", "::1"):
            xff = self.headers.get("X-Forwarded-For", "").split(",")[-1].strip()
            if xff:
                return xff[:64]
        return peer

    def alpha_page(self, status, msg, body="", location=""):
        """Round AH: the alpha's sign-in pages (no scripts, no outside resources, not framed, never cached)."""
        data = ALPHA_PAGE.format(msg=html.escape(msg), body=body).encode()
        self.send_response(303 if location else status)
        if location:
            self.send_header("Location", location)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("X-Frame-Options", "DENY")
        auth = urllib.parse.urlsplit(DISCORD["authorize"])
        self.send_header("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; "
                         f"form-action 'self' {auth.scheme}://{auth.netloc}; frame-ancestors 'none'")
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(data)

    def alpha_pages(self, method, path, query, raw):
        """Round AH: /device, /auth/discord/callback and /auth/invite in alpha mode."""
        form = urllib.parse.parse_qs(raw.decode(errors="replace")) if method == "POST" else {}
        try:
            rate_check(("page", rate_addr(self.addr())), 1.0, 20)
            if path == "/device" and method == "GET":
                code = urllib.parse.parse_qs(query).get("code", [""])[0][:12]
                return self.alpha_page(200, "Confirm the code the game shows." if code else
                                       "Type the code the game shows.", DEVICE_FORM.format(code=html.escape(code)))
            if path == "/device" and method == "POST":
                rate_check(("flow", rate_addr(self.addr())), ARGS.device_rate / 60.0, ARGS.device_rate)
                code = form.get("code", [""])[0][:12]
                with LOCK:
                    try:
                        url = flow_start(code)
                    except Fail as f:
                        return self.alpha_page(f.status, f.message, DEVICE_FORM.format(code=html.escape(code)))
                return self.alpha_page(303, "On to Discord.", "", url)
            if path == "/auth/discord/callback" and method == "GET":
                return self.alpha_page(*flow_callback(query))
            if path == "/auth/invite" and method == "POST":
                rate_check(("invite", rate_addr(self.addr())), ARGS.device_rate / 60.0, ARGS.device_rate)  # 5 a minute
                with LOCK:
                    return self.alpha_page(*flow_invite(form))
        except Fail as f:
            return self.alpha_page(f.status, f.message)
        return self.alpha_page(404, "No such page.")

    def page(self, msg, code=""):
        data = PAGE.format(msg=html.escape(msg), code=html.escape(code)).encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(data)

    def handle_call(self, method):
        try:
            self.handle_call2(method)
        except Exception as e:                  # round AH: no request ends a thread with a traceback; 500, logged
            log(f"hub: {type(e).__name__} in {method} {self.path[:80]!r}: {str(e)[:120]}")
            try:
                self.reply(500, {"error": "server_error", "message": "Something went wrong on the service."})
            except OSError:
                pass

    def handle_call2(self, method):
        split = urllib.parse.urlsplit(self.path)
        path = split.path
        # round AH: the body's size first (64 KB; a crash report 256 KB), never read past it
        if self.headers.get("Transfer-Encoding"):
            self.close_connection = True
            return self.reply(411, {"error": "bad_request", "message": "Send a Content-Length."})
        try:
            n = int(self.headers.get("Content-Length") or 0)
            if n < 0:
                raise ValueError
        except ValueError:
            self.close_connection = True
            return self.reply(400, {"error": "bad_request", "message": "Bad Content-Length."})
        if n > (CRASH_MAX + 4096 if path == "/v1/crash" else BODY_MAX):
            self.close_connection = True
            return self.reply(413, {"error": "too_large", "message": "That request is too large."})
        try:
            raw = self.rfile.read(n) if n else b""
        except OSError:                         # round AH: a slow or gone sender (the read time-out): dropped
            self.close_connection = True
            return
        if len(raw) < n:
            self.close_connection = True
            return
        if ARGS.alpha and path in ("/device", "/auth/discord/callback", "/auth/invite"):
            return self.alpha_pages(method, path, split.query, raw)
        if path == "/device":                   # round H5: the sign-in page (the stand-in for Discord / email)
            if method == "GET":
                code = urllib.parse.parse_qs(split.query).get("code", [""])[0][:12]
                return self.page("Confirm the code the game shows." if code else "Type the code the game shows.",
                                 code)
            form = urllib.parse.parse_qs(raw.decode(errors="replace"))
            with LOCK:
                ok, msg = approve(form.get("code", [""])[0], form.get("identity", [""])[0],
                                  form.get("action", [""])[0] == "deny")
            return self.page(msg, "" if ok else form.get("code", [""])[0][:12])
        try:
            body = json.loads(raw) if raw else {}
            if not isinstance(body, dict):
                raise ValueError("not an object")
            check_fields(body)                  # round AH: each known field's type
        except (ValueError, RecursionError):
            return self.reply(400, {"error": "bad_request", "message": "The body is not a JSON object."})
        except Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message))
        try:
            rate_check(("ip", rate_addr(self.addr())), ARGS.rate[0], ARGS.rate[1])     # round AH: per address
            if path == "/v1/auth/device" and method == "POST":
                rate_check(("device", rate_addr(self.addr())), ARGS.device_rate / 60.0, ARGS.device_rate)
        except Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message))
        if path == "/v1/events" and method == "GET":
            return self.events()
        if path in ("/v1/records", "/v1/me/records") or path.startswith("/v1/records/"):
            return self.records_call(method, path, split.query)     # round LB1: public reads (no sign-in, no LOCK)
        if path == "/v1/me/profile" or (path.startswith("/v1/riders/") and path.endswith("/profile")):
            return self.profile_call(method, path, split.query)     # round R1: the profiles' reads
        if path.startswith("/v1/ranked/"):
            return self.ranked_call(method, path, split.query)      # round R2: the ladders
        if path == "/v1/riders/recent":
            return self.recent_call(method)                         # round S1: Recent riders (results.db)
        BUILD.set(self.headers.get("X-SSX3-Build", "")[:64])
        DATA.set(self.headers.get("X-SSX3-Data", "")[:16])
        if path == "/v1/auth/dev" and method == "POST" and ARGS.alpha:      # round AH: no test names in the alpha
            return self.reply(404, {"error": "not_found", "message": "No call POST /v1/auth/dev."})
        if path == "/v1/auth/dev" and method == "POST":
            try:
                check_client(None, BUILD.get(), "", False)
            except Fail as f:
                return self.reply(f.status, {"error": f.word, "message": f.message})
            return self.sign_in(body)
        try:
            with LOCK:
                if path.startswith("/v1/auth/") and method == "POST":   # round H5: no bearer needed
                    check_client(None, BUILD.get(), "", False)
                    obj = self.auth(path[9:], body)
                else:
                    acc = self.account()
                    if acc is not None:                         # round AH: per account
                        rate_check(("acc", acc.id), ARGS.rate[0], ARGS.rate[1])
                    obj = route(method, path, acc, body)
            self.reply(200, obj)
        except Fail as f:
            self.reply(f.status, dict(f.extra, error=f.word, message=f.message))

    def records_call(self, method, path, query):
        """Round LB1 (fork issue #20): the records' reads, the API v1 (docs/online/LEADERBOARDS.md section 9).
        GET /v1/records, /v1/records/{board} (public: no sign-in; around=me needs the access token), /v1/me/records
        (the access token). Never an account id in a reply. Public replies: Cache-Control public, max-age=60, and an
        ETag (If-None-Match: 304); a reply for a signed-in viewer (its rows marked `you`): private, no-store."""
        if method != "GET":
            return self.reply(405, {"error": "not_allowed", "message": "The records are read-only."})
        if RECORDS is None:
            return self.reply(503, {"error": "records_off", "message": "The records are off on this service."})
        q = urllib.parse.parse_qs(query, keep_blank_values=True)

        def arg(k, default=""):
            return q.get(k, [default])[0]
        acc = None
        if self.bearer():
            with LOCK:
                acc = self.account()
        p = path.strip("/").split("/")
        try:
            epoch = records_epoch(arg("epoch"))
            if p == ["v1", "me", "records"]:
                if acc is None:
                    raise Fail(401, "signed_out", "Sign in first.")
                obj = bests_json(acc.id, epoch)
            elif p == ["v1", "records"]:
                obj = boards_json(epoch, records_top(arg("top")))     # (round WLB: top=)
            elif len(p) == 3 and p[:2] == ["v1", "records"] and urllib.parse.unquote(p[2]) in BOARDS:
                offset, limit = records_paging(arg)
                around = arg("around")
                if around not in ("", "me"):
                    raise Fail(400, "bad_request", "around: me (the signed-in rider) only.")
                if around and acc is None:
                    raise Fail(401, "signed_out", "Sign in first (around=me).")
                obj = board_json(urllib.parse.unquote(p[2]), epoch, offset, limit, acc.id if acc else None,
                                 acc.id if around else None)
            else:
                raise Fail(404, "not_found", "No such board." if p[:2] == ["v1", "records"] else "No such call.")
        except Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message),
                              {"Cache-Control": "no-store"})
        if acc is not None:
            return self.reply(200, obj, {"Cache-Control": "private, no-store"})
        tag = json_etag(obj)
        head = {"Cache-Control": "public, max-age=60", "ETag": tag}
        if tag in [x.strip() for x in self.headers.get("If-None-Match", "").split(",")]:
            return self.reply(304, None, head)
        return self.reply(200, obj, head)

    def profile_call(self, method, path, query):
        """Round R1 (RANKED.md 6.2): GET /v1/riders/{name}/profile (public: no sign-in; with the access token `you`
        is set; the rider by their current name, case-blind) and GET /v1/me/profile (the access token: the level's
        numbers and the private part). `season=` picks the ranks' season. Never an account id. Caching as the
        records' (a public reply: public, max-age=60, an ETag; a signed-in viewer's: private, no-store)."""
        if method != "GET":
            return self.reply(405, {"error": "not_allowed", "message": "Profiles are read here; prefs: PUT "
                                    "/v1/me/profile/prefs."})
        if RECORDS is None:
            return self.reply(503, {"error": "records_off", "message": "The records are off on this service."})
        q = urllib.parse.parse_qs(query, keep_blank_values=True)
        season = q.get("season", [""])[0][:32]
        acc = None
        if self.bearer():
            with LOCK:
                acc = self.account()
        p = path.strip("/").split("/")
        try:
            if p == ["v1", "me", "profile"]:
                if acc is None:
                    raise Fail(401, "signed_out", "Sign in first.")
                obj = profile_json(acc, acc.id, private=True, season=season or None)
            elif len(p) == 4 and p[:2] == ["v1", "riders"] and p[3] == "profile":
                with LOCK:
                    who = name_owner(urllib.parse.unquote(p[2])[:64])
                if who is None:
                    raise Fail(404, "not_found", "No such rider.")
                obj = profile_json(who, acc.id if acc else None, season=season or None)
            else:
                raise Fail(404, "not_found", "No such call.")
        except Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        if acc is not None:
            return self.reply(200, obj, {"Cache-Control": "private, no-store"})
        tag = json_etag(obj)
        head = {"Cache-Control": "public, max-age=60", "ETag": tag}
        if tag in [x.strip() for x in self.headers.get("If-None-Match", "").split(",")]:
            return self.reply(304, None, head)
        return self.reply(200, obj, head)

    def ranked_call(self, method, path, query):
        """Round R2 (RANKED.md 6.2): GET /v1/ranked/{ladder} (public; with the access token the viewer's row is `you`
        and around=me works): ?season=, page, limit, around=me. Never an account id. Caching as the profiles'."""
        if method != "GET":
            return self.reply(405, {"error": "not_allowed", "message": "The ladders are read-only."})
        if RECORDS is None:
            return self.reply(503, {"error": "records_off", "message": "The records are off on this service."})
        q = urllib.parse.parse_qs(query, keep_blank_values=True)

        def arg(k, default=""):
            return q.get(k, [default])[0]
        acc = None
        if self.bearer():
            with LOCK:
                acc = self.account()
        p = path.strip("/").split("/")
        try:
            if len(p) != 3:
                raise Fail(404, "not_found", "No such call.")
            page, limit = ranked_paging(arg)
            around = arg("around")
            if around not in ("", "me"):
                raise Fail(400, "bad_request", "around: me (the signed-in rider) only.")
            if around and acc is None:
                raise Fail(401, "signed_out", "Sign in first (around=me).")
            obj = ranked_ladder_json(p[2], arg("season")[:32] or None, acc.id if acc else None, page, limit,
                                     acc.id if around else None)
        except Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        if acc is not None:
            return self.reply(200, obj, {"Cache-Control": "private, no-store"})
        tag = json_etag(obj)
        head = {"Cache-Control": "public, max-age=60", "ETag": tag}
        if tag in [x.strip() for x in self.headers.get("If-None-Match", "").split(",")]:
            return self.reply(304, None, head)
        return self.reply(200, obj, head)

    def recent_call(self, method):
        """Round S1 (SOCIAL.md 2.1, 7.2): GET /v1/riders/recent (the access token): the riders raced with in the last
        30 days (results.db, newest first, up to 20) and the lobby's members. results.db is read outside LOCK (its
        rule: never LOCK inside the records' lock), then LOCK maps the ids to today's names. Records off: 503
        records_off with the lobby's members only."""
        try:
            if method != "GET":
                raise Fail(405, "not_allowed", "Recent riders are read-only.")
            with LOCK:
                acc = self.account()
                if acc is None:
                    raise Fail(401, "signed_out", "Sign in first.")
                rate_check(("acc", acc.id), ARGS.rate[0], ARGS.rate[1])
                acc.seen = time.monotonic()
                social_gate(acc)
                if RECORDS is None:
                    raise Fail(503, "records_off", "The records are off on this service: your lobby's riders only.",
                               recent_json(acc, []))
            rows = recent_rows(acc.id, time.time())
            with LOCK:
                obj = recent_json(acc, rows)
        except Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        return self.reply(200, obj, {"Cache-Control": "private, no-store"})

    def auth(self, what, body):
        """POST /v1/auth/device, /device/token, /refresh, /logout (round H5). Under LOCK."""
        if what == "device":
            return device_start(body, "%s:%d" % self.connection.getsockname()[:2])
        if what == "device/token":
            return device_token(body)
        if what == "refresh":
            return refresh_tokens(str(body.get("refresh") or ""), bool(body.get("boot")))
        if what == "logout":
            fam = S.refresh.get(digest(str(body.get("refresh") or "")))
            t = S.tokens.get(self.bearer())
            fam = fam or (t[2] if t else None)
            if fam is not None:
                revoke_family(fam, "signed out")
                leave_everything(fam.acc)
            return {}
        raise Fail(404, "not_found", f"No call POST /v1/auth/{what}.")

    def sign_in(self, body):
        """The stand-in for H5's sign-in: a rider name, or one picked; the same name is the same account."""
        name = str(body.get("name") or "")
        with LOCK:
            if name and name_problem(name, dev=True):
                return self.reply(400, {"error": "not_allowed", "message": "Names are 3-12 letters, digits, - or _."})
            owner = name_owner(name) if name else None
            if owner is not None and owner.provider != "dev":     # round H5: a signed-in account's name is its own
                return self.reply(409, {"error": "name_taken", "message": "That name belongs to a signed-in account."})
            if owner is None and name and name_held(name):        # round S1: a released name's 30-day hold
                return self.reply(409, {"error": "name_taken", "message": "That name is held for its old owner."})
            acc = owner
            if acc is None:
                acc = Account(S.next_id, name or f"Rider{S.next_id}")
                S.next_id += 1
                S.accounts[acc.id] = acc
                log(f"account {acc.id}: {acc.name}")
            for k in [k for k, (a, _, _) in S.tokens.items() if a is acc]:
                del S.tokens[k]                     # one test sign-in at a time per name, as before
            if body.get("boot"):                    # round HL (fork issue #6): the game's first sign-in
                drop_stale(acc, "a new game session", boot=True)
            self.reply(200, issue(acc, None))

    def events(self):
        token = self.bearer()
        with LOCK:
            acc = access_account(token)
        if acc is None:
            return self.reply(401, {"error": "signed_out"})
        q = queue.Queue()
        with LOCK:
            if acc.events is not None:          # round AH: one stream per account: a new one closes the old
                acc.events.put((None, None))
            acc.events = q
            social_stream_open(acc)             # round S1: its last snapshot's hash forgotten (SOCIAL.md 3.2)
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Cache-Control", "no-cache")
        self.end_headers()
        seq, idle = 0, 0
        if hasattr(socket, "TCP_USER_TIMEOUT"):     # round HL (fork issue #6): a game gone without a close (its PC
            try:                                    # off, its link down): a keep-alive unacknowledged for 20 s ends
                self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_USER_TIMEOUT, 20000)  # the stream (Linux)
            except OSError:
                pass
        try:
            self.wfile.write(b": hello\n\n")
            self.wfile.flush()
            while not STOP.is_set():
                try:
                    kind, data = q.get(timeout=1)
                except queue.Empty:
                    if self.peer_gone():        # round HL (fork issue #6): the game closed (its end of the stream)
                        break
                    idle += 1
                    if idle < KEEPALIVE:
                        continue
                    idle = 0
                    with LOCK:
                        live = access_account(token) is acc
                    if not live:                # round H5: the access token ran out or was revoked: the game
                        break                   # reconnects, gets 401, and refreshes (or is signed out)
                    self.wfile.write(b": keep-alive\n\n")
                    self.wfile.flush()
                    continue
                if kind is None:                # round H5: revoked (auth.revoked went first)
                    break
                seq += 1
                self.wfile.write(f"event: {kind}\nid: {seq}\ndata: {json.dumps(data)}\n\n".encode())
                self.wfile.flush()
        except OSError:
            pass
        finally:
            with LOCK:
                if acc.events is q:
                    acc.events = None
                    acc.seen = time.monotonic()     # round HL (fork issue #6): absent from here

    def peer_gone(self):
        """Round HL (fork issue #6): the game closed its end of the event stream (it never sends on it): an EOF or a
        reset, seen within a second instead of at the next keep-alive's failed write."""
        try:
            ready, _, _ = select.select([self.connection], [], [], 0)
            return bool(ready) and not self.connection.recv(1, socket.MSG_PEEK)
        except (OSError, ValueError):
            return True

    def do_GET(self):
        self.handle_call("GET")

    def do_POST(self):
        self.handle_call("POST")

    def do_PUT(self):
        self.handle_call("PUT")

    def do_PATCH(self):
        self.handle_call("PATCH")

    def do_DELETE(self):
        self.handle_call("DELETE")


# ---- round LB2 (fork issue #20): the website's internal API (docs/online/WEB.md 3.5 H2-H6; HUB.md section 40) -----
# JSON over HTTP on a Unix socket (--internal-sock; on the alpha VPS /srv/ssx3/web/sock/internal.sock: group ssx3web,
# 0660), for the website's server only (Caddy never routes it). Every request carries the bearer secret the hub read
# at its start (SSX3_INTERNAL_SECRET: a NAME=value line on its standard input, beside Discord's values; never an
# environment or a file the ssx3 uid reads); with no secret, or a short one, the socket stays off. Writes run only
# with --internal-writes (D-WEB9: off on the alpha until P12's launcher) and carry X-Actor (a hub account id) and
# X-Reason (percent-encoded), logged with the action. The replies come from the hub's own functions: the records'
# (boards_json, board_json, bests_json, and the race reads below, all through rider_shown), the admin verbs'
# (account_kick, account_ban, ..., invite_make, maintenance_set, Records.moderate) and the name check (name_verdict):
# one implementation of each rule. The server is its own (InternalServer: a thread a connection, 16 at once), apart
# from the public API's connection cap and rate limits; a request is read before the hub's LOCK is taken and answered
# after it is released. The hub checks the caller (the secret) only: owner, moderator and admin are the website's.

INTERNAL = {"secret": b"", "writes": False, "started": 0.0, "path": ""}
INTERNAL_KEY = "SSX3_INTERNAL_SECRET"
INTERNAL_BODY_MAX = 64 * 1024
INTERNAL_CONNS = 16
CRASH_ID_RE = re.compile(r"[0-9]{8}-[0-9]{6}_acc([0-9]{1,12})_[0-9]{1,4}")
RUN_KEY_RE = re.compile(r"[A-Za-z0-9_.-]{1,96}")
MOD_TARGET_RE = re.compile(r"run (\d+)$|account (\d+), (?:board (\S+)|every board)$")
NAME_WORDS = {"name_invalid": "invalid", "name_reserved": "reserved", "name_taken": "taken",
              "name_cooldown": "cooldown"}


def json_etag(obj):
    """A reply's ETag (strong, quoted): the records' reads on both APIs, and the internal API's race reads."""
    return '"' + hashlib.sha256(json.dumps(obj, sort_keys=True).encode()).hexdigest()[:32] + '"'


def cursor_make(*vals):
    """A keyset list's `next`: opaque to the caller (the last item's sort key, base64url)."""
    return base64.urlsafe_b64encode(json.dumps(list(vals), separators=(",", ":")).encode()).decode().rstrip("=")


def cursor_read(text, kinds):
    """`after=`: a `next` cursor_make gave, its values of the types KINDS. @return the values, or raises 400"""
    try:
        if len(text) > 200:
            raise ValueError
        v = json.loads(base64.urlsafe_b64decode(text + "=" * (-len(text) % 4)))
        if not isinstance(v, list) or len(v) != len(kinds) or any(
                isinstance(x, bool) or not isinstance(x, k) or (isinstance(x, str) and len(x) > 120)
                or (isinstance(x, (int, float)) and not -2 ** 53 <= x <= 2 ** 53) for x, k in zip(v, kinds)):
            raise ValueError            # (a number past 2**53, inf or NaN: SQLite's limits)
        return v
    except (ValueError, TypeError, RecursionError):     # (binascii.Error, UnicodeDecodeError: ValueErrors)
        raise Fail(400, "bad_request", "after: the `next` a page of this list gave.")


class Query:
    """A request's query string: the first value of each key, and the checks of its numbers and ids (400)."""

    def __init__(self, text):
        self.q = urllib.parse.parse_qs(text, keep_blank_values=True)

    def get(self, k):
        return self.q.get(k, [""])[0]

    def number(self, k, default, lo, hi):
        v = self.get(k)
        if v == "":
            return default
        if not re.fullmatch(r"-?[0-9]{1,15}", v) or not lo <= int(v) <= hi:
            raise Fail(400, "bad_request", f"{k}: a whole number from {lo} to {hi}.")
        return int(v)

    def account(self, k):
        v = self.get(k)
        return ident(v, k) if v != "" else None


def ident(text, what):
    """An account id in a path or a query: digits. @return int, or raises 400"""
    if not re.fullmatch(r"[0-9]{1,12}", text):
        raise Fail(400, "bad_request", f"{what}: an account id (digits).")
    return int(text)


def body_fields(body, fields, required=()):
    """A write's body: only the FIELDS ({name: type}; any other is 400), each of its type, the REQUIRED ones there."""
    for k, v in body.items():
        if k not in fields:
            raise Fail(400, "bad_request", f"Unknown field {k[:40]!r}.")
        if isinstance(v, bool) != (fields[k] is bool) or not isinstance(v, fields[k]):
            raise Fail(400, "bad_request", f"Bad field {k}.")
    for k in required:
        if k not in body:
            raise Fail(400, "bad_request", f"Field {k} is required.")


def internal_authorized(header):
    """The bearer secret (hmac.compare_digest): a missing and a wrong one are the same 401."""
    given = header[7:].encode("latin-1", "replace") if header.startswith("Bearer ") else b""
    return bool(INTERNAL["secret"]) and hmac.compare_digest(given, INTERNAL["secret"])


def internal_writer(headers):
    """A write's caller (HUB.md 40.2): writes on (--internal-writes), X-Actor (a hub account id), X-Reason
    (percent-encoded UTF-8, 1-200 characters, no control characters), X-Request-Id (optional). @return {actor,
    reason, rid}, or raises 403 writes_off / 400"""
    if not INTERNAL["writes"]:
        raise Fail(403, "writes_off", "Writes are off on this hub.")
    actor, reason, rid = headers.get("X-Actor"), headers.get("X-Reason"), headers.get("X-Request-Id")
    if not actor or not reason:
        raise Fail(400, "actor_required", "A write needs X-Actor and X-Reason.")
    if not re.fullmatch(r"[0-9]{1,12}", actor):
        raise Fail(400, "bad_request", "X-Actor: a hub account id (digits).")
    try:
        text = urllib.parse.unquote(reason, errors="strict") if reason.isascii() else ""
    except UnicodeDecodeError:
        text = ""
    if not 1 <= len(text) <= 200 or not text.strip() or any(unicodedata.category(c) == "Cc" for c in text):
        raise Fail(400, "bad_request", "X-Reason: percent-encoded UTF-8, 1-200 characters, no control characters.")
    if rid is not None and not re.fullmatch(r"[A-Za-z0-9-]{1,64}", rid):
        raise Fail(400, "bad_request", "X-Request-Id: 1-64 of A-Z, a-z, 0-9 and -.")
    return {"actor": actor, "reason": text, "rid": rid or ""}


def internal_did(method, path, who, what):
    """A write's log line: what it did, by whom (X-Actor), why (X-Reason) and the request id."""
    log(f"internal: {method} {path[:80]}: {what}; actor {who['actor']}"
        + (f", request {who['rid']}" if who["rid"] else "") + f", reason {who['reason']!r}")


# ---- the replies' shapes (HUB.md section 40.4) ----

def account_json(acc, detail=False, discord=False):
    """An account as the internal API gives it. DETAIL: its devices' sign-ins (families: never a hash). DISCORD: its
    Discord id and name (the admin's list and the data export only)."""
    now = time.time()
    until = acc.name_changed + ARGS.name_cooldown if acc.name_set and acc.name_changed else 0
    out = {"id": acc.id, "name": acc.name if acc.name_set else "", "name_set": acc.name_set,
           "provider": acc.provider, "created_at": iso(acc.created), "invite": acc.invite, "banned": bool(acc.banned),
           "ban_reason": acc.banned, "lobby": acc.lobby.code if acc.lobby else None,
           "racing": acc.race is not None and acc.race.state == "racing", "signed_in": acc.events is not None,
           "build": acc.build, "build_label": build_label(acc.build) if acc.build else "",
           "name_changed_at": iso(acc.name_changed), "name_cooldown_until": iso(until) if until > now else None}
    if discord:
        out.update(discord_id=acc.discord_id, discord_name=acc.discord_name)
    if detail:
        # round RD: the Riders list in rank order, with the characters' names (the website's profile; WEB.md 3.x)
        out["riders"] = [{"character": ch, "name": NAMES[ch]} for ch in acc.riders if 0 <= ch < len(NAMES)]
        out["families"] = [{"id": f.id, "device": f.device, "created_at": iso(f.created), "last_used_at": iso(f.used),
                            "expires_at": iso(f.expires)}
                           for f in sorted(S.families.values(), key=lambda f: (f.created, f.id))
                           if f.acc is acc and not f.revoked and f.expires > now]
    return out


def game_of(pack):
    """Round TO: a track's source game as the API names it: "ssx3" (pack -1), "ssx", "tricky", else "custom"."""
    return "ssx3" if pack is None or pack < 0 else PACK_GAME_OF.get(pack, "custom")


def track_json(row):
    """A recorded race's track: SSX 3's location, code and title (the board catalogue's), its type and peak. Round
    TO: `game` (ssx3, tricky, ssx) and `engine`; a Track Packs track's location is 22, its code "", its type "" and
    its peak None, its title the catalogue's when it raced."""
    loc, pack, typ = row["location"], row["pack"], row["type"] or ""
    ssx3 = pack == -1 and isinstance(loc, int) and 0 <= loc < len(LOCATION_CODES)
    c = next((c for c in COURSES if ssx3 and c.location == loc and c.type == typ), None)
    title = (c.title if c is not None and c.title else COURSE_TITLES[loc]) if ssx3 else (row["title"] or "")
    return {"pack": pack, "location": loc, "code": LOCATION_CODES[loc] if ssx3 else "", "title": title,
            "type": typ if typ in TYPES and typ != "pack" else "", "peak": c.peak if c is not None else None,
            "game": game_of(pack), "engine": "" if pack is None or pack < 0 else (row["engine"] or "")}


def race_rider_json(r, heats=None, runs=None):
    """A recorded race's rider, AI and DNF too: `name` and `deleted` through rider_shown (as the boards), and
    `name_at_time`, the name it raced under ("Deleted rider" for a deleted account). HEATS / RUNS (one race's read):
    its heats, and its runs on the board (removed ones left out)."""
    ch = r["character"] if r["character"] is not None else -1
    if r["account_id"] is None:
        name = then = r["name_at_time"] or "AI rider"
        deleted = False
    else:
        name, deleted = rider_shown(r["account_id"], r["name_at_time"])
        then = DELETED_RIDER if deleted else (r["name_at_time"] or name)
    out = {"slot": r["slot"], "ai": r["account_id"] is None, "name": name, "name_at_time": then, "deleted": deleted,
           "character": ch, "character_name": NAMES[ch] if 0 <= ch < len(NAMES) else "", "place": r["place"],
           "finished": bool(r["finished"]), "dnf": bool(r["dnf"]), "auto": bool(r["auto"]), "time_ms": r["time_ms"],
           "score": r["score"], "match_total": r["match_total"]}
    if heats is not None:
        out["heats"] = [{"heat": h["heat"], "place": h["place"], "value": h["value"], "dnf": bool(h["dnf"]),
                         "auto": h["auto"] == 1} for h in heats if h["slot"] == r["slot"]]
    if runs is not None:
        out["runs"] = [{"run_id": x["id"], "heat": x["heat"], "value": x["value"]} for x in runs
                       if x["slot"] == r["slot"] and x["removed_at"] is None]
    return out


def race_json(row, riders, detail=None):
    """A recorded race (the races table's row) and its RIDERS. DETAIL ((heats, runs): one race's read) adds the rules,
    why it has no board, and each rider's heats and runs."""
    ev, b = row["event"] or "", row["build"] or ""
    out = {"run_key": row["run_key"], "started_at": iso(row["started_at"]), "ended_at": iso(row["ended_at"]),
           "outcome": row["outcome"], "track": track_json(row), "event": ev, "event_name": EVENT_NAMES.get(ev, ev),
           "format": row["format"] or "", "from_lobby": bool(row["from_lobby"]), "humans": row["humans"],
           "ai": row["ai"], "heats": row["heats"], "build": b, "build_label": build_label(b) if b else "",
           "epoch": row["epoch"], "board": row["board"] or None}
    if detail is None:
        out["riders"] = [race_rider_json(x) for x in riders]
        return out
    try:
        rules = json.loads(row["rules_json"] or "{}")
    except ValueError:
        rules = {}
    out.update(rules=rules, board_why=row["board_why"] or "",
               riders=[race_rider_json(x, detail[0], detail[1]) for x in riders])
    return out


def run_admin_json(r):
    """One run as the moderation reads it: the admin's row (account id, name_at_time, `removed`), its board, and
    whether it is the account's best there now (and that best's rank)."""
    out = row_json(r, admin=True)
    b = BOARDS.get(r["board"], {})
    best = r["removed_at"] is None and RECORDS.best_id(r["board"], r["epoch"], r["account_id"]) == r["id"]
    out.update(board=r["board"], board_name=b.get("name", r["board"]), kind=b.get("kind", ""), best=best,
               rank=RECORDS.rank_of(r["board"], r["epoch"], r["sv"]) if best else None,
               game=b.get("game", "ssx3"))      # (round TO: the board's game)
    return out


def mod_json(m):
    """A moderation log entry, its target also as fields (run_id; account_id and board, "all" for every board)."""
    t = MOD_TARGET_RE.match(m["target"])
    return {"id": m["id"], "at": iso(m["at"]), "actor": m["actor"], "action": m["action"], "target": m["target"],
            "reason": m["reason"], "runs": m["runs"],
            "run_id": int(t.group(1)) if t and t.group(1) else None,
            "account_id": int(t.group(2)) if t and t.group(2) else None,
            "board": (t.group(3) or "all") if t and t.group(2) else None}


def crash_json(name, text=False):
    """A crash report of --crash-dir (its file's stem NAME): who, when, its kind and build; TEXT: the whole text."""
    path = os.path.join(ARGS.crash_dir, name + ".txt")
    st = os.stat(path)
    with open(path, "rb") as f:
        data = f.read(CRASH_MAX + 4096 if text else 600)
    head = data.decode("utf-8", "replace").split("\n", 1)[0]
    m = re.search(r"kind ([a-z0-9_-]*), build (\S*), data", head)
    aid = int(CRASH_ID_RE.fullmatch(name).group(1))
    who, deleted = rider_shown(aid, "")
    out = {"id": name, "account_id": aid, "name": who, "deleted": deleted, "received_at": iso(st.st_mtime),
           "size": st.st_size, "kind": m.group(1) if m else "", "build": m.group(2).rstrip(",") if m else ""}
    if text:
        out["text"] = data.decode("utf-8", "replace")
    return out


def crash_names(account_id=None):
    """--crash-dir's reports (their stems), newest first."""
    names = [f[:-4] for f in os.listdir(ARGS.crash_dir) if f.endswith(".txt") and CRASH_ID_RE.fullmatch(f[:-4])]
    if account_id is not None:
        names = [n for n in names if int(CRASH_ID_RE.fullmatch(n).group(1)) == account_id]
    return sorted(names, reverse=True)


def live_race_json(r):
    t = r.track
    loc, pack = int(t.get("location", 0)), int(t.get("pack", -1))
    return {"id": r.id, "run_key": r.run_key, "port": r.port, "state": r.state, "started_at": iso(r.started),
            "event": r.event, "event_name": EVENT_NAMES.get(r.event, r.event), "format": r.rules.get("format", ""),
            "track": {"pack": pack, "location": loc, "title": str(t.get("title", "")),
                      "code": LOCATION_CODES[loc] if pack == -1 and 0 <= loc < len(LOCATION_CODES) else "",
                      "game": game_of(pack), "engine": str(t.get("engine", "")) if pack >= 0 else ""},   # (round TO)
            "riders": [{"slot": i, "id": a.id, "name": a.name} for i, a in enumerate(r.humans)], "ai": r.ai,
            "lobby": r.lobby.code if r.lobby else None, "board": r.board, "ended_by_host": r.ended}


def export_json(acc):
    """GET /i/v1/accounts/{id}/export: everything the hub holds about ACC (its data export): the account (Discord's
    id and name, the Riders list and looks, its sign-ins; never a token or a hash), the invite it used, its runs
    (removed ones too), its races, its crash reports."""
    runs, rides = RECORDS.account_data(acc.id) if RECORDS is not None else ([], [])
    inv = next(({"note": i["note"], "used_at": iso(i["used_at"])} for i in S.invites.values()
                if i["used_by"] == acc.id), None)
    out = {"generated_at": iso(time.time()),
           "account": dict(account_json(acc, detail=True, discord=True), riders=acc.riders, looks=acc.looks),
           "invite": inv,
           "runs": [{"run_id": r["id"], "board": r["board"], "board_name": BOARDS.get(r["board"], {}).get("name", ""),
                     "epoch": r["epoch"], "value": r["value"], "kind": BOARDS.get(r["board"], {}).get("kind", ""),
                     "character": r["character"], "name_at_time": r["name_at_time"], "at": iso(r["at"]),
                     "run_key": r["run_key"], "heat": r["heat"], "build": r["build"] or "",
                     "removed": None if r["removed_at"] is None else {"at": iso(r["removed_at"]),
                                                                       "reason": r["removed_reason"]}}
                    for r in runs],
           "races": [dict(race_rider_json(x), run_key=x["run_key"],
                          started_at=iso(race["started_at"]) if race else None,
                          outcome=race["outcome"] if race else "", event=race["event"] if race else "",
                          track=track_json(race) if race else None) for x, race in rides],
           "crash_reports": [crash_json(n, text=True) for n in crash_names(acc.id)] if ARGS.crash_dir else []}
    # round R1 (RANKED.md 7.4): its level, every XP event, its unlocks and its profile prefs
    xp, events, unlocks = 0, [], []
    if RECORDS is not None:
        with RECORDS.mu:
            xp = xp_total(RECORDS.db, acc.id)
            events = [{"at": iso(e["at"]), "run_key": e["run_key"], "heat": e["heat"], "reason": e["reason"],
                       "xp": e["xp"], "rules": e["rules"], "source": e["source"], "voided": bool(e["voided"])}
                      for e in RECORDS.db.execute("SELECT * FROM xp_events WHERE account_id = ? ORDER BY at, id",
                                                  (acc.id,))]
            unlocks = [{"kind": u["kind"], "id": u["id"], "at": iso(u["at"])}
                       for u in RECORDS.db.execute("SELECT * FROM unlocks WHERE account_id = ? ORDER BY at, kind, id",
                                                   (acc.id,))]
    ratings, revents = [], []                   # round R2 (RANKED.md 7.4): its ranks and rating events
    if RECORDS is not None:
        with RECORDS.mu:
            ratings = [{k: (iso(r[k]) if k.endswith("_at") else r[k]) for k in r.keys() if k != "account_id"}
                       for r in RECORDS.db.execute("SELECT * FROM ratings WHERE account_id = ? ORDER BY season, "
                                                   "ladder", (acc.id,))]
            revents = [{k: (iso(r[k]) if k == "at" else r[k]) for k in r.keys() if k not in ("id", "account_id")}
                       for r in RECORDS.db.execute("SELECT * FROM rating_events WHERE account_id = ? ORDER BY at, id",
                                                   (acc.id,))]
    out.update(level={"level": level_of(xp)[0], "xp": xp}, xp_events=events, unlocks=unlocks, prefs=prefs_of(acc),
               ratings=ratings, rating_events=revents)
    with LOCK:
        out["social"] = social_export(acc)      # round S1 (SOCIAL.md 7.6): friends, requests, blocks, declines, prefs
    return {"export": out}


def internal_status():
    """GET /i/v1/status: /v1/status's payload, the builds and data accepted, maintenance, the race cap, uptime."""
    builds = [] if ARGS.builds in ("", "*") else ARGS.builds.split(",")
    return {"status": status_json(), "internal_writes": INTERNAL["writes"], "alpha": bool(ARGS.alpha),
            "builds": [{"id": b, "label": build_label(b)} for b in builds], "builds_any": not builds,
            "data": [] if ARGS.data in ("", "*") else ARGS.data.split(","),
            "maintenance": {"on": bool(S.maintenance), "message": S.maintenance}, "max_races": S.max_races,
            "races_live": len(live_races()), "accounts": len(S.accounts),
            # round S1 (SOCIAL.md 3.3, Q-S13): the site's "riders online" (its /status and home page) leaves Appear
            # offline riders out, as /v1/status's online.riders does (each account's own signed_in stays true)
            "signed_in": sum(a.events is not None and not appear_offline(a) for a in S.accounts.values()),
            "lobbies": len(S.lobbies),
            "searching": len(S.queue), "invites_unused": sum(not i["used_by"] for i in S.invites.values()),
            "records": {"on": RECORDS is not None, "epoch": RECORDS.epoch if RECORDS is not None else None},
            "crash_reports": bool(ARGS.crash_dir), "started_at": iso(INTERNAL["started"]),
            "uptime_s": int(time.time() - INTERNAL["started"]) if INTERNAL["started"] else 0}


def name_answer(fail):
    """name_verdict's answer in the internal API's words: (word, extra): free, invalid, reserved, taken (with
    suggestions), cooldown (with until); a test account's name: not_allowed."""
    if fail is None:
        return "free", {}
    word, extra = NAME_WORDS.get(fail.word, fail.word), dict(fail.extra)
    if word == "cooldown":
        extra["until"] = iso(fail.until)
    return word, extra


# ---- the routes (HUB.md section 40.5) ----

def acc_of(text):
    """The account of a path's id (under LOCK). @return Account, or raises 400 / 404"""
    acc = S.accounts.get(ident(text, "account"))
    if acc is None:
        raise Fail(404, "not_found", "No such account.")
    return acc


def records_on():
    if RECORDS is None:
        raise Fail(503, "records_off", "The records are off on this service.")


def internal_reads(r, q, tagged):
    """The GET calls; R: the path after /i/v1. @return (status, object, headers), or None (no such call)"""
    ok = (lambda obj: (200, obj, {"Cache-Control": "no-store"}))
    if r == ["status"]:
        with LOCK:
            return ok(internal_status())
    if r == ["accounts"]:
        limit, text = q.number("limit", 50, 1, 100), q.get("query").strip().lower()[:64]
        after = cursor_read(q.get("after"), (int,))[0] if q.get("after") else 0
        with LOCK:
            accs = sorted((a for a in S.accounts.values() if a.id > after and (
                not text or text in a.name.lower() or text in a.discord_name.lower()
                or text in (str(a.id), a.discord_id))), key=lambda a: a.id)
            return ok({"items": [account_json(a, discord=True) for a in accs[:limit]],
                       "next": cursor_make(accs[limit - 1].id) if len(accs) > limit else None})
    if len(r) == 3 and r[:2] == ["accounts", "by-discord"]:
        if not re.fullmatch(r"[0-9]{1,25}", r[2]):
            raise Fail(400, "bad_request", "A Discord id is digits.")
        with LOCK:
            acc = S.identities.get(digest("discord:" + r[2])) or next(
                (a for a in S.accounts.values() if a.discord_id == r[2]), None)
            if acc is not None and acc.id in S.accounts:
                return ok({"status": "banned" if acc.banned or r[2] in S.bans else "ok", "id": acc.id})
            return ok({"status": "banned" if r[2] in S.bans else "none"})
    if len(r) == 3 and r[:2] == ["accounts", "by-name"]:
        with LOCK:
            acc = name_owner(r[2][:64])         # (the name-taken check's: case-insensitive)
            if acc is None:
                return ok({"status": "none"})
            return ok({"status": "banned" if acc.banned else "ok", "id": acc.id, "name": acc.name})
    if len(r) == 2 and r[0] == "accounts":
        with LOCK:
            return ok({"account": account_json(acc_of(r[1]), detail=True)})
    if len(r) == 3 and r[0] == "accounts" and r[2] == "profile":
        records_on()                            # round R1 (RANKED.md 6.2): the profile as VIEWER sees it; the rider's
        with LOCK:                              # own (viewer = its id) with the private part, as /v1/me/profile
            acc = acc_of(r[1])
        viewer = q.account("viewer")
        return tagged(profile_json(acc, viewer, private=viewer == acc.id, season=q.get("season")[:32] or None))
    if len(r) == 2 and r[0] == "ranked":
        records_on()                            # round R2 (RANKED.md 6.2): the ladder as the website shows it
        page, limit = q.number("page", 1, 1, 100000), q.number("limit", 50, 1, 100)
        viewer = q.account("viewer")
        return tagged(ranked_ladder_json(r[1], q.get("season")[:32] or None, viewer, page, limit,
                                         viewer if q.get("around") == "me" else None))
    if len(r) == 3 and r[0] == "accounts" and r[2] == "records":
        records_on()
        aid = ident(r[1], "account")
        return tagged(bests_json(aid, records_epoch(q.get("epoch"))))
    if len(r) == 3 and r[0] == "accounts" and r[2] == "export":
        with LOCK:
            return ok(export_json(acc_of(r[1])))
    if len(r) == 2 and r[0] == "names":
        aid = q.account("account")
        with LOCK:
            acc = S.accounts.get(aid) if aid is not None else None
            if aid is not None and acc is None:
                raise Fail(404, "not_found", "No such account.")
            fail = name_verdict(r[1][:64], acc, renaming=acc is not None)
            word, extra = name_answer(fail)
            return ok(dict(extra, name=r[1][:64], status=word, message=fail.message if fail else ""))
    if r == ["invites"]:
        with LOCK:
            items = []
            for i in sorted(S.invites.values(), key=lambda x: (x["created"], x["note"])):
                user = None
                if i["used_by"]:
                    a = S.accounts.get(i["used_by"])
                    user = {"id": i["used_by"], "name": a.name if a else DELETED_RIDER, "deleted": a is None}
                items.append({"note": i["note"], "created_at": iso(i["created"]), "used": bool(i["used_by"]),
                              "used_at": iso(i["used_at"]), "used_by": user})
            return ok({"items": items})
    if r == ["races", "live"]:
        with LOCK:
            return ok({"items": [live_race_json(x) for x in sorted(live_races(), key=lambda x: x.id)]})
    if r == ["races"]:
        records_on()
        limit, account = q.number("limit", 50, 1, 100), q.account("account")
        track, event, outcome = q.get("track").upper(), q.get("event"), q.get("outcome") or "results"
        board = q.get("board")                  # round TO: the races on a board (a Track Packs track has no code)
        if track and track not in LOCATION_CODES:
            raise Fail(400, "bad_request", "track: a location code (ARA1 .. EBC3).")
        if board and board not in BOARDS:
            raise Fail(404, "not_found", "No such board.")
        if event and event not in EVENT_NAMES:
            raise Fail(400, "bad_request", "event: " + ", ".join(EVENT_NAMES) + ".")
        if outcome not in ("results", "all"):
            raise Fail(400, "bad_request", "outcome: results or all.")
        after = cursor_read(q.get("after"), ((int, float), str)) if q.get("after") else None
        rows = RECORDS.race_page(account, LOCATION_CODES.index(track) if track else None, event or None,
                                 ("finished", "ended") if outcome == "results" else None, after, limit, board or None)
        riders = RECORDS.race_riders([x["run_key"] for x in rows[:limit]])
        last = rows[limit - 1] if len(rows) > limit else None
        return ok({"items": [race_json(x, riders[x["run_key"]]) for x in rows[:limit]],
                   "next": cursor_make(last["started_at"], last["run_key"]) if last is not None else None})
    if len(r) == 2 and r[0] == "races":
        records_on()
        row = RECORDS.race_one(r[1]) if RUN_KEY_RE.fullmatch(r[1]) else None
        if row is None:
            raise Fail(404, "not_found", "No such race.")
        return tagged({"race": race_json(row, RECORDS.race_riders([r[1]])[r[1]], RECORDS.race_detail(r[1]))})
    if r == ["records"] or (len(r) == 2 and r[0] == "records"):
        records_on()                            # (the API v1's reads: the same functions, LEADERBOARDS.md 9)
        epoch = records_epoch(q.get("epoch"))
        if r == ["records"]:
            return tagged(boards_json(epoch, records_top(q.get("top"))))      # (round WLB: top=)
        if r[1] not in BOARDS:
            raise Fail(404, "not_found", "No such board.")
        offset, limit = records_paging(q.get)
        return tagged(board_json(r[1], epoch, offset, limit, q.account("viewer"), q.account("around")))
    if r == ["runs"]:
        records_on()
        limit, account, board, epoch = q.number("limit", 50, 1, 100), q.account("account"), q.get("board"), \
            q.get("epoch")
        if board and board not in BOARDS:
            raise Fail(404, "not_found", "No such board.")
        if epoch and not RECORDS.epoch_ok(epoch):
            raise Fail(404, "not_found", "No such epoch.")
        removed = {"": None, "true": True, "false": False}.get(q.get("removed"), "?")
        if removed == "?":
            raise Fail(400, "bad_request", "removed: true or false.")
        before = cursor_read(q.get("after"), (int,))[0] if q.get("after") else None
        rows = RECORDS.run_page(account, board or None, epoch or None, removed, before, limit)
        return ok({"items": [run_admin_json(x) for x in rows[:limit]],
                   "next": cursor_make(rows[limit - 1]["id"]) if len(rows) > limit else None})
    if r == ["runs", "log"]:
        records_on()
        limit = q.number("limit", 50, 1, 100)
        rows = RECORDS.mod_page(cursor_read(q.get("after"), (int,))[0] if q.get("after") else None, limit)
        return ok({"items": [mod_json(x) for x in rows[:limit]],
                   "next": cursor_make(rows[limit - 1]["id"]) if len(rows) > limit else None})
    if len(r) == 2 and r[0] == "runs":
        records_on()
        row = RECORDS.run_one(int(r[1])) if re.fullmatch(r"[0-9]{1,15}", r[1]) else None
        if row is None:
            raise Fail(404, "not_found", "No such run.")
        return ok({"run": run_admin_json(row)})
    if r == ["crashes"] or (len(r) == 2 and r[0] == "crashes"):
        if not ARGS.crash_dir:
            raise Fail(404, "not_found", "Crash reports are off on this service.")
        if len(r) == 2:
            if not CRASH_ID_RE.fullmatch(r[1]) or not os.path.isfile(os.path.join(ARGS.crash_dir, r[1] + ".txt")):
                raise Fail(404, "not_found", "No such crash report.")
            return ok({"crash": crash_json(r[1], text=True)})
        limit = q.number("limit", 50, 1, 100)
        after = cursor_read(q.get("after"), (str,))[0] if q.get("after") else None
        names = [n for n in crash_names() if after is None or n < after]
        return ok({"items": [crash_json(n) for n in names[:limit]],
                   "next": cursor_make(names[limit - 1]) if len(names) > limit else None})
    return None


def internal_writes(method, r, body, who, path):
    """The writes (with --internal-writes; WHO: internal_writer's caller); R: the path after /i/v1. Idempotent where
    it fits: each answers the object's new state and "changed". @return (status, object, headers), or None"""
    ok = (lambda obj: (200, obj, {"Cache-Control": "no-store"}))
    if len(r) == 3 and r[0] == "accounts" and r[2] == "profile-prefs" and method == "PUT":
        with LOCK:                              # round R1 (RANKED.md 6.2, 6.5): the website's /account choice
            acc = acc_of(r[1])
            prefs, changed = prefs_set(acc, body)
            internal_did(method, path, who, f"account {acc.id} profile prefs: {', '.join(sorted(body)) or 'none'}"
                         if changed else "no change")
            return ok({"prefs": prefs, "changed": changed})
    if len(r) == 3 and r[0] == "races" and r[2] == "void" and method == "POST":
        records_on()                            # round R2 (RANKED.md 7.5): void a match (or one rider's XP), or undo
        body_fields(body, {"account": int, "undo": bool})
        with LOCK:
            v, changed, season = ranked_void(r[1][:96], int(body.get("account") or 0), f"web:{who['actor']}",
                                             who["reason"], undo=bool(body.get("undo")))
            internal_did(method, path, who, f"race {r[1][:96]} {'unvoid' if body.get('undo') else 'void'}"
                         + (f" (account {body['account']}'s XP)" if body.get("account") else "")
                         if changed else "no change")
        return ok({"void": v, "changed": changed, "replayed": season})
    if len(r) == 3 and r[0] == "accounts" and r[2] == "name" and method == "PUT":
        body_fields(body, {"name": str, "force": bool}, ("name",))
        name, force = body["name"], body.get("force", False)
        with LOCK:
            acc = acc_of(r[1])
            if acc.name_set and acc.name == name:
                return ok({"account": account_json(acc, detail=True), "changed": False})
            fail = name_verdict(name, acc, renaming=True, force=force)
            if fail is not None:
                word, extra = name_answer(fail)
                raise Fail(400 if word == "invalid" else 409, word, fail.message, extra)
            old = acc.name
            name_take(acc, name, cooldown=not force)
            internal_did(method, path, who,
                         f"account {acc.id} renamed {old!r} -> {name!r}" + (" (forced)" if force else ""))
            return ok({"account": account_json(acc, detail=True), "changed": True})
    if len(r) == 3 and r[0] == "accounts" and r[2] in ("kick", "ban", "unban", "revoke", "delete") and method == "POST":
        body_fields(body, {})
        verb = r[2]
        with LOCK:
            if verb in ("ban", "unban") and r[1].startswith("discord:"):
                did = r[1][8:]
                if not re.fullmatch(r"[0-9]{1,25}", did):
                    raise Fail(400, "bad_request", "discord:ID: digits.")
                acc = S.identities.get(digest("discord:" + did))
                if acc is None or acc.id not in S.accounts:     # a Discord id with no account (yet)
                    changed = discord_ban(did, who["reason"], on=verb == "ban")
                    internal_did(method, path, who, f"Discord id {did} {verb}ned" if changed else "no change")
                    return ok({"discord_id": did, "status": "banned" if did in S.bans else "none",
                               "changed": changed})
            else:
                acc = acc_of(r[1])
            if verb == "delete":
                account_delete(acc)
                internal_did(method, path, who, f"account {acc.id} deleted")
                return ok({"id": acc.id, "account": None, "changed": True})
            changed = {"kick": account_kick, "revoke": account_revoke, "unban": account_unban,
                       "ban": lambda a: account_ban(a, who["reason"])}[verb](acc)
            internal_did(method, path, who, f"account {acc.id}: {verb}" + ("" if changed else " (no change)"))
            return ok({"account": account_json(acc, detail=True), "changed": changed})
    if len(r) == 4 and r[0] == "accounts" and r[2] == "families" and method == "DELETE":
        body_fields(body, {})
        with LOCK:
            acc = acc_of(r[1])
            fam = S.families.get(r[3])
            if fam is None or fam.acc is not acc:
                raise Fail(404, "not_found", "No such sign-in on that account.")
            changed = not fam.revoked
            revoke_family(fam, "signed out from the website")
            save_state()
            internal_did(method, path, who, f"account {acc.id}: a sign-in ended" if changed else "no change")
            return ok({"account": account_json(acc, detail=True), "changed": changed})
    if len(r) == 4 and r[0] == "accounts" and r[2] == "runs" and r[3] in ("remove", "restore") and method == "POST":
        body_fields(body, {"board": str}, ("board",))
        records_on()
        aid = ident(r[1], "account")
        if body["board"] != "all" and body["board"] not in BOARDS:
            raise Fail(404, "not_found", "No such board.")
        n = RECORDS.moderate(r[3], who["actor"], who["reason"], account_id=aid,
                             board=None if body["board"] == "all" else body["board"])
        internal_did(method, path, who, f"{r[3]}: {n} run(s) of account {aid} on {body['board']}")
        return ok({"account_id": aid, "board": body["board"], "runs": n, "changed": n > 0})
    if len(r) == 3 and r[0] == "runs" and r[2] in ("remove", "restore") and method == "POST":
        body_fields(body, {})
        records_on()
        rid = int(r[1]) if re.fullmatch(r"[0-9]{1,15}", r[1]) else None
        if rid is None or RECORDS.run_one(rid) is None:
            raise Fail(404, "not_found", "No such run.")
        n = RECORDS.moderate(r[2], who["actor"], who["reason"], run_id=rid)
        internal_did(method, path, who, f"run {rid}: {r[2]}" + ("" if n else " (no change)"))
        return ok({"run": run_admin_json(RECORDS.run_one(rid)), "changed": n > 0})
    if r == ["invites"] and method == "POST":
        body_fields(body, {"note": str})
        with LOCK:
            code, note = invite_make(body.get("note", ""))
            created = max(i["created"] for i in S.invites.values() if i["note"] == note)
        internal_did(method, path, who, f"an invite made ({note})")     # (never its code)
        return ok({"invite": {"code": code, "note": note, "created_at": iso(created)}, "changed": True})
    if len(r) == 2 and r[0] == "invites" and method == "DELETE":
        body_fields(body, {})
        with LOCK:
            n = invite_withdraw(r[1][:60])
        internal_did(method, path, who, f"{n} unused invite(s) withdrawn")
        return ok({"note": r[1][:60], "withdrawn": n, "changed": n > 0})
    if r == ["maintenance"] and method in ("PUT", "DELETE"):
        body_fields(body, {"message": str}, ("message",) if method == "PUT" else ())
        if method == "PUT" and not 1 <= len(body["message"].strip()) <= 200:
            raise Fail(400, "bad_request", "message: 1-200 characters.")
        with LOCK:
            changed = maintenance_set(body["message"] if method == "PUT" else "")
            internal_did(method, path, who, f"maintenance {'on' if S.maintenance else 'off'}"
                         + ("" if changed else " (no change)"))
            return ok({"maintenance": {"on": bool(S.maintenance), "message": S.maintenance}, "changed": changed})
    if len(r) == 3 and r[0] == "races" and r[2] == "end" and method == "POST":
        body_fields(body, {})
        with LOCK:
            if r[1] == "all":
                ended = [x.id for x in sorted(S.races.values(), key=lambda x: x.id) if x.end_by_host()]
                internal_did(method, path, who, f"races ended: {ended or 'none under way'}")
                return ok({"ended": ended, "changed": bool(ended)})
            race = S.races.get(int(r[1])) if re.fullmatch(r"[0-9]{1,9}", r[1]) else None
            if race is None:
                raise Fail(404, "not_found", "No such race.")
            changed = race.end_by_host()
            internal_did(method, path, who, f"race {race.id} ended" if changed else "no change")
            return ok({"race": live_race_json(race), "changed": changed})
    return None


def internal_route(method, path, query, body, who, etags):
    """One internal API call (HUB.md section 40). WHO: a write's caller (internal_writer), else None; ETAGS: the
    request's If-None-Match. @return (status, reply object or None, headers), or raises Fail"""
    p = [urllib.parse.unquote(x, errors="replace") for x in path.strip("/").split("/")]

    def tagged(obj):                            # the records' and a race's reads: an ETag, 304 when it matches
        tag = json_etag(obj)
        head = {"ETag": tag, "Cache-Control": "no-cache"}
        return (304, None, head) if tag in etags else (200, obj, head)
    if p[:2] == ["i", "v1"]:
        got = internal_reads(p[2:], Query(query), tagged) if method == "GET" else \
            internal_writes(method, p[2:], body, who, path)
        if got is not None:
            return got
    raise Fail(404, "not_found", f"No call {method} {path[:80]}.")


class InternalHandler(Handler):
    """The internal API's requests (round LB2): Handler's replies and its guard (a 500 and one log line for any
    exception), the bearer check, the body's limits, then internal_route. AF_UNIX gives no client address."""
    server_version = "hub_internal/1"
    timeout = 10

    def address_string(self):
        return "internal"

    def addr(self):
        return "internal"

    def log_request(self, code="-", size="-"):
        pass

    def log_error(self, fmt, *a):
        pass

    def reply(self, status, obj, headers=None):
        try:
            super().reply(status, obj, headers)
        except (BrokenPipeError, ConnectionResetError):     # (the caller left before its reply: on AF_UNIX at once)
            self.close_connection = True

    def handle_call2(self, method):
        split = urllib.parse.urlsplit(self.path)
        if not internal_authorized(self.headers.get("Authorization") or ""):
            self.close_connection = True
            return self.reply(401, {"error": "unauthorized", "message": "The internal API needs its bearer secret."})
        if self.headers.get("Transfer-Encoding"):
            self.close_connection = True
            return self.reply(411, {"error": "bad_request", "message": "Send a Content-Length."})
        try:
            n = int(self.headers.get("Content-Length") or 0)
            if n < 0:
                raise ValueError
        except ValueError:
            self.close_connection = True
            return self.reply(400, {"error": "bad_request", "message": "Bad Content-Length."})
        if n > INTERNAL_BODY_MAX:
            self.close_connection = True
            return self.reply(413, {"error": "too_large", "message": "That request is too large."})
        try:
            raw = self.rfile.read(n) if n else b""
        except OSError:
            self.close_connection = True
            return
        if len(raw) < n:
            self.close_connection = True
            return
        try:
            body = json.loads(raw) if raw.strip() else {}
            if not isinstance(body, dict):
                raise ValueError("not an object")
        except (ValueError, RecursionError):
            return self.reply(400, {"error": "bad_request", "message": "The body is not a JSON object."})
        etags = [x.strip() for x in (self.headers.get("If-None-Match") or "").split(",")]
        try:
            who = internal_writer(self.headers) if method != "GET" else None
            status, obj, head = internal_route(method, split.path, split.query, body, who, etags)
        except Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        except ValueError as e:                 # (Records.moderate's own checks)
            return self.reply(400, {"error": "bad_request", "message": str(e)[:200]}, {"Cache-Control": "no-store"})
        return self.reply(status, obj, head)


if hasattr(socketserver, "UnixStreamServer"):
    class InternalServer(socketserver.ThreadingMixIn, socketserver.UnixStreamServer):
        """The internal API's server: a thread a connection, at most INTERNAL_CONNS at once (past them a connection
        is closed at once); the socket 0660 from its bind on (its folder's setgid group: ssx3web on the alpha VPS)."""
        daemon_threads = True
        block_on_close = False                  # (the hub's exit waits for no slow caller)
        request_queue_size = INTERNAL_CONNS

        def __init__(self, path):
            self.conns = threading.BoundedSemaphore(INTERNAL_CONNS)
            super().__init__(path, InternalHandler)

        def server_bind(self):
            old = os.umask(0o117)
            try:
                super().server_bind()
            finally:
                os.umask(old)
            os.chmod(self.server_address, 0o660)

        def verify_request(self, request, client_address):
            """Round P12b: --internal-uid, before a slot or a thread (socketserver closes a refused connection)."""
            return internal_peer_ok(request)

        def process_request(self, request, client_address):
            if not self.conns.acquire(blocking=False):
                self.shutdown_request(request)
                return
            try:
                super().process_request(request, client_address)
            except Exception:
                self.conns.release()
                raise

        def process_request_thread(self, request, client_address):
            try:
                super().process_request_thread(request, client_address)
            finally:
                self.conns.release()

        def handle_error(self, request, client_address):
            """No traceback: a caller that left (a write's EPIPE, http.server's own error pages) is nothing; any
            other exception one log line, as Handler.handle_call's."""
            e = sys.exc_info()[1]
            if not isinstance(e, (BrokenPipeError, ConnectionResetError, TimeoutError)):
                log(f"internal API: {type(e).__name__}: {str(e)[:120]}")
else:
    InternalServer = None                       # (Windows' Python: no Unix sockets here; the API is the box's)


def internal_secret(where):
    """The internal API's bearer secret: the SSX3_INTERNAL_SECRET line of WHERE's NAME=value lines (a file, or "-":
    the standard input, read once with --discord-env -'s; one pair of quotes stripped). 32 printable ASCII
    characters at least (`openssl rand -hex 32`: 64). @return (bytes, "") or (b"", why the API stays off)"""
    try:
        v = env_lines(where).get(INTERNAL_KEY, "").strip()
    except (OSError, ValueError) as e:
        return b"", f"--internal-secret {where}: {e}"
    if len(v) >= 2 and v[0] == v[-1] and v[0] in "'\"":
        v = v[1:-1]
    if not v:
        return b"", f"no {INTERNAL_KEY} in {'the standard input' if where == '-' else where}"
    if len(v) < 32 or not re.fullmatch(r"[!-~]+", v):
        return b"", f"{INTERNAL_KEY} is shorter than 32 characters or not printable ASCII"
    return v.encode(), ""


def internal_start():
    """--internal-sock PATH (round LB2): the internal API's socket and its thread, when its secret was given. A stale
    socket at PATH (a hub's before) is removed; any other file there leaves the API off. @return the server, or None
    (off; the reason logged)"""
    path = ARGS.internal_sock
    secret, why = internal_secret(ARGS.internal_secret)
    if not secret:
        log(f"internal API: off ({why})")
        return None
    if InternalServer is None:
        log("internal API: off (no Unix sockets here)")
        return None
    try:
        if not stat.S_ISSOCK(os.lstat(path).st_mode):
            log(f"internal API: off ({path} exists and is not a socket)")
            return None
        os.unlink(path)
    except FileNotFoundError:
        pass
    except OSError as e:
        log(f"internal API: off ({path}: {e.strerror or e})")
        return None
    try:
        srv = InternalServer(path)
    except OSError as e:
        log(f"internal API: off (cannot listen on {path}: {e.strerror or e})")
        return None
    INTERNAL.update(secret=secret, writes=bool(ARGS.internal_writes), started=time.time(), path=path)
    gid = os.stat(path).st_gid
    try:
        import grp
        group = grp.getgrgid(gid).gr_name
    except (ImportError, KeyError):
        group = str(gid)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    peers = f"uid {','.join(map(str, ARGS.internal_uid))}" if ARGS.internal_uid else "any uid the mode lets in"
    log(f"internal API: {path} (0660, group {group}; peers: {peers}); writes {'ON' if INTERNAL['writes'] else 'off'}")
    return srv


def internal_stop(srv):
    """The internal API's end: no more requests, its socket removed."""
    srv.shutdown()
    srv.server_close()
    try:
        if stat.S_ISSOCK(os.lstat(INTERNAL["path"]).st_mode):
            os.unlink(INTERNAL["path"])
    except OSError:
        pass


# ---- round LB2: the website's test data (--fixture DIR; WEB.md 3.5 H6) and the internal API's self-test ----

FIXTURE_T0 = 1796126400                 # 2026-12-01T12:00:00Z: the fixture's clock starts here
FIXTURE_EXPIRES = 2082758400            # 2036-01-01T00:00:00Z: its sign-ins' end (past any test's date)
FIXTURE_BUILD = "0.6.0-alpha+f1x7u4e0"
FIXTURE_COOLDOWN = 4000000000           # --name-cooldown for tests of the renamed rider's cooldown (127 years)


def records_fixture(out, announce=False):
    """--fixture DIR (round LB2; WEB.md 3.5 H6): the website's test data, made through the hub's own code paths
    (Race.records_start / record_heats / finish on made-up server logs, Records.moderate, the admin verbs) on a fixed
    clock with fixed ids, so two runs give the same data and the same ETags: DIR/state/hub_state.json, DIR/state/
    results.db, DIR/crash/. No game data. HUB.md 40.7 lists what it holds; a hub on it: --state
    DIR/state/hub_state.json --crash-dir DIR/crash. @return 0"""
    global S, RECORDS, RM
    import io
    import types
    out = os.path.abspath(out)
    sd, cd = os.path.join(out, "state"), os.path.join(out, "crash")
    os.makedirs(sd, exist_ok=True)
    os.makedirs(cd, mode=0o700, exist_ok=True)
    for f in ("hub_state.json", "results.db", "results.db-wal", "results.db-shm"):
        if os.path.exists(os.path.join(sd, f)):
            os.remove(os.path.join(sd, f))
    for f in os.listdir(cd):
        if f.endswith(".txt"):
            os.remove(os.path.join(cd, f))
    tmp = tempfile.mkdtemp(prefix="ssx3_fixture_")
    clock = [float(FIXTURE_T0)]
    keep = {k: getattr(ARGS, k) for k in ("state", "alpha", "test_force_event", "builds", "data")}
    real_time, real_out, real_rm = time.time, sys.stdout, RM
    time.time = lambda: clock[0]
    sys.stdout = io.StringIO()
    S, RM = State(), RankedMem()                 # (round R4: the fixture's ranked matches read and fill their own RM)
    ARGS.state, ARGS.alpha, ARGS.test_force_event, ARGS.builds, ARGS.data = (os.path.join(sd, "hub_state.json"),
                                                                              False, None, "", "")
    try:
        def rider(name, devices=1):
            a = Account(S.next_id, name, "discord")
            S.next_id += 1
            a.discord_id, a.discord_name, a.invite = str(100000000000000000 + a.id), f"fixture_{a.id}", "fixture"
            a.created, a.name_changed = clock[0], 0.0    # (named before the cooldown: free to rename)
            a.riders = [(a.id + k) % 10 for k in range(6)]     # (each its own first pick: varied characters)
            S.accounts[a.id] = a
            S.identities[digest("discord:" + a.discord_id)] = a
            S.invites[digest(f"FIXTURE-{a.id}")] = {"note": "fixture", "created": clock[0], "used_by": a.id,
                                                    "used_at": clock[0], "discord": ""}
            for k in range(devices):
                fam = Family(a, "Discord", f"fx{a.id}{'abc'[k]}")
                fam.current, fam.expires = digest("fixture refresh " + fam.id), float(FIXTURE_EXPIRES)
                fam.created = fam.used = clock[0] + 60 * k
                S.families[fam.id] = fam
                S.refresh[fam.current] = fam
            clock[0] += 60
            return a

        def ride(humans, loc, rows, mode=0, rules=None, text="", minutes=4, track=None, ranked=""):
            """One race through the hub's code: ROWS (slot, place, ticks or points, finished; humans first, then AI
            riders); TEXT: more server lines (a match's heats). The characters: the hub's own picks (Race.chars,
            Race.ai_chars), as a race server's log says them. TRACK (round TO): a Track Packs track instead. RANKED
            (round R4): a ranked match's ladder (no lobby: Quick Match's rules), rated at its end as live."""
            lobby = None if ranked else types.SimpleNamespace(code="FIXTUR", host=humans[0],
                                                              settings={"empty_slots": 0})
            r = Race(humans, track or {"pack": -1, "location": loc, "engine": "", "title": COURSE_TITLES[loc],
                                       "mode": mode}, lobby, rules, ranked)
            r.seed = 2 * r.id + 1                # (fixed: the AI riders' characters the same each time)
            r.ai_chars = assign_ai(r.chars, r.ai, r.seed)
            r.run_key = f"race{r.id}_{r.port}_" + time.strftime("%Y%m%d-%H%M%S", time.gmtime(clock[0]))
            r.dir = os.path.join(tmp, r.run_key)
            os.makedirs(r.dir)
            r.log_path = os.path.join(r.dir, "server.log")
            log_text = f"[build] ALPHA 0.6.0 (f1x7u4e0), build id {FIXTURE_BUILD}\n" + text
            if not text:
                log_text += "".join(f"[net] server: slot {s} crossed the finish line at race tick {v} (the player "
                                    f"driving; the bot drove 0 ticks)\n" for s, _, v, fin in rows
                                    if fin and s < len(humans))
            log_text += ("[race] race 1 standings (rider: place, final score): " + "; ".join(
                f"{s}: place {p}, score {v}{'' if fin else ' (did not finish)'}" for s, p, v, fin in rows) + "\n"
                + "[race] race 1 characters (rider: character): " + "; ".join(
                    f"{s}: {c}" for s, c in enumerate(r.chars + r.ai_chars)
                    if any(x[0] == s for x in rows)) + "\n")
            with open(r.log_path, "w") as f:
                f.write(log_text)
            r.proc = None
            for a in humans:
                a.race = r
            r.records_start()
            clock[0] += minutes * 60
            r.record_heats()
            r.finish()
            for a in humans:
                a.race = None
            clock[0] += 120
            return r

        zephyr = rider("Zephyr", devices=2)
        kestrel, nimbus, glacier = rider("Kestrel"), rider("Nimbus"), rider("Glacier")
        hail, gone, twelve = rider("Hailstorm"), rider("Gone_Rider"), rider("Twelve_Chars")
        slopes = [rider(f"Slope{i:02d}") for i in range(1, 55)]
        # the epoch "preview" (ended): Snow Jam (2 humans, 4 AI: one AI a DNF), Metro-City
        RECORDS = Records(os.path.join(sd, "results.db"), "preview", "Preview")
        ride([zephyr, glacier], 0, [(0, 1, 7010, 1), (1, 2, 7100, 1), (2, 3, 7200, 1), (3, 4, 7260, 1),
                                    (4, 5, 7300, 1), (5, 6, 0, 0)])
        ride([kestrel, nimbus], 1, [(1, 1, 8000, 1), (0, 2, 8100, 1), (2, 3, 8200, 1), (3, 4, 8300, 1),
                                    (4, 5, 8400, 1), (5, 6, 8500, 1)])
        clock[0] = FIXTURE_T0 + 86400.0
        RECORDS.db.close()
        RECORDS = Records(os.path.join(sd, "results.db"), "alpha", "Alpha")       # (the preview ends)
        # the epoch "alpha": Snow Jam of 6 humans (Twelve_Chars a DNF), then 54 riders in 9 races (more than 50
        # rows; Slope20 and Slope21 tie), Metro-City (Zephyr and Kestrel tie at #1), a 2-heat Big Air Jam, and a
        # Snow Jam of 3 humans and 3 AI (an AI a DNF)
        ride([zephyr, kestrel, glacier, hail, gone, twelve], 0, [(0, 1, 6950, 1), (1, 2, 7000, 1), (2, 3, 7050, 1),
                                                               (3, 4, 7100, 1), (4, 5, 7150, 1), (5, 6, 0, 0)])
        for k in range(9):
            group = slopes[6 * k:6 * k + 6]
            ticks = [7200 + 5 * (6 * k + j + 1) - (5 if 6 * k + j + 1 == 21 else 0) for j in range(6)]
            ride(group, 0, [(j, j + 1, ticks[j], 1) for j in range(6)])
        ride([zephyr, kestrel, nimbus], 1, [(0, 1, 6900, 1), (1, 2, 6900, 1), (2, 3, 7000, 1), (3, 4, 7100, 1),
                                            (4, 5, 7200, 1), (5, 6, 7300, 1)])
        jam = ("[net] server: slot 0 crossed the finish line at race tick 1200 (the player driving; the bot drove 0 "
               "ticks)\n[net] server: slot 1 crossed the finish line at race tick 1300 (the player driving; the bot "
               "drove 0 ticks)\n[net] server: slot 2 crossed the finish line at race tick 1400 (the player driving; "
               "the bot drove 0 ticks)\n[match] heat 1 of 2 over at race tick 1434: 0: place 2, score 30000, dnf 0; "
               "1: place 1, score 41000, dnf 0; 2: place 3, score 20000, dnf 0\n[net] server: slot 0 crossed the "
               "finish line at race tick 3000 (the player driving; the bot drove 0 ticks)\n[net] server: slot 1 "
               "crossed the finish line at race tick 3100 (the bot driving; the bot drove 900 ticks)\n[match] heat 2 "
               "of 2 over at race tick 3434: 0: place 2, score 35000, dnf 0; 1: place 1, score 90000, dnf 0; 2: "
               "place 3, score 0, dnf 1\n[race] race 1 format jam: event bigair, location 8, outcome win, winner 1; "
               "0: score 35000, dnf 0, auto 0, bot_ticks 0, spells 0, place 2, checkpoints 0, clock_ext 0; 1: score "
               "90000, dnf 0, auto 1, bot_ticks 900, spells 1, place 1, checkpoints 0, clock_ext 0; 2: score 0, dnf "
               "1, auto 0, bot_ticks 0, spells 0, place 3, checkpoints 0, clock_ext 0\n")
        ride([zephyr, kestrel, twelve], 8, [(1, 1, 131000, 1), (0, 2, 65000, 1), (2, 3, 20000, 1)], mode=2,
             rules={"format": "jam", "heats": 2}, text=jam, minutes=8)
        ride([kestrel, gone, hail], 0, [(0, 1, 6990, 1), (3, 2, 7050, 1), (1, 3, 7080, 1), (2, 4, 7120, 1),
                                        (4, 5, 7400, 1), (5, 6, 0, 0)])
        # what happened since: a rename, a deletion, a ban; a removed run, and a run removed and restored
        name_take(glacier, "Avalanche")
        account_delete(gone)
        account_ban(hail, "fixture: a ban")
        clock[0] += 600
        with RECORDS.mu:
            r54, r53 = (RECORDS.db.execute("SELECT id FROM runs WHERE board = 'race-ara1' AND epoch = 'alpha' AND "
                                           "account_id = ?", (s.id,)).fetchone()[0] for s in (slopes[53], slopes[52]))
        RECORDS.moderate("remove", "ops", "fixture: a removed run", run_id=r54)
        clock[0] += 60
        RECORDS.moderate("remove", str(zephyr.id), "fixture: removed, then restored", run_id=r53)
        clock[0] += 60
        RECORDS.moderate("restore", str(zephyr.id), "fixture: restored", run_id=r53)
        # round R4 (RANKED.md 8's R4 row): ranked for the website: Slope01-03 in six rated Race matches (3 humans, 3
        # AI; each placed at the fifth: a ladder of 3, "ranks among 3 riders") on Ruthless Ridge, Intimidator and
        # Gravitude, and Slope01 and Slope02 in two rated Showoff matches on Launch Time (Big Air; both in placement,
        # 2 of 5), dated on the alpha's first afternoon between its other races (the newest race stays the Snow Jam
        # above); everyone else unranked, below the gate (locked).
        ranked_mem_load()
        later, clock[0] = clock[0], FIXTURE_T0 + 86400.0 + 900
        trio = slopes[:3]
        for loc, order in ((2, (0, 1, 2)), (3, (1, 0, 2)), (4, (0, 2, 1)), (2, (0, 1, 2)), (3, (2, 0, 1)),
                           (4, (1, 2, 0))):
            place = {s: k + 1 for k, s in enumerate(order)}
            ride(trio, loc, [(s, place[s], 9000 + 120 * place[s] + 7 * s, 1) for s in range(3)]
                 + [(s, s + 1, 9500 + 90 * s, 1) for s in range(3, 6)], ranked="race")
        for pts in ((52000, 47000), (38000, 61000)):
            fin = "".join(f"[net] server: slot {s} crossed the finish line at race tick {1500 + 10 * s} (the player "
                          f"driving; the bot drove 0 ticks)\n" for s in range(2))
            win = 0 if pts[0] > pts[1] else 1
            fin += f"[race] race 1 format showoff: event bigair, location 9, outcome win, winner {win}; " + "; ".join(
                f"{s}: score {v}, dnf 0, auto 0, bot_ticks 0, spells 0, place {1 if s == win else 2}, checkpoints 0, "
                f"clock_ext 0" for s, v in enumerate(pts)) + "\n"
            ride(trio[:2], 9, [(s, 1 if s == win else 2, v, 1) for s, v in enumerate(pts)], mode=2,
                 rules={"format": "showoff"}, text=fin, minutes=6, ranked="showoff")
        clock[0] = later
        if getattr(ARGS, "fixture_packs", False):   # round TO (HUB.md 47.8): opt-in, the default data unchanged
            pk = os.path.join(out, "packs")
            packs_fixture_set(pk)
            packs_load(pk)

            def pack_track(pack, engine, mode):
                return pack_track_clean({"pack": pack, "engine": engine, "mode": mode, "title": "", "location": 22})
            # Garibaldi (SSX Tricky) Race, 2 humans and 2 AI; Snow Dream (SSX (2000)) Slopestyle: a Jam of 3, a
            # Showoff (its runs on the Jam board, tagged)
            ride([zephyr, kestrel], 22, [(0, 1, 9000, 1), (1, 2, 9400, 1), (2, 3, 9500, 1), (3, 4, 0, 0)],
                 rules={"ai": True}, track=pack_track(1, "TRK_GARI", 0))
            for humans, fmt, pts in (([nimbus, zephyr, twelve], "jam", (52000, 48000, 0)),
                                     ([kestrel, nimbus], "showoff", (61000, 30000))):
                fin = "".join(f"[net] server: slot {s} crossed the finish line at race tick {1500 + 10 * s} (the "
                              f"player driving; the bot drove 0 ticks)\n" for s in range(len(humans)) if pts[s])
                fin += f"[race] race 1 format {fmt}: event slopestyle, location 22, outcome win, winner 0; " + \
                    "; ".join(f"{s}: score {v}, dnf {0 if v else 1}, auto 0, bot_ticks 0, spells 0, place {s + 1}, "
                              f"checkpoints 0, clock_ext 0" for s, v in enumerate(pts)) + "\n"
                ride(humans, 22, [(s, s + 1, v, 1 if v else 0) for s, v in enumerate(pts)],
                     rules={"format": fmt}, text=fin, minutes=6, track=pack_track(0, "OG_SNOW", 1))
            # another conversion of Garibaldi: its first boards stay (current false); a race on the new one
            packs_fixture_set(pk, second=True)
            packs_load(pk)
            ride([glacier, kestrel], 22, [(0, 1, 8900, 1), (1, 2, 9100, 1)], rules={"ai": False},
                 track=pack_track(1, "TRK_GARI", 0))
        # round R1: the website's profile prefs imported (RANKED.md 6.5), Nimbus hidden (its stats null to others)
        S.prefs_imported_at = clock[0]
        nimbus.prefs = dict(PREFS_DEFAULT, hidden=True)
        # an unused invite, a Discord id banned before it had an account, a made-up crash report
        S.invites[digest("FIXTURE-UNUSED")] = {"note": "fixture-unused", "created": clock[0], "used_by": 0,
                                               "used_at": 0.0, "discord": ""}
        S.bans["100000000000009999"] = "fixture: a banned Discord id"
        name = "20261202-130000_acc%d_1" % zephyr.id
        with open(os.path.join(cd, name + ".txt"), "w", newline="\n") as f:
            f.write(f"crash report: account {zephyr.id} (Zephyr), kind crash, build {FIXTURE_BUILD}, data 2cec1430, "
                    "received 2026-12-02 13:00:00\n\nA made-up crash text for the website's tests.\n"
                    "  at FixtureFunction (fixture.cpp:1)\n")
        os.chmod(os.path.join(cd, name + ".txt"), 0o600)
        os.utime(os.path.join(cd, name + ".txt"), (FIXTURE_T0 + 90000.0, FIXTURE_T0 + 90000.0))
        save_state()
        with RECORDS.mu:
            RECORDS.db.execute("PRAGMA wal_checkpoint(TRUNCATE)")
        RECORDS.db.close()
    finally:
        time.time, sys.stdout, RM = real_time, real_out, real_rm
        for k, v in keep.items():
            setattr(ARGS, k, v)
        RECORDS = None
        S = State()
        shutil.rmtree(tmp, ignore_errors=True)
    if announce:
        with open(os.path.join(sd, "hub_state.json")) as f:
            n = len(json.load(f)["accounts"])
        print(f"fixture: {out}: state/hub_state.json ({n} accounts), state/results.db, crash/ (HUB.md 40.7)")
    return 0


def sandbox_self_test():
    """Rounds P12 / P12b: the admin socket's and the internal API's uid guards (--admin-uid, --internal-uid) on a
    socket pair (SO_PEERCRED: this process's uid), and the race servers' launcher's own test (race_sandbox.py
    --self-test, when it is beside this file and the kernel has Landlock). @return 0 when they pass"""
    if os.name == "nt":
        print("sandbox self-test: skipped (Windows)")
        return 0
    bad = []
    old, logged = (ARGS.admin_uid, ARGS.internal_uid), []
    real_log = globals()["log"]
    globals()["log"] = lambda m: logged.append(m)
    try:
        a, b = socket.socketpair(socket.AF_UNIX, socket.SOCK_STREAM)
        with a, b:
            for flag, attr, ok, refused, what in (("--admin-uid", "admin_uid", admin_peer_ok, ADMIN_REFUSED, "admin"),
                                                  ("--internal-uid", "internal_uid", internal_peer_ok,
                                                   INTERNAL_REFUSED, "internal API")):
                for uids, want in (([], True), ([os.getuid()], True),
                                   ([os.getuid() + 1, 0 if os.getuid() else 1], False)):
                    setattr(ARGS, attr, uids)
                    refused[1] = 0.0
                    if ok(a) != want:
                        bad.append(f"{flag} {uids}: {'refused' if want else 'let in'} uid {os.getuid()}")
                if not any(m.startswith(f"{what}: refused a connection from uid {os.getuid()}") for m in logged):
                    bad.append(f"{flag}: the refusal is not logged")
    finally:
        ARGS.admin_uid, ARGS.internal_uid = old
        globals()["log"] = real_log
    sb = os.path.join(os.path.dirname(os.path.abspath(__file__)), "race_sandbox.py")
    if os.path.isfile(sb):
        r = subprocess.run([sys.executable, "-I", sb, "--abi"], capture_output=True, text=True, timeout=20)
        if r.returncode == 0:
            r = subprocess.run([sys.executable, "-I", sb, "--self-test"], capture_output=True, text=True, timeout=120)
            if r.returncode != 0:
                bad.append("race_sandbox.py --self-test: " + "; ".join(l for l in r.stdout.splitlines()
                                                                       if l.startswith("FAIL"))[:300])
        else:
            print(f"sandbox self-test: race_sandbox.py's test skipped (no Landlock here: {r.stdout.strip()})")
    print("sandbox self-test:", "OK" if not bad else "FAIL: " + "; ".join(bad))
    return 1 if bad else 0


def internal_self_test():
    """Round LB2 (fork issue #20; WEB.md 3.5 H6): the fixture (built twice: the same data) and the internal API on
    it over a real Unix socket: the socket (off without a secret or with a short one, a file in the way, a stale
    socket replaced, 0660); the bearer (none, wrong: the same 401); writes off (403 writes_off); a write's headers
    (X-Actor, X-Reason, X-Request-Id; 400 actor_required); an unknown body field; every endpoint's answer and its
    main errors; the records the same as /v1's (bodies and ETags; 304); the fixture's cases (a deleted, a renamed, a
    banned rider; more than 50 rows, a tie, an empty board; two epochs; a removed and a restored run; AI and DNF
    riders; a heats event); idempotent writes; the invite's code never in the log."""
    global S, RECORDS
    import http.client
    import io
    if InternalServer is None:
        print("internal self-test: skipped (no Unix sockets here)")
        return 0
    tmp = tempfile.mkdtemp(prefix="ssx3_internal_test_")
    keep = {k: getattr(ARGS, k) for k in ("state", "crash_dir", "name_cooldown", "alpha", "builds", "data", "rate",
                                         "internal_sock", "internal_secret", "internal_writes", "test_force_event")}
    out, real = io.StringIO(), sys.stdout
    fails = []
    srv = httpd = None
    secret = "s3cret-" + "ab" * 20

    def check(what, cond):
        if not cond:
            fails.append(what)

    class Unix(http.client.HTTPConnection):
        def __init__(self, path):
            super().__init__("localhost", timeout=10)
            self.path_ = path

        def connect(self):
            self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            self.sock.settimeout(10)
            self.sock.connect(self.path_)

    sock = os.path.join(tmp, "internal.sock")

    def call(method, path, body=None, token=secret, actor="1001", reason="a%20test", headers=None):
        h = {} if token is None else {"Authorization": "Bearer " + token}
        if method != "GET":
            h.update({k: v for k, v in (("X-Actor", actor), ("X-Reason", reason)) if v is not None})
        h.update(headers or {})
        c = Unix(sock)
        try:
            c.request(method, path, body=None if body is None else (body if isinstance(body, bytes)
                                                                     else json.dumps(body).encode()), headers=h)
            resp = c.getresponse()
            raw = resp.read()
        finally:
            c.close()
        try:
            data = json.loads(raw) if raw else None
        except ValueError:
            data = None
        return resp.status, data, resp.headers

    def v1(path):
        with urllib.request.urlopen(f"http://127.0.0.1:{httpd.server_address[1]}{path}", timeout=5) as resp:
            return json.loads(resp.read()), resp.headers.get("ETag")

    try:
        # 1. the fixture, twice: the same state file, the same rows
        fa, fb = os.path.join(tmp, "a"), os.path.join(tmp, "b")
        records_fixture(fa)
        records_fixture(fb)
        import sqlite3

        def dump(d):
            db = sqlite3.connect(os.path.join(d, "state", "results.db"))
            try:
                return list(db.iterdump())
            finally:
                db.close()
        with open(os.path.join(fa, "state", "hub_state.json"), "rb") as f1, \
                open(os.path.join(fb, "state", "hub_state.json"), "rb") as f2:
            check("fixture: deterministic (state, records)", f1.read() == f2.read() and dump(fa) == dump(fb))
        sys.stdout = out
        # 2. a hub on it (as `--state DIR/state/hub_state.json --crash-dir DIR/crash`)
        S = State()
        ARGS.state, ARGS.crash_dir = os.path.join(fa, "state", "hub_state.json"), os.path.join(fa, "crash")
        ARGS.name_cooldown, ARGS.alpha, ARGS.builds, ARGS.data = FIXTURE_COOLDOWN, False, "", ""
        ARGS.test_force_event, ARGS.rate = None, (1000.0, 1000.0)
        load_state()
        RECORDS = Records(os.path.join(fa, "state", "results.db"), "alpha")
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        httpd.daemon_threads = True
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        # 3. the socket: off without a secret, with a short one, with a file in its way; a stale socket replaced
        sf = os.path.join(tmp, "secret.env")
        ARGS.internal_sock, ARGS.internal_secret, ARGS.internal_writes = sock, sf, True
        for text in ("# none\n", "SSX3_INTERNAL_SECRET=short\n"):
            with open(sf, "w") as f:
                f.write(text)
            check(f"socket: off ({text.strip()})", internal_start() is None and not os.path.exists(sock))
        with open(sf, "w") as f:
            f.write(f"DISCORD_CLIENT_ID=1\nSSX3_INTERNAL_SECRET=\"{secret}\"\n")
        open(sock, "w").close()
        check("socket: a file in the way: off", internal_start() is None and os.path.isfile(sock))
        os.remove(sock)
        stale = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        stale.bind(sock)
        stale.close()
        srv = internal_start()
        check("socket: a stale socket replaced, 0660", srv is not None and stat.S_IMODE(os.stat(sock).st_mode) == 0o660)
        # 4. the bearer; writes off; a write's headers; an unknown field
        st1, d1, _ = call("GET", "/i/v1/status", token=None)
        st2, d2, _ = call("GET", "/i/v1/status", token="wrong")
        check("auth: none and a wrong one: the same 401", st1 == st2 == 401 and d1 == d2
              and d1.get("error") == "unauthorized")
        # round P12b: --internal-uid: another uid's connection is closed with no answer; its own uid's is answered
        ARGS.internal_uid = [os.getuid() + 1]
        try:
            call("GET", "/i/v1/status")
            closed = False
        except (http.client.HTTPException, OSError):
            closed = True
        ARGS.internal_uid = [os.getuid()]
        st3 = call("GET", "/i/v1/status")[0]
        ARGS.internal_uid = []
        check(f"--internal-uid: another uid closed at once, its own answered ({st3})", closed and st3 == 200)
        st, d, _ = call("GET", "/i/v1/status")
        check("status", st == 200 and d["internal_writes"] is True and d["records"]["epoch"] == "alpha"
              and d["accounts"] == 60 and d["maintenance"]["on"] is False and "status" in d)
        INTERNAL["writes"] = False
        st, d, _ = call("POST", "/i/v1/accounts/1002/kick")
        check("writes off: 403 writes_off", st == 403 and d["error"] == "writes_off")
        INTERNAL["writes"] = True
        check("write: no X-Actor", call("POST", "/i/v1/accounts/1002/kick", actor=None)[1]["error"] == "actor_required")
        check("write: no X-Reason", call("POST", "/i/v1/accounts/1002/kick", reason=None)[1]["error"]
              == "actor_required")
        for a, rsn, rid in (("ops", "x", None), ("1001", "%0Aline", None), ("1001", "x" * 201, None),
                            ("1001", "%FF", None), ("1001", "%20", None), ("1001", "x", "bad id!")):
            st, d, _ = call("POST", "/i/v1/accounts/1002/kick", actor=a, reason=rsn,
                            headers={"X-Request-Id": rid} if rid else None)
            check(f"write: bad headers ({a!r}, {rsn[:8]!r}, {rid!r}) 400", st == 400 and d["error"] == "bad_request")
        st, d, _ = call("PUT", "/i/v1/maintenance", {"message": "x", "junk": 1})
        check("write: an unknown field 400", st == 400 and d["error"] == "bad_request")
        # 5. accounts: the list (keyset), one, by Discord id, by name
        st, d, _ = call("GET", "/i/v1/accounts?limit=2")
        st2, d2, _ = call("GET", "/i/v1/accounts?limit=2&after=" + (d or {}).get("next", ""))
        check("accounts: keyset pages", st == 200 and [a["id"] for a in d["items"]] == [1001, 1002]
              and [a["id"] for a in d2["items"]] == [1003, 1004] and d["items"][0]["discord_id"])
        st, d, _ = call("GET", "/i/v1/accounts?query=slope5&limit=100")
        check("accounts: the query", [a["name"] for a in d["items"]] == [f"Slope{i}" for i in range(50, 55)]
              and d["next"] is None)
        st, d, _ = call("GET", "/i/v1/accounts/1001")
        acc = (d or {}).get("account", {})
        check("account: one (two devices, no hash, no Discord)", st == 200 and len(acc.get("families", [])) == 2
              and "discord_id" not in acc and "current" not in json.dumps(acc))
        rd = acc.get("riders", [])                # round RD: the Riders list, rank order, with the characters' names
        check("account: its Riders list", len(rd) == 6 and len({r["character"] for r in rd}) == 6
              and all(r["name"] == NAMES[r["character"]] for r in rd)
              and [r["character"] for r in rd] == S.accounts[1001].riders)
        check("account: errors", call("GET", "/i/v1/accounts/999")[0] == 404
              and call("GET", "/i/v1/accounts/x")[0] == 400)
        check("by-discord", call("GET", "/i/v1/accounts/by-discord/100000000000001001")[1] == {"status": "ok",
                                                                                              "id": 1001}
              and call("GET", "/i/v1/accounts/by-discord/100000000000001005")[1] == {"status": "banned", "id": 1005}
              and call("GET", "/i/v1/accounts/by-discord/100000000000009999")[1] == {"status": "banned"}
              and call("GET", "/i/v1/accounts/by-discord/5")[1] == {"status": "none"})
        check("by-name", call("GET", "/i/v1/accounts/by-name/zEPHYR")[1] == {"status": "ok", "id": 1001,
                                                                            "name": "Zephyr"}
              and call("GET", "/i/v1/accounts/by-name/Hailstorm")[1]["status"] == "banned"
              and call("GET", "/i/v1/accounts/by-name/Gone_Rider")[1] == {"status": "none"}
              and call("GET", "/i/v1/accounts/by-name/Glacier")[1] == {"status": "none"})
        # 6. names and the rename (H3: name_verdict, the check PUT /v1/me/name uses)
        words = {n: call("GET", f"/i/v1/names/{n}")[1].get("status") for n in ("Fresh", "zephyr", "admin", "a")}
        cd = call("GET", "/i/v1/names/Glacier2?account=1004")[1]
        check("names: free, taken, reserved, invalid, cooldown", words == {"Fresh": "free", "zephyr": "taken",
                                                                          "admin": "reserved", "a": "invalid"}
              and cd["status"] == "cooldown" and cd["until"] and call("GET", "/i/v1/names/Kestrel")[1]["suggestions"])
        st, d, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Glacier2"})
        check("rename: cooldown 409", st == 409 and d["error"] == "cooldown" and d["until"])
        st, d, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Zephyr", "force": True})
        check("rename: taken 409", st == 409 and d["error"] == "taken" and d["suggestions"])
        check("rename: invalid 400, reserved 409", call("PUT", "/i/v1/accounts/1004/name", {"name": "a b"})[0] == 400
              and call("PUT", "/i/v1/accounts/1004/name", {"name": "Staff1", "force": True})[1]["error"]
              == "reserved")
        st, d, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Glacier2", "force": True})
        st2, d2, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Glacier2", "force": True})
        check("rename: forced, then the same (changed false)", st == 200 and d["changed"] is True
              and d["account"]["name"] == "Glacier2" and st2 == 200 and d2["changed"] is False)
        check("rename: a missing name 400", call("PUT", "/i/v1/accounts/1004/name", {"force": True})[0] == 400)
        st, d, _ = call("PUT", "/i/v1/accounts/1007/name", {"name": "Twelve_Char2"})
        check("rename: no cooldown before (name_changed 0), one after", st == 200 and d["changed"]
              and d["account"]["name_cooldown_until"] and call("PUT", "/i/v1/accounts/1007/name",
                                                               {"name": "Twelve_Char3"})[1].get("error") == "cooldown")
        # (round S2: taking back its own name, still held, is a revert: no cooldown; the social suite tests it)
        # 7. the records: /v1's bodies and ETags, plus around= and viewer=
        st, d, hd = call("GET", "/i/v1/records/race-ara1?limit=50")
        d1, tag1 = v1("/v1/records/race-ara1?limit=50")
        check("records: the board as /v1 (body, ETag)", st == 200 and d == d1 and hd.get("ETag") == tag1)
        check("records: more than 50 rows, a page of 50", d["total"] > 50 and len(d["rows"]) == 50)
        check("records: 304", call("GET", "/i/v1/records/race-ara1?limit=50", headers={"If-None-Match": tag1})[0]
              == 304)
        rows = {x["name"]: x for x in d["rows"] + call("GET", "/i/v1/records/race-ara1?page=2&limit=50")[1]["rows"]}
        check("records: deleted, renamed, the tie, the removed run", rows.get("Deleted rider", {}).get("deleted")
              is True and rows.get("Glacier2", {}).get("deleted") is False and rows["Slope20"]["rank"] ==
              rows["Slope21"]["rank"] and "Slope54" not in rows and "Slope53" in rows)
        st, d, _ = call("GET", "/i/v1/records/race-ara1?around=1002&viewer=1002")
        check("records: around and viewer", st == 200 and [x["you"] for x in d["around"]].count(True) == 1
              and d["viewer_row"]["name"] == "Kestrel")
        d2 = call("GET", "/i/v1/records/race-bra2")[1]
        check("records: the tie at #1", [x["rank"] for x in d2["rows"][:2]] == [1, 1])
        st, d, hd = call("GET", "/i/v1/records")
        d1, tag1 = v1("/v1/records")
        ent = {b["id"]: b["entries"] for b in d["boards"]}
        check("records: the boards as /v1; an empty board; two epochs", d == d1 and hd.get("ETag") == tag1
              and ent["superpipe-ehp3"] == 0 and [(e["id"], e["current"]) for e in d["epochs"]]
              == [("preview", False), ("alpha", True)])
        check("records: the preview epoch", call("GET", "/i/v1/records/race-ara1?epoch=preview")[1]["total"] == 2)
        st, d, hd = call("GET", "/i/v1/records?top=3")         # round WLB: each board's top 3, as /v1's
        d1, tag1 = v1("/v1/records?top=3")
        tops = {b["id"]: b["top"] for b in d["boards"]}
        check("records: top=3 as /v1, each board's as its page's, an empty board's []", st == 200 and d == d1
              and hd.get("ETag") == tag1 and all(tops[b] == call("GET", f"/i/v1/records/{b}?limit=3")[1]["rows"]
                                                 for b in tops) and tops["superpipe-ehp3"] == []
              and [x["rank"] for x in tops["race-bra2"][:2]] == [1, 1]
              and call("GET", "/i/v1/records?top=3&epoch=preview")[1]["boards"][0]["top"]
              == call("GET", "/i/v1/records/race-ara1?limit=3&epoch=preview")[1]["rows"])
        check("records: top= 0-3", call("GET", "/i/v1/records?top=9")[0] == 400)
        st, d, _ = call("GET", "/i/v1/accounts/1001/records")
        check("records: an account's bests", st == 200 and d == bests_json(1001) and
              {b["board"] for b in d["bests"]} == {"race-ara1", "race-bra2", "bigair-aba1"})
        check("records: errors", call("GET", "/i/v1/records/nope")[0] == 404 and
              call("GET", "/i/v1/records?epoch=nope")[0] == 404 and
              call("GET", "/i/v1/records/race-ara1?limit=51")[0] == 400 and
              call("GET", "/i/v1/records/race-ara1?around=me")[0] == 400)
        # 8. the races: history (keyset, filters), one race (ETag)
        st, d, _ = call("GET", "/i/v1/races?limit=5")
        st2, d2, _ = call("GET", "/i/v1/races?limit=5&after=" + (d or {}).get("next", ""))
        keys = [x["run_key"] for x in d["items"] + d2["items"]]
        check("races: keyset pages, newest first", st == st2 == 200 and len(keys) == 10 and len(set(keys)) == 10
              and d["items"][0]["started_at"] >= d2["items"][0]["started_at"])
        mine = call("GET", "/i/v1/races?account=1004&limit=100")[1]["items"]
        check("races: an account's (the renamed rider: the old name raced, the new name)", len(mine) == 2
              and all(any(r["name"] == "Glacier2" and r["name_at_time"] == "Glacier" for r in x["riders"])
                      for x in mine))
        bigair = call("GET", "/i/v1/races?track=aba1")[1]["items"]
        check("races: by track", len(bigair) == 1 and bigair[0]["event"] == "bigair")
        st, d, hd = call("GET", "/i/v1/races/" + bigair[0]["run_key"])
        race = (d or {}).get("race", {})
        z = next((x for x in race.get("riders", []) if x["name"] == "Zephyr"), {})
        check("races: one (the heats event)", st == 200 and race["heats"] == 2 and len(z.get("heats", [])) == 2
              and len(z.get("runs", [])) == 2 and race["rules"].get("heats") == 2)
        check("races: 304", call("GET", "/i/v1/races/" + bigair[0]["run_key"],
                                 headers={"If-None-Match": hd.get("ETag", "")})[0] == 304)
        last = call("GET", "/i/v1/races?limit=1")[1]["items"][0]
        gone = [x for x in last["riders"] if x["deleted"]]
        check("races: AI, DNF and a deleted rider", any(x["ai"] and x["dnf"] for x in last["riders"])
              and gone and gone[0]["name"] == gone[0]["name_at_time"] == "Deleted rider")
        check("races: errors", call("GET", "/i/v1/races/nope")[0] == 404 and
              call("GET", "/i/v1/races?track=xx")[0] == 400 and call("GET", "/i/v1/races?after=junk")[0] == 400)
        # 9. moderation: one run, an account's runs, the log
        st, d, _ = call("GET", "/i/v1/runs?removed=true")
        check("runs: the removed one", st == 200 and [x["name_at_time"] for x in d["items"]] == ["Slope54"])
        rid = d["items"][0]["run_id"]
        st, d, _ = call("POST", f"/i/v1/runs/{rid}/restore", reason="back%20on")
        st2, d2, _ = call("POST", f"/i/v1/runs/{rid}/restore", reason="again")
        check("runs: restore, then again (changed false)", st == 200 and d["changed"] and d["run"]["removed"] is None
              and d["run"]["best"] and st2 == 200 and d2["changed"] is False)
        st, d, _ = call("POST", "/i/v1/accounts/1002/runs/remove", {"board": "all"}, reason="cheating%3F")
        check("runs: an account's on every board", st == 200 and d["runs"] == 5 and d["changed"])
        st, d, _ = call("POST", "/i/v1/accounts/1002/runs/restore", {"board": "race-bra2"})
        check("runs: an account's on one board", st == 200 and d["runs"] == 2)
        check("runs: errors", call("POST", "/i/v1/accounts/1002/runs/remove", {})[0] == 400
              and call("POST", "/i/v1/runs/999999/remove")[0] == 404
              and call("POST", "/i/v1/accounts/1002/runs/remove", {"board": "nope"})[0] == 404)
        st, d, _ = call("GET", "/i/v1/runs/log?limit=3")
        check("runs: the log (newest first; the actor, the parsed target)", st == 200 and
              [(x["action"], x["actor"]) for x in d["items"]] == [("restore", "1001"), ("remove", "1001"),
                                                                  ("restore", "1001")]
              and d["items"][1]["account_id"] == 1002 and d["items"][1]["board"] == "all" and d["next"])
        # 10. the account verbs, idempotent; a device signed out; the invites; maintenance; races
        st, d, _ = call("POST", "/i/v1/accounts/1003/ban", reason="spam")
        st2, d2, _ = call("POST", "/i/v1/accounts/1003/ban", reason="spam")
        check("ban, then again (changed false)", st == st2 == 200 and d["changed"] and d["account"]["banned"]
              and d2["changed"] is False)
        check("unban", call("POST", "/i/v1/accounts/1003/unban")[1]["changed"] is True
              and call("POST", "/i/v1/accounts/1003/unban")[1]["changed"] is False)
        st, d, _ = call("POST", "/i/v1/accounts/discord:100000000000007777/ban")
        check("ban a Discord id with no account", st == 200 and d == {"discord_id": "100000000000007777",
                                                                     "status": "banned", "changed": True})
        check("kick, revoke", call("POST", "/i/v1/accounts/1002/kick")[0] == 200
              and call("POST", "/i/v1/accounts/1002/revoke")[1]["changed"] is False)
        st, d, _ = call("DELETE", "/i/v1/accounts/1001/families/fx1001b")
        check("a device signed out", st == 200 and d["changed"] and len(d["account"]["families"]) == 1
              and call("DELETE", "/i/v1/accounts/1002/families/fx1001a")[0] == 404)
        st, d, _ = call("POST", "/i/v1/invites", {"note": "selftest"})
        code = (d or {}).get("invite", {}).get("code", "")
        inv = call("GET", "/i/v1/invites")[1]["items"]
        check("invites: made (the code once), listed", st == 200 and len(code) == 11 and
              any(i["note"] == "selftest" and not i["used"] for i in inv) and code not in json.dumps(inv))
        check("invites: withdrawn", call("DELETE", "/i/v1/invites/selftest")[1]["withdrawn"] == 1
              and call("DELETE", "/i/v1/invites/selftest")[1]["changed"] is False)
        st, d, _ = call("PUT", "/i/v1/maintenance", {"message": "Back soon"})
        check("maintenance on", st == 200 and d["maintenance"] == {"on": True, "message": "Back soon"}
              and call("GET", "/i/v1/status")[1]["maintenance"]["on"] is True)
        check("maintenance off", call("DELETE", "/i/v1/maintenance")[1]["maintenance"]["on"] is False
              and call("PUT", "/i/v1/maintenance", {"message": " "})[0] == 400)
        check("races: live, end", call("GET", "/i/v1/races/live")[1] == {"items": []}
              and call("POST", "/i/v1/races/all/end")[1] == {"ended": [], "changed": False}
              and call("POST", "/i/v1/races/7/end")[0] == 404)
        # 11. crash reports, the data export, deletion
        st, d, _ = call("GET", "/i/v1/crashes")
        cid = (d or {}).get("items", [{}])[0].get("id", "")
        st2, d2, _ = call("GET", "/i/v1/crashes/" + cid)
        check("crashes: the list, one", st == st2 == 200 and d["items"][0]["account_id"] == 1001
              and "made-up crash" in d2["crash"]["text"] and call("GET", "/i/v1/crashes/..%2Fx")[0] == 404)
        st, d, _ = call("GET", "/i/v1/accounts/1001/export")
        ex = (d or {}).get("export", {})
        check("export", st == 200 and ex["account"]["discord_id"] and len(ex["runs"]) >= 4 and len(ex["races"]) >= 4
              and len(ex["crash_reports"]) == 1 and digest("fixture refresh fx1001a") not in json.dumps(ex))
        st, d, _ = call("POST", "/i/v1/accounts/1003/delete")
        check("delete", st == 200 and d["changed"] and call("GET", "/i/v1/accounts/by-name/Nimbus")[1]["status"]
              == "none" and call("POST", "/i/v1/accounts/1003/delete")[0] == 404)
        check("errors: no such call", call("GET", "/i/v1/nope")[0] == 404 and call("GET", "/v1/status")[0] == 404
              and call("PATCH", "/i/v1/status")[0] == 404)
        try:                                    # the public API never serves /i/v1, even with the secret
            req = urllib.request.Request(f"http://127.0.0.1:{httpd.server_address[1]}/i/v1/status",
                                         headers={"Authorization": "Bearer " + secret})
            urllib.request.urlopen(req, timeout=5).read()
            fails.append("the public API answers /i/v1")
        except urllib.error.HTTPError as e:
            check(f"the public API: /i/v1 not served ({e.code})", e.code in (401, 404))
        check("the log: no invite code, the actor and reason", code not in out.getvalue()
              and "actor 1001" in out.getvalue() and "reason 'cheating?'" in out.getvalue())
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        if srv is not None:
            internal_stop(srv)
        if httpd is not None:
            httpd.shutdown()
            httpd.server_close()
        if RECORDS is not None:
            RECORDS.db.close()
        RECORDS, S = None, State()
        for k, v in keep.items():
            setattr(ARGS, k, v)
        INTERNAL.update(secret=b"", writes=False, started=0.0, path="")
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("internal self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"internal self-test: {'OK' if not fails else 'FAILED'} (the fixture, the socket, the secret, writes and "
          "their headers, every endpoint, the records as /v1's)")
    return 1 if fails else 0


STOP = threading.Event()


def alpha_config():
    """Round AH: --alpha's checks and Discord's settings from the environment. @return what is wrong, or None"""
    if ARGS.auto_approve >= 0 or ARGS.test_force_event or ARGS.bad_race_addr:
        return "--alpha: no --auto-approve, --test-force-event or --bad-race-addr (test switches)"
    m = re.fullmatch(r"(127\.\d{1,3}\.\d{1,3}\.\d{1,3}):(\d{1,5})", ARGS.http or "")
    if not m:
        return "--alpha needs --http 127.0.0.1:PORT (loopback: Caddy is the front)"
    if not ARGS.race_addr:
        return "--alpha needs --race-addr (the public IPv4 address the race servers answer on)"
    if not ARGS.state or not ARGS.builds or not ARGS.data:
        return "--alpha needs --state FILE, --builds IDS and --data HASHES (\"*\": any, tests only)"
    src = os.environ
    if ARGS.discord_env:                        # round DP2: a file, or the standard input ("-"), never the environment
        try:
            src = discord_env_read(ARGS.discord_env)
        except (OSError, ValueError) as e:
            return f"--discord-env {ARGS.discord_env}: {e}"

    def env(name):                              # (Docker's --env-file keeps quotes a systemd file may have)
        v = src.get(name, "").strip()
        return v[1:-1] if len(v) >= 2 and v[0] == v[-1] and v[0] in "'\"" else v
    cid, secret, redirect = env("DISCORD_CLIENT_ID"), env("DISCORD_CLIENT_SECRET"), env("DISCORD_REDIRECT_URI")
    for k in [k for k in os.environ if k.startswith("DISCORD_")]:
        del os.environ[k]                       # read once: no child process (a race server) inherits them
    if not re.fullmatch(r"[0-9]{5,25}", cid) or not secret:
        return "--alpha: DISCORD_CLIENT_ID (digits) and DISCORD_CLIENT_SECRET must be set in the environment"
    u = urllib.parse.urlsplit(redirect)
    if u.path != "/auth/discord/callback" or u.query or u.fragment or not u.netloc or \
            (u.scheme != "https" and not (ARGS.discord_base and u.scheme == "http")):
        return "--alpha: DISCORD_REDIRECT_URI must be https://DOMAIN/auth/discord/callback"
    DISCORD.update(id=cid, secret=secret, redirect=redirect, public=f"{u.scheme}://{u.netloc}")
    if ARGS.discord_base:
        base = ARGS.discord_base.rstrip("/")
        DISCORD.update(authorize=base + "/oauth2/authorize", api=base + "/api/v10")
    return None


STDIN_DATA = []                         # the standard input's text, read once (--discord-env -, --internal-secret -)


def env_lines(where):
    """Round DP2 / LB2: NAME=value lines (blank lines and # comments skipped) from the file WHERE, or "-": the standard
    input, read to its end once (10 s at most, 64 KB; a terminal gives nothing) and then replaced by /dev/null, so no
    race server inherits it; --discord-env - and --internal-secret - share that one read (on the alpha VPS the unit's
    /etc/ssx3/discord.env: Discord's values and SSX3_INTERNAL_SECRET). @return {NAME: value}"""
    if where == "-":
        if not STDIN_DATA:
            data, end = b"", time.monotonic() + 10
            if not os.isatty(0):
                while len(data) <= 65536:
                    left = end - time.monotonic()
                    if left <= 0 or not select.select([0], [], [], left)[0]:
                        raise ValueError("the standard input did not end within 10 s")
                    chunk = os.read(0, 65536)
                    if not chunk:
                        break
                    data += chunk
            null = os.open(os.devnull, os.O_RDONLY)
            os.dup2(null, 0)
            os.close(null)
            STDIN_DATA.append(data)
        data = STDIN_DATA[0]
    else:
        with open(where, "rb") as f:
            data = f.read(65537)
    if len(data) > 65536:
        raise ValueError("more than 64 KB")
    vals = {}
    for line in data.decode("utf-8").splitlines():
        line = line.strip()
        if line and not line.startswith("#"):
            k, eq, v = line.partition("=")
            if eq:
                vals[k.strip()] = v
    return vals


def discord_env_read(where):
    """Round DP2: --discord-env's lines (env_lines), DISCORD_* only. @return {NAME: value}"""
    return {k: v for k, v in env_lines(where).items() if k.startswith("DISCORD_")}


def no_dump():
    """Round DP2 (alpha, Linux): the hub's process is not dumpable (prctl PR_SET_DUMPABLE 0): its memory (Discord's
    secret, the token key) and /proc/PID/environ are closed to other processes of its uid, the race servers, which
    have no CAP_SYS_PTRACE in the container; an exec (a race server) is dumpable again. @return it worked"""
    try:
        import ctypes
        return ctypes.CDLL(None, use_errno=True).prctl(4, 0, 0, 0, 0) == 0
    except (OSError, AttributeError):
        return False


def sandbox_status():
    """Round P12: the race servers' sandbox as this hub starts them. @return the log line"""
    if not ARGS.sandbox:
        warn = "; the internal API's writes are ON" if ARGS.internal_writes else ""
        return f"race servers: not sandboxed (no --sandbox){warn}"
    try:
        r = subprocess.run([sys.executable, "-I", ARGS.sandbox, "--abi"], capture_output=True, text=True, timeout=20,
                           stdin=subprocess.DEVNULL)
        out, ok = r.stdout.strip(), r.returncode == 0
    except (OSError, subprocess.SubprocessError) as e:
        out, ok = f"0 ({e})", False
    if ok:
        return f"race servers: sandboxed by {ARGS.sandbox} (Landlock ABI {out})"
    return (f"race servers: the sandbox finds no Landlock ({out}): "
            + ("they run UNSANDBOXED (--sandbox-optional)" if ARGS.sandbox_optional else
               "every race server is refused (the launcher's exit 3)"))


def admin_listen(path):
    """Round AH: --admin-sock PATH (Linux): a Unix socket (0600) for the admin's commands, one a connection
    (tools/online/hub_admin.py; on the alpha VPS `sudo ssx3-ops admin ...`). @return the listening socket"""
    try:
        os.unlink(path)
    except FileNotFoundError:
        pass
    srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    old = os.umask(0o177)
    try:
        srv.bind(path)
    finally:
        os.umask(old)
    os.chmod(path, 0o600)
    srv.listen(4)
    return srv


ADMIN_REFUSED = [0, 0.0]                        # round P12: refused connections, the last log line's time
INTERNAL_REFUSED = [0, 0.0]                     # round P12b: the internal API's


def peer_uid_ok(conn, uids, refused, what, flag):
    """Rounds P12 / P12b: a Unix socket's peer (SO_PEERCRED) must be one of UIDS (empty: any its file mode lets in).
    Landlock cannot stop a race server's connect() to a pathname socket on the box's kernel (ABI 2; RESOLVE_UNIX is
    ABI 9), and the race servers run as the hub's uid: so the uid is the guard. A refusal is logged at most once a
    minute, with the count (REFUSED: [count, the last line's time]). @return True when the peer may go on"""
    if not uids:
        return True
    try:
        _, uid, _ = struct.unpack("3i", conn.getsockopt(socket.SOL_SOCKET, socket.SO_PEERCRED, struct.calcsize("3i")))
    except (OSError, AttributeError):
        uid = -1
    if uid in uids:
        return True
    refused[0] += 1
    if time.time() - refused[1] >= 60:
        refused[1] = time.time()
        log(f"{what}: refused a connection from uid {uid} ({flag} {','.join(map(str, uids))}; "
            f"{refused[0]} refused so far)")
    return False


def admin_peer_ok(conn):
    """Round P12: --admin-uid: the admin socket's peer must be one of these uids (the alpha VPS: root, `sudo ssx3-ops
    admin`). @return True when the peer may send a command"""
    return peer_uid_ok(conn, ARGS.admin_uid, ADMIN_REFUSED, "admin", "--admin-uid")


def internal_peer_ok(conn):
    """Round P12b: --internal-uid: the internal API's peer must be one of these uids (the alpha VPS: the website's
    user, ssx3web; hub.env SSX3_WEB_UID). Checked right after the accept, before a thread starts or the connection
    takes one of the INTERNAL_CONNS slots, so a race server can neither call the API nor hold its slots; the bearer
    secret stays the second check. @return True when the peer may call"""
    return peer_uid_ok(conn, ARGS.internal_uid, INTERNAL_REFUSED, "internal API", "--internal-uid")


def admin_serve(srv):
    while not STOP.is_set():
        try:
            conn, _ = srv.accept()
        except OSError:
            return
        with conn:
            if not admin_peer_ok(conn):
                continue
            try:
                conn.settimeout(5)
                data = b""
                while b"\n" not in data and len(data) < 4096:
                    chunk = conn.recv(4096)
                    if not chunk:
                        break
                    data += chunk
                line = (data.decode("utf-8", "replace").strip().splitlines() or ["help"])[0]
                with LOCK:
                    out = ctl_command(line) if line.split()[0] not in ("exit", "approve") else \
                        f"{line.split()[0]}: not over the admin socket"
                log(f"admin: {line.split()[0]}")
                conn.sendall(out.encode("utf-8", "replace") + b"\n")
            except (OSError, IndexError):
                pass


CONNS = None


class HubServer(http.server.ThreadingHTTPServer):
    """The service's server. Round H5B: http.server binds with SO_REUSEADDR, which on Windows lets a second stub bind
    the port of one still serving it (an earlier ssx3_hub.bat's, its window left at its question): the calls then go
    to either. There the port is taken exclusively, so a second start fails at once."""
    daemon_threads = True
    request_queue_size = 64

    def process_request(self, request, client_address):
        """Round AH: at most --max-conns connections at once (a new one past it is closed at once)."""
        if not CONNS.acquire(blocking=False):
            self.shutdown_request(request)
            return
        try:
            super().process_request(request, client_address)
        except Exception:
            CONNS.release()
            raise

    def process_request_thread(self, request, client_address):
        try:
            super().process_request_thread(request, client_address)
        finally:
            CONNS.release()

    if os.name == "nt":
        allow_reuse_address = False

        def server_bind(self):
            self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
            super().server_bind()


def watch_ctl(servers):
    seen = None
    while not STOP.is_set():
        time.sleep(1)
        try:
            text = open(ARGS.ctl).read() if ARGS.ctl else ""
            key = (os.stat(ARGS.ctl).st_mtime_ns, text) if ARGS.ctl else None
        except OSError:
            continue
        if key == seen:
            continue
        seen = key
        lines = [ln.strip() for ln in text.splitlines() if ln.strip()]
        if "exit" in lines:
            break
        for ln in lines:                        # round H5: approve / deny / revoke / expire (the module's comment)
            if ARGS.admin_sock:                 # round AH, the alpha VPS (ssx3-ops ctl): the log gets the reply's
                if ln.split()[0] == "invite":   # first line, no file; an invite's code only through the socket
                    out = "invite: through the admin socket only (sudo ssx3-ops admin invite NOTE)"
                else:
                    with LOCK:
                        out = ctl_command(ln)
                log(f"ctl: {out.splitlines()[0] if out else ln.split()[0]}")
                continue
            with LOCK:
                out = ctl_command(ln)
            # round AH: each reply also goes to CTL.out (0600); an invite's code there only, never in the log
            log(f"ctl: {'invite: made (its code is in the .out file)' if ln.split()[0] == 'invite' else out}")
            try:
                fd = os.open(ARGS.ctl + ".out", os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o600)
                with os.fdopen(fd, "a") as f:
                    f.write(f"> {ln}\n{out}\n")
            except OSError:
                pass
    STOP.set()
    stop_races()
    for httpd in servers:
        httpd.shutdown()


def stop_races():
    """Every running race server is told to exit (the stub's exit, and round AH's SIGTERM: systemctl stop)."""
    with LOCK:
        for r in S.races.values():
            if r.proc and r.proc.poll() is None:
                try:
                    with open(os.path.join(r.dir, "server.ctl"), "w") as f:
                        f.write("exit\n")
                except OSError:
                    pass


def main():
    global ARGS, RECORDS
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--exe", help="the host exe that runs the race servers")
    ap.add_argument("--bind", default="127.0.0.1", metavar="ADDR[,ADDR...]",
                    help="round XH1: the IPv4 addresses to serve on (default 127.0.0.1); the first is the races' too")
    ap.add_argument("--port", type=int, default=47800)
    ap.add_argument("--runs", default=os.path.join(tempfile.gettempdir(), "ssx3_hub"))
    ap.add_argument("--ai-fill", type=float, default=60, help="Quick Match: AI riders fill after S s (default 60)")
    ap.add_argument("--vote", type=float, default=20, help="the Race Again vote's seconds (default 20)")
    ap.add_argument("--race-ports", default="37400", metavar="A[-B]",
                    help="the race servers' UDP ports: A and up (100 in turn), or round AH's range A-B (each race the "
                         "first free one; --max-races at most B - A + 1)")
    ap.add_argument("--race-minutes", type=float, default=12)
    ap.add_argument("--server-env", action="append", default=[], metavar="K=V")
    ap.add_argument("--code", help="the first lobby's code (tests)")
    ap.add_argument("--track", type=int, choices=range(len(POOL)), default=None,
                    help="tests: every lobby races POOL[N] (SSX 3 location N, 0-4)")
    ap.add_argument("--end-command", default="end",
                    help="round OL1b: the race server's end command (a line of its SSX3_CTL file; round OL1a's)")
    ap.add_argument("--end-grace", type=float, default=60.0,
                    help="round OL1b: seconds a server has to end after the end command, else it is told to exit")
    ap.add_argument("--showoff", type=int, choices=range(5, 14), default=None,
                    help="tests (round OM1a): every race is a Showoff at SSX 3 location N (5-13), two humans")
    ap.add_argument("--load-wait", type=int, default=60000,
                    help="ms after the first rider is loaded before the late ones start on AUTO (default 60000; "
                         "round OL4: sooner once every load not done has stalled)")
    ap.add_argument("--builds", default="", help="the X-SSX3-Build ids accepted, comma-separated (default: any)")
    ap.add_argument("--data", default="", help="the X-SSX3-Data hashes accepted, comma-separated (default: any)")
    ap.add_argument("--lobby-max", type=int, default=6, help="a lobby's members (tests: a full lobby sooner)")
    ap.add_argument("--member-timeout", type=float, default=30,
                    help="round HL (fork issue #6): an account with no event stream for S s leaves its lobby and "
                         "search (default 30; 0: never)")
    ap.add_argument("--bad-race-addr", action="store_true",
                    help="tests: race.ready names a port no server listens on (the client's 'server lost')")
    ap.add_argument("--ctl", help="stop when this file says exit; other lines are commands (approve, revoke, ...)")
    ap.add_argument("--state", help="keep accounts, names and sign-ins (hashes only) in this file across restarts")
    ap.add_argument("--access-ttl", type=float, default=900, help="an access token's seconds (default 900)")
    ap.add_argument("--refresh-ttl", type=float, default=30 * 86400, help="a refresh token's seconds (default 30 d)")
    ap.add_argument("--device-ttl", type=float, default=600, help="a device sign-in code's seconds (default 600)")
    ap.add_argument("--device-interval", type=int, default=5, help="the game's poll interval, s (default 5)")
    ap.add_argument("--auto-approve", type=float, default=-1, help="tests: approve device sign-ins after S s")
    ap.add_argument("--name-cooldown", type=float, default=30 * 86400, help="seconds between name changes")
    ap.add_argument("--preset", default="",
                    help="round HL2 (tests): every new lobby starts with these rules: a name (" + ", ".join(PRESETS)
                    + "), event=E/loc=N/format=F/heats=N/score=S/contact=C/start=N/session=S/finish=F, or @FILE")
    ap.add_argument("--test-force-event", choices=sorted(EVENT_CODES), default=None,
                    help="round HL2 (tests only): every race's descriptor takes this event's codes whatever the "
                         "course, and the stub's own checks let it through: the race server must refuse it")
    ap.add_argument("--records", default=None, metavar="FILE",
                    help="round LB1: the leaderboards' records, SQLite (default: results.db beside --state; without "
                         "--state, or :memory:, in memory)")
    ap.add_argument("--records-epoch", default="alpha",
                    help="round LB1: the epoch new runs go in (default alpha; a new one starts empty, the old ones "
                         "stay readable)")
    ap.add_argument("--records-epoch-label", default="", help="round LB1: the epoch's label (default: its id)")
    ap.add_argument("--records-dump", nargs="?", const="*", default=None, metavar="BOARD",
                    help="round LB1: print the records file's boards (or BOARD's rows) and exit (--state: the names)")
    ap.add_argument("--xp-rebuild", action="store_true",
                    help="round R1 (ops, offline, the hub stopped): every XP event again from the records' tables "
                         "(RANKED.md 7.2), each account's change printed first (--state: the names), then the events, "
                         "levels and unlocks replaced; for a fix to the backfill or a rule's code")
    ap.add_argument("--dry-run", action="store_true", help="round R1: with --xp-rebuild (R2: --ranked-replay), print "
                    "only")
    ap.add_argument("--ranked-season", choices=("new", "carry"), default="new",
                    help="round R2 (RANKED.md 3.5): with a new --records-epoch, new (the default) closes the open "
                         "ranked season and opens one under the epoch's id (the soft reset), carry keeps the open one")
    ap.add_argument("--ranked-duo-rp", type=int, default=RANKED_DUO_RP, metavar="RP",
                    help="round R2: a ranked Race duo's rank points at most this far apart (default 300: one tier)")
    ap.add_argument("--test-duos", action="store_true",
                    help="round R2 (tests only, until parties): POST /v1/queue {\"ranked\": \"race\", \"duo\": NAME} "
                         "searches as a duo with that rider")
    ap.add_argument("--ranked-queue", action="store_true",
                    help="round MM: the separate ranked queue (RANKED.md 4: POST /v1/queue with `ranked`, its windows, "
                         "early start, unranked offer, duos); off by default since the user merged casual and ranked "
                         "(every match of 2+ humans rated: round UR), kept for a future separate ranked mode")
    ap.add_argument("--ranked-level", type=int, default=0, metavar="N",
                    help="round R2: the ranked queue's level gate, stored with the open season (the alpha's 5; the "
                         "first public season's 10)")
    ap.add_argument("--ranked-replay", default="", metavar="SEASON",
                    help="round R2 (RANKED.md 7.3; ops, offline, the hub stopped, on the box): SEASON's ratings again "
                         "from their stored inputs, each rider's before / after printed (--state: the names), then "
                         "the ratings and rating events' numbers rewritten (not with --dry-run)")
    ap.add_argument("--model", choices=("bt", "pl"), default=None,
                    help="round R2: with --ranked-replay, another model (Q-R9)")
    ap.add_argument("--include-failed", action="store_true",
                    help="round R2: with --ranked-replay, the matches whose rating write failed too")
    ap.add_argument("--import-profile-prefs", default="", metavar="WEB_DB",
                    help="round R1 (RANKED.md 6.5; R4's deployment, once, the hub stopped): merge web.db's "
                         "profile_prefs (read-only) into --state's accounts, any hide winning, and mark the prefs "
                         "imported (until then every rider's stats are hidden to others)")
    ap.add_argument("--input-logs", default=None, metavar="DIR",
                    help="round L4: where the input logs of top-10 runs are kept (default: inputlogs/ beside --state; "
                         "without --state none are kept)")
    ap.add_argument("--input-logs-cap", type=float, default=512.0, metavar="MB",
                    help="round L4: the kept input logs' total size at most (default 512 MB; past it the logs of runs "
                         "no longer in a top 10 go first, oldest first)")
    ap.add_argument("--social", choices=("on", "off"), default="on",
                    help="round S1 (SOCIAL.md 7.7): friends, blocks and presence (off: the social calls answer 503 "
                         "social_off and /v1/status's features lack social)")
    ap.add_argument("--self-test", action="store_true")
    # round AH: the alpha hub (notes/online/ALPHA.md section 4)
    ap.add_argument("--alpha", action="store_true",
                    help="the alpha hub: Discord sign-in (DISCORD_CLIENT_ID / _SECRET / _REDIRECT_URI from the "
                         "environment), invites, limits; no test sign-ins")
    ap.add_argument("--http", default="", metavar="ADDR:PORT",
                    help="round AH: serve HTTP here only (the alpha: 127.0.0.1:47800 behind Caddy) instead of --bind")
    ap.add_argument("--race-addr", default="", help="round AH: the races' public IPv4 address (tokens name it)")
    ap.add_argument("--race-bind", default="", help="round AH: what race servers bind (default --race-addr; 0.0.0.0)")
    ap.add_argument("--max-races", type=int, default=0, help="round AH: races at once (0: no cap; a range: its size)")
    ap.add_argument("--crash-dir", default="", help="round AH: POST /v1/crash's reports (text, 0600)")
    ap.add_argument("--admin-sock", default="", help="round AH: the admin's Unix socket (tools/online/hub_admin.py)")
    ap.add_argument("--admin-uid", type=int, action="append", default=[], metavar="UID",
                    help="round P12: the admin socket answers only these uids (repeatable; the alpha VPS: 0, root's "
                         "ssx3-ops); default: any its file mode lets in")
    ap.add_argument("--sandbox", default="", metavar="PATH",
                    help="round P12 (Linux): start every race server through this launcher (race_sandbox.py: a "
                         "Landlock ruleset; ALPHA.md P12); the alpha VPS's start-hub passes it")
    ap.add_argument("--packs", default="", metavar="DIR",
                    help="round TO (alpha A7): the Track Packs set the lobbies offer: DIR/<game>/manifest.json and "
                         "DIR/<game>/DATA/WORLDS (ssx3-ops packs-build's folder; tools/tracks/convert_pack.py's)")
    ap.add_argument("--sandbox-ro", action="append", default=[], metavar="PATH",
                    help="round P12: another path the sandboxed race servers may read (the disc's folder is one)")
    ap.add_argument("--sandbox-optional", action="store_true",
                    help="round P12 (dev machines without Landlock only, never the alpha VPS): a race server runs "
                         "unsandboxed, logged, when the kernel has no Landlock; without it the launcher refuses")
    ap.add_argument("--trust-proxy", action="store_true",
                    help="round AH: a loopback peer's X-Forwarded-For is the caller (Caddy; on with --alpha)")
    ap.add_argument("--rate", default="10/20", metavar="R/B", help="round AH: calls a second / burst, per address "
                    "and per account (alpha)")
    ap.add_argument("--device-rate", type=int, default=5, help="round AH: sign-ins started a minute per address")
    ap.add_argument("--max-conns", type=int, default=256, help="round AH: HTTP connections at once")
    ap.add_argument("--discord-env", default="", metavar="FILE|-",
                    help="round DP2 (alpha): Discord's NAME=value lines from FILE or the standard input (-) instead "
                         "of the environment")
    ap.add_argument("--discord-base", default="",
                    help="round AH (tests): a fake Discord's base URL (tools/online/fake_discord.py)")
    ap.add_argument("--message", default="SSX 3 alpha", help="round AH: /v1/status's message (alpha)")
    ap.add_argument("--region", default="Alpha", help="round AH: /v1/status's region (alpha)")
    ap.add_argument("--download", default="", help="round AH: where a new build is (the Update needed message)")
    # round LB2 (fork issue #20): the website's internal API (HUB.md section 40)
    ap.add_argument("--internal-sock", default="", metavar="PATH",
                    help="round LB2: the website's internal API on this Unix socket (0660; off without it, and "
                         "without its secret); --exe may then be left out (a hub that runs no races, for tests)")
    ap.add_argument("--internal-secret", default="-", metavar="FILE|-",
                    help="round LB2: its bearer secret, the SSX3_INTERNAL_SECRET line (32+ characters) of NAME=value "
                         "lines in FILE or on the standard input (-, the default; read once with --discord-env -)")
    ap.add_argument("--internal-uid", type=int, action="append", default=[], metavar="UID",
                    help="round P12b: the internal API answers only these uids (repeatable; the alpha VPS: the "
                         "website's user, hub.env SSX3_WEB_UID); default: any its file mode lets in")
    ap.add_argument("--internal-writes", action="store_true",
                    help="round LB2: the internal API's writes (off: every write is 403 writes_off; D-WEB9: off on "
                         "the alpha until P12)")
    ap.add_argument("--fixture", default="", metavar="DIR",
                    help="round LB2: write the website's test data (DIR/state/hub_state.json, results.db, DIR/crash) "
                         "and exit")
    ap.add_argument("--fixture-packs", action="store_true",
                    help="round TO: with --fixture, also a made-up pack set (DIR/packs: run the hub with --packs "
                         "DIR/packs) and races on it: Track Packs boards, one of an older conversion (HUB.md 47.8)")
    ARGS = ap.parse_args()
    global CONNS
    CONNS = threading.BoundedSemaphore(max(8, ARGS.max_conns))
    m = re.fullmatch(r"(\d+)(?:-(\d+))?", ARGS.race_ports)
    if not m or not 1024 <= int(m.group(1)) <= 65535 or (m.group(2) and not int(m.group(1)) <= int(m.group(2))
                                                          <= min(65535, int(m.group(1)) + 63)):
        ap.error("--race-ports A or A-B (1024-65535, at most 64 ports)")
    ARGS.race_lo, ARGS.race_hi = int(m.group(1)), (int(m.group(2)) if m.group(2) else None)
    if ARGS.race_hi is not None:
        room = ARGS.race_hi - ARGS.race_lo + 1
        if ARGS.max_races > room:
            ap.error(f"--max-races {ARGS.max_races}: the range holds {room}")
        ARGS.max_races = ARGS.max_races or room
    S.max_races = max(0, ARGS.max_races)
    try:
        ARGS.rate = tuple(float(x) for x in ARGS.rate.split("/"))
        assert len(ARGS.rate) == 2 and ARGS.rate[0] > 0 and ARGS.rate[1] >= 1
    except (ValueError, AssertionError):
        ap.error("--rate R/B, e.g. 10/20")
    ARGS.device_rate = max(1, ARGS.device_rate)
    ARGS.bind = [a.strip() for a in ARGS.bind.split(",") if a.strip()]
    for a in ARGS.bind:                         # round XH1: IPv4 literals (a connect token holds IPv4 addresses)
        if not re.fullmatch(r"(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})", a) or \
                any(int(x) > 255 for x in a.split(".")) or a == "0.0.0.0":
            ap.error(f"--bind {a}: an IPv4 address of this PC (not 0.0.0.0)")
    if not ARGS.bind or len(set(ARGS.bind)) != len(ARGS.bind):
        ap.error("--bind: one or more different addresses")
    for k in ("race_addr", "race_bind"):        # round AH: IPv4 literals (race_bind may be 0.0.0.0)
        a = getattr(ARGS, k)
        if a and (not re.fullmatch(r"(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})", a) or any(int(x) > 255 for x in
                                                                                       a.split("."))
                  or (a == "0.0.0.0" and k == "race_addr")):
            ap.error(f"--{k.replace('_', '-')} {a}: an IPv4 address")
    if ARGS.alpha:
        why = alpha_config()
        if why:
            ap.error(why)
        if sys.platform.startswith("linux") and not no_dump():
            ap.error("--alpha: prctl(PR_SET_DUMPABLE, 0) failed")
    ARGS.trust_proxy = ARGS.trust_proxy or ARGS.alpha
    ARGS.race_addr = ARGS.race_addr or ARGS.bind[0]
    ARGS.race_bind = ARGS.race_bind or ARGS.race_addr
    if ARGS.preset:                             # round HL2: a preset's mistake is the launcher's message, at once
        try:
            preset_settings(ARGS.preset)
        except (ValueError, OSError, Fail) as e:
            ap.error(f"--preset {ARGS.preset}: {getattr(e, 'message', '') or e}")
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]{0,31}", ARGS.records_epoch):
        ap.error("--records-epoch: 1-32 of a-z, 0-9 and -")
    if os.environ.pop(INTERNAL_KEY, None) is not None:     # round LB2: never in an environment a race server inherits
        log(f"internal API: the environment's {INTERNAL_KEY} ignored and removed (its place: the standard input)")
    if ARGS.self_test:
        ARGS.ranked_queue = True                # (round MM: the suites test the ranked queue; one check turns it off)
        return self_test() or auth_self_test() or presence_self_test() or alpha_self_test() or tracks_self_test() \
            or records_self_test() or xp_self_test() or ranked_self_test() or inputlog_self_test() \
            or internal_self_test() or sandbox_self_test() or packs_self_test() or social_self_test() \
            or party_self_test() or matchmaking_self_test()
    if ARGS.fixture:                            # round LB2: the website's test data
        return records_fixture(ARGS.fixture, announce=True)
    if ARGS.ranked_replay:                      # round R2: offline (the hub stopped)
        path = ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(ARGS.state)), "results.db")
                                if ARGS.state else "")
        if not path or not os.path.isfile(path):
            ap.error("--ranked-replay: --records FILE (or --state beside it)")
        load_state()
        RECORDS = Records(path, ARGS.records_epoch, ARGS.records_epoch_label)
        n = ranked_replay(RECORDS, ARGS.ranked_replay, ARGS.model, ARGS.include_failed, ARGS.dry_run,
                          {a.id: a.name for a in S.accounts.values()})
        return 0 if n >= 0 else 1
    if ARGS.xp_rebuild or ARGS.import_profile_prefs:    # round R1: offline (the hub stopped)
        if ARGS.import_profile_prefs:
            if not ARGS.state or not os.path.isfile(ARGS.state) or not os.path.isfile(ARGS.import_profile_prefs):
                ap.error("--import-profile-prefs WEB_DB: --state FILE and web.db must exist")
            load_state()
            import_profile_prefs(ARGS.import_profile_prefs)
            return 0
        path = ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(ARGS.state)), "results.db")
                                if ARGS.state else "")
        if not path or not os.path.isfile(path):
            ap.error("--xp-rebuild: --records FILE (or --state beside it)")
        load_state()
        RECORDS = Records(path, ARGS.records_epoch, ARGS.records_epoch_label)
        boards_refresh()
        return xp_rebuild(RECORDS, ARGS.dry_run, {a.id: a.name for a in S.accounts.values()})
    if ARGS.records_dump is not None:           # round LB1: offline, read-only
        path = ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(ARGS.state)), "results.db")
                                if ARGS.state else "")
        if not path or not os.path.isfile(path):
            ap.error("--records-dump: --records FILE (or --state beside it)")
        load_state()
        RECORDS = Records(path, ARGS.records_epoch, readonly=True)
        boards_refresh()                        # round TO: the Track Packs boards the file holds
        return records_dump(None if ARGS.records_dump == "*" else ARGS.records_dump)
    if (ARGS.exe and not os.path.isfile(ARGS.exe)) or (not ARGS.exe and not ARGS.internal_sock):
        ap.error("--exe: the host exe (ssx3_host.exe) is required (round LB2: not with --internal-sock: a hub that "
                 "runs no races)")
    if ARGS.port == 0 and len(ARGS.bind) > 1 and not ARGS.http:
        ap.error("--port 0: one --bind address")
    if ARGS.exe:
        ARGS.exe = os.path.abspath(ARGS.exe)
    if ARGS.exe and "SSX3_ISO" not in os.environ:
        iso = os.path.join(os.path.dirname(ARGS.exe), "iso_path.txt")
        if os.path.isfile(iso):
            os.environ["SSX3_ISO"] = open(iso).read().strip()
    if ARGS.sandbox:                            # round P12
        if not os.path.isfile(ARGS.sandbox) or os.name == "nt":
            ap.error("--sandbox: the launcher (race_sandbox.py), on Linux")
        ARGS.sandbox = os.path.abspath(ARGS.sandbox)
    servers = []
    if ARGS.http:                               # round AH: one address only (the alpha: loopback behind Caddy)
        ARGS.bind, ARGS.port = [ARGS.http.rsplit(":", 1)[0]], int(ARGS.http.rsplit(":", 1)[1])
    for addr in ARGS.bind:                      # round H5B: the port first (a running stub's runs stay)
        try:
            servers.append(HubServer((addr, ARGS.port), Handler))
        except OSError as e:
            log(f"hub_stub: cannot serve on {addr}:{ARGS.port} (another hub_stub still running?"
                f"{' not an address of this PC?' if addr != '127.0.0.1' else ''}): {e}")
            for httpd in servers:
                httpd.server_close()
            return 2
    ARGS.port = servers[0].server_address[1]    # (round LB2: --port 0, a free port: the tests')
    if not ARGS.alpha:                          # round AH: the alpha keeps its runs (a timer deletes old ones)
        shutil.rmtree(ARGS.runs, ignore_errors=True)
    os.makedirs(ARGS.runs, exist_ok=True)
    if ARGS.crash_dir:
        os.makedirs(ARGS.crash_dir, mode=0o700, exist_ok=True)
    load_state()
    load_social()                               # round S1: the social file, after the accounts
    RECORDS = records_open()                    # round LB1 (fork issue #20)
    ranked_startup()                            # round R2: --ranked-level, the ranked queue's memory
    packs_load(ARGS.packs)                      # round TO: the Track Packs catalogue and its boards
    isrv = internal_start() if ARGS.internal_sock else None     # round LB2: the website's internal API
    if ARGS.admin_sock:
        threading.Thread(target=admin_serve, args=(admin_listen(ARGS.admin_sock),), daemon=True).start()
    S.port = ARGS.port
    threading.Thread(target=queue_tick, daemon=True).start()
    threading.Thread(target=auth_tick, daemon=True).start()
    threading.Thread(target=presence_tick, daemon=True).start()     # round HL (fork issue #6)
    threading.Thread(target=social_tick, daemon=True).start()       # round S1: presence pushes, expiries, saves
    threading.Thread(target=watch_ctl, args=(servers,), daemon=True).start()
    for httpd in servers[1:]:                   # round XH1: --bind's other addresses
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
    log(f"hub_stub: {' and '.join(f'http://{a}:{ARGS.port}/v1' for a in ARGS.bind)} "
        f"(AEAD: {'cryptography' if _Crypto else 'Python'}), race servers on {ARGS.race_addr}"
        f"{' (bound ' + ARGS.race_bind + ')' if ARGS.race_bind != ARGS.race_addr else ''}, races from "
        f"{ARGS.exe or 'nowhere (no --exe)'}, runs in {ARGS.runs}, AI fill {ARGS.ai_fill:g} s"
        + (f"; ALPHA: Discord sign-in{' (fake: ' + ARGS.discord_base + ')' if ARGS.discord_base else ''}, "
           f"{S.max_races or 'no'} race cap, ports {ARGS.race_ports}, {len(S.invites)} invites" if ARGS.alpha else ""))
    if ARGS.exe:                                # round P12: the race servers' sandbox, once at the start
        log(sandbox_status())
    if os.name != "nt":                         # round AH: docker stop's SIGTERM (with --init) ends it cleanly
        signal.signal(signal.SIGTERM, lambda *a: threading.Thread(target=servers[0].shutdown, daemon=True).start())
    try:
        servers[0].serve_forever()
    except KeyboardInterrupt:
        pass
    STOP.set()
    if isrv is not None:
        internal_stop(isrv)
    stop_races()
    if ARGS.alpha:                              # (their exits within a few seconds; the container's end takes the rest)
        end = time.monotonic() + 10
        while time.monotonic() < end and any(r.proc and r.proc.poll() is None for r in list(S.races.values())):
            time.sleep(0.25)
    log("hub_stub: stopped")
    return 0


if __name__ == "__main__":
    sys.exit(main())
