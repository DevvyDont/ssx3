#!/usr/bin/env python3
"""inputlog_check.py: re-runs a race's kept input log offline and checks it against the records (round L4, fork issue
#20; docs/online/LEADERBOARDS.md section 12).

The race server writes every race's input log (pc/net/inputlog.h: every closed frame, the heats, the host's end, the
finish crossings, its state hashes; slots only, no names); the hub keeps the log of a race whose run entered a top 10
(state/inputlogs/<run_key>.ssx3il, the run's `input_log`). This tool runs the release's own race server on it with no
network (SSX3_NET_REPLAY: the server's path, each tick's frame from the log), on Linux, through race_sandbox.py as the
hub starts race servers (--sandbox), and compares:
- every state hash the server logged (each 30 ticks) with the re-run's: the first that differs is the first
  difference in the simulation;
- each finish crossing (heat, slot, race tick, the bot or the player) with the log's;
- with --records: each rider's heat result (place, finish time or trick score, DNF) with results.db's race_heats, and
  each of the race's runs on a board (runs.value) with the re-run's;
- round K8: a career event's log (version 3: the careers ride in it; the re-run takes them from the log): its heats
  (each segment heat, pc/ctm/event.cpp's lines) as above, and the re-run's end commit with the career store's
  (career_commits, kind 'segment', of the race) when the records hold one. An event that ended outside the simulation
  (the hub's end, a quit, a drop: its race not "finished") has no end commit in the re-run, which stops at the log's
  last tick: not compared. Round K3c: without --records the re-run's own last event heat says it (an end commit is
  wanted only when that heat decided the event or ran out of heats; a log a server wrote at an undecided heat's end
  has none), so a career log alone re-runs to MATCH as a race's does.
- round K11: a co-op career event's log (two careers): each human slot's end commit with its own rider's stored
  commit (race_riders' account for the slot).
It prints MATCH (exit 0) or MISMATCH with the first difference (exit 1). It refuses (exit 3, saying why) a log that is
damaged or changed (its sum), from another build, data hash or race tables than the server's (the server's own
refusal), or of another epoch than the run's in the records, or than --epoch.

    inputlog_check.py --server EXE --iso ISO (--log FILE | --run ID --records DB [--logs DIR]) [--records DB]
                      [--epoch ID] [--sandbox race_sandbox.py] [--out DIR] [--keep] [--timeout S] [--any-build]
                      [--test-knobs]
    inputlog_check.py --info FILE                     # the header and the frames' summary
    inputlog_check.py --tamper FILE --to NEW [--tick T --slot S --value K=V [--hold N]] [--keep-sum]
                      [--build TEXT --build-id HEX]   # tests: one command changed (or held N ticks from T), the sum
                                                      # kept or redone; a build

--log FILE: a kept log (its name, <run_key>.ssx3il, names the race in the records; else --run-key). --run ID: the run's
kept log, looked up in --records (results.db, read only) and --logs (default: inputlogs/ beside it). --out: the scratch
folder (default a temp folder, removed after unless --keep): the server's race folder (race.txt, the log's copy,
server.log). --any-build (round RP2: replays_check.py, a saved replay's check at a release): the log re-runs on this
server whatever its build (SSX3_NET_REPLAY_ANY_BUILD=1; the server still refuses another disc's data; round
RP1: a version 2 log's motion hashes then decide, its state hashes' differences only reported), and the records'
build and epoch are not compared. Round RH1: a Track Packs race whose course --packs holds in another conversion
re-runs there when the pack's manifest lists the log's conversion in the course's "replays" (the same race: the
server says so, and so does the "course:" line); else the server stops at its start (refused, with its FATAL line).
Test knobs (round K14b): the re-run starts without any SSX3_* setting of the caller's, so a race ridden with a test
switch that changes the simulation (SSX3_CTM_TEST_SCORES holds a rider's points, SSX3_CTM_TEST_MAXSTATS its attributes)
re-runs as another race. The race server names such switches in the log's header ("test NAME=value ..."); this tool
refuses that log (it is no run for the boards) unless --test-knobs sets them for the re-run too, and then its result
says so. A log older than round K14b names none.
Python's standard library only; run it with -I.

Tampering for tests (round K3c, docs/online/HUB.md 77): a race reads the left stick (pad values 20-23) and the buttons,
not the right stick (16-19: a value held there 2,000 ticks, even 255, re-runs equal, in a race and in a career event
alike), so change a value the rider reads, in a tick it rides (after the gate, before its finish). Make the log with
input the rider took: scripted input (the client's SSX3_NET_PAD, as release_race.sh's ride: the same input every run)
or, since round AP1, the development autopilot (SSX3_TRACK_AUTOPILOT, a development build's switch: the client sends
the input bot's pad, so its slot's --info "pressed" count is the ride's). Before AP1 an autopilot client sent neutral
pads (its rider rode hands off), and a tamper there added input to a rider that had none.
"""
import argparse
import os
import re
import shutil
import sqlite3
import subprocess
import sys
import tempfile
import time

