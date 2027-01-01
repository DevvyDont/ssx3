// pc/net/protocol.cpp: the online session's packet formats (round N1B; docs/online/SESSION.md). Host build only.
// The encoders write little-endian fields one by one (no struct images: the Linux and Windows builds must agree on
// every byte); the decoders check every length and value domain, so a malformed or hostile packet is dropped whole.
#include "protocol.h"

#include <string.h>

void PcNetQuantise(const float* v, PcNetPad* out)
{
    int i;
    for (i = 0; i < kNetButtons; i++) {
        out->q[i] = (unsigned char)(int)(v[i] * 255.0f);   // cInputSync::compressinput, src/main/inputsync.cpp
    }
}

void PcNetDecode(const PcNetPad* p, float* v)
{
    int i;
    for (i = 0; i < kNetButtons; i++) {
        v[i] = p->q[i] ? p->q[i] * 0.003921568859368563f : 0.0f;   // cInputSync::decompressinput
    }
}

int PcNetPadNeutral(const PcNetPad* p)
{
    int i;
    for (i = 0; i < kNetButtons; i++) {
        if (p->q[i]) {
            return 0;
        }
    }
    return 1;
}

unsigned int PcNetRideStill(unsigned int still, const PcNetPad* pad, const PcNetPad* prev, int slow)
{
    if (!prev) {
        return 0;
    }
    const int quiet = (PcNetPadNeutral(pad) && PcNetPadNeutral(prev)) || (slow && memcmp(pad, prev, sizeof *pad) == 0);
    return quiet ? still + 1 : 0;
}

/** The pad changed in a way a hand makes: a button, or a stick or trigger (14 on) by kNetHandsStep. */
static int HandsMoved(const PcNetPad* a, const PcNetPad* b)
{
    for (int i = 0; i < kNetButtons; i++) {
        const int x = a->q[i], y = b->q[i];
        if (i < 14 ? !x != !y : x - y >= kNetHandsStep || y - x >= kNetHandsStep)
            return 1;
    }
    return 0;
}

void PcNetHandsTick(PcNetHands* h, const PcNetPad* pad, int bot)
{
    if (bot || !h->have) {
        h->ref = *pad;
        h->have = 1;
        h->run = -1;
        return;
    }
    if (HandsMoved(pad, &h->ref)) {
        h->ref = *pad;
        h->run = 0;
    } else if (h->run >= 0 && ++h->run >= kNetHandsTicks) {
        h->ticks -= kNetHandsTicks - 1;    // the quiet run's ticks were counted: none of them was in use
        h->run = -1;
    }
    if (h->run >= 0)
        h->ticks++;
}

unsigned int PcNetPressMask(const PcNetPad* p)
{
    unsigned int m = 0;
    int i;
    for (i = 0; i < kNetCarryButtons; i++) {
        if (p->q[i]) {
            m |= 1u << i;
        }
    }
    return m;
}

int PcNetPadPack(const PcNetPad* p, unsigned char* out)
{
    int i, n = 4;
    out[0] = kNetButtons;
    out[1] = out[2] = out[3] = 0;
    for (i = 0; i < kNetButtons; i++) {
        if (p->q[i]) {
            out[1 + (i >> 3)] |= (unsigned char)(1 << (i & 7));
            out[n++] = p->q[i];
        }
    }
    return n;
}

int PcNetPadUnpack(const unsigned char* in, int avail, PcNetPad* p)
{
    int i, n = 4;
    if (avail < 4 || in[0] != kNetButtons) {
        return -1;
    }
    for (i = 0; i < kNetButtons; i++) {
        if ((in[1 + (i >> 3)] >> (i & 7)) & 1) {
            if (n >= avail || in[n] == 0) {
                return -1;          // a set bit must carry a non-zero value
            }
            p->q[i] = in[n++];
        } else {
            p->q[i] = 0;
        }
    }
    return n;
}

// ---- the byte buffer ---------------------------------------------------------------------------------------------

