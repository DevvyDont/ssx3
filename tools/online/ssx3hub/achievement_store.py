"""The achievements as stored, paid and served: the earned steps with their XP and rewards, the history, voids, and what
the game and the website get (ACHIEVEMENTS.md (private notes), HUB.md 96). The rules: achievements.py.
"""
import json
import time

from . import achievement_list, achievements, core, levels, records, social


# ---- how it works ----
# achievements.json (achievement_list.py) is the list: names, texts, steps, signs, rewards and the fixed lists (boards,
# times, scores, drops). The hub sends ids and numbers only; the game's and the website's tables are made from it.
#
# An event adds FACTS to each of its riders (run_facts: "one more podium", "this board", "3 s in the air"); a rider's
# facts summed up are its AGG (table ach_state), and the rules read that. So after an event only its own facts are
# worked out, and only the rules reading a fact that changed are asked. The same facts from every recorded event in
# turn (derive) give the same: the first start's history, a void, a removed run and --xp-rebuild. `sig` counts what the
# AGG holds: one that doesn't fit (events an older hub recorded) is worked out again.
#
# Rules on the career read the career itself. A step earned is a row of ach_steps and stays one: a career wiped for a
# new season takes nothing back. What events gave is worked out again after a void and goes with it; what the career
# gave goes only when a moderator sets that career back (career_set_back). Each step pays its sign's XP once: an
# xp_events row with reason 'achievement' and run_key 'ach:ID:STEP', beside its ach_steps row in one transaction.
#
# Earned in the ride (round ACLIVE, HUB.md 98): achievement_live.py reads a ride's counters as its server writes them.
# When they reach a step, what the ride has given by then goes into ach_live with it, for good: the rest of the event
# adds only what comes on top (achievements.beyond), and a quit, a lost line or a stopped hub takes none of it back.
# Only a void, or the event's run removed, does.
#
# Tables (records.Records.SCHEMA_5): ach_steps, ach_state, ach_feats (the [feat] counters of each event's log),
# ach_friends (events ridden with a friend), ach_legacy (titles of before, kept by who had them).

RULES_VERSION = 1                       # raised when a rule changes: every rider's AGG is worked out again
REASON = "achievement"                  # xp_events.reason and .source
BANNER_DB = "ach-banner"                # an achievement's banner in `unlocks` ("banner" there is a number, and a hub
                                        # of 0.10.6 reads it as one); the API says "banner"
KINDS = ("title", "frame", "banner", BANNER_DB, "trail", "nameplate", "mark", "card")     # a toast's order
LOOK_KINDS = ("trail", "nameplate", "mark", "card")     # the prefs beside title, frame and the banner
SHOWN_MAX = 3
HISTORY_SEEN = {"history": 1, "seen": 0}
LIST, ACH, SPECIAL = achievement_list.LIST, achievement_list.ACH, achievement_list.SPECIAL
LISTS = achievement_list.LISTS
BARS = ("main", "tricky", "ssx")
# titles from before the list that are an achievement's now: who had one keeps it (ACHIEVEMENTS.md 7)
OLD_TITLES = ("century", "thousand-club", "podium-regular", "freerider", "mountain-guide", "collector", "peak-to-peak",
              "jam-session")


# ---- working them out ----

def run_sig(db, aid):
    """What an AGG of AID holds: its events that ended (and career rides with counters), the voids on them, the runs
    removed, what was earned in a ride (ach_live): "N|V|R|L"."""
    n = db.execute("SELECT COUNT(*) FROM race_riders rr JOIN races r ON r.run_key = rr.run_key WHERE rr.account_id = ? "
                   "AND r.outcome IN ('finished', 'ended')", (aid,)).fetchone()[0]
    n += db.execute("SELECT COUNT(DISTINCT run_key) FROM ach_feats WHERE account_id = ? AND ride IS NOT NULL",
                    (aid,)).fetchone()[0]
    v = db.execute("SELECT COUNT(*) FROM voids v WHERE undone_at IS NULL AND account_id IN (0, ?) AND EXISTS (SELECT 1 "
                   "FROM race_riders rr WHERE rr.run_key = v.run_key AND rr.account_id = ?)", (aid, aid)).fetchone()[0]
    r = db.execute("SELECT COUNT(*) FROM runs WHERE account_id = ? AND removed_at IS NOT NULL", (aid,)).fetchone()[0]
    live = db.execute("SELECT COUNT(*) FROM ach_live WHERE account_id = ?", (aid,)).fetchone()[0]
    return f"{n}|{v}|{r}" + (f"|{live}" if live else "")    # (none: as 0.10.7 writes it)


def feats_of(rows):
    return {f["heat"]: json.loads(f["data"]) for f in rows}


def ride_facts(row):
    """The facts of a career ride outside an event (ach_feats rows with `ride`, its "ride|bot|idle" ms)."""
    feats = feats_of(row)
    way = feats.pop(0, {})
    ride = [int(x) for x in row[0]["ride"].split("|")]
    if not achievements.hands_on(dict(zip(("ride_ms", "bot_ms", "idle_ms"), ride)), feats):
        return []
    return achievements.counter_facts(feats) + [("max", "long", way.get("long", 0))]


