// pc/hub/hubfake.cpp: the online hub's Fake back end (round H1; docs/online/HUB.md sections 6 and 12). Host build
// only.
//
// An in-process stand-in for the online service: no network, scripted answers on timers of the client's clock (the
// host's monotonic clock, virtual under SSX3_LOCKSTEP, so a scripted pad run sees the same pages at the same frames).
// It drives every hub page:
//   - status and me answer after a short delay (a region "Local (fake)", 12 ms, made-up online counts);
//   - quick match finds a rider every 2 s until six (you included), then match.found (the priority rule's riders),
//     then race.ready 5 s later; the first rider found was waiting before you (queue order 1), the others came after;
//   - Create Lobby makes a lobby with a code, two riders join (2 s, 4 s) and ready (6 s, 9 s); Join Lobby with any
//     code joins a lobby hosted by another rider, who starts the race once everyone is ready; every lobby it sends
//     carries each member's rider as it stands (PcHubAssign, as the hub's lobby_picks: fork issue #54);
//   - Start Race (the host, everyone ready) gives match.found with the riders assigned in ready order, race.ready 5 s
//     later, and the lobby opens again (H3 runs the race and its results in between).
// The setting online_fake changes the script, comma separated:
//   fill_ai[:S[:H]] quick match finds 2 riders (round LM: H - 1, 2-5), then AI riders fill the rest at S s
//                   (default 10)
//   every:S         quick match finds a rider every S s (default 2)
//   leaver          a lobby member leaves 12 s after joining
//   race[:S]        round H2: S s after race.ready (default 20) made-up results (race.results); after a quick match
//                   the Race Again vote opens: the fake riders vote yes at 2 s and 4 s; a majority gives match.found on
//                   the next track, 20 s without one closes the vote (back to the hub). Off by default.
//   gap:S           round MH: the made-up results' places S s apart (default 2.3; past a minute: fork issue #38's gaps)
//   heats:N[:HOW]   round LM: the made-up results are a match over N heats (2-3) ranked by HOW: time or points (a
//                   race; default time), total or best (a trick event; default total): each row's heats, its total
//                   and best heat; a human AUTO, the last DNF, and two board places set (yours #2, the first human
//                   other than you #1)
//   error:KIND      KIND fails where the service would report it (HUB.md section 2.7): unreachable, maintenance,
//                   old_build, signed_out, banned (status); data (queue, create, join); full, not_found (join);
//                   not_allowed (settings, start); no_server (quick match waits 8 s for a server); kicked, closed
//                   (10 s into a lobby); unreachable also fails the records' reads
//   records:KIND    round LB3: the leaderboards the Records view reads (made-up riders on the track table's 26
//                   boards; you on a few: #3 on Snow Jam's race as the made-up results say, #27 of 41 on Metro-City's,
//                   #1 alone on Crow's Nest's; a tie, a "Deleted rider"): full (the default); empty (no runs yet);
//                   alone (only your run, on Snow Jam's race); off (the service runs without records); slow (each read
//                   answers after 3 s: the loading state). Repeatable (records:slow,records:empty). Round LE: on a
//                   trick event's board every third row (3, 6, 9 ...) is a Showoff's run (the "1v1" tag; your #9 on
//                   The Junction's too).
//   level:N[:XP]    round R3: your level (default 9, 50 XP from 10: the first match's XP takes you up a level, with
//                   Regular and Powder unlocked); under 5 the separate ranked queue's search is refused (403 locked;
//                   round URC: no other level gate, RANKED.md 19.4); round LM: XP, your XP into that level
//   ranked:KIND     round R3 (RANKED.md 4.1, 13): the ranked search and match (counts, never names; a Race of 6, a
//                   Showoff of 2; riders found every `every`, the window widening, an early start at 3 riders found
//                   after 5 s): cooldown (refused 409, a 4:40 cooldown on your profile), off (503 no_ranked), partner
//                   (a duo's partner refused), offer (two riders only: the unranked offer after 6 s), duoleft (a
//                   duo's partner leaves the search after 6 s), calledoff (the match called off: back in the
//                   search), noshow (you missed the start: no rating, a cooldown), demote (your rank drops), placed
//                   (your fifth placement match: "Placed: Gold II"). The default: a rated match, you promoted to
//                   Platinum I, the others' changes and a rider in placement. Repeatable. Round URC (RANKED.md
//                   19): every match of 2+ humans is rated, Quick Match's and a lobby's too (Race on the Race
//                   rating, Jam and Showoff on the Freestyle one; not Free Ride): the same rank lines, no ranked XP
//                   bonus; a Quick Match whose first pick is Jam or Showoff rides a Slopestyle course (a Showoff 1v1);
//                   guard: a rated match left unrated by the private-lobby guard ("the day's limit": no rank lines)
//   rejoin          round R3b: the service says you are still in a race (the Play tab's Rejoin tile, for the column's
//                   worst case in frame dumps; Rejoin is refused, as the Fake runs no races)
//   profiles:KIND   round R3: the other riders' profiles: hidden (every rider keeps their stats private: the
//                   service's way until RANKED.md R4's import), shown (every rider's stats show); the default: one
//                   (snowcat) shows its stats, the others keep them private
//   social[:KIND]   round S3: the service offers social (SOCIAL.md 6.6; without it, none: the features gate). The
//                   default: friends kaori_s (in a joinable lobby), snowcat (racing), moby_fan (searching),
//                   griffster (in the hub), jmac (offline); allegra22's request at 3 s, kaori_s's party invite at 6 s;
//                   accepting it puts you in kaori_s's party, and kaori_s starts a Quick Match 4 s later. KIND:
//                   empty (no friends: the empty state), full (40 made-up friends, requests, two invites, blocks:
//                   the long list), lead (you lead a party of 2), member (you are in kaori_s's party of 2), six (you
//                   lead a party of 6), invite (two invites at once: the banner's +1)
//   replays:KIND    round RP3 (REPLAYS.md 14): the replays (on by default: eight made-up matches, six of them yours,
//                   two saved; the results' replay code K7QM2XPA, its log in 4 s; a Tricky course; one changed in
//                   0.9.3; Z9Y8XC7W a stranger's). KIND: empty (none yet), full (20 saved: Save refused), preparing
//                   (K7QM2XPA's log never comes), changed (K7QM2XPA changed in 0.9.3 too), gone (every code: 404,
//                   as an unknown, expired or removed one), off (503 replays_off), slow (answers after 3 s).
//                   Repeatable. A log's download copies SSX3_HUB_FAKE_LOG (tests: a real input log), else refuses.
//   trackvote:KIND  round TV2 (HUB.md 63, 65): a quick match opens matchmaking's track vote (two tracks and Random,
//                   15 s; the race's own match.found and race.ready after the decision) and, with race:S, ends in a
//                   match lobby: you and the riders found on the results, the first of them back after 2.5 s and
//                   going again after 4 s, the second still on the results (late); your Go again starts the next vote
//                   3 s later (the Fake's stand-in for every rider picked), else the timer does, 45 s after the first
//                   rider back (round ML: the riders back vote, Go again or not; the ones still on the results are
//                   left out, you too if you are on the results or watching the replay, with the hub's words;
//                   fewer than two back: back to searching).
//                   Repeatable KINDs: on (the plain vote: two riders vote for the first card), jam / showoff (that
//                   format, whatever the picks), join (a rider joins 4 s in and votes), tie (one vote each on the two
//                   tracks: a tie, drawn), random (Random wins and flips to its drawn track), marathon (a Marathon
//                   card, which wins), lobby (the match lobby lists a rider who left), late (the match lobby goes on
//                   without you 6 s after it opens, as if you were still on the results: the late rider's note),
//                   closed (as late, but no next event started: the note says "Your match lobby closed."; round ML),
//                   watching (the second rider found watches the match's replay 3 s in: Watching; round ML),
//                   partner (a Showoff's partner leaves the match lobby: your Go again goes back to searching), short
//                   (an 8 s vote, a 20 s lobby timer), slow (round TV2p: race.ready 4 s after Loading's countdown,
//                   whose 6 s are the hub's estimate of its race server's start: "Starting server"), pack (round TV2p:
//                   the first card Tricky's Garibaldi, a Track Packs course: its thumbnail when this PC made one).
//   spectators[:KIND] round SV2 (SPECTATORS.md 4.2): the service offers lobby spectators (the `spectate` feature;
//                   4 places beside a private lobby's riders): Create Lobby's two riders come with two spectators (3 s,
//                   5 s); Join Lobby's lobby has two; Spectate / Ride and the host's moves switch places (a full side
//                   refused, the hub's words); a spectator's match.found and race.ready say `spectate` (slot 0xFF).
//                   Repeatable KINDs: full (Join Lobby's riders are 6: you join as a spectator, the 4th), moved (the
//                   host of the joined lobby makes you a spectator 6 s in), showoff (the joined lobby is a Showoff: 2
//                   riders, its spectators in the spare rows), watch (the joined lobby's event is under way and you
//                   watch it: Watch again; its request is refused, as the Fake runs no races).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "hub.h"
#include "hubach.h"
#include "../tracks/packs.h"
#include "../tracks/tracks.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"

namespace {

enum { kMaxActions = 64 };

/** What a timer does when it is due. */
enum Act {
    kActReply = 1,      ///< answer a request (req, error)
    kActStatus,
    kActMe,
    kActQueueTick,      ///< a quick match's second: elapsed, maybe a rider found
    kActAiFill,         ///< AI riders fill the quick match
    kActMatch,          ///< match.found (arg 1: from a lobby)
    kActSpectatorJoin,  ///< round SV2: a made-up spectator joins the lobby (arg: kFakeSpectators' index)
    kActHostMoves,      ///< round SV2: the host makes you a spectator
    kActRaceReady,
    kActMemberJoin,     ///< a fake rider joins your lobby (arg: the fake rider)
    kActMemberReady,    ///< a lobby member readies (arg: the account id)
    kActMemberLeave,    ///< a lobby member leaves (arg: the account id)
    kActHostStart,      ///< the fake host starts the race (a joined lobby)
    kActGone,           ///< kicked or closed (arg: the event type)
    kActResults,        ///< round H2 (race:S): made-up results (arg 1: from a lobby)
    kActVoteYes,        ///< a fake rider votes Race Again (arg: the account id)
    kActVoteClose,      ///< the vote's 20 s are up
    kActRecords,        ///< round LB3: a records read's answer (req)
    kActProfile,        ///< round R3: a profile read's answer (req)
    kActDuoLeft,        ///< round R3: ranked:duoleft: the duo's partner leaves the search
    kActFriendRequest,  ///< round S3: a fake rider's friend request (arg: the fake rider)
    kActInvite,         ///< round S3: a fake friend's invite (arg: the fake rider; error 1: a lobby invite)
    kActPartyJoin,      ///< round S3: a fake friend you invited joins your party (arg: the fake rider)
    kActLeaderQuick,    ///< round S3: your party's fake leader starts a Quick Match
    kActRecent,         ///< round S3: Recent riders' answer (req)
    kActReplay,         ///< round RP3: a replay's info, or a save's answer (req)
    kActReplays,        ///< round RP3: your replays' answer (req)
    kActReplayLog,      ///< round RP3: a log's download (req)
    kActTvVote,         ///< round TV2: a vote (arg: the account; error: the card; req: yours, answered)
    kActTvJoin,         ///< round TV2: a rider joins the vote (arg: the fake rider)
    kActTvDecide,       ///< round TV2: the vote's end: match.decided, the race's match.found, race.ready
    kActTvWhere,        ///< round TV2: a match lobby rider's place (arg: the account; error: PcHubWhere)
    kActTvNext,         ///< round TV2: the match lobby's next vote (arg 1: too few riders: back to searching)
    kActTvLate,         ///< round TV2: the match lobby goes on without you (lobby.left: the late rider's note)
    kActTvLeft          ///< round TV2: your Leave's answer ({lobby: {state: none}}: req)
};

/** Round RP3: the made-up replays (codes of the lobby codes' alphabet; never a real match's). */
struct FakeReplay {
    const char* code;
    int pack;                       ///< -1: an SSX 3 course (location), else a Track Pack (engine)
    int location;
    const char* engine;
    int type;                       ///< PcHubTrackType
    const char* event;
    const char* eventName;
    int format;
    int heats;
    const char* at;
    int place;                      ///< yours (0: not yours)
    int value;                      ///< ms or points
    bool time;
    bool recent;                    ///< one of your matches
    bool saved;                     ///< saved at the start
    const char* changedIn;          ///< "": plays on this build
};
const FakeReplay kFakeReplays[] = {
    {"K7QM2XPA", -1, 0, "", kPcHubTypeRace, "race", "Race", kPcHubFormatNone, 1, "2026-12-17", 2, 118420, true,
     true, false, ""},
    {"R4TW9HCN", -1, 8, "", kPcHubTypeBigAir, "bigair", "Big Air", kPcHubFormatShowoff, 1, "2026-12-16", 1, 41200,
     false, true, false, ""},
    {"B8DX3JVE", kPcPackTricky, 0, "TRK_GARI", kPcHubTypePack, "race", "Race", kPcHubFormatNone, 1, "2026-12-16", 3,
     121870, true, true, false, ""},
    {"M2PZ6KTH", -1, 1, "", kPcHubTypeRace, "race", "Race", kPcHubFormatNone, 1, "2026-12-15", 4, 131050, true, true,
     false, "0.9.3"},
    {"H9VC4NRB", -1, 5, "", kPcHubTypeSlopestyle, "slopestyle", "Slopestyle", kPcHubFormatJam, 2, "2026-12-14", 2,
     38750, false, true, false, ""},
    {"W3JE8QFS", -1, 0, "", kPcHubTypeRace, "race", "Race", kPcHubFormatNone, 1, "2026-12-12", 1, 117300, true, true,
     true, ""},
    {"T6NA5YDG", -1, 11, "", kPcHubTypeSuperPipe, "superpipe", "Super Pipe", kPcHubFormatJam, 1, "2026-12-09", 3,
     29900, false, false, true, ""},
    {"Z9Y8XC7W", -1, 2, "", kPcHubTypeRace, "race", "Race", kPcHubFormatNone, 1, "2026-12-11", 0, 139260, true, false,
     false, ""},
};
const int kNumFakeReplays = sizeof kFakeReplays / sizeof kFakeReplays[0];
/** Round RP3: replays:KIND's bits. */
enum {
    kRpEmpty = 1, kRpFull = 2, kRpPreparing = 4, kRpChanged = 8, kRpGone = 16, kRpOff = 32, kRpSlow = 64
};
const unsigned int kFakeLogMs = 4000;   ///< K7QM2XPA's log comes this long after the results

struct Action {
    unsigned int at;
    int act;
    int arg;
    int error;
    PcHubRequest req;
    char text[96];                  ///< round S3: a reply's words ("": the error's)
};

/** The fake riders: names and ranked riders (character ids; Moby 0, Kaori 1, Allegra 2, Mac 3, Zoe 4, Griff 5,
 *  Elise 6, Nate 7, Psymon 8, Viggo 9). Several rank Zoe first, as the default list does, to show the rule. */
struct Fake {
    const char* name;
    int level;
    signed char ranks[kPcHubSlots];
};
const Fake kFakes[] = {        // (round R3: made-up levels)
    {"kaori_s", 12, {4, 1, 6, 2, 7, 3}},
    {"snowcat", 27, {8, 4, 9, 5, 0, 6}},
    {"jmac", 6, {3, 7, 4, 0, 5, 9}},
    {"moby_fan", 7, {0, 4, 8, 5, 9, 6}},
    {"griffster", 41, {5, 4, 2, 1, 3, 8}},
    {"allegra22", 18, {2, 6, 1, 4, 7, 0}},
};
/** Round R3: the made-up riders' ranks on the two ladders (kFakes' order; "": unranked, "P3": placement 3 / 5). */
const char* const kFakeRanks[][2] = {
    {"Gold II", "Silver III"}, {"Platinum I", "Gold I"}, {"Silver II", "P2"}, {"", ""},
    {"Diamond III", "Platinum III"}, {"P4", "Bronze III"},
};
const int kNumFakes = sizeof kFakes / sizeof kFakes[0];
/** Round SV2: the made-up spectators (beside kFakes: a lobby of 6 riders and 4 spectators). */
const Fake kFakeSpectators[] = {
    {"ridgeline", 15, {1, 2, 3, 4, 5, 6}},
    {"tundra_t", 3, {6, 5, 4, 3, 2, 1}},
    {"flakes", 22, {2, 4, 6, 8, 1, 3}},
    {"boardwalk", 9, {9, 8, 7, 6, 5, 4}},
};
/** Round R5A: the level frames, one each 10 levels (RANKED.md 5.5; the hub's FRAMES). */
const char* const kFakeFrames[] = {"plain", "powder", "ice", "glacier", "aurora", "summit", "storm", "avalanche",
                                   "cornice", "couloir", "peak"};

/** Round LB3: made-up rider names for the made-up boards (never a player's). */
const char* const kBoardNames[] = {
    "Zephyr", "Kestrel", "Nimbus",  "Glacier", "Corvid", "Tundra",  "Vapor",   "Sable",  "Fjord",  "Quartz", "Lumen",
    "Cinder", "Brisk",   "Halcyon", "Ember",   "Drift",  "Talon",   "Aurora",  "Basalt", "Cirrus", "Dune",   "Echo",
    "Flint",  "Gale",    "Haze",    "Iris",    "Juniper", "Kite",   "Lynx",    "Moss",   "Nova",   "Onyx",   "Pike",
    "Quill",  "Raven",   "Slate",   "Thistle", "Umber",  "Vale",    "Wren",    "snowcat", "jmac",  "kaori_s", "Yarrow"};
const int kNumBoardNames = sizeof kBoardNames / sizeof kBoardNames[0];

/** Round LB3: a made-up board's shape (records:full): its rows, your rank, a deleted rider's, a tie's first rank. */
struct FakeShape {
    const char* id;
    int entries, you, deleted, tie;
};
const FakeShape kShapes[] = {
    {"race-ara1", 34, 3, 0, 5},  {"race-bra2", 41, 27, 0, 0},     {"race-cra3", 8, 0, 0, 0},
    {"race-dra4", 3, 0, 0, 0},   {"slopestyle-ass1", 12, 1, 0, 0}, {"slopestyle-dss2", 5, 0, 0, 0},
    {"bigair-aba1", 1, 1, 0, 0}, {"bigair-cba2", 6, 0, 4, 0},      {"superpipe-bhp1", 9, 9, 0, 0},
    {"superpipe-chp2", 2, 0, 0, 0}, {"race-abc1", 4, 0, 0, 0},     {"bcjam-abc1", 7, 0, 4, 0},
    {"race-dbc2", 3, 0, 0, 0},   {"peakrace-abc1", 2, 2, 0, 0},    {"peakrace-dbc2", 1, 0, 0, 0},
};
const int kYouId = 1001;
const char kYouName[] = "Rider1001";    // the Fake is signed in as this (sign-in is the Http back end's)

struct FakeBackend : public PcHubBackend {
    // the script
    bool fillAi, leaver;
    int fillAiMs, everyMs;
    int fillAiHumans;               ///< round LM: fill_ai's riders found (you included) before the AI fill waits
    int raceMs;                     ///< race:S (0: off)
    int gapMs;                      ///< round MH: gap:S, the made-up results' places apart (ms)
    int heats;                      ///< round LM: heats:N, the made-up results a match over N heats (0: one heat)
    int scoring;                    ///< round LM: heats:N:HOW (PcHubMatchScoring; 0: a race's time, a trick total)
    int error;                      ///< PcHubError to inject (0 none)
    int gone;                       ///< kPcHubLobbyKicked / kPcHubLobbyClosed to inject (0 none)
    unsigned int spect;             ///< round SV2: spectators[:KIND]'s bits (kSp*; 0: off, an older service)
    enum { kSpOn = 1, kSpFull = 2, kSpMoved = 4, kSpShowoff = 8, kSpWatch = 16 };
    // the state
    unsigned int now;
    bool started;
    Action actions[kMaxActions];
    int numActions;
    PcHubQueue queue;
    unsigned int queueStart;
    PcHubLobby lobby;
    int readyCounter;
    PcHubMatch match;
    int matchId, raceId, ticket, lobbyId;
    unsigned int codeSeed;
    bool pushQueue, pushLobby;      ///< the queue / the lobby changed: sent at the end of the pump
    PcHubMatch lastMatch;           ///< round H2: the raced match (its results, the vote's riders)
    PcHubVote voteState;
    bool pushVote;                  ///< the vote changed: sent (or carried) at the end of the pump
    unsigned int voteEnds;
    int nextTrack;
    int records;                    ///< round LB3: records:KIND (kRecordsFull ...)
    bool recordsSlow;               ///< records:slow
    PcHubBoards catalogue;          ///< round LB3: the boards (from the track table, at the first read)
    enum { kRecordsFull = 0, kRecordsEmpty, kRecordsAlone, kRecordsOff };
    // round R3: levels, ranks and profiles
    int level, intoLevel;           ///< your level and XP into it (level:N)
    unsigned int rankedScript;      ///< ranked:KIND bits (kRk*)
    int profiles;                   ///< profiles:KIND (0 one shown, 1 hidden, 2 shown)
    bool prefHidden;                ///< your "Hide my stats"
    PcHubWorn worn;             ///< round ACGAME: what you chose, by kind
    int rankRp[kPcHubLadders];      ///< your RP on each ladder (-1: in placement)
    int placement;                  ///< your Showoff placement matches played
    unsigned int cooldownUntil;     ///< your ranked cooldown's end (now's clock; 0: none)
    bool rejoin;                    ///< round R3b (rejoin): the service says you are still in race 501
    unsigned int replays;           ///< round RP3: replays:KIND's bits (kRp*)
    bool replaySaved[16];           ///< round RP3: kFakeReplays' saves as they stand
    unsigned int replayReadyAt;     ///< round RP3: when K7QM2XPA's log is in (0: since the start)
    PcHubRequest rankedReq;         ///< the ranked search's request (its ladder, its duo)
    // round TV2: trackvote[:KIND]
    unsigned int tv;                ///< trackvote:KIND's bits (kTv*)
    unsigned int tvEnds;            ///< the vote's end (now's clock)
    unsigned int tvNextAt;          ///< the match lobby's next vote at the latest (0: nobody back yet)
    int tvRound;                    ///< votes opened (each next ballot shifts its tracks)
    enum { kTvOn = 1, kTvJam = 2, kTvShowoff = 4, kTvJoin = 8, kTvTie = 16, kTvRandom = 32, kTvMarathon = 64,
           kTvLobby = 128, kTvLate = 256, kTvPartner = 512, kTvShort = 1024, kTvClosed = 2048, kTvWatching = 4096,
           kTvSlow = 8192, kTvPack = 16384 };
    // round S3: social (social[:KIND])
    int social;                     ///< 0: off (no "social" feature); else kSoc*
    PcHubSocial* soc;               ///< your social snapshot (made up)
    PcHubParty* party;              ///< your party (made up)
    bool pushSocial, pushParty;     ///< changed: sent at the end of the pump
    bool socialTimers;              ///< the invites and timers wait for the first pump
    enum { kSocOn = 1, kSocEmpty, kSocFull, kSocLead, kSocMember, kSocSix, kSocInvite };
    enum { kRkCooldown = 1, kRkOff = 2, kRkPartner = 4, kRkOffer = 8, kRkDuoLeft = 16, kRkCalledOff = 32,
           kRkNoShow = 64, kRkDemote = 128, kRkPlaced = 256, kRkGuard = 512 };

