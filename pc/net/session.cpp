// pc/net/session.cpp: the online session's server and client state machines (rounds N1B, N1C;
// docs/online/SESSION.md). Host build only. Single-threaded per object: the caller serialises the calls (the game's
// adapter holds one lock for its main thread and its receive pump); every function takes the host clock reading it
// acts at.
#include "session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

const int kNever = 0x7FFFFFFF;  ///< a ctrlFrom no tick reaches: the bot drives the own slot

/** The low 32 bits of a clock reading in us (the packets' time stamps). */
uint32_t Us(uint64_t ns)
{
    return (uint32_t)(ns / 1000ull);
}

/** The ring index of tick @p t. */
int R(int t)
{
    return t & (kNetRing - 1);
}

int PadEq(const PcNetPad* a, const PcNetPad* b)
{
    return !memcmp(a->q, b->q, sizeof a->q);
}

/**
 * Grows an array of @p size-byte elements, zero-filled, so that index @p i fits (doubling, from 4,096).
 * @return 1, or 0 when out of memory (the array is unchanged)
 */
int Grow(void** arr, int* cap, int i, size_t size)
{
    int n = *cap ? *cap : 4096;
    void* p;
    if (i < *cap) {
        return 1;
    }
    while (n <= i) {
        n *= 2;
    }
    p = realloc(*arr, (size_t)n * size);
    if (!p) {
        return 0;
    }
    memset((char*)p + (size_t)*cap * size, 0, (size_t)(n - *cap) * size);
    *arr = p;
    *cap = n;
    return 1;
}

/** Grow for an array and its parallel byte array of flags (one capacity). @return 1, or 0 when out of memory */
int Grow2(void** arr, void** flags, int* cap, int i, size_t size)
{
    int c1 = *cap, c2 = *cap;
    if (i < *cap) {
        return 1;
    }
    if (!Grow(arr, &c1, i, size) || !Grow(flags, &c2, i, 1)) {
        fprintf(stderr, "[net] out of memory for a log of %d entries\n", i);
        exit(4);
    }
    *cap = c1;
    return 1;
}

/**
 * Round K2: drops the first @p shift entries of an array of *@p cap @p size-byte entries (and of its byte array of
 * flags, if any): the rest move down and the array shrinks to them.
 */
void Drop(void** arr, unsigned char** flags, int* cap, int shift, size_t size)
{
    if (shift <= 0 || !*arr) {
        return;
    }
    if (shift >= *cap) {
        memset(*arr, 0, (size_t)*cap * size);           // (all of it: emptied, the capacity kept)
        if (flags) {
            memset(*flags, 0, (size_t)*cap);
        }
        return;
    }
    const int n = *cap - shift;
    memmove(*arr, (char*)*arr + (size_t)shift * size, (size_t)n * size);
    void* p = realloc(*arr, (size_t)n * size);
    if (p) {
        *arr = p;
    }
    if (flags) {
        memmove(*flags, *flags + shift, (size_t)n);
        void* q = realloc(*flags, (size_t)n);
        if (q) {
            *flags = (unsigned char*)q;
        }
    }
    *cap = n;
}

enum { kTrimSlack = 4096 };         ///< round K2: a log trims once it passes its window by this many ticks

/** Round K2: how many entries a log of window @p keep, based at @p base, drops now its newest is @p newest (0: none). */
int TrimShift(int keep, int base, int newest)
{
    return keep > 0 && newest - base >= keep + kTrimSlack ? newest - keep - base : 0;
}

/** The same for a log by hashed tick (tick / kNetHashEvery). */
int TrimShiftH(int keep, int base, int newest)
{
    return keep > 0 && newest - base >= (keep + kTrimSlack) / kNetHashEvery ? newest - keep / kNetHashEvery - 1 - base
                                                                             : 0;
}

void TrimLog(const char* who, int from, int kept, size_t bytes)
{
    static int logged;
    if (logged++ < 6) {
        fprintf(stderr, "[net] %s: the frame log trimmed: the frames before tick %d dropped (%d kept, %lu bytes)\n",
                who, from, kept, (unsigned long)bytes);
    }
}

} // namespace

// ==== the server ====================================================================================================

int PcNetServerOpen(PcNetServer* s, const PcNetServerCfg* cfg)
{
    char b[24];
    memset(s, 0, sizeof *s);
    s->cfg = *cfg;
    s->lastClosed = -1;
    s->endTick = -1;
    s->heat = 1;
    s->endReqSlot = -1;
    s->restartMark = -1;
    s->loadCapNs = cfg->loadCapMs > 0 ? PlatNetNowNs() + (uint64_t)cfg->loadCapMs * 1000000ull : 0;
    s->hashTick[0] = s->hashTick[1] = -1;
    if (cfg->numSlots < 1 || cfg->numSlots > kNetMaxSlots || PcNetTransportOpen(&s->tr, &cfg->bind, cfg->sim) < 0) {
        return -1;
    }
    if (cfg->sec) {
        PcSecServer sc = *cfg->sec;
        int r;
        sc.numSlots = cfg->numSlots;
        r = PcNetTransportSecureServer(&s->tr, &sc);
        PcSecWipe(&sc, sizeof sc);
        if (r < 0) {
            PcNetTransportClose(&s->tr);
            return -1;
        }
    }
    s->cfg.sec = NULL;          // (the transport keeps its own copy of the keys)
    fprintf(stderr, "[net] server: listening on %s for %d players%s\n", PlatNetAddrStr(&cfg->bind, b), cfg->numSlots,
            cfg->sec ? ": connect tokens required, every packet sealed" : "");
    if (!cfg->sec) {
        fprintf(stderr, "[net] server: *** NO KEY: plain UDP, anyone who knows this address can join (LAN / test "
                "mode; SSX3_NET_KEY_FILE turns tokens on) ***\n");
    }
    return 0;
}

namespace {

/** The clock block of a packet to client @p c. */
PcNetClock SrvClock(const PcNetServerClient* c, uint64_t nowNs)
{
    PcNetClock k;
    k.sendUs = Us(nowNs);
    k.echoUs = c ? c->echoUs : 0;
    k.holdUs = c && c->echoAtNs ? Us(nowNs - c->echoAtNs) : 0;
    return k;
}

/** Sends @p n bytes of @p msg to client @p c. */
void SrvSend(PcNetServer* s, PcNetServerClient* c, const unsigned char* msg, int n, uint64_t nowNs)
{
    if (n > 0) {
        PcNetSend(&s->tr, c->peer, msg, n, nowNs);
    }
}

/** The client entry of transport peer @p peer (null: none). */
PcNetServerClient* ClientOfPeer(PcNetServer* s, int peer)
{
    int i;
    for (i = 0; i < kNetMaxClients; i++) {
        if (s->cl[i].used && s->cl[i].peer == peer) {
            return &s->cl[i];
        }
    }
    return NULL;
}

/** The slot (or spectator entry) index of @p c. */
int SlotOf(const PcNetServer* s, const PcNetServerClient* c)
{
    return (int)(c - s->cl);
}

/** The bot takes slot @p c over from the next tick to close (a drop, a rejoin, a desync); a pending handover goes. */
void BotTakes(PcNetServer* s, PcNetServerClient* c, const char* why)
{
    c->handTick = -1;
    c->earlyN = c->earlyPos = 0;            // the lead report starts again with the player's next inputs
    if (c->spectator || c->autoMode || !s->started) {
        return;
    }
    c->autoMode = 1;
    c->autoFrom = s->lastClosed + 1;
    fprintf(stderr, "[net] server: slot %d: %s: the bot drives it from tick %d\n", SlotOf(s, c), why, c->autoFrom);
}

/**
 * Round K4: player @p c is absent (silent, its goodbye): the bot takes its slot (BotTakes), but not in a career segment
 * (cfg.holdAbsent: no bot rides a career; pc/ctm holds the world and ends the segment past its grace).
 */
void AbsentTakes(PcNetServer* s, PcNetServerClient* c, const char* why)
{
    if (!s->cfg.holdAbsent) {
        c->ownUntil = -1;
        for (int t = s->lastClosed + 1; s->cfg.career && s->started && c->inTick[R(t)] == t; t++) {
            c->ownUntil = t;    // round CTMDROP1: a career's rider leaves by what it rode into last (a lodge's door)
        }
        BotTakes(s, c, why);
        return;
    }
    if (!c->spectator && s->started) {
        fprintf(stderr, "[net] server: slot %d: %s: a career segment: no bot (the world holds)\n", SlotOf(s, c), why);
    }
}

/**
 * Round SV1: spectator @p c has left (@p why: its goodbye, its silence): its entry and its peer are freed, so another
 * spectator (or this one again) can take the place, and the riders' counts drop (WATCHERS).
 */
void SrvSpectatorGone(PcNetServer* s, PcNetServerClient* c, const char* why)
{
    fprintf(stderr, "[net] server: spectator %d left (%s): its place is free\n", SlotOf(s, c) - kNetMaxSlots, why);
    PcNetPeerDrop(&s->tr, c->peer);
    c->used = 0;
    c->watching = -1;
    s->watchersDirty = 1;
}

/**
 * Round SV1: WATCHERS (each rider's spectators) to every client, when a spectator's WATCH changed, one came or left
 * (watchersDirty), or kNetWatchersResendMs since the last (a lost one is made good). Presentation only.
 */
void SrvWatchers(PcNetServer* s, uint64_t nowNs)
{
    unsigned char buf[64];
    uint8_t n[kNetRiders];
    int i, any = 0;
    memset(n, 0, sizeof n);
    for (i = kNetMaxSlots; i < kNetMaxClients; i++) {
        const PcNetServerClient* c = &s->cl[i];
        if (c->used && c->spectator && c->watching >= 0 && c->watching < kNetRiders) {
            n[c->watching]++;
        }
    }
    for (i = 0; i < kNetMaxClients; i++) {
        any |= s->cl[i].used;
    }
    if (!any || (!s->watchersDirty && s->watchersNs && nowNs - s->watchersNs < kNetWatchersResendMs * 1000000ull)) {
        return;
    }
    if (memcmp(n, s->watchers, sizeof n)) {
        fprintf(stderr, "[net] server: spectators watching each rider: %d %d %d %d %d %d\n", n[0], n[1], n[2], n[3],
                n[4], n[5]);
    }
    memcpy(s->watchers, n, sizeof n);
    s->watchersDirty = 0;
    s->watchersNs = nowNs;
    for (i = 0; i < kNetMaxClients; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (c->used) {
            PcNetBuf b;
            PcNetClock k = SrvClock(c, nowNs);
            PcNetBufInit(&b, buf, sizeof buf, 0);
            SrvSend(s, c, buf, PcNetWriteWatchers(&b, &k, n), nowNs);
        }
    }
}

/** The ctrlFrom the frames tell client @p c (protocol.h). */
int CtrlFromOf(const PcNetServerClient* c)
{
    if (c->spectator || c->desyncs >= 2) {
        return kNetCtrlSpectate;
    }
    if (c->autoMode) {
        return c->handTick >= 0 ? c->handTick : kNetCtrlBot;
    }
    return c->ctrlFrom;
}

/**
 * Sends client @p c its accept (again: a repeated connect, or a ready before the start, as the keep-alive). Round N8
 * (protocol 7): in parts of kNetDescPart bytes of the descriptor; @p keepAlive sends the first part only (the client
 * reads no accept once accepted: it is the keep-alive and a clock sample).
 */
void SrvSendAccept(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs, int keepAlive = 0)
{
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k;
    PcNetAcceptMsg acc;
    memset(&acc, 0, sizeof acc);
    acc.nonce = c->nonce;
    acc.raceId = s->cfg.raceId;
    acc.slot = (uint8_t)(c->spectator ? kNetSpectator : SlotOf(s, c));
    acc.numSlots = (uint8_t)s->cfg.numSlots;
    acc.started = (uint8_t)(s->started == 0 ? 0 : c->joining == 1 ? kNetAcceptJoin : 1);   // (round K12b)
    acc.token = c->token;
    acc.serverTick = s->lastClosed;
    memcpy(acc.slotRider, s->cfg.slotRider, sizeof acc.slotRider);
    size_t len = s->cfg.desc ? strlen(s->cfg.desc) : 0;
    acc.descLen = (uint16_t)(len < kNetMaxDesc ? len : 0);
    memcpy(acc.desc, s->cfg.desc, acc.descLen);
    // round N8 (protocol 7): one accept per kNetDescPart bytes of the descriptor (one for an empty one)
    for (int off = 0; off == 0 || (off < acc.descLen && !keepAlive); off += kNetDescPart) {
        acc.partOffset = (uint16_t)off;
        acc.partLen = (uint16_t)(acc.descLen - off < kNetDescPart ? acc.descLen - off : kNetDescPart);
        k = SrvClock(c, nowNs);
        PcNetBufInit(&b, buf, sizeof buf, 0);
        SrvSend(s, c, buf, PcNetWriteAccept(&b, &k, &acc), nowNs);
    }
}

/** Resets the per-connection state of entry @p c for a new peer (a first connect, or a rejoin after a crash). */
void SrvFreshPeer(PcNetServer* s, PcNetServerClient* c, int peer, uint32_t nonce, uint64_t nowNs)
{
    if (c->used && c->peer != peer) {
        PcNetPeerDrop(&s->tr, c->peer);
    }
    c->peer = peer;
    c->nonce = nonce;
    c->ready = c->started = c->absent = 0;
    c->loaded = 0;                  // round OL3: a new process loads again (its LOADING says when it is done)
    c->goSentNs = 0;
    c->frameAck = -1;
    c->sentTo = -1;
    c->echoUs = 0;
    c->echoAtNs = 0;
    c->earlyN = c->earlyPos = 0;
    c->lastStartNs = 0;
    c->readyHeat = c->heatGo = 0;   // round HEATBODY: the old process's: the new one comes to each heat's barrier itself
    c->ackNs = nowNs;
    c->ownUntil = -1;
}

/** Answers a connect from @p from: an accept (a new slot, a rejoin, a spectator, or a repeat) or a reject. */
void SrvConnect(PcNetServer* s, const PlatNetAddr* from, int peer, const PcNetConnectMsg* m0, uint64_t nowNs)
{
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = SrvClock(NULL, nowNs);
    PcNetServerClient* c = peer >= 0 ? ClientOfPeer(s, peer) : NULL;
    const PcSecPeer* sec = PcNetPeerSec(&s->tr, peer);
    PcNetConnectMsg mm = *m0;
    const PcNetConnectMsg* m = &mm;
    int reason = 0, slot = -1, rejoin = 0, back = 0, i;
    char a[24];
    if (sec) {
        // a secure server (round N3A): the connect token decides the slot (or a spectator's place), never the
        // message; the token that holds a slot already takes it back (a rejoin: a new process, a new address)
        mm.flags = (uint8_t)((sec->flags & kSecTokenSpectate ? kNetConnSpectate : 0) | (m0->flags & kNetConnJoin));
        mm.wantSlot = (int8_t)(sec->slot == 0xFF ? -1 : sec->slot);
        mm.token = 0;
        if (sec->slot < kNetMaxSlots && s->cl[sec->slot].used && s->cl[sec->slot].tokenId == sec->tokenId) {
            mm.token = s->cl[sec->slot].token;
        }
    }
    if (m->version != kNetProtocolVersion) {
        reason = kNetRejectVersion;
    } else if (m->buildId != s->cfg.buildId) {
        reason = kNetRejectBuild;
    } else if (m->dataHash != s->cfg.dataHash) {
        reason = kNetRejectData;
    } else if (m->tablesHash != s->cfg.tablesHash) {
        reason = kNetRejectTables;  // round N6: a save's career would ride on one machine only (SESSION.md 21)
    } else if (c) {
        slot = SlotOf(s, c);        // a repeat (a lost accept, or the keep-alive of a loading client)
    } else if (m->token) {
        for (i = 0; i < s->cfg.numSlots && slot < 0; i++) {
            if (s->cl[i].used && s->cl[i].token == m->token && (m->wantSlot < 0 || m->wantSlot == i)) {
                slot = i;
                rejoin = 1;
            }
        }
        reason = slot < 0 ? kNetRejectToken : 0;
    } else if (m->flags & kNetConnSpectate) {
        // round SV1: a secure spectator that comes back (Stop watching, then watching again; a new process) takes the
        // entry its token (or its player) already holds: no second place
        for (i = kNetMaxSlots; i < kNetMaxClients && slot < 0 && sec; i++) {
            const PcNetServerClient* e = &s->cl[i];
            if (e->used && e->spectator
                && (e->tokenId == sec->tokenId || (sec->playerId && e->playerId == sec->playerId))) {
                slot = i;
                back = 1;
            }
        }
        for (i = kNetMaxSlots; i < kNetMaxClients && slot < 0; i++) {
            if (!s->cl[i].used) {
                slot = i;
            }
        }
        reason = slot < 0 ? kNetRejectFull : 0;
    } else if (s->started && !(sec && m->wantSlot >= 0 && m->wantSlot < s->cfg.numSlots
                                 && !s->cl[m->wantSlot].used && s->cl[m->wantSlot].late)) {
        reason = kNetRejectStarted;     // (round H3: a token's slot left empty at the load deadline may still join)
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
        int p = PcNetPeerFind(&s->tr, &to, !s->tr.secMode);
        PcNetRejectMsg rj;
        rj.nonce = m->nonce;
        rj.reason = reason;
        rj.buildId = s->cfg.buildId;
        rj.dataHash = s->cfg.dataHash;
        rj.tablesHash = s->cfg.tablesHash;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        if (p >= 0) {
            PcNetSend(&s->tr, p, buf, PcNetWriteReject(&b, &k, &rj), nowNs);
            if (!ClientOfPeer(s, p) && !s->tr.secMode) {
                PcNetPeerDrop(&s->tr, p);   // (a secure peer stays a while: its repeats get the refusal again)
            }
        }
        fprintf(stderr, "[net] server: refused %s (reason %d%s)\n", PlatNetAddrStr(from, a), reason,
                reason == kNetRejectBuild ? ": another build" : reason == kNetRejectData ? ": other game data"
                : reason == kNetRejectTables ? ": other race tables" : "");
        return;
    }
    if (!c) {
        int p = PcNetPeerFind(&s->tr, from, 1);
        if (p < 0) {
            return;
        }
        c = &s->cl[slot];
        if (back) {
            SrvFreshPeer(s, c, p, m->nonce, nowNs);    // round SV1: (the old peer, if another, is dropped)
            c->tokenId = sec->tokenId;
            c->watching = -1;
            s->watchersDirty = 1;
            c->rejoins++;
            fprintf(stderr, "[net] server: %s watches again (spectator %d: its place kept, server tick %d)\n",
                    PlatNetAddrStr(from, a), slot - kNetMaxSlots, s->lastClosed);
        } else if (rejoin) {
            SrvFreshPeer(s, c, p, m->nonce, nowNs);
            c->rejoins++;
            fprintf(stderr, "[net] server: %s rejoins slot %d (server tick %d)\n", PlatNetAddrStr(from, a), slot,
                    s->lastClosed);
            c->fresh = s->started != 0;     // round CTMDROP1: (a career's world: PcNetServerSlotFresh)
            BotTakes(s, c, "a rejoin");   // its new process starts from the race's start: the bot until the handover
            c->joining = 0;
            c->joinTick = -1;
            if ((m->flags & kNetConnJoin) && s->started && s->joinWanted && s->joinWanted(slot)) {
                c->joining = 1;     // round K12b: a co-op career's dropped rider: its new process joins from the
                c->joinNs = nowNs;  // partner's snapshot (pc/net/snapjoin.cpp), no frames until then
                fprintf(stderr, "[net] server: slot %d joins from a snapshot (no frames until it is "
                        "restored)\n", slot);
            }
        } else {
            memset(c, 0, sizeof *c);
            SrvFreshPeer(s, c, p, m->nonce, nowNs);
            c->used = 1;
            c->spectator = slot >= kNetMaxSlots;
            c->token = (PcNetFnv32(&nowNs, sizeof nowNs, m->nonce ^ (uint32_t)(slot * 0x9E3779B9u)) | 1u);
            c->tokenId = sec ? sec->tokenId : 0;
            c->playerId = sec ? sec->playerId : 0;
            c->inputAck = -1;
            c->autoFrom = c->handTick = c->desyncTick = -1;
            c->connectNs = c->loadMoveNs = nowNs;   // round OL4: its load's progress counts from here
            for (i = 0; i < kNetRing; i++) {
                c->inTick[i] = c->appliedTick[i] = -1;
            }
            c->watching = -1;           // round SV1: no rider shown yet
            if (c->spectator) {
                s->watchersDirty = 1;
                fprintf(stderr, "[net] server: %s watches (spectator %d, server tick %d)\n", PlatNetAddrStr(from, a),
                        slot - kNetMaxSlots, s->lastClosed);
            } else {
                fprintf(stderr, "[net] server: %s is slot %d (rider %d)\n", PlatNetAddrStr(from, a), slot,
                        s->cfg.slotRider[slot]);
                if (s->started) {
                    c->late = 1;    // round H3: after the load deadline: the bot keeps the slot until the handover
                    BotTakes(s, c, "a late join");
                } else if (s->goNs) {
                    c->late = 1;    // round OL3: after the go: AUTO from tick 0 unless at its barrier by the start
                    fprintf(stderr, "[net] server: slot %d connects after the go: AUTO (it joins when loaded)\n", slot);
                }
            }
        }
    }
    c->lastInNs = nowNs;
    SrvSendAccept(s, c, nowNs);
}

/** Sends client @p c the start of @p heat, the newest or an earlier one (until its inputs show it has begun). */
void SrvSendStart(PcNetServer* s, PcNetServerClient* c, int heat, uint64_t nowNs)
{
    unsigned char buf[64];
    PcNetBuf b;
    PcNetClock k = SrvClock(c, nowNs);
    PcNetStartMsg m;
    const int now = heat == s->heat;
    m.startUs = Us(now ? s->startNs : s->heats[heat & 255].startNs);
    m.periodNs = s->periodNs;
    m.late = (uint8_t)(c->late != 0);
    m.heat = (uint8_t)heat;                     // round OL1a: the heat (a later one: its first tick)
    m.firstTick = heat <= 1 ? 0 : now ? s->heatFirst : s->heats[heat & 255].first;
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteStart(&b, &k, &m), nowNs);
    c->lastStartNs = nowNs;
}