def live_rows(db, aid, run_key=None):
    """What AID's rides had given when a step was earned in them, {run_key: [(when, facts)]}, the oldest first."""
    out = {}
    for r in db.execute("SELECT run_key, at, facts FROM ach_live WHERE account_id = ? AND (? IS NULL OR run_key = ?) "
                        "ORDER BY n", (aid, run_key, run_key)):
        out.setdefault(r["run_key"], []).append((r["at"], json.loads(r["facts"])))
    return out


def history(db, aid):
    """AID's recorded events in the order they ended, as [(when, facts)], what was earned in the ride at its own time;
    voided ones left out."""
    whole, one = levels.xp_voids(db)
    live = {k: v for k, v in live_rows(db, aid).items() if k not in whole and (k, aid) not in one}
    mine = "(SELECT run_key FROM race_riders WHERE account_id = ?)"
    by = {}
    for table in ("race_riders", "race_heats"):
        by[table] = {}
        for r in db.execute(f"SELECT * FROM {table} WHERE run_key IN {mine}", (aid,)):
            by[table].setdefault(r["run_key"], []).append(r)
    feats = {}
    for r in db.execute("SELECT * FROM ach_feats WHERE account_id = ?", (aid,)):
        feats.setdefault(r["run_key"], []).append(r)
    friends = {r[0] for r in db.execute("SELECT run_key FROM ach_friends WHERE account_id = ?", (aid,))}
    removed = {r[0] for r in db.execute("SELECT run_key FROM runs WHERE account_id = ? AND removed_at IS NOT NULL",
                                        (aid,))}
    out = []

    def add(at, k, facts):
        had = []
        for t, f in live.pop(k, []):
            out.append((t, k, achievements.beyond(f, had)))
            had = f
        out.append((at, k, achievements.beyond(facts, had)))
    for race in db.execute(f"SELECT * FROM races WHERE run_key IN {mine}", (aid,)).fetchall():
        k = race["run_key"]
        if k in whole or (k, aid) in one:
            continue
        if k in removed:
            live.pop(k, None)
        add(race["ended_at"] or race["started_at"] or 0, k,
            achievements.run_facts(race, aid, by["race_riders"][k], by["race_heats"].get(k, []),
                                   feats_of(feats.get(k, [])), k in friends, k in removed))
    for k, rows in feats.items():
        if rows[0]["ride"] is not None:
            add(rows[0]["at"], k, ride_facts(rows))
    for k in list(live):                        # (still under way, or its end never recorded)
        add(live[k][-1][0], k, [])
    return [(at, facts) for at, _, facts in sorted(out, key=lambda x: x[:2])]


def derive(db, aid):
    """AID's AGG and the steps its events give, from every recorded event. @return (agg, {(id, step): when})"""
    agg, got, have = {}, {}, {}
    c = achievements.Ctx(db, aid, agg)
    for at, facts in history(db, aid):
        for a in {a for k in achievements.apply(agg, facts) for a in achievements.READERS.get(k, ())}:
            done = achievements.progress(c, a)[0]
            for s in range(have.get(a, 0) + 1, done + 1):
                got[(a, s)] = at
            have[a] = max(done, have.get(a, 0))
    return agg, got


def state_write(db, aid, agg, sig, now):
    db.execute("INSERT OR REPLACE INTO ach_state (account_id, agg, sig, rules, updated_at) VALUES (?, ?, ?, ?, ?)",
               (aid, json.dumps(agg, sort_keys=True, separators=(",", ":")), sig, RULES_VERSION, now))


def state_of(db, aid):
    """AID's stored AGG, or the one worked out now (an account not seen yet: nothing is written)."""
    r = db.execute("SELECT agg FROM ach_state WHERE account_id = ?", (aid,)).fetchone()
    return json.loads(r[0]) if r else derive(db, aid)[0]


def steps_of(db, aid):
    """AID's earned steps, {(id, step): when}."""
    return {(r["id"], r["step"]): r["at"] for r in db.execute("SELECT id, step, at FROM ach_steps WHERE account_id = ?",
                                                              (aid,))}


def step_put(db, aid, key, at, history=0, seen=0):
    xp = achievement_list.step_xp(*key)
    db.execute("INSERT INTO ach_steps (account_id, id, step, at, xp, history, seen) VALUES (?, ?, ?, ?, ?, ?, ?)",
               (aid, *key, at, xp, history, seen))
    xp_put(db, aid, key, at, xp)


def xp_key(key):
    return f"ach:{key[0]}:{key[1]}"


def xp_put(db, aid, key, at, xp):
    if xp:
        levels.xp_insert(db, [{"account_id": aid, "run_key": xp_key(key), "heat": None, "reason": REASON, "xp": xp,
                               "source": REASON, "at": at}])


