#!/usr/bin/env python3
"""Round SM's test of online smoothing (pc/net/smooth.cpp; notes/online/PLAYTEST.md, "Remote riders under input spam").

A remote rider's inputs reach a client a few ticks late; held-last prediction then mispredicts whenever they change,
and each correction moves the drawn rider. This runs one input pattern for that rider three ways and compares the
pictures: the truth (an offline, lockstep run of the same inputs: nothing predicted), and an online client watching
it through a Linux race server whose input bot plays the pattern (SSX3_NET_BOT_PAD), with the transport's added
round trip (SSX3_NET_SIM on the client). Two game processes at most (the server and the client).

    python3 tools/online/smooth_test.py pads OUT                      # the patterns' pad scripts (OUT/pads/)
    python3 tools/online/smooth_test.py run EXE OUT PATTERN --truth    # the offline truth (lockstep)
    python3 tools/online/smooth_test.py run EXE OUT PATTERN --rtt 35   # a server and a client (real time)
    python3 tools/online/smooth_test.py metrics TRUTH RUN [--json F]   # a run's pictures against the truth

EXE: a Linux host build (tools/pc/host_build.py). OUT: a folder per run (created). Each run writes trace.bin
(SSX3_NET_SMOOTH_TRACE: per rendered race tick and rider, the root and the bones as simulated and as drawn),
hashes.txt (the state hashes: the server's for an online run, so compare_runs.py --realtime TRUTH RUN checks the
race is the truth's), the logs, and run.json. --env K=V adds to the client's (or the truth's) environment, e.g.
SSX3_NET_SMOOTH=0 for no smoothing. The ISO's path: SSX3_ISO, else the workspace's tools/.harness/iso_path.

The patterns (slot 1, Snow Jam's race from the descriptor below; slot 0, this client, rides straight): carveF, the
left stick alternating full left / full right at F Hz on the ground; spinF[pP], a jump (Cross 892-906, a 193-tick
trick air) and spin taps (D-pad right) at F Hz, each held P ticks (default 1); mixed, carves at 6 Hz, the jump with
10 Hz taps, carves after the landing; hold, the jump with the spin held. Step 0's measurements (PLAYTEST.md): taps
of one tick at 6-15 Hz spin 1,560-1,620 degrees in that air, holding it 974.

metrics: per picture of rider 1 (the remote one) in the window, the drawn root (its spin pivot, the hips' point in
RiderRoot) against the truth's at the same race tick: the position error (units) and the angle error (degrees), mean /
p99 / max; the root's smoothness over consecutive pictures, the 2nd and 3rd differences of its position (units per
tick^2, ^3) and of its rotation (the change of its angular velocity, degrees per tick^2, ^3), mean / p99, with the
truth's own; the same errors for the client's simulated (predicted, undrawn) root, which measures how much the network
mispredicted in that run (runs differ: compare the drawn error with it); each bone's angle error (world) against the
truth's, the mean over bones, mean / p99; the local rider's largest drawn offset (should stay 0 with no contacts); the
corrections (C lines are not traced: the count of pictures drawn with an offset instead).
"""
import argparse
import json
import math
import os
import struct
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
DESCRIPTOR = """ssx3race 1
location 0
path 2
mode 0
event 0
difficulty 0
race_time 0
bam 1
humans 2
mission 0
ai 4
riders 6
gates 0 1 2 3 4 5
players 0 1 2 3 4 5
seed 0x00000001
intro 1
rider_streams 1
slot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 000000000000000000000000
slot 1 ctrl 1 char 0 cheat 0 map 0 flags 0x03 camera 0 aux 0 name 000000000000000000000000
slot 2 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 000000000000000000000000
slot 3 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 000000000000000000000000
slot 4 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 000000000000000000000000
slot 5 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 000000000000000000000000
"""
JUMP = (892, 906)           # Cross held, released at the kicker's lip: CS_Spin 906 .. 1099
AIR = (906, 1100)
GROUND = [(450, 880), (1110, 1290)]
STOP = 1300                 # the race tick a run stops at
WINDOWS = {"carve": (450, 1290), "spin": (900, 1130), "hold": (900, 1130), "mixed": (450, 1290)}

