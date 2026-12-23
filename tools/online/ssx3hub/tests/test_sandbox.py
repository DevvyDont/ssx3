"""The race servers' sandbox launcher."""
import os
import socket
import subprocess
import sys

from .. import admin, core, internal_api


def sandbox_self_test():
    """Rounds P12 / P12b: the admin socket's and the internal API's uid guards (--admin-uid, --internal-uid) on a
    socket pair (SO_PEERCRED: this process's uid), and the race servers' launcher's own test (race_sandbox.py
    --self-test, when it is beside this file and the kernel has Landlock). @return 0 when they pass"""
    if os.name == "nt":
        print("sandbox self-test: skipped (Windows)")
        return 0
    bad = []
    old, logged = (core.ARGS.admin_uid, core.ARGS.internal_uid), []
    real_log = core.log
    core.log = lambda m: logged.append(m)
    try:
        a, b = socket.socketpair(socket.AF_UNIX, socket.SOCK_STREAM)
        with a, b:
            for flag, attr, ok, refused, what in (("--admin-uid", "admin_uid", admin.admin_peer_ok,
                                                   admin.ADMIN_REFUSED, "admin"),
                                                  ("--internal-uid", "internal_uid", internal_api.internal_peer_ok,
                                                   internal_api.INTERNAL_REFUSED, "internal API")):
                for uids, want in (([], True), ([os.getuid()], True),
                                   ([os.getuid() + 1, 0 if os.getuid() else 1], False)):
                    setattr(core.ARGS, attr, uids)
                    refused[1] = 0.0
                    if ok(a) != want:
                        bad.append(f"{flag} {uids}: {'refused' if want else 'let in'} uid {os.getuid()}")
                if not any(m.startswith(f"{what}: refused a connection from uid {os.getuid()}") for m in logged):
                    bad.append(f"{flag}: the refusal is not logged")
    finally:
        core.ARGS.admin_uid, core.ARGS.internal_uid = old
        core.log = real_log
    sb = os.path.join(core.HERE, "race_sandbox.py")
    if os.path.isfile(sb):
        r = subprocess.run([sys.executable, "-I", sb, "--abi"], capture_output=True, text=True, timeout=20)
        if r.returncode == 0:
            r = subprocess.run([sys.executable, "-I", sb, "--self-test"], capture_output=True, text=True, timeout=120)
            if r.returncode != 0:
                bad.append("race_sandbox.py --self-test: " + "; ".join(l for l in r.stdout.splitlines()
                                                                       if l.startswith("FAIL"))[:300])
        else:
            print(f"sandbox self-test: race_sandbox.py's test skipped (no Landlock here: {r.stdout.strip()})")
    print("sandbox self-test:", "OK" if not bad else "FAIL: " + "; ".join(bad))
    return 1 if bad else 0
