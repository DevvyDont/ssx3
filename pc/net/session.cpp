// pc/net/session.cpp: the online session's server and client state machines (round N1B; notes/online/SESSION.md).
// Host build only. Single-threaded: the caller polls; every function takes the host clock reading it acts at.
#include "session.h"

#include <stdio.h>
#include <string.h>

/** The low 32 bits of a clock reading in us (the packets' time stamps). */
static uint32_t Us(uint64_t ns)
{
    return (uint32_t)(ns / 1000ull);
}

/** The ring index of tick @p t. */
static int R(int t)
{
    return t & (kNetRing - 1);
}

static int PadEq(const PcNetPad* a, const PcNetPad* b)
{
    return !memcmp(a->q, b->q, sizeof a->q);
}

// ==== the server ====================================================================================================

int PcNetServerOpen(PcNetServer* s, const PcNetServerCfg* cfg)
{
    char b[24];
    memset(s, 0, sizeof *s);
    s->cfg = *cfg;
    s->lastClosed = -1;
    s->endTick = -1;
    s->hashTick[0] = s->hashTick[1] = -1;
    if (cfg->numSlots < 1 || cfg->numSlots > kNetMaxSlots || PcNetTransportOpen(&s->tr, &cfg->bind, cfg->sim) < 0) {
        return -1;
    }
    fprintf(stderr, "[net] server: listening on %s for %d players\n", PlatNetAddrStr(&cfg->bind, b), cfg->numSlots);
    return 0;
}

/** The clock block of a packet to client @p c. */
static PcNetClock SrvClock(const PcNetServerClient* c, uint64_t nowNs)
{
    PcNetClock k;
    k.sendUs = Us(nowNs);
    k.echoUs = c ? c->echoUs : 0;
    k.holdUs = c && c->echoAtNs ? Us(nowNs - c->echoAtNs) : 0;
    return k;
}

/** Sends @p n bytes of @p msg to client @p c. */
static void SrvSend(PcNetServer* s, PcNetServerClient* c, const unsigned char* msg, int n, uint64_t nowNs)
{
    if (n > 0) {
        PcNetSend(&s->tr, c->peer, msg, n, nowNs);
    }
}

/** The client entry of transport peer @p peer (null: none). */
static PcNetServerClient* ClientOfPeer(PcNetServer* s, int peer)
{
    int i;
    for (i = 0; i < s->cfg.numSlots; i++) {
        if (s->cl[i].used && s->cl[i].peer == peer) {
            return &s->cl[i];
        }
    }
    return NULL;
}

static void SrvSendAccept(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs);

/** Answers a connect from @p from: an accept (a new slot, or the same one again) or a reject. */
static void SrvConnect(PcNetServer* s, const PlatNetAddr* from, int peer, const PcNetConnectMsg* m, uint64_t nowNs)
{
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = SrvClock(NULL, nowNs);
    PcNetServerClient* c = peer >= 0 ? ClientOfPeer(s, peer) : NULL;
    int reason = 0, slot = -1, i;
    char a[24];
    if (m->version != kNetProtocolVersion) {
        reason = kNetRejectVersion;
    } else if (m->buildId != s->cfg.buildId) {
        reason = kNetRejectBuild;
    } else if (m->dataHash != s->cfg.dataHash) {
        reason = kNetRejectData;
    } else if (c) {
        slot = (int)(c - s->cl);
    } else if (s->started) {
        reason = kNetRejectStarted;
    } else {
        for (i = 0; i < s->cfg.numSlots && slot < 0; i++) {
            if (!s->cl[i].used && (m->wantSlot < 0 || m->wantSlot == i)) {
                slot = i;
            }
        }
        if (slot < 0) {
            reason = kNetRejectFull;
        }
    }
    if (reason) {
        PlatNetAddr to = *from;
        int p = PcNetPeerFind(&s->tr, &to, 1);
        PcNetBufInit(&b, buf, sizeof buf, 0);
        if (p >= 0) {
            PcNetSend(&s->tr, p, buf, PcNetWriteReject(&b, &k, m->nonce, reason), nowNs);
            if (!ClientOfPeer(s, p)) {
                PcNetPeerDrop(&s->tr, p);
            }
        }
        fprintf(stderr, "[net] server: refused %s (reason %d)\n", PlatNetAddrStr(from, a), reason);
        return;
    }
    if (!c) {
        c = &s->cl[slot];
        memset(c, 0, sizeof *c);
        c->peer = PcNetPeerFind(&s->tr, from, 1);
        if (c->peer < 0) {
            return;
        }
        c->used = 1;
        c->nonce = m->nonce;
        c->inputAck = -1;
        c->frameAck = -1;
        for (i = 0; i < kNetRing; i++) {
            c->inTick[i] = c->appliedTick[i] = -1;
        }
        fprintf(stderr, "[net] server: %s is slot %d (rider %d)\n", PlatNetAddrStr(from, a), slot,
                s->cfg.slotRider[slot]);
    }
    c->lastInNs = nowNs;
    SrvSendAccept(s, c, nowNs);
}

