#include "common.h"
#include "plat/eesystem.h"
#include "render/bxps2deferman.h"
#include "render/vu1programs.h"
#include "render/bxps2tex.h"
#include "render/lightman.h"
#include "render/ps2bezierman.h"
#include "render/ps2graphicsman.h"
#include "render/ps2scratchpad.h"
#include "render/rendermatrix.h"
#include "mem/memfill.h"
#include "sce/eekernel.h"

//100%
INCLUDE_ASM("render/bxps2deferman", appendPacket__12tDeferBucketPUlT1);
#ifdef SKIP_ASM
void tDeferBucket::appendPacket(ulong* packet, ulong* tail)
{
    if (mPacket != 0) {
        ulong* tag = UNCACHED(mTail);
        tag[0] = DMA_NEXT(packet);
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
// Keeps the renderer's current draw state as one that lasts.
static inline cDrawStateList* saveCurrentState(cPS2DeferManager* deferMan, cPS2GraphicsMan* gfx)
{
    const sDrawState& state = *gfx->m_pCurrentDrawState;
    cDrawStateList* saved = &deferMan->mDrawStates[deferMan->mUsedDrawStates++];
    saved->mDrawState = state;
    return saved;
}

// The three states the world's models are drawn with (cPS2GraphicsMan::RenderModel picks one).
void cPS2DeferManager::buildPresetStates()
{
    mNumStaticStates = 0;
    resetFrame();

    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->SetDefaultDrawState();
    gfx->SetAlphaSort(GM_SORT_OPAQUE, 0);
    gfx->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_NONE, 20);
    gfx->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
    gfx->SetVifCodeState(kVifCode_Models);
    gfx->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    gfx->SetBlendMode(GM_SRCxDST_ALPHA__DSTxONE, 1);
    mpPresetStates[0] = saveCurrentState(this, gfx);
    gfx->SetBlendMode(GM_SRCxONE__DSTxONE, 1);
    mpPresetStates[1] = saveCurrentState(this, gfx);
    gfx->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    gfx->SetBlendMode(GM_SRCxZERO__DSTxONE, 1);
    gfx->SetAlphaSort(GM_SORT_TRANSPARENT, 0);
    gfx->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 92);
    mpPresetStates[2] = saveCurrentState(this, gfx);
    mNumStaticStates = mUsedDrawStates;
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", resetFrame__16cPS2DeferManager);
#ifdef SKIP_ASM
void cPS2DeferManager::resetFrame()
{
    mNumSubmitDMA = 0;
    mUsedStates = 0;
    mUsedDrawStates = mNumStaticStates;

    InvalidDCache(mStateHash, (char*)mStateHash + sizeof(mStateHash) - 1);
    InvalidDCache(mBucketHash, (char*)mBucketHash + sizeof(mBucketHash) - 1);
    MEM_fill(cPS2ScratchPad::freeSpace, 0, sizeof(mStateHash));
    scratchpad_storeSpareArea(mStateHash, sizeof(mStateHash), 2);
    scratchpad_storeSpareArea(mBucketHash, sizeof(mBucketHash), 2);

    mNumSortItems = 0;
    mCurrentState.reset();
    mIndexPort = 0;
    mActiveViewIndex = -1;
    mIndexView = 0;
    mActivePortIndex = kNoActivePort;
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", bucketRecords__16cPS2DeferManager);
#ifdef SKIP_ASM
// Puts one packet into the bucket of its state, textures and view. A continuation always gets a bucket of its own,
// linked to the one before: sorting moves the run as a whole.
static inline void fileSubmit(cPS2DeferManager* self, tDeferSubmit* submit)
{
    const sDrawState& drawState = submit->mDrawState;
    cDrawStateList* state = self->Find(drawState, cPS2DeferManager::hashKey(drawState.m_bitGroups[0]
        ^ drawState.m_bitGroups[1] ^ drawState.m_bitGroups[2] ^ drawState.m_bitGroups[3]));
    cTexKey textures;
    textures.set(drawState.m_textureState.m_texid[0], drawState.m_textureState.m_texid[1]);
    int texKey = textures.key;

    tDeferBucket* bucket;
    if (submit->mContinuation) {
        bucket = 0;
    } else {
        bucket = self->Find1(state, texKey, cPS2DeferManager::hashBucket(state, texKey), submit->mViewIndex);
    }
    if (bucket == 0) {
        bucket = self->newBucket(state, texKey, submit->mViewIndex);
        if (submit->mContinuation && self->mpLastBucket) {
            bucket->mLinked = 1;
        } else {
            unsigned int sortKey = state->mDrawState.makeSortKey(texKey);
            int hash = cPS2DeferManager::hashBucket(state, texKey);
            bucket->mpNext = self->mBucketHash[hash];
            self->mBucketHash[hash] = bucket;
            self->mSortItems[self->mNumSortItems].mKey = sortKey;
            self->mSortItems[self->mNumSortItems++].mpBucket = bucket;
        }
    }
    bucket->appendPacket(submit->mPacket, submit->mTail);
    if (submit->mContinuation) {
        tDeferBucket* last = self->mpLastBucket;
        if (last) {
            last->mpLink = bucket;
            last->mLinked = 1;
        }
    }
    self->mpLastBucket = bucket;
}

// Files the frame's packets into buckets. The submits are read through the scratchpad, one block ahead.
void cPS2DeferManager::bucketRecords()
{
    mpLastBucket = 0;
    SyncDCache(mSubmits, (char*)&mSubmits[mNumSubmitDMA] - 1);
    cPS2ScratchPad* spr = SPRMan;
    int perBlock = spr->GetMaxBlockSize() / sizeof(tDeferSubmit);
    int numBlocks = mNumSubmitDMA / perBlock;
    int blockBytes = perBlock * sizeof(tDeferSubmit);
    tDeferSubmit* block = (tDeferSubmit*)spr->claimAndLoadBuffer(mSubmits, blockBytes, 4);
    for (int i = 0; i < numBlocks; i++) {
        tDeferSubmit* next = (tDeferSubmit*)spr->claimAndLoadBuffer(&mSubmits[(i + 1) * perBlock], blockBytes, 4);
        for (int j = 0; j < perBlock; j++) {
            fileSubmit(this, &block[j]);
        }
        block = next;
        spr->advanceBuffer();
        dma_waitToScratchpadIdle();
    }
    dma_waitToScratchpadIdle();
    for (int j = 0; j < mNumSubmitDMA - perBlock * numBlocks; j++) {
        fileSubmit(this, &block[j]);
    }
    spr->advanceBuffer();
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", buildDmaChains__16cPS2DeferManagerPPUlN31);
#ifdef SKIP_ASM
struct tPassSplit {
    int layer[2];
};

// The frame is drawn in three passes, cut where these layers begin: POSTGAME, then OVERLAY0.
extern const tPassSplit cPS2DeferManager_passSplitTypes[];

// Forgets what the GS has set up: the full-screen effects have changed it.
static inline void restartState(cPS2DeferManager* self, cTextureMan* texMan, ulong** pp)
{
    self->mCurrentState.reset();
    self->writeDefaultState(pp);
    for (int i = 0; i < 2; i++) {
        texMan->mBoundTex[i] = cTextureMan::kNoTexID;
    }
    texMan->mCLUTTex = cTextureMan::kNoTexID;
}

static inline void addUse(short texture, int position)
{
    if (texture >= 0) {
        cPS2DeferManager::textureUseTable[texture].mLastUse = position;
        cPS2DeferManager::textureUseTable[texture].mCount++;
    }
}

// Ends the chain of uploads. (Memory seen through the uncached mirror's other name, without its write buffer.)
static inline void endUploads(ulong** uploads)
{
    ulong* tag = (ulong*)((unsigned int)*uploads | 0x20000000);
    tag[0] = DMA_TAG(kDMATag_END, 0);
    tag[1] = 0;
    *uploads += 2;
}

static inline void endChain(ulong*& packet)
{
    packet[0] = DMA_TAG(kDMATag_END, 0);
    packet[1] = 0;
    packet += 2;
}

/**
 * Writes the frame's two DMA chains: the draws, through VIF1, and the textures' uploads, straight to the GIF. Each is
 * cut where the 2D pages begin, so that both can be waited for there.
 *
 * Retail bug: the third pass looks up a layer past the end of the two.
 *
 * @param draws        the draws' cursor
 * @param drawsOver    where their second part starts
 * @param uploads      the uploads' cursor
 * @param uploadsOver  where their second part starts
 */
void cPS2DeferManager::buildDmaChains(ulong** draws, ulong** drawsOver, ulong** uploads, ulong** uploadsOver)
{
    tPassSplit split;
    int passEnd[3];
    ulong* packet;

    bucketRecords();
    *drawsOver = 0;
    *uploadsOver = 0;
    packet = UNCACHED(*draws);
    mCurrentState.reset();
    writeDefaultState(&packet);
    sortItems();
    resetTextureUseTable();

    cPS2ScratchPad* spr = SPRMan;
    int oldLayout = spr->mLayout;
    spr->setLayout(cPS2ScratchPad::kLayout_2x256);
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    cTextureMan* texMan = gfx->mTexMan;
    texMan->resetBoundTextures();
    vramHeap_moveLinksToScratchpad(texMan->mMainHeap);

    if (mNumSortItems != 0) {
        int position = 0;
        int pass;
        for (int i = 0; i < mNumSortItems; i++) {
            for (tDeferBucket* bucket = mSortItems[i].mpBucket; bucket != 0; bucket = bucket->mpLink) {
                addUse(bucket->mTexKey.texid[0], position);
                addUse(bucket->mTexKey.texid[1], position);
                position++;
            }
        }

        split = cPS2DeferManager_passSplitTypes[0];
        for (int j = 0; j < 2; j++) {
            int lo = (j == 0) ? 0 : passEnd[j - 1];
            int hi = mNumSortItems;
            passEnd[j] = 0;
            while (hi - lo >= 2) {
                int mid = (lo + hi) >> 1;
                passEnd[j] = mid;
                if ((int)mSortItems[mid].mpBucket->mpState->mDrawState.drawLayer() >= split.layer[j]) {
                    hi = mid;
                } else {
                    lo = mid;
                }
            }
            passEnd[j] = hi;
        }
        passEnd[2] = mNumSortItems;

        mActivePortIndex = kNoActivePort;
        cDrawStateList* current = 0;
        position = 0;
        for (pass = 0; pass < 3; pass++) {
            int first = (pass == 0) ? 0 : passEnd[pass - 1];
            int end = passEnd[pass];
            for (int i = first; i < end; i++) {
                for (tDeferBucket* bucket = mSortItems[i].mpBucket; bucket != 0; bucket = bucket->mpLink) {
                    cDrawStateList* state = bucket->mpState;
                    if (state != current) {
                        writeStateChange(&state->mDrawState, bucket->mViewIndex, &packet);
                        current = state;
                    }
                    cTexKey textures = bucket->mTexKey;
                    texMan->ensureContextTextures(textures.getTexture(0), textures.getTexture(1), position++, &packet,
                                                  uploads);
                    if (bucket->mPacket != 0) {
                        packet[0] = DMA_CALL(bucket->mPacket);
                        packet[1] = 0;
                        packet += 2;
                        ulong* tail = UNCACHED(bucket->mTail);
                        tail[0] = DMA_TAG(kDMATag_RET, 0);
                        tail[1] = 0;
                    }
                }
            }

            switch (split.layer[pass]) {
            case GM_DRAWLAYER_POSTGAME: {
                for (int view = 0; view < gfx->mNumViews; view++) {
                    gfx->queueDepthFogPass(view, &packet, uploads);
                }
                mActivePortIndex = kNoActivePort;
                current = 0;
                restartState(this, texMan, &packet);
                break;
            }
            case GM_DRAWLAYER_OVERLAY0: {
                endChain(packet);
                endUploads(uploads);
                *drawsOver = PHYSICAL(packet);
                *uploadsOver = *uploads;
                for (int view = 0; view < gfx->mNumViews; view++) {
                    gfx->queueLightGlowPass(view, &packet, uploads);
                }
                for (int view = 0; view < gfx->mNumViews; view++) {
                    gfx->queueScreenTintPass(view, &packet, uploads);
                }
                mActivePortIndex = kNoActivePort;
                current = 0;
                restartState(this, texMan, &packet);
                break;
            }
            }
        }
    }

    if (*drawsOver == 0) {
        endChain(packet);
        *drawsOver = PHYSICAL(packet);
    }
    if (*uploadsOver == 0) {
        endUploads(uploads);
        *uploadsOver = *uploads;
    }
    endUploads(uploads);
    endChain(packet);
    *draws = PHYSICAL(packet);
#if EE_INLINE_ASM
    __asm__ __volatile__("sync");
#else
    PlatSyncMemory();
#endif /* EE_INLINE_ASM */
    vramHeap_moveLinksFromScratchpad(texMan->mMainHeap);
    spr->setLayout(oldLayout);
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", writeStateChange__16cPS2DeferManagerPC10sDrawStateiPPUl);
#ifdef SKIP_ASM
// Lets VU1 finish what it was started on.
static inline void writeFlush(ulong** pp)
{
    (*pp)[0] = DMA_TAG(kDMATag_CNT, 1);
    (*pp)[1] = 0;
    (*pp)[2] = 0;
    (*pp)[3] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSHE, 0, 0));
    *pp += 4;
}

// Writes what must change between the state set up so far and @p st: the VU1 program or its matrices, and the GS
// registers whose fields differ.
void cPS2DeferManager::writeStateChange(const sDrawState* st, int viewIndex, ulong** pp)
{
    writeFlush(pp);

    int program = st->vifCodeState();
    if (program != kVifCode_None) {
        unsigned int dmaData = st->dmaDataPtr();
        if (mCurrentState.vifCodeState() != program) {
            mActiveViewIndex = viewIndex;
            mCurrentDmaData = dmaData;
            writeVu1ProgramSetup(st->vifCodeState(), cPS2DeferManager::kSetup_Program, dmaData, pp);
        } else if (viewIndex != mActiveViewIndex) {
            mActiveViewIndex = viewIndex;
            mCurrentDmaData = dmaData;
            writeVu1ProgramSetup(st->vifCodeState(), cPS2DeferManager::kSetup_View, dmaData, pp);
        }
        if (mCurrentDmaData != dmaData) {
            mActiveViewIndex = viewIndex;
            mCurrentDmaData = dmaData;
            writeVu1ProgramSetup(st->vifCodeState(), cPS2DeferManager::kSetup_Data, dmaData, pp);
        }
    }

    sGifPacket gif;
    gif.count = 0;
    gif.base = *pp;
    gif.cur = *pp + 6;
    int port = st->viewPort();
    if (port != mActivePortIndex) {
        mActivePortIndex = port;
        if (port >= 0) {
            gif.addScissor(mViewPorts[port].x, mViewPorts[port].w, mViewPorts[port].y,
                                mViewPorts[port].h);
        }
    }
    if (mCurrentState.depthMask() != st->depthMask()) {
        cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
        gif.addZBuf(gfx->mCurrentZBufferPage, gfx->mCurrentZBFormat, st->depthMask(), 0);
        gif.addZBuf(gfx->mCurrentZBufferPage, gfx->mCurrentZBFormat, st->depthMask(), 1);
    }
    if (mCurrentState.depthTestMode() != st->depthTestMode() || mCurrentState.alphaTestMode() != st->alphaTestMode()
        || mCurrentState.alphaTestRef() != st->alphaTestRef()) {
        gif.addTest(st->depthTestMode(), st->alphaTestMode(), st->alphaTestRef(), 0);
        gif.addTest(st->depthTestMode(), st->alphaTestMode(), st->alphaTestRef(), 1);
    }
    if (mCurrentState.clampMode(0) != st->clampMode(0)) {
        gif.addClamp(st->clampMode(0), 0);
    }
    if (mCurrentState.blendMode(0) != st->blendMode(0) || mCurrentState.fixAlpha(0) != st->fixAlpha(0)) {
        gif.addAlpha(st->blendMode(0), st->fixAlpha(0), 0);
    }
    if (mCurrentState.clampMode(1) != st->clampMode(1)) {
        gif.addClamp(st->clampMode(1), 1);
    }
    if (mCurrentState.blendMode(1) != st->blendMode(1) || mCurrentState.fixAlpha(1) != st->fixAlpha(1)) {
        gif.addAlpha(st->blendMode(1), st->fixAlpha(1), 1);
    }
    mCurrentState = *st;
    gif.writeHeader(pp, 1);
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", sortItems__16cPS2DeferManager);
#ifdef SKIP_ASM
// A radix sort by the key, a byte at a time; after four passes the items are back where they were. The counts are
// shifted by one while they are taken, so that their running sums are each digit's first place.
void cPS2DeferManager::sortItems()
{
    cPS2ScratchPad* spr = SPRMan;
    tDeferSortItem* to = sortSwapBuffer;
    int numItems = mNumSortItems;
    tDeferSortItem* from = mSortItems;
    int (*counts)[257] = (int (*)[257])spr->claimBuffer(0, -1, 0);
    MEM_fill(counts, 0, 4 * sizeof(*counts));
    for (int i = 0; i < numItems; i++) {
        unsigned int key = from[i].mKey;
        counts[0][(key & 0xFF) + 1]++;
        counts[1][((key >> 8) & 0xFF) + 1]++;
        counts[2][((key >> 16) & 0xFF) + 1]++;
        counts[3][(key >> 24) + 1]++;
    }
    for (int i = 1; i < 256; i++) {
        counts[0][i] += counts[0][i - 1];
        counts[1][i] += counts[1][i - 1];
        counts[2][i] += counts[2][i - 1];
        counts[3][i] += counts[3][i - 1];
    }
    for (int shift = 0; shift < 32; shift += 8) {
        int* places = *counts + ((shift << 5) + (shift >> 3));   // counts[shift / 8]
        for (int i = 0; i < numItems; i++) {
            int place = places[(from[i].mKey >> shift) & 0xFF]++;
            to[place] = from[i];
        }
        tDeferSortItem* sorted = to;
        to = from;
        from = sorted;
    }
    spr->advanceBuffer();
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", makeSortKey__C10sDrawStatei);
#ifdef SKIP_ASM
/**
 * The key a bucket is sorted by. What must be drawn first comes first: the layer, opaque before transparent,
 * translucent draws by their depth; within those, what costs most to change is kept together: the VU1 program, then the
 * textures.
 *
 * alphaSortKey has 19 bits and only 10 have room: a larger one would run into the layer.
 */
// From peak3project's fork (github.com/peak3project/ssx3).
unsigned int sDrawState::makeSortKey(int texKey) const
{
    int layerRank = 31 - drawLayer();
    int sortRank;
    int sort = alphaSort();
    switch (sort) {
    case GM_SORT_OPAQUE: sortRank = 0x3FF; break;
    case GM_SORT_TRANSPARENT: sortRank = 0x3FE; break;
    case GM_SORT_TRANSLUCENT: sortRank = alphaSortKey(); break;
    default: sortRank = 0; break;
    }
    int programRank;
    switch (vifCodeState()) {
    case kVifCode_Snow: programRank = 6; break;
    case kVifCode_MixedPatches: programRank = 5; break;
    case kVifCode_Patches: programRank = 4; break;
    case kVifCode_Models: programRank = 3; break;
    case kVifCode_Characters:
    case kVifCode_CharacterShadows: programRank = 2; break;
    case kVifCode_Particles:
    case 8: programRank = 1; break;
    case kVifCode_None:
    default: programRank = 0; break;
    }
    int primary = (short)texKey;
    int secondary = texKey >> 16;
    int textures = 0;
    if (primary >= 0) {
        textures = primary;
    }
    if (secondary >= 0) {
        textures |= (secondary & 0xF) << 6;
    }
    textures &= 0x3FF;
    return ~((layerRank << 26) | (sortRank << 16) | (programRank << 13) | (textures << 3));
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", writeDefaultState__16cPS2DeferManagerPPUl);
#ifdef SKIP_ASM
// Writes all of the default draw state, for a chain that starts with nothing known.
//
// Retail bug: the second context's ZBUF and TEST take their fields one and two bits too high.
void cPS2DeferManager::writeDefaultState(ulong** pp)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    sDrawState st;
    sGifPacket gif;
    st = sDrawState::s_defaultDrawState;
    writeFlush(pp);
    writeVu1ProgramSetup(st.vifCodeState(), kSetup_Program, st.dmaDataPtr(), pp);

    gif.count = 0;
    gif.base = *pp;
    gif.cur = *pp + 6;
    gif.addClamp(st.clampMode(0), 0);
    gif.addAlpha(st.blendMode(0), st.fixAlpha(0), 0);
    gif.addZBuf(gfx->mCurrentZBufferPage, gfx->mCurrentZBFormat, (st.m_bitGroups[1] >> 22) & 1, 0);
    gif.addTest((st.m_bitGroups[1] >> 23) & 3, (st.m_bitGroups[1] >> 20) & 3, st.alphaTestRef(), 0);
    gif.addClamp(st.clampMode(1), 1);
    gif.addAlpha(st.blendMode(1), st.fixAlpha(1), 1);
    gif.addZBuf(gfx->mCurrentZBufferPage, gfx->mCurrentZBFormat, (st.m_bitGroups[1] >> 23) & 1, 1);
    gif.addTest((st.m_bitGroups[1] >> 25) & 3, (st.m_bitGroups[1] >> 22) & 3, st.alphaTestRef(), 1);
    gif.writeHeader(pp, 1);
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", findOrAddViewState__16cPS2DeferManagerPC15tDeferViewState);
#ifdef SKIP_ASM
static inline int sameVector(const t4vect& a, const t4vect& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

static inline int sameMatrix(const t4Matrix& a, const t4Matrix& b)
{
    return a.row[0].x == b.row[0].x && a.row[0].y == b.row[0].y && a.row[0].z == b.row[0].z && a.row[0].w == b.row[0].w
        && a.row[1].x == b.row[1].x && a.row[1].y == b.row[1].y && a.row[1].z == b.row[1].z && a.row[1].w == b.row[1].w
        && a.row[2].x == b.row[2].x && a.row[2].y == b.row[2].y && a.row[2].z == b.row[2].z && a.row[2].w == b.row[2].w
        && a.row[3].x == b.row[3].x && a.row[3].y == b.row[3].y && a.row[3].z == b.row[3].z && a.row[3].w == b.row[3].w;
}

// Makes a view's matrices the active ones, and keeps them if they are new. (No check that there is room.)
void cPS2DeferManager::findOrAddViewState(const tDeferViewState* view)
{
    int i;
    mActiveViewIndex = -1;
    for (i = 0; i < mIndexView; i++) {
        if (sameMatrix(mViewStates[i].mViewProj, view->mViewProj)
            && sameMatrix(mViewStates[i].mWorldClip, view->mWorldClip)
            && sameVector(mViewStates[i].mScreenScale, view->mScreenScale)
            && sameVector(mViewStates[i].mScreenOffset, view->mScreenOffset)) {
            mActiveViewIndex = i;
            break;
        }
    }
    if (mActiveViewIndex < 0) {
        Mat4CopyVolatile(mViewStates[mIndexView].mWorld, view->mWorld);
        Mat4CopyVolatile(mViewStates[mIndexView].mView, view->mView);
        Mat4CopyVolatile(mViewStates[mIndexView].mWorldView, view->mWorldView);
        mViewStates[mIndexView].mGuardScale = view->mGuardScale;
        mViewStates[mIndexView].mGuardOffset = view->mGuardOffset;
        Mat4CopyVolatile(mViewStates[mIndexView].mViewProj, view->mViewProj);
        Mat4CopyVolatile(mViewStates[mIndexView].mWorldClip, view->mWorldClip);
        mViewStates[mIndexView].mScreenScale = view->mScreenScale;
        mViewStates[mIndexView].mScreenOffset = view->mScreenOffset;
        mActiveViewIndex = mIndexView;
        mIndexView++;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", findOrAddScissor__16cPS2DeferManagerPC14tDeferViewPort);
#ifdef SKIP_ASM
// Likewise for a scissor rectangle.
void cPS2DeferManager::findOrAddScissor(const tDeferViewPort* port)
{
    int i;
    mActivePortIndex = kNoActivePort;
    for (i = 0; i < mIndexPort; i++) {
        if (mViewPorts[i].x == port->x && mViewPorts[i].y == port->y && mViewPorts[i].w == port->w
            && mViewPorts[i].h == port->h) {
            mActivePortIndex = i;
            break;
        }
    }
    if (mActivePortIndex < 0) {
        mViewPorts[mIndexPort].x = port->x;
        mViewPorts[mIndexPort].y = port->y;
        mViewPorts[mIndexPort].w = port->w;
        mViewPorts[mIndexPort].h = port->h;
        mActivePortIndex = mIndexPort;
        mIndexPort++;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", setCurrentState__16cPS2DeferManagerPC10sDrawState);
#ifdef SKIP_ASM
void cPS2DeferManager::setCurrentState(const sDrawState* src)
{
    mCurrentState = *src;
}
#endif

//100%
INCLUDE_ASM("render/bxps2deferman", writeVu1ProgramSetup__16cPS2DeferManageriiUiPPUl);
#ifdef SKIP_ASM
// The VU1 programs: chains that end in a RET, to be called.
// From a texture's -1..1 to its 0..1, v downwards. (A static of the function below; the flag is the compiler's.)
extern t4Matrix cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix;
extern int cPS2DeferManager_writeVu1ProgramSetup_initFlag;

static inline void setMatrix(t4Matrix& m, float ax, float bx, float cx, float dx, float ay, float by, float cy,
                             float dy, float az, float bz, float cz, float dz, float aw, float bw, float cw, float dw)
{
    m.row[0].x = ax; m.row[1].x = bx; m.row[2].x = cx; m.row[3].x = dx;
    m.row[0].y = ay; m.row[1].y = by; m.row[2].y = cy; m.row[3].y = dy;
    m.row[0].z = az; m.row[1].z = bz; m.row[2].z = cz; m.row[3].z = dz;
    m.row[0].w = aw; m.row[1].w = bw; m.row[2].w = cw; m.row[3].w = dw;
}

static inline void writeCall(ulong*& packet, unsigned int chain)
{
    packet[0] = DMA_CALL(chain);
    packet[1] = 0;
    packet += 2;
}

// Six quadwords for VU1: the view's matrix and the guard band's scale and offset.
static inline void copyView(ulong*& packet, int quad, const tDeferViewState* view)
{
    ((quadword*)packet)[quad + 0] = *(const quadword*)&view->mWorldView.row[0];
    ((quadword*)packet)[quad + 1] = *(const quadword*)&view->mWorldView.row[1];
    ((quadword*)packet)[quad + 2] = *(const quadword*)&view->mWorldView.row[2];
    ((quadword*)packet)[quad + 3] = *(const quadword*)&view->mWorldView.row[3];
    ((quadword*)packet)[quad + 4] = *(const quadword*)&view->mGuardScale;
    ((quadword*)packet)[quad + 5] = *(const quadword*)&view->mGuardOffset;
}

static inline void writeView(ulong*& packet, const tDeferViewState* view)
{
    packet[0] = DMA_TAG(kDMATag_CNT, 7);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(6, 0));
    copyView(packet, 2, view);
    packet += 16;
}

/**
 * Prepares VU1 for a draw state's program: uploads the program and its constants, the view's matrices, or both.
 *
 * @param type  the program, a VifCodeState
 * @param mode  kSetup_Program, kSetup_View or kSetup_Data
 * @param w3    a chain with the draw's own data, for the characters
 */
void cPS2DeferManager::writeVu1ProgramSetup(int type, int mode, unsigned int w3, ulong** pp)
{
    ulong* packet = *pp;
    tDeferViewState* view = &mViewStates[mActiveViewIndex];
    switch (type) {
    case kVifCode_None:
        break;
    case kVifCode_Patches:
        switch (mode) {
        case kSetup_Program:
            packet[0] = DMA_CALL(vu1_deferProgramChain1);
            packet[1] = 0;
            packet[2] = DMA_REF(12, vu1_deferProgram1Constants);
            packet[3] = 0;
            packet += 4;
            // and the view
        case kSetup_View:
            writeView(packet, view);
            break;
        case kSetup_Data:
            break;
        }
        break;
    case kVifCode_MixedPatches:
        switch (mode) {
        case kSetup_Program: {
            float steps[4];
            packet[0] = DMA_CALL(vu1_deferProgramChain2);
            packet[1] = 0;
            packet[2] = DMA_TAG(kDMATag_CNT, 13);
            packet[3] = 0;
            packet[4] = 0;
            packet[5] = VIF_PAIR(0, VIF_UNPACK_QUADS(11, 0));
            copyView(packet, 3, view);
            packet[18] = 0x0000008000000080;    // grey, for the GS's RGBAQ
            packet[19] = 0x0000008000000080;
            packet[20] = GIF_TAG(0, 1, 1, 0x5C, kGIF_PACKED, 3);    // textured strips
            packet[21] = 0x412;
            packet[22] = GIF_TAG(0, 1, 1, 0x25C, kGIF_PACKED, 3);   // the same in the GS's second context
            packet[23] = 0x412;
            packet[24] = GIF_TAG(0, 1, 1, 0x5D, kGIF_PACKED, 3);    // textured fans
            packet[25] = 0x412;
            packet[26] = GIF_TAG(0, 1, 1, 0x25D, kGIF_PACKED, 3);
            packet[27] = 0x412;
            packet[28] = 0;
            packet[29] = VIF_PAIR(0, VIF_UNPACK_QUADS(42, 0x200));
            cPS2BezierMan* bezierMan = (cPS2BezierMan*)cBezierMan_TheBezierMan;
            packet[30] = DMA_REF(18, bezierMan->mPatchCache.mBasis[0]);
            packet[31] = 0;
            packet += 32;
            packet[0] = DMA_REF(18, bezierMan->mPatchCache.mDBasis[0]);
            packet[1] = 0;
            packet += 2;
            packet[0] = DMA_TAG(kDMATag_CNT, 6);
            packet[1] = 0;
            // The parameter's step along a grid's side: 4, 6 and 8 points, each four times over.
            steps[0] = 1.0f / 3.0f;
            steps[1] = 1.0f / 5.0f;
            steps[2] = 1.0f / 7.0f;
            steps[3] = 0.0f;
            const int* stepBits = (const int*)steps;
            packet[2] = 0x0000021200000200;
            packet[3] = 0;
            packet[4] = (ulong)stepBits[0] | ((ulong)stepBits[0] << 32);
            packet[5] = (ulong)stepBits[0] | ((ulong)stepBits[0] << 32);
            packet[6] = 0x0000021600000204;
            packet[7] = 0;
            packet[8] = (ulong)stepBits[1] | ((ulong)stepBits[1] << 32);
            packet[9] = (ulong)stepBits[1] | ((ulong)stepBits[1] << 32);
            packet[10] = 0x0000021C0000020A;
            packet[11] = 0;
            packet[12] = (ulong)stepBits[2] | ((ulong)stepBits[2] << 32);
            packet[13] = (ulong)stepBits[2] | ((ulong)stepBits[2] << 32);
            packet += 14;
            break;
        }
        case kSetup_View:
            writeView(packet, view);
            break;
        case kSetup_Data:
            break;
        }
        break;
    case kVifCode_Models:
        switch (mode) {
        case kSetup_Program:
            packet[0] = DMA_CALL(vu1_deferProgramChain3);
            packet[1] = 0;
            packet[2] = DMA_TAG(kDMATag_CNT, 8);
            packet[3] = 0;
            packet[4] = 0;
            packet[5] = VIF_PAIR(0, VIF_UNPACK_QUADS(7, 0));
            copyView(packet, 3, view);
            packet[18] = 0x000002C20000010C;
            packet[19] = 0;
            packet += 20;
            packet[0] = DMA_REF(7, vu1_deferProgram3Constants);
            packet[1] = 0;
            packet += 2;
            break;
        case kSetup_View:
            writeView(packet, view);
            break;
        case kSetup_Data:
            break;
        }
        break;
    case kVifCode_Particles:
        // Retail oddity: the program starts with the guard band's matrices, a new view gives it the screen's.
        switch (mode) {
        case kSetup_Program: {
            packet[0] = DMA_CALL(vu1_deferProgramChain4);
            packet[1] = 0;
            packet[2] = DMA_TAG(kDMATag_CNT, 8);
            packet[3] = 0;
            packet[4] = 0;
            packet[5] = VIF_PAIR(0, VIF_UNPACK_QUADS(7, 0));
            packet += 6;
            copyQuads(packet, &view->mWorldView, 4);
            t4Vector scale = view->mGuardScale;
            scale.z *= 1.0f / 16.0f;
            copyQuads(packet, &scale, 1);
            t4Vector offset = view->mGuardOffset;
            offset.z *= 1.0f / 16.0f;
            copyQuads(packet, &offset, 1);
            t4Vector spriteScale;
            spriteScale.x = view->mView.row[0].x;
            spriteScale.y = view->mView.row[1].y;
            spriteScale.z = 0.0f;
            spriteScale.w = 0.0f;
            copyQuads(packet, &spriteScale, 1);
            break;
        }
        case kSetup_View: {
            packet[0] = DMA_TAG(kDMATag_CNT, 8);
            packet[1] = 0;
            packet[2] = 0;
            packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(7, 0));
            packet += 4;
            copyQuads(packet, &view->mWorldClip, 4);
            t4Vector scale = view->mScreenScale;
            scale.z *= 1.0f / 16.0f;
            copyQuads(packet, &scale, 1);
            t4Vector offset = view->mScreenOffset;
            offset.z *= 1.0f / 16.0f;
            copyQuads(packet, &offset, 1);
            t4Vector spriteScale;
            spriteScale.x = view->mViewProj.row[0].x;
            spriteScale.y = view->mViewProj.row[1].y;
            spriteScale.z = 0.0f;
            spriteScale.w = 0.0f;
            copyQuads(packet, &spriteScale, 1);
            break;
        }
        case kSetup_Data:
            break;
        }
        break;
    case kVifCode_Snow:
        switch (mode) {
        case kSetup_Program: {
            packet[0] = DMA_CALL(vu1_deferProgramChain5);
            packet[1] = 0;
            packet[2] = DMA_TAG(kDMATag_CNT, 4);
            packet[3] = 0;
            packet[4] = 0;
            packet[5] = VIF_PAIR(0, VIF_UNPACK_QUADS(3, 0));
            packet += 6;
            t4Vector scale = view->mScreenScale;
            scale.z *= 1.0f / 16.0f;
            copyQuads(packet, &scale, 1);
            t4Vector offset = view->mScreenOffset;
            offset.z *= 1.0f / 16.0f;
            copyQuads(packet, &offset, 1);
            t4Vector spriteScale;
            spriteScale.x = view->mViewProj.row[0].x;
            spriteScale.y = view->mViewProj.row[1].y;
            spriteScale.z = 0.0f;
            spriteScale.w = 0.0f;
            copyQuads(packet, &spriteScale, 1);
            break;
        }
        case kSetup_View: {
            packet[0] = DMA_TAG(kDMATag_CNT, 4);
            packet[1] = 0;
            packet[2] = 0;
            packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(3, 0));
            packet += 4;
            t4Vector scale = view->mScreenScale;
            scale.z *= 1.0f / 16.0f;
            copyQuads(packet, &scale, 1);
            t4Vector offset = view->mScreenOffset;
            offset.z *= 1.0f / 16.0f;
            copyQuads(packet, &offset, 1);
            t4Vector spriteScale;
            spriteScale.x = view->mViewProj.row[0].x;
            spriteScale.y = view->mViewProj.row[1].y;
            spriteScale.z = 0.0f;
            spriteScale.w = 0.0f;
            copyQuads(packet, &spriteScale, 1);
            break;
        }
        case kSetup_Data:
            break;
        }
        break;
    case kVifCode_Characters:
        if (cPS2DeferManager_writeVu1ProgramSetup_initFlag == 0) {
            setMatrix(cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix, 0.5f, 0.0f, 0.0f, 0.5f, 0.0f, -0.5f, 0.0f,
                      0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
            cPS2DeferManager_writeVu1ProgramSetup_initFlag = 1;
        }
        switch (mode) {
        case kSetup_Program: {
            packet[0] = DMA_CALL(vu1_deferProgramChain6);
            packet[1] = 0;
            packet[2] = DMA_TAG(kDMATag_CNT, 7);
            packet[3] = 0;
            packet[4] = 0;
            packet[5] = VIF_PAIR(0, VIF_UNPACK_QUADS(6, 0));
            copyView(packet, 3, view);
            packet[18] = DMA_TAG(kDMATag_CNT, 5);
            packet[19] = 0;
            packet[20] = 0;
            packet[21] = VIF_PAIR(0, VIF_UNPACK_QUADS(4, 0x392));
            packet[22] = GIF_TAG(0, 1, 1, 0x25C, kGIF_PACKED, 3);
            packet[23] = 0x412;
            tRenderMatrix textureMatrix = view->mWorld;
            textureMatrix = cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix * textureMatrix;
            ((quadword*)packet)[12] = *(const quadword*)&textureMatrix.row[0];
            ((quadword*)packet)[13] = *(const quadword*)&textureMatrix.row[1];
            ((quadword*)packet)[14] = *(const quadword*)&textureMatrix.row[2];
            packet += 30;
            if (w3 != 0) {
                writeCall(packet, w3);
            }
            break;
        }
        case kSetup_View: {
            packet[0] = DMA_TAG(kDMATag_CNT, 7);
            packet[1] = 0;
            packet[2] = 0;
            packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(6, 0));
            copyView(packet, 2, view);
            packet[16] = DMA_TAG(kDMATag_CNT, 5);
            packet[17] = 0;
            packet[18] = 0;
            packet[19] = VIF_PAIR(0, VIF_UNPACK_QUADS(4, 0x392));
            packet[20] = GIF_TAG(0, 1, 1, 0x25C, kGIF_PACKED, 3);
            packet[21] = 0x412;
            tRenderMatrix textureMatrix = view->mWorld;
            textureMatrix = cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix * textureMatrix;
            ((quadword*)packet)[11] = *(const quadword*)&textureMatrix.row[0];
            ((quadword*)packet)[12] = *(const quadword*)&textureMatrix.row[1];
            ((quadword*)packet)[13] = *(const quadword*)&textureMatrix.row[2];
            packet += 28;
            if (w3 != 0) {
                writeCall(packet, w3);
            }
            break;
        }
        case kSetup_Data:
            if (w3 != 0) {
                writeCall(packet, w3);
            }
            break;
        }
        break;
    case kVifCode_CharacterShadows:
        switch (mode) {
        case kSetup_Program:
            writeCall(packet, (unsigned int)vu1_deferProgramChain6);
            if (w3 != 0) {
                writeCall(packet, w3);
            }
            break;
        case kSetup_View:
            if (w3 != 0) {
                writeCall(packet, w3);
            }
            break;
        case kSetup_Data:
            if (w3 != 0) {
                writeCall(packet, w3);
            }
            break;
        }
        break;
    case 8:
        break;
    }
    *pp = packet;
}
#endif
