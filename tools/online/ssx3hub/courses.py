"""What can be raced: SSX 3's course table (COURSES), its events and formats, a lobby's rules and their defaults, and the
rules' lines in a race descriptor. The client's copy of the table is pc/hub/hubtracks.cpp: change both together.
"""
import collections
import random
import re

from . import core, trackpacks


# ---- the service's state ---------------------------------------------------------------------------------------------

NAMES = ["Moby", "Kaori", "Allegra", "Mac", "Zoe", "Griff", "Elise", "Nate", "Psymon", "Viggo"]
# the SSX 3 race tracks online races use (round H3: the five race locations the descriptor takes, eBELocationID 0-4,
# the lobby picker's list; imported tracks are H6's). The client shows the game's own name for an SSX 3 location, so
# the titles here are the stub's log's only.
POOL = [{"pack": -1, "location": loc, "engine": "", "title": title, "mode": 0}
        for loc, title in enumerate(["Snow Jam", "BRA2", "CRA3", "DRA4", "ERA5"])]
# Round OM1a: the trick events' Showoff (--showoff LOC): (descriptor mode, event, name) by the location's event
SHOWOFF_EVENTS = {"slopestyle": (1, 1, "Slopestyle"), "bigair": (2, 3, "Big Air"), "superpipe": (3, 2, "Super Pipe")}


def showoff_event(loc):
    """The trick event of SSX 3 location LOC (5-7, 8-10, 11-13), or None."""
    return "slopestyle" if 5 <= loc <= 7 else "bigair" if 8 <= loc <= 10 else "superpipe" if 11 <= loc <= 13 else None


def showoff_track():
    """--showoff's track: the event's course, named "Event - Showoff" (memory: the format beside the event)."""
    ev = showoff_event(core.ARGS.showoff)
    mode, _, name = SHOWOFF_EVENTS[ev]
    return {"pack": -1, "location": core.ARGS.showoff, "engine": "", "title": f"{name} - Showoff", "mode": mode,
            "format": "showoff"}


# ---- round OL1b: a lobby's rules and Quick Match's defaults (docs/online/HUB.md section 25) ----
# The event follows the course: (descriptor mode, event) per event (MODES_ONLINE.md 1.1); which events each course runs
# is the track table's (round TB, below). Round EV (fork issue #19; MODES_ONLINE.md section 16): the backcountry (14-16)
# runs three events, its track's `mode` names which (the client's PcPackMode): Free Ride, a Race (the online race on the
# course the game's backcountry race rides) and Backcountry ("bcjam": the game's Rival Points event, Happiness Jam ...,
# a 300 s trick run; Jam or Showoff). Round FC (fork issue #27; MODES_ONLINE.md section 17): Free Ride runs on every
# SSX 3 course too (0-13: the course's gate to its finish, again and again): the table's courses offer it, and a
# course's track with mode 4 (PcPackMode's free ride, as the backcountry's) is its Free Ride.
# Round MR (fork issue #24; MODES_ONLINE.md section 18): the Marathon runs, the career's peak runs (path 0) from the
# backcountry's top, the table's Marathon rows: "peakrace" (the time run, a Race: mode 5, events 6-8) and "peakjam"
# (the points run, Jam or Showoff: mode 6, events 9-11); the event is the start's peak's (event_codes).
EVENT_CODES = {"race": (0, 0), "slopestyle": (1, 1), "bigair": (2, 3), "superpipe": (3, 2), "freeride": (4, 12),
               "bcjam": (6, 5), "peakrace": (5, 6), "peakjam": (6, 9)}
EVENT_NAMES = {"race": "Race", "slopestyle": "Slopestyle", "bigair": "Big Air", "superpipe": "Super Pipe",
               "freeride": "Free Ride", "bcjam": "Backcountry", "peakrace": "Marathon Race", "peakjam": "Marathon"}

