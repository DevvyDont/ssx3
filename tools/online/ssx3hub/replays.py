"""The replays: every match's input log under a code for 30 days, the riders' saved ones, and the release check's
verdicts on them (docs/online/REPLAYS.md).
"""
import hashlib
import os
import re
import secrets
import threading
import time

from . import achievement_store, core, courses, races, records


# ---- how replays are kept (docs/online/REPLAYS.md 4, 8, 9) ----
# A replay is the race server's input log (round L4's, LEADERBOARDS.md 12.1) that the game re-simulates (round RP1's
# viewer). Every match whose race server writes a log gets a code at its end (race.results' `replay`; Free Ride none:
# Q-RY3); the log is copied into the replays folder (--replays: the box's /srv/ssx3/replays, outside the nightly
# backup) at the server's exit. Kept 30 days (Q-RY1); a rider's save (any rider of the match, 20 each: Q-RY5) keeps it
# while the current release still plays it (ssx3-ops replays-check at each release writes replay_builds) and copies
# it into the state folder (replays-saved/, in the backup). The cap (--replays-cap MB) drops the oldest unsaved first.
# Names come from the results when it is viewed, never from the file (4.3). A code is 8 of CODE_CHARS (about 40 bits,
# random); by-code lookups are limited per account and per address (4.4); an unknown, expired or removed code answers
# 404 alike. The records' lock is never held while LOCK is taken (their rule): the API reads outside LOCK.

REPLAY_DAYS = 30                        # every match's replay is kept 30 days (Q-RY1)
REPLAY_SAVES_MAX = 20                   # saved replays per rider (Q-RY5)
REPLAY_CODE_LEN = 8                     # shown ABCD-EFGH; typed in any case, with or without the dash
REPLAY_CODE_RE = re.compile(f"[{core.CODE_CHARS}]{{{REPLAY_CODE_LEN}}}")
REPLAY_OUTCOMES = ("finished", "ended", "crashed")      # (a crashed server's: only with a log already written)
REPLAY_LOOKUPS, REPLAY_WINDOW, REPLAY_LOCKOUT = 30, 60.0, 600.0     # 30 a minute, then 10 minutes locked (4.4)
REPLAY_PENDING_S = 600.0                # a code whose log never came (the hub stopped before the exit) goes then
REPLAY_SWEEP_S = 600.0                  # the expiry's sweep, every 10 minutes (and at the start)
REPLAY_RESULTS = ("plays", "changed")   # replay_builds.result (ssx3-ops replays-check: replays_check.py)
REPLAY_RNG = secrets.SystemRandom()     # the codes' (the fixture's: a seeded random.Random, the same codes each run)
REPLAY_TRACK_RE = re.compile(rb"^track \S+ \S+ \S+ ([0-9A-Fa-f]+)", re.M)
REPLAY_GONE = "No replay with that code."


def replays_dir():
    """Where the replays are: --replays DIR (default replays/ beside --state); None with --replays off or no --state
    (no replays: race.results' `replay` null, /v1/replays 503 replays_off)."""
    d = getattr(core.ARGS, "replays", None)
    if d == "off":
        return None
    if d:
        return os.path.abspath(d)
    return os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "replays") if core.ARGS.state else None


def replays_saved_dir():
    """The saved replays' copies: replays-saved/ beside --state (in the nightly backup), or None."""
    if getattr(core.ARGS, "replays", None) == "off" or not core.ARGS.state:
        return None
    return os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "replays-saved")


def replays_on():
    return records.RECORDS is not None and not getattr(records.RECORDS, "readonly",
                                                       False) and getattr(records.RECORDS, "replays", False) \
        and replays_dir() is not None


def replay_code(text):
    """A typed code (any case; dashes and spaces anywhere) as it is stored, or "" when it can't be one."""
    c = re.sub(r"[\s-]", "", str(text or "")).upper()
    return c if REPLAY_CODE_RE.fullmatch(c) else ""


def replay_shown(code):
    """A code as people read it: ABCD-EFGH."""
    return f"{code[:4]}-{code[4:]}" if code and len(code) == REPLAY_CODE_LEN else code


def replay_current_build():
    """The current release's build: --builds' first (the 426's `need`); "" when any build is accepted."""
    return core.ARGS.builds.split(",")[0] if core.ARGS.builds and core.ARGS.builds != "*" else ""


