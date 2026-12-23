"""The kept input logs of record runs."""
import hashlib
import os
import queue
import shutil
import sys
import tempfile
import types

from .. import accounts, admin, core, races, records


def inputlog_self_test():
    """Round L4 (fork issue #20; LEADERBOARDS.md section 12): the kept input logs, on a temporary state folder: a run
    that enters a top 10 keeps its race's log (the copy, its reference, its row and sha256), a run outside the top
    10 and an account's slower run keep none, a damaged log is not kept; the cap drops the logs of runs no longer in a
    top 10 (oldest first) and refuses a new log when every kept one is a top-10 or a removed run's; moderation keeps
    a run's log (removed: never dropped); the admin's lines; schema 1 -> 2."""
    import io
    import sqlite3
    import types
    core.S = core.State()
    saved = (core.ARGS.state, core.ARGS.input_logs, core.ARGS.input_logs_cap, core.ARGS.alpha,
             core.ARGS.test_force_event)
    tmp = tempfile.mkdtemp(prefix="ssx3_inputlog_test_")
    core.ARGS.state, core.ARGS.input_logs, core.ARGS.input_logs_cap = os.path.join(tmp, "hub_state.json"), None, 512.0
    core.ARGS.alpha, core.ARGS.test_force_event = False, None
    out, real = io.StringIO(), sys.stdout
    fails = []
    logs = os.path.join(tmp, "inputlogs")

    def check(what, cond):
        if not cond:
            fails.append(what)

    accs = [accounts.Account(9200001 + i, f"Log_{i:02d}", "email") for i in range(14)]
    for a in accs:
        core.S.accounts[a.id] = a
    lobby = types.SimpleNamespace(code="L4TEST", host=accs[0], settings={"empty_slots": 0})

    def fake_log(path, pad=7, bad=False):
        """A small input log as pc/net writes it (one slot, 90 ticks), PAD its varying byte."""
        desc, enc, hashes = b"ssx3race 1\n", bytes([(90 * 25) << 1 & 0x7F | 0x80, ((90 * 25) << 1) >> 7]) \
            + bytes([pad] * (90 * 25)), bytes(8 * 4)
        head = ("ssx3inputlog 1\nbuild 0.5.0-alpha+0123abcd\nbuild_id 01234567\ndata 89abcdef\ntables 0\nepoch "
                f"alpha\nslots 1\nticks 90\nheats 1 0\nend -1 -1\nfinish 1 0 60 0\nhash_every 30\nhashes 4\n"
                f"desc {len(desc)}\nframes {len(enc)}\nsum {records.fnv64(desc + enc + hashes) ^ bad:016x}\n.\n")
        with open(path, "wb") as f:
            f.write(head.encode() + desc + enc + hashes)

    def race(acc, ticks, pad=7, bad=False, log_file=True):
        """One human's Snow Jam race (5 AI), finished at TICKS; its server's input log (none: LOG_FILE False)."""
        r = races.Race([acc], {"pack": -1, "location": 0, "engine": "", "title": "loc 0", "mode": 0}, lobby)
        r.dir = os.path.join(tmp, "runs", r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write("[build] ALPHA 0.5.0 (0123abcd), build id 0.5.0-alpha+0123abcd\n"
                    f"[net] server: slot 0 crossed the finish line at race tick {ticks} (the player driving; the bot "
                    "drove 0 ticks)\n[race] race 1 standings (rider: place, final score): " + "; ".join(
                        f"{s}: place {s + 1}, score {ticks + s}" for s in range(6))
                    + "\n[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(6))
                    + "\n")
        if log_file:
            fake_log(os.path.join(r.dir, races.INPUTLOG_NAME), pad, bad)
        r.proc, acc.race, acc.events = None, r, queue.Queue()
        r.records_start()
        r.record_heats()
        r.finish()
        r.keep_inputlog()
        acc.race = acc.events = None
        with records.RECORDS.mu:
            run = records.RECORDS.db.execute("SELECT id, input_log FROM runs WHERE run_key = ?",
                                             (r.run_key,)).fetchone()
        return r, run

    def kept():
        return sorted(f for f in os.listdir(logs) if f.endswith(".ssx3il")) if os.path.isdir(logs) else []

    sys.stdout = out
    try:
        # 0. schema 1 -> 2: an old file's runs gain input_log
        old = os.path.join(tmp, "old.db")
        db = sqlite3.connect(old)
        db.executescript("CREATE TABLE runs (id INTEGER PRIMARY KEY AUTOINCREMENT, board TEXT NOT NULL, epoch TEXT NOT "
                         "NULL, account_id INTEGER, name_at_time TEXT NOT NULL, character INTEGER, value INTEGER NOT "
                         "NULL, sv INTEGER NOT NULL, run_key TEXT NOT NULL, heat INTEGER NOT NULL, slot INTEGER NOT "
                         "NULL, build TEXT, at REAL NOT NULL, removed_at REAL, removed_by TEXT, removed_reason TEXT, "
                         "UNIQUE (run_key, heat, slot)); INSERT INTO runs VALUES (NULL, 'race-ara1', 'alpha', 1, 'x', "
                         "0, 100, 100, 'k', 1, 0, '', 0, NULL, NULL, NULL);")
        db.close()
        records.RECORDS = records.Records(old, "alpha")
        with records.RECORDS.mu:
            cols = [c[1] for c in records.RECORDS.db.execute("PRAGMA table_info(runs)")]
            ver = records.RECORDS.db.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()[0]
            n = records.RECORDS.db.execute("SELECT COUNT(*) FROM bests").fetchone()[0]
        check("schema: 1 -> 4 (runs.input_log, round R1's and RP2's tables; the old run kept)", "input_log" in cols
              and ver == "4" and n == 1)
        records.RECORDS.db.close()
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        # 1. a first run (#1): its race's log kept, referenced, its row and sha256
        r1, run1 = race(accs[0], 7000)
        f1 = os.path.join(logs, f"{r1.run_key}.ssx3il")
        with records.RECORDS.mu:
            row = records.RECORDS.db.execute("SELECT * FROM input_logs WHERE file = ?",
                                             (os.path.basename(f1),)).fetchone()
        check("keep: a #1 run's log kept and referenced", run1 is not None and run1[1] == os.path.basename(f1)
              and os.path.isfile(f1) and oct(os.stat(f1).st_mode & 0o777) == "0o600")
        check("keep: its row (size, sha256, ticks)", row is not None and row["bytes"] == os.path.getsize(f1)
              and row["sha256"] == hashlib.sha256(open(f1, "rb").read()).hexdigest() and row["ticks"] == 90
              and row["epoch"] == "alpha")
        check("keep: the log line", "input log kept for run(s)" in out.getvalue())
        # 2. the account's slower run (not its best): none; a damaged log: none; no log at all: none
        _, run = race(accs[0], 7500)
        check("keep: a slower run of the same account keeps none", run is not None and run[1] is None)
        _, run = race(accs[1], 7100, bad=True)
        check("keep: a damaged log is not kept", run is not None and run[1] is None
              and "its sum does not hold" in out.getvalue())
        _, run = race(accs[2], 7200, log_file=False)
        check("keep: no log from the server: none", run is not None and run[1] is None and "cannot read it" in
              out.getvalue())
        # 3. outside the top 10: ten better accounts, then an 11th: none
        for i in range(3, 13):
            race(accs[i], 6000 + i)
        _, run = race(accs[13], 6990)
        check("keep: an 11th run keeps none", run is not None and run[1] is None)
        check("keep: run 1's log still kept (out of the top 10 now: kept until the cap needs room)",
              os.path.isfile(f1) and len(kept()) == 11)
        # 4. moderation: a removed run keeps its log (the evidence); restore leaves it
        with records.RECORDS.mu:
            rid3 = records.RECORDS.db.execute("SELECT id, input_log FROM runs WHERE account_id = ?",
                                              (accs[3].id,)).fetchone()
        records.RECORDS.moderate("remove", "test-mod", "a test", run_id=rid3[0])
        check("mod: a removed run keeps its log", rid3[1] and os.path.isfile(os.path.join(logs, rid3[1]))
              and records.RECORDS.inputlog_of(rid3[0])["input_log"] == rid3[1])
        adm = admin.adm_records(["board", "race-ara1"], "")
        check("admin: LOG on a kept run's row", f"run {rid3[0]} " in adm and "LOG" in adm)
        check("admin: inputlogs, inputlog", "11 kept" in admin.adm_records(["inputlogs"], "")
              and rid3[1] in admin.adm_records(["inputlog", str(rid3[0])], ""))
        # 5. the cap: room for half a log more than now; the spare ones (run 1's; the removed run's never) go
        n, total = records.RECORDS.inputlog_total()
        size = os.path.getsize(f1)
        core.ARGS.input_logs_cap = (total + size // 2) / 1048576.0
        r5, run5 = race(accs[1], 5000)          # #1 now: its log in; the board's 11th place's (run 1's) goes
        check("cap: a new #1 kept, run 1's log dropped (no longer in the top 10)", run5[1] and not os.path.isfile(f1)
              and records.RECORDS.inputlog_of(run1[0])["input_log"] is None and "dropped" in out.getvalue())
        check("cap: the removed run's log stays", os.path.isfile(os.path.join(logs, rid3[1])))
        records.RECORDS.moderate("restore", "test-mod", "back", run_id=rid3[0])
        check("mod: restore leaves its log", records.RECORDS.inputlog_of(rid3[0])["input_log"] == rid3[1])
        for a in accs[11:13]:                   # the 9th's and 10th's runs removed: with a new #1, every kept log is
            with records.RECORDS.mu:            # a top 10's or a removed run's
                rid = records.RECORDS.db.execute("SELECT id FROM runs WHERE account_id = ?", (a.id,)).fetchone()[0]
            records.RECORDS.moderate("remove", "test-mod", "a test", run_id=rid)
        core.ARGS.input_logs_cap = (records.RECORDS.inputlog_total()[1] + 10) / 1048576.0
        _, run6 = race(accs[2], 4900)
        check("cap: full of top-10 logs: a new one is not kept, said", run6[1] is None and "this log is not kept"
              in out.getvalue())
        check("cap: the kept logs are the table's",
              sorted(r["file"] for r in records.RECORDS.inputlog_rows(100)) == kept())
        records.RECORDS.db.close()
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        records.RECORDS = None
        core.ARGS.state, core.ARGS.input_logs, core.ARGS.input_logs_cap, core.ARGS.alpha, core.ARGS.test_force_event = saved
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("input log self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"input log self-test: {'OK' if not fails else 'FAILED'} (keeping a top-10 run's log, none otherwise, a "
          "damaged one refused, the cap, moderation, the admin's lines, schema 1 -> 2)")
    return 1 if fails else 0
