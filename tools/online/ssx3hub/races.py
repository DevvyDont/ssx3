"""The races: a race's descriptor, its server process from launch to exit, the standings read from its log, and the
results sent to its riders (Race, start_race).
"""
import collections
import os
import re
import secrets
import subprocess
import sys
import threading
import time

from . import (
    achievement_live, achievement_store, core, courses, gear, levels, lobbies, parties, ranked_queue, ranked_rating,
    records, replays, server_exe, social, tokens, trackpacks, trackvote)


# ---- who a race holds (docs/online/HUB.md section 43) ----
# One rule for the hub and the race server: the server's is pc/net/format.cpp's kLineups (PcNetFormatCheck), this its
# twin, the same rows in the same order (the self-test reads format.cpp's table, when the fork's source is beside this
# file, and compares). Per format (a lobby's rules' "format"; "" a Race, Free Ride or a Marathon run): the humans
# (fewest, most), whether AI riders may fill the other slots, and Quick Match's own fewest (where Quick Match needs
# more than a lobby may start with: round MF, two humans for every format; a lobby's Race or Jam starts alone). Free
# Ride and a Marathon run are humans only by their events' rules (Race: the AI fill is a Race's alone), as on the
# server. A lobby's start is refused, in the player's words (lineup_problem), when this table would refuse it, so a
# race server never starts for a line-up it rejects; descriptor_problem checks the descriptor against the same rows.
LINEUPS = {
    #  format      fewest  most  AI     Quick Match's fewest
    "":         (1,      6,    True,  2),       # a Race (AI riders or none), Free Ride, a Marathon run
    "jam":      (1,      6,    False, 2),       # ghosts, each rider's own clock: a Jam of one is a solo run (SJ)
    "showoff":  (2,      2,    False, 2),       # the 1v1
}
LINEUP_NAMES = {"": "An event", "jam": "Jam", "showoff": "Showoff"}


def lineups():
    """LINEUPS as this hub's race server takes them: a server before round SJ (its exe has OLD_JAM_REFUSAL) takes a
    Jam of 2-6 humans only (server_keys reads its exe)."""
    if server_exe.server_keys().get("jam_two"):
        return dict(LINEUPS, jam=(2,) + LINEUPS["jam"][1:])
    return LINEUPS


def lineup_problem(fmt, humans, ai=0):
    """Round SJ: why a race of format FMT ("" / jam / showoff) cannot start with HUMANS humans and AI AI riders, in
    the player's words ("Showoff is a 1v1: exactly 2 riders."), or None when it can."""
    fewest, most, ai_ok, _ = lineups().get(fmt or "", LINEUPS[""])
    if fewest <= humans <= most and (ai_ok or not ai):
        return None
    if fmt == "showoff":
        return f"Showoff is a 1v1: exactly {fewest} riders."
    if fewest <= humans <= most:
        return f"{LINEUP_NAMES.get(fmt, fmt)} has no AI riders."
    return f"{LINEUP_NAMES.get(fmt, fmt)} takes {fewest}-{most} riders" + \
        (" on this game server." if lineups() is not LINEUPS else ".")


def refusal_words(why):
    """Round SJ: a race server's refusal of its descriptor (its log's words, PcNetFormatCheck's and the others') in
    the player's words, for race.results' `reason` (the game's "Race did not start" popup)."""
    m = re.search(r"format (\w+) takes (?:exactly )?(\d+)(?:-(\d+))? humans", why or "")
    if m and m.group(1) == "showoff":
        return "The game server can't run this event: Showoff is a 1v1, exactly 2 riders."
    if m:
        lo, hi = m.group(2), m.group(3) or m.group(2)
        return f"The game server can't run this event: {LINEUP_NAMES.get(m.group(1), m.group(1))} needs {lo}-{hi} " \
            "riders there."
    if re.search(r"format showoff is a 1v1", why or ""):          # (a race server before round SJ)
        return "The game server can't run this event: Showoff is a 1v1, exactly 2 riders."
    return "The game server can't run this event with these settings."


def descriptor_lineup_problem(d):
    """Round SJ: PcNetFormatCheck's line-up (kLineups' row: lineups()) on a descriptor's keys D, in the server's
    words, or None."""
    try:
        h, ai, mission, riders = (int(d.get(k, "0")) for k in ("humans", "ai", "mission", "riders"))
    except ValueError:
        return "bad numbers"
    fmt = (d.get("format") or "none").split()[0]
    fmt = "" if fmt == "none" else fmt
    if fmt not in LINEUPS:
        return f"format {fmt}: not a format"
    fewest, most, ai_ok, _ = lineups()[fmt]
    fr = d.get("freeride", "0").strip() == "1"
    if fewest <= h <= most and (ai_ok or not (ai or mission or fr)):
        return None
    span = f"exactly {fewest}" if fewest == most else f"{fewest}-{most}"
    return f"format {fmt or 'none'} takes {span} humans{'' if ai_ok else ' and no AI'} (humans {h}, ai {ai}, " \
        f"mission {mission}, riders {riders}{', freeride 1' if fr else ''})"


def descriptor_problem(text):
    """Round HL2: the race server's own check (pc/net/format.cpp PcNetCourseCheck), on a descriptor's text: a path-2
    or free ride descriptor's mode and event are one event's, and its location is a course of that event. Round MR:
    a path-0 peak event (6-11) is a Marathon run (pc/net/marathon.cpp PcNetMarathonCheck): its peak's mode and start,
    humans only, one heat. Round SJ: then the format's line-up (PcNetFormatCheck: descriptor_lineup_problem)."""
    d = dict(line.split(" ", 1) for line in text.splitlines() if " " in line)
    return descriptor_course_problem(d) or descriptor_lineup_problem(d)


def descriptor_course_problem(d):
    """descriptor_problem's course and Marathon checks (rounds HL2, MR) on a descriptor's keys D."""
    try:
        loc, path, mode, event = (int(d.get(k, "-1")) for k in ("location", "path", "mode", "event"))
    except ValueError:
        return "bad numbers"
    if path == 0 and 6 <= event <= 11:
        run = "peakrace" if event <= 8 else "peakjam"
        peak = (event - 6) % 3
        if (mode, loc) != (courses.EVENT_CODES[run][0], courses.BACKCOUNTRY[peak]):
            return f"event {event} is mode {courses.EVENT_CODES[run][0]}'s Marathon run from {courses.BACKCOUNTRY[peak]}"
        if d.get("ai", "0").strip() != "0" or d.get("heats", "1").strip() != "1" or d.get("freeride") == "1":
            return "a Marathon run is humans only, one heat, no free ride"
        return None
    if path != 2 and d.get("freeride") != "1":
        return None
    name = next((e for e, codes in courses.EVENT_CODES.items() if codes == (mode, event)), None)
    if name is None:
        return f"mode {mode} and event {event} are not one event's"
    if name in courses.MARATHON:
        return "a Marathon run is on path 0"            # round MR
    if loc != 22 and name not in courses.course_events(loc) and not (name == "freeride" and 17 <= loc <= 21):
        return f"location {loc} is not a {courses.EVENT_NAMES[name]} course"
    return None


VOTE_BACK_CAP = 75.0       # round URC2: a Race Again vote ends this long after its race at most (the podium's 40 s
                           # cap, the results' 30 s time-out, the return), however late a human comes back


def live_races():
    return [r for r in core.S.races.values()
            if r.state in ("allocating", "loading", "racing") or (r.proc is not None and r.proc.poll() is None)]


def at_cap():
    """--max-races: every race server busy. Round TV1: a match voting holds its slot from the vote's start (so a vote
    never ends in "Waiting for a server")."""
    return core.S.max_races > 0 and len(live_races()) + len(core.S.pending) >= core.S.max_races


# ---- races ---------------------------------------------------------------------------------------------------------

RACE_MINUTES = 12.0     # a race server's limit per heat (--race-minutes)
GONE_S = 60.0           # a Free Ride every rider has left ends after this long (the time to rejoin it)
CALLED_OFF_EXIT = 5     # round H6: the race server's exit when its load cap calls the race off (pc/net kExitCalledOff)
MATCH_FOUND_S = 5.0                     # Match Found's "loading in 5" (round R2's loopback self-test shortens it)
# Round TV2p (TRACKVOTE.md 15): Match found's "Loading in N" ends when race.ready goes. race.ready needs the race server
# listening, and it boots the game and loads the course first (about 6 s on a desktop, more on the box), so the
# countdown's length is the longer of found_s (the reveal, Match found's least) and this hub's estimate of a server's
# start, and race.ready waits for that deadline when the server is up sooner. A server slower than the estimate: the
# client says "Starting server" past the countdown until race.ready comes.
SERVER_UP = collections.deque(maxlen=5)   # the last race servers' starts, launch to listening (s; a relaunch not kept)
SERVER_UP_MARGIN = 0.25                 # added to their median (the poll's step and a little spread)
SERVER_UP_MAX = 30.0                    # the estimate's cap (s)

# ---- the lines of a race server's log the results are read from ----
HEAT_RE = re.compile(r"\[match\] heat (\d+) of (\d+) over at race tick (\d+): (.*)")
HEAT_ROW_RE = re.compile(r"(\d+): place (\d+), (time|score) (-?\d+), dnf (\d)")
# Round DR2 (MODES_ONLINE.md 31): "ran out of time": the finish clock ended the event with the slot's rider out (a DNF).
CROSS_RE = re.compile(r"slot (\d+) (?:crossed the finish line|ran out of time) at race tick (\d+) "
                      r"\((the bot|the player) driving")
# ... and what each rider home rode, on its finish's own line: (slot, race tick, who, the bot's ticks, kind, value)
FINISH_RE = re.compile(r"slot (\d+) crossed the finish line at race tick (\d+) \((the bot|the player) driving; the bot "
                       r"drove (\d+) ticks\); (time|score) (\d+)\r?\n")     # (a whole line: the server may die in one)
