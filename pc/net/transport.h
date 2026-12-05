// pc/net/transport.h: the online session's datagram layer (round N1B; notes/online/SESSION.md, DESIGN.md 4.1,
// 7.2). Host build only; independent of the game.
//
// One UDP socket (host/plat/udp) per process. Each datagram starts with a 12-byte header: the magic "S3N1", the
// sender's sequence number for this peer, the newest sequence it received from the peer and a 32-bit mask of the 32
// before it. The header gives each side the round-trip time and the loss rate per peer; the protocol's own redundancy
// (every input and frame is resent until the other side acknowledges its tick: DESIGN 4.1) makes the game traffic
// loss-proof without retransmission timers.
//
// The network conditioner (SSX3_NET_SIM="lat=MS,jit=MS,loss=PCT[,seed=N]"; off when unset): every datagram sent and
// every datagram received is delayed by lat / 2 ms plus a uniform 0..jit ms and dropped with probability loss %, each
// direction independently (so one conditioned process sees lat ms of added round trip, +jit each way, and loss % per
// direction). Jitter may reorder datagrams, as real paths sometimes do. Round N1C: "cut=MS,cutat=TICK" adds a link
// cut: a client drops every datagram both ways for MS ms from the end of its race tick TICK (a network drop).
#ifndef PC_NET_TRANSPORT_H
#define PC_NET_TRANSPORT_H

#include <stdint.h>

#include "../../host/plat/udp.h"

enum {
    kNetHeaderBytes = 12,
    kNetMaxPeers = 8,           ///< a server's clients (6 humans + spares); a client has one peer, the server
    kNetSimQueue = 1024         ///< datagrams the conditioner can hold in flight per direction
};

/** The network conditioner's settings (all 0: off). */
struct PcNetSimCfg {
    int latMs;                  ///< added round trip, half each way
    int jitMs;                  ///< added 0..jit ms per datagram and direction
    float lossPct;              ///< dropped per direction, percent
    uint32_t seed;              ///< its random stream (fixed by default: runs repeat)
    int cutMs;                  ///< a link cut: every datagram both ways dropped for this long (PcNetSimCut starts it)
    int cutTick;                ///< the race tick whose end starts the cut (the session's client; -1: none)
};

/**
 * Parses an SSX3_NET_SIM string ("lat=50,jit=10,loss=2[,seed=N]") into @p out.
 * @return 1 when it turns the conditioner on, 0 for null / empty / all zero, -1 when malformed
 */
int PcNetSimParse(const char* s, PcNetSimCfg* out);

/** What the transport knows about one peer. */
struct PcNetPeer {
    PlatNetAddr addr;
    int used;
    uint16_t seqOut;            ///< the next sequence number sent to it
    uint16_t ackIn;             ///< the newest sequence received from it
    uint32_t ackBits;           ///< bit i: ackIn - 1 - i was received
    int anyIn;                  ///< something was received from it
    uint64_t sentNs[256];       ///< when each of the last 256 sequence numbers went out (round trips)
    uint8_t acked[256];         ///< and whether its ack came back (loss counting)
    double rttMs;               ///< smoothed round trip of acknowledged datagrams (EWMA 1/8), -1 until the first
    uint32_t sent, received, lostOut;  ///< datagrams sent, received, and sent but never acknowledged (32 later)
    uint64_t lastInNs;          ///< when it last sent anything
};

/** A delayed datagram in the conditioner. */
struct PcNetSimItem {
    uint64_t dueNs;
    PlatNetAddr addr;
    int len;
    unsigned char data[1200 + kNetHeaderBytes];
};

/** The transport: a socket, its peers and the conditioner. */
struct PcNetTransport {
    int sock;
    PcNetPeer peer[kNetMaxPeers];
    PcNetSimCfg sim;
    int simOn;
    uint32_t rng;
    PcNetSimItem* outQ;         ///< datagrams waiting to be sent (kNetSimQueue)
    PcNetSimItem* inQ;          ///< datagrams received, waiting to be delivered
    int outN, inN;
    uint32_t simDropped[2], simDelayed[2];   ///< per direction (0 out, 1 in): conditioner statistics
    uint32_t badPackets;        ///< wrong magic / too short
    uint64_t cutUntilNs;        ///< PcNetSimCut: datagrams are dropped until then
    uint32_t cutDropped;
};

/**
 * Opens the transport on @p bindAddr. The conditioner comes from @p sim (null: SSX3_NET_SIM).
 * @return 0, or -1 when the socket cannot be opened
 */
int PcNetTransportOpen(PcNetTransport* t, const PlatNetAddr* bindAddr, const PcNetSimCfg* sim);

/** Closes the socket and frees the conditioner's queues. */
void PcNetTransportClose(PcNetTransport* t);

/** The peer slot for @p addr: the existing one, else a new one when @p create. @return its index, or -1 */
int PcNetPeerFind(PcNetTransport* t, const PlatNetAddr* addr, int create);

/** Forgets peer @p i (its slot can be reused). */
void PcNetPeerDrop(PcNetTransport* t, int i);

/** Starts the configured link cut (sim.cutMs) at @p nowNs: every datagram both ways is dropped meanwhile. */
void PcNetSimCut(PcNetTransport* t, uint64_t nowNs);

/**
 * Sends @p len bytes of message to peer @p i with a fresh header (through the conditioner when it is on).
 * @return 0, or -1 when the message is too long or the socket fails
 */
int PcNetSend(PcNetTransport* t, int i, const void* msg, int len, uint64_t nowNs);

/**
 * Receives the next datagram that is due (through the conditioner): checks the header, updates the peer's acks and
 * round trip. The message (after the header) goes to @p msg.
 * @param peer receives the peer index, or -1 for a sender not yet known (its address in @p from)
 * @return the message length, 0 when nothing is due
 */
int PcNetRecv(PcNetTransport* t, uint64_t nowNs, PlatNetAddr* from, int* peer, void* msg, int cap);

/** Sends what the conditioner holds that is due (PcNetRecv and PcNetSend call it too). */
void PcNetFlush(PcNetTransport* t, uint64_t nowNs);

/** The share of datagrams to peer @p i that were never acknowledged, of those old enough to know (0..1). */
double PcNetPeerLoss(const PcNetTransport* t, int i);

#endif // PC_NET_TRANSPORT_H
