// pc/net/protocol.h: the online session's packet formats (round N1B; docs/online/SESSION.md, DESIGN.md 4.1, 7.2).
// Host build only; independent of the game (the self-test links it alone).
//
// Every datagram is the transport's header (pc/net/transport.h: magic, sequence, ack, ack bits) followed by one
// message: a type byte and its body, all little-endian. Times are microseconds of the sender's monotonic clock,
// truncated to 32 bits (differences are taken modulo 2^32). Ticks are race ticks (the countdown's first tick is 0),
// signed 32-bit; -1 means "none".
#ifndef PC_NET_PROTOCOL_H
#define PC_NET_PROTOCOL_H

#include <stdint.h>

enum {
    kNetProtocolVersion = 19,   ///< bumped on any format change; a connect with another version is rejected (N3A: 3;
                                ///< N3C: 4, the hashes are chained over every tick since the last check; H3: 5, the
                                ///< load progress messages and START's late flag; N6: 6, the race tables' hash; N8:
                                ///< 7, the accept's descriptor in parts: the riders' looks made it outgrow one; OF1:
                                ///< 8, the descriptor's Free Ride lines: freeride, start, session, finish, end; OM1a:
                                ///< 9, the descriptor's "format" line, and the frames' kNetSlotAuto is simulation input
                                ///< in a Showoff; OL1a: 10, the match lines (heats, heat_score, race_score, contact,
                                ///< host), START's and READY's heat, FRAME's end tick, the host's END request;
                                ///< OL3: 11, LOADING's 101 (loaded, at the loading screen) and the GO message;
                                ///< OL4: 12, GO's reason kNetGoStall, LOADSTATE's deadline the go's next time;
                                ///< LS: 13, LOADSTATE's round trip per slot: every loading card's ping;
                                ///< SV1: 14, WATCH and WATCHERS: each spectator's watched rider, each rider's count;
                                ///< K2: 15, CAREER: an online career's commands and their echoes, pc/ctm/world.cpp;
                                ///< SR1: 16, RESTART: a solo event's restart request, the frames' kNetSlotRestart;
                                ///< K12b: 17, JOIN: a co-op career's snapshot join, CONNECT's kNetConnJoin;
                                ///< K12c: 18, JOIN DONE's bits: the joiner's state hash at the restored tick;
                                ///< LODGE1: 19, JOIN's stream 5: the server's own to a rider back from its lodge)
    kNetButtons = 24,           ///< a cInputPad sample's values (INPUT.md: 0-13 buttons, 14-15 triggers, 16-23 sticks)
    kNetMaxSlots = 6,           ///< human slots a frame can carry (a race has 6 riders)
    kNetRiders = 6,             ///< round SV1: a race's riders (humans and computers): WATCH's and WATCHERS' indices
    kNetMaxPacket = 1160,       ///< the largest message: with the 12-byte header and a secure transport's 25 bytes
                                ///< of sealing (round N3A) a datagram stays below 1,200 bytes (every path's MTU)
    kNetMaxDesc = 4096,         ///< the largest race descriptor the accepts carry (pc/net/race kPcRaceTextMax)
    kNetDescPart = 1000,        ///< round N8: the most of it one accept carries (the rest in the next ones)
    kNetMaxRun = 40,            ///< the most inputs or frames one packet carries (the redundancy window)
    kNetHashEvery = 30,         ///< the server's state hash rides in the frames every this many ticks
    kNetCarryButtons = 16,      ///< the buttons whose lost press edges are carried (the digital ones and the triggers)
    kNetMaxGroups = 64,         ///< state hash groups a desync report carries (pc/net/statehash: 64)
    kNetSpectator = 0xFF,       ///< the accept's slot for a spectator (no rider)
    kNetCtrlBot = -1,           ///< a frame's ctrlFrom: the server's bot drives this client's slot, no handover yet
    kNetCtrlSpectate = -2       ///< a frame's ctrlFrom: this client only watches (a spectator, or a second desync)
};

