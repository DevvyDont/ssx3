#!/usr/bin/env python3
"""Compares two runs of the determinism test (online N0b, notes/online/DETERMINISM.md): their per-tick state hashes.

    python3 tools/online/compare_runs.py A B          # A, B: a run's folder (hashes.txt, ticks.txt) or hashes.txt
    python3 tools/online/compare_runs.py --realtime A B   # real-time runs: from the countdown on, without rand.bx
    python3 tools/online/compare_runs.py --all A B        # every differing tick (online sessions), not the first
    python3 tools/online/compare_runs.py --corrected A B  # an online client's file with its corrected ticks

A run is what determinism_test.bat (tools/online/make_test_bundle.sh) or a Linux run with SSX3_STATE_HASH=1 and
SSX3_STATE_HASH_FILE writes: hashes.txt (pc/net/statehash.cpp: a header naming the field groups, then one line per
simulated tick: AI tick, race tick, AI state, the 64-bit hash, the group hashes) and, beside it, ticks.txt (the
SSX3_TICK_LOG lines: each rider's position, speed and motion state at a frame end of each race tick).

The ticks are compared in order (the AI tick restarts at the countdown, so the line's position is the tick's
identity). Prints the first tick where the runs differ and the field groups that differ there (r2.vel: rider 2's
velocities; rand: the random streams; ...), with the ticks.txt lines of that race tick when both runs have them; or
that the runs are identical over N ticks. A run that stops early (a crash, a shorter route) is reported too.
--from-state S compares each run from its first tick in AI state S or later (4: the countdown); --ignore G,G...
leaves field groups out (and the totals). --realtime is --from-state 4 --ignore rand.bx: in real time the pad
script's frames meet the pre-race intro at other ticks (its length varies), and the presentation draws from the
main random stream (BXrand: crowds, particles, camera jitter) once per rendered frame, so those differ between two
real-time runs of one machine; the race itself must not (notes/online/DETERMINISM.md).
--all (round N1I, an online session's files) counts every differing tick instead of stopping at the first, and groups
them into runs of consecutive ticks: a client's file holds each tick's first run, so its predicted ticks that a
rollback later corrected differ from the server's (whose inputs are always confirmed) for at most the prediction's
depth, and must agree again after each run; the end of the race must agree.
--corrected (round N3I): an online client's file also holds a "c" line for each tick an online rollback
re-simulated (pc/net/statehash.cpp PcStateHashCorrected); it replaces the tick's first run, so the file then holds
the confirmed timeline, which must equal the server's tick for tick (rand.bx aside). Without it they are skipped.
Exit 0 identical, 1 different, 2 unreadable input.
"""
import sys
from pathlib import Path


def load(arg: str, corrected: bool = False):
    """-> (group names, [(ai tick, race tick, state, hash, [group hashes])], ticks.txt lines by race tick, path).
    A "c" line (an online client's re-simulated tick, round N3I) replaces the latest line of its AI tick when
    @corrected, else is skipped."""
    p = Path(arg)
    hp = p / "hashes.txt" if p.is_dir() else p
    if not hp.is_file():
        sys.exit(print(f"compare_runs: no hashes.txt at {arg}") or 2)
    names, rows = [], []
    for ln in hp.read_text(encoding="latin-1").splitlines():
        if ln.startswith("#"):
            if " then " in ln:
                names = ln.split(" then ", 1)[1].split()
            continue
        f = ln.split()
        if f and f[0] == "c":
            if corrected and len(f) >= 5:
                t = int(f[1])
                k = next((k for k in range(len(rows) - 1, max(-1, len(rows) - 4000), -1) if rows[k][0] == t), -1)
                if k >= 0:
                    rows[k] = (t, int(f[2]), int(f[3]), f[4], f[5:])
            continue
        if len(f) >= 4:
            rows.append((int(f[0]), int(f[1]), int(f[2]), f[3], f[4:]))
    ticks = {}
    tp = hp.parent / "ticks.txt"
    if tp.is_file():
        for ln in tp.read_text(encoding="latin-1").splitlines():
            ln = ln[7:] if ln.startswith("[tick] ") else ln         # findstr keeps the log's prefix
            f = ln.split()
            if len(f) > 2 and f[0] == "race" and f[1] == "tick":
                ticks.setdefault(int(f[2].rstrip(",")), ln)
    return names, rows, ticks, hp


