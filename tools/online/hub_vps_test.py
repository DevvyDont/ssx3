#!/usr/bin/env python3
"""hub_vps_test.py: the alpha VPS's start-hub flags on loopback (round AH; docs/online/HUB.md 34.6; Linux).

Runs hub_stub.py --alpha as tools/online/vps/start-hub does (loopback HTTP, race servers bound to 0.0.0.0 with the
public address in SSX3_NET_PUBLIC, --ctl, --admin-sock, --crash-dir), with tools/online/fake_discord.py as Discord and
a dummy race server that records its environment. Checks: Discord's values with the quotes a systemd or Docker
env file keeps, on the standard input (round DP2: start-hub's --discord-env -, the alpha VPS's unit; with --env, from
the environment as DP's first unit gave them); the hub's process not dumpable (its /proc/PID/environ closed to its own
uid);
an invite through the admin socket (hub_admin.py), a sign-in with it; `ssx3-ops ctl`'s atomic writes: an invite
refused there, "maintenance MSG" in /v1/status and refusing the queue, "maintenance off"; a lobby's race: its folder
raceN_PORT_TIME, no DISCORD_* in its environment, SSX3_SERVER / SSX3_NET_PUBLIC / SSX3_ISO (round L4: the input
log's SSX3_NET_INPUT_LOG in its folder, SSX3_NET_EPOCH); no secret or invite in
the log; no reply file; SIGTERM stops the hub.
Round LB2 (fork issue #20): the website's internal API as start-hub turns it on (SSX3_INTERNAL_SOCK: --internal-sock
in a setgid folder, --internal-secret -): its secret a line beside Discord's on the standard input (one read for
both); the socket 0660 with the folder's group; status with the bearer, 401 without; writes off (403 writes_off);
the secret in no log and no race server's environment. With --env (no standard input) the socket stays off, logged.
Round P12 (ALPHA.md P12): the race server starts through race_sandbox.py (--sandbox) as start-hub's; the dummy server
probes from inside it: state/ and crash/ closed, no file made or removed in web/sock/ (its socket stays), the disc's
folder readable; its log's first line is the launcher's ruleset (the Landlock ABI); the hub's log names the sandbox.
The admin socket's --admin-uid is this test's uid (the box's start-hub: 0). Without Landlock here: --sandbox-optional,
the probes reported, not failed.
Round K17 (OPS.md 20): Conquer the Mountain on as start-hub turns it on (hub.env SSX3_CTM=1: --ctm and its ports, cap and
commit interval): /v1/status names it, the admin's `status` and `ctm` count its sessions.

    python3 tools/online/hub_vps_test.py [--env] [SCRATCH_DIR]
"""
import json, os, signal, subprocess, sys, time, urllib.request, urllib.error
import tempfile, secrets, socket, stat
O = os.path.dirname(os.path.abspath(__file__))
ENV_MODE = "--env" in sys.argv[1:]
ARGV = [a for a in sys.argv[1:] if a != "--env"]
T = ARGV[0] if ARGV else tempfile.mkdtemp(prefix="hub_vps_test_")
sys.path.insert(0, O)
import fake_discord
P = 47820
for d in ("state", "runs", "crash", "web/sock", "discs", "tmp", "release"):
    os.makedirs(os.path.join(T, d), exist_ok=True)