/** Message types (the first byte after the transport header). */
enum PcNetMsg {
    kNetMsgConnect = 1,            ///< client -> server: hello (version, build id, data hash, wanted slot)
    kNetMsgAccept = 2,             ///< server -> client: the slot, the human slots, the race descriptor
    kNetMsgReject = 3,             ///< server -> client: refused (PcNetRejectReason)
    kNetMsgReady = 4,              ///< client -> server: loaded, at the load barrier (repeated until the start)
    kNetMsgStart = 5,              ///< server -> client: the race starts at a server time (repeated until inputs come)
    kNetMsgInput = 6,              ///< client -> server: tick-stamped inputs, the unacknowledged run of them
    kNetMsgFrame = 7,              ///< server -> client: closed input frames (all slots), hashes, the lead report
    kNetMsgBye = 8,                ///< either way: leaving (sent three times)
    kNetMsgCaughtUp = 9,           ///< client -> server: caught up after a drop or a resync (repeated until a ctrlFrom)
    kNetMsgDesync = 10,            ///< client -> server: a hash mismatch and its groups; server -> client: the groups
    kNetMsgLoading = 11,           ///< client -> server: the load's percentage (round H3; every 250 ms while loading)
    kNetMsgLoadState = 12,         ///< server -> client: every slot's load and the deadline (every 250 ms to the start)
    kNetMsgEndReq = 13,            ///< round OL1a: client -> server: the private lobby's host's End match
    kNetMsgGo = 14,                ///< round OL3: server -> client: every loading screen is left, the intros begin
    kNetMsgWatch = 15,             ///< round SV1: spectator -> server: the rider it shows (presentation only; resent)
    kNetMsgWatchers = 16,          ///< round SV1: server -> client: each rider's spectators watching it (resent)
    kNetMsgCareer = 17,            ///< round K2: either way: an online career's command or its echo (resent until
                                   ///< answered; pc/ctm/world.cpp, docs/online/CTM3_TECH.md 8.1)
    kNetMsgRestartReq = 18,        ///< round SR1: client -> server: the pause menu's Restart (the stage it is for;
                                   ///< a solo event's: docs/online/MODES_ONLINE.md section 28)
    kNetMsgJoin = 19               ///< round K12b: either way: a co-op career's snapshot join (pc/net/snapjoin.cpp):
                                   ///< the server's commit list, and the joiner's and partner's streams it relays
};
/** kNetMsgBye's reasons (the byte after the type; 0 a plain goodbye). */
enum {
    kNetByeLeave = 0,           ///< the sender leaves (a client's Quit, a server's end)
    kNetByeHostEnd = 1          ///< round OL1a: server -> client: the host ended the match (between heats)
};

/**
 * kNetMsgLoadState's per-slot values besides 0 .. 100 (the percentage loaded). Round OL3: kNetLoadReady is also
 * kNetMsgLoading's "loaded": the client's load is done and it waits on its loading screen for the go (kNetMsgGo).
 */
enum {
    kNetLoadReady = 101,        ///< loaded (on the loading screen until the go; or, later, at the load barrier)
    kNetLoadAuto = 0xFE,        ///< the race started without it (the deadline): the server's bot rides until it is back
    kNetLoadNone = 0xFF,        ///< no human there yet (not connected), or an AI rider's slot
    kNetLoadNoDeadline = 0xFFFF ///< kNetMsgLoadState's deadlineMs: no deadline runs
};

/** Why a connect was refused. */
enum PcNetRejectReason {
    kNetRejectVersion = 1,      ///< another protocol version
    kNetRejectBuild = 2,        ///< another build id (code or toolchain)
    kNetRejectData = 3,         ///< another simulation data hash
    kNetRejectFull = 4,         ///< every human slot is taken
    kNetRejectStarted = 5,      ///< the race has started and the connect has no resume token (and is no spectator)
    kNetRejectToken = 6,        ///< the resume token matches no slot
    kNetRejectTables = 7        ///< round N6: other race tables (the boot's profiles and My Rules: PcRaceTablesHash)
};

/** Connect flags. */
enum {
    kNetConnSpectate = 1,       ///< watch the race: no slot, frames a few seconds late, no prediction
    kNetConnJoin = 2            ///< round K12b: a fresh process: it can take its slot back by a snapshot join
};
/** Round K12b: ACCEPT's started byte: the race runs, and the slot is taken back by a snapshot join (no frames until
 *  its restore; pc/net/snapjoin.cpp). */
enum { kNetAcceptJoin = 2 };

/** A quantised pad sample: each of the 24 values as cInputSync sends it, (unsigned char)(int)(value * 255). */
struct PcNetPad {
    unsigned char q[kNetButtons];
};

/** The clock block every packet carries (the sender's time; the server also echoes the client's newest time). */
struct PcNetClock {
    uint32_t sendUs;            ///< the sender's clock at sending
    uint32_t echoUs;            ///< server -> client: the newest client sendUs received (0: none yet)
    uint32_t holdUs;            ///< server -> client: how long the server held that echo before this packet
};

