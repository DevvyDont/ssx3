// pc/net/protocol.h: the online session's packet formats (round N1B; notes/online/SESSION.md, DESIGN.md 4.1, 7.2).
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
    kNetProtocolVersion = 1,    ///< bumped on any format change; a connect with another version is rejected
    kNetButtons = 24,           ///< a cInputPad sample's values (INPUT.md: 0-13 buttons, 14-15 triggers, 16-23 sticks)
    kNetMaxSlots = 6,           ///< human slots a frame can carry (a race has 6 riders)
    kNetMaxPacket = 1200,       ///< the largest datagram the session sends (below every path MTU)
    kNetMaxDesc = 1024,         ///< the largest race descriptor an accept carries (pc/net/race kPcRaceTextMax)
    kNetMaxRun = 40,            ///< the most inputs or frames one packet carries (the redundancy window)
    kNetHashEvery = 30,         ///< the server's state hash rides in the frames every this many ticks
    kNetCarryButtons = 16       ///< the buttons whose lost press edges are carried (the digital ones and the triggers)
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
    kNetMsgBye = 8                 ///< either way: leaving (sent three times)
};

/** Why a connect was refused. */
enum PcNetRejectReason {
    kNetRejectVersion = 1,      ///< another protocol version
    kNetRejectBuild = 2,        ///< another build id (code or toolchain)
    kNetRejectData = 3,         ///< another simulation data hash
    kNetRejectFull = 4,         ///< every human slot is taken
    kNetRejectStarted = 5       ///< the race has started (late join is a later round)
};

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
};

/** kNetMsgAccept. */
struct PcNetAcceptMsg {
    uint32_t nonce, raceId;
    uint8_t slot, numSlots;     ///< the client's human slot (0..numSlots-1: the frame order) and how many there are
    uint8_t slotRider[kNetMaxSlots];   ///< each human slot's rider index in the race (0..5)
    uint16_t descLen;
    char desc[kNetMaxDesc];     ///< the race descriptor (pc/net/race's text form)
};

/** kNetMsgStart: tick 0 of the race is due at server time startUs; ticks follow every periodNs. */
struct PcNetStartMsg {
    uint32_t startUs, periodNs;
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
    kNetSlotAbsent = 4          ///< the player is away (no packets for 500 ms): the bot's input (a later round)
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
    int32_t firstTick;
    uint8_t count;
    PcNetFrameRec frame[kNetMaxRun];
    uint8_t numHashes;
    int32_t hashTick[2];
    uint64_t hash[2];
};

/** The quantisation cInputSync::compressinput applies: (unsigned char)(int)(v[i] * 255.0f) for each of the 24. */
void PcNetQuantise(const float* v, PcNetPad* out);

/** cInputSync::decompressinput's decode: q * (1 / 255.0f) as the game computes it. */
void PcNetDecode(const PcNetPad* p, float* v);

/** The press mask of the carried buttons: bit i set when q[i] != 0 (i < kNetCarryButtons). */
unsigned int PcNetPressMask(const PcNetPad* p);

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
int PcNetWriteReject(PcNetBuf* b, const PcNetClock* c, uint32_t nonce, int reason);
int PcNetWriteReady(PcNetBuf* b, const PcNetClock* c);
int PcNetWriteStart(PcNetBuf* b, const PcNetClock* c, const PcNetStartMsg* m);
int PcNetWriteBye(PcNetBuf* b, const PcNetClock* c, int reason);
/** Writes as many of m's inputs as fit (from the first): m->count is lowered to what was written. */
int PcNetWriteInput(PcNetBuf* b, const PcNetClock* c, PcNetInputMsg* m);
/** Writes as many of m's frames as fit (from the first): m->count is lowered to what was written. */
int PcNetWriteFrame(PcNetBuf* b, const PcNetClock* c, PcNetFrameMsg* m);

/** Reads a message's type and clock block. @return the type, or 0 if malformed */
int PcNetReadHead(PcNetBuf* b, PcNetClock* c);
/** Read a message's body after PcNetReadHead. @return 1 if well-formed */
int PcNetReadConnect(PcNetBuf* b, PcNetConnectMsg* m);
int PcNetReadAccept(PcNetBuf* b, PcNetAcceptMsg* m);
int PcNetReadReject(PcNetBuf* b, uint32_t* nonce, int* reason);
int PcNetReadStart(PcNetBuf* b, PcNetStartMsg* m);
int PcNetReadBye(PcNetBuf* b, int* reason);
int PcNetReadInput(PcNetBuf* b, PcNetInputMsg* m);
int PcNetReadFrame(PcNetBuf* b, PcNetFrameMsg* m);

/** A 32-bit FNV-1a of @p n bytes (build ids, data hashes, descriptor checks). */
uint32_t PcNetFnv32(const void* data, int n, uint32_t seed);

#endif // PC_NET_PROTOCOL_H