# ---- the patterns --------------------------------------------------------------------------------------------------


def toggles(t0, t1, hz):
    """Ticks t0 <= t < t1 at which a stick alternating at @hz switches (twice a period)."""
    out, k = [], 0
    while True:
        t = t0 + round(k * 30.0 / hz)
        if t >= t1:
            return out
        out.append(t)
        k += 1


def carves(lines, t0, t1, hz):
    for i, t in enumerate(toggles(t0, t1, hz)):
        lines.append((t, "20=1 21=0 22=0" if i % 2 == 0 else "20=0 21=1 22=0"))
    lines.append((t1, "20=0 21=0 22=1"))


def taps(lines, t0, t1, hz, press):
    k = 0
    while True:
        t = t0 + round(k * 60.0 / hz)
        if t >= t1:
            return
        lines.append((t, "4=1"))
        lines.append((t + press, "4=0"))
        k += 1


def pattern(name):
    """Slot 1's pad script (pc/net/race's format, "tick slot k=v ...") for pattern @name."""
    lines = [(0, "22=1")]
    if name.startswith("carve"):
        hz = float(name[5:])
        for a, b in GROUND:
            carves(lines, a, b, hz)
    elif name.startswith("spin") or name in ("hold", "mixed"):
        if name == "mixed":
            carves(lines, GROUND[0][0], 860, 6.0)
        lines += [(JUMP[0], "10=1"), (JUMP[1], "10=0")]
        if name == "hold":
            lines += [(910, "4=1"), (1092, "4=0")]
        else:
            spec = name[4:] if name.startswith("spin") else "10"
            hz, press = (spec.split("p") + ["1"])[:2]
            taps(lines, 910, 1090, float(hz), int(press))
        if name == "mixed":
            carves(lines, GROUND[1][0], GROUND[1][1], 6.0)
    elif name != "straight":
        raise SystemExit(f"unknown pattern {name}")
    lines.sort(key=lambda x: x[0])
    return "".join(f"{t} 1 {kv}\n" for t, kv in lines)


def kind(name):
    for k in WINDOWS:
        if name.startswith(k):
            return k
    return "carve"

# ---- the runs ------------------------------------------------------------------------------------------------------


def iso_path():
    if os.environ.get("SSX3_ISO"):
        return os.environ["SSX3_ISO"]
    ws = Path(os.environ.get("SSX3_WS", HERE.parents[2]))
    return (ws / "tools/.harness/iso_path").read_text().splitlines()[0].strip()


def base_env(out, name):
    d = out / name
    (d / "save").mkdir(parents=True, exist_ok=True)
    return {"HOME": os.environ.get("HOME", "/tmp"), "PATH": os.environ.get("PATH", "/usr/bin:/bin"),
            "SSX3_ISO": iso_path(), "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null", "SSX3_GFX": "null",
            "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0", "SSX3_SAVE_DIR": str(d / "save"),
            "SSX3_SETTINGS": str(d / "save/settings.ini"), "SSX3_CTL": str(d / "ctl"), "SSX3_TICK_LOG": "20",
            "SSX3_STATE_HASH": "1", "SSX3_STATE_HASH_FILE": str(d / "hashes.txt")}


def start(exe, out, name, env, timeout):
    d = out / name
    err = open(d / "err.log", "w")
    p = subprocess.Popen(["timeout", str(timeout), exe], env=env, stdout=subprocess.DEVNULL, stderr=err, cwd=d)
    return p, d


def reached(d, tick):
    try:
        with open(d / "err.log", errors="replace") as f:
            return any(line.startswith("[tick] race tick ") and int(line.split()[3].rstrip(",")) >= tick
                       for line in f)
    except (OSError, ValueError, IndexError):
        return False