COMPUTER_RE = re.compile(r"computer (\d+) crossed the finish line at race tick (\d+); time (\d+)\r?\n")
# a server with the finish clock (server_exe.FINISH_CLOCK_MARK) ends a Race this long after GO at the latest
# (pc/net/race.cpp PcRaceFinishClockEnv)
RACE_CLOCK_MINUTES = 903 / 60.0
# round DR1 (MODES_ONLINE.md section 30): the event ended without a rider whose player is gone (pc/net/netgame.cpp): no
# crossing; its standings time is the game's estimate, so the slot's result is the bot's (AUTO), never the player's
OUT_RE = re.compile(r"slot (\d+) is out at race tick (\d+): its player is gone")
# round SR1 (MODES_ONLINE.md section 28): a solo event's restart (pc/net/match.cpp): the run starts again at R + 2
RESTART_RE = re.compile(r"\[match\] restart (\d+) at race tick (\d+):")
RESTART_MINUTES_CAP = 180               # round SR1: a restarted race server's most minutes (grows per restart)
BUILD_LINE_RE = re.compile(r"^\[build\] (.*?), build id (\S+)", re.M)
INPUTLOG_NAME = "inputs.ssx3il"         # round L4: the race server's input log in its runs/ folder (pc/net/inputlog.h)
NO_SHOW_RE = re.compile(r"\[net\] server: slot (\d+): no player at the go, a no-show")