/** An input of client @p c for tick @p t arrived at @p nowNs. */
void SrvInput(PcNetServer* s, PcNetServerClient* c, int t, const PcNetPad* pad, uint64_t nowNs)
{
    int i = R(t);
    if (t > s->lastClosed + kNetMaxAhead) {
        c->nAhead++;                // more than a second ahead: ignored (DESIGN 5)
        return;
    }
    if (t <= s->lastClosed - kNetRing / 2) {
        return;                     // too old to matter
    }
    if (s->heat > 1 && t >= s->heatFirst) {
        c->heatGo = 1;              // round OL1a: the heat's START arrived (not resent)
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
        if (c->appliedTick[i] == t && !c->autoMode) {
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

/** The lead report for client @p c: the mean earliness of its newest inputs and their spread (1/256 tick). */
void LeadReport(const PcNetServerClient* c, int16_t* mean, int16_t* spread)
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

/**
 * Sends client @p c one frame packet from tick @p first (as many frames as fit), with the hashes of the ticks it covers
 * and the newest ones, its lead report and its ctrlFrom. @return the frames sent
 */
int SrvSendFrom(PcNetServer* s, PcNetServerClient* c, int first, uint64_t nowNs)
{
    static PcNetFrameMsg m;
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = SrvClock(c, nowNs);
    int i, h;
    if (c->joining == 1) {
        return 0;                   // round K12b: a snapshot join under way: its frames start after the restore
    }
    if (first < s->logBase) {
        first = s->logBase;         // round K2: a trimmed world segment's window (a catch-up from its first frame)
    }
    m.inputAck = c->inputAck > s->lastClosed ? c->inputAck : s->lastClosed;
    m.serverTick = s->lastClosed;
    LeadReport(c, &m.earlyMean, &m.earlySpread);
    m.numSlots = (uint8_t)s->cfg.numSlots;
    m.endFlag = s->endTick >= 0 && s->lastClosed >= s->endTick;
    m.endTick = s->endTick;         // round OL1a: the host's end, known ahead of its tick
    m.ctrlFrom = CtrlFromOf(c);
    m.numHashes = 0;
    for (h = (first + kNetHashEvery - 1) / kNetHashEvery; h * kNetHashEvery < first + kNetMaxRun && m.numHashes < 2;
         h++) {
        if (h >= s->hashBase && h - s->hashBase < s->hashCap && s->hashHave[h - s->hashBase]) {
            m.hashTick[m.numHashes] = h * kNetHashEvery;
            m.hash[m.numHashes++] = s->hashLog[h - s->hashBase];
        }
    }
    for (i = 0; i < 2; i++) {
        if (s->hashTick[i] >= 0 && (m.numHashes == 0 || s->hashTick[i] != m.hashTick[m.numHashes - 1])) {
            m.hashTick[m.numHashes] = s->hashTick[i];
            m.hash[m.numHashes++] = s->hash[i];
        }
    }
    m.firstTick = first;
    m.count = 0;
    for (i = first; i <= s->lastClosed && m.count < kNetMaxRun; i++) {
        m.frame[m.count++] = s->log[i - s->logBase];
    }
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteFrame(&b, &k, &m), nowNs);
    return m.count;
}

/**
 * The bulk sender for a client behind the server (a rejoin, a spectator, a client back from a drop): up to
 * kNetBulkPackets more packets beyond the one that starts at its acknowledgement, at most kNetBulkWindow frames past
 * it; after 300 ms without progress it sends again from there (a lost packet).
 */
void SrvBulk(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs)
{
    int from, k;
    if (c->frameAck >= s->lastClosed - kNetMaxRun) {
        c->sentTo = c->frameAck;
        return;
    }
    if (nowNs - c->ackNs > 300000000ull) {
        c->sentTo = c->frameAck + kNetMaxRun;       // no progress: the window again from the acknowledgement
        c->ackNs = nowNs;
    }
    from = c->sentTo + 1 > c->frameAck + 1 + kNetMaxRun ? c->sentTo + 1 : c->frameAck + 1 + kNetMaxRun;
    for (k = 0; k < kNetBulkPackets && from <= s->lastClosed && from <= c->frameAck + kNetBulkWindow; k++) {
        int n = SrvSendFrom(s, c, from, nowNs);
        if (n <= 0) {
            break;
        }
        from += n;
        c->sentTo = from - 1;
    }
}

/** Sends client @p c the frames it lacks: the packet from its acknowledgement, and the bulk sender's when behind. */
void SrvSendFrames(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs)
{
    SrvSendFrom(s, c, c->frameAck + 1, nowNs);
    SrvBulk(s, c, nowNs);
}

/** A desync report from client @p c: its groups against the server's at that tick, the bot, the answer. */
void SrvDesync(PcNetServer* s, PcNetServerClient* c, const PcNetDesyncMsg* m, uint64_t nowNs)
{
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = SrvClock(c, nowNs);
    PcNetDesyncMsg r;
    if (m->tick != c->desyncTick) {
        int h = m->tick / kNetHashEvery, i;
        uint64_t mask = 0;
        h -= s->hashBase;           // (round K2: a trimmed world segment's hashes)
        if (m->tick % kNetHashEvery == 0 && h >= 0 && h < s->hashCap && s->hashHave[h] && h < s->grpCap) {
            for (i = 0; i < m->numGroups && i < s->numGroups && i < 64; i++) {
                if (m->groups[i] != s->grpLog[(size_t)h * kNetMaxGroups + i]) {
                    mask |= 1ull << i;
                }
            }
        }
        if (s->cfg.career && c->desyncTick >= 0 && m->tick - c->desyncTick >= kNetDesyncForgetTicks) {
            c->desyncs = 0;         // round CTMDROP1: a world runs for hours: the one long ago is not counted
        }
        c->desyncTick = m->tick;
        c->desyncMask = mask;
        c->desyncs++;
        fprintf(stderr, "[net] server: slot %d DESYNC %d at tick %d (groups %016llx)%s\n", SlotOf(s, c), c->desyncs,
                m->tick, (unsigned long long)mask, c->desyncs >= 2 ? ": it watches the rest of the race" : "");
        BotTakes(s, c, "a desync");
    }
    memset(&r, 0, sizeof r);
    r.tick = c->desyncTick;
    r.mask = c->desyncMask;
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteDesync(&b, &k, &r), nowNs);
}

/** Client @p c caught up on the log at its tick @p simTick: the handover's tick T_r (DESIGN 4.6.2). */
void SrvCaughtUp(PcNetServer* s, PcNetServerClient* c, int simTick)
{
    int rtt, base;
    if (c->spectator || !c->autoMode || c->handTick >= 0 || c->desyncs >= 2) {
        return;
    }
    rtt = (int)(s->tr.peer[c->peer].rttMs * 1e6 / (double)s->periodNs) + 1;
    base = s->lastClosed > simTick ? s->lastClosed : simTick;
    c->handTick = base + rtt + kNetHandoverTicks;
    fprintf(stderr, "[net] server: slot %d caught up (its tick %d, server tick %d): the player from tick %d\n",
            SlotOf(s, c), simTick, s->lastClosed, c->handTick);
}

/**
 * Round VF: the server did not poll for @p gapNs (kNetPauseMs or more): its own pause, as a hypervisor's on a shared
 * VPS, or a stop. A paused machine receives nothing, so its clients' datagrams of that time are lost and their silence
 * then is the server's, not theirs: each client's last arrival and load move by the gap (no absent rule, no bot, no
 * AUTO and no stall from it; a player silent longer is absent as before). The ticks' schedule resumes where it stopped
 * (the kernel's pacer drops a backlog past a few fields): the earliness' base moves by the gap too, so the inputs that
 * come now are measured against the shifted schedule, and the clients' rate control brings them back to it.
 */
void SrvPaused(PcNetServer* s, uint64_t gapNs)
{
    const uint32_t ms = (uint32_t)(gapNs / 1000000ull);
    int i;
    s->pauses++;
    s->pauseMaxMs = ms > s->pauseMaxMs ? ms : s->pauseMaxMs;
    fprintf(stderr, "[net] server: the server was paused %u ms (no poll meanwhile; tick %d): its players' silence then "
            "is not counted\n", ms, s->lastClosed);
    for (i = 0; i < kNetMaxClients; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (c->used) {
            c->lastInNs += c->lastInNs ? gapNs : 0;
            c->loadMoveNs += c->loadMoveNs ? gapNs : 0;
        }
    }
    if (s->lastClosed >= 0) {
        s->lastCloseNs += gapNs;
    }
}

} // namespace

/** Round OL4: when slot @p c's load counts as stalled (no move for cfg.loadStallMs; 0: never). */
static uint64_t SrvStallAt(const PcNetServer* s, const PcNetServerClient* c)
{
    if (s->cfg.loadStallMs <= 0 || !s->firstLoadedNs) {
        return 0;
    }
    // a slot nobody connected to counts from the first loaded rider (its player's game never reached the server)
    uint64_t from = c->used ? c->loadMoveNs : s->firstLoadedNs;
    from = from > s->firstLoadedNs ? from : s->firstLoadedNs;   // nobody stalls before someone waits for it
    return from + (uint64_t)s->cfg.loadStallMs * 1000000ull;
}

