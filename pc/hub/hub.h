// pc/hub/hub.h: the online hub's client (round H1; notes/online/HUB.md sections 5, 6 and 12). Host build only.
//
// The front end's online pages (pc/hub/hubpages.cpp, hubriders.cpp) talk to the online service through PcHub, never
// to a network directly:
//   - requests are asynchronous: each call returns at once with a request id; its reply arrives later as an event
//     (kPcHubReply, with the id and an error kind);
//   - the service's pushed events (queue.status, match.found, race.ready, lobby.updated ...) arrive as events too;
//   - a page calls PcHubUpdate() once a frame from its onUpdate: the back end advances, every event that is due
//     updates the client's model (the status, you, the queue, the lobby, the match, the race), then waits in a queue
//     the page drains with PcHubPoll(). Nothing blocks the game thread.
// The back end behind it is chosen by the setting online_hub: "fake" (pc/hub/hubfake.cpp, in process, scripted by
// online_fake; no network; round H1) or "http" (pc/hub/hubhttp.cpp, round H2: REST + server-sent events to the
// service at online_service, today tools/online/hub_stub.py on loopback): send() hands a request to its worker
// thread, pump() moves the finished replies and the stream's events into the sink on the main thread.
// Round H2's hand-off (pc/hub/hubrace.cpp): a race.ready with a connect token starts pc/net's online race from the
// front end (PcHubUpdate drives it, so any hub page does); after the race's results the front end reopens on the hub
// (the lobby, or the hub's first page) instead of the title.
//
// The Riders list (the user's Riders menu, HUB.md section 11): six distinct characters ranked 1-6, each with its
// look. It is kept in the PC-only save (<save folder>/pc/hub.txt, never the retail save) with the player's other hub
// choices, and sent to the service (putRiders) when it changes. A race gives every human one of their six riders by
// the priority rule (PcHubAssign).
#ifndef PC_HUB_HUB_H
#define PC_HUB_HUB_H

enum {
    kPcHubSlots = 6,            ///< riders in a race, members in a lobby, ranks in a Riders list
    kPcHubCharacters = 10,      ///< SSX 3's characters, by id: 0 Moby ... 9 Viggo (PcHubCharacterName)
    kPcHubNameMax = 13,         ///< a rider name: 3-12 characters and the NUL (the race descriptor's 12 bytes)
    kPcHubCodeLen = 6,          ///< a lobby code's characters
    kPcHubLookItems = 8,        ///< a look's equipped bolt-on ids (H4: by slot type)
    kPcHubTextMax = 96,         ///< an event's text, a status message
    kPcHubTokenBytes = 308      ///< a connect token (notes/online/TOKENS.md section 2; pc/net/secure.h kSecTokenBytes)
};

/** The kinds of error a request can end with (HUB.md section 2.7). */
enum PcHubError {
    kPcHubOk = 0,
    kPcHubUnreachable,          ///< no network, or the service does not answer
    kPcHubMaintenance,          ///< the service is in maintenance (its message says why)
    kPcHubSignedOut,            ///< the session expired or was revoked (401): sign in again (H5)
    kPcHubBanned,               ///< the account is banned
    kPcHubOldBuild,             ///< this build is older than the service accepts (426): Update needed
    kPcHubDataMismatch,         ///< the game data's hash is not one the service accepts (409 data_mismatch)
    kPcHubLobbyFull,            ///< the lobby has six members (409)
    kPcHubLobbyNotFound,        ///< no lobby has that code (404)
    kPcHubNotAllowed,           ///< the call needs the host, or the lobby's state forbids it
    kPcHubNoServer,             ///< no race server is free in the region
    kPcHubErrorCount
};

