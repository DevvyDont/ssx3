"""The records file (results.db): every race's results, the leaderboards and their epochs, and the kept input logs of
the top runs (docs/online/LEADERBOARDS.md).
"""
import hashlib
import json
import os
import re
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

from . import achievement_store, core, courses, levels, ranked_rating, trackpacks


# ---- what the file holds (docs/online/LEADERBOARDS.md) ----
# Every race's result goes into one SQLite file (--records; default results.db beside --state; no --state: in memory):
# the race (races), each of its riders, AI and DNF too (race_riders), each heat's places and values (race_heats), and
# each eligible human run (runs: LEADERBOARDS.md section 2) on its board and epoch. A heat's runs go in at the heat's
# end (its "[match] heat H of N over" line in the server's log), a single-heat race's at the race's end. The boards are
# COURSES' (table boards); a board's rows are each account's best run there (the view bests, the tie rule: one value
# shares a rank, the earlier run listed first). The reads (board_json, bests_json, boards_json) take the viewer and the
# account explicitly: the API v1 (Handler.records_call) serves them, and the website's internal API will serve the
# same. Moderation (runs_moderate: remove / restore, each logged in mod_log) is the admin socket's `records` command
# until the internal API. Values are never edited. One connection under its own lock (never the hub's LOCK inside it);
# WAL; `records backup` writes a consistent copy (the sqlite3 backup API) for the ops backup (notes/online/OPS.md).

LOCATION_CODES = ("ARA1", "BRA2", "CRA3", "DRA4", "ERA5", "ASS1", "DSS2", "ESS3", "ABA1", "CBA2", "EBA3", "BHP1",
                  "CHP2", "EHP3", "ABC1", "DBC2", "EBC3")     # eBELocationID 0-16 (pc/record/inputrecord.cpp's)
COURSE_TITLES = ("Snow Jam", "Metro-City", "Ruthless Ridge", "Intimidator", "Gravitude", "R&B", "Style Mile",
                 "Kick Doubt", "Crow's Nest", "Launch Time", "Much-2-Much", "The Junction", "Schizophrenia",
                 "Perpendiculous", "Happiness", "Ruthless", "The Throne")
TIME_EVENTS = ("race", "peakrace")      # boards of the finish time (ms, lower is better); the others: score, higher
DELETED_RIDER = "Deleted rider"         # a deleted account's runs stay, under this name (the user, 2026-12-10)
RECORDS_SCHEMA = 5                      # round L4: runs.input_log, the table input_logs; round R1: levels and ranks;
                                        # round RP2: replays, replay_saves, replay_builds; round ACHUB: ach_*
RECORDS = None                          # the open Records (main; the self-test's own)
# round LE: a run row's race format (races.format, the same file since LB1: derived, no schema change; run_format)
RUN_FORMAT_SQL = "(SELECT races.format FROM races WHERE races.run_key = {0}.run_key) AS race_format"
# round K8 (CTM3_TECH.md 7.3; the user's answer 22): with --ctm a row's race also says whether it was a career event
# (races.kind 'ctm', a column only a --ctm hub adds): "solo" (one human: the Career tag), "coop" (two: Co-op), else
# NULL; ctm_records_on appends it to RUN_FORMAT_SQL, so every read that gives `format` gives `career` too
RUN_FORMAT_BASE = RUN_FORMAT_SQL
RUN_CAREER_SQL = ("(SELECT CASE WHEN races.kind = 'ctm' THEN CASE WHEN races.humans > 1 THEN 'coop' ELSE 'solo' END "
                  "END FROM races WHERE races.run_key = {0}.run_key) AS race_career")
# round RP2: a row's race's replay code (a log in, not removed; the sweep drops expired ones), or NULL
REPLAY_SQL = ("(SELECT replays.code FROM replays WHERE replays.run_key = {0}.run_key AND replays.file IS NOT NULL AND "
              "replays.removed_at IS NULL) AS replay")


def fnv64(data, h=0xCBF29CE484222325):
    """FNV-1a 64 of DATA (an input log's sum: pc/net/inputlog.cpp PcInputLogFnv64)."""
    for b in data:
        h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


def inputlog_header(path):
    """Round L4: an input log's header (pc/net/inputlog.h) as a dict of its lines' values ("finish": the crossings'
    tuples; "bytes": the file's size), its payload's size and sum checked. Round RP2: versions 1 and 2 (round RP1:
    version 2's header lines "hash_version H M" and "motion N", its N motion hashes after the state hashes, in the
    payload and its sum). Round K4: version 3 too (round K3: an online career segment's; its "career <slot> <bytes>
    <coded bytes>" lines, a list in "careers", and their coded bytes after the motion hashes in the payload).
    @return (dict, "") or (None, why)"""
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError as e:
        return None, f"cannot read it ({e.strerror})"
    end = data.find(b"\n.\n")
    if not data.startswith(b"ssx3inputlog ") or end < 0:
        return None, "not an input log"
    head = {"finish": [], "careers": [], "bytes": len(data)}
    try:
        for line in data[:end].decode("ascii", "replace").split("\n"):
            k, _, v = line.partition(" ")
            if k == "finish":
                head["finish"].append(tuple(int(x) for x in v.split()))
            elif k == "career":                 # round K4 (version 3): slot, the file's bytes, its coded bytes
                head["careers"].append(tuple(int(x) for x in v.split()))
            else:
                head[k] = v
    except ValueError:
        return None, "its header is malformed"
    version = (head.get("ssx3inputlog") or "").split()[0] if head.get("ssx3inputlog") else ""
    if version not in ("1", "2", "3"):
        return None, f"an input log of version {version or '?'} (this hub reads versions 1 to 3)"
    if version != "3" and head["careers"] or any(len(c) != 3 for c in head["careers"]):
        return None, "its header is malformed"
    try:
        motion = int(head.get("motion", "0")) if version in ("2", "3") else 0
        n = int(head["desc"]) + int(head["frames"]) + 8 * (int(head["hashes"]) + motion) \
            + sum(c[2] for c in head["careers"])
        total = int(head["sum"], 16)
    except (KeyError, ValueError):
        return None, "its header is incomplete"
    payload = data[end + 3:]
    if len(payload) != n:
        return None, f"its payload is {len(payload)} bytes, its header says {n}"
    if fnv64(payload) != total:
        return None, "its sum does not hold (changed or damaged)"
    return head, ""


def inputlogs_dir():
    """Where the kept input logs are (--input-logs; default inputlogs/ beside --state), or None (none kept)."""
    if core.ARGS.input_logs:
        return os.path.abspath(core.ARGS.input_logs)
    return os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "inputlogs") if core.ARGS.state else None


def inputlogs_make_room(need, who):
    """The cap (--input-logs-cap MB): room for NEED more bytes, made by dropping the logs no run needs now (no run of
    theirs in a top 10 or removed; inputlog_spare), oldest first. @return True when there is room"""
    cap = int(core.ARGS.input_logs_cap * 1048576)
    n, total = RECORDS.inputlog_total()
    if total + need <= cap:
        return True
    dropped, freed = [], 0
    for file, size in RECORDS.inputlog_spare():
        if total - freed + need <= cap:
            break
        try:
            os.remove(os.path.join(inputlogs_dir(), file))
        except OSError:
            pass
        RECORDS.inputlog_drop(file)
        dropped.append(file)
        freed += size
    if dropped:
        more = " ..." if len(dropped) > 4 else ""
        core.log(
            f"{who}: records: input logs over the cap ({core.ARGS.input_logs_cap:g} MB): {len(dropped)} log(s) of runs no "
            f"longer in a top 10 dropped ({freed:,} bytes; {', '.join(dropped[:4])}{more})")
    if total - freed + need <= cap:
        return True
    core.log(f"{who}: records: input logs at the cap ({core.ARGS.input_logs_cap:g} MB, {n - len(dropped)} logs, "
             f"{total - freed:,} bytes), every one a top-10 or a removed run's: this log is not kept (raise "
             "--input-logs-cap)")
    return False


def inputlog_keep(run_key, src, run_ids, who):
    """RUN_IDS of race RUN_KEY entered a top 10: its input log SRC (the race server's) is copied into inputlogs_dir()
    as <run_key>.ssx3il (0600, through a .tmp) and becomes their reference, within the cap. @return the file or None"""
    d = inputlogs_dir()
    if d is None:
        core.log(f"{who}: records: run(s) {', '.join(map(str, run_ids))} in a top 10; no input log is kept (no --state "
                 "or --input-logs)")
        return None
    head, why = inputlog_header(src)
    if head is None:
        core.log(f"{who}: records: run(s) {', '.join(map(str, run_ids))} in a top 10, but the race server's input log "
                 f"is not kept: {why} ({src})")
        return None
    if not inputlogs_make_room(head["bytes"], who):
        return None
    os.makedirs(d, mode=0o700, exist_ok=True)
    file = f"{run_key}.ssx3il"
    with open(src, "rb") as f:
        data = f.read()
    tmp = os.path.join(d, file + ".tmp")
    with open(os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "wb") as f:
        f.write(data)
    os.replace(tmp, os.path.join(d, file))
    RECORDS.inputlog_keep(file, run_key, head, hashlib.sha256(data).hexdigest(), run_ids)
    core.log(f"{who}: records: input log kept for run(s) {', '.join(map(str, run_ids))}: {file}, {len(data):,} bytes, "
             f"{head.get('ticks', '?')} ticks of {head.get('slots', '?')} human slot(s), "
             f"{head.get('heats', '?').split()[0]} heat(s), build {head.get('build', '?')}")
    return file


