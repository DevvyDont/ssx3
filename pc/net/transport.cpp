// pc/net/transport.cpp: the online session's datagram layer and the network conditioner (round N1B;
// docs/online/SESSION.md). Host build only.
#include "transport.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    kMagic = 0x314E3353u        ///< "S3N1" little-endian
};

int PcNetSimParse(const char* s, PcNetSimCfg* out)
{
    char buf[128];
    char* tok;
    memset(out, 0, sizeof *out);
    out->seed = 0x5EED1234u;
    out->cutTick = -1;
    if (!s || !*s) {
        return 0;
    }
    snprintf(buf, sizeof buf, "%s", s);
    for (tok = buf; tok && *tok;) {
        char* next = strchr(tok, ',');
        char* eq = strchr(tok, '=');
        char* end;
        double v;
        if (next) {
            *next++ = 0;
        }
        if (!eq) {
            return -1;
        }
        *eq = 0;
        v = strtod(eq + 1, &end);
        if (*end || v < 0) {
            return -1;
        }
        if (!strcmp(tok, "lat")) {
            out->latMs = (int)v;
        } else if (!strcmp(tok, "jit")) {
            out->jitMs = (int)v;
        } else if (!strcmp(tok, "loss")) {
            out->lossPct = (float)v;
        } else if (!strcmp(tok, "seed")) {
            out->seed = (uint32_t)v;
        } else if (!strcmp(tok, "cut")) {
            out->cutMs = (int)v;
        } else if (!strcmp(tok, "cutat")) {
            out->cutTick = (int)v;
        } else if (!strcmp(tok, "cutevery")) {
            out->cutEvery = (int)v;
        } else {
            return -1;
        }
        tok = next;
    }
    if (out->latMs > 2000 || out->jitMs > 1000 || out->lossPct > 100.0f) {
        return -1;
    }
    return out->latMs || out->jitMs || out->lossPct > 0.0f || out->cutMs > 0;
}

/** The conditioner's random stream (xorshift32: host-only, never the game's). */
static uint32_t Rand(PcNetTransport* t)
{
    uint32_t x = t->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    t->rng = x;
    return x;
}

/** A datagram's delay through the conditioner in one direction (ns), or ~0 to drop it. */
static uint64_t SimDelay(PcNetTransport* t, int dir, uint64_t nowNs)
{
    uint64_t d;
    if (nowNs < t->cutUntilNs) {
        t->cutDropped++;
        return ~0ull;               // the link is cut (PcNetSimCut)
    }
    if (t->sim.lossPct > 0.0f && (Rand(t) % 100000u) < (uint32_t)(t->sim.lossPct * 1000.0f)) {
        t->simDropped[dir]++;
        return ~0ull;
    }
    d = (uint64_t)t->sim.latMs * 500000ull;
    if (t->sim.jitMs > 0) {
        d += (uint64_t)(Rand(t) % ((uint32_t)t->sim.jitMs * 1000u + 1u)) * 1000ull;
    }
    t->simDelayed[dir]++;
    return d;
}

/** Queues a datagram in @p q (n items) due at @p due; a full queue drops it. */
static void SimPush(PcNetSimItem* q, int* n, uint64_t due, const PlatNetAddr* a, const void* d, int len)
{
    if (*n >= kNetSimQueue || len > (int)sizeof q[0].data) {
        return;
    }
    q[*n].dueNs = due;
    q[*n].addr = *a;
    q[*n].len = len;
    memcpy(q[*n].data, d, (size_t)len);
    (*n)++;
}

/** Takes the earliest due item of @p q into @p out. @return 1 if one was due */
static int SimPop(PcNetSimItem* q, int* n, uint64_t nowNs, PcNetSimItem* out)
{
    int i, best = -1;
    for (i = 0; i < *n; i++) {
        if (q[i].dueNs <= nowNs && (best < 0 || q[i].dueNs < q[best].dueNs)) {
            best = i;
        }
    }
    if (best < 0) {
        return 0;
    }
    *out = q[best];
    q[best] = q[--*n];
    return 1;
}

