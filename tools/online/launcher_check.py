#!/usr/bin/env python3
"""launcher_check.py: round AV3's sign-in channel on this PC's Linux loopback (online/HUB.md 16.6; launcher/DESIGN.md
7.3). This script plays the SSX3+ launcher: it signs in with the hub stub's device flow (tools/online/hub_stub.py,
--auto-approve), keeps the refresh token in its memory only, starts the game (a host_build.py Linux ssx3_host, hidden,
the software back end) with the channel's two pipes (SSX3_LAUNCHER_PIPE=READ,WRITE: file descriptors here, handles
on Windows) and answers its lines as the launcher's ChannelProtocol does (hello, renew, renew boot, logout, forget):
each renewal spends the stored token, keeps the rotated one, and hands the game the hub's answer without it.

The game's steps (SSX3_HUB_TEST): signed in through the launcher (the rider name set first), a lobby made, then a call
after the access token expired (the stub's --access-ttl 12: the game's 401 renews through the launcher), Sign out
(through the launcher: the hub's logout), then the game started again with no channel, which must sign in by itself
in a dev build (SSX3_LAUNCHER_PIPE unset: unchanged). Checked: the lines the game sent, a refresh token never in the
game's log or its save folder, the rotations, the logout.

    tools/online/launcher_check.py --exe EXE --out DIR [--port P]

DIR: the results, outside the repos (logs). The disc: SSX3_ISO, else the first line of tools/.harness/iso_path.
Only this script's own processes, stopped by their handles; exit 1 when a check fails. About a minute and a half.
"""
import argparse, http.client, json, os, re, socket, subprocess, sys, threading, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ARGS = None
LOG = []


def say(s):
    line = f"{time.strftime('%H:%M:%S')} {s}"
    LOG.append(line)
    print(line, flush=True)


def call(method, path, body=None):
    """One HTTP call to the stub -> (status, dict)."""
    c = http.client.HTTPConnection("127.0.0.1", ARGS.port, timeout=15)
    data = json.dumps(body).encode() if body is not None else None
    c.request(method, path, data, {"Content-Type": "application/json", "X-SSX3-Build": "0.0.0-launcher-check"})
    r = c.getresponse()
    raw = r.read()
    c.close()
    try:
        return r.status, json.loads(raw or b"{}")
    except ValueError:
        return r.status, {}


class FakeLauncher:
    """The launcher's sign-in (HubSession) and its channel answers (ChannelProtocol), the token in memory only."""

    def __init__(self, service):
        self.service = service
        self.refresh = ""
        self.lines = []
        self.rotations = 0
        self.logouts = 0
        self.lock = threading.Lock()

    def sign_in(self):
        st, d = call("POST", "/v1/auth/device", {"provider": "discord"})
        if st != 200:
            raise SystemExit(f"launcher_check: no code from the stub ({st})")
        for _ in range(60):
            time.sleep(max(1, d.get("interval", 1)))
            st, t = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
            if st == 200:
                self.refresh = t["refresh"]
                say("launcher: signed in (device flow)")
                return
            if st != 428:
                raise SystemExit(f"launcher_check: the code ended ({st})")
        raise SystemExit("launcher_check: the stub never approved the code")

    def answer(self, line):
        with self.lock:
            self.lines.append(line)
            if line == "hello 1":
                return f"hello 1 {'signed-in' if self.refresh else 'signed-out'} {self.service}"
            if line in ("renew", "renew boot"):
                if not self.refresh:
                    return 'reply 401 {"error":"signed_out","message":"Sign in on the SSX3+ launcher to play online."}'
                body = {"refresh": self.refresh}
                if line == "renew boot":
                    body["boot"] = True
                st, d = call("POST", "/v1/auth/refresh", body)
                if st == 200:
                    self.refresh = d.pop("refresh")
                    self.rotations += 1
                elif st in (400, 401, 403):
                    self.refresh = ""
                return f"reply {st} {json.dumps(d, separators=(',', ':'))}"
            if line == "logout":
                st, _ = call("POST", "/v1/auth/logout", {"refresh": self.refresh}) if self.refresh else (200, {})
                self.refresh = ""
                self.logouts += 1
                return f"reply {st} {{}}"
            if line == "forget":
                self.refresh = ""
                return "reply 200 {}"
            return None

    def serve(self, rfd, wfd):
        with os.fdopen(rfd, "rb", buffering=0) as rf, os.fdopen(wfd, "wb", buffering=0) as wf:
            buf = b""
            while True:
                b = rf.read(1)
                if not b:
                    break
                if b != b"\n":
                    buf += b
                    continue
                reply = self.answer(buf.decode())
                buf = b""
                if reply is None:
                    break
                wf.write(reply.encode() + b"\n")
        say(f"launcher: the channel ended after {len(self.lines)} lines")


