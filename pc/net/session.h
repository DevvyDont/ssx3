// pc/net/session.h: the online session's server and client state machines (round N1B; docs/online/SESSION.md,
// DESIGN.md 4.1, 5). Host build only; independent of the game: the game's adapter (pc/net/netgame.cpp) and the
// self-test's fake simulation (pc/net/nettest.cpp) drive it with ticks, pads, hashes and the host clock.
//
// The timeline is the server's: it closes input frame T at tick T's deadline (each slot's input if it arrived, else
// its last one), simulates T once and broadcasts the frame. Clients run ahead of it by their one-way latency plus a
// lead margin, kept by nudging their tick rate (time dilation, +/-2%), apply their own input at once, predict the
// other slots from their last confirmed input, and roll back to the first tick whose confirmed input differs from
// what they used. Prediction is capped at 15 ticks past the newest confirmed frame (the client slows down instead).
//
// Round N1C (DESIGN 4.6): a slot whose client goes silent for 500 ms is driven by the server's input bot (the frames
// flag it kNetSlotAuto). The player gets it back by a handover: its client catches up on the server's input log (the
// whole race is kept on both sides), reports "caught up", and the server answers with the tick T_r from which the
// player's input counts again (the frames' ctrlFrom). A client that rejoins after a crash connects with its slot's
// resume token; a hash mismatch makes the client report the groups, resynchronise (the caller reloads the race and
// fast-forwards the log) and hand over the same way; after a second one it only watches. A spectator connects at any
// time, fast-forwards the log and then runs near-live behind the server (round SV1: a round trip + kNetFinishLag
// ticks, as a finished rider since round SR; was kNetSpectateLag), never predicting; a hash mismatch reloads it and
// fast-forwards again (round N1F).
//
// Round SV1 (docs/online/SPECTATORS.md): up to kNetMaxSpectators spectators besides the human slots. A spectator's
// entry is freed by its goodbye or kNetSpectatorGoneMs of silence (at any time), and a secure server gives a spectator
// that comes back (its token's id, or its player's) the entry it had. Each spectator says which rider it shows
// (WATCH, resent every kNetWatchResendMs) and the server tells every client how many spectators watch each rider
// (WATCHERS, on a change and every kNetWatchersResendMs): the riders' HUD eye count. Presentation only: never in the
// frames, the hashes or the input log.
#ifndef PC_NET_SESSION_H
#define PC_NET_SESSION_H

#include "protocol.h"
#include "transport.h"

enum {
    kNetRing = 256,             ///< ticks of inputs, frames and hashes kept (a power of two)
    kNetMaxAhead = 60,          ///< the server ignores inputs more than this many ticks past its newest closed tick
    kNetPredictCap = 15,        ///< a fixed prediction cap's default (SSX3_NET_CAP=N; the default is adaptive)
    kNetEarlyWindow = 120,      ///< arrivals in the lead report's spread (2 s)
    kNetEarlyRecent = 15,       ///< arrivals in the lead report's mean (0.25 s)
    kNetAbsentMs = 500,         ///< a started client silent this long is absent: the bot drives its slot
    kNetPauseMs = 250,          ///< round VF: no server poll for this long: the server's own pause (its host's),
                                ///< not its clients' silence (PcNetServerPoll)
    kNetMaxSpectators = 4,      ///< spectator connections a server takes besides the human slots (round SV1: was 2)
    kNetMaxClients = kNetMaxSlots + kNetMaxSpectators,
    kNetSpectateLag = 180,      ///< ticks a spectator stayed behind the server before round SV1 (3 s); now near-live
                                ///< (PcNetClient::spectLag: SSX3_NET_SPECTATE_LAG sets a fixed lag, a test)
    kNetSpectatorGoneMs = 10000,    ///< round SV1: a spectator silent this long has left: its entry is freed
    kNetWatchResendMs = 500,    ///< round SV1: a spectator's WATCH again at least this often
    kNetWatchersResendMs = 1000,    ///< round SV1: the server's WATCHERS again at least this often
    kNetAwayShift = 8,          ///< round CTMDROP1: PcNetClient::usedAuto's ABSENT bits start here (after the AUTO ones)
    kNetFinishLag = 3,          ///< round SR: ticks a finished player's client stays behind the frames' arrival
    kNetTapLook = 60,           ///< round SR: ticks the tap-aware prediction looks back for a button's previous press
    kNetSpectatorResyncs = 3,   ///< a spectator's hash mismatches that reload and fast-forward (later ones only log)
    kNetHandoverTicks = 30,     ///< T_r: the caught-up tick + the round trip + this (a half second's notice)
    kNetBulkWindow = 1600,      ///< frames a client that is behind may have in flight beyond its acknowledgement
    kNetBulkPackets = 6,        ///< frame packets the bulk sender adds per call
    kNetCapAdaptive = 0         ///< PcNetClient::capFixed: the adaptive cap, ceil(RTT / tick) + lead + 4, <= 30
};

/** The server's input bot for an absent slot (DESIGN 4.6.1): fills @p out for @p tick from the server's simulation. */
typedef void (*PcNetBotFn)(int slot, int tick, PcNetPad* out);

// ---- the server ---------------------------------------------------------------------------------------------------

