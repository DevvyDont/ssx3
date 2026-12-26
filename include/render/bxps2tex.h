#ifndef RENDER_BXPS2TEX_H
#define RENDER_BXPS2TEX_H

// cTextureMan: the renderer's textures (cPS2GraphicsMan::mTexMan, the only one). Each has an id, below 1500 one that
// the caller picks, and a record. The GS's memory has no room for them all, so they are uploaded when something is
// drawn with them: a cVRAMHeap hands the room out, and throws out what is cheapest to upload again.
// docs/classes/bxps2tex.md says where the names and sizes come from.

#include "common.h"
#include "layout.h"
#include "render/graphicsman.h" // eGMTexelFormat

struct tARGB;
union cLinkTexInfo;

// A piece of the GS's memory: free, or a texture's or a palette's.
struct tVRAMBlock {
    // mBlockAddr's low bits (VRB_USED is EA's, the others' names ours).
    enum {
        VRB_USED = 1,
        VRB_LOCKED = 2,             // not to be thrown out
        VRB_CLUT = 4,               // a palette
        VRB_PERMANENT = 0x20,       // the frame and depth buffers', the shadows' texture
        VRB_FLAGS = 0x3F
    };
    // A link is a block's number, or kLinkEnd. Back links can also be to a list's head: its kind and size class.
    enum {
        kLinkEnd = -1, kHeadKind = 0x70000000, kHeadUsed = 0x10000000, kHeadFree = 0x20000000, kHeadIndex = 0x0FFFFFFF,
        kIsHead = 0x80000000
    };
    enum { kNoOwner = 0x7FFFFFFF };

    int mBlockAddr;                 // 0x00 in bytes, and the bits above
    int mBlockSize;                 // 0x04
    int mOwner;                     // 0x08 the texture's id
    int mPrev;                      // 0x0C all blocks by address (mNext also links the unused records)
    int mNext;                      // 0x10
    int mSPrev;                     // 0x14 the used or the free ones of a size class (mBlockSize's power of two)
    int mSNext;                     // 0x18
};
CHECK_SIZE(tVRAMBlock, 0x1C);

// Room in the GS's memory (the class's name ours).
struct cVRAMHeap {
    enum { kMaxVRAMBlocks = 292, kNumSizeClasses = 17, kMinSizeLog = 6 };

    tVRAMBlock mBlockStore[kMaxVRAMBlocks]; // 0x0000
    tVRAMBlock* mBlocks;            // 0x1FF0 mBlockStore, or its copy in the scratchpad (moveBlocksToScratchpad)
    int mHeapSize;                  // 0x1FF4
    tVRAMBlock mUsed[kNumSizeClasses]; // 0x1FF8 the lists' heads
    tVRAMBlock mUnused[kNumSizeClasses]; // 0x21D4
    tVRAMBlock mAddress;            // 0x23B0
    tVRAMBlock mFree;               // 0x23CC the unused records
    cLinkTexInfo* mTextures;        // 0x23E8 by id
    char pad_23EC[0x4];

    void init(int startAddr, int heapSize, cLinkTexInfo* textures);
    void moveBlocksToScratchpad();
    void moveBlocksFromScratchpad();
    // The number of a block that holds @p size bytes, thrown out by others if it has to be, but not by @p owner's or
    // @p otherOwner's. @p drawPosition: where the frame's drawing is, for what a texture is still needed for.
    int allocBlock(int size, int owner, int otherOwner, int drawPosition, int wholePages);
    void freeBlock(int idx);
    void freeUnlockedBlocks();
    void freeAllBlocks();
    void freeTextureBlocks(int texture);
    int findLargestFreeBlock();
    int findOwnerBlock(int owner);

    // The steps of those.
    int popSpareBlock();
    void removeFromAddressList(int idx);
    void fileBlock(int idx);
    void unfileBlock(int idx);
    void allocFromBlock(int idx, int size);
    int findFreeBlock(int size);
    bool evictCheapestBlock(int size, int owner, int otherOwner, int drawPosition);
    void evictCheapestRun(int size, int owner, int otherOwner, int drawPosition);
};
CHECK_OFFSET(cVRAMHeap, mBlocks, 0x1FF0);
CHECK_OFFSET(cVRAMHeap, mUnused, 0x21D4);
CHECK_OFFSET(cVRAMHeap, mFree, 0x23CC);
CHECK_SIZE(cVRAMHeap, 0x23F0);

