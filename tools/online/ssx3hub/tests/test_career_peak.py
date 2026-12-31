"""A peak run over several segments."""
import tempfile
import types

from .. import career, career_boards, career_sessions, core, races, records


def ctm_peak_self_test():
    """Round K3e (CTM3_TECH.md 11): the backcountry events' routing: a Transport's start CTM_START_EVENT_KIND + E
    (ctm_transport_next: a rival event at a backcountry, a peak run only from its own peak's, anything else the world
    there; a Race course's event as before); each segment's descriptor (mode, event, the rival in slot 1 by getRival's
    rule, a run alone; descriptor_problem passes it); CtmSession.after (a solo session's event segment, a co-op
    session's world, K11b's; the world after a peak run where its server says it left the rider, from start -2); a
    points event's heats as scores; each event's board. Round K11b: the co-op versions: a co-op session's Transport to a
    backcountry event and its gate at a Freestyle course start their event segments; the descriptors (Freestyle with
    no AI; a rival event's pair, a stand-in for a partner of the pair, the duel with none; a peak run alone); a co-op
    Freestyle heat's line (slots 0-1 the humans, 2-6 the doubled podium) and the records' AI count."""
    fails = []

    def check(what, cond):
        if not cond:
            fails.append(what)

    def arg(loc, start):
        return loc | (start + 1) << 8

    T = career_sessions.ctm_transport_next
    check("a Race course's event as K5's",
          T(arg(0, career_sessions.CTM_START_EVENT)) == {"kind": "event", "location": 0, "start": -1})
    check("rival time at Happiness", T(arg(14, 244)) == {"kind": "event", "location": 14, "start": -1, "event": 4})
    check("rival points at Ruthless", T(arg(15, 245)).get("event") == 5)
    check("Peak 1's time run from Happiness", T(arg(14, 246)).get("event") == 6)
    check("Peak 1's time run not from Ruthless", T(arg(15, 246)) == {"kind": "world", "location": 15, "start": -1})
    check("All Peaks' points run from The Throne", T(arg(16, 251)).get("event") == 11)
    check("a backcountry event at a course: the world", T(arg(3, 244)) == {"kind": "world", "location": 3, "start": -1})
    check("a plain Transport", T(arg(5, -1)) == {"kind": "world", "location": 5, "start": -1})
    saved = (career.CTM, core.ARGS.runs)
    career.CTM, core.ARGS.runs = types.SimpleNamespace(closing=False), tempfile.gettempdir()
    try:
        me = types.SimpleNamespace(name="tester", id=1)
        sess = object.__new__(career_sessions.CtmSession)  # (the session's own members / riders / hash_of / char_of:
                                                           # K12's)
        sess.number, sess.port, sess.id, sess.hash, sess.hash2 = 0, 1, 1, "ab" * 32, None
        sess.character, sess.character2, sess.partner, sess.acc = 3, None, None, me
        sess.away, sess.lodge, sess.order_by, sess.rejoin = {}, {}, {}, set()   # (round K12's)
        for ev, loc, want in ((4, 14, ["mode 5", "event 4", "ai 1", "riders 2", "location 14"]),
                              (5, 15, ["mode 6", "event 5", "ai 1", "riders 2", "location 15"]),
                              (7, 15, ["mode 5", "event 7", "ai 0", "riders 1", "location 15"]),
                              (9, 14, ["mode 6", "event 9", "ai 0", "riders 1", "location 14"])):
            d = career_sessions.CtmSegment(sess, "event", loc, -1, None, ev).descriptor()
            lines = d.splitlines()
            check(f"event {ev}'s descriptor {want}", all(w in lines for w in want) and "career 1" in lines
                  and races.descriptor_problem(d) is None)
            slot1 = [x for x in lines if x.startswith("slot 1 ")]
            rival = {14: 5, 15: 7}.get(loc) if ev in (4, 5) else None   # (Mac rides: Griff at Peak 1; Nate at Peak 2)
            check(f"event {ev}'s slot 1", slot1 == [] if rival is None else
                  len(slot1) == 1 and f" char {rival} " in slot1[0])
        sess.character = 4
        d = career_sessions.CtmSegment(sess, "event", 15, -1, None, 4).descriptor()
        check("Zoe's rival at Peak 2: Nate", any(x.startswith("slot 1 ") and " char 7 " in x for x in d.splitlines()))
        went = []
        s = object.__new__(career_sessions.CtmSession)
        s.state, s.leaving, s.partner, s.next, s.acc = "running", False, None, None, me
        s.away, s.lodge, s.order_by, s.rejoin = {}, {}, {}, set()
        s.go = lambda: went.append(s.next)
        s.park = lambda why, nxt, station=None: went.append(("park", why))
        s.end = lambda why: went.append(("end", why))
        w = types.SimpleNamespace(kind="world", boundary=("transport", arg(14, 244), 17), state="done", where=17,
                                  location=17)
        s.cur = w
        s.after(w)
        check("a world's Transport to a rival event", went[-1:] == [{"kind": "event", "location": 14, "start": -1,
                                                                    "event": 4}])
        s.partner = types.SimpleNamespace(name="partner", id=2)
        s.after(w)
        check("K11b: a co-op session's Transport to a rival event: its segment",
              went[-1:] == [{"kind": "event", "location": 14, "start": -1, "event": 4}])
        w.boundary = ("event", 0, 9)            # (a Freestyle course's gate: Big Air at location 9)
        s.after(w)
        check("K11b: a co-op session at a Freestyle course's gate: its event",
              went[-1:] == [{"kind": "event", "location": 9, "start": -1}])
        w.boundary = ("transport", arg(9, career_sessions.CTM_START_EVENT), 17)
        s.after(w)
        check("K11b: a co-op Transport to a Freestyle event: its segment",
              went[-1:] == [{"kind": "event", "location": 9, "start": -1}])
        w.boundary = ("transport", arg(15, 246), 17)    # (Peak 1's run not from Ruthless: the world there)
        s.after(w)
        check("K11b: a co-op Transport to a run from the wrong backcountry: the world",
              went[-1:] == [{"kind": "world", "location": 15, "start": -1}])
        s.partner = None
        e = types.SimpleNamespace(kind="event", boundary=None, parts=[], gone=0, state="done", where=1, location=14, event=6,
                                  result="the event's end: silver, the Peak 1 time run inside its goal, time 41402")
        s.cur = e
        s.after(e)
        check("after a peak run: the world where it left the rider", went[-1:] == [{"kind": "world", "location": 1,
                                                                                   "start": core.ARGS.ctm_event_exit}])
        e.result = ("the event's end: the Peak 1 time run missed its goal (time 360000): no medal, the run again "
                    "from the top")
        for i in range(career_sessions.CTM_RUN_TRIES - 1):
            s.after(e)
        check("a missed run again from the top, 7 times", went[-7:] == [{"kind": "event", "location": 14, "start": -1,
                                                                         "event": 6}] * 7)
        s.after(e)
        check("then the world where it left the rider", went[-1:] == [{"kind": "world", "location": 1,
                                                                       "start": core.ARGS.ctm_event_exit}])
        e.result, e.where = "the event's end: gold, the rival time won against the rival, place 1", 14
        s.after(e)
        check("after a rival event: its backcountry", went[-1:] == [{"kind": "world", "location": 14,
                                                                     "start": core.ARGS.ctm_event_exit}])
        # round COCHAL: a co-op event's "boundary quit": both riders' End Event (they sit side by side, COFLOW), a peak
        # run's Restart Event, one's Quit (it leaves; the other rides on alone)
        mate, left = types.SimpleNamespace(name="partner", id=2), []

        def leave(acc, why):
            left.append(acc.id)
            s.acc, s.partner = s.other(acc), None

        s.leave = leave
        e.parts = [types.SimpleNamespace(slot=0, acc=me), types.SimpleNamespace(slot=1, acc=mate)]
        alone = {"kind": "world", "location": 14, "start": core.ARGS.ctm_event_exit}
        both = dict(alone, start=career_sessions.CTM_EVENT_SIT)
        for quit_arg, want, gone in ((career_sessions.CTM_VOTE_END, both, []), (1, alone, [2]), (0, alone, [1]),
                                     (career_sessions.CTM_VOTE_RESTART, {"kind": "event", "location": 14, "start": -1,
                                                                         "event": 6}, [])):
            s.acc, s.partner, s.hash2 = me, mate, "cd" * 32
            left.clear()
            e.boundary = ("quit", quit_arg, 14)
            s.after(e)
            check(f"COCHAL: an event's quit {quit_arg}: {want['kind']}, who left {gone}", went[-1] == want
                  and left == gone)
        s.acc = me
        # round K11b: the co-op descriptors (the session's two riders: the host P and the partner Q)
        sess.partner, sess.hash2 = types.SimpleNamespace(name="partner", id=2), "cd" * 32

        def coop(c0, c1, ev, loc):
            sess.character, sess.character2 = c0, c1
            g = career_sessions.CtmSegment(sess, "event", loc, -1, None, ev)
            d = g.descriptor()
            ls = d.splitlines()
            return g, ls, [int(x.split()[5]) for x in ls if x.startswith(("slot 2 ", "slot 3 "))], \
                races.descriptor_problem(d)
        g, ls, ai, bad = coop(4, 0, 0, 9)
        check(f"K11b: co-op Big Air: two humans, no AI, career 2 ({bad})", bad is None and all(
            x in ls for x in ("mode 2", "event 3", "humans 2", "ai 0", "riders 2", "career 2", "career_podium 1",
                              f"career_rec 1 {'cd' * 32}")) and ai == [] and len(g.parts) == 2
              and any(x.startswith("slot 1 ctrl 1 char 0 ") for x in ls))
        g, ls, ai, bad = coop(4, 0, 4, 14)
        check(f"K11b: co-op rival time at Peak 1: the pair Mac and Griff ({ai}, {bad})", bad is None and ai == [3, 5]
              and all(x in ls for x in ("mode 5", "event 4", "humans 2", "ai 2", "riders 4", "career 2")))
        g, ls, ai, bad = coop(4, 3, 5, 14)
        check(f"K11b: the partner Mac: Griff and a stand-in ({ai}, {bad})", bad is None and len(ai) == 2
              and ai[0] == 5 and ai[1] not in (3, 4, 5) and 0 <= ai[1] < 10 and "event 5" in ls)
        g, ls, ai, bad = coop(5, 3, 4, 14)
        check(f"K11b: the partners are the pair: the duel, no AI ({ai}, {bad})", bad is None and ai == []
              and all(x in ls for x in ("ai 0", "riders 2", "humans 2")))
        g, ls, ai, bad = coop(7, 4, 4, 15)
        check(f"K11b: Nate and Zoe at Peak 2: the duel ({ai})", ai == [] and "riders 2" in ls)
        g, ls, ai, bad = coop(4, 0, 9, 14)
        check(f"K11b: a co-op points run: the two alone ({bad})", bad is None and ai == []
              and all(x in ls for x in ("mode 6", "event 9", "humans 2", "ai 0", "riders 2", "career 2")))
        sess.character, sess.character2 = 4, 0
        g = career_sessions.CtmSegment(sess, "event", 0, -1, None, 0)
        d = g.descriptor().splitlines()
        check("K11: the co-op Race's descriptor as before (4 AI, 6 riders)", all(
            x in d for x in ("mode 0", "event 0", "ai 4", "riders 6")) and len([x for x in d if x.startswith(
                "slot ")]) == 6)
        sess.partner, sess.hash2 = None, None
    finally:
        career.CTM, core.ARGS.runs = saved
    text = ("[ctm] event heat 3 (segment heat 3) over at race tick 6681: place 3, score 30000; next heat 0; the event "
            "decided; riders 0: c4 p3 s30000; 1: c0 p3 s30000; 2: c3 p1 s142840; 3: c8 p2 s105240; 4: c6 p4 s47200; "
            "5: c2 p5 s26880; 6: c7 p6 s15280\n")
    h = career_boards.ctm_event_heats(text, False)
    check("K11b: a co-op Freestyle heat: the humans' own scores, the duo's place, the doubled podium",
          h and h[0][1][0] == dict(h[0][1][0], place=3, value=30000) and h[0][1][1]["value"] == 30000
          and h[0][1][2]["value"] == 142840 and len(h[0][1]) == 7)
    text = ("[ctm] event heat 1 (segment heat 1) over at race tick 900: place 1, time 54321; next heat 0; the event "
            "decided; riders 0: c4 p1 t54321; 1: c3 p2 t40000\n")
    h = career_boards.ctm_event_heats(text, False)
    check("a points event's heats as scores", h and h[0][1][0]["value"] == 54321 and h[0][1][1]["value"] == 40000)
    check("a timed event's heats in ms", career_boards.ctm_event_heats(text)[0][1][0]["value"] == 54321 * 1000 // 60)
    h = career_boards.ctm_event_heats(text.replace("time 54321", "time 360000").replace("t54321", "t360000"))
    check("a run out of its clock: no time", h[0][1][0]["dnf"] == 1 and h[0][1][0]["value"] == -1)
    h = career_boards.ctm_event_heats(
        "[ctm] event heat 1 (segment heat 1) over at race tick 48035: place 0, time 42000; next heat "
        "1; out of heats; riders 0: c4 p0 t42000; 1: c3 p0 t360000\n")
    check("K16: a peak run without a medal has no place, for either rider (no win, podium or XP bonus for one)",
          [(v["place"], v["dnf"]) for _, v in sorted(h[0][1].items())] == [(None, 0), (None, 1)])
    for ev, loc, bid in ((4, 14, "race-abc1"), (5, 15, "bcjam-dbc2"), (6, 14, "peakrace-abc1"),
                         (8, 16, "peakrace-ebc3"), (10, 15, "peakjam-dbc2")):
        check(f"event {ev}'s board {bid}",
              f"{career_sessions.CTM_PEAK_EVENTS[ev][0]}-{records.LOCATION_CODES[loc].lower()}" == bid
              and bid in records.BOARDS)
    print("career backcountry events self-test:", "OK (round K3e: the Transport's start, the descriptors, the routing, "
          "the scores, the boards; round K11b: the co-op routing and descriptors)" if not fails else "FAIL: "
          + "; ".join(fails))
    return 1 if fails else 0