/** The server's configuration. */
struct PcNetServerCfg {
    PlatNetAddr bind;           ///< where to listen
    int numSlots;               ///< human slots (each needs a client before the start)
    uint8_t slotRider[kNetMaxSlots];  ///< each human slot's rider index in the race
    uint32_t buildId, dataHash, raceId;
    uint32_t tablesHash;        ///< round N6: the race tables (PcRaceTablesHash); a connect with others is refused
    const char* desc;           ///< the race descriptor sent in the accept (text, < kNetMaxDesc bytes)
    const PcNetSimCfg* sim;     ///< the conditioner (null: SSX3_NET_SIM)
    const PcSecServer* sec;     ///< round N3A: connect tokens and sealed datagrams (null: plain, LAN / test mode)
    int loadWaitMs;             ///< round H3: the load deadline: the race starts this long after the first ready
                                ///< player, the late ones on the bot (kNetLoadAuto); 0: wait for every slot.
                                ///< Round OL3: also the go's deadline: the go (kNetMsgGo) this long after the
                                ///< first loaded player at the latest, the slots not loaded then AUTO
    int loadCapMs;              ///< round N5: the load cap: no slot ready this long after the open, the race starts
                                ///< on the bot (every slot late), or is called off with no client in it; 0: none
    int loadStallMs;            ///< round OL4: a slot whose load has not moved this long (its percent, its step, its
                                ///< LOADING itself) is stalled: the go need not wait for it; 0: never stalled
    int goSyncMs;               ///< round LS: the go comes this much later than its lead (the loading screens' SYNCING:
                                ///< every rider READY for a moment before the intro); 0: none. Default kNetGoSyncMs
    int minHumans;              ///< round R2: a ranked match's fewest players at the go (the descriptor's min_humans):
                                ///< with fewer connected then, each slot not connected is logged as a no-show and the
                                ///< race is called off (PcNetServer::calledOff) before its go; 0: none (every race
                                ///< but a ranked one)
    int holdAbsent;             ///< round K4: a career segment (pc/ctm PcCtmHoldsAbsent): an absent player (silent,
                                ///< its goodbye) is only marked absent, no bot takes its slot (pc/ctm holds the world
                                ///< and ends the segment past its grace); 0: the bot drives, as every race. Round
                                ///< CTMDROP1: a solo career only: in co-op the bot drives, the partner rides on
    int career;                 ///< round CTMDROP1: a career segment: a held server speaks every kNetHeldSayMs, and a
                                ///< desync counts towards "it watches the rest" for kNetDesyncForgetTicks only (a
                                ///< world runs for hours)
};

/**
 * Round LS (HUB.md section 35): once the go's condition is met (every rider loaded, the load deadline or every slow
 * load stalled; not the load cap, where nobody waits on a loading screen) the go's time is this much later than its
 * lead, so every loading screen holds on SYNCING together before the intros. Presentation only: the race's timeline
 * counts from the go (the intros, the barrier, the start) and the AUTO deadlines before the go are unchanged.
 * SSX3_NET_GO_SYNC=MS overrides it on the race server (0: none, as before round LS).
 */
enum { kNetGoSyncMs = 2500 };

enum {
    kNetSilentMs = 10000,           ///< a client gives the server up after this much silence
    kNetCareerSilentMs = 30000,     ///< round CTMDROP1: ... in a co-op career: back in place after a longer cut
    kNetHeldSayMs = 100,            ///< round CTMDROP1: a career's held server sends each client a packet this often
    kNetDesyncForgetTicks = 3600    ///< round CTMDROP1: a career's desyncs this far apart are not counted together
};

/**
 * Round OL4 (SESSION.md section 33): a load that has not moved this long (no new percent from the slot) is stalled;
 * the go does not wait for it (SSX3_NET_LOAD_STALL overrides; the service's load deadline is 60 s). The game's load
 * bar eases toward each of its four steps' targets (cLoadTimer, 13.2 s estimate): its whole percent moves often early
 * in a step, then holds at the step's floor until the step ends (from about 17 s into the first step, 0 -> 43.5, and
 * 12 s into the third, 55 -> 93); the user's slower PC loaded 14-41 s after the other, so a slow step can hold the
 * percent still for ~25 s while the PC works. kNetLoadQuietMs: a load still this long shows as "No progress".
 */
enum { kNetLoadStallMs = 30000, kNetLoadQuietMs = 15000 };

/** One connected client, as the server sees it (a human slot, or a spectator). */
struct PcNetServerClient {
    int used, peer, ready, started, absent;
    int spectator;              ///< watches only (no slot, no inputs)
    uint32_t nonce, token;      ///< token: the slot's resume token
    uint64_t tokenId, playerId; ///< a secure server's: the connect token that holds the slot (a rejoin shows it again)
    int autoMode;               ///< the bot drives the slot (from autoFrom) until handTick
    int autoFrom, handTick;     ///< the bot's first tick; T_r once the client caught up (-1: none yet)
    int ctrlFrom;               ///< the first tick of the player's current control (0, or the last handover's T_r)
    int desyncs, desyncTick;    ///< desyncs reported in this race, the newest one's tick
    uint64_t desyncMask;
    int sentTo;                 ///< the bulk sender's newest frame sent (a client behind the server)
    uint64_t ackNs;             ///< when frameAck last advanced (the bulk sender goes back after a silence)
    uint32_t botTicks, handovers, rejoins;
    PcNetPad in[kNetRing];      ///< received inputs, by tick
    int inTick[kNetRing];       ///< which tick each entry of in[] holds (-1: none)
    int inputAck;               ///< every input up to this tick is held or moot (closed)
    int frameAck;               ///< the client holds every frame up to this tick
    int ownUntil;               ///< round CTMDROP1: absent in a career: its own inputs run to this tick, then the bot
    int fresh;                  ///< round CTMDROP1: a new process took the slot back (it knows nothing of the race yet)
    PcNetPad applied[kNetRing]; ///< the pad the server used at each tick
    int appliedTick[kNetRing];
    PcNetPad last;              ///< the input repeated for a tick whose input is missing
    unsigned int pendingPress;  ///< press edges lost in late inputs, carried into the next open tick
    unsigned char pendingVal[kNetCarryButtons];
    uint32_t echoUs;            ///< the client's newest clock reading, and when it arrived
    uint64_t echoAtNs, lastInNs, lastStartNs, lastResendNs;
    int early[kNetEarlyWindow]; ///< arrival earliness of the newest inputs, 1/256 tick
    int earlyN, earlyPos;
    uint32_t nInputs, nLate, nMissing, nCarried, nAhead, nDup;   ///< statistics
    int loadPct;                ///< round H3: the newest kNetMsgLoading (0 .. 100)
    int late;                   ///< round H3: not ready at the start (the deadline): the bot's from tick 0
    int readyHeat;              ///< round OL1a: the newest heat whose barrier the client reported (READY's heat)
    int heatGo;                 ///< round OL1a: an input at or past the heat's first tick came (START is not resent)
    int loaded;                 ///< round OL3: the client's load is done (LOADING 101): it waits for the go
    uint64_t goSentNs;          ///< round OL3: the newest GO sent to it
    uint64_t connectNs;         ///< round OL4: its connect
    uint64_t loadMoveNs;        ///< round OL4: its load's last move (the connect, a LOADING with a new percent)
    int stalled;                ///< round OL4: not loaded, no move for cfg.loadStallMs: the go does not wait for it
    int watching;               ///< round SV1: a spectator's shown rider (WATCH: cAI::Riders index), -1 none
    int joining;                ///< round K12b: 1 while its new process joins from the partner's snapshot (no frames,
                                ///< reported absent; pc/net/snapjoin.cpp), 2 once restored (until its rider unparks)
    int joinTick;               ///< round K12b: the snapshot's race tick it restored (-1: none yet)
    uint64_t joinNs;            ///< round K12b: when the join began
};