def step_drop(db, aid, key):
    db.execute("DELETE FROM ach_steps WHERE account_id = ? AND id = ? AND step = ?", (aid, *key))
    db.execute("DELETE FROM xp_events WHERE account_id = ? AND run_key = ? AND source = ?", (aid, xp_key(key), REASON))


def complete(have, bar):
    return all((a["id"], s + 1) in have for a in ACH.values() if a["bar"] == bar for s in range(len(a["steps"])))


def last_chair(db, aid, at, **how):
    """The 100 %: its row in when the last step is, out when one went."""
    have, key = steps_of(db, aid), ("last-chair", 1)
    if complete(have, "main") != (key in have):
        if key in have:
            step_drop(db, aid, key)
        else:
            step_put(db, aid, key, at, **how)


def check(db, aid, agg, ids, at, career=False, **how):
    """The achievements IDS of AID against what is stored: new steps in, at AT. CAREER: the career to read, not the
    stored one. @return them, [(id, step)]"""
    have, c, new = steps_of(db, aid), achievements.Ctx(db, aid, agg, career), []
    for a in ids:
        for s in range(1, achievements.progress(c, a)[0] + 1):
            if (a, s) not in have:
                step_put(db, aid, (a, s), at, **how)
                new.append((a, s))
    if new:
        last_chair(db, aid, at, **how)
    return new


def rederive(db, aid, now, history=0, seen=1):
    """AID's AGG from every recorded event again, the steps of its events to match (the kept ones stay). In the
    caller's transaction, before levels.level_write. Steps that come back after an undone void are not news (SEEN).
    @return whether a step came or went"""
    agg, got = derive(db, aid)
    stored = steps_of(db, aid)
    have = {k for k in stored if k[0] in achievements.RULES and k[0] not in achievements.KEPT}
    for k in sorted(have - set(got)):
        step_drop(db, aid, k)
    told = {at for rows in live_rows(db, aid).values() for at, _ in rows}     # (its game was told in the ride)
    for k in sorted(set(got) - have, key=lambda k: (got[k], k)):
        step_put(db, aid, k, got[k], history, int(seen or got[k] in told))
    for k in have & set(got):                   # (earned by another event now: its date)
        if stored[k] != got[k]:
            db.execute("UPDATE ach_steps SET at = ? WHERE account_id = ? AND id = ? AND step = ?", (got[k], aid, *k))
            db.execute("UPDATE xp_events SET at = ? WHERE account_id = ? AND run_key = ? AND source = ?",
                       (got[k], aid, xp_key(k), REASON))
    state_write(db, aid, agg, run_sig(db, aid), now)
    changed = have != set(got)
    if changed:
        last_chair(db, aid, max(got.values(), default=now), history=history, seen=seen)
    return changed


def ride_done(db, run_key, aid, at, now, facts):
    """An event or a career ride of AID, RUN_KEY, has just been recorded: its FACTS (a function: asked only when needed)
    onto the AGG, less what was earned in the ride already, in the caller's transaction. Once: a ride the AGG holds
    already adds nothing. @return the new steps"""
    row = db.execute("SELECT agg, sig, rules FROM ach_state WHERE account_id = ?", (aid,)).fetchone()
    sig = run_sig(db, aid)
    if row is not None and row["sig"] == sig and row["rules"] == RULES_VERSION:
        return []
    n, rest = (row["sig"] if row is not None else "0|0|0").split("|", 1)
    if row is not None and row["rules"] != RULES_VERSION or sig != f"{int(n) + 1}|{rest}":
        before = steps_of(db, aid)
        rederive(db, aid, now, seen=0)
        return [k for k in steps_of(db, aid) if k not in before and k[0] in ACH]
    agg = json.loads(row["agg"]) if row is not None else {}
    had = live_rows(db, aid, run_key).get(run_key)
    changed = achievements.apply(agg, achievements.beyond(facts(), had[-1][1] if had else []))
    state_write(db, aid, agg, sig, now)
    return check(db, aid, agg, [a for a in ACH if achievements.RULES[a][1] & changed], at)


def run_done(db, race, aid, riders, heats, now):
    """The event RACE has just been recorded (levels.xp_award). @return AID's new steps"""
    key = race["run_key"]

    def facts():
        whole, one = levels.xp_voids(db)
        if key in whole or (key, aid) in one:
            return []
        feats = db.execute("SELECT * FROM ach_feats WHERE run_key = ? AND account_id = ?", (key, aid)).fetchall()
        friend = db.execute("SELECT 1 FROM ach_friends WHERE run_key = ? AND account_id = ?", (key, aid)).fetchone()
        return achievements.run_facts(race, aid, riders, heats, feats_of(feats), friend is not None)
    return ride_done(db, key, aid, race["ended_at"] or now, now, facts)


