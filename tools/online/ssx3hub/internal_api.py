"""The website's internal API, /i/v1 on a Unix socket (--internal-sock), its secret and its writes switch. The contract
is web/contracts/; docs/online/HUB.md section 40.
"""
import base64
import hmac
import json
import os
import re
import socketserver
import stat
import sys
import threading
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request

from . import (
    accounts, achievement_list, achievement_store, admin, api, career, career_boards, core, courses, discord_signin, http_server,
    levels, profiles, races, ranked_queue, records, replays, signin, social)


# ---- how it is reached, and what it promises (docs/online/WEB.md 3.5 H2-H6; HUB.md section 40) ----
# JSON over HTTP on a Unix socket (--internal-sock; on the alpha VPS /srv/ssx3/web/sock/internal.sock: group ssx3web,
# 0660), for the website's server only (Caddy never routes it). Every request carries the bearer secret the hub read
# at its start (SSX3_INTERNAL_SECRET: a NAME=value line on its standard input, beside Discord's values; never an
# environment or a file the ssx3 uid reads); with no secret, or a short one, the socket stays off. Writes run only
# with --internal-writes (D-WEB9: off on the alpha until P12's launcher) and carry X-Actor (a hub account id) and
# X-Reason (percent-encoded), logged with the action. The replies come from the hub's own functions: the records'
# (boards_json, board_json, bests_json, and the race reads below, all through rider_shown), the admin verbs'
# (account_kick, account_ban, ..., invite_make, maintenance_set, Records.moderate) and the name check (name_verdict):
# one implementation of each rule. The server is its own (InternalServer: a thread a connection, 16 at once), apart
# from the public API's connection cap and rate limits; a request is read before the hub's LOCK is taken and answered
# after it is released. The hub checks the caller (the secret) only: owner, moderator and admin are the website's.

INTERNAL = {"secret": b"", "writes": False, "started": 0.0, "path": ""}
INTERNAL_KEY = "SSX3_INTERNAL_SECRET"
INTERNAL_BODY_MAX = 64 * 1024
INTERNAL_CONNS = 16
CRASH_ID_RE = re.compile(r"[0-9]{8}-[0-9]{6}_acc([0-9]{1,12})_[0-9]{1,4}")
RUN_KEY_RE = re.compile(r"[A-Za-z0-9_.-]{1,96}")
MOD_TARGET_RE = re.compile(r"run (\d+)$|account (\d+), (?:board (\S+)|every board)$|replay ([A-Z0-9]{8})$")


def cursor_make(*vals):
    """A keyset list's `next`: opaque to the caller (the last item's sort key, base64url)."""
    return base64.urlsafe_b64encode(json.dumps(list(vals), separators=(",", ":")).encode()).decode().rstrip("=")


def cursor_read(text, kinds):
    """`after=`: a `next` cursor_make gave, its values of the types KINDS. @return the values, or raises 400"""
    try:
        if len(text) > 200:
            raise ValueError
        v = json.loads(base64.urlsafe_b64decode(text + "=" * (-len(text) % 4)))
        if not isinstance(v, list) or len(v) != len(kinds) or any(
                isinstance(x, bool) or not isinstance(x, k) or (isinstance(x, str) and len(x) > 120)
                or (isinstance(x, (int, float)) and not -2 ** 53 <= x <= 2 ** 53) for x, k in zip(v, kinds)):
            raise ValueError            # (a number past 2**53, inf or NaN: SQLite's limits)
        return v
    except (ValueError, TypeError, RecursionError):     # (binascii.Error, UnicodeDecodeError: ValueErrors)
        raise core.Fail(400, "bad_request", "after: the `next` a page of this list gave.")


class Query:
    """A request's query string: the first value of each key, and the checks of its numbers and ids (400)."""

    def __init__(self, text):
        self.q = urllib.parse.parse_qs(text, keep_blank_values=True)

    def get(self, k):
        return self.q.get(k, [""])[0]

    def number(self, k, default, lo, hi):
        v = self.get(k)
        if v == "":
            return default
        if not re.fullmatch(r"-?[0-9]{1,15}", v) or not lo <= int(v) <= hi:
            raise core.Fail(400, "bad_request", f"{k}: a whole number from {lo} to {hi}.")
        return int(v)

    def account(self, k):
        v = self.get(k)
        return ident(v, k) if v != "" else None


def ident(text, what):
    """An account id in a path or a query: digits. @return int, or raises 400"""
    if not re.fullmatch(r"[0-9]{1,12}", text):
        raise core.Fail(400, "bad_request", f"{what}: an account id (digits).")
    return int(text)


def body_fields(body, fields, required=()):
    """A write's body: only the FIELDS ({name: type}; any other is 400), each of its type, the REQUIRED ones there."""
    for k, v in body.items():
        if k not in fields:
            raise core.Fail(400, "bad_request", f"Unknown field {k[:40]!r}.")
        if isinstance(v, bool) != (fields[k] is bool) or not isinstance(v, fields[k]):
            raise core.Fail(400, "bad_request", f"Bad field {k}.")
    for k in required:
        if k not in body:
            raise core.Fail(400, "bad_request", f"Field {k} is required.")


def internal_authorized(header):
    """The bearer secret (hmac.compare_digest): a missing and a wrong one are the same 401."""
    given = header[7:].encode("latin-1", "replace") if header.startswith("Bearer ") else b""
    return bool(INTERNAL["secret"]) and hmac.compare_digest(given, INTERNAL["secret"])


def internal_writer(headers):
    """A write's caller (HUB.md 40.2): writes on (--internal-writes), X-Actor (a hub account id), X-Reason
    (percent-encoded UTF-8, 1-200 characters, no control characters), X-Request-Id (optional). @return {actor,
    reason, rid}, or raises 403 writes_off / 400"""
    if not INTERNAL["writes"]:
        raise core.Fail(403, "writes_off", "Writes are off on this hub.")
    actor, reason, rid = headers.get("X-Actor"), headers.get("X-Reason"), headers.get("X-Request-Id")
    if not actor or not reason:
        raise core.Fail(400, "actor_required", "A write needs X-Actor and X-Reason.")
    if not re.fullmatch(r"[0-9]{1,12}", actor):
        raise core.Fail(400, "bad_request", "X-Actor: a hub account id (digits).")
    try:
        text = urllib.parse.unquote(reason, errors="strict") if reason.isascii() else ""
    except UnicodeDecodeError:
        text = ""
    if not 1 <= len(text) <= 200 or not text.strip() or any(unicodedata.category(c) == "Cc" for c in text):
        raise core.Fail(400, "bad_request", "X-Reason: percent-encoded UTF-8, 1-200 characters, no control characters.")
    if rid is not None and not re.fullmatch(r"[A-Za-z0-9-]{1,64}", rid):
        raise core.Fail(400, "bad_request", "X-Request-Id: 1-64 of A-Z, a-z, 0-9 and -.")
    return {"actor": actor, "reason": text, "rid": rid or ""}


