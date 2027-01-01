"""Parties and invites: a party's life, its queueing and lobby moves together, and the invites to a party or a lobby
(docs/online/SOCIAL.md 4, 5).
"""
import secrets
import time

from . import (
    achievement_store, core, courses, gear, lobbies, matchmaking, ranked_queue, ranked_rating, server_exe, social)


# ---- parties, invites, ranked duos (docs/online/SOCIAL.md 4, 5, 7.2) ----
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
               "showoff": "A party plays Showoff in a lobby.",      # (round SP: the game's row hint; no "1v1")
               "in_lobby": "Leave the lobby first."}
DUO_WORDS = {"partner_locked": "{} hasn't opened ranked yet.", "partner_cooldown": "{} can't search ranked right now.",
             "partner_build": "{} needs the update.", "partner_busy": "{} is busy."}


class Party:
    """A party (SOCIAL.md 4.1): 1-6 riders who go places together, in memory only; its leader moves it. A party of one
    exists only while one of its invites is pending (4.2) and is never shown in presence."""

    def __init__(self, leader):
        self.id = core.S.next_party
        core.S.next_party += 1
        self.leader = leader
        self.members = [[leader, time.monotonic()]]     # [account, joined (monotonic)] in join order
        self.removed = set()                            # the riders its leader removed (account ids): Join refused
        self.sig = None                                 # what its last party.updated showed (party_sweep)
        leader.party = self
        core.S.parties[self.id] = self

    def accs(self):
        return [m[0] for m in self.members]

    def size(self):
        return len(self.members)

    def open(self):
        """Open to the leader's friends (Q-S4's default) or invite only: the leader's party_open pref."""
        return social.social_prefs(self.leader.id)["party_open"]

    def state(self):
        a = self.leader
        return "racing" if social.in_race(a) else "searching" if a.ticket else "lobby" if a.lobby is not None else "hub"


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
            "members": [{"name": a.name, "level": social.social_level(a), "riders": a.riders,
                         "looks": gear.looks_forward(a), "look": achievement_store.look_json(a),
                         "leader": a is p.leader, "you": a is v, "away": a.events is None, "busy": busy_of(a)}
                        for a in p.accs()]}


def party_reply(v, reason=""):
    return {"party": party_json(v.party, v), "reason": reason}


def party_sig(p):
    return (p.leader.id, p.open(), p.state(), tuple((a.id, a.name, tuple(a.riders), repr(a.looks), a.events is None,
                                                     busy_of(a), social.social_level(a),
                                                     repr(achievement_store.look_json(a))) for a in p.accs()))


def party_push(a, reason=""):
    """party.updated {party, reason} to A; held while its race runs (3.2: the client's ring isn't drained in a race),
    then sent after its race.results (social_after_results)."""
    if not social.social_on():
        return
    if social.social_hold(a):
        core.S.party_due[a.id] = reason or core.S.party_due.get(a.id, "")
        return
    core.S.party_due.pop(a.id, None)
    core.S.push(a, "party.updated", party_reply(a, reason))


def party_broadcast(p, reasons=None, default=""):
    for a in p.accs():
        party_push(a, (reasons or {}).get(a.id, default))
    p.sig = party_sig(p)
    social.social_mark(*[a.id for a in p.accs()])


def party_stop_search(p, words):
    """Any change to a searching party stops its search (4.4, R2's ranked_duo_split rule for every entry): every
    member's row out of the queue and each told why (queue.status idle, `reason` party, WORDS). A search is never
    carried on smaller. @return it was searching"""
    accs = p.accs()
    if not any(a.ticket for a in accs):
        return False
    core.S.queue[:] = [e for e in core.S.queue if not any(e[0] is a for a in accs)]
    for a in accs:
        if a.ticket:
            a.ticket, a.ranked_mate, a.unranked_ok = None, None, False
            core.S.push(a, "queue.status",
                        {"queue": dict(matchmaking.queue_json(a), state="idle", reason="party", message=words)})
    core.log(f"party {p.id}: its search stopped")
    social.social_mark(*[a.id for a in accs])
    return True


def party_pending(p):
    """P has a party invite pending from one of its members (a party of one lives on it)."""
    now = time.monotonic()
    return any(inv["party"] is p and inv["kind"] == "party" and invite_problem(inv, now) is None
               for inv in core.S.social_invites.values())


