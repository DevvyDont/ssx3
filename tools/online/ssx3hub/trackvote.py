"""Matchmaking's track vote before a match and the match lobby after it (docs/online/TRACKVOTE.md)."""
import random
import re
import secrets
import time

from . import core, courses, lobbies, matchmaking, parties, races, ranked_queue, records, trackpacks


# ---- round TV1 (docs/online/TRACKVOTE.md v2; HUB.md section 63): the track vote and the match lobby ------------------
# Matchmaking's formats (Race, Jam, Showoff) are one queue each: a Jam or Showoff search carries the trick events its
# picks tick (the client's picks stay one per event and format: {"mode": 2, "format": "jam"} is Jam with Big Air), and
# entries group when their events overlap (the group's events narrow to what they share). A match whose humans all
# run a build with the vote's screens (X-SSX3-Features: trackvote) votes on 2 tracks and Random (a Pending: its race
# id and a race server slot reserved at once), open to joiners while a human slot is free; the winner's race starts
# after the reveal, and its riders land in a match lobby (a Lobby with `matchmade`) to go again or leave. A match with
# an older client starts at once on a random track of the pool (never a Marathon) and keeps Race Again.
TRACKVOTE_FEATURE = "trackvote"     # X-SSX3-Features' token: the client shows the vote and the match lobby
REVEAL_S = 2.0                      # the winning card's reveal: race.ready no sooner (the race server starts meanwhile)
MM_FORMATS = {"": "Race", "jam": "Jam", "showoff": "Showoff"}
MM_TRICK = ("slopestyle", "bigair", "superpipe")    # Matchmaking's Trick events ticks
VOTE_RNG = random.Random()          # the ballots', Random's and the ties' draws (the self-test seeds it)


def features_of(text):
    """X-SSX3-Features' value: its tokens (comma or space separated), lower case; at most 16, each at most 32."""
    toks = [t for t in re.split(r"[,\s]+", (text or "").lower()) if t]
    return frozenset(t for t in toks[:16] if len(t) <= 32)


def has_trackvote(acc):
    """ACC's client shows the vote and the match lobby (its newest call's X-SSX3-Features names "trackvote"); with the
    hub's --test-trackvote every client counts (loopback tests with today's game)."""
    return bool(getattr(core.ARGS, "test_trackvote", False)) or TRACKVOTE_FEATURE in getattr(acc, "features", ())


def mm_formats(acc):
    """The Quick Match formats ACC searches ("" Race, "jam", "showoff"), in its picks' order (ranked: none)."""
    out = []
    for k in matchmaking.qkeys(acc):
        if not k[2] and k[1] not in out:
            out.append(k[1])
    return out


def mm_events(acc, fmt):
    """The events ACC's search takes in format FMT: a Race's {"race"}; a Jam's or Showoff's ticked trick events."""
    return {k[0] for k in matchmaking.qkeys(acc) if not k[2] and k[1] == fmt}


def mm_keys(fmt, events):
    """The queue keys of a search in FMT on EVENTS (a match lobby's rider back in the queue: TRACKVOTE.md 6, 7)."""
    return [("race", "", "")] if not fmt else [(e, fmt, "") for e in courses.QUEUE_EVENTS if e in events]


def mm_unit_events(unit, fmt):
    """The events every account of UNIT (a queue entry: a solo searcher, or a party) takes in FMT."""
    ev = None
    for a, _ in unit:
        ev = mm_events(a, fmt) if ev is None else ev & mm_events(a, fmt)
    return ev or set()


def mm_groups(units, fmt, need):
    """TRACKVOTE.md 3.1, 9: qm_groups' first fit (the oldest entry anchors, never split) with the events' overlap: a
    later entry joins when it fits the seats left and shares an event with the group so far, whose events narrow to
    what they share. @return [(group, events), ...] (the first: the next match's)"""
    groups, rest = [], list(units)
    while rest:
        g, seats, ev = [rest[0]], need - len(rest[0]), mm_unit_events(rest[0], fmt)
        for u in rest[1:]:
            both = ev & mm_unit_events(u, fmt)
            if len(u) <= seats and both:
                g.append(u)
                seats -= len(u)
                ev = both
        rest = [u for u in rest if not any(u is x for x in g)]
        groups.append((g, ev))
    return groups


def track_key(t):
    """A track's key (the repeat rule, the hub log): "pack:P:ENGINE", or "TYPE:LOCATION" (the track table's row)."""
    if int(t.get("pack", -1)) >= 0:
        return f"pack:{t.get('pack')}:{t.get('engine', '')}"
    return f"{t.get('type') or 'race'}:{t.get('location', 0)}"


def mm_marathon(t):
    """T is a Marathon run (Peak 1, Peak 2, All Peak): voted for, never drawn by Random."""
    return t.get("type") == "marathon"


