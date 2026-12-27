#ifndef RENDER_BXPS2DEFERMAN_H
#define RENDER_BXPS2DEFERMAN_H

// cPS2DeferManager: the frame's draws, held back so that they can be sorted. Whoever draws builds a packet and submits
// it with the draw state it needs (cPS2GraphicsMan::AddDMAToWorld). At the end of the frame packets with the same
// state, textures and view go into one bucket, the buckets are sorted by what their state asks for, and one DMA chain
// calls their packets in that order, with the GS registers that change in between. The renderer owns the one instance
// (cPS2GraphicsMan::mpDeferMan). Where the names and sizes come from: docs/classes/defermanager.md.

#include "layout.h"
#include "common.h"
#include "bx/math3d.h"
#include "render/graphicsman.h"
#include "render/ps2packet.h"

// The two textures of a draw state in one word.
union cTexKey {
    int key;
    short texid[2];         // by context; < 0: none

    void set(short first, short second)
    {
        texid[0] = first;
        texid[1] = second;
    }
    short getTexture(int contextid) const { return texid[contextid]; }
};

// One submitted packet.
struct tDeferSubmit {
    sDrawState mDrawState;          // 0x00
    ulong* mPacket;                 // 0x14
    ulong* mTail;                   // 0x18  its end, where the tag that links to the next one goes
    short mViewIndex;               // 0x1C  index into mViewStates
    short mContinuation;            // 0x1E  nonzero: must follow the packet submitted before it
    char unk_20[0x60];              // 0x20
};

CHECK_OFFSET(tDeferSubmit, mDrawState, 0x00);
CHECK_OFFSET(tDeferSubmit, mPacket, 0x14);
CHECK_OFFSET(tDeferSubmit, mTail, 0x18);
CHECK_OFFSET(tDeferSubmit, mViewIndex, 0x1C);
CHECK_OFFSET(tDeferSubmit, mContinuation, 0x1E);
CHECK_OFFSET(tDeferSubmit, unk_20, 0x20);
CHECK_SIZE(tDeferSubmit, 0x80);

// A draw state kept once, however many packets use it.
struct cDrawStateList {
    sDrawState mDrawState;          // 0x00
    cDrawStateList* mpNext;         // 0x14  in the chain of its hash
};

CHECK_OFFSET(cDrawStateList, mDrawState, 0x00);
CHECK_OFFSET(cDrawStateList, mpNext, 0x14);
CHECK_SIZE(cDrawStateList, 0x18);

// The packets of one state, texture pair and view, chained.
struct tDeferBucket {
    cDrawStateList* mpState;        // 0x00
    cTexKey mTexKey;                // 0x04
    int mViewIndex;                 // 0x08
    ulong* mPacket;                 // 0x0C  the first packet (0: none yet)
    ulong* mTail;                   // 0x10  the last packet's end
    int mLinked;                    // 0x14  nonzero: part of a run of continuations, takes no other packets
    tDeferBucket* mpLink;           // 0x18  the next bucket of the run
    tDeferBucket* mpNext;           // 0x1C  in the chain of its hash

    tDeferBucket() {}
    void appendPacket(ulong* packet, ulong* tail);
};

CHECK_OFFSET(tDeferBucket, mpState, 0x00);
CHECK_OFFSET(tDeferBucket, mTexKey, 0x04);
CHECK_OFFSET(tDeferBucket, mViewIndex, 0x08);
CHECK_OFFSET(tDeferBucket, mPacket, 0x0C);
CHECK_OFFSET(tDeferBucket, mTail, 0x10);
CHECK_OFFSET(tDeferBucket, mLinked, 0x14);
CHECK_OFFSET(tDeferBucket, mpLink, 0x18);
CHECK_OFFSET(tDeferBucket, mpNext, 0x1C);
CHECK_SIZE(tDeferBucket, 0x20);

struct tDeferSortItem {
    unsigned int mKey;              // 0x0  sDrawState::makeSortKey's
    tDeferBucket* mpBucket;         // 0x4
};

CHECK_OFFSET(tDeferSortItem, mKey, 0x0);
CHECK_OFFSET(tDeferSortItem, mpBucket, 0x4);
CHECK_SIZE(tDeferSortItem, 0x8);

// The matrices a packet is drawn with: the renderer's own block from mWorld to mScreenOffset, kept once for each view.
struct tDeferViewState {
    t4Matrix mWorld;                // 0x000
    t4Matrix mView;                 // 0x040
    t4Matrix mWorldView;            // 0x080
    t4Vector mGuardScale;             // 0x0C0
    t4Vector mGuardOffset;            // 0x0D0
    t4Matrix mViewProj;             // 0x0E0
    t4Matrix mWorldClip;            // 0x120
    t4Vector mScreenScale;            // 0x160
    t4Vector mScreenOffset;           // 0x170
};

