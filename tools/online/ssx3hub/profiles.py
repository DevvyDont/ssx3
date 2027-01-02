"""A rider's profile: its stats, records and recent races as others see them, and the rider's own choices (docs/online/
RANKED.md 6).
"""
import os
import time
import urllib.error
import urllib.parse
import urllib.request

from . import (
    accounts, achievement_store, career, career_boards, core, courses, levels, ranked_queue, ranked_rating, records,
    replays)


# ---- the profile (RANKED.md 6.1, 6.2) ----

def prefs_of(acc):
    """ACC's profile prefs (the account's settings in the hub's state, RANKED.md 7.1)."""
    p = getattr(acc, "prefs", None)
    return dict(levels.PREFS_DEFAULT, **(p or {}))


def profile_hidden(acc, viewer):
    """Whether ACC's stats are hidden from VIEWER (an account id or None): never from the rider; from everyone else
    until the website's prefs are imported (S.prefs_imported_at: the review's B1), then by the rider's choice."""
    if viewer is not None and viewer == acc.id:
        return False
    return not core.S.prefs_imported_at or bool(prefs_of(acc)["hidden"])


def owned_unlocks(db, aid):
    out = {"title": [], "frame": [levels.FRAME_PLAIN], "banner": []}
    out.update({k: [] for k in achievement_store.LOOK_KINDS + (achievement_store.BANNER_DB,)})     # round ACHUB
    for r in db.execute("SELECT kind, id FROM unlocks WHERE account_id = ? ORDER BY at, kind, id", (aid,)):
        out.setdefault(r[0], []).append(r[1])
    if aid in achievement_store.lent(db):       # (the operator's `cosmetics WHO on`)
        for kind, i in sorted(achievement_store.every_look()):
            if i not in out.setdefault(kind, []):
                out[kind].append(i)
    return out


def achievement_of(run_key):
    """An achievement's XP row's run_key ("ach:ID:STEP") as {id, step}."""
    _, aid, step = run_key.split(":")
    return {"id": aid, "step": int(step)}


def shown_title(prefs, owned, level):
    if prefs["title"] and prefs["title"] in owned["title"]:
        return prefs["title"]
    best = [tid for lv, tid, _ in levels.LEVEL_TITLES if level >= lv and tid in owned["title"]]
    return best[-1] if best else None


def shown_frame(prefs, owned, level):
    if prefs["frame"] and prefs["frame"] in owned["frame"]:
        return prefs["frame"]
    best = [fid for lv, fid, _ in levels.FRAMES if level >= lv and fid in owned["frame"]]
    return best[-1] if best else levels.FRAME_PLAIN


def next_unlock(level):
    """The next unlock by level above LEVEL: the ranked gate (only with --ranked-queue: round UR, RANKED.md 19.4), a
    title, a frame or a banner (the lowest level)."""
    cands = [(lv, "title", tid, name) for lv, tid, name in levels.LEVEL_TITLES if lv > level]
    cands += [(lv, "frame", fid, name) for lv, fid, name in levels.FRAMES if lv > level]
    cands += [(lv, "banner", str(6 + i), f"Banner {6 + i}") for i, lv in enumerate(levels.BANNER_LEVELS) if lv > level]
    if getattr(core.ARGS, "ranked_queue", False) and level < ranked_rating.ranked_gate():
        cands.append((ranked_rating.ranked_gate(), "ranked", "ranked", "Ranked"))
    if not cands:
        return None
    lv, kind, uid, name = min(cands, key=lambda c: (c[0], ("ranked", "title", "frame", "banner").index(c[1])))
    return {"level": lv, "kind": kind, "id": uid, "name": name}


def course_title(row):
    """A course's name for a stats row (pack, location, board, title)."""
    b = records.BOARDS.get(row["board"] or "")
    if b:
        return b["title"]
    loc, pack = row["location"], row["pack"]
    if (pack is None or pack < 0) and isinstance(loc, int) and 0 <= loc < len(records.COURSE_TITLES):
        return records.COURSE_TITLES[loc]
    return row["title"] or ""