/** Sends client @p c its accept (again: a repeated connect, or a ready before the start, as the keep-alive). */
static void SrvSendAccept(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs)
{
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k;
    int slot = (int)(c - s->cl);
    {
        PcNetAcceptMsg acc;
        memset(&acc, 0, sizeof acc);
        acc.nonce = c->nonce;
        acc.raceId = s->cfg.raceId;
        acc.slot = (uint8_t)slot;
        acc.numSlots = (uint8_t)s->cfg.numSlots;
        memcpy(acc.slotRider, s->cfg.slotRider, sizeof acc.slotRider);
        acc.descLen = (uint16_t)(s->cfg.desc ? strlen(s->cfg.desc) : 0);
        if (acc.descLen >= kNetMaxDesc) {
            acc.descLen = 0;
        }
        memcpy(acc.desc, s->cfg.desc, acc.descLen);
        k = SrvClock(c, nowNs);
        PcNetBufInit(&b, buf, sizeof buf, 0);
        SrvSend(s, c, buf, PcNetWriteAccept(&b, &k, &acc), nowNs);
    }
}

/** Sends client @p c the start (until its inputs show it has begun). */
static void SrvSendStart(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs)
{
    unsigned char buf[64];
    PcNetBuf b;
    PcNetClock k = SrvClock(c, nowNs);
    PcNetStartMsg m;
    m.startUs = Us(s->startNs);
    m.periodNs = s->periodNs;
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteStart(&b, &k, &m), nowNs);
    c->lastStartNs = nowNs;
}

/** An input of client @p c for tick @p t arrived at @p nowNs. */
static void SrvInput(PcNetServer* s, PcNetServerClient* c, int t, const PcNetPad* pad, uint64_t nowNs)
{
    int i = R(t);
    if (t > s->lastClosed + kNetMaxAhead) {
        c->nAhead++;                // more than a second ahead: ignored (DESIGN 5)
        return;
    }
    if (t <= s->lastClosed - kNetRing / 2) {
        return;                     // too old to matter
    }
    if (c->inTick[i] == t) {
        c->nDup++;                  // a redundant copy
        return;
    }
    c->inTick[i] = t;
    c->in[i] = *pad;
    c->nInputs++;
    {
        // earliness: how long before tick t's deadline it came, in ticks (1/256), from the newest close's time
        int base = s->lastClosed;
        uint64_t baseNs = s->lastClosed >= 0 ? s->lastCloseNs : s->startNs - s->periodNs;
        double e = (double)(t - base) - ((double)nowNs - (double)baseNs) / (double)s->periodNs;
        c->early[c->earlyPos] = (int)(e * 256.0);
        c->earlyPos = (c->earlyPos + 1) % kNetEarlyWindow;
        if (c->earlyN < kNetEarlyWindow) {
            c->earlyN++;
        }
    }
    if (t <= s->lastClosed) {
        // late: its tick is closed. A press the server did not apply is carried into the next open tick (R5).
        c->nLate++;
        if (c->appliedTick[i] == t) {
            unsigned int lost = PcNetPressMask(pad) & ~PcNetPressMask(&c->applied[i]);
            int b;
            for (b = 0; b < kNetCarryButtons; b++) {
                if (lost & (1u << b)) {
                    c->pendingVal[b] = (c->pendingPress & (1u << b)) && c->pendingVal[b] > pad->q[b]
                                       ? c->pendingVal[b] : pad->q[b];
                }
            }
            c->pendingPress |= lost;
        }
    }
    while (c->inTick[R(c->inputAck + 1)] == c->inputAck + 1) {
        c->inputAck++;
    }
}