/** kNetMsgConnect. */
struct PcNetConnectMsg {
    uint32_t version, buildId, dataHash, nonce;
    int8_t wantSlot;            ///< -1: any free human slot
    uint8_t flags;              ///< kNetConnSpectate
    uint32_t token;             ///< 0, or an earlier accept's resume token: rejoin that slot (a crash, a new address)
    uint32_t tablesHash;        ///< round N6: the race tables this machine's races ride with (PcRaceTablesHash)
};

/** kNetMsgAccept. */
struct PcNetAcceptMsg {
    uint32_t nonce, raceId;
    uint8_t slot, numSlots;     ///< the client's human slot (0..numSlots-1, the frame order; kNetSpectator), how many
    uint8_t started;            ///< 1: the race is running (a rejoin or a spectator: load, then fast-forward the log)
    uint32_t token;             ///< the resume token of this slot (a rejoin's connect carries it)
    int32_t serverTick;         ///< the server's newest closed tick (-1: before the start)
    uint8_t slotRider[kNetMaxSlots];   ///< each human slot's rider index in the race (0..5)
    uint16_t descLen;           ///< the whole descriptor's length
    /**
     * Round N8 (protocol 7): this accept's part of the descriptor, desc[partOffset .. partOffset + partLen): the server
     * sends one accept per kNetDescPart bytes (offsets 0, kNetDescPart, ...), each time it answers; the client is
     * accepted once it holds every part. A read writes the part at desc + partOffset.
     */
    uint16_t partOffset, partLen;
    char desc[kNetMaxDesc];     ///< the race descriptor (pc/net/race's text form)
};

/** kNetMsgReject: why, and the server's build id and data hash (the client's message names both sides). */
struct PcNetRejectMsg {
    uint32_t nonce;
    int reason;                 ///< PcNetRejectReason
    uint32_t buildId, dataHash; ///< the server's
    uint32_t tablesHash;        ///< round N6: the server's race tables (PcRaceTablesHash)
};
/** kNetMsgStart: tick firstTick of the race (0, a later heat's E + 1) is due at server time startUs; ticks follow
 *  every periodNs. */
struct PcNetStartMsg {
    uint32_t startUs, periodNs;
    uint8_t late;               ///< round H3: 1: the race started without this client (the load deadline); its slot is
                                ///< the bot's from tick 0, and the client catches up as a rejoin does
    uint8_t heat;               ///< round OL1a: the heat this start begins (1: the race's first; 0 read as 1)
    int32_t firstTick;          ///< round OL1a: its first race tick (0 for the first heat)
};

/** kNetMsgLoadState (round H3): each slot's load (0 .. 100, kNetLoad*), the ms left before the deadline. */
struct PcNetLoadStateMsg {
    uint8_t numSlots;
    uint8_t state[kNetMaxSlots];
    uint16_t pingMs[kNetMaxSlots];  ///< round LS: each slot's round trip to the server, ms (kNetNoPing: not known)
    uint16_t deadlineMs;        ///< kNetLoadNoDeadline: none runs (nobody is waiting yet)
};

/** Round LS: kNetMsgLoadState's pingMs for a slot with no round trip measured (no client, or no sample yet). */
enum { kNetNoPing = 0xFFFF };

/** kNetMsgGo's reasons (round OL3: why the server sent the go; the clients' logs). */
enum {
    kNetGoAll = 0,              ///< every human slot is loaded
    kNetGoDeadline = 1,         ///< the load deadline (cfg.loadWaitMs after the first loaded slot): the rest are AUTO
    kNetGoCap = 2,              ///< the load cap (round N5): nobody loaded in time, every slot is AUTO
    kNetGoStall = 3             ///< round OL4: every slot not loaded has stalled (no progress for cfg.loadStallMs)
};
/**
 * kNetMsgGo (round OL3): every client leaves its loading screen and begins its pre-race intro at server time goUs
 * (the server's clock, as START's startUs), so the intros run together and the riders reach the start line together.
 * A client still loading then (late: kNetLoadAuto on the cards) leaves as soon as it is loaded and joins late.
 */
struct PcNetGoMsg {
    uint32_t goUs;
    uint8_t why;                ///< kNetGo*
};

/** One closed frame or one input: a tick and its pads (one for an input, numSlots for a frame). */
struct PcNetFrameRec {
    int32_t tick;
    uint8_t flags[kNetMaxSlots];       ///< per slot: kNetSlotLate, kNetSlotCarried, kNetSlotAbsent
    PcNetPad pad[kNetMaxSlots];
};