void PcNetBufInit(PcNetBuf* b, void* mem, int cap, int len)
{
    b->p = (unsigned char*)mem;
    b->cap = cap;
    b->len = len;
    b->pos = 0;
    b->ok = 1;
}

/** Room for @p n more bytes (writing: up to cap; reading: up to len). */
static int Room(PcNetBuf* b, int n, int writing)
{
    if (b->ok && b->pos + n <= (writing ? b->cap : b->len)) {
        return 1;
    }
    b->ok = 0;
    return 0;
}

static void W8(PcNetBuf* b, unsigned int v)
{
    if (Room(b, 1, 1)) {
        b->p[b->pos++] = (unsigned char)v;
    }
}

static void W16(PcNetBuf* b, unsigned int v)
{
    W8(b, v & 255u);
    W8(b, (v >> 8) & 255u);
}

static void W32(PcNetBuf* b, uint32_t v)
{
    W16(b, v & 0xFFFFu);
    W16(b, v >> 16);
}

static void W64(PcNetBuf* b, uint64_t v)
{
    W32(b, (uint32_t)v);
    W32(b, (uint32_t)(v >> 32));
}

static void WBytes(PcNetBuf* b, const void* d, int n)
{
    if (Room(b, n, 1)) {
        memcpy(b->p + b->pos, d, (size_t)n);
        b->pos += n;
    }
}

static unsigned int R8(PcNetBuf* b)
{
    return Room(b, 1, 0) ? b->p[b->pos++] : 0;
}

static unsigned int R16(PcNetBuf* b)
{
    unsigned int lo = R8(b);
    return lo | (R8(b) << 8);
}

static uint32_t R32(PcNetBuf* b)
{
    uint32_t lo = R16(b);
    return lo | ((uint32_t)R16(b) << 16);
}

static uint64_t R64(PcNetBuf* b)
{
    uint64_t lo = R32(b);
    return lo | ((uint64_t)R32(b) << 32);
}

static void WPad(PcNetBuf* b, const PcNetPad* p)
{
    unsigned char tmp[4 + kNetButtons];
    WBytes(b, tmp, PcNetPadPack(p, tmp));
}

static void RPad(PcNetBuf* b, PcNetPad* p)
{
    int n;
    if (!b->ok) {
        return;
    }
    n = PcNetPadUnpack(b->p + b->pos, b->len - b->pos, p);
    if (n < 0) {
        b->ok = 0;
    } else {
        b->pos += n;
    }
}

static void WHead(PcNetBuf* b, int type, const PcNetClock* c)
{
    W8(b, (unsigned int)type);
    W32(b, c->sendUs);
    W32(b, c->echoUs);
    W32(b, c->holdUs);
}

int PcNetReadHead(PcNetBuf* b, PcNetClock* c)
{
    int t = (int)R8(b);
    c->sendUs = R32(b);
    c->echoUs = R32(b);
    c->holdUs = R32(b);
    return b->ok && t >= kNetMsgConnect && t <= kNetMsgJoin ? t : 0;   // up to JOIN (SR1: RESTART; K12b: JOIN)
}

/** The written length, or 0 when the message did not fit. */
static int Done(PcNetBuf* b)
{
    return b->ok ? b->pos : 0;
}

// ---- messages ----------------------------------------------------------------------------------------------------

int PcNetWriteConnect(PcNetBuf* b, const PcNetClock* c, const PcNetConnectMsg* m)
{
    WHead(b, kNetMsgConnect, c);
    W32(b, m->version);
    W32(b, m->buildId);
    W32(b, m->dataHash);
    W32(b, m->nonce);
    W8(b, (unsigned int)(uint8_t)m->wantSlot);
    W8(b, m->flags);
    W32(b, m->token);
    W32(b, m->tablesHash);
    return Done(b);
}

int PcNetReadConnect(PcNetBuf* b, PcNetConnectMsg* m)
{
    m->version = R32(b);
    m->buildId = R32(b);
    m->dataHash = R32(b);
    m->nonce = R32(b);
    m->wantSlot = (int8_t)R8(b);
    m->flags = (uint8_t)R8(b);
    m->token = R32(b);
    m->tablesHash = R32(b);
    return b->ok && m->wantSlot >= -1 && m->wantSlot < kNetMaxSlots;
}