def run(args):
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / "race.txt").write_text(DESCRIPTOR)
    (out / "local.txt").write_text("0 0 22=1\n")
    (out / "remote.txt").write_text(pattern(args.pattern))
    extra = dict(kv.split("=", 1) for kv in args.env)
    procs = []
    if args.truth:
        env = base_env(out, "truth")
        env.update(SSX3_LOCKSTEP="1", SSX3_RACE=str(out / "race.txt"), SSX3_RACE_SLOT="0", SSX3_RACE_EXIT="1",
                   SSX3_RACE_RESULTS="0", SSX3_LOCAL_PAD=str(out / "local.txt"),
                   SSX3_REMOTE_PAD=str(out / "remote.txt"), SSX3_NET_SMOOTH_TRACE=str(out / "truth/trace.bin"),
                   SSX3_NET_SMOOTH_TRACE_BONES="0x3")
        env.update(extra)
        procs.append(start(args.exe, out, "truth", env, args.timeout))
        watch = procs[0][1]
    else:
        port = args.port or 7800 + os.getpid() % 1000
        senv = base_env(out, "server")
        senv.update(SSX3_SERVER=f"127.0.0.1:{port}", SSX3_RACE=str(out / "race.txt"), SSX3_DEDICATED="1",
                    SSX3_NET_LOAD_WAIT=str(args.load_wait), SSX3_NET_BOT_PAD=str(out / "remote.txt"),
                    SSX3_NET_LOG="600")
        procs.append(start(args.exe, out, "server", senv, args.timeout))
        time.sleep(1.0)
        cenv = base_env(out, "client")
        cenv.update(SSX3_CONNECT=f"127.0.0.1:{port}", SSX3_NET_SLOT="0", SSX3_NET_PAD=str(out / "local.txt"),
                    SSX3_NET_SMOOTH_TRACE=str(out / "client/trace.bin"), SSX3_NET_SMOOTH_TRACE_BONES="0x3",
                    SSX3_NET_SMOOTH_LOG=str(out / "client/smooth.log"), SSX3_NET_LOG="600")
        if args.rtt:
            cenv["SSX3_NET_SIM"] = f"lat={args.rtt},jit={args.jit}"
        cenv.update(extra)
        procs.append(start(args.exe, out, "client", cenv, args.timeout))
        watch = procs[1][1]
    t0 = time.time()
    while time.time() - t0 < args.timeout and all(p.poll() is None for p, _ in procs):
        if reached(watch, args.stop):
            break
        time.sleep(0.5)
    for p, d in procs:
        if p.poll() is None:
            (d / "ctl").write_text("exit\n")
    for p, d in procs:
        try:
            p.wait(timeout=20)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
    ok = reached(watch, args.stop)
    info = {"pattern": args.pattern, "truth": args.truth, "rtt": args.rtt, "jit": args.jit, "env": extra,
            "exe": args.exe, "reached": ok, "codes": [p.returncode for p, _ in procs]}
    (out / "run.json").write_text(json.dumps(info, indent=1))
    print(f"{out}: {'reached' if ok else 'DID NOT REACH'} race tick {args.stop}; exit codes {info['codes']}")
    return 0 if ok else 1

# ---- the trace -----------------------------------------------------------------------------------------------------


HEAD = struct.Struct("<4s8i32f")
BONE = struct.Struct("<14f")


