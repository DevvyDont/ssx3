"""The command line, the hub's start and its stop; the offline jobs (--xp-rebuild, --ctm-wipe and the like) run from here
too.
"""
import argparse
import os
import re
import shutil
import signal
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

from . import (
    accounts, admin, career, career_boards, career_sessions, core, courses, discord_signin, fixture, http_server,
    internal_api, levels, lobbies, matchmaking, presence, profiles, races, ranked_queue, ranked_rating, records,
    replays, signin, social, tokens, trackpacks)
from .tests import (
    suites, test_alpha, test_career, test_career_boards, test_career_medals, test_career_peak, test_courses,
    test_inputlogs, test_internal_api, test_levels, test_matchmaking, test_parties, test_presence, test_ranked,
    test_rated, test_records, test_replays, test_sandbox, test_signin, test_social, test_spectators, test_tokens,
    test_trackpacks, test_trackvote)


def alpha_config():
    """Round AH: --alpha's checks and Discord's settings from the environment. @return what is wrong, or None"""
    if core.ARGS.auto_approve >= 0 or core.ARGS.test_force_event or core.ARGS.bad_race_addr:
        return "--alpha: no --auto-approve, --test-force-event or --bad-race-addr (test switches)"
    m = re.fullmatch(r"(127\.\d{1,3}\.\d{1,3}\.\d{1,3}):(\d{1,5})", core.ARGS.http or "")
    if not m:
        return "--alpha needs --http 127.0.0.1:PORT (loopback: Caddy is the front)"
    if not core.ARGS.race_addr:
        return "--alpha needs --race-addr (the public IPv4 address the race servers answer on)"
    if not core.ARGS.state or not core.ARGS.builds or not core.ARGS.data:
        return "--alpha needs --state FILE, --builds IDS and --data HASHES (\"*\": any, tests only)"
    src = os.environ
    if core.ARGS.discord_env:                   # round DP2: a file, or the standard input ("-"), never the environment
        try:
            src = discord_env_read(core.ARGS.discord_env)
        except (OSError, ValueError) as e:
            return f"--discord-env {core.ARGS.discord_env}: {e}"

    def env(name):                              # (Docker's --env-file keeps quotes a systemd file may have)
        v = src.get(name, "").strip()
        return v[1:-1] if len(v) >= 2 and v[0] == v[-1] and v[0] in "'\"" else v
    cid, secret, redirect = env("DISCORD_CLIENT_ID"), env("DISCORD_CLIENT_SECRET"), env("DISCORD_REDIRECT_URI")
    for k in [k for k in os.environ if k.startswith("DISCORD_")]:
        del os.environ[k]                       # read once: no child process (a race server) inherits them
    if not re.fullmatch(r"[0-9]{5,25}", cid) or not secret:
        return "--alpha: DISCORD_CLIENT_ID (digits) and DISCORD_CLIENT_SECRET must be set in the environment"
    u = urllib.parse.urlsplit(redirect)
    if u.path != "/auth/discord/callback" or u.query or u.fragment or not u.netloc or \
            (u.scheme != "https" and not (core.ARGS.discord_base and u.scheme == "http")):
        return "--alpha: DISCORD_REDIRECT_URI must be https://DOMAIN/auth/discord/callback"
    discord_signin.DISCORD.update(id=cid, secret=secret, redirect=redirect, public=f"{u.scheme}://{u.netloc}")
    if core.ARGS.discord_base:
        base = core.ARGS.discord_base.rstrip("/")
        discord_signin.DISCORD.update(authorize=base + "/oauth2/authorize", api=base + "/api/v10")
    return None


def discord_env_read(where):
    """Round DP2: --discord-env's lines (env_lines), DISCORD_* only. @return {NAME: value}"""
    return {k: v for k, v in core.env_lines(where).items() if k.startswith("DISCORD_")}


def no_dump():
    """Round DP2 (alpha, Linux): the hub's process is not dumpable (prctl PR_SET_DUMPABLE 0): its memory (Discord's
    secret, the token key) and /proc/PID/environ are closed to other processes of its uid, the race servers, which
    have no CAP_SYS_PTRACE in the container; an exec (a race server) is dumpable again. @return it worked"""
    try:
        import ctypes
        return ctypes.CDLL(None, use_errno=True).prctl(4, 0, 0, 0, 0) == 0
    except (OSError, AttributeError):
        return False