def party_end(p, reasons=None, default="The party ended"):
    """P ends: each member out (party.updated null with its reason), its invites dropped. The queue is left as it is
    (the callers stop a search first where one must stop: a duo's no-show keeps the present rider searching)."""
    core.S.parties.pop(p.id, None)
    accs = p.accs()
    p.members = []
    for a in accs:
        a.party, a.party_boot = None, False
    invites_drop(lambda inv: inv["party"] is p, end=False)
    for a in accs:
        party_push(a, (reasons or {}).get(a.id, default))
    social.social_mark(*[a.id for a in accs])
    core.log(f"party {p.id}: ended")


def party_changed(p, words, reasons=None):
    """S1's rule (review S1; SOCIAL.md 4.9): after any change to P's members or leader, its search stops (with
    WORDS), the leader's role passes to the longest-present member when the leader is gone, party.updated goes to
    every member (WORDS, or REASONS' own), presence is marked dirty; a party left with one member and no invite
    pending ends."""
    party_stop_search(p, f"The search stopped: {words}")
    reasons = dict(reasons or {})
    if not p.members:
        core.S.parties.pop(p.id, None)
        return
    if p.leader not in p.accs():
        p.leader = min(p.members, key=lambda m: m[1])[0]
        reasons[p.leader.id] = "You lead the party now"
        core.log(f"party {p.id}: {p.leader.id} leads now")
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
    social.social_mark(acc.id)
    core.log(f"party {p.id}: {acc.id} {'removed' if kick else 'left'} ({p.size()} left in it)")
    party_changed(p, words)


def party_join(p, acc, via):
    """ACC joins P (the checks done: party_admits, lobby_admits); its invites to P go."""
    p.members.append([acc, time.monotonic()])
    acc.party, acc.party_boot = p, False
    invites_drop(lambda inv: inv["to"] == acc.id and inv["party"] is p)
    core.log(f"party {p.id}: {acc.id} joined ({p.size()}, {via})")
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
        raise core.Fail(409, "party", PARTY_WORDS["in_lobby"])
    for a in p.accs():
        b = busy_of(a)
        if b:
            raise core.Fail(409, "party", f"Waiting for {a.name} ({b}).")
    for a in p.accs():
        if race_running(a):
            raise core.Fail(409, "party", f"{a.name} is in an event. Try again after it.")
    builds = core.ARGS.builds.split(",") if core.ARGS.builds and core.ARGS.builds != "*" else None
    datas = core.ARGS.data.lower().split(",") if core.ARGS.data and core.ARGS.data != "*" else None
    for a in p.accs():
        if a is p.leader:
            continue
        if builds is not None and a.build not in builds:
            raise core.Fail(409, "party", f"{a.name} needs the update.")
        if datas is not None and a.data.lower() not in datas:
            raise core.Fail(409, "party", f"{a.name}'s game data differs from the service's.")


def party_search(p, keys):
    """The party's Quick Match entry (4.4): one ticket for every member (R2's shape), the AI fill's 60 s from now.
    Round MM (HUB.md 57): KEYS its picks (one or more queue keys; a tuple: one)."""
    keys = [keys] if isinstance(keys, tuple) else list(keys)
    now, ticket = time.monotonic(), core.S.next_ticket
    core.S.next_ticket += 1
    for a in p.accs():
        a.queue_keys, a.ticket, a.unranked_ok, a.ranked_mate = keys, ticket, False, None
        core.S.queue.append((a, now))
    core.log(f"queue: party {p.id} ({p.size()} riders) searches ({len(core.S.queue)} searching)")
    for a in p.accs():
        if a is not p.leader:
            core.S.push(a, "queue.status", {"queue": matchmaking.queue_json(a)})
    social.social_mark(*[a.id for a in p.accs()])


def party_duo_words(f, mate):
    """R2's duo refusals in 4.6's words: the partner named, only the check that failed (nothing of the partner's
    own)."""
    if f.word in DUO_WORDS:
        f.message = DUO_WORDS[f.word].format(mate.name)
    elif f.word == "too_far":
        f.message = f"You're more than {f.extra.get('limit', ranked_queue.ranked_duo_limit())} rank points apart: a duo's limit."
    return f


