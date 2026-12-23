#!/bin/bash
# hub_check.sh: the online hub's gate on this PC's loopback (Windows host, from WSL), round H5B (docs/online/HUB.md
# section 16.6). Each settings profile runs the player's path through the hub against tools/online/hub_stub.py: a
# rendered client ("you": hidden, the D3D11 back end, the profile's settings.ini) goes Online by its pad, signs in on
# the sign-in screen (Cross on "Sign in with Discord"; the stub approves the code), types its rider name (the PC
# keyboard), then Quick Match with a hidden partner, a race, the results, Race Again and the second race's start (the
# hub's test steps quick, again: the pages follow the events; the scripted ride does not finish every track, so the run
# stops once the second race is under way; round P94: the track vote and the match lobby's Go again, see below).
# Round H5B's bug (pc/ui never drawn with fps
# above the game's rate, the player's setting) passed every hidden test, which ran the default settings only: so each
# run also checks that pc/ui was drawn, from the client's "[ui] cost" lines (a screen built for 10 frames or more but
# presented 0 times is a failure). Round OL4: and that no client logged "[ui] text: NOT DRAWN" (pc/ui/uitext.cpp's
# check of every string pc/ui has the game draw: a draw a back end shows, in its place, in every state).
#
#   tools/online/hub_check.sh --exe EXE --out DIR [--profile P]... [--port P] [--frames N] [--no-race]
#                             [--save fixture|DIR] [--humans 1-6] [--track N | --showoff LOC] [--dev-track CODE:MOUNT]
#                             [--env K=V]... [--you-env K=V]... [--race-wait S] [--lobby] [--rules SPEC]
#                             [--browse STEPS] [--third] [--after STEPS]
#                             [--end S] [--exit-case] [--packs DIR [--bot-tracks SPEC] [--bot-fix S]]
#
# EXE: a host_build.py --target win32 ssx3_host.exe (its SDL3.dll: next to it, else play/SDL3.dll). DIR: the results,
# outside the repos (logs; after a crash, minidumps: game memory; never commit them). P (repeatable; default: default
# and pc, in turn): default (settings.ini empty: the defaults), pc (a tester's PC: 1920 x 1080 grown to 2560 x 1369 at
# start as a maximized window, fps uncapped, MSAA 4, the render thread, the perf overlay, the texture pack when
# %USERPROFILE%\Documents\PCSX2\textures\SLUS-20772 exists, ui_images = extend, PS5 prompts), or a settings.ini file (a
# copy of a player's: the hub's keys come from the environment, as play\ssx3_hub.bat's). --frames N dumps the
# client's window every N frames into DIR/PROFILE/frames (about 8 MB a picture at 1920 x 1080). The ports: P (default
# 47900) and up, 10 per profile; the races' P - 400 and up. The disc: the path in tools/.harness/iso_path. Prints a
# line per milestone and profile, and exits 1 when one is missed, pc/ui was not drawn, or a process crashed.
# --no-race stops at the hub (about a minute a profile; no partner, no race).
# Round N6: every run fails on a desync in a client's log ("DESYNC at tick"), a refused connect, or race tables
# ("the race tables HASH": the boot's profiles and rules every online race starts from) that differ between the
# clients and the races' servers. --save S starts the client "you" from a save folder instead of an empty one: S =
# fixture makes one (tools/online/save_fixture.py: a career save whose records differ from the boot's, from the exe's
# own profile 0, SSX3_NET_TABLES_DUMP: one boot of about 30 s more; round DS: every uber choice changed as well), else
# S is a folder (mc0/ and pc/, copied; never a player's real %APPDATA%\SSX3: a copy). Round N6's desync rode only
# with a loaded save; so did 0.6.2's uber (SESSION.md section 37).
# Round N7: --humans 6 runs play\ssx3_hub.bat 6's set-up instead of Quick Match: you create the lobby (the stub's
# first lobby code, K7M2QA), five hidden partners (Partner1-5, the defaults) join it and ready, you start it with six;
# the run stops after race 1's results. Every run checks each rider's points, boost meter and start handicap in every
# log that has them (the clients' and the races' servers'): at the countdown every rider's points 0 and a meter of at
# most 1 (round N7: humans 2-5 started with points and a meter read past the bragging-rights table), at the race's end
# the same in every log; and the results' marks: the local human's row alone, every human's medal (you's log).
# Round N8: --looks (with --humans 6) gives every human random gear (you outfit:11, Partner i outfit:7i), then checks
# the race's looks: every machine (the six clients and the race's server) logs the same look for each slot ("look:
# slot S (RIDER, profile P): ... (look L) ...; shown H of N"), each the one your lobby showed for that rider ("scene:
# FE rider ... RIDER (profile P, look L, shown H of N"): the same bolts (L), the same outfit built (H). Round N9: the
# looks are on by default (SSX3_NET_LOOKS=0 turns them off; SESSION.md 24); --looks-seed S (default 0) takes other
# random gear (you outfit:11+100S, Partner i outfit:7i+100S); and at the barrier each rider wears its look whole on
# every machine ("worn: rider R ...: N parts ...; shown H of M: whole", H the slot's look's shown, N = M <= 52); each
# race's descriptor is kept in DIR (raceN_PORT.race.txt: its look lines replay offline with SSX3_RACE).
# Round N10: --server-crash load|end|T makes race 1's server crash (SSX3_NET_SERVER_CRASH: at its barrier while the
# clients load, at the race's end as the clients reach their results, or at race tick T; SESSION.md 25). The run then
# checks that every client comes back to the hub (no exit: exit 0 at the end) with the popup "Game server crashed",
# and that the stub's log names the crash and its report ("the server crashed (exit ...); crash report: ...").
# Round N11: --track N races SSX 3 location N (0-4: the stub's --track; default its lobby's, Snow Jam);
# --dev-track CODE:MOUNT races an imported track (every process: SSX3_DEV_TRACK=TRK_CODE through Snow Jam's event,
# SSX3_DEV_TRACK_ROW=0/44/-1, SSX3_MOUNTS=MOUNT as a Windows path; e.g. MEGAPLE:builds/x/tracks/megaple/mount; a
# CODE with an underscore is the engine name itself, round T7G: OG_SNOW:builds/x/tracks/og_snow/mount);
# --env K=V (repeatable) adds to every process (the clients and the races' servers), e.g. SSX3_HEAP_GUARD=1;
# --you-env K=V (repeatable, round UX2) adds to the client "you" only, after its own lines (SSX3_HUB_TEST,
# SSX3_FRAME_RANGES for frame dumps of one client).
# --race-wait S: a 6-human race's start to its end may take S seconds (default 600; Tricky's longer courses need more).
# Round OL1b (HUB.md section 25): --lobby runs --humans 2 as a private lobby (you create it, the partner joins and
# readies) instead of Quick Match; --rules SPEC (with --lobby or --humans 3-6) sets the lobby's rules as the host's
# sheet does (SSX3_HUB_TEST rules:SPEC, e.g. loc=8/format=showoff/heats=2/score=total/contact=1; the keys loc,
# format, heats, score, contact, start, session, finish; round PM: ai=0|1, a race's AI riders, checked as the
# descriptor's ai count). Every lobby run then checks that each member's race took
# the lobby's rules: the client's "the descriptor's rules" line on every member equals the race's descriptor
# (raceN.race.txt), and the descriptor carries the host's rules (the stub's last "rules:" line), the lines the race
# server does not take yet (before round OL1a) named as held back. --third (with a 2-human --lobby): a third client
# tries to join; with Showoff it must be kept out (the race has 2 humans). --end S: S seconds into race 1 the stub's
# ctl says `end` (the host's End match): every client must come back to the lobby with "the host ended the match".
# Round OF2 (MODES_ONLINE.md section 12): a Free Ride lobby (--rules loc=14..16/start=N/session=S/finish=0|1) is
# checked by check_freeride: every member's race was a free ride that ended for all of them at one race tick (the
# timer, or with --end the host's End match), each is back in the lobby with no failure popup, the race's server
# ended it too, and the stub's results say "finished" (the timer) or "ended" (the host).
# Round UX2 (HUB.md section 28): --humans N takes 2-6: 3-5 run --humans 6's lobby with N - 1 partners (a Jam needs 3
# or more: --humans 3 --rules loc=6/format=jam; at most 5 game processes with 4). The riders' lines are checked per race
# (each client's lines follow its "race hand-off: race N accepted", each server's are its race's): a Quick Match's Race
# Again may differ from race 1 (a race fills AI), and a heat repeats its countdown. Each race's countdown line holds the
# descriptor's riders (Showoff 2, a Jam its humans, a race 6); its results: a race marks the local human's row, a
# trick event marks none, and a Showoff or a Jam has its outcome line and at most 2 or 3 medals. The stub's Race Again
# keeps a trick event's event and format (with --showoff, every race a Showoff).
# Round EV (MODES_ONLINE.md section 16, fork issue #19): the backcountry's events by --rules loc=14..16/event=race
# (a Race; round HUI, fork issue #83: its AI riders off by default, ai=1 fills to 6 riders) or
# loc=14..16/event=bcjam/format=jam|showoff (Backcountry, a trick event: mode 6).
# Round HL2 (HUB.md section 31): --next SPEC[;SPEC...] (with --lobby) plays a second match: after match 1 the host's
# lobby shows the last match (its "view: the last match" line), switches to the lobby (open:lobby, as Select does),
# sets each SPEC in turn as the rules sheet would (SSX3_HUB_TEST rules:SPEC; e.g.
# "loc=0;loc=5/format=jam;loc=8/format=showoff;loc=14/session=300": Race, Slopestyle Jam, Big Air Showoff, Free Ride),
# both ready and the host starts match 2. Every member must log each change live ("lobby CODE: the next match: ...")
# and race 2 must take the last SPEC's rules on every client (check_rules, per race). --end S then ends match 2.
# Round AH (HUB.md section 34): --alpha runs the stub as the alpha hub (--alpha: no test sign-in or auto-approval,
# limits on; every rider calls from 127.0.0.1, so --rate 50/100 and --device-rate 60): an invite per rider from the
# stub's ctl, and tools/online/fake_discord.py plays Discord and each rider's browser (each "http: sign-in code" a
# client logs goes through the hub's /device page, the fake consent, the callback and the invite page). Checked: every
# rider signed in through Discord. --bots N (any flow; Quick Match: the bot queues and votes Race Again): the last N
# partners are HTTP-only riders
# (tools/online/hub_bots.py: sign in, join, ready, hold the events; never in the race: the server's load limit starts
# them on AUTO), so a lobby of six runs with two game processes (you and the race's server: this PC's limit).
# Round HL (HUB.md section 36.1, fork issue #6): --exit-case (a --lobby of two, the partner an HTTP-only rider: --bots
# 1): you create the lobby, Partner1 joins, then your game exits; the stub (--member-timeout 20) must remove you once
# your event stream has been gone 20 s and pass the lobby to Partner1; your game starts again (its stored sign-in, the
# first one "boot") and must create a lobby. No race.
# Round TB (HUB.md section 37, fork issue #26): --browse STEPS (with --lobby or --humans 3-6) runs the host's steps
# after create (and --rules): SSX3_HUB_TEST steps, "/"-separated, e.g. the track browser driven as a pad would:
# "press:option/sleep:2/focus:fmd/press:right/press:right/focus:c8/press:confirm" (the Mode filter on Jam, then Big Air
# Peak 1 played in Jam at once) or a card's mode pop-out ("focus:c14/press:confirm/press:down/press:confirm").
# check_rules then also checks the race's track and mode: the descriptor's location, mode and event are the lobby's last
# settings (the stub's "lobby CODE: EVENT at LOC (TYPE MODE: mode M, event E)" line), on every member.
# Round HL (section 36.2, fork issue #9): every run checks each race's riders (check_lineup): in every log, the riders
# at the barrier ("race N riders at the barrier") are all different characters, and each race server's are its
# descriptor's (the stub picks the AI riders' among the characters no human took). Round PT (fork issue #54): and
# (check_panel) each match from a lobby gives every human the rider the client's Riders panel showed last.
# Round HL (section 36.3, fork issue #18): a --lobby of two (no --next, --exit-case or --server-crash) also switches
# race 1's results to the gaps to the leader and back (SSX3_HUB_TEST open:gaps / open:times, 6 s each).
# Round LB1 (fork issue #20; docs/online/LEADERBOARDS.md): every run reads back each board a race put a run on, through
# the API v1 (GET /v1/records/BOARD, no sign-in) while the stub runs, and checks each rider the stub ranked is on it and
# that a client's race.results said the same rank (check_records; no eligible run: a note).
# Round LB3 (HUB.md section 41, fork issue #20): --after STEPS (with --lobby or --humans 3-6) runs the host's steps once
# race 1 is back (after a lobby of two's results toggle): SSX3_HUB_TEST steps, "/"-separated, e.g. the Records views:
# "sleep:4/open:records/sleep:6/press:back/sleep:2/press:back/sleep:1/press:right/press:confirm/sleep:6/open:records/
# sleep:8/open:bests/sleep:6" (the last match's board as the lobby's sheet, the lobby left, the hub's Records tab on
# that board, then your bests). Its last step is a milestone; check_records_ui then checks that every board the
# client's Records views showed with rows ("ui: records: board B: N of T rows, K around, you #R") agrees with the
# board as read back through the API v1 (T its total; R your rank on it, or no row of yours).
# Round SJ (docs/online/HUB.md section 43): --humans 1 --lobby is a private lobby of one: you create it, ready and
# start it alone (--rules: its format; a Jam starts alone, a Showoff is refused); --after then runs your steps once
# race 1 is back, e.g. "sleep:4/open:lobby/sleep:2/rules:mode=showoff/sleep:2/ready/start:1/sleep:8" (a solo
# Showoff: the service's refusal, its words a toast, "ui: lobby: start refused: ..." in your log).
# Round TO (HUB.md section 47, alpha A7): --packs DIR (a converted pack set on the Windows side: DIR/ssx and
# DIR/tricky, each with its manifest.json, as the game's Track Packs folder holds them) gives the stub --packs DIR
# (its lobbies' Track Packs tracks; each pack race's server mounts its pack) and every client SSX3_PACKS_DIR=DIR (its
# installed packs: PUT /v1/me/tracks from their manifests); --rules then takes pack=ENGINE (e.g.
# pack=TRK_GARI/mode=jam/heats=2; the host's steps wait for the hub's catalogue first: packs:1). --bot-tracks SPEC
# (with --bots): which pack tracks each HTTP-only partner says it has (default all; hub_bots.py --tracks: partner1=none,
# partner2=other: no pack / another conversion); --bot-fix S: S seconds after their sign-in they all have them.
# With --bot-fix the host starts twice: the first start must be refused with the marks' words (the client's "ui:
# lobby: start refused: ... needs ..." line, its "Track Packs: ..." marks line and the stub's "start refused"), the
# second, once the marks clear ("everyone has the track"), races. Every pack run checks the race's descriptor has its
# track line and that the race's server and every client loaded that track (check_pack_race).
# Round R3 (RANKED.md 6, HUB.md section 53): --ranked race|freestyle (with --bots N and --humans N + 1: you are the only
# game client) runs the stub with --ranked-level 1 (round MM: and --ranked-queue); the HTTP-only partners search that
# ranked ladder (hub_bots.py --ranked) and you search it from the hub (SSX3_HUB_TEST ranked:LADDER: the Ranked
# tile's search); then your profile and Partner1's are read (profile:me, profile:Partner1) and Partner1's profile
# sheet opens. Checked
# (check_ranked): the Ranked tile showed the search as counts (never a partner's name); the match and its results
# carry the ranked lines (rated: your rank line and XP; called off, as on this PC, where the partners never ride and
# the server needs 3 humans: the toast "called off: back in the search" and the stub's "back in the ranked queue");
# every profile the client read agrees with the API v1 (GET /v1/riders/NAME/profile: the level, hidden or shown); a
# hidden rider's sheet says "keeps their stats private" (R4 imports the prefs: every rider is hidden until then).
# Round R5B (its first run on Windows): the HTTP-only partners' check fits a ranked match: rated, each had the
# results; called off, each was matched and the stub names each a no-show (no results come; it had failed).
# Round MM (HUB.md section 57): the Play tile's search in the place of the Ranked tile (check_ranked reads "ui: play:
# play tile: searching, ranked LADDER N of M found"); --both (with --ranked): you tick both ladders on Matchmaking's
# Ranked tab and search them at once (SSX3_HUB_TEST picks:1.7.3,search:ranked); the partners search --ranked's
# ladder: the match forms there, you leave the other queue in the same step (one match found; the stub's "searches
# ranked race + trick"); the ranked queue is behind the stub's --ranked-queue since the user's merge (2026-12-16),
# which --ranked passes. --picks (the default Quick Match flow, 2 humans): you tick Race, Jam and Showoff on
# Matchmaking and search them at once (SSX3_HUB_TEST picks:7.7.0,search:casual); the partner's Quick Match is Race:
# the match forms there and you leave the Jam and Showoff queues in the same step (check_picks: the stub's "picks"
# line, one match found before race 1, the Play tile's found row names Race).
# Round P94 (before 0.9.4; HUB.md 67): the game sends X-SSX3-Features: trackvote since round TV2, so the default
# Quick Match of two game clients votes on Match found and ends in the match lobby (TRACKVOTE.md 12) instead of the
# results' Race Again vote: each client votes the vote's first card, says Go again on the match lobby's screen, and
# race 2 is that lobby's next vote; check_vote_band checks the stub's vote (both humans, the first card 2-0, race 1 on
# its location), the match lobby going again with both, and the partner's screens. A Quick Match with --track or an
# HTTP-only partner (a mixed match: hub_bots.py sends no header) keeps the Race Again path. The stub keeps every
# match's replay (--replays in the run's folder, as the box) and puts no Marathon on a ballot (--marathon-share 0:
# a Marathon does not finish in the race's wait; trackvote_check.sh votes one). A --lobby of two (no
# --after, --packs) then watches race 1's replay from the Last match band (its Watch; SSX3_REPLAY_TEST leaves it at
# tick 600): the band's code is the stub's for race 1, every state hash of the watch equal, back to the lobby.
# The exe must be 0.9.0 or later (the stub refuses a ranked search from an older build, 426): before tools/pc/VERSION
# says so, build the test exe with host_build.py --build-id 0.9.0-alpha.dev+<fork8> (round R5C: build metadata of 8
# hex digits, as host_build.py's own ids; the stub reads a race server's ids from its exe in that form, and with
# "+test" it took every backcountry race's clients for another build: the gate's own start, no drop-in). Round AP1:
# tools/pc/VERSION is past 0.9.0, so a development build passes; a --build-id build is a release build, which ignores
# the autopilot that the default Quick Match's track vote rides (below).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
PACKS= BOTTRACKS= BOTFIX= RANKED= BOTH=0 PICKS=0
EXE= OUT= PORT=47900 EVERY=0 PROFILES=() NORACE=0 SAVE= HUMANS=2 LOOKS=0 LSEED=0 CRASH= TRACK= SHOWOFF= ENVS=() YENVS=()
RACEWAIT=600 LOBBY=0 RULES= BROWSE= THIRD=0 ENDS= NEXT= ALPHA=0 BOTS=0 EXITCASE=0 AFTER=
while [ $# -gt 0 ]; do
    case $1 in
        --exe) EXE=$2; shift 2;;
        --out) OUT=$2; shift 2;;
        --profile) PROFILES+=("$2"); shift 2;;
        --port) PORT=$2; shift 2;;
        --frames) EVERY=$2; shift 2;;
        --no-race) NORACE=1; shift;;
        --save) SAVE=$2; shift 2;;
        --humans) HUMANS=$2; shift 2;;
        --looks) LOOKS=1; shift;;
        --looks-seed) LSEED=$2; shift 2;;
        --server-crash) CRASH=$2; shift 2;;
        --track) TRACK=$2; shift 2;;
        --showoff) SHOWOFF=$2; shift 2;;
        --dev-track) e=${2%%:*}; [ "${e#*_}" = "$e" ] && e=TRK_$e      # round T7G: an engine name as it is (OG_SNOW)
                     ENVS+=("SSX3_DEV_TRACK=$e" "SSX3_DEV_TRACK_ROW=0/44/-1"
                     "SSX3_MOUNTS=$(wslpath -w "${2#*:}")"); shift 2;;
        --env) ENVS+=("$2"); shift 2;;
        --you-env) YENVS+=("$2"); shift 2;;
        --race-wait) RACEWAIT=$2; shift 2;;
        --lobby) LOBBY=1; shift;;
        --rules) RULES=$2; shift 2;;
        --browse) BROWSE=$2; shift 2;;
        --after) AFTER=$2; shift 2;;
        --third) THIRD=1; shift;;
        --end) ENDS=$2; shift 2;;
        --next) NEXT=$2; shift 2;;
        --alpha) ALPHA=1; shift;;
        --bots) BOTS=$2; shift 2;;
        --exit-case) EXITCASE=1; LOBBY=1; shift;;
        --packs) PACKS=$2; shift 2;;
        --bot-tracks) BOTTRACKS=$2; shift 2;;
        --bot-fix) BOTFIX=$2; shift 2;;
        --ranked) RANKED=$2; shift 2;;
        --both) BOTH=1; shift;;
        --picks) PICKS=1; shift;;
        *) echo "usage: $0 --exe EXE --out DIR [--profile default|pc|FILE]... [--port P] [--frames N] [--no-race]" \
                "[--save fixture|DIR] [--humans 2|6 [--looks [--looks-seed S]]] [--server-crash load|end|T]" \
                "[--track N | --showoff LOC] [--dev-track CODE:MOUNT] [--env K=V]... [--race-wait S]" >&2
           exit 2;;
    esac