def build_version(bid):
    """A build id's version: "0.9.2" of 0.9.2-alpha+1d90eebd (any other id as it is)."""
    m = core.BUILD_RE.fullmatch(bid or "")
    return m.group(1) if m else (bid or "")


def write_private(path, data):
    """DATA into PATH, 0600, through PATH.tmp (a reader never sees half a file)."""
    tmp = path + ".tmp"
    with open(os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "wb") as f:
        f.write(data)
    os.replace(tmp, path)


def replay_new(run_key, now=None):
    """A code for RUN_KEY's replay (its row, the log to come: file NULL), or the code it has. @return the code"""
    import sqlite3
    now = time.time() if now is None else now
    with records.RECORDS.mu:
        old = records.RECORDS.db.execute("SELECT code FROM replays WHERE run_key = ?", (run_key,)).fetchone()
    if old is not None:
        return old[0]
    for _ in range(16):
        code = "".join(REPLAY_RNG.choice(core.CODE_CHARS) for _ in range(REPLAY_CODE_LEN))
        try:
            with records.RECORDS.mu, records.RECORDS.tx():
                records.RECORDS.db.execute(
                    "INSERT INTO replays (code, run_key, created_at, expires_at) VALUES (?, ?, ?, ?)",
                    (code, run_key, now, now + REPLAY_DAYS * 86400.0))
            return code
        except sqlite3.IntegrityError:          # (a code taken: about one in 10^8 at the alpha's numbers)
            continue
    return None


def replay_reserve(race, outcome):
    """Race.finish: RACE's replay code for race.results (Q-RY3: a match that finished or was ended, or crashed after
    its server wrote a log; never Free Ride, a failed start or a called-off race). Never raises. @return code or None"""
    try:
        if not replays_on() or race.event == "freeride" or outcome not in REPLAY_OUTCOMES:
            return None
        if outcome == "crashed" and not os.path.isfile(os.path.join(race.dir, races.INPUTLOG_NAME)):
            return None
        return replay_new(race.run_key)
    except Exception as e:                      # (a replay never stops a race or its results)
        core.log(f"race {race.id}: replays: {type(e).__name__}: {e}")
        return None


def replay_drop(codes):
    """Replays CODES go: their rows, saves and checks, their files and saved copies."""
    codes = list(codes)
    files = []
    for k in range(0, len(codes), 400):
        part = codes[k:k + 400]
        q = ", ".join("?" * len(part))
        with records.RECORDS.mu, records.RECORDS.tx():
            files += [r[0] for r in records.RECORDS.db.execute(
                f"SELECT file FROM replays WHERE code IN ({q}) AND file IS NOT "
                "NULL", part)]
            for t in ("replay_saves", "replay_builds", "replays"):
                records.RECORDS.db.execute(f"DELETE FROM {t} WHERE code IN ({q})", part)
    for f in files:
        for d in (replays_dir(), replays_saved_dir()):
            if d:
                try:
                    os.remove(os.path.join(d, f))
                except OSError:
                    pass


def replays_total():
    """(replays with a file, their bytes) in the replays folder (the cap's measure)."""
    with records.RECORDS.mu:
        return tuple(
            records.RECORDS.db.execute("SELECT COUNT(*), COALESCE(SUM(bytes), 0) FROM replays WHERE file IS NOT "
                                       "NULL").fetchone())


def replays_make_room(need, who):
    """The cap (--replays-cap MB): room for NEED more bytes, made by dropping unsaved replays (a removed one counts as
    unsaved), oldest first. @return True when there is room"""
    cap = int(core.ARGS.replays_cap * 1048576)
    n, total = replays_total()
    if total + need <= cap:
        return True
    with records.RECORDS.mu:
        spare = records.RECORDS.db.execute(
            "SELECT code, bytes FROM replays r WHERE file IS NOT NULL AND (removed_at IS NOT "
            "NULL OR NOT EXISTS (SELECT 1 FROM replay_saves s WHERE s.code = r.code)) ORDER BY "
            "created_at, code").fetchall()
    drop, freed = [], 0
    for code, size in spare:
        if total - freed + need <= cap:
            break
        drop.append(code)
        freed += size or 0
    if drop:
        replay_drop(drop)
        core.log(
            f"{who}: replays over the cap ({core.ARGS.replays_cap:g} MB): {len(drop)} unsaved replay(s) dropped, oldest "
            f"first ({freed:,} bytes)")
    if total - freed + need <= cap:
        return True
    core.log(
        f"{who}: replays at the cap ({core.ARGS.replays_cap:g} MB, {n - len(drop)} replays, {total - freed:,} bytes), every "
        "one saved: this replay is not kept (raise --replays-cap)")
    return False