# ---- round TB (fork issue #26): the lobby's track table (docs/online/HUB.md section 37) ----
# One row per SSX 3 track a private lobby offers: Course(location, type, peak, modes[, title]). The client's twin is
# pc/hub/hubtracks.cpp (kCourses, kTypes): the same rows in the same order; change both together (--self-test reads
# that file when the fork's tree is beside this script, and compares). A row with no modes is not offered (the
# client's browser hides it). TYPES: the client's PcHubTrackType order (a track's `type` on the wire is its key).
# TYPE_EVENTS: the event (EVENT_CODES' key) each mode runs on a track of that type ("jam" and "showoff" are a trick
# event's formats). TYPE_DEFAULT: a type's mode when a pick names none (the presets; the game's own event: Free Ride on
# the backcountry).
# Round FC (fork issue #27): "freeride" on every course's row; round MR (#24) adds the Marathon rows and events.
Course = collections.namedtuple("Course", "location type peak modes title", defaults=(None,))
MODES = ("race", "jam", "showoff", "freeride")
MODE_NAMES = {"race": "Race", "jam": "Jam", "showoff": "Showoff", "freeride": "Free Ride"}
TYPES = ("race", "slopestyle", "bigair", "superpipe", "backcountry", "marathon", "pack")
TYPE_NAMES = {"race": "Race", "slopestyle": "Slopestyle", "bigair": "Big Air", "superpipe": "Super Pipe",
              "backcountry": "Backcountry", "marathon": "Marathon", "pack": "Track Packs"}
TYPE_EVENTS = {"race": {"race": "race", "freeride": "freeride"},
               "slopestyle": {"jam": "slopestyle", "showoff": "slopestyle", "freeride": "freeride"},
               "bigair": {"jam": "bigair", "showoff": "bigair", "freeride": "freeride"},
               "superpipe": {"jam": "superpipe", "showoff": "superpipe", "freeride": "freeride"},
               "backcountry": {"race": "race", "jam": "bcjam", "showoff": "bcjam", "freeride": "freeride"},
               # round MR (fork issue #24): the peak runs; Free Ride from the run's top is the backcountry's
               "marathon": {"race": "peakrace", "jam": "peakjam", "showoff": "peakjam", "freeride": "freeride"},
               # round TO (alpha A7): a Track Packs track (no COURSES row: the box's catalogue, PACKS): its Race, its
               # Slopestyle as Jam or Showoff, its Free Ride
               "pack": {"race": "race", "jam": "slopestyle", "showoff": "slopestyle", "freeride": "freeride"}}
# Round BC1 (the user, 2026-12-22; HUB.md 88): the Track Packs courses that are not race courses, and the type whose
# events they run (TYPE_EVENTS): both games' Untracked are backcountry courses, SSX Tricky's Trick Tutorial a Big Air
# course. The one table here; the game's twin is pc/tracks/packs.cpp kCourseKinds (--self-test compares the two). Any
# other pack course is of type "pack". A lobby's pack track keeps the type "pack" on the wire.
PACK_KINDS = {"TRK_UNTRACK": "backcountry", "OG_UNTRACK": "backcountry", "TRK_TRICK": "bigair"}
PACK_KINDS_FEATURE = "packkinds"        # X-SSX3-Features' token: the client has those courses' events (0.9.11)


def pack_type(engine):
    """The type (TYPES) whose events Track Packs course ENGINE runs: PACK_KINDS', else "pack"."""
    return PACK_KINDS.get(engine, "pack")


TYPE_DEFAULT = {"race": "race", "slopestyle": "jam", "bigair": "jam", "superpipe": "jam", "backcountry": "freeride",
                "marathon": "race", "pack": "race"}
