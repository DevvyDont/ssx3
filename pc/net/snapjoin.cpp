// pc/net/snapjoin.cpp: a co-op career's snapshot join (round K12b; pc/net/snapjoin.h, docs/online/CTM3_TECH.md 5.6).
//
// Host build only. The server relays the joiner's and the partner's streams (it reads none of their bytes) and keeps
// the world's commit list; the joiner and the partner exchange four streams through it, each in kNetJoinPart parts
// with acknowledgements end to end:
//   1 HELLO  joiner -> partner: the set's ranges, the section table, the commits replayed, its blocks' hashes
//   2 DIFF   partner -> joiner: the snapshot's ticks and pads, the partner's blocks' hashes
//   3 CHUNKS joiner -> partner: the 16-byte chunks' hashes of the blocks that differ
//   4 DATA   partner -> joiner: per differing block, its differing chunks: bytes, a zero or a copy of a joiner chunk
// A block is 4 KB of the rollback set: the set's ranges after the arena first (4 KB apart from each range's start; the
// last one short), then the arena's pages. Free section memory (a free block, a block's tail past its fill) is masked:
// zero in every hash, never sent, never written.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "visualfx/renderstateman.h"
#include "worldpainter/worldpainterquery.h"
#include "ai/ai.h"
#include "main/game.h"
#include "bx/bigfile.h"
#include "world/world.h"
#include "world/ps2chunkresolve.h"
#include "world/worldcache.h"
#pragma clang diagnostic pop

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/arena.h"
#include "../../host/plat/hostlog.h"
#include "../ctm/ctm.h"
#include "../ctm/world.h"
#include "../ctm/coopmission.h"
#include "../ctm/record.h"
#include "freeride.h"
#include "protocol.h"
#include "race.h"
#include "ptrshape.h"
#include "rollback.h"
#include "session.h"
#include "snapjoin.h"
#include "heapbase.h"
#include "marathon.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern "C" void* malloc(unsigned int n);
extern "C" void* realloc(void* p, unsigned int n);
extern "C" void* calloc(unsigned int n, unsigned int size);
extern "C" void free(void* p);
extern "C" int PcNetServerSlotState(int slot);              // pc/net/netgame.cpp
extern "C" int PlatHostObjectRanges(unsigned int (*r)[2], int max);     // host/plat/hostobj.cpp
extern "C" unsigned long long HostMonotonicNs(void);
extern "C" unsigned long long PcNetGlueHash(struct cGame* game, unsigned int* groups);  // pc/net/netglue.cpp
extern "C" int PcNetServerInstantHash(int tick, unsigned long long* hash);              // pc/net/netgame.cpp
extern "C" void PcPtrTabAnchor(void);                                                   // pc/net/ptrtab_data.c