def rewards(db, aid):
    """The unlocks AID's steps give, {(kind, id)} as the `unlocks` table has them: each step's rewards, a finished
    bar's title, the 100 %'s; and the titles from before the list that AID had and still earns by their own rule."""
    have, out = steps_of(db, aid), []
    for a in ACH.values():
        for s, st in enumerate(a["steps"], 1):
            if (a["id"], s) in have:
                out += st.get("rewards", [])
    bars = [b for b in ("tricky", "ssx") if complete(have, b)]
    for b in bars + (["both"] if len(bars) == 2 else []):
        out += LIST["bar_titles"][b]
    if ("last-chair", 1) in have:
        out += SPECIAL["last-chair"]["rewards"]
    out = {(BANNER_DB if r["kind"] == "banner" else r["kind"], r["id"]) for r in out}
    old = [r[0] for r in db.execute("SELECT id FROM ach_legacy WHERE account_id = ?", (aid,))]
    if old:
        agg = state_of(db, aid)
        n = lambda k: agg.get(k) or 0           # noqa: E731
        boards = set(agg.get("o-boards") or [])
        ok = {"century": n("o-events") >= 100, "thousand-club": n("o-events") >= 1000, "collector": True,
              "podium-regular": n("o-podiums") >= 50, "freerider": n("o-freeride") >= 600 * 60000,
              "mountain-guide": set(LISTS["boards"]) <= boards, "peak-to-peak": "peakrace-ebc3" in boards,
              "jam-session": n("o-jams") >= 50}
        out |= {("title", t) for t in old if ok.get(t)}
    return out


# ---- the counters and friends of an event ----

def feats_put(db, run_key, text, slots, now, ride=False):
    """The counters in an event's log TEXT into ach_feats, in the caller's transaction. SLOTS: the accounts by slot.
    RIDE: a career ride outside an event, which has no race row (its riding times go along)."""
    feats, times = achievements.feat_lines(text), levels.ride_lines(text)
    ticks = [int(t) for _, t, _ in levels.RIDE_RE.findall(text)] \
        + [int(t) for _, _, t, _ in achievements.WAY_RE.findall(text)]
    ways = achievements.way_lines(text, max(ticks, default=None))
    for slot, aid in enumerate(slots):
        rows = {h: v[slot] for h, v in feats.items() if slot in v and h > 0}
        if slot in ways:
            rows[0] = ways[slot]
        spent = [v[slot] for v in times.values() if slot in v]
        total = "|".join(str(sum(t[k] for t in spent)) for k in range(3)) if ride else None
        for h, d in rows.items():
            db.execute("INSERT OR REPLACE INTO ach_feats (run_key, heat, account_id, at, ride, data) VALUES "
                       "(?, ?, ?, ?, ?, ?)", (run_key, h, aid, now, total, json.dumps(d, sort_keys=True)))


def friends_put(db, run_key, aids):
    """Which of AIDS, the riders of an event, rode it with a friend."""
    for a in aids:
        if any(b in core.S.friends.get(a, ()) for b in aids if b != a):
            db.execute("INSERT OR IGNORE INTO ach_friends VALUES (?, ?)", (run_key, a))


def event_log(rec, run_key, text, aids):
    """An event's log read before its XP (levels.xp_award): the counters, and who rode with a friend. Never raises."""
    try:
        with rec.mu, rec.tx():
            feats_put(rec.db, run_key, text, aids, time.time())
            friends_put(rec.db, run_key, aids)
    except Exception as e:                      # (the XP goes on without them)
        core.log(f"achievements: {run_key}: {type(e).__name__}: {e}")


# ---- earned in the ride (round ACLIVE) ----

LIVE_XP = {}        # (run_key, account id) -> [level before, unlocks]: a ride's steps' own, for its results (live_xp)


def live_base(rec, aid):
    """What AID has as a ride begins, to hold its counters against without the file: (agg, steps)."""
    with rec.mu:
        return state_of(rec.db, aid), set(steps_of(rec.db, aid))


def live_new(agg, have, facts, before):
    """The steps FACTS would give a rider with AGG and HAVE, where BEFORE of the same ride is in AGG already."""
    agg = dict(agg)                             # (apply replaces a value, it never changes one)
    changed = achievements.apply(agg, achievements.beyond(facts, before))
    c = achievements.Ctx(None, None, agg)
    return [(a, s) for a in {a for k in changed for a in achievements.READERS.get(k, ())}
            for s in range(1, achievements.progress(c, a)[0] + 1) if (a, s) not in have]


def live_bank(rec, run_key, aid, facts):
    """FACTS, what ride RUN_KEY has given AID by now, for good, if they earn a step: the row, the steps, their XP and
    rewards, in one transaction. @return the new steps"""
    with rec.mu, rec.tx():
        db, now = rec.db, time.time()
        whole, one = levels.xp_voids(db)
        if run_key in whole or (run_key, aid) in one:
            return []
        row = db.execute("SELECT sig, rules FROM ach_state WHERE account_id = ?", (aid,)).fetchone()
        if row is None or row["rules"] != RULES_VERSION or row["sig"] != run_sig(db, aid):
            rederive(db, aid, now, seen=0)
        agg, had = state_of(db, aid), live_rows(db, aid, run_key).get(run_key)
        had = had[-1][1] if had else []
        if not live_new(agg, steps_of(db, aid), facts, had):
            return []
        changed = achievements.apply(agg, achievements.beyond(facts, had))
        db.execute("INSERT INTO ach_live (run_key, account_id, at, facts) VALUES (?, ?, ?, ?)",
                   (run_key, aid, now, json.dumps(facts)))
        state_write(db, aid, agg, run_sig(db, aid), now)
        new = check(db, aid, agg, [a for a in ACH if achievements.RULES[a][1] & changed], now)
        live_level(db, run_key, aid, now)
    return new


