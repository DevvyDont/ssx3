"""Quick Match: a search's events and formats, the queue, and the step that makes matches of it (queue_step)."""
import time

from . import core, courses, lobbies, parties, presence, races, ranked_queue, ranked_rating, trackvote


def queue_event_key(body):
    """The old single Quick Match search's queue key (round OL1b): `mode` (PcHubEventKind 0-3) and a trick event's
    `format` (Jam unless "showoff"); 400 for no such mode."""
    try:
        event = courses.QUEUE_EVENTS[int(body.get("mode", 0))]
    except (ValueError, TypeError, IndexError):
        raise core.Fail(400, "bad_request", "No such Quick Match mode.")
    return (event, ("showoff" if body.get("format") == "showoff" else "jam") if event in courses.TRICK else "", "")


def queue_request(body):
    """Round MM (HUB.md 57): POST /v1/queue's search as queue keys. `picks` [{"ranked": LADDER}, ...] or [{"mode": N,
    "format": F}, ...]: all ranked or all Quick Match (mixed: 400; casual Race fills with AI after a minute, which
    would starve a ranked search), 1 .. QUEUE_PICKS_MAX, duplicates dropped, ranked ones in LADDERS' order; else the
    old single search ({"ranked": LADDER}, unchecked here, or {"mode", "format"}). @return (keys, ranked)"""
    picks = body.get("picks")
    if picks is None:
        if body.get("ranked"):
            lad = str(body["ranked"])
            return [("ranked", "", ranked_rating.LADDER_ALIAS.get(lad, lad))], True  # (UR / LM: showoff, trick:
                                                                                     # freestyle)
        return [queue_event_key(body)], False
    if not isinstance(picks, list) or not 1 <= len(picks) <= courses.QUEUE_PICKS_MAX \
            or not all(isinstance(x, dict) for x in picks):
        raise core.Fail(400, "bad_request", f"picks: 1 to {courses.QUEUE_PICKS_MAX} searches.")
    kinds = {bool(x.get("ranked")) for x in picks}
    if len(kinds) > 1:
        raise core.Fail(400, "bad_request", "Casual and ranked searches can't run together.")
    keys = []
    for x in picks:
        if x.get("ranked"):
            lad = ranked_rating.LADDER_ALIAS.get(x["ranked"], x["ranked"]) if isinstance(x["ranked"], str) else None
            if lad not in ranked_rating.LADDERS:        # (UR / LM: showoff, trick: freestyle)
                raise core.Fail(400, "bad_request", "ranked: race or freestyle.")
            k = ("ranked", "", lad)
        else:
            mode = x.get("mode", 0)
            if not isinstance(mode, int) or isinstance(mode, bool) or not 0 <= mode < len(courses.QUEUE_EVENTS):
                raise core.Fail(400, "bad_request", "No such Quick Match mode.")
            k = queue_event_key(x)
        if k not in keys:
            keys.append(k)
    ranked = kinds == {True}
    if ranked:
        keys.sort(key=lambda k: ranked_rating.LADDERS.index(k[2]))
    return keys, ranked


def queue_cancel(acc):
    """DELETE /v1/queue (and a search switched): any member cancels the party's entry (4.4: "ExampleRider cancelled the
    search" to the others); a solo rider's search as before."""
    p = getattr(acc, "party", None)
    if p is not None and acc.ticket and any(a.ticket == acc.ticket for a in p.accs() if a is not acc):
        parties.party_stop_search(p, f"{acc.name} cancelled the search")
    else:
        presence.leave_everything(acc)


# ---- quick match -----------------------------------------------------------------------------------------------------

def qkeys(a):
    """Round MM (HUB.md 57): the queue keys A's search waits in (Account.queue_keys; a stand-in's queue_key)."""
    return getattr(a, "queue_keys", None) or [a.queue_key]


def qladders(a):
    """Round MM: the ranked ladders A's search waits on ([]: a Quick Match search)."""
    return [k[2] for k in qkeys(a) if k[2]]


def pick_json(key):
    """Round MM: a queue key as queue.status and presence name it: {"ranked": LADDER}, or {"mode": N (the client's
    PcHubEventKind), "event", "format"} (Quick Match's)."""
    if key[2]:
        return {"ranked": key[2]}
    return {"mode": courses.QUEUE_EVENTS.index(key[0]) if key[0] in courses.QUEUE_EVENTS else 0, "event": key[0],
            "format": key[1]}