/** The server. */
struct PcNetServer {
    PcNetTransport tr;
    PcNetServerCfg cfg;
    PcNetServerClient cl[kNetMaxClients];   ///< the human slots, then the spectators
    int started;                ///< PcNetServerStart was called
    uint64_t startNs;           ///< tick 0's due time
    uint32_t periodNs;
    int lastClosed;             ///< the newest closed tick (-1: none)
    uint64_t lastCloseNs;
    PcNetFrameRec* log;         ///< every closed frame of the race, by tick (a rejoin or a spectator replays it)
    int logCap;
    int logKeep;                ///< round K2: a world segment's window in ticks (0: the whole race; PcNetServerLogKeep)
    int logBase;                ///< log[i] is tick logBase + i (0 untrimmed)
    int hashBase;               ///< hashLog[i] / hashHave[i] / grpLog's i-th are hashed tick hashBase + i (ticks / 30)
    int hashTick[2];            ///< the two newest hashed ticks (-1: none) and their hashes
    uint64_t hash[2];
    uint64_t* hashLog;          ///< every hash of the race, by tick / kNetHashEvery (hashHave: which are known)
    unsigned char* hashHave;
    int hashCap;
    uint32_t* grpLog;           ///< the group hashes of every hashed tick (desync reports): kNetMaxGroups per tick / 30
    int grpCap;                 ///< grpLog's capacity in hashed ticks
    int numGroups;
    int endTick;                ///< the race's end (-1: running)
    PcNetBotFn bot;             ///< null: an absent slot repeats its last input
    uint64_t sendNs;            ///< the time base of the clock block (the server's clock)
    uint64_t loadDeadlineNs;    ///< round H3: when the late slots are left to the bot (0: no deadline runs)
    uint64_t loadSentNs;        ///< the newest kNetMsgLoadState round
    uint64_t loadCapNs;         ///< round N5: when the load cap falls (0: none; cfg.loadCapMs after the open)
    int heat;                   ///< round OL1a: the heat started last (1: the first; START carries it)
    int heatFirst;              ///< round OL1a: its first race tick
    struct {
        uint64_t startNs;
        int first;
    } heats[256];               ///< round HEATBODY: every later heat's start (START's heat is a byte): a rejoined
                                ///< client replays the race from tick 0 and leaves each heat's barrier by its START
    int endReqSlot;             ///< round OL1a: the slot whose END request came (-1: none; the caller checks the host)
    int restartReq[kNetMaxSlots];   ///< round SR1: each human slot's newest RESTART: the stage it is for (0: none;
                                    ///< the caller decides: a solo event's, later a vote)
    int eventAskLogged;         ///< round COCHAL: the second of the last refused End / Restart Event logged
    int restartFlag;            ///< round COCHAL: the mark's flag (kNetSlotRestart; a career event's kNetSlotEndEvent)
    int restartMark;            ///< round SR1: the slot whose granted restart the next closed tick flags (-1: none)
    PcNetCareerMsg careerIn[16];    ///< round K2: CAREER messages received, in order (PcNetServerCareerTake)
    uint8_t careerSlot[16];         ///< each one's slot
    int careerN;
    uint64_t goDeadlineNs;      ///< round OL3: the go's deadline (cfg.loadWaitMs after the first loaded slot; 0: none)
    uint64_t goNs;              ///< round OL3: when the loading screens are left, the server's clock (0: no go yet)
    uint64_t goSetNs;           ///< round LS: when the go was decided (the GO's fast resends count from it)
    int goWhy;                  ///< round OL3: kNetGo*
    uint64_t firstLoadedNs;     ///< round OL4: when the first slot was loaded (0: none yet)
    uint64_t waitLogNs;         ///< round OL4: the newest "waiting for" log line
    uint64_t pollNs;            ///< round VF: the newest poll's time (0: none yet)
    uint32_t pauses, pauseMaxMs;    ///< round VF: the server's own pauses (kNetPauseMs or more) and the longest
    int calledOff;              ///< round R2: 1 once the go found fewer players than cfg.minHumans: no go, no start
                                ///< (the caller exits as called off: pc/net/netgame.cpp kExitCalledOff)
    unsigned int noShows;       ///< round R5C: the human slots already logged as no-shows (a bit each: logged once)
    int goTimeChecked;          ///< round R5C: the ranked check at the go's time (the loading screens left) ran
    uint8_t watchers[kNetRiders];   ///< round SV1: the spectators watching each rider, as last sent (WATCHERS)
    uint64_t watchersNs;        ///< round SV1: when WATCHERS last went out (0: never)
    /** Round K12b: a JOIN message from human slot @p slot's client (pc/net/snapjoin.cpp; null: ignored). */
    void (*joinIn)(struct PcNetServer* s, int slot, const struct PcNetJoinMsg* m, uint64_t nowNs);
    /** Round K12b: 1 when human slot @p slot's new process may take it back by a snapshot join (null: never). */
    int (*joinWanted)(int slot);
    int watchersDirty;          ///< round SV1: a spectator's WATCH changed, came or left: WATCHERS at the next poll
};

