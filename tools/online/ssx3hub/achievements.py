"""The achievements' rules: what an event adds to its riders, and each achievement's progress from that
(ACHIEVEMENTS.md (private notes), HUB.md 96).
"""
import json
import re

from . import achievement_list, career_boards, career_sessions, levels, records


# ---- how it works ----
# An event adds FACTS to each of its riders (run_facts: "one more podium", "this board", "3 s in the air"); a rider's
# facts summed up are its AGG, and the rules read that (and the career): a rule each, with the keys it reads, so that
# only the rules reading a fact that changed are asked. What is stored, paid and served: achievement_store.py.

LIST, LISTS, ACH, SPECIAL = (achievement_list.LIST, achievement_list.LISTS, achievement_list.ACH,
                              achievement_list.SPECIAL)
MACHINE_MS = {int(k): v * 1000 for k, v in LISTS["machine_s"].items()}
GOLD_SCORES = {int(k): v for k, v in LISTS["gold_scores"].items()}
PACK_MS = {k: v and v * 1000 for s in ("machine_tricky_s", "machine_ssx_s") for k, v in LISTS[s].items()}
PACK_COURSES = {"tricky": LISTS["tricky_courses"], "ssx": LISTS["ssx_courses"]}
PLACES = 0x3FFFFF                       # mVisitLocFlags: the 17 courses and the 5 stations
SOLD_META = "career_sold"               # results.db's meta: what the lodges sell to each rider, {name: [item ids]}
AWARDS_AT = 0xF28                       # mAwardsReceived in a career's record (include/be/bedbprofile.h)
TOP, BASE = 16, 17                      # The Throne; the Green Base Station (career.ctm_place)


# ---- the server's lines ----

FEAT_RE = re.compile(r"\[feat\] heat (\d+) slot (\d+): ([^\n]*)")
WAY_RE = re.compile(r"\[feat\] slot (\d+) at location (\d+), tick (\d+), by (ride|transport|start)")
FEAT_KEYS = ("hands_ms", "air_ms", "rail_cm", "ubers", "supers", "monsters", "falls", "resets", "snow", "top_cms",
             "score", "ms")


def feat_lines(text):
    """The counters in a server's log TEXT: {heat: {slot: {key: number}}}, each heat and slot's last line (its numbers
    are the heat's so far), after any restart. Keys it doesn't know and broken values are skipped."""
    out = {}
    for h, s, rest in FEAT_RE.findall(levels.run_text(text)[0]):
        row = {}
        for item in rest.split(","):
            k, _, v = item.strip().partition(" ")
            try:
                n = int(v, 16 if k == "monsters" else 10)
            except ValueError:
                continue
            if k in FEAT_KEYS and n >= 0:
                row[k] = n
        if row:
            out.setdefault(int(h), {})[int(s)] = row
    return out


def way_lines(text, end_tick=None):
    """Where each slot went, from a log's "at location" lines: {slot: {"ms": {location: ms there}, "long": 1 when it
    rode from The Throne's top to the Green Base Station without Transport}}. END_TICK: the log's last race tick; a
    player who left was there until then."""
    text = levels.run_text(text)[0]
    rows, out, away = {}, {}, levels.away_lines(text)
    for s, loc, tick, by in WAY_RE.findall(text):
        rows.setdefault(int(s), []).append((int(loc), int(tick), by))
    for s, way in rows.items():
        ms, riding, long = {}, False, 0
        gone = away.get(s)
        for k, (loc, tick, by) in enumerate(way):
            nxt = way[k + 1][1] if k + 1 < len(way) else end_tick
            if gone is not None:
                nxt = gone if nxt is None else min(nxt, gone)
            if nxt is not None and nxt > tick:
                ms[str(loc)] = ms.get(str(loc), 0) + (nxt - tick) * 1000 // 60
            riding = loc == TOP if by != "ride" else riding
            long |= int(riding and loc == BASE)
        out[s] = {"ms": ms, "long": long}
    return out


# ---- an event's facts ----