def count_all(ra, rb, n, names, skip, same) -> int:
    """--all: every differing tick, as runs of consecutive ticks; the groups that differ; the last tick. -> exit code"""
    runs, groups, cur = [], {}, None
    for i in range(n):
        a, b = ra[i], rb[i]
        if same(a, b):
            cur = None
            continue
        if a[:3] != b[:3]:
            print(f"compare_runs --all: the tick sequences part at #{i + 1} (A: AI tick {a[0]}, race tick {a[1]}; "
                  f"B: AI tick {b[0]}, race tick {b[1]}): compared up to there")
            n = i
            break
        for k in range(max(len(a[4]), len(b[4]))):
            if k not in skip and (k >= len(a[4]) or k >= len(b[4]) or a[4][k] != b[4][k]):
                g = names[k] if k < len(names) else f"group {k}"
                groups[g] = groups.get(g, 0) + 1
        if cur is None:
            cur = [a[1], a[1], 0]
            runs.append(cur)
        cur[1] = a[1]
        cur[2] += 1
    bad = sum(r[2] for r in runs)
    last = ra[n - 1] if n else (0, 0)
    tail = "identical" if n and same(ra[n - 1], rb[n - 1]) else "DIFFERENT"
    print(f"compare_runs --all: {bad} of {n} ticks differ (to race tick {last[1]}), the last tick {tail}"
          + (f"; lengths {len(ra)} / {len(rb)}" if len(ra) != len(rb) else ""))
    if runs:
        lens = sorted(r[2] for r in runs)
        bins = [sum(1 for x in lens if lo <= x <= hi) for lo, hi in ((1, 1), (2, 4), (5, 8), (9, 15), (16, 10 ** 9))]
        print(f"  {len(runs)} runs of differing ticks, longest {lens[-1]}, median {lens[len(lens) // 2]}; "
              f"runs of 1 / 2-4 / 5-8 / 9-15 / 16+: {' / '.join(map(str, bins))}")
        print("  first runs (race ticks): " + ", ".join(f"{r[0]}-{r[1]}" for r in runs[:6])
              + f"; the last: {runs[-1][0]}-{runs[-1][1]}")
        top = sorted(groups.items(), key=lambda x: -x[1])
        print("  groups (ticks): " + ", ".join(f"{g} {c}" for g, c in top[:10]) + (" ..." if len(top) > 10 else ""))
    return 0 if not bad and len(ra) == len(rb) else 1


def main():
    import argparse
    ap = argparse.ArgumentParser(usage=__doc__.split("\n\n")[1])
    ap.add_argument("a")
    ap.add_argument("b")
    ap.add_argument("--from-state", type=int)
    ap.add_argument("--ignore", default="")
    ap.add_argument("--realtime", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--corrected", action="store_true")
    o = ap.parse_args()
    if o.realtime:
        o.from_state = 4 if o.from_state is None else o.from_state
        o.ignore = ",".join(x for x in (o.ignore, "rand.bx") if x)
    (na, ra, ta, pa), (nb, rb, tb, pb) = load(o.a, o.corrected), load(o.b, o.corrected)
    names = na or nb
    if na and nb and na != nb:
        print("compare_runs: the two files name different field groups (different builds?): comparing the totals")
    if o.from_state is not None:
        ra = ra[next((i for i, r in enumerate(ra) if r[2] >= o.from_state), len(ra)):]
        rb = rb[next((i for i, r in enumerate(rb) if r[2] >= o.from_state), len(rb)):]
    skip = {names.index(g) for g in o.ignore.split(",") if g in names}
    if o.ignore and not skip:
        sys.exit(print(f"compare_runs: --ignore {o.ignore}: no such field group") or 2)

    def same(a, b):
        if skip:
            return a[:3] == b[:3] and [x for k, x in enumerate(a[4]) if k not in skip] == \
                [x for k, x in enumerate(b[4]) if k not in skip]
        return a[:4] == b[:4] and a[4] == b[4]
    n = min(len(ra), len(rb))
    if o.all:
        sys.exit(count_all(ra, rb, n, names, skip, same))
    for i in range(n):
        a, b = ra[i], rb[i]
        if same(a, b):
            continue
        where = f"tick #{i + 1} (AI tick {a[0]}, race tick {a[1]}, AI state {a[2]})"
        if a[:3] != b[:3]:
            print(f"compare_runs: DIFFERENT at {where}: B is at AI tick {b[0]}, race tick {b[1]}, AI state {b[2]} "
                  "(the runs' tick sequences part: a state change or a dropped tick)")
        else:
            diff = [names[k] if k < len(names) else f"group {k}" for k in range(max(len(a[4]), len(b[4])))
                    if k not in skip and (k >= len(a[4]) or k >= len(b[4]) or a[4][k] != b[4][k])]
            print(f"compare_runs: DIFFERENT at {where}: hash {a[3]} vs {b[3]}; field groups: "
                  + (", ".join(diff[:12]) + (f" (+{len(diff) - 12})" if len(diff) > 12 else "") if diff else
                     "none named (the totals only)"))
        if a[1] in ta and a[1] in tb:
            print(f"  A: {ta[a[1]][:230]}\n  B: {tb[a[1]][:230]}")
        if i:
            p = ra[i - 1]
            print(f"  the last identical tick: #{i} (AI tick {p[0]}, race tick {p[1]})")
        sys.exit(1)
    if len(ra) != len(rb):
        short, longer = ("A", "B") if len(ra) < len(rb) else ("B", "A")
        last = (ra if len(ra) < len(rb) else rb)[-1] if n else None
        print(f"compare_runs: DIFFERENT: {short} ends after {n} ticks"
              + (f" (AI tick {last[0]}, race tick {last[1]})" if last else "")
              + f", {longer} goes on to {max(len(ra), len(rb))}; the {n} ticks both have are identical")
        sys.exit(1)
    last = ra[-1] if ra else (0, 0)
    print(f"compare_runs: identical: {n} ticks (to race tick {last[1]}), {len(names) - len(skip)} field groups each"
          + (f" (from AI state {o.from_state})" if o.from_state is not None else "")
          + (f" (ignored: {o.ignore})" if skip else "")
          + (f"; ticks.txt: {len(set(ta) & set(tb))} race ticks in both" if ta and tb else ""))


if __name__ == "__main__":
    main()