def stats_rows(db, aid):
    """AID's recorded matches (non-test, finished or ended; voided matches left out) with its row in each, newest
    first."""
    whole, one = levels.xp_voids(db)
    rows = db.execute("SELECT r.*, rr.slot, rr.place AS rplace, rr.finished AS rfin, rr.auto AS rauto, rr.ride_ms AS "
                      "rride, rr.time_ms AS rtime, rr.score AS rscore, rr.match_total AS rtotal, rr.character AS rchar "
                      "FROM race_riders rr JOIN races r USING (run_key) WHERE rr.account_id = ? AND r.outcome IN "
                      "('finished', 'ended') AND COALESCE(r.board_why, '') NOT LIKE ? ORDER BY r.ended_at DESC, "
                      "r.run_key DESC", (aid, levels.XP_TEST_RACE + "%")).fetchall()
    return [r for r in rows if r["run_key"] not in whole and (r["run_key"], aid) not in one]


def rider_minutes(r):
    return r["rride"] / 60000.0 if r["rride"] is not None else levels.race_minutes(r, {"auto": r["rauto"]})


def profile_json(acc, viewer=None, private=False, season=None):
    """The profile (RANKED.md 6.2) of ACC as VIEWER (an account id, or None) sees it: never an account id; the level
    only for others (no XP numbers); totals, courses and recent null while hidden (profile_hidden). PRIVATE (the
    rider's own /v1/me/profile, or the internal mirror for the rider): the level's numbers, the XP lines, the owned
    unlocks, the prefs. SEASON: the ranks' season (None: the open one; unknown: 404)."""
    rec = records.RECORDS
    you = viewer is not None and viewer == acc.id
    hidden = profile_hidden(acc, viewer)
    prefs = prefs_of(acc)
    with rec.mu:
        db = rec.db
        if season and not db.execute("SELECT 1 FROM seasons WHERE id = ?", (season,)).fetchone():
            raise core.Fail(404, "not_found", "No such season.")
        lrow = db.execute("SELECT xp, level FROM levels WHERE account_id = ?", (acc.id,)).fetchone()
        xp = lrow[0] if lrow else 0
        level, into, need = levels.level_of(xp)
        owned = owned_unlocks(db, acc.id)
        rows = stats_rows(db, acc.id)
        chars = {}
        for r in rows:
            if r["rchar"] is not None and r["rchar"] >= 0:
                chars[r["rchar"]] = chars.get(r["rchar"], 0) + 1
        main = max(sorted(chars), key=lambda c: chars[c]) if chars else None
        feat = None
        if prefs["featured_run"] is not None:
            fr = db.execute("SELECT board, id FROM runs WHERE id = ? AND account_id = ? AND removed_at IS NULL",
                            (prefs["featured_run"], acc.id)).fetchone()
            feat = {"board": fr["board"], "run_id": fr["id"]} if fr else None
        ranked = ranked_queue.ranked_block(db, acc, level, season)
        xp_lines = [{"at": records.iso(e["at"]),
                     "run_key": e["run_key"] if e["reason"] != achievement_store.REASON else None, "reason": e["reason"],
                     "xp": e["xp"]}
                    | ({"achievement": achievement_of(e["run_key"])} if e["reason"] == achievement_store.REASON else {})
                    for e in db.execute("SELECT * FROM xp_events WHERE account_id = ? AND voided = 0 ORDER BY at DESC, "
                                        "id DESC LIMIT 20", (acc.id,))] if private else []
        run_xp = {r[0]: r[1] for r in db.execute("SELECT run_key, SUM(xp) FROM xp_events WHERE account_id = ? AND "
                                                 "voided = 0 GROUP BY run_key", (acc.id,))} if private else {}
        humans_in = {}
        riders_in = {}
        for r in db.execute("SELECT run_key, COUNT(*), SUM(account_id IS NOT NULL) FROM race_riders WHERE run_key IN "
                            "(SELECT run_key FROM race_riders WHERE account_id = ?) GROUP BY run_key", (acc.id,)):
            riders_in[r[0]], humans_in[r[0]] = r[1], r[2]
        ach = achievement_store.achievements_json(db, acc.id, prefs, hidden=hidden)   # round ACHUB
        cstats = db.execute("SELECT * FROM course_stats WHERE account_id = ?", (acc.id,)).fetchall()
        rated = {r["run_key"]: r for r in db.execute(       # round R2: each rated match's RP change (none in placement;
            "SELECT run_key, SUM(rp1 - rp0) AS rp_change, SUM(rp_place) AS rp_place, SUM(rp_catch_up) AS rp_catch_up "
            "FROM rating_events WHERE account_id = ? AND rp0 IS NOT NULL AND rp1 IS NOT NULL GROUP BY run_key",
            (acc.id,))}                                     # round UR: a heats series' heats summed)
        placing, counts = {}, {}                        # round R5A: each placement match's number ("Placement 3 / 5")
        for r in db.execute("SELECT e.run_key, e.ladder, s.params, s.carried_from, s.id AS season FROM rating_events e "
                            "JOIN seasons s ON s.id = e.season WHERE e.account_id = ? AND e.rp0 IS NULL ORDER BY e.id",
                            (acc.id,)).fetchall():
            k = (r["ladder"], r["season"])
            if k not in counts:
                counts[k] = [0, ranked_queue.placement_need(db, acc.id,
                                                            ranked_rating.season_params(r["params"], r["ladder"]), r)]
            counts[k][0] += 1
            placing[r["run_key"]] = (min(counts[k][0], counts[k][1]), counts[k][1])
    epoch = rec.epoch
    tid = shown_title(prefs, owned, level)
    rider = {"name": acc.name, "deleted": False, "you": you, "member_since": records.iso(acc.created),
             "title": {"id": tid, "name": levels.TITLE_NAMES.get(tid, tid)} if tid else None,
             "frame": shown_frame(prefs, owned, level),
             "banner": prefs["banner"] if str(prefs["banner"]) in owned["banner"] else 0,
             "main_character": main, "main_character_name": courses.NAMES[main] if main is not None else None,
             "featured": feat, "hidden": hidden if not you else bool(prefs["hidden"])}
    rider["look"] = achievement_store.look_json(acc)
    bests = records.bests_json(acc.id, epoch)["bests"]
    order = list(records.BOARDS)
    top = sorted(bests, key=lambda b: (b["rank"], order.index(b["board"]) if b["board"] in order else 9999))[:5]
    out = {"rider": rider, "level": {"level": level}, "ranked": ranked,
           "totals": None, "records": {"top": top, "total": len(bests)}, "courses": None, "recent": None,
           "achievements": ach}
    if private:
        out["level"].update({"xp": xp, "into_level": into, "level_xp": need, "next_unlock": next_unlock(level)})
    if not hidden:
        races = rows
        play = [r for r in races if r["event"] != "freeride"]
        done = [r for r in play if r["outcome"] == "finished" and r["rfin"] and not r["rauto"]]
        fav = {}
        for r in races:
            k = (r["pack"], r["location"], r["engine"] or "", r["event"])
            fav.setdefault(k, [0, r])[0] += 1
        fk = max(fav.items(), key=lambda kv: (kv[1][0], -races.index(kv[1][1])))[1][1] if fav else None
        nheats = 0
        if play:
            with rec.mu:
                nheats = rec.db.execute("SELECT COUNT(*) FROM race_heats h JOIN race_riders rr ON rr.run_key = "
                                        "h.run_key AND rr.slot = h.slot JOIN races r ON r.run_key = h.run_key WHERE "
                                        "rr.account_id = ? AND r.event != 'freeride' AND r.outcome IN ('finished', "
                                        "'ended') AND COALESCE(r.board_why, '') NOT LIKE ?",
                                        (acc.id, levels.XP_TEST_RACE + "%")).fetchone()[0]
        out["totals"] = {"races": len(races), "heats": nheats, "finished": len(done),
                         "wins": sum(1 for r in done if r["rplace"] == 1),
                         "podiums": sum(1 for r in done if r["rplace"] is not None and r["rplace"] <= 3),
                         "ride_minutes": int(sum(rider_minutes(r) for r in play) + 0.5),
                         "free_ride_minutes": int(sum(rider_minutes(r) for r in races if r["event"] == "freeride")
                                                  + 0.5),
                         "courses": len({(r["pack"], r["location"], r["engine"] or "") for r in races}),
                         "first_race_at": records.iso(min(r["started_at"] for r in races)) if races else None,
                         "last_race_at": records.iso(max(r["ended_at"] or r["started_at"] for r in races)) if races
                         else None,
                         "favourite": None if fk is None else {"board": fk["board"], "title": course_title(fk),
                                                               "event": fk["event"]}}
        bmap = {b["board"]: b for b in bests}
        played = []
        for c in sorted(cstats, key=lambda c: (-c["races"], -(c["last_at"] or 0))):
            ssx3 = c["pack"] is None or c["pack"] < 0
            b = bmap.get(c["board"] or "")
            played.append({"game": records.game_of(c["pack"]), "pack": c["pack"], "location": c["location"],
                            "code": records.LOCATION_CODES[c["location"]] if ssx3
                           and 0 <= c["location"] < len(records.LOCATION_CODES)
                            else "", "title": course_title(c), "event": c["event"], "board": c["board"],
                            "races": c["races"], "finished": c["finished"] or 0, "wins": c["wins"] or 0,
                            "podiums": c["podiums"] or 0, "minutes": round(c["minutes"] or 0.0, 1),
                            "best": None if b is None else {"value": b["value"], "kind": b["kind"], "rank": b["rank"],
                                                            "entries": b["entries"], "run_id": b["run_id"]},
                            "last_at": records.iso(c["last_at"])})
        out["courses"] = played
        recent = []
        codes = replays.replay_codes([r["run_key"] for r in races[:10]])  # round RP2: each match's replay code
        for r in races[:10]:
            timed = r["event"] in records.TIME_EVENTS
            fin = r["rfin"] and not r["rauto"]
            value = (r["rtime"] if timed and fin and (r["rtime"] or -1) > 0 else None) if timed else (
                r["rtotal"] if r["rtotal"] is not None else r["rscore"] if (r["rscore"] or -1) >= 0 else None)
            item = {"run_key": r["run_key"], "at": records.iso(r["ended_at"] or r["started_at"]),
                    "title": course_title(r),
                    "event": r["event"], "format": r["format"] or "", "ranked": r["ranked"], "place": r["rplace"],
                    "humans": humans_in.get(r["run_key"], r["humans"]), "riders": riders_in.get(r["run_key"], 0),
                    "value": None if r["event"] == "freeride" else value,
                    "kind": None if r["event"] == "freeride" else "time_ms" if timed else "score",
                    "rp_change": None, "rp_place": None, "rp_catch_up": None, "placement": None,
                    "replay": codes.get(r["run_key"])}
            ev = rated.get(r["run_key"])
            if ev is not None:
                item.update(rp_change=ev["rp_change"], rp_place=ev["rp_place"], rp_catch_up=ev["rp_catch_up"])
            pl = placing.get(r["run_key"])
            item["placement"] = None if pl is None else {"played": pl[0], "of": pl[1]}
            if private:
                item["xp"] = run_xp.get(r["run_key"], 0)
            recent.append(item)
        out["recent"] = recent
    if career.CTM is not None:                                  # round K19: a --ctm hub's; hidden as the totals are
        with rec.mu:
            out["medals_won"] = None if hidden else career_boards.ctm_medals_json(rec.db, acc.id)
    if private:
        cd = ranked_rating.RM.cooldown.get(acc.id)              # round R2: a ranked cooldown, both ladders
        out["private"] = {"xp_lines": xp_lines,
                          "cooldowns": {"until": records.iso(cd[0]), "reason": cd[1]} if cd and cd[0] > time.time()
                          else None,
                          "owned": {"titles": owned["title"], "frames": owned["frame"],
                                    "banners": sorted(int(b) for b in owned["banner"]),
                                    "banner_ids": owned[achievement_store.BANNER_DB],
                                    **{k + "s": owned[k] for k in achievement_store.LOOK_KINDS}},
                          "prefs": prefs}
    return out