namespace {

enum {
    kPage = 4096,
    kChunk = 16,
    kChunks = kPage / kChunk,       // 256 chunks a block
    kHello = 1, kDiff = 2, kChunkHashes = 3, kData = 4,
    kMaxD = 4096,                   // blocks that may differ (16 MB): more is no join (the regroup)
    kMaxSec = 1024,                 // section blocks
    kMaxCommits = 1024,
    kWindow = 64,                   // parts in flight
    kBurst = 24,                    // parts sent a frame at most
    kResendMs = 300,
    kJoinMs = 90000,                // the server: a join's time from the connect (SSX3_NET_SNAPJOIN_MS)
    kWaitMs = 15000,                // the partner: a snapshot that fits, at most this long
    kLodgeTicks = 14400,            // round LODGE1: a lodge visit's longest (4 minutes; 3 took 77 s to catch up
                                    // on a busy PC, a regroup is ten seconds): past it, the regroup
    kRelayCap = 64 << 20            // the server: bytes relayed for one join, at most
};
enum { kGive = 5 };                 // (the server's own stream: round LODGE1)
const unsigned int kMagicHello = 0x4842324Bu, kMagicDiff = 0x4442324Bu, kMagicChunks = 0x4342324Bu,
                   kMagicData = 0x5442324Bu;    // "K2BH", "K2BD", "K2BC", "K2BT"
const unsigned int kStreamCap[6] = {0, 4u << 20, 4u << 20, kMaxD * 2048u + 64u, 24u << 20, 256u << 10};

/** Why a join failed (the logs; JOIN FAIL's a). */
enum Why {
    kWhyNone, kWhyTimeout, kWhyRanges, kWhySections, kWhyCommits, kWhyNoSnapshot, kWhyTooMany, kWhyFormat,
    kWhyBounds, kWhySectionBytes, kWhyHash, kWhyApply, kWhyServer, kWhyGone, kWhyForced, kWhyStateHash, kWhyPointer,
    kWhyNoTable, kWhyCount
};
const char* const kWhyText[kWhyCount] = {
    "none", "the time ran out", "the rollback sets differ", "the section tables differ", "the commit list",
    "no snapshot fits", "too many blocks differ", "a malformed stream", "an index or length out of bounds",
    "bytes in unmodified section memory (disc bytes)", "a block's hash after the exchange", "the restore",
    "the server refused", "the partner left", "forced (SSX3_NET_SNAPJOIN_FAIL)",
    "the state hash at the restored tick is not the server's", "a received word's pointer shape",
    "this executable's pointer table"};

const char* WhyText(unsigned int w)
{
    return w < kWhyCount ? kWhyText[w] : "unknown";
}

uint32_t Mix32(uint32_t h)
{
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    return h ^ (h >> 16);
}

/** A 16-byte chunk's hash (the exchange's; a block's hash checks the result). */
uint32_t ChunkHash(const unsigned char* p)
{
    uint32_t w[4];
    memcpy(w, p, sizeof w);
    return Mix32(w[0] ^ Mix32(w[1] ^ Mix32(w[2] ^ Mix32(w[3] ^ 0x9E3779B9u))));
}

/**
 * A 16-byte chunk's 64-bit hash (the exchange's chunk hashes: a copy instruction names a chunk by it, and 32 bits
 * matched one of the joiner's ~90,000 chunks by chance about once a join).
 */
uint64_t ChunkHash64(const unsigned char* p)
{
    uint32_t w[4];
    memcpy(w, p, sizeof w);
    const uint32_t b = Mix32(w[3] ^ Mix32(w[2] ^ Mix32(w[1] ^ Mix32(w[0] ^ 0x85EBCA6Bu))));
    return (uint64_t)ChunkHash(p) | (uint64_t)b << 32;
}

// ---- byte streams (relayed through the server) ---------------------------------------------------------------------

struct Tx {
    int on, stream, dest;
    unsigned char* buf;
    unsigned int len, parts, base, inFlight;
    unsigned char* acked;
    uint64_t* sentNs;
    uint64_t bytes;
};

struct Rx {
    int on, stream, done, dirty;
    unsigned char* buf;
    unsigned int len, parts, haveN;
    unsigned char* have;
};

void TxFree(Tx* t)
{
    free(t->buf);
    free(t->acked);
    free(t->sentNs);
    memset(t, 0, sizeof *t);
}

void RxFree(Rx* r)
{
    free(r->buf);
    free(r->have);
    memset(r, 0, sizeof *r);
}

/** Starts stream @p stream to slot @p dest with @p buf (taken: freed with the stream). */
void TxStart(Tx* t, int stream, int dest, unsigned char* buf, unsigned int len)
{
    TxFree(t);
    t->on = 1;
    t->stream = stream;
    t->dest = dest;
    t->buf = buf;
    t->len = len;
    t->parts = (len + kNetJoinPart - 1) / kNetJoinPart;
    t->acked = (unsigned char*)calloc(t->parts + 1, 1);
    t->sentNs = (uint64_t*)calloc(t->parts + 1, sizeof *t->sentNs);
}

int TxDone(const Tx* t)
{
    return t->on && t->base >= t->parts;
}

/** Sends what is due of @p t (new parts, parts unacknowledged past kResendMs) to the server for @p t->dest; the
 *  server's own (@p c null: round LODGE1's kGive) from @p s to its slot @p t->dest. */
void TxPump(PcNetClient* c, Tx* t, int attempt, uint64_t now, PcNetServer* s = 0)
{
    if (!t->on || TxDone(t))
        return;
    static PcNetJoinMsg m;
    unsigned int sent = 0, flight = 0;
    for (unsigned int i = t->base; i < t->parts && i < t->base + kWindow * 4; i++)
        flight += !t->acked[i] && t->sentNs[i] && now - t->sentNs[i] < (uint64_t)kResendMs * 1000000ull;
    for (unsigned int i = t->base; i < t->parts && sent < kBurst && flight < kWindow; i++) {
        if (t->acked[i] || (t->sentNs[i] && now - t->sentNs[i] < (uint64_t)kResendMs * 1000000ull))
            continue;
        memset(&m, 0, sizeof m - sizeof m.data);
        m.kind = kNetJoinData;
        m.slot = (uint8_t)(s ? kNetJoinServer : t->dest);
        m.stream = (uint8_t)t->stream;
        m.flags = (uint8_t)attempt;
        m.a = t->len;
        m.b = i * kNetJoinPart;
        m.len = (uint16_t)(t->len - m.b < kNetJoinPart ? t->len - m.b : kNetJoinPart);
        memcpy(m.data, t->buf + m.b, m.len);
        if (s)
            PcNetServerSendJoin(s, t->dest, &m, now);
        else
            PcNetClientSendJoin(c, &m, now);
        t->sentNs[i] = now;
        t->bytes += m.len;
        sent++;
        flight++;
    }
}

void TxAck(Tx* t, const PcNetJoinMsg* m)
{
    if (!t->on || m->stream != t->stream)
        return;
    for (unsigned int i = t->base; i < m->a && i < t->parts; i++)
        t->acked[i] = 1;
    for (unsigned int b = 0; b < 64; b++)
        if (m->bits >> b & 1 && m->a + 1 + b < t->parts)
            t->acked[m->a + 1 + b] = 1;
    while (t->base < t->parts && t->acked[t->base])
        t->base++;
}

/** A part of stream @p m->stream: kept (bounded). @return 0 a malformed part (the join fails) */
int RxTake(Rx* r, const PcNetJoinMsg* m)
{
    if (m->stream < 1 || m->stream > 5 || m->a == 0 || m->a > kStreamCap[m->stream])
        return 0;
    if (!r->on || r->stream != m->stream) {
        RxFree(r);
        r->on = 1;
        r->stream = m->stream;
        r->len = m->a;
        r->parts = (m->a + kNetJoinPart - 1) / kNetJoinPart;
        r->buf = (unsigned char*)malloc(r->len);
        r->have = (unsigned char*)calloc(r->parts, 1);
        if (!r->buf || !r->have)
            return 0;
    }
    if (m->a != r->len || m->b % kNetJoinPart || m->b >= r->len)
        return 0;
    const unsigned int i = m->b / kNetJoinPart;
    const unsigned int want = r->len - m->b < kNetJoinPart ? r->len - m->b : kNetJoinPart;
    if (m->len != want)
        return 0;
    r->dirty = 1;
    if (!r->have[i]) {
        memcpy(r->buf + m->b, m->data, m->len);
        r->have[i] = 1;
        r->haveN++;
        r->done = r->haveN == r->parts;
    }
    return 1;
}

/** The acknowledgement of @p r's parts held (once a frame after a part came). */
void RxAck(PcNetClient* c, Rx* r, int dest, int attempt, uint64_t now)
{
    if (!r->on || !r->dirty)
        return;
    r->dirty = 0;
    static PcNetJoinMsg m;
    memset(&m, 0, sizeof m - sizeof m.data);
    m.kind = kNetJoinAck;
    m.slot = (uint8_t)dest;
    m.stream = (uint8_t)r->stream;
    m.flags = (uint8_t)attempt;
    unsigned int a = 0;
    while (a < r->parts && r->have[a])
        a++;
    m.a = a;
    for (unsigned int b = 0; b < 64 && a + 1 + b < r->parts; b++)
        m.bits |= (uint64_t)r->have[a + 1 + b] << b;
    PcNetClientSendJoin(c, &m, now);
}

// ---- the set's blocks, the section table, the masks ----------------------------------------------------------------

struct SecBlock {
    unsigned int base, size, fill, flags;   // flags: 1 active | (section + 1) << 8
};

struct Layout {
    PcJoinSet set;
    unsigned int nOther;            // blocks of ranges 1 ..
    unsigned int otherFirst[kPcJoinMaxRanges];  // each range's first block
    SecBlock sec[kMaxSec];
    int nsec;
    unsigned int mask[2 * kMaxSec][2];  // free section memory, by address
    int nmask;
};

/** The section blocks of the world's three pools (the joiner's and the partner's must be the same). */
int SectionTable(cGame* game, SecBlock* out, int max)
{
    const cWorldCache* wc = game && game->World ? game->World->m_pWorldCache : 0;
    const cWorldMemoryMan* mm = wc ? wc->m_pWorldMemMan : 0;
    int n = 0;
    if (!mm)
        return 0;
    for (int a = 0; a < 3; a++) {
        const cWorldBlockAllocator& ba = mm->m_BlockAllocator[a];
        for (unsigned int j = 0; ba.m_pBlockArray && j < ba.m_uiTotalBlocks && n < max; j++) {
            const tWorldMemBlock& b = ba.m_pBlockArray[j];
            SecBlock& e = out[n++];
            e.base = (unsigned int)(unsigned long)b.pBaseMem;
            e.size = (unsigned int)b.iBaseSize;
            e.fill = b.bActive ? (unsigned int)b.iOffset : 0;
            e.flags = b.bActive ? 1 : 0;
        }
    }
    for (int sec = 0; sec < 64; sec++) {
        const cSectionBlockAllocator* sa = mm->m_pSectionAllocator[sec];
        int guard = 0;
        for (const tWorldMemBlock* b = sa ? sa->m_pAllocBlocks : 0; b && guard++ < kMaxSec; b = b->pNext)
            for (int i = 0; i < n; i++)
                if (out[i].base == (unsigned int)(unsigned long)b->pBaseMem)
                    out[i].flags = (out[i].flags & 0xFF) | (unsigned int)(sec + 1) << 8;
    }
    return n;
}

/** Sorts the masks by address (insertion: a few hundred, nearly in order already). */
void SortMasks(unsigned int (*m)[2], int n)
{
    for (int i = 1; i < n; i++) {
        const unsigned int lo = m[i][0], hi = m[i][1];
        int j = i;
        for (; j > 0 && m[j - 1][0] > lo; j--) {
            m[j][0] = m[j - 1][0];
            m[j][1] = m[j - 1][1];
        }
        m[j][0] = lo;
        m[j][1] = hi;
    }
}

/** The layout: the set, its blocks, the section table and the masks it implies. @return 0 no join possible here */
int LayoutBuild(cGame* game, Layout* l)
{
    memset(l, 0, sizeof *l);
    if (!PcRollbackJoinSet(game, &l->set))
        return 0;
    for (int r = 1; r < l->set.nset; r++) {
        l->otherFirst[r] = l->nOther;
        l->nOther += (l->set.hi[r] - l->set.lo[r] + kPage - 1) / kPage;
    }
    l->nsec = SectionTable(game, l->sec, kMaxSec);
    for (int i = 0; i < l->nsec; i++) {
        const SecBlock& e = l->sec[i];
        const unsigned int from = e.flags & 1 ? e.base + e.fill : e.base;
        if (from < e.base + e.size && l->nmask < 2 * kMaxSec) {
            l->mask[l->nmask][0] = from;
            l->mask[l->nmask][1] = e.base + e.size;
            l->nmask++;
        }
    }
    SortMasks(l->mask, l->nmask);
    return 1;
}

/** Block @p b's address and length (@p arenaPages: the arena's pages counted). @return 0 none */
int BlockAt(const Layout* l, unsigned int b, unsigned int* addr, unsigned int* len)
{
    if (b < l->nOther) {
        int r = l->set.nset - 1;
        while (r > 1 && l->otherFirst[r] > b)
            r--;
        *addr = l->set.lo[r] + (b - l->otherFirst[r]) * kPage;
        *len = l->set.hi[r] - *addr < kPage ? l->set.hi[r] - *addr : kPage;
        return 1;
    }
    *addr = l->set.lo[0] + (b - l->nOther) * kPage;
    *len = kPage;
    return *addr >= l->set.lo[0] && *addr + kPage <= l->set.arenaLimit;
}

/** The first mask entry ending past @p addr. */
int MaskFrom(const Layout* l, unsigned int addr)
{
    int lo = 0, hi = l->nmask;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (l->mask[mid][1] <= addr)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

/** True when a mask covers part of [addr, addr + len). */
int Masked(const Layout* l, unsigned int addr, unsigned int len)
{
    const int i = MaskFrom(l, addr);
    return i < l->nmask && l->mask[i][0] < addr + len;
}

/** True when masks cover all of [addr, addr + len). */
int AllMasked(const Layout* l, unsigned int addr, unsigned int len)
{
    unsigned int at = addr;
    for (int i = MaskFrom(l, addr); i < l->nmask && at < addr + len; i++) {
        if (l->mask[i][0] > at)
            return 0;
        at = l->mask[i][1];
    }
    return at >= addr + len;
}

/** @p src's block at @p addr (@p len bytes) into @p page: masked bytes and the tail zero. */
void MaskedCopy(const Layout* l, char* page, const char* src, unsigned int addr, unsigned int len)
{
    if (src && src != page)
        memcpy(page, src, len);
    else if (!src)
        memset(page, 0, len);
    if (len < kPage)
        memset(page + len, 0, kPage - len);
    for (int i = MaskFrom(l, addr); i < l->nmask && l->mask[i][0] < addr + len; i++) {
        const unsigned int a = l->mask[i][0] > addr ? l->mask[i][0] : addr;
        const unsigned int e = l->mask[i][1] < addr + len ? l->mask[i][1] : addr + len;
        memset(page + (a - addr), 0, e - a);
    }
}

unsigned int ZeroHash()
{
    static unsigned int h, have;
    if (!have) {
        static char z[kPage];
        h = PlatPageHash(z);
        have = 1;
    }
    return h;
}

// ---- little-endian packing -----------------------------------------------------------------------------------------

struct Out {
    unsigned char* p;
    unsigned int n, cap;
    int ok;
};

void Put(Out* o, const void* d, unsigned int n)
{
    if (!o->ok)
        return;
    if (o->n + n > o->cap) {
        unsigned int cap = o->cap ? o->cap : 65536;
        while (cap < o->n + n)
            cap *= 2;
        unsigned char* p = (unsigned char*)realloc(o->p, cap);
        if (!p) {
            o->ok = 0;
            return;
        }
        o->p = p;
        o->cap = cap;
    }
    memcpy(o->p + o->n, d, n);
    o->n += n;
}

void Put32(Out* o, unsigned int v)
{
    Put(o, &v, 4);
}

struct In {
    const unsigned char* p;
    unsigned int n, at;
    int ok;
};

unsigned int Get32(In* in)
{
    unsigned int v = 0;
    if (in->ok && in->at + 4 <= in->n) {
        memcpy(&v, in->p + in->at, 4);
        in->at += 4;
    } else {
        in->ok = 0;
    }
    return v;
}

const unsigned char* GetBytes(In* in, unsigned int n)
{
    if (!in->ok || n > in->n - in->at) {
        in->ok = 0;
        return 0;
    }
    const unsigned char* p = in->p + in->at;
    in->at += n;
    return p;
}

int SameLayout(const Layout* a, In* in, unsigned int* why)
{
    const unsigned int nset = Get32(in);
    if (!in->ok || (int)nset != a->set.nset) {
        *why = kWhyRanges;
        return 0;
    }
    int same = 1;
    for (unsigned int i = 0; i < nset; i++) {
        const unsigned int lo = Get32(in), hi = Get32(in);
        same &= lo == a->set.lo[i] && (i == 0 || hi == a->set.hi[i]);
    }
    if (!in->ok || !same) {
        *why = kWhyRanges;
        return 0;
    }
    return 1;
}

// ---- the server ----------------------------------------------------------------------------------------------------

struct SrvJoin {
    int own;                        // round LODGE1: a rider back from its lodge, on its own snapshot: nothing relayed
    int phase;                      // kPcSnapJoin*
    int partner;
    uint64_t relayed;
    uint64_t doneNs;
    int listed;                     // (the commit list's count logged)
};
SrvJoin sSrv[kNetMaxSlots];
PcNetServer* gSrv;

int JoinMs()
{
    const char* e = getenv("SSX3_NET_SNAPJOIN_MS");
    return e && atoi(e) > 0 ? atoi(e) : kJoinMs;
}

void SrvFail(PcNetServer* s, int slot, unsigned int why, const char* who, uint64_t now)
{
    SrvJoin& j = sSrv[slot];
    if (j.phase == kPcSnapJoinFailed)
        return;
    const int partner = j.partner;
    j.phase = kPcSnapJoinFailed;
    PcNetServerJoinEnd(s, slot, -1, now);
    HostLog("ctm", "snapjoin: slot %d's snapshot join failed (%s, %s): the regroup", slot, WhyText(why), who);
    static PcNetJoinMsg m;
    memset(&m, 0, sizeof m - sizeof m.data);
    m.kind = kNetJoinFail;
    m.a = why;
    m.slot = kNetJoinServer;
    PcNetServerSendJoin(s, slot, &m, now);
    if (partner >= 0)
        PcNetServerSendJoin(s, partner, &m, now);
}

/**
 * Round LODGE1: what the server itself tells a co-op client for a rider's return from its lodge (stream kGive): the
 * career the visit left it (to both games, the hub's), and to the one that returns the scheduled commands after its
 * snapshot's tick. Items of 32-bit words: kind, then the career's rider, visit, size and bytes, or the command's four.
 */
struct Give {
    Tx tx;
    int n;                          // the streams begun (their number is the messages' flags)
    unsigned char* next;            // what waits for the one under way
    unsigned int nextLen;
    int careers[2];                 // each rider's newest visit told to this slot
    uint64_t sinceNs;
} sGive[kNetMaxSlots];
enum { kGiveCareer = 1, kGiveCmd = 2, kGiveMs = 20000, kMaxCmds = 512 };

void GiveAdd(int slot, const unsigned int* w, int words, const void* bytes, unsigned int n)
{
    Give& g = sGive[slot];
    const unsigned int len = g.nextLen + 4u * words + ((n + 3) & ~3u);
    unsigned char* b = len <= kStreamCap[kGive] ? (unsigned char*)realloc(g.next, len) : 0;
    if (!b)
        return;                     // (never held: the return's time runs out: the regroup)
    memset(b + g.nextLen, 0, len - g.nextLen);
    memcpy(b + g.nextLen, w, 4u * words);
    if (n)
        memcpy(b + g.nextLen + 4u * words, bytes, n);
    g.next = b;
    g.nextLen = len;
}

/** Rider @p p's visit @p ver to slot @p slot. */
void GiveCareer(int slot, int p, int ver)
{
    static unsigned char file[kPcCtmFileMax];
    const unsigned int n = PcCtmSwapFile(p, ver, file);
    const unsigned int w[4] = {kGiveCareer, (unsigned int)p, (unsigned int)ver, n};
    if (!n || slot < 0 || slot >= kNetMaxSlots)
        return;
    GiveAdd(slot, w, 4, file, n);
    sGive[slot].careers[p] = ver;
}

int GiveHeld(int slot)
{
    return !sGive[slot].next && (!sGive[slot].tx.on || TxDone(&sGive[slot].tx));
}

/** A client: what the server told it (Give). A malformed or unfit career is not acknowledged: a regroup. */
struct Given {
    Rx rx;
    int flags, bad;
} sGiven;

/** The joiner whose partner slot @p slot is (-1 none). */
int JoinerOf(int slot)
{
    for (int i = 0; i < kNetMaxSlots; i++)
        if (sSrv[i].phase == kPcSnapJoinJoining && sSrv[i].partner == slot)
            return i;
    return -1;
}

// ---- the joiner ----------------------------------------------------------------------------------------------------

enum JPhase { kJOff, kJCommits, kJReplay, kJHello, kJChunks, kJApply, kJDone, kJFinished, kJFailed };

struct Joiner {
    int phase, attempt, partner;
    uint64_t phaseNs, reqNs, startNs, doneNs;
    unsigned int total, have;       // the commit list
    int listed;                     // (the server's answer came: a world with no commit yet has none)
    int own;                        // round LODGE1: from this process's own snapshot (sOwn), not the partner's
    int commitAi[kMaxCommits];
    unsigned long long commitMask[kMaxCommits];
    Layout lay;
    unsigned int nMy, *myHash;      // its blocks' hashes at the HELLO
    int T, aiT, finT;
    unsigned char pads[kPcRaceSnapBytes];
    unsigned int nP, *pHash;        // the partner's
    unsigned int nd, *d;            // the blocks that differ
    char* orig;                     // their masked contents here (nd pages)
    Tx tx;
    Rx rx;
    uint64_t up, down;
    unsigned int lits, zeros, copies, secLits, refused;
    int failSent;
    unsigned int why;
    unsigned long long stateHash;   // round K12c: the state hash at race tick T after the restore (DONE's bits)
} sJ;

/**
 * This process's section blocks as its own loads left them (a joiner's; PcSnapJoinSectionsLoaded): their used bytes
 * kept (a few MB) so that the chunks it compares and rebuilds from start from its own disc data, never the partner's.
 */
struct LoadRef {
    unsigned int base, fill, flags;
    unsigned char* bytes;
};
LoadRef sLoad[kMaxSec];
int sLoadN;

/** Forgets the section blocks' bytes PcSnapJoinSectionsLoaded kept (the join's end). */
void LoadFree()
{
    for (int k = 0; k < sLoadN; k++)
        free(sLoad[k].bytes);
    sLoadN = 0;
}

/** Puts this process's own load bytes over @p page (block [@p addr, + @p len)) where its section blocks were loaded. */
void LoadOverlay(char* page, unsigned int addr, unsigned int len)
{
    for (int i = 0; i < sLoadN; i++) {
        const unsigned int lo = sLoad[i].base > addr ? sLoad[i].base : addr;
        const unsigned int hi = sLoad[i].base + sLoad[i].fill < addr + len ? sLoad[i].base + sLoad[i].fill : addr + len;
        if (lo < hi)
            memcpy(page + (lo - addr), sLoad[i].bytes + (lo - sLoad[i].base), hi - lo);
    }
}

const LoadRef* LoadOf(unsigned int addr)
{
    for (int i = 0; i < sLoadN; i++)
        if (addr >= sLoad[i].base && addr < sLoad[i].base + sLoad[i].fill)
            return &sLoad[i];
    return 0;
}

/** SSX3_NET_SNAPJOIN_DUMP=DIR (a test's aid): @p n bytes of @p p into DIR/@p name. */
void DebugDump(const char* name, const void* p, unsigned long n)
{
    const char* dir = getenv("SSX3_NET_SNAPJOIN_DUMP");
    char path[512];
    if (!dir || !*dir || snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path)
        return;
    FILE* f = fopen(path, "wb");
    if (f) {
        fwrite(p, 1, n, f);
        fclose(f);
    }
}

int ForcedFail(const char* step)
{
    const char* e = getenv("SSX3_NET_SNAPJOIN_FAIL");
    return e && *e && !strcmp(e, step);
}

/** The join from the partner's memory (K12b): off unless SSX3_NET_SNAPJOIN=1 (tests), on the clients too. */
int PartnerJoins()
{
    const char* e = getenv("SSX3_NET_SNAPJOIN");
    return e && atoi(e) == 1;
}

void JSend(PcNetClient* c, PcNetJoinMsg* m, uint64_t now)
{
    PcNetClientSendJoin(c, m, now);
}

void JFail(PcNetClient* c, unsigned int why, uint64_t now)
{
    if (sJ.phase == kJFailed)
        return;
    HostLog("snapjoin", "the snapshot join failed: %s (the server regroups the riders)", WhyText(why));
    sJ.phase = kJFailed;
    sJ.why = why;
    sJ.phaseNs = now;
    TxFree(&sJ.tx);
    RxFree(&sJ.rx);
    static PcNetJoinMsg m;
    memset(&m, 0, sizeof m - sizeof m.data);
    m.kind = kNetJoinFail;
    m.slot = kNetJoinServer;
    m.a = why;
    JSend(c, &m, now);
    PcNetFreeRideReplayEnd();
    LoadFree();
}

/** Every block's masked hash here (the arena's first @p arenaPages pages). */
unsigned int* JHashes(const Layout* l, unsigned int arenaPages, unsigned int* n)
{
    *n = l->nOther + arenaPages;
    unsigned int* h = (unsigned int*)malloc(*n * 4u + 4u);
    static char page[kPage];
    if (!h)
        return 0;
    PlatPageHashes(l->set.lo[0], arenaPages, h + l->nOther);
    for (unsigned int b = 0; b < *n; b++) {
        unsigned int addr, len;
        if (!BlockAt(l, b, &addr, &len))
            h[b] = ZeroHash();
        else if (b < l->nOther || Masked(l, addr, len)) {
            MaskedCopy(l, page, (const char*)(unsigned long)addr, addr, len);
            h[b] = PlatPageHash(page);
        }
    }
    return h;
}

/**
 * Zeroes the pages of this process's arena past its set (@p from up to the presentation pool) that are not zero
 * already: nothing of the game lives there (dlmalloc's top), and both sides take a block past the hashed ones as
 * zero, so the partner's blocks there that are zero need nothing sent. @return the pages zeroed
 */
unsigned int ZeroPastSet(unsigned int from, unsigned int limit)
{
    unsigned int n = 0;
    for (unsigned int a = from; a + kPage <= limit; a += kPage) {
        const uint64_t* w = (const uint64_t*)(unsigned long)a;
        unsigned int i = 0;
        while (i < kPage / 8 && !w[i])
            i++;
        if (i < kPage / 8) {
            memset((void*)(unsigned long)a, 0, kPage);
            n++;
        }
    }
    return n;
}

void JHello(PcNetClient* c, cGame* game, uint64_t now)
{
    if (!LayoutBuild(game, &sJ.lay)) {
        JFail(c, kWhyRanges, now);
        return;
    }
    const Layout& l = sJ.lay;
    const unsigned int arenaPages = (l.set.hi[0] - l.set.lo[0]) / kPage;
    const unsigned int zeroed = ZeroPastSet(l.set.hi[0], l.set.arenaLimit);
    if (zeroed)
        HostLog("snapjoin", "%u pages past this process's arena (%#x .. %#x) zeroed", zeroed, l.set.hi[0],
                l.set.arenaLimit);
    free(sJ.myHash);
    sJ.myHash = JHashes(&l, arenaPages, &sJ.nMy);
    int settled;
    Out o = {0, 0, 0, 1};
    Put32(&o, kMagicHello);
    Put32(&o, (unsigned int)l.set.nset);
    for (int i = 0; i < l.set.nset; i++) {
        Put32(&o, l.set.lo[i]);
        Put32(&o, l.set.hi[i]);
    }
    Put32(&o, l.set.keepHash);
    Put32(&o, (unsigned int)PcNetFreeRideCommitState(&settled));
    Put32(&o, (unsigned int)l.nsec);
    Put(&o, l.sec, (unsigned int)l.nsec * (unsigned int)sizeof l.sec[0]);
    Put32(&o, sJ.nMy);
    Put(&o, sJ.myHash, sJ.nMy * 4u);
    if (!o.ok || !sJ.myHash) {
        free(o.p);
        JFail(c, kWhyFormat, now);
        return;
    }
    sJ.attempt++;
    TxStart(&sJ.tx, kHello, sJ.partner, o.p, o.n);
    RxFree(&sJ.rx);
    sJ.phase = kJHello;
    sJ.phaseNs = now;
    HostLog("snapjoin", "attempt %d: HELLO to slot %d: %u blocks hashed (%d ranges, the arena's %u pages), %d section "
            "blocks (%d masked spans), %d commits replayed: %u bytes", sJ.attempt, sJ.partner, sJ.nMy, l.set.nset,
            arenaPages, l.nsec, l.nmask, PcNetFreeRideCommitState(&settled), o.n);
}

/** The partner's DIFF: its snapshot and hashes; the blocks that differ; their chunk hashes to the partner. */
void JDiff(PcNetClient* c, uint64_t now)
{
    In in = {sJ.rx.buf, sJ.rx.len, 0, 1};
    const Layout& l = sJ.lay;
    if (Get32(&in) != kMagicDiff) {
        JFail(c, kWhyFormat, now);
        return;
    }
    sJ.T = (int)Get32(&in);
    sJ.aiT = (int)Get32(&in);
    sJ.finT = (int)Get32(&in);
    const unsigned int nP = Get32(&in);
    const unsigned char* pads = GetBytes(&in, kPcRaceSnapBytes);
    const unsigned int maxBlocks = l.nOther + (l.set.arenaLimit - l.set.lo[0]) / kPage;
    if (!in.ok || nP < l.nOther || nP > maxBlocks || sJ.T <= 0 || sJ.aiT <= 0 || nP * 4u != in.n - in.at) {
        JFail(c, in.ok ? kWhyBounds : kWhyFormat, now);
        return;
    }
    memcpy(sJ.pads, pads, sizeof sJ.pads);
    free(sJ.pHash);
    sJ.pHash = (unsigned int*)malloc(nP * 4u + 4u);
    if (!sJ.pHash) {
        JFail(c, kWhyFormat, now);
        return;
    }
    memcpy(sJ.pHash, sJ.rx.buf + in.at, nP * 4u);
    sJ.nP = nP;
    free(sJ.d);
    sJ.d = (unsigned int*)malloc(kMaxD * 4u);
    sJ.nd = 0;
    for (unsigned int b = 0; b < nP && sJ.d; b++)
        if ((b < sJ.nMy ? sJ.myHash[b] : ZeroHash()) != sJ.pHash[b]) {
            if (sJ.nd == kMaxD) {
                JFail(c, kWhyTooMany, now);
                return;
            }
            sJ.d[sJ.nd++] = b;
        }
    free(sJ.orig);
    sJ.orig = (char*)malloc((unsigned long)sJ.nd * kPage + 1);
    Out o = {0, 0, 0, 1};
    Put32(&o, kMagicChunks);
    Put32(&o, sJ.nd);
    for (unsigned int i = 0; i < sJ.nd && sJ.orig; i++) {
        unsigned int addr, len;
        char* page = sJ.orig + (unsigned long)i * kPage;
        if (!BlockAt(&l, sJ.d[i], &addr, &len)) {
            free(o.p);
            JFail(c, kWhyBounds, now);
            return;
        }
        MaskedCopy(&l, page, sJ.d[i] < sJ.nMy ? (const char*)(unsigned long)addr : 0, addr, len);
        LoadOverlay(page, addr, len);       // (section data as this process loaded it: the partner's equal chunks
        MaskedCopy(&l, page, page, addr, len);  // need no bytes; its runtime writes come as bytes)
        for (int k = 0; k < kChunks; k++) {
            const uint64_t h = ChunkHash64((const unsigned char*)page + k * kChunk);
            Put32(&o, (unsigned int)h);
            Put32(&o, (unsigned int)(h >> 32));
        }
    }
    if (!o.ok || !sJ.orig || !sJ.d) {
        free(o.p);
        JFail(c, kWhyFormat, now);
        return;
    }
    TxStart(&sJ.tx, kChunkHashes, sJ.partner, o.p, o.n);
    sJ.phase = kJChunks;
    sJ.phaseNs = now;
    HostLog("snapjoin", "DIFF from slot %d: its snapshot of race tick %d (AI tick %d), %u blocks; %u differ here: "
            "their chunk hashes (%u bytes) to it", sJ.partner, sJ.T, sJ.aiT, nP, sJ.nd, o.n);
}

/**
 * Round K12c: the set as the restore will leave it, word by word at 4-byte aligned addresses: a block may start at
 * any byte (the set's ranges after the arena do), and a game pointer sits at an aligned address. A word's bytes come
 * from the staged block that holds them, else (outside the blocks, or in a kept-live range: the restore keeps this
 * process's own there) from this process's memory.
 */
struct View {
    const char* staged;
    const unsigned int* addrs;
    const unsigned short* lens;
    unsigned int nd;
    unsigned int* order;            // the blocks by address
    unsigned int (*kept)[2];        // the kept-live ranges, sorted, merged
    int nk;
};

/** The first of @p n sorted, disjoint spans of @p r ending past @p a. */
int SpanFrom(const unsigned int (*r)[2], int n, unsigned int a)
{
    int lo = 0, hi = n;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (r[mid][1] <= a)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

/** The staged block holding byte @p a (-1: none). */
int ViewBlock(const View* v, unsigned int a)
{
    int lo = 0, hi = (int)v->nd;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        const unsigned int b = v->order[mid];
        if (v->addrs[b] + v->lens[b] <= a)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo < (int)v->nd) {
        const unsigned int b = v->order[lo];
        if (v->addrs[b] <= a)
            return (int)b;
    }
    return -1;
}

/** 1 when [@p a, @p a + 4) overlaps a kept-live range. */
int ViewKept(const View* v, unsigned int a)
{
    const int i = SpanFrom(v->kept, v->nk, a);
    return i < v->nk && v->kept[i][0] < a + 4;
}

/** The word at aligned @p a after the restore (@p in: the block it starts in, a fast path when it holds all of it). */
unsigned int ViewGet(const View* v, unsigned int a, int in)
{
    if (in >= 0 && a >= v->addrs[in] && a + 4 <= v->addrs[in] + v->lens[in] && !ViewKept(v, a)) {
        unsigned int w;
        memcpy(&w, v->staged + (unsigned long)in * kPage + (a - v->addrs[in]), 4);
        return w;
    }
    unsigned char b[4];
    for (unsigned int k = 0; k < 4; k++) {
        const unsigned int x = a + k;
        const int j = SpanFrom(v->kept, v->nk, x);
        const int i = j < v->nk && v->kept[j][0] <= x ? -1 : ViewBlock(v, x);
        b[k] = i >= 0 ? (unsigned char)v->staged[(unsigned long)i * kPage + (x - v->addrs[i])]
                      : *(const unsigned char*)(unsigned long)x;
    }
    unsigned int w;
    memcpy(&w, b, 4);
    return w;
}

/** Writes @p w at aligned @p a into the staged bytes that hold it (the others are this process's already). */
void ViewSet(const View* v, unsigned int a, unsigned int w)
{
    for (unsigned int k = 0; k < 4; k++) {
        const int i = ViewBlock(v, a + k);
        if (i >= 0)
            ((char*)v->staged)[(unsigned long)i * kPage + (a + k - v->addrs[i])] = (char)(w >> (8 * k));
    }
}

/**
 * Builds @p v over the staged blocks (order by address; the kept-live ranges: PcRollbackJoinKept, sorted and
 * merged). @return 0 too many kept-live ranges, or no memory
 */
int ViewInit(View* v, const char* staged, const unsigned int* addrs, const unsigned short* lens, unsigned int nd)
{
    enum { kMaxKept = 4096 };
    static unsigned int kept[kMaxKept][2];
    memset(v, 0, sizeof *v);
    v->staged = staged;
    v->addrs = addrs;
    v->lens = lens;
    v->nd = nd;
    v->kept = kept;
    v->order = (unsigned int*)malloc(nd * 4u + 4u);
    int nk = PcRollbackJoinKept(kept, kMaxKept);
    if (!v->order || nk < 0)
        return 0;
    for (unsigned int i = 0; i < nd; i++)
        v->order[i] = i;
    for (unsigned int i = 1; i < nd; i++) {     // (insertion: the blocks are in address order nearly everywhere)
        const unsigned int b = v->order[i];
        unsigned int j = i;
        for (; j > 0 && addrs[v->order[j - 1]] > addrs[b]; j--)
            v->order[j] = v->order[j - 1];
        v->order[j] = b;
    }
    SortMasks(kept, nk);
    int m = 0;
    for (int i = 0; i < nk; i++) {
        if (m && kept[i][0] <= kept[m - 1][1]) {
            kept[m - 1][1] = kept[i][1] > kept[m - 1][1] ? kept[i][1] : kept[m - 1][1];
        } else {
            kept[m][0] = kept[i][0];
            kept[m][1] = kept[i][1];
            m++;
        }
    }
    v->nk = m;
    return 1;
}

/**
 * Calls @p fn(@p ctx, address, this process's word, the word after the restore, the block) for every aligned word
 * the staged blocks touch whose two values differ, once each, in address order.
 */
template <class F>
void ViewEach(const View* v, F& fn)
{
    unsigned int next = 0;          // the first address not visited yet
    for (unsigned int o = 0; o < v->nd; o++) {
        const unsigned int i = v->order[o];
        unsigned int a = v->addrs[i] & ~3u;
        if (a < next)
            a = next;
        for (; a < v->addrs[i] + v->lens[i]; a += 4) {
            const unsigned int mine = *(const unsigned int*)(unsigned long)a;
            const unsigned int after = ViewGet(v, a, (int)i);
            if (after != mine)
                fn(a, mine, after);
        }
        next = a;
    }
}

/** Round K12c: what ShapeCheck saw (the log). */
struct Shapes {
    unsigned int words;             // received words that differ from this process's own
    unsigned int kind[kPcPtrKinds]; // their values' kinds
    unsigned int vptrs;             // words that hold a vptr here
    unsigned int refused;           // words refused (ShapeCheck's rules)
};

/** ShapeCheck's visitor. */
struct ShapeFn {
    Shapes* st;
    void operator()(unsigned int at, unsigned int mine, unsigned int theirs)
    {
        const int kt = PcPtrShape(theirs), km = PcPtrShape(mine), ka = PcPtrShape(at);
        const char* rule = 0;
        st->words++;
        st->kind[kt]++;
        if (ka != kPcPtrOther && ka != kPcPtrImage)
            rule = "a word in the code or in a vtable";
        else if (km == kPcPtrVtable && (st->vptrs++, kt != kPcPtrVtable && kt != kPcPtrOther))
            rule = "a vptr here, another image address there";
        if (rule && st->refused++ < 8)
            HostLog("snapjoin", "refused: the word at %#x: %#x here (%s), %#x from the partner (%s): %s", at, mine,
                    PcPtrKindName(km), theirs, PcPtrKindName(kt), rule);
    }
};

/**
 * Round K12c: every aligned word the restore would change (after the host-object and the free-memory rules; not in
 * a kept-live range) classified against this executable's pointer table (pc/net/ptrshape.h). Refused: a word in the
 * code or in a vtable (never in the rollback set), and a word that holds a vptr here (a vtable's address point)
 * whose new value is another image address (code, the inside of a vtable, read-only or other image data): a freed or
 * reused object's first word becomes another vptr, the allocator's link (an arena address), zero or a number, never
 * an image address (none in the measured honest joins: CTM3_TECH.md, K12c's notes). Not refused, as honest joins
 * carry them (measured): code addresses that are no function's entry (stale return addresses in uninitialised arena
 * buffers, 16-bit pairs such as 0x00400010), values inside vtables, and a vptr or function pointer here that becomes
 * an arena address or a number there (frees); the image lies at 1-12 MB, so numbers and pointers look alike. A
 * crafted vtable in the arena passes (CFG, which would check the call's target, does not fit the Windows layout).
 * @return kWhyNone or kWhyPointer
 */
unsigned int ShapeCheck(const View* v, Shapes* st)
{
    memset(st, 0, sizeof *st);
    ShapeFn fn = {st};
    ViewEach(v, fn);
    return st->refused ? kWhyPointer : kWhyNone;
}

/** The host-object rule's visitor (host/plat/hostobj.cpp): a word that points into one here keeps this process's. */
struct HostFn {
    const View* v;
    const unsigned int (*hr)[2];
    int nh;
    unsigned int kept, foreign;
    void operator()(unsigned int at, unsigned int mine, unsigned int theirs)
    {
        int inMine = 0, inTheirs = 0;
        for (int h = 0; h < nh; h++) {
            inMine |= mine >= hr[h][0] && mine < hr[h][1];
            inTheirs |= theirs >= hr[h][0] && theirs < hr[h][1];
        }
        if (inMine) {
            ViewSet(v, at, mine);
            kept++;
        } else if (inTheirs) {
            foreign++;
        }
    }
};

/** SSX3_NET_SNAPJOIN_AUDIT's visitor (a test's aid): address, this process's word, the received one. */
struct AuditFn {
    FILE* f;
    void operator()(unsigned int at, unsigned int mine, unsigned int theirs)
    {
        const unsigned int rec[3] = {at, mine, theirs};
        fwrite(rec, 4, 3, f);
    }
};

/**
 * The end of a restore: the staged blocks @p staged (their addresses and lengths: heap blocks, freed here; masked
 * bytes zero) put back at this frame's entry, with this process's host pointers and free section memory kept.
 * @return 1 restored (sJ.stateHash set), 0 not (the join failed, or the sound thread is busy: the next frame again)
 */
int StagedApply(PcNetClient* c, cGame* game, char* staged, unsigned int* addrs, unsigned short* lens, unsigned int nd,
                Shapes* shapes, unsigned int* keptOut, unsigned int* foreignOut, uint64_t now)
{
    // Host objects (host/plat/hostobj.cpp): a word that points into one here keeps this process's value
    static unsigned int hr[64][2];
    const Layout& l = sJ.lay;
    View view;
    if (!ViewInit(&view, staged, addrs, lens, nd)) {
        free(view.order);
        free(staged);
        free(addrs);
        free(lens);
        JFail(c, kWhyFormat, now);
        return 0;
    }
    // (round LODGE1: an own snapshot's pointers were moved already: OwnApply)
    HostFn host = {&view, hr, sJ.own ? 0 : PlatHostObjectRanges(hr, 64), 0, 0};
    if (!sJ.own)
        ViewEach(&view, host);
    *keptOut = host.kept;
    *foreignOut = host.foreign;
    // Free section memory is never written: its bytes stay this process's
    for (unsigned int i = 0; i < nd; i++) {
        char* page = staged + (unsigned long)i * kPage;
        for (int m = MaskFrom(&l, addrs[i]); m < l.nmask && l.mask[m][0] < addrs[i] + lens[i]; m++) {
            const unsigned int a = l.mask[m][0] > addrs[i] ? l.mask[m][0] : addrs[i];
            const unsigned int e = l.mask[m][1] < addrs[i] + lens[i] ? l.mask[m][1] : addrs[i] + lens[i];
            memcpy(page + (a - addrs[i]), (const void*)(unsigned long)a, e - a);
        }
    }
    if (const char* au = getenv("SSX3_NET_SNAPJOIN_AUDIT")) {   // (a test's aid: tools/pc/ptrtab.py --audit)
        AuditFn audit = {fopen(au, "wb")};
        if (audit.f) {
            ViewEach(&view, audit);
            fclose(audit.f);
        }
    }
    // round K12c: the received words' pointer shapes (round LODGE1: this process's own bytes need no such guard)
    const unsigned int shape = sJ.own ? 0 : ShapeCheck(&view, shapes);
    free(view.order);
    if (shape || ForcedFail("pointer")) {
        HostLog("snapjoin", "%u of %u received words that differ here refused by their pointer shape", shapes->refused,
                shapes->words);
        free(staged);
        free(addrs);
        free(lens);
        JFail(c, shape ? shape : kWhyForced, now);
        return 0;
    }
    PcJoinApply ap;
    ap.n = (int)nd;
    ap.addr = addrs;
    ap.len = lens;
    ap.data = staged;
    ap.raceTick = sJ.T;
    ap.aiTick = sJ.aiT;
    ap.finishTick = sJ.finT;
    ap.pads = sJ.pads;
    const int r = PcRollbackJoinApply(game, &ap);
    free(staged);
    free(addrs);
    free(lens);
    if (r <= 0) {
        if (r < 0)
            JFail(c, kWhyApply, now);
        return 0;                           // (0: the sound thread is busy: the next frame again)
    }
    // Round K12c: the state hash of the restored tick (the session's platform-independent one, the state itself, not
    // the checks' chains) goes to the server with DONE; this process runs no tick until the server finds it its own
    sJ.stateHash = PcNetGlueHash(game, 0);
    if (ForcedFail("statehash"))
        sJ.stateHash ^= 1;
    return 1;
}

/**
 * The partner's DATA: every block that differs rebuilt from it (bounded: an op per chunk the bitmap names, a copy
 * only of a chunk of these blocks), checked (its hash the partner's; no bytes in unmodified section memory), then the
 * whole put back at this frame's entry. @return 1 restored
 */
int JData(PcNetClient* c, cGame* game, uint64_t now)
{
    In in = {sJ.rx.buf, sJ.rx.len, 0, 1};
    const Layout& l = sJ.lay;
    if (Get32(&in) != kMagicData || Get32(&in) != sJ.nd) {
        JFail(c, kWhyFormat, now);
        return 0;
    }
    char* staged = (char*)malloc((unsigned long)sJ.nd * kPage + 1);
    unsigned int* addrs = (unsigned int*)malloc(sJ.nd * 4u + 4u);
    unsigned short* lens = (unsigned short*)malloc(sJ.nd * 2u + 2u);
    unsigned int fail = staged && addrs && lens ? kWhyNone : kWhyFormat;
    sJ.lits = sJ.zeros = sJ.copies = sJ.secLits = sJ.refused = 0;
    for (unsigned int i = 0; i < sJ.nd && !fail; i++) {
        char* page = staged + (unsigned long)i * kPage;
        unsigned int addr, len;
        BlockAt(&l, sJ.d[i], &addr, &len);
        addrs[i] = addr;
        lens[i] = (unsigned short)len;
        memcpy(page, sJ.orig + (unsigned long)i * kPage, kPage);
        const unsigned char* bits = GetBytes(&in, kChunks / 8);
        for (int k = 0; k < kChunks && bits && !fail; k++) {
            if (!(bits[k / 8] >> (k % 8) & 1))
                continue;
            const unsigned char* op = GetBytes(&in, 1);
            const unsigned int at = addr + (unsigned int)k * kChunk;
            if (!op) {
                fail = kWhyFormat;
            } else if ((unsigned int)k * kChunk >= len || AllMasked(&l, at, kChunk)) {
                fail = kWhyBounds;          // past the block's end, or wholly in free section memory
            } else if (*op == 0) {
                const unsigned char* lit = GetBytes(&in, kChunk);
                if (!lit) {
                    fail = kWhyFormat;
                    break;
                }
                const LoadRef* ref = LoadOf(at);
                if (ref) {
                    sJ.secLits++;
                    if (at + kChunk <= ref->base + ref->fill && !memcmp(lit, ref->bytes + (at - ref->base), kChunk)) {
                        if (sJ.refused++ < 8)
                            HostLog("snapjoin", "refused: the partner's chunk at %#x equals what this process's own "
                                    "load put there (disc bytes in unmodified section memory)", at);
                        fail = kWhySectionBytes;
                    }
                }
                memcpy(page + k * kChunk, lit, kChunk);
                sJ.lits++;
            } else if (*op == 1) {
                memset(page + k * kChunk, 0, kChunk);
                sJ.zeros++;
            } else if (*op == 2) {
                const unsigned char* src = GetBytes(&in, 4);
                unsigned int g = 0;
                if (src)
                    memcpy(&g, src, 4);
                if (!src || g >= sJ.nd * (unsigned int)kChunks) {
                    fail = src ? kWhyBounds : kWhyFormat;
                    break;
                }
                memcpy(page + k * kChunk, sJ.orig + (unsigned long)g * kChunk, kChunk);
                sJ.copies++;
            } else {
                fail = kWhyFormat;
            }
        }
        if (!bits)
            fail = kWhyFormat;
        if (!fail) {
            MaskedCopy(&l, page, page, addr, len);  // (masked bytes stay zero: the hashes' view)
            if (PlatPageHash(page) != sJ.pHash[sJ.d[i]]) {
                HostLog("snapjoin", "block %u (%#x) rebuilt: hash %08x, the partner's %08x (index %u; masked %d)",
                        sJ.d[i], addr, PlatPageHash(page), sJ.pHash[sJ.d[i]], i, Masked(&l, addr, len));
                char nm[64];
                snprintf(nm, sizeof nm, "j_%u.bin", sJ.d[i]);
                DebugDump(nm, page, kPage);
                snprintf(nm, sizeof nm, "j_%u_orig.bin", sJ.d[i]);
                DebugDump(nm, sJ.orig + (unsigned long)i * kPage, kPage);
                fail = kWhyHash;
            }
        }
    }
    if (!fail && in.at != in.n)
        fail = kWhyFormat;
    if (!fail && ForcedFail("data"))
        fail = kWhyForced;
    if (fail) {
        free(staged);
        free(addrs);
        free(lens);
        JFail(c, fail, now);
        return 0;
    }
    // The blocks that did not differ at the HELLO must not have moved since (this process ran no tick; its renders
    // may write presentation state in the set): counted and logged.
    unsigned int nNow, moved = 0;
    const unsigned int arenaPages = (l.set.hi[0] - l.set.lo[0]) / kPage;
    unsigned int* now2 = JHashes(&l, arenaPages, &nNow);
    for (unsigned int b = 0, i = 0; now2 && b < nNow && b < sJ.nMy; b++) {
        while (i < sJ.nd && sJ.d[i] < b)
            i++;
        if ((i >= sJ.nd || sJ.d[i] != b) && now2[b] != sJ.myHash[b]) {
            unsigned int addr, len;
            BlockAt(&l, b, &addr, &len);
            if (moved++ < 4)
                HostLog("snapjoin", "block %u (%#x) changed here since the HELLO (not sent: a render's write)", b,
                        addr);
        }
    }
    free(now2);
    Shapes shapes;
    unsigned int kept, foreign;
    if (!StagedApply(c, game, staged, addrs, lens, sJ.nd, &shapes, &kept, &foreign, now))
        return 0;
    HostLog("snapjoin", "%u received words differ here: %u no image pointer, %u function entries, %u code but no "
            "entry, %u vtable address points, %u inside a vtable, %u image data; %u held a vptr here; 0 refused; the "
            "state hash at race tick %d: %016llx (the server's word decides)", shapes.words, shapes.kind[kPcPtrOther],
            shapes.kind[kPcPtrFunc], shapes.kind[kPcPtrCode], shapes.kind[kPcPtrVtable], shapes.kind[kPcPtrInVtable],
            shapes.kind[kPcPtrImage], shapes.vptrs, sJ.T, sJ.stateHash);
    HostLog("snapjoin", "restored the partner's snapshot of race tick %d: %u blocks (%u chunks: %u bytes, %u zeros, %u "
            "copies of chunks held here; %u bytes into section blocks, 0 refused), %u blocks changed here since the "
            "HELLO, %u host pointers kept as this process's, %u foreign; %.1f s after the start; bytes up %llu, down "
            "%llu", sJ.T, sJ.nd, sJ.lits + sJ.zeros + sJ.copies, sJ.lits, sJ.zeros, sJ.copies, sJ.secLits * kChunk,
            moved, kept, foreign, (now - sJ.startNs) / 1e9, (unsigned long long)sJ.up,
            (unsigned long long)sJ.down);
    return 1;
}

// ---- round LODGE1: this process's own snapshot ------------------------------------------------------------------

/**
 * A co-op rider's own state as it left for its lodge (host memory of its own: the menus purge the arena): its newest
 * hash-confirmed snapshot, whole, its section commits and its section table then. Its return to the same segment, in
 * the same process, loads the segment again, replays those commits and puts this back: nothing comes from the partner.
 */
enum { kMaxHost = 64, kMaxOwnDiff = 8192 };     // (a race has about 9: the renderer, the pads, the terrain ..)
const int kMaxPool = 8192;                 // the presentation pool's blocks (host/plat/rollset.c)
const int kMaxQueries = 128;                // (79: the world lights' 1, the render state's 72, the sound's 6)

/** A node of the game's list of world painter queries (cWorldPainterQuery, by m_next). */
struct Query {
    unsigned int at, data, type;
};

/** Round LODGE2: that list as it must be after the restore (QueryPlan). */
struct Queries {
    Query q[kMaxQueries];
    int n;
    unsigned int then, here;        // the first of the arena's: the snapshot's, this load's
};

struct Own {
    int have;
    uint32_t raceId;                // the segment it is of (the race's id on the wire), and our slot in it
    int slot;
    int T, aiT, finT;
    unsigned char pads[kPcRaceSnapBytes];
    PcJoinSet set;
    unsigned int nOther, arenaPages;
    char* blocks;                   // every block's masked bytes: the other ranges', then the arena's pages
    unsigned int cap;
    SecBlock sec[kMaxSec];
    int nsec;
    int commits, commitAi[kMaxCommits];
    unsigned long long commitMask[kMaxCommits];
    PlatHostObject host[kMaxHost];  // the host's objects then, oldest first
    int nhost;
    unsigned int hostLo, hostHi;    // (their span)
    unsigned int world;             // the heap's layout at its load's barrier (PcHeapBaseWorld)
    PlatPoolBlock pool[kMaxPool];   // the presentation pool's blocks then
    int npool;
    sGfxWorldTex tex[kGfxWorldTexIds];  // the world's textures by id then
    unsigned char streamed[kGfxWorldTexIds];    // round LODGE2: 1: one of a page streamed around the camera then
    int ntex;
    Query query[kMaxQueries];       // round LODGE2: the game's list of painter queries then (QueryWalk)
    int nquery;
    cWorld* mpWorld;                // ... and what the renderer's chunk resolver, a host object, points at in the arena
    nash::Nash* mpNash;
} sOwn;

/**
 * Round LODGE2: which of the world's textures @p tex the camera's streamed pages brought (RESIDENCY.md 4.3: each
 * machine's own, freed 11 ticks after the camera leaves, asked for again as it comes back; their table stays live
 * across a restore). The sections' own pages are locked and stay: an image in one of those is not streamed. A streamed
 * image's id is its number on the disc, so no other texture can have it. @return how many
 */
int StreamedTextures(cGame* game, const sGfxWorldTex* tex, unsigned char* streamed)
{
    const cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    memset(streamed, 0, kGfxWorldTexIds);
    if (!wc || !wc->mp_DataHeader)
        return 0;
    const unsigned int images = wc->mp_DataHeader->m_iTable[kBxStreamData_Image];
    static unsigned char in[kGfxWorldTexIds];           // 1: in a streamed page; 2: in a section's
    memset(in, 0, sizeof in);
    for (unsigned int i = 0; i < wc->m_uiNumHullPage; i++) {
        const tWorldCacheHullPage& h = wc->m_HullPages[i];
        if (h.m_State == kHullPage_Empty || h.m_State == kHullPage_Queued || !h.mp_Page)
            continue;
        for (unsigned int k = 0; k < h.mp_Page->m_uiCurrentPageEntry; k++) {
            const tPageEntry& e = h.mp_Page->m_pPageEntries[k];
            const unsigned int id = e.m_uiGUID + (e.m_uiType == kBxStreamData_LightPage ? images : 0);
            if ((e.m_uiType == kBxStreamData_Image || e.m_uiType == kBxStreamData_LightPage) && id < kGfxWorldTexIds)
                in[id] |= h.m_bLock ? 2 : 1;
        }
    }
    int n = 0;
    for (int i = 0; i < kGfxWorldTexIds; i++)
        n += streamed[i] = tex[i].used && in[i] == 1;
    return n;
}

/**
 * The world's textures now against the snapshot's: the state holds their ids (models, the HUD), the renderer's table is
 * this load's. One the camera had streamed may be away now (round LODGE2): it comes with the camera.
 * @return how many ids of the snapshot's are another texture now, or none (0: it can go back)
 */
int OwnTextures(void)
{
    static sGfxWorldTex now[kGfxWorldTexIds];
    const int n = GfxTextureTable(now);
    int bad = 0, away = 0, streamed = 0;
    for (int i = 0; i < kGfxWorldTexIds; i++) {
        streamed += sOwn.streamed[i];
        if (!sOwn.tex[i].used || !memcmp(&sOwn.tex[i], &now[i], sizeof now[i]))
            continue;
        if (sOwn.streamed[i] && !now[i].used)
            away++;
        else if (bad++ < 4)
            HostLog("snapjoin", "own snapshot: texture %d was \"%.8s\" %dx%d, is \"%.8s\" %dx%d", i, sOwn.tex[i].name,
                    sOwn.tex[i].w, sOwn.tex[i].h, now[i].used ? now[i].name : "(none)", now[i].w, now[i].h);
    }
    HostLog("snapjoin", "own snapshot: %d textures of the world then (%d streamed around the camera), %d now, %d "
            "streamed ones away, %d differ", sOwn.ntex, streamed, n, away, bad);
    return bad;
}

/** The own snapshot's bytes of address @p a (a multiple of 4 inside the set), or 0. */
char* OwnAt(const Layout* l, unsigned int a)
{
    if (a >= sOwn.set.lo[0] && a < sOwn.set.lo[0] + sOwn.arenaPages * kPage)
        return sOwn.blocks + (unsigned long)sOwn.nOther * kPage + (a - sOwn.set.lo[0]);
    for (int r = 1; r < l->set.nset; r++)
        if (a >= l->set.lo[r] && a < l->set.hi[r])
            return sOwn.blocks + (unsigned long)l->otherFirst[r] * kPage + (a - l->set.lo[r]);
    return 0;
}

/**
 * The host's objects (renderer, terrain, pads) of this load against those of the snapshot's: the same ones in the same
 * order; the snapshot's pointers to one that moved follow it. @return how many moved, -1 when they are not the same
 */
int OwnHostObjects(void)
{
    static PlatHostObject now[kMaxHost];
    const int n = PlatHostObjectTable(now, kMaxHost);
    if (n != sOwn.nhost || n > kMaxHost)
        return -1;
    int moved = 0;
    for (int i = 0; i < n; i++) {
        if (now[i].size != sOwn.host[i].size || strcmp(now[i].tag, sOwn.host[i].tag))
            return -1;
        moved += now[i].at != sOwn.host[i].at;
    }
    if (!moved)
        return 0;
    unsigned int* w = (unsigned int*)sOwn.blocks;
    unsigned int words = 0;
    for (unsigned long k = 0, e = (unsigned long)(sOwn.nOther + sOwn.arenaPages) * (kPage / 4); k < e; k++)
        if (w[k] >= sOwn.hostLo && w[k] < sOwn.hostHi)
            for (int i = 0; i < n; i++)
                if (w[k] >= sOwn.host[i].at && w[k] < sOwn.host[i].at + sOwn.host[i].size) {
                    w[k] += now[i].at - sOwn.host[i].at;
                    words++;
                    break;
                }
    HostLog("snapjoin", "own snapshot: %d of the host's %d objects lie elsewhere now: %u pointers follow them", moved,
            n, words);
    return moved;
}

/** The audit's lines of one live range or block (OwnAudit): its words that point at arena bytes the restore changes. */
void AuditRange(const Layout* l, const char* name, unsigned int lo, unsigned int hi, unsigned int* seen,
                unsigned int* bad)
{
    for (unsigned int a = (lo + 3) & ~3u; a + 4 <= hi; a += 4) {
        const unsigned int v = *(const unsigned int*)(unsigned long)a & ~3u;
        if (v < l->set.lo[0] || v > l->set.lo[0] + sOwn.arenaPages * kPage - 32)
            continue;
        ++*seen;
        const unsigned int* own = (const unsigned int*)OwnAt(l, v);
        const unsigned int* mine = (const unsigned int*)(unsigned long)v;
        if (memcmp(own, mine, 32) && !Masked(l, v, 32) && ++*bad)       // (a whole block of the smallest pools)
            HostLog("snapjoin", "audit: '%s' %#x+%#x points at %#x: %08x %08x %08x %08x now, %08x %08x %08x %08x in "
                    "the snapshot", name, lo, a - lo, *(const unsigned int*)(unsigned long)a, mine[0], mine[1], mine[2],
                    mine[3], own[0], own[1], own[2], own[3]);
    }
}

/**
 * A test's aid (SSX3_NET_SNAPJOIN_AUDIT=1): what stays live across the restore (the kept ranges, the presentation
 * pool, the host's objects) and points at arena bytes the restore changes, by the range's or the block's name.
 */
void OwnAudit(const Layout* l)
{
    static unsigned int r[256][2];
    static PlatPoolBlock block[kMaxPool];
    static PlatHostObject now[kMaxHost];
    unsigned int seen = 0, bad = 0;
    for (int i = 0, n = PcRollbackJoinKept(r, 256); i < n; i++)
        AuditRange(l, PcRollbackJoinKeptName(i), r[i][0], r[i][1], &seen, &bad);
    for (int i = 0, n = PlatPresPoolTable(block, kMaxPool); i < n; i++)
        AuditRange(l, block[i].tag, block[i].lo, block[i].hi, &seen, &bad);
    for (int i = 0, n = PlatHostObjectTable(now, kMaxHost); i < n && i < kMaxHost; i++)
        AuditRange(l, now[i].tag, now[i].at, now[i].at + now[i].size, &seen, &bad);
    HostLog("snapjoin", "audit: %u live words that may point into the arena, %u at bytes the restore changes", seen,
            bad);
}

/** Block @p b of the rollback set as snapshot @p snap holds it (0: zero there). */
const char* SnapBlock(const PcJoinSnap* snap, const Layout* l, unsigned int b, unsigned int addr)
{
    if (b >= l->nOther) {
        unsigned int raw;
        return PcRollbackJoinPage(snap, b - l->nOther, &raw);
    }
    int r = l->set.nset - 1;
    while (r > 1 && l->otherFirst[r] > b)
        r--;
    const char* src = PcRollbackJoinRange(snap, r);
    return src ? src + (addr - l->set.lo[r]) : 0;
}

/** The own snapshot's pointers into the presentation pool (OwnApply). */
struct Pool {
    unsigned int lo, hi;
    PlatPoolBlock now[kMaxPool];
    int n;
    unsigned int follow, found, lost, odd;  // this load's word; found by the block's name; no such block; misfits
};

/** The block of @p t that holds address @p a, or 0. */
const PlatPoolBlock* PoolBlockAt(const PlatPoolBlock* t, int n, unsigned int a)
{
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (a < t[mid].lo)
            hi = mid - 1;
        else if (a >= t[mid].hi)
            lo = mid + 1;
        else
            return &t[mid];
    }
    return 0;
}

bool PoolSame(const PlatPoolBlock& a, const PlatPoolBlock& b)
{
    return a.hi - a.lo == b.hi - b.lo && !memcmp(a.tag, b.tag, sizeof a.tag);
}

/**
 * The presentation pool stays this load's across the restore, and places a block where there is room: the snapshot's
 * pointers to its blocks (the sound's world painter queries in the game's list of them, the hull pages) are the last
 * load's. Block @p own of the snapshot, for address @p addr where this load has @p mine: a word that pointed into a
 * pool block takes this load's pointer at the same place when that is into a block of the same name and size, else
 * the only such block there is. One with neither is counted and stays (a number that looks like an address, or a
 * block this load has not).
 */
void PoolPointers(char* own, const char* mine, unsigned int addr, Pool* p)
{
    for (unsigned int k = (0u - addr) & 3; k + 4 <= kPage; k += 4) {    // (a range may start at any byte)
        unsigned int was, is;
        memcpy(&was, own + k, 4);
        memcpy(&is, mine + k, 4);
        if (was < p->lo || was >= p->hi || was == is)
            continue;
        const PlatPoolBlock* b = PoolBlockAt(sOwn.pool, sOwn.npool, was);
        if (!b)
            continue;
        const PlatPoolBlock* h = PoolBlockAt(p->now, p->n, is);
        if (h && PoolSame(*b, *h) && was - b->lo == is - h->lo) {
            memcpy(own + k, &is, 4);
            p->follow++;
            continue;
        }
        const PlatPoolBlock* only = 0;
        int same = 0;
        for (int i = 0; i < p->n; i++)
            if (PoolSame(*b, p->now[i])) {
                only = &p->now[i];
                same++;
            }
        if (same == 1) {
            const unsigned int to = only->lo + (was - b->lo);
            memcpy(own + k, &to, 4);
            p->found++;
        } else {
            p->lost++;
        }
        if (p->odd++ < 24 && getenv("SSX3_NET_SNAPJOIN_AUDIT"))
            HostLog("snapjoin", "own snapshot: %#x pointed %#x into '%s' (%u bytes), %#x now: %d such blocks here",
                    addr + k, was - b->lo, b->tag, b->hi - b->lo, is, same);
    }
}

/**
 * The game's list of painter queries into @p out. @return how many; 0 when it does not read (an address outside the
 * arena, no query there, one twice, no end)
 */
int QueryWalk(Query* out)
{
    unsigned int lo, hi;
    PlatArenaRange(&lo, &hi);
    const cWorldPainterQuery* q = cWorldPainterQuery::m_queryListStart;
    const unsigned int first = (unsigned int)(unsigned long)q;
    for (int n = 0;; n++) {
        const unsigned int a = (unsigned int)(unsigned long)q;
        if (!a)
            return n;
        if (n == kMaxQueries || a < lo || a + sizeof *q > hi || (a & 3) || (n && a == first))
            return 0;
        const unsigned int data = (unsigned int)(unsigned long)q->m_data;
        if (q->m_regionType.m_id > kWPRID_Danger || q->m_regionType.m_layer != q->m_regionType.m_id || data < lo
            || data >= hi)
            return 0;                       // (another object: a region type is (n, n), n = 0..13)
        out[n].at = a;
        out[n].data = data;
        out[n].type = q->m_regionType.m_id << 8 | q->m_regionType.m_layer;
        q = q->m_next;
    }
}

/** A test's aid (SSX3_NET_SNAPJOIN_AUDIT): the list @p q as @p when. */
void QueryLog(const char* when, const Query* q, int n)
{
    if (!getenv("SSX3_NET_SNAPJOIN_AUDIT"))
        return;
    unsigned int plo, phi;
    PlatPresPoolRange(&plo, &phi);
    char line[1400];
    int at = 0;
    line[0] = 0;
    for (int i = 0; i < n && at < 1300; i++)
        at += snprintf(line + at, sizeof line - at, " %x%s", q[i].at, q[i].at >= plo && q[i].at < phi ? "p" : "");
    HostLog("snapjoin", "audit: query list %s: %d nodes:%s", when, n, line);
}

/**
 * Round LODGE2: the list as it must be once the snapshot is back, before anything is written. The sound's queries lie
 * in the presentation pool, which stays this load's; the others (the world lights', the render state's) in the arena,
 * whose small blocks the section load's timing puts in another order now and then. The sound's last one points at the
 * first of the arena's: of this load, unless it is put right (QueryPut). @return 1 when the two lists fit
 */
int QueryPlan(const Layout* l, Queries* want)
{
    static Query now[kMaxQueries];
    unsigned int plo, phi;
    PlatPresPoolRange(&plo, &phi);
    const int n = QueryWalk(now);
    QueryLog("before the restore", now, n);
    if (n != sOwn.nquery)
        return 0;
    want->n = n;
    want->then = want->here = 0;
    for (int i = 0; i < n; i++) {
        const Query &then = sOwn.query[i], &here = now[i];
        const bool pool = then.at >= plo && then.at < phi;
        if (pool != (here.at >= plo && here.at < phi) || then.type != here.type)
            return 0;
        want->q[i] = pool ? here : then;
        if (!pool && !want->then) {
            want->then = then.at;
            want->here = here.at;
        }
        if (!pool) {                        // (the snapshot is some ticks older than the list: the same nodes?)
            const cWorldPainterQuery* own = (const cWorldPainterQuery*)OwnAt(l, then.at);
            if (!own || (unsigned int)(unsigned long)own->m_data != then.data)
                return 0;
        } else if (here.data < plo || here.data >= phi) {
            want->q[i].data = then.data;    // (none: the sound's queries keep theirs in the pool too)
        }
    }
    return n > 0;
}

/** The snapshot is back: the list linked as QueryPlan had it, then read again. @return 1 when it is that list */
int QueryPut(const Queries& plan)
{
    const Query* const want = plan.q;
    const int n = plan.n;
    int links = 0, data = 0;
    for (int i = 0; i < n; i++) {
        cWorldPainterQuery* q = (cWorldPainterQuery*)(unsigned long)want[i].at;
        cWorldPainterQuery* next = i + 1 < n ? (cWorldPainterQuery*)(unsigned long)want[i + 1].at : 0;
        if (q->m_next != next) {
            q->m_next = next;
            links++;
        }
        if ((unsigned int)(unsigned long)q->m_data != want[i].data) {
            q->m_data = (tWPInGameData*)(unsigned long)want[i].data;
            data++;
        }
    }
    cWorldPainterQuery::m_queryListStart = (cWorldPainterQuery*)(unsigned long)want[0].at;
    static Query is[kMaxQueries];
    const int m = QueryWalk(is);
    QueryLog("after the restore", is, m);
    int same = m == n && !ForcedFail("queries");
    for (int i = 0; same && i < n; i++)
        same = is[i].at == want[i].at && is[i].data == want[i].data && is[i].type == want[i].type;
    for (int i = 0; same && i < kNumRenderStateQueryIds; i++)   // and every one of the render state's is in it
        for (int j = 0; same && j < tRenderState::kNumQueries; j++) {
            int in = 0;
            for (int k = 0; k < m; k++)
                in |= is[k].at == (unsigned int)(unsigned long)cRenderStateMan::m_state[i].m_query[j];
            same = in;
        }
    HostLog("snapjoin", "own snapshot: the painter queries: %d %s (%d links, %d data pointers put right; the "
            "arena's from %x then, %x in this load)", m, same ? "as at the leave" : "NOT as at the leave", links, data,
            plan.then, plan.here);
    return same;
}

/**
 * Round LODGE2: the renderer's chunk resolver (a host object, live) points at the world and the texture manager, two
 * small blocks as the queries are: at the snapshot's now.
 */
cPS2ChunkResolve* Resolver(void)
{
    return static_cast<cPS2ChunkResolve*>(cWorld_m_pTheWorld->m_pWorldCache->mp_ChunkResolve);
}

void ResolverPut(void)
{
    cPS2ChunkResolve* const r = Resolver();
    if (r->mp_World != sOwn.mpWorld || r->mp_Nash != sOwn.mpNash)
        HostLog("snapjoin", "own snapshot: the chunk resolver's world %p, now %p; its textures %p, now %p",
                (void*)r->mp_World, (void*)sOwn.mpWorld, (void*)r->mp_Nash, (void*)sOwn.mpNash);
    r->mp_World = sOwn.mpWorld;
    r->mp_Nash = sOwn.mpNash;
}

/** The own snapshot back, this process's commits replayed. @return 1 restored; 0 not (failed, or the next frame) */
int OwnApply(PcNetClient* c, cGame* game, uint64_t now)
{
    const uint64_t t0 = HostMonotonicNs();
    PcHeapBaseHash("return");
    if (!LayoutBuild(game, &sJ.lay)) {
        JFail(c, kWhyRanges, now);
        return 0;
    }
    const Layout& l = sJ.lay;
    int same = l.set.nset == sOwn.set.nset && l.nOther == sOwn.nOther;
    for (int i = 0; same && i < l.set.nset; i++)
        same = l.set.lo[i] == sOwn.set.lo[i] && (i == 0 || l.set.hi[i] == sOwn.set.hi[i]);
    if (!same) {
        JFail(c, kWhyRanges, now);
        return 0;
    }
    if (PcHeapBaseWorld() != sOwn.world) {
        HostLog("snapjoin", "own snapshot: the heap was laid out as %08x then, as %08x now", sOwn.world,
                PcHeapBaseWorld());
        JFail(c, kWhyRanges, now);
        return 0;
    }
    if (l.nsec != sOwn.nsec || memcmp(l.sec, sOwn.sec, (size_t)l.nsec * sizeof l.sec[0])) {
        int n = 0;
        for (int i = 0; i < l.nsec && i < sOwn.nsec; i++)
            if (memcmp(&l.sec[i], &sOwn.sec[i], sizeof l.sec[0]) && n++ < 4)
                HostLog("snapjoin", "own snapshot: section block %d: %#x fill %#x flags %#x then, %#x fill %#x flags "
                        "%#x now", i, sOwn.sec[i].base, sOwn.sec[i].fill, sOwn.sec[i].flags, l.sec[i].base,
                        l.sec[i].fill, l.sec[i].flags);
        JFail(c, kWhySections, now);
        return 0;
    }
    if (l.set.keepHash != sOwn.set.keepHash)
        HostLog("snapjoin", "own snapshot: the kept-live ranges differ now (%08x, then %08x): the live ones stay",
                l.set.keepHash, sOwn.set.keepHash);
    if (OwnTextures()) {
        JFail(c, kWhyRanges, now);
        return 0;
    }
    if (!PcNetPathsKept()) {
        HostLog("snapjoin", "own snapshot: the path systems are not those of the same locations now");
        JFail(c, kWhySections, now);
        return 0;
    }
    const int moved = OwnHostObjects();
    if (moved < 0) {
        JFail(c, kWhyRanges, now);
        return 0;
    }
    if (getenv("SSX3_NET_SNAPJOIN_AUDIT"))
        OwnAudit(&l);
    static Queries queries;
    if (!QueryPlan(&l, &queries)) {
        HostLog("snapjoin", "own snapshot: the list of painter queries is not the leave's (%d nodes then)",
                sOwn.nquery);
        JFail(c, kWhyRanges, now);
        return 0;
    }
    const int archive = game->mpTrackBigFile ? game->mpTrackBigFile->Handle : -1;   // (this load's: the file layer's)
    const unsigned int here = (l.set.hi[0] - l.set.lo[0]) / kPage;
    const unsigned int pages = here > sOwn.arenaPages ? here : sOwn.arenaPages, n = l.nOther + pages;
    ZeroPastSet(l.set.hi[0], l.set.arenaLimit);
    char* staged = (char*)malloc((unsigned long)kMaxOwnDiff * kPage);
    unsigned int* addrs = (unsigned int*)malloc(kMaxOwnDiff * 4u);
    unsigned short* lens = (unsigned short*)malloc(kMaxOwnDiff * 2u);
    unsigned int nd = 0, why = kWhyBounds;
    int ok = staged && addrs && lens;
    static Pool pool;
    memset(&pool, 0, sizeof pool);
    pool.n = PlatPresPoolTable(pool.now, kMaxPool);
    PlatPresPoolRange(&pool.lo, &pool.hi);
    static char mine[kPage];
    static const char zero[kPage] = {0};
    for (unsigned int b = 0; b < n && ok; b++) {
        unsigned int addr, len;
        if (!BlockAt(&l, b, &addr, &len)) {
            ok = 0;
            break;
        }
        const char* own = b < sOwn.nOther + sOwn.arenaPages ? sOwn.blocks + (unsigned long)b * kPage : zero;
        MaskedCopy(&l, mine, (const char*)(unsigned long)addr, addr, len);
        if (!memcmp(mine, own, kPage))
            continue;
        if (nd == kMaxOwnDiff) {
            why = kWhyTooMany;              // (another world than the one left: about 400 differ)
            ok = 0;
            break;
        }
        memcpy(staged + (unsigned long)nd * kPage, own, kPage);
        PoolPointers(staged + (unsigned long)nd * kPage, mine, addr, &pool);
        addrs[nd] = addr;
        lens[nd++] = (unsigned short)len;
    }
    if (!ok) {
        free(staged);
        free(addrs);
        free(lens);
        JFail(c, why, now);
        return 0;
    }
    HostLog("snapjoin", "own snapshot: %u pointers into the presentation pool follow this load's blocks (%d, %d then), "
            "%u by the block's name, %u to none here", pool.follow, pool.n, sOwn.npool, pool.found, pool.lost);
    sJ.T = sOwn.T;
    sJ.aiT = sOwn.aiT;
    sJ.finT = sOwn.finT;
    memcpy(sJ.pads, sOwn.pads, sizeof sJ.pads);
    Shapes shapes;
    unsigned int kept, foreign;
    if (!StagedApply(c, game, staged, addrs, lens, nd, &shapes, &kept, &foreign, now))
        return 0;
    PcNetPathsBack();                       // (the snapshot's heap: a commit's path file lies where it was then)
    const int whole = QueryPut(queries);
    ResolverPut();
    if (game->mpTrackBigFile)
        game->mpTrackBigFile->Handle = archive;
    static PlatHostObject obj[kMaxHost];
    PlatHostObjectTable(obj, kMaxHost);
    for (int i = 0; i < sOwn.nhost; i++)
        PlatHostObjectStandIn(obj[i].at, sOwn.host[i].standIn);
    HostLog("snapjoin", "own snapshot of race tick %d put back: %u of %u blocks differed (the arena %u pages then, %u "
            "now); %.1f ms, %.1f s after the start; the state hash %016llx (the server's word decides)", sJ.T, nd, n,
            sOwn.arenaPages, here, (HostMonotonicNs() - t0) / 1e6, (now - sJ.startNs) / 1e9, sJ.stateHash);
    if (!whole) {                           // (no tick has run on it, and it is never told as done: the regroup)
        JFail(c, ForcedFail("queries") ? kWhyForced : kWhyApply, now);
        return 0;
    }
    return 1;
}

// ---- the partner ---------------------------------------------------------------------------------------------------

enum PPhase { kPOff, kPWait, kPDiff, kPData, kPDone };

struct Partner {
    int phase, joiner, attempt;
    uint64_t helloNs, phaseNs;
    Rx rx;
    Tx tx;
    Layout lay;
    unsigned int nJ, *jHash;        // the joiner's (from the HELLO)
    int jCommits;
    unsigned int jKeep, nJsec;
    SecBlock* jSec;                 // its section table
    unsigned int nd, *d;
    char* content;                  // the snapshot's masked blocks that differ
    int T;
    unsigned int retries;
} sP;

void PFree()
{
    RxFree(&sP.rx);
    TxFree(&sP.tx);
    free(sP.jHash);
    free(sP.jSec);
    free(sP.d);
    free(sP.content);
    sP.jSec = 0;
    sP.jHash = sP.d = 0;
    sP.content = 0;
    sP.phase = kPOff;
}

void PSend(PcNetClient* c, unsigned int kind, unsigned int a, uint64_t now)
{
    static PcNetJoinMsg m;
    memset(&m, 0, sizeof m - sizeof m.data);
    m.kind = (uint8_t)kind;
    m.slot = (uint8_t)sP.joiner;
    m.flags = (uint8_t)sP.attempt;
    m.a = a;
    PcNetClientSendJoin(c, &m, now);
}

/** The HELLO received: checked against this process's set and section table (kept for the snapshot's choice). */
void PHello(PcNetClient* c, cGame* game, uint64_t now)
{
    In in = {sP.rx.buf, sP.rx.len, 0, 1};
    unsigned int why = kWhyNone;
    if (Get32(&in) != kMagicHello || !LayoutBuild(game, &sP.lay)) {
        PSend(c, kNetJoinFail, kWhyFormat, now);
        PFree();
        return;
    }
    if (!SameLayout(&sP.lay, &in, &why)) {
        HostLog("snapjoin", "slot %d's HELLO: its rollback set differs from ours", sP.joiner);
        PSend(c, kNetJoinFail, why, now);
        PFree();
        return;
    }
    const unsigned int keepHash = Get32(&in);
    sP.jCommits = (int)Get32(&in);
    const unsigned int nsec = Get32(&in);
    const unsigned char* sec = nsec <= kMaxSec ? GetBytes(&in, nsec * (unsigned int)sizeof(SecBlock)) : 0;
    const unsigned int nJ = Get32(&in);
    const unsigned int maxBlocks = sP.lay.nOther + (sP.lay.set.arenaLimit - sP.lay.set.lo[0]) / kPage;
    if (!in.ok || !sec || nJ < sP.lay.nOther || nJ > maxBlocks || nJ * 4u != in.n - in.at) {
        PSend(c, kNetJoinFail, kWhyFormat, now);
        PFree();
        return;
    }
    sP.jKeep = keepHash;
    sP.nJsec = nsec;
    free(sP.jSec);
    sP.jSec = (SecBlock*)malloc(nsec * sizeof(SecBlock) + 1);
    if (sP.jSec)
        memcpy(sP.jSec, sec, nsec * sizeof(SecBlock));
    free(sP.jHash);
    sP.jHash = (unsigned int*)malloc(nJ * 4u + 4u);
    if (!sP.jHash || !sP.jSec) {
        PSend(c, kNetJoinFail, kWhyFormat, now);
        PFree();
        return;
    }
    memcpy(sP.jHash, sP.rx.buf + in.at, nJ * 4u);
    sP.nJ = nJ;
    sP.phase = kPWait;
    sP.helloNs = now;
    HostLog("snapjoin", "slot %d's HELLO (attempt %d): %u blocks, %d commits: waiting for a snapshot that fits",
            sP.joiner, sP.attempt, nJ, sP.jCommits);
}

#ifndef SSX3_RELEASE_BUILD
/**
 * Round K12c, SSX3_NET_SNAPJOIN_EVIL (a test's aid on the partner; development builds only): one crafted word in the
 * snapshot's copy it sends (its hash then covers it, as a malicious partner's would), the first that fits in the
 * arena's blocks @p out (at @p addr, @p len bytes): "code" puts a code address that is no function's entry (an
 * anchor's address + 1) over a word that held a vtable address point (an object's vptr). The joiner refuses it
 * (ShapeCheck: a vptr here, another image address there). @return 1 when it crafted one
 */
int Tamper(const Layout* l, char* out, unsigned int b, unsigned int addr, unsigned int len)
{
    static int done;
    const char* e = getenv("SSX3_NET_SNAPJOIN_EVIL");
    if (done || !e || !*e || b < l->nOther)
        return 0;
    for (unsigned int k = 0; k + 4 <= len; k += 4) {
        unsigned int w;
        memcpy(&w, out + k, 4);
        if (PcPtrShape(w) != kPcPtrVtable || Masked(l, addr + k, 4))
            continue;
        if (strcmp(e, "code"))
            return 0;
        const unsigned int evil = (unsigned int)(unsigned long)&PcPtrTabAnchor + 1;
        memcpy(out + k, &evil, 4);
        HostLog("snapjoin", "SSX3_NET_SNAPJOIN_EVIL=%s: the word at %#x crafted: %#x -> %#x", e, addr + k, w, evil);
        return done = 1;
    }
    return 0;
}
#endif

/** Waiting: a snapshot past the joiner's park and our newest commit's settle, with the joiner's commits. */
void PWait(PcNetClient* c, cGame* game, uint64_t now)
{
    int settledAi;
    const int commits = PcNetFreeRideCommitState(&settledAi);
    int k = PcCtmCareerSlot(0) == sP.joiner ? 0 : PcCtmCareerSlot(1) == sP.joiner ? 1 : -1;
    const int parkTick = k >= 0 ? PcCtmWorldParkTick(k) : -1;
    if (commits > sP.jCommits) {            // the joiner's list is behind: it fetches the rest and replays it
        HostLog("snapjoin", "slot %d replayed %d commits, we have %d: it fetches the rest", sP.joiner, sP.jCommits,
                commits);
        PSend(c, kNetJoinRetry, (unsigned int)commits, now);
        PFree();
        return;
    }
    if (now - sP.helloNs > (uint64_t)kWaitMs * 1000000ull || parkTick < 0 || ForcedFail("partner")) {
        HostLog("snapjoin", "no snapshot fits slot %d's join (%s)", sP.joiner, parkTick < 0
                ? "its rider is not parked here" : ForcedFail("partner") ? "forced" : "the time ran out");
        PSend(c, kNetJoinFail, ForcedFail("partner") ? kWhyForced : kWhyNoSnapshot, now);
        PFree();
        return;
    }
    PcJoinSnap snap;
    if (commits != sP.jCommits || settledAi < 0 || !PcRollbackJoinPick(parkTick, &snap) || snap.aiTick <= settledAi)
        return;                             // (not yet: the next frame looks again)
    unsigned long long t0 = HostMonotonicNs();
    if (!LayoutBuild(game, &sP.lay)) {
        PSend(c, kNetJoinFail, kWhyRanges, now);
        PFree();
        return;
    }
    const Layout& l = sP.lay;
    if ((int)sP.nJsec != l.nsec || memcmp(sP.jSec, l.sec, sP.nJsec * sizeof(SecBlock))) {
        int first = -1;
        for (int i = 0; i < (int)sP.nJsec && i < l.nsec && first < 0; i++)
            if (memcmp(&sP.jSec[i], &l.sec[i], sizeof(SecBlock)))
                first = i;
        HostLog("snapjoin", "slot %d's section table differs from ours (%u blocks there, %d here; first at %d: %#x "
                "fill %#x flags %#x there, %#x fill %#x flags %#x here): no join", sP.joiner, sP.nJsec, l.nsec, first,
                first >= 0 ? sP.jSec[first].base : 0, first >= 0 ? sP.jSec[first].fill : 0,
                first >= 0 ? sP.jSec[first].flags : 0, first >= 0 ? l.sec[first].base : 0,
                first >= 0 ? l.sec[first].fill : 0, first >= 0 ? l.sec[first].flags : 0);
        PSend(c, kNetJoinFail, kWhySections, now);
        PFree();
        return;
    }
    if (sP.jKeep != l.set.keepHash)
        HostLog("snapjoin", "slot %d's kept-live ranges differ from ours (%08x, here %08x): its own stay its own",
                sP.joiner, sP.jKeep, l.set.keepHash);
    const unsigned int arenaJ = sP.nJ - l.nOther;
    const unsigned int arenaN = arenaJ > snap.arenaPages ? arenaJ : snap.arenaPages;
    const unsigned int nP = l.nOther + arenaN;
    unsigned int* pHash = (unsigned int*)malloc(nP * 4u + 4u);
    free(sP.d);
    sP.d = (unsigned int*)malloc(kMaxD * 4u);
    sP.nd = 0;
    free(sP.content);
    sP.content = 0;
    static char page[kPage];
    for (unsigned int b = 0; b < nP && pHash && sP.d; b++) {
        unsigned int addr, len, raw = 0;
        const char* src;
        if (!BlockAt(&l, b, &addr, &len)) {
            pHash[b] = ZeroHash();
        } else if (b < l.nOther) {
            int r = l.set.nset - 1;
            while (r > 1 && l.otherFirst[r] > b)
                r--;
            src = PcRollbackJoinRange(&snap, r);
            MaskedCopy(&l, page, src ? src + (addr - l.set.lo[r]) : 0, addr, len);
            pHash[b] = PlatPageHash(page);
        } else if ((src = PcRollbackJoinPage(&snap, b - l.nOther, &raw)) == 0) {
            pHash[b] = ZeroHash();
        } else if (Masked(&l, addr, len)) {
            MaskedCopy(&l, page, src, addr, len);
            pHash[b] = PlatPageHash(page);
        } else {
            pHash[b] = raw;
        }
        if (pHash[b] != (b < sP.nJ ? sP.jHash[b] : ZeroHash())) {
            if (sP.nd == kMaxD) {
                HostLog("snapjoin", "slot %d's join: more than %d blocks differ", sP.joiner, kMaxD);
                free(pHash);
                PSend(c, kNetJoinFail, kWhyTooMany, now);
                PFree();
                return;
            }
            sP.d[sP.nd++] = b;
        }
    }
    sP.content = (char*)malloc((unsigned long)sP.nd * kPage + 1);
    for (unsigned int i = 0; i < sP.nd && sP.content && pHash; i++) {  // the differing blocks' contents now (the
        unsigned int addr, len, raw;                                    // snapshot's view lasts this frame only)
        const unsigned int b = sP.d[i];
        char* out = sP.content + (unsigned long)i * kPage;
        BlockAt(&l, b, &addr, &len);
        const char* src = 0;
        if (b < l.nOther) {
            int r = l.set.nset - 1;
            while (r > 1 && l.otherFirst[r] > b)
                r--;
            src = PcRollbackJoinRange(&snap, r);
            src = src ? src + (addr - l.set.lo[r]) : 0;
        } else {
            src = PcRollbackJoinPage(&snap, b - l.nOther, &raw);
        }
        MaskedCopy(&l, out, src, addr, len);
#ifndef SSX3_RELEASE_BUILD
        Tamper(&l, out, b, addr, len);      // (round K12c: a test's crafted word)
#endif
        pHash[b] = PlatPageHash(out);       // (of the copy: a thread's write since the hash above, in a kept-live
    }                                       // range the joiner keeps its own of, would fail the joiner's check)
    Out o = {0, 0, 0, 1};
    Put32(&o, kMagicDiff);
    Put32(&o, (unsigned int)snap.raceTick);
    Put32(&o, (unsigned int)snap.aiTick);
    Put32(&o, (unsigned int)snap.finishTick);
    Put32(&o, nP);
    Put(&o, snap.pads, kPcRaceSnapBytes);
    Put(&o, pHash, nP * 4u);
    free(pHash);
    if (!o.ok || !sP.content || !sP.d) {
        free(o.p);
        PSend(c, kNetJoinFail, kWhyFormat, now);
        PFree();
        return;
    }
    sP.T = snap.raceTick;
    if (getenv("SSX3_NET_SNAPJOIN_DUMP")) {
        DebugDump("p_content.bin", sP.content, (unsigned long)sP.nd * kPage);
        DebugDump("p_d.bin", sP.d, sP.nd * 4u);
    }
    TxStart(&sP.tx, kDiff, sP.joiner, o.p, o.n);
    sP.phase = kPDiff;
    sP.phaseNs = now;
    HostLog("snapjoin", "slot %d's join: our snapshot of race tick %d (AI tick %d; its park at %d), %u blocks, %u "
            "differ: DIFF %u bytes (%.2f ms here)", sP.joiner, snap.raceTick, snap.aiTick, parkTick, nP, sP.nd, o.n,
            (HostMonotonicNs() - t0) / 1e6);
}

/** Open addressing over the joiner's chunk hashes (the copy instructions' sources). */
struct ChunkIndex {
    uint64_t* key;
    uint32_t* val;                  // chunk number + 1 (0: empty)
    uint32_t cap;
};

void PChunks(PcNetClient* c, uint64_t now)
{
    In in = {sP.rx.buf, sP.rx.len, 0, 1};
    if (Get32(&in) != kMagicChunks || Get32(&in) != sP.nd || in.n - in.at != sP.nd * (unsigned int)kChunks * 8u) {
        PSend(c, kNetJoinFail, kWhyFormat, now);
        PFree();
        return;
    }
    const unsigned int n = sP.nd * (unsigned int)kChunks;
    uint64_t* jh = (uint64_t*)malloc(n * 8u + 8u);
    for (unsigned int g = 0; g < n && jh; g++) {
        const unsigned int lo = Get32(&in);
        jh[g] = (uint64_t)lo | (uint64_t)Get32(&in) << 32;
    }
    ChunkIndex ix;
    ix.cap = 1;
    while (ix.cap < n * 2 + 2)
        ix.cap <<= 1;
    ix.key = (uint64_t*)malloc(ix.cap * 8u);
    ix.val = (uint32_t*)calloc(ix.cap, 4u);
    for (unsigned int g = 0; g < n && jh && ix.key && ix.val; g++) {
        uint64_t h = jh[g];
        uint32_t at = Mix32((uint32_t)h ^ (uint32_t)(h >> 32)) & (ix.cap - 1);
        while (ix.val[at] && ix.key[at] != h)
            at = (at + 1) & (ix.cap - 1);
        if (!ix.val[at]) {
            ix.key[at] = h;
            ix.val[at] = g + 1;
        }
    }
    Out o = {0, 0, 0, 1};
    Put32(&o, kMagicData);
    Put32(&o, sP.nd);
    unsigned int lits = 0, zeros = 0, copies = 0;
    static const unsigned char kZero[kChunk] = {0};
    for (unsigned int i = 0; i < sP.nd && jh && ix.key && ix.val; i++) {
        const unsigned char* page = (const unsigned char*)sP.content + (unsigned long)i * kPage;
        unsigned char bits[kChunks / 8];
        memset(bits, 0, sizeof bits);
        for (int k = 0; k < kChunks; k++)
            if (ChunkHash64(page + k * kChunk) != jh[i * kChunks + (unsigned int)k])
                bits[k / 8] |= (unsigned char)(1 << (k % 8));
        Put(&o, bits, sizeof bits);
        for (int k = 0; k < kChunks; k++) {
            if (!(bits[k / 8] >> (k % 8) & 1))
                continue;
            const unsigned char* ch = page + k * kChunk;
            const uint64_t h = ChunkHash64(ch);
            uint32_t at = Mix32((uint32_t)h ^ (uint32_t)(h >> 32)) & (ix.cap - 1);
            while (ix.val[at] && ix.key[at] != h)
                at = (at + 1) & (ix.cap - 1);
            unsigned char op;
            if (!memcmp(ch, kZero, kChunk)) {
                op = 1;
                Put(&o, &op, 1);
                zeros++;
            } else if (ix.val[at]) {
                op = 2;
                const uint32_t g = ix.val[at] - 1;
                Put(&o, &op, 1);
                Put(&o, &g, 4);
                copies++;
            } else {
                op = 0;
                Put(&o, &op, 1);
                Put(&o, ch, kChunk);
                lits++;
            }
        }
    }
    const int built = jh && ix.key && ix.val;
    free(jh);
    free(ix.key);
    free(ix.val);
    if (!o.ok || !built) {
        free(o.p);
        PSend(c, kNetJoinFail, kWhyFormat, now);
        PFree();
        return;
    }
    TxStart(&sP.tx, kData, sP.joiner, o.p, o.n);
    RxFree(&sP.rx);
    sP.phase = kPData;
    sP.phaseNs = now;
    HostLog("snapjoin", "slot %d's join: DATA %u bytes: %u chunks as bytes (%u bytes), %u zeros, %u copies of its own",
            sP.joiner, o.n, lits, lits * kChunk, zeros, copies);
}

} // namespace