CHECK_OFFSET(tDeferViewState, mWorld, 0x000);
CHECK_OFFSET(tDeferViewState, mView, 0x040);
CHECK_OFFSET(tDeferViewState, mWorldView, 0x080);
CHECK_OFFSET(tDeferViewState, mGuardScale, 0x0C0);
CHECK_OFFSET(tDeferViewState, mGuardOffset, 0x0D0);
CHECK_OFFSET(tDeferViewState, mViewProj, 0x0E0);
CHECK_OFFSET(tDeferViewState, mWorldClip, 0x120);
CHECK_OFFSET(tDeferViewState, mScreenScale, 0x160);
CHECK_OFFSET(tDeferViewState, mScreenOffset, 0x170);
CHECK_SIZE(tDeferViewState, 0x180);

// A scissor rectangle in pixels.
struct tDeferViewPort {
    unsigned short x;               // 0x0
    unsigned short y;               // 0x2
    unsigned short w;               // 0x4
    unsigned short h;               // 0x6
};

CHECK_OFFSET(tDeferViewPort, x, 0x0);
CHECK_OFFSET(tDeferViewPort, y, 0x2);
CHECK_OFFSET(tDeferViewPort, w, 0x4);
CHECK_OFFSET(tDeferViewPort, h, 0x6);
CHECK_SIZE(tDeferViewPort, 0x8);

// Where a texture is needed in the frame's list, so that the texture manager can tell what to throw out.
struct tTextureUse {
    int mLastUse;                   // 0x0
    int mCount;                     // 0x4  less one
};

// The layers at which the frame's list is cut.
struct tPassSplit {
    int layer[2];
};

struct cPS2DeferManager {
    enum {
        kMaxSubmitDMA = 2600, kMaxDrawStates = 1024, kMaxStates = 2048, kMaxSortElements = 1024, kMaxNumViewState = 12,
        kMaxNumViewPort = 64, kMaxTextures = 2000
    };
    enum { kNoActivePort = -1 };
    // What writeVu1ProgramSetup has to send again.
    enum { kSetup_Program = 0, kSetup_View = 1, kSetup_Data = 2 };

    int mNumSubmitDMA;                                  // 0x00000
    char unk_00004[0x7C];                               // 0x00004
    tDeferSubmit mSubmits[kMaxSubmitDMA];               // 0x00080
    int mUsedDrawStates;                                // 0x51480
    cDrawStateList mDrawStates[kMaxDrawStates];         // 0x51484  the presets first, then the frame's
    int mNumStaticStates;                               // 0x57484  the presets, which stay from frame to frame
    cDrawStateList* mpPresetStates[3];                  // 0x57488  the world models': opaque, additive, transparent
    int mUsedStates;                                    // 0x57494
    tDeferBucket mBuckets[kMaxStates];                  // 0x57498
    char unk_67498[0x8];                                // 0x67498
    cDrawStateList* mStateHash[0x100];                  // 0x674A0
    tDeferBucket* mBucketHash[0x100];                   // 0x678A0
    tDeferBucket* mpLastBucket;                         // 0x67CA0  the packet's before, for continuations
    int mNumSortItems;                                  // 0x67CA4
    tDeferSortItem mSortItems[kMaxSortElements];        // 0x67CA8
    sDrawState mCurrentState;                           // 0x69CA8  what the chain written so far has set up
    unsigned int mCurrentDmaData;                       // 0x69CBC  likewise the state's dmaDataPtr
    int mActiveViewIndex;                               // 0x69CC0  submits take it; later what the chain has set up
    int mActivePortIndex;                               // 0x69CC4  likewise
    int mIndexView;                                     // 0x69CC8  the view states in use
    int unk_69CCC;                                      // 0x69CCC
    tDeferViewState mViewStates[kMaxNumViewState];      // 0x69CD0
    int mIndexPort;                                     // 0x6AED0  the view ports in use
    tDeferViewPort mViewPorts[kMaxNumViewPort];         // 0x6AED4
    char unk_6B0D4[0x2C];                               // 0x6B0D4

    cPS2DeferManager();

    void buildPresetStates();
    void resetFrame();
    void setCurrentState(const sDrawState* src);

    cDrawStateList* Find(const sDrawState& key, unsigned char hash);
    tDeferBucket* Find1(cDrawStateList* stateEntry, int texKey, unsigned char hash, int matrixIndex);
    tDeferBucket* newBucket(cDrawStateList* state, int texKey, int viewIndex);
    tDeferBucket* getBucket(cDrawStateList* state, int texKey, int viewIndex);

    void findOrAddViewState(const tDeferViewState* view);
    void findOrAddScissor(const tDeferViewPort* port);

    void buildDmaChains(ulong** draws, ulong** drawsOver, ulong** uploads, ulong** uploadsOver);
    void bucketRecords();
    void sortItems();
    void writeDefaultState(ulong** pp);
    void writeStateChange(const sDrawState* st, int viewIndex, ulong** pp);
    void writeVu1ProgramSetup(int type, int mode, unsigned int w3, ulong** pp);

    static unsigned char hashKey(int key);
    static unsigned char hashBucket(const cDrawStateList* state, int texKey);