void PcNetServerPoll(PcNetServer* s, uint64_t nowNs)
{
    unsigned char msg[kNetMaxPacket];
    PlatNetAddr from;
    int peer, n, i;
    s->sendNs = nowNs;
    while ((n = PcNetRecv(&s->tr, nowNs, &from, &peer, msg, sizeof msg)) > 0) {
        PcNetBuf b;
        PcNetClock k;
        PcNetServerClient* c;
        int type;
        PcNetBufInit(&b, msg, sizeof msg, n);
        type = PcNetReadHead(&b, &k);
        if (type == kNetMsgConnect) {
            PcNetConnectMsg m;
            if (PcNetReadConnect(&b, &m)) {
                SrvConnect(s, &from, peer, &m, nowNs);
            }
            continue;
        }
        c = peer >= 0 ? ClientOfPeer(s, peer) : NULL;
        if (!c) {
            continue;               // only connects from strangers
        }
        c->lastInNs = nowNs;
        if (c->absent) {
            c->absent = 0;
            fprintf(stderr, "[net] server: slot %d is back\n", (int)(c - s->cl));
        }
        if ((int32_t)(k.sendUs - c->echoUs) > 0 || !c->echoAtNs) {
            c->echoUs = k.sendUs;
            c->echoAtNs = nowNs;
        }
        if (type == kNetMsgReady) {
            c->ready = 1;
            if (!s->started) {
                SrvSendAccept(s, c, nowNs);     // the keep-alive (and a clock sample) while the others load
            }
        } else if (type == kNetMsgInput) {
            static PcNetInputMsg m;
            if (PcNetReadInput(&b, &m)) {
                c->started = 1;
                if (m.frameAck > c->frameAck && m.frameAck <= s->lastClosed) {
                    c->frameAck = m.frameAck;
                }
                for (i = 0; i < m.count; i++) {
                    SrvInput(s, c, m.firstTick + i, &m.pad[i], nowNs);
                }
            }
        } else if (type == kNetMsgBye) {
            fprintf(stderr, "[net] server: slot %d said goodbye\n", (int)(c - s->cl));
            c->absent = 1;
        }
    }
    for (i = 0; i < s->cfg.numSlots; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (!c->used) {
            continue;
        }
        if (s->started && !c->started && nowNs - c->lastStartNs > 50000000ull) {
            SrvSendStart(s, c, nowNs);
        }
        if (s->started && !c->absent && nowNs - c->lastInNs > (uint64_t)kNetAbsentMs * 1000000ull) {
            c->absent = 1;
            fprintf(stderr, "[net] server: slot %d is absent (silent %d ms)\n", i, kNetAbsentMs);
        }
        if (!s->started && nowNs - c->lastInNs > 180000000000ull) {
            fprintf(stderr, "[net] server: slot %d timed out before the start\n", i);
            PcNetPeerDrop(&s->tr, c->peer);
            c->used = 0;
        }
    }
}

int PcNetServerAllReady(const PcNetServer* s)
{
    int i;
    for (i = 0; i < s->cfg.numSlots; i++) {
        if (!s->cl[i].used || !s->cl[i].ready) {
            return 0;
        }
    }
    return 1;
}

void PcNetServerStart(PcNetServer* s, uint64_t startNs, uint32_t periodNs)
{
    int i;
    s->started = 1;
    s->startNs = startNs;
    s->periodNs = periodNs;
    for (i = 0; i < s->cfg.numSlots; i++) {
        s->cl[i].lastStartNs = 0;   // the next poll sends it
    }
}

/** The lead report for client @p c: the mean earliness of its newest inputs and their spread (1/256 tick). */
static void LeadReport(const PcNetServerClient* c, int16_t* mean, int16_t* spread)
{
    int i, n = c->earlyN, lo = 0x7FFFFFFF, lo2 = 0x7FFFFFFF;
    long long sumAll = 0, sumRecent = 0;
    if (n < kNetEarlyRecent) {
        *mean = 0;
        *spread = 0x7FFF;
        return;
    }
    for (i = 0; i < n; i++) {
        int v = c->early[i];
        sumAll += v;
        if (v < lo) {
            lo2 = lo;
            lo = v;
        } else if (v < lo2) {
            lo2 = v;
        }
    }
    for (i = 1; i <= kNetEarlyRecent; i++) {
        sumRecent += c->early[(c->earlyPos - i + kNetEarlyWindow) % kNetEarlyWindow];
    }
    {
        long long m = sumRecent / kNetEarlyRecent;
        long long sp = sumAll / n - (n >= 60 ? lo2 : lo);   // the 1st percentile: the second lowest of 120
        m = m < -32000 ? -32000 : m > 32000 ? 32000 : m;
        sp = sp < 0 ? 0 : sp > 32000 ? 32000 : sp;
        *mean = (int16_t)m;
        *spread = (int16_t)sp;
    }
}

