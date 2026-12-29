#!/usr/bin/env python3
"""release_ctm.py (round K17): a co-op Conquer the Mountain session through a release, in the alpha VPS's runtime image
(notes/online/OPS.md 20). release_race.sh SECONDS 2 ctm=1 runs it, with release_race.sh's mounts: /opt/ssx3 the release
(ro), /opt/test this file, ssx3_host (the release's Linux client) and fake_discord.py (ro), /out the results.

A second hub of the release beside the deployed one, on loopback (HTTP 127.0.0.1:47811, the career servers on
37620-37621, Discord's stand-in on 47815), its servers in the release's sandbox, and two headless clients of the same
build. A release's client takes no live control, so each part is given to its start: the menus' steps (SSX3_HUB_TEST),
a scripted ride (SSX3_NET_PAD) and the development switches named below, the servers' to the hub's. Three parts, the
games and the hub closed and started again between them (the session waits, paused):
  1. sign in, become friends, a party of two, ride together (Happiness), a commit after a minute
  2. Continue at Crow's Nest; one at its Big Air's gate, the other joins (Cross); the event to its end; the mountain
  3. Continue at the Green Base Station; one rides into the lodge, buys and wears, and rides again in the same segment
     (a new one is a regroup: a FAIL); it quits, the other rides on alone and quits
Then both careers against every server's commit files, and the event on its board.
Switches: at the gate (SSX3_CTM_GATE_ASK_TEST), the event's points (SSX3_CTM_TEST_SCORES, SCORES1), what is bought
in the lodge (SSX3_CTM_LODGE_TEST), the pause menu's keys (SSX3_CTM_MENU_TEST).
A PASS or FAIL line a step; the last line "release_ctm: OK" (exit 0) or "release_ctm: FAIL" (1). About 8 minutes.
"""
import json
import os
import re
import signal
import sqlite3
import subprocess
import sys
import time

R, T, O = (os.environ.get("CTM_" + k, d) for k, d in (("RELEASE", "/opt/ssx3"), ("TEST", "/opt/test"), ("OUT", "/out")))
H, F, PORTS = 47811, 47815, "37620-37621"
LIMIT = float(sys.argv[1]) if len(sys.argv) > 1 else 1200
SCORES = "250000,300000,400000"
NAMES = {"a": "careerone", "b": "careertwo"}
T0, FAILS = time.monotonic(), []
RED = f"http://127.0.0.1:{H}/auth/discord/callback"
sys.path.insert(0, R + "/hub")
import career_rec as CR  # noqa: E402


class Stop(Exception):
    pass


def step(name, ok, detail="", need=False):
    print(f"{time.monotonic() - T0:6.0f} {'PASS' if ok else 'FAIL'}  {name}" + (f": {detail}" if detail else ""),
          flush=True)
    if not ok:
        FAILS.append(name)
        if need:
            raise Stop(name)
    return ok


def text(path):
    try:
        with open(path, "rb") as f:
            return f.read().decode("utf-8", "replace")
    except OSError:
        return ""


def until(f, secs):
    """F's first true value within SECS (and the whole run's limit), else its last."""
    end = min(time.monotonic() + secs, T0 + LIMIT)
    while True:
        v = f()
        if v or time.monotonic() > end:
            return v
        time.sleep(0.5)


