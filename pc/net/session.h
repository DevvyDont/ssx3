// pc/net/session.h: the online session's server and client state machines (round N1B; notes/online/SESSION.md,
// DESIGN.md 4.1, 5). Host build only; independent of the game: the game's adapter (pc/net/netgame.cpp) and the
// self-test's fake simulation (pc/net/nettest.cpp) drive it with ticks, pads, hashes and the host clock.
//
// The timeline is the server's: it closes input frame T at tick T's deadline (each slot's input if it arrived, else
// its last one), simulates T once and broadcasts the frame. Clients run ahead of it by their one-way latency plus a
// lead margin, kept by nudging their tick rate (time dilation, +/-2%), apply their own input at once, predict the
// other slots from their last confirmed input, and roll back to the first tick whose confirmed input differs from
// what they used. Prediction is capped at 15 ticks past the newest confirmed frame (the client slows down instead).
#ifndef PC_NET_SESSION_H
#define PC_NET_SESSION_H

#include "protocol.h"
#include "transport.h"

enum {
    kNetRing = 256,             ///< ticks of inputs, frames and hashes kept (a power of two)
    kNetMaxAhead = 60,          ///< the server ignores inputs more than this many ticks past its newest closed tick
    kNetPredictCap = 15,        ///< ticks a client may run past its newest confirmed frame before it slows down
    kNetEarlyWindow = 120,      ///< arrivals in the lead report's spread (2 s)
    kNetEarlyRecent = 15,       ///< arrivals in the lead report's mean (0.25 s)
    kNetAbsentMs = 500          ///< a started client silent this long is absent (its slot repeats / the bot, later)
};

/** A server-side input source for an absent slot (DESIGN 4.6.1's bot, a later round): fills @p out for @p tick. */
typedef void (*PcNetBotFn)(int slot, int tick, PcNetPad* out);

// ---- the server ---------------------------------------------------------------------------------------------------

/** The server's configuration. */
struct PcNetServerCfg {
    PlatNetAddr bind;           ///< where to listen
    int numSlots;               ///< human slots (each needs a client before the start)
    uint8_t slotRider[kNetMaxSlots];  ///< each human slot's rider index in the race
    uint32_t buildId, dataHash, raceId;
    const char* desc;           ///< the race descriptor sent in the accept (text, < kNetMaxDesc bytes)
    const PcNetSimCfg* sim;     ///< the conditioner (null: SSX3_NET_SIM)
};

/** One connected client, as the server sees it. */
struct PcNetServerClient {
    int used, peer, ready, started, absent;
    uint32_t nonce;
    PcNetPad in[kNetRing];      ///< received inputs, by tick
    int inTick[kNetRing];       ///< which tick each entry of in[] holds (-1: none)
    int inputAck;               ///< every input up to this tick is held or moot (closed)
    int frameAck;               ///< the client holds every frame up to this tick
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
};

/** The server. */
struct PcNetServer {
    PcNetTransport tr;
    PcNetServerCfg cfg;
    PcNetServerClient cl[kNetMaxSlots];
    int started;                ///< PcNetServerStart was called
    uint64_t startNs;           ///< tick 0's due time
    uint32_t periodNs;
    int lastClosed;             ///< the newest closed tick (-1: none)
    uint64_t lastCloseNs;
    PcNetFrameRec frame[kNetRing];   ///< closed frames, by tick
    int hashTick[2];            ///< the two newest hashed ticks (-1: none) and their hashes
    uint64_t hash[2];
    int endTick;                ///< the race's end (-1: running)
    PcNetBotFn bot;             ///< null: an absent slot repeats its last input
    uint64_t sendNs;            ///< the time base of the clock block (the server's clock)
};

/** Opens the server's socket. @return 0, or -1 */
int PcNetServerOpen(PcNetServer* s, const PcNetServerCfg* cfg);

/** Receives everything due, answers connects and readies, sends the start while clients have not begun. */
void PcNetServerPoll(PcNetServer* s, uint64_t nowNs);

