"""The lobbies: a private lobby and its members, its spectators, who may join it, and which character each rider gets
(assign).
"""
import random
import secrets
import time

from . import achievement_store, core, gear, parties, ranked_rating, records, social, trackpacks, trackvote


def member_json(acc, order=0, assigned=-1, host=False, ready=False, again=False, needs="", spectator=False):
    """A rider's row. Round TO: `needs`, what they lack to race the lobby's Track Packs track ("" nothing, "pack",
    "update": pack_need). Round SV2: a lobby's `spectators` rows say `spectator: true` (never in `members`)."""
    # round R3: the level (the records' when they are on: the lobby's and the line-up's hexagons; 0 without them)
    level = ranked_rating.RM.levels.get(acc.id, 1) if records.RECORDS is not None else 0
    out = {"id": acc.id, "name": acc.name, "level": level, "progress": 0, "riders": acc.riders,
           "looks": gear.looks_forward(acc), "order": order,
           "assigned": assigned, "host": host, "ready": ready, "again": again, "needs": trackpacks.need_wire(needs),
           "look": achievement_store.look_json(acc)}     # round ACHUB: the trail, nameplate ... it shows
    if spectator:
        out["spectator"] = True
    return out


def ai_json(character=-1):
    """An AI rider's row; round HL (fork issue #9): its character, the race's pick (-1: not known)."""
    return {"id": -1, "name": "AI rider", "level": 0, "progress": 0, "riders": [-1] * 6, "looks": [[]] * 6,
            "order": 0, "assigned": character,
            "host": False, "ready": False, "again": False, "needs": "", "look": {}}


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
    first. Round SV2: riders only (a spectator, the host too, rides nothing)."""
    return [m[0] for m in sorted((m for m in lobby_riders(lb) if lb.is_ready(m)),
                                 key=lambda m: (m[0] is not lb.host, m[3], m[0].id))]


def lobby_picks(lb):
    """Fork issue #54: each member's character as the lobby shows it (its members' `assigned`), by the race's rule
    and code: the ready members, in lobby_order, take theirs by assign, as the race does at the start (everyone
    ready, in that order); a member not ready yet has the character they would take by readying now (the
    highest-ranked one on their list no ready member took: two not ready may show the same one; the first to ready
    takes it). @return {account id: character}."""
    ready = lobby_order(lb)
    picks = dict(zip((a.id for a in ready), assign(ready)))
    for a in [m[0] for m in lobby_riders(lb) if not lb.is_ready(m)]:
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
        self.id = core.S.next_lobby
        core.S.next_lobby += 1
        self.code, self.host, self.settings = code, host, settings
        # [account, joined (monotonic), ready, ready order, spectator (round SV2: outside the rider places)]
        self.members = [[host, time.monotonic(), False, 0, False]]
        self.state = "open"
        self.ready_counter = 0
        self.race = None
        self.race_ended = 0.0                   # round HL (fork issue #6): when its last race ended (the absences;
                                                # round PT: monotonic)
        self.removed = set()                    # round S1 (SOCIAL.md 4.5): the riders its host removed: kept out of
                                                # it for its life, by any path (their account ids)
        # round TV1 (TRACKVOTE.md 7): a match lobby (matchmade: no host, no settings to change): each rider's `where`
        # (results, back, again), when its first rider got back (monotonic; 0 none yet), its next vote due, its format
        # and each rider's events, its last track and race, the riders who left since its last match (their rows)
        self.matchmade, self.where, self.first_back, self.next_due = False, {}, 0.0, False
        self.fmt, self.events_of, self.last_track, self.last_race, self.left_rows = "", {}, None, 0, []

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
            core.log(f"lobby {self.code}: {a.name} leaves after the race (back from a restart by Rejoin Race)")
            self.remove(a, why="You left the lobby after its event: your game restarted.")
        if self.code in core.S.lobbies:
            self.broadcast()

    def json(self):
        if self.matchmade:
            return trackvote.mm_lobby_json(self)  # round TV1 (HUB.md 63.4)
        picks = lobby_picks(self)               # fork issue #54: the race's assignment, as it stands
        track = self.settings.get("track") or {}
        # round SV2 (SPECTATORS.md 4.2): `members` the riders exactly (an older client's roster), `spectators` beside
        # them (a 0.9.6 client's Spectators strip), and the spectator places (0: none, a match lobby)
        return {"id": self.id, "code": self.code, "state": self.state, "settings": self.settings,
                "members": [member_json(m[0], m[3], picks[m[0].id], m[0] is self.host, self.is_ready(m),
                                        needs=trackpacks.pack_need(m[0], track)) for m in lobby_riders(self)],
                "spectators": [member_json(m[0], 0, -1, m[0] is self.host, False,
                                           needs=trackpacks.pack_need(m[0], track),
                                           spectator=True) for m in lobby_spectators(self)],
                "spectator_places": spectator_cap(self)}

    def broadcast(self):
        for a, *_ in self.members:
            core.S.push(a, "lobby.updated", {"lobby": self.json()})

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
        r = self.race
        if r is not None and acc in getattr(r, "spectators", ()) and r.state != "done":
            r.spectators.remove(acc)            # round SV2: a spectator who leaves the lobby watches no more
            if acc.race is r:
                acc.race = None
            core.log(f"race {r.id}: {acc.name} stops spectating (left the lobby)")
        if self.matchmade and self.state == "open":     # round TV1: listed "left" until its next vote
            self.left_rows.append(trackvote.mm_left_row(self, acc))
            self.where.pop(acc.id, None)
        if acc.stale_lobby is self:
            acc.stale_lobby = None
        if why_event:
            core.S.push(acc, why_event, {"reason": why})
        elif why:
            core.S.push(acc, "lobby.left", {"reason": why})
        p = getattr(acc, "party", None)
        if p is not None and not party_move and not (acc is p.leader and p.size() == 1):
            parties.party_leave(acc, f"{acc.name} left the party")
        if not self.members:
            core.S.lobbies.pop(self.code, None)
            core.log(f"lobby {self.code}: closed (empty)")
            return
        if acc is self.host:                    # the longest-present member hosts
            self.host = min(self.members, key=lambda x: x[1])[0]
            if not self.matchmade:
                core.log(f"lobby {self.code}: {self.host.name} hosts now")  # round HL (fork issue #6)
        self.broadcast()
        if self.matchmade:
            trackvote.mm_lobby_check(self)      # round TV1: the next vote, or too few riders


def new_code():
    if core.ARGS.code and core.ARGS.code not in core.S.lobbies:
        return core.ARGS.code
    while True:
        c = "".join(secrets.choice(core.CODE_CHARS) for _ in range(6))
        if c not in core.S.lobbies:
            return c


def lobby_cap(lb):
    """LB's rider places: a Showoff's 2, else --lobby-max (6). Round SV2: spectators sit outside them."""
    return 2 if (lb.settings.get("rules") or {}).get("format") == "showoff" else core.ARGS.lobby_max


# ---- lobby spectators (docs/online/SPECTATORS.md 4.1, 4.2, 8) ----
# A private lobby's member rides or spectates (its row's fifth field). Spectators sit outside the rider places (6, a
# Showoff's 2), 4 at most (--lobby-spectators); a match lobby has none. Only a client whose X-SSX3-Features names
# "spectate" can be one: an older client never is, and its roster (`members`) stays exactly the riders.

SPECTATE_FEATURE = "spectate"
SPECTATORS_MAX = 4                      # the user's decision 1: 4 beyond the rider places (a lobby of 10 at most)


def has_spectate(acc):
    """ACC's client can be a spectator (its newest call's X-SSX3-Features names "spectate")."""
    return SPECTATE_FEATURE in getattr(acc, "features", ())


def is_spectator(m):
    """Lobby member row M spectates (its fifth field)."""
    return len(m) > 4 and bool(m[4])


def lobby_riders(lb):
    return [m for m in lb.members if not is_spectator(m)]


def lobby_spectators(lb):
    return [m for m in lb.members if is_spectator(m)]


def spectator_cap(lb):
    """LB's spectator places: --lobby-spectators (4); a match lobby none (decision 4: private lobbies only)."""
    return 0 if lb.matchmade else max(0, int(getattr(core.ARGS, "lobby_spectators", SPECTATORS_MAX)))


