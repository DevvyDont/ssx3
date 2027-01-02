"""Online Conquer the Mountain while it is played: a session and its chain of segments, each one race server process
(CtmHub, CtmSession, CtmSegment, CtmPart).
"""
import json
import os
import random
import re
import secrets
import shutil
import subprocess
import sys
import threading
import time

from . import (
    achievement_live, achievement_store, career, career_boards, core, courses, lobbies, parties, races, records, social,
    tokens)


CTM_CHEATS_ONLINE = True    # round K7: a race's slot lines carry the online career's chosen cheat characters (--ctm)

CTM_RACE_COURSES = (0, 1, 2, 3, 4)      # COURSES' "race" rows: the career events round K3's segment runs
CTM_TRICK_COURSES = tuple(c.location for c in courses.COURSES if c.type in ("slopestyle", "bigair", "superpipe"))
                                        # round K3d: the Freestyle courses (5-13): their solo event segments
CTM_COMMIT_TICKS = 18000                # a world segment's commit every 5 minutes (CTM3_TECH.md 4.3)
CTM_EVENT_EXIT = -2                     # the world's start after an event: its course's bottom (kPcCtmStartBottom)
CTM_EVENT_SIT = -3                      # round COFLOW: a co-op one: its ordinary start, both sitting (kPcCtmStartSit)
CTM_STANDBY_S = 8                       # round COFLOW: a co-op part runs this long before the next one's server boots
CTM_COOP_SYNC_MS = 500                  # round COFLOW: the SYNCING between a co-op session's parts (2500 else)
CTM_LOCATIONS = 22                      # a world segment's locations (22: the debug track / Track Packs)
CTM_START_EVENT = 254                   # round K5: a Transport's start: to its event (pc/ctm kPcCtmStartEvent)
# round K3e: the backcountry events (4 rival time, 5 rival points at a backcountry; 6-8 the time runs, 9-11 the points
# runs from their peak's backcountry): a Transport's start CTM_START_EVENT_KIND + the event (pc/ctm
# kPcCtmStartEventKind), checked by the server against the record (the map's locks) before its boundary
CTM_START_EVENT_KIND = 240
CTM_BACKCOUNTRIES = (14, 15, 16)
CTM_RIVALS = ((3, 5), (7, 4), (8, 6))   # cBENewRaceInterface::getRival by peak: Mac (Griff for Mac), Nate (Zoe), Psymon
CTM_PEAK_EVENTS = {4: ("race", 5), 5: ("bcjam", 6), 6: ("peakrace", 5), 7: ("peakrace", 5), 8: ("peakrace", 5),
                   9: ("peakjam", 6), 10: ("peakjam", 6), 11: ("peakjam", 6)}  # event: (its board's event, mode)
CTM_DNF_TICKS = 360000                  # a time handler's did-not-finish time (a peak run out of its clock)
CTM_RUN_TRIES = 8                       # a peak run's segments in a row while each misses its goal (K3's 8 heats)
CTM_RUN_MISSED_RE = re.compile(r"the event's end: the .* missed its goal")
CTM_FIRST_RIDE = 14                 # round K14: a career's first ride (its record's first time): Happiness (ABC1)
CTM_VOTE_END, CTM_VOTE_RESTART = 16, 17     # round COCHAL: an event's "boundary quit" argument when nobody leaves (the
                                            # riders' End Event, a peak run's Restart Event; else who quit: its slot)
CTM_BOUNDARY_RE = re.compile(r"\[ctm\] boundary (\w+) arg (-?\d+) location (-?\d+) ai_tick (-?\d+) race_tick (-?\d+)")
CTM_COMMIT_RE = re.compile(r"\[ctm\] commit (\d+) kind (commit|end) tick (-?\d+) slot (\d+) character (\d+) base "
                           r"([0-9a-f]{64}) hash ([0-9a-f]{64}) file (\S+)")
CTM_NOTES = (("the server", "The server stopped"), ("a long pause", "Paused for 10 minutes"),     # round K15: why a
             ("the rider dropped", "Connection lost"), ("the hub", "The service stopped"),      # session is parked,
             ("your partner left", "Your partner left"),
             ("everyone left", "Closed while it loaded"))     # for the player (a station's menu says so itself)
CTM_TOKEN_S = 12 * 3600     # round K15: a segment's connect tokens: a free ride goes on for hours, and a player whose
                            # link was lost comes back with the same token
CTM_OPEN = "career_open:"   # round K15: meta keys: a segment under way ([account, slot, character, start career] each)
CTM_WHERE_RE = re.compile(r"\[ctm\] AI tick \d+: the career's location (-?\d+) -> (-?\d+)")
CTM_OVER_RE = re.compile(r"\[ctm\] event over: (.*)")
CTM_GONE_RE = re.compile(r"\[ctm\] gone at the end: slots (\d+)")      # round CTMDROP1: an event's lost players
CTM_PARK_RE = re.compile(r"\[ctm\] park slot (\d) kind (drop) location (-?\d+) race_tick (-?\d+) commit (\d+)")
# Round K12b (CTM3_TECH.md 5.6): a dropped co-op member's Continue while its partner rides the world on: its new game
# connects to the running segment with the same token and joins from the partner's snapshot (the server decides; it
# regroups itself when the join cannot run or fails). The server's line once its rider rides again:
CTM_UNPARK_RE = re.compile(r"\[ctm\] unpark slot (\d) race_tick (-?\d+)"
                           r"(?: career ([0-9a-f]{64}|-) after commit (\d+))?")
# The user's call (2026-12-22, after K12c): off by default for 0.10.0 (its residual risk: CTM3_TECH.md 5.6), so every
# Continue regroups; 1 turns it on (tests), with the server's SSX3_NET_SNAPJOIN=1.
CTM_SNAPJOIN = os.environ.get("SSX3_HUB_SNAPJOIN", "0") == "1"
# Round COFLOW: a co-op session's next server boots and waits while a segment is ridden; SSX3_HUB_STANDBY=0: none.
CTM_STANDBY = os.environ.get("SSX3_HUB_STANDBY", "1") == "1"
CTM_SNAPJOIN_S = 150                    # a snapshot join's member not riding again by then: the regroup (K12's)
CTM_LODGES = range(17, 22)              # round K12: the lodges' locations (a lodge's door: UserSelect 4)
# Round COLODGE: a co-op session's lodge is one place for both (CtmSession.shared).
CTM_LODGE_MENUS = ("lodge", "equip", "buy", "attributes", "details", "riders")      # where a rider is in it
CTM_LODGE_GONE_S = 4                    # a rider's game silent this long is not there (its link lost, its game closed)
CTM_LODGE_STANDBY_S = 600               # the next segment's server waits this long for a visit's end


def ctm_trick_event(loc):
    """Round K3d: the Freestyle event (EVENT_CODES' key: slopestyle, bigair, superpipe) of career course LOC, or None
    (a Race course, a backcountry, a station)."""
    c = next((c for c in courses.COURSES if c.location == loc and c.location in CTM_TRICK_COURSES), None)
    return courses.TYPE_EVENTS[c.type]["jam"] if c else None


def ctm_event_course(loc):
    """Round K3d: whether a career event at LOC has a segment: a Race course's (solo, and K11's co-op), a Freestyle
    course's (solo; round K11b: co-op too, the duo's score against the podium doubled)."""
    return loc in CTM_RACE_COURSES or loc in CTM_TRICK_COURSES


def ctm_board_event(ev, loc):
    """The event, as its board and its race row name it, of an event segment: game event EV (0: the course's own) at
    LOC."""
    return CTM_PEAK_EVENTS[ev][0] if ev in CTM_PEAK_EVENTS else ctm_trick_event(loc) or "race"


def ctm_coop_rivals(humans, location, seed):
    """Round K11b (CTM3_DESIGN.md 4.2): a co-op rival event's AI riders at backcountry LOCATION for the two HUMANS'
    characters: the peak's rival pair's members neither human rides, in pair order; a stand-in (a character neither
    human nor of the pair, drawn from SEED) for a human of the pair; none when the humans are the pair (the duel)."""
    pair = CTM_RIVALS[location - 14]
    want = [c for c in pair if c not in humans]
    if len(want) == 1:
        pool = [c for c in range(10) if c not in humans and c not in pair]
        want.append(random.Random(seed).choice(pool))
    return want


class CtmPart:
    """Round K9: the partner's career in a co-op segment (slot 1): what CareerStore.commit checks, as the segment
    itself holds for slot 0's."""

    def __init__(self, acc, start_hash, slot, character, run_key):
        self.acc, self.start_hash, self.last_hash, self.slot = acc, start_hash, start_hash, slot
        self.character, self.last_seq, self.run_key = character, 0, run_key
        self.loaded = start_hash                # round LODGE1: what every game loads the segment with (json)