def iso(t):
    """A time as the API gives it: ISO 8601 in UTC to the second ("2026-12-10T15:20:31Z"), or None."""
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(t)) if t else None


def board_catalogue():
    """The boards: one per COURSES row and board mode (a Race; a trick event's Jam: a solo run is a Jam of one; round
    LE: a Showoff's runs go on its event's Jam board, each row tagged by run_format). No board: Free Ride (no
    objective). Round TO: the Track Packs' boards are pack_boards' (keyed by the track's content hash; boards_refresh
    puts them after these). @return [dict] in COURSES' order"""
    out = []
    for c in courses.COURSES:
        for mode in ("race", "jam"):
            ev = courses.course_event(c, mode)
            if ev is None:
                continue
            timed = ev in TIME_EVENTS
            title = c.title or COURSE_TITLES[c.location]
            name = f"{title} {'Race' if timed else 'Jam'}" if c.type == "marathon" else f"{title} - {courses.EVENT_NAMES[ev]}"
            out.append({"id": f"{ev}-{LOCATION_CODES[c.location].lower()}", "game": "ssx3", "pack": -1,
                        "location": c.location, "code": LOCATION_CODES[c.location], "type": c.type, "peak": c.peak,
                        "event": ev, "event_name": courses.EVENT_NAMES[ev], "format": "" if timed else "jam",
                        "title": title,
                        "name": name, "kind": "time_ms" if timed else "score",
                        "better": "lower" if timed else "higher", "engine": "", "hash": "", "current": True})
    return out


def pack_board_id(event, row):
    """Round TO: a Track Packs track's board for EVENT (race, slopestyle): "<event>-<game>-<the content hash's first 12
    hex digits>" ("slopestyle-tricky-3f9a1c2b7d10"; ^[a-z0-9-]{1,40}$): a conversion that changes the track's files
    is another track, with boards of its own. Round AK: unless its manifest names the conversion whose boards it keeps
    (`board`: one that changes only what is drawn), whose hash then names them."""
    return f"{event}-{row['game']}-{row.get('board', row['hash'])[:12]}"


def pack_boards():
    """Round TO: the boards of the current pack set's tracks (PACKS), in the Track Packs menu's order: a Race board
    where the track offers Race, a Slopestyle board (Jam; a Showoff's runs go on it tagged, as SSX 3's) where it
    offers Jam; never Free Ride. Location 22, code "", peak None, type "" (round BC1: a course in PACK_KINDS its kind's,
    "backcountry" or "bigair", as SSX 3's courses of that kind: the website groups by it); `name`
    says the game ("Snowdream (SSX Tricky) - Race": titles repeat across games)."""
    out = []
    for r in trackpacks.PACKS["tracks"]:
        for mode in ("race", "jam"):
            if mode not in r["modes"]:
                continue
            ev = courses.TYPE_EVENTS[courses.pack_type(r["engine"])][mode]  # (round BC1: a backcountry's, a Big Air's
                                                                            # own)
            timed = ev in TIME_EVENTS
            out.append({"id": pack_board_id(ev, r), "game": r["game"], "pack": r["pack"], "location": 22, "code": "",
                        "type": courses.PACK_KINDS.get(r["engine"], ""), "peak": None, "event": ev,
                        "event_name": courses.EVENT_NAMES[ev],
                        "format": "" if timed else "jam", "title": r["title"],
                        "name": f"{r['title']} ({trackpacks.PACK_NAMES[r['game']]}) - {courses.EVENT_NAMES[ev]}",
                        "kind": "time_ms" if timed else "score", "better": "lower" if timed else "higher",
                        "engine": r["engine"], "hash": r.get("board", r["hash"])[:12], "current": True})
    return out


BOARDS = {b["id"]: b for b in board_catalogue()}


def boards_refresh():
    """Round TO: BOARDS again, in place (its readers hold the dict): SSX 3's (board_catalogue), the current pack set's
    (pack_boards, the menu's order), then the Track Packs boards the records hold for tracks no longer current (an
    older conversion: `current` false; their runs stay readable, nothing new goes on them). The current ones go into
    the records' boards table."""
    cur = board_catalogue() + pack_boards()
    ids, old = {b["id"] for b in cur}, []
    if RECORDS is not None:
        with RECORDS.mu:
            rows = RECORDS.db.execute("SELECT id, json FROM boards WHERE game != 'ssx3' ORDER BY rowid").fetchall()
        for r in rows:
            try:
                b = json.loads(r["json"]) if r["id"] not in ids else None
            except ValueError:
                b = None
            if isinstance(b, dict) and b.get("id") == r["id"]:
                old.append(dict(b, current=False))
    BOARDS.clear()
    BOARDS.update((b["id"], b) for b in cur + old)
    if RECORDS is not None:
        RECORDS.boards_put(cur)


def board_of(race):
    """RACE's board: (board id, "") or (None, why it has none: LEADERBOARDS.md sections 1 and 2). Round LE (the user,
    2026-12-11): every online run counts, whatever its lobby's rules (contact on or off, any humans / AI split) or
    format (a Showoff on its event's Jam board); left out: a test race, a Track Packs track, Free Ride. Which runs of
    a race go on: Race.add_heat_runs (a human's, finished, not AUTO at the finish, above 0; each heat its own run)."""
    if core.ARGS is not None and core.ARGS.test_force_event:
        return None, "a test race (--test-force-event)"
    if race.event == "freeride":
        return None, "Free Ride (no objective)"
    if int(race.track.get("pack", -1)) >= 0:    # round TO: the track's own boards (pack_boards)
        row = trackpacks.pack_row(race.track)
        bid = pack_board_id(race.event, row) if row is not None else ""
        if not BOARDS.get(bid, {}).get("current"):
            return None, f"no board for {race.event} on the Track Packs track {race.track.get('engine', '')}"
        return bid, ""
    loc = int(race.track.get("location", 0))
    bid = f"{race.event}-{LOCATION_CODES[loc].lower()}" if 0 <= loc < len(LOCATION_CODES) else ""
    if bid not in BOARDS:
        return None, f"no board for {race.event} at location {loc}"
    return bid, ""


def run_format(board, race_format):
    """Round LE: a run's format as the API gives it (a row's `format`): "showoff" (its race a Showoff: the "1v1"
    tag), else "jam" on a trick event's board, "race" on a race's. RACE_FORMAT: its race's (races.format, stored for
    every race since LB1: "" / jam / showoff; None when the row lacks it)."""
    if race_format == "showoff":
        return "showoff"
    return "race" if BOARDS.get(board, {}).get("kind") == "time_ms" else "jam"


def rider_shown(account_id, stored):
    """The one place that decides how a rider of the records reads (board rows, bests, races; LEADERBOARDS.md 9.1):
    (name, deleted). The account's current rider name; a deleted account's "Deleted rider" and `deleted` (the user,
    2026-12-10: its runs stay; round LB2: the website links a name only when `deleted` is false). Offline
    (--records-dump with no --state) the name stored with the run."""
    if account_id is None:
        return DELETED_RIDER, True
    acc = core.S.accounts.get(account_id)
    if acc is not None and acc.name_set and acc.name:
        return acc.name, False
    return (stored, False) if not core.S.accounts else (DELETED_RIDER, True)


