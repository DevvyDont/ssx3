#!/usr/bin/env python3
"""input_stats.py: how often would rollback mispredict? Statistics of per-tick input recordings (round N0d).

    python3 tools/online/input_stats.py [FILE_OR_DIR ...] [--all-ticks] [--remotes 5] [--rtt 50,100,150]
    python3 tools/online/input_stats.py --selftest

Reads the recordings of pc/record/inputrecord.cpp (setting input_record = 1: a .ssxin file per race in the save
folder's input_records; the format is in that file's header comment). With no paths it reads every input_records
folder it finds: $SSX3_SAVE_DIR, ~/.local/share/ssx3, the play folder (tools/pc/paths.py PLAY), and the Windows
save folders under
/mnt/c/Users/*/AppData/Roaming/SSX3.

What it reports (notes/online/INPUT_STATS.md has the method; notes/online/DESIGN.md sections 4.1 / 4.4 the protocol):
- per-tick change rates: the fraction of ticks whose input differs from the previous tick's, with every value
  quantised as cInputSync sends it ((int)(value * 255), 8 bits) and at 7 and 6 bits, per group (buttons 0-13, the
  analog triggers 14-15, the sticks 16-23) and for the whole pad; also at 30 Hz (a sample every second tick, as the
  2003 online mode's numsamples = 2) and with a hysteresis band on the analog values (the sender keeps its last value
  until the stick moves a band away or back to rest: a sender-side rule, so the local rider uses it too);
- run lengths: how many ticks the whole input stays unchanged;
- the misprediction rate with N remote humans: under "repeat the last input" a remote rider's tick T is mispredicted
  exactly when its input at T differs from T-1, so a client rolls back at tick T when any of the N remote riders
  changed. Measured by playing N recordings (or one recording at N far-apart offsets) side by side, and as
  1 - prod(1 - p_i) with independent riders; also for a linear extrapolation of the sticks (simulated exactly: a
  prediction made D ticks ahead stands until a confirmed frame differs);
- the rollback depth at each RTT: D = ceil(RTT / tick) + 1 tick of lead margin (DESIGN section 4.1: clients run ahead by
  their one-way latency plus a margin; frame T reaches them one more one-way later), and the re-simulated ticks and
  CPU time per second it costs, with DESIGN section 2's measured step (0.24 ms real time) and restore (~0.9 ms) costs.
Only the ticks of the race itself count by default (AI state free ride or race, the rider not past the finish line).
"""
import argparse
import glob
import math
import os
import random
import struct
import sys
import tempfile
from array import array

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pc"))
from paths import PLAY  # noqa: E402  (tools/pc/paths.py)

TICK_HZ = 59.94
TICK_MS = 1000.0 / TICK_HZ
VALUES = 24
GROUPS = {"buttons": range(0, 14), "triggers": range(14, 16), "sticks": range(16, 24)}
ANALOG = list(range(14, 24))
HEADER = struct.Struct("<8sHHBBBBiiiiiiI16s4x")
RECORD = struct.Struct("<IiBBBBI")
MAGIC = b"SSX3INP1"
AIS = {2: "free ride", 3: "pre-race", 4: "countdown", 5: "race", 6: "end of race"}
LOCATIONS = ["ARA1", "BRA2", "CRA3", "DRA4", "ERA5", "ASS1", "DSS2", "ESS3", "ABA1", "CBA2", "EBA3", "BHP1", "CHP2",
             "EHP3", "ABC1", "DBC2", "EBC3", "HUBA", "HUBB", "HUBC", "HUBD", "HUBE", "DBG"]
EVENTS = ["Race", "Slope Style", "Half Pipe", "Big Air", "Rival Time", "Rival Points", "Time Peak 1", "Time Peak 2",
          "Time Peak 3", "Points Peak 1", "Points Peak 2", "Points Peak 3", "Free Ride", "Mission"]
STEP_MS = 0.24          # DESIGN section 2: one simulation step in real time (0.17 ms warm, 0.37 the first after a
#                         restore)
RESTORE_MS = 0.9        # DESIGN section 2: a high-water restore 0.80-0.96 ms (the page journal's is expected lower)
MAX_DEPTH = 15          # DESIGN section 4.1: prediction capped at 15 ticks