/**
 * Round OL4: the go's time if no slot moves on: the load deadline (cfg.loadWaitMs after the first loaded slot), or the
 * time the last slot not loaded stalls, if sooner (0: no deadline runs).
 */
static uint64_t SrvGoAt(const PcNetServer* s)
{
    uint64_t at = s->goDeadlineNs, last = 0;
    int i, waiting = 0;
    if (!at) {
        return 0;
    }
    for (i = 0; i < s->cfg.numSlots; i++) {
        const PcNetServerClient* c = &s->cl[i];
        if (c->used && (c->loaded || c->ready)) {
            continue;
        }
        uint64_t st = SrvStallAt(s, c);
        if (!st) {
            return at;
        }
        last = st > last ? st : last;
        waiting++;
    }
    return waiting && last < at ? last : at;
}

/**
 * Round H3: every slot's load (kNetMsgLoadState: 0 .. 100, READY, AUTO, none) and the deadline's time left, to each
 * client that is not racing yet (every 250 ms: the loading screens' cards; a late loader's after the start).
 */
void SrvSendLoadState(PcNetServer* s, uint64_t nowNs)
{
    unsigned char buf[64];
    PcNetLoadStateMsg m;
    int i;
    m.numSlots = (uint8_t)s->cfg.numSlots;
    for (i = 0; i < s->cfg.numSlots && i < kNetMaxSlots; i++) {
        const PcNetServerClient* c = &s->cl[i];
        // round OL3: READY on the cards is "loaded" (the waiting is on the loading screen now)
        m.state[i] = (uint8_t)(c->late && !c->started ? kNetLoadAuto : !c->used ? kNetLoadNone
                               : c->loaded || c->ready || c->started ? kNetLoadReady
                               : c->loadPct < 100 ? c->loadPct : 100);
        // round LS: its round trip as the server measures it (every loading card shows its rider's ping)
        double rtt = c->used && c->peer >= 0 ? s->tr.peer[c->peer].rttMs : -1.0;
        m.pingMs[i] = (uint16_t)(rtt >= 0.0 && rtt < kNetNoPing - 1 ? (int)(rtt + 0.5) : kNetNoPing);
    }
    m.deadlineMs = kNetLoadNoDeadline;
    if (s->goDeadlineNs && !s->goNs && !s->started) {
        // round OL3: the countdown is the go's (the slots not loaded at it go AUTO); after the go no one waits on a
        // loading screen (the late ones are AUTO already). Round OL4: the load deadline's, or the stall's once
        // every slot not loaded has been still for kNetLoadQuietMs (the go then comes when the last of them stalls)
        uint64_t at = SrvGoAt(s);
        if (at != s->goDeadlineNs && at > nowNs
            && at - nowNs > (uint64_t)(s->cfg.loadStallMs - kNetLoadQuietMs) * 1000000ull) {
            at = s->goDeadlineNs;   // a load moved within kNetLoadQuietMs: the deadline's countdown, not the stall's
        }
        uint64_t left = at > nowNs ? (at - nowNs) / 1000000ull : 0;
        m.deadlineMs = (uint16_t)(left < kNetLoadNoDeadline ? left : kNetLoadNoDeadline - 1);
    }
    for (i = 0; i < kNetMaxClients; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (c->used && !c->started) {
            PcNetBuf b;
            PcNetClock k = SrvClock(c, nowNs);
            PcNetBufInit(&b, buf, sizeof buf, 0);
            SrvSend(s, c, buf, PcNetWriteLoadState(&b, &k, &m), nowNs);
        }
    }
}

/** Round OL3: sends client @p c the go (resent until it is at its barrier or racing). */
void SrvSendGo(PcNetServer* s, PcNetServerClient* c, uint64_t nowNs)
{
    unsigned char buf[32];
    PcNetBuf b;
    PcNetClock k = SrvClock(c, nowNs);
    PcNetGoMsg m;
    m.goUs = Us(s->goNs);
    m.why = (uint8_t)s->goWhy;
    c->goSentNs = nowNs;
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteGo(&b, &k, &m), nowNs);
}

/**
 * Round R2 (RANKED.md 3.6): a ranked match's no-shows at the go. Every human slot without a player then (none
 * connected, it timed out, or it said goodbye on its loading screen) is logged as a no-show ("slot S: no player at the
 * go"), whatever happens next: the hub leaves those riders out of the rating. With fewer players than
 * cfg.minHumans the race is called off before its go (calledOff; logged): nobody rides, the hub re-queues the others.
 * A slot that is connected but still loading is no no-show: it rides when loaded. Before tick 0: no simulation state.
 * Round R5C: called at the go's decision and again at its time (SrvRankedAtGo: every loading screen shows SYNCING
 * in between, 2.5 s and more), each slot logged once (noShows): a player who quits on SYNCING is a no-show too.
 * @return 1 when the race is called off
 */
static int SrvRankedCallOff(PcNetServer* s)
{
    int i, present = 0;
    if (s->calledOff) {
        return 1;                   // (logged once: the receive pump polls on until the main loop exits)
    }
    for (i = 0; i < s->cfg.numSlots; i++) {
        const PcNetServerClient* c = &s->cl[i];
        if (c->used && !c->absent) {
            present++;
        } else if (!(s->noShows & (1u << i))) {
            s->noShows |= 1u << i;
            fprintf(stderr, "[net] server: slot %d: no player at the go, a no-show (%s)\n", i,
                    !c->used ? "none connected" : "it left its loading screen");
        }
    }
    if (present >= s->cfg.minHumans) {
        return 0;
    }
    fprintf(stderr, "[net] server: %d of %d players at the go; a ranked match needs %d: it is called off\n", present,
            s->cfg.numSlots, s->cfg.minHumans);
    s->calledOff = 1;
    return 1;
}

/**
 * Round R5C (RANKED.md 3.6): a ranked match's check again at the go's time, when the loading screens are left. The go
 * is decided (SrvGoCheck) kGoLeadMs plus the slowest round trip plus the loading screens' SYNCING (cfg.goSyncMs)
 * before that time; a player who quits on its loading screen in between (a goodbye, or gone) is a no-show as one
 * gone before the decision: logged, left out of the rating, and with fewer players than cfg.minHumans the match is
 * called off (the loopback's ranked check found such a quit rated as a leave, the match run with 2 of its 3 humans).
 * A quit after this time is a leave (3.2). Before tick 0: no simulation state.
 */
static void SrvRankedAtGo(PcNetServer* s, uint64_t nowNs)
{
    if (s->cfg.minHumans <= 0 || !s->goNs || nowNs < s->goNs || s->goTimeChecked || s->started) {
        return;
    }
    s->goTimeChecked = 1;
    SrvRankedCallOff(s);
}

/**
 * Round OL3 (SESSION.md section 32): the go. Every human slot loaded, or the go's deadline (cfg.loadWaitMs after the
 * first loaded slot), or the load cap (round N5): every client leaves its loading screen at one server time, kGoLeadMs
 * plus the slowest round trip from now (the GO's way there, a lost one resent), and begins its intro. A slot not
 * loaded then is late: AUTO from tick 0 unless it reaches its barrier by the start; its client leaves its loading
 * screen once loaded and joins late (START's late byte, the catch-up).
 */
void SrvGoCheck(PcNetServer* s, uint64_t nowNs)
{
    enum { kGoLeadMs = 200, kGoLeadMaxMs = 1000, kWaitLogMs = 5000 };
    static const char* const kWhy[] = {"every player is loaded", "the load deadline", "the load cap",
                                       "every load not done has stalled"};
    int i, all = s->cfg.numSlots > 0, stalledAll = s->goDeadlineNs != 0, waiting = 0;
    double rtt = 0.0;
    if (s->started || s->goNs) {
        return;
    }
    for (i = 0; i < s->cfg.numSlots; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (!c->used || !(c->loaded || c->ready)) {
            all = 0;
            waiting++;
            // round OL4: a load that has not moved for cfg.loadStallMs (its percent, or its LOADING at all) stalls
            uint64_t st = SrvStallAt(s, c);
            if (st && nowNs >= st && !c->stalled) {
                c->stalled = 1;
                fprintf(stderr, "[net] server: slot %d: %s for %.1f s: stalled\n", i,
                        c->used ? "no load progress" : "no player", (nowNs - (st - (uint64_t)s->cfg.loadStallMs
                                                                              * 1000000ull)) / 1e9);
            }
            stalledAll = stalledAll && c->stalled;
        } else if (c->peer >= 0 && s->tr.peer[c->peer].rttMs > rtt) {
            rtt = s->tr.peer[c->peer].rttMs;
        }
    }
    if (waiting && s->goDeadlineNs && nowNs - s->waitLogNs >= kWaitLogMs * 1000000ull) {
        // round OL4: who the go waits for, every 5 s (the load times for the slow PC's own log)
        s->waitLogNs = nowNs;
        for (i = 0; i < s->cfg.numSlots; i++) {
            const PcNetServerClient* c = &s->cl[i];
            if (!c->used || !(c->loaded || c->ready)) {
                uint64_t st = SrvStallAt(s, c);
                fprintf(stderr, "[net] server: the go waits for slot %d: %s%d%%, moved %.1f s ago (stalled in %.1f s); "
                        "the deadline in %.1f s\n", i, c->used ? "" : "no player, ", c->loadPct < 0 ? 0 : c->loadPct,
                        c->used ? (nowNs - c->loadMoveNs) / 1e9 : 0.0, st > nowNs ? (st - nowNs) / 1e9 : 0.0,
                        s->goDeadlineNs > nowNs ? (s->goDeadlineNs - nowNs) / 1e9 : 0.0);
            }
        }
    }
    int due = s->goDeadlineNs && nowNs >= s->goDeadlineNs;
    int cap = s->loadCapNs && nowNs >= s->loadCapNs;
    int stall = !all && stalledAll;
    if (!all && !due && !cap && !stall) {
        return;
    }
    if (s->cfg.minHumans > 0 && SrvRankedCallOff(s)) {
        return;                     // round R2: too few players for a ranked match: no go (the caller exits)
    }
    int lead = kGoLeadMs + (int)(rtt + 0.5);
    lead = lead < kGoLeadMaxMs ? lead : kGoLeadMaxMs;
    s->goWhy = all ? kNetGoAll : stall && !due ? kNetGoStall : due ? kNetGoDeadline : kNetGoCap;
    // round LS: the loading screens' SYNCING (every rider READY together for a moment); none at the load cap, where
    // no rider is loaded. Only the go's time moves: the intros, the start and every deadline count from it
    int sync = s->goWhy == kNetGoCap || s->cfg.goSyncMs < 0 ? 0 : s->cfg.goSyncMs;
    s->goSetNs = nowNs;
    s->goNs = nowNs + (uint64_t)(lead + sync) * 1000000ull;
    if (s->loadCapNs && s->goWhy != kNetGoCap) {
        // the load cap (round N5: a race nobody readies) counts again from the go: the riders loaded at it are in
        // their intros now (a cap counted from the open fell during them after a long load: everyone AUTO)
        s->loadCapNs = s->goNs + (uint64_t)s->cfg.loadCapMs * 1000000ull;
    }
    fprintf(stderr, "[net] server: the go (%s): the loading screens are left in %d ms (the slowest round trip %.1f "
            "ms; %d ms of it syncing)\n", kWhy[s->goWhy], lead + sync, rtt, sync);
    for (i = 0; i < s->cfg.numSlots; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (!c->loaded && !c->ready) {
            c->late = 1;
            fprintf(stderr, "[net] server: slot %d: %s at the go: AUTO from tick 0 (it joins when loaded)\n", i,
                    !c->used ? "no player" : c->stalled ? "its load stalled" : "not loaded");
        }
    }
    for (i = 0; i < kNetMaxClients; i++) {
        if (s->cl[i].used && !s->cl[i].spectator) {
            SrvSendGo(s, &s->cl[i], nowNs);
        }
    }
}

void PcNetServerSendJoin(PcNetServer* s, int slot, const PcNetJoinMsg* m, uint64_t nowNs)
{
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetServerClient* c = slot >= 0 && slot < s->cfg.numSlots ? &s->cl[slot] : NULL;
    if (!c || !c->used || c->absent) {
        return;
    }
    PcNetClock k = SrvClock(c, nowNs);
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteJoin(&b, &k, m), nowNs);
}

void PcNetServerJoinEnd(PcNetServer* s, int slot, int tick, uint64_t nowNs)
{
    PcNetServerClient* c = slot >= 0 && slot < s->cfg.numSlots ? &s->cl[slot] : NULL;
    if (!c || !c->joining) {
        return;
    }
    if (tick < 0) {
        c->joining = 0;             // (the caller ends the segment: the regroup)
        return;
    }
    c->joining = 2;
    c->fresh = 0;                   // (it holds the world's state: the same as a client that never left)
    c->joinTick = tick;
    c->frameAck = tick;             // its log starts after the snapshot's tick (PcNetClientJoinAt)
    c->sentTo = tick;
    c->ackNs = nowNs;
    fprintf(stderr, "[net] server: slot %d restored the snapshot of race tick %d (%.1f s after its connect): its "
            "frames from tick %d (the server at %d)\n", slot, tick, (nowNs - c->joinNs) / 1e9, tick + 1,
            s->lastClosed);
    SrvBulk(s, c, nowNs);
}