    static tTextureUse textureUseTable[kMaxTextures] __asm__("cPS2DeferManager_textureUseTable");
    static tDeferSortItem sortSwapBuffer[] __asm__("cPS2DeferManager_sortSwapBuffer");
    // The frame is drawn in three passes, cut where these layers begin: POSTGAME, then OVERLAY0.
    static const tPassSplit passSplitTypes[] __asm__("cPS2DeferManager_passSplitTypes");
    // From a texture's -1..1 to its 0..1, v downwards. (A static of writeVu1ProgramSetup; the flag is the compiler's.)
    static t4Matrix texBiasMatrix __asm__("cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix");
    static int texBiasMatrixSet __asm__("cPS2DeferManager_writeVu1ProgramSetup_initFlag");
};

CHECK_OFFSET(cPS2DeferManager, mNumSubmitDMA, 0x00000);
CHECK_OFFSET(cPS2DeferManager, unk_00004, 0x00004);
CHECK_OFFSET(cPS2DeferManager, mSubmits, 0x00080);
CHECK_OFFSET(cPS2DeferManager, mUsedDrawStates, 0x51480);
CHECK_OFFSET(cPS2DeferManager, mDrawStates, 0x51484);
CHECK_OFFSET(cPS2DeferManager, mNumStaticStates, 0x57484);
CHECK_OFFSET(cPS2DeferManager, mpPresetStates, 0x57488);
CHECK_OFFSET(cPS2DeferManager, mUsedStates, 0x57494);
CHECK_OFFSET(cPS2DeferManager, mBuckets, 0x57498);
CHECK_OFFSET(cPS2DeferManager, unk_67498, 0x67498);
CHECK_OFFSET(cPS2DeferManager, mStateHash, 0x674A0);
CHECK_OFFSET(cPS2DeferManager, mBucketHash, 0x678A0);
CHECK_OFFSET(cPS2DeferManager, mpLastBucket, 0x67CA0);
CHECK_OFFSET(cPS2DeferManager, mNumSortItems, 0x67CA4);
CHECK_OFFSET(cPS2DeferManager, mSortItems, 0x67CA8);
CHECK_OFFSET(cPS2DeferManager, mCurrentState, 0x69CA8);
CHECK_OFFSET(cPS2DeferManager, mCurrentDmaData, 0x69CBC);
CHECK_OFFSET(cPS2DeferManager, mActiveViewIndex, 0x69CC0);
CHECK_OFFSET(cPS2DeferManager, mActivePortIndex, 0x69CC4);
CHECK_OFFSET(cPS2DeferManager, mIndexView, 0x69CC8);
CHECK_OFFSET(cPS2DeferManager, unk_69CCC, 0x69CCC);
CHECK_OFFSET(cPS2DeferManager, mViewStates, 0x69CD0);
CHECK_OFFSET(cPS2DeferManager, mIndexPort, 0x6AED0);
CHECK_OFFSET(cPS2DeferManager, mViewPorts, 0x6AED4);
CHECK_OFFSET(cPS2DeferManager, unk_6B0D4, 0x6B0D4);
CHECK_SIZE(cPS2DeferManager, 0x6B100);

// The hash of a word, eight bits of it: each byte's share is worth 33 of itself.
inline unsigned char cPS2DeferManager::hashKey(int key)
{
    return ((key << 5) + key) ^ ((((key >> 8) << 5) + key) >> 8) ^ ((((key >> 16) << 5) + key) >> 16)
        ^ ((((key >> 24) << 5) + key) >> 24);
}

inline unsigned char cPS2DeferManager::hashBucket(const cDrawStateList* state, int texKey)
{
    int primary = (short)texKey;
    int secondary = texKey >> 16;
    return hashKey((int)state ^ (primary | ((secondary + 2) << 16)));
}

inline tDeferBucket* cPS2DeferManager::newBucket(cDrawStateList* state, int texKey, int viewIndex)
{
    tDeferBucket* bucket = &mBuckets[mUsedStates++];
    bucket->mpState = state;
    bucket->mTexKey.key = texKey;
    bucket->mViewIndex = viewIndex;
    bucket->mPacket = 0;
    bucket->mLinked = 0;
    bucket->mpLink = 0;
    return bucket;
}

// The bucket of a state, textures and view, a new one if there is none yet: for who files packets without submitting
// them.
inline tDeferBucket* cPS2DeferManager::getBucket(cDrawStateList* state, int texKey, int viewIndex)
{
    int hash = hashBucket(state, texKey);
    tDeferBucket* bucket = Find1(state, texKey, hash, viewIndex);
    if (bucket != 0) {
        return bucket;
    }
    bucket = newBucket(state, texKey, viewIndex);
    int sortKey = state->mDrawState.makeSortKey(texKey);
    bucket->mpNext = mBucketHash[hash];
    mBucketHash[hash] = bucket;
    mSortItems[mNumSortItems].mKey = sortKey;
    mSortItems[mNumSortItems++].mpBucket = bucket;
    return bucket;
}

#endif /* RENDER_BXPS2DEFERMAN_H */