# ---- reading -------------------------------------------------------------------------------------------------------

class Recording:
    """One .ssxin file: its header and, per player, the ticks [(ai tick, race tick, state, flags, values)]."""

    def __init__(self, path):
        self.path = path
        data = open(path, "rb").read()
        if len(data) < HEADER.size or data[:8] != MAGIC:
            raise ValueError(f"{path}: not an input recording")
        (_, self.version, hsize, self.players, nvals, self.flags, _, self.location, self.event, self.mode, self.gpath,
         self.humans, self.first_tick, self.time, build) = HEADER.unpack_from(data)
        if self.version != 1 or nvals != VALUES:
            raise ValueError(f"{path}: version {self.version}, {nvals} values: unknown")
        self.build = build.split(b"\0")[0].decode("latin-1")
        self.scripted = bool(self.flags & 1)
        self.ticks = {}
        prev = {}
        pos = hsize
        while pos + RECORD.size <= len(data):
            ai, race, player, state, rflags, _, mask = RECORD.unpack_from(data, pos)
            pos += RECORD.size
            n = bin(mask).count("1")
            if pos + 4 * n > len(data):
                break                                   # a record cut short (the game stopped mid-write)
            vals = list(prev.get(player, [0.0] * VALUES))
            changed = struct.unpack_from(f"<{n}f", data, pos)
            pos += 4 * n
            j = 0
            for k in range(VALUES):
                if mask >> k & 1:
                    vals[k] = changed[j]
                    j += 1
            prev[player] = vals
            self.ticks.setdefault(player, []).append((ai, race, state, rflags, tuple(vals)))

    def name(self):
        loc = LOCATIONS[self.location] if 0 <= self.location < len(LOCATIONS) else str(self.location)
        ev = EVENTS[self.event] if 0 <= self.event < len(EVENTS) else str(self.event)
        return f"{os.path.basename(self.path)} ({loc}, {ev}, {'bot: scripted pad' if self.scripted else 'human'})"

    def streams(self, all_ticks=False, race_ticks=None):
        """Per player: the runs of consecutive ticks to analyse -> [[values per tick], ...]. A run ends where the AI
        tick does not follow on (a restart); by default only the race's own ticks count; @p race_ticks (lo, hi): only
        the ticks whose race clock is in lo..hi."""
        out = []
        for player in sorted(self.ticks):
            runs, cur, last = [], [], None
            for ai, race, state, rflags, vals in self.ticks[player]:
                keep = all_ticks or (state in (2, 5) and not rflags & 1)
                if race_ticks and not race_ticks[0] <= race <= race_ticks[1]:
                    keep = False
                if not keep or (last is not None and ai != last + 1):
                    if cur:
                        runs.append(cur)
                    cur = []
                if keep:
                    cur.append(vals)
                last = ai
            if cur:
                runs.append(cur)
            out.append([r for r in runs if len(r) > 1])
        return out


def find_files(paths):
    """The .ssxin files under @p paths (files or folders), or under the default folders when none are given."""
    if not paths:
        paths = [os.path.join(d, "input_records") for d in
                 ([os.environ["SSX3_SAVE_DIR"]] if os.environ.get("SSX3_SAVE_DIR") else [])
                 + [os.path.expanduser("~/.local/share/ssx3"), str(PLAY)]
                 + glob.glob("/mnt/c/Users/*/AppData/Roaming/SSX3")]
    files = []
    for p in paths:
        if os.path.isdir(p):
            files += sorted(glob.glob(os.path.join(p, "**", "*.ssxin"), recursive=True))
        elif os.path.isfile(p):
            files.append(p)
    return files


# ---- transforms ----------------------------------------------------------------------------------------------------

def quantise(run, bits):
    """@p run with every value as cInputSync would send it at @p bits: (int)(value * (2^bits - 1)), the product
    rounded to float32 first as the game computes it. bits None: the raw floats."""
    if bits is None:
        return [tuple(v) for v in run]
    scale = float((1 << bits) - 1)
    flat = array("f", [v * scale for vals in run for v in vals]).tolist()
    return [tuple(int(x) for x in flat[i:i + VALUES]) for i in range(0, len(flat), VALUES)]