def prefs_set(acc, body):
    """PUT /v1/me/profile/prefs and the internal PUT .../profile-prefs (RANKED.md 6.2): any subset of hidden (bool),
    title / frame (an owned id; null: the default), banner (an owned number), featured_run (the rider's own run on a
    board, not removed; null: none). Round ACHUB: trail / nameplate / mark / card (an owned id; null: none), banner_id
    (an achievement's banner: it shows instead of the number; null, or choosing a number: the number again), shown (up
    to three achievements the rider has). Under LOCK. @return (prefs, changed), or raises 400"""
    opt = (str, type(None))
    kinds = {"hidden": (bool,), "title": opt, "frame": opt, "banner": (int,), "featured_run": (int, type(None)),
             "banner_id": opt, "shown": (list,), **dict.fromkeys(achievement_store.LOOK_KINDS, opt)}
    for k, v in body.items():
        if k not in kinds:
            raise core.Fail(400, "bad_request", f"Unknown field {k[:40]!r}.")
        if (isinstance(v, bool) and bool not in kinds[k]) or not isinstance(v, kinds[k]):
            raise core.Fail(400, "bad_request", f"Bad field {k}.")
    owned = {"title": [], "frame": [levels.FRAME_PLAIN], "banner": [str(k) for k in range(6)],
             achievement_store.BANNER_DB: [], **{k: [] for k in achievement_store.LOOK_KINDS}}
    shown = not body.get("shown")
    if records.RECORDS is not None:
        with records.RECORDS.mu:
            owned = owned_unlocks(records.RECORDS.db, acc.id)
            shown = shown or achievement_store.shown_ok(records.RECORDS.db, acc.id, body["shown"])
            if body.get("featured_run") is not None and not records.RECORDS.db.execute(
                    "SELECT 1 FROM runs WHERE id = ? AND account_id = ? AND removed_at IS NULL",
                    (body["featured_run"], acc.id)).fetchone():
                raise core.Fail(400, "bad_request", "featured_run: one of your own runs on a board.")
    elif body.get("featured_run") is not None:
        raise core.Fail(400, "bad_request", "featured_run: one of your own runs on a board.")
    if body.get("title") is not None and body["title"] not in owned["title"]:
        raise core.Fail(400, "bad_request", "title: a title you have earned.")
    if body.get("frame") is not None and body["frame"] not in owned["frame"]:
        raise core.Fail(400, "bad_request", "frame: a frame you have earned.")
    if "banner" in body and str(body["banner"]) not in owned["banner"]:
        raise core.Fail(400, "bad_request", "banner: a banner you have earned.")
    for k, kind in [(k, k) for k in achievement_store.LOOK_KINDS] + [("banner_id", achievement_store.BANNER_DB)]:
        if body.get(k) is not None and body[k] not in owned[kind]:
            raise core.Fail(400, "bad_request", f"{k}: one you have earned.")
    if not shown:
        raise core.Fail(400, "bad_request", "shown: up to three achievements you have.")
    before = prefs_of(acc)
    after = dict(before, **{"banner_id": None} if "banner" in body else {})
    after.update(body)
    acc.prefs = after
    changed = after != before
    if changed:
        accounts.save_state()
    return after, changed