// sGsTex0Reg / sGsTex1Reg: the GS TEX0 / TEX1 register layouts (64-bit; field names from the GS register manual, the
// struct names ours).
struct sGsTex0Reg {
    ulong TBP0 : 14;
    ulong TBW : 6;
    ulong PSM : 6;
    ulong TW : 4;
    ulong TH : 4;
    ulong TCC : 1;
    ulong TFX : 2;
    ulong CBP : 14;
    ulong CPSM : 4;
    ulong CSM : 1;
    ulong CSA : 5;
    ulong CLD : 3;
};

struct sGsTex1Reg {
    ulong LCM : 1;
    ulong pad0 : 1;
    ulong MXL : 3;
    ulong MMAG : 1;
    ulong MMIN : 3;
    ulong MTBA : 1;
    ulong pad1 : 9;
    ulong L : 2;
    ulong pad2 : 11;
    ulong K : 12;
    ulong pad3 : 20;
};

struct tTexInfo {
    int mMemAlloc;          // 0x00 the texels and palette are its own copies
    char mName[8];          // 0x04
    int mFormat;            // 0x0C eGMTexelFormat
    int mSize;              // 0x10 of the texels, in bytes
    int mVRAMSize;          // 0x14 the room they take in the GS's memory
    int mBPP;               // 0x18 bits per texel
    void* mpTexels;         // 0x1C every level, the full one first
    void* mCLUTData;        // 0x20 the palette
    int mNumMips;           // 0x24 levels besides the full one
    enum { kNoVRAM = -1 };
    int mTexAddr;           // 0x28 in the GS's memory, in blocks of 256 bytes
    int mCLUTAddr;          // 0x2C the same for the palette
    int mTexBlock;          // 0x30 which cVRAMHeap block that is
    int mCLUTBlock;         // 0x34
    union {
        ulong mTEX0;            // 0x38 the GS's registers for it
        sGsTex0Reg mTEX0Bits;   // 0x38 the same by field
    };
    union {
        ulong mTEX1;            // 0x40
        sGsTex1Reg mTEX1Bits;   // 0x40 the same by field
    };
    ulong mMIPTBP1; // 0x48 the levels' widths
    ulong mMIPTBP2; // 0x50

    int Width() const { return 1 << (int)((mTEX0 >> 26) & 0xF); }
    int Height() const { return 1 << (int)((mTEX0 >> 30) & 0xF); }
    int BPP() const { return mBPP; }
};

#define IS_INDEX4(format) ((unsigned int)(format) - GM_TEXEL_INDEX4 < 2)      // or INDEX4S

union cLinkTexInfo {
    tTexInfo* pTexInfo;             // the texture, if the id is used
    cLinkTexInfo* pNextFree;        // the next free id
};

struct cTextureMan {
    enum { kMaxTextures = 2000, kMaxVirtualBindTextures = 1500 };   // the ids from there on are not the caller's

    int m_iNumBindTextures;              // 0x0000
    int m_iNumNonBindTextures;           // 0x0004
    cLinkTexInfo m_pTexInfo[kMaxTextures];      // 0x0008
    cLinkTexInfo* m_pNonBindFreeTexInfo; // 0x1F48 the first free id that is not the caller's
    enum { kNoTexID = -1 };
    enum { kNumTexSides = 11 };             // the sides a texture can have: 1024 to 1
    int mBoundTex[2];                    // 0x1F4C what the GS's two contexts draw with
    int mCLUTTex;                        // 0x1F54 whose palette the GS has loaded
    int TexMemType;                      // 0x1F58 where the copies are allocated
    char unk_1F5C[0x4];                  // 0x1F5C no access found (padding before the heaps?)
    cVRAMHeap mMainHeap;                 // 0x1F60 the 4 MB
    cVRAMHeap mTempHeap;                 // 0x4350 the frame and depth buffers' unused top bytes, for 8-bit textures

