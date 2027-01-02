"""--self-test: every suite in turn."""
import time

from .. import core
from . import (
    helpers, test_achievement_live, test_achievements, test_alpha, test_career, test_career_boards, test_career_medals,
    test_career_peak, test_courses, test_inputlogs, test_internal_api, test_levels, test_matchmaking, test_parties,
    test_presence, test_ranked, test_rated, test_records, test_replays, test_sandbox, test_signin, test_social,
    test_spectators, test_tokens, test_trackpacks, test_trackvote)

SUITES = (test_tokens.self_test, test_signin.auth_self_test, test_presence.presence_self_test,
          test_alpha.alpha_self_test, test_courses.tracks_self_test, test_records.records_self_test,
          test_levels.xp_self_test, test_ranked.ranked_self_test, test_rated.rated_self_test,
          test_inputlogs.inputlog_self_test, test_replays.replays_self_test, test_internal_api.internal_self_test,
          test_sandbox.sandbox_self_test, test_trackpacks.packs_self_test, test_social.social_self_test,
          test_parties.party_self_test, test_matchmaking.matchmaking_self_test, test_trackvote.trackvote_self_test,
          test_spectators.spectators_self_test, test_career.career_self_test, test_career_boards.ctm_boards_self_test,
          test_career_peak.ctm_peak_self_test, test_career_medals.ctm_medals_self_test,
          test_achievements.achievements_self_test, test_achievement_live.live_self_test)


def run():
    """--self-test: the suites in order, up to the first that fails. @return the exit code"""
    core.ARGS.ranked_queue = True               # (round MM: the suites test the ranked queue; one check turns it off)
    wall, time.time = time.time, helpers.steady_clock()     # (round SF: the suites' clock never steps)
    try:
        for suite in SUITES:
            try:
                if suite():
                    return 1
            finally:
                helpers.timers_stop()                   # (round SF: none of a suite's timers fires in the next one)
        return 0
    finally:
        time.time = wall