TEST_KNOB_RE = re.compile(r"SSX3_[A-Z0-9_]*TEST[A-Z0-9_]*=\S+")      # round K14b: the log's test knobs
TEST_LINE_MAX = 239             # (the server's line, cut there: pc/net/inputlog.h)
COLUMNS = 25                    # a slot's bytes per tick: its flags, then its pad's 24 values (pc/net/inputlog.h)
AUTO = 8                        # kNetSlotAuto: the server's bot drove the slot
EXIT_REFUSED = 6                # the race server's refusal (pc/net/netgame.cpp kExitReplayRefused)
# (round DR2: a rider the finish clock timed out is in the log's crossings too)
CROSS_RE = re.compile(r"slot (\d+) (?:crossed the finish line|ran out of time) at race tick (\d+) "
                      r"\((the bot|the player) driving")
HEAT_START_RE = re.compile(r"\[replay\] heat (\d+) starts at race tick (-?\d+) \(the log: (-?\d+)\)")
HEAT_RE = re.compile(r"\[match\] heat (\d+) of (\d+) over at race tick (\d+): (.*)")
# round SR1 (MODES_ONLINE.md section 28): a solo event's restart: the run starts again at R + 2 (the log's heats and
# crossings are the run's; the re-run's from there are compared)
RESTART_RE = re.compile(r"\[match\] restart (\d+) at race tick (\d+):")
HEAT_ROW_RE = re.compile(r"(\d+): place (\d+), (time|score) (-?\d+), dnf (\d)")
STANDINGS_RE = re.compile(r"standings \(rider: place, final score\): (.*)")
STANDING_RE = re.compile(r"(\d+): place (\d+), score (-?\d+)( \(did not finish\))?")
FORMAT_RE = re.compile(r"format (?:showoff|jam): event (\w+), location (\d+), outcome (\w+), winner (-?\d+)(.*)")
FORMAT_ROW_RE = re.compile(r"; (\d+): score (-?\d+), dnf (\d), auto (\d)")
TIME_EVENTS = ("race", "peakrace")  # the boards of a finish time (ssx3hub/records.py's)
CTM_DNF_TICKS = 360000              # a career run out of its clock (ssx3hub/career_sessions.py's)
# round K8: a career event's heats (pc/ctm/event.cpp; ssx3hub/career_boards.py reads the same lines) and the end
# commit a re-run writes (pc/ctm/ctm.cpp), compared with the career store's (career_commits, kind 'segment')
CTM_HEAT_RE = re.compile(r"\[ctm\] event heat (\d+) \(segment heat (\d+)\) over at race tick (\d+): place (\d+), "
                         r"(time|score) (-?\d+); next heat (-?\d+); ([^;]*); riders (.*)")
CTM_RIDER_RE = re.compile(r"(\d+): c(-?\d+) p(\d+) ([ts])(-?\d+)")     # (round K3d: s, a Freestyle event's score)
CTM_COMMIT_RE = re.compile(r"\[ctm\] commit (\d+) kind end tick (-?\d+) slot (\d+) character (\d+) base ([0-9a-f]{64}) "
                           r"hash ([0-9a-f]{64})")


class Refused(Exception):
    pass


# ---- the format (pc/net/inputlog.h) ---------------------------------------------------------------------------------
# Version 1 (round L4); version 2 (round RP1, docs/online/REPLAYS.md 3.1): "hash_version <state> <motion>" and
# "motion <count>" after "hashes", the motion hashes after the state hashes in the payload (0 or one per state hash).
VERSIONS = ("1", "2", "3")     # round K3: 3, a career segment's log (its career lines and bytes)

def fnv64(data, h=0xCBF29CE484222325):
    for b in data:
        h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


def read_log(path, check_sum=True):
    """The log at PATH: (header dict, desc bytes, encoded frames, hashes bytes). "finish": [(heat, slot, tick, bot)];
    "motion_bytes": version 2's motion hashes (b"" in version 1); "career": version 3's [(slot, bytes, coded)] and
    "career_bytes" their coded bytes (b"" before)."""
    with open(path, "rb") as f:
        data = f.read()
    end = data.find(b"\n.\n")
    if not data.startswith(b"ssx3inputlog ") or end < 0:
        raise Refused(f"{path}: not an input log")
    head = {"finish": [], "career": [], "bytes": len(data)}
    for line in data[:end].decode("ascii", "replace").split("\n"):
        k, _, v = line.partition(" ")
        if k in ("finish", "career"):
            head[k].append(tuple(int(x) for x in v.split()))
        else:
            head[k] = v
    if head.get("ssx3inputlog") not in VERSIONS:
        raise Refused(f"{path}: an input log of version {head.get('ssx3inputlog')}; this tool reads versions "
                      f"{' and '.join(VERSIONS)}")
    try:
        nd, nf, nh = int(head["desc"]), int(head["frames"]), int(head["hashes"])
        nm = int(head.get("motion", "0"))
        total = int(head["sum"], 16)
    except (KeyError, ValueError):
        raise Refused(f"{path}: its header is incomplete")
    if (head["ssx3inputlog"] == "1" and ("motion" in head or "hash_version" in head)) or nm not in (0, nh):
        raise Refused(f"{path}: its header is bad (the motion hashes)")
    if head["career"] and head["ssx3inputlog"] != "3":
        raise Refused(f"{path}: its header is bad (careers before version 3)")
    nc = sum(c[2] for c in head["career"])
    p = data[end + 3:]
    size = nd + nf + 8 * nh + 8 * nm + nc
    if len(p) != size:
        raise Refused(f"{path}: its payload is {len(p)} bytes, its header says {size} (cut or changed)")
    if check_sum and fnv64(p) != total:
        raise Refused(f"{path}: its sum does not hold: the log was changed or damaged after the race server wrote it")
    head["motion_bytes"] = p[nd + nf + 8 * nh:nd + nf + 8 * nh + 8 * nm]
    head["career_bytes"] = p[nd + nf + 8 * nh + 8 * nm:]
    return head, p[:nd], p[nd:nd + nf], p[nd + nf:nd + nf + 8 * nh]