    FakeBackend()
        : fillAi(false), leaver(false), fillAiMs(10000), everyMs(2000), fillAiHumans(3), raceMs(0), gapMs(2300),
          heats(0), scoring(0), error(0), gone(0), now(0),
          started(false),
          numActions(0), queueStart(0), readyCounter(0), matchId(0), raceId(0), ticket(0), lobbyId(0),
          codeSeed(0x5eed1234u), pushQueue(false), pushLobby(false)
    {
        memset(&queue, 0, sizeof queue);
        memset(&lobby, 0, sizeof lobby);
        memset(&match, 0, sizeof match);
        memset(&lastMatch, 0, sizeof lastMatch);
        memset(&voteState, 0, sizeof voteState);
        voteEnds = 0;
        nextTrack = 0;
        pushVote = false;
        records = kRecordsFull;
        recordsSlow = false;
        memset(&catalogue, 0, sizeof catalogue);
        level = 9;
        intoLevel = 1150;
        rankedScript = 0;
        rejoin = false;
        spect = 0;                      // round SV2
        replays = 0;                    // round RP3
        for (int i = 0; i < kNumFakeReplays; i++)
            replaySaved[i] = kFakeReplays[i].saved;
        replayReadyAt = 0;
        profiles = 0;
        prefHidden = false;
        memset(&worn, 0, sizeof worn);
        rankRp[0] = 887;                // Gold III, 87 into it: the next match promotes
        rankRp[1] = -1;
        placement = 3;
        cooldownUntil = 0;
        memset(&rankedReq, 0, sizeof rankedReq);
        social = 0;
        soc = new PcHubSocial;
        party = new PcHubParty;
        memset(soc, 0, sizeof *soc);
        memset(party, 0, sizeof *party);
        pushSocial = pushParty = socialTimers = false;
        tv = tvEnds = tvNextAt = 0;     // round TV2
        tvRound = 0;
    }

    virtual const char* name() const { return "fake"; }

    void parse(const char* script)
    {
        static const struct {
            const char* word;
            int error, gone;
        } kErrors[] = {
            {"unreachable", kPcHubUnreachable, 0}, {"maintenance", kPcHubMaintenance, 0},
            {"old_build", kPcHubOldBuild, 0},      {"signed_out", kPcHubSignedOut, 0},
            {"banned", kPcHubBanned, 0},           {"data", kPcHubDataMismatch, 0},
            {"full", kPcHubLobbyFull, 0},          {"not_found", kPcHubLobbyNotFound, 0},
            {"not_allowed", kPcHubNotAllowed, 0},  {"no_server", kPcHubNoServer, 0},
            {"kicked", 0, kPcHubLobbyKicked},      {"closed", 0, kPcHubLobbyClosed},
        };
        char buf[256];
        snprintf(buf, sizeof buf, "%s", script ? script : "");
        for (char* tok = strtok(buf, ", "); tok; tok = strtok(0, ", ")) {
            char* colon = strchr(tok, ':');
            const char* arg = colon ? colon + 1 : "";
            if (colon)
                *colon = 0;
            if (!strcmp(tok, "fill_ai")) {
                fillAi = true;
                if (*arg)
                    fillAiMs = atoi(arg) * 1000;
                if (strchr(arg, ':'))           // round LM: fill_ai:S:H, H riders (you included) before the AI
                    fillAiHumans = atoi(strchr(arg, ':') + 1) < 3 ? 3 : atoi(strchr(arg, ':') + 1) > 5 ? 5
                                   : atoi(strchr(arg, ':') + 1);
            } else if (!strcmp(tok, "every") && *arg) {
                everyMs = atoi(arg) * 1000;
            } else if (!strcmp(tok, "race")) {
                raceMs = (*arg ? atoi(arg) : 20) * 1000;
            } else if (!strcmp(tok, "gap") && *arg) {
                gapMs = (int)(atof(arg) * 1000.0);
            } else if (!strcmp(tok, "heats") && *arg) {     // round LM: heats:N[:time|points|best|total]
                heats = atoi(arg) < 2 ? 0 : atoi(arg) > kPcHubHeatsMax ? kPcHubHeatsMax : atoi(arg);
                const char* how = strchr(arg, ':') ? strchr(arg, ':') + 1 : "";
                scoring = !strcmp(how, "time") ? kPcHubScoringTime : !strcmp(how, "points") ? kPcHubScoringPoints
                          : !strcmp(how, "best") ? kPcHubScoringBest : !strcmp(how, "total") ? kPcHubScoringTotal : 0;
            } else if (!strcmp(tok, "leaver")) {
                leaver = true;
            } else if (!strcmp(tok, "rejoin")) {        // round R3b: the Play tab's Rejoin tile (frames)
                rejoin = true;
            } else if (!strcmp(tok, "spectators")) {    // round SV2
                spect |= kSpOn | (!strcmp(arg, "full") ? kSpFull : !strcmp(arg, "moved") ? kSpMoved
                                  : !strcmp(arg, "showoff") ? kSpShowoff : !strcmp(arg, "watch") ? kSpWatch : 0);
            } else if (!strcmp(tok, "replays")) {      // round RP3
                static const char* const kWords[] = {"empty", "full", "preparing", "changed", "gone", "off", "slow"};
                bool known = false;
                for (unsigned i = 0; i < sizeof kWords / sizeof kWords[0]; i++)
                    if (!strcmp(arg, kWords[i]))
                        replays |= 1u << i, known = true;
                if (!known)
                    HostLog("hub", "fake: unknown replays kind \"%s\"", arg);
            } else if (!strcmp(tok, "trackvote")) {    // round TV2
                static const char* const kWords[] = {"on", "jam", "showoff", "join", "tie", "random", "marathon",
                                                     "lobby", "late", "partner", "short", "closed", "watching",
                                                     "slow", "pack"};
                bool known = !*arg;
                tv |= kTvOn;
                for (unsigned i = 0; i < sizeof kWords / sizeof kWords[0]; i++)
                    if (!strcmp(arg, kWords[i]))
                        tv |= 1u << i, known = true;
                if (!known)
                    HostLog("hub", "fake: unknown trackvote kind \"%s\"", arg);
            } else if (!strcmp(tok, "records")) {      // round LB3
                if (!strcmp(arg, "slow"))
                    recordsSlow = true;
                else if (!strcmp(arg, "empty"))
                    records = kRecordsEmpty;
                else if (!strcmp(arg, "alone"))
                    records = kRecordsAlone;
                else if (!strcmp(arg, "off"))
                    records = kRecordsOff;
                else if (!strcmp(arg, "full"))
                    records = kRecordsFull;
                else
                    HostLog("hub", "fake: unknown records kind \"%s\"", arg);
            } else if (!strcmp(tok, "level") && *arg) {   // round R3
                level = atoi(arg) < 1 ? 1 : atoi(arg) > 120 ? 120 : atoi(arg);
                intoLevel = PcHubLevelXp(level) - 50;
                if (strchr(arg, ':'))           // round LM: level:N:XP, XP into it (the bar without a level up)
                    intoLevel = atoi(strchr(arg, ':') + 1);
            } else if (!strcmp(tok, "ranked")) {
                static const char* const kWords[] = {"cooldown", "off", "partner", "offer", "duoleft", "calledoff",
                                                     "noshow", "demote", "placed", "guard"};
                bool known = false;
                for (unsigned i = 0; i < sizeof kWords / sizeof kWords[0]; i++)
                    if (!strcmp(arg, kWords[i]))
                        rankedScript |= 1u << i, known = true;
                if (!known)
                    HostLog("hub", "fake: unknown ranked kind \"%s\"", arg);
            } else if (!strcmp(tok, "social")) {       // round S3
                static const char* const kKinds[] = {"", "empty", "full", "lead", "member", "six", "invite"};
                social = 0;
                for (unsigned i = 0; i < sizeof kKinds / sizeof kKinds[0]; i++)
                    if (!strcmp(arg, kKinds[i]))
                        social = kSocOn + (int)i;
                if (!social)
                    HostLog("hub", "fake: unknown social kind \"%s\"", arg);
                else
                    socialStart();
            } else if (!strcmp(tok, "profiles")) {
                profiles = !strcmp(arg, "hidden") ? 1 : !strcmp(arg, "shown") ? 2 : 0;
            } else if (!strcmp(tok, "error")) {
                bool known = false;
                for (unsigned i = 0; i < sizeof kErrors / sizeof kErrors[0]; i++)
                    if (!strcmp(arg, kErrors[i].word))
                        error = kErrors[i].error, gone = kErrors[i].gone, known = true;
                if (!known)
                    HostLog("hub", "fake: unknown error kind \"%s\"", arg);
            } else if (tok[0]) {
                HostLog("hub", "fake: unknown script word \"%s\"", tok);
            }
        }
        if (everyMs < 100)
            everyMs = 100;
    }

    // ---- timers ----
    void at(unsigned int delay, int act, int arg, const PcHubRequest* req = 0, int err = 0)
    {
        if (numActions == kMaxActions) {
            HostLog("hub", "fake: too many timers; action %d dropped", act);
            return;
        }
        Action& a = actions[numActions++];
        memset(&a, 0, sizeof a);
        a.at = now + delay;
        a.act = act;
        a.arg = arg;
        a.error = err;
        if (req)
            a.req = *req;
    }
    void drop(int act)
    {
        int n = 0;
        for (int i = 0; i < numActions; i++)
            if (actions[i].act != act)
                actions[n++] = actions[i];
        numActions = n;
    }
    void dropLobbyTimers()
    {
        static const int kLobbyActs[] = {kActMemberJoin, kActMemberReady, kActMemberLeave, kActHostStart, kActGone,
                                         kActSpectatorJoin, kActHostMoves};
        for (unsigned i = 0; i < sizeof kLobbyActs / sizeof kLobbyActs[0]; i++)
            drop(kLobbyActs[i]);
    }