def internal_did(method, path, who, what):
    """A write's log line: what it did, by whom (X-Actor), why (X-Reason) and the request id."""
    core.log(f"internal: {method} {path[:80]}: {what}; actor {who['actor']}"
             + (f", request {who['rid']}" if who["rid"] else "") + f", reason {who['reason']!r}")


# ---- the replies' shapes (HUB.md section 40.4) ----

def account_json(acc, detail=False, discord=False):
    """An account as the internal API gives it. DETAIL: its devices' sign-ins (families: never a hash). DISCORD: its
    Discord id and name (the admin's list and the data export only)."""
    now = time.time()
    until = acc.name_changed + core.ARGS.name_cooldown if acc.name_set and acc.name_changed else 0
    out = {"id": acc.id, "name": acc.name if acc.name_set else "", "name_set": acc.name_set,
           "provider": acc.provider, "created_at": records.iso(acc.created), "invite": acc.invite,
           "banned": bool(acc.banned),
           "ban_reason": acc.banned, "lobby": acc.lobby.code if acc.lobby else None,
           "racing": acc.race is not None and acc.race.state == "racing", "signed_in": acc.events is not None,
           "build": acc.build, "build_label": core.build_label(acc.build) if acc.build else "",
           "name_changed_at": records.iso(acc.name_changed), "name_cooldown_until": records.iso(until) if until > now
           else None}
    if discord:
        out.update(discord_id=acc.discord_id, discord_name=acc.discord_name)
    if detail:
        # round RD: the Riders list in rank order, with the characters' names (the website's profile; WEB.md 3.x)
        out["riders"] = [{"character": ch, "name": courses.NAMES[ch]} for ch in acc.riders
                         if 0 <= ch < len(courses.NAMES)]
        out["families"] = [{"id": f.id, "device": f.device, "created_at": records.iso(f.created),
                            "last_used_at": records.iso(f.used),
                            "expires_at": records.iso(f.expires)}
                           for f in sorted(core.S.families.values(), key=lambda f: (f.created, f.id))
                           if f.acc is acc and not f.revoked and f.expires > now]
    return out


def race_rider_json(r, heats=None, runs=None, look=True):
    """A recorded race's rider, AI and DNF too: `name` and `deleted` through rider_shown (as the boards), and
    `name_at_time`, the name it raced under ("Deleted rider" for a deleted account). HEATS / RUNS (one race's read):
    its heats, and its runs on the board (removed ones left out).
    LOOK: with what the rider shows now (not in an export)."""
    ch = r["character"] if r["character"] is not None else -1
    if r["account_id"] is None:
        name = then = r["name_at_time"] or "AI rider"
        deleted = False
    else:
        name, deleted = records.rider_shown(r["account_id"], r["name_at_time"])
        then = records.DELETED_RIDER if deleted else (r["name_at_time"] or name)
    out = {"slot": r["slot"], "ai": r["account_id"] is None, "name": name, "name_at_time": then, "deleted": deleted,
           "character": ch, "character_name": courses.NAMES[ch] if 0 <= ch < len(courses.NAMES) else "",
           "place": r["place"] or 0,
           "finished": bool(r["finished"]), "dnf": bool(r["dnf"]), "auto": bool(r["auto"]), "time_ms": r["time_ms"],
           "score": r["score"], "match_total": r["match_total"]}
    if look:
        out["look"] = {} if deleted else achievement_store.look_of(r["account_id"])
    if heats is not None:
        out["heats"] = [{"heat": h["heat"], "place": h["place"] or 0, "value": h["value"], "dnf": bool(h["dnf"]),
                         "auto": h["auto"] == 1} for h in heats if h["slot"] == r["slot"]]
    if runs is not None:
        out["runs"] = [{"run_id": x["id"], "heat": x["heat"], "value": x["value"]} for x in runs
                       if x["slot"] == r["slot"] and x["removed_at"] is None]
    return out


def race_json(row, riders, detail=None):
    """A recorded race (the races table's row) and its RIDERS. DETAIL ((heats, runs): one race's read) adds the rules,
    why it has no board, and each rider's heats and runs."""
    ev, b = row["event"] or "", row["build"] or ""
    out = {"run_key": row["run_key"], "started_at": records.iso(row["started_at"]),
           "ended_at": records.iso(row["ended_at"]),
           "outcome": row["outcome"], "track": records.track_json(row), "event": ev,
           "event_name": courses.EVENT_NAMES.get(ev, ev),
           "format": row["format"] or "", "from_lobby": bool(row["from_lobby"]), "humans": row["humans"],
           "ai": row["ai"], "heats": row["heats"], "build": b, "build_label": core.build_label(b) if b else "",
           "epoch": row["epoch"], "board": row["board"] or None,
           "replay": row["replay"] if "replay" in row.keys() else None}     # round RP2: its replay's code
    if career.CTM is not None and "kind" in row.keys():  # round K8 (--ctm only): a career event's tag, or null
        out["career"] = career_boards.ctm_tag(row["kind"], row["humans"])
    if detail is None:
        out["riders"] = [race_rider_json(x) for x in riders]
        return out
    try:
        rules = json.loads(row["rules_json"] or "{}")
    except ValueError:
        rules = {}
    out.update(rules=rules, board_why=row["board_why"] or "",
               riders=[race_rider_json(x, detail[0], detail[1]) for x in riders])
    return out


def run_admin_json(r):
    """One run as the moderation reads it: the admin's row (account id, name_at_time, `removed`), its board, and
    whether it is the account's best there now (and that best's rank)."""
    out = records.row_json(r, admin=True)
    b = records.BOARDS.get(r["board"], {})
    best = r["removed_at"] is None and records.RECORDS.best_id(r["board"], r["epoch"], r["account_id"]) == r["id"]
    out.update(board=r["board"], board_name=b.get("name", r["board"]), kind=b.get("kind", ""), best=best,
               rank=records.RECORDS.rank_of(r["board"], r["epoch"], r["sv"]) if best else None,
               game=b.get("game", "ssx3"))      # (round TO: the board's game)
    return out