// ==== the server ====================================================================================================

extern "C" int PcSnapJoinLodgeTicks(void)
{
    const char* e = getenv("SSX3_NET_LODGE_TICKS");
    return e && atoi(e) > 0 ? atoi(e) : kLodgeTicks;
}

extern "C" int PcSnapJoinWanted(int slot)
{
    // the user's call (2026-12-22, after K12c): off unless SSX3_NET_SNAPJOIN=1 (tests), so a co-op drop regroups
    // (K12's); the residual risk: CTM3_TECH.md 5.6
    const char* e = getenv("SSX3_NET_SNAPJOIN");
    if (slot < 0 || slot >= kNetMaxSlots || !PcCtmWorldOn() || !PcCtmCoop())
        return 0;
    const int k = PcCtmCareerSlot(0) == slot ? 0 : PcCtmCareerSlot(1) == slot ? 1 : -1;
    const int partner = k >= 0 ? PcCtmCareerSlot(1 - k) : -1;
    int settled;
    // round LODGE1: a rider back from its lodge joins from its own snapshot (SSX3_NET_LODGEJOIN=0: the regroup)
    const char* lodge = getenv("SSX3_NET_LODGEJOIN");
    const int park = k >= 0 ? PcCtmWorldRiderParked(k) : 0;
    const int may = park == kPcCtmParkLodge ? !(lodge && *lodge && !atoi(lodge))
                                              && PcRaceTick() - PcCtmWorldParkTick(k) <= PcSnapJoinLodgeTicks()
                    : park == kPcCtmParkDrop && e && atoi(e) == 1;
    const int wanted = may && partner >= 0 && !PcCtmWorldRiderParked(1 - k)
                       && PcNetServerSlotState(partner) == 0 && PcNetFreeRideCommitList(0, &settled, 0, 0) >= 0
                       && sSrv[slot].phase != kPcSnapJoinFailed;
    if (!wanted && park == kPcCtmParkLodge && sSrv[slot].phase == kPcSnapJoinNone) {
        HostLog("ctm", "snapjoin: slot %d is back from its lodge after %d ticks and cannot join (%d at most): the "
                "regroup", slot, PcRaceTick() - PcCtmWorldParkTick(k), PcSnapJoinLodgeTicks());
        sSrv[slot].phase = kPcSnapJoinFailed;   // (CoopDropHold: a plain rejoin has nothing to catch up from)
    }
    return wanted;
}