def hands_on(rider, feats, free=False):
    """Whether RIDER's hands were on the controls for a third of the event: the server's count when it has one, else
    its riding time (30 s without a touch is not riding); an event from before both is taken as it is. FREE: a Free
    Ride, of which only the player's own part counts (the bot's is after they left)."""
    spent = sum(rider[k] or 0 for k in (("ride_ms", "idle_ms") if free else ("ride_ms", "bot_ms", "idle_ms")))
    hands = [f["hands_ms"] for f in feats.values() if "hands_ms" in f]
    if hands:
        return 3 * sum(hands) >= spent
    return rider["ride_ms"] is None or 3 * rider["ride_ms"] >= spent


def counter_facts(feats):
    """The facts of the counters that count anywhere: air, rails, monster tricks, Touch Snow."""
    out = []
    for f in feats.values():
        out += [("sum", "air", f.get("air_ms", 0)), ("sum", "rail", f.get("rail_cm", 0)),
                ("sum", "snow", f.get("snow", 0)), ("bits", "monsters", f.get("monsters", 0))]
    return out


def live_facts(race, feats):
    """What an event or a career ride still under way has given a rider by now (round ACLIVE): RACE (event, location,
    pack, engine, board_why; None: a career ride outside an event), FEATS as run_facts'. Only what its server counted of
    the player's own riding: a finish, a place and a heat's result are the end's. The hands on for a third of the time
    so far, as the whole event needs. @return facts for apply, the event's sums so far"""
    if race is not None and (race["board_why"] or "").startswith(levels.XP_TEST_RACE):
        return []
    way, rows = feats.get(0, {}), {h: f for h, f in feats.items() if h}
    hands = sum(f.get("hands_ms", 0) for f in rows.values())
    if not hands or any("ms" not in f for f in rows.values()) or 3 * hands < sum(f["ms"] for f in rows.values()):
        return []                               # (no `ms`: a server from before the round)
    out = counter_facts(rows)
    if race is None:
        return out + [("max", "long", way.get("long", 0))]
    ev, loc, ssx3 = race["event"], race["location"], (race["pack"] if race["pack"] is not None else -1) < 0
    if ev == "freeride":                        # (the time with the hands on: never more than the end's riding time)
        return out + freeride_facts(race, {"ride_ms": hands}, way, loc if ssx3 else None)
    out.append(("sum", "ubers", sum(f.get("ubers", 0) for f in rows.values())))
    if ev == "race":
        out.append(("max", "top", max(f.get("top_cms", 0) for f in rows.values())))
    if ev not in records.TIME_EVENTS:
        best = max(f.get("score", 0) for f in rows.values())
        out.append(("max", "best-score", best))
        if ssx3 and best > GOLD_SCORES.get(loc, best):
            out.append(("set", "beat-gold", loc))
    return out


def beyond(facts, before):
    """FACTS of an event without what BEFORE (the same event's, earlier in it) has added: its sums only, as anything
    else can be added twice."""
    had, out = {}, []
    for how, key, v, *by in before:
        if how in ("sum", "by"):
            had[(key, *by)] = had.get((key, *by), 0) + v
    for how, key, v, *by in facts:
        if how in ("sum", "by"):
            take = min(v, had.get((key, *by), 0))
            had[(key, *by)] = had.get((key, *by), 0) - take
            v -= take
        out.append((how, key, v, *by))
    return out