def party_picks(pt, keys, lads):
    """Round SP (HUB.md 68; SOCIAL.md 4.4, 4.6): what party PT can play of a search's picks (KEYS, Quick Match's queue
    keys; LADDERS LADS, a ranked one's): Showoff is left out (a party plays it in a lobby), and of the ladders a party
    of 2 keeps Race (a duo) and a bigger one none. Refused (409 party) only when nothing is left: "A party plays Showoff
    in a lobby.", "Ranked Race takes duos." (3 or more), "Ranked Showoff is solo.". A 0.9.4 game sends its rider's
    Showoff with the other picks (its row greyed in a party, unticked only when alone).
    @return (the keys left, the ladder: "race" or "")"""
    if lads:
        if pt.size() == 2 and "race" in lads:
            if len(lads) > 1:
                core.log(f"queue: party {pt.id}: ranked {', '.join(x for x in lads if x != 'race')} left out (a duo)")
            return [("ranked", "", "race")], "race"
        raise core.Fail(409, "party", PARTY_WORDS["duos" if "race" in lads else "solo"])
    left = [k for k in keys if k[1] != "showoff"] if core.ARGS.showoff is None else []
    if not left:
        raise core.Fail(409, "party", PARTY_WORDS["showoff"])
    if len(left) < len(keys):
        core.log(f"queue: party {pt.id}: Showoff left out ({len(left)} of {len(keys)} picks searched)")
    return left, ""


def party_queue(pt, acc, body):
    """POST /v1/queue from a party (4.4, 4.6): a member's 409 party; the leader's Quick Match takes the party as one
    entry; ranked: the leader of 2's Race is R2's duo (ranked_search_group). Round MM (HUB.md 57): `picks` as a solo's
    (queue_request); Quick Match's several queues as one entry. Round SP: what the party can't play (Showoff; the
    ladders but a duo's Race) is left out, refused only when nothing is left (party_picks)."""
    if acc is not pt.leader:
        raise core.Fail(409, "party", PARTY_WORDS["search"])
    picks = body.get("picks") is not None
    if picks:
        keys, ranked = matchmaking.queue_request(body)
        lads = [k[2] for k in keys] if ranked else []
    else:
        lad = str(body.get("ranked") or "")
        lad = ranked_rating.LADDER_ALIAS.get(lad, lad)  # (round UR: v2's showoff, 0.9.0's trick: the freestyle ladder)
        if lad and lad not in ranked_rating.LADDERS:
            raise core.Fail(400, "bad_request", "ranked: race or freestyle.")
        keys, lads = [] if lad else [matchmaking.queue_event_key(body)], [lad] if lad else []
    keys, ranked = party_picks(pt, keys, lads)
    party_move_check(pt)
    gear.riders_of(body, acc)
    if ranked:
        if acc.ticket and acc.queue_key == ("ranked", "", ranked) and getattr(acc, "ranked_mate", None) is not None:
            return {"queue": matchmaking.queue_json(acc)}
        party_stop_search(pt, f"{acc.name} started another search")
        party_vote_leave(pt)
        mate = next(a for a in pt.accs() if a is not acc)
        try:
            return ranked_queue.ranked_search_group([acc, mate], ranked)
        except core.Fail as f:
            raise party_duo_words(f, mate)
    if any(k[1] == "jam" for k in keys) and not server_exe.server_keys()["jam"]:
        raise core.Fail(409, "not_allowed", "Jam is not available on this game server yet: pick Showoff.")
    ranked_rating.qm_cooldown_check([acc] + [a for a in pt.accs() if a is not acc])  # round UR (RANKED.md 19.3)
    if acc.ticket and set(matchmaking.qkeys(acc)) == set(keys):
        return {"queue": matchmaking.queue_json(acc)}
    party_stop_search(pt, f"{acc.name} started another search")
    party_vote_leave(pt)
    if len(keys) > 1:
        courses.QUEUE_RNG.shuffle(keys)
    party_search(pt, keys)
    return {"queue": matchmaking.queue_json(acc)}


def party_admits(p, v, invited=False):
    """Why V can't join P (4.2, in 3.1's order), else None: an event under way, a search, full (the party, or its
    lobby), then one sentence for every reason from someone's choice (invite only, not the leader's friend, the
    removed list, a block either way with anyone in it, its lobby's admission). INVITED: an invite's accept (no
    friendship needed, past the removed list; the invite counts as the lobby's code; blocks still apply)."""
    if social.in_race(p.leader):
        return "Their event is under way."
    if p.leader.ticket:
        return "Their party is searching."
    if p.size() >= PARTY_MAX:
        return "Their party is full."
    lb = p.leader.lobby
    if lb is not None and v.lobby is not lb and lobbies.lobby_place(lb, v) is None:  # (round SV2: a spectator's place)
        return lobbies.lobby_full_words(lb, v, theirs=True)
    if not invited and (not p.open() or not social.is_friend(p.leader.id, v.id) or v.id in p.removed):
        return social.SOCIAL_NOT_OPEN
    if any(social.blocked_either(a.id, v.id) for a in p.accs()):
        return social.SOCIAL_NOT_OPEN
    if lb is not None and v.lobby is not lb and lobbies.lobby_admits(lb, v, "code" if invited else "party", p.leader):
        return social.SOCIAL_NOT_OPEN
    return None