def mod_json(m):
    """A moderation log entry, its target also as fields (run_id; account_id and board, "all" for every board)."""
    t = MOD_TARGET_RE.match(m["target"])
    return {"id": m["id"], "at": records.iso(m["at"]), "actor": m["actor"], "action": m["action"],
            "target": m["target"],
            "reason": m["reason"], "runs": m["runs"],
            "run_id": int(t.group(1)) if t and t.group(1) else None,
            "account_id": int(t.group(2)) if t and t.group(2) else None,
            "board": (t.group(3) or "all") if t and t.group(2) else None,
            "replay": t.group(4) if t and t.group(4) else None}         # round RP2: a replay's removal


def crash_json(name, text=False):
    """A crash report of --crash-dir (its file's stem NAME): who, when, its kind and build; TEXT: the whole text."""
    path = os.path.join(core.ARGS.crash_dir, name + ".txt")
    st = os.stat(path)
    with open(path, "rb") as f:
        data = f.read(api.CRASH_MAX + 4096 if text else 600)
    head = data.decode("utf-8", "replace").split("\n", 1)[0]
    m = re.search(r"kind ([a-z0-9_-]*), build (\S*), data", head)
    aid = int(CRASH_ID_RE.fullmatch(name).group(1))
    who, deleted = records.rider_shown(aid, "")
    out = {"id": name, "account_id": aid, "name": who, "deleted": deleted, "received_at": records.iso(st.st_mtime),
           "size": st.st_size, "kind": m.group(1) if m else "", "build": m.group(2).rstrip(",") if m else ""}
    if text:
        out["text"] = data.decode("utf-8", "replace")
    return out


def crash_names(account_id=None):
    """--crash-dir's reports (their stems), newest first."""
    names = [f[:-4] for f in os.listdir(core.ARGS.crash_dir) if f.endswith(".txt") and CRASH_ID_RE.fullmatch(f[:-4])]
    if account_id is not None:
        names = [n for n in names if int(CRASH_ID_RE.fullmatch(n).group(1)) == account_id]
    return sorted(names, reverse=True)


def live_race_json(r):
    t = r.track
    loc, pack = int(t.get("location", 0)), int(t.get("pack", -1))
    return {"id": r.id, "run_key": r.run_key, "port": r.port, "state": r.state, "started_at": records.iso(r.started),
            "event": r.event, "event_name": courses.EVENT_NAMES.get(r.event, r.event),
            "format": r.rules.get("format", ""),
            "track": {"pack": pack, "location": loc, "title": str(t.get("title", "")),
                      "code": records.LOCATION_CODES[loc] if pack == -1 and 0 <= loc < len(records.LOCATION_CODES)
                      else "",
                      "game": records.game_of(pack), "engine": str(t.get("engine", "")) if pack >= 0
                      else ""},  # (round TO)
            "riders": [{"slot": i, "id": a.id, "name": a.name} for i, a in enumerate(r.humans)], "ai": r.ai,
            "lobby": r.lobby.code if r.lobby else None, "board": r.board, "ended_by_host": r.ended}


def export_json(acc):
    """GET /i/v1/accounts/{id}/export: everything the hub holds about ACC (its data export): the account (Discord's
    id and name, the Riders list and looks, its sign-ins; never a token or a hash), the invite it used, its runs
    (removed ones too), its races, its crash reports."""
    runs, rides = records.RECORDS.account_data(acc.id) if records.RECORDS is not None else ([], [])
    inv = next(({"note": i["note"], "used_at": records.iso(i["used_at"])} for i in core.S.invites.values()
                if i["used_by"] == acc.id), None)
    out = {"generated_at": records.iso(time.time()),
           "account": dict(account_json(acc, detail=True, discord=True), riders=acc.riders, looks=acc.looks),
           "invite": inv,
           "runs": [{"run_id": r["id"], "board": r["board"],
                     "board_name": records.BOARDS.get(r["board"], {}).get("name", ""),
                     "epoch": r["epoch"], "value": r["value"],
                     "kind": records.BOARDS.get(r["board"], {}).get("kind", ""),
                     "character": r["character"], "name_at_time": r["name_at_time"], "at": records.iso(r["at"]),
                     "run_key": r["run_key"], "heat": r["heat"], "build": r["build"] or "",
                     "removed": None if r["removed_at"] is None else {"at": records.iso(r["removed_at"]),
                                                                       "reason": r["removed_reason"]}}
                    for r in runs],
           "races": [dict(race_rider_json(x, look=False), run_key=x["run_key"],
                          started_at=records.iso(race["started_at"]) if race else None,
                          outcome=race["outcome"] if race else "", event=race["event"] if race else "",
                          track=records.track_json(race) if race else None) for x, race in rides],
           "crash_reports": [crash_json(n, text=True) for n in crash_names(acc.id)] if core.ARGS.crash_dir else []}
    # round R1 (RANKED.md 7.4): its level, every XP event, its unlocks and its profile prefs
    xp, events, unlocks = 0, [], []
    if records.RECORDS is not None:
        with records.RECORDS.mu:
            xp = levels.xp_total(records.RECORDS.db, acc.id)
            events = [{"at": records.iso(e["at"]), "run_key": e["run_key"], "heat": e["heat"], "reason": e["reason"],
                       "xp": e["xp"], "rules": e["rules"], "source": e["source"], "voided": bool(e["voided"])}
                      for e in records.RECORDS.db.execute(
                              "SELECT * FROM xp_events WHERE account_id = ? ORDER BY at, id",
                              (acc.id,))]
            unlocks = [{"kind": u["kind"] if u["kind"] != achievement_store.BANNER_DB else "banner", "id": u["id"],
                        "at": records.iso(u["at"])}
                       for u in records.RECORDS.db.execute(
                               "SELECT * FROM unlocks WHERE account_id = ? ORDER BY at, kind, id",
                               (acc.id,))]
    ratings, revents = [], []                   # round R2 (RANKED.md 7.4): its ranks and rating events
    if records.RECORDS is not None:
        with records.RECORDS.mu:
            ratings = [{k: (records.iso(r[k]) if k.endswith("_at") else r[k]) for k in r.keys() if k != "account_id"}
                       for r in records.RECORDS.db.execute(
                               "SELECT * FROM ratings WHERE account_id = ? ORDER BY season, "
                               "ladder", (acc.id,))]
            revents = [{k: (records.iso(r[k]) if k == "at" else r[k]) for k in r.keys()
                        if k not in ("id", "account_id")}
                       for r in records.RECORDS.db.execute(
                               "SELECT * FROM rating_events WHERE account_id = ? ORDER BY at, id",
                               (acc.id,))]
    saves = []                                  # round RP2: its saved replays
    if replays.replays_on():
        with records.RECORDS.mu:
            saves = [{"code": x["code"], "run_key": x["run_key"], "saved_at": records.iso(x["saved_at"])}
                     for x in records.RECORDS.db.execute(
                             "SELECT s.code, r.run_key, s.saved_at FROM replay_saves s JOIN replays "
                             "r ON r.code = s.code WHERE s.account_id = ? ORDER BY s.saved_at, "
                             "s.code", (acc.id,))]
    out["achievements"] = achievement_store.export(acc)     # round ACHUB: its steps and counters
    out.update(level={"level": levels.level_of(xp)[0], "xp": xp}, xp_events=events, unlocks=unlocks,
               prefs=profiles.prefs_of(acc),
               ratings=ratings, rating_events=revents, replay_saves=saves)
    with core.LOCK:
        out["social"] = social.social_export(acc)  # round S1 (SOCIAL.md 7.6): friends, requests, blocks, declines,
                                                   # prefs
    out["career"] = career.ctm_export(acc)      # round K17: its online career
    return {"export": out}