def import_profile_prefs(path):
    """--import-profile-prefs WEB_DB (RANKED.md 6.5; R4's deployment, run once with the hub stopped): web.db's
    profile_prefs (races_public 0: the rider keeps their races private on the website), read-only, merged into the
    accounts' prefs so that any hide wins (a rider hidden on the website or in the game stays hidden), then
    S.prefs_imported_at set: from then on each rider's own choice decides. @return (riders hidden by the website,
    accounts hidden now)"""
    import sqlite3
    db = sqlite3.connect(f"file:{urllib.parse.quote(path)}?mode=ro", uri=True)
    try:
        private = {int(r[0]) for r in db.execute("SELECT account_id FROM profile_prefs WHERE races_public = 0")}
    finally:
        db.close()
    hid = 0
    for acc in core.S.accounts.values():
        p = prefs_of(acc)
        if acc.id in private and not p["hidden"]:
            p["hidden"] = True
            hid += 1
        acc.prefs = p
    core.S.prefs_imported_at = time.time()
    accounts.save_state()
    n = sum(1 for a in core.S.accounts.values() if prefs_of(a)["hidden"])
    core.log(
        f"profile prefs: imported from {os.path.basename(path)}: {len(private)} private on the website, {hid} newly "
        f"hidden; {n} of {len(core.S.accounts)} accounts hidden; each rider's own choice from now on")
    return len(private), n