int PcNetWriteAccept(PcNetBuf* b, const PcNetClock* c, const PcNetAcceptMsg* m)
{
    int i;
    WHead(b, kNetMsgAccept, c);
    W32(b, m->nonce);
    W32(b, m->raceId);
    W8(b, m->slot);
    W8(b, m->numSlots);
    W8(b, m->started);
    W32(b, m->token);
    W32(b, (uint32_t)m->serverTick);
    for (i = 0; i < m->numSlots; i++) {
        W8(b, m->slotRider[i]);
    }
    W16(b, m->descLen);
    W16(b, m->partOffset);          // round N8: this part of it
    W16(b, m->partLen);
    WBytes(b, m->desc + m->partOffset, m->partLen);
    return Done(b);
}

int PcNetReadAccept(PcNetBuf* b, PcNetAcceptMsg* m)
{
    int i;
    m->nonce = R32(b);
    m->raceId = R32(b);
    m->slot = (uint8_t)R8(b);
    m->numSlots = (uint8_t)R8(b);
    m->started = (uint8_t)R8(b);
    m->token = R32(b);
    m->serverTick = (int32_t)R32(b);
    if (!b->ok || m->numSlots < 1 || m->numSlots > kNetMaxSlots || (m->slot >= m->numSlots && m->slot != kNetSpectator)
        || m->serverTick < -1) {
        return 0;
    }
    for (i = 0; i < m->numSlots; i++) {
        m->slotRider[i] = (uint8_t)R8(b);
        if (m->slotRider[i] >= kNetMaxSlots) {
            return 0;
        }
    }
    m->descLen = (uint16_t)R16(b);
    m->partOffset = (uint16_t)R16(b);
    m->partLen = (uint16_t)R16(b);
    if (!b->ok || m->descLen >= kNetMaxDesc || m->partLen > kNetDescPart || m->partOffset % kNetDescPart
        || m->partOffset + m->partLen > m->descLen || !Room(b, m->partLen, 0)) {
        return 0;
    }
    memcpy(m->desc + m->partOffset, b->p + b->pos, m->partLen);
    m->desc[m->descLen] = 0;
    b->pos += m->partLen;
    return 1;
}

int PcNetWriteReject(PcNetBuf* b, const PcNetClock* c, const PcNetRejectMsg* m)
{
    WHead(b, kNetMsgReject, c);
    W32(b, m->nonce);
    W8(b, (unsigned int)m->reason);
    W32(b, m->buildId);
    W32(b, m->dataHash);
    W32(b, m->tablesHash);
    return Done(b);
}

int PcNetReadReject(PcNetBuf* b, PcNetRejectMsg* m)
{
    m->nonce = R32(b);
    m->reason = (int)R8(b);
    m->buildId = R32(b);
    m->dataHash = R32(b);
    m->tablesHash = R32(b);
    return b->ok;
}

int PcNetWriteReady(PcNetBuf* b, const PcNetClock* c)
{
    return PcNetWriteReadyHeat(b, c, 1);
}

int PcNetWriteReadyHeat(PcNetBuf* b, const PcNetClock* c, int heat)
{
    WHead(b, kNetMsgReady, c);
    W8(b, (unsigned int)heat);
    return Done(b);
}

int PcNetReadReady(PcNetBuf* b, int* heat)
{
    *heat = b->pos < b->len ? (int)R8(b) : 1;
    return b->ok;
}

int PcNetWriteEndReq(PcNetBuf* b, const PcNetClock* c)
{
    WHead(b, kNetMsgEndReq, c);
    return Done(b);
}

int PcNetWriteRestartReq(PcNetBuf* b, const PcNetClock* c, int stage)
{
    WHead(b, kNetMsgRestartReq, c);
    W32(b, (uint32_t)stage);
    return Done(b);
}

int PcNetReadRestartReq(PcNetBuf* b, int* stage)
{
    *stage = (int)R32(b);
    return b->ok;
}