def replay_copy_saved(file):
    """A saved replay's copy in replays-saved/ (the backup's), from the replays folder (once)."""
    sd, d = replays_saved_dir(), replays_dir()
    if not sd or not d or not file:
        return
    dst = os.path.join(sd, file)
    if os.path.isfile(dst):
        return
    try:
        with open(os.path.join(d, file), "rb") as f:
            data = f.read()
        os.makedirs(sd, mode=0o700, exist_ok=True)
        write_private(dst, data)
    except OSError as e:
        core.log(f"replays: the saved copy of {file}: {e.strerror}")


def replay_keep(code, src, who):
    """The race server's exit: its input log SRC becomes replay CODE's file: the header and sum checked
    (inputlog_header: versions 1 and 2), room made under the cap, copied 0600 through a .tmp as <run_key>.ssx3il, its
    facts recorded (sha256, build, hashes, the Track Packs course's content hash, ticks, heats); a saved one's copy
    made. A missing or damaged log, or no room: the code is dropped (logged). @return the file, or None"""
    d = replays_dir()
    with records.RECORDS.mu:
        rp = records.RECORDS.db.execute("SELECT * FROM replays WHERE code = ?", (code,)).fetchone()
    if rp is None or d is None:
        return None
    head, why = records.inputlog_header(src)
    if head is None:
        replay_drop([code])
        core.log(f"{who}: replay {replay_shown(code)}: the race server's input log is not kept ({why}): the code is "
                 "dropped")
        return None
    with open(src, "rb") as f:
        data = f.read()
    if not replays_make_room(len(data), who):
        replay_drop([code])
        return None
    os.makedirs(d, mode=0o700, exist_ok=True)
    file = f"{rp['run_key']}.ssx3il"
    write_private(os.path.join(d, file), data)
    start = data.find(b"\n.\n") + 3
    m = REPLAY_TRACK_RE.search(data[start:start + int(head.get("desc", "0") or 0)])
    version = int(head.get("ssx3inputlog", "1").split()[0] or 1)
    with records.RECORDS.mu, records.RECORDS.tx():
        records.RECORDS.db.execute(
            "UPDATE replays SET file = ?, bytes = ?, sha256 = ?, build = ?, build_id = ?, data_hash = ?, "
            "tables_hash = ?, track_hash = ?, ticks = ?, heats = ?, version = ? WHERE code = ?",
            (file, len(data), hashlib.sha256(data).hexdigest(), head.get("build", ""),
                                    head.get("build_id", ""), head.get("data", ""), head.get("tables", ""),
                                    m.group(1).decode().lower() if m else None, int(head.get("ticks", "0") or 0),
                                    int((head.get("heats", "0") or "0").split()[0]), version, code))
        saved = records.RECORDS.db.execute("SELECT 1 FROM replay_saves WHERE code = ? LIMIT 1", (code,)).fetchone()
    if saved:
        replay_copy_saved(file)
    core.log(f"{who}: replay {replay_shown(code)}: {file}, {len(data):,} bytes, {head.get('ticks', '?')} ticks of "
             f"{head.get('slots', '?')} human slot(s), build {head.get('build', '?')}")
    return file


def replay_dicts(rows):
    return {r["build"]: dict(r) for r in rows}


def replay_alive(rp, saves, checks, now=None):
    """Whether replay RP answers by its code: its log came (or is due: REPLAY_PENDING_S), not removed, and within its
    30 days, or past them kept by a save while the current release still plays it (not "changed" there)."""
    now = time.time() if now is None else now
    if rp["removed_at"] is not None:
        return False
    if rp["file"] is None and rp["created_at"] < now - REPLAY_PENDING_S:
        return False
    if rp["expires_at"] > now:
        return True
    return bool(saves) and (checks.get(replay_current_build()) or {}).get("result") != "changed"


def replay_plays(rp, build, checks):
    """Whether replay RP plays on BUILD (the caller's): (plays, changed_in, first_bad_tick). True: made on BUILD, or
    the release check found it plays there; False: the check found the race changed (changed_in: BUILD's version);
    None: not checked there (the game checks as it plays: REPLAYS.md 3.2 b)."""
    if not build:
        return None, None, None
    if rp["build"] and rp["build"] == build:
        return True, None, None
    c = checks.get(build)
    if c is None:
        return None, None, None
    if c["result"] == "plays":
        return True, None, None
    return False, build_version(build), c["first_bad_tick"]