def watch_ctl(servers):
    seen = None
    while not core.STOP.is_set():
        time.sleep(1)
        try:
            text = open(core.ARGS.ctl).read() if core.ARGS.ctl else ""
            key = (os.stat(core.ARGS.ctl).st_mtime_ns, text) if core.ARGS.ctl else None
        except OSError:
            continue
        if key == seen:
            continue
        seen = key
        lines = [ln.strip() for ln in text.splitlines() if ln.strip()]
        if "exit" in lines:
            break
        for ln in lines:                        # round H5: approve / deny / revoke / expire (the module's comment)
            if core.ARGS.admin_sock:            # round AH, the alpha VPS (ssx3-ops ctl): the log gets the reply's
                if ln.split()[0] == "invite":   # first line, no file; an invite's code only through the socket
                    out = "invite: through the admin socket only (sudo ssx3-ops admin invite NOTE)"
                else:
                    with core.LOCK:
                        out = admin.ctl_command(ln)
                core.log(f"ctl: {out.splitlines()[0] if out else ln.split()[0]}")
                continue
            with core.LOCK:
                out = admin.ctl_command(ln)
            # round AH: each reply also goes to CTL.out (0600); an invite's code there only, never in the log
            core.log(f"ctl: {'invite: made (its code is in the .out file)' if ln.split()[0] == 'invite' else out}")
            try:
                fd = os.open(core.ARGS.ctl + ".out", os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o600)
                with os.fdopen(fd, "a") as f:
                    f.write(f"> {ln}\n{out}\n")
            except OSError:
                pass
    core.STOP.set()
    stop_races()
    for httpd in servers:
        httpd.shutdown()