open(os.path.join(T, "discs", "x.iso"), "w").write("disc\n")
SANDBOX = os.path.join(O, "race_sandbox.py")         # round P12: start-hub's launcher
LANDLOCK = subprocess.run([sys.executable, "-I", SANDBOX, "--abi"], capture_output=True, text=True).returncode == 0
os.chmod(os.path.join(T, "web", "sock"), 0o2750)     # (as install.sh's /srv/ssx3/web/sock, the group here the user's)
isock, isecret = os.path.join(T, "web", "sock", "internal.sock"), secrets.token_hex(32)
exe = os.path.join(T, "release", "ssx3_server")    # (round P12: its own folder, as /opt/ssx3: the sandbox reads it)
open(exe, "w").write(f"""#!/bin/sh
env > "$SSX3_CRASH_DIR/env.txt"
{{ ls {T}/state > /dev/null 2>&1 && echo "state: listed" || echo "state: denied"
  ls {T}/crash > /dev/null 2>&1 && echo "crash: listed" || echo "crash: denied"
  ( : > {T}/web/sock/probe ) 2> /dev/null && echo "websock file: made" || echo "websock file: denied"
  rm -f {T}/web/sock/internal.sock 2> /dev/null; [ -S {T}/web/sock/internal.sock ] && echo "websock socket: kept" \
      || echo "websock socket: removed"
  ( : > {T}/runs/probe ) 2> /dev/null && echo "runs: written" || echo "runs: denied"
  cat {T}/discs/x.iso > /dev/null 2>&1 && echo "disc: read" || echo "disc: denied"
}} > "$SSX3_CRASH_DIR/probe.txt"
sleep 3
exit 0
"""); os.chmod(exe, 0o755)
redirect = f"http://127.0.0.1:{P}/auth/discord/callback"
fake, httpd, base = fake_discord.serve(0, "100000000000000001", "fake-test-secret", redirect)
dvals = {"DISCORD_CLIENT_ID": '"100000000000000001"', "DISCORD_CLIENT_SECRET": "fake-test-secret",
         "DISCORD_REDIRECT_URI": redirect, "DISCORD_PUBLIC_KEY": "deadbeef"}
env = {k: v for k, v in os.environ.items() if not k.startswith("DISCORD_")}
env["SSX3_ISO"] = os.path.join(T, "discs", "x.iso")
env["TMPDIR"] = os.path.join(T, "tmp")  # (the sandbox's /tmp, as the box's own: state/ is not beneath it)
if ENV_MODE:
    env.update(dvals)
ctl = os.path.join(T, "state", "hub.ctl"); open(ctl, "w").close()
sock = os.path.join(T, "state", "admin.sock")
log = open(os.path.join(T, "hub.log"), "w")
hub = subprocess.Popen([sys.executable, os.path.join(O, "hub_stub.py"), "--alpha", "--http", f"127.0.0.1:{P}",
    "--race-addr", "127.0.0.1", "--race-bind", "0.0.0.0", "--race-ports", "47310-47313", "--max-races", "4",
    "--exe", exe, "--runs", os.path.join(T, "runs"), "--state", os.path.join(T, "state", "hub_state.json"),
    "--ctl", ctl, "--admin-sock", sock, "--crash-dir", os.path.join(T, "crash"), "--builds", "*", "--data", "*",
    "--discord-base", base, "--admin-uid", str(os.getuid()), "--sandbox", SANDBOX]
    + ([] if LANDLOCK else ["--sandbox-optional"]) + ([] if ENV_MODE else ["--discord-env", "-"])
    + ["--internal-sock", isock, "--internal-secret", "-", "--internal-uid", str(os.getuid())]
    + ["--ctm", "--ctm-ports", "47320-47325", "--max-ctm", "6", "--ctm-commit", "3600"], env=env, stdout=log,
    stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL if ENV_MODE else subprocess.PIPE)
if not ENV_MODE:                        # as systemd's StandardInput=file: through `docker run -i`
    hub.stdin.write(("# the user's Discord values\n" + "".join(f"{k}={v}\n" for k, v in dvals.items())
                     + f"SSX3_INTERNAL_SECRET={isecret}\n").encode())
    hub.stdin.close()
bad = []
def check(what, ok):
    print(("ok: " if ok else "FAIL: ") + what); ok or bad.append(what)
def call(m, path, body=None, tok=""):
    h = {"Content-Type": "application/json", "X-SSX3-Build": "t", "X-Forwarded-For": "10.0.0.9"}
    if tok: h["Authorization"] = "Bearer " + tok
    r = urllib.request.Request(f"http://127.0.0.1:{P}{path}", json.dumps(body).encode() if body is not None else None,
                               h, method=m)
    try:
        with urllib.request.urlopen(r, timeout=10) as x: return x.status, json.loads(x.read() or b"{}")
    except urllib.error.HTTPError as e: return e.code, json.loads(e.read() or b"{}")