class CtmSegment:
    """Round K4: one segment of a CTM session: its server on the session's CTM port, its descriptor and career, the
    watch on its log (commits stored as they come, the boundary, the career's location), its outcome at the exit.
    Round K9: a co-op session's world segment rides two careers ("career 2"): slot 0 the session's player's (the host,
    its mountain), slot 1 the partner's (self.parts); their commits are stored in pairs, one transaction each."""

    live = None                                 # round ACLIVE: what is earned in it (run; ctm_recover's: nothing)

    def __init__(self, sess, kind, location, start, skip=None, event=0, standby=None):
        sess.number += 1
        self.standby = standby                  # round COFLOW: the server that waits for it already (CtmStandby)
        self.event = event                      # round K3e: an event segment's game event (0 a Race; 4-11)
        self.skip = skip                        # round K6: (UserSelect cmd, location): career_skip_station
        self.sess, self.kind, self.location, self.start, self.number = sess, kind, location, start, sess.number
        self.port = sess.port
        self.server, self.bind = f"{core.ARGS.race_addr}:{self.port}", f"{core.ARGS.race_bind}:{self.port}"
        self.key, self.wire_id, self.seed = os.urandom(32), secrets.randbits(31) + 1, secrets.randbits(31) | 1
        self.dir = standby.dir if standby else os.path.join(
            core.ARGS.runs, f"ctm{sess.id}_{self.number:02d}_{kind}{location}_{self.port}"
            + time.strftime("_%Y%m%d-%H%M%S"))
        self.run_key = os.path.basename(self.dir)
        rs = sess.riders() or sess.members()[:1]    # round K12: the riders who ride (a co-op member away: solo)
        self.start_hash = self.last_hash = self.loaded = sess.hash_of(rs[0])
        self.last_seq, self.slot, self.character = 0, 0, sess.char_of(rs[0])
        self.state, self.proc, self.token, self.exit = "starting", None, None, None
        self.boundary, self.result, self.where, self.why = None, "", location, ""
        self.stored, self.refused, self.read_at = [], [], 0
        humans = [sess.char_of(a) for a in rs]  # (round K11: co-op; K12: the riders who ride)
        self.ai_chars = (lobbies.assign_ai(humans, 6 - len(humans), self.seed) if kind == "event"
                         and location in CTM_RACE_COURSES else [])     # (round K3d: a Freestyle event has none)
        if kind == "event" and event in (4, 5) and len(humans) == 2:  # round K11b: co-op: the pair, a stand-in,
            self.ai_chars = ctm_coop_rivals(humans, location, self.seed)    # or the duel (none)
        elif kind == "event" and event in (4, 5):   # round K3e: the rival (the handler's own line-up: getRival)
            peak = CTM_RIVALS[location - 14]
            self.ai_chars = [peak[1] if self.character == peak[0] else peak[0]]
        self.started_at, self.records, self.xp = time.time(), None, None    # round K8: the records' race, badges, XP
        self.records_by, self.xp_by = {}, {}    # round K11: a co-op event's badges and XP by account
        self.acc, self.parts, self.pend, self.tokens = rs[0], [self], {}, {}
        self.parked = {}                        # round K12: slot -> (kind, location, its last commit): a park line's
        self.stray = set()                      # round LODGE1: slots riding another career than their own (on_unpark)
        self.joins = {}                         # round LODGE1: account -> its returns into it (its client's cue)
        self.gone = 0                           # round CTMDROP1: an event's players lost at its end (a bit a slot)
        self.rode = False                       # round K15: its race started (a tick ran: there may be progress)
        if len(rs) == 2:                        # round K9: co-op (world segments only: the session's rule)
            self.parts.append(CtmPart(rs[1], sess.hash_of(rs[1]), 1, sess.char_of(rs[1]), self.run_key))

    def descriptor(self):
        name = self.acc.name.encode("ascii", "replace")[:12].hex().ljust(24, "0")
        lines = ["ssx3race 1", f"location {self.location}", "path 0"]
        if len(self.parts) == 2 and self.kind == "event":   # round K11: a co-op career Race (2v2v2: 2 humans, 4 AI)
            p1 = self.parts[1]                  # round K11b: co-op Freestyle (no AI: the podium doubled), a rival
            name1 = p1.acc.name.encode("ascii", "replace")[:12].hex().ljust(24, "0")   # event (the pair or a
            if self.location in CTM_TRICK_COURSES and not self.event:   # stand-in; the duel none), a peak run (none)
                mode, event = courses.EVENT_CODES[ctm_trick_event(self.location)]
            elif self.event:
                mode, event = CTM_PEAK_EVENTS[self.event][1], self.event
            else:
                mode, event = 0, 0
            ai = len(self.ai_chars) if event in (0, 4, 5) else 0
            lines += [f"mode {mode}", f"event {event}", "difficulty 0", "race_time 0", "bam 1", "humans 2",
                      "mission 0", f"ai {ai}", f"riders {2 + ai}", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5",
                      f"seed 0x{self.seed:08x}", "intro 1", "rider_streams 1", "stats_max 0", "career 2",
                      f"career_rec 0 {self.start_hash}", f"career_rec 1 {p1.start_hash}",
                      f"slot 0 ctrl 0 char {self.character} cheat 0 map 0 flags 0x02 camera 0 aux 0 name {name}",
                      f"slot 1 ctrl 1 char {p1.character} cheat 0 map 0 flags 0x03 camera 0 aux 0 name {name1}"]
            lines += [f"slot {s} ctrl 0 char {self.ai_chars[s - 2]} cheat 0 map 0 flags 0x02 camera 0 aux 0 name "
                      + "0" * 24 for s in range(2, 2 + ai)]
            if self.location in CTM_TRICK_COURSES and not self.event:
                lines.append("career_podium 1")     # round COFLOW: the podium's two riders: the sheet's first duo
        elif len(self.parts) == 2:              # round K9: a co-op world (two humans, two careers)
            p1 = self.parts[1]
            name1 = p1.acc.name.encode("ascii", "replace")[:12].hex().ljust(24, "0")
            lines += ["mode 4", "event 12", "difficulty 0", "race_time 0", "bam 1", "humans 2", "mission 0", "ai 0",
                      "riders 2", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5", f"seed 0x{self.seed:08x}", "intro 0",
                      "rider_streams 1", "stats_max 0", "freeride 1", f"start {self.start}", "session 0", "finish 0",
                      "end 0", "career 2", f"career_rec 0 {self.start_hash}", f"career_rec 1 {p1.start_hash}",
                      f"career_commit {core.ARGS.ctm_commit}",
                      f"slot 0 ctrl 0 char {self.character} cheat 0 map 0 flags 0x02 camera 0 aux 0 name {name}",
                      f"slot 1 ctrl 1 char {p1.character} cheat 0 map 0 flags 0x03 camera 0 aux 0 name {name1}"]
            if self.skip:
                lines.append("career_skip_station %d %d" % self.skip)
        elif self.kind == "event" and self.location in CTM_TRICK_COURSES:
            # round K3d: a career Freestyle event (path 0, the human alone against the handler's simulated scores)
            mode, event = courses.EVENT_CODES[ctm_trick_event(self.location)]
            lines += [f"mode {mode}", f"event {event}", "difficulty 0", "race_time 0", "bam 1", "humans 1",
                      "mission 0", "ai 0", "riders 1", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5",
                      f"seed 0x{self.seed:08x}", "intro 1", "rider_streams 1", "stats_max 0", "career 1",
                      f"career_rec 0 {self.start_hash}",
                      f"slot 0 ctrl 0 char {self.character} cheat 0 map 0 flags 0x02 camera 0 aux 0 name {name}"]
        elif self.kind == "world":
            lines += ["mode 4", "event 12", "difficulty 0", "race_time 0", "bam 1", "humans 1", "mission 0", "ai 0",
                      "riders 1", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5", f"seed 0x{self.seed:08x}", "intro 0",
                      "rider_streams 1", "stats_max 0", "freeride 1", f"start {self.start}", "session 0", "finish 0",
                      "end 0", "career 1", f"career_rec 0 {self.start_hash}", f"career_commit {core.ARGS.ctm_commit}",
                      f"slot 0 ctrl 0 char {self.character} cheat 0 map 0 flags 0x02 camera 0 aux 0 name {name}"]
            if self.skip:
                lines.append("career_skip_station %d %d" % self.skip)
        elif self.event:        # round K3e: a rival event (the human and the rival) or a peak run (the human alone)
            ai = 1 if self.event in (4, 5) else 0
            lines += [f"mode {CTM_PEAK_EVENTS[self.event][1]}", f"event {self.event}", "difficulty 0", "race_time 0",
                      "bam 1", "humans 1", "mission 0", f"ai {ai}", f"riders {1 + ai}", "gates 0 1 2 3 4 5",
                      "players 0 1 2 3 4 5", f"seed 0x{self.seed:08x}", "intro 1", "rider_streams 1", "stats_max 0",
                      "career 1", f"career_rec 0 {self.start_hash}",
                      f"slot 0 ctrl 0 char {self.character} cheat 0 map 0 flags 0x02 camera 0 aux 0 name {name}"]
            lines += [f"slot 1 ctrl 0 char {c} cheat 0 map 0 flags 0x02 camera 0 aux 0 name " + "0" * 24
                      for c in self.ai_chars[:ai]]
        else:                   # a career Race (round K3: path 0, one human and 5 AI, no rules; intro 1, as K3 needs)
            lines += ["mode 0", "event 0", "difficulty 0", "race_time 0", "bam 1", "humans 1", "mission 0", "ai 5",
                      "riders 6", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5", f"seed 0x{self.seed:08x}", "intro 1",
                      "rider_streams 1", "stats_max 0", "career 1", f"career_rec 0 {self.start_hash}",
                      f"slot 0 ctrl 0 char {self.character} cheat 0 map 0 flags 0x02 camera 0 aux 0 name {name}"]
            lines += [f"slot {s} ctrl 0 char {self.ai_chars[s - 1]} cheat 0 map 0 flags 0x02 camera 0 aux 0 name "
                      + "0" * 24 for s in range(1, 6)]
        return "\n".join(lines) + "\n"

    def env(self, folder=None):
        """The server's environment, on the segment's folder (FOLDER: another, the server's that waits)."""
        d = folder or self.dir
        env = dict(os.environ)
        env.update({"SSX3_SERVER": self.bind, "SSX3_RACE": os.path.join(d, "race.txt"),
                    "SSX3_DEDICATED": "1", "SSX3_NET_KEY_FILE": os.path.join(d, "test.key"),
                    "SSX3_NET_RACE_ID": str(self.wire_id), "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null",
                    "SSX3_GFX": "null", "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0", "SSX3_NET_LOG": "1800",
                    "SSX3_CTL": os.path.join(d, "server.ctl"),
                    "SSX3_SAVE_DIR": os.path.join(d, "server"),
                    "SSX3_SETTINGS": os.path.join(d, "server", "settings.ini"),
                    "SSX3_CRASH_DIR": d, "SSX3_NET_LOAD_WAIT": str(core.ARGS.load_wait),
                    "SSX3_NET_INPUT_LOG": os.path.join(d, races.INPUTLOG_NAME),
                    "SSX3_NET_EPOCH": records.RECORDS.epoch if records.RECORDS is not None else "-",
                    "SSX3_CAREER_DIR": os.path.join(d, "careers"),
                    "SSX3_CAREER_OUT": os.path.join(d, "out")})
        for k in [k for k in env if k.startswith(("DISCORD_", "SSX3_CTM_", "SSX3_PAD", "SSX3_TEXT_", "SSX3_FRAME_"))
                  or k in ("SSX3_CONNECT", "SSX3_NET_TOKEN", "SSX3_NET_SLOT", "SSX3_RACE_EXIT", "SSX3_NET_PAD",
                           "SSX3_HUB_TEST", "SSX3_RACE_RESULTS", "SSX3_ONLINE", "SSX3_ONLINE_HUB",
                           "SSX3_ONLINE_SERVICE", "SSX3_ONLINE_NAME", "SSX3_NET_REPLAY", "SSX3_MOUNTS")]:
            env.pop(k)
        if self.bind != self.server:
            env["SSX3_NET_PUBLIC"] = self.server
        if len(self.parts) == 2:
            env["SSX3_NET_GO_SYNC"] = str(CTM_COOP_SYNC_MS)
        for kv in core.ARGS.server_env + [kv.split(":", 1)[1] for kv in core.ARGS.ctm_server_env
                                          if kv.split(":", 1)[0] in (self.kind, "all")]:
            k, _, v = kv.partition("=")
            env[k] = v
        return env

    def launch(self):
        """The segment's server on its folder (race.txt, test.key, careers/HASH.ssx3car), as Race.launch starts a
        race server (with --sandbox: through race_sandbox.py, read-write only this folder and /tmp)."""
        os.makedirs(os.path.join(self.dir, "server"), exist_ok=True)
        os.makedirs(os.path.join(self.dir, "careers"), exist_ok=True)
        os.makedirs(os.path.join(self.dir, "out"), exist_ok=True)
        for part in self.parts:                 # (round K9: a co-op segment's two careers)
            data = career.CTM.store.file(part.start_hash)
            if data is None:
                raise OSError(f"career {part.start_hash[:12]} is not in the store")
            with open(os.path.join(self.dir, "careers", f"{part.start_hash}.ssx3car"), "wb") as f:
                f.write(data)
        with open(os.path.join(self.dir, "race.txt"), "w", newline="\n") as f:
            f.write(self.descriptor())
        with open(os.path.join(self.dir, "test.key"), "w") as f:
            f.write(self.key.hex() + "\n")
        career.CTM.store.meta_set(CTM_OPEN + self.run_key, [[part.acc.id, part.slot, part.character, part.start_hash]
                                                            for part in self.parts])  # round K15: ctm_recover's
        env = self.env()
        open(env["SSX3_CTL"], "w").close()
        self.log_path = os.path.join(self.dir, "server.log")
        ahead = self.standby is not None and self.standby.take(env)
        self.proc = self.standby.proc if ahead else ctm_server_start(self.dir, self.log_path, env)
        core.log(f"ctm {self.sess.id}: segment {self.number} ({self.kind} at location {self.location}, start "
                 f"{self.start}, {len(self.parts)} rider(s)) server pid {self.proc.pid} on {self.server}"
                 f"{f' (it waited {time.monotonic() - self.standby.since:.0f} s)' if ahead else ''}, career "
                 f"{self.start_hash[:12]}; log {self.log_path}")

    def read_log(self):
        """The server log's new lines since the last read (whole lines only)."""
        try:
            with open(self.log_path, "rb") as f:
                f.seek(self.read_at)
                data = f.read()
        except OSError:
            return []
        end = data.rfind(b"\n") + 1
        self.read_at += end
        return data[:end].decode("ascii", "replace").splitlines()

    def take(self, line):
        """One log line: a commit (stored), the boundary, the event's end, the career's location (this segment's
        thread only: not under LOCK)."""
        self.rode = self.rode or line.startswith("[net] tick ")
        if self.live is not None:               # round ACLIVE: the counters; the career as it is now
            self.live.line(line)
            m = achievement_live.CAREER_RE.search(line)
            if m:
                self.career_now(int(m.group(1)), m.group(2))
                return
        m = CTM_COMMIT_RE.search(line)
        if m:
            if len(self.parts) == 2:            # round K9: co-op: stored when both slots' files of the commit are named
                self.pend.setdefault(int(m.group(1)), {})[int(m.group(4))] = m.group(8)
                self.store_pairs()
                return
            self.store_file(int(m.group(1)), m.group(8))
            return
        m = CTM_BOUNDARY_RE.search(line)
        if m:
            self.boundary = (m.group(1), int(m.group(2)), int(m.group(3)))
            core.log(f"ctm {self.sess.id}: segment {self.number}: boundary {m.group(1)} arg {m.group(2)} at location "
                     f"{m.group(3)} (race tick {m.group(5)})")
            return
        m = CTM_WHERE_RE.search(line)
        if m:
            self.where = int(m.group(2))
            if self.sess.id:                    # (round K15; not ctm_recover's)
                with core.LOCK:
                    career.ctm_sessions_keep()
            return
        m = CTM_PARK_RE.search(line)
        if m and len(self.parts) == 2:          # round K12: a co-op rider parked (dropped, or in the lodge)
            slot, kind, loc, seq = int(m.group(1)), m.group(2), int(m.group(3)), int(m.group(5))
            self.parked[slot] = (kind, loc, seq)
            part = next((x for x in self.parts if x.slot == slot), None)
            core.log(
                f"ctm {self.sess.id}: segment {self.number}: slot {slot} parked ({kind}) at location {loc}, its last "
                f"commit {seq}")
            if part is not None:
                with core.LOCK:
                    self.sess.on_park(part.acc, loc)
            self.store_pairs()
            return
        m = CTM_UNPARK_RE.search(line)
        if m and len(self.parts) == 2:          # round K12b: a snapshot join's rider rides (and commits) again
            slot, ridden = int(m.group(1)), m.group(3)
            was = self.parked.pop(slot, None)
            part = next((x for x in self.parts if x.slot == slot), None)
            if part is not None and ridden and ridden != "-":
                # round LODGE1: it rides on from the career its lodge left it: its commits are made from that one now
                # (ctm_recover, reading the line again: a commit stored after it has moved the career on)
                part.start_hash = ridden
                if part.last_seq <= int(m.group(4)):
                    part.last_hash = ridden
            core.log(
                f"ctm {self.sess.id}: segment {self.number}: slot {slot} rides again from race tick {m.group(2)} (its "
                f"snapshot join)")
            if part is not None:
                with core.LOCK:
                    ok = self.sess.on_unpark(part.acc, part)
                if ok is False and was is not None:     # (its commits are of a career not its own: the partner's alone)
                    self.parked[slot] = was
                    self.stray.add(slot)
            return
        m = CTM_GONE_RE.search(line)
        if m and len(self.parts) == 2:
            self.gone = int(m.group(1))
            return
        m = CTM_OVER_RE.search(line)
        if m:
            self.result = m.group(1).strip()[:300]     # (its end has the medals: a co-op line runs to about 200)

    def career_now(self, slot, path):
        """Round ACLIVE: SLOT's career as the world has it now (file PATH), for what it earns in the ride alone: checked
        as a commit, never stored as one. Only the rider's own: none of a parked one's, nor of one on another career."""
        part = next((x for x in self.parts if x.slot == slot), None)
        if part is None or slot in self.parked or slot in self.stray:
            return
        data, why = self.read_out(-1, path)
        got, why = career.CTM.store.commit_check(part, data) if data is not None else (None, why)
        if got is None:
            core.log(f"ctm {self.sess.id}: segment {self.number}: the career of slot {slot} now: not read: {why}")
            return
        self.live.career(self.parts.index(part), got)

    def store_file(self, seq, path):
        """Commit SEQ's file (the server's out/ folder only) into the store, the chain checked."""
        if seq <= self.last_seq:
            return
        out = os.path.realpath(os.path.join(self.dir, "out"))
        real = os.path.realpath(path if os.path.isabs(path) else os.path.join(self.dir, "server", path))
        if os.path.dirname(real) != out:
            self.refused.append((seq, "a file outside its out/ folder"))
            core.log(
                f"ctm {self.sess.id}: segment {self.number}: commit {seq} refused (a file outside its out/ folder)")
            return
        try:
            with open(real, "rb") as f:
                data = f.read(1 << 20)
        except OSError as e:
            self.refused.append((seq, f"cannot read it ({e.strerror})"))
            core.log(f"ctm {self.sess.id}: segment {self.number}: commit {seq}: cannot read {real} ({e.strerror})")
            return
        got, why = career.CTM.store.commit(self.acc.id, self, data)
        if got is None:
            self.refused.append((seq, why))
            core.log(f"ctm {self.sess.id}: segment {self.number}: commit {seq} refused: {why}")
            return
        self.last_seq, self.last_hash = got["commit"], got["hash"]
        self.sess.set_hash(self.acc, got["hash"])
        self.stored.append(got)
        core.log(f"ctm {self.sess.id}: segment {self.number}: commit {seq} ({got['kind']}) stored as career commit "
                 f"{got['seq']}, {got['hash'][:12]}" + (f"; {json.dumps(got['delta'], sort_keys=True)}" if got["delta"]
                                                          else "; no change"))

    def read_out(self, seq, path):
        """Commit SEQ's file PATH when it is in the server's out/ folder: (bytes, "") or (None, why)."""
        out = os.path.realpath(os.path.join(self.dir, "out"))
        real = os.path.realpath(path if os.path.isabs(path) else os.path.join(self.dir, "server", path))
        if os.path.dirname(real) != out:
            return None, "a file outside its out/ folder"
        try:
            with open(real, "rb") as f:
                return f.read(1 << 20), ""
        except OSError as e:
            return None, f"cannot read it ({e.strerror})"

    def store_pairs(self):
        """Round K9: each co-op commit whose two files (slots 0 and 1) are named, in order, into both careers in one
        transaction (CareerStore.commit_pair): both stored or neither."""
        for seq in sorted(self.pend):
            paths = {s: x for s, x in self.pend[seq].items() if s not in self.stray}
            if seq <= self.last_seq:
                del self.pend[seq]
                continue
            if len(paths) < 2:
                one = [x for x in self.parts if x.slot in paths]
                gone = [x for x in self.parts if x.slot not in paths]
                if len(one) == 1 and all(x.slot in self.parked and self.parked[x.slot][2] < seq for x in gone):
                    del self.pend[seq]          # round K12: the partner parked before it: the riding one's alone
                    self.store_one(seq, one[0], paths[one[0].slot])
                    continue
                return                          # (the other slot's line comes next)
            del self.pend[seq]
            items, why = [], ""
            for part in self.parts:
                data, why = self.read_out(seq, paths.get(part.slot, ""))
                if data is None:
                    break
                items.append((part.acc.id, part, data))
            got = None
            if len(items) == 2:
                got, why = career.CTM.store.commit_pair(items)
            if got is None:
                self.refused.append((seq, why))
                core.log(f"ctm {self.sess.id}: segment {self.number}: co-op commit {seq} refused: {why}")
                continue
            for part, g in zip(self.parts, got):
                part.last_seq, part.last_hash = g["commit"], g["hash"]
                self.sess.set_hash(part.acc, g["hash"])
            self.stored.append(got[0])
            core.log(
                f"ctm {self.sess.id}: segment {self.number}: co-op commit {seq} ({got[0]['kind']}) stored for both "
                f"careers: {got[0]['hash'][:12]} (career commit {got[0]['seq']}), {got[1]['hash'][:12]} (career "
                f"commit {got[1]['seq']})")

    def store_one(self, seq, part, path):
        """Round K12: co-op commit SEQ of PART alone (the other rider parked before it: its record no longer
        written), into PART's career as a solo segment's commit."""
        data, why = self.read_out(seq, path)
        got = None
        if data is not None:
            got, why = career.CTM.store.commit(part.acc.id, part, data)
        if got is None:
            self.refused.append((seq, why))
            core.log(f"ctm {self.sess.id}: segment {self.number}: commit {seq} of slot {part.slot} refused: {why}")
            return
        part.last_seq, part.last_hash = got["commit"], got["hash"]
        self.sess.set_hash(part.acc, got["hash"])
        self.stored.append(got)
        core.log(
            f"ctm {self.sess.id}: segment {self.number}: commit {seq} of slot {part.slot} (the partner parked) stored: "
            f"{got['hash'][:12]} (career commit {got['seq']})")

    def sweep(self):
        """At the exit: the out/ folder's commits the log did not name (the file written, the line lost: a kill
        between them), in their order: each into the store as its line would have. Round K9: a co-op segment's
        in pairs (a commit with one slot's file only is not stored)."""
        out = os.path.join(self.dir, "out")
        try:
            names = sorted(n for n in os.listdir(out) if re.fullmatch(r"career-\d+-s[01]\.ssx3car", n))
        except OSError:
            return
        if len(self.parts) == 2:
            last = {part.slot: part.last_seq for part in self.parts}    # (round K15: each career's own: one parked
            for n in names:                                             # earlier has its last commit earlier)
                seq = int(n.split("-")[1])
                if seq > last.get(int(n[-9]), 0) and int(n[-9]) not in self.pend.get(seq, {}):
                    core.log(
                        f"ctm {self.sess.id}: segment {self.number}: co-op commit {seq}'s file {n} without its log "
                        f"line: taken")
                    self.pend.setdefault(seq, {})[int(n[-9])] = os.path.join(out, n)
            self.store_pairs()
            for seq in sorted(self.pend):
                core.log(
                    f"ctm {self.sess.id}: segment {self.number}: co-op commit {seq} has one career's file only: not "
                    f"stored")
            return
        names = [n for n in names if n.endswith("-s0.ssx3car")]
        for n in names:
            seq = int(n.split("-")[1])
            if seq > self.last_seq:
                core.log(f"ctm {self.sess.id}: segment {self.number}: commit {seq}'s file without its log line: stored")
                self.store_file(seq, os.path.join(out, n))

    def ready(self):
        """career.segment to the player: the server, the slot, the connect token, the career and what the segment is
        (a client of round K5 rides it). Under LOCK."""
        self.token = tokens.issue_token(self.key, self.wire_id, [self.server], self.slot, self.acc.id, CTM_TOKEN_S)
        self.tokens = {part.acc.id: (part.slot, self.token if part is self else tokens.issue_token(
            self.key, self.wire_id, [self.server], part.slot, part.acc.id, CTM_TOKEN_S)) for part in self.parts}
        self.state = "running"
        for part in self.parts:                 # (round K9: each co-op player its own slot and token)
            core.S.push(part.acc, "career.segment", {"session": self.sess.json(part.acc)})

    def json(self, acc=None):
        out = {"number": self.number, "kind": self.kind, "location": self.location, "start": self.start,
               "state": self.state, "career": self.loaded, "commits": len(self.stored)}
        who = acc.id if acc is not None else self.acc.id
        if self.joins.get(who) and not self.boundary:   # (round LODGE2: only who comes back, only while it runs: the
            out["joins"] = self.joins[who]              # partner's game took it for its own cue after a regroup)
        if self.event:                          # round K15: a backcountry's event (4-11), for the client's texts
            out["event"] = self.event
        if len(self.parts) == 2:                # round K9: the careers by slot (both clients load both)
            out["careers"] = [part.loaded for part in self.parts]
        slot, token = self.tokens.get(who, (self.slot, None))
        if self.state == "running" and token is not None and not self.boundary:     # (over: nobody connects to it)
            out.update({"server": self.server, "slot": slot, "token": token.hex(),
                        "race_id": self.run_key, "wire_id": self.wire_id, "expires_ms": CTM_TOKEN_S * 1000})
        if self.boundary:
            out["boundary"] = {"kind": self.boundary[0], "arg": self.boundary[1], "location": self.boundary[2]}
        if self.result:
            out["result"] = self.result
        if who in self.records_by or who in self.xp_by:     # round K11: a co-op event: each player's own
            if self.records_by.get(who):
                out["records"] = dict(self.records_by[who])
            if self.xp_by.get(who) is not None:
                out["xp"] = self.xp_by[who]
            return out
        if self.records:                        # round K8: an event's run on its board (best, rank, new_best)
            out["records"] = dict(self.records)
        if self.xp is not None:
            out["xp"] = self.xp
        return out

    def run(self):
        """The segment's thread: the server's start, its log while it runs, its outcome, the session's next step."""
        try:
            self.launch()
        except OSError as e:
            with core.LOCK:
                self.state, self.why = "failed", f"the server did not start ({e})"
                core.log(f"ctm {self.sess.id}: segment {self.number}: {self.why}")
                self.sess.after(self)
            return
        up, busy, end = False, False, time.monotonic() + 90
        while self.proc.poll() is None and time.monotonic() < end and not up and not busy:
            try:
                with open(self.log_path, "rb") as f:
                    text = f.read()
                up = b"[net] server: listening on" in text
                busy = re.search(rb"\[net\] bind \S+ failed", text) is not None     # (another process's port)
            except OSError:
                pass
            time.sleep(0.02)
        if not up:
            if self.proc.poll() is None:
                self.proc.kill()
                self.proc.wait()
            with core.LOCK:
                self.state = "failed"
                self.why = f"the server did not start{f': port {self.port} is taken' if busy else ''}"
                core.log(f"ctm {self.sess.id}: segment {self.number}: the server did not start (see {self.log_path})")
                self.sess.after(self)
            return
        with core.LOCK:
            self.ready()
        self.live = achievement_live.of_segment(self)
        ahead = time.monotonic() + CTM_STANDBY_S if len(self.parts) == 2 and CTM_STANDBY else None
        while True:                             # (the store outside LOCK: its rule, LOCK never inside it)
            alive = self.proc.poll() is None
            for line in self.read_log():
                self.take(line)
            self.live.look()
            if self.sess.snapjoin:              # round K12b: a join not done in time: K12's regroup
                with core.LOCK:
                    self.sess.snapjoin_due(self)
            if not alive:
                break
            if ahead is not None and time.monotonic() >= ahead:
                ahead = None
                self.sess.standby_start(self)
            time.sleep(0.05 if self.boundary else 0.25)
        self.exit = self.proc.returncode
        self.sweep()
        career.CTM.store.meta_del(CTM_OPEN + self.run_key)  # round K15: all it wrote is stored or refused
        career_boards.ctm_record_event(self)    # round K8: an event's race, runs, kept log and XP (outside LOCK)
        if self.kind != "event" and records.RECORDS is not None and any(c["kind"] == "segment" for c in self.stored):
            try:                                # round ACHUB: free roam's counters (a crashed ride's count for nothing)
                with open(self.log_path, "rb") as f:
                    text = f.read().decode("ascii", "replace")
            except OSError:
                text = ""
            achievement_store.career_ride(records.RECORDS, self.run_key, text, [p.acc.id for p in self.parts])
        with core.LOCK:
            ended = any(c["kind"] == "segment" for c in self.stored)
            self.state = "done" if ended else "crashed"
            if not ended:
                self.why = (f"the server stopped (exit {self.exit}) without its end commit: the career stays at commit "
                            f"{self.last_seq} of the segment")
                if self.exit == races.CALLED_OFF_EXIT and not self.last_seq:    # (round CTMPOL1: nobody rode it)
                    self.why = "everyone left while it loaded"
            core.log(f"ctm {self.sess.id}: segment {self.number} {self.state}: exit {self.exit}, {len(self.stored)} "
                     f"commit(s) stored" + (f", {len(self.refused)} refused" if self.refused else "")
                     + (f"; {self.why}" if self.why else ""))
            self.sess.after(self)