def own_place_check(acc, target_lobby=None, party=None):
    """Join or accept from where ACC is (4.2): its race under way, its own lobby (unless it is the place's own) and its
    own search refused; a search of the party it is leaving stops when it leaves (party_leave); a Race Again vote it
    is in is left (vote_withdraw, after the checks)."""
    if race_running(acc):
        raise core.Fail(409, "not_allowed", "Try again after your event.")
    if acc.lobby is not None and acc.lobby is not target_lobby:
        raise core.Fail(409, "not_allowed", "Leave your lobby first.")
    mine = getattr(acc, "party", None)
    if acc.ticket and not (mine is not None and mine is not party and mine.size() >= 2
                           and any(a.ticket == acc.ticket for a in mine.accs() if a is not acc)):
        raise core.Fail(409, "not_allowed", "Cancel your search first.")


def vote_withdraw(acc):
    """ACC leaves an open Race Again vote (it went elsewhere): its vote withdrawn, back in the hub (acc.race cleared),
    so the vote can't carry it into a race."""
    r = acc.race
    if r is not None and getattr(r, "state", "") == "done" and getattr(r, "vote_open", False):
        r.votes.discard(acc.id)
        acc.race = None
        r.push_vote()


def party_lobby_check(p, lb, via):
    """The leader's party into LB (4.5): the lobby open, room for the whole party ("That lobby has 2 open spots: your
    party is 3."), and every member admitted (one sentence for a reason from someone's choice). Round SV2 (decision
    7): the rest past the free rider places spectate (party_places); a running event's lobby takes a party of
    spectators only."""
    if lobbies.party_places(p, lb) is None:
        if lb.state != "open" and not all(lobbies.has_spectate(a) for a in p.accs()):
            raise core.Fail(409, "not_allowed", "That lobby's event is under way. Try again after it.")
        # (the places its members can take: a spectator's only for a client that spectates)
        room = (lobbies.lobby_cap(lb) - len(lobbies.lobby_riders(lb)) if lb.state == "open" else 0) \
            + min(lobbies.spectator_cap(lb) - len(lobbies.lobby_spectators(lb)),
                  sum(lobbies.has_spectate(a) for a in p.accs()))
        raise core.Fail(409, "full",
                        f"That lobby has {max(0, room)} open spot{'' if room == 1 else 's'}: your party is "
                        f"{p.size()}.")
    for a in p.accs():
        if lobbies.lobby_admits(lb, a, via):
            core.log(f"lobby {lb.code}: party {p.id}'s join refused (not admitted, {via})")
            raise core.Fail(409, "not_allowed", social.SOCIAL_CANT_JOIN)


def party_lobby_join(p, lb, via):
    """The whole party joins LB (the checks done), the leader first; its search (if any) stopped, its vote left."""
    if p.leader.ticket:
        party_stop_search(p, f"{p.leader.name} joined a lobby")
    party_vote_leave(p)
    for a, spectator in lobbies.party_places(p, lb):  # round SV2: past the rider places, spectators (decision 7)
        lobbies.lobby_enter(lb, a, f"{via}, with a party", spectator=spectator)
    lb.broadcast()
    party_broadcast(p)


def party_lobby_leave(p, lb):
    """The leader leaves LB: the party leaves with them, back to the hub (each member's lobby.left "Your party left the
    lobby with ExampleRider")."""
    leader = p.leader
    for a in [x for x in p.accs() if x is not leader and x.lobby is lb]:
        lb.remove(a, why=f"Your party left the lobby with {leader.name}", party_move=True)
    lb.remove(leader, party_move=True)
    core.log(f"lobby {lb.code}: party {p.id} left with its leader ({p.size()})")
    party_broadcast(p)