/** The events PcHubPoll returns. */
enum PcHubEventType {
    kPcHubReply = 1,            ///< a request finished: request, error, text
    kPcHubStatusChanged,        ///< GET /v1/status answered: PcHubGetStatus()
    kPcHubMeChanged,            ///< GET /v1/me answered: PcHubGetMe()
    kPcHubQueueChanged,         ///< queue.status: PcHubGetQueue()
    kPcHubMatchFound,           ///< match.found (a quick match, or a lobby's start): PcHubGetMatch()
    kPcHubRaceReady,            ///< race.ready: PcHubGetRace(); the hand-off to pc/net (H3)
    kPcHubLobbyChanged,         ///< lobby.updated: PcHubGetLobby()
    kPcHubLobbyClosed,          ///< lobby.closed: the lobby is gone (text: why)
    kPcHubLobbyKicked,          ///< lobby.kicked: the host removed you
    kPcHubResultsChanged,       ///< race.results: the last race's standings, PcHubGetLastRace()
    kPcHubVoteChanged           ///< vote.updated / vote.closed: the Race Again vote, PcHubGetVote()
};

/** The requests (PcHubRequest::kind). */
enum PcHubRequestKind {
    kPcHubReqStatus = 1,        ///< GET /v1/status
    kPcHubReqMe,                ///< GET /v1/me
    kPcHubReqRiders,            ///< PUT /v1/me/riders {riders}
    kPcHubReqQueue,             ///< POST /v1/queue {mode, pool, region, riders}
    kPcHubReqQueueCancel,       ///< DELETE /v1/queue/{ticket}
    kPcHubReqLobbyCreate,       ///< POST /v1/lobbies {settings}
    kPcHubReqLobbyJoin,         ///< POST /v1/lobbies/{code}/join
    kPcHubReqLobbyLeave,        ///< POST /v1/lobbies/{id}/leave
    kPcHubReqLobbyReady,        ///< POST /v1/lobbies/{id}/ready {ready}
    kPcHubReqLobbySettings,     ///< PATCH /v1/lobbies/{id}/settings (host)
    kPcHubReqLobbyKick,         ///< POST /v1/lobbies/{id}/kick {member} (host)
    kPcHubReqLobbyStart,        ///< POST /v1/lobbies/{id}/start (host; every member ready)
    kPcHubReqVote,              ///< POST /v1/races/{id}/vote {again} (flag 1 / 0): Quick Match's Race Again
    kPcHubReqRejoin             ///< POST /v1/races/{id}/rejoin (race): the race's race.ready again (round H3)
};

/** A rider's look: the character and its gear (HUB.md section 5.2's look). */
struct PcHubLook {
    signed char character;                  ///< 0-9 (PcHubCharacterName)
    unsigned short items[kPcHubLookItems];  ///< equipped bolt-on ids; 0: the character's default (H4 fills them)
};

/** The account's ranked riders: rank[0] is priority 1. Six distinct characters. */
struct PcHubRiders {
    PcHubLook rank[kPcHubSlots];
};

/** A track and mode: an SSX 3 location, or a Track Packs track (pc/tracks/packs.h) by its engine name. */
struct PcHubTrack {
    int pack;                   ///< -1: SSX 3 (location); else PcPack
    int location;               ///< SSX 3's location (eBELocationID) when pack is -1
    char engine[12];            ///< the Track Packs track's engine name when pack >= 0
    char title[32];             ///< the name the pages show
    int mode;                   ///< PcPackMode (0 race)
};

/** One rider in a lobby, a queue's line-up or a match. */
struct PcHubMember {
    int id;                     ///< the account (0: an open slot; -1: an AI rider)
    char name[kPcHubNameMax];
    int level;                  ///< the online level (0: none yet: the slot is drawn empty, HUB.md section 11)
    int progress;               ///< the progress icon (0: the default)
    PcHubRiders riders;         ///< their ranked riders
    int order;                  ///< the priority rule's order: a lobby's ready order (1, 2, ...; 0 not ready), a
                                ///< quick match's queue order (1: the longest waiting)
    signed char assigned;       ///< the character the race gives them (PcHubAssign; -1: not yet)
    bool host;                  ///< the lobby's host
    bool ready;                 ///< ready in a lobby
    bool again;                 ///< voted Race Again (after a quick match's race)
    bool you;                   ///< this client's account
};