    // ---- members ----
    static PcHubMember Member(int fake)
    {
        PcHubMember m;
        memset(&m, 0, sizeof m);
        const Fake& f = kFakes[fake % kNumFakes];
        m.id = 2000 + fake;
        snprintf(m.name, sizeof m.name, "%s", f.name);
        m.level = f.level;              // (round R3: made-up levels)
        for (int k = 0; k < kPcHubSlots; k++)
            m.riders.rank[k].character = f.ranks[k];
        m.assigned = -1;
        return m;
    }
    /** Round SV2: made-up spectator @p k (kFakeSpectators; ids 2100 on). */
    static PcHubMember Spectator(int k)
    {
        PcHubMember m;
        memset(&m, 0, sizeof m);
        const Fake& f = kFakeSpectators[k % 4];
        m.id = 2100 + k;
        snprintf(m.name, sizeof m.name, "%s", f.name);
        m.level = f.level;
        for (int i = 0; i < kPcHubSlots; i++)
            m.riders.rank[i].character = f.ranks[i];
        m.assigned = -1;
        m.spectator = true;
        return m;
    }
    PcHubMember You(const PcHubRiders& riders)
    {
        PcHubMember m;
        memset(&m, 0, sizeof m);
        m.level = level;                // round R3
        m.id = kYouId;
        snprintf(m.name, sizeof m.name, "%s", kYouName);
        m.riders = riders;
        m.assigned = -1;
        m.you = true;
        return m;
    }
    PcHubMember* lobbyMember(int id)
    {
        for (int i = 0; i < lobby.count; i++)
            if (lobby.members[i].id == id)
                return &lobby.members[i];
        return 0;
    }
    void removeMember(int id)
    {
        int n = 0;
        for (int i = 0; i < lobby.count; i++)
            if (lobby.members[i].id != id)
                lobby.members[n++] = lobby.members[i];
        lobby.count = n;
        n = 0;                      // round SV2: or a spectator
        for (int i = 0; i < lobby.spectatorCount; i++)
            if (lobby.spectators[i].id != id)
                lobby.spectators[n++] = lobby.spectators[i];
        lobby.spectatorCount = n;
    }
    /**
     * Round SV2: Join Lobby's lobby with spectators (spectators[:KIND]): two (ridgeline, tundra_t); full: 6 riders and
     * you the 4th spectator; showoff: a Showoff of snowcat and kaori_s, you among 3 spectators; watch: its event under
     * way, you watching; moved: the host makes you a spectator 6 s in.
     */
    void joinSpectated(const PcHubRequest& r)
    {
        lobby.spectatorPlaces = kPcHubSpectatorsMax;
        PcHubMember you = You(r.riders);
        if (spect & kSpFull) {
            lobby.count = 2;
            for (int k = 2; k < kNumFakes; k++)
                lobby.members[lobby.count++] = Member(k);
            for (int k = 0; k < 3; k++)
                addSpectator(Spectator(k));
            addSpectator(you);
        } else if (spect & kSpShowoff) {
            lobby.count = 2;
            lobby.settings.rules.format = kPcHubFormatShowoff;
            lobby.settings.track.location = 5;
            lobby.settings.track.type = kPcHubTypeSlopestyle;
            lobby.settings.track.mode = kPcHubModeShowoff;
            snprintf(lobby.settings.track.title, sizeof lobby.settings.track.title, "R&B");
            for (int k = 0; k < 2; k++)
                addSpectator(Spectator(k));
            addSpectator(you);
        } else if (spect & kSpWatch) {
            lobby.count = 2;
            lobby.members[lobby.count++] = Member(2);
            addSpectator(Spectator(0));
            addSpectator(you);
            lobby.state = kPcHubLobbyRacing;
        } else {
            for (int k = 0; k < 2; k++)
                addSpectator(Spectator(k));
        }
        if (spect & kSpMoved)
            at(6000, kActHostMoves, 0);
    }
    /** Round SV2: the lobby's spectator @p id, or 0. */
    PcHubMember* lobbySpectator(int id)
    {
        for (int i = 0; i < lobby.spectatorCount; i++)
            if (lobby.spectators[i].id == id)
                return &lobby.spectators[i];
        return 0;
    }
    /** Round SV2: a spectator joins (a full side: no). */
    void addSpectator(const PcHubMember& m)
    {
        if (lobby.spectatorCount < lobby.spectatorPlaces && !lobbySpectator(m.id) && !lobbyMember(m.id)) {
            lobby.spectators[lobby.spectatorCount] = m;
            lobby.spectators[lobby.spectatorCount++].spectator = true;
        }
    }
    /**
     * Round SV2: member @p id switches place (@p on: to spectator), as the hub's lobby_spectate; the refusal's words
     * into @p why (0: done). The switch loses the ready.
     */
    const char* switchPlace(int id, bool on)
    {
        bool showoff = lobby.settings.rules.format == kPcHubFormatShowoff;
        PcHubMember* m = on ? lobbyMember(id) : lobbySpectator(id);
        if (!m)
            return on && lobbySpectator(id) ? 0 : !on && lobbyMember(id) ? 0 : "No such member.";
        if (on && lobby.spectatorCount >= lobby.spectatorPlaces)
            return "The spectator places are full (4).";
        if (!on && lobby.count >= (showoff ? (int)kPcHubShowoffRiders : (int)kPcHubSlots))
            return showoff ? "Showoff is a 1v1: it has its two riders." : "The rider places are full.";
        PcHubMember moved = *m;
        removeMember(id);
        moved.spectator = on;
        moved.ready = false;
        moved.order = 0;
        moved.assigned = -1;
        if (on)
            lobby.spectators[lobby.spectatorCount++] = moved;
        else
            lobby.members[lobby.count++] = moved;
        return 0;
    }
    void newCode(char* out)
    {
        static const char kAlphabet[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";     // no 0 / O, 1 / I / L
        for (int i = 0; i < kPcHubCodeLen; i++) {
            codeSeed = codeSeed * 1103515245u + 12345u;
            out[i] = kAlphabet[(codeSeed >> 16) % (sizeof kAlphabet - 1)];
        }
        out[kPcHubCodeLen] = 0;
    }
    bool allReady() const
    {
        for (int i = 0; i < lobby.count; i++)
            if (!lobby.members[i].ready)
                return false;
        return lobby.count > 0;
    }

    // ---- round LB3: the made-up records ----

    /** The boards: one per track table row and board mode (a Race; a trick event's Jam), as the service's. */
    void buildCatalogue()
    {
        if (catalogue.known)
            return;
        catalogue.known = true;
        snprintf(catalogue.epoch, sizeof catalogue.epoch, "alpha");
        snprintf(catalogue.epochLabel, sizeof catalogue.epochLabel, "Alpha");
        for (int i = 0; i < PcHubCourseCount(); i++) {
            const PcHubCourse* c = PcHubCourseAt(i);
            for (int m = kPcHubModeRace; m <= kPcHubModeJam; m++) {
                int ev = PcHubModeEvent(c->type, m);
                if (ev < 0 || ev == kPcHubEventFreeRide || !(c->modes & (1u << m))
                    || catalogue.count == kPcHubBoardsMax)
                    continue;
                PcHubTrack tr;
                PcHubCourseTrack(i, m, &tr);
                PcHubBoardInfo& b = catalogue.boards[catalogue.count++];
                PcHubBoardIdOf(tr, kPcHubFormatNone, b.id, sizeof b.id);
                b.time = ev == kPcHubEventRace || ev == kPcHubEventMarathonRace;
                snprintf(b.title, sizeof b.title, "%s", tr.title);
                snprintf(b.eventName, sizeof b.eventName, "%s", PcHubEventName(ev));
                if (c->type == kPcHubTypeMarathon)      // the 2003 game's names ("Peak 2 Race", "All Peak Jam")
                    snprintf(b.name, sizeof b.name, "%s %s", tr.title, b.time ? "Race" : "Jam");
                else
                    snprintf(b.name, sizeof b.name, "%s - %s", tr.title, PcHubEventName(ev));
                b.location = c->location;
                b.type = c->type;
                b.peak = c->peak;
            }
        }
    }
    int boardIndex(const char* id) const
    {
        for (int i = 0; i < catalogue.count; i++)
            if (!strcmp(catalogue.boards[i].id, id))
                return i;
        return -1;
    }
    /** Board @p id's shape under records:KIND. */
    FakeShape shapeOf(const char* id) const
    {
        FakeShape s = {id, 0, 0, 0, 0};
        if (records == kRecordsAlone && !strcmp(id, "race-ara1"))
            s.entries = s.you = 1;
        for (unsigned i = 0; records == kRecordsFull && i < sizeof kShapes / sizeof kShapes[0]; i++)
            if (!strcmp(kShapes[i].id, id))
                s = kShapes[i];
        return s;
    }
    /** Board @p bi's row at position @p pos (1-based): made-up times a step apart (scores down), the tie's pair. */
    PcHubRecordRow fakeRow(int bi, const FakeShape& s, int pos) const
    {
        static const int kRaceMs[5] = {113330, 128500, 151200, 162800, 176400};
        const PcHubBoardInfo& b = catalogue.boards[bi];
        PcHubRecordRow r;
        memset(&r, 0, sizeof r);
        int at = s.tie && pos > s.tie ? pos - 1 : pos;          // the tied pair shares a value
        r.rank = s.tie && pos == s.tie + 1 ? s.tie : pos;
        unsigned int h = (unsigned int)(bi * 7919 + at * 104729) * 2654435761u;
        if (b.time) {
            int base = b.type == kPcHubTypeMarathon ? (b.location == 14 ? 412000 : b.location == 15 ? 1040000 : 1630000)
                       : b.location <= 4 ? kRaceMs[b.location] : 205000 + (b.location - 14) * 16000;
            int step = base / 150;
            r.value = base + (at - 1) * step + (int)(h % (unsigned int)(step / 2));
        } else {
            int top = b.type == kPcHubTypeSlopestyle ? 64850 : b.type == kPcHubTypeBigAir ? 41200
                      : b.type == kPcHubTypeSuperPipe ? 52300 : b.type == kPcHubTypeMarathon ? 152000 : 38400;
            int step = top / 45;
            r.value = top - (at - 1) * step - (int)(h % (unsigned int)(step / 2));
        }
        if (pos == s.you) {
            snprintf(r.name, sizeof r.name, "%s", kYouName);
            r.character = PcHubGetRiders().rank[0].character;
            r.you = true;
        } else {
            snprintf(r.name, sizeof r.name, "%s", pos == s.deleted ? "Deleted rider"
                                                                   : kBoardNames[(pos + bi * 3) % kNumBoardNames]);
            r.character = (signed char)((pos * 3 + bi) % kPcHubCharacters);
        }
        r.showoff = !b.time && pos % 3 == 0;   // round LE: a Showoff's run on the event's Jam board
        return r;
    }
    /** A records read's answer (the request @p q): its data, then the reply. */
    void recordsAnswer(const PcHubRequest& q, PcHubSink& out)
    {
        buildCatalogue();
        int err = error == kPcHubUnreachable ? kPcHubUnreachable : records == kRecordsOff ? kPcHubRecordsOff : 0;
        int bi = q.kind == kPcHubReqBoard ? boardIndex(q.board) : 0;
        if (!err && bi < 0)
            err = kPcHubLobbyNotFound;
        if (!err && q.kind == kPcHubReqRecords) {
            PcHubBoards b = catalogue;
            for (int i = 0; i < b.count; i++)
                b.boards[i].entries = shapeOf(b.boards[i].id).entries;
            out.boards(b);
        } else if (!err && q.kind == kPcHubReqBoard) {
            PcHubBoard pb;
            memset(&pb, 0, sizeof pb);
            snprintf(pb.id, sizeof pb.id, "%s", q.board);
            FakeShape s = shapeOf(q.board);
            pb.total = s.entries;
            for (int pos = 1; pos <= s.entries && pb.count < kPcHubBoardTop; pos++)
                pb.rows[pb.count++] = fakeRow(bi, s, pos);
            if (s.you) {                        // two above, two below (LEADERBOARDS.md 9.3)
                for (int pos = s.you > 2 ? s.you - 2 : 1; pos <= s.you + 2 && pos <= s.entries; pos++)
                    pb.around[pb.aroundCount++] = fakeRow(bi, s, pos);
                pb.hasYou = true;
                pb.you = fakeRow(bi, s, s.you);
            }
            out.board(pb);
        } else if (!err) {
            PcHubBests b;
            memset(&b, 0, sizeof b);
            for (int i = 0; i < catalogue.count && b.count < kPcHubBoardsMax; i++) {
                FakeShape s = shapeOf(catalogue.boards[i].id);
                if (!s.you)
                    continue;
                PcHubBest& x = b.bests[b.count++];
                snprintf(x.board, sizeof x.board, "%s", catalogue.boards[i].id);
                x.entries = s.entries;
                x.row = fakeRow(i, s, s.you);
            }
            out.bests(b);
        }
        out.reply(q, err, err == kPcHubRecordsOff ? "The records are off on this service."
                          : err == kPcHubLobbyNotFound ? "No such board." : 0);
    }

    // ---- round R3: ranks and profiles ----

    /** "Gold II" for 750 RP (RANKED.md 3.1; Champion from 1500). */
    static void RankLabel(int rp, char* out, int size)
    {
        static const char* const kTiers[] = {"Bronze", "Silver", "Gold", "Platinum", "Diamond"};
        static const char* const kDiv[] = {"I", "II", "III"};   // (round LM: upward)
        int d = rp / 100;
        if (rp >= 1500)
            snprintf(out, size, "Champion");
        else
            snprintf(out, size, "%s %s", kTiers[d / 3], kDiv[d % 3]);
    }
    /** Round R3: the RP in the middle of division @p label ("Gold II": 750). */
    static int LabelRp(const char* label)
    {
        static const char* const kTiers[] = {"Bronze", "Silver", "Gold", "Platinum", "Diamond"};
        static const char* const kDiv[] = {"I", "II", "III"};   // (round LM: upward)
        for (int t = 0; t < 5; t++)
            for (int d = 0; d < 3; d++) {
                char name[24];
                snprintf(name, sizeof name, "%s %s", kTiers[t], kDiv[d]);
                if (!strcmp(name, label))
                    return 300 * t + 100 * d + 50;
            }
        return 1550;                    // Champion
    }
    /** A made-up rider's rank on @p ladder from kFakeRanks ("P3": placement 3 / 5). */
    static void FakeRank(const char* word, int level, PcHubRank* r)
    {
        memset(r, 0, sizeof *r);
        (void)level;                    // (round URC: no level gate: RANKED.md 19.4)
        if (word[0] == 'P' && word[1] >= '0' && word[1] <= '9') {          // "P3" (not "Platinum")
            r->state = kPcHubRankPlacement, r->played = atoi(word + 1), r->of = 5, r->matches = r->played;
        } else if (!word[0]) {
            r->state = kPcHubRankUnranked;
        } else {
            static const char* const kTiers[] = {"Bronze", "Silver", "Gold", "Platinum", "Diamond"};
            static const char* const kDiv[] = {"I", "II", "III"};   // (round LM: upward)
            r->state = kPcHubRankRanked;
            snprintf(r->label, sizeof r->label, "%s", word);
            int t = 0, d = 0;
            for (int i = 0; i < 5; i++)
                if (!strncmp(word, kTiers[i], strlen(kTiers[i])))
                    t = i;
            for (int i = 0; i < 3; i++)
                if (!strcmp(strchr(word, ' ') ? strchr(word, ' ') + 1 : "", kDiv[i]))
                    d = i;
            r->inDivision = 37 + 11 * t;
            r->rp = (t * 3 + d) * 100 + r->inDivision;
            r->matches = 9 + 4 * t, r->wins = 1 + t;
            snprintf(r->peak, sizeof r->peak, "%s", word);
            if (t == 4 && d == 2) {     // Diamond III: Champion's gate (the RP at Champion's, the gate closed)
                r->rp = 1530, r->inDivision = 100;
                r->gateOpponents = 3, r->gateOf = 8, r->gateMatches = 21, r->gateMatchesOf = 20;
            }
        }
    }
    /** Your title and frame (the choice, else the level's). */
    void ownLooks(char* title, int tsize, char* frame, int fsize) const
    {
        static const struct {
            int level;
            const char* id;
            const char* name;
        } kLevelTitles[] = {{1, "fresh-tracks", "Fresh Tracks"}, {5, "rookie", "Rookie"}, {10, "regular", "Regular"},
                            {20, "shredder", "Shredder"}, {30, "local", "Local"}, {40, "ripper", "Ripper"}};
        int ti = 0;
        for (int i = 0; i < 6; i++)
            if (level >= kLevelTitles[i].level)
                ti = i;
        snprintf(title, tsize, "%s", kLevelTitles[ti].name);
        if (worn.id[kPcHubRewardTitle][0])
            PcHubRewardName(kPcHubRewardTitle, worn.id[kPcHubRewardTitle], title, tsize);
        const char* chosen = worn.id[kPcHubRewardFrame];
        snprintf(frame, fsize, "%s", chosen[0] ? chosen : kFakeFrames[level / 10 > 10 ? 10 : level / 10]);
    }
    /** The profile of @p name (you: "", or your name) into @p p. @return 0, or kPcHubLobbyNotFound */
    int makeProfile(const char* name, PcHubProfile* p) const
    {
        memset(p, 0, sizeof *p);
        static const char* const kCourses[] = {"Snow Jam", "Metro-City", "Ruthless Ridge", "Intimidator", "Gravitude",
                                               "R&B", "Style Mile", "Kick Doubt", "Crow's Nest", "The Junction"};
        static const char* const kEvents[] = {"race", "race", "race", "race", "race", "slopestyle", "slopestyle",
                                              "slopestyle", "bigair", "superpipe"};
        static const int kLocations[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 11};
        bool you = !name || !name[0] || !strcmp(name, kYouName);
        int fake = -1, seed = 0;
        for (int i = 0; !you && i < kNumFakes; i++)
            if (!strcmp(name, kFakes[i].name))
                fake = i;
        for (int i = 0; !you && fake < 0 && i < kNumBoardNames; i++)
            if (!strcmp(name, kBoardNames[i]))
                seed = 100 + i;
        if (!you && fake < 0 && !seed)
            return kPcHubLobbyNotFound;
        p->known = true;
        p->you = you;
        snprintf(p->name, sizeof p->name, "%s", you ? kYouName : name);
        p->level = you ? level : fake >= 0 ? kFakes[fake].level : 4 + seed % 37;
        p->mainCharacter = you ? PcHubGetRiders().rank[0].character : fake >= 0 ? kFakes[fake].ranks[0] : seed % 10;
        snprintf(p->memberSince, sizeof p->memberSince, "2026-12-%02d", you ? 7 : 1 + (fake >= 0 ? fake : seed) % 9);
        p->ranksKnown = true;
        snprintf(p->season, sizeof p->season, "Alpha");
        p->seasonRiders[0] = 23, p->seasonRiders[1] = 7;    // Showoff: "ranks among 7 riders"
        if (you) {
            ownLooks(p->title, sizeof p->title, p->frame, sizeof p->frame);
            p->intoLevel = intoLevel, p->levelXp = PcHubLevelXp(level);
            p->xp = intoLevel;
            for (int l = 1; l < level; l++)
                p->xp += PcHubLevelXp(l);
            // round R5B: the service's next unlock (ssx3hub/profiles.py): the lowest level above yours that
            // earns a title, a frame or a banner, in that order on a tie (it was "Local" from 20 on; round URC: the
            // ranked gate only with the hub's --ranked-queue, so not here)
            static const struct {
                int level;
                const char* name;
            } kUnlocks[] = {{5, "Rookie"},      {10, "Regular"},   {10, "Powder"},
                            {15, "Banner 6"},       {20, "Shredder"},   {20, "Ice"},       {25, "Banner 7"},
                            {30, "Local"},          {30, "Glacier"},    {35, "Banner 8"},  {40, "Ripper"},
                            {40, "Aurora"},         {45, "Banner 9"},   {50, "Big Mountain"}, {50, "Summit"},
                            {60, "Storm"},          {70, "Avalanche"},  {75, "Legend"},    {80, "Cornice"},
                            {90, "Couloir"},        {100, "Summit"},    {100, "Peak"}};
            p->nextLevel = 0, p->nextUnlock[0] = 0;
            for (int i = 0; i < (int)(sizeof kUnlocks / sizeof kUnlocks[0]) && !p->nextLevel; i++) {
                if (kUnlocks[i].level > level) {
                    p->nextLevel = kUnlocks[i].level;
                    snprintf(p->nextUnlock, sizeof p->nextUnlock, "%s", kUnlocks[i].name);
                }
            }
            for (int l = 0; l < kPcHubLadders; l++) {
                PcHubRank& r = p->ranks[l];
                if (rankRp[l] < 0) {            // (round URC: no level gate)
                    r.state = kPcHubRankPlacement, r.played = placement, r.of = 5, r.matches = placement;
                } else {
                    r.state = kPcHubRankRanked;
                    RankLabel(rankRp[l], r.label, sizeof r.label);
                    r.rp = rankRp[l], r.inDivision = rankRp[l] % 100, r.matches = 14, r.wins = 4;
                    RankLabel(rankRp[l] > 960 ? rankRp[l] : 960, r.peak, sizeof r.peak);
                }
            }
            p->hidden = prefHidden;
            unsigned int left = cooldownUntil && (int)(cooldownUntil - now) > 0 ? cooldownUntil - now : 0;
            p->cooldownS = (int)((left + 999) / 1000);
            snprintf(p->cooldownWhy, sizeof p->cooldownWhy, "%s", left ? "leave" : "");
            // your titles: every level title of your level and below (round R5B: Shredder to Summit too), then two
            // earned by play
            // what you own: every reward of your level and below, and (round ACGAME) what the made-up progress below
            // earned; the achievements: the list's first third done, the next one half way
            PcHubAchievements& h = p->ach;
            h.known = true;
            h.special[1] = true, h.specialAt[1] = 1796256000u;
            for (int i = 0; i < PcHubAchCount(); i++) {
                const PcHubAch& a = PcHubAchAt(i);
                PcHubAchState& s = h.list[i];
                s.step = i % 3 == 0 ? a.steps : i % 3 == 1 ? a.steps - 1 : 0;
                const PcHubAchStep& next = PcHubAchStepAt(i, s.step + 1);
                s.n = s.step == a.steps ? next.at : (int)(next.at * (0.1 + 0.07 * (i % 11)));
                for (int k = 0; k < s.step; k++)
                    s.at[k] = 1796256000u + 86400u * (unsigned int)(i % 20);
                if (a.bar >= 0) {
                    h.done[a.bar] += s.step == a.steps, h.of[a.bar]++;
                    h.steps[a.bar] += s.step, h.ofSteps[a.bar] += a.steps;
                }
            }
            for (int i = 0; i < PcHubRewardCount() && p->ownedCount < kPcHubOwnedMax; i++) {
                const PcHubReward& w = PcHubRewardAt(i);
                if (!(w.from == kPcHubFromLevel && level >= w.arg) && !(w.from == kPcHubFromAch
                                                                       && h.list[w.arg].step >= w.step))
                    continue;
                p->owned[p->ownedCount].kind = (signed char)w.kind;
                snprintf(p->owned[p->ownedCount++].id, sizeof p->owned[0].id, "%s", w.id);
            }
            p->pref = p->worn = worn;
            snprintf(p->worn.id[kPcHubRewardFrame], sizeof p->worn.id[0], "%s", p->frame);
            PcHubWornHeard(p->name, p->worn);
            p->banner = level >= 45 ? 9 : level >= 35 ? 8 : level >= 25 ? 7 : level >= 15 ? 6 : 0;   // (round R5A)
            p->prefHidden = prefHidden;
        } else {
            static const char* const kTitlesOf[] = {"Regular", "Shredder", "Rookie", "Fresh Tracks", "Ripper",
                                                    "Century"};
            static const char* const kFramesOf[] = {"powder", "ice", "plain", "plain", "aurora", "powder"};
            int k = fake >= 0 ? fake : seed % kNumFakes;
            snprintf(p->title, sizeof p->title, "%s", kTitlesOf[k]);
            snprintf(p->frame, sizeof p->frame, "%s", kFramesOf[k]);
            p->banner = k;                  // round R5A: the slot colours' banners
            FakeRank(kFakeRanks[k][0], p->level, &p->ranks[0]);
            FakeRank(kFakeRanks[k][1], p->level, &p->ranks[1]);
            p->hidden = profiles == 1 || (profiles == 0 && fake != 1);
        }
        int recs = you ? 5 : 2 + (fake >= 0 ? fake : seed) % 3;
        static const struct {
            const char* board;
            int rank, entries, value;
            bool time;
        } kTop[] = {{"slopestyle-ass1", 1, 12, 48250, false}, {"bigair-aba1", 1, 1, 31800, false},
                    {"race-ara1", 3, 34, 118000, true},      {"superpipe-bhp1", 9, 9, 22400, false},
                    {"race-bra2", 27, 41, 131500, true}};
        for (int i = 0; i < recs; i++) {
            PcHubProfileRecord& r = p->records[p->recordCount++];
            snprintf(r.board, sizeof r.board, "%s", kTop[i].board);
            r.rank = kTop[i].rank + (you ? 0 : 1), r.entries = kTop[i].entries + 1, r.value = kTop[i].value;
            r.time = kTop[i].time;
        }
        p->recordsTotal = recs + (you ? 1 : 0);
        if (p->hidden && !you)
            return 0;                       // the totals, courses and matches stay private
        p->statsKnown = true;
        int s = you ? 0 : fake >= 0 ? fake + 1 : seed;
        p->races = 142 - 17 * (s % 5), p->heats = p->races + 26, p->finished = p->races - 11;
        p->wins = 22 + s % 7, p->podiums = 61 - s % 9, p->rideMinutes = 1290 - 40 * (s % 6);
        p->freeRideMinutes = 240, p->courses = 10;
        snprintf(p->favourite, sizeof p->favourite, "Snow Jam (race)");
        for (int i = 0; i < 10; i++) {
            PcHubProfileCourse& c = p->courseList[p->courseCount++];
            snprintf(c.title, sizeof c.title, "%s", kCourses[i]);
            snprintf(c.event, sizeof c.event, "%s", kEvents[i]);
            c.location = kLocations[i], c.pack = -1;
            c.races = 31 - 3 * i + (i * 7 + s) % 5, c.finished = c.races - 1, c.wins = (c.races * (s + 3)) % 9;
            c.podiums = c.wins + 3, c.minutes = 40 + (i * 37 + s * 11) % 90;
            bool time = !strcmp(kEvents[i], "race");
            c.best = time ? 112000 + 2300 * i : 21000 + 3100 * i, c.bestTime = time;
            c.bestRank = 1 + (i * 5 + s) % 14, c.bestEntries = 15 + i;
        }
        for (int i = 0; i < 10; i++) {
            PcHubProfileMatch& m = p->matches[p->matchCount++];
            int ci = (i * 3) % 10;
            snprintf(m.title, sizeof m.title, "%s", kCourses[ci]);
            snprintf(m.event, sizeof m.event, "%s", kEvents[ci]);
            snprintf(m.format, sizeof m.format, "%s", strcmp(kEvents[ci], "race") ? (i % 2 ? "showoff" : "jam") : "");
            snprintf(m.at, sizeof m.at, "2026-12-%02d", 16 - i / 3);
            m.ranked = i % 3 != 2;          // (round URC: rated on the event's rating; the third: solo, unrated)
            m.ladder = m.format[0] ? kPcHubLadderFreestyle : kPcHubLadderRace;
            m.place = 1 + (i * 2 + s) % 6, m.humans = 2 + i % 5, m.riders = 6;
            bool time = !strcmp(kEvents[ci], "race");
            m.value = time ? 118000 + 1700 * i : 30000 + 900 * i, m.time = time;
            m.rpChange = m.rpPlace = m.rpCatchUp = kPcHubNoChange;
            if (m.ranked && i > 0) {
                m.rpPlace = m.place <= 2 ? 14 : m.place <= 4 ? 2 : -12;
                m.rpCatchUp = 6 - i % 4;
                m.rpChange = m.rpPlace + m.rpCatchUp;
            }
            m.xp = you ? 180 + 31 * (i % 5) : -1;
        }
        return 0;
    }

    // ---- round S3: friends, parties and invites (social[:KIND]) ----

    /** Fake rider @p fake's index by name, or -1. */
    static int FakeOf(const char* name)
    {
        for (int i = 0; i < kNumFakes; i++)
            if (!strcasecmp(kFakes[i].name, name))
                return i;
        return -1;
    }
    PcHubFriend* friendOf(const char* name)
    {
        for (int i = 0; i < soc->friendCount; i++)
            if (!strcasecmp(soc->friends[i].name, name))
                return &soc->friends[i];
        return 0;
    }
    /** A friend @p name (level @p level) in presence @p state. @return it */
    PcHubFriend& addFriend(const char* name, int level, int state)
    {
        PcHubFriend& f = soc->friends[soc->friendCount < kPcHubFriendsMax ? soc->friendCount++ : 0];
        memset(&f, 0, sizeof f);
        snprintf(f.name, sizeof f.name, "%s", name);
        f.level = level;
        snprintf(f.since, sizeof f.since, "2026-12-%02d", 1 + soc->friendCount % 15);
        f.presence.state = state;
        return f;
    }
    /** Presence: a lobby (@p course, @p event, riders of 6), joinable or with @p why. */
    static void InLobby(PcHubFriend& f, const char* course, const char* event, int riders, const char* why)
    {
        f.presence.state = kPcHubPresLobby;
        snprintf(f.presence.course, sizeof f.presence.course, "%s", course);
        snprintf(f.presence.event, sizeof f.presence.event, "%s", event);
        f.presence.riders = riders, f.presence.of = 6;
        f.presence.joinable = !why;
        snprintf(f.presence.why, sizeof f.presence.why, "%s", why ? why : "");
    }
    void addRequest(PcHubRequestRow* rows, int* count, int max, const char* name, int lvl)
    {
        if (*count >= max)
            return;
        PcHubRequestRow& r = rows[(*count)++];
        memset(&r, 0, sizeof r);
        snprintf(r.name, sizeof r.name, "%s", name);
        r.level = lvl;
        snprintf(r.at, sizeof r.at, "2026-12-16");
    }
    void addInvite(int fake, bool lobbyInvite)
    {
        if (soc->inviteCount >= kPcHubInvitesMax)
            return;
        memmove(&soc->invites[1], &soc->invites[0], sizeof soc->invites[0] * soc->inviteCount);   // newest first
        soc->inviteCount++;
        PcHubInvite& v = soc->invites[0];
        memset(&v, 0, sizeof v);
        snprintf(v.id, sizeof v.id, "INV%03d", ++codeSeed % 1000);
        v.kind = lobbyInvite ? kPcHubInviteLobby : kPcHubInviteParty;
        snprintf(v.from, sizeof v.from, "%s", kFakes[fake].name);
        v.expiresInMs = 60000;
        v.expiresAt = PcHubNowMs() + 60000u;
        v.riders = lobbyInvite ? 3 : 1;
        if (lobbyInvite) {
            snprintf(v.event, sizeof v.event, "race");
            snprintf(v.course, sizeof v.course, "Snow Jam");
        }
        pushSocial = true;
    }
    void dropInvite(int i)
    {
        memmove(&soc->invites[i], &soc->invites[i + 1], sizeof soc->invites[0] * (soc->inviteCount - i - 1));
        soc->inviteCount--;
    }
    /** The made-up snapshot and party of social:KIND, and the timed request and invite (the default). */
    void socialStart()
    {
        memset(soc, 0, sizeof *soc);
        memset(party, 0, sizeof *party);
        soc->known = party->known = true;
        soc->partyOpen = true;
        soc->limitFriends = kPcHubFriendsMax, soc->limitOut = kPcHubRequestsOutMax;
        if (social != kSocEmpty) {
            InLobby(addFriend("kaori_s", 12, kPcHubPresLobby), "Snow Jam", "race", 3, 0);
            PcHubFriend& s = addFriend("snowcat", 27, kPcHubPresRacing);
            snprintf(s.presence.course, sizeof s.presence.course, "Metro City");
            snprintf(s.presence.event, sizeof s.presence.event, "race");
            s.presence.riders = 4, s.presence.of = 6;
            snprintf(s.presence.why, sizeof s.presence.why, "Their event is under way.");
            PcHubFriend& m = addFriend("moby_fan", 7, kPcHubPresSearching);
            snprintf(m.presence.event, sizeof m.presence.event, "race");
            addFriend("griffster", 41, kPcHubPresHub);
            addFriend("jmac", 6, kPcHubPresOffline);
        }
        if (social == kSocFull) {
            static const char* const kMore[] = {"Zephyr", "Kestrel", "Nimbus", "Glacier", "Corvid", "Tundra",
                                                "Vapor", "Sable", "Fjord", "Quartz", "Lumen", "Cinder", "Brisk",
                                                "Halcyon", "Ember", "Drift", "Talon", "Aurora", "Basalt", "Cirrus",
                                                "Dune", "Echo", "Flint", "Gale", "Haze", "Iris", "Juniper", "Kite",
                                                "Lynx", "Moss", "Nova", "Onyx", "Pike", "Quill", "Raven"};
            for (unsigned i = 0; i < sizeof kMore / sizeof kMore[0]; i++) {
                PcHubFriend& f = addFriend(kMore[i], 3 + (int)i * 7 % 90, i % 4 == 0 ? kPcHubPresHub
                                           : i % 4 == 1 ? kPcHubPresOffline : i % 4 == 2 ? kPcHubPresRacing
                                           : kPcHubPresLobby);
                if (f.presence.state == kPcHubPresLobby)
                    InLobby(f, "Peak 3 Elysium Alps", "slopestyle", 6, "Their lobby is full.");
                else if (f.presence.state == kPcHubPresRacing)
                    snprintf(f.presence.course, sizeof f.presence.course, "Ruthless Ridge"),
                        snprintf(f.presence.event, sizeof f.presence.event, "race"),
                        snprintf(f.presence.why, sizeof f.presence.why, "Their event is under way.");
            }
            addRequest(soc->in, &soc->inCount, kPcHubRequestsInMax, "allegra22", 18);
            addRequest(soc->in, &soc->inCount, kPcHubRequestsInMax, "Yarrow", 33);
            addRequest(soc->out, &soc->outCount, kPcHubRequestsOutMax, "Thistle", 0);
            addRequest(soc->out, &soc->outCount, kPcHubRequestsOutMax, "Umber", 0);
            PcHubBlockedRow& b = soc->blocked[soc->blockedCount++];
            snprintf(b.name, sizeof b.name, "Slate");
            snprintf(b.at, sizeof b.at, "2026-12-10");
        }
        socialTimers = true;                    // (the invites and the timed ones at the first pump: its clock)
        if (social == kSocLead || social == kSocMember || social == kSocSix)
            partyOf(social == kSocMember ? 0 : -1, social == kSocSix ? 6 : 2);
        pushSocial = pushParty = true;
    }
    /** The made-up invites and timers of social:KIND, at the first pump (the hub's clock). */
    void socialTimed()
    {
        socialTimers = false;
        if (social == kSocFull || social == kSocInvite) {
            addInvite(4, true);                 // griffster's lobby, then kaori_s's party (newest first)
            addInvite(0, false);
        }
        if (social == kSocOn) {
            at(3000, kActFriendRequest, 5);     // allegra22
            at(6000, kActInvite, 0);            // kaori_s's party
        }
    }
    /** A party of @p n: fake rider @p leader leads (-1: you), you and the fake riders from kaori_s on. */
    void partyOf(int leader, int n)
    {
        memset(party, 0, sizeof *party);
        party->known = party->in = true;
        party->open = soc->partyOpen;
        party->state = kPcHubPresHub;
        PcHubRiders mine = PcHubGetRiders();
        for (int i = 0; i < n && i < kPcHubSlots; i++) {
            PcHubPartyMember& m = party->members[party->count++];
            int fake = leader >= 0 ? (i == 0 ? leader : i - 1) : i - 1;
            bool you = leader >= 0 ? i == 1 : i == 0;
            if (you) {
                snprintf(m.name, sizeof m.name, "%s", kYouName);
                m.level = level, m.riders = mine, m.you = true;
            } else {
                PcHubMember x = Member(fake);
                snprintf(m.name, sizeof m.name, "%s", x.name);
                m.level = x.level, m.riders = x.riders;
            }
            m.leader = i == 0;
            if (!you && i == 3)
                snprintf(m.busy, sizeof m.busy, "customizing");
            if (!you && i == 4)
                m.away = true;
            PcHubFriend* f = friendOf(m.name);
            if (f)
                f->inParty = true;
        }
        snprintf(party->leader, sizeof party->leader, "%s", party->members[0].name);
        pushParty = pushSocial = true;
    }
    void partyEnd(const char* reason)
    {
        for (int i = 0; i < soc->friendCount; i++)
            soc->friends[i].inParty = false;
        memset(party, 0, sizeof *party);
        party->known = true;
        snprintf(party->reason, sizeof party->reason, "%s", reason);
        pushParty = pushSocial = true;
    }
    bool partyLeaderYou() const
    {
        return party->in && party->count >= 2 && party->members[0].you;
    }
    /** A social call's answer (SOCIAL.md 7.2's refusals in words where the Fake has them). */
    void socialSend(const PcHubRequest& r)
    {
        int err = 0;
        const char* why = 0;
        PcHubFriend* f = friendOf(r.name);
        switch (r.kind) {
        case kPcHubReqFriends: pushSocial = true; break;
        case kPcHubReqParty: pushParty = true; break;
        case kPcHubReqRecent: at(300, kActRecent, 0, &r); return;
        case kPcHubReqFriendAdd: {
            bool waiting = false;
            for (int i = 0; i < soc->inCount; i++)
                waiting = waiting || !strcasecmp(soc->in[i].name, r.name);
            if (f)
                err = kPcHubNotAllowed, why = "You're already friends.";
            else if (waiting)
                return socialSend(Retyped(r, kPcHubReqFriendAccept));
            else if (soc->outCount >= kPcHubRequestsOutMax)
                err = kPcHubNotAllowed, why = "Ten requests are waiting: cancel one first.";
            else if (!strcasecmp(r.name, "nobody_home"))
                err = kPcHubLobbyNotFound, why = "No rider by that name.";
            else
                addRequest(soc->out, &soc->outCount, kPcHubRequestsOutMax, r.name, 0);
            break;
        }
        case kPcHubReqFriendAccept:
        case kPcHubReqFriendDecline:
        case kPcHubReqFriendCancel: {
            PcHubRequestRow* rows = r.kind == kPcHubReqFriendCancel ? soc->out : soc->in;
            int* count = r.kind == kPcHubReqFriendCancel ? &soc->outCount : &soc->inCount;
            int k = -1;
            for (int i = 0; i < *count; i++)
                if (!strcasecmp(rows[i].name, r.name))
                    k = i;
            if (k < 0) {
                err = kPcHubNotAllowed, why = "That request is gone.";
                break;
            }
            if (r.kind == kPcHubReqFriendAccept)
                addFriend(rows[k].name, rows[k].level, kPcHubPresHub);
            memmove(&rows[k], &rows[k + 1], sizeof rows[0] * (*count - k - 1));
            (*count)--;
            break;
        }
        case kPcHubReqFriendRemove:
            if (f) {
                int k = (int)(f - soc->friends);
                memmove(f, f + 1, sizeof *f * (soc->friendCount - k - 1));
                soc->friendCount--;
            }
            break;
        case kPcHubReqBlock: {
            if (f) {
                int k = (int)(f - soc->friends);
                memmove(f, f + 1, sizeof *f * (soc->friendCount - k - 1));
                soc->friendCount--;
            }
            PcHubBlockedRow& b = soc->blocked[soc->blockedCount < kPcHubBlockedMax ? soc->blockedCount++ : 0];
            snprintf(b.name, sizeof b.name, "%s", r.name);
            snprintf(b.at, sizeof b.at, "2026-12-16");
            break;
        }
        case kPcHubReqUnblock:
            for (int i = 0; i < soc->blockedCount; i++)
                if (!strcasecmp(soc->blocked[i].name, r.name)) {
                    memmove(&soc->blocked[i], &soc->blocked[i + 1],
                            sizeof soc->blocked[0] * (soc->blockedCount - i - 1));
                    soc->blockedCount--;
                    break;
                }
            break;
        case kPcHubReqSocialPrefs:
            if (r.prefs[0] >= 0)
                soc->requestsFrom = r.prefs[0];
            if (r.prefs[1] >= 0)
                soc->appearOffline = r.prefs[1] != 0;
            if (r.prefs[2] >= 0)
                soc->partyOpen = party->open = r.prefs[2] != 0, pushParty = true;
            break;
        case kPcHubReqPartyInvite:
            if (!f || f->presence.state == kPcHubPresOffline)
                err = kPcHubNotAllowed, why = "Invite friends who are online.";
            else if (party->in && party->count >= kPcHubSlots)
                err = kPcHubLobbyFull, why = "The party is full.";
            else if (party->in && party->count >= 2 && !partyLeaderYou())
                err = kPcHubPartyRefused, why = "Your party leader invites.";
            else {
                f->invited = true;
                if (FakeOf(r.name) >= 0)
                    at(3000, kActPartyJoin, FakeOf(r.name));
            }
            break;
        case kPcHubReqLobbyInvite:
            if (lobby.state == kPcHubLobbyNone)
                err = kPcHubNotAllowed, why = "You're not in a lobby.";
            else if (!f || f->presence.state == kPcHubPresOffline)
                err = kPcHubNotAllowed, why = "Invite friends who are online.";
            else {
                f->invited = true;
                if (FakeOf(r.name) >= 0)
                    at(3000, kActMemberJoin, FakeOf(r.name));
            }
            break;
        case kPcHubReqInviteAccept:
        case kPcHubReqInviteDecline: {
            int k = -1;
            for (int i = 0; i < soc->inviteCount; i++)
                if (!strcmp(soc->invites[i].id, r.invite))
                    k = i;
            if (k < 0 || PcHubInviteLeftS(soc->invites[k]) <= 0) {
                err = kPcHubGone, why = "That invite has expired.";
                if (k >= 0)
                    dropInvite(k);
                break;
            }
            PcHubInvite v = soc->invites[k];
            dropInvite(k);
            if (r.kind == kPcHubReqInviteDecline)
                break;
            if (v.kind == kPcHubInviteLobby) {
                PcHubRequest j = Retyped(r, kPcHubReqLobbyJoin);
                snprintf(j.code, sizeof j.code, "FRND01");
                send(j);
                break;
            }
            partyOf(FakeOf(v.from) >= 0 ? FakeOf(v.from) : 0, 2);
            snprintf(party->reason, sizeof party->reason, "You joined %s's party", v.from);
            if (social == kSocOn)
                at(4000, kActLeaderQuick, 0);
            break;
        }
        case kPcHubReqFriendJoin:
            if (!f || !f->presence.joinable) {
                err = kPcHubNotAllowed, why = f && f->presence.why[0] ? f->presence.why : "Not open to join.";
            } else if (f->presence.state == kPcHubPresLobby) {
                PcHubRequest j = Retyped(r, kPcHubReqLobbyJoin);
                snprintf(j.code, sizeof j.code, "FRND02");
                send(j);
                return;
            } else {
                partyOf(FakeOf(r.name) >= 0 ? FakeOf(r.name) : 0, 2);
                snprintf(party->reason, sizeof party->reason, "You joined %s's party", r.name);
            }
            break;
        case kPcHubReqPartyLeave:
            if (!party->in)
                err = kPcHubNotAllowed, why = "You're not in a party.";
            else
                partyEnd("You left the party");
            drop(kActLeaderQuick);
            break;
        case kPcHubReqPartyKick:
        case kPcHubReqPartyPromote: {
            int k = -1;
            for (int i = 0; i < party->count; i++)
                if (!strcasecmp(party->members[i].name, r.name) && !party->members[i].you)
                    k = i;
            if (!partyLeaderYou() || k < 0) {
                err = kPcHubPartyRefused, why = "Only your party's leader can do that.";
                break;
            }
            char line[kPcHubTextMax];
            if (r.kind == kPcHubReqPartyKick) {
                PcHubFriend* g = friendOf(party->members[k].name);
                if (g)
                    g->inParty = false;
                snprintf(line, sizeof line, "%s left the party", party->members[k].name);
                memmove(&party->members[k], &party->members[k + 1], sizeof party->members[0] * (party->count - k - 1));
                party->count--;
                if (party->count < 2) {
                    partyEnd("The party ended");
                    break;
                }
            } else {
                PcHubPartyMember lead = party->members[k];
                party->members[k] = party->members[0];
                party->members[0] = lead;
                for (int i = 0; i < party->count; i++)
                    party->members[i].leader = i == 0;
                snprintf(party->leader, sizeof party->leader, "%s", lead.name);
                snprintf(line, sizeof line, "%s leads the party now", lead.name);
            }
            snprintf(party->reason, sizeof party->reason, "%s", line);
            pushParty = pushSocial = true;
            break;
        }
        case kPcHubReqBusy:
            break;
        default:
            err = kPcHubNotAllowed;
            break;
        }
        if (!err)
            pushSocial = true;
        HostLog("hub", "fake: social call %d %s%s%s: %s", r.kind, r.name, r.invite[0] ? " " : "", r.invite,
                err ? (why ? why : PcHubErrorText(err)) : "done");
        at(200, kActReply, 0, &r, err);
        if (why)
            snprintf(actions[numActions - 1].text, sizeof actions[numActions - 1].text, "%s", why);
    }
    static PcHubRequest Retyped(const PcHubRequest& r, int kind)
    {
        PcHubRequest x = r;
        x.kind = kind;
        return x;
    }
    /** Recent riders: the fake riders who aren't your friends, and a few friends (made up). */
    void recent(PcHubSink& out)
    {
        PcHubRecent rr;
        memset(&rr, 0, sizeof rr);
        rr.known = true;
        for (int i = 0; i < kNumFakes && rr.count < kPcHubRecentMax; i++) {
            PcHubRecentRow& x = rr.rows[rr.count++];
            snprintf(x.name, sizeof x.name, "%s", kFakes[i].name);
            x.level = kFakes[i].level;
            snprintf(x.lastRaced, sizeof x.lastRaced, "2026-12-%02d", 16 - i);
            snprintf(x.course, sizeof x.course, "%s", i % 2 ? "Metro City" : "Snow Jam");
            x.isFriend = friendOf(x.name) != 0;
            for (int k = 0; k < soc->outCount; k++)
                x.sent = x.sent || !strcasecmp(soc->out[k].name, x.name);
            for (int k = 0; k < soc->inCount; k++)
                x.wantsYou = x.wantsYou || !strcasecmp(soc->in[k].name, x.name);
            for (int k = 0; k < soc->blockedCount; k++)
                x.blocked = x.blocked || !strcasecmp(soc->blocked[k].name, x.name);
        }
        out.recent(rr);
    }

    // ---- requests ----
    virtual void send(const PcHubRequest& r)
    {
        HostLog("hub", "fake: request %d kind %d", r.id, r.kind);
        if (r.kind >= kPcHubReqFriends && r.kind <= kPcHubReqBusy) {   // round S3
            if (!social)
                at(100, kActReply, 0, &r, kPcHubSocialOff);
            else
                socialSend(r);
            return;
        }
        if (r.kind == kPcHubReqQueue && social && party->in && party->count >= 2 && !partyLeaderYou()) {
            at(200, kActReply, 0, &r, kPcHubPartyRefused);      // round S3: the leader starts the search
            snprintf(actions[numActions - 1].text, sizeof actions[numActions - 1].text,
                     "Your party leader starts the search.");
            return;
        }
        if (r.kind == kPcHubReqQueue && r.search) {    // round MM: several picks at once
            searchPicks(r);
            return;
        }
        switch (r.kind) {
        case kPcHubReqStatus:
            at(300, kActStatus, 0, &r);
            break;
        case kPcHubReqMe:
            at(200, kActMe, 0, &r, error == kPcHubSignedOut || error == kPcHubBanned ? error : 0);
            break;
        case kPcHubReqRiders:
            at(100, kActReply, 0, &r);
            break;
        case kPcHubReqQueue:
            if (r.ranked) {                 // round R3: a ranked search (RANKED.md 4.1)
                if (social && partyLeaderYou()) {   // round S3: a party's ranked search (SOCIAL.md 4.6)
                    const char* no = r.ranked - 1 == kPcHubLadderFreestyle ? "Ranked Showoff is solo."
                                     : party->count > 2 ? "Ranked Race takes duos." : 0;
                    if (no) {
                        at(200, kActReply, 0, &r, kPcHubPartyRefused);
                        snprintf(actions[numActions - 1].text, sizeof actions[numActions - 1].text, "%s", no);
                        break;
                    }
                    PcHubRequest duo = r;   // a party of 2: a duo (the partner from the party)
                    snprintf(duo.name, sizeof duo.name, "%s", party->members[1].name);
                    rankedSearch(duo);
                    break;
                }
                rankedSearch(r);
                break;
            }
            if (error == kPcHubDataMismatch || error == kPcHubMaintenance || queue.state != kPcHubQueueIdle) {
                at(300, kActReply, 0, &r, queue.state != kPcHubQueueIdle ? kPcHubNotAllowed : error);
                break;
            }
            memset(&queue, 0, sizeof queue);
            queue.state = kPcHubQueueSearching;
            queue.ticket = ++ticket;
            queue.needed = kPcHubSlots;
            queue.members[0] = You(r.riders);
            queue.members[0].order = 2;     // the first rider found was waiting before you (order 1)
            queue.count = queue.found = 1;
            for (int i = 1; social && partyLeaderYou() && i < party->count; i++) {     // round S3: your party
                queue.members[queue.count] = Member(FakeOf(party->members[i].name) < 0 ? 0
                                                    : FakeOf(party->members[i].name));
                queue.members[queue.count++].order = 2 + i;
            }
            queue.found = queue.count;
            if (social && partyLeaderYou())
                party->state = kPcHubPresSearching, pushParty = true;
            queue.aiFillInMs = fillAi ? fillAiMs : 60000;
            queueStart = now;
            at(200, kActReply, 0, &r);
            at(0, kActQueueTick, 0);
            if (fillAi)
                at(fillAiMs, kActAiFill, 0);
            break;
        case kPcHubReqQueueCancel:
            drop(kActQueueTick), drop(kActAiFill), drop(kActMatch), drop(kActRaceReady);
            if (match.ballot.known && !match.ballot.decided)     // round TV2: it leaves the vote too
                dropTvTimers(), memset(&match, 0, sizeof match);
            memset(&queue, 0, sizeof queue);
            at(150, kActReply, 0, &r);
            pushQueue = true;
            break;
        case kPcHubReqLobbyCreate:
            if (error == kPcHubDataMismatch || error == kPcHubMaintenance || lobby.state != kPcHubLobbyNone) {
                at(300, kActReply, 0, &r, lobby.state != kPcHubLobbyNone ? kPcHubNotAllowed : error);
                break;
            }
            memset(&lobby, 0, sizeof lobby);
            lobby.state = kPcHubLobbyOpen;
            lobby.id = ++lobbyId;
            newCode(lobby.code);
            lobby.settings = r.settings;
            lobby.members[0] = You(r.riders);
            lobby.members[0].host = true;
            lobby.members[0].ready = true;  // round LU (fork issue #74): the host is always ready, first
            lobby.members[0].order = readyCounter = 1;
            lobby.count = 1;
            lobby.spectatorPlaces = spect ? (int)kPcHubSpectatorsMax : 0;   // round SV2
            at(300, kActReply, 0, &r);
            pushLobby = true;
            at(2000, kActMemberJoin, 0);
            at(4000, kActMemberJoin, 1);
            if (spect)
                at(3000, kActSpectatorJoin, 0), at(5000, kActSpectatorJoin, 1);
            at(6000, kActMemberReady, Member(1).id);
            at(9000, kActMemberReady, Member(0).id);
            if (leaver)
                at(12000, kActMemberLeave, Member(0).id);
            if (gone)
                at(10000, kActGone, gone);
            break;
        case kPcHubReqLobbyJoin:
            if (error == kPcHubDataMismatch || error == kPcHubLobbyFull || error == kPcHubLobbyNotFound ||
                lobby.state != kPcHubLobbyNone) {
                at(400, kActReply, 0, &r, lobby.state != kPcHubLobbyNone ? kPcHubNotAllowed : error);
                break;
            }
            memset(&lobby, 0, sizeof lobby);
            lobby.state = kPcHubLobbyOpen;
            lobby.id = ++lobbyId;
            snprintf(lobby.code, sizeof lobby.code, "%s", r.code);
            memset(&lobby.settings, 0, sizeof lobby.settings);
            lobby.settings.track.pack = -1;
            snprintf(lobby.settings.track.title, sizeof lobby.settings.track.title, "Snow Jam");
            lobby.members[0] = Member(1);   // snowcat hosts, ready
            lobby.members[0].host = true;
            lobby.members[0].ready = true;
            lobby.members[0].order = readyCounter = 1;
            lobby.members[1] = Member(0);   // kaori_s, not ready yet
            lobby.members[2] = You(r.riders);
            lobby.count = 3;
            if (spect)
                joinSpectated(r);           // round SV2
            at(400, kActReply, 0, &r);
            pushLobby = true;
            at(5000, kActMemberReady, Member(0).id);
            if (gone)
                at(10000, kActGone, gone);
            break;
        case kPcHubReqLobbyLeave:
            dropLobbyTimers();
            drop(kActMatch), drop(kActRaceReady);
            memset(&lobby, 0, sizeof lobby);
            at(150, kActReply, 0, &r);
            break;
        case kPcHubReqLobbyReady: {
            PcHubMember* you = lobbyMember(kYouId);
            if (!you || lobby.state != kPcHubLobbyOpen) {
                at(150, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            if (!you->host) {               // round LU: the host stays ready
                you->ready = r.flag != 0;
                you->order = you->ready ? ++readyCounter : 0;
            }
            at(150, kActReply, 0, &r);
            pushLobby = true;
            if (!you->host && allReady())
                at(3000, kActHostStart, 0);
            break;
        }
        case kPcHubReqLobbySettings: {
            PcHubMember* you = lobbyMember(kYouId);
            if (!you || !you->host || error == kPcHubNotAllowed) {
                at(150, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            if (r.settings.rules.format == kPcHubFormatShowoff && lobby.count > kPcHubShowoffRiders) {
                at(150, kActReply, 0, &r, kPcHubNotAllowed);    // round OL1b: Showoff is a 1v1
                break;
            }
            lobby.settings = r.settings;
            at(150, kActReply, 0, &r);
            pushLobby = true;
            break;
        }
        case kPcHubReqLobbyEnd:                 // round OL1b: the Fake runs no races to end
            at(150, kActReply, 0, &r, kPcHubNotAllowed);
            break;
        case kPcHubReqLobbySpectate: {      // round SV2: yourself, or the host's move of a member
            PcHubMember* you = lobbyMember(kYouId) ? lobbyMember(kYouId) : lobbySpectator(kYouId);
            const char* no = !spect || lobby.matchmade ? "Spectating is for private lobbies."
                             : !you ? "No such member." : r.member > 0 && r.member != kYouId && !you->host
                             ? "Only the host can do that." : lobby.state != kPcHubLobbyOpen ? "The event is under way."
                             : switchPlace(r.member > 0 ? r.member : kYouId, r.flag != 0);
            at(150, kActReply, 0, &r, no ? kPcHubNotAllowed : 0);
            if (no)
                snprintf(actions[numActions - 1].text, sizeof actions[numActions - 1].text, "%s", no);
            pushLobby = !no;
            break;
        }
        case kPcHubReqLobbyKick: {
            PcHubMember* you = lobbyMember(kYouId);
            if (!you || !you->host || r.member == kYouId || !lobbyMember(r.member)) {
                at(150, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            removeMember(r.member);
            at(150, kActReply, 0, &r);
            pushLobby = true;
            break;
        }
        case kPcHubReqLobbyStart: {
            PcHubMember* you = lobbyMember(kYouId);
            if (!you || !you->host || !allReady() || lobby.state != kPcHubLobbyOpen || error == kPcHubNotAllowed) {
                at(200, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            at(200, kActReply, 0, &r);
            startLobbyRace();
            break;
        }
        case kPcHubReqRejoin:
            at(100, kActReply, 0, &r, kPcHubNotAllowed);    // round H3: the Fake runs no races to rejoin
            break;
        case kPcHubReqProfile:                              // round R3: the made-up profiles
            at(recordsSlow ? 3000 : 250, kActProfile, 0, &r, error == kPcHubUnreachable ? error : 0);
            break;
        case kPcHubReqProfilePrefs:
            if (r.flag >= 0)
                prefHidden = r.flag != 0;
            if (r.rewardKind >= 0)              // round ACGAME
                snprintf(worn.id[r.rewardKind], sizeof worn.id[0], "%s", r.rewardId);
            at(150, kActReply, 0, &r);
            break;
        case kPcHubReqAchSeen:                              // round ACGAME
            at(100, kActReply, 0, &r);
            break;
        case kPcHubReqQueueUnranked:                        // round R3: the unranked offer taken: Quick Match's
            if (!queue.ranked || !queue.unrankedOffer) {
                at(100, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            at(100, kActReply, 0, &r);
            queue.ranked = false;
            queue.count = 2;
            queue.members[1] = Member(0);
            queueMatch();
            break;
        case kPcHubReqRecords:                              // round LB3: the made-up records
        case kPcHubReqBoard:
        case kPcHubReqBests:
            at(recordsSlow ? 3000 : 250, kActRecords, 0, &r);
            break;
        case kPcHubReqVote:
            if (!voteState.open) {
                at(100, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            at(100, kActReply, 0, &r);
            if (r.flag && !voteState.mine)
                voteYes(kYouId);
            break;
        case kPcHubReqMatchVote:                            // round TV2 (HUB.md 63.3)
            if (!match.ballot.known || match.ballot.decided || r.race != match.id) {
                at(100, kActReply, 0, &r, kPcHubNotAllowed);
                snprintf(actions[numActions - 1].text, sizeof actions[numActions - 1].text, "The vote is closed.");
                break;
            }
            at(100, kActTvVote, kYouId, &r, r.flag);
            break;
        case kPcHubReqMatchLeave:
            if (!match.ballot.known || match.ballot.decided) {
                at(100, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            dropTvTimers();
            drop(kActMatch), drop(kActRaceReady);
            memset(&match, 0, sizeof match);
            memset(&queue, 0, sizeof queue);
            if (lobby.matchmade)                            // (out of its match lobby too, with no event)
                memset(&lobby, 0, sizeof lobby);
            pushQueue = true;
            at(100, kActReply, 0, &r);
            break;
        case kPcHubReqLobbyBack: {                          // round TV2 (HUB.md 63.4)
            PcHubMember* you = lobbyMember(kYouId);
            if (!lobby.matchmade || !you || lobby.state != kPcHubLobbyOpen) {
                at(100, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            bool going = you->where == kPcHubWhereBack || you->where == kPcHubWhereAgain;
            if (r.flag && (going || you->where == kPcHubWhereResults))
                you->where = kPcHubWhereWatching;           // round ML: watching the replay (a Go again cleared)
            else if (!r.flag && (you->where == kPcHubWhereResults || you->where == kPcHubWhereWatching))
                you->where = kPcHubWhereBack;
            if (you->where == kPcHubWhereBack)
                tvTimer();
            pushLobby = true;
            at(100, kActReply, 0, &r);
            break;
        }
        case kPcHubReqLobbyAgain: {
            PcHubMember* you = lobbyMember(kYouId);
            if (!lobby.matchmade || !you || lobby.state != kPcHubLobbyOpen) {
                at(100, kActReply, 0, &r, kPcHubNotAllowed);
                break;
            }
            if (!r.flag) {                                  // Leave: out, to the Play tab
                dropTvTimers();
                memset(&lobby, 0, sizeof lobby);
                at(100, kActTvLeft, 0, &r);
                break;
            }
            you->where = kPcHubWhereAgain;
            tvTimer();
            pushLobby = true;
            at(100, kActReply, 0, &r);
            int present = 0;
            for (int i = 0; i < lobby.count; i++)
                present += lobby.members[i].where != kPcHubWhereLeft;
            const int least = 2;                            // (round MF: two humans, a Race too)
            at(present < least ? 1000 : 3000, kActTvNext, present < least ? 1 : 0);
            break;
        }
        case kPcHubReqTracks:                               // round TO: no Track Packs on the made-up hub
            at(100, kActReply, 0, &r);
            break;
        case kPcHubReqReplay:                               // round RP3: the made-up replays
        case kPcHubReqReplaySave:
        case kPcHubReqReplays:
        case kPcHubReqReplayLog:
            replaySend(r);
            break;
        default:
            at(100, kActReply, 0, &r, kPcHubNotAllowed);
            break;
        }
    }

    /**
     * Round MM (HUB.md 57): a search of several picks: the party's refusals, then the first pick runs as the one
     * search above (its counts, its match: the Fake's first match found is always the first pick's), the others shown
     * searching beside it (syncPicks). Round SP (HUB.md 68): the hub's party rule: the picks the party can't play
     * (Showoff; the ladders but a duo's Race) left out, refused only when nothing is left.
     */
    void searchPicks(const PcHubRequest& r)
    {
        PcHubQueuePick picks[kPcHubPicksMax];
        int n = PcHubPicksOf(r.queue, r.search == 2, picks, kPcHubPicksMax);
        const char* no = 0;
        if (social && party->in && party->count >= 2 && partyLeaderYou()) {
            int k = 0;
            bool race = false;
            for (int i = 0; i < n; i++) {
                race = race || (picks[i].ranked && picks[i].ladder == kPcHubLadderRace);
                if (picks[i].ranked ? picks[i].ladder == kPcHubLadderRace && party->count == 2
                                    : picks[i].format != kPcHubFormatShowoff)
                    picks[k++] = picks[i];
            }
            if (k < n)
                HostLog("hub", "fake: the party's search: %d of %d picks left out", n - k, n);
            if (n && !k)
                no = r.search != 2 ? "A party plays Showoff in a lobby." : race ? "Ranked Race takes duos."
                                                                                : "Ranked Showoff is solo.";
            n = no ? n : k;
        }
        if (!n || no) {
            at(200, kActReply, 0, &r, n ? kPcHubPartyRefused : kPcHubNotAllowed);
            snprintf(actions[numActions - 1].text, sizeof actions[numActions - 1].text, "%s", no ? no : "");
            return;
        }
        if (queue.state != kPcHubQueueIdle) {       // other picks: a new search (the hub's re-search)
            drop(kActQueueTick), drop(kActAiFill), drop(kActDuoLeft);
            memset(&queue, 0, sizeof queue);
        }
        PcHubRequest one = r;
        one.search = 0;
        one.ranked = picks[0].ranked ? 1 + picks[0].ladder : 0;
        one.queue.mode = picks[0].mode, one.queue.format = picks[0].format;
        send(one);
        if (queue.state == kPcHubQueueSearching) {
            queue.pickCount = n;
            memcpy(queue.picks, picks, sizeof picks[0] * n);
            syncPicks();
        }
    }

    /** Round MM: the picks' rows as the first pick's search stands (the others: one rider found, searching). */
    void syncPicks()
    {
        for (int i = 0; i < queue.pickCount; i++) {
            PcHubQueuePick& p = queue.picks[i];
            p.needed = p.ranked ? (p.ladder == kPcHubLadderFreestyle ? 2 : kPcHubSlots)
                                : p.format == kPcHubFormatShowoff ? 2 : kPcHubSlots;
            p.found = i ? 1 : queue.found;
            p.aiFillInMs = i ? -1 : queue.aiFillInMs;
            p.earlyStartInMs = i ? -1 : queue.earlyStartInMs;
            p.windowRp = i ? 240 : queue.windowRp;
            p.unrankedOffer = !i && queue.unrankedOffer;
        }
        queue.matchedKnown = queue.state == kPcHubQueueFound && queue.pickCount > 0;
        if (queue.matchedKnown)
            queue.matched = queue.picks[0];
    }

    /** Round R3: a ranked search (ranked:KIND's refusals; else counts, never names). */
    void rankedSearch(const PcHubRequest& r)
    {
        int ladder = r.ranked - 1;
        int err = 0;
        const char* why = 0;
        if (rankedScript & kRkOff)
            err = kPcHubRankedOff, why = "Ranked is off on this service.";
        else if (level < kPcHubRankedGate)
            err = kPcHubRankedLocked, why = "Ranked opens at level 5.";
        else if (cooldownUntil && (int)(cooldownUntil - now) > 0)
            err = kPcHubRankedCooldown, why = "You left a ranked match: ranked opens again soon.";
        else if ((rankedScript & kRkCooldown) && !cooldownUntil) {
            cooldownUntil = now + 280000;   // a 4:40 cooldown, as a left match leaves
            err = kPcHubRankedCooldown, why = "You left a ranked match: ranked opens again soon.";
        } else if (r.name[0] && (rankedScript & kRkPartner))
            err = kPcHubDuoRefused, why = "Your duo partner is below ranked's level.";
        else if (queue.state != kPcHubQueueIdle && !queue.ranked)
            drop(kActQueueTick), drop(kActAiFill);      // from Quick Match's search to the ranked one
        if (err) {
            HostLog("hub", "fake: ranked search refused: %s", why);
            at(200, kActReply, 0, &r, err);
            return;
        }
        rankedReq = r;
        memset(&queue, 0, sizeof queue);
        queue.state = kPcHubQueueSearching;
        queue.ticket = ++ticket;
        queue.ranked = true;
        queue.ladder = ladder;
        queue.needed = ladder == kPcHubLadderFreestyle ? 2 : kPcHubSlots;
        queue.found = r.name[0] ? 2 : 1;
        queue.duo = r.name[0] != 0;
        queue.windowRp = 240;
        queue.earlyStartInMs = -1;
        queue.aiFillInMs = ladder == kPcHubLadderFreestyle ? -1 : 60000;
        if (rankRp[ladder] >= 0)
            RankLabel(rankRp[ladder], queue.rankLabel, sizeof queue.rankLabel);
        else
            queue.rankPlayed = placement, queue.rankOf = 5;
        queueStart = now;
        at(200, kActReply, 0, &r);
        at(0, kActQueueTick, 0);
        if (queue.duo && (rankedScript & kRkDuoLeft))
            at(6000, kActDuoLeft, 0);
    }

    /** Round R3: a ranked search's second (RANKED.md 4.1): riders found, the window, the early start, the offer. */
    void rankedTick()
    {
        queue.elapsedMs = (int)(now - queueStart);
        int cap = (rankedScript & kRkOffer) ? 2 : queue.needed;
        if (queue.elapsedMs >= everyMs * queue.found && queue.found < cap) {
            queue.found++;
            HostLog("hub", "fake: ranked search: %d of %d found", queue.found, queue.needed);
        }
        queue.windowRp = queue.elapsedMs >= 20000 ? -1 : 240 + 120 * (queue.elapsedMs / 3000);
        if (queue.aiFillInMs >= 0)
            queue.aiFillInMs = 60000 - queue.elapsedMs > 0 ? 60000 - queue.elapsedMs : 0;
        queue.unrankedOffer = (rankedScript & kRkOffer) && queue.elapsedMs >= 6000;
        bool early = queue.ladder == kPcHubLadderRace && queue.found >= 3 && queue.elapsedMs >= 5000;
        if (early && queue.earlyStartInMs < 0)
            queue.earlyStartInMs = 15000;
        else if (queue.earlyStartInMs > 0)
            queue.earlyStartInMs = queue.earlyStartInMs > 1000 ? queue.earlyStartInMs - 1000 : 0;
        pushQueue = true;
        if (queue.found >= queue.needed || queue.earlyStartInMs == 0) {
            queue.count = 1;
            queue.members[0] = You(rankedReq.riders);
            for (int i = 1; i < queue.found && i < kPcHubSlots; i++)
                queue.members[queue.count++] = Member(i - 1);
            queueMatch();
        } else {
            at(1000, kActQueueTick, 0);
        }
    }

    // ---- round RP3: the replays (replays:KIND) ----

    int replayIndex(const char* code) const
    {
        for (int i = 0; i < kNumFakeReplays; i++)
            if (!strcmp(kFakeReplays[i].code, code))
                return i;
        return -1;
    }
    bool replayChanged(int i) const
    {
        return kFakeReplays[i].changedIn[0] || (i == 0 && (replays & kRpChanged));
    }
    bool replayReady(int i) const
    {
        return i != 0 || (!(replays & kRpPreparing) && (!replayReadyAt || now >= replayReadyAt));
    }
    void replayTrack(const FakeReplay& f, PcHubTrack* t) const
    {
        memset(t, 0, sizeof *t);
        t->pack = f.pack;
        t->location = f.location;
        t->type = f.type;
        if (f.pack >= 0) {
            snprintf(t->engine, sizeof t->engine, "%s", f.engine);
            snprintf(t->title, sizeof t->title, "%s", !strcmp(f.engine, "TRK_GARI") ? "Garibaldi" : f.engine);
        } else {
            snprintf(t->title, sizeof t->title, "%s", PcHubCourseTitle(*t));
        }
    }
    /** The saved count (replays:full: the cap's 20, the made-up ones past kFakeReplays). */
    int replaySavedCount() const
    {
        int n = 0;
        for (int i = 0; i < kNumFakeReplays; i++)
            n += replaySaved[i];
        return replays & kRpFull ? kPcHubReplaysMax : n;
    }
    void replaySend(const PcHubRequest& r)
    {
        unsigned int ms = replays & kRpSlow ? 3000 : 250;
        if (replays & kRpOff) {
            at(100, kActReply, 0, &r, kPcHubReplaysOff);
            return;
        }
        int i = replayIndex(r.replay);
        if (r.kind == kPcHubReqReplays) {
            at(ms, kActReplays, 0, &r, error == kPcHubUnreachable ? error : 0);
            return;
        }
        if (i < 0 || (replays & kRpGone)) {
            at(ms, kActReply, 0, &r, kPcHubReplayGone);
            return;
        }
        if (r.kind == kPcHubReqReplayLog) {
            at(ms, kActReplayLog, 0, &r, replayReady(i) ? 0 : kPcHubReplayNotReady);
            return;
        }
        if (r.kind == kPcHubReqReplaySave) {
            if (r.flag && !kFakeReplays[i].recent && !replaySaved[i]) {
                at(150, kActReply, 0, &r, kPcHubReplayNotRider);
                return;
            }
            if (r.flag && !replaySaved[i] && replaySavedCount() >= kPcHubReplaysMax) {
                at(150, kActReply, 0, &r, kPcHubReplaySaveLimit);
                return;
            }
            replaySaved[i] = r.flag != 0;
            HostLog("hub", "fake: replay %s %s", r.replay, r.flag ? "saved" : "unsaved");
            at(150, kActReplay, 0, &r);
            return;
        }
        at(ms, kActReplay, 0, &r);
    }
    /** Replay @p code's info into @p o. @return 0, or the error */
    int replayInfo(const char* code, PcHubReplay* o)
    {
        int i = replayIndex(code);
        if (i < 0)
            return kPcHubReplayGone;
        const FakeReplay& f = kFakeReplays[i];
        memset(o, 0, sizeof *o);
        o->known = true;
        snprintf(o->code, sizeof o->code, "%s", f.code);
        replayTrack(f, &o->track);
        if (f.pack >= 0)                // (a conversion no player has: the course check says so)
            snprintf(o->trackHash, sizeof o->trackHash, "%s",
                     "5f0c2a9e7b14d36e8a90c1f2b3d4e5f60718293a4b5c6d7e8f90a1b2c3d4e5f6");
        snprintf(o->event, sizeof o->event, "%s", f.event);
        snprintf(o->eventName, sizeof o->eventName, "%s", f.eventName);
        o->format = f.format;
        o->heats = f.heats;
        snprintf(o->at, sizeof o->at, "%s", f.at);
        o->time = f.time;
        int humans = f.format == kPcHubFormatShowoff ? 2 : 4, riders = f.format == kPcHubFormatShowoff ? 2 : 6;
        int you = f.place > 0 ? f.place - 1 : -1;       // (your place: the slot that finished there)
        for (int k = 0; k < riders; k++) {
            PcHubReplayRider& x = o->riders[o->count++];
            x.slot = k;
            x.ai = k >= humans;
            x.place = k + 1;
            x.you = k == you;
            x.character = (signed char)((3 * k + i) % kPcHubCharacters);
            x.finished = true;
            x.value = f.time ? f.value + 1730 * (k - (you < 0 ? 0 : you)) : f.value - 3900 * (k - (you < 0 ? 0 : you));
            x.autoRode = !x.ai && k == 3;
            if (x.ai)
                snprintf(x.name, sizeof x.name, "%s", PcHubCharacterName(x.character));
            else if (x.you)
                snprintf(x.name, sizeof x.name, "%s", kYouName);
            else
                snprintf(x.name, sizeof x.name, "%s", kFakes[(k + i) % kNumFakes].name);
        }
        snprintf(o->build, sizeof o->build, "%s", replayChanged(i) ? "0.9.1-alpha+0f0f0f0f" : "this build");
        o->plays = replayChanged(i) ? kPcHubPlaysNo : kPcHubPlaysYes;
        snprintf(o->changedIn, sizeof o->changedIn, "%s", !replayChanged(i) ? "" : f.changedIn[0] ? f.changedIn
                                                                                                  : "0.9.3");
        o->ready = replayReady(i);
        unsigned char* data = 0;
        unsigned int size = 0;
        const char* log = getenv("SSX3_HUB_FAKE_LOG");
        if (o->ready && log && *log && SaveFsReadAll(log, &data, &size) == 0)
            o->bytes = (int)size;
        free(data);
        snprintf(o->sha256, sizeof o->sha256, "%08x%s", (unsigned int)size * 2654435761u + (unsigned int)i,
                 "c0ffee5eed0123456789abcdef0123456789abcdef0123456789abcd");
        o->saved = replaySaved[i] || ((replays & kRpFull) && kFakeReplays[i].saved);
        o->canSave = kFakeReplays[i].recent;
        o->kept = o->saved;
        return 0;
    }
    void replayRow(int i, PcHubReplayRow* x)
    {
        const FakeReplay& f = kFakeReplays[i];
        memset(x, 0, sizeof *x);
        snprintf(x->code, sizeof x->code, "%s", f.code);
        replayTrack(f, &x->track);
        snprintf(x->event, sizeof x->event, "%s", f.event);
        snprintf(x->eventName, sizeof x->eventName, "%s", f.eventName);
        x->format = f.format;
        x->heats = f.heats;
        snprintf(x->at, sizeof x->at, "%s", f.at);
        x->place = f.place;
        x->value = f.place ? f.value : -1;
        x->time = f.time;
        x->plays = replayChanged(i) ? kPcHubPlaysNo : kPcHubPlaysYes;
        snprintf(x->changedIn, sizeof x->changedIn, "%s", !replayChanged(i) ? "" : f.changedIn[0] ? f.changedIn
                                                                                                 : "0.9.3");
        x->ready = replayReady(i);
        x->saved = replaySaved[i];
        x->kept = x->saved;
    }
    void replayList(PcHubReplays* l)
    {
        memset(l, 0, sizeof *l);
        l->known = true;
        l->savedMax = kPcHubReplaysMax;
        if (replays & kRpEmpty)
            return;
        for (int i = 0; i < kNumFakeReplays; i++) {
            if (kFakeReplays[i].recent && l->recentCount < kPcHubReplaysMax)
                replayRow(i, &l->recent[l->recentCount++]);
            if (replaySaved[i] && l->savedCount < kPcHubReplaysMax)
                replayRow(i, &l->saved[l->savedCount++]);
        }
        for (int k = 0; (replays & kRpFull) && l->savedCount < kPcHubReplaysMax; k++) {
            PcHubReplayRow& x = l->saved[l->savedCount++];      // (made-up older saves to the cap)
            replayRow(k % 2 ? 5 : 1, &x);
            static const char kChars[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
            for (int c = 0; c < kPcHubReplayCodeLen; c++)
                x.code[c] = kChars[(k * 7 + c * 5 + 3) % 31];
            x.code[kPcHubReplayCodeLen] = 0;
            snprintf(x.at, sizeof x.at, "2026-11-%02d", 28 - k);
            x.saved = x.kept = true;
        }
    }
    /** A log's download: SSX3_HUB_FAKE_LOG's bytes into the request's file. @return 0, or the error */
    int replayLog(const PcHubRequest& r)
    {
        const char* log = getenv("SSX3_HUB_FAKE_LOG");
        unsigned char* data = 0;
        unsigned int size = 0;
        if (!log || !*log || SaveFsReadAll(log, &data, &size) < 0 || !size) {
            free(data);
            return kPcHubNotAllowed;
        }
        int rc = SaveFsWriteAtomic(r.file, data, size);
        free(data);
        HostLog("hub", "fake: replay %s's log (%u bytes) %s", r.replay, size, rc == 0 ? "written" : "not written");
        return rc == 0 ? 0 : kPcHubNotAllowed;
    }

    // ---- round H2: results and the Race Again vote (race:S) ----

    /** Made-up standings of the raced match: its riders in a fixed shuffle, times 1:58 + 2.3 s a place (gap:S). */
    void sendResults(PcHubSink& out, bool fromLobby)
    {
        static const int kOrder[kPcHubSlots] = {2, 0, 4, 1, 5, 3};
        PcHubLastRace r;
        memset(&r, 0, sizeof r);
        r.raceId = 500 + lastMatch.id;
        r.fromLobby = fromLobby || (lastMatch.matchmade && lastMatch.fromLobby);
        r.matchmade = lastMatch.matchmade;  // round TV2: its match lobby follows
        r.track = lastMatch.track;
        int order[kPcHubSlots], n = 0;      // (round R3: kOrder's slots that exist: a Showoff's two)
        for (int k = 0; k < kPcHubSlots; k++)
            if (kOrder[k] < lastMatch.count)
                order[n++] = kOrder[k];
        for (int p = 0; p < lastMatch.count && p < n; p++) {
            int slot = order[p];
            const PcHubMember& m = lastMatch.riders[slot];
            PcHubStanding& st = r.riders[r.count++];
            st.place = p + 1;
            st.id = m.id;
            snprintf(st.name, sizeof st.name, "%s", m.id < 0 ? "AI rider" : m.name);
            st.character = m.id > 0 ? m.assigned : (signed char)PcHubCharacterAt(kPcHubSlots + (p % 4));
            st.you = m.you;
            st.autoRode = m.id > 0 && p == 4;
            st.finished = p < 5;
            st.timeMs = st.finished ? 118000 + gapMs * p : -1;
            st.slot = slot;
            if (st.you && st.finished && !st.autoRode) {
                st.boardRank = 3;       // round LB1: made-up leaderboard badges on your row ("New best", "#3")
                st.boardBest = st.timeMs;
                st.newBest = true;
            }
        }
        bool trickEvent = PcHubEventTrick(PcHubTrackEvent(r.track)) != 0;
        if ((lastMatch.ranked && lastMatch.ladder == kPcHubLadderFreestyle) || trickEvent) {
            // round R3b: a ranked Showoff's points, not a race's times (round URC: any trick event's; a Showoff 1v1)
            r.format = (lastMatch.ranked && lastMatch.ladder == kPcHubLadderFreestyle)
                       || lastMatch.pick == kPcHubFormatShowoff ? kPcHubFormatShowoff : kPcHubFormatNone;
            for (int i = 0; i < r.count; i++) {
                r.riders[i].score = 39600 - 4200 * i;
                r.riders[i].timeMs = -1;
                if (r.riders[i].you && r.riders[i].boardRank)
                    r.riders[i].boardBest = r.riders[i].score;
            }
        }
        for (int i = 0; i < r.count; i++)
            r.riders[i].bestHeat = -1;      // (round LM: one heat: no best heat column)
        if (heats >= 2)
            resultsHeats(&r, trickEvent || r.format != kPcHubFormatNone);
        PcHubBoardIdOf(r.track, kPcHubFormatNone, r.board, sizeof r.board);     // round LB3: its board
        if (!(replays & kRpOff)) {          // round RP3: its replay (the log in kFakeLogMs)
            snprintf(r.replay, sizeof r.replay, "%s", kFakeReplays[0].code);
            replayReadyAt = now + kFakeLogMs;
        }
        resultsRanked(&r);                  // round R3: the levels, the rank lines, your XP
        out.results(r);
        if (lastMatch.ranked && (rankedScript & kRkCalledOff)) {
            rankedScript &= ~(unsigned int)kRkCalledOff;    // once: back in the search, which then finds a match
            rankedSearch(rankedReq);
            return;
        }
        if (lastMatch.matchmade) {          // round TV2: no Race Again: the match lobby
            tvLobbyOpen();
            return;
        }
        if (fromLobby || lastMatch.ranked)  // (round R3: no Race Again after a ranked match: RANKED.md 3.6)
            return;
        memset(&voteState, 0, sizeof voteState);
        voteState.open = true;
        for (int i = 0; i < lastMatch.count; i++)
            voteState.voters += lastMatch.riders[i].id > 0;
        voteState.needed = voteState.voters / 2 + 1;
        voteState.leftMs = 20000;
        voteEnds = now + 20000;
        for (int i = 0, n = 0; i < lastMatch.count && n < 2; i++)
            if (lastMatch.riders[i].id > 0 && !lastMatch.riders[i].you)
                at(2000 * ++n, kActVoteYes, lastMatch.riders[i].id);
        at(20000, kActVoteClose, 0);
        sendVote(out);
    }

    /**
     * Round LM (heats:N[:HOW]): @p r made a match over `heats` heats, as race.results gives one: each row's heats
     * (made up: a race's times a few tenths apart heat to heat, a trick event's scores), its total (`match_total`; a
     * race by time: the total time), its best heat (`best_heat`), the match's `scoring` and `played`. A human other
     * than you rides AUTO (no board place), the last place a DNF in the last heat; two board places set: the first
     * human other than you #1, yours #2 (your best heat's run).
     */
    void resultsHeats(PcHubLastRace* r, bool trick)
    {
        r->matchTotals = true;
        r->heatsPlayed = heats;
        r->scoring = scoring ? scoring : trick ? kPcHubScoringTotal : kPcHubScoringTime;
        r->matchTime = r->scoring == kPcHubScoringTime;
        static const int kPoints[kPcHubSlots] = {10, 7, 5, 3, 2, 1};   // a race's place points (pc/net/match.cpp's)
        bool autoSet = false, first = false;
        for (int i = 0; i < r->count; i++)
            autoSet = autoSet || r->riders[i].autoRode;
        for (int i = 0; i < r->count; i++) {
            PcHubStanding& s = r->riders[i];
            int p = s.place - 1, total = 0, best = -1, done = 0;
            if (!autoSet && s.id > 0 && !s.you && p >= 2 && p < r->count - 1) {
                s.autoRode = autoSet = true;            // (a human the bot rode for: no board place)
                s.boardRank = 0, s.newBest = false;
            }
            for (int h = 0; h < heats; h++) {
                bool dnf = p == r->count - 1 && h == heats - 1;
                if (dnf)
                    continue;
                done++;
                int v = trick ? 52000 - 6100 * p - 2300 * ((p + 2 * h) % 3)
                              : 116800 + gapMs * p + 410 * ((3 * p + h) % 4);
                best = best < 0 ? v : trick ? (v > best ? v : best) : (v < best ? v : best);
                total += r->scoring == kPcHubScoringPoints ? kPoints[(p + h % 2) % kPcHubSlots]
                         : r->scoring == kPcHubScoringBest ? 0 : v;
            }
            if (r->scoring == kPcHubScoringBest)
                total = best < 0 ? 0 : best;
            s.bestHeat = best;
            s.matchTotal = total;
            s.finished = done == heats;
            s.timeMs = !trick && r->matchTime && s.finished ? total : -1;
            s.score = trick ? total : -1;
            s.boardRank = 0, s.newBest = false, s.boardBest = -1;
            if (s.id > 0 && !s.autoRode && best >= 0 && (s.you || !first)) {
                s.boardRank = s.you ? 2 : 1;            // board places this match set (the stamps)
                s.newBest = true;
                s.boardBest = best;
                first = first || !s.you;
            }
        }
    }

    /** Round R3: XP as the service gives it (ride, finish, beat, match; round URC: no ranked x1.25), levels up. */
    void gainXp(PcHubXpGain* x, bool ranked)
    {
        static const struct {
            const char* why;
            int xp;
        } kLines[] = {{"ride", 140}, {"finish", 42}, {"beat", 40}, {"match", 50}, {"day_first", 10}};
        memset(x, 0, sizeof *x);
        x->known = true;
        for (unsigned i = 0; i < sizeof kLines / sizeof kLines[0]; i++) {
            PcHubXpLine& l = x->lines[x->lineCount++];
            snprintf(l.why, sizeof l.why, "%s", kLines[i].why);
            l.xp = kLines[i].xp;
            (void)ranked;
            x->gained += l.xp;
        }
        intoLevel += x->gained;
        while (intoLevel >= PcHubLevelXp(level)) {
            intoLevel -= PcHubLevelXp(level);
            level++;
            x->levelUp = true;
            static const struct {
                int level;
                const char* kind;
                const char* name;
            } kUnlocks[] = {{5, "title", "Rookie"}, {10, "title", "Regular"}, {10, "frame", "Powder"},
                            {15, "banner", "Banner 6"}, {20, "title", "Shredder"}, {20, "frame", "Ice"}};
            for (unsigned i = 0; i < sizeof kUnlocks / sizeof kUnlocks[0]; i++)
                if (kUnlocks[i].level == level && x->unlockCount < kPcHubUnlocksMax) {
                    snprintf(x->unlocked[x->unlockCount].kind, sizeof x->unlocked[0].kind, "%s", kUnlocks[i].kind);
                    snprintf(x->unlocked[x->unlockCount++].name, sizeof x->unlocked[0].name, "%s", kUnlocks[i].name);
                }
        }
        x->level = level;
        x->intoLevel = intoLevel;
        x->levelXp = PcHubLevelXp(level);
    }

    /** Round R3: the results' levels and XP; a ranked match's block and rank lines (ranked:KIND; round URC: every
     *  rated match's: match.found's rated ladder). */
    void resultsRanked(PcHubLastRace* r)
    {
        for (int i = 0; i < r->count; i++) {
            PcHubStanding& s = r->riders[i];
            if (s.id > 0)
                s.level = s.you ? level : kFakes[(s.id - 2000) % kNumFakes].level;
        }
        bool ranked = lastMatch.ranked, off = ranked && (rankedScript & kRkCalledOff);
        if (off) {                          // called off: no standings, not rated
            r->outcome = kPcHubRaceCalledOff;
            r->count = 0;
        }
        if (!off && !(ranked && (rankedScript & kRkNoShow))) {  // (a no-show rode nothing: no XP)
            gainXp(&r->xp, ranked);
            for (int i = 0; i < r->count; i++)
                if (r->riders[i].you)
                    r->riders[i].level = level;
        }
        if (!ranked && !lastMatch.rated)
            return;
        int lad = ranked ? lastMatch.ladder : lastMatch.ratedLadder;
        bool guard = !ranked && (rankedScript & kRkGuard);      // round URC: every pair past the day's limit
        r->ranked = true;
        r->ladder = lad;
        r->rated = !off && !guard;
        snprintf(r->why, sizeof r->why, "%s", off ? "called off" : guard ? "the day's limit" : "");
        for (int i = 0; !off && !guard && i < r->count; i++) {
            PcHubStanding& s = r->riders[i];
            if (s.id <= 0)
                continue;
            PcHubLadderLine& l = s.ladder;
            l.known = true;
            l.change = l.place = l.catchUp = kPcHubNoChange;
            if (s.you && (rankedScript & kRkNoShow)) {
                l.noShow = true;
                s.autoRode = true;          // round R3b: AUTO rode your slot from the start: no run on the boards
                s.boardRank = 0, s.newBest = false;
                if (ranked && rankRp[lad] >= 0) {   // (round URC: Quick Match's no-show loses no RP: 19.3)
                    rankRp[lad] -= 20;
                    l.change = -20;
                    l.rp = rankRp[lad];
                }
                cooldownUntil = now + 280000;
                continue;
            }
            if (s.you && rankRp[lad] < 0) {             // your placement
                if (rankedScript & kRkPlaced)
                    placement = 4;
                placement++;
                l.played = placement < 5 ? placement : 5, l.of = 5;
                if (placement >= 5) {
                    rankRp[lad] = 742;
                    RankLabel(742, l.label, sizeof l.label);
                    l.rp = 742;
                    l.placedNow = true;
                }
                continue;
            }
            if (s.you) {
                int before = rankRp[lad];
                RankLabel(before, l.before, sizeof l.before);
                int after = (rankedScript & kRkDemote) ? (before / 100) * 100 - 9 : before + 20;
                rankRp[lad] = after;
                RankLabel(after, l.label, sizeof l.label);
                l.rp = after, l.change = after - before;
                l.place = (rankedScript & kRkDemote) ? -24 : 14, l.catchUp = l.change - l.place;
                l.promoted = after / 100 > before / 100;
                l.demoted = after / 100 < before / 100;
                continue;
            }
            int k = 0;
            while (k < kNumFakes && strcmp(kFakes[k].name, s.name))
                k++;
            const char* w = k < kNumFakes ? kFakeRanks[k][lad] : "";
            if ((w[0] == 'P' && w[1] >= '0' && w[1] <= '9') || !w[0]) {
                l.played = (w[0] ? atoi(w + 1) : 0) + 1, l.of = 5;
            } else {
                snprintf(l.label, sizeof l.label, "%s", w);
                snprintf(l.before, sizeof l.before, "%s", w);
                l.change = s.place <= 2 ? 12 + s.place : s.place <= 4 ? 3 - s.place : -6 - s.place;
                l.place = l.change - 2, l.catchUp = 2;
                l.rp = LabelRp(w) + l.change;   // (the division's middle: no promotion in the made-up lines)
            }
        }
    }

    /** The vote to the client, with the yes voters (lastMatch's again flags). */
    void sendVote(PcHubSink& out)
    {
        int ids[kPcHubSlots], n = 0;
        for (int i = 0; i < lastMatch.count; i++)
            if (lastMatch.riders[i].again)
                ids[n++] = lastMatch.riders[i].id;
        out.vote(voteState, ids, n);
    }

    /** Account @p id votes yes; a majority makes the next match on the next track. */
    void voteYes(int id)
    {
        if (!voteState.open)
            return;
        for (int i = 0; i < lastMatch.count; i++)
            if (lastMatch.riders[i].id == id && !lastMatch.riders[i].again) {
                lastMatch.riders[i].again = true;
                voteState.yes++;
                voteState.mine = voteState.mine || lastMatch.riders[i].you;
            }
        voteState.leftMs = (int)(voteEnds - now);
        pushVote = true;
    }

    void startLobbyRace()
    {
        dropLobbyTimers();
        lobby.state = kPcHubLobbyStarting;
        pushLobby = true;
        memset(&match, 0, sizeof match);
        match.id = ++matchId;
        match.fromLobby = true;
        match.track = lobby.settings.track;
        snprintf(match.server, sizeof match.server, "Local (fake)");
        match.pingMs = 12;
        match.startsInMs = 5000;
        for (int i = 0; i < lobby.count; i++)
            match.riders[match.count++] = lobby.members[i];
        match.spectate = lobbySpectator(kYouId) != 0;   // round SV2: you watch it; how many do
        match.spectators = lobby.spectatorCount;
        // round URC (RANKED.md 19.1): a lobby's match of 2+ humans is rated (Race; a trick event on Freestyle), Free
        // Ride never; its line-up shows each human's rank
        int event = PcHubTrackEvent(match.track);
        match.rated = match.count >= 2 && event != kPcHubEventFreeRide;
        match.ratedLadder = PcHubEventTrick(event) ? kPcHubLadderFreestyle : kPcHubLadderRace;
        rankRiders();
        int total = lobby.settings.emptySlots == 0 && lobby.settings.rules.ai ? kPcHubSlots : match.count;  // (PM)
        while (match.count < total) {
            PcHubMember& ai = match.riders[match.count++];
            memset(&ai, 0, sizeof ai);
            ai.id = -1;
            ai.assigned = -1;
            snprintf(ai.name, sizeof ai.name, "AI rider");
        }
        PcHubAssign(match.riders, match.count);
        at(1000, kActMatch, 1);
    }

    /** Round R3: each human's rank in a rated match's line-up (round URC: any rated match's, on its rating). */
    void rankRiders()
    {
        for (int i = 0; match.rated && i < match.count; i++) {
            PcHubMember& m = match.riders[i];
            int k = 0;
            while (k < kNumFakes && strcmp(kFakes[k].name, m.name))
                k++;
            const char* w = m.you || k >= kNumFakes ? "" : kFakeRanks[k][match.ratedLadder];
            if (m.id <= 0)
                continue;
            if (m.you && rankRp[match.ratedLadder] >= 0)
                RankLabel(rankRp[match.ratedLadder], m.rank, sizeof m.rank);
            else if (m.you)
                snprintf(m.rank, sizeof m.rank, "Placement %d/5", placement);
            else if (w[0] == 'P' && w[1] >= '0' && w[1] <= '9')
                snprintf(m.rank, sizeof m.rank, "Placement %s/5", w + 1);
            else
                snprintf(m.rank, sizeof m.rank, "%s", w[0] ? w : "Placement 0/5");
        }
    }

    // ---- round TV2: matchmaking's track vote and the match lobby (trackvote:KIND; HUB.md 63) ----

    int tvVoteMs() const { return tv & kTvShort ? 8000 : 15000; }
    static const unsigned int kTvServerUpMs = 6000;     ///< round TV2p: a race server's start as the hub times it

    /** The track table's row of SSX 3 location @p location as type @p type (-1: none). */
    static int RowOf(int location, int type)
    {
        for (int i = 0; i < PcHubCourseCount(); i++)
            if (PcHubCourseAt(i)->location == location && PcHubCourseAt(i)->type == type)
                return i;
        return -1;
    }
    /** Card @p o: track table row @p row in @p format's mode. */
    static void Option(PcHubBallotOption* o, int option, int row, int format)
    {
        memset(o, 0, sizeof *o);
        o->option = option;
        int mode = format == kPcHubFormatJam ? kPcHubModeJam : format == kPcHubFormatShowoff ? kPcHubModeShowoff
                                                                                            : kPcHubModeRace;
        if (row < 0) {                  // Random
            o->random = true;
            o->event = -1;
            return;
        }
        PcHubCourseTrack(row, mode, &o->track);
        o->marathon = o->track.type == kPcHubTypeMarathon;
        o->event = PcHubTrackEvent(o->track);
    }
    /** Format @p format's ballot (each round shifts the tracks; marathon: a Marathon card) and Random's drawn track. */
    void tvBallot(int format, PcHubTrack* drawn)
    {
        static const int kRace[][2] = {{1, kPcHubTypeRace}, {16, kPcHubTypeBackcountry}, {3, kPcHubTypeRace},
                                       {15, kPcHubTypeBackcountry}};
        static const int kJam[][2] = {{8, kPcHubTypeBigAir}, {9, kPcHubTypeBigAir}, {6, kPcHubTypeSlopestyle},
                                      {12, kPcHubTypeSuperPipe}};
        static const int kShow[][2] = {{11, kPcHubTypeSuperPipe}, {14, kPcHubTypeBackcountry},
                                       {7, kPcHubTypeSlopestyle}, {9, kPcHubTypeBigAir}};
        const int (*rows)[2] = format == kPcHubFormatJam ? kJam : format == kPcHubFormatShowoff ? kShow : kRace;
        PcHubBallot& b = match.ballot;
        memset(&b, 0, sizeof b);
        b.known = true;
        b.id = match.id;
        b.format = format;
        b.seconds = tvVoteMs() / 1000;
        b.mine = b.winner = -1;
        int k = (tvRound * 2) % 4;
        Option(&b.options[0], 0, RowOf(rows[k][0], rows[k][1]), format);
        if ((tv & kTvMarathon) && format != kPcHubFormatShowoff)
            Option(&b.options[1], 1, RowOf(14, kPcHubTypeMarathon), format);    // Peak 1
        else
            Option(&b.options[1], 1, RowOf(rows[k + 1][0], rows[k + 1][1]), format);
        Option(&b.options[2], 2, -1, format);
        if (tv & kTvPack) {             // round TV2p: the first card a Track Packs course (its thumbnail, if made)
            PcHubBallotOption& o = b.options[0];
            memset(&o.track, 0, sizeof o.track);
            o.track.pack = kPcPackTricky;
            o.track.location = kPcTracksLocation;
            o.track.type = kPcHubTypePack;
            o.track.mode = format == kPcHubFormatNone ? kPcHubModeRace : format == kPcHubFormatJam ? kPcHubModeJam
                                                                                                   : kPcHubModeShowoff;
            snprintf(o.track.engine, sizeof o.track.engine, "TRK_GARI");
            snprintf(o.track.title, sizeof o.track.title, "Garibaldi");
            o.marathon = false;
            o.event = PcHubTrackEvent(o.track);
        }
        b.count = 3;
        PcHubBallotOption d;            // Random's draw: a track neither card shows
        Option(&d, 0, format == kPcHubFormatNone ? RowOf(0, kPcHubTypeRace) : RowOf(10, kPcHubTypeBigAir), format);
        *drawn = d.track;
        tvRound++;
    }
    /** Account @p id's vote on card @p option (moved from any other: the latest counts). */
    void tvCast(int id, int option)
    {
        PcHubBallot& b = match.ballot;
        if (!b.known || b.decided || option < 0 || option >= b.count)
            return;
        for (int i = 0; i < b.count; i++) {
            PcHubBallotOption& o = b.options[i];
            int n = 0;
            for (int v = 0; v < o.voterCount; v++)
                if (o.voters[v] != id)
                    o.voters[n++] = o.voters[v];
            o.voterCount = n;
        }
        PcHubBallotOption& o = b.options[option];
        if (o.voterCount < kPcHubSlots)
            o.voters[o.voterCount++] = id;
        for (int i = 0; i < b.count; i++)
            b.options[i].count = b.options[i].voterCount;
        if (id == kYouId)
            b.mine = option;
        HostLog("hub", "fake: vote %d: %d votes for card %d", b.id, id, option);
    }
    /** The vote as it stands to you: match.found (@p kind 0), match.vote or match.decided. */
    void tvSend(PcHubSink& out, int kind)
    {
        PcHubBallot& b = match.ballot;
        int left = b.decided ? 0 : (int)(tvEnds - now);
        b.endsInMs = left < 0 ? 0 : left;
        int humans = 0;
        for (int i = 0; i < match.count; i++)
            humans += match.riders[i].id > 0;
        int cap = b.format == kPcHubFormatShowoff ? (int)kPcHubShowoffRiders : (int)kPcHubSlots;
        b.openSlots = b.decided ? 0 : cap - humans;
        b.full = humans >= cap;
        if (!b.decided)
            match.startsInMs = b.endsInMs + kTvServerUpMs;
        if (kind)
            out.matchVote(match, kind);
        else
            out.match(match);
    }
    /** A quick match's riders found: the vote opens on them (humans only; a Showoff's two). */
    void tvOpen(int pick)
    {
        int format = tv & kTvShowoff ? kPcHubFormatShowoff : tv & kTvJam ? kPcHubFormatJam : pick;
        int n = 0;
        for (int i = 0; i < match.count; i++)
            if (match.riders[i].id > 0 && n < (format == kPcHubFormatShowoff ? (int)kPcHubShowoffRiders
                                                                             : (int)kPcHubSlots))
                match.riders[n++] = match.riders[i];
        match.count = n;
        match.matchmade = true;
        match.format = format;
        match.pick = format;
        memset(&match.track, 0, sizeof match.track);
        match.track.pack = -1;
        PcHubAssign(match.riders, match.count);
        tvBallot(format, &tvDrawn);
    }
    /** The vote opens (kActMatch): match.found, then the made-up riders' votes, a joiner, the end. */
    void tvStart(PcHubSink& out)
    {
        tvEnds = now + (unsigned int)tvVoteMs();
        tvSend(out, 0);
        int others[kPcHubSlots], n = 0;
        for (int i = 0; i < match.count; i++)
            if (match.riders[i].id > 0 && !match.riders[i].you)
                others[n++] = match.riders[i].id;
        int first = tv & kTvRandom ? 2 : tv & kTvMarathon ? 1 : 0;
        int second = tv & kTvTie ? 1 : first;
        if (n > 0)
            at(1500, kActTvVote, others[0], 0, first);
        if (n > 1)
            at(3000, kActTvVote, others[1], 0, second);
        if ((tv & kTvJoin) && match.ballot.format != kPcHubFormatShowoff)
            at(4000, kActTvJoin, 3);    // moby_fan
        at((unsigned int)tvVoteMs(), kActTvDecide, 0);
        HostLog("hub", "fake: vote %d opens (%s, %d riders, %d s)", match.id, match.format == kPcHubFormatJam
                ? "Jam" : match.format == kPcHubFormatShowoff ? "Showoff" : "Race", match.count, tvVoteMs() / 1000);
    }
    /** The vote's end: the most votes win, a tie or no votes drawn (here: the last of the tied, Random for none). */
    void tvDecide(PcHubSink& out)
    {
        PcHubBallot& b = match.ballot;
        if (!b.known || b.decided)
            return;
        int best = -1, tied = 0, top = 0;
        for (int i = 0; i < b.count; i++)
            top = b.options[i].count > top ? b.options[i].count : top;
        for (int i = 0; i < b.count; i++)
            if (b.options[i].count == top && top > 0)
                best = i, tied++;
        b.drawn = top == 0 ? 2 : tied > 1 ? 1 : 0;
        b.winner = top == 0 ? b.count - 1 : best;
        b.decided = true;
        b.drawnTrack = b.options[b.winner].random ? tvDrawn : b.options[b.winner].track;
        match.track = b.drawnTrack;
        if (match.format == kPcHubFormatNone && !b.options[b.winner].marathon)
            while (match.count < kPcHubSlots) {     // a Race's AI riders (never a Marathon's)
                PcHubMember& ai = match.riders[match.count++];
                memset(&ai, 0, sizeof ai);
                ai.id = -1;
                ai.assigned = -1;
                snprintf(ai.name, sizeof ai.name, "AI rider");
            }
        PcHubAssign(match.riders, match.count);
        // round TV2p: Loading's countdown is the hub's estimate of its race server's start (kTvServerUpMs, more than
        // the reveal's 2 s), said by match.decided and the race's own match.found; race.ready at its end, or (slow) 4 s
        // later, a server slower than the estimate ("Starting server")
        match.startsInMs = kTvServerUpMs;
        tvSend(out, kPcHubMatchDecided);
        out.match(match);
        at(kTvServerUpMs + (tv & kTvSlow ? 4000u : 0u), kActRaceReady, 0);
        HostLog("hub", "fake: vote %d decided: card %d (%s)", b.id, b.winner, b.drawnTrack.title);
    }
    PcHubTrack tvDrawn;                 ///< Random's drawn track for the vote open
    /** After a voted match's results: its match lobby (riders on the results; trackvote:lobby, one who left). */
    void tvLobbyOpen()
    {
        if (!lobby.matchmade) {
            memset(&lobby, 0, sizeof lobby);
            lobby.id = ++lobbyId;
            newCode(lobby.code);
        }
        lobby.state = kPcHubLobbyOpen;
        lobby.matchmade = true;
        lobby.format = lastMatch.format;
        lobby.lastRace = 500 + lastMatch.id;
        lobby.nextInMs = -1;
        lobby.settings.track = lastMatch.track;
        lobby.settings.rules.format = lastMatch.format;
        lobby.count = 0;
        for (int i = 0; i < lastMatch.count && lobby.count < kPcHubSlots; i++)
            if (lastMatch.riders[i].id > 0) {
                PcHubMember m = lastMatch.riders[i];
                m.host = m.ready = m.again = false;
                m.where = kPcHubWhereResults;
                lobby.members[lobby.count++] = m;
            }
        tvNextAt = 0;
        int others[kPcHubSlots], n = 0;
        for (int i = 0; i < lobby.count; i++)
            if (!lobby.members[i].you)
                others[n++] = lobby.members[i].id;
        if ((tv & kTvLobby) && n > 2) {             // the last rider left the match (AUTO at its end)
            lobbyMember(others[n - 1])->where = kPcHubWhereLeft;
            n--;
        }
        if ((tv & kTvPartner) && n > 0) {           // a Showoff's partner: back, then gone
            at(1500, kActTvWhere, others[0], 0, kPcHubWhereBack);
            at(3000, kActTvWhere, others[0], 0, kPcHubWhereLeft);
        } else if (n > 0) {
            at(2500, kActTvWhere, others[0], 0, kPcHubWhereBack);
            at(4000, kActTvWhere, others[0], 0, kPcHubWhereAgain);
        }
        if (tv & (kTvLate | kTvClosed))
            at(6000, kActTvLate, 0);
        if ((tv & kTvWatching) && n > 1)            // round ML: the second rider watches the match's replay
            at(3000, kActTvWhere, others[1], 0, kPcHubWhereWatching);
        pushLobby = true;
        HostLog("hub", "fake: the match lobby %s after race %d (%d riders)", lobby.code, lobby.lastRace, lobby.count);
    }
    void dropTvTimers()
    {
        static const int kActs[] = {kActTvVote, kActTvJoin, kActTvDecide, kActTvWhere, kActTvNext, kActTvLate};
        for (unsigned i = 0; i < sizeof kActs / sizeof kActs[0]; i++)
            drop(kActs[i]);
    }
    /** Round ML: the match lobby's timer (the hub's --again-wait after its first rider back; trackvote:short 20 s):
     *  the next vote then (kActTvNext, arg 2). */
    void tvTimer()
    {
        if (tvNextAt)
            return;
        unsigned int ms = tv & kTvShort ? 20000u : 45000u;
        tvNextAt = now + ms;
        at(ms, kActTvNext, 2);
    }
    /** The match lobby's next vote (its riders back in it, Go again or not: round ML; the ones still on the results
     *  left out), or (@p tooFew; at the @p timer, fewer than two riders back) back to searching. */
    void tvNext(PcHubSink& out, bool tooFew, bool timer)
    {
        if (!lobby.matchmade || lobby.state != kPcHubLobbyOpen)
            return;
        if (timer) {
            int back = 0;
            for (int i = 0; i < lobby.count; i++)
                back += lobby.members[i].where == kPcHubWhereAgain || lobby.members[i].where == kPcHubWhereBack;
            tooFew = back < 2;
            HostLog("hub", "fake: the match lobby %s's timer: %d riders back", lobby.code, back);
            const PcHubMember* you = lobbyMember(kYouId);
            if (you && you->where != kPcHubWhereAgain && you->where != kPcHubWhereBack) {
                dropTvTimers();             // round ML: you, on the results or watching the replay: left out
                out.lobbyGone(kPcHubLobbyLeft, tooFew ? "Your match lobby closed." : "Your group started the next "
                              "event.");
                memset(&lobby, 0, sizeof lobby);
                return;
            }
        }
        dropTvTimers();
        if (tooFew) {
            out.lobbyGone(kPcHubLobbyLeft, "Too few riders to go again: searching again.");
            memset(&lobby, 0, sizeof lobby);
            memset(&queue, 0, sizeof queue);
            queue.state = kPcHubQueueSearching;
            queue.ticket = ++ticket;
            queue.needed = kPcHubSlots;
            queue.members[0] = You(PcHubGetRiders());
            queue.count = queue.found = 1;
            queue.aiFillInMs = fillAi ? fillAiMs : 60000;
            queueStart = now;
            at(0, kActQueueTick, 0);
            if (fillAi)
                at(fillAiMs, kActAiFill, 0);
            pushQueue = true;
            return;
        }
        int keep = 0;
        PcHubMember again[kPcHubSlots];
        for (int i = 0; i < lobby.count; i++)
            if (lobby.members[i].where == kPcHubWhereAgain || lobby.members[i].where == kPcHubWhereBack)
                again[keep++] = lobby.members[i];
        lobby.state = kPcHubLobbyStarting;
        lobby.count = 0;
        memset(&match, 0, sizeof match);
        match.id = ++matchId;
        match.fromLobby = true;
        match.matchmade = true;
        match.format = match.pick = lobby.format;
        match.track.pack = -1;
        snprintf(match.server, sizeof match.server, "Local (fake)");
        match.pingMs = 12;
        for (int i = 0; i < keep; i++) {
            again[i].where = kPcHubWhereNone;
            lobby.members[lobby.count++] = again[i];
            match.riders[match.count++] = again[i];
        }
        PcHubAssign(match.riders, match.count);
        tvBallot(lobby.format, &tvDrawn);
        pushLobby = true;
        at(500, kActMatch, 0);
        HostLog("hub", "fake: the match lobby %s goes again (%d riders)", lobby.code, keep);
    }

    void queueMatch()
    {
        drop(kActQueueTick), drop(kActAiFill);
        queue.state = kPcHubQueueFound;
        pushQueue = true;
        memset(&match, 0, sizeof match);
        match.id = ++matchId;
        match.track.pack = -1;
        snprintf(match.track.title, sizeof match.track.title, "Snow Jam");
        snprintf(match.server, sizeof match.server, "Local (fake)");
        match.pingMs = 12;
        match.startsInMs = 5000;
        for (int i = 0; i < queue.count; i++)
            match.riders[match.count++] = queue.members[i];
        match.ranked = queue.ranked;        // round R3: a ranked match: each human's rank in the line-up
        match.ladder = queue.ladder;
        // round URC (RANKED.md 19): a Quick Match is rated too, on its first pick's rating (Jam and Showoff:
        // Freestyle), on a Slopestyle course for a trick pick (a Showoff: you and the first rider found)
        int pick = !queue.ranked && queue.pickCount > 0 ? queue.picks[0].format : kPcHubFormatNone;
        match.pick = queue.ranked ? -1 : pick;
        bool trick = queue.ranked ? queue.ladder == kPcHubLadderFreestyle : pick != kPcHubFormatNone;
        int mode = pick == kPcHubFormatJam ? kPcHubModeJam : kPcHubModeShowoff;
        for (int i = 0; trick && i < PcHubCourseCount(); i++) {
            const PcHubCourse* c = PcHubCourseAt(i);
            if (c->type == kPcHubTypeSlopestyle && (c->modes & (1u << mode))) {
                PcHubCourseTrack(i, mode, &match.track);   // round R3b: a Showoff is a trick 1v1
                break;
            }
        }
        if (!queue.ranked && pick == kPcHubFormatShowoff && match.count > 2)
            match.count = 2;
        int humans = 0;
        for (int i = 0; i < match.count; i++)
            humans += match.riders[i].id > 0;
        match.rated = humans >= 2;
        match.ratedLadder = trick ? kPcHubLadderFreestyle : kPcHubLadderRace;
        rankRiders();
        int total = trick ? match.count : kPcHubSlots;     // (a trick event: no AI riders)
        while (match.count < total) {
            PcHubMember& ai = match.riders[match.count++];
            memset(&ai, 0, sizeof ai);
            ai.id = -1;
            ai.assigned = -1;
            snprintf(ai.name, sizeof ai.name, "AI rider");
        }
        PcHubAssign(match.riders, match.count);
        if ((tv & kTvOn) && !queue.ranked)
            tvOpen(pick);                   // round TV2: the vote opens on the riders found
        at(error == kPcHubNoServer ? 8000 : 500, kActMatch, 0);
        queue.waitingServer = error == kPcHubNoServer;
    }

    // ---- the clock ----

    virtual void pump(unsigned int nowMs, PcHubSink& out)
    {
        if (!started) {
            started = true;
            HostLog("hub", "fake back end: fill_ai %d (%d ms), every %d ms, leaver %d, error %d, gone %d", fillAi,
                    fillAiMs, everyMs, leaver, error, gone);
        }
        now = nowMs;
        if (socialTimers)
            socialTimed();
        for (;;) {
            int best = -1;
            for (int i = 0; i < numActions; i++)
                if ((int)(actions[i].at - now) <= 0 && (best < 0 || (int)(actions[i].at - actions[best].at) < 0))
                    best = i;
            if (best < 0)
                break;
            Action a = actions[best];
            actions[best] = actions[--numActions];
            run(a, out);
        }
        if (pushQueue)
            syncPicks(), out.queue(queue), pushQueue = false;
        if (pushSocial && social)           // round S3
            out.social(*soc), pushSocial = false;
        if (pushParty && social) {
            out.party(*party), pushParty = false;
            party->reason[0] = 0;
        }
        if (pushLobby && lobby.state != kPcHubLobbyNone) {
            if (lobby.matchmade)            // round TV2: the next vote's time left
                lobby.nextInMs = tvNextAt ? ((int)(tvNextAt - now) > 0 ? (int)(tvNextAt - now) : 0) : -1;
            PcHubAssign(lobby.members, lobby.count);    // fork issue #54: each member's rider, as the hub's lobby_picks
            out.lobby(lobby), pushLobby = false;
        }
        if (pushVote) {
            pushVote = false;
            if (voteState.open && voteState.yes >= voteState.needed) {
                static const char* const kTracks[] = {"Snow Jam", "Metro City", "Ruthless Ridge", "Kick Doubt"};
                voteState.open = false;
                drop(kActVoteClose), drop(kActVoteYes);
                sendVote(out);
                match = lastMatch;
                match.id = ++matchId;
                nextTrack = (nextTrack + 1) % 4;
                snprintf(match.track.title, sizeof match.track.title, "%s", kTracks[nextTrack]);
                for (int i = 0; i < match.count; i++)
                    match.riders[i].again = false;
                at(500, kActMatch, 0);
            } else {
                sendVote(out);
            }
        }
    }

    void run(const Action& a, PcHubSink& out)
    {
        switch (a.act) {
        case kActReply:
            out.reply(a.req, a.error, a.text[0] ? a.text : 0);
            break;
        case kActFriendRequest:             // round S3
            addRequest(soc->in, &soc->inCount, kPcHubRequestsInMax, kFakes[a.arg].name, kFakes[a.arg].level);
            pushSocial = true;
            break;
        case kActInvite:
            addInvite(a.arg, a.error != 0);
            break;
        case kActPartyJoin: {
            PcHubFriend* f = friendOf(kFakes[a.arg].name);
            if (f)
                f->invited = false;
            if (!party->in || party->count < 2)
                partyOf(-1, 1);
            if (party->count < kPcHubSlots) {
                PcHubPartyMember& m = party->members[party->count++];
                PcHubMember x = Member(a.arg);
                memset(&m, 0, sizeof m);
                snprintf(m.name, sizeof m.name, "%s", x.name);
                m.level = x.level, m.riders = x.riders;
                if (f)
                    f->inParty = true;
                snprintf(party->reason, sizeof party->reason, "%s joined the party", x.name);
            }
            pushParty = pushSocial = true;
            break;
        }
        case kActLeaderQuick:
            if (!party->in || party->count < 2 || partyLeaderYou() || queue.state != kPcHubQueueIdle)
                break;
            memset(&queue, 0, sizeof queue);
            queue.state = kPcHubQueueSearching;
            queue.ticket = ++ticket;
            queue.needed = kPcHubSlots;
            for (int i = 0; i < party->count && i < kPcHubSlots; i++) {
                PcHubMember m = party->members[i].you ? You(PcHubGetRiders()) : Member(FakeOf(party->members[i].name));
                m.order = i + 1;
                queue.members[queue.count++] = m;
            }
            queue.found = queue.count;
            queue.aiFillInMs = fillAi ? fillAiMs : 60000;
            queueStart = now;
            at(0, kActQueueTick, 0);
            party->state = kPcHubPresSearching;
            snprintf(party->reason, sizeof party->reason, "%s started a Quick Match", party->leader);
            pushParty = pushQueue = true;
            break;
        case kActRecent:
            recent(out);
            out.reply(a.req, 0, 0);
            break;
        case kActStatus: {
            PcHubStatus s;
            memset(&s, 0, sizeof s);
            bool fatal = error == kPcHubUnreachable || error == kPcHubOldBuild;
            s.error = error == kPcHubUnreachable || error == kPcHubMaintenance || error == kPcHubOldBuild ? error : 0;
            snprintf(s.message, sizeof s.message, "%s", s.error == kPcHubMaintenance ?
                     "Maintenance until 18:00 UTC: back soon." : "Fake back end: no network, scripted riders.");
            snprintf(s.region, sizeof s.region, "Local (fake)");
            s.pingMs = fatal ? 0 : 12;
            s.ridersOnline = fatal ? 0 : 37;
            s.racesRunning = fatal ? 0 : 4;
            s.searching = fatal ? 0 : 5;
            s.social = social != 0;         // round S3: social:KIND offers it (the features gate)
            s.spectate = spect != 0;        // round SV2: spectators[:KIND]
            snprintf(s.instance, sizeof s.instance, "fake5e3d00000001");
            if (error != kPcHubUnreachable)
                out.status(s);
            out.reply(a.req, s.error, 0);
            break;
        }
        case kActMe: {
            if (!a.error && error != kPcHubUnreachable) {
                PcHubMe m;
                memset(&m, 0, sizeof m);
                m.level = level;            // round R3
                m.activeRace = rejoin || spect & kSpWatch ? 501 : 0;    // round R3b: rejoin (the Rejoin tile; its
                m.activeSpectate = (spect & kSpWatch) != 0;             // request is refused); SV2: watch
                m.id = kYouId;
                snprintf(m.name, sizeof m.name, "%s", kYouName);
                m.nameSet = true;                           // round H5: the Fake is signed in, named
                snprintf(m.account, sizeof m.account, "Test name");
                out.me(m);
                pushSocial = pushParty = social != 0;   // round S3: as the stream's open fetches them
            }
            out.reply(a.req, a.error ? a.error : error == kPcHubUnreachable ? error : 0, 0);
            break;
        }
        case kActQueueTick:
            if (queue.state != kPcHubQueueSearching)
                break;
            if (queue.ranked) {             // round R3
                rankedTick();
                break;
            }
            queue.elapsedMs = (int)(now - queueStart);
            if (queue.aiFillInMs >= 0)
                queue.aiFillInMs = (fillAi ? fillAiMs : 60000) - queue.elapsedMs;
            if (queue.aiFillInMs < 0)
                queue.aiFillInMs = 0;
            if (queue.elapsedMs >= everyMs * queue.found && queue.count < kPcHubSlots &&
                !(fillAi && queue.count >= fillAiHumans)) {
                PcHubMember m = Member(queue.count - 1);
                m.order = queue.count == 1 ? 1 : queue.count + 1;   // the first found waited longest
                queue.members[queue.count++] = m;
                queue.found = queue.count;
                HostLog("hub", "fake: quick match found %s (%d of 6)", m.name, queue.found);
            }
            pushQueue = true;
            if (queue.count == kPcHubSlots)
                queueMatch();
            else
                at(1000, kActQueueTick, 0);
            break;
        case kActAiFill:
            if (queue.state == kPcHubQueueSearching) {
                HostLog("hub", "fake: AI riders fill %d spots", kPcHubSlots - queue.count);
                queueMatch();
            }
            break;
        case kActMatch:
            queue.waitingServer = false;
            if (a.arg && lobby.state == kPcHubLobbyNone)
                break;                      // left the lobby meanwhile
            if (match.ballot.known && !match.ballot.decided) {
                tvStart(out);               // round TV2: the vote first (race.ready after its decision)
                break;
            }
            out.match(match);
            at(match.startsInMs, kActRaceReady, a.arg);
            break;
        case kActRaceReady: {
            PcHubRace r;
            memset(&r, 0, sizeof r);
            r.raceId = 500 + match.id;
            for (int i = 0; i < match.count; i++)
                if (match.riders[i].you)
                    r.slot = i;
            if (match.spectate)             // round SV2: a spectator's token (slot 0xFF)
                r.slot = 0xFF, r.spectate = true;
            r.spectators = match.spectators;
            snprintf(r.server, sizeof r.server, "127.0.0.1:47000");
            r.expiresMs = 30000;
            out.race(r);
            lastMatch = match;
            if (raceMs)
                at(raceMs, kActResults, a.arg);
            if (a.arg && lobby.state != kPcHubLobbyNone) {
                // the race and its results run here from H3 on; the lobby opens again with nobody ready
                lobby.state = kPcHubLobbyOpen;
                readyCounter = 0;
                for (int i = 0; i < lobby.count; i++) {     // (round LU: but the host, ready, first)
                    lobby.members[i].ready = lobby.members[i].host;
                    lobby.members[i].order = lobby.members[i].host ? ++readyCounter : 0;
                }
                pushLobby = true;
            } else {
                memset(&queue, 0, sizeof queue);
                pushQueue = true;
            }
            break;
        }
        case kActResults:
            sendResults(out, a.arg != 0);
            break;
        case kActReplay: {                  // round RP3
            static PcHubReplay info;
            int err = a.error ? a.error : replayInfo(a.req.replay, &info);
            if (!err)
                out.replay(info);
            out.reply(a.req, err, a.text[0] ? a.text : 0);
            break;
        }
        case kActReplays: {
            static PcHubReplays list;
            if (!a.error) {
                replayList(&list);
                out.replays(list);
            }
            out.reply(a.req, a.error, 0);
            break;
        }
        case kActReplayLog:
            out.reply(a.req, a.error ? a.error : replayLog(a.req), a.error ? 0 : "This test hub has no log for it.");
            break;
        case kActVoteYes:
            voteYes(a.arg);
            break;
        case kActTvVote:                    // round TV2
            tvCast(a.arg, a.error);
            if (match.ballot.known && !match.ballot.decided)
                tvSend(out, kPcHubMatchVoted);
            if (a.req.id)
                out.reply(a.req, 0, 0);
            break;
        case kActTvJoin: {
            int cap = match.ballot.format == kPcHubFormatShowoff ? (int)kPcHubShowoffRiders : (int)kPcHubSlots;
            if (!match.ballot.known || match.ballot.decided || match.count >= cap)
                break;
            PcHubMember m = Member(a.arg);
            m.order = match.count + 1;
            match.riders[match.count++] = m;
            PcHubAssign(match.riders, match.count);
            HostLog("hub", "fake: %s joins vote %d", m.name, match.id);
            tvSend(out, kPcHubMatchVoted);
            at(2000, kActTvVote, m.id, 0, 0);
            break;
        }
        case kActTvDecide:
            tvDecide(out);
            break;
        case kActTvWhere: {
            PcHubMember* m = lobbyMember(a.arg);
            if (!m || !lobby.matchmade || lobby.state != kPcHubLobbyOpen)
                break;
            m->where = (signed char)a.error;
            if (a.error == kPcHubWhereBack || a.error == kPcHubWhereAgain)
                tvTimer();
            pushLobby = true;
            break;
        }
        case kActTvNext:
            tvNext(out, a.arg == 1, a.arg == 2);
            break;
        case kActTvLate: {
            const PcHubMember* you = lobbyMember(kYouId);
            if (!lobby.matchmade || !you || (you->where != kPcHubWhereResults && you->where != kPcHubWhereBack
                                             && you->where != kPcHubWhereWatching))
                break;
            dropTvTimers();
            memset(&lobby, 0, sizeof lobby);
            out.lobbyGone(kPcHubLobbyLeft, tv & kTvClosed ? "Your match lobby closed." // round ML: none started
                                                          : "Your group started the next event.");
            break;
        }
        case kActTvLeft:
            out.lobbyGone(kPcHubLobbyClosed, "");   // (the Http back end's {lobby: {state: none}} answer)
            out.reply(a.req, 0, 0);
            break;
        case kActRecords:
            recordsAnswer(a.req, out);
            break;
        case kActProfile: {                 // round R3
            PcHubProfile p;
            int err = a.error ? a.error : makeProfile(a.req.name, &p);
            if (!err)
                out.profile(p);
            out.reply(a.req, err, err == kPcHubLobbyNotFound ? "No such rider." : 0);
            break;
        }
        case kActDuoLeft:
            if (queue.ranked && queue.duo && queue.state == kPcHubQueueSearching) {
                drop(kActQueueTick);
                memset(&queue, 0, sizeof queue);
                snprintf(queue.reason, sizeof queue.reason, "duo_left");
                snprintf(queue.message, sizeof queue.message, "Your duo partner left the search. Search again alone, "
                         "or as a duo when both are ready.");
                pushQueue = true;
            }
            break;
        case kActVoteClose:
            if (voteState.open) {
                voteState.open = false;
                voteState.leftMs = 0;
                drop(kActVoteYes);
                sendVote(out);
            }
            break;
        case kActMemberJoin:
            if (lobby.state == kPcHubLobbyOpen && lobby.count < kPcHubSlots && !lobbyMember(Member(a.arg).id)
                && !(lobby.settings.rules.format == kPcHubFormatShowoff && lobby.count >= kPcHubShowoffRiders)) {
                lobby.members[lobby.count++] = Member(a.arg);
                pushLobby = true;
            }
            break;
        case kActMemberReady: {
            PcHubMember* m = lobbyMember(a.arg);
            if (m && lobby.state == kPcHubLobbyOpen && !m->ready) {
                m->ready = true;
                m->order = ++readyCounter;
                pushLobby = true;
                PcHubMember* you = lobbyMember(kYouId);
                if (((you && !you->host) || lobbySpectator(kYouId)) && allReady())    // (round SV2: or you watch)
                    at(3000, kActHostStart, 0);
            }
            break;
        }
        case kActMemberLeave:
            if (lobbyMember(a.arg) && lobby.state == kPcHubLobbyOpen) {
                removeMember(a.arg);
                pushLobby = true;
            }
            break;
        case kActSpectatorJoin:             // round SV2
            if (lobby.state == kPcHubLobbyOpen) {
                addSpectator(Spectator(a.arg));
                pushLobby = true;
            }
            break;
        case kActHostMoves:                 // round SV2 (spectators:moved): the host makes you a spectator
            if (lobby.state == kPcHubLobbyOpen && lobbyMember(kYouId) && !switchPlace(kYouId, true)) {
                HostLog("hub", "fake: the host makes you a spectator");
                pushLobby = true;
            }
            break;
        case kActHostStart:
            if (lobby.state == kPcHubLobbyOpen && allReady())
                startLobbyRace();
            break;
        case kActGone:
            if (lobby.state == kPcHubLobbyNone)
                break;
            dropLobbyTimers();
            drop(kActMatch), drop(kActRaceReady);
            memset(&lobby, 0, sizeof lobby);
            out.lobbyGone(a.arg, a.arg == kPcHubLobbyKicked ? "The host removed you from the lobby." :
                                                              "The host closed the lobby.");
            break;
        }
    }
};

} // namespace

namespace {
FakeBackend gFake;
bool gParsed;
} // namespace

PcHubBackend* PcHubNewFake(const char* script)
{
    if (!gParsed) {
        gParsed = true;
        gFake.parse(script);
    }
    return &gFake;
}