def party_race_end(race):
    """A race's end (4.7, 4.8), after race.results and before any vote: a member whose game restarted during the race
    (kept for Rejoin event) leaves its party now."""
    for a in list(race.humans) + list(getattr(race, "spectators", ())):     # (round SV2: a spectator too)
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
        a, b = core.S.accounts.get(i), core.S.accounts.get(j)
        if a is None or b is None or a.party is None or a.party is not b.party or (i in ids) == (j in ids):
            continue
        on, off = (a, b) if i in ids else (b, a)
        missed = slots.get(off.id) in race.no_shows
        core.log(f"party {a.party.id}: the duo's partner {'missed the start' if missed else 'is not back'}: it ends")
        party_end(a.party, {on.id: f"{off.name} missed the start: you're back in the search alone" if missed
                            else "The party ended: you're back in the search alone",
                            off.id: "You missed the start: you left the party" if missed else "The party ended"})


def party_timeouts(now):
    """presence_sweep's party part (4.8): a member (the leader too) with no event stream for --member-timeout s leaves
    its party (its search stops); never during its race (the time-out counts again from the race's end)."""
    for p in list(core.S.parties.values()):
        for a in list(p.accs()):
            if a.events is not None or social.in_race(a) or a.party is not p:
                continue
            since = max(a.seen, getattr(a, "race_done_at", 0.0), a.lobby.race_ended if a.lobby is not None else 0.0)
            if now - since > core.ARGS.member_timeout:
                core.log(f"party {p.id}: {a.id} removed: not connected for {now - since:.0f} s")
                party_leave(a, f"{a.name} lost connection", "You were away too long and left the party")


def party_sweep():
    """Once a second (social_sweep): each party's party.updated when what it shows changed (a member away or back, busy
    lapsed, its state, a rename, riders or looks) since the last one sent."""
    for p in list(core.S.parties.values()):
        sig = party_sig(p)
        if sig != p.sig:
            party_broadcast(p)


# ---- invites (5.1) ----

def invite_problem(inv, now):
    """Why INV is no longer good, else None: expired; its place gone, in an event or full; its inviter gone from it."""
    if now >= inv["expires"]:
        return "expired"
    frm, to = core.S.accounts.get(inv["from"]), core.S.accounts.get(inv["to"])
    if frm is None or to is None or frm.banned or to.banned:
        return "gone"
    if inv["kind"] == "party":
        p = inv["party"]
        if core.S.parties.get(p.id) is not p or frm.party is not p:
            return "gone"
        if social.in_race(p.leader):
            return "event"
        if p.size() >= PARTY_MAX:
            return "full"
        lb = p.leader.lobby
        if lb is not None and to.lobby is not lb and lobbies.lobby_place(lb, to) is None:  # (round SV2)
            return "full"
        return None
    lb = inv["lobby"]
    if core.S.lobbies.get(lb.code) is not lb or frm.lobby is not lb:
        return "gone"
    if to.lobby is not lb and lobbies.lobby_place(lb, to) is None:  # round SV2: a spectator's place counts (decision 7)
        return "event" if lb.state != "open" else "full"
    return None


def invites_drop(pred, end=True):
    """Drops the invites PRED picks; with END, a party of one left with no invite pending ends (4.2)."""
    gone = [inv for inv in core.S.social_invites.values() if pred(inv)]
    ends = set()
    for inv in gone:
        core.S.social_invites.pop(inv["id"], None)
        social.social_mark(inv["from"], inv["to"])
        p = inv["party"]
        if end and p is not None and p.size() == 1 and core.S.parties.get(p.id) is p:
            ends.add(p)
    for p in ends:
        if core.S.parties.get(p.id) is p and p.size() == 1 and not party_pending(p):
            party_end(p, default="")


def invites_sweep(now):
    """Once a second: the invites past their life or no longer good dropped (and a party of one with none left)."""
    invites_drop(lambda inv: invite_problem(inv, now) is not None)


def invite_new(kind, frm, to, party=None, lobby=None, delivered=True):
    """An invite (5.1): an opaque id of 8 from the lobby codes' alphabet (only its receiver can use it); at most 8 held
    for a rider (the oldest dropped)."""
    while True:
        iid = "".join(secrets.choice(core.CODE_CHARS) for _ in range(8))
        if iid not in core.S.social_invites:
            break
    now = time.monotonic()
    inv = {"id": iid, "kind": kind, "from": frm.id, "to": to.id, "party": party, "lobby": lobby, "at": now,
           "expires": now + (PARTY_INVITE_S if kind == "party" else LOBBY_INVITE_S), "delivered": delivered}
    core.S.social_invites[iid] = inv
    if delivered:
        held = sorted((i for i in core.S.social_invites.values() if i["to"] == to.id and i["delivered"]
                       and invite_problem(i, now) is None), key=lambda i: (i["at"], i["id"]))
        for old in held[:max(0, len(held) - INVITES_HELD)]:
            invites_drop(lambda i, old=old: i is old)
    social.social_mark(frm.id, to.id)
    core.log(f"social: {frm.id} invited a friend ({kind} {party.id if party is not None else lobby.code})")
    return inv


