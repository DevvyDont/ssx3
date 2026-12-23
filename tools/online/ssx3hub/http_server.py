"""The hub's HTTP server: a request from its connection to api.route and back (Handler), the rate limits, the event
streams, and the sign-in pages a browser opens.
"""
import hashlib
import html
import http.server
import ipaddress
import json
import os
import queue
import select
import socket
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

from . import (
    accounts, api, career, career_boards, core, discord_signin, presence, profiles, ranked_queue, records, replays,
    signin, social)


KEEPALIVE = 10                                   # an event stream's keep-alive, seconds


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
    if core.ARGS.alpha:
        wait = LIMITS.take(key, rate, burst)
        if wait > 0:
            raise core.Fail(429, "rate_limited", "Too many requests. Wait a moment.",
                            {"retry_ms": int(wait * 1000) + 1})


class Handler(http.server.BaseHTTPRequestHandler):
    server_version = "hub_stub/1"
    timeout = 15                                # round AH: a request's reads time out (a slow sender is dropped)

    def log_message(self, fmt, *a):
        pass

    def bearer(self):
        h = self.headers.get("Authorization", "")
        return h[7:] if h.startswith("Bearer ") else ""

    def account(self):
        return signin.access_account(self.bearer())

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
        if core.ARGS.trust_proxy and peer in ("127.0.0.1", "::1"):
            xff = self.headers.get("X-Forwarded-For", "").split(",")[-1].strip()
            if xff:
                return xff[:64]
        return peer

    def alpha_page(self, status, msg, body="", location=""):
        """Round AH: the alpha's sign-in pages (no scripts, no outside resources, not framed, never cached)."""
        data = discord_signin.ALPHA_PAGE.format(msg=html.escape(msg), body=body).encode()
        self.send_response(303 if location else status)
        if location:
            self.send_header("Location", location)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("X-Frame-Options", "DENY")
        auth = urllib.parse.urlsplit(discord_signin.DISCORD["authorize"])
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
                                       "Type the code the game shows.",
                                       discord_signin.DEVICE_FORM.format(code=html.escape(code)))
            if path == "/device" and method == "POST":
                rate_check(("flow", rate_addr(self.addr())), core.ARGS.device_rate / 60.0, core.ARGS.device_rate)
                code = form.get("code", [""])[0][:12]
                with core.LOCK:
                    try:
                        url = discord_signin.flow_start(code)
                    except core.Fail as f:
                        return self.alpha_page(f.status, f.message,
                                               discord_signin.DEVICE_FORM.format(code=html.escape(code)))
                return self.alpha_page(303, "On to Discord.", "", url)
            if path == "/auth/discord/callback" and method == "GET":
                return self.alpha_page(*discord_signin.flow_callback(query))
            if path == "/auth/invite" and method == "POST":
                rate_check(("invite", rate_addr(self.addr())), core.ARGS.device_rate / 60.0,
                           core.ARGS.device_rate)  # 5 a minute
                with core.LOCK:
                    return self.alpha_page(*discord_signin.flow_invite(form))
        except core.Fail as f:
            return self.alpha_page(f.status, f.message)
        return self.alpha_page(404, "No such page.")

    def page(self, msg, code=""):
        data = signin.PAGE.format(msg=html.escape(msg), code=html.escape(code)).encode()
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
            core.log(f"hub: {type(e).__name__} in {method} {self.path[:80]!r}: {str(e)[:120]}")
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
        if n > (api.CRASH_MAX + 4096 if path == "/v1/crash" else api.BODY_MAX):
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
        if core.ARGS.alpha and path in ("/device", "/auth/discord/callback", "/auth/invite"):
            return self.alpha_pages(method, path, split.query, raw)
        if path == "/device":                   # round H5: the sign-in page (the stand-in for Discord / email)
            if method == "GET":
                code = urllib.parse.parse_qs(split.query).get("code", [""])[0][:12]
                return self.page("Confirm the code the game shows." if code else "Type the code the game shows.",
                                 code)
            form = urllib.parse.parse_qs(raw.decode(errors="replace"))
            with core.LOCK:
                ok, msg = signin.approve(form.get("code", [""])[0], form.get("identity", [""])[0],
                                         form.get("action", [""])[0] == "deny")
            return self.page(msg, "" if ok else form.get("code", [""])[0][:12])
        try:
            body = json.loads(raw) if raw else {}
            if not isinstance(body, dict):
                raise ValueError("not an object")
            api.check_fields(body)              # round AH: each known field's type
        except (ValueError, RecursionError):
            return self.reply(400, {"error": "bad_request", "message": "The body is not a JSON object."})
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message))
        try:
            rate_check(("ip", rate_addr(self.addr())), core.ARGS.rate[0], core.ARGS.rate[1])  # round AH: per address
            if path == "/v1/auth/device" and method == "POST":
                rate_check(("device", rate_addr(self.addr())), core.ARGS.device_rate / 60.0, core.ARGS.device_rate)
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message))
        if path == "/v1/events" and method == "GET":
            return self.events()
        if path in ("/v1/records", "/v1/me/records") or path.startswith("/v1/records/"):
            return self.records_call(method, path, split.query)     # round LB1: public reads (no sign-in, no LOCK)
        if career.CTM is not None and (path == "/v1/progress" or path.startswith("/v1/progress/")):
            return self.records_call(method, path, split.query)     # round K8: the progress boards (--ctm only)
        if path == "/v1/me/profile" or (path.startswith("/v1/riders/") and path.endswith("/profile")):
            return self.profile_call(method, path, split.query)     # round R1: the profiles' reads
        if path.startswith("/v1/ranked/"):
            return self.ranked_call(method, path, split.query)      # round R2: the ladders
        if path == "/v1/riders/recent":
            return self.recent_call(method)                         # round S1: Recent riders (results.db)
        if path == "/v1/me/replays" or path.startswith("/v1/replays/"):
            return self.replays_call(method, path)                  # round RP2: replays (results.db)
        if path == "/v1/career/file" and method == "GET" and career.CTM is not None:
            return self.career_file_call(split.query)               # round K4: a career file (bytes)
        core.BUILD.set(self.headers.get("X-SSX3-Build", "")[:64])
        core.DATA.set(self.headers.get("X-SSX3-Data", "")[:16])
        core.FEATURES.set(self.headers.get("X-SSX3-Features", "")[:256])  # round TV1 (HUB.md 63.1)
        if path == "/v1/auth/dev" and method == "POST" and core.ARGS.alpha:  # round AH: no test names in the alpha
            return self.reply(404, {"error": "not_found", "message": "No call POST /v1/auth/dev."})
        if path == "/v1/auth/dev" and method == "POST":
            try:
                api.check_client(None, core.BUILD.get(), "", False)
            except core.Fail as f:
                return self.reply(f.status, {"error": f.word, "message": f.message})
            return self.sign_in(body)
        try:
            with core.LOCK:
                if path.startswith("/v1/auth/") and method == "POST":   # round H5: no bearer needed
                    api.check_client(None, core.BUILD.get(), "", False)
                    obj = self.auth(path[9:], body)
                else:
                    acc = self.account()
                    if acc is not None:                         # round AH: per account
                        rate_check(("acc", acc.id), core.ARGS.rate[0], core.ARGS.rate[1])
                    obj = api.route(method, path, acc, body)
            self.reply(200, obj)
        except core.Fail as f:
            self.reply(f.status, dict(f.extra, error=f.word, message=f.message))

    def records_call(self, method, path, query):
        """Round LB1 (fork issue #20): the records' reads, the API v1 (docs/online/LEADERBOARDS.md section 9).
        GET /v1/records, /v1/records/{board} (public: no sign-in; around=me needs the access token), /v1/me/records
        (the access token). Never an account id in a reply. Public replies: Cache-Control public, max-age=60, and an
        ETag (If-None-Match: 304); a reply for a signed-in viewer (its rows marked `you`): private, no-store."""
        if method != "GET":
            return self.reply(405, {"error": "not_allowed", "message": "The records are read-only."})
        if records.RECORDS is None:
            return self.reply(503, {"error": "records_off", "message": "The records are off on this service."})
        q = urllib.parse.parse_qs(query, keep_blank_values=True)

        def arg(k, default=""):
            return q.get(k, [default])[0]
        acc = None
        if self.bearer():
            with core.LOCK:
                acc = self.account()
        p = path.strip("/").split("/")
        try:
            epoch = records.records_epoch(arg("epoch"))
            if p == ["v1", "me", "records"]:
                if acc is None:
                    raise core.Fail(401, "signed_out", "Sign in first.")
                obj = records.bests_json(acc.id, epoch)
            elif p == ["v1", "records"]:
                obj = records.boards_json(epoch, records.records_top(arg("top")))  # (round WLB: top=)
            elif p[:2] == ["v1", "progress"] and career.CTM is not None:  # round K8 (--ctm): the progress boards
                around = arg("around")
                if around not in ("", "me"):
                    raise core.Fail(400, "bad_request", "around: me (the signed-in rider) only.")
                if around and acc is None:
                    raise core.Fail(401, "signed_out", "Sign in first (around=me).")
                obj = career_boards.ctm_progress_read(p[2:], arg, acc.id if acc else None, acc.id if around else None)
            elif len(p) == 3 and p[:2] == ["v1", "records"] and urllib.parse.unquote(p[2]) in records.BOARDS:
                offset, limit = records.records_paging(arg)
                around = arg("around")
                if around not in ("", "me"):
                    raise core.Fail(400, "bad_request", "around: me (the signed-in rider) only.")
                if around and acc is None:
                    raise core.Fail(401, "signed_out", "Sign in first (around=me).")
                obj = records.board_json(urllib.parse.unquote(p[2]), epoch, offset, limit, acc.id if acc else None,
                                         acc.id if around else None)
            else:
                raise core.Fail(404, "not_found", "No such board." if p[:2] == ["v1", "records"] else "No such call.")
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message),
                              {"Cache-Control": "no-store"})
        if acc is not None:
            return self.reply(200, obj, {"Cache-Control": "private, no-store"})
        tag = api.json_etag(obj)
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
        if records.RECORDS is None:
            return self.reply(503, {"error": "records_off", "message": "The records are off on this service."})
        q = urllib.parse.parse_qs(query, keep_blank_values=True)
        season = q.get("season", [""])[0][:32]
        acc = None
        if self.bearer():
            with core.LOCK:
                acc = self.account()
        p = path.strip("/").split("/")
        try:
            if p == ["v1", "me", "profile"]:
                if acc is None:
                    raise core.Fail(401, "signed_out", "Sign in first.")
                obj = profiles.profile_json(acc, acc.id, private=True, season=season or None)
            elif len(p) == 4 and p[:2] == ["v1", "riders"] and p[3] == "profile":
                with core.LOCK:
                    who = accounts.name_owner(urllib.parse.unquote(p[2])[:64])
                if who is None:
                    raise core.Fail(404, "not_found", "No such rider.")
                obj = profiles.profile_json(who, acc.id if acc else None, season=season or None)
            else:
                raise core.Fail(404, "not_found", "No such call.")
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        if acc is not None:
            return self.reply(200, obj, {"Cache-Control": "private, no-store"})
        tag = api.json_etag(obj)
        head = {"Cache-Control": "public, max-age=60", "ETag": tag}
        if tag in [x.strip() for x in self.headers.get("If-None-Match", "").split(",")]:
            return self.reply(304, None, head)
        return self.reply(200, obj, head)

    def ranked_call(self, method, path, query):
        """Round R2 (RANKED.md 6.2): GET /v1/ranked/{ladder} (public; with the access token the viewer's row is `you`
        and around=me works): ?season=, page, limit, around=me. Never an account id. Caching as the profiles'."""
        if method != "GET":
            return self.reply(405, {"error": "not_allowed", "message": "The ladders are read-only."})
        if records.RECORDS is None:
            return self.reply(503, {"error": "records_off", "message": "The records are off on this service."})
        q = urllib.parse.parse_qs(query, keep_blank_values=True)

        def arg(k, default=""):
            return q.get(k, [default])[0]
        acc = None
        if self.bearer():
            with core.LOCK:
                acc = self.account()
        p = path.strip("/").split("/")
        try:
            if len(p) != 3:
                raise core.Fail(404, "not_found", "No such call.")
            page, limit = ranked_queue.ranked_paging(arg)
            around = arg("around")
            if around not in ("", "me"):
                raise core.Fail(400, "bad_request", "around: me (the signed-in rider) only.")
            if around and acc is None:
                raise core.Fail(401, "signed_out", "Sign in first (around=me).")
            obj = ranked_queue.ranked_ladder_json(p[2], arg("season")[:32] or None, acc.id if acc else None, page,
                                                  limit,
                                                  acc.id if around else None)
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        if acc is not None:
            return self.reply(200, obj, {"Cache-Control": "private, no-store"})
        tag = api.json_etag(obj)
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
                raise core.Fail(405, "not_allowed", "Recent riders are read-only.")
            with core.LOCK:
                acc = self.account()
                if acc is None:
                    raise core.Fail(401, "signed_out", "Sign in first.")
                rate_check(("acc", acc.id), core.ARGS.rate[0], core.ARGS.rate[1])
                acc.seen = time.monotonic()
                social.social_gate(acc)
                if records.RECORDS is None:
                    raise core.Fail(503, "records_off",
                                    "The records are off on this service: your lobby's riders only.",
                                    social.recent_json(acc, []))
            rows = social.recent_rows(acc.id, time.time())
            with core.LOCK:
                obj = social.recent_json(acc, rows)
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        return self.reply(200, obj, {"Cache-Control": "private, no-store"})

    def replays_call(self, method, path):
        """Round RP2 (REPLAYS.md 8): GET /v1/replays/{code} (the match, its riders' names, whether it plays on the
        caller's build: X-SSX3-Build), GET /v1/replays/{code}/log (the file), PUT / DELETE /v1/replays/{code}/save
        (a rider of the match; 20 each), GET /v1/me/replays (recent and saved). Signed in. The records are read
        outside LOCK (their rule: never LOCK inside them). A by-code call counts against the lookups' limit (30 a
        minute per account and per address, then 10 minutes locked: 429); an unknown, expired, removed or malformed
        code answers 404 alike; a log not in yet 409 not_ready (the race server writes it at its exit)."""
        p = path.strip("/").split("/")
        try:
            with core.LOCK:
                acc = self.account()
                if acc is None:
                    raise core.Fail(401, "signed_out", "Sign in first.")
                rate_check(("acc", acc.id), core.ARGS.rate[0], core.ARGS.rate[1])
                acc.seen = time.monotonic()
            if not replays.replays_on():
                raise core.Fail(503, "replays_off", "Replays are off on this service.")
            build = self.headers.get("X-SSX3-Build", "")[:64]
            if p == ["v1", "me", "replays"]:
                if method != "GET":
                    raise core.Fail(405, "not_allowed",
                                    "Your replays are read here; save one: PUT /v1/replays/{code}/save.")
                return self.reply(200, replays.replays_mine(acc.id, build), {"Cache-Control": "private, no-store"})
            sub = p[3] if len(p) == 4 else "" if len(p) == 3 else None
            if sub not in ("", "log", "save"):
                raise core.Fail(404, "not_found", "No such call.")
            if (sub == "save") != (method in ("PUT", "DELETE")) or (sub != "save" and method != "GET"):
                raise core.Fail(405, "not_allowed", "GET a replay or its log; PUT or DELETE its save.")
            replays.replay_limit(("replay-acc", acc.id), ("replay-addr", rate_addr(self.addr())))
            code = replays.replay_code(urllib.parse.unquote(p[2]))
            if sub == "save":
                changed, got = replays.replay_save(acc, code, method == "PUT")
                with core.LOCK:
                    obj = {"replay": replays.replay_json(got, acc.id, build), "changed": changed}
                return self.reply(200, obj, {"Cache-Control": "private, no-store"})
            got = replays.replay_lookup(code)
            if got is None:
                raise core.Fail(404, "not_found", replays.REPLAY_GONE)
            if sub == "":
                with core.LOCK:                 # (today's names: rider_shown reads the accounts)
                    obj = {"replay": replays.replay_json(got, acc.id, build)}
                return self.reply(200, obj, {"Cache-Control": "private, no-store"})
            rp = got[0]
            if rp["file"] is None:
                raise core.Fail(409, "not_ready", "The replay is still being saved. Try again in a moment.",
                                {"retry_ms": 2000})
            data = None
            for d in (replays.replays_dir(), replays.replays_saved_dir()):
                try:
                    with open(os.path.join(d, rp["file"]), "rb") as f:
                        data = f.read()
                    break
                except (OSError, TypeError):
                    continue
            if data is None:
                raise core.Fail(404, "not_found", replays.REPLAY_GONE)
            return self.reply_file(data, f"{rp['code']}.ssx3il", rp["sha256"] or hashlib.sha256(data).hexdigest())
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})

    def career_file_call(self, query):
        """Round K4: GET /v1/career/file?hash=H (ctm_file_call), signed in: the bytes, or the error object."""
        with core.LOCK:
            acc = self.account()
            if acc is None:
                return self.reply(401, {"error": "signed_out", "message": "Sign in first."})
            try:
                rate_check(("acc", acc.id), core.ARGS.rate[0], core.ARGS.rate[1])
            except core.Fail as f:
                return self.reply(f.status, dict(f.extra, error=f.word, message=f.message))
        st, obj = career.ctm_file_call(acc, query)
        if st != 200:
            return self.reply(st, obj, {"Cache-Control": "no-store"})
        return self.reply_file(obj, f"{query[-64:]}.ssx3car", hashlib.sha256(obj).hexdigest())

    def reply_file(self, data, name, sha):
        """Round RP2: a replay's log (application/octet-stream; ETag: its sha256's first 32 hex digits; 304 for a
        matching If-None-Match). It never changes, so a client may keep it."""
        tag = f'"{sha[:32]}"'
        hit = tag in [x.strip() for x in self.headers.get("If-None-Match", "").split(",")]
        self.send_response(304 if hit else 200)
        self.send_header("Content-Type", "application/octet-stream")
        self.send_header("Content-Length", "0" if hit else str(len(data)))
        self.send_header("Content-Disposition", f'attachment; filename="{name}"')
        self.send_header("Cache-Control", "private, max-age=86400")
        self.send_header("ETag", tag)
        self.send_header("X-SSX3-Sha256", sha)
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Connection", "close")
        self.end_headers()
        if not hit:
            self.wfile.write(data)

    def auth(self, what, body):
        """POST /v1/auth/device, /device/token, /refresh, /logout (round H5). Under LOCK."""
        if what == "device":
            return signin.device_start(body, "%s:%d" % self.connection.getsockname()[:2])
        if what == "device/token":
            return signin.device_token(body)
        if what == "refresh":
            return signin.refresh_tokens(str(body.get("refresh") or ""), bool(body.get("boot")))
        if what == "logout":
            fam = core.S.refresh.get(signin.digest(str(body.get("refresh") or "")))
            t = core.S.tokens.get(self.bearer())
            fam = fam or (t[2] if t else None)
            if fam is not None:
                signin.revoke_family(fam, "signed out")
                presence.leave_everything(fam.acc)
            return {}
        raise core.Fail(404, "not_found", f"No call POST /v1/auth/{what}.")

    def sign_in(self, body):
        """The stand-in for H5's sign-in: a rider name, or one picked; the same name is the same account."""
        name = str(body.get("name") or "")
        with core.LOCK:
            if name and accounts.name_problem(name, dev=True):
                return self.reply(400, {"error": "not_allowed", "message": "Names are 3-12 letters, digits, - or _."})
            owner = accounts.name_owner(name) if name else None
            if owner is not None and owner.provider != "dev":     # round H5: a signed-in account's name is its own
                return self.reply(409, {"error": "name_taken", "message": "That name belongs to a signed-in account."})
            if owner is None and name and accounts.name_held(name):  # round S1: a released name's 30-day hold
                return self.reply(409, {"error": "name_taken", "message": "That name is held for its old owner."})
            acc = owner
            if acc is None:
                acc = accounts.Account(core.S.next_id, name or f"Rider{core.S.next_id}")
                core.S.next_id += 1
                core.S.accounts[acc.id] = acc
                core.log(f"account {acc.id}: {acc.name}")
                if core.ARGS.keep_runs:
                    accounts.save_state()           # (round K16: account_lasts)
            for k in [k for k, (a, _, _) in core.S.tokens.items() if a is acc]:
                del core.S.tokens[k]                # one test sign-in at a time per name, as before
            if body.get("boot"):                    # round HL (fork issue #6): the game's first sign-in
                presence.drop_stale(acc, "a new game session", boot=True)
            self.reply(200, signin.issue(acc, None))

    def events(self):
        token = self.bearer()
        with core.LOCK:
            acc = signin.access_account(token)
        if acc is None:
            return self.reply(401, {"error": "signed_out"})
        q = queue.Queue()
        with core.LOCK:
            if acc.events is not None:          # round AH: one stream per account: a new one closes the old
                acc.events.put((None, None))
            acc.events = q
            social.social_stream_open(acc)      # round S1: its last snapshot's hash forgotten (SOCIAL.md 3.2)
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
            while not core.STOP.is_set():
                try:
                    kind, data = q.get(timeout=1)
                except queue.Empty:
                    if self.peer_gone():        # round HL (fork issue #6): the game closed (its end of the stream)
                        break
                    idle += 1
                    if idle < KEEPALIVE:
                        continue
                    idle = 0
                    with core.LOCK:
                        live = signin.access_account(token) is acc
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
            with core.LOCK:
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