void PcNetServerPoll(PcNetServer* s, uint64_t nowNs)
{
    unsigned char msg[kNetMaxPacket];
    PlatNetAddr from;
    int peer, n, i;
    if (s->pollNs && nowNs >= s->pollNs + (uint64_t)kNetPauseMs * 1000000ull) {
        SrvPaused(s, nowNs - s->pollNs);    // round VF: before the silence below is judged
    }
    s->pollNs = nowNs > s->pollNs ? nowNs : s->pollNs;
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
            c = ClientOfPeer(s, PcNetPeerFind(&s->tr, &from, 0));
            if (c && ((int32_t)(k.sendUs - c->echoUs) > 0 || !c->echoAtNs)) {
                c->echoUs = k.sendUs;       // a loading client's keep-alive: a clock sample for its start
                c->echoAtNs = nowNs;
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
            fprintf(stderr, "[net] server: slot %d is back%s\n", SlotOf(s, c),
                    c->autoMode ? " (the bot drives until the handover)" : "");
        }
        if ((int32_t)(k.sendUs - c->echoUs) > 0 || !c->echoAtNs) {
            c->echoUs = k.sendUs;
            c->echoAtNs = nowNs;
        }
        if (type == kNetMsgReady) {
            int heat = 1;
            PcNetReadReady(&b, &heat);
            if (heat > c->readyHeat) {
                c->readyHeat = heat;        // round OL1a: a later heat's barrier (0: a keep-alive between heats)
                if (heat > 1) {
                    fprintf(stderr, "[net] server: slot %d is at heat %d's barrier\n", SlotOf(s, c), heat);
                }
            }
            if (heat > 1 && heat < s->heat && c->autoMode && nowNs - c->lastStartNs > 50000000ull) {
                SrvSendStart(s, c, heat, nowNs);    // round HEATBODY: a catch-up at an earlier heat's barrier
            }
            if (heat > 1 || (heat == 0 && s->started)) {
                continue;
            }
            c->ready = 1;
            if (!s->started && s->cfg.loadWaitMs > 0 && !s->loadDeadlineNs && !c->spectator) {
                s->loadDeadlineNs = nowNs + (uint64_t)s->cfg.loadWaitMs * 1000000ull;   // round H3: the first ready
                fprintf(stderr, "[net] server: slot %d is ready first: the others have %d ms\n", SlotOf(s, c),
                        s->cfg.loadWaitMs);
            }
            if (!s->started) {
                SrvSendAccept(s, c, nowNs, 1);  // the keep-alive (and a clock sample) while the others load
            }
        } else if (type == kNetMsgInput) {
            static PcNetInputMsg m;
            if (PcNetReadInput(&b, &m)) {
                c->started = 1;
                if (m.frameAck > c->frameAck && m.frameAck <= s->lastClosed) {
                    c->frameAck = m.frameAck;
                    c->ackNs = nowNs;
                    if (c->frameAck < s->lastClosed - kNetMaxRun) {
                        SrvBulk(s, c, nowNs);   // keep a catching-up client's pipe full
                    }
                }
                for (i = 0; i < m.count && !c->spectator; i++) {
                    SrvInput(s, c, m.firstTick + i, &m.pad[i], nowNs);
                }
            }
        } else if (type == kNetMsgCaughtUp) {
            int32_t t;
            if (PcNetReadCaughtUp(&b, &t)) {
                SrvCaughtUp(s, c, t);
            }
        } else if (type == kNetMsgLoading) {
            int pct;
            if (PcNetReadLoading(&b, &pct)) {
                if (!c->loadPct && pct && !c->ready) {
                    fprintf(stderr, "[net] server: slot %d reports its load (%d%%)\n", SlotOf(s, c), pct);
                }
                if (pct != c->loadPct) {
                    c->loadMoveNs = nowNs;  // round OL4: its load moved (a new percent: the game's load bar)
                    if (c->stalled && !c->loaded && !s->goNs) {
                        c->stalled = 0;
                        fprintf(stderr, "[net] server: slot %d loads again (%d%%)\n", SlotOf(s, c), pct);
                    }
                }
                if (pct == kNetLoadReady && !c->loaded && !c->spectator) {
                    c->loaded = 1;          // round OL3: loaded: on its loading screen until the go
                    if (!s->firstLoadedNs) {
                        s->firstLoadedNs = nowNs;
                    }
                    // round OL4: each slot's load time (from its connect; the race module's load begins then)
                    fprintf(stderr, "[net] server: slot %d is loaded%s: %.1f s after its connect, %.1f s after the "
                            "first loaded\n", SlotOf(s, c), s->goNs || s->started ? " (after the go)" : "",
                            (nowNs - c->connectNs) / 1e9, (nowNs - s->firstLoadedNs) / 1e9);
                    if (!s->started && !s->goNs && s->cfg.loadWaitMs > 0 && !s->goDeadlineNs) {
                        s->goDeadlineNs = nowNs + (uint64_t)s->cfg.loadWaitMs * 1000000ull;
                        fprintf(stderr, "[net] server: slot %d is loaded first: the others have %d ms to load, "
                                "less if a load stalls (%d ms without progress)\n", SlotOf(s, c), s->cfg.loadWaitMs,
                                s->cfg.loadStallMs);
                    }
                }
                c->loadPct = pct;           // round H3: the loading screens' cards (kNetMsgLoadState)
            }
        } else if (type == kNetMsgDesync) {
            static PcNetDesyncMsg m;
            if (PcNetReadDesync(&b, &m)) {
                SrvDesync(s, c, &m, nowNs);
            }
        } else if (type == kNetMsgCareer) {
            PcNetCareerMsg m;
            if (PcNetReadCareer(&b, &m) && !c->spectator && s->careerN < 16) {
                s->careerSlot[s->careerN] = (uint8_t)SlotOf(s, c);   // round K2: an online career's command
                s->careerIn[s->careerN++] = m;
            }
        } else if (type == kNetMsgJoin) {
            static PcNetJoinMsg m;
            if (PcNetReadJoin(&b, &m) && !c->spectator && SlotOf(s, c) < kNetMaxSlots && s->joinIn) {
                s->joinIn(s, SlotOf(s, c), &m, nowNs);  // round K12b: relayed, or the server's own (snapjoin.cpp)
            }
        } else if (type == kNetMsgEndReq) {
            if (s->endReqSlot < 0 && !c->spectator) {
                s->endReqSlot = SlotOf(s, c);   // round OL1a: the caller checks it is the private lobby's host
            }
        } else if (type == kNetMsgRestartReq) {
            int stage;
            if (PcNetReadRestartReq(&b, &stage) && !c->spectator && stage > 0 && SlotOf(s, c) < kNetMaxSlots) {
                s->restartReq[SlotOf(s, c)] = stage;    // round SR1: the caller grants it (netgame ServerRestart)
            }
        } else if (type == kNetMsgWatch) {
            int r;
            if (PcNetReadWatch(&b, &r) && c->spectator && r != c->watching) {
                c->watching = r;            // round SV1: the rider this spectator shows (presentation only)
                s->watchersDirty = 1;
                fprintf(stderr, "[net] server: spectator %d watches rider %d\n", SlotOf(s, c) - kNetMaxSlots, r);
            }
        } else if (type == kNetMsgBye) {
            if (c->spectator) {
                SrvSpectatorGone(s, c, "its goodbye");     // round SV1 (was: held, absent, to the end)
                continue;
            }
            fprintf(stderr, "[net] server: slot %d said goodbye\n", SlotOf(s, c));
            c->absent = 1;
            AbsentTakes(s, c, "a goodbye");
        }
    }
    for (i = 0; i < kNetMaxClients; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (!c->used) {
            continue;
        }
        if (s->started && c->ready && !c->started && nowNs - c->lastStartNs > 50000000ull) {
            SrvSendStart(s, c, s->heat, nowNs);
        } else if (s->started && s->heat > 1 && c->readyHeat >= s->heat && !c->heatGo
                   && nowNs - c->lastStartNs > 50000000ull) {
            SrvSendStart(s, c, s->heat, nowNs);     // round OL1a: a later heat's start, until its first inputs come
        }
        if (c->spectator && s->started && nowNs - c->lastInNs > (uint64_t)kNetSpectatorGoneMs * 1000000ull) {
            SrvSpectatorGone(s, c, "silent");      // round SV1: mid-race (before the start: the 30 s below)
            continue;
        }
        if (s->started && !c->absent && !c->spectator && nowNs - c->lastInNs > (uint64_t)kNetAbsentMs * 1000000ull) {
            c->absent = 1;
            fprintf(stderr, "[net] server: slot %d is absent (silent %d ms)\n", i, kNetAbsentMs);
            AbsentTakes(s, c, "absent");
        }
        // (the fast resends for a second from the go's decision: round LS's sync holds the go's time 2.5 s ahead)
        if (s->goNs && !c->spectator && !c->ready && !c->started
            && (!c->goSentNs
                || nowNs - c->goSentNs > (nowNs < s->goSetNs + 1000000000ull ? 50000000ull : 250000000ull))) {
            SrvSendGo(s, c, nowNs);         // round OL3: until it is at its barrier (a late loader's too)
        }
        if (!s->started && nowNs - c->lastInNs > 30000000000ull) {
            // loading clients send keep-alives (pc/net/netgame.cpp's pump): 30 s of silence is a lost client
            fprintf(stderr, "[net] server: slot %d timed out before the start\n", i);
            PcNetPeerDrop(&s->tr, c->peer);
            c->used = 0;
            s->watchersDirty |= c->spectator;   // round SV1
        }
    }
    SrvGoCheck(s, nowNs);
    SrvRankedAtGo(s, nowNs);            // round R5C: a quit on SYNCING is a no-show too
    SrvWatchers(s, nowNs);              // round SV1: each rider's spectators (the riders' HUD eye count)
    if (nowNs - s->loadSentNs >= 250000000ull) {
        s->loadSentNs = nowNs;
        SrvSendLoadState(s, nowNs);
    }
    for (i = 0; i < kNetMaxPeers && s->tr.secMode; i++) {
        // round N3A: a handshake that never became a client (refused, or gone) frees its peer after 5 s of silence
        if (s->tr.peer[i].used && !ClientOfPeer(s, i) && nowNs - s->tr.peer[i].lastInNs > 5000000000ull) {
            PcNetPeerDrop(&s->tr, i);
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

int PcNetServerGoReady(const PcNetServer* s)
{
    int i, n = 0;
    if (!s->goNs) {
        return 0;
    }
    for (i = 0; i < s->cfg.numSlots; i++) {
        const PcNetServerClient* c = &s->cl[i];
        if (c->late) {
            continue;               // AUTO at the go: the bot's from tick 0 unless it is at its barrier by then
        }
        if (!c->used || !c->ready) {
            return 0;
        }
        n++;
    }
    return n > 0;
}

int PcNetServerHeatReady(const PcNetServer* s, int heat)
{
    int i;
    for (i = 0; i < s->cfg.numSlots; i++) {
        const PcNetServerClient* c = &s->cl[i];
        if (c->used && !c->absent && !c->autoMode && c->readyHeat < heat) {
            return 0;
        }
    }
    return 1;
}

void PcNetServerHeatStart(PcNetServer* s, int heat, int firstTick, uint64_t startNs)
{
    int i;
    s->heat = heat;
    s->heatFirst = firstTick;
    s->startNs = startNs;
    s->heats[heat & 255].startNs = startNs;
    s->heats[heat & 255].first = firstTick;
    s->lastCloseNs = startNs - s->periodNs;    // the earliness' base: the gap's last tick as if closed just before
    for (i = 0; i < kNetMaxClients; i++) {
        s->cl[i].lastStartNs = 0;   // the next poll sends it
        s->cl[i].heatGo = 0;
        // round HS2: the lead report starts again with the heat's inputs: the last heat's end (watched from
        // confirmed ticks past the local finish) left late ones in the window, and the client's +20% catch-up ran
        // through the next heat's countdown (its first 100 ticks or so)
        s->cl[i].earlyN = s->cl[i].earlyPos = 0;
    }
}

void PcNetServerBye(PcNetServer* s, int reason)
{
    unsigned char buf[64];
    int i, r;
    uint64_t now = PlatNetNowNs();
    for (r = 0; r < 3; r++) {
        for (i = 0; i < kNetMaxClients; i++) {
            if (s->cl[i].used) {
                PcNetBuf b;
                PcNetClock k = SrvClock(&s->cl[i], now);
                PcNetBufInit(&b, buf, sizeof buf, 0);
                SrvSend(s, &s->cl[i], buf, PcNetWriteBye(&b, &k, reason), now);
            }
        }
    }
    PcNetFlush(&s->tr, ~0ull);
}

void PcNetServerEndRepeat(PcNetServer* s, int reason)
{
    static const unsigned int kAtMs[] = {0, 100, 250, 450};    // from the first; the exit follows the last
    unsigned char buf[64];
    const uint64_t t0 = PlatNetNowNs();
    int i, r, n = 0;
    for (i = 0; i < kNetMaxClients; i++) {
        n += s->cl[i].used;
    }
    if (!n) {
        return;                     // nobody to tell (a refused descriptor, a load nobody joined)
    }
    for (r = 0; r < (int)(sizeof kAtMs / sizeof kAtMs[0]); r++) {
        uint64_t now = PlatNetNowNs();
        while (now < t0 + kAtMs[r] * 1000000ull) {
            PlatNetSleepUs(2000);
            now = PlatNetNowNs();
            PcNetServerPoll(s, now);    // the acknowledgements (fewer frames to send again), a client's goodbye
        }
        for (i = 0; i < kNetMaxClients; i++) {
            PcNetServerClient* c = &s->cl[i];
            if (c->used) {
                PcNetBuf b;
                PcNetClock k = SrvClock(c, now);
                if (c->started && c->frameAck < s->lastClosed) {
                    SrvSendFrames(s, c, now);   // the frames it has not acknowledged, to the last closed tick
                }
                PcNetBufInit(&b, buf, sizeof buf, 0);
                SrvSend(s, c, buf, PcNetWriteBye(&b, &k, reason), now);
            }
        }
        PcNetFlush(&s->tr, ~0ull);
    }
    fprintf(stderr, "[net] server: the end said %d times over %u ms (the frames not acknowledged and a goodbye%s to "
            "each of %d clients)\n", r, (unsigned int)((PlatNetNowNs() - t0) / 1000000ull),
            reason == kNetByeHostEnd ? ", the host's end" : "", n);
}

int PcNetServerLoadDue(const PcNetServer* s, uint64_t nowNs)
{
    return (s->loadDeadlineNs && nowNs >= s->loadDeadlineNs) || (s->loadCapNs && nowNs >= s->loadCapNs);
}

int PcNetServerPresent(const PcNetServer* s)
{
    int i, n = 0;
    for (i = 0; i < s->cfg.numSlots; i++) {
        n += s->cl[i].used && !s->cl[i].absent;
    }
    return n;
}

void PcNetServerStart(PcNetServer* s, uint64_t startNs, uint32_t periodNs)
{
    int i;
    s->started = 1;
    s->startNs = startNs;
    s->periodNs = periodNs;
    for (i = 0; i < kNetMaxClients; i++) {
        s->cl[i].lastStartNs = 0;   // the next poll sends it
    }
    for (i = 0; i < s->cfg.numSlots; i++) {
        PcNetServerClient* c = &s->cl[i];
        if (!c->ready) {
            // round H3: the load deadline: the bot rides the slot from tick 0; a loading client gets START with
            // late set once it is ready and catches up as a rejoin does; a slot with no client yet may still join
            c->late = 1;
            BotTakes(s, c, c->used ? "not loaded at the deadline" : "no player at the deadline");
        } else if (c->late) {
            c->late = 0;            // round OL3: AUTO at the go, yet at its barrier by the start: it rides from tick 0
            fprintf(stderr, "[net] server: slot %d: late at the go, at its barrier by the start: it rides from tick "
                    "0\n", i);
        }
    }
}

void PcNetServerClose(PcNetServer* s, int tick, uint64_t nowNs, PcNetPad* out, int neutral)
{
    PcNetFrameRec* f;
    int i, j;
    PcNetServerPoll(s, nowNs);
    i = TrimShift(s->logKeep, s->logBase, tick);
    if (i > 0) {                    // round K2: a world segment keeps its window
        Drop((void**)&s->log, NULL, &s->logCap, i, sizeof *s->log);
        s->logBase += i;
        TrimLog("server", s->logBase, s->logCap, (size_t)s->logCap * sizeof *s->log);
    }
    if (!Grow((void**)&s->log, &s->logCap, tick - s->logBase, sizeof *s->log)) {
        fprintf(stderr, "[net] server: out of memory for the input log at tick %d\n", tick);
        exit(4);
    }
    f = &s->log[tick - s->logBase];
    memset(f, 0, sizeof *f);
    f->tick = tick;
    for (i = 0; i < s->cfg.numSlots; i++) {
        PcNetServerClient* c = &s->cl[i];
        PcNetPad p;
        if (c->autoMode && c->handTick >= 0 && tick >= c->handTick) {
            fprintf(stderr, "[net] server: slot %d: the player from tick %d (the bot drove %d ticks from %d)\n", i,
                    tick, tick - c->autoFrom, c->autoFrom);
            c->autoMode = 0;
            c->ctrlFrom = c->handTick;
            c->handTick = -1;
            c->handovers++;
            c->earlyN = c->earlyPos = 0;
            c->pendingPress = 0;
        }
        if (c->used && c->inTick[R(tick)] == tick && (!c->autoMode || (c->absent && tick <= c->ownUntil))) {
            p = c->in[R(tick)];
            c->last = p;
        } else if (c->autoMode) {
            p = c->last;                // the bot's (a server without one repeats the last input)
            if (s->bot && !neutral) {
                s->bot(i, tick, &p);
            }
            c->last = p;
            f->flags[i] |= kNetSlotAuto | (c->absent || !c->used ? kNetSlotAbsent : 0);   // (DR1: !used: nobody came)
            c->botTicks++;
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
    if (s->restartMark >= 0 && s->restartMark < s->cfg.numSlots) {
        f->flags[s->restartMark] |= (uint8_t)s->restartFlag;    // round SR1: the granted restart, in the log too
        s->restartMark = -1;
    }
    s->lastClosed = tick;
    s->lastCloseNs = nowNs;
    for (i = 0; i < kNetMaxClients; i++) {
        if (s->cl[i].used && (s->cl[i].started || s->cl[i].ready)) {
            SrvSendFrames(s, &s->cl[i], nowNs);
        }
    }
}

void PcNetServerResend(PcNetServer* s, uint64_t nowNs)
{
    int i;
    PcNetServerPoll(s, nowNs);
    for (i = 0; i < kNetMaxClients; i++) {
        PcNetServerClient* c = &s->cl[i];
        // round CTMDROP1: a held career's server speaks to those with nothing to get too: silence is a lost link
        if (c->used && c->started && nowNs - c->lastResendNs
                >= (c->frameAck < s->lastClosed ? s->periodNs : (uint64_t)kNetHeldSayMs * 1000000ull)
            && (c->frameAck < s->lastClosed || s->cfg.career)) {
            c->lastResendNs = nowNs;
            SrvSendFrames(s, c, nowNs);
        }
    }
}

void PcNetServerHash(PcNetServer* s, int tick, uint64_t hash, const uint32_t* groups, int n)
{
    int h = tick / kNetHashEvery;
    const int sh = TrimShiftH(s->logKeep, s->hashBase, h);
    if (sh > 0) {                   // round K2: a world segment keeps its window's hashes
        int gc = s->grpCap;
        Drop((void**)&s->hashLog, &s->hashHave, &s->hashCap, sh, sizeof *s->hashLog);
        if (s->grpLog) {
            Drop((void**)&s->grpLog, NULL, &gc, sh, kNetMaxGroups * sizeof *s->grpLog);
            s->grpCap = gc;
        }
        s->hashBase += sh;
    }
    h -= s->hashBase;
    s->hashTick[1] = s->hashTick[0];
    s->hash[1] = s->hash[0];
    s->hashTick[0] = tick;
    s->hash[0] = hash;
    if (tick % kNetHashEvery == 0 && h >= 0 && Grow2((void**)&s->hashLog, (void**)&s->hashHave, &s->hashCap, h,
                                                     sizeof *s->hashLog)) {
        s->hashLog[h] = hash;
        s->hashHave[h] = 1;
    }
    if (groups && n > 0 && tick % kNetHashEvery == 0 && h >= 0
        && Grow((void**)&s->grpLog, &s->grpCap, h, kNetMaxGroups * sizeof *s->grpLog)) {
        s->numGroups = n < kNetMaxGroups ? n : kNetMaxGroups;
        memcpy(s->grpLog + (size_t)h * kNetMaxGroups, groups, (size_t)s->numGroups * sizeof *groups);
    }
}

void PcNetServerEnd(PcNetServer* s, int tick)
{
    s->endTick = tick;
}

void PcNetServerLogKeep(PcNetServer* s, int ticks)
{
    s->logKeep = ticks > 0 ? ticks : 0;
}

void PcNetClientLogKeep(PcNetClient* c, int ticks)
{
    c->logKeep = ticks > 0 ? ticks : 0;
}

const PcNetFrameRec* PcNetServerFrame(const PcNetServer* s, int t)
{
    return t >= s->logBase && t >= 0 && t <= s->lastClosed ? &s->log[t - s->logBase] : NULL;
}

void PcNetServerShutdown(PcNetServer* s)
{
    unsigned char buf[64];
    int i, r;
    uint64_t now = PlatNetNowNs();
    for (r = 0; r < 3; r++) {
        for (i = 0; i < kNetMaxClients; i++) {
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
    free(s->log);
    free(s->hashLog);
    free(s->hashHave);
    free(s->grpLog);
    s->log = NULL;
    s->hashLog = NULL;
    s->hashHave = NULL;
}

void PcNetServerReport(const PcNetServer* s, char* buf, int cap)
{
    int i, n = 0;
    buf[0] = 0;
    for (i = 0; i < kNetMaxClients && n < cap; i++) {
        const PcNetServerClient* c = &s->cl[i];
        int16_t mean, spread;
        if (i >= s->cfg.numSlots && !c->used) {
            continue;
        }
        LeadReport(c, &mean, &spread);
        n += snprintf(buf + n, (size_t)(cap - n), "%s%s %d: inputs %u, late %u, missing %u, carried %u, ahead %u, "
                      "dup %u, rtt %.1f ms, loss out %.1f%%, lead %.2f +%.2f ticks, bot %u ticks, rejoins %u, "
                      "handovers %u, desyncs %d", i ? "; " : "", c->spectator ? "spectator" : "slot",
                      c->spectator ? i - kNetMaxSlots : i, c->nInputs, c->nLate, c->nMissing, c->nCarried, c->nAhead,
                      c->nDup, c->used ? s->tr.peer[c->peer].rttMs : -1.0,
                      c->used ? 100.0 * PcNetPeerLoss(&s->tr, c->peer) : 0, mean / 256.0,
                      spread == 0x7FFF ? 0.0 : spread / 256.0, c->botTicks, c->rejoins, c->handovers, c->desyncs);
    }
    if (n < cap) {
        char sec[640];
        PcSecStatsLine(&s->tr.secSt, sec, sizeof sec);
        snprintf(buf + n, (size_t)(cap - n), "; %s: %s; bytes %u plain, %u on the wire; the server's pauses %u "
                 "(the longest %u ms)", s->tr.secMode ? "secure" : "plain (no key)", s->tr.secMode ? sec : "no tokens",
                 s->tr.plainBytes, s->tr.wireBytes, s->pauses, s->pauseMaxMs);
    }
}

// ==== the client ====================================================================================================

namespace {

/** Round N8: the accepts a descriptor of @p len bytes takes (kNetDescPart each; one for an empty one). */
int DescParts(int len)
{
    return len > 0 ? (len + kNetDescPart - 1) / kNetDescPart : 1;
}

/**
 * Round N8 (protocol 7): keeps accept part @p m of client @p c's connect (its fields, and its bytes of the descriptor
 * in c->acc.desc). A part of another length starts the descriptor again.
 * @return 1 once c->acc holds every part
 */
int CliTakeAcceptPart(PcNetClient* c, const PcNetAcceptMsg* m)
{
    if (c->descParts && c->acc.descLen != m->descLen) {
        c->descParts = 0;
    }
    c->acc.nonce = m->nonce;
    c->acc.raceId = m->raceId;
    c->acc.slot = m->slot;
    c->acc.numSlots = m->numSlots;
    c->acc.started = m->started;
    c->acc.token = m->token;
    c->acc.serverTick = m->serverTick;
    memcpy(c->acc.slotRider, m->slotRider, sizeof c->acc.slotRider);
    c->acc.descLen = m->descLen;
    c->acc.partOffset = 0;
    c->acc.partLen = m->descLen;
    memcpy(c->acc.desc + m->partOffset, m->desc + m->partOffset, m->partLen);
    c->acc.desc[m->descLen] = 0;
    c->descParts |= 1u << (m->partOffset / kNetDescPart);
    return c->descParts == (1u << DescParts(m->descLen)) - 1u;
}

} // namespace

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
    c->sentAt = -1;
    c->hashGood = -1;
    c->serverTick = -1;
    c->endTick = -1;
    c->heat = 1;
    c->byeReason = -1;
    c->silentMs = kNetSilentMs;
    c->lockFrom = -1;
    c->watchFrom = -1;
    c->watching = -1;               // round SV1: no rider shown yet
    c->watchSent = -2;
    c->rate = 1.0;
    c->rttMs = -1.0;
    c->earlySpread = 0x7FFF;
    c->st.firstBadHashTick = -1;
    c->ctrl = kNetCtrlPlayer;
    c->ctrlFrom = 0;
    c->lostAt = -1;
    c->loadPct = -1;
    c->capFixed = kNetCapAdaptive;      // round N1C: the adaptive cap (docs/online/SESSION.md 8.6)
    c->cap = kNetPredictCap;
    c->holdDepth = 22;
    for (i = 0; i < kNetRing; i++) {
        c->localTick[i] = c->usedTick[i] = c->localHashTick[i] = -1;
    }
    for (i = 0; i < 16; i++) {
        c->grpTick[i] = -1;
    }
    fprintf(stderr, "[net] client: connecting to %s\n", PlatNetAddrStr(&srv, a));
    return 0;
}

int PcNetClientSecure(PcNetClient* c, const uint8_t* tok)
{
    PcSecToken t;
    uint64_t now = PcSecUnixNow();
    if (PcSecTokenParse(tok, &t) < 0 || PcNetTransportSecureClient(&c->tr, tok) < 0) {
        return -1;
    }
    fprintf(stderr, "[net] client: connect token for race %llu, %s %d, expires in %lld s\n",
            (unsigned long long)t.raceId, t.slot == 0xFF ? "spectator" : "slot", t.slot == 0xFF ? 0 : t.slot,
            (long long)t.expiry - (long long)now);
    PcSecWipe(&t, sizeof t);
    return 0;
}

const char* PcNetClientFailText(const PcNetClient* c, char* buf, int cap)
{
    static const char* const kDeny[] = {"", "the connect token expired", "the connect token is for another server",
                                        "the connect token is for another event",
                                        "the token's slot is not in this event", "the server is full"};
    if (c->denied) {
        snprintf(buf, (size_t)cap, "refused: %s", c->denied < 6 ? kDeny[c->denied] : "the token");
    } else if (c->rejectReason == kNetRejectBuild) {
        snprintf(buf, (size_t)cap, "refused: the server runs another build of the game (server %08x, this one %08x)",
                 c->rej.buildId, c->buildId);
    } else if (c->rejectReason == kNetRejectData) {
        snprintf(buf, (size_t)cap, "refused: the server's game data differs from this disc's (server %08x, this one "
                 "%08x)", c->rej.dataHash, c->dataHash);
    } else if (c->rejectReason == kNetRejectTables) {
        snprintf(buf, (size_t)cap, "refused: this game's tables (the character profiles and rules every online "
                 "event starts from) differ from the server's (server %08x, this one %08x)", c->rej.tablesHash,
                 c->tablesHash);
    } else if (c->rejectReason == kNetRejectVersion) {
        snprintf(buf, (size_t)cap, "refused: another online protocol version");
    } else if (c->rejectReason) {
        snprintf(buf, (size_t)cap, "refused: %s", c->rejectReason == kNetRejectFull ? "the event is full"
                 : c->rejectReason == kNetRejectStarted ? "the event has started" : "no slot for this player");
    } else {
        snprintf(buf, (size_t)cap, "no answer from the server%s", c->tr.secMode ? " (the token's server?)" : "");
    }
    return buf;
}

void PcNetClientResume(PcNetClient* c, int slot, uint32_t token)
{
    c->wantSlot = slot;
    c->token = token;
}

void PcNetClientSpectate(PcNetClient* c)
{
    c->spectate = 1;
}

void PcNetClientSetWatching(PcNetClient* c, int rider)
{
    c->watching = rider >= 0 && rider < kNetRiders ? rider : -1;
}

int PcNetClientWatchers(const PcNetClient* c, int rider)
{
    return c->watchersHeard && rider >= 0 && rider < kNetRiders ? c->watchers[rider] : 0;
}

namespace {

/** The client's clock block. */
PcNetClock CliClock(uint64_t nowNs)
{
    PcNetClock k;
    k.sendUs = Us(nowNs);
    k.echoUs = 0;
    k.holdUs = 0;
    return k;
}

/** A clock sample from a server packet: the round trip and the offset; the fastest of the last 16 is kept. */
void CliClockSample(PcNetClient* c, const PcNetClock* k, uint64_t nowNs)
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
void CliSend(PcNetClient* c, const unsigned char* msg, int n, uint64_t nowNs)
{
    if (n > 0) {
        PcNetSend(&c->tr, c->peer, msg, n, nowNs);
        c->lastSendNs = nowNs;
    }
}

/** The own slot's index in the frames, or -1 (a spectator). */
int Own(const PcNetClient* c)
{
    return c->acc.slot < c->acc.numSlots ? c->acc.slot : -1;
}

/** Frame @p t if held, else null. */
const PcNetFrameRec* Held(const PcNetClient* c, int t)
{
    return t >= c->logBase && t >= 0 && t - c->logBase < c->logCap && c->have[t - c->logBase] ? &c->log[t - c->logBase]
                                                                                                : NULL;
}

/** The bot drives the own slot from tick @p t on (seen in a frame, or a desync): catch up, then the handover. */
void CliLost(PcNetClient* c, int t, uint64_t nowNs, const char* why)
{
    if (c->ctrl == kNetCtrlWatch) {
        return;
    }
    c->ctrl = kNetCtrlCatchUp;
    c->ctrlFrom = kNever;
    c->lostAt = t;
    c->caughtUp = 0;
    c->catchUpNs = nowNs;
    c->catchUpFrom = c->simTick;
    fprintf(stderr, "[net] client: %s: the server's bot drives our rider from tick %d (we are at %d)\n", why, t,
            c->simTick);
}

/** Takes a frame packet: new frames (checked against what was used), the hashes, the lead report, ctrlFrom. */
void CliFrames(PcNetClient* c, const PcNetFrameMsg* m, uint64_t nowNs)
{
    int i, s, j, own = Own(c);
    if (m->numSlots != c->acc.numSlots) {
        return;
    }
    if (m->inputAck > c->inputAck) {
        c->inputAck = m->inputAck;
    }
    if (m->serverTick > c->serverTick) {
        c->serverTick = m->serverTick;
        c->serverTickNs = nowNs;
        c->earlyMean = m->earlyMean;
        c->earlySpread = m->earlySpread;
    }
    if (m->endFlag && c->endTick < 0) {
        c->endTick = m->serverTick;
    }
    if (m->endTick >= 0 && (c->endTick < 0 || m->endTick < c->endTick)) {
        c->endTick = m->endTick;    // round OL1a: the host's end, ahead of its tick (the client holds past it)
    }
    for (i = 0; i < m->numHashes; i++) {
        int t = m->hashTick[i], h = t / kNetHashEvery - c->hashBase;
        if (t >= 0 && h >= 0 && t % kNetHashEvery == 0 && Grow2((void**)&c->srvHash, (void**)&c->srvHashSt, &c->srvHashCap, h,
                                                      sizeof *c->srvHash) && !c->srvHashSt[h]) {
            c->srvHash[h] = m->hash[i];
            c->srvHashSt[h] = 1;
        }
    }
    if (m->ctrlFrom == kNetCtrlSpectate && c->ctrl != kNetCtrlWatch) {
        c->ctrl = kNetCtrlWatch;
        c->ctrlFrom = kNever;
        fprintf(stderr, "[net] client: the server makes us watch the rest of the race\n");
    } else if (c->ctrl == kNetCtrlCatchUp && c->caughtUp && m->ctrlFrom >= 0 && m->ctrlFrom > c->lostAt) {
        c->ctrl = kNetCtrlPlayer;
        c->ctrlFrom = m->ctrlFrom;
        c->caughtUp = 0;
        c->st.handovers++;
        fprintf(stderr, "[net] client: the handover: our input drives our rider again from tick %d (we are at %d)\n",
                c->ctrlFrom, c->simTick);
    }
    for (i = 0; i < m->count; i++) {
        const PcNetFrameRec* f = &m->frame[i];
        int t = f->tick, r = R(t);
        if (t < 0 || Held(c, t)) {
            continue;
        }
        if (t < c->logBase) {
            continue;               // (round K2: before a trimmed world segment's window)
        }
        Grow2((void**)&c->log, (void**)&c->have, &c->logCap, t - c->logBase, sizeof *c->log);
        c->log[t - c->logBase] = *f;
        c->have[t - c->logBase] = 1;
        c->recvNs[r] = nowNs;       // round NC: its receipt (the depth's receipt-to-use part)
        if (own >= 0 && (f->flags[own] & kNetSlotLate)) {
            c->st.lateOwn++;
        }
        if (own >= 0 && (f->flags[own] & kNetSlotCarried)) {
            c->st.carriedOwn++;
        }
        if (own >= 0 && c->ctrl == kNetCtrlPlayer && t >= c->ctrlFrom && (f->flags[own] & kNetSlotAuto)) {
            CliLost(c, t, nowNs, "the frames say so");
        }
        if (c->usedTick[r] == t) {
            int differ = 0;
            for (s = 0; s < m->numSlots; s++) {
                if ((c->usedMask[r] & (1u << s)) && (!PadEq(&c->used[r][s], &f->pad[s]) || (c->autoMatters
                    && (((c->usedAuto[r] >> s & 1u) != 0) != ((f->flags[s] & kNetSlotAuto) != 0)
                        || (c->autoMatters > 1 && ((c->usedAuto[r] >> (kNetAwayShift + s) & 1u) != 0)
                            != ((f->flags[s] & kNetSlotAbsent) != 0)))))) {
                    differ = 1;
                    c->st.misSlot[s]++;     // round NC: whose input it was
                }
            }
            if (differ) {
                if (c->pendingRollback < 0 || t < c->pendingRollback) {
                    c->pendingRollback = t;
                }
                c->st.mispredicted++;
            }
        }
    }
    for (j = c->confirmed + 1; Held(c, j); j++) {
        c->confirmed = j;
    }
    // round K2: a world segment keeps its window; round LODGE1: behind the tick it has reached, not behind what came (a
    // catch-up of minutes has every frame long before it runs them)
    j = TrimShift(c->logKeep, c->logBase, c->confirmed < c->simTick ? c->confirmed : c->simTick);
    if (j > 0) {
        Drop((void**)&c->log, &c->have, &c->logCap, j, sizeof *c->log);
        c->logBase += j;
        TrimLog("client", c->logBase, c->logCap, (size_t)c->logCap * (sizeof *c->log + 1));
    }
    j = TrimShiftH(c->logKeep, c->hashBase, c->hashNext);
    if (j > 0) {
        Drop((void**)&c->srvHash, &c->srvHashSt, &c->srvHashCap, j, sizeof *c->srvHash);
        c->hashBase += j;
    }
}

/** Sends an input packet: the inputs the server lacks from the own control's first tick, or none (an ack). */
void CliSendInputs(PcNetClient* c, int tick, uint64_t nowNs)
{
    static PcNetInputMsg m;
    unsigned char out[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = CliClock(nowNs);
    int t, from = c->inputAck + 1;
    m.frameAck = c->confirmed;
    m.simTick = tick;
    m.count = 0;
    if (from < tick - kNetMaxAhead) {
        from = tick - kNetMaxAhead;
    }
    if (from < c->ctrlFrom) {
        from = c->ctrlFrom;
    }
    if (from > tick) {
        from = tick;                // always this tick's, even when late (the server carries a lost press edge, R5)
    }
    if (from < 0) {
        from = 0;
    }
    m.firstTick = from;
    if (c->ctrl == kNetCtrlPlayer && tick >= c->ctrlFrom) {
        while (m.firstTick <= tick && c->localTick[R(m.firstTick)] != m.firstTick) {
            m.firstTick++;          // before the first local input (or lost from the ring)
        }
        for (t = m.firstTick; t <= tick && m.count < kNetMaxRun && c->localTick[R(t)] == t; t++) {
            m.pad[m.count++] = c->local[R(t)];
        }
    }
    PcNetBufInit(&b, out, sizeof out, 0);
    CliSend(c, out, PcNetWriteInput(&b, &k, &m), nowNs);
    c->lastAckNs = nowNs;
}

/** The reports a client repeats until answered: "caught up" (until a ctrlFrom) and a desync (until the groups). */
void CliResends(PcNetClient* c, uint64_t nowNs)
{
    unsigned char out[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = CliClock(nowNs);
    if (c->ctrl == kNetCtrlCatchUp && c->caughtUp && nowNs - c->lastCaughtNs > 100000000ull) {
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteCaughtUp(&b, &k, c->simTick), nowNs);
        c->lastCaughtNs = nowNs;
    }
    if (c->desyncSent && !c->desyncAnswered && nowNs - c->desyncNs > 100000000ull) {
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteDesync(&b, &k, &c->desync), nowNs);
        c->desyncNs = nowNs;
    }
}

} // namespace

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
    if (c->tr.secMode && c->tr.secCli->state == kSecCliDenied && !c->denied) {
        char why[160];
        c->denied = c->tr.secCli->deny ? c->tr.secCli->deny : 1;
        c->state = kNetFailed;
        fprintf(stderr, "[net] client: %s\n", PcNetClientFailText(c, why, sizeof why));
        return;
    }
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
            static PcNetAcceptMsg part;     // round N8: one part of the descriptor, copied out at once
            if (PcNetReadAccept(&b, &part) && part.nonce == c->nonce && CliTakeAcceptPart(c, &part)) {
                c->state = kNetAccepted;
                c->token = c->acc.token;
                if (c->acc.slot == kNetSpectator) {
                    c->ctrl = kNetCtrlWatch;
                    c->ctrlFrom = kNever;
                    c->catchUpNs = nowNs;
                } else if (c->acc.started) {
                    c->join = c->acc.started == kNetAcceptJoin;     // round K12b: by a snapshot join
                    c->ctrl = kNetCtrlCatchUp;      // a rejoin: the bot drives until the handover
                    c->ctrlFrom = kNever;
                    c->catchUpNs = nowNs;
                    c->catchUpFrom = 0;
                }
                fprintf(stderr, "[net] client: accepted as %s %d of %d (rider %d), descriptor %d bytes in %d part%s, "
                        "token %08x, server tick %d, %.1f ms after the first send\n",
                        c->acc.slot == kNetSpectator ? "spectator" : "slot",
                        c->acc.slot == kNetSpectator ? 0 : c->acc.slot, c->acc.numSlots,
                        Own(c) >= 0 ? c->acc.slotRider[c->acc.slot] : -1, c->acc.descLen, DescParts(c->acc.descLen),
                        DescParts(c->acc.descLen) == 1 ? "" : "s", c->acc.token, c->acc.serverTick,
                        (double)(nowNs - c->openNs) / 1e6);
            }
        } else if (type == kNetMsgReject && c->state == kNetConnecting) {
            PcNetRejectMsg rj;
            if (PcNetReadReject(&b, &rj) && rj.nonce == c->nonce) {
                char why[160];
                c->state = kNetFailed;
                c->rejectReason = rj.reason;
                c->rej = rj;
                fprintf(stderr, "[net] client: %s (reason %d)\n", PcNetClientFailText(c, why, sizeof why), rj.reason);
            }
        } else if (type == kNetMsgStart && (c->state == kNetReady || c->state == kNetAccepted)) {
            if (PcNetReadStart(&b, &c->start)) {
                c->state = kNetStarted;
                c->localStartNs = 0;
                if (c->start.late && c->ctrl == kNetCtrlPlayer) {
                    // round H3: the race started without us (the load deadline): the bot has our slot from tick 0;
                    // fast-forward and take it back as a rejoin does
                    c->late = 1;
                    c->ctrl = kNetCtrlCatchUp;
                    c->ctrlFrom = kNever;
                    c->catchUpNs = nowNs;
                    c->catchUpFrom = 0;
                    fprintf(stderr, "[net] client: the race started without us (the load deadline): catching up\n");
                }
            }
        } else if (type == kNetMsgStart && c->state == kNetStarted) {
            PcNetStartMsg m;        // round OL1a: a later heat's start
            // (round HEATBODY: a start waiting that is not the barrier's gives way to the one that is: a rejoin's first
            // start names the server's heat, and its repeats came here)
            if (PcNetReadStart(&b, &m) && m.heat > c->heat
                && (!c->heatPending || (m.heat == c->heatReady && c->heatStart.heat != c->heatReady))) {
                c->heatStart = m;
                c->heatPending = 1;
                c->heatLocalNs = 0;
                fprintf(stderr, "[net] client: heat %d's start (its first tick %d)\n", m.heat, m.firstTick);
            }
        } else if (type == kNetMsgGo) {
            PcNetGoMsg m;
            if (PcNetReadGo(&b, &m) && !c->haveGo) {
                static const char* const kWhy[] = {"every player is loaded", "the load deadline", "the load cap",
                                                   "every load not done has stalled"};
                c->haveGo = 1;              // round OL3: the loading screen is left at its time (PcNetClientGoDue)
                c->go = m;
                c->goLocalNs = 0;
                c->goRecvNs = nowNs;        // round LS: the SYNCING sweep runs from here to the go's time
                fprintf(stderr, "[net] client: the server's go (%s)\n", kWhy[m.why]);
            }
        } else if (type == kNetMsgLoadState) {
            PcNetLoadStateMsg m;
            if (PcNetReadLoadState(&b, &m)) {
                if (!c->loadNs) {
                    fprintf(stderr, "[net] client: the server's load states come (%d slots)\n", m.numSlots);
                }
                c->load = m;                // round H3: the loading screen's cards
                c->loadNs = nowNs;
            }
        } else if (type == kNetMsgFrame && c->state >= kNetAccepted) {
            static PcNetFrameMsg m;
            if (PcNetReadFrame(&b, &m)) {
                CliFrames(c, &m, nowNs);
            }
        } else if (type == kNetMsgDesync) {
            static PcNetDesyncMsg m;
            if (PcNetReadDesync(&b, &m) && c->desyncSent && m.tick == c->desync.tick && !c->desyncAnswered) {
                c->desyncAnswered = 1;
                c->desync.mask = m.mask;
                fprintf(stderr, "[net] client: the server's answer: tick %d differs in groups %016llx\n", m.tick,
                        (unsigned long long)m.mask);
            }
        } else if (type == kNetMsgCareer) {
            PcNetCareerMsg m;
            if (PcNetReadCareer(&b, &m) && c->careerN < 16) {
                c->careerIn[c->careerN++] = m;      // round K2: an online career's echo
            }
        } else if (type == kNetMsgJoin) {
            static PcNetJoinMsg m;
            if (PcNetReadJoin(&b, &m) && c->joinIn) {
                c->joinIn(c, &m, nowNs);            // round K12b: the server's, or the partner's through it
            }
        } else if (type == kNetMsgWatchers) {
            uint8_t n[kNetRiders];
            if (PcNetReadWatchers(&b, n) && (!c->watchersHeard || memcmp(n, c->watchers, sizeof n))) {
                memcpy(c->watchers, n, sizeof n);   // round SV1: each rider's spectators (the HUD's eye count)
                c->watchersHeard = 1;
                fprintf(stderr, "[net] client: spectators watching each rider: %d %d %d %d %d %d\n", n[0], n[1], n[2],
                        n[3], n[4], n[5]);
            }
        } else if (type == kNetMsgBye) {
            int why = 0;
            PcNetReadBye(&b, &why);
            if (c->byeReason < 0 || why == kNetByeHostEnd) {
                c->byeReason = why;         // (the host's end is kept over the shutdown's plain goodbye)
            }
            fprintf(stderr, "[net] client: the server said goodbye%s\n", why == kNetByeHostEnd
                    ? " (the host ended the match)" : "");
            c->state = kNetEnded;
            return;
        }
    }
    if (c->heatPending && c->offsetOk && (!c->heatLocalNs || (c->offsetUs != c->heatOffUs && nowNs < c->heatLocalNs))) {
        // round OL1a: a later heat's first tick, locally: as the first start's, the lead taken off. Round HS2: while
        // it is ahead, a newer clock offset works it out again (as the go's, round LS): the START comes seconds ahead
        // (the between-heats card's shortest showing), time enough for the two machines' clocks to drift apart
        uint32_t startLocalUs = c->heatStart.startUs - c->offsetUs;
        int32_t inUs = (int32_t)(startLocalUs - Us(nowNs));
        int64_t lead = (int64_t)(c->rttMs * 500.0) + 2 * (int64_t)c->heatStart.periodNs / 1000;
        int64_t due = (int64_t)nowNs + ((int64_t)inUs - lead) * 1000;
        int64_t at = (int64_t)nowNs + (int64_t)inUs * 1000;
        c->heatLocalNs = due > 0 ? (uint64_t)due : 1;
        c->heatServerNs = at > 0 ? (uint64_t)at : 1;
        c->heatOffUs = c->offsetUs;
    }
    if (c->haveGo && (!c->goLocalNs || (c->offsetOk && c->offsetUs != c->goOffUs && nowNs < c->goLocalNs))) {
        // round OL3: the go's server time in our clock (no lead: every client leaves its loading screen at the same
        // instant); without a clock sample yet (none came during the load: unlikely), at once. Round LS: while the
        // go is ahead (the sync), the clock samples LOADSTATE brings every 250 ms go on: a newer offset (the fastest
        // round trip of the last 16) works the time out again, so the screens leave closer together
        int32_t inUs = 0;
        int64_t prevNs = (int64_t)c->goLocalNs;
        if (c->offsetOk) {
            inUs = (int32_t)(c->go.goUs - c->offsetUs - Us(nowNs));
        }
        int64_t due = (int64_t)nowNs + (int64_t)inUs * 1000;
        c->goLocalNs = due > 0 ? (uint64_t)due : 1;
        c->goOffUs = c->offsetUs;
        int64_t movedUs = prevNs ? ((int64_t)c->goLocalNs - prevNs) / 1000 : 0;
        if (!prevNs)
            fprintf(stderr, "[net] client: the go in %d ms (server clock offset %d us, rtt %.1f ms%s)\n", inUs / 1000,
                    (int)c->offsetUs, c->rttMs, !c->offsetOk ? ", no clock sample yet" : "");
        else if (movedUs >= 1000 || movedUs <= -1000)
            fprintf(stderr, "[net] client: the go moved %+d us by a newer clock estimate (offset %d us, rtt %.1f ms)\n",
                    (int)movedUs, (int)c->offsetUs, c->rttMs);
    }
    if (c->heatWait && c->state == kNetStarted && nowNs - c->lastSendNs > 100000000ull) {
        k = CliClock(nowNs);        // round OL1a: between heats: READY (0 while loading) keeps the slot present
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteReadyHeat(&b, &k, c->heatReady), nowNs);
    }
    if (c->state == kNetStarted && !c->localStartNs && c->offsetOk) {
        // tick 0 locally: the server's due time, in our clock, minus the lead (one-way trip + 2 ticks)
        uint32_t startLocalUs = c->start.startUs - c->offsetUs;
        int32_t inUs = (int32_t)(startLocalUs - Us(nowNs));
        int64_t lead = (int64_t)(c->rttMs * 500.0) + 2 * (int64_t)c->start.periodNs / 1000;
        int64_t due = (int64_t)nowNs + ((int64_t)inUs - lead) * 1000;
        if (c->ctrl != kNetCtrlPlayer) {
            due = (int64_t)nowNs;   // a rejoin or a spectator: the race is under way, fast-forward from now
        }
        c->localStartNs = due > 0 ? (uint64_t)due : 1;
        fprintf(stderr, "[net] client: the start in %d ms (server clock offset %d us, rtt %.1f ms, lead %.1f ms)\n",
                inUs / 1000, (int)c->offsetUs, c->rttMs, lead / 1000.0);
    }
    // round N3C: a secure client's first sealed CONNECT goes as soon as the handshake is done (in the poll that read
    // the server's first DATA), not at the next 250 ms resend: the handshake took the place of the first CONNECT
    if (c->state == kNetConnecting
        && (nowNs - c->lastSendNs > 250000000ull || (!c->connectSecured && PcNetSecureClientDone(&c->tr)))) {
        PcNetConnectMsg m;
        c->connectSecured = PcNetSecureClientDone(&c->tr);
        m.version = kNetProtocolVersion;
        m.buildId = c->buildId;
        m.dataHash = c->dataHash;
        m.tablesHash = c->tablesHash;
        m.nonce = c->nonce;
        m.wantSlot = (int8_t)c->wantSlot;
        m.flags = (uint8_t)((c->spectate ? kNetConnSpectate : 0) | (c->joinable ? kNetConnJoin : 0));
        m.token = c->token;
        k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteConnect(&b, &k, &m), nowNs);
    } else if ((c->state == kNetReady || c->state == kNetAccepted || (c->state == kNetStarted && c->simTick < 0))
               && nowNs - c->lastSendNs > 100000000ull) {
        // ready (or, while loading, a repeated connect: the keep-alive, answered with the accept); also between the
        // start's announcement and the first tick, so the server does not count the slot absent meanwhile
        k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        if (c->state != kNetAccepted) {
            CliSend(c, out, PcNetWriteReady(&b, &k), nowNs);
        } else {
            PcNetConnectMsg m;
            m.version = kNetProtocolVersion;
            m.buildId = c->buildId;
            m.dataHash = c->dataHash;
            m.tablesHash = c->tablesHash;
            m.nonce = c->nonce;
            m.wantSlot = (int8_t)Own(c);
            m.flags = (uint8_t)((c->spectate ? kNetConnSpectate : 0) | (c->joinable ? kNetConnJoin : 0));
            m.token = Own(c) >= 0 ? c->token : 0;
            CliSend(c, out, PcNetWriteConnect(&b, &k, &m), nowNs);
        }
    }
    if ((c->state == kNetAccepted || c->state == kNetReady || (c->state == kNetStarted && c->simTick < 0))
        && c->loadPct >= 0 && nowNs - c->loadSentNs >= 250000000ull) {
        c->loadSentNs = nowNs;      // round H3: the load's progress for the other riders' loading screens
        k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteLoading(&b, &k, c->loadPct), nowNs);
    }
    if (Own(c) < 0 && c->state >= kNetAccepted && c->state <= kNetStarted
        && (c->watching != c->watchSent || nowNs - c->watchSentNs >= kNetWatchResendMs * 1000000ull)) {
        c->watchSent = c->watching;     // round SV1: the rider this spectator shows (at once, then resent)
        c->watchSentNs = nowNs;
        k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteWatch(&b, &k, c->watching), nowNs);
    }
    if (c->lastRecvNs ? nowNs - c->lastRecvNs > (uint64_t)c->silentMs * 1000000ull : nowNs - c->openNs > 120000000000ull) {
        fprintf(stderr, "[net] client: the server is silent: giving up\n");
        c->state = kNetFailed;
    }
}