/** GET /v1/status. */
struct PcHubStatus {
    bool known;                 ///< answered at least once
    int error;                  ///< PcHubError of the last answer (unreachable, maintenance, old build)
    char message[kPcHubTextMax];    ///< the service's news or maintenance line
    char region[24];            ///< the region's name (one region: the server's city)
    int pingMs;
    int ridersOnline, racesRunning, searching;
};

/** GET /v1/me. */
struct PcHubMe {
    bool known;
    int id;
    char name[kPcHubNameMax];
    int level, progress;
    int activeRace;             ///< round H3: a race this account is still in (Rejoin Race), 0 none
};

enum PcHubQueueState { kPcHubQueueIdle = 0, kPcHubQueueSearching, kPcHubQueueFound };

/** The quick match request. */
struct PcHubQueueRequest {
    int mode;                   ///< PcPackMode (race)
    int pool;                   ///< 0 every track all riders have, 1 SSX 3 only, 2 Track Packs only
    int region;                 ///< 0 Auto
};

/** queue.status. */
struct PcHubQueue {
    int state;                  ///< PcHubQueueState
    int ticket;
    int found, needed;          ///< riders found (you included) and wanted (6)
    int elapsedMs;              ///< time searching
    int aiFillInMs;             ///< time until AI riders fill the rest (-1: no fill)
    bool waitingServer;         ///< found, but no race server is free yet
    int count;
    PcHubMember members[kPcHubSlots];
};

enum PcHubLobbyState { kPcHubLobbyNone = 0, kPcHubLobbyOpen, kPcHubLobbyStarting, kPcHubLobbyRacing };

/** A lobby's race settings (PATCH /v1/lobbies/{id}/settings). */
struct PcHubLobbySettings {
    PcHubTrack track;
    int emptySlots;             ///< 0 AI riders, 1 left empty
    int visibility;             ///< 0 invite only (a code), 1 friends
    int region;                 ///< 0 Auto
};

/** lobby.updated. */
struct PcHubLobby {
    int state;                  ///< PcHubLobbyState (none: not in a lobby)
    int id;
    char code[kPcHubCodeLen + 1];
    PcHubLobbySettings settings;
    int count;                  ///< members (the open slots follow)
    PcHubMember members[kPcHubSlots];
};

/** match.found. */
struct PcHubMatch {
    bool known;
    int id;
    bool fromLobby;
    PcHubTrack track;
    char server[24];
    int pingMs;
    int startsInMs;             ///< loading starts in (at the event)
    int count;                  ///< 6: humans first, then AI riders (id -1)
    PcHubMember riders[kPcHubSlots];
};

/** race.ready: what pc/net needs to connect (the hand-off, pc/hub/hubrace.cpp). */
struct PcHubRace {
    bool known;
    int raceId;
    int slot;                   ///< your slot in the race descriptor
    char server[32];            ///< "ip:port"
    int expiresMs;              ///< the connect token's life
    int tokenBytes;             ///< kPcHubTokenBytes with a connect token (the Http back end); 0: none (the Fake)
    unsigned char token[kPcHubTokenBytes];  ///< the connect token (secret: never logged)
};

/** One rider of the last race's standings (race.results; from the race server's report). */
struct PcHubStanding {
    int place;                  ///< 1-6
    int id;                     ///< the account (-1: an AI rider)
    char name[kPcHubNameMax];
    signed char character;      ///< the character ridden (-1: not known)
    bool you;
    bool autoRode;              ///< the server's bot rode this rider for part of the race (AUTO)
    bool finished;              ///< crossed the finish line
    int timeMs;                 ///< the race time (-1: did not finish)
    int slot;                   ///< the descriptor slot
};

/** race.results: the last race (HUB.md section 2.6). */
struct PcHubLastRace {
    bool known;
    int raceId;
    bool fromLobby;
    PcHubTrack track;
    int count;
    PcHubStanding riders[kPcHubSlots];  ///< by place
};