class Hub:
    """The release's hub, as start-hub starts it (its own ports and folders); LOG: this start's."""
    proc, n, log, stops = None, 0, "", []

    def start(self, *server_env):
        """Started with SERVER_ENV (KIND:NAME=value) for its career servers. @return it answers its admin socket"""
        self.n += 1
        self.log = f"{O}/hub{self.n}.log"
        open(O + "/state/hub.ctl", "w").close()
        rel = dict(ln.split("=", 1) for ln in text(R + "/release.env").splitlines() if "=" in ln and ln[0] != "#")
        self.build, data = (rel[k].strip('"') for k in ("SSX3_BUILDS", "SSX3_DATA"))
        self.proc = subprocess.Popen(
            [sys.executable, R + "/hub/hub_stub.py", "--alpha", "--http", f"127.0.0.1:{H}", "--discord-env", "-",
             "--race-addr", "127.0.0.1", "--race-bind", "0.0.0.0", "--race-ports", "37410-37410", "--max-races", "1",
             "--exe", R + "/ssx3_server", "--runs", O + "/runs", "--state", O + "/state/hub_state.json",
             "--ctl", O + "/state/hub.ctl", "--admin-sock", O + "/state/admin.sock", "--crash-dir", O + "/crash",
             "--builds", self.build, "--data", data, "--discord-base", f"http://127.0.0.1:{F}",
             "--sandbox", R + "/race_sandbox.py", "--device-rate", "60", "--rate", "50/100", "--device-interval", "1",
             "--ctm", "--ctm-ports", PORTS, "--max-ctm", "2", "--ctm-commit", "3600"]
            + [x for kv in server_env for x in ("--ctm-server-env", kv)],
            stdin=subprocess.PIPE, stdout=open(self.log, "wb"), stderr=subprocess.STDOUT)
        self.proc.stdin.write(f"DISCORD_CLIENT_ID=100000000000000001\nDISCORD_CLIENT_SECRET=fake-test-secret\n"
                              f"DISCORD_REDIRECT_URI={RED}\n".encode())
        self.proc.stdin.close()
        until(lambda: "hub_stub: http" in text(self.log) and "commands:" in self.admin("help")
              or self.proc.poll() is not None, 20)
        return self.proc.poll() is None

    def stop(self):
        t0 = time.monotonic()
        if self.proc is None or self.proc.poll() is not None:
            return
        self.proc.send_signal(signal.SIGTERM)
        try:
            code = self.proc.wait(60)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            code = f"killed, {self.proc.wait()}"
        self.stops.append((code, time.monotonic() - t0))

    def admin(self, *w):
        return subprocess.run([sys.executable, R + "/hub/hub_admin.py", "--sock", O + "/state/admin.sock", *w],
                              capture_output=True, text=True).stdout


HUB = Hub()


def hub_log():
    return text(HUB.log)


def segments():
    """The hub's career segments so far: (session, number, kind, location, start, riders, server pid, its log)."""
    return [(int(a), int(b), c, int(d), int(e), int(f), int(g), h) for a, b, c, d, e, f, g, h in re.findall(
        r"ctm (\d+): segment (\d+) \((\w+) at location (\d+), start (-?\d+), (\d) rider\(s\)\) server pid (\d+) on .*; "
        r"log (\S+)", hub_log())]


def ridden(seg, riders):
    """Segment SEG's race started, every rider's own game in it."""
    m = re.search(r"^\[net\] tick 0:.*", text(seg[7]), re.M)
    return bool(m) and seg[5] == riders and not re.search(r"bot [1-9]", m.group(0))


def next_segment(n, kind, loc, riders, secs, name):
    """The hub's segment number N (from 1), ridden: a KIND at LOC (None: any) with RIDERS."""
    until(lambda: len(segments()) >= n and ridden(segments()[n - 1], segments()[n - 1][5]), secs)
    s = segments()
    seg = s[n - 1] if len(s) >= n else None
    ok = seg and seg[2] == kind and loc in (None, seg[3]) and ridden(seg, riders)
    step(name, ok, f"{seg[2]} at location {seg[3]}, {seg[5]} rider(s)" if seg else "no segment", need=True)
    return seg


class Client:
    def __init__(self, key):
        self.key, self.name, self.dir, self.n, self.proc = key, NAMES[key], f"{O}/c{key}", 0, None
        os.makedirs(self.dir, exist_ok=True)

    def start(self, steps, **extra):
        self.n += 1
        self.log, self.ctl = f"{self.dir}/client{self.n}.log", f"{self.dir}/ctl"
        open(self.ctl, "w").close()
        env = {k: v for k, v in os.environ.items() if not k.startswith(("SSX3_", "DISCORD_"))}
        env.update({"SSX3_ISO": os.environ.get("SSX3_ISO", "/discs/ssx3_usa.iso"), "SSX3_HIDDEN": "1",
                    "SSX3_GFX": "null", "SSX3_AUDIO": "null", "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0",
                    "SSX3_RACE_RESULTS": "10", "SSX3_NET_PAD": O + "/ride.txt", "SSX3_CTL": self.ctl, "SSX3_SAVE_DIR": self.dir,
                    "SSX3_SETTINGS": self.dir + "/settings.ini", "SSX3_CRASH_DIR": self.dir, "SSX3_NET_LOG": "3600",
                    "SSX3_ONLINE_SERVICE": f"127.0.0.1:{H}", "SSX3_PAD_SCRIPT": "900-+6:start,+300-+6:up,+60-+6:cross",
                    "SSX3_HUB_TEST": f"signin,name:{self.name},signedin,{steps}"})
        env.update(extra)
        # fake_discord.py --watch reads DIR/*/client.log
        link = self.dir + "/client.log"
        if os.path.lexists(link):
            os.remove(link)
        os.symlink(self.log, link)
        with open(self.log, "wb") as f:
            self.proc = subprocess.Popen([T + "/ssx3_host"], env=env, cwd=self.dir, stdin=subprocess.DEVNULL,
                                         stdout=subprocess.DEVNULL, stderr=f)

    def alive(self):
        return self.proc is not None and self.proc.poll() is None

    def close(self):
        """The game closed (its control file's exit), killed when it does not go."""
        if not self.alive():
            return
        with open(self.ctl, "w") as f:
            f.write("exit\n")
        try:
            self.proc.wait(15)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.wait()