def ctm_party_again(a, b):
    """Round K15, under LOCK: A and B ride a co-op segment together: a party again when neither is in one (one was gone
    past --member-timeout, or the hub restarted: parties are in memory only), so that after a Quit either finds the
    other on the career page ("Ride with ..."). Nothing for one in a lobby, or when one blocked the other."""
    if any(getattr(x, "party", None) is not None or getattr(x, "lobby", None) is not None for x in (a, b)) \
            or social.blocked_either(a.id, b.id):
        return
    parties.party_join(parties.Party(a), b, "the co-op session")
    social.social_mark(a.id)
    social.social_mark(b.id)


def ctm_server_start(folder, log_path, env, stdin=subprocess.DEVNULL):
    """A segment's server process on its FOLDER (with --sandbox: through race_sandbox.py), its log at LOG_PATH."""
    argv = [core.ARGS.exe]
    if core.ARGS.sandbox:
        ro = [os.path.dirname(os.path.abspath(env["SSX3_ISO"]))] if env.get("SSX3_ISO") else []
        argv = [sys.executable, "-I", core.ARGS.sandbox, "--race", folder] \
            + [x for p in ro + core.ARGS.sandbox_ro for x in ("--ro", p)] \
            + (["--optional"] if core.ARGS.sandbox_optional else []) + ["--", core.ARGS.exe]
    with open(log_path, "wb") as err:
        return subprocess.Popen(argv, env=env, stdout=subprocess.DEVNULL, stderr=err, stdin=stdin,
                                cwd=os.path.dirname(core.ARGS.exe))