def decode(enc, ticks, slots):
    """The frames' bytes, column after column ((slot * 25 + k) * ticks + tick; k 0: the flags, 1-24: the pad)."""
    total = ticks * slots * COLUMNS
    out, x, p = bytearray(total), 0, 0
    while p < len(enc):
        v = shift = 0
        while True:
            b = enc[p]
            p += 1
            v |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                break
        n = v >> 1
        if n <= 0 or x + n > total:
            raise Refused("the frames' encoding is damaged")
        if v & 1:
            out[x:x + n] = bytes([enc[p]]) * n
            p += 1
        else:
            out[x:x + n] = enc[p:p + n]
            p += n
        x += n
    if x != total:
        raise Refused("the frames' encoding is short")
    return out


def token(v):
    out = bytearray()
    while True:
        b = v & 0x7F
        v >>= 7
        out.append(b | (0x80 if v else 0))
        if not v:
            return out


def encode(raw):
    """The run-length coding pc/net/inputlog.cpp writes (runs of 3 or more; literals between)."""
    out, i, lit, n = bytearray(), 0, 0, len(raw)
    while i < n:
        r = 1
        while i + r < n and raw[i + r] == raw[i]:
            r += 1
        if r >= 3:
            if i > lit:
                out += token((i - lit) << 1) + raw[lit:i]
            out += token((r << 1) | 1) + bytes([raw[i]])
            lit = i + r
        i += r
    if n > lit:
        out += token((n - lit) << 1) + raw[lit:n]
    return bytes(out)


def write_log(path, head, desc, enc, hashes, keep_sum=False):
    lines = [f"ssx3inputlog {head['ssx3inputlog']}"]
    for k in ("build", "build_id", "data", "tables", "epoch", "slots", "ticks", "heats", "end"):
        lines.append(f"{k} {head[k]}")
    lines += [f"finish {' '.join(map(str, f))}" for f in head["finish"]]
    motion = head.get("motion_bytes", b"")
    careers = head.get("career_bytes", b"")       # round K3: version 3's
    total = head["sum"] if keep_sum else f"{fnv64(desc + enc + hashes + motion + careers):016x}"
    lines += [f"hash_every {head['hash_every']}", f"hashes {len(hashes) // 8}"]
    if head["ssx3inputlog"] != "1":     # version 2 (round RP1)
        lines += [f"hash_version {head.get('hash_version', '1 1')}", f"motion {len(motion) // 8}"]
    lines += [f"career {' '.join(map(str, c))}" for c in head.get("career", [])]
    if head.get("test"):                # round K14b
        lines.append(f"test {head['test']}")
    lines += [f"desc {len(desc)}", f"frames {len(enc)}", f"sum {total}", "."]
    with open(path, "wb") as f:
        f.write(("\n".join(lines) + "\n").encode("ascii") + desc + enc + hashes + motion + careers)


# ---- the re-run ------------------------------------------------------------------------------------------------------

def test_knobs(head, use):
    """Round K14b: the log's test knobs as {NAME: value} ({}: none), refused unless USE (--test-knobs)."""
    line = head.get("test", "").strip()
    if not line:
        return {}
    if not use:
        raise Refused(f"the race was ridden with test knobs that change it ({line}): no run for the boards, and a "
                      "re-run without them is another race (--test-knobs sets them, a test's check)")
    if len(line) >= TEST_LINE_MAX or not all(TEST_KNOB_RE.fullmatch(k) for k in line.split()):
        raise Refused(f"the log's test knobs can't be set again ({line})")
    return dict(k.split("=", 1) for k in line.split())