def mm_pick_event(t, fmt):
    """The Matchmaking tick track T of format FMT needs: "race" for a Race; a trick track's event, with the
    backcountry's and the Marathons' points runs and Track Packs' Slopestyle under "slopestyle" (TRACKVOTE.md 3.1)."""
    if not fmt:
        return "race"
    ev = courses.track_event(t)
    return ev if ev in ("bigair", "superpipe") else "slopestyle"


def mm_pool(fmt, events, humans, marathons=True):
    """TRACKVOTE.md 3.1: every track HUMANS can all ride in format FMT ("" Race, "jam", "showoff") on EVENTS: SSX 3's
    (each track table row whose modes run FMT: the races and the backcountry's Race; the trick courses, and the
    backcountry's trick event under Slopestyle), the Marathons (Race and Jam; MARATHONS false: none) and the Track
    Packs courses every human has in the same conversion and whose client runs that event (pack_need), each under its
    kind's event (PACK_KINDS). Each a track as the lobby's browser names it (its type and the client's PcPackMode),
    with the format."""
    mode, out = fmt or "race", []
    for c in courses.COURSES:
        if mode not in c.modes or (c.type == "marathon" and (fmt == "showoff" or not marathons)):
            continue
        t = {"pack": -1, "location": c.location, "engine": "", "title": c.title or records.COURSE_TITLES[c.location],
             "mode": courses.pack_mode(courses.course_event(c, mode)), "type": c.type, "format": fmt}
        if mm_pick_event(t, fmt) in events:
            out.append(t)
    for row in trackpacks.PACKS["tracks"]:
        if mode not in row["modes"]:
            continue
        t = {"pack": row["pack"], "engine": row["engine"], "title": row["title"], "location": 22,
             "mode": courses.pack_mode(courses.TYPE_EVENTS[courses.pack_type(row["engine"])][mode]), "type": "pack",
             "format": fmt}
        if mm_pick_event(t, fmt) in events and all(not trackpacks.pack_need(a, t) for a in humans):
            out.append(t)
    return out


def mm_recent(humans, lobby=None):
    """The repeat rule's tracks (TRACKVOTE.md 3.2): each human's last 2 matchmaking tracks, the match lobby's last."""
    out = set()
    for a in humans:
        out.update(a.mm_tracks[-2:])
    if lobby is not None and lobby.last_track:
        out.add(track_key(lobby.last_track))
    return out


def mm_random_pool(pool, cards, recent):
    """Random's tracks (TRACKVOTE.md 3.3): never a Marathon, none on the ballot (CARDS); the repeat rule's (RECENT)
    left out while another is left."""
    on = {track_key(t) for t in cards}
    left = [t for t in pool if not mm_marathon(t) and track_key(t) not in on]
    return [t for t in left if track_key(t) not in recent] or left


def mm_ballot(fmt, events, humans, lobby=None):
    """TRACKVOTE.md 3.2-3.3: 2 tracks of the pool (the repeat rule while 2 or more are left; at most one Marathon, on
    --marathon-share of the ballots whose pool has one), then Random when a track is left for it.
    @return [{"option": 0, "track", "marathon"}, {"option": 1, ...}, {"option": 2, "random": True}]"""
    pool = mm_pool(fmt, events, humans)
    recent = mm_recent(humans, lobby)
    fresh = [t for t in pool if track_key(t) not in recent]
    cands = fresh if len(fresh) >= 2 else pool
    mara = [t for t in cands if mm_marathon(t)]
    with_m = bool(mara) and VOTE_RNG.random() < core.ARGS.marathon_share
    short = [t for t in cands if not mm_marathon(t)]
    if len(short) < (1 if with_m else 2):
        short = [t for t in pool if not mm_marathon(t)]
    cards = VOTE_RNG.sample(short, min(1 if with_m else 2, len(short))) + ([VOTE_RNG.choice(mara)] if with_m else [])
    VOTE_RNG.shuffle(cards)
    opts = [{"option": i, "track": t, "marathon": mm_marathon(t)} for i, t in enumerate(cards)]
    if mm_random_pool(pool, cards, recent):
        opts.append({"option": len(opts), "random": True})
    return opts


def mm_rules(track, fmt):
    """A matchmade match's rules: the event's defaults (Quick Match's: rules_default); a Race fills with AI riders on
    every race track (the backcountry's Race too: TRACKVOTE.md 6; a lobby's default there stays off), a Marathon run
    is humans only by its event."""
    ev = courses.track_event(track)
    r = courses.rules_default(ev, fmt or "jam", track)
    if ev == "race":
        r["ai"] = 1
    return r


