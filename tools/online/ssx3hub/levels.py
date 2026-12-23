"""Rider levels: the XP each race gives, the titles, frames and banners a level unlocks, and the backfill and --xp-rebuild
(docs/online/RANKED.md 5, 7).
"""
import json
import re
import time

from . import core, courses, races, records, trackpacks


# ---- round R1 (docs/online/RANKED.md v2 sections 5-7): rider levels, XP and rider profiles ------------------------
# XP comes only from the race server's results of online matches (records' tables), never from a client. The rules are
# XP_TABLE (rules version XP_RULES); one function computes a race's XP (xp_race) for the live award at a race's end
# (Race.record_results -> xp_award), the one-off backfill at the first start on a schema-2 file, and --xp-rebuild. The
# minutes come from the race server's per-slot riding line (pc/net netgame.cpp RideLine, round R1: the player's, the
# bot's and idle ms per heat); before it (races recorded before 0.9.0) from 7.1's one definition: the race's length
# less 30 s of loading for a rider not on AUTO at the end. Levels are the sum of an account's non-voided XP events
# (the table `levels` a cache); unlocks (titles, frames, banners) are derived from the level and the records. The
# profile (profile_json) is the API's /v1/riders/{name}/profile, /v1/me/profile and the internal mirror; every rider
# reads as hidden to everyone but themselves until the website's prefs are imported (--import-profile-prefs: S.prefs_
# imported_at), then by the rider's own "Hide my stats" (any hide wins at the import).

XP_RULES = 1                            # the XP table's version (xp_events.rules): a new table applies forward only
XP_TABLE = {                            # RANKED.md 5.1 (v2): a match's lines in proportion to its minutes
    "per_min": 20,                      # each minute the player rode (not the bot, not idle), heat by heat
    "finish_share": 0.30,               # a finished heat (not DNF, not AUTO): + this share of its riding XP
    "beat_share": 0.15,                 # each human finished ahead of in a heat: + this share of its riding XP
    "win_share": 0.25,                  # first among 2+ humans in a heat (ahead of every other human)
    "match": 50,                        # a finished match (any event but Free Ride)
    "freeride_per_min": 10,             # Free Ride with another human, per minute ...
    "freeride_cap_min": 30,             # ... up to 30 minutes a day
    "day_first": 100,                   # the day's first finished match with another human
    "day_win": 150,                     # the day's first win among 2+ humans
    "discovery": 100,                   # an account's first finished run on a board, once per board for ever
    "rank_up": 50,                      # a run that lifts the rider's place on a board: at most once per board a day
    "humans_step": 0.10,                # x (1 + 0.1 per other human) on the five match lines
    "solo": 0.5,                        # no other human: riding, finishing and the match at half; no beat / win / day
}                                       # (round UR, RANKED.md 19.4: v2's ranked x1.25 dropped: every match pays alike)
XP_DAY_OFFSET = 10 * 3600               # the day turns at 10:00 UTC (RANKED.md 5.1; the review's nit 9)
XP_LOADING_S = 30                       # 7.1's one definition of minutes: the race's length less 30 s of loading
XP_TEST_RACE = "a test race"            # races.board_why's start for a test race (--test-force-event): no XP
RIDE_RE = re.compile(r"\[net\] server: heat (\d+) riding \(slot: ride ms, bot ms, idle ms, the bot at the end\) to "
                     r"race tick (\d+), [^:\n]*: (.*)")
RIDE_ROW_RE = re.compile(r"(\d+): (\d+), (\d+), (\d+), ([01])")
LEVEL_TITLES = ((1, "fresh-tracks", "Fresh Tracks"), (5, "rookie", "Rookie"), (10, "regular", "Regular"),
                (20, "shredder", "Shredder"), (30, "local", "Local"), (40, "ripper", "Ripper"),
                (50, "big-mountain", "Big Mountain"), (75, "legend", "Legend"), (100, "summit", "Summit"))
PLAY_TITLES = {"century": "Century", "thousand-club": "Thousand Club", "podium-regular": "Podium Regular",
               "freerider": "Freerider", "mountain-guide": "Mountain Guide", "collector": "Collector",
               "peak-to-peak": "Peak to Peak", "record-holder": "Record Holder", "showoff": "Showoff",
               "jam-session": "Jam Session", "heat-seeker": "Heat Seeker", "alpha-tester": "Alpha Tester"}