def queue_json(acc):
    """queue.status for ACC. Round MM (HUB.md 57): `picks`, one row per queue its search waits in (pick_json with its
    own found, needed and countdowns); the old fields are the first pick's (an old client's one search)."""
    if not acc.ticket:
        return {"state": "idle", "ticket": 0, "found": 0, "needed": 6, "members": []}
    keys = qkeys(acc)
    outs = [ranked_queue.ranked_queue_json(acc, k[2]) if k[2] else qm_queue_json(acc, k) for k in keys]
    rows = []
    for k, o in zip(keys, outs):
        row = dict(pick_json(k), found=o["found"], needed=o["needed"], ai_fill_in_ms=o.get("ai_fill_in_ms", -1))
        if k[2]:
            row.update(window=o["window"], early_start_in_ms=o["early_start_in_ms"],
                       unranked_offer=o["unranked_offer"])
        rows.append(row)
    return dict(outs[0], picks=rows)


def qm_queue_json(acc, key):
    """Quick Match's queue.status for ACC on KEY (round MM: one of its picks): the group its entry would start in."""
    showoff = core.ARGS.showoff is not None or key[1] == "showoff"  # round OL1b: per event and format
    need = 2 if showoff else 6
    # round S2 (SOCIAL.md 4.4): the group this searcher's entry would start in (first fit from the oldest).
    # Round TV1: per format (Race, Jam, Showoff), the entries whose events overlap (mm_groups)
    if core.ARGS.showoff is not None:
        groups = qm_groups(qm_units([e for e in core.S.queue if not e[0].queue_key[2]]), need)
    else:
        groups = [g for g, _ in trackvote.mm_groups(qm_units([e for e in core.S.queue
                                                              if key[1] in trackvote.mm_formats(e[0])]), key[1],
                                                    need)]
    mine = next((g for g in groups if any(e[0] is acc for u in g for e in u)), groups[0] if groups else [])
    entries = [e for u in mine for e in u]
    now = time.monotonic()                      # (round PT: the queue's times are monotonic)
    joined = next((j for a, j in core.S.queue if a is acc), now)
    # (round MF: no AI fill's wait in Quick Match: a match forms with two humans, its Race fills with AI at its start)
    return {"state": "searching", "ticket": acc.ticket, "found": len(entries), "needed": need,
            "elapsed_ms": int((now - joined) * 1000), "ai_fill_in_ms": -1,
            "waiting_server": core.S.waiting,
            "members": [lobbies.member_json(a, i + 1) for i, (a, _) in enumerate(entries)]}


def queue_track(key):
    """Round OL1b: Quick Match's course for KEY (event, format): a race's POOL[0] (--track's), a trick event's first
    location; the title the event's and format's ("Big Air - Jam")."""
    event, fmt = key[:2]
    if event == "race":
        return courses.POOL[core.ARGS.track if core.ARGS.track is not None else 0]
    loc = courses.EVENT_LOCATIONS[event][0]
    return {"pack": -1, "location": loc, "engine": "", "title": f"{courses.EVENT_NAMES[event]} - {fmt.capitalize()}",
            "mode": courses.EVENT_CODES[event][0], "format": fmt}


def qm_units(rows):
    """Round S2 (SOCIAL.md 4.4): Quick Match's entries, the queue's rows grouped by ticket (a solo searcher, or a party:
    its riders share one ticket), in the order they started searching. @return [[(account, joined), ...], ...]"""
    units, at = [], {}
    for e in rows:
        t = e[0].ticket
        if t is not None and t in at:
            at[t].append(e)
        else:
            units.append([e])
            at[t] = units[-1]
    return units


def qm_groups(units, need):
    """Round S2 (4.4): first fit: the oldest entry (the anchor) and each later one that fits the seats left, never
    split; then the same over what is left. @return [[entry, ...], ...] (the first is the next match's)"""
    groups, rest = [], list(units)
    while rest:
        g, seats = [rest[0]], need - len(rest[0])
        for u in rest[1:]:
            if len(u) <= seats:
                g.append(u)
                seats -= len(u)
        rest = [u for u in rest if not any(u is x for x in g)]
        groups.append(g)
    return groups


def queue_tick():
    """Every second: queue_step."""
    while True:
        time.sleep(1)
        with core.LOCK:
            queue_step()


