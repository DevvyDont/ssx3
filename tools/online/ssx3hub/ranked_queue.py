"""Playing ranked: the ranked queue and its matches, duos and cooldowns, then what is read of it: the ladder, the
profile's ranks, and the moderation of rated races (docs/online/RANKED.md 4, 6, 7.5).
"""
import json
import random
import re
import time

from . import achievement_store, core, courses, levels, matchmaking, races, ranked_rating, records, server_exe, social


RANKED_WINDOW = (6.0, 3.0, 15.0, 60.0)          # mu points at 0 s, + this every this many s, unlimited from (4.1)
RANKED_EARLY_S = 15.0                           # the early start: nobody else eligible online and idle (4.1)
RANKED_OFFER_S = 180.0                          # fewer than 3 after this: "Race unranked with them?" (4.1)
RANKED_REMATCH = 3                              # Showoff: the same two at most this many times in a row ...
RANKED_REMATCH_ONLINE = 4                       # ... with this many eligible riders online (4.2)
RANKED_RECENT = 2                               # a pool leaves out each rider's last 2 ranked courses (4.1, 4.2)
RANKED_REPEATS = 8                              # `ranked repeats`' default (3.6, 7.5)
RANKED_DUO_RP = 300                             # a Race duo: RP at most this far apart, one tier (--ranked-duo-rp)
RANKED_DUO_MIN = 4                              # a ranked Race with a duo in it: 4 humans to start, and at the go
RANKED_RNG = random.Random()                    # the pools' picks (the self-test seeds it)


def ranked_mem_load(aids=None):
    """RM from the records: the open season, its gate and mu0; for AIDS (None: everyone) each ladder's (mu, sigma),
    the level, the cooldown, the last ranked courses and Showoff opponents. Never raises."""
    if records.RECORDS is None:
        return
    rm = ranked_rating.RM
    try:
        with records.RECORDS.mu:
            db = records.RECORDS.db
            srow = ranked_season_row(db)
            if srow is not None:
                p = ranked_rating.season_params(srow["params"])
                rm.season, rm.mu0 = srow["id"], p["mu0"]
                rm.gate = int(p.get("ranked_level") or ranked_rating.RANKED_GATE)
                rm.params = {lad: ranked_rating.season_params(srow["params"], lad) for lad in ranked_rating.LADDERS}
            ids = None if aids is None else sorted(set(aids))
            where = "" if ids is None else f" AND account_id IN ({','.join('?' * len(ids))})"
            arg = () if ids is None else tuple(ids)
            if ids is None:
                rm.ratings, rm.levels, rm.cooldown, rm.recent, rm.opps, rm.rp = {}, {}, {}, {}, {}, {}
            else:
                for d in (rm.ratings, rm.recent, rm.rp):
                    for k in [k for k in d if k[0] in ids]:
                        del d[k]
                for d in (rm.levels, rm.cooldown, rm.opps):
                    for k in ids:
                        d.pop(k, None)
            for r in db.execute("SELECT account_id, ladder, mu, sigma, rp, placed FROM ratings WHERE season = ?"
                                + where, (rm.season,) + arg):
                rm.ratings[(r[0], r[1])] = (r[2], r[3])
                if r[5]:
                    rm.rp[(r[0], r[1])] = r[4]
            for r in db.execute("SELECT account_id, level FROM levels WHERE 1" + where, arg):
                rm.levels[r[0]] = r[1]
            for r in db.execute("SELECT account_id, MAX(until), kind FROM penalties WHERE until > ?" + where
                                + " GROUP BY account_id", (time.time(),) + arg):
                rm.cooldown[r[0]] = (r[1], "left" if r[2] == "leave" else "no_show")
            for r in db.execute("SELECT rr.account_id, r.ranked, r.location, r.run_key FROM race_riders rr JOIN races "
                                "r USING (run_key) WHERE r.ranked IS NOT NULL AND rr.account_id IS NOT NULL AND "
                                "COALESCE(rr.no_show, 0) = 0" + where.replace("account_id", "rr.account_id")
                                + " ORDER BY r.started_at DESC, r.run_key DESC", arg).fetchall():
                lst = rm.recent.setdefault((r[0], r[1]), [])
                if len(lst) < RANKED_RECENT and r[2] not in lst:
                    lst.append(r[2])
                if r[1] == "freestyle":
                    o = rm.opps.setdefault(r[0], [])
                    if len(o) < RANKED_REMATCH:
                        other = db.execute("SELECT account_id FROM race_riders WHERE run_key = ? AND account_id IS "
                                           "NOT NULL AND account_id != ?", (r[3], r[0])).fetchone()
                        o.append(other[0] if other else None)
    except Exception as e:
        core.log(f"ranked: memory: {type(e).__name__}: {e}")


def ranked_startup():
    """At the hub's start: --ranked-level into the open season's params (the gate is a setting), then RM."""
    if records.RECORDS is None:
        return
    if core.ARGS is not None and getattr(core.ARGS, "ranked_level", None):
        with records.RECORDS.mu, records.RECORDS.tx():
            srow = records.RECORDS.db.execute("SELECT * FROM seasons WHERE ended_at IS NULL").fetchone()
            if srow is not None:
                p = json.loads(srow["params"])
                if p.get("ranked_level") != core.ARGS.ranked_level:
                    core.log(
                        f"ranked: season {srow['id']}'s gate: level {p.get('ranked_level')} -> {core.ARGS.ranked_level}")
                    p["ranked_level"] = core.ARGS.ranked_level
                    records.RECORDS.db.execute("UPDATE seasons SET params = ? WHERE id = ?",
                                               (json.dumps(p, sort_keys=True), srow["id"]))
    ranked_mem_load()