done
[ -f "$EXE" ] && [ -n "$OUT" ] || { echo "$0: --exe and --out are required" >&2; exit 2; }
[ ${#PROFILES[@]} -gt 0 ] || PROFILES=(default pc)
for p in "${PROFILES[@]}"; do
    case $p in default|pc) ;; *) [ -f "$p" ] || { echo "$0: --profile $p: no such file" >&2; exit 2; };; esac
done
case $HUMANS in [1-6]) ;; *) echo "$0: --humans 1-6" >&2; exit 2;; esac
[ "$HUMANS" != 1 ] || [ $LOBBY = 1 ] || { echo "$0: --humans 1 needs --lobby (a private lobby of one)" >&2; exit 2; }
case $BOTS in [0-5]) ;; *) echo "$0: --bots 0-5" >&2; exit 2;; esac
[ "$BOTS" -lt "$HUMANS" ] || { echo "$0: --bots N needs N < humans" >&2; exit 2; }
[ $BOTH = 0 ] || [ -n "$RANKED" ] || { echo "$0: --both needs --ranked" >&2; exit 2; }
[ $PICKS = 0 ] || { [ -z "$RANKED" ] && [ "$HUMANS" = 2 ] && [ $LOBBY = 0 ]; } \
    || { echo "$0: --picks is the default Quick Match flow (2 humans, no --lobby or --ranked)" >&2; exit 2; }
if [ -n "$RANKED" ]; then               # round R3: a ranked search, the partners HTTP-only
    case $RANKED in race|freestyle|showoff|trick) ;; *) echo "$0: --ranked race|freestyle" >&2; exit 2;; esac
    { [ $LOBBY = 0 ] && [ "$BOTS" -ge 1 ] && [ "$BOTS" = $((HUMANS - 1)) ]; } \
        || { echo "$0: --ranked needs --bots N and --humans N+1 (you the only game client), no --lobby" >&2; exit 2; }
fi
[ $LOOKS = 0 ] || [ "$HUMANS" = 6 ] || { echo "$0: --looks needs --humans 6" >&2; exit 2; }
[ -z "$RULES" ] || [ $LOBBY = 1 ] || [ "$HUMANS" -ge 3 ] \
    || { echo "$0: --rules needs --lobby or --humans 3-6" >&2; exit 2; }
[ -z "$BROWSE" ] || [ $LOBBY = 1 ] || [ "$HUMANS" -ge 3 ] \
    || { echo "$0: --browse needs --lobby or --humans 3-6" >&2; exit 2; }
case $BROWSE in *,*) echo "$0: --browse: steps are \"/\"-separated" >&2; exit 2;; esac
[ -z "$AFTER" ] || [ $LOBBY = 1 ] || [ "$HUMANS" -ge 3 ] \
    || { echo "$0: --after needs --lobby or --humans 3-6" >&2; exit 2; }
case $AFTER in *,*) echo "$0: --after: steps are \"/\"-separated" >&2; exit 2;; esac
[ -z "$NEXT" ] || { [ $LOBBY = 1 ] && [ "$HUMANS" = 2 ] && [ $THIRD = 0 ]; } \
    || { echo "$0: --next needs --lobby (2 humans, no --third)" >&2; exit 2; }
[ $THIRD = 0 ] || { [ $LOBBY = 1 ] && [ "$HUMANS" = 2 ]; } \
    || { echo "$0: --third needs --lobby (2 humans)" >&2; exit 2; }
if [ $EXITCASE = 1 ]; then              # round HL: a lobby of two, the partner HTTP-only
    { [ "$HUMANS" = 2 ] && [ $THIRD = 0 ] && [ -z "$NEXT" ] && [ -z "$ENDS" ] && [ -z "$CRASH" ]; } \
        || { echo "$0: --exit-case is a lobby of two (no --third, --next, --end or --server-crash)" >&2; exit 2; }
    BOTS=1
fi
case $TRACK in ''|[0-4]) ;; *) echo "$0: --track 0-4 (an SSX 3 race location)" >&2; exit 2;; esac
if [ -n "$PACKS" ]; then                # round TO: a pack set the Windows side reads (the stub, the clients)
    [ -f "$PACKS/tricky/manifest.json" ] || [ -f "$PACKS/ssx/manifest.json" ] \
        || { echo "$0: --packs $PACKS: no tricky/ or ssx/ manifest.json" >&2; exit 2; }
    WPACKS=$(wslpath -w "$PACKS") || exit 2
fi
{ [ -z "$BOTTRACKS" ] && [ -z "$BOTFIX" ]; } || { [ -n "$PACKS" ] && [ "$BOTS" -gt 0 ]; } \
    || { echo "$0: --bot-tracks / --bot-fix need --packs and --bots" >&2; exit 2; }
case $SHOWOFF in ''|[5-9]|1[0-3]) ;; *) echo "$0: --showoff 5-13 (a trick event's location)" >&2; exit 2;; esac
case $CRASH in ''|load|end|[0-9]*) ;; *) echo "$0: --server-crash load, end or a race tick" >&2; exit 2;; esac
[ -z "$SAVE" ] || [ "$SAVE" = fixture ] || [ -d "$SAVE/mc0" ] || { echo "$0: --save $SAVE: no mc0 folder" >&2; exit 2; }
ISO=$(wslpath -w "$(iso_path)")
DLL=$(dirname "$EXE")/SDL3.dll; [ -f "$DLL" ] || DLL=$PLAY/SDL3.dll
for ((k = 0; k < 6; k++)); do       # (WSL's interop can time out: tried again)
    WTEMP=$(cd /mnt/c && cmd.exe /d /c echo %TEMP% 2> /dev/null | tr -d '\r'); [ -n "$WTEMP" ] && break; sleep 5
done
[ -n "$WTEMP" ] || { echo "$0: no Windows interop" >&2; exit 3; }
mkdir -p "$OUT"
FAIL=0

# a tester's PC (the profile pc): the settings of the player who found round H5B's bug, but their texture folder's
pc_profile() {
    printf '%s\r\n' '[display]' 'window_width = 1920' 'window_height = 1080' 'render_scale = 0' 'aspect = auto' \
        'widescreen = 1' 'vsync = 0' 'perf_overlay = 1' 'window_mode = windowed' '[quality]' 'msaa = 4' \
        'antialiasing = msaa4' 'anisotropy = 4' 'shadow_scale = 3' '[textures]' 'texture_pack = 1' \
        'texture_pack_preload = 1' 'fps = uncapped' 'ui_images = extend' 'movies = 0' '[pad]' 'pad_cross = a' \
        '[input]' 'button_prompts = ps5' '[pace]' 'render_thread = 1'
}