def rerun(a, log_path, head, desc, out):
    """Runs the race server on the log (through the sandbox with --sandbox). @return (server.log text, seconds)"""
    os.makedirs(os.path.join(out, "server"), exist_ok=True)
    shutil.copyfile(log_path, os.path.join(out, "inputs.ssx3il"))
    with open(os.path.join(out, "race.txt"), "wb") as f:
        f.write(desc)
    open(os.path.join(out, "server.ctl"), "w").close()
    env = {k: v for k, v in os.environ.items() if not k.startswith("SSX3_") and not k.startswith("DISCORD_")}
    env.update({"SSX3_RACE": os.path.join(out, "race.txt"), "SSX3_NET_REPLAY": os.path.join(out, "inputs.ssx3il"),
                "SSX3_ISO": os.path.abspath(a.iso), "SSX3_DEDICATED": "1", "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null",
                "SSX3_GFX": "null", "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0",
                "SSX3_CTL": os.path.join(out, "server.ctl"), "SSX3_SAVE_DIR": os.path.join(out, "server"),
                "SSX3_SETTINGS": os.path.join(out, "server", "settings.ini"), "SSX3_CRASH_DIR": out})
    env.update(test_knobs(head, getattr(a, "test_knobs", False)))   # round K14b (none: nothing set)
    # round TO: a Track Packs race (its descriptor's track line) re-runs on its pack from --packs (the hub's set)
    m = re.search(rb"^track (ssx|tricky) [A-Z0-9_]+ ", desc, re.M)
    pack = os.path.join(os.path.realpath(a.packs), m.group(1).decode()) if m and a.packs else ""
    if pack:
        env["SSX3_MOUNTS"] = pack
    if getattr(a, "any_build", False):  # round RP2: a replay's release check (replays_check.py)
        env["SSX3_NET_REPLAY_ANY_BUILD"] = "1"
    if head.get("career"):              # round K8: a career event's log (version 3): its careers from the log itself
        os.makedirs(os.path.join(out, "careers"), exist_ok=True)    # (pc/ctm ReplayCareers: none from this folder)
        os.makedirs(os.path.join(out, "career_out"), exist_ok=True)
        env.update({"SSX3_CAREER_DIR": os.path.join(out, "careers"),
                    "SSX3_CAREER_OUT": os.path.join(out, "career_out")})
    exe = os.path.abspath(a.server)
    argv = [exe]
    if a.sandbox:
        argv = [sys.executable, "-I", os.path.abspath(a.sandbox), "--race", out, "--ro",
                os.path.dirname(os.path.abspath(a.iso))] + (["--ro", pack] if pack else []) + ["--", exe]
    limit = a.timeout or 180 + int(head.get("ticks", 0)) // 60
    t0 = time.time()
    with open(os.path.join(out, "server.log"), "wb") as err:
        try:
            p = subprocess.run(argv, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=err,
                               cwd=os.path.dirname(exe), timeout=limit)
            code = p.returncode
        except subprocess.TimeoutExpired:
            code = None
    with open(os.path.join(out, "server.log"), "rb") as f:
        text = f.read().decode("ascii", "replace")
    if code is None:
        raise Refused(f"the race server did not finish the re-run in {limit} s (see {out}/server.log)")
    m = re.search(r"\[replay\] REFUSED: (.*)", text)
    if m or code == EXIT_REFUSED:
        raise Refused("the race server: " + (m.group(1).strip() if m else f"exit {code}"))
    m = re.search(r"\[sandbox\] refused[^\n]*", text)
    if m:
        raise Refused(m.group(0).strip())
    if "[replay] done" not in text:
        m = re.search(r"\[\w+\] FATAL: ([^\n]*)", text)  # (round RH1: e.g. the course here another conversion)
        raise Refused(f"the race server stopped before the re-run's end (exit {code}"
                      + (f": {m.group(1).strip()[:200]}" if m else "") + f"; see {out}/server.log)")
    return text, time.time() - t0