/** Opens the server's socket. @return 0, or -1 */
int PcNetServerOpen(PcNetServer* s, const PcNetServerCfg* cfg);

/**
 * Receives everything due, answers connects and readies, sends the start while clients have not begun. Round VF:
 * a gap of kNetPauseMs or more since the last poll is the server's own pause (logged "the server was paused N ms"):
 * that time is not its clients' silence, and the ticks' schedule resumes where it stopped.
 */
void PcNetServerPoll(PcNetServer* s, uint64_t nowNs);

/** True when every human slot has a client that reported ready (at the load barrier). */
int PcNetServerAllReady(const PcNetServer* s);
/**
 * Round OL1a: true when every human slot that a present player holds (not absent, not on the bot) has reported the
 * barrier of heat @p heat (READY's heat). The bot's slots ride on without one.
 */
int PcNetServerHeatReady(const PcNetServer* s, int heat);
/** Round OL1a: heat @p heat starts: its first race tick @p firstTick is due at @p startNs (START, resent). */
void PcNetServerHeatStart(PcNetServer* s, int heat, int firstTick, uint64_t startNs);
/** Round OL1a: says goodbye to every client with @p reason (kNetByeHostEnd: the host ended the match). */
void PcNetServerBye(PcNetServer* s, int reason);

/**
 * Round OL3: after the go, every human slot that was loaded at it (not late) is at the load barrier (READY), and
 * there is one at least: the race may start (the late slots on the bot).
 */
int PcNetServerGoReady(const PcNetServer* s);

/** Round H3: true once the load deadline has passed (cfg.loadWaitMs after the first ready player), or (round N5) the
 *  load cap (cfg.loadCapMs after the open). */
int PcNetServerLoadDue(const PcNetServer* s, uint64_t nowNs);

/** Round N5: the human slots with a client in them now (connected, not gone: a goodbye, silence, a time-out). */
int PcNetServerPresent(const PcNetServer* s);

/** Announces the start: tick 0 is due at @p startNs (server clock), ticks every @p periodNs. A human slot that is not
 *  ready (the load deadline) starts on the bot (late; round H3). */
void PcNetServerStart(PcNetServer* s, uint64_t startNs, uint32_t periodNs);

/**
 * Tick @p tick's deadline: fixes its input frame (each slot's input if it arrived, else its last one; a lost press
 * edge carried in), keeps it, and sends every client the frames it does not hold yet.
 * @param out     receives the numSlots pads, in slot order, for the simulation
 * @param neutral every pad released (a tick whose inputs the simulation does not take, e.g. the pre-race: the frame
 *                says so too, so no client mispredicts it)
 */
void PcNetServerClose(PcNetServer* s, int tick, uint64_t nowNs, PcNetPad* out, int neutral);

/** Between ticks or after the end: sends each client the frames it still lacks (once a tick period at most). */
void PcNetServerResend(PcNetServer* s, uint64_t nowNs);

/**
 * The server's state hash after simulating @p tick (sent with the frames; call it every kNetHashEvery ticks) and its
 * @p n group hashes (kept for the desync reports; may be null).
 */
void PcNetServerHash(PcNetServer* s, int tick, uint64_t hash, const uint32_t* groups, int n);

/** Ends the race at @p tick (the frames say so; the clients stop after it). */
void PcNetServerEnd(PcNetServer* s, int tick);

/**
 * Round DC2: the race's end said again before the exit (call it before PcNetServerShutdown). A race server ends a race
 * in one instant (its last frames, three goodbyes, the exit), and a finished client runs a round trip and a few ticks
 * behind it on confirmed frames: one loss of that instant (DC1: a 0.3 s blip) left the client held at its finish line
 * for 10 s, then "Lost the race server" with no podium and no results. So at 0, 100, 250 and 450 ms every client is
 * sent the frames it has not acknowledged and a goodbye (@p reason: 0, or kNetByeHostEnd after the host's end), the
 * socket polled between; about 0.45 s more to the exit (the hub reads the standings line logged before it and keeps
 * the race's port until the process is gone). No client: returns at once.
 */
void PcNetServerEndRepeat(PcNetServer* s, int reason);

/** Says goodbye to every client and closes the socket. */
void PcNetServerShutdown(PcNetServer* s);

/** One line of statistics per slot into @p buf. */
void PcNetServerReport(const PcNetServer* s, char* buf, int cap);

/** The closed frame of tick @p t, or null when it is not closed (or before the log). */
const PcNetFrameRec* PcNetServerFrame(const PcNetServer* s, int t);
/** Round SR1: the next closed tick flags @p slot's frame kNetSlotRestart (the restart granted), once. */
void PcNetServerRestartMark(PcNetServer* s, int slot);
/** Round COCHAL: the same with flag @p flag (kNetSlotEndEvent). */
void PcNetServerFlagMark(PcNetServer* s, int slot, int flag);
/**
 * Round K2 (docs/online/CTM3_TECH.md 4.3): a world segment keeps only the last @p ticks of its frame log (and of its
 * hashes): the older go once the log passes the window by 4,096 ticks. No rejoin or spectator from tick 0 then; a
 * reconnect inside the window, a catch-up and a desync's snapshot resync work as before. 0: keep the whole race.
 */