def old_facts(race, me, heats, humans, fin, left):
    """What the titles from before the list read (RANKED.md 5.5), by their own rules: no field of four, no hands-on."""
    out = [("max", "o-alpha", int("alpha" in (race["epoch"], race["season"])))]
    if race["event"] == "freeride":
        if (race["humans"] or 0) > 1 and not left:
            ms = me["ride_ms"] if me["ride_ms"] is not None else levels.race_minutes(race, me) * 60000
            out.append(("sum", "o-freeride", int(ms)))
        return out
    mine = [h for h in heats if h["slot"] == me["slot"]]
    if race["format"] == "jam" and not left:
        out.append(("sum", "o-jams", 1))
    if fin:
        out += [("sum", "o-events", 1), ("sum", "o-podiums", int(me["place"] is not None and me["place"] <= 3))]
    if race["board"] and (any(not h["dnf"] and h["auto"] == 0 for h in mine) or (not mine and fin)):
        out.append(("set", "o-boards", race["board"]))
    if fin and race["format"] == "showoff":
        rivals = [h["place"] for h in humans if h["slot"] != me["slot"]]
        out.append(("sum", "showoff-wins", int(bool(rivals) and me["place"] is not None
                                               and all(p is not None and p > me["place"] for p in rivals))))
    if len(mine) == 3 and len(humans) >= 2 and not left:
        slots = {h["slot"] for h in humans} - {me["slot"]}
        out.append(("max", "heat-seeker", int(all(
            not h["dnf"] and h["auto"] == 0 and all((x["place"] or 99) > (h["place"] or 99) for x in heats
                                                    if x["heat"] == h["heat"] and x["slot"] in slots)
            for h in mine))))
    return out


def run_facts(race, aid, riders, heats, feats, friend=False, removed=False):
    """What one recorded event adds to account AID: RACE (its races row), RIDERS and HEATS (its race_riders and
    race_heats rows), FEATS ({heat: counters} of AID; heat 0: way_lines'), FRIEND (a friend rode it too), REMOVED (a
    moderator took AID's run in it off a board). @return [(how, key, value[, by])] for apply; a test, lost, crashed or
    called-off event, and one AID left or finished on AUTO, add nothing; a Free Ride counts until AID left (there is
    nothing to finish: leaving is how it ends)"""
    if race["outcome"] not in ("finished", "ended") or (race["board_why"] or "").startswith(levels.XP_TEST_RACE):
        return []
    me = next(r for r in riders if r["account_id"] == aid)
    left = me["left_match"] if me["left_match"] is not None else me["auto"]
    fin = race["outcome"] == "finished" and bool(me["finished"]) and not me["auto"]
    humans = [r for r in riders if r["account_id"] is not None]
    out = old_facts(race, me, heats, humans, fin, left)
    way = feats.get(0, {})
    feats = {h: f for h, f in feats.items() if h}
    free = race["event"] == "freeride"
    if left and not free or removed or not hands_on(me, feats, free):
        return out
    out += counter_facts(feats)
    career_event = "kind" in race.keys() and race["kind"] == "ctm"
    ev, loc, ssx3 = race["event"], race["location"], (race["pack"] if race["pack"] is not None else -1) < 0
    if ev == "freeride":
        return out + freeride_facts(race, me, way, loc if ssx3 else None)
    out.append(("sum", "ubers", sum(f.get("ubers", 0) for f in feats.values())))
    if ev == "race":
        out.append(("max", "top", max((f.get("top_cms", 0) for f in feats.values()), default=0)))
    mine = [h for h in heats if h["slot"] == me["slot"]]
    timed = ev in records.TIME_EVENTS
    if not mine and fin:                        # (no heat rows: the event's own row as its one heat, as the XP)
        mine = [{"heat": 1, "slot": me["slot"], "place": me["place"], "dnf": 0, "auto": 0,
                 "value": me["time_ms"] if timed else me["score"]}]
    done = [h for h in mine if not h["dnf"] and h["auto"] == 0]
    absent = sum(1 for r in humans if r["no_show"])     # (never there: the bot rode its slot from the start)
    people = max(race["humans"] or 0, len(humans)) - absent
    field = max(len(riders), (race["humans"] or 0) + (race["ai"] or 0)) - absent
    if fin:
        out += finish_facts(race, me, ssx3, people, field, friend)
        # (a career event's counters are the whole segment's, as heat 1)
        if ev == "race" and feats and (career_event or all(h["heat"] in feats for h in mine)) \
                and not any(f.get("falls", 0) or f.get("resets", 0) for f in feats.values()):
            out.append(("set", "scratch", str(loc) if ssx3 else race["engine"]))
    if career_event and race["outcome"] == "finished":
        out += career_event_facts(race, me, humans, fin)
    if done and ssx3 and race["board"]:
        out.append(("set", "boards", race["board"]))
    elif done and not ssx3:
        out.append(("set", "pack-boards", f"{race['engine']}:{'race' if timed else 'jam'}"))
    at = {(h["heat"], h["place"]): h for h in heats if not h["dnf"]}
    for h in done:
        out += heat_facts(h, at.get((h["heat"], (h["place"] or 0) - 1)), ev, loc, race["engine"], ssx3, timed)
    return out


