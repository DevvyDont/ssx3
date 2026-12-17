#!/usr/bin/env python3
"""replays_check.py: the saved replays' check at a release (round RP2; notes/online/REPLAYS.md 3.2 c, OPS.md 19).

A replay is a race server's input log, re-simulated by the game; a release that changes the race a log shows ends
that replay (REPLAYS.md 3). At each release the box re-runs the saved replays (the ones a save keeps past their 30
days) on the new release's own race server, each through inputlog_check.py --any-build (the server's replay mode,
SSX3_NET_REPLAY_ANY_BUILD=1: a log of another build re-runs; another disc's data is still refused), and writes one
verdict per replay:
- plays: MATCH; or (a version 1 log, which has no motion hash) only the state hashes differ while every crossing,
  heat result and run is equal: the hash's definition changed, not the race (REPLAYS.md 3.1);
- changed: the race differs (the first difference's race tick), or the server refuses the log for its simulation
  data or race tables (the release changed them);
- unknown: not checked (no file, a server that takes only its own build's logs, a log version the checker or the
  server doesn't read, a time-out, any other refusal): nothing is recorded, and the game checks as it plays (3.2 b).
A replay made on --build plays there with no re-run. `ssx3-ops replays-check` runs this in the hub's image (no
network, the records a read-only copy) and hands the verdicts to the hub (`replays checked BUILD CODE RESULT TICK
DETAIL` over its admin socket).

    replays_check.py --server EXE --iso ISO --records DB --logs DIR [--logs DIR] --build ID [--sandbox S]
                     [--packs DIR] [--timeout S] [--all] [--codes CODE,...] [--out FILE] [--checker PATH]

The verdicts go to --out (default: the standard output) as tab-separated lines: CODE, plays|changed|unknown, the
first different race tick or -, a detail. A summary ends the standard output: "replays-check: BUILD: N saved checked,
P play, C changed, U unknown". Python's standard library only; run it with -I.
"""
import argparse
import os
import re
import sqlite3
import subprocess
import sys

TICK_RE = re.compile(r"race tick (-?\d+)")


def open_records(path):
    """results.db read only (immutable in a read-only folder: the box's copy, as inputlog_check.py opens it)."""
    path = os.path.abspath(path)
    imm = "" if os.access(os.path.dirname(path), os.W_OK) else "&immutable=1"
    db = sqlite3.connect(f"file:{path}?mode=ro{imm}", uri=True)
    db.row_factory = sqlite3.Row
    return db


def saved_replays(db, build, everything=False, codes=None):
    """The saved replays to check (a file in, not removed, a save), oldest first; without EVERYTHING not those already
    checked on BUILD."""
    where = ["r.file IS NOT NULL", "r.removed_at IS NULL",
             "EXISTS (SELECT 1 FROM replay_saves s WHERE s.code = r.code)"]
    args = []
    if not everything:
        where.append("NOT EXISTS (SELECT 1 FROM replay_builds b WHERE b.code = r.code AND b.build = ?)")
        args.append(build)
    if codes:
        where.append(f"r.code IN ({', '.join('?' * len(codes))})")
        args += list(codes)
    return db.execute("SELECT r.code, r.run_key, r.file, r.build, r.version FROM replays r WHERE "
                      f"{' AND '.join(where)} ORDER BY r.created_at, r.code", args).fetchall()