extern "C" int PcSnapJoinServerState(int slot)
{
    if (slot < 0 || slot >= kNetMaxSlots)
        return 0;
    if (sSrv[slot].phase)
        return sSrv[slot].phase;
    return gSrv && slot < gSrv->cfg.numSlots && gSrv->cl[slot].joining == 1 ? kPcSnapJoinJoining : 0;
}

extern "C" void PcSnapJoinServerIn(PcNetServer* s, int slot, const PcNetJoinMsg* m, uint64_t nowNs)
{
    gSrv = s;
    if (slot < 0 || slot >= kNetMaxSlots || slot >= s->cfg.numSlots)
        return;
    SrvJoin& j = sSrv[slot];
    static PcNetJoinMsg out;
    if (m->stream == kGive) {
        if (m->kind == kNetJoinAck && m->slot == kNetJoinServer && m->flags == (sGive[slot].n & 0xFF))
            TxAck(&sGive[slot].tx, m);
        return;
    }
    if (m->kind == kNetJoinReq && s->cl[slot].joining == 1) {
        if (j.phase == kPcSnapJoinNone) {
            const int k = PcCtmCareerSlot(0) == slot ? 0 : 1;
            j.phase = kPcSnapJoinJoining;
            j.partner = PcCtmCareerSlot(1 - k);
            j.relayed = 0;
            j.own = PcCtmWorldRiderParked(k) == kPcCtmParkLodge;
            HostLog("ctm", "snapjoin: slot %d asks for the commit list (%s; its partner: slot %d)", slot,
                    j.own ? "back from its lodge, its own snapshot" : "its partner's snapshot", j.partner);
        }
        if (j.phase != kPcSnapJoinJoining)
            return;
        enum { kPer = kNetJoinPart / 12 };
        int ai[kPer];
        unsigned long long mask[kPer];
        const int total = PcNetFreeRideCommitList((int)m->a, ai, mask, kPer);
        if (total < 0 || total > kMaxCommits) {
            SrvFail(s, slot, kWhyCommits, "the server's list", nowNs);
            return;
        }
        if (m->a == 0 && !j.listed) {
            j.listed = 1;
            HostLog("ctm", "snapjoin: slot %d: the segment's %d section commits sent", slot, total);
        }
        memset(&out, 0, sizeof out - sizeof out.data);
        out.kind = kNetJoinCommits;
        out.slot = kNetJoinServer;
        out.a = (uint32_t)total;
        out.b = m->a;
        for (int i = 0; i < kPer && (int)m->a + i < total; i++) {
            memcpy(out.data + out.len, &ai[i], 4);
            memcpy(out.data + out.len + 4, &mask[i], 8);
            out.len += 12;
        }
        PcNetServerSendJoin(s, slot, &out, nowNs);
        return;
    }
    if (m->kind == kNetJoinDone && m->slot == kNetJoinServer) {
        const int t = (int)m->a;
        if (j.phase == kPcSnapJoinJoining) {
            if (t <= 0 || t > s->lastClosed || t + 1 < s->logBase) {
                SrvFail(s, slot, kWhyServer, "its tick is outside the server's log", nowNs);
                return;
            }
            unsigned long long own = 0;     // round K12c: the restored state's hash must be the server's own
            const int k = PcCtmCareerSlot(0) == slot ? 0 : 1;
            const int unhashed = PcCtmWorldRiderParked(k) == kPcCtmParkLodge && t % kNetHashEvery;
            // (round LODGE1: a snapshot of its own just after a section commit is of no check's tick: the catch-up's
            // checks speak for it, before its rider unparks)
            if (!unhashed && (!PcNetServerInstantHash(t, &own) || own != m->bits)) {
                HostLog("ctm", "snapjoin: slot %d's state hash at race tick %d: %016llx, the server's %016llx%s", slot,
                        t, (unsigned long long)m->bits, own, own ? "" : " (none kept for that tick)");
                SrvFail(s, slot, kWhyStateHash, "the server's state hash", nowNs);
                return;
            }
            j.phase = kPcSnapJoinRestored;
            j.doneNs = nowNs;
            PcNetServerJoinEnd(s, slot, t, nowNs);
            if (j.own) {                    // round LODGE1: what was scheduled while it was away, and its career
                static int list[kMaxCmds][4];
                int n = PcCtmWorldSchedList(t, list, kMaxCmds);
                n += PcCtmMissionSchedList(t, list + n, kMaxCmds - n);
                for (int i = 0; i < n; i++) {
                    const unsigned int w[5] = {kGiveCmd, (unsigned int)list[i][0], (unsigned int)list[i][1],
                                               (unsigned int)list[i][2], (unsigned int)list[i][3]};
                    GiveAdd(slot, w, 5, 0, 0);
                }
                if (PcCtmSwapCount(k) > PcCtmSwapNow(k))
                    GiveCareer(slot, k, PcCtmSwapCount(k));
                HostLog("ctm", "snapjoin: slot %d is told %d commands of its absence%s", slot, n,
                        PcCtmSwapCount(k) > PcCtmSwapNow(k) ? " and its career" : "");
            } else {
                PcCtmWorldJoinEchoes(slot, t);
            }
            HostLog("ctm", "snapjoin: slot %d restored %s snapshot of race tick %d (%llu bytes relayed), its state "
                    "hash the server's (%016llx): its rider unparks once its player drives", slot,
                    j.own ? "its own" : "its partner's", t, (unsigned long long)j.relayed, own);
        }
        if (j.phase == kPcSnapJoinRestored && (!j.own || GiveHeld(slot))) {
            memset(&out, 0, sizeof out - sizeof out.data);
            out.kind = kNetJoinDone;
            out.slot = kNetJoinServer;
            out.a = m->a;
            PcNetServerSendJoin(s, slot, &out, nowNs);
        }
        return;
    }
    // relayed: between a joining slot and its partner, either way
    const int joiner = j.phase == kPcSnapJoinJoining && m->slot == j.partner ? slot
                       : m->slot < kNetMaxSlots && JoinerOf(slot) == m->slot ? m->slot : -1;
    if (joiner < 0) {
        // (round LODGE1: also before its first REQ: a joiner without a snapshot never asks for the list)
        if (m->kind == kNetJoinFail && m->slot == kNetJoinServer
            && (j.phase == kPcSnapJoinJoining || (j.phase == kPcSnapJoinNone && s->cl[slot].joining == 1)))
            SrvFail(s, slot, m->a, "the joiner's", nowNs);
        return;
    }
    if (m->kind != kNetJoinData && m->kind != kNetJoinAck && m->kind != kNetJoinRetry && m->kind != kNetJoinFail)
        return;
    if (sSrv[joiner].own)
        return;                             // round LODGE1: nothing goes between the two games on a lodge's return
    sSrv[joiner].relayed += m->len;
    if (sSrv[joiner].relayed > (uint64_t)kRelayCap) {
        SrvFail(s, joiner, kWhyBounds, "the relay's cap", nowNs);
        return;
    }
    out = *m;
    out.slot = (uint8_t)slot;
    PcNetServerSendJoin(s, m->slot, &out, nowNs);
    if (m->kind == kNetJoinFail)
        SrvFail(s, joiner, m->a, slot == joiner ? "the joiner's" : "the partner's", nowNs);
}