def internal_status():
    """GET /i/v1/status: /v1/status's payload, the builds and data accepted, maintenance, the race cap, uptime."""
    builds = [] if core.ARGS.builds in ("", "*") else core.ARGS.builds.split(",")
    return {"achievements": achievement_list.LIST["set"], "status": api.status_json(), "internal_writes": INTERNAL["writes"], "alpha": bool(core.ARGS.alpha),
            "builds": [{"id": b, "label": core.build_label(b)} for b in builds], "builds_any": not builds,
            "data": [] if core.ARGS.data in ("", "*") else core.ARGS.data.split(","),
            "maintenance": {"on": bool(core.S.maintenance), "message": core.S.maintenance},
            "max_races": core.S.max_races,
            "races_live": len(races.live_races()), "accounts": len(core.S.accounts),
            # round S1 (SOCIAL.md 3.3, Q-S13): the site's "riders online" (its /status and home page) leaves Appear
            # offline riders out, as /v1/status's online.riders does (each account's own signed_in stays true)
            "signed_in": sum(a.events is not None and not social.appear_offline(a) for a in core.S.accounts.values()),
            "lobbies": len(core.S.lobbies),
            "searching": len(core.S.queue), "invites_unused": sum(not i["used_by"] for i in core.S.invites.values()),
            "records": {"on": records.RECORDS is not None, "epoch": records.RECORDS.epoch
                        if records.RECORDS is not None else None},
            "crash_reports": bool(core.ARGS.crash_dir), "started_at": records.iso(INTERNAL["started"]),
            "uptime_s": int(time.time() - INTERNAL["started"]) if INTERNAL["started"] else 0}


# ---- the routes (HUB.md section 40.5) ----

def acc_of(text):
    """The account of a path's id (under LOCK). @return Account, or raises 400 / 404"""
    acc = core.S.accounts.get(ident(text, "account"))
    if acc is None:
        raise core.Fail(404, "not_found", "No such account.")
    return acc


def records_on():
    if records.RECORDS is None:
        raise core.Fail(503, "records_off", "The records are off on this service.")