FRAMES = ((10, "powder", "Powder"), (20, "ice", "Ice"), (30, "glacier", "Glacier"), (40, "aurora", "Aurora"),
          (50, "summit", "Summit"), (60, "storm", "Storm"), (70, "avalanche", "Avalanche"), (80, "cornice", "Cornice"),
          (90, "couloir", "Couloir"), (100, "peak", "Peak"))
FRAME_PLAIN = "plain"                   # levels 1-9 (everyone's)
BANNER_LEVELS = (15, 25, 35, 45)        # banners 0-5 (the hub's six slot colours) everyone's; 6, 7 ... at these
TITLE_NAMES = dict([(t[1], t[2]) for t in LEVEL_TITLES] + list(PLAY_TITLES.items()))
FRAME_NAMES = dict([(FRAME_PLAIN, "Plain")] + [(f[1], f[2]) for f in FRAMES])
PREFS_DEFAULT = {"hidden": False, "title": None, "frame": None, "banner": 0, "featured_run": None}


def run_text(text):
    """Round SR1: the race server's log TEXT from its last restart on (pc/net/match.cpp's "[match] restart N at race
    tick R" line; none: all of it) and the run's first race tick (R + 2; 0 without a restart). An abandoned attempt
    enters no board, no race_heats row and no riding time: the results are the run's alone."""
    last = None
    for m in races.RESTART_RE.finditer(text):
        last = m
    if last is None:
        return text, 0
    return text[last.end():], int(last.group(2)) + 2


def ride_lines(text):
    """The race server's riding lines in its log TEXT (pc/net/netgame.cpp RideLine, round R1; one per heat): {heat:
    {slot: (ride ms, bot ms, idle ms, 1 when the bot drove the slot's last tick counted)}}; {} before 0.9.0."""
    out = {}
    for h, _, rest in RIDE_RE.findall(run_text(text)[0]):     # (round SR1: the run's, after any restart)
        out[int(h)] = {int(sl): (int(r), int(b), int(i), int(a)) for sl, r, b, i, a in RIDE_ROW_RE.findall(rest)}
    return out


def level_req(level):
    """XP from LEVEL to LEVEL + 1 (RANKED.md 5.3): 400 + 100 (LEVEL - 1), at most 2,500 (level 22 on)."""
    return min(400 + 100 * (level - 1), 2500)


def level_of(xp):
    """XP's level: (level, XP into it, XP the level needs). No cap on levels."""
    lv, need = 1, level_req(1)
    xp = max(0, int(xp))
    while xp >= need:
        xp -= need
        lv += 1
        need = level_req(lv)
    return lv, xp, need