class Records:
    """The records file (round LB1): its tables, the writes at a heat's and a race's end, the reads, moderation."""

    SCHEMA = """
    CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT);
    CREATE TABLE IF NOT EXISTS epochs (id TEXT PRIMARY KEY, label TEXT NOT NULL, started_at REAL NOT NULL,
        ended_at REAL);
    CREATE TABLE IF NOT EXISTS boards (id TEXT PRIMARY KEY, game TEXT NOT NULL, pack INTEGER NOT NULL,
        location INTEGER, code TEXT, type TEXT, peak INTEGER, event TEXT NOT NULL, kind TEXT NOT NULL,
        better TEXT NOT NULL, title TEXT, json TEXT NOT NULL, updated_at REAL);
    CREATE TABLE IF NOT EXISTS races (run_key TEXT PRIMARY KEY, race_id INTEGER, started_at REAL, ended_at REAL,
        outcome TEXT NOT NULL, pack INTEGER, location INTEGER, engine TEXT, title TEXT, mode INTEGER, type TEXT,
        format TEXT, event TEXT, rules_json TEXT, from_lobby INTEGER, humans INTEGER, ai INTEGER, heats INTEGER,
        build TEXT, data_hash TEXT, epoch TEXT, board TEXT, board_why TEXT);
    CREATE TABLE IF NOT EXISTS race_riders (run_key TEXT NOT NULL, slot INTEGER NOT NULL, account_id INTEGER,
        name_at_time TEXT, character INTEGER, place INTEGER, finished INTEGER, dnf INTEGER, auto INTEGER,
        time_ms INTEGER, score INTEGER, match_total INTEGER, PRIMARY KEY (run_key, slot));
    CREATE TABLE IF NOT EXISTS race_heats (run_key TEXT NOT NULL, heat INTEGER NOT NULL, slot INTEGER NOT NULL,
        place INTEGER, value INTEGER, dnf INTEGER, auto INTEGER, PRIMARY KEY (run_key, heat, slot));
    CREATE TABLE IF NOT EXISTS runs (id INTEGER PRIMARY KEY AUTOINCREMENT, board TEXT NOT NULL, epoch TEXT NOT NULL,
        account_id INTEGER, name_at_time TEXT NOT NULL, character INTEGER, value INTEGER NOT NULL,
        sv INTEGER NOT NULL, run_key TEXT NOT NULL, heat INTEGER NOT NULL, slot INTEGER NOT NULL, build TEXT,
        at REAL NOT NULL, removed_at REAL, removed_by TEXT, removed_reason TEXT, input_log TEXT,
        UNIQUE (run_key, heat, slot));
    CREATE INDEX IF NOT EXISTS runs_board ON runs (board, epoch, account_id, sv);
    CREATE INDEX IF NOT EXISTS runs_account ON runs (account_id);
    CREATE TABLE IF NOT EXISTS mod_log (id INTEGER PRIMARY KEY AUTOINCREMENT, at REAL NOT NULL, actor TEXT NOT NULL,
        action TEXT NOT NULL, target TEXT NOT NULL, reason TEXT NOT NULL, runs INTEGER NOT NULL);
    CREATE TABLE IF NOT EXISTS input_logs (file TEXT PRIMARY KEY, run_key TEXT NOT NULL, bytes INTEGER NOT NULL,
        sha256 TEXT NOT NULL, kept_at REAL NOT NULL, build TEXT, data_hash TEXT, epoch TEXT, ticks INTEGER,
        heats INTEGER);
    CREATE VIEW IF NOT EXISTS bests AS SELECT * FROM (SELECT runs.*, ROW_NUMBER() OVER (PARTITION BY board, epoch,
        account_id ORDER BY sv, at, id) AS nth FROM runs WHERE removed_at IS NULL) WHERE nth = 1;
    """
    # round R1 (RANKED.md 7.1, schema 3): the columns added to schema 2's tables (ALTERed on an older file), then the
    # tables of levels, XP and (R2) ranks. As built: race_heats gains ride_ms / bot_ms / idle_ms too (the riding line
    # is per heat, and XP pays heat by heat); race_riders' are the sums over the heats.
    COLUMNS_3 = (("races", "ranked", "TEXT"), ("races", "season", "TEXT"), ("races", "rated", "TEXT"),
                 ("race_riders", "ride_ms", "INTEGER"), ("race_riders", "bot_ms", "INTEGER"),
                 ("race_riders", "idle_ms", "INTEGER"), ("race_riders", "left_match", "INTEGER"),
                 ("race_riders", "no_show", "INTEGER"), ("race_heats", "ride_ms", "INTEGER"),
                 ("race_heats", "bot_ms", "INTEGER"), ("race_heats", "idle_ms", "INTEGER"),
                 ("epochs", "season", "TEXT"), ("race_heats", "bot_end", "INTEGER"))     # (round UR: bot_end)
    SCHEMA_3 = """
    CREATE TABLE IF NOT EXISTS seasons (id TEXT PRIMARY KEY, label TEXT NOT NULL, started_at REAL NOT NULL,
        ended_at REAL, carried_from TEXT, params TEXT NOT NULL);
    CREATE TABLE IF NOT EXISTS ratings (account_id INTEGER NOT NULL, ladder TEXT NOT NULL, season TEXT NOT NULL,
        mu REAL NOT NULL, sigma REAL NOT NULL, rp INTEGER NOT NULL, placed INTEGER NOT NULL, matches INTEGER NOT NULL,
        wins INTEGER NOT NULL, opponents INTEGER NOT NULL, peak_rp INTEGER, peak_at REAL, last_at REAL,
        PRIMARY KEY (account_id, ladder, season));
    CREATE TABLE IF NOT EXISTS rating_events (id INTEGER PRIMARY KEY AUTOINCREMENT, run_key TEXT NOT NULL,
        heat INTEGER NOT NULL DEFAULT 0,
        ladder TEXT NOT NULL, season TEXT NOT NULL, account_id INTEGER NOT NULL, slot INTEGER NOT NULL,
        place INTEGER NOT NULL, humans INTEGER NOT NULL, outcome TEXT NOT NULL, mu0 REAL, sigma0 REAL, mu1 REAL,
        sigma1 REAL, rp0 INTEGER, rp1 INTEGER, expected REAL, rp_place INTEGER, rp_catch_up INTEGER, at REAL NOT NULL,
        UNIQUE (run_key, heat, account_id));
    CREATE TABLE IF NOT EXISTS voids (run_key TEXT NOT NULL, account_id INTEGER NOT NULL DEFAULT 0,
        kind TEXT NOT NULL, at REAL NOT NULL, actor TEXT NOT NULL, reason TEXT NOT NULL, undone_at REAL,
        PRIMARY KEY (run_key, account_id, kind));
    CREATE TABLE IF NOT EXISTS xp_events (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL,
        run_key TEXT, heat INTEGER, reason TEXT NOT NULL, xp INTEGER NOT NULL, rules INTEGER NOT NULL,
        source TEXT NOT NULL, at REAL NOT NULL, voided INTEGER NOT NULL DEFAULT 0);
    CREATE INDEX IF NOT EXISTS xp_account ON xp_events (account_id, at);
    CREATE INDEX IF NOT EXISTS xp_run ON xp_events (run_key);
    CREATE TABLE IF NOT EXISTS levels (account_id INTEGER PRIMARY KEY, xp INTEGER NOT NULL, level INTEGER NOT NULL,
        updated_at REAL NOT NULL);
    CREATE TABLE IF NOT EXISTS penalties (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL,
        run_key TEXT, ladder TEXT NOT NULL, kind TEXT NOT NULL, rp INTEGER NOT NULL DEFAULT 0, at REAL NOT NULL,
        until REAL NOT NULL);
    CREATE TABLE IF NOT EXISTS unlocks (account_id INTEGER NOT NULL, kind TEXT NOT NULL, id TEXT NOT NULL,
        at REAL NOT NULL, PRIMARY KEY (account_id, kind, id));
    CREATE INDEX IF NOT EXISTS race_riders_account ON race_riders (account_id);
    CREATE VIEW IF NOT EXISTS course_stats AS SELECT rr.account_id, r.pack, r.location, r.engine, r.event,
        MAX(r.board) AS board, MAX(r.title) AS title, COUNT(*) AS races,
        SUM(rr.finished AND rr.auto = 0) AS finished, SUM(rr.place = 1) AS wins, SUM(rr.place <= 3) AS podiums,
        SUM(COALESCE(rr.ride_ms, CASE WHEN rr.auto = 0 THEN max(0, r.ended_at - r.started_at - 30) * 1000 ELSE 0 END))
            / 60000.0 AS minutes, MAX(r.ended_at) AS last_at
        FROM race_riders rr JOIN races r USING (run_key)
        WHERE rr.account_id IS NOT NULL AND r.outcome IN ('finished', 'ended')
            AND COALESCE(r.board_why, '') NOT LIKE 'a test race%'
        GROUP BY rr.account_id, r.pack, r.location, r.engine, r.event;
    """

    # round RP2 (REPLAYS.md 8, schema 4): a code per match with a log (its file in the replays folder), the riders'
    # saves, the release checks' verdicts (ssx3-ops replays-check). IF NOT EXISTS: a schema-3 file gains them on open.
    SCHEMA_4 = """
    CREATE TABLE IF NOT EXISTS replays (code TEXT PRIMARY KEY, run_key TEXT NOT NULL UNIQUE, file TEXT, bytes INTEGER,
        sha256 TEXT, build TEXT, build_id TEXT, data_hash TEXT, tables_hash TEXT, track_hash TEXT, ticks INTEGER,
        heats INTEGER, version INTEGER, created_at REAL NOT NULL, expires_at REAL NOT NULL, removed_at REAL,
        removed_by TEXT, removed_reason TEXT);
    CREATE INDEX IF NOT EXISTS replays_expires ON replays (expires_at);
    CREATE TABLE IF NOT EXISTS replay_saves (code TEXT NOT NULL, account_id INTEGER NOT NULL, saved_at REAL NOT NULL,
        PRIMARY KEY (code, account_id));
    CREATE INDEX IF NOT EXISTS replay_saves_account ON replay_saves (account_id, saved_at);
    CREATE TABLE IF NOT EXISTS replay_builds (code TEXT NOT NULL, build TEXT NOT NULL, result TEXT NOT NULL,
        first_bad_tick INTEGER, detail TEXT, checked_at REAL NOT NULL, PRIMARY KEY (code, build));
    """

    # round ACHUB (achievement_store.py, schema 5): the earned steps (`seen`: the game has shown it; `history`: earned
    # by the events from before the list), each account's summed facts, the [feat] counters by event and heat (heat 0:
    # where it rode; `ride`: a career ride with no race row, its riding times), the events ridden with a friend, the titles
    # from before the list. An older hub leaves them alone. Round ACLIVE: ach_live, what a ride had given when a
    # step was earned in it (a hub of 0.10.7 neither reads nor writes it).
    SCHEMA_5 = """
    CREATE TABLE IF NOT EXISTS ach_steps (account_id INTEGER NOT NULL, id TEXT NOT NULL, step INTEGER NOT NULL,
        at REAL NOT NULL, xp INTEGER NOT NULL, history INTEGER NOT NULL DEFAULT 0, seen INTEGER NOT NULL DEFAULT 0,
        PRIMARY KEY (account_id, id, step));
    CREATE TABLE IF NOT EXISTS ach_state (account_id INTEGER PRIMARY KEY, agg TEXT NOT NULL, sig TEXT NOT NULL,
        rules INTEGER NOT NULL, updated_at REAL NOT NULL);
    CREATE TABLE IF NOT EXISTS ach_feats (run_key TEXT NOT NULL, heat INTEGER NOT NULL, account_id INTEGER NOT NULL,
        at REAL NOT NULL, ride TEXT, data TEXT NOT NULL, PRIMARY KEY (run_key, heat, account_id));
    CREATE INDEX IF NOT EXISTS ach_feats_account ON ach_feats (account_id);
    CREATE TABLE IF NOT EXISTS ach_friends (run_key TEXT NOT NULL, account_id INTEGER NOT NULL,
        PRIMARY KEY (run_key, account_id));
    CREATE INDEX IF NOT EXISTS ach_friends_account ON ach_friends (account_id);
    CREATE TABLE IF NOT EXISTS ach_legacy (account_id INTEGER NOT NULL, id TEXT NOT NULL,
        PRIMARY KEY (account_id, id));
    CREATE TABLE IF NOT EXISTS ach_live (n INTEGER PRIMARY KEY, run_key TEXT NOT NULL, account_id INTEGER NOT NULL,
        at REAL NOT NULL, facts TEXT NOT NULL);
    CREATE INDEX IF NOT EXISTS ach_live_account ON ach_live (account_id);
    """

    def replay_sql(self, table):
        """REPLAY_SQL on TABLE, or NULL AS replay on a file without the replays table (--records-dump of an older
        file)."""
        return REPLAY_SQL.format(table) if self.replays else "NULL AS replay"

    def migrate_ur(self):
        """Round UR (RANKED.md 19; schema 3 before its first deployment): rating_events gains `heat` (a heats series
        rates each heat: UNIQUE (run_key, heat, account_id)), and v2's ladder `showoff` is `trick`. Idempotent."""
        db = self.db
        cols = [c[1] for c in db.execute("PRAGMA table_info(rating_events)")]
        if "heat" not in cols:
            m = re.search(r"CREATE TABLE IF NOT EXISTS rating_events \(.*?\);", self.SCHEMA_3, re.S)
            db.executescript("BEGIN; ALTER TABLE rating_events RENAME TO rating_events_v2; " + m.group(0)
                             + f" INSERT INTO rating_events (heat, {', '.join(cols)}) SELECT 0, {', '.join(cols)} FROM "
                             "rating_events_v2; DROP TABLE rating_events_v2; COMMIT;")
            core.log("records: round UR: rating_events.heat added (each heat of a series is rated)")
        n = 0
        for table, col in (("ratings", "ladder"), ("rating_events", "ladder"), ("penalties", "ladder"),
                           ("races", "ranked")):
            n += db.execute(f"UPDATE {table} SET {col} = 'trick' WHERE {col} = 'showoff'").rowcount
        for sid, raw in db.execute("SELECT id, params FROM seasons").fetchall():
            pj = json.loads(raw or "{}")
            lad = pj.get("mu_at_0_ladder") or {}
            if "showoff" in lad:
                lad["trick"] = lad.pop("showoff")
                db.execute("UPDATE seasons SET params = ? WHERE id = ?", (json.dumps(pj, sort_keys=True), sid))
                n += 1
        if n:
            core.log(f"records: round UR: the ladder showoff renamed trick ({n} row(s))")

    def migrate_lm(self):
        """Round LM (RANKED.md 21; 0.9.0 is live with `trick` rows): the ladder `trick` (and any v2 `showoff` left) is
        `freestyle` in ratings, rating_events, penalties, races.ranked and seasons.params' mu_at_0_ladder. One
        transaction; idempotent (a second open changes nothing). @return the rows changed"""
        db, n = self.db, 0
        db.execute("BEGIN")
        try:
            for table, col in (("ratings", "ladder"), ("rating_events", "ladder"), ("penalties", "ladder"),
                               ("races", "ranked")):
                n += db.execute(f"UPDATE {table} SET {col} = 'freestyle' WHERE {col} IN ('trick', 'showoff')").rowcount
            for sid, raw in db.execute("SELECT id, params FROM seasons").fetchall():
                pj = json.loads(raw or "{}")
                lad = pj.get("mu_at_0_ladder") or {}
                old = [k for k in ("trick", "showoff") if k in lad]
                if old:
                    for k in old:
                        v = lad.pop(k)
                        lad.setdefault("freestyle", v)
                    db.execute("UPDATE seasons SET params = ? WHERE id = ?", (json.dumps(pj, sort_keys=True), sid))
                    n += 1
            db.execute("COMMIT")
        except Exception:
            db.execute("ROLLBACK")
            raise
        if n:
            core.log(f"records: round LM: the ladder trick renamed freestyle ({n} row(s))")
        return n

    def __init__(self, path, epoch, label="", readonly=False):
        import sqlite3
        self.path, self.epoch, self.mu = path or ":memory:", epoch, threading.Lock()
        self.readonly = readonly
        if readonly:                            # --records-dump: the file as it is (its open epoch the current)
            self.db = sqlite3.connect(f"file:{urllib.parse.quote(path)}?mode=ro", uri=True, check_same_thread=False)
            self.db.row_factory = sqlite3.Row
            row = self.db.execute("SELECT id FROM epochs WHERE ended_at IS NULL").fetchone()
            self.epoch = row[0] if row else epoch
            self.replays = self.db.execute("SELECT 1 FROM sqlite_master WHERE name = 'replays'").fetchone() is not None
            return
        self.db = sqlite3.connect(self.path, check_same_thread=False, isolation_level=None)
        self.db.row_factory = sqlite3.Row
        self.db.execute("PRAGMA busy_timeout = 5000")
        if path:
            self.db.execute("PRAGMA journal_mode = WAL")
            self.db.execute("PRAGMA synchronous = NORMAL")
            try:
                os.chmod(path, 0o600)
            except OSError:
                pass
        with self.mu:
            old = self.db.execute("SELECT 1 FROM sqlite_master WHERE name = 'runs'").fetchone() is not None
            if old and "input_log" not in [c[1] for c in self.db.execute("PRAGMA table_info(runs)")]:
                self.db.execute("ALTER TABLE runs ADD COLUMN input_log TEXT")   # round L4: schema 1 -> 2
                core.log("records: schema 1 -> 2 (round L4: runs.input_log, the table input_logs)")
            self.db.executescript(self.SCHEMA)  # (its own transaction: executescript commits first)
            added = []
            for table, col, kind in self.COLUMNS_3:     # round R1: schema 2 -> 3 (RANKED.md 7.1)
                if col not in [c[1] for c in self.db.execute(f"PRAGMA table_info({table})")]:
                    self.db.execute(f"ALTER TABLE {table} ADD COLUMN {col} {kind}")
                    added.append(f"{table}.{col}")
            self.db.executescript(self.SCHEMA_3)
            if old and added:
                core.log(f"records: schema 2 -> 3 (round R1: levels, XP, ranks' tables; {len(added)} columns)")
            had4 = self.db.execute("SELECT 1 FROM sqlite_master WHERE name = 'replays'").fetchone() is not None
            self.db.executescript(self.SCHEMA_4)   # round RP2: schema 3 -> 4 (REPLAYS.md 8)
            self.replays = True
            had5 = self.db.execute("SELECT 1 FROM sqlite_master WHERE name = 'ach_steps'").fetchone() is not None
            self.db.executescript(self.SCHEMA_5)   # round ACHUB: schema 4 -> 5 (HUB.md 96)
            if old and not had5:
                core.log("records: schema 4 -> 5 (round ACHUB: the achievements' tables)")
            if old and not had4:
                core.log("records: schema 3 -> 4 (round RP2: replays, replay_saves, replay_builds)")
            self.migrate_ur()
            self.migrate_lm()                   # round LM: the ladder trick is freestyle
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO meta VALUES ('schema_version', ?)", (str(RECORDS_SCHEMA),))
            # round R1: when the file became schema 3 (--xp-rebuild: races that ended before it are the backfill's,
            # those after the live award's); a new file has nothing to backfill
            if not self.db.execute("SELECT 1 FROM meta WHERE key = 'schema3_at'").fetchone():
                self.db.execute("INSERT INTO meta VALUES ('schema3_at', ?)", (repr(time.time()),))
                if not self.db.execute("SELECT 1 FROM races LIMIT 1").fetchone():
                    self.db.execute("INSERT OR REPLACE INTO meta VALUES ('xp_backfill', ?)",
                                    (json.dumps({"at": time.time(), "events": 0, "races": 0}),))
            self.boards_write([b for b in BOARDS.values() if b.get("current", True)])
            now, carried = time.time(), None
            if not self.db.execute("SELECT 1 FROM epochs WHERE id = ?", (epoch,)).fetchone():
                self.db.execute("UPDATE epochs SET ended_at = ? WHERE ended_at IS NULL", (now,))
                self.db.execute("INSERT INTO epochs (id, label, started_at, ended_at) VALUES (?, ?, ?, NULL)",
                                (epoch, label or epoch.capitalize(), now))
                # round R1: a new epoch closes the open ranked season and opens its own (RANKED.md 3.5's default,
                # `new`; round R2's --ranked-season carry keeps the open one, the new epoch counting toward it)
                if ranked_rating.ranked_season_mode() == "new":
                    old = self.db.execute("SELECT id FROM seasons WHERE ended_at IS NULL").fetchone()
                    carried = old[0] if old else None
                    self.db.execute("UPDATE seasons SET ended_at = ? WHERE ended_at IS NULL", (now,))
            else:
                self.db.execute("UPDATE epochs SET ended_at = ? WHERE ended_at IS NULL AND id != ?", (now, epoch))
                self.db.execute("UPDATE epochs SET ended_at = NULL WHERE id = ?", (epoch,))
                if label:
                    self.db.execute("UPDATE epochs SET label = ? WHERE id = ?", (label, epoch))
            lost = self.db.execute("UPDATE races SET outcome = 'lost' WHERE outcome = 'racing'").rowcount
            # round R1: the open ranked season (RANKED.md 3.5; R2 rates it): the epoch's id when none is open yet,
            # and the epoch counts toward the open season
            season = self.db.execute("SELECT id FROM seasons WHERE ended_at IS NULL").fetchone()
            if season is None:                  # (round R2: the soft reset from the season just closed, if any)
                ranked_rating.ranked_season_open(self.db, epoch, label, now, carried)
                season = (epoch,)
            self.db.execute("UPDATE epochs SET season = ? WHERE id = ? AND season IS NULL", (season[0], epoch))
        if lost:
            core.log(f"records: {lost} race(s) under way at the hub's last stop marked lost")
        try:
            levels.xp_backfill(self)            # round R1: once, on a file with races and no XP (RANKED.md 7.2)
        except Exception as e:                  # (logged; the hub runs on: --xp-rebuild can redo it)
            core.log(f"records: XP backfill: {type(e).__name__}: {e}")
        try:
            ranked_rating.ranked_backfill(self)  # round UR: once, the past matches through the rating (RANKED.md 19.5)
        except Exception as e:                  # (logged; the hub runs on: --ranked-replay can redo a season)
            core.log(f"records: rating backfill: {type(e).__name__}: {e}")

    def boards_write(self, boards):
        """The boards table's rows of BOARDS (dicts; under self.mu, in a transaction): new ones in, known ones'
        title and json brought up to date."""
        for b in boards:
            self.db.execute("INSERT INTO boards (id, game, pack, location, code, type, peak, event, kind, better, "
                            "title, json) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) ON CONFLICT (id) DO UPDATE "
                            "SET title = excluded.title, json = excluded.json",
                            (b["id"], b["game"], b["pack"], b["location"], b["code"], b["type"], b["peak"],
                             b["event"], b["kind"], b["better"], b["title"], json.dumps(dict(b, current=True))))

    def boards_put(self, boards):
        """Round TO: boards_write in its own transaction (the pack set's boards at its load); none on a read-only
        records file (--records-dump)."""
        if getattr(self, "readonly", False):
            return
        with self.mu, self.tx():
            self.boards_write(boards)

    def tx(self):
        """A write transaction (BEGIN IMMEDIATE .. COMMIT, ROLLBACK on an error). Under self.mu."""
        db = self.db

        class Tx:
            def __enter__(self):
                db.execute("BEGIN IMMEDIATE")

            def __exit__(self, kind, *a):
                db.execute("COMMIT" if kind is None else "ROLLBACK")
        return Tx()

    # ---- the writes -------------------------------------------------------------------------------------------------

    def race_start(self, race):
        """The race's row as it starts (outcome "racing": a hub stopped meanwhile leaves it "lost")."""
        t = race.track
        c = courses.course_of(t)
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO races (run_key, race_id, started_at, outcome, pack, location, "
                            "engine, title, mode, type, format, event, rules_json, from_lobby, humans, ai, heats, "
                            "data_hash, epoch, board, board_why, ranked, season) VALUES (?, ?, ?, 'racing', ?, ?, ?, "
                            "?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                            (race.run_key, race.id, time.time(), int(t.get("pack", -1)), int(t.get("location", 0)),
                             str(t.get("engine", "")), str(t.get("title", "")), int(t.get("mode", 0)),
                             c.type if c else "pack", race.rules.get("format", ""), race.event,
                             json.dumps(race.rules, sort_keys=True), int(race.lobby is not None), len(race.humans),
                             race.ai, int(race.rules.get("heats", 1) or 1), race.humans[0].data if race.humans else "",
                             self.epoch, race.board, race.board_why, getattr(race, "ladder", "") or None,
                             getattr(race, "season", None) if getattr(race, "ladder", "") else None))

    def add_runs(self, board, runs):
        """Eligible runs (dicts: account_id, name, character, value, run_key, heat, slot, build, at) onto BOARD in
        this epoch; a run already in (its race, heat and slot) is kept. @return the runs added"""
        better = BOARDS[board]["better"]
        n = 0
        with self.mu, self.tx():
            for r in runs:
                n += self.db.execute(
                    "INSERT OR IGNORE INTO runs (board, epoch, account_id, name_at_time, character, value, sv, "
                    "run_key, heat, slot, build, at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                    (board, self.epoch, r["account_id"], r["name"], r["character"], r["value"],
                     r["value"] if better == "lower" else -r["value"], r["run_key"], r["heat"], r["slot"],
                     r["build"], r["at"])).rowcount
            if n:
                self.db.execute("UPDATE boards SET updated_at = ? WHERE id = ?", (time.time(), board))
        return n

    def race_end(self, race, rows, heats, outcome, build, ride=None):
        """The race's end: its row, every rider (AI and DNF too), every heat's places and values. Round R1: RIDE (the
        race server's riding lines, ride_lines: {heat: {slot: (ride ms, bot ms, idle ms, the bot at the end)}}; {}
        from a server before 0.9.0) gives each human's and heat's ride_ms, bot_ms and idle_ms, and left_match: AUTO at
        the end (the bot drove the last heat's end or finish crossing, a Showoff's frozen score, the bot's final
        crossing)."""
        ride = ride or {}
        last = max(ride) if ride else None
        with self.mu, self.tx():
            self.db.execute("UPDATE races SET ended_at = ?, outcome = ?, build = ?, heats = ? WHERE run_key = ?",
                            (time.time(), outcome, build, max([1] + [h for h, _ in heats]), race.run_key))
            for r in rows:
                human = 0 <= r["slot"] < len(race.humans)
                mine = [v[r["slot"]] for v in ride.values() if r["slot"] in v] if human else []
                sums = [sum(m[k] for m in mine) for k in range(3)] if mine else [None] * 3
                left = no_show = None
                if human:
                    left = int(bool(r["auto"]) or bool(r.get("frozen"))
                               or bool(last is not None and r["slot"] in ride[last] and ride[last][r["slot"]][3]))
                    if getattr(race, "ladder", ""):     # round R2 (RANKED.md 3.2, 3.6): the bot's share; no-shows
                        # (round UR: in every rated match; a heats series' riders by each heat's own share instead,
                        # ranked_results, so a rider who joined in a later heat keeps that heat's result and XP)
                        left = int(left or (len(ride) <= 1 and ranked_rating.bot_share_left(*sums)))
                        no_show = int(r["slot"] in race.no_shows)
                self.db.execute("INSERT OR REPLACE INTO race_riders (run_key, slot, account_id, name_at_time, "
                                "character, place, finished, dnf, auto, time_ms, score, match_total, ride_ms, bot_ms, "
                                "idle_ms, left_match, no_show) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, "
                                "?)",
                                (race.run_key, r["slot"], r["id"] if human else None, r["name"], r["character"],
                                 r["place"], int(bool(r["finished"])), int(bool(r.get("dnf", not r["finished"]))),
                                 int(bool(r["auto"])), r["time_ms"], r.get("score", -1), r.get("match_total"),
                                 sums[0], sums[1], sums[2], left, no_show))
            for h, slots in heats:
                for slot, v in slots.items():
                    rd = ride.get(h, {}).get(slot) if 0 <= slot < len(race.humans) else None
                    self.db.execute("INSERT OR REPLACE INTO race_heats (run_key, heat, slot, place, value, dnf, auto, "
                                    "ride_ms, bot_ms, idle_ms, bot_end) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                                    (race.run_key, h, slot, v["place"], v["value"], v["dnf"], v["auto"],
                                     rd[0] if rd else None, rd[1] if rd else None, rd[2] if rd else None,
                                     rd[3] if rd else None))

    # ---- the reads --------------------------------------------------------------------------------------------------

    def epoch_ok(self, epoch):
        with self.mu:
            return self.db.execute("SELECT 1 FROM epochs WHERE id = ?", (epoch,)).fetchone() is not None

    def board_rows(self, board, epoch):
        """BOARD's ranked rows in EPOCH (each account's best; RANK: one value, one rank), in the board's order."""
        with self.mu:
            return self.db.execute("SELECT *, RANK() OVER (ORDER BY sv) AS rank, " + RUN_FORMAT_SQL.format("bests")
                                   + ", " + self.replay_sql("bests")
                                   + " FROM bests WHERE board = ? AND epoch = ? ORDER BY sv, at, id",
                                   (board, epoch)).fetchall()

    def tops(self, epoch, n):
        """Round WLB: every board's first N ranked rows in EPOCH, each board's in board_rows' order (the boards list's
        top 3: one query, not one per board). @return {board: [rows]}"""
        out = {}
        with self.mu:
            for r in self.db.execute("SELECT * FROM (SELECT *, RANK() OVER (PARTITION BY board ORDER BY sv) AS rank, "
                                     "ROW_NUMBER() OVER (PARTITION BY board ORDER BY sv, at, id) AS place, "
                                     + RUN_FORMAT_SQL.format("bests") + ", " + self.replay_sql("bests")
                                     + " FROM bests WHERE epoch = ?) WHERE place <= ? "
                                     "ORDER BY board, place", (epoch, n)):
                out.setdefault(r["board"], []).append(r)
        return out

    def best_of(self, board, epoch, account_id, without_key=None):
        """ACCOUNT_ID's best run on BOARD in EPOCH (WITHOUT_KEY: leaving that race's runs out), or None."""
        with self.mu:
            return self.db.execute("SELECT * FROM runs WHERE board = ? AND epoch = ? AND account_id = ? AND "
                                   "removed_at IS NULL AND run_key != ? ORDER BY sv, at, id LIMIT 1",
                                   (board, epoch, account_id, without_key or "")).fetchone()

    def rank_of(self, board, epoch, sv):
        with self.mu:
            return 1 + self.db.execute("SELECT COUNT(*) FROM bests WHERE board = ? AND epoch = ? AND sv < ?",
                                       (board, epoch, sv)).fetchone()[0]

    def counts(self, epoch):
        with self.mu:
            return {r[0]: r[1] for r in self.db.execute("SELECT board, COUNT(*) FROM bests WHERE epoch = ? GROUP BY "
                                                        "board", (epoch,))}

    def updated(self):
        with self.mu:
            return {r[0]: r[1] for r in self.db.execute("SELECT id, updated_at FROM boards")}

    def epochs(self):
        with self.mu:
            return [{"id": r["id"], "label": r["label"], "started_at": iso(r["started_at"]),
                     "ended_at": iso(r["ended_at"]), "current": r["id"] == self.epoch}
                    for r in self.db.execute("SELECT * FROM epochs ORDER BY started_at")]

    def removed_runs(self, board, epoch):
        with self.mu:
            return self.db.execute("SELECT *, NULL AS rank, " + RUN_FORMAT_SQL.format("runs") + " FROM runs WHERE "
                                   "board = ? AND epoch = ? AND removed_at IS NOT NULL ORDER BY sv, at, id",
                                   (board, epoch)).fetchall()

    def account_bests(self, account_id, epoch):
        with self.mu:
            return self.db.execute("SELECT *, " + RUN_FORMAT_SQL.format("bests") + ", " + self.replay_sql("bests")
                                   + " FROM bests WHERE account_id = ? AND epoch = ? ORDER BY board",
                                   (account_id, epoch)).fetchall()

    # ---- round LB2: the race reads and the moderation's lists (the internal API: HUB.md section 40) -----------------

    def race_page(self, account_id=None, location=None, event=None, outcomes=("finished", "ended"), after=None,
                  limit=50, board=None):
        """Races newest first (started_at, then run_key, both descending) with ACCOUNT_ID among their riders, at SSX 3's
        LOCATION, of EVENT, their outcome in OUTCOMES (None: any but "racing"), after AFTER ((started_at, run_key):
        the previous page's last). @return at most LIMIT + 1 rows (one more: there is a next page)"""
        where, args = ["outcome != 'racing'"], []
        if outcomes:
            where.append(f"outcome IN ({', '.join('?' * len(outcomes))})")
            args += list(outcomes)
        if account_id is not None:
            where.append("run_key IN (SELECT run_key FROM race_riders WHERE account_id = ?)")
            args.append(account_id)
        if location is not None:
            where += ["pack = -1", "location = ?"]
            args.append(location)
        if event:
            where.append("event = ?")
            args.append(event)
        if board:                               # round TO: its board (races.board)
            where.append("board = ?")
            args.append(board)
        if after is not None:
            where.append("(started_at < ? OR (started_at = ? AND run_key < ?))")
            args += [after[0], after[0], after[1]]
        with self.mu:
            return self.db.execute(f"SELECT *, {self.replay_sql('races')} FROM races WHERE {' AND '.join(where)} "
                                   "ORDER BY started_at DESC, run_key DESC LIMIT ?", args + [limit + 1]).fetchall()

    def race_one(self, run_key):
        with self.mu:
            return self.db.execute(f"SELECT *, {self.replay_sql('races')} FROM races WHERE run_key = ?",
                                   (run_key,)).fetchone()

    def race_riders(self, run_keys):
        """Every rider (AI and DNF too) of the races RUN_KEYS. @return {run_key: [rows in slot order]}"""
        out = {k: [] for k in run_keys}
        if run_keys:
            with self.mu:
                for r in self.db.execute(f"SELECT * FROM race_riders WHERE run_key IN "
                                         f"({', '.join('?' * len(run_keys))}) ORDER BY run_key, slot", list(run_keys)):
                    out[r["run_key"]].append(r)
        return out

    def race_detail(self, run_key):
        """One race's heats (heat, slot order) and runs (removed ones too). @return (heats, runs)"""
        with self.mu:
            return (self.db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot",
                                    (run_key,)).fetchall(),
                    self.db.execute("SELECT * FROM runs WHERE run_key = ? ORDER BY heat, slot", (run_key,)).fetchall())

    def run_one(self, run_id):
        with self.mu:
            return self.db.execute("SELECT *, NULL AS rank, " + RUN_FORMAT_SQL.format("runs") + " FROM runs WHERE "
                                   "id = ?", (run_id,)).fetchone()

    def run_page(self, account_id=None, board=None, epoch=None, removed=None, before=None, limit=50):
        """Runs newest first (id descending), removed ones too (REMOVED True: only them; False: none of them), of
        ACCOUNT_ID, on BOARD, in EPOCH, with ids below BEFORE. @return at most LIMIT + 1 rows"""
        where, args = ["1"], []
        for col, v in (("account_id", account_id), ("board", board), ("epoch", epoch)):
            if v is not None:
                where.append(f"{col} = ?")
                args.append(v)
        if removed is not None:
            where.append("removed_at IS NOT NULL" if removed else "removed_at IS NULL")
        if before is not None:
            where.append("id < ?")
            args.append(before)
        with self.mu:
            return self.db.execute(f"SELECT *, NULL AS rank, {RUN_FORMAT_SQL.format('runs')} FROM runs WHERE "
                                   f"{' AND '.join(where)} ORDER BY id DESC LIMIT ?", args + [limit + 1]).fetchall()

    def best_id(self, board, epoch, account_id):
        """The run that is ACCOUNT_ID's best on BOARD in EPOCH (the view bests), or None."""
        with self.mu:
            r = self.db.execute("SELECT id FROM bests WHERE board = ? AND epoch = ? AND account_id = ?",
                                (board, epoch, account_id)).fetchone()
        return r[0] if r else None

    # ---- round L4: the kept input logs (LEADERBOARDS.md section 12) ------------------------------------------------

    def top10(self, board, epoch, run_ids):
        """Of RUN_IDS (just recorded on BOARD in EPOCH), those in the board's top 10 now: the account's best there
        (the view bests) with a rank of 10 or better (the board's own rank). @return [run id]"""
        with self.mu:
            return [r[0] for r in self.db.execute(
                f"SELECT id FROM bests WHERE board = ? AND epoch = ? AND id IN ({', '.join('?' * len(run_ids))}) AND "
                "(SELECT COUNT(*) FROM bests b WHERE b.board = bests.board AND b.epoch = bests.epoch AND b.sv < "
                "bests.sv) < 10", [board, epoch] + list(run_ids))] if run_ids else []

    def inputlog_keep(self, file, run_key, head, sha, run_ids):
        """The kept log FILE (its HEAD: inputlog_header's) of RUN_KEY becomes RUN_IDS' reference."""
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO input_logs VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                            (file, run_key, head["bytes"], sha, time.time(), head.get("build", ""),
                             head.get("data", ""), head.get("epoch", ""), int(head.get("ticks", 0)),
                             int(head.get("heats", "0").split()[0])))
            self.db.execute(f"UPDATE runs SET input_log = ? WHERE id IN ({', '.join('?' * len(run_ids))})",
                            [file] + list(run_ids))

    def inputlog_total(self):
        with self.mu:
            return self.db.execute("SELECT COUNT(*), COALESCE(SUM(bytes), 0) FROM input_logs").fetchone()

    def inputlog_spare(self):
        """The kept logs no run needs now, oldest first: none of their runs in its board's top 10 (in its epoch) or
        removed (a moderated run keeps its log: the evidence). @return [(file, bytes)]"""
        with self.mu:
            return [(r[0], r[1]) for r in self.db.execute(
                "SELECT file, bytes FROM input_logs l WHERE NOT EXISTS (SELECT 1 FROM runs r WHERE r.input_log = "
                "l.file AND (r.removed_at IS NOT NULL OR r.id IN (SELECT id FROM bests b WHERE b.board = r.board AND "
                "b.epoch = r.epoch AND (SELECT COUNT(*) FROM bests c WHERE c.board = b.board AND c.epoch = b.epoch "
                "AND c.sv < b.sv) < 10))) ORDER BY kept_at, file")]

    def inputlog_drop(self, file):
        """FILE's row and its runs' reference go (the file itself: the caller's)."""
        with self.mu, self.tx():
            self.db.execute("DELETE FROM input_logs WHERE file = ?", (file,))
            self.db.execute("UPDATE runs SET input_log = NULL WHERE input_log = ?", (file,))

    def inputlog_rows(self, limit=50):
        with self.mu:
            return self.db.execute("SELECT l.*, (SELECT GROUP_CONCAT(id) FROM runs WHERE input_log = l.file) AS runs "
                                   "FROM input_logs l ORDER BY kept_at DESC LIMIT ?", (limit,)).fetchall()

    def inputlog_of(self, run_id):
        with self.mu:
            return self.db.execute("SELECT r.id, r.board, r.epoch, r.run_key, r.heat, r.slot, r.value, r.input_log, "
                                   "l.bytes, l.sha256, l.kept_at, l.ticks FROM runs r LEFT JOIN input_logs l ON "
                                   "l.file = r.input_log WHERE r.id = ?", (int(run_id),)).fetchone()

    def mod_page(self, before=None, limit=50):
        """The moderation log newest first, ids below BEFORE. @return at most LIMIT + 1 rows"""
        with self.mu:
            return self.db.execute("SELECT * FROM mod_log WHERE id < ? ORDER BY id DESC LIMIT ?",
                                   (before if before is not None else 2 ** 62, limit + 1)).fetchall()

    def account_data(self, account_id):
        """Everything the records hold about ACCOUNT_ID (its data export): its runs (removed ones too) and its rows of
        race_riders with their races. @return (runs, [(race_riders row, races row)])"""
        with self.mu:
            runs = self.db.execute("SELECT *, NULL AS rank FROM runs WHERE account_id = ? ORDER BY id",
                                   (account_id,)).fetchall()
            rides = self.db.execute("SELECT * FROM race_riders WHERE account_id = ? ORDER BY run_key, slot",
                                    (account_id,)).fetchall()
            races = {r["run_key"]: r for r in self.db.execute(
                "SELECT * FROM races WHERE run_key IN (SELECT run_key FROM race_riders WHERE account_id = ?)",
                (account_id,))}
        return runs, [(x, races.get(x["run_key"])) for x in rides]

    # ---- moderation (the user, 2026-12-10: separate from an account's deletion; values are never edited) ----------

    def moderate(self, action, actor, reason, run_id=None, account_id=None, board=None):
        """ACTION "remove" or "restore": one run (RUN_ID), or all of ACCOUNT_ID's runs on BOARD (None: every board),
        by ACTOR for REASON (both required); logged in mod_log. @return the runs changed"""
        if action not in ("remove", "restore") or not actor or not reason.strip():
            raise ValueError("remove|restore, an actor and a reason")
        if run_id is not None:
            where, args, target = "id = ?", [int(run_id)], f"run {int(run_id)}"
        elif account_id is not None:
            where, args = "account_id = ?", [int(account_id)]
            target = f"account {int(account_id)}, " + (f"board {board}" if board else "every board")
            if board:
                where, args = where + " AND board = ?", args + [board]
        else:
            raise ValueError("a run id or an account")
        now = time.time()
        with self.mu, self.tx():
            boards = [r[0] for r in self.db.execute(f"SELECT DISTINCT board FROM runs WHERE {where}", args)]
            if action == "remove":
                n = self.db.execute(f"UPDATE runs SET removed_at = ?, removed_by = ?, removed_reason = ? WHERE {where} "
                                    "AND removed_at IS NULL", [now, actor[:64], reason.strip()[:200]] + args).rowcount
            else:
                n = self.db.execute(f"UPDATE runs SET removed_at = NULL, removed_by = NULL, removed_reason = NULL "
                                    f"WHERE {where} AND removed_at IS NOT NULL", args).rowcount
            self.db.execute("INSERT INTO mod_log (at, actor, action, target, reason, runs) VALUES (?, ?, ?, ?, ?, ?)",
                            (now, actor[:64], action, target, reason.strip()[:200], n))
            for b in boards:
                self.db.execute("UPDATE boards SET updated_at = ? WHERE id = ?", (now, b))
            if n:                               # round ACHUB: an event with a run removed gives no achievement
                aids = {r[0] for r in self.db.execute(f"SELECT DISTINCT account_id FROM runs WHERE {where}", args)}
                for aid in sorted(aids & set(core.S.accounts)):
                    if achievement_store.rederive(self.db, aid, now):
                        levels.level_write(self.db, aid, now)
        core.log(f"records: {actor} {action}s {target}: {n} run(s) ({reason.strip()[:80]})")
        return n

    def mod_log(self, limit=50, offset=0):
        with self.mu:
            return [{"id": r["id"], "at": iso(r["at"]), "actor": r["actor"], "action": r["action"],
                     "target": r["target"], "reason": r["reason"], "runs": r["runs"]}
                    for r in self.db.execute("SELECT * FROM mod_log ORDER BY id DESC LIMIT ? OFFSET ?",
                                             (limit, offset))]

    def backup(self, dest):
        """A consistent copy of the file (the sqlite3 backup API) at DEST (0600, atomic)."""
        import sqlite3
        tmp = dest + ".tmp"
        if os.path.exists(tmp):
            os.remove(tmp)
        out = sqlite3.connect(tmp)
        try:
            with self.mu:
                self.db.backup(out)
            out.execute("PRAGMA journal_mode = DELETE")     # (the copy one file: no WAL beside it)
        finally:
            out.close()
        os.chmod(tmp, 0o600)
        os.replace(tmp, dest)
        return dest


