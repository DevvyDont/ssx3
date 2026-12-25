#include "common.h"
#include "vu0.h"
#include "plat/eesystem.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "render/bxps2deferman.h"
#include "render/bxps2tex.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/transformmodifier.h"
#include "object/splinemodifier.h"
#include "object/railmodifier.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "render/ps2scratchpad.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"
#include "render/bxps2ds.h"
#include "render/graphicsman.h"
#include "render/lightman.h"
#include "sce/eekernel.h"
#include "bx/math3d.h"

// R5900 128-bit GPR quadword, for functions that copy a 16-byte block via a
// single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

#ifdef SKIP_ASM
struct sGifPacket {
    int qwc;        // 0x0
    ulong* cur;     // 0x4
};

extern "C" void gsPacket_addScissor(sGifPacket* pkt, int x, int w, int y, int height);
extern "C" void gsPacket_addClamp(sGifPacket* pkt, int mode, int ctx);
extern "C" void gsPacket_addZBuf(sGifPacket* pkt, unsigned int zbp, unsigned int psm, int zmsk, int ctx);
struct sRmGsPacket {
    int count;      // 0x0
    ulong* ptr;     // 0x4
};

extern "C" void gsPacket_addTest(sRmGsPacket* pkt, int ztest, int atest, unsigned int aref, int ctx);
struct sRmPkt27A8 {
    int count;      // 0x0
    ulong* cur;     // 0x4
    ulong* base;    // 0x8
};

extern "C" void gsPacket_writeHeader(sRmPkt27A8* self, ulong** pp, int mode);
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", appendPacket__12tDeferBucketii);
#ifdef SKIP_ASM
/**
 * Appends a DMA packet to a draw bucket's chain.
 *
 * The first packet becomes the head (+0xC); later ones are linked by turning the previous tail's tag (through the
 * uncached-accelerated mirror, | 0x30000000) into a NEXT tag to the new packet. The tail (+0x10) becomes tail.
 *
 * @param packet  start of the packet
 * @param tail  address of its closing tag
 */
