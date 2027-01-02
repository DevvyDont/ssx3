"""What is earned in a ride (round ACLIVE; docs/online/HUB.md 98): told in it, and still there whatever comes next."""
import io
import json
import os
import queue
import shutil
import sys
import tempfile
import time
import types

from .. import (
    accounts, achievement_list, achievement_live, achievement_store, achievements, career, career_boards, career_store,
    core, fixture, levels, races, ranked_queue, records)
from . import test_achievements

FIRST = 9700001


def line(slot=0, heat=1, ms=100000, hands=90000, **kw):
    """A rider's counters as the server writes them during the ride."""
    return (f"[feat] heat {heat} slot {slot}: hands_ms {hands}, " + "".join(
        f"{k} {v:X}, " if k == "monsters" else f"{k} {v}, " for k, v in kw.items()) + f"ms {ms}\n")


def way(loc, tick, by="ride"):
    return f"[feat] slot 0 at location {loc}, tick {tick}, by {by}\n"


# every kind a ride can earn: (its step, the event, its location, the lines just short of it, the ones that reach it)
COURSES = "".join(way(i, 1 + 7300 * i) for i in range(17))
CASES = (
    (("feet-off-the-board", 1), "race", 0, line(ubers=0), line(ubers=1)),
    (("touch-snow", 1), "race", 0, line(snow=0), line(snow=1)),
    (("field-guide", 1), "slopestyle", 5, line(monsters=3), line(monsters=0x103)),
    (("speed-trap", 1), "race", 0, line(top_cms=3194), line(top_cms=3195)),
    (("seven-figures", 1), "slopestyle", 5, line(score=99999), line(score=100000)),
    (("seven-figures", 3), "bigair", 8, line(score=999999), line(score=1000000)),
    (("hours-aloft", 1), "race", 0, line(air_ms=599999), line(air_ms=600000)),
    (("iron-road", 1), "race", 0, line(rail_cm=99999), line(rail_cm=100000)),
    (("fresh-snow", 1), "freeride", 0, line(ms=620000, hands=599999), line(ms=620000, hands=600000)),
    (("freerider", 1), "freeride", 0, line(ms=3700000, hands=3599999), line(ms=3700000, hands=3600000)),
    (("every-run-on-the-map", 1), "freeride", 0, COURSES + line(ms=2060000, hands=2060000),
     line(ms=2070000, hands=2070000)),
    (("one-long-line", 1), "freeride", 16, way(16, 1, "start") + way(5, 900) + line(ms=100000), way(17, 6000)),
)