class Pending:
    """A matchmade match while it votes (TRACKVOTE.md 4-6): the race id it reserved (its race keeps it), its format
    and events (what every human ticked), its humans in line-up order (each one's events, search start and ticket:
    back to the queue at its place), the ballot, the votes (account id -> option), the end (monotonic); LOBBY its
    match lobby (None: from the queue). From its start it holds a race server slot (at_cap)."""

    def __init__(self, humans, fmt, events, joined, lobby=None):
        self.id = core.S.next_race
        core.S.next_race += 1
        self.fmt, self.events, self.lobby = fmt, set(events), lobby
        self.humans = list(humans)
        self.joined = dict(joined)              # account id -> (search start (monotonic), ticket or None)
        self.events_of = {a.id: mm_events(a, fmt) or set(events) for a in humans}
        self.options = mm_ballot(fmt, self.events, self.humans, lobby)
        self.votes = {}
        self.opened = time.monotonic()
        self.ends = self.opened + core.ARGS.track_vote
        self.state = "voting"                   # voting, decided, closed
        self.winner, self.track, self.drawn = -1, None, ""
        self.starts_at, self.countdown_s = None, 0.0    # round TV2p: decided: race.ready's deadline, the countdown

    def need(self):
        return 2 if self.fmt == "showoff" else 6

    def fewest(self):
        """Quick Match's fewest humans for the format (LINEUPS: a Race 1, a Jam or Showoff 2)."""
        return races.LINEUPS.get(self.fmt, races.LINEUPS[""])[3]

    def open_slots(self):
        return max(0, self.need() - len(self.humans)) if self.state == "voting" else 0

    def cards(self):
        return [o["track"] for o in self.options if "track" in o]

    def option_json(self, o):
        voters = [a.id for a in self.humans if self.votes.get(a.id) == o["option"]]
        t = o.get("track")
        return {"option": o["option"], "random": bool(o.get("random")), "marathon": bool(o.get("marathon")),
                "track": t, "event": courses.track_event(t) if t else "", "count": len(voters), "voters": voters}

    def vote_json(self, acc):
        """match.found's `vote` (HUB.md 63.3)."""
        out = {"id": self.id, "state": self.state, "format": self.fmt or "race",
               "events": [e for e in courses.QUEUE_EVENTS if e in self.events],
               "options": [self.option_json(o) for o in self.options],
               "ends_in_ms": max(0, int((self.ends - time.monotonic()) * 1000)) if self.state == "voting" else 0,
               "seconds": core.ARGS.track_vote,
               "votes": [{"id": a.id, "option": self.votes[a.id]} for a in self.humans if a.id in self.votes],
               "mine": self.votes.get(acc.id, -1) if acc is not None else -1,
               "open_slots": self.open_slots(), "full": len(self.humans) >= self.need()}
        if self.state == "decided":
            out.update(winner=self.winner, track=self.track, drawn=self.drawn)
        return out

    def match_json(self, acc):
        """match.found's `match` while it votes: the humans so far (their characters as the race will assign them,
        their rank chips), no track until decided, Loading after the vote's time left and the reveal."""
        riders = [lobbies.member_json(a, i + 1, c) for i,
                  (a, c) in enumerate(zip(self.humans, lobbies.assign(self.humans)))]
        if records.RECORDS is not None and len(self.humans) >= 2:
            lad = "race" if not self.fmt else "freestyle"
            for row, a in zip(riders, self.humans):
                r = ranked_queue.ranked_rank_short(a, lad) or {}
                pl = r.get("placement") or {}
                row["rank"] = r.get("label") or (f"Placement {pl['played']}/{pl['of']}" if pl else "")
        now = time.monotonic()
        if self.starts_at is not None:          # round TV2p: decided: the time left to race.ready's deadline
            starts = max(0.0, self.starts_at - now)
        else:                                   # voting: its time left, then the reveal or the server's start
            starts = max(0.0, self.ends - now) + max(REVEAL_S, races.server_up_estimate())
        region = core.ARGS.region if core.ARGS.alpha else "Local (stub)"
        return {"id": self.id, "from_lobby": self.lobby is not None, "matchmade": True, "format": self.fmt or "race",
                "track": self.track, "server": region, "ping_ms": 1, "starts_in_ms": int(round(starts * 1000)),
                "riders": riders, "vote": self.vote_json(acc)}

    def push(self, kind, extra=None, skip=()):
        for a in self.humans:
            if a not in skip:
                core.S.push(a, kind, dict(extra or {}, match=self.match_json(a)))


def mm_found_pick(fmt, events, track=None):
    """queue.status found's `pick` for a match in FMT (round MM's shape): the decided track's tick, else the first of
    EVENTS."""
    ev = mm_pick_event(track, fmt) if track is not None else next((e for e in courses.QUEUE_EVENTS if e in events),
                                                                  "race")
    return matchmaking.pick_json((ev, fmt, ""))


