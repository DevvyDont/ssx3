"""The alpha's sign-in (--alpha): Discord's authorization-code flow and the one-time invites, in the browser and through
the website (redeem).
"""
import base64
import html
import json
import re
import secrets
import time
import urllib.error
import urllib.parse
import urllib.request

from . import accounts, core, http_server, records, signin


def invite_make(note):
    """A new invite (NOTE: printable ASCII, 60 characters; default "invite N"). @return (code, note): the code is
    shown once, to the caller; the state keeps its hash only, and no log has it"""
    note = re.sub(r"[^ -~]", "", note)[:60].strip() or f"invite {len(core.S.invites) + 1}"
    code = "-".join("".join(secrets.choice(core.CODE_CHARS) for _ in range(5)) for _ in range(2))
    core.S.invites[signin.digest(code)] = {"note": note, "created": time.time(), "used_by": 0, "used_at": 0.0,
                                           "discord": ""}
    accounts.save_state()
    core.log(f"admin: an invite made ({note})")
    return code, note


def invite_withdraw(note):
    """Withdraws the unused invites with the note NOTE. @return how many"""
    hit = [k for k, i in core.S.invites.items() if i["note"] == note.strip() and not i["used_by"]]
    for k in hit:
        del core.S.invites[k]
    accounts.save_state()
    return len(hit)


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
    core.log(f"auth: device sign-in {d.shown()} approved for {acc.name or 'account ' + str(acc.id)} (Discord)")
    accounts.save_state()


def deny_device(d, reason):
    if d is not None and d.status == "pending":
        d.status, d.reason = "denied", reason


def pending_device(code):
    d = core.S.devices.get(code)
    return d if d is not None and d.status == "pending" and time.time() < d.expires else None


def flow_start(user_code):
    """POST /device: the code confirmed; a one-time state; @return Discord's authorize URL (or raises Fail)."""
    u = re.sub(r"[^A-Z]", "", str(user_code).upper())
    d = next((x for x in core.S.devices.values() if x.user == u and x.status == "pending" and time.time() < x.expires),
             None)
    if d is None:
        raise core.Fail(404, "not_found", "No sign-in is waiting for that code. Start again in the game.")
    if len(core.S.oauth) >= FLOWS_MAX:
        raise core.Fail(503, "busy", "Too many sign-ins at once. Try again in a minute.")
    state = secrets.token_urlsafe(24)
    core.S.oauth[state] = {"device": d.code, "expires": time.time() + FLOW_TTL}
    return DISCORD["authorize"] + "?" + urllib.parse.urlencode(
        {"response_type": "code", "client_id": DISCORD["id"], "scope": "identify", "state": state,
         "redirect_uri": DISCORD["redirect"]}, quote_via=urllib.parse.quote)