def replay_lookup(code, admin=False):
    """Replay CODE: (row, its race's row, its riders, the accounts that saved it, its checks {build: dict}), or None
    when it answers 404 (unknown, expired, removed, no race; ADMIN: removed and expired ones too, while their row
    lasts)."""
    if not code:
        return None
    with records.RECORDS.mu:
        db = records.RECORDS.db
        rp = db.execute("SELECT * FROM replays WHERE code = ?", (code,)).fetchone()
        if rp is None:
            return None
        race = db.execute("SELECT * FROM races WHERE run_key = ?", (rp["run_key"],)).fetchone()
        riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (rp["run_key"],)).fetchall()
        saves = [r[0] for r in db.execute("SELECT account_id FROM replay_saves WHERE code = ? ORDER BY saved_at",
                                          (code,))]
        checks = replay_dicts(db.execute("SELECT * FROM replay_builds WHERE code = ?", (code,)))
    if race is None or (not admin and not replay_alive(rp, saves, checks)):
        return None
    return rp, race, riders, saves, checks


def replay_value(event, r):
    """A rider's result as the results show it: a race's finish time in ms (a heats match's total), a trick event's
    points (a match's total); None without one."""
    if event in records.TIME_EVENTS:
        v = r["match_total"] if r["match_total"] is not None and r["match_total"] > 0 else r["time_ms"]
        return v if r["finished"] and v is not None and v > 0 else None
    v = r["match_total"] if r["match_total"] is not None else r["score"]
    return v if v is not None and v >= 0 else None


def replay_json(got, viewer=None, build=""):
    """GET /v1/replays/{code}'s object (GOT: replay_lookup's): the match (track, the Track Packs course's content
    hash, event, format, heats, when), its riders as the results name them (rider_shown: today's name, "Deleted rider";
    an AI rider by its character: 4.3; never the file's), whether it plays on BUILD (the caller's: replay_plays), the
    log's size and sha256 (`ready` false until the race server's exit), its expiry (`kept`: a save keeps it past it),
    VIEWER's save and whether VIEWER may save it (a rider of the match). Never an account id."""
    rp, race, riders, saves, checks = got
    ev = race["event"] or ""
    plays, changed, tick = replay_plays(rp, build, checks)
    rows = []
    for r in riders:
        ch = r["character"] if r["character"] is not None else -1
        acc = core.S.accounts.get(r["account_id"])
        if r["account_id"] is None:
            name, deleted, ai = (courses.NAMES[ch] if 0 <= ch < len(courses.NAMES) else "AI rider"), False, True
        else:
            (name, deleted), ai = records.rider_shown(r["account_id"], r["name_at_time"]), False
        rows.append({"slot": r["slot"], "name": name, "deleted": deleted, "ai": ai, "character": ch,
                     "character_name": courses.NAMES[ch] if 0 <= ch < len(courses.NAMES) else "", "place": r["place"]
                     or 0,
                     "value": replay_value(ev, r), "finished": bool(r["finished"]), "dnf": bool(r["dnf"]),
                     "auto": bool(r["auto"]), "you": viewer is not None and r["account_id"] == viewer,
                     "look": {} if ai or deleted or acc is None else achievement_store.look_json(acc)})  # today's trail
    return {"code": rp["code"], "run_key": rp["run_key"], "track": records.track_json(race),
            "track_hash": rp["track_hash"] or None, "event": ev, "event_name": courses.EVENT_NAMES.get(ev, ev),
            "format": race["format"] or "", "heats": race["heats"], "at": records.iso(race["started_at"]),
            "ended_at": records.iso(race["ended_at"]), "kind": "time_ms" if ev in records.TIME_EVENTS else "score",
            "riders": rows,
            "build": rp["build"] or "", "build_label": core.build_label(rp["build"]) if rp["build"] else "",
            "plays": plays, "changed_in": changed, "changed_tick": tick, "ready": rp["file"] is not None,
            "bytes": rp["bytes"], "sha256": rp["sha256"], "ticks": rp["ticks"],
            "expires_at": records.iso(rp["expires_at"]),
            "kept": bool(saves) and replay_alive(dict(rp, expires_at=0.0), saves, checks),
            "saved": viewer is not None and viewer in saves,
            "can_save": viewer is not None and any(r["account_id"] == viewer for r in riders)}