int PcNetTransportOpen(PcNetTransport* t, const PlatNetAddr* bindAddr, const PcNetSimCfg* sim)
{
    PcNetSimCfg c;
    memset(t, 0, sizeof *t);
    t->sock = PlatUdpOpen(bindAddr);
    if (t->sock < 0) {
        return -1;
    }
    if (sim) {
        c = *sim;
        t->simOn = c.latMs || c.jitMs || c.lossPct > 0.0f || c.cutMs > 0;
    } else {
        int r = PcNetSimParse(getenv("SSX3_NET_SIM"), &c);
        if (r < 0) {
            fprintf(stderr, "[net] SSX3_NET_SIM: malformed (want lat=MS,jit=MS,loss=PCT[,seed=N][,cut=MS,cutat=T"
                    "[,cutevery=N]]); "
                    "off\n");
        }
        t->simOn = r > 0;
    }
    if (t->simOn) {
        t->sim = c;
        t->rng = c.seed ? c.seed : 1u;
        t->outQ = (PcNetSimItem*)calloc(kNetSimQueue, sizeof(PcNetSimItem));
        t->inQ = (PcNetSimItem*)calloc(kNetSimQueue, sizeof(PcNetSimItem));
        fprintf(stderr, "[net] conditioner: +%d ms round trip, jitter 0..%d ms and %.1f%% loss each way; cut %d ms at "
                "tick %d\n", c.latMs, c.jitMs, (double)c.lossPct, c.cutMs, c.cutTick);
    }
    return 0;
}

void PcNetTransportClose(PcNetTransport* t)
{
    int i;
    PlatUdpClose(t->sock);
    t->sock = -1;
    free(t->outQ);
    free(t->inQ);
    t->outQ = t->inQ = NULL;
    if (t->sec) {
        for (i = 0; i < kNetMaxPeers; i++) {
            PcSecPeerClear(&t->sec[i]);
        }
    }
    if (t->secSrv) {
        PcSecWipe(t->secSrv, sizeof *t->secSrv);
    }
    if (t->secCli) {
        PcSecWipe(t->secCli, sizeof *t->secCli);
    }
    free(t->sec);
    free(t->secSrv);
    free(t->secCli);
    t->sec = NULL;
    t->secSrv = NULL;
    t->secCli = NULL;
    t->secMode = kNetPlain;
}

int PcNetTransportSecureServer(PcNetTransport* t, const PcSecServer* cfg)
{
    if (!PcSecAvailable()) {
        return -1;
    }
    t->sec = (PcSecPeer*)calloc(kNetMaxPeers, sizeof(PcSecPeer));
    t->secSrv = (PcSecServer*)calloc(1, sizeof(PcSecServer));
    if (!t->sec || !t->secSrv) {
        return -1;
    }
    *t->secSrv = *cfg;
    if (PcSecRandom(t->secSrv->chKey, kSecKeyBytes) < 0) {
        return -1;
    }
    t->secMode = kNetSecServer;
    return 0;
}

int PcNetSecureClientDone(const PcNetTransport* t)
{
    return t->secMode == kNetSecClient && t->secCli && t->secCli->state == kSecCliConnected;
}

int PcNetTransportSecureClient(PcNetTransport* t, const uint8_t* tok)
{
    if (!PcSecAvailable()) {
        return -1;
    }
    t->sec = (PcSecPeer*)calloc(kNetMaxPeers, sizeof(PcSecPeer));
    t->secCli = (PcSecClient*)calloc(1, sizeof(PcSecClient));
    if (!t->sec || !t->secCli || PcSecClientInit(t->secCli, tok) < 0) {
        return -1;
    }
    t->secMode = kNetSecClient;
    return 0;
}

const PcSecPeer* PcNetPeerSec(const PcNetTransport* t, int i)
{
    return t->secMode && i >= 0 && i < kNetMaxPeers && t->sec[i].on ? &t->sec[i] : NULL;
}

int PcNetPeerFind(PcNetTransport* t, const PlatNetAddr* addr, int create)
{
    int i, free_ = -1;
    for (i = 0; i < kNetMaxPeers; i++) {
        if (t->peer[i].used && t->peer[i].addr.ip == addr->ip && t->peer[i].addr.port == addr->port) {
            return i;
        }
        if (!t->peer[i].used && free_ < 0) {
            free_ = i;
        }
    }
    if (!create || free_ < 0) {
        return -1;
    }
    memset(&t->peer[free_], 0, sizeof t->peer[free_]);
    if (t->sec) {
        PcSecPeerClear(&t->sec[free_]);
    }
    t->peer[free_].used = 1;
    t->peer[free_].addr = *addr;
    t->peer[free_].rttMs = -1.0;
    return free_;
}