def xp_day(t):
    """The XP day of Unix time T: days turn at 10:00 UTC."""
    return int((float(t) - XP_DAY_OFFSET) // 86400)


def xp_round(v):
    return int(v + 0.5) if v > 0 else 0


def race_minutes(race, rider):
    """7.1's one definition of a rider's minutes in RACE before 0.9.0's riding line: the race's length less 30 s of
    loading for a rider not on AUTO at the end; nothing for one on AUTO."""
    if rider["auto"] or not race["started_at"] or not race["ended_at"]:
        return 0.0
    return max(0.0, race["ended_at"] - race["started_at"] - XP_LOADING_S) / 60.0


class XpCtx:
    """One account's bonuses used so far, as XP's walk over the races reaches a race (the day's firsts, Free Ride's
    daily minutes, the boards discovered, the boards ranked up on each day)."""

    def __init__(self):
        self.boards, self.day_first, self.day_win, self.rank_up, self.fr_used = set(), set(), set(), set(), {}


def xp_race(race, riders, heats, ctxs, rankups=None):
    """One race's XP (RANKED.md 5.1, 5.2; rules XP_RULES): RACE (a races row), RIDERS (its race_riders rows), HEATS
    (its race_heats rows), CTXS ({account id: XpCtx}, updated), RANKUPS ({account id: True} where the race's run
    lifted the rider's place on its board: live races only; None: no rank-up XP, as in the backfill). Nothing for a
    race that did not finish or end, a test race, a rider who left (left_match: AUTO at the end; before 0.9.0, AUTO at
    the finish). @return [{account_id, heat, reason, xp}] (xp > 0)"""
    if race["outcome"] not in ("finished", "ended") or (race["board_why"] or "").startswith(XP_TEST_RACE):
        return []
    t = XP_TABLE
    # round R5C: a no-show (never connected by the go: the bot rode its slot from tick 0; round UR: logged in every
    # rated match) was never in the match: not a human for the others' lines (the humans' multiplier, beat, win, the
    # day's win), as the rating leaves it out (ranked_order); the bot riding its slot finished ahead of the 3 others
    # in the loopback's check
    absent = {r["slot"] for r in riders if r["account_id"] is not None and "no_show" in r.keys() and r["no_show"]}
    humans = [r for r in riders if r["account_id"] is not None]
    n = max(int(race["humans"] or 0) - len(absent), len(humans) - len(absent))
    others = n - 1
    mult = 1.0 + t["humans_step"] * others if others else t["solo"]
    ended = race["outcome"] == "ended"          # the host's end: the minutes count, no finish lines (5.2)
    day = xp_day(race["ended_at"] or race["started_at"] or 0)
    human_slots = ({r["slot"] for r in humans} | set(range(int(race["humans"] or 0)))) - absent
    by_slot = {}
    for h in heats:
        by_slot.setdefault(h["slot"], []).append(h)
    out = []
    for r in humans:
        aid = r["account_id"]
        ctx = ctxs.setdefault(aid, XpCtx())
        left = r["left_match"] if r["left_match"] is not None else r["auto"]
        if left:
            continue
        ev = []

        def add(reason, xp, heat=None):
            v = xp_round(xp)
            if v > 0:
                ev.append({"account_id": aid, "heat": heat, "reason": reason, "xp": v})
        if race["event"] == "freeride":
            if others > 0:
                m = r["ride_ms"] / 60000.0 if r["ride_ms"] is not None else race_minutes(race, r)
                used = ctx.fr_used.get(day, 0.0)
                add("freeride", t["freeride_per_min"] * min(m, max(0.0, t["freeride_cap_min"] - used)))
                ctx.fr_used[day] = used + m
            out += ev
            continue
        mine = sorted(by_slot.get(r["slot"], []), key=lambda h: h["heat"])
        if not mine:                            # (no heat rows: the race's own row as its one heat)
            mine = [{"heat": 1, "slot": r["slot"], "place": r["place"], "dnf": int(not r["finished"]),
                     "auto": 1 if r["auto"] else 0, "ride_ms": r["ride_ms"]}]
        total_m = r["ride_ms"] / 60000.0 if r["ride_ms"] is not None else race_minutes(race, r)
        lined = [h for h in mine if "ride_ms" in h.keys() and h["ride_ms"] is not None]
        any_fin = False
        for h in mine:
            hm = h["ride_ms"] / 60000.0 if h in lined else total_m / len(mine) if not lined else 0.0
            ride = t["per_min"] * hm
            fin = not h["dnf"] and h["auto"] == 0
            any_fin = any_fin or fin
            add("ride", ride * mult, h["heat"])
            if fin and not ended:
                add("finish", ride * t["finish_share"] * mult, h["heat"])
                if others:
                    rivals = [x for x in heats if x["heat"] == h["heat"] and x["slot"] in human_slots
                              and x["slot"] != r["slot"]]
                    beaten = sum(1 for x in rivals if x["place"] is not None and h["place"] is not None
                                 and x["place"] > h["place"])
                    add("beat", ride * t["beat_share"] * beaten * mult, h["heat"])
                    if rivals and beaten == len(rivals):
                        add("win", ride * t["win_share"] * mult, h["heat"])
        done = not ended and race["outcome"] == "finished" and bool(r["finished"]) and not r["auto"]
        if done:
            add("match", t["match"] * mult)
        if done and others:
            rivals = [x for x in riders if x["account_id"] is not None and x["slot"] != r["slot"]
                      and x["slot"] not in absent]
            won = all(x["place"] is not None and r["place"] is not None and x["place"] > r["place"] for x in rivals)
            if heats and not any(h["slot"] in human_slots and h["slot"] != r["slot"] for h in heats):
                won = False                     # (round DR2: a stopped event, nobody else home: no win over them)
            if day not in ctx.day_first:
                ctx.day_first.add(day)
                add("day_first", t["day_first"])
            if won and day not in ctx.day_win:
                ctx.day_win.add(day)
                add("day_win", t["day_win"])
        board = race["board"]
        if board and any_fin and board not in ctx.boards:
            ctx.boards.add(board)
            add("discovery", t["discovery"])
        if board and rankups and rankups.get(aid) and (board, day) not in ctx.rank_up:
            ctx.rank_up.add((board, day))
            add("rank_up", t["rank_up"])
        out += ev
    return out


def xp_rank_ups(db, race, aids):
    """Live races (and --xp-rebuild's): which of AIDS' runs of RACE lifted their place on its board (RANKED.md 5.1):
    the rider had a best there before this race, and their place now (with this race's runs, every rider's) is better
    than it was (the board as it stood: runs before this race's end, not removed then). @return {account id: True}"""
    board, end, key = race["board"], race["ended_at"] or 0, race["run_key"]
    if not board:
        return {}
    epoch = race["epoch"]
    out = {}
    present = "(removed_at IS NULL OR removed_at > ?)"
    for aid in aids:
        prev = db.execute(f"SELECT MIN(sv) FROM runs WHERE board = ? AND epoch = ? AND account_id = ? AND run_key != ? "
                          f"AND at <= ? AND {present}", (board, epoch, aid, key, end, end)).fetchone()[0]
        now = db.execute(f"SELECT MIN(sv) FROM runs WHERE board = ? AND epoch = ? AND account_id = ? AND at <= ? AND "
                         f"{present}", (board, epoch, aid, end, end)).fetchone()[0]
        if prev is None or now is None or now >= prev:
            continue
        before = 1 + db.execute(f"SELECT COUNT(DISTINCT account_id) FROM runs WHERE board = ? AND epoch = ? AND "
                                f"account_id != ? AND run_key != ? AND at <= ? AND sv < ? AND {present}",
                                (board, epoch, aid, key, end, prev, end)).fetchone()[0]
        after = 1 + db.execute(f"SELECT COUNT(DISTINCT account_id) FROM runs WHERE board = ? AND epoch = ? AND "
                               f"account_id != ? AND at <= ? AND sv < ? AND {present}",
                               (board, epoch, aid, end, now, end)).fetchone()[0]
        if after < before:
            out[aid] = True
    return out


def xp_voids(db):
    """The voids in force (RANKED.md 7.1; written by R2's moderation): ({run_key} of whole matches, {(run_key,
    account id)} of one rider's XP)."""
    whole, one = set(), set()
    for v in db.execute("SELECT run_key, account_id, kind FROM voids WHERE undone_at IS NULL"):
        if v["kind"] == "match" and not v["account_id"]:
            whole.add(v["run_key"])
        elif v["kind"] in ("match", "xp"):
            one.add((v["run_key"], v["account_id"]))
    return whole, one


def xp_walk(db, until=None, live_from=None):
    """XP over every recorded race in started_at order (then run_key), from fresh bonuses (the backfill, and
    --xp-rebuild): the races started before UNTIL (None: all); rank-up XP only for races that ended at or after
    LIVE_FROM (the schema-3 migration's time: the live award's; None: none, the backfill's rule). Voided matches and
    riders are left out, and deleted accounts (their race rows stay, "Deleted rider": RANKED.md 7.4) get nothing.
    @return [{account_id, run_key, heat, reason, xp, at, source}]"""
    whole, one = xp_voids(db)
    keep = xp_accounts()
    ctxs, out = {}, []
    races = db.execute("SELECT * FROM races WHERE outcome IN ('finished', 'ended') " +
                       ("AND started_at < ? " if until is not None else "") + "ORDER BY started_at, run_key",
                       (until,) if until is not None else ()).fetchall()
    for race in races:
        if race["run_key"] in whole:
            continue
        riders = [r for r in db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (race["run_key"],))
                  if (race["run_key"], r["account_id"]) not in one]
        heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot",
                           (race["run_key"],)).fetchall()
        live = live_from is not None and (race["ended_at"] or 0) >= live_from
        ups = xp_rank_ups(db, race, [r["account_id"] for r in riders if r["account_id"] is not None]) if live else None
        for e in xp_race(race, riders, heats, ctxs, ups):
            if keep is None or e["account_id"] in keep:
                out.append(dict(e, run_key=race["run_key"], at=race["ended_at"] or race["started_at"],
                                source="live" if live else "backfill"))
    return out