def records_open():
    """--records FILE (default: results.db beside --state; none: in memory) and --records-epoch. @return Records"""
    path = core.ARGS.records if core.ARGS.records not in (None, "") else (
        os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "results.db") if core.ARGS.state else "")
    if path == ":memory:":
        path = ""
    rec = Records(path, core.ARGS.records_epoch, core.ARGS.records_epoch_label)
    with rec.mu:
        n = rec.db.execute("SELECT COUNT(*) FROM runs").fetchone()[0]
    core.log(f"records: {path or 'in memory'}, epoch {core.ARGS.records_epoch}, {n} runs, {len(BOARDS)} boards")
    return rec


def row_json(r, viewer=None, admin=False):
    """One board row as the API gives it: never an account id (the admin read's aside), the name the account has now;
    round LE: its run's `format` (race | jam | showoff: run_format; a Showoff's run shows the "1v1" tag)."""
    ch = r["character"] if r["character"] is not None else -1
    name, deleted = rider_shown(r["account_id"], r["name_at_time"])
    out = {"rank": r["rank"], "run_id": r["id"], "name": name, "deleted": deleted,     # (round LB2: deleted)
           "character": ch, "character_name": courses.NAMES[ch] if 0 <= ch < len(courses.NAMES) else "",
           "value": r["value"],
           "at": iso(r["at"]), "build": r["build"] or "", "build_label": core.build_label(r["build"]) if r["build"]
           else "",
           "epoch": r["epoch"], "run_key": r["run_key"], "heat": r["heat"],
           "format": run_format(r["board"], r["race_format"] if "race_format" in r.keys() else None),
           "you": viewer is not None and r["account_id"] == viewer}
    if "race_career" in r.keys():               # round K8 (--ctm only): a career run's tag, "solo" / "coop", or null
        out["career"] = r["race_career"]
    if "replay" in r.keys():                    # round RP2: its race's replay code (null: none, removed or expired)
        out["replay"] = r["replay"]
    if admin:
        out.update({"account_id": r["account_id"], "name_at_time": r["name_at_time"],
                    "removed": None if r["removed_at"] is None else {"at": iso(r["removed_at"]), "by": r["removed_by"],
                                                                      "reason": r["removed_reason"]}})
    return out