def lobby_place(lb, acc):
    """Where ACC would come into LB: "rider" (the lobby open, a rider place free), "spectator" (the rider places full
    or its event under way: decisions 6 and 7; a spectator place free and ACC's client spectates), else None."""
    if lb.state == "open" and len(lobby_riders(lb)) < lobby_cap(lb):
        return "rider"
    if len(lobby_spectators(lb)) < spectator_cap(lb) and has_spectate(acc):
        return "spectator"
    return None


def lobby_full_words(lb, acc, theirs=False):
    """Why ACC can't come into LB (lobby_place None), in words: the event under way (a client that can't spectate),
    a Showoff's two, or full. THEIRS: a friend's lobby (presence), else "That lobby"."""
    if lb.state != "open" and not has_spectate(acc):
        return "Their event is under way." if theirs else "That lobby's event is under way. Try again after it."
    if theirs:
        return "Their lobby is full."
    if lb.state == "open" and lobby_cap(lb) == 2 and len(lobby_riders(lb)) >= 2 and not has_spectate(acc):
        return "That lobby plays Showoff, a 1v1: it has its two riders."
    return "That lobby is full."


def party_places(p, lb):
    """Decision 7: the party P's places in LB: free rider places first (members whose client can't spectate take them
    first, then party order: the leader first), the rest spectate (a client that spectates, a free spectator place).
    @return [(account, spectator)] in party order, or None (no room for the whole party)"""
    riders = lobby_cap(lb) - len(lobby_riders(lb)) if lb.state == "open" else 0
    spect = spectator_cap(lb) - len(lobby_spectators(lb))
    accs = p.accs()
    ride = set()
    for a in sorted(accs, key=lambda x: has_spectate(x)):     # (stable: party order within each group)
        if len(ride) < riders:
            ride.add(a.id)
    out = []
    for a in accs:
        if a.id in ride:
            out.append((a, False))
        elif spect > 0 and has_spectate(a):
            out.append((a, True))
            spect -= 1
        else:
            return None
    return out