def freeride_facts(race, me, way, loc):
    """Free Ride's: the time ridden, and by course (LOC: where it began, None on a Track Packs course; WAY: the time at
    each location, when the server wrote it)."""
    ms = int(me["ride_ms"] if me["ride_ms"] is not None else levels.race_minutes(race, me) * 60000)
    at = way.get("ms") or ({str(loc): ms} if loc is not None else {})
    share = min(1.0, ms / max(1, sum(at.values())))
    return [("sum", "freeride", ms), ("max", "long", way.get("long", 0))] \
        + [("by", "freeride-at", int(v * share), k) for k, v in at.items() if loc is not None and int(k) < BASE]


def finish_facts(race, me, ssx3, people, field, friend):
    """A finished event's: PEOPLE rode it, FIELD riders with the computers."""
    ev, loc, place = race["event"], race["location"], me["place"]
    out = [("sum", "events", 1), ("sum", "podiums", int(place is not None and place <= 3 and field >= 4)),
           ("max", "people", people), ("sum", "with-friend", int(friend and people >= 2)),
           ("sum", "jams", int(race["format"] == "jam")), ("sum", "showoffs", int(race["format"] == "showoff"))]
    if me["character"] is not None and 0 <= me["character"] < 10:
        out.append(("set", "cast", me["character"]))
    if ssx3 and ev == "race" and place == 1 and field >= 6 and loc in MACHINE_MS:
        out.append(("set", "won-races", loc))
    if ssx3 and ev == "peakrace":
        out.append(("max", "peak-race", loc - 13))
    return out


def career_event_facts(race, me, humans, fin):
    """A career event's: gold or better by rider, a medal together, the duel as its two rivals."""
    def medal(r):
        try:
            return (json.loads(r["career"] or "{}") or {}).get("medal")
        except ValueError:
            return None
    out, where = [], f"{race['location']}:{race['event']}"
    if medal(me) in ("gold", "platinum"):
        out.append(("by", "golds", 1, str(me["character"])))
    if len(humans) >= 2:
        if all(medal(h) for h in humans):
            out.append(("set", "together", where))
        if fin and race["location"] in career_sessions.CTM_BACKCOUNTRIES \
                and race["event"] not in ("peakrace", "peakjam") \
                and {h["character"] for h in humans} == set(career_sessions.CTM_RIVALS[race["location"] - 14]):
            out.append(("max", "duel", 1))
    return out


def heat_facts(h, ahead, ev, loc, engine, ssx3, timed):
    """A finished heat's: its time or score against the fixed lists, the gap to the rider AHEAD (its row, or None), the
    height ridden."""
    v, out = h["value"] or 0, []
    if v > 0 and timed:
        best = (MACHINE_MS.get(loc) if ssx3 else PACK_MS.get(engine)) if ev == "race" else None
        if best and v < best:
            out.append(("set", "beat-machine", str(loc) if ssx3 else engine))
        out.append(("max", "photo", int(ahead is not None and (ahead["value"] or 0) > 0
                                        and 0 <= v - ahead["value"] < 500)))
    elif v > 0:
        out += [("max", "best-score", v), ("sum", "points", v)]
        if ssx3 and v > GOLD_SCORES.get(loc, v):
            out.append(("set", "beat-gold", loc))
    if ssx3:
        run = LISTS["peak_runs"].get(f"{ev}-{loc}", [loc])
        out.append(("sum", "drop-ft", sum(LISTS["drop_ft"].get(str(x), 0) for x in run)))
    return out