def xp_accounts():
    """The accounts XP may go to: the hub's (S.accounts; a deleted account is gone from it), or None (no state loaded:
    every account in the records)."""
    return set(core.S.accounts) if core.S is not None and core.S.accounts else None


def xp_ctx_load(db, aid, skip):
    """The live award's XpCtx for AID: the bonuses its stored, non-voided XP events used (xp_walk's state at the
    newest race), and the Free Ride minutes of the races before SKIP (the race being paid)."""
    c = XpCtx()
    for e in db.execute("SELECT e.reason, e.xp, e.at, r.board FROM xp_events e LEFT JOIN races r USING (run_key) "
                        "WHERE e.account_id = ? AND e.voided = 0 AND e.reason IN ('discovery', 'day_first', "
                        "'day_win', 'rank_up', 'freeride')", (aid,)):
        d = xp_day(e["at"])
        if e["reason"] == "discovery" and e["board"]:
            c.boards.add(e["board"])
        elif e["reason"] == "day_first":
            c.day_first.add(d)
        elif e["reason"] == "day_win":
            c.day_win.add(d)
        elif e["reason"] == "rank_up" and e["board"]:
            c.rank_up.add((e["board"], d))
    # Free Ride's daily minutes: every Free Ride with others the rider rode that day (paid or not), as the walk counts
    for r in db.execute("SELECT r.*, rr.ride_ms, rr.auto, rr.left_match FROM race_riders rr JOIN races r USING "
                        "(run_key) WHERE rr.account_id = ? AND r.event = 'freeride' AND r.outcome IN ('finished', "
                        "'ended') AND r.humans > 1 AND r.run_key != ? AND COALESCE(r.board_why, '') NOT LIKE ?",
                        (aid, skip, XP_TEST_RACE + "%")):
        if (r["left_match"] if r["left_match"] is not None else r["auto"]):
            continue
        d = xp_day(r["ended_at"] or r["started_at"] or 0)
        m = r["ride_ms"] / 60000.0 if r["ride_ms"] is not None else race_minutes(r, r)
        c.fr_used[d] = c.fr_used.get(d, 0.0) + m
    return c