def mm_start(rows, fmt, events, drawn=()):
    """queue_step's group ROWS ([(account, joined)], out of the queue, tickets kept) in format FMT on EVENTS: a vote
    when every human's client has the vote's screens (TRACKVOTE.md 4), else today's start on a random track of the
    pool, never a Marathon (section 8: a mixed match keeps Race Again). --track (tests): its course and no vote.
    DRAWN (round MF): the formats FMT was drawn among (the hub log names them)."""
    among = f"; drawn of {', '.join(MM_FORMATS[f] for f in drawn)}" if len(drawn) > 1 else ""
    group = [a for a, _ in rows]
    if core.ARGS.track is None and all(has_trackvote(a) for a in group):
        p = Pending(group, fmt, events, {a.id: (j, a.ticket) for a, j in rows})
        for a in group:
            a.ticket, a.pending = None, p
            core.S.push(a, "queue.status",
                        {"queue": dict(matchmaking.queue_json(a), state="found", pick=mm_found_pick(fmt, events))})
        core.S.pending[p.id] = p
        core.log(
            f"match {p.id}: {MM_FORMATS[fmt]} ({', '.join(e for e in courses.QUEUE_EVENTS if e in events)}{among}): "
            f"{', '.join(a.name for a in group)}; the vote: {mm_options_text(p)}; {core.ARGS.track_vote:.0f} s"
            + (f", {p.open_slots()} open" if p.open_slots() else ""))
        p.push("match.found")
        pending_timer(p)
        return
    pool = [] if core.ARGS.track is not None else mm_pool(fmt, events, group, marathons=False)
    ev = next((e for e in courses.QUEUE_EVENTS if e in events), "race")
    track = VOTE_RNG.choice(pool) if pool else matchmaking.queue_track((ev, fmt, ""))
    for a in group:
        a.ticket = None
        core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="found",
                                                      pick=mm_found_pick(fmt, events, track if pool else None))})
    ai = 6 - len(group) if courses.track_event(track) == "race" else 0
    core.log(f"quick match ({MM_FORMATS[fmt]}{among}; {track['title']}{'' if pool else ', its first course'}"
             f"{'; no vote: an older client' if pool else ''}): {', '.join(a.name for a in group)} + {ai} AI")
    races.start_race(group, track, None, mm_rules(track, fmt) if pool else courses.rules_default(ev, fmt or "jam"))


def mm_options_text(p):
    return " | ".join("Random" if o.get("random") else o["track"]["title"] + (" (Marathon)" if o.get("marathon")
                                                                              else "") for o in p.options)


def pending_timer(p):
    """The vote's end in its time left (round SF's daemon_timer: it never holds the exit; timers_stop cancels it
    between --self-test's suites; the self-test replaces it: its fake clock ends votes through queue_step)."""
    core.daemon_timer(max(0.05, p.ends - time.monotonic()), lambda: pending_due(p))


def pending_due(p):
    with core.LOCK:
        if p.state != "voting":
            return
        if time.monotonic() < p.ends - 0.05:
            pending_timer(p)
        else:
            pending_decide(p)


def pending_step():
    """queue_step's part (under LOCK): a vote past its end is decided (pending_timer's back-up)."""
    now = time.monotonic()
    for p in list(core.S.pending.values()):
        if p.state == "voting" and now >= p.ends:
            pending_decide(p)


def pending_fill():
    """TRACKVOTE.md 5: before any new match forms, searchers join an open vote (a free human slot) in their format:
    in queue order, an entry whose clients all have the vote's screens, that fits whole (a party), shares the match's
    events and can ride both tracks on its ballot (their ticks, their Track Packs). Its slot takes an AI rider's
    place. Under LOCK."""
    for p in list(core.S.pending.values()):
        if p.state != "voting" or not p.open_slots():
            continue
        need = {mm_pick_event(t, p.fmt) for t in p.cards()}
        for u in matchmaking.qm_units([(a, j) for a, j in core.S.queue if p.fmt in mm_formats(a)]):
            accs = [a for a, _ in u]
            ev = mm_unit_events(u, p.fmt)
            if len(accs) > p.open_slots() or not all(has_trackvote(a) for a in accs) or not ev & p.events \
                    or not need <= ev or any(trackpacks.pack_need(a, t) for a in accs for t in p.cards()):
                continue
            core.S.queue = [e for e in core.S.queue if e[0] not in accs]
            p.events &= ev
            for a, j in u:
                p.joined[a.id] = (j, a.ticket)
                p.events_of[a.id] = mm_events(a, p.fmt)
                p.humans.append(a)
                a.ticket, a.pending = None, p
                core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="found",
                                                              pick=mm_found_pick(p.fmt, p.events))})
            core.log(f"match {p.id}: {', '.join(a.name for a in accs)} joined the vote ({len(p.humans)} of {p.need()}, "
                     f"{max(0.0, p.ends - time.monotonic()):.0f} s left)")
            for a in accs:
                core.S.push(a, "match.found", {"match": p.match_json(a)})
            p.push("match.vote", skip=accs)
            if not p.open_slots():
                break