COURSES = [
    Course(0, "race", 1, ("race", "freeride")),                          # Snow Jam
    Course(1, "race", 1, ("race", "freeride")),                          # Metro-City
    Course(2, "race", 2, ("race", "freeride")),                          # Ruthless Ridge
    Course(3, "race", 2, ("race", "freeride")),                          # Intimidator
    Course(4, "race", 3, ("race", "freeride")),                          # Gravitude
    Course(5, "slopestyle", 1, ("jam", "showoff", "freeride")),          # R&B
    Course(6, "slopestyle", 2, ("jam", "showoff", "freeride")),          # Style Mile
    Course(7, "slopestyle", 3, ("jam", "showoff", "freeride")),          # Kick Doubt
    Course(8, "bigair", 1, ("jam", "showoff", "freeride")),              # Crow's Nest
    Course(9, "bigair", 2, ("jam", "showoff", "freeride")),              # Launch Time
    Course(10, "bigair", 3, ("jam", "showoff", "freeride")),             # Much-2-Much
    Course(11, "superpipe", 1, ("jam", "showoff", "freeride")),          # The Junction
    Course(12, "superpipe", 2, ("jam", "showoff", "freeride")),          # Schizophrenia
    Course(13, "superpipe", 3, ("jam", "showoff", "freeride")),          # Perpendiculous
    Course(14, "backcountry", 1, ("race", "jam", "showoff", "freeride")),  # Happiness
    Course(15, "backcountry", 2, ("race", "jam", "showoff", "freeride")),  # Ruthless
    Course(16, "backcountry", 3, ("race", "jam", "showoff", "freeride")),  # The Throne
    Course(14, "marathon", 1, ("race", "jam", "showoff", "freeride"), "Peak 1"),     # from Happiness (round MR)
    Course(15, "marathon", 2, ("race", "jam", "showoff", "freeride"), "Peak 2"),     # from Ruthless
    Course(16, "marathon", 3, ("race", "jam", "showoff", "freeride"), "All Peak"),   # from The Throne
]


def course_of(track, strict=False):
    """Round TB: the COURSES row of TRACK (an SSX 3 track: its location and `type`; with no type, the location's first
    row, as the client; STRICT: a type with no row there is None), or None (a Track Packs track, a location not
    offered)."""
    try:
        if int(track.get("pack", -1)) >= 0:
            return None
        loc = int(track.get("location", 0))
    except (TypeError, ValueError):
        return None
    rows = [c for c in COURSES if c.location == loc and c.modes]
    typ = track.get("type")
    hit = next((c for c in rows if c.type == typ), None)
    return hit if hit or (strict and typ is not None) else (rows[0] if rows else None)


def course_event(c, mode):
    """The event (EVENT_CODES' key) MODE runs on course row C, or None."""
    return TYPE_EVENTS.get(c.type, {}).get(mode) if mode in c.modes else None


def course_first(c):
    """Course row C's first mode in MODES' order (the client's bit order), or None."""
    return next((m for m in MODES if m in c.modes), None)


def course_default(c):
    """Course row C's mode when a pick names none: its type's default if offered, else its first."""
    return TYPE_DEFAULT.get(c.type) if TYPE_DEFAULT.get(c.type) in c.modes else course_first(c)


def pack_mode(event):
    """The client's PcPackMode a track carries for EVENT (its `mode`: 0 race, 4 free ride, 2 Big Air, else 1)."""
    return {"race": 0, "peakrace": 0, "freeride": 4, "bigair": 2}.get(event, 1)     # (round MR: peakrace a race's)


def lobby_mode(event, fmt):
    """Round TB: the lobby's mode (MODES) of EVENT with format FMT: Free Ride, a trick event's Jam or Showoff, else
    Race."""
    return "freeride" if event == "freeride" else ("showoff" if fmt == "showoff" else "jam") if event in TRICK \
        else "race"


def settings_line(settings):
    """Round TB: the lobby's next match as the log names it: "EVENT at LOC (TYPE MODE: mode M, event E); rules: ..."
    (hub_check's check_rules compares the race's descriptor with the last one before each start)."""
    track, event = settings["track"], track_event(settings["track"])
    c = course_of(track)
    mode = lobby_mode(event, settings["rules"].get("format"))
    code = event_codes(event, int(track.get("location", 0)))       # a Marathon run's: its start's peak's event
    return (f"{EVENT_NAMES[event]} at {track.get('location')} ({c.type if c else 'pack'} {mode}: mode {code[0]}, "
            f"event {code[1]}); rules: {'; '.join(rules_log(settings['rules'], event))}")


def event_locations():
    """Each event's locations, from the track table (the races 0-4 and 14-16, ...): every event some row offers."""
    out = {}
    for c in COURSES:
        for m in c.modes:
            e = TYPE_EVENTS.get(c.type, {}).get(m)
            if e and c.location not in out.setdefault(e, []):
                out[e].append(c.location)
    return {e: out[e] for e in EVENT_CODES if e in out}


