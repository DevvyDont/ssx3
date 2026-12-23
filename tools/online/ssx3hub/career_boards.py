"""Online Conquer the Mountain's records: a career event's runs on the leaderboards, medals, the progress boards, and the
season's wipe (--ctm-wipe).
"""
import json
import os
import re
import struct
import time
import types

from . import (
    accounts, career, career_sessions, career_store, core, courses, gear, levels, races, ranked_rating, records)


# ---- round K8: boards and progress (CTM3_TECH.md 7, 11; CTM3.md answers 6, 22; HUB.md 77) ------------------------
# A career event (an event segment: round K3's Race) goes into the records as a race of kind 'ctm' (races.kind, a
# column a --ctm hub adds): its heats, riders and XP as a match's (never rated: it gets no ladder), each heat the player
# finished a run on the course's open board (the user's answer 22: the open boards, tagged Career / Co-op), the input
# log (version 3: the careers inside) kept when a run enters the top 10. The progress boards (career_progress) rank
# the careers themselves. The alpha's wipe (--ctm-wipe) is the operator's job at the first public season.

CTM_EVENT_HEAT_RE = re.compile(r"\[ctm\] event heat (\d+) \(segment heat (\d+)\) over at race tick (\d+): place (\d+), "
                               r"(time|score) (-?\d+); next heat (-?\d+); ([^;]*); riders (.*)")
CTM_EVENT_RIDER_RE = re.compile(r"(\d+): c(-?\d+) p(\d+) ([ts])(-?\d+)")    # (round K3d: s, a Freestyle score)
CTM_MEDAL_RE = re.compile(r"medal (platinum|gold|silver|bronze|no medal)")
CTM_PARTNER_MEDAL_RE = re.compile(r"partner medal (platinum|gold|silver|bronze|no medal)")   # round K11: co-op
CTM_RECORD_COLUMNS = (("races", "kind", "TEXT"), ("race_riders", "career", "TEXT"))
CTM_MEDAL_POINTS = {"platinum": 4, "gold": 3, "silver": 2, "bronze": 1}      # CTM3_DESIGN.md 11 C
# the progress boards: (id, name, kind); each account's one career's value (CTM3_DESIGN.md 2.2 B; round K18)
CTM_PROGRESS = (("medals", "Medal points", "points"), ("completion", "Completion", "percent"),
                ("collectibles", "Collectibles", "count"), ("big-challenges", "Big Challenges", "count"))
CTM_WIPE_NOTICE = "Your online career was reset for the new season: Conquer the Mountain starts again."


def ctm_tag(kind, humans):
    """A race's career tag (the rows' and races' `career`): "solo" (one human: Career), "coop" (Co-op), or None."""
    return ("coop" if (humans or 0) > 1 else "solo") if kind == "ctm" else None


def ctm_records_on(rec):
    """--ctm on records file REC: races.kind and race_riders.career (added once: nothing reads them without --ctm, and
    an older hub's named columns ignore them), and every board read's `career` (RUN_FORMAT_SQL). A read-only file
    (--records-dump) is left as it is."""
    if rec is None or getattr(rec, "readonly", False):
        return
    added = []
    with rec.mu:
        for table, col, kind in CTM_RECORD_COLUMNS:
            if col not in [c[1] for c in rec.db.execute(f"PRAGMA table_info({table})")]:
                rec.db.execute(f"ALTER TABLE {table} ADD COLUMN {col} {kind}")
                added.append(f"{table}.{col}")
    if added:
        core.log(f"records: round K8: {', '.join(added)} added (career events; the file's schema_version stays)")
    records.RUN_FORMAT_SQL = records.RUN_FORMAT_BASE + ", " + records.RUN_CAREER_SQL


def ctm_records_off():
    """The board reads as a hub without --ctm reads them (the self-tests' restore)."""
    records.RUN_FORMAT_SQL = records.RUN_FORMAT_BASE


