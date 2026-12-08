#!/usr/bin/env python3
"""Round SR's test: what a spectating client's pictures show of a remote rider under input spam
(notes/online/PLAYTEST.md section 43; DESIGN.md section 4.5).

A remote rider's inputs reach a client a round trip late, so held-last prediction mispredicts whenever they change, and
each correction moves the rider and the camera that follows it. Round SM measured the rider's hips in the world once a
tick, with no camera, and ranked its smoothing better; the user's videos (spectating over the alpha server at ~1,000
fps) showed it worse: the camera shook and the rider slid against it. This test measures what is on the screen, picture
by picture, as the back end gets it (SSX3_VIEW_TRACE: host/gfx/framepace.cpp ViewTracePicture, pc/net/viewtrace.cpp).

    python3 tools/online/view_test.py run EXE OUT PATTERN --truth            # offline, lockstep, native (the truth)
    python3 tools/online/view_test.py run EXE OUT PATTERN --rtt 35 --fps uncapped   # a race server + a client
    python3 tools/online/view_test.py metrics TRUTH RUN [--json F]          # a run's pictures against the truth

EXE: a Linux host build (tools/pc/host_build.py). OUT: a folder per run (created). Two game processes at most (the
server and the client; the truth is one). Slot 1 plays PATTERN (the server's input bot: SSX3_NET_BOT_PAD; offline:
SSX3_REMOTE_PAD); slot 0, the client, rides straight and spectates rider 1 from race tick SPECTATE
(SSX3_NET_SPECTATE_FROM and SSX3_NET_SPECTATE_TEST's "T:N"), its camera the chase camera on that rider, as in the
user's videos. The client: the software back end in a hidden 1280 x 720 window (the picture's shape sets the Hor+
view), SSX3_NET_SIM's added round trip and jitter, fps native (one picture per tick) or uncapped / N (pictures between
the ticks: the pacer, the render thread).

The patterns (Snow Jam, the descriptor below): carveF, the left stick full left / full right at F Hz on the ground;
spinF[pP], a jump (Cross 892-906, a 193-tick trick air) and spin taps (D-pad right) at F Hz, each held P ticks (default
1); mixed, carves at 6 Hz, the jump with 10 Hz taps, carves after; straight (no spam: the control).

metrics: the pictures are sampled as a 60 fps video would (the picture on screen every 1/60 s of the run's clock; the
truth at the same race times, between its ticks). Per sample, in pixels of a 1280 x 720 picture:
  slide    the watched rider's on-screen move since the last sample (its main-pass vertices' mean, projected), |d|;
  rjit     the rider's on-screen jitter, the change of that move (2nd difference), |d_k - d_k-1|;
  pose     the pose's move on screen: each of the rider's parts (its characters: head, arms, legs ...) against the
           rider's centre, its move since the last sample, the mean over the parts (a spin or a lean shows here, not
           in slide); pjit its change (the pose's jitter: a spin's correction);
  bg       the background's move (screen points of the picture's border region at 4x the rider's distance, through
           the last sample's camera and this one's: what phase correlation of the background measures in a video);
  cjit     the camera's jitter, the change of that move, |b_k - b_k-1|; also cang (the view's turn's change, degrees)
           and cpos (the eye's move's change, world units);
  err      the rider's on-screen distance from the truth's at the same race time.
Each as mean / p95 over the pattern's window, with the truth's own beside it (sampled the same way).
"""
import argparse
import bisect
import json
import math
import os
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
GROUND = [(450, 880), (1110, 1290)]
STOP = 1300                 # the race tick a run stops at
WINDOWS = {"carve": (450, 1290), "spin": (900, 1130), "mixed": (450, 1290), "straight": (450, 1290)}
SPECTATE = 250              # the client spectates from this race tick (its rider rides on) ...
PRESSES = "260:1"           # ... and watches rider 1 (spectate.cpp's test "T:N")
W, H = 1280, 720            # the client's window: the picture the pixels are counted in
FPS_VIDEO = 60.0            # the sampling: a 60 fps video of the screen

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
    elif name.startswith("spin") or name == "mixed":
        if name == "mixed":
            carves(lines, GROUND[0][0], 860, 6.0)
        lines += [(JUMP[0], "10=1"), (JUMP[1], "10=0")]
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