class CtmStandby:
    """Round COFLOW: the server of a co-op session's next segment, started while the one before is ridden: it boots,
    hashes the disc's simulation files and waits on its standard input (pc/net/netgame.cpp PcNetServerStandby), with no
    port held. The segment that takes it writes its files into this folder, then its environment and "go"; nothing of
    the race is known to the server before that, which is after the segment before has ended and its commits are stored.
    One a session at most; the input's end (the hub's too) ends it."""

    def __init__(self, sess, seg):
        self.dir = os.path.join(core.ARGS.runs, f"ctm{sess.id}_{sess.number + 1:02d}_next_{seg.port}"
                                + time.strftime("_%Y%m%d-%H%M%S"))
        for name in ("server", "careers", "out"):
            os.makedirs(os.path.join(self.dir, name), exist_ok=True)
        open(os.path.join(self.dir, "server.ctl"), "w").close()
        self.env = dict(seg.env(self.dir), SSX3_SERVER_STANDBY="1")
        self.since = time.monotonic()
        self.proc = ctm_server_start(self.dir, os.path.join(self.dir, "server.log"), self.env, subprocess.PIPE)

    def take(self, env):
        """The race's environment ENV, then the word to go. @return False when the server is gone (a new one then)"""
        lines = [f"{k}={v}" for k, v in env.items() if self.env.get(k) != v] + [k for k in self.env if k not in env]
        try:
            if self.proc.poll() is not None or any("\n" in x for x in lines):
                raise OSError("it ended")
            self.proc.stdin.write("".join(x + "\n" for x in lines + ["go"]).encode())
            self.proc.stdin.close()
        except OSError as e:
            core.log(f"ctm: the server that waited (pid {self.proc.pid}): {e}: a new one")
            self.stop()
            return False
        return True

    def stop(self):
        """Ends the process (it holds nothing)."""
        try:
            self.proc.stdin.close()
        except OSError:
            pass
        if self.proc.poll() is None:
            self.proc.kill()
        self.proc.wait()

    def drop(self):
        """Not needed: the process ended, its folder (nothing of a race in it) deleted."""
        self.stop()
        shutil.rmtree(self.dir, ignore_errors=True)