def run_game(name, steps, launcher, env_extra, seconds, done):
    """Starts the game (with the channel when @p launcher), waits for a line matching @p done (bytes), stops it
    -> its log text."""
    out = Path(ARGS.out) / name
    out.mkdir(parents=True, exist_ok=True)
    (out / "settings.ini").write_text("")
    env = dict(os.environ, SSX3_ISO=ARGS.iso, SSX3_SAVE_DIR=str(out), SSX3_SETTINGS=str(out / "settings.ini"),
               SSX3_HIDDEN="1", SSX3_AUDIO="null", SSX3_GFX="software", SSX3_MOVIES="0", SSX3_INTRO_MOVIES="0",
               SSX3_CTL=str(out / "ctl"), SSX3_ONLINE="1", SSX3_ONLINE_HUB="http",
               SSX3_ONLINE_SERVICE=f"127.0.0.1:{ARGS.port}", SSX3_HUB_TEST=steps,
               SSX3_PAD_SCRIPT="900-+6:start,+300-+6:up,+60-+6:cross", **env_extra)
    env.pop("SSX3_LAUNCHER_PIPE", None)
    fds = ()
    if launcher:
        to_game_r, to_game_w = os.pipe()
        from_game_r, from_game_w = os.pipe()
        env["SSX3_LAUNCHER_PIPE"] = f"{to_game_r},{from_game_w}"
        fds = (to_game_r, from_game_w)
    log = open(out / "client.log", "wb")
    p = subprocess.Popen([ARGS.exe], cwd=out, env=env, stdout=subprocess.DEVNULL, stderr=log, pass_fds=fds)
    serve = None
    if launcher:
        os.close(to_game_r)
        os.close(from_game_w)
        serve = threading.Thread(target=launcher.serve, args=(from_game_r, to_game_w), daemon=True)
        serve.start()
    t0 = time.time()
    while time.time() - t0 < seconds and p.poll() is None:
        if re.search(done, (out / "client.log").read_bytes(), re.M):
            time.sleep(2)
            break
        time.sleep(1)
    (out / "ctl").write_text("exit\n")
    try:
        p.wait(30)
    except subprocess.TimeoutExpired:
        p.kill()
        p.wait()
    log.close()
    if serve:
        serve.join(10)
    say(f"{name}: the game ran {time.time() - t0:.0f} s (exit {p.returncode})")
    return (out / "client.log").read_text(errors="replace")


def main():
    global ARGS
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--exe", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--port", type=int, default=0)
    ARGS = ap.parse_args()
    ARGS.exe = os.path.abspath(ARGS.exe)
    ARGS.out = os.path.abspath(ARGS.out)
    iso = os.environ.get("SSX3_ISO", "")
    if not iso:
        f = HERE.parent.parent.parent / "tools" / ".harness" / "iso_path"
        iso = f.read_text().splitlines()[0].strip() if f.exists() else ""
    if not os.path.isfile(iso):
        raise SystemExit("launcher_check: no disc (SSX3_ISO or tools/.harness/iso_path)")
    ARGS.iso = iso
    if not ARGS.port:
        s = socket.socket()
        s.bind(("127.0.0.1", 0))
        ARGS.port = s.getsockname()[1]
        s.close()
    out = Path(ARGS.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / "stub.ctl").write_text("")
    stub_log = open(out / "stub.log", "wb")
    stub = subprocess.Popen([sys.executable, str(HERE / "hub_stub.py"), "--port", str(ARGS.port), "--exe", ARGS.exe,
                             "--runs", str(out / "runs"), "--ctl",
                             str(out / "stub.ctl"), "--auto-approve", "1", "--device-interval", "1",
                             "--access-ttl", "12"], stdout=stub_log, stderr=subprocess.STDOUT)
    fails = 0
    try:
        for _ in range(50):
            if stub.poll() is not None:
                raise SystemExit("launcher_check: the stub did not start (stub.log)")
            try:
                if call("GET", "/v1/status")[0] == 200:
                    break
            except OSError:
                time.sleep(0.2)
        launcher = FakeLauncher(f"127.0.0.1:{ARGS.port}")
        launcher.sign_in()
        first = launcher.refresh
        steps = "name:lcyou,signedin,create,sleep:16,rules:ai=0,signout"
        game = run_game("you", steps, launcher, {}, 150, rb"http: signed out through the launcher")
        alone = run_game("alone", "signin,name:lcalone,sleep:2,mark", None, {}, 120, rb"SSX3_HUB_TEST: mark$")

        def check(what, ok):
            nonlocal fails
            fails += 0 if ok else 1
            say(f"{'ok  ' if ok else 'FAIL'} {what}")

        lines = launcher.lines
        check("the game said hello first", lines[:1] == ["hello 1"])
        check("its first renewal was its sign-in (renew boot)", lines[1:2] == ["renew boot"])
        check("the expired access token renewed through the launcher", lines.count("renew") >= 1)
        check("Sign out went through the launcher (the hub's logout)", launcher.logouts == 1 and not launcher.refresh)
        check("each renewal rotated the launcher's token", launcher.rotations == lines.count("renew boot")
              + lines.count("renew") and launcher.rotations >= 2)
        def step(log, s):   # a step's own line (the first line names every step)
            return re.search(r"SSX3_HUB_TEST: " + re.escape(s) + "$", log, re.M) is not None

        check("the game signed in through the launcher", step(game, "signedin"))
        check("the rider name was set", step(game, "name:lcyou: set"))
        check("the lobby's call after the expiry succeeded", step(game, "rules:ai=0: set"))
        check("the game's Sign out went through the launcher",
              "http: signed out through the launcher (the service said 200)" in game)
        check("no refresh token in the game's log", first not in game and "\"refresh\"" not in game)
        saved = [p for p in (out / "you").rglob("*") if p.is_file() and p.name.startswith("online_session")]
        check("the game stored no sign-in (the launcher holds it)", not saved)
        check("a dev game without the channel signs in by itself", step(alone, "name:lcalone: set"))
    finally:
        (out / "stub.ctl").write_text("exit\n")
        try:
            stub.wait(10)
        except subprocess.TimeoutExpired:
            stub.kill()
            stub.wait()
        stub_log.close()
        (out / "check.log").write_text("\n".join(LOG) + "\n")
    say("launcher_check: " + ("passed" if fails == 0 else f"{fails} checks failed"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
