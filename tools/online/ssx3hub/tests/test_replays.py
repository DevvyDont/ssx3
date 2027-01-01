"""Replays: codes, saves, expiry, the release check."""
import hashlib
import http.server
import json
import os
import queue
import shutil
import stat
import subprocess
import sys
import tempfile
import threading
import time
import types
import unittest.mock as mock
import urllib.error
import urllib.parse
import urllib.request

from .. import (
    accounts, achievement_store, admin, core, courses, http_server, internal_api, races, records, replays, signin)
from . import helpers


def replays_self_test():  # noqa: C901
    """Round RP2 (REPLAYS.md 8, 9): replays end to end, on a temporary state folder: schema 3 -> 4 (once, idempotent,
    the rows kept); a code at a match's end (race.results), none for Free Ride, a failed start, a called-off race or a
    crash with no log; the log copied at the server's exit (0600, its facts, a Track Packs course's hash), a damaged
    log dropping its code; the API (/v1/replays/{code}, its log and its ETag, 409 while saving, saves and their
    limits, /v1/me/replays, the names from the results, plays on the caller's build, 404 alike, the lookups' limit);
    retention (30 days, a save keeping one while the current release plays it) and the cap; remove / restore (the
    admin socket, the internal API, mod_log); the start's repairs; the release check (replays_check.py through
    inputlog_check.py --any-build against a fake race server) and its verdicts."""
    import io
    import sqlite3
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.replays, core.ARGS.replays_cap, core.ARGS.alpha, core.ARGS.test_force_event,
             core.ARGS.builds, core.ARGS.rate,
             core.ARGS.data)
    tmp = tempfile.mkdtemp(prefix="ssx3_replays_test_")
    core.ARGS.state, core.ARGS.replays, core.ARGS.replays_cap = os.path.join(tmp, "state",
                                                                             "hub_state.json"), None, 2048.0
    core.ARGS.alpha, core.ARGS.test_force_event, core.ARGS.builds, core.ARGS.rate, core.ARGS.data = False, None, "", (1000.0, 1000.0), ""
    os.makedirs(os.path.join(tmp, "state"))
    out, real = io.StringIO(), sys.stdout
    fails = []
    here = core.HERE
    B1, B2, B3 = "0.9.2-alpha+aaaa1111", "0.9.3-alpha+bbbb2222", "0.9.4-alpha+cccc3333"

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = [accounts.Account(9300001 + i, f"Replay_{i:02d}", "email") for i in range(4)]
    for a in accs:
        a.name_set = True
        core.S.accounts[a.id] = a
    lobby = types.SimpleNamespace(code="RPTEST", host=accs[0], settings={"empty_slots": 0})

    def fake_log(path, build=B1, ticks=90, cross=60, desc_extra="", bad=False, version=1, track=""):
        """An input log as pc/net writes it (one slot), its descriptor carrying the fake server's lines."""
        desc = ("ssx3race 1\n" + (f"track tricky TRK_GARI race {track}\n" if track else "") + desc_extra).encode()
        enc = bytes([(ticks * 25) << 1 & 0x7F | 0x80, ((ticks * 25) << 1) >> 7]) + bytes([7] * (ticks * 25))
        hashes = bytes(8 * (ticks // 30)) + (bytes(range(8)) * (ticks // 30) if version == 2 else b"")
        v2 = f"hash_version 2 1\nmotion {ticks // 30}\n" if version == 2 else ""     # (round RP1's version 2)
        head = (f"ssx3inputlog {version}\nbuild {build}\nbuild_id 01234567\ndata 89abcdef\ntables 0\nepoch alpha\n"
                f"slots 1\nticks {ticks}\nheats 1 0\nend -1 -1\nfinish 1 0 {cross} 0\nhash_every 30\nhashes "
                f"{ticks // 30}\n{v2}desc {len(desc)}\nframes {len(enc)}\nsum {records.fnv64(desc + enc + hashes) ^ bad:016x}"
                "\n.\n")
        with open(path, "wb") as f:
            f.write(head.encode() + desc + enc + hashes)

    def standings(ticks):
        return ("[race] race 1 standings (rider: place, final score): " + "; ".join(
            f"{s}: place {s + 1}, score {ticks + s}" for s in range(6)) + "\n")

    def race(acc, ticks=6000, others=(), track=None, event_log=True, outcome_text="", build=B1, desc_extra="",
             bad=False, exit_now=True, version=1, rules=None):
        """One match (ACC first, OTHERS, then AI), finished at TICKS; its server's input log (none: EVENT_LOG False)."""
        humans = [acc] + list(others)
        r = races.Race(humans, track or {"pack": -1, "location": 0, "engine": "", "title": "loc 0", "mode": 0}, lobby,
                       rules)
        r.dir = os.path.join(tmp, "runs", r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        text = outcome_text or (f"[build] ALPHA 0.9.2 (aaaa1111), build id {B1}\n" + "".join(
            f"[net] server: slot {s} crossed the finish line at race tick {ticks + s} (the player driving; the bot "
            "drove 0 ticks)\n" for s in range(len(humans))) + standings(ticks)
            + "[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(6)) + "\n")
        with open(r.log_path, "w") as f:
            f.write(text)
        if event_log:
            fake_log(os.path.join(r.dir, races.INPUTLOG_NAME), build, cross=ticks,
                     desc_extra=desc_extra or ("#out [net] server: slot 0 crossed the finish line at race tick "
                                               f"{ticks} (the player driving; the bot drove 0 ticks)\n#out "
                                               + standings(ticks)), bad=bad, version=version,
                     track=(track or {}).get("hash", ""))
        r.proc = None
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        r.record_heats()
        r.finish()
        if exit_now:
            r.keep_replay()
        for a in humans:
            a.race = a.events = None
        return r

    try:
        sys.stdout = out
        # 1. schema 3 -> 4: a schema-3 file (round LM's migration done: a freestyle row) gains the tables once
        path3 = os.path.join(tmp, "schema3.db")
        records.RECORDS = records.Records(path3, "alpha")
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute("INSERT INTO races (run_key, outcome, ranked) VALUES ('race1_1_x', 'finished', "
                                       "'freestyle')")
            for t in ("replay_builds", "replay_saves", "replays"):
                records.RECORDS.db.execute(f"DROP TABLE {t}")
            records.RECORDS.db.execute("UPDATE meta SET value = '3' WHERE key = 'schema_version'")
        records.RECORDS.db.close()
        mark = len(out.getvalue())
        records.RECORDS = records.Records(path3, "alpha")
        got = out.getvalue()[mark:]
        with records.RECORDS.mu:
            ver = records.RECORDS.db.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()[0]
            tabs = {r[0] for r in records.RECORDS.db.execute("SELECT name FROM sqlite_master WHERE type = 'table'")}
            kept = records.RECORDS.db.execute("SELECT ranked FROM races WHERE run_key = 'race1_1_x'").fetchone()
        check("schema 3 -> 4: the tables, one log line, schema_version 4, the rows kept (LM's freestyle)",
              ver == "5" and {"replays", "replay_saves", "replay_builds"} <= tabs and got.count("schema 3 -> 4") == 1
              and kept is not None and kept[0] == "freestyle")
        records.RECORDS.db.close()
        mark = len(out.getvalue())
        records.RECORDS = records.Records(path3, "alpha")
        check("schema 4: a second open changes nothing", "schema" not in out.getvalue()[mark:])
        records.RECORDS.db.close()
        records.RECORDS = records.Records(os.path.join(tmp, "state", "results.db"), "alpha")
        replays.replays_startup()
        rdir, sdir = os.path.join(tmp, "state", "replays"), os.path.join(tmp, "state", "replays-saved")
        check("start: the replays folder 0700", os.path.isdir(rdir) and stat.S_IMODE(os.stat(rdir).st_mode) == 0o700)
        # 2. codes at a match's end; the log at the exit
        A, Bq, C, D = accs
        r1 = race(A, 6000, others=[Bq])
        code = r1.results.get("replay") or ""
        check("a code in race.results: 8 of the code alphabet", replays.REPLAY_CODE_RE.fullmatch(code) is not None)
        rp = replays.replay_lookup(code)[0] if replays.replay_lookup(code) else None
        f1 = os.path.join(rdir, f"{r1.run_key}.ssx3il")
        check("the log copied at the exit: 0600, its row (bytes, sha256, build, ticks, heats, version)",
              rp is not None and os.path.isfile(f1) and stat.S_IMODE(os.stat(f1).st_mode) == 0o600
              and rp["bytes"] == os.path.getsize(f1) and rp["sha256"] == hashlib.sha256(open(f1, "rb").read())
              .hexdigest() and rp["build"] == B1 and rp["ticks"] == 90 and rp["heats"] == 1 and rp["version"] == 1)
        check("codes typed: any case, a dash", replays.replay_code(replays.replay_shown(code).lower()) == code
              and replays.replay_code(" " + code[:4] + " - " + code[4:]) == code
              and replays.replay_code("ABCD-EFG0") == "")
        check("Free Ride: no code", replays.replay_reserve(
            types.SimpleNamespace(event="freeride", dir=tmp, run_key="y", id=0),
            "finished") is None)
        check("a failed start or a called-off race: no code", replays.replay_reserve(r1, "failed") is None
              and replays.replay_reserve(r1, "called_off") is None)
        nolog = race(C, 6100, event_log=False, exit_now=False)
        nolog.event = "race"
        check("a crash with no log: no code", replays.replay_reserve(types.SimpleNamespace(
            event="race", dir=nolog.dir, run_key="x", id=0), "crashed") is None)
        nolog.keep_replay()
        check("no log at the exit: the code is dropped (said)", replays.replay_lookup(nolog.results["replay"]) is None
              and "input log is not kept" in out.getvalue())
        rbad = race(C, 6200, bad=True)
        check("a damaged log: its code dropped", replays.replay_lookup(rbad.results["replay"]) is None)
        gari = {"pack": 1, "location": 22, "engine": "TRK_GARI", "title": "Garibaldi", "mode": 0, "hash": "ab" * 8}
        rtp = race(D, 6300, track=gari, version=2)
        tp = replays.replay_lookup(rtp.results["replay"])
        check("a Track Packs race: its course's content hash; a version 2 log (its motion hashes) kept",
              tp is not None and tp[0]["track_hash"] == "ab" * 8 and tp[0]["version"] == 2)
        pend = race(D, 6400, exit_now=False)
        # 3. the API
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
        httpd.daemon_threads = True
        port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        tok = {a.id: signin.issue(a, None)["access"] for a in accs}

        def call(acc, method, path, build=B1, etag="", raw=False):
            h = {"X-SSX3-Build": build}
            if acc is not None:
                h["Authorization"] = "Bearer " + tok[acc.id]
            if etag:
                h["If-None-Match"] = etag
            req = urllib.request.Request(f"http://127.0.0.1:{port}{path}", headers=h, method=method,
                                         data=b"" if method in ("PUT", "POST") else None)
            try:
                with urllib.request.urlopen(req, timeout=5) as resp:
                    data, st, hd = resp.read(), resp.status, resp.headers
            except urllib.error.HTTPError as e:
                data, st, hd = e.read(), e.code, e.headers
            if raw:
                return st, data, hd
            return st, (json.loads(data) if data else None), hd

        st, d, hd = call(C, "GET", f"/v1/replays/{replays.replay_shown(code).lower()}")
        rp = (d or {}).get("replay") or {}
        names = [x["name"] for x in rp.get("riders", [])]
        check("GET /v1/replays/{code}: the match, the riders' names from the results (AI: the character), no ids",
              st == 200 and rp.get("code") == code and rp.get("run_key") == r1.run_key
              and names[:2] == [A.name, Bq.name]
              and names[2] == courses.NAMES[rp["riders"][2]["character"]] and rp["riders"][2]["ai"] is True
              and rp["event"] == "race" and rp["ready"] is True and rp["bytes"] == os.path.getsize(f1)
              and str(A.id) not in json.dumps(d) and "account_id" not in json.dumps(d)
              and hd.get("Cache-Control") == "private, no-store")
        check("plays: true on the build that made it, null on another not checked",
              rp.get("plays") is True and call(C, "GET", f"/v1/replays/{code}", build=B2)[1]["replay"]["plays"] is None)
        accounts.name_take(A, "Renamed_A", cooldown=False)
        check("names: today's", call(C, "GET", f"/v1/replays/{code}")[1]["replay"]["riders"][0]["name"] == "Renamed_A")
        with mock.patch.object(achievement_store, "look_json", lambda a: {"trail": a.name}):
            got = [x["look"] for x in call(C, "GET", f"/v1/replays/{code}")[1]["replay"]["riders"][:3]]
        check("the riders' looks: each account's own, none for an AI rider", got == [{"trail": "Renamed_A"},
                                                                                     {"trail": Bq.name}, {}])
        st, data, hd = call(C, "GET", f"/v1/replays/{code}/log", raw=True)
        cp = os.path.join(tmp, "dl.ssx3il")
        with open(cp, "wb") as f:
            f.write(data)
        check("GET .../log: the file, its sum checks, its ETag (304)", st == 200 and data == open(f1, "rb").read()
              and records.inputlog_header(cp)[0] is not None and hd.get("Content-Type") == "application/octet-stream"
              and call(C, "GET", f"/v1/replays/{code}/log", etag=hd.get("ETag", ""), raw=True)[0] == 304)
        st, d, _ = call(C, "GET", f"/v1/replays/{pend.results['replay']}/log")
        check("a log not in yet: 409 not_ready; the info says ready false", st == 409 and d["error"] == "not_ready"
              and call(C, "GET", f"/v1/replays/{pend.results['replay']}")[1]["replay"]["ready"] is False)
        pend.keep_replay()
        check("404 alike: unknown, malformed, a dropped code", call(C, "GET", "/v1/replays/ABCDEFGH")[0] == 404
              and call(C, "GET", "/v1/replays/nope")[0] == 404 and call(C, "GET", f"/v1/replays/"
                                                                          f"{rbad.results['replay']}")[0] == 404
              and call(C, "GET", "/v1/replays/ABCDEFGH")[1]["message"] == replays.REPLAY_GONE)
        check("signed out: 401", call(None, "GET", f"/v1/replays/{code}")[0] == 401)
        # saves
        st, d, _ = call(Bq, "PUT", f"/v1/replays/{code}/save")
        check("save: a rider of the match; idempotent", st == 200 and d["changed"] is True and d["replay"]["saved"]
              and call(Bq, "PUT", f"/v1/replays/{code}/save")[1]["changed"] is False)
        check("save: the copy in replays-saved/ (0600)", os.path.isfile(os.path.join(sdir, f"{r1.run_key}.ssx3il")))
        st, d, _ = call(C, "PUT", f"/v1/replays/{code}/save")
        check("save: another rider 403 not_a_rider", st == 403 and d["error"] == "not_a_rider")
        many = [race(D, 7000 + k) for k in range(replays.REPLAY_SAVES_MAX)]
        replays.REPLAY_LIMITS.w.clear()
        for k, m in enumerate(many):
            if k < replays.REPLAY_SAVES_MAX - 1:
                call(D, "PUT", f"/v1/replays/{m.results['replay']}/save")
        replays.REPLAY_LIMITS.w.clear()
        call(D, "PUT", f"/v1/replays/{rtp.results['replay']}/save")
        st, d, _ = call(D, "PUT", f"/v1/replays/{many[-1].results['replay']}/save")
        check("save: the 21st 409 save_limit", st == 409 and d["error"] == "save_limit" and d.get("max") == 20)
        st, d, _ = call(D, "DELETE", f"/v1/replays/{many[0].results['replay']}/save")
        check("unsave: changed, the copy gone", st == 200 and d["changed"] is True and not os.path.isfile(
            os.path.join(sdir, f"{many[0].run_key}.ssx3il")))
        replays.REPLAY_LIMITS.w.clear()
        st, d, _ = call(D, "GET", "/v1/me/replays")
        check("GET /v1/me/replays: recent (20 at most, newest first) and saved" + (     # (round SF: the evidence)
            "" if st == 200 and d["recent"] and d["recent"][0]["code"] == many[-1].results["replay"] else
            f" (first {((d or {}).get('recent') or [{}])[0].get('run_key')}, newest {many[-1].run_key})"),
            st == 200 and len(d["recent"]) == 20
            and d["recent"][0]["code"] == many[-1].results["replay"] and len(d["saved"]) == 19
            and d["saved_max"] == 20 and all(x["saved"] for x in d["saved"]))
        # the lookups' limit: 30 a minute, then locked (the address too: another account)
        replays.REPLAY_LIMITS.w.clear()
        sts = [call(C, "GET", f"/v1/replays/{code}")[0] for _ in range(31)]
        check("lookups: 30 a minute, the 31st 429, then locked (any code; the address's other account too)",
              sts[:30] == [200] * 30 and sts[30] == 429 and call(C, "GET", "/v1/replays/ABCDEFGH")[0] == 429
              and call(A, "GET", f"/v1/replays/{code}")[0] == 429)
        w = replays.REPLAY_LIMITS.w
        for k in w:
            w[k][2] = 0.0
            w[k][0] -= replays.REPLAY_WINDOW
        check("lookups: open again after the lock", call(C, "GET", f"/v1/replays/{code}")[0] == 200)
        replays.REPLAY_LIMITS.w.clear()
        # 4. the release check's verdicts: plays / changed on a build
        check("admin: checked", "changed on" in admin.adm_replays(
            ["checked", B2, code, "changed", "300", "the", "race"],
                                                           f"checked {B2} {code} changed 300 the race"))
        rp = call(C, "GET", f"/v1/replays/{code}", build=B2)[1]["replay"]
        check("plays false on a build the check found it changed: changed_in, the tick",
              rp["plays"] is False and rp["changed_in"] == "0.9.3" and rp["changed_tick"] == 300)
        # 5. remove / restore: the admin socket, the internal API; mod_log
        check("admin: remove", "removed" in admin.ctl_command(f"replays remove {code} a test removal"))
        check("removed: 404 by its code; not on the board's row", call(C, "GET", f"/v1/replays/{code}")[0] == 404)
        st, obj, _ = internal_api.internal_route("GET", f"/i/v1/replays/{code}", "", {}, None, [])
        check("internal: a removed replay's view (state, removed, saves, checks)", st == 200
              and obj["replay"]["state"] == "removed" and obj["replay"]["removed"]["by"] == "ops"
              and obj["replay"]["saves"] == 1 and obj["replay"]["checks"][0]["result"] == "changed")
        st, obj, _ = internal_api.internal_route("POST", f"/i/v1/replays/{code}/restore", "", {},
                                                 {"actor": "1001", "reason": "back",
                                                                                               "rid": ""}, [])
        check("internal: restore (changed), then again (unchanged)", st == 200 and obj["changed"] is True
              and internal_api.internal_route("POST", f"/i/v1/replays/{code}/restore", "", {},
                                              {"actor": "1001", "reason": "x", "rid": ""},
                                              [])[1]["changed"] is False and call(
                                                  C, "GET", f"/v1/replays/{code}")[0] == 200)
        with records.RECORDS.mu:
            mods = [internal_api.mod_json(m) for m in records.RECORDS.db.execute("SELECT * FROM mod_log ORDER BY id")]
        check("mod_log: the replay's target and field", [m["replay"] for m in mods[-3:]] == [code] * 3
              and [m["action"] for m in mods[-3:]] == ["remove", "restore", "restore"])
        check("internal: unknown 404",
              helpers._status(lambda: internal_api.internal_route("GET", "/i/v1/replays/ABCDEFGH", "", {}, None,
                                                                 [])) == 404)
        st, obj, _ = internal_api.internal_route("GET", f"/i/v1/races/{r1.run_key}", "", {}, None, [])
        check("internal: the race's replay and replay_info", obj["race"]["replay"] == code
              and obj["race"]["replay_info"]["state"] == "ready")
        rows = internal_api.internal_route("GET", "/i/v1/races", "limit=100", {}, None, [])[1]["items"]
        check("internal: races list the code", any(x["replay"] == code for x in rows))
        brd = records.board_json(r1.board)
        check("board rows: the replay code", any(x.get("replay") == code for x in brd["rows"]))
        # 6. retention: 30 days; a save keeps one while the current release still plays it
        t0 = time.time()
        later = t0 + (replays.REPLAY_DAYS + 1) * 86400
        core.ARGS.builds = B3
        gone = replays.replays_sweep(later)
        check("sweep: past 30 days the unsaved go; a saved one stays (not checked on the current release)",
              many[0].results["replay"] in gone and code not in gone and many[1].results["replay"] not in gone
              and not os.path.isfile(os.path.join(rdir, f"{many[0].run_key}.ssx3il")))
        replays.replay_checked(B3, many[1].results["replay"], "changed", 10)
        replays.replay_checked(B3, code, "plays")
        gone = replays.replays_sweep(later)
        check("sweep: a saved one the current release no longer plays goes; one it plays stays",
              many[1].results["replay"] in gone and code not in gone and not os.path.isfile(
                  os.path.join(sdir, f"{many[1].run_key}.ssx3il")))
        core.ARGS.builds = ""
        # 7. the cap: the oldest unsaved first; a saved one never; full of saved ones: not kept
        fresh = [race(C, 7900 + k) for k in range(2)]
        n, total = replays.replays_total()
        size = os.path.getsize(f1)
        core.ARGS.replays_cap = (total + size // 2) / 1048576.0
        with records.RECORDS.mu:
            oldest = records.RECORDS.db.execute(
                "SELECT code FROM replays r WHERE file IS NOT NULL AND NOT EXISTS (SELECT 1 FROM "
                "replay_saves s WHERE s.code = r.code) ORDER BY created_at LIMIT 1").fetchone()[0]
        rcap = race(C, 8000)
        check("cap: a new replay kept, the oldest unsaved dropped",
              replays.replay_lookup(rcap.results["replay"]) is not None
              and replays.replay_lookup(oldest) is None and oldest == fresh[0].results["replay"]
              and replays.replay_lookup(code) is not None)
        with records.RECORDS.mu:
            unsaved = [r[0] for r in records.RECORDS.db.execute(
                "SELECT code FROM replays r WHERE NOT EXISTS (SELECT 1 FROM "
                "replay_saves s WHERE s.code = r.code)")]
        replays.replay_drop(unsaved)
        core.ARGS.replays_cap = (replays.replays_total()[1] + 10) / 1048576.0
        rfull = race(C, 8100)
        check("cap: every one saved: the new one not kept, its code dropped (said)",
              replays.replay_lookup(rfull.results["replay"]) is None and "every one saved" in out.getvalue())
        core.ARGS.replays_cap = 2048.0
        # 8. the start's repairs: a saved replay's file put back from its copy; a stray file removed
        os.remove(f1)
        open(os.path.join(rdir, "stray.ssx3il"), "w").close()
        replays.replays_startup()
        check("start: a saved replay's file back from its copy; a stray file gone", os.path.isfile(f1)
              and not os.path.isfile(os.path.join(rdir, "stray.ssx3il")))
        # 9. the release check: replays_check.py -> inputlog_check.py --any-build -> a fake race server
        fake = os.path.join(tmp, "fake_server")
        with open(fake, "w") as f:
            f.write(f"#!{sys.executable} -I\nimport os, sys\n"
                    "desc = open(os.environ['SSX3_RACE'], 'rb').read().decode()\n"
                    "anyb = os.environ.get('SSX3_NET_REPLAY_ANY_BUILD') == '1'\n"
                    "for line in desc.splitlines():\n"
                    "    if line.startswith('#needany') and not anyb:\n"
                    "        sys.stderr.write('[replay] REFUSED: the log is from build x (id 0); this server is y\\n')\n"
                    "        sys.exit(6)\n"
                    "    if line.startswith('#out '):\n"
                    "        sys.stderr.write(line[5:] + '\\n')\n"
                    "    if line.startswith('#exit '):\n"
                    "        sys.exit(int(line[6:]))\n")
        os.chmod(fake, 0o755)

        def done(compared, differ):
            return (f"#out [replay] done (exit): race ticks 0 .. 89 re-run of the log's 90; state hashes compared "
                    f"{compared}, differ {differ}{': MATCH' if not differ else ''}\n")

        def cross(t):
            return f"#out [net] server: slot 0 crossed the finish line at race tick {t} (the player driving; x)\n"
        cases = {
            "match": "#needany\n" + cross(9000) + "#out " + standings(9000) + done(3, 0),
            "hashonly": cross(9100) + "#out " + standings(9100) + done(3, 3)
            + "#out [replay] MISMATCH: the state hash of race tick 30 is 1, the log's 2\n",
            "changed": cross(9250) + "#out " + standings(9200) + done(3, 2)
            + "#out [replay] MISMATCH: the state hash of race tick 60 is 1, the log's 2\n",
            "refused": "#out [replay] REFUSED: the log's simulation data hash is 1; this server's disc gives 2\n"
                       "#exit 6\n",
            "oldserver": "#out [replay] REFUSED: the log is from build x (id 1); this server is y (id 2)\n#exit 6\n"}
        ticks = {"match": 9000, "hashonly": 9100, "changed": 9200, "refused": 9300, "oldserver": 9400}
        made = {}
        for k, extra in cases.items():
            m = race(A, ticks[k], build=B2, desc_extra=extra)
            call(A, "PUT", f"/v1/replays/{m.results['replay']}/save")
            made[k] = m.results["replay"]
        mine = race(A, 9500, build=B3)
        call(A, "PUT", f"/v1/replays/{mine.results['replay']}/save")
        made["same"] = mine.results["replay"]
        unsaved_one = race(A, 9600, build=B2, desc_extra=cases["match"]).results["replay"]
        replays.REPLAY_LIMITS.w.clear()
        with records.RECORDS.mu:
            records.RECORDS.db.execute("PRAGMA wal_checkpoint(TRUNCATE)")
        res = os.path.join(tmp, "verdicts.tsv")
        p = subprocess.run([sys.executable, "-I", os.path.join(here, "replays_check.py"), "--server", fake, "--iso",
                            os.path.join(tmp, "no.iso"), "--records", records.RECORDS.path, "--logs", sdir, "--logs",
                            rdir,
                            "--build", B3, "--codes", ",".join(made.values()) + "," + unsaved_one, "--out", res],
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        verdicts = {}
        for line in open(res).read().splitlines() if os.path.isfile(res) else []:
            c, r, t, why = line.split("\t")
            verdicts[c] = (r, t, why)
        want = {"match": ("plays", "-"), "hashonly": ("plays", "-"), "changed": ("changed", "60"),
                "refused": ("changed", "-"), "oldserver": ("unknown", "-"), "same": ("plays", "-")}
        check("replays_check: the verdicts (MATCH; a v1 hash-only difference plays; a changed race at its tick; a "
              "data refusal; a server without --any-build unknown; made on the build) "
              + p.stdout.decode(errors="replace")[-300:],
              all(verdicts.get(made[k], ("?", "?"))[:2] == v for k, v in want.items())
              and unsaved_one not in verdicts and b"6 saved checked, 3 play, 2 changed, 1 unknown" in p.stdout)
        for c, (r, t, why) in verdicts.items():         # (ssx3-ops replays-check's loop over the admin socket)
            if r in replays.REPLAY_RESULTS:
                admin.ctl_command(f"replays checked {B3} {c} {r} {t} {why}")
        core.ARGS.builds = B3
        rp = call(C, "GET", f"/v1/replays/{made['changed']}", build=B3)[1]["replay"]
        check("verdicts recorded: plays / changed_in on the release's build", rp["plays"] is False
              and rp["changed_in"] == "0.9.4" and rp["changed_tick"] == 60
              and call(C, "GET", f"/v1/replays/{made['hashonly']}", build=B3)[1]["replay"]["plays"] is True
              and call(C, "GET", f"/v1/replays/{made['oldserver']}", build=B3)[1]["replay"]["plays"] is None)
        p2 = subprocess.run([sys.executable, "-I", os.path.join(here, "replays_check.py"), "--server", fake, "--iso",
                             os.path.join(tmp, "no.iso"), "--records", records.RECORDS.path, "--logs", sdir, "--build",
                             B3,
                             "--codes", ",".join(made.values()), "--out", os.path.join(tmp, "v2.tsv")],
                            stdout=subprocess.PIPE, timeout=120)
        check("replays_check again: only the unknown one left to check", b"1 saved checked" in p2.stdout)
        core.ARGS.builds = ""
        # 10. an account's deletion: its saves go
        accounts.account_delete(A)
        with records.RECORDS.mu:
            left = records.RECORDS.db.execute("SELECT COUNT(*) FROM replay_saves WHERE account_id = ?",
                                              (A.id,)).fetchone()[0]
        check("a deleted account's saves go", left == 0)
        check("admin: the list", "replays:" in admin.adm_replays([], "")
              and replays.replay_shown(code) in admin.adm_replays([code], code))
        httpd.shutdown()
        httpd.server_close()
        records.RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        records.RECORDS = None
        (core.ARGS.state, core.ARGS.replays, core.ARGS.replays_cap, core.ARGS.alpha, core.ARGS.test_force_event,
         core.ARGS.builds, core.ARGS.rate,
         core.ARGS.data) = saved
        replays.REPLAY_LIMITS.w.clear()
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("replays self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"replays self-test: {'OK' if not fails else 'FAILED'} (schema 3 -> 4, codes, the log at the exit, the API, "
          "saves and their limits, the lookups' limit, retention and the cap, remove / restore, the start's repairs, "
          "the release check against a fake race server)")
    return 1 if fails else 0
