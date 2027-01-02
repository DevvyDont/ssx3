"""The hub, SSX 3 Online's service (started by ../hub_stub.py). One file a topic:

Players and what they wear
    signin.py           the device flow, access and refresh tokens; discord_signin.py: Discord, invites (the alpha)
    accounts.py         accounts, rider names, bans, deletion, the state file
    presence.py         riders gone silent, and what a restarted game left behind
    gear.py             looks, uber tricks, cheat characters
    profiles.py         a rider's profile; levels.py: XP, levels and what they unlock
    achievements.py     the achievements' rules; achievement_store.py: their steps, XP and rewards, stored and served;
                        achievement_list.py: the list itself (achievements.json); achievement_live.py: earned in a ride
    social.py           friends, blocks, presence, Recent riders; parties.py: parties and invites
Getting into a race
    courses.py          the course table, events, formats and rules; trackpacks.py: the imported courses
    lobbies.py          private lobbies and their spectators
    matchmaking.py      Quick Match's queue; trackvote.py: the vote before a match and the match lobby after it
    ranked_queue.py     the ranked queue, ladder and moderation; ranked_rating.py: the rating and the seasons
The race and after
    races.py            a race server's descriptor, process, standings and results
    server_exe.py       what this hub's race server can do; tokens.py: the connect tokens
    records.py          the records file (results.db) and the leaderboards; replays.py: every match's replay
Online Conquer the Mountain
    career.py           its calls, the shop, its start and stop; career_sessions.py: a session while it is played
    career_store.py     the stored careers; career_boards.py: its boards, medals and progress
The server
    main.py             the command line, start and stop
    http_server.py      requests, limits, event streams, pages; api.py: the /v1 calls
    internal_api.py     the website's API; admin.py: the operator's commands
    core.py             what every file uses: options, state, lock, log
    fixture.py          made-up data for the website's tests; tests/: the self-tests, a file a suite

A name of another file is written with its file, `races.start_race(...)`, `core.S`, never imported by name. Some of them
are set again at run time (core.ARGS, core.S, records.RECORDS, career.CTM ...) and the tests replace others, which a
copied name would not see; and these files need each other in circles, which only works when a name is looked up at the
call. What a file reads while it loads (a table made from COURSES, a base class) comes from a file that does not lead
back to it: core, courses, trackpacks, server_exe, tokens and achievement_list load on their own.
"""
