#!/usr/bin/env python3
"""fake_discord.py: a loopback stand-in for Discord's OAuth2 (round AH; tests only; notes/online/HUB.md section 34).

The alpha hub (tools/online/hub_stub.py --alpha --discord-base http://127.0.0.1:PORT) signs testers in with Discord's
authorization-code flow (docs.discord.com/developers/topics/oauth2). This serves the three calls it makes, with
Discord's shapes:
  GET  /oauth2/authorize?response_type=code&client_id&scope=identify&state&redirect_uri: the consent page's answer, a
       302 to redirect_uri?code=..&state=.. (the user: the query's login_as=ID:NAME, which only tests add; "deny":
       error=access_denied, as a user's Cancel);
  POST /api/v10/oauth2/token (form: grant_type=authorization_code, code, redirect_uri; the client id and secret as
       HTTP Basic): {access_token, token_type, expires_in, refresh_token, scope}; a code works once, for 60 s, with the
       redirect_uri it was given for;
  GET  /api/v10/users/@me (Authorization: Bearer): {id, username, global_name, discriminator, avatar}.
It also plays the browser (browse(): the hub's /device page, Continue with Discord, the consent, the callback and the
invite page), so a test signs in end to end with no person and no real Discord.

    fake_discord.py --port P --client-id ID --secret S --redirect URL [--hub URL --watch DIR [--invites FILE]]

--watch DIR (tools/online/hub_check.sh --alpha): every new "http: sign-in code XXXX-XXXX" in DIR/*/client.log is
signed in as that folder's rider (a Discord id made from its name), with the invite FILE gives that folder ("ROLE
CODE" lines, read when needed) on a first sign-in. No real secret is ever used here: the client id and secret are
the test's own values.
"""
import argparse
import base64
import glob
import hashlib
import http.server
import json
import os
import re
import secrets
import sys
import threading
import time
import urllib.error
import urllib.parse
import urllib.request


class Fake:
    def __init__(self, client_id, secret, redirect):
        self.client_id, self.secret, self.redirect = client_id, secret, redirect
        self.codes, self.tokens, self.mu = {}, {}, threading.Lock()
        self.calls = []                         # (call, outcome): what the tests check


def make_handler(fake):
    class Handler(http.server.BaseHTTPRequestHandler):
        def log_message(self, fmt, *a):
            pass

        def send(self, status, obj=None, location=""):
            data = json.dumps(obj).encode() if obj is not None else b""
            self.send_response(status)
            if location:
                self.send_header("Location", location)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def do_GET(self):
            u = urllib.parse.urlsplit(self.path)
            q = {k: v[0] for k, v in urllib.parse.parse_qs(u.query).items()}
            if u.path == "/oauth2/authorize":
                ok = (q.get("response_type") == "code" and q.get("client_id") == fake.client_id
                      and "identify" in q.get("scope", "").split() and q.get("redirect_uri") == fake.redirect)
                fake.calls.append(("authorize", "ok" if ok else "refused"))
                if not ok:
                    return self.send(400, {"error": "invalid_request"})
                back = q["redirect_uri"] + "?"
                who = q.get("login_as", "1000:tester")
                if who == "deny":
                    return self.send(302, None, back + urllib.parse.urlencode(
                        {"error": "access_denied", "error_description": "The resource owner denied the request",
                         "state": q.get("state", "")}))
                code = secrets.token_urlsafe(16)
                with fake.mu:
                    fake.codes[code] = (who, q["redirect_uri"], time.time() + 60)
                return self.send(302, None, back + urllib.parse.urlencode({"code": code, "state": q.get("state", "")}))
            if u.path == "/api/v10/users/@me":
                h = self.headers.get("Authorization", "")
                with fake.mu:
                    who = fake.tokens.get(h[7:]) if h.startswith("Bearer ") else None
                fake.calls.append(("me", "ok" if who else "refused"))
                if not who:
                    return self.send(401, {"message": "401: Unauthorized", "code": 0})
                uid, _, name = who.partition(":")
                return self.send(200, {"id": uid, "username": name.lower(), "global_name": name, "discriminator": "0",
                                       "avatar": None})
            return self.send(404, {"message": "404: Not Found", "code": 0})

        def do_POST(self):
            u = urllib.parse.urlsplit(self.path)
            n = int(self.headers.get("Content-Length") or 0)
            form = {k: v[0] for k, v in urllib.parse.parse_qs(self.rfile.read(n).decode()).items()}
            if u.path != "/api/v10/oauth2/token":
                return self.send(404, {"message": "404: Not Found", "code": 0})
            basic = self.headers.get("Authorization", "")
            want = "Basic " + base64.b64encode(f"{fake.client_id}:{fake.secret}".encode()).decode()
            if basic != want or self.headers.get("Content-Type") != "application/x-www-form-urlencoded":
                fake.calls.append(("token", "bad client"))
                return self.send(401, {"error": "invalid_client"})
            with fake.mu:
                who, redirect, until = fake.codes.pop(form.get("code", ""), (None, "", 0))
            if form.get("grant_type") != "authorization_code" or who is None or time.time() > until \
                    or form.get("redirect_uri") != redirect:
                fake.calls.append(("token", "bad grant"))
                return self.send(400, {"error": "invalid_grant"})
            access = secrets.token_urlsafe(24)
            with fake.mu:
                fake.tokens[access] = who
            fake.calls.append(("token", "ok"))
            return self.send(200, {"access_token": access, "token_type": "Bearer", "expires_in": 604800,
                                   "refresh_token": secrets.token_urlsafe(24), "scope": "identify"})
    return Handler