# ---- levels and unlocks (RANKED.md 5.3, 5.5) ----

def xp_total(db, aid):
    return db.execute("SELECT COALESCE(SUM(xp), 0) FROM xp_events WHERE account_id = ? AND voided = 0",
                      (aid,)).fetchone()[0]


def play_stats(db, aid):
    """What the play titles read for AID (RANKED.md 5.5), from the records (non-test races that finished or ended;
    voided matches left out): finished matches, podiums, Free Ride minutes with others, the boards with a finished run,
    Showoff wins, Jams, 3-heat matches with every heat won, raced in the alpha."""
    whole, one = xp_voids(db)
    rows = db.execute("SELECT r.*, rr.slot, rr.place AS rplace, rr.finished AS rfin, rr.auto AS rauto, rr.ride_ms AS "
                      "rride, rr.left_match AS rleft FROM race_riders rr JOIN races r USING (run_key) WHERE "
                      "rr.account_id = ? AND r.outcome IN ('finished', 'ended') AND COALESCE(r.board_why, '') NOT "
                      "LIKE ?", (aid, XP_TEST_RACE + "%")).fetchall()
    st = {"finished": 0, "podiums": 0, "fr_minutes": 0.0, "boards": set(), "showoff_wins": 0, "jams": 0,
          "heat_seeker": False, "alpha": False}
    for r in rows:
        k = r["run_key"]
        if k in whole or (k, aid) in one:
            continue
        st["alpha"] = st["alpha"] or r["epoch"] == "alpha" or r["season"] == "alpha"
        left = r["rleft"] if r["rleft"] is not None else r["rauto"]
        if r["event"] == "freeride":
            if (r["humans"] or 0) > 1 and not left:
                st["fr_minutes"] += r["rride"] / 60000.0 if r["rride"] is not None else race_minutes(
                    r, {"auto": r["rauto"]})
            continue
        if r["format"] == "jam" and not left:
            st["jams"] += 1
        done = r["outcome"] == "finished" and r["rfin"] and not r["rauto"]
        if done:
            st["finished"] += 1
            st["podiums"] += r["rplace"] is not None and r["rplace"] <= 3
        heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (k,)).fetchall()
        mine = [h for h in heats if h["slot"] == r["slot"]]
        if r["board"] and (any(not h["dnf"] and h["auto"] == 0 for h in mine) or (not mine and done)):
            st["boards"].add(r["board"])
        humans = {x["slot"] for x in db.execute("SELECT slot FROM race_riders WHERE run_key = ? AND account_id IS NOT "
                                                "NULL", (k,))}
        if done and r["format"] == "showoff":
            other = db.execute("SELECT place FROM race_riders WHERE run_key = ? AND account_id IS NOT NULL AND slot "
                               "!= ?", (k, r["slot"])).fetchall()
            st["showoff_wins"] += bool(other) and all(o[0] is not None and r["rplace"] is not None
                                                      and o[0] > r["rplace"] for o in other)
        if len(mine) == 3 and len(humans) >= 2 and not left:
            st["heat_seeker"] = st["heat_seeker"] or all(
                not h["dnf"] and h["auto"] == 0 and all(x["place"] > h["place"] for x in heats
                                                         if x["heat"] == h["heat"] and x["slot"] in humans
                                                         and x["slot"] != h["slot"]) for h in mine)
    return st


