"""The accounts: a rider's account (Account), the rider names' rules, kick, ban and deletion, and the state file
(--state) that keeps the accounts, sign-ins and invites across restarts.
"""
import json
import os
import re
import secrets
import time

from . import achievement_store, career, core, levels, parties, presence, records, replays, signin, social


NAME_RE = re.compile(r"^[A-Za-z0-9_-]{3,12}$")
NAME_HOLD_S = 30 * 86400                # a released rider name is held for its old owner (Q-S11; wall clock)
NAME_WORDS = {"name_invalid": "invalid", "name_reserved": "reserved", "name_taken": "taken",
              "name_cooldown": "cooldown"}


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
        self.notice = ""                       # round K7: a one-time notice for the client (the looks' migration)
        self.prefs = dict(levels.PREFS_DEFAULT)  # round R1: the profile's prefs (RANKED.md 6.2, 7.1: hidden, title,
                                               # frame, banner, featured_run)
        # round S2 (SOCIAL.md 4): its party (Party or None), its busy flag (what, until: monotonic), when its last race
        # ended (monotonic: a party's time-out counts again from there), its game restarted during its party's race
        self.party, self.busy, self.race_done_at, self.party_boot = None, ("", 0.0), 0.0, False
        # round TV1 (TRACKVOTE.md): its client's features (X-SSX3-Features of its newest call: "trackvote", the vote's
        # and the match lobby's screens), its matchmaking tracks so far (track_key, the newest last: the repeat rule
        # reads the last 2), the vote it is in (a Pending, or None)
        self.features, self.mm_tracks, self.pending = frozenset(), [], None


RESERVED = {"ai", "airider", "admin", "server", "host", "system", "guest", "player", "ssx", "ssx3", "ea", "easports",
            "online", "moderator", "support", "staff", "official", "nobody", "unknown",
            "requests", "recent",              # round S1: /v1/friends/requests, /v1/riders/recent (SOCIAL.md 7.2)
            "moby", "kaori", "allegra", "mac", "zoe", "griff", "elise", "nate", "psymon", "viggo"}
BLOCKED = ("admin", "moderator", "official", "staff")     # in any name (the real service's filter has its own list)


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
    return next((a for a in core.S.accounts.values() if a.name_set and a.name.lower() == low), None)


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
        return core.Fail(*bad)
    if renaming and acc is not None and acc.provider == "dev":
        return core.Fail(409, "not_allowed", "A test name (online_name) does not change here.")
    owner = name_owner(name)
    if (owner is not None and owner is not acc) or name_held(name, acc):    # round S1: a released name's hold
        return core.Fail(409, "name_taken", "That name is taken. Try another.", {"suggestions": suggestions(name)})
    if (renaming and acc is not None and not force and acc.name_set and acc.name != name and acc.name_changed
            and time.time() - acc.name_changed < core.ARGS.name_cooldown and not name_revert(name, acc)):
        f = core.Fail(429, "name_cooldown", "A rider name changes once every 30 days.")
        f.until = acc.name_changed + core.ARGS.name_cooldown
        return f
    return None


def name_held(name, acc=None):
    """Round S1 (SOCIAL.md 7.2, Q-S11): NAME is a released name held for another account than ACC (30 days after its
    owner's rename: a stale name from a results card or a held snapshot never reaches another rider)."""
    h = core.S.names_held.get(name.lower())
    return h is not None and h[1] > time.time() and (acc is None or h[0] != acc.id)


def name_revert(name, acc):
    """Round S2 (the S1 open question, decided): NAME is a name ACC gave up, still in its 30-day hold: ACC may take it
    back at once (a revert), without the rename cooldown and without starting a new one."""
    h = core.S.names_held.get(name.lower())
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
        core.S.names_held[old.lower()] = [acc.id, time.time() + NAME_HOLD_S, old]
    core.S.names_held.pop(name.lower(), None)
    acc.name, acc.name_set = name, True
    if cooldown:
        acc.name_changed = time.time()
    core.log(f"account {acc.id}: named {name}")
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