void PcNetClientHeatWait(PcNetClient* c, int heat)
{
    if (!c->heatWait || heat != c->heatReady) {
        c->lastSendNs = 0;          // at once
    }
    c->heatWait = 1;
    c->heatReady = heat;
}

int PcNetClientHeatStartDue(PcNetClient* c, uint64_t nowNs)
{
    if (!c->heatPending || !c->heatLocalNs || nowNs < c->heatLocalNs || c->heatStart.heat != c->heatReady) {
        return -1;
    }
    c->heatPending = 0;
    c->heatWait = 0;
    c->heat = c->heatStart.heat;
    c->start = c->heatStart;
    // the clock's base: the server closes the first tick next, from its own start of the heat (in our clock; the
    // estimate adds the one-way trip a frame packet takes). Round HS2: not from this release, which comes that trip
    // + 2 ticks ahead of it: the estimate ran as far ahead (a round trip + 2 ticks), the catch-up fast-forwarded the
    // heat's first ticks unseen and the countdown began at "2"
    c->serverTick = c->heatStart.firstTick - 1;
    c->serverTickNs = c->heatServerNs + (uint64_t)(c->rttMs > 0 ? c->rttMs * 5e5 : 0);
    c->earlyMean = 0;               // round HS2: no lead report for this heat yet (the last heat's said late)
    c->earlySpread = 0x7FFF;
    return c->heatStart.firstTick;
}