EVENT_LOCATIONS = event_locations()
BACKCOUNTRY = tuple(c.location for c in COURSES if c.type == "backcountry")
QUEUE_EVENTS = ["race", "slopestyle", "bigair", "superpipe"]   # the client's PcHubEventKind 0-3 (no Free Ride)
QUEUE_PICKS_MAX = 8     # round MM (HUB.md 57): a search's picks (casual: Race, Jam and Showoff on 3 events = 7)
QUEUE_RNG = random.Random()     # round MM: a casual multi-pick search's keys in a random order (ties: a fair draw)
FREERIDE_STARTS = {14: 10, 15: 9, 16: 7}  # start points per location: Peak 1-3's backcountry (OF1, OF2)
TIMERS = (300, 600, 900, 1800, 0)   # Free Ride's timer choices, seconds (0: no limit)
TRICK = ("slopestyle", "bigair", "superpipe", "bcjam", "peakjam")
MARATHON = ("peakrace", "peakjam")      # round MR: the Marathon runs' events (one run: one heat, no AI)
# Round MH (fork issue #32): each Marathon run's clock in minutes, by event and start (14-16): a Race's is the server's
# shutoff (pc/net/marathon.cpp PcHook_marathon_lineup: Peak 1 30, Peak 2 45, All Peak 60; the career's goal was 13,
# 19 and 30), a Jam's its event's (720, 720 and 2,100 s). The race server's limit is the run's clock and 10 minutes
# more (Race.limit_minutes: the loading, the results).
MARATHON_CLOCK = {("peakrace", 14): 30, ("peakrace", 15): 45, ("peakrace", 16): 60,
                  ("peakjam", 14): 12, ("peakjam", 15): 12, ("peakjam", 16): 35}


def event_codes(event, loc):
    """The descriptor's (mode, event) of EVENT at SSX 3 location LOC: EVENT_CODES'; round MR: a Marathon run's event
    is its start's peak's (Peak 1's at 14, Peak 2's at 15, All Peak's at 16)."""
    mode, ev = EVENT_CODES[event]
    return (mode, ev + loc - BACKCOUNTRY[0]) if event in MARATHON and loc in BACKCOUNTRY else (mode, ev)


def track_event(track):
    """The event of TRACK (a lobby's or a match's): a Track Packs track's by its mode; an SSX 3 track's from the track
    table: its row's type and the track's `mode` (0 a race, 4 a free ride, else the type's trick event; a mode the type
    lacks: the row's first). Round EV: so a backcountry track's mode names its event."""
    if int(track.get("pack", -1)) >= 0:
        m = int(track.get("mode", 0))   # (round BC1: the trick mode's event is its course's kind's, by its own mode)
        ev = TYPE_EVENTS[pack_type(track.get("engine"))].get("jam")
        return ev if m in (1, 2) and pack_mode(ev) == m else \
            {1: "slopestyle", 2: "bigair", 4: "freeride"}.get(m, "race")
    c = course_of(track)
    if c is not None:
        if "mode" not in track:         # (round EV: no mode, the location's own: Free Ride on the backcountry)
            return course_event(c, course_default(c)) or "race"
        m = int(track.get("mode", 0))
        ev = TYPE_EVENTS.get(c.type, {}).get("race" if m == 0 else "freeride" if m == 4 else "jam")
        if ev is not None and any(TYPE_EVENTS[c.type].get(x) == ev for x in c.modes):
            return ev
        return course_event(c, course_first(c)) or "race"
    loc = int(track.get("location", 0))
    return "race" if loc < 14 else "freeride"


def is_backcountry(place):
    """PLACE (a track, or an SSX 3 location) is a backcountry course: Happiness, Ruthless or The Throne (14-16), or
    round BC1 a Track Packs course of that kind (both games' Untracked): the client's PcHubBackcountry."""
    if isinstance(place, dict):
        if int(place.get("pack", -1)) >= 0:
            return pack_type(place.get("engine")) == "backcountry"
        place = int(place.get("location", 0))
    return place in BACKCOUNTRY