extern "C" void PcSnapGiveCareer(int p, int ver)
{
    const int away = PcCtmCareerSlot(p), stays = PcCtmCareerSlot(1 - p);
    (void)away;                             // (told once it has restored its snapshot: PcSnapJoinServerIn)
    if (stays >= 0)
        GiveCareer(stays, p, ver);
}

extern "C" void PcSnapGiveFailed(int slot)
{
    if (slot >= 0 && slot < kNetMaxSlots)
        sSrv[slot].phase = kPcSnapJoinFailed;   // (CoopDropHold: the regroup)
}

extern "C" int PcSnapGivesHeld(void)
{
    for (int i = 0; i < kNetMaxSlots; i++)
        if (!GiveHeld(i))
            return 0;
    return 1;
}

extern "C" void PcSnapJoinServerFrame(PcNetServer* s, uint64_t nowNs)
{
    gSrv = s;
    for (int i = 0; i < kNetMaxSlots && i < s->cfg.numSlots; i++) {
        Give& g = sGive[i];
        if (g.next && (!g.tx.on || TxDone(&g.tx))) {
            TxStart(&g.tx, kGive, i, g.next, g.nextLen);
            g.next = 0;
            g.nextLen = 0;
            g.n++;
        }
        TxPump(0, &g.tx, g.n & 0xFF, nowNs, s);
    }
    for (int i = 0; i < kNetMaxSlots && i < s->cfg.numSlots; i++) {
        SrvJoin& j = sSrv[i];
        const PcNetServerClient* c = &s->cl[i];
        if ((j.phase == kPcSnapJoinJoining || (j.phase == kPcSnapJoinNone && c->joining == 1))
            && nowNs - c->joinNs > (uint64_t)JoinMs() * 1000000ull) {
            j.partner = j.phase ? j.partner : -1;
            SrvFail(s, i, kWhyTimeout, "the server's clock", nowNs);
        }
        if (j.phase == kPcSnapJoinJoining && j.partner >= 0 && PcNetServerSlotState(j.partner) & 1)
            SrvFail(s, i, kWhyGone, "the partner's absence", nowNs);
        if (j.phase == kPcSnapJoinRestored && j.own && !PcSnapGivesHeld()
            && nowNs - j.doneNs > (uint64_t)kGiveMs * 1000000ull)
            SrvFail(s, i, kWhyTimeout, "a career not taken by both games", nowNs);
        if (j.phase == kPcSnapJoinRestored) {
            const int k = PcCtmCareerSlot(0) == i ? 0 : 1;
            if (!PcCtmWorldRiderParked(k)) {
                j.phase = kPcSnapJoinNone;
                s->cl[i].joining = 0;
                HostLog("ctm", "snapjoin: slot %d rides again %.1f s after its restore (race tick %d): the snapshot "
                        "join is complete", i, (nowNs - j.doneNs) / 1e9, PcRaceTick());
            }
        }
    }
}

