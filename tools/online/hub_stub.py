#!/usr/bin/env python3
"""hub_stub.py: SSX 3 Online's service, the hub (docs/online/HUB.md): the alpha's live server, and the one a PC runs for
itself. This file only starts it: the code is the package ssx3hub beside it, one file a topic (its __init__.py has the
list), and its tests in ssx3hub/tests.

It serves the /v1 API of the game's online menus: sign-in, lobbies, Quick Match and ranked, results, friends, parties,
pushed events. Each race is real: the hub starts the game's exe as a dedicated race server with a session key made at
run time and a descriptor built from the lobby or the match, gives each player a connect token (docs/online/TOKENS.md),
and reads the standings from the server's log. Python's standard library only (the `cryptography` package is used when
it is installed; otherwise ChaCha20-Poly1305 is done in Python).

    hub_stub.py --exe SSX3_HOST_EXE [--port 47800] [--state FILE] ...     a hub on this PC (--help: every option)
    hub_stub.py --alpha ...            the alpha hub: Discord sign-in, invites, limits (tools/online/vps/start-hub)
    hub_stub.py --self-test            every test
    hub_stub.py --fixture DIR          the website's test data

The exe needs the disc: SSX3_ISO in the environment, or iso_path.txt next to the exe. Each race's keys and tokens live
in its run folder (--runs, default %TEMP%/ssx3_hub).

--bind ADDR[,ADDR...]: the IPv4 addresses the service listens on (default 127.0.0.1). The first is the race address: the
race servers bind it and the connect tokens name it, so every client must reach it. Two PCs over Tailscale: --bind
TAILSCALE_IP,127.0.0.1; never 0.0.0.0, so nothing listens on the LAN or the internet (docs/online/SESSION.md 9.8).

--ctl FILE: the hub stops, and its race servers with it, when FILE says "exit"; other lines are commands: `approve CODE
[IDENTITY]`, `approve all`, `deny CODE`, `revoke NAME|ID|all`, `expire NAME|ID|all`, `end [CODE]` (as the host's End
match), and the admin's (`help` lists them), which --admin-sock takes too (tools/online/hub_admin.py). The sign-in page
is http://ADDR:PORT/device; without --alpha it stands in for Discord and takes any identity.
"""
import os
import sys

sys.dont_write_bytecode = True      # no __pycache__ in a release's folder (its files are checked by their hashes)
HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.append(HERE)           # (python3 -I leaves the script's folder out)

from ssx3hub.main import main       # noqa: E402

if __name__ == "__main__":
    sys.exit(main())