def rules_default(event, fmt="jam", place=None):
    """PcHubRulesDefault: Quick Match's rules, and a new lobby's (D2, D7; main's: Big Air / Super Pipe 2 heats). Round
    HUI (fork issue #83; PcHubRulesAiDefault): AI riders on for a race, but off for the backcountry's Race (PLACE, a
    track or an SSX 3 location: is_backcountry). The client sends its `ai` (the host's choice, or this default) with
    every lobby's rules: this default is the service's own (presets, Race objects without rules, a client without
    it)."""
    fmt = (fmt if fmt in ("jam", "showoff") else "jam") if event in TRICK else ""
    ai = 1 if event == "race" and not is_backcountry(place) else 0
    return {"format": fmt, "heats": 2 if event in ("bigair", "superpipe") else 1, "heat_score": "best",
            "race_score": "points", "contact": 0 if fmt == "jam" else 1, "start": 0 if event == "freeride" else -1,
            "session": 600 if event == "freeride" else 0, "finish": 1, "ai": ai}


def rules_fit(rules, event, place):
    """PcHubRulesFit: RULES (a client's, maybe partial) kept to what EVENT takes at PLACE (a track, or an SSX 3
    location); the missing keys the defaults'."""
    rules = rules or {}
    r = rules_default(event, rules.get("format") or "jam", place)
    location = int(place.get("location", 0)) if isinstance(place, dict) else place
    for k in r:
        if k in rules and rules[k] is not None:
            r[k] = rules[k]
    try:
        r["heats"] = min(3, max(1, int(r["heats"])))
        r["contact"] = 1 if int(r["contact"]) else 0
        r["start"], r["session"], r["finish"] = int(r["start"]), int(r["session"]), 1 if int(r["finish"]) else 0
        r["ai"] = 1 if int(r["ai"]) and event == "race" else 0     # round PM (fork issue #49): a race's open slots
    except (TypeError, ValueError):
        raise core.Fail(400, "bad_request", "Bad rules.")
    r["heat_score"] = "total" if r["heat_score"] == "total" else "best"
    r["race_score"] = "time" if r["race_score"] == "time" else "points"
    if event in TRICK:
        r["format"] = "showoff" if r["format"] == "showoff" else "jam"
        if r["format"] == "jam":
            r["contact"] = 0                # round PM (fork issue #50): a Jam's riders are ghosts, no contact rule
    else:
        r["format"] = ""
    if event in MARATHON:
        r["heats"] = 1                      # round MR: one run down the peak (the race server's check)
    if event == "freeride":
        r.update({"heats": 1, "contact": 1})
        if not 0 <= r["start"] < FREERIDE_STARTS.get(location, 0):
            r["start"] = 0 if location in FREERIDE_STARTS else -1
        if r["session"] not in TIMERS:
            r["session"] = 600
        # round FZ (fork issue #80): the finish zones on or off on every course (FC and TO kept them on at 0-13 and 22):
        # on, a finish line offers the rider a reset to the start (MODES_ONLINE.md section 25)
    else:
        r.update({"start": -1, "session": 0, "finish": 1})
    return r


# ---- round HL2: only an event on its own courses (docs/online/HUB.md section 31, MODES_ONLINE.md section 1.1) ----
# SSX 3's own table: cBENewRaceInterface::getLocationDefaultGameEvent / getLocationDefaultGameMode
# (src/be/beintnewrace.cpp, matched): 0-4 race, 5-7 Slopestyle, 8-10 Big Air, 11-13 Super Pipe, 14-21 Free Ride
# (the hubs 17-21 have no start point of their own: not offered); the game's event and mode codes are EVENT_CODES
# (gameEventDB's iValidMode).
def course_events(loc):
    """The events SSX 3 location LOC runs online (every row of the track table there; round EV: the backcountry's
    three), or []."""
    return [e for e, locs in EVENT_LOCATIONS.items() if loc in locs]