def replay_admin_json(got):
    """The internal API's replay (a moderator's view; GOT: replay_lookup(admin=True)'s): its state (saving: the log
    to come; ready; removed), the file's facts, its saves' count, whether a save keeps it, whether the current release
    plays it, the removal and every release check."""
    rp, _, _, saves, checks = got
    plays, changed, tick = replay_plays(rp, replay_current_build(), checks)
    return {"code": rp["code"], "run_key": rp["run_key"],
            "state": "removed" if rp["removed_at"] is not None else "saving" if rp["file"] is None else "ready",
            "bytes": rp["bytes"], "sha256": rp["sha256"], "build": rp["build"] or "",
            "build_label": core.build_label(rp["build"]) if rp["build"] else "", "ticks": rp["ticks"],
            "heats": rp["heats"], "created_at": records.iso(rp["created_at"]),
            "expires_at": records.iso(rp["expires_at"]),
            "saves": len(saves), "kept": bool(saves) and replay_alive(dict(rp, expires_at=0.0), saves, checks),
            "plays": plays, "changed_in": changed, "changed_tick": tick,
            "removed": None if rp["removed_at"] is None
            else {"at": records.iso(rp["removed_at"]), "by": rp["removed_by"],
                  "reason": rp["removed_reason"]},
            "checks": [{"build": c["build"], "build_label": core.build_label(c["build"]), "result": c["result"],
                        "first_bad_tick": c["first_bad_tick"], "detail": c["detail"] or "",
                        "checked_at": records.iso(c["checked_at"])}
                       for c in sorted(checks.values(), key=lambda c: (c["checked_at"], c["build"]))]}


def replay_admin_of_run(run_key):
    """RUN_KEY's replay as replay_admin_json gives it (any state), or None."""
    if not replays_on():
        return None
    with records.RECORDS.mu:
        r = records.RECORDS.db.execute("SELECT code FROM replays WHERE run_key = ?", (run_key,)).fetchone()
    got = replay_lookup(r[0], admin=True) if r else None
    return replay_admin_json(got) if got else None


def replay_codes(run_keys):
    """The live replay codes of RUN_KEYS (a log in, not removed): {run_key: code}."""
    if not run_keys or not replays_on():
        return {}
    out = {}
    with records.RECORDS.mu:
        for k in range(0, len(run_keys), 400):
            part = list(run_keys[k:k + 400])
            out.update({r[0]: r[1] for r in records.RECORDS.db.execute(
                f"SELECT run_key, code FROM replays WHERE file IS NOT NULL AND removed_at IS NULL AND run_key IN "
                f"({', '.join('?' * len(part))})", part)})
    return out


def replay_summaries(rows, checks, viewer, build, saved_codes):
    """GET /v1/me/replays' items (ROWS: replays_mine's), the alive ones only."""
    out = []
    for r in rows:
        ck = checks.get(r["code"], {})
        rp = {"code": r["code"], "build": r["rbuild"], "file": r["file"], "removed_at": r["removed_at"],
              "created_at": r["created_at"], "expires_at": r["expires_at"]}
        saves = [viewer] if r["code"] in saved_codes or r["any_saved"] else []
        if not replay_alive(rp, saves, ck):
            continue
        plays, changed, _ = replay_plays(rp, build, ck)
        ev = r["event"] or ""
        out.append({"code": r["code"], "run_key": r["run_key"], "track": records.track_json(r), "event": ev,
                    "event_name": courses.EVENT_NAMES.get(ev, ev), "format": r["format"] or "", "heats": r["heats"],
                    "at": records.iso(r["started_at"]), "place": r["place"],
                    "value": replay_value(ev, r) if r["place"] is not None else None,
                    "kind": "time_ms" if ev in records.TIME_EVENTS else "score", "plays": plays, "changed_in": changed,
                    "ready": r["file"] is not None, "saved": r["code"] in saved_codes,
                    "expires_at": records.iso(r["expires_at"]),
                    "kept": bool(saves) and replay_alive(dict(rp, expires_at=0.0), saves, ck)})
    return out


