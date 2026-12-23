"""--self-test: every suite in turn, and the clock and timers they share."""
import math
import threading
import time

from .. import core
from . import (
    test_alpha, test_career, test_career_boards, test_career_medals, test_career_peak, test_courses, test_inputlogs,
    test_internal_api, test_levels, test_matchmaking, test_parties, test_presence, test_ranked, test_rated,
    test_records, test_replays, test_sandbox, test_signin, test_social, test_spectators, test_tokens, test_trackpacks,
    test_trackvote)


def steady_clock():
    """Round SF: --self-test's own wall clock, which never steps: the wall time when made, then time.monotonic's
    progress (run installs it as time.time for the suites; their "real" time is this one). A system clock that steps
    reorders the started_at / ended_at of the suites' sub-second races: on 2026-12-17 this PC's WSL2 clock stepped
    back 7 s and forward 6.5 s every 5.5 s, and the ranked loopback season's replay walked a race out of its live
    order, /v1/me/replays listed an older replay first. Real races last minutes, so the hub keeps the system clock.
    Each reading is later than the one before (the next float up at least: no ties at a coarse clock resolution).
    @return the clock, a function of no arguments"""
    w0, mono, last = time.time(), time.monotonic, [0.0]     # (time.monotonic as it is now: never a suite's fake one)
    m0 = mono()

    def now():
        t = w0 + (mono() - m0)
        if t <= last[0]:
            t = math.nextafter(last[0], math.inf)
        last[0] = t
        return t
    return now


def timers_stop():
    """Round SF: between --self-test's suites, the timers a suite left (its races' Race Again votes, vote_due)
    cancelled and joined. One that fired under a later suite's fake time.monotonic re-armed itself for ~43 h (its
    vote_ends on the real clock less the fake now, 9000 s) and the process never exited: the internal suite's 16
    votes fall due 20 s on, 2 s after the matchmaking suite on a quiet PC, so a slower run (two self-tests at once)
    has them fire inside the party or matchmaking suite's fake clock."""
    for _ in range(5):                          # (a vote_due under way when cancelled may start one more)
        left = [t for t in threading.enumerate() if isinstance(t, threading.Timer) and t.is_alive()]
        if not left:
            return
        for t in left:
            t.cancel()
        for t in left:
            t.join(5.0)


def row_of_slot(results, slot):
    """race.results' rider row of SLOT ({} when none)."""
    return next((r for r in results.get("riders", []) if r.get("slot") == slot), {})


def _status(fn):
    """A call's HTTP status (a Fail's, or 200)."""
    try:
        fn()
        return 200
    except core.Fail as f:
        return f.status


SUITES = (test_tokens.self_test, test_signin.auth_self_test, test_presence.presence_self_test,
          test_alpha.alpha_self_test, test_courses.tracks_self_test, test_records.records_self_test,
          test_levels.xp_self_test, test_ranked.ranked_self_test, test_rated.rated_self_test,
          test_inputlogs.inputlog_self_test, test_replays.replays_self_test, test_internal_api.internal_self_test,
          test_sandbox.sandbox_self_test, test_trackpacks.packs_self_test, test_social.social_self_test,
          test_parties.party_self_test, test_matchmaking.matchmaking_self_test, test_trackvote.trackvote_self_test,
          test_spectators.spectators_self_test, test_career.career_self_test, test_career_boards.ctm_boards_self_test,
          test_career_peak.ctm_peak_self_test, test_career_medals.ctm_medals_self_test)


def run():
    """--self-test: the suites in order, up to the first that fails. @return the exit code"""
    core.ARGS.ranked_queue = True               # (round MM: the suites test the ranked queue; one check turns it off)
    wall, time.time = time.time, steady_clock()     # (round SF: the suites' clock never steps)
    try:
        for suite in SUITES:
            try:
                if suite():
                    return 1
            finally:
                timers_stop()                   # (round SF: none of a suite's timers fires in the next one)
        return 0
    finally:
        time.time = wall
