"""What this hub's race server can do, read once from its exe (server_keys): each mark is a text only a build with that
feature holds, so a hub never asks an older server for what it would refuse.
"""
import re

from . import core


PACK_KINDS_MARK = b"backcountry trick event (mode 6, event 5)"  # in a race server that runs those events (track.cpp)
TRACK_MARK = b"the race's imported track"       # round TN: in a race server that takes the descriptor's track line
OLD_JAM_REFUSAL = b"format jam takes 2-6 humans"    # a race server before round SJ (its Jam: 2-6 humans)
DROPIN_MARK = b"riders leave the hold"      # round HB3: in a race server whose drop-in launches the riders forward
DROPIN_HEATS_MARK = b"every heat drops in"  # round HB4: in a race server whose later heats and Marathon drop in too
DROPIN_TRICK_MARK = b"the trick event drops in"     # round DT: in a race server whose backcountry Jam / Showoff do too
FINISH_CLOCK_MARK = b"the finish clock starts"      # in a race server that ends a Race itself (round DR2)
MIN_HUMANS_MARK = b"a ranked match needs"       # round R2's race server (pc/net session.cpp's call-off line)
UBERS_MARK = b"the race's uber tricks"     # round DS: in a race server that takes "ubers" lines (its log's text)
# round HB3: a build id (host_build.py's: VERSION[.dev]+<fork8>[.local]) as the exe holds it, NUL-terminated
BUILD_ID_IN_EXE = re.compile(rb"(\d+\.\d+\.\d+(?:-[0-9A-Za-z.]+)?\+[0-9a-f]{8}[0-9A-Za-z.]*)\x00")
SERVER_KEYS = {}      # what server_keys found


def server_keys():
    """What the race server takes. Round OL1a's keys (heats, heat_score, race_score, contact) are sent until a server
    refuses one (the descriptor's parser refuses a key it does not know: "unknown key" in its log, before round OL1a):
    then they are held back (logged) and that race's server starts again (Race.refused_rules). Jam: the exe's own
    refusal ("format jam is not available yet", round OM1a) means it does not run Jam (round OM1b's). Round SJ: an
    exe with OLD_JAM_REFUSAL takes a Jam of 2-6 humans only ("jam_two": lineups()). Round HB3: "dropin" (the exe's
    DROPIN_MARK) and "builds", the build ids the exe holds (its own: a client of that build sends it as
    X-SSX3-Build). Round HB4: "dropin_heats" (the exe's DROPIN_HEATS_MARK: it takes "dropin 2"). Round DT:
    "dropin_trick" (the exe's DROPIN_TRICK_MARK: it takes "dropin 3")."""
    if not SERVER_KEYS:
        try:
            exe = open(core.ARGS.exe, "rb").read() if core.ARGS.exe else b""
        except OSError:
            exe = b""
        SERVER_KEYS["ol1a"] = True
        SERVER_KEYS["jam"] = b"format jam is not available yet" not in exe and bool(exe)
        SERVER_KEYS["jam_two"] = OLD_JAM_REFUSAL in exe      # round SJ: a server before SJ: a Jam of 2-6 only
        SERVER_KEYS["ubers"] = UBERS_MARK in exe             # round DS: the descriptor's ubers lines
        SERVER_KEYS["tracks"] = TRACK_MARK in exe            # round TN: the descriptor's track line (Track Packs)
        SERVER_KEYS["pack_kinds"] = PACK_KINDS_MARK in exe   # round BC1: both Untracked's and Trick Tutorial's events
        SERVER_KEYS["dropin"] = DROPIN_MARK in exe           # round HB3: the drop-in start as 0.8.2 rides it
        SERVER_KEYS["dropin_heats"] = DROPIN_HEATS_MARK in exe   # round HB4: every heat, and the Marathon (0.8.3)
        SERVER_KEYS["dropin_trick"] = DROPIN_TRICK_MARK in exe   # round DT: the backcountry Jam / Showoff (0.9.2)
        SERVER_KEYS["min_humans"] = MIN_HUMANS_MARK in exe   # round R2: a ranked match's min_humans and call-off
        SERVER_KEYS["finish_clock"] = FINISH_CLOCK_MARK in exe   # round DR2: it ends a Race itself (limit_minutes)
        # round HB3: its build id (not pc/net/nettest.cpp's input log's 0.0.0-test+00000000)
        SERVER_KEYS["builds"] = {m.decode() for m in BUILD_ID_IN_EXE.findall(exe) if not m.startswith(b"0.0.0-")}
        core.log(f"race server: Jam {'runs' if SERVER_KEYS['jam'] else 'not available yet (round OM1b)'}"
                 + (" (2-6 humans: a race server before round SJ)" if SERVER_KEYS["jam_two"] else ""))
    return SERVER_KEYS