def viewer_env(env, out, name, fps, presses):
    """The watching process: the software back end in a hidden W x H window, the trace, the spectating."""
    del env["SSX3_GFX"]
    env.update(SSX3_WINDOW_MODE="windowed", SSX3_WINDOW_WIDTH=str(W), SSX3_WINDOW_HEIGHT=str(H),
               SSX3_RENDER_RESOLUTION="50", SSX3_VSYNC="0", SSX3_FPS=fps, SSX3_PERF_OVERLAY="0",
               SSX3_NET_NAMETAGS="0", SSX3_VIEW_TRACE=str(out / name / "view.txt"),
               SSX3_NET_SPECTATE_FROM=str(SPECTATE), SSX3_NET_SPECTATE_TEST=presses)


def start(exe, out, name, env, timeout):
    d = out / name
    err = open(d / "err.log", "w")
    p = subprocess.Popen(["timeout", str(timeout), str(Path(exe).resolve())], env=env, stdout=subprocess.DEVNULL,
                         stderr=err, cwd=d)
    return p, d


def reached(d, tick):
    try:
        with open(d / "err.log", errors="replace") as f:
            return any(line.startswith("[tick] race tick ") and int(line.split()[3].rstrip(",")) >= tick
                       for line in f)
    except (OSError, ValueError, IndexError):
        return False


def run(args):
    out = Path(args.out).resolve()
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
                   SSX3_REMOTE_PAD=str(out / "remote.txt"))
        viewer_env(env, out, "truth", args.fps, args.presses)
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
                    SSX3_NET_LOG="600")
        viewer_env(cenv, out, "client", args.fps, args.presses)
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
    info = {"pattern": args.pattern, "truth": args.truth, "rtt": args.rtt, "jit": args.jit, "fps": args.fps,
            "env": extra, "exe": args.exe, "reached": ok, "codes": [p.returncode for p, _ in procs]}
    (out / "run.json").write_text(json.dumps(info, indent=1))
    print(f"{out}: {'reached' if ok else 'DID NOT REACH'} race tick {args.stop}; exit codes {info['codes']}")
    return 0 if ok else 1

# ---- the trace -----------------------------------------------------------------------------------------------------


def read_view(path):
    """(ticks, pictures): ticks {frame: (race tick, watched, {rider: (pos, offset)})}; pictures [(ns, frame, sub,
    alpha, between, clip 4x4, {owner: (n, sx, sy, world)})] in file order."""
    ticks, pics = {}, []
    with open(path, errors="replace") as f:
        for line in f:
            t = line.split()
            if not t:
                continue
            if t[0] == "T" and len(t) >= 9 and t[3] == "R":
                riders = {}
                i = 9
                while i + 7 < len(t) + 1 and i < len(t) and t[i] == "r":
                    v = [float(x) for x in t[i + 2:i + 8]]
                    riders[int(t[i + 1])] = (v[0:3], v[3:6])
                    i += 8
                ticks[int(t[2])] = (int(t[4]), int(t[6]), riders)
            elif t[0] == "P" and len(t) >= 23:
                clip = [[float(t[7 + 4 * r + c]) for c in range(4)] for r in range(4)]
                owners = {}
                i = 23
                while i + 7 <= len(t) and t[i] == "O":
                    owners[t[i + 1]] = (int(t[i + 2]), float(t[i + 3]), float(t[i + 4]),
                                        (float(t[i + 5]), float(t[i + 6]), float(t[i + 7])))
                    i += 8
                pics.append((int(t[1]), int(t[2]), int(t[3]), float(t[4]), int(t[5]), clip, owners))
    return ticks, pics


def dist(a, b):
    return math.sqrt(sum((x - y) ** 2 for x, y in zip(a, b)))


def owners_of(ticks, pics, rider, lo, hi):
    """The characters (model data: a rider is drawn in a few parts) that make rider @rider: each part nearest its drawn
    position (mPosition + the drawn offset) in most of the window's pictures, and present in nearly all of them."""
    votes, seen, n = {}, {}, 0
    for p in pics:
        tk = ticks.get(p[1])
        if not tk or not (lo <= tk[0] < hi) or not tk[2]:
            continue
        n += 1
        for o, (cnt, sx, sy, w) in p[6].items():
            near = min(tk[2].items(), key=lambda kv: dist(w, [kv[1][0][e] + kv[1][1][e] for e in range(3)]))
            seen[o] = seen.get(o, 0) + 1
            if near[0] == rider and dist(w, [near[1][0][e] + near[1][1][e] for e in range(3)]) < 400.0:
                votes[o] = votes.get(o, 0) + 1
    return sorted(o for o, v in votes.items() if v > 0.5 * seen[o] and seen[o] >= 0.9 * n)