def board_meta(board, epoch, counts=None, updated=None):
    b = dict(BOARDS[board])
    b["entries"] = (counts if counts is not None else RECORDS.counts(epoch)).get(board, 0)
    b["updated_at"] = iso((updated if updated is not None else RECORDS.updated()).get(board))
    return b


def records_epoch(text):
    """The records' `epoch=` (both APIs): TEXT, or the current epoch. @return the epoch, or raises 404"""
    epoch = text or RECORDS.epoch
    if not RECORDS.epoch_ok(epoch):
        raise core.Fail(404, "not_found", "No such epoch.")
    return epoch


def records_paging(arg):
    """A board's paging (LEADERBOARDS.md 9.3; both APIs): `limit` 1-50 (default 25), `page` (1-based; wins) or
    `offset`. ARG(name) gives a query value ("": none). @return (offset, limit), or raises 400"""
    def number(k, default, lo, hi):
        try:
            v = int(arg(k) or default)
        except ValueError:
            v = lo - 1
        if not lo <= v <= hi:
            raise core.Fail(400, "bad_request", f"{k}: a whole number from {lo} to {hi}.")
        return v
    limit = number("limit", 25, 1, 50)
    return ((number("page", 1, 1, 100000) - 1) * limit if arg("page") else number("offset", 0, 0, 10 ** 7)), limit


