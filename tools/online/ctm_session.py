#!/usr/bin/env python3
"""ctm_session.py: whole co-op Conquer the Mountain sessions through a local hub, as two players ride them (round K15;
docs/online/HUB.md section 89): hub_stub.py --ctm, its segments' race servers and two real clients that sign in, become
friends, make a party and ride together from the game's own menus. One command, a PASS or FAIL line per step.

    tools/online/ctm_session.py --server SRV --exe EXE --out DIR [--port P] [--scenario NAME[,NAME...]] [--frames]
                                [--speed N] [--windows] [--list]

SRV: a host_build.py server (ssx3_server); EXE: a development build's client (ssx3_host, or ssx3_host.exe with
--windows: hidden, the D3D11 back end, run from %TEMP%\\FOLDER (--win-folder); a release build ignores SSX3_TEST_CTL).
DIR: the results (logs, records, frames with --frames: game pictures and disc data, so outside the repos, never
committed). The disc: SSX3_ISO, else tools/.harness/iso_path. Ports P (the hub) and P+1 .. P+5. The clients are driven
by SSX3_HUB_TEST and SSX3_TEST_CTL (pc/testctl.cpp): the pad's presses through the menus, the development autopilot for
the riding. A step that a test switch forces (a score, a Big Challenge's offer or pass) names it in its line. Only this
script's own processes, stopped by PID. Exit 0: every step passed; 1: one failed; 2: it could not run.
"""
import argparse
import json
import os
import re
import shutil
import signal
import socket
import sqlite3
import struct
import subprocess
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import career_rec as CR  # noqa: E402

PLACES = ("Snow Jam", "Metro-City", "Ruthless Ridge", "Intimidator", "Gravitude", "R&B", "Style Mile", "Kick Doubt",
          "Crow's Nest", "Launch Time", "Much-2-Much", "The Junction", "Schizophrenia", "Perpendiculous",
          "Happiness", "Ruthless", "The Throne", "Green Base Station", "Blue Base Station", "Yellow Mid Station",
          "Red Mid Station", "Black Top Station")
T0 = time.monotonic()


class Stop(Exception):
    """The scenario cannot go on."""


class Log:
    """A growing log file read in whole lines; the lines kept, so a wait can look from a mark on."""

    def __init__(self, path):
        self.path, self.at, self.lines, self.part = path, 0, [], b""
        self.reading = threading.Lock()     # (a scenario's threads look in the same log: a line lost or read twice)

    def read(self):
        with self.reading:
            return self.read_now()

    def read_now(self):
        try:
            with open(self.path, "rb") as f:
                f.seek(self.at)
                data = f.read()
        except OSError:
            return self.lines
        self.at += len(data)
        data = self.part + data
        cut = data.rfind(b"\n") + 1
        self.part = data[cut:]
        self.lines += data[:cut].decode("utf-8", "replace").replace("\r", "").splitlines()
        return self.lines

    def mark(self):
        return len(self.read())

    def find(self, rx, since=0):
        for ln in self.read()[since:]:
            m = re.search(rx, ln)
            if m:
                return m
        return None

    def all(self, rx, since=0):
        return [m for m in (re.search(rx, ln) for ln in self.read()[since:]) if m]


class Client:
    """One player's game: a folder of its own (saves, settings, log), its control file, its process; `runs` counts the
    processes (a killed game started again keeps its folder: the same player)."""

    def __init__(self, run, name, character, key="a"):
        self.run, self.name, self.character = run, name, character
        self.sending = threading.Lock()
        self.key = key
        self.dir = run.cdir / f"c{self.key}"
        self.dir.mkdir(parents=True, exist_ok=True)
        (self.dir / "settings.ini").write_text("")
        self.runs, self.proc, self.log, self.shots, self.pid = 0, None, None, 0, None
        self.page = 0                       # a mark in its log: what its pages show from there on

    def path(self, p):
        """P as the client's process names it (a Windows path with --windows)."""
        return self.run.win(p) if self.run.a.windows else str(p)

    def start(self, steps="", **extra):
        self.runs += 1
        log = self.dir / f"log{self.runs}.txt"
        self.ctl, self.stop_ctl = self.dir / "test.ctl", self.dir / "exit.ctl"
        for p in (self.ctl, self.stop_ctl):
            p.unlink(missing_ok=True)
        r = self.run
        env = {"SSX3_ISO": self.path(r.iso), "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null", "SSX3_MOVIES": "0",
               "SSX3_INTRO_MOVIES": "0", "SSX3_NET_LOG": "3600", "SSX3_SAVE_DIR": self.path(self.dir),
               "SSX3_SETTINGS": self.path(self.dir / "settings.ini"), "SSX3_CTL": self.path(self.stop_ctl),
               "SSX3_TEST_CTL": self.path(self.ctl), "SSX3_CRASH_DIR": self.path(self.dir), "SSX3_LOG_FILE": "0",
               "SSX3_ONLINE": "1", "SSX3_ONLINE_HUB": "http", "SSX3_ONLINE_SERVICE": f"{r.host}:{r.a.port}",
               "SSX3_PAD_SCRIPT": "900-+6:start,+300-+6:up,+60-+6:cross",
               "SSX3_PACKS_DIR": self.path(self.dir / "packs"),
               "SSX3_HUB_TEST": steps or f"signin,name:{self.name},signedin", "SSX3_TRACK_AUTOPILOT": "1"}
        if r.a.frames:
            (self.dir / "frames").mkdir(exist_ok=True)
            env.update({"SSX3_GFX": "d3d11" if r.a.windows else "sw", "SSX3_FRAME_DIR": self.path(self.dir / "frames"),
                        "SSX3_FRAME_EVERY": "1000000000", "SSX3_FRAME_WINDOW": "1", "SSX3_WINDOW": r.a.window})
        else:
            env["SSX3_GFX"] = "null"
        if r.a.windows:             # (the hub's test sign-in by name: nothing goes to Windows Credential Manager)
            env["SSX3_ONLINE_NAME"] = self.name
            env["SSX3_VSYNC"] = "0"         # (a hidden window's vsync gives 30 pictures a second: half the inputs late)
            env["SSX3_HUB_TEST"] = env["SSX3_HUB_TEST"].replace(f"signin,name:{self.name},", "")
        env.update({k: str(v) for k, v in extra.items()})
        env.update({k[8:]: v for k, v in os.environ.items() if k.startswith("CTM_ENV_")})   # (CTM_ENV_SSX3_X=1)
        own = f"CTM_ENV{self.key.upper()}_"     # (CTM_ENVB_SSX3_X=1: the second player's game alone)
        env.update({k[len(own):]: v for k, v in os.environ.items() if k.startswith(own)})
        self.log = Log(log)
        if r.a.windows:
            self.proc = r.win_start(self, env, log)
        else:
            e = {k: v for k, v in os.environ.items() if not k.startswith("SSX3_")}
            e.update(env)
            with open(log, "wb") as f:
                self.proc = subprocess.Popen([r.a.exe], env=e, cwd=self.dir, stdin=subprocess.DEVNULL,
                                             stdout=subprocess.DEVNULL, stderr=f)
            self.pid = self.proc.pid
        r.note(f"{self.name}: game {self.runs} started (pid {self.pid})")

    def send(self, *cmds, wait=6):
        """Test control commands (pc/testctl.cpp), waited until the game took them. @return 1 when it did"""
        with self.sending:                      # (a thread's pictures beside the scenario's presses)
            return self.send_now(cmds, wait)

    def send_now(self, cmds, wait):
        end = time.monotonic() + wait
        while self.ctl.exists() and time.monotonic() < end:
            time.sleep(0.05)
        tmp = self.ctl.with_suffix(".tmp")
        tmp.write_text("\n".join(cmds) + "\n")
        os.replace(tmp, self.ctl)
        while time.monotonic() < end:
            if not self.ctl.exists():
                return 1
            if self.proc is None or self.proc.poll() is not None:
                return 0
            time.sleep(0.05)
        return 0

    def alive(self):
        return self.proc is not None and self.proc.poll() is None

    def kill(self):
        """The game gone at once, as a crash or the task manager would take it."""
        if self.alive():
            self.run.kill_pid(self)
            self.proc.wait()
        self.run.note(f"{self.name}: game {self.runs} killed")
        self.proc = None

    def quit(self):
        if self.alive():
            self.stop_ctl.write_text("exit\n")
            try:
                self.proc.wait(25)
            except subprocess.TimeoutExpired:
                self.run.kill_pid(self)
                self.proc.wait()
        code = self.proc.returncode if self.proc is not None else None
        self.proc = None
        return code

    def shot(self, name):
        """The next frame's picture as DIR/shots/NN_NAME_PLAYER.png (--frames)."""
        r = self.run
        if not r.a.frames or not self.alive():
            return
        since = self.log.mark()
        self.shots += 1
        tag = f"{name}_{self.key}"
        self.send(f"shot {tag}")
        m = r.until(lambda: self.log.find(rf"shot {re.escape(tag)}: frame (\d+)", since), 10)
        if not m:
            return
        kind = "window" if r.a.windows else "frame"
        src = self.dir / "frames" / f"{kind}_{int(m.group(1)):06d}.png"
        r.until(lambda: src.exists() and src.stat().st_size > 1000, 5)
        time.sleep(0.2)
        r.shots += 1
        (r.out / "shots").mkdir(exist_ok=True)
        dst = r.out / "shots" / f"{r.shots:03d}_{tag}.png"
        try:
            shutil.copyfile(src, dst)
            src.unlink()
        except OSError as e:
            r.note(f"shot {tag}: {e}")


