"""What every other file of the hub uses: its options (ARGS), its state in memory (S, a State), the one lock that guards
it (LOCK), the log, the current request's headers and the /v1 API's refusal (Fail).

This file imports no other file of the package, so any of them may use it while it loads. ARGS and S are set again at run
time (main; the tests make a new S for each suite): write core.S, never `from .core import S`, which keeps the old one.

LOCK guards S and everything in it. The records file has a lock of its own (records.Records.mu), taken after LOCK or
alone, never the other way round.
"""
import os
import re
import secrets
import select
import threading
import time

# tools/online, where hub_stub.py, career_rec.py and race_sandbox.py are
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


CODE_CHARS = "ABCDEFGHJKMNPQRSTUVWXYZ23456789"      # no 0 O 1 I L
LOCK = threading.RLock()


class ThreadValue(threading.local):
    """The current request's header (each request runs on a thread of its own)."""
    value = ""

    def get(self):
        return self.value

    def set(self, v):
        self.value = v


BUILD, DATA = ThreadValue(), ThreadValue()
FEATURES = ThreadValue()        # round TV1: the request's X-SSX3-Features (the client's features: "trackvote")
ARGS = None


def log(msg):
    print(time.strftime("%H:%M:%S"), msg, flush=True)


def daemon_timer(seconds, fn):
    """Round SF: threading.Timer(SECONDS, FN) started as a daemon thread: a Race Again vote still open (vote_due waits
    up to VOTE_BACK_CAP s for a human back) no longer holds the process's exit (--fixture waited 75 s at its end,
    --self-test 55 s, the hub's own exit as long). @return the timer"""
    t = threading.Timer(seconds, fn)
    t.daemon = True
    t.start()
    return t


class State:
    def __init__(self):
        self.accounts, self.lobbies, self.races = {}, {}, {}
        self.tokens = {}                        # round H5: access token -> (account, expires, family or None)
        self.refresh = {}                       # the SHA-256 of a refresh token (current or spent) -> its family
        self.families, self.devices, self.identities = {}, {}, {}
        self.queue = []                         # [(account, joined)] in queue order
        self.pending = {}                       # round TV1: the matches voting (race id -> Pending): each holds a slot
        self.next_id, self.next_lobby, self.next_race, self.next_ticket = 1001, 1, 1, 1
        self.port = 0
        # round AH: the alpha's invites (hash -> record), banned Discord ids (no account yet), OAuth states and invite
        # tickets in flight (one-time, 10 min), the maintenance message, the race cap, crash reports a day
        self.invites, self.bans, self.oauth, self.tickets = {}, {}, {}, {}
        self.redeem_tries = {}                  # round WR: Discord id -> [wrong invite codes, the last one's time]
        self.maintenance, self.max_races, self.crashes = "", 0, {}
        self.waiting = False                    # Quick Match waits for a free race server (the cap)
        self.prefs_imported_at = 0.0            # round R1: the website's profile prefs imported (0: not yet: every
                                                # rider hidden to others; RANKED.md 6.5, the review's B1)
        # round S1 (SOCIAL.md 7.1): friends, requests, declines, blocks, the social prefs (the social file); the
        # released names' holds (the state file); memory only: the cancels' times (monotonic), each account's
        # requests sent today, the presence signatures, the dirty set, each viewer's last snapshot hash, the viewers
        # held while racing, a save to retry, a social file not to save over; the instance id (status.instance)
        self.friends = {}                       # account id -> {friend's id: since (wall clock)}
        self.requests = {}                      # (from, to) -> {at (wall clock), delivered, quiet}
        self.declines = {}                      # (by, from) -> until (wall clock)
        self.blocks = {}                        # (by, whom) -> at (wall clock)
        self.social_prefs = {}                  # account id -> {requests, appear_offline, party_open} (set ones)
        self.names_held = {}                    # a released name, lower case -> [account id, until (wall), the name]
        self.social_cancels, self.social_day = {}, {}
        self.social_sigs, self.social_hash, self.social_dirty, self.social_held = {}, {}, set(), set()
        self.social_save_due, self.social_ro, self.social_expired_at = False, False, 0.0
        self.instance = secrets.token_hex(8)
        # round S2 (SOCIAL.md 4, 5.1; memory only): the parties (id -> Party), the social invites (id -> record; apart
        # from the alpha's sign-up S.invites), the invite cooldowns after a decline ((inviter, friend) -> until), each
        # inviter's invites of the last minute, the party.updated held for a racer (its reason)
        self.parties, self.next_party, self.social_invites = {}, 1, {}
        self.invite_cooldowns, self.invite_sent, self.party_due = {}, {}, {}

    def push(self, acc, kind, data):
        if acc is not None and acc.events is not None:
            acc.events.put((kind, data))


S = State()


# ---- the HTTP API ---------------------------------------------------------------------------------------------------

class Fail(Exception):
    def __init__(self, status, word, message="", extra=None):
        super().__init__(word)
        self.status, self.word, self.message, self.extra = status, word, message, extra or {}


BUILD_RE = re.compile(r"((?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*))(?:-([A-Za-z]+))?(\.dev)?"
                      r"\+(.+?)(\.local)?")


def build_label(bid):
    """Round VS: a build id as the game's corner shows it (host/plat/hostlog.c HostBuildLabelOf):
    0.2.0-alpha+579dd0a6 -> "ALPHA 0.2.0 (579dd0a6)", 0.2.0-alpha.dev+2fd4882f.local -> "ALPHA 0.2.0 dev
    (2fd4882f+local)"; any other id (alpha 1's a1-579dd0a6-713e6c8d) as it is."""
    m = BUILD_RE.fullmatch(bid or "")
    if not m:
        return bid or "an unknown build"
    core, tag, dev, commit, local = m.groups()
    if tag == "dev":
        if dev:
            return bid
        tag, dev = None, ".dev"                 # a version with no tag: 1.0.0-dev+...
    return f"{tag.upper() + ' ' if tag else ''}{core}{' dev' if dev else ''} ({commit}{'+local' if local else ''})"


STOP = threading.Event()
STDIN_DATA = []                         # the standard input's text, read once (--discord-env -, --internal-secret -)


def env_lines(where):
    """Round DP2 / LB2: NAME=value lines (blank lines and # comments skipped) from the file WHERE, or "-": the standard
    input, read to its end once (10 s at most, 64 KB; a terminal gives nothing) and then replaced by /dev/null, so no
    race server inherits it; --discord-env - and --internal-secret - share that one read (on the alpha VPS the unit's
    /etc/ssx3/discord.env: Discord's values and SSX3_INTERNAL_SECRET). @return {NAME: value}"""
    if where == "-":
        if not STDIN_DATA:
            data, end = b"", time.monotonic() + 10
            if not os.isatty(0):
                while len(data) <= 65536:
                    left = end - time.monotonic()
                    if left <= 0 or not select.select([0], [], [], left)[0]:
                        raise ValueError("the standard input did not end within 10 s")
                    chunk = os.read(0, 65536)
                    if not chunk:
                        break
                    data += chunk
            null = os.open(os.devnull, os.O_RDONLY)
            os.dup2(null, 0)
            os.close(null)
            STDIN_DATA.append(data)
        data = STDIN_DATA[0]
    else:
        with open(where, "rb") as f:
            data = f.read(65537)
    if len(data) > 65536:
        raise ValueError("more than 64 KB")
    vals = {}
    for line in data.decode("utf-8").splitlines():
        line = line.strip()
        if line and not line.startswith("#"):
            k, eq, v = line.partition("=")
            if eq:
                vals[k.strip()] = v
    return vals