# ---- the ranked queue (RANKED.md 4) ----

def ranked_window(waited):
    """A searcher's window in mu points after WAITED s (RANKED.md 4.1): 6, + 3 every 15 s, None (unlimited) from 60."""
    if waited >= RANKED_WINDOW[3]:
        return None
    return RANKED_WINDOW[0] + RANKED_WINDOW[1] * int(waited // RANKED_WINDOW[2])


def ranked_plan(ladder, entries, now, mu, idle_others, online, last_opps, ai_fill):
    """The ranked queue's decision for LADDER at NOW (pure; queue_step runs it each second): ENTRIES [(account, joined
    monotonic)] searching it, MU(account) its mu, IDLE_OTHERS how many eligible riders are online and idle (not
    searching, racing or in a lobby; unlocked; no cooldown), ONLINE the eligible riders online, LAST_OPPS(account) its
    last Showoff opponents (newest first), AI_FILL the 60 s. Groups form around the longest-waiting rider; every pair
    within the smaller of the two windows. Race: 6 at once; 3+ after AI_FILL (AI filling to six); the early start (3+
    in the queue, nobody else eligible idle) after 15 s; 7-11 split into two even groups by mu, 12 into 6 + 6; fewer
    than 3 after 3 min: the unranked offer. A duo (two riders each other's ranked_mate: one ticket) is one unit: its
    riders land in the same group (a split keeps it whole), every other rider fits both, and a group with a duo needs
    4 humans to start (the user's answer of 2026-12-16). Showoff: a pair at once, not the same two more than 3 times
    in a row with 4+ eligible online. @return ([(group [accounts], why)], {account id: status})"""
    rem = sorted(entries, key=lambda e: e[1])
    starts, status = [], {}

    def fits(x, y):
        wx, wy = ranked_window(now - x[1]), ranked_window(now - y[1])
        lim = wy if wx is None else wx if wy is None else min(wx, wy)
        return lim is None or abs(mu(x[0]) - mu(y[0])) <= lim

    def ufits(u, v):                            # (units: a solo or a duo; every rider pair within its window)
        return all(fits(x, y) for x in u for y in v)

    def size(units):
        return sum(len(u) for u in units)

    def note(e, found, **kw):
        w = ranked_window(now - e[1])
        status[e[0].id] = dict({"found": found, "window": None if w is None else w, "early_start_in_ms": None,
                                "ai_fill_in_ms": -1, "unranked_offer": False}, **kw)
    if ladder == "freestyle":
        while rem:
            a = rem.pop(0)
            mate = next((e for e in rem if fits(a, e) and not (
                online >= RANKED_REMATCH_ONLINE and len(last_opps(a[0])) >= RANKED_REMATCH
                and all(o == e[0].id for o in last_opps(a[0])[:RANKED_REMATCH]))), None)
            if mate is None:
                note(a, 1)
                continue
            rem.remove(mate)
            note(a, 2)
            note(mate, 2)
            starts.append(([a[0], mate[0]], "pair"))
        return starts, status
    early = len(entries) >= 3 and idle_others == 0
    units, of = [], {}                          # a duo (ranked_mate, both searching: one ticket) is one unit
    for e in rem:
        m = getattr(e[0], "ranked_mate", None)
        if m is not None and m.id in of:
            of[m.id].append(e)
        else:
            units.append([e])
            of[e[0].id] = units[-1]
    while units:
        group = [units[0]]
        for u in units[1:]:
            if size(group) + len(u) <= 12 and all(ufits(u, g) for g in group):
                group.append(u)
        units = [u for u in units if not any(u is g for g in group)]
        n = size(group)
        if n > 6:                               # two even groups by mu, a duo kept whole (each part at most 6)
            by = sorted(group, key=lambda u: (-sum(mu(e[0]) for e in u) / len(u), u[0][1]))
            k, top, low = (n + 1) // 2, [], []
            for u in by:
                (top if size(top) + len(u) <= k else low).append(u)
            parts = [top, low]
        else:
            parts = [group]
        for g in parts:
            riders = sorted((e for u in g for e in u), key=lambda e: e[1])
            m = len(riders)
            need = RANKED_DUO_MIN if any(len(u) == 2 for u in g) else ranked_rating.RANKED_MIN_HUMANS["race"]
            waited = now - min(e[1] for e in riders)
            why = "six" if m == 6 else "ai_fill" if m >= need and waited >= ai_fill else \
                "early" if m >= need and early and waited >= RANKED_EARLY_S else None
            for e in riders:
                note(e, m, ai_fill_in_ms=max(0, int((ai_fill - waited) * 1000)) if m >= need else -1,
                     early_start_in_ms=max(0, int((RANKED_EARLY_S - waited) * 1000)) if early and m >= need
                     else None, unranked_offer=m == 2 and need == 3 and waited >= RANKED_OFFER_S)
            if why:
                starts.append(([e[0] for e in riders], why))
    return starts, status


def party_big(a):
    """Round S2 (SOCIAL.md 4.6): A is in a party of 3 or more (Quick Match and lobbies only)."""
    p = getattr(a, "party", None)
    return p is not None and p.size() >= 3


def ranked_eligible(a, now):
    """A rider who could search ranked now: signed in with its event stream, not banned, at the gate's level, no
    cooldown."""
    return a.events is not None and not a.banned and ranked_rating.RM.levels.get(a.id,
                                                                                 1) >= ranked_rating.ranked_gate() \
        and ranked_rating.RM.cooldown.get(a.id, (0, ""))[0] <= now


def ranked_queue_ctx(ladder):
    """ranked_plan's inputs for LADDER now, from memory (under LOCK)."""
    entries = [(a, j) for a, j in core.S.queue if ladder in matchmaking.qladders(a)]  # (round MM: one of its picks)
    now = time.time()
    searching = {a.id for a, _ in core.S.queue}
    # round S1 (SOCIAL.md 3.3, Q-S13): an Appear offline rider isn't "online" (unless it searches); in_race: acc.race
    # stays set after a lobby's race and a vote it didn't take, so only the race's state says the rider is in one
    # round S2 (SOCIAL.md 4.6): a member of a party of 3 or more can't search ranked, so isn't eligible
    idle = sum(1 for a in core.S.accounts.values() if a.id not in searching and not social.in_race(a)
               and a.lobby is None
               and ranked_eligible(a, now) and not social.appear_offline(a) and not party_big(a))
    online = sum(1 for a in core.S.accounts.values() if ranked_eligible(a, now) and not party_big(a)
                 and (a.id in searching or not social.appear_offline(a)))
    return entries, (lambda a: ranked_rating.RM.ratings.get((a.id, ladder),
                                                            (ranked_rating.RM.mu0, 0))[0]), idle, online, \
        (lambda a: ranked_rating.RM.opps.get(a.id, []))


def ranked_queue_json(acc, lad=None):
    """queue.status for a ranked searcher (RANKED.md 4.1, 4.3): the ladder, its own rank, the window (in RP; null:
    unlimited), how many riders are found (never who: members stays empty), the AI fill's and the early start's
    countdowns, the unranked offer. Round MM: LAD one of its picks (None: the first)."""
    lad = lad or acc.queue_key[2]
    entries, mu, idle, online, opps = ranked_queue_ctx(lad)
    now = time.monotonic()
    _, status = ranked_plan(lad, entries, now, mu, idle, online, opps, core.ARGS.ai_fill)
    st = status.get(acc.id, {"found": 1, "window": RANKED_WINDOW[0], "early_start_in_ms": None, "ai_fill_in_ms": -1,
                             "unranked_offer": False})
    joined = next((j for a, j in core.S.queue if a is acc), now)
    w = st["window"]
    return {"state": "searching", "ticket": acc.ticket, "ranked": lad, "found": st["found"],
            "needed": ranked_rating.RANKED_SIZE[lad], "elapsed_ms": int((now - joined) * 1000),
            "window": None if w is None else int(round(w * ranked_rating.RANKED_PARAMS["rp_per_mu"])),
            "rank": ranked_rank_short(acc, lad), "ai_fill_in_ms": st["ai_fill_in_ms"] if lad == "race" else -1,
            "early_start_in_ms": st["early_start_in_ms"], "unranked_offer": st["unranked_offer"],
            "waiting_server": core.S.waiting, "members": [], "duo": getattr(acc, "ranked_mate", None) is not None}


def ranked_rank_short(acc, lad):
    """The searcher's own rank on LAD (the tile's): {state, label, rp, placement}, from the records."""
    if records.RECORDS is None:
        return None
    with records.RECORDS.mu:
        lv = ranked_rating.RM.levels.get(acc.id, 1)
        j = ranked_ladder_state(records.RECORDS.db, acc.id, lad, None, lv)
    return {k: j[k] for k in ("state", "label", "rp", "placement")}


def ranked_search(acc, ladder):
    """POST /v1/queue {"ranked": LADDER} (RANKED.md 4.1): 403 locked below the gate, 409 cooldown (both ladders) with
    `until`, 503 when the records are off or the race server takes no ranked match (round R2's min_humans); else
    the search (the queue's key ("ranked", "", LADDER)). Round MM (HUB.md 57): LADDER may be a list (`picks`): one
    search on every ladder in it, the first match found taking the rider out of the others."""
    # (round UR / LM: v2's showoff and 0.9.0's trick are the freestyle ladder)
    lads = [ranked_rating.LADDER_ALIAS.get(x, x) for x in ([ladder] if isinstance(ladder, str) else list(ladder))]
    for lad in lads:
        ranked_check(acc, lad)
    if not acc.ticket:
        acc.queue_keys = [("ranked", "", lad) for lad in lads]
        acc.ticket = core.S.next_ticket
        core.S.next_ticket += 1
        acc.unranked_ok = False
        acc.ranked_mate = None
        core.S.queue.append((acc, time.monotonic()))
        core.log(f"queue: {acc.name} searches ranked {' + '.join(lads)} ({len(core.S.queue)} searching)")
    return {"queue": matchmaking.queue_json(acc)}


def ranked_check(acc, ladder):
    """A ranked search's checks for ACC (ranked_search, ranked_search_group): 400 an unknown ladder, 503 ranked off
    or an old race server, 403 locked (below the gate, or banned), 409 cooldown with `until`."""
    if ranked_rating.LADDER_ALIAS.get(ladder, ladder) not in ranked_rating.LADDERS:  # (UR / LM: showoff and trick are
                                                                                     # the freestyle ladder)
        raise core.Fail(400, "bad_request", "ranked: race or freestyle.")
    if not getattr(core.ARGS, "ranked_queue", False):  # round MM: behind --ranked-queue (the user's merge, 2026-12-16)
        raise core.Fail(503, "no_ranked", "Ranked search is off on this service.")
    if records.RECORDS is None or ranked_rating.RM.season is None:
        raise core.Fail(503, "no_ranked", "Ranked is off on this service.")
    if core.ARGS.exe and not server_exe.server_keys().get("min_humans"):
        raise core.Fail(503, "no_ranked", "Ranked needs a newer game server.")
    lv = ranked_rating.RM.levels.get(acc.id, 1)
    if acc.banned or lv < ranked_rating.ranked_gate():
        raise core.Fail(403, "locked", f"Ranked opens at level {ranked_rating.ranked_gate()}.",
                        {"level": ranked_rating.ranked_gate()})
    until = ranked_rating.RM.cooldown.get(acc.id, (0, ""))[0]
    if until > time.time():
        raise core.Fail(409, "cooldown", "You left a ranked match: ranked opens again soon.",
                        {"until": records.iso(until)})
    if not ranked_build_ok(acc.build):
        raise core.Fail(426, "old_build", "Ranked needs a newer game: update it.")


RANKED_MIN_BUILD = (0, 9, 0)                    # a client older than 0.9.0 can't show a ranked match's results


def ranked_build_ok(build):
    """A client build that can play ranked: one the service accepts (--builds) and, when its id starts with a
    version, 0.9.0 or later (an id without one, a dev build or a test's, passes)."""
    if core.ARGS is not None and core.ARGS.builds and core.ARGS.builds != "*" and build not in core.ARGS.builds.split(","):
        return False
    m = re.match(r"(\d+)\.(\d+)\.(\d+)", build or "")
    return m is None or tuple(int(x) for x in m.groups()) >= RANKED_MIN_BUILD


RANKED_PARTNER_WHY = {"locked": "is below ranked's level", "cooldown": "can't play ranked yet",
                      "old_build": "needs to update the game", "no_ranked": "can't play ranked"}


def ranked_check_partner(acc, ladder):
    """ranked_check for a duo's other rider: the refusal names the check (409 partner_locked, partner_cooldown,
    partner_build) but nothing of the partner's own (no level, no cooldown's end)."""
    try:
        ranked_check(acc, ladder)
    except core.Fail as f:
        word = {"old_build": "partner_build"}.get(f.word, "partner_" + f.word)
        raise core.Fail(409 if f.status != 503 else 503, word,
                        f"Your duo partner {RANKED_PARTNER_WHY.get(f.word, 'can not play ranked now')}.")


def ranked_duo_rp(acc, ladder="race"):
    """The rank points a duo's closeness compares (RANKED.md 4.1, the user's answer of 2026-12-16): a placed rider's
    RP; a rider in placement, or with no match yet, the RP placement would give now (round(min(1200, target(mu -
    sigma / 2))): 3.4's formula on the rider's rating so far; a new rider's 583, Silver)."""
    rp = ranked_rating.RM.rp.get((acc.id, ladder))
    if rp is not None:
        return rp
    p = ranked_rating.RM.params.get(ladder) or ranked_rating.season_params(None, ladder)
    mu, sigma = ranked_rating.RM.ratings.get((acc.id, ladder), (p["mu0"], p["sigma0"]))
    return int(round(min(p["place_cap"], ranked_rating.rp_target(mu, sigma, p, p["place_k"]))))


def ranked_duo_limit():
    return int(getattr(core.ARGS, "ranked_duo_rp", None) or RANKED_DUO_RP)


def ranked_search_group(accs, ladder):
    """The ranked queue's group entry (RANKED.md 4.1 as the user widened it on 2026-12-16; SOCIAL.md 4.6's party step
    calls it with the party's riders): one ticket for 1 or 2 riders. Showoff: solo only (400 solo_only). A duo (Race):
    the first rider passes ranked_check, the other ranked_check_partner (partner_locked, partner_cooldown,
    partner_build: nothing of the partner's own), neither is searching, racing or in a lobby (busy, partner_busy),
    and their rank points (ranked_duo_rp) are at most --ranked-duo-rp apart, a fixed limit that never widens with the
    search (409 too_far with `limit`; the gap only in the hub's log). The two always land in the same match, and a
    match with a duo needs 4 humans (to start, early or not, and at the go: the race server's min_humans); no unranked
    offer. If either leaves the search (or the service), the whole entry leaves (ranked_duo_split).
    @return the first rider's {"queue": ...}"""
    ladder = ranked_rating.LADDER_ALIAS.get(ladder,
                                            ladder) if isinstance(ladder,
                                                                  str) else [ranked_rating.LADDER_ALIAS.get(x, x)
                                                                             for x in ladder]
    if len(accs) == 1:                          # (round UR: v2's showoff, 0.9.0's trick: the freestyle ladder)
        return ranked_search(accs[0], ladder)
    if len(accs) != 2 or accs[0] is accs[1]:
        raise core.Fail(400, "bad_request", "A ranked group is one rider or a duo.")
    if ladder not in ("race", ["race"]):        # (round MM: picks, a list: a duo's is Race alone)
        raise core.Fail(400, "solo_only", "Ranked Showoff is 1v1: solo only.")
    ladder = "race"
    ranked_check(accs[0], ladder)
    ranked_check_partner(accs[1], ladder)
    if accs[0].ticket or social.in_race(accs[0]) or accs[0].lobby is not None:  # (round S1: in_race)
        raise core.Fail(409, "busy", "Leave your search, event or lobby first.")
    if accs[1].ticket or social.in_race(accs[1]) or accs[1].lobby is not None:
        raise core.Fail(409, "partner_busy", "Your duo partner is searching, riding or in a lobby.")
    gap, lim = abs(ranked_duo_rp(accs[0]) - ranked_duo_rp(accs[1])), ranked_duo_limit()
    if gap > lim:
        core.log(f"queue: {accs[0].name} and {accs[1].name}: no ranked duo ({gap} RP apart, the limit {lim})")
        raise core.Fail(409, "too_far", f"Too far apart in rank to queue together (at most {lim} RP apart).",
                        {"limit": lim})
    ticket, now = core.S.next_ticket, time.monotonic()
    core.S.next_ticket += 1
    for a, b in (accs, accs[::-1]):
        a.queue_key, a.ticket, a.unranked_ok, a.ranked_mate = ("ranked", "", ladder), ticket, False, b
        core.S.queue.append((a, now))
    core.log(
        f"queue: {accs[0].name} and {accs[1].name} search ranked {ladder} as a duo ({len(core.S.queue)} searching)")
    core.S.push(accs[1], "queue.status", {"queue": matchmaking.queue_json(accs[1])})
    return {"queue": matchmaking.queue_json(accs[0])}


def ranked_unranked_yes(acc):
    """POST /v1/queue/unranked (RANKED.md 4.1): the searcher takes the offer "Race unranked with them?" (two riders
    after 3 min): when both have, a Quick Match race of the two (AI filling, unranked) starts."""
    if not acc.ticket or "race" not in matchmaking.qladders(acc):  # (round MM: Race among its picks)
        raise core.Fail(409, "not_allowed", "No ranked Race search.")
    entries, mu, idle, online, opps = ranked_queue_ctx("race")
    _, status = ranked_plan("race", entries, time.monotonic(), mu, idle, online, opps, core.ARGS.ai_fill)
    if not status.get(acc.id, {}).get("unranked_offer"):
        raise core.Fail(409, "not_allowed", "No offer to ride unranked.")
    acc.unranked_ok = True
    mates = [a for a, _ in entries if a is not acc and status.get(a.id, {}).get("unranked_offer")]
    if mates and all(getattr(a, "unranked_ok", False) for a in mates[:1]):
        group = [acc, mates[0]]
        core.S.queue[:] = [e for e in core.S.queue if e[0] not in group]
        for a in group:
            a.ticket = None
            core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="found")})
        core.log(f"queue: {group[0].name} and {group[1].name} race unranked (the ranked offer)")
        races.start_race(group, RANKED_RNG.choice(courses.POOL), None, courses.rules_default("race", ""))
    return {"queue": matchmaking.queue_json(acc)}