// ==== the clients ===================================================================================================

extern "C" void PcSnapJoinSessionNew(void)
{
    TxFree(&sJ.tx);
    RxFree(&sJ.rx);
    free(sJ.myHash);
    free(sJ.pHash);
    free(sJ.d);
    free(sJ.orig);
    memset(&sJ, 0, sizeof sJ);
    RxFree(&sGiven.rx);
    memset(&sGiven, 0, sizeof sGiven);
    LoadFree();
    PFree();
}

extern "C" int PcSnapOwnKeep(PcNetClient* c, cGame* game)
{
    sOwn.have = 0;
    const uint64_t t0 = HostMonotonicNs();
    PcHeapBaseHash("leave");
    int settled;
    const int commits = PcNetFreeRideCommitState(&settled);
    PcJoinSnap* snap = (PcJoinSnap*)malloc(sizeof *snap);
    static Layout l;
    const char* why = ForcedFail("keep") ? "forced" : 0;
    if (why)
        ;
    else if (!snap || !c || !game || c->acc.slot >= kNetMaxSlots)
        why = "no session";
    else if (commits < 0 || commits > kMaxCommits || settled < 0
             || PcNetFreeRideCommitList(0, sOwn.commitAi, sOwn.commitMask, kMaxCommits) != commits)
        why = "its section commits have not settled";
    else if (!PcRollbackJoinPick(1, snap))
        why = "no snapshot";
    else if (snap->aiTick <= settled)
        why = "its snapshot is from before the newest section commit";
    else if (!LayoutBuild(game, &l))
        why = "no rollback set";
    else if (!PcHeapBaseWorld())
        why = "its world was not loaded as the others are";
    else if (!(sOwn.nquery = QueryWalk(sOwn.query)))
        why = "its list of painter queries does not read";
    const unsigned int n = why ? 0 : l.nOther + snap->arenaPages;
    if (!why && sOwn.cap < n) {
        free(sOwn.blocks);
        sOwn.blocks = (char*)malloc((unsigned long)n * kPage);
        sOwn.cap = sOwn.blocks ? n : 0;
        if (!sOwn.blocks)
            why = "no memory";
    }
    if (why) {
        HostLog("snapjoin", "own snapshot: none kept (%s): the return is a regroup", why);
        free(snap);
        return 0;
    }
    for (unsigned int b = 0; b < n; b++) {
        unsigned int addr, len;
        BlockAt(&l, b, &addr, &len);
        MaskedCopy(&l, sOwn.blocks + (unsigned long)b * kPage, SnapBlock(snap, &l, b, addr), addr, len);
    }
    sOwn.raceId = c->acc.raceId;
    sOwn.slot = c->acc.slot;
    sOwn.T = snap->raceTick;
    sOwn.aiT = snap->aiTick;
    sOwn.finT = snap->finishTick;
    memcpy(sOwn.pads, snap->pads, sizeof sOwn.pads);
    sOwn.set = l.set;
    sOwn.nOther = l.nOther;
    sOwn.arenaPages = snap->arenaPages;
    sOwn.nsec = l.nsec;
    memcpy(sOwn.sec, l.sec, sizeof sOwn.sec);
    sOwn.commits = commits;
    sOwn.world = PcHeapBaseWorld();
    sOwn.npool = PlatPresPoolTable(sOwn.pool, kMaxPool);
    sOwn.ntex = GfxTextureTable(sOwn.tex);
    StreamedTextures(game, sOwn.tex, sOwn.streamed);
    PcNetPathsKeep();
    sOwn.mpWorld = Resolver()->mp_World;
    sOwn.mpNash = Resolver()->mp_Nash;
    sOwn.nhost = PlatHostObjectTable(sOwn.host, kMaxHost);
    sOwn.hostLo = ~0u;
    sOwn.hostHi = 0;
    for (int i = 0; i < sOwn.nhost && i < kMaxHost; i++) {
        const PlatHostObject& h = sOwn.host[i];
        sOwn.hostLo = h.at < sOwn.hostLo ? h.at : sOwn.hostLo;
        sOwn.hostHi = h.at + h.size > sOwn.hostHi ? h.at + h.size : sOwn.hostHi;
    }
    sOwn.have = 1;
    free(snap);
    HostLog("snapjoin", "own snapshot of race tick %d kept for the return (%d ticks ago): %u blocks, %.1f MB, %d "
            "section commits, %.1f ms", sOwn.T, PcRaceTick() - sOwn.T, n, n * (kPage / 1048576.0), commits,
            (HostMonotonicNs() - t0) / 1e6);
    return 1;
}