def queue_step():
    """Quick Match's step (every second, under LOCK). Round TV1 (TRACKVOTE.md 3.1, 5, 9): votes past their end are
    decided; a searcher joins an open vote before a new match forms (pending_fill); a match lobby's next vote starts
    (mm_lobby_step). Round MF (TRACKVOTE.md 13): then the next match (mm_draw): as soon as two humans' searches
    overlap, in a format drawn fairly among the ones every one of them ticked (mm_start: a vote, whose 15 s are the
    joining window and whose Race fills with AI at its start; an older client's start at once). A lone searcher keeps
    searching: playing alone is a private lobby's. Round R2: the ranked ladders first (ranked_step; their --ai-fill).
    Else everyone's queue.status."""
    trackvote.pending_step()
    keys = []
    for a, _ in core.S.queue:
        for k in qkeys(a):                  # round MM: every pick of every search (the anchor's order first)
            if k not in keys:
                keys.append(k)
    core.S.waiting = bool(keys) and races.at_cap()  # round AH: no race server free: everyone waits ("Waiting for a
    if not core.S.waiting:                # server"), in queue order
        ranked_queue.ranked_step()        # round R2: the ranked queue (RANKED.md 4)
    trackvote.mm_lobby_step()             # round TV1: a match lobby's next vote, then searchers join any open
    trackvote.pending_fill()              # vote (each holds its slot already)
    casual = any(not k[2] for k in keys)
    if casual and not core.S.waiting and races.at_cap():  # round TV1: a match lobby's vote started this tick holds the
                                                          # last slot
        core.S.waiting = True
    if casual and not core.S.waiting:
        if core.ARGS.showoff is not None:  # round OM1a's test switch: every match a Showoff
            units = qm_groups(qm_units([e for e in core.S.queue if not e[0].queue_key[2]]), 2)[0]
            rows, fmt, events, drawn = [e for u in units for e in u], "showoff", set(), ["showoff"]
            rows = rows if len(rows) >= 2 else []
        else:
            rows, fmt, events, drawn = mm_draw()
        if rows:
            group = [a for a, _ in rows]
            # round MM: the group leaves every queue at once (each account is one row of S.queue, whatever its picks)
            core.S.queue = [e for e in core.S.queue if e[0] not in group]
            try:
                if core.ARGS.showoff is not None:
                    key = ("showoff", "showoff", "")
                    for a in group:
                        a.ticket = None
                        core.S.push(a, "queue.status", {"queue": dict(queue_json(a), state="found",
                                                                      pick=pick_json(key))})
                    core.log(f"quick match (Showoff): {', '.join(a.name for a in group)} + 0 AI")
                    races.start_race(group, courses.showoff_track(), None)
                else:
                    trackvote.mm_start(rows, fmt, events, drawn)
            except core.Fail as f:          # round AH: never ends this thread; the group is told and idle
                core.log(f"quick match: not started: {f.message}")
                for a in group:
                    a.race, a.ticket = None, None
                    core.S.push(a, "queue.status", {"queue": dict(queue_json(a), state="idle")})
    for a, _ in core.S.queue:
        core.S.push(a, "queue.status", {"queue": queue_json(a)})


def mm_unit_formats(unit):
    """Round MF: the Quick Match formats every account of UNIT (a queue entry: a solo searcher, or a party) searches,
    in its first account's picks' order."""
    return [f for f in trackvote.mm_formats(unit[0][0]) if all(f in trackvote.mm_formats(a) for a, _ in unit[1:])]


def mm_draw():
    """Round MF (TRACKVOTE.md 13): Quick Match's next match. From the oldest entry (the anchor; then the next, when
    the anchor's search overlaps nobody's): per format it searches, its group in that format (mm_groups' first fit
    from the anchor over the later entries in that format: their events overlap, a party never split; a Showoff seats
    2, a Race or Jam 6). The anchor's riders are those groups' together; with two humans or more the match forms now:
    the formats that seat all of them, one drawn evenly (VOTE_RNG); none: the formats that seat the most, the one
    whose riders searched first, then a draw. @return (rows [(account, joined)], format, events, the formats drawn
    among), rows [] when no two humans overlap"""
    units = qm_units([e for e in core.S.queue if trackvote.mm_formats(e[0])])
    for i, anchor in enumerate(units):
        later, cands = units[i + 1:], []
        for fmt in mm_unit_formats(anchor):
            pool = [anchor] + [u for u in later if fmt in mm_unit_formats(u)]
            g, ev = trackvote.mm_groups(pool, fmt, 2 if fmt == "showoff" else 6)[0]
            cands.append((fmt, [e for u in g for e in u], ev))
        riders = {id(a) for _, rows, _ in cands for a, _ in rows}
        if len(riders) < 2:
            continue                        # nobody to ride with yet (a party of one; no overlap): keeps searching
        best = [c for c in cands if len(c[1]) == len(riders)]
        if not best:                        # no format seats them all: the most, then the riders who searched first
            most = max(len(c[1]) for c in cands)
            best = [c for c in cands if len(c[1]) == most]
            first = min(sorted(j for _, j in c[1]) for c in best)
            best = [c for c in best if sorted(j for _, j in c[1]) == first]
        best.sort(key=lambda c: list(trackvote.MM_FORMATS).index(c[0]))  # (the picks' order is shuffled: a fixed order)
        fmt, rows, ev = best[0] if len(best) == 1 else trackvote.VOTE_RNG.choice(best)
        return rows, fmt, ev, [c[0] for c in best]
    return [], "", set(), []