def camera(clip):
    """The eye, and the view's axes (right, down, forward: unit rows) of a world -> GS screen matrix (row vectors)."""
    cols = [[clip[r][c] for r in range(3)] for c in (0, 1, 3)]
    m = [[clip[i][j] for j in (0, 1, 3)] for i in range(3)]
    b = [-clip[3][j] for j in (0, 1, 3)]

    def det3(a):
        return (a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0])
                + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]))
    # eye: x M[:, j] = b[j] for the columns x, y, w: solve the transposed system
    a = [[m[i][j] for i in range(3)] for j in range(3)]
    d = det3(a)
    eye = []
    for k in range(3):
        t = [row[:] for row in a]
        for r in range(3):
            t[r][k] = b[r]
        eye.append(det3(t) / d if d else 0.0)
    fwd = cols[2]
    fl = math.sqrt(sum(x * x for x in fwd)) or 1.0
    fwd = [x / fl for x in fwd]
    axes = []
    for c in cols[:2]:
        dotf = sum(x * y for x, y in zip(c, fwd))
        v = [x - dotf * y for x, y in zip(c, fwd)]
        n = math.sqrt(sum(x * x for x in v)) or 1.0
        axes.append([x / n for x in v])
    return eye, axes[0], axes[1], fwd


def project(clip, p):
    """World point @p p through @p clip (world -> clip, NDC after the divide) -> pixels of the W x H picture."""
    w = p[0] * clip[0][3] + p[1] * clip[1][3] + p[2] * clip[2][3] + clip[3][3]
    if w <= 1e-3:
        return None
    x = (p[0] * clip[0][0] + p[1] * clip[1][0] + p[2] * clip[2][0] + clip[3][0]) / w
    y = (p[0] * clip[0][1] + p[1] * clip[1][1] + p[2] * clip[2][1] + clip[3][1]) / w
    return ndc_px(x, y)


def ndc_px(x, y):
    return (x + 1.0) * 0.5 * W, (1.0 - y) * 0.5 * H


def inv4(m):
    """The inverse of 4 x 4 @p m (Gauss-Jordan, partial pivoting), or None."""
    a = [list(map(float, m[i])) + [1.0 if i == j else 0.0 for j in range(4)] for i in range(4)]
    for c in range(4):
        piv = max(range(c, 4), key=lambda r: abs(a[r][c]))
        if abs(a[piv][c]) < 1e-30:
            return None
        a[c], a[piv] = a[piv], a[c]
        k = 1.0 / a[c][c]
        a[c] = [x * k for x in a[c]]
        for r in range(4):
            if r != c and a[r][c] != 0.0:
                f = a[r][c]
                a[r] = [x - f * y for x, y in zip(a[r], a[c])]
    return [row[4:] for row in a]


def lerp(a, b, t):
    return [x + (y - x) * t for x, y in zip(a, b)]


def samples_of(ticks, pics, owners, lo, hi):
    """Per picture in the window: (ns, race time, the rider's screen px (its parts' vertices' mean) or None, clip,
    its world centroid or None)."""
    out = []
    for p in pics:
        tk = ticks.get(p[1])
        if not tk:
            continue
        tau = tk[0] - (1.0 - p[3]) * max(1, p[4])
        if not (lo <= tau < hi):
            continue
        parts = [p[6][o] for o in owners if o in p[6]]
        if len(parts) == len(owners) and parts:
            n = sum(q[0] for q in parts)
            s = ndc_px(sum(q[0] * q[1] for q in parts) / n, sum(q[0] * q[2] for q in parts) / n)
            w = [sum(q[0] * q[3][e] for q in parts) / n for e in range(3)]
            pp = [ndc_px(q[1], q[2]) for q in parts]
        else:
            s = w = pp = None
        out.append((p[0], tau, s, p[5], w, pp))
    return out


def background_points(clip, depth):
    """World points behind the picture's border region (outside the rider's centre box), @p depth along the view."""
    inv = inv4(clip)
    eye, right, down, fwd = camera(clip)
    pts = []
    if not inv:
        return pts
    for gx in (-0.8, -0.55, -0.3, 0.3, 0.55, 0.8):
        for gy in (-0.3, 0.0, 0.25, 0.5):
            q = []
            for z in (0.2, 0.6):
                v = [gx * inv[0][j] + gy * inv[1][j] + z * inv[2][j] + inv[3][j] for j in range(4)]
                q.append([v[e] / v[3] for e in range(3)] if abs(v[3]) > 1e-12 else None)
            if not q[0] or not q[1]:
                continue
            d = [q[1][e] - q[0][e] for e in range(3)]
            along = sum(x * y for x, y in zip(d, fwd))
            if abs(along) < 1e-9:
                continue
            pts.append([eye[e] + depth * d[e] / along for e in range(3)])
    return pts