    void SetTextureMemType(int val);
    void func_003673D0() __asm__("func_003673D0__FPv");
    void InitTexInfo();
    int NewNonBindTexID();
    void DeleteNonBindTexID(int id);
    void NewBindTexID(int id);
    void DeleteBindTexID(int idx);
    int AddTexture(const void* pixelData, const char* texName, int texWidth, int texHeight, int mipCount,
                   int texelFormat, int clutFormat, const void* clutData, int vramMode, int ownsData, int bindId);
    void RemoveTexture(int id);
    int AddLockedFrameTexture(int width, int height, int format);
    void SetNewTextureData(int idx, void* data, int width, int height, int mipCount, int texelFormat, int clutFormat,
                           void* clut, int upload);
    void rearrangeMipLevels(tTexInfo* tex);
    void init();
    void freeAllHeapBlocks();
    void initTempHeap(int start, int size);
    void purgeAll();
    int allocLockedPages(int size);
    void unlockTexture(int i);
    void appendFixedPacketRef(ulong** pkt);
    void buildPixelUpload(int idx, ulong** dma, ulong** gif);
    void ensureContextTextures(int context1Tex, int context2Tex, int evictLevel, ulong** pp, ulong** gifOut);
    void selectContextTexture(int idx, int slot, ulong** dma);
    void dropVramCopy(int idx);
    void resetBoundTextures();
    void LockFrameToTexture(int idx, ulong** pp);
    void ShadowClearLockTexture(int idx, const tARGB& color, ulong** pp);
    void buildClutUpload(int idx, ulong** dma, ulong** gif);
    void setTextureFilter(int idx, int mmin, int mmag, int lodL, int k);
    void setTextureFunction(int idx, int tfx);
    void PurgeNonBindTexIDs();
    void PurgeBindTexIDs();
    void forgetBoundTextures();
    // Where a texture's texels go.
    cVRAMHeap& heapOf(const tTexInfo* tex) { return tex->mFormat != GM_TEXEL_INDEX8 ? mMainHeap : mTempHeap; }

    static char fixedPacket[] __asm__("cTextureMan_fixedPacket");
};

CHECK_OFFSET(tTexInfo, mMemAlloc, 0x00);
CHECK_OFFSET(tTexInfo, mName, 0x04);
CHECK_OFFSET(tTexInfo, mFormat, 0x0C);
CHECK_OFFSET(tTexInfo, mSize, 0x10);
CHECK_OFFSET(tTexInfo, mVRAMSize, 0x14);
CHECK_OFFSET(tTexInfo, mBPP, 0x18);
CHECK_OFFSET(tTexInfo, mpTexels, 0x1C);
CHECK_OFFSET(tTexInfo, mCLUTData, 0x20);
CHECK_OFFSET(tTexInfo, mNumMips, 0x24);
CHECK_OFFSET(tTexInfo, mTexAddr, 0x28);
CHECK_OFFSET(tTexInfo, mCLUTAddr, 0x2C);
CHECK_OFFSET(tTexInfo, mTexBlock, 0x30);
CHECK_OFFSET(tTexInfo, mCLUTBlock, 0x34);
CHECK_OFFSET(tTexInfo, mTEX0, 0x38);
CHECK_OFFSET(tTexInfo, mTEX1, 0x40);
CHECK_OFFSET(tTexInfo, mMIPTBP1, 0x48);
CHECK_OFFSET(tTexInfo, mMIPTBP2, 0x50);
CHECK_SIZE(tTexInfo, 0x58);

CHECK_SIZE(cLinkTexInfo, 0x4);

CHECK_OFFSET(cTextureMan, m_iNumBindTextures, 0x0000);
CHECK_OFFSET(cTextureMan, m_iNumNonBindTextures, 0x0004);
CHECK_OFFSET(cTextureMan, m_pTexInfo, 0x0008);
CHECK_OFFSET(cTextureMan, m_pNonBindFreeTexInfo, 0x1F48);
CHECK_OFFSET(cTextureMan, mBoundTex, 0x1F4C);
CHECK_OFFSET(cTextureMan, mCLUTTex, 0x1F54);
CHECK_OFFSET(cTextureMan, TexMemType, 0x1F58);
CHECK_OFFSET(cTextureMan, unk_1F5C, 0x1F5C);
CHECK_OFFSET(cTextureMan, mMainHeap, 0x1F60);
CHECK_OFFSET(cTextureMan, mTempHeap, 0x4350);
CHECK_SIZE(cTextureMan, 0x6740);

extern "C" void resetTextureUseTable();

#endif /* RENDER_BXPS2TEX_H */