def board_row_json(r, viewer=None, admin=False):
    """One row of a board everyone sees: row_json's, with what its rider shows now (round ACWEB); not for ADMIN's read."""
    out = row_json(r, viewer, admin)
    if not admin:
        out["look"] = {} if out["deleted"] else achievement_store.look_of(r["account_id"])
    return out


def boards_json(epoch=None, top=0):
    """GET /v1/records: every board with its entries in EPOCH (default: the current), and the epochs. Round WLB: TOP
    (`top=`, 1-3; 0 none) gives each board `top`, its first TOP rows as its own page's (`[]` for an empty board; never
    a viewer's: `you` false)."""
    epoch = epoch or RECORDS.epoch
    counts, updated = RECORDS.counts(epoch), RECORDS.updated()
    boards = [board_meta(b, epoch, counts, updated) for b in BOARDS]
    if top:
        tops = RECORDS.tops(epoch, top)
        for b in boards:
            b["top"] = [board_row_json(r) for r in tops.get(b["id"], [])]
    return {"epoch": epoch, "epochs": RECORDS.epochs(), "boards": boards}


def records_top(text):
    """The boards list's `top=` (both APIs; round WLB): "" none, else 1-3. @return int, or raises 400"""
    if text == "":
        return 0
    if not re.fullmatch(r"[0-3]", text):
        raise core.Fail(400, "bad_request", "top: a whole number from 0 to 3.")
    return int(text)