def live_level(db, run_key, aid, now):
    """The level and the unlocks after a step earned in ride RUN_KEY, kept for its results."""
    _, before, _, new = levels.level_write(db, aid, now)
    kept = LIVE_XP.setdefault((run_key, aid), [before, []])
    kept[1] += new


def live_xp(run_key, aid):
    """(AID's level before the steps earned in ride RUN_KEY, their unlocks), once; None without any."""
    return LIVE_XP.pop((run_key, aid), None)


def career_live(rec, aid, summary, records_):
    """AID's career as the world it rides now has it (SUMMARY, RECORDS_: not stored yet, and the ride may still lose
    it): the steps it earns. They are the career's, which stay (KEPT). @return the new steps"""
    with rec.mu:
        career = achievements.career_read(rec.db, summary, records_[achievements.AWARDS_AT:achievements.AWARDS_AT + 4])
        have, c = steps_of(rec.db, aid), achievements.Ctx(rec.db, aid, {}, career)
        ids = achievements.READERS["career"]
        if all(n == 0 or (a, n) in have for a, n in ((a, achievements.progress(c, a)[0]) for a in ids)):
            return []
        with rec.tx():
            now = time.time()
            new = check(rec.db, aid, {}, ids, now, career)
            levels.level_write(rec.db, aid, now)
    return new


# ---- what gives steps outside an event ----

def source_changed(key, aids):
    """What the rules on KEY ("career", "replays") read has changed for AIDS: those rules again, with the level and
    the unlocks they change; the game hears of new steps. Nothing is written when there are none. Never raises."""
    rec = records.RECORDS
    if rec is None or getattr(rec, "readonly", False):
        return
    for aid in aids:
        new = []
        try:
            with rec.mu:
                have, c = steps_of(rec.db, aid), achievements.Ctx(rec.db, aid, {})
                reached = {a: achievements.progress(c, a)[0] for a in achievements.READERS[key]}
                if aid in core.S.accounts and any(n and (a, n) not in have for a, n in reached.items()):
                    with rec.tx():
                        now = time.time()
                        new = check(rec.db, aid, {}, achievements.READERS[key], now)
                        levels.level_write(rec.db, aid, now)
            earned_log(aid, new)
            news(core.S.accounts.get(aid))
        except Exception as e:                  # (never stops a career or a save)
            core.log(f"achievements: account {aid}: {type(e).__name__}: {e}")


def career_ride(rec, run_key, text, aids):
    """A career ride outside an event is over (career_sessions): its counters. Never raises."""
    try:
        if not achievements.FEAT_RE.search(text) and not achievements.WAY_RE.search(text):
            return
        new = {}
        with rec.mu, rec.tx():
            now = time.time()
            feats_put(rec.db, run_key, text, aids, now, ride=True)
            for aid in aids:
                rows = rec.db.execute("SELECT * FROM ach_feats WHERE run_key = ? AND account_id = ?",
                                      (run_key, aid)).fetchall()
                new[aid] = ride_done(rec.db, run_key, aid, now, now, lambda: ride_facts(rows)) if rows else []
                if new[aid]:
                    levels.level_write(rec.db, aid, now)
        for aid, steps in new.items():
            earned_log(aid, steps)
            news(core.S.accounts.get(aid))
    except Exception as e:                      # (never stops a session)
        core.log(f"achievements: {run_key}: {type(e).__name__}: {e}")


def career_set_back(rec, aid, at):
    """A moderator set AID's career back to how it was at AT: what the career gave after that goes, unless the career
    as it is now still has it. @return the steps gone"""
    with rec.mu, rec.tx():
        ids = achievements.READERS["career"]
        late = [k for k, t in steps_of(rec.db, aid).items() if k[0] in ids and t > at]
        c = achievements.Ctx(rec.db, aid, state_of(rec.db, aid))
        gone = [k for k in late if k[1] > achievements.progress(c, k[0])[0]]
        for k in gone:
            step_drop(rec.db, aid, k)
        if gone:
            last_chair(rec.db, aid, time.time())
            levels.level_write(rec.db, aid, time.time(), live=False)
    return sorted(gone)


# ---- the start ----

def friends_history(db, aid):
    """AID's recorded events with someone who was a friend by then and still is."""
    friends = core.S.friends.get(aid) or {}
    for b, since in friends.items():
        db.execute("INSERT OR IGNORE INTO ach_friends SELECT r.run_key, ? FROM races r JOIN race_riders x ON "
                   "x.run_key = r.run_key AND x.account_id = ? JOIN race_riders y ON y.run_key = r.run_key AND "
                   "y.account_id = ? "
                   "WHERE r.started_at >= ?", (aid, aid, b, since))