def ranked_pool(group, ladder, event=None):
    """The courses a ranked match of GROUP may take (RANKED.md 4.1, 4.2): the season's pool (Race: SSX 3's 8 race
    courses; Showoff: EVENT's 3 courses) less the last 2 ranked courses on LADDER of every rider in it; all of them if
    that leaves none. No Track Packs courses in the alpha season (Q-R10)."""
    base = list(ranked_rating.RANKED_RACE_POOL) if ladder == "race" else list(courses.EVENT_LOCATIONS[event])
    avoid = set()
    for a in group:
        avoid.update(ranked_rating.RM.recent.get((a.id, ladder), []))
    return [loc for loc in base if loc not in avoid] or base


def ranked_start(group, ladder, why, entries):
    """A ranked match of GROUP (RANKED.md 4.1, 4.2): the course from the season's pool (Race: SSX 3's 8 race courses;
    Showoff: an event at random, then one of its courses), leaving out the last 2 ranked courses of every rider in it
    (any if that leaves none); Quick Match's rules; the race marked ranked with its minimum humans."""
    if ladder == "race":
        loc = RANKED_RNG.choice(ranked_pool(group, ladder))
        track, rules = {"pack": -1, "location": loc, "engine": "", "title": records.COURSE_TITLES[loc], "mode": 0}, \
            courses.rules_default("race", "")
    else:
        event = RANKED_RNG.choice(ranked_rating.RANKED_SHOWOFF_EVENTS)
        loc = RANKED_RNG.choice(ranked_pool(group, ladder, event))
        track = {"pack": -1, "location": loc, "engine": "", "title": records.COURSE_TITLES[loc],
                 "mode": courses.EVENT_CODES[event][0], "format": "showoff"}
        rules = courses.rules_default(event, "showoff")
    core.log(f"ranked {ladder} ({why}): {', '.join(a.name for a in group)} on {track['title']}"
             + (f" + {6 - len(group)} AI" if ladder == "race" else "")
             + "".join(f"; a duo: {a.name} and {a.ranked_mate.name}" for a in group if getattr(a, "ranked_mate", None)
                       is not None and a.ranked_mate in group and a.id < a.ranked_mate.id))
    ids = {a.id for a in group}
    duos = sorted({tuple(sorted((a.id, a.ranked_mate.id))) for a in group
                   if getattr(a, "ranked_mate", None) is not None and a.ranked_mate.id in ids})
    r = races.start_race(group, track, None, rules, ranked=ladder, duos=duos)
    r.joined = {a.id: j for a, j in entries if a in group}
    r.keys = {a.id: list(matchmaking.qkeys(a)) for a in group}  # round MM: a call-off puts each back in all its picks
    return r