extern "C" int PcSnapJoinJoining(void)
{
    return sJ.phase >= kJCommits && sJ.phase <= kJApply;
}

extern "C" void PcSnapJoinSectionsLoaded(cGame* game)
{
    if (sJ.own)
        return;                             // (nothing received: nothing to check it against)
    static SecBlock tab[kMaxSec];
    static LoadRef next[kMaxSec];
    const int n = SectionTable(game, tab, kMaxSec);
    int nn = 0;
    unsigned int kept = 0;
    for (int i = 0; i < n; i++) {
        if (!(tab[i].flags & 1) || !tab[i].fill || tab[i].fill > tab[i].size)
            continue;
        LoadRef& r = next[nn];
        r.base = tab[i].base;
        r.fill = tab[i].fill;
        r.flags = tab[i].flags;
        r.bytes = 0;
        for (int k = 0; k < sLoadN; k++)   // (a block unchanged since the last call keeps its first bytes)
            if (sLoad[k].bytes && sLoad[k].base == r.base && sLoad[k].fill == r.fill && sLoad[k].flags == r.flags) {
                r.bytes = sLoad[k].bytes;
                sLoad[k].bytes = 0;
            }
        if (!r.bytes && (r.bytes = (unsigned char*)malloc(r.fill)) != 0)
            memcpy(r.bytes, (const void*)(unsigned long)r.base, r.fill);
        if (r.bytes) {
            kept += r.fill;
            nn++;
        }
    }
    for (int k = 0; k < sLoadN; k++)        // (blocks freed or loaded again since)
        free(sLoad[k].bytes);
    memcpy(sLoad, next, (size_t)nn * sizeof next[0]);
    sLoadN = nn;
    HostLog("snapjoin", "section blocks as this process's load left them: %u KB kept (%d blocks)", kept / 1024, nn);
}