def read_trace(path, riders):
    """{rider: {tick: record}} (a tick's last picture), records as dicts; bones: [(sp, sq, dp, dq)]."""
    data = Path(path).read_bytes()
    out = {}
    off = 0
    while off + HEAD.size <= len(data):
        f = HEAD.unpack_from(data, off)
        off += HEAD.size
        if f[0] != b"SMT1":
            raise SystemExit(f"{path}: a bad record at byte {off - HEAD.size}")
        tick, rid, frame, flags, control, motion, spin, nb = f[1:9]
        v = f[9:]
        bones = []
        keep = rid in riders
        for _ in range(nb):
            if keep:
                b = BONE.unpack_from(data, off)
                bones.append((b[0:3], b[3:7], b[7:10], b[10:14]))
            off += BONE.size
        if keep:
            out.setdefault(rid, {})[tick] = dict(
                tick=tick, frame=frame, flags=flags, control=control, motion=motion, spinState=spin,
                simC=v[0:3], simQ=v[3:7], drawC=v[7:10], drawQ=v[10:14], pos=v[14:17], drawPos=v[17:20],
                totalSpin=v[28], bones=bones)
    return out

# ---- the metrics ---------------------------------------------------------------------------------------------------


def qmul(a, b):
    return (a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1],
            a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
            a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3],
            a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2])


def qconj(a):
    return (-a[0], -a[1], -a[2], a[3])


def qlog(q):
    s = math.sqrt(q[0] ** 2 + q[1] ** 2 + q[2] ** 2)
    w, sign = (q[3], 1.0) if q[3] >= 0 else (-q[3], -1.0)
    k = 2.0 if s < 1e-9 else 2.0 * math.atan2(s, w) / s
    return tuple(c * k * sign for c in q[:3])


def qangle(a, b):
    """The angle between rotations @a and @b, degrees."""
    d = abs(sum(x * y for x, y in zip(a, b)))
    return math.degrees(2.0 * math.acos(min(1.0, d)))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def norm(a):
    return math.sqrt(sum(x * x for x in a))


def stats(xs):
    if not xs:
        return {"mean": 0.0, "p99": 0.0, "max": 0.0, "n": 0}
    s = sorted(xs)
    return {"mean": sum(s) / len(s), "p99": s[min(len(s) - 1, int(0.99 * len(s)))], "max": s[-1], "n": len(s)}


def series(recs, ticks, field_c, field_q):
    """The root's 2nd / 3rd differences over runs of consecutive ticks: position (units), rotation (degrees)."""
    a2, a3, r2, r3 = [], [], [], []
    for i in range(len(ticks) - 3):
        t = ticks[i:i + 4]
        if t[3] - t[0] != 3:
            continue
        p = [recs[k][field_c] for k in t]
        q = [recs[k][field_q] for k in t]
        v = [sub(p[j + 1], p[j]) for j in range(3)]
        acc = [sub(v[j + 1], v[j]) for j in range(2)]
        a2.append(norm(acc[0]))
        a3.append(norm(sub(acc[1], acc[0])))
        w = [qlog(qmul(q[j + 1], qconj(q[j]))) for j in range(3)]
        wa = [sub(w[j + 1], w[j]) for j in range(2)]
        r2.append(math.degrees(norm(wa[0])))
        r3.append(math.degrees(norm(sub(wa[1], wa[0]))))
    return a2, a3, r2, r3