def hysteresis(run_q, band, top):
    """The sender-side band: an analog value is sent anew only when it moved @p band steps or more from the value
    sent last, or reached rest (0) or full deflection (@p top); buttons as they are."""
    out, sent = [], None
    for vals in run_q:
        if sent is None:
            sent = list(vals)
        else:
            for k in ANALOG:
                v = vals[k]
                if v != sent[k] and (v == 0 or v == top or abs(v - sent[k]) >= band):
                    sent[k] = v
            for k in range(VALUES):
                if k not in ANALOG:
                    sent[k] = vals[k]
        out.append(tuple(sent))
    return out


def at_30hz(run_q):
    """Sampling every second tick (the 2003 game's numsamples = 2): each sample is held for two ticks."""
    return [run_q[i - (i & 1)] for i in range(len(run_q))]


# ---- statistics ----------------------------------------------------------------------------------------------------

def changes(run_q, idx=None):
    """Per tick (from the second): 1 where the values @p idx (all when None) differ from the tick before."""
    if idx is None:
        return [int(run_q[i] != run_q[i - 1]) for i in range(1, len(run_q))]
    return [int(any(run_q[i][k] != run_q[i - 1][k] for k in idx)) for i in range(1, len(run_q))]


def run_lengths(run_q):
    """The lengths (ticks) of the stretches over which the whole input stays the same."""
    out, n = [], 1
    for i in range(1, len(run_q)):
        if run_q[i] == run_q[i - 1]:
            n += 1
        else:
            out.append(n)
            n = 1
    out.append(n)
    return out


def pct(xs, p):
    """The @p p-th percentile of @p xs (nearest rank)."""
    s = sorted(xs)
    return s[min(len(s) - 1, max(0, int(math.ceil(p / 100.0 * len(s))) - 1))] if s else 0


def predict_extrapolate(hist, horizon, top):
    """A linear extrapolation of the analog values @p horizon ticks past the last confirmed sample; buttons repeat."""
    last = hist[-1]
    if len(hist) < 2:
        return last
    prev = hist[-2]
    out = list(last)
    for k in ANALOG:
        out[k] = min(top, max(0, last[k] + horizon * (last[k] - prev[k])))
    return tuple(out)


def simulate(run_q, depth, predictor, top):
    """A rollback client's view of one remote rider: confirmed frames arrive one per tick, @p depth ticks behind the
    client; each tick the client predicts the new tick from the confirmed frames, and a confirmed frame that differs
    from the prediction the client used re-predicts every tick after it. -> per frame, 1 where it mispredicted."""
    if predictor is None:                               # repeat the last input: a change against the tick before
        return changes(run_q)
    pred = {}
    out = []
    for t in range(1, len(run_q)):                      # frame t arrives; frames < t are confirmed
        for u in range(t, t + depth + 1):               # ticks the client has simulated (or now simulates)
            if u not in pred and u < len(run_q):
                pred[u] = predictor(run_q[:t], u - t + 1, top)
        miss = pred.pop(t, run_q[t]) != run_q[t]
        out.append(int(miss))
        if miss:                                        # roll back: every later tick is predicted again from t
            for u in list(pred):
                pred[u] = predictor(run_q[:t + 1], u - t, top)
    return out


def union_rate(seqs):
    """The fraction of ticks on which any of the 0/1 sequences @p seqs is 1 (they are cut to the shortest)."""
    n = min(len(s) for s in seqs)
    return sum(1 for i in range(n) if any(s[i] for s in seqs)) / n if n else 0.0