/** vote.updated: Quick Match's Race Again vote (a majority: match.found on a new track; 20 s without one: closed). */
struct PcHubVote {
    bool open;
    int yes;                    ///< riders who voted yes
    int needed;                 ///< yes votes that carry it
    int voters;                 ///< humans of the race who can vote
    int leftMs;                 ///< time left (at the event)
    bool mine;                  ///< you voted yes
};

/** An event (PcHubPoll). */
struct PcHubEvent {
    int type;                   ///< PcHubEventType
    int seq;                    ///< 1, 2, ... in arrival order
    int request;                ///< kPcHubReply: the request's id
    int kind;                   ///< kPcHubReply: the request's PcHubRequestKind
    int error;                  ///< PcHubError
    char text[kPcHubTextMax];   ///< a reply's or an error's words for the player
};

/** A request as the back end sees it. */
struct PcHubRequest {
    int id;
    int kind;                   ///< PcHubRequestKind
    PcHubRiders riders;         ///< riders, queue, create, join: the account's riders
    PcHubQueueRequest queue;
    PcHubLobbySettings settings;
    char code[kPcHubCodeLen + 1];
    int flag;                   ///< ready: 1 / 0
    int member;                 ///< kick: the member's account id
    int race;                   ///< rejoin: the race's id (PcHubMe::activeRace)
};

/** Where a back end puts what it has for the client (main thread, during pump). */
struct PcHubSink {
    virtual ~PcHubSink() {}
    /** A request finished: @p error a PcHubError, @p text the player's words (may be 0). */
    virtual void reply(const PcHubRequest& req, int error, const char* text) = 0;
    virtual void status(const PcHubStatus& s) = 0;
    virtual void me(const PcHubMe& m) = 0;
    virtual void queue(const PcHubQueue& q) = 0;
    virtual void match(const PcHubMatch& m) = 0;
    virtual void race(const PcHubRace& r) = 0;
    virtual void lobby(const PcHubLobby& l) = 0;
    /** The lobby is gone for you: @p type kPcHubLobbyClosed or kPcHubLobbyKicked, @p why the words. */
    virtual void lobbyGone(int type, const char* why) = 0;
    /** race.results (round H2). */
    virtual void results(const PcHubLastRace& r) = 0;
    /** vote.updated / vote.closed (round H2); @p yesIds the accounts voting yes (the quick match's riders' again). */
    virtual void vote(const PcHubVote& v, const int* yesIds, int yesCount) = 0;
};

/** A back end: the Fake (in process) or the Http one (round H2). */
struct PcHubBackend {
    virtual ~PcHubBackend() {}
    /** Its name in the log and the settings ("fake"). */
    virtual const char* name() const = 0;
    /** Takes a request; never blocks (an Http back end queues it for its worker thread). */
    virtual void send(const PcHubRequest& req) = 0;
    /** Advances to @p nowMs (the client's clock) and gives @p out what is due. Main thread, once a frame. */
    virtual void pump(unsigned int nowMs, PcHubSink& out) = 0;
};

/** The Fake back end (pc/hub/hubfake.cpp), scripted by @p script (the setting online_fake). */
PcHubBackend* PcHubNewFake(const char* script);
/**
 * The Http back end (pc/hub/hubhttp.cpp): the service at @p address ("ip:port", plain HTTP: loopback only until the
 * real service, N4), signed in as @p name (the rider name stand-in until H5's sign-in; "" lets the service pick).
 */
PcHubBackend* PcHubNewHttp(const char* address, const char* name);

// ---- the client ----

/** 1 when the setting `online` is on (classic = 1: off): the main menu's Online row and the hub. */
int PcHubEnabled(void);
/** Advances the back end and moves what is due into the model and the event queue. Once a frame (the pages). */
void PcHubUpdate(void);
/** The next event, or 0 when none is waiting (@p ev filled). */
int PcHubPoll(PcHubEvent* ev);
/** Drops every waiting event (a page that opens starts from the model). */
void PcHubFlush(void);
/** The client's clock in ms: the game's frames at 59.94 Hz (PlatInputFrame), the same in real time and lockstep. */
unsigned int PcHubNowMs(void);