def catch_up(db, aid, now):
    """AID at the hub's start: its history the first time (or after events an older hub recorded), the career and the
    replays as they are, the XP rows and unlocks of its steps when an older hub dropped them, the titles it has from
    before the list. Nothing is written when all of it is there. @return (new steps, whether anything changed)"""
    row = db.execute("SELECT sig, rules FROM ach_state WHERE account_id = ?", (aid,)).fetchone()
    first, before, changed = row is None, steps_of(db, aid), False
    how = HISTORY_SEEN if first else {}
    if first or row["rules"] != RULES_VERSION or row["sig"] != run_sig(db, aid):
        friends_history(db, aid)
        rederive(db, aid, now, history=int(first), seen=0)
        changed = True
    check(db, aid, state_of(db, aid), sorted(achievements.KEPT), now, **how)
    have = steps_of(db, aid)
    paid = {r[0] for r in db.execute("SELECT run_key FROM xp_events WHERE account_id = ? AND source = ?",
                                     (aid, REASON))}
    for k in [k for k in have if achievement_list.step_xp(*k) and xp_key(k) not in paid]:
        xp_put(db, aid, k, have[k], achievement_list.step_xp(*k))
        changed = True
    earned = rewards(db, aid)
    owned = {(r[0], r[1]) for r in db.execute("SELECT kind, id FROM unlocks WHERE account_id = ?", (aid,))}
    for t in OLD_TITLES:
        if ("title", t) in owned and ("title", t) not in earned:
            db.execute("INSERT OR IGNORE INTO ach_legacy VALUES (?, ?)", (aid, t))
    if have != before or not earned <= owned:
        changed = True
    if changed:
        levels.level_write(db, aid, now)
    return [k for k in have if k not in before], changed


def startup(rec):
    """The hub's start, after the accounts, the careers and the replays are open: every account's achievements up to
    date (catch_up), all in one transaction."""
    if rec is None or getattr(rec, "readonly", False):
        return None
    t0, now, new, changed = time.monotonic(), time.time(), 0, 0
    with rec.mu, rec.tx():
        aids = {r[0] for r in rec.db.execute("SELECT DISTINCT account_id FROM race_riders")}
        if achievements.has_table(rec.db, "careers"):
            aids |= {r[0] for r in rec.db.execute("SELECT account_id FROM careers")}
        for (aid,) in rec.db.execute("SELECT DISTINCT account_id FROM ach_live").fetchall():
            if aid in core.S.accounts:
                aids.add(aid)
            else:                               # (an account a hub from before the table deleted)
                rec.db.execute("DELETE FROM ach_live WHERE account_id = ?", (aid,))
        aids &= set(core.S.accounts)
        for aid in sorted(aids):
            got, did = catch_up(rec.db, aid, now)
            new, changed = new + len(got), changed + did
    core.log(f"achievements: {len(aids)} account(s), {changed} brought up to date, {new} step(s) earned by the history "
             f"({time.monotonic() - t0:.1f} s)")
    return {"accounts": len(aids), "changed": changed, "new": new}


def rebuild(db, aid, now):
    """--xp-rebuild's part for AID, after the events' XP: its AGG and steps again, each step's XP row once."""
    db.execute("DELETE FROM xp_events WHERE account_id = ? AND source = ?", (aid, REASON))
    for k, at in sorted(steps_of(db, aid).items(), key=lambda x: (x[1], x[0])):
        xp_put(db, aid, k, at, achievement_list.step_xp(*k))
    rederive(db, aid, now)


# ---- what the game and the website get ----

TOLD = {}                                       # account id -> the steps its open event stream was sent


def news(acc, stream=False):
    """The steps ACC's game has not shown yet go to it (`achievements.new`): the history's as one message, then the
    others. Once per event stream (STREAM: a new one opens), again on the next until the game has said it showed them
    (seen). Held while its event runs, as the friends' news: Race.finish calls after race.results. Never raises."""
    rec = records.RECORDS
    if acc is None or rec is None or getattr(rec, "readonly", False):
        return
    try:
        with core.LOCK:
            told = TOLD.setdefault(acc.id, set())
            if stream:
                told.clear()
            if acc.events is None or social.social_hold(acc):
                return
            with rec.mu:
                rows = [r for r in rec.db.execute(
                    "SELECT id, step, xp, history FROM ach_steps WHERE account_id = ? AND seen = 0 ORDER BY at, id, "
                    "step", (acc.id,)) if (r["id"], r["step"]) not in told]
            for hist in (1, 0):
                items = [{"id": r["id"], "step": r["step"], "xp": r["xp"]} for r in rows if r["history"] == hist]
                if items:
                    core.S.push(acc, "achievements.new", {"items": items, "history": bool(hist)})
            told |= {(r["id"], r["step"]) for r in rows}
    except Exception as e:                      # (never stops a race, a career or a stream)
        core.log(f"achievements: account {acc.id}: {type(e).__name__}: {e}")