def replays_mine(account_id, build, recent=20):
    """GET /v1/me/replays: ACCOUNT_ID's matches with a replay (its last RECENT, newest first) and its saved replays
    (newest save first), each with whether it plays on BUILD. Read outside LOCK. @return the reply object"""
    cols = ("rp.code, rp.run_key, rp.file, rp.build AS rbuild, rp.removed_at, rp.created_at, rp.expires_at, r.pack, "
            "r.location, r.engine, r.title, r.type, r.event, r.format, r.heats, r.started_at, rr.place, rr.finished, "
            "rr.time_ms, rr.score, rr.match_total, EXISTS (SELECT 1 FROM replay_saves x WHERE x.code = rp.code) AS "
            "any_saved")
    with records.RECORDS.mu:
        db = records.RECORDS.db
        mine = [r[0] for r in db.execute("SELECT code FROM replay_saves WHERE account_id = ?", (account_id,))]
        rec = db.execute(f"SELECT {cols} FROM race_riders rr JOIN races r ON r.run_key = rr.run_key JOIN replays rp ON "
                         "rp.run_key = rr.run_key WHERE rr.account_id = ? AND rp.removed_at IS NULL ORDER BY "
                         "r.started_at DESC, rp.run_key DESC LIMIT ?", (account_id, recent * 2)).fetchall()
        sav = db.execute(f"SELECT {cols} FROM replay_saves s JOIN replays rp ON rp.code = s.code JOIN races r ON "
                         "r.run_key = rp.run_key LEFT JOIN race_riders rr ON rr.run_key = rp.run_key AND "
                         "rr.account_id = s.account_id WHERE s.account_id = ? AND rp.removed_at IS NULL ORDER BY "
                         "s.saved_at DESC, s.code", (account_id,)).fetchall()
        codes = list({r["code"] for r in list(rec) + list(sav)})
        checks = {}
        for k in range(0, len(codes), 400):
            part = codes[k:k + 400]
            for c in db.execute(f"SELECT * FROM replay_builds WHERE code IN ({', '.join('?' * len(part))})", part):
                checks.setdefault(c["code"], {})[c["build"]] = dict(c)
    mine = set(mine)
    return {"recent": replay_summaries(rec, checks, account_id, build, mine)[:recent],
            "saved": replay_summaries(sav, checks, account_id, build, mine), "saved_max": REPLAY_SAVES_MAX}


def replay_save(acc, code, on):
    """PUT (ON) / DELETE /v1/replays/{code}/save: ACC saves or unsaves replay CODE. Only a rider of the match saves
    (403 not_a_rider), at most REPLAY_SAVES_MAX (409 save_limit); either is idempotent (changed false). A save
    copies the log into replays-saved/; the last unsave removes that copy. @return (changed, the lookup after)"""
    got = replay_lookup(code)
    if got is None:
        raise core.Fail(404, "not_found", REPLAY_GONE)
    rp, _, riders, saves, _ = got
    if on and acc.id not in saves:
        if not any(r["account_id"] == acc.id for r in riders):
            raise core.Fail(403, "not_a_rider", "Only the match's riders can save it.")
        with records.RECORDS.mu:
            n = records.RECORDS.db.execute(
                "SELECT COUNT(*) FROM replay_saves s JOIN replays r ON r.code = s.code WHERE s.account_id = ? AND "
                "r.removed_at IS NULL", (acc.id,)).fetchone()[0]
        if n >= REPLAY_SAVES_MAX:
            raise core.Fail(409, "save_limit", f"You have {REPLAY_SAVES_MAX} saved replays. Unsave one first.",
                            {"max": REPLAY_SAVES_MAX})
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute(
                "INSERT OR IGNORE INTO replay_saves (code, account_id, saved_at) VALUES (?, ?, ?)",
                (code, acc.id, time.time()))
        replay_copy_saved(rp["file"])
        core.log(f"replays: account {acc.id} saves {replay_shown(code)}")
        achievement_store.source_changed("replays", [acc.id])        # round ACHUB: Home Movies
    elif not on and acc.id in saves:
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute("DELETE FROM replay_saves WHERE code = ? AND account_id = ?", (code, acc.id))
        if len(saves) == 1 and rp["file"] and replays_saved_dir():
            try:
                os.remove(os.path.join(replays_saved_dir(), rp["file"]))
            except OSError:
                pass
        core.log(f"replays: account {acc.id} unsaves {replay_shown(code)}")
    else:
        return False, got
    return True, replay_lookup(code) or got