def stop_races():
    """Every running race server is told to exit (the stub's exit, and round AH's SIGTERM: systemctl stop)."""
    with core.LOCK:
        for r in core.S.races.values():
            if r.proc and r.proc.poll() is None:
                try:
                    with open(os.path.join(r.dir, "server.ctl"), "w") as f:
                        f.write("exit\n")
                except OSError:
                    pass


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--exe", help="the host exe that runs the race servers")
    ap.add_argument("--bind", default="127.0.0.1", metavar="ADDR[,ADDR...]",
                    help="round XH1: the IPv4 addresses to serve on (default 127.0.0.1); the first is the races' too")
    ap.add_argument("--port", type=int, default=47800)
    ap.add_argument("--runs", default=os.path.join(tempfile.gettempdir(), "ssx3_hub"))
    ap.add_argument("--ai-fill", type=float, default=60,
                    help="the ranked Race queue: AI riders fill after S s (default 60; round MF: not Quick Match's)")
    ap.add_argument("--vote", type=float, default=20, help="the Race Again vote's seconds (default 20)")
    # round TV1 (docs/online/TRACKVOTE.md; HUB.md 63): matchmaking's track vote and the match lobby
    ap.add_argument("--track-vote", type=float, default=15,
                    help="matchmaking's track vote: its seconds (default 15; it ends sooner when full and all voted)")
    ap.add_argument("--server-up", type=float, default=0.0, metavar="S",
                    help="round TV2p: a race server's start (launch to listening, s) until this hub has timed one: "
                         "Match found's countdown is the longer of its least and the estimate (default 0: its least)")
    ap.add_argument("--marathon-share", type=float, default=0.15,
                    help="the share of Race and Jam ballots with a Marathon card (default 0.15: about 1 in 6)")
    ap.add_argument("--again-wait", type=float, default=45,
                    help="a match lobby's next vote at the latest this long after its first rider got back (45)")
    ap.add_argument("--test-trackvote", action="store_true",
                    help="tests only: every client counts as one with the vote's screens (X-SSX3-Features), and an "
                    "HTTP-only rider (hub_bots.py: AUTO at each race's end) stays for the match lobby")
    ap.add_argument("--race-ports", default="37400", metavar="A[-B]",
                    help="the race servers' UDP ports: A and up (100 in turn), or round AH's range A-B (each race the "
                         "first free one; --max-races at most B - A + 1)")
    ap.add_argument("--race-minutes", type=float, default=0.0,
                    help="a race server's limit, per heat (0: 12, or a Race's own clock: Race.limit_minutes)")
    ap.add_argument("--server-env", action="append", default=[], metavar="K=V")
    ap.add_argument("--ctm", action="store_true",
                    help="round K4: online Conquer the Mountain's career store and segment chain (CTM3_TECH.md 6, "
                         "11): the career tables, /v1/me/career and /v1/career/...; off: none of it")
    ap.add_argument("--ctm-ports", default="37600-37611", metavar="A-B",
                    help="round K4: the CTM servers' ports (their own pool; not the race ports)")
    ap.add_argument("--max-ctm", type=int, default=12, help="round K4: CTM sessions running at once (12)")
    ap.add_argument("--ctm-commit", type=int, default=career_sessions.CTM_COMMIT_TICKS, metavar="TICKS",
                    help="round K4: a world segment's commit interval (18000: 5 minutes)")
    ap.add_argument("--ctm-event-exit", type=int, default=career_sessions.CTM_EVENT_EXIT, metavar="START",
                    help="round K4: the world's start point after an event at its course (-2: its bottom)")
    ap.add_argument("--keep-runs", action="store_true",
                    help="tests (round K15): the last run's race folders stay at the start, as with --alpha; "
                         "round K16: the test names' accounts (auth/dev) too")
    ap.add_argument("--ctm-server-env", action="append", default=[], metavar="KIND:K=V",
                    help="round K4 (tests): K=V in the CTM servers' environment, KIND world, event or all")
    ap.add_argument("--code", help="the first lobby's code (tests)")
    ap.add_argument("--track", type=int, choices=range(len(courses.POOL)), default=None,
                    help="tests: every lobby races POOL[N] (SSX 3 location N, 0-4)")
    ap.add_argument("--end-command", default="end",
                    help="round OL1b: the race server's end command (a line of its SSX3_CTL file; round OL1a's)")
    ap.add_argument("--end-grace", type=float, default=60.0,
                    help="round OL1b: seconds a server has to end after the end command, else it is told to exit")
    ap.add_argument("--showoff", type=int, choices=range(5, 14), default=None,
                    help="tests (round OM1a): every race is a Showoff at SSX 3 location N (5-13), two humans")
    ap.add_argument("--load-wait", type=int, default=60000,
                    help="ms after the first rider is loaded before the late ones start on AUTO (default 60000; "
                         "round OL4: sooner once every load not done has stalled)")
    ap.add_argument("--builds", default="", help="the X-SSX3-Build ids accepted, comma-separated (default: any)")
    ap.add_argument("--data", default="", help="the X-SSX3-Data hashes accepted, comma-separated (default: any)")
    ap.add_argument("--lobby-max", type=int, default=6, help="a lobby's rider places (tests: a full lobby sooner)")
    ap.add_argument("--lobby-spectators", type=int, default=lobbies.SPECTATORS_MAX,
                    help="round SV2: a private lobby's spectator places beyond its riders (0: none)")
    ap.add_argument("--member-timeout", type=float, default=30,
                    help="round HL (fork issue #6): an account with no event stream for S s leaves its lobby and "
                         "search (default 30; 0: never)")
    ap.add_argument("--bad-race-addr", action="store_true",
                    help="tests: race.ready names a port no server listens on (the client's 'server lost')")
    ap.add_argument("--ctl", help="stop when this file says exit; other lines are commands (approve, revoke, ...)")
    ap.add_argument("--state", help="keep accounts, names and sign-ins (hashes only) in this file across restarts")
    ap.add_argument("--access-ttl", type=float, default=900, help="an access token's seconds (default 900)")
    ap.add_argument("--refresh-ttl", type=float, default=30 * 86400, help="a refresh token's seconds (default 30 d)")
    ap.add_argument("--device-ttl", type=float, default=600, help="a device sign-in code's seconds (default 600)")
    ap.add_argument("--device-interval", type=int, default=5, help="the game's poll interval, s (default 5)")
    ap.add_argument("--auto-approve", type=float, default=-1, help="tests: approve device sign-ins after S s")
    ap.add_argument("--name-cooldown", type=float, default=30 * 86400, help="seconds between name changes")
    ap.add_argument("--preset", default="",
                    help="round HL2 (tests): every new lobby starts with these rules: a name (" + ", ".join(courses.PRESETS)
                    + "), event=E/loc=N/format=F/heats=N/score=S/contact=C/start=N/session=S/finish=F, or @FILE")
    ap.add_argument("--test-force-event", choices=sorted(courses.EVENT_CODES), default=None,
                    help="round HL2 (tests only): every race's descriptor takes this event's codes whatever the "
                         "course, and the stub's own checks let it through: the race server must refuse it")
    ap.add_argument("--records", default=None, metavar="FILE",
                    help="round LB1: the leaderboards' records, SQLite (default: results.db beside --state; without "
                         "--state, or :memory:, in memory)")
    ap.add_argument("--records-epoch", default="alpha",
                    help="round LB1: the epoch new runs go in (default alpha; a new one starts empty, the old ones "
                         "stay readable)")
    ap.add_argument("--records-epoch-label", default="", help="round LB1: the epoch's label (default: its id)")
    ap.add_argument("--records-dump", nargs="?", const="*", default=None, metavar="BOARD",
                    help="round LB1: print the records file's boards (or BOARD's rows) and exit (--state: the names)")
    ap.add_argument("--xp-rebuild", action="store_true",
                    help="round R1 (ops, offline, the hub stopped): every XP event again from the records' tables "
                         "(RANKED.md 7.2), each account's change printed first (--state: the names), then the events, "
                         "levels and unlocks replaced; for a fix to the backfill or a rule's code")
    ap.add_argument("--dry-run", action="store_true", help="round R1: with --xp-rebuild (R2: --ranked-replay), print "
                    "only")
    ap.add_argument("--ranked-season", choices=("new", "carry"), default="new",
                    help="round R2 (RANKED.md 3.5): with a new --records-epoch, new (the default) closes the open "
                         "ranked season and opens one under the epoch's id (the soft reset), carry keeps the open one")
    ap.add_argument("--ranked-duo-rp", type=int, default=ranked_queue.RANKED_DUO_RP, metavar="RP",
                    help="round R2: a ranked Race duo's rank points at most this far apart (default 300: one tier)")
    ap.add_argument("--test-duos", action="store_true",
                    help="round R2 (tests only, until parties): POST /v1/queue {\"ranked\": \"race\", \"duo\": NAME} "
                         "searches as a duo with that rider")
    ap.add_argument("--ranked-queue", action="store_true",
                    help="round MM: the separate ranked queue (RANKED.md 4: POST /v1/queue with `ranked`, its windows, "
                         "early start, unranked offer, duos); off by default since the user merged casual and ranked "
                         "(every match of 2+ humans rated: round UR), kept for a future separate ranked mode")
    ap.add_argument("--ranked-level", type=int, default=0, metavar="N",
                    help="round R2: the ranked queue's level gate (with --ranked-queue), stored with the open season "
                         "(the alpha's 5; the first public season's 10)")
    ap.add_argument("--ranked-replay", default="", metavar="SEASON",
                    help="round R2 (RANKED.md 7.3; ops, offline, the hub stopped, on the box): SEASON's ratings again "
                         "from their stored inputs, each rider's before / after printed (--state: the names), then "
                         "the ratings and rating events' numbers rewritten (not with --dry-run)")
    ap.add_argument("--model", choices=("bt", "pl"), default=None,
                    help="round R2: with --ranked-replay, another model (Q-R9)")
    ap.add_argument("--include-failed", action="store_true",
                    help="round R2: with --ranked-replay, the matches whose rating write failed too")
    ap.add_argument("--import-profile-prefs", default="", metavar="WEB_DB",
                    help="round R1 (RANKED.md 6.5; R4's deployment, once, the hub stopped): merge web.db's "
                         "profile_prefs (read-only) into --state's accounts, any hide winning, and mark the prefs "
                         "imported (until then every rider's stats are hidden to others)")
    ap.add_argument("--input-logs", default=None, metavar="DIR",
                    help="round L4: where the input logs of top-10 runs are kept (default: inputlogs/ beside --state; "
                         "without --state none are kept)")
    ap.add_argument("--input-logs-cap", type=float, default=512.0, metavar="MB",
                    help="round L4: the kept input logs' total size at most (default 512 MB; past it the logs of runs "
                         "no longer in a top 10 go first, oldest first)")
    ap.add_argument("--replays", default=None, metavar="DIR|off",
                    help="round RP2 (REPLAYS.md 8): where every match's replay (its input log) is kept 30 days "
                         "(default: replays/ beside --state; the box: /replays, the unit's mount of /srv/ssx3/replays, "
                         "outside the nightly backup); off: no replays")
    ap.add_argument("--replays-cap", type=float, default=2048.0, metavar="MB",
                    help="round RP2: the replays folder's total size at most (default 2048 MB; past it the oldest "
                         "unsaved replays go first)")
    ap.add_argument("--social", choices=("on", "off"), default="on",
                    help="round S1 (SOCIAL.md 7.7): friends, blocks and presence (off: the social calls answer 503 "
                         "social_off and /v1/status's features lack social)")
    ap.add_argument("--ctm-migrate-looks", action="store_true",
                    help="round K7: the looks' migration when online CTM ships (the hub stopped; --state, --records, "
                         "--exe for the new career template; --dry-run; --force to run it again)")
    ap.add_argument("--ctm-wipe", default="", metavar="EPOCH",
                    help="round K8: the alpha's wipe at the first public season (CTM3.md answer 6; the hub stopped; "
                         "--state, --records): the careers made in records epoch EPOCH, their commits and progress, "
                         "and EPOCH's career runs (their kept input logs); --dry-run; --force to run it again")
    ap.add_argument("--force", action="store_true", help="round K7: with --ctm-migrate-looks (round K8: --ctm-wipe), "
                    "run it again")
    ap.add_argument("--self-test", action="store_true")
    # round AH: the alpha hub (notes/online/ALPHA.md section 4)
    ap.add_argument("--alpha", action="store_true",
                    help="the alpha hub: Discord sign-in (DISCORD_CLIENT_ID / _SECRET / _REDIRECT_URI from the "
                         "environment), invites, limits; no test sign-ins")
    ap.add_argument("--http", default="", metavar="ADDR:PORT",
                    help="round AH: serve HTTP here only (the alpha: 127.0.0.1:47800 behind Caddy) instead of --bind")
    ap.add_argument("--race-addr", default="", help="round AH: the races' public IPv4 address (tokens name it)")
    ap.add_argument("--race-bind", default="", help="round AH: what race servers bind (default --race-addr; 0.0.0.0)")
    ap.add_argument("--max-races", type=int, default=0, help="round AH: races at once (0: no cap; a range: its size)")
    ap.add_argument("--crash-dir", default="", help="round AH: POST /v1/crash's reports (text, 0600)")
    ap.add_argument("--admin-sock", default="", help="round AH: the admin's Unix socket (tools/online/hub_admin.py)")
    ap.add_argument("--admin-uid", type=int, action="append", default=[], metavar="UID",
                    help="round P12: the admin socket answers only these uids (repeatable; the alpha VPS: 0, root's "
                         "ssx3-ops); default: any its file mode lets in")
    ap.add_argument("--sandbox", default="", metavar="PATH",
                    help="round P12 (Linux): start every race server through this launcher (race_sandbox.py: a "
                         "Landlock ruleset; ALPHA.md P12); the alpha VPS's start-hub passes it")
    ap.add_argument("--packs", default="", metavar="DIR",
                    help="round TO (alpha A7): the Track Packs set the lobbies offer: DIR/<game>/manifest.json and "
                         "DIR/<game>/DATA/WORLDS (ssx3-ops packs-build's folder; tools/tracks/convert_pack.py's)")
    ap.add_argument("--sandbox-ro", action="append", default=[], metavar="PATH",
                    help="round P12: another path the sandboxed race servers may read (the disc's folder is one)")
    ap.add_argument("--sandbox-optional", action="store_true",
                    help="round P12 (dev machines without Landlock only, never the alpha VPS): a race server runs "
                         "unsandboxed, logged, when the kernel has no Landlock; without it the launcher refuses")
    ap.add_argument("--trust-proxy", action="store_true",
                    help="round AH: a loopback peer's X-Forwarded-For is the caller (Caddy; on with --alpha)")
    ap.add_argument("--rate", default="10/20", metavar="R/B", help="round AH: calls a second / burst, per address "
                    "and per account (alpha)")
    ap.add_argument("--device-rate", type=int, default=5, help="round AH: sign-ins started a minute per address")
    ap.add_argument("--max-conns", type=int, default=256, help="round AH: HTTP connections at once")
    ap.add_argument("--discord-env", default="", metavar="FILE|-",
                    help="round DP2 (alpha): Discord's NAME=value lines from FILE or the standard input (-) instead "
                         "of the environment")
    ap.add_argument("--discord-base", default="",
                    help="round AH (tests): a fake Discord's base URL (tools/online/fake_discord.py)")
    ap.add_argument("--message", default="SSX 3 alpha", help="round AH: /v1/status's message (alpha)")
    ap.add_argument("--region", default="Alpha", help="round AH: /v1/status's region (alpha)")
    ap.add_argument("--download", default="", help="round AH: where a new build is (the Update needed message)")
    # round LB2 (fork issue #20): the website's internal API (HUB.md section 40)
    ap.add_argument("--internal-sock", default="", metavar="PATH",
                    help="round LB2: the website's internal API on this Unix socket (0660; off without it, and "
                         "without its secret); --exe may then be left out (a hub that runs no races, for tests)")
    ap.add_argument("--internal-secret", default="-", metavar="FILE|-",
                    help="round LB2: its bearer secret, the SSX3_INTERNAL_SECRET line (32+ characters) of NAME=value "
                         "lines in FILE or on the standard input (-, the default; read once with --discord-env -)")
    ap.add_argument("--internal-uid", type=int, action="append", default=[], metavar="UID",
                    help="round P12b: the internal API answers only these uids (repeatable; the alpha VPS: the "
                         "website's user, hub.env SSX3_WEB_UID); default: any its file mode lets in")
    ap.add_argument("--internal-writes", action="store_true",
                    help="round LB2: the internal API's writes (off: every write is 403 writes_off; D-WEB9: off on "
                         "the alpha until P12)")
    ap.add_argument("--fixture", default="", metavar="DIR",
                    help="round LB2: write the website's test data (DIR/state/hub_state.json, results.db, DIR/crash) "
                         "and exit")
    ap.add_argument("--fixture-packs", action="store_true",
                    help="round TO: with --fixture, also a made-up pack set (DIR/packs: run the hub with --packs "
                         "DIR/packs) and races on it: Track Packs boards, one of an older conversion (HUB.md 47.8)")
    core.ARGS = ap.parse_args()
    http_server.CONNS = threading.BoundedSemaphore(max(8, core.ARGS.max_conns))
    m = re.fullmatch(r"(\d+)(?:-(\d+))?", core.ARGS.race_ports)
    if not m or not 1024 <= int(m.group(1)) <= 65535 or (m.group(2) and not int(m.group(1)) <= int(m.group(2))
                                                          <= min(65535, int(m.group(1)) + 63)):
        ap.error("--race-ports A or A-B (1024-65535, at most 64 ports)")
    core.ARGS.race_lo, core.ARGS.race_hi = int(m.group(1)), (int(m.group(2)) if m.group(2) else None)
    if core.ARGS.race_hi is not None:
        room = core.ARGS.race_hi - core.ARGS.race_lo + 1
        if core.ARGS.max_races > room:
            ap.error(f"--max-races {core.ARGS.max_races}: the range holds {room}")
        core.ARGS.max_races = core.ARGS.max_races or room
    core.S.max_races = max(0, core.ARGS.max_races)
    try:
        core.ARGS.rate = tuple(float(x) for x in core.ARGS.rate.split("/"))
        assert len(core.ARGS.rate) == 2 and core.ARGS.rate[0] > 0 and core.ARGS.rate[1] >= 1
    except (ValueError, AssertionError):
        ap.error("--rate R/B, e.g. 10/20")
    core.ARGS.device_rate = max(1, core.ARGS.device_rate)
    core.ARGS.bind = [a.strip() for a in core.ARGS.bind.split(",") if a.strip()]
    for a in core.ARGS.bind:                    # round XH1: IPv4 literals (a connect token holds IPv4 addresses)
        if not re.fullmatch(r"(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})", a) or \
                any(int(x) > 255 for x in a.split(".")) or a == "0.0.0.0":
            ap.error(f"--bind {a}: an IPv4 address of this PC (not 0.0.0.0)")
    if not core.ARGS.bind or len(set(core.ARGS.bind)) != len(core.ARGS.bind):
        ap.error("--bind: one or more different addresses")
    for k in ("race_addr", "race_bind"):        # round AH: IPv4 literals (race_bind may be 0.0.0.0)
        a = getattr(core.ARGS, k)
        if a and (not re.fullmatch(r"(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})", a) or any(int(x) > 255 for x in
                                                                                       a.split("."))
                  or (a == "0.0.0.0" and k == "race_addr")):
            ap.error(f"--{k.replace('_', '-')} {a}: an IPv4 address")
    if core.ARGS.alpha:
        why = alpha_config()
        if why:
            ap.error(why)
        if sys.platform.startswith("linux") and not no_dump():
            ap.error("--alpha: prctl(PR_SET_DUMPABLE, 0) failed")
    core.ARGS.trust_proxy = core.ARGS.trust_proxy or core.ARGS.alpha
    core.ARGS.race_addr = core.ARGS.race_addr or core.ARGS.bind[0]
    core.ARGS.race_bind = core.ARGS.race_bind or core.ARGS.race_addr
    if core.ARGS.preset:                        # round HL2: a preset's mistake is the launcher's message, at once
        try:
            courses.preset_settings(core.ARGS.preset)
        except (ValueError, OSError, core.Fail) as e:
            ap.error(f"--preset {core.ARGS.preset}: {getattr(e, 'message', '') or e}")
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]{0,31}", core.ARGS.records_epoch):
        ap.error("--records-epoch: 1-32 of a-z, 0-9 and -")
    if os.environ.pop(internal_api.INTERNAL_KEY, None) is not None:  # round LB2: never in an environment a race server
                                                                     # inherits
        core.log(
            f"internal API: the environment's {internal_api.INTERNAL_KEY} ignored and removed (its place: the standard input)")
    if core.ARGS.self_test:
        core.ARGS.ranked_queue = True           # (round MM: the suites test the ranked queue; one check turns it off)
        wall, time.time = time.time, suites.steady_clock()  # (round SF: the suites' clock never steps)
        try:
            for suite in (test_tokens.self_test, test_signin.auth_self_test, test_presence.presence_self_test,
                          test_alpha.alpha_self_test, test_courses.tracks_self_test,
                          test_records.records_self_test, test_levels.xp_self_test, test_ranked.ranked_self_test,
                          test_rated.rated_self_test, test_inputlogs.inputlog_self_test,
                          test_replays.replays_self_test, test_internal_api.internal_self_test,
                          test_sandbox.sandbox_self_test, test_trackpacks.packs_self_test,
                          test_social.social_self_test, test_parties.party_self_test,
                          test_matchmaking.matchmaking_self_test, test_trackvote.trackvote_self_test,
                          test_spectators.spectators_self_test, test_career.career_self_test,
                          test_career_boards.ctm_boards_self_test, test_career_peak.ctm_peak_self_test,
                          test_career_medals.ctm_medals_self_test):
                try:
                    if suite():
                        return 1
                finally:
                    suites.timers_stop()        # (round SF: none of a suite's timers fires in the next one)
            return 0
        finally:
            time.time = wall
    if core.ARGS.fixture:                       # round LB2: the website's test data
        return fixture.records_fixture(core.ARGS.fixture, announce=True)
    if core.ARGS.ranked_replay:                 # round R2: offline (the hub stopped)
        path = core.ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "results.db")
                                     if core.ARGS.state else "")
        if not path or not os.path.isfile(path):
            ap.error("--ranked-replay: --records FILE (or --state beside it)")
        accounts.load_state()
        records.RECORDS = records.Records(path, core.ARGS.records_epoch, core.ARGS.records_epoch_label)
        n = ranked_rating.ranked_replay(records.RECORDS, core.ARGS.ranked_replay, core.ARGS.model,
                                        core.ARGS.include_failed, core.ARGS.dry_run,
                                        {a.id: a.name for a in core.S.accounts.values()})
        return 0 if n >= 0 else 1
    if core.ARGS.xp_rebuild or core.ARGS.import_profile_prefs:  # round R1: offline (the hub stopped)
        if core.ARGS.import_profile_prefs:
            if not core.ARGS.state or not os.path.isfile(core.ARGS.state) or not os.path.isfile(
                    core.ARGS.import_profile_prefs):
                ap.error("--import-profile-prefs WEB_DB: --state FILE and web.db must exist")
            accounts.load_state()
            profiles.import_profile_prefs(core.ARGS.import_profile_prefs)
            return 0
        path = core.ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "results.db")
                                     if core.ARGS.state else "")
        if not path or not os.path.isfile(path):
            ap.error("--xp-rebuild: --records FILE (or --state beside it)")
        accounts.load_state()
        records.RECORDS = records.Records(path, core.ARGS.records_epoch, core.ARGS.records_epoch_label)
        records.boards_refresh()
        return levels.xp_rebuild(records.RECORDS, core.ARGS.dry_run, {a.id: a.name for a in core.S.accounts.values()})
    if core.ARGS.ctm_migrate_looks:             # round K7: offline (the hub stopped)
        path = core.ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "results.db")
                                     if core.ARGS.state else "")
        if not core.ARGS.state or not os.path.isfile(core.ARGS.state) or not path or not os.path.isfile(path):
            ap.error("--ctm-migrate-looks: --state FILE and --records FILE (or results.db beside the state)")
        if core.ARGS.exe:
            core.ARGS.exe = os.path.abspath(core.ARGS.exe)
        accounts.load_state()
        records.RECORDS = records.Records(path, core.ARGS.records_epoch, core.ARGS.records_epoch_label)
        why = career.ctm_setup(records.RECORDS) if core.ARGS.exe else career.ctm_setup_store(records.RECORDS)
        if why:
            ap.error(why)
        return career.ctm_migrate_looks(core.ARGS.dry_run, core.ARGS.force)
    if core.ARGS.ctm_wipe:                      # round K8: offline (the hub stopped), the operator's at launch
        path = core.ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "results.db")
                                     if core.ARGS.state else "")
        if not core.ARGS.state or not os.path.isfile(core.ARGS.state) or not path or not os.path.isfile(path):
            ap.error("--ctm-wipe: --state FILE and --records FILE (or results.db beside the state)")
        if not re.fullmatch(r"[a-z0-9-]{1,32}", core.ARGS.ctm_wipe):
            ap.error("--ctm-wipe EPOCH: an epoch's id (1-32 of a-z 0-9 -)")
        accounts.load_state()
        records.RECORDS = records.Records(path, core.ARGS.records_epoch, core.ARGS.records_epoch_label)
        why = career.ctm_setup_store(records.RECORDS)
        if why:
            ap.error(why)
        return career_boards.ctm_wipe(core.ARGS.ctm_wipe, core.ARGS.dry_run, core.ARGS.force)
    if core.ARGS.records_dump is not None:      # round LB1: offline, read-only
        path = core.ARGS.records or (os.path.join(os.path.dirname(os.path.abspath(core.ARGS.state)), "results.db")
                                     if core.ARGS.state else "")
        if not path or not os.path.isfile(path):
            ap.error("--records-dump: --records FILE (or --state beside it)")
        accounts.load_state()
        records.RECORDS = records.Records(path, core.ARGS.records_epoch, readonly=True)
        records.boards_refresh()                # round TO: the Track Packs boards the file holds
        return records.records_dump(None if core.ARGS.records_dump == "*" else core.ARGS.records_dump)
    if (core.ARGS.exe and not os.path.isfile(core.ARGS.exe)) or (not core.ARGS.exe and not core.ARGS.internal_sock):
        ap.error("--exe: the host exe (ssx3_host.exe) is required (round LB2: not with --internal-sock: a hub that "
                 "runs no races)")
    if core.ARGS.port == 0 and len(core.ARGS.bind) > 1 and not core.ARGS.http:
        ap.error("--port 0: one --bind address")
    if core.ARGS.exe:
        core.ARGS.exe = os.path.abspath(core.ARGS.exe)
    if core.ARGS.exe and "SSX3_ISO" not in os.environ:
        iso = os.path.join(os.path.dirname(core.ARGS.exe), "iso_path.txt")
        if os.path.isfile(iso):
            os.environ["SSX3_ISO"] = open(iso).read().strip()
    if core.ARGS.sandbox:                       # round P12
        if not os.path.isfile(core.ARGS.sandbox) or os.name == "nt":
            ap.error("--sandbox: the launcher (race_sandbox.py), on Linux")
        core.ARGS.sandbox = os.path.abspath(core.ARGS.sandbox)
    servers = []
    if core.ARGS.http:                          # round AH: one address only (the alpha: loopback behind Caddy)
        core.ARGS.bind, core.ARGS.port = [core.ARGS.http.rsplit(":", 1)[0]], int(core.ARGS.http.rsplit(":", 1)[1])
    for addr in core.ARGS.bind:                 # round H5B: the port first (a running stub's runs stay)
        try:
            servers.append(http_server.HubServer((addr, core.ARGS.port), http_server.Handler))
        except OSError as e:
            core.log(f"hub_stub: cannot serve on {addr}:{core.ARGS.port} (another hub_stub still running?"
                     f"{' not an address of this PC?' if addr != '127.0.0.1' else ''}): {e}")
            for httpd in servers:
                httpd.server_close()
            return 2
    core.ARGS.port = servers[0].server_address[1]  # (round LB2: --port 0, a free port: the tests')
    if not core.ARGS.alpha and not core.ARGS.keep_runs:  # round AH: the alpha keeps its runs (a timer deletes old ones)
        shutil.rmtree(core.ARGS.runs, ignore_errors=True)
    os.makedirs(core.ARGS.runs, exist_ok=True)
    if core.ARGS.crash_dir:
        os.makedirs(core.ARGS.crash_dir, mode=0o700, exist_ok=True)
    accounts.load_state()
    social.load_social()                        # round S1: the social file, after the accounts
    records.RECORDS = records.records_open()    # round LB1 (fork issue #20)
    if core.ARGS.ctm:                           # round K4: online Conquer the Mountain (off by default)
        # (round K8: on the website's internal-only hub, no --exe: the store and the boards, no sessions)
        why = career.ctm_setup(records.RECORDS) if core.ARGS.exe or not core.ARGS.internal_sock else career.ctm_setup_store(records.RECORDS)
        if why:
            ap.error(why)
        if core.ARGS.exe:
            career.ctm_recover()                # round K15: the segments a killed hub left behind; then its sessions
            career.ctm_sessions_back()
    replays.replays_startup()                   # round RP2: the replays folder, its saved copies, the sweep
    ranked_queue.ranked_startup()               # round R2: --ranked-level, the ranked queue's memory
    trackpacks.packs_load(core.ARGS.packs)      # round TO: the Track Packs catalogue and its boards
    isrv = internal_api.internal_start() if core.ARGS.internal_sock else None  # round LB2: the website's internal API
    if core.ARGS.admin_sock:
        threading.Thread(target=admin.admin_serve, args=(admin.admin_listen(core.ARGS.admin_sock),),
                         daemon=True).start()
    core.S.port = core.ARGS.port
    threading.Thread(target=matchmaking.queue_tick, daemon=True).start()
    threading.Thread(target=signin.auth_tick, daemon=True).start()
    threading.Thread(target=presence.presence_tick, daemon=True).start()  # round HL (fork issue #6)
    threading.Thread(target=social.social_tick, daemon=True).start()  # round S1: presence pushes, expiries, saves
    threading.Thread(target=replays.replays_tick, daemon=True).start()  # round RP2: the replays' expiry
    threading.Thread(target=watch_ctl, args=(servers,), daemon=True).start()
    for httpd in servers[1:]:                   # round XH1: --bind's other addresses
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
    core.log(f"hub_stub: {' and '.join(f'http://{a}:{core.ARGS.port}/v1' for a in core.ARGS.bind)} "
             f"(AEAD: {'cryptography' if tokens._Crypto else 'Python'}), race servers on {core.ARGS.race_addr}"
             f"{' (bound ' + core.ARGS.race_bind + ')' if core.ARGS.race_bind != core.ARGS.race_addr else ''}, races from "
             f"{core.ARGS.exe or 'nowhere (no --exe)'}, runs in {core.ARGS.runs}, AI fill {core.ARGS.ai_fill:g} s"
             + (f"; ALPHA: Discord sign-in{' (fake: ' + core.ARGS.discord_base + ')' if core.ARGS.discord_base else ''}, "
                f"{core.S.max_races or 'no'} race cap, ports {core.ARGS.race_ports}, {len(core.S.invites)} invites"
                if core.ARGS.alpha else ""))
    if core.ARGS.exe:                           # round P12: the race servers' sandbox, once at the start
        core.log(races.sandbox_status())
    if os.name != "nt":                         # round AH: docker stop's SIGTERM (with --init) ends it cleanly
        signal.signal(signal.SIGTERM, lambda *a: threading.Thread(target=servers[0].shutdown, daemon=True).start())
    try:
        servers[0].serve_forever()
    except KeyboardInterrupt:
        pass
    core.STOP.set()
    if isrv is not None:
        internal_api.internal_stop(isrv)
    career.ctm_stop_all()                       # round K4: each segment's end commit first (--ctm)
    stop_races()
    if core.ARGS.alpha:                         # (their exits within a few seconds; the container's end takes the rest)
        end = time.monotonic() + 10
        while time.monotonic() < end and any(r.proc and r.proc.poll() is None for r in list(core.S.races.values())):
            time.sleep(0.25)
    core.log("hub_stub: stopped")
    return 0