def invite_rate(acc):
    """10 invites a minute per inviter (2.4): 429."""
    now = time.monotonic()
    sent = [t for t in core.S.invite_sent.get(acc.id, []) if now - t < 60.0]
    if len(sent) >= INVITE_RATE:
        core.S.invite_sent[acc.id] = sent
        raise core.Fail(429, "rate_limited", "Too many invites. Try again in a minute.")
    core.S.invite_sent[acc.id] = sent + [now]


def invite_friend(acc, name):
    """The friend an invite names (to friends only, 5.1): 404 "No such friend."; offline (Appear offline answers the
    same) and racing refused."""
    f = social.social_rider(name)
    if f is None or not social.is_friend(acc.id, f.id):
        raise core.Fail(404, "not_found", "No such friend.")
    st = social.presence_state(f, acc)
    if st == "offline":
        raise core.Fail(409, "not_allowed", social.JOIN_WORDS["offline"])
    if st == "racing":
        raise core.Fail(409, "not_allowed", "Invite after their event.")
    return f


def invite_pending(acc, f, kind):
    now = time.monotonic()
    return any(i["from"] == acc.id and i["to"] == f.id and i["kind"] == kind and invite_problem(i, now) is None
               for i in core.S.social_invites.values())


def party_invite(acc, name):
    """POST /v1/party/invite {name} (4.2, 5.1): any member invites a friend; with no party, a party of one (you
    leading) while it is pending. Not delivered (answered alike): a block either way with anyone in the party or its
    lobby, a removal from its lobby, the friend's decline of your invite in the last 10 minutes."""
    f = invite_friend(acc, name)
    p = acc.party
    if p is not None and f.party is p:
        raise core.Fail(409, "not_allowed", "They're already in your party.")
    if p is not None and p.leader.ticket:
        raise core.Fail(409, "not_allowed", "Your party is searching.")
    if social.in_race(acc) or (p is not None and social.in_race(p.leader)):
        raise core.Fail(409, "not_allowed", "Not during an event.")
    lb = (p.leader if p is not None else acc).lobby
    if lb is not None and f.lobby is not lb and lb.state != "open":
        raise core.Fail(409, "not_allowed", "Not during an event.")
    if lb is not None and f.lobby is not lb and lobbies.lobby_place(lb, f) is None:  # (round SV2: a spectator's place)
        raise core.Fail(409, "not_allowed", "Your lobby is full.")
    if p is not None and p.size() >= PARTY_MAX:
        raise core.Fail(409, "not_allowed", "Your party is full.")
    if invite_pending(acc, f, "party"):
        raise core.Fail(409, "not_allowed", "Already invited.")
    invite_rate(acc)
    if p is None:
        p = Party(acc)
        core.log(f"party {p.id}: made by {acc.id} (an invite)")
    lb = p.leader.lobby
    delivered = not any(social.blocked_either(a.id, f.id) for a in p.accs()) \
        and core.S.invite_cooldowns.get((acc.id, f.id), 0.0) <= time.monotonic() \
        and not (lb is not None and lb is not f.lobby and lobbies.lobby_admits(lb, f, "code"))
    invite_new("party", acc, f, party=p, delivered=delivered)
    if p.size() == 1 and p.sig != party_sig(p):         # (round R5A: once, not again on each of its invites)
        party_broadcast(p)
    return dict(social.social_reply(acc), party=party_json(p, acc), result="invited")


def lobby_invite(acc, lid, name):
    """POST /v1/lobbies/{id}/invite {name} (5.1): any lobby member invites a friend (as good as the code, whatever the
    lobby's visibility). Not delivered (answered alike): a block either way with anyone in it, its removal, the
    friend's decline of your invite in the last 10 minutes."""
    lb = acc.lobby
    if lb is None or str(lb.id) != lid:
        raise core.Fail(409, "not_allowed", "You are not in that lobby.")
    f = invite_friend(acc, name)
    if f.lobby is lb:
        raise core.Fail(409, "not_allowed", "They're already in your lobby.")
    if lobbies.lobby_place(lb, f) is None:      # round SV2: a spectator's place (decisions 6, 7)
        raise core.Fail(409, "not_allowed", "The event is under way." if lb.state != "open"
                        and not lobbies.has_spectate(f)
                        else "Your lobby is full.")
    if invite_pending(acc, f, "lobby"):
        raise core.Fail(409, "not_allowed", "Already invited.")
    invite_rate(acc)
    delivered = not lobbies.lobby_admits(lb, f, "code") \
        and core.S.invite_cooldowns.get((acc.id, f.id), 0.0) <= time.monotonic()
    invite_new("lobby", acc, f, lobby=lb, delivered=delivered)
    return dict(social.social_reply(acc), result="invited")