def apply(agg, facts):
    """FACTS (run_facts) onto AGG. @return the keys that changed"""
    changed = set()
    for how, key, v, *by in facts:
        old = agg.get(key)
        if how == "sum":
            new = (old or 0) + v
        elif how == "max":
            new = max(old or 0, v)
        elif how == "bits":
            new = (old or 0) | v
        elif how == "by":
            new = dict(old or {})
            new[by[0]] = new.get(by[0], 0) + v
        else:
            new = old if old and v in old else sorted((old or []) + [v])
        if new and new != old:
            agg[key] = new
            changed.add(key)
    return changed


# ---- the rules ----
# RULES[id] = (function, the keys it reads). A function takes a Ctx and gives the progress in the list's unit: one
# number, or a list with one per step where the steps count different things; (number, of) when only the hub knows the
# last step's goal. "career" and "replays" are read from their tables and are kept once earned (KEPT).

RULES, KEPT = {}, set()


def rule(aid, *keys):
    def put(fn):
        RULES[aid] = (fn, frozenset(keys))
        if keys[0] in ("career", "replays", "lookouts"):
            KEPT.add(aid)
        return fn
    return put


class Ctx:
    """What the rules read for one account: its AGG, and its career (the store's summary's two parts and the trophies'
    bits), None without one."""

    def __init__(self, db, aid, agg, career=False):
        self.db, self.aid, self.agg, self._career = db, aid, agg, career

    def n(self, key):
        return self.agg.get(key) or 0

    def many(self, key, of=None):
        have = self.agg.get(key) or []
        return len(have) if of is None else len(set(have) & set(of))

    @property
    def career(self):
        if self._career is False:
            self._career = career_of(self.db, self.aid)
        return self._career

    def medals(self, types, least):
        """How many of the career's score TYPES have a medal of LEAST or better."""
        pts = career_boards.CTM_MEDAL_POINTS
        rows = self.career["account"].get("scores", []) if self.career else []
        return sum(1 for i in types if i < len(rows) and pts.get(rows[i].get("medal") or "", 0) >= pts[least])

    def riders(self):
        return list(self.career["characters"].values()) if self.career else []


def has_table(db, name):
    return db.execute("SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?", (name,)).fetchone() is not None


def meta_json(db, key):
    r = db.execute("SELECT value FROM meta WHERE key = ?", (key,)).fetchone()
    return json.loads(r[0]) if r else None


def career_of(db, aid):
    """AID's career as the rules read it, or None."""
    if not has_table(db, "careers"):
        return None
    r = db.execute("SELECT summary, substr(records, ?, 4) AS awards FROM careers WHERE account_id = ?",
                   (AWARDS_AT + 1, aid)).fetchone()
    if r is None:
        return None
    return career_read(db, json.loads(r["summary"]), r["awards"])


def career_read(db, s, awards):
    """A career as the rules read it, from its summary S and the four bytes of AWARDS in its records."""
    return {"account": s.get("account", {}), "characters": s.get("characters", {}),
            "awards": int.from_bytes(bytes(awards), "little"),
            "values": career_boards.ctm_progress_values(s, meta_json(db, "career_totals"))}


@rule("first-chair", "career")
def first_chair(c):
    return c.medals([12], "bronze")             # (score type 12: location 0's event)


@rule("going-up", "career")
def going_up(c):
    a = c.career["account"] if c.career else {}
    return 3 if a.get("peak3") else 2 if a.get("peak2") else 1


@rule("trophy-shelf", "career")
def trophy_shelf(c):
    return c.medals(range(26), "bronze")


@rule("no-hard-feelings", "career")
def no_hard_feelings(c):
    return c.medals(range(6, 12), "gold")       # (beaten: ahead of both rivals)