namespace {

void GivenTake(void)
{
    In in = {sGiven.rx.buf, sGiven.rx.len, 0, 1};
    while (in.ok && in.at < in.n && !sGiven.bad) {
        const unsigned int kind = Get32(&in);
        if (kind == kGiveCareer) {
            const int p = (int)Get32(&in), ver = (int)Get32(&in);
            const unsigned int n = Get32(&in);
            const unsigned char* d = n <= kPcCtmFileMax ? GetBytes(&in, (n + 3) & ~3u) : 0;
            char err[200] = "cut short";
            if (!d || ForcedFail("career") || !PcCtmSwapGive(p, ver, d, n, err, sizeof err)) {
                HostLog("snapjoin", "a career from the server (rider %d, visit %d) refused: %s", p, ver, err);
                sGiven.bad = 1;
            }
        } else if (kind == kGiveCmd) {
            int w[4];
            for (int i = 0; i < 4; i++)
                w[i] = (int)Get32(&in);
            if (in.ok)
                PcCtmWorldSchedTake(w[0], w[1], w[2], w[3]);
        } else {
            sGiven.bad = 1;
        }
    }
    sGiven.bad |= !in.ok;
}

} // namespace

extern "C" void PcSnapJoinClientIn(PcNetClient* c, const PcNetJoinMsg* m, uint64_t nowNs)
{
    if (m->slot == kNetJoinServer && m->stream == kGive) {
        if (m->kind != kNetJoinData)
            return;
        if (!sGiven.rx.on || sGiven.flags != m->flags) {
            if (sGiven.rx.on && ((m->flags - sGiven.flags) & 0x80))
                return;                     // (an older one's repeat)
            RxFree(&sGiven.rx);
            sGiven.flags = m->flags;
            sGiven.bad = 0;
        }
        const int was = sGiven.rx.done;
        if (!RxTake(&sGiven.rx, m))
            sGiven.bad = 1;
        else if (sGiven.rx.done && !was)
            GivenTake();
        return;
    }
    if (m->slot == kNetJoinServer) {
        if (m->kind == kNetJoinCommits && sJ.phase == kJCommits) {
            if (m->a > kMaxCommits || m->b != sJ.have || m->len % 12 || m->b + m->len / 12 > m->a) {
                JFail(c, kWhyCommits, nowNs);
                return;
            }
            sJ.total = m->a;
            sJ.listed = 1;
            for (unsigned int i = 0; i < m->len / 12u; i++) {
                memcpy(&sJ.commitAi[sJ.have], m->data + i * 12, 4);
                memcpy(&sJ.commitMask[sJ.have], m->data + i * 12 + 4, 8);
                sJ.have++;
            }
            sJ.reqNs = 0;                   // (the next part at once)
        } else if (m->kind == kNetJoinDone && sJ.phase == kJDone && (int)m->a == sJ.T) {
            sJ.phase = kJFinished;
            HostLog("snapjoin", "the server took the restore of race tick %d: the catch-up runs", sJ.T);
        } else if (m->kind == kNetJoinFail) {
            if (PcSnapJoinJoining() || sJ.phase == kJDone)
                JFail(c, m->a, nowNs);
            if (sP.phase != kPOff)
                PFree();
        }
        return;
    }
    if (m->slot >= kNetMaxSlots || !PartnerJoins())
        return;                             // (round LODGE1: off, no word of another player's game is taken or given)
    const int toJoiner = (m->kind == kNetJoinData && (m->stream == kDiff || m->stream == kData))
                         || (m->kind == kNetJoinAck && (m->stream == kHello || m->stream == kChunkHashes))
                         || m->kind == kNetJoinRetry
                         || (m->kind == kNetJoinFail && PcSnapJoinJoining() && m->slot == sJ.partner);
    if (toJoiner) {                         // the joiner's: from its partner
        if (!PcSnapJoinJoining() || m->slot != sJ.partner || m->flags != (sJ.attempt & 0xFF))
            return;
        sJ.down += m->kind == kNetJoinData ? m->len : 0;
        if (m->kind == kNetJoinFail) {
            JFail(c, m->a, nowNs);
        } else if (m->kind == kNetJoinRetry) {
            if (sJ.phase == kJHello || sJ.phase == kJChunks) {
                HostLog("snapjoin", "the partner has %u commits: fetching the rest", m->a);
                sJ.phase = kJCommits;
                sJ.reqNs = 0;
                TxFree(&sJ.tx);
                RxFree(&sJ.rx);
            }
        } else if (m->kind == kNetJoinData && sJ.phase == kJChunks && m->stream == kDiff) {
            if (sJ.rx.stream == kDiff)
                sJ.rx.dirty = 1;            // (a repeat of the DIFF's: acknowledged again)
        } else if (m->kind == kNetJoinData && (sJ.phase == kJHello || sJ.phase == kJChunks)) {
            if ((sJ.phase == kJHello) != (m->stream == kDiff) || !RxTake(&sJ.rx, m))
                JFail(c, kWhyFormat, nowNs);
        } else if (m->kind == kNetJoinAck) {
            TxAck(&sJ.tx, m);
        }
        return;
    }
    // the partner's: from a joiner (streams 1, 3; acks of 2, 4)
    if (m->kind == kNetJoinFail) {
        if (sP.phase != kPOff && m->slot == sP.joiner)
            PFree();
        return;
    }
    if (m->kind == kNetJoinAck) {
        if (sP.phase != kPOff && m->slot == sP.joiner && m->flags == sP.attempt)
            TxAck(&sP.tx, m);
        return;
    }
    if (m->kind != kNetJoinData)
        return;
    if (m->stream == kHello && (sP.phase == kPOff || m->flags != sP.attempt || m->slot != sP.joiner)) {
        if (sP.phase != kPOff && m->slot == sP.joiner && ((m->flags - sP.attempt) & 0x80))
            return;                         // (an older attempt's)
        PFree();
        sP.joiner = m->slot;
        sP.attempt = m->flags;
        sP.phase = kPWait;                  // (receiving: PHello at the stream's end)
        sP.helloNs = nowNs;
        sP.nJ = 0;
    }
    if (m->slot != sP.joiner || m->flags != sP.attempt)
        return;
    if ((m->stream == kHello && sP.phase == kPWait && !sP.nJ) || (m->stream == kChunkHashes && sP.phase == kPDiff)) {
        if (!RxTake(&sP.rx, m)) {
            PSend(c, kNetJoinFail, kWhyFormat, nowNs);
            PFree();
        }
    } else if (m->stream == kHello || m->stream == kChunkHashes) {
        sP.rx.dirty = 1;                    // (a repeat: acknowledged again)
    }
}

extern "C" int PcSnapJoinClientFrame(PcNetClient* c, cGame* game, uint64_t now)
{
    const int slot = c->acc.slot;
    if (!sGiven.bad)
        RxAck(c, &sGiven.rx, kNetJoinServer, sGiven.flags, now);
    // ---- the partner's service (any client of a co-op world) ----
    if (sP.phase != kPOff && game) {
        if (sP.phase == kPWait && sP.rx.on && sP.rx.done && sP.rx.stream == kHello && !sP.nJ)
            PHello(c, game, now);
        else if (sP.phase == kPWait && sP.nJ)
            PWait(c, game, now);
        else if (sP.phase == kPDiff && sP.rx.on && sP.rx.done && sP.rx.stream == kChunkHashes)
            PChunks(c, now);                // (the HELLO's stream stays held until the chunk hashes' first part)
        if (sP.phase != kPOff) {
            const int att = sP.attempt;
            RxAck(c, &sP.rx, sP.joiner, att, now);
            TxPump(c, &sP.tx, att, now);
            if (sP.phase == kPData && TxDone(&sP.tx)) {
                HostLog("snapjoin", "slot %d's join: every part delivered (%llu bytes sent)", sP.joiner,
                        (unsigned long long)sP.tx.bytes);
                PFree();
            } else if (now - sP.helloNs > (uint64_t)(kWaitMs + 60000) * 1000000ull) {
                PFree();                    // (a join that went quiet)
            }
        }
    }
    // ---- the joiner ----
    if (sJ.phase == kJOff) {
        if (!c->join || !game || slot >= kNetMaxSlots)
            return 0;
        memset(&sJ, 0, sizeof sJ);
        sJ.phase = kJCommits;
        sJ.startNs = sJ.phaseNs = now;
        sJ.partner = PcCtmCareerSlot(0) == slot ? PcCtmCareerSlot(1) : PcCtmCareerSlot(0);
        sJ.own = sOwn.have && sOwn.raceId == c->acc.raceId && sOwn.slot == slot;
        PcCtmWorldJoined(-1);
        HostLog("snapjoin", "slot %d joins from %s snapshot (its partner: slot %d): the commit list first", slot,
                sJ.own ? "its own" : "its partner's", sJ.partner);
        if (!sJ.own && !PartnerJoins()) {
            JFail(c, kWhyNoSnapshot, now);
            return 1;
        }
        if (sJ.partner < 0 || sJ.partner == slot || !PcCtmWorldOn()) {
            JFail(c, kWhyServer, now);
            return 1;
        }
    }
    if (sJ.phase == kJFinished || sJ.phase == kJOff)
        return 0;
    PcNetClientPoll(c, now);
    PcNetClientKeepAlive(c, now);
    if (sJ.phase == kJHello || sJ.phase == kJChunks) {
        const int att = sJ.attempt & 0xFF;
        RxAck(c, &sJ.rx, sJ.partner, att, now);
        const uint64_t before = sJ.tx.bytes;
        TxPump(c, &sJ.tx, att, now);
        sJ.up += sJ.tx.bytes - before;
        if (now - sJ.phaseNs > 45000000000ull)
            JFail(c, kWhyTimeout, now);
    }
    static PcNetJoinMsg m;
    switch (sJ.phase) {
    case kJCommits:
        if (sJ.listed && sJ.have == sJ.total && sJ.own) {
            if ((int)sJ.total < sOwn.commits || memcmp(sJ.commitAi, sOwn.commitAi, sOwn.commits * sizeof(int))
                || memcmp(sJ.commitMask, sOwn.commitMask, sOwn.commits * sizeof sOwn.commitMask[0])) {
                JFail(c, kWhyCommits, now);
                break;
            }
            if (ForcedFail("list")) {
                JFail(c, kWhyForced, now);
                break;
            }
            PcNetFreeRideReplay(sOwn.commitMask, sOwn.commits);     // (the later ones: the catch-up's own)
            sJ.phase = kJReplay;
            sJ.phaseNs = now;
            break;
        }
        if (sJ.listed && sJ.have == sJ.total) {
            PcSnapJoinSectionsLoaded(game);     // (the segment's start as this process loaded it)
            PcNetFreeRideReplay(sJ.commitMask, (int)sJ.total);
            sJ.phase = kJReplay;
            sJ.phaseNs = now;
            break;
        }
        if (!sJ.reqNs || now - sJ.reqNs > 250000000ull) {
            memset(&m, 0, sizeof m - sizeof m.data);
            m.kind = kNetJoinReq;
            m.slot = kNetJoinServer;
            m.a = sJ.have;
            JSend(c, &m, now);
            sJ.reqNs = now;
        }
        break;
    case kJReplay:
        if (PcNetFreeRideReplayLeft() == 0 && sJ.own) {
            if (ForcedFail("restore")) {
                JFail(c, kWhyForced, now);
                break;
            }
            if (!OwnApply(c, game, now))
                break;                      // (failed, or the sound thread is busy: the next frame again)
            sOwn.have = 0;
            free(sOwn.blocks);              // (56 MB of a 32-bit process: the next visit takes them again)
            sOwn.blocks = 0;
            sOwn.cap = 0;
            sJ.stateHash ^= ForcedFail("hash");
            sJ.phase = kJDone;
            sJ.phaseNs = now;
            sJ.reqNs = 0;
            PcNetFreeRideReplayEnd();
            PcCtmWorldJoined(sJ.T);
            if (!PcNetClientJoinAt(c, sJ.T)) {
                JFail(c, kWhyApply, now);
                return 1;
            }
            return 3;
        }
        if (PcNetFreeRideReplayLeft() == 0) {
            if (ForcedFail("hello")) {
                JFail(c, kWhyForced, now);
                break;
            }
            const char* why;                // round K12c: the received words are checked against it (the server
            if (!PcPtrTabReady(&why) || ForcedFail("table")) {     // hears a failure once it has the request)
                HostLog("snapjoin", "no snapshot join: %s", ForcedFail("table") ? "forced" : why);
                JFail(c, kWhyNoTable, now);
                break;
            }
            HostLog("snapjoin", "the %u commits replayed in %.1f s (AI tick %d)", sJ.total, (now - sJ.phaseNs) / 1e9,
                    game && game->AI ? game->AI->AITick : -1);
            JHello(c, game, now);
            break;
        }
        if (now - sJ.phaseNs > 60000000000ull)
            JFail(c, kWhyTimeout, now);
        return PcNetFreeRideReplayLeft() > 0 ? 2 : 1;
    case kJHello:
        if (sJ.rx.on && sJ.rx.done && sJ.rx.stream == kDiff)
            JDiff(c, now);
        break;
    case kJChunks:
        if (sJ.rx.on && sJ.rx.done && sJ.rx.stream == kData && JData(c, game, now)) {
            sJ.phase = kJDone;
            sJ.phaseNs = now;
            sJ.reqNs = 0;
            PcNetFreeRideReplayEnd();
            LoadFree();
            PcCtmWorldJoined(sJ.T);
            if (!PcNetClientJoinAt(c, sJ.T)) {
                JFail(c, kWhyApply, now);   // (restored, but no log: the server's regroup)
                return 1;
            }
            return 3;                       // (the caller: the frames go on after the snapshot's tick)
        }
        break;
    case kJDone:
        if (!sJ.reqNs || now - sJ.reqNs > 250000000ull) {
            memset(&m, 0, sizeof m - sizeof m.data);
            m.kind = kNetJoinDone;
            m.slot = kNetJoinServer;
            m.a = (uint32_t)sJ.T;
            m.bits = sJ.stateHash;          // (round K12c: the server's word on the restored state)
            JSend(c, &m, now);
            sJ.reqNs = now;
        }
        return 1;                           // (round K12c: no tick until the server takes the restore)
    case kJFailed:
        if (now - sJ.phaseNs > 1000000000ull) {
            sJ.phaseNs = now;               // (resent: the server ends the segment: the regroup)
            memset(&m, 0, sizeof m - sizeof m.data);
            m.kind = kNetJoinFail;
            m.slot = kNetJoinServer;
            m.a = sJ.why;
            JSend(c, &m, now);
        }
        return 1;
    default:
        break;
    }
    return sJ.phase == kJDone || sJ.phase == kJFinished ? 0 : 1;
}