void PcNetClientCareer(PcNetClient* c, const PcNetCareerMsg* m, uint64_t nowNs)
{
    unsigned char out[64];
    PcNetBuf b;
    PcNetClock k = CliClock(nowNs);
    if (c->peer < 0) {
        return;
    }
    PcNetBufInit(&b, out, sizeof out, 0);
    CliSend(c, out, PcNetWriteCareer(&b, &k, m), nowNs);
}

int PcNetClientCareerTake(PcNetClient* c, PcNetCareerMsg* m)
{
    if (c->careerN <= 0) {
        return 0;
    }
    *m = c->careerIn[0];
    memmove(c->careerIn, c->careerIn + 1, (size_t)(c->careerN - 1) * sizeof *m);
    c->careerN--;
    return 1;
}

void PcNetServerCareer(PcNetServer* s, int slot, const PcNetCareerMsg* m, uint64_t nowNs)
{
    unsigned char buf[64];
    PcNetBuf b;
    if (slot < 0 || slot >= kNetMaxSlots || !s->cl[slot].used) {
        return;
    }
    PcNetServerClient* c = &s->cl[slot];
    PcNetClock k = SrvClock(c, nowNs);
    PcNetBufInit(&b, buf, sizeof buf, 0);
    SrvSend(s, c, buf, PcNetWriteCareer(&b, &k, m), nowNs);
}