int PcNetWriteStart(PcNetBuf* b, const PcNetClock* c, const PcNetStartMsg* m)
{
    WHead(b, kNetMsgStart, c);
    W32(b, m->startUs);
    W32(b, m->periodNs);
    W8(b, m->late);
    W8(b, m->heat);
    W32(b, (uint32_t)m->firstTick);
    return Done(b);
}

int PcNetReadStart(PcNetBuf* b, PcNetStartMsg* m)
{
    m->startUs = R32(b);
    m->periodNs = R32(b);
    m->late = (uint8_t)R8(b);
    m->heat = (uint8_t)R8(b);
    m->firstTick = (int32_t)R32(b);
    if (!m->heat)
        m->heat = 1;
    return b->ok && m->periodNs >= 1000000u && m->periodNs <= 100000000u && m->firstTick >= 0;
}

int PcNetWriteBye(PcNetBuf* b, const PcNetClock* c, int reason)
{
    WHead(b, kNetMsgBye, c);
    W8(b, (unsigned int)reason);
    return Done(b);
}

int PcNetReadBye(PcNetBuf* b, int* reason)
{
    *reason = (int)R8(b);
    return b->ok;
}

int PcNetWriteInput(PcNetBuf* b, const PcNetClock* c, PcNetInputMsg* m)
{
    int i, countPos, fit;
    WHead(b, kNetMsgInput, c);
    W32(b, (uint32_t)m->frameAck);
    W32(b, (uint32_t)m->simTick);
    W32(b, (uint32_t)m->firstTick);
    countPos = b->pos;
    W8(b, 0);
    if (!b->ok) {
        return 0;
    }
    for (i = 0, fit = 0; i < m->count; i++) {
        int before = b->pos;
        WPad(b, &m->pad[i]);
        if (!b->ok) {
            b->ok = 1;
            b->pos = before;
            break;
        }
        fit++;
    }
    m->count = (uint8_t)fit;
    b->p[countPos] = (unsigned char)fit;
    return Done(b);
}

int PcNetReadInput(PcNetBuf* b, PcNetInputMsg* m)
{
    int i;
    m->frameAck = (int32_t)R32(b);
    m->simTick = (int32_t)R32(b);
    m->firstTick = (int32_t)R32(b);
    m->count = (uint8_t)R8(b);
    if (!b->ok || m->count > kNetMaxRun || m->firstTick < 0 || m->frameAck < -1) {
        return 0;
    }
    for (i = 0; i < m->count; i++) {
        RPad(b, &m->pad[i]);
    }
    return b->ok;
}

int PcNetWriteFrame(PcNetBuf* b, const PcNetClock* c, PcNetFrameMsg* m)
{
    int i, s, countPos, fit;
    WHead(b, kNetMsgFrame, c);
    W32(b, (uint32_t)m->inputAck);
    W32(b, (uint32_t)m->serverTick);
    W16(b, (uint16_t)m->earlyMean);
    W16(b, (uint16_t)m->earlySpread);
    W8(b, m->numSlots);
    W8(b, m->endFlag);
    W32(b, (uint32_t)m->endTick);
    W32(b, (uint32_t)m->ctrlFrom);
    W8(b, m->numHashes);
    for (i = 0; i < m->numHashes; i++) {
        W32(b, (uint32_t)m->hashTick[i]);
        W64(b, m->hash[i]);
    }
    W32(b, (uint32_t)m->firstTick);
    countPos = b->pos;
    W8(b, 0);
    if (!b->ok) {
        return 0;
    }
    for (i = 0, fit = 0; i < m->count; i++) {
        int before = b->pos;
        for (s = 0; s < m->numSlots; s++) {
            W8(b, m->frame[i].flags[s]);
            WPad(b, &m->frame[i].pad[s]);
        }
        if (!b->ok) {
            b->ok = 1;
            b->pos = before;
            break;
        }
        fit++;
    }
    m->count = (uint8_t)fit;
    b->p[countPos] = (unsigned char)fit;
    return Done(b);
}

