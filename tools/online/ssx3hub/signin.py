"""Signing in: the game's device flow, access and refresh tokens, and the stand-in sign-in page (docs/online/HUB.md 7).
The alpha's real sign-in, by Discord, is discord_signin.py.
"""
import hashlib
import re
import secrets
import time

from . import accounts, api, core, discord_signin, presence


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
GRACE = 60.0


def digest(token):
    return hashlib.sha256(str(token).encode()).hexdigest()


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
        self.expires = self.created + core.ARGS.device_ttl
        self.status, self.acc = "pending", None
        self.reason = ""                        # round AH: why it was declined (the game shows it)
        self.tries = 0                          # round AH: wrong invite codes for this game's code

    def shown(self):
        return f"{self.user[:4]}-{self.user[4:]}"


def issue(acc, fam):
    """A new access token, and for a family a new refresh token (the old one spent). @return the reply's object"""
    now = time.time()
    access = secrets.token_urlsafe(24)
    core.S.tokens[access] = (acc, now + core.ARGS.access_ttl, fam)
    out = {"access": access, "expires_in": int(core.ARGS.access_ttl), "me": api.me_json(acc),
           "status": api.status_json()}
    if fam is not None:
        fam.used = now                          # round LB2: the device's last use (the internal API's families)
        if fam.current:
            fam.spent[fam.current] = now
        refresh = secrets.token_urlsafe(32)
        fam.current = digest(refresh)
        fam.expires = now + core.ARGS.refresh_ttl
        core.S.refresh[fam.current] = fam
        out.update(refresh=refresh, refresh_expires_in=int(core.ARGS.refresh_ttl))
        accounts.save_state()
    return out


def access_account(token):
    """The account of a live access token, else None (expired or revoked ones are dropped)."""
    t = core.S.tokens.get(token or "")
    if t is None:
        return None
    acc, expires, fam = t
    if time.time() >= expires or (fam is not None and (fam.revoked or time.time() >= fam.expires)):
        core.S.tokens.pop(token, None)
        return None
    return acc


def revoke_family(fam, why):
    if fam.revoked:
        return
    fam.revoked = why
    for k in [k for k, (_, _, f) in core.S.tokens.items() if f is fam]:
        del core.S.tokens[k]
    core.log(f"auth: {fam.acc.name or fam.acc.id}: a sign-in revoked ({why})")
    accounts.save_state()


def refresh_tokens(token, boot=False):
    """POST /v1/auth/refresh: rotation (see the section's comment). Round HL (fork issue #6): @p boot, a game's first
    sign-in since it started: what the account was in before (a game closed) is dropped (drop_stale)."""
    h = digest(token or "")
    fam = core.S.refresh.get(h)
    now = time.time()
    if fam is None:
        raise core.Fail(401, "signed_out", "Sign in again.")
    if fam.revoked:
        raise core.Fail(401, "signed_out", "You were signed out. Sign in again.")
    if h != fam.current:
        newest = max(fam.spent.values()) if fam.spent else 0.0
        if not (fam.spent.get(h) == newest and now - newest < GRACE):
            revoke_family(fam, "a spent refresh token came back")
            raise core.Fail(401, "signed_out", "Your sign-in was used somewhere else. Sign in again.")
        core.log(f"auth: {fam.acc.name or fam.acc.id}: the newest spent refresh token again (grace): a new pair")
    if now >= fam.expires:
        raise core.Fail(401, "signed_out", "Your sign-in expired. Sign in again.")
    if boot:
        core.log(f"auth: {fam.acc.name or fam.acc.id}: a new game session (the stored sign-in's first renewal)")
        presence.drop_stale(fam.acc, "a new game session", boot=True)
    return issue(fam.acc, fam)