int PcNetServerCareerTake(PcNetServer* s, int* slot, PcNetCareerMsg* m)
{
    if (s->careerN <= 0) {
        return 0;
    }
    *slot = s->careerSlot[0];
    *m = s->careerIn[0];
    memmove(s->careerIn, s->careerIn + 1, (size_t)(s->careerN - 1) * sizeof *m);
    memmove(s->careerSlot, s->careerSlot + 1, (size_t)(s->careerN - 1));
    s->careerN--;
    return 1;
}

void PcNetClientEndReq(PcNetClient* c, uint64_t nowNs)
{
    unsigned char out[64];
    int r;
    for (r = 0; r < 3 && c->peer >= 0; r++) {
        PcNetBuf b;
        PcNetClock k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteEndReq(&b, &k), nowNs);
    }
}

void PcNetClientRestartReq(PcNetClient* c, int stage, uint64_t nowNs)
{
    unsigned char out[64];
    int r;
    for (r = 0; r < 3 && c->peer >= 0; r++) {
        PcNetBuf b;
        PcNetClock k = CliClock(nowNs);
        PcNetBufInit(&b, out, sizeof out, 0);
        CliSend(c, out, PcNetWriteRestartReq(&b, &k, stage), nowNs);
    }
}

const PcNetFrameRec* PcNetClientFrame(const PcNetClient* c, int tick)
{
    return Held(c, tick);
}

int PcNetClientFrameFlags(const PcNetClient* c, int tick)
{
    const PcNetFrameRec* f = Held(c, tick);
    int k, flags = 0;
    if (!f) {
        return -1;
    }
    for (k = 0; k < kNetMaxSlots; k++) {
        flags |= f->flags[k];
    }
    return flags;
}

void PcNetServerRestartMark(PcNetServer* s, int slot)
{
    PcNetServerFlagMark(s, slot, kNetSlotRestart);
}

void PcNetServerFlagMark(PcNetServer* s, int slot, int flag)
{
    s->restartMark = slot;
    s->restartFlag = flag;
}

void PcNetClientLoaded(PcNetClient* c)
{
    if (c->loaded) {
        return;
    }
    c->loaded = 1;
    c->loadPct = kNetLoadReady;     // LOADING's 101 from now on (the cards' READY)
    c->loadSentNs = 0;              // at the next poll
    fprintf(stderr, "[net] client: loaded: the loading screen waits for the server's go\n");
}