def serve(port, client_id, secret, redirect):
    """Starts the fake on 127.0.0.1:PORT (0: any). @return (the Fake, the server, its base URL)"""
    fake = Fake(client_id, secret, redirect)
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", port), make_handler(fake))
    httpd.daemon_threads = True
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    return fake, httpd, f"http://127.0.0.1:{httpd.server_address[1]}"


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *a, **k):
        return None


OPENER = urllib.request.build_opener(NoRedirect)


def fetch(url, form=None, headers=None):
    """One browser request, no redirect followed. @return (status, Location, body text)"""
    data = urllib.parse.urlencode(form).encode() if form is not None else None
    req = urllib.request.Request(url, data=data, headers=dict(headers or {}))
    try:
        with OPENER.open(req, timeout=15) as r:
            return r.status, r.headers.get("Location", ""), r.read().decode(errors="replace")
    except urllib.error.HTTPError as e:
        return e.code, e.headers.get("Location", ""), e.read().decode(errors="replace")


def msg_of(page):
    m = re.search(r'<p class="msg">(.*?)</p>', page, re.S)
    return re.sub(r"\s+", " ", m.group(1)).strip() if m else page[:120]


def browse(hub, user_code, who, invite="", headers=None):
    """The browser's sign-in on the hub's pages as Discord user WHO ("ID:NAME", or "deny" for Cancel), with INVITE on
    the invite page if it shows. @return (the last page's status, its message, the pages' statuses)"""
    trail = []
    st, _, page = fetch(f"{hub}/device?code={urllib.parse.quote(user_code)}", headers=headers)
    trail.append(st)
    st, loc, page = fetch(f"{hub}/device", {"code": user_code, "action": "discord"}, headers)
    trail.append(st)
    if st != 303 or not loc:
        return st, msg_of(page), trail
    st, loc, page = fetch(loc + "&" + urllib.parse.urlencode({"login_as": who}))       # Discord's consent: Authorize
    trail.append(st)
    if st != 302 or not loc:
        return st, page[:120], trail
    st, _, page = fetch(loc, headers=headers)                                           # the hub's callback
    trail.append(st)
    m = re.search(r'name="ticket" value="([^"]+)"', page)
    if m and invite is not None:
        st, _, page = fetch(f"{hub}/auth/invite", {"ticket": m.group(1), "invite": invite}, headers)
        trail.append(st)
    return st, msg_of(page), trail


def discord_id(role):
    """A stable fake Discord id for a test rider's ROLE (a folder's name)."""
    return str(10 ** 17 + int(hashlib.sha256(role.encode()).hexdigest()[:12], 16))


def watch(hub, folder, invites_file):
    """--watch: signs in each new code a client logs in FOLDER/*/client.log (see the module's comment)."""
    seen = set()
    while True:
        time.sleep(0.5)
        for path in glob.glob(os.path.join(folder, "*", "client.log")):
            role = os.path.basename(os.path.dirname(path))
            try:
                text = open(path, "rb").read().decode("ascii", "replace")
            except OSError:
                continue
            for code in re.findall(r"http: sign-in code ([B-Z]{4}-[B-Z]{4})", text):
                if (role, code) in seen:
                    continue
                seen.add((role, code))
                inv = ""
                try:
                    for line in open(invites_file) if invites_file else []:
                        k, _, v = line.strip().partition(" ")
                        if k.lower() == role.lower():
                            inv = v.strip()
                except OSError:
                    pass
                st, msg, trail = browse(hub, code, f"{discord_id(role)}:{role}", inv)
                print(time.strftime("%H:%M:%S"), f"browse {role} {code}: {st} {msg} ({trail})", flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--port", type=int, default=47890)
    ap.add_argument("--client-id", default="100000000000000001")
    ap.add_argument("--secret", default="fake-test-secret")
    ap.add_argument("--redirect", required=True, help="the hub's DISCORD_REDIRECT_URI (http://127.0.0.1:P/auth/...)")
    ap.add_argument("--hub", default="", help="the hub's base URL (http://127.0.0.1:P), for --watch")
    ap.add_argument("--watch", default="", help="sign in the codes logged in DIR/*/client.log")
    ap.add_argument("--invites", default="", help="--watch: ROLE CODE lines")
    args = ap.parse_args()
    _, httpd, base = serve(args.port, args.client_id, args.secret, args.redirect)
    print(time.strftime("%H:%M:%S"), f"fake_discord: {base} (client {args.client_id})", flush=True)
    if args.watch:
        threading.Thread(target=watch, args=(args.hub, args.watch, args.invites), daemon=True).start()
    try:
        while True:
            time.sleep(1)
            if args.watch and os.path.exists(os.path.join(args.watch, "fake_discord.stop")):
                break
    except KeyboardInterrupt:
        pass
    httpd.shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