// PORT: 64-bit DMA tag writes (ulong) and addresses held in int.
void tDeferBucket::appendPacket(int packet, int tail)
{
    if (mPacket != 0) {
        ulong* tag = (ulong*)(mTail | 0x30000000);
        tag[0] = ((ulong)packet << 32) | 0x20000000;
        tag[1] = 0;
        mTail = tail;
    } else {
        mPacket = packet;
        mTail = tail;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", buildPresetStates__16cPS2DeferManager);
#ifdef SKIP_ASM
extern "C" void resetFrame__16cPS2DeferManager(cPS2DeferManager* self);





extern sDrawState sDrawState_s_defaultDrawState_29B8 __asm__("sDrawState_s_defaultDrawState");

static inline void set0_29B8(cPS2GraphicsMan* ctx, unsigned int mask, int shift, unsigned int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[0] = (ctx->m_pCurrentDrawState->m_bitGroups[0] & ~mask) | ((v << shift) & mask);
}

static inline void set1_29B8(cPS2GraphicsMan* ctx, unsigned int mask, int shift, unsigned int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[1] = (ctx->m_pCurrentDrawState->m_bitGroups[1] & ~mask) | ((v << shift) & mask);
}

static inline void set2_29B8(cPS2GraphicsMan* ctx, unsigned int mask, int shift, unsigned int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[2] = (ctx->m_pCurrentDrawState->m_bitGroups[2] & ~mask) | ((v << shift) & mask);
}

static inline cDrawStateList* save_29B8(cPS2DeferManager* self, cPS2GraphicsMan* ctx)
{
    sDrawState* src = ctx->m_pCurrentDrawState;
    cDrawStateList* d = &((&self->mDrawStates[0]))[self->mUsedDrawStates++];
    d->mDrawState = *src;
    return d;
}

/**
 * Builds the defer manager's three preset draw states.
 *
 * Clears the static base (+0x57484) and resets the manager (cPS2DeferManager::resetFrame). Starting from sDrawState_s_defaultDrawState
 * in the current draw-state slot of cGraphicsMan_TheGraphicsMan, it edits the state bit fields three times and saves
 * each copy into the draw-state array (+0x51484, count +0x51480): the presets at +0x57488, +0x5748C and +0x57490
 * (mpPresetStates). The base is then set to the count so later resets keep them.
 */
void cPS2DeferManager::buildPresetStates()
{
    mNumStaticStates = 0;
    resetFrame();
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    *ctx->m_pCurrentDrawState = sDrawState_s_defaultDrawState_29B8;
    set1_29B8(ctx, 0x3, 0, 0);
    set2_29B8(ctx, 0x1FFFFC00, 10, 0);
    set1_29B8(ctx, 0x1800000, 23, 1);
    set1_29B8(ctx, 0x300000, 20, 0);
    set1_29B8(ctx, 0xFF000, 12, 20);
    set0_29B8(ctx, 0x30, 4, 3);
    set0_29B8(ctx, 0x3C0, 6, 3);
    set1_29B8(ctx, 0x7C, 2, 1);
    set1_29B8(ctx, 0xF80, 7, 17);
    mpPresetStates[0] = (cDrawStateList*)save_29B8((this), ctx);
    set1_29B8(ctx, 0xF80, 7, 2);
    mpPresetStates[1] = (cDrawStateList*)save_29B8((this), ctx);
    set1_29B8(ctx, 0x7C, 2, 5);
    set1_29B8(ctx, 0xF80, 7, 3);
    set1_29B8(ctx, 0x3, 0, 1);
    set2_29B8(ctx, 0x1FFFFC00, 10, 0);
    set1_29B8(ctx, 0x1800000, 23, 1);
    set1_29B8(ctx, 0x300000, 20, 3);
    set1_29B8(ctx, 0xFF000, 12, 92);
    mpPresetStates[2] = (cDrawStateList*)save_29B8((this), ctx);
    mNumStaticStates = mUsedDrawStates;
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", resetFrame__16cPS2DeferManager);
#ifdef SKIP_ASM
extern "C" void InvalidDCache(void* begin, void* end);
extern "C" void scratchpad_storeSpareArea(void* base, int size, int mode);
extern "C" void MEM_fill(void* dst, int c, int n);

struct sRail20_2CC8 {
    int v[5];
};

extern sRail20_2CC8 sDrawState_s_defaultDrawState;

/**
 * Resets the defer manager for a new frame.
 *
 * Zeroes the record count (+0x0) and the bucket count (+0x57494), drops the draw states saved after the presets
 * (+0x51480 = +0x57484), clears the two 0x400-byte hash tables at +0x674A0 and +0x678A0 by DMA from the zero-filled
 * scratchpad (cPS2ScratchPad::freeSpace), zeroes the sort-item count (+0x67CA4) and the scissor count (+0x6AED0), sets
 * the current draw state (+0x69CA8) to sDrawState_s_defaultDrawState, and the current matrix (+0x69CC0) and scissor
 * (+0x69CC4) to
 * -1 with no cached matrices (+0x69CC8).
 */
void cPS2DeferManager::resetFrame()
{
    mNumSubmitDMA = 0;
    mUsedStates = 0;
    mUsedDrawStates = mNumStaticStates;
    char* stateHashTable = (char*)&mStateHash[0];
    InvalidDCache(stateHashTable, ((char*)this) + 0x6789F);
    char* nodeHashTable = (char*)&mBucketHash[0];
    InvalidDCache(nodeHashTable, ((char*)this) + 0x67C9F);
    MEM_fill(cPS2ScratchPad::freeSpace, 0, 0x400);
    scratchpad_storeSpareArea(stateHashTable, 0x400, 2);
    scratchpad_storeSpareArea(nodeHashTable, 0x400, 2);
    mNumSortItems = 0;
    sRail20_2CC8* currentState = (sRail20_2CC8*)(&mCurrentState);
    *currentState = sDrawState_s_defaultDrawState;
    mIndexPort = 0;
    mActiveViewIndex = -1;
    mIndexView = 0;
    mActivePortIndex = -1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", bucketRecords__16cPS2DeferManager);
#ifdef SKIP_ASM
extern "C" void* claimAndLoadBuffer__14cPS2ScratchPadUiii(void* ring, void* src, int size, int flags);


// A bucket: one (state, textures, matrix) combination with its DMA chain (0x20; REF structs/render.md "Bucket").
struct sRmNode_2DE8 {
    unsigned int* state;    // 0x0
    int key;                // 0x4  textures (short[2])
    int mtxIndex;           // 0x8
    int packet;             // 0xC  first packet start (CALL target)
    int tail;               // 0x10 last packet end
    int linked;             // 0x14 chained flag
    sRmNode_2DE8* link;     // 0x18 next in chain
    sRmNode_2DE8* next;     // 0x1C hash next
};

struct sRmSortItem_2DE8 {
    unsigned int key;
    sRmNode_2DE8* node;
};

struct sRmBatch_2DE8 {
    int count;                          // 0x0
    char pad_0x4[0x7C];
    tDeferSubmit entries[0xA29];       // 0x80
    char pad_0x51500[0x57494 - 0x51500];
    int nNodes;                         // 0x57494
    sRmNode_2DE8 nodes[0x800];          // 0x57498
    sRmNode_2DE8* stateHash[0x100];     // 0x67498 (unused here)
    char pad_0x67898[0x678A0 - 0x67898];
    sRmNode_2DE8* nodeHash[0x100];      // 0x678A0
    sRmNode_2DE8* last;                 // 0x67CA0
    int nItems;                         // 0x67CA4
    sRmSortItem_2DE8 items[1];          // 0x67CA8
};

// REF n2-render-layer.md: InternState, FindBucket, AppendPacket (0x362978).
extern "C" unsigned int* Find__16cPS2DeferManagerRC10sDrawStateUc(sRmBatch_2DE8* self, tDeferSubmit* e, int hash);
extern "C" sRmNode_2DE8* Find1__16cPS2DeferManagerP14cDrawStateListiUci(sRmBatch_2DE8* self, unsigned int* state, int key, int hash, int mtxIndex);

union sRmTexKey_2DE8 {
    int i;
    struct { short u; short v; } s;
    void set(short u_, short v_) { s.u = u_; s.v = v_; }
};

static inline int hashPart_2DE8(int x, int s)
{
    return (((x >> s) << 5) + x) >> s;
}

static inline int hash8_2DE8(int x)
{
    return (hashPart_2DE8(x, 0) ^ hashPart_2DE8(x, 8) ^ hashPart_2DE8(x, 16) ^ hashPart_2DE8(x, 24)) & 0xFF;
}

static inline int nodeHash_2DE8(unsigned int* state, int key)
{
    int lo = (short)key;
    int hi = key >> 16;
    return hash8_2DE8((int)state ^ (lo | ((hi + 2) << 16)));
}

static inline sRmNode_2DE8* newNode_2DE8(sRmBatch_2DE8* self, unsigned int* state, int key, int mtxIndex)
{
    sRmNode_2DE8* n = &self->nodes[self->nNodes++];
    n->state = state;
    n->key = key;
    n->mtxIndex = mtxIndex;
    n->packet = 0;
    n->linked = 0;
    n->link = 0;
    return n;
}

static inline unsigned int* findState_2DE8(sRmBatch_2DE8* self, tDeferSubmit* e)
{
    int x = e->mDrawState.m_bitGroups[0] ^ e->mDrawState.m_bitGroups[1] ^ e->mDrawState.m_bitGroups[2] ^ e->mDrawState.m_bitGroups[3];
    return Find__16cPS2DeferManagerRC10sDrawStateUc(self, e, hash8_2DE8(x));
}

static inline void addEntry_2DE8(sRmBatch_2DE8* self, tDeferSubmit* e, unsigned int* state, int key)
{
    sRmNode_2DE8* node;
    if (e->mContinuation != 0)
        node = 0;
    else
        node = Find1__16cPS2DeferManagerP14cDrawStateListiUci(self, state, key, nodeHash_2DE8(state, key), e->mViewIndex);
    if (node == 0) {
        sRmNode_2DE8* n = newNode_2DE8(self, state, key, e->mViewIndex);
        node = n;
        if (e->mContinuation != 0 && self->last != 0) {
            node->linked = 1;
        } else {
            unsigned int sortKey = sDrawState_makeSortKey(state, key);
            int h = nodeHash_2DE8(state, key);
            n->next = self->nodeHash[h];
            self->nodeHash[h] = n;
            self->items[self->nItems].key = sortKey;
            self->items[self->nItems++].node = n;
        }
    }
    ((tDeferBucket*)node)->appendPacket(e->mPacket, e->mTail);
    if (e->mContinuation != 0) {
        sRmNode_2DE8* prev = self->last;
        if (prev != 0) {
            prev->link = node;
            prev->linked = 1;
        }
    }
    self->last = node;
}

/**
 * Files the frame's deferred draw records into buckets by draw state, textures and matrix.
 *
 * Streams the 0x80-byte records (+0x80, count +0x0) through the scratchpad ring SPRMan in chunks. For each it finds
 * the shared state (cPS2DeferManager::Find) and, unless it continues the previous record, the bucket with the same state,
 * texture pair and matrix index (cPS2DeferManager::Find1). A new bucket is added to the hash and gets a sort item with the key
 * from sDrawState_makeSortKey; continuation records are chained to the previous bucket. The record's packet is appended to the
 * bucket with tDeferBucket::appendPacket.
 *
 * @param vself  the defer manager
 */
// PORT: (int) of a pointer for hashing.
void cPS2DeferManager::bucketRecords()
{
    sRmBatch_2DE8* self = (sRmBatch_2DE8*)this;
    self->last = 0;
    SyncDCache(self->entries, (char*)&self->entries[self->count] - 1);
    cPS2ScratchPad* ring = (cPS2ScratchPad*)SPRMan;
    int bytes = *(int*)((char*)ring + 0x10) << 4;
    int chunk = bytes / sizeof(tDeferSubmit);
    int nChunks = self->count / chunk;
    int chunkBytes = chunk * sizeof(tDeferSubmit);
    tDeferSubmit* buf = (tDeferSubmit*)claimAndLoadBuffer__14cPS2ScratchPadUiii(ring, self->entries, chunkBytes, 4);
    for (int i = 0; i < nChunks; i++) {
        tDeferSubmit* next = (tDeferSubmit*)claimAndLoadBuffer__14cPS2ScratchPadUiii(ring, &self->entries[(i + 1) * chunk], chunkBytes, 4);
        for (int j = 0; j < chunk; j++) {
            tDeferSubmit* drawRecord = &buf[j];
            unsigned int* state = findState_2DE8(self, drawRecord);
            sRmTexKey_2DE8 key;
            key.set(drawRecord->mDrawState.m_textureState.m_texid[0], drawRecord->mDrawState.m_textureState.m_texid[1]);
            addEntry_2DE8(self, drawRecord, state, key.i);
        }
        buf = next;
        ring->advanceBuffer();
        dma_waitToScratchpadIdle();
    }
    dma_waitToScratchpadIdle();
    for (int j = 0; j < self->count - chunk * nChunks; j++) {
        tDeferSubmit* drawRecord = &buf[j];
        unsigned int* state = findState_2DE8(self, drawRecord);
        sRmTexKey_2DE8 key;
        key.set(drawRecord->mDrawState.m_textureState.m_texid[0], drawRecord->mDrawState.m_textureState.m_texid[1]);
        addEntry_2DE8(self, drawRecord, state, key.i);
    }
    ring->advanceBuffer();
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", cPS2DeferManager_buildDmaChains);
#ifdef SKIP_ASM
extern char* cGraphicsMan_TheGraphicsMan_railmodifier __asm__("cGraphicsMan_TheGraphicsMan");
extern "C" void writeDefaultState__16cPS2DeferManagerPPUl(cPS2DeferManager* self, ulong** pp);
extern "C" void sortItems__16cPS2DeferManager(cPS2DeferManager* self);
extern "C" void cPS2DeferManager_writeStateChange(void* self, unsigned int* state, int layer, ulong** pp);


struct sRmSortItem_3490 {
    unsigned int key;
    tDeferBucket* node;
};

struct sRmBatch_3490 {
    char pad_0x0[0x67CA4];
    int nItems;                         // 0x67CA4
    sRmSortItem_3490 items[0x400];      // 0x67CA8
    sRail20_2CC8 state;                 // 0x69CA8
    char pad_0x69CBC[0x69CC4 - 0x69CBC];
    int lastTex;                        // 0x69CC4
};

struct sRmTexUse_3490 {
    int first;
    int count;
};

struct sRmPassTypes_3490 {
    int v[2];
};

extern sRmTexUse_3490 cPS2DeferManager_textureUseTable_3490[] __asm__("cPS2DeferManager_textureUseTable");

static inline void resetState_3490(sRail20_2CC8* d)
{
    *d = sDrawState_s_defaultDrawState;
}

/**
 * Builds the frame's DMA chains from the deferred draw records.
 *
 * Buckets the records (cPS2DeferManager::bucketRecords), writes the default state (cPS2DeferManager::writeDefaultState), sorts the buckets (cPS2DeferManager::sortItems),
 * resets the texture use table (resetTextureUseTable) and prepares the texture manager (cGraphicsMan_TheGraphicsMan +0x18F4:
 * cTextureMan::resetBoundTextures and vramHeap_moveLinksToScratchpad on +0x1F60). It records each texture's last use
 * and use count in cPS2DeferManager::textureUseTable, then splits the sorted list into three passes at the pass types
 * in cPS2DeferManager::passSplitTypes (state word 2 bits 5-9). For every bucket it
 * writes the state change (cPS2DeferManager_writeStateChange) when the state differs, the texture setup (cTextureMan::ensureContextTextures) and a CALL to the
 * bucket's chain, whose tail becomes a RET. After a type-6 pass it runs cPS2GraphicsMan::queueDepthFogPass per entry and resets the state;
 * after a type-9 pass it ends both chains with END tags, reports their positions in out1/out2 and runs
 * cPS2GraphicsMan::queueLightGlowPass/cPS2GraphicsMan::queueScreenTintPass per entry. Finally it ends both chains, stores the main chain's end in *pktAddr and
 * closes the texture manager (vramHeap_moveLinksFromScratchpad).
 *
 * Likely bug: the copy of cPS2DeferManager::passSplitTypes holds two pass types, so the third pass switches on an
 * unwritten stack word.
 *
 * @param pktAddr  main chain cursor (in: start, out: end)
 * @param out1  receives the main chain position after the type-9 pass
 * @param path  second chain cursor
 * @param out2  receives the second chain position after the type-9 pass
 */
// PORT: DMA tags written as 64-bit words through uncached (| 0x30000000 / | 0x20000000) addresses held in int.
extern "C" void cPS2DeferManager_buildDmaChains(sRmBatch_3490* self, int* pktAddr, int* out1, int* path, int* out2)
{
    sRmPassTypes_3490 split;
    int bounds[3];
    ulong* pkt;
    ((cPS2DeferManager*)self)->bucketRecords();
    *out1 = 0;
    *out2 = 0;
    pkt = (ulong*)(*pktAddr | 0x30000000);
    resetState_3490(&self->state);
    ((cPS2DeferManager*)self)->writeDefaultState(&pkt);
    ((cPS2DeferManager*)self)->sortItems();
    resetTextureUseTable();
    cPS2ScratchPad* ring = (cPS2ScratchPad*)SPRMan;
    int saved = *(int*)ring;
    ring->setLayout(5);
    cPS2GraphicsMan* gs = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_railmodifier;
    cTextureMan* obj = gs->mTexMan;
    obj->resetBoundTextures();
    vramHeap_moveLinksToScratchpad(obj->mMainHeap);
    if (self->nItems != 0) {
        int idx = 0;
        int pass;
        for (int i = 0; i < self->nItems; i++) {
            for (tDeferBucket* n = self->items[i].node; n != 0; n = n->mpLink) {
                short primaryTex = ((short*)&n->mTexKey)[0];
                if (primaryTex >= 0) {
                    cPS2DeferManager_textureUseTable_3490[primaryTex].first = idx;
                    cPS2DeferManager_textureUseTable_3490[primaryTex].count++;
                }
                short secondaryTex = ((short*)&n->mTexKey)[1];
                if (secondaryTex >= 0) {
                    cPS2DeferManager_textureUseTable_3490[secondaryTex].first = idx;
                    cPS2DeferManager_textureUseTable_3490[secondaryTex].count++;
                }
                idx++;
            }
        }
        split = *(const sRmPassTypes_3490*)cPS2DeferManager::passSplitTypes;
        for (int j = 0; j < 2; j++) {
            int lo = (j == 0) ? 0 : bounds[j - 1];
            int hi = self->nItems;
            bounds[j] = 0;
            while (hi - lo >= 2) {
                int mid = (lo + hi) >> 1;
                bounds[j] = mid;
                if ((int)((self->items[mid].node->mpState->mDrawState.m_bitGroups[2] & 0x3E0) >> 5) >= split.v[j])
                    hi = mid;
                else
                    lo = mid;
            }
            bounds[j] = hi;
        }
        bounds[2] = self->nItems;
        self->lastTex = -1;
        unsigned int* prev = 0;
        idx = 0;
        for (pass = 0; pass < 3; pass++) {
            int start = (pass == 0) ? 0 : bounds[pass - 1];
            int end = bounds[pass];
            for (int i = start; i < end; i++) {
                tDeferBucket* n = self->items[i].node;
                if (n != 0) {
                    do {
                        unsigned int* st = ((unsigned int*)n->mpState);
                        if (st != prev) {
                            cPS2DeferManager_writeStateChange(self, st, n->mViewIndex, &pkt);
                            prev = st;
                        }
                        int key = n->mTexKey;
                        obj->ensureContextTextures(((short*)&key)[0], ((short*)&key)[1], idx++, &pkt, (void**)path);
                        if (n->mPacket != 0) {
                            pkt[0] = ((ulong)(unsigned int)n->mPacket << 32) | 0x50000000;
                            pkt[1] = 0;
                            pkt += 2;
                            ulong* tailTag = (ulong*)(n->mTail | 0x30000000);
                            tailTag[0] = 0x60000000;
                            tailTag[1] = 0;
                        }
                        n = n->mpLink;
                    } while (n != 0);
                }
            }
            switch (split.v[pass]) {
            case 6: {
                for (int k = 0; k < gs->mNumViews; k++)
                    gs->queueDepthFogPass(k, &pkt, path);
                self->lastTex = -1;
                prev = 0;
                resetState_3490(&self->state);
                ((cPS2DeferManager*)self)->writeDefaultState(&pkt);
                int* tc = (int*)(&obj->mBoundTex[0]);
                for (int k = 0; k < 2; k++)
                    tc[k] = -1;
                obj->mCLUTTex = -1;
                break;
            }
            case 9: {
                pkt[0] = 0x70000000;
                pkt[1] = 0;
                pkt += 2;
                ulong* pathTag = (ulong*)(*path | 0x20000000);
                pathTag[0] = 0x70000000;
                pathTag[1] = 0;
                *path += 0x10;
                *out1 = (int)pkt & 0x0FFFFFFF;
                *out2 = *path;
                for (int k = 0; k < gs->mNumViews; k++)
                    gs->queueLightGlowPass(k, &pkt, path);
                for (int k = 0; k < gs->mNumViews; k++)
                    gs->queueScreenTintPass(k, &pkt, path);
                self->lastTex = -1;
                prev = 0;
                resetState_3490(&self->state);
                ((cPS2DeferManager*)self)->writeDefaultState(&pkt);
                int* tc = (int*)(&obj->mBoundTex[0]);
                for (int k = 0; k < 2; k++)
                    tc[k] = -1;
                obj->mCLUTTex = -1;
                break;
            }
            }
        }
    }
    if (*out1 == 0) {
        pkt[0] = 0x70000000;
        pkt[1] = 0;
        pkt += 2;
        *out1 = (int)pkt & 0x0FFFFFFF;
    }
    if (*out2 == 0) {
        ulong* pathTag = (ulong*)(*path | 0x20000000);
        pathTag[0] = 0x70000000;
        pathTag[1] = 0;
        *path += 0x10;
        *out2 = *path;
    }
    ulong* pathTag = (ulong*)(*path | 0x20000000);
    pathTag[0] = 0x70000000;
    pathTag[1] = 0;
    *path += 0x10;
    pkt[0] = 0x70000000;
    pkt[1] = 0;
    pkt += 2;
    *pktAddr = (int)pkt & 0x0FFFFFFF;
    // PORT: EE `sync` (orders the uncached DMA-tag writes); no C equivalent.
#if EE_INLINE_ASM
    __asm__ __volatile__("sync");
#else
    PlatSyncMemory();
#endif /* EE_INLINE_ASM */
    vramHeap_moveLinksFromScratchpad(obj->mMainHeap);
    ring->setLayout(saved);
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", cPS2DeferManager_writeStateChange);
#ifdef SKIP_ASM
// FAKEMATCH: `self` is taken as an integer (`__SIZE_TYPE__ selfi`, cast to sRmRend3C20* in the body), so its pseudo is not
// pointer-flagged and sched1's find_base_term cannot tell `self+0x68000` from the stack: the scissor load then stays after
// the packet-header stores, as in retail (integer-typed base steering); plain form 96.29%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" void gsPacket_addAlpha(sGifPacket* pkt, int a, int b, int ctx);
extern "C" void writeVu1ProgramSetup__16cPS2DeferManageriiUiPPUl(cPS2DeferManager* self, int a, int b, unsigned int c, ulong** pp);
extern char* cGraphicsMan_TheGraphicsMan_railmodifier __asm__("cGraphicsMan_TheGraphicsMan");


struct sRmKey3C20 {
    unsigned short a, b, c, d;
};

struct sRmRend3C20 {
    char pad_0x0[0x69CA8];
    sDrawState state;            // 0x69CA8
    unsigned int frame;         // 0x69CBC
    int buf;                    // 0x69CC0
    int scissor;                // 0x69CC4
    char pad_0x69CC8[0x6AED4 - 0x69CC8];
    sRmKey3C20 keys[1];         // 0x6AED4
};

static inline sDrawState* State3C20(sRmRend3C20* self)
{
    return &self->state;
}

static inline unsigned int Mask3C20(unsigned int m, unsigned int w)
{
    return w & m;
}

static inline unsigned int Bits3C20(unsigned int w, unsigned int m)
{
    return w & m;
}

// PORT: 64-bit DMA/GIF tag writes (ulong); self arrives as a pointer-sized integer (__SIZE_TYPE__).
extern "C" void cPS2DeferManager_writeStateChange_impl(__SIZE_TYPE__ selfi, sDrawState* st, int a2, ulong** pp) __asm__("cPS2DeferManager_writeStateChange");
/**
 * Writes the GS register changes needed to go from the defer manager's current draw state (+0x69CA8) to st.
 *
 * Starts with a one-quadword CNT tag. When st's VU1 program type (word 0 bits 6-9) is nonzero it emits the program
 * setup (cPS2DeferManager::writeVu1ProgramSetup): mode 0 when the type changes, mode 1 when only the matrix/layer index changes, mode 2 when the
 * frame word (word 3 bits 0-29) changes. It then collects A+D writes only for fields that differ: SCISSOR from the
 * rectangle table (+0x6AED4) indexed by word 2 bits 0-4, ZBUF for both contexts on the Z-mask bit, TEST for both
 * contexts, CLAMP_1/2 (word 0 bits 2-3 / 4-5) and ALPHA_1/2 (word 1 bits 2-6 / 7-11 with FIX from word 0). It copies st
 * into the current state and closes the block with gsPacket_writeHeader mode 1.
 *
 * @param selfi  the defer manager (passed as an integer)
 * @param st  draw state to switch to
 * @param nodeLayer  the bucket's matrix/layer index
 * @param pp  DMA chain cursor
 */
extern "C" void cPS2DeferManager_writeStateChange_impl(__SIZE_TYPE__ selfi, sDrawState* st, int nodeLayer, ulong** pp)
{
    sRmRend3C20* self = (sRmRend3C20*)selfi;
    sRmPkt27A8 pkt;
    (*pp)[0] = 0x10000001;
    (*pp)[1] = 0;
    (*pp)[2] = 0;
    (*pp)[3] = (ulong)1 << 60;
    *pp += 4;
    int ctx = (st->m_bitGroups[0] & 0x3C0) >> 6;
    if (ctx != 0) {
        unsigned int frameWord = Mask3C20(0x3FFFFFFF, st->m_bitGroups[3]);
        if (((State3C20(self)->m_bitGroups[0] & 0x3C0) >> 6) != ctx) {
            self->buf = nodeLayer;
            self->frame = frameWord;
            writeVu1ProgramSetup__16cPS2DeferManageriiUiPPUl((cPS2DeferManager*)self, (st->m_bitGroups[0] & 0x3C0) >> 6, 0, frameWord, pp);
        } else if (nodeLayer != self->buf) {
            self->buf = nodeLayer;
            self->frame = frameWord;
            writeVu1ProgramSetup__16cPS2DeferManageriiUiPPUl((cPS2DeferManager*)self, (st->m_bitGroups[0] & 0x3C0) >> 6, 1, frameWord, pp);
        }
        if (self->frame != frameWord) {
            self->buf = nodeLayer;
            self->frame = frameWord;
            writeVu1ProgramSetup__16cPS2DeferManageriiUiPPUl((cPS2DeferManager*)self, (st->m_bitGroups[0] & 0x3C0) >> 6, 2, frameWord, pp);
        }
    }
    pkt.count = 0;
    pkt.base = *pp;
    pkt.cur = *pp + 6;
    int k = st->m_bitGroups[2] & 0x1F;
    if (k != self->scissor) {
        self->scissor = k;
        if (k >= 0) {
            gsPacket_addScissor((sGifPacket*)&pkt, self->keys[k].a, self->keys[k].c, self->keys[k].b, self->keys[k].d);
        }
    }
    if (((State3C20(self)->m_bitGroups[1] & 0x400000) >> 22) != ((st->m_bitGroups[1] & 0x400000) >> 22)) {
        cPS2GraphicsMan* gs = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_railmodifier;
        gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
                      (st->m_bitGroups[1] & 0x400000) >> 22, 0);
        gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
                      (st->m_bitGroups[1] & 0x400000) >> 22, 1);
    }
    if (Bits3C20(State3C20(self)->m_bitGroups[1], 0x1800000) != Bits3C20(st->m_bitGroups[1], 0x1800000) ||
        Bits3C20(State3C20(self)->m_bitGroups[1], 0x300000) != Bits3C20(st->m_bitGroups[1], 0x300000) ||
        Bits3C20(State3C20(self)->m_bitGroups[1], 0xFF000) != Bits3C20(st->m_bitGroups[1], 0xFF000)) {
        gsPacket_addTest((sRmGsPacket*)&pkt, (st->m_bitGroups[1] & 0x1800000) >> 23, (st->m_bitGroups[1] & 0x300000) >> 20,
                      (st->m_bitGroups[1] & 0xFF000) >> 12, 0);
        gsPacket_addTest((sRmGsPacket*)&pkt, (st->m_bitGroups[1] & 0x1800000) >> 23, (st->m_bitGroups[1] & 0x300000) >> 20,
                      (st->m_bitGroups[1] & 0xFF000) >> 12, 1);
    }
    if ((State3C20(self)->m_bitGroups[0] & 0xC) != (st->m_bitGroups[0] & 0xC)) {
        gsPacket_addClamp((sGifPacket*)&pkt, (st->m_bitGroups[0] & 0xC) >> 2, 0);
    }
    if (((State3C20(self)->m_bitGroups[1] & 0x7C) >> 2) != ((st->m_bitGroups[1] & 0x7C) >> 2) || ((State3C20(self)->m_bitGroups[0] >> 12) & 0xFF) != ((st->m_bitGroups[0] >> 12) & 0xFF)) {
        gsPacket_addAlpha((sGifPacket*)&pkt, (st->m_bitGroups[1] & 0x7C) >> 2, (st->m_bitGroups[0] >> 12) & 0xFF, 0);
    }
    if ((State3C20(self)->m_bitGroups[0] & 0x30) != (st->m_bitGroups[0] & 0x30)) {
        gsPacket_addClamp((sGifPacket*)&pkt, (st->m_bitGroups[0] & 0x30) >> 4, 1);
    }
    if (((State3C20(self)->m_bitGroups[1] & 0xF80) >> 7) != ((st->m_bitGroups[1] & 0xF80) >> 7) || ((State3C20(self)->m_bitGroups[0] >> 20) & 0xFF) != ((st->m_bitGroups[0] >> 20) & 0xFF)) {
        gsPacket_addAlpha((sGifPacket*)&pkt, (st->m_bitGroups[1] & 0xF80) >> 7, (st->m_bitGroups[0] >> 20) & 0xFF, 1);
    }
    self->state = *st;
    gsPacket_writeHeader(&pkt, pp, 1);
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", sortItems__16cPS2DeferManager);
#ifdef SKIP_ASM
extern "C" void* claimBuffer__14cPS2ScratchPadUiii(void* ring, unsigned int addr, int size, int flags);

/**
 * Sorts the defer manager's sort items (+0x67CA8, count +0x67CA4) by key with a four-pass 8-bit radix sort.
 *
 * The 4 x 257 histogram lives in the scratchpad ring (cPS2ScratchPad::claimBuffer) and cPS2DeferManager::sortSwapBuffer
 * is the swap buffer; after the fourth pass the sorted items are back in place.
 */
void cPS2DeferManager::sortItems()
{
    cPS2ScratchPad* ring = (cPS2ScratchPad*)SPRMan;
    tDeferSortItem* dst = cPS2DeferManager::sortSwapBuffer;
    int n = mNumSortItems;
    tDeferSortItem* src = ((&mSortItems[0]));
    int (*hist)[257] = (int (*)[257])claimBuffer__14cPS2ScratchPadUiii(ring, 0, -1, 0);
    MEM_fill(hist, 0, 4112);
    for (int i = 0; i < n; i++) {
        unsigned int key = src[i].mKey;
        hist[0][(key & 0xFF) + 1]++;
        hist[1][((key >> 8) & 0xFF) + 1]++;
        hist[2][((key >> 16) & 0xFF) + 1]++;
        hist[3][(key >> 24) + 1]++;
    }
    for (int i = 1; i < 256; i++) {
        hist[0][i] += hist[0][i - 1];
        hist[1][i] += hist[1][i - 1];
        hist[2][i] += hist[2][i - 1];
        hist[3][i] += hist[3][i - 1];
    }
    int shift;
    for (shift = 0; shift < 32; shift += 8) {
        int* digitCounts = (int*)hist + ((shift << 5) + (shift >> 3));
        for (int i = 0; i < n; i++) {
            int idx = digitCounts[(src[i].mKey >> shift) & 0xFF]++;
            dst[idx] = src[i];
        }
        tDeferSortItem* sortedBuf = dst;
        dst = src;
        src = sortedBuf;
    }
    ring->advanceBuffer();
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", sDrawState_makeSortKey);
#ifdef SKIP_ASM
/**
 * Builds the sort key for a draw state and texture pair.
 *
 * Packs 31 minus the pass type (word 2 bits 5-9) into bits 26-31, a field chosen by word 1 bits 0-1 (0x3FF, 0x3FE or
 * word 2 bits 10-28) into bits 16-25, a rank of the VU1 program type (word 0 bits 6-9) into bits 13-15 and the texture
 * ids into bits 3-12, then returns the complement so the radix sort orders them high to low.
 *
 * Quirk: the word-2 field is up to 19 bits wide and is not masked, so a value above 0x3FF spills into the pass bits.
 *
 * @param key  texture pair (low and high 16 bits; negative halves are skipped)
 * @return the sort key
 */
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" unsigned int sDrawState_makeSortKey(unsigned int* self, int key)
{
    int layerRank = 31 - ((self[2] & 0x3E0) >> 5);
    int modeRank;
    int sel = self[1] & 3;
    switch (sel) {
    case 0:
        modeRank = 0x3FF;
        break;
    case 1:
        modeRank = 0x3FE;
        break;
    case 2:
        modeRank = (self[2] & 0x1FFFFC00) >> 10;
        break;
    default:
        modeRank = 0;
        break;
    }
    int programRank;
    switch ((self[0] & 0x3C0) >> 6) {
    case 5: programRank = 6; break;
    case 2: programRank = 5; break;
    case 1: programRank = 4; break;
    case 3: programRank = 3; break;
    case 6:
    case 7: programRank = 2; break;
    case 4:
    case 8: programRank = 1; break;
    case 0:
    default: programRank = 0; break;
    }
    int lo = (short)key;
    int hi = key >> 16;
    int texBits = 0;
    if (lo >= 0) {
        texBits = lo;
    }
    if (hi >= 0) {
        texBits |= (hi & 0xF) << 6;
    }
    texBits &= 0x3FF;
    return ~((layerRank << 26) | (modeRank << 16) | (programRank << 13) | (texBits << 3));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2deferman", writeDefaultState__16cPS2DeferManagerPPUl);
#ifdef SKIP_ASM
// PORT: bound by asm label so this caller's packet type doesn't conflict with the definition.
extern char* cGraphicsMan_TheGraphicsMan_railmodifier __asm__("cGraphicsMan_TheGraphicsMan");

// A copy of sDrawState (its member names).
struct sRmGsState4360 {
    unsigned int m_bitGroups[4];
    short m_texid[2];
    sRmGsState4360()
    {
        unsigned int i;
        for (i = 0; i < 2; i++) {
            m_texid[i] = -1;
        }
        memset(this, 0, 0x10);
    }
};

struct sRmPkt4360 {
    int count;      // 0x0
    ulong* cur;     // 0x4
    ulong* base;    // 0x8
};

/**
 * Writes the complete default draw state (sDrawState_s_defaultDrawState) to the DMA chain.
 *
 * After a one-quadword CNT tag it emits the VU1 program setup (cPS2DeferManager::writeVu1ProgramSetup mode 0) and CLAMP, ALPHA, ZBUF and TEST
 * for context 1 and then context 2, closing the block with gsPacket_writeHeader mode 1.
 *
 * Likely bug: the context-2 ZBUF and TEST writes take their fields from word 1 one or two bits higher than the
 * context-1 writes and cPS2DeferManager_writeStateChange do.
 *
 * @param pp  DMA chain cursor
 */
// PORT: 64-bit DMA/GIF tag writes (ulong).
void cPS2DeferManager::writeDefaultState(ulong** pp)
{
    cPS2GraphicsMan* gs = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_railmodifier;
    sRmGsState4360 st;
    sRmPkt4360 pkt;
    st = *(sRmGsState4360*)&sDrawState_s_defaultDrawState;
    (*pp)[0] = 0x10000001;
    (*pp)[1] = 0;
    (*pp)[2] = 0;
    (*pp)[3] = (ulong)1 << 60;
    *pp += 4;
    writeVu1ProgramSetup((st.m_bitGroups[0] & 0x3C0) >> 6, 0, st.m_bitGroups[3] & 0x3FFFFFFF, pp);
    pkt.count = 0;
    pkt.base = *pp;
    pkt.cur = *pp + 6;
    gsPacket_addClamp((sGifPacket*)&pkt, (st.m_bitGroups[0] & 0xC) >> 2, 0);
    gsPacket_addAlpha((sGifPacket*)&pkt, (st.m_bitGroups[1] & 0x7C) >> 2, (st.m_bitGroups[0] >> 12) & 0xFF, 0);
    gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
            (st.m_bitGroups[1] >> 22) & 1, 0);
    gsPacket_addTest((sRmGsPacket*)&pkt, (st.m_bitGroups[1] >> 23) & 3, (st.m_bitGroups[1] >> 20) & 3,
            (st.m_bitGroups[1] & 0xFF000) >> 12, 0);
    gsPacket_addClamp((sGifPacket*)&pkt, (st.m_bitGroups[0] & 0x30) >> 4, 1);
    gsPacket_addAlpha((sGifPacket*)&pkt, (st.m_bitGroups[1] & 0xF80) >> 7, (st.m_bitGroups[0] >> 20) & 0xFF, 1);
    gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
            (st.m_bitGroups[1] >> 23) & 1, 1);
    gsPacket_addTest((sRmGsPacket*)&pkt, (st.m_bitGroups[1] >> 25) & 3, (st.m_bitGroups[1] >> 22) & 3,
            (st.m_bitGroups[1] & 0xFF000) >> 12, 1);
    gsPacket_writeHeader((sRmPkt27A8*)(&pkt), pp, 1);
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", cPS2DeferManager_findOrAddViewState);
#ifdef SKIP_ASM
struct sM44_45B8 {
    float m[16];
    sM44_45B8& operator=(const sM44_45B8& o) { Mat4CopyVolatile(this, &o); return *this; }
} __attribute__((aligned(16)));

struct sV4_45B8 {
    float v[4];
} __attribute__((aligned(16)));

#define MTX_EQ_45B8(a, b) \
    ((a).m[0] == (b).m[0] && (a).m[1] == (b).m[1] && (a).m[2] == (b).m[2] && (a).m[3] == (b).m[3] && \
     (a).m[4] == (b).m[4] && (a).m[5] == (b).m[5] && (a).m[6] == (b).m[6] && (a).m[7] == (b).m[7] && \
     (a).m[8] == (b).m[8] && (a).m[9] == (b).m[9] && (a).m[10] == (b).m[10] && (a).m[11] == (b).m[11] && \
     (a).m[12] == (b).m[12] && (a).m[13] == (b).m[13] && (a).m[14] == (b).m[14] && (a).m[15] == (b).m[15])
#define VEC_EQ_45B8(a, b) \
    ((a).v[0] == (b).v[0] && (a).v[1] == (b).v[1] && (a).v[2] == (b).v[2] && (a).v[3] == (b).v[3])

// One cached transform set (0x180 bytes; tDeferViewState's member names).
struct sRailXf_45B8 {
    sM44_45B8 mWorld;           // 0x000
    sM44_45B8 mView;            // 0x040
    sM44_45B8 mWorldView;       // 0x080
    sV4_45B8 mGuardScale;       // 0x0C0
    sV4_45B8 mGuardOffset;      // 0x0D0
    sM44_45B8 mViewProj;        // 0x0E0 (key)
    sM44_45B8 mWorldClip;       // 0x120 (key)
    sV4_45B8 mScreenScale;      // 0x160 (key)
    sV4_45B8 mScreenOffset;     // 0x170 (key)

    // Each compares one key of a cached entry against this probe; entry first.
    int ViewProjEq(const sM44_45B8& e) const { return MTX_EQ_45B8(e, mViewProj); }
    int WorldClipEq(const sM44_45B8& e) const { return MTX_EQ_45B8(e, mWorldClip); }
    int ScreenScaleEq(const sV4_45B8& e) const { return VEC_EQ_45B8(e, mScreenScale); }
    int ScreenOffsetEq(const sV4_45B8& e) const { return VEC_EQ_45B8(e, mScreenOffset); }
};


/**
 * Finds or adds a 0x180-byte matrix record in the defer manager's matrix cache.
 *
 * Compares in's four keys (the matrices at +0xE0/+0x120 and vectors at +0x160/+0x170) with each cached record
 * (+0x69CD0, count +0x69CC8); on no match appends a copy. The index ends up in the current matrix (+0x69CC0). There is
 * no capacity check.
 *
 * @param in  matrix record to look up
 */
extern "C" void cPS2DeferManager_findOrAddViewState(cPS2DeferManager* self, sRailXf_45B8* in)
{
    int i;
    self->mActiveViewIndex = -1;
    for (i = 0; i < self->mIndexView; i++) {
        if (in->ViewProjEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mViewProj) &&
            in->WorldClipEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mWorldClip) &&
            in->ScreenScaleEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mScreenScale) &&
            in->ScreenOffsetEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mScreenOffset)) {
            self->mActiveViewIndex = i;
            break;
        }
    }
    if (self->mActiveViewIndex < 0) {
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mWorld = in->mWorld;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mView = in->mView;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mWorldView = in->mWorldView;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mGuardScale = in->mGuardScale;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mGuardOffset = in->mGuardOffset;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mViewProj = in->mViewProj;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mWorldClip = in->mWorldClip;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mScreenScale = in->mScreenScale;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mScreenOffset = in->mScreenOffset;
        self->mActiveViewIndex = self->mIndexView;
        self->mIndexView++;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", cPS2DeferManager_findOrAddScissor);
#ifdef SKIP_ASM
struct sRailKey4 {
    unsigned short a, b, c, d;
};

struct sRailKeyTable {
    char pad_0x00[0x69CC4];
    int found;                  // 0x69CC4
    char pad_0x69CC8[0x6AED0 - 0x69CC8];
    int count;                  // 0x6AED0
    sRailKey4 keys[1];          // 0x6AED4
};

/**
 * Finds or adds a scissor rectangle (four u16 values) in the defer manager's table and makes it current.
 *
 * Searches the table at +0x6AED4 (count +0x6AED0); on no match appends k. The index is stored at +0x69CC4. There is no
 * capacity check.
 *
 * @param k  rectangle to look up
 */
extern "C" void cPS2DeferManager_findOrAddScissor(sRailKeyTable* self, sRailKey4* k)
{
    int i;
    self->found = -1;
    for (i = 0; i < self->count; i++) {
        if (self->keys[i].a == k->a && self->keys[i].b == k->b &&
            self->keys[i].c == k->c && self->keys[i].d == k->d) {
            self->found = i;
            break;
        }
    }
    if (self->found < 0) {
        self->keys[self->count].a = k->a;
        self->keys[self->count].b = k->b;
        self->keys[self->count].c = k->c;
        self->keys[self->count].d = k->d;
        self->found = self->count;
        self->count++;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", setCurrentState__16cPS2DeferManagerPC10sDrawState);
#ifdef SKIP_ASM
/**
 * Sets the defer manager's current draw state (+0x69CA8) to a copy of the 20-byte state src.
 *
 * @param src  draw state to copy
 */
void cPS2DeferManager::setCurrentState(const sDrawState* src)
{
    mCurrentState = *src;
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", writeVu1ProgramSetup__16cPS2DeferManageriiUiPPUl);
#ifdef SKIP_ASM
// VU1 microprogram chains (static .vutext DMA chains) and their constant blocks.
extern char vu1_deferProgramChain1[];
extern char vu1_deferProgramChain2[];
extern char vu1_deferProgramChain6[];
extern char vu1_deferProgramChain3[];
extern char vu1_deferProgramChain4[];
extern char vu1_deferProgramChain5[];
extern int cPS2DeferManager_writeVu1ProgramSetup_initFlag;

// 4x4 matrix whose copies go through VU0.
struct sMtx_4CD0 {
    float m[16];
    sMtx_4CD0() {}
    sMtx_4CD0(const sMtx_4CD0& o) { Mat4CopyVolatile(this, &o); }
    sMtx_4CD0& operator=(const sMtx_4CD0& o) { Mat4CopyVolatile(this, &o); return *this; }
    void set(float a0, float a1, float a2, float a3, float b0, float b1, float b2, float b3,
             float c0, float c1, float c2, float c3, float d0, float d1, float d2, float d3)
    {
        m[0] = a0; m[4] = a1; m[8] = a2; m[12] = a3;
        m[1] = b0; m[5] = b1; m[9] = b2; m[13] = b3;
        m[2] = c0; m[6] = c1; m[10] = c2; m[14] = c3;
        m[3] = d0; m[7] = d1; m[11] = d2; m[15] = d3;
    }
} __attribute__((aligned(16)));

static inline sMtx_4CD0 operator*(const sMtx_4CD0& a, const sMtx_4CD0& b)
{
    sMtx_4CD0 r;
    Mat4MulVolatile(&r, &a, &b);
    return r;
}


// One DMA quadword.
struct sQw_4CD0 {
    int w[4];
} __attribute__((aligned(16)));

// One matrix record of the defer manager (0x180 bytes; REF structs/render.md "MatrixRecord").
struct sMtxRec_4CD0 {
    sMtx_4CD0 world;        // 0x000
    float view[16];         // 0x040
    sQw_4CD0 worldView[4];  // 0x080
    t4Vector guardScale;   // 0x0C0
    t4Vector guardOffset;  // 0x0D0
    float viewProj[16];     // 0x0E0
    sQw_4CD0 worldClip[4];  // 0x120
    t4Vector screenScale;  // 0x160
    t4Vector screenOffset; // 0x170
};


// Bias matrix for the context-2 texture projection (a guarded function-local static in the original).
extern sMtx_4CD0 D_004FFB80_4CD0 __asm__("cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix");

// The packet cursor being written.
struct sPkt_4CD0 {
    ulong* p;
    sPkt_4CD0(ulong* q) : p(q) {}
};

// Copies n quadwords to the packet and advances it.
static inline void putQw_4CD0(ulong*& p, const void* src, int n)
{
    cQuad128* d = (cQuad128*)p;
    cQuad128* e = d + n;
    const cQuad128* s = (const cQuad128*)src;
    while (d != e)
        *d++ = *s++;
    p = (ulong*)d;
}

// DMA CALL tag to a static chain.
#define DMA_CALL_4CD0(addr) (((ulong)(unsigned int)(addr) << 32) | 0x50000000)

/**
 * Writes the VU1 microprogram setup for a draw-state program type to the DMA chain.
 *
 * Uses the current matrix record (+0x69CC0 into the 0x180-byte records at +0x69CD0). Mode 0 writes the program's CALL
 * and its constants, mode 1 only the per-matrix constants, mode 2 only the per-draw CALL to w3 (types 6, 7). Types 1,
 * 2, 3 and 6 unpack record quadwords 8-13; type 1 CALLs vu1_deferProgramChain1, type 2 vu1_deferProgramChain2 (with fixed GS data, two
 * cBezierMan_TheBezierMan buffers and 1/3, 1/5, 1/7 constants), type 3 vu1_deferProgramChain3; type 4 CALLs vu1_deferProgramChain4 with the
 * world-view set (mode 0) or the world-clip set (mode 1); type 5 CALLs vu1_deferProgramChain5 with the screen set; type 6 CALLs
 * vu1_deferProgramChain6 and adds the world matrix times a texture bias matrix built once into cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix (flag cPS2DeferManager_writeVu1ProgramSetup_initFlag); types
 * 6 and 7 add a CALL to w3 when it is nonzero. Types 0 and 8 write nothing.
 *
 * @param vself  the defer manager
 * @param type  VU1 program type (state word 0 bits 6-9)
 * @param mode  0, 1 or 2 as above
 * @param w3  per-draw chain address (state word 3 bits 0-29)
 * @param pp  DMA chain cursor
 */
// PORT: 64-bit DMA/VIF/GIF words (ulong), 128-bit copies (cQuad128), addresses held in int.
void cPS2DeferManager::writeVu1ProgramSetup(int type, int mode, unsigned int w3, ulong** pp)
{
    cPS2DeferManager* self = this;
    sPkt_4CD0 pk(*pp);
    sMtxRec_4CD0* mtxRec = &((sMtxRec_4CD0*)&self->mViewStates[0])[self->mActiveViewIndex];
    switch (type) {
    case 0:
        break;
    case 1:
        switch (mode) {
        case 0:
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain1);
            pk.p[1] = 0;
            pk.p[2] = ((ulong)(int)vu1_deferProgram1Constants << 32) | 0x3000000C;
            pk.p[3] = 0;
            pk.p += 4;
        case 1:
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p += 16;
            break;
        case 2:
            break;
        }
        break;
    case 2:
        switch (mode) {
        case 0: {
            float k[4];
            int* ki = (int*)k;
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain2);
            pk.p[1] = 0;
            pk.p[2] = 0x1000000D;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C0B000000000000;
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[8] = ((cQuad128*)mtxRec)[13];
            pk.p[18] = 0x0000008000000080;
            pk.p[19] = 0x0000008000000080;
            pk.p[20] = 0x302E400000008000;
            pk.p[21] = 1042;
            pk.p[22] = 0x312E400000008000;
            pk.p[23] = 1042;
            pk.p[0x18] = 0x302EC00000008000;
            pk.p[25] = 1042;
            pk.p[26] = 0x312EC00000008000;
            pk.p[27] = 1042;
            pk.p[0x1C] = 0;
            pk.p[29] = 0x6C2A020000000000;
            cPS2BezierMan* bezierMan = (cPS2BezierMan*)cBezierMan_TheBezierMan;
            pk.p[0x1E] = ((ulong)(int)bezierMan->mPatchCache.mBasis[0] << 32) | 0x30000012;
            pk.p[0x1F] = 0;
            ulong ref2 = ((ulong)(int)bezierMan->mPatchCache.mDBasis[0] << 32) | 0x30000012;
            pk.p += 0x20;
            pk.p[0] = ref2;
            pk.p[1] = 0;
            pk.p += 2;
            pk.p[0] = 0x10000006;
            pk.p[1] = 0;
            k[0] = 1.0f / 3.0f;
            k[1] = 0.2f;
            k[2] = 1.0f / 7.0f;
            k[3] = 0;
            pk.p[2] = 0x0000021200000200;
            pk.p[3] = 0;
            pk.p[4] = (ulong)ki[0] | ((ulong)ki[0] << 32);
            pk.p[5] = (ulong)ki[0] | ((ulong)ki[0] << 32);
            pk.p[6] = 0x0000021600000204;
            pk.p[7] = 0;
            pk.p[8] = (ulong)ki[1] | ((ulong)ki[1] << 32);
            pk.p[9] = (ulong)ki[1] | ((ulong)ki[1] << 32);
            pk.p[10] = 0x0000021C0000020A;
            pk.p[11] = 0;
            pk.p[12] = (ulong)ki[2] | ((ulong)ki[2] << 32);
            pk.p[13] = (ulong)ki[2] | ((ulong)ki[2] << 32);
            pk.p += 14;
            break;
        }
        case 1:
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p += 16;
            break;
        case 2:
            break;
        }
        break;
    case 3:
        switch (mode) {
        case 0:
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain3);
            pk.p[1] = 0;
            pk.p[2] = 0x10000008;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C07000000000000;
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[8] = ((cQuad128*)mtxRec)[13];
            pk.p[18] = 0x000002C20000010C;
            pk.p[19] = 0;
            pk.p += 0x14;
            pk.p[0] = ((ulong)(int)vu1_deferProgram3Constants << 32) | 0x30000007;
            pk.p[1] = 0;
            pk.p += 2;
            break;
        case 1:
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p += 16;
            break;
        case 2:
            break;
        }
        break;
    case 4:
        switch (mode) {
        case 0: {
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain4);
            pk.p[1] = 0;
            pk.p[2] = 0x10000008;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C07000000000000;
            pk.p += 6;
            putQw_4CD0(pk.p, mtxRec->worldView, 4);
            t4Vector scaleVec = mtxRec->guardScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->guardOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->view[0];
            projScale.y = mtxRec->view[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 1: {
            pk.p[0] = 0x10000008;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C07000000000000;
            pk.p += 4;
            putQw_4CD0(pk.p, mtxRec->worldClip, 4);
            t4Vector scaleVec = mtxRec->screenScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->screenOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->viewProj[0];
            projScale.y = mtxRec->viewProj[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 2:
            break;
        }
        break;
    case 5:
        switch (mode) {
        case 0: {
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain5);
            pk.p[1] = 0;
            pk.p[2] = 0x10000004;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C03000000000000;
            pk.p += 6;
            t4Vector scaleVec = mtxRec->screenScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->screenOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->viewProj[0];
            projScale.y = mtxRec->viewProj[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 1: {
            pk.p[0] = 0x10000004;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C03000000000000;
            pk.p += 4;
            t4Vector scaleVec = mtxRec->screenScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->screenOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->viewProj[0];
            projScale.y = mtxRec->viewProj[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 2:
            break;
        }
        break;
    case 6:
        if (cPS2DeferManager_writeVu1ProgramSetup_initFlag == 0) {
            D_004FFB80_4CD0.set(0.5f, 0, 0, 0.5f, 0, -0.5f, 0, 0.5f, 0, 0, 0, 1.0f, 0, 0, 0, 1.0f);
            cPS2DeferManager_writeVu1ProgramSetup_initFlag = 1;
        }
        switch (mode) {
        case 0: {
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain6);
            pk.p[1] = 0;
            pk.p[2] = 0x10000007;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[8] = ((cQuad128*)mtxRec)[13];
            pk.p[18] = 0x10000005;
            pk.p[19] = 0;
            pk.p[20] = 0;
            pk.p[21] = 0x6C04039200000000;
            pk.p[22] = 0x312E400000008000;
            pk.p[23] = 1042;
            sMtx_4CD0 biasedWorld = mtxRec->world;
            biasedWorld = D_004FFB80_4CD0 * biasedWorld;
            ((cQuad128*)pk.p)[0xC] = *(cQuad128*)&biasedWorld.m[0];
            ((cQuad128*)pk.p)[13] = *(cQuad128*)&biasedWorld.m[4];
            ((cQuad128*)pk.p)[0xE] = *(cQuad128*)&biasedWorld.m[8];
            pk.p += 0x1E;
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        case 1: {
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p[0x10] = 0x10000005;
            pk.p[17] = 0;
            pk.p[18] = 0;
            pk.p[19] = 0x6C04039200000000;
            pk.p[20] = 0x312E400000008000;
            pk.p[21] = 1042;
            sMtx_4CD0 biasedWorld = mtxRec->world;
            biasedWorld = D_004FFB80_4CD0 * biasedWorld;
            ((cQuad128*)pk.p)[11] = *(cQuad128*)&biasedWorld.m[0];
            ((cQuad128*)pk.p)[0xC] = *(cQuad128*)&biasedWorld.m[4];
            ((cQuad128*)pk.p)[13] = *(cQuad128*)&biasedWorld.m[8];
            pk.p += 0x1C;
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        case 2:
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        break;
    case 7:
        switch (mode) {
        case 0:
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain6);
            pk.p[1] = 0;
            pk.p += 2;
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        case 1:
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        case 2:
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        break;
    case 8:
        break;
    }
    *pp = pk.p;
}
#endif