def pending_vote(acc, pid, body):
    """POST /v1/matches/{id}/vote {option}: ACC's vote (changed any time until the end; a party votes as
    individuals). The vote ends at once when the match is full and every human has voted. @return the reply"""
    p = core.S.pending.get(pid)
    if p is None or acc not in p.humans or p.state != "voting":
        raise core.Fail(409, "not_allowed", "The vote is closed.")
    opt = body.get("option")
    if not isinstance(opt, int) or isinstance(opt, bool) or not any(o["option"] == opt for o in p.options):
        raise core.Fail(400, "bad_request", "option: one of the ballot's.")
    p.votes[acc.id] = opt
    if len(p.humans) >= p.need() and all(a.id in p.votes for a in p.humans):
        pending_decide(p, early=True)
    else:
        p.push("match.vote")
    return {"match": p.match_json(acc)}


def pending_leave(acc):
    """TRACKVOTE.md 6: ACC leaves the vote it is in (Back on the vote screen: POST /v1/matches/{id}/leave, or DELETE
    /v1/queue), its party whole; no cooldown (no race started: a cancelled search). A match lobby's rider leaves the
    lobby too. Below the format's fewest humans (a Jam or Showoff under 2) the match closes: the others back to the
    queue at their place. @return whether ACC was in a vote"""
    p = acc.pending
    if p is None or p.state != "voting":
        return False
    pt = parties.party_of(acc)
    out = [a for a in p.humans if a is acc or (pt is not None and parties.party_of(a) is pt)]
    for a in out:
        p.humans.remove(a)
        p.votes.pop(a.id, None)
        p.joined.pop(a.id, None)
        a.pending = None
        if a is not acc:
            core.S.push(a, "match.cancelled", {"match_id": p.id, "reason": f"{acc.name} left the match."})
            core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="idle")})
        if p.lobby is not None and a.lobby is p.lobby:
            p.lobby.remove(a, party_move=True)
    core.log(f"match {p.id}: {', '.join(a.name for a in out)} left the vote ({len(p.humans)} left)")
    if len(p.humans) < p.fewest():
        pending_close(p, "Too few riders left: searching again.")
    else:
        p.push("match.vote")
    return True


def pending_close(p, reason):
    """A vote ends without a race (TRACKVOTE.md 6): its slot freed, its humans back in the queue at their place (each
    search's start and ticket kept; a match lobby's riders from the vote's start, in its format and their events),
    told by match.cancelled (REASON) and queue.status; its match lobby closes."""
    p.state = "closed"
    core.S.pending.pop(p.id, None)
    core.log(f"match {p.id}: closed ({reason})" + (f"; back to searching: {', '.join(a.name for a in p.humans)}"
                                                    if p.humans else ""))
    if p.lobby is not None:
        mm_lobby_close(p.lobby, "")
    tickets = {}
    for a in p.humans:
        a.pending = None
        j, t = p.joined.get(a.id, (time.monotonic(), None))
        pt = parties.party_of(a)
        if t is None:
            t = tickets.get(pt.id) if pt is not None and pt.id in tickets else None
        if t is None:
            t = core.S.next_ticket
            core.S.next_ticket += 1
        if pt is not None:
            tickets.setdefault(pt.id, t)
        a.queue_keys = mm_keys(p.fmt, p.events_of.get(a.id) or p.events) if p.lobby is not None else a.queue_keys
        a.ticket = t
        core.S.queue.append((a, j))
        core.S.push(a, "match.cancelled", {"match_id": p.id, "reason": reason})
    core.S.queue.sort(key=lambda e: e[1])
    for a in p.humans:
        core.S.push(a, "queue.status", {"queue": matchmaking.queue_json(a)})