LIVE_FEATURE = "achlive"                        # X-SSX3-Features: the game shows a step during the ride


def news_ride(acc, steps):
    """STEPS, earned in the ride ACC is on, to its game now (`ride`: it may show them there); a game from before the
    round, whose events wait for the ride's end, and one without a stream get them after it, as any other. Not seen yet
    either way. Never raises."""
    try:
        with core.LOCK:
            if acc.events is None or LIVE_FEATURE not in getattr(acc, "features", ()):
                return
            steps = [k for k in steps if k not in TOLD.setdefault(acc.id, set())]
            if steps:
                core.S.push(acc, "achievements.new", {"items": [
                    {"id": a, "step": s, "xp": achievement_list.step_xp(a, s)} for a, s in steps],
                    "history": False, "ride": True})
                TOLD[acc.id] |= set(steps)
    except Exception as e:                      # (never stops a ride)
        core.log(f"achievements: account {acc.id}: {type(e).__name__}: {e}")


def earned_log(aid, steps, where=""):
    """The log's line of AID's new STEPS (WHERE: " in the ride")."""
    acc = core.S.accounts.get(aid)
    if steps:
        core.log(f"achievements: {acc.name if acc else aid}{where}: " + ", ".join(f"{a} {s}" for a, s in steps))


def seen(acc, body):
    """POST /v1/me/achievements/seen: ACC's game showed them: all, or the body's `items` ([{id, step}]) only."""
    items, rec = body.get("items"), records.RECORDS
    if items is not None and not (isinstance(items, list) and len(items) <= 200 and all(
            isinstance(i, dict) and isinstance(i.get("id"), str) and type(i.get("step")) is int for i in items)):
        raise core.Fail(400, "bad_request", "items: [{id, step}].")
    if rec is None:
        return {"seen": 0}
    with rec.mu, rec.tx():
        if items is None:
            n = rec.db.execute("UPDATE ach_steps SET seen = 1 WHERE account_id = ? AND seen = 0", (acc.id,)).rowcount
        else:
            n = sum(rec.db.execute("UPDATE ach_steps SET seen = 1 WHERE account_id = ? AND id = ? AND step = ? AND "
                                   "seen = 0", (acc.id, i["id"], i["step"])).rowcount for i in items)
    return {"seen": n}


def unix(t):
    return int(t or 0)


def achievements_json(db, aid, prefs, hidden=False):
    """AID's achievements (ACHIEVEMENTS.md 14), under the records' mu: ids and numbers only. `n`: the progress toward
    the next step in that step's unit, never under a step that is done; `of`: the last step's goal where the list
    leaves it open. HIDDEN ("Hide my stats", for others): only what is earned, without dates or progress."""
    have, c = steps_of(db, aid), achievements.Ctx(db, aid, state_of(db, aid))
    out, done = {}, {}
    for a in ACH.values():
        ats = [have[(a["id"], s)] for s in range(1, len(a["steps"]) + 1) if (a["id"], s) in have]
        step, steps = len(ats), a["steps"]
        done[a["id"]] = step
        last = steps[step - 1] if step else None
        if hidden:
            if step:
                out[a["id"]] = {"n": last["at"] or 0, "step": step, "at": []}
            continue
        reached, n, of = achievements.progress(c, a["id"])
        if step != reached:                     # (kept from a career or a season that is gone: that step's number)
            v = achievements.RULES[a["id"]][0](c)
            v = v[0] if isinstance(v, tuple) else v
            n = v[min(step, len(steps) - 1)] if isinstance(v, list) else v
        goal = steps[min(step, len(steps) - 1)]
        if last and last["at"] and (goal is last or goal["unit"] == last["unit"] and (goal["at"] or 1e18) > last["at"]):
            n = max(n, last["at"])
        out[a["id"]] = dict({"n": n, "step": step, "at": [unix(t) for t in ats]}, **({"of": of} if of else {}))
    bars = {}
    for b in BARS:
        rows = [a for a in ACH.values() if a["bar"] == b]
        bars[b] = {"done": sum(done[a["id"]] == len(a["steps"]) for a in rows), "of": len(rows),
                   "steps": sum(done[a["id"]] for a in rows), "of_steps": sum(len(a["steps"]) for a in rows)}
    special = {r["id"]: unix(r["at"]) for r in db.execute("SELECT id, at FROM unlocks WHERE account_id = ? AND kind = "
                                                          "'title'", (aid,)) if r["id"] in SPECIAL}
    if ("last-chair", 1) in have:
        special["last-chair"] = unix(have[("last-chair", 1)])
    if hidden:
        special = dict.fromkeys(special, 0)
    return {"set": LIST["set"], "bars": bars, "list": out, "special": special,
            "shown": [i for i in prefs.get("shown") or [] if done.get(i) or i in special]}


LENT = {}                                       # ... and what it may wear without owning it (lent), filled with OWNED
OWNED = {}                                      # account id -> {(kind, id)}: the looks' check (rosters are made often)