def track_problem(track, event=None):
    """Round HL2: why TRACK (a lobby's) cannot be raced online with EVENT (a PcHubEventKind key, or None: the
    course's), in the player's words; None when it can. Round TB: the track table's row (its location and type) must
    offer the event."""
    if not isinstance(track, dict):
        return "That track is not valid."
    try:
        pack, loc = int(track.get("pack", -1)), int(track.get("location", 0))
    except (TypeError, ValueError):
        return "That track is not valid."
    if event is not None and event not in EVENT_CODES:
        return f"There is no event {event!r}."
    if pack >= 0:                       # round TO (alpha A7): the box's catalogue (PACKS) and what it offers there
        return trackpacks.pack_problem(track, event)
    title = track.get("title") or f"location {loc}"
    c = course_of(track, strict=True)
    if c is None:
        typ = track.get("type")
        if typ is not None and course_of(track) is not None:
            return f"{title} is not a {TYPE_NAMES.get(typ, typ)} track online."
        return f"Location {loc} is not an online course."
    runs = [course_event(c, m) for m in MODES if m in c.modes]
    if event is not None and event not in runs:
        return (f"{EVENT_NAMES[event]} doesn't run on {title}: it is a {TYPE_NAMES[c.type]} course "
                f"({', '.join(MODE_NAMES[m] for m in MODES if m in c.modes)}).")
    if event is not None and event != track_event(track):      # round EV: a backcountry track's mode is its event
        return f"{EVENT_NAMES[event]} on {title} needs the track's mode {pack_mode(event)}."
    return None


def mode_problem(track, rules):
    """Round TB: why the lobby's mode (TRACK's event with RULES' format: Race, Jam, Showoff, Free Ride) is not one its
    row of the track table offers, in the player's words; None when it is (or TRACK has no row: track_problem's)."""
    c = course_of(track)
    mode = lobby_mode(track_event(track), (rules or {}).get("format"))
    row = trackpacks.pack_row(track)            # round TO: a Track Packs track's modes are its catalogue row's
    if row is not None and mode not in row["modes"]:
        return f"{MODE_NAMES[mode]} doesn't run on {row['title']} ({trackpacks.PACK_NAMES[row['game']]})."
    if c is None or mode in c.modes:
        return None
    title = track.get("title") or f"location {c.location}"
    return f"{MODE_NAMES[mode]} doesn't run on {title}."


# Round HL2: the host launcher's lobby presets (ssx3_hub.bat / ssx3_hub_host.bat PRESET; --preset): a name, or keys as
# SSX3_HUB_TEST's rules: (event, loc, format, heats, score, contact, start, session, finish, ai), "/"-separated.
PRESETS = {"race": "event=race", "race-3heats": "event=race/heats=3/score=time",
           "slopestyle": "event=slopestyle/format=jam", "slopestyle-showoff": "event=slopestyle/format=showoff",
           "bigair": "event=bigair/format=jam", "bigair-showoff": "event=bigair/format=showoff",
           "superpipe": "event=superpipe/format=jam", "superpipe-showoff": "event=superpipe/format=showoff",
           "freeride": "event=freeride/session=300",
           # round FC: Free Ride on a course (Snow Jam; Crow's Nest, a Big Air course)
           "freeride-race": "event=freeride/loc=0/session=300", "freeride-bigair": "event=freeride/loc=8/session=300",
           # round EV: the backcountry's Race and Jam (Happiness: location 14)
           "bcrace": "event=race/loc=14", "bcjam": "event=bcjam/format=jam",
           "bcjam-showoff": "event=bcjam/format=showoff",
           # round MR: the Marathon runs (the table's Marathon rows: Peak 1, Peak 2, All Peak)
           "peak1race": "event=peakrace/loc=14", "peak2race": "event=peakrace/loc=15",
           "allpeaksrace": "event=peakrace/loc=16", "peak1jam": "event=peakjam/loc=14/format=jam",
           "peak2jam": "event=peakjam/loc=15/format=jam", "allpeaksjam": "event=peakjam/loc=16/format=jam",
           "peak1showoff": "event=peakjam/loc=14/format=showoff"}