def invite_of(acc, iid):
    """The invite IID held for ACC, still good (else 410 gone: expired, the place gone or full, never delivered)."""
    inv = core.S.social_invites.get(str(iid)[:16].upper())
    if inv is None or inv["to"] != acc.id or not inv["delivered"] or invite_problem(inv, time.monotonic()):
        raise core.Fail(410, "gone", INVITE_GONE)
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
            return dict(social.social_reply(acc), party=party_json(p, acc), result="joined")
        lb = p.leader.lobby
        if any(social.blocked_either(a.id, acc.id) for a in p.accs()) or (
                lb is not None and acc.lobby is not lb and lobbies.lobby_admits(lb, acc, "code")):
            raise core.Fail(410, "gone", INVITE_GONE)
        if p.leader.ticket:
            raise core.Fail(409, "not_allowed", f"{p.leader.name}'s party is searching.")
        own_place_check(acc, lb, p)
        if acc.party is not None:
            party_leave(acc, f"{acc.name} left the party")
        vote_withdraw(acc)
        gear.riders_of(body, acc)
        if lb is not None and acc.lobby is not lb:
            lobbies.lobby_enter(lb, acc, "a party invite")
            lb.broadcast()
        party_join(p, acc, "an invite")         # (its invites to P go there: a party of one never ends on the way)
        out = dict(social.social_reply(acc), party=party_json(p, acc), result="joined")
        if lb is not None:
            out["lobby"] = lb.json()
        return out
    lb = inv["lobby"]
    if acc.lobby is lb:
        invites_drop(lambda i: i is inv)
        return dict(social.social_reply(acc), lobby=lb.json(), result="joined")
    if lobbies.lobby_admits(lb, acc, "code"):
        raise core.Fail(410, "gone", INVITE_GONE)
    p = party_of(acc)
    if p is not None and acc is p.leader:
        if acc.ticket:
            raise core.Fail(409, "not_allowed", "Cancel your search first.")
        party_move_check(p)
        party_lobby_check(p, lb, "code")
        gear.riders_of(body, acc)
        invites_drop(lambda i: i is inv)
        party_lobby_join(p, lb, "a lobby invite")
    else:
        own_place_check(acc, None, None)
        if acc.party is not None and acc.party.size() >= 2:
            party_leave(acc, f"{acc.name} left the party")
        vote_withdraw(acc)
        gear.riders_of(body, acc)
        invites_drop(lambda i: i is inv)
        lobbies.lobby_enter(lb, acc, "a lobby invite")
        lb.broadcast()
    return dict(social.social_reply(acc), lobby=lb.json(), result="joined")


def invite_decline(acc, iid):
    """POST /v1/invites/{id}/decline: gone; that inviter's invites to you kept undelivered for 10 minutes (2.4: the
    inviter sees "Invited" until each would have expired, you nothing). A party of one ends with its last invite."""
    inv = invite_of(acc, iid)
    core.S.invite_cooldowns[(inv["from"], acc.id)] = time.monotonic() + INVITE_COOLDOWN_S
    invites_drop(lambda i: i is inv)
    core.log(f"social: {acc.id} declined an invite")
    return dict(social.social_reply(acc), result="declined")


def party_join_friend(acc, f, p, body):
    """Join from presence into friend F's party P (4.2, 5.2): P admits ACC (party_admits; a refusal from someone's
    choice reads "You can't join that party."), ACC's own place allows it; ACC leaves its own party first; into P's
    lobby too when it is in one."""
    why = party_admits(p, acc)
    if why is not None:
        if why == social.SOCIAL_NOT_OPEN:
            core.log(f"party {p.id}: {acc.id}'s join refused (not admitted)")
            why = PARTY_CANT_JOIN
        raise core.Fail(409, "full" if "full" in why else "not_allowed", why)
    lb = p.leader.lobby
    own_place_check(acc, lb, p)
    if acc.party is not None:
        party_leave(acc, f"{acc.name} left the party")
    vote_withdraw(acc)
    gear.riders_of(body, acc)
    if lb is not None and acc.lobby is not lb:
        lobbies.lobby_enter(lb, acc, "from Friends")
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
        raise core.Fail(409, "not_allowed", "Only the party leader can do that.")
    v = next((a for a in p.accs() if a is not acc and a.name.lower() == str(name).lower()), None)
    if v is None:
        raise core.Fail(404, "not_found", "No such member.")
    if p.state() == "racing":
        raise core.Fail(409, "not_allowed", "Not during an event.")
    party_remove(p, v, lobby_too=True)
    return party_reply(acc)


