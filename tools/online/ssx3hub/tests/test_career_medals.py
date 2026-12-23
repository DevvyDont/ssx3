"""The medals a career has won."""
import os
import queue
import shutil
import sys
import tempfile
import time
import types

from .. import (
    accounts, career, career_boards, career_sessions, career_store, core, fixture, profiles, ranked_queue, records)


def ctm_medals_self_test():
    """Round K19: the medals each rider has won, counted from the records: made-up event segments of every kind through
    the hub's own path (the server's "event over" line read by CtmSegment.take, then ctm_record_event): a Race's three
    heats one medal, a repeat, a Freestyle platinum, the rival events, the peak runs, co-op (each player's own medal
    for the rider it rode), the duel; none for a lost final, a missed run, a quit (a drop's end too) or a crash. Then
    what stops counting (a voided event, one rider's void, a removed run, and each back again), the reads (the game's
    career, the profile hidden and shown, the export, One Trick's count), the wipe with a new career after it, and a
    deleted account."""
    import io
    core.S = core.State()
    saved_g, saved_state, saved_alpha = (career.CTM, records.RECORDS), core.ARGS.state, core.ARGS.alpha
    tmp = tempfile.mkdtemp(prefix="ssx3_k19_test_")
    core.ARGS.state, core.ARGS.alpha = os.path.join(tmp, "hub_state.json"), False
    out, real, fails = io.StringIO(), sys.stdout, []

    def check(what, cond):
        if not cond:
            fails.append(what)
    CR = career_store.career_rec()
    A, B = accounts.Account(9500001, "MedalsA", "discord"), accounts.Account(9500002, "MedalsB", "discord")
    for a in (A, B):
        a.name_set, a.events = True, queue.Queue()
        core.S.accounts[a.id] = a
    n = [0]

    def event(over, loc, ev=0, ch=4, mate=None, score=False, heats=1, ended=True):
        """A career event of A as CH (MATE: B rides along as that character) whose server ends with OVER. @return its
        run_key"""
        n[0] += 1
        d = os.path.join(tmp, "runs", f"ctm1_{n[0]:02d}_event{loc}_1")
        os.makedirs(d)
        seg = career_sessions.CtmSegment.__new__(career_sessions.CtmSegment)
        seg.kind, seg.event, seg.location, seg.number, seg.character, seg.slot = "event", ev, loc, n[0], ch, 0
        seg.sess = types.SimpleNamespace(id=1, acc=A)
        seg.acc, seg.dir, seg.run_key, seg.wire_id = A, d, os.path.basename(d), n[0]
        seg.log_path, seg.started_at = os.path.join(d, "server.log"), time.time()
        seg.result, seg.rode, seg.start_hash, seg.last_hash = "", True, "a0" * 32, "a1" * 32
        seg.records, seg.xp, seg.records_by, seg.xp_by = None, None, {}, {}
        seg.stored = [{"kind": "segment"}] if ended else []
        seg.parts = [seg] + ([types.SimpleNamespace(acc=B, start_hash="b0" * 32, last_hash="b1" * 32, slot=1,
                                                    character=mate)] if mate is not None else [])
        t = "s" if score else "t"
        text = "".join(
            f"[net] server: slot {s} crossed the finish line at race tick {h * 9000 - 9 + s} (the player driving; the "
            "bot drove 0 ticks)\n" for h in range(1, heats + 1) for s in range(len(seg.parts)))
        text += "".join(
            f"[ctm] event heat {h} (segment heat {h}) over at race tick {h * 9000}: place 1, "
            f"{'score' if score else 'time'} 8000; next heat 0; another heat; riders 0: c{ch} p1 {t}8000"
            + (f"; 1: c{mate} p2 {t}8100" if mate is not None else "") + "\n" for h in range(1, heats + 1))
        with open(seg.log_path, "w") as f:
            f.write(text + (f"[ctm] event over: {over}\n" if over else ""))
        seg.read_at = 0
        for line in seg.read_log():
            seg.take(line)
        check(f"the whole line read ({len(over)} characters)", seg.result == over)
        career_boards.ctm_record_event(seg)
        return seg.run_key

    def won(acc):
        """ACC's count as {(character, kind, medal): n}."""
        with records.RECORDS.mu:
            m = career_boards.ctm_medals_of(records.RECORDS.db, acc.id)
        return {(c, k, medal): x for c, kinds in m.items() for k, v in kinds.items() for medal, x in v.items() if x}

    def solo(medal, heat=3):
        return (f"the event's end: {medal}, place 1 in the final (heat {heat} of the segment); medal {medal}, cash "
                "$10000")
    sys.stdout = out
    try:
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        check("ctm_setup_store", career.ctm_setup_store(records.RECORDS) == "")
        event(solo("gold"), 0)                  # before the career was made: another career's (a wiped one's)
        for a in (A, B):
            career.CTM.store.create(a.id, CR.build(fixture.ctm_made_up_records()), "alpha")
        check(f"events from before the career don't count ({won(A)})", won(A) == {})
        # what counts: solo
        first = event(solo("gold"), 0, heats=3)
        check(f"a Race's three heats: one medal ({won(A)})", won(A) == {(4, "race", "gold"): 1})
        event(solo("gold"), 0, heats=3)
        event(solo("silver"), 0, heats=3)
        check("the same event again counts again, a lower medal as itself",
              won(A) == {(4, "race", "gold"): 2, (4, "race", "silver"): 1})
        event(solo("platinum"), 10, ch=5, score=True)
        for lo, ev, what in ((14, 4, "rival time"), (16, 5, "rival points")):
            event(f"the event's end: gold, the {what} won against the rival, place 1 (heat 1 of the segment); medal "
                  "gold, cash $10000", lo, ev, score=ev == 5)
        event("the event's end: silver, the Peak 2 time run inside its goal, time 60000 (heat 1 of the segment); medal "
              "silver, cash $20000", 15, 7)
        event("the event's end: bronze, the Peak 1 points run inside its goal, score 90000 (heat 1 of the segment); "
              "medal bronze, cash $5000", 14, 9, score=True)
        mine = {(4, "race", "gold"): 2, (4, "race", "silver"): 1, (5, "freestyle", "platinum"): 1,
                (4, "rivals", "gold"): 2, (4, "peak_runs", "silver"): 1, (4, "peak_runs", "bronze"): 1}
        check(f"Freestyle, the rival events, the peak runs ({won(A)})", won(A) == mine)
        # what gives none
        event("the event's end: the final lost, place 4 (heat 3 of the segment): no medal, back to the mountain; medal "
              "no medal, cash $0", 1, heats=3)
        event("the event's end: the Peak 1 time run missed its goal (time 360000: out of its clock): no medal, the run "
              "again from the top; medal no medal, cash $0", 14, 6)
        event("a quit in heat 2 of the segment (the event not decided); medal no medal, cash $0", 0)
        event("", 0, ended=False)
        event("the event's end: the duo lost the final, the duo 3 of 3 (places 5 and 6; heat 3 of the segment): no "
              "medal, back to the mountain; medal no medal, cash $0; partner medal no medal, cash $0", 2, mate=3)
        event("the event's end: the All Peaks points run missed its goal in co-op (the lower score 6670): no medal, "
              "the run again from the top; medal no medal, cash $0; partner medal no medal, cash $0", 16, 11, mate=3,
              score=True)
        check(f"none for a lost final, a missed run, a quit, a crash ({won(A)}, {won(B)})",
              won(A) == mine and won(B) == {})
        # co-op: each player's own medal, for the rider it rode
        event("the event's end: the duo's gold, the duo 1 of 3 in the final (places 2 and 1; heat 3 of the segment); "
              "medal gold, cash $10000; partner medal gold, cash $5000", 0, mate=3, heats=3)
        duel = event("the event's end: the rival points's duel won by the partner (scores 2800 / 3820; heat 2 of the "
                     "segment); medal silver, cash $5100; partner medal gold, cash $10000", 14, 5, ch=5, mate=3,
                     score=True)
        event("the event's end: the duo's gold, the duo 1 of 6 in the final (the duo's score 600000; heat 2 of the "
              "segment); medal platinum, cash $25000; partner medal platinum, cash $25000", 8, mate=4, score=True)
        longest = ("the event's end: gold, the duo won the rival points against the rival pair (scores 12345678 to "
                   "12345678, places 1 and 2; heat 8 of the segment); medal gold, cash $100000; partner medal gold, "
                   "cash $100000")
        event(longest, 16, 5, mate=3, score=True)
        mine.update({(4, "race", "gold"): 3, (5, "rivals", "silver"): 1, (4, "freestyle", "platinum"): 1,
                     (4, "rivals", "gold"): 3})
        theirs = {(3, "race", "gold"): 1, (3, "rivals", "gold"): 2, (4, "freestyle", "platinum"): 1}
        check(f"co-op: each player's own, by the rider it rode, a duel's two ({won(A)}, {won(B)})",
              won(A) == mine and won(B) == theirs)
        # what stops counting, and counts again
        less = {**mine, (4, "race", "gold"): 2}
        with core.LOCK:
            ranked_queue.ranked_void(first, 0, "test", "a test")
        check(f"a voided event stops counting ({won(A)})", won(A) == less)
        with core.LOCK:
            ranked_queue.ranked_void(first, 0, "test", "a test", undo=True)
            ranked_queue.ranked_void(first, A.id, "test", "a test")
        check("one rider's void too, once the event's is undone", won(A) == less)
        with core.LOCK:
            ranked_queue.ranked_void(first, A.id, "test", "a test", undo=True)
            ranked_queue.ranked_void(duel, B.id, "test", "a test")
        check("a rider's void leaves its partner's medal", won(A) == mine
              and won(B) == {**theirs, (3, "rivals", "gold"): 1})
        with core.LOCK:
            ranked_queue.ranked_void(duel, B.id, "test", "a test", undo=True)
        with records.RECORDS.mu:
            run, his = (records.RECORDS.db.execute("SELECT id FROM runs WHERE run_key = ? AND heat = ? AND slot = ?", k)
                        .fetchone()[0] for k in ((first, 2, 0), (duel, 1, 1)))
        records.RECORDS.moderate("remove", "test", "a test", run_id=run)
        check("an event with a removed run stops counting", won(A) == less)
        records.RECORDS.moderate("remove", "test", "a test", run_id=his)
        check("a partner's removed run is the partner's", won(A) == less
              and won(B) == {**theirs, (3, "rivals", "gold"): 1})
        records.RECORDS.moderate("restore", "test", "a test", run_id=his)
        records.RECORDS.moderate("restore", "test", "a test", run_id=run)
        check("and counts again", won(A) == mine and won(B) == theirs)
        # the reads
        got = career.ctm_route("GET", ["v1", "me", "career"], A, {})["career"]["medals_won"]
        check(f"the game's career: a row a rider, most medals first ({got})",
              [(r["character"], r["character_name"], r["race"], sum(r["peak_runs"].values())) for r in got]
              == [(4, "Zoe", {"platinum": 0, "gold": 3, "silver": 1, "bronze": 0}, 2),
                  (5, "Griff", dict.fromkeys(career_boards.CTM_MEDAL_POINTS, 0), 0)])
        core.S.prefs_imported_at = 1.0
        check("the profile: as the career's; the export too", profiles.profile_json(A, B.id)["medals_won"] == got
              and career.ctm_export(A)["medals_won"] == got)
        A.prefs = dict(profiles.prefs_of(A), hidden=True)
        check("hidden stats: none for others, the rider's own still",
              profiles.profile_json(A, B.id)["medals_won"] is None
              and profiles.profile_json(A)["medals_won"] is None
              and profiles.profile_json(A, A.id)["medals_won"] == got)
        keep, career.CTM = career.CTM, None
        check("without --ctm: no such field", "medals_won" not in profiles.profile_json(A, A.id)
              and career_boards.ctm_medals_won(A.id, 4) == 0)
        career.CTM = keep
        check("One Trick's count: gold or better, every kind",
              (career_boards.ctm_medals_won(A.id, 4), career_boards.ctm_medals_won(A.id, 5),
                                                               career_boards.ctm_medals_won(A.id, 4, "bronze"),
                                                               career_boards.ctm_medals_won(A.id, 0)) == (7, 1, 10, 0))
        # the wipe, a new career; a deleted account
        check("the wipe", career_boards.ctm_wipe("alpha") == 0 and won(A) == {} and won(B) == {})
        career.CTM.store.create(A.id, CR.build(fixture.ctm_made_up_records()), "alpha")
        career.CTM.store.create(B.id, CR.build(fixture.ctm_made_up_records()), "alpha")
        check("a new career starts from none", won(A) == {}
              and career.ctm_route("GET", ["v1", "me", "career"], A, {})["career"]["medals_won"] == [])
        event(solo("bronze"), 3, ch=9, mate=None)
        check("and counts its own", won(A) == {(9, "race", "bronze"): 1})
        career.ctm_forget(A)
        check("a deleted account has none", won(A) == {} and career.ctm_export(A) is None)
    finally:
        sys.stdout = real
        career_boards.ctm_records_off()
        core.ARGS.state, core.ARGS.alpha = saved_state, saved_alpha
        career.CTM, records.RECORDS = saved_g
        shutil.rmtree(tmp, ignore_errors=True)
    if fails:
        print("medals won self-test FAILED:\n  " + "\n  ".join(fails) + "\n--- log ---\n" + out.getvalue()[-3000:])
        return 1
    print("medals won self-test passed (round K19: every kind of career event solo and in co-op, repeats, no medal's "
          "ends; voids, removed runs and back; the career, the profile, the export, One Trick's count; the wipe, a "
          "deleted account)")
    return 0