void PcNetServerLogKeep(PcNetServer* s, int ticks);

// ---- the client ---------------------------------------------------------------------------------------------------

/** The client's states. */
enum PcNetClientState {
    kNetConnecting = 1,         ///< sending connects
    kNetAccepted,               ///< has its slot and the descriptor: loading
    kNetReady,                  ///< loaded, at the barrier: sending readies
    kNetStarted,                ///< has the start time
    kNetEnded,                  ///< the server ended the race, or said goodbye
    kNetFailed                  ///< rejected, or the server went silent
};

/** Who drives the client's own slot. */
enum PcNetCtrl {
    kNetCtrlPlayer = 1,         ///< the player, from ctrlFrom on (0 at the start; T_r after a handover)
    kNetCtrlCatchUp,            ///< the bot (a drop, a rejoin, a desync): the slot is remote; fast-forward, then T_r
    kNetCtrlWatch               ///< a spectator, or after a second desync: confirmed ticks only, near-live (round SV1)
};

/** The client's statistics. */
struct PcNetClientStats {
    uint32_t rollbacks, rollbackTicks, rollbackMax;  ///< rollbacks, ticks re-simulated, the deepest
    uint32_t depthHist[5];      ///< rollback depths 1, 2-4, 5-8, 9-15, 16+
    uint32_t hashChecked, hashBad, hashMissing;
    uint32_t lateOwn, carriedOwn;    ///< own inputs the server got late / had an edge carried
    uint32_t capTicks;          ///< ticks run with the prediction cap's slow-down
    uint32_t catchUpTicks;      ///< ticks run at the catch-up rate (more than 2 ticks late: a hitch)
    int firstBadHashTick;
    int predictMax;             ///< the deepest prediction (tick - confirmed)
    uint32_t holdMs;            ///< time spent holding (no tick: the prediction limit, or a frame not here yet)
    uint32_t holds, desyncs, handovers;
    uint32_t catchUpMs;         ///< the newest catch-up: from the loss (or the accept) to "caught up"
    int catchUpTicks2;          ///< and the ticks it fast-forwarded
    uint64_t ageNs;             ///< round NC: the frames' wait from their receipt to the tick top that took them
    uint32_t ageN;              ///< and their count (the depth's receipt-to-use part, docs/online/SESSION.md 40)
    uint32_t mispredicted;      ///< round NC: frames whose confirmed input differed from the one used (corrections)
    uint32_t misSlot[kNetMaxSlots];     ///< and, per slot, the frames whose input of that slot differed
};