def store():
    """{rider name: (its career row, its commits)} from the hub's own files."""
    with open(O + "/state/hub_state.json") as f:
        names = {a["id"]: a["name"] for a in json.load(f)["accounts"]}
    db = sqlite3.connect(f"file:{O}/state/results.db?mode=ro", uri=True)
    db.row_factory = sqlite3.Row
    try:
        return {names.get(r["account_id"]): (dict(r), [dict(c) for c in db.execute(
            "SELECT * FROM career_commits WHERE account_id = ? ORDER BY seq", (r["account_id"],))])
            for r in db.execute("SELECT * FROM careers")}
    finally:
        db.close()


def store_check(label):
    """Every career's chain whole, each commit its server's own file, no server's file missing."""
    rows, bad, files = store(), [], {}
    for d in sorted(os.listdir(O + "/runs")):
        out = f"{O}/runs/{d}/out"
        for n in sorted(os.listdir(out)) if d.startswith("ctm") and os.path.isdir(out) else []:
            if re.fullmatch(r"career-\d+-s[01]\.ssx3car", n):
                with open(f"{out}/{n}", "rb") as f:
                    c = CR.parse(f.read())
                files[(d, c["seq"], c["slot"])] = c["hash"].hex()
    have = set()
    for name, (row, commits) in rows.items():
        prev = None
        for k, c in enumerate(commits):
            if c["seq"] != k or (k and c["hash_before"] != prev):
                bad.append(f"{name}: commit {k} is not on the one before")
            prev = c["hash_after"]
            if c["kind"] in ("interim", "segment"):
                have.add((c["run_key"], json.loads(c["delta"] or "{}").get("commit"), prev))
        if prev != row["hash"]:
            bad.append(f"{name}: not at its last commit")
    bad += [f"{d} commit {n} slot {s} is not stored" for (d, n, s), h in files.items() if (d, n, h) not in have]
    step(f"careers: {label}", len(rows) == 2 and len(files) > 0 and not bad, "; ".join(bad[:4]) or
         f"{len(rows)} careers, {len(files)} server files, {sum(len(c) for _, c in rows.values())} commits, whole")
    return rows


def character(rows, name, ch):
    s = json.loads(rows[name][0]["summary"]) if name in rows else None      # (round K18: the account's part, then the
    return {**s["account"], **s["characters"][CR.CHARACTERS[ch].lower()]} if s else {}      # rider's own)


def paused(a, b, name):
    """Both games closed: the session parks, everything stored; then the hub stopped."""
    for c in (a, b):
        c.close()
    ok = until(lambda: re.search(r"ctm \d+: parked \((.*?)\)", hub_log()), 60)
    step(name, ok, ok.group(1) if ok else "", need=True)
    HUB.stop()