def remote_mix(seqs, remotes):
    """@p remotes per-tick 0/1 sequences side by side: the recordings' own, or, with fewer recordings than remotes,
    each recording at far-apart offsets (circular shifts by len / remotes)."""
    pool = [s for s in seqs if s]
    if not pool:
        return []
    if len(pool) >= remotes:
        return pool[:remotes]
    joined = [x for s in pool for x in s]
    n = len(joined)
    return [joined[(i * n) // remotes:] + joined[:(i * n) // remotes] for i in range(remotes)]


def depth_for(rtt_ms, margin=1):
    """The rollback depth at @p rtt_ms: ceil(RTT / tick) + @p margin ticks, at most MAX_DEPTH."""
    return min(MAX_DEPTH, int(math.ceil(rtt_ms / TICK_MS)) + margin)


# ---- the report ----------------------------------------------------------------------------------------------------

def analyse(recs, all_ticks, remotes, rtts, out=print, race_ticks=None):
    """Prints the statistics of the recordings @p recs (@p race_ticks: Recording.streams)."""
    runs = [r for rec in recs for player_runs in rec.streams(all_ticks, race_ticks) for r in player_runs]
    ticks = sum(len(r) for r in runs)
    bots = sum(1 for rec in recs if rec.scripted)
    out(f"input_stats: {len(recs)} recording(s) ({bots} scripted: bot input, {len(recs) - bots} human), "
        f"{len(runs)} run(s), {ticks} ticks ({ticks / TICK_HZ:.0f} s) "
        f"{'(every tick)' if all_ticks else '(race ticks only)'}")
    for rec in recs:
        n = sum(len(r) for pr in rec.streams(all_ticks, race_ticks) for r in pr)
        out(f"  {rec.name()}: {rec.players} player(s), {n} ticks, build {rec.build}")
    if ticks < 2:
        out("input_stats: no ticks to analyse")
        return
    variants = [("raw float", None), ("8 bits", 8), ("7 bits", 7), ("6 bits", 6)]
    qruns = {b: [quantise(r, b) for r in runs] for _, b in variants}
    out("")
    out("Per-tick change rate (% of ticks whose input differs from the tick before):")
    out(f"  {'':22} {'all':>7} {'buttons':>8} {'triggers':>9} {'sticks':>7}   changes/s")
    rows = [(name, qruns[b]) for name, b in variants]
    rows += [("7 bits, 30 Hz", [at_30hz(r) for r in qruns[7]])]
    for band in (2, 4):
        rows += [(f"7 bits, band {band}", [hysteresis(r, band, 127) for r in qruns[7]])]
    rows += [("6 bits, band 2", [hysteresis(r, 2, 63) for r in qruns[6]])]
    rate = {}
    for name, rq in rows:
        cols = []
        for idx in [None] + [list(g) for g in GROUPS.values()]:
            seq = [x for r in rq for x in changes(r, idx)]
            cols.append(100.0 * sum(seq) / len(seq))
        rate[name] = cols[0] / 100.0
        out(f"  {name:22} {cols[0]:6.1f}% {cols[1]:7.1f}% {cols[2]:8.1f}% {cols[3]:6.1f}%   "
            f"{cols[0] * TICK_HZ / 100:6.1f}")
    out("")
    out("Run lengths of unchanged input (ticks):")
    out(f"  {'':22} {'mean':>6} {'p10':>5} {'p50':>5} {'p90':>5} {'max':>6}   1 | 2-3 | 4-7 | 8-15 | 16-63 | 64+")
    for name, rq in [rows[1], rows[2], rows[3], rows[5]]:
        rl = [x for r in rq for x in run_lengths(r)]
        hist = [sum(1 for x in rl if lo <= x <= hi) for lo, hi in ((1, 1), (2, 3), (4, 7), (8, 15), (16, 63),
                                                                       (64, 1 << 30))]
        tot = len(rl)
        out(f"  {name:22} {sum(rl) / tot:6.1f} {pct(rl, 10):5d} {pct(rl, 50):5d} {pct(rl, 90):5d} {max(rl):6d}   "
            + " | ".join(f"{100.0 * h / tot:.0f}%" for h in hist))
    out("")
    out(f"Mispredictions with {remotes} remote humans (a rollback at a tick = any remote rider's input changed):")
    out(f"  {'':22} {'per rider':>9} {'any of ' + str(remotes):>10} {'indep.':>7} {'rollbacks/s':>12}")
    mix = {}
    for name, rq in [rows[1], rows[2], rows[3], rows[5], rows[6]]:
        seqs = [changes(r) for r in rq]
        m = remote_mix(seqs, remotes)
        p = rate[name]
        u = union_rate(m) if m else 0.0
        mix[name] = u
        out(f"  {name:22} {100 * p:8.1f}% {100 * u:9.1f}% {100 * (1 - (1 - p) ** remotes):6.1f}% {u * TICK_HZ:12.1f}")
    out("")
    out("Rollback depth and cost per RTT (depth D = ceil(RTT / 16.7 ms) + 1; cost per rollback = restore "
        f"{RESTORE_MS} ms + D x {STEP_MS} ms):")
    out(f"  {'':22} " + " ".join(f"{str(r) + ' ms: D, re-sim/s, ms/s':>28}" for r in rtts))
    for name in ("8 bits", "7 bits", "7 bits, band 2", "7 bits, band 4"):
        u = mix[name]
        cells = []
        for r in rtts:
            d = depth_for(r)
            per_s = u * TICK_HZ
            cells.append(f"{d:>9d} {per_s * d:8.0f} {per_s * (RESTORE_MS + d * STEP_MS):8.1f}")
        out(f"  {name:22} " + " ".join(f"{c:>28}" for c in cells))
    out("")
    out("Predictors at 7 bits, per rider (simulated; repeat-last does not depend on the depth):")
    for r in rtts:
        d = depth_for(r)
        rep = [x for rq in qruns[7] for x in simulate(rq, d, None, 127)]
        ext = [x for rq in qruns[7] for x in simulate(rq, d, predict_extrapolate, 127)]
        out(f"  RTT {r:3d} ms (D {d:2d}): repeat last {100.0 * sum(rep) / len(rep):5.1f}%, "
            f"extrapolate sticks {100.0 * sum(ext) / len(ext):5.1f}% of frames mispredicted")


# ---- the self-test (synthetic data) ------------------------------------------------------------------------------

def write_recording(path, players_ticks, flags=1, location=0, event=0):
    """Writes a .ssxin file in pc/record/inputrecord.cpp's format: @p players_ticks[player] = [(ai, race, state,
    rflags, values)] (the records interleaved by tick, as the game writes them)."""
    with open(path, "wb") as f:
        f.write(HEADER.pack(MAGIC, 1, HEADER.size, len(players_ticks), VALUES, flags, 0, location, event, 0, 1,
                            len(players_ticks), players_ticks[0][0][0] if players_ticks[0] else 0, 0, b"selftest"))
        prev = [[0.0] * VALUES for _ in players_ticks]
        for i in range(max(len(t) for t in players_ticks)):
            for p, ticks in enumerate(players_ticks):
                if i >= len(ticks):
                    continue
                ai, race, state, rflags, vals = ticks[i]
                vals32 = array("f", vals).tolist()
                mask = sum(1 << k for k in range(VALUES) if vals32[k] != prev[p][k])
                f.write(RECORD.pack(ai, race, p, state, rflags, 0, mask))
                f.write(struct.pack(f"<{bin(mask).count('1')}f", *[vals32[k] for k in range(VALUES) if mask >> k & 1]))
                prev[p] = vals32


def selftest():
    """Synthetic recordings with known answers: the format round trip, change rates, run lengths, quantisation,
    the 30 Hz and band transforms, the rollback simulator and the N-rider union. -> 0 when every check holds."""
    fails = []

    def check(what, got, want, tol=0.0):
        ok = abs(got - want) <= tol if isinstance(want, float) else got == want
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got!r}" + ("" if ok else f" (want {want!r})"))
        if not ok:
            fails.append(what)

    print("input_stats self-test (synthetic data)")
    n = 3000
    zero = [0.0] * VALUES
    # 1. a button toggled every 10 ticks, a stick ramping 0 -> 1 over the run, the rest at rest
    ticks = []
    for t in range(n):
        v = list(zero)
        v[10] = 1.0 if (t // 10) % 2 else 0.0
        v[21] = t / (n - 1)
        ticks.append((1000 + t, t, 5, 1 if t >= n - 100 else 0, v))
    tmp = tempfile.mkdtemp(prefix="input_stats_")
    path = os.path.join(tmp, "synthetic.ssxin")
    write_recording(path, [ticks])
    rec = Recording(path)
    check("round trip: ticks read", len(rec.ticks[0]), n)
    check("round trip: values", all(abs(a - b) < 1e-6 for x, y in zip(rec.ticks[0], ticks) for a, b in zip(x[4], y[4])),
          True)
    runs = rec.streams()[0]
    check("finished ticks dropped", sum(len(r) for r in runs), n - 100)
    q8 = quantise(runs[0], 8)
    check("button change rate", sum(changes(q8, [10])) / (len(q8) - 1), 1 / 10.0, 0.002)
    want = sum(1 for t in range(1, n - 100) if int((t / (n - 1)) * 255) != int(((t - 1) / (n - 1)) * 255))
    check("8-bit stick ramp changes", sum(changes(q8, [21])), want)
    check("6-bit ramp changes fewer than 8-bit", sum(changes(quantise(runs[0], 6), [21])) < want, True)
    check("quantise 0.6 at 8 bits (float32 product)", quantise([[0.6] + zero[1:]], 8)[0][0], 153)
    rl = run_lengths(quantise([[0.0] * VALUES] * 5 + [[1.0] * VALUES] * 3, 8))
    check("run lengths", rl, [5, 3])
    h = hysteresis([(0,) * 14 + (0, 0) + (0,) * 5 + (v,) + (0,) * 2 for v in (10, 11, 12, 13, 14, 0)], 4, 127)
    check("band 4 holds small moves, releases at rest", [x[21] for x in h], [10, 10, 10, 10, 14, 0])
    check("30 Hz holds odd ticks", at_30hz([(1,), (2,), (3,), (4,)]), [(1,), (1,), (3,), (3,)])
    # 2. the simulator: repeat-last equals the change rate; extrapolation is exact on a linear ramp
    ramp = [tuple([0] * 21 + [min(127, t)] + [0] * 2) for t in range(200)]
    check("repeat last on a ramp mispredicts every rising tick", sum(simulate(ramp, 7, None, 127)), 127)
    check("extrapolation on a ramp: only its start (the top clamps)", sum(simulate(ramp, 7, predict_extrapolate, 127)),
          1)
    # 3. N independent riders: the union of N Bernoulli(p) streams is 1 - (1 - p)^N
    rng = random.Random(3)
    p, riders = 0.05, 5
    seqs = [[int(rng.random() < p) for _ in range(200000)] for _ in range(riders)]
    check("union of 5 riders at 5%", union_rate(seqs), 1 - (1 - p) ** riders, 0.004)
    check("one recording at 5 offsets", len(remote_mix([seqs[0]], 5)), 5)
    check("depth at 50 / 100 / 150 ms", [depth_for(r) for r in (50, 100, 150)], [4, 7, 10])
    # 4. the report runs end to end on two synthetic players (a split-screen file)
    lines = []
    write_recording(path, [ticks, [(a, r, s, f, [1.0 - x for x in v]) for a, r, s, f, v in ticks]])
    analyse([Recording(path)], False, 5, [50, 100, 150], out=lines.append)
    check("report on a 2-player file", any("Mispredictions with 5" in ln for ln in lines), True)
    os.remove(path)
    os.rmdir(tmp)
    print(f"input_stats self-test: {'FAILED: ' + ', '.join(fails) if fails else 'all checks passed'}")
    return 1 if fails else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("paths", nargs="*", help=".ssxin files or folders (default: the save folders' input_records)")
    ap.add_argument("--all-ticks", action="store_true", help="every recorded tick, not just the race's own")
    ap.add_argument("--remotes", type=int, default=5, help="remote humans per client (default 5)")
    ap.add_argument("--rtt", default="50,100,150", help="round-trip times in ms (default 50,100,150)")
    ap.add_argument("--humans-only", action="store_true", help="leave out scripted (bot) recordings")
    ap.add_argument("--race-ticks", help="LO-HI: only the ticks whose race clock is in LO..HI")
    ap.add_argument("--selftest", action="store_true", help="check the tool on synthetic recordings")
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    files = find_files(a.paths)
    recs = []
    for f in files:
        try:
            rec = Recording(f)
        except (OSError, ValueError, struct.error) as e:
            print(f"input_stats: skipped {f}: {e}", file=sys.stderr)
            continue
        if not (a.humans_only and rec.scripted):
            recs.append(rec)
    if not recs:
        print("input_stats: no recordings (input_record = 1 writes them to the save folder's input_records)")
        return 1
    rt = tuple(int(x) for x in a.race_ticks.split("-")) if a.race_ticks else None
    analyse(recs, a.all_ticks, a.remotes, [int(x) for x in a.rtt.split(",")], race_ticks=rt)
    return 0


if __name__ == "__main__":
    sys.exit(main())
