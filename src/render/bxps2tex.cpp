#include "common.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "mem/memfill.h"
#include "eeasm.h"
#include "libc.h"
#include "render/argb.h"
#include "render/bxps2deferman.h"
#include "render/bxps2tex.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "render/ps2packet.h"
#include "render/ps2scratchpad.h"
#include "sce/eekernel.h"

//100%
INCLUDE_ASM("render/bxps2tex", init__9cVRAMHeapiiP12cLinkTexInfo);
#ifdef SKIP_ASM
void cVRAMHeap::init(int startAddr, int heapSize, cLinkTexInfo* textures)
{
    int i;
    mHeapSize = heapSize;
    mBlocks[0].mBlockAddr = startAddr;
    mBlocks[0].mBlockSize = heapSize;
    mBlocks[0].mPrev = tVRAMBlock::kLinkEnd;
    mBlocks[0].mNext = tVRAMBlock::kLinkEnd;
    mBlocks[0].mOwner = -1;
    for (i = 1; i < kMaxVRAMBlocks - 1; i++) {
        mBlocks[i].mBlockAddr &= ~tVRAMBlock::VRB_USED;
        mBlocks[i].mNext = i + 1;
    }
    mBlocks[kMaxVRAMBlocks - 1].mNext = tVRAMBlock::kLinkEnd;
    for (i = 0; i < kNumSizeClasses; i++) {
        mUsed[i].mSNext = tVRAMBlock::kLinkEnd;
        mUsed[i].mSPrev = tVRAMBlock::kLinkEnd;
        mUnused[i].mSNext = tVRAMBlock::kLinkEnd;
        mUnused[i].mSPrev = tVRAMBlock::kLinkEnd;
    }
    mAddress.mNext = 0;
    mAddress.mPrev = tVRAMBlock::kLinkEnd;
    mAddress.mSPrev = tVRAMBlock::kLinkEnd;
    mAddress.mSNext = tVRAMBlock::kLinkEnd;
    fileBlock(0);
    mTextures = textures;
    mFree.mPrev = tVRAMBlock::kLinkEnd;
    mFree.mSPrev = tVRAMBlock::kLinkEnd;
    mFree.mSNext = tVRAMBlock::kLinkEnd;
    mFree.mNext = 1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", moveBlocksToScratchpad__9cVRAMHeap);
#ifdef SKIP_ASM
void cVRAMHeap::moveBlocksToScratchpad()
{
    SyncDCache(mBlockStore, (char*)mBlockStore + sizeof(mBlockStore) - 1);
    mBlocks = (tVRAMBlock*)scratchpad_loadSpareArea(mBlockStore, sizeof(mBlockStore), 2);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", moveBlocksFromScratchpad__9cVRAMHeap);
#ifdef SKIP_ASM
void cVRAMHeap::moveBlocksFromScratchpad()
{
    InvalidDCache(mBlockStore, (char*)mBlockStore + sizeof(mBlockStore) - 1);
    scratchpad_storeSpareArea(mBlockStore, sizeof(mBlockStore), 2);
    mBlocks = mBlockStore;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", popSpareBlock__9cVRAMHeap);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
int cVRAMHeap::popSpareBlock()
{
    int idx = mFree.mNext;
    mFree.mNext = mBlocks[idx].mNext;
    return idx;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", removeFromAddressList__9cVRAMHeapi);
#ifdef SKIP_ASM
// What a back link leads to: a block, or one of the lists' heads.
static inline tVRAMBlock* resolveLink(cVRAMHeap* heap, int link)
{
    tVRAMBlock* block;
    if (link < 0) {
        if ((link & tVRAMBlock::kHeadKind) == tVRAMBlock::kHeadUsed) {
            block = &heap->mUsed[link & tVRAMBlock::kHeadIndex];
        } else {
            block = &heap->mUnused[link & tVRAMBlock::kHeadIndex];
        }
    } else {
        block = &heap->mBlocks[link];
    }
    return block;
}

// Its memory has gone to the block before it.
void cVRAMHeap::removeFromAddressList(int idx)
{
    tVRAMBlock* block = &mBlocks[idx];
    resolveLink(this, block->mPrev)->mNext = block->mNext;
    if (block->mNext >= 0) {
        mBlocks[block->mNext].mPrev = block->mPrev;
    }
    block->mNext = mFree.mNext;
    mFree.mNext = idx;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", fileBlock__9cVRAMHeapi);
#ifdef SKIP_ASM
static inline int floorLog2(int x)
{
#if EE_INLINE_ASM
    // plzcw counts the bits below the sign that are the same as it.
    int64_t r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "r"(x));
    return r;
#else
    unsigned int bits = x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

// Puts a block in its size class's list: the used ones go by address, the free ones by size.
void cVRAMHeap::fileBlock(int idx)
{
    tVRAMBlock* block = &mBlocks[idx];
    tVRAMBlock* heads;
    int headLink;
    if (block->mBlockAddr & tVRAMBlock::VRB_USED) {
        heads = mUsed;
        headLink = tVRAMBlock::kIsHead | tVRAMBlock::kHeadUsed;
    } else {
        heads = mUnused;
        headLink = tVRAMBlock::kIsHead | tVRAMBlock::kHeadFree;
    }
    int sizeClass = floorLog2(block->mBlockSize) - kMinSizeLog;
    tVRAMBlock* head = &heads[sizeClass];
    int first = head->mSNext;
    if (first == tVRAMBlock::kLinkEnd) {
        head->mSNext = idx;
        block->mSPrev = sizeClass | headLink;
        block->mSNext = first;
        return;
    }
    for (int i = first; i >= 0; i = mBlocks[i].mSNext) {
        tVRAMBlock* other = &mBlocks[i];
        if (other->mSNext == tVRAMBlock::kLinkEnd) {
            other->mSNext = idx;
            block->mSPrev = i;
            block->mSNext = tVRAMBlock::kLinkEnd;
            return;
        }
        if ((heads == mUsed && other->mBlockAddr > block->mBlockAddr) ||
            (heads == mUnused && other->mBlockSize >= block->mBlockSize)) {
            int link = other->mSPrev;
            block->mSNext = i;
            block->mSPrev = link;
            resolveLink(this, link)->mSNext = idx;
            mBlocks[block->mSNext].mSPrev = idx;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", unfileBlock__9cVRAMHeapi);
#ifdef SKIP_ASM
void cVRAMHeap::unfileBlock(int idx)
{
    tVRAMBlock* block = &mBlocks[idx];
    resolveLink(this, block->mSPrev)->mSNext = block->mSNext;
    if (block->mSNext >= 0) {
        mBlocks[block->mSNext].mSPrev = block->mSPrev;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", allocFromBlock__9cVRAMHeapii);
#ifdef SKIP_ASM
// Takes a free block, and leaves what it has too much as another.
void cVRAMHeap::allocFromBlock(int idx, int size)
{
    tVRAMBlock* block = &mBlocks[idx];
    unfileBlock(idx);
    if (size == block->mBlockSize || mFree.mNext == tVRAMBlock::kLinkEnd) {
        block->mBlockAddr |= tVRAMBlock::VRB_USED;
    } else {
        int restIdx = popSpareBlock();
        tVRAMBlock* rest = &mBlocks[restIdx];
        rest->mBlockAddr = block->mBlockAddr + size;
        rest->mBlockSize = block->mBlockSize - size;
        rest->mOwner = -1;
        rest->mPrev = idx;
        int next = block->mNext;
        rest->mNext = next;
        if (next >= 0) {
            mBlocks[next].mPrev = restIdx;
        }
        block->mNext = restIdx;
        fileBlock(restIdx);
        block->mBlockSize = size;
        block->mBlockAddr |= tVRAMBlock::VRB_USED;
    }
    fileBlock(idx);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", freeBlock__9cVRAMHeapi);
#ifdef SKIP_ASM
// Tells the texture, and joins the block with the free ones on both sides of it.
void cVRAMHeap::freeBlock(int idx)
{
    tVRAMBlock* block = &mBlocks[idx];
    if (block->mOwner != tVRAMBlock::kNoOwner) {
        tTexInfo* texture = mTextures[block->mOwner].pTexInfo;
        if ((block->mBlockAddr >> 2) & 1) {     // VRB_CLUT
            texture->mCLUTAddr = tTexInfo::kNoVRAM;
            texture->mCLUTBlock = tTexInfo::kNoVRAM;
        } else {
            texture->mTexAddr = tTexInfo::kNoVRAM;
            texture->mTexBlock = tTexInfo::kNoVRAM;
        }
    }
    block->mBlockAddr &= ~tVRAMBlock::VRB_FLAGS;
    unfileBlock(idx);
    fileBlock(idx);
    for (;;) {
        int prev = block->mPrev;
        if (prev >= 0 && (mBlocks[prev].mBlockAddr & tVRAMBlock::VRB_USED) == 0) {
            idx = prev;
            block = &mBlocks[prev];
        } else {
            int next = block->mNext;
            if (next < 0 || (mBlocks[next].mBlockAddr & tVRAMBlock::VRB_USED)) {
                return;
            }
        }
        unfileBlock(idx);
        unfileBlock(block->mNext);
        block->mBlockSize += mBlocks[block->mNext].mBlockSize;
        removeFromAddressList(block->mNext);
        fileBlock(idx);
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", freeUnlockedBlocks__9cVRAMHeap);
#ifdef SKIP_ASM
void cVRAMHeap::freeUnlockedBlocks()
{
    int i = mAddress.mNext;
    while (i >= 0) {
        tVRAMBlock* block = &mBlocks[i];
        int next = block->mNext;            // the next used one: freeing this may join it with the free ones between
        while (next >= 0) {
            if (mBlocks[next].mBlockAddr & tVRAMBlock::VRB_USED) break;
            next = mBlocks[next].mNext;
        }
        if (block->mBlockAddr & tVRAMBlock::VRB_USED) {
            if (((block->mBlockAddr >> 1) & 1) == 0) {      // VRB_LOCKED
                freeBlock(i);
            }
        }
        i = next;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", freeAllBlocks__9cVRAMHeap);
#ifdef SKIP_ASM
void cVRAMHeap::freeAllBlocks()
{
    int i = mAddress.mNext;
    while (i >= 0) {
        tVRAMBlock* block = &mBlocks[i];
        int next = block->mNext;            // the next used one: freeing this may join it with the free ones between
        while (next >= 0) {
            if (mBlocks[next].mBlockAddr & tVRAMBlock::VRB_USED) break;
            next = mBlocks[next].mNext;
        }
        if (block->mBlockAddr & tVRAMBlock::VRB_USED) {
            if ((block->mBlockAddr >> 1) & 1) {             // VRB_LOCKED
                block->mBlockAddr &= ~tVRAMBlock::VRB_LOCKED;
            }
            freeBlock(i);
        }
        i = next;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", resetTextureUseTable);
#ifdef SKIP_ASM
static inline quadword makeQuadword(ulong low, ulong high)
{
    union {
        ulong halves[2];
        quadword whole;
    } value;
    value.halves[0] = low;
    value.halves[1] = high;
    return value.whole;
}

static inline unsigned int spareScratchpad()
{
    char* start = cPS2ScratchPad::freeSpace;
    return start ? 0x70004000 - (int)start : 0;
}

// Sets the table to -1, by way of the scratchpad: it is out of the data cache, and stays so.
extern "C" void resetTextureUseTable()
{
    quadword fill = makeQuadword(0xFFFFFFFF, 0xFFFFFFFF);
    InvalidDCache(cPS2DeferManager::textureUseTable,
                  (char*)cPS2DeferManager::textureUseTable + sizeof(cPS2DeferManager::textureUseTable) - 1);
    quadword* cursor = (quadword*)cPS2ScratchPad::freeSpace;
    for (unsigned int n = spareScratchpad() / sizeof(quadword); n != 0; n--) {
        *cursor++ = fill;
    }
    int chunk = spareScratchpad() / sizeof(tTextureUse);
    for (int i = 0; i < cPS2DeferManager::kMaxTextures; i += chunk) {
        int left = cPS2DeferManager::kMaxTextures - i;
        if (left < chunk) {
            chunk = left;
        }
        scratchpad_storeSpareArea(&cPS2DeferManager::textureUseTable[i], chunk * sizeof(tTextureUse), 2);
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", findFreeBlock__9cVRAMHeapi);
#ifdef SKIP_ASM
// The same in one register.
static inline int floorLog2InPlace(int x)
{
#if EE_INLINE_ASM
    int64_t r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "0"(x));
    return r;
#else
    return floorLog2(x);
#endif /* EE_INLINE_ASM */
}

// The first that is large enough, from the smallest up.
int cVRAMHeap::findFreeBlock(int size)
{
    for (int sizeClass = floorLog2InPlace(size) - kMinSizeLog; sizeClass < kNumSizeClasses; sizeClass++) {
        int i = mUnused[sizeClass].mSNext;
        while (i >= 0) {
            if (mBlocks[i].mBlockSize >= size) {
                return i;
            }
            i = mBlocks[i].mSNext;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", findLargestFreeBlock__9cVRAMHeap);
#ifdef SKIP_ASM
int cVRAMHeap::findLargestFreeBlock()
{
    int i = mAddress.mNext;
    int largestSize = 0;
    int largest = -1;
    while (i >= 0) {
        if (!(mBlocks[i].mBlockAddr & tVRAMBlock::VRB_USED)) {
            int size = mBlocks[i].mBlockSize;
            if (size >= largestSize) {
                largestSize = size;
                largest = i;
            }
        }
        i = mBlocks[i].mNext;
    }
    return largest;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", evictCheapestBlock__9cVRAMHeapiiii);
#ifdef SKIP_ASM
// Frees one block of the size's class. The cost is what will have to be uploaded again: nothing for a texture the frame
// does not need any more, or its size for each time it is still drawn with.
bool cVRAMHeap::evictCheapestBlock(int size, int owner, int otherOwner, int drawPosition)
{
    int i = mUsed[floorLog2InPlace(size) - kMinSizeLog].mSNext;
    int cheapest = -1;
    int lowestCost = 0x7FFFFFFF;
    for (; i >= 0; i = mBlocks[i].mSNext) {
        tVRAMBlock* block = &mBlocks[i];
        int blockSize = block->mBlockSize;
        if (blockSize < size) {
            continue;
        }
        if ((block->mBlockAddr >> 1) & 1) {     // VRB_LOCKED
            continue;
        }
        int texture = block->mOwner;
        if (texture == owner || texture == otherOwner) {
            continue;
        }
        tTextureUse* use = &cPS2DeferManager::textureUseTable[texture];
        int cost = drawPosition < use->mLastUse ? blockSize * use->mCount : 0;
        if (cost < lowestCost) {
            lowestCost = cost;
            cheapest = i;
        }
    }
    if (cheapest < 0) {
        return false;
    }
    freeBlock(cheapest);
    return true;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", evictCheapestRun__9cVRAMHeapiiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Frees neighbours that hold the size together, as cheaply as it can: a window goes over the blocks by address, from
// Start to End, over none that is locked or kept. (EA's names.)
void cVRAMHeap::evictCheapestRun(int size, int owner, int otherOwner, int drawPosition)
{
    int freeList[kMaxVRAMBlocks];
    int cheapest = -1;
    int lowestCost = 0x7FFFFFFF;
    int flags;
    int Start = mAddress.mNext;
    tVRAMBlock* StartPtr = &mBlocks[Start];
    if (Start >= 0 && ((flags = StartPtr->mBlockAddr) & tVRAMBlock::VRB_USED)) {
        do {
            if (((flags >> 1) & 1) == 0 && StartPtr->mOwner != owner && StartPtr->mOwner != otherOwner) {
                break;
            }
            Start = StartPtr->mNext;
            StartPtr = &mBlocks[Start];
        } while (Start >= 0 && ((flags = StartPtr->mBlockAddr) & tVRAMBlock::VRB_USED));
    }
    int End = Start;
    tVRAMBlock* EndPtr = StartPtr;
    int runSize = 0;
    int cost = 0;
    while (End >= 0 && lowestCost > 0) {
        if (runSize >= size) {
            if (cost < lowestCost) {
                lowestCost = cost;
                cheapest = Start;
            }
            tTextureUse* use = &cPS2DeferManager::textureUseTable[StartPtr->mOwner];
            runSize -= StartPtr->mBlockSize;
            if ((StartPtr->mBlockAddr & tVRAMBlock::VRB_USED) && drawPosition < use->mLastUse) {
                cost -= StartPtr->mBlockSize * use->mCount;
            }
            Start = StartPtr->mNext;
            StartPtr = &mBlocks[Start];
        } else {
            if ((EndPtr->mBlockAddr & tVRAMBlock::VRB_USED) &&
                (((EndPtr->mBlockAddr >> 1) & 1) || EndPtr->mOwner == owner || EndPtr->mOwner == otherOwner)) {
                Start = EndPtr->mNext;
                StartPtr = &mBlocks[Start];
                if (Start >= 0 && ((flags = StartPtr->mBlockAddr) & tVRAMBlock::VRB_USED)) {
                    do {
                        if (((flags >> 1) & 1) == 0 && StartPtr->mOwner != owner && StartPtr->mOwner != otherOwner) {
                            break;
                        }
                        Start = StartPtr->mNext;
                        StartPtr = &mBlocks[Start];
                    } while (Start >= 0 && ((flags = StartPtr->mBlockAddr) & tVRAMBlock::VRB_USED));
                }
                End = Start;
                EndPtr = StartPtr;
                runSize = 0;
                cost = 0;
            } else {
                tTextureUse* use = &cPS2DeferManager::textureUseTable[EndPtr->mOwner];
                runSize += EndPtr->mBlockSize;
                if ((EndPtr->mBlockAddr & tVRAMBlock::VRB_USED) && drawPosition < use->mLastUse) {
                    cost += EndPtr->mBlockSize * use->mCount;
                }
                End = EndPtr->mNext;
                EndPtr = &mBlocks[End];
            }
        }
    }
    if (runSize >= size && cost < lowestCost) {
        lowestCost = cost;
        cheapest = Start;
    }
    int numToFree = 0;
    int i = cheapest;
    for (int freed = 0; freed < size;) {
        if (mBlocks[i].mBlockAddr & tVRAMBlock::VRB_USED) {
            freeList[numToFree++] = i;
        }
        freed += mBlocks[i].mBlockSize;
        i = mBlocks[i].mNext;
    }
    for (int k = 0; k < numToFree; k++) {
        freeBlock(freeList[k]);
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", allocBlock__9cVRAMHeapiiiii);
#ifdef SKIP_ASM
int cVRAMHeap::allocBlock(int size, int owner, int otherOwner, int drawPosition, int wholePages)
{
    if (wholePages) {
        size += -size & 0x1FFF;
    }
    if (size < 0x100) {
        size = 0x100;
    }
    for (;;) {
        int idx = findFreeBlock(size);
        if (idx >= 0) {
            allocFromBlock(idx, size);
            mBlocks[idx].mOwner = owner;
            return idx;
        }
        if (!evictCheapestBlock(size, owner, otherOwner, drawPosition)) {
            evictCheapestRun(size, owner, otherOwner, drawPosition);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", findOwnerBlock__9cVRAMHeapi);
#ifdef SKIP_ASM
int cVRAMHeap::findOwnerBlock(int owner)
{
    int i = mAddress.mNext;
    while (i >= 0) {
        if ((mBlocks[i].mBlockAddr & tVRAMBlock::VRB_USED) && mBlocks[i].mOwner == owner) {
            return i;
        }
        i = mBlocks[i].mNext;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", freeTextureBlocks__9cVRAMHeapi);
#ifdef SKIP_ASM
void cVRAMHeap::freeTextureBlocks(int texture)
{
    tTexInfo* tex = mTextures[texture].pTexInfo;
    if (tex->mTexBlock >= 0) {
        freeBlock(tex->mTexBlock);
    }
    if (tex->mCLUTBlock >= 0) {
        freeBlock(tex->mCLUTBlock);
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", rearrangeMipLevels__11cTextureManP8tTexInfo);
#ifdef SKIP_ASM
extern "C" void tex_rearrange8BitTexture(cTextureMan* self, int w, int h, void* buf, char* src);

// So that an 8-bit texture can be sent as one of 32 bits, which is faster.
void cTextureMan::rearrangeMipLevels(tTexInfo* tex)
{
    int level = 0;
    char* copy = new ("TempTex", TexMemType ^ 0x100, 0) char[tex->mSize];
    int widthLog = (tex->mTEX0 >> 26) & 0xF;
    int heightLog = (tex->mTEX0 >> 30) & 0xF;
    int bpp = tex->mBPP;
    int width = 1 << widthLog;
    int height = 1 << heightLog;
    char* texels = (char*)tex->mpTexels;
    while (level <= tex->mNumMips) {
        level++;
        int bytes = width * height * bpp / 8;
        if (bytes <= 0xFF) {
            bytes = 0x100;
        }
        MEM_copy(copy, texels, bytes);
        tex_rearrange8BitTexture(this, width, height, copy, texels);
        texels += bytes;
        width >>= 1;
        height >>= 1;
    }
    if (copy != 0) {
        cMemMan_free(copy);
    }
    tex->mFormat = GM_TEXEL_INDEX8S;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", SetTextureMemType__11cTextureMani);
#ifdef SKIP_ASM
void cTextureMan::SetTextureMemType(int val)
{
    TexMemType = val;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", init__11cTextureMan);
#ifdef SKIP_ASM
static inline void fillBoundTextures(int* textures, int value)
{
    for (int i = 1; i >= 0; i--) {
        textures[i] = value;
    }
}

// What the GS's registers hold is not known.
inline void cTextureMan::forgetBoundTextures()
{
    fillBoundTextures(mBoundTex, kNoTexID);
    mCLUTTex = kNoTexID;
}

void cTextureMan::init()
{
    TexMemType = 0;
    InitTexInfo();
    forgetBoundTextures();
    mMainHeap.init(0, 0x400000, m_pTexInfo);
    mTempHeap.init(0, 0x1000, m_pTexInfo);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", freeAllHeapBlocks__11cTextureMan);
#ifdef SKIP_ASM
void cTextureMan::freeAllHeapBlocks()
{
    mTempHeap.freeAllBlocks();
    mMainHeap.freeAllBlocks();
    forgetBoundTextures();
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", InitTexInfo__11cTextureMan);
#ifdef SKIP_ASM
void cTextureMan::InitTexInfo()
{
    m_iNumBindTextures = 0;
    m_iNumNonBindTextures = 0;
    MEM_fill(m_pTexInfo, 0, sizeof(m_pTexInfo));
    m_pNonBindFreeTexInfo = &m_pTexInfo[kMaxVirtualBindTextures];
    for (int i = 0; i < kMaxTextures - kMaxVirtualBindTextures - 1; i++) {
        m_pNonBindFreeTexInfo[i].pNextFree = &m_pNonBindFreeTexInfo[i + 1];
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", NewNonBindTexID__11cTextureMan);
#ifdef SKIP_ASM
int cTextureMan::NewNonBindTexID()
{
    cLinkTexInfo* first = m_pNonBindFreeTexInfo;
    int texid = first - m_pTexInfo;
    m_pNonBindFreeTexInfo = first->pNextFree;
    m_iNumNonBindTextures++;
    cLinkTexInfo* infos = m_pTexInfo;
    cLinkTexInfo* info = infos + texid;
    info->pTexInfo = (tTexInfo*)cMemMan_alloc(sizeof(tTexInfo), "NBTexInfo", 0x21000000, 0);
    return texid;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", DeleteNonBindTexID__11cTextureMani);
#ifdef SKIP_ASM
void cTextureMan::DeleteNonBindTexID(int texid)
{
    operator_delete((int*)m_pTexInfo[texid].pTexInfo);
    m_pTexInfo[texid].pNextFree = m_pNonBindFreeTexInfo;
    m_pNonBindFreeTexInfo = &m_pTexInfo[texid];
    m_iNumNonBindTextures--;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", PurgeNonBindTexIDs__11cTextureMan);
#ifdef SKIP_ASM
void cTextureMan::PurgeNonBindTexIDs()
{
    for (int i = 0; i < kMaxTextures - kMaxVirtualBindTextures; i++) {      // what is left of a check
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", NewBindTexID__11cTextureMani);
#ifdef SKIP_ASM
void cTextureMan::NewBindTexID(int texid)
{
    cLinkTexInfo* infos = m_pTexInfo;
    cLinkTexInfo* info = infos + texid;
    info->pTexInfo = (tTexInfo*)cMemMan_alloc(sizeof(tTexInfo), "BTexInfo", 0x21000000, 0);
    m_iNumBindTextures++;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", DeleteBindTexID__11cTextureMani);
#ifdef SKIP_ASM
void cTextureMan::DeleteBindTexID(int texid)
{
    operator_delete((int*)m_pTexInfo[texid].pTexInfo);
    m_pTexInfo[texid].pTexInfo = 0;
    m_iNumBindTextures--;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", PurgeBindTexIDs__11cTextureMan);
#ifdef SKIP_ASM
void cTextureMan::PurgeBindTexIDs()
{
    for (int i = 0; i < kMaxVirtualBindTextures; i++) {
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", initTempHeap__11cTextureManii);
#ifdef SKIP_ASM
void cTextureMan::initTempHeap(int start, int size)
{
    mTempHeap.init(start, size, m_pTexInfo);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", purgeAll__11cTextureMan);
#ifdef SKIP_ASM
void cTextureMan::purgeAll()
{
    PurgeNonBindTexIDs();
    PurgeBindTexIDs();
    mMainHeap.freeUnlockedBlocks();
    mTempHeap.freeUnlockedBlocks();
    forgetBoundTextures();
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", func_003673D0__FPv);
#ifdef SKIP_ASM
void cTextureMan::func_003673D0()
{
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", allocLockedPages__11cTextureMani);
#ifdef SKIP_ASM
// The number of the first 8 KB page.
int cTextureMan::allocLockedPages(int size)
{
    int idx = mMainHeap.allocBlock(size, -1, -1, -1, 1);
    tVRAMBlock& block = mMainHeap.mBlocks[idx];
    block.mBlockAddr |= tVRAMBlock::VRB_LOCKED | tVRAMBlock::VRB_PERMANENT;
    block.mOwner = tVRAMBlock::kNoOwner;
    return block.mBlockAddr >> 13;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", AddTexture__11cTextureManPCvPCciiiiiT1iii);
#ifdef SKIP_ASM
static inline int bitsPerPixel(int psm)
{
    switch (psm) {
    case kGS_PSMCT32:
    case kGS_PSMCT24:
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        return 32;
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        return 16;
    case kGS_PSMT8:
    case kGS_PSMT8H:
        return 8;
    case kGS_PSMT4:
    case kGS_PSMT4HL:
    case kGS_PSMT4HH:
        return 4;
    }
    return 0;
}

static inline int larger(int a, int b) { return a < b ? b : a; }

// The bytes a picture takes in the GS's memory, which works in pages: 8 KB, of a size that goes by the format.
static inline int vramBytes(int width, int height, int bpp)
{
    int pageWidth, pageHeight;
    switch (bpp) {
    case 4:
        pageWidth = 128;
        pageHeight = 128;
        break;
    case 8:
        pageWidth = 128;
        pageHeight = 64;
        break;
    case 15:
    case 16:
        pageWidth = 64;
        pageHeight = 64;
        break;
    case 32:
    default:
        pageWidth = 64;
        pageHeight = 32;
        break;
    }
    int bytes = larger(width, pageWidth) * larger(height, pageHeight) * bpp / 8;
    return bytes + (-bytes & 0xFF);
}

// A palette's formats: none, 32 bits or 16 a colour.
static inline int clutEntryBytes(int clutFormat)
{
    switch (clutFormat) {
    case 0:
        return 0;
    case 1:
        return 4;
    case 2:
        return 2;
    }
    return 0;
}

static inline int clutPSM(int clutFormat)
{
    switch (clutFormat) {
    case 0:
        return kGS_PSMCT32;
    case 1:
        return kGS_PSMCT32;
    case 2:
        return kGS_PSMCT16;
    }
    return kGS_PSMCT32;
}

static inline int floorLog2OfUnsigned(unsigned int x)
{
#if EE_INLINE_ASM
    long r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "r"((unsigned long)x));
    return r;
#else
    return floorLog2(x);
#endif /* EE_INLINE_ASM */
}

int cTextureMan::AddTexture(const void* pixelData, const char* texName, int texWidth, int texHeight, int mipCount,
                            int texelFormat, int clutFormat, const void* clutData, int vramMode, int ownsData,
                            int bindId)
{
    const char* name = texName;
    unsigned int width = texWidth;
    unsigned int height = texHeight;
    int numMips = mipCount;
    int format = texelFormat;
    int paletteFormat = clutFormat;
    const void* palette = clutData;
    int id;
    if (bindId < 0) {
        id = NewNonBindTexID();
    } else {
        NewBindTexID(bindId);
        id = bindId;
    }
    tTexInfo* tex = m_pTexInfo[id].pTexInfo;
    strncpy(tex->mName, name, 8);
    tex->mMemAlloc = ownsData;
    tex->mFormat = format;
    tex->mTexAddr = tTexInfo::kNoVRAM;
    tex->mTexBlock = tTexInfo::kNoVRAM;
    tex->mCLUTAddr = tTexInfo::kNoVRAM;
    tex->mNumMips = numMips;
    tex->mCLUTBlock = tTexInfo::kNoVRAM;
    int psm;
    switch (format) {
    case GM_TEXEL_RGB888:
        psm = kGS_PSMCT24;
        break;
    case GM_TEXEL_ARGB1555:
        psm = kGS_PSMCT16;
        break;
    case GM_TEXEL_INDEX8:
    case GM_TEXEL_INDEX8S:
        psm = kGS_PSMT8;
        break;
    case GM_TEXEL_INDEX4:
    case GM_TEXEL_INDEX4S:
        psm = kGS_PSMT4;
        break;
    case GM_TEXEL_ARGB8888:
    default:
        psm = kGS_PSMCT32;
        break;
    }
    int bpp = bitsPerPixel(psm);
    tex->mBPP = bpp;
    if (bpp <= 0) return kNoTexID;

    if (pixelData != 0) {
        int size = 0;
        int vramSize = 0;
        for (int level = 0; level <= numMips; level++) {
            int levelWidth = width >> level;
            int levelHeight = height >> level;
            int bytes = levelWidth * levelHeight * bpp / 8;
            if (bytes < 0x100) bytes = 0x100;
            size += bytes;
            vramSize += vramBytes(levelWidth, levelHeight, bpp);
        }
        tex->mVRAMSize = vramSize;
        tex->mSize = size;
        if (tex->mMemAlloc != 0) {
            void* copy = operator_new(size, name, TexMemType | 0x05000000, 0);
            tex->mpTexels = copy;
            MEM_copy(copy, pixelData, size);
        } else {
            tex->mpTexels = (void*)pixelData;
        }
    } else {
        tex->mpTexels = 0;
        tex->mSize = 0;
        tex->mVRAMSize = vramBytes(width, height, bpp);
    }

    int entryBytes;
    if (palette != 0 && (entryBytes = clutEntryBytes(paletteFormat)) != 0) {
        int numEntries = IS_INDEX4(tex->mFormat) ? 16 : 256;
        if (tex->mMemAlloc != 0) {
            void* copy = operator_new(0x400, name, TexMemType | 0x05000000, 0);
            tex->mCLUTData = copy;
            MEM_copy(copy, palette, numEntries * entryBytes);
        } else {
            tex->mCLUTData = (void*)palette;
        }
    } else {
        tex->mCLUTData = 0;
    }

    int lcm = 0;                // the level goes by the distance
    int lodL = 0;
    int lodK = -185;
    int mmin = 5;               // smooth, between two levels
    if (numMips == 0) {
        lcm = 1;
        lodL = numMips;
        lodK = 0;
        mmin = 1;
    }
    ulong* tex0 = &tex->mTEX0;
    int widthLog = floorLog2OfUnsigned(width - 1);
    int heightLog = floorLog2OfUnsigned(height - 1);
    int cpsm = clutPSM(paletteFormat);
    // The addresses, 0 here, are not known yet.
    *tex0 = GS_SET_TEX0(0, (width + 63) >> 6, psm, widthLog + 1, heightLog + 1, 1, kGS_MODULATE, 0, cpsm, 0, 0,
                        bpp <= 8);
    tex->mTEX1 = GS_SET_TEX1(lcm, (unsigned int)numMips, 1, mmin, lodL, lodK);
    if (numMips != 0) {
        tex->mMIPTBP1 = ((ulong)((width + 0x7F) >> 7) << 14) | ((ulong)((width + 0xFF) >> 8) << 34)
            | ((ulong)((width + 0x1FF) >> 9) << 54);
        tex->mMIPTBP2 = ((ulong)((width + 0x3FF) >> 10) << 14) | ((ulong)((width + 0x7FF) >> 11) << 34)
            | ((ulong)((width + 0xFFF) >> 12) << 54);
    }

    if (vramMode == GM_TEXTYPE_LOCKED) {
        int idx = mMainHeap.allocBlock(tex->mVRAMSize, id, -1, -1, 1);
        tVRAMBlock* block = &mMainHeap.mBlocks[idx];
        int blockAddr = block->mBlockAddr |= tVRAMBlock::VRB_LOCKED;
        tex->mTexBlock = idx;
        tex->mTexAddr = blockAddr >> 8;
    } else if (vramMode == GM_TEXTYPE_WINDOW) {
        int idx = mMainHeap.allocBlock(tex->mVRAMSize + 0x2000, id, -1, -1, 1);
        tVRAMBlock* block = &mMainHeap.mBlocks[idx];
        int blockAddr = block->mBlockAddr |= tVRAMBlock::VRB_LOCKED | tVRAMBlock::VRB_PERMANENT;
        tex->mTexBlock = idx;
        int vramAddr = blockAddr >> 8;
        tex->mTexAddr = vramAddr + (-vramAddr & 0x1F);      // it is drawn to: at the start of a page
    }

    // 8-bit textures go into the temporary heap; those it has no room for go as 32-bit ones.
    if (tex->mMemAlloc != 0) {
        if (tex->mFormat == GM_TEXEL_INDEX8) {
            if (mTempHeap.mHeapSize < tex->mVRAMSize && vramMode == GM_TEXTYPE_DYNAMIC)
                rearrangeMipLevels(tex);
            else
                tex->mTEX0 = (tex->mTEX0 & ~((ulong)0x3F << 20)) | ((ulong)kGS_PSMT8H << 20);
        }
    } else if (tex->mFormat == GM_TEXEL_INDEX8) {
        tex->mTEX0 = (tex->mTEX0 & ~((ulong)0x3F << 20)) | ((ulong)kGS_PSMT8H << 20);
    }
    return id;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", unlockTexture__11cTextureMani);
#ifdef SKIP_ASM
void cTextureMan::unlockTexture(int texid)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    if (tex->mTexAddr != tTexInfo::kNoVRAM) {
        tVRAMBlock* block = &heapOf(tex).mBlocks[tex->mTexBlock];
        block->mBlockAddr &= ~tVRAMBlock::VRB_LOCKED;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", RemoveTexture__11cTextureMani);
#ifdef SKIP_ASM
void cTextureMan::RemoveTexture(int texid)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    if (tex->mTexAddr != tTexInfo::kNoVRAM) {
        heapOf(tex).freeBlock(tex->mTexBlock);
    }
    if (tex->mCLUTAddr != tTexInfo::kNoVRAM) {
        mMainHeap.freeBlock(tex->mCLUTBlock);
    }
    if (tex->mMemAlloc != 0) {
        if (tex->mpTexels != 0) {
            cMemMan_free(tex->mpTexels);
        }
        if (tex->mCLUTData != 0) {
            cMemMan_free(tex->mCLUTData);
        }
    }
    if (texid < kMaxVirtualBindTextures) {
        DeleteBindTexID(texid);
    } else {
        DeleteNonBindTexID(texid);
    }
    forgetBoundTextures();
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", AddLockedFrameTexture__11cTextureManiii);
#ifdef SKIP_ASM
int cTextureMan::AddLockedFrameTexture(int width, int height, int format)
{
    return AddTexture(0, "LockTex", width, height, 0, format, 0, 0, GM_TEXTYPE_WINDOW, 0, -1);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", SetNewTextureData__11cTextureManiPviiiiiT2i);
#ifdef SKIP_ASM
void cTextureMan::SetNewTextureData(int texid, void* data, int width, int height, int mipCount, int texelFormat,
                                    int clutFormat, void* clut, int copy)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    if (copy != 0) {
        if (data != 0) {
            MEM_copy(tex->mpTexels, data, tex->mSize);
        }
        if (clut != 0) {
            MEM_copy(tex->mCLUTData, clut, 4 << tex->mBPP);
        }
    }
    dropVramCopy(texid);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", LockFrameToTexture__11cTextureManiPPUl);
#ifdef SKIP_ASM
// From here on the GS draws into the texture.
void cTextureMan::LockFrameToTexture(int texid, ulong** pp)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    ulong* packet = *pp;
    packet[0] = DMA_TAG(kDMATag_CNT, 5);
    packet[1] = 0;
    packet[2] = VIF_PAIR(VIF_CODE(kVIF_NOP, 0, 0), VIF_CODE(kVIF_FLUSH, 0, 0));
    packet[3] = VIF_PAIR(VIF_CODE(kVIF_NOP, 0, 0), VIF_DIRECT(4));
    packet[4] = GIF_TAG(3, 1, 0, 0, kGIF_PACKED, 1);
    packet[5] = kGIF_AD;
    packet[6] = GS_FRAME(tex->mTexAddr >> 5, (1 << tex->mTEX0Bits.TW) >> 6, (int)tex->mTEX0Bits.PSM, 0);
    packet[7] = kGS_FRAME_1;
    packet[8] = ((ulong)((1 << tex->mTEX0Bits.TW) - 1) << 16) | ((ulong)((1 << tex->mTEX0Bits.TH) - 1) << 48);
    packet[9] = kGS_SCISSOR_1;
    packet[10] = GS_XYOFFSET_CENTRED(1 << tex->mTEX0Bits.TW, 1 << tex->mTEX0Bits.TH);
    packet[11] = kGS_XYOFFSET_1;
    packet += 12;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", ShadowClearLockTexture__11cTextureManiRC5tARGBPPUl);
#ifdef SKIP_ASM
// Fills the texture that is drawn into, and leaves the drawing all of it but its edge.
void cTextureMan::ShadowClearLockTexture(int texid, const tARGB& color, ulong** pp)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    ulong* packet = *pp;
    union {
        float f;
        int bits;
    } q;
    q.f = 1.0f;
    packet[0] = DMA_TAG(kDMATag_CNT, 6);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(VIF_CODE(kVIF_NOP, 0, 0), VIF_DIRECT(5));
    packet[4] = GIF_TAG(1, 0, 0, 0, kGIF_REGLIST, 4);
    packet[5] = kGIF_PRIM | (kGIF_RGBAQ << 4) | (kGIF_XYZ2 << 8) | (kGIF_XYZ2 << 12);
    packet[6] = kGSPrim_Sprite | (1 << 3) | (1 << 8);
    packet[7] = GS_RGBAQ((int)(color.R * 128.0f), (int)(color.G * 128.0f), (int)(color.B * 128.0f),
                         (int)(color.A * 128.0f), q.bits);
    packet[8] = GS_XYZ((0x800 - ((1 << tex->mTEX0Bits.TW) >> 1)) << 4, (0x800 - ((1 << tex->mTEX0Bits.TH) >> 1)) << 4,
                       1);
    packet[9] = GS_XYZ((((1 << tex->mTEX0Bits.TW) >> 1) + 0x801) << 4, (((1 << tex->mTEX0Bits.TH) >> 1) + 0x801) << 4,
                       1);
    packet[10] = GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1);
    packet[11] = kGIF_AD;
    ulong bottom = ((ulong)((1 << tex->mTEX0Bits.TH) - 2) << 48) | (((ulong)1 << 32) | 1);
    packet[12] = ((ulong)((1 << tex->mTEX0Bits.TW) - 2) << 16) | bottom;
    packet[13] = kGS_SCISSOR_1;
    packet += 14;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", appendFixedPacketRef__11cTextureManPPUl);
#ifdef SKIP_ASM
void cTextureMan::appendFixedPacketRef(ulong** pp)
{
    (*pp)[0] = DMA_REF(34, fixedPacket);
    (*pp)[1] = 0;
    *pp += 2;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", buildPixelUpload__11cTextureManiPPUlT2);
#ifdef SKIP_ASM
template <class T> static inline T Max(T a, T b) { return a >= b ? a : b; }

// From peak3project's fork (github.com/peak3project/ssx3).
// Sends a texture's texels, level by level. A 4-bit or 8-bit one that was rearranged goes as a smaller one of 32 bits.
void cTextureMan::buildPixelUpload(int texid, ulong** dma, ulong** gif)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    int format = tex->mFormat;
    ulong* dmaPacket = *dma;
    int sentWidth = tex->Width();
    int sentHeight = tex->Height();
    int psm = (int)((tex->mTEX0 >> 20) & 0x3F);
    ulong* packet = *gif;
    int texels = (int)tex->mpTexels;
    int vramAddr = tex->mTexAddr;
    int addrShift = 8;
    if (format == GM_TEXEL_INDEX8S) {
        psm = kGS_PSMCT32;
        sentWidth >>= 1;
        sentHeight >>= 1;
    } else if (format == GM_TEXEL_INDEX8) {
        psm = kGS_PSMT8H;
        addrShift = 6;
    } else if (format == GM_TEXEL_INDEX4S) {
        psm = kGS_PSMCT32;
        if (sentWidth == sentHeight) {
            sentWidth >>= 1;
            sentHeight >>= 2;
        } else {
            sentWidth >>= 2;
            sentHeight >>= 1;
        }
    }
    for (int i = 0; i <= tex->mNumMips; i++) {
        int width = tex->Width() >> i;
        int height = tex->Height() >> i;
        int size = Max(width * height * tex->BPP() / 8, 256);
        int bpp = tex->BPP();
        int pageWidth, pageHeight;
        switch (bpp) {
        case 4:
            pageWidth = 128;
            pageHeight = 128;
            break;
        case 8:
            pageWidth = 128;
            pageHeight = 64;
            break;
        case 15:
        case 16:
            pageWidth = 64;
            pageHeight = 64;
            break;
        case 32:
        default:
            pageWidth = 64;
            pageHeight = 32;
            break;
        }
        int vramSize = Max(width, pageWidth) * Max(height, pageHeight) * bpp / 8;
        vramSize += -vramSize & 0xFF;
        *(quadword*)packet = DMA_TAG(kDMATag_CNT, 6);
        packet[2] = GIF_TAG(4, 0, 0, 0, kGIF_PACKED, 1);
        packet[3] = kGIF_AD;
        packet[4] = ((ulong)vramAddr << 32) | ((ulong)((sentWidth + 63) >> 6) << 48) | ((ulong)psm << 56);
        packet[5] = kGS_BITBLTBUF;
        packet[6] = 0;
        packet[7] = kGS_TRXPOS;
        packet[8] = sentWidth | ((ulong)sentHeight << 32);
        packet[9] = kGS_TRXREG;
        packet[10] = 0;             // into the GS
        packet[11] = kGS_TRXDIR;
        int loops = size >> 4;
        if (loops < 1) loops = 1;
        packet[12] = GIF_TAG(loops, 0, 0, 0, kGIF_IMAGE, 0);
        packet[13] = 0;
        int quadwords = size >> 4;
        if (quadwords < 1) quadwords = 1;
        packet[14] = quadwords | DMA_TAG(kDMATag_REF, 0) | ((ulong)texels << 32);
        packet[15] = 0;
        packet[16] = DMA_TAG(kDMATag_CNT, 2);
        packet[17] = 0;
        packet[18] = i == tex->mNumMips ? GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1) : GIF_TAG(1, 0, 0, 0, kGIF_PACKED, 1);
        packet[19] = kGIF_AD;
        packet[20] = 0;
        packet[21] = kGS_TEXFLUSH;
        texels += size;
        vramAddr += vramSize >> addrShift;
        sentWidth >>= 1;
        sentHeight >>= 1;
        packet += 22;
    }
    appendFixedPacketRef(&dmaPacket);
    *dma = dmaPacket;
    *gif = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", buildClutUpload__11cTextureManiPPUlT2);
#ifdef SKIP_ASM
void cTextureMan::buildClutUpload(int texid, ulong** dma, ulong** gif)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    ulong* packet = *gif;
    ulong* dmaPacket = *dma;
    int width;
    int height;
    int quadwords;
    if (IS_INDEX4(tex->mFormat)) {
        width = 8;
        height = 2;
        quadwords = 0x10;
    } else {
        width = 16;
        height = 16;
        quadwords = 0x40;
    }
    packet[0] = DMA_TAG(kDMATag_CNT, 6);
    packet[1] = 0;
    packet[2] = GIF_TAG(4, 0, 0, 0, kGIF_PACKED, 1);
    packet[3] = kGIF_AD;
    packet[4] = ((ulong)tex->mCLUTAddr << 32) | ((ulong)1 << 48);
    packet[5] = kGS_BITBLTBUF;
    packet[6] = 0;
    packet[7] = kGS_TRXPOS;
    packet[8] = width | ((ulong)height << 32);
    packet[9] = kGS_TRXREG;
    packet[10] = 0;                 // into the GS
    packet[11] = kGS_TRXDIR;
    packet[12] = GIF_TAG(quadwords, 0, 0, 0, kGIF_IMAGE, 0);
    packet[13] = 0;
    packet[14] = DMA_REF(quadwords, tex->mCLUTData);
    packet[15] = 0;
    packet[16] = DMA_TAG(kDMATag_CNT, 2);
    packet[17] = 0;
    packet[18] = GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1);
    packet[19] = kGIF_AD;
    packet[20] = 0;
    packet[21] = kGS_TEXFLUSH;
    appendFixedPacketRef(&dmaPacket);
    packet += 22;
    *dma = dmaPacket;
    *gif = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", ensureContextTextures__11cTextureManiiiPPUlT4);
#ifdef SKIP_ASM
// Uploads what is not in the GS's memory, and sets the GS's two contexts to draw with the textures; -1 for none.
void cTextureMan::ensureContextTextures(int context1Tex, int context2Tex, int drawPosition, ulong** pp, ulong** gifOut)
{
    ulong* packet = *pp;
    tTexInfo* textures[2];
    if (context1Tex < 0 && context2Tex < 0)
        return;
    textures[0] = context1Tex >= 0 ? m_pTexInfo[context1Tex].pTexInfo : 0;
    textures[1] = context2Tex >= 0 ? m_pTexInfo[context2Tex].pTexInfo : 0;
    int sent = 0;
    ulong* gifPacket = 0;
    for (int context = 0; context < 2; context++) {
        int texid = context2Tex;
        if (context == 0) texid = context1Tex;
        if (texid < 0) continue;
        int otherTexid = context1Tex;
        if (context == 0) otherTexid = context2Tex;
        tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
        cVRAMHeap* heap;
        int addrShift;
        if (tex->mFormat == GM_TEXEL_INDEX8) {
            heap = &mTempHeap;
            addrShift = 2;
        } else {
            heap = &mMainHeap;
            addrShift = 0;
        }
        if (tex->mTexAddr < 0) {
            mBoundTex[context] = kNoTexID;
            int idx = heap->allocBlock(tex->mVRAMSize, texid, otherTexid, drawPosition, 1);
            tVRAMBlock* block = &heap->mBlocks[idx];
            int blockAddr = block->mBlockAddr;
            tex->mTexBlock = idx;
            tex->mTexAddr = (blockAddr >> 8) << addrShift;
            if (gifPacket == 0)
                gifPacket = SPRMan->claimBuffer(*gifOut, -1, 0);
            buildPixelUpload(texid, &packet, &gifPacket);
            sent = 1;
        }
        if (tex->mCLUTData != 0 && tex->mCLUTAddr < 0) {
            mCLUTTex = kNoTexID;
            int idx = mMainHeap.allocBlock(IS_INDEX4(tex->mFormat) ? 0x100 : 0x400, texid, otherTexid, drawPosition, 0);
            tVRAMBlock* block = &mMainHeap.mBlocks[idx];
            int blockAddr = block->mBlockAddr |= tVRAMBlock::VRB_CLUT;
            tex->mCLUTBlock = idx;
            tex->mCLUTAddr = blockAddr >> 8;
            if (gifPacket == 0)
                gifPacket = SPRMan->claimBuffer(*gifOut, -1, 0);
            buildClutUpload(texid, &packet, &gifPacket);
            sent = 1;
        }
    }
    if (gifPacket != 0)
        *gifOut = SPRMan->flushBufferTo(gifPacket, 4);
    if (!sent) {
        packet[0] = DMA_TAG(kDMATag_CNT, 1);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(VIF_CODE(kVIF_NOP, 0, 0), VIF_CODE(kVIF_FLUSH, 0, 0));
        packet += 4;
    }
    if (context1Tex >= 0)
        selectContextTexture(context1Tex, 0, &packet);
    if (context2Tex >= 0)
        selectContextTexture(context2Tex, 1, &packet);
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", selectContextTexture__11cTextureManiiPPUl);
#ifdef SKIP_ASM
// The room of a level, in the blocks of 256 bytes that the GS's addresses count.
static inline int levelBlocks(tTexInfo* tex, int level, int addrShift)
{
    return vramBytes(tex->Width() >> level, tex->Height() >> level, tex->mBPP) >> addrShift;
}

void cTextureMan::selectContextTexture(int texid, int context, ulong** dma)
{
    ulong* packet = *dma;
    if (mBoundTex[context] != texid) {
        mBoundTex[context] = texid;
        tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
        int regTEX0, regTEX1, regMIPTBP1, regMIPTBP2;
        if (context == 0) {
            regTEX0 = kGS_TEX0_1;
            regTEX1 = kGS_TEX1_1;
            regMIPTBP1 = kGS_MIPTBP1_1;
            regMIPTBP2 = kGS_MIPTBP2_1;
        } else {
            regTEX0 = kGS_TEX0_2;
            regTEX1 = kGS_TEX1_2;
            regMIPTBP1 = kGS_MIPTBP1_2;
            regMIPTBP2 = kGS_MIPTBP2_2;
        }
        int addrShift = tex->mFormat == GM_TEXEL_INDEX8 ? 6 : 8;
        int numRegisters;
        if (tex->mNumMips >= 4) {
            numRegisters = 4;
        } else {
            numRegisters = 2;
            if (tex->mNumMips >= 1)
                numRegisters = 3;
        }
        packet[0] = DMA_TAG(kDMATag_CNT, numRegisters + 2);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(VIF_CODE(kVIF_NOP, 0, 0), VIF_DIRECT(numRegisters + 1));
        packet[4] = GIF_TAG(numRegisters, 1, 0, 0, kGIF_PACKED, 1);
        packet[5] = kGIF_AD;
        packet += 6;
        if (tex->mNumMips > 0) {
            int addr1 = tex->mTexAddr + levelBlocks(tex, 0, addrShift);
            int addr2 = addr1 + levelBlocks(tex, 1, addrShift);
            int addr3 = addr2 + levelBlocks(tex, 2, addrShift);
            packet[0] = tex->mMIPTBP1 | ((ulong)addr1 | ((ulong)addr2 << 20) | ((ulong)addr3 << 40));
            packet[1] = regMIPTBP1;
            packet += 2;
            if (tex->mNumMips >= 4) {
                int addr4 = addr3 + levelBlocks(tex, 3, addrShift);
                int addr5 = addr4 + levelBlocks(tex, 4, addrShift);
                int addr6 = addr5 + levelBlocks(tex, 5, addrShift);
                packet[0] = tex->mMIPTBP2 | ((ulong)addr4 | ((ulong)addr5 << 20) | ((ulong)addr6 << 40));
                packet[1] = regMIPTBP2;
                packet += 2;
            }
        }
        packet[0] = tex->mTEX1;
        packet[1] = regTEX1;
        int clutAddr = tex->mCLUTAddr;
        int clutBlock = 0;
        if (clutAddr >= 0) {
            mCLUTTex = texid;
            clutBlock = clutAddr;
        }
        packet[2] = tex->mTEX0 | ((ulong)tex->mTexAddr | ((ulong)clutBlock << 37));
        packet[3] = regTEX0;
        packet += 4;
    } else if (mCLUTTex != texid) {
        tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
        if (tex->mCLUTAddr >= 0) {
            mCLUTTex = texid;
            packet[0] = DMA_TAG(kDMATag_CNT, 3);
            packet[1] = 0;
            packet[2] = 0;
            packet[3] = VIF_PAIR(VIF_CODE(kVIF_NOP, 0, 0), VIF_DIRECT(2));
            packet[4] = GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1);
            packet[5] = kGIF_AD;
            packet[6] = tex->mTEX0 | ((ulong)tex->mCLUTAddr << 37);
            packet[7] = context == 0 ? kGS_TEX2_1 : kGS_TEX2_2;
            packet += 8;
        }
    }
    *dma = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", dropVramCopy__11cTextureMani);
#ifdef SKIP_ASM
void cTextureMan::dropVramCopy(int texid)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    if (tex->mTexAddr != tTexInfo::kNoVRAM) {
        if (tex->mFormat != GM_TEXEL_INDEX8) {
            mMainHeap.freeTextureBlocks(texid);
        } else {
            mTempHeap.freeTextureBlocks(texid);
        }
    }
    forgetBoundTextures();
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", setTextureFilter__11cTextureManiiiii);
#ifdef SKIP_ASM
void cTextureMan::setTextureFilter(int texid, int mmin, int mmag, int lodL, int k)
{
    tTexInfo* tex = m_pTexInfo[texid].pTexInfo;
    sGsTex1Reg tex1 = tex->mTEX1Bits;
    tex1.L = lodL;
    tex1.K = k;
    tex1.MMIN = mmin;
    tex1.MMAG = mmag;
    tex->mTEX1Bits = tex1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", setTextureFunction__11cTextureManii);
#ifdef SKIP_ASM
void cTextureMan::setTextureFunction(int texid, int tfx)
{
    if (texid != kNoTexID) {
        m_pTexInfo[texid].pTexInfo->mTEX0Bits.TFX = tfx;
    }
}
#endif