def flow_callback(query):
    """GET /auth/discord/callback. @return (status, message, body html[, the Location of a 303])"""
    q = urllib.parse.parse_qs(query)
    state, code, err = (q.get(k, [""])[0][:512] for k in ("state", "code", "error"))
    relay = q.get(RELAY_KEY, [""])[0]
    with core.LOCK:
        st = core.S.oauth.pop(state, None)
        if st is None and state and not relay and not HUB_STATE.fullmatch(state) and len(query) <= 4096 \
                and query.isascii() and query.isprintable():
            # round DA: not a state of the hub's (they are 32 characters): the website's sign-in, which Discord's app
            # sent here; on to the website's callback, the query unchanged (a used or expired state of ours stays)
            return 303, "On to the website's sign-in.", "", f"{WEB_CALLBACK}?{query}&{RELAY_KEY}=hub"
        if st is None or time.time() >= st["expires"]:
            return 400, "This sign-in link is no longer valid. Start again in the game.", ""
        if relay == "web":
            core.log("auth: a game sign-in came back by the website's callback (Discord's app); taken here")
        if err or not code:
            deny_device(pending_device(st["device"]), "Sign-in was cancelled on Discord.")
            return 200, "Sign-in cancelled. The game shows it.", ""
    try:
        did, name = discord_user(code)          # (outside the lock: Discord may take seconds)
    except (OSError, ValueError, KeyError) as e:
        core.log(f"auth: Discord's answer failed ({type(e).__name__})")
        return 502, "Discord didn't answer as expected. Start again in the game.", ""
    with core.LOCK:
        d = pending_device(st["device"])
        if d is None:
            return 410, "The game's code expired. Start the sign-in again in the game.", ""
        acc = core.S.identities.get(signin.digest("discord:" + did))
        if did in core.S.bans or (acc is not None and acc.banned):
            deny_device(d, "This account can't sign in to the alpha.")
            core.log(f"auth: a banned Discord id refused (device {d.shown()})")
            return 403, "This Discord account can't sign in to the alpha.", ""
        if acc is not None:
            acc.discord_name = name or acc.discord_name
            approve_account(d, acc)
            return 200, f"Signed in{' as ' + acc.name if acc.name_set else ''}. Go back to the game.", ""
        if len(core.S.tickets) >= FLOWS_MAX:
            return 503, "Too many sign-ins at once. Try again in a minute.", ""
        ticket = secrets.token_urlsafe(24)
        core.S.tickets[ticket] = {"device": d.code, "discord": did, "name": name, "expires": time.time() + FLOW_TTL}
        core.log(f"auth: Discord id {did} is not in the alpha yet: the invite page (device {d.shown()})")
        return 200, "Welcome. This alpha is invite-only.", INVITE_FORM.format(ticket=html.escape(ticket),
                                                                            who=html.escape(name or did))


def flow_invite(form):
    """POST /auth/invite {ticket, invite}. @return (status, message, body html)"""
    ticket = form.get("ticket", [""])[0][:64]
    t = core.S.tickets.get(ticket)
    if t is None or time.time() >= t["expires"]:
        core.S.tickets.pop(ticket, None)
        return 410, "This sign-in has expired. Start again in the game.", ""
    d = pending_device(t["device"])
    if d is None:
        core.S.tickets.pop(ticket, None)
        return 410, "The game's code expired. Start the sign-in again in the game.", ""
    inv = invite_find(form.get("invite", [""])[0])
    acc = core.S.identities.get(signin.digest("discord:" + t["discord"]))
    refused = invite_refusal(inv) if acc is None else None
    if refused is not None:
        d.tries += 1                            # (per game code: a new trip through Discord does not reset it)
        why = refused[1]
        core.log(
            f"auth: an invite refused for Discord id {t['discord']} ({'used' if inv else 'unknown'}, try {d.tries})")
        if d.tries >= INVITE_TRIES:
            core.S.tickets.pop(ticket, None)
            deny_device(d, INVITE_ONLY)
            return 403, f"{why} {INVITE_ONLY}", ""
        return 403, f"{why} {INVITE_ONLY}", INVITE_FORM.format(ticket=html.escape(ticket),
                                                              who=html.escape(t["name"] or t["discord"]))
    core.S.tickets.pop(ticket, None)
    if acc is None:                             # (another sign-in may have bound this id meanwhile: that account)
        acc = account_invited(t["discord"], t["name"], inv)
    approve_account(d, acc)
    return 200, "Welcome to the SSX 3 alpha. Go back to the game: pick your rider name there.", ""


# ---- round WR: an invite redeemed on the website (WEB.md 6.14; HUB.md 34.1) ------------------------------------------
#
# The website signs a new tester in with Discord, then asks for the invite code and a rider name and calls POST
# /i/v1/accounts/redeem. The game's invite page (flow_invite) and this call share the invite's reading
# (invite_find, invite_refusal) and the account's making (account_invited: the identity hash digest("discord:" + id),
# the Discord id and username kept for the admin, the invite spent); the name is PUT /v1/me/name's (name_verdict,
# name_take). The game's sign-in later finds the Discord id bound and the name set, and skips both.

REDEEM_LOCK = FLOW_TTL              # a Discord id's redeems refused this long after its INVITE_TRIES-th wrong code