def ctm_event_heats(text, timed=True):
    """A career event's heats in its server's log TEXT (pc/ctm/event.cpp's "[ctm] event heat H (segment heat N) over at
    race tick T: place P, time X; ...; riders S: cC pP tT; ..."): [(N, {slot: {place, value, dnf, auto, character}})],
    a heat per segment heat (a repeated heat again), the value the finish time in ms (1/60 s ticks); a rider with no
    time yet (0: still riding at the human's finish) did not finish. AUTO: the bot drove the slot's finish crossing in
    the heat's ticks (round VF's rule, as Race.heat_results); -1 no crossing seen. Round K3d: a Freestyle event's line
    says "score S" and its riders "sS" (slots 1-5 the handler's simulated scores): the value the points, -1 (a
    did-not-finish: the time ran out) none. Round K3e: TIMED False (a points event: rival points, a points run) keeps
    a "time" as the score (the handler's final score); a timed run at CTM_DNF_TICKS ran out of its clock. Round K16:
    place 0 (a peak run without a medal: the handler ranks nobody) is no place (None: no win, podium or XP for one)."""
    cross = [(int(s), int(t), who == "the bot") for s, t, who in races.CROSS_RE.findall(text)]
    out, prev = [], -1

    def value(kind, v):
        if kind in ("s", "score"):
            return {"value": v if v >= 0 else -1, "dnf": int(v < 0)}
        gone = v <= 0 or (timed and v >= career_sessions.CTM_DNF_TICKS)
        return {"value": -1 if gone else v * 1000 // 60 if timed else v, "dnf": int(gone)}
    for m in CTM_EVENT_HEAT_RE.finditer(text):
        end = int(m.group(3))
        slots = {}
        for s, ch, place, kind, t in CTM_EVENT_RIDER_RE.findall(m.group(9)):
            s, t = int(s), int(t)
            c = [bot for cs, ct, bot in cross if cs == s and prev < ct <= end + 1]
            slots[s] = dict({"place": int(place) or None, "auto": int(c[-1]) if c else -1, "character": int(ch)},
                            **value(kind, t))
        if 0 in slots:                          # (the human's own time, as the line's head says)
            slots[0].update(place=int(m.group(4)) or None, **value(m.group(5), int(m.group(6))))
        out.append((int(m.group(2)), slots))
        prev = end + 1
    return out


def ctm_attribute_levels(h, character):
    """The attribute levels (points / 5, 1-11 each; of 77) of CHARACTER in stored career H, or None."""
    b = career.CTM.store.blob(h) if career.CTM is not None and h else None
    if b is None:
        return None
    CR = career_store.career_rec()
    rec = b[0][character * CR.RECORD:(character + 1) * CR.RECORD]
    return sum(max(0, int(p)) // 5 for p in struct.unpack_from("<7b", rec, 0xBDF))


def ctm_record_event(seg):
    """Round K8: event segment SEG's race into the records at its server's exit (its thread, outside LOCK; never
    raises): the race (kind 'ctm', its segment's start), its riders (the human's career JSON: the career it started
    from and ended at, the attribute levels, the medal), each heat; the player's finished heats (not AUTO, a time) as
    runs on the course's open board, tagged by their race; the input log kept for a run in the top 10; the XP (a solo
    match's; never a rating: no ladder). Its badges (best, rank, new_best) go on the segment (seg.records).
    Round K11: a co-op event (seg.parts: two humans, 4 AI) records both players as a two-human race's (slot 1 the
    partner: its runs, its career JSON with its own medal, its XP; the race reads Co-op); badges and XP by account."""
    if records.RECORDS is None or seg.kind != "event":
        return
    who = f"ctm {seg.sess.id}: segment {seg.number}"
    parts = list(getattr(seg, "parts", None) or [seg])
    try:
        try:
            text = open(seg.log_path, "rb").read().decode("ascii", "replace")
        except OSError:
            text = ""
        acc, loc = seg.sess.acc, seg.location
        ev = getattr(seg, "event", 0)           # round K3e: a backcountry event's board: its course's (the same
        bev = career_sessions.CTM_PEAK_EVENTS[ev][0] if ev in career_sessions.CTM_PEAK_EVENTS else "race"  # course and measure as online's)
        res = seg.result or ""
        ended = any(c["kind"] == "segment" for c in seg.stored)
        outcome = "finished" if res.startswith("the event's end") else "ended" if ended else "crashed"
        if ev in career_sessions.CTM_PEAK_EVENTS:  # round K3e: a backcountry event's board (its course's, as online's)
            bid = f"{bev}-{records.LOCATION_CODES[loc].lower()}"
        else:                                    # (round K3d: a Freestyle event's score board, its Jam's)
            bev = career_sessions.ctm_trick_event(loc) or "race"
            bid = f"{bev}-{records.LOCATION_CODES[loc].lower()}" if career_sessions.ctm_event_course(loc,
                                                                                                     len(parts) > 1) else ""
        timed = bev in records.TIME_EVENTS
        heats = ctm_event_heats(text, timed)
        why = "" if bid in records.BOARDS else f"no board for a career event at location {loc}"
        bid = bid if not why else None
        m = races.BUILD_LINE_RE.search(text)
        build = m.group(2) if m else acc.build
        track = dict(courses.POOL[loc]) if 0 <= loc < len(courses.POOL) else {"pack": -1, "location": loc, "engine": "",
                                                                               "title": "", "mode": 0}
        accs = [acc] + [p.acc for p in parts[1:]]      # (round K11: slot k's account, character, careers)
        chars = [seg.character] + [p.character for p in parts[1:]]
        last = heats[-1][1] if heats else {}
        ai = len(last) - len(accs) if len(accs) > 1 and last else 6 - len(accs)   # (round K11b: co-op: the line's)
        rr = types.SimpleNamespace(run_key=seg.run_key, id=seg.wire_id, track=track,
                                   rules={"format": "", "heats": len(heats) or 1}, event=bev, lobby=None,
                                   humans=accs, ai=ai, board=bid, board_why=why, ladder="", season=None,
                                   no_shows=set())     # (a Freestyle event's AI: the five simulated scores)
        records.RECORDS.race_start(rr)
        rows = []
        for s, v in sorted(last.items()):
            hum = s < len(accs)
            rows.append({"slot": s, "id": accs[s].id if hum else -1, "name": accs[s].name if hum else "AI rider",
                         "character": chars[s] if hum else v["character"], "place": v["place"],
                         "finished": not v["dnf"], "dnf": bool(v["dnf"]), "auto": v["auto"] == 1,
                         "time_ms": v["value"] if timed else -1, "score": -1 if timed else v["value"]})
        medals = [CTM_MEDAL_RE.search(res), CTM_PARTNER_MEDAL_RE.search(res)]
        careers = [{"base": p.start_hash, "end": p.last_hash, "medal": medals[k].group(1) if medals[k]
                    and medals[k].group(1) != "no medal" else None,
                    "attributes": ctm_attribute_levels(p.start_hash, chars[k])} for k, p in enumerate(parts)]
        records.RECORDS.race_end(rr, rows, [(h, {s: dict(v) for s, v in sl.items()}) for h, sl in heats], outcome,
                                 build,
                                 levels.ride_lines(text))
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute("UPDATE races SET kind = 'ctm', started_at = ? WHERE run_key = ?",
                                       (seg.started_at, seg.run_key))
            for k, career in enumerate(careers):
                records.RECORDS.db.execute("UPDATE race_riders SET career = ? WHERE run_key = ? AND slot = ?",
                                           (json.dumps(career, sort_keys=True), seg.run_key, k))
        runs = [{"account_id": accs[k].id, "name": accs[k].name, "character": chars[k], "value": sl[k]["value"],
                 "run_key": seg.run_key, "heat": h, "slot": k, "build": build, "at": time.time()}
                for h, sl in heats for k in range(len(accs))
                if k in sl and not sl[k]["dnf"] and sl[k]["auto"] == 0 and sl[k]["value"] > 0]
        n = records.RECORDS.add_runs(bid, runs) if bid and runs else 0
        core.log(f"{who}: records: the career event (location {loc}, {outcome}, {len(heats)} heat(s)): {n} run(s) on "
                 f"{bid or 'no board'}{'' if bid else f' ({why})'}")
        if n:
            with records.RECORDS.mu:
                ids = [x[0] for x in records.RECORDS.db.execute("SELECT id FROM runs WHERE run_key = ?",
                                                                (seg.run_key,))]
            top = records.RECORDS.top10(bid, records.RECORDS.epoch, ids)
            if top:
                core.log(f"{who}: records: run(s) {', '.join(map(str, top))} in the top 10 of {bid}: the event's input log "
                         "will be kept")
                records.inputlog_keep(seg.run_key, os.path.join(seg.dir, races.INPUTLOG_NAME), top, who)
            badges = records.records_badges(rr, {a.id for a in accs})
            for k, a in enumerate(accs):
                b = badges.get(a.id)
                if b:
                    if k == 0:
                        seg.records = dict(b, board=bid, epoch=records.RECORDS.epoch)
                    if len(accs) > 1:
                        seg.records_by[a.id] = dict(b, board=bid, epoch=records.RECORDS.epoch)
                    core.log(f"{who}: records: {a.name} #{b['rank']}{' NEW BEST' if b['new_best'] else ''} on {bid}")
        got = levels.xp_award(records.RECORDS, seg.run_key, {a.id: a.tracks for a in accs})
        for k, a in enumerate(accs):
            if a.id in got:
                with core.LOCK:
                    ranked_rating.RM.levels[a.id] = got[a.id]["level"]
                if k == 0:
                    seg.xp = got[a.id]["gained"]
                if len(accs) > 1:
                    seg.xp_by[a.id] = got[a.id]["gained"]
                core.log(f"{who}: records: XP {a.name} +{got[a.id]['gained']} (level {got[a.id]['level']})")
    except Exception as e:                      # (the records never stop a session)
        core.log(f"{who}: records: {type(e).__name__}: {e}")


# Round K19 (CTM3_TECH.md 7.4): the medals each rider has won, repeats included, counted from the records alone
CTM_MEDAL_KINDS = ("race", "freestyle", "rivals", "peak_runs")
CTM_MEDALS_SQL = """
    SELECT rr.character, r.event, r.location, json_extract(rr.career, '$.medal') AS medal, COUNT(*) AS n
    FROM race_riders rr JOIN races r ON r.run_key = rr.run_key JOIN careers c ON c.account_id = rr.account_id
    WHERE rr.account_id = ? AND r.kind = 'ctm' AND r.started_at >= c.created_at AND medal IS NOT NULL
        AND NOT EXISTS (SELECT 1 FROM voids v WHERE v.run_key = rr.run_key AND v.account_id IN (0, rr.account_id)
            AND v.undone_at IS NULL)
        AND NOT EXISTS (SELECT 1 FROM runs x WHERE x.run_key = rr.run_key AND x.slot = rr.slot
            AND x.removed_at IS NOT NULL)
    GROUP BY 1, 2, 3, 4"""


def ctm_medal_kind(event, location):
    """The kind (CTM_MEDAL_KINDS) of a career event from its race row's EVENT and LOCATION: a peak run has its own
    events; a Race or a backcountry jam at a backcountry is a rival event; else the course's Race or Freestyle."""
    if event in ("peakrace", "peakjam"):
        return "peak_runs"
    if location in career_sessions.CTM_BACKCOUNTRIES:
        return "rivals"
    return "race" if event in records.TIME_EVENTS else "freestyle"


def ctm_medals_of(db, account_id):
    """The medals ACCOUNT_ID's riders have won in its career (the records' DB, under the caller's mu): {character:
    {kind: {medal: count}}}, riders with none left out. One medal per event and player (its final's; in co-op each
    player's own, for the rider it rode); a repeated event counts again. Nothing is stored: the count is what the
    records say now. A voided event and one with a run of this player's removed by a moderator don't count; events
    from before the career was made (a wiped one's: ctm_wipe) don't either, and a deleted account has no career."""
    out = {}
    for r in db.execute(CTM_MEDALS_SQL, (account_id,)):
        if r["medal"] in CTM_MEDAL_POINTS and r["character"] is not None and 0 <= r["character"] < len(courses.NAMES):
            kinds = out.setdefault(r["character"], {k: dict.fromkeys(CTM_MEDAL_POINTS, 0) for k in CTM_MEDAL_KINDS})
            kinds[ctm_medal_kind(r["event"], r["location"])][r["medal"]] += r["n"]
    return out


def ctm_medals_json(db, account_id):
    """`medals_won` as both APIs and the data export give it: a row per rider with a medal, most medals first."""
    won = ctm_medals_of(db, account_id)
    total = {c: sum(sum(m.values()) for m in kinds.values()) for c, kinds in won.items()}
    return [dict({"character": c, "character_name": courses.NAMES[c]}, **won[c]) for c in sorted(won, key=lambda c:
                                                                                        (-total[c], c))]


def ctm_medals_won(account_id, character, least="gold"):
    """How often ACCOUNT_ID has won LEAST or better with CHARACTER, over every kind of career event, repeats included
    (for the achievement One Trick: not built yet)."""
    if career.CTM is None or records.RECORDS is None:
        return 0
    with records.RECORDS.mu:
        kinds = ctm_medals_of(records.RECORDS.db, account_id).get(character, {})
    return sum(n for m in kinds.values() for medal, n in m.items()
               if CTM_MEDAL_POINTS[medal] >= CTM_MEDAL_POINTS[least])


def ctm_peak_locations(totals):
    """The locations of the three peaks in the new career job's TOTALS (as the completion counts them), or None."""
    peaks = (totals or {}).get("peaks")
    return [loc for loc, p in enumerate(peaks) if 0 <= p < 3] if peaks else None


def ctm_progress_values(summ, totals=None):
    """The progress boards' values of a career's summary (career_rec.summary_of's account part: round K18), {board:
    value}: medal points (platinum 4, gold 3, silver 2, bronze 1 over the 26 score types: 104 at most), completion (the
    stats screen's percent; none without the totals), collectibles (the peaks' locations with TOTALS, as the completion
    counts them), Big Challenges done."""
    s, on = summ.get("account", {}), ctm_peak_locations(totals)
    flakes = s.get("collectibles", [])
    vals = {"medals": sum(CTM_MEDAL_POINTS.get(x.get("medal") or "", 0) for x in s.get("scores", [])),
            "collectibles": int(s.get("collectibles_total", 0)) if on is None
            else sum(max(0, flakes[loc]) for loc in on if loc < len(flakes)),
            "big-challenges": len(s.get("big_challenges", []))}
    if s.get("completion") is not None:
        vals["completion"] = int(s["completion"])
    return vals


def ctm_progress_of():
    """The progress boards' "of" (their most): medal points 104, completion 100, collectibles and Big Challenges from
    the new career job's totals (results.db's meta career_totals: the peaks' locations, as the completion counts
    them), else None."""
    tot = career.CTM.store.meta("career_totals") if career.CTM is not None else None
    out = {"medals": 4 * career_store.career_rec().SCORE_TYPES, "completion": 100, "collectibles": None,
           "big-challenges": None}
    on = ctm_peak_locations(tot)
    if on is not None:
        out["collectibles"] = sum(tot["collectibles"][loc] for loc in on if loc < len(tot.get("collectibles", [])))
        out["big-challenges"] = sum(tot["big_challenges"][loc] for loc in on
                                    if loc < len(tot.get("big_challenges", [])))
    return out


def ctm_progress_rows(board):
    """BOARD's ranked rows (each account with a career and a value above 0; one value, one rank; the earlier to reach
    it first, then the account)."""
    with career.CTM.store.mu:
        return career.CTM.store.db.execute("SELECT *, RANK() OVER (ORDER BY value DESC) AS rank FROM career_progress WHERE "
                                           "board = ? AND value > 0 ORDER BY value DESC, reached_at, account_id",
                                           (board,)).fetchall()


def ctm_progress_row(r, viewer=None):
    """One progress row as the API gives it: never an account id; the name the account has now; no character (round
    K18: the account's value, whichever riders earned it)."""
    name, deleted = records.rider_shown(r["account_id"], "")
    return {"rank": r["rank"], "name": name, "deleted": deleted, "value": r["value"],
            "at": records.iso(r["reached_at"]), "you": viewer is not None and r["account_id"] == viewer}


def ctm_progress_meta(board, rows, of):
    name, kind = next((n, k) for b, n, k in CTM_PROGRESS if b == board)
    return {"id": board, "name": name, "kind": kind, "better": "higher", "of": of.get(board), "entries": len(rows),
            "updated_at": records.iso(max((r["reached_at"] for r in rows), default=None))}


def ctm_progress_json(top=0):
    """GET /v1/progress (round K8, --ctm): the progress boards, each with its entries and its most (`of`); TOP (1-3)
    gives each its first TOP rows (`top`)."""
    of, boards = ctm_progress_of(), []
    for b, _, _ in CTM_PROGRESS:
        rows = ctm_progress_rows(b)
        meta = ctm_progress_meta(b, rows, of)
        if top:
            meta["top"] = [ctm_progress_row(r) for r in rows[:top]]
        boards.append(meta)
    return {"boards": boards}


def ctm_progress_board_json(board, offset=0, limit=25, viewer=None, around=None):
    """GET /v1/progress/{board} (round K8, --ctm): its rows OFFSET .. OFFSET + LIMIT, the total, VIEWER's row marked
    `you` (and `viewer_row`), AROUND's rows (two above, two below), as a records board's page (LEADERBOARDS.md 9.3)."""
    rows = ctm_progress_rows(board)
    out = {"board": ctm_progress_meta(board, rows, ctm_progress_of()), "total": len(rows), "offset": offset,
           "limit": limit, "rows": [ctm_progress_row(r, viewer) for r in rows[offset:offset + limit]],
           "around": None, "viewer_row": None}
    if around is not None:
        k = next((i for i, r in enumerate(rows) if r["account_id"] == around), None)
        out["around"] = [] if k is None else [ctm_progress_row(r, viewer) for r in rows[max(0, k - 2):k + 3]]
    if viewer is not None:
        mine = next((r for r in rows if r["account_id"] == viewer), None)
        out["viewer_row"] = ctm_progress_row(mine, viewer) if mine else None
    return out


def ctm_progress_read(r, arg, viewer=None, around=None):
    """Both APIs' progress reads: R the path's words after "progress" ([] the list, [board] one board), ARG(name) a
    query value. @return the object, or raises Fail"""
    if not r:
        return ctm_progress_json(records.records_top(arg("top")))
    if len(r) != 1 or r[0] not in [b for b, _, _ in CTM_PROGRESS]:
        raise core.Fail(404, "not_found", "No such board.")
    offset, limit = records.records_paging(arg)
    return ctm_progress_board_json(r[0], offset, limit, viewer, around)


def ctm_wipe(epoch, dry_run=False, force=False):
    """Round K8 (CTM3.md answer 6; CTM3_TECH.md 9): the alpha's wipe, the operator's job at the first public season
    (the hub stopped; never at a hub's start): the careers made in EPOCH (careers.epoch) go, with their commits, their
    progress rows and the blobs no career left needs (the new career template's kept); the career runs of EPOCH (runs
    whose race is of kind 'ctm') go, and the kept input logs only they needed; their races, riders, heats and XP stay
    (the history and the rider level). Each wiped account's stored looks keep only what a new career owns (the free
    items: as the forward filter would) and it gets a one-time notice. Logged per account; meta ctm_wiped (per epoch)
    in the records file: a second run for EPOCH needs --force. --dry-run prints the counts. @return 0, or 1"""
    db, done = career.CTM.store.db, (career.CTM.store.meta("ctm_wiped") or {})
    if done.get(epoch) and not force:
        core.log(f"career: wipe: epoch {epoch} was wiped already ({done[epoch]}); --force to run it again")
        return 1
    with career.CTM.store.mu:
        aids = [r[0] for r in db.execute("SELECT account_id FROM careers WHERE epoch = ? ORDER BY account_id",
                                         (epoch,))]
        ncommits = db.execute(f"SELECT COUNT(*) FROM career_commits WHERE account_id IN "
                              f"({', '.join('?' * len(aids))})", aids).fetchone()[0] if aids else 0
    runs, files = [], []
    with records.RECORDS.mu:
        kinds = "kind" in [c[1] for c in records.RECORDS.db.execute("PRAGMA table_info(races)")]
    if kinds:
        with records.RECORDS.mu:
            runs = [r[0] for r in records.RECORDS.db.execute(
                "SELECT id FROM runs WHERE epoch = ? AND run_key IN (SELECT run_key FROM races WHERE kind = 'ctm')",
                (epoch,))]
            files = [r[0] for r in records.RECORDS.db.execute(
                "SELECT DISTINCT input_log FROM runs WHERE input_log IS NOT NULL AND id IN "
                f"({', '.join('?' * len(runs))}) AND input_log NOT IN (SELECT input_log FROM runs WHERE input_log IS "
                f"NOT NULL AND id NOT IN ({', '.join('?' * len(runs))}))", runs + runs)] if runs else []
    looks = 0
    tmpl = gear.ctm_template_summary() if aids else None
    owned = {c: {"owned": set(((tmpl or {}).get("characters") or {}).get(name.lower(), {}).get("owned", []))}
             for c, name in enumerate(career_store.career_rec().CHARACTERS)}  # (a new career's: what a wiped account
                                                                              # owns)
    for aid in aids:
        acc = core.S.accounts.get(aid)
        reset = 0
        if acc is not None and tmpl is not None:
            new = []
            for k, look in enumerate(acc.looks):
                bad = set(gear.look_unowned(owned, acc.riders[k] if k < len(acc.riders) else -1, look or []))
                new.append([i for i in (look or []) if i not in bad])
                reset += len(bad)
            if not dry_run:
                acc.looks, acc.notice = new, CTM_WIPE_NOTICE
        looks += reset
        core.log(f"career: wipe: account {aid}: its career {'to wipe' if dry_run else 'wiped'}"
                 + (f", {reset} look item(s) {'to reset' if dry_run else 'reset'}" if reset else ""))
    if dry_run:
        core.log(f"career: wipe: (dry run) epoch {epoch}: {len(aids)} career(s), {ncommits} commit(s), {len(runs)} career "
                 f"run(s), {len(files)} kept input log(s), {looks} look item(s)")
        return 0
    now, nblobs = time.time(), 0
    with career.CTM.store.mu, career.CTM.store.tx():
        if aids:
            q = ", ".join("?" * len(aids))
            for t in ("career_commits", "career_progress", "careers"):
                db.execute(f"DELETE FROM {t} WHERE account_id IN ({q})", aids)
        keep = {r[0] for r in db.execute("SELECT hash_after FROM career_commits UNION SELECT hash FROM careers")}
        tmpl_h = (career.CTM.store.db.execute("SELECT value FROM meta WHERE key = 'career_new'").fetchone()
                  or [None])[0]
        if tmpl_h:
            keep.add((json.loads(tmpl_h) or {}).get("hash"))
        for (h,) in db.execute("SELECT hash FROM career_blobs").fetchall():
            if h not in keep:
                db.execute("DELETE FROM career_blobs WHERE hash = ?", (h,))
                nblobs += 1
    if runs:
        with records.RECORDS.mu, records.RECORDS.tx():
            boards = [r[0] for r in records.RECORDS.db.execute(
                f"SELECT DISTINCT board FROM runs WHERE id IN ({', '.join('?' * len(runs))})", runs)]
            records.RECORDS.db.execute(f"DELETE FROM runs WHERE id IN ({', '.join('?' * len(runs))})", runs)
            for b in boards:
                records.RECORDS.db.execute("UPDATE boards SET updated_at = ? WHERE id = ?", (now, b))
            records.RECORDS.db.execute(
                "INSERT INTO mod_log (at, actor, action, target, reason, runs) VALUES (?, 'ops', "
                "'wipe', ?, ?, ?)", (now, f"epoch {epoch}", "the alpha careers wiped (round K8)",
                                                            len(runs)))
        for f in files:
            if records.inputlogs_dir():
                try:
                    os.remove(os.path.join(records.inputlogs_dir(), f))
                except OSError:
                    pass
            records.RECORDS.inputlog_drop(f)
    if aids:
        accounts.save_state()
    done[epoch] = {"at": round(now), "careers": len(aids), "commits": ncommits, "blobs": nblobs, "runs": len(runs),
                   "input_logs": len(files), "look_items": looks}
    career.CTM.store.meta_set("ctm_wiped", done)
    core.log(f"career: wipe: epoch {epoch}: {len(aids)} career(s), {ncommits} commit(s), {nblobs} blob(s), {len(runs)} "
             f"career run(s), {len(files)} kept input log(s), {looks} look item(s) reset")
    return 0