def party_promote(acc, name):
    """POST /v1/party/promote {name}: the leader's: another member leads; refused while searching or racing."""
    p = acc.party
    if p is None or acc is not p.leader:
        raise core.Fail(409, "not_allowed", "Only the party leader can do that.")
    v = next((a for a in p.accs() if a is not acc and a.name.lower() == str(name).lower()), None)
    if v is None:
        raise core.Fail(404, "not_found", "No such member.")
    if p.leader.ticket:
        raise core.Fail(409, "not_allowed", "Not during a search.")
    if p.state() == "racing":
        raise core.Fail(409, "not_allowed", "Not during an event.")
    p.leader = v
    core.log(f"party {p.id}: {v.id} leads now (promoted)")
    party_changed(p, f"{v.name} leads the party now", {v.id: "You lead the party now"})
    return party_reply(acc)


def busy_set(acc, body):
    """PUT /v1/me/busy {busy: "customizing" | ""} (4.8): the party card's "Customizing"; going busy stops the party's
    search; the flag lapses after 10 minutes."""
    b = body.get("busy", "")
    if b not in BUSY_WORDS and b != "":
        raise core.Fail(400, "bad_request", "busy: customizing or \"\".")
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
    social.social_gate(acc)
    if p == ["v1", "party"] and method == "GET":
        return party_reply(acc)
    if p == ["v1", "party", "invite"] and method == "POST":
        return party_invite(acc, social.social_name(body.get("name")))
    if p == ["v1", "party", "leave"] and method == "POST":
        party_leave(acc, f"{acc.name} left the party")
        return party_reply(acc)
    if p == ["v1", "party", "kick"] and method == "POST":
        return party_kick(acc, social.social_name(body.get("name")))
    if p == ["v1", "party", "promote"] and method == "POST":
        return party_promote(acc, social.social_name(body.get("name")))
    if n == 4 and p[1] == "lobbies" and method == "POST":
        return lobby_invite(acc, p[2], social.social_name(body.get("name")))
    if n == 4 and p[1] == "invites" and p[3] in ("accept", "decline") and method == "POST":
        return invite_accept(acc, p[2], body) if p[3] == "accept" else invite_decline(acc, p[2])
    if p == ["v1", "me", "busy"] and method == "PUT":
        return busy_set(acc, body)
    raise core.Fail(404, "not_found", f"No call {method} /{'/'.join(p)}.")


def invites_json(v, now):
    """V's invites for the snapshot (7.2): delivered, still good, newest first; the place in counts only."""
    out = []
    for inv in sorted(core.S.social_invites.values(), key=lambda i: (-i["at"], i["id"])):
        if inv["to"] != v.id or not inv["delivered"] or invite_problem(inv, now) is not None:
            continue
        frm = core.S.accounts[inv["from"]]
        row = {"id": inv["id"], "kind": inv["kind"], "from": frm.name,
               "expires_in_ms": max(0, int((inv["expires"] - now) * 1000))}
        if inv["kind"] == "party":
            row["party"] = {"riders": inv["party"].size()}
        else:
            lb = inv["lobby"]
            row["lobby"] = {"event": lb.settings.get("event", ""),
                            "format": (lb.settings.get("rules") or {}).get("format", ""),
                            "course": (lb.settings.get("track") or {}).get("title", ""),
                            "riders": len(lobbies.lobby_riders(lb))}
        out.append(row)
    return out


def party_shown(f):
    """F's party as presence shows it (3.1): a party with other members, else None."""
    return party_of(f)


def party_forget(acc):
    """A ban or a deletion (7.5, 7.6): the invites from and to ACC dropped (its party: revoke_account)."""
    invites_drop(lambda inv: acc.id in (inv["from"], inv["to"]))
    for k in [k for k in core.S.invite_cooldowns if acc.id in k]:
        del core.S.invite_cooldowns[k]
    core.S.invite_sent.pop(acc.id, None)
    core.S.party_due.pop(acc.id, None)