def ranked_duo_split():
    """A duo is one queue entry (the user's answer of 2026-12-16; SOCIAL.md S2's parties): when one of its riders
    left the search (cancelled, another search, signed out, gone), the other leaves it too and is told (queue.status
    idle with `reason` duo_left and a message); it may search again alone. Under LOCK. @return the riders it took out"""
    tickets = {a.id: a.ticket for a, _ in core.S.queue}
    out = [a for a, _ in core.S.queue if getattr(a, "ranked_mate", None) is not None
           and tickets.get(a.ranked_mate.id) != a.ticket]
    for a in out:
        core.S.queue[:] = [e for e in core.S.queue if e[0] is not a]
        core.log(f"queue: {a.name}'s duo partner left the ranked search: the duo's search ends")
        a.ticket, a.ranked_mate = None, None
        core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="idle", reason="duo_left",
                                                      message="Your duo partner left the search. Search again alone, "
                                                              "or as a duo when both are ready.")})
    return out


def ranked_step():
    """queue_step's ranked part (under LOCK): a duo whose partner left ends its search (ranked_duo_split); each
    ladder's plan; each group that starts leaves the queue (found) and its match starts (a start that fails: the
    group is told and idle, as Quick Match's)."""
    ranked_duo_split()
    for lad in ranked_rating.LADDERS:
        entries, mu, idle, online, opps = ranked_queue_ctx(lad)
        if not entries:
            continue
        starts, _ = ranked_plan(lad, entries, time.monotonic(), mu, idle, online, opps, core.ARGS.ai_fill)
        for group, why in starts:
            core.S.queue[:] = [e for e in core.S.queue if e[0] not in group]
            for a in group:
                a.ticket = None
                core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="found", ranked=lad,
                                                              found=len(group), pick={"ranked": lad})})
            try:
                ranked_start(group, lad, why, entries)
            except core.Fail as f:
                core.log(f"ranked {lad}: not started: {f.message}")
                for a in group:
                    a.race = None
                    core.S.push(a, "queue.status", {"queue": dict(matchmaking.queue_json(a), state="idle")})


