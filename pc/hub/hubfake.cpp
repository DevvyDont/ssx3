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
//   fill_ai[:S]     quick match finds 2 riders, then AI riders fill the rest at S s (default 10)
//   every:S         quick match finds a rider every S s (default 2)
//   leaver          a lobby member leaves 12 s after joining
//   race[:S]        round H2: S s after race.ready (default 20) made-up results (race.results); after a quick match
//                   the Race Again vote opens: the fake riders vote yes at 2 s and 4 s; a majority gives match.found on
//                   the next track, 20 s without one closes the vote (back to the hub). Off by default.
//   gap:S           round MH: the made-up results' places S s apart (default 2.3; past a minute: fork issue #38's gaps)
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hub.h"
#include "../../host/plat/hostlog.h"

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
    kActRaceReady,
    kActMemberJoin,     ///< a fake rider joins your lobby (arg: the fake rider)
    kActMemberReady,    ///< a lobby member readies (arg: the account id)
    kActMemberLeave,    ///< a lobby member leaves (arg: the account id)
    kActHostStart,      ///< the fake host starts the race (a joined lobby)
    kActGone,           ///< kicked or closed (arg: the event type)
    kActResults,        ///< round H2 (race:S): made-up results (arg 1: from a lobby)
    kActVoteYes,        ///< a fake rider votes Race Again (arg: the account id)
    kActVoteClose,      ///< the vote's 20 s are up
    kActRecords         ///< round LB3: a records read's answer (req)
};

struct Action {
    unsigned int at;
    int act;
    int arg;
    int error;
    PcHubRequest req;
};

/** The fake riders: names and ranked riders (character ids; Moby 0, Kaori 1, Allegra 2, Mac 3, Zoe 4, Griff 5,
 *  Elise 6, Nate 7, Psymon 8, Viggo 9). Several rank Zoe first, as the default list does, to show the rule. */