/** Sends client @p c the frames it lacks (oldest first, as many as fit), the hashes and its lead report. */
static void SrvSendFrames(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs)
{
    static PcNetFrameMsg m;
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = SrvClock(c, nowNs);
    int i, first = c->frameAck + 1;
    if (first < s->lastClosed - kNetRing / 2) {
        first = s->lastClosed - kNetRing / 2;   // a client that far behind cannot catch up from frames (later round)
    }
    m.inputAck = c->inputAck > s->lastClosed ? c->inputAck : s->lastClosed;
    m.serverTick = s->lastClosed;
    LeadReport(c, &m.earlyMean, &m.earlySpread);
    m.numSlots = (uint8_t)s->cfg.numSlots;
    m.endFlag = s->endTick >= 0 && s->lastClosed >= s->endTick;
    m.numHashes = 0;
    for (i = 0; i < 2; i++) {
        if (s->hashTick[i] >= 0) {
            m.hashTick[m.numHashes] = s->hashTick[i];
            m.hash[m.numHashes++] = s->hash[i];
        }
    }
    m.firstTick = first;
    m.count = 0;
    for (i = first; i <= s->lastClosed && m.count < kNetMaxRun; i++) {
        m.frame[m.count++] = s->frame[R(i)];
    }
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteFrame(&b, &k, &m), nowNs);
}

void PcNetServerClose(PcNetServer* s, int tick, uint64_t nowNs, PcNetPad* out, int neutral)
{
    PcNetFrameRec* f = &s->frame[R(tick)];
    int i, j;
    PcNetServerPoll(s, nowNs);
    memset(f, 0, sizeof *f);
    f->tick = tick;
    for (i = 0; i < s->cfg.numSlots; i++) {
        PcNetServerClient* c = &s->cl[i];
        PcNetPad p;
        if (c->used && c->inTick[R(tick)] == tick) {
            p = c->in[R(tick)];
            c->last = p;
        } else {
            // missing: the newest input received for an earlier tick (a late one is fresher than the last applied)
            for (j = tick - 1; j >= tick - 32 && j >= 0 && c->used; j--) {
                if (c->inTick[R(j)] == j) {
                    c->last = c->in[R(j)];
                    break;
                }
            }
            p = c->last;
            f->flags[i] |= kNetSlotLate;
            c->nMissing++;
            if (c->absent || !c->used) {
                f->flags[i] |= kNetSlotAbsent;
                if (s->bot) {
                    s->bot(i, tick, &p);
                }
            }
        }
        if (neutral) {
            memset(&p, 0, sizeof p);    // a tick whose inputs the simulation does not take: every pad released
            c->pendingPress = 0;
        }
        if (c->pendingPress) {
            int b;
            for (b = 0; b < kNetCarryButtons; b++) {
                if ((c->pendingPress & (1u << b)) && !p.q[b]) {
                    p.q[b] = c->pendingVal[b];
                    f->flags[i] |= kNetSlotCarried;
                }
            }
            if (f->flags[i] & kNetSlotCarried) {
                c->nCarried++;
            }
            c->pendingPress = 0;
        }
        c->applied[R(tick)] = p;
        c->appliedTick[R(tick)] = tick;
        f->pad[i] = p;
        out[i] = p;
    }
    s->lastClosed = tick;
    s->lastCloseNs = nowNs;
    for (i = 0; i < s->cfg.numSlots; i++) {
        if (s->cl[i].used && (s->cl[i].started || s->cl[i].ready)) {
            SrvSendFrames(s, &s->cl[i], nowNs);
        }
    }
}

void PcNetServerResend(PcNetServer* s, uint64_t nowNs)
{
    int i;
    PcNetServerPoll(s, nowNs);
    for (i = 0; i < s->cfg.numSlots; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (c->used && c->started && c->frameAck < s->lastClosed && nowNs - c->lastResendNs >= s->periodNs) {
            c->lastResendNs = nowNs;
            SrvSendFrames(s, c, nowNs);
        }
    }
}

void PcNetServerHash(PcNetServer* s, int tick, uint64_t hash)
{
    s->hashTick[1] = s->hashTick[0];
    s->hash[1] = s->hash[0];
    s->hashTick[0] = tick;
    s->hash[0] = hash;
}

void PcNetServerEnd(PcNetServer* s, int tick)
{
    s->endTick = tick;
}

void PcNetServerShutdown(PcNetServer* s)
{
    unsigned char buf[64];
    int i, r;
    uint64_t now = PlatNetNowNs();
    for (r = 0; r < 3; r++) {
        for (i = 0; i < s->cfg.numSlots; i++) {
            if (s->cl[i].used) {
                PcNetBuf b;
                PcNetClock k = SrvClock(&s->cl[i], now);
                PcNetBufInit(&b, buf, sizeof buf, 0);
                SrvSend(s, &s->cl[i], buf, PcNetWriteBye(&b, &k, 0), now);
            }
        }
    }
    PcNetFlush(&s->tr, ~0ull);
    PcNetTransportClose(&s->tr);
}