def metrics(args):
    truth = read_trace(Path(args.truth) / "truth/trace.bin", {0, 1})
    run_dir = Path(args.run)
    client = read_trace(run_dir / "client/trace.bin", {0, 1})
    info = json.loads((run_dir / "run.json").read_text())
    lo, hi = args.window or WINDOWS[kind(info["pattern"])]
    rid = args.rider
    T, C = truth[rid], client[rid]
    ticks = sorted(t for t in C if lo <= t < hi and t in T)
    pos, ang, bone, spos, sang = [], [], [], [], []
    for t in ticks:
        c, g = C[t], T[t]
        pos.append(norm(sub(c["drawC"], g["simC"])))
        ang.append(qangle(c["drawQ"], g["simQ"]))
        spos.append(norm(sub(c["simC"], g["simC"])))
        sang.append(qangle(c["simQ"], g["simQ"]))
        if c["bones"] and g["bones"] and len(c["bones"]) == len(g["bones"]):
            bone.append(sum(qangle(cb[3], gb[1]) for cb, gb in zip(c["bones"], g["bones"])) / len(c["bones"]))
    tt = sorted(t for t in T if lo <= t < hi)
    da2, da3, dr2, dr3 = series(C, ticks, "drawC", "drawQ")
    ta2, ta3, tr2, tr3 = series(T, tt, "simC", "simQ")
    local = [norm(sub(r["drawPos"], r["pos"])) for t, r in client[0].items() if lo <= t < hi]
    offs = sum(1 for t in ticks if C[t]["flags"] & 4)
    res = {"pattern": info["pattern"], "rtt": info["rtt"], "env": info["env"], "window": [lo, hi],
           "pictures": len(ticks), "with_offset": offs,
           "pos_err": stats(pos), "ang_err": stats(ang), "bone_err": stats(bone),
           "sim_pos_err": stats(spos), "sim_ang_err": stats(sang),
           "acc": stats(da2), "jerk": stats(da3), "racc": stats(dr2), "rjerk": stats(dr3),
           "truth_acc": stats(ta2), "truth_jerk": stats(ta3), "truth_racc": stats(tr2), "truth_rjerk": stats(tr3),
           "local_offset_max": max(local) if local else 0.0}
    if args.json:
        Path(args.json).write_text(json.dumps(res, indent=1))
    f = lambda s: f"{s['mean']:7.2f} {s['p99']:7.2f} {s['max']:7.2f}"
    g = lambda s, t: f"{s['mean']:6.2f}/{t['mean']:6.2f} p99 {s['p99']:6.2f}/{t['p99']:6.2f}"
    print(f"{info['pattern']} rtt {info['rtt']} {info['env'] or ''}: ticks {lo}-{hi}, {len(ticks)} pictures "
          f"({offs} with an offset)")
    print(f"  error vs truth (mean p99 max): position {f(res['pos_err'])}  angle {f(res['ang_err'])}  "
          f"bones {f(res['bone_err'])}")
    print(f"  the client's simulation (undrawn) vs truth: position {f(res['sim_pos_err'])}  angle "
          f"{f(res['sim_ang_err'])}")
    print(f"  smoothness drawn/truth: acc {g(res['acc'], res['truth_acc'])}  jerk {g(res['jerk'], res['truth_jerk'])}")
    print(f"     rotation drawn/truth: acc {g(res['racc'], res['truth_racc'])}  jerk "
          f"{g(res['rjerk'], res['truth_rjerk'])}  local offset max {res['local_offset_max']:.2f}")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sp = ap.add_subparsers(dest="cmd", required=True)
    p = sp.add_parser("pads")
    p.add_argument("out")
    p.add_argument("patterns", nargs="*", default=["carve4", "carve6", "carve8", "spin6", "spin10", "spin15",
                                                    "mixed", "hold"])
    p = sp.add_parser("run")
    p.add_argument("exe")
    p.add_argument("out")
    p.add_argument("pattern")
    p.add_argument("--truth", action="store_true")
    p.add_argument("--rtt", type=int, default=0)
    p.add_argument("--jit", type=int, default=4)
    p.add_argument("--port", type=int, default=0)
    p.add_argument("--load-wait", type=int, default=4000)
    p.add_argument("--stop", type=int, default=STOP)
    p.add_argument("--timeout", type=int, default=240)
    p.add_argument("--env", action="append", default=[])
    p = sp.add_parser("metrics")
    p.add_argument("truth")
    p.add_argument("run")
    p.add_argument("--rider", type=int, default=1)
    p.add_argument("--window", type=int, nargs=2)
    p.add_argument("--json")
    a = ap.parse_args()
    if a.cmd == "pads":
        d = Path(a.out) / "pads"
        d.mkdir(parents=True, exist_ok=True)
        for n in a.patterns:
            (d / f"{n}.txt").write_text(pattern(n))
        print(f"{len(a.patterns)} pad scripts in {d}")
        return 0
    return run(a) if a.cmd == "run" else metrics(a)


if __name__ == "__main__":
    sys.exit(main())
