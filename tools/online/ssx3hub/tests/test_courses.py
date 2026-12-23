"""The course table against the client's (pc/hub/hubtracks.cpp)."""
import os
import re
import types

from .. import core, courses


def tracks_self_test():
    """Round TB (fork issue #26): the track table against the client's, pc/hub/hubtracks.cpp (when the fork's tree is
    beside this script: tools/online/../../pc/hub): the same rows in the same order (location, type, peak, modes,
    title), the same types in the same order with the same event per mode and the same default mode."""
    path = os.path.join(core.HERE, "..", "..", "pc", "hub", "hubtracks.cpp")
    if not os.path.exists(path):
        print("tracks self-test: no pc/hub/hubtracks.cpp beside this script: the client's table not compared")
        return 0
    text = open(path, encoding="utf-8", errors="replace").read()
    bits = {"kRace": "race", "kJam": "jam", "kShowoff": "showoff", "kFreeRide": "freeride"}
    events = {"-1": None, "kPcHubEventRace": "race", "kPcHubEventSlopestyle": "slopestyle",
              "kPcHubEventBigAir": "bigair", "kPcHubEventSuperPipe": "superpipe", "kPcHubEventFreeRide": "freeride",
              "kPcHubEventBackcountryJam": "bcjam", "kPcHubEventMarathonRace": "peakrace",
              "kPcHubEventMarathonJam": "peakjam"}      # (a new event: add its PcHubEventKind here)
    fails = []
    rows = []
    for loc, typ, peak, modes, title in re.findall(r'^\s*\{(\d+), kPcHubType(\w+), (\d+), ([\w |]+), (0|"[^"]*")\},',
                                                   text, re.M):
        names = [x.strip() for x in modes.split("|") if x.strip() != "0"]
        if any(x not in bits for x in names):
            fails.append(f"row {loc}: modes {modes!r}")
        offered = [bits.get(x) for x in names]
        rows.append(courses.Course(int(loc), typ.lower(), int(peak), tuple(m for m in courses.MODES if m in offered),
                                   None if title == "0" else title.strip('"')))
    want = [courses.Course(c.location, c.type, c.peak, tuple(m for m in courses.MODES if m in c.modes), c.title)
            for c in courses.COURSES]
    for i in range(max(len(rows), len(want))):
        a, b = rows[i] if i < len(rows) else None, want[i] if i < len(want) else None
        if a != b:
            fails.append(f"row {i}: the client's {a}, the stub's {b}")
    types = re.findall(r'\{"([^"]+)", "(\w+)", kPcHubMode(\w+),\s*\{([^}]*)\}\}', text)
    if [t[1] for t in types] != list(courses.TYPES):
        fails.append(f"the types differ: client {[t[1] for t in types]}, the stub's {list(courses.TYPES)}")
    for name, key, default, evs in types:
        ev = [events.get(x.strip(), "?" + x.strip()) for x in evs.split(",")]
        mine = [courses.TYPE_EVENTS.get(key, {}).get(m) for m in courses.MODES]
        if ev != mine:
            fails.append(f"type {key}: the client's events {ev}, the stub's {mine}")
        if {"Race": "race", "Jam": "jam", "Showoff": "showoff", "FreeRide": "freeride"}.get(default) != \
                courses.TYPE_DEFAULT.get(key):
            fails.append(f"type {key}: the client's default mode {default}, the stub's {courses.TYPE_DEFAULT.get(key)}")
        if courses.TYPE_NAMES.get(key) != name:
            fails.append(f"type {key}: the client's name {name!r}, the stub's {courses.TYPE_NAMES.get(key)!r}")
    if len(set((c.location, c.type) for c in courses.COURSES)) != len(courses.COURSES):
        fails.append("two rows share a location and a type")
    for f in fails:
        print("tracks self-test FAILED:", f)
    print(f"tracks self-test: {'OK' if not fails else 'FAILED'} ({len(rows)} rows, {len(types)} types: the client's "
          "pc/hub/hubtracks.cpp and the stub's COURSES agree)" if not fails else "tracks self-test: FAILED")
    return 1 if fails else 0