int PcNetClientGoDue(const PcNetClient* c, uint64_t nowNs)
{
    return c->haveGo && c->goLocalNs && nowNs >= c->goLocalNs;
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

double PcNetClientServerTick(const PcNetClient* c, uint64_t nowNs)
{
    double period = c->start.periodNs ? (double)c->start.periodNs : 16683333.0;
    double t;
    if (c->serverTick < 0) {
        return -1.0;
    }
    t = c->serverTick + ((double)nowNs - (double)c->serverTickNs) / period
        + (c->rttMs > 0 ? c->rttMs * 5e5 : 0) / period;
    return c->endTick >= 0 && t > c->endTick ? c->endTick : t;
}

void PcNetClientLostSync(PcNetClient* c, int tick, uint64_t nowNs, const char* why)
{
    int g = (tick / kNetHashEvery) & 15;
    if (c->resync || c->unchecked || c->state != kNetStarted) {
        return;
    }
    if (Own(c) < 0 && c->finished) {
        c->st.desyncs++;
        c->desync.tick = tick;
        fprintf(stderr, "[net] client: %s at tick %d: the spectator's race is past the finish line\n", why, tick);
        PcNetClientWatchOn(c, "past the finish line");
        return;
    }
    if (Own(c) < 0) {
        // a spectator (round N1F): no slot for the bot and nothing to report; it reloads and fast-forwards again,
        // as a player's resynchronisation does, up to kNetSpectatorResyncs times
        c->st.desyncs++;
        if (c->st.desyncs > kNetSpectatorResyncs) {
            fprintf(stderr, "[net] client: %s at tick %d: the spectator has resynchronised %d times: it watches on\n",
                    why, tick, kNetSpectatorResyncs);
            return;
        }
        c->resync = 1;
        c->catchUpNs = nowNs;       // "watching ... after N ms" counts from here
        fprintf(stderr, "[net] client: %s at tick %d: the spectator reloads the race and fast-forwards\n", why, tick);
        return;
    }
    // DESIGN 4.6.3: report the tick and the groups, stop sending inputs (the bot drives), resynchronise
    c->st.desyncs++;
    c->resync = 1;
    CliLost(c, tick, nowNs, why);
    memset(&c->desync, 0, sizeof c->desync);
    c->desync.tick = tick;
    if (c->grpTick[g] == tick && tick % kNetHashEvery == 0) {
        c->desync.numGroups = (uint8_t)c->numGroups;
        memcpy(c->desync.groups, c->grp[g], (size_t)c->numGroups * sizeof(uint32_t));
    }
    c->desyncSent = 1;
    c->desyncAnswered = 0;
    c->desyncNs = 0;
    CliResends(c, nowNs);
    if (c->finished) {
        PcNetClientWatchOn(c, "our rider has finished and the game flow is at the finish line");
    }
}

void PcNetClientFinished(PcNetClient* c)
{
    c->finished = 1;
}

void PcNetClientWatchOn(PcNetClient* c, const char* why)
{
    c->resync = 0;
    c->unchecked = 1;
    c->ctrl = kNetCtrlWatch;
    c->ctrlFrom = kNever;
    c->caughtUp = 1;                // (no catch-up to the watcher's lag: it shows the race on from where it is)
    fprintf(stderr, "[net] client: the desync at tick %d is not recovered (%s): no reload; we watch on, unchecked, "
            "to our race's end (the standings are the server's)\n", c->desync.tick, why);
}

namespace {

/** Compares the server's hashes of confirmed, settled ticks with the client's own, in tick order. */
void CliCheckHashes(PcNetClient* c, uint64_t nowNs)
{
    if (c->unchecked) {
        return;                     // round N5: a desync not recovered: the state is known to differ from here
    }
    for (;;) {
        int h = c->hashNext, t = h * kNetHashEvery;
        if (t >= c->simTick || t > c->confirmed || (c->pendingRollback >= 0 && t >= c->pendingRollback)) {
            return;                 // not simulated here yet (simTick is the tick about to run), or not final
        }
        if (h < c->hashBase || h - c->hashBase >= c->srvHashCap || !c->srvHashSt[h - c->hashBase]) {
            if (c->simTick - t < kNetRing / 2) {
                return;             // the server's hash may still come
            }
            c->st.hashMissing++;
            c->hashNext++;
            continue;
        }
        c->srvHashSt[h - c->hashBase] = 2;
        c->hashNext++;
        if (c->localHashTick[R(t)] != t) {
            c->st.hashMissing++;
            continue;
        }
        c->st.hashChecked++;
        if (c->localHash[R(t)] == c->srvHash[h - c->hashBase]) {
            c->hashGood = t;        // round N4: the state after t is the server's (a snapshot of it can be trusted)
            continue;
        }
        c->st.hashBad++;
        if (c->st.firstBadHashTick < 0) {
            c->st.firstBadHashTick = t;
        }
        fprintf(stderr, "[net] client: DESYNC at tick %d: server %016llx, here %016llx\n", t,
                (unsigned long long)c->srvHash[h - c->hashBase], (unsigned long long)c->localHash[R(t)]);
        PcNetClientLostSync(c, t, nowNs, "a desync");
        return;
    }
}

/**
 * Catching up, at the log's end (the frame of @p tick is not here and every frame the server announced is): from
 * here the own slot is predicted like a remote one, and "caught up" is reported until the handover's T_r comes.
 */
void CliCaughtUp(PcNetClient* c, int tick, uint64_t nowNs)
{
    if (c->ctrl != kNetCtrlCatchUp || c->caughtUp || c->resync || Own(c) < 0 || c->confirmed < 0
        || tick <= c->confirmed || c->serverTick > c->confirmed) {
        return;
    }
    c->caughtUp = 1;
    c->st.catchUpMs = (uint32_t)((nowNs - c->catchUpNs) / 1000000ull);
    c->st.catchUpTicks2 = tick - (c->catchUpFrom > 0 ? c->catchUpFrom : 0);
    c->lastCaughtNs = 0;
    fprintf(stderr, "[net] client: caught up at tick %d in %u ms (%d ticks from %d; server tick about %.0f)\n", tick,
            c->st.catchUpMs, c->st.catchUpTicks2, c->catchUpFrom, PcNetClientServerTick(c, nowNs));
    CliResends(c, nowNs);
}

} // namespace

int PcNetClientPeekTick(PcNetClient* c, int tick, uint64_t nowNs)
{
    int j;
    PcNetClientPoll(c, nowNs);
    if (c->ctrl == kNetCtrlPlayer) {
        // round NC: the frames that came since the last tick top wait for this one (their corrections' rollback)
        for (j = c->ageFrom > c->confirmed - 64 ? c->ageFrom : c->confirmed - 64; j <= c->confirmed; j++) {
            if (j >= 0 && c->recvNs[R(j)] && nowNs >= c->recvNs[R(j)] && (c->watchFrom < 0 || j < c->watchFrom)) {
                c->st.ageNs += nowNs - c->recvNs[R(j)];
                c->st.ageN++;
            }
        }
    }
    c->ageFrom = c->confirmed + 1;
    c->simTick = tick;
    CliCheckHashes(c, nowNs);
    if (c->pendingRollback >= tick) {
        c->pendingRollback = -1;    // not simulated yet: nothing to undo
    }
    CliCaughtUp(c, tick, nowNs);
    if (c->ctrl != kNetCtrlWatch && tick - c->confirmed > c->st.predictMax && c->ctrl == kNetCtrlPlayer) {
        c->st.predictMax = tick - c->confirmed;
    }
    return c->pendingRollback;
}

int PcNetClientTakeRollback(PcNetClient* c, int tick)
{
    int m = c->pendingRollback;
    c->pendingRollback = -1;
    if (m >= tick) {
        m = -1;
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
    return m;
}

int PcNetClientBeginTick(PcNetClient* c, int tick, uint64_t nowNs)
{
    PcNetClientPeekTick(c, tick, nowNs);
    return PcNetClientTakeRollback(c, tick);
}

void PcNetClientSendNow(PcNetClient* c, int tick, uint64_t nowNs)
{
    if (c->state == kNetStarted && c->ctrl == kNetCtrlPlayer && tick >= c->ctrlFrom) {
        CliSendInputs(c, tick, nowNs);
        c->sentAt = tick;
    }
}

void PcNetClientLocal(PcNetClient* c, int tick, const PcNetPad* pad)
{
    c->local[R(tick)] = *pad;
    c->localTick[R(tick)] = tick;
}

namespace {

/**
 * Round SR: the tap-aware prediction of slot @p slot at tick @p tick from the newest confirmed input, @p out. A button
 * held at the confirmed tick is predicted released from the tick its press would outlast the slot's previous press of
 * it (within kNetTapLook ticks): after one tick for one-tick taps. With no such press (the first one, a long hold) the
 * button stays held, as before. Only the prediction: confirmed inputs are the server's.
 */
void TapPredict(const PcNetClient* c, int slot, int tick, PcNetPad* out)
{
    const int conf = c->confirmed, lo0 = conf - kNetTapLook > 0 ? conf - kNetTapLook : 0,
              lo = lo0 > c->logBase ? lo0 : c->logBase;     // (round K2: a trimmed world segment's window)
    int b, s, j, len;
    for (b = 0; b < kNetCarryButtons; b++) {
        if (!out->q[b]) {
            continue;
        }
        for (s = conf; s > lo && c->log[s - 1 - c->logBase].pad[slot].q[b]; s--) {
        }
        for (j = s - 1; j >= lo && !c->log[j - c->logBase].pad[slot].q[b]; j--) {
        }
        if (s == lo || j < lo) {
            continue;               // a press older than the look, or none before it: held
        }
        for (len = 1; j - len >= lo && c->log[j - len - c->logBase].pad[slot].q[b]; len++) {
        }
        if (j - len >= lo && tick - s >= len) {
            out->q[b] = 0;          // longer than the previous press (whole in the look): released
        }
    }
}

} // namespace

int PcNetClientInput(PcNetClient* c, int slot, int tick, PcNetPad* out)
{
    int r = R(tick), conf = 0, aut = 0, absent = 0;
    const PcNetFrameRec* f = Held(c, tick);
    if (f) {
        *out = f->pad[slot];
        aut = (f->flags[slot] & kNetSlotAuto) != 0;
        absent = (f->flags[slot] & kNetSlotAbsent) != 0;
        conf = 1;
    } else if (slot == Own(c) && c->ctrl == kNetCtrlPlayer && tick >= c->ctrlFrom && c->localTick[r] == tick) {
        *out = c->local[r];
    } else if (c->confirmed >= 0) {
        *out = c->log[c->confirmed - c->logBase].pad[slot];     // the prediction: the newest confirmed input
        aut = (c->log[c->confirmed - c->logBase].flags[slot] & kNetSlotAuto) != 0;
        absent = (c->log[c->confirmed - c->logBase].flags[slot] & kNetSlotAbsent) != 0;
        if (c->tapAware) {
            TapPredict(c, slot, tick, out);         // round SR: a tap's button released
        }
    } else {
        memset(out, 0, sizeof *out);
    }
    if (c->usedTick[r] != tick) {
        c->usedTick[r] = tick;
        c->usedMask[r] = 0;
        c->usedAuto[r] = 0;
    }
    c->used[r][slot] = *out;
    c->usedMask[r] |= 1u << slot;
    c->usedAuto[r] = (c->usedAuto[r] & ~((1u | 1u << kNetAwayShift) << slot)) | (unsigned int)aut << slot
                     | (unsigned int)absent << (kNetAwayShift + slot);
    return conf;
}

int PcNetClientUsedAuto(const PcNetClient* c, int slot, int tick)
{
    int r = R(tick);
    return c->usedTick[r] == tick && (c->usedAuto[r] >> slot & 1u);
}

int PcNetClientUsedAway(const PcNetClient* c, int slot, int tick)
{
    const unsigned int u = c->usedTick[R(tick)] == tick ? c->usedAuto[R(tick)] >> slot : 0;
    return (u & 1u ? kNetSlotAuto : 0) | (u >> kNetAwayShift & 1u ? kNetSlotAbsent : 0);
}

void PcNetClientTickHash(PcNetClient* c, int tick, uint64_t hash, const uint32_t* groups, int n)
{
    c->localHash[R(tick)] = hash;
    c->localHashTick[R(tick)] = tick;
    if (groups && n > 0 && tick % kNetHashEvery == 0) {
        int g = (tick / kNetHashEvery) & 15;
        c->numGroups = n < kNetMaxGroups ? n : kNetMaxGroups;
        memcpy(c->grp[g], groups, (size_t)c->numGroups * sizeof *groups);
        c->grpTick[g] = tick;
    }
}

int PcNetClientMustHold(PcNetClient* c, int tick, uint64_t nowNs)
{
    if (c->state != kNetStarted || c->resync || (c->endTick >= 0 && tick > c->endTick)) {
        return 0;                   // past the race's end: nothing more to wait for
    }
    CliCaughtUp(c, tick, nowNs);
    if (c->ctrl == kNetCtrlPlayer || (c->ctrl == kNetCtrlCatchUp && c->caughtUp)) {
        if (c->lockFrom >= 0 && tick >= c->lockFrom && tick > c->confirmed) {
            return 1;               // round OL1a: a heat's last tick: confirmed only (its frame takes every rollback)
        }
        if (c->watchOn && c->watchFrom >= 0 && tick >= c->watchFrom && tick > c->confirmed) {
            return 1;               // round SR: past the local rider's finish: confirmed ticks only
        }
        return c->confirmed >= 0 && tick - c->confirmed > c->holdDepth;   // the rollback ring's reach
    }
    return !Held(c, tick);          // catching up or watching: confirmed ticks only
}

void PcNetClientKeepAlive(PcNetClient* c, uint64_t nowNs)
{
    PcNetClientPoll(c, nowNs);
    if (c->state == kNetStarted && nowNs - c->lastAckNs > 50000000ull) {
        CliSendInputs(c, c->simTick > 0 ? c->simTick : 0, nowNs);
    }
    CliResends(c, nowNs);
}

int PcNetClientResyncWanted(const PcNetClient* c)
{
    return c->resync;
}

void PcNetClientRestartAt(PcNetClient* c, int from)
{
    int i;
    for (i = 0; i < kNetRing; i++) {
        c->localTick[i] = c->usedTick[i] = c->localHashTick[i] = -1;
    }
    for (i = (from + kNetHashEvery - 1) / kNetHashEvery - c->hashBase; i < c->srvHashCap; i++) {
        if (i >= 0) {
            c->srvHashSt[i] = c->srvHashSt[i] ? 1 : 0;  // compared again on the new run
        }
    }
    c->hashNext = (from + kNetHashEvery - 1) / kNetHashEvery;
    c->hashGood = from - 1;
    c->pendingRollback = -1;
    c->sentAt = -1;
    c->simTick = from - 1;
    c->resync = 0;
    c->finished = 0;                // (round N5: the game says so again once its flow is at the finish line)
    c->caughtUp = 0;
    c->catchUpFrom = from;
    if (from > 0) {
        fprintf(stderr, "[net] client: the state after tick %d is put back: fast-forwarding %d frames\n", from - 1,
                c->confirmed + 1 - from);
    } else {
        fprintf(stderr, "[net] client: the race is reloaded: fast-forwarding %d frames\n", c->confirmed + 1);
    }
}

int PcNetClientJoinAt(PcNetClient* c, int tick)
{
    free(c->log);
    free(c->have);
    c->log = NULL;
    c->have = NULL;
    c->logCap = 0;
    c->logBase = tick;              // (the frames before it are in the state restored)
    if (!Grow2((void**)&c->log, (void**)&c->have, &c->logCap, 0, sizeof *c->log)) {
        return 0;
    }
    memset(&c->log[0], 0, sizeof c->log[0]);    // tick T's stand-in: neutral, the prediction's base until T + 1's
    c->have[0] = 1;
    c->confirmed = tick;
    c->join = 0;
    PcNetClientRestartAt(c, tick + 1);
    return 1;
}

void PcNetClientSendJoin(PcNetClient* c, const PcNetJoinMsg* m, uint64_t nowNs)
{
    unsigned char buf[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = CliClock(nowNs);
    PcNetBufInit(&b, buf, sizeof buf, 0);
    CliSend(c, buf, PcNetWriteJoin(&b, &k, m), nowNs);
}

void PcNetClientRestart(PcNetClient* c)
{
    PcNetClientRestartAt(c, 0);
}

namespace {

/** The prediction cap in force: the fixed one, or ceil(RTT / tick) + the lead margin + 4, at most 30. */
int CliCap(PcNetClient* c)
{
    double period = c->start.periodNs ? c->start.periodNs / 1e6 : 16.683;
    int lead, rtt;
    if (c->capFixed != kNetCapAdaptive) {
        return c->capFixed;
    }
    lead = 1 + (c->earlySpread == 0x7FFF ? 1 : (c->earlySpread + 255) / 256);
    rtt = c->rttMs > 0 ? (int)(c->rttMs / period + 0.999) : 3;
    return rtt + lead + 4 > 30 ? 30 : rtt + lead + 4;
}

/**
 * The tick rate (DESIGN 4.1: +/-2% for the lead, down to -10% past the cap; the catch-up's fast-forward up to
 * kNetFastRate; a spectator near-live behind the server, round SV1).
 */
double CliRate(PcNetClient* c, int tick, uint64_t nowNs)
{
    const double fast = 32.0;
    double est = PcNetClientServerTick(c, nowNs), err, d, behind;
    int depth = tick - c->confirmed;
    if (c->ctrl == kNetCtrlWatch) {
        // round SV1: near-live, as a finished rider watches since round SR (a round trip + kNetFinishLag ticks behind
        // the server's estimate; was kNetSpectateLag, 3 s); spectLag > 0 a fixed lag (SSX3_NET_SPECTATE_LAG, tests)
        const double period = c->start.periodNs ? c->start.periodNs / 1e6 : 16.683;
        const int lag = c->spectLag > 0 ? c->spectLag
                        : (c->rttMs > 0 ? (int)(c->rttMs / period + 0.999) : 3) + kNetFinishLag;
        d = (c->endTick >= 0 ? c->endTick + 1.0 : est - lag) - tick;
        if (d > 30) {
            return d / 8 > fast ? fast : 1 + d / 8;
        }
        if (!c->caughtUp) {
            c->caughtUp = 1;        // (Watch's own use of the flag: the first time at the lag)
            c->st.catchUpMs = (uint32_t)((nowNs - c->catchUpNs) / 1000000ull);
            c->st.catchUpTicks2 = (uint32_t)tick;
            fprintf(stderr, "[net] client: watching %d ticks behind the server from tick %d, after %u ms\n", lag,
                    tick, c->st.catchUpMs);
        }
        d *= 0.005;
        return 1.0 + (d > 0.05 ? 0.05 : d < -0.05 ? -0.05 : d);
    }
    if (c->ctrl == kNetCtrlCatchUp && !c->caughtUp) {
        return fast;                // fast-forward through the confirmed frames
    }
    if (c->ctrl == kNetCtrlPlayer && c->watchFrom >= 0 && tick >= c->watchFrom) {
        // round SR: the local rider has finished: the race on from confirmed ticks only (no prediction: the riders
        // still racing are drawn as the server ran them, never corrected), a round trip + kNetFinishLag ticks behind
        // the server's estimated tick. First down to there, up to 10% slow (still predicting); then the ticks hold.
        const double period = c->start.periodNs ? c->start.periodNs / 1e6 : 16.683;
        const int lag = (c->rttMs > 0 ? (int)(c->rttMs / period + 0.999) : 3) + kNetFinishLag;
        if (!c->watchOn && c->confirmed > tick) {
            c->watchOn = 1;
            fprintf(stderr, "[net] client: our rider has finished: confirmed ticks only from tick %d (%d ticks behind "
                    "the server's estimate)\n", tick + 1, (int)(est - tick));
        }
        d = est >= 0 ? (est - lag - tick) * 0.02 : 0.0;
        return 1.0 + (d > 0.05 ? 0.05 : d < -0.10 ? -0.10 : d);
    }
    c->watchOn = 0;
    c->cap = CliCap(c);
    if (c->confirmed >= 0 && depth > c->cap) {
        c->st.capTicks++;
        d = 0.02 * (depth - c->cap);
        return 1.0 - (d > 0.10 ? 0.10 : d);
    }
    // far behind (a hitch, a freeze, the end of a catch-up): the estimated server tick + half the round trip + 2
    behind = est + (c->rttMs > 0 ? c->rttMs * 5e5 / c->start.periodNs : 0) + 2 - tick;
    if (est >= 0 && behind > 6) {
        c->st.catchUpTicks++;
        return 1 + behind / 4 > fast ? fast : 1 + behind / 4;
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
        return 1.20;                // behind: catch up at +20%, its inputs late meanwhile
    }
    d = err * 0.01;
    return 1.0 - (d > 0.02 ? 0.02 : d < -0.02 ? -0.02 : d);
}

} // namespace

void PcNetClientEndTick(PcNetClient* c, int tick, uint64_t nowNs)
{
    if (c->state != kNetStarted) {
        return;
    }
    if (c->ctrl == kNetCtrlPlayer && tick >= c->ctrlFrom) {
        if (c->sentAt != tick) {
            CliSendInputs(c, tick, nowNs);  // (round NC: unless its top sent it: PcNetClientSendNow)
        }
    } else if (nowNs - c->lastAckNs > 5000000ull) {
        CliSendInputs(c, tick, nowNs);  // catching up or watching: acknowledgements only, at most one per 5 ms
    }
    CliResends(c, nowNs);
    const PcNetSimCfg& sim = c->tr.sim;
    if (c->tr.simOn && sim.cutTick >= 0
        && ((tick == sim.cutTick && !c->tr.cutUntilNs)
            || (sim.cutEvery > 0 && tick > sim.cutTick && (tick - sim.cutTick) % sim.cutEvery == 0))) {
        PcNetSimCut(&c->tr, nowNs);
    }
    c->rate = CliRate(c, tick, nowNs);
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
    free(c->log);
    free(c->have);
    free(c->srvHash);
    free(c->srvHashSt);
    c->log = NULL;
    c->have = NULL;
    c->srvHash = NULL;
    c->srvHashSt = NULL;
}

void PcNetClientReport(const PcNetClient* c, char* buf, int cap)
{
    const PcNetClientStats* s = &c->st;
    snprintf(buf, (size_t)cap, "slot %d: rollbacks %u (ticks %u, mean %.1f, max %u; depth 1 / 2-4 / 5-8 / 9-15 / 16+: "
             "%u / %u / %u / %u / %u), hashes %u checked, %u bad (first %d), %u missing; own late %u, carried %u; "
             "prediction max %d, cap %d, capped ticks %u, catch-up ticks %u; holds %u (%u ms), desyncs %u, handovers "
             "%u, last catch-up %u ms (%d ticks); rtt %.1f ms, loss out %.1f%%", c->acc.slot, s->rollbacks,
             s->rollbackTicks, s->rollbacks ? (double)s->rollbackTicks / s->rollbacks : 0.0, s->rollbackMax,
             s->depthHist[0], s->depthHist[1], s->depthHist[2], s->depthHist[3], s->depthHist[4], s->hashChecked,
             s->hashBad, s->firstBadHashTick, s->hashMissing, s->lateOwn, s->carriedOwn, s->predictMax, c->cap,
             s->capTicks, s->catchUpTicks, s->holds, s->holdMs, s->desyncs, s->handovers, s->catchUpMs,
             s->catchUpTicks2, c->rttMs, 100.0 * PcNetPeerLoss(&c->tr, c->peer));
    if (c->tr.secMode) {
        size_t n = strlen(buf);
        char sec[640];
        PcSecStatsLine(&c->tr.secSt, sec, sizeof sec);
        snprintf(buf + n, (size_t)cap - n, "; secure: %s; bytes %u plain, %u on the wire", sec, c->tr.plainBytes,
                 c->tr.wireBytes);
    }
}