def live_self_test():  # noqa: C901
    """Every kind of step a ride gives: not before its number; then stored and told in the ride, and still there after
    a quit, a hub that stops at once, a rebuild; told once. What counts for nothing; sums counted once; a void; an
    older game; a career's world."""
    core.S = core.State()
    keep = ("state", "alpha", "test_force_event", "crash_dir")
    saved_g, saved_args = (career.CTM, records.RECORDS), {k: getattr(core.ARGS, k) for k in keep}
    tmp = tempfile.mkdtemp(prefix="ssx3_live_test_")
    core.ARGS.state, core.ARGS.alpha = os.path.join(tmp, "hub_state.json"), False
    core.ARGS.test_force_event, core.ARGS.crash_dir = None, ""
    out, real, real_time, fails, clock = io.StringIO(), sys.stdout, time.time, [], [float(fixture.FIXTURE_T0)]
    path, CR, made = os.path.join(tmp, "results.db"), career_store.career_rec(), []

    def check(what, cond):
        if not cond:
            fails.append(what)

    def rider(features=("achlive",)):
        a = accounts.Account(FIRST + len(made), f"Live{len(made)}", "email")
        a.name_set, a.created, a.features = True, clock[0], frozenset(features)
        core.S.accounts[a.id] = a
        made.append(a)
        return a

    def ride(humans, ev="race", loc=0):
        """An event under way. @return it, with its log's reader (live)"""
        mode = {"race": 0, "freeride": 4}.get(ev, 1)
        lobby = types.SimpleNamespace(code="LVTEST", host=humans[0], settings={"empty_slots": 0})
        r = races.Race(humans, {"pack": -1, "location": loc, "engine": "", "title": "x", "mode": mode}, lobby, None)
        check(f"the test's event is {ev} ({r.event})", r.event == ev)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path, r.proc, r.ended, r.state = os.path.join(r.dir, "server.log"), None, False, "racing"
        open(r.log_path, "w").close()
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        r.live = achievement_live.of_race(r)
        return r

    def says(r, text):
        """R's server writes TEXT; the hub reads it."""
        clock[0] += 1
        with open(r.log_path, "a") as f:
            f.write(text)
        r.live.read(r.log_path)

    def over(r, left=()):
        """R's end; LEFT: the slots whose player has quit, the bot riding for them."""
        n = len(r.humans)
        with open(r.log_path, "a") as f:
            f.write("".join(f"[net] server: slot {s} crossed the finish line at race tick {12000 + 100 * s} (the "
                            f"{'bot' if s in left else 'player'} driving; the bot drove 0 ticks)\n" for s in range(n))
                    + "[net] server: heat 1 riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick "
                    "12500, the race's end: " + "; ".join(
                        f"{s}: " + ("30000, 170000, 0, 1" if s in left else "200000, 0, 0, 0") for s in range(n))
                    + "\n[race] race 1 standings (rider: place, final score): " + "; ".join(
                        f"{s}: place {s + 1}, score {12000 + 100 * s}" for s in range(6))
                    + "\n[race] race 1 characters (rider: character): " + "; ".join(f"{s}: {s}" for s in range(6))
                    + "\n")
        clock[0] += 300
        r.finish()
        clock[0] += 60

    def news(a):
        """The achievements.new A's game has got since the last look: [(in the ride, {steps})]."""
        rows = []
        while a.events is not None and not a.events.empty():
            k, d = a.events.get()
            if k == "achievements.new":
                rows.append((bool(d.get("ride")), {(i["id"], i["step"]) for i in d["items"]}))
        return rows

    def steps(a):
        with records.RECORDS.mu:
            return set(achievement_store.steps_of(records.RECORDS.db, a.id))

    def ach_xp(a):
        with records.RECORDS.mu:
            return records.RECORDS.db.execute("SELECT COALESCE(SUM(xp), 0) FROM xp_events WHERE account_id = ? AND "
                                              "reason = 'achievement'", (a.id,)).fetchone()[0]

    def counters(a):
        with records.RECORDS.mu:
            return achievement_store.state_of(records.RECORDS.db, a.id)

    def restart():
        """The hub stops where it is and starts again on its file."""
        records.RECORDS.db.close()
        records.RECORDS = records.Records(path, "alpha")
        career.ctm_setup_store(records.RECORDS)
        achievement_store.TOLD.clear()
        achievement_store.LIVE_XP.clear()
        for a in made:
            a.race = a.events = None
        achievement_store.startup(records.RECORDS)

    def holds(what, a, want):
        """A has WANT, each paid once, and the records give the same again."""
        xp = sum(achievement_list.step_xp(*k) for k in steps(a))
        check(f"{what}: there ({sorted(want - steps(a))})", want <= steps(a) and ach_xp(a) == xp)
        with records.RECORDS.mu:
            agg, got = achievement_store.derive(records.RECORDS.db, a.id)
            mine = {k: at for k, at in achievement_store.steps_of(records.RECORDS.db, a.id).items()
                    if k[0] not in achievements.KEPT and k[0] in achievements.RULES}
        check(f"{what}: the records give the same counters, steps and dates again", agg == counters(a) and got == mine)
    sys.stdout, time.time = out, lambda: clock[0]
    try:
        records.RECORDS = records.Records(path, "alpha")
        ranked_queue.ranked_startup()
        check("the store", career.ctm_setup_store(records.RECORDS) == "")
        career.CTM.store.meta_set("career_totals", test_achievements.TOTALS)
        # 1. every kind: short of it nothing, then told in the ride; the player quits; the hub stops; a rebuild
        kinds = {k for k, (_, keys) in achievements.RULES.items()
                 if keys & {"ubers", "snow", "monsters", "top", "best-score", "air", "rail", "freeride", "freeride-at",
                            "long", "beat-gold"}}
        check(f"each kind a ride gives has a case ({sorted(kinds ^ {c[0][0] for c in CASES})})",
              kinds - {c[0][0] for c in CASES} == {"raise-the-bar"})
        for want, ev, loc, short, there in CASES:
            a, what = rider(), f"{want[0]} {want[1]}"
            r = ride([a], ev, loc)
            says(r, short)
            check(f"{what}: one short of it, nothing ({steps(a)})", want not in steps(a))
            news(a)
            says(r, there)
            got = news(a)
            check(f"{what}: stored and told in the ride, once ({got})", want in steps(a) and len(got) == 1
                  and got[0][0] and want in got[0][1])
            says(r, line(ms=10 ** 7, hands=10 ** 7, ubers=1))
            check(f"{what}: not again", not any(want in s for _, s in news(a)))
            mine = steps(a)
            over(r, left=(0,))
            check(f"{what}: the quit takes nothing and says nothing of it again", mine <= steps(a)
                  and not any(mine & s for _, s in news(a)))
            holds(f"{what}, quit", a, mine)
            # ... and a hub that stops in the middle
            b = rider()
            r = ride([b], ev, loc)
            says(r, short + there)
            mine = steps(b)
            restart()
            holds(f"{what}, the hub stopped", b, mine | {want})
            levels.xp_rebuild(records.RECORDS)
            holds(f"{what}, a rebuild", b, mine | {want})
            achievement_store.RULES_VERSION += 1
            achievement_store.startup(records.RECORDS)
            achievement_store.RULES_VERSION -= 1
            achievement_store.startup(records.RECORDS)
            holds(f"{what}, every rider worked out again", b, mine | {want})
            b.events = queue.Queue()
            achievement_store.news(b, stream=True)
            check(f"{what}: not seen, so told at the next start", [s for _, s in news(b)] == [mine | {want}])
        # 2. a whole event: its sums once, the ride's steps not in its results, its level-up there
        a = rider()
        r = ride([a])
        says(r, line(ubers=1, air_ms=5000))
        says(r, line(ubers=3, air_ms=9000, snow=1, rail_cm=10))
        check("two steps at two moments, two messages", [s for _, s in news(a)] == [{("feet-off-the-board", 1)},
                                                                                  {("touch-snow", 1)}])
        in_ride = steps(a)
        with open(r.log_path, "a") as f:
            f.write(line(ubers=4, air_ms=12000, snow=1, rail_cm=20, ms=200000, hands=190000))
        over(r)
        rows = list(a.events.queue)
        said = [s for _, s in news(a)]
        xp = next(x["xp"] for k, d in rows if k == "race.results" for x in d["results"]["riders"]
                  if x.get("id") == a.id)
        check(f"its end: the sums once ({counters(a)})", [counters(a).get(k) for k in ("ubers", "air", "snow", "rail")]
              == [4, 12000, 1, 20])
        check(f"its end: only what the end decides ({said})", len(said) == 1 and not said[0] & in_ride
              and ("out-of-the-gate", 1) in said[0]
              and [x["xp"] for x in xp["lines"] if x["why"] == "achievement"]
              == [sum(achievement_list.step_xp(*k) for k in said[0])])
        check(f"its end: the ride's rewards and level among its own ({xp['unlocked']})",
              {"kind": "title", "id": "touch-snow", "name": "Touch Snow"} in xp["unlocked"])
        holds("a whole event", a, in_ride | said[0])
        key = r.run_key
        restart()
        holds("a whole event, a start later", a, in_ride | said[0])
        # 3. a void takes the ride's steps too, its undo gives them back unsaid; so does a run removed
        before = steps(a)
        with core.LOCK:
            ranked_queue.ranked_void(key, 0, "test", "a test")
        check(f"a void takes them ({steps(a)})", not steps(a) and ach_xp(a) == 0)
        with core.LOCK:
            ranked_queue.ranked_void(key, 0, "test", "a test", undo=True)
        holds("a void undone", a, before)
        run = records.RECORDS.db.execute("SELECT id FROM runs WHERE run_key = ?", (key,)).fetchone()[0]
        records.RECORDS.moderate("remove", "test", "a test", run_id=run)
        check(f"a run removed takes them ({steps(a)})", not in_ride & steps(a))
        records.RECORDS.moderate("restore", "test", "a test", run_id=run)
        holds("a run restored", a, before)
        # 4. what counts for nothing
        a = rider()
        for what, text in (("no hands on", line(ubers=5, hands=30000)), ("a server from before the round",
                           "[feat] heat 1 slot 0: hands_ms 90000, ubers 5\n"), ("a slot nobody has", line(4, ubers=5))):
            r = ride([a])
            says(r, text)
            check(f"{what}: nothing ({steps(a)})", not steps(a) and news(a) == [])
        r = ride([a])
        r.live.race["board_why"] = levels.XP_TEST_RACE
        says(r, line(ubers=5))
        check("a test race: nothing", not steps(a))
        r = ride([a])
        says(r, line(score=900000))
        check("a Race's points are no heat's score", not steps(a))
        r = ride([a])
        with open(r.log_path, "a") as f:
            f.write(line(ubers=1)[:-9])
        r.live.read(r.log_path)
        check("half a line: not read", not steps(a))
        says(r, line(ubers=1)[-9:])
        check("its other half: read", steps(a) == {("feet-off-the-board", 1)})
        says(r, "[match] restart 1 at race tick 900: the run starts again\n" + line(ubers=0, ms=1000, hands=1000))
        over(r)
        holds("an attempt given up keeps what it earned", a, {("feet-off-the-board", 1)})
        b, c = rider(), rider()
        r = ride([b, c])
        says(r, line(1, snow=1))
        check("the other rider's is the other's", not steps(b) and steps(c) == {("touch-snow", 1)} and news(b) == []
              and news(c) == [(True, {("touch-snow", 1)})])
        a = rider()
        r = ride([a], "slopestyle", 5)
        with records.RECORDS.mu, records.RECORDS.tx():
            achievement_store.state_write(records.RECORDS.db, a.id, {"beat-gold": [6, 7]}, "0|0|0", clock[0])
        r.live = achievement_live.of_race(r)
        says(r, line(score=300000))
        check("the gold score itself is not beaten", ("raise-the-bar", 1) not in steps(a))
        says(r, line(score=300010))
        check("raise-the-bar: beaten in the ride", ("raise-the-bar", 1) in steps(a))
        # 5. a game from before the round: its events wait for the end, as before
        a = rider(features=())
        r = ride([a])
        says(r, line(ubers=1))
        check("an older game: earned, not told in the ride", ("feet-off-the-board", 1) in steps(a) and news(a) == [])
        over(r)
        got = news(a)
        check(f"an older game: told after it ({got})", len(got) == 1 and not got[0][0]
              and ("feet-off-the-board", 1) in got[0][1])
        # 6. a career's world: the career as it is now, then its loss; its counters
        a = rider()
        a.events = queue.Queue()
        career.CTM.store.create(a.id, CR.build(test_achievements.career_bytes(flakes=49, missions=9)), "alpha")
        world = achievement_live.Live("world1", [a], None)

        def now(**kw):
            rec = test_achievements.career_bytes(**kw)
            world.career(0, {"summ": json.dumps(CR.summary_of(rec, {}, test_achievements.TOTALS)), "records": rec})
        now(flakes=49, missions=9)
        check(f"a career's world: 49 and 9, nothing ({steps(a)})", not steps(a) and news(a) == [])
        now(flakes=50, missions=9)
        now(flakes=50, missions=10)
        now(flakes=51, missions=10)
        check("a career's world: the 50th, then the 10th, told in the ride", news(a) == [
            (True, {("pocketful-of-snow", 1)}), (True, {("dare-accepted", 1)})])
        world.line(line(snow=1).strip())
        world.look()
        check("a career's world: its counters", news(a) == [(True, {("touch-snow", 1)})])
        mine = steps(a)
        restart()
        holds("a career's world, the server lost before its next commit", a, mine)
        levels.xp_rebuild(records.RECORDS)
        holds("a career's world, a rebuild", a, mine)
        achievement_store.career_ride(records.RECORDS, "world2", line(snow=1, air_ms=5), [a.id])
        world = achievement_live.Live("world3", [a], None)
        world.line(line(monsters=7, air_ms=10).strip())
        world.look()
        achievement_store.career_ride(records.RECORDS, "world3", line(monsters=7, air_ms=30), [a.id])
        check(f"a career's world: its sums once ({counters(a)})", counters(a)["air"] == 35
              and ("field-guide", 1) in steps(a))
        holds("a career's world, its end", a, mine)
        accounts.account_delete(a)
        check("a deleted account: nothing of it left", not records.RECORDS.db.execute(
            "SELECT 1 FROM ach_live WHERE account_id = ?", (a.id,)).fetchone())
        check("nothing was lost to an error", "Error" not in out.getvalue())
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
        print("achievements in the ride self-test FAILED:\n  " + "\n  ".join(fails) + "\n--- log ---\n"
              + out.getvalue()[-2500:])
        return 1
    print(f"achievements in the ride self-test: OK ({len(CASES)} kinds, each one short of its step, then told in the "
          "ride and there after a quit, a hub that stopped, a rebuild; sums once; voids and removed runs; what counts "
          "for nothing; an older game; a career's world)")
    return 0