void PcNetServerReport(const PcNetServer* s, char* buf, int cap)
{
    int i, n = 0;
    buf[0] = 0;
    for (i = 0; i < s->cfg.numSlots && n < cap; i++) {
        const PcNetServerClient* c = &s->cl[i];
        int16_t mean, spread;
        LeadReport(c, &mean, &spread);
        n += snprintf(buf + n, (size_t)(cap - n), "%sslot %d: inputs %u, late %u, missing %u, carried %u, ahead %u, "
                      "dup %u, rtt %.1f ms, loss out %.1f%%, lead %.2f +%.2f ticks", i ? "; " : "", i, c->nInputs,
                      c->nLate, c->nMissing, c->nCarried, c->nAhead, c->nDup,
                      c->used ? s->tr.peer[c->peer].rttMs : -1.0, c->used ? 100.0 * PcNetPeerLoss(&s->tr, c->peer) : 0,
                      mean / 256.0, spread == 0x7FFF ? 0.0 : spread / 256.0);
    }
}

// ==== the client ====================================================================================================

int PcNetClientOpen(PcNetClient* c, const char* hostPort, uint32_t buildId, uint32_t dataHash, int wantSlot,
                    const PcNetSimCfg* sim)
{
    PlatNetAddr srv, any;
    int i;
    char a[24];
    memset(c, 0, sizeof *c);
    if (PlatNetParse(hostPort, "127.0.0.1", &srv) < 0) {
        fprintf(stderr, "[net] client: bad server address '%s'\n", hostPort ? hostPort : "");
        return -1;
    }
    any.ip = 0;
    any.port = 0;
    if (PcNetTransportOpen(&c->tr, &any, sim) < 0) {
        return -1;
    }
    c->peer = PcNetPeerFind(&c->tr, &srv, 1);
    c->state = kNetConnecting;
    c->buildId = buildId;
    c->dataHash = dataHash;
    c->wantSlot = wantSlot;
    c->nonce = PcNetFnv32(&c->tr, sizeof(int), (uint32_t)PlatNetNowNs()) | 1u;
    c->simTick = -1;
    c->inputAck = -1;
    c->confirmed = -1;
    c->pendingRollback = -1;
    c->serverTick = -1;
    c->endTick = -1;
    c->rate = 1.0;
    c->rttMs = -1.0;
    c->earlySpread = 0x7FFF;
    c->st.firstBadHashTick = -1;
    for (i = 0; i < kNetRing; i++) {
        c->localTick[i] = c->frameTick[i] = c->usedTick[i] = c->localHashTick[i] = -1;
    }
    for (i = 0; i < 16; i++) {
        c->srvHashTick[i] = -1;
    }
    fprintf(stderr, "[net] client: connecting to %s\n", PlatNetAddrStr(&srv, a));
    return 0;
}

/** The client's clock block. */
static PcNetClock CliClock(uint64_t nowNs)
{
    PcNetClock k;
    k.sendUs = Us(nowNs);
    k.echoUs = 0;
    k.holdUs = 0;
    return k;
}

/** A clock sample from a server packet: the round trip and the offset; the fastest of the last 16 is kept. */
static void CliClockSample(PcNetClient* c, const PcNetClock* k, uint64_t nowNs)
{
    uint32_t now = Us(nowNs), rtt, best = 0xFFFFFFFFu;
    int i, n;
    if (!k->echoUs) {
        return;
    }
    rtt = now - k->echoUs;
    if ((int32_t)rtt < 0 || rtt < k->holdUs || rtt > 5000000u) {
        return;
    }
    rtt -= k->holdUs;
    c->rttUs[c->clockN % 16] = rtt;
    c->offUs[c->clockN % 16] = k->sendUs + rtt / 2 - now;
    c->clockN++;
    n = c->clockN < 16 ? c->clockN : 16;
    for (i = 0; i < n; i++) {
        if (c->rttUs[i] < best) {
            best = c->rttUs[i];
            c->offsetUs = c->offUs[i];
        }
    }
    c->offsetOk = 1;
    c->rttMs = best / 1000.0;
}

/** Sends @p n bytes of message to the server. */
static void CliSend(PcNetClient* c, const unsigned char* msg, int n, uint64_t nowNs)
{
    if (n > 0) {
        PcNetSend(&c->tr, c->peer, msg, n, nowNs);
        c->lastSendNs = nowNs;
    }
}