def verdict(rc, text, version):
    """inputlog_check.py's exit and output as (result, tick or None, detail)."""
    lines = text.splitlines()
    last = next((x for x in reversed(lines) if x.startswith(("MATCH", "MISMATCH:", "REFUSED:"))), "")
    if rc == 0 and last == "MATCH":
        return "plays", None, "MATCH"
    if rc == 1 and last.startswith("MISMATCH:"):
        first = last[len("MISMATCH:"):].strip()
        cross = next((x for x in lines if x.startswith("crossings:")), "")
        heats = next((x for x in lines if x.startswith("heats:")), "")
        runs_bad = any(x.rstrip().endswith("<- differs") for x in lines)
        if (version or 1) < 2 and first.startswith("the simulation:") and cross.endswith("equal") \
                and (not heats or heats.endswith("equal")) and not runs_bad:
            return "plays", None, "the state hash changed; the crossings and results are equal"
        m = TICK_RE.search(first)
        return "changed", int(m.group(1)) if m else None, first
    if rc == 3 and last.startswith("REFUSED:"):
        why = last[len("REFUSED:"):].strip()
        if "simulation data hash" in why or "race tables hash" in why:
            return "changed", None, why         # (the release's simulation data or race tables changed)
        return "unknown", None, why             # (a server that takes only its own build's logs, a log version this
                                                # checker or server doesn't read, a time-out: not the race's verdict)
    return "unknown", None, f"inputlog_check exit {rc}: {last or (lines[-1] if lines else 'no output')}"


def clean(text):
    return re.sub(r"[\t\r\n]+", " ", text or "").strip()[:180] or "-"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--server", required=True, help="the release's race server (ssx3_server)")
    ap.add_argument("--iso", required=True, help="the disc")
    ap.add_argument("--records", required=True, help="results.db (a copy; read only)")
    ap.add_argument("--logs", action="append", default=[], help="a folder of the replays' files (repeatable: the "
                    "saved copies first)")
    ap.add_argument("--build", required=True, help="the release's build (its id: 0.9.3-alpha+<fork8>)")
    ap.add_argument("--sandbox", default="", help="race_sandbox.py: the server through it, as the hub runs it")
    ap.add_argument("--packs", default="", help="the release's Track Packs set (DIR/<game>/)")
    ap.add_argument("--timeout", type=int, default=0, help="seconds for one re-run (default: inputlog_check's)")
    ap.add_argument("--all", action="store_true", help="those already checked on --build too")
    ap.add_argument("--codes", default="", help="only these codes (comma-separated)")
    ap.add_argument("--out", default="", help="the verdicts' file (default: the standard output)")
    ap.add_argument("--checker", default=os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                      "inputlog_check.py"), help="inputlog_check.py")
    a = ap.parse_args()
    if not os.path.isfile(a.records) or not os.path.isfile(a.checker):
        print(f"replays_check: no {a.records if not os.path.isfile(a.records) else a.checker}", file=sys.stderr)
        return 2
    db = open_records(a.records)
    if db.execute("SELECT 1 FROM sqlite_master WHERE name = 'replays'").fetchone() is None:
        print(f"replays-check: {a.build}: the records have no replays (a hub before round RP2)")
        return 0
    rows = saved_replays(db, a.build, a.all, [c for c in a.codes.split(",") if c])
    out = open(a.out, "w") if a.out else sys.stdout
    counts = {"plays": 0, "changed": 0, "unknown": 0}
    try:
        for r in rows:
            if r["build"] == a.build:
                res, tick, why = "plays", None, "made on this build"
            else:
                path = next((os.path.join(d, r["file"]) for d in a.logs if os.path.isfile(os.path.join(d, r["file"]))),
                            "")
                if not path:
                    res, tick, why = "unknown", None, f"no file {r['file']}"
                else:
                    argv = [sys.executable, "-I", a.checker, "--server", a.server, "--iso", a.iso, "--log", path,
                            "--run-key", r["run_key"], "--records", a.records, "--any-build"]
                    argv += (["--sandbox", a.sandbox] if a.sandbox else []) + (["--packs", a.packs] if a.packs else [])
                    argv += ["--timeout", str(a.timeout)] if a.timeout else []
                    p = subprocess.run(argv, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                       stderr=subprocess.STDOUT)
                    res, tick, why = verdict(p.returncode, p.stdout.decode("utf-8", "replace"), r["version"])
            counts[res] += 1
            out.write(f"{r['code']}\t{res}\t{'-' if tick is None else tick}\t{clean(why)}\n")
            out.flush()
    finally:
        if a.out:
            out.close()
    print(f"replays-check: {a.build}: {len(rows)} saved checked, {counts['plays']} play, {counts['changed']} changed, "
          f"{counts['unknown']} unknown")
    return 0


if __name__ == "__main__":
    sys.exit(main())