def internal_reads(r, q, tagged):
    """The GET calls; R: the path after /i/v1. @return (status, object, headers), or None (no such call)"""
    ok = (lambda obj: (200, obj, {"Cache-Control": "no-store"}))
    if r == ["status"]:
        with core.LOCK:
            return ok(internal_status())
    if r == ["accounts"]:
        limit, text = q.number("limit", 50, 1, 100), q.get("query").strip().lower()[:64]
        after = cursor_read(q.get("after"), (int,))[0] if q.get("after") else 0
        with core.LOCK:
            accs = sorted((a for a in core.S.accounts.values() if a.id > after and (
                not text or text in a.name.lower() or text in a.discord_name.lower()
                or text in (str(a.id), a.discord_id))), key=lambda a: a.id)
            return ok({"items": [account_json(a, discord=True) for a in accs[:limit]],
                       "next": cursor_make(accs[limit - 1].id) if len(accs) > limit else None})
    if len(r) == 3 and r[:2] == ["accounts", "by-discord"]:
        if not re.fullmatch(r"[0-9]{1,25}", r[2]):
            raise core.Fail(400, "bad_request", "A Discord id is digits.")
        with core.LOCK:
            acc = core.S.identities.get(signin.digest("discord:" + r[2])) or next(
                (a for a in core.S.accounts.values() if a.discord_id == r[2]), None)
            if acc is not None and acc.id in core.S.accounts:
                return ok({"status": "banned" if acc.banned or r[2] in core.S.bans else "ok", "id": acc.id})
            return ok({"status": "banned" if r[2] in core.S.bans else "none"})
    if len(r) == 3 and r[:2] == ["accounts", "by-name"]:
        with core.LOCK:
            acc = accounts.name_owner(r[2][:64])  # (the name-taken check's: case-insensitive)
            if acc is None:
                return ok({"status": "none"})
            return ok({"status": "banned" if acc.banned else "ok", "id": acc.id, "name": acc.name})
    if len(r) == 2 and r[0] == "accounts":
        with core.LOCK:
            return ok({"account": account_json(acc_of(r[1]), detail=True)})
    if len(r) == 3 and r[0] == "accounts" and r[2] == "profile":
        records_on()                            # round R1 (RANKED.md 6.2): the profile as VIEWER sees it; the rider's
        with core.LOCK:                         # own (viewer = its id) with the private part, as /v1/me/profile
            acc = acc_of(r[1])
        viewer = q.account("viewer")
        return tagged(profiles.profile_json(acc, viewer, private=viewer == acc.id, season=q.get("season")[:32] or None))
    if len(r) == 2 and r[0] == "ranked":
        records_on()                            # round R2 (RANKED.md 6.2): the ladder as the website shows it
        page, limit = q.number("page", 1, 1, 100000), q.number("limit", 50, 1, 100)
        viewer = q.account("viewer")
        return tagged(ranked_queue.ranked_ladder_json(r[1], q.get("season")[:32] or None, viewer, page, limit,
                                                      viewer if q.get("around") == "me" else None))
    if len(r) == 3 and r[0] == "accounts" and r[2] == "records":
        records_on()
        aid = ident(r[1], "account")
        return tagged(records.bests_json(aid, records.records_epoch(q.get("epoch"))))
    if len(r) == 3 and r[0] == "accounts" and r[2] == "export":
        with core.LOCK:
            return ok(export_json(acc_of(r[1])))
    if len(r) == 2 and r[0] == "names":
        aid = q.account("account")
        with core.LOCK:
            acc = core.S.accounts.get(aid) if aid is not None else None
            if aid is not None and acc is None:
                raise core.Fail(404, "not_found", "No such account.")
            fail = accounts.name_verdict(r[1][:64], acc, renaming=acc is not None)
            word, extra = accounts.name_answer(fail)
            return ok(dict(extra, name=r[1][:64], status=word, message=fail.message if fail else ""))
    if r == ["invites"]:
        with core.LOCK:
            items = []
            for i in sorted(core.S.invites.values(), key=lambda x: (x["created"], x["note"])):
                user = None
                if i["used_by"]:
                    a = core.S.accounts.get(i["used_by"])
                    user = {"id": i["used_by"], "name": a.name if a else records.DELETED_RIDER, "deleted": a is None}
                items.append({"note": i["note"], "created_at": records.iso(i["created"]), "used": bool(i["used_by"]),
                              "used_at": records.iso(i["used_at"]), "used_by": user})
            return ok({"items": items})
    if r == ["races", "live"]:
        with core.LOCK:
            return ok({"items": [live_race_json(x) for x in sorted(races.live_races(), key=lambda x: x.id)]})
    if r == ["races"]:
        records_on()
        limit, account = q.number("limit", 50, 1, 100), q.account("account")
        track, event, outcome = q.get("track").upper(), q.get("event"), q.get("outcome") or "results"
        board = q.get("board")                  # round TO: the races on a board (a Track Packs track has no code)
        if track and track not in records.LOCATION_CODES:
            raise core.Fail(400, "bad_request", "track: a location code (ARA1 .. EBC3).")
        if board and board not in records.BOARDS:
            raise core.Fail(404, "not_found", "No such board.")
        if event and event not in courses.EVENT_NAMES:
            raise core.Fail(400, "bad_request", "event: " + ", ".join(courses.EVENT_NAMES) + ".")
        if outcome not in ("results", "all"):
            raise core.Fail(400, "bad_request", "outcome: results or all.")
        after = cursor_read(q.get("after"), ((int, float), str)) if q.get("after") else None
        rows = records.RECORDS.race_page(account, records.LOCATION_CODES.index(track) if track else None, event or None,
                                         ("finished", "ended") if outcome == "results" else None, after, limit, board
                                         or None)
        riders = records.RECORDS.race_riders([x["run_key"] for x in rows[:limit]])
        last = rows[limit - 1] if len(rows) > limit else None
        return ok({"items": [race_json(x, riders[x["run_key"]]) for x in rows[:limit]],
                   "next": cursor_make(last["started_at"], last["run_key"]) if last is not None else None})
    if len(r) == 2 and r[0] == "races":
        records_on()
        row = records.RECORDS.race_one(r[1]) if RUN_KEY_RE.fullmatch(r[1]) else None
        if row is None:
            raise core.Fail(404, "not_found", "No such event.")
        race = race_json(row, records.RECORDS.race_riders([r[1]])[r[1]], records.RECORDS.race_detail(r[1]))
        race["replay_info"] = replays.replay_admin_of_run(r[1])  # round RP2: its replay in any state (a moderator's
                                                                 # view)
        return tagged({"race": race})
    if r[:1] == ["progress"] and career.CTM is not None:
        records_on()                            # round K8 (--ctm): the progress boards, as /v1/progress
        return tagged(career_boards.ctm_progress_read(r[1:], q.get, q.account("viewer"), q.account("around")))
    if r == ["records"] or (len(r) == 2 and r[0] == "records"):
        records_on()                            # (the API v1's reads: the same functions, LEADERBOARDS.md 9)
        epoch = records.records_epoch(q.get("epoch"))
        if r == ["records"]:
            return tagged(records.boards_json(epoch, records.records_top(q.get("top"))))  # (round WLB: top=)
        if r[1] not in records.BOARDS:
            raise core.Fail(404, "not_found", "No such board.")
        offset, limit = records.records_paging(q.get)
        return tagged(records.board_json(r[1], epoch, offset, limit, q.account("viewer"), q.account("around")))
    if r == ["runs"]:
        records_on()
        limit, account, board, epoch = q.number("limit", 50, 1, 100), q.account("account"), q.get("board"), \
            q.get("epoch")
        if board and board not in records.BOARDS:
            raise core.Fail(404, "not_found", "No such board.")
        if epoch and not records.RECORDS.epoch_ok(epoch):
            raise core.Fail(404, "not_found", "No such epoch.")
        removed = {"": None, "true": True, "false": False}.get(q.get("removed"), "?")
        if removed == "?":
            raise core.Fail(400, "bad_request", "removed: true or false.")
        before = cursor_read(q.get("after"), (int,))[0] if q.get("after") else None
        rows = records.RECORDS.run_page(account, board or None, epoch or None, removed, before, limit)
        return ok({"items": [run_admin_json(x) for x in rows[:limit]],
                   "next": cursor_make(rows[limit - 1]["id"]) if len(rows) > limit else None})
    if r == ["runs", "log"]:
        records_on()
        limit = q.number("limit", 50, 1, 100)
        rows = records.RECORDS.mod_page(cursor_read(q.get("after"), (int,))[0] if q.get("after") else None, limit)
        return ok({"items": [mod_json(x) for x in rows[:limit]],
                   "next": cursor_make(rows[limit - 1]["id"]) if len(rows) > limit else None})
    if len(r) == 2 and r[0] == "runs":
        records_on()
        row = records.RECORDS.run_one(int(r[1])) if re.fullmatch(r"[0-9]{1,15}", r[1]) else None
        if row is None:
            raise core.Fail(404, "not_found", "No such run.")
        return ok({"run": run_admin_json(row)})
    if len(r) == 2 and r[0] == "replays":
        records_on()                            # round RP2: a replay as a moderator reads it (removed ones too)
        got = replays.replay_lookup(replays.replay_code(r[1]), admin=True) if replays.replays_on() else None
        if got is None:
            raise core.Fail(404, "not_found", replays.REPLAY_GONE)
        return ok({"replay": replays.replay_admin_json(got)})
    if r == ["crashes"] or (len(r) == 2 and r[0] == "crashes"):
        if not core.ARGS.crash_dir:
            raise core.Fail(404, "not_found", "Crash reports are off on this service.")
        if len(r) == 2:
            if not CRASH_ID_RE.fullmatch(r[1]) or not os.path.isfile(os.path.join(core.ARGS.crash_dir, r[1] + ".txt")):
                raise core.Fail(404, "not_found", "No such crash report.")
            return ok({"crash": crash_json(r[1], text=True)})
        limit = q.number("limit", 50, 1, 100)
        after = cursor_read(q.get("after"), (str,))[0] if q.get("after") else None
        names = [n for n in crash_names() if after is None or n < after]
        return ok({"items": [crash_json(n) for n in names[:limit]],
                   "next": cursor_make(names[limit - 1]) if len(names) > limit else None})
    return None


