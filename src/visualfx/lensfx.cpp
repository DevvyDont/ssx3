#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "be/bedbprofile.h"
#include "ui/uiengine.h"
#include "world/worldcache.h"
#include "world/patchrecord.h"
#include "ui/uistate.h"
#include "ai/rider.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterquery.h"
#include "ui/uithing.h"
#include "vtable.h"
#include "fe/fereal.h"
#include "bx/appman.h"
#include "visualfx/boltonfx.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/renderstateman.h"
#include "render/irradiance.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "object/being.h"

extern const char str_LensFX[];

//99.23%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_construct__Fv);
#ifdef SKIP_ASM
// PORT: EA's placement form of operator new (bx/memman: the tagged cMemMan allocation).
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

/**
 * Creates the lens effects manager ("LensFX", 0x6820 bytes) through the PS2 constructor cPS2LensFxMan_cPS2LensFxMan.
 *
 * @return the new manager
 */
cLensFxMan* cLensFxMan_construct()
{
    return new (str_LensFX, 0, 0) cPS2LensFxMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cPS2LensFxMan_cPS2LensFxMan);
#ifdef SKIP_ASM
/**
 * Constructs the PS2 lens flare effects manager.
 *
 * g++ runs the cLensFxMan constructor (cLensFxMan_cLensFxMan) and stores the PS2 vtable cPS2LensFxMan_vtbl at
 * +0x649C.
 */
cPS2LensFxMan::cPS2LensFxMan()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", _$_13cPS2LensFxMan);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 lens flare effects manager.
 *
 * g++ stores cPS2LensFxMan_vtbl at +0x649C again and tail-calls the cLensFxMan destructor with its flags, which also
 * frees the object when the in-charge flag asks for it.
 */
cPS2LensFxMan::~cPS2LensFxMan()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cPS2LensFxMan_sampleZBuffer);
#ifdef SKIP_ASM
extern "C" void FlushCache(int);
extern "C" int sceGsSyncPath(int mode, unsigned short timeout);
extern "C" void dma_sendGifNormal(unsigned int madr, int qwc, int flags);

/**
 * Measures how much of a lens-flare halo is visible by reading the depth buffer back from the GS.
 *
 * Converts the halo's rectangles to ints and its depth (mZDist) to the unsigned z threshold, builds a GS-to-host
 * transfer of the halo's sample rectangle (mZSRect) of the current z buffer in mTransferPacket, flushes the cache,
 * sends mFinishPacket and mTransferPacket over the GIF and reads the 24-bit samples back into mZBuffer through VIF1.
 * Then counts the samples inside mZRect and those at or below the threshold (unoccluded). When the count equals the
 * rectangle's area the visible fraction is stored through visibility; otherwise (a clipped rectangle) it stores
 * max((visible - area / 2) / (area / 2), 0).
 *
 * @param halo  the halo to test (On Tour cHalo& halo)
 * @param visibility  receives the visible fraction (On Tour float& value)
 * @return always 1
 */