def board_json(board, epoch=None, offset=0, limit=25, viewer=None, around=None, admin=False):
    """GET /v1/records/{board}: BOARD's rows OFFSET .. OFFSET + LIMIT in EPOCH (default: the current), the total,
    VIEWER's rows marked `you` (an account id, or None), AROUND (an account id) the rows around that account's (two
    above, two below: `around`; [] when it has no entry), its own row (`viewer_row`, with VIEWER). ADMIN: the removed
    runs too, unranked, each with `removed` (and the account ids)."""
    epoch = epoch or RECORDS.epoch
    rows = RECORDS.board_rows(board, epoch)
    if admin:
        rows = sorted(list(rows) + list(RECORDS.removed_runs(board, epoch)), key=lambda r: (r["sv"], r["at"], r["id"]))
    out = {"board": board_meta(board, epoch), "epoch": epoch, "total": len(rows), "offset": offset, "limit": limit,
           "rows": [board_row_json(r, viewer, admin) for r in rows[offset:offset + limit]], "around": None,
           "viewer_row": None}
    if around is not None:
        k = next((i for i, r in enumerate(rows) if r["account_id"] == around and r["rank"] is not None), None)
        out["around"] = [] if k is None else [board_row_json(r, viewer, admin) for r in rows[max(0, k - 2):k + 3]]
    if viewer is not None:
        mine = next((r for r in rows if r["account_id"] == viewer and r["rank"] is not None), None)
        out["viewer_row"] = board_row_json(mine, viewer, admin) if mine else None
    return out