/** Per-slot frame flags (for statistics, the HUD's AUTO tag later, and the tests). */
enum {
    kNetSlotLate = 1,           ///< the slot's input had not arrived: the server repeated its last one
    kNetSlotCarried = 2,        ///< a press edge lost in a late input was carried into this tick
    kNetSlotAbsent = 4,         ///< the player is away (no packets for 500 ms)
    kNetSlotAuto = 8,           ///< the server's bot drove the slot (a drop, a rejoin or a desync: DESIGN 4.6.1)
    kNetSlotEndEvent = 32,      ///< round COCHAL: a co-op career event: the slot asks its partner for End Event (its
                                ///< Restart Event: kNetSlotRestart); pc/ctm/eventvote.h
    kNetSlotRestart = 16        ///< round SR1: the slot's restart was granted: the event restarts at this tick +
                                ///< kPcMatchCommitTicks on every machine (simulation input; the input log keeps it)
};

/** kNetMsgInput: inputs firstTick .. firstTick + count - 1 of the client's slot. */
struct PcNetInputMsg {
    int32_t frameAck;           ///< the newest tick up to which the client holds every frame (-1: none)
    int32_t simTick;            ///< the client's current tick (diagnostics)
    int32_t firstTick;
    uint8_t count;
    PcNetPad pad[kNetMaxRun];
};

/** kNetMsgFrame: frames firstTick .. firstTick + count - 1, the hashes, the lead report for this client. */
struct PcNetFrameMsg {
    int32_t inputAck;           ///< the newest tick up to which the server holds every input of this client
    int32_t serverTick;         ///< the server's newest closed tick
    int16_t earlyMean;          ///< the client's inputs' arrival: mean earliness of the last 15, 1/256 tick
    int16_t earlySpread;        ///< mean minus the 1st percentile over the last 2 s, 1/256 tick (0x7FFF: no data)
    uint8_t numSlots, endFlag;  ///< endFlag: 1 when the server has ended the race (at serverTick)
    int32_t endTick;            ///< round OL1a: the host's end: the last race tick of the match (-1: none)
    int32_t ctrlFrom;           ///< the first tick the recipient's input drives its slot (or kNetCtrlBot, -Spectate)
    int32_t firstTick;
    uint8_t count;
    PcNetFrameRec frame[kNetMaxRun];
    uint8_t numHashes;
    int32_t hashTick[4];        ///< the newest hashes and those of the ticks the frames cover
    uint64_t hash[4];
};

/** kNetMsgDesync. Client -> server: the first tick whose hash differed and the client's group hashes at it; server ->
 *  client: the tick and the mask of the groups that differ from the server's (bit i: group i; numGroups 0). */
struct PcNetDesyncMsg {
    int32_t tick;
    uint64_t mask;
    uint8_t numGroups;
    uint32_t groups[kNetMaxGroups];
};

/** The quantisation cInputSync::compressinput applies: (unsigned char)(int)(v[i] * 255.0f) for each of the 24. */
void PcNetQuantise(const float* v, PcNetPad* out);

/** cInputSync::decompressinput's decode: q * (1 / 255.0f) as the game computes it. */
void PcNetDecode(const PcNetPad* p, float* v);

/** The press mask of the carried buttons: bit i set when q[i] != 0 (i < kNetCarryButtons). */
unsigned int PcNetPressMask(const PcNetPad* p);

/** Round R2 (RANKED.md Q-R16): a neutral pad: every value 0 (no button, no trigger, each stick inside its dead zone).
 */
int PcNetPadNeutral(const PcNetPad* p);

/**
 * Round R1, widened in round R2 (RANKED.md 5.2, Q-R16; the riding line, logging only): a human slot's run of quiet
 * ticks. A tick is quiet when its pad is neutral and was neutral the tick before (no input at any speed: an untouched
 * rider rides SSX 3's courses to the finish), or when its pad is unchanged and the rider barely moving (@p slow: R1's
 * rule, a rider stuck while holding a button). A held tuck (the stick up) at speed is neither: riding.
 * @param still the run so far
 * @param pad   this tick's pad
 * @param prev  the tick before's (NULL: none, the run's first tick: not quiet)
 * @param slow  the slot's rider moves slower than the riding line's speed (kRideIdleSpeed)
 * @return the run with this tick (0 when it is not quiet)
 */
unsigned int PcNetRideStill(unsigned int still, const PcNetPad* pad, const PcNetPad* prev, int slow);