def invite_find(text):
    """Round WR: the invite TEXT names (as typed: any case, the dash optional, other characters dropped).
    @return its record in S.invites, or None"""
    raw = re.sub(r"[^A-Z0-9]", "", str(text)[:40].upper())
    return core.S.invites.get(signin.digest(f"{raw[:5]}-{raw[5:]}"))


def invite_refusal(inv):
    """Round WR: why the invite INV (invite_find's) can't make an account: (word, message), or None (it can)."""
    if inv is None:
        return "invite_invalid", "That invite code isn't valid."
    if inv["used_by"]:
        return "invite_used", "That invite code was already used."
    return None


def account_invited(did, dname, inv):
    """Round WR (round AH's flow_invite, moved here for both callers): a new account for the Discord id DID (DNAME:
    its username, for the admin), bound by its identity hash, with the invite INV spent. The rider name comes after
    (the game's PUT /v1/me/name, or the website's redeem). @return the account"""
    acc = accounts.Account(core.S.next_id, "", "discord")
    core.S.next_id += 1
    acc.discord_id, acc.discord_name, acc.invite = did, dname, inv["note"]
    core.S.accounts[acc.id] = acc
    core.S.identities[signin.digest("discord:" + did)] = acc
    inv.update(used_by=acc.id, used_at=time.time())
    core.log(f"account {acc.id}: new (Discord id {did}, invite {inv['note']!r})")
    accounts.save_state()
    return acc


def redeem(did, dname, code, name, addr=""):
    """Round WR: the website's account creation (POST /i/v1/accounts/redeem; under LOCK). In order: the Discord id
    DID banned (or its account): 403 banned; an account already bound to it: that account (the website signs it in;
    the invite is not spent, the name not set); the invite tries per address ADDR (the website's caller: the device
    flow's bucket, --device-rate a minute; alpha mode, as there); DID locked after INVITE_TRIES wrong codes
    (REDEEM_LOCK): 429 too_many_tries; the invite CODE (wrong or used: a wrong try for DID); the rider NAME as the
    game's first name takes it (name_verdict; nothing is spent when it is refused); then account_invited and
    name_take. @return (account, created)"""
    acc = core.S.identities.get(signin.digest("discord:" + did))
    if did in core.S.bans or (acc is not None and acc.banned):
        core.log("auth: a banned Discord id refused (the website's redeem)")
        raise core.Fail(403, "banned", "This Discord account can't sign in to the alpha.")
    if acc is not None:
        return acc, False
    if addr:
        http_server.rate_check(("invite", http_server.rate_addr(addr)), core.ARGS.device_rate / 60.0,
                               core.ARGS.device_rate)
    now = time.time()
    for k in [k for k, v in core.S.redeem_tries.items() if now >= v[1] + REDEEM_LOCK]:
        del core.S.redeem_tries[k]
    tries = core.S.redeem_tries.get(did, [0, 0.0])
    if tries[0] >= INVITE_TRIES:
        raise core.Fail(429, "too_many_tries", "Too many wrong invite codes. Try again in 10 minutes.",
                        {"until": records.iso(tries[1] + REDEEM_LOCK)})
    inv = invite_find(code)
    refused = invite_refusal(inv)
    if refused is not None:
        core.S.redeem_tries[did] = tries = [tries[0] + 1, now]
        core.log(f"auth: an invite refused for Discord id {did} ({'used' if inv else 'unknown'}, try {tries[0]}; "
                 "the website's redeem)")
        if tries[0] >= INVITE_TRIES:
            raise core.Fail(429, "too_many_tries", f"{refused[1]} Too many wrong codes: try again in 10 minutes.",
                            {"until": records.iso(now + REDEEM_LOCK)})
        raise core.Fail(400 if refused[0] == "invite_invalid" else 409, refused[0], refused[1])
    bad = accounts.name_verdict(name)
    if bad is not None:
        word, extra = accounts.name_answer(bad)
        raise core.Fail(400 if word == "invalid" else 409, word, bad.message, extra)
    core.S.redeem_tries.pop(did, None)
    acc = account_invited(did, dname, inv)
    accounts.name_take(acc, name)
    return acc, True