def pending_decide(p, early=False):
    """The vote's end (TRACKVOTE.md 4): the most votes win, a tie a fair draw among the tied cards, no votes a draw
    among all; a Random win draws its track (never a Marathon, none on the ballot). match.decided to every human;
    the race server starts now and race.ready comes after the reveal (REVEAL_S). The hub log names the options, the
    votes and the winner."""
    p.state = "decided"
    core.S.pending.pop(p.id, None)
    if len(p.humans) < p.fewest():
        p.state = "voting"
        return pending_close(p, "Too few riders left: searching again.")
    tally = {o["option"]: 0 for o in p.options}
    for v in p.votes.values():
        tally[v] = tally.get(v, 0) + 1
    best = max(tally.values())
    tied = [o for o in p.options if tally[o["option"]] == best]
    win = VOTE_RNG.choice(tied)
    if win.get("random"):
        pool = mm_random_pool(mm_pool(p.fmt, p.events, p.humans, marathons=False), p.cards(),
                              mm_recent(p.humans, p.lobby))
        track = VOTE_RNG.choice(pool or p.cards())
    else:
        track = win["track"]
    p.winner, p.track = win["option"], track
    p.drawn = "none" if best == 0 else "tie" if len(tied) > 1 else ""
    core.log(f"match {p.id}: the vote {'ended early' if early else 'ended'}: "
             + ", ".join(f"{'Random' if o.get('random') else o['track']['title']} {tally[o['option']]}"
                         for o in p.options)
             + f"; the winner: {'Random' if win.get('random') else track['title']}"
             + (f" ({'no votes' if best == 0 else 'a tie'}: drawn)" if p.drawn else "")
             + (f", drawn: {track['title']}" if win.get("random") else "") + f" [{track_key(track)}]")
    for a in p.humans:
        a.pending = None
        a.mm_tracks = (a.mm_tracks + [track_key(track)])[-2:]
    lb = p.lobby
    if lb is not None:                          # the match lobby takes its joiners
        for a in p.humans:
            if a.lobby is not lb:
                mm_lobby_add(lb, a)
    # round TV2p: Loading's countdown from here: the reveal, or the race server's estimated start when longer
    p.countdown_s = max(REVEAL_S, races.server_up_estimate())
    p.starts_at = time.monotonic() + p.countdown_s
    p.push("match.decided", {"match_id": p.id, "option": p.winner, "track": track, "random": bool(win.get("random"))})
    try:
        r = races.start_race(list(p.humans), track, lb, mm_rules(track, p.fmt), vote=p)
        r.mm_fmt, r.mm_events_of = p.fmt, dict(p.events_of)
    except core.Fail as f:                      # (the slot was reserved: maintenance, or a refused descriptor)
        core.log(f"match {p.id}: not started: {f.message}")
        for a in p.humans:
            a.race = None
            core.S.push(a, "match.cancelled", {"match_id": p.id, "reason": f.message})
            core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="idle")})
        if lb is not None:
            mm_lobby_close(lb, "")


# ---- the match lobby (TRACKVOTE.md 7) ----

def mm_code():
    """A match lobby's code (never --code's: a test's private lobby keeps it; nobody joins a match lobby by code)."""
    while True:
        c = "".join(secrets.choice(core.CODE_CHARS) for _ in range(6))
        if c not in core.S.lobbies and c != core.ARGS.code:
            return c


def mm_lobby_add(lb, a):
    """A in match lobby LB (a joiner of its vote, or a rider of its first match: `where` set by mm_after_race)."""
    lb.members.append([a, time.monotonic(), False, 0, False])
    lb.where[a.id] = "again"
    a.lobby = lb


def mm_left_row(lb, a):
    row = lobbies.member_json(a, 0)
    row.update(where="left")
    return row


def mm_after_race(race, outcome):
    """TRACKVOTE.md 7: a voted match's riders go on to its match lobby (made at its first match's end, the same one
    after each next match): every rider still in the race at its end (not out by a leave), each `where` "results"
    until its client says its lobby screen opened (POST /v1/lobbies/{id}/back); the riders who left are listed
    "left". The next vote: mm_lobby_step."""
    now = time.monotonic()
    # (--test-trackvote: hub_bots.py's HTTP-only riders, AUTO at every race's end, stay while their stream is open)
    left = {i for i in getattr(race, "left_ids", set())
            if not core.ARGS.test_trackvote or getattr(core.S.accounts.get(i), "events", None) is None}
    stay = [a for a in race.humans if a.race is race and a.id not in left and a.pending is None and not a.ticket
            and (a.lobby is None or a.lobby is race.lobby)]
    gone = [a for a in race.humans if a not in stay]
    lb = race.lobby if race.lobby is not None and race.lobby.code in core.S.lobbies else None
    settings = {"track": race.track, "rules": race.rules, "event": race.event, "empty_slots": 0, "visibility": 0}
    if lb is None:
        if not stay:
            return
        lb = lobbies.Lobby(stay[0], settings, mm_code())
        lb.members, lb.matchmade = [], True
        core.S.lobbies[lb.code] = lb
        core.log(f"lobby {lb.code}: the match lobby of race {race.id} ({MM_FORMATS[getattr(race, 'mm_fmt', '')]}): "
                 f"{', '.join(a.name for a in stay)}")
    lb.state, lb.race, lb.race_ended, lb.settings = "closing", None, now, settings
    for a in [m[0] for m in lb.members if m[0] not in stay]:
        lb.remove(a, why="You left the match.")
    if not lb.members and not stay:
        core.S.lobbies.pop(lb.code, None)
        return
    for a in stay:
        if a.lobby is not lb:
            mm_lobby_add(lb, a)
    if lb.host not in stay:
        lb.host = stay[0]
    lb.state, lb.first_back, lb.next_due = "open", 0.0, False
    lb.where = {a.id: "results" for a in stay}
    lb.left_rows = [mm_left_row(lb, a) for a in gone]
    lb.fmt = getattr(race, "mm_fmt", "")
    lb.events_of = {a.id: set(getattr(race, "mm_events_of", {}).get(a.id) or {"race"}) for a in stay}
    lb.last_track, lb.last_race = race.track, race.id
    core.log(f"lobby {lb.code}: after race {race.id} ({outcome}): {', '.join(a.name for a in stay)} on the results"
             + (f"; left: {', '.join(a.name for a in gone)}" if gone else ""))
    lb.broadcast()