void PcNetPeerDrop(PcNetTransport* t, int i)
{
    if (i >= 0 && i < kNetMaxPeers) {
        t->peer[i].used = 0;
        if (t->sec) {
            PcSecPeerClear(&t->sec[i]);     // its keys go with it
        }
    }
}

void PcNetSimCut(PcNetTransport* t, uint64_t nowNs)
{
    if (t->simOn && t->sim.cutMs > 0) {
        t->cutUntilNs = nowNs + (uint64_t)t->sim.cutMs * 1000000ull;
        fprintf(stderr, "[net] conditioner: the link is cut for %d ms\n", t->sim.cutMs);
    }
}

static void Put16(unsigned char* p, unsigned int v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}

static void Put32(unsigned char* p, uint32_t v)
{
    Put16(p, v & 0xFFFFu);
    Put16(p + 2, v >> 16);
}

static unsigned int Get16(const unsigned char* p)
{
    return p[0] | (p[1] << 8);
}

static uint32_t Get32(const unsigned char* p)
{
    return Get16(p) | ((uint32_t)Get16(p + 2) << 16);
}

void PcNetFlush(PcNetTransport* t, uint64_t nowNs)
{
    PcNetSimItem it;
    if (!t->simOn) {
        return;
    }
    while (SimPop(t->outQ, &t->outN, nowNs, &it)) {
        PlatUdpSend(t->sock, &it.addr, it.data, it.len);
    }
}

/** Puts @p len bytes on the wire to @p a (through the conditioner when it is on). @return 0, or -1 */
static int Wire(PcNetTransport* t, const PlatNetAddr* a, const void* d, int len, uint64_t nowNs)
{
    uint64_t delay;
    t->wireBytes += (uint32_t)len;
    if (!t->simOn) {
        return PlatUdpSend(t->sock, a, d, len) < 0 ? -1 : 0;
    }
    delay = SimDelay(t, 0, nowNs);
    if (delay != ~0ull) {
        SimPush(t->outQ, &t->outN, nowNs + delay, a, d, len);
    }
    PcNetFlush(t, nowNs);
    return 0;
}

int PcNetSend(PcNetTransport* t, int i, const void* msg, int len, uint64_t nowNs)
{
    unsigned char d[kNetHeaderBytes + 1200], w[kNetWireMax];
    PcNetPeer* p = &t->peer[i];
    if (i < 0 || i >= kNetMaxPeers || !p->used || len > 1200
        || kNetHeaderBytes + len + kSecDataOverhead > kNetWireMax) {
        return -1;
    }
    if (t->secMode == kNetSecClient && t->secCli->state != kSecCliConnected) {
        // not connected yet: the handshake goes in the message's place (at the session's own resend pace)
        int n = PcSecClientHandshake(t->secCli, w);
        t->secCli->lastHandshakeNs = nowNs;
        return n > 0 ? Wire(t, &p->addr, w, n, nowNs) : -1;
    }
    if (t->secMode && !t->sec[i].on) {
        return -1;                  // (a secure server's peers all have keys: made by a response)
    }
    Put32(d, kMagic);
    Put16(d + 4, p->seqOut);
    Put16(d + 6, p->ackIn);
    Put32(d + 8, p->anyIn ? p->ackBits : 0);
    memcpy(d + kNetHeaderBytes, msg, (size_t)len);
    if (p->sent >= 256 && !p->acked[p->seqOut & 255]) {
        p->lostOut++;               // the datagram 256 back was never acknowledged
    }
    p->sentNs[p->seqOut & 255] = nowNs;
    p->acked[p->seqOut & 255] = 0;
    p->seqOut++;
    p->sent++;
    t->plainBytes += (uint32_t)(kNetHeaderBytes + len);
    if (t->secMode) {
        return Wire(t, &p->addr, w, PcSecSeal(&t->sec[i], &t->secSt, d, kNetHeaderBytes + len, w), nowNs);
    }
    return Wire(t, &p->addr, d, kNetHeaderBytes + len, nowNs);
}