/** Takes a frame packet: new frames (checked against what was used), the hashes, the lead report. */
static void CliFrames(PcNetClient* c, const PcNetFrameMsg* m)
{
    int i, s, j;
    if (m->numSlots != c->acc.numSlots) {
        return;
    }
    if (m->inputAck > c->inputAck) {
        c->inputAck = m->inputAck;
    }
    if (m->serverTick > c->serverTick) {
        c->serverTick = m->serverTick;
        c->earlyMean = m->earlyMean;
        c->earlySpread = m->earlySpread;
    }
    if (m->endFlag && c->endTick < 0) {
        c->endTick = m->serverTick;
    }
    for (i = 0; i < m->numHashes; i++) {
        int t = m->hashTick[i], k = (t / kNetHashEvery) & 15;
        if (c->srvHashTick[k] != t) {
            c->srvHashTick[k] = t;
            c->srvHash[k] = m->hash[i];
            c->srvHashDone[k] = 0;
        }
    }
    for (i = 0; i < m->count; i++) {
        const PcNetFrameRec* f = &m->frame[i];
        int t = f->tick, r = R(t);
        if (t <= c->confirmed - kNetRing / 2 || c->frameTick[r] == t) {
            continue;
        }
        c->frame[r] = *f;
        c->frameTick[r] = t;
        if (f->flags[c->acc.slot] & kNetSlotLate) {
            c->st.lateOwn++;
        }
        if (f->flags[c->acc.slot] & kNetSlotCarried) {
            c->st.carriedOwn++;
        }
        if (c->usedTick[r] == t) {
            for (s = 0; s < m->numSlots; s++) {
                if ((c->usedMask[r] & (1u << s)) && !PadEq(&c->used[r][s], &f->pad[s])) {
                    if (c->pendingRollback < 0 || t < c->pendingRollback) {
                        c->pendingRollback = t;
                    }
                    break;
                }
            }
        }
    }
    for (j = c->confirmed + 1; c->frameTick[R(j)] == j; j++) {
        c->confirmed = j;
    }
}

void PcNetClientPoll(PcNetClient* c, uint64_t nowNs)
{
    unsigned char msg[kNetMaxPacket], out[kNetMaxPacket];
    PlatNetAddr from;
    int peer, n;
    PcNetBuf b;
    PcNetClock k;
    if (c->state == kNetFailed || c->state == kNetEnded) {
        return;
    }
    if (!c->openNs) {
        c->openNs = nowNs;          // the first poll: the connect's time-out counts from here (the caller's clock)
    }
    if (c->lastPollNs && nowNs - c->lastPollNs > 1000000000ull && c->lastRecvNs) {
        c->lastRecvNs = nowNs;      // not polled for a while (a load): the server's silence counts from now
    }
    c->lastPollNs = nowNs;
    while ((n = PcNetRecv(&c->tr, nowNs, &from, &peer, msg, sizeof msg)) > 0) {
        int type;
        if (peer != c->peer) {
            continue;
        }
        c->lastRecvNs = nowNs;
        PcNetBufInit(&b, msg, sizeof msg, n);
        type = PcNetReadHead(&b, &k);
        CliClockSample(c, &k, nowNs);
        if (type == kNetMsgAccept && c->state == kNetConnecting) {
            if (PcNetReadAccept(&b, &c->acc) && c->acc.nonce == c->nonce) {
                c->state = kNetAccepted;
                fprintf(stderr, "[net] client: accepted as slot %d of %d (rider %d), descriptor %d bytes\n",
                        c->acc.slot, c->acc.numSlots, c->acc.slotRider[c->acc.slot], c->acc.descLen);
            }
        } else if (type == kNetMsgReject && c->state == kNetConnecting) {
            uint32_t nonce;
            if (PcNetReadReject(&b, &nonce, &c->rejectReason) && nonce == c->nonce) {
                c->state = kNetFailed;
                fprintf(stderr, "[net] client: refused (reason %d)\n", c->rejectReason);
            }
        } else if (type == kNetMsgStart && (c->state == kNetReady || c->state == kNetAccepted)) {
            if (PcNetReadStart(&b, &c->start)) {
                c->state = kNetStarted;
                c->localStartNs = 0;
            }
        } else if (type == kNetMsgFrame && c->state >= kNetAccepted) {
            static PcNetFrameMsg m;
            if (PcNetReadFrame(&b, &m)) {
                CliFrames(c, &m);
            }
        } else if (type == kNetMsgBye) {
            fprintf(stderr, "[net] client: the server said goodbye\n");
            c->state = kNetEnded;
            return;
        }
    }
    if (c->state == kNetStarted && !c->localStartNs && c->offsetOk) {
        // tick 0 locally: the server's due time, in our clock, minus the lead (one-way trip + 2 ticks)
        uint32_t startLocalUs = c->start.startUs - c->offsetUs;
        int32_t inUs = (int32_t)(startLocalUs - Us(nowNs));
        int64_t lead = (int64_t)(c->rttMs * 500.0) + 2 * (int64_t)c->start.periodNs / 1000;
        int64_t due = (int64_t)nowNs + ((int64_t)inUs - lead) * 1000;
        c->localStartNs = due > 0 ? (uint64_t)due : 1;
        fprintf(stderr, "[net] client: the start in %d ms (server clock offset %d us, rtt %.1f ms, lead %.1f ms)\n",
                inUs / 1000, (int)c->offsetUs, c->rttMs, lead / 1000.0);
    }
    if (c->state == kNetConnecting && nowNs - c->lastSendNs > 250000000ull) {
        PcNetConnectMsg m;
        m.version = kNetProtocolVersion;
        m.buildId = c->buildId;
        m.dataHash = c->dataHash;
        m.nonce = c->nonce;
        m.wantSlot = (int8_t)c->wantSlot;
        k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteConnect(&b, &k, &m), nowNs);
    } else if ((c->state == kNetReady || c->state == kNetAccepted) && nowNs - c->lastSendNs > 100000000ull) {
        // ready (or, while loading, a keep-alive the server ignores: an empty ready is sent only once loaded)
        k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        if (c->state == kNetReady) {
            CliSend(c, out, PcNetWriteReady(&b, &k), nowNs);
        } else {
            PcNetConnectMsg m;
            m.version = kNetProtocolVersion;
            m.buildId = c->buildId;
            m.dataHash = c->dataHash;
            m.nonce = c->nonce;
            m.wantSlot = (int8_t)c->acc.slot;
            CliSend(c, out, PcNetWriteConnect(&b, &k, &m), nowNs);
        }
    }
    if (c->lastRecvNs ? nowNs - c->lastRecvNs > 10000000000ull : nowNs - c->openNs > 120000000000ull) {
        fprintf(stderr, "[net] client: the server is silent: giving up\n");
        c->state = kNetFailed;
    }
}