def record_holder(db, aid):
    """AID holds a #1 now on a board with 5 or more riders on it (any epoch; RANKED.md 5.5, v2)."""
    for b in db.execute("SELECT board, epoch, sv FROM bests WHERE account_id = ?", (aid,)).fetchall():
        n, better = db.execute("SELECT COUNT(*), SUM(sv < ?) FROM bests WHERE board = ? AND epoch = ?",
                               (b["sv"], b["board"], b["epoch"])).fetchone()
        if n >= 5 and not better:
            return True
    return False


def unlocks_derive(db, aid, level, tracks=None, owned=(), live=True):
    """AID's unlocks now (RANKED.md 5.5): {(kind, id)}: the level's titles, frames and banners, and the play titles
    (play_stats). OWNED: the ones AID has: Collector and Alpha Tester stay once earned (new boards take Collector from
    nobody: round BC1b). TRACKS: the client's pack tracks ({engine: hash prefix}): Collector is earned with a run on
    every board they have now (None unknown: not earned now). LIVE: a race's award (Record Holder stays once earned);
    else a derivation again after a void, a removal or a rebuild (Record Holder only while a #1 holds it)."""
    out = {("title", tid) for lv, tid, _ in LEVEL_TITLES if level >= lv}
    out |= {("frame", fid) for lv, fid, _ in FRAMES if level >= lv}
    out |= {("banner", str(k)) for k in range(6)} | {("banner", str(6 + i)) for i, lv in enumerate(BANNER_LEVELS)
                                                      if level >= lv}
    st = play_stats(db, aid)
    for tid, ok in (("century", st["finished"] >= 100), ("thousand-club", st["finished"] >= 1000),
                    ("podium-regular", st["podiums"] >= 50), ("freerider", st["fr_minutes"] >= 600),
                    ("peak-to-peak", "peakrace-ebc3" in st["boards"]), ("showoff", st["showoff_wins"] >= 25),
                    ("jam-session", st["jams"] >= 50), ("heat-seeker", st["heat_seeker"]),
                    ("alpha-tester", st["alpha"] or ("title", "alpha-tester") in owned)):
        if ok:
            out.add(("title", tid))
    ssx3 = {b for b, v in records.BOARDS.items() if v.get("game") == "ssx3"}
    if ssx3 and ssx3 <= st["boards"]:
        out.add(("title", "mountain-guide"))
    if ("title", "collector") in owned:
        out.add(("title", "collector"))
    elif tracks:
        have = {records.pack_board_id(courses.TYPE_EVENTS[courses.pack_type(r["engine"])][m], r)
                for r in trackpacks.PACKS["tracks"]
                for m in ("race", "jam") if m in r["modes"] and tracks.get(r["engine"])
                and r["hash"][:trackpacks.PACK_HASH_SHOWN]
                == tracks[r["engine"]][:trackpacks.PACK_HASH_SHOWN]}  # (pack_need's rule: the client has this
                                                                      # conversion)
        if have and have <= st["boards"]:
            out.add(("title", "collector"))
    if record_holder(db, aid) or (live and ("title", "record-holder") in owned):
        out.add(("title", "record-holder"))
    return out