/** The client. */
struct PcNetClient {
    PcNetTransport tr;
    int peer, state, rejectReason;
    PcNetRejectMsg rej;         ///< the server's refusal (its build id and data hash)
    int denied;                 ///< a secure server refused the connect token (PcSecDeny)
    uint32_t buildId, dataHash, nonce;
    uint32_t tablesHash;        ///< round N6: this machine's race tables (set after PcNetClientOpen; 0 in the tests)
    int wantSlot;
    uint32_t token;             ///< the resume token to connect with (0: a new player); the accept's afterwards
    int spectate;               ///< connect as a spectator
    PcNetAcceptMsg acc;         ///< the slot, the slots, the descriptor
    unsigned int descParts;     ///< round N8: the accept's descriptor parts held (bit k: from k x kNetDescPart)
    uint64_t lastSendNs, lastRecvNs, openNs, lastPollNs;
    int connectSecured;         ///< a CONNECT went out sealed (after the token handshake; round N3C)
    uint32_t offsetUs;          ///< server clock - client clock (us, modulo 2^32), from the fastest recent sample
    int offsetOk;
    uint32_t rttUs[16], offUs[16];   ///< the last 16 clock samples
    int clockN;
    double rttMs;               ///< the fastest recent round trip
    PcNetStartMsg start;
    uint64_t localStartNs;      ///< when the local tick 0 is due (client clock)
    int simTick;                ///< the newest tick the client has begun (-1: none)
    PcNetPad local[kNetRing];   ///< the local slot's inputs (as sent), by tick
    int localTick[kNetRing];
    int inputAck;               ///< the server holds (or no longer needs) every input up to this tick
    PcNetFrameRec* log;         ///< every confirmed frame, by tick (the whole race: catch-ups replay it)
    unsigned char* have;        ///< have[t]: frame t is held
    int logCap;
    int logKeep;                ///< round K2: a world segment's window in ticks (0: the whole race; PcNetClientLogKeep)
    int joinable;               ///< round K12b: a fresh process: its connect offers a snapshot join (kNetConnJoin)
    int join;                   ///< round K12b: the accept said: take the slot back by a snapshot join
    /** Round K12b: a JOIN message from the server (pc/net/snapjoin.cpp; null: ignored). */
    void (*joinIn)(struct PcNetClient* c, const struct PcNetJoinMsg* m, uint64_t nowNs);
    int logBase;                ///< log[i] / have[i] are tick logBase + i (0 untrimmed)
    int hashBase;               ///< srvHash[i] / srvHashSt[i] are hashed tick hashBase + i (ticks / 30)
    int confirmed;              ///< every frame up to this tick is held (-1: none)
    int ctrl;                   ///< PcNetCtrl
    int ctrlFrom;               ///< the first tick the player's input drives the own slot (0x7FFFFFFF: the bot's)
    int lostAt;                 ///< the first tick the bot drove the own slot (-1: none)
    int caughtUp;               ///< caught up after a loss: reporting it until a ctrlFrom comes
    uint64_t catchUpNs, lastCaughtNs, lastAckNs, serverTickNs;
    int catchUpFrom;            ///< the tick the newest catch-up started from
    int resync;                 ///< a desync: the caller must reload the race and fast-forward (PcNetClientRestart)
    int finished;               ///< round N5: the local race is past the finish line's flow (PcNetClientFinished)
    int unchecked;              ///< round N5: a desync not recovered: watching on, no hash compared (WatchOn)
    PcNetDesyncMsg desync;      ///< the newest desync report (resent until the server answers)
    int desyncSent, desyncAnswered;
    uint64_t desyncNs;
    uint32_t grp[16][kNetMaxGroups];   ///< the group hashes of the newest hashed ticks, by tick / 30
    int grpTick[16], numGroups;
    int capFixed;               ///< the prediction cap in ticks, or kNetCapAdaptive (the default, N1C)
    int cap;                    ///< the cap in force (the adaptive one's newest value)
    int holdDepth;              ///< prediction past this many ticks holds the frame (the rollback ring's reach)
    PcNetPad used[kNetRing][kNetMaxSlots];   ///< what the simulation used, per tick and slot
    unsigned int usedMask[kNetRing];         ///< bit s: used[t][s] is valid for tick usedTick[t]
    int usedTick[kNetRing];
    unsigned int usedAuto[kNetRing];         ///< round OM1a: bit s: the slot's AUTO flag (kNetSlotAuto) used then;
                                ///< round CTMDROP1: bit kNetAwayShift + s: its ABSENT flag
    int autoMatters;            ///< round OM1a: 1 when the AUTO flag is simulation input (a Showoff): a confirmed
                                ///< flag that differs from the one used re-simulates, as a differing input does; round
                                ///< CTMDROP1: 2 (a co-op career's world): the ABSENT flag too
    int silentMs;               ///< round CTMDROP1: the server's silence that ends the session (kNetSilentMs)
    int pendingRollback;        ///< the first tick whose confirmed input differs from the used one (-1: none)
    uint64_t recvNs[kNetRing];  ///< round NC: when each frame came (by tick; its receipt-to-use wait, st.ageNs)
    int ageFrom;                ///< round NC: the first frame whose wait is not counted yet
    int sentAt;                 ///< round NC: the tick whose input went out at its top (PcNetClientSendNow; EndTick
                                ///< then sends none of its own)
    uint64_t localHash[kNetRing];
    int localHashTick[kNetRing];
    uint64_t* srvHash;          ///< the server's hashes, by tick / kNetHashEvery; srvHashSt: 0 none, 1 held, 2 compared
    unsigned char* srvHashSt;
    int srvHashCap, hashNext;   ///< hashNext: the next hash to compare (they are compared in tick order)
    int hashGood;               ///< round N4: the newest tick whose hash matched the server's (-1: none)
    int serverTick, endTick;
    int16_t earlyMean, earlySpread;
    double rate;                ///< the tick rate factor (1 = real time)
    PcNetClientStats st;
    int loadPct;                ///< round H3: the load's percentage to report (-1: none yet; PcNetClientSetLoad)
    uint64_t loadSentNs;        ///< the newest kNetMsgLoading
    PcNetLoadStateMsg load;     ///< the server's newest kNetMsgLoadState (numSlots 0: none yet)
    uint64_t loadNs;            ///< when it came
    int late;                   ///< the start said late: this slot is the bot's from tick 0 until the handover
    int heat;                   ///< round OL1a: the heat started (1: the first)
    int heatReady;              ///< round OL1a: the heat whose barrier this client is at (READY's; 0 while loading)
    int heatWait;               ///< round OL1a: between heats: READY(heatReady) every 100 ms keeps the slot present
    int heatPending;            ///< round OL1a: a later heat's START came (heatStart), not due yet
    PcNetStartMsg heatStart;
    uint64_t heatLocalNs;       ///< when its first tick is due locally (0: not computed yet)
    uint64_t heatServerNs;      ///< round HS2: the server's start of that heat in this client's clock (the tick base)
    uint32_t heatOffUs;         ///< round HS2: the clock offset heatLocalNs came from (a newer one works it out again)
    int byeReason;              ///< the server's goodbye's reason (kNetBye*; -1: none)
    PcNetCareerMsg careerIn[16];    ///< round K2: CAREER echoes received, in order (PcNetClientCareerTake)
    int careerN;
    int lockFrom;               ///< round OL1a: from this tick only confirmed ticks begin (-1: none; a heat's end)
    int watchFrom;              ///< round SR: the local rider's finish: from there confirmed ticks only (-1: none)
    int watchOn;                ///< round SR: watchFrom's slow-down has reached the confirmed ticks: they hold
    int tapAware;               ///< round SR: the prediction releases a tap's button (PcNetClientInput; 0: held)
    int loaded;                 ///< round OL3: the load is done (PcNetClientLoaded): LOADING says 101
    int haveGo;                 ///< round OL3: the server's go came (go)
    PcNetGoMsg go;
    uint64_t goLocalNs;         ///< round OL3: the go's time in this client's clock (0: not worked out yet)
    uint64_t goRecvNs;          ///< round LS: when the GO came (the SYNCING sweep's start)
    uint32_t goOffUs;           ///< round LS: the clock offset goLocalNs came from (a better sample redoes it)
    int spectLag;               ///< round SV1: watching, the ticks behind the server's estimate (0: near-live, a round
                                ///< trip + kNetFinishLag; SSX3_NET_SPECTATE_LAG: a fixed lag, tests)
    int watching;               ///< round SV1: a spectator's shown rider (PcNetClientSetWatching), -1 none
    int watchSent;              ///< round SV1: the WATCH last sent (-2: none yet)
    uint64_t watchSentNs;
    uint8_t watchers[kNetRiders];   ///< round SV1: the server's newest WATCHERS: the spectators watching each rider
    int watchersHeard;          ///< round SV1: a WATCHERS came
};