void PcNetClientReady(PcNetClient* c)
{
    if (c->state == kNetAccepted) {
        c->state = kNetReady;
        c->lastSendNs = 0;
    }
}

int PcNetClientStartDue(PcNetClient* c, uint64_t nowNs)
{
    return c->state == kNetStarted && c->localStartNs && nowNs >= c->localStartNs;
}

/** Compares the server's hashes of confirmed, settled ticks with the client's own. */
static void CliCheckHashes(PcNetClient* c)
{
    int k;
    for (k = 0; k < 16; k++) {
        int t = c->srvHashTick[k];
        if (t < 0 || c->srvHashDone[k] || t > c->confirmed || (c->pendingRollback >= 0 && t >= c->pendingRollback)) {
            continue;
        }
        if (t >= c->simTick) {
            continue;               // not simulated here yet (simTick is the tick about to run)
        }
        c->srvHashDone[k] = 1;
        if (c->localHashTick[R(t)] != t) {
            c->st.hashMissing++;
            continue;
        }
        c->st.hashChecked++;
        if (c->localHash[R(t)] != c->srvHash[k]) {
            c->st.hashBad++;
            if (c->st.firstBadHashTick < 0) {
                c->st.firstBadHashTick = t;
            }
            fprintf(stderr, "[net] client: DESYNC at tick %d: server %016llx, here %016llx\n", t,
                    (unsigned long long)c->srvHash[k], (unsigned long long)c->localHash[R(t)]);
        }
    }
}

int PcNetClientBeginTick(PcNetClient* c, int tick, uint64_t nowNs)
{
    int m;
    PcNetClientPoll(c, nowNs);
    c->simTick = tick;
    CliCheckHashes(c);
    m = c->pendingRollback;
    c->pendingRollback = -1;
    if (m >= tick) {
        m = -1;                     // not simulated yet: nothing to undo
    }
    if (m >= 0) {
        unsigned int d = (unsigned int)(tick - m);
        c->st.rollbacks++;
        c->st.rollbackTicks += d;
        if (d > c->st.rollbackMax) {
            c->st.rollbackMax = d;
        }
        c->st.depthHist[d <= 1 ? 0 : d <= 4 ? 1 : d <= 8 ? 2 : d <= 15 ? 3 : 4]++;
    }
    if (tick - c->confirmed > c->st.predictMax) {
        c->st.predictMax = tick - c->confirmed;
    }
    return m;
}

void PcNetClientLocal(PcNetClient* c, int tick, const PcNetPad* pad)
{
    c->local[R(tick)] = *pad;
    c->localTick[R(tick)] = tick;
}

int PcNetClientInput(PcNetClient* c, int slot, int tick, PcNetPad* out)
{
    int r = R(tick), conf = 0;
    if (c->frameTick[r] == tick) {
        *out = c->frame[r].pad[slot];
        conf = 1;
    } else if (slot == c->acc.slot && c->localTick[r] == tick) {
        *out = c->local[r];
    } else if (c->confirmed >= 0 && c->confirmed > tick - kNetRing / 2) {
        *out = c->frame[R(c->confirmed)].pad[slot];   // the prediction: the newest confirmed input
    } else {
        memset(out, 0, sizeof *out);
    }
    if (c->usedTick[r] != tick) {
        c->usedTick[r] = tick;
        c->usedMask[r] = 0;
    }
    c->used[r][slot] = *out;
    c->usedMask[r] |= 1u << slot;
    return conf;
}