def internal_writes(method, r, body, who, path):
    """The writes (with --internal-writes; WHO: internal_writer's caller); R: the path after /i/v1. Idempotent where
    it fits: each answers the object's new state and "changed". @return (status, object, headers), or None"""
    ok = (lambda obj: (200, obj, {"Cache-Control": "no-store"}))
    if r == ["accounts", "redeem"] and method == "POST":
        # round WR (WEB.md 6.14): a new tester's account from the website: Discord id, invite, rider name (redeem;
        # X-Actor 0: no account yet). The invite's code is in no log line
        body_fields(body, {"discord_id": str, "discord_username": str, "invite": str, "name": str, "addr": str},
                    ("discord_id", "invite", "name"))
        did = body["discord_id"]
        if not re.fullmatch(r"[0-9]{1,20}", did):
            raise core.Fail(400, "bad_request", "discord_id: 1-20 digits.")
        dname = "".join(ch for ch in body.get("discord_username", "") if ch.isprintable())[:40]
        with core.LOCK:
            acc, created = discord_signin.redeem(did, dname, body["invite"][:64], body["name"][:64],
                                                 body.get("addr", "")[:64])
            internal_did(method, path, who, f"account {acc.id} made, invite {acc.invite!r}" if created
                         else f"account {acc.id} already bound: no change")
            return ok({"account": account_json(acc, detail=True), "changed": created})
    if len(r) == 3 and r[0] == "accounts" and r[2] == "profile-prefs" and method == "PUT":
        with core.LOCK:                         # round R1 (RANKED.md 6.2, 6.5): the website's /account choice
            acc = acc_of(r[1])
            prefs, changed = profiles.prefs_set(acc, body)
            internal_did(method, path, who, f"account {acc.id} profile prefs: {', '.join(sorted(body)) or 'none'}"
                         if changed else "no change")
            return ok({"prefs": prefs, "changed": changed})
    if len(r) == 3 and r[0] == "races" and r[2] == "void" and method == "POST":
        records_on()                            # round R2 (RANKED.md 7.5): void a match (or one rider's XP), or undo
        body_fields(body, {"account": int, "undo": bool})
        with core.LOCK:
            v, changed, season = ranked_queue.ranked_void(r[1][:96], int(body.get("account") or 0),
                                                          f"web:{who['actor']}",
                                                          who["reason"], undo=bool(body.get("undo")))
            internal_did(method, path, who, f"race {r[1][:96]} {'unvoid' if body.get('undo') else 'void'}"
                         + (f" (account {body['account']}'s XP)" if body.get("account") else "")
                         if changed else "no change")
        return ok({"void": v, "changed": changed, "replayed": season})
    if len(r) == 3 and r[0] == "accounts" and r[2] == "name" and method == "PUT":
        body_fields(body, {"name": str, "force": bool}, ("name",))
        name, force = body["name"], body.get("force", False)
        with core.LOCK:
            acc = acc_of(r[1])
            if acc.name_set and acc.name == name:
                return ok({"account": account_json(acc, detail=True), "changed": False})
            fail = accounts.name_verdict(name, acc, renaming=True, force=force)
            if fail is not None:
                word, extra = accounts.name_answer(fail)
                raise core.Fail(400 if word == "invalid" else 409, word, fail.message, extra)
            old = acc.name
            accounts.name_take(acc, name, cooldown=not force)
            internal_did(method, path, who,
                         f"account {acc.id} renamed {old!r} -> {name!r}" + (" (forced)" if force else ""))
            return ok({"account": account_json(acc, detail=True), "changed": True})
    if len(r) == 3 and r[0] == "accounts" and r[2] in ("kick", "ban", "unban", "revoke", "delete") and method == "POST":
        body_fields(body, {})
        verb = r[2]
        with core.LOCK:
            if verb in ("ban", "unban") and r[1].startswith("discord:"):
                did = r[1][8:]
                if not re.fullmatch(r"[0-9]{1,25}", did):
                    raise core.Fail(400, "bad_request", "discord:ID: digits.")
                acc = core.S.identities.get(signin.digest("discord:" + did))
                if acc is None or acc.id not in core.S.accounts:  # a Discord id with no account (yet)
                    changed = accounts.discord_ban(did, who["reason"], on=verb == "ban")
                    internal_did(method, path, who, f"Discord id {did} {verb}ned" if changed else "no change")
                    return ok({"discord_id": did, "status": "banned" if did in core.S.bans else "none",
                               "changed": changed})
            else:
                acc = acc_of(r[1])
            if verb == "delete":
                accounts.account_delete(acc)
                internal_did(method, path, who, f"account {acc.id} deleted")
                return ok({"id": acc.id, "account": None, "changed": True})
            changed = {"kick": accounts.account_kick, "revoke": accounts.account_revoke,
                       "unban": accounts.account_unban,
                       "ban": lambda a: accounts.account_ban(a, who["reason"])}[verb](acc)
            internal_did(method, path, who, f"account {acc.id}: {verb}" + ("" if changed else " (no change)"))
            return ok({"account": account_json(acc, detail=True), "changed": changed})
    if len(r) == 4 and r[0] == "accounts" and r[2] == "families" and method == "DELETE":
        body_fields(body, {})
        with core.LOCK:
            acc = acc_of(r[1])
            fam = core.S.families.get(r[3])
            if fam is None or fam.acc is not acc:
                raise core.Fail(404, "not_found", "No such sign-in on that account.")
            changed = not fam.revoked
            signin.revoke_family(fam, "signed out from the website")
            accounts.save_state()
            internal_did(method, path, who, f"account {acc.id}: a sign-in ended" if changed else "no change")
            return ok({"account": account_json(acc, detail=True), "changed": changed})
    if len(r) == 4 and r[0] == "accounts" and r[2] == "runs" and r[3] in ("remove", "restore") and method == "POST":
        body_fields(body, {"board": str}, ("board",))
        records_on()
        aid = ident(r[1], "account")
        if body["board"] != "all" and body["board"] not in records.BOARDS:
            raise core.Fail(404, "not_found", "No such board.")
        n = records.RECORDS.moderate(r[3], who["actor"], who["reason"], account_id=aid,
                                     board=None if body["board"] == "all" else body["board"])
        internal_did(method, path, who, f"{r[3]}: {n} run(s) of account {aid} on {body['board']}")
        return ok({"account_id": aid, "board": body["board"], "runs": n, "changed": n > 0})
    if len(r) == 3 and r[0] == "runs" and r[2] in ("remove", "restore") and method == "POST":
        body_fields(body, {})
        records_on()
        rid = int(r[1]) if re.fullmatch(r"[0-9]{1,15}", r[1]) else None
        if rid is None or records.RECORDS.run_one(rid) is None:
            raise core.Fail(404, "not_found", "No such run.")
        n = records.RECORDS.moderate(r[2], who["actor"], who["reason"], run_id=rid)
        internal_did(method, path, who, f"run {rid}: {r[2]}" + ("" if n else " (no change)"))
        return ok({"run": run_admin_json(records.RECORDS.run_one(rid)), "changed": n > 0})
    if len(r) == 3 and r[0] == "replays" and r[2] in ("remove", "restore") and method == "POST":
        body_fields(body, {})                   # round RP2 (REPLAYS.md 4.4): a moderator removes or restores a replay
        records_on()
        code = replays.replay_code(r[1]) if replays.replays_on() else ""
        if not code:
            raise core.Fail(404, "not_found", replays.REPLAY_GONE)
        changed, got = replays.replay_moderate(r[2], code, who["actor"], who["reason"])
        internal_did(method, path, who, f"replay {code}: {r[2]}" + ("" if changed else " (no change)"))
        return ok({"replay": replays.replay_admin_json(got), "changed": changed})
    if r == ["invites"] and method == "POST":
        body_fields(body, {"note": str})
        with core.LOCK:
            code, note = discord_signin.invite_make(body.get("note", ""))
            created = max(i["created"] for i in core.S.invites.values() if i["note"] == note)
        internal_did(method, path, who, f"an invite made ({note})")     # (never its code)
        return ok({"invite": {"code": code, "note": note, "created_at": records.iso(created)}, "changed": True})
    if len(r) == 2 and r[0] == "invites" and method == "DELETE":
        body_fields(body, {})
        with core.LOCK:
            n = discord_signin.invite_withdraw(r[1][:60])
        internal_did(method, path, who, f"{n} unused invite(s) withdrawn")
        return ok({"note": r[1][:60], "withdrawn": n, "changed": n > 0})
    if r == ["maintenance"] and method in ("PUT", "DELETE"):
        body_fields(body, {"message": str}, ("message",) if method == "PUT" else ())
        if method == "PUT" and not 1 <= len(body["message"].strip()) <= 200:
            raise core.Fail(400, "bad_request", "message: 1-200 characters.")
        with core.LOCK:
            changed = admin.maintenance_set(body["message"] if method == "PUT" else "")
            internal_did(method, path, who, f"maintenance {'on' if core.S.maintenance else 'off'}"
                         + ("" if changed else " (no change)"))
            return ok({"maintenance": {"on": bool(core.S.maintenance), "message": core.S.maintenance},
                       "changed": changed})
    if len(r) == 3 and r[0] == "races" and r[2] == "end" and method == "POST":
        body_fields(body, {})
        with core.LOCK:
            if r[1] == "all":
                ended = [x.id for x in sorted(core.S.races.values(), key=lambda x: x.id) if x.end_by_host()]
                internal_did(method, path, who, f"races ended: {ended or 'none under way'}")
                return ok({"ended": ended, "changed": bool(ended)})
            race = core.S.races.get(int(r[1])) if re.fullmatch(r"[0-9]{1,9}", r[1]) else None
            if race is None:
                raise core.Fail(404, "not_found", "No such event.")
            changed = race.end_by_host()
            internal_did(method, path, who, f"race {race.id} ended" if changed else "no change")
            return ok({"race": live_race_json(race), "changed": changed})
    return None