/**
 * Round ACLOG (docs/online/SESSION.md 45; logging only): the time a pad is in use: from a change of it (a button, or a stick
 * or trigger by kNetHandsStep) until kNetHandsTicks without one; that quiet run is then taken back.
 */
enum {
    kNetHandsTicks = 600,       ///< 10 s
    kNetHandsStep = 16          ///< of a stick's 255 steps (a worn stick's tremble is less)
};
typedef struct PcNetHands {
    PcNetPad ref;               ///< the pad as it last changed
    int have;                   ///< ref is set
    int run;                    ///< ticks since that change, -1: not in use
    unsigned int ticks;         ///< the ticks in use so far
} PcNetHands;
/** One tick of pad @p pad into @p h (all zero before the first); @p bot: the server's bot drove it, not in use. */
void PcNetHandsTick(PcNetHands* h, const PcNetPad* pad, int bot);

/**
 * cInputSync's compressed form: the count (24), a 24-bit mask of the non-zero values, then those values in button
 * order. @return its length (4..28)
 */
int PcNetPadPack(const PcNetPad* p, unsigned char* out);

/** The inverse of PcNetPadPack, reading at most @p avail bytes. @return the bytes read, or -1 if malformed */
int PcNetPadUnpack(const unsigned char* in, int avail, PcNetPad* p);

/** A byte buffer being written (the encoders) or read (the decoders); ok drops to 0 on any overrun. */
struct PcNetBuf {
    unsigned char* p;
    int len, cap, pos, ok;
};

void PcNetBufInit(PcNetBuf* b, void* mem, int cap, int len);

/** Writes the message type, the clock block and the body of each message. @return the bytes written, 0 if too big */
int PcNetWriteConnect(PcNetBuf* b, const PcNetClock* c, const PcNetConnectMsg* m);
int PcNetWriteAccept(PcNetBuf* b, const PcNetClock* c, const PcNetAcceptMsg* m);
int PcNetWriteReject(PcNetBuf* b, const PcNetClock* c, const PcNetRejectMsg* m);
int PcNetWriteReady(PcNetBuf* b, const PcNetClock* c);
/** Round OL1a: READY with the heat the sender is at the barrier of (0: none yet: a keep-alive between heats). */
int PcNetWriteReadyHeat(PcNetBuf* b, const PcNetClock* c, int heat);
/** Round OL1a: the host's END request (no body). */
int PcNetWriteEndReq(PcNetBuf* b, const PcNetClock* c);
/** Round SR1: RESTART: the restart request for stage @p stage (pc/net/match.h PcNetMatchStage: each heat's start). */
int PcNetWriteRestartReq(PcNetBuf* b, const PcNetClock* c, int stage);
int PcNetWriteStart(PcNetBuf* b, const PcNetClock* c, const PcNetStartMsg* m);
int PcNetWriteBye(PcNetBuf* b, const PcNetClock* c, int reason);
int PcNetWriteCaughtUp(PcNetBuf* b, const PcNetClock* c, int32_t simTick);
int PcNetWriteDesync(PcNetBuf* b, const PcNetClock* c, const PcNetDesyncMsg* m);
int PcNetWriteLoading(PcNetBuf* b, const PcNetClock* c, int percent);
int PcNetWriteLoadState(PcNetBuf* b, const PcNetClock* c, const PcNetLoadStateMsg* m);
int PcNetWriteGo(PcNetBuf* b, const PcNetClock* c, const PcNetGoMsg* m);
/** Round SV1: WATCH: the cAI::Riders index the spectator shows (0 .. kNetRiders - 1; -1: none). */
int PcNetWriteWatch(PcNetBuf* b, const PcNetClock* c, int rider);
/** Round SV1: WATCHERS: the spectators watching each of the race's kNetRiders riders (by cAI::Riders index). */
int PcNetWriteWatchers(PcNetBuf* b, const PcNetClock* c, const uint8_t* counts);
/** Writes as many of m's inputs as fit (from the first): m->count is lowered to what was written. */
int PcNetWriteInput(PcNetBuf* b, const PcNetClock* c, PcNetInputMsg* m);
/** Writes as many of m's frames as fit (from the first): m->count is lowered to what was written. */
int PcNetWriteFrame(PcNetBuf* b, const PcNetClock* c, PcNetFrameMsg* m);