def lobby_spectate(lb, acc, body):
    """POST /v1/lobbies/{id}/spectate {on} (yourself) or {member, on} (the host, anyone: decision 3). Only while the
    lobby is open; the switch loses the ready; spectating needs a spectator place and a client that spectates (an
    older client can't be made one), riding a free rider place. The host may spectate: it still starts and ends."""
    on = body.get("on")
    if not isinstance(on, bool):
        raise core.Fail(400, "bad_request", "on: true or false.")
    who = body.get("member")
    target = acc
    if who is not None and who != acc.id:
        if acc is not lb.host:
            raise core.Fail(409, "not_allowed", "Only the host can do that.")
        target = next((a for a, *_ in lb.members if a.id == who), None)
        if target is None:
            raise core.Fail(409, "not_allowed", "No such member.")
    if lb.state != "open":
        raise core.Fail(409, "not_allowed", "The event is under way.")
    m = lb.find(target)
    if is_spectator(m) == on:
        return {"lobby": lb.json()}
    if on and not has_spectate(target):
        raise core.Fail(409, "not_allowed", "Update the game to spectate." if target is acc
                        else f"{target.name} needs the newest game to spectate.")
    if on and len(lobby_spectators(lb)) >= spectator_cap(lb):
        raise core.Fail(409, "full", f"The spectator places are full ({spectator_cap(lb)}).")
    if not on and len(lobby_riders(lb)) >= lobby_cap(lb):
        raise core.Fail(409, "full", "Showoff is a 1v1: it has its two riders." if lobby_cap(lb) == 2
                        else "The rider places are full.")
    while len(m) < 5:
        m.append(False)
    m[2], m[3], m[4] = False, 0, on
    core.log(f"lobby {lb.code}: {target.name} {'spectates' if on else 'rides'}"
             + (f" (the host, {acc.name})" if target is not acc else "")
             + f" ({len(lobby_riders(lb))} riding, {len(lobby_spectators(lb))} spectating)")
    lb.broadcast()
    return {"lobby": lb.json()}


def lobby_friends_open(lb):
    """The lobby's visibility (the client's 0 invite only, 1 friends; SOCIAL.md 4.5): open to its host's friends."""
    return lb.settings.get("visibility", 1) in (1, "1", "friends")


def lobby_refusal(lb, acc, via):
    """A reason from someone's choice that LB won't admit ACC (VIA "code" or "friends"), else None: the host removed
    it; a block either way with anyone in it; reached from Friends while the lobby is Code only or its host isn't
    ACC's friend. Each reads the same to the rider (SOCIAL_NOT_OPEN / SOCIAL_CANT_JOIN)."""
    if acc.id in lb.removed:
        return "removed"
    if lb.matchmade:                            # round TV1: a match lobby fills from matchmaking only
        return "matchmade"
    if any(social.blocked_either(m[0].id, acc.id) for m in lb.members):
        return "block"
    if via == "friends" and (not lobby_friends_open(lb) or not social.is_friend(lb.host.id, acc.id)):
        return "code only"
    return None


def lobby_why(lb, viewer):
    """Why VIEWER can't join LB from its Friends list (3.1, in order), or None: it can. Round SV2: a spectator's
    place counts (the rider places full, or its event under way: decisions 6, 7)."""
    if lobby_place(lb, viewer) is None:
        return lobby_full_words(lb, viewer, theirs=True)
    if lobby_refusal(lb, viewer, "friends"):
        return social.SOCIAL_NOT_OPEN
    return None


def lobby_admits(lb, a, via, leader=None):
    """A reason from someone's choice that LB won't take A (VIA code / invite / friends / party), else None (4.5;
    S1's lobby_refusal): the host removed it, a block either way with anyone in it; from Friends, Code only or a host
    who isn't A's friend; into a party's lobby (VIA party, LEADER the party's leader): its host is the leader, or it is
    open to friends and its host is A's friend (4.2, the review's S2)."""
    if via != "party":
        return lobby_refusal(lb, a, "friends" if via == "friends" else "code")
    why = lobby_refusal(lb, a, "code")
    if why is None and lb.host is not leader and (not lobby_friends_open(lb) or not social.is_friend(lb.host.id, a.id)):
        why = "code only"
    return why


def lobby_enter(lb, acc, via, spectator=None):
    """ACC into LB (the checks done): its member row (the caller sends lobby.updated). Round SV2: SPECTATOR (None:
    lobby_place's choice) a spectator's row; into a running event's lobby it watches that event (Race.watch_late)."""
    if spectator is None:
        spectator = lobby_place(lb, acc) == "spectator"
    lb.members.append([acc, time.monotonic(), False, 0, bool(spectator)])
    acc.lobby = lb
    acc.stale_lobby = None
    core.log(f"lobby {lb.code}: {acc.name} joined ({len(lb.members)}{', ' + via if via else ''}"
             f"{', spectating' if spectator else ''})")
    if spectator and lb.race is not None:
        lb.race.watch_late(acc)
