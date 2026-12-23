"""Friends, blocks, friend requests, presence and Recent riders, and the social file that keeps them (docs/online/
SOCIAL.md 2, 3, 7).
"""
import hashlib
import json
import os
import time
import urllib.error
import urllib.parse
import urllib.request

from . import (
    accounts, core, courses, gear, levels, lobbies, matchmaking, parties, presence, profiles, ranked_rating, records)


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
RECENT_S = 30 * 86400                   # Recent riders: the races of the last 30 days ...
RECENT_MAX = 20                         # ... the newest 20 riders (and the lobby's members)
SOCIAL_NOT_OPEN = "Not open to join: ask for an invite."    # every reason from someone's choice (3.1)
SOCIAL_CANT_JOIN = "You can't join that lobby."             # the same at a join (2.3, 4.5)
SOCIAL_REFUSED = "That rider isn't taking friend requests."  # the receiver's prefs and their 50 waiting (2.1)


def social_on():
    """--social on (the default): the social calls, `features` has "social", the sweep pushes."""
    return core.ARGS is None or getattr(core.ARGS, "social", "on") != "off"


def social_path():
    """The social file: beside --state, named after it (hub_state.json -> hub_state.social.json); "" without it."""
    if not core.ARGS or not getattr(core.ARGS, "state", None):
        return ""
    root, ext = os.path.splitext(core.ARGS.state)
    return root + ".social" + (ext or ".json")


def social_prefs(aid):
    """An account's social prefs (SOCIAL.md 2.5, 4.2): requests, appear_offline, party_open."""
    return dict(SOCIAL_PREFS_DEFAULT, **core.S.social_prefs.get(aid, {}))


def appear_offline(acc):
    """ACC chose Appear offline (3.3): friends see it offline, and the public counts leave it out."""
    return bool(core.S.social_prefs.get(acc.id, {}).get("appear_offline"))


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
    return b in core.S.friends.get(a, {})


def blocked_either(a, b):
    return (a, b) in core.S.blocks or (b, a) in core.S.blocks


def social_rider(name):
    """The rider NAME names now (case-blind), else None: unknown, deleted, banned or a held old name (404)."""
    acc = accounts.name_owner(str(name)[:64]) if name else None
    return acc if acc is not None and not acc.banned else None


def social_level(acc):
    return ranked_rating.RM.levels.get(acc.id, 1)


def social_mark(*aids):
    for aid in aids:
        core.S.social_dirty.add(aid)


def request_live(r, now):
    return now < r["at"] + SOCIAL_REQUEST_S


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
    if f.pending is not None:                   # round TV1: a match voting on its track (Match found)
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
    pt = parties.party_shown(f)                 # round S2: their party (2+), its size; joinable when it admits you
    out = {"state": st, "event": "", "format": "", "course": "", "riders": 0, "of": 0, "ranked": False,
           "party": pt.size() if pt is not None else 0, "joinable": False, "why": ""}
    pwhy = parties.party_admits(pt, v) if pt is not None and v.party is not pt and st in ("hub", "lobby") else ""
    if st == "hub" and pt is not None and v.party is not pt:
        out.update(joinable=pwhy is None, why=pwhy or "")
    if st == "searching" and not f.queue_key[2]:
        out["event"], out["format"] = f.queue_key[0], f.queue_key[1]
        out["picks"] = [matchmaking.pick_json(k) for k in matchmaking.qkeys(f)]  # round MM: every pick (a ranked
                                                                                 # search: none shown)
    elif st == "lobby":
        lb = f.lobby
        why = lobbies.lobby_why(lb, v) if v.lobby is not lb else None
        joinable = (v.lobby is not lb and why is None) or pwhy is None
        out.update(event=lb.settings.get("event", ""), format=(lb.settings.get("rules") or {}).get("format", ""),
                   course=(lb.settings.get("track") or {}).get("title", ""), riders=len(lobbies.lobby_riders(lb)),
                   of=lobbies.lobby_cap(lb), joinable=joinable, why="" if joinable else (why or ""))
        if lobbies.lobby_spectators(lb):        # round SV2: riders and spectators apart (none: as before)
            out["spectators"] = len(lobbies.lobby_spectators(lb))
    elif st == "racing" and f.pending is not None and getattr(f.race, "state", "done") == "done":
        # round MF: a match voting on its track (TV1's "racing"; no race yet: it raised here, ending the social tick)
        p = f.pending
        out.update(event=next((e for e in courses.QUEUE_EVENTS if e in p.events), "race"), format=p.fmt,
                   course=(p.track or {}).get("title", ""), riders=len(p.humans), of=p.need(),
                   why="Their event is under way.")
    elif st == "racing":
        r = f.race
        out.update(event=r.event, format=(r.rules or {}).get("format", ""), course=(r.track or {}).get("title", ""),
                   riders=len(r.humans), of=len(r.humans) + int(getattr(r, "ai", 0) or 0), ranked=bool(r.ranked),
                   why="Their event is under way.")
        # round SV2: a spectator reads "Spectating"; a private lobby's event takes V as a spectator (decision 6)
        if f in getattr(r, "spectators", ()):
            out["spectating"] = True
        if getattr(r, "spectators", ()):
            out["spectators"] = len(r.spectators)
        if spectate_join_why(f, v) is None:
            out.update(joinable=True, why="")
    return out