# ---- the reads: the profile's ranks, the ladder (RANKED.md 6.2) ----

def placement_need(db, aid, p, row):
    """The placement matches a rider needs on ROW's ladder in its season (RANKED.md 3.3): the season's placement, or
    its placement_reset for a rider placed in the season it carried from (round R5A: shared with the profile's
    recent matches)."""
    if row["carried_from"]:
        c = db.execute("SELECT placed FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                       (aid, row["ladder"], row["carried_from"])).fetchone()
        if c is not None and c[0]:
            return p["placement_reset"]
    return p["placement"]


def ranked_season_row(db, season=None):
    """The season SEASON (None: the open one); 404 for an unknown id."""
    if season:
        srow = db.execute("SELECT * FROM seasons WHERE id = ?", (season,)).fetchone()
        if srow is None:
            raise core.Fail(404, "not_found", "No such season.")
        return srow
    return db.execute("SELECT * FROM seasons WHERE ended_at IS NULL ORDER BY started_at DESC LIMIT 1").fetchone()


def ranked_season_json(db, srow):
    counts = {r[0]: r[1] for r in db.execute("SELECT ladder, COUNT(*) FROM ratings WHERE season = ? AND placed = 1 "
                                             "GROUP BY ladder", (srow["id"],))}
    return {"id": srow["id"], "label": srow["label"], "current": srow["ended_at"] is None,
            "riders": {lad: counts.get(lad, 0) for lad in ranked_rating.LADDERS}}  # (round UR: no level gate, 19.4)


def ranked_champions(db, lad, srow, p, hidden=frozenset()):
    """The season's Champions on LAD past the gate, by RP (their numbers: #1, #2 ...), leaving out HIDDEN (banned or
    deleted accounts). @return [account id]"""
    rows = db.execute("SELECT * FROM ratings WHERE season = ? AND ladder = ? AND placed = 1 AND rp >= ? ORDER BY rp "
                      "DESC, peak_at, account_id", (srow["id"], lad, p["champion_rp"])).fetchall()
    return [r["account_id"] for r in rows if r["account_id"] not in hidden and ranked_rating.gate_open(r, p)]


def ranked_ladder_state(db, aid, lad, srow, level, hidden=frozenset()):
    """One ladder's block of the profile (RANKED.md 6.2): state unranked (no match this season), placement or ranked
    (round UR, 19.4: no level gate, no locked state), the rank's fields null until placed; champion_gate while the RP
    is at Champion's and the gate closed (the label then Diamond III)."""
    srow = srow if srow is not None else ranked_season_row(db)
    out = {"state": "unranked", "placement": None, "matches": 0, "wins": 0,
           "tier": None, "division": None, "label": None, "rp": None, "in_division": None, "champion_place": None,
           "champion_gate": None, "peak": None}
    if srow is None:
        return out
    p = ranked_rating.season_params(srow["params"], lad)
    r = db.execute("SELECT * FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                   (aid, lad, srow["id"])).fetchone()
    if r is None or (r["matches"] == 0 and not r["placed"]):
        return out
    need = placement_need(db, aid, p, {"ladder": lad, "carried_from": srow["carried_from"]})
    out.update(matches=r["matches"], wins=r["wins"], placement={"played": min(r["matches"], need), "of": need})
    if not r["placed"]:
        out["state"] = "placement"
        return out
    g = ranked_rating.gate_open(r, p)
    rp = r["rp"]
    champ = rp >= p["champion_rp"] and g
    lab = ranked_rating.rank_label(rp, p, g)
    out.update(state="ranked", label=lab, rp=rp, tier="champion" if champ else lab.split()[0].lower(),
               division=None if champ else ("I", "II", "III").index(lab.split()[1]) + 1,   # (LM: III the best)
               in_division=rp - p["champion_rp"] if champ else 100 if rp >= p["champion_rp"] else rp % 100)
    if champ:
        ch = ranked_champions(db, lad, srow, p, hidden)
        out["champion_place"] = ch.index(aid) + 1 if aid in ch else None
    elif rp >= p["champion_rp"]:
        out["champion_gate"] = {"opponents": r["opponents"], "of": p["gate_opponents"], "matches": r["matches"],
                                "matches_of": p["gate_matches"]}
    if r["peak_rp"] is not None:
        out["peak"] = {"label": ranked_rating.rank_label(r["peak_rp"], p, g), "rp": r["peak_rp"],
                       "at": records.iso(r["peak_at"])}
    return out


def ranked_block(db, acc, level, season):
    """The profile's ranks (RANKED.md 6.2): the season (the open one, or SEASON), each ladder's block
    (ranked_ladder_state) and the season history (every season the rider has a rating in: the final rank of a closed
    one, the peak). A banned rider: null. Under RECORDS.mu (the caller's)."""
    if acc.banned:
        return None
    srow = ranked_season_row(db, season)
    sj = ranked_season_json(db, srow) if srow is not None else None
    hidden = frozenset(a.id for a in list(core.S.accounts.values()) if a.banned)
    out = {"season": sj, "seasons": []}
    for lad in ranked_rating.LADDERS:
        out[lad] = ranked_ladder_state(db, acc.id, lad, srow, level, hidden)
    mine = {}
    for r in db.execute("SELECT * FROM ratings WHERE account_id = ?", (acc.id,)):
        mine[(r["season"], r["ladder"])] = r
    for s in db.execute("SELECT * FROM seasons ORDER BY started_at"):
        if s["ended_at"] is not None and not any((s["id"], lad) in mine for lad in ranked_rating.LADDERS) and (
                srow is None or s["id"] != srow["id"]):
            continue
        item = {"id": s["id"], "label": s["label"], "current": s["ended_at"] is None}
        for lad in ranked_rating.LADDERS:
            r, p = mine.get((s["id"], lad)), ranked_rating.season_params(s["params"], lad)
            g = r is not None and ranked_rating.gate_open(r, p)
            item[lad] = {"final": ranked_rating.rank_label(r["rp"], p, g) if r is not None and r["placed"]
                         and s["ended_at"]
                         is not None else None,
                         "peak": ranked_rating.rank_label(r["peak_rp"], p, g) if r is not None
                         and r["peak_rp"] is not None else None}
        out["seasons"].append(item)
    return out


def ranked_ladder_json(ladder, season=None, viewer=None, page=1, limit=50, around=None):
    """GET /v1/ranked/{ladder} and its internal mirror (RANKED.md 6.2): the season's placed riders by RP, Champion
    first and numbered (a rider at Champion's RP behind a closed gate listed as Diamond III, below them); banned and
    deleted accounts left out; VIEWER's row `you`; AROUND (an account id) its row with two above and two below; `few`
    under 10 placed riders ("ranks among N riders"); round R4: `seasons`, every season oldest first (the website's
    season chips). Never an account id. Round UR: v2's showoff (round LM: and 0.9.0's trick) reads the freestyle
    ladder (one release)."""
    ladder = ranked_rating.LADDER_ALIAS.get(ladder, ladder)
    if ladder not in ranked_rating.LADDERS:
        raise core.Fail(404, "not_found", "No such ladder.")
    with core.LOCK:
        names = {a.id: a.name for a in list(core.S.accounts.values()) if not a.banned}
    with records.RECORDS.mu:
        db = records.RECORDS.db
        srow = ranked_season_row(db, season)
        if srow is None:
            raise core.Fail(404, "not_found", "No ranked season.")
        p = ranked_rating.season_params(srow["params"], ladder)
        sj = ranked_season_json(db, srow)
        seasons = [{"id": s["id"], "label": s["label"], "current": s["ended_at"] is None}
                   for s in db.execute("SELECT id, label, ended_at FROM seasons ORDER BY started_at")]
        rows = [r for r in db.execute("SELECT * FROM ratings WHERE season = ? AND ladder = ? AND placed = 1",
                                      (srow["id"], ladder)) if r["account_id"] in names]
    shown = [(r, ranked_rating.gate_open(r, p)) for r in rows]
    shown.sort(key=lambda x: (-(x[0]["rp"] if x[1] or x[0]["rp"] < p["champion_rp"] else p["champion_rp"] - 1),
                              -x[0]["rp"], x[0]["peak_at"] or 0, x[0]["account_id"]))
    out_rows, champ = [], 0
    for k, (r, g) in enumerate(shown):
        lab = ranked_rating.rank_label(r["rp"], p, g)
        champ += lab == "Champion"
        out_rows.append({"place": k + 1, "name": names[r["account_id"]], "deleted": False,
                         "label": f"Champion #{champ}" if lab == "Champion" else lab, "rp": r["rp"],
                         "matches": r["matches"], "wins": r["wins"], "you": r["account_id"] == viewer})
    ids = [r["account_id"] for r, _ in shown]
    first = (page - 1) * limit
    out = {"ladder": ladder, "season": sj, "total": len(out_rows), "page": page, "limit": limit,
           "rows": [], "few": len(out_rows) < ranked_rating.RANKED_FEW, "around": None,
           "seasons": seasons}
    look = lambda a, b: [dict(x, look=achievement_store.look_of(i)) for x, i in zip(out_rows[a:b], ids[a:b])]
    out["rows"] = look(first, first + limit)
    if around is not None:
        k = ids.index(around) if around in ids else None
        out["around"] = [] if k is None else look(max(0, k - 2), k + 3)
    return out


def ranked_paging(arg):
    try:
        page, limit = int(arg("page", "1") or 1), int(arg("limit", "50") or 50)
    except ValueError:
        raise core.Fail(400, "bad_request", "page and limit: numbers.")
    if page < 1 or not 1 <= limit <= 100:
        raise core.Fail(400, "bad_request", "page from 1, limit 1-100.")
    return page, limit


# ---- moderation: void, replay, repeats (RANKED.md 7.5) ----

def ranked_void(run_key, account, actor, reason, undo=False):
    """Voids a match (ACCOUNT 0: no rating and no XP for anyone in it; ACCOUNT N: that rider's XP only), or undoes
    a void (UNDO: undone_at), logged in mod_log with ACTOR and REASON: the XP events' `voided` again for that race, the
    riders' levels and unlocks derived again, and a replay of the race's ladder season (a whole ranked match). Under
    LOCK (the caller's). @return ({void}, changed, the season replayed or None); 404 for an unknown race."""
    rec, now = records.RECORDS, time.time()
    kind = "xp" if account else "match"
    with rec.mu:
        db = rec.db
        race = db.execute("SELECT * FROM races WHERE run_key = ?", (run_key,)).fetchone()
        if race is None:
            raise core.Fail(404, "not_found", "No such event.")
        old = db.execute("SELECT * FROM voids WHERE run_key = ? AND account_id = ? AND kind = ?",
                         (run_key, account, kind)).fetchone()
    active = old is not None and old["undone_at"] is None
    changed = active if undo else not active
    season = None
    if changed:
        with rec.mu, rec.tx():
            db = rec.db
            if undo:
                db.execute("UPDATE voids SET undone_at = ? WHERE run_key = ? AND account_id = ? AND kind = ?",
                           (now, run_key, account, kind))
            else:
                db.execute("INSERT OR REPLACE INTO voids VALUES (?, ?, ?, ?, ?, ?, NULL)",
                           (run_key, account, kind, now, actor, reason))
            db.execute("INSERT INTO mod_log (at, actor, action, target, reason, runs) VALUES (?, ?, ?, ?, ?, 0)",
                       (now, actor, "unvoid" if undo else "void", run_key + (f" account {account}" if account
                                                                              else ""), reason))
            whole, one = levels.xp_voids(db)
            aids = {r[0] for r in db.execute("SELECT DISTINCT account_id FROM xp_events WHERE run_key = ?",
                                             (run_key,))}
            for aid in aids:
                db.execute("UPDATE xp_events SET voided = ? WHERE run_key = ? AND account_id = ?",
                           (int(run_key in whole or (run_key, aid) in one), run_key, aid))
            # round ACHUB: the event's achievements too, of everyone in it (an event may pay no XP and still count)
            aids |= {r[0] for r in db.execute("SELECT account_id FROM race_riders WHERE run_key = ? AND account_id IS "
                                              "NOT NULL", (run_key,))} & set(core.S.accounts)
            for aid in sorted(aids):
                if aid in core.S.accounts:
                    achievement_store.rederive(db, aid, now)
                levels.level_write(db, aid, now, live=False)
        if kind == "match" and race["ranked"] and race["season"]:
            season = race["season"]
            ranked_rating.ranked_replay(rec, season, say=lambda s: None)
        ranked_mem_load()
        core.log(f"ranked: {'unvoid' if undo else 'void'} {run_key}" + (f" (account {account}'s XP)" if account else "")
                 + f" by {actor}: {reason}" + (f"; season {season} replayed" if season else ""))
    with rec.mu:
        v = rec.db.execute("SELECT * FROM voids WHERE run_key = ? AND account_id = ? AND kind = ?",
                           (run_key, account, kind)).fetchone()
    vj = None if v is None else {"run_key": v["run_key"], "account": v["account_id"] or None, "kind": v["kind"],
                                 "at": records.iso(v["at"]), "actor": v["actor"], "reason": v["reason"],
                                 "undone_at": records.iso(v["undone_at"])}
    return vj, changed, season


def ranked_repeats(n=RANKED_REPEATS, season=None):
    """`ranked repeats [N]` (RANKED.md 3.6, 7.5): the groups (the same rated riders) whose rated matches ended in the
    same order N or more times in a row in the season, a list to look at. @return [(ladder, [account ids in order],
    longest run, its last match's time)]"""
    out = []
    with records.RECORDS.mu:
        db = records.RECORDS.db
        srow = ranked_season_row(db, season)
        if srow is None:
            return out
        voided = ranked_rating.ranked_voided(db)
        runs = {}
        for kind, r in ranked_rating.ranked_inputs(db, srow["id"]):
            if kind != "match" or r["run_key"] in voided:
                continue
            riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (r["run_key"],)).fetchall()
            heats = db.execute("SELECT * FROM race_heats WHERE run_key = ?", (r["run_key"],)).fetchall()
            for _, order in ranked_rating.ranked_results(r, riders, heats):  # (round UR: each heat of a series)
                key = (r["ranked"], frozenset(o[0] for o in order))
                seq = tuple(sorted((o[2], o[0]) for o in order))
                cur = runs.get(key)
                if cur is not None and cur[0] == seq:
                    runs[key] = (seq, cur[1] + 1, max(cur[2], cur[1] + 1), r["ended_at"])
                else:
                    runs[key] = (seq, 1, max(1, cur[2] if cur else 1), r["ended_at"])
    for (lad, _), (seq, _, best, at) in sorted(runs.items(), key=lambda kv: (kv[0][0], -kv[1][2])):
        if best >= n:
            out.append((lad, [a for _, a in seq], best, at))
    return out