def play(a, b):
    b.start(f"accept:{a.name},friends:1,acceptinvite,party:2,sleep:10,ctm:open,sleep:3,focus:together,press:confirm")
    until(lambda: f"named {b.name}" in hub_log(), 90)       # (known to the service before the other asks for it)
    a.start(f"friend:{b.name},friends:1,invite:{b.name},party:2,sleep:2,ctm:open,sleep:3,focus:together,press:confirm")
    ok = until(lambda: all("SSX3_HUB_TEST: party:2" in text(c.log) for c in (a, b)), 180)
    step("sign in, friends, a party of two", ok and a.alive() and b.alive(), need=True)
    w = next_segment(1, "world", 14, 2, 180, "ride together: both on Happiness")
    adm = HUB.admin("ctm")
    step("the operator sees the session (`ctm`)", "riding" in adm and a.name in adm and b.name in adm,
         " / ".join(ln.strip() for ln in adm.splitlines()[:2]))
    ok = until(lambda: re.search(r"co-op commit 1 \(interim\) stored for both careers", hub_log()), 90)
    step("a commit after a minute, in both careers", ok and ridden(w, 2))
    paused(a, b, "both games closed: the session waits, paused")

    gate, points = "900:0", {"SSX3_CTM_TEST_SCORES": SCORES, "SSX3_CTM_TEST_SCORES1": SCORES}
    ok = HUB.start(f"world:SSX3_CTM_GATE_ASK_TEST={gate}", *(f"event:{k}={v}" for k, v in points.items()))
    step("the hub started again: the session is back, paused", ok and "session from before the restart" in hub_log())
    b.start("ctm:open", SSX3_CTM_GATE_ASK_TEST=gate, **points)
    a.start("ctm:open,ctm:wait:parked,sleep:14,ctm:continue:8", SSX3_CTM_GATE_ASK_TEST=gate, **points)
    next_segment(1, "world", 8, 2, 180, "Continue: both at Crow's Nest")
    ev = next_segment(2, "event", 8, 2, 90, "one at the gate (a switch), the other joins: the Big Air")
    over = until(lambda: re.search(r"\[ctm\] event over: (.*)", text(ev[7])), 420)
    step("the event to its end (its points: a switch)", over and "medal" in over.group(1),
         over.group(1)[:170] if over else "no end")
    next_segment(3, "world", 8, 2, 90, "the mountain again after it")
    rows = store_check("after the event")
    won = {n: sum(sum(p) for p in character(rows, n, 4).get("medals", [])) for n in (a.name, b.name)}
    step("a medal in both careers", all(won.values()), str(won))
    paused(a, b, "both games closed again")

    HUB.start()                                 # (straight ahead from the station's start is the lodge's door)
    a.start("ctm:open,ctm:wait:parked,sleep:14,ctm:continue:17,ctm:segments:1,ctm:wait:parked,sleep:1,ctm:lodge,"
            "ctm:order:done,sleep:1,ctm:continue", SSX3_CTM_LODGE_TEST="attr:0:1,first",
            SSX3_CTM_MENU_TEST=";60:72:start.up.cross")
    b.start("ctm:open", SSX3_CTM_MENU_TEST=";60:72:start.up.cross")
    w = next_segment(1, "world", 17, 2, 180, "Continue: both at the Green Base Station")
    before = character(store(), a.name, 4).get("money", 0)
    ok = until(lambda: re.search(r"park slot 0 kind lodge", text(w[7])), 60)
    step("one rides into the lodge's door, the other rides on", ok)
    ok = until(lambda: re.search(r"ctm \d+: order \d+ (done|refused)[^\n]*", hub_log()), 120)
    after = character(store(), a.name, 4).get("money", 0)
    step("the lodge: an attribute and an item bought, the item worn", ok and ok.group(1) == "done" and after < before,
         f"${before} -> ${after}" + ("" if ok else "; no order"))
    # (round LODGE2: it joins the segment it left; a second one here is the regroup, its fallback)
    ok = until(lambda: re.search(r"unpark slot 0 race_tick (\d+)", text(w[7])) or len(segments()) > 1, 120)
    end = re.search(r"\[ctm\] boundary (\w+)", text(w[7]))
    same = ok and ok is not True and len(segments()) == 1 and ridden(w, 2)
    step("back from the lodge: both ride again, in the same segment", same, f"race tick {ok.group(1)}" if same else
         f"segment 1 ended: {end.group(1)}" if end else "no return", need=True)
    next_segment(2, "world", None, 1, 90, "one quits (the pause menu): the other rides on alone")
    end = re.search(r"\[ctm\] boundary (\w+) arg (\d)", text(w[7]))
    step("the segment both rode ended by that Quit", end and end.groups() == ("quit", "0"),
         f"{end.group(1)}, slot {end.group(2)}" if end else "no boundary")
    ok = until(lambda: re.search(r"ctm \d+: ended \((.*?)\)", hub_log()), 60)
    step("the other quits: the session is over", ok, ok.group(1) if ok else "")