def owned_forget(aid):
    """AID's unlocks change (levels.level_write, in its transaction)."""
    OWNED.pop(aid, None)


def owned(aid):
    rec = records.RECORDS
    if rec is None:
        return set()
    got = OWNED.get(aid)
    if got is None:
        with rec.mu:                            # (filled under mu: never from before a change under way)
            got = OWNED[aid] = {(r[0], r[1]) for r in rec.db.execute(
                "SELECT kind, id FROM unlocks WHERE account_id = ?", (aid,))}
            LENT[aid] = every_look() if aid in lent(rec.db) else set()
    return got


def every_look():
    """Every reward there is, {(kind, id)} as the `unlocks` table has them."""
    return ({("title", t) for t in levels.TITLE_NAMES} | {("frame", f) for f in levels.FRAME_NAMES}
            | {("banner", str(k)) for k in range(6 + len(levels.BANNER_LEVELS))}
            | {(BANNER_DB if k == "banner" else k, i) for k, i in achievement_list.REWARDS})


def lent(db):
    """The accounts that may wear every reward, earned or not (the operator's `cosmetics WHO on`, for trying them out):
    a list in `meta`. It is laid over what an account owns where a look is chosen and shown; `unlocks`, the achievements
    and the XP know nothing of it, so `off` leaves no trace (a look that isn't owned is not shown)."""
    row = db.execute("SELECT value FROM meta WHERE key = 'cosmetics_lent'").fetchone()
    return set(json.loads(row[0])) if row else set()


def lend_write(db, aids):
    db.execute("INSERT OR REPLACE INTO meta VALUES ('cosmetics_lent', ?)", (json.dumps(sorted(aids)),))


def lend(aid, on):
    """AID on or off that list."""
    rec = records.RECORDS
    with rec.mu, rec.tx():
        lend_write(rec.db, lent(rec.db) | {aid} if on else lent(rec.db) - {aid})
        owned_forget(aid)


def look_json(acc):
    """What ACC shows to others (a roster entry's `look`): {kind: id}, only what it chose and owns. A banner from the
    levels is its number as text; number 0, everyone's, is left out. The level frame (round ACGAME) is the one chosen,
    else the highest level's, as the profile shows it (profiles.shown_frame); the plain one is left out."""
    prefs = getattr(acc, "prefs", None) or {}
    own = owned(acc.id)
    have = own | LENT.get(acc.id, set())
    out = {k: prefs[k] for k in LOOK_KINDS if prefs.get(k) and (k, prefs[k]) in have}
    num = str(prefs.get("banner") or 0)
    if prefs.get("banner_id") and (BANNER_DB, prefs["banner_id"]) in have:
        out["banner"] = prefs["banner_id"]
    elif num != "0" and ("banner", num) in have:
        out["banner"] = num
    frames = [f for _, f, _ in levels.FRAMES if ("frame", f) in own]
    frame = prefs.get("frame") or ""
    frame = frame if ("frame", frame) in have or frame == levels.FRAME_PLAIN else frames[-1] if frames else ""
    if frame and frame != levels.FRAME_PLAIN:
        out["frame"] = frame
    return out


def look_of(aid):
    """What account AID shows now, for a row that knows only the id (boards, races, ladders): {} for an AI rider and a
    deleted account. Never call it with the records' lock held: owned() takes it."""
    acc = core.S.accounts.get(aid) if aid is not None else None
    return {} if acc is None else look_json(acc)


def shown_ok(db, aid, ids):
    """Whether IDS are up to three different achievements (or special ones) AID has."""
    have = {k[0] for k in steps_of(db, aid)} | {r[0] for r in db.execute(
        "SELECT id FROM unlocks WHERE account_id = ? AND kind = 'title'", (aid,)) if r[0] in SPECIAL}
    return len(ids) <= SHOWN_MAX and len(set(ids)) == len(ids) and all(isinstance(i, str) and i in have for i in ids)


def export(acc):
    """ACC's part of its data export: each step with its date, its counters, and the ones a heat's line gave."""
    rec = records.RECORDS
    if rec is None:
        return {"steps": [], "counters": {}, "heats": []}
    with rec.mu:
        return {"steps": [{"id": k[0], "step": k[1], "at": records.iso(at)}
                          for k, at in sorted(steps_of(rec.db, acc.id).items(), key=lambda x: (x[1], x[0]))],
                "counters": state_of(rec.db, acc.id),
                "heats": [{"run_key": r["run_key"], "heat": r["heat"], **json.loads(r["data"])} for r in rec.db.execute(
                    "SELECT * FROM ach_feats WHERE account_id = ? ORDER BY run_key, heat", (acc.id,))]}


def forget(db, aid):
    """A deleted account's (accounts.account_delete, in its transaction)."""
    for t in ("ach_steps", "ach_state", "ach_feats", "ach_friends", "ach_legacy", "ach_live"):
        db.execute(f"DELETE FROM {t} WHERE account_id = ?", (aid,))
    if aid in lent(db):
        lend_write(db, lent(db) - {aid})
    owned_forget(aid)