int PcNetReadFrame(PcNetBuf* b, PcNetFrameMsg* m)
{
    int i, s;
    m->inputAck = (int32_t)R32(b);
    m->serverTick = (int32_t)R32(b);
    m->earlyMean = (int16_t)R16(b);
    m->earlySpread = (int16_t)R16(b);
    m->numSlots = (uint8_t)R8(b);
    m->endFlag = (uint8_t)R8(b);
    m->endTick = (int32_t)R32(b);
    m->ctrlFrom = (int32_t)R32(b);
    m->numHashes = (uint8_t)R8(b);
    if (!b->ok || m->numSlots < 1 || m->numSlots > kNetMaxSlots || m->numHashes > 4 || m->ctrlFrom < kNetCtrlSpectate) {
        return 0;
    }
    for (i = 0; i < m->numHashes; i++) {
        m->hashTick[i] = (int32_t)R32(b);
        m->hash[i] = R64(b);
    }
    m->firstTick = (int32_t)R32(b);
    m->count = (uint8_t)R8(b);
    if (!b->ok || m->count > kNetMaxRun || m->firstTick < 0) {
        return 0;
    }
    for (i = 0; i < m->count; i++) {
        m->frame[i].tick = m->firstTick + i;
        for (s = 0; s < m->numSlots; s++) {
            m->frame[i].flags[s] = (uint8_t)R8(b);
            RPad(b, &m->frame[i].pad[s]);
        }
    }
    return b->ok;
}

int PcNetWriteCaughtUp(PcNetBuf* b, const PcNetClock* c, int32_t simTick)
{
    WHead(b, kNetMsgCaughtUp, c);
    W32(b, (uint32_t)simTick);
    return Done(b);
}

int PcNetReadCaughtUp(PcNetBuf* b, int32_t* simTick)
{
    *simTick = (int32_t)R32(b);
    return b->ok && *simTick >= 0;
}

int PcNetWriteDesync(PcNetBuf* b, const PcNetClock* c, const PcNetDesyncMsg* m)
{
    int i;
    WHead(b, kNetMsgDesync, c);
    W32(b, (uint32_t)m->tick);
    W64(b, m->mask);
    W8(b, m->numGroups);
    for (i = 0; i < m->numGroups; i++) {
        W32(b, m->groups[i]);
    }
    return Done(b);
}

int PcNetReadDesync(PcNetBuf* b, PcNetDesyncMsg* m)
{
    int i;
    m->tick = (int32_t)R32(b);
    m->mask = R64(b);
    m->numGroups = (uint8_t)R8(b);
    if (!b->ok || m->tick < 0 || m->numGroups > kNetMaxGroups) {
        return 0;
    }
    for (i = 0; i < m->numGroups; i++) {
        m->groups[i] = R32(b);
    }
    return b->ok;
}

int PcNetWriteLoading(PcNetBuf* b, const PcNetClock* c, int percent)
{
    WHead(b, kNetMsgLoading, c);
    W8(b, (unsigned int)(percent < 0 ? 0 : percent > kNetLoadReady ? kNetLoadReady : percent));
    return Done(b);
}

int PcNetReadLoading(PcNetBuf* b, int* percent)
{
    *percent = (int)R8(b);
    return b->ok && *percent <= kNetLoadReady;  // round OL3: 101, loaded (at the loading screen until the go)
}

int PcNetWriteLoadState(PcNetBuf* b, const PcNetClock* c, const PcNetLoadStateMsg* m)
{
    int i;
    WHead(b, kNetMsgLoadState, c);
    W8(b, m->numSlots);
    for (i = 0; i < m->numSlots && i < kNetMaxSlots; i++) {
        W8(b, m->state[i]);
        W16(b, m->pingMs[i]);       // round LS (protocol 13)
    }
    W16(b, m->deadlineMs);
    return Done(b);
}