/** True when every human slot has a client that reported ready (at the load barrier). */
int PcNetServerAllReady(const PcNetServer* s);

/** Announces the start: tick 0 is due at @p startNs (server clock), ticks every @p periodNs. */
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

/** The server's state hash after simulating @p tick (sent with the frames; call it every kNetHashEvery ticks). */
void PcNetServerHash(PcNetServer* s, int tick, uint64_t hash);

/** Ends the race at @p tick (the frames say so; the clients stop after it). */
void PcNetServerEnd(PcNetServer* s, int tick);

/** Says goodbye to every client and closes the socket. */
void PcNetServerShutdown(PcNetServer* s);

/** One line of statistics per slot into @p buf. */
void PcNetServerReport(const PcNetServer* s, char* buf, int cap);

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
};

/** The client. */
struct PcNetClient {
    PcNetTransport tr;
    int peer, state, rejectReason;
    uint32_t buildId, dataHash, nonce;
    int wantSlot;
    PcNetAcceptMsg acc;         ///< the slot, the slots, the descriptor
    uint64_t lastSendNs, lastRecvNs, openNs, lastPollNs;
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
    PcNetFrameRec frame[kNetRing];   ///< confirmed frames, by tick
    int frameTick[kNetRing];
    int confirmed;              ///< every frame up to this tick is held (-1: none)
    PcNetPad used[kNetRing][kNetMaxSlots];   ///< what the simulation used, per tick and slot
    unsigned int usedMask[kNetRing];         ///< bit s: used[t][s] is valid for tick usedTick[t]
    int usedTick[kNetRing];
    int pendingRollback;        ///< the first tick whose confirmed input differs from the used one (-1: none)
    uint64_t localHash[kNetRing];
    int localHashTick[kNetRing];
    int srvHashTick[16];        ///< the server's hashes (a small ring), and whether each was compared
    uint64_t srvHash[16];
    int srvHashDone[16];
    int serverTick, endTick;
    int16_t earlyMean, earlySpread;
    double rate;                ///< the tick rate factor (1 = real time)
    PcNetClientStats st;
};

/**
 * Opens the client's socket (any local port) and starts connecting to @p hostPort ("host:port").
 * @param wantSlot the human slot wanted, -1 for any
 * @return 0, or -1 (bad address, no socket)
 */
int PcNetClientOpen(PcNetClient* c, const char* hostPort, uint32_t buildId, uint32_t dataHash, int wantSlot,
                    const PcNetSimCfg* sim);

/** Receives everything due and resends what the state needs (connect, ready). Call it often while not racing. */
void PcNetClientPoll(PcNetClient* c, uint64_t nowNs);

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

/** The local slot's input for tick @p tick (its first run): the quantised sample it sends and its rider uses. */
void PcNetClientLocal(PcNetClient* c, int tick, const PcNetPad* pad);

/**
 * The input slot @p slot uses at @p tick: the confirmed frame's if held, else (the local slot) its own sample, else
 * the slot's newest confirmed input (the prediction). Recorded as used, for the misprediction check.
 * @return 1 when confirmed, 0 when predicted (or the local slot's own unconfirmed sample)
 */
int PcNetClientInput(PcNetClient* c, int slot, int tick, PcNetPad* out);

/** The state hash after simulating @p tick (each run: the first and every re-simulation). */
void PcNetClientTickHash(PcNetClient* c, int tick, uint64_t hash);

/** The end of tick @p tick's first run: sends the inputs the server lacks; updates the tick rate. */
void PcNetClientEndTick(PcNetClient* c, int tick, uint64_t nowNs);

/** The newest tick whose every input is final (-1: none). */
int PcNetClientConfirmed(const PcNetClient* c);

/** Says goodbye and closes the socket. */
void PcNetClientShutdown(PcNetClient* c);

/** One line of statistics into @p buf. */
void PcNetClientReport(const PcNetClient* c, char* buf, int cap);

#endif // PC_NET_SESSION_H
