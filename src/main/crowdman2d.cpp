#include "common.h"
#include "vu0.h"
#include "be/beintoption.h"
#include "util/consoleconfig.h"
#include "main/game.h"
#include "ai/ai.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#include "bx/math3d.h"
#include "main/crowdman2d.h"
#include "visualfx/crowdanim2d.h"
#include "sound/ssxaudio.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "replay/bxreplayframe.h"
#include "render/graphicsman.h"
#include "main/loadindicator.h"
#include "util/locale.h"
#include "world/worldcache.h"
#include "visualfx/lensfx.h"
#include "main/streampause.h"
#include "camera/camera.h"      // cSimpleCamera: the host layout check of sCam_22B008
#include "main/loadscreens.h"
#include "object/skybox.h"
#include "fe/fereal.h"
#include "fe/debugfe.h"
#include "placementnew.h"
#include "animation/rideranimbase.h"
#include "movie/mcoverlaymanager.h"
#include "render/garbageman.h"
#include "render/lightman.h"
#include "ui/uiengine.h"
#include "wscript/wscriptman.h"
#include "be/beintnewrace.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/fepopupconfirm.h"
#include "render/bezierman.h"
#include "ui/uivector.h"
#include "visualfx/crowdrender2d.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);
#endif

//100%
INCLUDE_ASM("main/crowdman2d", __11cCrowdMan2d);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_resetSlots(cCrowdMan2d* self);
// The ctor's retail name mangles an int parameter; it receives the allocated block.
extern int TheCrowdMan2d_view __asm__("TheCrowdMan2d");

inline void* operator new[](unsigned int, void* p) { return p; }

struct sCrowdCfg_229180 {
    short f0;
    short f2;
    short f4;
    short f6;
    int f8;
    int fC;
    int f10;
};
extern sCrowdCfg_229180 cCrowdMan2d_sharedPose_229180[] __asm__("cCrowdMan2d_sharedPose");

struct sCrowdId_229180 {
    unsigned int id;
    sCrowdId_229180() : id(0xFFFFFFFF) {}
};

struct sCrowdSlot_229180 {
    char data[0x40];
    sCrowdSlot_229180() {}
};

struct sCrowdRest_229180 {
    char data[0x20];
    sCrowdRest_229180() {}
};

static inline int AnimCount_229180(char* anim)
{
    return *(int*)(anim + 0x10);
}


/**
 * Constructs the 2D crowd manager: empty quad slots, its crowd renderer and animation, and the shared crowd record.
 *
 * Builds 128 resource ids (+0x8) set to 0xFFFFFFFF, 128 0x40-byte quad slots (+0x210) and the 40 0x20-byte marker ring
 * entries (+0x2220); makes itself the singleton TheCrowdMan2d. Creates a cCrowdRender2D (0x10 bytes, tag "cCrowdRender2D")
 * at +0x0 and its animation (cCrowdRender2D_constructCrowdAnim2D) at +0x4. Fills the shared record cCrowdMan2d_sharedPose: the
 * first short takes the animation's current frame texture id (+0x10), +0xC 0x20000, the shorts at +0x2, +0x4 and +0x6
 * -1, +0x8 and +0x10 0. Then resets the slots (cCrowdMan2d_resetSlots). cGame_load builds it as CrowdMan2d (10016 bytes).
 */