/** Round OL1a: between heats: the client is at heat @p heat's barrier (0: still loading), kept present meanwhile. */
void PcNetClientHeatWait(PcNetClient* c, int heat);
/** Round OL1a: a later heat's start is due: the client's heat and clock move to it. @return its first tick, or -1 */
int PcNetClientHeatStartDue(PcNetClient* c, uint64_t nowNs);
/** Round OL1a: the private lobby's host asks the server to end the match (End match). */
void PcNetClientEndReq(PcNetClient* c, uint64_t nowNs);
/** Round SR1: the pause menu's Restart: RESTART for stage @p stage (sent three times; the server decides). */
void PcNetClientRestartReq(PcNetClient* c, int stage, uint64_t nowNs);
/**
 * Round SR1: the flags of every slot of confirmed frame @p tick or'ed together (kNetSlotRestart: the event restarts
 * at @p tick + kPcMatchCommitTicks), or -1 when the frame is not held.
 */
int PcNetClientFrameFlags(const PcNetClient* c, int tick);
/** Round DR1: the confirmed frame of @p tick, or NULL when it is not held. */
const PcNetFrameRec* PcNetClientFrame(const PcNetClient* c, int tick);
/**
 * Round K2 (protocol 15): an online career's CAREER message to the server (a client's command), or to slot @p slot's
 * client (the server's echo); sent once (the caller resends until answered). PcNetServerCareerTake /
 * PcNetClientCareerTake: the next one received (1), or 0.
 */
void PcNetClientCareer(PcNetClient* c, const PcNetCareerMsg* m, uint64_t nowNs);
void PcNetServerCareer(PcNetServer* s, int slot, const PcNetCareerMsg* m, uint64_t nowNs);
int PcNetServerCareerTake(PcNetServer* s, int* slot, PcNetCareerMsg* m);
int PcNetClientCareerTake(PcNetClient* c, PcNetCareerMsg* m);
/** Round K2: the client's PcNetServerLogKeep. */
void PcNetClientLogKeep(PcNetClient* c, int ticks);
/**
 * Opens the client's socket (any local port) and starts connecting to @p hostPort ("host:port").
 * @param wantSlot the human slot wanted, -1 for any
 * @return 0, or -1 (bad address, no socket)
 */
int PcNetClientOpen(PcNetClient* c, const char* hostPort, uint32_t buildId, uint32_t dataHash, int wantSlot,
                    const PcNetSimCfg* sim);

/**
 * Before the first poll (round N3A): connect with connect token @p tok (kSecTokenBytes, public form) to a secure
 * server. @return 0, or -1 (a bad token, or no crypto in the build)
 */
int PcNetClientSecure(PcNetClient* c, const uint8_t* tok);

/** Why a failed client failed, for the player (the refusal, the token's denial, a silent server) into @p buf. */
const char* PcNetClientFailText(const PcNetClient* c, char* buf, int cap);

/** Receives everything due and resends what the state needs (connect, ready). Call it often while not racing. */
void PcNetClientPoll(PcNetClient* c, uint64_t nowNs);

/** Before the first poll: rejoin slot @p slot with resume token @p token (a restarted process). */
void PcNetClientResume(PcNetClient* c, int slot, uint32_t token);

/** Before the first poll: connect as a spectator. */
void PcNetClientSpectate(PcNetClient* c);

/**
 * Round SV1: a spectator shows rider @p rider (its cAI::Riders index; -1: none): WATCH says so to the server at once
 * and every kNetWatchResendMs after (the poll). Presentation only. No-op for a client with a slot.
 */
void PcNetClientSetWatching(PcNetClient* c, int rider);

/** Round SV1: the spectators watching rider @p rider (cAI::Riders index) as the server last said, 0 when unknown. */
int PcNetClientWatchers(const PcNetClient* c, int rider);

/** Round OL3: the race's load is done: LOADING says so (101) from now on; the client waits for the go. */
void PcNetClientLoaded(PcNetClient* c);

/**
 * Round OL3: true once the server's go is due (its time, in this client's clock, has come): the loading screen is
 * left and the intro begins. A go that came late (a lost packet, a client loaded after it) is due at once.
 */
int PcNetClientGoDue(const PcNetClient* c, uint64_t nowNs);

/** The race is loaded: report ready (repeated until the start arrives). */
void PcNetClientReady(PcNetClient* c);

/** True once the start is known and the local tick 0 is due (the server's start minus this client's lead). */
int PcNetClientStartDue(PcNetClient* c, uint64_t nowNs);

/**
 * The top of tick @p tick, simulated the first time: receives the frames (once per tick), compares the server's
 * hashes on confirmed ticks, and finds the first tick whose confirmed input differs from what the simulation used.
 * @return that tick: the caller restores the state at its start and re-simulates up to @p tick - 1 (asking
 *         PcNetClientInput for each slot again); -1 when no rollback is needed
 */
int PcNetClientBeginTick(PcNetClient* c, int tick, uint64_t nowNs);

/**
 * Round NC (docs/online/SESSION.md 40): PcNetClientBeginTick in two steps, so a rollback can be put off (coalesced:
 * pc/net/netgame.cpp). PcNetClientPeekTick receives and compares the hashes as BeginTick does, and returns the
 * pending rollback's tick without taking it: while it stays pending, no hash at or after it is compared and newer
 * corrections join it (the earliest wins). PcNetClientTakeRollback takes it (counted in the statistics as a rollback
 * done at @p tick). BeginTick is the two at once.
 * @return the pending tick (-1: none; a tick not yet simulated is none)
 */
int PcNetClientPeekTick(PcNetClient* c, int tick, uint64_t nowNs);
int PcNetClientTakeRollback(PcNetClient* c, int tick);

/** Round NC: sends the inputs the server lacks now (the tick's input at its top, PcNetClientLocal's), as EndTick. */
void PcNetClientSendNow(PcNetClient* c, int tick, uint64_t nowNs);