def unlocks_write(db, aid, want, at):
    """AID's unlocks table to WANT (in the caller's transaction): new ones in at AT, ones no longer earned out.
    @return the new ones [(kind, id)] in a toast's order (titles, then frames, then banners)"""
    have = {(r[0], r[1]) for r in db.execute("SELECT kind, id FROM unlocks WHERE account_id = ?", (aid,))}
    new = sorted(want - have, key=lambda u: (("title", "frame", "banner").index(u[0]), u[1]))
    for k, i in new:
        db.execute("INSERT INTO unlocks VALUES (?, ?, ?, ?)", (aid, k, i, at))
    for k, i in have - want:
        db.execute("DELETE FROM unlocks WHERE account_id = ? AND kind = ? AND id = ?", (aid, k, i))
    return new


def level_write(db, aid, at, tracks=None, live=True):
    """AID's level (the cache `levels`) and unlocks from its XP events, in the caller's transaction.
    @return (xp, level before, level now, new unlocks)"""
    xp = xp_total(db, aid)
    row = db.execute("SELECT level FROM levels WHERE account_id = ?", (aid,)).fetchone()
    before = row[0] if row else 1
    lv = level_of(xp)[0]
    db.execute("INSERT INTO levels VALUES (?, ?, ?, ?) ON CONFLICT (account_id) DO UPDATE SET xp = excluded.xp, "
               "level = excluded.level, updated_at = excluded.updated_at", (aid, xp, lv, at))
    owned = {(r[0], r[1]) for r in db.execute("SELECT kind, id FROM unlocks WHERE account_id = ?", (aid,))}
    new = unlocks_write(db, aid, unlocks_derive(db, aid, lv, tracks, owned, live), at)
    return xp, before, lv, new


def unlock_json(u):
    kind, uid = u
    name = TITLE_NAMES.get(uid, uid) if kind == "title" else FRAME_NAMES.get(uid, uid) if kind == "frame" \
        else f"Banner {uid}"
    return {"kind": kind, "id": uid, "name": name}


def xp_insert(db, events, rules=XP_RULES):
    for e in events:
        db.execute("INSERT INTO xp_events (account_id, run_key, heat, reason, xp, rules, source, at) VALUES "
                   "(?, ?, ?, ?, ?, ?, ?, ?)", (e["account_id"], e["run_key"], e["heat"], e["reason"], e["xp"],
                                                rules, e["source"], e["at"]))


def xp_award(rec, run_key, tracks=None):
    """The live award at a race's end (RANKED.md 7.1's writes; Race.record_results, in the records' lock, before
    race.results): RUN_KEY's XP for its humans (xp_race with each one's stored bonuses and the board's rank-ups),
    their levels and unlocks. Once per race (a race whose live events exist is not paid again). TRACKS: {account
    id: the client's pack tracks} (Collector). @return {account id: {gained, lines, level, level_up, into_level,
    level_xp, xp, unlocked}}"""
    db, out = rec.db, {}
    with rec.mu, rec.tx():
        race = db.execute("SELECT * FROM races WHERE run_key = ?", (run_key,)).fetchone()
        if race is None:
            return out
        whole, one = xp_voids(db)
        riders = [r for r in db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (run_key,))
                  if (run_key, r["account_id"]) not in one]
        aids = [r["account_id"] for r in riders if r["account_id"] is not None]
        if not aids:
            return out
        paid = db.execute("SELECT 1 FROM xp_events WHERE run_key = ? LIMIT 1", (run_key,)).fetchone()
        evs = []
        if race["run_key"] not in whole and not paid:
            heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (run_key,)).fetchall()
            ctxs = {aid: xp_ctx_load(db, aid, run_key) for aid in aids}
            evs = [dict(e, run_key=run_key, at=race["ended_at"] or time.time(), source="live")
                   for e in xp_race(race, riders, heats, ctxs, xp_rank_ups(db, race, aids))]
            xp_insert(db, evs)
        now = time.time()
        for aid in aids:
            mine = [e for e in evs if e["account_id"] == aid]
            lines = {}
            for e in mine:
                lines[e["reason"]] = lines.get(e["reason"], 0) + e["xp"]
            xp, before, lv, new = level_write(db, aid, now, (tracks or {}).get(aid))
            _, into, need = level_of(xp)
            out[aid] = {"gained": sum(e["xp"] for e in mine), "lines": [{"why": k, "xp": v} for k, v in lines.items()],
                        "level": lv, "level_up": lv > before, "into_level": into, "level_xp": need, "xp": xp,
                        "unlocked": [unlock_json(u) for u in new]}
    return out