void PcNetClientTickHash(PcNetClient* c, int tick, uint64_t hash)
{
    c->localHash[R(tick)] = hash;
    c->localHashTick[R(tick)] = tick;
}

/** The tick rate from the lead report and the prediction depth (DESIGN 4.1: +/-2%, down to -10% past the cap). */
static double CliRate(PcNetClient* c, int tick)
{
    int depth = tick - c->confirmed;
    double err, d;
    if (c->confirmed >= 0 && depth > kNetPredictCap) {
        c->st.capTicks++;
        d = 0.02 * (depth - kNetPredictCap);
        return 1.0 - (d > 0.10 ? 0.10 : d);
    }
    if (c->earlySpread == 0x7FFF) {
        return 1.0;
    }
    // the target: the newest inputs' mean earliness = 1 tick + the spread down to the 1st percentile
    err = (c->earlyMean - 256.0 - c->earlySpread) / 256.0;     // ticks; > 0: too early (slow down)
    if (err > -0.25 && err < 0.25) {
        return 1.0;
    }
    if (err < -2.0) {
        c->st.catchUpTicks++;
        return 1.20;                // far behind (a hitch): catch up at +20%, its inputs late meanwhile
    }
    d = err * 0.01;
    return 1.0 - (d > 0.02 ? 0.02 : d < -0.02 ? -0.02 : d);
}

void PcNetClientEndTick(PcNetClient* c, int tick, uint64_t nowNs)
{
    static PcNetInputMsg m;
    unsigned char out[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = CliClock(nowNs);
    int t;
    if (c->state != kNetStarted) {
        return;
    }
    m.frameAck = c->confirmed;
    m.simTick = tick;
    // the inputs the server lacks; always this tick's, even when late (the server carries a lost press edge, R5)
    m.firstTick = c->inputAck + 1 > tick - kNetMaxAhead ? c->inputAck + 1 : tick - kNetMaxAhead;
    if (m.firstTick > tick) {
        m.firstTick = tick;
    }
    if (m.firstTick < 0) {
        m.firstTick = 0;
    }
    while (m.firstTick <= tick && c->localTick[R(m.firstTick)] != m.firstTick) {
        m.firstTick++;              // before the first local input (or lost from the ring)
    }
    m.count = 0;
    for (t = m.firstTick; t <= tick && m.count < kNetMaxRun && c->localTick[R(t)] == t; t++) {
        m.pad[m.count++] = c->local[R(t)];
    }
    PcNetBufInit(&b, out, sizeof out, 0);
    CliSend(c, out, PcNetWriteInput(&b, &k, &m), nowNs);
    c->rate = CliRate(c, tick);
}

int PcNetClientConfirmed(const PcNetClient* c)
{
    return c->confirmed;
}

void PcNetClientShutdown(PcNetClient* c)
{
    unsigned char out[64];
    int r;
    uint64_t now = PlatNetNowNs();
    for (r = 0; r < 3 && c->peer >= 0; r++) {
        PcNetBuf b;
        PcNetClock k = CliClock(now);
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteBye(&b, &k, 0), now);
    }
    PcNetFlush(&c->tr, ~0ull);
    PcNetTransportClose(&c->tr);
}

void PcNetClientReport(const PcNetClient* c, char* buf, int cap)
{
    const PcNetClientStats* s = &c->st;
    snprintf(buf, (size_t)cap, "slot %d: rollbacks %u (ticks %u, mean %.1f, max %u; depth 1 / 2-4 / 5-8 / 9-15 / 16+: "
             "%u / %u / %u / %u / %u), hashes %u checked, %u bad (first %d), %u missing; own late %u, carried %u; "
             "prediction max %d, capped ticks %u, catch-up ticks %u; rtt %.1f ms, loss out %.1f%%", c->acc.slot,
             s->rollbacks, s->rollbackTicks, s->rollbacks ? (double)s->rollbackTicks / s->rollbacks : 0.0,
             s->rollbackMax, s->depthHist[0], s->depthHist[1], s->depthHist[2], s->depthHist[3], s->depthHist[4],
             s->hashChecked, s->hashBad, s->firstBadHashTick, s->hashMissing, s->lateOwn, s->carriedOwn, s->predictMax,
             s->capTicks, s->catchUpTicks, c->rttMs, 100.0 * PcNetPeerLoss(&c->tr, c->peer));
}