/** Marks sequence @p seq to peer @p p acknowledged (the first time: a round-trip sample). */
static void Acked(PcNetPeer* p, uint16_t seq, uint64_t nowNs)
{
    uint16_t age = (uint16_t)(p->seqOut - seq);
    if (age == 0 || age > 255 || p->acked[seq & 255]) {
        return;                     // not sent yet, too old, or already counted
    }
    p->acked[seq & 255] = 1;
    {
        double ms = (double)(nowNs - p->sentNs[seq & 255]) / 1e6;
        p->rttMs = p->rttMs < 0.0 ? ms : p->rttMs + (ms - p->rttMs) / 8.0;
    }
}

/** A datagram's header from peer @p p: its sequence into ackIn / ackBits, its acks into our sent ring. */
static void TakeHeader(PcNetPeer* p, const unsigned char* d, uint64_t nowNs)
{
    uint16_t seq = (uint16_t)Get16(d + 4), ack = (uint16_t)Get16(d + 6);
    uint32_t bits = Get32(d + 8);
    int i;
    if (!p->anyIn) {
        p->anyIn = 1;
        p->ackIn = seq;
        p->ackBits = 0;
    } else {
        int16_t ahead = (int16_t)(seq - p->ackIn);
        if (ahead > 0) {
            p->ackBits = ahead >= 32 ? 0 : (p->ackBits << ahead) | (1u << (ahead - 1));
            p->ackIn = seq;
        } else if (ahead < 0 && -ahead <= 32) {
            p->ackBits |= 1u << (-ahead - 1);
        }
    }
    if (p->sent) {
        Acked(p, ack, nowNs);
        for (i = 0; i < 32; i++) {
            if (bits & (1u << i)) {
                Acked(p, (uint16_t)(ack - 1 - i), nowNs);
            }
        }
    }
    p->received++;
    p->lastInNs = nowNs;
}

/** A secure server's handshake packet from @p from: answers a request, completes a response. */
static void SecServerHandshake(PcNetTransport* t, const PlatNetAddr* from, const unsigned char* d, int n,
                               uint64_t nowNs)
{
    unsigned char w[kSecChallengeBytes + kSecDeniedBytes];
    char a[24];
    if (d[0] == kSecRequest) {
        PcSecToken tok;
        uint8_t salt[kSecSaltBytes];
        int r = PcSecServerRequest(t->secSrv, &t->secSt, d, n, from, &tok, salt);
        if (r > 0) {
            t->secSt.denied[r]++;   // a token that opened but does not fit: the client learns why (49 B < 256 B)
            fprintf(stderr, "[net] server: refused a token from %s (reason %d: %s)\n", PlatNetAddrStr(from, a), r,
                    r == kSecDenyExpired ? "expired" : r == kSecDenyServer ? "another server"
                    : r == kSecDenyRace ? "another race" : "a slot the race does not have");
            Wire(t, from, w, PcSecServerDenied(&tok, r, w), nowNs);
        } else if (r == 0) {
            int len = PcSecServerChallenge(t->secSrv, &tok, salt, from, nowNs, w);
            if (len > 0) {
                t->secSt.challenges++;
                Wire(t, from, w, len, nowNs);
            }
        }
        PcSecWipe(&tok, sizeof tok);
    } else if (d[0] == kSecResponse) {
        PcSecPeer p;
        int i;
        if (PcSecServerResponse(t->secSrv, &t->secSt, d, n, from, nowNs, &p) < 0) {
            return;
        }
        i = PcNetPeerFind(t, from, 0);
        if (i >= 0 && t->sec[i].on && t->sec[i].tokenId == p.tokenId && !memcmp(t->sec[i].cSalt, p.cSalt, 16)
            && !memcmp(t->sec[i].sSalt, p.sSalt, 16)) {
            // a repeated response (our first DATA was lost): the connection stands; confirm again
        } else {
            if (i < 0) {
                i = PcNetPeerFind(t, from, 1);
            } else {
                PlatNetAddr keep = *from;   // the same address, a new handshake: a fresh connection
                PcNetPeerDrop(t, i);
                i = PcNetPeerFind(t, &keep, 1);
            }
            if (i < 0) {
                t->secSt.denied[kSecDenyFull]++;
                PcSecWipe(&p, sizeof p);
                return;
            }
            t->sec[i] = p;
            t->peer[i].lastInNs = nowNs;
            t->secSt.connects++;
            fprintf(stderr, "[net] server: %s passed the token handshake (slot %d, player %llu)\n",
                    PlatNetAddrStr(from, a), t->sec[i].slot == 0xFF ? -1 : t->sec[i].slot,
                    (unsigned long long)t->sec[i].playerId);
        }
        PcSecWipe(&p, sizeof p);
        Wire(t, from, w, PcSecSeal(&t->sec[i], &t->secSt, w, 0, w), nowNs);   // an empty DATA: connected
    } else {
        t->secSt.plain++;
    }
}