def bests_json(account_id, epoch=None):
    """GET /v1/me/records (and the website's per-account bests): ACCOUNT_ID's best on each board in EPOCH, its rank
    and the board's entries."""
    epoch = epoch or RECORDS.epoch
    counts = RECORDS.counts(epoch)
    out = []
    for r in RECORDS.account_bests(account_id, epoch):
        row = row_json(dict(r, rank=RECORDS.rank_of(r["board"], epoch, r["sv"])), account_id)
        row.update({"board": r["board"], "board_name": BOARDS[r["board"]]["name"], "kind": BOARDS[r["board"]]["kind"],
                    "entries": counts.get(r["board"], 0), "game": BOARDS[r["board"]]["game"]})   # (round TO: game)
        out.append(row)
    return {"epoch": epoch, "bests": out}


def records_badges(race, eligible):
    """L2: each human's `best`, `rank` and `new_best` on RACE's board and epoch (ELIGIBLE: the accounts with a run
    of this race on it). @return {account id: {best, rank, new_best}}"""
    out = {}
    for aid in eligible:
        after = RECORDS.best_of(race.board, RECORDS.epoch, aid)
        if after is None:
            continue
        before = RECORDS.best_of(race.board, RECORDS.epoch, aid, without_key=race.run_key)
        out[aid] = {"best": after["value"], "rank": RECORDS.rank_of(race.board, RECORDS.epoch, after["sv"]),
                    "new_best": after["run_key"] == race.run_key and (before is None or after["sv"] < before["sv"])}
    return out


def records_dump(board=None):
    """--records-dump [BOARD]: the records file's boards (entries) and each board's top 10 (or BOARD's 50), offline."""
    d = boards_json()
    print(f"records: {RECORDS.path}, epoch {d['epoch']} (epochs: "
          f"{', '.join(e['id'] + ('*' if e['current'] else '') for e in d['epochs'])})")
    for b in d["boards"]:
        if (board and b["id"] != board) or (not board and not b["entries"]):
            continue
        rows = board_json(b["id"], None, 0, 50 if board else 10)["rows"]
        print(f"{b['id']} ({b['name']}): {b['entries']} entries")
        for r in rows:
            v = (f"{r['value'] // 60000}:{r['value'] // 1000 % 60:02d}.{r['value'] // 10 % 100:02d}"
                 if b["kind"] == "time_ms" else f"{r['value']:,} pts")
            print(f"  {r['rank']:>3}. {r['name']:<12} {r['character_name']:<8} {v:>12}  {r['at']}  {r['run_key']} "
                  f"heat {r['heat']}" + ("  1v1" if r["format"] == "showoff" else ""))
    return 0


def game_of(pack):
    """Round TO: a track's source game as the API names it: "ssx3" (pack -1), "ssx", "tricky", else "custom"."""
    return "ssx3" if pack is None or pack < 0 else trackpacks.PACK_GAME_OF.get(pack, "custom")


def track_json(row):
    """A recorded race's track: SSX 3's location, code and title (the board catalogue's), its type and peak. Round
    TO: `game` (ssx3, tricky, ssx) and `engine`; a Track Packs track's location is 22, its code "", its type "" (round
    BC1: PACK_KINDS' for a course there) and its peak None, its title the catalogue's when it raced."""
    loc, pack, typ = row["location"], row["pack"], row["type"] or ""
    ssx3 = pack == -1 and isinstance(loc, int) and 0 <= loc < len(LOCATION_CODES)
    c = next((c for c in courses.COURSES if ssx3 and c.location == loc and c.type == typ), None)
    title = (c.title if c is not None and c.title else COURSE_TITLES[loc]) if ssx3 else (row["title"] or "")
    return {"pack": pack, "location": loc, "code": LOCATION_CODES[loc] if ssx3 else "", "title": title,
            "type": courses.PACK_KINDS.get(row["engine"] or "", "") if not ssx3 and pack is not None and pack >= 0
            else typ if typ in courses.TYPES and typ != "pack" else "", "peak": c.peak if c is not None else None,
            "game": game_of(pack), "engine": "" if pack is None or pack < 0 else (row["engine"] or "")}