/** The local slot's input for tick @p tick (its first run): the quantised sample it sends and its rider uses. */
void PcNetClientLocal(PcNetClient* c, int tick, const PcNetPad* pad);

/**
 * The input slot @p slot uses at @p tick: the confirmed frame's if held, else (the local slot) its own sample, else
 * the slot's newest confirmed input (the prediction). Recorded as used, for the misprediction check.
 * @return 1 when confirmed, 0 when predicted (or the local slot's own unconfirmed sample)
 */
int PcNetClientInput(PcNetClient* c, int slot, int tick, PcNetPad* out);

/**
 * Round OM1a: the AUTO flag (the server's bot drove the slot: kNetSlotAuto) slot @p slot used at @p tick by the last
 * PcNetClientInput for it: the confirmed frame's, else the newest confirmed frame's (the prediction; the local slot
 * under its own control: 0).
 * @return 1 for AUTO
 */
int PcNetClientUsedAuto(const PcNetClient* c, int slot, int tick);
/** Round CTMDROP1: the same with its ABSENT flag: kNetSlotAuto | kNetSlotAbsent as used at @p tick. */
int PcNetClientUsedAway(const PcNetClient* c, int slot, int tick);

/** The state hash after simulating @p tick (each run: the first and every re-simulation) and its @p n groups. */
void PcNetClientTickHash(PcNetClient* c, int tick, uint64_t hash, const uint32_t* groups, int n);

/**
 * Whether the frame that would begin tick @p tick must hold (simulate nothing) for now: the prediction limit
 * (holdDepth), or, catching up or watching, its frame not here yet. The caller polls and asks again.
 */
int PcNetClientMustHold(PcNetClient* c, int tick, uint64_t nowNs);

/** While holding: receives, and sends an acknowledgement (an empty input) every 50 ms. */
void PcNetClientKeepAlive(PcNetClient* c, uint64_t nowNs);

/** Round K12b (pc/net/snapjoin.cpp): sends JOIN message @p m to the server (its slot field: the one it is for). */
void PcNetClientSendJoin(PcNetClient* c, const struct PcNetJoinMsg* m, uint64_t nowNs);
/**
 * Round K12b: a snapshot join restored the state after race tick @p tick: the frames from tick + 1 on are this
 * client's (its log starts at @p tick with a neutral stand-in, the confirmed tick), and the catch-up runs from there.
 * @return 0 out of memory
 */
int PcNetClientJoinAt(PcNetClient* c, int tick);
/** Round K12b: sends JOIN message @p m to human slot @p slot's client (its slot field: where it came from). */
void PcNetServerSendJoin(PcNetServer* s, int slot, const struct PcNetJoinMsg* m, uint64_t nowNs);
/**
 * Round K12b: slot @p slot's snapshot join ends: @p tick >= 0, restored at that race tick (the frames from tick + 1
 * go to it, its hashes are checked again); -1, failed (the caller's fallback: the regroup).
 */
void PcNetServerJoinEnd(PcNetServer* s, int slot, int tick, uint64_t nowNs);

/**
 * The client's state cannot follow the server's any more (DESIGN 4.6.3): a hash mismatch, or a rollback the ring
 * cannot reach (a long stall). Counts a desync, gives the slot to the server's bot (DESYNC, with the tick's state
 * groups when they are kept) and asks for the resynchronisation (PcNetClientResyncWanted). Once per resync. A
 * spectator (no slot) only counts it and asks for the resynchronisation, at most kNetSpectatorResyncs times (N1F).
 * @param tick the first tick known bad (a hash's), or the unreachable rollback's tick
 * @param why  for the log ("a desync", "a rollback past the ring")
 */
void PcNetClientLostSync(PcNetClient* c, int tick, uint64_t nowNs, const char* why);

/** 1 when a desync wants the race reloaded (then PcNetClientRestart once it is loaded again). */
int PcNetClientResyncWanted(const PcNetClient* c);

/**
 * Round N5 (docs/online/SESSION.md section 20): the local race is past the finish line's flow (the game flow is at
 * Finishline: the local rider has finished, the rollback ring has ended, no snapshot can be put back). A desync from
 * here is reported as before (the server's bot takes the slot) but not recovered (PcNetClientWatchOn): the server's
 * standings stand, the client shows the race as it has it to its end, then its results.
 */
void PcNetClientFinished(PcNetClient* c);

/**
 * Round N5: the desync under way is not recovered (no reload, no snapshot): the client watches on (no input sent),
 * its hashes no longer compared, to its race's end. @p why says why, for the log.
 */
void PcNetClientWatchOn(PcNetClient* c, const char* why);

/** The race was reloaded for a resync: forgets the simulated ticks, keeps the log and the connection. */
void PcNetClientRestart(PcNetClient* c);

/**
 * Round N4: a resync without the reload. The state after tick @p from - 1 was put back (a snapshot whose hash the
 * server confirmed, pc/net/rollback PcRollbackSnapRestore): forgets the ticks simulated since, compares the server's
 * hashes from @p from on again, and the catch-up runs from there (PcNetClientRestart is this from tick 0).
 */
void PcNetClientRestartAt(PcNetClient* c, int from);

/** The server's newest tick as estimated now (from the frames' serverTick, the time since and half the round trip). */
double PcNetClientServerTick(const PcNetClient* c, uint64_t nowNs);

/** The end of tick @p tick's first run: sends the inputs the server lacks; updates the tick rate. */
void PcNetClientEndTick(PcNetClient* c, int tick, uint64_t nowNs);

/** The newest tick whose every input is final (-1: none). */
int PcNetClientConfirmed(const PcNetClient* c);

/** Says goodbye and closes the socket. */
void PcNetClientShutdown(PcNetClient* c);

/** One line of statistics into @p buf. */
void PcNetClientReport(const PcNetClient* c, char* buf, int cap);

#endif // PC_NET_SESSION_H