/**
 * A datagram on a secure transport: a handshake packet (handled here), or DATA opened into @p d.
 * @return the plain datagram's length, or 0 (nothing for the caller)
 */
static int SecIn(PcNetTransport* t, const PlatNetAddr* from, unsigned char* d, int n, uint64_t nowNs)
{
    unsigned char plain[kNetWireMax];
    int i = PcNetPeerFind(t, from, 0), len;
    if (n < 1) {
        t->secSt.plain++;
        return 0;
    }
    if (d[0] != kSecData) {
        if (t->secMode == kNetSecServer) {
            SecServerHandshake(t, from, d, n, nowNs);
        } else if (i < 0 || !PcSecClientTake(t->secCli, &t->sec[i], d, n)) {
            t->secSt.plain++;
        } else if (t->secCli->state == kSecCliResponse) {
            unsigned char w[kSecResponseBytes];
            Wire(t, from, w, PcSecClientHandshake(t->secCli, w), nowNs);    // answer the challenge at once
        }
        return 0;
    }
    if (i < 0 || !t->sec[i].on) {
        t->secSt.unknownAddr++;     // no connection from this address (a spoofed source, or a forgotten peer)
        return 0;
    }
    len = PcSecOpen(&t->sec[i], &t->secSt, d, n, plain);
    if (len < 0) {
        return 0;
    }
    if (t->secMode == kNetSecClient && t->secCli->state == kSecCliResponse) {
        t->secCli->state = kSecCliConnected;
        fprintf(stderr, "[net] client: the token handshake is done\n");
    }
    if (len == 0) {
        t->peer[i].lastInNs = nowNs;
        return 0;                   // the server's confirmation
    }
    memcpy(d, plain, (size_t)len);
    return len;
}

int PcNetRecv(PcNetTransport* t, uint64_t nowNs, PlatNetAddr* from, int* peer, void* msg, int cap)
{
    unsigned char d[kNetWireMax];
    PcNetSimItem it;
    int n;
    PcNetFlush(t, nowNs);
    for (;;) {
        if (t->simOn) {
            // drain the socket into the delay line, then deliver what is due
            PlatNetAddr a;
            while ((n = PlatUdpRecv(t->sock, &a, d, sizeof d)) > 0) {
                uint64_t delay = SimDelay(t, 1, nowNs);
                if (delay != ~0ull) {
                    SimPush(t->inQ, &t->inN, nowNs + delay, &a, d, n);
                }
            }
            if (!SimPop(t->inQ, &t->inN, nowNs, &it)) {
                return 0;
            }
            n = it.len;
            *from = it.addr;
            memcpy(d, it.data, (size_t)n);
        } else {
            n = PlatUdpRecv(t->sock, from, d, sizeof d);
            if (n <= 0) {
                return 0;
            }
        }
        if (t->secMode && (n = SecIn(t, from, d, n, nowNs)) <= 0) {
            continue;
        }
        if (n < kNetHeaderBytes || Get32(d) != kMagic || n - kNetHeaderBytes > cap) {
            t->badPackets++;
            continue;
        }
        *peer = PcNetPeerFind(t, from, 0);
        if (*peer >= 0) {
            TakeHeader(&t->peer[*peer], d, nowNs);
        }
        memcpy(msg, d + kNetHeaderBytes, (size_t)(n - kNetHeaderBytes));
        return n - kNetHeaderBytes;
    }
}

double PcNetPeerLoss(const PcNetTransport* t, int i)
{
    const PcNetPeer* p = &t->peer[i];
    uint32_t known = p->sent > 256 ? p->sent - 256 : 0;
    return known ? (double)p->lostOut / known : 0.0;
}