def video(samples, t0, t1, truth=None):
    """Samples every 1/60 s of the run's clock from @t0 to @t1 ns (the picture on screen then); with @truth (its
    per-tick list), the truth at each sample's race time. -> [(tau, s, clip, world)]"""
    ns = [s[0] for s in samples]
    out = []
    k = 0
    while True:
        t = t0 + int(k * 1e9 / FPS_VIDEO)
        if t > t1:
            break
        i = bisect.bisect_right(ns, t) - 1
        if i >= 0:
            out.append(samples[i][1:])
        k += 1
    return out


def at_tau(truth, tau):
    """The truth's (s, clip, world) at race time @tau, between its pictures (one per tick: native)."""
    taus = [s[1] for s in truth]
    i = bisect.bisect_right(taus, tau) - 1
    if i < 0 or i + 1 >= len(truth):
        return None
    a, b = truth[i], truth[i + 1]
    f = (tau - a[1]) / (b[1] - a[1]) if b[1] > a[1] else 0.0
    if a[2] is None or b[2] is None:
        return None
    clip = [lerp(a[3][r], b[3][r], f) for r in range(4)]
    parts = [lerp(x, y, f) for x, y in zip(a[5], b[5])] if a[5] and b[5] else None
    return (tau, lerp(a[2], b[2], f), clip, lerp(a[4], b[4], f), parts)


def series(vs):
    """slide, rjit, bg (rotation and 4x depth), cjit, cang, cpos per sample of @vs [(tau, s, clip, world)]."""
    res = {k: [] for k in ("slide", "slidex", "rjit", "pose", "pjit", "bg", "cjit", "cang", "cpos")}
    prev_d = prev_b = prev_w = prev_v = prev_q = None
    for a, b in zip(vs, vs[1:]):
        if a is None or b is None or a[1] is None or b[1] is None:
            prev_d = prev_b = prev_w = prev_v = prev_q = None
            continue
        d = (b[1][0] - a[1][0], b[1][1] - a[1][1])
        res["slide"].append(math.hypot(*d))
        res["slidex"].append(abs(d[0]))
        if prev_d is not None:
            res["rjit"].append(math.hypot(d[0] - prev_d[0], d[1] - prev_d[1]))
        prev_d = d
        # the pose on screen: each part's place against the rider's centre (a spin, a lean), its move and its change
        if a[4] is not None and b[4] is not None and len(a[4]) == len(b[4]) and a[4]:
            q = [(pb[0] - b[1][0] - pa[0] + a[1][0], pb[1] - b[1][1] - pa[1] + a[1][1]) for pa, pb in zip(a[4], b[4])]
            res["pose"].append(sum(math.hypot(*x) for x in q) / len(q))
            if prev_q is not None and len(prev_q) == len(q):
                res["pjit"].append(sum(math.hypot(x[0] - y[0], x[1] - y[1]) for x, y in zip(q, prev_q)) / len(q))
            prev_q = q
        else:
            prev_q = None
        ea, ra, da, fa = camera(a[2])
        eb, rb, db, fb = camera(b[2])
        depth = 4.0 * max(50.0, dist(a[3], ea)) if a[3] else 2000.0
        moves = []
        for p in background_points(a[2], depth):
            pa, pb = project(a[2], p), project(b[2], p)
            if pa and pb:
                moves.append((pb[0] - pa[0], pb[1] - pa[1]))
        bgm = (sum(m[0] for m in moves) / len(moves), sum(m[1] for m in moves) / len(moves)) if moves else (0, 0)
        res["bg"].append(math.hypot(*bgm))
        if prev_b is not None:
            res["cjit"].append(math.hypot(bgm[0] - prev_b[0], bgm[1] - prev_b[1]))
        prev_b = bgm
        # the view's turn (rotation vector, small angles) and the eye's move
        w = [0.5 * (sum(x * y for x, y in zip(rb, fa)) - sum(x * y for x, y in zip(fb, ra))),
             0.5 * (sum(x * y for x, y in zip(db, fa)) - sum(x * y for x, y in zip(fb, da))),
             0.5 * (sum(x * y for x, y in zip(rb, da)) - sum(x * y for x, y in zip(db, ra)))]
        v = [eb[e] - ea[e] for e in range(3)]
        if prev_w is not None:
            res["cang"].append(math.degrees(math.sqrt(sum((x - y) ** 2 for x, y in zip(w, prev_w)))))
            res["cpos"].append(dist(v, prev_v))
        prev_w, prev_v = w, v
    return res