def revoke_account(acc, why, message):
    career.ctm_admin_out(acc, why)              # round K17: its career session ends (its last commit stored)
    parties.party_leave(acc, f"{acc.name} left the party")  # round S2 (SOCIAL.md 4.9): first (the leader's role passes)
    presence.leave_everything(acc)
    for fam in [f for f in core.S.families.values() if f.acc is acc and not f.revoked]:
        signin.revoke_family(fam, why)
    for k in [k for k, (a, _, _) in core.S.tokens.items() if a is acc]:
        del core.S.tokens[k]
    core.S.push(acc, "auth.revoked", {"reason": message})
    core.S.push(acc, None, None)                # then its event stream closes


# Round LB2: each admin verb's work is one function (account_kick, account_ban, ..., invite_make, maintenance_set),
# called by the admin socket's command (its text) and by the website's internal API (its JSON, HUB.md section 40):
# one implementation of each rule. Each returns whether anything changed (the internal API's "changed").

def account_live(acc):
    """The account has a sign-in, a token or an open event stream (something a kick would end)."""
    return (acc.events is not None or any(a is acc for a, _, _ in core.S.tokens.values())
            or any(f.acc is acc and not f.revoked for f in core.S.families.values()))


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
    social.social_ban(acc)                      # round S1 (SOCIAL.md 7.5): its requests dropped; hidden while banned
    save_state()
    core.log(f"admin: account {acc.id} banned")
    return True


def account_unban(acc):
    changed = bool(acc.banned)
    acc.banned = ""
    save_state()
    return changed


def discord_ban(discord_id, reason, on=True):
    """A Discord id with no account yet banned (ON) or unbanned. @return it changed"""
    changed = (discord_id in core.S.bans) != on
    if on and changed:
        core.S.bans[discord_id] = reason[:80] or "banned"
    elif not on:
        core.S.bans.pop(discord_id, None)
    save_state()
    return changed


def account_delete(acc):
    """Deletion on request (ALPHA.md 6.9): the account, its sign-ins and identity; its invite stays, used. Its runs
    stay in the records, as "Deleted rider" (LEADERBOARDS.md section 8)."""
    revoke_account(acc, "deleted", "This account was deleted.")
    social.social_forget(acc)                   # round S1 (SOCIAL.md 7.1, 7.6): the social file first, then the state
    for k in [k for k, a in core.S.identities.items() if a is acc]:
        del core.S.identities[k]
    for k in [k for k, f in core.S.families.items() if f.acc is acc]:
        fam = core.S.families.pop(k)
        for h in [fam.current] + list(fam.spent):
            core.S.refresh.pop(h, None)
    core.S.accounts.pop(acc.id, None)
    save_state()
    if records.RECORDS is not None:             # round R1 (RANKED.md 7.4): its XP, level, unlocks and ranks go; its
        try:                                    # races and runs stay ("Deleted rider"), so nobody else's changes
            with records.RECORDS.mu, records.RECORDS.tx():
                for t in ("xp_events", "levels", "unlocks", "ratings", "penalties", "rating_events"):
                    records.RECORDS.db.execute(f"DELETE FROM {t} WHERE account_id = ?", (acc.id,))
                achievement_store.forget(records.RECORDS.db, acc.id)     # round ACHUB
            replays.replays_forget(acc.id)      # round RP2: its replay saves (its rides stay)
            career.ctm_forget(acc)              # round K17: its online career (its career runs stay, as its others)
        except Exception as e:
            core.log(f"admin: account {acc.id}: records: {type(e).__name__}: {e}")
    core.log(f"admin: account {acc.id} deleted")


def account_lasts(a):
    """Whether account A goes into the state files: not a test name's (auth/dev), but with --keep-runs (round K16,
    tests: a client of such a name plays on after the hub's restart, with nothing in Windows Credential Manager)."""
    return a.provider != "dev" or core.ARGS.keep_runs