# extra_env: --env / --dev-track's settings as env.bat lines (round N11)
extra_env() {
    local kv
    for kv in "${ENVS[@]}"; do printf 'set "%s"\r\n' "$kv"; done
    [ -z "$PACKS" ] || printf 'set "SSX3_PACKS_DIR=%s"\r\n' "$WPACKS"     # round TO: the client's installed packs
}

# autopilot (round P94): the vote's race rides any course of the pool, and the fixed ride (forward, a jump every 5 s,
# no steering) is slow on some (Intimidator: not across in race 1's 420 s): a client's rider by the input bot
# instead (SSX3_TRACK_AUTOPILOT, pc/tracks Autopilot; no SSX3_NET_PAD, whose script would take its place), env.bat
# lines. Round AP1: the client's session sends the autopilot's pad (before, the rider rode hands off online), and
# check_vote_band wants race 1's two humans across the line; a development build's switch (a release build, --clean or
# --build-id, ignores it: the check says so)
autopilot() {
    printf 'set "SSX3_NET_PAD="\r\nset "SSX3_TRACK_AUTOPILOT=1"\r\n'
}

# run_profile NAME PORT: one profile's run; its lines on stdout, FAIL=1 on a failure
run_profile() {
    local prof=$1 port=$2 name tag ldir wdir r nm w i n
    name=$(basename "$prof" .ini)
    tag=$(sha1sum "$EXE" | cut -c1-8)-$port
    ldir=$(wslpath -u "$WTEMP")/ssx3_hubcheck/$tag; wdir="$WTEMP\\ssx3_hubcheck\\$tag"
    r=$OUT/$name; rm -rf "$ldir" "$r"; mkdir -p "$ldir/runs" "$ldir/you" "$ldir/partner" "$r"
    local partners="partner" hubtest="quick,again" code="" tv=0
    # round P94: a Quick Match of two game clients (both send X-SSX3-Features: trackvote; no --track, no HTTP-only
    # partner) votes on Match found and ends in the match lobby (TRACKVOTE.md 12): each votes the first card, then
    # says Go again (Square) on the match lobby's screen, where the mixed match's Race Again was
    if [ "$HUMANS" = 2 ] && [ $LOBBY = 0 ] && [ "$BOTS" = 0 ] && [ -z "$RANKED" ] && [ -z "$TRACK" ]; then
        tv=1 hubtest="quick,voting,sleep:2,focus:v0,press:confirm,raced:1,matchlobby,sleep:2,press:alt"
    fi
    if [ "$HUMANS" -ge 3 ]; then       # round N7: play\ssx3_hub.bat 6's lobby, its code the stub's first (UX2: 3-6)
        partners=$(seq -f 'partner%g' 1 $((HUMANS - 1)) | paste -sd ' ')
        hubtest="create,ready,start:$HUMANS" code="--code K7M2QA"
    fi
    if [ $LOBBY = 1 ] && [ "$HUMANS" = 2 ]; then     # round OL1b: a private lobby of two (and --third's try)
        partners="partner1" hubtest="create,ready,start:2" code="--code K7M2QA"
        [ $THIRD = 1 ] && partners="partner1 partner2"
    fi
    if [ $LOBBY = 1 ] && [ "$HUMANS" = 1 ]; then     # round SJ: a private lobby of one (you alone)
        partners="" hubtest="create,ready,start:1" code="--code K7M2QA"
    fi
    local bots=""                       # round AH: --bots N: the last N partners are HTTP-only (hub_bots.py)
    if [ "$BOTS" -gt 0 ]; then
        bots=$(echo $partners | tr ' ' '\n' | tail -n "$BOTS" | paste -sd ,)
        partners=$(echo $partners | tr ' ' '\n' | head -n $((HUMANS - 1 - BOTS)) | paste -sd ' ')
    fi
    [ -n "$RULES" ] && hubtest="${hubtest/create,/create,rules:$RULES,}"    # round OL1b: the host's rules first
    [ -n "$PACKS" ] && hubtest="${hubtest/create,/create,packs:1,}"         # round TO: the hub's catalogue first
    if [ -n "$BOTFIX" ]; then           # round TO: the first start refused (the marks), the second races
        local st1; st1=$(echo "$hubtest" | tr , '\n' | grep -m1 '^start:')
        hubtest="${hubtest/,$st1/,sleep:4,$st1,sleep:$((BOTFIX + 10)),$st1}"
    fi
    [ -n "$BROWSE" ] && hubtest="${hubtest/,ready/,${BROWSE//\//,},ready}"   # round TB: the host's browsing, then ready
    [ $EXITCASE = 1 ] && hubtest="create"   # round HL: the lobby only (its member's game exits)
    [ -n "$RANKED" ] && hubtest="profile:me,ranked:$RANKED,raced:1,sleep:4,toasts,profile:me,profile:Partner1"
    [ -n "$RANKED" ] && hubtest="$hubtest,open:rider:Partner1,sleep:6"     # round R3: the ranked search
    [ $BOTH = 1 ] && hubtest="${hubtest/ranked:$RANKED,/picks:1.7.3,search:ranked,}"  # round MM: both ladders
    [ $PICKS = 1 ] && hubtest="${hubtest/quick,/picks:7.7.0,search:casual,}"   # round MM: three picks at once
    local toggle=0                      # round HL (fork issue #18): a lobby of two's results, both views
    [ $LOBBY = 1 ] && [ "$HUMANS" = 2 ] && [ $EXITCASE = 0 ] && [ -z "$NEXT" ] && [ -z "$CRASH" ] && toggle=1 \
        && hubtest="$hubtest,raced:1,sleep:6,open:gaps,sleep:6,open:times"
    local band=0                        # round P94: then the Last match band's replay, watched from its Watch
    [ $toggle = 1 ] && [ -z "$AFTER" ] && [ -z "$PACKS" ] && band=1 \
        && hubtest="$hubtest,sleep:6,open:last,sleep:4,focus:lrw,press:confirm"
    if [ -n "$AFTER" ]; then            # round LB3: the host's steps once race 1 is back
        [ $toggle = 1 ] || hubtest="$hubtest,raced:1"
        hubtest="$hubtest,${AFTER//\//,}"
    fi
    local again=""                      # round HL2: --next's match 2 (the host's steps after match 1)
    [ -n "$NEXT" ] && again=",raced:1,ready" \
        && hubtest="$hubtest,raced:1,sleep:4,open:lobby,sleep:2,rules:${NEXT//;/,sleep:2,rules:},ready,start:2"
    if [ $LOOKS = 1 ]; then             # round N8: --looks, the lobby's random gear (in the race: N9's default)
        hubtest="outfit:$((11 + 100 * LSEED)),$hubtest"
    fi
    cp "$EXE" "$ldir/ssx3_host.exe"; cp "$DLL" "$ldir/SDL3.dll"; cp "$FORK/tools/online/hub_stub.py" "$ldir/"
    cp -r "$FORK/tools/online/ssx3hub" "$ldir/"
    cp "$FORK/tools/online/fake_discord.py" "$FORK/tools/online/hub_bots.py" "$ldir/"      # round AH
    printf '%s\r\n' "$ISO" > "$ldir/iso_path.txt"
    {   # races: forward with a jump every 5 s (slot s 7 ticks behind slot 0)
        for s in 0 1 2 3 4 5; do sh=$((s * 7)); printf '%d %d 22=1\n' $sh $s
            for ((t = 270 + sh; t <= 20100; t += 300)); do printf '%d %d 10=1\n%d %d 10=0\n' $t $s $((t + 30)) $s; done
        done | sort -s -n -k1,1; } > "$ldir/ride.txt"
    case $prof in
        default) : > "$ldir/you/settings.ini";;
        pc) pc_profile > "$ldir/you/settings.ini";;
        *) cp "$prof" "$ldir/you/settings.ini";;
    esac
    : > "$ldir/partner/settings.ini"; : > "$ldir/stub.ctl"
    sed 's/$/\r/' > "$ldir/client.bat" <<'EOB'