def server_up_estimate():
    """The next race server's start (s, launch to listening): the median of SERVER_UP's starts plus SERVER_UP_MARGIN
    (at most SERVER_UP_MAX); none yet: --server-up (0: none known: found_s alone, as before round TV2p)."""
    if not SERVER_UP:
        return max(0.0, min(SERVER_UP_MAX, float(getattr(core.ARGS, "server_up", 0.0) or 0.0)))
    s, n = sorted(SERVER_UP), len(SERVER_UP)
    med = s[n // 2] if n % 2 else 0.5 * (s[n // 2 - 1] + s[n // 2])
    return min(SERVER_UP_MAX, med + SERVER_UP_MARGIN)


def server_up_note(secs):
    """A race server listened SECS after its launch: the estimate's sample."""
    SERVER_UP.append(max(0.0, float(secs)))


class Race:
    """One race: its server process, its riders (humans first), and what happens after it."""

    def __init__(self, humans, track, lobby, rules=None, ranked="", duos=(), rid=None, spectators=()):
        if rid is None:
            self.id = core.S.next_race
            core.S.next_race += 1
        else:
            self.id = rid                       # round TV1: the id its vote reserved (match.found's, the vote's)
        self.humans, self.track, self.lobby = humans, track, lobby
        # round SV2 (SPECTATORS.md 4.2): the lobby's spectators (a join while it runs adds one: watch_late); never in
        # humans, so never in the descriptor, the standings, records, ratings, XP, history or the replay's riders
        self.spectators = list(spectators)
        self.spect_tokens = {}                  # account id -> its spectator connect token (Watch again sends it again)
        # round TV1 (TRACKVOTE.md 4, 7): a voted match (its humans all run the vote's screens): Match found's time
        # before race.ready is the reveal's (REVEAL_S, the server starting meanwhile), its match.found carries the
        # decided vote, and it ends in its match lobby (no Race Again)
        self.found_s, self.trackvote, self.vote_info = MATCH_FOUND_S, False, None
        self.starts_at = None                   # round TV2p: race.ready's deadline (monotonic; start_race)
        self.launched_at = self.up_s = None     # round TV2p: the server's launch (monotonic), its start (s)
        self.countdown_s = 0.0                  # round TV2p: Match found's countdown when it was set (s)
        self.chars = lobbies.assign(humans)
        self.ai = 6 - len(humans) if not lobby or lobby.settings.get("empty_slots", 0) == 0 else 0
        # round OL1b: the rules (the lobby's, or Quick Match's defaults; --showoff's track carries its format)
        self.event = courses.track_event(track)
        self.rules = courses.rules_fit(rules if rules is not None
                                       else courses.rules_default(self.event, track.get("format") or "jam",
                                                                  track), self.event, track)
        if not self.rules.get("ai", 1):
            self.ai = 0                         # round PM (fork issue #49): the lobby's AI riders off
        if self.event != "race":
            self.ai = 0                         # round OM1a / OL1b: trick events and Free Ride are humans only (D1)
        self.ended = False                      # round OL1b: the host ended the match (outcome "ended")
        self.refusal = ""                       # round SJ: the race server's refusal, in the player's words
        self.seed = secrets.randbits(31) | 1
        self.ai_chars = lobbies.assign_ai(self.chars, self.ai, self.seed)  # round HL (fork issue #9): all different
        self.wire_id = secrets.randbits(31) + 1      # the token's race id (SSX3_NET_RACE_ID)
        if core.ARGS.race_hi is None:
            core.S.port += 1
            self.port = core.ARGS.race_lo + core.S.port % 100
        else:                                   # round AH: --race-ports A-B: the first port no live race holds
            used = {r.port for r in live_races()}
            self.port = next((p for p in range(core.ARGS.race_lo, core.ARGS.race_hi + 1) if p not in used),
                             core.ARGS.race_lo)
        self.server = f"{core.ARGS.race_addr}:{self.port}"  # round XH1: the race address (round AH: --race-addr)
        self.bind = f"{core.ARGS.race_bind}:{self.port}"  # round AH: what the server binds (--race-bind)
        # round AH: the alpha keeps its runs (14 days, a timer deletes them): a hub restart's race ids start again, so
        # the folder ends in its start time (raceN_PORT_YYYYmmdd-HHMMSS: tools that look for runs/race*/ still do)
        stamp = time.strftime("_%Y%m%d-%H%M%S") if core.ARGS.alpha else ""
        self.dir = os.path.join(core.ARGS.runs, f"race{self.id}_{self.port}{stamp}")
        # round LB1 (fork issue #20): the race's key in the records (its run folder's name; outside the alpha, whose
        # folders have no time, with the start time too), its board (or why none) and what went in so far
        self.run_key = os.path.basename(self.dir) + ("" if stamp else time.strftime("_%Y%m%d-%H%M%S"))
        self.board, self.board_why = records.board_of(self)
        self.heats_done, self.recorded, self.in_records = set(), set(), False
        self.keep_runs = set()                  # round L4: its runs that entered a top 10 (their input log is kept)
        self.replay = None                      # round RP2: its replay's code (race.results' `replay`)
        self.key = os.urandom(32)
        self.started = time.time()              # round LB2: the internal API's live races
        self.state = "allocating"
        self.results = None
        self.votes = set()
        self.vote_open = False
        self.vote_ends = 0
        self.proc = None
        self.told_exit = False                  # round N10: the stub told the server to exit (--race-minutes)
        self.tokens = {}                        # slot -> the connect token sent (a Rejoin sends it again)
        # round R2 (RANKED.md 3.6, 4): a ranked match's ladder ("": unranked), its season, the descriptor's minimum
        # humans, the slots the race server logged as no-shows, each human's search start (a call-off re-queues)
        # round UR (RANKED.md 19): RANKED is the ranked queue's ladder only (--ranked-queue); every match of 2 or more
        # humans counts toward its event's ladder (rated_ladder: Quick Match, lobbies, heats, a Marathon), and its
        # descriptor says min_humans 1 so the race server logs its no-shows (never rated; nobody there: called off)
        ranked = ranked_rating.LADDER_ALIAS.get(ranked, ranked)
        self.ranked = ranked if ranked in ranked_rating.LADDERS else ""
        self.ladder = self.ranked or (ranked_rating.rated_ladder(self.event, self.board_why) if len(humans) >= 2
                                      else "")
        self.season = (ranked_rating.RM.season or "") if self.ladder else None
        self.duos = [tuple(d) for d in duos] if self.ranked == "race" else []    # [(account id, account id)]
        self.min_humans = (ranked_queue.RANKED_DUO_MIN if self.duos
                           else ranked_rating.RANKED_MIN_HUMANS[self.ranked]) if self.ranked else \
            1 if self.ladder else 0
        self.no_shows, self.joined = set(), {}

    def limit_minutes(self):
        """How long this race server may run before the stub tells it to exit: --race-minutes (12) per heat, and
        longer for the events whose own clock runs past it: a Marathon run (its clock, MARATHON_CLOCK: round MH, per
        run) and a Free Ride session (its timer; no timer: 3 hours, the host ends it), each with 10 min for the
        loading, the results and slow riders. Round DR2: a Race on a server that ends it itself (its finish clock: at
        15:03 after GO at the latest, each heat) has those minutes and 5 for the loading and the results, so this limit
        only ends a server that hangs; --race-minutes, when given, stays every race's."""
        heats = max(1, int(self.rules.get("heats", 1) or 1))
        base = (core.ARGS.race_minutes or RACE_MINUTES) * heats
        if self.event == "race" and not core.ARGS.race_minutes and server_exe.server_keys().get("finish_clock"):
            base = RACE_CLOCK_MINUTES * heats + 5.0
        if self.event in courses.MARATHON:
            return max(base, courses.MARATHON_CLOCK.get((self.event, int(self.track.get("location", 0))), 60) + 10.0)
        if self.event == "freeride":
            session = int(self.rules.get("session", 0) or 0)
            return max(base, session / 60.0 + 10.0 if session > 0 else 180.0)
        return base

    def starts_in_ms(self):
        """Round TV2p: match.found's starts_in_ms: the time left to race.ready's deadline (0 once it passed; before
        start_race set one: found_s)."""
        if self.starts_at is None:
            return int(self.found_s * 1000)
        return max(0, int(round((self.starts_at - time.monotonic()) * 1000)))

    def match_json(self, viewer=None):
        """match.found's object (VIEWER: a spectator's own says `spectate`). Round SV2: `spectators`, how many watch."""
        riders = [lobbies.member_json(a, i + 1, c) for i, (a, c) in enumerate(zip(self.humans, self.chars))]
        if self.ladder:                         # round R3: each human's rank in a rated match's line-up (UR: all)
            for row, a in zip(riders, self.humans):
                r = ranked_queue.ranked_rank_short(a, self.ladder) or {}
                pl = r.get("placement") or {}
                row["rank"] = r.get("label") or (f"Placement {pl['played']}/{pl['of']}" if pl else "")
        riders += [lobbies.ai_json(c) for c in self.ai_chars]
        # round LS: the race server's region as /v1/status names it (the alpha's --region); the ping is the client's
        # to measure (its loading screen shows the race connection's)
        region = core.ARGS.region if core.ARGS is not None and core.ARGS.alpha else "Local (stub)"
        out = {"id": self.id, "from_lobby": self.lobby is not None, "track": self.track, "server": region,
               "ping_ms": 1, "starts_in_ms": self.starts_in_ms(), "riders": riders}
        if self.trackvote:                      # round TV1 (HUB.md 63): the match lobby after it; the vote decided
            out["matchmade"] = True
            out["format"] = self.rules.get("format") or "race"
            if self.vote_info is not None:
                out["vote"] = self.vote_info
        if self.ranked:
            out["ranked"] = self.ranked         # round R3: the ranked queue's match (Match found's words)
        if self.ladder:
            out["ladder"] = self.ladder         # round UR (19.1): the ladder it counts toward (the rank chips')
        if self.spectators:
            out["spectators"] = len(self.spectators)
        if viewer is not None and viewer in self.spectators:
            out["spectate"] = True
        return out

    def descriptor(self):
        h, n = len(self.humans), len(self.humans) + self.ai
        mode, event = courses.event_codes(self.event, int(self.track.get("location", 0)))
        if core.ARGS is not None and core.ARGS.test_force_event:  # round HL2: tests only: another event's codes
            mode, event = courses.EVENT_CODES[core.ARGS.test_force_event]
        # Free Ride is the career path's (MODES_ONLINE.md 1.3, 8.1); round MR: a Marathon run too (the peak runs').
        # Round TO: a Track Packs track is location 22 on path 2 in every event (round TN's descriptor, its Free Ride
        # too), with its track line
        row = trackpacks.pack_row(self.track)
        path = 2 if row is not None else 0 if self.event == "freeride" or self.event in courses.MARATHON else 2
        loc = 22 if row is not None else self.track.get("location", 0)
        lines = ["ssx3race 1", f"location {loc}", f"path {path}", f"mode {mode}",
                 f"event {event}", "difficulty 0", "race_time 0", "bam 1", f"humans {h}", "mission 0", f"ai {self.ai}",
                 f"riders {n}", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5", f"seed 0x{self.seed:08x}", "intro 1",
                 "rider_streams 1", "stats_max 1"]
        # round OL1b: the rules' lines; the ones this race server does not take yet are held back (logged)
        keys, held = server_exe.server_keys(), []
        rl = courses.rules_lines(self.rules, self.event)
        if self.lobby is not None and self.lobby.host in self.humans:
            rl.append(f"host {self.humans.index(self.lobby.host)}")     # round OL1a: the host's slot (its End match)
        for line in rl:
            k = line.split()[0]
            if (k in ("heats", "heat_score", "race_score", "contact", "host") and not keys["ol1a"]) \
                    or (line == "format jam" and not keys["jam"]):
                held.append(line)
            else:
                lines.append(line)
        if held:
            core.log(f"race {self.id}: held back from the descriptor (this race server does not take them yet): "
                     f"{'; '.join(held)}")
        lines += self.dropin_lines(row, mode)
        if self.min_humans and server_exe.server_keys().get("min_humans"):
            lines.append(f"min_humans {self.min_humans}")   # round R2: fewer at the go, the server calls it off
        if row is not None:                     # round TO: the track line (SESSION.md 38): every machine checks it
            lines.append(
                f"track {row['game']} {row['engine']} {trackpacks.PACK_WORLDS.get(self.event, 'race')} {row['hash']}")
        for s in range(6):                      # loopback_race.sh's slot lines: humans' characters and names
            human = s < h                       # round HL (fork issue #9): the AI riders' characters too
            ch = self.chars[s] if human else self.ai_chars[s - h] if s < n else 4
            fl = 2 | (s & 1) if human else 2
            name = self.humans[s].name.encode("ascii", "replace")[:12] if human else b""
            cheat = gear.ctm_cheat(self.humans[s], ch) if human else 0  # round K7: the online career's (--ctm)
            lines.append(f"slot {s} ctrl {1 if s == 1 else 0} char {ch} cheat {cheat} map 0 flags 0x0{fl} camera 0 "
                         f"aux 0 name {name.hex().ljust(24, '0')}")
        for s in range(h):                      # round N8: each human's look of the rider assigned (the lobby's)
            acc, ch = self.humans[s], self.chars[s]
            k = acc.riders.index(ch) if ch in acc.riders else -1
            looks = gear.looks_forward(acc)     # round K7: only what the online career owns (--ctm)
            look = looks[k] if 0 <= k < len(looks or []) else []
            if look:
                lines.append(f"look {s} " + " ".join(str(i) for i in look[:gear.LOOK_MAX]))
        lines += self.uber_lines()
        return "\n".join(lines) + "\n"

    def dropin_lines(self, row, mode):
        """Round HB3 (fork issue #82; MODES_ONLINE.md 16.6): the drop-in start, "dropin 1", for a Race (mode 0) on the
        backcountry (an SSX 3 track at 14-16; ROW: its Track Packs row, None), and only when every machine rides it
        alike: the race server's drop-in is HB3's (its exe's DROPIN_MARK: 0.8.1's had another, a build before 0.8.1
        none and refuses the key) and every human's client is the race server's build (its X-SSX3-Build among the exe's
        build ids; the server refuses another build's CONNECT too). An HTTP-only test human (hub_bots.py's "bot")
        leaves it out. The game itself takes it in the first heat with the helicopter's opening only.
        Round HB4 (0.8.3): "dropin 2" when the race server is of round HB4 (its exe's DROPIN_HEATS_MARK; a build before
        refuses the value): the Race's every heat drops in, and a Marathon run (Peak 1, Peak 2, All Peak: its Race, Jam
        or Showoff) gets it too, never with "dropin 1" (an HB3 server's Marathon keeps its own start).
        Round DT (0.9.2, fork issue #102): "dropin 3" for the backcountry's trick event (bcjam: the Backcountry Jam and
        Showoff, game mode 6) when the race server is of round DT (its exe's DROPIN_TRICK_MARK; a build before refuses
        the value) and every human's client is its build: every heat drops in; else its own start, as before. The Race
        and the Marathon keep "dropin 2"."""
        marathon, trick = self.event in courses.MARATHON, self.event == "bcjam" and mode == 6
        if (self.event != "race" or mode != 0) and not marathon and not trick \
                or row is not None or int(self.track.get("location", -1)) not in courses.BACKCOUNTRY:
            return []
        keys = server_exe.server_keys()
        others = [a.build for a in self.humans if a.build not in keys.get("builds", ())]
        if not self.humans:
            return []
        if trick:
            if keys.get("dropin_trick") and not others:
                return ["dropin 3"]
            core.log(f"race {self.id}: the trick event's own start (no drop-in): "
                     + (f"a client of another build than the race server's: {', '.join(sorted(set(others)))[:120]}"
                        if others else "the race server's exe has no drop-in of round DT"))
            return []
        heats = bool(keys.get("dropin_heats"))
        if not (heats or (keys.get("dropin") and not marathon)) or others:
            core.log(f"race {self.id}: the {'Marathon run' if marathon else 'gate'}'s own start (no drop-in): "
                     + (f"a client of another build than the race server's: {', '.join(sorted(set(others)))[:120]}"
                        if others else "the race server's exe has no drop-in of round HB4" if marathon
                        else "the race server's exe has no drop-in of round HB3"))
            return []
        return ["dropin 2" if heats else "dropin 1"]

    def uber_lines(self):
        """Round DS (SESSION.md section 37): each human's career uber tricks of the rider assigned ("ubers <slot> v x
        6"), so every machine rides the player's own choice; none (every machine on the defaults) unless the race
        server takes the lines and every human's client sent its ubers (a client before round DS refuses the key)."""
        if not server_exe.server_keys().get("ubers") or any(acc.ubers is None for acc in self.humans):
            return []
        lines = []
        for s, (acc, ch) in enumerate(zip(self.humans, self.chars)):
            k = acc.riders.index(ch) if ch in acc.riders else -1
            u = acc.ubers[k] if 0 <= k < len(acc.ubers) else []
            if gear.uber_ok(u) and u and gear.ubers_owned(gear.ctm_owned(acc), ch, u):  # round K7: owned online (--ctm)
                lines.append(f"ubers {s} " + " ".join(str(v) for v in u))
        return lines

    def start(self):
        os.makedirs(os.path.join(self.dir, "server"), exist_ok=True)
        with open(os.path.join(self.dir, "race.txt"), "w", newline="\n") as f:
            f.write(self.descriptor())
        with open(os.path.join(self.dir, "test.key"), "w") as f:
            f.write(self.key.hex() + "\n")
        env = dict(os.environ)
        env.update({"SSX3_SERVER": self.bind, "SSX3_RACE": os.path.join(self.dir, "race.txt"),
                    "SSX3_DEDICATED": "1", "SSX3_NET_KEY_FILE": os.path.join(self.dir, "test.key"),
                    "SSX3_NET_RACE_ID": str(self.wire_id), "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null",
                    "SSX3_GFX": "null", "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0", "SSX3_NET_LOG": "1800",
                    "SSX3_CTL": os.path.join(self.dir, "server.ctl"),
                    "SSX3_SAVE_DIR": os.path.join(self.dir, "server"),
                    "SSX3_SETTINGS": os.path.join(self.dir, "server", "settings.ini"),
                    "SSX3_CRASH_DIR": self.dir, "SSX3_NET_LOAD_WAIT": str(core.ARGS.load_wait),
                    # round L4: the race's input log in its folder (the hub keeps a top-10 run's), and the epoch
                    "SSX3_NET_INPUT_LOG": os.path.join(self.dir, INPUTLOG_NAME),
                    "SSX3_NET_EPOCH": records.RECORDS.epoch if records.RECORDS is not None else "-"})
        # round XH1: nor a client's scripts, which a stub started from a test client's environment inherits (a pad
        # script's START paused the race server: it stopped sending, and its riders' clients gave up)
        for k in ("SSX3_CONNECT", "SSX3_NET_TOKEN", "SSX3_NET_SLOT", "SSX3_RACE_EXIT", "SSX3_NET_PAD",
                  "SSX3_PAD_SCRIPT", "SSX3_TEXT_SCRIPT", "SSX3_HUB_TEST", "SSX3_RACE_RESULTS", "SSX3_ONLINE",
                  "SSX3_ONLINE_HUB", "SSX3_ONLINE_SERVICE", "SSX3_ONLINE_NAME", "SSX3_FRAME_DIR", "SSX3_FRAME_RANGES",
                  "SSX3_NET_REPLAY"):
            env.pop(k, None)
        if self.bind != self.server:            # round AH: the address tokens name (the public one)
            env["SSX3_NET_PUBLIC"] = self.server
        for k in [k for k in env if k.startswith("DISCORD_")]:     # round AH: Discord's values never reach a race
            env.pop(k)
        for kv in core.ARGS.server_env:
            k, _, v = kv.partition("=")
            env[k] = v
        row = trackpacks.pack_row(self.track)   # round TO: a Track Packs race mounts its pack's folder (only that)
        self.pack_dir = row["dir"] if row is not None else ""
        if self.pack_dir:
            env["SSX3_MOUNTS"] = self.pack_dir
        self.env = env
        self.log_path = os.path.join(self.dir, "server.log")
        self.launched_at = time.monotonic()     # round TV2p: its start's sample (run: launch to listening)
        self.launch()
        core.log(
            f"race {self.id}: server pid {self.proc.pid} on {self.server}, {len(self.humans)} human(s) + {self.ai} AI, "
            f"seed {self.seed:#x}, {self.track['title']}; log {self.log_path}"
            + ("; sandboxed (its ruleset: its log's first line)" if core.ARGS.sandbox else ""))
        threading.Thread(target=self.run, daemon=True).start()

    def launch(self):
        """Starts the race server on race.txt (its control file empty). Round P12 (ALPHA.md P12): with --sandbox,
        through the launcher (tools/online/race_sandbox.py), which execs it in place (the same pid) under a Landlock
        ruleset: read the release and the disc's folder, read-write only this race's folder and /tmp."""
        open(self.env["SSX3_CTL"], "w").close()
        argv = [core.ARGS.exe]
        if core.ARGS.sandbox:
            ro = [os.path.dirname(os.path.abspath(self.env["SSX3_ISO"]))] if self.env.get("SSX3_ISO") else []
            ro += [self.pack_dir] if getattr(self, "pack_dir", "") else []      # round TO: its pack, read only
            argv = [sys.executable, "-I", core.ARGS.sandbox, "--race", self.dir] \
                + [x for p in ro + core.ARGS.sandbox_ro for x in ("--ro", p)] \
                + (["--optional"] if core.ARGS.sandbox_optional else []) + ["--", core.ARGS.exe]
        with open(self.log_path, "wb") as err:  # (the child keeps its own handle)
            self.proc = subprocess.Popen(argv, env=self.env, stdout=subprocess.DEVNULL, stderr=err,
                                         stdin=subprocess.DEVNULL, cwd=os.path.dirname(core.ARGS.exe))

    def refused_rules(self):
        """Round OL1b: a server that refused one of round OL1a's rules keys (the parser's "unknown key"): those keys
        are held back from now on and the descriptor is written again. @return 1 when it should be started again"""
        m = re.search(r'unknown key "(\w+)"', self.log_text())
        if not m or m.group(1) not in ("heats", "heat_score", "race_score",
                                       "contact") or not server_exe.SERVER_KEYS.get("ol1a"):
            return False
        server_exe.SERVER_KEYS["ol1a"] = False
        core.log(f"race {self.id}: the race server does not take {m.group(1)!r} (before round OL1a): held back, again")
        with open(os.path.join(self.dir, "race.txt"), "w", newline="\n") as f:
            f.write(self.descriptor())
        return True

    def wait_listening(self, timeout):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if self.proc.poll() is not None:
                return False
            try:
                with open(self.log_path, "rb") as f:
                    if b"[net] server: listening on" in f.read():
                        return True
            except OSError:
                pass
            time.sleep(0.1)                     # (round TV2p: 0.1 s, the start's sample)
        return False

    def run(self):
        t0 = time.monotonic()                   # (round PT: this process's time-outs on the monotonic clock)
        with core.LOCK:
            self.state = "loading"
            self.found_all()
        up = self.wait_listening(90)
        if up:                                  # round TV2p: the next countdowns' estimate (a relaunch not kept)
            self.up_s = time.monotonic() - self.launched_at
            with core.LOCK:
                server_up_note(self.up_s)
        elif self.proc.poll() is not None and self.refused_rules():
            self.launch()                       # round OL1b: once more without the keys it refused
            up = self.wait_listening(90)
        # Match found's countdown (TV1: the reveal; round TV2p: the server's estimated start): race.ready no sooner
        deadline = self.starts_at if self.starts_at is not None else t0 + self.found_s
        time.sleep(max(0.0, deadline - time.monotonic()))
        with core.LOCK:
            if not up:
                m = re.search(r"SSX3_RACE: [^\n]*?race\.txt: ([^\n]*)", self.log_text())   # round HL2: refused
                if m:
                    core.log(f"race {self.id}: the race server refused the descriptor: {m.group(1).strip()}")
                    self.refusal = refusal_words(m.group(1))     # round SJ: race.results' reason (the popup's)
                m = re.search(r"\[sandbox\] refused[^\n]*", self.log_text())     # round P12: no Landlock
                if m:
                    core.log(f"race {self.id}: {m.group(0).strip()}")
                core.log(f"race {self.id}: the server did not start (see {self.log_path})")
                self.finish(failed=True)
                return
            self.state = "racing"
            self.ready_all()
        self.records_start()                    # round LB1: the race's row in the records
        # the results at the race's end: the server's standings line (it exits just after; a real service gets them
        # from the server's report), else its exit; a server past --race-minutes is told to exit
        t_start = time.monotonic()
        end = t_start + self.limit_minutes() * 60
        polls, restarts, gone = 0, 0, None
        live = achievement_live.of_race(self)   # round ACLIVE: what is earned in the ride is told in it
        while self.proc.poll() is None and not self.standings() and time.monotonic() < end:
            time.sleep(0.25)
            live.read(self.log_path)
            polls += 1
            if polls % 4 == 0:
                self.record_heats()             # round LB1: each heat's runs at the heat's end
                n = len(RESTART_RE.findall(self.log_text())) if len(self.humans) == 1 else 0
                if n > restarts:                # round SR1: each restart gives the run its own time again
                    end = min(time.monotonic() + self.limit_minutes() * 60, t_start + RESTART_MINUTES_CAP * 60)
                    core.log(f"race {self.id}: restart {n}: the run starts again; the server may run "
                             f"{(end - time.monotonic()) / 60:.0f} min more")
                    restarts = n
                if self.event == "freeride":    # (nothing else ends it: no finish, and the bot would ride for hours)
                    gone = (gone or time.monotonic()) if self.all_left() else None
                    if gone is not None and time.monotonic() - gone >= GONE_S:
                        self.end_by_host("every rider has left the Free Ride")
        if self.proc.poll() is None and not self.standings():
            self.told_exit = True
            with open(os.path.join(self.dir, "server.ctl"), "w") as f:
                f.write("exit\n")
        with core.LOCK:
            self.finish()
        try:
            self.proc.wait(timeout=60)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            try:                                # reap it: a killed server left unwaited stays a zombie that
                self.proc.wait(timeout=10)      # ssx3-ops counts as a running race (2026-12-09)
            except subprocess.TimeoutExpired:
                pass
        core.log(f"race {self.id}: the server exited ({self.proc.returncode})")
        try:
            os.remove(os.path.join(self.dir, "test.key"))
        except OSError:
            pass
        self.keep_inputlog()                    # round L4: the race server's input log, once it has written it
        self.keep_replay()                      # round RP2: and the replay's copy of it

    def found_all(self):
        """match.found to every rider and (round SV2) every spectator (its own, `spectate`). Under LOCK."""
        for a in self.humans:
            core.S.push(a, "match.found", {"match": self.match_json()})
        for a in self.spectators:
            core.S.push(a, "match.found", {"match": self.match_json(a)})

    def ready_all(self):
        """race.ready to every rider (a connect token per slot) and (round SV2) every spectator (a spectator token
        each, slot 0xFF). Under LOCK."""
        for slot, a in enumerate(self.humans):
            self.tokens[slot] = tokens.issue_token(self.key, self.wire_id, [self.server], slot, a.id, 3600)
            core.S.push(a, "race.ready", {"race": self.ready_json(slot)})
        for a in self.spectators:
            core.S.push(a, "race.ready", {"race": self.spectator_json(a)})
        late = time.monotonic() - self.starts_at if self.starts_at is not None else 0.0
        core.log(f"race {self.id}: race.ready to {', '.join(a.name for a in self.humans)}"
                 + (f"; spectating: {', '.join(a.name for a in self.spectators)}" if self.spectators else "")
                 + (f" (the server up in {self.up_s:.1f} s; the countdown {self.countdown_s:.1f} s, "
                    + (f"{late:.1f} s late)" if late >= 0.3 else "on time)") if self.up_s is not None else ""))

    def all_left(self):
        """Every rider of the running event is gone (Quit, a lost line), by the server's lines."""
        return len(levels.away_lines(self.log_text())) >= len(self.humans) > 0

    def end_by_host(self, why="the host ends the match"):
        """Round OL1b: the host's End match: the race server's end command (round OL1a's: the line `end` in its
        control file, SSX3_CTL); a server that has not ended in --end-grace seconds (one before round OL1a) is told to
        exit. Either way the results say "ended" and every client comes back to the lobby. WHY: for the hub's log."""
        if self.ended or self.state not in ("loading", "racing"):
            return False
        self.ended = True
        ctl = os.path.join(self.dir, "server.ctl")
        with open(ctl, "w") as f:
            f.write(core.ARGS.end_command + "\n")
        core.log(f"race {self.id}: {why} ({core.ARGS.end_command!r} to the race server)")

        def fallback():
            time.sleep(core.ARGS.end_grace)
            if self.proc is not None and self.proc.poll() is None and self.state != "done":
                self.told_exit = True
                with open(ctl, "w") as f:
                    f.write("exit\n")
                core.log(f"race {self.id}: the server did not end in {core.ARGS.end_grace} s: told to exit")
        threading.Thread(target=fallback, daemon=True).start()
        return True

    def ready_json(self, slot):
        """race.ready's object for a human slot: the server, the slot and its connect token. Round SV2: `spectators`,
        how many watch (the loading screen's count)."""
        server = self.server if not core.ARGS.bad_race_addr else f"{core.ARGS.race_addr}:{core.ARGS.race_lo - 1}"
        return {"race_id": self.id, "slot": slot, "server": server, "token": self.tokens[slot].hex(),
                "expires_ms": 3600000, "spectators": len(self.spectators)}

    def spectator_json(self, acc):
        """Round SV2 (SPECTATORS.md 4.2): race.ready for spectator ACC: `spectate: true`, slot 0xFF and a spectator's
        connect token (flags kSecTokenSpectate: the race server takes it beyond the rider slots, at any time), the
        same token again on Watch again (the session takes its entry back by the token's id)."""
        t = self.spect_tokens.get(acc.id)
        if t is None:
            t = self.spect_tokens[acc.id] = tokens.issue_token(self.key, self.wire_id, [self.server],
                                                               tokens.SPECTATOR_SLOT, acc.id,
                                                               3600, flags=tokens.TOKEN_SPECTATE)
        server = self.server if not core.ARGS.bad_race_addr else f"{core.ARGS.race_addr}:{core.ARGS.race_lo - 1}"
        return {"race_id": self.id, "slot": tokens.SPECTATOR_SLOT, "spectate": True, "server": server, "token": t.hex(),
                "expires_ms": 3600000, "spectators": len(self.spectators)}

    def watch_late(self, acc):
        """Round SV2 (the user's decision 6): ACC came into the lobby while this event runs: a spectator of it. Before
        the race server listens it gets race.ready with the others; once the event runs, at once (the netcode loads
        the course and fast-forwards to the event: SESSION.md 8). @return 1 when it watches"""
        if self.state not in ("allocating", "loading", "racing") or acc in self.spectators or acc in self.humans:
            return False
        self.spectators.append(acc)
        acc.race = self
        if self.state != "allocating":          # (allocating: run()'s match.found takes it)
            core.S.push(acc, "match.found", {"match": self.match_json(acc)})
        if self.state == "racing":
            core.S.push(acc, "race.ready", {"race": self.spectator_json(acc)})
        core.log(f"race {self.id}: {acc.name} spectates from the {self.state} ({len(self.spectators)} spectating)")
        return True

    def rejoin(self, acc):
        """Rejoin Race: the same connect token again (the token that holds a slot takes it back: SESSION.md 11).
        Round SV2: a spectator's Watch again: its spectator token again."""
        if self.state == "racing" and acc in self.spectators:
            core.log(f"race {self.id}: {acc.name} watches again")
            core.S.push(acc, "race.ready", {"race": self.spectator_json(acc)})
            return {"race": self.spectator_json(acc)}
        if self.state != "racing" or acc not in self.humans:
            raise core.Fail(409, "not_allowed", "That event is over.")  # (round HUI, fork #85)
        slot = self.humans.index(acc)
        core.log(f"race {self.id}: {acc.name} rejoins slot {slot}")
        core.S.push(acc, "race.ready", {"race": self.ready_json(slot)})
        return {"race": self.ready_json(slot)}

    def log_text(self):
        try:
            return open(self.log_path, "rb").read().decode("ascii", "replace")
        except OSError:
            return ""

    def standings(self):
        try:
            text = open(self.log_path, "rb").read().decode("ascii", "replace")
        except OSError:
            return []
        if "standings (rider:" in text and "characters (rider: character)" not in text:
            time.sleep(0.5)                     # (the characters' line follows the standings' at once)
            try:
                text = open(self.log_path, "rb").read().decode("ascii", "replace")
            except OSError:
                pass
        chars = {}
        cm = re.search(r"characters \(rider: character\): (.*)", text)
        for part in (cm.group(1).split("; ") if cm else []):
            pm = re.match(r"(\d+): (-?\d+)", part)
            if pm:
                chars[int(pm.group(1))] = int(pm.group(2))
        places = {}
        m = re.search(r"standings \(rider: place, final score\): (.*)", text)
        for part in (m.group(1).split("; ") if m else []):
            pm = re.match(r"(\d+): place (\d+), score (\d+)( \(did not finish\))?", part)
            if pm:
                places[int(pm.group(1))] = (int(pm.group(2)), int(pm.group(3)), pm.group(4) is None)
        # round VF (fork issue #8): AUTO is the bot at the rider's finish (away at its end), not any bot ticks: a
        # rider who came back (a reconnect, Rejoin Race) and finished is its own result
        auto = {int(s): w == "the bot driving"     # (round SR1: the run's crossings, after any restart)
                for s, w in re.findall(r"slot (\d+) (?:crossed the finish line|ran out of time) at race tick \d+ "
                                       r"\(([^;]+); the bot drove \d+", levels.run_text(text)[0])}
        outs = [(int(s), int(t)) for s, t in OUT_RE.findall(levels.run_text(text)[0])]
        if outs:                                # round DR1: out in the last heat, no crossing after it
            last = {int(s): int(t) for s, t, _ in CROSS_RE.findall(levels.run_text(text)[0])}
            auto.update({s: True for s, t in outs if last.get(s, -1) < t})
        fr = re.search(r"race \d+ free ride: (.*?) at race tick (\d+); riders (\d+); finished ([0-9 ]*)", text)
        if fr is not None and not places:
            # round OF2: a Free Ride's end (the timer or the host's; round FZ: no longer every rider's finish): no
            # standings (no objective); `finished` 1: the rider crossed a finish line (finish zones on); a row
            # per rider who rode, in slot order, `free_ride` set (the lobby's last race lists them without places)
            done = fr.group(4).split()
            places = {s: (s + 1, 0, s < len(done) and done[s] == "1") for s in range(int(fr.group(3)))}
        so = self.showoff_result(text)
        mr = self.match_result(text)
        if mr is not None and not places and mr["ended_by_host"]:
            # round OL1a: the host ended the match (no standings line): the results so far, from the match line
            places = {r: (v["place"], v["total"], v["finished"] > 0) for r, v in mr["riders"].items()}
        return self.result_rows(places, chars, auto, so, mr)

    def result_rows(self, places, chars, auto, so, mr):
        """race.results' rows, by place: PLACES {slot: (place, score, finished)}, CHARS {slot: character} the server
        named, AUTO {slot: the bot had it at its end}, SO showoff_result's, MR match_result's (None: neither)."""
        out = []
        for slot, (place, score, fin) in places.items():
            human = slot < len(self.humans)
            a = self.humans[slot] if human else None
            row = {"place": place, "id": a.id if a else -1, "name": a.name if a else "AI rider",
                   "character": chars.get(slot, self.chars[slot] if human else self.ai_chars[slot - len(self.humans)]
                                          if slot - len(self.humans) < len(self.ai_chars) else -1),
                   "auto": bool(auto.get(slot)),
                   "finished": fin, "time_ms": score * 1000 // 60 if fin else -1, "slot": slot}
            if so is not None and slot in so["slots"]:
                # round OM1a: a Showoff's row: points, not a time; the score is frozen when the bot rode it in (AUTO;
                # round VF: the format's auto, away at the event's end, not bot_ticks > 0: fork issue #8)
                v = so["slots"][slot]
                row.update({"time_ms": -1, "score": v["score"], "dnf": bool(v["dnf"]), "frozen": bool(v["auto"]),
                            "bot_ticks": v["bot_ticks"], "auto": bool(auto.get(slot)) or bool(v["auto"])})
            if mr is not None and slot in mr["riders"]:
                # round OL1a: a match over heats (or ended by the host): its total and each heat's place / score / DNF
                v = mr["riders"][slot]
                row.update({"match_total": v["total"], "heats": v["heats"]})
                if mr["scoring"] != "time":
                    row["time_ms"] = -1
                # round LM (RANKED.md 21): the rider's best heat for the results' BEST HEAT column, in the board's
                # units (a race's fastest heat in ms from its 1/60 s ticks; a trick event's top score); None: no heat
                # finished
                done = [h[1] for h in v["heats"] if len(h) > 2 and not h[2]]
                timed = mr["scoring"] in ("time", "points")
                row["best_heat"] = (min(done) * 1000 // 60 if timed else max(done)) if done else None
            if self.event == "freeride":
                row.update({"time_ms": -1, "free_ride": True})      # round OF2: no place, no time, no score
            out.append(row)
        return sorted(out, key=lambda r: r["place"])

    def cut_results(self):
        """Round DR2 (MODES_ONLINE.md 31.4): the server stopped with no standings (this hub's limit, a crash) after a
        rider came home: what its own lines prove, and nothing else. A rider home has the result of its finish's line
        (FINISH_RE), placed among the riders home (a Race: with the computers home, COMPUTER_RE); after a whole heat of
        a match the standings are the heats' so far (the server's line), the stopped heat's riders home keep that run.
        A rider still out did not finish: it is in race.results, not in the records (no rating, no XP). @return None
        when no player came home (or a server before round DR2), else {rows: race.results', proven: the slots with a
        result, heats: heat_results' with the stopped one's riders home, ride: ride_lines' with theirs, mr:
        match_result's}"""
        text, first = levels.run_text(self.log_text())
        if self.event == "freeride":
            return None
        timed = self.event in records.TIME_EVENTS
        heats, ride = self.heat_results(text), levels.ride_lines(text)
        ends = [int(e) for _, _, e, _ in HEAT_RE.findall(text)]
        after = ends[-1] if ends else first - 1
        home, bots = {}, {}                     # {slot: the value, 1/60 s or points}, {slot: (tick, bot, its ticks)}
        for s, at, who, bot, kind, v in FINISH_RE.findall(text):
            if int(at) > after and int(s) < len(self.humans) and (kind == "time") == timed:
                home[int(s)], bots[int(s)] = int(v), (int(at), who == "the bot", int(bot))
        if not heats and all(b[1] for b in bots.values()):
            return None                         # (nobody home, or the bot alone)
        if timed:
            home.update({int(s): int(v) for s, at, v in COMPUTER_RE.findall(text) if int(at) > after})
        order = sorted(home, key=lambda s: (home[s] if timed else -home[s], s))
        if order:
            h = len(heats) + 1
            heats = heats + [(h, {s: {"place": k + 1, "value": home[s] * 1000 // 60 if timed else home[s], "dnf": 0,
                                      "auto": int(bots[s][1]) if s in bots else -1} for k, s in enumerate(order)})]
            ride[h] = {}
            for s, (at, bot, n) in bots.items():        # (its riding time: to its finish, less the bot's)
                n = max(0, n * 1000 // 60 - sum(x[s][1] for x in ride.values() if s in x))
                ride[h][s] = (max(0, (at - max(after, 0)) * 1000 // 60 - n), n, 0, int(bot))
        mr = self.match_result(text, so_far=True)
        whole = heats[0][1] if ends else None
        if mr is not None:
            places = {s: (v["place"], v["total"], v["finished"] > 0) for s, v in mr["riders"].items()}
        elif whole:                             # (stopped before the first heat's own line of the standings)
            places = {s: (v["place"], v["value"] * 60 // 1000 if timed else v["value"], not v["dnf"])
                      for s, v in whole.items()}
        else:
            out = [s for s in range(len(self.humans) + self.ai) if s not in home]
            places = {s: (k + 1, home.get(s, 0), s in home) for k, s in enumerate(order + out)}
        so = None if timed or mr is not None else {"slots": {
            s: {"score": v, "dnf": not fin, "auto": s in bots and bots[s][1], "bot_ticks": bots[s][2] if s in bots
                else 0} for s, (_, v, fin) in places.items()}}
        away = {int(s) for s in NO_SHOW_RE.findall(text)}
        if ends:                                # (the bot's riders: the no-shows, and who left by the last whole heat)
            away |= {s for s, v in heats[len(ends) - 1][1].items() if v["auto"] == 1}
        auto = {s: bots[s][1] if s in bots else s in away for s in places}
        rows = self.result_rows(places, {}, auto, so, mr)
        return {"rows": rows, "proven": {r["slot"] for r in rows if ends or r["slot"] in home or r["slot"] in away},
                "heats": heats, "ride": ride, "mr": mr}

    def match_result(self, text, so_far=False):
        """Round OL1a: the server's match line ("race N match: heats H, played P, scoring points|time|best|total,
        contact C, ended complete|by the host; R: place X, total T, finished F, heats p/s/d ..."), or None. SO_FAR
        (round DR2): the last "race N match so far" line instead, logged after each heat but the last."""
        ms = list(re.finditer(r"race \d+ match%s: heats (\d+), played (\d+), scoring (\w+), contact (\d), ended "
                              r"(complete|by the host|not yet)(.*)" % (" so far" if so_far else ""), text))
        if not ms:
            return None
        m = ms[-1 if so_far else 0]
        riders = {}
        for r, place, total, fin, heats in re.findall(r"; (\d+): place (\d+), total (-?\d+), finished (\d+), "
                                                      r"heats((?: -?\d+/-?\d+/\d)*)", m.group(6)):
            riders[int(r)] = {"place": int(place), "total": int(total), "finished": int(fin),
                              "heats": [[int(x) for x in h.split("/")] for h in heats.split()]}
        return {"heats": int(m.group(1)), "played": int(m.group(2)), "scoring": m.group(3),
                "contact": int(m.group(4)), "ended_by_host": m.group(5) == "by the host", "riders": riders}

    def showoff_result(self, text):
        """Round OM1a: the server's Showoff line ("race N format showoff: event E, location L, outcome win|draw, winner
        S; 0: score X, dnf D, auto A, bot_ticks B, spells N; 1: ..."), or None. Round OM1b: a Jam's line is the same
        ("format jam", up to six slots, each with its place; outcome draw: a tie for first)."""
        m = re.search(r"format (?:showoff|jam): event (\w+), location (\d+), outcome (\w+), winner (-?\d+)(.*)", text)
        if not m:
            return None
        slots = {int(k): {"score": int(sc), "dnf": int(d), "auto": int(au), "bot_ticks": int(b)}
                 for k, sc, d, au, b in re.findall(r"; (\d+): score (-?\d+), dnf (\d), auto (\d), bot_ticks (\d+)",
                                                   m.group(5))}
        return {"event": m.group(1), "location": int(m.group(2)), "outcome": m.group(3), "winner": int(m.group(4)),
                "slots": slots}

    def crash_report(self, code):
        """Round N10: a server that died on its own (no standings, an exit code other than 0 and the load cap's): the
        exit code, its crash line and where its crash report is (the host's [crash] lines in server.log; on Windows
        the .crash-*.txt and minidump that SSX3_CRASH_DIR puts in the race's folder: game memory, never shared)."""
        exe = f"0x{code & 0xFFFFFFFF:08X}" if code is not None and code > 255 else str(code)
        what = ""
        try:
            text = open(self.log_path, "rb").read().decode("ascii", "replace")
            m = re.search(r"^\[crash\] (exception .*)$", text, re.M)
            what = f": {m.group(1).strip()}" if m else ""
        except OSError:
            pass
        files = sorted(f for f in os.listdir(self.dir) if ".crash-" in f) if os.path.isdir(self.dir) else []
        report = ", ".join(os.path.join(self.dir, f) for f in files) or self.log_path
        core.log(f"race {self.id}: the server crashed (exit {exe}){what}; crash report: {report}")

    def finish(self, failed=False):
        """The race is over: the results to the riders, then the lobby's post-race state or the vote. Round H6: the
        results say how it ended (`outcome`): finished (standings), called_off (the server's load cap found no rider
        in the race: exit 5, no standings) or failed (the server did not start, or ended with no standings). Round
        N10: crashed (the server died on its own mid-race, no standings: its crash report in the log); every human
        of the race gets the results, so each client (racing, or back in the hub) says the race ended."""
        self.state = "done"
        rows = [] if failed else self.standings()
        code = self.proc.poll() if self.proc is not None else None
        self.cut = None
        # round OL1b: the host ended it (the lobby's End match here, or the host's pause menu: the server says so)
        self.ended = self.ended or bool(re.search(r"ended by the host", self.log_text()))
        crashed = (not rows and not failed and not self.told_exit and not self.ended and code is not None
                   and code not in (0, CALLED_OFF_EXIT))
        if not rows and not failed and not self.ended:      # round DR2: the riders home keep their results
            try:
                self.cut = self.cut_results()
            except Exception as e:              # (never stops a race's end)
                core.log(f"race {self.id}: the server's lines so far: {type(e).__name__}: {e}")
            if self.cut:
                rows = self.cut["rows"]
        outcome = ("ended" if self.ended and not failed else "finished" if rows else "crashed" if crashed
                   else "called_off" if code == CALLED_OFF_EXIT and not failed else "failed")
        if crashed:
            self.crash_report(code)
        if self.cut:
            core.log(
                f"race {self.id}: no standings ({'the server crashed' if crashed else 'its time limit'}): the results "
                f"are its own lines' so far: {len(self.cut['proven'])} of {len(rows)} riders")
        core.log(f"race {self.id}: the race is over ({outcome}); standings: "
                 + (", ".join(f"{r['place']}. {r['name']}{' AUTO' if r['auto'] else ''}" for r in rows) or "none"))
        if failed:
            try:
                os.remove(os.path.join(self.dir, "test.key"))
            except OSError:
                pass
        self.results = {"race_id": self.id, "from_lobby": self.lobby is not None, "track": self.track,
                        "outcome": outcome, "riders": rows, "event": self.event, "rules": self.rules}
        if self.cut:
            self.results["cut"] = "crash" if crashed else "limit"   # round DR2: no whole event behind these results
        if self.trackvote:
            self.results["matchmade"] = True    # round TV1: its riders go on to the match lobby (lobby.updated)
        if outcome == "failed" and getattr(self, "refusal", ""):
            self.results["reason"] = self.refusal       # round SJ: why it did not start, in the player's words
        # round RP2 (REPLAYS.md 4.1, 8): the match's replay code (its log comes at the server's exit: keep_replay)
        self.replay = None if failed else replays.replay_reserve(self, outcome)
        self.results["replay"] = self.replay
        mr = self.cut["mr"] if self.cut else self.match_result(self.log_text()) if rows else None
        if mr is not None:
            # round OL1a: the match's rules and how it ended (the host's end: the results so far)
            self.results["match"] = {k: mr[k] for k in ("heats", "played", "scoring", "contact", "ended_by_host")}
        fmt = self.rules["format"]
        so = self.showoff_result(self.log_text()) if rows and fmt in ("showoff", "jam") else None
        if so is not None:
            # round OM1a: the 1v1's result, as a rating will read it: the format, the event, win or draw, the winner
            w = so["winner"]
            # (round LM: the heats' rules kept beside it: scoring best or total, heats, played)
            self.results.update({"format": fmt, "event": so["event"],
                                 "match": dict(self.results.get("match") or {}, result=so["outcome"], winner_slot=w,
                                               winner_id=self.humans[w].id if 0 <= w < len(self.humans) else -1)})
            core.log(f"race {self.id}: {fmt.capitalize()} {so['event']}: "
                     + ("a draw" if w < 0 else f"{self.humans[w].name} wins")
                     + "; " + ", ".join(f"{r['name']} {r.get('score', 0)}{' DNF' if r.get('dnf') else ''}"
                                        f"{' AUTO' if r.get('frozen') else ''}" for r in rows))
        self.record_results(rows, outcome)      # round LB1: the records, and the results' badges (L2)
        # round S2 (SOCIAL.md 4.7, 4.8): who left the race (AUTO at its end: the leader's vote doesn't take them), when
        # it ended (a party's time-out counts again from here)
        self.left_ids = {r["id"] for r in rows if r.get("auto") and 0 <= r.get("slot", -1) < len(self.humans)}
        for a in self.humans:
            a.race_done_at = time.monotonic()
        for a in self.humans:
            if a.race is self:
                core.S.push(a, "race.results", {"results": self.results_for(a)})  # (round R1: its own XP)
                social.social_after_results(a)  # round S1: the one snapshot after race.results (held while racing)
                achievement_store.news(a)            # round ACHUB: what it earned (held while racing too)
        for a in self.spectators:               # round SV2: the shared results (no row, no XP: `spectate`)
            a.race_done_at = time.monotonic()
            if a.race is self:
                core.S.push(a, "race.results", {"results": dict(self.results, spectate=True)})
                social.social_after_results(a)
        parties.party_race_end(self)            # round S2: the held leaves (a restarted game), before any vote
        if self.ranked:                         # round R2: no Race Again; a call-off re-queues (RANKED.md 3.6)
            ranked_rating.ranked_after(self, outcome)
        elif self.trackvote:                    # round TV1 (TRACKVOTE.md 7): the match lobby, never Race Again
            trackvote.mm_after_race(self, outcome)
        elif self.lobby is not None and self.lobby.code in core.S.lobbies:
            self.lobby.after_race()
        elif self.lobby is None and rows:
            self.vote_open = True
            self.vote_ends = time.monotonic() + core.ARGS.vote  # (round PT: monotonic)
            # round URC2: the clients come back to the hub after the podium (round PO, about 11 s) and their results
            # screen, past a 15-20 s vote: it stays open until a human is back, and each return gives it --vote s
            # from then (vote_returned, vote_due), up to VOTE_BACK_CAP s after the end
            self.vote_back, self.vote_cap = set(), time.monotonic() + VOTE_BACK_CAP
            self.push_vote()
            self.vote_timer()

    def vote_timer(self):
        """The vote's close in --vote s (round S2: a method, so the self-test's fake clock closes it itself)."""
        core.daemon_timer(core.ARGS.vote, self.vote_due)

    def vote_due(self):
        """Round URC2: the vote's timer: closes it, or waits on: while no human is back yet (to vote_cap), or when a
        return moved its end."""
        with core.LOCK:
            now = time.monotonic()
            left = self.vote_ends - now if self.vote_open else 0.0
            if self.vote_open and left <= 0.05 and not getattr(self, "vote_back", True) and now < self.vote_cap:
                left = min(1.0, self.vote_cap - now)    # nobody back from the race yet: the vote waits for them
        if left > 0.05:
            core.daemon_timer(left, self.vote_due)
        else:
            self.close_vote()

    def vote_returned(self, acc):
        """Round URC2: ACC is back in the hub from this race (its GET /v1/me, under LOCK): the open vote runs at least
        --vote s from now (at most to vote_cap), once per human; everyone in the results hears the new end."""
        if not self.vote_open or acc.id in getattr(self, "vote_back", {acc.id}):
            return
        self.vote_back.add(acc.id)
        ends = min(max(self.vote_ends, time.monotonic() + core.ARGS.vote), self.vote_cap)
        if ends > self.vote_ends + 0.05:
            self.vote_ends = ends
            core.log(f"race {self.id}: {acc.name} is back: the vote runs {ends - time.monotonic():.0f} s more")
            self.push_vote()

    # ---- round LB1 (fork issue #20): the records (docs/online/LEADERBOARDS.md) ----

    def records_start(self):
        """The race's row in the records (once)."""
        if records.RECORDS is None or self.in_records:
            return
        self.in_records = True
        try:
            records.RECORDS.race_start(self)
        except Exception as e:                  # (the records never stop a race or its results)
            core.log(f"race {self.id}: records: {type(e).__name__}: {e}")

    def heat_results(self, text, rows=None):
        """Each heat's results in the server's log TEXT: [(heat, {slot: {place, value, dnf, auto}})], the value in
        the board's units (a race's ms: its 1/60 s ticks; a trick event's points). A match over heats: its "[match]
        heat H of N over at race tick T" lines. One heat (no such line): the standings ROWS (none: []). AUTO: the bot
        drove the slot's finish crossing in the heat's ticks (round VF's rule), or the heat ended without the slot's
        rider, its player gone (round DR1); -1: no crossing seen. Round SR1: after a restart, the run's lines alone
        (run_text)."""
        text, first = levels.run_text(text)
        cross = [(int(s), int(t), who == "the bot") for s, t, who in CROSS_RE.findall(text) if int(t) >= first]
        cross += [(int(s), int(t), True) for s, t in OUT_RE.findall(text) if int(t) >= first]     # (round DR1)
        out, prev = [], -1
        for h, _, end, rest in HEAT_RE.findall(text):
            end = int(end)
            slots = {}
            for slot, place, kind, v, dnf in HEAT_ROW_RE.findall(rest):
                s, v = int(slot), int(v)
                c = [bot for cs, ct, bot in cross if cs == s and prev < ct <= end]
                slots[s] = {"place": int(place), "value": v * 1000 // 60 if kind == "time" else v, "dnf": int(dnf),
                            "auto": int(c[-1]) if c else -1}
            out.append((int(h), slots))
            prev = end
        if out or not rows:
            return out
        slots = {}
        for r in rows:
            c = [bot for cs, _, bot in cross if cs == r["slot"]]
            timed = self.event in records.TIME_EVENTS
            slots[r["slot"]] = {"place": r["place"], "value": r["time_ms"] if timed else r.get("score", -1),
                                "dnf": int(not r["finished"] or bool(r.get("dnf"))),
                                "auto": 1 if r["auto"] else int(c[-1]) if c else -1}
        return [(1, slots)]

    def build_id(self, text):
        """The race server's build id (its log's line "[build] LABEL, build id ID"), else a human's."""
        m = BUILD_LINE_RE.search(text)
        return m.group(2) if m else (self.humans[0].build if self.humans else "")

    def add_heat_runs(self, h, slots, text):
        """Heat H's eligible runs onto the board: a human's, finished, the player at the finish (not AUTO: a crossing
        by the player seen), a value above 0 (a trick run of no points enters no board)."""
        runs = []
        for s, v in sorted(slots.items()):
            if s >= len(self.humans) or v["dnf"] or v["auto"] != 0 or v["value"] <= 0:
                continue
            a = self.humans[s]
            runs.append({"account_id": a.id, "name": a.name, "character": self.chars[s], "value": v["value"],
                         "run_key": self.run_key, "heat": h, "slot": s, "build": self.build_id(text),
                         "at": time.time()})
        n = records.RECORDS.add_runs(self.board, runs) if runs else 0
        self.recorded |= {r["account_id"] for r in runs}
        core.log(f"race {self.id}: records: heat {h}: {n} run(s) on {self.board} (of {len(self.humans)} human(s))")
        if n:                                   # round L4: a run in the board's top 10 now keeps the race's input log
            with records.RECORDS.mu:
                ids = [x[0] for x in records.RECORDS.db.execute("SELECT id FROM runs WHERE run_key = ? AND heat = ?",
                                                                (self.run_key, h))]
            top = records.RECORDS.top10(self.board, records.RECORDS.epoch, ids)
            if top:
                self.keep_runs |= set(top)
                core.log(f"race {self.id}: records: heat {h}: run(s) {', '.join(map(str, top))} in the top 10 of "
                         f"{self.board}: the race's input log will be kept")

    def record_heats(self):
        """A match's heats that have ended (their lines in the server's log): their eligible runs, once each."""
        if records.RECORDS is None or self.board is None or not self.in_records:
            return
        if len(self.humans) == 1:
            return                              # round SR1: a solo event may restart: its heats at the race's end
        try:
            text = self.log_text()
            for h, slots in self.heat_results(text):
                if h not in self.heats_done:
                    self.heats_done.add(h)
                    self.add_heat_runs(h, slots, text)
        except Exception as e:
            core.log(f"race {self.id}: records: {type(e).__name__}: {e}")

    def record_results(self, rows, outcome):
        """The race's end in the records: its heats not in yet (a single heat's runs only when it finished), the race
        with every rider and heat; then each eligible human's badges in the results (L2: best, rank, new_best) and the
        board ({id, kind, epoch})."""
        if records.RECORDS is None:
            return
        try:
            self.records_start()
            text = self.log_text()
            cut = getattr(self, "cut", None)    # round DR2: a stopped event: what the server's lines prove
            heats = cut["heats"] if cut else self.heat_results(text, rows)
            if self.board is None:
                if rows and any(r["slot"] < len(self.humans) for r in rows):
                    core.log(f"race {self.id}: records: no board ({self.board_why})")
            elif cut or HEAT_RE.search(text):
                for h, slots in heats:
                    if h not in self.heats_done:
                        self.heats_done.add(h)
                        self.add_heat_runs(h, slots, text)
            elif outcome == "finished" and heats:
                self.add_heat_runs(1, heats[0][1], text)
            if self.ladder:                     # round R2: the race server's no-shows (RANKED.md 3.6; UR: 19.3)
                self.no_shows = {int(s) for s in NO_SHOW_RE.findall(text)}
            records.RECORDS.race_end(self, [r for r in rows if not cut or r["slot"] in cut["proven"]], heats, outcome,
                                     self.build_id(text), cut["ride"] if cut else levels.ride_lines(text))
            self.record_xp(rows)                # round R1: the XP, levels and unlocks (RANKED.md 5, 7.1)
            if self.ladder:
                ranked_rating.ranked_record(self, outcome)  # round R2: the rating, before race.results (RANKED.md 7.1)
            if self.board is not None and self.recorded:
                badges = records.records_badges(self, self.recorded)
                for r in rows:
                    if 0 <= r["slot"] < len(self.humans) and r["id"] in badges:
                        r.update(badges[r["id"]])
                self.results["board"] = {"id": self.board, "kind": records.BOARDS[self.board]["kind"],
                                         "epoch": records.RECORDS.epoch}
                core.log(f"race {self.id}: records: " + ", ".join(
                         f"{r['name']} #{r['rank']}{' NEW BEST' if r['new_best'] else ''}" for r in rows
                         if "rank" in r))
        except Exception as e:
            core.log(f"race {self.id}: records: {type(e).__name__}: {e}")

    def record_xp(self, rows):
        """Round R1 (RANKED.md 5, 6.2, 7.1): the race's XP for its humans (xp_award, after its rows are in), then on
        each human's row of the results its level after the match (public, as in the lobby), and the receiving rider's
        own XP lines (self.xp, per account: race_results_for puts them on that rider's copy only). Never raises."""
        self.xp = {}
        try:
            achievement_store.event_log(records.RECORDS, self.run_key, self.log_text(), [a.id for a in self.humans])
            got = levels.xp_award(records.RECORDS, self.run_key)
        except Exception as e:                  # (the records never stop a race or its results)
            core.log(f"race {self.id}: records: XP: {type(e).__name__}: {e}")
            return
        for r in rows:
            if 0 <= r["slot"] < len(self.humans) and r["id"] in got:
                r["level"] = got[r["id"]]["level"]
        self.xp = got
        for aid, g in got.items():
            achievement_store.earned_log(aid, g["steps"])
            ranked_rating.RM.levels[aid] = g["level"]  # round R2: the ranked queue's gate reads it from memory
        if got:
            core.log(f"race {self.id}: records: XP " + ", ".join(
                     f"{a.name} +{got[a.id]['gained']} (level {got[a.id]['level']}"
                     f"{', up' if got[a.id]['level_up'] else ''})" for a in self.humans if a.id in got))

    def results_for(self, acc):
        """Round R1: race.results for ACC: the shared results, with ACC's own row's `xp` (RANKED.md 6.2: XP numbers
        are the rider's own)."""
        mine = getattr(self, "xp", {}).get(acc.id)
        if not mine or not self.results:
            return self.results
        out = dict(self.results)
        out["riders"] = [dict(r, xp={k: mine[k] for k in ("gained", "lines", "level", "level_up", "into_level",
                                                          "level_xp", "unlocked")})
                         if 0 <= r.get("slot", -1) < len(self.humans) and r.get("id") == acc.id else r
                         for r in self.results.get("riders", [])]
        return out

    def keep_inputlog(self):
        """Round L4 (LEADERBOARDS.md section 12): the race's runs that entered a top 10 keep its input log: the race
        server's (runs/<race>/inputs.ssx3il, written at each heat's end and at its exit) copied into the kept logs'
        folder as <run_key>.ssx3il and set as those runs' reference. The cap: inputlogs_make_room. Never raises."""
        if records.RECORDS is None or not self.keep_runs:
            return
        try:
            records.inputlog_keep(self.run_key, os.path.join(self.dir, INPUTLOG_NAME), sorted(self.keep_runs),
                                  f"race {self.id}")
        except Exception as e:                  # (the records never stop a race or its results)
            core.log(f"race {self.id}: records: the input log: {type(e).__name__}: {e}")

    def keep_replay(self):
        """Round RP2 (REPLAYS.md 8): the race server's input log (written at its exit) becomes the replay of the code
        race.results gave (replay_keep: the header and sum, the cap, the copy). Never raises."""
        if not self.replay or not replays.replays_on():
            return
        try:
            replays.replay_keep(self.replay, os.path.join(self.dir, INPUTLOG_NAME), f"race {self.id}")
        except Exception as e:                  # (a replay never stops a race or its results)
            core.log(f"race {self.id}: replays: {type(e).__name__}: {e}")

    def vote_json(self):
        voters = len(self.humans)
        return {"open": self.vote_open, "yes": len(self.votes), "needed": voters // 2 + 1, "voters": voters,
                "left_ms": max(0, int((self.vote_ends - time.monotonic()) * 1000)), "yes_ids": sorted(self.votes)}

    def push_vote(self):
        for a in self.humans:
            if a.race is self:
                core.S.push(a, "vote.updated", {"vote": self.vote_json()})

    def again_track(self):
        """Race Again's course and rules: a race moves on to the pool's next track (its defaults); a trick event (round
        UX2) keeps its event, format and rules on the same course (--showoff's: every race a Showoff), so a Showoff's
        Race Again is a Showoff, not a six-rider race."""
        if self.event in courses.TRICK:
            return (courses.showoff_track() if core.ARGS.showoff is not None else self.track), dict(self.rules)
        return (courses.POOL[(courses.POOL.index(self.track) + 1) % len(courses.POOL)] if self.track in courses.POOL
                else courses.POOL[0]), None

    def vote(self, acc, yes):
        """Race Again (a majority of yes carries at once). Round S2 (SOCIAL.md 4.7, Q-S7): a party's leader votes for
        it: the yes counts once for each member present, not busy and still in the race's results (vote_counted); a
        member's own vote 409 party. When it carries, a yes-voting leader's members it didn't take leave the party."""
        if not self.vote_open:
            return False
        pt = parties.party_of(acc)
        if pt is not None and acc is not pt.leader and pt.leader in self.humans:
            raise core.Fail(409, "party", parties.PARTY_WORDS["vote"])
        ids = {acc.id}
        if pt is not None and acc is pt.leader:
            ids |= {a.id for a in pt.accs() if a is not acc and parties.vote_counted(self, a)}
        (self.votes.update if yes else self.votes.difference_update)(ids)
        if len(self.votes) >= len(self.humans) // 2 + 1:
            self.vote_open = False
            self.push_vote()
            again = [a for a in self.humans if a.id in self.votes and a.race is self]
            for a in again:                     # round S2: a party goes on with its leader's present members only
                pt = parties.party_of(a)
                if pt is not None and a is pt.leader:
                    for m in [m for m in pt.accs() if m not in again]:
                        parties.party_leave(m, f"{m.name} left the party",
                                            "Your party went on to the next event without you")
            nxt, rules = self.again_track()
            core.log(f"race {self.id}: Race Again carried ({len(self.votes)} yes): a new match on {nxt['title']}")
            try:
                start_race(again, nxt, None, rules)
            except core.Fail as f:              # round AH: no server free (or maintenance): back to the hub
                core.log(f"race {self.id}: Race Again not started: {f.message}")
                for a in again:
                    core.S.push(a, "vote.closed", {"vote": self.vote_json()})
                    a.race = None
        else:
            self.push_vote()
        return True

    def close_vote(self):
        with core.LOCK:
            if self.vote_open:
                self.vote_open = False
                core.log(f"race {self.id}: the vote closed ({len(self.votes)} yes)")
                for a in self.humans:
                    if a.race is self:
                        core.S.push(a, "vote.closed", {"vote": self.vote_json()})
                        a.race = None


def start_race(humans, track, lobby, rules=None, ranked="", duos=(), vote=None, spectators=()):
    """A race for HUMANS on TRACK (LOBBY: a private lobby's or a match lobby's, else None). Round TV1: VOTE, the
    Pending a voted match came from: its reserved id and server slot (no cap check), the reveal's time, the decided
    vote in match.found, the match lobby after it. Round SV2: SPECTATORS, a private lobby's (race.ready with a
    spectator token each)."""
    if not core.ARGS.exe:                       # round LB2: a hub for the website's tests runs no race servers
        core.log("race: not started: this hub has no race server (no --exe)")
        raise core.Fail(503, "no_server", "This service runs no events.")
    if vote is None and at_cap():               # round AH: --max-races ("Waiting for a server")
        core.log(f"race: not started: every race server is busy ({core.S.max_races})")
        raise core.Fail(503, "no_server", "Every game server is busy. Try again in a minute.")
    if ranked and not server_exe.server_keys().get("min_humans"):
        raise core.Fail(503, "no_ranked", "Ranked needs a newer game server.")
    r = Race(humans, track, lobby, rules, ranked, duos, rid=vote.id if vote is not None else None,
             spectators=spectators)
    if vote is not None:                        # round TV1 (TRACKVOTE.md 4)
        r.found_s, r.trackvote, r.vote_info = trackvote.REVEAL_S, True, vote.vote_json(None)
    # round TV2p: race.ready's deadline, Match found's countdown: the vote's (match.decided said it), else from now
    r.countdown_s = vote.countdown_s if vote is not None and vote.starts_at is not None \
        else max(r.found_s, server_up_estimate())
    r.starts_at = vote.starts_at if vote is not None and vote.starts_at is not None \
        else time.monotonic() + r.countdown_s
    why = descriptor_problem(r.descriptor())       # round HL2: the race server's own check, before it is started
    if why and not core.ARGS.test_force_event:
        core.S.next_race = core.S.next_race - (vote is None)  # (no race id or port spent; a vote's id stays spent)
        core.S.port -= core.ARGS.race_hi is None
        core.log(f"race {r.id}: not started: its descriptor is refused ({why})")
        # round SJ: a line-up the server refuses in the player's words (the lobby's start checked it already)
        raise core.Fail(409, "not_allowed", lineup_problem(r.rules.get("format", ""), len(humans), r.ai)
                        or "That event can't run on that course.")
    if why:
        core.log(f"race {r.id}: TEST (--test-force-event): the descriptor the server must refuse ({why})")
    core.S.races[r.id] = r
    for a in list(humans) + list(spectators):
        a.race = r
    if lobby:
        lobby.state, lobby.race = "starting", r
        lobby.broadcast()
    r.start()
    return r


def sandbox_status():
    """Round P12: the race servers' sandbox as this hub starts them. @return the log line"""
    if not core.ARGS.sandbox:
        warn = "; the internal API's writes are ON" if core.ARGS.internal_writes else ""
        return f"race servers: not sandboxed (no --sandbox){warn}"
    try:
        r = subprocess.run([sys.executable, "-I", core.ARGS.sandbox, "--abi"], capture_output=True, text=True,
                           timeout=20,
                           stdin=subprocess.DEVNULL)
        out, ok = r.stdout.strip(), r.returncode == 0
    except (OSError, subprocess.SubprocessError) as e:
        out, ok = f"0 ({e})", False
    if ok:
        return f"race servers: sandboxed by {core.ARGS.sandbox} (Landlock ABI {out})"
    return (f"race servers: the sandbox finds no Landlock ({out}): "
            + ("they run UNSANDBOXED (--sandbox-optional)" if core.ARGS.sandbox_optional else
               "every race server is refused (the launcher's exit 3)"))