def spectate_join_why(f, v):
    """Round SV2 (decision 6): why V can't join friend F's running event as a spectator from Friends, else None: F's
    race is its private lobby's, V not in it, and the lobby takes V (lobby_why: a spectator's place, the visibility,
    blocks)."""
    r, lb = getattr(f, "race", None), getattr(f, "lobby", None)
    if r is None or lb is None or lb.matchmade or getattr(r, "lobby", None) is not lb or v.lobby is lb \
            or getattr(v, "race", None) is r:
        return "Their event is under way."
    return lobbies.lobby_why(lb, v)


def social_json(v):
    """V's social snapshot (GET /v1/friends, `friends.updated`; SOCIAL.md 7.2). Riders by their current names only:
    no account id; banned and deleted riders left out; requests_out lists undelivered requests like the others. Round
    S2: `invites` (delivered, still good), each friend's `in_party` and `invited` (an invite of V's to them pending,
    delivered or not)."""
    now, mono = time.time(), time.monotonic()

    def shown(aid):
        a = core.S.accounts.get(aid)
        return a if a is not None and a.name_set and not a.banned else None
    friends = []
    for fid, since in core.S.friends.get(v.id, {}).items():
        f = shown(fid)
        if f is not None:
            friends.append({"name": f.name, "level": social_level(f), "since": records.iso(since),
                            "in_party": v.party is not None and f.party is v.party,      # (round S2)
                            "invited": any(i["from"] == v.id and i["to"] == fid
                                           and parties.invite_problem(i, mono) is None
                                           for i in core.S.social_invites.values()),
                            "presence": presence_json(f, v)})
    rin, rout = [], []
    for (a, b), r in sorted(core.S.requests.items(), key=lambda x: (x[1]["at"], x[0])):
        if not request_live(r, now):
            continue
        if b == v.id and r["delivered"] and shown(a) is not None:
            rin.append({"name": core.S.accounts[a].name, "level": social_level(core.S.accounts[a]),
                        "at": records.iso(r["at"]),
                        "quiet": bool(r.get("quiet"))})
        elif a == v.id and shown(b) is not None:
            rout.append({"name": core.S.accounts[b].name, "at": records.iso(r["at"])})
    blocked = [{"name": core.S.accounts[w].name, "at": records.iso(t)} for (by, w),
               t in sorted(core.S.blocks.items(), key=lambda x: x[1])
               if by == v.id and shown(w) is not None]
    return {"friends": sorted(friends, key=lambda x: x["name"].lower()), "requests_in": rin, "requests_out": rout,
            "invites": parties.invites_json(v, mono), "blocked": blocked, "prefs": social_prefs(v.id),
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
    if not force and h == core.S.social_hash.get(v.id):
        return False
    core.S.social_hash[v.id] = h
    core.S.push(v, "friends.updated", {"social": snap})
    return True


def social_reply(v):
    """A social call's reply: V's snapshot, remembered as sent (the sweep pushes only a later change)."""
    snap = social_json(v)
    core.S.social_hash[v.id] = social_hash(snap)
    return {"social": snap}


def social_after_results(acc):
    """Race.finish, after ACC's race.results: the one snapshot a racer gets (3.2); round S2: its party as it is now
    (party.updated, with a reason held during the race)."""
    if social_on():
        core.S.social_held.discard(acc.id)
        social_push(acc, force=True)
        if acc.party is not None or acc.id in core.S.party_due:
            core.S.push(acc, "party.updated", parties.party_reply(acc, core.S.party_due.pop(acc.id, "")))


def social_stream_open(acc):
    """A new event stream (3.2, the review's nit 3): the viewer's last hash is forgotten, so the next sweep sends its
    snapshot whatever the client fetched before."""
    core.S.social_hash.pop(acc.id, None)
    core.S.social_dirty.add(acc.id)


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
    return (a.name, a.name_set, bool(a.banned), a.events is not None, bool(a.ticket), tuple(matchmaking.qkeys(a)),
            lsig, rsig,
            social_level(a), appear_offline(a), psig)


def social_sweep():
    """Once a second (social_tick, under LOCK): expiries once an hour, a failed save again, then the accounts whose
    presence inputs changed (their signature) or that a social call marked, their online friends' snapshots built,
    and `friends.updated` pushed where a viewer's differs from the last sent (at most one a second each; none to a
    rider whose race is under way). @return how many were pushed"""
    if not social_on():
        return 0
    wall = time.time()
    if wall - core.S.social_expired_at >= 3600:
        social_expire(wall)
    if core.S.social_save_due:
        save_social()
    parties.invites_sweep(time.monotonic())     # round S2: invites past their life or their place
    parties.party_sweep()                       # round S2: party.updated where a party's view changed
    for a in list(core.S.accounts.values()):
        sig = social_sig(a)
        if core.S.social_sigs.get(a.id) != sig:
            core.S.social_sigs[a.id] = sig
            core.S.social_dirty.add(a.id)
    viewers = set(core.S.social_held)
    for aid in core.S.social_dirty:
        viewers.add(aid)
        viewers.update(core.S.friends.get(aid, ()))
    core.S.social_dirty.clear()
    pushed = 0
    for aid in sorted(viewers):
        v = core.S.accounts.get(aid)
        if v is None or v.events is None:
            core.S.social_held.discard(aid)
            continue
        if social_hold(v):
            core.S.social_held.add(aid)
            continue
        core.S.social_held.discard(aid)
        pushed += social_push(v)
    return pushed


def social_tick():
    """Every second: social_sweep."""
    while not core.STOP.is_set():
        time.sleep(1)
        with core.LOCK:
            social_sweep()


def social_expire(wall):
    """Requests past their 30 days, declines past theirs and released names' holds past theirs dropped (at the load
    and once an hour)."""
    core.S.social_expired_at = wall
    gone = [k for k, r in core.S.requests.items() if not request_live(r, wall)]
    for k in gone:
        del core.S.requests[k]
        social_mark(*k)
    old = [k for k, until in core.S.declines.items() if until <= wall]
    for k in old:
        del core.S.declines[k]
    if gone or old:
        save_social()
    held = [k for k, h in core.S.names_held.items() if h[1] <= wall]
    for k in held:
        del core.S.names_held[k]
    if held:
        accounts.save_state()


# ---- the social file (7.1) ----

def social_data():
    """The social file's content (accounts that last: not the test names of auth/dev)."""
    keep = {a.id for a in core.S.accounts.values() if accounts.account_lasts(a)}
    return {"version": SOCIAL_VERSION,
            "friends": sorted([a, b, since] for a, m in core.S.friends.items() for b, since in m.items()
                              if a < b and a in keep and b in keep),
            "requests": sorted([a, b, r["at"], int(bool(r["delivered"]))] for (a, b), r in core.S.requests.items()
                               if a in keep and b in keep),
            "declines": sorted([by, f, until] for (by, f), until in core.S.declines.items() if by in keep
                               and f in keep),
            "blocks": sorted([by, w, at] for (by, w), at in core.S.blocks.items() if by in keep and w in keep),
            "prefs": {str(aid): dict(p) for aid, p in sorted(core.S.social_prefs.items())
                      if aid in keep and dict(SOCIAL_PREFS_DEFAULT, **p) != SOCIAL_PREFS_DEFAULT}}


def save_social():
    """The social file (a temporary file, fsync, rename; 0600). A failed save is logged once, the change stands in
    memory and social_sweep saves again each second until it works; the call that made it still answers 200 (7.1).
    @return saved (or nothing to save to)"""
    path = social_path()
    if not path or core.S.social_ro:
        core.S.social_save_due = False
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
        if core.S.social_save_due:
            core.log(f"social: {path} saved again")
        core.S.social_save_due = False
        return True
    except OSError as e:
        if not core.S.social_save_due:
            core.log(f"social: saving {path} failed ({type(e).__name__}: {e}): kept in memory, saved again each second")
        core.S.social_save_due = True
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
        core.S.social_ro = True
        core.log(
            f"social: {path} not loaded ({type(e).__name__}: {e}): social changes stay in memory, never saved over it")
        return
    wall, orphans = time.time(), 0

    def ids(*xs):
        return all(isinstance(x, int) and x in core.S.accounts for x in xs) and len(set(xs)) == len(xs)
    try:
        for a, b, since in data.get("friends", []):
            if ids(a, b):
                core.S.friends.setdefault(a, {})[b] = core.S.friends.setdefault(b, {})[a] = float(since)
            else:
                orphans += 1
        for a, b, at, delivered in data.get("requests", []):
            if not ids(a, b):
                orphans += 1
            elif wall < float(at) + SOCIAL_REQUEST_S:
                core.S.requests[(a, b)] = {"at": float(at), "delivered": bool(delivered), "quiet": False}
        for by, f_, until in data.get("declines", []):
            if not ids(by, f_):
                orphans += 1
            elif float(until) > wall:
                core.S.declines[(by, f_)] = float(until)
        for by, w, at in data.get("blocks", []):
            if ids(by, w):
                core.S.blocks[(by, w)] = float(at)
            else:
                orphans += 1
        for k, p in (data.get("prefs") or {}).items():
            aid = int(k)
            if aid not in core.S.accounts:
                orphans += 1
                continue
            core.S.social_prefs[aid] = {x: p[x] for x in SOCIAL_PREFS_DEFAULT if x in p and (
                p[x] in SOCIAL_REQUEST_PREFS if x == "requests" else isinstance(p[x], bool))}
    except (TypeError, ValueError) as e:
        core.log(f"social: {path}: a broken row ({type(e).__name__}: {e}); the rows before it kept")
    core.S.social_expired_at = wall
    core.log(f"social: {sum(len(m) for m in core.S.friends.values()) // 2} friendships, {len(core.S.requests)} requests, "
             f"{len(core.S.declines)} declines, {len(core.S.blocks)} blocks from {path}"
             + (f"; {orphans} rows naming a missing account dropped" if orphans else ""))
    if orphans:
        save_social()


# ---- the calls (7.2) ----

def social_gate(acc):
    if not social_on():
        raise core.Fail(503, "social_off", "Friends are off on this service.")
    if not acc.name_set:
        raise core.Fail(403, "name_required", "Choose your rider name first.")


def social_name(text):
    name = urllib.parse.unquote(str(text or ""))[:64]
    if not name:
        raise core.Fail(400, "bad_request", "Name a rider.")
    return name


def social_counts(acc):
    """The admin's counts for ACC (7.5): never who."""
    aid = acc.id
    return {"friends": len(core.S.friends.get(aid, {})), "requests_in": sum(b == aid for a, b in core.S.requests),
            "requests_out": sum(a == aid for a, b in core.S.requests),
            "blocks": sum(by == aid for by, w in core.S.blocks),
            "blocked_by": sum(w == aid for by, w in core.S.blocks)}


def friends_make(a, b):
    """A and B become friends: the requests and declines between them go."""
    now = time.time()
    core.S.friends.setdefault(a.id, {})[b.id] = now
    core.S.friends.setdefault(b.id, {})[a.id] = now
    for k in ((a.id, b.id), (b.id, a.id)):
        core.S.requests.pop(k, None)
        core.S.declines.pop(k, None)
    social_mark(a.id, b.id)
    core.log(f"social: {a.id} and {b.id} are friends")


def friends_end(a_id, b_id):
    changed = b_id in core.S.friends.get(a_id, {})
    core.S.friends.get(a_id, {}).pop(b_id, None)
    core.S.friends.get(b_id, {}).pop(a_id, None)
    return changed


def social_request(acc, name):
    """POST /v1/friends/requests {name} (2.1): a request, or an accept when they asked you first (and it reached you).
    Undelivered (their decline in the last 30 days, or their block): kept on your side only, answered alike."""
    to = social_rider(name)
    if to is None:
        raise core.Fail(404, "not_found", "No such rider.")
    if to is acc:
        raise core.Fail(409, "not_allowed", "That's you.")
    if is_friend(acc.id, to.id):
        raise core.Fail(409, "not_allowed", "You're already friends.")
    if (acc.id, to.id) in core.S.blocks:
        raise core.Fail(409, "not_allowed", f"Unblock {to.name} first.")
    now = time.time()
    mine = core.S.requests.get((acc.id, to.id))
    if mine is not None and request_live(mine, now):
        raise core.Fail(409, "not_allowed", "Already sent.")
    if len(core.S.friends.get(acc.id, {})) >= SOCIAL_FRIENDS_MAX:
        raise core.Fail(409, "not_allowed", f"You have {SOCIAL_FRIENDS_MAX} friends. Remove one first.")
    theirs = core.S.requests.get((to.id, acc.id))
    if theirs is not None and theirs["delivered"] and request_live(theirs, now):
        friends_make(acc, to)                   # crossing requests: an accept
        save_social()
        return dict(social_reply(acc), result="accepted")
    if sum(1 for (a, _), r in core.S.requests.items() if a == acc.id and request_live(r, now)) >= SOCIAL_OUT_MAX:
        raise core.Fail(409, "not_allowed", f"You have {SOCIAL_OUT_MAX} requests waiting. Cancel one first.")
    day = levels.xp_day(now)
    sent = core.S.social_day.get(acc.id)
    if sent is not None and sent[0] == day and sent[1] >= SOCIAL_DAY_MAX:
        raise core.Fail(429, "rate_limited", "Try again tomorrow.")
    pref = social_prefs(to.id)["requests"]
    waiting = sum(1 for (_, b), r in core.S.requests.items() if b == to.id and r["delivered"] and request_live(r, now))
    if pref == "nobody" or waiting >= SOCIAL_IN_MAX or (
            pref == "friends_of_friends" and not set(core.S.friends.get(acc.id, {})) & set(
                    core.S.friends.get(to.id, {}))):
        raise core.Fail(409, "not_allowed", SOCIAL_REFUSED)
    delivered = (to.id, acc.id) not in core.S.blocks and core.S.declines.get((to.id, acc.id), 0.0) <= now
    cancelled = core.S.social_cancels.get((acc.id, to.id))
    core.S.requests[(acc.id, to.id)] = {"at": now, "delivered": delivered, "quiet": delivered and cancelled is not None
                                        and time.monotonic() - cancelled < SOCIAL_QUIET_S}
    core.S.social_day[acc.id] = [day, (sent[1] if sent is not None and sent[0] == day else 0) + 1]
    social_mark(acc.id, to.id)
    core.log(f"social: {acc.id} sent a friend request to {to.id}")
    save_social()
    return dict(social_reply(acc), result="sent")


def social_answer(acc, name, accept):
    """POST /v1/friends/requests/{name}/accept | decline (2.1). A decline: gone from your Requests, kept pending on
    the sender's side until it expires, and that sender's requests kept undelivered for 30 days."""
    frm = social_rider(name)
    now = time.time()
    r = core.S.requests.get((frm.id, acc.id)) if frm is not None else None
    if r is None or not r["delivered"] or not request_live(r, now):
        raise core.Fail(404, "not_found", "No such request.")
    if accept:
        if len(core.S.friends.get(acc.id, {})) >= SOCIAL_FRIENDS_MAX:
            raise core.Fail(409, "not_allowed", f"You have {SOCIAL_FRIENDS_MAX} friends. Remove one first.")
        friends_make(acc, frm)
        save_social()
        return dict(social_reply(acc), result="accepted")
    r["delivered"], r["quiet"] = False, False
    core.S.declines[(acc.id, frm.id)] = now + SOCIAL_DECLINE_S
    social_mark(acc.id)                         # (the sender's view doesn't change)
    core.log(f"social: {acc.id} declined a request")
    save_social()
    return dict(social_reply(acc), result="declined")


def social_cancel(acc, name):
    """DELETE /v1/friends/requests/{name}: the sender cancels (delivered or not); a re-send within 24 h: no toast."""
    to = social_rider(name)
    r = core.S.requests.pop((acc.id, to.id), None) if to is not None else None
    if r is None or not request_live(r, time.time()):
        raise core.Fail(404, "not_found", "No such request.")
    core.S.social_cancels[(acc.id, to.id)] = time.monotonic()
    social_mark(acc.id, to.id)
    core.log(f"social: {acc.id} cancelled a request")
    save_social()
    return dict(social_reply(acc), result="cancelled")


def social_unfriend(acc, name):
    """DELETE /v1/friends/{name} (2.2): gone from both lists at once, silently."""
    f = social_rider(name)
    if f is None or not friends_end(acc.id, f.id):
        raise core.Fail(404, "not_found", "No such friend.")
    social_mark(acc.id, f.id)
    core.log(f"social: {acc.id} removed a friend")
    save_social()
    return dict(social_reply(acc), result="removed")


def social_block(acc, name):
    """POST /v1/blocks {name} (2.3): one-way and private. The friendship ends; your request to them goes; theirs to
    you stays pending on their side, never delivered. Matchmaking never reads it (Q-S2)."""
    w = social_rider(name)
    if w is None:
        raise core.Fail(404, "not_found", "No such rider.")
    if w is acc:
        raise core.Fail(409, "not_allowed", "That's you.")
    if (acc.id, w.id) not in core.S.blocks:
        if sum(by == acc.id for by, _ in core.S.blocks) >= SOCIAL_BLOCKS_MAX:
            raise core.Fail(409, "not_allowed", f"You have {SOCIAL_BLOCKS_MAX} blocks.")
        core.S.blocks[(acc.id, w.id)] = time.time()
        friends_end(acc.id, w.id)
        pt = acc.party                          # round S2 (2.3): a shared party: an ordinary leave or remove
        if pt is not None and w.party is pt:
            if acc is pt.leader:
                parties.party_remove(pt, w, lobby_too=False)  # (no one thrown out of a lobby: 2.3's Lobbies row)
            else:
                parties.party_leave(acc, f"{acc.name} left the party")
        core.S.requests.pop((acc.id, w.id), None)
        theirs = core.S.requests.get((w.id, acc.id))
        if theirs is not None:
            theirs["delivered"], theirs["quiet"] = False, False
        social_mark(acc.id, w.id)
        core.log(f"social: {acc.id} blocked a rider")
        save_social()
    return dict(social_reply(acc), result="blocked")


def social_unblock(acc, name):
    """DELETE /v1/blocks/{name}: no friendship comes back; undelivered requests stay undelivered."""
    w = social_rider(name)
    if w is None or core.S.blocks.pop((acc.id, w.id), None) is None:
        raise core.Fail(404, "not_found", "No such block.")
    social_mark(acc.id, w.id)
    core.log(f"social: {acc.id} unblocked a rider")
    save_social()
    return dict(social_reply(acc), result="unblocked")


def social_prefs_set(acc, body):
    """PUT /v1/me/social {requests, appear_offline, party_open} (any subset): 400 bad_request for an unknown field or
    value."""
    for k, v in body.items():
        if k not in SOCIAL_PREFS_DEFAULT or (v not in SOCIAL_REQUEST_PREFS if k == "requests"
                                             else not isinstance(v, bool)):
            raise core.Fail(400, "bad_request", f"Bad field {k}." if k in SOCIAL_PREFS_DEFAULT else f"No field {k}.")
    p = social_prefs(acc.id)
    if any(p[k] != v for k, v in body.items()):
        p.update(body)
        core.S.social_prefs[acc.id] = p
        social_mark(acc.id)
        core.log(f"social: {acc.id} prefs: requests {p['requests']}, appear offline "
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
        raise core.Fail(404, "not_found", "No such friend.")
    st = presence_state(f, acc)
    if st == "racing" and f.pending is None and spectate_join_why(f, acc) is None:
        return lobby_join(f.lobby, acc, body, "friends")    # round SV2 (decision 6): watch their event
    if st not in ("hub", "lobby"):
        raise core.Fail(409, "not_allowed", JOIN_WORDS[st])
    pt = parties.party_shown(f)
    if pt is not None and acc.party is not pt:
        why = parties.party_admits(pt, acc)
        if why is None:
            return parties.party_join_friend(acc, f, pt, body)
        if st == "hub" or acc.lobby is f.lobby:
            if why == SOCIAL_NOT_OPEN:
                core.log(f"party {pt.id}: {acc.id}'s join refused (not admitted)")
            raise core.Fail(409, "full" if "full" in why else "not_allowed", parties.PARTY_CANT_JOIN
                            if why == SOCIAL_NOT_OPEN
                            else why)
    if st != "lobby":
        raise core.Fail(409, "not_allowed", JOIN_WORDS[st])
    return lobby_join(f.lobby, acc, body, "friends")


def lobby_join(lb, acc, body, via):
    """ACC joins LB (POST /v1/lobbies/{code}/join, VIA code; POST /v1/friends/{name}/join, VIA friends). The client
    joins from the hub only (a stale membership or search is dropped first, round HL); full, a Showoff's two and an
    event under way refused; then lobby_refusal's reasons from someone's choice, all in one sentence. Round SV2
    (decisions 6, 7): a client that spectates comes in as a spectator when the rider places are full or the event
    runs (it watches the running event at once: Race.watch_late)."""
    if acc.lobby is lb:
        acc.stale_lobby = None                  # round HL: the client shows it again
        return {"lobby": lb.json()}
    if lb.matchmade:                            # round TV1: a match lobby fills from matchmaking only
        raise core.Fail(409, "not_allowed", "That's a match lobby: it fills from matchmaking.")
    pt = parties.party_of(acc)
    if pt is not None:                          # round S2 (SOCIAL.md 4.5): the leader's party joins whole
        if acc is not pt.leader:
            raise core.Fail(409, "party", parties.PARTY_WORDS["join"])
        parties.party_move_check(pt)
        parties.party_lobby_check(pt, lb, via)
        gear.riders_of(body, acc)
        parties.party_lobby_join(pt, lb, "from Friends" if via == "friends" else "by code")
        return {"lobby": lb.json()}
    if acc.lobby or acc.ticket:                 # round HL (fork issue #6): the client joins from the hub only
        presence.drop_stale(acc, f"joins lobby {lb.code}", keep_race=False)
    place = lobbies.lobby_place(lb, acc)        # round SV2: a rider place, else a spectator's (OL1b's 1v1 words kept)
    if place is None:
        words = lobbies.lobby_full_words(lb, acc)
        raise core.Fail(409, "not_allowed" if "under way" in words else "full", words)
    if lobbies.lobby_refusal(lb, acc, via):     # round S1: a removal, a block either way, Code only from Friends
        core.log(f"lobby {lb.code}: {acc.id}'s join refused (not admitted, {via})")
        raise core.Fail(409, "not_allowed", SOCIAL_CANT_JOIN)
    gear.riders_of(body, acc)
    lobbies.lobby_enter(lb, acc, "from Friends" if via == "friends" else "", spectator=place == "spectator")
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
    raise core.Fail(404, "not_found", f"No call {method} /{'/'.join(p)}.")


# ---- Recent riders (2.1): results.db read outside LOCK (Handler.recent_call, a pre-route dispatch) ----

def recent_rows(aid, now):
    """The riders AID raced with since NOW - 30 days, newest first: [(account id, started_at, course)] (one SQLite
    read under the records' lock, never LOCK)."""
    with records.RECORDS.mu:
        rows = records.RECORDS.db.execute(
            "SELECT o.account_id AS aid, r.started_at AS at, r.pack, r.location, r.board, r.title FROM race_riders m "
            "JOIN race_riders o ON o.run_key = m.run_key AND o.account_id > 0 AND o.account_id != m.account_id "
            "JOIN races r ON r.run_key = m.run_key WHERE m.account_id = ? AND r.started_at >= ? "
            "AND r.outcome NOT IN ('failed', 'called_off') ORDER BY r.started_at DESC LIMIT 2000",
            (aid, now - RECENT_S)).fetchall()
    return [(x["aid"], x["at"], profiles.course_title(x)) for x in rows]


def recent_json(acc, rows):
    """GET /v1/riders/recent's reply (under LOCK): the lobby's members, then ROWS' riders (deleted and banned ones
    skipped, each once), at most RECENT_MAX of those; a rider you blocked shows `blocked`."""
    now, out, seen = time.time(), [], {acc.id}

    def row(a, at, course):
        theirs = core.S.requests.get((a.id, acc.id))
        mine = core.S.requests.get((acc.id, a.id))
        return {"name": a.name, "level": social_level(a), "last_raced": records.iso(at) if at else None,
                "course": course,
                "friend": is_friend(acc.id, a.id), "sent": mine is not None and request_live(mine, now),
                "wants_you": theirs is not None and theirs["delivered"] and request_live(theirs, now),
                "blocked": (acc.id, a.id) in core.S.blocks}
    for m in (acc.lobby.members if acc.lobby is not None else []):
        if m[0].id not in seen and m[0].name_set and not m[0].banned:
            seen.add(m[0].id)
            out.append(row(m[0], None, ""))
    n = 0
    for aid, at, course in rows:
        a = core.S.accounts.get(aid)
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
    gone = [k for k in core.S.requests if acc.id in k]
    for k in gone:
        del core.S.requests[k]
        social_mark(*k)
    social_mark(acc.id, *core.S.friends.get(acc.id, ()))
    if gone:
        save_social()
    parties.party_forget(acc)                   # round S2: its invites both ways (its party: revoke_account)


def social_clear_requests(acc):
    """The admin's `social clear-requests WHO`: the rider's outgoing requests dropped (spam). @return how many"""
    gone = [k for k in core.S.requests if k[0] == acc.id]
    for k in gone:
        del core.S.requests[k]
        social_mark(*k)
    if gone:
        save_social()
        core.log(f"social: {acc.id}'s {len(gone)} outgoing request(s) dropped by the admin")
    return len(gone)


def social_forget(acc):
    """Deletion (7.6): every social row about ACC (friendships, requests and declines both ways, blocks made and of
    it, its prefs, its held names), saved before the account goes from the state file. @return anything removed"""
    aid = acc.id
    changed = bool(core.S.friends.get(aid))
    for fid in list(core.S.friends.get(aid, {})):
        friends_end(aid, fid)
        social_mark(fid)
    core.S.friends.pop(aid, None)
    for book in (core.S.requests, core.S.declines, core.S.blocks):
        for k in [k for k in book if aid in k]:
            del book[k]
            social_mark(*k)
            changed = True
    changed = core.S.social_prefs.pop(aid, None) is not None or changed
    for k in [k for k, h in core.S.names_held.items() if h[0] == aid]:
        del core.S.names_held[k]
    for k in [k for k in core.S.social_cancels if aid in k]:
        del core.S.social_cancels[k]
    for book in (core.S.social_sigs, core.S.social_hash, core.S.social_day):
        book.pop(aid, None)
    core.S.social_held.discard(aid)
    core.S.social_dirty.discard(aid)
    parties.party_forget(acc)                   # round S2: its invites both ways (its party: revoke_account)
    if changed:
        save_social()
    return changed


def social_export(acc):
    """The export's `social` (7.6): friends, requests in (those delivered) and out (undelivered ones like the others),
    the blocks and declines this rider made, its prefs. Never who blocked or declined it."""
    aid, now = acc.id, time.time()

    def nm(x):
        return core.S.accounts[x].name if x in core.S.accounts else records.DELETED_RIDER
    return {"friends": [{"name": nm(f), "since": records.iso(t)} for f, t in sorted(core.S.friends.get(aid, {}).items(),
                                                                           key=lambda x: x[1])],
            "requests_in": [{"name": nm(a), "at": records.iso(r["at"])} for (a, b), r in core.S.requests.items()
                            if b == aid and r["delivered"] and request_live(r, now)],
            "requests_out": [{"name": nm(b), "at": records.iso(r["at"])} for (a, b), r in core.S.requests.items()
                             if a == aid and request_live(r, now)],
            "blocks": [{"name": nm(w), "at": records.iso(t)} for (by, w), t in core.S.blocks.items() if by == aid],
            "declines": [{"name": nm(f), "until": records.iso(u)} for (by, f), u in core.S.declines.items()
                         if by == aid and u > now],
            "prefs": social_prefs(aid)}