def replay_moderate(action, code, actor, reason):
    """ACTION "remove" or "restore" on replay CODE by ACTOR for REASON (both required), logged in mod_log (target
    "replay CODE"). A removed replay answers 404 by its code; its file stays to its expiry (restore brings it back
    until then). @return (changed, the lookup after), or raises 404"""
    if action not in ("remove", "restore") or not actor or not reason.strip():
        raise ValueError("remove|restore, an actor and a reason")
    got = replay_lookup(code, admin=True)
    if got is None:
        raise core.Fail(404, "not_found", REPLAY_GONE)
    now = time.time()
    with records.RECORDS.mu, records.RECORDS.tx():
        if action == "remove":
            n = records.RECORDS.db.execute(
                "UPDATE replays SET removed_at = ?, removed_by = ?, removed_reason = ? WHERE code = ? "
                "AND removed_at IS NULL", (now, actor[:64], reason.strip()[:200], code)).rowcount
        else:
            n = records.RECORDS.db.execute(
                "UPDATE replays SET removed_at = NULL, removed_by = NULL, removed_reason = NULL "
                "WHERE code = ? AND removed_at IS NOT NULL", (code,)).rowcount
        records.RECORDS.db.execute(
            "INSERT INTO mod_log (at, actor, action, target, reason, runs) VALUES (?, ?, ?, ?, ?, ?)",
            (now, actor[:64], action, f"replay {code}", reason.strip()[:200], n))
    core.log(
        f"replays: {actor} {action}s replay {replay_shown(code)}{'' if n else ' (no change)'} ({reason.strip()[:80]})")
    return n > 0, replay_lookup(code, admin=True)


def replay_checked(build, code, result, tick=None, detail=""):
    """ssx3-ops replays-check's verdict: replay CODE plays (or "changed": the race differs from FIRST_BAD_TICK) on
    BUILD, a release's build. @return False when there is no such replay"""
    if result not in REPLAY_RESULTS or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.+_-]{0,63}", build or ""):
        raise ValueError("BUILD CODE plays|changed [TICK] [DETAIL]")
    with records.RECORDS.mu, records.RECORDS.tx():
        if not records.RECORDS.db.execute("SELECT 1 FROM replays WHERE code = ?", (code,)).fetchone():
            return False
        records.RECORDS.db.execute("INSERT OR REPLACE INTO replay_builds (code, build, result, first_bad_tick, detail, "
                                   "checked_at) VALUES (?, ?, ?, ?, ?, ?)",
                                   (code, build, result, tick, (detail or "")[:200], time.time()))
    return True


def replays_sweep(now=None):
    """The retention (Q-RY1): a replay goes at the end of its 30 days unless a save keeps it (saved, not removed, and
    not "changed" on the current release: replay_alive); a code whose log never came goes after REPLAY_PENDING_S.
    @return the codes dropped"""
    if not replays_on():
        return []
    now = time.time() if now is None else now
    cur = replay_current_build()
    with records.RECORDS.mu:
        rows = records.RECORDS.db.execute(
            "SELECT code, file, removed_at, created_at, expires_at, build, EXISTS (SELECT 1 FROM replay_saves s WHERE "
            "s.code = r.code) AS saved, (SELECT result FROM replay_builds b WHERE b.code = r.code AND b.build = ?) AS "
            "here FROM replays r WHERE (file IS NULL AND created_at < ?) OR expires_at <= ?",
            (cur, now - REPLAY_PENDING_S, now)).fetchall()
    drop = [r["code"] for r in rows
            if not replay_alive(r, [1] if r["saved"] else [], {cur: {"result": r["here"]}} if r["here"] else {}, now)]
    if drop:
        replay_drop(drop)
        core.log(f"replays: {len(drop)} replay(s) past their {REPLAY_DAYS} days (or with no log) dropped")
    return drop