// Requests: each returns its request id (> 0); the reply is a kPcHubReply event with that id.
int PcHubRequestStatus(void);
int PcHubRequestMe(void);
int PcHubQueueStart(const PcHubQueueRequest& q);
int PcHubQueueCancel(void);
int PcHubLobbyCreate(const PcHubLobbySettings& s);
int PcHubLobbyJoin(const char* code);
int PcHubLobbyLeave(void);
int PcHubLobbyReady(bool ready);
int PcHubLobbySetSettings(const PcHubLobbySettings& s);
int PcHubLobbyKick(int member);
int PcHubLobbyStart(void);
/** Quick Match's Race Again vote: yes or no (kPcHubReqVote). */
int PcHubRaceAgain(bool yes);
/** Rejoin Race (round H3): the service sends the race's race.ready again; the hand-off follows (kPcHubReqRejoin). */
int PcHubRejoin(void);
/**
 * Round H3: the newest race hand-off failure (the race server unreachable, a refusal), once: @return 1 with the
 * reason in @p why (the error popup), else 0.
 */
int PcHubTakeRaceFailure(char* why, int size);

// The model (the last state the service sent).
const PcHubStatus& PcHubGetStatus(void);
const PcHubMe& PcHubGetMe(void);
const PcHubQueue& PcHubGetQueue(void);
const PcHubLobby& PcHubGetLobby(void);
const PcHubMatch& PcHubGetMatch(void);
const PcHubRace& PcHubGetRace(void);
const PcHubLastRace& PcHubGetLastRace(void);
const PcHubVote& PcHubGetVote(void);
/** 1 from a race.ready with a token until the front end is back from that race (pc/hub/hubrace.cpp), else 0. */
int PcHubRacing(void);
/** You in the lobby, or 0. */
const PcHubMember* PcHubLobbyYou(void);

// ---- the Riders list and the player's choices (pc/hub.txt) ----

/** The account's ranked riders (loaded from the PC save once; the default list when there is none). */
const PcHubRiders& PcHubGetRiders(void);
/** Sets and saves the ranked riders (they must be six distinct characters), and sends them to the service. */
void PcHubSetRiders(const PcHubRiders& r);
/** The default Riders list: character select's first six (Zoe, Moby, Psymon, Griff, Viggo, Elise). */
void PcHubDefaultRiders(PcHubRiders* r);
/** 1 when @p r holds six distinct characters 0-9. */
int PcHubRidersValid(const PcHubRiders& r);
/** The last quick match choices, and the lobby settings Create Lobby starts from. */
const PcHubQueueRequest& PcHubGetQueueChoices(void);
void PcHubSetQueueChoices(const PcHubQueueRequest& q);
const PcHubLobbySettings& PcHubGetLobbyChoices(void);
void PcHubSetLobbyChoices(const PcHubLobbySettings& s);

// ---- shared rules ----

/**
 * The priority rule (HUB.md section 12): the humans of a race, in the rule's order (PcHubMember::order ascending,
 * then the account id), each take the highest-ranked character of their Riders list that no one before them took.
 * Six distinct ranks against at most five riders ahead means everyone gets one of their six. AI slots are left to
 * the game, which picks AI riders from the characters left at the load (RACE.md section 2). Fills @p m[i].assigned
 * for the humans (id > 0) of @p m[0 .. @p n - 1].
 */
void PcHubAssign(PcHubMember* m, int n);
/** A character's name ("Zoe"), or "?" for an id out of range. */
const char* PcHubCharacterName(int character);
/** Character select's order of the ten characters: index -> character id. */
int PcHubCharacterAt(int index);
/** An error kind's words for the player. */
const char* PcHubErrorText(int error);

#endif /* PC_HUB_HUB_H */
