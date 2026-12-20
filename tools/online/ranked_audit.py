#!/usr/bin/env python3
"""ranked_audit.py: a hub's ranked and XP numbers checked from its records file against ranked_sim.py (round R5C;
docs/online/RANKED.md 3-5, the end-to-end ranked check; round UR: v3, section 19). Standard library only; reads the
file, never writes it.

    ranked_audit.py RESULTS_DB          (hub_stub.py's results.db: --records, or results.db beside --state)

1. The ratings: every rated result in rating_events (a match, or each heat of a heats series), oldest first,
   replayed with ranked_sim.py's own maths (play: rate_riders, the pairs' place scores and expectations, points with
   v3's gap rule, round RP's +1 floor and round RP2's halves (above the middle +1 at least, below it -1 at most),
   target; Params' defaults: the hub's RANKED_PARAMS; a file rated before round RP differs where a capped sole first
   got less than +1, one rated before round RP2 where a place above the middle lost points or one below it gained
   them) from a new rider's Ladder, a lobby's results through v3's
   guard (each pair's first 5 lobby results in an XP day, counted here from the events themselves);
   each no-show's RP penalty (penalties: only the ranked queue's take RP) in time order. Per match and rider: the
   hub's mu and sigma before and after (to 1e-9), RP (exact; placement at the 5th, its RP rounded to whole points as
   the hub does), and the shown change's two parts (place + catch-up) adding up to the replay's change. The final
   ratings rows too.
2. The XP: every race's xp_events against the v2 table (RANKED.md 5.1; ranked_sim.py's XP) computed here from its
   race_riders and race_heats rows: riding by each heat's ride_ms (so an idle stretch pays nothing), the finish, beat
   and win shares, the match line, x (1 + 0.1 per other human) or the solo half (v3: no ranked x1.25), the day's
   firsts (the
   day from 10:00 UTC), discovery once per board; nothing for a rider who left or a no-show, and a no-show no human
   for the others (the humans' multiplier, beat, win). Rank-up lines (the boards'
   history) are shown, not recomputed. The levels: each account's XP and level on the curve (level_of).
3. The rules around a match (v3): a finished rated match ('ok') with rating events for its humans but the no-shows
   (a lobby's: those the guard left in); one not finished, no rating events; in Quick Match each no-show and each
   rider who left a penalty row (no RP) with Quick Match's cooldown (none, 5, 15, 60 min: the first, second, third,
   later in 24 h); in a lobby none; the ranked queue's (--ranked-queue: -20 RP for a placed no-show, 5 / 15 / 60 from
   the first) accepted too.
Prints a table per match and a RESULT line; exit 1 on any difference.
"""
import argparse
import importlib.util
import os
import sqlite3
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
COOLDOWN_S = (300, 900, 3600)          # the ranked queue's (--ranked-queue)
QM_COOLDOWN_S = (0, 300, 900, 3600)     # v3: Quick Match's, from the second leave in 24 h
NO_SHOW_RP = 20
DAY_OFFSET = 10 * 3600


def load_sim():
    spec = importlib.util.spec_from_file_location("ranked_sim", os.path.join(HERE, "ranked_sim.py"))
    rs = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(rs)
    return rs