def internal_route(method, path, query, body, who, etags):
    """One internal API call (HUB.md section 40). WHO: a write's caller (internal_writer), else None; ETAGS: the
    request's If-None-Match. @return (status, reply object or None, headers), or raises Fail"""
    p = [urllib.parse.unquote(x, errors="replace") for x in path.strip("/").split("/")]

    def tagged(obj):                            # the records' and a race's reads: an ETag, 304 when it matches
        tag = api.json_etag(obj)
        head = {"ETag": tag, "Cache-Control": "no-cache"}
        return (304, None, head) if tag in etags else (200, obj, head)
    if p[:2] == ["i", "v1"]:
        got = internal_reads(p[2:], Query(query), tagged) if method == "GET" else \
            internal_writes(method, p[2:], body, who, path)
        if got is not None:
            return got
    raise core.Fail(404, "not_found", f"No call {method} {path[:80]}.")


class InternalHandler(http_server.Handler):
    """The internal API's requests (round LB2): Handler's replies and its guard (a 500 and one log line for any
    exception), the bearer check, the body's limits, then internal_route. AF_UNIX gives no client address."""
    server_version = "hub_internal/1"
    timeout = 10

    def address_string(self):
        return "internal"

    def addr(self):
        return "internal"

    def log_request(self, code="-", size="-"):
        pass

    def log_error(self, fmt, *a):
        pass

    def reply(self, status, obj, headers=None):
        try:
            super().reply(status, obj, headers)
        except (BrokenPipeError, ConnectionResetError):     # (the caller left before its reply: on AF_UNIX at once)
            self.close_connection = True

    def handle_call2(self, method):
        split = urllib.parse.urlsplit(self.path)
        if not internal_authorized(self.headers.get("Authorization") or ""):
            self.close_connection = True
            return self.reply(401, {"error": "unauthorized", "message": "The internal API needs its bearer secret."})
        if self.headers.get("Transfer-Encoding"):
            self.close_connection = True
            return self.reply(411, {"error": "bad_request", "message": "Send a Content-Length."})
        try:
            n = int(self.headers.get("Content-Length") or 0)
            if n < 0:
                raise ValueError
        except ValueError:
            self.close_connection = True
            return self.reply(400, {"error": "bad_request", "message": "Bad Content-Length."})
        if n > INTERNAL_BODY_MAX:
            self.close_connection = True
            return self.reply(413, {"error": "too_large", "message": "That request is too large."})
        try:
            raw = self.rfile.read(n) if n else b""
        except OSError:
            self.close_connection = True
            return
        if len(raw) < n:
            self.close_connection = True
            return
        try:
            body = json.loads(raw) if raw.strip() else {}
            if not isinstance(body, dict):
                raise ValueError("not an object")
        except (ValueError, RecursionError):
            return self.reply(400, {"error": "bad_request", "message": "The body is not a JSON object."})
        etags = [x.strip() for x in (self.headers.get("If-None-Match") or "").split(",")]
        try:
            who = internal_writer(self.headers) if method != "GET" else None
            status, obj, head = internal_route(method, split.path, split.query, body, who, etags)
        except core.Fail as f:
            return self.reply(f.status, dict(f.extra, error=f.word, message=f.message), {"Cache-Control": "no-store"})
        except ValueError as e:                 # (Records.moderate's own checks)
            return self.reply(400, {"error": "bad_request", "message": str(e)[:200]}, {"Cache-Control": "no-store"})
        return self.reply(status, obj, head)