class CtmSession:
    """Round K4: one player's solo CTM session (co-op: K12): its segments in order, the career's hash as stored, the
    next segment's place, and its state: waiting (for a CTM server port), starting (the new career job), running (a
    segment's server up), parked (no port held: the player's continue starts the next segment), ended."""

    def __init__(self, acc, character, partner=None, character2=None):
        career.CTM.next_id += 1                 # (round K15: never one again after the hub's restart: a client still
        career.CTM.store.meta_set("career_next_id", career.CTM.next_id)  # running took the new session's segments for
                                                                         # old ones)
        self.id, self.acc, self.character = career.CTM.next_id, acc, character
        self.partner, self.character2, self.hash2 = partner, character2, None     # round K9: a co-op session's
        self.state, self.port, self.number, self.hash = "waiting", None, 0, None
        self.segments, self.cur, self.next, self.why = [], None, None, ""
        self.started, self.leaving, self.note = time.time(), False, ""
        self.station, self.order, self.orders = None, None, 0     # round K6: parked at a station; the last order
        self.ready = {}                                     # round COSCREEN: account -> the segment whose
                                                            # results it is done with
        self.snapjoin = {}                                  # round K12b: account -> when its snapshot join began
        self.away, self.lodge, self.order_by = {}, {}, {}   # round K12: co-op members away (account -> dropped,
        self.rejoin = set()                                 # lodge, joining), a lodge's door, its orders; back next
        self.standby = None                                 # round COFLOW: the next segment's server, waiting
        self.shared = None                                  # round COLODGE: both in the lodge (lodge_open)
        self.came = {}                                      # ... account -> the career it came into its lodge with

    def members(self):
        """Round K9: the session's players (the partner too in co-op)."""
        return [self.acc] + ([self.partner] if self.partner is not None else [])

    def riders(self):
        """Round K12: the members who ride the next segment (not away: dropped, in the lodge, joining)."""
        return [a for a in self.members() if a.id not in self.away]

    def other(self, acc):
        return self.partner if acc is self.acc else self.acc

    def hash_of(self, acc):
        """Round K12: member ACC's career as stored (the host's, the partner's)."""
        return self.hash if acc is self.acc else self.hash2

    def char_of(self, acc):
        return self.character if acc is self.acc else self.character2

    def set_char(self, acc, ch):
        """Round K18: member ACC rides on as character CH (from the next segment)."""
        if acc is self.acc:
            self.character = ch
        elif acc is self.partner:
            self.character2 = ch

    def set_hash(self, acc, h):
        if acc is self.acc:
            self.hash = h
        elif acc is self.partner:
            self.hash2 = h

    def push_all(self):
        for a in self.members():
            core.S.push(a, "career.session", {"session": self.json(a)})

    def on_park(self, acc, loc):
        """Round K12, under LOCK: co-op member ACC parked in the running segment (CTM3_TECH.md 5.6): dropped (its
        client gone: it may rejoin, POST /v1/career/session/continue); the partner rides on."""
        if acc not in self.members():
            return
        self.away[acc.id] = "dropped"
        core.log(f"ctm {self.id}: {acc.name} dropped at location {loc}; {self.other(acc).name} rides on")
        self.push_all()

    def on_unpark(self, acc, part):
        """Round K12b, under LOCK: ACC's rider rides again in the running segment (its snapshot join). Round LODGE1:
        on another career than its own as stored (PART, the segment's: never seen; its commits would be refused), the
        regroup. @return False then"""
        if part.last_hash != self.hash_of(acc):
            core.log(f"ctm {self.id}: {acc.name} rides career {part.last_hash[:12]}, its own is at "
                     f"{self.hash_of(acc)[:12]}: the regroup")
            self.snapjoin.pop(acc.id, None)
            self.regroup(acc, "another career than its own", snapjoin=False)
            return False
        if self.snapjoin.pop(acc.id, None) is not None or self.away.get(acc.id) == "dropped":
            self.away.pop(acc.id, None)
            self.rejoin.discard(acc.id)
            core.log(f"ctm {self.id}: {acc.name} rides again in segment {self.cur.number if self.cur else 0}")
            self.push_all()
        return True

    def snapjoin_due(self, seg):
        """Round K12b, under LOCK: a snapshot join's member not riding again after CTM_SNAPJOIN_S (its game never
        came, or the server could not tell): K12's regroup, once."""
        for aid, t0 in list(self.snapjoin.items()):
            if time.monotonic() - t0 >= CTM_SNAPJOIN_S:
                del self.snapjoin[aid]
                who = next((a for a in self.members() if a.id == aid), None)
                if who is not None and seg is self.cur and seg.state == "running":
                    core.log(
                        f"ctm {self.id}: {who.name}'s snapshot join did not finish in {CTM_SNAPJOIN_S} s: the regroup")
                    self.regroup(who, "its snapshot join timed out", snapjoin=False)

    def regroup(self, acc, why, snapjoin=True):
        """Round K12, under LOCK: ACC (away, or a friend dropping in) rides again: the running world segment ends for
        the regroup (SSX3_CTL; the server waits at most 60 s for the staying rider's Big Challenge); after an event
        or a parked session, its next segment. Round K12b: a dropped member while the partner rides the world on
        joins the running segment from the partner's snapshot instead (the same token: its game connects; the
        server regroups itself when the join cannot run). @return the reply's word"""
        seg = self.cur
        how = self.away.get(acc.id)
        if (snapjoin and CTM_SNAPJOIN and how == "dropped"
                and self.state == "running"
                and seg is not None and seg.kind == "world" and seg.state == "running" and not seg.boundary
                and len(seg.parts) == 2
                and acc.id in seg.tokens):
            self.away[acc.id] = "snapjoin"
            seg.joins[acc.id] = seg.joins.get(acc.id, 0) + 1    # (its client takes the segment it left again)
            self.snapjoin[acc.id] = time.monotonic()
            self.rejoin.add(acc.id)             # (a fallback regroup: it rides the next segment)
            try:
                with open(os.path.join(seg.dir, "snapjoin.txt"), "a") as f:
                    f.write(f"slot {seg.tokens[acc.id][0]}\n")     # (a record: the server needs none)
            except OSError:
                pass
            core.log(
                f"ctm {self.id}: {acc.name} rejoins ({why}): joins segment {seg.number} from its partner's snapshot")
            core.S.push(acc, "career.segment", {"session": self.json(acc)})
            self.push_all()
            return "snapjoin"
        self.rejoin.add(acc.id)
        if self.away.get(acc.id) == "lodge":
            self.away[acc.id] = "joining"
        seg = self.cur
        if self.state == "running" and seg is not None and seg.kind == "world" and seg.state == "running":
            try:
                with open(os.path.join(seg.dir, "server.ctl"), "a") as f:
                    f.write("regroup\n")
            except OSError as e:
                core.log(f"ctm {self.id}: the regroup's control file: {e}")
            core.log(f"ctm {self.id}: {acc.name} rejoins ({why}): segment {seg.number} ends for the regroup")
        elif self.state == "parked":
            core.log(f"ctm {self.id}: {acc.name} rejoins ({why}): the parked session's next segment")
            self.state, self.why, self.station = "waiting", "", None
            career.CTM.queue.append(self)
            ctm_pool_step()
        else:
            core.log(f"ctm {self.id}: {acc.name} rejoins ({why}) after segment {seg.number if seg else 0}")
        self.push_all()
        return "regroup"

    def leave(self, acc, why):
        """Round K12, under LOCK: co-op member ACC leaves (CTM3_DESIGN.md 2.3: either leaves any time, the one left
        keeps riding solo): the session becomes the other's solo session (its host). The running segment rides on."""
        stay = self.other(acc)
        if acc is self.acc:
            self.acc, self.character, self.hash = self.partner, self.character2, self.hash2
        self.partner, self.character2, self.hash2, self.shared = None, None, None, None
        if stay.id in self.order_by:            # round COLODGE: the order of the one who stays is the session's now (its
            self.order = self.order_by.pop(stay.id)     # result moves the career on: ctm_shop)
        for d in (self.away, self.lodge, self.order_by):
            d.pop(acc.id, None)
        self.rejoin.discard(acc.id)
        if career.CTM.sessions.get(acc.id) is self:
            del career.CTM.sessions[acc.id]
        core.log(f"ctm {self.id}: {acc.name} left the co-op session ({why}); {stay.name} rides on solo")
        core.S.push(acc, "career.session", {"session": None})
        self.push_all()
        career.ctm_sessions_keep()

    def json(self, acc=None):
        mine = acc is None or acc is self.acc
        out = {"id": self.id, "state": "ending" if self.leaving and self.state == "running" else self.state,
               "character": self.character if mine else self.character2, "career": self.hash if mine else self.hash2,
               "segment": self.cur.json(acc) if self.cur is not None else None, "segments": len(self.segments)}
        if self.partner is not None:            # round K9: co-op: the other player and its rider
            other = self.partner if mine else self.acc
            me = acc if acc is not None else self.acc
            out["coop"] = {"partner": other.name, "slot": 0 if mine else 1, "look": achievement_store.look_json(other),
                           "character": self.character2 if mine else self.character}
            if self.shared is not None and self.state == "parked":      # round COLODGE: both in the lodge
                sh = self.shared
                out["coop"]["lodge"] = {
                    "you": {"menu": sh["menu"].get(me.id, ""), "ready": me.id in sh["ready"],
                            "from": sh["from"][me.id]},
                    "partner": {"menu": sh["menu"].get(other.id, ""), "ready": other.id in sh["ready"],
                                "here": other.id in sh["here"], "from": sh["from"][other.id],
                                "career": self.hash_of(other)}}
            if self.ready.get(other.id):        # round COSCREEN: done with that event's results
                out["coop"]["partner_ready"] = self.ready[other.id]
            if self.away.get(other.id):         # round K12: who is away (dropped, in the lodge, joining)
                out["coop"]["partner_away"] = ("joining" if self.away[other.id] == "snapjoin"   # (round K12b)
                                               else self.away[other.id])
            away = self.away.get(me.id)
            if away and away != "snapjoin" and self.state in ("running", "waiting", "starting"):
                # an away member's own view: parked (its Continue rejoins), its lodge's door at a lodge; no segment
                out["coop"]["away"] = away
                out["coop"]["runs"] = (self.cur.number if self.cur is not None and self.cur.state == "running"
                                       and not self.cur.boundary else 0)    # (round CTMDROP1: is it the one it left?)
                out["segment"] = None
                if away == "joining":
                    out["state"] = "waiting"
                else:
                    out["state"] = "parked"
                    out["why"] = "In the lodge" if away == "lodge" else "You dropped: your partner rides on"
                    if away == "dropped":
                        out["note"] = "Connection lost"
                    here = self.cur.where if self.cur is not None and self.cur.kind == "world" else (
                        self.cur.location if self.cur is not None else 17)
                    lodge = self.lodge.get(me.id)
                    out["next"] = {"kind": "world", "location": lodge["location"] if lodge else here, "start": -1}
                    if lodge:
                        out["station"] = self.station_of(me, lodge)
                    if self.order_by.get(me.id):
                        out["order"] = dict(self.order_by[me.id])
                return out
        if self.next is not None:
            out["next"] = dict(self.next)
        if self.why:
            out["why"] = self.why
        if self.state == "parked" and self.note:
            out["note"] = self.note
        if self.station is not None:
            out["station"] = self.station_of(acc or self.acc, self.station)
        if self.partner is not None and self.order_by.get((acc or self.acc).id):
            out["order"] = dict(self.order_by[(acc or self.acc).id])    # (round K12: each member's own order)
        elif self.order is not None:
            out["order"] = dict(self.order)
        return out

    def begin(self):
        """Under LOCK, the session admitted (its port): the first segment from the career, which the new career job
        makes first when the account has none (a thread: the job runs seconds)."""
        self.state = "starting"
        threading.Thread(target=self.first, daemon=True).start()

    def first(self):
        rows = []
        for a in self.members():                # (round K9: a co-op session's two careers)
            row = career.CTM.store.row(a.id)
            if row is None:
                ok, why = career.ctm_new_career(a)
                if not ok:
                    with core.LOCK:
                        self.end(f"no career: {why}")
                    return
                row = career.CTM.store.row(a.id)
            rows.append(row)
        row = rows[0]
        with core.LOCK:
            self.hash = row["hash"]
            if self.partner is not None:
                self.hash2 = rows[1]["hash"]
            own = json.loads(row["summary"])["account"]     # (round K18: the account's, whichever rider rides)
            hub = own.get("last_hub", 17)
            loc = hub if isinstance(hub, int) and 0 <= hub < CTM_LOCATIONS else 17
            if own.get("first_time"):       # round K14: the record's first time in the career (bFirstTimeWorldCircuit):
                loc = CTM_FIRST_RIDE        # Happiness, as the offline career's start (fereal.cpp: location 14)
            self.next = self.next or {"kind": "world", "location": loc, "start": -1}
            self.go()

    def standby_start(self, seg):
        """Round COFLOW, from SEG's thread, outside LOCK: the next segment's server starts now and waits (co-op)."""
        try:
            ahead = CtmStandby(self, seg)
        except OSError as e:
            core.log(f"ctm {self.id}: no server ahead of the next segment: {e}")
            return
        with core.LOCK:
            if self.cur is seg and self.state == "running" and self.standby is None and not career.CTM.closing:
                self.standby, ahead = ahead, None
        if ahead is not None:
            ahead.drop()

    def standby_drop(self):
        """Round COFLOW, under LOCK: no next segment for now: its server is not needed."""
        ahead, self.standby = self.standby, None
        if ahead is not None:
            ahead.drop()

    def go(self):
        """Under LOCK: the next segment's server (self.next) on the session's port."""
        n, self.next = self.next, None
        ahead, self.standby = self.standby, None
        self.state, self.why, self.station, self.order = "running", "", None, None
        self.order_by = {a: o for a, o in self.order_by.items() if self.away.get(a) == "lodge"
                         or o.get("state") == "running"}        # (round K15: the last visit's order said no more)
        self.cur = CtmSegment(self, n["kind"], n["location"], n["start"], n.get("skip"), n.get("event", 0),
                              ahead)
        self.segments.append(self.cur)
        if len(self.cur.parts) == 2:
            ctm_party_again(self.acc, self.partner)
        career.ctm_sessions_keep()
        threading.Thread(target=self.cur.run, daemon=True).start()

    def station_of(self, acc, st):
        """Round COLODGE: station ST in ACC's view: `from`, the career it came into that lodge with (what is new stays new
        when the partner has gone on without it, a restarted game included)."""
        h = self.came.get(acc.id) if self.shared is None else None       # (both in it: coop.lodge says it)
        return dict(st, **({"from": h} if h else {}))

    def lodge_open(self, loc, froms=None):
        """Round COLODGE, under LOCK: both riders are in the lodge at LOC (one asked at its door, the other said yes, or
        its player was gone): the session parked at that station, each with its own shop and orders, until both are ready
        (lodge_step). `from`: each career as it came in (the partner view's "new"); FROMS: a restarted hub's."""
        here = {a.id for a in self.members() if a.events is not None}
        froms = froms or {a: h for a, h in self.came.items() if self.away.get(a) == "lodge"}    # (still in it)
        self.away, self.lodge = {}, {}          # (one who had dropped or stayed in a lodge: it is in this one with it)
        self.snapjoin, self.rejoin = {}, set()
        self.park("in the lodge", {"kind": "world", "location": loc, "start": -1}, {"location": loc, "arg": 4},
                  {"from": {a.id: froms.get(a.id) or self.hash_of(a) for a in self.members()}, "menu": {},
                   "ready": set(), "here": here, "since": time.monotonic()})

    def lodge_call(self, acc, menu, ready, alone):
        """Round COLODGE, under LOCK: ACC is at MENU of the lodge, READY to go back or not; ALONE: it goes on without the
        partner. @return "" or why not"""
        sh, other = self.shared, self.other(acc)
        was = (sh["menu"].get(acc.id), acc.id in sh["ready"], acc.id in sh["here"])
        sh["menu"][acc.id] = menu
        sh["here"].add(acc.id)
        (sh["ready"].add if ready else sh["ready"].discard)(acc.id)
        if alone and not ready:
            return "Say you are ready first."
        if was != (menu, ready, True):
            if was[1] != ready:
                core.log(f"ctm {self.id}: {acc.name} is {'ready' if ready else 'not ready'} in the lodge")
            core.S.push(other, "career.session", {"session": self.json(other)})
        self.lodge_step(acc if alone else None)
        return ""

    def lodge_step(self, alone=None):
        """Round COLODGE, under LOCK: both ready and no order under way: back to the mountain, side by side at the
        lodge's door. ALONE: that member rides on; the other stays in the lodge (or is gone) and rejoins later."""
        sh = self.shared
        if sh is None or self.state != "parked":
            return
        going = [alone] if alone else self.members()
        if any(a.id not in sh["ready"] or (self.order_by.get(a.id) or {}).get("state") == "running"
               or (career.CTM.equip.get(a.id) or {}).get("state") == "running" for a in going):
            return
        st = self.station
        self.came = {a: h for a, h in sh["from"].items() if alone and a != alone.id}
        if alone:
            other = self.other(alone)
            here = other.id in sh["here"]
            self.away[other.id] = "lodge"       # (gone or not: its lodge is there when it is back)
            self.lodge[other.id] = dict(st)
            core.log(f"ctm {self.id}: {alone.name} rides on alone; {other.name} "
                     f"{'stays in the lodge' if here else 'is gone'}")
        else:
            core.log(f"ctm {self.id}: both are ready: out of the lodge")
        for a in self.members():
            parties.vote_withdraw(a)
        self.next = {"kind": "world", "location": st["location"], "start": -1 if alone else CTM_EVENT_SIT,
                     "skip": (st["arg"], st["location"])}
        self.state, self.why, self.station, self.shared = "waiting", "", None, None
        career.CTM.queue.append(self)
        self.push_all()
        ctm_pool_step()

    def lodge_sweep(self, now):
        """Round COLODGE, each second under LOCK: who is no longer there (its partner told: wait or go on) or back, and
        the waiting server's end after a long visit."""
        sh = self.shared
        for a in self.members():
            if a.id not in sh["here"] and a.events is not None:
                sh["here"].add(a.id)
                core.log(f"ctm {self.id}: {a.name} is back in the lodge")
                self.push_all()
            elif a.id in sh["here"] and a.events is None and now - a.seen > CTM_LODGE_GONE_S:
                sh["here"].discard(a.id)
                sh["ready"].discard(a.id)
                sh["menu"].pop(a.id, None)
                core.log(f"ctm {self.id}: {a.name} is gone from the lodge")
                self.push_all()
        if self.standby is not None and now - sh["since"] > CTM_LODGE_STANDBY_S:
            self.standby_drop()

    def park(self, why, nxt, station=None, shared=None):
        """Under LOCK: no segment until the player continues (POST /v1/career/session/continue); the port goes back.
        Round K6: STATION ({location, arg}: the world scripts' UserSelect, 4 a lodge door) opens the lodge's orders.
        Round K12: a co-op session parks whole: its members away ride again from the Continue (a member in the lodge
        keeps its lodge: the station's). Round COLODGE: SHARED: both in that lodge (lodge_open)."""
        lodge = next((self.lodge[a] for a in self.lodge if self.away.get(a) == "lodge"), None)
        if station is None and lodge is not None:
            station, nxt = dict(lodge), {"kind": "world", "location": lodge["location"], "start": -1}
        self.came = (dict(shared["from"]) if shared else
                     {a: h for a, h in self.came.items() if self.away.get(a) == "lodge"})
        self.away = {a: w for a, w in self.away.items() if w == "joining" and self.hash2 is None}
        self.lodge, self.rejoin, self.snapjoin = {}, set(), {}
        self.state, self.why, self.next, self.station = "parked", why, nxt, station
        self.note = next((t for k, t in CTM_NOTES if why.startswith(k)), "")    # round K15
        self.shared = shared
        if shared is None:
            self.standby_drop()
        ctm_port_give(self)
        core.log(f"ctm {self.id}: parked ({why}); next: {nxt['kind']} at location {nxt['location']}")
        career.ctm_sessions_keep()
        for a in self.members():
            core.S.push(a, "career.session", {"session": self.json(a)})
        ctm_pool_step()

    def end(self, why):
        """Under LOCK: the session is over (the career stays as stored)."""
        self.state, self.why, self.next = "ended", why, None
        self.standby_drop()
        ctm_port_give(self)
        core.log(f"ctm {self.id}: ended ({why})")
        for a in self.members():                # (round K9: both co-op players)
            core.S.push(a, "career.session", {"session": self.json(a)})
            if career.CTM.sessions.get(a.id) is self:
                del career.CTM.sessions[a.id]
        career.CTM.done.append(self)
        del career.CTM.done[:-16]
        career.ctm_sessions_keep()
        ctm_pool_step()

    def after(self, seg):
        """Under LOCK, segment SEG over: the next step (CTM3_TECH.md 3.3, 5.6). World: an event gate at a Race course
        -> its event; a Transport -> the world at its target; Quit -> the session ends; a station, a long pause, the
        drop, the hub's end, another event's gate -> parked. Event: its end or its Quit -> the world at its course; the
        drop -> parked. A crashed or failed server -> parked at the place last known (the career as last stored)."""
        if self.state == "ended" or seg is not self.cur:
            return
        if self.leaving:
            return self.end("the player left")
        self.snapjoin = {}                      # round K12b: a join not done by the segment's end: K12's way
        for aid in list(self.rejoin):           # round K12: who rejoins rides the next segment (a career to ride)
            if self.partner is None or aid != self.partner.id or self.hash2 is not None:
                self.away.pop(aid, None)
                self.lodge.pop(aid, None)
                self.rejoin.discard(aid)
        b = seg.boundary
        here = {"kind": "world", "location": seg.where if seg.kind == "world" else seg.location, "start": -1}
        if seg.state in ("crashed", "failed"):
            return self.park(seg.why, here)
        if career.CTM.closing:
            return self.park("the hub stops", here)
        if seg.kind == "world":
            kind, arg, loc = b if b else ("none", 0, seg.where)
            here["location"] = loc if 0 <= loc < CTM_LOCATIONS else here["location"]
            coop = len(self.riders()) == 2      # (round K12: a member away: the one who rides, solo)
            if kind == "event" and ctm_event_course(loc):   # (round K11: a co-op Race; K3d: solo Freestyle)
                self.next = {"kind": "event", "location": loc, "start": -1}
            elif kind == "transport" and 0 <= (arg & 0xFF) < CTM_LOCATIONS:
                self.next = ctm_transport_next(arg)
                if coop and (self.next["kind"] not in ("world", "event") or (self.next["kind"] == "event" and not
                             self.next.get("event", 0) and not ctm_event_course(self.next["location"]))):
                    # (K9; K11: an event too; K3d; K11b: co-op Freestyle and backcountry events: their segments, the
                    # server checked the host's record before its boundary)
                    self.next = {"kind": "world", "location": self.next["location"], "start": -1}
            elif kind == "regroup":             # round K12: a rider back, a friend dropping in: both at the place
                for a in [a for a in self.away if self.away[a] == "dropped"]:
                    del self.away[a]
                self.next = {"kind": "world", "location": here["location"], "start": -1}
            elif kind == "quit" and self.partner is not None:   # round K12: that player leaves; the other rides on
                who = next((x.acc for x in seg.parts if x.slot == arg), seg.acc)
                if who in self.members():
                    self.leave(who, "its Quit")
                if not self.riders():
                    return self.park("your partner left", here)
                self.next = here
            elif kind == "quit":
                return self.end("the player's Quit")
            elif kind == "event":
                return self.park(f"the event at location {loc} comes with a later round", here)
            elif kind == "station" and self.partner is not None and self.hash2 is not None and arg == 4 \
                    and loc in CTM_LODGES:
                return self.lodge_open(loc)     # round COLODGE
            elif kind == "station":
                return self.park("a station's menu", here, {"location": loc, "arg": arg})
            else:
                return self.park({"station": "a station's menu", "pause": "a long pause", "drop": "the rider dropped",
                                  "hub": "the hub's end"}.get(kind, f"the segment ended ({kind})"), here)
        else:
            kind = b[0] if b else "end"
            if kind == "drop":
                gone = [x.acc for x in seg.parts if b[1] >> x.slot & 1]     # (round K15: the absent slots, a bit each)
                if len(seg.parts) == 2 and len(gone) == 1 and gone[0] in self.members() and self.riders():
                    # a co-op event's drop: the partner rides on (the world at the course), the dropped one may rejoin
                    self.away[gone[0].id] = "dropped"
                    self.rejoin.discard(gone[0].id)
                    core.log(f"ctm {self.id}: {gone[0].name} dropped in the event; {self.other(gone[0]).name} rides on")
                    self.next = here
                    return self.go()
                return self.park("the rider dropped", here)
            if kind == "hub":
                return self.park("the hub's end", here)
            lost = [x.acc for x in seg.parts if seg.gone >> x.slot & 1 and x.acc in self.members()]
            if len(lost) == 1:                  # round CTMDROP1: the bot finished for it: it rejoins from the page,
                self.away[lost[0].id] = "dropped"           # and the partner does not wait for its load
                self.rejoin.discard(lost[0].id)
                core.log(f"ctm {self.id}: {lost[0].name} was gone at the event's end; {self.other(lost[0]).name} "
                         f"rides on")
            # (round K3e: a peak run's world goes on where it left the rider: its server's "career's location" line;
            # a run that missed its goal runs again from the top, a new segment, as the offline Retry reloads it,
            # up to CTM_RUN_TRIES in a row: the player's Quit from the pause menu goes to the world instead)
            tries = getattr(self, "run_tries", 0) + 1
            if kind == "end" and getattr(seg, "event", 0) >= 6 and CTM_RUN_MISSED_RE.match(seg.result or "") \
                    and tries < CTM_RUN_TRIES and self.riders():
                self.run_tries = tries
                self.next = {"kind": "event", "location": seg.location, "start": -1, "event": seg.event}
                return self.go()
            self.run_tries = 0
            if kind == "quit" and b[1] == CTM_VOTE_RESTART and self.riders():
                self.next = {"kind": "event", "location": seg.location, "start": -1, "event": getattr(seg, "event", 0)}
                return self.go()                # round COCHAL: both riders' Restart Event of a peak run
            if kind == "quit" and self.partner is not None and b[1] < CTM_VOTE_END:     # round COCHAL: a co-op rider's
                who = next((x.acc for x in seg.parts if x.slot == b[1]), None)          # Quit leaves the session; the
                if who in self.members():                                               # other rides on
                    self.leave(who, "its Quit")
            # (round COFLOW: two riders sit side by side at the location's ordinary start; alone, --ctm-event-exit's)
            self.next = {"kind": "world", "location": seg.where if 0 <= seg.where < CTM_LOCATIONS else seg.location,
                         "start": CTM_EVENT_SIT if len(self.riders()) == 2 else core.ARGS.ctm_event_exit}
        if not self.riders():                   # round K12: every member away (one dropped, one in the lodge)
            return self.park("nobody rides", here)
        self.go()


