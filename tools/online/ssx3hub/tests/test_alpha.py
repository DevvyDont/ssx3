"""The alpha: Discord's sign-in (a fake provider), invites, limits, bans, the admin's commands."""
import http.server
import json
import os
import shutil
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

from .. import admin, api, core, discord_signin, http_server, races, signin


def alpha_self_test():
    """Round AH: the alpha's sign-in through tools/online/fake_discord.py, invites, bans, limits, crash reports,
    maintenance and the race cap, on a loopback port of this process (a fresh state; its files in a temp folder)."""
    import io
    import socket as so
    sys.path.insert(0, core.HERE)
    try:
        import fake_discord
    except ImportError:
        print("alpha self-test: skipped (no fake_discord.py next to hub_stub.py)")
        return 0
    tmp = tempfile.mkdtemp(prefix="hub_alpha_")
    core.S = core.State()
    core.ARGS.alpha, core.ARGS.state, core.ARGS.builds, core.ARGS.data = True, os.path.join(tmp, "state.json"), "*", "*"
    core.ARGS.crash_dir, core.ARGS.trust_proxy, core.ARGS.auto_approve, core.ARGS.device_rate = os.path.join(tmp,
                                                                                                             "crash"), True, -1, 5
    core.ARGS.rate, core.ARGS.device_ttl = (10.0, 20.0), 600.0
    os.makedirs(core.ARGS.crash_dir, mode=0o700)
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
    httpd.daemon_threads = True
    hub = f"http://127.0.0.1:{httpd.server_address[1]}"
    redirect = hub + "/auth/discord/callback"
    fake, fhttpd, base = fake_discord.serve(0, "100000000000000001", "fake-test-secret", redirect)
    discord_signin.DISCORD.update(id="100000000000000001", secret="fake-test-secret", redirect=redirect, public=hub,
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
        with core.LOCK:
            text = admin.ctl_command(f"invite {note}")
        code = text.split()[1]
        codes.append(code)
        return code

    sys.stdout = out
    try:
        check("no test sign-in: /v1/auth/dev 404", call("POST", "/v1/auth/dev", {"name": "devtest"})[0] == 404)
        check("no email sign-in", call("POST", "/v1/auth/device", {"provider": "email"})[0] == 400)
        with core.LOCK:
            check("no approve by ctl", "not in alpha mode" in admin.ctl_command("approve all"))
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
        core.S.max_races = 1
        dummy = races.Race.__new__(races.Race)
        dummy.state, dummy.proc, dummy.port = "racing", None, 1
        core.S.races[999] = dummy
        call("POST", f"/v1/lobbies/{lid}/ready", {"ready": True}, tok)
        st, r = call("POST", f"/v1/lobbies/{lid}/start", {}, tok)
        check(f"the race cap: 503 no_server ({st} {r.get('error')})", st == 503 and r.get("error") == "no_server")
        core.S.races.pop(999)
        call("POST", f"/v1/lobbies/{lid}/leave", {}, tok)
        # maintenance
        with core.LOCK:
            admin.ctl_command("maintenance Back at 20:00")
        st, r = call("POST", "/v1/queue", {"mode": 0}, tok)
        check("maintenance: the queue refused (503)", st == 503 and r.get("error") == "maintenance"
              and r.get("message") == "Back at 20:00")
        st, r = call("GET", "/v1/status")
        check("maintenance: the status says so", r.get("status", {}).get("maintenance") is True)
        with core.LOCK:
            admin.ctl_command("maintenance off")
        st, r = call("POST", "/v1/queue", {"mode": 0, "format": "jam", "region": 0, "riders": [4, 0, 8, 5, 9, 6],
                                           "looks": [[], [], [], [], [], []]}, tok)
        check(f"maintenance off: the queue works (the client's body: {st} {r.get('message', '')})", st == 200)
        call("DELETE", "/v1/queue", {}, tok)
        # round VS: the builds: the 426 names both, the admin lists each signed-in player's
        core.ARGS.builds = "0.2.0-alpha+579dd0a6,a1-579dd0a6-713e6c8d"
        h = dict(xff(), **{"X-SSX3-Build": "0.2.0-alpha.dev+2fd4882f.local"})
        st, r = call("GET", "/v1/status", headers=h)
        check(f"builds: another build gets 426 naming both ({st} {r.get('message', '')})", st == 426
              and r.get("error") == "old_build" and r.get("need") == "0.2.0-alpha+579dd0a6"
              and r.get("message", "").startswith("You have ALPHA 0.2.0 dev (2fd4882f+local); the server needs "
                                                  "ALPHA 0.2.0 (579dd0a6)."))
        h = dict(xff(), **{"X-SSX3-Build": "a1-579dd0a6-713e6c8d"})
        st, r = call("GET", "/v1/me", token=tok, headers=dict(h, Authorization="Bearer " + tok))
        check(f"builds: alpha 1's id still accepted ({st})", st == 200)
        with core.LOCK:
            text = admin.adm_status([], "") + "\n" + admin.adm_accounts([], "")
        check(f"builds: the admin lists them ({text!r})", "builds accepted: ALPHA 0.2.0 (579dd0a6), "
              "a1-579dd0a6-713e6c8d" in text and "build a1-579dd0a6-713e6c8d" in text)
        core.ARGS.builds = "*"
        # crash reports: text, 0600, three a day
        st, r = call("POST", "/v1/crash", {"text": "EXCEPTION_ACCESS_VIOLATION\x00\x07 at 0x1234\n", "kind": "crash"},
                     tok)
        files = glob_crash = sorted(os.listdir(core.ARGS.crash_dir))
        check("crash: saved", st == 200 and len(files) == 1)
        if files:
            pth = os.path.join(core.ARGS.crash_dir, files[0])
            body = open(pth, encoding="utf-8").read()
            check("crash: 0600, control characters dropped", (os.name == "nt" or os.stat(pth).st_mode & 0o777 == 0o600)
                  and "\x00" not in body and "at 0x1234" in body)
        check("crash: signed in only", call("POST", "/v1/crash", {"text": "x"})[0] == 401)
        check("crash: 256 KB", call("POST", "/v1/crash", {"text": "x" * (api.CRASH_MAX + 5000)}, tok)[0] == 413)
        call("POST", "/v1/crash", {"text": "two"}, tok), call("POST", "/v1/crash", {"text": "three"}, tok)
        check("crash: three a day", call("POST", "/v1/crash", {"text": "four"}, tok)[0] == 429 and
              len(os.listdir(core.ARGS.crash_dir)) == 3 and glob_crash is not None)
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
        check("rate: the keys", http_server.rate_addr("2001:db8:5:6::abcd") == "2001:db8:5:6::/64"
              and http_server.rate_addr("::ffff:198.51.100.7") == "198.51.100.7"
              and http_server.rate_addr("198.51.100.7") == "198.51.100.7"
              and http_server.rate_addr("not an address") == "not an address")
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
        with core.LOCK:
            check("ban", admin.ctl_command("ban TesterA testing").startswith("ban: TesterA"))
        check("banned: the access token is refused", call("GET", "/v1/me", token=tok)[0] == 401)
        d = device()
        st, msg, _ = fake_discord.browse(hub, d["user_code"], "300000000000000001:TesterA", None, xff())
        check(f"banned: no sign-in ({st} {msg})", st == 403 and tokens(d)[0] == 403)
        with core.LOCK:
            check("unban", admin.ctl_command("unban TesterA") == "unban: TesterA")
            listing = admin.ctl_command("invites") + admin.ctl_command("accounts") + admin.ctl_command("status")
        check("the admin's lists", "used" in listing and "TesterA" in listing and "300000000000000001" in listing)
        with core.LOCK:
            check("delete on request", admin.ctl_command("delete TesterA").startswith("delete: account"))
        check("Discord: every token exchange ok", ("token", "bad client") not in fake.calls
              and ("token", "bad grant") not in fake.calls)
        state = open(core.ARGS.state).read()
        check("the state file: version 2, invite hashes, no codes", '"version": 2' in state
              and signin.digest(code) in state and not any(c in state for c in codes))
        check("the state file: 0600", os.name == "nt" or os.stat(core.ARGS.state).st_mode & 0o777 == 0o600)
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