@rule("long-way-down", "career")
def long_way_down(c):
    return c.medals(range(6), "gold")


@rule("precious-metal", "career")
def precious_metal(c):
    return c.medals(range(6, 26), "platinum")   # (the peak runs have none)


@rule("pocketful-of-snow", "career")
def pocketful_of_snow(c):
    return c.career["values"]["collectibles"] if c.career else 0


@rule("dare-accepted", "career")
def dare_accepted(c):
    return c.career["values"]["big-challenges"] if c.career else 0


@rule("every-corner", "career")
def every_corner(c):
    return bin(int(c.career["account"].get("visited", "0"), 16) & PLACES).count("1") if c.career else 0


@rule("four-of-a-kind", "career")
def four_of_a_kind(c):
    """A peak's four trophies: the award bits 5 + 3 x trophy + peak."""
    bits = c.career["awards"] if c.career else 0
    return sum(all(bits >> (5 + 3 * t + p) & 1 for t in range(4)) for p in range(3))


@rule("fully-tuned", "career")
def fully_tuned(c):
    return max((sum(v >= 55 for v in r["attributes"].values()) for r in c.riders()), default=0)


@rule("signature-moves", "career")
def signature_moves(c):
    return max((sum(len(v) for v in r["ubers"]["owned"]) for r in c.riders()), default=0)


@rule("walk-in-closet", "career")
def walk_in_closet(c):
    """The items the lodges sell for a rider (career.ctm_sold_items), by the rider with the most of them; one with every
    item of its own goes first (the riders' lists are not equally long)."""
    sold = meta_json(c.db, SOLD_META) or {}
    best = (0, None)
    for name, r in (c.career["characters"] if c.career else {}).items():
        items = set(sold.get(name, []))
        have = len(items & set(r["owned"]))
        if items and have == len(items):
            return have, have
        if items and have > best[0]:
            best = (have, len(items))
    return best


@rule("one-trick", "golds")
def one_trick(c):
    return max((c.agg.get("golds") or {}).values(), default=0)


@rule("whole-mountain", "career")
def whole_mountain(c):
    return c.career["account"].get("completion", 0) if c.career else 0


@rule("out-of-the-gate", "events")
def out_of_the_gate(c):
    return c.n("events")


@rule("podium-regular", "podiums")
def podium_regular(c):
    return c.n("podiums")


@rule("clean-sweep", "won-races")
def clean_sweep(c):
    return c.many("won-races")


@rule("quicker-than-the-machine", "beat-machine")
def quicker_than_the_machine(c):
    return c.many("beat-machine", LISTS["machine_s"])


@rule("not-a-scratch", "scratch")
def not_a_scratch(c):
    return c.many("scratch")


@rule("peak-to-peak", "peak-race")
def peak_to_peak(c):
    return c.n("peak-race")                     # (All Peaks rides through the other two)


@rule("mountain-guide", "boards")
def mountain_guide(c):
    return c.many("boards", LISTS["boards"])


@rule("speed-trap", "top")
def speed_trap(c):
    return c.n("top")


@rule("photo-finish", "photo")
def photo_finish(c):
    return c.n("photo")


@rule("feet-off-the-board", "ubers")
def feet_off_the_board(c):
    return c.n("ubers")


@rule("touch-snow", "snow")
def touch_snow(c):
    return c.n("snow")


@rule("field-guide", "monsters")
def field_guide(c):
    return bin(c.n("monsters") & 0xFFFFFF).count("1")


@rule("seven-figures", "best-score")
def seven_figures(c):
    return c.n("best-score")


@rule("raise-the-bar", "beat-gold")
def raise_the_bar(c):
    return c.many("beat-gold")


@rule("all-rounder", "career")
def all_rounder(c):
    """How many of the eight feats have reached each level."""
    levels_ = c.career["account"].get("highlights", []) if c.career else []
    return [sum(v >= k for v in levels_) for k in (1, 2, 3)]


@rule("point-machine", "points")
def point_machine(c):
    return c.n("points")