class CtmHub:
    """Round K4: the CTM side of the hub (--ctm): the store, the sessions by account, the CTM server pool."""

    def __init__(self, store, ports, cap):
        self.store, self.ports, self.cap = store, ports, cap
        self.sessions, self.done, self.queue = {}, [], []
        self.next_id, self.closing = store.meta("career_next_id") or 0, False
        self.job = threading.Lock()             # one new career job at a time
        self.tmpl_summary = None                # round K7: (hash, summary) of the new career template
        self.equip = {}                         # round K7: each account's last equip order (Customize)
        self.equips = 0
        self.making = set()                     # round K7: accounts whose new career Customize asked for
        self.pairs = {}                         # round K9: co-op requests waiting for the partner's, by account


def ctm_transport_next(arg):
    """Round K5: a Transport boundary's next segment. ARG = location | (start + 1) << 8 (16 bits: kNetMsgCareer's);
    start CTM_START_EVENT is the pause menu's Transport to an event: a Race course's event (CTM_RACE_COURSES) or a
    Freestyle course's (CTM_TRICK_COURSES, round K3d; CtmSession.after keeps co-op at the world there) is its event
    segment at once, as its gate would start it (a world spawned there starts past the gate); another event's place is
    the world at its location from the game's start (the rider rides to its gate). Round K3e: start
    CTM_START_EVENT_KIND + E (E 4-11) is backcountry event E's segment (a rival event at its backcountry, a peak run
    from its own peak's): {"event": E} beside the kind."""
    loc, start = arg & 0xFF, ((arg >> 8) & 0xFF) - 1
    if start == CTM_START_EVENT:
        if ctm_event_course(loc):
            return {"kind": "event", "location": loc, "start": -1}
        start = -1
    ev = start - CTM_START_EVENT_KIND           # round K3e: a backcountry's rival event, or the peak run from it
    if ev in CTM_PEAK_EVENTS and loc in CTM_BACKCOUNTRIES and (ev < 6 or loc == 14 + (ev - 6) % 3):
        return {"kind": "event", "location": loc, "start": -1, "event": ev}
    if ev in CTM_PEAK_EVENTS:
        start = -1
    return {"kind": "world", "location": loc, "start": start}