if hasattr(socketserver, "UnixStreamServer"):
    class InternalServer(socketserver.ThreadingMixIn, socketserver.UnixStreamServer):
        """The internal API's server: a thread a connection, at most INTERNAL_CONNS at once (past them a connection
        is closed at once); the socket 0660 from its bind on (its folder's setgid group: ssx3web on the alpha VPS)."""
        daemon_threads = True
        block_on_close = False                  # (the hub's exit waits for no slow caller)
        request_queue_size = INTERNAL_CONNS

        def __init__(self, path):
            self.conns = threading.BoundedSemaphore(INTERNAL_CONNS)
            super().__init__(path, InternalHandler)

        def server_bind(self):
            old = os.umask(0o117)
            try:
                super().server_bind()
            finally:
                os.umask(old)
            os.chmod(self.server_address, 0o660)

        def verify_request(self, request, client_address):
            """Round P12b: --internal-uid, before a slot or a thread (socketserver closes a refused connection)."""
            return internal_peer_ok(request)

        def process_request(self, request, client_address):
            if not self.conns.acquire(blocking=False):
                self.shutdown_request(request)
                return
            try:
                super().process_request(request, client_address)
            except Exception:
                self.conns.release()
                raise

        def process_request_thread(self, request, client_address):
            try:
                super().process_request_thread(request, client_address)
            finally:
                self.conns.release()

        def handle_error(self, request, client_address):
            """No traceback: a caller that left (a write's EPIPE, http.server's own error pages) is nothing; any
            other exception one log line, as Handler.handle_call's."""
            e = sys.exc_info()[1]
            if not isinstance(e, (BrokenPipeError, ConnectionResetError, TimeoutError)):
                core.log(f"internal API: {type(e).__name__}: {str(e)[:120]}")
else:
    InternalServer = None                       # (Windows' Python: no Unix sockets here; the API is the box's)


def internal_secret(where):
    """The internal API's bearer secret: the SSX3_INTERNAL_SECRET line of WHERE's NAME=value lines (a file, or "-":
    the standard input, read once with --discord-env -'s; one pair of quotes stripped). 32 printable ASCII
    characters at least (`openssl rand -hex 32`: 64). @return (bytes, "") or (b"", why the API stays off)"""
    try:
        v = core.env_lines(where).get(INTERNAL_KEY, "").strip()
    except (OSError, ValueError) as e:
        return b"", f"--internal-secret {where}: {e}"
    if len(v) >= 2 and v[0] == v[-1] and v[0] in "'\"":
        v = v[1:-1]
    if not v:
        return b"", f"no {INTERNAL_KEY} in {'the standard input' if where == '-' else where}"
    if len(v) < 32 or not re.fullmatch(r"[!-~]+", v):
        return b"", f"{INTERNAL_KEY} is shorter than 32 characters or not printable ASCII"
    return v.encode(), ""


def internal_start():
    """--internal-sock PATH (round LB2): the internal API's socket and its thread, when its secret was given. A stale
    socket at PATH (a hub's before) is removed; any other file there leaves the API off. @return the server, or None
    (off; the reason logged)"""
    path = core.ARGS.internal_sock
    secret, why = internal_secret(core.ARGS.internal_secret)
    if not secret:
        core.log(f"internal API: off ({why})")
        return None
    if InternalServer is None:
        core.log("internal API: off (no Unix sockets here)")
        return None
    try:
        if not stat.S_ISSOCK(os.lstat(path).st_mode):
            core.log(f"internal API: off ({path} exists and is not a socket)")
            return None
        os.unlink(path)
    except FileNotFoundError:
        pass
    except OSError as e:
        core.log(f"internal API: off ({path}: {e.strerror or e})")
        return None
    try:
        srv = InternalServer(path)
    except OSError as e:
        core.log(f"internal API: off (cannot listen on {path}: {e.strerror or e})")
        return None
    INTERNAL.update(secret=secret, writes=bool(core.ARGS.internal_writes), started=time.time(), path=path)
    gid = os.stat(path).st_gid
    try:
        import grp
        group = grp.getgrgid(gid).gr_name
    except (ImportError, KeyError):
        group = str(gid)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    peers = f"uid {','.join(map(str, core.ARGS.internal_uid))}" if core.ARGS.internal_uid else "any uid the mode lets in"
    core.log(
        f"internal API: {path} (0660, group {group}; peers: {peers}); writes {'ON' if INTERNAL['writes'] else 'off'}")
    return srv


def internal_stop(srv):
    """The internal API's end: no more requests, its socket removed."""
    srv.shutdown()
    srv.server_close()
    try:
        if stat.S_ISSOCK(os.lstat(INTERNAL["path"]).st_mode):
            os.unlink(INTERNAL["path"])
    except OSError:
        pass


INTERNAL_REFUSED = [0, 0.0]                     # round P12b: the internal API's


def internal_peer_ok(conn):
    """Round P12b: --internal-uid: the internal API's peer must be one of these uids (the alpha VPS: the website's
    user, ssx3web; hub.env SSX3_WEB_UID). Checked right after the accept, before a thread starts or the connection
    takes one of the INTERNAL_CONNS slots, so a race server can neither call the API nor hold its slots; the bearer
    secret stays the second check. @return True when the peer may call"""
    return admin.peer_uid_ok(conn, core.ARGS.internal_uid, INTERNAL_REFUSED, "internal API", "--internal-uid")