def preset_settings(spec):
    """--preset SPEC (a PRESETS name, "K=V/K=V...", or @FILE of such lines, # comments): a lobby's {track, rules}.
    Raises ValueError with the reason."""
    spec = (spec or "").strip()
    if spec.startswith("@"):
        with open(spec[1:], encoding="utf-8", errors="replace") as f:
            spec = "/".join(x.split("#")[0].strip() for x in f if x.split("#")[0].strip())
    spec = PRESETS.get(spec.lower(), spec)
    kv = {}
    for part in filter(None, re.split(r"[/\s]+", spec)):
        k, sep, v = part.partition("=")
        if not sep or k not in ("event", "mode", "loc", "format", "heats", "score", "contact", "start", "session",
                                "finish", "ai"):
            raise ValueError(f"{part!r}: a preset is one of {', '.join(PRESETS)}, or keys event, mode, loc, format, "
                             "heats, score, contact, start, session, finish, ai (K=V, /-separated)")
        kv[k] = v
    event, mode = kv.get("event"), kv.get("mode")
    if event is not None and event not in EVENT_LOCATIONS:
        raise ValueError(f"event {event!r}: one of {', '.join(EVENT_LOCATIONS)}")
    if mode is not None and mode not in MODES:
        raise ValueError(f"mode {mode!r}: one of {', '.join(MODES)}")
    loc = int(kv["loc"]) if "loc" in kv else EVENT_LOCATIONS[event or "race"][0]
    # round TB: the location's first row of the track table; the event the preset names (round EV: a backcountry
    # track's mode names it), or its mode's, or the row's default mode's (Free Ride on the backcountry)
    c = course_of({"location": loc})
    if event is not None:       # round MR: the location's row that runs the event (a Marathon run: its own row)
        c = next((x for x in COURSES if x.location == loc and x.modes and event in TYPE_EVENTS[x.type].values()), c)
    if c is not None and mode is not None:
        if course_event(c, mode) is None:
            raise ValueError(f"{MODE_NAMES[mode]} doesn't run on location {loc} ({TYPE_NAMES[c.type]}).")
        event = course_event(c, mode)
    ev = event or (course_event(c, course_default(c)) if c is not None else "race")
    track = {"pack": -1, "location": loc, "engine": "", "title": "", "mode": pack_mode(ev),
             "type": c.type if c is not None else "race"}
    why = track_problem(track, event)
    if why:
        raise ValueError(why)
    event = track_event(track)
    rules = {"format": "showoff" if mode == "showoff" else kv.get("format", "jam")}
    for k in ("heats", "contact", "start", "session", "finish", "ai"):
        if k in kv:
            rules[k] = kv[k]
    if "score" in kv:
        rules["heat_score" if event in TRICK else "race_score"] = kv["score"]
    rules = rules_fit(rules, event, track)
    why = mode_problem(track, rules)            # round TB: a mode the track's row offers
    if why:
        raise ValueError(why)
    return {"track": track, "rules": rules}


def rules_lines(r, event):
    """The descriptor's lines of rules R (RACE.md section 2; round OL1a's keys and OF1's / OM1a's)."""
    if event == "freeride":
        return ["freeride 1", f"start {r['start']}", f"session {r['session']}", f"finish {r['finish']}"]
    lines = [f"format {r['format']}"] if event in TRICK else []
    lines.append(f"heats {r['heats']}")
    if event in TRICK:
        lines.append(f"heat_score {r['heat_score']}")
    elif event not in MARATHON:             # round MR: a Marathon Race is one heat (race_score is mode 0's)
        lines.append(f"race_score {r['race_score']}")
    if event in TRICK and r.get("format") == "jam":
        return lines                        # round PM (fork issue #50): a Jam has no contact line (always ghosts)
    return lines + [f"contact {r['contact']}"]


def rules_log(r, event):
    """The rules as the log names them (hub_check's check_rules): the descriptor's lines, and a race's AI riders
    (round PM, fork issue #49: "AI riders on|off", the descriptor's `ai` count: the open slots, or 0)."""
    return rules_lines(r, event) + ([f"AI riders {'on' if r.get('ai', 1) else 'off'}"] if event == "race" else [])