def save_state():
    """--state FILE: accounts, names, Riders lists, identity hashes and the live families' hashes (0600, atomic)."""
    if not core.ARGS or not core.ARGS.state:
        return
    now = time.time()
    data = {"version": 2, "next_id": core.S.next_id,
            "accounts": [{"id": a.id, "name": a.name, "name_set": a.name_set, "name_changed": a.name_changed,
                          "provider": a.provider, "riders": a.riders, "looks": a.looks,
                          "discord_id": a.discord_id, "discord_name": a.discord_name, "created": a.created,
                          "banned": a.banned, "invite": a.invite, "prefs": a.prefs,
                          **({"notice": a.notice} if a.notice else {})}     # round K7 (an older hub ignores it)
                         for a in core.S.accounts.values() if account_lasts(a)],
            "identities": [[k, a.id] for k, a in core.S.identities.items()],
            "families": [{"id": f.id, "account": f.acc.id, "device": f.device, "current": f.current,
                          "spent": f.spent, "expires": f.expires, "created": f.created, "used": f.used}
                         for f in core.S.families.values() if not f.revoked and f.expires > now],
            # round AH (version 2): the invites (hashes), banned Discord ids, the maintenance message (the race cap
            # is the command line's: max-races lasts until a restart)
            "invites": [dict(v, hash=k) for k, v in core.S.invites.items()], "bans": core.S.bans,
            "maintenance": core.S.maintenance, "prefs_imported_at": core.S.prefs_imported_at,  # (round R1: prefs)
            # round S1 (SOCIAL.md 7.1): the released names' holds (an older hub ignores the key; still version 2)
            "names_held": sorted([k, h[0], h[1], h[2]] for k, h in core.S.names_held.items() if h[1] > now)}
    tmp = core.ARGS.state + ".tmp"
    fd = os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w") as f:
        json.dump(data, f)
    os.replace(tmp, core.ARGS.state)


def load_state():
    if not core.ARGS.state or not os.path.isfile(core.ARGS.state):
        return
    data = json.load(open(core.ARGS.state))
    for a in data.get("accounts", []):
        acc = Account(a["id"], a["name"], a["provider"])
        acc.name_set, acc.name_changed, acc.riders = a["name_set"], a["name_changed"], a["riders"]
        acc.looks = a.get("looks") or acc.looks
        for k in ("discord_id", "discord_name", "created", "banned", "invite", "notice"):  # round AH (v2); K7
            setattr(acc, k, a.get(k, getattr(acc, k)))
        acc.prefs = dict(levels.PREFS_DEFAULT,
                         **{k: v for k, v in (a.get("prefs") or {}).items() if k in levels.PREFS_DEFAULT})
        core.S.accounts[acc.id] = acc
    for k, aid in data.get("identities", []):
        if aid in core.S.accounts:
            core.S.identities[k] = core.S.accounts[aid]
    for f in data.get("families", []):
        if f["account"] in core.S.accounts:
            fam = signin.Family(core.S.accounts[f["account"]], f["device"], f["id"])
            fam.current, fam.spent, fam.expires = f["current"], f["spent"], f["expires"]
            # round LB2: its start and last use (a file from before: unknown, and the newest token's time)
            fam.created, fam.used = f.get("created", 0.0), f.get("used", f["expires"] - core.ARGS.refresh_ttl)
            core.S.families[fam.id] = fam
            for h in [fam.current] + list(fam.spent):
                core.S.refresh[h] = fam
    core.S.next_id = max([core.S.next_id, data.get("next_id", 0)] + [a + 1 for a in core.S.accounts])
    for v in data.get("invites", []):           # round AH
        core.S.invites[v.pop("hash")] = v
    core.S.bans = dict(data.get("bans", {}))
    core.S.maintenance = data.get("maintenance", "")
    core.S.prefs_imported_at = float(data.get("prefs_imported_at") or 0.0)  # round R1
    for k, aid, until, name in data.get("names_held", []):                  # round S1: the released names' holds
        if aid in core.S.accounts and until > time.time():
            core.S.names_held[str(k)] = [aid, float(until), str(name)]
    core.log(f"state: {len(core.S.accounts)} accounts, {len(core.S.families)} sign-ins from {core.ARGS.state}"
             + ("" if core.S.prefs_imported_at
                else "; profile prefs not imported yet: every rider's stats hidden to others"))


def name_answer(fail):
    """name_verdict's answer in the internal API's words: (word, extra): free, invalid, reserved, taken (with
    suggestions), cooldown (with until); a test account's name: not_allowed."""
    if fail is None:
        return "free", {}
    word, extra = NAME_WORDS.get(fail.word, fail.word), dict(fail.extra)
    if word == "cooldown":
        extra["until"] = records.iso(fail.until)
    return word, extra