# ---- the backfill and --xp-rebuild (RANKED.md 7.2) ----

def xp_backfill(rec):
    """The one-off backfill (RANKED.md 7.2): at the first start of a schema-3 hub on a file with races and no XP yet,
    every recorded race's XP by the table (rules XP_RULES, source backfill; no rank-up XP), then levels and unlocks.
    Idempotent: skipped once meta's xp_backfill is set or backfill events exist. Logs the counts per account (ids)."""
    db = rec.db
    with rec.mu, rec.tx():
        if db.execute("SELECT 1 FROM meta WHERE key = 'xp_backfill'").fetchone() or db.execute(
                "SELECT 1 FROM xp_events WHERE source = 'backfill' LIMIT 1").fetchone():
            return None
        now = time.time()
        evs = xp_walk(db)
        xp_insert(db, evs)
        keep = xp_accounts()
        aids = sorted(r[0] for r in db.execute("SELECT DISTINCT account_id FROM race_riders WHERE account_id IS NOT "
                                               "NULL") if keep is None or r[0] in keep)
        summary = {}
        for aid in aids:
            xp, _, lv, _ = level_write(db, aid, now, live=False)
            summary[aid] = (sum(1 for e in evs if e["account_id"] == aid), xp, lv)
        db.execute("INSERT OR REPLACE INTO meta VALUES ('xp_backfill', ?)", (json.dumps(
            {"at": now, "events": len(evs), "races": db.execute("SELECT COUNT(*) FROM races").fetchone()[0]}),))
    for aid, (n, xp, lv) in summary.items():
        core.log(f"records: XP backfill: account {aid}: {n} events, {xp} XP, level {lv}")
    core.log(f"records: XP backfill: {len(evs)} events for {len(summary)} account(s)")
    return summary


def xp_rebuild(rec, dry_run=False, names=None):
    """--xp-rebuild [--dry-run] (RANKED.md 7.2; ops, offline): every XP event again from the tables (xp_walk: the
    races before the schema-3 migration by the backfill's rules, those after with rank-ups as the live award),
    voids applied; prints each account's change first (NAMES: {id: name} from --state), then (not with --dry-run)
    replaces the events and derives levels and unlocks again. For a fix to the backfill or a rule's code: a new XP
    table applies forward only (XP_RULES). @return 0"""
    db = rec.db
    with rec.mu:
        mig = db.execute("SELECT value FROM meta WHERE key = 'schema3_at'").fetchone()
        live_from = float(mig[0]) if mig else None
        evs = xp_walk(db, live_from=live_from)
        old = {r[0]: r[1] for r in db.execute("SELECT account_id, SUM(xp) FROM xp_events WHERE voided = 0 GROUP BY "
                                              "account_id")}
    new = {}
    for e in evs:
        new[e["account_id"]] = new.get(e["account_id"], 0) + e["xp"]
    changed = 0
    for aid in sorted(set(old) | set(new)):
        a, b = old.get(aid, 0), new.get(aid, 0)
        who = f"account {aid}" + (f" ({names[aid]})" if names and aid in names else "")
        print(f"{who}: {a} XP (level {level_of(a)[0]}) -> {b} XP (level {level_of(b)[0]})"
              + ("" if a != b else ": unchanged"))
        changed += a != b
    print(f"xp-rebuild: {len(evs)} events, {changed} account(s) changed" + (" (dry run: nothing written)"
                                                                         if dry_run else ""))
    if dry_run:
        return 0
    with rec.mu, rec.tx():
        db.execute("DELETE FROM xp_events")
        xp_insert(db, evs)
        now = time.time()
        for aid in sorted(set(old) | set(new) | {r[0] for r in db.execute("SELECT account_id FROM levels")}):
            level_write(db, aid, now, live=False)
    return 0