def rerun_results(text, timed=True):
    """The re-run's lines: crossings [(heat, slot, tick, bot)]; heats {heat: {slot: (place, value, dnf)}} in the
    board's units (time: ms on the game's clock; score: points), or for one heat {1: {slot: (place, score, finished,
    the format line's (score, dnf) or None)}} (single_heat makes the values); single; the hash summary; the first
    difference. TIMED False: a career's points event, whose heats' "time" is its points (as the hub's)."""
    heat, crossings, heats, ctm, first = 1, [], {}, False, 0
    for line in text.splitlines():
        m = RESTART_RE.search(line)
        if m:                           # round SR1: an abandoned attempt: the run's lines start again
            heat, crossings, heats, first = 1, [], {}, int(m.group(2)) + 2
            continue
        m = HEAT_START_RE.search(line)
        if m:
            heat = int(m.group(1))
            continue
        m = CROSS_RE.search(line)
        if m and "[net] server:" in line and int(m.group(2)) >= first:
            crossings.append((heat, int(m.group(1)), int(m.group(2)), int(m.group(3) == "the bot")))
            continue
        m = HEAT_RE.search(line)
        if m:
            heats[int(m.group(1))] = {int(s): (int(p), int(v) * 1000 // 60 if k == "time" else int(v), int(d))
                                      for s, p, k, v, d in HEAT_ROW_RE.findall(m.group(4))}
            continue
        m = CTM_HEAT_RE.search(line)    # round K8: a career event's heat (each segment heat its own, as the hub's)
        if m:                           # (round K3d: a Freestyle event's scores, as the hub's ctm_event_heats)
            def val(kind, v):
                if kind in ("s", "score"):
                    return (v if v >= 0 else -1, int(v < 0))
                gone = v <= 0 or (timed and v >= CTM_DNF_TICKS)
                return (-1 if gone else v * 1000 // 60 if timed else v, int(gone))
            rows = {int(s): (int(p) or None,) + val(k, int(t)) for s, _, p, k, t in CTM_RIDER_RE.findall(m.group(9))}
            if 0 in rows:
                rows[0] = (int(m.group(4)) or None,) + val(m.group(5), int(m.group(6)))
            heats[int(m.group(2))] = rows
            ctm = True
    if not heats:                       # one heat: the standings, and a trick format's own line
        m = STANDINGS_RE.search(text)
        fm = FORMAT_RE.search(text)
        fmt = {int(s): (int(v), int(d)) for s, v, d, _ in FORMAT_ROW_RE.findall(fm.group(5))} if fm else {}
        rows = {}
        for s, p, v, dnf in STANDING_RE.findall(m.group(1)) if m else []:
            s, p, v, fin = int(s), int(p), int(v), not dnf
            rows[s] = (p, v, fin, fmt.get(s))
        heats[1] = rows                 # (made into values by single_heat: the board's kind decides)
    single = not ctm and not any(HEAT_RE.search(x) for x in text.splitlines())   # (a restart's run alike)
    m = re.search(r"\[replay\] done \(([^)]*)\): race ticks 0 \.\. (-?\d+) re-run of the log's (\d+); state hashes "
                  r"compared (\d+), differ (\d+)", text)
    bad = re.search(r"\[replay\] MISMATCH: (.*)", text)
    sim = (int(m.group(4)), int(m.group(5)), int(m.group(2))) if m else (0, 0, -1)
    # round RP1: another build's version 2 log (--any-build): its motion hashes decide, the state hash's differences
    # are its definition's (REPLAYS.md 3.1); the server says so on the motion hashes' line
    mm = re.search(r"\[replay\] motion hashes compared (\d+), differ (\d+) \(they decide", text)
    if mm:
        sim = (int(mm.group(1)), int(mm.group(2)), sim[2])
    return crossings, heats, single, sim, bad.group(1).strip() if bad else "", "motion" if mm else "state"


def single_heat(rows, timed):
    """One heat's standings rows (place, score, finished, format (score, dnf) or None) as (place, value, dnf), as the
    hub records them (ssx3hub/races.py heat_results): a race's time (ms, -1 unfinished), a trick event's score."""
    out = {}
    for s, (p, v, fin, fmt) in rows.items():
        if timed:
            out[s] = (p, v * 1000 // 60 if fin else -1, int(not fin))
        elif fmt is not None:
            out[s] = (p, fmt[0], int(not fin or bool(fmt[1])))
        else:
            out[s] = (p, -1, int(not fin))
    return out


def fmt_value(v, timed):
    if not timed:
        return f"{v:,} pts"
    return "-" if v < 0 else f"{v // 60000}:{v // 1000 % 60:02d}.{v // 10 % 100:02d}"


# ---- the records -----------------------------------------------------------------------------------------------------

def open_records(path):
    """results.db read only; in a read-only folder (the box's check: a copy mounted read-only) as immutable, since a
    WAL file's reader would make its -shm there."""
    path = os.path.abspath(path)
    if not os.path.isfile(path):
        raise Refused(f"no records at {path}")
    imm = "" if os.access(os.path.dirname(path), os.W_OK) else "&immutable=1"
    return sqlite3.connect(f"file:{path}?mode=ro{imm}", uri=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--server", help="the race server (the release's ssx3_server)")
    ap.add_argument("--iso", default=os.environ.get("SSX3_ISO", ""), help="the disc (default $SSX3_ISO)")
    ap.add_argument("--log", help="the input log (a kept <run_key>.ssx3il)")
    ap.add_argument("--run", type=int, help="a run's id: its kept log, from --records and --logs")
    ap.add_argument("--run-key", help="the race's key in the records (default: the log's file name)")
    ap.add_argument("--records", help="results.db (read only)")
    ap.add_argument("--logs", help="the kept logs' folder (default: inputlogs/ beside --records)")
    ap.add_argument("--epoch", help="the epoch checked (default: the records' current; refuses a log of another)")
    ap.add_argument("--sandbox", help="race_sandbox.py: run the server through it, as the hub does")
    ap.add_argument("--packs", default="", help="round TO: the hub's pack set (DIR/<game>/: a Track Packs race's "
                    "track, mounted read only)")
    ap.add_argument("--out", help="the scratch folder (default: a temp folder, removed unless --keep)")
    ap.add_argument("--keep", action="store_true", help="keep the scratch folder")
    ap.add_argument("--any-build", action="store_true", help="round RP2 (ssx3-ops replays-check): a log of another "
                    "build or epoch re-run anyway (SSX3_NET_REPLAY_ANY_BUILD=1 to the race server); the records' "
                    "build and epoch not compared")
    ap.add_argument("--test-knobs", action="store_true", help="round K14b: a log ridden with test knobs (its \"test\" "
                    "line) re-run with them set; refused without this")
    ap.add_argument("--timeout", type=int, default=0, help="seconds for the re-run (default 180 + 1 per 60 ticks)")
    ap.add_argument("--info", metavar="FILE", help="print FILE's header and frames' summary")
    ap.add_argument("--tamper", metavar="FILE", help="tests: write a changed copy of FILE to --to")
    ap.add_argument("--to", help="--tamper's output")
    ap.add_argument("--tick", type=int, default=-1)
    ap.add_argument("--slot", type=int, default=0)
    ap.add_argument("--value", default="", help="--tamper: K=V, pad value K (0-23) of --slot at --tick set to V")
    ap.add_argument("--hold", type=int, default=1, help="--tamper: --value held over N ticks from --tick (round K3c)")
    ap.add_argument("--keep-sum", action="store_true", help="--tamper: keep the old sum (a damaged file)")
    ap.add_argument("--build", help="--tamper: another build (its text)")
    ap.add_argument("--build-id", help="--tamper: another build id (8 hex)")
    ap.add_argument("--data", help="--tamper: another data hash (8 hex)")
    a = ap.parse_args()
    try:
        if a.info:
            return info(a.info)
        if a.tamper:
            return tamper(a)
        return check(a)
    except Refused as e:
        print(f"REFUSED: {e}")
        return 3


def info(path):
    head, desc, enc, hashes = read_log(path, check_sum=False)
    ticks, slots = int(head["ticks"]), int(head["slots"])
    raw = decode(enc, ticks, slots)
    print(f"{path}: {head['bytes']:,} bytes (the frames {len(enc):,}, raw {len(raw):,}); build {head['build']} "
          f"(id {head['build_id']}), data {head['data']}, tables {head['tables']}, epoch {head['epoch']}")
    print(f"  {ticks:,} ticks ({ticks / 60:.1f} s), {slots} human slot(s), heats {head['heats']}, end {head['end']}, "
          f"{len(hashes) // 8} hashes every {head['hash_every']} ticks; version {head['ssx3inputlog']}"
          + (f", {len(head['motion_bytes']) // 8} motion hashes (hash versions {head.get('hash_version', '-')})"
             if head["ssx3inputlog"] != "1" else ""))
    for s in range(slots):
        flags = raw[s * COLUMNS * ticks:(s * COLUMNS + 1) * ticks]
        auto = sum(1 for b in flags if b & AUTO)
        pads = [raw[(s * COLUMNS + 1 + k) * ticks:(s * COLUMNS + 2 + k) * ticks] for k in range(24)]
        pressed = sum(1 for t in range(ticks) if any(col[t] for col in pads))   # round K3c: an autopilot's log: 0
        print(f"  slot {s}: the bot drove {auto:,} tick(s); a value pressed in {pressed:,} tick(s)")
    if head.get("test"):
        print(f"  ridden with test knobs: {head['test']}")
    for f in head["finish"]:
        print(f"  finish: heat {f[0]}, slot {f[1]} at race tick {f[2]} ({'the bot' if f[3] else 'the player'})")
    return 0


def tamper(a):
    head, desc, enc, hashes = read_log(a.tamper, check_sum=False)
    ticks, slots = int(head["ticks"]), int(head["slots"])
    if a.value:
        k, v = (int(x) for x in a.value.split("="))
        raw = decode(enc, ticks, slots)
        if not 0 <= k < 24 or not 0 <= a.slot < slots or not 0 <= a.tick < ticks or a.hold < 1:
            raise Refused(f"--tamper: no pad value {k} of slot {a.slot} at race tick {a.tick} (hold {a.hold}) in the "
                          f"log's {slots} slot(s) and {ticks} ticks")
        i = (a.slot * COLUMNS + 1 + k) * ticks + a.tick
        was = raw[i]
        n = min(a.hold, ticks - a.tick)     # round K3c: --hold N, the value held over N ticks
        changed = sum(1 for x in range(i, i + n) if raw[x] != v & 0xFF)
        raw[i:i + n] = bytes([v & 0xFF]) * n
        enc = encode(raw)
        print(f"tamper: slot {a.slot}'s pad value {k} at race tick {a.tick}: {was} -> {v & 0xFF}"
              + (f", held {n} ticks ({changed} changed)" if n > 1 else ""))
    if a.build:
        head["build"] = a.build
    if a.build_id:
        head["build_id"] = a.build_id
    if a.data:
        head["data"] = a.data
    write_log(a.to, head, desc, enc, hashes, keep_sum=a.keep_sum)
    print(f"tamper: {a.to} written ({'the old sum kept' if a.keep_sum else 'the sum redone'})")
    return 0


def check(a):
    if not a.server or not a.iso:
        print("inputlog_check: --server EXE and --iso ISO (or $SSX3_ISO) are needed")
        return 2
    db = open_records(a.records) if a.records else None
    path, run_key = a.log, a.run_key
    if a.run is not None:
        if db is None:
            print("inputlog_check: --run needs --records")
            return 2
        r = db.execute("SELECT run_key, input_log FROM runs WHERE id = ?", (a.run,)).fetchone()
        if r is None:
            raise Refused(f"no run {a.run} in {a.records}")
        if not r[1]:
            raise Refused(f"run {a.run} has no kept input log (not a top-10 run when it was recorded, or the cap)")
        run_key = run_key or r[0]
        path = os.path.join(a.logs or os.path.join(os.path.dirname(os.path.abspath(a.records)), "inputlogs"), r[1])
    if not path:
        print("inputlog_check: --log FILE or --run ID")
        return 2
    run_key = run_key or os.path.basename(path).rsplit(".ssx3il", 1)[0]
    head, desc, enc, hashes = read_log(path)
    race = None
    if db is not None:
        db.row_factory = sqlite3.Row
        race = db.execute("SELECT * FROM races WHERE run_key = ?", (run_key,)).fetchone()
        if race is None:
            raise Refused(f"no race {run_key} in the records")
        cur = db.execute("SELECT id FROM epochs WHERE ended_at IS NULL").fetchone()
        want = a.epoch or (cur[0] if cur else race["epoch"])
        if a.any_build:
            pass                        # (round RP2: a replay's release check: the simulation, not the epoch)
        elif head["epoch"] != race["epoch"]:
            raise Refused(f"the log is of epoch {head['epoch']}; the records' race {run_key} of epoch {race['epoch']}")
        elif head["epoch"] != want:
            raise Refused(f"the log is of epoch {head['epoch']}, not the epoch checked ({want}): another epoch's "
                          "simulation; check it with that epoch's release (--epoch)")
        elif race["build"] and race["build"] != head["build"]:
            raise Refused(f"the log is from build {head['build']}; the records' race says {race['build']}")
    elif a.epoch and head["epoch"] != a.epoch:
        raise Refused(f"the log is of epoch {head['epoch']}, not {a.epoch}")
    ticks, slots = int(head["ticks"]), int(head["slots"])
    board = race["board"] if race is not None else None
    timed = (race["event"] in TIME_EVENTS) if race is not None else None
    print(f"inputlog_check: {run_key}" + (f" ({board or 'no board'}, epoch {head['epoch']})" if race else "")
          + f": build {head['build']}, data {head['data']}, {ticks:,} ticks, {slots} human slot(s), heats "
          f"{head['heats'].split()[0]}, {head['bytes']:,} bytes")
    out = a.out or tempfile.mkdtemp(prefix="ssx3_inputlog_")
    os.makedirs(out, exist_ok=True)
    out = os.path.abspath(out)
    try:
        text, secs = rerun(a, path, head, desc, out)
    finally:
        if not a.out and not a.keep:
            shutil.rmtree(out, ignore_errors=True)
    crossings, heats, single, (compared, differ, last), bad, kind = rerun_results(text, timed is not False)
    # round RH1: a Track Packs course of an earlier conversion, re-run on one that re-runs its races identically (the
    # pack manifest's "replays": convert_pack.py REPLAYS_KEPT)
    kept = re.search(r"\[replay\] the race's imported track (\S+): this conversion \((\w+)\) re-runs the races of the "
                     r"log's \((\w+)\)", text)
    if kept:
        print(f"course: {kept.group(1)}, the log's conversion {kept.group(3)} re-run on {kept.group(2)} (the pack's "
              "\"replays\": the same race)")
    print(f"re-run: race ticks 0 .. {last:,} in {secs:.1f} s{' (sandboxed)' if a.sandbox else ''}; {kind} hashes "
          f"{compared} compared, {differ} differ" + (" (another build's log: the motion hash decides)"
                                                    if kind == "motion" else ""))
    first = []                          # the differences, in the order found
    if differ or bad:
        first.append(f"the simulation: {bad or f'{differ} {kind} hash(es) differ'}")
    if not compared:
        first.append(f"no {kind} hash was compared (the log holds none?)")
    want = [tuple(f) for f in head["finish"]]
    for i in range(max(len(want), len(crossings))):
        w = want[i] if i < len(want) else None
        g = crossings[i] if i < len(crossings) else None
        if w != g:
            first.append(f"crossing {i + 1}: the log has {describe(w)}, the re-run {describe(g)}")
            break
    print(f"crossings: {len(crossings)} re-run, {len(want)} in the log; "
          + ("equal" if crossings == want else "they differ"))
    if race is not None:
        got = {1: single_heat(heats.get(1, {}), timed)} if single else heats
        rh = db.execute("SELECT heat, slot, place, value, dnf FROM race_heats WHERE run_key = ? ORDER BY heat, slot",
                        (run_key,)).fetchall()
        bad_rows = 0
        for r in rh:
            g = got.get(r["heat"], {}).get(r["slot"])
            w = (r["place"], r["value"], int(bool(r["dnf"])))
            if g != w:
                bad_rows += 1
                if bad_rows == 1:
                    first.append(f"heat {r['heat']}, slot {r['slot']}: the records have place {w[0]}, "
                                 f"{fmt_value(w[1], timed)}, dnf {w[2]}; the re-run "
                                 + (f"place {g[0]}, {fmt_value(g[1], timed)}, dnf {g[2]}" if g else "nothing"))
        print(f"heats: {len(rh)} rider-heat(s) in the records, " + (f"{bad_rows} differ" if bad_rows else "equal"))
        for r in db.execute("SELECT id, heat, slot, value, removed_at, input_log FROM runs WHERE run_key = ? ORDER BY "
                            "heat, slot", (run_key,)):
            g = got.get(r["heat"], {}).get(r["slot"])
            ok = g is not None and g[1] == r["value"]
            print(f"run {r['id']} (slot {r['slot']}, heat {r['heat']}{', removed' if r['removed_at'] else ''}"
                  f"{', its log kept' if r['input_log'] else ''}): {fmt_value(r['value'], timed)}; re-run "
                  f"{fmt_value(g[1], timed) if g else '-'}" + ("" if ok else "  <- differs"))
            if not ok:
                first.append(f"run {r['id']} (slot {r['slot']}, heat {r['heat']}): the records have "
                             f"{fmt_value(r['value'], timed)}, the re-run " + (fmt_value(g[1], timed) if g else "none"))
    if head.get("career"):              # round K8: a career event: the re-run's end commit against the store's
        cms = {}                        # round K11: a co-op event's re-run writes one per human slot
        for m in CTM_COMMIT_RE.finditer(text):
            cms.setdefault(int(m.group(3)), m)
        cm = cms.get(0) or CTM_COMMIT_RE.search(text)
        want_h, want = None, {}
        if race is not None and "kind" in race.keys() and race["kind"] == "ctm" and db.execute(
                "SELECT 1 FROM sqlite_master WHERE name = 'career_commits'").fetchone():
            # round K11: each rider's own commit (a co-op event stores one per account: the slot's)
            want = {s: h for s, h in db.execute(
                "SELECT r.slot, c.hash_after FROM career_commits c JOIN race_riders r ON r.run_key = c.run_key AND "
                "r.account_id = c.account_id WHERE c.run_key = ? AND c.kind = 'segment'", (run_key,))}
            r = db.execute("SELECT hash_after FROM career_commits WHERE run_key = ? AND kind = 'segment'",
                           (run_key,)).fetchone()
            want_h = want.get(0, r[0] if r else None)
        # round K3c: without the records, the re-run's last event heat says whether the event was decided in the
        # simulation (an end commit wanted) or the log ends at an undecided heat's end or within a heat (none)
        heat_ends = [m.group(8) for m in CTM_HEAT_RE.finditer(text)]
        decided = bool(heat_ends) and heat_ends[-1] in ("the event decided", "out of heats")
        outside = race["outcome"] != "finished" if race is not None else not decided
        print(f"career: the re-run's end commit {cm.group(6)[:12] if cm else 'none'}"
              + (f", the store's {want_h[:12]}" if want_h else " (no stored end commit to compare)" if race is not None
                 else "")
              + ((" (the event ended outside the simulation: the hub's end, a quit or a drop at the log's last tick; "
                  "the re-run stops there and writes no end commit, so it is not compared)" if race is not None else
                  " (the log ends before the event was decided: no end commit is wanted)") if cm is None and outside
                 else ""))
        if cm is None and not outside:
            first.append("the re-run wrote no end commit")
        elif cm is not None and want_h and cm.group(6) != want_h:
            first.append(f"the career: the re-run's end commit is {cm.group(6)[:12]}, the store's {want_h[:12]}")
        for s_, m in sorted(cms.items()):       # round K11: a co-op event's partner (slot 1)
            if s_ == 0:
                continue
            w = want.get(s_)
            print(f"career: slot {s_}'s re-run end commit {m.group(6)[:12]}"
                  + (f", the store's {w[:12]}" if w else " (no stored end commit to compare)" if race is not None
                     else ""))
            if w and m.group(6) != w:
                first.append(f"the career: slot {s_}'s re-run end commit is {m.group(6)[:12]}, the store's {w[:12]}")
    knobs = f" (the log's test knobs set: {head['test']}: a test's race, no run for the boards)" if head.get("test") \
        else ""
    if first:
        print(f"MISMATCH: {first[0]}{knobs}")
        return 1
    print(f"MATCH{knobs}")
    return 0


def describe(c):
    return "none" if c is None else (f"heat {c[0]}, slot {c[1]} at race tick {c[2]} "
                                     f"({'the bot' if c[3] else 'the player'})")


if __name__ == "__main__":
    sys.exit(main())