def ctm_port_take(sess):
    """Under LOCK: a CTM port for SESS (none free, or --max-ctm sessions running: False; it waits)."""
    used = {s.port for s in career.CTM.sessions.values() if s.port is not None}
    if len(used) >= career.CTM.cap:
        return False
    port = next((p for p in career.CTM.ports if p not in used), None)
    if port is None:
        return False
    sess.port = port
    return True


def ctm_port_give(sess):
    sess.port = None


def ctm_lodge_sweep(now):
    """Round COLODGE, each second (presence_tick, under LOCK): the shared lodges' riders still there."""
    if career.CTM is not None:
        for sess in {id(s): s for s in career.CTM.sessions.values()}.values():
            if sess.shared is not None and sess.state == "parked":
                sess.lodge_sweep(now)


def ctm_pool_step():
    """Under LOCK: the waiting sessions, oldest first, into the ports freed."""
    for sess in list(career.CTM.queue):
        if sess.state != "waiting":
            career.CTM.queue.remove(sess)
            continue
        if not ctm_port_take(sess):
            break
        career.CTM.queue.remove(sess)
        core.log(f"ctm {sess.id}: a CTM server port {sess.port} ({sess.acc.name})")
        if sess.hash is None:
            sess.begin()
        else:
            sess.go()