def admin(line):
    return subprocess.run([sys.executable, os.path.join(O, "hub_admin.py"), "--sock", sock] + line.split(),
                          capture_output=True, text=True, timeout=15).stdout
def icall(m, path, tok=isecret, hdr=None):     # round LB2: the internal API, on its Unix socket
    c = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM); c.settimeout(10); c.connect(isock)
    hs = dict({"Authorization": "Bearer " + tok} if tok else {}, **(hdr or {}))
    h = "".join(f"{k}: {v}\r\n" for k, v in hs.items())
    c.sendall(f"{m} {path} HTTP/1.1\r\nHost: x\r\nContent-Length: 0\r\n{h}\r\n".encode())
    data = b""
    while True:
        chunk = c.recv(65536)
        if not chunk: break
        data += chunk
    c.close()
    head, _, body = data.partition(b"\r\n\r\n")
    return int(head.split()[1]), json.loads(body or b"{}")
def ctl_write(line):                    # as ssx3-ops ctl: an atomic replace
    open(ctl + ".new", "w").write(line + "\n"); os.replace(ctl + ".new", ctl); time.sleep(2.5)
try:
    for _ in range(50):
        if os.path.exists(sock): break
        time.sleep(0.2)
    check(f"the hub started with quoted values ({'environment' if ENV_MODE else 'standard input'})",
          hub.poll() is None and os.path.exists(sock))
    try:
        open(f"/proc/{hub.pid}/environ", "rb").read()
        closed = False
    except PermissionError:
        closed = True
    check("the hub is not dumpable: its /proc/PID/environ is closed to its own uid", closed)
    inv = admin("invite deploytest").split()
    code = next((w for w in inv if len(w) == 11 and w[5] == "-"), "")
    check(f"the admin socket made an invite", bool(code))
    st, d = call("POST", "/v1/auth/device", {"provider": "discord"})
    st2, msg, trail = fake_discord.browse(f"http://127.0.0.1:{P}", d["user_code"], "100000000000000777:Dt", code,
                                          {"X-Forwarded-For": "10.0.0.9"})
    st, t = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
    tok = t.get("access", ""); check(f"Discord sign-in with the invite ({trail})", st == 200 and tok)
    check("named", call("PUT", "/v1/me/name", {"name": "Deploy"}, tok)[0] == 200)
    st, d = call("GET", "/v1/status")
    check("Conquer the Mountain: in /v1/status's features, the admin's status and ctm",
          "ctm" in d.get("status", {}).get("features", []) and "Conquer the Mountain: 0 of 6 riding" in admin("status")
          and "no sessions" in admin("ctm") and "0 session(s)" in admin("ctm end all"))
    ctl_write("invite viactl")
    check("ctl's invite refused (the socket only)", "through the admin socket only" in open(log.name).read()
          and "viactl" not in admin("invites"))
    ctl_write("maintenance Back at 8pm")
    st, d = call("GET", "/v1/status")
    check(f"ctl maintenance: in /v1/status ({d.get('status', {}).get('message')})", "Back at 8pm" in json.dumps(d))
    st, _ = call("POST", "/v1/queue", {"mode": 0}, tok); check(f"maintenance refuses the queue ({st})", st == 503)
    ctl_write("maintenance off")
    st, lb = call("POST", "/v1/lobbies", {"settings": {"visibility": 1, "region": 0}}, tok)
    check(f"maintenance off: a lobby ({st})", st == 200)
    call("POST", f"/v1/lobbies/{lb['lobby']['id']}/ready", {"ready": True}, tok)
    st, r = call("POST", f"/v1/lobbies/{lb['lobby']['id']}/start", {}, tok)
    check(f"the lobby's race starts ({st} {r.get('message', '')})", st == 200)
    envf = None
    for _ in range(40):
        envf = next((os.path.join(T, "runs", x, "env.txt") for x in os.listdir(os.path.join(T, "runs"))
                     if os.path.exists(os.path.join(T, "runs", x, "env.txt"))), None)
        if envf: break
        time.sleep(0.25)
    time.sleep(0.5); e = open(envf).read() if envf else ""
    check(f"race folder {os.path.basename(os.path.dirname(envf or 'x/none'))}",
          bool(envf) and os.path.basename(os.path.dirname(envf)).startswith("race1_47310_"))
    check("no DISCORD_ in the race server's environment", envf and "DISCORD_" not in e)
    check("SSX3_SERVER binds 0.0.0.0, SSX3_NET_PUBLIC names 127.0.0.1, SSX3_ISO passed",
          "SSX3_SERVER=0.0.0.0:47310" in e and "SSX3_NET_PUBLIC=127.0.0.1:47310" in e
          and f"SSX3_ISO={T}/discs/x.iso" in e)
    check("SSX3_NET_INPUT_LOG in the race's folder, SSX3_NET_EPOCH (round L4)", envf and
          f"SSX3_NET_INPUT_LOG={os.path.dirname(envf)}/inputs.ssx3il" in e and "SSX3_NET_EPOCH=" in e)
    rdir = os.path.dirname(envf) if envf else T  # round P12: the race server's sandbox
    for _ in range(20):
        if os.path.exists(os.path.join(rdir, "probe.txt")) and "disc:" in open(os.path.join(rdir, "probe.txt")).read():
            break
        time.sleep(0.25)
    pr = open(os.path.join(rdir, "probe.txt")).read() if os.path.exists(os.path.join(rdir, "probe.txt")) else ""
    first = (open(os.path.join(rdir, "server.log")).read().splitlines() or [""])[0]
    text = open(log.name).read()
    if LANDLOCK:
        named = next((l[9:] for l in text.splitlines() if "race servers:" in l), "")
        check(f"the hub's log names the sandbox ({named})", "race servers: sandboxed by" in text)
        check(f"the race server's log starts with the ruleset ({first[:40]}...)",
              first.startswith("[sandbox] Landlock ABI"))
        for want in ("state: denied", "crash: denied", "websock file: denied", "websock socket: kept", "runs: denied",
                     "disc: read"):
            if not (ENV_MODE and "socket" in want):     # (--env: no internal API, so no socket to keep)
                check(f"in the sandbox: {want}", want in pr)
    else:
        print(f"skipped: the sandbox's checks (no Landlock here); the probes: {pr.strip().replace(chr(10), '; ')}")
    check("no secret or invite in the log",
          "fake-test-secret" not in open(log.name).read() and code not in open(log.name).read())
    check("no .out file next to the control file", not os.path.exists(ctl + ".out"))
    text = open(log.name).read()
    if ENV_MODE:
        check("--env (no standard input): the internal API off, logged", not os.path.exists(isock)
              and "internal API: off (no SSX3_INTERNAL_SECRET" in text)
    else:
        st = os.stat(isock) if os.path.exists(isock) else None
        check("the internal API's socket: 0660, the folder's group", st is not None and stat.S_ISSOCK(st.st_mode)
              and stat.S_IMODE(st.st_mode) == 0o660 and st.st_gid == os.stat(os.path.dirname(isock)).st_gid)
        s1, d1 = icall("GET", "/i/v1/status")
        check(f"internal status with the bearer ({s1}; writes {d1.get('internal_writes')})",
              s1 == 200 and d1.get("internal_writes") is False and d1.get("alpha") is True)
        check("internal: no bearer 401", icall("GET", "/i/v1/status", tok="")[0] == 401)
        s2, d2 = icall("POST", "/i/v1/accounts/1/kick", hdr={"X-Actor": "1", "X-Reason": "test"})
        check(f"internal: writes off ({s2} {d2.get('error')})", s2 == 403 and d2.get("error") == "writes_off")
        check("the internal API's secret in no log and no race server's environment",
              isecret not in text and isecret not in e)
finally:
    hub.send_signal(signal.SIGTERM)
    try: rc = hub.wait(15)
    except subprocess.TimeoutExpired: hub.kill(); rc = "killed"
    check(f"SIGTERM: the hub stopped ({rc})", rc != "killed")
print("hub_vps_test:", "FAIL" if bad else "OK")
sys.exit(1 if bad else 0)