@echo off
rem client.bat ROLE: one client of tools/online/hub_check.sh (its environment in ROLE\env.bat)
setlocal
set "HERE=%~dp0"
set /p SSX3_ISO=<"%HERE%iso_path.txt"
set "SSX3_HIDDEN=1"
set "SSX3_AUDIO=null"
set "SSX3_GFX=null"
set "SSX3_MOVIES=0"
set "SSX3_INTRO_MOVIES=0"
set "SSX3_RACE_RESULTS=10"
set "SSX3_NET_PAD=%HERE%ride.txt"
set "SSX3_CTL=%HERE%%~1\ctl"
set "SSX3_SAVE_DIR=%HERE%%~1"
set "SSX3_SETTINGS=%HERE%%~1\settings.ini"
set "SSX3_CRASH_DIR=%HERE%%~1"
set "SSX3_ONLINE=1"
set "SSX3_ONLINE_HUB=http"
call "%HERE%%~1\env.bat"
"%HERE%ssx3_host.exe" 2> "%HERE%%~1\client.log"
>"%HERE%%~1\exit.txt" echo %errorlevel%
EOB
    {   # you: Online, Sign in with Discord (Cross), the name typed; then the test steps (they wait for the sign-in)
        printf 'set "SSX3_ONLINE_SERVICE=127.0.0.1:%d"\r\n' $port
        printf 'set "SSX3_GFX=d3d11"\r\nset "SSX3_HUB_TEST=%s"\r\n' "$hubtest"
        printf 'set "SSX3_PAD_SCRIPT=900-+6:start,+300-+6:up,+60-+6:cross,+300-+6:cross"\r\n'
        printf 'set "SSX3_TEXT_SCRIPT=2400:t=hcyou;2700:Return"\r\n'
        [ "$prof" = pc ] && printf 'set "SSX3_WINDOW_RESIZE=600:2560x1369"\r\n'
        [ $band = 1 ] && printf 'set "SSX3_REPLAY_TEST=600:triangle"\r\n'  # round P94: the watch left at tick 600
        [ $tv = 1 ] && autopilot
        [ "$EVERY" -gt 0 ] && printf 'set "SSX3_FRAME_DIR=%%HERE%%you\\frames"\r\nset "SSX3_FRAME_WINDOW=1"\r\n' \
            && printf 'set "SSX3_FRAME_EVERY=%d"\r\n' "$EVERY"
        extra_env
        for kv in "${YENVS[@]}"; do printf 'set "%s"\r\n' "$kv"; done      # round UX2: --you-env
    } > "$ldir/you/env.bat"
    [ "$EVERY" -gt 0 ] && mkdir -p "$ldir/you/frames"
    {   # the partner: hidden, the defaults; signs in by the test steps, queues about when you do
        printf 'set "SSX3_ONLINE_SERVICE=127.0.0.1:%d"\r\n' $port
        if [ $tv = 1 ]; then            # round P94: the vote's first card, then Go again in the match lobby
            printf 'set "SSX3_HUB_TEST=signin,name:hcpartner,sleep:20,%s"\r\n' \
                "quick,voting,sleep:3,focus:v0,press:confirm,raced:1,matchlobby,sleep:3,press:alt"
            autopilot
        else
            printf 'set "SSX3_HUB_TEST=signin,name:hcpartner,sleep:20,quick,again"\r\n'
        fi
        printf 'set "SSX3_PAD_SCRIPT=900-+6:start,+300-+6:up,+60-+6:cross"\r\n'
        extra_env
    } > "$ldir/partner/env.bat"
    for ((i = 1; i <= 5; i++)); do      # round N7: --humans 6's lobby partners (join once you created it, ready)
        mkdir -p "$ldir/partner$i"; : > "$ldir/partner$i/settings.ini"
        {   printf 'set "SSX3_ONLINE_SERVICE=127.0.0.1:%d"\r\n' $port
            printf 'set "SSX3_HUB_TEST=signin,name:Partner%d,%ssleep:%d,join:K7M2QA,ready%s"\r\n' $i \
                "$([ $LOOKS = 1 ] && echo "outfit:$((7 * i + 100 * LSEED)),")" $((25 + (THIRD && i == 2) * 15)) "$again"
            printf 'set "SSX3_PAD_SCRIPT=900-+6:start,+300-+6:up,+60-+6:cross"\r\n'
            extra_env
        } > "$ldir/partner$i/env.bat"
    done
    if [ "$SAVE" = fixture ]; then     # round N6: one boot writes the exe's profile 0; save_fixture.py makes the save
        mkdir -p "$ldir/fixture"; : > "$ldir/fixture/settings.ini"
        printf 'set "SSX3_NET_TABLES_DUMP=%s\\fixture\\tables.bin"\r\nset "SSX3_ONLINE="\r\n' "$wdir" \
            > "$ldir/fixture/env.bat"
        (cd /mnt/c && cmd.exe /d /c "$wdir\\client.bat" fixture < /dev/null > /dev/null 2>&1 &)
        for ((w = 0; w < 120; w++)); do
            grep -aq 'profile 0 written to' "$ldir/fixture/client.log" 2> /dev/null && break
            [ -f "$ldir/fixture/exit.txt" ] && break; sleep 1
        done
        echo exit > "$ldir/fixture/ctl"
        for ((w = 0; w < 30; w++)); do [ -f "$ldir/fixture/exit.txt" ] && break; sleep 1; done
        # round DS: every uber choice changed too (SESSION.md section 37: the race must ride the descriptor's)
        if python3 "$FORK/tools/online/save_fixture.py" --tables "$ldir/fixture/tables.bin" --out "$ldir/you" \
                --ubers rotate > "$r/fixture.txt" 2>&1; then
            echo "[$name] ok: the fixture save ($(tail -1 "$r/fixture.txt" | sed 's/.*bytes, //'))"
        else
            echo "[$name] FAIL: no fixture save ($(tail -1 "$r/fixture.txt"))"; FAIL=1
        fi
    elif [ -n "$SAVE" ]; then           # a copy of the folder's card and pc/ files (not a stale race's resume token)
        cp -r "$SAVE/mc0" "$ldir/you/"; [ -d "$SAVE/pc" ] && cp -r "$SAVE/pc" "$ldir/you/"
        rm -f "$ldir/you/pc/online_session.bin"
    fi
    local auth="--auto-approve 2" pre=""
    if [ $ALPHA = 1 ]; then             # round AH: the alpha hub, Discord played by fake_discord.py (port P + 5)
        auth="--alpha --http 127.0.0.1:$port --race-addr 127.0.0.1 --race-ports $((port - 400))-$((port - 397))"
        auth="$auth --state $wdir\\hub_state.json --builds * --data * --discord-base http://127.0.0.1:$((port + 5))"
        auth="$auth --device-rate 60 --rate 50/100 --crash-dir $wdir\\crash"
        # (no quotes: WSL escapes inner quotes as \" for cmd.exe; "set X=Y&&" keeps the value exact)
        pre="set DISCORD_CLIENT_ID=100000000000000001&& set DISCORD_CLIENT_SECRET=fake-test-secret&& "
        pre="${pre}set DISCORD_REDIRECT_URI=http://127.0.0.1:$port/auth/discord/callback&& "
        (cd /mnt/c && cmd.exe /d /c "py -3 $wdir\\fake_discord.py --port $((port + 5)) --hub http://127.0.0.1:$port \
            --redirect http://127.0.0.1:$port/auth/discord/callback --watch $wdir --invites $wdir\\invites.txt \
            > $wdir\\fake.log 2>&1" < /dev/null > /dev/null 2>&1 &)
    fi
    (cd /mnt/c && cmd.exe /d /c "${pre}py -3 $wdir\\hub_stub.py --exe $wdir\\ssx3_host.exe --port $port --ai-fill 40 \
        --vote 15 --device-interval 1 --ctl $wdir\\stub.ctl --runs $wdir\\runs --member-timeout 20 \
        --race-ports $((port - 400)) $code ${CRASH:+--server-env SSX3_NET_SERVER_CRASH=$CRASH} \
        ${TRACK:+--track $TRACK} ${SHOWOFF:+--showoff $SHOWOFF} ${ENVS[*]/#/--server-env } $auth \
        ${PACKS:+--packs $WPACKS} ${RANKED:+--ranked-level 1 --ranked-queue} \
        --replays $wdir\\replays --marathon-share 0 > $wdir\\stub.log 2>&1" < /dev/null > /dev/null 2>&1 &)
    # (round P94: every match's replay kept in the run's folder, as the box keeps them: the Last match band's code;
    # no Marathon on a vote's ballot: one does not finish in the race's wait)
    sleep 3
    local riders="you $partners ${bots//,/ }"
    if [ $ALPHA = 1 ]; then             # round AH: an invite per rider from the stub's ctl (codes in stub.ctl.out)
        for nm in $riders; do printf 'invite %s\r\n' "$nm"; done > "$ldir/stub.ctl"
        for ((w = 0; w < 30; w++)); do
            [ "$(cat "$ldir/stub.ctl.out" 2> /dev/null | grep -ac '^invite ')" -ge "$(echo $riders | wc -w)" ] && break
            sleep 1
        done
        grep -a '^invite ' "$ldir/stub.ctl.out" | sed 's/^invite \([^ ]*\) (\([^)]*\)).*/\2 \1/' > "$ldir/invites.txt"
        echo "[$(basename "$prof" .ini)] alpha: $(wc -l < "$ldir/invites.txt") invites made"
    fi
    if [ -n "$bots" ]; then             # round AH: the HTTP-only riders join K7M2QA once you created it
        (cd /mnt/c && cmd.exe /d /c "py -3 $wdir\\hub_bots.py --hub http://127.0.0.1:$port --roles $bots \
            $([ -n "$RANKED" ] && echo "--ranked $RANKED" || echo "--join K7M2QA") \
            $([ $ALPHA = 1 ] && echo "--alpha --invites $wdir\\invites.txt") --delay 25 \
            ${PACKS:+--packs $WPACKS} ${BOTTRACKS:+--tracks $BOTTRACKS} ${BOTFIX:+--tracks-fix $BOTFIX} \
            $([ "$HUMANS" = 2 ] && [ $LOBBY = 0 ] && echo --queue) \
            --stop $wdir\\bots.stop > $wdir\\bots.log 2>&1" < /dev/null > /dev/null 2>&1 &)
    fi
    local roles="you $partners"; [ $NORACE = 1 ] && roles=you
    for nm in $roles; do
        for ((i = 0; i < 3; i++)); do
            (cd /mnt/c && cmd.exe /d /c "$wdir\\client.bat" $nm < /dev/null > /dev/null 2>&1 &)
            for ((w = 0; w < 25; w++)); do sleep 1; [ -f "$ldir/$nm/client.log" ] && break; done
            [ -f "$ldir/$nm/client.log" ] && break
        done
        sleep 2
    done
    # the milestones, in order: PATTERN|COUNT|SECONDS|WHAT (COUNT: that many lines in the client's log)
    local steps=("ui: sign-in opens|1|90|Online: the sign-in screen" "ui: sign-in with|1|30|the sign-in screen's button"
                 "ui: signed in as|1|60|signed in, the name typed" "the hub opens|1|20|the hub"
                 "race hand-off: race [0-9]* accepted|1|180|Quick Match: race 1" "back from race|1|420|race 1 over"
                 "vote: open|1|60|the results' Race Again vote" "race hand-off: race [0-9]* accepted|2|120|race 2"
                 "game state 3 -> 4|2|180|race 2 under way")
    [ $tv = 1 ] && steps=("${steps[@]:0:4}"     # round P94: the track vote, then the match lobby's Go again
        "ui: vote opens: Race, [23] cards: |1|180|Quick Match: the track vote on Match found"
        "ui: vote update: .*; yours 0; 2 riders|1|30|your vote on its first card"
        "ui: vote decided: card 0: |1|60|the vote decided: the first card (both votes)"
        "race hand-off: race [0-9]* accepted|1|60|race 1: the voted track"
        "back from race|1|$RACEWAIT|race 1 over (any course of the pool: --race-wait)"
        "lobby [A-Z0-9]*: back from event [0-9]* (the lobby screen)|1|60|the match lobby's screen after race 1"
        "ui: match lobby: Go again|1|60|Go again on the match lobby (its key)"
        "race hand-off: race [0-9]* accepted|2|180|race 2 (the match lobby's next vote)"
        "game state [-0-9]* -> 4 in frame|2|180|race 2 under way (a backcountry start: -1 -> 4, no countdown)")
    [ $NORACE = 1 ] && steps=("${steps[@]:0:4}")
    [ "$HUMANS" -ge 3 ] && steps=("${steps[@]:0:4}" "ui: lobby: match found|1|240|the lobby: $HUMANS riders, started"
        "race hand-off: race [0-9]* accepted|1|120|the lobby's race 1" "back from race|1|$RACEWAIT|race 1 over")
    [ $LOBBY = 1 ] && [ "$HUMANS" = 1 ] && steps=("${steps[@]:0:4}"
        "ui: lobby: match found|1|240|the lobby: one rider, started"
        "race hand-off: race [0-9]* accepted|1|120|the lobby's race 1" "back from race|1|$RACEWAIT|race 1 over")
    [ $LOBBY = 1 ] && [ "$HUMANS" = 2 ] && steps=("${steps[@]:0:4}"
        "ui: lobby: match found|1|240|the lobby: two riders, started"
        "race hand-off: race [0-9]* accepted|1|120|the lobby's race 1" "back from race|1|$RACEWAIT|race 1 over")
    [ $EXITCASE = 1 ] && steps=("${steps[@]:0:4}")     # round HL: the lobby only (exit_case: no race)
    [ -n "$BOTFIX" ] && steps=("${steps[@]:0:4}"       # round TO: the marks, the start refused, the marks cleared
        "lobby [A-Z0-9]*: Track Packs: .* needs|1|120|the lobby marks the riders without the track"
        "ui: lobby: start refused: .*need|1|120|the first start refused with the marks' words"
        "lobby [A-Z0-9]*: Track Packs: everyone has the track|1|$((BOTFIX + 90))|the marks cleared (--bot-fix)"
        "${steps[@]:4}")
    case $RANKED in showoff|trick) LADKEY=freestyle;; *) LADKEY=$RANKED;; esac   # (round LM: the client's word)
    [ -n "$RANKED" ] && steps=("${steps[@]:0:4}"   # round R3: the Ranked tile's search, the match, its results
        "queue: ranked $([ $BOTH = 1 ] && echo '[a-z]*' || echo "$LADKEY"): searching|1|120|the search"
        "match.found [0-9]*:|1|300|the ranked match found" "race hand-off: race [0-9]* accepted|1|120|the ranked race"
        "race.results: ranked $LADKEY: |1|$RACEWAIT|the ranked match's results"   # (LM: Freestyle's word)
        "SSX3_HUB_TEST: open:rider:Partner1|1|180|your profile and Partner1's read, Partner1's sheet")
    [ $toggle = 1 ] && steps+=("ui: lobby: results: the gaps to the leader|1|60|the results compared (open:gaps)"
        "ui: lobby: results: each rider's score or time|1|30|the results' own scores or times again (open:times)")
    [ $band = 1 ] && steps+=(   # round P94: the Last match band (its code), its Watch, back to the lobby
        "ui: lobby: last match's replay [A-Z0-9]*-[A-Z0-9]*: watchable|1|60|the Last match band: the replay's code"
        "replays: watch [A-Z0-9]*-[A-Z0-9]* (|1|60|the band's Watch: the replay in this process"
        "back from replay [A-Z0-9]*-[A-Z0-9]*: left; the lobby|1|300|the watch left (tick 600): back to the lobby")
    if [ -n "$AFTER" ]; then            # round LB3: --after's last step other than a sleep, run (each logs a line)
        local last k
        last=$(echo "$AFTER" | tr / '\n' | grep -v '^sleep:' | tail -1)
        k=$(echo "$hubtest" | tr , '\n' | grep -cxF -- "$last")
        lim=$((60 + 10 * $(echo "$AFTER" | tr -cd / | wc -c)))
        [ -n "$last" ] && steps+=("SSX3_HUB_TEST: $last|$k|$lim|the host's steps after race 1 (--after: $last)")
    fi
    local nraces=1
    [ -n "$NEXT" ] && nraces=2 && steps+=("ui: lobby: view: the last match|1|60|match 1's results: the Last match view"
        "ui: lobby: view: the lobby|1|60|the lobby view again (open:lobby)"
        "SSX3_HUB_TEST: start:2|1|240|the host's rules set ($(echo "$NEXT" | tr ';' ' ')), match 2 started"
        "race hand-off: race [0-9]* accepted|2|180|match 2 on its new rules")
    [ -n "$NEXT" ] && [ -n "$ENDS" ] && steps+=("back from race|2|$RACEWAIT|match 2 over (the host's end)")
    if [ -n "$ENDS" ]; then             # round OL1b: the host's End match S seconds into race 1 (HL2: --next's 2)
        ( for ((w = 0; w < 900; w++)); do
              [ "$(grep -ac 'race hand-off: race [0-9]* accepted' "$ldir/you/client.log" 2> /dev/null)" -ge $nraces ] \
                  && break; sleep 1
          done; sleep "$ENDS"; printf 'end\r\n' > "$ldir/stub.ctl" ) &
    fi
    [ -n "$CRASH" ] && steps=("${steps[@]:0:$([ "$HUMANS" -ge 3 ] && echo 6 || echo 5)}"
        "back from race|1|600|back in the hub after race 1's server crashed ($CRASH)"
        "ui: dialog: Game server crashed|1|60|the popup: the game server crashed")
    local pat count lim what
    for st in "${steps[@]}"; do
        IFS='|' read -r pat count lim what <<< "$st"
        for ((w = 0; w < lim; w++)); do
            [ "$(grep -ac -- "$pat" "$ldir/you/client.log" 2> /dev/null)" -ge "$count" ] && break
            [ -f "$ldir/you/exit.txt" ] && break; sleep 1
        done
        if [ "$(grep -ac -- "$pat" "$ldir/you/client.log" 2> /dev/null)" -ge "$count" ]; then
            echo "[$name] ok: $what"
        else
            echo "[$name] FAIL: $what (no \"$pat\" line $count in $lim s)"; FAIL=1; break
        fi
    done
    [ $EXITCASE = 1 ] && [ $FAIL = 0 ] && exit_case "$name" "$ldir"
    sleep 5
    records_fetch "$ldir" "$wdir" "$port"       # round LB1: the races' boards, read back through the API v1
    [ -n "$RANKED" ] && profile_fetch "$ldir" "$wdir" "$port" hcyou Partner1    # round R3: the profiles
    for nm in $roles; do [ -f "$ldir/$nm/exit.txt" ] || echo exit > "$ldir/$nm/ctl"; done
    for ((w = 0; w < 30; w++)); do
        n=0; for nm in $roles; do [ -f "$ldir/$nm/exit.txt" ] || n=1; done
        [ $n = 0 ] && break; sleep 1
    done
    : > "$ldir/bots.stop"; : > "$ldir/fake_discord.stop"       # round AH
    printf 'exit\r\n' > "$ldir/stub.ctl"; sleep 5
    for d in "$ldir"/runs/race*/; do [ -d "$d" ] && echo exit > "$d/server.ctl"; done 2> /dev/null
    sleep 3
    cp "$ldir/stub.log" "$r/"
    cp "$ldir/fake.log" "$ldir/bots.log" "$r/" 2> /dev/null      # round AH
    if [ $ALPHA = 1 ]; then             # round AH: every rider signed in through Discord (the fake) and an invite
        n=$(grep -ac 'approved for .* (Discord)' "$r/stub.log")
        if [ "$n" -ge "$(echo $riders | wc -w)" ]; then
            echo "[$name] ok: alpha: $n Discord sign-ins through the hub's pages and the fake provider (invites)"
        else
            echo "[$name] FAIL: alpha: $n of $(echo $riders | wc -w) riders signed in through Discord"; FAIL=1
        fi
    fi
    if [ -n "$bots" ] && [ $EXITCASE = 0 ] && [ -n "$RANKED" ]; then     # round R5B: a ranked match
        # the HTTP-only partners never ride, so where the server needs 3 humans (this PC) it calls the match off
        # and each is a no-show, with no results: rated, each bot has the results; called off, each was matched
        # (match.found) and the stub names each a no-show. check_ranked checks the client's side of either.
        n=$(grep -ac 'event match.found' "$r/bots.log" 2> /dev/null)
        res=$(grep -ac 'event race.results' "$r/bots.log" 2> /dev/null)
        ns=$(grep -a 'not rated (called off)' "$r/stub.log" 2> /dev/null | grep -ao 'Partner[0-9]*: a no-show' \
             | sort -u | wc -l)
        if [ "$res" -ge "$BOTS" ]; then
            echo "[$name] ok: $BOTS HTTP-only riders joined, raced (AUTO) and had the results (ranked, rated)"
        elif [ "$n" -ge "$BOTS" ] && [ "$ns" -ge "$BOTS" ]; then
            echo "[$name] ok: $BOTS HTTP-only riders matched; called off, each a no-show (they never ride here)"
        else
            echo "[$name] FAIL: ranked: $n of $BOTS HTTP-only riders matched, $res had the results, $ns no-shows"
            FAIL=1
        fi
    elif [ -n "$bots" ] && [ $EXITCASE = 0 ]; then  # round AH: each bot had race 1's results
        n=$(grep -ac 'event race.results' "$r/bots.log" 2> /dev/null)
        if [ "$n" -ge "$BOTS" ]; then
            echo "[$name] ok: $BOTS HTTP-only riders joined, raced (AUTO) and had the results"
        else
            echo "[$name] FAIL: $n of $BOTS HTTP-only riders had the results"; FAIL=1
        fi
    fi
    [ -f "$ldir/you/client0.log" ] && cp "$ldir/you/client0.log" "$r/you0.log"     # round HL: before the exit
    for nm in $roles; do
        cp "$ldir/$nm/client.log" "$r/$nm.log" 2> /dev/null
        for f in "$ldir"/$nm/*.dmp "$ldir"/$nm/*.crash*.txt; do [ -f "$f" ] && cp "$f" "$r/$nm.${f##*/}"; done
        printf '[%s] %s: exit %s\n' "$name" $nm "$(tr -d '\r\n ' < "$ldir/$nm/exit.txt" 2> /dev/null || echo none)"
        [ "$(tr -d '\r\n ' < "$ldir/$nm/exit.txt" 2> /dev/null)" = 0 ] || FAIL=1
    done
    for d in "$ldir"/runs/race*/; do [ -f "$d/server.log" ] && cp "$d/server.log" "$r/$(basename "$d").server.log"; done
    for d in "$ldir"/runs/race*/; do                # round N9: each race's descriptor (its looks: an offline repro)
        [ -f "$d/race.txt" ] && cp "$d/race.txt" "$r/$(basename "$d").race.txt"
    done
    [ "$EVERY" -gt 0 ] && mkdir -p "$r/frames" && mv "$ldir"/you/frames/window_*.png "$r/frames/" 2> /dev/null
    ls "$r"/*.dmp > /dev/null 2>&1 && { echo "[$name] FAIL: a crash (minidump in $r)"; FAIL=1; }
    ls "$r"/*.crash*.txt > /dev/null 2>&1 && ! ls "$r"/*.dmp > /dev/null 2>&1 \
        && echo "[$name] note: a crash report without a minidump (an exception at exit?): $(ls "$r"/*.crash*.txt)"
    # pc/ui drawn: every screen built for 10 frames or more was presented
    local bad
    bad=$(grep -a '^\[ui\] cost (' "$r/you.log" | awk '{ f = 0; p = -1
        for (i = 1; i <= NF; i++) { if ($(i + 1) == "frames,") f = $i; if ($(i + 1) == "presents,") p = $i }
        if (f >= 10 && p == 0) print }')
    if [ -n "$bad" ]; then
        echo "[$name] FAIL: pc/ui built but never drawn:"; echo "$bad" | cut -c1-160 | sed 's/^/    /'; FAIL=1
    else
        echo "[$name] ok: pc/ui drawn ($(grep -a '^\[ui\] cost (' "$r/you.log" | grep -o 'over [0-9]* presents' \
            | awk '{ s += $2 } END { print s + 0 }') presents over $(grep -ac '^\[ui\] cost (' "$r/you.log") screens)"
    fi
    # round OL4: pc/ui's text drawn by the game where a back end shows it, in every state (every client's log:
    # pc/ui/uitext.cpp's check logs "[ui] text: NOT DRAWN" once a kind; the loading screen drew none before OL4)
    local nd
    nd=$(grep -a -h '^\[ui\] text: NOT DRAWN' "$r"/*.log 2> /dev/null | sort -u)
    if [ -n "$nd" ]; then
        echo "[$name] FAIL: pc/ui text not drawn:"; echo "$nd" | cut -c1-160 | sed 's/^/    /'; FAIL=1
    else
        echo "[$name] ok: pc/ui text drawn (no NOT DRAWN line in any log)"
    fi
    # round N6: no desync, no refused connect, and the same race tables on every machine
    local d tabs
    for nm in $roles; do
        d=$(grep -ac 'DESYNC at tick' "$r/$nm.log" 2> /dev/null)
        [ "${d:-0}" -gt 0 ] && FAIL=1 \
            && echo "[$name] FAIL: $nm: $d desyncs ($(grep -am1 'DESYNC at' "$r/$nm.log" | cut -c1-90))"
        # (not the session's counters: "refused: bad token N"; nor a lobby's start refused, round SJ2: checked below)
        grep -a 'refused: ' "$r/$nm.log" | grep -av 'refused: bad token' | grep -aqv 'lobby: start refused: ' \
            && FAIL=1 && echo "[$name] FAIL: $nm: $(grep -a 'refused: ' "$r/$nm.log" | grep -av 'refused: bad' \
                | grep -av 'lobby: start refused: ' | head -1 | cut -c1-120)"
    done
    # round SJ2: a lobby of one's Showoff (--after ...mode=showoff...start): refused before the start, with its reason
    if [ $LOBBY = 1 ] && [ "$HUMANS" = 1 ]; then
        case $AFTER in
            *mode=showoff*start*)
                if grep -aq 'ui: lobby: start refused: ' "$r/you.log"; then
                    echo "[$name] ok: the solo Showoff refused: $(grep -am1 'ui: lobby: start refused: ' "$r/you.log" \
                        | sed 's/.*start refused: //' | cut -c1-80)"
                else
                    FAIL=1 && echo "[$name] FAIL: the solo Showoff was not refused (no 'start refused' in you's log)"
                fi;;
        esac
    fi
    # round N7: the riders' points, boost meters and start handicaps at the countdown and the race's end, every log;
    # round UX2: per race, with the format's expectations (check_races)
    check_races "$name" "$r" "$roles"
    [ $EXITCASE = 0 ] && check_lineup "$name" "$r"     # round HL (fork issue #9)
    check_panel "$name" "$r"                            # round PT (fork issue #54)
    tabs=$(grep -aho 'the race tables [0-9a-f]*' "$r"/*.log 2> /dev/null | awk '{ print $4 }' | sort -u | paste -sd ' ')
    if [ "$(echo $tabs | wc -w)" = 1 ]; then
        echo "[$name] ok: the race tables $tabs on every machine ($(ls "$r"/*.log | wc -l) logs)"
    else
        echo "[$name] FAIL: the race tables differ between the machines (${tabs:-none logged})"; FAIL=1
    fi
    [ $LOOKS = 1 ] && check_looks "$name" "$r"
    [ -n "$CRASH" ] && check_crash "$name" "$r" "$roles"
    { [ $LOBBY = 1 ] || [ "$HUMANS" -ge 3 ]; } && [ $EXITCASE = 0 ] && [ -z "$RANKED" ] \
        && check_rules "$name" "$r" "$roles"
    [ -n "$ENDS" ] && check_end "$name" "$r" "$roles"
    grep -aqs '^freeride 1' "$r"/race*.race.txt && check_freeride "$name" "$r" "$roles"
    [ -n "$PACKS" ] && check_pack_race "$name" "$r" "$roles"       # round TO
    cp "$ldir"/records_*.json "$r/" 2> /dev/null
    check_records "$name" "$r"                  # round LB1 (fork issue #20)
    # round LB3 (round SJ: when --after opens a Records view)
    case $AFTER in *open:records*|*open:bests*) check_records_ui "$name" "$r";; esac
    if [ -n "$RANKED" ]; then                   # round R3: the Ranked tile, the results' lines, the profiles
        cp "$ldir"/profile_*.json "$r/" 2> /dev/null
        check_ranked "$name" "$r"
    fi
    [ $PICKS = 1 ] && check_picks "$name" "$r"  # round MM
    { [ $tv = 1 ] || [ $band = 1 ]; } && check_vote_band "$name" "$r" $tv $band     # round P94
    rm -rf "$ldir"
}

# check_vote_band NAME DIR TV BAND (round P94): TV 1, a Quick Match of two TV2 clients: the stub's vote of race 1 had
# both humans, the first card won with both votes (no draw), race 1 rode that track (its descriptor's location),
# its match lobby followed and both went again into race 2's vote, and the partner's screens voted and went again
# too. BAND 1, a private lobby of two: the band showed race 1's replay code as the stub kept it, the watch from its
# Watch re-ran that log in this process with every state hash equal (strict: the race's server is this exe) and came
# back to the lobby.
check_vote_band() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" "$3" "$4" <<'PY'
import glob, os, re, sys
r, tv, band = sys.argv[1], sys.argv[2] == "1", sys.argv[3] == "1"
def read(f):
    p = os.path.join(r, f)
    return open(p, errors="replace").read() if os.path.isfile(p) else ""
stub, you, partner = read("stub.log"), read("you.log"), read("partner.log")
bad, ok = [], []
if tv:
    m = re.search(r"match (\d+): Race \(race\): (hcyou, hcpartner|hcpartner, hcyou); the vote: (.*?); ", stub)
    if not m:
        bad.append("no vote of hcyou and hcpartner in the stub's log")
    else:
        mid, cards = m.group(1), m.group(3).split(" | ")
        e = re.search(rf"match {mid}: the vote ended[^:]*: (.*); the winner: (.*?) \[(\w+):(\d+)\]", stub)
        desc =sorted(glob.glob(os.path.join(r, f"race{mid}_*.race.txt")))
        loc = re.search(r"^location (\d+)$", open(desc[0]).read(), re.M) if desc else None
        if not e:
            bad.append(f"match {mid}: no vote end")
        elif "drawn" in e.group(2) or not e.group(1).startswith(cards[0] + " 2"):
            bad.append(f"match {mid}: not the first card with both votes ({e.group(1)}; {e.group(2)})")
        elif not loc or loc.group(1) != e.group(4):
            bad.append(f"race {mid}'s descriptor: location {loc.group(1) if loc else 'none'}, the vote's {e.group(4)}")
        else:
            ok.append(f"vote {mid}: {cards[0]} won 2-0, raced at location {loc.group(1)}")
        lb = re.search(rf"lobby ([A-Z0-9]+): the match lobby of race {mid} ", stub)
        again = lb and re.search(rf"match (\d+): lobby {lb.group(1)} goes again \(Race\): (hcyou, hcpartner|"
                                 rf"hcpartner, hcyou);", stub)
        if not again:
            bad.append(f"race {mid}: no match lobby that went again with both")
        else:
            ok.append(f"lobby {lb.group(1)} went again with both (vote {again.group(1)})")
        if not re.search(r"ui: vote update: .*; yours 0;", partner) or "ui: match lobby: Go again" not in partner:
            bad.append("the partner's screens: no vote on its first card or no Go again")
        # round AP1: both clients' autopilot drove (its pad reaches the session), and race 1's humans (riders 0 and 1)
        # crossed the line: finish times, not "not across"
        for who, text in (("you", you), ("the partner", partner)):
            if "SSX3_TRACK_AUTOPILOT: ignored" in text:
                bad.append(f"{who}: the autopilot ignored (a release build: run a development build)")
            elif "autopilot: holds the pad" not in text:
                bad.append(f"{who}: the autopilot never held the pad")
        logs = sorted(glob.glob(os.path.join(r, f"race{mid}_*.server.log")))
        fin = re.findall(r"at the finish \(race tick \d+; rider: state, time\): (.*)",
                         open(logs[0], errors="replace").read()) if logs else []
        rows = dict(re.findall(r"(\d+): (crossed, \d+|not across[^;]*)", fin[-1])) if fin else {}
        if not all(rows.get(k, "").startswith("crossed") for k in ("0", "1")):
            bad.append(f"race {mid}: the humans not across ({'; '.join(f'{k}: {rows.get(k)}' for k in '01')})")
        else:
            ok.append(f"race {mid}: the humans across at {rows['0'][9:]} and {rows['1'][9:]}")
if band:
    m = re.search(r"race (\d+): replay ([A-Z0-9]{4}-[A-Z0-9]{4}): ", stub)
    shown = re.findall(r"ui: lobby: last match's replay ([A-Z0-9-]+): watchable", you)
    done = re.findall(r"\[replay\] done \(.*?\): .*state hashes compared (\d+), differ (\d+)", you)
    if not m:
        bad.append("no replay kept by the stub")
    elif m.group(2) not in shown:
        bad.append(f"the band showed {shown or 'no code'}, the stub kept {m.group(2)} (race {m.group(1)})")
    elif not done or int(done[-1][0]) == 0 or int(done[-1][1]) != 0:
        bad.append(f"the watch of {m.group(2)}: state hashes {done[-1] if done else 'not compared'}")
    else:
        ok.append(f"band {m.group(2)} (race {m.group(1)}) watched: {done[-1][0]} state hashes, 0 differ")
print(f"FAIL: {'; '.join(bad)}" if bad else f"ok: {'; '.join(ok)}")
PY
)
    echo "[$name] $out"
    case $out in FAIL*) FAIL=1;; esac
}

# check_pack_race NAME DIR ROLES (round TO, HUB.md 47): each race of a --packs run: a Track Packs race's descriptor
# has its track line; the race's server and every client that raced it loaded that track ("the race's imported
# track: ... loads ENGINE at location 22") and hashed it to the same short hash as the line's ("... hashed in N ms:
# HEX"); an SSX 3 race (no track line): a note.
check_pack_race() {
    local name=$1 r=$2 roles=$3 out
    out=$(python3 - "$r" "$roles" <<'PY'
import glob, os, re, sys
r, roles = sys.argv[1], sys.argv[2].split()
for f in sorted(glob.glob(os.path.join(r, "race*.race.txt"))):
    d = open(f, errors="replace").read()
    m = re.search(r"^track (\w+) (\w+) (\w+) ([0-9a-f]{64})$", d, re.M)
    race = os.path.basename(f)[:-len(".race.txt")]
    if not m:
        print(f"note: {race}: an SSX 3 race (no track line)")
        continue
    game, engine, world, h = m.groups()
    logs = {"server": f[:-len(".race.txt")] + ".server.log"}
    logs.update({nm: os.path.join(r, nm + ".log") for nm in roles})
    bad, seen = [], []
    for who, path in logs.items():
        text = open(path, errors="replace").read() if os.path.isfile(path) else ""
        loads = re.findall(r"the race.s imported track: .* loads ([A-Z0-9_]+?)(?:_[FRS])? at location 22", text)
        hashes = re.findall(r"the race.s imported track ([A-Z0-9_]+) \(.*?\): \d+ files, .* ms: ([0-9a-f]+)", text)
        if who == "server" or loads:
            if engine not in loads:
                bad.append(f"{who} did not load {engine}")
            elif not any(e == engine and h.startswith(x) for e, x in hashes):
                bad.append(f"{who}'s hash of {engine} is not the line's ({[x for e, x in hashes if e == engine][:1]})")
            else:
                seen.append(who)
    if bad or "server" not in seen or len(seen) < 2:
        print(f"FAIL: {race}: track {game} {engine} {world}: " + ("; ".join(bad) or f"loaded by {seen} only"))
    else:
        print(f"ok: {race}: track {game} {engine} {world} {h[:12]}: loaded by {', '.join(seen)}, the same hash")
PY
)
    while IFS= read -r line; do
        [ -n "$line" ] || continue
        echo "[$name] $line"
        case $line in FAIL:*) FAIL=1;; esac
    done <<< "$out"
}

# check_records_ui NAME DIR (round LB3, fork issue #20): every board you's Records views showed with rows ("ui:
# records: board B: N of T rows, K around, you #R" or "no row of yours"; its last line per board) agrees with the board
# as read back through the API v1 after the race (DIR/records_B.json): T rows on it, you (hcyou) at #R, or not on it.
# A board shown that no race put a run on is not read back: a note. No board shown: a FAIL. Round LE: the line's
# ", M 1v1" (the top's rows tagged as a Showoff's) agrees with the API's top 10 rows of `format` showoff.
check_records_ui() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" <<'PY'
import json, os, re, sys
r = sys.argv[1]
log = open(os.path.join(r, "you.log"), errors="replace").read() if os.path.isfile(os.path.join(r, "you.log")) else ""
shown = {}
for b, n, total, you, tags in re.findall(r"ui: records: board ([a-z0-9-]+): (\d+) of (\d+) rows, \d+ around, "
                                         r"(you #\d+|no row of yours)(?:, (\d+) 1v1)?", log):
    shown[b] = (int(n), int(total), you, int(tags or 0))
if not shown:
    print("FAIL: records ui: no board shown with rows (\"ui: records: board B: N of T rows\")")
    sys.exit()
bad, ok, notes = [], [], []
for b, (n, total, you, tags) in sorted(shown.items()):
    f = os.path.join(r, f"records_{b}.json")
    if not os.path.isfile(f):
        notes.append(f"{b} not read back")
        continue
    d = json.load(open(f))
    rank = next((x["rank"] for x in d["rows"] if x["name"] == "hcyou"), None)
    want = f"you #{rank}" if rank else "no row of yours"
    api_tags = sum(x.get("format") == "showoff" for x in d["rows"][:10])
    if d["total"] != total or want != you or n != min(10, total) or tags != api_tags:
        bad.append(f"{b}: shown {n} of {total}, {you}, {tags} 1v1; the API: {d['total']} rows, {want}, {api_tags} 1v1")
    else:
        ok.append(f"{b} ({total} rows, {you}" + (f", {tags} 1v1" if tags else "") + ")")
print(f"FAIL: records ui: {'; '.join(bad)}" if bad else
      f"ok: records ui: the client's Records views agree with the API v1: {', '.join(ok) or 'none read back'}"
      + (f" (note: {'; '.join(notes)})" if notes else ""))
PY
)
    echo "[$name] $out"
    case $out in FAIL*) FAIL=1;; esac
}

# records_fetch LDIR WDIR PORT (round LB1, fork issue #20): each board the stub put a run on ("race N: records: heat H:
# K run(s) on BOARD"), read back through the API v1 (GET /v1/records/BOARD, no sign-in) by Windows' Python into
# LDIR/records_BOARD.json, while the stub still runs.
records_fetch() {
    local ldir=$1 wdir=$2 port=$3 b
    printf '%s\n' 'import sys, urllib.request' \
        'open(sys.argv[2], "wb").write(urllib.request.urlopen(sys.argv[1], timeout=10).read())' > "$ldir/records_get.py"
    for b in $(grep -ao 'records: heat [0-9]*: [1-9][0-9]* run(s) on [a-z0-9-]*' "$ldir/stub.log" 2> /dev/null \
               | awk '{ print $NF }' | sort -u); do
        (cd /mnt/c && cmd.exe /d /c "py -3 $wdir\\records_get.py http://127.0.0.1:$port/v1/records/$b?limit=50 \
            $wdir\\records_$b.json" < /dev/null > /dev/null 2>&1)
    done
}

# profile_fetch LDIR WDIR PORT NAME... (round R3): each rider's profile through the API v1 (GET
# /v1/riders/NAME/profile, no sign-in: what anyone sees) by Windows' Python into LDIR/profile_NAME.json, while the stub
# still runs.
profile_fetch() {
    local ldir=$1 wdir=$2 port=$3 nm
    shift 3
    printf '%s\n' 'import sys, urllib.request' \
        'open(sys.argv[2], "wb").write(urllib.request.urlopen(sys.argv[1], timeout=10).read())' > "$ldir/profile_get.py"
    for nm in "$@"; do
        (cd /mnt/c && cmd.exe /d /c "py -3 $wdir\\profile_get.py http://127.0.0.1:$port/v1/riders/$nm/profile \
            $wdir\\profile_$nm.json" < /dev/null > /dev/null 2>&1)
    done
}

# check_ranked NAME DIR (round R3, RANKED.md 6): you's log against the stub's and the API v1's: the Ranked tile showed
# the search's counts and never a partner's name; the ranked match's results carry its lines (rated: your rank line
# and your XP; called off: the toast and the stub's "back in the ranked queue"); each profile the client read
# ("profile: NAME: level L, ..., hidden|shown") agrees with the API (DIR/profile_NAME.json; yours: the level, since
# your own read has your choice and the public one what others see); a hidden rider's sheet
# reads "keeps their stats private", a shown one's "stats shown".
check_ranked() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" "$RANKED" "$BOTH" <<'PY'
import json, os, re, sys
r, lad, both = sys.argv[1], sys.argv[2], sys.argv[3] == "1"
lad = "freestyle" if lad in ("showoff", "trick") else lad   # (URC; round LM: the ladder's key and the tile's word)
def read(f):
    p = os.path.join(r, f)
    return open(p, errors="replace").read() if os.path.isfile(p) else ""
log, stub = read("you.log"), read("stub.log")
bad, ok = [], []
# round MM: the Play tile's search (a row per pick) in the place of R3's Ranked tile
lines = re.findall(r"ui: play: play tile: (?:searching|found),(.*)", log)
tiles = [m.groups() for x in lines for m in [re.search(r"ranked " + lad + r" (\d+) of (\d+) found", x)] if m]
named = [x for x in lines if re.search(r"Partner\d", x)]
if not tiles:
    bad.append("the Play tile never showed the ranked search")
elif named:
    bad.append(f"the Play tile named a rider: {named[0]}")
else:
    ok.append(f"the Play tile showed the search as counts ({tiles[-1][0]} of {tiles[-1][1]} last)")
if both:                # round MM: both ladders at once, one match found, the other queue left in the same step
    two = re.search(r"queue: hcyou searches ranked race \+ (?:freestyle|trick|showoff)", stub)  # (LM: Freestyle)
    found = len(re.findall(r"\] match\.found \d+:", log.split("race.results:")[0]))
    if two and found == 1 and "queue: search ranked: picks 2" in log:
        ok.append("both ladders searched at once, one match found")
    else:
        bad.append(f"both ladders: {'searched' if two else 'never searched at once'}, {found} match found")
res = re.findall(r"race\.results: ranked " + lad + r": (.*)", log)  # (URC)
if not res:
    bad.append("no ranked results line")
elif res[-1].startswith("rated"):
    mine = re.search(r"race\.results: ranked: hcyou level \d+: (.*)", log)
    xp = re.search(r"race\.results: your XP \+(\d+)", log)
    if mine and xp:
        ok.append(f"rated: your line \"{mine.group(1)}\", +{xp.group(1)} XP")
    else:
        bad.append("rated, but your rank line or XP line is missing")
elif "called off" in res[-1]:
    toast = "ui: toast: The ranked match was called off" in log
    back = re.search(r"called off: [^\n]*hcyou[^\n]* back in the ranked queue", stub)
    if toast and back:
        ok.append("called off (the partners never ride here): the toast, and you back in the ranked queue")
    else:
        bad.append(f"called off, but {'no toast' if not toast else 'the stub did not put you back in the queue'}")
else:
    ok.append(f"not rated: {res[-1]}")
for nm in ("hcyou", "Partner1"):
    f = os.path.join(r, f"profile_{nm}.json")
    seen = re.findall(r"\] profile: " + nm + r"(?: \(you\))?: level (\d+), .*?, (hidden|shown), ", log)
    if not os.path.isfile(f):
        bad.append(f"{nm}'s profile not read back")
        continue
    if not seen:
        bad.append(f"the client never read {nm}'s profile")
        continue
    d = json.load(open(f))
    api = (str(d["level"]["level"]), "hidden" if d["rider"].get("hidden") else "shown")
    if nm == "hcyou":       # your own read (/v1/me/profile) has your choice; the API's public one what others see
        api = (api[0], seen[-1][1])
    if tuple(seen[-1]) != api:
        bad.append(f"{nm}: the client read level {seen[-1][0]}, {seen[-1][1]}; the API: level {api[0]}, {api[1]}")
    else:
        ok.append(f"{nm}'s profile as the API (level {api[0]}, {api[1]})")
    if nm == "Partner1":
        sheet = re.findall(r"ui: profile: Partner1: \w[^,]*, level \d+, .*?, (keeps their stats private|stats shown)",
                           log)
        want = "keeps their stats private" if api[1] == "hidden" else "stats shown"
        if not sheet:
            bad.append("Partner1's sheet never showed")
        elif sheet[-1] != want:
            bad.append(f"Partner1's sheet: {sheet[-1]} (the API: {api[1]})")
        else:
            ok.append(f"Partner1's sheet: {want}")
print(f"FAIL: ranked: {'; '.join(bad)}" if bad else f"ok: ranked {lad}: {'; '.join(ok)}")
PY
)
    echo "[$name] $out"
    case $out in FAIL*) FAIL=1;; esac
}

# check_picks NAME DIR (round MM, HUB.md 57): you searched Race, Jam and Showoff at once (the client's "queue: search
# casual: picks 7"; the stub's "queue: hcyou (N searching); picks ..." with all three), one match found before race 1
# (you left the other queues in the same step), and the Play tile's found row was Race's.
check_picks() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" <<'PY'
import os, re, sys
def read(f):
    p = os.path.join(sys.argv[1], f)
    return open(p, errors="replace").read() if os.path.isfile(p) else ""
log, stub = read("you.log"), read("stub.log")
bad, ok = [], []
mine = re.search(r"queue: search casual: picks (\d+)", log)
line = re.search(r"queue: hcyou \(\d+ searching\); picks ([^\n]*)", stub)
if not mine or not line or not all(w in line.group(1) for w in ("race", "jam", "showoff")):
    bad.append(f"the three picks: client {mine.group(1) if mine else 'none'}, stub {line.group(1) if line else 'none'}")
else:
    ok.append(f"{mine.group(1)} picks searched at once ({line.group(1)})")
first = log.split("race hand-off:")[0]
found = len(set(re.findall(r"\] match\.found (\d+):", first)))     # (round P94: a vote's and its reveal's: one)
tile = re.findall(r"ui: play: play tile: found,(.*)", first)
if found != 1:
    bad.append(f"{found} match found before race 1")
elif not tile or not re.search(r"\brace Found", tile[-1]):
    bad.append(f"the Play tile's found row: {tile[-1] if tile else 'none'}")
else:
    ok.append("one match found, on Race")
print(f"FAIL: picks: {'; '.join(bad)}" if bad else f"ok: picks: {'; '.join(ok)}")
PY
)
    echo "[$name] $out"
    case $out in FAIL*) FAIL=1;; esac
}

# check_records NAME DIR (round LB1, fork issue #20): every rider the stub ranked at a race's end ("race N: records:
# NAME #R[ NEW BEST], ...") is on that race's board as read back through the API (DIR/records_BOARD.json), under its
# name; no account id in the reply; a client's race.results gave it the same rank ("(board #R" in its log: you's, and
# the partners'). No eligible run (a ride that did not finish, AUTO): a note.
check_records() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" <<'PY'
import glob, json, os, re, sys
r = sys.argv[1]
stub = open(os.path.join(r, "stub.log"), errors="replace").read()
ranked = re.findall(r"race (\d+): records: ((?:[A-Za-z0-9_-]+ #\d+(?: NEW BEST)?(?:, )?)+)\r?$", stub, re.M)
boards = dict(re.findall(r"race (\d+): records: heat \d+: [1-9]\d* run\(s\) on ([a-z0-9-]+)", stub))
if not ranked:
    why = re.findall(r"records: (no board \([^)]*\)|heat \d+: 0 run\(s\) on \S+)", stub)
    print(f"note: records: no run on a board ({'; '.join(sorted(set(why))) or 'no race finished'})")
    sys.exit()
bad, seen = [], []
logs = {f: open(f, errors="replace").read() for f in glob.glob(os.path.join(r, "*.log"))}
for race, rows in ranked:
    f = os.path.join(r, f"records_{boards.get(race, '?')}.json")
    if not os.path.isfile(f):
        bad.append(f"race {race}: board {boards.get(race)} not read back")
        continue
    raw = open(f).read()
    shown = {x["name"]: x["rank"] for x in json.loads(raw)["rows"]}
    if "account_id" in raw:
        bad.append(f"{os.path.basename(f)}: an account id in the reply")
    for nm, rank, new in re.findall(r"([A-Za-z0-9_-]+) #(\d+)( NEW BEST)?", rows):
        if nm not in shown:
            bad.append(f"race {race}: {nm} not on {boards[race]} as read back")
        elif not any(re.search(rf"\s{re.escape(nm)}\s.*\(board #{rank}, best -?\d+{', NEW BEST' if new else ''}\)",
                               t) for t in logs.values()):
            bad.append(f"race {race}: no client logged {nm}'s board #{rank}{new} (race.results)")
        else:
            seen.append(f"{nm} #{rank}{' new best' if new else ''} (now #{shown[nm]})")
print(f"FAIL: records: {'; '.join(bad)}" if bad else
      f"ok: records: {', '.join(sorted(set(boards.values())))} read back through the API v1: {', '.join(seen)}")
PY
)
    echo "[$name] $out"
    case $out in FAIL:*) FAIL=1;; esac
}

# exit_case NAME LDIR (round HL, fork issue #6): the stub's lobby K7M2QA (you host, Partner1 joined); your game exits;
# the stub must remove you after its member time-out (20 s from your event stream's end) and pass the lobby to
# Partner1; your game starts again (its stored sign-in) and must create a lobby of its own. FAIL=1 on a miss.
exit_case() {
    local name=$1 ldir=$2 w pat what t0
    wait_stub() {                       # PATTERN SECONDS WHAT
        for ((w = 0; w < $2; w++)); do grep -aq -- "$1" "$ldir/stub.log" 2> /dev/null && break; sleep 1; done
        if grep -aq -- "$1" "$ldir/stub.log" 2> /dev/null; then echo "[$name] ok: $3"
        else echo "[$name] FAIL: $3 (no \"$1\" in the stub's log in $2 s)"; FAIL=1; return 1; fi
    }
    wait_stub "lobby K7M2QA: Partner1 joined" 90 "exit case: Partner1 joined your lobby K7M2QA" || return
    t0=$(date +%s)
    echo exit > "$ldir/you/ctl"
    for ((w = 0; w < 30; w++)); do [ -f "$ldir/you/exit.txt" ] && break; sleep 1; done
    [ -f "$ldir/you/exit.txt" ] || { echo "[$name] FAIL: exit case: your game did not exit"; FAIL=1; return; }
    echo "[$name] ok: exit case: your game exited in the lobby (exit $(tr -d '\r\n ' < "$ldir/you/exit.txt"))"
    wait_stub "lobby K7M2QA: hcyou removed: not connected for" 60 \
        "exit case: you removed from the lobby after the time-out" || return
    echo "[$name] note: exit case: removed $(( $(date +%s) - t0 )) s after the exit (time-out 20 s)"
    wait_stub "lobby K7M2QA: Partner1 hosts now" 5 "exit case: the lobby passed to Partner1" || return
    mv "$ldir/you/client.log" "$ldir/you/client0.log"; rm -f "$ldir/you/exit.txt" "$ldir/you/ctl"
    {   # the game again: Online (its stored sign-in renews: the first renewal says boot), then Create Lobby
        printf 'set "SSX3_ONLINE_SERVICE=127.0.0.1:%d"\r\n' "$(grep -o '127.0.0.1:[0-9]*' "$ldir/you/env.bat" \
            | head -1 | cut -d: -f2)"
        printf 'set "SSX3_GFX=d3d11"\r\nset "SSX3_HUB_TEST=create"\r\n'
        printf 'set "SSX3_PAD_SCRIPT=900-+6:start,+300-+6:up,+60-+6:cross"\r\n'
        extra_env
    } > "$ldir/you/env2.bat"
    mv "$ldir/you/env.bat" "$ldir/you/env1.bat"; cp "$ldir/you/env2.bat" "$ldir/you/env.bat"
    (cd /mnt/c && cmd.exe /d /c "$wdir\\client.bat" you < /dev/null > /dev/null 2>&1 &)
    for ((w = 0; w < 120; w++)); do
        [ "$(grep -ac 'created by hcyou' "$ldir/stub.log")" -ge 2 ] && break
        [ -f "$ldir/you/exit.txt" ] && break; sleep 1
    done
    if grep -aq 'auth: hcyou: a new game session' "$ldir/stub.log"; then
        echo "[$name] ok: exit case: your game again: its stored sign-in renewed as a new game session (boot)"
    else
        echo "[$name] FAIL: exit case: your game again: no new game session (boot) in the stub's log"; FAIL=1
    fi
    if [ "$(grep -ac 'created by hcyou' "$ldir/stub.log")" -ge 2 ]; then
        echo "[$name] ok: exit case: your game again created a lobby ($(grep -a 'created by hcyou' "$ldir/stub.log" \
            | tail -1 | grep -o 'lobby [A-Z0-9]*'))"
    else
        echo "[$name] FAIL: exit case: your game again could not create a lobby"; FAIL=1
    fi
}

# check_lineup NAME DIR (round HL, fork issue #9): every log's "race N riders at the barrier" line names different
# characters, and each race server's equals its descriptor's slot lines (raceN_PORT.race.txt: the humans' and the
# AI riders' the stub picked).
check_lineup() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" <<'PY'
import glob, os, re, sys
r = sys.argv[1]
bad, lines = [], 0
pat = r"race \d+ riders at the barrier \(rider: character\): ([^\r\n]*)"
for f in sorted(glob.glob(os.path.join(r, "*.log"))):
    for m in re.finditer(pat, open(f, errors="replace").read()):
        chars = [int(x.split(": ")[1]) for x in m.group(1).split("; ")]
        lines += 1
        if len(set(chars)) != len(chars) or min(chars) < 0:
            bad.append(f"{os.path.basename(f)}: {m.group(1)}")
        desc = f[:-len(".server.log")] + ".race.txt"
        if f.endswith(".server.log") and os.path.isfile(desc):
            want = [int(x) for x in re.findall(r"^slot \d+ ctrl \d+ char (\d+)", open(desc).read(), re.M)]
            if want[:len(chars)] != chars:
                bad.append(f"{os.path.basename(f)}: {chars}, its descriptor {want}")
print(f"FAIL: {'; '.join(bad)}" if bad else f"ok: every race's riders different characters, the servers' the "
      f"descriptors' ({lines} barrier lines)" if lines else "FAIL: no riders at the barrier logged")
PY
)
    echo "[$name] $out"
    case $out in ok:*) ;; *) FAIL=1;; esac
}

# check_panel NAME DIR (round PT, fork issue #54): in every client's log, each match.found from a lobby gives every
# human the character the lobby's Riders panel showed last ("lobby CODE: riders: NAME CHARACTER, ready N; ..."; the
# service's assignment as it stands), everyone ready. A run with no lobby match: a note.
check_panel() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" <<'PY'
import glob, os, re, sys
r = sys.argv[1]
bad, n = [], 0
for f in sorted(glob.glob(os.path.join(r, "*.log"))):
    panel, where = None, None
    lines = open(f, errors="replace").read().splitlines()
    for i, line in enumerate(lines):
        m = re.search(r"\] lobby \S+: riders: (.*)$", line)
        if m:
            panel, where = {}, None
            for e in m.group(1).split("; "):
                x = re.fullmatch(r"(.+) (\S+), (ready \d+|not ready)", e)
                if x:
                    panel[x.group(1)] = (x.group(2), x.group(3) != "not ready")
            continue
        # round P94: a match lobby (TRACKVOTE.md 12) has no ready: its riders go again (each one's place, last line)
        m = re.search(r"\] lobby \S+: the match lobby \([^)]*\): (.*?); the next vote", line)
        if m:
            where = dict(e.rsplit(" ", 1) if not e.endswith("go again") else (e[:-len(" go again")], "go again")
                         for e in m.group(1).split("; ") if " " in e)
            continue
        m = re.search(r"\] match\.found (\d+): .*from a lobby$", line)
        if not m:
            continue
        got = {}
        for nxt in lines[i + 1:i + 7]:
            x = re.search(r"\]\s+\d+ (.+?)\s+order -?\d+ -> (\S+)$", nxt)
            if not x:
                break
            if x.group(1) != "(AI)":
                got[x.group(1)] = x.group(2)
        n += 1
        shown = {k: v[0] for k, v in (panel or {}).items()}
        ready = all(v[1] for v in (panel or {}).values()) if where is None else \
            all(where.get(k) == "go again" for k in (panel or {}))
        if shown != got or not ready:
            bad.append(f"{os.path.basename(f)} match {m.group(1)}: the panel {panel}"
                       + (f", the match lobby {where}" if where is not None else "") + f", the race {got}")
print(f"FAIL: {'; '.join(bad)}" if bad else f"ok: every lobby match gave each human the rider the Riders panel "
      f"showed last ({n} in the clients' logs)" if n else "note: no match from a lobby (no Riders panel to compare)")
PY
)
    echo "[$name] $out"
    case $out in FAIL:*) FAIL=1;; esac
}

# check_races NAME DIR ROLES (round N7, per race since round UX2): in every log that has race N (each client's lines
# after its "race hand-off: race N accepted", race N's server's), the countdown's line is one line (a heat repeats
# it), every rider's points 0 and boost meter <= 1, as many riders as the descriptor's (Showoff 2, a Jam its humans,
# a race 6); the race's end line one line too. The results you saw for race N: a race marks the local human's row; a
# trick event marks none; a Showoff or a Jam names its outcome, with at most 2 (Showoff) or 3 (Jam) medals. Round RS
# (fork issues #10, #11): a trick event of 3-6 riders lists every rider ("results: N rows"), and no race shows the
# records screen (overlay 15).
check_races() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" "$3" <<'PY'
import glob, os, re, sys
r, roles = sys.argv[1], sys.argv[2].split()
desc = {}
for f in glob.glob(os.path.join(r, "race*.race.txt")):
    d = {}
    for line in open(f, errors="replace").read().splitlines():
        k, _, v = line.strip().partition(" ")
        if k and k not in ("slot", "look", "name"):
            d.setdefault(k, v)
    desc[int(re.match(r"race(\d+)_", os.path.basename(f)).group(1))] = d
KEYS = (("countdown", "points / boost / start handicap (the countdown): "),
        ("end", "points / boost / start handicap (the race's end): "))
lines, results = {}, {}
for f in sorted(glob.glob(os.path.join(r, "*.log"))):
    b = os.path.basename(f)
    m = re.match(r"race(\d+)_\d+\.server\.log$", b)
    if not m and b[:-4] not in roles:
        continue
    race = int(m.group(1)) if m else None
    for text in open(f, errors="replace").read().splitlines():
        h = re.search(r"race hand-off: race (\d+) accepted", text)
        if h and not m:
            race = int(h.group(1))
        if race is None:
            continue
        for kind, key in KEYS:
            i = text.find(key)
            if i >= 0:
                lines.setdefault((race, kind), {}).setdefault(b, set()).add(text[i + len(key):].strip())
        if b == "you.log" and "results: " in text:
            results.setdefault(race, []).append(text)
def what(d):
    mode, fmt = d.get("mode", "?"), d.get("format", "")
    ev = {"0": "race", "1": "Slopestyle", "2": "Big Air", "3": "Super Pipe", "6": "Backcountry"}.get(mode,
                                                                                                "event " + mode)
    return ev + (" " + fmt.capitalize() if fmt else "") + ", " + d.get("riders", "?") + " riders"
bad, ok = [], []
for race in sorted(set(k[0] for k in lines) | set(results)):
    d = desc.get(race, {})
    if d.get("freeride") == "1":        # a Free Ride session: check_freeride's (round OF2)
        ok.append(f"race {race}: a free ride (check_freeride checks it)")
        continue
    trick = d.get("mode") in ("1", "2", "3", "6")     # round EV: 6, the backcountry Jam (the game's Rival Points)
    fmt = d.get("format", "")
    said = []
    got = lines.get((race, "countdown"), {})
    seen = set().union(*got.values()) if got else set()
    if len(seen) > 1 or any(len(s) > 1 for s in got.values()):
        bad.append(f"race {race}: the countdown's lines differ: " + " | ".join(sorted(seen))[:200])
    elif seen:
        riders = [x.split() for x in next(iter(seen)).split(";") if x.strip()]
        if any(x[1] != "0" or float(x[3]) > 1.0 for x in riders):
            bad.append(f"race {race}: points or boost at the countdown: {next(iter(seen))[:160]}")
        elif d.get("riders") and len(riders) != int(d["riders"]):
            bad.append(f"race {race}: {len(riders)} riders at the countdown, the descriptor's {d['riders']}")
        else:
            said.append(f"the countdown's points 0 and boost <= 1 for its {len(riders)} riders in {len(got)} logs")
    end = lines.get((race, "end"), {})
    seen = set().union(*end.values()) if end else set()
    if len(seen) > 1:
        bad.append(f"race {race}: the race's end lines differ between the logs")
    elif seen:
        said.append(f"the race's end the same in {len(end)} logs")
    res = results.get(race, [])
    medals = [x for x in res if "results: medals" in x or "results: no medals" in x]
    if medals:
        line = medals[-1].split("results: ", 1)[1]
        n = len(re.findall(r"\b(?:gold|silver|bronze)\b", line.split(";")[0]))
        marked = any("results: the local human's row marked" in x for x in res)
        if not trick and not marked:
            bad.append(f"race {race}: the results marked no local row")
        elif trick and marked:
            bad.append(f"race {race}: a trick event's results marked a local row")
        elif fmt in ("showoff", "jam") and ("outcome line" not in line or n > (2 if fmt == "showoff" else 3)):
            bad.append(f"race {race}: a {fmt.capitalize()}'s results: {line[:120]}")
        else:
            said.append(f"results: {line[:100]}" + ("; no local row (a trick event's results mark none)" if trick
                                                    else "; the local row marked"))
    if any("the results: overlay 15 on top" in x for x in res):
        bad.append(f"race {race}: the records screen showed (overlay 15)")
    elif res:
        said.append("no records screen")
    rows = [int(m.group(1)) for x in res for m in [re.search(r"results: (\d+) rows, every rider", x)] if m]
    if trick and medals and int(d.get("riders", "2")) > 2:
        if rows[-1:] != [int(d["riders"])]:
            bad.append(f"race {race}: the results listed {rows[-1] if rows else 2} rows, not its {d['riders']} riders")
        else:
            said.append(f"{rows[-1]} rows (every rider)")
    if said:
        ok.append(f"race {race} ({what(d)}): " + "; ".join(said))
if not lines:
    print("note: no riders' points logged (a build before N7, or no race)")
for x in ok:
    print("ok: " + x)
for x in bad:
    print("FAIL: " + x)
PY
)
    [ -n "$out" ] && echo "$out" | sed "s/^/[$name] /"
    echo "$out" | grep -q '^FAIL' && FAIL=1
    return 0
}

# check_crash NAME DIR ROLES (round N10): every client came back to the hub and showed the crash's popup (none exited:
# run_profile's exit 0), and the stub's log names the crash and its report (left in the race's folder: game memory)
check_crash() {
    local name=$1 r=$2 nm n=0 line
    for nm in $3; do
        if grep -aq 'ui: dialog: Game server crashed' "$r/$nm.log" 2> /dev/null; then
            n=$((n + 1))
        else
            echo "[$name] FAIL: $nm: no crash popup ($(grep -a 'race hand-off: race [0-9]*:\|ui: dialog:' "$r/$nm.log" \
                2> /dev/null | tail -1 | cut -c1-110))"; FAIL=1
        fi
    done
    echo "[$name] ok: $n clients showed \"Game server crashed\" in the hub"
    line=$(grep -a 'the server crashed (exit' "$r/stub.log" | head -1)
    if [ -n "$line" ] && echo "$line" | grep -q 'crash report: '; then
        echo "[$name] ok: the stub: $(echo "$line" | sed 's/.*\(race [0-9]*: the server crashed\)/\1/' | cut -c1-140)"
    else
        echo "[$name] FAIL: the stub's log names no crash"; FAIL=1
    fi
}

# check_rules NAME DIR ROLES (round OL1b): every member's race took the lobby's rules
check_rules() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" "$3" "$THIRD" <<'PY'
import glob, os, re, sys
r, roles, third = sys.argv[1], sys.argv[2].split(), sys.argv[3] == "1"
bad, notes = [], []
# round HL2: every race of the run (--next's match 2 too): race k against the lobby's rules before its k-th start
races = sorted(glob.glob(os.path.join(r, "race*.race.txt")),
               key=lambda f: int(re.match(r"race(\d+)", os.path.basename(f)).group(1)))
if not races:
    print("FAIL: no race descriptor kept")
    sys.exit()
stub = open(os.path.join(r, "stub.log"), errors="replace").read()
logs = {}
for role in roles:
    f = os.path.join(r, role + ".log")
    logs[role] = re.findall(r"race hand-off: race \d+: the descriptor's rules: (.*)",
                            open(f, errors="replace").read()) if os.path.exists(f) else []
starts = stub.split("started by")
seen, lines, held, desc = {}, [], [], {}
for k, path in enumerate(races):
    rid = re.match(r"race(\d+)", os.path.basename(path)).group(1)
    desc = dict(line.split(" ", 1) for line in open(path).read().splitlines()
                if " " in line and not line.startswith(("slot", "look", "name")))
    want = re.findall(r"lobby \w+: .*?; rules: (.*)", starts[k]) if k < len(starts) else []
    # round TB: the track and mode: the lobby's last "EVENT at LOC (TYPE MODE: mode M, event E)" before the start
    picks = re.findall(r"lobby \w+: (?:preset '[^']*': )?(.+?) at (\d+) \((\w+) (\w+): mode (\d+), "
                       r"event (\d+)\); rules:", starts[k]) if k < len(starts) else []
    if picks:
        ev, loc, ty, md, mcode, ecode = picks[-1]
        for key, v in (("location", loc), ("mode", mcode), ("event", ecode)):
            if desc.get(key) != v:
                bad.append(f"race {k + 1}: the descriptor's {key} {desc.get(key)!r}, the lobby's {v!r} ({ev} at {loc})")
        notes.append(f"race {k + 1}: the lobby's track and mode: {ev} at {loc} ({ty} {md}) in the descriptor")
    hb = re.findall(rf"race {rid}: held back from the descriptor \(.*?\): (.*)", stub)
    lines = [x.strip() for x in want[-1].split(";")] if want else []
    held = [x.strip() for x in hb[0].split(";")] if hb else []
    tag = f"race {k + 1}: " if len(races) > 1 else ""
    for line in lines:
        key, v = line.split(" ", 1)
        if line.startswith("AI riders "):   # round PM (fork issue #49): a race's open slots, the descriptor's ai
            ai = str(6 - int(desc.get("humans", 0))) if line.endswith(" on") else "0"
            if desc.get("ai") != ai:
                bad.append(f"{tag}the descriptor's ai {desc.get('ai')!r}, the lobby's {line} ({ai})")
            continue
        if line not in held and desc.get(key) != v:
            bad.append(f"{tag}the descriptor's {key} {desc.get(key)!r}, the lobby's {v!r}")
    seen = {}
    for role in roles:
        if len(logs[role]) > k:
            seen[role] = logs[role][k].strip()
            for kv in seen[role].split("; "):
                key, _, v = kv.partition(" ")
                if key.startswith("#") or not v:
                    continue
                if desc.get(key) != v:
                    bad.append(f"{tag}{role}: its race's {key} {v!r}, the descriptor's {desc.get(key)!r}")
    expect_k = [x for x in roles if not (third and x == "partner2")]
    if sorted(seen) != sorted(expect_k):
        bad.append(f"{tag}rules lines from {sorted(seen)}, members {sorted(expect_k)}")
    if len(set(seen.values())) > 1:
        bad.append(f"{tag}the members' races differ: " + " | ".join(sorted(set(seen.values()))))
    if len(races) > 1:
        notes.append(f"race {k + 1}: {'; '.join(lines) or 'the defaults'}")
if third:
    if int(desc.get("humans", 0)) != 2:
        bad.append(f"a Showoff with a third rider trying: {desc.get('humans')} humans raced")
    if "partner2" in seen:
        bad.append("the third rider raced")
    notes.append("the third rider was kept out" + (" (the stub refused its join)" if "a third" in stub
                                                   or "has its two riders" in stub else ""))
print(("FAIL: " + "; ".join(bad)) if bad else
      f"ok: {len(seen)} members' races took the lobby's rules ({'; '.join(lines) or 'the defaults'}); each took: "
      f"{next(iter(seen.values()), '')}"
      + (f"; held back (the server predates them): {'; '.join(held)}" if held else "")
      + ("; " + "; ".join(notes) if notes else ""))
PY
)
    echo "[$name] $out"
    case $out in ok:*) ;; *) FAIL=1;; esac
}

# check_end NAME DIR ROLES (round OL1b): the host's End match (the stub's ctl `end` -> the race server's SSX3_CTL `end`,
# round OL1a's) ended every racer's match: each is back in the lobby with "the host ended the match"
check_end() {
    local name=$1 r=$2 nm n=0 back=0
    for nm in $3; do
        [ "$THIRD" = 1 ] && [ "$nm" = partner2 ] && continue
        n=$((n + 1))
        grep -aq 'the host ended the match' "$r/$nm.log" 2> /dev/null && grep -aq 'back from race' "$r/$nm.log" \
            && back=$((back + 1))
    done
    [ "$back" -lt "$n" ] && { echo "[$name] FAIL: $((n - back)) of $n clients not back with \"the host ended the" \
        "match\""; FAIL=1; }
    echo "[$name] ok: $n clients' races ended by the host ($back back in the lobby); the stub:" \
        "$(grep -ao 'the host ends the match[^;]*\|told to exit\|race is over (ended)' "$r/stub.log" | paste -sd ',' \
            | cut -c1-120)"
    grep -aq 'race is over (ended)' "$r/stub.log" \
        || { echo "[$name] FAIL: the stub's results are not \"ended\""; FAIL=1; }
}

# check_freeride NAME DIR ROLES (round OF2): a Free Ride lobby's session ended for every member at one race tick and
# brought each back to the lobby
check_freeride() {
    local name=$1 r=$2 nm ticks="" back=0 n=0 pop=0 srv
    local pat='free ride: [^;]* at race tick [0-9]*\|match is ended by the host.* at race tick [0-9]*'
    for nm in $3; do
        n=$((n + 1))
        ticks="$ticks $(grep -ao "$pat" "$r/$nm.log" 2> /dev/null | head -1 | grep -o '[0-9]*$')"
        grep -aq 'back from race' "$r/$nm.log" 2> /dev/null && back=$((back + 1))
        grep -aq 'ui: dialog: Game server crashed\|ui: dialog: Connection lost' "$r/$nm.log" 2> /dev/null \
            && pop=$((pop + 1))
    done
    srv=$(cat "$r"/race*.server.log 2> /dev/null | grep -ao 'free ride: [^;]* at race tick [0-9]*\|ended by the host' \
        | head -1)
    if [ "$(echo $ticks | wc -w)" != "$n" ] || [ "$(echo $ticks | tr ' ' '\n' | sort -u | wc -l)" != 1 ]; then
        echo "[$name] FAIL: the free ride's end tick per member: [${ticks# }] ($n members)"; FAIL=1
    else
        echo "[$name] ok: the free ride ended for all $n members at race tick $(echo $ticks | cut -d' ' -f1)"
    fi
    [ "$back" = "$n" ] && [ "$pop" = 0 ] || { echo "[$name] FAIL: $back of $n back in the lobby, $pop failure" \
        "popups"; FAIL=1; }
    [ -n "$srv" ] || { echo "[$name] FAIL: the race server logged no free ride end"; FAIL=1; }
    if grep -aq 'race is over (finished)\|race is over (ended)' "$r/stub.log"; then
        echo "[$name] ok: $back members back in the lobby; the server: $srv; the stub:" \
            "$(grep -ao 'race is over ([a-z]*)' "$r/stub.log" | head -1)"
    else
        echo "[$name] FAIL: the stub's results: $(grep -ao 'race is over ([a-z_]*)' "$r/stub.log" | head -1)"; FAIL=1
    fi
}

# check_looks NAME DIR (round N8): the race's look lines agree on every machine and are your lobby's
check_looks() {
    local name=$1 r=$2 out
    out=$(python3 - "$r" <<'PY'
import glob, os, re, sys
r = sys.argv[1]
race = {}                 # slot -> {log: (rider, look, shown, count)}
line = r"look: slot (\d) \((\w+), profile \d\): \d+ bolts \(look (\w+)\).*shown (\w+) of (\d+)"
for f in sorted(glob.glob(os.path.join(r, "*.log"))):
    for m in re.finditer(line, open(f, errors="replace").read()):
        race.setdefault(int(m.group(1)), {})[os.path.basename(f)] = m.groups()[1:]
lobby = {}                # rider -> (look, shown, count): your scene's last line for it before the race
you = open(os.path.join(r, "you.log"), errors="replace").read().split("race hand-off")[0]
arms = r"scene: FE rider \d (?:arms|changes the look of) (\w+) \(profile \d+, look (\w+), shown (\w+) of (\d+)"
for m in re.finditer(arms, you):
    lobby[m.group(1)] = m.groups()[1:]
bad = []
logs = set(f for slot in race for f in race[slot])          # the machines that loaded the race
if len(logs) != 7:
    bad.append(f"{len(logs)} machines logged looks, not 7 (6 clients and the server): {sorted(logs)}")
for slot in sorted(race):
    seen = set(race[slot].values())
    if set(race[slot]) != logs:
        bad.append(f"slot {slot}: no look logged by {sorted(logs - set(race[slot]))}")
    if len(seen) != 1:
        bad.append(f"slot {slot}: the machines differ {sorted(seen)}")
        continue
    rider, look, shown, n = seen.pop()
    if lobby.get(rider) != (look, shown, n):
        bad.append(f"slot {slot} {rider}: race look {look} shown {shown} of {n}, lobby {lobby.get(rider)}")
worn = r"worn: rider (\d) \((\w+), profile \d\): (\d+) parts \((\w+)\); shown (\w+) of (\d+): (\w+)"
parts = []
for f in sorted(glob.glob(os.path.join(r, "*.log"))):     # round N9: at the barrier, each look worn whole
    got = {int(m.group(1)): m.groups()[1:] for m in re.finditer(worn, open(f, errors="replace").read())}
    b = os.path.basename(f)
    for slot in race:
        if b not in race[slot]:
            continue
        w = got.get(slot)
        if not w:
            bad.append(f"{b}: no worn line for rider {slot}")
        elif w[0] != race[slot][b][0] or w[3] != race[slot][b][2] or w[5] != "whole" or int(w[1]) > 52:
            bad.append(f"{b}: rider {slot} wears {w}, its look {race[slot][b]}")
        else:
            parts.append(int(w[1]))
print(("FAIL: " + "; ".join(bad)) if bad or len(race) != 6 else
      f"ok: the six riders' looks agree on the {len(logs)} machines, each the lobby's, each worn whole "
      f"({min(parts)}-{max(parts)} parts)")
PY
)
    echo "[$name] $out"
    case $out in ok:*) ;; *) FAIL=1;; esac
}

for ((k = 0; k < ${#PROFILES[@]}; k++)); do
    run_profile "${PROFILES[$k]}" $((PORT + 10 * k))
done
[ $FAIL = 0 ] && echo "hub_check: PASS (${PROFILES[*]})" || echo "hub_check: FAIL"
exit $FAIL
