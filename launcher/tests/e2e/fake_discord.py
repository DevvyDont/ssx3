#!/usr/bin/env python3
"""Round L1d: a fake Discord for the launcher's link tests (launcher/tests/e2e/run.sh), the same rules as the website's
own E2E fake (web/tests/Ssx3Web.E2E/FakeDiscord.cs): the authorize page answers with a code for the user named by the
`e2e_discord_user` cookie, the token endpoint checks the client and the PKCE verifier, /users/@me names the user
(two-factor on). Only the loopback; nothing leaves the PC.
  python3 -I fake_discord.py PORT
"""
import base64
import hashlib
import http.server
import json
import secrets
import sys
import urllib.parse

CLIENT_ID, CLIENT_SECRET = "123456789012345678", "e2e-discord-client-secret"
CODES, TOKENS = {}, {}


class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def json(self, code, body):
        b = json.dumps(body).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def redirect(self, to):
        self.send_response(302)
        self.send_header("Location", to)
        self.send_header("Content-Length", "0")
        self.end_headers()

    def do_GET(self):
        u = urllib.parse.urlsplit(self.path)
        q = dict(urllib.parse.parse_qsl(u.query))
        if u.path == "/oauth2/authorize":
            redirect = q.get("redirect_uri", "")
            if (q.get("client_id") != CLIENT_ID or q.get("response_type") != "code" or q.get("scope") != "identify"
                    or q.get("code_challenge_method") != "S256" or not q.get("code_challenge") or not q.get("state")
                    or not redirect.endswith("/signin-discord")):
                return self.json(400, {"error": "bad authorize"})
            state = urllib.parse.quote(q["state"], safe="")
            cookies = dict(c.strip().split("=", 1) for c in self.headers.get("Cookie", "").split(";") if "=" in c)
            user = cookies.get("e2e_discord_user", "")
            if not user or user == "-":
                return self.redirect(f"{redirect}?error=access_denied&state={state}")
            code = "code-" + secrets.token_hex(16)
            CODES[code] = (user, q["code_challenge"], redirect)
            return self.redirect(f"{redirect}?code={code}&state={state}")
        if u.path == "/api/users/@me":
            auth = self.headers.get("Authorization", "")
            user = TOKENS.get(auth[7:]) if auth.startswith("Bearer ") else None
            if user is None:
                return self.json(401, {"message": "401: Unauthorized"})
            return self.json(200, {"id": user, "username": "fixture_user", "global_name": "Fixture",
                                   "mfa_enabled": True})
        self.json(404, {})

    def do_POST(self):
        u = urllib.parse.urlsplit(self.path)
        if u.path != "/api/oauth2/token":
            return self.json(404, {})
        n = int(self.headers.get("Content-Length", "0"))
        form = dict(urllib.parse.parse_qsl(self.rfile.read(n).decode()))
        auth = self.headers.get("Authorization", "")
        if auth.startswith("Basic "):
            cid, _, csec = base64.b64decode(auth[6:]).decode().partition(":")
            cid, csec = urllib.parse.unquote(cid), urllib.parse.unquote(csec)
        else:
            cid, csec = form.get("client_id"), form.get("client_secret")
        grant = CODES.pop(form.get("code", ""), None)
        if (cid != CLIENT_ID or csec != CLIENT_SECRET or form.get("grant_type") != "authorization_code"
                or grant is None or form.get("redirect_uri") != grant[2]):
            return self.json(400, {"error": "invalid_grant"})
        challenge = base64.urlsafe_b64encode(hashlib.sha256(form.get("code_verifier", "").encode()).digest())
        if challenge.decode().rstrip("=") != grant[1]:
            return self.json(400, {"error": "invalid_grant"})
        token = "tok-" + secrets.token_hex(16)
        TOKENS[token] = grant[0]
        self.json(200, {"access_token": token, "token_type": "Bearer", "expires_in": 604800, "scope": "identify"})


if __name__ == "__main__":
    http.server.ThreadingHTTPServer(("127.0.0.1", int(sys.argv[1])), H).serve_forever()