def replays_startup():
    """At the hub's start: the folders (0700); a replay whose file is gone from the replays folder put back from its
    saved copy, else dropped; files and saved copies no row names removed; then the sweep."""
    if not replays_on():
        core.log("replays: off" + (" (no --state or --replays)" if records.RECORDS is not None else " (no records)"))
        return
    d, sd = replays_dir(), replays_saved_dir()
    try:                                        # (a folder the hub can't write: replays off, said, rather than codes
        os.makedirs(d, mode=0o700, exist_ok=True)   # that never get their file)
        probe = os.path.join(d, f".probe{os.getpid()}")
        write_private(probe, b"")
        os.remove(probe)
    except OSError as e:
        core.ARGS.replays = "off"
        core.log(f"replays: OFF: {d} is not writable ({e.strerror or e}); the box: install -d -o ssx3 -g ssx3 -m 0700 "
                 "/srv/ssx3/replays (OPS.md 19), then restart the hub")
        return
    with records.RECORDS.mu:
        rows = records.RECORDS.db.execute("SELECT code, file FROM replays WHERE file IS NOT NULL").fetchall()
        saved = {r[0] for r in records.RECORDS.db.execute(
            "SELECT DISTINCT r.file FROM replays r JOIN replay_saves s ON "
            "s.code = r.code WHERE r.file IS NOT NULL")}
    have = set(os.listdir(d))
    gone, back = [], 0
    for r in rows:
        if r["file"] in have:
            continue
        copy = os.path.join(sd, r["file"]) if sd else ""
        if copy and os.path.isfile(copy):
            with open(copy, "rb") as f:
                write_private(os.path.join(d, r["file"]), f.read())
            back += 1
        else:
            gone.append(r["code"])
    if gone and len(gone) == len(rows) - back and not any(r["file"] in have for r in rows):
        core.log(f"replays: none of the {len(rows)} replays' files is in {d}: another folder than before? (--replays; "
                 "nothing dropped: a missing file's code answers 404 until its 30 days end)")
        gone = []
    replay_drop(gone)
    named = {r["file"] for r in rows}
    stray = [os.path.join(d, f) for f in have if f.endswith(".tmp") or (f.endswith(".ssx3il") and f not in named)]
    if sd and os.path.isdir(sd):
        stray += [os.path.join(sd, f) for f in os.listdir(sd) if f not in saved]
    for f in stray:
        try:
            os.remove(f)
        except OSError:
            pass
    n, total = replays_total()
    core.log(f"replays: {n} in {d} ({total:,} bytes; the cap {core.ARGS.replays_cap:g} MB)"
             + (f"; {back} put back from their saved copies" if back else "")
             + (f"; {len(gone)} whose file is gone dropped" if gone else "")
             + (f"; {len(stray)} stray file(s) removed" if stray else ""))
    replays_sweep()


def replays_tick():
    """The sweep every REPLAY_SWEEP_S (a thread)."""
    while not core.STOP.wait(REPLAY_SWEEP_S):
        try:
            replays_sweep()
        except Exception as e:
            core.log(f"replays: the sweep: {type(e).__name__}: {e}")


def replays_forget(account_id):
    """An account's deletion: its saves go (its rides stay in the records, "Deleted rider")."""
    if not replays_on():
        return
    with records.RECORDS.mu, records.RECORDS.tx():
        records.RECORDS.db.execute("DELETE FROM replay_saves WHERE account_id = ?", (account_id,))


class ReplayLookups:
    """The by-code lookups' limit (REPLAY_LOOKUPS in REPLAY_WINDOW s per key, then REPLAY_LOCKOUT s locked)."""

    def __init__(self):
        self.w, self.mu = {}, threading.Lock()

    def take(self, keys, now=None):
        """One lookup for each of KEYS. @return 0 when allowed, else the seconds until the lock ends"""
        now = time.monotonic() if now is None else now
        with self.mu:
            for k in keys:
                w = self.w.get(k)
                if w is not None and w[2] > now:
                    return w[2] - now
            wait = 0.0
            for k in keys:
                w = self.w.setdefault(k, [now, 0, 0.0])
                if now - w[0] >= REPLAY_WINDOW:
                    w[0], w[1] = now, 0
                w[1] += 1
                if w[1] > REPLAY_LOOKUPS:
                    w[2] = now + REPLAY_LOCKOUT
                    wait = REPLAY_LOCKOUT
            if len(self.w) > 50000:             # forget quiet keys
                self.w = {k: v for k, v in self.w.items() if v[2] > now or now - v[0] < REPLAY_WINDOW}
            return wait


REPLAY_LIMITS = ReplayLookups()


def replay_limit(*keys):
    """Raises 429 rate_limited when one of KEYS is over the by-code lookups' limit (4.4)."""
    wait = REPLAY_LIMITS.take(keys)
    if wait > 0:
        raise core.Fail(429, "rate_limited", "Too many replay lookups. Try again in 10 minutes.",
                        {"retry_ms": int(wait * 1000) + 1})
