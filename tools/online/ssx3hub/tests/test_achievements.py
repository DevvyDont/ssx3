"""The achievements: each step just missed and just earned, the server's lines, what is stored, paid and served."""
import importlib.util
import io
import json
import os
import queue
import shutil
import struct
import sys
import tempfile
import time
import types

from .. import (
    accounts, achievement_list, achievement_store, achievements, admin, api, career, career_boards, career_store, core,
    fixture, internal_api, levels, lobbies, profiles, races, ranked_queue, records)

ME, MATE = 9600001, 9600002
GOLD, PLATINUM, SILVER, BRONZE = 1, 0, 2, 3     # (career_rec.MEDALS)
TOTALS = {"peaks": [0] * 6 + [1] * 6 + [2] * 5 + [-1] * 6, "collectibles": [25] * 17 + [0] * 6,
          "big_challenges": [5] * 16 + [8] + [0] * 6}


# ---- made-up events and careers ----

def event(ev="race", loc=0, place=1, value=180000, humans=2, riders=6, fmt="", engine=None, board="race-ara1",
          medal=None, mates=(), character=4, feats=None, friend=False, ahead=None, heats=1, ride=90000, idle=0,
          auto=0, left=0, outcome="finished", finished=1, why="", removed=False, no_shows=0, old=False):
    """A recorded event of ME (slot 0) as run_facts gets it: RIDERS in it, HUMANS of them players (MATES: the next
    ones' (character, medal)); ENGINE: a Track Packs course; FEATS: a heat's counters; AHEAD: the value of the rider one
    place ahead; OLD: from before the riding times."""
    race = {"event": ev, "location": loc, "pack": -1 if engine is None else 1, "engine": engine or "", "format": fmt,
            "humans": humans, "ai": riders - humans, "board": board, "board_why": why, "outcome": outcome, "epoch": "x",
            "season": "x", "kind": "ctm" if medal or mates else "open", "started_at": 0.0, "ended_at": 300.0}
    me = {"slot": 0, "account_id": ME, "character": character, "place": place, "finished": finished,
          "dnf": int(not finished), "auto": auto, "left_match": None if old else left, "no_show": 0,
          "ride_ms": None if old else ride, "bot_ms": 0, "idle_ms": idle, "time_ms": value, "score": value,
          "career": json.dumps({"medal": medal}) if medal else None}
    rows = [me]
    for s in range(1, riders):
        ch, m = mates[s - 1] if s <= len(mates) else (s % 10, None)
        rows.append(dict(me, slot=s, account_id=MATE + s if s < humans else None, place=s + 1, character=ch,
                         career=json.dumps({"medal": m}) if m else None,
                         no_show=int(s < humans and s >= humans - no_shows)))
    hs = []
    for h in range(1, heats + 1):
        hs.append({"heat": h, "slot": 0, "place": place, "value": value, "dnf": int(not finished), "auto": auto})
        if ahead is not None:
            hs.append({"heat": h, "slot": 1, "place": place - 1, "value": ahead, "dnf": 0, "auto": 0})
    by_heat = {h: feats for h in range(1, heats + 1) if h == 1 or race["kind"] == "open"} if feats is not None else {}
    return achievements.run_facts(race, ME, rows, hs, by_heat, friend, removed)


def career_bytes(medals=(), flakes=0, missions=0, peaks=1, visited=0, awards=0, top=0, ubers=0, items=(),
                 feats=(0,) * 8):
    """A made-up career (Zoe's record, its account part in all ten): MEDALS {score type: medal}, FLAKES collectibles
    over the 17 courses, MISSIONS Big Challenges, PEAKS open, VISITED and AWARDS as bits, TOP attributes at 55, UBERS
    owned, ITEMS owned, FEATS the eight highlights' levels."""
    CR = career_store.career_rec()
    r = bytearray(fixture.ctm_made_up_records(medals=dict(medals).items(), missions=missions))
    b = 4 * CR.RECORD
    for loc in range(17):
        struct.pack_into("<b", r, b + 4 + 12 * loc, min(25, max(0, flakes - 25 * loc)))
    struct.pack_into("<I", r, b + 0x278, (CR.PEAK2_LOCKED if peaks < 2 else 0) | (CR.PEAK3_LOCKED if peaks < 3 else 0))
    struct.pack_into("<I", r, b + 0xACC, visited)
    struct.pack_into("<I", r, b + 0xF28, awards)
    struct.pack_into("<8b", r, b + 0xBB8, *feats)
    r[b + 0xBDF:b + 0xBE6] = bytes([55] * top + [54] * (7 - top))
    for g, n in zip(CR.UBER_GRABS, CR.UBER_VARIANTS):
        mine = min(ubers, n - 2)
        ubers -= mine
        struct.pack_into("<HH", r, b + CR.TRICKS + 6 * g + 2, 0, sum(1 << v for v in range(2, 2 + mine)))
    struct.pack_into("<i", r, b + 0x28C, len(items))
    for k, i in enumerate(items):
        struct.pack_into("<hH", r, b + 0x290 + 4 * k, i, 2)
    return CR.share(bytes(r), 4)


def medals(n, medal, first=0):
    return {t: medal for t in range(first, first + n)}