def mm_lobby_due(lb):
    """When the match lobby's next vote starts at the latest: --again-wait s after its first rider got back (with
    nobody back, after VOTE_BACK_CAP s more: the podium and the results, however slow)."""
    return (lb.first_back or (lb.race_ended + races.VOTE_BACK_CAP)) + core.ARGS.again_wait


def mm_lobby_json(lb):
    """A match lobby as lobby.updated gives it (HUB.md 63.4): no host, no settings to change; each rider's `where`."""
    accs = [m[0] for m in lb.members]
    rows = [dict(lobbies.member_json(a, i + 1, c), where=lb.where.get(a.id, "results"))
            for i, (a, c) in enumerate(zip(accs, lobbies.assign(accs)))]
    due = mm_lobby_due(lb) if lb.state == "open" else 0.0
    evs = set().union(*lb.events_of.values()) if lb.events_of else set()
    for a in accs:
        evs &= lb.events_of.get(a.id, evs)
    return {"id": lb.id, "code": lb.code, "state": lb.state, "matchmade": True, "settings": lb.settings,
            "format": lb.fmt or "race", "events": [e for e in courses.QUEUE_EVENTS if e in evs],
            "last_race": lb.last_race,
            "next_in_ms": int(max(0.0, due - time.monotonic()) * 1000) if lb.first_back and lb.state == "open"
            else -1, "members": rows + list(lb.left_rows)}


def mm_back(lb, acc, watching=False):
    """POST /v1/lobbies/{id}/back: ACC's lobby screen opened after the match (the 45 s count starts at the first).
    Round ML (TRACKVOTE.md 14): {watching: true} when ACC starts watching the match's replay from the lobby: `where`
    "watching", counted as one still on the results (it has not picked, so the next vote waits for it until the timer,
    which leaves it out with the same words), and a Go again it had pressed is cleared; {watching: false} (or no body)
    when the watch ends and the lobby screen is up again: "back". An older client never sends `watching`."""
    w = lb.where.get(acc.id)
    if lb.state == "open" and watching and w in ("results", "back", "again"):
        lb.where[acc.id] = "watching"
        core.log(f"lobby {lb.code}: {acc.name} watches the replay ({w}"
                 + (": its Go again cleared)" if w == "again" else ")"))
        lb.broadcast()
    elif lb.state == "open" and not watching and w in ("results", "watching"):
        lb.where[acc.id] = "back"
        if w == "watching":
            core.log(f"lobby {lb.code}: {acc.name} is back from the replay")
        if not lb.first_back:
            lb.first_back = time.monotonic()
            core.log(
                f"lobby {lb.code}: {acc.name} is back first: the next vote in {core.ARGS.again_wait:.0f} s at the latest")
        lb.broadcast()
    return {"lobby": lb.json()}


def mm_again(lb, acc, yes):
    """POST /v1/lobbies/{id}/again {yes}: Go again (true) or Leave (false: out of the lobby, to the Play tab; no
    penalty). Either counts as back."""
    if lb.state != "open":
        raise core.Fail(409, "not_allowed", "Your group's next match has started.")
    if not lb.first_back:
        lb.first_back = time.monotonic()
    if not yes:
        core.log(f"lobby {lb.code}: {acc.name} leaves")
        lb.remove(acc)
        return {"lobby": {"state": "none"}}
    lb.where[acc.id] = "again"
    core.log(f"lobby {lb.code}: {acc.name} goes again")
    lb.broadcast()
    mm_lobby_check(lb)
    return {"lobby": lb.json() if acc.lobby is lb else {"state": "none"}}


def mm_lobby_check(lb):
    """After a pick or a leave (the lobby open): every rider picked Go again: the next vote now; too few riders for the
    format (a Jam or Showoff with one) and all of them going again: back to the queue at once, the lobby closed."""
    if not lb.matchmade or lb.state != "open" or not lb.members:
        return
    accs = [m[0] for m in lb.members]
    picked = all(lb.where.get(a.id) == "again" for a in accs)
    if len(accs) < races.LINEUPS.get(lb.fmt, races.LINEUPS[""])[3]:
        if picked:
            mm_requeue(lb, accs, "Too few riders to go again: searching again.")
        return
    if picked:
        lb.next_due = True
        mm_lobby_step()


def mm_requeue(lb, accs, reason):
    """ACCS of match lobby LB back in the queue in its format, with their own events (a new search), LB closed."""
    lb.state = "closing"
    now = time.monotonic()
    for a in accs:
        a.queue_keys = mm_keys(lb.fmt, lb.events_of.get(a.id, {"race"}))
    mm_lobby_close(lb, reason)
    for a in accs:
        a.ticket = core.S.next_ticket
        core.S.next_ticket += 1
        core.S.queue.append((a, now))
        core.S.push(a, "queue.status", {"queue": matchmaking.queue_json(a)})
    core.log(f"lobby {lb.code}: {', '.join(a.name for a in accs)} back to searching ({MM_FORMATS[lb.fmt]}: {reason})")