def stats(xs):
    if not xs:
        return {"mean": 0.0, "p95": 0.0, "n": 0}
    s = sorted(xs)
    return {"mean": sum(s) / len(s), "p95": s[min(len(s) - 1, int(0.95 * len(s)))], "n": len(s)}


def metrics(args):
    run_dir = Path(args.run)
    info = json.loads((run_dir / "run.json").read_text())
    lo, hi = args.window or WINDOWS[kind(info["pattern"])]
    name = "truth" if info["truth"] else "client"
    tticks, tpics = read_view(Path(args.truth) / "truth/view.txt")
    cticks, cpics = read_view(run_dir / name / "view.txt")
    to = owners_of(tticks, tpics, args.rider, lo, hi)
    co = owners_of(cticks, cpics, args.rider, lo, hi)
    if not to or not co:
        raise SystemExit(f"rider {args.rider} not found in the pictures (truth {to}, run {co})")
    truth = samples_of(tticks, tpics, to, lo - 2, hi + 2)
    run_s = samples_of(cticks, cpics, co, lo, hi)
    watched = [tk[1] for tk in cticks.values() if lo <= tk[0] < hi]
    if not run_s:
        raise SystemExit("no pictures in the window")
    vs = video(run_s, run_s[0][0], run_s[-1][0])
    tv = [at_tau(truth, v[0]) for v in vs]
    both = [(a, b) for a, b in zip(vs, tv) if b is not None and a[1] is not None]
    cr, tr = series([a for a, _ in both]), series([b for _, b in both])
    err = [math.hypot(a[1][0] - b[1][0], a[1][1] - b[1][1]) for a, b in both]
    pics = sum(1 for p in cpics if cticks.get(p[1]) and lo <= cticks[p[1]][0] < hi)
    span_s = (run_s[-1][0] - run_s[0][0]) / 1e9
    res = {"pattern": info["pattern"], "rtt": info["rtt"], "fps": info.get("fps"), "env": info["env"],
           "window": [lo, hi], "samples": len(both), "pictures_per_s": pics / span_s if span_s > 0 else 0.0,
           "watched_ok": sum(1 for w in watched if w == args.rider) / max(1, len(watched)),
           "err": stats(err)}
    for k in cr:
        res[k] = stats(cr[k])
        res["truth_" + k] = stats(tr[k])
    if args.json:
        Path(args.json).write_text(json.dumps(res, indent=1))
    g = lambda k: (f"{k} {res[k]['mean']:6.2f}/{res['truth_' + k]['mean']:5.2f} "
                   f"p95 {res[k]['p95']:6.2f}/{res['truth_' + k]['p95']:5.2f}")
    print(f"{info['pattern']} rtt {info['rtt']} fps {info.get('fps')} {info['env'] or ''}: ticks {lo}-{hi}, "
          f"{len(both)} samples, {res['pictures_per_s']:.0f} pictures/s, watched {res['watched_ok']:.0%}")
    print(f"  rider (run/truth, px of {W}x{H} per 1/60 s): {g('slide')}  {g('slidex')}  {g('rjit')}  "
          f"err {res['err']['mean']:.1f} p95 {res['err']['p95']:.1f}")
    print(f"  pose: {g('pose')}  {g('pjit')}")
    print(f"  camera: {g('bg')}  {g('cjit')}  {g('cang')}  {g('cpos')}")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sp = ap.add_subparsers(dest="cmd", required=True)
    p = sp.add_parser("run")
    p.add_argument("exe")
    p.add_argument("out")
    p.add_argument("pattern")
    p.add_argument("--truth", action="store_true")
    p.add_argument("--rtt", type=int, default=0)
    p.add_argument("--jit", type=int, default=4)
    p.add_argument("--fps", default="native")
    p.add_argument("--presses", default=PRESSES)
    p.add_argument("--port", type=int, default=0)
    p.add_argument("--load-wait", type=int, default=4000)
    p.add_argument("--stop", type=int, default=STOP)
    p.add_argument("--timeout", type=int, default=300)
    p.add_argument("--env", action="append", default=[])
    p = sp.add_parser("metrics")
    p.add_argument("truth")
    p.add_argument("run")
    p.add_argument("--rider", type=int, default=1)
    p.add_argument("--window", type=int, nargs=2)
    p.add_argument("--json")
    a = ap.parse_args()
    return run(a) if a.cmd == "run" else metrics(a)


if __name__ == "__main__":
    sys.exit(main())