cCrowdMan2d::cCrowdMan2d()
{
    new ((char*)&mQuadId[0]) sCrowdId_229180[128];
    new ((char*)&mQuad[0]) sCrowdSlot_229180[128];
    new ((char*)&mMarker[0]) sCrowdRest_229180[40];
    // PORT: the singleton pointer is held in an int global
    TheCrowdMan2d_view = (int)this;
    mpRender = (cCrowdRender2D*)cCrowdRender2D_cCrowdRender2D(
            (int*)cMemMan_alloc(0x10, "cCrowdRender2D", 0x20000000, 0));
    char* anim = (char*)cCrowdRender2D_constructCrowdAnim2D(mpRender);
    mpAnim = (cCrowdAnim2D*)anim;
    cCrowdMan2d_sharedPose_229180[0].f0 = AnimCount_229180(anim);
    cCrowdMan2d_sharedPose_229180[0].fC = 0x20000;
    cCrowdMan2d_sharedPose_229180[0].f10 = 0;
    cCrowdMan2d_sharedPose_229180[0].f2 = -1;
    cCrowdMan2d_sharedPose_229180[0].f4 = -1;
    cCrowdMan2d_sharedPose_229180[0].f8 = 0;
    cCrowdMan2d_sharedPose_229180[0].f6 = -1;
    resetSlots();
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", _$_11cCrowdMan2d);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_releaseAllQuads(cCrowdMan2d* self);

/**
 * Destroys the 2D crowd manager: releases every slot, clears the singleton TheCrowdMan2d, frees the animation (+0x4),
 * destroys the renderer (+0x0) and frees the object when bit 0 of g++'s delete flag is set.
 *
 * Uses cCrowdMan2d_releaseAllQuads, operator_delete and cCrowdRender2D__cCrowdRender2D(renderer, 3). cGame_purge calls it.
 */
cCrowdMan2d::~cCrowdMan2d()
{
    releaseAllQuads();
    int* crowdAnim = (int*)mpAnim;
    TheCrowdMan2d_view = 0;
    operator_delete(crowdAnim);
    int* renderer = *(int**)this;
    if (renderer != 0) {
        cCrowdRender2D__cCrowdRender2D(renderer, 3);
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_resetSlots);
#ifdef SKIP_ASM
/**
 * Resets the 2D crowd manager's slots and markers.
 *
 * Clears the crowd level (+0x2210) and the 128 quad slots (+0x210, 0x2000 bytes); sets every resource id (+0x8) to
 * 0xFFFFFFFF and every slot's delay (+0x30) to 300 + BXrand() % 300; clears the marker ring index (+0x2214) and its 40
 * entries (+0x2220, 1280 bytes).
 */
void cCrowdMan2d::resetSlots()
{
    cCrowdMan2d* crowd = this;
    int i;
    crowd->mCheerLevel = 0;
    MEM_fill(((&crowd->mQuad[0])), 0, 0x2000);
    for (i = 0; i < 128; i++) {
        crowd->mQuadId[i] = 0xFFFFFFFF;
        ((&crowd->mQuad[0]))[i].mDelay = BXrand() % 300 + 300;
    }
    crowd->mMarkerIndex = 0;
    MEM_fill(((char*)&crowd->mMarker[0]), 0, 1280);
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_releaseAllQuads);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" void cCrowdMan2d_freeQuad(cCrowdMan2d* self, int a1);

/**
 * Releases every used quad slot of the 2D crowd manager (each resource id at +0x8 other than 0xFFFFFFFF) with
 * cCrowdMan2d_freeQuad.
 */
void cCrowdMan2d::releaseAllQuads()
{
    int i;
    for (i = 0; i < 0x80; i++) {
        unsigned int* slotId = &mQuadId[0] + i;
        if (*slotId != cCrowdMan2d::kFreeQuad) {
            freeQuad(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_releaseSectionQuads);
#ifdef SKIP_ASM
/**
 * Releases the 2D crowd manager's quad slots in one world section: each used slot whose resource id has @p id as its
 * low (section) byte.
 *
 * cGame_sectionUnloading calls it through the singleton TheCrowdMan2d.
 *
 * @param id  the world section id
 */
void cCrowdMan2d::releaseSectionQuads(int id)
{
    int i;
    for (i = 0; i < 0x80; i++) {
        unsigned int* slotId = &mQuadId[0] + i;
        if (*slotId != cCrowdMan2d::kFreeQuad && *(unsigned char*)slotId == id) {
            freeQuad(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_restart);
#ifdef SKIP_ASM
/**
 * Restarts the 2D crowd manager: releases every slot (cCrowdMan2d_releaseAllQuads) and resets slots and markers (cCrowdMan2d_resetSlots).
 *
 * cGame_partialRestart calls it.
 */
void cCrowdMan2d::restart()
{
    releaseAllQuads();
    resetSlots();
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_update);
#ifdef SKIP_ASM
extern short cCrowdMan2d_sharedPose[];

/**
 * Updates the 2D crowd manager once per frame: the crowd animation, the shared frame, the marker lifetimes, then the
 * marker spawns.
 *
 * Calls cCrowdAnim2D_update on the animation (+0x4) and copies its current frame texture id (+0x10) into the first
 * short of cCrowdMan2d_sharedPose; counts down each live marker of the 40-entry ring (+0x2230 in each 0x20-byte entry); then calls
 * cCrowdMan2d_spawnMarkers. cGame_update calls it.
 */
void cCrowdMan2d::update()
{
    mpAnim->update();
    int frameTexId = mpAnim->m_iCurrentFrameTexID;
    cCrowdMan2d_sharedPose[0] = frameTexId;
    for (int i = 0; i < 40; i++) {
        if (mMarker[i].mLife > 0) {
            mMarker[i].mLife--;
        }
    }
    spawnMarkers();
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_spawnMarkers);
#ifdef SKIP_ASM
static inline float randf_229530()
{
    union { int i; float f; } u;
    u.i = (BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

static inline float rands_229530(float lo, float hi)
{
    return randf_229530() * (hi - lo) + lo;
}

/**
 * Spawns markers over the crowd quads at a rate that follows the crowd's cheer level.
 *
 * Takes the absolute value of cCrowdSys_GetCurrentCheer(gSSXAudio, 0) (crowd instance 0's cheer value); when it changes, stores it
 * as the crowd level (+0x2210) and sets the animation's target state (+0x0) to it, at least 1. Each used slot's delay
 * (+0x30) falls by 10 * level + 4; when it reaches 0, a marker goes into the ring (cCrowdMan2d_addMarker, lifetime 3) at the
 * slot's centre (+0x0) plus its two half-axes (+0x10, +0x20) each scaled by a random value in [-1, 1), and the delay
 * restarts at 300 + BXrand() % 300.
 *
 */
void cCrowdMan2d::spawnMarkers()
{
    int n = gSSXAudio->GetCurrentCheer(0);
    n = n > -1 ? n : -n;
    if (n != mCheerLevel) {
        int animCount = n > 0 ? n : 1;
        mCheerLevel = n;
        mpAnim->m_TargetState = animCount;
    }
    int dec = mCheerLevel * 10 + 4;
    for (int i = 0; i < 128; i++) {
        if (mQuadId[i] != cCrowdMan2d::kFreeQuad) {
            mQuad[i].mDelay -= dec;
            if (mQuad[i].mDelay <= 0) {
                float dxScale = rands_229530(-1.0f, 1.0f);
                float dyScale = rands_229530(-1.0f, 1.0f);
                t4Vector spawnPos = Vec4Add(Vec4Add(mQuad[i].mCentre, Vec4Scale(mQuad[i].mHalfX, dxScale)),
                                            Vec4Scale(mQuad[i].mHalfY, dyScale));
                addMarker(&spawnPos, 3);
                mQuad[i].mDelay = BXrand() % 300 + 300;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_addMarker);
#ifdef SKIP_ASM
/**
 * Adds a marker to the 2D crowd manager's 40-entry ring: stores @p pos and @p life in the entry at the ring index
 * (mMarkerIndex), then advances the index modulo 40.
 *
 * The oldest marker is overwritten when the ring is full.
 *
 * @param pos  the marker position
 * @param life  the marker's lifetime in updates
 */
void cCrowdMan2d::addMarker(const t4Vector* pos, int life)
{
    mMarker[mMarkerIndex].mPos = *pos;
    mMarker[mMarkerIndex].mLife = life;
    mMarkerIndex++;
    mMarkerIndex %= 40;
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_addQuad);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_placeQuad(void* self, int slot, int a1);

/**
 * Takes the first free quad slot among the first 64 and places it on the model of @p resourceId (cCrowdMan2d_placeQuad).
 *
 * Does nothing when those 64 are all used. Crowd2dFunc (a script command) calls it for its command 2.
 *
 * @param resourceId  the world resource id of the crowd model
 */
void cCrowdMan2d::addQuad(int resourceId)
{
    int i;
    for (i = 0; i < 0x40; i++) {
        if (((unsigned int*)(&mQuadId[0]))[i] == cCrowdMan2d::kFreeQuad) {
            cCrowdMan2d_placeQuad(this, i, resourceId);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_removeQuad);
#ifdef SKIP_ASM
/**
 * Releases the first quad slot among the first 64 whose resource id equals @p val (cCrowdMan2d_freeQuad).
 *
 * Crowd2dFunc (a script command) calls it for its command 3.
 *
 * @param val  the world resource id
 */
void cCrowdMan2d::removeQuad(int val)
{
    int i;
    for (i = 0; i < 0x40; i++) {
        if (((int*)this)[i + 2] == val) {
            freeQuad(i);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_attachBoneToCrowdPose);
#ifdef SKIP_ASM
// PORT: decodes the cache's word address into a pointer ((void*)(memLoc << 2)); not 64-bit safe.
extern "C" cWorld* cObjectInterface_getWorld(void);
extern tMaterialRecord cCrowdMan2d_sharedPose_229820 __asm__("cCrowdMan2d_sharedPose");

static inline tInstanceRecord* memLocToInstance_229820(unsigned int memLoc)
{
    return (tInstanceRecord*)(memLoc << 2);
}

// The instance entry @p uid of a section's cache table: its memory location (a word address), or 0 when empty.
static inline tInstanceRecord* lookup_229820(cWorldCacheTable* table, unsigned int uid)
{
    unsigned int memLoc = table->m_pCacheTable[kBxStreamData_Instance].m_pDataTag[uid].m_bfuiMemLoc;
    if (memLoc == 0) {
        return 0;
    }
    return memLocToInstance_229820(memLoc);
}

// The loaded instance record behind a resource id: the section's cache table (low byte), then the instance entry (the
// upper 24 bits), or 0 when either is missing.
static inline tInstanceRecord* instanceOf_229820(unsigned int handle)
{
    cWorldCacheTable* table = cObjectInterface_getWorld()->m_pWorldCache->m_pSectionCacheTable[handle & 0xFF];
    if (table == 0) {
        return 0;
    }
    return lookup_229820(table, handle >> 8);
}

/**
 * Points one bone of a model's pose at the shared crowd record cCrowdMan2d_sharedPose.
 *
 * Finds the model behind @p handle in the world cache (cObjectInterface_getWorld: table by the low byte, entry by the
 * rest); when part @p partIndex exists in its skeleton (+0x80) and has a bone @p boneIndex, stores cCrowdMan2d_sharedPose in the pose (+0x94) entry
 * of that bone. @p self is not used. Crowd2dFunc (a script command) calls it for its command 0.
 *
 * @param handle  the model's resource handle
 * @param partIndex  the skeleton part index
 * @param boneIndex  the bone index within the part
 */
// Points bone b of part a of the model behind handle at the shared crowd pose.
void cCrowdMan2d::attachBoneToCrowdPose(unsigned int handle, int partIndex, int boneIndex)
{
    tInstanceRecord* model = instanceOf_229820(handle);
    if (model != 0) {
        tModelRecord* skeleton = model->m_Model;
        tMaterialRecord** dst = model->m_MaterialBlock->GetMaterialRecordList();
        tMeshHeirarchyRecord* parts = (skeleton->m_MeshHeirarchy);
        if (partIndex < skeleton->m_iNumMeshes) {
            tMeshRecord* skelPart = (parts[partIndex].m_Mesh);
            if (boneIndex < skelPart->m_iNumContexts)
                dst[*((short*)skelPart->m_pContexts[boneIndex])] = &cCrowdMan2d_sharedPose_229820;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_placeQuad);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sV3_229910 {
    float x, y, z;
    sV3_229910() {}
};

struct sV4_229910 {
    float x, y, z, w;
    sV4_229910() {}
    sV4_229910(const sV3_229910& v, const float& d) : x(v.x), y(v.y), z(v.z), w(d) {}
} __attribute__((aligned(16)));

struct sV2_229910 {
    float u, v;
    sV2_229910() {}
};

struct sHTable_229910 {
    char pad[0x1C];
    unsigned int* entries;      // 0x1C
};

struct sHMgr_229910 {
    char pad[0x8];
    sHTable_229910** tables;    // 0x8
};


struct sModel_229910 {
    char pad[0x10];
    sV4_229910 mat[4];          // 0x10
};

static inline sModel_229910* refToPtr_229910(unsigned int p)
{
    return (sModel_229910*)(p << 2);
}

static inline sModel_229910* lookup_229910(sHTable_229910* t, unsigned int idx)
{
    unsigned int p = WC_TAG_LOC(t->entries[idx]);
    if (p == 0) {
        return 0;
    }
    return refToPtr_229910(p);
}

struct tResourceID_229910 {
    struct {
        unsigned int m_uiSectionID : 8;
        unsigned int m_uiUID : 24;
    } m_bfRID;
};

static inline sModel_229910* HandleToModel_229910(tResourceID_229910 RID)
{
    sHTable_229910* t = ((sHMgr_229910*)cWorld_m_pTheWorld->m_pWorldCache)->tables[RID.m_bfRID.m_uiSectionID];
    if (t == 0) {
        return 0;
    }
    return lookup_229910(t, RID.m_bfRID.m_uiUID);
}

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline sV4_229910 MulMV_229910(const sV4_229910* m, const sV4_229910& v)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    __asm__(
        "lqc2      $vf8, %1\n"
        "lqc2      $vf4, 0x0(%2)\n"
        "lqc2      $vf5, 0x10(%2)\n"
        "lqc2      $vf6, 0x20(%2)\n"
        "lqc2      $vf7, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "m"(v), "r"(m)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = m->x * v.x + m[1].x * v.y + m[2].x * v.z + m[3].x * v.w;
    r.y = m->y * v.x + m[1].y * v.y + m[2].y * v.z + m[3].y * v.w;
    r.z = m->z * v.x + m[1].z * v.y + m[2].z * v.z + m[3].z * v.w;
    r.w = m->w * v.x + m[1].w * v.y + m[2].w * v.z + m[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sV4_229910 Sub_229910(const sV4_229910& a, const sV4_229910& b)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sV4_229910 Add_229910(const sV4_229910& a, const sV4_229910& b)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void AddTo_229910(sV4_229910& a, const sV4_229910& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v * s).
static inline sV4_229910 Scale_229910(const sV4_229910& v, float s)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

struct sCrowdSlot_229910 {
    sV4_229910 pos;             // 0x00
    sV4_229910 dx;              // 0x10
    sV4_229910 dy;              // 0x20
    int delay;                  // 0x30
    char pad_0x34[0xC];
};


// PORT: callers declare cCrowdMan2d_placeQuad as (void*, int, int); defined under an asm label.
extern "C" void cCrowdMan2d_placeQuad_r(cCrowdMan2d* self, int index, tResourceID_229910 RID) __asm__("cCrowdMan2d_placeQuad");

/**
 * Places quad slot @p index on the crowd model of @p RID: keeps the id and derives the slot's centre and half-axes from
 * the model's quad.
 *
 * Stores @p RID in the slot's id (+0x8). Gets the model's four corners (with texture coordinates and colours) from
 * GrMan's GetMeshQuad (slot 97) and transforms them by the model's matrix (+0x10). The centre (+0x0) is corner 0 plus
 * half of (corner 3 - corner 0), raised by 150 in z; the half-axes are 0.45 * (corner 2 - corner 0) (+0x10) and 0.45 *
 * (corner 1 - corner 0) (+0x20). The model must exist: the lookup result is not checked.
 *
 * @param index  the quad slot (0-127)
 * @param RID  the world resource id of the model
 */
// Places crowd quad index on the model behind RID: corner points from the renderer, then base/width/height.
extern "C" void cCrowdMan2d_placeQuad_r(cCrowdMan2d* self, int index, tResourceID_229910 RID)
{
    ((tResourceID_229910*)&self->mQuadId[0])[index] = RID;
    sV4_229910 pts[4];
    sV3_229910 pos[4];
    sV2_229910 uv[4];
    sV4_229910 col[4];
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    sModel_229910* model = HandleToModel_229910(RID);
    ps2GraphicsMan->GetMeshQuad((const tInstanceRecord*)model, 0, (t3Vector*)pos, (t2Vector*)uv, (tARGB*)col);
    for (int i = 0; i < 4; i++) {
        pts[i] = MulMV_229910(model->mat, sV4_229910(pos[i], 1.0f));
    }
    ((sCrowdSlot_229910*)&self->mQuad[0])[index].pos = Add_229910(pts[0], Scale_229910(Sub_229910(pts[3], pts[0]), 0.5f));
    ((sCrowdSlot_229910*)&self->mQuad[0])[index].dx = Scale_229910(Sub_229910(pts[2], pts[0]), 0.45f);
    ((sCrowdSlot_229910*)&self->mQuad[0])[index].dy = Scale_229910(Sub_229910(pts[1], pts[0]), 0.45f);
    sV4_229910 up;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 150.0f;
    up.w = 0.0f;
    AddTo_229910(((sCrowdSlot_229910*)&self->mQuad[0])[index].pos, up);
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_freeQuad);
#ifdef SKIP_ASM
/**
 * Frees quad slot @p slotIndex of the 2D crowd manager: sets its resource id (+0x8) to 0xFFFFFFFF.
 *
 * @param slotIndex  the slot (0-127)
 */
void cCrowdMan2d::freeQuad(int slotIndex)
{
    ((unsigned int*)this)[slotIndex + 2] = 0xFFFFFFFFU;
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_renderMarkers);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sV2_229BA8 {
    float x, y;
    sV2_229BA8() : x(0.0f), y(0.0f) {}
    sV2_229BA8(const float& ax, const float& ay) : x(ax), y(ay) {}
};

struct sV4_229BA8 {
    float x, y, z, w;
    sV4_229BA8() {}
    sV4_229BA8(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
};




static inline int GetTexId_229BA8(cPS2GraphicsMan* g, int i)
{
    return g->_EffectTexMap[i + 0x33];
}

static inline void set0_229BA8(cPS2GraphicsMan* g, int mask, int shift, int v)
{
    sDrawState* state = g->m_pCurrentDrawState;
    state->m_bitGroups[0] = (((int)state->m_bitGroups[0]) & ~mask) | ((v << shift) & mask);
}

static inline void set1_229BA8(cPS2GraphicsMan* g, int mask, int shift, int v)
{
    sDrawState* state = g->m_pCurrentDrawState;
    state->m_bitGroups[1] = (((int)state->m_bitGroups[1]) & ~mask) | ((v << shift) & mask);
}

// Full-mask field set (value == mask), as main/game's draw-state code writes it.
static inline void SetBits_229BA8(int* p, int mask, int bits) { *p = (*p & ~mask) | bits; }

static inline void set2_229BA8(cPS2GraphicsMan* g, int mask, int shift, int v)
{
    sDrawState* state = g->m_pCurrentDrawState;
    state->m_bitGroups[2] = (((int)state->m_bitGroups[2]) & ~mask) | ((v << shift) & mask);
}




/**
 * Draws each live crowd marker as a 100 x 100 white sprite.
 *
 * The first live marker (count at +0x10 of each 0x20-byte ring entry, from +0x2220) pushes a draw state reset to
 * sDrawState_s_defaultDrawState, with GrMan's texture id entry 14 (+0x1054) as texture and its blend and test bits set.
 * Each live marker is drawn with GrMan's DrawSprite (slot 78) at its position, texture coordinates (0, 0)-(1, 1) and
 * colour (1, 1, 1, 1); the state is popped at the end. cGame_render calls it for CrowdMan2d.
 *
 */
void cCrowdMan2d::renderMarkers()
{
    cCrowdMan2d* self = this;
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    int pushed = 0;
    sV2_229BA8 uv0;
    sV2_229BA8 uv1(1.0f, 1.0f);
    sV4_229BA8 col(1.0f, 1.0f, 1.0f, 1.0f);
    sV2_229BA8 size(100.0f, 100.0f);
    tCrowdMarker2d* markerList = ((&self->mMarker[0]));
    for (int i = 0; i < 40; i++) {
        if (markerList[i].mLife > 0) {
            if (!pushed) {
                pushed = 1;
                ps2GraphicsMan->m_pCurrentDrawState[1] = ps2GraphicsMan->m_pCurrentDrawState[0];
                ps2GraphicsMan->m_pCurrentDrawState++;
                *ps2GraphicsMan->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
                ps2GraphicsMan->m_pCurrentDrawState->m_textureState.m_texid[0] = GetTexId_229BA8(ps2GraphicsMan, 14);
                set0_229BA8(ps2GraphicsMan, 0xC, 2, 3);
                SetBits_229BA8(&(*(int*)&ps2GraphicsMan->m_pCurrentDrawState->m_bitGroups[1]), 0x400000, 0x400000);
                set1_229BA8(ps2GraphicsMan, 0x1800000, 23, 0);
                set1_229BA8(ps2GraphicsMan, 0x300000, 20, 0);
                set1_229BA8(ps2GraphicsMan, 0xFF000, 12, 20);
                set1_229BA8(ps2GraphicsMan, 0x3, 0, 1);
                set2_229BA8(ps2GraphicsMan, 0x1FFFFC00, 10, 0);
                set2_229BA8(ps2GraphicsMan, 0x3E0, 5, 4);
                set1_229BA8(ps2GraphicsMan, 0x7C, 2, 7);
            }
            ps2GraphicsMan->DrawSprite(*(const t4Vector*)&(*(sV4_229BA8*)&((&self->mMarker[0]))[i].mPos), *(const t2Vector*)&size, *(const t2Vector*)&uv0, *(const t2Vector*)&uv1, *(const tARGB*)&col);
        }
    }
    if (pushed) {
        ps2GraphicsMan->m_pCurrentDrawState--;
    }
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_writeToReplayFrame);
#ifdef SKIP_ASM
// Serialisation stream (a replay frame): write(buf, size) is its first virtual, read(buf, size) its second.
/**
 * Saves the 2D crowd manager into a replay frame: writes its 128 resource ids (0x200 bytes at +0x8) with the stream's
 * first virtual.
 *
 * cReplay_saveFrame calls it.
 *
 * @param stream  the replay stream
 */
void cCrowdMan2d::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)&mQuadId[0], 0x200);
}
#endif

//100%
INCLUDE_ASM("main/crowdman2d", cCrowdMan2d_readFromReplayFrame);
#ifdef SKIP_ASM
// Serialisation stream (a replay frame): write(buf, size) is its first virtual, read(buf, size) its second.
struct sCrowdId_229E58 {
    unsigned int id;
    sCrowdId_229E58() : id(0xFFFFFFFF) {}
};

/**
 * Restores the 2D crowd manager from a replay frame: releases and resets every slot, reads 128 resource ids (0x200
 * bytes) with the stream's second virtual and places each used one again (cCrowdMan2d_placeQuad).
 *
 * The slot delays restart at random values (cCrowdMan2d_resetSlots). cReplay_restoreFrame calls it.
 *
 * @param stream  the replay stream
 */
void cCrowdMan2d::readFromReplayFrame(cBxReplayFrame* stream)
{
    releaseAllQuads();
    resetSlots();
    sCrowdId_229E58 ids[128];
    stream->read((char*)ids, 0x200);
    int i;
    for (i = 0; i < 128; i++) {
        if (ids[i].id != cCrowdMan2d::kFreeQuad) {
            cCrowdMan2d_placeQuad(this, i, ids[i].id);
        }
    }
}
#endif