def device_start(body, here):
    """POST /v1/auth/device. HERE: the IP:PORT the request came in on (round XH1: the page's address, so a game on
    another PC is sent to an address it reaches)."""
    provider = str(body.get("provider") or "discord").lower()
    if provider not in PROVIDERS:
        raise core.Fail(400, "not_allowed", "No such sign-in.")
    if core.ARGS.alpha and provider != "discord":  # round AH: the alpha signs in with Discord only (D1)
        raise core.Fail(400, "not_allowed", "The alpha signs in with Discord only.")
    if len(core.S.devices) >= discord_signin.DEVICES_MAX:
        raise core.Fail(503, "busy", "Too many sign-ins are waiting. Try again in a minute.")
    d = Device(provider)
    while any(x.user == d.user for x in core.S.devices.values()):
        d = Device(provider)
    core.S.devices[d.code] = d
    core.log(f"auth: device sign-in {d.shown()} ({PROVIDERS[provider]}) waits {core.ARGS.device_ttl:g} s")
    url = f"{discord_signin.DISCORD['public']}/device" if core.ARGS.alpha else f"http://{here}/device"
    return {"device_code": d.code, "user_code": d.shown(), "verify_url": url,
            "verify_url_complete": f"{url}?code={d.shown()}", "interval": core.ARGS.device_interval,
            "expires_in": int(core.ARGS.device_ttl)}


def device_token(body):
    d = core.S.devices.get(str(body.get("device_code") or ""))
    if d is None:
        raise core.Fail(410, "expired_token", "That sign-in is no longer waiting. Start again.")
    if time.time() >= d.expires:
        core.S.devices.pop(d.code, None)
        raise core.Fail(410, "expired_token", "The code expired. Start again for a new one.")
    if d.status == "denied":
        core.S.devices.pop(d.code, None)
        raise core.Fail(403, "access_denied", d.reason or "Sign-in was declined.")
    if d.status == "pending":
        raise core.Fail(428, "authorization_pending", "Waiting for the code to be confirmed.")
    core.S.devices.pop(d.code, None)
    if d.acc.banned or d.acc.id not in core.S.accounts:  # round AH: banned or deleted since the approval
        core.S.devices.pop(d.code, None)
        raise core.Fail(403, "banned", "This account can't sign in to the alpha.")
    fam = Family(d.acc, PROVIDERS[d.provider])
    core.S.families[fam.id] = fam
    core.log(f"auth: {d.acc.name or 'account ' + str(d.acc.id)} signed in ({fam.device}, device {d.shown()})")
    presence.drop_stale(d.acc, "a new sign-in")  # round HL (fork issue #6): a game with no stored sign-in
    return issue(d.acc, fam)


def approve(user, identity=None, deny=False):
    """Confirms (or declines) the waiting device sign-in of user code @p user as @p identity (none: a new account).
    @return (ok, message)"""
    u = re.sub(r"[^A-Z]", "", str(user).upper())
    d = next((x for x in core.S.devices.values() if x.user == u and x.status == "pending" and time.time() < x.expires),
             None)
    if d is None:
        return False, "No sign-in is waiting for that code (it may have expired)."
    if deny:
        d.status = "denied"
        core.log(f"auth: device sign-in {d.shown()} declined")
        return True, "Declined. The game shows it."
    identity = str(identity or "").strip()[:64] or f"new-{secrets.token_hex(6)}"
    key = digest(d.provider + ":" + identity.lower())     # identities are kept as hashes only
    acc = core.S.identities.get(key)
    if acc is None:
        acc = accounts.Account(core.S.next_id, "", d.provider)
        core.S.next_id += 1
        core.S.accounts[acc.id] = acc
        core.S.identities[key] = acc
        core.log(f"account {acc.id}: new ({PROVIDERS[d.provider]} stand-in)")
    d.status, d.acc = "approved", acc
    core.log(f"auth: device sign-in {d.shown()} approved for {acc.name or 'account ' + str(acc.id)}")
    accounts.save_state()
    return True, f"Signed in{' as ' + acc.name if acc.name_set else ''}. Go back to the game."


def auth_tick():
    """Twice a second: --auto-approve's approvals (tests), and spent device codes dropped."""
    while not core.STOP.is_set():
        time.sleep(0.5)
        with core.LOCK:
            now = time.time()
            for d in list(core.S.devices.values()):
                if now >= d.expires + 60:
                    core.S.devices.pop(d.code, None)
                elif core.ARGS.auto_approve >= 0 and d.status == "pending" and now - d.created >= core.ARGS.auto_approve:
                    approve(d.user)
            for book in (core.S.oauth, core.S.tickets):  # round AH: OAuth states and invite tickets past their time
                for k in [k for k, v in book.items() if now >= v["expires"]]:
                    del book[k]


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