/** Reads a message's type and clock block. @return the type, or 0 if malformed */
int PcNetReadHead(PcNetBuf* b, PcNetClock* c);
/** Read a message's body after PcNetReadHead. @return 1 if well-formed */
int PcNetReadConnect(PcNetBuf* b, PcNetConnectMsg* m);
int PcNetReadAccept(PcNetBuf* b, PcNetAcceptMsg* m);
int PcNetReadReject(PcNetBuf* b, PcNetRejectMsg* m);
int PcNetReadStart(PcNetBuf* b, PcNetStartMsg* m);
/** Round OL1a: READY's heat (1 when the body is empty). */
int PcNetReadReady(PcNetBuf* b, int* heat);
int PcNetReadBye(PcNetBuf* b, int* reason);
int PcNetReadCaughtUp(PcNetBuf* b, int32_t* simTick);
int PcNetReadDesync(PcNetBuf* b, PcNetDesyncMsg* m);
int PcNetReadLoading(PcNetBuf* b, int* percent);
int PcNetReadLoadState(PcNetBuf* b, PcNetLoadStateMsg* m);
int PcNetReadGo(PcNetBuf* b, PcNetGoMsg* m);
int PcNetReadWatch(PcNetBuf* b, int* rider);
int PcNetReadWatchers(PcNetBuf* b, uint8_t* counts);
/** Round SR1: RESTART's stage. */
int PcNetReadRestartReq(PcNetBuf* b, int* stage);
/**
 * kNetMsgCareer (round K2): an online career's command (client -> server: kind PcCtmCmdKind 1-4, the client's
 * sequence number, the tick it asks for) or the server's echo (kind 0x81-0x83: the tick it was stamped at). arg: a
 * prompt's answer (the choice | the widget event << 8).
 */
struct PcNetCareerMsg {
    uint8_t kind;
    uint16_t arg, seq;
    int32_t tick;
};
int PcNetWriteCareer(PcNetBuf* b, const PcNetClock* c, const PcNetCareerMsg* m);
int PcNetReadCareer(PcNetBuf* b, PcNetCareerMsg* m);
int PcNetReadInput(PcNetBuf* b, PcNetInputMsg* m);
int PcNetReadFrame(PcNetBuf* b, PcNetFrameMsg* m);

/**
 * kNetMsgJoin (round K12b, docs/online/CTM3_TECH.md 5.6): a co-op career's snapshot join. @p slot: client -> server,
 * the slot it is for (kNetJoinServer: the server itself); server -> client, the slot it came from (kNetJoinServer: the
 * server's own). The server relays kinds kNetJoinData, kNetJoinAck, kNetJoinRetry and kNetJoinFail between the
 * joiner's and the partner's clients (it reads none of their bytes); kinds kNetJoinReq / kNetJoinCommits / kNetJoinDone
 * and a kNetJoinFail to kNetJoinServer are the server's own. a, b and bits are the kind's numbers
 * (pc/net/snapjoin.cpp).
 */
enum {
    kNetJoinReq = 1,            ///< joiner -> server: the commit list from entry a on
    kNetJoinCommits = 2,        ///< server -> joiner: entries b .. of a in all (12 bytes each: the tick, the mask)
    kNetJoinData = 3,           ///< relayed: stream @p stream's bytes [b, b + len) of a in all
    kNetJoinAck = 4,            ///< relayed: stream @p stream: every part below a held, bits: parts a .. a + 63
    kNetJoinFail = 5,           ///< a: why (pc/net/snapjoin.h PcJoinWhy); to the server, or relayed
    kNetJoinDone = 6,           ///< joiner -> server: restored at race tick a, bits its state hash there (round K12c:
                                ///< the server takes it only when bits is its own hash of that tick); server ->
                                ///< joiner: taken, its echo
    kNetJoinRetry = 7,          ///< relayed, partner -> joiner: its commits have moved on to a: the list again
    kNetJoinPart = 1024,        ///< the most bytes one message carries
    kNetJoinServer = 0xFF       ///< the slot field's "the server"
};
struct PcNetJoinMsg {
    uint8_t kind, slot, stream, flags;
    uint32_t a, b;
    uint64_t bits;
    uint16_t len;
    uint8_t data[kNetJoinPart];
};
int PcNetWriteJoin(PcNetBuf* b, const PcNetClock* c, const PcNetJoinMsg* m);
int PcNetReadJoin(PcNetBuf* b, PcNetJoinMsg* m);

/** A 32-bit FNV-1a of @p n bytes (build ids, data hashes, descriptor checks). */
uint32_t PcNetFnv32(const void* data, int n, uint32_t seed);

#endif // PC_NET_PROTOCOL_H