class Run:
    def __init__(self, a):
        self.a, self.out = a, Path(a.out).resolve()
        self.out.mkdir(parents=True, exist_ok=True)
        self.iso = a.iso
        self.steps, self.hub, self.hublog, self.shots, self.hubs = [], None, None, 0, 0
        self.host, self.cdir, self.wtemp = "127.0.0.1", self.out, None
        if a.windows:
            self.win_setup()
        self.a1, self.b1 = Client(self, a.name_a, a.char_a), Client(self, a.name_b, a.char_b, "b")
        self.c1 = None                      # a third player (scenario third)
        self.solo = False                   # the first player rides alone (solo_start)
        self.still = False                  # nobody rides between two events (wononly)
        self.mem_stop = threading.Event()
        self.member_s = 30                  # the hub's --member-timeout (its default)
        self.event_env = {}                 # the test switches an event under way keeps on its server

    def players(self):
        """The players who ride: both, or the first alone."""
        return [self.a1] if self.solo else [self.a1, self.b1]

    # ---- lines, waits, steps ----

    def note(self, msg):
        line = f"{time.monotonic() - T0:7.1f} {msg}"
        print(line, flush=True)
        with open(self.out / "session.log", "a") as f:
            f.write(line + "\n")

    def step(self, name, ok, detail=""):
        """One checked step: PASS or FAIL with DETAIL, kept for the end's list."""
        self.steps.append((name, bool(ok), detail))
        self.note(f"{'PASS' if ok else 'FAIL'}  {name}" + (f": {detail}" if detail else ""))
        return ok

    def need(self, name, ok, detail=""):
        if not self.step(name, ok, detail):
            raise Stop(name)
        return ok

    def until(self, f, secs, every=0.25):
        end = time.monotonic() + secs
        while True:
            v = f()
            if v:
                return v
            if time.monotonic() > end:
                return v
            time.sleep(every)

    # ---- Windows (cmd.exe through WSL: the exe, its DLLs and the players' folders under %TEMP%\FOLDER) ----

    def win_setup(self):
        r = subprocess.run(["cmd.exe", "/d", "/c", "echo %TEMP%"], cwd="/mnt/c", capture_output=True, text=True)
        self.wtemp = r.stdout.strip()
        base = subprocess.run(["wslpath", "-u", self.wtemp], capture_output=True, text=True).stdout.strip()
        self.wdir = Path(base) / self.a.win_folder
        self.cdir = self.wdir / self.out.name
        shutil.rmtree(self.cdir, ignore_errors=True)
        self.cdir.mkdir(parents=True)
        exe = Path(self.a.exe)
        for p in [exe] + sorted(exe.parent.glob("*.dll")):
            d = self.wdir / p.name
            if not d.exists() or d.stat().st_size != p.stat().st_size or d.stat().st_mtime < p.stat().st_mtime:
                shutil.copyfile(p, d)
        if (exe.parent / "prompts").is_dir():
            shutil.copytree(exe.parent / "prompts", self.wdir / "prompts", dirs_exist_ok=True)
        out = subprocess.run(["ip", "-4", "addr", "show", "eth0"], capture_output=True, text=True).stdout
        self.host = re.search(r"inet (\S+)/", out).group(1)

    def win(self, p):
        return subprocess.run(["wslpath", "-w", str(p)], capture_output=True, text=True).stdout.strip()

    def win_start(self, c, env, log):
        check = os.environ.get("CTM_WIN_CHECK")     # (a command that says whether a game may start: exit 0)
        if check and subprocess.run(["bash", check], capture_output=True).returncode != 0:
            raise Stop("a game of the user's may run: no Windows process started")
        bat = c.dir / "run.bat"
        exe = self.win(self.wdir / Path(self.a.exe).name)
        lines = ["@echo off"] + [f'set "{k}={v}"' for k, v in env.items()] \
            + [f'"{exe}" 2> "{self.win(log)}"', f'echo exit %ERRORLEVEL% > "{self.win(c.dir / "exit.txt")}"']
        bat.write_text("\r\n".join(lines) + "\r\n")
        p = subprocess.Popen(["cmd.exe", "/d", "/c", self.win(bat)], cwd="/mnt/c", stdin=subprocess.DEVNULL,
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        c.pid = None
        want = self.win(c.dir).replace("'", "''")
        for _ in range(20):                          # its Windows pid: by its log's folder in the parent's command line
            time.sleep(0.5)
            q = subprocess.run(["powershell.exe", "-NoProfile", "-Command",
                                "$b = Get-CimInstance Win32_Process | Where-Object { $_.Name -eq 'cmd.exe' -and "
                                f"$_.CommandLine -like '*{want}*' }}; foreach ($x in $b) {{ Get-CimInstance "
                                "Win32_Process -Filter \"ParentProcessId=$($x.ProcessId)\" | Where-Object { $_.Name "
                                "-like 'ssx3*' } | ForEach-Object { $_.ProcessId } }"], cwd="/mnt/c",
                               capture_output=True,
                               text=True).stdout.split()
            if q:
                c.pid = int(q[0])
                break
        return p

    def kill_pid(self, c):
        if not self.a.windows:
            os.kill(c.pid, signal.SIGKILL)
        elif c.pid:
            subprocess.run(["taskkill.exe", "/F", "/PID", str(c.pid)], cwd="/mnt/c", capture_output=True)

    # ---- the hub ----

    def hub_start(self):
        p, a = self.a.port, self.a
        if not self.until(lambda: not self.port_open(p), 70):
            raise Stop(f"port {p} is in use")
        self.hubs += 1
        d = self.out / "hub"
        d.mkdir(exist_ok=True)
        self.ctl = d / "hub.ctl"
        self.ctl.write_text("")
        log = self.out / f"hub{self.hubs}.log"
        env = dict(os.environ, SSX3_ISO=self.iso)
        with open(log, "wb") as f:
            self.hub = subprocess.Popen(
                [sys.executable, str(HERE / "hub_stub.py"), "--exe", a.server, "--bind", self.host, "--port", str(p),
                 "--race-addr", self.host, "--race-bind", self.host, "--race-ports", str(p + 1), "--runs",
                 str(d / "runs"), "--records", str(d / "results.db"), "--state", str(d / "state.json"), "--ctl",
                 str(self.ctl), "--auto-approve", "1", "--keep-runs", "--ctm", "--ctm-ports", f"{p + 2}-{p + 5}",
                 "--max-ctm", "2", "--member-timeout", str(self.member_s),
                 "--ctm-commit", str(a.commit)] + (["--sandbox", str(HERE / "race_sandbox.py")] if a.sandbox else []),
                env=env, stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT)
        self.hublog = Log(log)
        up = self.until(lambda: self.port_open(p), 20)
        self.note(f"hub {self.hubs} (pid {self.hub.pid}) {'up' if up else 'NOT UP'} on {self.host}:{p}")
        if not up:
            raise Stop("the hub did not start")

    def port_open(self, port):
        try:
            socket.create_connection((self.host, port), 1).close()
            return True
        except OSError:
            return False

    def hub_stop(self, kill=False):
        if self.hub is None:
            return
        self.hub.send_signal(signal.SIGKILL if kill else signal.SIGTERM)
        try:
            self.hub.wait(80)               # (a segment still loading: the hub waits --end-grace for its server)
        except subprocess.TimeoutExpired:
            self.hub.kill()
            self.hub.wait()
        self.note(f"hub {self.hubs} stopped (exit {self.hub.returncode})")
        self.hub = None

    def hub_cmd(self, *lines):
        since = self.hublog.mark()
        self.ctl.write_text("\n".join(lines) + "\n")
        self.until(lambda: self.hublog.find(r"ctl: ", since), 5)

    def server_env(self, **kv):
        """The next segments' servers' test variables: KIND_NAME=value as event__SSX3_X='1' ("" takes it out)."""
        self.hub_cmd("ctm-env clear", *[f"ctm-env {k.replace('__', ':', 1)}={v}" for k, v in kv.items() if v != ""],
                     *[f"ctm-env event:{k[9:]}={v}" for k, v in os.environ.items() if k.startswith("CTM_ENVS_")])

    # ---- the session as the hub's log tells it ----

    def segment(self):
        """The newest segment: (its number, kind, location, start, riders, server pid, its log's path), or None."""
        ms = self.hublog.all(r"ctm (\d+): segment (\d+) \((\w+) at location (\d+), start (-?\d+), (\d) rider\(s\)\) "
                             r"server pid (\d+) on .*; log (\S+)")
        if not ms:
            return None
        g = ms[-1].groups()
        return {"id": int(g[0]), "number": int(g[1]), "kind": g[2], "location": int(g[3]), "start": int(g[4]),
                "riders": int(g[5]), "pid": int(g[6]), "log": g[7], "dir": os.path.dirname(g[7])}

    def server_log(self):
        s = self.segment()
        if s is None:
            return Log("/nonexistent")
        if getattr(self, "_slog", None) is None or self._slog.path != s["log"]:
            self._slog = Log(s["log"])
        return self._slog

    def next_segment(self, after, secs=90):
        """The first segment newer than AFTER (a segment() or None), its server up. @return it, or None"""
        n = -1 if after is None else after["number"]
        i = -1 if after is None else after["id"]

        def newer():
            s = self.segment()
            return s if s and (s["id"] != i or s["number"] > n) else None
        s = self.until(newer, secs)
        if s:
            self.until(lambda: self.server_log().find(r"server: listening on"), 30)
        return s

    def linger(self, seg, secs):
        """Segment SEG's server held still for SECS as its race is over (SIGSTOP), as a slow machine's: the hub says
        the segment runs, and that it has ended, for so long (round LODGE2: the partner's game took it again)."""
        log = Log(seg["log"])
        if not self.until(lambda: log.find(r"^\[race\] race \d+ over after"), 90, 0.02):
            return self.note(f"  segment {seg['number']} did not end")
        try:
            os.kill(seg["pid"], signal.SIGSTOP)
            time.sleep(secs)
            os.kill(seg["pid"], signal.SIGCONT)
        except OSError as e:
            self.step(f"segment {seg['number']}'s server held for {secs} s after its race", False, str(e))

    def ticks(self, seg=None):
        """The newest race tick segment SEG's server (default the newest) logged, -1 before its start."""
        seg = seg or self.segment()
        ms = Log(seg["log"]).all(r"^\[net\] tick (\d+):") if seg else []
        return int(ms[-1].group(1)) if ms else -1

    def ridden(self, seg, secs=120):
        """Whether segment SEG's race started with every rider's game in it, no bot riding. @return its first line"""
        self.until(lambda: self.server_log().find(r"^\[net\] tick 0:") or not self.running(seg), secs)
        m = self.server_log().find(r"^\[net\] tick 0:.*")
        if m and seg["kind"] == "world" and seg["riders"] == 2:
            self.apart(seg)
        return bool(m) and not re.search(r"bot [1-9]", m.group(0))

    def places(self, c):
        """Both riders' places now as client C has them (the test control's `where`): [(location, x, y, z)] or []."""
        since = c.log.mark()
        c.send("where")
        rx = r"rider (\d) at location (-?\d+), \((-?\d+) (-?\d+) (-?\d+)\)"
        self.until(lambda: len(c.log.all(rx, since)) > 1, 2, 0.05)
        return [tuple(int(x) for x in m.groups()[1:]) for m in c.log.all(rx, since)[:2]]

    def apart(self, seg):
        """How far apart a co-op world's riders stand at its start (round K16: noted, never a step)."""
        p = self.places(self.a1)
        if len(p) == 2:
            d = sum((p[0][i] - p[1][i]) ** 2 for i in (1, 2, 3)) ** 0.5
            self.note(f"  the two start {d:.0f} units apart at {PLACES[seg['location']]}, start {seg['start']} "
                      f"(tick {self.ticks(seg)})")

    def running(self, seg):
        return Path(f"/proc/{seg['pid']}").exists()

    # ---- the store against the servers' commits ----

    def careers(self):
        """Each account's career row by rider name."""
        db = sqlite3.connect(f"file:{self.out / 'hub' / 'results.db'}?mode=ro", uri=True)
        db.row_factory = sqlite3.Row
        out = {}
        try:
            names = self.names()
            for r in db.execute("SELECT * FROM careers"):
                com = [dict(x) for x in db.execute("SELECT * FROM career_commits WHERE account_id = ? ORDER BY seq",
                                                   (r["account_id"],))]
                out[names.get(r["account_id"], r["account_id"])] = dict(dict(r), commits=com)
        finally:
            db.close()
        return out

    def record_places(self, seg):
        """Event segment SEG's human riders in the hub's records, once there: [(slot, place, ms, score, dnf)]."""
        def read():
            db = sqlite3.connect(f"file:{self.out / 'hub' / 'results.db'}?mode=ro", uri=True)
            try:
                return db.execute("SELECT slot, place, time_ms, score, dnf FROM race_riders WHERE run_key = ? AND "
                                  "account_id IS NOT NULL ORDER BY slot", (os.path.basename(seg["dir"]),)).fetchall()
            finally:
                db.close()
        return self.until(read, 30, 0.5) or []

    def names(self):
        try:
            st = json.loads((self.out / "hub" / "state.json").read_text())
        except (OSError, ValueError):
            return {}
        out = {int(m.group(1)): m.group(2) for m in self.hublog.all(r"account (\d+): (\w+)$")}   # (a test sign-in's)
        out.update({int(a["id"]): a.get("name") for a in st.get("accounts", []) if isinstance(a, dict) and "id" in a})
        return out

    def store_check(self, label):
        """No commit lost, none twice: each career's chain whole from its first commit to its head (each commit made on
        the one before), every server's commit file in the store once, in order, and the head its rider's newest.
        Round K18: each of them one career for its account (the ten records the same but for the riders' own)."""
        rows, bad, files, stored = self.careers(), [], {}, 0
        for d in sorted((self.out / "hub" / "runs").glob("ctm*")):
            for f in (d / "out").glob("career-*.ssx3car"):
                try:
                    c = CR.parse(f.read_bytes())
                except (OSError, ValueError) as e:
                    bad.append(f"{f.parent.parent.name}/{f.name}: {e}")
                    continue
                files[(d.name, c["seq"], c["slot"])] = c["hash"].hex()
                if not CR.shared(c["records"]):
                    bad.append(f"{f.parent.parent.name}/{f.name}: not one career for the account")
        for name, r in rows.items():
            if not CR.shared(r["records"]):
                bad.append(f"{name}: the stored career is not one for the account")
            prev, seen = None, set()
            for k, c in enumerate(r["commits"]):
                if c["seq"] != k:
                    bad.append(f"{name}: commit {k} is numbered {c['seq']}")
                if k and c["hash_before"] != prev:
                    bad.append(f"{name}: commit {k} was not made on the one before")
                prev = c["hash_after"]
                if c["kind"] in ("interim", "segment"):
                    n = json.loads(c["delta"] or "{}").get("commit")
                    if (c["run_key"], n) in seen:
                        bad.append(f"{name}: {c['run_key']} commit {n} stored twice")
                    seen.add((c["run_key"], n))
                    if c["hash_after"] not in [h for (d, s, _), h in files.items() if d == c["run_key"] and s == n]:
                        bad.append(f"{name}: {c['run_key']} commit {n} is not its server's file")
                    stored += 1
            if prev != r["hash"]:
                bad.append(f"{name}: the career is not at its last commit")
        have = {(c["run_key"], json.loads(c["delta"] or "{}").get("commit"), c["hash_after"])
                for r in rows.values() for c in r["commits"]}
        lost = [f"{d} commit {n} slot {s}" for (d, n, s), h in sorted(files.items())
                if (d, n, h) not in have and not self.live(d)]
        bad += [f"a server's commit not stored: {x}" for x in lost]
        return self.step(f"store: {label}", rows and not bad, "; ".join(bad[:6]) if bad else
                         f"{len(rows)} careers, {stored} segment commits, {len(files)} server files, chains whole")

    def live(self, run_key):
        s = self.segment()
        return s is not None and os.path.basename(s["dir"]) == run_key and Path(f"/proc/{s['pid']}").exists()

    def summary(self, name):
        """Rider NAME's career summary: the account's part and its session's character's own (round K18)."""
        r = self.careers().get(name)
        c = self.a1 if name == self.a1.name else self.b1
        return self.of_rider(json.loads(r["summary"]), c.character) if r else {}

    @staticmethod
    def of_rider(summ, character):
        return {**summ["account"], **summ["characters"][CR.CHARACTERS[character].lower()]}

    def hashes(self, label, gone=None):
        """Every client's state hashes against the servers' so far: none different, no desync; round K18: every career a
        client made at a commit is one its server wrote. (Not at the server's goodbye, "the segment's end": a client
        that hears it first is some ticks past the server's last commit; what it predicted there is never stored. Nor
        what GONE, a client cut off as its event ended, wrote as it left: "a quit in heat H ...".)"""
        n = bad = des = 0
        for c in (self.a1, self.b1):
            for p in sorted(c.dir.glob("log*.txt")):
                text = p.read_text(errors="replace")
                for m in re.finditer(r"client at tick .*hashes (\d+) checked, (\d+) bad", text):
                    n, bad = n + int(m.group(1)), bad + int(m.group(2))
                des += len(re.findall(r"DESYNC", text))
        def servers():
            return {m for p in (self.out / "hub" / "runs").glob("ctm*/server.log") for m in re.findall(
                r"commit \d+ kind \w+ tick .* base \w+ hash (\w{64})", p.read_text(errors="replace"))}
        mine = [m for c in (self.a1, self.b1) for p in c.dir.glob("log*.txt") for m in re.findall(
            r"commit \d+ tick -?\d+ slot \d hash (\w{64}) \((?!the segment's end" +
            (r"|a quit in heat \d+ of the segment \(the event not decided" if c is gone else "") + r").*a client",
            p.read_text(errors="replace"))]
        self.until(lambda: set(mine) <= servers(), 5)       # (a client runs ahead: the server's line may be on its way)
        theirs = servers()
        self.step(f"the clients' careers at each commit are the servers': {label}", mine and set(mine) <= theirs,
                  f"{len(mine)} commits, {len(set(mine) - theirs)} other")
        left = late = 0
        for p in (self.out / "hub" / "runs").glob("ctm*/server.log"):
            text = p.read_text(errors="replace")
            for g in re.findall(r"DESYNC \d+ at tick \d+ \(groups (\w+)\)", text):
                des, late = des + (int(g, 16) != 0), late + (int(g, 16) == 0)   # (no group: a correction past the
            left += len(re.findall(r"(?i)leaver|finish.?clock", text))  # (an online event's rules, MODES_ONLINE.md 30
        self.step(f"no career segment ended by the leavers' rule or the finish clock: {label}", not left,   # and on:
                  f"{left} lines")                                                                         # never here)
        if late:                                # ring after a cut link: the client asked for the state again)
            self.note(f"  {late} resynchronised after a correction too old for the ring (no state differed)")
        return self.step(f"hashes: {label}", n and not bad and not des, f"{n} checked, {bad} bad, {des} desync lines")

    def bodies(self, label, seg, marks):
        """Every heat of the event segment SEG started with each computer rider (and podium actor) in its own
        character's body, on the server and on every client (round HEATBODY): one model a character, none for two (heat
        1's riders are always made for it). MARKS: {client: its log's line before}."""
        counts, riders, wrong, own, of = {}, 0, [], {}, {}      # (each character's model, and whose each model is)
        logs = [("server", Log(seg["log"]), 0)] + [(c.name, c.log, marks[c.name]) for c in self.players()]
        for who, log, since in logs:
            n, restarted, part = 0, False, None
            for x in [*log.read()[since:], "[race] start: the log's end"]:
                if re.search(r"^\[race\] heat \d+: the event restarts", x):
                    restarted = True
                elif re.search(r"^\[race\] barrier: in", x):
                    part = []
                elif part is not None and "[ctm] body: " in x:
                    part.append(x.split("body: ", 1)[1].strip())
                elif part is not None and re.search(r"^\[race\] start:", x):
                    if part or restarted or who == "server":        # (a client's log has the worlds' starts too)
                        n += 1
                        wrong += [] if part else [f"{who}, heat start {n}: no body looked at"]
                        for y in part:
                            m = re.match(r"rider (\d).* \((character \d+, cheat \d+)\): model (\w+)", y)
                            if not m:
                                continue
                            riders, k, c, b = riders + 1, *m.groups()
                            if own.setdefault(c, b) != b or of.setdefault(b, c) != c:
                                wrong.append(f"{who}, heat start {n}: rider {k} ({c}) in the body of {of.get(b, '?')}")
                    restarted, part = False, None
            counts[who] = n
        self.step(f"each computer rider in its own body at every heat's start: {label}",
                  riders and not wrong and len(set(counts.values())) == 1,
                  f"heat starts {counts}, {riders} bodies; {'; '.join(wrong[:6]) or 'all right'}")

    # ---- what the evening costs: memory, handles, disk (DIR/usage.csv, a line a minute) ----

    def usage_start(self):
        self.usage = []
        threading.Thread(target=self._usage, daemon=True).start()

    def _usage(self):
        def of(pid):                            # (resident MB, private MB, open files, threads)
            try:
                text = Path(f"/proc/{pid}/status").read_text()
                rss = int(re.search(r"VmRSS:\s+(\d+)", text).group(1)) / 1024
                anon = int(re.search(r"RssAnon:\s+(\d+)", text).group(1)) / 1024
                return rss, anon, len(os.listdir(f"/proc/{pid}/fd")), int(re.search(r"Threads:\s+(\d+)", text).group(1))
            except (OSError, AttributeError):
                return 0, 0, 0, 0

        def size(p):
            n = 0
            for d, _, fs in os.walk(p):
                for f in fs:
                    try:
                        n += os.lstat(os.path.join(d, f)).st_size
                    except OSError:
                        pass
            return n / 1e6
        with open(self.out / "usage.csv", "a") as out:
            out.write("s,segment,tick,who,rss_mb,private_mb,files,threads,disk_mb\n")
            while not self.mem_stop.wait(60):
                seg = self.segment()
                t = f"{time.monotonic() - T0:.0f},{seg['number'] if seg else 0},{self.ticks(seg) if seg else 0}"
                rows = [("hub", self.hub.pid if self.hub else 0, self.out / "hub")]
                rows += [("server", seg["pid"], seg["dir"])] if seg else []
                rows += [(c.name, c.pid or 0, c.dir) for c in (self.a1, self.b1) if not self.a.windows]
                for who, pid, d in rows:
                    m = of(pid)
                    self.usage.append((time.monotonic() - T0, who, m, int(t.split(",")[2])))
                    out.write(f"{t},{who},{m[0]:.1f},{m[1]:.1f},{m[2]},{m[3]},{size(d):.1f}\n")
                out.flush()

    # ---- the start and the end ----

    def begin(self):
        self.hub_start()
        self.server_env()                   # (CTM_ENVS_SSX3_X=1: the events' servers', as CTM_ENV_SSX3_X=1 the games')
        self.usage_start()
        a, b = self.a1, self.b1
        for c in (b, a):                    # (the friend has to be known to the service when it is asked for)
            c.start(f"signin,name:{c.name},signedin" + (f",friend:{b.name}" if c is a else f",accept:{a.name}")
                    + ",friends:1" + (f",invite:{b.name}" if c is a else ",acceptinvite") + ",party:2")
            self.until(lambda c=c: c.log.find(r"http: signed in to") or not c.alive(), 90)
        for c in (a, b):
            ok = self.until(lambda c=c: c.log.find(r"SSX3_HUB_TEST: party:2$") or not c.alive(), 150)
            self.need(f"{c.name} signs in, a friend, a party of two (the hub's menus)", ok and c.alive())
        self.start_careers()

    def new_career(self):
        """A new career's file and its totals, made by the server as the hub's job makes them. @return (bytes, dict)"""
        d = self.out / "new_career"
        shutil.rmtree(d, ignore_errors=True)
        (d / "server").mkdir(parents=True)
        slot = "slot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name " + "0" * 24
        (d / "race.txt").write_text("ssx3race 1\nlocation 0\npath 2\nmode 0\nevent 0\ndifficulty 0\nrace_time 0\n"
                                    "bam 1\n"
                                    "humans 1\nmission 0\nai 0\nriders 1\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\n"
                                    "seed 0x00000001\nintro 0\nrider_streams 1\nstats_max 1\n" + slot + "\n")
        env = {k: v for k, v in os.environ.items() if not k.startswith("SSX3_")}
        env.update({"SSX3_ISO": self.iso, "SSX3_RACE": str(d / "race.txt"), "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null",
                    "SSX3_GFX": "null", "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0",
                    "SSX3_SAVE_DIR": str(d / "server"),
                    "SSX3_SETTINGS": str(d / "server" / "settings.ini"), "SSX3_CRASH_DIR": str(d),
                    "SSX3_CTM_NEW_CAREER": str(d / "new.ssx3car")})
        text = subprocess.run([self.a.server], env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                              stderr=subprocess.PIPE, timeout=120).stderr.decode("ascii", "replace")
        return (d / "new.ssx3car").read_bytes(), CR.totals_of(re.search(r"\[ctm\] totals (.*)", text).group(1))

    def start_careers(self):
        """--career-a / --career-b (a test switch): each account's career starts on a file, or on craft()'s preset."""
        for c, what in ((self.a1, self.a.career_a), (self.b1, self.a.career_b)):
            if not what or what == "new":
                continue
            p = Path(what)
            if what in ("peaks", "last", "eve"):
                data, totals = self.new_career()
                p = self.out / f"start_{c.name}.ssx3car"
                p.write_bytes(craft(data, what, totals, c.character))
            since = self.hublog.mark()
            self.hub_cmd(f"ctm-career {c.name} {p}")
            m = self.until(lambda: self.hublog.find(r"ctl: .*ctm-career.*", since), 5)
            self.note(f"  {c.name}'s career starts as {what} (a test switch): {m.group(0)[-60:] if m else 'NOT TAKEN'}")

    def end(self):
        self.mem_stop.set()
        for c in (self.a1, self.b1, self.c1):
            if c is not None and c.proc is not None:
                self.note(f"{c.name}: game exit {c.quit()}")
        self.hub_stop()
        for p in {m.group(1) for n in range(1, self.hubs + 1)
                  for m in Log(self.out / f"hub{n}.log").all(r"server pid (\d+)")}:   # (the hub's servers, by its log)
            try:
                if self.a.server in Path(f"/proc/{p}/cmdline").read_text():
                    os.kill(int(p), signal.SIGTERM)
            except (OSError, ValueError):
                pass
        bad = [s for s in self.steps if not s[1]]
        self.note(f"{len(self.steps) - len(bad)} of {len(self.steps)} steps passed" + (": FAILED: " + ", ".join(
            s[0] for s in bad) if bad else ""))
        return 1 if bad or not self.steps else 0


# ---- a start career of a test's making (round K16) ------------------------------------------------------------------

PEAK2_LOCK, PEAK3_LOCK, ALL_LOCKS = 1 << 12, 1 << 13, 0xFFFC0      # cBECharProfileDB's flags (career_rec.py)
EVE_MEDALS = (3, 7, 20, 23)             # "eve": Peak 1's points run, its rival's points, Crow's Nest, The Junction
LAST_EVENT = 22                         # the "last" preset's one medal to win: Much-2-Much's Big Air (a score type)


def craft(data, preset, totals, character):
    """A new career's file DATA with CHARACTER's record as PRESET has it (a test switch, never a player's):
    "peaks": the three peaks and all their events open, no medal, attributes 40, $400,000;
    "last": the mountain done but for LAST_EVENT's medal: gold elsewhere (the backcountry's events silver: any medal
    counts there), every collectible and Big Challenge (TOTALS: career_rec's), the highlights, attributes 55;
    "eve": Peak 1's Freestyle trophy but for R&B's medal, Peaks 2 and 3 locked, $5,000, attributes 40 (round K18).
    The account's part in all ten records (CR.share)."""
    c = CR.parse(data)
    rec = bytearray(c["records"])
    b = character * CR.RECORD
    peaks, col = totals["peaks"], totals["collectibles"]
    flags = struct.unpack_from("<I", rec, b + 0x278)[0]
    struct.pack_into("<I", rec, b + 0x278, flags & ~ALL_LOCKS | (PEAK2_LOCK | PEAK3_LOCK if preset == "eve" else 0))
    struct.pack_into("<i", rec, b, 0)                           # (not its first ride)
    rec[b + 0xBDF:b + 0xBE6] = bytes([55 if preset == "last" else 40] * 7)
    struct.pack_into("<iI", rec, b + 0xAC4, 400000, 400000)
    struct.pack_into("<I", rec, b + 0xACC, (1 << 22) - 1)       # (every place seen: no first visits' intros)
    if preset == "eve":
        struct.pack_into("<iI", rec, b + 0xAC4, 5000, 5000)
        for t in EVE_MEDALS:
            struct.pack_into("<bbHI", rec, b + 0xAD0 + 8 * t, 1, 1, 1, 1000)
        struct.pack_into("<I", rec, b + 0xBA4, sum(t >= 17 for t in EVE_MEDALS))
    if preset == "last":
        struct.pack_into("<iI", rec, b + 0xAC4, 100000, 2000000)
        counts = [[0, 0] for _ in range(3)]
        for t in range(CR.SCORE_TYPES):
            if t == LAST_EVENT:
                continue
            struct.pack_into("<bbHI", rec, b + 0xAD0 + 8 * t, 1, 2 if t < 12 else 1, 0 if t < 12 else 1,
                             0 if t in CR.LOWER_BETTER else 1000)
            if t >= 12:
                counts[peaks[t - 12]][t >= 17] += 1
        for p in range(3):
            struct.pack_into("<II", rec, b + 0xBA0 + 8 * p, *counts[p])
        for loc in range(min(len(col), CR.LOCATIONS)):
            n = max(col[loc], 0)
            struct.pack_into("<bxxxQ", rec, b + 4 + 12 * loc, n, (1 << n) - 1)
        for m in range(CR.MISSIONS):
            w = struct.unpack_from("<I", rec, b + 0x118 + 4 * m)[0]
            struct.pack_into("<I", rec, b + 0x118 + 4 * m, (w & ~1) | 8)
        rec[b + 0xBB8:b + 0xBC0] = bytes([3] * 8)
    ext = data[CR.HEADER + CR.CAREER:]
    return CR.build(CR.share(bytes(rec), character), ext)


# ---- the scenarios ---------------------------------------------------------------------------------------------------

CLICK = "press:confirm"


def career_page(r, c, rider=True):
    """C's career page from the Play tab, its rider picked with the page's own row."""
    since = c.log.mark()
    c.send("hub ctm:open")
    ok = r.until(lambda: c.log.find(r"ui: the career page opens", since) or not c.alive(), 30)
    r.need(f"{c.name} opens Conquer the Mountain from the Play tab", ok and c.alive())
    time.sleep(1.5)
    if rider:                                   # (the page starts on the Riders list's first rider: Zoe)
        n = (c.character - 4) % 10
        c.send("hub focus:rider," + ",".join(["press:right"] * n if n <= 5 else ["press:left"] * (10 - n))
               if n else "say the page's rider")
        time.sleep(1.0 + 0.6 * min(n, 10 - n))


def ride_together(r):
    """A party of two starts a co-op session from the career page; the first segment is ridden by both."""
    a, b = r.a1, r.b1
    career_page(r, a)
    a.shot("career_page")
    since = b.log.mark()
    a.send("hub focus:together," + CLICK)
    r.need("the partner gets the invite", r.until(lambda: b.log.find(r"career: an invite to ride together", since), 15))
    time.sleep(1.0)
    a.shot("waiting_for_partner")
    b.shot("invited")
    career_page(r, b)
    b.shot("career_page_join")
    b.send("hub focus:together," + CLICK)
    s = r.next_segment(None, 90)
    r.need("the first segment is a co-op world", s and s["kind"] == "world" and s["riders"] == 2,
           f"{PLACES[s['location']]}, start {s['start']}" if s else "none started")
    r.need("both ride it", r.ridden(s))
    return s


def start(r):
    """Sign-in, friends, a party, and the ride together from the Play tab: the first world segment."""
    r.begin()
    ride_together(r)
    time.sleep(3)
    for c in (r.a1, r.b1):
        c.shot("first_world")


RACES, SLOPES, AIRS, PIPES = range(0, 5), range(5, 8), range(8, 11), range(11, 14)
EVENTS = {4: "Rival Race", 5: "Rival Freestyle", 6: "Peak 1 Race", 7: "Peak 2 Race", 8: "All Peaks Race",
          9: "Peak 1 Freestyle", 10: "Peak 2 Freestyle", 11: "All Peaks Freestyle"}


def map_event(loc):
    """The game event of course LOC on the Transport map (0 a Race, 1 Slopestyle, 2 Super Pipe, 3 Big Air)."""
    return 0 if loc in RACES else 1 if loc in SLOPES else 3 if loc in AIRS else 2


def propose(r, who, loc, event, answer="cross", shots=""):
    """WHO's Transport (the map's Yes) and the partner's pad on its card: "cross", "triangle" or "" (no answer).
    @return the server log's mark before it"""
    other = r.b1 if who is r.a1 else r.a1
    log = r.server_log()
    mark = log.mark()
    who.send(f"transport {loc} {event}")
    if r.solo or not r.until(lambda: log.find(r"proposes a Transport", mark), 8):
        return mark
    time.sleep(1.2)
    if shots:
        who.shot(shots + "_asking")
        other.shot(shots + "_asked")
    if answer:
        other.send(f"press {answer}")
    return mark


def go(r, who, loc, event=-1, shots="", kind=None, secs=60):
    """A Transport proposed and accepted: the next segment, ridden by both. @return it, or None"""
    was = r.segment()
    for _ in range(3):                          # (the autopilot's jump may have answered another card meanwhile)
        propose(r, who, loc, event, "cross", shots)
        seg = r.next_segment(was, 25)
        if seg:
            break
        time.sleep(3)
    name = f"Transport to {PLACES[loc]}" + (f", {event_name(loc, event)}" if event >= 0 else "") \
        + ("" if r.solo else ", accepted")
    n = len(r.players())
    ok = seg and seg["location"] == loc and seg["riders"] == n and seg["kind"] == (kind or ("event" if event >= 0
                                                                                              else "world"))
    if not r.step(name, ok, "" if ok else str(seg)):
        return None
    if shots:
        for c in r.players():
            r.until(lambda c=c: c.log.find(r"loading: pc/ui's loading screen", len(c.log.lines) - 60), 15, 0.05)
        time.sleep(0.3)
        for c in r.players():
            c.shot(shots + "_loading")
    if not r.step(f"{'RiderA rides' if r.solo else 'both ride'} segment {seg['number']} ({seg['kind']} at "
                  f"{PLACES[loc]})", r.ridden(seg)):
        return None
    return seg


def gate(r, loc, shots=""):
    """The world at course LOC, then the first rider at its event gate (a test switch: the ride into its box) and the
    partner's Join on the card: the event's segment, ridden by both. @return it, or None"""
    a, b = r.a1, r.b1
    r.server_env(world__SSX3_CTM_GATE_ASK_TEST="900:0")
    for c in (a, b):
        c.send("env SSX3_CTM_GATE_ASK_TEST=900:0")
    was = go(r, b, loc)
    keep = {k: v for k, v in r.event_env.items()}
    r.server_env(**keep)
    for c in (a, b):
        c.send("env SSX3_CTM_GATE_ASK_TEST=")
    if not was:
        return None
    # (rider 0's, the switch's: the other may have started beside a gate and asked already)
    ask = r.until(lambda: r.server_log().find(r"rider 0 at an event gate \(mode"), 40)
    time.sleep(1.0 / r.a.speed)     # (the answer is due in 600 ticks: 10 s, 2.5 s at --speed 4)
    if shots:
        a.shot(shots + "_gate_waits")
        b.shot(shots + "_gate_asked")
    b.send("press cross")
    seg = r.next_segment(was, 30)
    ok = ask and seg and seg["kind"] == "event" and seg["location"] == loc and seg["riders"] == 2
    if not r.step(f"the gate at {PLACES[loc]} (a test switch), the partner joins", ok, "" if ok else str(seg)):
        return None
    if shots:
        time.sleep(1.5)
        a.shot(shots + "_loading")
    return seg if r.step(f"both ride segment {seg['number']} (event at {PLACES[loc]})", r.ridden(seg)) else None


def tricks(r, seg):
    """While SEG runs: a jump with a grab or a spin by each player's pad every 8 s, the autopilot between them (the
    second player a few more: a duel's scores are never the same)."""
    n, log = 0, Log(seg["log"])                 # (its own: this is another thread)
    while r.running(seg) and not log.find(r"\[ctm\] event over"):
        for k, c in enumerate(r.players()):
            if c.alive() and (k or n % 4):
                c.send("press cross.cross.cross.cross.none." + ("l1.l1.l1.l1.l1.l1" if n % 2 else
                                                                 "left.left.left.left.left.left") + " 5", wait=1)
        n += 1
        time.sleep(8)


def counter_shots(r, seg, shots):
    """While SEG runs: a picture of each of the first three collectibles taken (its counter stands at the top left for a
    moment: what else is there then)."""
    log, n = Log(seg["log"]), 0
    while n < 3 and r.running(seg):
        m = log.all(r"co-op: rider (\d) took collectible")
        if len(m) > n:
            n = len(m)
            r.players()[int(m[-1].group(1))].shot(shots + "_flake")
        time.sleep(0.1)


def event_name(loc, event):
    return EVENTS.get(event) or ("Race", "Slopestyle", "Super Pipe", "Big Air")[map_event(loc)]


def ride_event(r, who, loc, event, scores=None, limit=2700, want_medal=None, shots="", by_gate=False,
               seg=None):
    """The event at LOC from its Transport (SEG: it runs already) to the mountain again: its heats, its end, both
    records right."""
    label = f"{event_name(loc, event)} at {PLACES[loc]}"
    marks = None if seg else {c.name: c.log.mark() for c in r.players()}
    if scores:                                  # (the points of each heat forced on the server and both clients alike)
        r.event_env = {"event__SSX3_CTM_TEST_SCORES": scores[0], "event__SSX3_CTM_TEST_SCORES1": scores[1]}
        r.server_env(**r.event_env)
        for c in r.players():
            c.send(f"env SSX3_CTM_TEST_SCORES={scores[0]}", f"env SSX3_CTM_TEST_SCORES1={scores[1]}")
    before = {c.name: r.summary(c.name) for c in r.players()}
    seg = seg or (gate(r, loc, shots) if by_gate else go(r, who, loc, event, shots))
    if not seg:
        return None
    if r.still:
        for c in r.players():
            c.send("auto 1")
    log, heats, t0 = r.server_log(), 0, time.monotonic()
    if event in (5, 9, 10, 11) and not scores:  # (points without a switch: the pad's own jumps, grabs and spins)
        threading.Thread(target=tricks, args=(r, seg), daemon=True).start()
    if shots:
        threading.Thread(target=counter_shots, args=(r, seg, shots), daemon=True).start()
    while True:
        r.until(lambda: len(log.all(r"\[ctm\] event heat (\d+)")) > heats or log.find(r"\[ctm\] event over")
                or not r.running(seg) or time.monotonic() - t0 > limit, limit, 0.5)
        ms = log.all(r"\[ctm\] event heat (\d+) \(segment heat (\d+)\) over at race tick (\d+): place (\d+), "
                     r"(\w+) (-?\d+)")
        for m in ms[heats:]:
            r.note(f"  heat {m.group(1)}: place {m.group(4)}, {m.group(5)} {m.group(6)}")
            time.sleep(1.0)
            if shots:
                for c in r.players():
                    c.shot(f"{shots}_heat{m.group(2)}")
                time.sleep(2.5)                 # (the standings, come in)
                for c in r.players():
                    c.shot(f"{shots}_heat{m.group(2)}_table")
        heats = max(heats, len(ms))
        if log.find(r"\[ctm\] event over") or not r.running(seg) or time.monotonic() - t0 > limit:
            break
    over = log.find(r"\[ctm\] event over: (.*)")
    if shots:
        time.sleep(1.0)
        for c in r.players():
            c.shot(shots + "_end")
        since = {c.name: c.log.mark() - 40 for c in r.players()}    # (read first: its older lines have an older end)
        for c in r.players():                   # (the podium's picture: round COFLOW)
            m = r.until(lambda c=c: c.log.find(r"the podium plays|no podium \(", since[c.name]), 20, 0.05)
            if m and "plays" in m.group(0):
                time.sleep(1.5)
                c.shot(shots + "_podium")
        for c in r.players():                   # (the podium, what this rider was given, then the game's list of the
            r.until(lambda c=c: c.log.find(r"the results: overlay (11|16|22) on top", since[c.name]), 45, 0.1)
        time.sleep(1.5)                         # riders: Cross leaves each)
        for c in r.players():
            if c.log.find(r"the results: overlay 16 on top", since[c.name]):
                c.shot(shots + "_awards")
                c.send("press cross")
        for c in r.players():
            r.until(lambda c=c: c.log.find(r"the results: overlay (11|22) on top", since[c.name]), 20, 0.1)
        time.sleep(1.5)
        for c in r.players():
            c.shot(shots + "_list")
        if len(r.players()) == 2:               # (round COSCREEN: the list stays until both are done)
            a, b = r.players()
            a.send("press cross")
            t1 = time.monotonic()
            told = r.until(lambda: b.log.find(r'results: "Continue", ".* is ready"', since[b.name]), 8, 0.05)
            took = time.monotonic() - t1
            time.sleep(max(0.5, 3 - took))
            a.shot(shots + "_list_waits")
            b.shot(shots + "_list_ready")
            left = a.log.find(r"back to the menus.*", since[a.name])
            r.step("the results wait for the partner", told and not left,
                   f"the partner told after {took:.1f} s; " + (left.group(0) if left else "still up"))
            b.send("press cross")
            r.step("both done: both leave", all(r.until(lambda c=c: c.log.find(
                r"back to the menus \(both players are done", since[c.name]), 6, 0.1) for c in (a, b)), "")
    for c in r.players():
        c.send("press cross.none.cross.none.cross 40")
        if r.still or shots:                    # (nobody rides on from the course's bottom: at Crow's Nest it is the
            c.send("auto 0")                    # gate's box, and the autopilot's jump would start the event again)
    if shots:                                   # (our results screen, as the menus load behind it)
        for c in r.players():
            r.until(lambda c=c: c.log.find(r"back to the menus: the front end is loaded", since[c.name]), 45, 0.1)
            c.shot(shots + "_results")
    text = over.group(1) if over else "no end line"
    ok = r.step(f"{label} ridden to its end", over, f"{heats} heat(s) in {time.monotonic() - t0:.0f} s; {text[:150]}")
    if marks and event < 4:                     # (a duel and a peak's run have no computer riders)
        r.bodies(label, seg, marks)
    nxt = r.next_segment(seg, 60)
    if nxt and nxt["kind"] == "event" and "missed its goal" in text:
        r.step("a missed run starts again from the top", nxt["riders"] == len(r.players()) and r.ridden(nxt), "")
        if want_medal is False:
            return None
        return ride_event(r, who, loc, event, scores, limit, want_medal, shots, seg=nxt)
    r.step("the mountain again after it", nxt and nxt["kind"] == "world" and nxt["riders"] == len(r.players())
           and r.ridden(nxt),
           f"{PLACES[nxt['location']]}, start {nxt['start']}" if nxt else "no segment")
    if shots:                                   # (both sit at the course's start until their players get up)
        for c in r.players():
            c.shot(shots + "_start")
            if not r.still:
                c.send("auto 1")
    if scores:
        r.event_env = {}
        r.server_env()
        for c in r.players():
            c.send("env SSX3_CTM_TEST_SCORES=", "env SSX3_CTM_TEST_SCORES1=")
    medals = {}
    for c in r.players():
        now = r.summary(c.name)
        medals[c.name] = medal_change(before[c.name], now)
        r.note(f"  {c.name}: money ${before[c.name].get('money')} -> ${now.get('money')}, medals {medals[c.name]}")
    if want_medal is not None:
        r.step(f"{label}: a medal in {"the career" if r.solo else "both careers"}", all(medals.values()), str(medals))
    r.store_check(f"after {label}")
    return text if ok else None


def medal_change(a, b):
    """The medals of summary B that A lacks: {score type: medal}."""
    x, y = a.get("scores") or [], b.get("scores") or []
    return {k: v["medal"] for k, v in enumerate(y) if v["medal"] and (k >= len(x) or v["medal"] != x[k]["medal"])}


def world(r):
    """Free ride: collectibles taken by each rider, each counted for both careers."""
    def took(k):       # in every segment so far: a rider's drop starts a new one, with its own log
        return [m for p in (r.out / "hub" / "runs").glob("ctm*/server.log")
                for m in re.findall(rf"co-op: rider {k} took collectible", p.read_text(errors="replace"))]
    for k, c, o in ((0, r.a1, r.b1), (1, r.b1, r.a1)):      # (on one line down, the rider ahead takes them all: the
        if not r.until(lambda k=k: took(k), 60, 1.0):       # other stands still a while)
            o.send("auto 0")
            r.until(lambda k=k: took(k), 200, 1.0)
            o.send("auto 1")
    n0, n1 = len(took(0)), len(took(1))
    r.step("collectibles taken by each rider", n0 and n1, f"RiderA {n0}, RiderB {n1}")
    r.a1.shot("collectible_notice")
    r.b1.shot("collectible_notice")
    r.until(lambda: r.hublog.all(r"co-op commit \d+ \((interim|segment)\) stored for both careers"), 120, 1.0)


def apart(r):
    """Both riders apart: after two minutes of riding one goes back up to a Session point, the other rides on."""
    a, b = r.a1, r.b1
    t = r.ticks()
    r.until(lambda: r.ticks() >= t + 7200, 200, 1.0)
    a.send("session 1")
    time.sleep(6)
    ps = []
    for c in (a, b):
        since = c.log.mark()
        c.send("where")
        time.sleep(0.5)
        ps = c.log.all(r"rider (\d) at location (-?\d+), \((-?\d+) (-?\d+) (-?\d+)\)", since)
        c.shot("apart")
    p = [[float(x) for x in m.groups()] for m in ps]
    d = sum((p[0][i] - p[1][i]) ** 2 for i in (2, 3, 4)) ** 0.5 if len(p) == 2 else 0
    r.step("both apart on the mountain", d > 10000 and r.running(r.segment()), f"{d:.0f} units apart; RiderA at "
           f"{PLACES[int(p[0][1])]}, RiderB at {PLACES[int(p[1][1])]}" if len(p) == 2 else "no places")


def grudge(r):
    """The game's message about a rider bumped all evening (a random pick, into the career): the same everywhere."""
    env = {"SSX3_CTM_AWARD_TEST": "1200:-1"}    # (a test's knob: rider 1 knocks rider 0 down four times at tick 1200)
    r.server_env(**{f"world__{k}": v for k, v in env.items()})
    for c in (r.a1, r.b1):
        c.send(*[f"env {k}={v}" for k, v in env.items()])
    seg = go(r, r.a1, 5)
    ok = seg and r.until(lambda: r.ticks() >= 2400 or not r.running(seg), 90, 0.5)
    log = r.server_log()
    bad = log.all(r"DESYNC (\d+) at tick (\d+)")
    r.step("a grudge's message in the career: every machine the same", ok and r.running(seg) and not bad
           and log.find(r"knocks rider 0 down four times"), f"{len(bad)} desyncs")
    r.server_env()
    for c in (r.a1, r.b1):
        c.send(*[f"env {k}=" for k in env])


def vote(r):
    """A Transport to a locked event refused, one declined, one left unanswered: both ride on in the same segment."""
    seg = r.segment()
    log = r.server_log()
    m = log.mark()                              # (a new career: the rival race opens with both Races' medals)
    r.a1.send("transport 14 4")
    r.step("a locked event is refused", r.until(lambda: log.find(r"has it locked", m), 5) and r.running(seg), "")
    time.sleep(0.7)
    r.a1.shot("event_locked")
    time.sleep(3)
    m = propose(r, r.b1, 5, -1, "triangle", "vote")
    r.step("a Transport declined", r.until(lambda: log.find(r"declines rider 1's Transport", m), 5)
           and r.running(seg), "")
    r.b1.shot("vote_declined")
    time.sleep(4)
    r.b1.send("auto 0")                          # (the autopilot's own jump must not answer)
    m = propose(r, r.a1, 5, -1, "")
    got = r.until(lambda: log.find(r"rider 1 (did not answer|accepts|declines)[^:]*", m), 20)
    r.step("a Transport nobody answers", got and "did not" in got.group(0) and r.running(seg),
           got.group(0) if got else "no end of the vote")
    r.a1.shot("vote_unanswered")
    r.b1.send("auto 1")


def challenges(r):
    """A Big Challenge each at the same time (offered and passed by a test switch), both credited for both careers."""
    r.server_env(world__SSX3_CTM_COOP_OFFER="0:900:1,1:960:2", world__SSX3_CTM_COOP_PASS_TEST="1500,1700")
    for c in (r.a1, r.b1):
        c.send("env SSX3_CTM_COOP_OFFER=0:900:1,1:960:2", "env SSX3_CTM_COOP_PASS_TEST=1500,1700")
    before = {c.name: len(r.summary(c.name).get("big_challenges", [])) for c in (r.a1, r.b1)}
    seg = go(r, r.a1, 0)                        # (Snow Jam's mountain: ten of them)
    r.server_env()
    for c in (r.a1, r.b1):
        c.send("env SSX3_CTM_COOP_OFFER=", "env SSX3_CTM_COOP_PASS_TEST=")
    if not seg:
        return
    log = r.server_log()
    for k, c in enumerate((r.a1, r.b1)):
        ok = r.until(lambda k=k: log.find(rf"offered to rider {k} at tick"), 60)
        if ok:
            time.sleep(0.4)
            c.shot("challenge_offer")
            c.send("press cross")
        r.step(f"{c.name} starts a Big Challenge (its offer: a test switch)",
               ok and r.until(lambda k=k: log.find(rf"rider {k} started Big Challenge"), 10), "")
    time.sleep(1.5)                             # (seated at its start until the player pushes up)
    r.a1.shot("challenge_running")
    r.b1.shot("challenge_running")
    for k, c in enumerate((r.a1, r.b1)):
        m = r.until(lambda k=k: log.find(rf"rider {k} passed Big Challenge (\d+) at tick \d+: (.*)"), 60)
        r.step(f"{c.name}'s Big Challenge passed (a test switch), credited to both",
               m and "partner's credited" in m.group(2) and "career credited" in m.group(2), m.group(2) if m else "")
        time.sleep(0.8)
        r.a1.shot("challenge_passed")
        r.b1.shot("challenge_passed")
    r.until(lambda: r.hublog.find(rf"segment {seg['number']}: co-op commit"), 90)
    now = {c.name: len(r.summary(c.name).get("big_challenges", [])) for c in (r.a1, r.b1)}
    r.step("two Big Challenges more in each career", all(now[k] >= before[k] + 2 for k in now), f"{before} -> {now}")


def partner(r):
    """What the ride shows of the partner (round COSCREEN): the marker while one stands and turns and the other rides
    past and away (SSX3_MARK_LOG's lines: no step over its limit), a Big Challenge's sign, its pass and its fail."""
    a, b = r.a1, r.b1
    on = {"SSX3_CTM_COOP_OFFER": "1:900:2,1:2400:1", "SSX3_CTM_COOP_PASS_TEST": "0,1500"}
    r.server_env(**{f"world__{k}": v for k, v in on.items()})
    for c in (a, b):
        c.send(*[f"env {k}={v}" for k, v in on.items()])
    seg = go(r, a, 0)
    r.server_env()
    for c in (a, b):
        c.send(*[f"env {k}=" for k in on])
    if not seg:
        return
    log = r.server_log()
    for n in (1, 2):
        r.until(lambda n=n: len(log.all(r"\) offered to rider 1 at tick")) >= n, 90)
        time.sleep(0.5)
        b.send("press cross")
        r.until(lambda n=n: len(log.all(r"rider 1 started Big Challenge")) >= n, 10)
        time.sleep(1.5)
        a.shot(f"sign_{n}_running")
        b.send("press up.up")                   # (seated at its start until the player pushes up)
        time.sleep(3)
        a.shot(f"sign_{n}_running_later")
        if n == 1:
            ok = r.until(lambda: a.log.find(r"the partner's Big Challenge: .* complete"), 60, 0.1)
        else:
            ok = r.until(lambda: a.log.find(r"the partner's Big Challenge: .* failed"), 240, 0.1)
        time.sleep(0.6)
        a.shot(f"sign_{n}_end")
        r.step(f"the partner's Big Challenge {'passed' if n == 1 else 'failed'}: said on the other's screen", ok, "")
    if b.alive():
        b.send("press triangle")                # (the retry card: given up)
    done = time.monotonic() + 75 / r.a.speed
    a.send("auto 0")
    k = 0
    while time.monotonic() < done:              # (it stands and turns, then rides on past, and again)
        k += 1
        for pad, secs in (("23=1", 3), ("20=1", 6), ("21=1", 6)):
            a.send(f"pad {pad}")
            for _ in range(secs * 2):
                time.sleep(0.5)
                if k == 1 and _ % 2 == 0:
                    a.shot("marker")
        a.send("pad", "auto 1")
        time.sleep(6)
        a.send("auto 0")
    a.send("pad", "auto 1")
    marks = [(float(m.group(1)), float(m.group(2)), m.group(3)) for m in
             a.log.all(r"\[mark\] tick .*step ([\d.]+) of ([\d.]+) .*dist (\d+)")]
    if marks:                                   # (CTM_ENV_SSX3_MARK_LOG=1)
        over = [m for m in marks if m[0] > m[1] + 0.51]
        r.step("the marker's steps within its speed", len(marks) > 600 and not over, f"{len(marks)} frames, "
               f"{len(over)} over, the largest {max(m[0] for m in marks):.1f}")


def both(r):
    """Both on a Big Challenge at once: each one's sign for the other's keeps clear of its own count and clock."""
    if r.a1.proc is None:
        start(r)
    a, b = r.players()
    if not offers(r, 1, "0:900:75677106,1:960:1"):
        return
    a.mark = b.mark = 0
    ids = [take(r, 0), take(r, 1)]
    r.step("both are on one", all(ids) and ids[0] != ids[1], str(ids))
    time.sleep(2)
    for n in range(3):
        for c in (a, b):
            c.shot(f"both_challenges{n}")
        time.sleep(3)
    b.send("transport 5 -1")
    time.sleep(1.5)
    for c in (a, b):
        c.shot("both_transport")
    for k, c in enumerate((a, b)):
        leave_challenge(r, k, ids[k])
        time.sleep(3)
    r.hashes("both on a challenge")


def door(r, who, loc=17, at=600, more=""):
    """Both ride LOC's world, WHO at its lodge's door from tick AT (a test switch, on every machine; MORE further
    doors). @return the segment"""
    doors = f"{at}:{0 if who is r.a1 else 1}{more}"
    first = r.a1.proc is None                   # (without `start`: the careers begin at the Green Base Station)
    if first:
        r.begin()
    elif r.segment()["location"] == loc:        # (a Transport to where one is moves that rider only)
        go(r, who, 0 if loc else 1)
    r.server_env(world__SSX3_CTM_LODGE_TEST=doors)
    for c in r.players():
        r.need(f"{c.name}'s game has the test door", any(
            c.send(f"env SSX3_CTM_LODGE_TEST={doors}", "auto 0", "pad 23=1") for _ in range(5)))
        # (braking, no autopilot: from the start one rolls into the station's own door by tick 370; a jump answers cards)
    seg = ride_together(r) if first else go(r, who, loc)
    r.server_env()
    for c in r.players():
        c.send("env SSX3_CTM_LODGE_TEST=")
        c.page = c.log.mark()
    return seg


def asked(r, who, answer, shots="", nth=1):
    """WHO's NTH question at the lodge's door and the partner's ANSWER; WHO stands meanwhile. @return the answer"""
    log, k = r.server_log(), 0 if who is r.a1 else 1
    other = r.b1 if who is r.a1 else r.a1
    ask = r.until(lambda: len(log.all(rf"rider {k} at the lodge's door \(location \d+\): it stands")) >= nth, 60, 0.05)
    time.sleep(2.0)
    was = r.places(r.a1)
    if shots:
        who.shot(shots + "_asking")
        other.shot(shots + "_asked")
    time.sleep(1.0)
    now = r.places(r.a1)
    far = sum((was[k][i] - now[k][i]) ** 2 for i in (1, 2, 3)) ** 0.5 if len(was) == len(now) == 2 else -1
    r.step(f"{who.name} at the lodge's door: it stands while {other.name} is asked", ask and 0 <= far < 30,
           f"{far:.0f} units in a second")
    other.send(f"press {answer}")
    return r.until(lambda: log.find(rf"rider {1 - k} (accepts|declines|did not answer) rider {k}'s lodge", 0)
                   if nth == 1 else len(log.all(rf"rider {1 - k} (accepts|declines|did not answer) rider {k}'s lodge"))
                   >= nth, 20)


def inside(r, *who):
    """Each of WHO in the lodge, by itself. @return 1 when they are"""
    ok = all([r.until(lambda c=c: c.log.find(r"lodge: open for", c.page), 60) for c in who or r.players()])
    time.sleep(2.5)
    return ok


def lodge_in(r, who, loc=17, shots=""):
    """Both into LOC's lodge: WHO asks, the partner's Yes. @return the segment left, or None"""
    seg = door(r, who, loc)
    if not seg:
        return None
    asked(r, who, "cross", shots)
    t0 = time.monotonic()
    ok = inside(r)
    r.step(f"both are in the lodge at {PLACES[loc]}", ok, f"{time.monotonic() - t0 - 2.5:.1f} s after the yes")
    return seg if ok else None


def orders(c):
    """How many of C's orders are stored since its page's mark, as its game says."""
    return len(c.log.all(r"lodge: stored: the career is", c.page))


GEAR = "cross.none.none.none." * 4 + "none"     # Buy Gear: the first of each list, and Yes


def buys(r, c, n=2, keys=""):
    """C buys N points of Speed on the game's own screen from the lodge's menu, or what KEYS buy where it is: stored while
    it is still in the shop. @return its summary before"""
    before, had = r.summary(c.name), orders(c)
    if keys:
        c.send(f"press {keys} 30")
    else:
        c.send("press down.none.down.none.down.none.none.cross 30")
        time.sleep(6)
        c.send("press " + "right.none." * (n - 1) + "right.none.none.cross.none.none.cross.none.none 30")
    ok = r.until(lambda: orders(c) > had, 60)
    now = r.summary(c.name)
    r.step(f"{c.name} buys: in its career while it still shops", ok and now["money"] < before["money"],
           f"${before['money']} -> ${now['money']}, {list(now['attributes'].values())}")
    return before


def shop_shows(r, c, label, attributes=True):
    """C's shop screen shows its stored career: the money, and in Buy Attributes each attribute (read from the screen's
    own texts)."""
    since = c.log.mark()
    c.send("states")
    got = r.until(lambda: c.log.find(r"shop (\d+) shows \$ ?([\d,]+)((?: \d+\.\d+)*)", since), 10)
    now = r.summary(c.name)
    want = [f"{v // 5}.{v % 5 * 2}" for v in (now["attributes"][k] for k in CR.ATTRIBUTES)]
    levels = got.group(3).split() if got else []
    r.step(label, got and int(got.group(2).replace(",", "")) == now["money"]
           and (levels == want if attributes else not levels), f"the screen {got.group(0) if got else 'says nothing'}; "
           f"the store ${now['money']:,} {' '.join(want) if attributes else ''}")


def refused(r, c, keys, label):
    """C buys with KEYS while the service takes no orders: said, nothing paid. @return the refusal's log line"""
    before, head, since = r.summary(c.name), r.careers()[c.name]["hash"], c.log.mark()
    r.ctl.write_text("maintenance Back in a minute.\n")
    time.sleep(2)
    c.send(f"press {keys} 30")
    ok = r.until(lambda: c.log.find(r"lodge: note: Not bought\. Try again in a minute\.", since), 40)
    again = r.until(lambda: c.log.find(rf"the record is the hub's again \(career \w+, \${before['money']}\)", since), 20)
    time.sleep(0.7)
    r.ctl.write_text("maintenance off\n")
    r.step(label, ok and again and r.careers()[c.name]["hash"] == head, ok.group(0) if ok else "not said")
    time.sleep(3)


def riders_page(r, c, up=0):
    """C to the page of both riders by Return to Game: UP rows up in the lodge's menu, first out of the shop's lists (3:
    from Buy Attributes, 2: from Buy Gear); 0: it is on that row."""
    since = c.log.mark()
    c.send("press " + ("triangle.none.none.none." * (1 if up == 3 else 4) + "up.none." * up + "none." if up else "")
           + "cross 30")
    ok = r.until(lambda: c.log.find(r"ui: lodge: the riders' page opens", since), 25)
    time.sleep(1.5)
    return ok


def ready(r, c, focus="ready"):
    c.send(f"hub focus:{focus}," + CLICK)


def out(r, seg, who=None):
    """Both ready: the next segment, side by side at the lodge's door, on the careers the lodge left them."""
    t0 = time.monotonic()
    for c in who or r.players():
        ready(r, c)
        time.sleep(0.6)
    nxt = r.next_segment(seg, 60)
    ok = nxt and nxt["riders"] == 2 and nxt["start"] == -3 and nxt["location"] == seg["location"] and r.ridden(nxt)
    r.step("both ready: they ride on together from the door", ok, f"{time.monotonic() - t0:.1f} s" if ok else str(nxt))
    if not ok:
        return None
    p, log = r.places(r.a1), r.server_log()
    d = sum((p[0][i] - p[1][i]) ** 2 for i in (1, 2, 3)) ** 0.5 if len(p) == 2 else -1
    r.step("... side by side", 0 < d < 1500, f"{d:.0f} units apart")
    for k, c in enumerate(r.players()):
        head = r.careers()[c.name]["hash"]
        r.step(f"... {c.name} on the career the lodge left it", re.search(rf"career_rec {k} {head}", Path(
            seg["dir"]).parent.joinpath(os.path.basename(nxt["dir"]), "race.txt").read_text()), head[:12])
    time.sleep(4)
    r.step("... the door behind them asks nobody", not log.find(r"at the lodge's door") and r.running(nxt), "")
    for c in r.players():
        c.send("pad", "auto 1")
    return nxt


def lodge(r):
    """One lodge for both (round COLODGE): a No at the door, then a Yes; both buy at once, one on the game's screens and
    one by test steps, each in its career while they still shop; the page of both riders; Ready, back out, Ready."""
    a, b = r.a1, r.b1
    seg = door(r, a, more=",1500:1")
    if not seg:
        return
    got = asked(r, a, "triangle", "lodge_no")
    time.sleep(0.5)
    a.shot("lodge_declined")
    was = r.places(a)
    a.send("pad 22=1")
    time.sleep(1.5)
    a.send("pad 23=1")                          # (not as far as the station's own door)
    now = r.places(a)
    went = sum((was[0][i] - now[0][i]) ** 2 for i in (1, 2, 3)) ** 0.5
    r.step("a No: the asker rides on, nobody loads", got and got.group(1) == "declines" and r.running(seg)
           and went > 100 and not r.server_log().find(r"boundary"), f"{got.group(0)}; {went:.0f} units on" if got else "no answer")
    # the second question, B's at tick 1500: a Yes
    asked(r, b, "cross", "lodge")
    time.sleep(1.5)
    a.shot("lodge_loading")
    r.need("both are in the lodge", inside(r), "")
    for c in (a, b):
        c.shot("lodge_main")
    a.send("press down.none.down.none.down.none.none.cross 30")     # (Buy Attributes)
    b.send("press down.none.down.none.none.cross 30")               # (Buy Gear)
    time.sleep(7)
    for c in (a, b):
        c.shot("lodge_shops")
    was, had = r.summary(a.name)["money"], orders(a)
    a.send("press right.none.right.none.none.cross.none.none.cross.none.none 30")
    ok = r.until(lambda: orders(a) > had, 60)
    r.step(f"{a.name} buys on the game's screen: in its career while it still shops", ok and r.summary(a.name)["money"]
           < was, f"${was} -> ${r.summary(a.name)['money']}")
    was, had = r.summary(b.name)["money"], orders(b)
    b.send("press " + "cross.none.none.none." * 4 + "none 30")    # (the first of each list, and Yes)
    ok = r.until(lambda: orders(b) > had, 40)
    r.step(f"{b.name} buys gear on the game's screen", ok and r.summary(b.name)["money"] < was,
           f"${was} -> ${r.summary(b.name)['money']}")
    time.sleep(1.5)
    for c in (a, b):
        c.shot("lodge_bought")
    a.send("press triangle.none.none.none.up.none.up.none.up.none.none.cross 30")
    r.step(f"{a.name} opens the riders' page (Return to Game)",
           r.until(lambda: a.log.find(r"ui: lodge: the riders' page opens", a.page), 25), "")
    time.sleep(2.0)
    a.shot("riders_page")
    ready(r, a)
    ok = r.until(lambda: r.hublog.find(rf"{a.name} is ready in the lodge"), 15)
    time.sleep(1.5)
    r.step(f"{a.name} is ready, {b.name} still shops: nobody leaves", ok and r.segment() == seg, "")
    a.shot("riders_page_ready")
    b.shot("partner_ready")
    mark = r.hublog.mark()
    a.send("hub focus:shop," + CLICK)
    r.step(f"{a.name} goes back to the shop: not ready any more",
           r.until(lambda: r.hublog.find(rf"{a.name} is not ready in the lodge", mark), 15), "")
    time.sleep(3)
    a.shot("shop_again")
    riders_page(r, a)
    r.step(f"{b.name} opens it too, from the gear's list", riders_page(r, b, 2), "")
    b.shot("riders_page")
    nxt = out(r, seg)
    time.sleep(1)
    for c in (a, b):
        c.shot("back_from_lodge")
    r.hashes("after the lodge")
    r.store_check("after the lodge")
    return nxt


def lodgedrop(r):
    """One player's game is killed in the lodge right after a purchase: what it bought is kept, the partner is told and
    rides on alone after its own choice; the other comes back into its lodge, then into the ride."""
    a, b = r.a1, r.b1
    seg = lodge_in(r, b)
    if not seg:
        return
    came = r.summary(b.name)["attributes"]
    buys(r, b)
    head = r.careers()[b.name]["hash"]
    riders_page(r, a)
    b.kill()
    r.step(f"{b.name}'s game gone: {a.name}'s says so", r.until(lambda: r.hublog.find(
        rf"{b.name} is gone from the lodge"), 60), "")
    time.sleep(1.5)
    a.shot("riders_page_dropped")               # (open already: its choices stay where they are)
    a.send("hub focus:shop," + CLICK)
    time.sleep(3)
    a.shot("partner_gone")
    riders_page(r, a)
    a.shot("riders_page_gone")
    r.step("nobody is taken out of the lodge by it", r.segment() == seg, "")
    ready(r, a, "alone")
    nxt = r.next_segment(seg, 60)
    r.step(f"{a.name} rides on alone (its choice)", nxt and nxt["riders"] == 1 and r.ridden(nxt),
           str(nxt and nxt["riders"]))
    r.step(f"{b.name} has what it bought", r.careers()[b.name]["hash"] == head, head[:12])
    b.start("signedin")
    b.page = 0
    r.until(lambda: b.log.find(r"SSX3_HUB_TEST: signedin") or not b.alive(), 90)
    time.sleep(3)
    career_page(r, b, rider=False)
    r.until(lambda: b.log.find(r"ui: career: parked at a lodge", b.page), 40)
    time.sleep(1.5)
    b.shot("page_after_crash")
    b.send("hub focus:lodge," + CLICK)
    r.step(f"{b.name} is back in its lodge", inside(r, b), "")
    b.shot("lodge_partner_riding")
    buys(r, b)
    riders_page(r, b, 3)
    b.shot("riders_page_riding")
    b.send("states")
    new = r.until(lambda: b.log.find(r"lodge: new since it came in: attributes((?: -?\d+){7}), items \d+", b.page), 10)
    now = r.summary(b.name)["attributes"]
    r.step("... what is new there is both visits' (the crash between them)", new and
           [int(x) for x in new.group(1).split()] == [now[k] - came[k] for k in CR.ATTRIBUTES], new.group(0) if new else "not said")
    ready(r, b)
    two = r.next_segment(nxt, 120)
    r.step("Ride on: both ride together again", two and two["riders"] == 2 and r.ridden(two),
           str(two and two["riders"]))
    r.hashes("after a crash in the lodge")
    r.store_check("after a crash in the lodge")


def lodgequit(r):
    """One leaves the session in the lodge: the other shops on, and rides on alone."""
    a, b = r.a1, r.b1
    seg = lodge_in(r, a)
    if not seg:
        return
    riders_page(r, b)
    b.send("hub focus:end," + CLICK)
    time.sleep(1.5)
    b.shot("leave_asked")
    b.send("press up.none.left.none.cross 20")
    r.step(f"{b.name} leaves the session in the lodge", r.until(lambda: r.hublog.find(
        rf"{b.name} left the co-op session"), 20), "")
    time.sleep(2)
    a.shot("partner_left")
    b.shot("left")
    buys(r, a)
    riders_page(r, a, 3)
    a.shot("riders_page_alone")
    ready(r, a)
    nxt = r.next_segment(seg, 60)
    r.step(f"{a.name} rides on alone", nxt and nxt["riders"] == 1 and r.ridden(nxt), "")
    r.hashes("after a quit in the lodge")
    r.store_check("after a quit in the lodge")


def lodgewait(r):
    """The partner never is ready: after a minute the other may ride on alone; the partner shops on and follows. A
    refused order (the service in maintenance) is said and costs nothing."""
    a, b = r.a1, r.b1
    seg = lodge_in(r, a)
    if not seg:
        return
    b.send("press down.none.down.none.down.none.none.cross 30")
    time.sleep(6)
    shop_shows(r, b, "Buy Attributes shows the career")
    refused(r, b, "right.none.none.cross.none.none.cross.none.none", "a refused order is said, nothing is paid")
    b.shot("order_refused")
    shop_shows(r, b, "... and the shop shows the stored career again")
    buys(r, b, 1, "right.none.none.cross.none.none.cross.none.none")
    shop_shows(r, b, "... and after the next purchase, which goes in")
    b.shot("order_after_refusal")
    b.send("press triangle.none.none.none.up.none.none.cross 30")       # (Buy Gear)
    time.sleep(7)
    shop_shows(r, b, "Buy Gear shows the career's money", False)
    refused(r, b, GEAR, "a refused piece of gear the same")
    shop_shows(r, b, "... its screen too", False)
    buys(r, b, 1, "cross.none.none.none.cross.none.none")      # (in that list still: an item, and Yes)
    shop_shows(r, b, "... and after the next one", False)
    b.send("press " + "triangle.none.none.none." * 3 + "down.none.none.cross 30")     # (Buy Attributes again)
    time.sleep(6)
    riders_page(r, a)
    ready(r, a)
    time.sleep(30)
    r.step("half a minute later both are still there", r.segment() == seg, "")
    time.sleep(34)
    a.shot("riders_page_waited")
    ready(r, a, "alone")
    nxt = r.next_segment(seg, 60)
    r.step(f"{a.name} rides on alone after a minute (its choice)", nxt and nxt["riders"] == 1 and r.ridden(nxt), "")
    was, had = r.summary(b.name)["money"], orders(b)
    b.send("press right.none.none.cross.none.none.cross.none.none 30")
    ok = r.until(lambda: orders(b) > had, 40)
    r.step(f"{b.name} shops on meanwhile", ok and r.summary(b.name)["money"] < was, "")
    riders_page(r, b, 3)
    ready(r, b)
    two = r.next_segment(nxt, 120)
    r.step(f"{b.name} follows: both ride together again", two and two["riders"] == 2 and r.ridden(two), "")
    r.hashes("after one went ahead")
    r.store_check("after one went ahead")


def session(r):
    """Each rider's Session point from the pause menu's map: that rider alone is put there."""
    log = r.server_log()
    for k, c in enumerate((r.a1, r.b1)):
        m = log.mark()
        c.send("session 1")
        got = r.until(lambda: log.find(r"Session point.*", m), 6)
        r.step(f"{c.name}'s Session point", got and r.running(r.segment()), got.group(0)[:140] if got else "")
        time.sleep(1.0)
        c.shot("session_point")
        time.sleep(3)


def pause(r):
    """One pause runs on; both paused freeze the world; either Return runs it again."""
    a, b, log = r.a1, r.b1, r.server_log()
    m = log.mark()
    a.send("press start")
    one = r.until(lambda: log.find(r"pause \(seq \d+\) at tick \d+: the world runs on until the partner pauses", m), 8)
    time.sleep(1)
    a.shot("one_paused")
    r.step("one player's pause: the world runs on", one, "")
    b.send("press start")
    froze = r.until(lambda: log.find(r"the world freezes after tick (\d+)", m), 8)
    time.sleep(6)
    b.shot("both_paused")
    r.step("both paused: the world freezes", froze, froze.group(0) if froze else "")
    b.send("press cross")                       # (Return, the menu's first row)
    ran = r.until(lambda: log.find(r"the world runs again after tick (\d+)", m), 8)
    r.step("one Return: the world runs for both at the frozen tick",
           froze and ran and froze.group(1) == ran.group(1), ran.group(0) if ran else "")
    time.sleep(1)
    a.shot("after_return")
    m = propose(r, b, 5, -1, "")                # (the first player still stands in the menu)
    a.shot("paused_asked")
    a.send("press cross")                       # (Return, then the answer: the card's buttons are the game's)
    time.sleep(1.2)
    a.shot("asked_after_return")
    a.send("press triangle")
    r.step("a Transport asked of a player in the menu: answered after the Return",
           r.until(lambda: log.find(r"declines rider 1's Transport", m), 8) and r.running(r.segment()), "")
    time.sleep(3)


def race(r):
    """The co-op Race at Snow Jam: 2v2v2 over its heats, ridden by the autopilots."""
    seg = go(r, r.a1, 0, 0, "race")
    if seg:
        time.sleep(35)
        for c in r.players():
            c.shot("race_ride")
        ride_event(r, r.a1, 0, 0, want_medal=True, shots="race", seg=seg)


def bodies(r):
    """The co-op Race at Snow Jam with pictures of the computer riders ahead at each heat's start (--frames)."""
    marks, done = {c.name: c.log.mark() for c in r.players()}, threading.Event()

    def starts(c):
        n = 0
        while not done.is_set():
            if len(c.log.all(r"^\[race\] countdown: after", marks[c.name])) <= n:
                time.sleep(0.1)
                continue
            n += 1
            c.send("auto 0", wait=1)            # (its player stays at the gate: the others ride past the camera)
            for k in range(6):
                c.shot(f"heatstart{n}_{k}")
                time.sleep(0.5)
            c.send("auto 1", wait=1)
    for c in r.players():
        threading.Thread(target=starts, args=(c,), daemon=True).start()
    ride_event(r, r.a1, 0, 0, want_medal=True, shots="bodies")
    done.set()
    r.hashes("after the race")


def watch(r):
    """Waiting for the partner past the line (CTM_PLAY2.md B4, B5): R1 shows the partner, never a computer, and its
    finish goes back to the own view; the Race at Snow Jam (computers ride too), then the Big Air at Crow's Nest."""
    names = {c.name.upper() for c in r.players()}
    for loc, event, shots in ((0, 0, "watchrace"), (8, 3, "watchair")):
        marks, done = {c.name: c.log.mark() for c in r.players()}, threading.Event()

        def wait_past(c):
            n = 0
            while not done.is_set():
                if len(c.log.all(r"the local rider is past the line", marks[c.name])) <= n:
                    time.sleep(0.2)
                    continue
                n += 1
                time.sleep(1.5)
                c.shot(f"{shots}_{n}_finished")
                time.sleep(2.5)
                c.send("press r1.none 30")
                time.sleep(2.5)
                c.shot(f"{shots}_{n}_watching")
        ts = [threading.Thread(target=wait_past, args=(c,), daemon=True) for c in r.players()]
        for t in ts:
            t.start()
        if event == 3:                          # (the first player sets off late in each heat: the other waits)
            def late():
                n = 0
                while not done.is_set():
                    if len(r.a1.log.all(r"\[race\] countdown: after", marks[r.a1.name])) > n:
                        n += 1
                        r.a1.send("auto 0")
                        time.sleep(14)
                        r.a1.send("auto 1")
                    time.sleep(0.1)
            threading.Thread(target=late, daemon=True).start()
        ride_event(r, r.a1, loc, event, scores=("250000,300000,400000",) * 2 if event == 3 else None)
        done.set()
        seen = [m.group(1) for c in r.players() for m in c.log.all(r"\[spectate\] race tick .*: watching (.+)",
                                                                   marks[c.name])]
        r.step(f"{PLACES[loc]}: whoever waits past the line watches the partner alone", seen and all(
            any(x.strip().startswith(n) for n in names) for x in seen), str(seen))


def race2(r):
    """The co-op Race at Metro-City (its medal opens the peak's rival event)."""
    ride_event(r, r.b1, 1, 0, want_medal=True)


def slopestyle(r):
    """The co-op Slopestyle at R&B: the duo's score against the doubled podium (the points: a test switch)."""
    ride_event(r, r.b1, 5, 1, scores=("150000,200000,310000", "150000,200000,310000"), want_medal=True, shots="slope",
               by_gate=True)


def bigair(r):
    """The co-op Big Air at Crow's Nest (the points: a test switch)."""
    ride_event(r, r.a1, 8, 3, scores=("250000,300000,400000", "250000,300000,400000"), want_medal=True, shots="air")


def watch_loads(r, done, name):
    """Until DONE is set, in a thread per player: each way from one part to the next, from the ended race to the ride:
    its times by the game's log, a picture about every 0.7 s (--frames). @return {player: [(times, screen's line)]}"""
    got = {c.name: [] for c in r.players()}
    steps = (("menus", r"^\[hub\] ui: the career page opens"), ("load", r"^\[hub\] loading: pc/ui's loading screen"),
             ("loaded", r"^\[hub\] loading: the race's load took"),
             ("ride", r"^\[hub\] loading: the crossfade: the race's"),
             ("end", r"^\[hub\] loading: the crossfade done"), ("closed", r"co-op loading: the screen closes"))

    def follow(c):
        mark, n = c.log.mark(), 0
        while not done.is_set():
            if not c.log.find(r"^\[race\] back to the menus|co-op loading: the screen opens", mark):
                time.sleep(0.02)
                continue
            n, t0, at, shot, k = n + 1, time.monotonic(), {}, 0.0, 0
            while not at.keys() & {"end", "closed"} and not done.is_set() and time.monotonic() - t0 < 60:
                for key, rx in steps:
                    if key not in at and c.log.find(rx, mark):
                        at[key] = time.monotonic() - t0
                if r.a.frames and n <= 3 and k < 20 and time.monotonic() - shot > (0.6 if k < 4 else 1.2):
                    k, shot = k + 1, time.monotonic()
                    c.shot(f"{name}{n}_{k:02d}_{shot - t0:04.1f}s")
                time.sleep(0.02)
            m = c.log.find(r"co-op loading: the screen closes \((.*?)\) after ([\d.]+) s: (.*); (\d+) of (\d+) "
                           r"pictures", mark)
            got[c.name].append((at, m))
            r.note(f"  {c.name}: from the ended part to the ride: "
                   + ", ".join(f"{k} {v:.1f} s" for k, v in at.items()) + (f"; {m.group(0)}" if m else ""))
            mark = c.log.mark()
    for c in r.players():
        threading.Thread(target=follow, args=(c,), daemon=True).start()
    return got


def loads(r):
    """One loading screen between two parts (round COOPLOAD): mountain -> mountain, mountain -> event, event ->
    mountain (a Big Air, the points a test switch); every picture between the two rides is that screen's."""
    done = threading.Event()
    got = watch_loads(r, done, "load")
    go(r, r.a1, 0)
    time.sleep(3)
    mark, card = r.a1.log.mark(), []

    def skip():                                 # (the first player skips the event's opening: it waits at the start)
        if r.until(lambda: r.a1.log.find(r"loading: the crossfade done", mark), 90, 0.05):
            time.sleep(0.5)
            r.a1.send("press cross")
            card.append(r.until(lambda: r.a1.log.find(r"^\[card\] .*Waiting for " + r.b1.name, mark), 15, 0.05))
            time.sleep(0.6)
            r.a1.shot("start_waits")
    t = threading.Thread(target=skip, daemon=True)
    t.start()
    ride_event(r, r.b1, 8, 3, scores=("250000,300000,400000", "250000,300000,400000"))
    t.join(5)
    r.step(f"{r.a1.name} skipped the opening and reads who the start waits for", card and card[0], "")
    time.sleep(3)
    done.set()
    for who, ways in got.items():
        r.step(f"{who}: one loading screen, whole, on each of 3 ways", len(ways) == 3 and all(
            m and m.group(1) == "the ride" and int(m.group(4)) >= int(m.group(5)) > 0 for _, m in ways),
            "; ".join(f"{m.group(4)} of {m.group(5)} pictures in {m.group(2)} s" if m else "none" for _, m in ways))
    r.hashes("after three ways")


def superpipe(r):
    """The co-op Super Pipe at The Junction (the points: a test switch)."""
    ride_event(r, r.b1, 11, 2, scores=("900000,900000,900000", "900000,900000,900000"), want_medal=True, shots="pipe")


def rival(r):
    """The rival event at Happiness: 2v2 against Mac and Griff's pair."""
    ride_event(r, r.a1, 14, 4, shots="rival")   # (open now: the two Races' medals; refused in "vote")


def run(r):
    """The peak run (Peak 1 Race): both riders from Happiness to the bottom."""
    ride_event(r, r.b1, 14, 6, shots="run")


def points(r, scores=("900000", "900000"), medal=True):
    """The Peak 1 points run: the goal as the solo run has it, the partner's score under it."""
    done = threading.Event()

    def shots():
        for k in range(3):
            if done.wait(40 if k else 100):
                return
            for c in r.players():
                c.shot(f"points_ride{k}")
    threading.Thread(target=shots, daemon=True).start()
    ride_event(r, r.a1, 14, 9, scores=scores, want_medal=medal, shots="points")     # (at the line)
    done.set()


def pointsmiss(r):
    """The Peak 1 points run, the second player short of the goal (a test switch): no medal, the results say why."""
    points(r, ("900000", "50000"), False)
    r.step("the results say who missed the goal", all(c.log.find(r"results: the run's list: .*missed the goal: \d+")
                                                      for c in r.players()), "")


def cruise(r):
    """Half an hour of free ride over the open mountain: a Transport every four minutes; what an evening costs."""
    t0, n = time.monotonic(), 0
    for c in (r.a1, r.b1):
        c.page = c.log.mark()
    for k, loc in enumerate((14, 0, 5, 8, 11, 1, 17, 14)):
        if not go(r, (r.a1, r.b1)[k % 2], loc):
            break
        n += 1
        seg, t = r.segment(), time.monotonic()
        r.until(lambda: time.monotonic() - t > 225 or r.segment()["number"] != seg["number"], 240, 2.0)
        for c in (r.a1, r.b1):                  # (one that rode into a lodge's door meanwhile rides on again)
            if c.log.find(r"ui: career: parked", c.page):
                c.page = c.log.mark()
                c.send("hub focus:cont," + CLICK)
                r.next_segment(seg, 60)
    r.step("half an hour of free ride", n == 8, f"{n} places, {time.monotonic() - t0:.0f} s")
    r.store_check("after the free ride")


def usage(r):
    """The memory, handles and disk of the hub, the servers and the games over the session (DIR/usage.csv). A ride's
    rollback points hold every page it wrote (67 -> 149 MB over the All Peaks run's half hour), and the game keeps the
    size of its longest ride; so a game's leak shows between the segments, where the last third has to be flat."""
    for who in ("hub", r.a1.name, r.b1.name):
        us = [(t, m) for t, w, m, _ in r.usage if w == who and m[0]]
        if len(us) < 6:
            continue
        k = len(us) // 3                        # (the first third's highest against the last third's: a leak rises)
        a, b = max(m[1] for _, m in us[:k]), max(m[1] for _, m in us[-k:])
        fa, fb = max(m[2] for _, m in us[:k]), max(m[2] for _, m in us[-k:])
        hours, ok, text = (us[-1][0] - us[0][0]) / 3600, b - a < 60, ""
        if who != "hub":
            low = [m[1] for _, w, m, tick in r.usage if w == who and m[0] and tick < 0]
            low = low[-max(2, len(low) // 3):]
            ok = max(low, default=0) - min(low, default=0) < 15
            text = f"; between the segments {min(low, default=0):.0f} to {max(low, default=0):.0f} MB in the last third"
        r.step(f"{who}'s memory and handles hold", ok and fb - fa < 20,
               f"private {a:.0f} -> {b:.0f} MB at most, files {fa} -> {fb} over {hours:.1f} h{text}")
    size = sum(f.stat().st_size for f in (r.out / "hub").rglob("*") if f.is_file()) / 1e6
    logs = sum(f.stat().st_size for c in (r.a1, r.b1) for f in c.dir.glob("log*.txt")) / 1e6
    r.note(f"  the hub's folder {size:.0f} MB, the two games' logs {logs:.1f} MB")


def finish(r):
    """The session's end: one quits, the other rides on solo, then ends it; the store and the hashes."""
    a, b = r.a1, r.b1
    r.store_check("the whole session")
    if r.segment()["location"] != 14 or r.segment()["kind"] != "world":
        go(r, a, 14)                            # (a course's start may lead into its gate: Quit's Cross would join)
    was = r.segment()
    a.send("press start.none.none.up.none.cross 24")     # (Quit, the menu's last row)
    time.sleep(6)
    a.shot("quit")
    seg = r.next_segment(was, 40)
    r.step("one Quits: the partner rides on solo", seg and seg["riders"] == 1 and r.ridden(seg), "")
    a.shot("after_quit")
    b.shot("partner_left")
    time.sleep(8)
    b.send("press start.none.none.up.none.cross 24")
    r.step("the other quits: the session is over", r.until(lambda: r.hublog.find(r"ctm \d+: ended"), 30), "")
    time.sleep(6)
    for c in (a, b):
        c.shot("session_over")
    r.store_check("after the session's end")
    r.hashes("the whole session")



def solo_start(r):
    """The first player alone from the Play tab (a party of two, the friend not there yet): a solo world."""
    r.begin()
    career_page(r, r.a1)
    r.a1.send("hub focus:start," + CLICK)
    s = r.next_segment(None, 90)
    r.need("a solo session starts", s and s["riders"] == 1 and s["kind"] == "world", "")
    r.need("RiderA rides it", r.ridden(s))
    r.solo = True
    time.sleep(20)


def dropin(r):
    """The friend drops in on the solo session from the career page: a short load for both, then co-op."""
    a, b, was = r.a1, r.b1, r.segment()
    r.solo = False
    career_page(r, b)
    time.sleep(1)
    b.shot("friend_rides")
    b.send("hub focus:together," + CLICK)
    seg = r.next_segment(was, 90)
    r.step("the friend drops in: a co-op segment at the host's place", seg and seg["riders"] == 2
           and r.ridden(seg), PLACES[seg["location"]] if seg else "")
    time.sleep(3)
    a.shot("friend_joined")
    b.shot("friend_joined")
    r.store_check("after the drop-in")


def back(r, who, was, label):
    """WHO rejoins from the career page (AWAY, Rejoin): both regroup in one segment. @return it"""
    ok = r.until(lambda: who.log.find(r"ui: career: parked", who.page) or not who.alive(), 60)
    r.step(f"{label}: {who.name}'s career page offers Rejoin", ok and who.alive(), "")
    time.sleep(1.5)
    who.shot("away_page")
    who.send("hub focus:cont," + CLICK)
    seg = r.next_segment(was, 90)
    r.step(f"{label}: both ride again", seg and seg["riders"] == 2 and r.ridden(seg), PLACES[seg["location"]] if seg
           else "no segment")
    time.sleep(2)
    for c in (r.a1, r.b1):
        c.shot("regrouped")
    return seg


def killed(r):
    """One player's game is killed: the partner rides on; the game started again rejoins (both reload)."""
    a, b, seg, log = r.a1, r.b1, r.segment(), r.server_log()
    r.until(lambda: r.ticks() > 1200, 60, 1.0)
    m = log.mark()
    b.kill()
    p = r.until(lambda: log.find(r"park slot \d kind drop.*race_tick (\d+)", m), 30)
    r.step("the killed game's rider parks", p, p.group(0)[:100] if p else "")
    time.sleep(1.5)
    a.shot("partner_dropped")
    t = r.ticks()
    r.step("the partner rides on", r.until(lambda: r.ticks() > t + 1700, 60, 1.0) and r.running(seg), "")
    b.start("signedin")
    b.page = 0
    r.until(lambda: b.log.find(r"SSX3_HUB_TEST: signedin") or not b.alive(), 90)
    time.sleep(3)
    b.shot("hub_after_restart")
    career_page(r, b, rider=False)
    back(r, b, seg, "a killed game")
    r.store_check("after a killed game's return")


def loadleave(r):
    """Both close their games while the next segment loads (CTM_PLAY2.md B3): its server ends within seconds, not at
    the 180 s load cap; the players start again, one Continue takes both back."""
    a, b, was = r.a1, r.b1, r.segment()
    propose(r, a, 0 if was["location"] != 0 else 14, -1, "cross")
    seg = r.next_segment(was, 25)
    if not r.step("the next segment loads", seg, ""):
        return
    log = r.server_log()
    r.until(lambda: len(log.all(r"slot \d reports its load")) >= 2, 40, 0.05)
    r.step("neither rides yet", not log.find(r"the race starts in"), "")
    for c in (a, b):
        threading.Thread(target=c.quit).start()
    t = time.monotonic()
    ok = r.until(lambda: not r.running(seg), 100, 0.5)
    r.step("its server ends soon after", ok and log.find(r"every player left while"), f"{time.monotonic() - t:.0f} s")
    for c in (a, b):
        r.until(lambda c=c: not c.alive(), 40)
        c.start("signedin")
        c.page = 0
    for c in (a, b):
        r.until(lambda c=c: c.log.find(r"SSX3_HUB_TEST: signedin") or not c.alive(), 90)
    time.sleep(3)
    career_page(r, a, rider=False)
    career_page(r, b, rider=False)
    r.until(lambda: a.log.find(r"ui: career: parked"), 20)
    a.shot("left_while_loading")
    a.send("hub focus:cont," + CLICK)
    nxt = r.next_segment(seg, 60)
    r.step("Continue: both ride again", nxt and nxt["riders"] == 2 and r.ridden(nxt), "")
    r.store_check("after both left a loading segment")


def cut(r, ms, label):
    """RiderB's race link cut for MS in the next segment (the hub's link stays: a network loss as the race sees it)."""
    b = r.b1
    b.send(f"env SSX3_NET_SIM=cut={ms},cutat=1500")
    seg = go(r, r.a1, 0 if r.segment()["location"] != 0 else 14)
    b.send("env SSX3_NET_SIM=")
    if not seg:
        return
    log = r.server_log()
    b.page = b.log.mark()
    p = r.until(lambda: log.find(r"park slot \d kind drop", 0), 60)
    r.step(f"{label}: the absent rider parks, the partner rides on", p and r.running(seg), "")
    time.sleep(2)
    for c in (r.a1, r.b1):
        c.shot(f"cut_{ms // 1000}s")
    if ms < 30000:                              # (round CTMDROP1: the game holds 30 s for its server, then the page)
        u = r.until(lambda: log.find(r"unpark slot 1") or not r.running(seg), ms / 1000 + 30)
        r.step(f"{label}: back by itself in the same world", u and r.running(seg), "")
    else:
        back(r, b, seg, label)
    r.store_check(f"after {label}")


def loss7(r):
    """A network loss of 7 s: the rider parks, then rides again in the same world."""
    cut(r, 7000, "a 7 s loss")


def loss10(r):
    """A network loss of 11 s: as 7 s (before round CTMDROP1: the career page)."""
    cut(r, 11000, "a 10 s loss")


def loss120(r):
    """A network loss of 2 minutes: the lost player rejoins from the career page."""
    cut(r, 120000, "a 2 min loss")


def eventloss(r):
    """In an event: 8 s lost ride on the bot; a game killed there: its partner ends the event and rides on alone."""
    a, b = r.a1, r.b1
    b.send("env SSX3_NET_SIM=cut=8000,cutat=1500")
    seg = go(r, a, 0, 0)
    b.send("env SSX3_NET_SIM=")
    if not seg:
        return
    log = r.server_log()
    ok = r.until(lambda: log.find(r"slot 1: the player from tick") or not r.running(seg), 90)
    r.step("an event rides on through an 8 s loss", ok and r.running(seg) and not log.find(r"segment holds"), "")
    time.sleep(5)
    b.kill()
    nxt = r.next_segment(seg, 900)              # (the event's end, the bot on the lost player's rider)
    r.step("the hub's line: who was gone at the end", r.hublog.find(r"RiderB was gone at the event's end"), "")
    r.step("a game killed in an event: the partner rides on, alone", nxt and nxt["riders"] == 1 and nxt["kind"] ==
           "world" and r.ridden(nxt), str(nxt and (nxt["kind"], nxt["riders"])))
    time.sleep(2)
    a.shot("after_event_drop")
    b.start("signedin")
    b.page = 0
    r.until(lambda: b.log.find(r"SSX3_HUB_TEST: signedin") or not b.alive(), 90)
    career_page(r, b, rider=False)
    back(r, b, nxt, "a game killed in an event")
    r.store_check("after an event's drop")


# ---- round CTMDROP1: a dropped connection never stops the partner ------------------------------------------------------
# The cuts are the test control's (`cut MS`: both ways, the race's link only), at any moment of a segment; the link's own
# quality is $CTM_LINK's (SSX3_NET_SIM's words: "lat=100,loss=2" is 50 ms each way and 2 % lost).


def drop_link(r, *names):
    """The next segments with the clients' conditioners on (a cut needs one) and the server's tick lines twice a second."""
    sim = ",".join(x for x in (os.environ.get("CTM_LINK", ""), "cut=1,cutat=999999999") if x)
    for c in r.players():
        c.send(f"env SSX3_NET_SIM={sim}")
    r.server_env(world__SSX3_NET_LOG="15", event__SSX3_NET_LOG="15", **r.event_env)


def settle(r, secs=100):
    """Both ride one segment again, whatever it took (an old build's regroup, a Rejoin). @return it, or None"""
    end = time.monotonic() + secs
    while time.monotonic() < end:
        seg = r.segment()
        for c in r.players():
            if c.log.find(r"ui: career: parked", c.page):
                c.page = c.log.mark()
                time.sleep(1.5)
                c.send("hub focus:cont," + CLICK)
        if r.running(seg) and seg["riders"] == 2 and r.ticks(seg) > 60:
            m = r.server_log().all(r"^\[net\] tick \d+:.*")[-1].group(0)
            if not re.search(r"bot [1-9]", m) or len(r.server_log().all(r"the player from tick")) >= len(
                    r.server_log().all(r"the bot drives it from")):
                return seg
        time.sleep(1.0)
    return None


def cut_now(r, who, ms, label, times=1, shots=False):
    """The links of WHO cut for MS now (TIMES in a row, 4 s apart): the server's ticks go on for whoever is left, and
    the cut ones ride on in the same segment, nobody loading; in a world a long one parks its rider meanwhile."""
    seg, log = r.segment(), r.server_log()
    m, both = log.mark(), len(who) == 2
    for c in r.players():
        c.page = c.log.mark()
    t0, tick0 = time.monotonic(), r.ticks(seg)
    for n in range(times):
        for c in who:
            c.send(f"cut {ms}")
        if shots and ms >= 1500 and not n:
            time.sleep(0.8)
            for c in r.players():
                c.shot(f"cut{ms}_{seg['kind']}")
            if ms >= 8000:
                time.sleep(4)
                for c in r.players():
                    c.shot(f"cut{ms}_{seg['kind']}_late")
        time.sleep(max(0, t0 + (n + 1) * ms / 1000 + n * 4 - time.monotonic()))
        if n < times - 1:
            time.sleep(4)
    secs, ticks = time.monotonic() - t0, r.ticks(seg) - tick0
    rate = ticks / (60 * secs * r.a.speed)
    held = log.find(r"the (world|segment) holds.*", m)
    if not both:
        r.step(f"{label}: the partner's ticks go on", secs > 0.5 and (rate > 0.75 or ms < 1000) and not held,
               f"{ticks} ticks in {secs:.1f} s ({rate * 100:.0f} %)" + (", held" if held else ""))
    slots = [0 if c is r.a1 else 1 for c in who]
    ok = r.until(lambda: not r.running(seg) or all(len(log.all(rf"slot {k}: the player from tick", m)) >= 1 for k in
                                                   slots) or (ms < 1000 and log.find(r"slot \d is back", m))
                 or log.find(r"(world|segment) runs on after", m), 25)    # (the last: a build before CTMDROP1, or both)
    back_s = time.monotonic() - t0 - secs
    time.sleep(3)
    ok = ok and r.running(seg) and r.segment()["number"] == seg["number"] and all(
        not c.log.find(r"ui: career: parked|back to the hub|resynchronising", c.page) for c in r.players())
    r.step(f"{label}: rides on in the same segment, nobody loads", ok, f"{back_s:.1f} s after the link" if ok else "")
    if seg["kind"] == "world" and not both:
        parks, back = log.all(r"park slot \d kind drop", m), log.all(r"unpark slot \d", m)
        long = ms * r.a.speed >= 3500 + 500 * (r.a.speed - 1)
        r.step(f"{label}: {'parked meanwhile, then beside the partner' if long else 'its rider never parks'}",
               ok and (len(back) == len(parks) >= 1 if long else not parks),
               f"{len(parks) - len(back)} parks, {len(back)} returns")
        p = r.places(r.a1)
        if ok and long and len(p) == 2:
            d = sum((p[0][i] - p[1][i]) ** 2 for i in (1, 2, 3)) ** 0.5
            r.note(f"  the two are {d:.0f} units apart at locations {p[0][0]} and {p[1][0]}")
            if shots:
                for c in r.players():
                    c.shot(f"cut{ms}_{seg['kind']}_back")
    if not ok:
        r.step(f"{label}: both ride again somewhere", settle(r), "")
    time.sleep(2)
    return ok


def cutworld(r):
    """In the world: cuts of 0.7 to 20 s, three in a row, both players at once."""
    drop_link(r)
    if not go(r, r.a1, 14 if r.segment()["location"] != 14 else 0):
        return
    r.until(lambda: r.ticks() > 900, 40)
    for ms in (700, 1500, 2500, 4000, 8000, 20000):
        cut_now(r, [r.b1], ms, f"world, {ms / 1000:g} s", shots=True)
    cut_now(r, [r.b1], 1500, "world, 1.5 s three times", times=3)
    drop_place(r)
    cut_now(r, [r.a1], 4000, "world, the host's 4 s")
    cut_now(r, [r.a1, r.b1], 1500, "world, both 1.5 s")
    cut_now(r, [r.a1, r.b1], 4000, "world, both 4 s")
    r.hashes("after the world's cuts")
    r.store_check("after the world's cuts")


def drop_place(r):
    """A fresh world, away from what the autopilots ride into."""
    seg = r.segment()
    go(r, r.a1, 14 if seg["location"] != 14 else 0)
    r.until(lambda: r.ticks() > 900, 40)


def cut_event(r, loc, event, plan, label, **kw):
    """The event at LOC with PLAN's cuts: (its race tick, who, ms) each, then its end as ride_event checks it."""
    drop_link(r)
    seg = go(r, r.a1, loc, event)
    if not seg:
        return
    done = []

    def cuts():
        for tick, who, ms in plan:
            r.until(lambda: r.ticks(seg) >= tick or not r.running(seg), 600, 0.1)
            if not r.running(seg):
                break
            cut_now(r, who, ms, f"{label}, {' and '.join(c.name for c in who)} {ms / 1000:g} s at tick {tick}",
                    shots=ms >= 8000)
            done.append(ms)
    t = threading.Thread(target=cuts, daemon=True)
    t.start()
    ride_event(r, r.a1, loc, event, seg=seg, **kw)
    t.join(60)
    r.step(f"{label}: every cut was made", len(done) == len(plan), f"{len(done)} of {len(plan)}")


def cutrace(r):
    """In the Race at Snow Jam: a short cut, a long one, both at once; medals and cash right after."""
    a, b = r.a1, r.b1
    cut_event(r, 0, 0, [(1200, [b], 1500), (2700, [b], 8000), (6000, [a, b], 2500)], "race", want_medal=True)
    r.hashes("after the race's cuts")


def cuttrick(r):
    """In the Slopestyle at R&B, in its heats (the points: a test switch)."""
    scores = ("150000,200000,310000",) * 2
    r.event_env = {"event__SSX3_CTM_TEST_SCORES": scores[0], "event__SSX3_CTM_TEST_SCORES1": scores[1]}
    for c in r.players():
        c.send(f"env SSX3_CTM_TEST_SCORES={scores[0]}", f"env SSX3_CTM_TEST_SCORES1={scores[1]}")
    cut_event(r, 5, 1, [(1200, [r.b1], 4000), (3600, [r.a1], 2500)], "slopestyle", want_medal=True)
    r.event_env = {}
    r.hashes("after the slopestyle's cuts")


def cutfinish(r):
    """A cut over the last heat's finish of the Race at Snow Jam ($CTM_FINISH: the race tick, from a run before)."""
    cut_event(r, 0, 0, [(int(os.environ.get("CTM_FINISH", "33300")), [r.b1], 8000)], "finish", want_medal=True)
    r.hashes("after the finish's cut")


def cutline(r):
    """A cut over the last line of the Race at Snow Jam itself ($CTM_LINE): the bot's finish is the rider's, a medal
    for both; the event ends with that player gone, so the partner rides on alone, and Rejoin brings both together."""
    a, b = r.a1, r.b1
    drop_link(r)
    seg = go(r, a, 0, 0)
    if not seg:
        return
    log = r.server_log()
    r.until(lambda: r.ticks(seg) >= int(os.environ.get("CTM_LINE", "33900")) or not r.running(seg), 900, 0.1)
    b.page = b.log.mark()
    b.send("env SSX3_NET_SIM=", "cut 20000")
    over = r.until(lambda: log.find(r"\[ctm\] event over: .*"), 60)
    bot = log.find(r"slot 1 crossed the finish line at race tick (3\d{4}) \(the bot driving")
    r.step("the bot rides the lost player over the last line", bot, bot.group(0)[14:80] if bot else "")
    r.step("a medal and its cash for both", over and len(re.findall(r"medal gold, cash \$[1-9]", over.group(0))) == 2,
           over.group(0)[-90:] if over else "no end line")
    nxt = r.next_segment(seg, 60)
    r.step("the partner rides on alone", nxt and nxt["riders"] == 1 and nxt["kind"] == "world" and r.ridden(nxt), "")
    if nxt:
        back(r, b, nxt, "a cut over the last line")
    r.store_check("after a cut over the last line")
    stored = r.hublog.find(r"segment 2: co-op commit 1 \(segment\) stored for both careers: \w+ \(.*?\), (\w{12})")
    r.step("the lost player's game takes the server's career, not its own guess", stored and
           b.log.find(r"\[hub\] career: " + stored.group(1), b.page), stored.group(1) if stored else "")
    r.hashes("after a cut over the last line", gone=b)


def cutload(r):
    """The link cut while the next segment loads."""
    drop_link(r)
    drop_place(r)
    for ms in (4000, 8000):
        was = r.segment()
        propose(r, r.a1, 0 if was["location"] != 0 else 14, -1, "cross")
        seg = r.next_segment(was, 25)
        if not r.step("the next segment loads", seg, ""):
            return
        r.until(lambda: r.server_log().find(r"slot 1 reports its load"), 30, 0.05)
        r.b1.send(f"cut {ms}")
        ok = r.until(lambda: r.ticks(seg) > 900 or not r.running(seg), 90)
        time.sleep(ms / 1000)
        s = settle(r, 60)
        r.step(f"a load with a {ms / 1000:g} s cut: both ride it", ok and s and s["number"] == seg["number"], "")
    r.hashes("after the loads' cuts")
    r.store_check("after the loads' cuts")


def cutlodge(r):
    """The lodge's door with the partner's link gone: in at once; the partner, back, finds the lodge open for it. Then a
    link lost inside it for a while."""
    a, b = r.a1, r.b1
    drop_link(r)
    if r.segment()["location"] == 17:
        go(r, a, 0)
    doors = "1500:0"
    r.server_env(world__SSX3_CTM_LODGE_TEST=doors, world__SSX3_NET_LOG="15")
    for c in (a, b):
        c.send(f"env SSX3_CTM_LODGE_TEST={doors}", "auto 0", "pad 23=1")
    seg = go(r, a, 17)
    r.server_env(world__SSX3_NET_LOG="15")      # (the way back's server too: its tick lines are what cut_now counts)
    if not seg:
        return
    log = r.server_log()
    for c in (a, b):
        c.send("env SSX3_CTM_LODGE_TEST=", "pad 23=1")
        c.page = c.log.mark()
    r.until(lambda: r.ticks(seg) > 700, 40)
    b.send("cut 40000")
    r.step(f"{b.name}'s link lost: {a.name} at the door goes in, nobody asked", r.until(lambda: log.find(
        r"the partner gone: in, on its own"), 40), "")
    r.step(f"{a.name} is in the lodge", inside(r, a), "")
    a.shot("lodge_partner_lost")
    r.step(f"{b.name}, back, is in it too", inside(r, b), "")
    for c in (a, b):
        c.send("pad")
        riders_page(r, c)
    if out(r, seg):
        time.sleep(4)
        cut_now(r, [a], 4000, "world, after a lodge visit")
    r.server_env()
    r.hashes("after the lodge's cuts")
    r.store_check("after the lodge's cuts")


def desync(r):
    """States forced apart on one client (SSX3_NET_DESYNC), twice in the first world: put right, nobody stops. First."""
    r.b1_start = r.b1.start
    r.b1.start = lambda steps="", **kw: r.b1_start(steps, SSX3_NET_DESYNC="1500,7000", **kw)
    start(r)
    r.b1.start = r.b1_start
    seg, log = r.segment(), r.server_log()
    for n in (1, 2):
        ok = r.until(lambda: len(log.all(r"slot 1 DESYNC")) >= n or not r.running(seg), 150)
        r.step(f"desync {n} is seen", ok and r.running(seg), "")
        t0 = time.monotonic()
        ok = r.until(lambda: len(log.all(r"slot 1: the player from tick")) >= n or not r.running(seg), 40)
        bot = [m.group(1) for m in log.all(r"slot 1: the player from tick \d+ \(the bot drove (\d+) ticks")]
        r.step(f"desync {n}: put right in the running segment", ok and r.running(seg) and r.segment() == seg,
               f"{time.monotonic() - t0:.1f} s, the bot drove {bot[-1] if bot else '?'} ticks")
        r.step(f"desync {n}: no hold", not log.find(r"the (world|segment) holds"), "")
    r.store_check("after the desyncs")


def desyncrace(r):
    """States forced apart twice in the Race at Snow Jam: put right as in any online race, the event whole. First."""
    r.b1_start = r.b1.start
    r.b1.start = lambda steps="", **kw: r.b1_start(steps, SSX3_NET_DESYNC="4000,9600", **kw)
    start(r)
    r.b1.start = r.b1_start
    seg = go(r, r.a1, 0, 0)                     # (the first world ends before tick 4000: both fall in the race)
    if not seg:
        return
    log = r.server_log()
    for n in (1, 2):
        ok = r.until(lambda: len(log.all(r"slot 1 DESYNC")) >= n or not r.running(seg), 200)
        r.step(f"race: desync {n} is seen", ok and r.running(seg), "")
        ok = r.until(lambda: len(log.all(r"slot 1: the player from tick")) >= n or not r.running(seg), 40)
        bot = [m.group(1) for m in log.all(r"slot 1: the player from tick \d+ \(the bot drove (\d+) ticks")]
        r.step(f"race: desync {n}: put right, no hold",
               ok and r.running(seg) and not log.find(r"segment holds|world holds"),
               f"the bot drove {bot[-1] if bot else '?'} ticks in all")
    ride_event(r, r.a1, 0, 0, seg=seg, want_medal=True)
    r.store_check("after the race's desyncs")


def desync2(r):
    """Two desyncs close together: the bot would keep the rider for good, so both regroup. First, as desync."""
    r.b1_start = r.b1.start
    r.b1.start = lambda steps="", **kw: r.b1_start(steps, SSX3_NET_DESYNC="1500,2400", **kw)
    start(r)
    r.b1.start = r.b1_start
    seg, log = r.segment(), r.server_log()
    ok = r.until(lambda: len(log.all(r"slot 1 DESYNC")) >= 2 or not r.running(seg), 100)
    nxt = r.next_segment(seg, 60) if ok else None
    r.step("two desyncs close together: both regroup", nxt and nxt["riders"] == 2 and r.ridden(nxt), "")
    r.store_check("after two desyncs close together")


def killedevent(r):
    """A game killed in the Race: the bot rides on for it; the game started again goes straight back there."""
    a, b = r.a1, r.b1
    drop_link(r)
    seg = go(r, a, 0, 0)
    if not seg:
        return
    log = r.server_log()
    r.until(lambda: r.ticks() > 1500, 60)
    b.kill()
    t = r.ticks()
    r.step("the partner's race goes on", r.until(lambda: r.ticks() > t + 900, 40) and not log.find(r"segment holds"), "")
    b.start("signedin")
    b.page = 0
    m = log.mark()
    ok = r.until(lambda: log.find(r"slot 1: the player from tick", m) or not r.running(seg), 240)
    r.step("the game started again takes its rider back in the running race", ok and r.running(seg), "")
    ride_event(r, a, 0, 0, seg=seg, want_medal=True)
    r.hashes("after a killed game's return to a race")


def cutlong(r):
    """In the Race: a cut of 40 s, longer than the game waits (30 s): back in the hub, then in the running race again."""
    a, b = r.a1, r.b1
    drop_link(r)
    seg = go(r, a, 0, 0)
    if not seg:
        return
    log = r.server_log()
    r.until(lambda: r.ticks() > 1500, 60)
    b.page = b.log.mark()
    b.send("env SSX3_NET_SIM=", "cut 40000")
    t = r.ticks()
    ok = r.until(lambda: b.log.find(r"back to the hub", b.page), 60)
    r.step("the game gives up after 30 s; the partner's race goes on", ok and r.running(seg) and r.ticks() > t + 1200
           and not log.find(r"segment holds"), "")
    ok = r.until(lambda: log.find(r"slot 1: the player from tick") or not r.running(seg), 120)
    r.step("its rider is taken back in the running race", ok and r.running(seg), "")
    ride_event(r, a, 0, 0, seg=seg)
    r.hashes("after a 40 s cut in a race")


def solocut(r):
    """A solo career's world (after solo_start): a 2.5 s cut holds it and it runs on; no bot, no park, as before."""
    drop_link(r)
    a, seg = r.a1, go(r, r.a1, 14 if r.segment()["location"] != 14 else 0)
    if not seg:
        return
    r.until(lambda: r.ticks() > 900, 60)
    log = r.server_log()
    m = log.mark()
    a.send("cut 2500")
    ok = r.until(lambda: log.find(r"slot 0 is back after ([\d.]+) s", m) or not r.running(seg), 30)
    t = r.ticks()
    r.step("a solo world holds for a 2.5 s cut, then runs on", ok and r.until(lambda: r.ticks() > t + 300, 30)
           and r.running(seg) and not log.find(r"park slot|the bot drives it", m), ok.group(0) if ok else "")
    r.store_check("after a solo cut")


# round COCHAL: a first challenge of each kind with gates or objects of its own, by the location whose scripts make them
# (75677106: Make all the gates). Two a location: each rider runs one at the same time, then the other's.
CHALLENGES_OF = {1: (75677106, 1), 0: (74627175, 74629042), 14: (108183218, 108181783), 2: (76719026, 76718866),
                 3: (77767090, 1), 4: (78817202, 1), 8: (74627506, 1), 11: (57851426, 1), 12: (58899490, 1),
                 15: (109224995, 109224882), 6: (109225591, 1), 10: (76718418, 1), 16: (110272770, 110285234)}
QUIT_CHALLENGE = "press start.none.none.up.none.up.none.cross.none.none.up.none.cross 24"
RESTART_CHALLENGE = "press start.none.none.down.none.cross.none.none.up.none.cross 24"
OBJECTS_RX = r"tick (\d+): rider %d's Big Challenge %s (runs|is over): (\d+) objects( \(gates\))?, (\d+) in the world, " \
             r"(\d+) hidden on rider (\d)'s screen, (\d+) stood before"


def offers(r, loc, plan, **server):
    """Both ride LOC's world with the test offers PLAN ("rider:tick:id,..."). @return the segment"""
    r.server_env(world__SSX3_CTM_COOP_OFFER=plan, world__SSX3_CTM_MISSION_LOG=1, **server)
    for c in (r.a1, r.b1):
        c.send("pad", "auto 1", f"env SSX3_CTM_COOP_OFFER={plan}", "env SSX3_CTM_MISSION_LOG=1",
               *(f"env {k.split('__')[1]}={v}" for k, v in server.items()))
    seg = go(r, r.a1, loc)
    r.server_env()
    for c in (r.a1, r.b1):
        c.page = c.log.mark()
        c.send("env SSX3_CTM_COOP_OFFER=", "env SSX3_CTM_MISSION_LOG=", *(f"env {k.split('__')[1]}=" for k in server))
    return seg


def take(r, k, card=False):
    """Rider K's offer is open: its card, the stop, its Yes. @return the challenge's id, or None"""
    c, log = r.players()[k], r.server_log()
    along = rf"offered to rider {k} at tick \d+: the partner runs it"
    r.until(lambda: log.find(rf'Big Challenge (\d+) \("[^"]*"\) offered to rider {k} at tick', c.mark)
            or log.find(along, c.mark), 60)
    m = log.find(rf'Big Challenge (\d+) \("[^"]*"\) offered to rider {k} at tick', c.mark)
    if not m and log.find(along, c.mark):
        c.mark = log.mark()
        return None                             # (the place's only one: it rides along with the partner's)
    if not m:
        r.step(f"{c.name} is offered a Big Challenge", False)
        return None
    c.mark = log.mark()
    rx = r"\[card\] (?:sound: question .* for|shown:) \"BIG CHALLENGE"
    r.step(f"{c.name} sees its card", r.until(lambda: c.log.find(rx, c.page), 6), "")
    if card:
        c.shot("card")
    c.send("press cross")
    ok = r.until(lambda: log.find(rf"rider {k} (?:started|accepted) Big Challenge {m.group(1)}"), 12)
    if not ok:
        r.step(f"{c.name} starts Big Challenge {m.group(1)}", False)
    return m.group(1) if ok else None


def leave_challenge(r, k, cid):
    """Rider K ends its challenge CID: the pause menu's Quit Challenge, or the retry card's No when it was missed."""
    c, log = r.players()[k], r.server_log()
    m = log.mark()
    if len(log.all(rf"rider {k}'s Big Challenge {cid} failed at")) > len(log.all(rf"rider {k} (?:retried|gave up) Big "
                                                                                rf"Challenge {cid} ")):
        c.send("press triangle")
    else:
        c.send(QUIT_CHALLENGE)
    ok = r.until(lambda: log.find(rf"rider {k} (quit|gave up) Big Challenge {cid} at tick.*", m), 12)
    if not ok and log.find(rf"rider {k}'s Big Challenge {cid} failed at", m):
        c.send("press triangle")                # (missed while the menu was opened: the card asks)
        ok = r.until(lambda: log.find(rf"rider {k} (quit|gave up) Big Challenge {cid} at tick.*", m), 12)
    return r.step(f"{c.name} leaves it (Quit Challenge, or the retry card's No)", ok, ok.group(0) if ok else "")


def seen(r, k, cid, state, secs=12):
    """The objects of rider K's challenge CID in STATE as each game last logged them.
    @return [(objects, gates, in the world, hidden, in the world before it)] of both, or None"""
    rx = OBJECTS_RX % (k, cid)

    def last(c):
        n = [m for m in c.log.all(rx, c.page) if m.group(2) == state]
        return n and (int(n[-1].group(3)), bool(n[-1].group(4)), int(n[-1].group(5)), int(n[-1].group(6)),
                      int(n[-1].group(8)))
    r.until(lambda: all(last(c) for c in r.players()), secs)
    out = [last(c) for c in r.players()]
    return out if all(out) else None


def objects(r):
    """Every kind of Big Challenge with gates or objects of its own (CTM_STEPS=1,0,...: these locations only), one of
    each rider's at once, then the other way round: both screens have all of them; quit from the pause menu: gone."""
    if r.a1.proc is None:
        start(r)
    todo = [int(x) for x in os.environ.get("CTM_STEPS", "").split(",") if x] or list(CHALLENGES_OF)
    counted = 0
    for loc in todo:
        p, q = CHALLENGES_OF[loc]
        seg = offers(r, loc, f"1:900:{p},0:960:{q},0:6000:{p},1:6060:{q}")
        if not seg:
            continue
        for c in r.players():
            c.mark = 0
        for turn in (0, 1):
            order = (1, 0) if turn == 0 else (0, 1)
            if turn:                            # (an icon beside the rider asks again: a No, then the second offers)
                r.until(lambda: r.ticks() >= 5400, 120)     # (its line comes every 1800 ticks)
                time.sleep(5.0 / r.a.speed)
                for c in r.players():
                    c.send("press triangle")
                time.sleep(1.5 / r.a.speed)
                for c in r.players():
                    c.mark, c.page = r.server_log().mark(), c.log.mark()
            ran, on = {}, r.server_log().mark()
            for k in order:
                cid = take(r, k, card=turn == 0 and loc == todo[0])
                if cid and not r.server_log().find(rf"rider {k} accepted Big Challenge {cid} at tick \d+, but the "
                                                   r"partner", on):
                    ran[k] = cid                # (else it rides along with the partner's: over with that one)
            time.sleep(4.0 / r.a.speed)
            for k, cid in ran.items():
                n = seen(r, k, cid, "runs", 6)
                own = int(cid) in (p, q)
                if not own and not n:
                    continue                    # (the location's first challenge: one without objects)
                ok = n and n[0][0] > 0 and n[0][:3] == n[1][:3] and n[0][3] == n[1][3] == 0 and n[0][2] > 0
                counted += bool(ok and own)
                r.step(f"{PLACES[loc]}: {r.players()[k].name}'s {cid}: its objects on both screens", ok,
                       f"(objects, gates, in the world, hidden, before) {n}")
            for c in r.players():
                c.shot(f"objects_{loc}_{turn}")
            for c in r.players():
                c.send("auto 0", "pad 23=1")    # (no other icon met from here to the next offers)
            for k, cid in ran.items():
                leave_challenge(r, k, cid)
            time.sleep(2.0 / r.a.speed)
            for k, cid in ran.items():
                was, n = seen(r, k, cid, "runs", 1), seen(r, k, cid, "is over", 4)
                if was:
                    r.step(f"{PLACES[loc]}: {cid} over: none left but what stood there", n and n[0] == n[1]
                           and n[0][2] <= n[0][4],
                           f"(objects, gates, in the world, hidden, before) {n}")
        r.hashes(f"after the challenges at {PLACES[loc]}")
    r.step("challenges with objects proved", counted > 0, f"{counted}")


def endings(r):
    """A challenge of each rider's with objects, left by a change of location, then passed (test switches): none left."""
    if r.a1.proc is None:
        start(r)
    for name, server, rx in (
            ("left by the location's end", {"world__SSX3_CTM_COOP_LEAVE": "1:3600:1,0:3900:1"},
             r"SSX3_CTM_COOP_LEAVE: rider {k} "),    # (first: a passed one is not offered again)
            ("passed", {"world__SSX3_CTM_COOP_PASS_TEST": "3900,3600"}, r"rider {k} passed Big Challenge")):
        if not offers(r, 0, "1:900:74627175,0:960:74629042", **server):
            return
        for c in r.players():
            c.mark = 0
        ran = {k: take(r, k) for k in (1, 0)}
        for k, cid in ran.items():
            n = seen(r, k, cid, "runs", 8)
            r.step(f"{r.players()[k].name}'s {cid} runs: its objects on both screens", n and n[0] == n[1]
                   and n[0][2] > n[0][4], f"{n}")
        for k, cid in ran.items():
            ok = r.until(lambda k=k: r.server_log().find(rx.format(k=k)), 60)
            n = seen(r, k, cid, "is over", 8)
            r.step(f"{r.players()[k].name}'s {cid} {name}: none left but what stood there", ok and n and n[0] == n[1]
                   and n[0][2] <= n[0][4] + 2 * (name == "passed"),   # (its icon as a passed one: two objects)
                   f"(objects, gates, in the world, hidden, before) {n}")
        r.hashes(f"after the challenges {name}")


def placed(r, c):
    """Where C's game has both riders. @return [(x, y, z), (x, y, z)]"""
    since = c.log.mark()
    c.send("where")
    rx = r"\[test\] rider (\d) at location -?\d+, \((-?\d+) (-?\d+) (-?\d+)\)"
    r.until(lambda: len(c.log.all(rx, since)) >= 2, 5, 0.05)
    at = {int(m.group(1)): tuple(int(m.group(i)) for i in (2, 3, 4)) for m in c.log.all(rx, since)}
    return [at[0], at[1]] if len(at) == 2 else None


def speed_of(r, c, k):
    """Rider K's way in one second of the game."""
    p = placed(r, c)
    t = r.ticks()
    r.until(lambda: r.ticks() >= t + 60, 5, 0.05)
    q = placed(r, c)
    return sum((a - b) ** 2 for a, b in zip(p[k], q[k])) ** 0.5 if p and q else -1.0


def challenge(r):
    """The card stops the rider (offer and retry), its answer lets go; the pause menu's Restart and Quit Challenge by
    either rider; no Session, no Transport while one runs, the partner told so; a pass, a location change after it."""
    if r.a1.proc is None:
        start(r)
    a, b = r.players()
    if not offers(r, 1, "0:900:1,1:960:75677106,1:9000:75677106"):
        return
    log = r.server_log()
    a.mark = b.mark = 0
    m = r.until(lambda: log.find(r"offered to rider 0 at tick") and log.find(r"offered to rider 1 at tick"), 60)
    r.step("both are offered a Big Challenge", m, "")
    t = r.ticks()
    r.until(lambda: r.ticks() > t + 300, 30)
    for c in (a, b):
        rx = r"\[card\] (?:sound: question .* for|shown:) \"BIG CHALLENGE"
        r.step(f"{c.name} sees its card", c.log.find(rx, c.page), "")
    for k, c in enumerate((a, b)):
        c.shot("card_stopped")
        v = speed_of(r, c, k)
        r.step(f"{c.name} stands while its card asks", 0 <= v < 40, f"{v:.1f} units in a second")
    r.until(lambda: r.ticks() > 960 + 1000, 30)
    r.step("the card waits past the old 15 s", not log.find(r"not answered in"), "")
    b.send("press start.none.none.cross 24")    # (the menu over the card: Return)
    time.sleep(3.5)
    r.step("the pause menu's Cross does not answer the card under it",
           b.log.find(r"pause menu \d+: the race runs on", b.page)
           and not log.find(r"rider 1 started Big Challenge"), "")
    a.send("press triangle")
    r.step("a No lets go", r.until(lambda: log.find(r"rider 0 declined Big Challenge"), 10), "")
    m = log.mark()
    b.send("auto 0")                            # (the bot jumps when it stands: its Cross was a Yes)
    time.sleep(1)
    a.send("transport 5 -1")                    # (its card lies over the partner's challenge's: that one has the pad)
    r.until(lambda: log.find(r"rider 0 proposes a Transport", m), 10)
    time.sleep(1.5)
    b.shot("transport_over_challenge")
    b.send("press triangle")
    r.step("a Transport's card over the challenge's: its No answers the Transport alone",
           r.until(lambda: log.find(r"rider 1 declines rider 0's Transport", m), 8)
           and not log.find(r"rider 1 (declined|started) Big Challenge", m), "")
    b.send("auto 1")
    time.sleep(4)                               # (the challenge's card comes back)
    t = r.ticks()
    b.send("press cross")
    r.step("the partner starts its", r.until(lambda: log.find(r"rider 1 started Big Challenge 75677106"), 10), "")
    r.until(lambda: r.ticks() > t + 180, 20)
    v = speed_of(r, a, 0)
    r.step(f"{a.name} rides on", v > 40, f"{v:.1f} units in a second")
    time.sleep(3)
    b.send("press start")
    time.sleep(2)
    b.shot("pause_challenge")
    b.send("press cross")
    time.sleep(1)
    was, mark = r.segment(), log.mark()
    b.send("transport 5 -1", "session 2")
    time.sleep(3)
    r.step("the runner's Transport and Session are refused", not log.find(r"proposes a Transport|session point", mark)
           and r.running(was), "")
    m = log.mark()
    a.send("transport 5 -1")
    r.step("the partner's Transport is refused: it is told why",
           r.until(lambda: log.find(r"not asked: rider 1 has a Big Challenge", m), 8),
           "")
    time.sleep(0.6)
    a.shot("transport_busy")
    b.shot("transport_busy")
    b.send(RESTART_CHALLENGE)
    r.step("Restart Challenge", r.until(lambda: log.find(r"rider 1 restarted Big Challenge 75677106"), 20), "")
    time.sleep(3)
    n = seen(r, 1, "75677106", "runs", 6)
    r.step("its gates again on both screens", n and n[0] == n[1] and n[0][2] > 0 and n[0][3] == 0, f"{n}")
    b.send("auto 0", "pad 22=1")                # (seated at the start until it pushes off)
    time.sleep(2)
    b.send("pad", "auto 1")
    m = r.until(lambda: log.find(r"rider 1's Big Challenge 75677106 failed at tick"), 180)
    r.step("the partner rode through its gates: none tripped or taken",
           log.find(r"rider 0 touches \S+ of rider 1's Big Challenge 75677106: passed"), "")
    r.step("missed: the retry card", m, "")
    a.send("auto 0", "press triangle")          # (the autopilot meets icons: no card of its own from here on)
    time.sleep(1)
    a.send("pad 23=1")
    if m:
        t = r.ticks()
        r.until(lambda: r.ticks() > t + 420, 30)
        v = speed_of(r, b, 1)
        b.shot("retry_stopped")
        r.step(f"{b.name} stands while the retry card asks", 0 <= v < 40, f"{v:.1f} units in a second")
        b.send("press cross")
        r.step("the retry runs", r.until(lambda: log.find(r"rider 1 retried Big Challenge 75677106"), 10), "")
        time.sleep(3)
        mark = log.mark()
        a.send("press start")
        b.send("press start")
        froze = r.until(lambda: log.find(r"the world freezes after tick", mark), 8)
        time.sleep(2)
        b.send("press up.none.up.none.cross.none.none.up.none.cross 24")    # (its menu is open: Quit Challenge)
        r.step("Quit Challenge with both paused: the world runs again, the challenge is over", froze and r.until(
               lambda: log.find(r"rider 1 quit Big Challenge 75677106", mark), 20), "")
        a.send("press cross")                   # (Return)
    time.sleep(2)
    n = seen(r, 1, "75677106", "is over", 6)
    r.step("over: no gate left on either screen", n and n[0] == n[1] and n[0][2] <= n[0][4], f"{n}")
    r.hashes("after the challenge")
    for c in (a, b):
        c.send("pad", "auto 1")
    nxt = go(r, b, 5)
    r.step("the runner's Transport is there again", nxt, "")
    r.store_check("after the challenges")


END_EVENT = "press start.none.none.up.none.up.none.cross.none.none.up.none.cross 24"
RESTART_EVENT = "press start.none.none.down.none.cross.none.none.up.none.cross 24"
AGREE = "pad 10=1 8=1"


def eventvote(r):
    """End Event and Restart Event of a co-op event (a Race, a Slopestyle): no answer, a Yes, by either rider."""
    if r.a1.proc is None:
        start(r)
    a, b = r.players()

    def ask(who, other, keys, name, answer):
        m = log.mark()
        who.send("auto 0", keys)
        ok = r.until(lambda: log.find(rf"rider \d's {name}: the partner's card", m), 25)
        time.sleep(1.0)
        who.shot(name.split()[0].lower() + "_asking")
        other.shot(name.split()[0].lower() + "_asked")
        r.step(f"{who.name} asks: {name}", ok, "")
        if answer:
            other.send("auto 0", answer)
            time.sleep(1.2)
            other.send("pad", "auto 1")
        who.send("auto 1")
        return m

    for loc, event in ((0, 0), (5, 1)):
        marks = {c.name: c.log.mark() for c in (a, b)}
        seg = go(r, a, loc, event)
        if not seg:
            return
        log = r.server_log()
        r.until(lambda: log.find(r"heat 1") and r.ticks() > 1500, 90)
        b.send("press start.none.none.down.none.cross 24")      # (the menu, then its question; Return)
        time.sleep(1.2)
        b.shot("pause_event")
        time.sleep(2.5)
        b.shot("pause_event_question")
        b.send("press triangle.none.none.none.triangle 24")
        time.sleep(3)
        m = ask(b, a, RESTART_EVENT, "Restart Event", "press triangle")     # (a handplant: no answer)
        ok = r.until(lambda: log.find(r"did not answer rider 1's Restart Event", m), 20)
        r.step("a Triangle alone answers nothing, 15 s close it: the event runs on", ok and r.running(seg)
               and not log.find(r"(accepts|declines) rider 1's Restart Event", m), "")
        b.shot("restart_unanswered")
        time.sleep(4)
        m = ask(b, a, RESTART_EVENT, "Restart Event", AGREE)
        t = time.monotonic()
        ok = r.until(lambda: log.find(r"co-op event: Restart Event at race tick (\d+)", m), 8)
        again = ok and r.until(lambda: log.find(r"heat 2: the event restarts", m), 20)
        r.step("a Yes: heat 1 again for both", again and r.running(seg), f"{time.monotonic() - t:.1f} s")
        r.until(lambda: log.find(r"^\[race\] start: race tick \d+ = AI tick 0", m), 40)
        time.sleep(8 / r.a.speed)               # (its countdown: no pause menu online before the gate opens)
        base = r.ticks()
        r.step("both ride it", r.until(lambda: r.ticks() > base + 900, 60) and r.running(seg), "")
        for c in (a, b):
            c.shot("restarted")
        r.hashes("after a restart")
        r.bodies("after a Restart Event", seg, marks)
        m = ask(a, b, END_EVENT, "End Event", AGREE)
        nxt = r.next_segment(seg, 60)
        r.step("a Yes to End Event: both on the mountain", nxt and nxt["kind"] == "world" and nxt["riders"] == 2
               and nxt["location"] == loc and r.ridden(nxt), "")
        r.step("nobody reads that the event was stopped", not a.log.find(r"The event was stopped") and
               not b.log.find(r"The event was stopped"), "")
        r.store_check("after an End Event")


def manyheats(r):
    """Two co-op Races of many line-ups in one segment, by Restart Event (5: the most), the first then ridden to its 8th
    heat: each rider in its own body, and neither the game's heap nor its textures grow (round HEATBODY)."""
    if r.a1.proc is None:
        start(r)
    a, b = r.players()
    for heats in (8, 6):
        marks = {c.name: c.log.mark() for c in (a, b)}
        seg = go(r, a, 0, 0)
        if not seg:
            return
        log = r.server_log()
        for heat in range(2, 7):
            r.until(lambda: len(log.all(r"^\[race\] countdown: after")) >= heat - 1, 60)
            time.sleep(6 / r.a.speed)
            m = log.mark()
            a.send("auto 0", RESTART_EVENT)
            r.until(lambda: log.find(r"rider 0's Restart Event: the partner's card", m), 25)
            time.sleep(1.0)
            b.send("auto 0", AGREE)
            time.sleep(1.2)
            for c in (a, b):
                c.send("pad", "auto 1")
            if not r.step(f"a Restart Event into heat {heat}", r.until(
                    lambda: log.find(rf"^\[race\] heat {heat}: the event restarts", m), 25) and r.running(seg), ""):
                break
        r.until(lambda: len(log.all(r"^\[race\] countdown: after")) >= heats or not r.running(seg),
                60 + 900 * (heats > 6))
        time.sleep(5)
        r.bodies(f"{heats} heats of one event", seg, marks)
        for who, lg, since in (("server", log, 0), *((c.name, c.log, marks[c.name]) for c in (a, b))):
            ms = lg.all(r"\[ctm\] body: .*heap: (\d+) KB in use; (\d+) textures", since)
            kb, tex = [int(x.group(1)) for x in ms], [int(x.group(2)) for x in ms]
            # (a line-up's own size differs: the last heats against the first ones)
            r.step(f"the heap and the textures do not grow: {who}", len(kb) == heats
                   and max(kb[-3:]) < max(kb[:3]) + 1500 and max(tex[-3:]) < max(tex[:3]) + 40, f"KB {kb}, textures {tex}")
        m = log.mark()
        a.send("auto 0", END_EVENT)
        r.until(lambda: log.find(r"rider 0's End Event: the partner's card", m), 25)
        time.sleep(1.0)
        b.send("auto 0", AGREE)
        nxt = r.next_segment(seg, 60)
        r.step("End Event: both on the mountain", nxt and nxt["kind"] == "world" and r.ridden(nxt), "")
        for c in (a, b):
            c.send("pad", "auto 1")
    r.hashes("after 14 heats")


def live_hashes(r, label):
    """Each client's newest process in the running segment: its checks so far, none bad (Run.hashes reads the segments'
    ends alone: in the middle of one it counts nothing of it)."""
    got = {}
    for c in r.players():
        text = max(c.dir.glob("log*.txt"), key=lambda p: p.stat().st_mtime).read_text(errors="replace")
        at = [m.start() for m in re.finditer(r"^\[race\] start: race tick 0 ", text, re.M)]
        ms = re.findall(r"^\[net\] tick \d+, .*hashes (\d+) checked, (\d+) bad", text[at[-1]:] if at else "", re.M)
        got[c.name] = tuple(int(x) for x in ms[-1]) if ms else (0, 0)
    des = len(r.server_log().all(r"DESYNC"))
    r.step(f"live hashes: {label}", all(n > 30 and not bad for n, bad in got.values()) and not des,
           ", ".join(f"{who} {n} checked, {bad} bad" for who, (n, bad) in got.items()) + f", {des} desync lines")


def heataway(r):
    """The partner away as a Race's line-up changes: its link cut over a Restart Event, then its game killed in heat 2
    and in heat 3 and started again (it replays each heat): everyone's riders in the same bodies (round HEATBODY)."""
    a, b = r.a1, r.b1
    drop_link(r)
    marks = {c.name: c.log.mark() for c in (a, b)}
    seg = go(r, a, 0, 0)
    if not seg:
        return
    log = r.server_log()
    r.until(lambda: r.ticks() > 1200, 60)
    b.send("cut 9000")
    time.sleep(4)
    m = log.mark()
    a.send("auto 0", RESTART_EVENT)
    r.step("a Restart Event with the partner's link cut", r.until(
        lambda: log.find(r"^\[race\] heat 2: the event restarts", m), 25) and r.running(seg), "")
    a.send("pad", "auto 1")
    r.step("the partner is back in heat 2", r.until(lambda: log.find(r"slot 1: the player from tick", m), 60), "")
    t = r.ticks()
    r.until(lambda: r.ticks() > max(t + 900, 3800), 60)     # (a client logs its counts every 3600 ticks)
    live_hashes(r, "after the cut over a restart")
    r.bodies("a link cut over a restart", seg, marks)
    for heat in (2, 3):
        if heat == 3:
            m = log.mark()
            a.send("auto 0", RESTART_EVENT)
            r.until(lambda: log.find(r"rider 0's Restart Event: the partner's card", m), 25)
            time.sleep(1.0)
            b.send("auto 0", AGREE)
            r.step("a Restart Event into heat 3, by both", r.until(
                lambda: log.find(r"^\[race\] heat 3: the event restarts", m), 25) and r.running(seg), "")
            for c in (a, b):
                c.send("pad", "auto 1")
            r.until(lambda: len(log.all(r"^\[race\] countdown: after")) >= 3, 30)
            time.sleep(10)
        b.kill()
        t = r.ticks()
        r.until(lambda: r.ticks() > t + 600, 40)
        b.start("signedin", SSX3_NET_LOG="300")
        b.page = marks[b.name] = 0
        m = log.mark()
        ok = r.until(lambda: log.find(r"slot 1: the player from tick", m) or not r.running(seg), 150)
        if not r.step(f"the game started again takes its rider back in heat {heat}", ok and r.running(seg), ""):
            return
        t = r.ticks()
        r.until(lambda: r.ticks() > t + 900, 60)
        r.bodies(f"a game started again in heat {heat}", seg, marks)
        live_hashes(r, f"after its return in heat {heat}")


def eventaway(r):
    """The partner's game is killed in a Race (the bot rides its rider): Restart Event and End Event need no vote."""
    a, b = r.a1, r.b1
    drop_link(r)
    seg = go(r, a, 0, 0)
    if not seg:
        return
    log = r.server_log()
    r.until(lambda: r.ticks() > 1200, 60)
    b.kill()
    t = r.ticks()
    r.until(lambda: r.ticks() > t + 600, 40)
    m = log.mark()
    a.send("auto 0", RESTART_EVENT)
    ok = r.until(lambda: log.find(r"heat 2: the event restarts", m), 25)
    r.step("a Restart Event with the partner away: at once", ok and log.find(r"away: no vote", m)
           and not log.find(r"the partner's card", m) and r.running(seg), "")
    a.send("auto 1")
    t = r.ticks()
    r.until(lambda: r.ticks() > t + 900, 60)
    m = log.mark()
    a.send("auto 0", END_EVENT)
    nxt = r.next_segment(seg, 60)
    r.step("an End Event with the partner away: at once, on the mountain", nxt and nxt["kind"] == "world"
           and log.find(r"away: no vote", m) and r.ridden(nxt), "")
    a.send("auto 1")
    r.hashes("after the partner was away")


def eventquit(r):
    """One Quits in a Race: it leaves the session, the partner rides on in the world, told who stopped the event."""
    a, b = r.a1, r.b1
    seg = go(r, a, 0, 0)
    if not seg:
        return
    r.until(lambda: r.ticks() > 900, 60)
    for c in (a, b):
        c.page = c.log.mark()
    a.send("press start.none.none.up.none.cross 24")
    t = time.monotonic()
    nxt = r.next_segment(seg, 40)
    r.step("the next segment comes at once", nxt and nxt["kind"] == "world" and nxt["riders"] == 1,
           f"{time.monotonic() - t:.1f} s after the Quit's first press, its server up")
    ok = r.until(lambda: b.log.find(r"ui: career: The event was stopped: (.*)", b.page), 10)
    b.shot("event_stopped")
    time.sleep(4.0)
    b.shot("event_stopped_loading")
    r.step("the partner reads who stopped it", ok and "RiderA quit" in ok.group(0), ok.group(1) if ok else "")
    r.step("the one who quit does not read it", not a.log.find(r"ui: career: The event was stopped", a.page), "")
    r.step("the partner rides the world", r.ridden(nxt), "")
    r.store_check("after a Quit in an event")


def lodgebusy(r):
    """The lodge's door (a test switch) with the partner on a Big Challenge: not asked, the asker reads why."""
    a, b = r.a1, r.b1
    if a.proc is None:
        start(r)
    for c in (a, b):
        c.send("env SSX3_CTM_LODGE_TEST=2400:0")
    seg = offers(r, 1, "1:900:1", world__SSX3_CTM_LODGE_TEST="2400:0")
    for c in (a, b):
        c.send("env SSX3_CTM_LODGE_TEST=")
    if not seg:
        return
    b.mark = 0
    cid, log = take(r, 1), r.server_log()
    if not cid:
        return
    ok = r.until(lambda: log.find(r"rider 0's lodge at location 17 not asked"), 60)
    time.sleep(0.6)
    a.shot("lodge_busy_asker")
    b.shot("lodge_busy_partner")
    r.step("the lodge's door: the partner on a Big Challenge is not asked", ok and r.running(seg)
           and not log.find(r"boundary"), "")
    leave_challenge(r, 1, cid)


def quits(r):
    """One Quits and the other rides on solo; the quitter joins again from the career page."""
    a, b, was = r.a1, r.b1, r.segment()
    a.page = a.log.mark()
    a.send("press start.none.none.up.none.cross 24")
    seg = r.next_segment(was, 60)
    r.step("one Quits: the partner rides on solo", seg and seg["riders"] == 1 and r.ridden(seg), "")
    time.sleep(4)
    a.shot("after_quit")
    b.shot("partner_left")
    time.sleep(10)
    a.send("hub focus:together," + CLICK)
    nxt = r.next_segment(seg, 60)
    r.step("the quitter joins again", nxt and nxt["riders"] == 2 and r.ridden(nxt), "")
    r.store_check("after a Quit and a return")


def crash(r):
    """The race server killed mid-segment: at most the ride since its last commit is lost; both ride on."""
    seg, log = r.segment(), r.server_log()
    r.until(lambda: r.hublog.find(rf"segment {seg['number']}: co-op commit \d+ \(interim\)"), 200, 1.0)
    time.sleep(12)
    before = r.careers()
    for c in (r.a1, r.b1):
        c.page = c.log.mark()
    os.kill(seg["pid"], signal.SIGKILL)
    r.note(f"  the race server (pid {seg['pid']}) killed at tick {r.ticks()}")
    time.sleep(6)
    for c in (r.a1, r.b1):
        c.shot("server_died")
    ok = r.until(lambda: all(c.log.find(r"ui: career: parked", c.page) for c in (r.a1, r.b1)), 60)
    r.step("a dead race server: both back on the career page", ok, "")
    time.sleep(1)
    for c in (r.a1, r.b1):
        c.shot("server_died_page")
    now = r.careers()
    r.step("the careers stand at the last commit", all(now[k]["hash"] == before[k]["hash"] for k in now), "")
    r.a1.send("hub focus:cont," + CLICK)
    nxt = r.next_segment(seg, 60)
    r.step("Continue: both ride again", nxt and nxt["riders"] == 2 and r.ridden(nxt), "")
    r.store_check("after a dead race server")
    del log


def hubstop(r):
    """The hub restarts (systemctl's way) mid-session: every segment commits first; the players start again."""
    hub_restart(r, False)


def hubkill(r):
    """The hub killed mid-session, its race servers with it (the container's way): nothing committed is lost."""
    hub_restart(r, True)


def hub_restart(r, kill):
    a, b, seg = r.a1, r.b1, r.segment()
    label = "a killed hub" if kill else "a hub restart"
    r.until(lambda: r.ticks() > 1500, 60, 1.0)
    before = {c.name: r.summary(c.name) for c in (a, b)}
    for c in (a, b):
        c.page = c.log.mark()
    r.hub_stop(kill)
    if kill:
        os.kill(seg["pid"], signal.SIGKILL)
    time.sleep(8)
    for c in (a, b):
        c.shot("hub_gone")
    r.hub_start()
    r.store_check(f"after {label}")
    now = {c.name: r.summary(c.name) for c in (a, b)}
    r.note("  " + "; ".join(f"{k}: ${before[k]['money']} -> ${now[k]['money']}" for k in now))
    time.sleep(15)
    for c in (a, b):
        r.step(f"{label}: {c.name}'s game runs on", c.alive(), "")
        c.shot("hub_back")
    ok = r.until(lambda: all(c.log.find(r"ui: career: parked", c.page) for c in (a, b)), 60)
    r.step(f"{label}: both see their session paused, to continue", ok, "")
    for c in (a, b):
        c.shot("hub_back_page")
    a.send("hub focus:cont," + CLICK)
    nxt = r.next_segment(None, 60)
    r.step(f"{label}: Continue: both ride again", nxt and nxt["riders"] == 2 and r.ridden(nxt), "")
    r.store_check(f"riding again after {label}")


def records(r):
    """The game's Records tab after the session's events: the co-op runs marked, on a board and in your bests."""
    a = r.a1
    since = a.log.mark()
    a.send("hub press:back")
    r.until(lambda: a.log.find(r"ui: the hub opens", since), 20)
    a.send("hub sleep:2,press:tabnext,press:tabnext,sleep:3")
    r.until(lambda: a.log.find(r"board \S+: ", since), 15)
    time.sleep(2)
    a.shot("records")
    a.send("hub focus:rb,press:confirm,sleep:2")
    m = r.until(lambda: a.log.find(r"(board \S+: .* career|bests: .*career.*)", since), 15)
    time.sleep(2)
    a.shot("records_bests")
    r.step("the Records tab marks the career's runs", m, m.group(0)[:120] if m else "")


def release(r):
    """A release build's clients (--exe and --server of one --build-id): the party, the ride together, two minutes of
    the world, by the steps given at the start and a scripted ride (no test control, no autopilot in a release)."""
    r.hub_start()
    r.usage_start()
    a, b = r.a1, r.b1
    ride = r.out / "ride.txt"
    with open(ride, "w") as f:                  # (forward, a jump every 5 s: pc/net's pad script)
        for s in (0, 1):
            f.write(f"0 {s} 22=1\n")
        for t in range(270, 20000, 300):
            f.write("".join(f"{t} {s} 10=1\n" for s in (0, 1)) + "".join(f"{t + 30} {s} 10=0\n" for s in (0, 1)))
    for c, other, wait in ((a, b, 2), (b, a, 10)):
        c.start(f"signin,name:{c.name},signedin" + (f",friend:{b.name}" if c is a else f",accept:{a.name}")
                + ",friends:1" + (f",invite:{b.name}" if c is a else ",acceptinvite")
                + f",party:2,sleep:{wait},ctm:open,sleep:3,focus:together,{CLICK}",
                SSX3_NET_PAD=c.path(ride) if not r.a.windows else "")
    s = r.next_segment(None, 200)
    r.need("release builds: a co-op world from the career page", s and s["kind"] == "world" and s["riders"] == 2, "")
    r.need("both ride it", r.ridden(s))
    r.until(lambda: r.ticks() > 7000 or not r.running(s), 150, 1.0)
    for c in (a, b):
        r.step(f"{c.name}'s release build ignores the test control",
               c.log.find(r"SSX3_TEST_CTL: ignored") and c.log.find(r"SSX3_TRACK_AUTOPILOT: ignored"), "")
    r.store_check("the release builds' session")


# round K16: the whole mountain, peak by peak: each event as (location, event), its Freestyle points forced (a test
# switch: the autopilot rides no tricks), the rest ridden

PEAKS = (((0, 0), (1, 0), (14, 4), (14, 6), (5, 1), (8, 3), (11, 2), (14, 5), (14, 9)),
         ((2, 0), (3, 0), (15, 4), (15, 7), (6, 1), (9, 3), (12, 2), (15, 5), (15, 10)),
         ((4, 0), (16, 4), (16, 8), (7, 1), (10, 3), (13, 2), (16, 5), (16, 11)))
EVENT_POINTS = {(14, 5): 150, (14, 9): 400, (15, 5): 250, (15, 10): 650, (16, 5): 350, (16, 11): 1500}
POINTS = {5: 350, 6: 700, 7: 900, 8: 150, 9: 150, 10: 150, 11: 500, 12: 600, 13: 700}    # (thousands, each player's)


PRICES = (250, 500, 750, 1000, 1250, 1500, 1750, 2000, 2500, 5000)  # an attribute point's, by level (CTM3_DESIGN.md)


def peak_events(r, p, which, shots=True):
    """The events WHICH (indexes of PEAKS[P]) in co-op, turn about who asks; every medal in both careers."""
    for k in which:
        loc, event = PEAKS[p][k]
        n = EVENT_POINTS.get((loc, event), POINTS.get(loc))
        pts = ",".join([str(n * 1000)] * 3) if n else None
        for n_try in range(4):                  # (a lost final or run is no fault: ridden again, as a player would)
            before = {c.name: r.summary(c.name) for c in r.players()}
            text = ride_event(r, r.players()[k % len(r.players())], loc, event, scores=(pts, pts) if pts else None,
                              limit=4500, shots=f"p{p + 1}_{loc}_{event}" if shots else "")
            if not r.segment() or not r.running(r.segment()):
                raise Stop("no segment runs")
            won = {c.name: medal_change(before[c.name], r.summary(c.name)) for c in r.players()}
            if all(won.values()) or not text:
                break
            r.note(f"  no medal yet ({text[:80]}): ridden again")
        r.step(f"{event_name(loc, event)} at {PLACES[loc]}: a medal in {'the career' if r.solo else 'both careers'}",
               all(won.values()), f"{won}, {n_try + 1} time(s)")


def peak_open(r, p, trophy):
    """Peak P (1, 2) opened by the peak before it: its pass in both careers, no switch."""
    now = {c.name: r.summary(c.name) for c in r.players()}
    r.step(f"Peak {p + 1} opens with Peak {p}'s {trophy} trophy{'' if r.solo else ', in both careers'}",
           all(v.get(f"peak{p + 1}") for v in now.values()), str({k: v.get(f"peak{p + 1}") for k, v in now.items()}))


def firstride(r):
    """Two new careers' first ride together, its opening pictured on both screens: side by side at the go."""
    r.begin()
    a, b = r.a1, r.b1
    career_page(r, a)
    a.send("hub focus:together," + CLICK)
    time.sleep(2)
    career_page(r, b)
    b.send("hub focus:together," + CLICK)
    s = r.next_segment(None, 90)
    r.need("the first segment is a co-op world", s and s["kind"] == "world" and s["riders"] == 2, "")
    for k in range(9):
        time.sleep(2.2)
        for c in (a, b):
            c.shot(f"opening{k}")
    r.need("both ride it", r.ridden(s))
    p = r.places(a)
    d = ((p[0][1] - p[1][1]) ** 2 + (p[0][2] - p[1][2]) ** 2) ** 0.5 if len(p) == 2 else -1
    r.step("the two start side by side", 0 <= d < 2000, f"{d:.0f} units apart")
    for k in range(3):
        time.sleep(1.5)
        for c in (a, b):
            c.shot(f"first{k}")


def skipopening(r):
    """A new career's first ride: each player presses Cross in the helicopter's opening, at another moment (round DS1:
    the game's own skip cut the opening short on that machine alone: a desync at race tick 30, the ride loaded again)."""
    r.begin()
    a, b = r.a1, r.b1
    career_page(r, a)
    a.send("hub focus:together," + CLICK)
    time.sleep(2)
    career_page(r, b)
    b.send("hub focus:together," + CLICK)
    s = r.next_segment(None, 90)
    r.need("the first segment is a co-op world", s and s["kind"] == "world" and s["riders"] == 2, "")
    for c, wait in ((b, 4.0), (a, 1.5)):
        r.need(f"{c.name}'s opening plays", r.until(lambda c=c: c.log.find(r"the pre-race's first tick"), 60), "")
        time.sleep(wait)
        c.shot("opening")
        c.send("press cross")
        time.sleep(1.5)
        c.shot("skipped")
    r.need("both ride it", r.ridden(s))
    for c in (a, b):
        c.shot("start")
    time.sleep(4)
    for c in (a, b):
        c.shot("riding")
    rx = r"countdown: after (\d+) ticks of the pre-race"
    n = [m.group(1) if m else "none" for m in (log.find(rx) for log in (r.server_log(), a.log, b.log))]
    r.step("the opening has as many ticks on every machine", n[0] != "none" and int(n[0]) > 100 and len(set(n)) == 1,
           f"server {n[0]}, {a.name} {n[1]}, {b.name} {n[2]}")
    bad = r.server_log().find(r"DESYNC.*")
    ticks = r.ticks(s)
    r.step("no desync at the start", not bad and all(c.alive() for c in (a, b)) and r.segment()["number"] == s["number"],
           bad.group(0) if bad else f"still in segment {s['number']}, its server's newest line at tick {ticks}")


def locked2(r):
    """A new career: Transports to Peaks 2 and 3 refused, the riders ride on."""
    seg, log = r.segment(), r.server_log()
    for loc, event in ((2, -1), (19, -1), (4, 0), (16, 8)):
        m = log.mark()
        r.a1.send(f"transport {loc} {event}")
        got = r.until(lambda: log.find(r"refused.*", m), 6)
        r.step(f"{PLACES[loc]} is refused while its peak is locked", got and r.running(seg), got.group(0)[:110] if got
               else "")
        time.sleep(1.2)
        r.a1.shot(f"locked_{loc}")
        time.sleep(3)


def peak1race(r):
    """Peak 1's Races, rival race and peak run: the race trophy, which opens Peak 2."""
    peak_events(r, 0, range(0, 4))
    peak_open(r, 1, "race")


def peak1free(r):
    """Peak 1's Freestyle events, rival freestyle and points run."""
    peak_events(r, 0, range(4, 9))


def peak2race(r):
    """Peak 2's Races, rival race and peak run: the race trophy, which opens Peak 3."""
    peak_events(r, 1, range(0, 4))
    peak_open(r, 2, "race")


def peak2free(r):
    """Peak 2's Freestyle events, rival freestyle and points run."""
    peak_events(r, 1, range(4, 9))


def peak3race(r):
    """Peak 3's Race, rival race and the All Peaks run."""
    peak_events(r, 2, range(0, 3))


def peak3free(r):
    """Peak 3's Freestyle events, rival freestyle and the All Peaks points run."""
    peak_events(r, 2, range(3, 8))


def duel(r):
    """The peak's rivals as partners (Mac and Griff: --char-a 5 --char-b 3): each rival event is their duel, the
    winner's gold and the loser's silver."""
    for loc, event in ((14, 4), (14, 5)):
        before = {c.name: r.summary(c.name) for c in (r.a1, r.b1)}
        text = ride_event(r, r.a1, loc, event, limit=2400, shots=f"duel_{event}")
        got = {c.name: medal_change(before[c.name], r.summary(c.name)) for c in (r.a1, r.b1)}
        r.step(f"{EVENTS[event]}: the winner's gold (or platinum), the loser's silver", text and sorted(
            m for v in got.values() for m in v.values()) in (["gold", "silver"], ["platinum", "silver"]), str(got))


def clock(r):
    """A peak run one player never finishes: the clock (Peak 1 Race: 13:20) ends it for both, no medal, no places; then
    as lostrun."""
    lostrun(r, 6, 1)


def lostrun(r, event=9, stand=0):
    """A peak run that misses its goal: no medal, the run again from the top; one player's Quit there goes back to the
    mountain for both."""
    a, b = r.a1, r.b1
    before = {c.name: r.summary(c.name) for c in (a, b)}
    seg = go(r, a, 14, event)                   # (Peak 1 Freestyle: the autopilots score too little)
    if not seg:
        return
    if stand:
        r.until(lambda: r.ticks() > 1200, 60, 0.5)
        b.send("auto 0")                        # (the partner's autopilot lets go: it stands where it stops)
    log = r.server_log()
    over = r.until(lambda: log.find(r"\[ctm\] event over: (.*)") or not r.running(seg), 1300, 0.5)
    text = over.group(1) if hasattr(over, "group") else "no end line"
    r.step("a peak run under its goal: no medal", "missed its goal" in text and "no medal" in text, text[:150])
    for k in range(5):
        time.sleep(1.5)
        for c in (a, b):
            c.shot(f"lostrun_end{k}")
    for c in (a, b):
        c.send("press cross.none.cross.none.cross 40")
    for c in (a, b):
        r.until(lambda c=c: c.log.find(r"back to the menus: the front end is loaded"), 45, 0.1)
        c.shot("lostrun_results")
    rows = r.record_places(seg)
    r.step("the records: no place for either rider", rows and all(x[1] is None for x in rows), str(rows))
    if stand:
        b.send("auto 1")
    nxt = r.next_segment(seg, 90)
    r.step("the run again from the top, for both", nxt and nxt["kind"] == "event" and nxt["riders"] == 2
           and r.ridden(nxt), str(nxt and (nxt["kind"], nxt["location"])))
    if not nxt or nxt["kind"] != "event":
        return
    r.until(lambda: r.ticks() > 1500 or not r.running(nxt), 60, 0.5)
    b.send("press start")
    time.sleep(1.5)
    b.shot("lostrun_pause")
    b.send("press up.none.cross 24")            # (Quit, the menu's last row)
    w = r.next_segment(nxt, 60)
    r.step("one Quit in the run: the mountain again for both", w and w["kind"] == "world" and w["riders"] == 2
           and r.ridden(w), str(w and (w["kind"], w["location"], w["riders"])))
    time.sleep(3)
    for c in (a, b):
        c.shot("lostrun_after_quit")
    now = {c.name: r.summary(c.name) for c in (a, b)}
    r.step("no medal in either career", not any(medal_change(before[k], now[k]) for k in now), "")
    r.store_check("after a lost run")


def conquered(r):
    """The last medal of a career finished but for it (--career-a last --career-b last): Much-2-Much's Big Air (its
    points: a test switch), what the game shows then, and the two careers after it."""
    a, b = r.a1, r.b1
    pts = ",".join(["900000"] * 3)
    r.event_env = {"event__SSX3_CTM_TEST_SCORES": pts, "event__SSX3_CTM_TEST_SCORES1": pts}
    r.server_env(**r.event_env)
    for c in (a, b):
        c.send(f"env SSX3_CTM_TEST_SCORES={pts}", f"env SSX3_CTM_TEST_SCORES1={pts}")
    seg = go(r, a, 10, 3)
    if not seg:
        return
    log = r.server_log()
    over = r.until(lambda: log.find(r"\[ctm\] event over: (.*)") or not r.running(seg), 900, 0.5)
    r.step("the last medal", hasattr(over, "group"), over.group(1)[:150] if hasattr(over, "group") else "")
    for k in range(12):                         # (every overlay to the menus: the finish, the podium, the awards)
        time.sleep(2.0)
        for c in (a, b):
            c.shot(f"conquered{k:02d}")
        if k >= 5:
            for c in (a, b):
                c.send("press cross")
    r.event_env = {}
    r.server_env()
    for c in (a, b):
        c.send("env SSX3_CTM_TEST_SCORES=", "env SSX3_CTM_TEST_SCORES1=")
    nxt = r.next_segment(seg, 60)
    r.step("the mountain again after it", nxt and nxt["kind"] == "world" and nxt["riders"] == 2 and r.ridden(nxt), "")
    for k in range(4):
        time.sleep(4)
        for c in (a, b):
            c.shot(f"conquered_world{k}")
    for c in (a, b):
        s = r.summary(c.name)
        r.step(f"{c.name}'s mountain: 100 %, the cheat characters of its end (29 conquered, 24 completed)",
               s.get("completion") == 100 and {29, 24} <= set(s["cheats"]),
               f"{s.get('completion')} %, cheat characters {s['cheats']}")
    r.store_check("after the last medal")


def third(r):
    """A third player: a party of three on the career page (two ride together), then the third's own way in."""
    r.member_s = 900                            # (RiderC's game is away: it stays in the party)
    r.hub_start()
    r.usage_start()
    a, b = r.a1, r.b1
    c = r.c1 = Client(r, "RiderC", 9, "c")
    # RiderC first: a friend of RiderA's, then away (two games at a time); the party of three with RiderB away
    c.start(f"signin,name:{c.name},signedin,accept:{a.name},friends:1,acceptinvite,party:2")
    r.until(lambda: c.log.find(r"http: signed in to") or not c.alive(), 90)
    a.start(f"signin,name:{a.name},signedin,friend:{c.name},friends:1,invite:{c.name},party:2")
    ok = r.until(lambda: a.log.find(r"SSX3_HUB_TEST: party:2$") and c.log.find(r"SSX3_HUB_TEST: party:2$"), 150)
    r.need("RiderA and RiderC are a party", ok)
    c.kill()
    b.start(f"signin,name:{b.name},signedin,accept:{a.name},friends:1,acceptinvite,party:3")
    r.until(lambda: b.log.find(r"http: signed in to") or not b.alive(), 90)
    time.sleep(2)
    a.send(f"hub friend:{b.name},friends:2,invite:{b.name},party:3")
    ok = r.until(lambda: a.log.find(r"SSX3_HUB_TEST: party:3$") and b.log.find(r"SSX3_HUB_TEST: party:3$"), 150)
    r.need("RiderB too: a party of three", ok)
    career_page(r, a)
    time.sleep(1)
    a.shot("three_career_page")
    a.send("hub focus:together," + CLICK)
    time.sleep(3)
    a.shot("three_ride_together")
    r.step("a party of three starts no co-op session", r.segment() is None and a.alive(), "")
    a.send("hub focus:start," + CLICK)
    s = r.next_segment(None, 90)
    r.step("RiderA rides alone", s and s["riders"] == 1 and r.ridden(s), "")
    career_page(r, b, rider=False)
    time.sleep(1)
    b.shot("three_friend_rides")
    b.send("hub focus:together," + CLICK)
    time.sleep(4)
    b.shot("three_friend_asks")
    r.step("... and nobody of the three drops in", r.segment()["number"] == s["number"] and r.running(s), "")


def lobbycrash(r):
    """An online event (no career: a lobby of the party's two): its race server killed: RECONNECTING, gone as soon as
    the service says that the event is over."""
    r.begin()
    a, b = r.a1, r.b1
    a.send("hub create")
    ok = r.until(lambda: r.hublog.find(r"lobby \S+"), 15)
    time.sleep(5)
    b.send("hub ready")
    a.send("hub start:2")
    m = r.until(lambda: r.hublog.find(r"race (\d+).*server pid (\d+)"), 90)
    r.need("a lobby's event starts", ok and m, m.group(0)[:110] if m else "")
    d = r.until(lambda: sorted((r.out / "hub" / "runs").glob("race*/server.log")), 30)
    log = Log(d[-1]) if d else Log("/nonexistent")
    r.need("both ride it", r.until(lambda: log.find(r"^\[net\] tick [1-9]\d*:"), 120))
    time.sleep(12)
    since = {c.name: c.log.mark() for c in (a, b)}
    os.kill(int(m.group(2)), signal.SIGKILL)
    t0 = time.monotonic()
    r.note(f"  the race server (pid {m.group(2)}) killed")
    time.sleep(1.2)
    a.shot("event_reconnecting")
    ok = r.until(lambda: all(c.log.find(r"the session failed|back from race", since[c.name]) for c in (a, b)), 30, 0.1)
    s = time.monotonic() - t0
    r.step("both leave the dead event at once", ok and s < 6, f"{s:.1f} s after the kill")
    time.sleep(8)
    for c in (a, b):
        c.shot("event_dead_page")
        r.step(f"{c.name} is back on the hub", c.alive() and c.log.find(r"back from race", since[c.name]), "")


def solo23(r):
    """The first player alone on Peaks 2 and 3 (after solo_start): a Race, a rival race, a peak run, a Super Pipe, a Big
    Air and a rival freestyle; then its Quit."""
    peak_events(r, 1, (1, 2, 3, 6))
    peak_events(r, 2, (4, 6))
    solo_quit(r)


def solofree(r):
    """The first player alone (after solo_start) in the events of points (a test switch): Peak 2's Super Pipe, Peak 3's
    Big Air and rival freestyle, Peak 1's run; then its Quit."""
    peak_events(r, 1, (6,))
    peak_events(r, 2, (4, 6))
    peak_events(r, 0, (8,))
    solo_quit(r)


def solo_quit(r):
    """The lone player's Quit: the session is over, the store whole, the hashes agree."""
    r.a1.send("press start.none.none.up.none.cross 24")
    r.step("the Quit: the session is over", r.until(lambda: r.hublog.find(r"ctm \d+: ended"), 40), "")
    time.sleep(6)
    r.a1.shot("solo_over")
    r.store_check("after the session's end")
    r.hashes("the whole session")


def free23(r):
    """The Freestyle events of Peaks 2 and 3, and all three peaks' points events but the longest (the points: a test
    switch)."""
    peak_events(r, 1, range(4, 9))
    peak_events(r, 2, range(3, 7))
    peak_events(r, 0, (7, 8))


def lostfinal(r):
    """A co-op Freestyle final lost, at a course with a long name (Perpendiculous' Super Pipe; the points: a test
    switch): no medal, the duo's place among six, back to the mountain."""
    text = ride_event(r, r.a1, 13, 2, scores=("700000,20000,20000",) * 2, shots="lostfinal")
    r.step("a lost final: no medal, back to the mountain", text and "no medal" in text, str(text)[:150])


def allpeaks(r):
    """The All Peaks points run, 35 minutes on the clock (its points: a test switch)."""
    peak_events(r, 2, (7,))


def duelrace(r):
    """The duel's rival race alone (duel)."""
    ride_event(r, r.a1, 14, 4, limit=2400, shots="duel")


def spend(r):
    """Both players buy attributes with what they earned, in the lodge together (test steps: as far as each one's money
    goes)."""
    seg = door(r, r.a1)
    if not seg:
        return
    before, steps = {}, {}
    for c in r.players():
        s = before[c.name] = r.summary(c.name)
        level, n = s["attributes"]["speed"], 0          # (every attribute alike)
        while level + n < 55 and 7 * sum(PRICES[(level + i) // 5 - 1] for i in range(n + 1)) <= s["money"]:
            n += 1
        steps[c.name] = n
        c.send("env SSX3_CTM_LODGE_TEST=" + ",".join([f"attr:{i}:{n}" for i in range(7)] if n else ["none"]))
    asked(r, r.a1, "cross")
    r.need("both are in the lodge", inside(r), "")
    for c in r.players():
        ok = not steps[c.name] or r.until(lambda c=c: orders(c), 60)
        now, was = r.summary(c.name), before[c.name]
        r.step(f"{c.name} buys attributes", ok, f"${was['money']} -> ${now['money']}, "
               f"{list(was['attributes'].values())} -> {list(now['attributes'].values())}")
        c.send("env SSX3_CTM_LODGE_TEST=")
        riders_page(r, c)
    out(r, seg)


def stations(r):
    """The stations of Peaks 2 and 3 and their lodges: both ride there; each lodge's page and shop opened."""
    for k, loc in enumerate((18, 19, 20, 21)):
        who, other = (r.a1, r.b1) if k % 2 == 0 else (r.b1, r.a1)
        seg = lodge_in(r, who, loc)
        if not seg:
            continue
        who.shot(f"station_{loc}_lodge")
        who.send("press down.none.down.none.none.cross 30")     # (Buy Gear: the store of this lodge's peak)
        time.sleep(7)
        who.shot(f"station_{loc}_store")
        who.send("press triangle.none.none.none.up.none.up.none.none.cross 30")
        r.step(f"{who.name} to the riders' page", r.until(lambda: who.log.find(
            r"ui: lodge: the riders' page opens", who.page), 25), "")
        time.sleep(1.5)
        riders_page(r, other)
        out(r, seg)
    r.store_check("after the stations")


PEAK2_PLACES, PEAK3_PLACES = (2, 3, 6, 9, 12, 15, 19, 20), (4, 7, 10, 13, 16, 21)


def flake_cash(got):
    """What the game pays for collectibles GOT ({(location, bit)}): $500, $1,000 and $2,000 by peak."""
    return sum(2000 if loc in PEAK3_PLACES else 1000 if loc in PEAK2_PLACES else 500 for loc, _ in got)


def flakes(r, name):
    """NAME's collectibles as stored: a set of (location, bit)."""
    rec = r.careers()[name]["records"][:CR.RECORD]
    return {(loc, k) for loc in range(CR.LOCATIONS) for k in range(64)
            if struct.unpack_from("<Q", rec, 0x008 + 12 * loc)[0] >> k & 1}


def collect(r, who, loc):
    """A ride down from LOC by everyone, the career's commit after it. @return ({(location, bit)} stored before and
    after, the money the account earned meanwhile, the tricks' few dollars with it)"""
    was, m0 = flakes(r, who.name), r.summary(who.name)["earned"]
    seg = go(r, who, loc)
    if not seg:
        return was, was, 0
    n = len(r.careers()[who.name]["commits"])
    r.until(lambda: len(r.careers()[who.name]["commits"]) > n, 120, 1.0)
    return was, flakes(r, who.name), r.summary(who.name)["earned"] - m0


def switch_together(r, who, to, steps):
    """switch_rider() in the lodge both share: on the page of both riders."""
    old, names = who.character, CR.CHARACTERS
    who.send(f"env SSX3_CTM_LODGE_TEST=")
    seg = lodge_in(r, who)
    if not seg:
        return
    before = json.loads(r.careers()[who.name]["summary"])
    riders_page(r, who)
    way = "press:right" if (to - old) % 10 <= 5 else "press:left"
    for _ in range(min((to - old) % 10, (old - to) % 10)):
        since = who.log.mark()
        who.send("hub focus:rider," + way)
        if not r.until(lambda: who.log.find(r"lodge: (\w+) rides on \(career", since), 10):
            break
        time.sleep(0.6)
    now = json.loads(r.careers()[who.name]["summary"])
    m = r.hublog.all(rf"{who.name} rides on as (\w+)")
    r.step(f"{who.name} changes from {names[old]} to {names[to]} in the lodge: nothing of the career moves",
           m and m[-1].group(1) == names[to] and now == before, m[-1].group(0) if m else "no change")
    who.character = to
    who.shot("rider_changed")
    who.send("hub focus:shop," + CLICK)
    time.sleep(4)
    buys(r, who)
    after = json.loads(r.careers()[who.name]["summary"])
    a, b = (x["characters"][names[to].lower()] for x in (before, after))
    r.step(f"{names[to]} buys from the one wallet: its own attributes, {names[old]}'s as they were",
           after["account"]["money"] < before["account"]["money"]
           and sum(b["attributes"].values()) > sum(a["attributes"].values())
           and all(after["characters"][n.lower()] == before["characters"][n.lower()] for n in names if n != names[to]),
           f"${before['account']['money']} -> ${after['account']['money']}")
    riders_page(r, who, 3)
    riders_page(r, r.b1 if who is r.a1 else r.a1)
    if out(r, seg):
        m = r.server_log().find(rf"slot {0 if who is r.a1 else 1} rides career .*character (\d+): (.*)")
        r.step(f"the session rides on with {names[to]}", m and int(m.group(1)) == to, m.group(2)[:120] if m else "")


def switch_rider(r, who, to, steps):
    """At the lodge's door WHO's page turned to rider TO (CHARACTERS' number), the lodge entered for it and STEPS bought
    (a test's steps), then Continue: the session rides on with it. The wallet and the progress stay, the attributes and
    the gear are each rider's own."""
    if not r.solo:
        return switch_together(r, who, to, steps)
    old, slot = who.character, 0
    seg = go(r, who, 17)
    r.server_env()
    if not seg:
        return
    who.page = who.log.mark()
    who.send("auto 0", f"env SSX3_CTM_LODGE_TEST={steps}", "pad 22=1")
    ok = r.until(lambda: who.log.find(r"ui: career: parked at a lodge", who.page), 90)
    r.step(f"{who.name} at the lodge's door", ok, "")
    time.sleep(2)
    who.send("pad", "auto 1")
    who.shot("rider_page_before")
    before = json.loads(r.careers()[who.name]["summary"])
    names = CR.CHARACTERS
    way = "press:right" if (to - old) % 10 <= 5 else "press:left"
    for k in range(min((to - old) % 10, (old - to) % 10)):
        since = r.hublog.mark()
        who.send("hub focus:rider," + way)
        if not r.until(lambda: r.hublog.find(rf"{who.name} rides on as (\w+)", since), 10):
            break
        time.sleep(0.6)
    now = json.loads(r.careers()[who.name]["summary"])
    m = r.hublog.all(rf"{who.name} rides on as (\w+)")
    r.step(f"{who.name} changes from {names[old]} to {names[to]} at the lodge: nothing of the career moves",
           m and m[-1].group(1) == names[to] and now == before, m[-1].group(0) if m else "no change")
    who.character = to
    time.sleep(1.0)
    who.shot("rider_page_after")
    who.send("hub focus:lodge," + CLICK)
    time.sleep(1.5)
    who.shot("rider_lodge")
    ok = r.until(lambda: who.log.find(r"order \d+ (done|refused)", who.page), 60)
    time.sleep(1.5)
    after = json.loads(r.careers()[who.name]["summary"])
    a, b, x = (s["characters"][names[to].lower()] for s in (before, after, now))
    r.step(f"{names[to]} buys from the one wallet: its own attributes and gear, {names[old]}'s as they were",
           ok and "done" in ok.group(0) and after["account"]["money"] < before["account"]["money"]
           and sum(b["attributes"].values()) > sum(a["attributes"].values()) and len(b["owned"]) > len(x["owned"])
           and all(after["characters"][n.lower()] == before["characters"][n.lower()] for n in names if n != names[to])
           and {k: v for k, v in after["account"].items() if k != "money"} ==
           {k: v for k, v in before["account"].items() if k != "money"},
           f"${before['account']['money']} -> ${after['account']['money']}, points {sum(a['attributes'].values())} -> "
           f"{sum(b['attributes'].values())}, gear {len(a['owned'])} -> {len(b['owned'])}; {names[old]}'s points "
           f"{sum(after['characters'][names[old].lower()]['attributes'].values())}")
    who.shot("rider_page_bought")
    who.send("env SSX3_CTM_LODGE_TEST=", "hub focus:cont," + CLICK)
    nxt = r.next_segment(seg, 90)
    m = r.server_log().find(rf"slot {slot} rides career .*character (\d+): (.*)")
    r.step(f"the session rides on with {names[to]}", nxt and nxt["riders"] == len(r.players()) and r.ridden(nxt)
           and m and int(m.group(1)) == to, m.group(2)[:120] if m else "")


def onecareer(r):
    """One career per account (round K18; --career-a eve, co-op --career-b eve too): a medal, a peak and collectibles
    won with one rider; at the lodge another takes over (attributes and gear its own, the wallet the same), finds the
    peak open and the collectibles gone, and the same medal pays half. Alone after solo_start, in co-op after start."""
    who, first = r.a1, r.a1.character
    log, m = r.server_log(), r.server_log().mark()
    who.send("transport 6")
    r.step("Style Mile is refused while Peak 2 is locked", r.until(lambda: log.find(r"refused.*", m), 6), "")
    time.sleep(4)
    was, got, cash = collect(r, who, 0)
    r.step(f"{CR.CHARACTERS[first]} takes collectibles on the way down from Snow Jam", got > was and cash >= flake_cash(
        got - was), f"{len(got - was)}, earned ${cash}")
    pts = ",".join(["900000"] * 3)              # (gold for sure, alone and for a duo against the doubled podium)
    text = ride_event(r, who, 5, 1, scores=(pts, pts), want_medal=True)
    paid = re.findall(r"cash \$(\d+)", text or "")
    r.step(f"R&B with {CR.CHARACTERS[first]}: the Freestyle trophy, Peak 2 open",
           all(r.summary(c.name).get("peak2") for c in r.players()), f"cash {paid}")
    to = 5 if first != 5 else 6
    switch_rider(r, who, to, "attr:0:2,first")
    s = r.summary(who.name)
    r.step(f"{CR.CHARACTERS[to]} rides the account's career", s["peak2"] and s["scores"][17]["medal"] == "gold"
           and flakes(r, who.name) >= got, f"${s['money']}, {s['collectibles_total']} collectibles")
    go(r, who, 6)                               # (Peak 2, which the first rider opened)
    was2, got2, cash2 = collect(r, who, 0)
    new = got2 - was2
    r.step(f"{CR.CHARACTERS[to]} down the same mountain: what {CR.CHARACTERS[first]} took is gone, none paid twice",
           was2 >= got and flake_cash(new) <= cash2 < flake_cash(new) + 500,
           f"{len(new)} new ones, earned ${cash2}; {len(got - was)} taken before")
    text = ride_event(r, who, 5, 1, scores=(pts, pts))
    paid2 = re.findall(r"cash \$(\d+)", text or "")
    r.step(f"R&B again with {CR.CHARACTERS[to]}: half the cash (the account has the medal)", paid and paid2
           and [int(x) for x in paid2] == [int(x) // 2 for x in paid], f"{paid} -> {paid2}")
    r.store_check("two riders of one account")
    if r.solo:                                  # (the session's end, and the career page with each rider)
        go(r, who, 14)
        who.page = who.log.mark()
        who.send("press start.none.none.up.none.cross 24")
        r.step("the Quit: the session is over", r.until(lambda: r.hublog.find(r"ctm \d+: ended"), 40), "")
        r.until(lambda: who.log.find(r"ui: career: start", who.page), 40)
        time.sleep(3)
        who.shot("page_last_rider")             # (it opens on the one last ridden)
        who.send("hub focus:rider,press:left")
        time.sleep(1.5)
        who.shot("page_first_rider")
        r.hashes("the whole session")


def won_event(r, loc, event, points, want, label, shots=""):
    """The event with each player's POINTS forced; WANT: per player (the medal, an item won by it, the share of the
    medal's cash: 1 or 2 for half, the medal's full cash or None: not known yet). @return each player's cash"""
    before = {c.name: r.summary(c.name) for c in r.players()}
    pts = ",".join([str(points)] * 3)
    text = ride_event(r, r.a1, loc, event, scores=(pts, pts), limit=1500, shots=shots) or ""
    got = re.findall(r"medal (\w+)[^,;]*, cash \$(\d+)", text)
    paid = []
    for k, c in enumerate(r.players()):
        medal, item, share, full = want[k]
        now, old = r.summary(c.name), before[c.name]
        gear = sorted(set(now["owned"]) - set(old["owned"]))
        fresh = sorted(set(now["items_won"]) - set(old["items_won"]))
        m, cash = (got[k][0], int(got[k][1])) if k < len(got) else ("none", 0)
        ok = m == medal and bool(gear) == bool(fresh) == item and (full is None or cash == full // share)
        r.step(f"{label}: {CR.CHARACTERS[c.character]}'s {medal} {'wins its item' if item else 'gives no item'}"
               f"{', half cash' if share == 2 else ''}", ok, f"{m}, ${cash}, {len(gear)} piece(s) of gear, medals with "
               f"their item {now['items_won']}, medals {[x['medal'] for x in now['scores'] if x['medal']]}")
        paid.append(cash)
    return paid


def wononly(r):
    """Gear only a medal gives is the rider's who wins it (round K18b; --career-a peaks, after solo_start): at Crow's
    Nest the first rider's silver gives none, its gold one, its platinum none more; Griff's gold there his own, at half
    cash, and his next none; a rival event and a peak run with both too."""
    a, r.still = r.a1, True
    one = lambda *w: [w]  # noqa: E731
    won_event(r, 8, 3, 60000, one("silver", False, 1, None), "Crow's Nest")
    air = won_event(r, 8, 3, 150000, one("gold", True, 1, None), "Crow's Nest, better", "won_first")[0]
    won_event(r, 8, 3, 250000, one("platinum", False, 1, None), "Crow's Nest, better still")
    rival = won_event(r, 14, 5, 350000, one("gold", True, 1, None), "Rival Freestyle")[0]
    run = won_event(r, 14, 9, 900000, one("gold", True, 1, None), "Peak 1 Freestyle")[0]
    switch_rider(r, a, 5, "attr:0:1,first")
    won_event(r, 8, 3, 150000, one("gold", True, 2, air), "Crow's Nest, the account's medal already", "won_again")
    won_event(r, 8, 3, 150000, one("gold", False, 2, air), "Crow's Nest once more")
    won_event(r, 14, 5, 350000, one("gold", True, 2, rival), "Rival Freestyle, the account's medal already",
              "won_rival")
    won_event(r, 14, 9, 900000, one("gold", True, 2, run), "Peak 1 Freestyle, the account's medal already", "won_run")
    r.store_check("the items won by two riders")
    go(r, a, 14)
    a.send("press start.none.none.up.none.cross 24")
    r.step("the Quit: the session is over", r.until(lambda: r.hublog.find(r"ctm \d+: ended"), 40), "")
    time.sleep(6)
    r.hashes("the whole session")


def woncoop(r):
    """The same rule for two (--career-a peaks --career-b peaks, after start): both win Crow's Nest and an item each;
    the first player's other rider wins it again with the partner: its own item, none for the partner's rider."""
    r.still = True
    air = won_event(r, 8, 3, 150000, [("gold", True, 1, None)] * 2, "Crow's Nest together", "coop_first")
    switch_rider(r, r.a1, 5, "attr:0:1,first")
    won_event(r, 8, 3, 150000, [("gold", True, 2, air[0]), ("gold", False, 2, air[1])],
              "Crow's Nest again, one player on another rider", "coop_again")
    r.store_check("the items won in co-op")


MEDALS = ("platinum", "gold", "silver", "bronze")


def medals_given(r):
    """What the servers gave, from their own files alone (each event segment's descriptor and "event over" line):
    {(player's name, character): [[platinum, gold, silver, bronze] of Race, Freestyle, rivals, peak runs]}."""
    out = {}
    for d in sorted((r.out / "hub" / "runs").glob("ctm*_event*")):
        desc = (d / "race.txt").read_text()
        loc, event = (int(re.search(rf"^{k} (\d+)$", desc, re.M).group(1)) for k in ("location", "event"))
        kind = 3 if event >= 6 else 2 if event >= 4 else 0 if loc < 5 else 1
        over = re.search(r"\[ctm\] event over: .*?; medal ([\w ]+), cash \$\d+(?:; partner medal ([\w ]+), cash)?",
                         (d / "server.log").read_text(errors="replace"))
        for slot, ch, name in re.findall(r"^slot ([01]) ctrl \d+ char (\d+) .* name (\w+)$", desc, re.M):
            medal = over.group(int(slot) + 1) if over else None
            if medal in MEDALS:
                who = (bytes.fromhex(name).rstrip(b"\0").decode(), int(ch))
                out.setdefault(who, [[0] * 4 for _ in range(4)])[kind][MEDALS.index(medal)] += 1
    return out


def medals_check(r, label):
    """The medals won as each player's game last heard them (its career page's table) against medals_given."""
    given = medals_given(r)
    for c in r.players():
        page = {}
        for m in c.log.all(r"career: medals won by (\w+) \(race, freestyle, rivals, peak runs\): ([\d/, ]+)"):
            page[CR.CHARACTERS.index(m.group(1))] = [[int(x) for x in k.split("/")] for k in m.group(2).split(", ")]
        want = {ch: v for (name, ch), v in given.items() if name == c.name}
        r.step(f"{c.name}'s medals won are what the servers gave: {label}", want and page == want, "; ".join(
            f"{CR.CHARACTERS[ch]} {v}" + ("" if page.get(ch) == v else f", the page {page.get(ch)}")
            for ch, v in sorted(want.items())) or "none given")


def medals(r):
    """The medals each rider has won, repeats included (round K19; --career-a peaks, co-op --career-b peaks too; after
    solo_start or start): Crow's Nest twice, a rival event and a peak run, then another rider from the lodge at Crow's
    Nest; the career page's table after the Quit, for both riders (the points: a test switch)."""
    a, r.still = r.a1, True
    for loc, event, points in ((8, 3, 150000), (8, 3, 150000), (14, 5, 350000), (14, 9, 900000)):
        pts = ",".join([str(points)] * 3)
        ride_event(r, a, loc, event, scores=(pts, pts), limit=1500)
    switch_rider(r, a, 5, "attr:0:1,first")     # (its pictures: the table at the lodge's door, both riders)
    ride_event(r, a, 8, 3, scores=("60000,60000,60000", "60000,60000,60000"), limit=1500)
    go(r, a, 14)
    for c in reversed(r.players()):             # (co-op: the partner first, then the one who rides on alone)
        was = r.segment()
        c.page = c.log.mark()
        c.send("press start.none.none.up.none.cross 24")
        r.until(lambda: c.log.find(r"ui: career: start", c.page), 60)
        if c is not a:
            r.next_segment(was, 40)
            time.sleep(10)
    r.step("the Quit: the session is over", r.until(lambda: r.hublog.find(r"ctm \d+: ended"), 40), "")
    time.sleep(4)
    medals_check(r, "after the session")
    for c in r.players():
        c.shot("medals_page_last_rider")
    a.send("hub focus:rider,press:left")
    time.sleep(1.5)
    a.shot("medals_page_first_rider")
    a.send("hub focus:rider,press:left")
    time.sleep(1.5)
    a.shot("medals_page_no_medals")
    r.store_check("after the session's end")
    r.hashes("the whole session")


def riders(r):
    """Each player in turn goes on with another rider from the lodge, the partner riding on (--career-a eve --career-b
    eve: the money for it)."""
    for c in r.players():
        switch_rider(r, c, (c.character + 1) % 10, "attr:0:1,first")
    r.store_check("after both changed riders")


def offline(r):
    """The player's own save around a short solo session with another rider at the lodge: the same bytes before it,
    after each segment and after its end (the online career never reaches the card)."""
    r.begin()
    a = r.a1
    (r.cdir / "saves").mkdir(exist_ok=True)
    a.send(f"env SSX3_CTM_SAVE_TEST={a.path(r.cdir / 'saves')}", "hub ctm:save")
    career_page(r, a)
    a.shot("offline_page")
    a.send("hub focus:start," + CLICK)
    s = r.next_segment(None, 90)
    r.need("a solo session starts", s and s["riders"] == 1 and r.ridden(s), "")
    r.solo = True
    time.sleep(8)
    switch_rider(r, a, 5 if a.character != 5 else 6, "attr:0:1,first")
    time.sleep(8)
    go(r, a, 14)
    a.send("press start.none.none.up.none.cross 24")
    r.step("the Quit: the session is over", r.until(lambda: r.hublog.find(r"ctm \d+: ended"), 40), "")
    time.sleep(8)
    a.send("hub ctm:save")
    time.sleep(2)
    saves = [m.group(1) for m in a.log.all(r"SSX3_CTM_SAVE_TEST: save \d+ \(.*\): (the profile save \w+, the options "
                                           r"save \w+)")]
    r.step("the player's own save: the same before, between and after", len(saves) >= 4 and len(set(saves)) == 1,
           f"{len(saves)} saves, {len(set(saves))} kind(s)")
    r.store_check("after the session's end")
    r.hashes("the whole session")


def hold(r):
    """Waits for DIR/stop (the session driven by hand: commands into ca/test.ctl and cb/test.ctl)."""
    r.until(lambda: (r.out / "stop").exists(), 7200, 0.5)


SCENARIOS = {f.__name__: f for f in (start, world, vote, apart, grudge, challenges, race, bodies, watch, race2,
                                     slopestyle, loads, partner, both, bigair, superpipe, rival, run, clock, lodge,
                                     session, pause, points, pointsmiss, cruise, usage,
                                     solo_start, dropin, solofree, lostfinal, killed, loadleave, loss7, loss10, loss120,
                                     eventloss, cutworld, cutrace, cuttrick,
                                     cutfinish, cutline, cutload, cutlodge, desync, desync2, desyncrace, killedevent,
                                     cutlong, eventquit, objects, endings, challenge, eventvote, eventaway, manyheats,
                                     heataway, solocut,
                                     quits, crash, hubstop, hubkill, finish, records, release, locked2,
                                     peak1race, peak1free, peak2race, peak2free, peak3race, peak3free, spend, stations,
                                     duel, lostrun, lodgedrop, lodgequit, lodgewait, lodgebusy,
                                     conquered,
                                     third, lobbycrash, firstride, skipopening, solo23,
                                     duelrace, free23, allpeaks, onecareer, riders, offline, wononly, woncoop, medals,
                                     hold)}


# Real time only (--speed). Judged by the clock on the wall: a loss, a timeout, what an evening costs. And the lodge: its
# steps take real seconds while the partner rides on, at N times the distance (at 4 it rode into an event gate).
REAL_TIME = {"usage", "clock", "killed", "loss7", "loss10", "loss120", "eventloss", "crash", "hubstop", "hubkill",
             "lobbycrash", "vote", "lodge", "lodgedrop", "lodgequit", "lodgewait", "lodgebusy", "cutlodge", "spend",
             "stations", "riders", "onecareer", "wononly", "woncoop",
             "offline", "skipopening"}


def iso_path():
    p = os.environ.get("SSX3_ISO")
    if p:
        return p
    for d in (HERE.parent.parent, HERE.parent.parent.parent):
        try:
            return (d / "tools" / ".harness" / "iso_path").read_text().strip()
        except OSError:
            pass
    return ""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--server", help="the race server (host_build.py --target server)")
    ap.add_argument("--exe", help="the clients' game (a development build)")
    ap.add_argument("--out", help="the results' folder (outside the repos)")
    ap.add_argument("--port", type=int, default=38700, help="the hub's port; the next 8 are its servers'")
    ap.add_argument("--scenario", default="start", help="the scenarios to ride, in order (--list)")
    ap.add_argument("--frames", action="store_true", help="pictures at the boundaries (DIR/shots)")
    ap.add_argument("--window", default="1280x720", help="the pictures' size (--windows)")
    ap.add_argument("--windows", action="store_true", help="the clients are a Windows exe (from WSL)")
    ap.add_argument("--win-folder", default="ssx3_ctm_session", help="the folder under %%TEMP%% (--windows)")
    ap.add_argument("--speed", type=int, default=1, choices=range(1, 9), metavar="N",
                    help="the servers' and the clients' game clock, N times real time (SSX3_SPEED; Linux clients), for "
                    "the long rides: 4 stays in sync (2026-12-23); at 8 inputs come late. Not for the scenarios of "
                    "REAL_TIME")
    ap.add_argument("--commit", type=int, default=3600, help="ticks between a world segment's commits")
    ap.add_argument("--sandbox", action="store_true", help="the servers in the box's sandbox (race_sandbox.py)")
    ap.add_argument("--name-a", default="RiderA", help="the first player's name (letters and digits, 12 at most: a "
                    "long one for the pictures; some scenarios look for the default)")
    ap.add_argument("--name-b", default="RiderB", help="the second player's")
    ap.add_argument("--char-a", type=int, default=6, help="the first player's rider (0-9; not 4: the offline table's "
                    "default, which hid the lodge storing points on the offline rider)")
    ap.add_argument("--char-b", type=int, default=3, help="the second player's rider (0-9)")
    ap.add_argument("--career-a", default="", help="the first player's start career: a career file, or a preset of "
                    "craft()'s: peaks (all open), last (all done but one event), eve (Peak 2 a medal away) (a test "
                    "switch)")
    ap.add_argument("--career-b", default="", help="the second player's")
    ap.add_argument("--iso", default=iso_path(), help="the disc (SSX3_ISO)")
    ap.add_argument("--list", action="store_true", help="the scenarios")
    a = ap.parse_args()
    if a.list:
        for k, f in SCENARIOS.items():
            print(f"{k:10} {(f.__doc__ or '').splitlines()[0]}")
        return 0
    if not a.server or not a.exe or not a.out or not os.path.isfile(a.iso):
        ap.error("--server, --exe, --out and a disc (SSX3_ISO) are needed")
    a.server, a.exe = os.path.abspath(a.server), os.path.abspath(a.exe)
    if a.speed > 1:
        if a.windows:
            ap.error("--speed: Linux clients only (a Windows client's sound and pictures keep real time)")
        slow = [n for n in a.scenario.split(",") if n in REAL_TIME]
        if slow:
            ap.error(f"--speed: {', '.join(slow)}: rides at real time only (REAL_TIME)")
        os.environ["SSX3_SPEED"] = os.environ["CTM_ENV_SSX3_SPEED"] = str(a.speed)     # (the hub's servers inherit it)
    r = Run(a)
    code = 2
    try:
        for name in a.scenario.split(","):
            r.note(f"---- {name}: {(SCENARIOS[name].__doc__ or '').splitlines()[0]}")
            SCENARIOS[name](r)
    except Stop as e:
        r.note(f"stopped: {e}")
        r.step("the scenario ran to its end", False, str(e))
    except KeyboardInterrupt:
        r.note("interrupted")
    finally:
        code = r.end()
    return code


if __name__ == "__main__":
    sys.exit(main())