int PcNetReadLoadState(PcNetBuf* b, PcNetLoadStateMsg* m)
{
    int i;
    m->numSlots = (uint8_t)R8(b);
    if (!b->ok || m->numSlots > kNetMaxSlots) {
        return 0;
    }
    for (i = 0; i < m->numSlots; i++) {
        m->state[i] = (uint8_t)R8(b);
        m->pingMs[i] = (uint16_t)R16(b);
    }
    m->deadlineMs = (uint16_t)R16(b);
    return b->ok;
}

int PcNetWriteGo(PcNetBuf* b, const PcNetClock* c, const PcNetGoMsg* m)
{
    WHead(b, kNetMsgGo, c);
    W32(b, m->goUs);
    W8(b, m->why);
    return Done(b);
}

int PcNetReadGo(PcNetBuf* b, PcNetGoMsg* m)
{
    m->goUs = R32(b);
    m->why = (uint8_t)R8(b);
    return b->ok && m->why <= kNetGoStall;
}

int PcNetWriteWatch(PcNetBuf* b, const PcNetClock* c, int rider)
{
    WHead(b, kNetMsgWatch, c);
    W8(b, (unsigned int)(rider >= 0 && rider < kNetRiders ? rider : 0xFF));
    return Done(b);
}

int PcNetReadWatch(PcNetBuf* b, int* rider)
{
    int r = (int)R8(b);
    *rider = r < kNetRiders ? r : -1;
    return b->ok && (r < kNetRiders || r == 0xFF);
}

int PcNetWriteWatchers(PcNetBuf* b, const PcNetClock* c, const uint8_t* counts)
{
    int i;
    WHead(b, kNetMsgWatchers, c);
    W8(b, kNetRiders);
    for (i = 0; i < kNetRiders; i++) {
        W8(b, counts[i]);
    }
    return Done(b);
}

int PcNetReadWatchers(PcNetBuf* b, uint8_t* counts)
{
    int i, n = (int)R8(b);
    if (!b->ok || n != kNetRiders) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        counts[i] = (uint8_t)R8(b);
    }
    return b->ok;
}

int PcNetWriteCareer(PcNetBuf* b, const PcNetClock* c, const PcNetCareerMsg* m)
{
    WHead(b, kNetMsgCareer, c);
    W8(b, m->kind);
    W16(b, m->arg);
    W16(b, m->seq);
    W32(b, (uint32_t)m->tick);
    return Done(b);
}

int PcNetReadCareer(PcNetBuf* b, PcNetCareerMsg* m)
{
    m->kind = (uint8_t)R8(b);
    m->arg = (uint16_t)R16(b);
    m->seq = (uint16_t)R16(b);
    m->tick = (int32_t)R32(b);
    return b->ok;
}

int PcNetWriteJoin(PcNetBuf* b, const PcNetClock* c, const PcNetJoinMsg* m)
{
    WHead(b, kNetMsgJoin, c);
    W8(b, m->kind);
    W8(b, m->slot);
    W8(b, m->stream);
    W8(b, m->flags);
    W32(b, m->a);
    W32(b, m->b);
    W64(b, m->bits);
    W16(b, m->len <= kNetJoinPart ? m->len : 0);
    WBytes(b, m->data, m->len <= kNetJoinPart ? m->len : 0);
    return Done(b);
}

int PcNetReadJoin(PcNetBuf* b, PcNetJoinMsg* m)
{
    m->kind = (uint8_t)R8(b);
    m->slot = (uint8_t)R8(b);
    m->stream = (uint8_t)R8(b);
    m->flags = (uint8_t)R8(b);
    m->a = R32(b);
    m->b = R32(b);
    m->bits = R64(b);
    m->len = (uint16_t)R16(b);
    if (!b->ok || m->len > kNetJoinPart || !Room(b, m->len, 0)) {
        return 0;
    }
    memcpy(m->data, b->p + b->pos, m->len);
    b->pos += m->len;
    return b->ok;
}

uint32_t PcNetFnv32(const void* data, int n, uint32_t seed)
{
    const unsigned char* p = (const unsigned char*)data;
    uint32_t h = seed ? seed : 2166136261u;
    int i;
    for (i = 0; i < n; i++) {
        h = (h ^ p[i]) * 16777619u;
    }
    return h;
}