def step_cases():
    """{(achievement, step): (just missed, just earned)}: each a dict of `events` (facts), `career` (bytes), `saves`
    ("mine" / "theirs": a saved replay)."""
    L, out = achievement_list.LISTS, {}

    def ev(aid, step, missed, earned):
        out[(aid, step)] = ({"events": missed}, {"events": earned})

    def car(aid, step, missed, earned):
        out[(aid, step)] = ({"career": career_bytes(**missed)}, {"career": career_bytes(**earned)})

    def count(aid, goals, *args, **kw):         # so many of the same event
        for s, n in enumerate(goals, 1):
            ev(aid, s, [event(*args, **kw)] * (n - 1), [event(*args, **kw)] * n)

    def each(aid, goals, events, miss=None):    # so many different ones (MISS: one that doesn't count)
        for s, n in enumerate(goals, 1):
            ev(aid, s, events[:n - 1] + ([miss or event(finished=0)] if n == 1 else events[:1]), events[:n])

    def feat(aid, goals, key):                  # a counter, in two events
        for s, n in enumerate(goals, 1):
            ev(aid, s, [event(feats={key: 1}), event(feats={key: n - 2})], [event(feats={key: 1}), event(
                feats={key: n - 1})])
    car("first-chair", 1, {"medals": {13: GOLD}}, {"medals": {12: BRONZE}})
    car("going-up", 1, {"peaks": 1}, {"peaks": 2})
    car("going-up", 2, {"peaks": 2}, {"peaks": 3})
    for s, n in enumerate((5, 13, 26), 1):
        car("trophy-shelf", s, {"medals": medals(n - 1, BRONZE)}, {"medals": medals(n, BRONZE)})
    car("no-hard-feelings", 1, {"medals": {6: GOLD, 7: SILVER}}, {"medals": {6: GOLD, 7: GOLD}})
    car("no-hard-feelings", 2, {"medals": {**medals(6, GOLD, 6), 11: SILVER}}, {"medals": medals(6, GOLD, 6)})
    car("long-way-down", 1, {"medals": {0: SILVER, 6: GOLD}}, {"medals": {0: GOLD}})
    car("long-way-down", 2, {"medals": {**medals(6, GOLD), 5: SILVER}}, {"medals": medals(6, GOLD)})
    for s, n in enumerate((1, 10, 20), 1):
        car("precious-metal", s, {"medals": {**medals(n, PLATINUM, 6), 6: GOLD}}, {"medals": medals(n, PLATINUM, 6)})
    for s, n in enumerate((50, 200, 425), 1):
        car("pocketful-of-snow", s, {"flakes": n - 1}, {"flakes": n})
    for s, n in enumerate((10, 40, 88), 1):
        car("dare-accepted", s, {"missions": n - 1}, {"missions": n})
    car("every-corner", 1, {"visited": 0x3FFFFF & ~(1 << 20) | 1 << 25}, {"visited": 0x3FFFFF})
    own = lambda p: sum(1 << 5 + 3 * t + p for t in range(4))       # noqa: E731
    car("four-of-a-kind", 1, {"awards": own(0) & ~(1 << 5) | 31}, {"awards": own(0)})
    car("four-of-a-kind", 2, {"awards": own(0) | own(2)}, {"awards": own(0) | own(1) | own(2)})
    car("fully-tuned", 1, {"top": 6}, {"top": 7})
    for s, n in enumerate((12, 34), 1):
        car("signature-moves", s, {"ubers": n - 1}, {"ubers": n})
    for s, n in enumerate((25, 100, 120), 1):   # (the made-up lodge sells Zoe 100-219; 7 is not sold)
        car("walk-in-closet", s, {"items": [7] + list(range(100, 99 + n))}, {"items": range(100, 100 + n)})
    full = dict(medals={**medals(12, BRONZE), **medals(14, GOLD, 12)}, flakes=425, missions=88, feats=(3,) * 8)
    car("whole-mountain", 1, dict(full, missions=87), full)
    for s in (1, 2, 3):
        car("all-rounder", s, {"feats": (3,) * 7 + (s - 1,)}, {"feats": (s,) * 8})
    gold, other = event(medal="gold"), event(medal="gold", character=5)
    for s, n in enumerate((10, 100), 1):
        ev("one-trick", s, [gold] * (n - 1) + [other, event(medal="silver")], [gold] * (n - 1)
           + [event(medal="platinum")])
    ev("out-of-the-gate", 1, [event(finished=0)], [event()])
    count("podium-regular", (10, 50, 200), place=3, riders=4)
    each("clean-sweep", (1, 8), [event(loc=int(k)) for k in L["machine_s"]], event(place=2))
    each("quicker-than-the-machine", (3, 8), [event(loc=int(k), value=v * 1000 - 1)
                                                      for k, v in L["machine_s"].items()])
    clean = dict(feats={"falls": 0, "resets": 0})
    ev("not-a-scratch", 1, [event(feats={"falls": 1}), event(feats={"resets": 1}), event()], [event(**clean)])
    five = [event(loc=k, **clean) for k in range(4)]
    ev("not-a-scratch", 2, five + five, five + [event(engine="TRK_GARI", board="x", **clean)])
    for s in (1, 2, 3):
        ev("peak-to-peak", s, [event("peakrace", loc) for loc in range(14, 13 + s)] + [event("peakjam", 16)],
           [event("peakrace", 13 + s)])
    each("mountain-guide", (10, 26), [event(board=b) for b in L["boards"]])
    ev("speed-trap", 1, [event(feats={"top_cms": 3194}), event("slopestyle", 5, feats={"top_cms": 9999})],
       [event(feats={"top_cms": 3195})])
    ev("photo-finish", 1, [event(place=2, value=180500, ahead=180000)], [event(place=2, value=180499, ahead=180000)])
    ev("feet-off-the-board", 1, [event(feats={"ubers": 0})], [event(feats={"ubers": 1})])
    ev("touch-snow", 1, [event(feats={"snow": 0})], [event(feats={"snow": 1})])
    for s, n in enumerate((3, 12, 24), 1):
        bits = (1 << n) - 1
        ev("field-guide", s, [event(feats={"monsters": bits >> 1})] * 2, [event(feats={"monsters": bits & 0x555555}),
                                                                          event(feats={"monsters": bits & 0xAAAAAA})])
    for s, n in enumerate((100000, 500000, 1000000), 1):
        ev("seven-figures", s, [event("bigair", 8, value=n - 1)] * 2, [event("bigair", 8, value=n)])
    bar = [event("slopestyle", int(k), value=v + 1) for k, v in L["gold_scores"].items()]
    for s, n in enumerate((3, 9), 1):
        ev("raise-the-bar", s, bar[:n - 1] + [event("slopestyle", int(k), value=v)
                                            for k, v in L["gold_scores"].items()], bar[:n])
    for s, n in enumerate((10**6, 10**7, 10**8), 1):
        ev("point-machine", s, [event("bigair", 8, value=n // 2), event("bigair", 8, value=n // 2 - 1)],
           [event("bigair", 8, value=n // 2, heats=2)])
    count("jam-session", (10, 50), "bigair", 8, fmt="jam")
    feat("hours-aloft", (600000, 3600000, 18000000), "air_ms")
    feat("iron-road", (100000, 1000000, 10000000), "rail_cm")
    free = lambda ms, loc=0, **kw: event("freeride", loc, humans=1, riders=1, ride=ms, **kw)    # noqa: E731
    ev("fresh-snow", 1, [free(599999)], [free(600000)])
    for s, n in enumerate((3600000, 18000000, 36000000), 1):
        ev("freerider", s, [free(n // 2), free(n // 2 - 1)], [free(n // 2)] * 2)
    ev("every-run-on-the-map", 1, [free(120000, k) for k in range(16)] + [free(119999, 16)],
       [free(120000, k) for k in range(16)] + [free(60000, 16)] * 2)
    way = "".join("[feat] slot 0 at location {}, tick {}, by {}\n".format(*x)
                  for x in ((16, 0, "start"), (4, 9000, "ride"), (17, 20000, "{}")))
    for k, by in enumerate(("transport", "ride")):
        ride = achievements.freeride_facts({"humans": 1}, {"ride_ms": 300000},
                                           achievements.way_lines(way.format(by), 21000)[0], 16)
        out.setdefault(("one-long-line", 1), []).append({"events": [ride]})
    for s, n in enumerate((5, 15), 1):
        ev("postcards", s, [], [])              # (no lookouts yet: nothing gives them)
    ev("shared-chair", 1, [event(humans=1), event(humans=2, no_shows=1)], [event(humans=2)])
    both = [event("race" if k < 8 else "slopestyle", k, medal="silver", mates=[(3, "gold")]) for k in range(15)]
    for s, n in enumerate((1, 5, 15), 1):
        ev("rope-team", s, both[:n - 1] * 2 + [event(loc=20, medal="gold", mates=[(3, None)])], both[:n])
    a, b = achievements.career_sessions.CTM_RIVALS[1]
    ev("old-friends", 1, [event(loc=15, medal="gold", character=a, mates=[((b + 1) % 10, "gold")]),
                          event(loc=14, medal="gold", character=a, mates=[(b, "gold")])],
       [event(loc=15, medal="gold", character=a, mates=[(b, "gold")])])
    for s, n in enumerate((5, 25), 1):
        ev("carpool", s, [event(friend=True)] * (n - 1) + [event()], [event(friend=True)] * n)
    count("good-sport", (5, 25), "bigair", 8, fmt="showoff", place=2)
    ev("full-house", 1, [event(humans=5), event(humans=6, no_shows=1)], [event(humans=6)])
    count("regular-business", (10, 100, 1000), place=6)
    runs = lambda m: [[("sum", "drop-ft", -(-m * 10000 // 3048))]]      # noqa: E731 (feet to just M metres)
    for s, n in enumerate((8849, 88490, 884900), 1):
        ev("everest-and-back", s, runs(n - 1), runs(n))
    each("whole-cast", (10,), [event(character=c) for c in range(10)])
    out[("home-movies", 1)] = ({"saves": "theirs"}, {"saves": "mine"})
    for aid, game, timed in (("tricky-tourist", "tricky_courses", "TRK_TRICK"), ("class-of-2000", "ssx_courses", "")):
        jams = [event("bigair", engine=e, board=e) for e in L[game]]
        each(aid, (1, len(jams)), jams)
        runs_ = jams + [event(engine=e, board=e) for e in L[game] if e != timed]
        ev(aid, 3, runs_[:-1] + [event(engine="TRK_OTHER")], runs_)
    for aid, game in (("tricky-machine", "machine_tricky_s"), ("ssx-machine", "machine_ssx_s")):
        all_ = [event(engine=e, board=e, value=(v or 100) * 1000 - 1) for e, v in L[game].items()]
        each(aid, (3, len(all_)), sorted(all_, key=lambda f: ("beat-machine" not in [x[1] for x in f])))
    pairs = [[event(engine=e, board=e) for e in p] for p in L["both_courses"]]
    for s, n in enumerate((1, 8), 1):
        ev("then-and-now", s, sum(pairs[:n], [])[:-1], sum(pairs[:n], []))
    return out


def steps_self_test(check):
    """Every step of every achievement just missed and just earned, from what an event or a career records. What can't
    be earned yet is checked to stay so, and to work once its number is set."""
    db = records.RECORDS.db
    db.execute("INSERT OR REPLACE INTO meta VALUES (?, ?)", (achievements.SOLD_META,
                                                             json.dumps({"zoe": list(range(100, 220))})))

    def done(aid, world):
        agg = {}
        for f in world.get("events", ()):
            achievements.apply(agg, f)
        db.execute("DELETE FROM careers")
        db.execute("DELETE FROM replay_saves")
        if "career" in world:
            CR, r = career_store.career_rec(), world["career"]
            db.execute("INSERT INTO careers VALUES (?, 0, 'x', 1, ?, '', 1, 'h', ?, 0)",
                       (ME, r, json.dumps(CR.summary_of(r, {}, TOTALS))))
        if "saves" in world:
            db.execute("INSERT INTO replay_saves VALUES (?, ?, 0)", (world["saves"], ME))
        return achievements.progress(achievements.Ctx(db, ME, agg), aid)[0]
    for code, who in (("mine", ME), ("theirs", MATE)):
        db.execute("INSERT INTO replays (code, run_key, created_at, expires_at) VALUES (?, ?, 0, 1)", (code, code))
        db.execute("INSERT INTO race_riders (run_key, slot, account_id) VALUES (?, 0, ?)", (code, who))
    every = {(a["id"], s) for a in achievement_list.ACH.values() for s in range(1, len(a["steps"]) + 1)}
    cases = step_cases()
    check(f"steps: a case for each ({sorted(every ^ set(cases))})", every == set(cases))
    later = {("postcards", 1), ("postcards", 2), ("tricky-machine", 2), ("ssx-machine", 2)}
    for key, (missed, earned) in cases.items():
        aid, step = key
        m, e = done(aid, missed), done(aid, earned)
        want = (0, 0) if aid == "postcards" else (step - 1, step - 1 if key in later else step)
        check(f"steps: {aid} {step}: {m} done just short of it, {e} with it (wanted {want})", (m, e) == want)
    # the numbers still to be set, set: the three courses without a machine's time
    keep = dict(achievements.PACK_MS)
    achievements.PACK_MS.update({k: 100000 for k, v in keep.items() if not v})
    again = step_cases()
    for key in sorted(later - {("postcards", 1), ("postcards", 2)}):
        m, e = (done(key[0], w) for w in again[key])
        check(f"steps: {key} once its number is set ({m}, {e})", (m, e) == (key[1] - 1, key[1]))
    achievements.PACK_MS.clear()
    achievements.PACK_MS.update(keep)
    for t in ("careers", "replay_saves", "replays", "race_riders"):
        db.execute(f"DELETE FROM {t}")
    db.execute("DELETE FROM meta WHERE key = ?", (achievements.SOLD_META,))
    return len(cases)


def rules_self_test(check):
    """What counts for nothing, and the server's lines."""
    def adds(facts):
        agg = {}
        achievements.apply(agg, facts)
        return {k for k in agg if not k.startswith("o-")}
    air = {"air_ms": 5, "hands_ms": 30000}
    check("counts: an event does", {"events", "air", "podiums"} <= adds(event(feats=air)))
    for what, kw in (("a test event", dict(why=levels.XP_TEST_RACE + " x")), ("a crash", dict(outcome="crashed")),
                     ("a rider who left", dict(left=1)), ("AUTO at the finish", dict(auto=1, left=1)),
                     ("a run a moderator took off", dict(removed=True)),
                     ("hands off two thirds of it, by the server's count",
                      dict(feats={"hands_ms": 29999, "air_ms": 5})),
                     ("idle two thirds of it, without one", dict(ride=44999, idle=90000))):
        got = adds(event(**dict({"feats": {"air_ms": 5}}, **kw)))
        check(f"counts: {what} gives nothing ({got})", not got)
    check("counts: a third with the hands on does; an event from before the times too",
          "events" in adds(event(feats={"hands_ms": 30000})) and "events" in adds(event(ride=45000, idle=90000))
          and "events" in adds(event(old=True)))
    check("counts: a podium needs a field of four, a sweep six, without the no-shows",
          "podiums" not in adds(event(riders=3)) and "podiums" not in adds(event(riders=4, no_shows=1))
          and "won-races" not in adds(event(riders=5)) and "won-races" in adds(event()))
    check("counts: a host's end keeps the heats, not the event", adds(event(outcome="ended")) >= {"boards"}
          and "events" not in adds(event(outcome="ended")))
    clean = {"falls": 0, "resets": 0}
    check("counts: a career Race's counters are one for its three heats; a match's are one each",
          "scratch" in adds(event(heats=3, medal="gold", feats=clean))
          and "scratch" in adds(event(heats=3, feats=clean))
          and "scratch" not in adds(event(heats=3, medal="gold", feats={"falls": 1})))
    text = ("[feat] heat 1 slot 0: hands_ms 10, air_ms 20, monsters 1f, new_key 7, falls 0\n"
            "[feat] heat 1 slot 1: hands_ms 1, air_ms oops, rail_cm -4, snow 2\n"
            "[feat] heat 1 slot 0: hands_ms 60000, air_ms 9000, monsters 3F, falls 1, resets 2, top_cms 2400\n"
            "[feat] heat 2 slot 0: hands_ms 5\n[feat] heat x slot 0: hands_ms 5\n"
            "[feat] slot 0 at location 16, tick 0, by start\n[feat] slot 0 at location 4, tick 600, by ride\n"
            "[feat] slot 1 at location 2, tick 0, by start\n[feat] slot 0 at location 16, tick 1200, by transport\n")
    check("lines: a heat's last one counts, in hex what is, unknown and broken values skipped",
          achievements.feat_lines(text) == {
              1: {0: {"hands_ms": 60000, "air_ms": 9000, "monsters": 63, "falls": 1, "resets": 2, "top_cms": 2400},
                  1: {"hands_ms": 1, "snow": 2}}, 2: {0: {"hands_ms": 5}}})
    check("lines: where they rode", achievements.way_lines(text, 1800) == {
        0: {"ms": {"16": 20000, "4": 10000}, "long": 0}, 1: {"ms": {"2": 30000}, "long": 0}})
    # a Quit's last packets say "is back" and the goodbye again; a rider who rejoined is there
    gone = ("[net] server: slot 0 said goodbye\n[net] server: slot 0: a goodbye: the bot drives it from tick 900\n"
            "[net] server: slot 0 is back (the bot drives until the handover)\n[net] server: slot 0 said goodbye\n"
            "[net] server: slot 1 is absent (silent 1000 ms)\n[net] server: slot 1: silent: the bot drives it from "
            "tick 700\n")
    back = "[net] server: slot 1 is back (the bot drives until the handover)\n"
    check("lines: who is gone, and since when", levels.away_lines(gone) == {0: 900, 1: 700}
          and levels.away_lines(gone + back) == {0: 900} and levels.away_lines("") == {})
    check("lines: where a rider who left rode", achievements.way_lines(text + gone + back, 1800) == {
        0: {"ms": {"16": 10000, "4": 5000}, "long": 0}, 1: {"ms": {"2": 30000}, "long": 0}})
    quit_free = event("freeride", humans=1, riders=1, ride=600000, left=1, auto=1, outcome="ended",
                      feats={"hands_ms": 500000, "air_ms": 4000})
    check("a Free Ride counts until its rider left", ("sum", "freeride", 600000) in quit_free
          and ("sum", "air", 4000) in quit_free)
    check("lines: none", achievements.feat_lines("") == {} and achievements.way_lines("") == {})


def list_self_test(check):
    """The list: 49 and 5, 98 steps, 28,100 XP; every reward named once, with an id fit for the unlocks."""
    main_ = [a for a in achievement_list.ACH.values() if a["bar"] == "main"]
    xp = sum(achievement_list.step_xp(a["id"], s + 1) for a in main_ for s in range(len(a["steps"])))
    n = (len(main_), sum(len(a["steps"]) for a in main_), xp, len(achievement_list.ACH))
    check(f"list: 49 achievements, 98 steps, 28,100 XP, 5 more for the Track Packs {n}", n == (49, 98, 28100, 54))
    check("list: a rule for each", set(achievements.RULES) == set(achievement_list.ACH))
    ids = list(achievement_list.REWARDS)
    check("list: the rewards' ids", all(k in ("title", "frame", "banner", "trail", "nameplate", "mark", "card")
                                        and i == i.lower() and " " not in i for k, i in ids))


# ---- stored, paid, served ----
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "gen_achievements.py")
    if os.path.exists(os.path.join(os.path.dirname(path), "..", "..", "pc", "hub", "hub.h")):   # (not on a server)
        spec = importlib.util.spec_from_file_location("gen_achievements", path)
        gen = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(gen)
        wrong = gen.check()
        check(f"the game's tables agree with the list (tools/online/gen_achievements.py): {wrong}", not wrong)


def dump(db, tables):
    return {t: [tuple(r) for r in db.execute(f"SELECT * FROM {t} ORDER BY 1, 2")] for t in tables}


def achievements_self_test():  # noqa: C901
    """Round ACHUB (ACHIEVEMENTS.md, HUB.md 96): each step just missed and just earned; what counts for nothing; the
    server's [feat] lines; then events through the hub's own path: a step paid once, in race.results and told until
    the game has shown it; the same again from the records; a void, its undo, a removed run; the API, the prefs, the
    look; the career's steps kept through a wipe and gone with a set-back; an older file's history as one message, a
    second start that changes nothing, a hub of 0.10.6 in between; the old titles; a deleted account."""
    core.S = core.State()
    keep = ("state", "alpha", "test_force_event", "crash_dir")
    saved_g, saved_args = (career.CTM, records.RECORDS), {k: getattr(core.ARGS, k) for k in keep}
    tmp = tempfile.mkdtemp(prefix="ssx3_ach_test_")
    core.ARGS.state, core.ARGS.alpha = os.path.join(tmp, "hub_state.json"), False
    core.ARGS.test_force_event, core.ARGS.crash_dir = None, ""
    out, real, real_time, fails, clock = io.StringIO(), sys.stdout, time.time, [], [float(fixture.FIXTURE_T0)]
    CR = career_store.career_rec()

    def check(what, cond):
        if not cond:
            fails.append(what)
    accs = [accounts.Account(ME + k, n, "email") for k, n in enumerate(("AchA", "AchB", "AchC"))]
    A, B, C = accs
    for a in accs:
        a.name_set, a.created = True, clock[0]
        core.S.accounts[a.id] = a
    lobby = types.SimpleNamespace(code="ACTEST", host=A, settings={"empty_slots": 0})
    path = os.path.join(tmp, "results.db")

    def q(sql, *args):
        with records.RECORDS.mu:
            return records.RECORDS.db.execute(sql, args).fetchall()

    def race(humans, feats="", loc=0, ticks=12000):
        """A race of HUMANS in that order, and computers behind them. @return (run_key, {id: [(event, data)]})"""
        r = races.Race(humans, {"pack": -1, "location": loc, "engine": "", "title": "x", "mode": 0}, lobby, None)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path, n = os.path.join(r.dir, "server.log"), len(humans)
        with open(r.log_path, "w") as f:
            f.write("".join(f"[net] server: slot {s} crossed the finish line at race tick {ticks + 100 * s} (the "
                            "player driving; the bot drove 0 ticks)\n" for s in range(n)) + feats
                    + "[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick "
                    "12500, the race's end: " + "; ".join(f"{s}: 200000, 0, 0, 0" for s in range(n))
                    + "\n[race] race 1 standings (rider: place, final score): " + "; ".join(
                        f"{s}: place {s + 1}, score {ticks + 100 * s}" for s in range(6))
                    + "\n[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(6))
                    + "\n")
        r.proc, r.ended = None, False
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        clock[0] += 300
        r.record_heats()
        r.finish()
        clock[0] += 60
        got = {}
        for a in humans:
            got[a.id] = drain(a)
            a.race = a.events = None
        return r.run_key, got

    def drain(a):
        rows = []
        while not a.events.empty():
            rows.append(a.events.get())
        return rows

    def news_of(rows):
        return [d for k, d in rows if k == "achievements.new"]

    def stream(a):
        """What A's game gets at a new event stream."""
        a.events = queue.Queue()
        achievement_store.news(a, stream=True)
        rows, a.events = news_of(drain(a)), None
        return rows

    def steps(a):
        return {(r[0], r[1]) for r in q("SELECT id, step FROM ach_steps WHERE account_id = ?", a.id)}

    def ach_xp(a):
        return q("SELECT COALESCE(SUM(xp), 0) FROM xp_events WHERE account_id = ? AND reason = 'achievement'",
                 a.id)[0][0]

    def level_xp(a):
        return q("SELECT xp FROM levels WHERE account_id = ?", a.id)[0][0]

    def owns(a, kind, i):
        return bool(q("SELECT 1 FROM unlocks WHERE account_id = ? AND kind = ? AND id = ?", a.id, kind, i))

    def same_again(what, who=accs):
        """The stored state is what the records give again."""
        for a in who:
            with records.RECORDS.mu:
                agg, got = achievement_store.derive(records.RECORDS.db, a.id)
                have = achievement_store.state_of(records.RECORDS.db, a.id)
                mine = {k: at for k, at in steps_of(a).items() if k[0] in achievements.RULES
                        and k[0] not in achievements.KEPT}
                lv = records.RECORDS.db.execute("SELECT level FROM levels WHERE account_id = ?", (a.id,)).fetchone()
            check(f"{what}: {a.name}'s counters, steps and dates are the records' again", agg == have and got == mine)
            check(f"{what}: {a.name}'s level in the lobby is the profile's", lobbies.member_json(a)["level"]
                  == (lv[0] if lv else 1))

    def call(a, method, p, body=None):
        return api.route(method, p, a, body or {})
    sys.stdout, time.time = out, lambda: clock[0]
    try:
        records.RECORDS = records.Records(path, "alpha")
        ranked_queue.ranked_startup()
        check("the store", career.ctm_setup_store(records.RECORDS) == "")
        career.CTM.store.meta_set("career_totals", TOTALS)
        list_self_test(check)
        rules_self_test(check)
        n = steps_self_test(check)
        # 1. an event through the hub's own path
        core.S.friends[A.id], core.S.friends[B.id] = {B.id: clock[0]}, {A.id: clock[0]}
        feats = ("[feat] heat 1 slot 0: hands_ms 190000, air_ms 1000, rail_cm 100, ubers 0, falls 0, resets 0\n"
                 "[feat] heat 1 slot 0: hands_ms 200000, air_ms 600000, rail_cm 100000, ubers 2, supers 0, monsters 7, "
                 "falls 0, resets 0, snow 1, top_cms 2500\n"
                 "[feat] heat 1 slot 1: hands_ms 200000, air_ms 1000, falls 1, resets 0\n")
        k1, got = race([A, B], feats)
        first = {("out-of-the-gate", 1), ("clean-sweep", 1), ("not-a-scratch", 1), ("feet-off-the-board", 1),
                 ("touch-snow", 1), ("field-guide", 1), ("hours-aloft", 1), ("iron-road", 1), ("shared-chair", 1)}
        check(f"an event: its steps ({sorted(steps(A) ^ first)})", steps(A) == first)
        check("an event: the second's own", steps(B) == {("out-of-the-gate", 1), ("shared-chair", 1)}
              | ({("photo-finish", 1)} & steps(B)))
        row = next(r for k, d in got[A.id] if k == "race.results" for r in d["results"]["riders"]
                   if r.get("id") == A.id)
        want = sum(achievement_list.step_xp(*k) for k in first)
        check(f"race.results: one line for them, in the sum ({row['xp']})",
              [x["xp"] for x in row["xp"]["lines"] if x["why"] == "achievement"] == [want] and ach_xp(A) == want
              and row["xp"]["gained"] == sum(x["xp"] for x in row["xp"]["lines"]) == level_xp(A)
              and {"kind": "title", "id": "touch-snow", "name": "Touch Snow"} in row["xp"]["unlocked"]
              and {"kind": "banner", "id": "start-gate", "name": "Start Gate"} in row["xp"]["unlocked"])
        kinds = [k for k, _ in got[A.id]]
        new = news_of(got[A.id])
        check(f"news: once, after race.results ({kinds})", len(new) == 1 and new[0]["history"] is False
              and {(i["id"], i["step"]) for i in new[0]["items"]} == first
              and kinds.index("achievements.new") > kinds.index("race.results"))
        again = stream(A)
        check("news: again on a new stream until shown", [len(x["items"]) for x in again] == [len(first)])
        check("seen: one, then the rest", call(A, "POST", "/v1/me/achievements/seen", {"items": [
            {"id": "touch-snow", "step": 1}]}) == {"seen": 1}
            and call(A, "POST", "/v1/me/achievements/seen") == {"seen": len(first) - 1} and stream(A) == [])
        k2, got = race([A, B], feats)
        check(f"the same again pays nothing twice ({sorted(steps(A) - first)})", steps(A) == first and ach_xp(A) == want
              and news_of(got[A.id]) == [])
        levels.xp_award(records.RECORDS, k2)
        same_again("an award asked twice")
        for _ in range(3):
            race([A, B])
        check("carpool: five with a friend", {("carpool", 1)} <= steps(A) & steps(B))
        race([C, A])
        same_again("six events")
        # 2. voids, a removed run, a rebuild
        def all_of():
            with records.RECORDS.mu:
                return (dump(records.RECORDS.db, ("ach_steps", "ach_state", "levels", "unlocks")),
                        [tuple(r)[1:] for r in records.RECORDS.db.execute("SELECT * FROM xp_events WHERE voided = 0")])

        def quiet(state):                       # (without the times of writing, and what was shown)
            t, xp = state
            return ([r[:5] for r in t["ach_steps"]], [r[:3] for r in t["ach_state"]], [r[:3] for r in t["levels"]],
                    sorted(r[:3] for r in t["unlocks"]), sorted((r[0], str(r[1]), str(r[2])) + r[3:5] for r in xp))
        before = quiet(all_of())
        with core.LOCK:
            for k in (k1, k2):
                ranked_queue.ranked_void(k, 0, "test", "a test")
        gone = first - steps(A)
        check(f"voids: what only those events gave is gone, with its XP and rewards ({sorted(gone)})",
              {("touch-snow", 1), ("hours-aloft", 1), ("carpool", 1)} <= gone | ({("carpool", 1)} - steps(A))
              and ("out-of-the-gate", 1) in steps(A) and not owns(A, "title", "touch-snow")
              and ach_xp(A) == sum(achievement_list.step_xp(*k) for k in steps(A)))
        same_again("voids")
        with core.LOCK:
            for k in (k1, k2):
                ranked_queue.ranked_void(k, 0, "test", "a test", undo=True)
        check("voids undone: all of it back, as it was", quiet(all_of()) == before)
        check("voids undone: no news", stream(A) == [] or ("touch-snow", 1) not in {
            (i["id"], i["step"]) for x in stream(A) for i in x["items"]})
        with core.LOCK:
            ranked_queue.ranked_void(k1, B.id, "test", "a test")
        check("one rider's void is its own", ("touch-snow", 1) in steps(A) and ("carpool", 1) not in steps(B))
        with core.LOCK:
            ranked_queue.ranked_void(k1, B.id, "test", "a test", undo=True)
        ids = [r[0] for r in q("SELECT id FROM runs WHERE account_id = ? AND run_key IN (?, ?)", A.id, k1, k2)]
        for i in ids:
            records.RECORDS.moderate("remove", "test", "a test", run_id=i)
        check(f"a removed run takes its event along ({len(ids)})", len(ids) == 2 and ("touch-snow", 1) not in steps(A))
        same_again("removed runs")
        for i in ids:
            records.RECORDS.moderate("restore", "test", "a test", run_id=i)
        check("and brings it back", quiet(all_of()) == before)
        levels.xp_rebuild(records.RECORDS)
        check("--xp-rebuild gives the same again", quiet(all_of()) == before)
        # 3. the career: a new one, a step by a save, the lodges' list, kept through the wipe, a set-back
        career.CTM.store.create(A.id, CR.build(career_bytes()), "alpha")
        check("a new career gives nothing", not {a for a, _ in steps(A)} & set(achievements.READERS["career"]))
        A.events = queue.Queue()

        def career_to(a, **kw):                 # (the store's own write of a commit)
            r = career_bytes(**kw)
            with records.RECORDS.mu, records.RECORDS.tx():
                records.RECORDS.db.execute("UPDATE careers SET records = ?, summary = ? WHERE account_id = ?",
                                           (r, json.dumps(CR.summary_of(r, {}, TOTALS)), a.id))
            achievement_store.source_changed("career", [a.id])
        career_to(A, medals={12: GOLD}, peaks=2)
        check("a save's steps, told at once", {("first-chair", 1), ("going-up", 1)} <= steps(A)
              and {(i["id"], i["step"]) for d in news_of(drain(A)) for i in d["items"]}
              == {("first-chair", 1), ("going-up", 1)} and owns(A, "title", "first-chair"))
        A.events, xp_then = None, ach_xp(A)
        career_to(A, peaks=2)
        check("a career that lost it: kept", ("first-chair", 1) in steps(A) and ach_xp(A) == xp_then)
        ids = sorted(achievement_store.career_set_back(records.RECORDS, A.id, clock[0] - 1))
        check(f"a set-back: what it no longer has goes, with its XP ({ids})", ids == [("first-chair", 1)]
              and not owns(A, "title", "first-chair") and ach_xp(A) == xp_then - 100 and ("going-up", 1) in steps(A))
        check("a set-back to now takes nothing", achievement_store.career_set_back(
            records.RECORDS, A.id, clock[0]) == [])
        said = admin.adm_achievements(["AchA"], "AchA")
        check(f"the operator's command ({said[:80]})", "going-up: 1 done" in said 
              and admin.adm_achievements(["set-back", "AchA"], "set-back AchA").startswith("achievements: WHO")
              and "0 step(s) gone" in admin.adm_achievements(["set-back", "AchA", str(int(clock[0]))], ""))
        career_to(A, medals={12: GOLD}, peaks=2)
        have = steps(A)
        career_boards.ctm_wipe("alpha")
        check("a wipe for a new season takes nothing", steps(A) == have and ach_xp(A) == xp_then)
        career.CTM.store.create(A.id, CR.build(career_bytes(medals={12: GOLD})), "alpha")
        check("and its medals pay nothing again", ach_xp(A) == xp_then)
        # ... and what the lodges sell, from the server's own list (made up here: a rider's items 100 and up)
        asked = []

        def shop_list(d, extra, timeout=120):
            asked.append(extra["SSX3_CTM_SHOP_LIST"])
            return 0, "".join(f"[ctm] shop list: item {i} category 2 {rest}: A (i)\n" for i, rest in (
                (100, "store 1 price $100 points 90"), (101, "store 3 price $50 points 90 owned"),
                (102, "store 13 price $100 points 9"), (103, "store 0 price $0 points 0 owned")))
        job, career.ctm_job, runs, core.ARGS.runs = career.ctm_job, shop_list, core.ARGS.runs, tmp
        career.CTM.store.meta_set("career_new", {"hash": CR.parse(CR.build(career_bytes()))["hash"].hex(), "exe": "x"})
        sold, twice = career.ctm_sold_items(), career.ctm_sold_items()
        career.ctm_job, core.ARGS.runs = job, runs
        check(f"the lodges' list: the three stores' items with a price, ten riders, once ({sold})", len(asked) == 10
              and twice is None and list(sold.values()) == [[100, 101]] * 10 and achievements.meta_json(
                  records.RECORDS.db, achievements.SOLD_META) == sold)
        # 4. a career ride outside an event: its counters, once
        ride = "[feat] heat 1 slot 0: hands_ms 100000, snow 1, air_ms 5000\n"
        achievement_store.career_ride(records.RECORDS, "ride1", ride, [C.id])
        air = achievement_store.state_of(records.RECORDS.db, C.id).get("air")
        achievement_store.career_ride(records.RECORDS, "ride1", ride, [C.id])
        check(f"a career ride: its counters, once ({air})", ("touch-snow", 1) in steps(C) and air == 5000
              == achievement_store.state_of(records.RECORDS.db, C.id).get("air"))
        same_again("a career ride")
        # 5. the API, the prefs and the look
        core.S.prefs_imported_at = 1.0
        with records.RECORDS.mu:
            mine = achievement_store.achievements_json(records.RECORDS.db, A.id, profiles.prefs_of(A))
        bar, touch = mine["bars"]["main"], mine["list"]["touch-snow"]
        check(f"the API: the bar, a step's date, progress in the next step's unit ({bar}, {touch})",
              mine["set"] == 1 and (bar["of"], bar["of_steps"]) == (49, 98) and bar["steps"] == len(steps(A))
              and touch["step"] == 1 and len(touch["at"]) == 1 and mine["list"]["hours-aloft"]["n"] == 1200000
              and mine["list"]["everest-and-back"]["step"] == 1 and len(mine["list"]) == 54
              and mine["special"].get("alpha-tester", 0) > 0 and "last-chair" not in mine["special"])
        put = lambda **kw: call(A, "PUT", "/v1/me/profile/prefs", kw)      # noqa: E731

        def refused(**kw):
            try:
                put(**kw)
            except core.Fail as f:
                return f.status == 400
            return False
        check("prefs: only what is earned", refused(trail="gold") and refused(banner_id="snowfall") and refused(
            shown=["whole-cast"]) and refused(shown=["touch-snow"] * 2) and refused(mark=3))
        put(banner_id="start-gate", title="touch-snow", shown=["touch-snow", "going-up"])
        check("the look: the banner chosen, nothing else", achievement_store.look_json(A) == {"banner": "start-gate"}
              and lobbies.member_json(A)["look"] == api.me_json(A)["look"] == {"banner": "start-gate"})
        # the website's rows (round ACWEB): boards, races, ladders; nothing for an AI rider and a deleted account
        mark = {"banner": "start-gate"}
        brow = q("SELECT board FROM runs WHERE account_id = ? AND removed_at IS NULL", A.id)
        rows = [x for x in records.board_json(brow[0]["board"], limit=100)["rows"]] if brow else []
        rk = q("SELECT run_key FROM race_riders WHERE account_id = ? LIMIT 1", A.id)[0]["run_key"]
        riders = [(r["account_id"], internal_api.race_rider_json(r)["look"])
                  for r in records.RECORDS.race_riders([rk])[rk]]
        check(f"rows: what each rider shows on a board and in a race ({len(rows)}, {len(riders)})",
              [x["look"] for x in rows if x["name"] == A.name] == [mark] and len(riders) > 1
              and dict(riders)[A.id] == mark and all(lk == {} for i, lk in riders if i != A.id))
        gone = core.S.accounts.pop(A.id)
        try:
            after = [x for x in records.board_json(brow[0]["board"], limit=100)["rows"] if x["deleted"]]
            check("rows: a deleted rider shows nothing", len(after) == 1 and after[0]["look"] == {}
                  and achievement_store.look_of(A.id) == achievement_store.look_of(None) == {})
        finally:
            core.S.accounts[A.id] = gone
        with records.RECORDS.mu, records.RECORDS.tx():          # (a trail, earned the long way: gold in every peak run)
            achievement_store.step_put(records.RECORDS.db, A.id, ("long-way-down", 2), clock[0])
            levels.level_write(records.RECORDS.db, A.id, clock[0])
        put(trail="ember")
        check("the look: a trail earned and chosen", achievement_store.look_json(A) == {"banner": "start-gate",
                                                                                       "trail": "ember"})
        with records.RECORDS.mu, records.RECORDS.tx():
            achievement_store.step_drop(records.RECORDS.db, A.id, ("long-way-down", 2))
            levels.level_write(records.RECORDS.db, A.id, clock[0])
        check("the look: a trail no longer owned is not shown", achievement_store.look_json(A)
              == {"banner": "start-gate"})
        put(banner=0)
        check("the look: a number chosen ends the other banner", achievement_store.look_json(A) == {})
        with records.RECORDS.mu, records.RECORDS.tx():          # round ACGAME: the level frame, for the rosters
            records.RECORDS.db.executemany("INSERT INTO unlocks (account_id, kind, id, at) VALUES (?, 'frame', ?, 1)",
                                           [(A.id, "powder"), (A.id, "ice")])
            achievement_store.owned_forget(A.id)
        best = achievement_store.look_json(A)
        put(frame="powder")
        chosen = achievement_store.look_json(A)
        put(frame="plain")
        check("the look: the highest level's frame, the one chosen, none for the plain one", best == {"frame": "ice"}
              and chosen == {"frame": "powder"} and achievement_store.look_json(A) == {})
        put(frame=None)
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute("DELETE FROM unlocks WHERE account_id = ? AND kind = 'frame'", (A.id,))
            achievement_store.owned_forget(A.id)
        table = lambda: [tuple(r) for t in ("unlocks", "ach_steps", "xp_events", "levels")     # noqa: E731
                         for r in records.RECORDS.db.execute(f"SELECT * FROM {t} ORDER BY 1, 2, 3, 4")]
        before, plain = table(), profiles.profile_json(A, A.id, private=True)["private"]["owned"]
        prefs = dict(A.prefs)
        said = admin.ctl_command(f"cosmetics {A.id} on")
        everything = profiles.profile_json(A, A.id, private=True)["private"]["owned"]
        idle = achievement_store.look_json(A)
        put(trail="prism", frame="last-chair", title="perfectionist", banner=9)
        lent = achievement_store.look_json(A)
        with records.RECORDS.mu:
            other = "prism" not in profiles.owned_unlocks(records.RECORDS.db, B.id)["trail"]
        with records.RECORDS.mu, records.RECORDS.tx():
            levels.level_write(records.RECORDS.db, A.id, clock[0])
        kept = achievement_store.look_json(A)
        after = table()
        admin.ctl_command(f"cosmetics {A.id} off")
        check(f"cosmetics on: every reward can be worn, by this account only, and a level written keeps it "
              f"({said}, {len(everything['trails'])}, {len(everything['banners'])}, {idle}, {lent}, {kept})",
              said.endswith(": on") and len(everything["trails"]) == 8 and len(everything["banners"]) == 10
              and idle == {"trail": "ember"} and lent == {"trail": "prism", "frame": "last-chair", "banner": "9"}
              and kept == lent and other)
        check("cosmetics off: as before, and nothing was ever counted as earned", achievement_store.look_json(A) == {}
              and profiles.profile_json(A, A.id, private=True)["private"]["owned"] == plain
              and [r[:3] for r in after] == [r[:3] for r in before])
        A.prefs = prefs
        own = profiles.profile_json(A, A.id, private=True)
        line = next(x for x in own["private"]["xp_lines"] if x["reason"] == "achievement")
        check("the profile: the same object, the line's achievement, what is owned", own["achievements"]["shown"]
              == ["touch-snow", "going-up"] and line["run_key"] is None and set(line["achievement"]) == {"id", "step"}
              and own["private"]["owned"]["banner_ids"] == ["start-gate"] and own["private"]["owned"]["trails"] == [])
        put(hidden=True)
        theirs = profiles.profile_json(A, B.id)["achievements"]
        check("hidden stats: what is earned, no dates, no progress", set(theirs["list"]) == {a for a, _ in steps(A)}
              and all(v["at"] == [] and v["n"] in [s["at"] for s in achievement_list.ACH[a]["steps"]] + [0]
                      for a, v in theirs["list"].items()) and not any(theirs["special"].values()))
        put(hidden=False)
        exp = internal_api.export_json(A)["export"]
        check("the export: steps, counters, heats", len(exp["achievements"]["steps"]) == len(steps(A))
              and exp["achievements"]["counters"]["air"] == 1200000
              and exp["achievements"]["heats"][0]["air_ms"] == 600000
              and {"kind": "banner", "id": "start-gate"}.items() <= next(
                  u for u in exp["unlocks"] if u["id"] == "start-gate").items())
        # 6. starts: nothing to do; then the same file as 0.10.6 knew it
        def whole():
            return [tuple(r) for t in ("ach_steps", "ach_state", "levels", "unlocks", "xp_events", "ach_legacy",
                                       "ach_friends", "ach_feats") for r in q(f"SELECT * FROM {t} ORDER BY 1, 2")]
        achievement_store.startup(records.RECORDS)
        before, clock[0] = whole(), clock[0] + 1000
        res = achievement_store.startup(records.RECORDS)
        check(f"a second start changes nothing ({res})", whole() == before and res["changed"] == res["new"] == 0)
        others = [r[0] for r in q("SELECT name FROM sqlite_master WHERE type = 'table' AND name NOT LIKE 'ach%' AND "
                                  "name NOT LIKE 'sqlite%' AND name NOT IN ('xp_events', 'levels', 'unlocks', 'meta')")]
        with records.RECORDS.mu:
            db = records.RECORDS.db
            for t in ("ach_steps", "ach_state", "ach_friends", "ach_legacy"):
                db.execute(f"DELETE FROM {t}")
            db.execute("DELETE FROM xp_events WHERE reason = 'achievement'")
            db.execute("DELETE FROM unlocks")
            db.execute("INSERT INTO unlocks VALUES (?, 'title', 'peak-to-peak', 5.0)", (B.id,))     # (no such run)
            db.execute("INSERT INTO unlocks VALUES (?, 'title', 'collector', 5.0)", (B.id,))
            db.execute("UPDATE meta SET value = '4' WHERE key = 'schema_version'")
            db.commit()
            old, old_xp = dump(db, others), [tuple(r) for r in db.execute("SELECT * FROM xp_events ORDER BY id")]
            db.close()
        records.RECORDS = records.Records(path, "alpha")
        career.ctm_setup_store(records.RECORDS)
        res = achievement_store.startup(records.RECORDS)
        with records.RECORDS.mu:
            db = records.RECORDS.db
            now_, now_xp = dump(db, others), [tuple(r) for r in db.execute("SELECT * FROM xp_events WHERE reason <> "
                                                                           "'achievement' ORDER BY id")]
        check(f"an older file's first start: only what achievements give is new ({len(others)} tables, {res})",
              len(others) >= 20 and now_ == old and now_xp == old_xp and res["new"] > 5)
        same_again("an older file")
        got = stream(A)
        check(f"its history: one message ({[(x['history'], len(x['items'])) for x in got]})",
              [x["history"] for x in got] == [True] and len(got[0]["items"]) == len(steps(A)))
        check("the old titles: kept by who had them, and only while their own rule holds",
              owns(B, "title", "collector") and not owns(B, "title", "peak-to-peak"))
        before, res = whole(), achievement_store.startup(records.RECORDS)
        check("and its second start changes nothing", whole() == before and res["changed"] == 0)
        # ... a number of the list changed later: with RULES_VERSION raised, the history gives it
        trap, ver = achievement_list.ACH["speed-trap"]["steps"][0], achievement_store.RULES_VERSION
        was, trap["at"], achievement_store.RULES_VERSION = trap["at"], 2400, ver + 1
        achievement_store.startup(records.RECORDS)
        check("a rule's number changed later: the history gives it, as news", ("speed-trap", 1) in steps(A)
              and owns(A, "mark", "lightning") and ("speed-trap", 1) in {
                  (i["id"], i["step"]) for x in stream(A) if not x["history"] for i in x["items"]})
        trap["at"], achievement_store.RULES_VERSION = was, ver
        achievement_store.startup(records.RECORDS)
        # 7. a hub of 0.10.6 in between: an event it recorded, the unlocks it dropped, a rebuild it ran
        race([A, B, C], feats)
        total = ach_xp(A)
        with records.RECORDS.mu:
            db = records.RECORDS.db
            db.execute("DELETE FROM xp_events WHERE reason = 'achievement' AND account_id = ?", (A.id,))
            db.execute("DELETE FROM unlocks WHERE account_id = ? AND kind = 'ach-banner'", (A.id,))
            db.execute("UPDATE ach_state SET sig = '1|0|0' WHERE account_id = ?", (A.id,))
            db.commit()
        achievement_store.startup(records.RECORDS)
        check("back from an older hub: paid and owned again, nothing missing", ach_xp(A) == total
              and owns(A, "banner", "start-gate") is False and owns(A, "ach-banner", "start-gate")
              and level_xp(A) == q("SELECT SUM(xp) FROM xp_events WHERE account_id = ? AND voided = 0", A.id)[0][0])
        same_again("back from an older hub")
        # 8. the 100 %: in when the last step is, out when one goes
        with records.RECORDS.mu, records.RECORDS.tx():
            db, have = records.RECORDS.db, steps_of(C)
            for a in achievement_list.ACH.values():
                for s in range(1, len(a["steps"]) + 1):
                    if (a["id"], s) not in have and (a["id"], s) != ("postcards", 2):
                        achievement_store.step_put(db, C.id, (a["id"], s), clock[0])
            achievement_store.last_chair(db, C.id, clock[0])
            less = ("last-chair", 1) in steps_of(C)
            achievement_store.step_put(db, C.id, ("postcards", 2), clock[0])
            achievement_store.last_chair(db, C.id, clock[0])
            levels.level_write(db, C.id, clock[0])
            full = achievement_store.achievements_json(db, C.id, {})
        check(f"the 100 %: Last Chair with the last step ({full['bars']['main']})", not less and full["bars"]["main"]
              == {"done": 49, "of": 49, "steps": 98, "of_steps": 98} and full["special"].get("last-chair", 0) > 0
              and owns(C, "trail", "prism") and owns(C, "title", "nostalgiamaxing"))
        check("the 100 %: 28,100 XP and the Track Packs' 2,700", ach_xp(C) == 30800)
        with records.RECORDS.mu, records.RECORDS.tx():
            achievement_store.rederive(records.RECORDS.db, C.id, clock[0])
            levels.level_write(records.RECORDS.db, C.id, clock[0])
        check("and it goes with one", ("last-chair", 1) not in steps(C) and not owns(C, "trail", "prism"))
        # 9. a deleted account
        accounts.account_delete(B)
        left = [t for t in ("ach_steps", "ach_state", "ach_feats", "ach_friends", "ach_legacy", "unlocks", "xp_events")
                if q(f"SELECT 1 FROM {t} WHERE account_id = ?", B.id)]
        check(f"a deleted account: nothing of it left ({left})", left == [])
        race([A, C])
        check("no achievement was lost to an error", "achievements: account" not in out.getvalue()
              and "Error" not in out.getvalue())
        records.RECORDS.db.close()
    except Exception:
        import traceback
        fails.append("exception: " + traceback.format_exc()[-1500:])
    finally:
        sys.stdout, time.time = real, real_time
        career_boards.ctm_records_off()
        for k, v in saved_args.items():
            setattr(core.ARGS, k, v)
        career.CTM, records.RECORDS = saved_g
        shutil.rmtree(tmp, ignore_errors=True)
    if fails:
        print("achievements self-test FAILED:\n  " + "\n  ".join(fails) + "\n--- log ---\n" + out.getvalue()[-2000:])
        return 1
    print(f"achievements self-test: OK ({n} steps, each just missed and just earned; what counts for nothing; the "
          "server's lines; events, voids, removed runs and --xp-rebuild give the same again; the news until shown; the "
          "API, the prefs, the look, the export; the career kept and set back; an older file's first start and a "
          "second; back from an older hub; the old titles; the 100 %; a deleted account)")
    return 0


def steps_of(a):
    return achievement_store.steps_of(records.RECORDS.db, a.id)