def finish(a, b):
    for c in (a, b):
        c.close()
    HUB.stop()
    step("the hub stops cleanly each time", HUB.stops and all(c == 0 for c, _ in HUB.stops),
         ", ".join(f"exit {c} in {t:.1f} s" for c, t in HUB.stops))
    rows = store_check("after the session's end")
    for name, (row, commits) in sorted(rows.items()):
        kinds = {}
        for c in commits:
            kinds[c["kind"]] = kinds.get(c["kind"], 0) + 1
        s = character(rows, name, 4)
        print(f"         {name}: {', '.join(f'{v} {k}' for k, v in sorted(kinds.items()))}; ${s.get('money')}, "
              f"completion {s.get('completion')} %")
    db = sqlite3.connect(f"file:{O}/state/results.db?mode=ro", uri=True)
    ev = db.execute("SELECT COUNT(*) FROM races WHERE kind = 'ctm'").fetchone()[0]
    left = db.execute("SELECT COUNT(*) FROM meta WHERE key LIKE 'career_open:%'").fetchone()[0]
    runs = db.execute("SELECT board, COUNT(*) FROM runs GROUP BY board").fetchall()
    blobs = db.execute("SELECT COUNT(*), SUM(LENGTH(bytes)) FROM career_blobs").fetchone()
    db.close()
    step("the event is in the records, both riders' heats on its board", ev == 1 and runs and runs[0][1] >= 2,
         f"{ev} event(s), {runs}")
    step("no segment left behind", not left, f"{blobs[0]} career versions stored, {(blobs[1] or 0) / 1024:.0f} KB")
    des = bad = n = 0
    for c in (a, b):
        for k in range(1, c.n + 1):
            t = text(f"{c.dir}/client{k}.log")
            des += len(re.findall(r"DESYNC|desync at tick", t))
            for m in re.finditer(r"client at tick .*hashes (\d+) checked, (\d+) bad", t):
                n, bad = n + int(m.group(1)), bad + int(m.group(2))
    logs = [f"{O}/runs/{d}/server.log" for d in sorted(os.listdir(O + "/runs")) if d.startswith("ctm")]
    des += sum(len(re.findall(r"DESYNC \d+", text(p))) for p in logs)
    step("both games and every server agree", n > 0 and not bad and not des,
         f"{n} state hashes, {bad} bad, {des} desyncs")
    step("every career server in the sandbox", logs and all(text(p).startswith("[sandbox] Landlock ABI") for p in logs
                                                           if text(p)), f"{len(logs)} servers and jobs")
    peak = [float(x) for p in logs for x in re.findall(r"peak working set ([0-9.]+) MB", text(p))]
    cost = [m for p in logs for m in re.findall(r"cost: .*?ms mean, p50 [0-9.]+, p99 [0-9.]+, max [0-9.]+", text(p))]
    print(f"         the servers' memory: {max(peak):.0f} MB at most" if peak else "         no memory line")
    for c in cost[:6]:
        print("         " + c)


def main():
    for d in ("state", "runs", "crash"):
        os.makedirs(f"{O}/{d}", exist_ok=True)
    with open(O + "/ride.txt", "w") as f:       # forward, and Cross (a jump; a card's yes) every 5 s
        f.write("0 0 22=1\n0 1 22=1\n")
        for t in range(270, 60000, 300):
            f.write("".join(f"{t} {s} 10=1\n" for s in (0, 1)) + "".join(f"{t + 30} {s} 10=0\n" for s in (0, 1)))
    fake = subprocess.Popen([sys.executable, T + "/fake_discord.py", "--port", str(F), "--client-id",
                             "100000000000000001", "--secret", "fake-test-secret", "--redirect", RED, "--hub",
                             f"http://127.0.0.1:{H}", "--watch", O, "--invites", O + "/invites.txt"],
                            stdout=open(O + "/fake.log", "wb"), stderr=subprocess.STDOUT)
    a, b = Client("a"), Client("b")
    try:
        ok = HUB.start()
        if not step("the release's hub starts with Conquer the Mountain on",
                    ok and "Conquer the Mountain: 0 of 2 riding" in HUB.admin("status"), HUB.build):
            print(hub_log()[-600:])
            raise Stop("the hub")
        with open(O + "/invites.txt", "w") as f:
            for c in (a, b):
                code = re.search(r"[A-Z0-9]{5}-[A-Z0-9]{5}", HUB.admin("invite", "career test")).group(0)
                f.write(f"c{c.key} {code}\n")
        play(a, b)
    except Stop as e:
        print(f"         stopped at: {e}")
    finally:
        try:
            finish(a, b)
        except (OSError, ValueError, KeyError, sqlite3.Error) as e:
            step("the end's checks", False, f"{type(e).__name__}: {e}")
        for p in (a.proc, b.proc, fake, HUB.proc):
            if p is not None and p.poll() is None:
                p.kill()
    print(f"release_ctm: {'FAIL: ' + '; '.join(FAILS) if FAILS else 'OK'}")
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