// PORT: PS2 hardware registers (D1 = VIF1 DMA, D2 = GIF DMA, VIF1_STAT, GS CSR / BUSDIR).
int cPS2LensFxMan::sampleZBuffer(cHalo* halo, float* visibility)
{
    tRect* sampleRect = &halo->mZSRect;
    int sampleX = (int)halo->mZSRect.X;
    int sampleY = (int)halo->mZSRect.Y;
    int sampleW = (int)halo->mZSRect.W;
    int sampleH = (int)halo->mZSRect.H;
    int left = (int)halo->mZRect.X;
    int top = (int)halo->mZRect.Y;
    int width = (int)halo->mZRect.W;
    int height = (int)halo->mZRect.H;
    unsigned int zDist = (unsigned int)halo->mZDist;
    cPS2GraphicsMan* gm = cGraphicsMan_TheGraphicsMan;
    tDisplayMode* mode = &gm->DisplayModes[gm->CurrentDisplayMode];

    mFinishPacket[0] = 0x1000000000008001;  // GIFtag: NLOOP 1, EOP, NREG 1
    mFinishPacket[1] = 0xE;                 // A+D
    mFinishPacket[2] = 0;
    mFinishPacket[3] = 0x61;                // FINISH
    mTransferPacket[0] = 0x1000000000008004;  // GIFtag: NLOOP 4, EOP, NREG 1
    mTransferPacket[1] = 0xE;                 // A+D
    mTransferPacket[2] = (ulong)(unsigned int)(gm->mCurrentZBufferPage << 5) | ((ulong)(mode->mFrameWidth >> 6) << 16)
                       | ((ulong)(unsigned int)mode->mZBufferPSM << 24)
                       | ((ulong)(unsigned int)mode->mZBufferPSM << 56);
    mTransferPacket[3] = 0x50;                // BITBLTBUF
    mTransferPacket[4] = (ulong)sampleX | ((ulong)sampleY << 16);
    mTransferPacket[5] = 0x51;                // TRXPOS
    mTransferPacket[6] = (ulong)sampleW | ((ulong)sampleH << 32);
    mTransferPacket[7] = 0x52;                // TRXREG
    mTransferPacket[8] = 1;                   // local -> host
    mTransferPacket[9] = 0x53;                // TRXDIR
    FlushCache(0);

    while (*(volatile int*)0x10009000 & 0x100) { // D1_CHCR.STR (VIF1)
    }
    while (*(volatile int*)0x1000A000 & 0x100) { // D2_CHCR.STR (GIF)
    }
    while (*(volatile int*)0x10003C00 & 0x1F000003) { // VIF1_STAT
    }
    while ((*(volatile ulong*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) { // GS CSR.FIFO empty
    }
    *(volatile ulong*)0x12001000 = 2; // CSR.FINISH
    sceGsSyncPath(0, 0);
    dma_sendGifNormal((unsigned int)mFinishPacket, 2, 6);
    while (!(*(volatile ulong*)0x12001000 & 2)) {
    }
    *(volatile ulong*)0x12001000 = 2;
    dma_sendGifNormal((unsigned int)mTransferPacket, 5, 6);
    *(volatile int*)0x10003C00 = 0x800000;   // VIF1_STAT.FDR: VIF1 -> memory
    *(volatile ulong*)0x12001040 = 1;        // BUSDIR: GS -> host
    *(volatile unsigned int*)0x10009010 = (unsigned int)mZBuffer;                       // D1_MADR
    *(volatile int*)0x10009020 = ((int)(sampleRect->W * sampleRect->H) * 3) >> 4;     // D1_QWC
    *(volatile int*)0x10009000 = 0x100;                                                 // D1_CHCR: start, to memory
    while (*(volatile int*)0x10009000 & 0x100) {
    }
    while (*(volatile int*)0x1000A000 & 0x100) {
    }
    while (*(volatile int*)0x10003C00 & 0x1F000003) {
    }
    while ((*(volatile ulong*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
    }
    *(volatile int*)0x10003C00 = 0;
    *(volatile ulong*)0x12001040 = 0;
    sceGsSyncPath(0, 0);

    float visible = 0.0f;
    float total = 0.0f;
    for (int y = 0; y < sampleH; y++) {
        for (int x = 0; x < sampleW; x++) {
            int sx = sampleX + x;
            int sy = sampleY + y;
            if (sx >= left && sx < left + width && sy >= top && sy < top + height) {
                unsigned char* sample = &mZBuffer[(y * sampleW + x) * 3];
                unsigned int z = sample[0] | (sample[1] << 8) | (sample[2] << 16);
                total += 1.0f;
                if (z <= zDist) {
                    visible += 1.0f;
                }
            }
        }
    }
    float area = halo->mZRect.W * halo->mZRect.H;
    float fraction;
    if (total == area) {
        fraction = visible / total;
    } else {
        // The denominator becomes half the zone (total is not needed past the test).
        total = area * 0.5f;
        fraction = (visible - total) / total;
        fraction = MaxOf(fraction, 0.0f);
    }
    *visibility = fraction;
    return 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", tBoltOnFXEntry_tBoltOnFXEntry__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a bolt-on FX entry with no emitter: sets the emitter index (+0x0) to -1 (tBoltOnFXEntry::kNoEmitter).
 *
 * The two cBoltOnFXInterface constructors construct their 15 entries with it before clearEntries.
 */
tBoltOnFXEntry::tBoltOnFXEntry() : mEmitter(kNoEmitter)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cBoltOnFXInterface_cBoltOnFXInterface);
#ifdef SKIP_ASM
/**
 * Constructs a rider's bolt-on effect set ("cBoltOnFXInterface"): the attached particle emitters its equipment carries.
 *
 * g++ installs the vtable cBoltOnFXInterface_vtbl at +0xC4; the set starts dirty, with the rider and the
 * attached-emitter owner and no character id; the 15 entries (emitter index, item, kind) are constructed, then
 * emptied by clearEntries. cRider_cRider builds it on 200 bytes with the rider's mAttachedEmitterFX and stores it as
 * mBoltOnFX.
 *
 * @param rider  the rider
 * @param emitterOwner  the attached-emitter owner the emitters are created in
 */
cBoltOnFXInterface::cBoltOnFXInterface(cRider* rider, cAttachedEmitterFX* emitterOwner)
    : mDirty(1), mpRider(rider), mpCharId(0), mAttachedEmitterFX(emitterOwner)
{
    clearEntries();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cBoltOnFXInterface_cBoltOnFXInterface1);
#ifdef SKIP_ASM
/**
 * Constructs a front-end character's bolt-on effect set ("cBoltOnFXInterface"), keyed by a character id instead of a
 * rider.
 *
 * Same as the rider constructor except that it keeps a pointer to the character id and no rider. cFERider_init
 * builds it on 200 bytes.
 *
 * @param charIdPtr  pointer to the character id
 * @param emitterOwner  the attached-emitter owner the emitters are created in
 */
cBoltOnFXInterface::cBoltOnFXInterface(int* charIdPtr, cAttachedEmitterFX* emitterOwner)
    : mDirty(1), mpRider(0), mpCharId(charIdPtr), mAttachedEmitterFX(emitterOwner)
{
    clearEntries();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cBoltOnFXInterface_clearEntries);
#ifdef SKIP_ASM
/**
 * Marks all 15 entries of a bolt-on effect set as free (emitter index -1).
 *
 * The two constructors cBoltOnFXInterface_cBoltOnFXInterface and cBoltOnFXInterface_cBoltOnFXInterface1 call it.
 */
void cBoltOnFXInterface::clearEntries()
{
    int i;
    for (i = 0; i < 15; i++) {
        mEntries[i].mEmitter = tBoltOnFXEntry::kNoEmitter;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", _$_18cBoltOnFXInterface);
#ifdef SKIP_ASM
extern "C" void cAttachedEmitterFX_deleteEmitter(cAttachedEmitterFX* owner, int id);

/**
 * Destroys a bolt-on effect set: releases every attached emitter it still holds, then frees the object when asked.
 *
 * Releases each used entry's emitter from the owner with cAttachedEmitterFX_deleteEmitter and marks it free; g++
 * re-installs cBoltOnFXInterface_vtbl first and frees the object when asked. It is the destructor slot of
 * cBoltOnFXInterface_vtbl.
 */
cBoltOnFXInterface::~cBoltOnFXInterface()
{
    int i;
    for (i = 0; i < 15; i++) {
        if (mEntries[i].mEmitter != tBoltOnFXEntry::kNoEmitter) {
            cAttachedEmitterFX_deleteEmitter(mAttachedEmitterFX, mEntries[i].mEmitter);
            mEntries[i].mEmitter = tBoltOnFXEntry::kNoEmitter;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cBoltOnFXInterface_findOrCreateEntry);
#ifdef SKIP_ASM
extern "C" int cBoltOnFXInterface_createEntry(cBoltOnFXInterface* self, int a1, int a2);

/**
 * Returns the entry of a bolt-on effect set that holds an emitter of @p kind on @p itemId, creating one when there is
 * none.
 *
 * Searches the 15 entries for a used one with item +0x4 == @p itemId and kind +0x8 == @p kind; otherwise cBoltOnFXInterface_createEntry
 * creates it. cBoltOnFXInterface_rebuild calls it.
 *
 * @param kind  the particle effect kind
 * @param itemId  the item (attach point) id
 * @return the entry index
 */
int cBoltOnFXInterface::findOrCreateEntry(int kind, int itemId)
{
    int i;
    for (i = 0; i < 15; i++) {
        if (mEntries[i].mEmitter != tBoltOnFXEntry::kNoEmitter && mEntries[i].mItem == itemId &&
            mEntries[i].mKind == kind) {
            return i;
        }
    }
    return createEntry(kind, itemId);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cBoltOnFXInterface_createEntry);
#ifdef SKIP_ASM
extern "C" int cAttachedEmitterFX_createEmitter(cAttachedEmitterFX* emitterFx, int typeIndex, int boneIndex);

/**
 * Creates an attached emitter of a given kind on an item in the first free entry of a bolt-on effect set.
 *
 * The emitter comes from cAttachedEmitterFX_createEmitter on the owner (+0xC); the entry stores its index, @p y as the item (+0x4) and @p
 * x as the kind (+0x8). Returns 0 when all 15 entries are in use, so the caller then marks entry 0.
 *
 * @param x  the particle effect kind
 * @param y  the item (attach point) id
 * @return the entry index, or 0 when full
 */
int cBoltOnFXInterface::createEntry(int x, int y)
{
    cBoltOnFXInterface* self = this;
    int i;
    for (i = 0; i < 15; i++) {
        if (self->mEntries[i].mEmitter == tBoltOnFXEntry::kNoEmitter) {
            self->mEntries[i].mEmitter = cAttachedEmitterFX_createEmitter(self->mAttachedEmitterFX, x, y);
            self->mEntries[i].mItem = y;
            self->mEntries[i].mKind = x;
            return i;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cBoltOnFXInterface_rebuild);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBEBoltInterface_getThis();
extern "C" void* cBEBoltInterface_getCharProfile(void* self, int a1, int a2);
extern "C" void* cBEBoltInterface_getRiderCharProfile(void* self, int rider);
void* cBEBoltInterface_getBoltDB_noarg() __asm__("cBEBoltInterface_getBoltDB__FPv");
int cBEBoltDB_getNumCharBolts(void* self, int i) __asm__("cBEBoltDB_getNumCharBolts__FPvi");
extern "C" void* cBEBoltDB_getCharBolts(void* self, int i);
extern "C" int cRider_getCheatIdentity(void* self);
extern "C" int cRider_getIdentity(void* self);
extern "C" void* cUIStateStack_getCurrentState(void* self);
extern "C" void cAttachedEmitterFX_deleteEmitter(cAttachedEmitterFX* owner, int id);

struct sVEi_CCB8 {
    short delta;
    short index;
    int (*fn)(void*);
};

struct sLensItem_CCB8 {
    // An unused kind or item id (name ours): [U] cBoltOnFXInterface_rebuild skips the bolt or the item slot.
    enum { kNone = -1 };
    char pad0[4];
    short slot;                 // 0x4
    char pad6[0x11 - 6];
    signed char kind;           // 0x11
    signed char ids[2];         // 0x12
    char pad14[0x38 - 0x14];
};


/**
 * Rebuilds a bolt-on effect set from the character's equipment: makes sure every needed emitter exists and releases the
 * rest.
 *
 * Finds the character record: for a rider (+0x4) cBEBoltInterface_getRiderCharProfile with its kRiderVt_getAIIndex and the id from
 * cRider_getCheatIdentity (cRider_getIdentity below 10); for a front-end character (+0x8) cBEBoltInterface_getCharProfile with the
 * current UI state's +0x44 and the id. Then walks the character's 0x38-byte bolt definitions (cBEBoltDB_getNumCharBolts count,
 * cBEBoltDB_getCharBolts) and, for each one with a kind (+0x11, not -1) whose part is fitted (the record's table at +0x288 for
 * slot +0x4; normal characters below 10 also need flag 0x10), marks cBoltOnFXInterface_findOrCreateEntry's entry for each of its two items
 * (+0x12, +0x13) as used; kinds of 50 and up use kinds k-50 and k-49. Unused entries' emitters are released with
 * cAttachedEmitterFX_deleteEmitter. Clears the dirty flag (+0x0).
 *
 */
void cBoltOnFXInterface::rebuild()
{
    cBoltOnFXInterface* self = this;
    int used[15];
    for (int z = 14; z >= 0; z--) {
        used[z] = 0;
    }
    void* lib = cBEBoltInterface_getThis();
    cBECharProfileDB* tbl = 0;
    int id = -1;
    cRider* rider = self->mpRider;
    if (rider != 0) {
        tbl = (cBECharProfileDB*)cBEBoltInterface_getRiderCharProfile(lib, rider->getAIIndex());
        id = cRider_getCheatIdentity(self->mpRider);
        if (id < 10) {
            id = cRider_getIdentity(self->mpRider);
        }
    } else if (self->mpCharId != 0) {
        cUIState* st = (cUIState*)cUIStateStack_getCurrentState(&SSXApp->RealFE->mpUI->mStateStack);
#ifdef HOST
        // The host's FE riders 2-5 and the hub's scene (pc/hub/hubscene.cpp) wear looks the state's user does not
        // name (its mUserNum is -1 on a page with no user): their own profile then, the cFERider's mProfileIndex
        // after the mCharID that mpCharId points at. Retail's two riders keep the state's user.
        int profile = st->mUserNum;
        if (profile < 0 || self->mpCharId[1] >= 2)
            profile = self->mpCharId[1];
        tbl = (cBECharProfileDB*)cBEBoltInterface_getCharProfile(lib, profile, *self->mpCharId);
#else
        tbl = (cBECharProfileDB*)cBEBoltInterface_getCharProfile(lib, st->mUserNum, *self->mpCharId);
#endif /* HOST */
        id = *self->mpCharId;
    }
    void* lib2 = cBEBoltInterface_getBoltDB_noarg();
    int n;
    tBoltOnFXEntry* ents = &self->mEntries[0];
    n = cBEBoltDB_getNumCharBolts(lib2, id);
    sLensItem_CCB8* item = (sLensItem_CCB8*)cBEBoltDB_getCharBolts(lib2, id);
    for (int i = 0; i < n; i++, item++) {
        int k = item->kind;
        if (k == sLensItem_CCB8::kNone) {
            continue;
        }
        short tableIndex = (tbl->mpBoltsMap)[item->slot];
        tBEProfileBolt* tableEntry;
        if (tableIndex >= 0) {
            tableEntry = &tbl->mBolts[tableIndex];
        } else {
            tableEntry = 0;
        }
        if (id < 10 && (tableEntry->flags & 0x10) == 0) {
            continue;
        }
        for (int j = 0; j < 2; j++) {
            int itemId = item->ids[j];
            if (itemId == sLensItem_CCB8::kNone) {
                continue;
            }
            if (k >= 50) {
                used[self->findOrCreateEntry(k - 50, itemId)] = 1;
                used[self->findOrCreateEntry(k - 49, itemId)] = 1;
            } else {
                used[self->findOrCreateEntry(k, itemId)] = 1;
            }
        }
    }
    for (int entryIdx = 0; entryIdx < 15; entryIdx++) {
        if (ents[entryIdx].mEmitter != tBoltOnFXEntry::kNoEmitter && used[entryIdx] == 0) {
            cAttachedEmitterFX_deleteEmitter(self->mAttachedEmitterFX, ents[entryIdx].mEmitter);
            ents[entryIdx].mEmitter = tBoltOnFXEntry::kNoEmitter;
        }
    }
    self->mDirty = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cBoltOnFXInterface_updateIfDirty);
#ifdef SKIP_ASM
extern "C" void cBoltOnFXInterface_rebuild(cBoltOnFXInterface* self);

/**
 * Rebuilds a bolt-on effect set (cBoltOnFXInterface_rebuild) when it is marked dirty (+0x0).
 *
 * cRider_updateSplitMiscFX and cFERider_update call it each frame.
 */
void cBoltOnFXInterface::updateIfDirty()
{
    if (mDirty != 0) {
        rebuild();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_purge);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
struct sLensVE_CFA0 {
    short delta;
    short index;
    void (*fn)(void*, int);
};

extern tRenderState cRenderStateMan_m_state[];
extern int cRenderStateMan_m_initialized;

/**
 * Releases the render-state manager's world-painter queries.
 *
 * When cRenderStateMan_m_initialized is set, every non-null query object in the 9 slots of each of the 8 rows of
 * cRenderStateMan_m_state is destroyed through its virtual slot 1 (deleting destructor, flag 3). The flag is then
 * cleared.
 */
extern "C" void cRenderStateMan_purge(void)
{
    if (cRenderStateMan_m_initialized != 0) {
        int i;
        for (i = 0; i < 8; i++) {
            int j;
            for (j = 0; j < 9; j++) {
                tWorldPainterQuery* queryObj = cRenderStateMan_m_state[i].m_query[j];
                if (queryObj != 0) {
                    delete queryObj;
                }
            }
        }
    }
    cRenderStateMan_m_initialized = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_init);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
struct sLensVec_ED048 {
    float x, y, z, w;
};

// A row of cRenderStateMan_m_state (tRenderState, visualfx/renderstateman.h) under its [O] member names.
struct sLensRow_ED048 {
    void* m_query[9];               // 0x00
    int m_inTunnel;                 // 0x24
    sLensVec_ED048 m_colour;        // 0x28
    sLensVec_ED048 m_lightMapColour; // 0x38
    char pad48[0xF0 - 0x48];
};

// The unit declares cRenderStateMan_m_state later as tRenderState[]; bind views to the labels.
extern sLensRow_ED048 D_lensRows_ED048[] __asm__("cRenderStateMan_m_state");
extern int cRenderStateMan_m_initialized;
extern const tWorldPainterRegionType kWPR_Camera;
extern const tWorldPainterRegionType kWPR_Fog;
extern const tWorldPainterRegionType kWPR_LightGlow;
extern const tWorldPainterRegionType kWPR_ScreenTint;
extern const tWorldPainterRegionType kWPR_SkyBox;
extern const tWorldPainterRegionType kWPR_Sun;
extern const tWorldPainterRegionType kWPR_Surface;
extern const tWorldPainterRegionType kWPR_Lighting;
extern const tWorldPainterRegionType kWPR_Weather;

static inline void lensVecOneED048(sLensVec_ED048* v)
{
    v->x = 1.0f;
    v->y = 1.0f;
    v->z = 1.0f;
    v->w = 1.0f;
}

/**
 * Sets up the render-state manager's world-painter queries for a newly loaded track.
 *
 * Takes the world painter manager from the game's world (+0x8) and, for each of the 8 rows of cRenderStateMan_m_state,
 * stores cWorldPainterMan_getQuery's result for the nine region types kWPR_Camera, kWPR_Fog, kWPR_LightGlow,
 * kWPR_ScreenTint, kWPR_SkyBox, kWPR_Sun, kWPR_Surface, kWPR_Lighting and kWPR_Weather (m_query[0..8]), clears
 * m_inTunnel and sets m_colour and m_lightMapColour to one. Then sets cRenderStateMan_m_initialized.
 */
extern "C" void cRenderStateMan_init(void)
{
    cWorldPainterMan* pm = SSXApp->Game->World->m_pWorldPainterMan;
    int i;
    const tWorldPainterRegionType* cameraRegion = &kWPR_Camera;
    const tWorldPainterRegionType* fogRegion = &kWPR_Fog;
    const tWorldPainterRegionType* lightGlowRegion = &kWPR_LightGlow;
    const tWorldPainterRegionType* screenTintRegion = &kWPR_ScreenTint;
    const tWorldPainterRegionType* skyBoxRegion = &kWPR_SkyBox;
    const tWorldPainterRegionType* sunRegion = &kWPR_Sun;
    const tWorldPainterRegionType* surfaceRegion = &kWPR_Surface;
    const tWorldPainterRegionType* lightingRegion = &kWPR_Lighting;
    const tWorldPainterRegionType* weatherRegion = &kWPR_Weather;
    for (i = 0; i < 8; i++) {
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[0] = pm->getQuery(*cameraRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[1] = pm->getQuery(*fogRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[2] = pm->getQuery(*lightGlowRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[3] = pm->getQuery(*screenTintRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[4] = pm->getQuery(*skyBoxRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[5] = pm->getQuery(*sunRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[6] = pm->getQuery(*surfaceRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[7] = pm->getQuery(*lightingRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[8] = pm->getQuery(*weatherRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_inTunnel = 0;
        lensVecOneED048(&D_lensRows_ED048[i].m_colour);
        lensVecOneED048(&D_lensRows_ED048[i].m_lightMapColour);
    }
    cRenderStateMan_m_initialized = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", tRenderState_blendToColour);
#ifdef SKIP_ASM
// tARGB built from its four components, and the colour arithmetic tRenderState_blendToColour / _blendToColour1 use.
struct sLerpARGB : tARGB {
    sLerpARGB() {}
    sLerpARGB(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

static inline sLerpARGB operator*(const tARGB& a, float s)
{
    return sLerpARGB(a.A * s, a.R * s, a.G * s, a.B * s);
}

static inline sLerpARGB operator+(const tARGB& a, const tARGB& b)
{
    return sLerpARGB(a.A + b.A, a.R + b.R, a.G + b.G, a.B + b.B);
}

/**
 * Blends a render state's two colours toward new targets: 90% of the way, or all the way when @p full is set.
 *
 * The colours are at +0x28 and +0x38 of the 0xF0-byte cRenderStateMan_m_state row. cRenderStateMan_update calls it.
 *
 * @param targetA  the target for the colour at +0x28
 * @param targetB  the target for the colour at +0x38
 * @param full  nonzero to jump straight to the targets
 */
void tRenderState::blendToColour(const tARGB* targetA, const tARGB* targetB, int full)
{
    float weight = 0.8999999761581421f;
    float keep;
    if (full) {
        weight = 1.0f;
    }
    keep = 1.0f - weight;
    m_colour = sLerpARGB(m_colour.A * keep, m_colour.R * keep, m_colour.G * keep,
                       m_colour.B * keep) + *targetA * weight;
    m_lightMapColour = sLerpARGB(m_lightMapColour.A * keep, m_lightMapColour.R * keep,
                               m_lightMapColour.G * keep, m_lightMapColour.B * keep) + *targetB * weight;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", tRenderState_blendToColour1);
#ifdef SKIP_ASM

/**
 * Blends a render state's two colours toward new targets by @p weight.
 *
 * The colours at +0x28 and +0x38 become colour * (1 - @p weight) + target * @p weight. cRenderStateMan_update calls it.
 *
 * @param targetA  the target for the colour at +0x28
 * @param targetB  the target for the colour at +0x38
 * @param weight  the blend weight, 0..1
 */
void tRenderState::blendToColour1(const tARGB* targetA, const tARGB* targetB, float weight)
{
    float keep = 1.0f - weight;
    m_colour = sLerpARGB(m_colour.A * keep, m_colour.R * keep, m_colour.G * keep,
                       m_colour.B * keep) + *targetA * weight;
    m_lightMapColour = sLerpARGB(m_lightMapColour.A * keep, m_lightMapColour.R * keep,
                               m_lightMapColour.G * keep, m_lightMapColour.B * keep) + *targetB * weight;
}
#endif

INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_update);

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_calculatePatchColour);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// A tARGB with a by-value channel constructor (stores A, R, G, B directly, unlike tARGB's own through operator[]).
struct sV4_DB20 : public tARGB {
    sV4_DB20() {}
    sV4_DB20(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
    sV4_DB20(const tARGB& c) : tARGB(c) {}
};

static inline sV4_DB20 operator-(const sV4_DB20& a, const sV4_DB20& b)
{
    return sV4_DB20(a.A - b.A, a.R - b.R, a.G - b.G, a.B - b.B);
}

static inline sV4_DB20 operator*(const sV4_DB20& a, const sV4_DB20& b)
{
    return sV4_DB20(a.A * b.A, a.R * b.R, a.G * b.G, a.B * b.B);
}

static inline sV4_DB20 operator*(const sV4_DB20& a, float s)
{
    return sV4_DB20(a.A * s, a.R * s, a.G * s, a.B * s);
}

static inline sV4_DB20 operator/(const tARGB& a, const tARGB& b)
{
    return sV4_DB20(a.A / b.A, a.R / b.R, a.G / b.G, a.B / b.B);
}

struct sVE57_DB20 {
    short delta;
    short index;
    sV4_DB20 (*fn)(void*, float, float, short, int);
};

extern sV4_DB20 ColourScale;

static inline int IsLoaded_DB20(tPatchRecord* patch)
{
    cWorldCache* wc = cWorld_m_pTheWorld->m_pWorldCache;
    if (patch->m_SMap.m_iHullID < 0)
        return 0;
    int ok = wc->m_WorldView.mp_SectionState[patch->m_SMap.m_uiSectionID].state == 6;
    return ok ? wc->m_HullPages[patch->m_SMap.m_iHullID].m_State == 3 : 0;
}

static inline float Clamp_DB20(float f, float lo, float hi)
{
    return f >= lo ? MinOf(f, hi) : lo;
}

static inline float Lerp_DB20(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline sV4_DB20 Sample_DB20(float u, float v, short tex)
{
#if RETAIL_VTABLES
    sVE57_DB20* vt = (sVE57_DB20*)VPTR_OF(cGraphicsMan, GrMan);
    return vt[58].fn(vthis(GrMan, vt[58]), u, v, tex, 1);
#else
    return GrMan->GetTexel(tex, u, v, 1);
#endif /* RETAIL_VTABLES */
}

/**
 * Samples a world patch's textures at a point and derives the two colours for the render state from them.
 *
 * Does nothing for a null patch or one whose texture page is not loaded (world cache checks). Of the patch's three
 * layers (3 type bits each in m_iFlags), a kPatchLayer_Lightmap (5) layer is sampled at the m_fMapScale rectangle
 * point given by @p pu, @p pv clamped to 0..1, and a kPatchLayer_Base (1) layer at the UV interpolated from the corner
 * values (m_fUV0), wrapped to 0..1; samples come from GrMan virtual slot 58 with the layer texture (m_sTextures). Then
 * @p basefinalcolour = (type-1 sample - type-5 sample) * ColourScale * (2 * type-5 sample.A) and @p lightmapfinalcolour
 * = basefinalcolour / type-1 sample, with both alphas set to 0.5. cRenderStateMan_update and tAvalancheNode_calculate
 * call it.
 *
 * @param patch  the patch under the point (On Tour patch)
 * @param pu  u position on the patch, 0..1 (On Tour pu)
 * @param pv  v position on the patch, 0..1 (On Tour pv)
 * @param basefinalcolour  receives the base colour (On Tour basefinalcolour)
 * @param lightmapfinalcolour  receives the lightmap colour (On Tour lightmapfinalcolour)
 */
void cRenderStateMan::calculatePatchColour(tPatchRecord* patch, float pu, float pv, tARGB& basefinalcolour,
                                           tARGB& lightmapfinalcolour)
{
    sV4_DB20 type5Sample(0.0f, 0.0f, 0.0f, 0.0f);
    sV4_DB20 type1Sample(0.0f, 0.0f, 0.0f, 0.0f);
    if (patch && IsLoaded_DB20(patch)) {
        for (int i = 0; i < 3; i++) {
            if (((patch->m_iFlags >> (i * 3)) & 7) == tPatchRecord::kPatchLayer_Lightmap) {
                type5Sample = Sample_DB20(patch->m_fMapScale[0] + patch->m_fMapScale[2] * Clamp_DB20(pu, 0.0f, 1.0f),
                                          patch->m_fMapScale[1] + patch->m_fMapScale[3] * Clamp_DB20(pv, 0.0f, 1.0f),
                                          patch->m_sTextures[i]);
            }
            if (((patch->m_iFlags >> (i * 3)) & 7) == tPatchRecord::kPatchLayer_Base) {
                float top = Lerp_DB20(patch->m_fUV0[0][0], patch->m_fUV0[1][0], pu);
                float bot = Lerp_DB20(patch->m_fUV0[0][2], patch->m_fUV0[1][2], pu);
                float lft = Lerp_DB20(patch->m_fUV0[0][1], patch->m_fUV0[0][3], pv);
                float rgt = Lerp_DB20(patch->m_fUV0[1][1], patch->m_fUV0[1][3], pv);
                float texU = Lerp_DB20(top, bot, pv) + 1000.0f;
                float texV = Lerp_DB20(lft, rgt, pu) + 1000.0f;
                type1Sample = Sample_DB20(texU - (float)(int)texU, texV - (float)(int)texV, patch->m_sTextures[i]);
            }
        }
        float scale = type5Sample.A * 2.0f;
        basefinalcolour = (type1Sample - type5Sample) * ColourScale * scale;
        lightmapfinalcolour = basefinalcolour / type1Sample;
        basefinalcolour.A = 0.5f;
        lightmapfinalcolour.A = 0.5f;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_calculateIrradianceBlend);
#ifdef SKIP_ASM
extern "C" float logf(float x);
extern "C" float expf(float x);

static inline float clamp_DF00(float f, float lo, float hi)
{
    if (f >= lo) {
        return MinOf(f, hi);
    }
    return lo;
}

/**
 * Maps a colour's luminance to a 0..1 factor: 0 at or below 0.1, 1 at or above 0.45, ((lum - 0.1) / 0.35)^0.6 between.
 *
 * The luminance is 0.299 R + 0.587 G + 0.114 B of the colour; the power uses expf of logf times 0.6.
 * cRenderStateMan_update calls it.
 *
 * @param colour  the colour (On Tour colour)
 * @return the factor, 0..1
 */
float cRenderStateMan::calculateIrradianceBlend(const tARGB& colour)
{
    float lum = colour.R * 0.29899999499320984f
              + colour.G * 0.5870000123977661f
              + colour.B * 0.11400000005960464f;
    if (lum <= 0.10000000149011612f) {
        return 0.0f;
    }
    if (lum >= 0.44999998807907104f) {
        return 1.0f;
    }
    float k = 0.600117564201355f;
    float norm = (lum - 0.10000000149011612f) / AbsF(0.3499999940395355f);
    return clamp_DF00(expf(logf(norm) * k), 0.0f, 1.0f);
}
#endif

extern tRenderState cRenderStateMan_m_state[];

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_getIrradiance);
#ifdef SKIP_ASM
/**
 * Returns the irradiance of render state @p index: the address of its row's +0x50 in cRenderStateMan_m_state.
 *
 * cRider_SetRiderLights copies it for the rider's kRiderVt_getAIIndex.
 *
 * @param index  the render state (view) index
 * @return pointer to the row's irradiance block
 */
extern "C" void* cRenderStateMan_getIrradiance(int index)
{
    return cRenderStateMan_m_state[index].m_irradiance;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_resolveIrradianceName);
#ifdef SKIP_ASM
extern cIrradianceDataBase cIrradianceDataBase_TheDataBase;

/**
 * Resolves an irradiance name field in place: replaces its first word with the name's id and sets +0x4 to
 * tWPNameField::kResolved (0x123400) to mark it resolved.
 *
 * Looks the name up with cIrradianceDataBase_GetIDByName in the irradiance database cIrradianceDataBase_TheDataBase.
 * Irradiance calls it on first use.
 *
 * @param namefield  the name field (On Tour namefield)
 */
void cRenderStateMan::resolveIrradianceName(tWPNameField& namefield)
{
    namefield.m_nameId[0] = cIrradianceDataBase_TheDataBase.GetIDByName(namefield.m_name);
    namefield.m_nameId[1] = tWPNameField::kResolved;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_Irradiance);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern int cIrradianceDataBase_mDefaultId;

/**
 * Returns the irradiance record for an irradiance name field, resolving the name on first use.
 *
 * A field not yet tagged tWPNameField::kResolved (m_nameId[1]) is resolved with resolveIrradianceName, or,
 * when its name is empty, gives the default id cIrradianceDataBase_mDefaultId. The record comes from
 * cIrradianceDataBase_Get on the irradiance database cIrradianceDataBase_TheDataBase.
 * cRenderStateMan_getCustomIrradiance, cRenderStateMan_LightIrradiance, cRenderStateMan_ShadowIrradiance,
 * cRenderStateMan_TunnelIrradiance and cRenderStateMan_ObjectIrradiance call it.
 *
 * @param namefield  the irradiance name field (On Tour namefield)
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::Irradiance(tWPNameField& namefield)
{
    if (namefield.m_nameId[1] != tWPNameField::kResolved) {
        if (namefield.m_name[0] == 0) {
            return *cIrradianceDataBase_TheDataBase.Get(cIrradianceDataBase_mDefaultId);
        }
        resolveIrradianceName(namefield);
        return *cIrradianceDataBase_TheDataBase.Get(namefield.m_nameId[0]);
    }
    return *cIrradianceDataBase_TheDataBase.Get(namefield.m_nameId[0]);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunPitchOffset);
#ifdef SKIP_ASM
struct sLensFxVEntry {
    short delta;
    short index;
    float* (*fn)(void*);
};

struct sLensFxObj {
    int unk0;
    sLensFxVEntry* vt; // 0x4
};


extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun's pitch offset for render state @p i.
 *
 * Calls virtual slot 27 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun processing cSunHalo_Process uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SunPitchOffset(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunPitchOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunYawOffset);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun's yaw offset for render state @p i.
 *
 * Calls virtual slot 28 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun processing cSunHalo_Process uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SunYawOffset(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunYawOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunColorR);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun colour's red for render state @p i.
 *
 * Calls virtual slot 29 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SunColorR(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunColorR();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunColorG);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun colour's green for render state @p i.
 *
 * Calls virtual slot 30 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SunColorG(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunColorG();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunColorB);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun colour's blue for render state @p i.
 *
 * Calls virtual slot 31 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SunColorB(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunColorB();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunIntensity);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun's intensity for render state @p i.
 *
 * Calls virtual slot 32 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SunIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunType);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun type for render state @p i (an integer; -1 for no sun).
 *
 * Calls virtual slot 33 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it as a texture choice; the sun
 * processing cSunHalo_Process treats -1 for state 6 as no sun.
 *
 * @param i  the render state (view) index
 * @return the sun type
 */
extern "C" int cRenderStateMan_SunType(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunType();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_LensIntensity);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the lens-flare intensity for render state @p i.
 *
 * Calls virtual slot 34 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSunHalo_RenderLens uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_LensIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->LensIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SunRadius);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sun's radius for render state @p i.
 *
 * Calls virtual slot 35 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it as the sprite size.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SunRadius(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunRadius();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_getCustomIrradiance);
#ifdef SKIP_ASM
// $gp-relative object at gp+0x24C0 (no symbol in the target)
extern tWPNameField cRenderStateMan_m_customIrradiance;

/**
 * Returns the irradiance record for the custom irradiance name (the name field cRenderStateMan_m_customIrradiance), through cRenderStateMan_Irradiance.
 *
 * The name is the one cRenderStateMan_setCustomIrradiance sets. The world light code (cWorldLightMan_getRealTimeLights) uses the result as
 * a light target.
 *
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::getCustomIrradiance()
{
    return Irradiance(cRenderStateMan_m_customIrradiance);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_LightIrradiance);
#ifdef SKIP_ASM
extern "C" tWPNameField* cRenderStateMan_LightIrradianceName(int i);

/**
 * Returns the light irradiance record for a render state: the record for the name field cRenderStateMan_LightIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan_LightIrradianceName reads query accessor slot 37 (the light irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan_m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * cRenderStateMan_update calls it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::LightIrradiance(int i)
{
    return Irradiance(*cRenderStateMan_LightIrradianceName(i));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_ShadowIrradiance);
#ifdef SKIP_ASM
extern "C" tWPNameField* cRenderStateMan_ShadowIrradianceName(int i);

/**
 * Returns the shadow irradiance record for a render state: the record for the name field cRenderStateMan_ShadowIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan_ShadowIrradianceName reads query accessor slot 38 (the shadow irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan_m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * cRenderStateMan_update calls it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::ShadowIrradiance(int i)
{
    return Irradiance(*cRenderStateMan_ShadowIrradianceName(i));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_TunnelIrradiance);
#ifdef SKIP_ASM
extern "C" tWPNameField* cRenderStateMan_TunnelIrradianceName(int i);

/**
 * Returns the tunnel irradiance record for a render state: the record for the name field cRenderStateMan_TunnelIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan_TunnelIrradianceName reads query accessor slot 39 (the tunnel irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan_m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * cRenderStateMan_update calls it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::TunnelIrradiance(int i)
{
    return Irradiance(*cRenderStateMan_TunnelIrradianceName(i));
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_ObjectIrradiance);
#ifdef SKIP_ASM
extern "C" tWPNameField* cRenderStateMan_ObjectIrradianceName(int i);

/**
 * Returns the object irradiance record for a render state: the record for the name field cRenderStateMan_ObjectIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan_ObjectIrradianceName reads query accessor slot 40 (the object irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan_m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * Nothing in the retail code
 * references it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::ObjectIrradiance(int i)
{
    return Irradiance(*cRenderStateMan_ObjectIrradianceName(i));
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_DrawDistance);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the draw distance for render state @p i.
 *
 * Calls virtual slot 6 of the state's world-painter query object m_query[0] (+0x0) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cCamera_updateCamMat clamps the far plane to it and
 * cVisualEffectsMan_commonUpdate stores it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_DrawDistance(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[0]->m_data;
    return obj->DrawDistance();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SkyBoxRotation);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the sky box rotation for render state @p i.
 *
 * Calls virtual slot 26 of the state's world-painter query object m_query[4] (+0x10) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cGame_update sets cAppMan_TheAppMan +0x34 when it is above 0.9
 * for state 6.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SkyBoxRotation(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[4]->m_data;
    return obj->SkyBoxRotation();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SnowIntensity);
#ifdef SKIP_ASM
extern int cRenderStateMan_m_indoor;

/**
 * Returns the snow intensity for render state @p i, reduced inside tunnels.
 *
 * Calls virtual slot 43 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The value is scaled by (1 - the row's +0x24, On Tour m_inTunnel),
 * and is 0 while cRenderStateMan_m_indoor is set. cSnowFall_update uses it as snow parameter 0.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SnowIntensity(int i)
{
    if (cRenderStateMan_m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan_m_state[i];
        tWPInGameData* obj = renderState->m_query[8]->m_data;
        return obj->SnowIntensity() * (1.0f - renderState->m_inTunnel);
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_FlakeSize);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the snow flake size for render state @p i.
 *
 * Calls virtual slot 44 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall_update uses it as snow parameter 4.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_FlakeSize(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->FlakeSize();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_WindIntensity);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the wind intensity for render state @p i, reduced inside tunnels.
 *
 * Calls virtual slot 45 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The value is scaled by (1 - the row's +0x24). cSnowFall_update
 * uses it as snow parameter 1 (wind strength).
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_WindIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->WindIntensity() * (1.0f - renderState->m_inTunnel);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_WindRotation);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the wind direction angle for render state @p i, in degrees.
 *
 * Calls virtual slot 46 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall_update uses it as snow parameter 5 (the wind angle) and
 * cRider_updateWind reads it too.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_WindRotation(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->WindRotation();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SnowFlurries);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the snow flurry amount for render state @p i.
 *
 * Calls virtual slot 49 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall_update uses it as snow parameter 6, the mix of random
 * flurries into the wind.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SnowFlurries(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowFlurries();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SnowFluffItensity);
#ifdef SKIP_ASM
extern int cRenderStateMan_m_indoor;

/**
 * Returns the snow fluff intensity for render state @p i.
 *
 * Calls virtual slot 51 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It is 0 while cRenderStateMan_m_indoor is set. cSnowFall_update uses it as snow
 * parameter 2, the flake count of mode-1 (fluff) boxes.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SnowFluffItensity(int i)
{
    if (cRenderStateMan_m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan_m_state[i];
        tWPInGameData* obj = renderState->m_query[8]->m_data;
        return obj->SnowFluffItensity();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SnowFluffWindIntensity);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the snow fluff wind intensity for render state @p i.
 *
 * Calls virtual slot 52 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall_update uses it as snow parameter 3, the wind strength
 * of mode-1 (fluff) boxes.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SnowFluffWindIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowFluffWindIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SnowGravityMultiplier);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the snow gravity multiplier for render state @p i.
 *
 * Calls virtual slot 50 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall_update uses it as snow parameter 7, the fall-speed
 * factor.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SnowGravityMultiplier(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowGravityMultiplier();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_Temperature);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the temperature for render state @p i (accessor slot 48).
 *
 * Calls virtual slot 48 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cDynamicSprayFX_updateHeadPuff fades the rider's head puffs out as it rises from
 * -5 to 20.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_Temperature(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->Temperature();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_LightningChance);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the lightning chance for render state @p i.
 *
 * Calls virtual slot 53 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint_m_LightningChance.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_LightningChance(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->LightningChance();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cRenderStateMan_SnowFlakeColourA);
#ifdef SKIP_ASM
extern tRenderState cRenderStateMan_m_state[];

/**
 * Returns the snow flake colour's alpha for render state @p i.
 *
 * Calls virtual slot 54 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan_m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall_update uses it as the first value of the first snow
 * colour set.
 *
 * @param i  the render state (view) index
 * @return the value
 */
extern "C" float cRenderStateMan_SnowFlakeColourA(int i)
{
    tRenderState* renderState = &cRenderStateMan_m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowFlakeColourA();
}
#endif