def mm_lobby_close(lb, reason):
    """LB's riders out (lobby.left with REASON when one is given), the lobby gone."""
    lb.state = "closing"
    for a in [m[0] for m in lb.members]:
        lb.remove(a, why=reason, party_move=True)
    core.S.lobbies.pop(lb.code, None)


def mm_lobby_step():
    """queue_step's part (under LOCK): a match lobby whose riders all picked, or past mm_lobby_due, starts its next
    vote once a race server slot is free (mm_lobby_next)."""
    now = time.monotonic()
    for lb in list(core.S.lobbies.values()):
        if not lb.matchmade or lb.state != "open":
            continue
        if not lb.next_due and now >= mm_lobby_due(lb):
            lb.next_due = True
        if lb.next_due and not races.at_cap():
            mm_lobby_next(lb)


MM_LATE_NEXT = "Your group started the next event."        # (round TV2's words; the game's late rider's note)
MM_LATE_CLOSED = "Your match lobby closed."                # round ML: no next event started (too few riders back)


def mm_lobby_next(lb):
    """TRACKVOTE.md 7: the match lobby's next match: every rider back in the lobby votes, Go again or not (round ML,
    TRACKVOTE.md 14: a rider back without a pick is in too; an open match: matchmaking fills the free slots, a Race's
    AI the rest). Only the riders still on the results, or watching the replay (mm_back), are left out, told what
    happened (lobby.left; the Play tab): MM_LATE_NEXT when the next vote starts, MM_LATE_CLOSED when it doesn't. Too
    few riders back for the format (two humans: round MF): the one back goes back to the queue, the lobby closes."""
    now = time.monotonic()
    when = "everyone picked" if now < mm_lobby_due(lb) else (
        f"the timer, {now - lb.first_back:.0f} s after the first rider back" if lb.first_back else "the timer")
    going = [m[0] for m in lb.members if lb.where.get(m[0].id) in ("again", "back")]
    few = len(going) < races.LINEUPS.get(lb.fmt, races.LINEUPS[""])[3]
    lb.state = "starting"
    for a in [m[0] for m in lb.members if m[0] not in going]:
        core.log(f"lobby {lb.code}: {a.name} left out ({lb.where.get(a.id, 'results')}): "
                 + ("the lobby closed" if few else "the next event started"))
        lb.remove(a, why=MM_LATE_CLOSED if few else MM_LATE_NEXT)
    lb.left_rows = []
    if few:
        if going:
            lb.state = "open"
            return mm_requeue(lb, going, "Too few riders to go again: searching again.")
        return mm_lobby_close(lb, "")
    events = None
    for a in going:
        mine = lb.events_of.get(a.id) or {"race"}
        events = set(mine) if events is None else events & mine
    events = events or set().union(*(lb.events_of.get(a.id, set()) for a in going))
    for a in going:
        a.queue_keys = mm_keys(lb.fmt, lb.events_of.get(a.id) or events)
    p = Pending(going, lb.fmt, events, {a.id: (now, None) for a in going}, lobby=lb)
    for a in going:
        a.pending = p
    core.S.pending[p.id] = p
    back = [a.name for a in going if lb.where.get(a.id) == "back"]
    core.log(f"match {p.id}: lobby {lb.code} goes again ({MM_FORMATS[lb.fmt]}): {', '.join(a.name for a in going)}"
             + (f" (back without a pick: {', '.join(back)})" if back
                else "") + f"; {when}; the vote: {mm_options_text(p)}; "
             f"{core.ARGS.track_vote:.0f} s" + (f", {p.open_slots()} open" if p.open_slots() else ""))
    lb.broadcast()
    p.push("match.found")
    pending_timer(p)


def mm_admin_text():
    """The admin socket's `races` adds the votes and the match lobbies (round TV1)."""
    rows = [f"  match {p.id}: voting, {MM_FORMATS[p.fmt]}, {max(0.0, p.ends - time.monotonic()):.0f} s left, "
            f"{', '.join(a.name for a in p.humans)}; {mm_options_text(p)}; votes "
            + (", ".join(f"{a.name} {p.votes[a.id]}" for a in p.humans if a.id in p.votes) or "none")
            + (f" (lobby {p.lobby.code})" if p.lobby else "") for p in core.S.pending.values()]
    rows += [f"  lobby {lb.code}: matchmade {MM_FORMATS[lb.fmt]}, {lb.state}, "
             + ", ".join(f"{m[0].name} {lb.where.get(m[0].id, '-')}" for m in lb.members)
             for lb in core.S.lobbies.values() if lb.matchmade]
    return "\n".join(rows)