def audit(db, rs, out=print):  # noqa: C901
    """The three checks on DB (sqlite3, Row factory). @return the differences, as strings."""
    bad = []
    names = {r[0]: r[1] for r in db.execute("SELECT account_id, name_at_time FROM race_riders WHERE account_id IS "
                                            "NOT NULL ORDER BY run_key")}

    def nm(aid):
        return names.get(aid, str(aid))

    # ---- 1. the ratings ----
    p = rs.Params()
    lads = {}
    runs, first = {}, {}
    heat_col = "heat" in [c[1] for c in db.execute("PRAGMA table_info(rating_events)")]
    for e in db.execute("SELECT * FROM rating_events ORDER BY id"):
        k = (e["run_key"], e["heat"] if heat_col else 0)
        runs.setdefault(k, []).append(e)
        first.setdefault(k, (e["at"], e["id"]))
    lobby = {r[0]: bool(r[1]) for r in db.execute("SELECT run_key, from_lobby FROM races")}
    rseason = {r[0]: r[1] for r in db.execute("SELECT run_key, season FROM races")}
    carried = {r[0]: r[1] for r in db.execute("SELECT id, carried_from FROM seasons")}

    def ladder_of(aid, lad, season):
        """A rider's Ladder in SEASON: new, or the soft reset of its final in the season this one carried from
        (RANKED.md 3.5: the centre the closing season's mean mu over its placed riders on the ladder)."""
        k = (aid, lad, season)
        if k not in lads:
            old = lads.get((aid, lad, carried.get(season)))
            x = lads[k] = rs.Ladder(p)
            if old is not None:
                pm = [v.mu for kk, v in lads.items() if kk[1:] == (lad, carried[season]) and v.placed]
                x.mu, x.sigma, x.placed = old.mu, old.sigma, old.placed
                rs.soft_reset(x, p, keep=0.75, sigma_min=4.0, placement=3 if old.placed else p.placement,
                              centre=sum(pm) / len(pm) if pm else p.mu)
        return lads[k]
    guard = {}
    pens = db.execute("SELECT * FROM penalties ORDER BY id").fetchall()
    seq = sorted([(first[k][0], 0, first[k][1], "run", k) for k in runs]
                 + [(x["at"], 1, x["id"], "pen", x) for x in pens], key=lambda t: t[:3])
    out("== the ratings: the hub against ranked_sim.py's replay")
    for _, _, _, kind, obj in seq:
        if kind == "pen":
            st = lads.get((obj["account_id"], obj["ladder"], rseason.get(obj["run_key"])))
            if st is not None and st.placed and obj["rp"]:
                st.rr = max(0.0, st.rr + obj["rp"])
            out(f"  {obj['kind']}: {nm(obj['account_id'])} on {obj['ladder']}, RP {obj['rp']:+d}, cooldown "
                f"{int(round(obj['until'] - obj['at']))} s")
            continue
        rows = sorted(runs[obj], key=lambda e: e["slot"])
        lad = rows[0]["ladder"]
        xs = [ladder_of(e["account_id"], lad, e["season"]) for e in rows]
        day = (lad, rows[0]["season"], int((rows[0]["at"] - DAY_OFFSET) // 86400))
        ids = [e["account_id"] for e in rows]
        mask = rs.guard_mask(guard, day, ids, p) if lobby.get(obj[0]) else None
        for e, x in zip(rows, xs):
            if abs(e["mu0"] - x.mu) > 1e-9 or abs(e["sigma0"] - x.sigma) > 1e-9 or \
                    (x.placed and e["rp0"] != int(x.rr)):
                bad.append(f"{obj}: {nm(e['account_id'])}'s rating before the match differs from the replay's")
        deltas = rs.play(xs, [e["place"] for e in rows], p, mask)
        if mask is not None:
            rs.guard_count(guard, day, [a for a, m in zip(ids, mask) if any(m)])
        out(f"  {lad} {obj[0]}{f' heat {obj[1]}' if obj[1] else ''}: {len(rows)} rated, places "
            f"{[e['place'] for e in rows]}{' (a lobby)' if mask is not None else ''}")
        for e, x, d in zip(rows, xs, deltas):
            if d is None and x.placed and x.matches == p.placement:
                x.rr = float(int(x.rr + 0.5))   # the hub keeps whole points (RANKED.md 13.2)
            ok = abs(e["mu1"] - x.mu) < 1e-9 and abs(e["sigma1"] - x.sigma) < 1e-9 \
                and (e["rp1"] == int(x.rr) if x.placed else e["rp1"] is None) \
                and (d is None or e["rp_place"] is not None and e["rp_place"] + e["rp_catch_up"] == d)
            if not ok:
                bad.append(f"{obj}: {nm(e['account_id'])}: the hub's mu {e['mu1']:.9f} sigma {e['sigma1']:.9f} RP "
                           f"{e['rp1']} (place {e['rp_place']}, catch-up {e['rp_catch_up']}); the replay's "
                           f"{x.mu:.9f} {x.sigma:.9f} {int(x.rr) if x.placed else None} ({d})")
            shown = f"placement {x.matches} / {p.placement}" if not x.placed else \
                f"placed: {rs.label(x.rr)} {int(x.rr)}" if d is None else \
                f"{d:+d} (place {e['rp_place']:+d}, catch-up {e['rp_catch_up']:+d}): {rs.label(x.rr)} {int(x.rr)}"
            out(f"    {nm(e['account_id']):12} place {e['place']}  mu {e['mu0']:6.3f} -> {e['mu1']:6.3f}  sigma "
                f"{e['sigma0']:.3f} -> {e['sigma1']:.3f}  e {e['expected']:+.3f}  {shown}  {'ok' if ok else 'DIFF'}")
    for r in db.execute("SELECT * FROM ratings ORDER BY ladder, account_id"):
        x = lads.get((r["account_id"], r["ladder"], r["season"]))
        ok = x is not None and abs(x.mu - r["mu"]) < 1e-9 and abs(x.sigma - r["sigma"]) < 1e-9 \
            and r["matches"] == x.matches and bool(r["placed"]) == x.placed and (not x.placed or r["rp"] == int(x.rr))
        out(f"  final: {r['ladder']:7} {r['season']:8} {nm(r['account_id']):12} mu {r['mu']:.3f} sigma "
            f"{r['sigma']:.3f} RP {r['rp']} placed {r['placed']} matches {r['matches']} wins {r['wins']}  "
            f"{'ok' if ok else 'DIFF'}")
        if not ok:
            bad.append(f"the ratings row of {nm(r['account_id'])} ({r['ladder']}, {r['season']}) differs from the "
                       "replay")

    # ---- 2. the XP ----
    T = rs.XP
    out("== the XP: the hub's xp_events against the v2 table here")
    boards, firsts, wins = set(), set(), set()
    for race in db.execute("SELECT * FROM races ORDER BY ended_at, run_key").fetchall():
        rk = race["run_key"]
        riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (rk,)).fetchall()
        heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (rk,)).fetchall()
        humans = [r for r in riders if r["account_id"] is not None]
        if not humans:
            continue
        hub = {(e["account_id"], e["reason"], e["heat"]): e["xp"] for e in db.execute(
            "SELECT * FROM xp_events WHERE run_key = ? AND voided = 0", (rk,))}
        mine = {}
        absent = {r["slot"] for r in humans if r["no_show"]}     # a no-show is no human in the match (5.1)
        n = int(race["humans"] or 0) - len(absent)
        others = n - 1
        mult = 1 + T["humans_step"] * others if others else T["solo"]
        day = int(((race["ended_at"] or 0) - DAY_OFFSET) // 86400)
        for r in humans:
            aid = r["account_id"]
            if race["outcome"] not in ("finished", "ended") or r["left_match"] or r["no_show"]:
                continue

            def put(reason, v, heat):
                v = int(v + 0.5) if v > 0 else 0
                if v:
                    mine[(aid, reason, heat)] = v
            fin_any = False
            for h in (h for h in heats if h["slot"] == r["slot"]):
                ride = T["per_min"] * (h["ride_ms"] or 0) / 60000.0
                fin = not h["dnf"] and not h["auto"]
                fin_any = fin_any or fin
                put("ride", ride * mult, h["heat"])
                if fin and race["outcome"] == "finished":
                    put("finish", ride * T["finish_share"] * mult, h["heat"])
                    riv = [x for x in heats if x["heat"] == h["heat"] and x["slot"] < int(race["humans"] or 0)
                           and x["slot"] not in absent and x["slot"] != r["slot"]]
                    beaten = sum(1 for x in riv if x["place"] is not None and x["place"] > h["place"])
                    put("beat", ride * T["beat_share"] * beaten * mult, h["heat"])
                    if riv and beaten == len(riv):
                        put("win", ride * T["win_share"] * mult, h["heat"])
            if race["outcome"] == "finished" and r["finished"] and not r["auto"]:
                put("match", T["match"] * mult, None)
                if others:
                    won = all(x["place"] is not None and x["place"] > r["place"] for x in humans
                              if x is not r and x["slot"] not in absent)
                    if (aid, day) not in firsts:
                        firsts.add((aid, day))
                        put("day_first", T["day_first"], None)
                    if won and (aid, day) not in wins:
                        wins.add((aid, day))
                        put("day_win", T["day_win"], None)
            if race["board"] and fin_any and (aid, race["board"]) not in boards:
                boards.add((aid, race["board"]))
                put("discovery", T["discovery"], None)
            if (aid, "rank_up", None) in hub:
                mine[(aid, "rank_up", None)] = hub[(aid, "rank_up", None)]
        out(f"  race {race['race_id']}: {race['title']} ({race['event']}, {race['ranked'] or 'unranked'}, "
            f"{race['outcome']}, {n} humans: x{mult:.3f})")
        for r in humans:
            aid = r["account_id"]
            hk = {k: v for k, v in hub.items() if k[0] == aid}
            mk = {k: v for k, v in mine.items() if k[0] == aid}
            lines = ", ".join(f"{k[1]}{'' if k[2] is None else ' h%d' % k[2]} {v}"
                              for k, v in sorted(hk.items(), key=lambda kv: (kv[0][2] or 99, kv[0][1])))
            out(f"    {nm(aid):12} slot {r['slot']} place {r['place']} finished {r['finished']} auto {r['auto']} "
                f"left {r['left_match']} no-show {r['no_show']}; ride {r['ride_ms']} bot {r['bot_ms']} idle "
                f"{r['idle_ms']} ms: +{sum(hk.values())} ({lines or 'nothing'})  {'ok' if hk == mk else 'DIFF'}")
            if hk != mk:
                bad.append(f"race {race['race_id']}: {nm(aid)}'s XP: the hub {sorted(hk.items())}, here "
                           f"{sorted(mk.items())}")
    for r in db.execute("SELECT * FROM levels ORDER BY account_id"):
        xp = db.execute("SELECT COALESCE(SUM(xp), 0) FROM xp_events WHERE account_id = ? AND voided = 0",
                        (r["account_id"],)).fetchone()[0]
        lv = rs.level_of(xp)[0]
        ok = r["xp"] == xp and r["level"] == lv
        out(f"  level: {nm(r['account_id']):12} {r['xp']} XP, level {r['level']} (the curve: {lv})  "
            f"{'ok' if ok else 'DIFF'}")
        if not ok:
            bad.append(f"{nm(r['account_id'])}'s level")

    # ---- 3. the rules around a match ----
    out("== the rules around each rated match")
    for race in db.execute("SELECT * FROM races WHERE ranked IS NOT NULL OR run_key IN (SELECT run_key FROM "
                           "penalties) ORDER BY started_at, run_key").fetchall():
        rk = race["run_key"]
        riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? AND account_id IS NOT NULL", (rk,)).fetchall()
        rated = {e["account_id"] for e in db.execute("SELECT account_id FROM rating_events WHERE run_key = ?", (rk,))}
        noshow = {r["account_id"] for r in riders if r["no_show"]}
        pen = {x["account_id"]: x for x in db.execute("SELECT * FROM penalties WHERE run_key = ?", (rk,))}
        want = {r["account_id"] for r in riders} - noshow
        why = []
        if race["outcome"] == "finished" and race["ranked"]:
            if race["rated"] != "ok" or not rated <= want or (not race["from_lobby"] and len(want) >= 2
                                                              and rated != want):
                why.append(f"rated {race['rated']}, {len(rated)} rating events for {len(want)} riders")
        elif rated:
            why.append(f"{race['outcome']} but {len(rated)} rating events")
        leavers = noshow | ({x["account_id"] for x in riders if x["left_match"]} if race["outcome"] == "finished"
                            else set())
        for aid in leavers if not race["from_lobby"] else ():
            x = pen.get(aid)
            kind = "no_show" if aid in noshow else "leave"
            if x is None or x["kind"] != kind:
                why.append(f"{nm(aid)}: no {kind} penalty")
                continue
            before = db.execute("SELECT COUNT(*) FROM penalties WHERE account_id = ? AND id < ? AND at > ?",
                                (aid, x["id"], x["at"] - 86400)).fetchone()[0]
            cd = x["until"] - x["at"]
            queue = x["rp"] != 0 or abs(cd - COOLDOWN_S[min(before, 2)]) <= 1     # (the ranked queue's rules)
            if abs(cd - QM_COOLDOWN_S[min(before, 3)]) > 1 and not queue:
                why.append(f"{nm(aid)}: a cooldown of {cd:.0f} s")
            if kind == "no_show" and x["rp"] not in (0, -NO_SHOW_RP):
                why.append(f"{nm(aid)}: a no-show's RP {x['rp']}")
        if race["from_lobby"] and pen:
            why.append(f"a lobby's match with {len(pen)} penalties")
        out(f"  race {race['race_id']} ({race['ranked'] or 'not rated'}, {race['outcome']}, {race['humans']} humans"
            f"{', a lobby' if race['from_lobby'] else ''}): {len(rated)} rated, no-shows "
            f"{sorted(nm(a) for a in noshow) or '-'}, penalties "
            f"{sorted((nm(a), x['kind'], x['rp']) for a, x in pen.items()) or '-'}  {'ok' if not why else 'DIFF'}")
        bad += [f"race {race['race_id']}: {w}" for w in why]
    return bad


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("db", help="the hub's results.db")
    a = ap.parse_args(argv)
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    db.row_factory = sqlite3.Row
    if not db.execute("SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = 'race_riders'").fetchone():
        ap.error(f"{a.db}: no hub records (copy a live file with its -wal, or after the hub stops)")
    bad = audit(db, load_sim())
    print("RESULT: " + ("OK" if not bad else "DIFF\n  " + "\n  ".join(bad)))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
