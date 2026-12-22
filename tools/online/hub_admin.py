#!/usr/bin/env python3
"""hub_admin.py: the alpha hub's admin commands (round AH; notes/online/ALPHA.md sections 3.12 and 4, OPS.md).

Sends one command to a running hub_stub.py --alpha over its --admin-sock Unix socket (0600, the hub's user; root can
always connect) and prints the answer. On the alpha VPS it is `sudo ssx3-ops admin COMMAND ...` (tools/online/vps/
ssx3-ops). The commands (`help` lists them):
  status                      accounts, streams, the queue, lobbies, races of the cap, unused invites, maintenance;
                              round VS: the builds accepted and each signed-in player's build ("ALPHA 0.2.0 (...)")
  invite [NOTE]               a one-time invite code (shown here only: never logged or stored, only its hash)
  invites / uninvite NOTE     the invites (used by whom) / withdraw an unused one
  accounts                    id, rider name, Discord name and id, the invite, bans, signed in, the build of its
                              newest call (round VS)
  kick WHO                    sign them out (they may sign in again)      WHO: an id, a rider name or discord:ID
  ban WHO [REASON] / unban    no sign-in (discord:ID also before they have an account)
  delete WHO                  deletion on request: the account and its sign-ins
  maintenance MESSAGE | off   the kill switch's first level: running races finish, nothing new starts
  max-races N                 the race cap until the hub restarts
  races / end CODE|all        the live races / end a lobby's match, or every race
  ctm                         round K17: online Conquer the Mountain's sessions (who, where, how long), the store
  ctm end WHO|all             a session ended after its last commit (nothing committed is lost)
  social WHO                  round S1: counts only (friends, requests in and out, blocks made, blocked by), never who
  social clear-requests WHO   round S1: the rider's outgoing friend requests dropped (a spammer)
"""
import socket
import sys

SOCK = "/srv/ssx3/state/admin.sock"


def main(argv):
    sock = SOCK
    if len(argv) >= 2 and argv[0] == "--sock":
        sock, argv = argv[1], argv[2:]
    line = " ".join(argv).strip() or "help"
    if "\n" in line or len(line) > 1000:
        print("hub_admin: one line, at most 1000 characters", file=sys.stderr)
        return 2
    out, linked = b"", False
    try:
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
            s.settimeout(10)
            s.connect(sock)
            linked = True
            s.sendall(line.encode() + b"\n")
            while True:
                chunk = s.recv(65536)
                if not chunk:
                    break
                out += chunk
    except (BrokenPipeError, ConnectionResetError):
        if not linked:
            raise
        out = b""
    except OSError as e:
        print(f"hub_admin: no hub at {sock} ({e.strerror or e}); is ssx3-hub running?", file=sys.stderr)
        return 1
    if not out:                         # round P12: the hub's --admin-uid closes other uids at once
        print(f"hub_admin: the hub at {sock} closed the connection without an answer (on the alpha VPS it answers "
              "root only: sudo ssx3-ops admin)", file=sys.stderr)
        return 1
    sys.stdout.write(out.decode("utf-8", "replace"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