struct Fake {
    const char* name;
    int level;
    signed char ranks[kPcHubSlots];
};
const Fake kFakes[] = {
    {"kaori_s", 0, {4, 1, 6, 2, 7, 3}},
    {"snowcat", 0, {8, 4, 9, 5, 0, 6}},
    {"jmac", 0, {3, 7, 4, 0, 5, 9}},
    {"moby_fan", 0, {0, 4, 8, 5, 9, 6}},
    {"griffster", 0, {5, 4, 2, 1, 3, 8}},
    {"allegra22", 0, {2, 6, 1, 4, 7, 0}},
};
const int kNumFakes = sizeof kFakes / sizeof kFakes[0];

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
    int raceMs;                     ///< race:S (0: off)
    int gapMs;                      ///< round MH: gap:S, the made-up results' places apart (ms)
    int error;                      ///< PcHubError to inject (0 none)
    int gone;                       ///< kPcHubLobbyKicked / kPcHubLobbyClosed to inject (0 none)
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

    FakeBackend()
        : fillAi(false), leaver(false), fillAiMs(10000), everyMs(2000), raceMs(0), gapMs(2300), error(0), gone(0),
          now(0),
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
            } else if (!strcmp(tok, "every") && *arg) {
                everyMs = atoi(arg) * 1000;
            } else if (!strcmp(tok, "race")) {
                raceMs = (*arg ? atoi(arg) : 20) * 1000;
            } else if (!strcmp(tok, "gap") && *arg) {
                gapMs = (int)(atof(arg) * 1000.0);
            } else if (!strcmp(tok, "leaver")) {
                leaver = true;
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
        static const int kLobbyActs[] = {kActMemberJoin, kActMemberReady, kActMemberLeave, kActHostStart, kActGone};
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
        m.level = f.level;
        for (int k = 0; k < kPcHubSlots; k++)
            m.riders.rank[k].character = f.ranks[k];
        m.assigned = -1;
        return m;
    }
    static PcHubMember You(const PcHubRiders& riders)
    {
        PcHubMember m;
        memset(&m, 0, sizeof m);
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

    // ---- requests ----
    virtual void send(const PcHubRequest& r)
    {
        HostLog("hub", "fake: request %d kind %d", r.id, r.kind);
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
            queue.aiFillInMs = fillAi ? fillAiMs : 60000;
            queueStart = now;
            at(200, kActReply, 0, &r);
            at(0, kActQueueTick, 0);
            if (fillAi)
                at(fillAiMs, kActAiFill, 0);
            break;
        case kPcHubReqQueueCancel:
            drop(kActQueueTick), drop(kActAiFill), drop(kActMatch), drop(kActRaceReady);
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
            at(300, kActReply, 0, &r);
            pushLobby = true;
            at(2000, kActMemberJoin, 0);
            at(4000, kActMemberJoin, 1);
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
        case kPcHubReqTracks:                               // round TO: no Track Packs on the made-up hub
            at(100, kActReply, 0, &r);
            break;
        default:
            at(100, kActReply, 0, &r, kPcHubNotAllowed);
            break;
        }
    }

    // ---- round H2: results and the Race Again vote (race:S) ----

    /** Made-up standings of the raced match: its riders in a fixed shuffle, times 1:58 + 2.3 s a place (gap:S). */
    void sendResults(PcHubSink& out, bool fromLobby)
    {
        static const int kOrder[kPcHubSlots] = {2, 0, 4, 1, 5, 3};
        PcHubLastRace r;
        memset(&r, 0, sizeof r);
        r.raceId = 500 + lastMatch.id;
        r.fromLobby = fromLobby;
        r.track = lastMatch.track;
        for (int p = 0; p < lastMatch.count && p < kPcHubSlots; p++) {
            int slot = kOrder[p] < lastMatch.count ? kOrder[p] : p;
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
        PcHubBoardIdOf(r.track, kPcHubFormatNone, r.board, sizeof r.board);     // round LB3: its board
        out.results(r);
        if (fromLobby)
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
        while (match.count < kPcHubSlots) {
            PcHubMember& ai = match.riders[match.count++];
            memset(&ai, 0, sizeof ai);
            ai.id = -1;
            ai.assigned = -1;
            snprintf(ai.name, sizeof ai.name, "AI rider");
        }
        PcHubAssign(match.riders, match.count);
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
            out.queue(queue), pushQueue = false;
        if (pushLobby && lobby.state != kPcHubLobbyNone) {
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
            out.reply(a.req, a.error, 0);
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
            if (error != kPcHubUnreachable)
                out.status(s);
            out.reply(a.req, s.error, 0);
            break;
        }
        case kActMe: {
            if (!a.error && error != kPcHubUnreachable) {
                PcHubMe m;
                memset(&m, 0, sizeof m);
                m.id = kYouId;
                snprintf(m.name, sizeof m.name, "%s", kYouName);
                m.nameSet = true;                           // round H5: the Fake is signed in, named
                snprintf(m.account, sizeof m.account, "Test name");
                out.me(m);
            }
            out.reply(a.req, a.error ? a.error : error == kPcHubUnreachable ? error : 0, 0);
            break;
        }
        case kActQueueTick:
            if (queue.state != kPcHubQueueSearching)
                break;
            queue.elapsedMs = (int)(now - queueStart);
            if (queue.aiFillInMs >= 0)
                queue.aiFillInMs = (fillAi ? fillAiMs : 60000) - queue.elapsedMs;
            if (queue.aiFillInMs < 0)
                queue.aiFillInMs = 0;
            if (queue.elapsedMs >= everyMs * queue.found && queue.count < kPcHubSlots &&
                !(fillAi && queue.count >= 3)) {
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
        case kActVoteYes:
            voteYes(a.arg);
            break;
        case kActRecords:
            recordsAnswer(a.req, out);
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
                if (you && !you->host && allReady())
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