@rule("jam-session", "jams")
def jam_session(c):
    return c.n("jams")


@rule("hours-aloft", "air")
def hours_aloft(c):
    return c.n("air")


@rule("iron-road", "rail")
def iron_road(c):
    return c.n("rail")


@rule("fresh-snow", "freeride")
def fresh_snow(c):
    return c.n("freeride")


@rule("freerider", "freeride")
def freerider(c):
    return c.n("freeride")


@rule("every-run-on-the-map", "freeride-at")
def every_run_on_the_map(c):
    return sum(v >= 120000 for v in (c.agg.get("freeride-at") or {}).values())


@rule("one-long-line", "long")
def one_long_line(c):
    return c.n("long")


@rule("postcards", "lookouts")
def postcards(c):
    return 0                                    # (no lookouts yet: a later round)


@rule("shared-chair", "people")
def shared_chair(c):
    return int(c.n("people") >= 2)


@rule("rope-team", "together")
def rope_team(c):
    return c.many("together")


@rule("old-friends", "duel")
def old_friends(c):
    return c.n("duel")


@rule("carpool", "with-friend")
def carpool(c):
    return c.n("with-friend")


@rule("good-sport", "showoffs")
def good_sport(c):
    return c.n("showoffs")


@rule("full-house", "people")
def full_house(c):
    return int(c.n("people") >= 6)


@rule("regular-business", "events")
def regular_business(c):
    return c.n("events")


@rule("everest-and-back", "drop-ft")
def everest_and_back(c):
    return c.n("drop-ft") * 3048 // 10000


@rule("whole-cast", "cast")
def whole_cast(c):
    return c.many("cast")


@rule("home-movies", "replays")
def home_movies(c):
    return c.db.execute("SELECT COUNT(*) FROM replay_saves s JOIN replays p ON p.code = s.code JOIN race_riders rr ON "
                        "rr.run_key = p.run_key AND rr.account_id = s.account_id WHERE s.account_id = ?",
                        (c.aid,)).fetchone()[0]


def pack_steps(c, game):
    """Boards and courses of GAME with a finished run: every course has a Jam, all but the Trick Tutorial a Race."""
    boards = {f"{e}:{k}" for e in PACK_COURSES[game] for k in ("race", "jam") if (e, k) != ("TRK_TRICK", "race")}
    have = boards & set(c.agg.get("pack-boards") or [])
    courses_ = len({b.split(":")[0] for b in have})
    return [courses_, courses_, len(have)]


@rule("tricky-tourist", "pack-boards")
def tricky_tourist(c):
    return pack_steps(c, "tricky")


@rule("class-of-2000", "pack-boards")
def class_of_2000(c):
    return pack_steps(c, "ssx")


@rule("tricky-machine", "beat-machine")
def tricky_machine(c):
    return c.many("beat-machine", LISTS["machine_tricky_s"])


@rule("ssx-machine", "beat-machine")
def ssx_machine(c):
    return c.many("beat-machine", LISTS["machine_ssx_s"])


@rule("then-and-now", "pack-boards")
def then_and_now(c):
    have = {b.split(":")[0] for b in c.agg.get("pack-boards") or []}
    return sum(a in have and b in have for a, b in LISTS["both_courses"])


READERS = {}                            # a fact's key -> the achievements that read it
for _id, (_fn, _keys) in RULES.items():
    for _k in _keys:
        READERS.setdefault(_k, []).append(_id)


def progress(c, aid):
    """Achievement AID for C. @return (steps done, the progress toward the next step in its unit, the last step's goal
    when the list leaves it open)"""
    steps, v = ACH[aid]["steps"], RULES[aid][0](c)
    of = None
    if isinstance(v, tuple):
        v, of = v
    vals = v if isinstance(v, list) else [v] * len(steps)
    done = 0
    for s, n in zip(steps, vals):
        at = s["at"] if s["at"] is not None else of
        if at is None or n < at:
            break
        done += 1
    return done, vals[min(done, len(steps) - 1)], of
